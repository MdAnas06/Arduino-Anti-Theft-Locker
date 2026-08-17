#include <Arduino.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>
#include <EEPROM.h>
#include <avr/wdt.h>
#include <string.h>


// ============================================================
// ANTI-THEFT LOCKER SYSTEM
// Professional student reference implementation
// Target: Arduino UNO / PlatformIO / Wokwi
// ============================================================

namespace Config {
constexpr uint32_t SERIAL_BAUD = 115200;

// Keypad
constexpr byte ROWS = 4;
constexpr byte COLS = 4;
const byte ROW_PINS[ROWS] = {2, 3, 4, 5};
const byte COL_PINS[COLS] = {6, 7, 8, 9};

// Actuators / indicators
constexpr byte SERVO_PIN = 10;
constexpr byte BUZZER_PIN = 11;
constexpr byte RED_LED_PIN = 12;
constexpr byte GREEN_LED_PIN = 13;

// Optional security inputs. Set ENABLE_EXTRA_SENSORS to 1 only after wiring them.
constexpr bool ENABLE_EXTRA_SENSORS = false;
constexpr byte DOOR_SENSOR_PIN = A0;   // LOW = door closed with INPUT_PULLUP
constexpr byte TAMPER_PIN = A1;        // LOW = tamper switch active

// LCD
constexpr uint8_t LCD_ADDRESS = 0x27;
constexpr byte LCD_COLUMNS = 16;
constexpr byte LCD_ROWS = 2;

// Credential policy
constexpr byte PASSWORD_LENGTH = 4;
constexpr char DEFAULT_PASSWORD[] = "4826";
constexpr byte MAX_FAILED_ATTEMPTS = 3;

// Timings
constexpr uint32_t AUTO_LOCK_MS = 10000UL;
constexpr uint32_t ALARM_MS = 5000UL;
constexpr uint32_t LOCKOUT_MS = 15000UL;
constexpr uint32_t ACCESS_MESSAGE_MS = 1200UL;
constexpr uint32_t KEY_BEEP_MS = 35UL;
constexpr uint32_t TAMPER_ALARM_MS = 10000UL;
}

// ---------------- Keypad ----------------
char keypadMap[Config::ROWS][Config::COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

Keypad keypad = Keypad(
    makeKeymap(keypadMap),
    const_cast<byte*>(Config::ROW_PINS),
    const_cast<byte*>(Config::COL_PINS),
    Config::ROWS,
    Config::COLS
);

Servo lockServo;
LiquidCrystal_I2C lcd(Config::LCD_ADDRESS, Config::LCD_COLUMNS, Config::LCD_ROWS);

// ---------------- Persistent credential ----------------
struct CredentialRecord {
    uint16_t magic;
    char password[Config::PASSWORD_LENGTH + 1];
};

constexpr int EEPROM_ADDRESS = 0;
constexpr uint16_t EEPROM_MAGIC = 0x4C4B; // "LK"

// ---------------- System state ----------------
enum class LockerState : uint8_t {
    LOCKED,
    UNLOCKED,
    ALARM,
    LOCKOUT,
    TAMPER_ALARM
};

LockerState state = LockerState::LOCKED;

char enteredPassword[Config::PASSWORD_LENGTH + 1] = {0};
byte enteredLength = 0;
byte failedAttempts = 0;

uint32_t stateStartedAt = 0;
uint32_t messageUntil = 0;

bool lastDoorClosed = true;
bool tamperLatched = false;

// ---------------- Utility ----------------
void logEvent(const __FlashStringHelper* event) {
    Serial.print(F("[EVENT] "));
    Serial.println(event);
}

void clearEntry() {
    memset(enteredPassword, 0, sizeof(enteredPassword));
    enteredLength = 0;
}

void beep(uint16_t frequency, uint16_t duration) {
    tone(Config::BUZZER_PIN, frequency, duration);
}

void setLockedIndicators() {
    digitalWrite(Config::RED_LED_PIN, HIGH);
    digitalWrite(Config::GREEN_LED_PIN, LOW);
}

void setUnlockedIndicators() {
    digitalWrite(Config::RED_LED_PIN, LOW);
    digitalWrite(Config::GREEN_LED_PIN, HIGH);
}

void clearLcdRow(byte row) {
    lcd.setCursor(0, row);
    lcd.print(F("                "));
}

void showScreen(const __FlashStringHelper* line1, const __FlashStringHelper* line2) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

void showEntryScreen() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("ENTER PIN:       "));
    lcd.setCursor(0, 1);
    for (byte i = 0; i < Config::PASSWORD_LENGTH; ++i) {
        if (i < enteredLength) lcd.print('*');
        else lcd.print('_');
    }
    lcd.setCursor(6, 1);
    lcd.print(F("*=CLR #=OK"));
}

