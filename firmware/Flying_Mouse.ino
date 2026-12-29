/*
  FLYING MOUSE - ESP32-C3 SuperMini + GY-521 (MPU6050 register map) + BLE HID
  Library : HijelHID_BLEMouse 0.1.0 (needs NimBLE-Arduino >= 2.3.8)
  Board   : "ESP32C3 Dev Module", USB CDC On Boot: Enabled

  Serial commands (115200 baud):
    d  diagnostics on/off          s  one-shot status
    c  recalibrate (keep still)    m  guided axis-mapping wizard
    x  forget saved mapping        1/2/3  Precision / Balanced / Fast
    b  erase Bluetooth bonds       h  help
  Without USB: hold BOTH buttons 3 s (not touching), release, set it down.
*/
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <HijelHID_BLEMouse.h>

// ===================================================================
//  USER SETTINGS
// ===================================================================
enum ProfileId : uint8_t { PRECISION = 0, BALANCED = 1, FAST = 2 };
enum Axis      : uint8_t { AXIS_X = 0, AXIS_Y = 1, AXIS_Z = 2 };
enum TouchMode : uint8_t { TOUCH_HOLD, TOUCH_TOGGLE, TOUCH_ALWAYS_ON };

struct Profile {
  const char* name;
  float sensX, sensY;          // mouse counts per degree of wrist rotation
  float accelSlow, accelFast;  // gain multiplier at slow / fast wrist speed
  float accelFromDps, accelToDps;
  int   maxStep;               // max counts per report (<=127)
};
const Profile PROFILES[3] = {
  // name        sensX  sensY  slow  fast  from   to   max
  { "Precision", 12.0f, 10.0f, 0.60f, 1.6f, 8.0f, 120.0f,  80 },
  { "Balanced",  18.0f, 15.0f, 0.65f, 2.2f, 8.0f, 120.0f, 110 },
  { "Fast",      26.0f, 22.0f, 0.70f, 2.6f, 8.0f, 110.0f, 127 },
};
const ProfileId DEFAULT_PROFILE = BALANCED;

// Axis mapping. The wizard ('m') overrides these and saves to flash.
const Axis H_AXIS = AXIS_Z;    // gyro axis that drives cursor left/right
const Axis V_AXIS = AXIS_X;    // gyro axis that drives cursor up/down
const int  H_SIGN = -1;
const int  V_SIGN = -1;
const bool INVERT_X = false;   // flips on top of the mapping
const bool INVERT_Y = false;
const float ROLL_TO_X = 0.0f;  // 0 = off. 0.3 lets wrist twist add to X
const bool ROLL_COMPENSATION = false;  // keep "up" up when wrist is rolled

// Noise / stationary detection (deg/s). Higher = steadier, less fine control.
const float NOISE_K          = 4.0f;  // threshold = K x measured noise...
const float MOVE_START_MIN   = 1.5f;  // ...but never below this
const float MOVE_START_MAX   = 4.0f;  // ...or above this
const float MOVE_STOP_RATIO  = 0.6f;  // stop threshold = start x ratio
const float FAST_START_DPS   = 12.0f; // start instantly above this
const float REST_MEAN_MIN    = 0.8f;
const float REST_STD_MIN     = 0.35f;
const float REST_ACCEL_STD_G = 0.02f;
const uint32_t REST_ENTER_MS = 200;
const uint32_t MOVE_STOP_MS  = 80;

// Table detection: noise this low means nobody is holding it, so any
// remaining rate is gyro offset error and is corrected.
const float    TABLE_STD_MIN  = 0.20f;
const float    TABLE_STD_MAX  = 0.50f;
const float    TABLE_MAX_DPS  = 5.0f;   // larger errors need 'c'
const uint32_t TABLE_ENTER_MS = 1500;

// Adaptive low-pass: cutoff = MIN + BETA x speed
const float FILTER_MIN_CUTOFF_HZ = 4.0f;  // lower = smoother, more lag
const float FILTER_BETA          = 0.20f; // higher = less lag when fast

// Buttons / touch
const TouchMode TOUCH_MODE      = TOUCH_HOLD;
const bool      TOUCH_ACTIVE_HIGH = true;
const uint32_t  BUTTON_DEBOUNCE_MS = 20;
const uint32_t  TOUCH_DEBOUNCE_MS  = 20;
const uint32_t  CLICK_FREEZE_MS    = 80;  // hold cursor while button lands
const uint32_t  TOUCH_SETTLE_MS    = 60;  // ignore the jolt of touching the pad
const uint32_t  RECAL_HOLD_MS      = 3000;

