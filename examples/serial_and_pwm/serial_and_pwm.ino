// Keeps USART0 transmitting while Timer1 (D9) and Timer0 (D5) run PWM.
void setup() {
  Serial.begin(9600);
  analogWrite(9, 100);
  analogWrite(5, 200);
}

void loop() {
  Serial.println("tick");
}
