# RB022 AIR COPTER PLUS - 자동 호버링 제어 시스템

Arduino Leonardo 기반 드론 자동 호버링 제어 시스템

## 개요 (Overview)

이 프로젝트는 RB022 AIR COPTER PLUS 드론을 위한 완전 자동 호버링 시스템입니다. 시스템은 다음 기능을 제공합니다:

- ✅ 자동 수직 이륙 (Automatic vertical takeoff)
- ✅ 지정 고도에서 안정적인 호버링 (Stable hovering at specified altitude)
- ✅ 자동 수직 착륙 (Automatic vertical landing)
- ✅ PID 기반 자세 제어 (PID-based attitude control)
- ✅ 다중 센서 융합 (Multi-sensor fusion)

## 하드웨어 사양 (Hardware Specifications)

### 메인 보드 (Main Board)
- **Arduino Leonardo** (ATmega32U4)

### 센서 (Sensors)
- **MPU6050** - 6축 자이로/가속도 센서 (I2C)
- **VL53L0X** - 레이저 거리 측정 센서 (I2C)
- **PMW3901** - 옵티컬 플로우 센서 (SPI)

### 모터 (Motors)
- 4개의 브러시리스 모터와 ESC
- PWM 제어 (1000-2000μs)

## 핀 연결 (Pin Connections)

### 모터 ESC 연결
```
Front Left  (FL) → Pin 3  (PWM)
Front Right (FR) → Pin 5  (PWM)
Back Left   (BL) → Pin 6  (PWM)
Back Right  (BR) → Pin 9  (PWM)
```

### I2C 센서 (MPU6050, VL53L0X)
```
SDA → Pin 2 (Leonardo I2C)
SCL → Pin 3 (Leonardo I2C)
VCC → 3.3V or 5V (센서에 따라)
GND → GND
```

### SPI 센서 (PMW3901)
```
MISO → Pin 14 (Leonardo SPI)
MOSI → Pin 16 (Leonardo SPI)
SCK  → Pin 15 (Leonardo SPI)
CS   → Pin 10
VCC  → 3.3V
GND  → GND
```

## 필요한 라이브러리 (Required Libraries)

Arduino IDE의 라이브러리 매니저에서 다음 라이브러리를 설치하세요:

1. **Adafruit MPU6050** (by Adafruit)
   ```
   라이브러리 매니저에서 "Adafruit MPU6050" 검색 후 설치
   ```

2. **Adafruit VL53L0X** (by Adafruit)
   ```
   라이브러리 매니저에서 "Adafruit VL53L0X" 검색 후 설치
   ```

3. **Adafruit Unified Sensor** (by Adafruit)
   ```
   라이브러리 매니저에서 "Adafruit Unified Sensor" 검색 후 설치
   ```

4. **Wire** (Arduino 기본 제공)

5. **SPI** (Arduino 기본 제공)

### PMW3901 라이브러리 (선택사항)
PMW3901 옵티컬 플로우 센서를 사용하려면:
- Bitcraze PMW3901 라이브러리 또는 호환 라이브러리 설치
- GitHub: https://github.com/bitcraze/Bitcraze_PMW3901

## 설치 방법 (Installation)

### 1. Arduino IDE 설정
```bash
1. Arduino IDE 다운로드 및 설치 (1.8.x 이상)
2. 도구 → 보드 → Arduino Leonardo 선택
3. 도구 → 포트 → 올바른 COM 포트 선택
```

### 2. 라이브러리 설치
```bash
스케치 → 라이브러리 포함하기 → 라이브러리 관리
- "Adafruit MPU6050" 설치
- "Adafruit VL53L0X" 설치
- "Adafruit Unified Sensor" 설치
```

### 3. 코드 업로드
```bash
1. RB022_Hovering_Control 폴더를 Arduino 스케치북 폴더로 복사
2. RB022_Hovering_Control.ino 파일 열기
3. 업로드 버튼 클릭
```

## 설정 (Configuration)

`config.h` 파일에서 다음 설정을 조정할 수 있습니다:

