#include <Arduino.h>
#include "WiFi.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Network details
const char* ssid = "SKY3CGXS";
const char* password = "bZcXQJDtV4L3";

// Database connection details
const char* SUPABASE_URL = "https://vjlhycdsvohlsmahkxds.supabase.co/rest/v1/sensor-data";
const char* SUPABASE_KEY = "sb_publishable_-R076AxbfZOf5HIO9QfP2w_eGB7kGlZ";

// Sun position API connection details
const char* APIVERVE_KEY = "apv_0c4ff5dc-cbb9-49d6-85cb-03cea789fbfb";

// INA219 current/voltage sensors
Adafruit_INA219 battery_monitor(0x40);
Adafruit_INA219 panel_monitor(0x41);

// Servo motor pins
static const int x_axis_servo_pin = D10;
static const int y_axis_servo_pin = D9;

// Create servos
Servo x_axis_servo;
Servo y_axis_servo;

// Web clients
WiFiClientSecure client;
HTTPClient http;

// OLED screen dimensions (pixels)
#define WIRE Wire
Adafruit_SSD1306 display = Adafruit_SSD1306(128, 64, &WIRE);

// Define struct to store sun position
struct t_position {
  float altitudeDegrees;
  float azimuthDegrees;
};

// Function to send sensor data to database
void sendData(float battery_voltage, float battery_current, float battery_power, float panel_voltage, float panel_current, float panel_power) {

  http.begin(client, SUPABASE_URL);

  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", SUPABASE_KEY);
  http.addHeader("Authorization", String("Bearer ") + SUPABASE_KEY);
  http.addHeader("Prefer", "return=minimal");

  // Create JSON payload
  String jsonPayload = "{";
  jsonPayload += "\"battery_voltage\":" + String(battery_voltage, 2) + ",";
  jsonPayload += "\"battery_current\":" + String(battery_current, 2) + ",";
  jsonPayload += "\"battery_power\":" + String(battery_power, 2) + ",";
  jsonPayload += "\"panel_voltage\":" + String(panel_voltage, 2) + ",";
  jsonPayload += "\"panel_current\":" + String(panel_current, 2) + ",";
  jsonPayload += "\"panel_power\":" + String(panel_power, 2);
  jsonPayload += "}";

  Serial.println(jsonPayload);

  int httpResponseCode = http.POST(jsonPayload);

  if (httpResponseCode > 0) {
    Serial.print("HTTP Response: ");
    Serial.println(httpResponseCode);
    String response = http.getString();
    Serial.println(response);
  } else {
    Serial.print("HTTP Error: ");
    Serial.println(http.errorToString(httpResponseCode));
  }

  http.end();

}

t_position getSunPosition() {

  t_position position;

  float lat = 53.9;
  float lon = -2.4;

  String url = "https://api.apiverve.com/v1/sunposition";
  url += "?lat=" + String(lat, 6);
  url += "&lon=" + String(lon, 6);

  http.begin(client, url);

  http.addHeader("x-api-key", APIVERVE_KEY);

  int httpResponseCode = http.GET();

  if (httpResponseCode > 0) {
    String response = http.getString();
    JsonDocument doc;
    deserializeJson(doc, response);
    position.altitudeDegrees = float(doc["data"]["sun"]["altitudeDegrees"]);
    position.azimuthDegrees = float(doc["data"]["sun"]["azimuthDegrees"]);
    return position;
    
  } else {
    return position;
  }

  http.end();

}

void setPanelPosition(t_position sunPosition) {

  // Get altitude & azimuth
  float alt = sunPosition.altitudeDegrees;
  float az = sunPosition.azimuthDegrees;

  // Set servo positions
  if (az > -90 && az < 90) {
    x_axis_servo.write(map(az, -90, 90, 180, 0));
    y_axis_servo.write(180-alt);
  } else {
    y_axis_servo.write(alt);
    if (az <= -90) {
      x_axis_servo.write(map(az, -90, -180, 0, 90));
    } else {
      x_axis_servo.write(map(az, 90, 180, 180, 90));
    }
  }
}

void setup() {

  Serial.begin(9600);
  // put your setup code here, to run once:
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  client.setInsecure();

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }

  Serial.println(WiFi.localIP());

  // Initialise INA219s
  if (! panel_monitor.begin()) {
    Serial.println("Failed to find INA219 chip (solar panel)");
    while (1) { delay(10); }
  }

  if (! battery_monitor.begin()) {
    Serial.println("Failed to find INA219 chip (battery)");
    while (1) { delay(10); }
  }

  // Initialise servos
  x_axis_servo.attach(x_axis_servo_pin);
  y_axis_servo.attach(y_axis_servo_pin);

  // Start OLED display
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C); // Address 0x3C for 128x32
  display.display();
  delay(2000); 
  display.clearDisplay();

  Serial.println("OLED successfully configured.");

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);


}

void loop() {

  // Get sun position
  t_position sunPosition;// = getSunPosition();

  // Set panel position
  setPanelPosition(sunPosition);

  // Take panel measurements
  float panel_voltage = panel_monitor.getBusVoltage_V();
  float panel_current = panel_monitor.getCurrent_mA();
  float panel_power = panel_monitor.getPower_mW();

  Serial.println(panel_power);

  // Display panel voltage/current on OLED display (for testing)
  String voltage_display = "Voltage (V): ";
  voltage_display += String(panel_voltage, 2);

  String current_display = "Current (mA): ";
  current_display += String(panel_current, 2);

  display.clearDisplay();




  display.setCursor(0,0);
  display.print(voltage_display);
  display.setCursor(0, 32);
  display.print(current_display);
  display.display();


  // Take battery measurements
  float battery_voltage = battery_monitor.getBusVoltage_V();
  float battery_current = battery_monitor.getCurrent_mA();
  float battery_power = battery_monitor.getPower_mW();

  //y_axis_servo.write(0);
  //delay(2000);
  //y_axis_servo.write(90);
  //delay(2000);
  //y_axis_servo.write(180);

  //sendData(battery_voltage, battery_current, battery_power, panel_voltage, panel_current, panel_power);

  delay(50);


}
