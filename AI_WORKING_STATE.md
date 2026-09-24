# AI Working State – SV Malé Display

**Purpose:** Mandatory anchor for every future Copilot/LLM session. Read this file before proposing or making changes.

## Source of truth

1. `project_spec_final.md` is the binding functional and HMI specification.
2. This file records the currently verified implementation state and working rules.
3. Git records the exact code history. Never replace the project with a newly generated project.

## Verified hardware baseline

- Board: Waveshare ESP32-S3-Touch-LCD-7B, 1024×600, touch version.
- Display, RGB output, GT911 touch initialization, LVGL, upload and USB-UART are verified on physical hardware.
- Upload port observed: COM6 via USB TO UART.
- UART slide switch must be set to UART1 for flashing through USB TO UART.
- If required for flashing: hold BOOT, press/release RESET, then release BOOT.
- PlatformIO environment: `waveshare_7b`.
- Known platform line: pioarduino `53.03.11`.
- LVGL version: `9.2.2`.
- `ARDUINO_USB_CDC_ON_BOOT=0` is required for serial logging through USB-UART.

## Critical backlight finding

The Waveshare 7B backlight PWM is active-low.

- PWM value `0` = maximum/bright backlight.
- High PWM values are dim.
- The old implementation incorrectly mapped 100% brightness to PWM 97, making the display appear almost black.
- Hardware verification used:

```cpp
IO_EXTENSION_Output(IO_EXTENSION_IO_2, 1);
IO_EXTENSION_Pwm_Output(0);
```

Do not restore the old mapping without an explicit, tested active-low conversion.

## Git anchors

- `83cf621` – Baseline: Display build successful.
- `84ca149` – Display hardware verified and red screen test successful.

The actual UI-visible state after the red-screen test must receive a new commit before further UI work.

## Current verified runtime sequence

The following stages completed successfully on physical hardware:

1. LCD initialization
2. GT911 touch initialization
3. LVGL initialization
4. Backlight initialization
5. LVGL lock
6. `ui_init()`
7. LVGL unlock
8. UI visible on the panel

LVGL object creation must occur while holding `lvgl_port_lock(-1)`.

## Files that belong to the protected hardware layer

Do not edit these during ordinary UI iterations unless a specific hardware defect is proven:

- `src/rgb_lcd_port.cpp/.h`
- `src/lvgl_port.cpp/.h`
- `src/gt911.cpp/.h`
- `src/touch.cpp/.h`
- `src/i2c.cpp/.h`
- `src/io_extension.cpp/.h`

## UI development contract

For every iteration:

1. Read `project_spec_final.md` and this file.
2. Run `git status`; begin only from a clean working tree.
3. State one visible goal and the exact files to be changed.
4. Change the smallest possible area. Never regenerate the whole project.
5. Build.
6. Upload and test on physical hardware.
7. User decides: accept, revise, or reject.
8. If accepted, commit immediately with a descriptive message.
9. Update this file only when a durable technical fact or design decision changes.
10. If rejected, restore the previous commit instead of layering fixes on a failed experiment.

## Fixed HMI geometry from the specification

- Display: `1024×600`
- Top bar: `x=0, y=0, w=1024, h=56`
- Left navigation: `x=0, y=56, w=144, h=544`
- General content: `x=144, y=56, w=880, h=544`
- HOME main area: `x=144, y=56, w=706, h=544`
- HOME instrument column: `x=850, y=56, w=174, h=544`
- HOME instrument order: SOG, TIEFE, TWS, TWD
- Alarm overlay: full screen `1024×600`

Do not invent alternative global layouts unless the user explicitly changes the specification.

## Known UI issue

- The character `é` in `SV Malé` is not rendered by the currently selected LVGL font.
- Resolve this centrally through a font containing the required UTF-8 glyphs. Do not replace the vessel name with an ASCII approximation as the final solution.

## Next safe actions

1. Commit the present UI-visible state.
2. Correct the active-low brightness conversion in `backlight.cpp` while preserving 0–100 user-facing brightness semantics.
3. Verify brightness at 0%, low, medium and 100% on hardware.
4. Commit the backlight correction.
5. Only then begin UI iterations, starting with the fixed page frame and navigation geometry.

## Prohibited shortcuts

- No new generated project ZIP as a replacement for the repository.
- No unrequested toolchain upgrade.
- No edits to multiple architectural layers in one UI iteration.
- No invented sensor values, pin mappings, alarm priorities or data sources.
- No continuation from a failed experiment without either reverting or explicitly committing a verified repair.
