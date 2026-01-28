/* STEP 2: ESP-NOW Test on Channel 1
 * Tests if sensors are sending on Channel 1
 * No WiFi yet - just ESP-NOW
 */

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

typedef struct __attribute__((packed)) struct_message {
  int id;           
  float temp; float hum; int gasVal;
  int soilPercent; bool isDry; bool isWet;
  bool motionDetected; bool doorOpen;       
} struct_message;

struct_message incomingData;
int packetCount = 0;

void OnDataRecv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
  packetCount++;
  
  if (len == sizeof(incomingData)) {
    memcpy(&incomingData, data, sizeof(incomingData));
    
    Serial.print("📦 #");
    Serial.print(packetCount);
    Serial.print(" | ID:");
    Serial.print(incomingData.id);
    Serial.print(" | ");
    
    if(incomingData.id == 1) {
      Serial.print("AIR: ");
      Serial.print(incomingData.temp);
      Serial.print("°C, ");
      Serial.print(incomingData.hum);
      Serial.print("%");
    }
    else if(incomingData.id == 2) {
      Serial.print("SOIL: ");
      Serial.print(incomingData.soilPercent);
      Serial.print("%");
    }
    else if(incomingData.id == 3) {
      Serial.print("MOTION: ");
      Serial.print(incomingData.motionDetected ? "DETECTED" : "Clear");
    }
    else if(incomingData.id == 4) {
      Serial.print("DOOR: ");
      Serial.print(incomingData.doorOpen ? "OPEN" : "Closed");
    }
    
    Serial.println();
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n================================");
  Serial.println("ESP-NOW TEST - Channel 1");
  Serial.println("================================\n");
  
  WiFi.mode(WIFI_STA);
  
  // Set to Channel 1
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  
  Serial.println("✓ Set to Channel 1");
  
  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW Init Failed!");
    while(1);
  }
  
  esp_now_register_recv_cb(OnDataRecv);
  
  Serial.print("✓ ESP-NOW ready\n");
  Serial.print("Master MAC: ");
  Serial.println(WiFi.macAddress());
  
  Serial.println("\n================================");
  Serial.println("Waiting for packets...");
  Serial.println("================================\n");
}

void loop() {
  static unsigned long lastStatus = 0;
  
  if(millis() - lastStatus > 10000) {
    lastStatus = millis();
    Serial.print("[");
    Serial.print(millis()/1000);
    Serial.print("s] Total packets: ");
    Serial.println(packetCount);
  }
  
  delay(100);
}