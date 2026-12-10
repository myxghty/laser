# Shake to Roll

A physical dice you roll by shaking it. An ESP32 reads an MPU6500 motion sensor, notices when you shake it, waits for it to "land", then rolls a random number and draws the dice in the Serial Monitor. Type a number to switch from a normal d6 to a d20, d100 or anything up to d1000.

## Live demo

https://github.com/user-attachments/assets/c504aa21-7594-49d5-8297-f58ea5ebe375




## Features

- Shake to roll: shake it, put it down, and it rolls when it settles, like a real dice landing
- Any dice size: type `20` for a d20, `100` for a d100, anything from 2 to 1000
- Real dice faces for a d6, and a boxed number for every other size
- True randomness from the ESP32's hardware random number generator (`esp_random()`)
- Ignores bumps: it needs 3 jolts within 0.6 s to count as a shake, so a single tap or a glitchy reading won't roll

## Parts

| Part | Notes |
|---|---|
| ESP32 DevKit (DOIT or similar) | any ESP32 works |
| MPU6500 module | 6-axis accelerometer + gyro |
| 4 jumper wires | short ones, firmly seated |
| USB cable | for power and the Serial Monitor |

## Wiring

| MPU6500 | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |


## Setup

1. Install the ESP32 boards in the Arduino IDE.
2. Select Tools -> Board -> ESP32 Dev Module.
3. Open `virtual_die/virtual_die.ino` and upload.
4. Open the Serial Monitor at 115200 baud with New Line selected(basically defaults), then press EN button on the board.
5. You should see `WHO_AM_I = 0x70` and `Shake to roll a d6!`.
6. To change the dice, type a number in the Serial Monitor's message box and press Enter.

## How it works

Reading the sensor without a library. So the code talks to it directly over I2C with `Wire`:
- write `0x00` to register `0x6B` to wake it up
- read 6 bytes starting at `0x3B` to get the X, Y and Z acceleration

Spotting a shake. It works out the total acceleration: `√(x² + y² + z²) / 16384` (16384 because that's how many raw units is = 1g). Sitting still that's about 1 g (just gravity). Shaking it pushes it past 2 g.

Rolling at the right moment.
1. 3 readings above 2 g within 0.6 s → "Shaking..."
2. Once it stays below 1.3 g for 0.4 s, the shaking is over -> roll

Rolling after the shake (not during) is what makes it feel like a dice landing.

## Tuning:

| Setting | Default | Change it if… |
|---|---|---|
| `SHAKE_G` | 2.0 | gentle shakes don't register → lower it |
| `CALM_G` | 1.3 | it never decides you've stopped → raise it |
| `CALM_TIME` | 400 ms | it rolls while you're still shaking → raise it |
| `SHAKE_COUNT` | 3 | taps trigger it → raise it |

## Made by

[Shesanth](https://github.com/myxghty)
