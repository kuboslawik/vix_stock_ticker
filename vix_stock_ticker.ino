// My libs
#include "src/header.h"
#include "src/LCD.h"
#include "src/WifiAndTime.h"

// Network libraries
#include <HTTPClient.h>
#include <ArduinoJson.h>

// VIX state variable
VixState vixState = {"0.00%", "0.00", "0.00", "0.00", "0.00", 10, true, false};

// Site to get data
String tickerDataPath = "<stock_api>";

// Internal timer
unsigned long vixTimer = 0;
unsigned long vixTimerDelay = 30000;

void setup() {

  #ifdef DEBUG_MODE
  Serial.begin(115200);
  #endif

  setupLCD();
  while (!setupWifiAndTime()) delay(500);
  updateBacklightState(true);
}

void getVix(){

  if ((millis() - vixTimer) > vixTimerDelay) {
    if(WiFi.status()== WL_CONNECTED) {
      HTTPClient http;

      http.begin(tickerDataPath.c_str());
      http.addHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36");
      
      int httpResponseCode = http.GET();

      #ifdef DEBUG_MODE
      DEBUG_PRINTLN(httpResponseCode);
      #endif
      
      if (httpResponseCode == 200) {
        String payload = http.getString();
        DEBUG_PRINTLN(payload);

        JsonDocument payloadJSON;
        DeserializationError error = deserializeJson(payloadJSON, payload);

        if (error) {
          http.end();
          return;
        }

        vixState.buyPrice  = String(payloadJSON["real_time_quotes"][0]["last"].as<float>(), 2);
        vixState.sellPrice = String((payloadJSON["real_time_quotes"][0]["last"].as<float>()) - 0.19, 2);
        vixState.change    = String(((payloadJSON["real_time_quotes"][0]["last"].as<float>() - payloadJSON["real_time_quotes"][0]["prev_close"].as<float>()) / payloadJSON["real_time_quotes"][0]["prev_close"].as<float>())*100, 2) + "%";
        vixState.highPrice = String(payloadJSON["real_time_quotes"][0]["high"].as<float>(), 2);
        vixState.lowPrice  = String(payloadJSON["real_time_quotes"][0]["low"].as<float>(), 2);

        updateLCD();
      }
      else {
        DEBUG_PRINT("Error code vix_get: ");
        DEBUG_PRINTLN(httpResponseCode);
      }

      // Free resources
      http.end();
    } else {
      WiFi.reconnect();
    }
    vixTimer = millis();
  }
}

void loop() {
  updateButtonState();
  updateBacklightState(false);
  if (vixState.backlightState){
    getVix();
  }
}