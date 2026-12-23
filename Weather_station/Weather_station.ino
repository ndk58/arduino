#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <PubSubClient.h>
#include "secrets.h"

// WiFi and MQTT credentials
const char* ssid = WIFI_SSID;
const char* pass = WIFI_PASSWORD;
const char* mqtt_server = "192.168.178.81";   // IP di Home Assistant
const int mqtt_port = 1883;
const char* mqtt_user = MQTT_USER;
const char* mqtt_password = MQTT_PASSWORD;

WiFiClient client;                            // usato per OpenWeatherMap
WiFiClient espClient;                         // usato per MQTT
PubSubClient mqttClient(espClient);

// LED pins
const int ESP_BUILTIN_LED = 2;
const int rainLed   = 15;  // D8
const int clearLed  = 12;  // D6
const int snowLed   = 14;  // D5
const int hiTempLed = 13;  // D7
const int cloudsLed = 0;   // D3

// OpenWeatherMap
const char server[] = "api.openweathermap.org";
String nameOfCity = "Nuremberg,DE";
String apiKey = OPENWEATHER_API_KEY;

// JSON buffer
#define JSON_BUFF_DIMENSION 12288
String text;

// Timing
const unsigned long postInterval = 10UL * 60UL * 1000UL;  // 10 minuti
unsigned long lastConnectionTime = millis() - postInterval;

// Display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void reconnectMQTT() {
  Serial.println("Inizio connessione MQTT...");

  while (!mqttClient.connected()) {
    Serial.println("Tentativo MQTT...");
    Serial.print("Stato MQTT: ");
    Serial.println(mqttClient.state());

    if (mqttClient.connect("ESP8266_Meteo", mqtt_user, mqtt_password)) {
      Serial.println("MQTT connesso!");
      publishDiscovery();
    } else {
      Serial.print("MQTT fallito, rc=");
      Serial.println(mqttClient.state());
      delay(2000);
    }
  }
}


void setup() {
  Serial.begin(115200);

  pinMode(clearLed, OUTPUT);
  pinMode(rainLed, OUTPUT);
  pinMode(snowLed, OUTPUT);
  pinMode(hiTempLed, OUTPUT);
  pinMode(cloudsLed, OUTPUT);
  pinMode(ESP_BUILTIN_LED, OUTPUT);

  digitalWrite(clearLed, LOW);
  digitalWrite(rainLed, LOW);
  digitalWrite(snowLed, LOW);
  digitalWrite(hiTempLed, LOW);
  digitalWrite(cloudsLed, LOW);
  digitalWrite(ESP_BUILTIN_LED, HIGH);

  // Display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Serial.println("Connecting to WiFi...");
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }
  Serial.println("WiFi Connected");

  display.setCursor(0, 10);
  display.println("WiFi Connected");
  display.display();

  mqttClient.setServer(mqtt_server, mqtt_port);
  reconnectMQTT();

  // OTA
  ArduinoOTA.begin();

  text.reserve(JSON_BUFF_DIMENSION);
}

void publishDiscovery() {
  // Sensore temperatura attuale
  mqttClient.publish("homeassistant/sensor/meteo_temp_now/config",
    "{\"name\":\"Meteo Temp Now\",\"state_topic\":\"meteo/temp_now\","
    "\"unit_of_measurement\":\"°C\",\"device_class\":\"temperature\","
    "\"unique_id\":\"meteo_temp_now\"}", true);

  // Sensore temperatura previsione
  mqttClient.publish("homeassistant/sensor/meteo_temp_later/config",
    "{\"name\":\"Meteo Temp Later\",\"state_topic\":\"meteo/temp_later\","
    "\"unit_of_measurement\":\"°C\",\"device_class\":\"temperature\","
    "\"unique_id\":\"meteo_temp_later\"}", true);

  // Sensori testo meteo
  mqttClient.publish("homeassistant/sensor/meteo_weather_now/config",
    "{\"name\":\"Meteo Weather Now\",\"state_topic\":\"meteo/weather_now\","
    "\"unique_id\":\"meteo_weather_now\"}", true);

  mqttClient.publish("homeassistant/sensor/meteo_weather_later/config",
    "{\"name\":\"Meteo Weather Later\",\"state_topic\":\"meteo/weather_later\","
    "\"unique_id\":\"meteo_weather_later\"}", true);
}

void loop() {
  ArduinoOTA.handle();

  if (millis() - lastConnectionTime > postInterval) {
    lastConnectionTime = millis();
    makeHttpRequest();
  }

  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();
}

