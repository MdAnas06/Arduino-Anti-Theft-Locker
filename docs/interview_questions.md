# Interview Preparation

## 1. Explain your project.

This is an embedded electronic access-control system. An Arduino UNO reads a 4x4 keypad, verifies a four-digit PIN against an EEPROM-backed credential, drives a servo lock, shows state on an I2C LCD, and activates an alarm after three failed authentication attempts. The firmware uses a state machine for LOCKED, UNLOCKED, ALARM and LOCKOUT behavior and automatically relocks after a timeout. I also implemented the project using PlatformIO and prepared a Wokwi simulation so the complete behavior can be tested without physical hardware.

## 2. Why Arduino UNO?

It has enough GPIO for the prototype, I2C for the LCD, PWM for the servo and EEPROM for persistent local credential storage.

## 3. How does the keypad work?

It is a 4x4 row/column matrix. Eight GPIO lines are scanned to determine the pressed key.

## 4. Why a state machine?

Security behavior has discrete operating states. A state machine makes transitions explicit and reduces tangled conditional logic.

## 5. Why EEPROM?

It preserves the credential across reset/power cycles. The current design uses it as a local educational credential store, not as a production secret vault.

## 6. Why not drive a solenoid directly from GPIO?

A solenoid needs much more current and produces inductive transients. A MOSFET driver, external supply and flyback diode are required.

## 7. Why use millis()/timed state handling?

It allows time-based functions such as auto-lock and lockout without making the entire firmware sleep for long periods.

## 8. What happens after three wrong attempts?

The system enters ALARM, keeps the locker locked, sounds the buzzer and then transitions into temporary LOCKOUT.

## 9. How does the system fail after reset?

Startup explicitly commands the lock actuator to the locked position before accepting authentication.

## 10. How would you make it production-ready?

I would improve credential security, secure provisioning, tamper resistance, actuator power design, power-fail handling, event logging, firmware-update security, testing, EMC validation and certification as required by the product environment.
