// Task 1.6d fixture: an autonomous sketch for the web workbench tests. An HD44780 character LCD behind a PCF8574 I2C
// backpack at address 0x27, driven at register level (TWI registers; no Wire, no LiquidCrystal) and initialised to the
// 4-bit interface as in the HD44780 datasheet (figure 24). Nothing arrives on the serial port.
//
// Row 0 holds the text "ProtoGuard". Row 1 is refreshed every 100 ms with the reading of analog input A0: the 10-bit
// count, and the voltage that count means with the 5 V reference this sketch assumes, shown as degrees with one decimal
// for a sensor at 10 mV per degree (an LM35 on A0), for example "A0=0069 T=33.7C".
//
// Expander bits as on the usual backpack: P0 RS, P1 R/W, P2 E, P3 backlight, P4..P7 DB4..DB7.

static const uint8_t RS = 0x01;
static const uint8_t EN = 0x04;
static const uint8_t ADDRESS = 0x27;
static const uint8_t BACKLIGHT = 0x08;

static uint8_t twiWait() {
  while (!(TWCR & _BV(TWINT))) {
  }
  return TWSR & 0xF8;
}

static bool twiOpen(uint8_t addressByte) {
  TWCR = _BV(TWINT) | _BV(TWSTA) | _BV(TWEN);
  uint8_t s = twiWait();
  if (s != 0x08 && s != 0x10) return false;
  TWDR = addressByte;
  TWCR = _BV(TWINT) | _BV(TWEN);
  s = twiWait();
  return s == 0x18 || s == 0x40;
}

static bool twiPut(uint8_t b) {
  TWDR = b;
  TWCR = _BV(TWINT) | _BV(TWEN);
  return twiWait() == 0x28;
}

static void twiClose() {
  TWCR = _BV(TWINT) | _BV(TWEN) | _BV(TWSTO);
  while (TWCR & _BV(TWSTO)) {
  }
}

// One transaction: START, address, the bytes in order, STOP.
static void expanderWrite(const uint8_t *bytes, uint8_t n) {
  if (!twiOpen((uint8_t)(ADDRESS << 1))) {
    twiClose();
    return;
  }
  for (uint8_t i = 0; i < n; i++) {
    if (!twiPut(bytes[i])) break;
  }
  twiClose();
}

static void sendNibble(uint8_t nibble, uint8_t rs) {
  uint8_t base = (uint8_t)((nibble << 4) | BACKLIGHT | rs);
  uint8_t seq[3] = {base, (uint8_t)(base | EN), base};
  expanderWrite(seq, 3);
}

static void sendByte(uint8_t value, uint8_t rs) {
  sendNibble(value >> 4, rs);
  sendNibble(value & 0x0F, rs);
  if (rs == 0 && (value & 0xFC) == 0) {
    delayMicroseconds(2000);  // clear and home: 1.52 ms busy
  } else {
    delayMicroseconds(50);  // other instructions and data: 37 us busy
  }
}

static void initController() {
  uint8_t idle = BACKLIGHT;
  expanderWrite(&idle, 1);
  delay(50);
  sendNibble(0x3, 0);
  delay(5);
  sendNibble(0x3, 0);
  delayMicroseconds(150);
  sendNibble(0x3, 0);
  delayMicroseconds(150);
  sendNibble(0x2, 0);
  delayMicroseconds(150);
  sendByte(0x28, 0);  // 4-bit interface, two lines, 5x8 font
  sendByte(0x0C, 0);  // display on, cursor off, blink off
  sendByte(0x01, 0);  // clear
  sendByte(0x06, 0);  // entry mode: address counter increments, no shift
}

static void moveTo(uint8_t ddramAddress) {
  sendByte((uint8_t)(0x80 | ddramAddress), 0);
}

static void writeText(const char *text) {
  for (; *text != 0; text++) sendByte((uint8_t)*text, RS);
}

void setup() {
  PORTC |= _BV(PC4) | _BV(PC5);
  TWSR = 0;
  TWBR = 72;  // 100 kHz at 16 MHz
  TWCR = _BV(TWEN);
  initController();
  moveTo(0x00);
  writeText("ProtoGuard");
}

void loop() {
  uint16_t count = analogRead(A0);
  uint16_t mv = (uint16_t)(((uint32_t)count * 5000UL) / 1023UL);
  uint16_t tenths = mv;  // 10 mV per degree: millivolts are tenths of a degree
  char row[17];
  uint8_t i = 0;
  row[i++] = 'A';
  row[i++] = '0';
  row[i++] = '=';
  row[i++] = (char)('0' + (count / 1000) % 10);
  row[i++] = (char)('0' + (count / 100) % 10);
  row[i++] = (char)('0' + (count / 10) % 10);
  row[i++] = (char)('0' + count % 10);
  row[i++] = ' ';
  row[i++] = 'T';
  row[i++] = '=';
  uint16_t whole = tenths / 10;
  if (whole >= 100) row[i++] = (char)('0' + (whole / 100) % 10);
  if (whole >= 10) row[i++] = (char)('0' + (whole / 10) % 10);
  row[i++] = (char)('0' + whole % 10);
  row[i++] = '.';
  row[i++] = (char)('0' + tenths % 10);
  row[i++] = 'C';
  while (i < 16) row[i++] = ' ';
  row[16] = 0;
  moveTo(0x40);
  writeText(row);
  delay(100);
}
