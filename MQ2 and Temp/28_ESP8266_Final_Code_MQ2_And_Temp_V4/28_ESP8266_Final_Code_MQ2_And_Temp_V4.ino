/* AIR QUALITY SENSOR - Channel 1
 * ESP8266 NodeMCU
 * DHT11 on D4 (GPIO2)
 * MQ2 Gas Sensor on A0
 */

#include <ESP8266WiFi.h>
#include <espnow.h>
#include <DHT.h>

uint8_t broadcastAddress[] = {0xD4, 0xE9, 0xF4, 0xBC, 0x66, 0xA4}; 

#define DHTPIN 2       // D4 on NodeMCU
#define DHTTYPE DHT11
#define MQ2PIN A0

DHT dht(DHTPIN, DHTTYPE);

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

struct_message myData;
unsigned long lastTime = 0;
unsigned long packetCount = 0;

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  if(sendStatus == 0) {
    packetCount++;
    Serial.print("✓ Sent #");
    Serial.print(packetCount);
    Serial.print(" | T:");
    Serial.print(myData.temp);
    Serial.print("°C H:");
    Serial.print(myData.hum);
    Serial.print("% Gas:");
    Serial.println(myData.gasVal);
  } else {
    Serial.println("❌ Send failed!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=========================");
  Serial.println("🌡️  AIR SENSOR (Slave 1)");
  Serial.println("=========================");
  
  dht.begin();
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
  // ESP8266 channel setting (MUST be after WiFi.mode)
  wifi_set_channel(1);
  
  Serial.print("📍 MAC: ");
  Serial.println(WiFi.macAddress());
  Serial.println("📡 Channel: 1");
  Serial.print("📤 Master: ");
  for(int i=0; i<6; i++) {
    Serial.printf("%02X", broadcastAddress[i]);
    if(i<5) Serial.print(":");
  }
  Serial.println("\n");
  
  if (esp_now_init() != 0) {
    Serial.println("❌ ESP-NOW Init Failed");
    return;
  }
  
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_add_peer(broadcastAddress, ESP_NOW_ROLE_SLAVE, 1, NULL, 0);
  esp_now_register_send_cb(OnDataSent);
  
  Serial.println("✅ Ready - Sending every 2 seconds\n");
}

void loop() {
  if (millis() - lastTime > 2000) { 
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    
    if (isnan(h) || isnan(t)) { 
      h = 0; 
      t = 0;
      Serial.println("⚠️  DHT read failed");
    }
    
    int gas = analogRead(MQ2PIN);

    myData.id = 1;
    myData.temp = t;
    myData.hum = h;
    myData.gasVal = gas;
    
    // Fill unused fields
    myData.soilPercent = 0; 
    myData.isDry = false; 
    myData.isWet = false;
    myData.motionDetected = false; 
    myData.doorOpen = false;

    esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
    lastTime = millis();
  }
}