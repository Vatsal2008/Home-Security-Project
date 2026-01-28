#include <ESP8266WiFi.h>
#include <espnow.h>

// ESP32 RECEIVER MAC
uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 

// PIN
#define PIR_PIN 5 // D1 on NodeMCU

typedef struct __attribute__((packed)) struct_message {
  int id;           // 3 = Motion
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
  bool motionDetected; // NEW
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
  // Read PIR Sensor
  bool motion = digitalRead(PIR_PIN);

  // We only send data if motion is DETECTED (High)
  // or sending a heartbeat every 2 seconds is safer to keep connection alive.
  
  static unsigned long lastTime = 0;
  
  // Send instantly if Motion detected, otherwise wait 2 seconds
  if (motion || (millis() - lastTime > 2000)) {
    myData.id = 3; 
    myData.motionDetected = motion;
    
    // Fill empties
    myData.temp = 0; myData.hum = 0; myData.gasVal = 0;
    myData.soilPercent = 0; myData.isDry = false; myData.isWet = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
    delay(200); // Small debounce
  }
}