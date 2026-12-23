
#include <Wire.h>
#include <HijelHID_BLEMouse.h>

#define MPU_ADDR 0x68
#define SDA_PIN 8
#define SCL_PIN 9

HijelBLEMouse mouse("Raj Air Mouse", "Raj Electronics");

// Raw sensor values
int16_t axRaw, ayRaw, azRaw;
int16_t gxRaw, gyRaw, gzRaw;

// Converted gyro values
float gx, gy, gz;

// Cursor settings
float sensitivity = 0.7;
float deadband = 2.0;

void writeMPU(uint8_t reg, uint8_t value)
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

bool readMPU()
{
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);

    if (Wire.endTransmission(false) != 0)
        return false;

    if (Wire.requestFrom(MPU_ADDR, (uint8_t)14) != 14)
        return false;

    axRaw = (Wire.read() << 8) | Wire.read();
    ayRaw = (Wire.read() << 8) | Wire.read();
    azRaw = (Wire.read() << 8) | Wire.read();

    // Skip temperature
    Wire.read();
    Wire.read();

    gxRaw = (Wire.read() << 8) | Wire.read();
    gyRaw = (Wire.read() << 8) | Wire.read();
    gzRaw = (Wire.read() << 8) | Wire.read();

    // Convert gyro to degrees per second
    gx = gxRaw / 131.0;
    gy = gyRaw / 131.0;
    gz = gzRaw / 131.0;

    return true;
}

void setup()
{
    Serial.begin(115200);

    Wire.begin(SDA_PIN, SCL_PIN);

    // Configure MPU6050
    writeMPU(0x6B, 0x00);
    writeMPU(0x1B, 0x00);
    writeMPU(0x1C, 0x00);

    // Start BLE mouse
    mouse.begin();

    Serial.println("Air Mouse Ready");
}

void loop()
{
    if (!mouse.isPaired())
        return;

    if (!readMPU())
        return;

    // Convert gyro readings into cursor movement
    float moveX = -gy * sensitivity;
    float moveY = -gx * sensitivity;

    // Remove small unwanted movements
    if (abs(moveX) < deadband)
        moveX = 0;

    if (abs(moveY) < deadband)
        moveY = 0;

    // Limit movement
    moveX = constrain(moveX, -100, 100);
    moveY = constrain(moveY, -100, 100);

    // Send movement only if required
    if (moveX != 0 || moveY != 0)
    {
        mouse.move((int)moveX, (int)moveY);
    }

    delay(10);
}
