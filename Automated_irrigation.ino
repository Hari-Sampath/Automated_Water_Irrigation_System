#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "apikeys.h"

// ================= PINS =================
#define DHTPIN 14        // make sure this pin EXISTS on your board
#define DHTTYPE DHT22
#define RELAY_PIN 5
#define SOIL_PIN 35      // ADC1 only

DHT dht(DHTPIN, DHTTYPE);

// ================= VARS =================
int soilRaw = 0;
int soilPercent = 0;
float temperature = 0;
float totalRainForecast = 0;
String systemStatus = "BOOT";

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=== HydroSense START ===");

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  dht.begin();

  // ADC fix
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi Connected");
}

// ================= LOOP =================
void loop() {
  readSensors();
  checkWeatherAndDecide();
  sendToSupabase();
  checkManualOverride(); 

  Serial.println("---- LOOP END ----\n");
  delay(10000);
}

// ================= FUNCTIONS =================

void readSensors() {
  Serial.println("Reading Sensors");

  soilRaw = analogRead(SOIL_PIN);

  // Calibration (adjust later if needed)
  soilPercent = map(soilRaw, 3800, 1500, 0, 100);
  soilPercent = constrain(soilPercent, 0, 100);

  temperature = dht.readTemperature();

  Serial.print("Soil Raw: ");
  Serial.println(soilRaw);

  Serial.print("Moisture: ");
  Serial.print(soilPercent);
  Serial.println("%");

  if (isnan(temperature)) {
    Serial.println("DHT READ FAILED");
    temperature = 0;
  } else {
    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.println(" C");
  }
}

void checkWeatherAndDecide() {
  Serial.println("Checking Weather");

  HTTPClient http;
  String url =
    "http://api.openweathermap.org/data/2.5/forecast?lat=" +
    city_lat + "&lon=" + city_lon + "&appid=" + weather_api_key;

  http.begin(url);
  int code = http.GET();

  if (code == 200) {
    DynamicJsonDocument doc(20000);
    deserializeJson(doc, http.getString());

    totalRainForecast = 0;
    for (int i = 0; i < 4; i++) {
      totalRainForecast += doc["list"][i]["rain"]["3h"] | 0;
    }

    Serial.print("Rain Forecast: ");
    Serial.println(totalRainForecast);

    if (soilPercent < 20) {
      systemStatus = "EMERG WATER";
      pulseWatering();
    }
    else if (totalRainForecast > 2.0) {
      systemStatus = "WAIT RAIN";
    }
    else {
      systemStatus = "Not watering";
    }
  } 
  
  else {
    Serial.println("Weather API FAILED");
    systemStatus = "API ERR";
  }

  http.end();
}

void pulseWatering() {
  Serial.println("Relay ON");
  digitalWrite(RELAY_PIN, LOW);
  delay(5000);
  digitalWrite(RELAY_PIN, HIGH);
  Serial.println("Relay OFF");
}

void sendToSupabase() {
  Serial.println("Sending to Supabase");

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi Lost");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, supabase_url);

  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", supabase_key);
  http.addHeader("Authorization", "Bearer " + String(supabase_key));
  http.addHeader("Prefer", "return=minimal");

  String json =
    "{\"moisture\":" + String(soilPercent) +
    ",\"temperature\":" + String(temperature) +
    ",\"rain_forecast\":" + String(totalRainForecast) +
    ",\"status\":\"" + systemStatus + "\"}";

  Serial.print("Payload: ");
  Serial.println(json);

  int code = http.POST(json);
  Serial.print("Supabase HTTP: ");
  Serial.println(code);

  http.end();
}


void checkManualOverride() {
  Serial.println("Checking Manual Override");

  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url = String(override_url) +
               "?executed=eq.false&order=triggered_at.asc&limit=1";

  http.begin(client, url);
  http.addHeader("apikey", supabase_key);
  http.addHeader("Authorization", "Bearer " + String(supabase_key));

  int code = http.GET();

  if (code == 200) {
    String response = http.getString();
    Serial.println("Override Response:");
    Serial.println(response);

    DynamicJsonDocument doc(4096);
    deserializeJson(doc, response);

    if (doc.size() > 0) {
      String id = doc[0]["id"];
      String action = doc[0]["action"];

      Serial.println("Manual Override Found!");
      Serial.println("Action: " + action);

      // Activate relay
      pulseWatering();

      // Mark as executed
      markOverrideExecuted(id);
    }
  } else {
    Serial.print("Override GET Failed: ");
    Serial.println(code);
  }

  http.end();
}


void markOverrideExecuted(String id) {
  Serial.println("Marking override executed");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  String url = String(override_url) + "?id=eq." + id;

  http.begin(client, url);

  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", supabase_key);
  http.addHeader("Authorization", "Bearer " + String(supabase_key));

  String body = "{\"executed\":true}";

  int code = http.PATCH(body);

  Serial.print("PATCH Response: ");
  Serial.println(code);

  http.end();
}