// Timing
const uint32_t SAMPLE_US     = 5000;  // 200 Hz sensor
const uint32_t REPORT_MIN_US = 9000;  // must exceed library's 7 ms send period

const bool    DIAG_AT_BOOT  = false;
const uint8_t BATTERY_PCT   = 100;    // placeholder: no battery sense wired

// ===================================================================
//  PINS (match the existing wiring)
// ===================================================================
const int PIN_SDA = 9, PIN_SCL = 8, PIN_LEFT = 10, PIN_RIGHT = 3, PIN_TOUCH = 4;

// ===================================================================
//  SENSOR CONSTANTS
// ===================================================================
const uint8_t MPU_ADDR = 0x68;
const uint8_t REG_SMPLRT = 0x19, REG_CONFIG = 0x1A, REG_GYRO_CFG = 0x1B,
              REG_ACCEL_CFG = 0x1C, REG_DATA = 0x3B, REG_PATH_RESET = 0x68,
              REG_PWR1 = 0x6B, REG_PWR2 = 0x6C, REG_WHOAMI = 0x75;
const float GYRO_LSB  = 65.5f;    // +/-500 deg/s
const float ACCEL_LSB = 8192.0f;  // +/-4 g

// ===================================================================
//  STATE
// ===================================================================
HijelBLEMouse mouse("MPU_Mouse", "Hijel", BATTERY_PCT);
Preferences prefs;

struct Sample { int16_t a[3]; int16_t g[3]; };
struct Imu { float g[3]; float a[3]; };          // deg/s (raw), g

struct Mapping { uint8_t hAxis, vAxis; int8_t hSign, vSign; } mapping;
Profile profile;

bool     sensorOk = false;
uint8_t  whoAmI = 0;
uint32_t i2cHz = 400000;
int      readFails = 0, frozenCount = 0;
uint32_t lastRetryMs = 0;
Sample   prevSample = {};
Imu      imu = {};

float bias[3] = {0}, calBias[3] = {0}, noise[3] = {0};
float startThr = MOVE_START_MIN, stopThr = MOVE_START_MIN * MOVE_STOP_RATIO;

enum CalState : uint8_t { CAL_SETTLE, CAL_COLLECT, CAL_DONE };
CalState calState = CAL_SETTLE;
uint32_t calTimer = 0, calStartMs = 0;
struct Stats {
  uint32_t n; float mean, m2;
  void clear() { n = 0; mean = 0; m2 = 0; }
  void add(float x) { n++; float d = x - mean; mean += d / n; m2 += d * (x - mean); }
  float var() const { return n > 1 ? m2 / (n - 1) : 0; }
};
const int BLOCK = 50, BLOCKS_NEEDED = 8;   // 8 x 250 ms of stillness
Stats calG[3], calAm;
float runSum[3], runVar[3];
float firstAcc[3], accSum[3];
int   goodBlocks = 0;

float gravity[3] = {0, 0, 1}, gravityRef[3] = {0, 0, 1};

const int WIN = 40;                        // 200 ms window
float winG[WIN][3], winA[WIN];
int   winPos = 0, winFill = 0;

float filt[3] = {0};
bool  atRest = false, onTable = false, moving = false;
uint32_t restSince = 0, slowSince = 0, tableSince = 0, freezeUntil = 0;
float accX = 0, accY = 0;
int   diagX = 0, diagY = 0;

struct Debounced {
  int pin; bool activeLow; uint32_t wait;
  bool state = false, last = false; uint32_t changed = 0;
  Debounced(int p, bool low, uint32_t w) : pin(p), activeLow(low), wait(w) {}
  bool read() const { return (digitalRead(pin) == HIGH) != activeLow; }
  bool update(uint32_t now) {            // true when debounced state flips
    bool r = read();
    if (r != last) { last = r; changed = now; }
    if (r != state && now - changed >= wait) { state = r; return true; }
    return false;
  }
};
Debounced btnL(PIN_LEFT, true, BUTTON_DEBOUNCE_MS);
Debounced btnR(PIN_RIGHT, true, BUTTON_DEBOUNCE_MS);
Debounced touchPad(PIN_TOUCH, !TOUCH_ACTIVE_HIGH, TOUCH_DEBOUNCE_MS);

bool touchToggled = false, motionEnabled = false;
bool wasPaired = false, diag = DIAG_AT_BOOT;
bool recalArmed = false, recalPending = false;
uint32_t loopSamples = 0, worstUs = 0, statsMs = 0;
uint32_t bothSince = 0, ignoreUntil = 0, lastReportUs = 0, nextSampleUs = 0;

