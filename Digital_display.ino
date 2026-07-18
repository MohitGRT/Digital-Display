#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "time.h"

#define SCREEN_WIDTH 128         //
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- 🎨 BITMAP ICONS (16x16 px) ---
const unsigned char icon_temp [] PROGMEM = {
  0x01, 0x80, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x02, 0x40, 0x07, 0xe0, 
  0x0f, 0xf0, 0x0f, 0xf0, 0x0f, 0xf0, 0x0f, 0xf0, 0x07, 0xe0, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00
};

const unsigned char icon_weather [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x03, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x3f, 0xfc, 0x7f, 0xfe, 
  0x7f, 0xfe, 0x7f, 0xfe, 0x3f, 0xfc, 0x0f, 0xf0, 0x07, 0xe0, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00
};

const unsigned char icon_loc [] PROGMEM = {
  0x03, 0xc0, 0x07, 0xe0, 0x0f, 0xf0, 0x0f, 0xf0, 0x1f, 0xf8, 0x1f, 0xf8, 0x1f, 0xf8, 0x0f, 0xf0, 
  0x07, 0xe0, 0x03, 0xc0, 0x03, 0xc0, 0x01, 0x80, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 🔐 WiFi
const char* ssid = "ESP32";
const char* password = "12345678";

// 🌦️ API
String apiKey = "edecccdecdd48d65a4338c4efaf525df";
float lat = 0, lon = 0;
String city = "Detecting...";
float temp = 0;
String weather = "--";
unsigned long lastUpdate = 0;
const long interval = 600000; 

// 🕒 Time
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800; // IST

int getCenterX(String text, int size) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  return (SCREEN_WIDTH - w) / 2;
}

void getLocation() {
  HTTPClient http;
  http.begin("http://ip-api.com/json");
  if (http.GET() == 200) {
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, http.getString());
    lat = doc["lat"];
    lon = doc["lon"];
    city = doc["city"].as<String>();
  }
  http.end();
}

void getWeather() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = "http://api.openweathermap.org/data/2.5/weather?lat=" + String(lat) + 
               "&lon=" + String(lon) + "&appid=" + apiKey + "&units=metric";
  http.begin(url);
  if (http.GET() == 200) {
    DynamicJsonDocument doc(2048);
    deserializeJson(doc, http.getString());
    temp = doc["main"]["temp"];
    weather = doc["weather"][0]["main"].as<String>();
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) for(;;);

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setCursor(20, 30);
  display.print("Connecting...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  configTime(gmtOffset_sec, 0, ntpServer);
  getLocation();
  getWeather();
}

void loop() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return;

  if (millis() - lastUpdate > interval) {
    getWeather();
    lastUpdate = millis();
  }

  char timeStr[12], dateStr[20];
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
  strftime(dateStr, sizeof(dateStr), "%a, %d %b %Y", &timeinfo);

  display.clearDisplay();

  // --- TIME & DATE ---
  display.setTextSize(2);
  display.setCursor(getCenterX(timeStr, 2), 0);
  display.print(timeStr);

  display.setTextSize(1);
  display.setCursor(getCenterX(dateStr, 1), 18);
  display.print(dateStr);

  display.drawFastHLine(0, 29, 128, WHITE);

  // --- DATA SECTIONS ---
  // Location Row
  display.drawBitmap(2, 33, icon_loc, 16, 16, WHITE);
  display.setCursor(22, 37);
  display.print(city);

  // Bottom Row: Temp & Weather
  display.drawBitmap(2, 49, icon_temp, 16, 16, WHITE);
  display.setCursor(22, 53);
  display.print(String(temp, 1) + " C"); // "C" only, no degree symbol to avoid artifacts

  display.drawBitmap(72, 49, icon_weather, 16, 16, WHITE);
  display.setCursor(92, 53);
  display.print(weather);

  display.display();
  delay(1000); 
}