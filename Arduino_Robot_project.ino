#define openrbSerial Serial1
#define espSerial Serial2
// --- 초음파 센서 핀 정의 ---
const int TRIG1 = 9; // 전방 초음파 센서 Trig
const int ECHO1 = 10; // 전방 초음파 센서 Echo
const int TRIG2 = 5; // 하단 초음파 센서 Trig
const int ECHO2 = 6; // 하단 초음파 센서 Echo
const int LED = 13; // 테스트용 LED

// --- IR 센서 핀 정의 (라인 트래킹) ---
// 센서가 라인을 감지했을 때 LOW로 가정합니다.
const int IR_L = 11; // 왼쪽 IR 센서 핀
const int IR_R = 12; // 오른쪽 IR 센서 핀

// --- 초음파 상태 변수 ---
long prevDistance1 = 0;
long prevDistance2 = 0;

bool OverObstacle = false; // 장애물 통과 중 상태
int bcount = 0; // 장애물 통과 완료 확인 카운터

bool isSystemRunning = false;
char lastSentStatus = ' ';

unsigned long lastSensorTime = 0;
const long SENSOR_INTERVAL = 500;

void sendToESP32(char status) {
  if (lastSentStatus != status) {
    espSerial.write(status);
    lastSentStatus = status;
  }
}

void setup() {
  // USB 시리얼 통신 시작 (디버깅용)
  Serial.begin(9600);
  openrbSerial.begin(9600);
  espSerial.begin(9600);

  // 핀 모드 설정
  pinMode(TRIG1, OUTPUT);
  pinMode(ECHO1, INPUT);
  pinMode(TRIG2, OUTPUT);
  pinMode(ECHO2, INPUT);
  pinMode(LED, OUTPUT);
  pinMode(IR_L, INPUT); // 왼쪽 IR 센서 입력
  pinMode(IR_R, INPUT); // 오른쪽 IR 센서 입력

}

// 초음파 센서로 거리를 측정하는 함수
long measure_distance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
 
  long duration = pulseIn(echoPin, HIGH, 30000);
  return duration * 0.034 / 2;
}

void loop() {
  if (espSerial.available()) {
      char cmd = espSerial.read();

      // [G] 동작 시작
      if (cmd == 'G') { 
        Serial.println("CMD: START (G)");
        isSystemRunning = true;
      
        OverObstacle = false;
        bcount = 0;
        prevDistance1 = 0;
        prevDistance2 = 0;
        
        openrbSerial.write('G'); // OpenRB 출발
        espSerial.write('G');    // ESP32 상태 업데이트: 주행중
      } 
      // [T] 동작 정지
      else if (cmd == 'T') { 
        Serial.println("CMD: STOP (T)");
        isSystemRunning = false;
      
        OverObstacle = false;
        bcount = 0;
        
        openrbSerial.write('T'); // OpenRB 정지
        espSerial.write('T');    // ESP32 상태 업데이트: 정지
      }
  }

  if (isSystemRunning) {
    unsigned long currentMillis = millis();

    if (currentMillis - lastSensorTime >= SENSOR_INTERVAL) {

      lastSensorTime = currentMillis;

      long distance1, distance2;
      bool command_sent = false; // 명령 전송 여부 플래그

      // 1번 센서(전방) 측정
      distance1 = measure_distance(TRIG1, ECHO1);

      // 2번 센서(하단) 측정
      distance2 = measure_distance(TRIG2, ECHO2);

      // 거리 표시 (디버깅)
      // Serial.print("전방거리: ");
      // Serial.print(distance1);
      // Serial.print(" cm");
      // Serial.print("   ");
       Serial.print("하단거리: ");
       Serial.print(distance2);
       Serial.println(" cm");


      // -----------------------------------------------------------------
      // 1. 초음파 센서 로직 (리프트 제어) - 최우선 순위
      // -----------------------------------------------------------------
    
      // 전방 장애물 감지 (리프트 상승 명령 'A')
      if (!OverObstacle && distance1 <= 10 && distance1 > 0) {
        Serial.println("-> (전방장애물 감지) 'A' 전송");
        openrbSerial.write('A');
        sendToESP32('U');
        command_sent = true;
      }
    
      // 장애물 통과 시작 감지
      if (OverObstacle == false && distance2 <= 5 && distance2 > 0) {
        OverObstacle = true; // "장애물 위에 있음" 상태로 변경
        Serial.println("-> (장애물 통과 시작)");
        sendToESP32('P');
      }

      // 장애물 통과 완료 감지 (리프트 하강 명령 'B')
      if (OverObstacle == true && distance2 >= 15) {
        bcount++;
        Serial.print("-> 하강 카운터: ");
        Serial.println(bcount);
      
        if (bcount >= 2){
          Serial.println("-> (장애물 통과완료) 'B' 전송");
          openrbSerial.write('B'); // 'B' 신호 전송
          sendToESP32('D');
          OverObstacle = false;
          bcount = 0;
          command_sent = true;
        }
      }
      else if (OverObstacle == true && distance2 < 13) {
        if (bcount > 0) {
          Serial.println("-> (통과중 - 카운트 초기화)");
        }
        bcount = 0;
      }
    
    
      // -----------------------------------------------------------------
      // 2. IR 센서 로직 (라인 트래킹) - 최우선 명령이 없을 때만 실행
      // -----------------------------------------------------------------
      if (!command_sent && !OverObstacle) { // 리프트 제어 명령을 보내지 않았고, 장애물 통과 중이 아닐 때
        int ir_L_State = digitalRead(IR_L);
        int ir_R_State = digitalRead(IR_R);
        char track_command = ' ';

        // IR 센서 로직 (LOW: 라인 감지, HIGH: 라인 없음)
        if (ir_L_State == 1 && ir_R_State == 1) {
          // 좌우 모두 라인 감지: 정중앙 (전진)
          track_command = 'F';
          Serial.println("좌우감지");
        } else if (ir_L_State == 1 && ir_R_State == 0) {
          // 좌 센서만 감지: 로봇이 오른쪽으로 벗어남 -> 오른쪽으로 회전 (OpenRB: turnRight, Command: 'L')
          track_command = 'L';
          Serial.println("우감지");
        } else if (ir_L_State == 0 && ir_R_State == 1) {
          // 우 센서만 감지: 로봇이 왼쪽으로 벗어남 -> 왼쪽으로 회전 (OpenRB: turnLeft, Command: 'R')
          track_command = 'R';
          Serial.println("좌감지");
        } else if (ir_L_State == 0 && ir_R_State == 0) {
          // 좌우 모두 라인 미감지: 라인 이탈 (정지)
          track_command = 'S';
          Serial.println("미감지");
        }

        if (track_command != ' ') {
          openrbSerial.write(track_command);
        }
      }


      // 이전 거리 갱신
      prevDistance1 = distance1;
      prevDistance2 = distance2;

      
    }
  }
}
