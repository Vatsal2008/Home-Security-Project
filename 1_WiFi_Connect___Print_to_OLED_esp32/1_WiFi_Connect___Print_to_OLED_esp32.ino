#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

/* ---------- OLED CONFIG ---------- */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

/* ---------- WIFI CONFIG ---------- */
const char* ssid = "V";
const char* password = "11111111";

void setup() {
  Serial.begin(115200);
  delay(1000);

  /* ---------- OLED INIT ---------- */
  Wire.begin(19, 18);  // SDA=19, SCL=18
  display.begin(0x3C, true);
  display.clearDisplay();
  // display.setRotation(2);  // Flip screen 180° (optional)
  
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  /* ---------- WIFI CONNECT ---------- */
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  int attempt = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    attempt++;

    // Update OLED while connecting
    display.clearDisplay();
    display.setCursor(0, 0);
    display.print("Connecting");
    for (int i = 0; i < (attempt % 4); i++) {
      display.print(".");
    }
    display.display();

    if (attempt > 30) {   // ~15 seconds timeout
      Serial.println("\nFailed to connect!");
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("WiFi Failed!");
      display.display();
      return;
    }
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // Display IP on OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("WiFi Connected");
  display.setCursor(0, 15);
  display.print("IP: ");
  display.println(WiFi.localIP());
  display.display();
}

void loop() {
  int rssi = WiFi.RSSI();
  Serial.print("RSSI: ");
  Serial.println(rssi);

  // Update OLED
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("WiFi Connected");
  display.setCursor(0, 15);
  display.print("IP: ");
  display.println(WiFi.localIP());
  display.setCursor(0, 30);
  display.print("RSSI: ");
  display.print(rssi);
  display.println(" dBm");
  display.display();

  delay(2000);
}