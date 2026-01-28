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

// --- DATA STRUCTURE (No Battery) ---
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
const long timeout = 10000; 

bool airConnected = false;
bool soilConnected = false;
bool motionConnected = false;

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
    // FIX: Update status immediately (True OR False)
    motionActive = incomingData.motionDetected; 
    lastTimeMotion = millis();
  }
}

// --- FORWARD DECLARATIONS ---
void drawCarousel_Air();
void drawCarousel_Soil();
void drawCarousel_Status();
void drawMotionAlert();

void setup() {
  Serial.begin(115200);
  
  // 1. Initialize Display
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  
  // 2. CRITICAL FIX: Clear the "Glitch/Noise" immediately
  display.clearDisplay();
  display.display(); // <--- This wipes the random pixels instantly
  
  // 3. Show "Booting" Screen (Optional but looks pro)
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20, 20);
  display.println("SMART MONITOR");
  display.setCursor(30, 40);
  display.println("Loading...");
  display.drawRect(14, 52, 100, 6, SH110X_WHITE); // Loading Bar Frame
  display.fillRect(16, 54, 40, 2, SH110X_WHITE);  // Partial Fill
  display.display();
  
  // 4. Initialize WiFi
  WiFi.mode(WIFI_STA);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);
  WiFi.disconnect(); 

  // Initialize timers to current millis
  lastTimeAir = millis();
  lastTimeSoil = millis();
  lastTimeMotion = millis(); 

  // 5. Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW Init Failed");
    return;
  }
  esp_now_register_recv_cb(OnDataRecv);
  
  // 6. Finish Loading Bar (Visual effect)
  display.fillRect(16, 54, 96, 2, SH110X_WHITE); // Full Fill
  display.display();
  delay(1000); // Show "Loaded" for 1 second before starting loop
}
void loop() {
  unsigned long currentMillis = millis();

  // 1. Check Connections
  airConnected = (currentMillis - lastTimeAir < timeout);
  soilConnected = (currentMillis - lastTimeSoil < timeout);
  motionConnected = (currentMillis - lastTimeMotion < timeout);

  // 2. Safety Reset for Motion
  // If the sensor dies while sending "true", reset it after 5 seconds
  if (currentMillis - lastTimeMotion > 5000) {
    motionActive = false;
  }

  // 3. Display Rotation (Every 3 seconds)
  if (currentMillis - prevDisplayMillis >= 3000) {
    prevDisplayMillis = currentMillis;
    displayState++;
    if (displayState > 2) displayState = 0; 
  }

  display.clearDisplay();

  // PRIORITY: Hijack screen if Motion detected
  if (motionActive) {
    drawMotionAlert();
  }
  else {
    if (displayState == 0) drawCarousel_Air();
    else if (displayState == 1) drawCarousel_Soil();
    else drawCarousel_Status();
  }
  
  display.display();
  delay(50); // Fast refresh
}

// --- SMART INTERFACE (Option 2) ---

void drawCarousel_Air() {
  // Header
  display.setTextSize(1); display.setCursor(0,0); display.print("AIR QUALITY");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);
  
  // Big Data
  display.setTextSize(2);
  display.setCursor(5, 20);
  display.print((int)t); display.print("C");
  
  display.setCursor(75, 20);
  display.print((int)h); display.print("%");

  // Bottom Status
  display.setTextSize(1);
  display.setCursor(0, 50);
  display.print("Gas Level: "); display.print(gas);
}

void drawCarousel_Soil() {
  // Header
  display.setTextSize(1); display.setCursor(0,0); display.print("SOIL MOISTURE");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  // Progress Bar Frame
  display.drawRect(10, 25, 108, 12, SH110X_WHITE);
  // Filled Bar
  int barW = map(soilP, 0, 100, 0, 104);
  if(barW > 104) barW = 104;
  display.fillRect(12, 27, barW, 8, SH110X_WHITE);
  
  // Text
  display.setTextSize(2);
  display.setCursor(45, 45);
  display.print(soilP); display.print("%");
}

void drawCarousel_Status() {
  // Header
  display.setTextSize(1); display.setCursor(0,0); display.print("SYSTEM STATUS");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  display.setCursor(0, 18);
  display.print("Air Pod:   "); 
  if(airConnected) display.println("ONLINE"); else display.println("LOST");

  display.setCursor(0, 32);
  display.print("Soil Pod:  "); 
  if(soilConnected) display.println("ONLINE"); else display.println("LOST");

  display.setCursor(0, 46);
  display.print("Motion Pod:"); 
  if(motionConnected) display.println("ONLINE"); else display.println("LOST");
}

void drawMotionAlert() {
  // Inverted Alert Box
  display.fillRect(0, 10, 128, 44, SH110X_WHITE);
  display.setTextColor(SH110X_BLACK); 
  display.setTextSize(2);
  display.setCursor(18, 25);
  display.println("MOTION!");
  
  // Reset Color
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(25, 58);
  display.println("Security Alert");
}