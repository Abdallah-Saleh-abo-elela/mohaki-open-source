#include <Wire.h>

// Probes a device that is present (0x42) and one that is absent (0x43), writes register 0x10,
// then reads it back through a repeated START. Prints "<present>,<absent>,<value>".
void setup() {
  Serial.begin(9600);
  Wire.begin();

  Wire.beginTransmission(0x42);
  byte present = Wire.endTransmission();

  Wire.beginTransmission(0x43);
  byte absent = Wire.endTransmission();

  Wire.beginTransmission(0x42);
  Wire.write(0x10);
  Wire.write(0x5A);
  Wire.endTransmission();

  Wire.beginTransmission(0x42);
  Wire.write(0x10);
  Wire.endTransmission(false);
  Wire.requestFrom(0x42, 1);
  int value = Wire.available() ? Wire.read() : -1;

  Serial.print(present);
  Serial.print(',');
  Serial.print(absent);
  Serial.print(',');
  Serial.println(value);
}

void loop() {
}