enum WizState : uint8_t { WIZ_OFF, WIZ_ARM, WIZ_WAIT, WIZ_REC };
WizState wiz = WIZ_OFF;
bool     wizVertical = false;
uint32_t wizTimer = 0, wizQuiet = 0;
float wizAngle[3];
Mapping wizMap;

// ===================================================================
//  I2C AND SENSOR
// ===================================================================
void i2cRecover() {
  Wire.end();
  pinMode(PIN_SDA, INPUT_PULLUP);
  pinMode(PIN_SCL, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9 && digitalRead(PIN_SDA) == LOW; i++) {
    digitalWrite(PIN_SCL, LOW);  delayMicroseconds(5);
    digitalWrite(PIN_SCL, HIGH); delayMicroseconds(5);
  }
  Wire.begin(PIN_SDA, PIN_SCL, i2cHz);
  Wire.setTimeOut(10);
}

bool readRegs(uint8_t reg, uint8_t* buf, size_t len) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool writeVerify(uint8_t reg, uint8_t val, uint8_t mask, const char* name) {
  uint8_t back = 0;
  bool ok = writeReg(reg, val) && readRegs(reg, &back, 1) && (back & mask) == (val & mask);
  Serial.printf("  %-12s wrote 0x%02X read 0x%02X %s\n", name, val, back, ok ? "OK" : "FAIL");
  return ok;
}

bool readSample(Sample& s) {
  uint8_t b[14];
  if (!readRegs(REG_DATA, b, 14)) return false;
  for (int i = 0; i < 3; i++) {
    s.a[i] = (int16_t)((b[2 * i] << 8) | b[2 * i + 1]);
    s.g[i] = (int16_t)((b[8 + 2 * i] << 8) | b[9 + 2 * i]);
  }
  return true;
}

// DLPF 3 (~44 Hz, ~5 ms delay), 1 kHz / (1+4) = 200 Hz, +/-500 dps, +/-4 g
bool configureSensor(bool fullReset) {   // fullReset only at boot
  if (fullReset) {
    writeReg(REG_PWR1, 0x80);       delay(100);
    writeReg(REG_PATH_RESET, 0x07); delay(100);
  }
  if (!readRegs(REG_WHOAMI, &whoAmI, 1)) { Serial.println("No I2C reply at 0x68"); return false; }
  Serial.printf("WHO_AM_I = 0x%02X%s\n", whoAmI,
                whoAmI == 0x68 ? "" : " (not the MPU6050 value; identity unconfirmed, testing function)");
  bool ok = writeVerify(REG_PWR1, 0x01, 0x47, "PWR_MGMT_1");   // awake, gyro PLL
  if (fullReset) delay(10);
  ok &= writeVerify(REG_PWR2, 0x00, 0x3F, "PWR_MGMT_2");
  ok &= writeVerify(REG_CONFIG, 0x03, 0x07, "DLPF");
  ok &= writeVerify(REG_SMPLRT, 0x04, 0xFF, "SMPLRT_DIV");
  ok &= writeVerify(REG_GYRO_CFG, 0x08, 0x18, "GYRO_CONFIG");
  ok &= writeVerify(REG_ACCEL_CFG, 0x08, 0x18, "ACCEL_CONFIG");
  return ok;
}

bool initSensor(bool fullReset) {
  i2cRecover();
  if (!configureSensor(fullReset)) return false;
  if (!fullReset) {          // runtime recovery: never stall the loop
    memset(&prevSample, 0, sizeof(prevSample));
    readFails = frozenCount = 0;
    return true;             // frozen-data check in serviceSensor judges it
  }
  delay(50);
  Sample first, s;
  if (!readSample(first)) return false;
  bool changed = false;
  for (int i = 0; i < 20; i++) {
    delay(6);
    if (!readSample(s)) return false;
    if (memcmp(&s, &first, sizeof(s)) != 0) changed = true;
  }
  if (!changed) Serial.println("Readings are frozen: sensor not working");
  prevSample = s;
  readFails = frozenCount = 0;
  return changed;
}

// ===================================================================
//  CALIBRATION (non-blocking, buttons keep working)
// ===================================================================
void calResetRun() {
  goodBlocks = 0;
  for (int i = 0; i < 3; i++) { runSum[i] = runVar[i] = accSum[i] = 0; }
}
void calResetBlock() {
  for (int i = 0; i < 3; i++) calG[i].clear();
  calAm.clear();
}
void resetMotion() {
  for (int i = 0; i < 3; i++) filt[i] = 0;
  accX = accY = 0;
  moving = false;
  slowSince = 0;
}
void startCalibration() {
  calState = CAL_SETTLE;
  calTimer = millis();
  wiz = WIZ_OFF;
  resetMotion();
  Serial.println("CALIBRATION: put the mouse down and keep it still...");
}

