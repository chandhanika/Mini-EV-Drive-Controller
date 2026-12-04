# Mini EV Drive Controller

An Arduino Uno-based Mini Electric Vehicle (EV) Drive Controller developed as part of the ECE305 experiment.

## Project Overview

This project implements a basic electric vehicle drive-control system using an Arduino Uno, an L298N motor driver, and a potentiometer-based accelerator input.

The controller supports forward, reverse, and neutral operation, multiple driving modes, PWM-based motor speed control, and different braking mechanisms.

## Features

- **Accelerator Control:** A potentiometer connected to A0 controls motor power.
- **Gear Selection:** Drive (D), Neutral (N), and Reverse (R).
- **Three Driving Modes:**
  - ECO – Maximum PWM: 150
  - NORMAL – Maximum PWM: 210
  - SPORT – Maximum PWM: 255
- **Smooth Acceleration:** Motor power increases gradually according to the selected mode.
- **One-Pedal Braking:** Releasing the accelerator applies braking when enabled.
- **Hard Braking:** Serial command `X` activates hard braking until the accelerator is released.
- **Physical Brake Switch:** A switch connected to D4 applies braking while pressed.
- **Safety Interlocks:** The system starts in Neutral, requires accelerator release before selecting Drive or Reverse, and limits reverse PWM to 150.

## Hardware Components

- Arduino Uno
- L298N dual H-bridge motor driver
- DC motors
- Potentiometer
- Physical brake switch
- Jumper wires
- Motor power supply

## Pin Connections

| Arduino Pin | Connection |
|---|---|
| D5 | L298N ENA |
| D8 | L298N IN1 |
| D9 | L298N IN2 |
| D6 | L298N ENB |
| D10 | L298N IN3 |
| D11 | L298N IN4 |
| A0 | Potentiometer wiper |
| D4 | Physical brake switch |
| GND | Common ground |

The potentiometer's remaining terminals connect to 5V and GND. The brake switch connects D4 to GND and uses the Arduino's internal pull-up resistor.

**Power connection note:** Use a suitable motor power supply for the L298N motor supply input. Connect the Arduino and motor-driver grounds together. Verify the L298N board's regulator and jumper configuration before connecting power. Do not assume the Arduino VIN pin should be connected directly to the L298N's +12V terminal.

## Serial Monitor Controls

Set the Serial Monitor baud rate to **115200**.

| Command | Function |
|---|---|
| D | Select Drive |
| N | Select Neutral |
| R | Select Reverse |
| 1 | Select ECO mode |
| 2 | Select NORMAL mode |
| 3 | Select SPORT mode |
| B | Toggle one-pedal braking |
| X | Activate hard braking |

## Working Principle

1. The potentiometer provides an analog accelerator input to the Arduino.
2. The Arduino reads the pedal value using `analogRead()`.
3. The selected driving mode determines the maximum PWM and acceleration step.
4. The controller calculates the target motor power.
5. PWM signals are sent to the L298N motor driver through ENA and ENB.
6. The direction-control pins determine forward or reverse rotation.
7. Braking conditions override normal motor operation.
8. Vehicle status is displayed periodically through the Serial Monitor.

## Software

- Arduino IDE
- Embedded C/C++ using the Arduino framework
- PWM motor control
- Analog input reading
- Digital input reading
- Serial communication

## Repository Structure

```text
Mini-EV-Drive-Controller/
├── Mini_EV_Controller.ino
└── README.md
```

## Project Scope

This is an experimental mini EV drive-control prototype intended to demonstrate basic motor control, accelerator input processing, driving modes, and braking logic. It is not a road-ready electric vehicle controller or a certified automotive safety system.