### 비행 파라미터
```cpp
#define TARGET_ALTITUDE_CM 200     // 목표 고도 (cm) - 기본값: 2m
#define HOVER_DURATION_MS 10000    // 호버링 시간 (ms) - 기본값: 10초
#define TAKEOFF_SPEED 20           // 이륙 속도 (cm/s)
#define LANDING_SPEED 15           // 착륙 속도 (cm/s)
```

### PID 튜닝
```cpp
// 고도 제어
#define ALT_KP 2.0      // 비례 게인
#define ALT_KI 0.01     // 적분 게인
#define ALT_KD 1.5      // 미분 게인

// Roll/Pitch/Yaw 게인도 조정 가능
```

### 안전 설정
```cpp
#define MAX_TILT_ANGLE 30          // 최대 기울기 (도)
#define MIN_ALTITUDE_CM 5          // 최소 고도
#define MAX_ALTITUDE_CM 300        // 최대 고도
```

## 사용 방법 (Usage)

### 1. 사전 점검
- [ ] 모든 센서가 올바르게 연결되었는지 확인
- [ ] 프로펠러가 올바른 방향으로 설치되었는지 확인
- [ ] 배터리가 완전히 충전되었는지 확인
- [ ] 드론을 넓고 안전한 공간에 배치

### 2. 센서 캘리브레이션 (권장)
```cpp
// config.h에서 자이로/가속도계 오프셋 조정
// 드론을 평평한 곳에 놓고 센서 값을 읽어 오프셋 계산
```

### 3. 시스템 시작
```bash
1. Arduino에 코드 업로드
2. 시리얼 모니터 열기 (115200 baud)
3. 시스템이 센서를 초기화하고 3초 후 자동으로 비행 시작
```

### 4. 비행 시퀀스
시스템은 자동으로 다음 단계를 실행합니다:

1. **IDLE** - 대기 상태
2. **ARMING** - 모터 활성화
3. **TAKEOFF** - 목표 고도까지 상승
4. **HOVERING** - 지정된 시간 동안 호버링
5. **LANDING** - 안전하게 착륙
6. **DISARMED** - 모터 정지

### 5. 시리얼 모니터 출력 예시
```
=================================
RB022 AIR COPTER PLUS
Hovering Control System v1.0
=================================
Initializing sensors...
MPU6050... OK
VL53L0X... OK
PMW3901... Skipped (add library)
System ready!
Target Altitude: 200 cm
Hover Duration: 10 seconds

Starting automated flight sequence in 3 seconds...
>>> ARMING MOTORS <<<
Motors armed!
>>> TAKEOFF <<<
State: 2 | Alt: 45.2 cm | R/P/Y: 0.5/0.3/0.0 | Throttle: 1150
State: 2 | Alt: 98.7 cm | R/P/Y: 0.2/0.1/0.0 | Throttle: 1165
State: 2 | Alt: 195.3 cm | R/P/Y: 0.1/0.0/0.0 | Throttle: 1180
>>> HOVERING <<<
Hovering at 198.5 cm
State: 3 | Alt: 200.1 cm | R/P/Y: 0.0/0.0/0.0 | Throttle: 1175
...
>>> LANDING <<<
State: 4 | Alt: 5.2 cm | R/P/Y: 0.0/0.0/0.0 | Throttle: 1120
>>> DISARMED <<<
Flight complete!
```

## PID 튜닝 가이드 (PID Tuning Guide)

### 고도 제어 PID
1. **Kp (비례)** - 고도 오차에 대한 즉각적인 반응
   - 너무 높으면: 진동 발생
   - 너무 낮으면: 느린 반응

2. **Ki (적분)** - 지속적인 오차 제거
   - 너무 높으면: 오버슈트
   - 적당한 값: 정상 상태 오차 감소

3. **Kd (미분)** - 급격한 변화 억제
   - 너무 높으면: 노이즈에 민감
   - 적당한 값: 부드러운 제어

### 튜닝 절차
```
1. Kp만 사용해서 기본 반응 조정
2. Ki를 추가해서 정상 상태 오차 제거
3. Kd를 추가해서 안정성 향상
4. 반복 테스트 및 미세 조정
```

