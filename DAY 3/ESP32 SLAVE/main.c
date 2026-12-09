
#include "BluetoothSerial.h"
#include "DHT.h"

BluetoothSerial SerialBT;

// DHT11 configuration
#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// Receiver Bluetooth MAC address
BTAddress receiverAddress("10:06:1C:A3:0B:6E");

unsigned long previousMillis = 0;

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println(" ESP32 BLUETOOTH TRANSMITTER");
    Serial.println("================================");

    // Initialize DHT11
    dht.begin();

    // Start Bluetooth in master/client mode
    BTStatus status = SerialBT.begin(
        "ESP32_Temp_Transmitter", true
    );

    if (!status)
    {
        Serial.print("Bluetooth Start Failed: ");
        Serial.println(status.toString());
        while (true)
        {
            delay(1000);
        }
    }

    Serial.println("Bluetooth Master Started!");

    connectReceiver();
}

void connectReceiver()
{
    while (!SerialBT.connected())
    {
        Serial.println("Connecting to receiver...");

        BTStatus status = SerialBT.connect(receiverAddress);

        Serial.print("Connection status: ");
        Serial.println(status.toString());

        if (status && SerialBT.connected())
        {
            Serial.println("Bluetooth Connected Successfully!");
            break;
        }

        Serial.println("Connection Failed!");
        delay(3000);
    }
}

void loop()
{
    // Reconnect if receiver disconnects
    if (!SerialBT.connected())
    {
        Serial.println("Receiver disconnected!");
        connectReceiver();
        return;
    }

    // Read sensor every 2 seconds
    if (millis() - previousMillis >= 2000)
    {
        previousMillis = millis();

        float temperature = dht.readTemperature();
        float humidity = dht.readHumidity();

        if (isnan(temperature) || isnan(humidity))
        {
            Serial.println("DHT11 Sensor Error!");
            return;
        }

        // Prepare message
        String data = "Temperature: " +
                      String(temperature, 1) +
                      " C | Humidity: " +
                      String(humidity, 1) + " %";

        // Send through Bluetooth
        SerialBT.println(data);

        // Display locally
        Serial.println("Sending Data:");
        Serial.println(data);
        Serial.println("-------------------------");
    }
}
