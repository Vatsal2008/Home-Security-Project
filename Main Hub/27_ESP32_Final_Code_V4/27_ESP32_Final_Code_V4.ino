/* PERFECT HYBRID SYSTEM - Master Hub
 * Based on YOUR working ESP-NOW code + Blynk + Buzzer
 * CRITICAL: WiFi Router "Krunal" MUST be on Channel 1
NEW SKETCH

 */

// --- BLYNK CONFIGURATION ---
#define BLYNK_TEMPLATE_ID "TMPL3nYDu3DeI"

#define BLYNK_TEMPLATE_NAME "Security System"
#define BLYNK_AUTH_TOKEN "GSIK4f0dxwyZ2r4pUeZ0JCgbmJCkcioy"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <esp_wifi.h>
#include <BlynkSimpleEsp32.h>

// --- OLED SETTINGS ---
#define SDA_PIN 19
#define SCL_PIN 18
#define OLED_ADDRESS 0x3C
Adafruit_SH1106G display = Adafruit_SH1106G(128, 64, &Wire, -1);

// --- BUZZER SETTINGS ---
#define BUZZER_PIN_POS 4  
#define BUZZER_PIN_GND 5 

// --- WIFI CREDENTIALS ---
char ssid[] = "Krunal";
char pass[] = "12345678";

BlynkTimer timer;

// --- MAC ADDRESSES (From your working code) ---
uint8_t mac_AirBoard[]    = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};
uint8_t mac_SoilBoard[]   = {0xC8, 0x2B, 0x96, 0x1F, 0x82, 0x40};
uint8_t mac_MotionBoard[] = {0x48, 0x3F, 0xDA, 0x64, 0x40, 0x42}; 
uint8_t mac_DoorBoard[]   = {0x8C, 0xAA, 0xB5, 0x16, 0x51, 0x36};

// --- UNIVERSAL DATA STRUCTURE (Exact match to your working code) ---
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

struct_message incomingData;

// --- VARIABLES (Exact from working code) ---
float t = 0; 
float h = 0; 
int gas = 0;
int soilP = 0; 
bool soilDry = false; 
bool soilWet = false;
bool motionActive = false;
bool doorActive = false;

// Timers for "Last Seen" logic
unsigned long lastTimeAir = 0;
unsigned long lastTimeSoil = 0;
unsigned long lastTimeMotion = 0;
unsigned long lastTimeDoor = 0;
const long timeout = 12000; // 12 Seconds (from your working code)

bool airConnected = false;
bool soilConnected = false;
bool motionConnected = false;
bool doorConnected = false;

// Display Timer
unsigned long prevDisplayMillis = 0;
int displayState = 0; 

// Security Flags (NEW for Blynk)
bool isLocked = false;       
bool alertTriggered = false; 

// Debug counters
unsigned long packetCount_Air = 0;
unsigned long packetCount_Soil = 0;
unsigned long packetCount_Motion = 0;
unsigned long packetCount_Door = 0;

// ============================================================================
// BLYNK FUNCTIONS
// ============================================================================

// Toggle Security Lock (V0 = Switch in Blynk)
BLYNK_WRITE(V0) {
  isLocked = (param.asInt() == 1);
  Serial.println(isLocked ? "🔒 SYSTEM LOCKED" : "🔓 SYSTEM UNLOCKED");
}

