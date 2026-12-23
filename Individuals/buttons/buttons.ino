#include <HijelHID_BLEMouse.h>

// Create BLE mouse
HijelBLEMouse mouse("Raj Air Mouse", "Raj Electronics");

void setup()
{
    Serial.begin(115200);

    // Start Bluetooth HID mouse
    mouse.begin();

    Serial.println("BLE Mouse started!");
    Serial.println("Connect it to your computer.");
}

void loop()
{
    // Wait until Bluetooth pairing is complete
    if (mouse.isPaired())
    {

        Serial.println("Sending RIGHT click");
        mouse.click(MouseButton::Right, 25);
        delay(3000);


        Serial.println("Sending LEFT click");

        mouse.click(MouseButton::Left, 25);

        delay(3000);
        Serial.println("Sending Double click");
        mouse.doubleClick(MouseButton::Left, 25); 
        delay(3000);  
    }
    else
    {
        Serial.println("Waiting for Bluetooth pairing...");
        delay(1000);
    }
}
