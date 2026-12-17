
#include <WiFi.h>
#include <PubSubClient.h>

// Wi-Fi settings for Wokwi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Public MQTT broker
const char* MQTT_SERVER = "broker.hivemq.com";
const int MQTT_PORT = 1883;

// Change this to a unique topic before testing
const char* MQTT_TOPIC = "upstart/ldrmonitor/your_unique_id/data";

const int LDR_PIN = 34;

// Timing intervals
const unsigned long SENSOR_INTERVAL = 5000;
const unsigned long WIFI_RETRY_INTERVAL = 10000;
const unsigned long MQTT_RETRY_INTERVAL = 5000;
const unsigned long FLUSH_INTERVAL = 500;

// Offline buffer
const int BUFFER_SIZE = 20;

struct Reading {
  int rawValue;
  int lightPercent;
  unsigned long sampleNumber;
};

Reading bufferData[BUFFER_SIZE];
int bufferCount = 0;

unsigned long lastSensorTime = 0;
unsigned long lastWiFiAttempt = 0;
unsigned long lastMQTTAttempt = 0;
unsigned long lastFlushTime = 0;
unsigned long sampleCounter = 0;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// Add a reading to the offline buffer
void saveReading(int raw, int percent, unsigned long number) {
  if (bufferCount >= BUFFER_SIZE) {
    // Remove oldest reading if buffer is full
    for (int i = 1; i < BUFFER_SIZE; i++) {
      bufferData[i - 1] = bufferData[i];
    }
    bufferCount--;
    Serial.println("Buffer full: oldest reading dropped");
  }

  bufferData[bufferCount].rawValue = raw;
  bufferData[bufferCount].lightPercent = percent;
  bufferData[bufferCount].sampleNumber = number;
  bufferCount++;

  Serial.print("Saved offline. Buffer size: ");
  Serial.println(bufferCount);
}

// Publish one reading
bool publishReading(Reading reading) {
  char payload[120];

  snprintf(
    payload,
    sizeof(payload),
    "{\"sample\":%lu,\"raw\":%d,\"light_percent\":%d}",
    reading.sampleNumber,
    reading.rawValue,
    reading.lightPercent
  );

  bool success = mqttClient.publish(MQTT_TOPIC, payload);

  if (success) {
    Serial.print("Published: ");
    Serial.println(payload);
  }

  return success;
}

// Connect to Wi-Fi without waiting in a loop
void manageWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long now = millis();

  if (now - lastWiFiAttempt >= WIFI_RETRY_INTERVAL) {
    lastWiFiAttempt = now;

    Serial.println("Trying Wi-Fi connection...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
  }
}

// Connect to MQTT when Wi-Fi is available
void manageMQTT() {
  if (WiFi.status() != WL_CONNECTED || mqttClient.connected()) {
    return;
  }

  unsigned long now = millis();

  if (now - lastMQTTAttempt >= MQTT_RETRY_INTERVAL) {
    lastMQTTAttempt = now;

    // Use the ESP32 chip ID to make the client ID unique
    String clientID = "ESP32-LDR-";
    clientID += String((uint32_t)ESP.getEfuseMac(), HEX);

    Serial.println("Trying MQTT connection...");

    if (mqttClient.connect(clientID.c_str())) {
      Serial.println("MQTT connected!");
    } else {
      Serial.print("MQTT connection failed. State: ");
      Serial.println(mqttClient.state());
    }
  }
}

// Read the LDR at regular intervals
void readSensor() {
  unsigned long now = millis();

  if (now - lastSensorTime < SENSOR_INTERVAL) {
    return;
  }

  lastSensorTime = now;

  int rawValue = analogRead(LDR_PIN);

  // Relative brightness estimate, not calibrated lux
  int lightPercent = map(rawValue, 0, 4095, 100, 0);
  lightPercent = constrain(lightPercent, 0, 100);

  sampleCounter++;

  Reading currentReading = {
    rawValue,
    lightPercent,
    sampleCounter
  };

  Serial.print("Raw: ");
  Serial.print(rawValue);
  Serial.print(" | Relative light: ");
  Serial.print(lightPercent);
  Serial.println("%");

  // Preserve order: queue new readings behind older offline data
  if (mqttClient.connected() && bufferCount == 0) {
    if (!publishReading(currentReading)) {
      saveReading(rawValue, lightPercent, sampleCounter);
    }
  } else {
    saveReading(rawValue, lightPercent, sampleCounter);
  }
}

// Send buffered readings after reconnection
void flushBuffer() {
  if (!mqttClient.connected() || bufferCount == 0) {
    return;
  }

  unsigned long now = millis();

  if (now - lastFlushTime < FLUSH_INTERVAL) {
    return;
  }

  lastFlushTime = now;

  if (publishReading(bufferData[0])) {
    // Remove the reading only after successful publish
    for (int i = 1; i < bufferCount; i++) {
      bufferData[i - 1] = bufferData[i];
    }

    bufferCount--;

    Serial.print("Remaining buffered readings: ");
    Serial.println(bufferCount);
  }
}

void setup() {
  Serial.begin(115200);

  analogReadResolution(12);
  pinMode(LDR_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setSocketTimeout(2);
  mqttClient.setKeepAlive(30);

  Serial.println("Wi-Fi Light Intensity Monitoring System");
  Serial.println("Starting...");
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);
  lastWiFiAttempt = millis();
}

void loop() {
  manageWiFi();
  manageMQTT();

  if (mqttClient.connected()) {
    mqttClient.loop();
  }

  readSensor();
  flushBuffer();
}
