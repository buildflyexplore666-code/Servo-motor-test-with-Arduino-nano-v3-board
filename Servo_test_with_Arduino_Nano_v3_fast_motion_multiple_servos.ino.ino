#include <Arduino.h>
#include <Servo.h>

// ---------------- Pin Configuration ----------------
static const uint8_t LEFT_SERVO_PIN  = 9;
static const uint8_t RIGHT_SERVO_PIN = 10;

// ---------------- Speed, Angle & Movement Controls ----------------
static const float FLAP_SPEED_HZ    = 2.5f;  // Wing flap speed in Hz (0.5 = slow, 6.0 = fast)
static const int   CENTER_ANGLE     = 90;    // Base neutral wing angle in degrees (20..160)
static const int   FLAP_AMPLITUDE   = 90;    // Wing swing angle up/down from center (0..65)
static const int   LEFT_TRIM_DEG    = 0;     // Left servo angle offset (-20..+20)
static const int   RIGHT_TRIM_DEG   = 0;     // Right servo angle offset (-20..+20)
static const float TURN_DIFF_DEG    = 8.0f;  // Differential swing between left and right (-25..+25)
static const float WAVE_SHARPNESS   = 1.0f;  // 1.0 = smooth sine, >1.0 = snappier flap, <1.0 = softer glide

// Movement modes:
// 0 = Normal flapping (sine/shaped wave with optional left/right turn difference)
// 1 = Alternating flap (left and right wings move opposite to each other)
// 2 = Hold steady at CENTER_ANGLE + trim (no flapping, good for angle calibration)
static const uint8_t MOVEMENT_MODE  = 0;

Servo leftServo;
Servo rightServo;

float phase = 0.0f;
uint32_t lastMicros = 0;

// Shapes a sine wave (-1.0..+1.0) while keeping sign and smooth motion
float shapeWave(float rawSin, float sharpness) {
  float clampedSharpness = constrain(sharpness, 0.3f, 3.0f);
  float mag = powf(fabsf(rawSin), 1.0f / clampedSharpness);
  return (rawSin >= 0.0f) ? mag : -mag;
}

void setup() {
  leftServo.attach(LEFT_SERVO_PIN);
  rightServo.attach(RIGHT_SERVO_PIN);

  int initLeft  = constrain(CENTER_ANGLE + LEFT_TRIM_DEG, 10, 180);
  int initRight = constrain(CENTER_ANGLE + RIGHT_TRIM_DEG, 10, 180);

  leftServo.write(initLeft);
  rightServo.write(initRight);

  delay(500);
  lastMicros = micros();
}

void loop() {
  uint32_t nowMicros = micros();
  float dt = (float)(nowMicros - lastMicros) / 1000000.0f;
  lastMicros = nowMicros;

  if (dt <= 0.0f || dt > 0.1f) {
    dt = 0.01f;
  }

  int leftTarget  = CENTER_ANGLE + LEFT_TRIM_DEG;
  int rightTarget = CENTER_ANGLE + RIGHT_TRIM_DEG;

  if (MOVEMENT_MODE == 2) {
    // Hold steady angle for centering / horn alignment
    phase = 0.0f;
  } else {
    float safeSpeedHz = max(0.0f, FLAP_SPEED_HZ);
    phase += 2.0f * PI * safeSpeedHz * dt;
    if (phase >= 2.0f * PI) {
      phase -= 2.0f * PI;
    }

    float safeAmp = (float)constrain(FLAP_AMPLITUDE, 0, 90);
    float leftWave  = shapeWave(sinf(phase), WAVE_SHARPNESS);
    float rightWave = (MOVEMENT_MODE == 1)
                        ? shapeWave(sinf(phase + PI), WAVE_SHARPNESS)
                        : shapeWave(sinf(phase), WAVE_SHARPNESS);

    float leftMotion  = leftWave * (safeAmp + TURN_DIFF_DEG);
    float rightMotion = rightWave * (safeAmp - TURN_DIFF_DEG);

    leftTarget  = (int)lroundf((float)CENTER_ANGLE + (float)LEFT_TRIM_DEG + leftMotion);
    rightTarget = (int)lroundf((float)CENTER_ANGLE + (float)RIGHT_TRIM_DEG + rightMotion);
  }

  leftTarget  = constrain(leftTarget, 10, 180);
  rightTarget = constrain(rightTarget, 10, 180);

  leftServo.write(leftTarget);
  rightServo.write(rightTarget);
}
