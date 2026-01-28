#include <ESP8266WiFi.h>
#include <espnow.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 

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

// CALIBRATION (Update these if your sensor readings differ)
const int AirValue = 625;    
const int WaterValue = 280;  

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  wifi_set_channel(1); 
  WiFi.disconnect();
  
  if (esp_now_init() != 0) return;
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  if (millis() - lastTime > 2000) { 
    int val = analogRead(A0);
    int pct = map(val, AirValue, WaterValue, 0, 100);
    if(pct > 100) pct = 100; if(pct < 0) pct = 0;

    myData.id = 2;
    myData.soilPercent = pct;
    myData.isDry = (pct < 30);
    myData.isWet = (pct > 70);
    
    // Fill unused
    myData.temp = 0; myData.hum = 0; myData.gasVal = 0;
    myData.motionDetected = false; myData.doorOpen = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
}