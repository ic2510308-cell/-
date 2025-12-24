/*
 * RB022 AIR COPTER PLUS - Hovering Control Configuration
 * Board: Arduino Leonardo
 * Sensors: MPU6050 (Gyro/Accel), VL53L0X (Distance), PMW3901 (Optical Flow)
 */

#ifndef CONFIG_H
#define CONFIG_H

// ===== 핀 설정 (Pin Configuration) =====
// Motor pins (PWM - tested and verified)
#define MOTOR_A_PIN 6    // Motor A (analogWrite 0-255)
#define MOTOR_B_PIN 10   // Motor B (analogWrite 0-255)
#define MOTOR_C_PIN 9    // Motor C (analogWrite 0-255)
#define MOTOR_D_PIN 5    // Motor D (analogWrite 0-255)

// I2C pins (Leonardo default: SDA=2, SCL=3)
// MPU6050 and VL53L0X use I2C (Wire library)
#define MPU6050_ADDR 0x68

// SPI pins for PMW3901 (Leonardo default: MISO=14, MOSI=16, SCK=15)
#define PMW3901_CS_PIN 7  // Chip Select for PMW3901

// ===== 비행 설정 (Flight Configuration) =====
#define TARGET_ALTITUDE_CM 30.0       // 목표 고도 (cm) - 기본값: 30cm
#define HOVER_DURATION_MS 5000        // 호버링 시간 (ms) - 기본값: 5초

// Motor limits (analogWrite: 0-255)
#define MOTOR_MIN 0
#define MOTOR_MAX 255
#define MOTOR_IDLE 0

// ===== PID 설정 (PID Configuration) =====
// Altitude PID (고도 제어)
#define ALT_KP 1.0
#define ALT_KI 0.4
#define ALT_KD 0.3

// Roll PID (롤 제어)
#define ROLL_KP 1.0
#define ROLL_KI 1.0
#define ROLL_KD 1.0

// Pitch PID (피치 제어)
#define PITCH_KP 1.0
#define PITCH_KI 1.0
#define PITCH_KD 1.0

// Yaw PID (요 제어)
#define YAW_KP 1.0
#define YAW_KI 0.0
#define YAW_KD 1.0

// Optical Flow PID (위치 제어)
#define FLOW_KP 1.0
#define FLOW_KI 0.15
#define FLOW_KD 1.8

// ===== 센서 캘리브레이션 설정 (Sensor Calibration Configuration) =====
#define CALIBRATION_SAMPLES 1000      // 캘리브레이션 샘플 수

// ===== 제어 주기 (Control Loop Timing) =====
#define VL53L0X_READ_INTERVAL 50      // VL53L0X 읽기 주기 (ms)

// ===== 안전 설정 (Safety Configuration) =====
#define MAX_TILT_ANGLE 30             // 최대 기울기 (degrees)
#define MIN_ALTITUDE_CM 3             // 최소 고도 (cm)
#define MAX_ALTITUDE_CM 200           // 최대 고도 (cm)
#define CLIMB_THROTTLE 255            // 이륙 시 스로틀
#define HOVER_THROTTLE_BASE 150       // 호버링 기본 스로틀

// ===== 디버그 설정 (Debug Configuration) =====
#define DEBUG_ENABLED true
#define SERIAL_BAUD 115200

#endif
