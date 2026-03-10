# HydroSense 🌊

### **Smart Weather-Aware Irrigation System**

HydroSense is an intelligent IoT solution built on the **ESP32** architecture. Unlike traditional timers, HydroSense monitors real-time soil moisture and cross-references it with live **OpenWeather API** data to prevent unnecessary watering if rain is forecasted. It utilizes **Supabase** as a real-time backend for data logging and remote manual overrides.

## 🚀 Core Logic

The system follows a three-tier decision-making process:

1. **Critical Need:** If Soil Moisture < 20%, the system triggers **Emergency Watering** regardless of the forecast.
2. **Weather Intelligence:** If moisture is low but the 12-hour forecast predicts > 2.0mm of rain, the system enters `WAIT RAIN` mode to conserve water.
3. **Manual Cloud Override:** The system constantly polls Supabase for manual "Water Now" commands initiated from a web or mobile dashboard.

---

## 🛠️ Hardware Configuration

### Component List

* **Microcontroller:** ESP32 (WROOM-32)
* **Sensors:** * DHT22 (Ambient Temperature & Humidity)
* Capacitive Soil Moisture Sensor (Analog)


* **Actuators:** 5V Relay Module (connected to a water pump or solenoid valve)

### Wiring Diagram (Pinout)

| Component | ESP32 Pin | Mode |
| --- | --- | --- |
| **DHT22 Data** | GPIO 14 | Input |
| **Relay Signal** | GPIO 5 | Output |
| **Soil Sensor** | GPIO 35 | Analog (ADC1) |

> **Note:** Soil moisture is calibrated using `analogSetPinAttenuation(ADC_11db)` to handle the full 0-3.3V range of the ESP32.

---

## 💻 Software Stack

* **Language:** C++ (Arduino Framework)
* **Cloud Backend:** [Supabase](https://supabase.com/) (PostgreSQL + REST API)
* **Weather Data:** [OpenWeatherMap API](https://openweathermap.org/api)
* **Libraries used:**
* `ArduinoJson`: For parsing complex Weather and Supabase JSON payloads.
* `DHT sensor library`: For environmental tracking.
* `WiFiClientSecure`: For encrypted HTTPS communication with Supabase.



---

## ⚙️ Setup & Installation

### 1. Configuration (`apikeys.h`)

You must create an `apikeys.h` file in your source folder to store sensitive credentials:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

const char* weather_api_key = "YOUR_OPENWEATHER_KEY";
const char* city_lat = "00.0000";
const char* city_lon = "00.0000";

const char* supabase_url = "YOUR_SUPABASE_PROJECT_URL";
const char* supabase_key = "YOUR_SUPABASE_ANON_KEY";
const char* override_url = "YOUR_SUPABASE_OVERRIDE_TABLE_ENDPOINT";

```

### 2. Database Schema

Ensure your Supabase project has a table for logging and an `override` table with the following structure:

* `id`: UUID/Primary Key
* `action`: String (e.g., "WATER_ON")
* `executed`: Boolean (Default: `false`)
* `triggered_at`: Timestamp

---

## 📊 Telemetry Data

The system pushes the following JSON payload to Supabase every cycle:

```json
{
  "moisture": 45,
  "temperature": 24.5,
  "rain_forecast": 0.5,
  "status": "Not watering"
}

```

---

## 🤝 Contributing

1. Fork the project.
2. Create your Feature Branch (`git checkout -b feature/NewSensor`).
3. Commit your changes (`git commit -m 'Add support for pH Sensor'`).
4. Push to the branch (`git push origin feature/NewSensor`).
5. Open a Pull Request.

---
