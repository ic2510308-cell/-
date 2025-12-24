/*
 * RB022 AIR COPTER PLUS - Autonomous Hovering Control
 *
 * 기능 (Features):
 * - 자동 센서 캘리브레이션 (Automatic sensor calibration)
 * - 자동 수직 이륙 (Automatic vertical takeoff)
 * - 지정 고도 호버링 (Hover at specified altitude)
 * - 자동 수직 착륙 (Automatic vertical landing)
 *
 * Required Libraries:
 * - Wire (I2C)
 * - Adafruit_VL53L0X
 * - Bitcraze_PMW3901
 */

#include <Wire.h>
#include "Adafruit_VL53L0X.h"
#include "Bitcraze_PMW3901.h"
#include "config.h"

// ===== 센서 객체 (Sensor Objects) =====
Adafruit_VL53L0X lox = Adafruit_VL53L0X();
VL53L0X_RangingMeasurementData_t measure;

Bitcraze_PMW3901 flow(PMW3901_CS_PIN);

// ===== 비행 상태 (Flight States) =====
enum FlightState {
  CALIBRATION,      // 센서 캘리브레이션
  WAIT_1SEC,        // 1초 대기
  CLIMB_TO_TARGET,  // 목표 고도까지 상승
  HOVER_TARGET,     // 목표 고도에서 호버링
  DESCEND,          // 하강
  STOP              // 정지
};

FlightState state = CALIBRATION;
unsigned long stateStartTime = 0;

// ===== MPU6050 변수 (MPU6050 Variables) =====
int16_t GyX, GyY, GyZ;
int16_t GyXOff = 0, GyYOff = 0, GyZOff = 0;
double GyXR, GyYR, GyZR;

// ===== 자세 변수 (Attitude Variables) =====
double AngleX = 0, AngleY = 0, AngleZ = 0;
double tAngleX = 0, tAngleY = 0, tAngleZ = 0;

// ===== 고도 변수 (Altitude Variables) =====
double tHeight = 0;  // 목표 고도
double cHeight = 0;  // 현재 고도
double pHeight = 0;  // 이전 고도
double FrcH = 0;     // 고도 제어 힘
double SHeight = 0;  // 고도 적분

// ===== 옵티컬 플로우 변수 (Optical Flow Variables) =====
int16_t deltaX = 0, deltaY = 0;
double PixelX = 0, PixelY = 0;
double tPixelX = 0, tPixelY = 0;
double SPixelX = 0, SPixelY = 0;

// ===== 모터 속도 (Motor Speeds) =====
double SpeedA = 0, SpeedB = 0, SpeedC = 0, SpeedD = 0;

// ===== 시간 변수 (Time Variables) =====
long t_prev = 0;
long t_prev_vl53L0X = 0;
long t_prev_pwm3901 = 0;
unsigned long lastVL53Read = 0;

// ===== 센서 플래그 (Sensor Flags) =====
bool vl53L0X_ready = false;
bool pwm3901_ready = false;
int st_bitcraze = 0;

// ===== Setup =====
void setup() {
  Serial.begin(SERIAL_BAUD);
  while (!Serial && millis() < 5000);

  Serial.println(F("================================="));
  Serial.println(F("RB022 AIR COPTER PLUS"));
  Serial.println(F("Hovering Control System v2.0"));
  Serial.println(F("================================="));
  Serial.println();

  // 모터 핀 설정
  pinMode(MOTOR_A_PIN, OUTPUT);
  pinMode(MOTOR_B_PIN, OUTPUT);
  pinMode(MOTOR_C_PIN, OUTPUT);
  pinMode(MOTOR_D_PIN, OUTPUT);

  // 모터 정지
  analogWrite(MOTOR_A_PIN, 0);
  analogWrite(MOTOR_B_PIN, 0);
  analogWrite(MOTOR_C_PIN, 0);
  analogWrite(MOTOR_D_PIN, 0);

  // I2C 초기화
  Wire.begin();

  // MPU6050 초기화
  Serial.print(F("Initializing MPU6050... "));
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x6b);
  Wire.write(0);
  if (Wire.endTransmission(true) == 0) {
    Serial.println(F("OK"));
  } else {
    Serial.println(F("FAILED!"));
    while (1) delay(10);
  }

  // VL53L0X 초기화
  Serial.print(F("Initializing VL53L0X... "));
  if (!lox.begin()) {
    Serial.println(F("FAILED!"));
    Serial.println(F("Check wiring!"));
    while (1) delay(10);
  }
  Serial.println(F("OK"));

  // PMW3901 초기화
  Serial.print(F("Initializing PMW3901... "));
  if (!flow.begin()) {
    Serial.println(F("FAILED!"));
    Serial.println(F("Check wiring!"));
    while (1) delay(10);
  }
  Serial.println(F("OK"));

  Serial.println();
  Serial.println(F("========================================"));
  Serial.println(F("Starting Sensor Calibration"));
  Serial.println(F("========================================"));
  Serial.println(F("⚠️  Keep drone STILL on flat surface!"));
  Serial.println(F("⚠️  드론을 평평한 곳에 가만히 두세요!"));
  Serial.println();

  state = CALIBRATION;
  stateStartTime = millis();
  t_prev = micros();
}

