#include <ESP8266WiFi.h>
#include <espnow.h>

// Target: ESP32 Receiver MAC
uint8_t broadcastAddress[] = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

typedef struct __attribute__((packed)) struct_message {
  int moistureValue;
  int moisturePercent;
  bool isDry;
  bool isWet;
  unsigned long timestamp;
  char sensorType[10];
} struct_message;

struct_message myData;
unsigned long lastTime = 0;
unsigned long timerDelay = 2000;

void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  Serial.print("Send Status: ");
  Serial.println(sendStatus == 0 ? "Success" : "Fail");
}

void setup() {
  Serial.begin(115200);
  Serial.println("Soil Sender Starting...");
  
  WiFi.mode(WIFI_STA);
  wifi_set_channel(1); // Force Channel 1
  WiFi.disconnect();

  if (esp_now_init() != 0) return;

  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(OnDataSent);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
}

void loop() {
  if ((millis() - lastTime) > timerDelay) {
    int val = analogRead(A0);
    int pct = map(val, 850, 400, 0, 100);
    pct = constrain(pct, 0, 100);

    myData.moistureValue = val;
    myData.moisturePercent = pct;
    myData.isDry = (pct < 30);
    myData.isWet = (pct > 70);
    myData.timestamp = millis();
    strcpy(myData.sensorType, "SOIL");

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
}