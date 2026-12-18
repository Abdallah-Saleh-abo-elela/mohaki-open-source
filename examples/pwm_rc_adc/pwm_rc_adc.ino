// Task 1.6a: PWM on D9 into an external RC low-pass filter; A0 reads the filtered voltage.
void setup() {
  Serial.begin(9600);
  pinMode(9, OUTPUT);
  analogWrite(9, 128);
}

void loop() {
  Serial.println(analogRead(A0));
  delay(50);
}
