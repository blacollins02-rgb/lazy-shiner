#include <AccelStepper.h>
#include "HX711.h"

// ---------- Settings you change ----------
const float TARGET_GRAMS = 350.0;   // weight to collect per jar
const float CAL_FACTOR   = 420.0;   // from the calibration sketch

// ---------- Fixed settings ----------
const int  NUM_JARS      = 8;
const long STEPS_PER_REV = 3200;                    // 200-step motor x 1/16
const long STEPS_PER_JAR = STEPS_PER_REV / NUM_JARS; // 400 steps = 45 degrees
const float MAX_SPEED    = 300;  // steps per second (slow = no sloshing)
const float ACCEL        = 100;  // steps per second squared

const int STEP_PIN = 2, DIR_PIN = 3, EN_PIN = 4;
const int HOME_PIN = 5, BUTTON_PIN = 6, BUZZER_PIN = 7;
const int HX_DT = A1, HX_SCK = A0;

AccelStepper motor(AccelStepper::DRIVER, STEP_PIN, DIR_PIN);
HX711 scale;

int jar = 0;           // 0 to 7, the jar under the spout
float zeroGrams = 0;   // reading right after the last turn
unsigned long lastPrint = 0;

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH); delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void alarmForever(const char* why) {
  digitalWrite(EN_PIN, HIGH);   // motor off
  Serial.print("ALARM: "); Serial.println(why);
  while (true) { beep(300); delay(300); }  // until you press reset
}

float readGrams() {
  unsigned long start = millis();
  while (!scale.is_ready()) {
    if (millis() - start > 2000) alarmForever("scale not responding");
  }
  return scale.get_units(5);
}

bool atHome() { return digitalRead(HOME_PIN) == LOW; }

void waitForButton() {
  while (digitalRead(BUTTON_PIN) == HIGH) {}
  delay(50);
  while (digitalRead(BUTTON_PIN) == LOW) {}
}

void findHome() {
  motor.setSpeed(150);
  long steps = 0;
  while (!atHome()) {
    if (motor.runSpeed()) steps++;
    if (steps > STEPS_PER_REV + 200) alarmForever("home switch not found");
  }
  motor.setCurrentPosition(0);
  delay(2000);
}

void nextJar() {
  motor.move(STEPS_PER_JAR);
  while (motor.distanceToGo() != 0) motor.run();
  delay(2000);   // let the jars settle before weighing
}

void setup() {
  Serial.begin(9600);
  pinMode(EN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(HOME_PIN, INPUT_PULLUP);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(EN_PIN, LOW);   // motor on

  scale.begin(HX_DT, HX_SCK);
  scale.set_scale(CAL_FACTOR);
  motor.setMaxSpeed(MAX_SPEED);
  motor.setAcceleration(ACCEL);

  Serial.println("Load empty jars, then press start.");
  waitForButton();
  findHome();
  jar = 0;
  zeroGrams = readGrams();
  beep(100);
  Serial.println("Filling jar 1");
}

void loop() {
  float added = readGrams() - zeroGrams;

  if (millis() - lastPrint > 2000) {
    Serial.print("Jar "); Serial.print(jar + 1);
    Serial.print(": "); Serial.print(added, 0); Serial.println(" g");
    lastPrint = millis();
  }

  if (added < -50) alarmForever("weight dropped, was a jar bumped or removed?");

  if (added >= TARGET_GRAMS) {
    if (jar == NUM_JARS - 1) alarmForever("all jars full");

    nextJar();
    jar++;

    if (jar == 1 && atHome()) alarmForever("turntable did not move");

    zeroGrams = readGrams();
    Serial.print("Filling jar "); Serial.println(jar + 1);
    if (jar == NUM_JARS - 1) { beep(150); delay(150); beep(150); delay(150); beep(150); }
  }
}
