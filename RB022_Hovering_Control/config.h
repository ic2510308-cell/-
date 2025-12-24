/*
 * RB022 AIR COPTER PLUS - Hovering Control Configuration
 * Board: Arduino Leonardo
 * Sensors: MPU6050 (Gyro/Accel), VL53L0X (Distance), PMW3901 (Optical Flow)
 */

#ifndef CONFIG_H
#define CONFIG_H

// ===== 핀 설정 (Pin Configuration) =====
// Motor pins (adjust based on your ESC connections)
#define MOTOR_FL_PIN 3   // Front Left Motor (PWM)
#define MOTOR_FR_PIN 5   // Front Right Motor (PWM)
#define MOTOR_BL_PIN 6   // Back Left Motor (PWM)
#define MOTOR_BR_PIN 9   // Back Right Motor (PWM)

// I2C pins (Leonardo default: SDA=2, SCL=3)
// MPU6050 and VL53L0X use I2C (Wire library)

// SPI pins for PMW3901 (Leonardo default: MISO=14, MOSI=16, SCK=15)
#define PMW3901_CS_PIN 10  // Chip Select for PMW3901

// ===== 비행 설정 (Flight Configuration) =====
#define TARGET_ALTITUDE_CM 200        // 목표 고도 (cm) - 2m
#define HOVER_DURATION_MS 10000       // 호버링 시간 (ms) - 10초
#define TAKEOFF_SPEED 20              // 이륙 속도 (cm/s)
#define LANDING_SPEED 15              // 착륙 속도 (cm/s)

// Motor limits (1000-2000 microseconds for ESC)
#define MOTOR_MIN 1000
#define MOTOR_MAX 2000
#define MOTOR_ARM 1000
#define MOTOR_IDLE 1100

// ===== PID 설정 (PID Configuration) =====
// Altitude PID (고도 제어)
#define ALT_KP 2.0
#define ALT_KI 0.01
#define ALT_KD 1.5
#define ALT_MAX_INTEGRAL 100.0

// Roll PID (롤 제어)
#define ROLL_KP 1.5
#define ROLL_KI 0.0
#define ROLL_KD 0.8

// Pitch PID (피치 제어)
#define PITCH_KP 1.5
#define PITCH_KI 0.0
#define PITCH_KD 0.8

// Yaw PID (요 제어)
#define YAW_KP 2.0
#define YAW_KI 0.0
#define YAW_KD 0.5

// ===== 센서 설정 (Sensor Configuration) =====
#define MPU6050_ADDR 0x68
#define VL53L0X_ADDR 0x29

// Gyro offsets (calibration needed)
#define GYRO_X_OFFSET 0
#define GYRO_Y_OFFSET 0
#define GYRO_Z_OFFSET 0

// Accelerometer offsets
#define ACCEL_X_OFFSET 0
#define ACCEL_Y_OFFSET 0
#define ACCEL_Z_OFFSET 0

// ===== 제어 주기 (Control Loop Timing) =====
#define LOOP_FREQUENCY 100            // Hz
#define LOOP_PERIOD_MS (1000 / LOOP_FREQUENCY)

// ===== 안전 설정 (Safety Configuration) =====
#define MAX_TILT_ANGLE 30             // 최대 기울기 (degrees)
#define MIN_ALTITUDE_CM 5             // 최소 고도 (cm)
#define MAX_ALTITUDE_CM 300           // 최대 고도 (cm)
#define SENSOR_TIMEOUT_MS 1000        // 센서 타임아웃

// ===== 디버그 설정 (Debug Configuration) =====
#define DEBUG_ENABLED true
#define SERIAL_BAUD 115200

#endif
