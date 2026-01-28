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
uint8_t mac_DoorBoard[]   = {0x8C, 0xAA, 0xB5, 0x16, 0x51, 0x36}; // NEW SLAVE 4

// --- UNIVERSAL DATA STRUCTURE ---
// Must match all slaves exactly
typedef struct __attribute__((packed)) struct_message {
  int id;           
  float temp;
  float hum;
  int gasVal;
  int soilPercent;
  bool isDry;
  bool isWet;
  bool motionDetected; 
  bool doorOpen;       // ADDED FOR SLAVE 4
} struct_message;

struct_message incomingData;

// --- VARIABLES ---
float t = 0; float h = 0; int gas = 0;
int soilP = 0; bool soilDry = false; bool soilWet = false;
bool motionActive = false;
bool doorActive = false; // True = Open

// Timers for "Last Seen" logic
unsigned long lastTimeAir = 0;
unsigned long lastTimeSoil = 0;
unsigned long lastTimeMotion = 0;
unsigned long lastTimeDoor = 0;
const long timeout = 12000; // 12 Seconds timeout

bool airConnected = false;
bool soilConnected = false;
bool motionConnected = false;
bool doorConnected = false;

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
    motionActive = incomingData.motionDetected; 
    lastTimeMotion = millis();
  }
  else if (isSameMac(senderMac, mac_DoorBoard)) {
    doorActive = incomingData.doorOpen;
    lastTimeDoor = millis();
  }
}

// --- FORWARD DECLARATIONS ---
void drawCarousel_Air();
void drawCarousel_Soil();
void drawCarousel_Status();
void drawSecurityAlert(); // Handles Motion AND Door

void setup() {
  Serial.begin(115200);
  
  // 1. Initialize Display
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  display.display(); 
  
  // 2. Boot Screen
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20, 20);
  display.println("MASTER HUB");
  display.setCursor(30, 40);
  display.println("Connecting...");
  display.drawRect(14, 52, 100, 6, SH110X_WHITE); 
  display.fillRect(16, 54, 40, 2, SH110X_WHITE); 
  display.display();
  
  // 3. Initialize WiFi
  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  WiFi.disconnect(); 

  lastTimeAir = millis();
  lastTimeSoil = millis();
  lastTimeMotion = millis(); 
  lastTimeDoor = millis();

  // 4. Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);
  
  display.fillRect(16, 54, 96, 2, SH110X_WHITE); 
  display.display();
  delay(1000); 
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Check Connections
  airConnected = (currentMillis - lastTimeAir < timeout);
  soilConnected = (currentMillis - lastTimeSoil < timeout);
  motionConnected = (currentMillis - lastTimeMotion < timeout);
  doorConnected = (currentMillis - lastTimeDoor < timeout);

  // 2. Safety Auto-Reset (In case sensors die while sending TRUE)
  if (currentMillis - lastTimeMotion > 5000) motionActive = false;
  if (currentMillis - lastTimeDoor > 5000) doorActive = false; // Default to closed if signal lost

  // 3. Display Rotation (Every 3 seconds)
  if (currentMillis - prevDisplayMillis >= 3000) {
    prevDisplayMillis = currentMillis;
    displayState++;
    if (displayState > 2) displayState = 0; 
  }

  display.clearDisplay();

  // PRIORITY: Hijack screen if Security Event detected
  if (motionActive || doorActive) {
    drawSecurityAlert();
  }
  else {
    if (displayState == 0) drawCarousel_Air();
    else if (displayState == 1) drawCarousel_Soil();
    else drawCarousel_Status();
  }
  
  display.display();
  delay(50); 
}

// --- INTERFACE ---

void drawCarousel_Air() {
  display.setTextSize(1); display.setCursor(0,0); display.print("AIR SENSOR");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);
  
  display.setTextSize(2);
  display.setCursor(5, 20);
  display.print((int)t); display.print("C");
  
  display.setCursor(75, 20);
  display.print((int)h); display.print("%");

  display.setTextSize(1);
  display.setCursor(0, 50);
  display.print("Gas Level: "); display.print(gas);
}

void drawCarousel_Soil() {
  display.setTextSize(1); display.setCursor(0,0); display.print("SOIL SENSOR");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  display.drawRect(10, 25, 108, 12, SH110X_WHITE);
  int barW = map(soilP, 0, 100, 0, 104);
  if(barW > 104) barW = 104;
  display.fillRect(12, 27, barW, 8, SH110X_WHITE);
  
  display.setTextSize(2);
  display.setCursor(45, 45);
  display.print(soilP); display.print("%");
}

void drawCarousel_Status() {
  display.setTextSize(1); display.setCursor(0,0); display.print("SYSTEM HEALTH");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  display.setCursor(0, 15);
  display.print("Air:   "); if(airConnected) display.print("OK"); else display.print("--");

  display.setCursor(64, 15);
  display.print("Soil:  "); if(soilConnected) display.print("OK"); else display.print("--");

  display.setCursor(0, 28);
  display.print("Motion:"); if(motionConnected) display.print("OK"); else display.print("--");
  
  display.setCursor(64, 28);
  display.print("Door:  "); if(doorConnected) display.print("OK"); else display.print("--");
  
  // Battery Saver Indicator (Just visual for now)
  display.setCursor(0, 50);
  display.print("Power Mode: ACTIVE");
}

void drawSecurityAlert() {
  // Flashing Box Effect
  display.fillRect(0, 0, 128, 64, SH110X_WHITE);
  display.setTextColor(SH110X_BLACK); 
  display.setTextSize(2);
  
  if (motionActive && doorActive) {
     display.setCursor(10, 10); display.println("BREACH!");
     display.setCursor(10, 35); display.println("ALL ZONES");
  } 
  else if (motionActive) {
     display.setCursor(20, 25); display.println("MOTION!");
  }
  else if (doorActive) {
     display.setCursor(10, 25); display.println("DOOR OPEN");
  }
  
  // Reset Text Color for next loop
  display.setTextColor(SH110X_WHITE);
}