#include <SPI.h>

// Exchanges two bytes with the device selected by D10 and prints the bytes received: "<a>,<b>".
void setup() {
  Serial.begin(9600);
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  SPI.begin();
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(10, LOW);
  byte a = SPI.transfer(0xA5);
  byte b = SPI.transfer(0x3C);
  digitalWrite(10, HIGH);
  SPI.endTransaction();
  Serial.print(a);
  Serial.print(',');
  Serial.println(b);
}

void loop() {
}
