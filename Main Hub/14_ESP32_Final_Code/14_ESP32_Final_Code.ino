#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <esp_wifi.h>

// --- OLED SETTINGS ---
#define SDA_PIN 19
#define SCL_PIN 18
#define OLED_ADDRESS 0x3C
Adafruit_SH1106G display = Adafruit_SH1106G(128, 64, &Wire, -1);

// --- MAC ADDRESSES ---
uint8_t mac_AirBoard[]    = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};
uint8_t mac_SoilBoard[]   = {0xC8, 0x2B, 0x96, 0x1F, 0x82, 0x40};
uint8_t mac_MotionBoard[] = {0x48, 0x3F, 0xDA, 0x64, 0x40, 0x42}; 

// --- DATA STRUCTURE ---
typedef struct __attribute__((packed)) struct_message {
  int id;           
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
  bool motionDetected; 
} struct_message;

struct_message incomingData;

// --- VARIABLES ---
float t = 0; float h = 0; int gas = 0;
int soilP = 0; bool soilDry = false; bool soilWet = false;
bool motionActive = false;

// Timers
unsigned long lastTimeAir = 0;
unsigned long lastTimeSoil = 0;
unsigned long lastTimeMotion = 0;
const long timeout = 8000; 

bool airConnected = false;
bool soilConnected = false;

// Display Timer
unsigned long prevDisplayMillis = 0;
int displayState = 0; 

// --- HELPER ---
bool isSameMac(const uint8_t *mac1, const uint8_t *mac2) {
  return memcmp(mac1, mac2, 6) == 0;
}

// --- CALLBACK ---
void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingDataPtr, int len) {
  const uint8_t *senderMac = recv_info->src_addr;

  if (len != sizeof(incomingData)) return; 
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));

  if (isSameMac(senderMac, mac_AirBoard)) {
    t = incomingData.temp;
    h = incomingData.hum;
    gas = incomingData.gasVal;
    lastTimeAir = millis();
  } 
  else if (isSameMac(senderMac, mac_SoilBoard)) {
    soilP = incomingData.soilPercent;
    soilDry = incomingData.isDry;
    soilWet = incomingData.isWet;
    lastTimeSoil = millis();
  }
  else if (isSameMac(senderMac, mac_MotionBoard)) {
    // UPDATED LOGIC:
    // Directly copy the status. If it's FALSE, the alert stops immediately.
    motionActive = incomingData.motionDetected; 
    
    if (motionActive) {
       lastTimeMotion = millis(); // Only reset timer if motion is ACTUALLY present
    }
  }
}

// --- FORWARD DECLARATIONS ---
void showAirScreen();
void showSoilScreen();
void showStatusScreen();

void setup() {
  Serial.begin(115200);
  
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  
  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  WiFi.disconnect(); 

  if (esp_now_init() != ESP_OK) return;
  esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Connection Checks
  airConnected = (currentMillis - lastTimeAir < timeout);
  soilConnected = (currentMillis - lastTimeSoil < timeout);

  // 2. Motion Timer (Reset "Motion Active" after 3 seconds)
  if (currentMillis - lastTimeMotion > 3000) {
    motionActive = false;
  }

  // 3. Display Rotation (Cycle every 3 seconds)
  if (currentMillis - prevDisplayMillis >= 3000) {
    prevDisplayMillis = currentMillis;
    displayState++;
    if (displayState > 1) displayState = 0; 
  }

  display.clearDisplay();

  // 4. Show Screens
  if (airConnected && soilConnected) {
    if (displayState == 0) showAirScreen();
    else showSoilScreen();
  } 
  else {
    // If a sensor is missing, try to show the working one
    if (displayState == 0) {
      if (airConnected) showAirScreen();
      else if (soilConnected) showSoilScreen();
      else showStatusScreen(); 
    } else {
      showStatusScreen(); 
    }
  }
  
  display.display();
  delay(100);
}

// --- SCREENS ---
void showAirScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("- AIR QUALITY -");
  display.setTextSize(2);
  display.setCursor(0, 16); 
  display.print((int)t); display.print("C  "); display.print((int)h); display.println("%");
  
  // Bottom Section: Show Gas OR Motion Alert
  display.setTextSize(1);
  display.setCursor(0, 45); 
  if (motionActive) {
    // Invert text for alert
    display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    display.println("!! MOTION DETECTED !!");
    display.setTextColor(SH110X_WHITE);
  } else {
    display.print("Gas Level: "); display.println(gas);
  }
}

void showSoilScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("- SOIL MOISTURE -");
  display.setTextSize(2);
  display.setCursor(0, 25);
  display.print(soilP); display.println(" %");
  
  // Bottom Section: Show Status OR Motion Alert
  display.setTextSize(1);
  display.setCursor(0, 50);
  if (motionActive) {
    // Invert text for alert
    display.setTextColor(SH110X_BLACK, SH110X_WHITE);
    display.println("!! MOTION DETECTED !!");
    display.setTextColor(SH110X_WHITE);
  } else {
    if(soilDry) display.println("Status: DRY");
    else if(soilWet) display.println("Status: WET");
    else display.println("Status: OK");
  }
}

void showStatusScreen() {
  display.setCursor(0, 0); display.setTextSize(1); display.println("!! SYSTEM STATUS !!");
  display.setCursor(0, 20);
  display.print("Air Board:  "); if(airConnected) display.println("OK"); else display.println("LOST");
  display.setCursor(0, 40);
  display.print("Soil Board: "); if(soilConnected) display.println("OK"); else display.println("LOST");
  
  if (motionActive) {
    display.setCursor(0, 55);
    display.println("!! MOTION !!");
  }
}