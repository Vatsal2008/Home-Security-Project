#include <ESP8266WiFi.h>
#include <espnow.h>

// MAC Address of your ESP32 Receiver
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
} struct_message;

struct_message myData;
unsigned long lastTime = 0;

// --- CALIBRATION SETTINGS ---
// Updated based on your Air Test results
const int AirValue = 625;    // Value for 0% (Dry Air)
const int WaterValue = 280;  // Value for 100% (Water)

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
  // Send data every 2 seconds
  if (millis() - lastTime > 2000) { 
    int val = analogRead(A0);
    
    // Map the raw value (625-280) to percentage (0-100)
    int pct = map(val, AirValue, WaterValue, 0, 100);
    
    // Clamp the limits so it doesn't look weird on screen
    if(pct > 100) pct = 100;
    if(pct < 0) pct = 0;

    myData.id = 2;
    myData.soilPercent = pct;
    
    // Logic for Status Text
    myData.isDry = (pct < 30);
    myData.isWet = (pct > 70);
    
    // Fill unused slots
    myData.temp = 0; myData.hum = 0; myData.gasVal = 0;
    myData.motionDetected = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
}