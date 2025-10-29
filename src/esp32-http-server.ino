/* ESP32 HTTP IoT Server with DHT22 and LED for Wokwi.com */

#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <uri/UriBraces.h>
#include "DHT.h"

#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""
#define WIFI_CHANNEL 6  // Speeds up connection

#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

#define LED_PIN 5
bool ledState = false;

WebServer server(80);

void handleRoot() {
  // Optional: Simple HTML for monitoring (refresh to see updates)
  String response = R"(
    <!DOCTYPE html><html>
      <head>
        <title>ESP32 Sensor & LED Demo</title>
        <meta name="viewport" content="width=device-width, initial-scale=1">
        <style>
          html { font-family: sans-serif; text-align: center; }
          body { display: inline-flex; flex-direction: column; }
          h1 { margin-bottom: 1.2em; } 
          h2 { margin: 0; }
          div { display: grid; grid-template-columns: 1fr; grid-gap: 1em; }
          .btn { background-color: #5B5; border: none; color: #fff; padding: 0.5em 1em;
                 font-size: 2em; text-decoration: none }
          .btn.OFF { background-color: #333; }
          .sensor { font-size: 1.5em; margin: 1em 0; }
        </style>
      </head>
      <body>
        <h1>ESP32 Sensor & LED</h1>
        <div>
          <h2>LED Status</h2>
          <span class="btn LED_CLASS">LED_TEXT</span>
        </div>
        <div class="sensor">
          <h2>Sensor Data</h2>
          <p>Temperature: TEMP °C</p>
          <p>Humidity: HUM %</p>
        </div>
      </body>
    </html>
  )";

  // Read current sensor values
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {
    response.replace("TEMP", "Error");
    response.replace("HUM", "Error");
  } else {
    response.replace("TEMP", String(temp));
    response.replace("HUM", String(hum));
  }

  // Replace LED placeholders
  String ledClass = ledState ? "" : "OFF";
  String ledText = ledState ? "ON" : "OFF";
  response.replace("LED_CLASS", ledClass);
  response.replace("LED_TEXT", ledText);

  server.send(200, "text/html", response);
}

void handleSensor() {
  // Endpoint for Python to GET sensor data as JSON
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  String json = "{";
  if (isnan(temp) || isnan(hum)) {
    json += "\"error\":\"Failed to read sensor\"";
  } else {
    json += "\"temp\":" + String(temp) + ",\"hum\":" + String(hum);
  }
  json += "}";

  server.send(200, "application/json", json);
}

void handleLed() {
  // Endpoint: /led/on or /led/off
  String stateStr = server.pathArg(0);
  ledState = (stateStr == "on");
  digitalWrite(LED_PIN, ledState ? HIGH : LOW);

  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  Serial.print("Connecting to WiFi ");
  Serial.print(WIFI_SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(100);
    Serial.print(".");
  }
  Serial.println(" Connected!");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);  // Optional monitoring page
  server.on("/sensor", handleSensor);  // GET sensor data
  server.on(UriBraces("/led/{}"), handleLed);  // Set LED state

  server.begin();
  Serial.println("HTTP server started[](http://localhost:8180)");
}

void loop() {
  server.handleClient();
  delay(2);  // Small delay for stability
}