## 안전 주의사항 (Safety Precautions)

⚠️ **경고: 드론 비행은 위험할 수 있습니다!**

1. **테스트 환경**
   - 실내에서 먼저 테스트하세요 (프로펠러 가드 사용)
   - 장애물이 없는 넓은 공간 사용
   - 사람이나 동물과 충분한 거리 유지

2. **첫 비행**
   - 낮은 목표 고도로 시작 (예: 50cm)
   - 짧은 호버링 시간으로 테스트 (예: 3초)
   - PID 게인을 보수적으로 설정

3. **비상 정지**
   - 문제 발생 시 즉시 전원 차단
   - 비상 정지 버튼 또는 스위치 준비

4. **배터리**
   - 과방전 방지
   - 비행 중 배터리 전압 모니터링
   - LiPo 배터리 안전 수칙 준수

## 문제 해결 (Troubleshooting)

### 센서 초기화 실패
```
문제: "MPU6050... FAILED!" 또는 "VL53L0X... FAILED!"
해결:
- I2C 연결 확인 (SDA, SCL)
- 전원 연결 확인 (VCC, GND)
- I2C 주소 확인 (I2C 스캐너 사용)
```

### 드론이 한쪽으로 기울어짐
```
문제: 드론이 특정 방향으로 계속 기울어짐
해결:
- MPU6050 센서 수평 설치 확인
- 자이로 캘리브레이션 수행
- Roll/Pitch PID 게인 조정
- 모터 방향 및 프로펠러 확인
```

### 고도 제어 불안정
```
문제: 드론이 계속 올라가거나 내려감
해결:
- VL53L0X 센서 아래쪽 장착 확인
- 고도 PID 게인 감소 (특히 Kp)
- 모터 스로틀 범위 조정
```

### 심한 진동
```
문제: 드론이 심하게 진동
해결:
- PID 게인 감소 (특히 Kp, Kd)
- 프로펠러 밸런스 확인
- 모터 및 ESC 설정 확인
```

## 기술 세부사항 (Technical Details)

### 제어 루프
- **주파수**: 100Hz (10ms 주기)
- **센서 융합**: 상보 필터 (Complementary Filter)
- **제어 방식**: PID 제어
- **모터 믹싱**: X-configuration quadcopter

### 좌표계
```
     Front
       ↑
   FL     FR
    \\   //
     \\ //
      X
     // \\
    //   \\
   BL     BR
```

### 상태 머신
```
IDLE → ARMING → TAKEOFF → HOVERING → LANDING → DISARMED
```

## 향후 개선사항 (Future Improvements)

- [ ] PMW3901 옵티컬 플로우 통합
- [ ] GPS 모듈 추가 (실외 비행)
- [ ] 원격 제어 기능 (RC 수신기)
- [ ] 배터리 전압 모니터링
- [ ] SD 카드 로깅
- [ ] 고급 비행 모드 (웨이포인트, 자동 복귀 등)
- [ ] Kalman 필터 구현

## 라이센스 (License)

이 프로젝트는 교육 목적으로 제공됩니다.

## 기여 (Contributing)

개선사항이나 버그 리포트는 언제든지 환영합니다!

## 참고 자료 (References)

- [MPU6050 Datasheet](https://invensense.tdk.com/products/motion-tracking/6-axis/mpu-6050/)
- [VL53L0X Datasheet](https://www.st.com/en/imaging-and-photonics-solutions/vl53l0x.html)
- [PMW3901 Datasheet](https://www.pixart.com/products-detail/10/PMW3901MB-TXQT)
- [Arduino Leonardo](https://www.arduino.cc/en/Main/Arduino_BoardLeonardo)
- [PID Control Theory](https://en.wikipedia.org/wiki/PID_controller)

## 지원 (Support)

문제가 발생하거나 도움이 필요하신가요?
- GitHub Issues에 문의하세요
- 시리얼 모니터 출력을 포함해주세요

---

**즐거운 비행 되세요! Happy Flying! 🚁**
