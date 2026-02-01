// CONFIGURATION PARAMETERS 
// 'true' for White Line (on Black).
// 'false' for Black Line (on White).
bool FOLLOW_WHITE_LINE = true;

// Set the speed of the robot (0 - 255). This is the BASE speed for cornering.
int MOTOR_SPEED = 165;

// CONTROL VARIABLES 
// Timer to track when the last turn happened: to trigger the sprint mode.
unsigned long last_time;
// memory: to keep track of what turn was last
unsigned long last_turn_time = 0; 

int lcnt = 0;
int rcnt = 0;
int turn_difference = 5; 

// LIBRARIES 
#include <Arduino.h>
#include <MeMCore.h>
#include <Wire.h>
#include <SoftwareSerial.h>

MeLEDMatrix ledMx(1);
MeDCMotor rightMotor(9);
MeDCMotor leftMotor(10);
MeLineFollower lineFinder(2);

// memory variable to store the last direction: -1 (Left) or 1 (Right)
int lastLineDirection = 0; 
int weight_decay = 0;   // 0 = Sharp Turn, 1 = Smoother/Faster Turn

// FUNCTION PROTOTYPES
void setMotors(int leftSpeed, int rightSpeed);
void recoverLine();
void moveWhiteLineLogic(int state);
void moveBlackLineLogic(int state);
void check_difference();

void setup() {
  last_time = millis();
  Serial.begin(9600);
  ledMx.setBrightness(6);
  ledMx.setColorIndex(1);
  ledMx.showNum(0);
  // Safety: Wait for button press
  while (analogRead(A7) > 10) { }
  delay(1000);
}

void loop() {
  int sensorState = lineFinder.readSensors();
  check_difference(); // Decide speed based on time/counts

  if (FOLLOW_WHITE_LINE) {
    moveWhiteLineLogic(sensorState);
  } else {
    moveBlackLineLogic(sensorState);
  }
}

// Logic for WHITE LINE (White Line on Black) 
// 3: Centered (Both White) | 2: Line Right | 1: Line Left | 0: Lost (Both Black)

void moveWhiteLineLogic(int state) {
  // using float for calculation to prevent innerSpeed from being capped to ~0.
  // weight_decay is used to managing sharp or gentle turns.
  float innerFactor = 0.40 + (0.35 * weight_decay); // 40% (sharp) up to 75% (smooth)
  float outerFactor = 1.30 - (0.20 * weight_decay); // 130% (sharp) down to 110% (smooth)

  int innerSpeed = (int)(MOTOR_SPEED * innerFactor);
  int outerSpeed = (int)(MOTOR_SPEED * outerFactor);

  switch (state) {
    case 3: // CENTERED
      setMotors(MOTOR_SPEED, MOTOR_SPEED);
      break;

    case 1: // LINE LEFT (Turn state)
      setMotors(innerSpeed, outerSpeed);
      lastLineDirection = -1; // remember Left turn
      lcnt++;
      last_turn_time = millis(); // for Spring logic
      break;

    case 2: // LINE RIGHT (Turn state)
      setMotors(outerSpeed, innerSpeed);
      lastLineDirection = 1; // remember Right turn
      rcnt++;
      last_turn_time = millis(); // for Spring logic
      break;

    case 0: // LOST
      recoverLine();
      break;
  }
}

// Logic for BLACK LINE (Black Line on White) (this one is untested, didn't have the lines, but
// it should work just as the White Line)
// 0: Centered (Both Black) | 1: Line Right | 2: Line Left | 3: Lost (Both White)

void moveBlackLineLogic(int state) {
  // same as White Line for consistency
  float innerFactor = 0.40 + (0.35 * weight_decay);
  float outerFactor = 1.30 - (0.20 * weight_decay);

  int innerSpeed = (int)(MOTOR_SPEED * innerFactor);
  int outerSpeed = (int)(MOTOR_SPEED * outerFactor);

  switch (state) {
    case 0: // CENTERED
      setMotors(MOTOR_SPEED, MOTOR_SPEED);
      break;

    case 2: // LINE LEFT (Turn state)
      setMotors(innerSpeed, outerSpeed);
      lastLineDirection = -1; // remember Left turn
      lcnt++;
      last_turn_time = millis(); // for Spring logic
      break;

    case 1: // LINE RIGHT (Turn state)
      setMotors(outerSpeed, innerSpeed);
      lastLineDirection = 1; // remember Right turn
      rcnt++;
      last_turn_time = millis(); // for Spring logic
      break;

    case 3: // LOST (Both White)
      recoverLine();
      break;
  }
}

// SHARED RECOVERY LOGIC (Spin Turn) 
void recoverLine() {
  // aggressive spin turn speed to quickly find the line
  const int RECOVERY_SPEED = 190; 
  
  if (lastLineDirection == -1) {
    // last seen Left -> Spin Left
    setMotors(-RECOVERY_SPEED, RECOVERY_SPEED); 
  }
  else if (lastLineDirection == 1) {
    // last seen Right -> Spin Right
    setMotors(RECOVERY_SPEED, -RECOVERY_SPEED); 
  }
  else {
    // no memory -> Reverse slowly to search (seldom used)
    setMotors(-MOTOR_SPEED / 2, -MOTOR_SPEED / 2);
  }
}

// MOTOR CONTROL, general purpose function 
void setMotors(int leftSpeed, int rightSpeed) {
  // Safety constraint
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);
  
  leftMotor.run(leftSpeed);
  rightMotor.run(-rightSpeed); 
}

// Sprint logic
void check_difference(){
  unsigned long now_time = millis();
  
  // time threshold for "straight line confidence" (e.g., 300ms without a turn)
  const unsigned long STRAIGHT_TIME_THRESHOLD = 300; 

  // check for straight line confidence based on time since last turn
  // this works as the "last_time" is reset at every turn, of any kind
  if (now_time - last_turn_time > STRAIGHT_TIME_THRESHOLD) {
    // no turn (State 1 or 2) recently : sprint
    weight_decay = 1;   // Use smoother turn factors, to keep a straight line for as long as possible
    MOTOR_SPEED = 230;  // speed increase: the SPRINT
    ledMx.showNum(1);   // visual debug line: shows 1 for active SPRINT mode
  } else {
    // turned recently : cornering speed
    weight_decay = 0;   // sharp turn factors, no weight_decay
    MOTOR_SPEED = 150;  // base speed to manage turns
    ledMx.showNum(2);   // visual debug line: shows 2 for inactive SPRINT mode
  }

  // remnand of older code, still useful for general diagnostics
  if(now_time - last_time > 1500){
    last_time = now_time;
    rcnt = 0;
    lcnt = 0;
    ledMx.showNum(4); 
  }
}
