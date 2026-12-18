void setup() {
  Serial.begin(9600);
}

void loop() {
  // Sampling period is ~100 ms: delay(100) plus the analogRead(A0) ADC conversion and Serial.println print time.
  int value = analogRead(A0);
  Serial.println(value);
  delay(100);
}
