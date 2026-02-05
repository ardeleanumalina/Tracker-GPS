#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>

const char* ssid = "Redmi Note 13";
const char* password = "Hotspot2001";

const char* serverUrl = "https://gps-tracker-backend-g1w7.onrender.com/api/locations";
const char* deviceId = "ESP32_003";

TinyGPSPlus gps;
HardwareSerial GPSSerial(2);

static const int RXPin = 16;
static const int TXPin = 17;
static const uint32_t GPSBaud = 9600;

const int LED_PIN = 2;

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000;

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  GPSSerial.begin(GPSBaud, SERIAL_8N1, RXPin, TXPin);

  connectToWiFi();
}

void loop() {
  while (GPSSerial.available()) {
    gps.encode(GPSSerial.read());
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi deconectat. Reconectare...");
    connectToWiFi();
  }

  if (gps.location.isValid() && gps.satellites.value() > 0) {

    unsigned long now = millis();
    if (now - lastSendTime >= sendInterval) {
      lastSendTime = now;

      sendGPSData();
    }

  } else {
    Serial.println("GPS activ, se cauta sateliti");
    delay(2000);
  }
}

void connectToWiFi() {
  Serial.print("Conectare la WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi conectat");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    digitalWrite(LED_PIN, HIGH);
  } else {
    Serial.println("\nEroare conectare WiFi");
  }
}

void sendGPSData() {

  float latitude = gps.location.lat();
  float longitude = gps.location.lng();
  float altitude = gps.altitude.meters();
  int satellites = gps.satellites.value();
  float speed = gps.speed.kmph();

  Serial.println("\n--- DATE GPS ---");
  Serial.print("Latitudine: ");
  Serial.println(latitude, 6);
  Serial.print("Longitudine: ");
  Serial.println(longitude, 6);
  Serial.print("Altitudine: ");
  Serial.print(altitude);
  Serial.println(" m");
  Serial.print("Viteza: ");
  Serial.print(speed);
  Serial.println(" km/h");
  Serial.print("Sateliti: ");
  Serial.println(satellites);

  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Content-Type", "application/json");

  StaticJsonDocument<256> doc;
  doc["device_id"] = deviceId;
  doc["latitude"] = latitude;
  doc["longitude"] = longitude;
  doc["speed"] = speed;
  doc["satellites"] = satellites;
  doc["altitude"] = altitude;

  String payload;
  serializeJson(doc, payload);

  Serial.print("Payload JSON: ");
  Serial.println(payload);

  int responseCode = http.POST(payload);

  if (responseCode > 0) {
    Serial.print("Raspuns server HTTP: ");
    Serial.println(responseCode);
    Serial.println(http.getString());
  } else {
    Serial.println("Eroare trimitere date catre server");
  }

  http.end();
}
