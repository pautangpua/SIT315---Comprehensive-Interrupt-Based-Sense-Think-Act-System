
#include <Arduino_LSM6DS3.h>

#define triggerPin 10  
#define echoPin 11       
#define redLedPin 12    
#define blueLedPin 13   
#define motionButtonPin 2
#define secondButtonPin 3

// State variables
volatile bool motionDetected = false;          
volatile bool secondButtonPressed = false;     
bool objectIsClose = false;                  
unsigned long previousMillis = 0;
const long blueLedInterval = 1000;           

void setup() {
  Serial.begin(9600);

  pinMode(triggerPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(redLedPin, OUTPUT);
  pinMode(blueLedPin, OUTPUT);

  // INITIALISE LSM6DS3 IMU
  if (!IMU.begin()) {
    Serial.println("IMU FAILED!!");
    while (1);
  } else {
    Serial.println("IMU STARTED");
  }

  // SETUP MOTION BUTTON INTERRUPT
  pinMode(motionButtonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(motionButtonPin), onMotionButton, FALLING);

  // SETUP SECOND BUTTON INTERRUPT
  pinMode(secondButtonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(secondButtonPin), onSecondButton, FALLING);
}

void loop() {
  checkLSM6DS3();       // UPDATE motionDetected using IMU
  checkUltrasonic();    // UPDATE objectIsClose


  // CHECK RED LED CONDITION
  if (motionDetected && objectIsClose) {
    Serial.println("RED LED IS ON");
    digitalWrite(redLedPin, HIGH);
    delay(500);
    digitalWrite(redLedPin, LOW);
    motionDetected = false; // RESET AFTER CONDITION
  }

  // CHECK SECOND BUTTON CONDITION
  if (secondButtonPressed) {
    Serial.println("Second button pressed! Action triggered.");
    secondButtonPressed = false;
    // TOGGLE RED LED - I CAN CHANGE THIS TO OTHERS AS WELL
    digitalWrite(redLedPin, !digitalRead(redLedPin));
  }

  // TIMER BASED USING MILLIS FOR BLUE LED BLINK
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= blueLedInterval) {
    previousMillis = currentMillis;
    digitalWrite(blueLedPin, !digitalRead(blueLedPin)); // TOGGLE BLUE LED
  }

  delay(50); // SHORT DELAY
}



// IMU MOTION DETECTION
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

// ULTRASONIC DISTNCE CHECK
void checkUltrasonic() {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  float distance = duration * 0.034 / 2;
  Serial.print("Distance: ");
  Serial.println(distance);

  objectIsClose = (distance < 10.0);
}

// MOTION BUTTON ISR
void onMotionButton() {
  motionDetected = true;
  Serial.println("Motion button pressed interrupt!");
}

// SECOND BUTTON ISR
void onSecondButton() {
  secondButtonPressed = true;
  Serial.println("Second button pressed interrupt!");
}
