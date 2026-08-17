# Industry-Oriented Design Notes

This repository deliberately separates functional requirements from hardware-specific details.

## What makes the design stronger than a basic Arduino demo?

1. Explicit state machine.
2. Security-first locked startup state.
3. Persistent credential record in EEPROM.
4. Failed-attempt threshold and lockout.
5. Automatic relocking.
6. Watchdog timer.
7. Structured serial event logging.
8. Optional physical tamper/door sensor interface.
9. Wokwi simulation path.
10. PlatformIO build configuration.
11. Test plan and reproducible folder structure.

## Production gaps

This remains an educational prototype. A production access-control device would additionally require secure credential storage, stronger authentication, protected firmware/update mechanisms, enclosure/tamper design, power-fail analysis, actuator safety analysis, EMC considerations, formal verification/testing, and appropriate certification for its target environment.
