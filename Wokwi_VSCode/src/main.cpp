#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// cau hinh chan cho esp

#define DHTPIN 15
#define DHTTYPE DHT22
#define AIR_PIN 34
#define LED_PIN 2
#define BUZZER_PIN 4

// cau hinh man hinh o

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// cau hinh ket noi WiFi va MQTT
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

// cau hinh topic MQTT
const char* TOPIC_DATA = "epu/air/sv01/data";
const char* TOPIC_CONFIG = "epu/air/sv01/config";

WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

// thiet lap bo nho dem trung binh cho gia tri khong khi
const int FILTER_SIZE = 5;
int airBuffer[FILTER_SIZE] = {0};
int bufferIndex = 0;
bool bufferFilled = false;

// dat nguong canh cho nhiet do va chat luong khong khi
float tempThreshold = 35.0;
int airThreshold = 2000;
bool muteBuzzer = false;

unsigned long lastMsgTime = 0;
const long interval = 3000;

int getFilteredAir() {
  int rawVal = analogRead(AIR_PIN);
  airBuffer[bufferIndex] = rawVal;
  bufferIndex = (bufferIndex + 1) % FILTER_SIZE;
  if (bufferIndex == 0) bufferFilled = true;

  long sum = 0;
  int count = bufferFilled ? FILTER_SIZE : bufferIndex;
  for (int i = 0; i < count; i++) {
    sum += airBuffer[i];
  }
  return (count > 0) ? (sum / count) : rawVal;
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.print("Nhan lenh tu [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, message);
  if (!error) {
    if (doc.containsKey("temp_max")) tempThreshold = doc["temp_max"];
    if (doc.containsKey("air_max")) airThreshold = doc["air_max"];
    if (doc.containsKey("mute")) muteBuzzer = doc["mute"];
    Serial.println("-> Da cap nhat cau hinh moi!");
  }
}

void setupWiFi() {
  Serial.print("Dang ket noi WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nDa ket noi WiFi!");
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT...");
    String clientId = "ESP32_Air_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("Thanh cong!");
      client.subscribe(TOPIC_CONFIG);
    } else {
      Serial.print("Loi rc=");
      Serial.print(client.state());
      Serial.println(" thu lai sau 3s");
      delay(3000);
    }
  }
}

void updateOLED(float t, float h, int air, String status) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  display.setCursor(0, 0);
  display.println("GIAM SAT KHONG KHI");
  display.drawLine(0, 10, 128, 10, WHITE);

  display.setCursor(0, 16);
  display.printf("Nhiet do: %.1f C", t);

  display.setCursor(0, 28);
  display.printf("Do am   : %.1f %%", h);

  display.setCursor(0, 40);
  display.printf("Khi(ADC): %d", air);

  display.setCursor(0, 52);
  display.print("Trang thai: ");
  display.println(status);

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Khong tim thay OLED!");
    for (;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(10, 25);
  display.println("Khoi dong he thong...");
  display.display();

  setupWiFi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);
}

void loop() {
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastMsgTime >= interval) {
    lastMsgTime = now;

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    int airFiltered = getFilteredAir();

    if (isnan(temp) || isnan(hum)) {
      Serial.println("Loi doc DHT22!");
      return;
    }

    String status = "GOOD";
    bool isAlert = false;

    if (temp > tempThreshold || airFiltered > airThreshold) {
      status = "POOR";
      isAlert = true;
    } else if (airFiltered > (airThreshold * 0.7)) {
      status = "MODERATE";
    }

    digitalWrite(LED_PIN, isAlert ? HIGH : LOW);
    if (isAlert && !muteBuzzer) {
      tone(BUZZER_PIN, 1000, 500);
    } else {
      noTone(BUZZER_PIN);
    }

    updateOLED(temp, hum, airFiltered, status);

    StaticJsonDocument<256> doc;
    doc["temp"] = round(temp * 10) / 10.0;
    doc["hum"] = round(hum * 10) / 10.0;
    doc["air_index"] = airFiltered;
    doc["status"] = status;
    doc["alert"] = isAlert;

    char jsonBuffer[256];
    serializeJson(doc, jsonBuffer);

    client.publish(TOPIC_DATA, jsonBuffer);
    Serial.print("Da gui MQTT: ");
    Serial.println(jsonBuffer);
  }
}
