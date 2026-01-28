// ESP8266 - ESP-NOW Receiver + MQ2 Sensor
#include <ESP8266WiFi.h>
#include <espnow.h>

// Pin definitions for MQ2
#define ANALOG_PIN A0      // AO pin
#define DIGITAL_PIN D2     // DO pin (only one)

// Data structure (must match ESP32)
typedef struct struct_message {
  float lpg;
  float co;
  float smoke;
  int analogValue;
  bool gasDetected;
  unsigned long timestamp;
} struct_message;

struct_message sensorData;

// Sensor calibration
float Ro = 10.0;
#define RL_VALUE 5
#define RO_CLEAN_AIR_FACTOR 9.83

// Callback when data is sent
void OnDataSent(uint8_t *mac_addr, uint8_t sendStatus) {
  Serial.print("Send Status: ");
  Serial.println(sendStatus == 0 ? "Success" : "Fail");
}

void setup() {
  Serial.begin(9600);
  delay(2000);
  
  Serial.println("\n================================");
  Serial.println("ESP8266 ESP-NOW + MQ2 Sender");
  Serial.println("================================");
  
  // Configure MQ2 pins
  pinMode(DIGITAL_PIN, INPUT);
  pinMode(ANALOG_PIN, INPUT);
  
  // Set WiFi mode to Station
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  Serial.print("MAC Address: ");
  Serial.println(WiFi.macAddress());
  
  // Init ESP-NOW
  if (esp_now_init() != 0) {
    Serial.println("ESP-NOW init failed");
    ESP.restart();
  }
  
  Serial.println("ESP-NOW initialized");
  
  // Register send callback
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(OnDataSent);
  
  // Calibrate sensor
  Serial.println("\nCalibrating MQ2...");
  Ro = MQCalibration(ANALOG_PIN);
  Serial.print("Ro = ");
  Serial.println(Ro);
  
  Serial.println("Ready to send data!");
  Serial.println("================================\n");
}

void loop() {
  // Read MQ2 sensor
  sensorData.analogValue = analogRead(ANALOG_PIN);
  int digitalValue = digitalRead(DIGITAL_PIN);
  sensorData.gasDetected = (digitalValue == LOW);  // LOW = gas detected
  
  // Calculate gas concentrations
  float rs_ro = MQRead(ANALOG_PIN) / Ro;
  sensorData.lpg = MQGetGasPercentage(rs_ro, 0);
  sensorData.co = MQGetGasPercentage(rs_ro, 1);
  sensorData.smoke = MQGetGasPercentage(rs_ro, 2);
  sensorData.timestamp = millis();
  
  // Print readings
  Serial.print("[");
  Serial.print(millis() / 1000);
  Serial.print("s] LPG:");
  Serial.print(sensorData.lpg, 1);
  Serial.print(" CO:");
  Serial.print(sensorData.co, 1);
  Serial.print(" Smoke:");
  Serial.print(sensorData.smoke, 1);
  Serial.print(" | Gas:");
  Serial.println(sensorData.gasDetected ? "DETECTED" : "Clear");
  
  // Note: Peer registration happens on ESP32 side
  // This ESP8266 just needs to be ready to send
  
  delay(2000);
}

// MQ2 sensor functions
float MQCalibration(int mq_pin) {
  float val = 0;
  for (int i = 0; i < 50; i++) {
    val += MQResistanceCalculation(analogRead(mq_pin));
    delay(100);
  }
  val = val / 50.0;
  val = val / RO_CLEAN_AIR_FACTOR;
  return val;
}

float MQRead(int mq_pin) {
  float rs = 0;
  for (int i = 0; i < 5; i++) {
    rs += MQResistanceCalculation(analogRead(mq_pin));
    delay(50);
  }
  return rs / 5.0;
}

float MQResistanceCalculation(int raw_adc) {
  if (raw_adc == 0) return 0;
  return (((float)RL_VALUE * (1023 - raw_adc) / raw_adc));
}

float MQGetGasPercentage(float rs_ro_ratio, int gas_id) {
  float LPGCurve[3] = {2.3, 0.21, -0.47};
  float COCurve[3] = {2.3, 0.72, -0.34};
  float SmokeCurve[3] = {2.3, 0.53, -0.44};
  
  float result = 0;
  if (gas_id == 0) {
    result = pow(10, ((log(rs_ro_ratio) - LPGCurve[1]) / LPGCurve[2]) + LPGCurve[0]);
  } else if (gas_id == 1) {
    result = pow(10, ((log(rs_ro_ratio) - COCurve[1]) / COCurve[2]) + COCurve[0]);
  } else if (gas_id == 2) {
    result = pow(10, ((log(rs_ro_ratio) - SmokeCurve[1]) / SmokeCurve[2]) + SmokeCurve[0]);
  }
  return result;
}