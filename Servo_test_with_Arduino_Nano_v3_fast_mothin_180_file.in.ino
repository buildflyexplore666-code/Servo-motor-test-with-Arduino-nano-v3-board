#include <Servo.h>

const int SERVO_PIN = 10;

const int MIN_ANGLE = 0;
const int CENTER_ANGLE = 90;
const int MAX_ANGLE = 180;


const int STEP_DELAY = 1;

Servo testServo;

void setup() {
  Serial.begin(9600);
  testServo.attach(SERVO_PIN, 500, 2400);

  testServo.write(90);
  Serial.println("0 to 180 deg Smooth Test Started");
  delay(100);
}

void loop() {
  
  for (int angle = MIN_ANGLE; angle <= MAX_ANGLE; angle++) {
    testServo.write(angle);
    delay(STEP_DELAY);
  }


  for (int angle = MAX_ANGLE; angle >= MIN_ANGLE; angle--) {
    testServo.write(angle);
    delay(STEP_DELAY);
  }
}