#include <Dynamixel2Arduino.h>
#define unoSerial Serial3 // 우노와 통신할 포트 (D13/D14)

// --- 보드 정의 (OpenRB-150 사용) ---
#if defined(ARDUINO_AVR_UNO) || defined(ARDUINO_AVR_MEGA2560) // When using DynamixelShield
  #include <SoftwareSerial.h>
  SoftwareSerial soft_serial(7, 8); // DYNAMIXELShield UART RX/TX
  #define DXL_SERIAL    Serial
  #define DEBUG_SERIAL soft_serial
  const int DXL_DIR_PIN = 2; // DYNAMIXEL Shield DIR PIN
#elif defined(ARDUINO_SAM_DUE) // When using DynamixelShield
  #define DXL_SERIAL    Serial
  #define DEBUG_SERIAL SerialUSB
  const int DXL_DIR_PIN = 2; // DYNAMIXEL Shield DIR PIN
#elif defined(ARDUINO_SAM_ZERO) // When using DynamixelShield
  #define DXL_SERIAL    Serial1
  #define DEBUG_SERIAL SerialUSB
  const int DXL_DIR_PIN = 2; // DYNAMIXEL Shield DIR PIN
#elif defined(ARDUINO_OpenCM904) // When using official ROBOTIS board with DXL circuit.
  #define DXL_SERIAL    Serial3 //OpenCM9.04 EXP Board's DXL port Serial. (Serial1 for the DXL port on the OpenCM 9.04 board)
  #define DEBUG_SERIAL Serial
  const int DXL_DIR_PIN = 22; //OpenCM9.04 EXP Board's DIR PIN. (28 for the DXL port on the OpenCM 9.04 board)
#elif defined(ARDUINO_OpenCR) // When using official ROBOTIS board with DXL circuit.
  // For OpenCR, there is a DXL Power Enable pin, so you must initialize and control it.
  // Reference link : https://github.com/ROBOTIS-GIT/OpenCR/blob/master/arduino/opencr_arduino/opencr/libraries/DynamixelSDK/src/dynamixel_sdk/port_handler_arduino.cpp#L78
  #define DXL_SERIAL    Serial3
  #define DEBUG_SERIAL Serial
  const int DXL_DIR_PIN = 84; // OpenCR Board's DIR PIN.
#elif defined(ARDUINO_OpenRB)   // When using OpenRB-150
  //OpenRB does not require the DIR control pin.
  #define DXL_SERIAL Serial1
  #define DEBUG_SERIAL Serial
  const int DXL_DIR_PIN = -1;
#else // Other boards when using DynamixelShield
  #define DXL_SERIAL    Serial1
  #define DEBUG_SERIAL Serial
  const int DXL_DIR_PIN = 2; // DYNAMIXEL Shield DIR PIN
#endif
// ------------------------------------

// --- 모터 ID 정의 ---
const uint8_t DXL_ID1 = 1; // 왼쪽 리프트
const uint8_t DXL_ID2 = 2; // 오른쪽 리프트
const uint8_t DXL_ID3 = 3; // 왼쪽 앞 리프트
const uint8_t DXL_ID4 = 4; // 오른쪽 앞 리프트
const uint8_t DXL_ID_WHEEL_RB = 5; // 오른쪽 뒷바퀴
const uint8_t DXL_ID_WHEEL_RF = 6; // 오른쪽 앞바퀴
const uint8_t DXL_ID_WHEEL_LB = 7; // 왼쪽 뒷바퀴
const uint8_t DXL_ID_WHEEL_LF = 8; // 왼쪽 앞바퀴
// ------------------------------------

const float DXL_PROTOCOL_VERSION = 2.0;

// --- 목표 값 정의 ---
const float LIFT_RPM = 5.0;   // 리프트 상승/하강 속도
const int LIFT_DURATION_MS = 6000; // 리프트 상승/하강 시간 (6초)
const float WHEEL_RPM = 10.0; // 바퀴 주행 속도
// ------------------------------------

Dynamixel2Arduino dxl(DXL_SERIAL, DXL_DIR_PIN);
using namespace ControlTableItem;

// --- 로봇의 전체 상태 관리 ---
enum RobotState {
  IDLE,
  DRIVING,      // 주행 중 (라인 트래킹)
  LIFTING_UP,   // 상승 중
  LOWERING_DOWN // 하강 중
};
RobotState currentState = IDLE;
unsigned long liftStartTime = 0; // 리프트 동작 시작 시간
// ------------------------------------

