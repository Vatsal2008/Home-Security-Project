#include <WiFi.h>

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_MODE_STA); // Important for ESP32
}

void loop() {
  Serial.println("--------------------");
  Serial.print("ESP32 MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  delay(10000); // Wait 10 seconds and print again
}