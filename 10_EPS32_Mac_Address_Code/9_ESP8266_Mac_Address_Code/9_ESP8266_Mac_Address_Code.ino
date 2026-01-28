#include <ESP8266WiFi.h>

void setup() {
  // Start the Serial communication
  Serial.begin(9600);
  
  // Give the Serial monitor a moment to initialize
  delay(500);
  Serial.println();
  Serial.println("--- ESP8266 MAC Address Reader ---");

  // explicitly set mode to Station (STA) to ensure we get the correct hardware MAC
  WiFi.mode(WIFI_STA);
}

void loop() {
  // Print label
  Serial.print("ESP8266 MAC Address: ");
  
  // Get and print the MAC address
  Serial.println(WiFi.macAddress());

  // Wait for 10 seconds (10000 milliseconds)
  delay(10000);
}