// TaskM1.cpp
#include <Arduino_LSM6DS3.h>
#define triggerPin 10
#define echoPin 11
#define ledPin  12
#define motionInterruptPin 2

// TWO EXTRA DIGITAL INTERRUPTS
#define interruptPin1 3
#define interruptPin2 4

// State variables
volatile bool motionDetected = false; 
volatile bool buttonPressed = false;    // Flag for motion button
volatile bool interruptEvent1 = false;
volatile bool interruptEvent2 = false;
bool objectIsClose = false;

// LED timing (non-blocking)
bool ledState = false;
unsigned long ledOnTime = 0;
const unsigned long ledDuration = 1000;

// Button debounce
unsigned long lastButtonTime = 0;
const unsigned long debounceDelay = 50;

void setup() {
  Serial.begin(9600);
  
  // Setup pins
  pinMode(triggerPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);

  // Initialize IMU
  if (!IMU.begin()) {
    Serial.println("IMU FAILED!!");
    while(1);
  } else {
    Serial.println("IMU STARTED");
  }

  // Motion button interrupt
  pinMode(motionInterruptPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(motionInterruptPin), onMotionInterrupt, FALLING);

  // Two extra digital interrupts
  pinMode(interruptPin1, INPUT_PULLUP);
  pinMode(interruptPin2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(interruptPin1), onInterrupt1, FALLING);
  attachInterrupt(digitalPinToInterrupt(interruptPin2), onInterrupt2, FALLING);

  Serial.println("Setup Complete: Interrupts Enabled");
}

void loop() {
  checkLSM6DS3();       // Check motion from IMU
  checkUltrasonic();    // Update object proximity

  // Handle motion button flag with debounce
  if (buttonPressed && millis() - lastButtonTime > debounceDelay) {
    Serial.println("BUTTON PRESSED INTERRUPT");
    motionDetected = true;
    lastButtonTime = millis();
    buttonPressed = false;
  }

  // Check motion + object condition to turn LED on
  if (motionDetected && objectIsClose) {
    ledState = true;
    ledOnTime = millis();
    motionDetected = false;
    Serial.println("RED LED TURNED ON (motion + object)");
  }

  // Handle non-blocking LED timing
  if (ledState && millis() - ledOnTime >= ledDuration) {
    digitalWrite(ledPin, LOW);
    ledState = false;
  } else if (ledState) {
    digitalWrite(ledPin, HIGH);
  }

  // Handle extra digital interrupts
  if (interruptEvent1) {
    Serial.println("Interrupt Pin 3 Triggered");
    ledState = true;
    ledOnTime = millis();
    interruptEvent1 = false;
  }

  if (interruptEvent2) {
    Serial.println("Interrupt Pin 4 Triggered");
    ledState = true;
    ledOnTime = millis();
    interruptEvent2 = false;
  }

  delay(50); // Small loop delay
}

// ACCELERATION CHECK
void checkLSM6DS3() {
  float x, y, z;
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    float magnitude = sqrt(x*x + y*y + z*z);
    Serial.print("Accel Magnitude: ");
    Serial.println(magnitude);
    if (magnitude > 2.0) {
      motionDetected = true;
    }
  }
}

// ULTRASONIC SENSOR CHECK
void checkUltrasonic() {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  if(duration == 0){
    Serial.println("No echo detected");
    objectIsClose = false;
    return;
  }

  float distance = duration * 0.034 / 2;
  Serial.print("Distance: ");
  Serial.println(distance);
  objectIsClose = (distance < 10.0);
}

// MOTION BUTTON INTERRUPT
void onMotionInterrupt() {
  buttonPressed = true;
}

// EXTRA INTERRUPTS
void onInterrupt1() {
  interruptEvent1 = true;
}

void onInterrupt2() {
  interruptEvent2 = true;
}
