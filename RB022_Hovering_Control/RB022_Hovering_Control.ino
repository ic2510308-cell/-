/*
 * RB022 AIR COPTER PLUS - Autonomous Hovering Control
 *
 * 기능 (Features):
 * - 자동 수직 이륙 (Automatic vertical takeoff)
 * - 지정 고도 호버링 (Hover at specified altitude)
 * - 자동 수직 착륙 (Automatic vertical landing)
 *
 * Required Libraries:
 * - Wire (I2C)
 * - SPI
 * - Servo (ESC control)
 * - Adafruit_MPU6050
 * - Adafruit_VL53L0X
 * - Bitcraze_PMW3901 (or compatible)
 */

#include <Wire.h>
#include <SPI.h>
#include <Servo.h>
#include "config.h"

// Sensor libraries
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_VL53L0X.h>

// ===== 전역 객체 (Global Objects) =====
Adafruit_MPU6050 mpu;
Adafruit_VL53L0X vl53 = Adafruit_VL53L0X();

// Servo objects for ESC control
Servo escFL, escFR, escBL, escBR;

// ===== 비행 상태 (Flight States) =====
enum FlightState {
  IDLE,
  ARMING,
  TAKEOFF,
  HOVERING,
  LANDING,
  DISARMED
};

FlightState currentState = IDLE;

// ===== PID 컨트롤러 구조체 (PID Controller Structure) =====
struct PIDController {
  float kp, ki, kd;
  float integral;
  float prevError;
  float maxIntegral;

  float compute(float setpoint, float measurement, float dt) {
    float error = setpoint - measurement;

    // Integral with anti-windup
    integral += error * dt;
    if (maxIntegral > 0) {
      integral = constrain(integral, -maxIntegral, maxIntegral);
    }

    // Derivative
    float derivative = (error - prevError) / dt;
    prevError = error;

    // PID output
    return (kp * error) + (ki * integral) + (kd * derivative);
  }

  void reset() {
    integral = 0;
    prevError = 0;
  }
};

// ===== PID 컨트롤러 인스턴스 (PID Controller Instances) =====
PIDController altitudePID = {ALT_KP, ALT_KI, ALT_KD, 0, 0, ALT_MAX_INTEGRAL};
PIDController rollPID = {ROLL_KP, ROLL_KI, ROLL_KD, 0, 0, 0};
PIDController pitchPID = {PITCH_KP, PITCH_KI, PITCH_KD, 0, 0, 0};
PIDController yawPID = {YAW_KP, YAW_KI, YAW_KD, 0, 0, 0};

// ===== 센서 데이터 (Sensor Data) =====
struct SensorData {
  // MPU6050
  float gyroX, gyroY, gyroZ;      // deg/s
  float accelX, accelY, accelZ;   // m/s²
  float roll, pitch, yaw;         // degrees

  // VL53L0X
  float altitude;                 // cm

  // PMW3901
  int16_t flowX, flowY;           // optical flow

  // Timestamps
  unsigned long lastUpdate;
} sensors;

// ===== 모터 출력 (Motor Outputs) =====
int motorFL = MOTOR_ARM;
int motorFR = MOTOR_ARM;
int motorBL = MOTOR_ARM;
int motorBR = MOTOR_ARM;

// ===== 제어 변수 (Control Variables) =====
unsigned long hoverStartTime = 0;
unsigned long lastLoopTime = 0;
float baseThrottle = 0;

// ===== 함수 선언 (Function Declarations) =====
void initSensors();
void readSensors();
void updateAttitude(float dt);
void controlMotors(float dt);
void updateFlightState();
void writeMotors();
void armMotors();
void disarmMotors();

// ===== Setup =====
void setup() {
  // 시리얼 통신 초기화
  Serial.begin(SERIAL_BAUD);
  while (!Serial && millis() < 5000); // Wait for serial or timeout

  Serial.println(F("================================="));
  Serial.println(F("RB022 AIR COPTER PLUS"));
  Serial.println(F("Hovering Control System v1.0"));
  Serial.println(F("================================="));

  // ESC 핀 초기화
  escFL.attach(MOTOR_FL_PIN, MOTOR_MIN, MOTOR_MAX);
  escFR.attach(MOTOR_FR_PIN, MOTOR_MIN, MOTOR_MAX);
  escBL.attach(MOTOR_BL_PIN, MOTOR_MIN, MOTOR_MAX);
  escBR.attach(MOTOR_BR_PIN, MOTOR_MIN, MOTOR_MAX);

  pinMode(PMW3901_CS_PIN, OUTPUT);
  digitalWrite(PMW3901_CS_PIN, HIGH);

  // 센서 초기화
  Serial.println(F("Initializing sensors..."));
  initSensors();

  // 초기 모터 상태 (Armed but not spinning)
  disarmMotors();

  Serial.println(F("System ready!"));
  Serial.print(F("Target Altitude: "));
  Serial.print(TARGET_ALTITUDE_CM);
  Serial.println(F(" cm"));
  Serial.print(F("Hover Duration: "));
  Serial.print(HOVER_DURATION_MS / 1000);
  Serial.println(F(" seconds"));
  Serial.println(F(""));
  Serial.println(F("Starting automated flight sequence in 3 seconds..."));

  delay(3000);

  currentState = ARMING;
  lastLoopTime = millis();
}