void resetDetectors() {
  winPos = winFill = 0;
  atRest = onTable = false;
  restSince = tableSince = 0;
  resetMotion();
}

void finishCalibration() {
  float sumAcc = 0;
  for (int i = 0; i < 3; i++) {
    bias[i] = calBias[i] = runSum[i] / BLOCKS_NEEDED;
    noise[i] = sqrtf(runVar[i] / BLOCKS_NEEDED);
    gravity[i] = accSum[i] / BLOCKS_NEEDED;
    sumAcc += gravity[i] * gravity[i];
  }
  for (int i = 0; i < 3; i++) { gravity[i] /= sqrtf(sumAcc); gravityRef[i] = gravity[i]; }
  float n = max(noise[0], max(noise[1], noise[2]));
  startThr = constrain(NOISE_K * n, MOVE_START_MIN, MOVE_START_MAX);
  stopThr = startThr * MOVE_STOP_RATIO;
  resetDetectors();
  calState = CAL_DONE;
  Serial.printf("CALIBRATION OK  bias %.2f %.2f %.2f  noise %.3f %.3f %.3f  start %.2f dps\n",
                bias[0], bias[1], bias[2], noise[0], noise[1], noise[2], startThr);
}

void calibrationStep(const Imu& m, uint32_t now) {
  if (calState == CAL_SETTLE) {
    // signed: calTimer can be newer than this loop's 'now'
    if ((int32_t)(now - calTimer) < 800) return;
    calState = CAL_COLLECT;
    calStartMs = now;
    calResetRun();
    calResetBlock();
  }
  float am = sqrtf(m.a[0] * m.a[0] + m.a[1] * m.a[1] + m.a[2] * m.a[2]);
  for (int i = 0; i < 3; i++) calG[i].add(m.g[i]);
  calAm.add(am);
  static float blockAcc[3];
  if (calAm.n == 1) blockAcc[0] = blockAcc[1] = blockAcc[2] = 0;
  for (int i = 0; i < 3; i++) blockAcc[i] += m.a[i] / BLOCK;
  if (calAm.n < BLOCK) return;

  const char* why = nullptr;
  if (fabsf(calAm.mean - 1.0f) >= 0.2f) why = "accelerometer not reading about 1 g";
  else if (calAm.var() >= 0.02f * 0.02f) why = "vibration";
  for (int i = 0; i < 3 && !why; i++) {
    if (calG[i].var() >= 0.6f * 0.6f) why = "gyro noisy or moving";
    else if (fabsf(calG[i].mean) >= 20.0f) why = "gyro offset above 20 dps";
    else if (goodBlocks && fabsf(calG[i].mean - runSum[i] / goodBlocks) >= 0.4f) why = "gyro rate changing";
    else if (goodBlocks && fabsf(blockAcc[i] - firstAcc[i]) >= 0.03f) why = "tilt changing";
  }
  static const char* lastWhy = "movement";
  if (why) lastWhy = why;
  bool good = why == nullptr;
  if (good) {
    if (!goodBlocks) memcpy(firstAcc, blockAcc, sizeof(firstAcc));
    for (int i = 0; i < 3; i++) {
      runSum[i] += calG[i].mean;
      runVar[i] += calG[i].var();
      accSum[i] += blockAcc[i];
    }
    if (++goodBlocks >= BLOCKS_NEEDED) finishCalibration();
  } else {
    calResetRun();
  }
  calResetBlock();
  if (calState == CAL_COLLECT && now - calStartMs > 10000) {
    Serial.printf("CALIBRATION FAILED: %s. Retrying.\n", lastWhy);
    startCalibration();
  }
}

// ===================================================================
//  FILTERING, STATIONARY DETECTION, CURSOR CALCULATION
// ===================================================================
void updateGravity(const float w[3], const Imu& m, float dt) {
  const float k = dt * PI / 180.0f;
  float g0 = gravity[0], g1 = gravity[1], g2 = gravity[2];
  gravity[0] -= (w[1] * g2 - w[2] * g1) * k;   // dg/dt = -w x g
  gravity[1] -= (w[2] * g0 - w[0] * g2) * k;
  gravity[2] -= (w[0] * g1 - w[1] * g0) * k;
  float am = sqrtf(m.a[0] * m.a[0] + m.a[1] * m.a[1] + m.a[2] * m.a[2]);
  if (am > 0.85f && am < 1.15f)
    for (int i = 0; i < 3; i++) gravity[i] += 0.01f * (m.a[i] / am - gravity[i]);
  float n = sqrtf(gravity[0] * gravity[0] + gravity[1] * gravity[1] + gravity[2] * gravity[2]);
  for (int i = 0; i < 3; i++) gravity[i] /= n;
}

