
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println(" ESP32 BLUETOOTH RECEIVER");
    Serial.println("================================");

    // Start Bluetooth server
    BTStatus status = SerialBT.begin("ESP32_Temp_Receiver");

    if (!status)
    {
        Serial.print("Bluetooth Start Failed: ");
        Serial.println(status.toString());
        return;
    }

    Serial.println("Bluetooth Started Successfully!");

    // Get receiver Bluetooth MAC address
    BTAddress mac = SerialBT.getAddress();

    Serial.print("Receiver MAC Address: ");
    Serial.println(mac.toString());

    Serial.println("Waiting for transmitter...");
}

void loop()
{
    // Check client connection
    if (SerialBT.hasClient())
    {
        // Read incoming Bluetooth message
        if (SerialBT.available())
        {
            String receivedData = SerialBT.readStringUntil('\n');

            receivedData.trim();

            if (receivedData.length() > 0)
            {
                Serial.println("Data Received:");
                Serial.println(receivedData);
                Serial.println("-------------------------");
            }
        }
    }
    else
    {
        static unsigned long previousMillis = 0;

        if (millis() - previousMillis >= 2000)
        {
            previousMillis = millis();
            
            Serial.println("Waiting for transmitter...");
        }
    }
}