char inByte = 0;
const uint8_t LIFT_IDS[] = {DXL_ID1, DXL_ID2, DXL_ID3, DXL_ID4};
const uint8_t WHEEL_IDS[] = {DXL_ID_WHEEL_RB, DXL_ID_WHEEL_RF, DXL_ID_WHEEL_LB, DXL_ID_WHEEL_LF};
void driveForward();
void stopDriving();
void turnLeft();
void turnRight();
void stopLift();

void setup() {
  unoSerial.begin(9600);    
  DEBUG_SERIAL.begin(115200);

  dxl.begin(57600);
  dxl.setPortProtocolVersion(DXL_PROTOCOL_VERSION);
 
  // --- 리프트 모터 4개 설정 (속도 제어) ---
  for(int i=0; i<4; i++){
    uint8_t id = LIFT_IDS[i];
    dxl.ping(id);
    dxl.torqueOff(id);
    dxl.setOperatingMode(id, OP_VELOCITY);
    dxl.torqueOn(id);
  }

  // 리프트 모터 구동 방향 설정 (모두 같은 방향으로 움직이도록 조정)
  dxl.writeControlTableItem(DRIVE_MODE, DXL_ID1, 1); // 1번 (왼쪽 뒤) 역방향
  dxl.writeControlTableItem(DRIVE_MODE, DXL_ID3, 1); // 3번 (왼쪽 앞) 역방향
  dxl.writeControlTableItem(DRIVE_MODE, DXL_ID2, 1); // 2번 (오른쪽 뒤) 역방향
  dxl.writeControlTableItem(DRIVE_MODE, DXL_ID4, 1); // 4번 (오른쪽 앞) 역방향
  // ------------------------------------

  // --- 바퀴 모터 4개 설정 (속도 제어) ---
  for(int i=0; i<4; i++){
    uint8_t id = WHEEL_IDS[i];
    dxl.ping(id);
    dxl.torqueOff(id);
    dxl.setOperatingMode(id, OP_VELOCITY);
    dxl.torqueOn(id);
  }
  // ------------------------------------

  DEBUG_SERIAL.println("Hum Rider 시스템 시작. 주행 모드로 시작합니다.");
  stopDriving(); // 시작 시에는 UNO에서 명령이 올 때까지 정지
}

void loop() {

  if (unoSerial.available()) {
    inByte = unoSerial.read();

    if (inByte == 'T') {
      DEBUG_SERIAL.println("CMD: STOP");
      stopDriving();
      stopLift();
      currentState = IDLE;
    }
    
    // [G] 시작 (또는 주행)
    else if (inByte == 'G') {
      
      DEBUG_SERIAL.println("CMD: Drive");
      driveForward(); 
      currentState = DRIVING;
      
    }
   
    // --- 1. 초음파 센서 (리프트 제어) 로직 ---
    else if (inByte == 'A' && currentState == DRIVING) {
      DEBUG_SERIAL.println("'A' 수신 -> 바퀴 정지, 리프트 상승 시작");
      stopDriving();
      dxl.setGoalVelocity(DXL_ID1, LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID2, -LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID3, -LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID4, LIFT_RPM, UNIT_RPM);
      currentState = LIFTING_UP;
      liftStartTime = millis();

    } else if (inByte == 'B' && currentState == DRIVING) {
      delay(100);
      DEBUG_SERIAL.println("'B' 수신 -> 바퀴 정지, 리프트 하강 시작");
      stopDriving();
      dxl.setGoalVelocity(DXL_ID1, -LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID2, LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID3, LIFT_RPM, UNIT_RPM);
      dxl.setGoalVelocity(DXL_ID4, -LIFT_RPM, UNIT_RPM);
      currentState = LOWERING_DOWN;
      liftStartTime = millis();
    }
    // --- 2. IR 센서 (라인 트래킹) 로직 ---
    else if (currentState == DRIVING) {
      if (inByte == 'F') {
        DEBUG_SERIAL.println("'F' 수신 -> 좌우 모두 라인 위, 전진");
        driveForward();
      } else if (inByte == 'L') {
        // 좌 센서만 감지됨 -> 로봇이 오른쪽으로 벗어났으므로, 오른쪽으로 회전 (turnRight)
        DEBUG_SERIAL.println("'L' 수신 -> 로봇 오른쪽 벗어남, 우회전");
        turnRight();
      } else if (inByte == 'R') {
        // 우 센서만 감지됨 -> 로봇이 왼쪽으로 벗어났으므로, 왼쪽으로 회전 (turnLeft)
        DEBUG_SERIAL.println("'R' 수신 -> 로봇 왼쪽 벗어남, 좌회전");
        turnLeft();
      } else if (inByte == 'S') {
        // 좌우 모두 라인 벗어남
        DEBUG_SERIAL.println("'S' 수신 -> 라인 이탈, 정지");
        stopDriving();
      }
    }
   
    inByte = 0;
  }

  // --- 3. 리프트 동작 시간 관리 로직 ---
  if (currentState == LIFTING_UP) {
    if (millis() - liftStartTime > LIFT_DURATION_MS) {
      DEBUG_SERIAL.println("상승 완료! -> 리프트 정지");
      stopLift();
      currentState = DRIVING;
    }
  }
  else if (currentState == LOWERING_DOWN) {
    if (millis() - liftStartTime > LIFT_DURATION_MS) {
      DEBUG_SERIAL.println("하강 완료! -> 리프트 정지");
      stopLift();
      currentState = DRIVING;
    }
  }
 
  delay(10);
}

