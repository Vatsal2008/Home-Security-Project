/* DOOR SENSOR - Channel 1
 * ESP8266 NodeMCU
 * Reed Switch on D2 (GPIO4)
 */

#include <ESP8266WiFi.h>
#include <espnow.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 
#define DOOR_PIN 4 // D2 on NodeMCU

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
bool lastDoorState = false;

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  if(sendStatus == 0) {
    packetCount++;
    Serial.print("✓ Sent #");
    Serial.print(packetCount);
    Serial.print(" | Door: ");
    Serial.println(myData.doorOpen ? "OPEN 🚪" : "Closed");
  } else {
    Serial.println("❌ Send failed!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=========================");
  Serial.println("🚪 DOOR SENSOR (Slave 4)");
  Serial.println("=========================");
  
  // INPUT_PULLUP is critical for 2-wire reed switches
  // When magnet touches: LOW (Closed)
  // When magnet leaves: HIGH (Open)
  pinMode(DOOR_PIN, INPUT_PULLUP); 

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
  
  // Print initial state
  bool initialState = (digitalRead(DOOR_PIN) == HIGH);
  Serial.print("Initial state: ");
  Serial.println(initialState ? "OPEN" : "Closed");
}

void loop() {
  // Read Switch: HIGH = Open (Magnet gone), LOW = Closed (Magnet here)
  bool isOpen = (digitalRead(DOOR_PIN) == HIGH);

  // Only print state changes to reduce spam
  if(isOpen != lastDoorState) {
    Serial.println(isOpen ? "\n🚨 DOOR OPENED!" : "✓ Door closed");
    lastDoorState = isOpen;
  }

  myData.id = 4;
  myData.doorOpen = isOpen;
  
  // Fill unused fields
  myData.temp = 0; 
  myData.hum = 0; 
  myData.gasVal = 0;
  myData.soilPercent = 0; 
  myData.isDry = false; 
  myData.isWet = false;
  myData.motionDetected = false;

  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  delay(200); // Fast refresh for security
}