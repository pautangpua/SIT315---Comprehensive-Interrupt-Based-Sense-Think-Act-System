// TaskM1.cpp
#include <Arduino_LSM6DS3.h>
#define triggerPin 9
#define echoPin 8
#define ledPin  11

// ATTACH INTERRUPT VARIABLES (BUTTON)
#define motionInterruptPin 2
volatile bool motionDetected = false;
bool objectIsClose = false; 

// FOR PCI HANDLING
#define pciPin1 8 // PCINT0
#define pciPin2 9 // PCINT1
volatile bool pciEvent1 = false;
volatile bool pciEvent2 = false; 


void setup() {
  Serial.begin(9600);
  pinMode(triggerPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(pciPin1, INPUT_PULLUP);
  pinMode(pciPin2, INPUT_PULLUP);

  // PIN CHANGE INTERRUPT FOR PORTB - D8 D9
  PCICR |= (1 << PCIE0);     // Enable interrupt for PCINT0 group (PORTB) | PINTS 8-13
  PCMSK0 |= (1 << PCINT0);   // Enable interrupt for PCINT0 (pin D8) | ANALOG PINS A0 - A5
  PCMSK0 |= (1 << PCINT1);   // Enable interrupt for PCINT1 (pin D9) | PINS 0 - 7

  // ADD CORESSPONDING ISR FOR PCI
  ISR(PCINT0_vect) {
    if (digitalRead(pciPin1) == LOW) {
      pciEvent1 = true;
    }
    if (digitalRead(pciPin2) == LOW) {
      pciEvent2 = true;
    }
  }

  // INITIALIZE IMU
  if (!IMU.begin()) {
    Serial.println("IMU FAILED!!");
    while(1);
  } else {
    Serial.println("IMU STARTED");
  }

  // SETUP MOTION INTERRUPT
  pinMode(motionInterruptPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(motionInterruptPin), onMotionInterrupt, FALLING);
}

void loop() {
  checkLSM6DS3();       // MOTION DETECT
  checkUltrasonic();    // UPDATE OBJECT IS CLOSE


  // CHECK CONDITION (GROUPED LOGGIC HANDLING)
  if (motionDetected && objectIsClose) {
    digitalWrite(ledPin, HIGH);
    delay(1000);
    digitalWrite(ledPin, LOW);
    motionDetected = false;
  }


  //HANDLE PCU FLAGS
  if (pciEvent1) {
    Serial.println("PCI Pin D8 Triggered");
    digitalWrite(ledPin, HIGH);
    delay(500);
    digitalWrite(ledPin, LOW);
    pciEvent1 = false;
  }

  if (pciEvent2) {
    Serial.println("PCI Pin D9 Triggered");
    for (int i = 0; i < 3; i++) {
      digitalWrite(ledPin, HIGH);
      delay(200);
      digitalWrite(ledPin, LOW);
      delay(200);
    }
    pciEvent2 = false;
  }

  delay(100); // LOW DELAY FOR FASTER CHECK
}


// ACCELERATOR CHECKER
void checkLSM6DS3() {
  float x, y, z;
  if (IMU.accelerationAvailable()) {
    IMU.readAcceleration(x, y, z);
    float magnitude = sqrt(x * x + y * y + z * z);

    // PRINT THE ACCELERATION MAGNITUDE 
    Serial.print("Accel Magnitude: ");
    Serial.println(magnitude); 
    if (magnitude > 2.0) { //THINK
      motionDetected = true; //ACT
    }
  }
}


// CHECK DISTANCE 
void checkUltrasonic() {
  digitalWrite(triggerPin, LOW);
  delayMicroseconds(2);
  digitalWrite(triggerPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(triggerPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  float distance = duration * 0.034 / 2;

  // PRINT DISTANCE 
  Serial.print("Distance: ");
  Serial.println(distance);  

  objectIsClose = (distance < 10.0);
}

// BUTTON TO ONLY CHECK DISTANCE WITHOUT MOTION
void onMotionInterrupt() {
  motionDetected = true;
}

