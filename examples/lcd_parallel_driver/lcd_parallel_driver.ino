// Task 1.6d fixture: an HD44780 character LCD on its 16-pin parallel interface, 4-bit or 8-bit, driven at
// register level (port registers; no LiquidCrystal) by a byte script read from the serial port at 9600 baud.
//
// Wiring: RS = D12, R/W = D10, E = D11, DB4..DB7 = D4..D7 (PD4..PD7), DB0..DB3 = A0..A3 (PC0..PC3, 8-bit only).
//
// The script is pairs of bytes, an operation and its argument:
//   'm' x  interface width: 4 or 8 (default 4); send before 'i'
//   'i' x  initialise the controller (datasheet figures 23 and 24); x is the last function set, e.g. 0x28 or 0x38
//   'c' x  instruction x (RS = 0)
//   'd' x  data byte x (RS = 1)
//   'w' x  wait x milliseconds
//   'n' x  bit 0: no wait after a write; bit 1: never raise E
//   'r' x  read a byte from the controller and send it to the serial port (x = 0 busy flag and address, x = 1 data)
//   'q' x  instruction x, then at once read the busy flag and address and send it to the serial port
//   '?' x  send x back to the serial port (marks that every earlier operation has run)

static const uint8_t RS = _BV(PB4);
static const uint8_t RW = _BV(PB2);
static const uint8_t EN = _BV(PB3);

static bool wide = false;
static bool noWait = false;
static bool noEnable = false;

static void busOutput() {
  DDRD |= 0xF0;
  if (wide) DDRC |= 0x0F;
}

static void busInput() {
  DDRD &= 0x0F;
  PORTD &= 0x0F;
  if (wide) {
    DDRC &= 0xF0;
    PORTC &= 0xF0;
  }
}

static void driveBus(uint8_t value) {
  PORTD = (PORTD & 0x0F) | (value & 0xF0);
  if (wide) PORTC = (PORTC & 0xF0) | (value & 0x0F);
}

static void pulse() {
  if (noEnable) return;
  PORTB |= EN;
  delayMicroseconds(2);
  PORTB &= ~EN;
  delayMicroseconds(2);
}

static void select(uint8_t rs) {
  PORTB = (PORTB & ~(RS | RW | EN)) | (rs != 0 ? RS : 0);
}

static void writeByte(uint8_t value, uint8_t rs) {
  busOutput();
  select(rs);
  if (wide) {
    driveBus(value);
    pulse();
  } else {
    driveBus(value & 0xF0);
    pulse();
    driveBus((uint8_t)(value << 4));
    pulse();
  }
  if (noWait) return;
  if (rs == 0 && (value & 0xFC) == 0) {
    delayMicroseconds(2000);  // clear and home: 1.52 ms busy
  } else {
    delayMicroseconds(50);  // other instructions and data: 37 us busy
  }
}

// A lone high nibble, used by the 4-bit start-up sequence.
static void writeHighNibble(uint8_t nibble) {
  busOutput();
  select(0);
  driveBus((uint8_t)(nibble << 4));
  pulse();
}

static uint8_t readFromController(uint8_t rs) {
  busInput();
  select(rs);
  PORTB |= RW;
  uint8_t value = 0;
  if (wide) {
    PORTB |= EN;
    delayMicroseconds(2);
    value = (PIND & 0xF0) | (PINC & 0x0F);
    PORTB &= ~EN;
    delayMicroseconds(2);
  } else {
    PORTB |= EN;
    delayMicroseconds(2);
    value = PIND & 0xF0;
    PORTB &= ~EN;
    delayMicroseconds(2);
    PORTB |= EN;
    delayMicroseconds(2);
    value |= PIND >> 4;
    PORTB &= ~EN;
    delayMicroseconds(2);
  }
  PORTB &= ~RW;
  busOutput();
  return value;
}

static void initController(uint8_t functionSet) {
  busOutput();
  select(0);
  delay(50);
  if (wide) {
    for (uint8_t i = 0; i < 3; i++) {
      driveBus(0x30);
      pulse();
      if (i == 0) {
        delay(5);
      } else {
        delayMicroseconds(150);
      }
    }
  } else {
    writeHighNibble(0x3);
    delay(5);
    writeHighNibble(0x3);
    delayMicroseconds(150);
    writeHighNibble(0x3);
    delayMicroseconds(150);
    writeHighNibble(0x2);
    delayMicroseconds(150);
  }
  writeByte(functionSet, 0);
}

static uint8_t waitByte() {
  while (Serial.available() == 0) {
  }
  return (uint8_t)Serial.read();
}

void setup() {
  Serial.begin(9600);
  DDRB |= RS | RW | EN;
  PORTB &= ~(RS | RW | EN);
  busOutput();
}

void loop() {
  uint8_t op = waitByte();
  uint8_t x = waitByte();
  switch (op) {
    case 'm':
      wide = x == 8;
      busOutput();
      break;
    case 'i':
      initController(x);
      break;
    case 'c':
      writeByte(x, 0);
      break;
    case 'd':
      writeByte(x, 1);
      break;
    case 'w':
      delay(x);
      break;
    case 'n':
      noWait = (x & 1) != 0;
      noEnable = (x & 2) != 0;
      break;
    case 'r':
      Serial.write(readFromController(x != 0 ? 1 : 0));
      break;
    case 'q':
      writeByte(x, 0);
      Serial.write(readFromController(0));
      break;
    case '?':
      Serial.write(x);
      break;
  }
}
