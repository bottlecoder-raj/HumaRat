
#include <Wire.h>
#include <math.h>
#include <HijelHID_BLEMouse.h>

// ==========================================
// BLE MOUSE
// ==========================================
HijelBLEMouse mouse("Raj's Air Mouse", "Rajnarayan Hazra");

// ==========================================
// PIN CONFIGURATION
// ==========================================
#define SDA_PIN 8
#define SCL_PIN 9
#define MOTOR_PIN 0

#define MPU_ADDR 0x68

// ==========================================
// MODE CONFIGURATION
// ==========================================
enum AirMouseMode {
  MOTION_MODE,
  BUTTON_MODE
};

AirMouseMode currentMode = MOTION_MODE;

// ==========================================
// CURSOR CONFIGURATION
// ==========================================
float cursorSensitivity = 0.7;

const unsigned long UPDATE_INTERVAL = 10;
unsigned long lastUpdate = 0;

// ==========================================
// MPU6050 VARIABLES
// ==========================================
float gxOffset = 0;
float gyOffset = 0;
float gzOffset = 0;

float axOffset = 0;
float ayOffset = 0;
float azOffset = 0;

float gx = 0, gy = 0, gz = 0;
float ax = 0, ay = 0, az = 0;

// ==========================================
// PINCH DETECTION
// ==========================================

// Pinch is detected using rapid motion.
// MPU6050 cannot directly sense finger contact.

const float PINCH_GYRO_THRESHOLD = 350.0;
const float PINCH_IMPACT_THRESHOLD = 0.35;

const float PINCH_REARM_GYRO = 120.0;

const unsigned long PINCH_COOLDOWN = 500;
const unsigned long PINCH_REARM_TIME = 200;

float filteredGyro = 0;
float filteredImpact = 0;

bool pinchArmed = true;

unsigned long lastPinch = 0;
unsigned long pinchReleaseStart = 0;

// ==========================================
// TAP DETECTION - BUTTON MODE
// ==========================================

const float LIGHT_TAP_THRESHOLD = 0.45;
const float HARD_TAP_THRESHOLD = 1.65;

const unsigned long TAP_WINDOW = 80;
const unsigned long TAP_COOLDOWN = 300;

bool tapActive = false;

float tapPeak = 0;

unsigned long tapStart = 0;
unsigned long lastTap = 0;

// ==========================================
// MOTOR CONFIGURATION
// ==========================================

const unsigned long MOTOR_DURATION = 65;

unsigned long motorStart = 0;
bool motorActive = false;

// ==========================================
// MPU REGISTER FUNCTIONS
// ==========================================

void writeMPU(byte reg, byte value) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// ==========================================
// READ MPU6050
// ==========================================

bool readMPU() {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MPU_ADDR, 14, true) != 14) {
    return false;
  }

  int16_t rawAX = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawAY = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawAZ = (int16_t)((Wire.read() << 8) | Wire.read());

  Wire.read();
  Wire.read();

  int16_t rawGX = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawGY = (int16_t)((Wire.read() << 8) | Wire.read());
  int16_t rawGZ = (int16_t)((Wire.read() << 8) | Wire.read());

  ax = rawAX / 16384.0 - axOffset;
  ay = rawAY / 16384.0 - ayOffset;
  az = rawAZ / 16384.0 - azOffset;

  gx = rawGX / 131.0 - gxOffset;
  gy = rawGY / 131.0 - gyOffset;
  gz = rawGZ / 131.0 - gzOffset;

  return true;
}

// ==========================================
// CALIBRATION
// ==========================================

void calibrateMPU() {

  Serial.println();
  Serial.println("MPU6050 Calibration");
  Serial.println("Keep index finger stationary...");

  delay(1500);

  float sx = 0, sy = 0, sz = 0;
  float sgx = 0, sgy = 0, sgz = 0;

  const int samples = 500;
  int validSamples = 0;

  for (int i = 0; i < samples; i++) {

    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);

    if (Wire.requestFrom(MPU_ADDR, 14, true) != 14) {
      delay(3);
      continue;
    }

    int16_t x = (int16_t)((Wire.read() << 8) | Wire.read());
    int16_t y = (int16_t)((Wire.read() << 8) | Wire.read());
    int16_t z = (int16_t)((Wire.read() << 8) | Wire.read());

    Wire.read();
    Wire.read();

    int16_t rx = (int16_t)((Wire.read() << 8) | Wire.read());
    int16_t ry = (int16_t)((Wire.read() << 8) | Wire.read());
    int16_t rz = (int16_t)((Wire.read() << 8) | Wire.read());

    sx += x / 16384.0;
    sy += y / 16384.0;
    sz += z / 16384.0;

    sgx += rx / 131.0;
    sgy += ry / 131.0;
    sgz += rz / 131.0;

    validSamples++;

    delay(3);
  }

  if (validSamples < 100) {
    Serial.println("Calibration failed!");
    return;
  }

  axOffset = sx / validSamples;
  ayOffset = sy / validSamples;
  azOffset = (sz / validSamples) - 1.0;

  gxOffset = sgx / validSamples;
  gyOffset = sgy / validSamples;
  gzOffset = sgz / validSamples;

  Serial.println("Calibration complete!");
}

// ==========================================
// MOTOR FEEDBACK
// ==========================================