// ---------------- EEPROM credential ----------------
void loadOrCreateCredential() {
    CredentialRecord record{};
    EEPROM.get(EEPROM_ADDRESS, record);

    bool valid = record.magic == EEPROM_MAGIC;
    if (valid) {
        valid = true;
        for (byte i = 0; i < Config::PASSWORD_LENGTH; ++i) {
            if (record.password[i] < '0' || record.password[i] > '9') {
                valid = false;
                break;
            }
        }
        if (record.password[Config::PASSWORD_LENGTH] != '\0') valid = false;
    }

    if (!valid) {
        record.magic = EEPROM_MAGIC;
        strncpy(record.password, Config::DEFAULT_PASSWORD, Config::PASSWORD_LENGTH);
        record.password[Config::PASSWORD_LENGTH] = '\0';
        EEPROM.put(EEPROM_ADDRESS, record);
        logEvent(F("Default credential initialized in EEPROM"));
    } else {
        logEvent(F("Credential loaded from EEPROM"));
    }
}

bool verifyPassword(const char* candidate) {
    CredentialRecord record{};
    EEPROM.get(EEPROM_ADDRESS, record);
    return strncmp(candidate, record.password, Config::PASSWORD_LENGTH + 1) == 0;
}

// ---------------- Lock control ----------------
void commandLock() {
    lockServo.write(0);
    setLockedIndicators();
}

void commandUnlock() {
    lockServo.write(90);
    setUnlockedIndicators();
}

void enterLockedState(bool showMessage = true) {
    noTone(Config::BUZZER_PIN);
    commandLock();
    state = LockerState::LOCKED;
    stateStartedAt = millis();
    clearEntry();

    if (showMessage) showScreen(F("LOCKER LOCKED"), F("ENTER PIN"));
    logEvent(F("Locker locked"));
}

void enterUnlockedState() {
    commandUnlock();
    state = LockerState::UNLOCKED;
    stateStartedAt = millis();
    failedAttempts = 0;
    clearEntry();
    showScreen(F("ACCESS GRANTED"), F("OPEN - 10 SEC"));
    beep(1800, 150);
    logEvent(F("Access granted; locker unlocked"));
}

void enterAlarmState() {
    commandLock();
    state = LockerState::ALARM;
    stateStartedAt = millis();
    showScreen(F("SECURITY ALARM"), F("TOO MANY TRIES"));
    tone(Config::BUZZER_PIN, 1800);
    logEvent(F("Failed-attempt alarm activated"));
}

void enterLockoutState() {
    noTone(Config::BUZZER_PIN);
    commandLock();
    state = LockerState::LOCKOUT;
    stateStartedAt = millis();
    showScreen(F("TEMP LOCKOUT"), F("WAIT 15 SEC"));
    logEvent(F("Temporary lockout started"));
}

void enterTamperAlarm() {
    commandLock();
    state = LockerState::TAMPER_ALARM;
    stateStartedAt = millis();
    tamperLatched = true;
    showScreen(F("TAMPER ALARM"), F("SERVICE REQUIRED"));
    tone(Config::BUZZER_PIN, 2200);
    logEvent(F("Tamper alarm activated"));
}

// ---------------- Authentication ----------------
void rejectIncompletePin() {
    showScreen(F("PIN INCOMPLETE"), F("4 DIGITS + #"));
    beep(700, 120);
    messageUntil = millis() + Config::ACCESS_MESSAGE_MS;
}

void rejectPassword() {
    ++failedAttempts;
    clearEntry();

    Serial.print(F("[AUTH] Denied; failed attempts = "));
    Serial.println(failedAttempts);

    if (failedAttempts >= Config::MAX_FAILED_ATTEMPTS) {
        enterAlarmState();
        return;
    }

    showScreen(F("ACCESS DENIED"), F("TRY AGAIN"));
    beep(500, 180);
    messageUntil = millis() + Config::ACCESS_MESSAGE_MS;
}

void submitPassword() {
    if (enteredLength != Config::PASSWORD_LENGTH) {
        rejectIncompletePin();
        return;
    }

    if (verifyPassword(enteredPassword)) {
        enterUnlockedState();
    } else {
        rejectPassword();
    }
}

