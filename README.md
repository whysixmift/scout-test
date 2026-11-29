# SentinelScout Motor Test Firmware (`scout-test`)

Minimal PlatformIO ESP32 + Arduino motor testing firmware for dual TB6612FNG motor drivers, featuring an open Wi-Fi AP captive portal (`SENTINEL-MOTOR-TEST` at `192.168.4.1`) and WebSocket dashboard.

---

## Flashing the Firmware (Windows & Linux)

### 1. Install PlatformIO
Choose either option:
- **VS Code + PlatformIO IDE (Easiest)**:
  1. Install [Visual Studio Code](https://code.visualstudio.com/).
  2. Open VS Code Extensions (`Ctrl+Shift+X`), search for **PlatformIO IDE**, and install it.
  3. Open this `scout-test` folder via **File -> Open Folder**.
- **PlatformIO Core CLI**:
  - **Windows (PowerShell)**:
    ```powershell
    winget install Python.Python.3.12
    pip install -U platformio
    ```
  - **Linux**:
    ```bash
    pip install --user -U platformio
    ```
    (Ensure `~/.local/bin` is in your `PATH`.)

### 2. USB-UART Drivers & Serial Permissions
Most ESP32 dev boards (`esp32dev`) use a **CP2102** (Silicon Labs) or **CH340** (WCH) USB-to-serial chip.

- **Windows**:
  1. Connect the ESP32 via a **data-capable** USB cable.
  2. Open **Device Manager -> Ports (COM & LPT)**.
  3. If the board shows an unknown device or no COM port appears, install the driver for your board's USB-UART chip:
     - **CP210x**: Silicon Labs CP210x Universal Windows Driver
     - **CH340 / CH341**: WCH CH341SER Windows driver
  4. Note the assigned port (e.g., `COM3`).

- **Linux**:
  1. CP210x and CH340 drivers are built into the Linux kernel.
  2. Grant your user permission to access serial ports (run once, then **log out and log back in**):
     - **Ubuntu / Debian / Fedora**:
       ```bash
       sudo usermod -aG dialout $USER
       ```
     - **Arch Linux**:
       ```bash
       sudo usermod -aG uucp $USER
       ```
  3. Verify the port appears when plugged in (typically `/dev/ttyUSB0` or `/dev/ttyACM0`):
     ```bash
     ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null
     ```

### 3. Build, Flash, and Monitor
Run these commands from inside the `scout-test` folder (or use the **Build** / **Upload** / **Serial Monitor** buttons in VS Code's PlatformIO bottom toolbar):

```bash
# Build only
pio run

# Build and flash to the connected ESP32
pio run -t upload

# Open serial monitor (115200 baud)
pio device monitor
```

> **Tip:** If flashing fails to connect (`Connecting........_____`), hold down the **BOOT** button on the ESP32 board when `Connecting...` appears, then release it once upload begins.

### 4. Quick Testing Steps
1. Ensure the robot/chassis is safely elevated or wheels are off the ground, and keep your physical E-stop accessible.
2. Power the ESP32 and motor drivers. `STBY` (GPIO 14) stays `LOW` on boot.
3. On your phone or laptop, connect to the open Wi-Fi network **`SENTINEL-MOTOR-TEST`** (no password).
4. The captive portal should open automatically; if not, open a browser to **`http://192.168.4.1/`**.
5. Confirm `WS: CONNECTED`, click **ENABLE DRIVERS (STBY=HIGH)**, and test `M1`–`M4` using `FORWARD`, `REVERSE`, `STOP`, and the `0–255` PWM slider.
6. Verify **STOP ALL (E-STOP)** and closing the browser tab (stops all motors within 500 ms).

---

## GPIO Mapping (TB6612FNG)

| Signal | GPIO | Notes |
| --- | --- | --- |
| `STBY` (Shared) | 14 | Active HIGH; held LOW on boot and on STOP ALL / watchdog trip |
| `M1 PWMA` (Front Left) | 25 | Driver #1 (Left), 20 kHz 8-bit LEDC PWM |
| `M2 PWMB` (Rear Left) | 13 | Driver #1 (Left), 20 kHz 8-bit LEDC PWM |
| `L_IN1` (`AIN1`/`BIN1`) | 27 | Driver #1 (Left) shared direction |
| `L_IN2` (`AIN2`/`BIN2`) | 26 | Driver #1 (Left) shared direction |
| `M3 PWMA` (Front Right) | 21 | Driver #2 (Right), 20 kHz 8-bit LEDC PWM |
| `M4 PWMB` (Rear Right) | 5 | Driver #2 (Right), 20 kHz 8-bit LEDC PWM |
| `R_IN1` (`AIN1`/`BIN1`) | 18 | Driver #2 (Right) shared direction |
| `R_IN2` (`AIN2`/`BIN2`) | 19 | Driver #2 (Right) shared direction |

## Hardware & Pin Assumptions

1. **Shared Direction Pins per Side (`IN1`/`IN2`)**:
   - Driver #1 shares `L_IN1` (GPIO 27) and `L_IN2` (GPIO 26) between `M1` and `M2`.
   - Driver #2 shares `R_IN1` (GPIO 18) and `R_IN2` (GPIO 19) between `M3` and `M4`.
   - Because each side has a single physical direction state (`FORWARD`: `IN1=HIGH, IN2=LOW`; `REVERSE`: `IN1=LOW, IN2=HIGH`), commanding a motor in the opposite direction of its active sibling on the same side automatically stops the sibling (`PWM=0`) before switching the shared direction pins.
2. **ESP32 Strapping / Boot-Sensitive Pins**:
   - **GPIO 14 (`STBY`)**: Outputs a brief ROM bootloader signal (MTMS) at reset. Use an external **10 kOhm pull-down resistor** to GND on `STBY` so the TB6612FNG drivers remain disabled during power-up/reset before `setup()` drives GPIO 14 LOW.
   - **GPIO 5 (`M4 PWMB`)**: ESP32 strapping pin (SDIO timing / boot log). TB6612FNG `PWMB` is a high-impedance CMOS input; avoid external strong pull-ups/pull-downs that alter boot strapping.
   - **GPIO 13 (`M2 PWMB`)**: Shares MTCK (JTAG) and ADC2. Safe for LEDC PWM output after boot when JTAG is unused.

## Safety & Watchdog

- **Boot State**: `STBY` (GPIO 14) is driven LOW first in `setup()`, all `IN1`/`IN2` pins are LOW, and all PWM duties are `0`.
- **Explicit Enable**: Motor commands are ignored until **Enable Drivers** is clicked in the UI.
- **STOP ALL**: Immediately sets all PWMs to `0`, all `IN1`/`IN2` LOW, and `STBY` LOW.
- **500 ms Watchdog**: The WebSocket client sends a heartbeat every 200 ms. If the WebSocket disconnects or no command/heartbeat arrives for 500 ms while drivers are enabled, the firmware automatically stops all motors and pulls `STBY` LOW.
- **Physical E-Stop**: Never bypass physical emergency-stop circuitry.
