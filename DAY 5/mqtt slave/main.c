
#include "BluetoothSerial.h"
#include "DHT.h"

BluetoothSerial SerialBT;

#define DHTPIN 4
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// ESP32-2 Bluetooth MAC address
BTAddress receiverAddress("90:15:06:5d:25:9a");

unsigned long previousMillis = 0;

void connectReceiver()
{
  while (!SerialBT.connected())
  {
    Serial.println("Connecting to ESP32-2...");

    BTStatus status = SerialBT.connect(receiverAddress);

    Serial.println(status.toString());

    if (status && SerialBT.connected())
    {
      Serial.println("Bluetooth Connected!");
      break;
    }

    Serial.println("Connection Failed!");
    delay(3000);
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  dht.begin();

  // Start Bluetooth in Master mode
  BTStatus status = SerialBT.begin(
    "ESP32_Temp_Transmitter", true
  );

  if (!status)
  {
    Serial.println("Bluetooth Start Failed!");
    while (true) delay(1000);
  }

  Serial.println("Bluetooth Master Started!");

  connectReceiver();
}

void loop()
{
  if (!SerialBT.connected())
  {
    Serial.println("Receiver Disconnected!");
    connectReceiver();
    return;
  }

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

    String data = "Temperature: " +
                  String(temperature, 1) +
                  " C | Humidity: " +
                  String(humidity, 1) + " %";

    SerialBT.println(data);

    Serial.println("Sending Data:");
    Serial.println(data);
    Serial.println("--------------------");
  }
}
