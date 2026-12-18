// Task 1.6a: D3 charges an external RC network whose capacitor sits on D2.
// INT0 (D2, RISING) fires when the capacitor voltage crosses the input threshold; the ISR sets D13.
void onRise() {
  digitalWrite(13, HIGH);
}

void setup() {
  pinMode(13, OUTPUT);
  pinMode(3, OUTPUT);
  digitalWrite(3, LOW);
  attachInterrupt(digitalPinToInterrupt(2), onRise, RISING);
  delay(5);
  digitalWrite(3, HIGH);
}

void loop() {
}
