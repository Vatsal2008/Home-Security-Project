#include <ESP8266WiFi.h>
#include <espnow.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 
#define PIR_PIN 5 // D1

typedef struct __attribute__((packed)) struct_message {
  int id;           
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
  bool motionDetected; // Only this matters here
} struct_message;

struct_message myData;

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  wifi_set_channel(1); 
  WiFi.disconnect();

  if (esp_now_init() != 0) return;
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  // 1. Read Sensor
  bool currentMotion = digitalRead(PIR_PIN);

  // 2. Prepare Data
  myData.id = 3;
  myData.motionDetected = currentMotion;
  // Fill blanks
  myData.temp = 0; myData.hum = 0; myData.gasVal = 0;
  myData.soilPercent = 0; myData.isDry = false; myData.isWet = false;

  // 3. Send Data repeatedly so ESP32 knows when motion STOPS
  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  delay(200); // Send 5 times per second for fast reaction
}