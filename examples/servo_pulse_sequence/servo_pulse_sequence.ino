// Task 1.6c item S: hobby-servo pulses on D9 from Timer1 hardware PWM (the same 50 Hz frame and
// 0.5 us resolution the Servo library uses, without it: the isolated toolchain has no Servo library).
// Fast PWM mode 14, TOP = ICR1 = 39999, prescaler 8: 0.5 us per tick, 20 ms period. OC1A (D9) is
// high for OCR1A + 1 ticks, so OCR1A = 2 * us - 1 gives a pulse of exactly `us` microseconds.
// Sequence: 1000 us, 1500 us, 2000 us, 1000 us for 600 ms each, then the pulses stop (D9 low) after a whole pulse.

static void pulseUs(unsigned int us) {
  OCR1A = 2 * us - 1;
}

void setup() {
  pinMode(9, OUTPUT);
  digitalWrite(9, LOW);
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  ICR1 = 39999;
  pulseUs(1000);
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS11);
  delay(600);
  pulseUs(1500);
  delay(600);
  pulseUs(2000);
  delay(600);
  pulseUs(1000);
  delay(600);
  // Stop between pulses, so the last pulse is not cut short: wait for the next frame's pulse to end.
  while (TCNT1 > OCR1A) {
  }
  while (TCNT1 <= OCR1A) {
  }
  TCCR1A = 0;
  digitalWrite(9, LOW);
}

void loop() {
}
