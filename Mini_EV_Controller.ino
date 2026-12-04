/*
  Mini EV Drive Controller (ECE305 project)
  -------------------------------------------
  Features:
    1. Accelerator pedal - potentiometer on A0 sets motor power (PWM)
    2. Gear selector - D = Drive, N = Neutral, R = Reverse
    3. Drive modes - 1 = Eco, 2 = Normal, 3 = Sport
                             (each mode has a different top power and acceleration)
    4. Smooth acceleration - power rises step by step instead of jumping
    5. One-pedal braking - release the pedal and the wheels brake
                             (B turns it ON/OFF so you can compare with coasting)
    5b. Hard brake (X) - brakes at once, even from full speed with the pedal pressed;
                             stays on until you turn the pedal back to zero
    5c. Brake switch - switch on D4: brakes while it is pressed/closed and overrides
                             the accelerator (like a real brake pedal). Release it and the
                             car smoothly speeds up again. Works fine if no switch is fitted.
    6. Safety interlocks - starts in Neutral, gear change only with the pedal
                             released, reverse speed is limited

  Controls: type a letter or number in the Serial Monitor (115200 baud) and press Enter.

  Wiring (same as before):
    D5 -> ENA, D8 -> IN1, D9 -> IN2, D10 -> IN3, D11 -> IN4, D6 -> ENB
    Arduino GND -> L298N GND, Arduino VIN -> L298N +12V
    Potentiometer: single leg -> A0, other two legs -> 5V and GND
    Brake switch: one side -> D4, other side -> GND (no resistor needed)
*/

// ----- Pins -----
#define ENA 5
#define IN1 8
#define IN2 9
#define ENB 6
#define IN3 10
#define IN4 11
#define PEDAL A0
#define BRAKE_SW 4

// ----- Settings you can change -----
const int START_PWM = 90; // lowest power that makes the motors turn (use 120 if you changed it before)
const int PEDAL_DEADZONE = 50; // pedal reading below this counts as "released"
const int REVERSE_LIMIT = 150; // top power in reverse (about 60%)

// ----- Current state of the vehicle -----
char gear = 'N'; // start in Neutral for safety
int mode = 2; // 1 = Eco, 2 = Normal, 3 = Sport
bool onePedal = true; // one-pedal braking is ON at start
bool hardBrake = false; // set by typing X
int power = 0; // motor power right now (PWM 0-255)
int printTimer = 0;

// ----- Drive mode settings -----
int modeTopPower() {
  if (mode == 1) return 150; // Eco: about 60% top power
  if (mode == 2) return 210; // Normal: about 80% top power
  return 255; // Sport: full power
}

int modeRampStep() { // how much power may rise every 20 ms
  if (mode == 1) return 1; // Eco: gentle acceleration
  if (mode == 2) return 3; // Normal: medium acceleration
  return 10; // Sport: quick acceleration
}

const char* modeName() {
  if (mode == 1) return "ECO";
  if (mode == 2) return "NORMAL";
  return "SPORT";
}

// ----- Motor actions -----
// If one side spun backwards in your earlier test and you swapped HIGH/LOW
// for it, make the same swap here in BOTH setForward() and setReverse().
void setForward() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void setReverse() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
}

void coast() { // motors switched off: wheels spin down on their own
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void brake() { // both motor wires joined together: the motor's own voltage stops it quickly
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH);
  analogWrite(ENA, 255);
  analogWrite(ENB, 255);
}

// ----- Keyboard commands from the Serial Monitor -----
void readCommands() {
  while (Serial.available() > 0) {
    char c = toupper(Serial.read());

    if (c == '1' || c == '2' || c == '3') {
      mode = c - '0';
      Serial.print(">> Mode changed to ");
      Serial.println(modeName());
    }
    else if (c == 'B') {
      onePedal = !onePedal;
      Serial.print(">> One-pedal braking ");
      Serial.println(onePedal ? "ON" : "OFF");
    }
    else if (c == 'X') {
      hardBrake = true;
      Serial.println(">> HARD BRAKE! (turn the pedal to zero to release)");
    }
    else if (c == 'N') {
      gear = 'N';
      Serial.println(">> Gear: N (Neutral)");
    }
    else if (c == 'D' || c == 'R') {
      if (analogRead(PEDAL) > PEDAL_DEADZONE) {
        Serial.println(">> REFUSED: release the pedal before changing gear");
      } else {
        gear = c;
        Serial.print(">> Gear: ");
        Serial.println(gear == 'D' ? "D (Drive)" : "R (Reverse)");
      }
    }
    // anything else (such as the Enter key) is ignored
  }
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(BRAKE_SW, INPUT_PULLUP); // reads HIGH normally, LOW when the switch connects it to GND
  coast();

  Serial.begin(115200);
  Serial.println("=== Mini EV Drive Controller ===");
  Serial.println("Gears: D = Drive, N = Neutral, R = Reverse");
  Serial.println("Modes: 1 = Eco, 2 = Normal, 3 = Sport");
  Serial.println("B = one-pedal braking ON/OFF");
  Serial.println("X = hard brake (turn the pedal to zero to release it)");
  Serial.println("Brake switch on D4 = brake while pressed");
  Serial.println("Starting in N. Release the pedal, then type D to drive.");
}

void loop() {
  readCommands();

  // 1. Read the accelerator pedal
  int pedal = analogRead(PEDAL); // 0 to 1023

  // The hard brake stays on until the driver turns the pedal back to zero
  if (hardBrake && pedal <= PEDAL_DEADZONE) hardBrake = false;

  // Brake switch: pressed/closed = LOW = brake
  bool brakePedal = (digitalRead(BRAKE_SW) == LOW);

  // 2. Work out how much power the driver is asking for
  int topPower = modeTopPower();
  if (gear == 'R') topPower = min(topPower, REVERSE_LIMIT);

  int target = 0;
  if (gear != 'N' && !hardBrake && !brakePedal && pedal > PEDAL_DEADZONE) {
    target = map(pedal, PEDAL_DEADZONE, 1023, START_PWM, topPower);
  }

  // 3. Smooth acceleration: power rises step by step; lifting off takes effect at once
  if (target > power) {
    if (power < START_PWM) power = START_PWM; // go straight to "just moving"
    power = min(power + modeRampStep(), target);
  } else {
    power = target;
  }

  // 4. Send it to the motors
  if (hardBrake || brakePedal) {
    brake();
  } else if (gear == 'N') {
    coast();
  } else if (power == 0) {
    if (onePedal) brake();
    else coast();
  } else {
    analogWrite(ENA, power);
    analogWrite(ENB, power);
    if (gear == 'D') setForward();
    else setReverse();
  }

  // 5. Dashboard in the Serial Monitor, every 200 ms
  printTimer++;
  if (printTimer >= 10) {
    printTimer = 0;
    Serial.print("Gear: "); Serial.print(gear);
    Serial.print(" | Mode: "); Serial.print(modeName());
    Serial.print(" | Pedal: "); Serial.print(pedal * 100L / 1023); Serial.print("%");
    Serial.print(" | Motor power: "); Serial.print(power * 100L / 255); Serial.print("%");
    Serial.print(" | One-pedal brake: "); Serial.print(onePedal ? "ON" : "OFF");
    Serial.print(brakePedal ? " | BRAKE SWITCH" : "");
    Serial.println(hardBrake ? " | HARD BRAKE" : "");
  }

  delay(20);
}