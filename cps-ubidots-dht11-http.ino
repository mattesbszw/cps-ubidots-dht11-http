#include <DHT.h>
#include <WiFi.h>
#include "UbidotsClient.h"

/* WiFi configuration 
*/
WiFiClient wifiClient;
constexpr const char* wlan_ssid = "...";
constexpr const char* wlan_psk = "...";

/* Ubidots related stuff 
*/
constexpr char* UBIDOTS_TOKEN = "...";  // your Ubidots TOKEN
constexpr char* UBIDOTS_DEVICE = "...";  // your Ubidots DEVICE NAME

constexpr uint16_t UBIDOTS_PORT = 80;  // Ubidots server port 

UbidotsClient ubiClient(wifiClient, UBIDOTS_PORT, UBIDOTS_TOKEN); // initialize client

/* DHT sensor related stuff 
*/
constexpr uint8_t DHTTYPE = DHT11;
constexpr uint8_t PIN_DHT = 16;

DHT dht(PIN_DHT, DHTTYPE);


/* join existing wifi network
*/
void connectWiFi() {

  WiFi.mode(WIFI_STA);
  Serial.print("Connecting to " + String(wlan_ssid));

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    WiFi.begin(wlan_ssid, wlan_psk);
    delay(5000);
  }

  Serial.println("\nConnected.");
  Serial.print("MAC address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

/* setup, run once
*/
void setup() {

  Serial.begin(115200);

  connectWiFi();
  dht.begin();

  // ubidotsClient.setDebug(true);
}

/* main loop
*/
void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");

  } else {

    Serial.println("Humidity: " + String(h));
    Serial.println("Celsius: " + String(t));

    /* replace with your variables' names for temperature and humidity */
    ubiClient.add("dht-temp", t);
    ubiClient.add("dht-hum", h);

    if (ubiClient.send(UBIDOTS_DEVICE)) {
      Serial.println("Values successfully sent.");
    }

    delay(5000);
  }
}
