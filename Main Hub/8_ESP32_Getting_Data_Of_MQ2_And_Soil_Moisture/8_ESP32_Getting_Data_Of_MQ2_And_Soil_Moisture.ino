// ESP32 RECEIVER - FINAL FIXED VERSION
#include <esp_wifi.h> // Fixed: Included at top
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SDA_PIN 19
#define SCL_PIN 18
#define OLED_ADDRESS 0x3C

Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ==========================================
// MAC ADDRESS CONFIGURATION
// ==========================================
// 1. Soil Sensor MAC (You provided this: 48:3F:DA:64:40:42)
// soil moisture esp mac {0x48, 0x3F, 0xDA, 0x64, 0x40, 0x42};
uint8_t soilAddress[] = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

// 2. MQ2 Sensor MAC 
// WARNING: You previously set this to the ESP32's own MAC. 
// You must change this to the ACTUAL MQ2 Sender's MAC address later.
uint8_t mq2Address[] = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

// Data Structures
typedef struct __attribute__((packed)) struct_mq2 {
  float lpg;
  float co;
  float smoke;
  int analogValue;
  bool gasDetected;
  unsigned long timestamp;
} struct_mq2;

typedef struct __attribute__((packed)) struct_soil {
  int moistureValue;
  int moisturePercent;
  bool isDry;
  bool isWet;
  unsigned long timestamp;
  char sensorType[10];
} struct_soil;

struct_mq2 mq2Data;
struct_soil soilData;

bool mq2Received = false;
bool soilReceived = false;
unsigned long lastMQ2Time = 0;
unsigned long lastSoilTime = 0;
int currentScreen = 1; // Start on Soil screen for testing

// Helper to compare MAC addresses
bool isSameMac(const uint8_t *mac1, const uint8_t *mac2) {
  for(int i=0; i<6; i++) {
    if(mac1[i] != mac2[i]) return false;
  }
  return true;
}

// Callback when data is received
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len) {
  const uint8_t *senderMac = recv_info->src_addr;

  // >>> DEBUG SPY: Print EVERY packet received <<<
  Serial.print("RAW PACKET FROM: ");
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", senderMac[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.print(" | Len: ");
  Serial.println(len);

  // CHECK: Is it the Soil Sensor?
  if (isSameMac(senderMac, soilAddress)) {
    if (len == sizeof(struct_soil)) {
      memcpy(&soilData, incomingData, sizeof(soilData));
      soilReceived = true;
      lastSoilTime = millis();
      Serial.println(">>> SOIL DATA ACCEPTED! <<<");
      Serial.print("Moisture: "); Serial.println(soilData.moisturePercent);
    } else {
      Serial.println("ERROR: Soil MAC matched, but data size wrong!");
    }
  }
  // CHECK: Is it the MQ2 Sensor?
  else if (isSameMac(senderMac, mq2Address)) {
    if (len == sizeof(struct_mq2)) {
      memcpy(&mq2Data, incomingData, sizeof(mq2Data));
      mq2Received = true;
      lastMQ2Time = millis();
      Serial.println(">>> MQ2 DATA ACCEPTED! <<<");
    }
  }
  else {
    Serial.println("WARNING: Unknown Sender MAC");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("ESP32 Receiver Starting...");

  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  
  WiFi.mode(WIFI_STA);

  // >>> FORCE CHANNEL 1 <<<
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  WiFi.disconnect();

  Serial.print("MY RECEIVER MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Register Receive Callback
  esp_now_register_recv_cb(OnDataRecv);
  
  Serial.println("Waiting for data...");
}

void loop() {
  // Screen Update Logic
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);

  // Simple Display Logic for debugging
  if (soilReceived) {
    display.println("SOIL SENSOR:");
    display.setTextSize(2);
    display.print(soilData.moisturePercent); display.println("%");
    display.setTextSize(1);
    display.print(soilData.isDry ? "DRY" : (soilData.isWet ? "WET" : "OK"));
  } else {
    display.println("WAITING FOR");
    display.println("SOIL DATA...");
    display.println("");
    display.print("Target MAC:");
    display.printf("%02X:%02X...", soilAddress[0], soilAddress[1]);
  }
  
  display.display();
  delay(200);
}