# Verification Test Plan

| ID | Test | Procedure | Expected result |
|---|---|---|---|
| T01 | Startup | Power/reset system | Servo goes locked; LCD asks for PIN |
| T02 | Correct PIN | Enter 4826# | Access granted; servo unlocks; green LED on |
| T03 | Wrong PIN | Enter 1111# | Access denied; failure count increments |
| T04 | Three failures | Submit wrong PIN three times | Alarm activates |
| T05 | Lockout | Wait after alarm | Temporary lockout blocks keypad authentication |
| T06 | Recovery | Wait for lockout expiry | System returns to locked state |
| T07 | Clear | Enter digits then * | Entry buffer clears |
| T08 | Incomplete | Enter 12# | PIN incomplete message |
| T09 | Auto-lock | Unlock and wait 10 s | Servo returns to locked position |
| T10 | Manual lock | Unlock then press * | Immediate lock |
| T11 | Rapid input | Type PIN rapidly | Exactly four digits captured |
| T12 | Power restart | Reset while unlocked | Startup returns to locked state |
| T13 | LCD | Exercise all states | Messages are visible and readable |
| T14 | Serial log | Run all security paths | Events appear at 115200 baud |
