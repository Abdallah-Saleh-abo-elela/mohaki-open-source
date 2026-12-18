// Task 1.6d fixture: an HD44780 character LCD behind a PCF8574 I2C backpack, driven at register level
// (TWI registers; no Wire, no LiquidCrystal) by a byte script read from the serial port at 9600 baud.
//
// The script is pairs of bytes, an operation and its argument:
//   'a' x  7-bit I2C address of the expander (default 0x27)
//   'i' x  initialise the controller to the 4-bit interface (datasheet figure 24); x is the last function set, e.g. 0x28
//   'c' x  instruction x (RS = 0)
//   'd' x  data byte x (RS = 1)
//   'w' x  wait x milliseconds
//   'b' x  backlight bit P3: 0 off, 1 on
//   'n' x  bit 0: no wait after a write; bit 1: never raise E
//   's' x  write the raw byte x to the expander, as it is
//   'r' x  read a byte from the controller and send it to the serial port (x = 0 busy flag and address, x = 1 data)
//   'q' x  instruction x, then at once read the busy flag and address and send it to the serial port
//   '?' x  send the number of bytes the expander did not acknowledge
//
// Expander bits as on the usual backpack: P0 RS, P1 R/W, P2 E, P3 backlight, P4..P7 DB4..DB7.

static const uint8_t RS = 0x01;
static const uint8_t RW = 0x02;
static const uint8_t EN = 0x04;

static uint8_t address = 0x27;
static uint8_t backlight = 0x08;
static bool noWait = false;
static bool noEnable = false;
static uint8_t nacks = 0;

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
  if (!twiOpen((uint8_t)(address << 1))) {
    nacks++;
    twiClose();
    return;
  }
  for (uint8_t i = 0; i < n; i++) {
    if (!twiPut(bytes[i])) {
      nacks++;
      break;
    }
  }
  twiClose();
}

static uint8_t expanderRead() {
  uint8_t value = 0xFF;
  if (twiOpen((uint8_t)((address << 1) | 1))) {
    TWCR = _BV(TWINT) | _BV(TWEN);  // one byte, answered with NACK
    if (twiWait() == 0x58) {
      value = TWDR;
    } else {
      nacks++;
    }
  } else {
    nacks++;
  }
  twiClose();
  return value;
}

static void sendNibble(uint8_t nibble, uint8_t rs) {
  uint8_t base = (uint8_t)((nibble << 4) | backlight | rs);
  if (noEnable) {
    expanderWrite(&base, 1);
    return;
  }
  uint8_t seq[3] = {base, (uint8_t)(base | EN), base};
  expanderWrite(seq, 3);
}

static void sendByte(uint8_t value, uint8_t rs) {
  sendNibble(value >> 4, rs);
  sendNibble(value & 0x0F, rs);
  if (noWait) return;
  if (rs == 0 && (value & 0xFC) == 0) {
    delayMicroseconds(2000);  // clear and home: 1.52 ms busy
  } else {
    delayMicroseconds(50);  // other instructions and data: 37 us busy
  }
}

static uint8_t readNibble(uint8_t rs) {
  uint8_t base = (uint8_t)(0xF0 | backlight | rs | RW);  // RW high, DB4..DB7 released
  uint8_t seq[2] = {base, (uint8_t)(base | EN)};
  expanderWrite(seq, 2);
  uint8_t port = expanderRead();
  expanderWrite(&base, 1);
  return port >> 4;
}

static uint8_t readByteFromController(uint8_t rs) {
  uint8_t hi = readNibble(rs);
  uint8_t lo = readNibble(rs);
  uint8_t idle = (uint8_t)(0xF0 | backlight);
  expanderWrite(&idle, 1);
  return (uint8_t)((hi << 4) | lo);
}

static void initController(uint8_t functionSet) {
  uint8_t idle = backlight;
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
  sendByte(functionSet, 0);
}

static uint8_t waitByte() {
  while (Serial.available() == 0) {
  }
  return (uint8_t)Serial.read();
}

void setup() {
  Serial.begin(9600);
  PORTC |= _BV(PC4) | _BV(PC5);
  TWSR = 0;
  TWBR = 72;  // 100 kHz at 16 MHz
  TWCR = _BV(TWEN);
}

void loop() {
  uint8_t op = waitByte();
  uint8_t x = waitByte();
  switch (op) {
    case 'a':
      address = x & 0x7F;
      break;
    case 'i':
      initController(x);
      break;
    case 'c':
      sendByte(x, 0);
      break;
    case 'd':
      sendByte(x, RS);
      break;
    case 'w':
      delay(x);
      break;
    case 'b':
      backlight = x != 0 ? 0x08 : 0x00;
      expanderWrite(&backlight, 1);
      break;
    case 'n':
      noWait = (x & 1) != 0;
      noEnable = (x & 2) != 0;
      break;
    case 's':
      expanderWrite(&x, 1);
      break;
    case 'r':
      Serial.write(readByteFromController(x != 0 ? RS : 0));
      break;
    case 'q':
      sendByte(x, 0);
      Serial.write(readByteFromController(0));
      break;
    case '?':
      Serial.write(nacks);
      break;
  }
}
