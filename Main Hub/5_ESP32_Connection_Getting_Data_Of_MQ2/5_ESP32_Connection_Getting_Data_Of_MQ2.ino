// ESP32 - ESP-NOW Receiver + SH1106 OLED Display
#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SDA_PIN 19  // Changed to D19
#define SCL_PIN 18  // Changed to D18
#define OLED_ADDRESS 0x3C

Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// REPLACE WITH ESP8266 MAC ADDRESS
// Get this by running the MAC getter code on ESP8266 first
uint8_t esp8266Address[] = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

// Data structure (must match ESP8266)
typedef struct __attribute__((packed)) struct_message {
  float lpg;
  float co;
  float smoke;
  int analogValue;
  bool gasDetected;
  unsigned long timestamp;
} struct_message;

struct_message receivedData;
bool dataReceived = false;
unsigned long lastReceiveTime = 0;

// Callback when data is received (ESP32 v3.x format)
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingData, int len) {
  memcpy(&receivedData, incomingData, sizeof(receivedData));
  dataReceived = true;
  lastReceiveTime = millis();
  
  // Print to Serial
  Serial.println("================================");
  Serial.print("Data received from: ");
  for (int i = 0; i < 6; i++) {
    Serial.printf("%02X", recv_info->src_addr[i]);
    if (i < 5) Serial.print(":");
  }
  Serial.println();
  Serial.print("LPG: ");
  Serial.print(receivedData.lpg, 1);
  Serial.println(" ppm");
  Serial.print("CO: ");
  Serial.print(receivedData.co, 1);
  Serial.println(" ppm");
  Serial.print("Smoke: ");
  Serial.print(receivedData.smoke, 1);
  Serial.println(" ppm");
  Serial.print("Gas Detected: ");
  Serial.println(receivedData.gasDetected ? "YES" : "NO");
  Serial.println("================================");
  
  updateDisplay();
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n================================");
  Serial.println("ESP32 ESP-NOW Receiver + OLED");
  Serial.println("================================");
  
  // Initialize I2C with custom pins
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Initialize OLED
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("ESP32 ESP-NOW");
  display.println("Initializing...");
  display.display();
  
  // Set WiFi mode to Station
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  Serial.print("ESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW init failed");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("ESP-NOW FAILED!");
    display.display();
    return;
  }
  
  Serial.println("ESP-NOW initialized");
  
  // Register peer (ESP8266)
  esp_now_peer_info_t peerInfo;
  
  // 1. CLEAR MEMORY (Important!)
  memset(&peerInfo, 0, sizeof(peerInfo)); 
  
  // 2. SET ADDRESS
  memcpy(peerInfo.peer_addr, esp8266Address, 6);
  
  // 3. SET CHANNEL & ENCRYPTION
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  // 4. FIX THE "INTERFACE INVALID" ERROR
  // You must tell ESP32 to use the Station interface because you set WiFi.mode(WIFI_STA)
  peerInfo.ifidx = WIFI_IF_STA; 
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("Peer add failed!");
    display.display();
    return;
  }
  
  Serial.println("Peer registered");
  
  // Register receive callback
  esp_now_register_recv_cb(OnDataRecv);
  
  Serial.println("Ready to receive data!");
  Serial.println("================================\n");
  
  // Show ready on OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("MQ2 Gas Monitor");
  display.println("----------------");
  display.println("Waiting for");
  display.println("ESP8266 data...");
  display.display();
}

void loop() {
  // Check if connection lost (no data for 10 seconds)
  if (dataReceived && (millis() - lastReceiveTime > 10000)) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setCursor(0, 20);
    display.println("NO SIGNAL");
    display.setTextSize(1);
    display.setCursor(0, 50);
    display.print("Last: ");
    display.print((millis() - lastReceiveTime) / 1000);
    display.println("s ago");
    display.display();
  }
  
  delay(100);
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  
  // Title
  display.setCursor(0, 0);
  display.println("MQ2 Gas Monitor");
  display.drawLine(0, 10, 128, 10, SH110X_WHITE);
  
  // Gas values
  display.setCursor(0, 15);
  display.print("LPG: ");
  display.print(receivedData.lpg, 0);
  display.println(" ppm");
  
  display.setCursor(0, 27);
  display.print("CO:  ");
  display.print(receivedData.co, 0);
  display.println(" ppm");
  
  display.setCursor(0, 39);
  display.print("Smoke: ");
  display.print(receivedData.smoke, 0);
  display.println(" ppm");
  
  // Status
  display.drawLine(0, 51, 128, 51, SH110X_WHITE);
  display.setCursor(0, 55);
  if (receivedData.gasDetected) {
    display.setTextSize(1);
    display.print(">>> GAS ALERT! <<<");
  } else {
    display.print("Status: NORMAL");
  }
  
  display.display();
}