// ===== Main Loop =====
void loop() {
  unsigned long currentTime = millis();
  float dt = (currentTime - lastLoopTime) / 1000.0; // seconds

  // 제어 주기 유지
  if (dt < (LOOP_PERIOD_MS / 1000.0)) {
    return;
  }

  lastLoopTime = currentTime;

  // 센서 읽기
  readSensors();

  // 자세 업데이트
  updateAttitude(dt);

  // 비행 상태 머신 업데이트
  updateFlightState();

  // 모터 제어
  controlMotors(dt);

  // 모터 출력
  writeMotors();

  // 디버그 출력
  if (DEBUG_ENABLED && (currentTime % 500 < LOOP_PERIOD_MS)) {
    Serial.print(F("State: "));
    Serial.print(currentState);
    Serial.print(F(" | Alt: "));
    Serial.print(sensors.altitude);
    Serial.print(F(" cm | R/P/Y: "));
    Serial.print(sensors.roll, 1);
    Serial.print(F("/"));
    Serial.print(sensors.pitch, 1);
    Serial.print(F("/"));
    Serial.print(sensors.yaw, 1);
    Serial.print(F(" | Throttle: "));
    Serial.println(baseThrottle, 0);
  }
}

// ===== 센서 초기화 (Initialize Sensors) =====
void initSensors() {
  // I2C 초기화
  Wire.begin();

  // MPU6050 초기화
  Serial.print(F("MPU6050... "));
  if (!mpu.begin()) {
    Serial.println(F("FAILED!"));
    Serial.println(F("Check wiring!"));
    while (1) delay(10);
  }
  Serial.println(F("OK"));

  // MPU6050 설정
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // VL53L0X 초기화
  Serial.print(F("VL53L0X... "));
  if (!vl53.begin()) {
    Serial.println(F("FAILED!"));
    Serial.println(F("Check wiring!"));
    while (1) delay(10);
  }
  Serial.println(F("OK"));

  // PMW3901 초기화 (simplified - needs actual library)
  Serial.print(F("PMW3901... "));
  // TODO: Initialize PMW3901 with actual library
  Serial.println(F("Skipped (add library)"));

  // 초기 센서 읽기
  sensors.lastUpdate = millis();
  sensors.roll = 0;
  sensors.pitch = 0;
  sensors.yaw = 0;
}

// ===== 센서 읽기 (Read Sensors) =====
void readSensors() {
  // MPU6050 읽기
  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);

  sensors.gyroX = gyro.gyro.x * 57.2958; // rad/s to deg/s
  sensors.gyroY = gyro.gyro.y * 57.2958;
  sensors.gyroZ = gyro.gyro.z * 57.2958;

  sensors.accelX = accel.acceleration.x;
  sensors.accelY = accel.acceleration.y;
  sensors.accelZ = accel.acceleration.z;

  // VL53L0X 읽기
  VL53L0X_RangingMeasurementData_t measure;
  vl53.rangingTest(&measure, false);

  if (measure.RangeStatus != 4) {  // 4 = out of range
    sensors.altitude = measure.RangeMilliMeter / 10.0; // mm to cm
  }

  // PMW3901 읽기 (simplified)
  // TODO: Read optical flow from PMW3901
  sensors.flowX = 0;
  sensors.flowY = 0;

  sensors.lastUpdate = millis();
}

// ===== 자세 업데이트 (Update Attitude) =====
void updateAttitude(float dt) {
  // 상보 필터를 사용한 자세 추정
  // Roll과 Pitch는 가속도계와 자이로 융합

  // 가속도계로부터 Roll/Pitch 계산
  float accelRoll = atan2(sensors.accelY, sensors.accelZ) * 57.2958;
  float accelPitch = atan2(-sensors.accelX, sqrt(sensors.accelY * sensors.accelY + sensors.accelZ * sensors.accelZ)) * 57.2958;

  // 상보 필터 (98% 자이로, 2% 가속도계)
  sensors.roll = 0.98 * (sensors.roll + sensors.gyroX * dt) + 0.02 * accelRoll;
  sensors.pitch = 0.98 * (sensors.pitch + sensors.gyroY * dt) + 0.02 * accelPitch;
  sensors.yaw += sensors.gyroZ * dt;

  // Yaw 범위 정규화 (-180 to 180)
  if (sensors.yaw > 180) sensors.yaw -= 360;
  if (sensors.yaw < -180) sensors.yaw += 360;
}