// -----------------------------------------
// --- 바퀴 제어 헬퍼 함수 ---
// -----------------------------------------

void driveForward(){
  DEBUG_SERIAL.println("바퀴: 전진");
  // 왼쪽 바퀴: 정방향, 오른쪽 바퀴: 역방향 (전진)
  dxl.setGoalVelocity(DXL_ID_WHEEL_LF, WHEEL_RPM, UNIT_RPM);
  dxl.setGoalVelocity(DXL_ID_WHEEL_LB, WHEEL_RPM, UNIT_RPM);
  dxl.setGoalVelocity(DXL_ID_WHEEL_RF, -WHEEL_RPM, UNIT_RPM);
  dxl.setGoalVelocity(DXL_ID_WHEEL_RB, -WHEEL_RPM, UNIT_RPM);
}

void stopDriving(){
  DEBUG_SERIAL.println("바퀴: 정지");
  for(int i=0; i<4; i++){
    dxl.setGoalVelocity(WHEEL_IDS[i], 0, UNIT_RPM);
  }
}

void turnLeft(){
  DEBUG_SERIAL.println("바퀴: 탱크 좌회전");
  // 왼쪽 바퀴 후진, 오른쪽 바퀴 전진 (제자리 좌회전)
  dxl.setGoalVelocity(DXL_ID_WHEEL_LF, WHEEL_RPM, UNIT_RPM); // 왼쪽 앞 바퀴 후진
  dxl.setGoalVelocity(DXL_ID_WHEEL_LB, WHEEL_RPM, UNIT_RPM); // 왼쪽 뒤 바퀴 후진
  dxl.setGoalVelocity(DXL_ID_WHEEL_RF, 0, UNIT_RPM);  // 오른쪽 앞 바퀴 전진 (기존 전진 방향의 반대)
  dxl.setGoalVelocity(DXL_ID_WHEEL_RB, 0, UNIT_RPM); // 오른쪽 뒤 바퀴 전진
  delay(30); 
}

void turnRight(){
  DEBUG_SERIAL.println("바퀴: 탱크 우회전");
  // 왼쪽 바퀴 전진, 오른쪽 바퀴 후진 (제자리 우회전)
  dxl.setGoalVelocity(DXL_ID_WHEEL_LF, 0, UNIT_RPM);  // 왼쪽 앞 바퀴 전진
  dxl.setGoalVelocity(DXL_ID_WHEEL_LB, 0, UNIT_RPM); // 왼쪽 뒤 바퀴 전진
  dxl.setGoalVelocity(DXL_ID_WHEEL_RF, -WHEEL_RPM, UNIT_RPM); // 오른쪽 앞 바퀴 후진
  dxl.setGoalVelocity(DXL_ID_WHEEL_RB, -WHEEL_RPM, UNIT_RPM); // 오른쪽 뒤 바퀴 후진
  delay(30);
}

void stopLift(){
  DEBUG_SERIAL.println("리프트: 정지");
  for(int i=0; i<4; i++){
    dxl.setGoalVelocity(LIFT_IDS[i], 0, UNIT_RPM);
  }
}
