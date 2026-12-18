// Reads A1 against each ADC reference. The first read after a reference change is discarded,
// as the datasheet advises. Prints one line per reference: DEFAULT (AVCC), INTERNAL, EXTERNAL (AREF).
int readA1() {
  analogRead(A1);
  return analogRead(A1);
}

void setup() {
  Serial.begin(9600);
  analogReference(DEFAULT);
  Serial.println(readA1());
  analogReference(INTERNAL);
  Serial.println(readA1());
  analogReference(EXTERNAL);
  Serial.println(readA1());
}

void loop() {
}