// ---------------- Keypad handling ----------------
void handleLockedKey(char key) {
    if (key >= '0' && key <= '9') {
        if (enteredLength < Config::PASSWORD_LENGTH) {
            enteredPassword[enteredLength++] = key;
            enteredPassword[enteredLength] = '\0';
            beep(1200, Config::KEY_BEEP_MS);
            showEntryScreen();
        } else {
            beep(400, 80);
        }
        return;
    }

    if (key == '*') {
        clearEntry();
        beep(900, Config::KEY_BEEP_MS);
        showEntryScreen();
        return;
    }

    if (key == '#') {
        submitPassword();
        return;
    }

    // Reserved command keys for future features.
    if (key == 'A' || key == 'B' || key == 'C' || key == 'D') {
        beep(400, 80);
    }
}

void handleUnlockedKey(char key) {
    // Manual immediate lock.
    if (key == '*') {
        enterLockedState();
    }
}

// ---------------- Optional physical security inputs ----------------
void updateExtraSensors() {
    if (!Config::ENABLE_EXTRA_SENSORS || tamperLatched) return;

    bool doorClosed = digitalRead(Config::DOOR_SENSOR_PIN) == LOW;
    bool tamperActive = digitalRead(Config::TAMPER_PIN) == LOW;

    if (tamperActive && state != LockerState::TAMPER_ALARM) {
        enterTamperAlarm();
        return;
    }

    if (state == LockerState::UNLOCKED && !doorClosed && lastDoorClosed) {
        logEvent(F("Door opened"));
    }

    if (state == LockerState::UNLOCKED && doorClosed != lastDoorClosed) {
        logEvent(doorClosed ? F("Door closed") : F("Door open"));
    }

    lastDoorClosed = doorClosed;
}

// ---------------- State timing ----------------
void updateStateMachine() {
    const uint32_t now = millis();

    switch (state) {
        case LockerState::LOCKED:
            if (messageUntil != 0 && now >= messageUntil) {
                messageUntil = 0;
                showEntryScreen();
            }
            break;

        case LockerState::UNLOCKED:
            if (now - stateStartedAt >= Config::AUTO_LOCK_MS) {
                showScreen(F("AUTO LOCKING"), F("SECURING..."));
                delay(250);
                enterLockedState();
            }
            break;

        case LockerState::ALARM:
            if (now - stateStartedAt >= Config::ALARM_MS) {
                enterLockoutState();
            }
            break;

        case LockerState::LOCKOUT:
            if (now - stateStartedAt >= Config::LOCKOUT_MS) {
                failedAttempts = 0;
                enterLockedState();
            }
            break;

        case LockerState::TAMPER_ALARM:
            // Deliberately latched: requires physical/service intervention or reset.
            if (now - stateStartedAt >= Config::TAMPER_ALARM_MS) {
                // Keep the state latched but pulse the buzzer periodically.
                noTone(Config::BUZZER_PIN);
                delay(250);
                tone(Config::BUZZER_PIN, 2200);
                stateStartedAt = now;
            }
            break;
    }
}

// ---------------- Setup ----------------
void setup() {
    Serial.begin(Config::SERIAL_BAUD);

    pinMode(Config::BUZZER_PIN, OUTPUT);
    pinMode(Config::RED_LED_PIN, OUTPUT);
    pinMode(Config::GREEN_LED_PIN, OUTPUT);

    if (Config::ENABLE_EXTRA_SENSORS) {
        pinMode(Config::DOOR_SENSOR_PIN, INPUT_PULLUP);
        pinMode(Config::TAMPER_PIN, INPUT_PULLUP);
    }

    lockServo.attach(Config::SERVO_PIN);
    lcd.init();
    lcd.backlight();

    loadOrCreateCredential();

    // Security-first startup: always drive the physical lock to LOCKED.
    commandLock();
    clearEntry();

    Serial.println();
    Serial.println(F("============================================"));
    Serial.println(F(" ANTI-THEFT LOCKER SYSTEM"));
    Serial.println(F(" Arduino UNO / PlatformIO / Wokwi"));
    Serial.println(F(" Firmware security state: LOCKED"));
    Serial.println(F("============================================"));

    showScreen(F("ANTI-THEFT LOCKER"), F("INITIALIZING..."));
    beep(1000, 60);
    delay(500);
    enterLockedState();

    // Enable watchdog after all initialization is complete.
    wdt_enable(WDTO_2S);
}

// ---------------- Main loop ----------------
void loop() {
    wdt_reset();

    updateExtraSensors();
    updateStateMachine();

    char key = keypad.getKey();
    if (key != NO_KEY) {
        Serial.print(F("[KEYPAD] Key = "));
        Serial.println(key);

        if (state == LockerState::LOCKED) {
            handleLockedKey(key);
        } else if (state == LockerState::UNLOCKED) {
            handleUnlockedKey(key);
        }
    }
}


