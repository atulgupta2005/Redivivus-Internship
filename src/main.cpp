#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= USER CONFIGURATION =================
const char* ssid = "Wokwi-GUEST";
const char* password = "";
String apiKey = "LQL0FHNVWRWTO5JS";
float RATE_PER_SEC = 5.0;
// ======================================================

// Use default I2C pins for ESP32: SDA=21, SCL=22
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo gateServo;

// Pin Definitions
#define SERVO_PIN 15
#define ENTRY_TRIG 5
#define ENTRY_ECHO 18
#define DISTANCE_THRESHOLD 50
#define READINGS_FOR_FILTER 3

// Slot Configuration
const int NUM_SLOTS = 5;
int trigPins[NUM_SLOTS] = {32, 25, 27, 12, 4};
int echoPins[NUM_SLOTS] = {33, 26, 14, 13, 2};

// Tracking Data
bool isOccupied[NUM_SLOTS] = {false, false, false, false, false};
unsigned long entryTime[NUM_SLOTS] = {0}; 
float slotBill[NUM_SLOTS] = {0};
bool billUploaded[NUM_SLOTS] = {false};
float slotDuration[NUM_SLOTS] = {0};
// Debounce counters to avoid noise (require stable readings)
int occupancyCount[NUM_SLOTS] = {0};
int vacancyCountArr[NUM_SLOTS] = {0};
const int REQUIRED_STABLE = 3; // number of consecutive readings required

// Global tracking
unsigned long lastCloudTime = 0;
unsigned long lastSlotCheckTime = 0;
const unsigned long SLOT_CHECK_INTERVAL = 500;
unsigned long gateOpenTime = 0;
bool gateIsOpen = false;
const unsigned long GATE_OPEN_DURATION = 3000;

// For debugging
unsigned long lastDebugTime = 0;
const unsigned long DEBUG_INTERVAL = 2000;

// Distance Reader with filtering
float readDistance(int trig, int echo) {
  float readings[READINGS_FOR_FILTER];
  
  for(int i=0; i<READINGS_FOR_FILTER; i++) {
    digitalWrite(trig, LOW); 
    delayMicroseconds(2);
    digitalWrite(trig, HIGH); 
    delayMicroseconds(10);
    digitalWrite(trig, LOW);
    
    long duration = pulseIn(echo, HIGH, 23200); // 23200µs = ~400cm max
    if(duration == 0) duration = 23200;
    readings[i] = duration * 0.034 / 2;
    delayMicroseconds(100);
  }
  
  float sum = 0;
  for(int i=0; i<READINGS_FOR_FILTER; i++) sum += readings[i];
  return sum / READINGS_FOR_FILTER;
}

// Gate Control
void handleGate() {
  float entryDist = readDistance(ENTRY_TRIG, ENTRY_ECHO);
  
  Serial.println("Entry Distance: " + String(entryDist) + "cm");
  
  if(entryDist < DISTANCE_THRESHOLD) {
    int vacantCount = 0;
    for(int i=0; i<NUM_SLOTS; i++) {
      if(!isOccupied[i]) vacantCount++;
    }
    
    if(vacantCount > 0 && !gateIsOpen) {
      gateIsOpen = true;
      gateOpenTime = millis();
      gateServo.write(90);
      Serial.println(">> GATE OPENED");
    }
  }
  
  if(gateIsOpen && (millis() - gateOpenTime >= GATE_OPEN_DURATION)) {
    gateIsOpen = false;
    gateServo.write(0);
    Serial.println(">> GATE CLOSED");
  }
}

// Cloud Update: sends per-slot occupancy every call; if a new bill exists
// it also sends slot number, bill amount and duration in fields 7-9.
void updateCloud(int vacantCount, bool sendBill) {
  if(WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "https://api.thingspeak.com/update?api_key=" + apiKey;

    // Fields 1-5: Slot status
    for(int i=0; i<NUM_SLOTS; i++) {
      int status = isOccupied[i] ? 1 : 0;
      url += "&field" + String(i+1) + "=" + String(status);
    }

    // Field 6: Vacant count
    url += "&field6=" + String(vacantCount);

    // If requested, find the first unsent bill and include slot,duration,bill
    if(sendBill) {
      for(int i=0; i<NUM_SLOTS; i++) {
        if(slotBill[i] > 0 && !billUploaded[i]) {
          // Field7: slot number (1-based)
          url += "&field7=" + String(i+1);
          // Field8: bill amount
          url += "&field8=" + String(slotBill[i], 2);
          // Field9: duration seconds
          url += "&field9=" + String(slotDuration[i], 2);
          billUploaded[i] = true;
          Serial.println(">> Cloud will include bill from Slot " + String(i+1) + ": $" + String(slotBill[i],2) + " (" + String(slotDuration[i],2) + "s)");
          break; // send one bill per update
        }
      }
    }

    Serial.println("Sending to cloud...");
    http.begin(url);
    int httpCode = http.GET();
    http.end();
    Serial.println("Cloud update: " + String(httpCode));
  } else {
    Serial.println("WiFi not connected - skipping cloud update");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n========== SMART PARKING SYSTEM ==========");
  Serial.println("Initializing...");

  // Init I2C for LCD
  Wire.begin(21, 22);
  delay(100);
  
  // Init LCD
  Serial.println("Initializing LCD...");
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Parking");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  
  Serial.println("LCD initialized");

  // Init Servo
  Serial.println("Initializing Servo...");
  gateServo.attach(SERVO_PIN);
  gateServo.write(0);
  delay(500);
  Serial.println("Servo initialized");

  // Init WiFi
  Serial.println("Connecting to WiFi...");
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("WiFi:");
  WiFi.begin(ssid, password);
  
  int wifiAttempts = 0;
  while(WiFi.status() != WL_CONNECTED && wifiAttempts < 20) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;
  }
  
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.println("IP: " + WiFi.localIP().toString());
    lcd.print("Connected");
  } else {
    Serial.println("\nWiFi Failed - Continuing offline");
    lcd.print("Offline");
  }

  // Init Sensor Pins
  Serial.println("Initializing sensor pins...");
  pinMode(ENTRY_TRIG, OUTPUT); 
  pinMode(ENTRY_ECHO, INPUT);
  
  for(int i=0; i<NUM_SLOTS; i++) {
    pinMode(trigPins[i], OUTPUT); 
    pinMode(echoPins[i], INPUT);
  }
  
  Serial.println("Setup Complete!");
  delay(1000);
  lcd.clear();
}

