// ESP8266 - ESP-NOW Sender (Connects to MQ2 Sensor)
#include <ESP8266WiFi.h>
#include <espnow.h>

// REPLACE THIS WITH YOUR ESP32 (RECEIVER) MAC ADDRESS
// Example: {0x24, 0x6F, 0x28, 0xAB, 0xCD, 0xEF}
uint8_t broadcastAddress[] = {0xE0, 0x98, 0x06, 0x8B, 0x2A, 0x68};

// Structure must match the ESP32 receiver exactly
// We use 'packed' to ensure bytes align correctly between 8266 and 32
typedef struct __attribute__((packed)) struct_message {
  float lpg;
  float co;
  float smoke;
  int analogValue;
  bool gasDetected;
  unsigned long timestamp;
} struct_message;

struct_message myData;

unsigned long lastTime = 0;  
unsigned long timerDelay = 2000;  // Send every 2 seconds

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  Serial.print("Last Packet Send Status: ");
  if (sendStatus == 0){
    Serial.println("Delivery Success");
  }
  else{
    Serial.println("Delivery Fail");
  }
}

void setup() {
  Serial.begin(115200); // Note: I changed this to 115200 to match ESP32
 
  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != 0) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Once ESPNow is successfully Init, we will register for Send CB to
  // get the status of Trasnmitted packet
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(OnDataSent);
  
  // Register peer (The ESP32)
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
  
  Serial.println("ESP8266 Sender Ready");
}
 
void loop() {
  if ((millis() - lastTime) > timerDelay) {
    
    // 1. Read Data (Simulated for MQ2 if you don't have the library yet)
    // You can replace this math with your actual MQ2 library logic
    int sensorValue = analogRead(A0);
    
    myData.analogValue = sensorValue;
    myData.lpg = sensorValue * 0.5;      // Dummy conversion
    myData.co = sensorValue * 0.3;       // Dummy conversion
    myData.smoke = sensorValue * 0.8;    // Dummy conversion
    myData.gasDetected = (sensorValue > 400); // Example threshold
    myData.timestamp = millis();

    // 2. Send message via ESP-NOW
    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));

    // Print what we sent
    Serial.print("Sent Value: ");
    Serial.println(myData.analogValue);

    lastTime = millis();
  }
}