// Send Sensor Data to Blynk App (Runs every 2 seconds)
void sendSensorData() {
  if(airConnected) {
    Blynk.virtualWrite(V1, t);    // Temperature
    Blynk.virtualWrite(V2, h);    // Humidity
    Blynk.virtualWrite(V5, gas);  // Gas Level
  }
  if(soilConnected) {
    Blynk.virtualWrite(V6, soilP); // Soil Moisture
  }
  Blynk.virtualWrite(V3, motionActive ? 255 : 0); // Motion LED
  Blynk.virtualWrite(V4, doorActive ? 255 : 0);   // Door LED
  Blynk.virtualWrite(V7, millis() / 1000);        // Uptime
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

bool isSameMac(const uint8_t *mac1, const uint8_t *mac2) {
  return memcmp(mac1, mac2, 6) == 0;
}

void printMacAddress(const uint8_t *mac) {
  for(int i = 0; i < 6; i++) {
    Serial.printf("%02X", mac[i]);
    if(i < 5) Serial.print(":");
  }
}

// ============================================================================
// ESP-NOW CALLBACK (From your working code with debug added)
// ============================================================================

void OnDataRecv(const esp_now_recv_info *recv_info, const uint8_t *incomingDataPtr, int len) {
  const uint8_t *senderMac = recv_info->src_addr;

  // Debug output
  Serial.print("📦 ");
  printMacAddress(senderMac);
  Serial.print(" | ");
  
  if (len != sizeof(incomingData)) {
    Serial.println("SIZE MISMATCH!");
    return;
  }
  
  memcpy(&incomingData, incomingDataPtr, sizeof(incomingData));

  // Identify sender (Exact from your working code)
  if (isSameMac(senderMac, mac_AirBoard)) {
    t = incomingData.temp;
    h = incomingData.hum;
    gas = incomingData.gasVal;
    lastTimeAir = millis();
    packetCount_Air++;
    Serial.printf("AIR: %.1f°C, %.1f%%, Gas:%d [#%lu]\n", t, h, gas, packetCount_Air);
  } 
  else if (isSameMac(senderMac, mac_SoilBoard)) {
    soilP = incomingData.soilPercent;
    soilDry = incomingData.isDry;
    soilWet = incomingData.isWet;
    lastTimeSoil = millis();
    packetCount_Soil++;
    Serial.printf("SOIL: %d%% [#%lu]\n", soilP, packetCount_Soil);
  }
  else if (isSameMac(senderMac, mac_MotionBoard)) {
    motionActive = incomingData.motionDetected; 
    lastTimeMotion = millis();
    packetCount_Motion++;
    Serial.printf("MOTION: %s [#%lu]\n", motionActive ? "DETECTED" : "Clear", packetCount_Motion);
  }
  else if (isSameMac(senderMac, mac_DoorBoard)) {
    doorActive = incomingData.doorOpen;
    lastTimeDoor = millis();
    packetCount_Door++;
    Serial.printf("DOOR: %s [#%lu]\n", doorActive ? "OPEN" : "Closed", packetCount_Door);
  }
  else {
    Serial.print("UNKNOWN: ");
    printMacAddress(senderMac);
    Serial.println();
  }
}

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================
void drawCarousel_Air();
void drawCarousel_Soil();
void drawCarousel_Status();
void drawSecurityAlert();

// ============================================================================
// SETUP
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n================================");
  Serial.println("🚀 MASTER HUB WITH BLYNK");
  Serial.println("================================\n");

  // --- 1. BUZZER SETUP ---
  Serial.println("🔊 Setting up buzzer...");
  pinMode(BUZZER_PIN_POS, OUTPUT);
  pinMode(BUZZER_PIN_GND, OUTPUT);
  digitalWrite(BUZZER_PIN_GND, LOW);  // Software GND
  digitalWrite(BUZZER_PIN_POS, LOW);  // Silent
  
  // Startup beep
  digitalWrite(BUZZER_PIN_POS, HIGH); 
  delay(100); 
  digitalWrite(BUZZER_PIN_POS, LOW);
  Serial.println("✓ Buzzer ready");

  // --- 2. INITIALIZE DISPLAY (From your working code) ---
  Serial.println("📺 Initializing display...");
  Wire.begin(SDA_PIN, SCL_PIN);
  display.begin(OLED_ADDRESS, true);
  display.clearDisplay();
  display.display();
  
  // Boot Screen (From your working code)
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(20, 20);
  display.println("MASTER HUB");
  display.setCursor(20, 40);
  display.println("WiFi + Blynk...");
  display.drawRect(14, 52, 100, 6, SH110X_WHITE); 
  display.fillRect(16, 54, 40, 2, SH110X_WHITE); 
  display.display();
  Serial.println("✓ Display ready");

  // --- 3. INITIALIZE WIFI (ADAPTIVE CHANNEL) ---
  Serial.println("📡 Connecting to WiFi first...");
  WiFi.mode(WIFI_STA);
  
  // Initialize timers (From your working code)
  lastTimeAir = millis();
  lastTimeSoil = millis();
  lastTimeMotion = millis(); 
  lastTimeDoor = millis();

  // --- 4. CONNECT TO BLYNK FIRST ---
  display.setCursor(20, 40);
  display.fillRect(0, 40, 128, 10, SH110X_BLACK); // Clear line
  display.setCursor(15, 40);
  display.println("WiFi Connect...");
  display.display();
  
  Serial.println("📶 Connecting to Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("✓ WiFi connected!");
    Serial.print("   IP: ");
    Serial.println(WiFi.localIP());
    
    // Get the channel router is using
    int wifiChannel = WiFi.channel();
    Serial.print("   WiFi Channel: ");
    Serial.println(wifiChannel);
    
    // NOW lock ESP-NOW to SAME channel as WiFi
    Serial.printf("🔗 Locking ESP-NOW to Channel %d...\n", wifiChannel);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(wifiChannel, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);
    
    display.fillRect(0, 40, 128, 10, SH110X_BLACK);
    display.setCursor(15, 40);
    display.print("ESP-NOW Ch ");
    display.print(wifiChannel);
    display.display();
  }

  // Progress bar update
  display.fillRect(16, 54, 70, 2, SH110X_WHITE); 
  display.display();

  // --- 5. INIT ESP-NOW (After channel is set!) ---
  Serial.println("🔧 Initializing ESP-NOW...");
  if (esp_now_init() != ESP_OK) {
    Serial.println("❌ ESP-NOW Init Failed");
    display.clearDisplay();
    display.setCursor(10, 25);
    display.println("ESP-NOW FAILED!");
    display.display();
    while(1); // Halt
  }
  esp_now_register_recv_cb(OnDataRecv);
  Serial.println("✓ ESP-NOW ready on same channel as WiFi");

  // Final progress bar
  display.fillRect(16, 54, 96, 2, SH110X_WHITE); 
  display.display();
  delay(1000);

  // --- 6. START BLYNK TIMER ---
  timer.setInterval(2000L, sendSensorData);
  
  // --- 7. CRITICAL: Update sensor boards to same channel ---
  Serial.println("\n⚠️  IMPORTANT: Your sensor boards MUST also be on Channel " + String(WiFi.channel()));
  Serial.println("Update each sensor's setup() to use:");
  Serial.printf("   esp_wifi_set_channel(%d, WIFI_SECOND_CHAN_NONE);\n\n", WiFi.channel());
  
  // --- 7. PRINT MAC ADDRESS ---
  Serial.print("\n📍 Master Hub MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.print("📡 Operating on Channel: ");
  Serial.println(WiFi.channel());
  
  Serial.println("\n✅ SETUP COMPLETE\n");
  Serial.println("Waiting for sensors:");
  Serial.print("   Air:    "); printMacAddress(mac_AirBoard); Serial.println();
  Serial.print("   Soil:   "); printMacAddress(mac_SoilBoard); Serial.println();
  Serial.print("   Motion: "); printMacAddress(mac_MotionBoard); Serial.println();
  Serial.print("   Door:   "); printMacAddress(mac_DoorBoard); Serial.println();
  Serial.println("================================\n");
}

// ============================================================================
// MAIN LOOP (From your working code + Security logic)
// ============================================================================

void loop() {
  Blynk.run();
  timer.run();

  unsigned long currentMillis = millis();

  // 1. Check Connections (From your working code)
  airConnected = (currentMillis - lastTimeAir < timeout);
  soilConnected = (currentMillis - lastTimeSoil < timeout);
  motionConnected = (currentMillis - lastTimeMotion < timeout);
  doorConnected = (currentMillis - lastTimeDoor < timeout);

  // 2. Safety Auto-Reset (From your working code)
  if (currentMillis - lastTimeMotion > 5000) motionActive = false;
  if (currentMillis - lastTimeDoor > 5000) doorActive = false;

  // 3. Display Rotation (From your working code)
  if (currentMillis - prevDisplayMillis >= 3000) {
    prevDisplayMillis = currentMillis;
    displayState++;
    if (displayState > 2) displayState = 0; 
  }

  display.clearDisplay();

  // --- SECURITY LOGIC (NEW: Blynk Lock + Buzzer) ---
  // Only activate alarm if LOCKED and security breach
  if (isLocked && (motionActive || doorActive)) {
    // SIREN ON
    digitalWrite(BUZZER_PIN_POS, HIGH);
    drawSecurityAlert();
    
    // Send Blynk notification (once per event)
    if (!alertTriggered) {
      Blynk.logEvent("intruder_alert", "⚠️ SECURITY BREACH DETECTED!");
      alertTriggered = true;
      Serial.println("🚨 ALERT: Security breach while locked!");
    }
  }
  else {
    // SIREN OFF
    digitalWrite(BUZZER_PIN_POS, LOW);
    alertTriggered = false;
    
    // Normal display (even if motion/door active but unlocked)
    // PRIORITY: Show alert screen if any security event (From your working code)
    if (motionActive || doorActive) {
      drawSecurityAlert();
    }
    else {
      if (displayState == 0) drawCarousel_Air();
      else if (displayState == 1) drawCarousel_Soil();
      else drawCarousel_Status();
    }
  }
  
  display.display();
  delay(50); // From your working code
}

// ============================================================================
// DISPLAY FUNCTIONS (From your working code, enhanced)
// ============================================================================

void drawCarousel_Air() {
  display.setTextSize(1); 
  display.setCursor(0, 0); 
  display.print("AIR SENSOR");
  if(!airConnected) display.print(" [OFF]");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);
  
  if(airConnected) {
    display.setTextSize(2);
    display.setCursor(5, 20);
    display.print((int)t); 
    display.print("C");
    
    display.setCursor(75, 20);
    display.print((int)h); 
    display.print("%");

    display.setTextSize(1);
    display.setCursor(0, 50);
    display.print("Gas Level: "); 
    display.print(gas);
  } else {
    display.setTextSize(2);
    display.setCursor(20, 30);
    display.print("OFFLINE");
  }
}

