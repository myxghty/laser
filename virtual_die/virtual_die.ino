#include <Wire.h>

const int MPU = 0x68;
const float SHAKE_G = 2.0;
const float CALM_G = 1.3;
const unsigned long CALM_TIME = 400;
const int SHAKE_COUNT = 3;
const unsigned long JOLT_WINDOW = 600;

const char *FACES[6][5] = {
  {"+-------+", "|       |", "|   o   |", "|       |", "+-------+"},
  {"+-------+", "| o     |", "|       |", "|     o |", "+-------+"},
  {"+-------+", "| o     |", "|   o   |", "|     o |", "+-------+"},
  {"+-------+", "| o   o |", "|       |", "| o   o |", "+-------+"},
  {"+-------+", "| o   o |", "|   o   |", "| o   o |", "+-------+"},
  {"+-------+", "| o   o |", "| o   o |", "| o   o |", "+-------+"},
};

const int MIN_SIDES = 2;
const int MAX_SIDES = 1000;
int sides = 6;

bool shaking = false;
unsigned long calmSince = 0;
int jolts = 0;
unsigned long firstJolt = 0;
unsigned long lastErrorPrint = 0;

void writeReg(byte reg, byte val) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

bool readRegs(byte reg, byte *buf, int count) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  byte err = Wire.endTransmission();
  if (err != 0) return false;
  int got = Wire.requestFrom(MPU, count);
  if (got != count) return false;
  for (int i = 0; i < count; i++) buf[i] = Wire.read();
  return true;
}

void recover() {
  if (millis() - lastErrorPrint > 1000) {
    lastErrorPrint = millis();
  }
  writeReg(0x6B, 0x00);
  jolts = 0;
}

void showPrompt() {
  Serial.printf("\nShake to roll a d%d!  (type a number from %d to %d to change the dice)\n",
                sides, MIN_SIDES, MAX_SIDES);
}

void showRoll() {
  int n = esp_random() % sides + 1;
  Serial.printf("\n\n  You rolled a d%d:\n", sides);

  if (sides == 6) {
    for (int line = 0; line < 5; line++) Serial.printf("  %s\n", FACES[n - 1][line]);
    Serial.printf("      %d\n", n);
  } else {
    Serial.println("  +-------+");
    Serial.println("  |       |");
    Serial.printf("  | %4d  |\n", n);
    Serial.println("  |       |");
    Serial.println("  +-------+");
  }
  showPrompt();
}

void checkInput() {
  if (!Serial.available()) return;
  String text = Serial.readStringUntil('\n');
  text.trim();
  if (text.length() == 0) return;

  int value = text.toInt();
  if (value >= MIN_SIDES && value <= MAX_SIDES) {
    sides = value;
    Serial.printf("OK, now rolling a d%d\n", sides);
  } else {
    Serial.printf("\"%s\" isn't a valid dice size. Type a number from %d to %d.\n",
                  text.c_str(), MIN_SIDES, MAX_SIDES);
  }
  showPrompt();
}


void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(100);
  writeReg(0x6B, 0x00);
  delay(100);

  byte id;
  if (readRegs(0x75, &id, 1)) Serial.printf("WHO_AM_I = 0x%02X (expect 0x70)\n", id);
  showPrompt();
}

void loop() {
  
  checkInput();

  byte d[6];
  if (!readRegs(0x3B, d, 6)) {
    recover();
    delay(500);
    return;
  }

  int16_t ax = (d[0] << 8) | d[1];
  int16_t ay = (d[2] << 8) | d[3];
  int16_t az = (d[4] << 8) | d[5];
  float g = sqrt((float)ax * ax + (float)ay * ay + (float)az * az) / 16384.0;

  if (g > SHAKE_G) {
    if (jolts == 0 || millis() - firstJolt > JOLT_WINDOW) {
      jolts = 0;
      firstJolt = millis();
    }
    jolts++;
  }

  if (jolts >= SHAKE_COUNT && g > SHAKE_G) {
    if (!shaking) Serial.println("Shaking...");
    shaking = true;
    calmSince = millis();
  } else if (shaking && g < CALM_G) {
    if (millis() - calmSince > CALM_TIME) {
      shaking = false;
      jolts = 0;
      showRoll();
    }
  } else if (shaking && g >= CALM_G) {
    calmSince = millis();
  }

  delay(20);
}