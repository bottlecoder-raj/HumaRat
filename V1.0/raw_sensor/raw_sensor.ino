
#include <Wire.h>
#include <math.h>

#define SDA_PIN 8
#define SCL_PIN 9
#define MPU_ADDR 0x68

#define PWR_MGMT_1  0x6B
#define GYRO_CONFIG 0x1B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B

#define CALIBRATION_SAMPLES 500
#define SAMPLE_INTERVAL_US 10000  // 100 Hz

// Raw sensor readings
int16_t rawAX, rawAY, rawAZ;
int16_t rawGX, rawGY, rawGZ;

// Corrected sensor readings
float ax, ay, az;
float gx, gy, gz;

// Gyroscope calibration
float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

// Accelerometer calibration from your six-position test
const float accelBiasX = -8339.59;
const float accelBiasY = -6891.62;
const float accelBiasZ = -3770.60;

const float accelScaleX = 16340.15;
const float accelScaleY = 16203.32;
const float accelScaleZ = 16528.34;

unsigned long previousSample = 0;

// --------------------------------------
// WRITE REGISTER
// --------------------------------------
bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);

  return Wire.endTransmission() == 0;
}

// --------------------------------------
// READ REGISTER
// --------------------------------------
uint8_t readRegister(uint8_t reg) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0)
    return 0xFF;

  if (Wire.requestFrom(MPU_ADDR, 1, true) != 1)
    return 0xFF;

  return Wire.read();
}

// --------------------------------------
// READ ACCEL + GYRO
// --------------------------------------
bool readMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(ACCEL_XOUT_H);

  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom(MPU_ADDR, 14, true) != 14)
    return false;

  uint8_t data[14];

  for (int i = 0; i < 14; i++) {
    data[i] = Wire.read();
  }

  rawAX = (int16_t)((uint16_t)data[0] << 8 | data[1]);
  rawAY = (int16_t)((uint16_t)data[2] << 8 | data[3]);
  rawAZ = (int16_t)((uint16_t)data[4] << 8 | data[5]);

  // Temperature bytes: data[6], data[7]

  rawGX = (int16_t)((uint16_t)data[8] << 8 | data[9]);
  rawGY = (int16_t)((uint16_t)data[10] << 8 | data[11]);
  rawGZ = (int16_t)((uint16_t)data[12] << 8 | data[13]);

  return true;
}

// --------------------------------------
// CONVERT SENSOR READINGS
// --------------------------------------
void convertReadings() {

  // Accelerometer: calibrated output in g
  ax = (rawAX - accelBiasX) / accelScaleX;
  ay = (rawAY - accelBiasY) / accelScaleY;
  az = (rawAZ - accelBiasZ) / accelScaleZ;

  // Gyroscope: convert to degrees/second
  gx = rawGX / 131.0 - gyroBiasX;
  gy = rawGY / 131.0 - gyroBiasY;
  gz = rawGZ / 131.0 - gyroBiasZ;
}

// --------------------------------------
// GYROSCOPE CALIBRATION
// --------------------------------------
void calibrateGyro() {

  Serial.println();
  Serial.println("GYRO CALIBRATION");
  Serial.println("Keep sensor completely STILL.");

  delay(2000);

  long sumX = 0;
  long sumY = 0;
  long sumZ = 0;

  for (int i = 0; i < CALIBRATION_SAMPLES; i++) {

    if (readMPU()) {
      sumX += rawGX;
      sumY += rawGY;
      sumZ += rawGZ;
    }

    delay(5);
  }

  gyroBiasX = (sumX / (float)CALIBRATION_SAMPLES) / 131.0;
  gyroBiasY = (sumY / (float)CALIBRATION_SAMPLES) / 131.0;
  gyroBiasZ = (sumZ / (float)CALIBRATION_SAMPLES) / 131.0;

  Serial.println("Calibration complete.");

  Serial.print("Gyro bias X: ");
  Serial.println(gyroBiasX, 4);

  Serial.print("Gyro bias Y: ");
  Serial.println(gyroBiasY, 4);

  Serial.print("Gyro bias Z: ");
  Serial.println(gyroBiasZ, 4);
}

// --------------------------------------
// SETUP
// --------------------------------------
void setup() {

  Serial.begin(115200);
  delay(1000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  Serial.println();
  Serial.println("MPU ACCELEROMETER VALIDATION");

  if (!writeRegister(PWR_MGMT_1, 0x00)) {
    Serial.println("MPU communication error!");
    while (1);
  }

  writeRegister(ACCEL_CONFIG, 0x00); // +/- 2g
  writeRegister(GYRO_CONFIG, 0x00);  // +/- 250 deg/s

  delay(100);

  Serial.println();
  Serial.println("--- REGISTER CHECK ---");

  Serial.print("WHO_AM_I: 0x");
  Serial.println(readRegister(0x75), HEX);

  Serial.print("PWR_MGMT_1: 0x");
  Serial.println(readRegister(0x6B), HEX);

  Serial.print("ACCEL_CONFIG: 0x");
  Serial.println(readRegister(0x1C), HEX);

  Serial.print("GYRO_CONFIG: 0x");
  Serial.println(readRegister(0x1B), HEX);

  calibrateGyro();

  Serial.println();
  Serial.println("Starting 100 Hz readings...");
  Serial.println("AX,AY,AZ,GX,GY,GZ,ACC_MAG");
  
  previousSample = micros();
}

// --------------------------------------
// MAIN LOOP
// --------------------------------------
void loop() {

  unsigned long now = micros();

  if ((unsigned long)(now - previousSample) >= SAMPLE_INTERVAL_US) {

    previousSample += SAMPLE_INTERVAL_US;

    if (readMPU()) {

      convertReadings();

      float accelMagnitude = sqrtf(
        ax * ax +
        ay * ay +
        az * az
      );

      Serial.print(ax, 3);
      Serial.print(",");

      Serial.print(ay, 3);
      Serial.print(",");

      Serial.print(az, 3);
      Serial.print(",");

      Serial.print(gx, 3);
      Serial.print(",");

      Serial.print(gy, 3);
      Serial.print(",");

      Serial.print(gz, 3);
      Serial.print(",");

      Serial.println(accelMagnitude, 3);
    }
  }
}