// ===== 비행 상태 머신 (Flight State Machine) =====
void updateFlightState() {
  static unsigned long stateStartTime = millis();
  unsigned long timeInState = millis() - stateStartTime;

  switch (currentState) {
    case IDLE:
      // Do nothing
      break;

    case ARMING:
      Serial.println(F(">>> ARMING MOTORS <<<"));
      armMotors();
      delay(2000);
      stateStartTime = millis();
      currentState = TAKEOFF;
      Serial.println(F(">>> TAKEOFF <<<"));
      break;

    case TAKEOFF:
      // 목표 고도에 도달하면 호버링으로 전환
      if (sensors.altitude >= (TARGET_ALTITUDE_CM - 10)) {
        currentState = HOVERING;
        hoverStartTime = millis();
        stateStartTime = millis();
        Serial.println(F(">>> HOVERING <<<"));
        Serial.print(F("Hovering at "));
        Serial.print(sensors.altitude);
        Serial.println(F(" cm"));
      }
      break;

    case HOVERING:
      // 지정된 시간 동안 호버링
      if (millis() - hoverStartTime >= HOVER_DURATION_MS) {
        currentState = LANDING;
        stateStartTime = millis();
        Serial.println(F(">>> LANDING <<<"));
      }
      break;

    case LANDING:
      // 지면에 도달하면 모터 정지
      if (sensors.altitude <= MIN_ALTITUDE_CM || timeInState > 30000) {
        currentState = DISARMED;
        stateStartTime = millis();
        Serial.println(F(">>> DISARMED <<<"));
        Serial.println(F("Flight complete!"));
        disarmMotors();
      }
      break;

    case DISARMED:
      // 비행 종료
      break;
  }
}

// ===== 모터 제어 (Control Motors) =====
void controlMotors(float dt) {
  if (currentState == IDLE || currentState == DISARMED) {
    baseThrottle = 0;
    motorFL = motorFR = motorBL = motorBR = MOTOR_ARM;
    return;
  }

  // 고도 제어
  float targetAltitude = 0;

  switch (currentState) {
    case ARMING:
      baseThrottle = MOTOR_IDLE;
      break;

    case TAKEOFF:
      targetAltitude = TARGET_ALTITUDE_CM;
      break;

    case HOVERING:
      targetAltitude = TARGET_ALTITUDE_CM;
      break;

    case LANDING:
      targetAltitude = 0;
      break;
  }

  // PID 제어
  float altitudeCorrection = altitudePID.compute(targetAltitude, sensors.altitude, dt);
  float rollCorrection = rollPID.compute(0, sensors.roll, dt);
  float pitchCorrection = pitchPID.compute(0, sensors.pitch, dt);
  float yawCorrection = yawPID.compute(0, sensors.gyroZ, dt);

  // 기본 스로틀 계산
  if (currentState == TAKEOFF) {
    baseThrottle = MOTOR_IDLE + 100 + altitudeCorrection;
  } else if (currentState == HOVERING) {
    baseThrottle = MOTOR_IDLE + 80 + altitudeCorrection;
  } else if (currentState == LANDING) {
    baseThrottle = MOTOR_IDLE + 40 + altitudeCorrection;
  }

  // 모터 믹싱 (X-configuration quadcopter)
  // FL (Front-Left), FR (Front-Right), BL (Back-Left), BR (Back-Right)
  motorFL = baseThrottle - rollCorrection - pitchCorrection + yawCorrection;
  motorFR = baseThrottle + rollCorrection - pitchCorrection - yawCorrection;
  motorBL = baseThrottle - rollCorrection + pitchCorrection - yawCorrection;
  motorBR = baseThrottle + rollCorrection + pitchCorrection + yawCorrection;

  // 모터 출력 제한
  motorFL = constrain(motorFL, MOTOR_MIN, MOTOR_MAX);
  motorFR = constrain(motorFR, MOTOR_MIN, MOTOR_MAX);
  motorBL = constrain(motorBL, MOTOR_MIN, MOTOR_MAX);
  motorBR = constrain(motorBR, MOTOR_MIN, MOTOR_MAX);
}

// ===== 모터 출력 (Write to Motors) =====
void writeMotors() {
  // ESC control using Servo library (1000-2000us pulse width)
  escFL.writeMicroseconds(motorFL);
  escFR.writeMicroseconds(motorFR);
  escBL.writeMicroseconds(motorBL);
  escBR.writeMicroseconds(motorBR);
}

// ===== 모터 Arm (Arm Motors) =====
void armMotors() {
  Serial.println(F("Arming motors..."));

  // ESC 초기화 시퀀스
  motorFL = motorFR = motorBL = motorBR = MOTOR_ARM;
  writeMotors();
  delay(1000);

  motorFL = motorFR = motorBL = motorBR = MOTOR_IDLE;
  writeMotors();
  delay(500);

  Serial.println(F("Motors armed!"));
}

// ===== 모터 Disarm (Disarm Motors) =====
void disarmMotors() {
  Serial.println(F("Disarming motors..."));

  motorFL = motorFR = motorBL = motorBR = MOTOR_ARM;
  writeMotors();

  // PID 리셋
  altitudePID.reset();
  rollPID.reset();
  pitchPID.reset();
  yawPID.reset();

  Serial.println(F("Motors disarmed!"));
}
