#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <esp_wifi.h>

// --- OLED SETTINGS ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 19
#define SCL_PIN 18
#define OLED_ADDRESS 0x3C
Adafruit_SH1106G display = Adafruit_SH1106G(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ==========================================
//  YOUR SPECIFIC MAC ADDRESSES (VERIFIED)
// ==========================================
// Sender 1: MQ2 + DHT Board
uint8_t mac_AirBoard[]  = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

// Sender 2: Soil Moisture Board
uint8_t mac_SoilBoard[] = {0xC8, 0x2B, 0x96, 0x1F, 0x82, 0x40};
// ==========================================

// --- DATA STRUCTURE ---
typedef struct __attribute__((packed)) struct_message {
  int id;          
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
} struct_message;

struct_message incomingData;

// --- VARIABLES ---
float t = 0; float h = 0; int gas = 0;
int soilP = 0; bool soilDry = false; bool soilWet = false;

// Connection Timers
unsigned long lastTimeAir = 0;
unsigned long lastTimeSoil = 0;
const long timeout = 8000; 

bool airConnected = false;
bool soilConnected = false;

// Display Timer
unsigned long prevDisplayMillis = 0;
int displayState = 0; 

// --- HELPER: Compare MAC Addresses ---
bool isSameMac(const uint8_t *mac1, const uint8_t *mac2) {
  return memcmp(mac1, mac2, 6) == 0;
}

// --- CALLBACK FUNCTION ---
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingDataPtr, int len) {
  const uint8_t *senderMac = recv_info->src_addr;
  
  // 1. DEBUG: Print Sender MAC
  Serial.print("Packet from: ");
  for(int i=0; i<6; i++){
    Serial.printf("%02X", senderMac[i]);
    if(i<5) Serial.print(":");
  }
  
  // 2. Size Check
  if (len != sizeof(incomingData)) {
    Serial.println(" -> Error: Wrong size");
    return; 
  }

  // 3. Copy Data
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));

  // 4. VERIFY MAC & UPDATE DATA
  if (isSameMac(senderMac, mac_AirBoard)) {
    Serial.println(" -> Valid AIR/GAS Data");
    t = incomingData.temp;
    h = incomingData.hum;
    gas = incomingData.gasVal;
    lastTimeAir = millis();
  } 
  else if (isSameMac(senderMac, mac_SoilBoard)) {
    Serial.println(" -> Valid SOIL Data");
    soilP = incomingData.soilPercent;
    soilDry = incomingData.isDry;
    soilWet = incomingData.isWet;
    lastTimeSoil = millis();
  }
  else {
    Serial.println(" -> UNKNOWN SENDER (Ignored)");
  }
}

// --- FORWARD DECLARATIONS ---
void showAirScreen();
void showSoilScreen();
void showStatusScreen();

void setup() {
  Serial.begin(115200);
  
  // Init OLED
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0,20);
  display.println("Initializing...");
  display.display();

  // Init WiFi & Force Channel 1
  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  WiFi.disconnect(); 

  Serial.print("MY MAC: ");
  Serial.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Check Connectivity
  airConnected = (currentMillis - lastTimeAir < timeout);
  soilConnected = (currentMillis - lastTimeSoil < timeout);

  // 2. Rotate Screens
  if (currentMillis - prevDisplayMillis >= 3000) {
    prevDisplayMillis = currentMillis;
    displayState++;
    if (displayState > 1) displayState = 0; 
  }

  display.clearDisplay();

  // 3. Display Logic
  if (airConnected && soilConnected) {
    if (displayState == 0) showAirScreen();
    else showSoilScreen();
  } 
  else {
    // If ANYONE is missing
    if (displayState == 0) {
       // Show the working one if possible
      if (airConnected) showAirScreen();
      else if (soilConnected) showSoilScreen();
      else showStatusScreen(); 
    } else {
      showStatusScreen(); // Show Error Report
    }
  }

  display.display();
  delay(100);
}

// --- SCREEN HELPERS ---
void showAirScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("- AIR QUALITY -");
  display.setTextSize(2);
  display.setCursor(0, 16); 
  display.print("T:"); display.print((int)t); display.print("C");
  display.setCursor(64, 16); 
  display.print("H:"); display.print((int)h); display.println("%");
  display.setTextSize(1);
  display.setCursor(0, 45); 
  display.print("Gas Level: "); display.println(gas);
}

void showSoilScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("- SOIL MOISTURE -");
  display.setTextSize(2);
  display.setCursor(0, 25);
  display.print(soilP); display.println(" %");
  display.setTextSize(1);
  display.setCursor(0, 50);
  if(soilDry) display.println("Status: DRY");
  else if(soilWet) display.println("Status: WET");
  else display.println("Status: OPTIMAL");
}

void showStatusScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("!! SYSTEM STATUS !!");
  
  display.setCursor(0, 20);
  display.print("Air Board:  ");
  if(airConnected) display.println("OK"); else display.println("LOST!");

  display.setCursor(0, 40);
  display.print("Soil Board: ");
  if(soilConnected) display.println("OK"); else display.println("LOST!");
}