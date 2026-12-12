# Gesture-Controlled Assistive Device

This is Embedded C firmware for the **LPC1768 (ARM Cortex-M3)**. An **MPU-6050** sensor worn on the hand detects five simple hand movements. Each movement switches a light or a fan, or raises an emergency alert. Feedback appears on a 16x2 LCD and eight LEDs, and the buzzer beeps.

All the source is plain C, with no C++ and no Arduino libraries. The project builds in **Keil µVision** and is flashed with **Flash Magic**, as described in the synopsis.

---

## Gestures (Table 1)

| Gesture | Detection (MPU-6050) | Action |
|---|---|---|
| Tilt hand right | Roll > +40° held for 500 ms | Light ON |
| Tilt hand left | Roll < −40° held for 500 ms | Light OFF |
| Tilt hand forward | Pitch > +40° held for 500 ms | Fan ON |
| Tilt hand backward | Pitch < −40° held for 500 ms | Fan OFF |
| Rapid shake | \|a\| > 2 g, three peaks within 1 s | Emergency alert: buzzer, blinking LEDs, LCD message |
| Hand flat (neutral) | Pitch and roll within ±15° | No action; ready for the next gesture |

* The hand must return to flat before the next tilt is accepted, so one movement gives exactly one command.
* **Push button:** a press locks or unlocks gesture control. During an emergency, a press cancels the alert.

---

## Connections (Table 2)

| Device | Device pin | LPC1768 pin | Function |
|---|---|---|---|
| MPU-6050 | SDA | P0.19 | SDA1 (I2C1) |
| MPU-6050 | SCL | P0.20 | SCL1 (I2C1) |
| MPU-6050 | VCC / GND | 3.3 V / GND | Power |
| 16x2 LCD | D4 – D7 | P0.23 – P0.26 | GPIO output (4-bit data) |
| 16x2 LCD | RS / EN | P0.27 / P0.28 | GPIO output (R/W to GND) |
| Status LEDs (8) | Anodes | P0.4 – P0.11 | GPIO output |
| Relay module (light) | IN1 | P2.2 | GPIO output |
| Relay module (fan) | IN2 | P2.4 | GPIO output |
| Buzzer (via BC547) | Base through 1 kΩ | P2.3 | GPIO output |
| Push button | One side (other side to GND) | P2.12 | EINT2, falling edge |

**LED meanings**

| LED | Pin | Meaning |
|---|---|---|
| 1 | P0.4 | Light is ON |
| 2 | P0.5 | Fan is ON |
| 3 | P0.6 | Gesture control enabled (off = locked) |
| 4 | P0.7 | Hand flat, ready for a gesture |
| 5 – 8 | P0.8 – P0.11 | Last gesture: right / left / forward / backward |
| All | — | Blinking = emergency |

---

## Folder structure

```
Gesture_Controlled_Assistive_Device/
├── inc/                  header files
│   ├── config.h          ALL pins, thresholds and timings (edit here)
│   ├── accel_types.h     raw accelerometer sample type
│   ├── gesture.h         gesture recogniser interface
│   └── ...               one header per driver
├── src/                  source files  ← add these to Keil
│   ├── main.c            start-up, calibration, main loop, commands
│   ├── gesture.c         moving average, pitch/roll, hold time, shake
│   ├── mpu6050.c         MPU-6050 driver
│   ├── i2c.c             I2C1 master (polled)
│   ├── lcd.c             16x2 LCD, 4-bit mode
│   ├── leds.c            8 status LEDs
│   ├── relay.c           2-channel relay (light, fan)
│   ├── buzzer.c          buzzer
│   ├── button.c          push button on EINT2 with debounce
│   ├── timer.c           Timer0 20 ms interrupt
│   └── delay.c           Timer1 µs / ms delays
├── test/test_gesture.c   PC test of the gesture logic (no board needed)
├── gcc/                  OPTIONAL files for building without Keil
└── Makefile              OPTIONAL GCC build + tests
```

---

## Build in Keil µVision 5

1. **Project → New µVision Project.** Save it inside this folder, then select the device **NXP → LPC1768**.
   If LPC1768 is not listed, install **Keil::LPC1700_DFP** from the Pack Installer first.
2. In **Manage Run-Time Environment**, tick **CMSIS → CORE** and **Device → Startup**, then click OK.
   This adds Keil's `startup_LPC17xx.s` and `system_LPC17xx.c`, which set the clock to 100 MHz.
3. Right-click **Source Group 1 → Add Existing Files**, and add **every `.c` file in `src/`**.
   *Do not* add the files in `gcc/` or `test/`.
4. **Options for Target** (Alt+F7):
   * **Target:** Xtal = 12.0 MHz. Ticking *Use MicroLIB* is optional.
   * **C/C++:** Include Paths → add `.\inc`.
   * **Output:** tick **Create HEX File**.
5. **Build** (F7). The build should finish with 0 errors and 0 warnings. The code is about 13 KB, well under the 32 KB limit of the free Keil edition.