void vibrate() {

  digitalWrite(MOTOR_PIN, HIGH);

  motorStart = millis();
  motorActive = true;
}

void updateMotor() {

  if (motorActive &&
      millis() - motorStart >= MOTOR_DURATION) {

    digitalWrite(MOTOR_PIN, LOW);
    motorActive = false;
  }
}

// ==========================================
// CLICK FUNCTIONS
// ==========================================

void leftClick() {

  mouse.click(MouseButton::Left, 25);

  vibrate();

  Serial.println("LEFT CLICK");
}

void rightClick() {

  mouse.click(MouseButton::Right, 25);

  vibrate();

  Serial.println("RIGHT CLICK");
}

// ==========================================
// MODE SWITCHING
// ==========================================

void switchMode() {

  if (currentMode == MOTION_MODE) {

    currentMode = BUTTON_MODE;

    Serial.println();
    Serial.println("========== BUTTON MODE ==========");
    Serial.println("Light tap = RIGHT CLICK");
    Serial.println("Hard tap  = LEFT CLICK");

  } else {

    currentMode = MOTION_MODE;

    Serial.println();
    Serial.println("========== MOTION MODE ==========");
    Serial.println("Cursor tracking enabled");
  }

  // Reset tap detection after switching
  tapActive = false;
  tapPeak = 0;

  // Clear filters to avoid false gestures
  filteredImpact = 0;
  filteredGyro = 0;

  pinchArmed = false;
  pinchReleaseStart = 0;

  lastPinch = millis();
}

// ==========================================
// PINCH DETECTION
// ==========================================

void detectPinch() {

  unsigned long now = millis();

  float gyroMagnitude =
    sqrt(gx * gx + gy * gy + gz * gz);

  float acceleration =
    sqrt(ax * ax + ay * ay + az * az);

  float impact = fabs(acceleration - 1.0);

  filteredGyro =
    0.7 * filteredGyro +
    0.3 * gyroMagnitude;

  filteredImpact =
    0.65 * filteredImpact +
    0.35 * impact;

  // Rearm only after finger settles
  if (!pinchArmed) {

    if (filteredGyro < PINCH_REARM_GYRO) {

      if (pinchReleaseStart == 0) {
        pinchReleaseStart = now;
      }

      if (now - pinchReleaseStart >= PINCH_REARM_TIME) {
        pinchArmed = true;
      }

    } else {
      pinchReleaseStart = 0;
    }

    return;
  }

  // Detect pinch-like motion
  if (filteredGyro > PINCH_GYRO_THRESHOLD &&
      filteredImpact > PINCH_IMPACT_THRESHOLD &&
      now - lastPinch > PINCH_COOLDOWN) {

    switchMode();

    pinchArmed = false;
    lastPinch = now;
  }
}

// ==========================================
// TAP DETECTION
// BUTTON MODE ONLY
// ==========================================

void detectTap() {

  unsigned long now = millis();

  float acceleration =
    sqrt(ax * ax + ay * ay + az * az);

  float impact = fabs(acceleration - 1.0);

  // Start a tap measurement window
  if (!tapActive &&
      impact >= LIGHT_TAP_THRESHOLD &&
      now - lastTap >= TAP_COOLDOWN) {

    tapActive = true;
    tapStart = now;
    tapPeak = impact;
  }

  if (!tapActive) {
    return;
  }

  // Track maximum impact during the tap
  if (impact > tapPeak) {
    tapPeak = impact;
  }

  // Classify after the short measurement window
  if (now - tapStart >= TAP_WINDOW) {

    if (tapPeak >= HARD_TAP_THRESHOLD) {

      leftClick();

    } else {

      rightClick();
    }

    lastTap = now;

    tapActive = false;
    tapPeak = 0;
  }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  // Wake MPU6050
  writeMPU(0x6B, 0x00);

  // Accelerometer +/- 2g
  writeMPU(0x1C, 0x00);

  // Gyroscope +/- 250 dps
  writeMPU(0x1B, 0x00);

  delay(100);

  calibrateMPU();

  Serial.println();
  Serial.println("Starting BLE Air Mouse...");

  mouse.begin();

  Serial.println("BLE Air Mouse Ready!");
  Serial.println("Initial mode: MOTION MODE");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  unsigned long now = millis();

  updateMotor();

  if (now - lastUpdate < UPDATE_INTERVAL) {
    return;
  }

  lastUpdate = now;

  if (!readMPU()) {
    return;
  }

  if (!mouse.isConnected()) {
    return;
  }

  // ========================================
  // PINCH MODE SWITCHING
  // ========================================

  detectPinch();

  // ========================================
  // MOTION MODE
  // ========================================

  if (currentMode == MOTION_MODE) {

    // Preserve original tracking with inverted axes
    float moveX = -gy * cursorSensitivity;
    float moveY = -gx * cursorSensitivity;

    // Deadband
    if (fabs(moveX) < 2.0) moveX = 0;
    if (fabs(moveY) < 2.0) moveY = 0;

    mouse.move(
      (int8_t)constrain((int)moveX, -100, 100),
      (int8_t)constrain((int)moveY, -100, 100)
    );
  }

  // ========================================
  // BUTTON MODE
  // ========================================

  else if (currentMode == BUTTON_MODE) {

    // No cursor movement in button mode
    detectTap();
  }
}
