// Pip_BenchTest — breadboard test for every part of Pip, one sketch, driven from the Serial Monitor.
// Board: XIAO_ESP32S3. Serial Monitor: 115200 baud, line ending "Newline".
// Same pins as the PCB / Trackbot firmware, so every value you find here carries straight over.
//
// Commands (type and press Enter):
//   h         help                    i         I2C scan (expect 0x3C OLED, 0x29 ToF, 0x68 IMU)
//   o         OLED test pattern + eyes
//   f         ToF 8x8 stream          u         IMU stream (accel g, gyro deg/s)
//   a <p>     motor A power -1..1     b <p>     motor B power -1..1   (e.g. "a 0.3", "b -0.5")
//   ra / rb   ramp motor A / B slowly from 0 to full (note where it starts moving)
//   x         stop motors
//   90        type just a number 0-180 = servo to that angle (moves slowly). "s 90" also works   w  sweep servo between SERVO_LO..SERVO_HI
//   t         speaker tone sweep (simple PWM)   p   play purr clip (I2S PDM, same as firmware)
//   l         LED colour cycle          c         touch stream
//   Any key stops a stream.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP_I2S.h>
#include "sound_pip_purr.h"
#include <SparkFun_VL53L5CX_Library.h>   // plain include so the IDE finds the library
#define HAVE_TOF 1

// ---- pins (GPIO numbers, same as Trackbot/config.h) ----
#define PIN_SPK    1   // D0  PAM8302 A+
#define PIN_TOUCH  2   // D1  foil pad
#define PIN_LED    4   // D3  WS2812 data (330R near the LED)
#define PIN_SDA    5   // D4
#define PIN_SCL    6   // D5
#define PIN_MA1   43   // D6
#define PIN_MA2   44   // D7
#define PIN_MB1    7   // D8
#define PIN_MB2    8   // D9
#define PIN_SERVO  9   // D10

#define SERVO_LO   0   // measured: fork fully down
#define SERVO_HI  45   // measured: fork fully up
#define MOTOR_HZ 20000

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool servoOn = false;   // servo driven straight by LEDC (ESP32Servo does not build on core 4.x)
int servoNow = -1;
#ifdef HAVE_TOF
SparkFun_VL53L5CX tof; bool tofOk = false;
VL53L5CX_ResultsData tofData;
#endif

bool keyHit() { if (Serial.available()) { while (Serial.available()) Serial.read(); return true; } return false; }

// ---------------- I2C ----------------
void i2cScan() {
  Serial.println("I2C scan on SDA=D4, SCL=D5:");
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  found 0x%02X %s\n", a, a == 0x3C ? "(OLED)" : a == 0x29 ? "(ToF)" : a == 0x68 ? "(IMU)" : "");
      n++;
    }
  }
  Serial.printf("%d device(s). Missing one? check its SDA/SCL, 3V3 and GND.\n", n);
}

// ---------------- OLED ----------------
void oledTest() {
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { Serial.println("OLED: begin() failed (not at 0x3C?)"); return; }
  oled.clearDisplay(); oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE); oled.setCursor(6, 6); oled.print("Pip OLED test");
  oled.setCursor(6, 20); oled.print("TOP-LEFT here"); oled.display();
  Serial.println("OLED: frame + text. Check the text is at the top-left and not mirrored.");
  delay(2500);
  for (int i = 0; i < 3; i++) {                          // eyes, then a blink
    oled.clearDisplay();
    oled.fillRoundRect(22, 14, 32, 36, 9, SSD1306_WHITE);
    oled.fillRoundRect(74, 14, 32, 36, 9, SSD1306_WHITE);
    oled.display(); delay(900);
    oled.clearDisplay();
    oled.fillRoundRect(22, 30, 32, 4, 2, SSD1306_WHITE);
    oled.fillRoundRect(74, 30, 32, 4, 2, SSD1306_WHITE);
    oled.display(); delay(140);
  }
  oled.clearDisplay(); oled.fillRoundRect(22, 14, 32, 36, 9, SSD1306_WHITE); oled.fillRoundRect(74, 14, 32, 36, 9, SSD1306_WHITE); oled.display();
  Serial.println("OLED: eyes + blinks done.");
}

// ---------------- ToF ----------------
void tofStream() {
#ifndef HAVE_TOF
  Serial.println("ToF: install \"SparkFun VL53L5CX Arduino Library\" (Library Manager), then re-upload.");
#else
  if (!tofOk) {
    Serial.println("ToF: starting (uploads its firmware, 1-2 s)...");
    Wire.setClock(400000);
    tofOk = tof.begin();
    if (!tofOk) { Serial.println("ToF: begin() failed. Check 0x29 in the I2C scan, LPn high, 3V3/GND."); return; }
    tof.setResolution(64); tof.setRangingFrequency(15); tof.startRanging();
  }
  Serial.println("ToF 8x8 in mm, row 0 = top as printed. Hand ~10 cm away should read ~100. Wave left->right and note which way it moves.");
  while (!keyHit()) {
    if (tof.isDataReady() && tof.getRangingData(&tofData)) {
      Serial.println("-----------------------------------------------");
      for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) Serial.printf("%5d", tofData.distance_mm[r * 8 + c]);
        Serial.println();
      }
    }
    delay(5);
  }
  Serial.println("ToF stream stopped.");
