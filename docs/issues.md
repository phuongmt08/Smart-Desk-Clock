# Known Issues Tracking

This document consolidates and tracks all known issues across releases.  
Each item shows its current status:  
- [x] = Fixed in a later version  
- [ ] = Still open  

---

## Touch Module
- [ ] **Key area #2 may still be noisy on some boards.**  
  - *Workaround:* press and hold a finger on one of the module’s OUT1–OUT4 pins to reduce noise.  
  - Status: Open since v1.0.0 → still unresolved in v1.2.0  

---

## OLED Display
- [x] **Artifacts in the top-left; occasional frame overwrite during navigation.**  
  - Fixed in v1.1.0  

- [ ] **Minor OLED artifacts may occur under very fast repeat presses.**  
  - Status: Still open in v1.2.0  

---

## Settings Page
- [x] **Options not rendered correctly.**  
  - Fixed in v1.1.0  

---

## Sensor Display
- [x] **Values not working (placeholders only).**  
  - Fixed in v1.1.0 (Index now shows live sensor data)  

---

## Alarm Function
- [ ] **Alarm in 12-hour mode:** alarms may trigger at the wrong hour when UI is set to 12h.  
  - Root cause: AM/PM conversion not fully synchronized with stored 24h config, especially at 12 AM/PM.  
  - *Workaround:* keep 24h mode until the fix is released.  
  - Status: Open since v1.1.0 → still unresolved in v1.2.0  

- [x] **Countdown vs incoming alarm:** countdown UI desynchronized after Snooze/Dismiss.  
  - Fixed in v1.2.0  

- [ ] **Alarm during mini-game:** if an alarm rings while a mini-game is running, the screen will get stuck on the alarm notification and cannot return to the game afterwards.  
  - Status: New in v1.2.0  

---
