/**********************************************************************************
 * Project: IoT Smart Multimeter & Overload Protection System
 * Author: Samsuden (Sabeer Rahman)
 * Microcontroller: ESP32 DevKit V1 (C-Type)
 * Description: Measures AC Voltage, Current, Power, and sends data to Blynk IoT 
 * while displaying it locally on a 0.96" I2C OLED screen.
 * Includes an automatic Relay Trip mechanism for safety.
 **********************************************************************************/

// Template ID and Device Name from your Blynk Web Dashboard
#define BLYNK_TEMPLATE_ID   "TMPLxxxxxx"
#define BLYNK_TEMPLATE_NAME "Smart Multimeter"
#define BLYNK_AUTH_TOKEN    "Your_Blynk_Auth_Token_Here"

// Include necessary libraries
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <EmonLib.h>
#include <U8g2lib.h>
#include <Wire.h>

// --- PIN DEFINITIONS ---
#define VOLT_SENSOR_PIN  34  // Analog pin for ZMPT101B
#define CURR_SENSOR_PIN  35  // Analog pin for SCT-013 (After conditioning circuit)
#define RELAY_PIN        25  // Digital output to control the 5V Relay
#define GREEN_LED_PIN    18  // System Normal Status LED
#define RED_LED_PIN      19  // System Trip / Danger Alert LED
#define BUZZER_PIN       21  // Audio Alarm Pin

// --- SAFETY THRESHOLDS ---
const float OVER_VOLTAGE_THRESHOLD  = 250.0; // Volts
const float UNDER_VOLTAGE_THRESHOLD = 180.0; // Volts
const float OVER_CURRENT_THRESHOLD  = 15.0;  // Amperes (Adjust based on load)

// --- NETWORK CREDENTIALS ---
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Your_WiFi_Name";
char pass[] = "Your_WiFi_Password";

// --- OBJECT INSTANTIATIONS ---
EnergyMonitor emon; 
BlynkTimer timer;
// Initialize 0.96" OLED Display via I2C (SDA = GPIO 21, SCL = GPIO 22 on ESP32)
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// --- GLOBAL VARIABLES ---
float voltage = 0.0;
float current = 0.0;
float power   = 0.0;
bool isTripped = false;

void setup() {
  // Initialize Serial Monitor for debugging
  Serial.begin(115200);

  // Initialize Pin Modes
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Default Boot State: Relay ON (Power passing), Green LED ON
  digitalWrite(RELAY_PIN, LOW); // Active Low or High depends on your relay module configuration
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize OLED Display
  u8g2.begin();
  showBootScreen();

  // Initialize EmonLib Calibration 
  // Parameters: (Analog Pin, Calibration Factor)
  emon.voltage(VOLT_SENSOR_PIN, 234.26, 1.7);  
  emon.current(CURR_SENSOR_PIN, 30.0);         // 30 for 30A/1V SCT-013-030 model

  // Initialize Blynk connection
  Blynk.begin(auth, ssid, pass);

  // Setup a timer function to read sensors and update outputs every 1.5 seconds
  timer.setInterval(1500L, processEnergyData);
}

void loop() {
  Blynk.run();
  timer.run();
}

// --- CORE PROCESSING FUNCTION ---
void processEnergyData() {
  // 1. Calculate energy parameters using EmonLib
  emon.calcVI(20, 2000); 
  
  voltage = emon.Vrms;
  current = emon.Irms;

  // Small calibration clamp to avoid ghost readings when no load is connected
  if (current < 0.15) current = 0.0; 
  
  power = voltage * current; // Calculate real active power (Watts)

  // 2. Run Safety Protection Circuit Logic
  checkProtectionLogic();

  // 3. Push telemetry data to Blynk App Virtual Pins
  Blynk.virtualWrite(V1, voltage);
  Blynk.virtualWrite(V2, current);
  Blynk.virtualWrite(V3, power);

  // 4. Update the local 0.96" OLED screen interface
  updateOLEDDisplay();

  // 5. Output to Serial Monitor for manual validation
  Serial.print("V: "); Serial.print(voltage); Serial.write('V');
  Serial.print(" | I: "); Serial.print(current); Serial.write('A');
  Serial.print(" | P: "); Serial.print(power); Serial.println("W");
}

// --- PROTECTION & AUTOMATIC TRIP CIRCUIT ---
void checkProtectionLogic() {
  if (voltage > OVER_VOLTAGE_THRESHOLD || voltage < UNDER_VOLTAGE_THRESHOLD || current > OVER_CURRENT_THRESHOLD) {
    // CRITICAL FAULT DETECTED!
    isTripped = true;
    digitalWrite(RELAY_PIN, HIGH);     // Trip Relay (Cut off appliance power)
    digitalWrite(GREEN_LED_PIN, LOW);   // Disable normal status indicator
    digitalWrite(RED_LED_PIN, HIGH);   // Enable red warning light
    
    // Pulse the alarm buzzer
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    
    // Notify the user on their smartphone instantly
    Blynk.logEvent("power_trip_alert", "Emergency! System tripped due to unsafe power conditions.");
  } else {
    // POWER CONDITIONS NORMAL
    if(isTripped) {
       isTripped = false;
       digitalWrite(RELAY_PIN, LOW);      // Re-engage relay power line
       digitalWrite(GREEN_LED_PIN, HIGH); // Re-enable normal indicator
       digitalWrite(RED_LED_PIN, LOW);    // Kill warning indicator
    }
  }
}

// --- UI LOCAL DISPLAYS ---
void updateOLEDDisplay() {
  u8g2.clearBuffer();					
  
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "SMART MULTIMETER");
  u8g2.drawHLine(0, 14, 128);

  if (isTripped) {
    u8g2.setFont(u8g2_font_9x15_tf);
    u8g2.drawStr(15, 38, "!!! TRIPPED !!!");
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(10, 56, "Check Line Conditions");
  } else {
    u8g2.setFont(u8g2_font_7x14_tf);
    
    String vStr = "Voltage: " + String(voltage, 1) + " V";
    u8g2.drawStr(0, 30, vStr.c_str());
    
    String cStr = "Current: " + String(current, 2) + " A";
    u8g2.drawStr(0, 46, cStr.c_str());
    
    String pStr = "Power:   " + String(power, 0) + " W";
    u8g2.drawStr(0, 62, pStr.c_str());
  }
  
  u8g2.sendBuffer();					
}

void showBootScreen() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_9x15_tf);
  u8g2.drawStr(20, 30, "Smart Eco Tech");
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(30, 50, "Initializing...");
  u8g2.sendBuffer();
  delay(2000);
}

