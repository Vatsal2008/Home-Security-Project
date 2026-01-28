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

void setup() {
  Serial.begin(115200);
  
  // INPUT_PULLUP is critical for 2-wire reed switches
  // When magnet touches: LOW (Closed)
  // When magnet leaves: HIGH (Open)
  pinMode(DOOR_PIN, INPUT_PULLUP); 

  WiFi.mode(WIFI_STA);
  wifi_set_channel(1); 
  WiFi.disconnect();

  if (esp_now_init() != 0) return;
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  // Read Switch: HIGH = Open (Magnet gone), LOW = Closed (Magnet here)
  bool isOpen = (digitalRead(DOOR_PIN) == HIGH);

  myData.id = 4;
  myData.doorOpen = isOpen;
  
  // Fill unused
  myData.temp = 0; myData.hum = 0; myData.gasVal = 0;
  myData.soilPercent = 0; myData.isDry = false; myData.isWet = false;
  myData.motionDetected = false;

  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  delay(200); // Fast refresh for security
}