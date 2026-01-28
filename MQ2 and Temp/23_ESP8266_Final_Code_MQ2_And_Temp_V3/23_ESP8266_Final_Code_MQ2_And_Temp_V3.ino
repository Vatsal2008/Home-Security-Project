#include <ESP8266WiFi.h>
#include <espnow.h>
#include <DHT.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 

#define DHTPIN 2       // D4 on NodeMCU
#define DHTTYPE DHT11
#define MQ2PIN A0

DHT dht(DHTPIN, DHTTYPE);

typedef struct __attribute__((packed)) struct_message {
  int id;           
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
  bool motionDetected;
  bool doorOpen;
} struct_message;

struct_message myData;
unsigned long lastTime = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.mode(WIFI_STA);
  wifi_set_channel(1); 
  WiFi.disconnect();
  if (esp_now_init() != 0) return;
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  if (millis() - lastTime > 2000) { 
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) { h = 0; t = 0; }
    int gas = analogRead(MQ2PIN);

    myData.id = 1;
    myData.temp = t;
    myData.hum = h;
    myData.gasVal = gas;
    // Fill unused
    myData.soilPercent = 0; myData.isDry = false; myData.isWet = false;
    myData.motionDetected = false; myData.doorOpen = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
}