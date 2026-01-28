#include <DHT.h>

#define DHTPIN D2        // NodeMCU D2 → GPIO4
#define DHTTYPE DHT11   // Change to DHT22 if needed

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  Serial.println();
  Serial.println("NodeMCU + DHT Sensor");
  dht.begin();
}

void loop() {
  delay(2000); // REQUIRED for DHT sensors

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature(); // Celsius

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("❌ DHT read failed");
    return;
  }

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.print(" %  |  ");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");
}
