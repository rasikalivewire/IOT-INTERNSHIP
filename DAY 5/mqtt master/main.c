
#include "BluetoothSerial.h"
#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>

BluetoothSerial SerialBT;
WebServer server(80);

// ---------------- WIFI ----------------
const char* ssid = "IOT";
const char* password = "123456789";

// ---------------- THINGSPEAK MQTT ----------------
const char* mqttServer = "mqtt3.thingspeak.com";
const int mqttPort = 1883;

// Enter credentials from ThingSpeak > Devices > MQTT
const char* mqttClientID = "GCEEGDImCh4XGiQgFDsFMwI";
const char* mqttUsername = "GCEEGDImCh4XGiQgFDsFMwI";
const char* mqttPassword = "gJCA9qejUSP0APP+WHmJv/XE";

// Enter your ThingSpeak Channel ID
const char* channelID = "3616067";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ---------------- SENSOR DATA ----------------
String sensorData = "Waiting for sensor data...";

float temperature = 0;
float humidity = 0;

bool sensorValid = false;
bool virtualAC = false;

unsigned long lastPublishTime = 0;
const unsigned long publishInterval = 20000;

// ---------------- PARSE SENSOR DATA ----------------
bool parseSensorData()
{
  int tempStart = sensorData.indexOf("Temperature:");
  int tempEnd = sensorData.indexOf("C", tempStart);

  int humStart = sensorData.indexOf("Humidity:");
  int humEnd = sensorData.indexOf("%", humStart);

  if (tempStart < 0 || tempEnd < 0 ||
      humStart < 0 || humEnd < 0)
  {
    return false;
  }

  String tempString =
      sensorData.substring(tempStart + 12, tempEnd);

  String humString =
      sensorData.substring(humStart + 9, humEnd);

  temperature = tempString.toFloat();
  humidity = humString.toFloat();

  return true;
}

// ---------------- VIRTUAL AC CONTROL ----------------
void updateVirtualAC()
{
  // Hysteresis prevents rapid ON/OFF switching
  if (temperature >= 30.0)
  {
    virtualAC = true;
  }
  else if (temperature <= 28.0)
  {
    virtualAC = false;
  }
}

// ---------------- WEBPAGE ----------------
void handleRoot()
{
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <title>Environment Monitoring</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">

    <style>
      body {
        font-family: Arial;
        text-align: center;
        background: #eaf2f8;
        padding: 25px;
      }

      .card {
        background: white;
        padding: 25px;
        margin: auto;
        max-width: 450px;
        border-radius: 15px;
        box-shadow: 0 4px 12px #aaa;
      }

      h1 {
        color: #145a8d;
      }

      #data {
        font-size: 20px;
        color: #117864;
        margin: 25px 0;
        white-space: pre-line;
      }
    </style>
  </head>

  <body>
    <div class="card">
      <h1>Environment Monitoring</h1>
      <h3>ESP32 Wireless Dashboard</h3>

      <div id="data">Waiting for sensor data...</div>

      <p>Live Sensor Readings</p>
    </div>

    <script>
      function updateData()
      {
        fetch('/data')
          .then(response => response.text())
          .then(data => {
            document.getElementById('data').innerText = data;
          })
          .catch(error => {
            document.getElementById('data').innerText =
              "Connection Error";
          });
      }

      updateData();
      setInterval(updateData, 2000);
    </script>
  </body>
  </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

// ---------------- SEND DATA TO BROWSER ----------------
void handleData()
{
  String displayData = sensorData;

  displayData += "\nVirtual AC: ";
  displayData += virtualAC ? "ON" : "OFF";

  displayData += "\nWiFi RSSI: ";
  displayData += String(WiFi.RSSI()) + " dBm";

  displayData += "\nBluetooth: ";
  displayData += SerialBT.hasClient() ? "Connected" : "Disconnected";

  displayData += "\nMQTT: ";
  displayData += mqttClient.connected() ? "Connected" : "Disconnected";

  server.send(200, "text/plain", displayData);
}

// ---------------- MQTT CONNECTION ----------------
void reconnectMQTT()
{
  if (mqttClient.connected())
    return;

  Serial.print("Connecting to ThingSpeak MQTT...");

  if (mqttClient.connect(
        mqttClientID,
        mqttUsername,
        mqttPassword))
  {
    Serial.println("Connected!");
  }
  else
  {
    Serial.print("MQTT Failed. State: ");
    Serial.println(mqttClient.state());
  }
}

// ---------------- PUBLISH TO THINGSPEAK ----------------
void publishToThingSpeak()
{
  if (!mqttClient.connected())
    return;

  if (!sensorValid)
  {
    Serial.println("No valid sensor data. Skipping upload.");
    return;
  }

  int wifiRSSI = WiFi.RSSI();
  int bluetoothStatus = SerialBT.hasClient() ? 1 : 0;
  int acStatus = virtualAC ? 1 : 0;

  String topic = "channels/";
  topic += channelID;
  topic += "/publish";

  String payload = "field1=" + String(temperature, 1);
  payload += "&field2=" + String(humidity, 1);
  payload += "&field3=" + String(acStatus);
  payload += "&field4=" + String(wifiRSSI);
  payload += "&field5=" + String(bluetoothStatus);

  Serial.println("Publishing to ThingSpeak:");
  Serial.println(payload);

  bool success = mqttClient.publish(
    topic.c_str(),
    payload.c_str()
  );

  if (success)
  {
    Serial.println("MQTT Publish request sent!");
  }
  else
  {
    Serial.println("MQTT Publish failed!");
  }
}

// ---------------- SETUP ----------------
void setup()
{
  Serial.begin(115200);
  delay(1000);

  // Start Bluetooth receiver
  if (!SerialBT.begin("ESP32_Temp_Receiver"))
  {
    Serial.println("Bluetooth Initialization Failed!");
    while (true) delay(1000);
  }

  Serial.println("Bluetooth Receiver Started!");

  // Connect WiFi
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  // Start web server
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();

  Serial.println("Web Server Started!");

  // Configure MQTT
  mqttClient.setServer(mqttServer, mqttPort);

  Serial.println("MQTT Configuration Completed!");
}

// ---------------- MAIN LOOP ----------------
void loop()
{
  // 1. Receive Bluetooth data
  if (SerialBT.available())
  {
    String receivedData =
        SerialBT.readStringUntil('\n');

    receivedData.trim();

    if (receivedData.length() > 0)
    {
      sensorData = receivedData;

      Serial.println("Received Sensor Data:");
      Serial.println(sensorData);

      sensorValid = parseSensorData();

      if (sensorValid)
      {
        updateVirtualAC();

        Serial.print("Temperature: ");
        Serial.println(temperature);

        Serial.print("Humidity: ");
        Serial.println(humidity);

        Serial.print("Virtual AC: ");
        Serial.println(virtualAC ? "ON" : "OFF");
      }
      else
      {
        Serial.println("Invalid sensor data format!");
      }

      Serial.println("--------------------");
    }
  }

  // 2. Handle webpage requests
  server.handleClient();

  // 3. Maintain MQTT connection
  if (WiFi.status() == WL_CONNECTED)
  {
    if (!mqttClient.connected())
    {
      reconnectMQTT();
    }

    mqttClient.loop();

    // 4. Publish every 20 seconds
    if (millis() - lastPublishTime >= publishInterval)
    {
      lastPublishTime = millis();
      publishToThingSpeak();
    }
  }
}