#endif
}

// ---------------- IMU (MPU6050) ----------------
bool imuInit() {
  Wire.beginTransmission(0x68); Wire.write(0x6B); Wire.write(0);
  return Wire.endTransmission() == 0;
}
void imuStream() {
  if (!imuInit()) { Serial.println("IMU: no answer at 0x68."); return; }
  Serial.println("IMU: lie flat -> one axis ~1.00 g. Tilt fwd/left/right and spin on the desk; note axis + sign.");
  while (!keyHit()) {
    Wire.beginTransmission(0x68); Wire.write(0x3B);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(0x68, 14) != 14) { Serial.println("IMU read failed"); delay(300); continue; }
    int16_t v[7]; for (int i = 0; i < 7; i++) v[i] = (Wire.read() << 8) | Wire.read();
    Serial.printf("acc g  x %+5.2f  y %+5.2f  z %+5.2f   |   gyro dps  x %+7.1f  y %+7.1f  z %+7.1f\n",
                  v[0] / 16384.0f, v[1] / 16384.0f, v[2] / 16384.0f, v[4] / 131.0f, v[5] / 131.0f, v[6] / 131.0f);
    delay(150);
  }
  Serial.println("IMU stream stopped.");
}

// ---------------- Motors (DRV8833, slow decay like the firmware) ----------------
bool motorsReady = false;
void motorsInit() {
  if (motorsReady) return;
  for (int p : {PIN_MA1, PIN_MA2, PIN_MB1, PIN_MB2}) { ledcAttach(p, MOTOR_HZ, 10); ledcWrite(p, 0); }
  motorsReady = true;
}
void motor(int in1, int in2, float v) {
  motorsInit();
  v = constrain(v, -1.0f, 1.0f);
  float m = fabsf(v);
  if (m < 0.02f) { ledcWrite(in1, 0); ledcWrite(in2, 0); return; }
  int d = (int)(1023 * (1.0f - m));
  if (v > 0) { ledcWrite(in1, 1023); ledcWrite(in2, d); }
  else       { ledcWrite(in1, d);    ledcWrite(in2, 1023); }
}
void stopMotors() { motor(PIN_MA1, PIN_MA2, 0); motor(PIN_MB1, PIN_MB2, 0); Serial.println("motors stopped"); }
void ramp(char which) {
  int in1 = which == 'a' ? PIN_MA1 : PIN_MB1, in2 = which == 'a' ? PIN_MA2 : PIN_MB2;
  Serial.printf("Ramping motor %c 0 -> 1.00 (forward). Write down the power where the track starts moving. Any key stops.\n", which - 32);
  for (int i = 0; i <= 50; i++) {
    float p = i / 50.0f;
    motor(in1, in2, p);
    Serial.printf("  power %.2f\n", p);
    for (int t = 0; t < 30; t++) { if (keyHit()) { stopMotors(); return; } delay(10); }
  }
  delay(800); stopMotors();
}

// ---------------- Servo ----------------
void servoWrite(int deg) {                     // 50 Hz, 500-2400 us pulse
  uint32_t us = 500 + (uint32_t)deg * 1900 / 180;
  ledcWrite(PIN_SERVO, us * 16383 / 20000);
}
void servoTo(int deg) {
  deg = constrain(deg, 0, 180);
  if (!servoOn) { ledcAttach(PIN_SERVO, 50, 14); servoOn = true; }
  if (servoNow < 0) { servoWrite(deg); servoNow = deg; }
  while (servoNow != deg) { servoNow += servoNow < deg ? 1 : -1; servoWrite(servoNow); delay(15); }
  Serial.printf("servo at %d deg\n", servoNow);
}
void servoSweep() {
  Serial.printf("Sweeping %d <-> %d twice. Watch for the fork hitting anything.\n", SERVO_LO, SERVO_HI);
  for (int i = 0; i < 2; i++) { servoTo(SERVO_LO); delay(300); servoTo(SERVO_HI); delay(300); }
  servoTo((SERVO_LO + SERVO_HI) / 2);
}

