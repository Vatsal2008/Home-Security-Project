#include <ESP8266WiFi.h>
#include <espnow.h>

// ==========================================
// TARGET: ESP32 RECEIVER MAC ADDRESS
// ==========================================
uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 
// ==========================================

// --- UNIVERSAL DATA STRUCTURE ---
typedef struct __attribute__((packed)) struct_message {
  int id;           // 2 = Soil
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
} struct_message;

struct_message myData;
unsigned long lastTime = 0;

// --- CALIBRATION ---
// Adjust these values based on your specific sensor testing!
const int AirValue = 750;   // Value when holding sensor in air
const int WaterValue = 350; // Value when dipped in water

void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  // Optional debug
}

void setup() {
  Serial.begin(115200);
  
  // --- FORCE CHANNEL 1 ---
  WiFi.mode(WIFI_STA);
  wifi_set_channel(1);
  WiFi.disconnect();

  if (esp_now_init() != 0) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(OnDataSent);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  if (millis() - lastTime > 2000) { // Send every 2 seconds
    
    // 1. Read Sensor
    int val = analogRead(A0);
    
    // 2. Convert to Percent
    int pct = map(val, AirValue, WaterValue, 0, 100);
    if(pct > 100) pct = 100;
    if(pct < 0) pct = 0;

    // 3. Prepare Data Packet
    myData.id = 2;        // ID 2 tells ESP32 this is the Soil Board
    myData.soilPercent = pct;
    myData.isDry = (pct < 30);
    myData.isWet = (pct > 70);
    
    // Fill unused fields with 0
    myData.temp = 0; 
    myData.hum = 0; 
    myData.gasVal = 0;

    // 4. Send
    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    
    lastTime = millis();
  }
}