// Wirering: <Z80 pin> = <Arduino pin>
// NOTE: Also wire Z80 gnd to Arduino GND
const int pioARdy = 2; // Z80 output
const int pioAStb = 3;
const int pioA0 = 4;
//        pioA1..7 = 5-11
const int pioBRdy = 12; // Z80 input
const int pioBStb = 13;

const int BUFFER_SIZE = 1024;
int head;
int tail;
byte buffer[BUFFER_SIZE];

void configureDataLinesForOutput() {
  for (int i = 0; i < 8; ++i)
    pinMode(pioA0 + i, OUTPUT);
}


void configureDataLinesForInput() {
  for (int i = 0; i < 8; ++i)
    pinMode(pioA0 + i, INPUT);
}

void setup() {
  Serial.begin(9600);
  pinMode(pioARdy, INPUT);
  pinMode(pioBRdy, INPUT);
  pinMode(pioAStb, OUTPUT);
  pinMode(pioBStb, OUTPUT);
  configureDataLinesForInput();
  digitalWrite(pioAStb, HIGH);
  digitalWrite(pioBStb, HIGH);
  head = 0;
  tail = 0;
  delay(10);
  Serial.println("Setup complete");
}

void strobeDataToSend() {
  digitalWrite(pioBStb, LOW);
  delay(1);
  digitalWrite(pioBStb, HIGH);
  delay(1);
}

void strobeDataRead() {
  // TODO duplication
  digitalWrite(pioAStb, LOW);
  delay(1);
  digitalWrite(pioAStb, HIGH);
  delay(1);
}

void outputByte(byte bitValue) {
    configureDataLinesForOutput();
    for (int i = 0; i < 8; ++i) {
        byte v = bitValue & 1;
        digitalWrite(pioA0 + i, v);
        bitValue = bitValue >> 1;
    }
    configureDataLinesForInput();
}

byte inputByte() {
    configureDataLinesForInput();
    byte b = 0;
    for (int i = 0; i < 8; ++i) {
        b |= digitalRead(pioA0 + i) << i;
    }
    return b;
}

bool bufferFull() {
    // TODO implement
    return false;
}

bool bufferEmpty() {
    return head == tail;
}

void readSerialByte() {
    byte b = Serial.read();
    buffer[head] = b;
    head = (head + 1) % BUFFER_SIZE;
}

void writeByteToZ80() {
    byte b = buffer[tail];
    outputByte(b);
    delay(1); // Must have a small setup time
    strobeDataToSend();
    tail = (tail + 1) % BUFFER_SIZE;
}

bool isZ80Ready() {
    return digitalRead(pioBRdy) == HIGH;
}

void readZ80Byte() {
    // Data from Z80 PIO only allowed on bus when ASTB is low
    digitalWrite(pioAStb, LOW);
    delay(1);
    byte b = inputByte();
    delay(1); // TODO needed?
    digitalWrite(pioAStb, HIGH);
    delay(1);
    Serial.write(b);
}

bool z80DataAvailable() {
    return digitalRead(pioARdy) == HIGH;
}

void loop() {
  static int i = 0;

  while (!bufferFull() && Serial.available()) {
      readSerialByte();
  }

  while (!bufferEmpty() && isZ80Ready()) {
      writeByteToZ80();
  }

  while (z80DataAvailable()) {
      readZ80Byte();
  }
}