// ---------------- Speaker ----------------
void toneSweep() {
  Serial.println("Tone sweep 400 -> 3000 Hz (simple PWM test of the PAM + speaker).");
  ledcAttach(PIN_SPK, 2000, 8);
  for (int f = 400; f <= 3000; f += 20) { ledcWriteTone(PIN_SPK, f); delay(12); }
  for (int i = 0; i < 3; i++) { ledcWriteTone(PIN_SPK, 1500); delay(120); ledcWriteTone(PIN_SPK, 0); delay(120); }
  ledcWriteTone(PIN_SPK, 0); ledcDetach(PIN_SPK); pinMode(PIN_SPK, OUTPUT); digitalWrite(PIN_SPK, LOW);
  Serial.println("Tone done.");
}
void playPurr() {
  Serial.println("Purr clip through I2S PDM (the firmware's audio path)...");
  I2SClass i2s;
  i2s.setPinsPdmTx(-1, PIN_SPK);
  if (!i2s.begin(I2S_MODE_PDM_TX, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("PDM begin() failed: the firmware's audio init needs a clock pin on this core."); return;
  }
  static int16_t buf[256]; int n = 0;
  for (uint32_t i = 0; i < PIP_PURR_LEN; i++) {
    int16_t s = (int16_t)(((int)pgm_read_byte(&PIP_PURR[i]) - 128) * 200);
    buf[n++] = s; buf[n++] = s;                     // 8 kHz clip -> 16 kHz output
    if (n >= 256) { i2s.write((uint8_t*)buf, sizeof(buf)); n = 0; }
  }
  memset(buf, 0, sizeof(buf)); for (int i = 0; i < 8; i++) i2s.write((uint8_t*)buf, sizeof(buf));
  i2s.end(); pinMode(PIN_SPK, OUTPUT); digitalWrite(PIN_SPK, LOW);
  Serial.println("Purr done. Did it sound like the preview file?");
}

// ---------------- LED ----------------
void led(uint8_t r, uint8_t g, uint8_t b) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  rgbLedWrite(PIN_LED, r, g, b);
#else
  neopixelWrite(PIN_LED, r, g, b);
#endif
}
void ledCycle() {
  const char* names[] = {"RED", "GREEN", "BLUE", "WHITE (dim)", "OFF"};
  uint8_t cols[][3] = {{60, 0, 0}, {0, 60, 0}, {0, 0, 60}, {25, 25, 25}, {0, 0, 0}};
  for (int i = 0; i < 5; i++) { Serial.printf("LED should be %s\n", names[i]); led(cols[i][0], cols[i][1], cols[i][2]); delay(1200); }
  Serial.println("If red/green are swapped, change the LED colour order.");
}

// ---------------- Touch ----------------
void touchStream() {
  uint32_t base = 0; for (int i = 0; i < 16; i++) { base += touchRead(PIN_TOUCH); delay(5); } base /= 16;
  Serial.printf("Touch baseline (no finger) = %u. Now touch the head. Firmware triggers at baseline x 1.15 = %u.\n", base, (uint32_t)(base * 1.15f));
  while (!keyHit()) {
    uint32_t v = touchRead(PIN_TOUCH);
    Serial.printf("touch %7u   %s\n", v, v > base * 1.15f ? "<< TOUCHED" : "");
    delay(120);
  }
  Serial.println("Touch stream stopped.");
}

void help() {
  Serial.println("\n=== Pip bench test ===");
  Serial.println(" i  I2C scan          o  OLED test        f  ToF stream       u  IMU stream");
  Serial.println(" a <p> / b <p>  motor power -1..1         ra / rb  ramp motor   x  stop motors");
  Serial.println(" 0-180 (just the number) or s <deg>  servo angle   w  servo sweep      t  tone sweep       p  purr clip");
  Serial.println(" l  LED cycle         c  touch stream     h  this help        (any key stops a stream)");
}

void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis(); while (!Serial && millis() - t0 < 3000) delay(10);
  Wire.begin(PIN_SDA, PIN_SCL); Wire.setClock(400000);
  pinMode(PIN_SPK, OUTPUT); digitalWrite(PIN_SPK, LOW);
  led(0, 0, 0);
  help();
}

void loop() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n'); cmd.trim();
  if (!cmd.length()) return;
  char c = cmd[0];
  String arg = cmd.length() > 1 ? cmd.substring(1) : ""; arg.trim();
  if      (isDigit(c)) servoTo(cmd.toInt());   // just type an angle, e.g. 90
  else if (cmd == "ra" || cmd == "rb") ramp(cmd[1]);
  else if (c == 'h') help();
  else if (c == 'i') i2cScan();
  else if (c == 'o') oledTest();
  else if (c == 'f') tofStream();
  else if (c == 'u') imuStream();
  else if (c == 'a') { motor(PIN_MA1, PIN_MA2, arg.toFloat()); Serial.printf("motor A = %.2f\n", arg.toFloat()); }
  else if (c == 'b') { motor(PIN_MB1, PIN_MB2, arg.toFloat()); Serial.printf("motor B = %.2f\n", arg.toFloat()); }
  else if (c == 'x') stopMotors();
  else if (c == 's') servoTo(arg.toInt());
  else if (c == 'w') servoSweep();
  else if (c == 't') toneSweep();
  else if (c == 'p') playPurr();
  else if (c == 'l') ledCycle();
  else if (c == 'c') touchStream();
  else Serial.println("? type h for help");
}
