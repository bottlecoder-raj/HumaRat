
#define MOTOR_PIN 0

void setup()
{
    // 5 kHz PWM, 8-bit resolution
    ledcAttach(MOTOR_PIN, 5000, 8);
}

void loop()
{
    // Fade IN
    for (int intensity = 0; intensity <= 255; intensity++)
    {
        ledcWrite(MOTOR_PIN, intensity);
        delay(8);
    }

    // Fade OUT
    for (int intensity = 255; intensity >= 0; intensity--)
    {
        ledcWrite(MOTOR_PIN, intensity);
        delay(8);
    }

    delay(500);
}
