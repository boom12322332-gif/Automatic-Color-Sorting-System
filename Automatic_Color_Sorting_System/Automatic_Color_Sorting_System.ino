#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <Adafruit_TCS34725.h>

// กำหนดอุปกรณ์
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_50MS,
  TCS34725_GAIN_4X
);

// กำหนดขา Arduino
const int IR_PIN = 2;

const int PWMA = 5;
const int AIN1 = 6;
const int AIN2 = 7;
const int STBY = 8;

// ตั้งค่าระบบสายพาน
const bool MOTOR_ENABLED = false;
const int MOTOR_SPEED = 150;
const int WAIT_TIME = 1000;

// ตำแหน่งแขนกล
int HOME[4] = {340, 300, 300, 307};
int PICK[4] = {340, 200, 365, 307};
int GRAB[4] = {340, 200, 365, 350};

int currentPos[4] = {340, 300, 300, 307};

// ช่องปล่อยกล่อง
const int GREEN_BASE = 120;
const int RED_BASE = 530;


// สั่งให้แขนกลเคลื่อนที่
void moveArm(const int target[4]) {

  int start[4];

  for (int i = 0; i < 4; i++) {
    start[i] = currentPos[i];
  }

  for (int step = 1; step <= 30; step++) {

    for (int i = 0; i < 4; i++) {

      int value = start[i] +
        (target[i] - start[i]) * step / 30;

      pwm.setPWM(i, 0, value);
    }

    delay(15);
  }

  for (int i = 0; i < 4; i++) {
    currentPos[i] = target[i];
  }
}


// เปิดสายพาน
void startConveyor() {

  if (!MOTOR_ENABLED) return;

  digitalWrite(STBY, HIGH);
  digitalWrite(AIN1, HIGH);
  digitalWrite(AIN2, LOW);

  analogWrite(PWMA, MOTOR_SPEED);
}


// หยุดสายพาน
void stopConveyor() {

  if (!MOTOR_ENABLED) return;

  analogWrite(PWMA, 0);
  digitalWrite(AIN1, LOW);
  digitalWrite(AIN2, LOW);
  digitalWrite(STBY, LOW);
}


// อ่านสีของกล่อง
String readColor() {

  unsigned long R = 0;
  unsigned long G = 0;
  unsigned long B = 0;
  unsigned long C = 0;

  // อ่านค่าสี 5 ครั้ง
  for (int i = 0; i < 5; i++) {

    uint16_t r, g, b, c;

    tcs.getRawData(&r, &g, &b, &c);

    R += r;
    G += g;
    B += b;
    C += c;

    delay(60);
  }

  R = R / 5;
  G = G / 5;
  B = B / 5;
  C = C / 5;

  Serial.print("R = ");
  Serial.println(R);

  Serial.print("G = ");
  Serial.println(G);

  Serial.print("B = ");
  Serial.println(B);

  Serial.print("Clear = ");
  Serial.println(C);

  if (G == 0) {
    return "UNKNOWN";
  }

  float ratio = (float)R / G;

  Serial.print("R/G = ");
  Serial.println(ratio);

  if (ratio < 1.10) {
    return "GREEN";
  }

  if (ratio > 1.10) {
    return "RED";
  }

  return "UNKNOWN";
}


// หยิบและปล่อยกล่อง
void sortBox(int basePosition) {

  int HOME_HOLD[4] = {
    340, 300, 300, 350
  };

  int BIN_HOME[4] = {
    basePosition, 300, 300, 350
  };

  int DROP[4] = {
    basePosition, 200, 365, 350
  };

  int RELEASE[4] = {
    basePosition, 200, 365, 307
  };

  // เข้าหยิบกล่อง
  moveArm(PICK);
  delay(300);

  // หนีบกล่อง
  moveArm(GRAB);
  delay(300);

  // ยกกล่องขึ้น
  moveArm(HOME_HOLD);
  delay(300);

  // หมุนไปยังช่องแยกสี
  moveArm(BIN_HOME);
  delay(300);

  // ลดแขนลง
  moveArm(DROP);
  delay(300);

  // ปล่อยกล่อง
  moveArm(RELEASE);
  delay(500);

  // กลับตำแหน่งเริ่มต้น
  moveArm(HOME);
  delay(300);
}


// รอจนกว่ากล่องจะออกจากเซนเซอร์
void waitForBoxRemoval() {

  while (digitalRead(IR_PIN) == LOW) {
    delay(100);
  }
}


void setup() {

  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);

  pinMode(PWMA, OUTPUT);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(STBY, OUTPUT);

  // เริ่มต้น PCA9685
  pwm.begin();
  pwm.setPWMFreq(50);

  // ตั้งแขนกลไว้ที่ HOME
  for (int i = 0; i < 4; i++) {
    pwm.setPWM(i, 0, HOME[i]);
    currentPos[i] = HOME[i];
  }

  delay(1000);

  // เริ่มต้นเซนเซอร์สี
  if (!tcs.begin()) {

    Serial.println("ไม่พบเซนเซอร์สี");

    while (1);
  }

  Serial.println("ระบบพร้อมทำงาน");

  // เริ่มสายพาน
  startConveyor();
}


void loop() {

  // ตรวจจับกล่องด้วย IR
  if (digitalRead(IR_PIN) == LOW) {

    delay(50);

    if (digitalRead(IR_PIN) == LOW) {

      // รอ 1 วินาที
      delay(WAIT_TIME);

      // หยุดสายพาน
      stopConveyor();

      // อ่านสี
      String color = readColor();

      Serial.print("Color: ");
      Serial.println(color);

      // แยกกล่องตามสี
      if (color == "GREEN") {

        sortBox(GREEN_BASE);

      }
      else if (color == "RED") {

        sortBox(RED_BASE);

      }
      else {

        Serial.println("ไม่สามารถระบุสีได้");
      }

      // รอให้กล่องออกจากเซนเซอร์
      waitForBoxRemoval();

      // เริ่มสายพานอีกครั้ง
      startConveyor();
    }
  }
}