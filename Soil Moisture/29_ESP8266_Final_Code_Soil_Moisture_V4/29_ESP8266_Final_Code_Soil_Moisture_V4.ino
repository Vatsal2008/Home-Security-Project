/* SOIL MOISTURE SENSOR - Channel 1
 * ESP8266 NodeMCU
 * Capacitive Soil Sensor on A0
 */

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
unsigned long packetCount = 0;

// CALIBRATION (Update these if your sensor readings differ)
const int AirValue = 625;    
const int WaterValue = 280;  

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  if(sendStatus == 0) {
    packetCount++;
    Serial.print("✓ Sent #");
    Serial.print(packetCount);
    Serial.print(" | Moisture: ");
    Serial.print(myData.soilPercent);
    Serial.print("% ");
    if(myData.isDry) Serial.print("[DRY] ");
    if(myData.isWet) Serial.print("[WET] ");
    Serial.println();
  } else {
    Serial.println("❌ Send failed!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=========================");
  Serial.println("🌱 SOIL SENSOR (Slave 2)");
  Serial.println("=========================");
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
  // ESP8266 channel setting (MUST be after WiFi.mode)
  wifi_set_channel(1);
  
  Serial.print("📍 MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.println("📡 Channel: 1");
  Serial.print("📤 Master: ");
  for(int i=0; i<6; i++) {
    Serial.printf("%02X", broadcastAddress[i]);
    if(i<5) Serial.print(":");
  }
  Serial.println("\n");
  
  if (esp_now_init() != 0) {
    Serial.println("❌ ESP-NOW Init Failed");
    return;
  }
  
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
  esp_now_register_send_cb(OnDataSent);
  
  Serial.println("✅ Ready - Sending every 2 seconds\n");
}

void loop() {
  if (millis() - lastTime > 2000) { 
    int val = analogRead(A0);
    int pct = map(val, AirValue, WaterValue, 0, 100);
    if(pct > 100) pct = 100; 
    if(pct < 0) pct = 0;

    myData.id = 2;
    myData.soilPercent = pct;
    myData.isDry = (pct < 30);
    myData.isWet = (pct > 70);
    
    // Fill unused fields
    myData.temp = 0; 
    myData.hum = 0; 
    myData.gasVal = 0;
    myData.motionDetected = false; 
    myData.doorOpen = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
  
  delay(100); // CRITICAL: Prevent overheating!
}