// One cutoff for all axes keeps diagonals straight. Using the larger of the
// input and output speed keeps it open while stopping, so there is less tail.
void lowPass(const float w[3], float dt) {
  float in  = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
  float out = sqrtf(filt[0] * filt[0] + filt[1] * filt[1] + filt[2] * filt[2]);
  float fc = FILTER_MIN_CUTOFF_HZ + FILTER_BETA * max(in, out);
  float alpha = 1.0f / (1.0f + 1.0f / (2.0f * PI * fc * dt));
  for (int i = 0; i < 3; i++) filt[i] += alpha * (w[i] - filt[i]);
}

// Adds a sample to the window and updates atRest / onTable.
void detectRest(const float w[3], float am, uint32_t now) {
  for (int i = 0; i < 3; i++) winG[winPos][i] = w[i];
  winA[winPos] = am;
  winPos = (winPos + 1) % WIN;
  atRest = onTable = false;
  if (winFill < WIN) { winFill++; return; }

  Stats sa; sa.clear();
  for (int k = 0; k < WIN; k++) sa.add(winA[k]);
  bool still = sqrtf(sa.var()) < REST_ACCEL_STD_G;
  bool quiet = still;
  float mean[3];
  for (int i = 0; i < 3; i++) {
    Stats s; s.clear();
    for (int k = 0; k < WIN; k++) s.add(winG[k][i]);
    mean[i] = s.mean;
    float sd = sqrtf(s.var());
    still &= fabsf(s.mean) < max(REST_MEAN_MIN, 3.0f * noise[i]);
    still &= sd < max(REST_STD_MIN, 3.0f * noise[i]);
    quiet &= sd < constrain(2.5f * noise[i], TABLE_STD_MIN, TABLE_STD_MAX);
    quiet &= fabsf(s.mean) < TABLE_MAX_DPS;
  }
  if (!still) restSince = 0;
  else if (!restSince) restSince = now;
  if (!quiet) tableSince = 0;
  else if (!tableSince) tableSince = now;

  onTable = quiet && now - tableSince >= TABLE_ENTER_MS;
  atRest = onTable || (still && now - restSince >= REST_ENTER_MS);
  if (onTable)               // absorb offset error, about 1 s time constant
    for (int i = 0; i < 3; i++)
      bias[i] = constrain(bias[i] + mean[i] * SAMPLE_US * 1e-6f,
                          calBias[i] - TABLE_MAX_DPS, calBias[i] + TABLE_MAX_DPS);
}

// Mean of the last 100 ms: cancels ~10 Hz hand tremor, keeps real motion.
float recentMean(int axis) {
  float s = 0;
  for (int k = 1; k <= 20; k++) s += winG[(winPos - k + WIN) % WIN][axis];
  return s / 20.0f;
}

void mapAxes(const float r[3], float& h, float& v) {
  const int ha = mapping.hAxis, va = mapping.vAxis, roll = 3 - ha - va;
  float wh = r[ha], wv = r[va];
  if (ROLL_COMPENSATION) {
    float cur = hypotf(gravity[ha], gravity[va]), ref = hypotf(gravityRef[ha], gravityRef[va]);
    if (cur > 0.5f && ref > 0.5f) {       // undefined when pointing straight up/down
      float d = atan2f(gravity[va], gravity[ha]) - atan2f(gravityRef[va], gravityRef[ha]);
      float a = wh, b = wv;
      wh =  cosf(d) * a + sinf(d) * b;
      wv = -sinf(d) * a + cosf(d) * b;
    }
  }
  h = (wh * mapping.hSign + ROLL_TO_X * r[roll]) * (INVERT_X ? -1 : 1);
  v =  wv * mapping.vSign * (INVERT_Y ? -1 : 1);
}

float accelGain(float speed) {
  float t = constrain((speed - profile.accelFromDps) /
                      (profile.accelToDps - profile.accelFromDps), 0.0f, 1.0f);
  t = t * t * (3 - 2 * t);
  return profile.accelSlow + (profile.accelFast - profile.accelSlow) * t;
}

