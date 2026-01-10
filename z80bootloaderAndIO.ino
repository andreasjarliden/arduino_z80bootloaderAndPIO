// Wirering: <Z80 pin> = <Arduino pin>
// NOTE: Also wire Z80 gnd to Arduino GND
const int pioARdy = 2; // Z80 output
const int pioAStb = 3;
const int pioA0 = 4;
//        pioA1..7 = 5-11
const int pioBRdy = 12; // Z80 input
const int pioBStb = 13;

const int BUFFER_SIZE = 700;
const int STROBE_TIME = 50; // Only Guessed.
const int SETUP_TIME = 1000; // Only Guessed. Can probably be reduced.
int head;
int tail;
byte buffer[BUFFER_SIZE];

// Requires SafeString library. Install via Library Manager.
#include "BufferedOutput.h"
createBufferedOutput(output, 80, DROP_UNTIL_EMPTY);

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
  output.connect(Serial);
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
  delayMicroseconds(STROBE_TIME);
  digitalWrite(pioBStb, HIGH);
  delayMicroseconds(STROBE_TIME);
}

void strobeDataRead() {
  // TODO duplication
  digitalWrite(pioAStb, LOW);
  delayMicroseconds(STROBE_TIME);
  digitalWrite(pioAStb, HIGH);
  delayMicroseconds(STROBE_TIME);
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
  if (((head + 1) % BUFFER_SIZE) == tail) {
    output.print("FULL!");
    return true;
  }
  else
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
    delayMicroseconds(SETUP_TIME); // Must have a small setup time
    strobeDataToSend();
    tail = (tail + 1) % BUFFER_SIZE;
}

bool isZ80Ready() {
    return digitalRead(pioBRdy) == HIGH;
}

void readZ80Byte() {
    // Data from Z80 PIO only allowed on bus when ASTB is low
    digitalWrite(pioAStb, LOW);
    delayMicroseconds(SETUP_TIME);
    byte b = inputByte();
    delayMicroseconds(SETUP_TIME); // TODO needed?
    digitalWrite(pioAStb, HIGH);
    delayMicroseconds(SETUP_TIME);
    output.write(b);
}

bool z80DataAvailable() {
    return digitalRead(pioARdy) == HIGH;
}

void loop() {
  static int i = 0;
  output.nextByteOut();

  // Only transfer one byte at the time to/from the Z80 to avoid blocking.
  // The USB-serial input has a 64 byte import buffer that can overflow otherwise.
  // The serial input we consume as much as possible as the z80 parallell connection has flow control.

  while (!bufferFull() && Serial.available()) {
    readSerialByte();
  }

  if (!bufferEmpty() && isZ80Ready()) {
      writeByteToZ80();
  }

  if (z80DataAvailable()) {
      readZ80Byte();
  }
}