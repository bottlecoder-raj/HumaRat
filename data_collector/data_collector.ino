
#include <Wire.h>
#include <math.h>

#define SDA_PIN 8
#define SCL_PIN 9
#define MPU_ADDR 0x68

#define SAMPLE_COUNT 200
#define SAMPLE_INTERVAL_US 10000  // 100 Hz

#define PWR_MGMT_1  0x6B
#define GYRO_CONFIG 0x1B
#define ACCEL_CONFIG 0x1C
#define ACCEL_XOUT_H 0x3B

// Your validated accelerometer calibration
const float accelBiasX = -8339.59;
const float accelBiasY = -6891.62;
const float accelBiasZ = -3770.60;

const float accelScaleX = 16340.15;
const float accelScaleY = 16203.32;
const float accelScaleZ = 16528.34;

// Gyroscope bias
float gyroBiasX = 0;
float gyroBiasY = 0;
float gyroBiasZ = 0;

// Raw readings
int16_t rawAX, rawAY, rawAZ;
int16_t rawGX, rawGY, rawGZ;

// Converted readings
float ax, ay, az;
float gx, gy, gz;

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool readMPU() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(ACCEL_XOUT_H);

  if (Wire.endTransmission(false) != 0)
    return false;

  if (Wire.requestFrom(MPU_ADDR, 14, true) != 14)
    return false;

  uint8_t d[14];

  for (int i = 0; i < 14; i++)
    d[i] = Wire.read();

  rawAX = (int16_t)((uint16_t)d[0] << 8 | d[1]);
  rawAY = (int16_t)((uint16_t)d[2] << 8 | d[3]);
  rawAZ = (int16_t)((uint16_t)d[4] << 8 | d[5]);

  rawGX = (int16_t)((uint16_t)d[8] << 8 | d[9]);
  rawGY = (int16_t)((uint16_t)d[10] << 8 | d[11]);
  rawGZ = (int16_t)((uint16_t)d[12] << 8 | d[13]);

  return true;
}

void convertReadings() {
  ax = (rawAX - accelBiasX) / accelScaleX;
  ay = (rawAY - accelBiasY) / accelScaleY;
  az = (rawAZ - accelBiasZ) / accelScaleZ;

  gx = rawGX / 131.0 - gyroBiasX;
  gy = rawGY / 131.0 - gyroBiasY;
  gz = rawGZ / 131.0 - gyroBiasZ;
}

void calibrateGyro() {
  Serial.println("Keep sensor STILL for gyro calibration.");
  delay(2000);

  long sx = 0, sy = 0, sz = 0;
  int valid = 0;

  for (int i = 0; i < 500; i++) {
    if (readMPU()) {
      sx += rawGX;
      sy += rawGY;
      sz += rawGZ;
      valid++;
    }
    delay(5);
  }

  if (valid == 0) {
    Serial.println("ERROR: Gyro calibration failed.");
    while (true) delay(1000);
  }

  gyroBiasX = (sx / (float)valid) / 131.0;
  gyroBiasY = (sy / (float)valid) / 131.0;
  gyroBiasZ = (sz / (float)valid) / 131.0;

  Serial.println("Gyro calibration complete.");
}

void captureRecording() {
  Serial.println("BEGIN");

  unsigned long start = micros();

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    unsigned long target = start + (unsigned long)i * SAMPLE_INTERVAL_US;

    while ((long)(micros() - target) < 0) {
      // Wait for the next 100 Hz sample time.
    }

    if (!readMPU()) {
      Serial.println("ERROR");
      return;
    }

    convertReadings();

    // D, sample number, timestamp, ax, ay, az, gx, gy, gz
    Serial.print("D,");
    Serial.print(i);
    Serial.print(",");
    Serial.print(millis());
    Serial.print(",");
    Serial.print(ax, 5);
    Serial.print(",");
    Serial.print(ay, 5);
    Serial.print(",");
    Serial.print(az, 5);
    Serial.print(",");
    Serial.print(gx, 5);
    Serial.print(",");
    Serial.print(gy, 5);
    Serial.print(",");
    Serial.println(gz, 5);
  }

  Serial.println("END");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  if (!writeRegister(PWR_MGMT_1, 0x00)) {
    Serial.println("ERROR: MPU not detected.");
    while (true) delay(1000);
  }

  writeRegister(ACCEL_CONFIG, 0x00);
  writeRegister(GYRO_CONFIG, 0x00);

  delay(100);

  calibrateGyro();

  Serial.println("READY");
  Serial.println("Send S to capture 200 samples.");
}

void loop() {
  if (Serial.available()) {
    char command = Serial.read();

    if (command == 'S' || command == 's') {
      captureRecording();
      Serial.println("READY");
    }
  }
}
