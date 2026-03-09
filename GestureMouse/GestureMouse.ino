/* Gesture Mouse - Control your computer with a glove */
#include <Wire.h>
#include <I2Cdev.h>
#include <MPU6050.h>
#include <BleMouse.h>

// BLE Mouse
BleMouse bleMouse("Gesture Mouse", "Espressif", 100);

// MPU6050
MPU6050 mpu;
int16_t gx, gy, gz;
int vx, vy;

// Flex sensors
const int thumbPin = A0;
const int indexPin = A3;

// Current and previous readings
int currentThumb = 0, prevThumb = 0;
int currentIndex = 0, prevIndex = 0;

// Sensitivity & thresholds
const int sense = 900;
const int buffThumb = 3030;
const int buffIndex = 3380;

// State flags
bool isThumbBent = false;
bool wasThumbBent = false;
bool isIndexBent = false;
bool wasIndexBent = false;
bool isDragging = false;

// Timing
const int controlRate = 20;
unsigned long lastPrint = 0;
const long printInterval = 500;

void setup() {
  Wire.begin();
  mpu.initialize();

  pinMode(thumbPin, INPUT);
  pinMode(indexPin, INPUT);

  bleMouse.begin();
  Serial.begin(115200);
  Serial.println("\nGesture Mouse Ready!");
  Serial.println("Flex sensors: bend to trigger clicks.\n");
}

void loop() {
  // Read all sensors once per loop
  readSensors();
  
  // Process mouse movement (always available)
  moveMouse();
  
  // Process clicks and drag (separate from movement)
  processClicks();
  
  // Print debug info periodically
  if (millis() - lastPrint >= printInterval) {
    printDebug();
    lastPrint = millis();
  }
  
  delay(controlRate);
}

void readSensors() {
  // Read flex sensors
  prevThumb = currentThumb;
  prevIndex = currentIndex;
  currentThumb = analogRead(thumbPin);
  currentIndex = analogRead(indexPin);
  
  // Update button states based on thresholds
  wasThumbBent = isThumbBent;
  wasIndexBent = isIndexBent;
  isThumbBent = (currentThumb > buffThumb);
  isIndexBent = (currentIndex > buffIndex);
  
  // Get gyro data
  mpu.getRotation(&gx, &gy, &gz);
}

void moveMouse() {
  // Calculate movement based on gyro
  vx = -(gx + 470) / sense;
  vy = -(gy + 20) / sense;
  
  // Always allow mouse movement unless we want to implement special modes
  bleMouse.move(vx, vy);
}

void processClicks() {
  // Handle RIGHT CLICK (index finger)
  if (isIndexBent && !wasIndexBent) {  // Rising edge detection
    bleMouse.click(MOUSE_RIGHT);
    Serial.println("[ACTION] INDEX BENT → RIGHT CLICK");
  }
  
  // Handle LEFT CLICK / DRAG (thumb)
  if (isThumbBent && !wasThumbBent) {  // Rising edge: just started bending
    // Start drag mode
    bleMouse.press(MOUSE_LEFT);
    isDragging = true;
    Serial.println("[ACTION] THUMB BENT → LEFT PRESS + DRAG START");
  }
  else if (!isThumbBent && wasThumbBent) {  // Falling edge: just released
    if (isDragging) {
      // End drag mode (this releases the mouse button)
      bleMouse.release(MOUSE_LEFT);
      isDragging = false;
      Serial.println("[ACTION] THUMB RELEASED → DRAG END");
    }
  }
}

void printDebug() {
  Serial.println("=== DEBUG STATUS ===");
  
  Serial.print("Flex Sensors | Thumb: ");
  Serial.print(currentThumb);
  Serial.print(" (threshold ");
  Serial.print(buffThumb);
  Serial.print(") | Index: ");
  Serial.print(currentIndex);
  Serial.print(" (threshold ");
  Serial.print(buffIndex);
  Serial.println(")");

  Serial.print("States | Thumb: ");
  Serial.print(isThumbBent ? "BENT" : "STRAIGHT");
  Serial.print(" | Index: ");
  Serial.print(isIndexBent ? "BENT" : "STRAIGHT");
  Serial.print(" | Drag: ");
  Serial.println(isDragging ? "ACTIVE" : "OFF");

  Serial.println("====================\n");
}