# Wokwi + PlatformIO Simulation

## VS Code workflow

1. Install the Wokwi for VS Code extension.
2. Open the repository root in VS Code.
3. Build the simulation firmware:

```bash
pio run -e uno_wokwi
```

4. Open `simulation/diagram.json` in the Wokwi simulator.
5. Use the Wokwi VS Code simulation controls to start the simulation.
6. Open the Serial Monitor at 115200 baud.

## Credentials

The demonstration credential is initialized as `4826` in EEPROM.

Enter:

```text
4826#
```

`*` clears an entry while locked and manually locks the locker while unlocked.

## Expected states

- Startup: `LOCKER LOCKED / ENTER PIN`
- Correct PIN: `ACCESS GRANTED / OPEN - 10 SEC`
- Wrong PIN: `ACCESS DENIED / TRY AGAIN`
- Third wrong PIN: `SECURITY ALARM / TOO MANY TRIES`
- Alarm timeout: `TEMP LOCKOUT / WAIT 15 SEC`
- Lockout timeout: return to locked state
