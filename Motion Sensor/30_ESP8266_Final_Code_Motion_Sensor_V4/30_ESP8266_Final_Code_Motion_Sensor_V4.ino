/* MOTION SENSOR - Channel 1
 * ESP8266 NodeMCU
 * PIR Sensor on D1 (GPIO5)
 */

#include <ESP8266WiFi.h>
#include <espnow.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 
#define PIR_PIN 5 // D1 on NodeMCU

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
unsigned long packetCount = 0;
bool lastMotionState = false;

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  if(sendStatus == 0) {
    packetCount++;
    Serial.print("✓ Sent #");
    Serial.print(packetCount);
    Serial.print(" | Motion: ");
    Serial.println(myData.motionDetected ? "DETECTED 🚶" : "Clear");
  } else {
    Serial.println("❌ Send failed!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=========================");
  Serial.println("🚶 MOTION SENSOR (Slave 3)");
  Serial.println("=========================");
  
  pinMode(PIR_PIN, INPUT);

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
  
  Serial.println("✅ Ready - Fast refresh (200ms)\n");
  Serial.println("Waiting for motion...");
}

void loop() {
  bool currentMotion = digitalRead(PIR_PIN);

  // Only print state changes to reduce spam
  if(currentMotion != lastMotionState) {
    Serial.println(currentMotion ? "\n🚨 MOTION DETECTED!" : "✓ Motion cleared");
    lastMotionState = currentMotion;
  }

  myData.id = 3;
  myData.motionDetected = currentMotion;
  
  // Fill unused fields
  myData.temp = 0; 
  myData.hum = 0; 
  myData.gasVal = 0;
  myData.soilPercent = 0; 
  myData.isDry = false; 
  myData.isWet = false;
  myData.doorOpen = false;

  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  delay(200); // Fast refresh for security
}