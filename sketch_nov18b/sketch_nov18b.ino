// --- CONFIGURATION PARAMETERS ---
// Change this to 'true' if following a White line on Black background.
// Change to 'false' if following a Black line on White background.
bool FOLLOW_WHITE_LINE = true;

// Set the speed of the robot (0 - 255).
// 150 is a safe starting speed; increase it as you get more confident.
int MOTOR_SPEED = 150;

// --- LIBRARIES & OBJECTS ---
#include <Arduino.h>
#include <MeMCore.h>
#include <Wire.h>
#include <SoftwareSerial.h> // [cite: 34-38]

// Declaring the motor fields based on your provided wiring
MeDCMotor rightMotor(9); // Right Motor in Slot 9
MeDCMotor leftMotor(10); // Left Motor in Slot 10

// Declaring the Line Follower Sensor
// IMPORTANT: Check which port your sensor is plugged into (Ports 1, 2, 3, or 4).
// I have set it to Port 2 by default. Change the number below if yours is different.
MeLineFollower lineFinder(2); // [cite: 112]

void setup() {
  // Initialize Serial Monitor for debugging sensor values
  Serial.begin(9600);

  // SAFETY: Wait for the on-board button to be pressed before starting.
  // The button is on Analog Pin A7. Values < 10 mean it is pressed.
  while (analogRead(A7) > 10) {
    // Do nothing, just wait.
  }

  // Brief delay to get your hand out of the way
  // delay(1000);
}

void loop() {
  // Read the sensor value (returns 0, 1, 2, or 3)
  int sensorState = lineFinder.readSensors(); //

  // Send sensor value to computer (Tools -> Serial Monitor) for debugging
  Serial.print("Sensor State: ");
  Serial.println(sensorState);

  // LOGIC CONTROLLER
  if (FOLLOW_WHITE_LINE) {
    // Mode: White Line on Black Background
    moveWhiteLineLogic(sensorState);
  } else {
    // Mode: Black Line on White Background
    // moveBlackLineLogic(sensorState);
  }
}

// --- MOVEMENT FUNCTIONS ---

// Logic for Black Line (Standard)
// SENSOR VALUES:
// 0: Both Black (On Line)
// 1: Left Black, Right White (Drifting Right)
// 2: Left White, Right Black (Drifting Left)
// 3: Both White (Lost Line)
// void moveBlackLineLogic(int state) {
//   switch (state) {
//     case 0: // On the line (Both Black) -> Go Forward
//       moveForward();
//       break;
//     case 1: // Left is on line, Right is off -> Turn Left
//       turnLeft();
//       break;
//     case 2: // Right is on line, Left is off -> Turn Right
//       turnRight();
//       break;
//     case 3: // Both White (Line lost) -> Stop or Go Forward
//       // Usually, if you lose the line, stop to avoid errors.
//       stopMoving();
//       break;
//   }
// }

// Logic for White Line (Inverted)
// SENSOR VALUES:
// 0: Both Black (Lost Line)
// 1: Left Black, Right White (Drifting Left)
// 2: Left White, Right Black (Drifting Right)
// 3: Both White (On Line)
int lastLineDirection = 0;
void moveWhiteLineLogic(int state) {
  // [cite_start]// SENSOR VALUES for White Line on Black Background[cite: 115]:
  // 3: Both White (Centered)
  // 2: Left White (Line is Left)
  // 1: Right White (Line is Right)
  // 0: Both Black (Lost Line)

  int innerSpeed = MOTOR_SPEED * 0.15;
  int outerSpeed = MOTOR_SPEED * 1.75; 

  switch (state) {
    case 3: // CENTERED (Both White)
      setMotors(MOTOR_SPEED, MOTOR_SPEED);
      break;

    case 1: // LINE IS LEFT (Left White, Right Black)
      setMotors(innerSpeed, outerSpeed);
      lastLineDirection = -1; // Remember: The line was on the Left
      break;

    case 2: // LINE IS RIGHT (Left Black, Right White)
      setMotors(outerSpeed, innerSpeed);
      lastLineDirection = 1; // Remember: The line was on the Right
      break;

    case 0: // LINE LOST (Both Black)
      // Instead of stopping, we consult our memory:
      if (lastLineDirection == -1) {
        // We last saw the line on the Left, so we probably overshot a Left turn.
        // Keep turning Left to find it again.
        setMotors(innerSpeed, outerSpeed);
      }
      else if (lastLineDirection == 1) {
        // We last saw the line on the Right.
        // Keep turning Right.
        setMotors(outerSpeed, innerSpeed);
      }
      else {
        // No memory yet (start of run), or very confused.
        // Go forward blindly or stop.
        setMotors(MOTOR_SPEED, MOTOR_SPEED);
      }
      break;
  }
}

// --- MOTOR HELPERS ---
// Note: Based on your setup, Right Motor needs negative value to go forward,
// and Left Motor needs positive value to go forward.

void moveForward() {
  leftMotor.run(MOTOR_SPEED);
  rightMotor.run(-MOTOR_SPEED);
}

void turnLeft() {
  // To turn left: Left motor reverses, Right motor goes forward (Spin Turn)
  leftMotor.run(-MOTOR_SPEED);
  rightMotor.run(-MOTOR_SPEED);
}

void turnRight() {
  // To turn right: Left motor goes forward, Right motor reverses (Spin Turn)
  // Since right motor normally needs negative to go forward,
  // we give it positive to reverse.
  leftMotor.run(MOTOR_SPEED);
  rightMotor.run(MOTOR_SPEED);
}


void setMotors(int leftSpeed, int rightSpeed) {
  // Constrain speeds to prevent errors
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);
  
  leftMotor.run(leftSpeed);
  rightMotor.run(-rightSpeed); 
}