void processMotion(const Imu& m, float dt, uint32_t now) {
  float w[3];
  for (int i = 0; i < 3; i++) w[i] = m.g[i] - bias[i];
  updateGravity(w, m, dt);
  float am = sqrtf(m.a[0] * m.a[0] + m.a[1] * m.a[1] + m.a[2] * m.a[2]);
  detectRest(w, am, now);

  if (atRest) { resetMotion(); return; }

  lowPass(w, dt);

  float h, v, mh, mv;
  float mean[3] = { recentMean(0), recentMean(1), recentMean(2) };
  mapAxes(filt, h, v);
  mapAxes(mean, mh, mv);
  float speed = hypotf(h, v);

  if (!moving) {
    if (winFill >= 20 && (hypotf(mh, mv) > startThr || speed > FAST_START_DPS)) moving = true;
  } else if (speed < stopThr) {
    if (!slowSince) slowSince = now;
    if (now - slowSince >= MOVE_STOP_MS) moving = false;
  } else slowSince = 0;

  if (!moving) { accX = accY = 0; slowSince = 0; return; }

  // Radial soft dead zone: no step at the threshold, no axis snapping.
  float dead = 0.8f * stopThr;
  if (speed <= dead) return;
  float scale = (speed - dead) / speed * accelGain(speed) * dt;
  accX += h * scale * profile.sensX;
  accY += v * scale * profile.sensY;
}

void sendMovement() {
  uint32_t us = micros();
  if (us - lastReportUs < REPORT_MIN_US) return;
  int dx = (int)accX, dy = (int)accY;
  if (!dx && !dy) return;
  accX -= dx;
  accY -= dy;
  if (abs(dx) > profile.maxStep) { dx = dx > 0 ? profile.maxStep : -profile.maxStep; accX = 0; }
  if (abs(dy) > profile.maxStep) { dy = dy > 0 ? profile.maxStep : -profile.maxStep; accY = 0; }
  diagX += dx;
  diagY += dy;
  uint32_t now = millis();
  if (motionEnabled && wasPaired && (int32_t)(now - freezeUntil) >= 0 &&
      (int32_t)(now - ignoreUntil) >= 0)
    mouse.move(dx, dy);
  lastReportUs = us;
}

// ===================================================================
//  BUTTONS, TOUCH, BLUETOOTH
// ===================================================================
void handleButtons(uint32_t now) {
  Debounced* btn[2] = { &btnL, &btnR };
  const MouseButton id[2] = { MouseButton::Left, MouseButton::Right };
  for (int i = 0; i < 2; i++) {
    // freeze on first contact, not after the debounce delay
    if (btn[i]->read() != btn[i]->last) freezeUntil = now + CLICK_FREEZE_MS;
    if (!btn[i]->update(now)) continue;
    if (!wasPaired) continue;     // never queue clicks while disconnected
    if (btn[i]->state) mouse.press(id[i]); else mouse.release(id[i]);
  }
  // Recalibration gesture
  if (btnL.state && btnR.state && !touchPad.state) {
    if (!bothSince) bothSince = now;
    if (!recalArmed && now - bothSince >= RECAL_HOLD_MS) recalArmed = true;
  } else bothSince = 0;
  if (recalArmed && !btnL.state && !btnR.state) { recalArmed = false; startCalibration(); }
}

void handleTouch(uint32_t now) {
  if (touchPad.update(now) && touchPad.state) touchToggled = !touchToggled;
  bool en = TOUCH_MODE == TOUCH_ALWAYS_ON ? true
          : TOUCH_MODE == TOUCH_TOGGLE    ? touchToggled
          : touchPad.state;
  if (en != motionEnabled) {
    motionEnabled = en;
    resetMotion();
    if (en) freezeUntil = now + TOUCH_SETTLE_MS;
  }
}

void handleBluetooth(uint32_t now) {
  bool p = mouse.isPaired();
  if (p == wasPaired) return;
  wasPaired = p;
  mouse.releaseAll();           // clear anything the library still holds
  mouse.move(0, 0);
  resetMotion();
  if (p) { ignoreUntil = now + 300; mouse.setBatteryLevel(BATTERY_PCT); }
  Serial.println(p ? "BLE: paired" : "BLE: disconnected, advertising");
}

// ===================================================================
//  MAPPING, WIZARD, DIAGNOSTICS, COMMANDS
// ===================================================================
void loadMapping() {
  mapping = { H_AXIS, V_AXIS, (int8_t)H_SIGN, (int8_t)V_SIGN };
  Mapping m;
  if (prefs.getBytesLength("map") == sizeof(m) && prefs.getBytes("map", &m, sizeof(m)) == sizeof(m)
      && m.hAxis < 3 && m.vAxis < 3 && m.hAxis != m.vAxis
      && abs(m.hSign) == 1 && abs(m.vSign) == 1) {
    mapping = m;
    Serial.println("Using axis mapping saved by wizard");
  }
}