void drawCarousel_Soil() {
  display.setTextSize(1); 
  display.setCursor(0, 0); 
  display.print("SOIL SENSOR");
  if(!soilConnected) display.print(" [OFF]");
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  if(soilConnected) {
    display.drawRect(10, 25, 108, 12, SH110X_WHITE);
    int barW = map(soilP, 0, 100, 0, 104);
    if(barW > 104) barW = 104;
    display.fillRect(12, 27, barW, 8, SH110X_WHITE);
    
    display.setTextSize(2);
    display.setCursor(45, 45);
    display.print(soilP); 
    display.print("%");
  } else {
    display.setTextSize(2);
    display.setCursor(20, 30);
    display.print("OFFLINE");
  }
}

void drawCarousel_Status() {
  display.setTextSize(1); 
  display.setCursor(0, 0); 
  display.print("SYSTEM");
  if(isLocked) {
    display.print(" [LOCKED]");
  } else {
    display.print(" [OPEN]");
  }
  display.drawLine(0, 9, 128, 9, SH110X_WHITE);

  display.setCursor(0, 15);
  display.print("Air:   "); 
  if(airConnected) display.print("OK"); 
  else display.print("--");

  display.setCursor(64, 15);
  display.print("Soil:  "); 
  if(soilConnected) display.print("OK"); 
  else display.print("--");

  display.setCursor(0, 28);
  display.print("Motion:"); 
  if(motionConnected) display.print("OK"); 
  else display.print("--");
  
  display.setCursor(64, 28);
  display.print("Door:  "); 
  if(doorConnected) display.print("OK"); 
  else display.print("--");
  
  // Show packet counts for debugging
  display.setCursor(0, 45);
  display.print("PKT:");
  display.print(packetCount_Air);
  display.print("/");
  display.print(packetCount_Soil);
  display.print("/");
  display.print(packetCount_Motion);
  display.print("/");
  display.print(packetCount_Door);
}

void drawSecurityAlert() {
  // Flashing Box Effect (From your working code)
  display.fillRect(0, 0, 128, 64, SH110X_WHITE);
  display.setTextColor(SH110X_BLACK); 
  display.setTextSize(2);
  
  if (motionActive && doorActive) {
     display.setCursor(10, 10); 
     display.println("BREACH!");
     display.setCursor(10, 35); 
     display.println("ALL ZONES");
  } 
  else if (motionActive) {
     display.setCursor(20, 25); 
     display.println("MOTION!");
  }
  else if (doorActive) {
     display.setCursor(10, 25); 
     display.println("DOOR OPEN");
  }
  
  // Show lock status during alert
  display.setTextSize(1);
  display.setCursor(0, 55);
  if(isLocked) {
    display.print("ALARM ACTIVE");
  } else {
    display.print("Unlocked");
  }
  
  // Reset Text Color for next loop
  display.setTextColor(SH110X_WHITE);
}