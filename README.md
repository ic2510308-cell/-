# RB022 AIR COPTER PLUS - 자동 호버링 제어 시스템

Arduino Leonardo 기반 드론 자동 호버링 제어 시스템 (Autonomous Hovering Control System)

## 개요 (Overview)

RB022 AIR COPTER PLUS 드론을 위한 완전 자동 호버링 시스템입니다.

### 주요 기능
- ✅ **자동 센서 캘리브레이션** - 시작 시 자동으로 센서 보정
- ✅ **자동 수직 이륙** - 지정 고도까지 자동 상승
- ✅ **안정적인 호버링** - 지정 고도에서 지정 시간 동안 호버링
- ✅ **자동 착륙** - 안전하게 수직 하강 후 정지
- ✅ **다중 센서 융합** - MPU6050 + VL53L0X + PMW3901

## 하드웨어 사양 (Hardware)

### 메인 보드
- **Arduino Leonardo** (ATmega32U4)

### 센서
- **MPU6050** - 6축 자이로/가속도 센서 (I2C)
- **VL53L0X** - 레이저 거리 측정 센서 (I2C)
- **PMW3901** - 옵티컬 플로우 센서 (SPI)

### 모터
- 4개의 브러시리스 모터
- PWM 제어 (analogWrite 0-255)

## 핀 연결 (Pin Connections)

### 모터 연결 (검증된 핀)
```
Motor A → Pin 6  (PWM)
Motor B → Pin 10 (PWM)
Motor C → Pin 9  (PWM)
Motor D → Pin 5  (PWM)
```

### I2C 센서 (MPU6050, VL53L0X)
```
SDA → Pin 2 (Leonardo I2C)
SCL → Pin 3 (Leonardo I2C)
VCC → 3.3V or 5V
GND → GND
```

### SPI 센서 (PMW3901)
```
MISO → Pin 14 (Leonardo SPI)
MOSI → Pin 16 (Leonardo SPI)
SCK  → Pin 15 (Leonardo SPI)
CS   → Pin 7
VCC  → 3.3V
GND  → GND
```

## 필요한 라이브러리 (Required Libraries)

Arduino IDE 라이브러리 매니저에서 설치:

1. **Adafruit VL53L0X**
   ```
   라이브러리 매니저 → "Adafruit VL53L0X" 검색 및 설치
   ```

2. **Bitcraze PMW3901**
   ```
   https://github.com/bitcraze/Bitcraze_PMW3901
   Sketch → Include Library → Add .ZIP Library
   ```

3. **Wire** (Arduino 기본 제공)

## 설치 및 사용 방법 (Installation & Usage)

### 1. Arduino IDE 설정
```
1. Arduino IDE 설치 (1.8.x 이상)
2. 도구 → 보드 → Arduino Leonardo 선택
3. 도구 → 포트 → 올바른 COM 포트 선택
```

### 2. 라이브러리 설치
- 위의 "필요한 라이브러리" 섹션 참조

### 3. 코드 설정 (config.h)
```cpp
// 비행 파라미터 조정
#define TARGET_ALTITUDE_CM 30.0   // 목표 고도 (cm)
#define HOVER_DURATION_MS 5000    // 호버링 시간 (ms)

// PID 게인 조정 (필요시)
#define ALT_KP 1.0
#define ALT_KI 0.4
#define ALT_KD 0.3
```

### 4. 코드 업로드
```
1. RB022_Hovering_Control.ino 열기
2. 업로드 버튼 클릭
```

### 5. 비행 시퀀스
```
1. 드론을 평평한 곳에 배치
2. Arduino에 전원 연결
3. 시리얼 모니터 열기 (115200 baud)
4. 자동 캘리브레이션 진행 (~5초)
5. 캘리브레이션 완료 후 1초 대기
6. 자동 이륙 시작
7. 목표 고도에서 호버링
8. 자동 착륙
9. 정지
```

## 시리얼 모니터 출력 예시

```
=================================
RB022 AIR COPTER PLUS
Hovering Control System v2.0
=================================

Initializing MPU6050... OK
Initializing VL53L0X... OK
Initializing PMW3901... OK

========================================
Starting Sensor Calibration
========================================
⚠️  Keep drone STILL on flat surface!
⚠️  드론을 평평한 곳에 가만히 두세요!

Calibration progress: 100 / 1000
Calibration progress: 200 / 1000
...
Calibration progress: 1000 / 1000

========================================
✅ Calibration Complete!
========================================
Gyro X Offset: -125
Gyro Y Offset: 34
Gyro Z Offset: 12

Target Altitude: 30 cm
Hover Duration: 5 seconds

Starting flight in 1 second...
========================================

>>> TAKEOFF <<<
State: 2 | Height: 5.2 cm | Target: 30.0 cm | FrcH: 255 | Angle X/Y/Z: 0.2/0.1/0.0
State: 2 | Height: 15.8 cm | Target: 30.0 cm | FrcH: 255 | Angle X/Y/Z: 0.3/0.2/0.0
State: 2 | Height: 28.5 cm | Target: 30.0 cm | FrcH: 255 | Angle X/Y/Z: 0.1/0.1/0.0

>>> HOVERING <<<
Hovering at 29.8 cm
State: 3 | Height: 30.2 cm | Target: 30.0 cm | FrcH: 148 | Angle X/Y/Z: 0.0/0.0/0.0
State: 3 | Height: 29.7 cm | Target: 30.0 cm | FrcH: 152 | Angle X/Y/Z: 0.0/0.0/0.0
...

>>> LANDING <<<
State: 4 | Height: 18.3 cm | Target: 0.0 cm | FrcH: 125 | Angle X/Y/Z: 0.0/0.0/0.0
State: 4 | Height: 8.2 cm | Target: 0.0 cm | FrcH: 95 | Angle X/Y/Z: 0.0/0.0/0.0
State: 4 | Height: 2.5 cm | Target: 0.0 cm | FrcH: 65 | Angle X/Y/Z: 0.0/0.0/0.0

>>> STOPPED <<<
Flight complete!
```