void loop() {
  // Handle gate
  handleGate();
  
  // Check slots periodically
  if(millis() - lastSlotCheckTime >= SLOT_CHECK_INTERVAL) {
    lastSlotCheckTime = millis();
    
    int vacantCount = 0;

    for(int i=0; i<NUM_SLOTS; i++) {
      float dist = readDistance(trigPins[i], echoPins[i]);
      bool measuredOccupied = (dist < DISTANCE_THRESHOLD);

      // Debug: print each slot distance
      Serial.println("Slot " + String(i) + " dist: " + String(dist) + " cm -> " + (measuredOccupied?"OCC":"FREE"));

      // Update counters for debounce
      if(measuredOccupied) {
        occupancyCount[i]++;
        vacancyCountArr[i] = 0;
      } else {
        vacancyCountArr[i]++;
        occupancyCount[i] = 0;
      }

      // If we have enough consecutive occupied readings, mark occupied
      if(occupancyCount[i] >= REQUIRED_STABLE && !isOccupied[i]) {
        isOccupied[i] = true;
        entryTime[i] = millis();
        slotBill[i] = 0;
        billUploaded[i] = false;
        Serial.println(">> Slot " + String(i) + " STABLE OCCUPIED");
      }

      // If we have enough consecutive free readings, mark vacant and bill if previously occupied
      if(vacancyCountArr[i] >= REQUIRED_STABLE && isOccupied[i]) {
        isOccupied[i] = false;
        // Only calculate bill if we had a valid entry time
        if(entryTime[i] > 0) {
          unsigned long duration = (millis() - entryTime[i]);
          float durationSeconds = duration / 1000.0;
          slotDuration[i] = durationSeconds;
          slotBill[i] = durationSeconds * RATE_PER_SEC;
          Serial.println(">> Slot " + String(i+1) + " STABLE VACANT - Duration: " + String(durationSeconds) + "s, Bill: $" + String(slotBill[i], 2));
        }
        entryTime[i] = 0; // reset
      }

      if(!isOccupied[i]) vacantCount++;
    }

    // Update LCD
    String slotStatus = "";
    for(int i=0; i<NUM_SLOTS; i++) {
      slotStatus += isOccupied[i] ? "X" : "O";
    }
    
    lcd.setCursor(0, 0);
    lcd.print("S:" + slotStatus);
    
    lcd.setCursor(0, 1);
    if(gateIsOpen) {
      lcd.print("Gate: OPEN");
    } else if(vacantCount == 0) {
      lcd.print("FULL - " + String(vacantCount) + "/" + String(NUM_SLOTS));
    } else {
      lcd.print("Free: " + String(vacantCount) + "/" + String(NUM_SLOTS));
    }

    // Cloud sync every 15s; if there is a new bill, send it as well
    if(millis() - lastCloudTime > 15000) {
      // check for unsent bills
      bool hasUnsentBill = false;
      for(int i=0;i<NUM_SLOTS;i++) if(slotBill[i] > 0 && !billUploaded[i]) { hasUnsentBill = true; break; }
      updateCloud(vacantCount, hasUnsentBill);
      lastCloudTime = millis();
    }
  }
  
  // Debug output every 2s
  if(millis() - lastDebugTime > DEBUG_INTERVAL) {
    lastDebugTime = millis();
    Serial.println("--- System Status ---");
    Serial.println("WiFi: " + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected"));
    Serial.println("Gate: " + String(gateIsOpen ? "OPEN" : "CLOSED"));
    // Print compact slot summary
    String summary = "S:";
    for(int i=0;i<NUM_SLOTS;i++) summary += isOccupied[i] ? 'X' : 'O';
    Serial.println("Slots: " + summary);
  }
  
  delay(50);
}