void printMapping() {
  const char* n = "XYZ";
  Serial.printf("MAP: horizontal = %cG%c, vertical = %cG%c\n",
                mapping.hSign > 0 ? '+' : '-', n[mapping.hAxis],
                mapping.vSign > 0 ? '+' : '-', n[mapping.vAxis]);
}

void wizardEnd(const char* msg) {
  wiz = WIZ_OFF;
  resetDetectors();          // window data from before the wizard is stale
  Serial.println(msg);
}

void wizardArm(bool vertical, uint32_t now) {
  wiz = WIZ_ARM;
  wizVertical = vertical;
  wizTimer = now;
  wizQuiet = 0;
}

// Each step: wait until still, say NOW, record from movement start to stop.
void wizardStep(const Imu& m, float dt, uint32_t now) {
  float w[3], peak = 0;
  for (int i = 0; i < 3; i++) { w[i] = m.g[i] - bias[i]; peak = max(peak, fabsf(w[i])); }
  updateGravity(w, m, dt);
  int32_t age = (int32_t)(now - wizTimer);

  if (wiz == WIZ_ARM) {
    if (peak >= 4.0f) wizQuiet = 0;
    else if (!wizQuiet) wizQuiet = now;
    if (age >= 2000 && wizQuiet && now - wizQuiet >= 700) {
      Serial.println(wizVertical ? "  NOW: tilt UP and hold" : "  NOW: turn RIGHT and hold");
      wiz = WIZ_WAIT;
      wizTimer = now;
    } else if (age > 15000) wizardEnd("WIZARD FAILED: never still. Type m to retry.");
    return;
  }
  if (wiz == WIZ_WAIT) {
    if (peak < 15.0f) {
      if (age > 8000) wizardEnd("WIZARD FAILED: no movement. Type m to retry.");
      return;
    }
    wizAngle[0] = wizAngle[1] = wizAngle[2] = 0;
    wiz = WIZ_REC;
    wizTimer = now;
    wizQuiet = 0;
    age = 0;
  }
  for (int i = 0; i < 3; i++) wizAngle[i] += w[i] * dt;
  if (peak >= 4.0f) wizQuiet = 0;
  else if (!wizQuiet) wizQuiet = now;
  if (!(wizQuiet && now - wizQuiet >= 400) && age < 4000) return;

  int best = 0;
  for (int i = 1; i < 3; i++) if (fabsf(wizAngle[i]) > fabsf(wizAngle[best])) best = i;
  float second = max(fabsf(wizAngle[(best + 1) % 3]), fabsf(wizAngle[(best + 2) % 3]));
  Serial.printf("  angles X %.0f  Y %.0f  Z %.0f deg\n", wizAngle[0], wizAngle[1], wizAngle[2]);
  if (fabsf(wizAngle[best]) < 15 || fabsf(wizAngle[best]) < 1.4f * second) {
    wizardEnd("WIZARD FAILED: turn about 30 deg in one clean direction. Type m to retry.");
    return;
  }
  int8_t sign = wizAngle[best] > 0 ? 1 : -1;
  if (!wizVertical) {
    wizMap.hAxis = best;
    wizMap.hSign = sign;                 // moving right must give +X
    Serial.println("STEP 2: return to neutral and hold still. Wait for NOW.");
    wizardArm(true, now);
    return;
  }
  if (best == wizMap.hAxis) { wizardEnd("WIZARD FAILED: same axis twice. Type m to retry."); return; }
  wizMap.vAxis = best;
  wizMap.vSign = -sign;                  // moving up must give -Y
  mapping = wizMap;
  prefs.putBytes("map", &mapping, sizeof(mapping));
  wizardEnd("WIZARD SAVED");
  printMapping();
}

void printStatus() {
  Serial.printf("BLE:%s sensor:%s cal:%s WHO:0x%02X profile:%s\n",
    wasPaired ? "PAIRED" : (mouse.isConnected() ? "CONNECTING" : "ADVERTISING"),
    sensorOk ? "OK" : "FAULT", calState == CAL_DONE ? "OK" : "PENDING", whoAmI, profile.name);
  Serial.printf(" raw G %7.1f %7.1f %7.1f dps   A %5.2f %5.2f %5.2f g\n",
    imu.g[0], imu.g[1], imu.g[2], imu.a[0], imu.a[1], imu.a[2]);
  Serial.printf(" offs  %7.2f %7.2f %7.2f       filt %6.1f %6.1f %6.1f\n",
    bias[0], bias[1], bias[2], filt[0], filt[1], filt[2]);
  Serial.printf(" %s  touch:%d motion:%s L:%d R:%d  cursor X:%d Y:%d\n",
    onTable ? "ON-TABLE" : atRest ? "STATIONARY" : (moving ? "MOVING" : "HELD-STILL"), touchPad.state,
    motionEnabled ? "ON" : "paused", btnL.state, btnR.state, diagX, diagY);
  uint32_t ms = millis() - statsMs;
  Serial.printf(" sensor %lu Hz, slowest sample %lu us\n",
    (unsigned long)(ms ? loopSamples * 1000UL / ms : 0), (unsigned long)worstUs);
  loopSamples = worstUs = 0;
  statsMs = millis();
}

