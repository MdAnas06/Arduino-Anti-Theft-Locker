# Anti-Theft Locker System

**Embedded access-control system using Arduino UNO, 4x4 keypad authentication, EEPROM credential storage, servo locking, LCD status UI, failed-attempt detection, alarm, lockout and automatic relocking.**

![Platform](https://img.shields.io/badge/platform-Arduino%20UNO-blue)
![Build](https://img.shields.io/badge/build-PlatformIO-orange)
![Simulation](https://img.shields.io/badge/simulation-Wokwi-purple)
![Language](https://img.shields.io/badge/language-Embedded%20C%2FC%2B%2B-green)
[![CI Build](https://img.shields.io/badge/CI%20Build-GitHub%20Actions-success)](https://github.com/features/actions)

---

## 1. Project Overview

This project is a prototype electronic locker/access-control system. A user authenticates through a 4x4 matrix keypad. The Arduino UNO verifies the PIN, controls a servo-based locking mechanism and presents status through a 16x2 I2C LCD, red/green LEDs and a buzzer.

The firmware implements:

- Password masking
- EEPROM-backed credential storage
- Failed-attempt counting
- Three-attempt alarm threshold
- Temporary lockout
- Automatic relocking
- Manual locking
- State-machine control
- Watchdog timer
- Serial security/event logging
- Reserved interfaces for door/tamper sensors

> **Educational security note:** this is a portfolio/academic prototype, not a certified production access-control product.

---

## 2. Functional Flow

```text
User
  |
  v
4x4 Keypad
  |
  v
PIN Buffer
  |
  v
EEPROM Credential
  |
  v
Authentication
  |
  +---- Correct ----> UNLOCKED ----> Auto-lock ----> LOCKED
  |
  +---- Wrong ------> Failed Count
                         |
                         +---- < 3 ----> Retry
                         |
                         +---- = 3 ----> ALARM ----> LOCKOUT ----> LOCKED
```

---

## 3. Hardware

### Core prototype

- Arduino UNO
- 4x4 membrane keypad
- Servo motor
- 16x2 I2C LCD
- Buzzer
- Red LED + 220 ohm resistor
- Green LED + 220 ohm resistor
- Breadboard and jumper wires

### Production-style upgrade

The servo can later be replaced by a 12 V solenoid/cabinet lock driven by a logic-level MOSFET and flyback diode. **Never drive a solenoid directly from an Arduino GPIO.**

---

## 4. Pinout

| Device | Arduino UNO |
|---|---:|
| Keypad R1 | D2 |
| Keypad R2 | D3 |
| Keypad R3 | D4 |
| Keypad R4 | D5 |
| Keypad C1 | D6 |
| Keypad C2 | D7 |
| Keypad C3 | D8 |
| Keypad C4 | D9 |
| Servo signal | D10 |
| Buzzer | D11 |
| Red LED | D12 |
| Green LED | D13 |
| LCD SDA | A4 |
| LCD SCL | A5 |
| LCD VCC | 5V |
| LCD GND | GND |

See [`circuit_diagram/pinout.md`](circuit_diagram/pinout.md).

---

## 5. Firmware Architecture

The canonical firmware is `src/main.cpp`.

### State machine

- `LOCKED`
- `UNLOCKED`
- `ALARM`
- `LOCKOUT`
- `TAMPER_ALARM` (reserved for optional physical tamper hardware)

The controller starts in the locked state and explicitly commands the actuator to the locked position.

---

## 6. Credential

The default demonstration PIN is:

```text
4826
```

Enter:

```text
4826#
```

`*` clears a PIN while locked and immediately locks the locker while unlocked.

The credential is initialized into Arduino UNO EEPROM on first startup and then read from EEPROM. This is stronger than a simple plaintext constant in firmware, but it is still not production-grade secret storage.

**Before a real deployment, replace the credential-management design with a secure provisioning/update mechanism.**

---

## 7. Security Behavior

### Correct PIN

- Servo unlocks
- Green LED turns on
- Access-granted message appears
- Failed-attempt counter resets
- Automatic lock timer starts

### Wrong PIN

- Failed-attempt counter increments
- Red LED remains active
- Access-denied message appears

### Three wrong PINs

- Locker remains locked
- Alarm activates
- System enters temporary lockout after the alarm interval

### Power/reset

The firmware always commands the servo to the locked position during startup.

--- 

## 8. Project Structure

```text
Anti-Theft-Locker-Embedded-System/
├── src/                         # Canonical PlatformIO firmware
├── include/                     # Reserved for project headers
├── lib/                         # Reserved for project-local libraries
├── arduino_code/                # Arduino IDE compatibility entry point
├── simulation/                  # Wokwi diagram/configuration
├── circuit_diagram/             # Electrical documentation
├── outputs/                     # Test results and captured logs
├── screenshots/                 # Visual evidence
├── reports/                     # College/project report
├── docs/                        # Architecture and engineering notes
├── .github/workflows/           # CI automation placeholder
├── platformio.ini               # PlatformIO environments
├── .gitignore
└── README.md
```

---

## 9. Development Environment

### Required

- VS Code
- PlatformIO
- Wokwi for VS Code extension
- Git

### Optional physical build

- Arduino IDE
- Arduino UNO
- Prototype hardware listed above

---

## 10. PlatformIO Build

From the repository root:

```bash
pio run -e uno
```

For the Wokwi firmware:

```bash
pio run -e uno_wokwi
```

Serial monitor:

```bash
pio device monitor -b 115200
```

> If `pio` is not recognized, open a VS Code terminal after installing PlatformIO, or use the PlatformIO IDE extension's Build/Monitor actions.

---

## 11. Wokwi in VS Code

1. Install the **Wokwi for VS Code** extension.
2. Open this repository in VS Code.
3. Build the `uno_wokwi` environment.
4. Open `simulation/diagram.json` with the Wokwi tooling.
5. Start the simulation.
6. Open the serial monitor at 115200 baud.
7. Enter `4826#`.
8. Verify the servo moves to the unlock position.
9. Wait approximately 10 seconds and verify auto-lock.
10. Enter a wrong PIN three times and verify the alarm/lockout sequence.

The simulation configuration is in `simulation/wokwi.toml`.

---

## 12. Expected LCD Messages

| Condition | Display |
|---|---|
| Startup | ANTI-THEFT LOCKER / INITIALIZING... |
| Locked | LOCKER LOCKED / ENTER PIN |
| Entry | ENTER PIN / **** |
| Granted | ACCESS GRANTED / OPEN - 10 SEC |
| Denied | ACCESS DENIED / TRY AGAIN |
| Alarm | SECURITY ALARM / TOO MANY TRIES |
| Lockout | TEMP LOCKOUT / WAIT 15 SEC |
| Auto-lock | AUTO LOCKING / SECURING... |

---

## 13. Serial Log

The firmware logs engineering/security events at 115200 baud, for example:

```text
[EVENT] Credential loaded from EEPROM
[EVENT] Locker locked
[KEYPAD] Key = 4
[KEYPAD] Key = 8
[KEYPAD] Key = 2
[KEYPAD] Key = 6
[KEYPAD] Key = #
[EVENT] Access granted; locker unlocked
[EVENT] Locker locked
```

---

## 14. Testing

The complete verification matrix is in [`docs/testing.md`](docs/testing.md).

Do not mark a test PASS until you personally execute it. Record the evidence in [`outputs/test_results.md`](outputs/test_results.md).

---

## 15. Real Hardware

### Servo prototype

Use the pinout above. Power the servo from an appropriate 5 V supply and share ground with the Arduino.

### Solenoid upgrade

Use:

```text
Arduino GPIO -> MOSFET gate
External supply -> Solenoid
Common GND
Flyback diode across solenoid
```

The Arduino must not supply the solenoid's operating current.

---

## 16. Optional Door/Tamper Sensors

The firmware reserves:

- A0: door sensor
- A1: tamper switch

They are disabled by default so the base simulation remains simple.

If you build them physically:

1. Wire the sensors using the comments in `src/main.cpp`.
2. Set `ENABLE_EXTRA_SENSORS` to `true`.
3. Rebuild and test.

---

## 17. Industry Relevance

The architecture demonstrates the core concepts behind:

- Hotel safes
- Office lockers
- Bank/secure cabinets
- Warehouse access systems
- Industrial storage cabinets
- Home access-control prototypes

A production product would need stronger credential protection, secure provisioning, tamper-resistant hardware, power-failure behavior, EMC validation, formal testing and applicable regulatory/certification work.

---

## 18. Git Workflow

```bash
git init
git add .
git commit -m "Initial project structure"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/Anti-Theft-Locker-Embedded-System.git
git push -u origin main
```

Recommended incremental commits:

```text
Initial project structure
Add keypad authentication firmware
Add EEPROM credential storage
Add servo lock control
Add LCD and status indicators
Add failed-attempt security logic
Add alarm and lockout state
Add Wokwi simulation
Add verification test plan
Complete engineering documentation
```

---

## 19. Evidence Checklist

Capture these after you run the project:

- [ ] VS Code project structure
- [ ] Successful PlatformIO build
- [ ] Complete Wokwi circuit
- [ ] LCD enter-PIN screen
- [ ] Masked PIN
- [ ] Correct PIN/access granted
- [ ] Servo unlocked
- [ ] Auto-lock
- [ ] Wrong PIN
- [ ] Third failed attempt
- [ ] Alarm
- [ ] Lockout
- [ ] Serial event log
- [ ] GitHub repository
- [ ] README preview

See [`screenshots/README.md`](screenshots/README.md).

---

## 20. Student Information — Fill These Blanks

**Name:** ______________________________

**Roll Number:** ________________________

**Branch:** _____________________________

**College:** ____________________________

**Academic Year:** ______________________

**Faculty/Mentor:** ______________________

**GitHub Username:** ____________________

**Repository URL:** ______________________

**Submission Date:** ____________________

---

## 21. Future Roadmap

### V1.0 — Current

- PIN
- EEPROM
- Keypad
- LCD
- Servo
- Alarm
- Lockout
- Auto-lock
- Watchdog
- Wokwi

### V2.0

- Door sensor
- Tamper switch
- Solenoid lock
- Better power architecture
- Credential-management interface

### V3.0

- ESP32
- RFID
- Fingerprint
- RTC
- Local event log

### V4.0

- Wi-Fi
- Mobile/cloud alerts
- Remote monitoring
- Multi-user access
- Secure firmware update strategy

---

## 22. Learning Outcomes

This project provides hands-on practice with:

- Embedded C/C++
- GPIO
- Matrix keypad scanning
- I2C
- PWM/servo control
- EEPROM
- Watchdog timers
- Finite-state-machine design
- Security logic
- Actuator interfacing
- Virtual hardware simulation
- PlatformIO
- Git/GitHub
- Verification and documentation

---

## Author

**Student:** ______________________________

**Course:** Embedded Systems

**Project:** Anti-Theft Locker System

---

## License

Educational/portfolio project. Adapt licensing terms before redistributing or commercializing the firmware.
