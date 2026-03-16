#include "secrets.h"
#include <WiFiClientSecure.h>
#include <MQTTClient.h>
#include <ArduinoJson.h>
#include "WiFi.h"

// --- Hardware Pin Definitions ---
const int gasSensorPin = 0;   // MQ-2 Signal
const int relayPin     = 1;   // Fan Relay
const int ledPin       = 11;  // Status LED

// --- MQTT Topics ---
#define AWS_IOT_PUBLISH_TOPIC "esp32/gas-monitor"
#define AWS_IOT_SUBSCRIBE_TOPIC "esp32/aws-to-esp32"

// --- Settings ---
#define PUBLISH_INTERVAL 4000  // Publish to AWS every 4 seconds
int threshold = 2000;          // Gas detection threshold
int sensorValue = 0;
unsigned long lastPublishTime = 0;

WiFiClientSecure net = WiFiClientSecure();
MQTTClient client = MQTTClient(256);

void setup() {
  Serial.begin(115200); // Updated to match your hardware test speed
  
  // Initialize Hardware
  pinMode(relayPin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  analogSetAttenuation(ADC_11db); // Range up to ~3.3V

  // Startup Hardware Test
  Serial.println("--- System Initializing ---");
  digitalWrite(relayPin, HIGH); 
  digitalWrite(ledPin, HIGH);
  delay(1000);
  digitalWrite(relayPin, LOW);
  digitalWrite(ledPin, LOW);

  // Initialize Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.println("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Connected!");

  connectToAWS();
}

void loop() {
  client.loop();
  delay(10); // Maintain stability

  // 1. Local Logic (Instant Response)
  sensorValue = analogRead(gasSensorPin);
  
  if (sensorValue > threshold) {
    digitalWrite(relayPin, HIGH); // Turn on Fan
    digitalWrite(ledPin, HIGH);   // Turn on LED
  } else {
    digitalWrite(relayPin, LOW);  // Turn off Fan
    digitalWrite(ledPin, LOW);   // Turn off LED
  }

  // 2. Cloud Logic (Interval Reporting)
  if (millis() - lastPublishTime > PUBLISH_INTERVAL) {
    sendToAWS();
    lastPublishTime = millis();
  }
}

void connectToAWS() {
  net.setCACert(AWS_CERT_CA);
  net.setCertificate(AWS_CERT_CRT);
  net.setPrivateKey(AWS_CERT_PRIVATE);

  client.begin(AWS_IOT_ENDPOINT, 8883, net);
  client.onMessage(messageHandler);

  Serial.print("Connecting to AWS IoT");
  while (!client.connect(THINGNAME)) {
    Serial.print(".");
    delay(500);
  }

  if (!client.connected()) {
    Serial.println("\nAWS IoT Timeout!");
    return;
  }

  client.subscribe(AWS_IOT_SUBSCRIBE_TOPIC);
  Serial.println("\nAWS IoT Connected!");
}

void sendToAWS() {
  StaticJsonDocument<200> doc;
  doc["gas_level"] = sensorValue;
  doc["threshold"] = threshold;
  doc["fan_status"] = (sensorValue > threshold) ? "ON" : "OFF";
  doc["uptime_ms"] = millis();

  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);

  client.publish(AWS_IOT_PUBLISH_TOPIC, jsonBuffer);
  
  Serial.print("Cloud Update Sent: ");
  Serial.println(jsonBuffer);
}

void messageHandler(String &topic, String &payload) {
  Serial.println("Incoming from AWS: [" + topic + "] " + payload);

  // Optional: Update threshold from AWS
  StaticJsonDocument<200> doc;
  DeserializationError error = deserializeJson(doc, payload);
  if (!error && doc.containsKey("set_threshold")) {
    threshold = doc["set_threshold"];
    Serial.print("Threshold updated to: ");
    Serial.println(threshold);
  }
}