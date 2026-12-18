void setup() {
  Serial1.begin(9600);
}

void loop() {
  while (Serial1.available() > 0) {
    int incoming = Serial1.read();
    Serial1.write((uint8_t)incoming);
  }
}
