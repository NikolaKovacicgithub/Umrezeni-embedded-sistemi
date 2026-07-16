#include <Wire.h>
#include <Arduino_HTS221.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define SDA_PIN 21
#define SCL_PIN 22

#define GAS_PIN 34
#define FIRE_PIN 25

const char* ssid = "12345678";
const char* password = "12345678";

// MQTT broker
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "ues/nikola/room_node_01/sensors";

// WiFi and MQTT  objects
WiFiClient espClient;
PubSubClient client(espClient);

// Flame detection
unsigned long lastFireDetection = 0;
const unsigned long fireHoldTime = 7000; // 7 sec

// MQTT sending
unsigned long lastPublishTime = 0;
const unsigned long publishInterval = 2000; // 2 sec

// Connecting to WiFi
void connectToWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  // Serial print
  Serial.print("Connecting on WiFi: ");
  Serial.println(ssid);

  WiFi.disconnect(true);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;

  // 30 attempts to connect on WiFi, trying this every half second
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected successfully.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Error: WiFi couldnt connect.");
  }
}

// function for connecting on MQTT broker
void connectToMQTT() {
  while (!client.connected()) {
    Serial.print("Connecting to MQTT broker... ");

    String clientId = "ESP32_room_node_01_";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("Successfully connected on mqtt broker.");
    } else {
      Serial.print("neuspesno, rc=");
      Serial.print(client.state());
      Serial.println(" trying again.");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Starting system...");

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!HTS.begin()) {
    Serial.println("Error: HTS221 sensor couldnt be found!");
    while (1);
  }

  Serial.println("HTS221 sensor working.");

  // ESP32 ADC 0-4095
  analogReadResolution(12);

  // Flame sensor digital
  pinMode(FIRE_PIN, INPUT);

  // At the end of setup function, connect to WiFi and mqtt
  connectToWiFi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectToWiFi();
    return;
  }

  if (!client.connected()) {
    connectToMQTT();
  }

  // maintains the MQTT connection active
  client.loop();

  // Reading flame sensor
  int fireRaw = digitalRead(FIRE_PIN);

  // Flame sensor:
  // LOW = detected
  // HIGH = not detected
  if (fireRaw == LOW) {
    lastFireDetection = millis();
  }

  bool fireDetected = (millis() - lastFireDetection) < fireHoldTime;

  // MQTT poruka se salje na svakih 5 sekundi
  if (millis() - lastPublishTime >= publishInterval) {
    lastPublishTime = millis();

    float temperature = HTS.readTemperature();
    float humidity = HTS.readHumidity();

    int gasValue = analogRead(GAS_PIN);

    String status = "NORMAL";

    if (fireDetected) {
      status = "FIRE_ALARM";
    } else if (gasValue > 1700) {
      status = "GAS_WARNING";
    }

    StaticJsonDocument<256> doc;

    doc["device_id"] = "room_node_01";
    doc["temperature"] = temperature;
    doc["humidity"] = humidity;
    doc["gas_level"] = gasValue;
    doc["fire_detected"] = fireDetected;
    doc["status"] = status;

    // converting json document from memory into text
    String jsonMessage;
    serializeJson(doc, jsonMessage);

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidty: ");
    Serial.print(humidity);
    Serial.println(" %");

    Serial.print("Gas level: ");
    Serial.println(gasValue);

    Serial.print("Fire raw: ");
    Serial.println(fireRaw);

    Serial.print("Fire detected: ");
    Serial.println(fireDetected ? "YES" : "NO");

    Serial.print("Status: ");
    Serial.println(status);

    Serial.print("Sending MQTT message: ");
    Serial.println(jsonMessage);

    bool success = client.publish(mqtt_topic, jsonMessage.c_str());

    if (success) {
      Serial.println("MQTT message sent.");
    } else {
      Serial.println("Error: MQTT message didnt send.");
    }

    Serial.println("----------------------");
  }
}