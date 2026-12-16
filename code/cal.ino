#include "HX711.h"
HX711 scale;

void setup() {
  Serial.begin(9600);
  scale.begin(A1, A0);  // DT, SCK
  Serial.println("Empty turntable. Zeroing in 5 seconds...");
  delay(5000);
  scale.tare(20);
  Serial.println("Put a jar of water you weighed on a kitchen scale on the turntable. Reading in 15 seconds...");
  delay(15000);
  long raw = scale.get_value(20);
  Serial.print("Raw reading: ");
  Serial.println(raw);
  Serial.println("CAL_FACTOR = raw reading / weight in grams");
}

void loop() {}
