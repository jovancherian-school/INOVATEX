// ESP32 + L298N two-motor drive test
// Sequence:
// 1. Forward for 5 seconds
// 2. Backward for 5 seconds
// 3. Pivot left for 2 seconds
// 4. Pivot right for 2 seconds
// 5. Stop
//
// The program runs once after reset and then stays stopped.

// L298N connections from circuit_diagram.txt
const int ENA = 27;  // Left motor enable
const int IN1 = 25;  // Left motor direction 1
const int IN2 = 26;  // Left motor direction 2

const int ENB = 14;  // Right motor enable
const int IN3 = 32;  // Right motor direction 1
const int IN4 = 33;  // Right motor direction 2

bool testComplete = false;

void stopMotors() {
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void driveForward() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void driveBackward() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void pivotLeft() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void pivotRight() {
  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void setup() {
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();
  delay(1000);  // One-second safety delay before movement
}

void loop() {
  if (testComplete) {
    stopMotors();
    return;
  }

  driveForward();
  delay(5000);
  stopMotors();
  delay(500);

  driveBackward();
  delay(5000);
  stopMotors();
  delay(500);

  pivotLeft();
  delay(2000);
  stopMotors();
  delay(500);

  pivotRight();
  delay(2000);
  stopMotors();

  testComplete = true;
}
