# System Architecture

## Functional architecture

```text
+----------------+
| 4x4 Matrix     |
| Keypad         |
+-------+--------+
        |
        v
+----------------+
| Arduino UNO    |
|                |
| Input scanner  |
| Authentication |
| Security FSM   |
| Timers         |
| EEPROM         |
+--+----+----+---+
   |    |    |
   |    |    +----------> Buzzer
   |    +---------------> LCD I2C
   +--------------------> Servo + LEDs
```

## State model

- LOCKED: accepts PIN input.
- UNLOCKED: servo open; auto-lock timer active.
- ALARM: three failed attempts; audible alarm.
- LOCKOUT: temporary authentication lockout.
- TAMPER_ALARM: reserved for optional physical tamper sensor.

## Security decisions

- Startup always commands the actuator to the locked position.
- Password input is masked.
- Failed attempts are counted only after a complete PIN is submitted.
- Three failures trigger alarm and lockout.
- Successful authentication clears the failure counter.
- EEPROM stores a credential record with a magic value so uninitialized memory is detected.
- Watchdog is enabled after initialization.