void printHelp() {
  Serial.println("d=diag s=status c=calibrate m=map-wizard x=default-map 1/2/3=profile b=clear-bonds");
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'd') diag = !diag;
    else if (c == 's') { printStatus(); printMapping(); }
    else if (c == 'c') startCalibration();
    else if (c == 'h') printHelp();
    else if (c >= '1' && c <= '3') {
      profile = PROFILES[c - '1'];
      Serial.printf("Profile: %s\n", profile.name);
    }
    else if (c == 'x') { prefs.remove("map"); loadMapping(); printMapping(); }
    else if (c == 'b') { mouse.clearBonds(); Serial.println("Bonds erased. Restart, and remove MPU_Mouse on the laptop."); }
    else if (c == 'm') {
      if (calState != CAL_DONE || !sensorOk) { Serial.println("Calibrate first"); continue; }
      wizardArm(false, millis());
      Serial.println("STEP 1: hold still in your normal grip. Wait for NOW.");
    }
  }
}

// ===================================================================
//  SENSOR SERVICE
// ===================================================================
void sensorFault(const char* why) {
  Serial.printf("SENSOR FAULT: %s\n", why);
  sensorOk = false;
  wiz = WIZ_OFF;
  resetMotion();
  lastRetryMs = millis();
}

void serviceSensor(uint32_t now) {
  if (!sensorOk) {
    if (now - lastRetryMs < 2000) return;
    lastRetryMs = now;
    sensorOk = initSensor(false);
    if (sensorOk) { startCalibration(); nextSampleUs = micros(); }
    return;
  }
  uint32_t us = micros();
  if ((int32_t)(us - nextSampleUs) < 0) return;
  static uint32_t prevUs = 0;
  float dt = constrain((us - prevUs) * 1e-6f, 0.001f, 0.02f);
  prevUs = us;
  nextSampleUs += SAMPLE_US;
  if ((int32_t)(us - nextSampleUs) >= 0) nextSampleUs = us + SAMPLE_US;  // no catch-up burst

  Sample s;
  if (!readSample(s)) {
    if (++readFails >= 10) sensorFault("I2C reads failing");
    return;
  }
  readFails = 0;
  frozenCount = memcmp(&s, &prevSample, sizeof(s)) == 0 ? frozenCount + 1 : 0;
  prevSample = s;
  if (frozenCount >= 100) { sensorFault("data frozen"); return; }

  for (int i = 0; i < 3; i++) {
    imu.g[i] = s.g[i] / GYRO_LSB;
    imu.a[i] = s.a[i] / ACCEL_LSB;
  }
  if (calState != CAL_DONE) calibrationStep(imu, now);
  else if (wiz != WIZ_OFF)  wizardStep(imu, dt, now);
  else { processMotion(imu, dt, now); sendMovement(); }

  loopSamples++;
  uint32_t took = micros() - us;
  if (took > worstUs) worstUs = took;
}

// ===================================================================
//  SETUP / LOOP
// ===================================================================
void setup() {
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxBufferSize(1024);    // default 256 drops diagnostic lines
#endif
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);        // never stall when no PC is listening
#endif
  delay(1500);
  Serial.println("\nFlying Mouse starting");

  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_TOUCH, TOUCH_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);

  profile = PROFILES[DEFAULT_PROFILE];
  prefs.begin("flymouse", false);
  loadMapping();
  printMapping();

  mouse.begin();

  sensorOk = initSensor(true);
  if (!sensorOk && i2cHz > 100000) {
    Serial.println("Retrying at 100 kHz");
    i2cHz = 100000;
    sensorOk = initSensor(true);
  }
  Serial.println(sensorOk ? "Sensor ready" : "Sensor NOT ready (buttons still work)");
  if (sensorOk) startCalibration();
  lastRetryMs = millis();
  nextSampleUs = micros();
  printHelp();
}

void loop() {
  uint32_t now = millis();
  handleBluetooth(now);
  handleButtons(now);
  handleTouch(now);
  serviceSensor(now);
  handleSerial();

  static uint32_t lastDiag = 0;
  if (diag && now - lastDiag >= 250) {
    lastDiag = now;
    printStatus();
    diagX = diagY = 0;
  }
  delay(1);
}