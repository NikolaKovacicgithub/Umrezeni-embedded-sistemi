#include <Wire.h>
#include <Arduino_HTS221.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define SDA_PIN 21
#define SCL_PIN 22

#define GAS_PIN 34
#define FIRE_PIN 25

const char* ssid = ".......";
const char* password = ".....";

// MQTT broker
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* mqtt_topic = "ues/nikola/room_node_01/sensors";

WiFiClient espClient;
PubSubClient client(espClient);

// Flame detekcija
unsigned long lastFireDetection = 0;
const unsigned long fireHoldTime = 7000; // 10 sekundi

// MQTT slanje
unsigned long lastPublishTime = 0;
const unsigned long publishInterval = 2000; // 5 sekundi

void connectToWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.print("Povezivanje na WiFi: ");
  Serial.println(ssid);

  WiFi.disconnect(true);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi konekcija uspesna.");
    Serial.print("IP adresa: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Greska: WiFi konekcija nije uspela.");
  }
}

void connectToMQTT() {
  while (!client.connected()) {
    Serial.print("Povezivanje na MQTT broker... ");

    String clientId = "ESP32_room_node_01_";
    clientId += String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("uspesno.");
    } else {
      Serial.print("neuspesno, rc=");
      Serial.print(client.state());
      Serial.println(" pokusavam ponovo za 3 sekunde.");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Pokretanje sistema...");

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!HTS.begin()) {
    Serial.println("Greska: HTS221 senzor nije pronadjen!");
    while (1);
  }

  Serial.println("HTS221 senzor je uspesno pokrenut.");

  // ESP32 ADC rezolucija: 0-4095
  analogReadResolution(12);

  // Flame senzor je digitalni ulaz
  pinMode(FIRE_PIN, INPUT);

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

  client.loop();

  // Flame senzor se cita stalno, bez cekanja 5 sekundi
  int fireRaw = digitalRead(FIRE_PIN);

  // Flame senzor je active LOW:
  // LOW = detektovano
  // HIGH = nije detektovano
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

    String jsonMessage;
    serializeJson(doc, jsonMessage);

    Serial.print("Temperatura: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Vlaznost: ");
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

    Serial.print("Saljem MQTT poruku: ");
    Serial.println(jsonMessage);

    bool success = client.publish(mqtt_topic, jsonMessage.c_str());

    if (success) {
      Serial.println("MQTT poruka uspesno poslata.");
    } else {
      Serial.println("Greska pri slanju MQTT poruke.");
    }

    Serial.println("----------------------");
  }
}