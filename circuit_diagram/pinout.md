# Hardware Pinout

| Function | Arduino UNO | Notes |
|---|---:|---|
| Keypad R1 | D2 | Row 1 |
| Keypad R2 | D3 | Row 2 |
| Keypad R3 | D4 | Row 3 |
| Keypad R4 | D5 | Row 4 |
| Keypad C1 | D6 | Column 1 |
| Keypad C2 | D7 | Column 2 |
| Keypad C3 | D8 | Column 3 |
| Keypad C4 | D9 | Column 4 |
| Servo signal | D10 | PWM control |
| Buzzer | D11 | Tone output |
| Red LED | D12 | 220 Ω series resistor |
| Green LED | D13 | 220 Ω series resistor |
| LCD SDA | A4 | I²C |
| LCD SCL | A5 | I²C |
| LCD VCC | 5V | Supply |
| LCD GND | GND | Common ground |
| Servo V+ | External 5V recommended | Do not overload MCU supply |
| Servo GND | Common GND | Must share ground |

## Production actuator upgrade

For a solenoid, use an external supply and a logic-level MOSFET driver with a flyback diode. Never drive a solenoid directly from an Arduino GPIO.
