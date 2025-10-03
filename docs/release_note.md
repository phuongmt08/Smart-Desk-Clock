# Smart Desk Clock Release Notes

## Version 1.0.0 — 2025-08-28

### New Features
- Support for multiple alarms (up to 8), with snooze and custom tones.
- Countdown timer presets (1 min, 5 min, 30 min) and customizable option.
- Stopwatch with start, pause/resume, and reset functions.
- Improved navigation context handling (home, menu, function, alarm screens).
- Inactivity auto-return to home/menu screens.
- Basic sensor display modes (Temperature/Humidity °C, °F, Dust/AQI placeholders).

### Known Issues
- Settings page: options are not rendered correctly.
- OLED: artifacts in the top-left; occasional frame overwrite during navigation.
- Touch: key area #2 is noisy.
- Sensor display: not working.

## Version 1.1.0 — 2025-08-31

### New Features
- Time edit acceleration: double-click adjusts the active time field by ±10 units (hours/minutes/seconds).
- Alarm flow: after Dismiss or Snooze, the UI returns to the previously visible screen, not Home.
- Index function: live Temperature (°C/°F), Humidity (%RH), PM2.5 (µg/m³), and AQI.

### Improvements
- Display pipeline: partial redraw and busy-gated frame starts to reduce overdraw/flicker.
- UI clarity: clearer incoming-alarm icon; consistent Settings layout.

### Bug Fixes
- Fixed “Save / No Save” logic in Alarm mode.
- Mitigated top-left artifacts and occasional frame overwrite during navigation.
- Fixed Settings page rendering issues.
- Sensor display no longer placeholder; values shown through Index.

### Known Issues
- Touch module: key area #2 can still be noisy on some boards. **Workaround:** press and hold a finger on one of the module’s OUT1–OUT4 pins to reduce noise.
- Minor OLED artifacts may occur under very fast repeat presses.
- Alarm in 12-hour mode: alarms may trigger at the wrong hour when the UI is set to 12h. Root cause: UI conversion (AM/PM) not fully synchronized with stored 24h configuration, with edge cases at 12 AM/PM. **Workaround:** keep 24h mode until the fix lands.
- Countdown vs incoming alarm: when an alarm rings while a countdown is active, the countdown UI can desynchronize (resume with a stale value) and occasionally return to an incorrect state after Snooze/Dismiss. **Workaround:** pause the countdown before expected alarms, or restart the countdown after handling the alarm.

### Upgrade Notes
- No data migration. Flash layout unchanged. No API breaks.

### Roadmap — Next Release
- **History charts (1 h / 6 h / 12 h):** real-time timeline views that append a new data point every 7 minutes 30 seconds.
- **Mini-game: Pong:** menu entry to launch a simple Pong game on SSD1306; runs at fixed FPS, pause/exit via BACK; no background music by default.

## Version 1.2.0 — 2025-09-03

### New Features
- **Mini-game: Pong**
  - Accessible from the main menu, runs on SSD1306 at fixed FPS.  
  - Supports pause/exit via BACK key.  
  - Contact sound effects on paddle and wall collisions.  

### Improvements
- Improved stability when handling simultaneous background events (countdown, alarm, game).  

### Bug Fixes
- **Countdown vs incoming alarm:** fixed an issue where an alarm ringing during an active countdown could desynchronize the countdown (resume with a stale value) or leave it in an incorrect state after Snooze/Dismiss. Countdown now resumes correctly in all cases.  

### Known Issues
- **Touch module:** key area #2 may still be noisy on some boards.  
  - *Workaround:* press and hold a finger on one of the module’s OUT1–OUT4 pins to reduce noise.  
- **Minor OLED artifacts:** may occur under very fast repeat presses.  
- **Alarm in 12-hour mode:** alarms may trigger at the wrong hour when the UI is set to 12h.  
  - Root cause: AM/PM conversion not fully synchronized with stored 24h configuration, especially at 12 AM/PM.  
  - *Workaround:* keep 24h mode until the fix is released.  
- **Alarm during mini-game:** if an alarm rings while a mini-game is running, the screen will get stuck on the alarm notification and cannot return to the game afterwards.  

### Roadmap — Next Release
- **History charts (1 h / 6 h / 12 h):** real-time timeline views that append a new data point every 7 minutes 30 seconds.

### Upgrade Notes
- No flash layout changes.  
- No API breaks.  

## Developer Team
1. Phuong Mai  
2. Chinh Nguyen  
3. Bach Pham  
4. Tai Tran