## 설정 가이드 (Configuration Guide)

### config.h 주요 설정

#### 비행 파라미터
```cpp
#define TARGET_ALTITUDE_CM 30.0       // 목표 고도 (cm)
#define HOVER_DURATION_MS 5000        // 호버링 시간 (ms)
#define CLIMB_THROTTLE 255            // 이륙 스로틀 (0-255)
#define HOVER_THROTTLE_BASE 150       // 호버링 기본 스로틀
```

#### PID 튜닝
```cpp
// 고도 제어
#define ALT_KP 1.0      // 비례 게인
#define ALT_KI 0.4      // 적분 게인
#define ALT_KD 0.3      // 미분 게인

// 자세 제어 (Roll/Pitch/Yaw)
#define ROLL_KP 1.0
#define ROLL_KI 1.0
#define ROLL_KD 1.0
```

#### 안전 설정
```cpp
#define MAX_TILT_ANGLE 30             // 최대 기울기 (도)
#define MIN_ALTITUDE_CM 3             // 최소 고도 (cm)
#define MAX_ALTITUDE_CM 200           // 최대 고도 (cm)
```

## PID 튜닝 가이드

### 기본 튜닝 절차
1. **Kp (비례)부터 시작** - 즉각적인 반응 조정
2. **Ki (적분) 추가** - 정상 상태 오차 제거
3. **Kd (미분) 추가** - 안정성 향상

### 증상별 조정
- **진동 발생** → Kp, Kd 감소
- **느린 반응** → Kp 증가
- **오버슈트** → Ki 감소, Kd 증가
- **드리프트** → Ki 증가

## 안전 주의사항 (Safety)

⚠️ **경고: 드론 비행은 위험할 수 있습니다!**

### 필수 안전 수칙
1. **테스트 환경**
   - 실내에서 먼저 테스트
   - 프로펠러 가드 사용
   - 장애물 없는 넓은 공간
   - 사람/동물과 거리 유지

2. **첫 비행**
   - 낮은 고도로 시작 (예: 20cm)
   - 짧은 호버링 시간 (예: 3초)
   - PID 게인 보수적으로 설정

3. **비상 정지**
   - 문제 발생 시 즉시 전원 차단
   - 비상 정지 스위치 준비

4. **배터리**
   - 과방전 방지
   - LiPo 배터리 안전 수칙 준수

## 문제 해결 (Troubleshooting)

### 센서 초기화 실패
```
증상: "MPU6050... FAILED!" 또는 "VL53L0X... FAILED!"
해결:
- I2C 연결 확인 (SDA, SCL)
- 전원 연결 확인 (VCC, GND)
- 센서 I2C 주소 확인
```

### 드론이 한쪽으로 기울어짐
```
증상: 드론이 특정 방향으로 계속 기울어짐
해결:
- 센서 수평 설치 확인
- 재캘리브레이션 (드론을 평평한 곳에 놓고 재시작)
- Roll/Pitch PID 게인 조정
- 모터/프로펠러 확인
```

### 고도 제어 불안정
```
증상: 드론이 계속 올라가거나 내려감
해결:
- VL53L0X 센서 아래쪽 장착 확인
- ALT_KP 감소
- CLIMB_THROTTLE 조정
- HOVER_THROTTLE_BASE 조정
```

### 심한 진동
```
증상: 드론이 심하게 진동
해결:
- PID 게인 감소 (특히 Kp, Kd)
- 프로펠러 밸런스 확인
- 모터 및 프레임 견고성 확인
```

## 기술 세부사항 (Technical Details)

### 제어 시스템
- **제어 루프**: 비동기 (각 센서별 독립적인 주기)
- **자세 추정**: 자이로 적분
- **제어 방식**: PID 제어
- **모터 믹싱**: X-configuration quadcopter

### 비행 상태 머신
```
CALIBRATION → WAIT_1SEC → CLIMB_TO_TARGET →
HOVER_TARGET → DESCEND → STOP
```

### 좌표계
```
     Front
       ↑
    A     B
    \\   //
     \\ //
      X
     // \\
    //   \\
    C     D
```

## 향후 개선사항 (Future Improvements)

- [ ] 가속도계 데이터 융합 (상보 필터 또는 칼만 필터)
- [ ] GPS 모듈 추가 (실외 비행)
- [ ] 원격 제어 기능 (RC 수신기)
- [ ] 배터리 전압 모니터링
- [ ] SD 카드 로깅
- [ ] 웨이포인트 비행

## 파일 구조 (File Structure)

```
RB022_Hovering_Control/
├── RB022_Hovering_Control.ino  # 메인 비행 제어 코드
└── config.h                     # 설정 파라미터
```

## 라이센스 (License)

이 프로젝트는 교육 목적으로 제공됩니다.

## 참고 자료 (References)

- [MPU6050 Datasheet](https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6050/)
- [VL53L0X Datasheet](https://www.st.com/en/imaging-and-photonics-solutions/vl53l0x.html)
- [PMW3901 Datasheet](https://www.pixart.com/products-detail/10/PMW3901MB-TXQT)
- [Arduino Leonardo](https://www.arduino.cc/en/Main/Arduino_BoardLeonardo)
- [PID Control Theory](https://en.wikipedia.org/wiki/PID_controller)

---

**즐거운 비행 되세요! Happy Flying! 🚁**