// HTTP request to OWM
void makeHttpRequest() {
  client.stop();
  display.clearDisplay();
  display.setCursor(0, 10);
  display.println("Updating weather...");
  display.display();

  if (!client.connect(server, 80)) {
    Serial.println("Connection failed");
    return;
  }

  client.print(String("GET /data/2.5/forecast?q=") + nameOfCity +
               "&APPID=" + apiKey +
               "&mode=json&units=metric&cnt=2 HTTP/1.1\r\n" +
               "Host: api.openweathermap.org\r\n" +
               "Connection: close\r\n\r\n");

  // Wait for response
  unsigned long timeout = millis();
  while (!client.available()) {
    if (millis() - timeout > 5000) {
      Serial.println(">>> Client Timeout!");
      client.stop();
      return;
    }
  }

  // --- NEW: Read HTTP status line ---
  String statusLine = client.readStringUntil('\n');
  Serial.print("HTTP Status Line: ");
  Serial.println(statusLine);

  int statusCode = statusLine.substring(9, 12).toInt();
  Serial.print("HTTP Status Code: ");
  Serial.println(statusCode);

  if (statusCode != 200) {
    Serial.println("HTTP ERROR: ");
    if (statusCode == 401) Serial.println(" → Unauthorized (API key errata)");
    if (statusCode == 404) Serial.println(" → City not found");
    if (statusCode == 429) Serial.println(" → Too many requests (rate limit)");
    if (statusCode >= 500) Serial.println(" → Server error");
    return;
  }

  // Skip headers
  while (client.available()) {
    String line = client.readStringUntil('\n');
    if (line == "\r") break;
  }

  // Read body
  text = client.readString();
  int jsonStart = text.indexOf('{');
  int jsonEnd   = text.lastIndexOf('}');

  if (jsonStart == -1 || jsonEnd == -1) {
    Serial.println("JSON not found");
    return;
  }

  String json = text.substring(jsonStart, jsonEnd + 1);
  parseJson(json);
}

// Parse JSON
void parseJson(const String& jsonString) {
  DynamicJsonDocument doc(JSON_BUFF_DIMENSION);

  DeserializationError error = deserializeJson(doc, jsonString);
  if (error) {
    Serial.print("JSON error: ");
    Serial.println(error.c_str());
    return;
  }

  JsonObject nowT = doc["list"][0];
  JsonObject later = doc["list"][1];

  float tempNow = nowT["main"]["temp"];
  float tempLater = later["main"]["temp"];
  String weatherNow = nowT["weather"][0]["description"].as<String>();
  String weatherLater = later["weather"][0]["description"].as<String>();

  // Display
  display.clearDisplay();
  display.setCursor(0, 5);
  display.print("Current Temp: ");
  display.print(tempNow);

  display.setCursor(0, 15);
  display.print("Now: ");
  display.print(weatherNow);

  display.setCursor(0, 35);
  display.print("Later Temp: ");
  display.print(tempLater);

  display.setCursor(0, 45);
  display.print("Later: ");
  display.print(weatherLater);
  display.display();

  // LED logic
  weatherLed(weatherNow, weatherLater, "clear");
  weatherLed(weatherNow, weatherLater, "rain");
  weatherLed(weatherNow, weatherLater, "snow");
  weatherLed(weatherNow, weatherLater, "cloud");

  temperatureLed(tempNow, tempLater);

  mqttClient.publish("meteo/temp_now", String(tempNow).c_str());
  mqttClient.publish("meteo/temp_later", String(tempLater).c_str());
  mqttClient.publish("meteo/weather_now", weatherNow.c_str());
  mqttClient.publish("meteo/weather_later", weatherLater.c_str());
}

// Temperature LED (voluto: NON spegne gli altri)
void temperatureLed(float Tnow, float Tlater) {
  if ((Tnow > 29) || (Tnow < 1))
    digitalWrite(hiTempLed, HIGH);
  else
    digitalWrite(hiTempLed, LOW);
}

// Weather LED logic
void weatherLed(const String& nowT, const String& later, const String& weatherType) {
  int indexLater = later.indexOf(weatherType);
  int broken = later.indexOf("broken");
  int scattered = later.indexOf("scattered");

  if (weatherType == "rain" && indexLater != -1) {
    digitalWrite(rainLed, HIGH);
    digitalWrite(clearLed, LOW);
    digitalWrite(snowLed, LOW);
    digitalWrite(cloudsLed, LOW);
  }

  else if (weatherType == "snow" && indexLater != -1) {
    digitalWrite(snowLed, HIGH);
    digitalWrite(clearLed, LOW);
    digitalWrite(rainLed, LOW);
    digitalWrite(cloudsLed, LOW);
  }

  else if (weatherType == "clear" && indexLater != -1) {
    digitalWrite(clearLed, HIGH);
    digitalWrite(rainLed, LOW);
    digitalWrite(snowLed, LOW);
    digitalWrite(cloudsLed, LOW);
  }

  else if (weatherType == "cloud") {
    if (broken != -1 || scattered != -1) {
      // Punto 4: broken/scattered = LED clear
      digitalWrite(clearLed, HIGH);
      digitalWrite(rainLed, LOW);
      digitalWrite(snowLed, LOW);
      digitalWrite(cloudsLed, LOW);
    }
    else if (indexLater != -1) {
      digitalWrite(cloudsLed, HIGH);
      digitalWrite(clearLed, LOW);
      digitalWrite(rainLed, LOW);
      digitalWrite(snowLed, LOW);
    }
  }
}