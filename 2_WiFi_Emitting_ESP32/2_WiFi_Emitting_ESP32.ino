#include <WiFi.h>

// WiFi credentials - using simple setup
const char* ssid = "ESP32TEST";      // Short, simple name
const char* password = "";           // Open network for testing

void setup() {
  Serial.begin(115200);
  delay(3000);  // Longer delay for stability
  
  Serial.println("\n\n\n");
  Serial.println("====================================");
  Serial.println("ESP32 WiFi Access Point - Debug Mode");
  Serial.println("====================================\n");
  
  // Complete WiFi reset
  Serial.println("Step 1: Resetting WiFi...");
  WiFi.persistent(false);  // Don't save to flash
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(1000);
  
  // Set to AP mode
  Serial.println("Step 2: Setting AP mode...");
  WiFi.mode(WIFI_AP);
  delay(1000);
  
  // Configure soft AP
  Serial.println("Step 3: Configuring Access Point...");
  WiFi.softAPConfig(
    IPAddress(192, 168, 4, 1),    // AP IP
    IPAddress(192, 168, 4, 1),    // Gateway
    IPAddress(255, 255, 255, 0)   // Subnet
  );
  delay(500);
  
  // Start the AP
  Serial.println("Step 4: Starting Access Point...");
  Serial.print("  SSID: ");
  Serial.println(ssid);
  Serial.print("  Password: ");
  Serial.println(password[0] == '\0' ? "OPEN (no password)" : password);
  
  bool apStarted;
  if (password[0] == '\0') {
    // Open network
    apStarted = WiFi.softAP(ssid);
  } else {
    // Secured network
    apStarted = WiFi.softAP(ssid, password);
  }
  
  if (!apStarted) {
    Serial.println("\n✗✗✗ FAILED TO START AP! ✗✗✗");
    Serial.println("This ESP32 may have a hardware issue.");
    Serial.println("Try:");
    Serial.println("1. Press the reset button");
    Serial.println("2. Use a different ESP32 board");
    Serial.println("3. Check antenna connection (if external)");
    Serial.println("\nRestarting in 10 seconds...");
    delay(10000);
    ESP.restart();
    return;
  }
  
  delay(2000);  // Let AP stabilize
  
  Serial.println("\n✓ Access Point Started!");
  Serial.println("------------------------------------");
  Serial.print("SSID: ");
  Serial.println(WiFi.softAPSSID());
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());
  Serial.print("MAC Address: ");
  Serial.println(WiFi.softAPmacAddress());
  Serial.print("Channel: ");
  Serial.println(WiFi.channel());
  Serial.print("Hostname: ");
  Serial.println(WiFi.softAPgetHostname());
  Serial.println("------------------------------------");
  
  // Test if AP is really working
  delay(1000);
  if (WiFi.softAPIP() == IPAddress(192, 168, 4, 1)) {
    Serial.println("✓ AP IP confirmed - Broadcasting!");
    Serial.println("\n*** TRY CONNECTING NOW ***");
    Serial.println("Look for WiFi network: " + String(ssid));
    Serial.println("====================================\n");
  } else {
    Serial.println("✗ Warning: AP may not be working properly");
  }
}

void loop() {
  static unsigned long lastCheck = 0;
  static int lastCount = -1;
  
  if (millis() - lastCheck > 3000) {
    int clients = WiFi.softAPgetStationNum();
    
    if (clients != lastCount) {
      Serial.print("[");
      Serial.print(millis() / 1000);
      Serial.print("s] Connected clients: ");
      Serial.println(clients);
      
      if (clients > 0) {
        Serial.println("  ✓✓✓ DEVICE CONNECTED! ✓✓✓");
      }
      
      lastCount = clients;
    }
    
    lastCheck = millis();
  }
  
  delay(10);
}