*µVision 4:* answer **Yes** when it offers to copy the startup file. Then add `system_LPC17xx.c` from `Keil\ARM\Startup\NXP\LPC17xx\`.

The code is C90-compatible, so it builds with ARM Compiler 5 and with ARM Compiler 6.

## Flash with Flash Magic

1. Connect the board's UART0 or USB-serial port and put the board in ISP mode. On most boards, you hold ISP (P2.10 LOW) and press RESET.
2. Set **Flash Magic** as follows:
   * Device **LPC1768**, COM port, baud rate 9600 to 115200.
   * Interface **None (ISP)**, oscillator **12 MHz**.
   * Tick **Erase blocks used by Hex File**.
3. Select the `.hex` file from Keil's `Objects` folder, then click **Start**. Reset the board in RUN mode.

---

## Using the device

1. The LCD shows `Gesture Assist / Starting...`.
2. If the sensor is not detected, the LCD shows `MPU6050 missing / Check SDA/SCL` and keeps retrying every second.
3. **Calibration:** when the LCD shows `Hold hand flat`, keep your hand in its natural flat position for about 3 seconds. That position becomes the neutral reference, so it does not need to be perfectly level.
4. Two beeps mean the device is ready. The LCD shows the last gesture on row 1 and `Lgt:OFF  Fan:OFF` on row 2.
5. Tilt and hold the hand for half a second, then bring it back flat. Each command gives a short beep.
6. To raise the emergency alert, shake the hand hard three times within a second. The buzzer then sounds continuously, all LEDs blink and the LCD shows `** EMERGENCY **`. Press the button to cancel the alert.

---

## Settings (`inc/config.h`)

| Setting | Default | Change it when... |
|---|---|---|
| `TILT_ON_DEG` / `NEUTRAL_DEG` | 40° / 15° | Gestures are too hard or too easy to trigger |
| `GESTURE_HOLD_MS` | 500 ms | You want faster or slower response |
| `SHAKE_G`, `SHAKE_PEAKS`, `SHAKE_WINDOW_MS` | 2 g, 3, 1000 ms | The emergency is too sensitive or too hard to trigger |
| `MOUNT_ROLL_SIGN` / `MOUNT_PITCH_SIGN` | +1 | Right/left or forward/backward come out swapped. Set the sign to −1. |
| `RELAY_ACTIVE_LOW` | 1 | Your relay module switches ON with a HIGH input. Set it to 0. |
| `LED_ACTIVE_LOW` | 0 | The LEDs on your board light when the pin is LOW |
| `EMERGENCY_WHEN_LOCKED` | 0 | The shake alert should still work while gestures are locked. Set it to 1. |

---

## Hardware notes and troubleshooting

* **LCD shows nothing on a bare board:** P0.27 and P0.28 are open-drain pins on the LPC1768, so they can only pull LOW. Add 4.7 kΩ to 10 kΩ pull-up resistors on RS and EN. Lab boards that already wire the LCD to these pins include the pull-ups.
* **MPU-6050 not found:** check SDA→P0.19, SCL→P0.20 and power at 3.3 V. The AD0 pin must be LOW or unconnected, which gives address 0x68.
* **Relays click the wrong way:** change `RELAY_ACTIVE_LOW`.
* **Fan:** the 12 V fan supply goes only through the relay contacts. Keep it separate from the 5 V logic supply.
* **Ground:** the board, sensor, relay module and buzzer must share a common ground.
* **Mains bulb:** if the light is a mains lamp, use an enclosed relay module and insulated terminals. Never work on the wiring while it is plugged in.

---

## How the code works

```
Timer0 interrupt (every 20 ms) ── sets a "sample due" flag
          │
main loop ├─ read 6 accelerometer bytes (0x3B–0x40) over I2C1
          ├─ gesture_update():
          │     moving average of 8 samples
          │     roll  = atan2(ay, az)
          │     pitch = atan2(−ax, √(ay² + az²))   (relative to the calibrated flat hand)
          │     |a|   = √(x² + y² + z²)              (raw, for shake peaks)
          │     500 ms hold check, return-to-flat rule, peak counting
          ├─ command → relays / emergency
          ├─ feedback → LCD, LEDs, buzzer
          └─ sleep (WFI) until the next interrupt
EINT2 interrupt (button) ── debounced in the main loop → lock/unlock or cancel the alert
```

**Design notes** (small refinements of the synopsis):

* The Timer0 interrupt routine only sets a flag, and the I2C read runs in the main loop. This keeps the interrupt short, while sampling is still timed by Timer0 every 20 ms.
* The sensor range is set to ±4 g instead of the default ±2 g, so the shake peaks above 2 g are not clipped.
* The magnitude used for shake detection is not averaged, because averaging would flatten the peaks.
* The hand must stay flat for 200 ms before the device is ready again. Without this, swinging straight from right to left passes through "flat" and would count as returning to neutral.
* The push button press is confirmed in software 40 ms after the EINT2 edge, so contact bounce cannot register a second press.

---

## Optional: build with GCC and run the PC tests

These steps are for anyone who wants to build without Keil, or check the gesture logic on a computer.

```bash
make test     # runs 35 checks of the gesture logic on your PC (gcc only)
make          # builds build/gesture_device.hex with arm-none-eabi-gcc
```

The `gcc/` folder contains:

* a C startup file
* the clock set-up (100 MHz)
* a linker script that keeps the Code Read Protection word at 0x2FC as `0xFFFFFFFF`
* a small register header with the same names as the official CMSIS header

Keil does not use any of these files.
