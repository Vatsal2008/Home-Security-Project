#include <ESP8266WiFi.h>
#include <espnow.h>
#include <DHT.h>

// ==========================================
// TARGET: ESP32 RECEIVER MAC ADDRESS
// ==========================================
uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 
// ==========================================

// --- PINS ---
#define DHTPIN 2       // D4 on NodeMCU is GPIO 2
#define DHTTYPE DHT11  // Change to DHT22 if needed
#define MQ2PIN A0

DHT dht(DHTPIN, DHTTYPE);

// --- UNIVERSAL DATA STRUCTURE ---
typedef struct __attribute__((packed)) struct_message {
  int id;           // 1 = MQ2+DHT
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
} struct_message;

struct_message myData;
unsigned long lastTime = 0;

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  // Optional debug:
  // Serial.print("Last Packet Send Status: ");
  // Serial.println(sendStatus == 0 ? "Delivery Success" : "Delivery Fail");
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  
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
    
    // 1. Read Sensors
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    // Check if any reads failed and exit early (to try again)
    if (isnan(h) || isnan(t)) {
      h = 0; t = 0;
    }
    
    int gas = analogRead(MQ2PIN);

    // 2. Prepare Data Packet
    myData.id = 1;        // ID 1 tells ESP32 this is the Air Board
    myData.temp = t;
    myData.hum = h;
    myData.gasVal = gas;
    
    // Fill unused fields with 0
    myData.soilPercent = 0; 
    myData.isDry = false; 
    myData.isWet = false;

    // 3. Send
    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    
    lastTime = millis();
  }
}