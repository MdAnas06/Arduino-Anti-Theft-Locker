# Real-Life Hardware Upgrade

## Prototype

Use a small servo. It is simple, safe and suitable for demonstrating the locking mechanism.

## Production-style actuator

Replace the servo with a 12 V cabinet/solenoid lock. Add:

- External regulated power supply
- Logic-level N-channel MOSFET
- Gate resistor
- Gate pull-down resistor
- Flyback diode across the solenoid
- Common ground between controller and driver supply
- Fuse/protection as appropriate for the selected actuator

The MCU controls only the MOSFET gate; it does not source solenoid current.

## Additional security sensors

The firmware already contains reserved pins for:

- Door sensor: A0
- Tamper switch: A1

They are disabled by default. If you decide to physically build these features, set `ENABLE_EXTRA_SENSORS` to `true` in `src/main.cpp` and wire the sensors according to the comments.