// ===== Main Loop =====
void loop() {
  // ===== MPU6050 읽기 (Read MPU6050) =====
  Wire.beginTransmission(MPU6050_ADDR);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU6050_ADDR, 6, true);
  GyX = Wire.read() << 8 | Wire.read();
  GyY = Wire.read() << 8 | Wire.read();
  GyZ = Wire.read() << 8 | Wire.read();

  // ===== VL53L0X 읽기 (Read VL53L0X) =====
  if (millis() - lastVL53Read >= VL53L0X_READ_INTERVAL) {
    lox.rangingTest(&measure, false);
    if (measure.RangeStatus != 4) {
      vl53L0X_ready = true;
    }
    lastVL53Read = millis();
  }

  // ===== PMW3901 읽기 (Read PMW3901) =====
  if (st_bitcraze == 0) {
    flow.readMotionCount(&deltaX, &deltaY);
    pwm3901_ready = true;
  }
  st_bitcraze++;
  if (st_bitcraze > 1) st_bitcraze = 0;

  // ===== 센서 캘리브레이션 (Sensor Calibration) =====
  static int32_t GyXSum = 0, GyYSum = 0, GyZSum = 0;
  static int cnt_sample = CALIBRATION_SAMPLES;

  if (state == CALIBRATION) {
    if (cnt_sample > 0) {
      GyXSum += GyX;
      GyYSum += GyY;
      GyZSum += GyZ;
      cnt_sample--;

      // 진행률 표시
      if (cnt_sample % 100 == 0) {
        Serial.print(F("Calibration progress: "));
        Serial.print(CALIBRATION_SAMPLES - cnt_sample);
        Serial.print(F(" / "));
        Serial.println(CALIBRATION_SAMPLES);
      }

      if (cnt_sample == 0) {
        GyXOff = GyXSum / CALIBRATION_SAMPLES;
        GyYOff = GyYSum / CALIBRATION_SAMPLES;
        GyZOff = GyZSum / CALIBRATION_SAMPLES;

        Serial.println();
        Serial.println(F("========================================"));
        Serial.println(F("✅ Calibration Complete!"));
        Serial.println(F("========================================"));
        Serial.print(F("Gyro X Offset: ")); Serial.println(GyXOff);
        Serial.print(F("Gyro Y Offset: ")); Serial.println(GyYOff);
        Serial.print(F("Gyro Z Offset: ")); Serial.println(GyZOff);
        Serial.println();
        Serial.print(F("Target Altitude: ")); Serial.print(TARGET_ALTITUDE_CM); Serial.println(F(" cm"));
        Serial.print(F("Hover Duration: ")); Serial.print(HOVER_DURATION_MS / 1000); Serial.println(F(" seconds"));
        Serial.println();
        Serial.println(F("Starting flight in 1 second..."));
        Serial.println(F("========================================"));
        Serial.println();

        state = WAIT_1SEC;
        stateStartTime = millis();
      }
      delay(1);
      return;
    }
  }

  // ===== 자이로 오프셋 적용 (Apply Gyro Offset) =====
  GyX -= GyXOff;
  GyY -= GyYOff;
  GyZ -= GyZOff;

  // ===== 자이로 값 변환 (Convert Gyro Values) =====
  GyXR = GyX / 131.0;  // deg/s (MPU6050 at ±250deg/s range)
  GyYR = GyY / 131.0;
  GyZR = GyZ / 131.0;

  // ===== 시간 계산 (Calculate Time) =====
  long t_now = micros();
  double dt = (t_now - t_prev) / 1000000.0;
  t_prev = t_now;

  // ===== 자세 적분 (Integrate Attitude) =====
  AngleX = AngleX + GyXR * dt;
  AngleY = AngleY + GyYR * dt;
  AngleZ = AngleZ + GyZR * dt;

  // ===== 특정 상태에서 자세 리셋 (Reset Attitude in Certain States) =====
  if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
    AngleX = 0;
    AngleY = 0;
    AngleZ = 0;
  }

  // ===== 자세 오차 계산 (Calculate Attitude Error) =====
  double eAngleX = tAngleX - AngleX;
  double eAngleY = tAngleY - AngleY;
  double eAngleZ = tAngleZ - AngleZ;

  // ===== 자세 PID 제어 (Attitude PID Control) =====
  double FrcX = ROLL_KP * eAngleX;
  double FrcY = PITCH_KP * eAngleY;
  double FrcZ = YAW_KP * eAngleZ;

  FrcX = FrcX + ROLL_KD * -GyXR;
  FrcY = FrcY + PITCH_KD * -GyYR;
  FrcZ = FrcZ + YAW_KD * -GyZR;

  // ===== 자세 적분 제어 (Attitude Integral Control) =====
  static double SFrcX = 0, SFrcY = 0, SFrcZ = 0;
  SFrcX = SFrcX + ROLL_KI * eAngleX * dt;
  SFrcY = SFrcY + PITCH_KI * eAngleY * dt;
  SFrcZ = SFrcZ + YAW_KI * eAngleZ * dt;

  if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
    SFrcX = 0;
    SFrcY = 0;
    SFrcZ = 0;
  }

  FrcX = FrcX + SFrcX;
  FrcY = FrcY + SFrcY;
  FrcZ = FrcZ + SFrcZ;

  // ===== 비행 상태 머신 (Flight State Machine) =====
  unsigned long currentTime = millis();
  unsigned long elapsed = currentTime - stateStartTime;

  switch (state) {
    case CALIBRATION:
      // 캘리브레이션은 위에서 처리됨
      break;

    case WAIT_1SEC:
      tHeight = 0;
      tAngleZ = 0;

      if (elapsed >= 1000) {
        state = CLIMB_TO_TARGET;
        tHeight = TARGET_ALTITUDE_CM;
        stateStartTime = millis();
        Serial.println(F(">>> TAKEOFF <<<"));
      }
      break;

    case CLIMB_TO_TARGET:
      tHeight = TARGET_ALTITUDE_CM;
      tAngleZ = 0;

      // 목표 고도 도달 확인 (±5cm 범위)
      if ((cHeight >= (TARGET_ALTITUDE_CM - 5) && cHeight <= (TARGET_ALTITUDE_CM + 5)) || elapsed >= 10000) {
        state = HOVER_TARGET;
        stateStartTime = millis();
        Serial.println(F(">>> HOVERING <<<"));
        Serial.print(F("Hovering at "));
        Serial.print(cHeight);
        Serial.println(F(" cm"));
      }
      break;

    case HOVER_TARGET:
      tHeight = TARGET_ALTITUDE_CM;
      tAngleZ = 0;

      if (elapsed >= HOVER_DURATION_MS) {
        state = DESCEND;
        tHeight = 0;
        stateStartTime = millis();
        Serial.println(F(">>> LANDING <<<"));
      }
      break;

    case DESCEND:
      tHeight = 0;
      tAngleZ = 0;

      if (cHeight < MIN_ALTITUDE_CM || elapsed >= 30000) {
        state = STOP;
        Serial.println(F(">>> STOPPED <<<"));
        Serial.println(F("Flight complete!"));
      }
      break;

    case STOP:
      tHeight = 0;
      tAngleZ = 0;
      break;
  }

  // ===== 옵티컬 플로우 처리 (Optical Flow Processing) =====
  if (pwm3901_ready && tAngleX == 0 && tAngleY == 0) {
    pwm3901_ready = false;

    long t_now_pwm3901 = micros();
    double dt_pwm3901 = (t_now_pwm3901 - t_prev_pwm3901) / 1000000.0;
    t_prev_pwm3901 = t_now_pwm3901;

    PixelX = PixelX + deltaX * dt_pwm3901;
    PixelY = PixelY + deltaY * dt_pwm3901;

    if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
      PixelX = 0;
      PixelY = 0;
    }

    double ePixelX = tPixelX - PixelX;
    double ePixelY = tPixelY - PixelY;

    // 옵티컬 플로우 PID
    tAngleY = -FLOW_KP * ePixelX;
    tAngleX = -FLOW_KP * ePixelY;

    tAngleY += -FLOW_KD * -deltaX;
    tAngleX += -FLOW_KD * -deltaY;

    SPixelX += -FLOW_KI * ePixelX * dt_pwm3901;
    SPixelY += -FLOW_KI * ePixelY * dt_pwm3901;

    if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
      SPixelX = 0;
      SPixelY = 0;
    }

    tAngleY += SPixelX;
    tAngleX += SPixelY;

    if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
      tAngleX = 0;
      tAngleY = 0;
    }

    tAngleX = constrain(tAngleX, -MAX_TILT_ANGLE, MAX_TILT_ANGLE);
    tAngleY = constrain(tAngleY, -MAX_TILT_ANGLE, MAX_TILT_ANGLE);
  }

  // ===== 고도 제어 (Altitude Control) =====
  if (vl53L0X_ready) {
    vl53L0X_ready = false;
    cHeight = measure.RangeMilliMeter / 10.0;

    long t_now_vl53L0X = micros();
    double dt_vl53L0X = (t_now_vl53L0X - t_prev_vl53L0X) / 1000000.0;
    t_prev_vl53L0X = t_now_vl53L0X;

    double eHeight = tHeight - cHeight;

    if (state == CLIMB_TO_TARGET) {
      // 이륙: 최대 스로틀
      FrcH = CLIMB_THROTTLE;
      SHeight = 0;
    }
    else if (state == DESCEND) {
      // 착륙: 서서히 감소하는 스로틀
      static double descentThrottle = HOVER_THROTTLE_BASE;
      descentThrottle -= 0.5;

      if (descentThrottle < 0) descentThrottle = 0;

      FrcH = descentThrottle;
      SHeight = 0;
    }
    else if (state == HOVER_TARGET) {
      // 호버링: PID 제어
      FrcH = ALT_KP * eHeight;

      double dHeight = cHeight - pHeight;
      pHeight = cHeight;

      FrcH += ALT_KD * -dHeight / dt_vl53L0X;

      SHeight += ALT_KI * eHeight * dt_vl53L0X;
      FrcH += SHeight;

      if (FrcH < 0) FrcH = 0;
      else if (FrcH > MOTOR_MAX) FrcH = MOTOR_MAX;
    }
    else {
      // 기타 상태: 정지
      SHeight = 0;
      FrcH = 0;
    }
  }

  // ===== 모터 믹싱 (Motor Mixing) =====
  // X-configuration quadcopter
  SpeedA = FrcH + FrcZ + FrcY + FrcX;
  SpeedB = FrcH - FrcZ - FrcY + FrcX;
  SpeedC = FrcH + FrcZ - FrcY - FrcX;
  SpeedD = FrcH - FrcZ + FrcY - FrcX;

  // ===== 정지 상태에서 모터 끄기 (Turn off motors in stopped states) =====
  if (state == CALIBRATION || state == WAIT_1SEC || state == STOP) {
    SpeedA = 0;
    SpeedB = 0;
    SpeedC = 0;
    SpeedD = 0;
  }

  // ===== 모터 속도 제한 (Limit Motor Speeds) =====
  if (SpeedA < MOTOR_MIN) SpeedA = MOTOR_MIN;
  else if (SpeedA > MOTOR_MAX) SpeedA = MOTOR_MAX;
  if (SpeedB < MOTOR_MIN) SpeedB = MOTOR_MIN;
  else if (SpeedB > MOTOR_MAX) SpeedB = MOTOR_MAX;
  if (SpeedC < MOTOR_MIN) SpeedC = MOTOR_MIN;
  else if (SpeedC > MOTOR_MAX) SpeedC = MOTOR_MAX;
  if (SpeedD < MOTOR_MIN) SpeedD = MOTOR_MIN;
  else if (SpeedD > MOTOR_MAX) SpeedD = MOTOR_MAX;

  // ===== 모터 출력 (Write to Motors) =====
  analogWrite(MOTOR_A_PIN, SpeedA);
  analogWrite(MOTOR_B_PIN, SpeedB);
  analogWrite(MOTOR_C_PIN, SpeedC);
  analogWrite(MOTOR_D_PIN, SpeedD);

  // ===== 디버그 출력 (Debug Output) =====
  static int cnt_loop = 0;
  cnt_loop++;
  if (cnt_loop % 50 != 0) return;

  if (DEBUG_ENABLED && state != CALIBRATION) {
    Serial.print(F("State: "));
    Serial.print(state);
    Serial.print(F(" | Height: "));
    Serial.print(cHeight, 1);
    Serial.print(F(" cm | Target: "));
    Serial.print(tHeight, 1);
    Serial.print(F(" cm | FrcH: "));
    Serial.print(FrcH, 0);
    Serial.print(F(" | Angle X/Y/Z: "));
    Serial.print(AngleX, 1);
    Serial.print(F("/"));
    Serial.print(AngleY, 1);
    Serial.print(F("/"));
    Serial.println(AngleZ, 1);
  }
}
