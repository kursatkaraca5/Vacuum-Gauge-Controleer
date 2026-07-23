# Arduino UNO R4 WiFi Vacuum Gauge Controller

This project measures the analog output voltage of Pfeiffer PKR251, Pfeiffer IKR251, and Edwards WRG vacuum gauges through an ADS1115, converts the voltage to pressure, and presents the result on two OLED displays.

- Small SSD1306: instantaneous pressure, gauge voltage, and system state
- Large SSD1309: logarithmic pressure-history graph
- Green, yellow, and red LEDs: normal, warning, and error indication
- Gauge button: cycles through supported gauge models
- Sampling button: cycles through 1 second, 10 seconds, and 2 minutes
- Measurement switch: enables/disables ADC sampling; displays show `ADC OFF` while disabled
- Main power switch: interrupts device power in hardware and is not connected to an Arduino pin
- Simulation mode: software testing without a physical gauge or ADS1115

## Target hardware

- Arduino UNO R4 WiFi
- ADS1115 16-bit ADC
- 0.96-inch SSD1306, 128x64, I2C OLED
- 2.42-inch SSD1309, 128x64, I2C OLED
- Three status LEDs
- Two ON/OFF switches
- Two momentary push buttons
- Voltage-divider circuit for the gauge output

## Required Arduino libraries

Install these libraries through the Arduino IDE Library Manager:

- Adafruit GFX Library
- Adafruit SSD1306
- Adafruit ADS1X15
- U8g2

## Arduino IDE board selection

Install `Arduino UNO R4 Boards` through Boards Manager and select:

```text
Tools > Board > Arduino UNO R4 Boards > Arduino UNO R4 WiFi
```

## Default I2C addresses

| Device | Address |
|---|---:|
| SSD1306 | `0x3C` |
| SSD1309 | `0x3D` |
| ADS1115 | `0x48` |

Verify these addresses with an I2C scanner when the physical controller is available. If both displays use the same address, an address-selection jumper or I2C multiplexer is required.

## Default Arduino pins

| Function | Pin |
|---|---:|
| Gauge-selection button | D2 |
| Sampling-rate button | D3 |
| Green LED | D4 |
| Yellow LED | D5 |
| Red LED | D6 |
| ADC measurement-enable switch | D7 |
| I2C SDA | SDA / A4 |
| I2C SCL | SCL / A5 |

The buttons and D7 measurement-enable input use `INPUT_PULLUP`. A button connects its input to GND while pressed; the measurement switch connects D7 to GND while ON.

The main power switch is not connected to an Arduino input; it interrupts the correctly rated device supply in hardware. D7 only reports measurement state to the firmware. Use a suitable relay or analogue-switch circuit if the gauge signal itself must be physically isolated. Never connect gauge voltage to D7. The selected single-pole illuminated IC113 cannot independently isolate the analogue signal and provide Arduino feedback without additional driver/isolation hardware.

## Voltage divider

The gauge output can reach approximately 10.5 V. The signal must pass through a voltage divider before reaching the ADS1115.

Default values:

```cpp
constexpr float DIVIDER_R_TOP_OHM = 10000.0f;
constexpr float DIVIDER_R_BOTTOM_OHM = 10000.0f;
```

The original gauge voltage is reconstructed using:

```text
U_gauge = U_ADC x (R_top + R_bottom) / R_bottom
```

Update the constants if the physical PCB uses different resistor values.

## Gauge conversion equations

### Pfeiffer PKR251

```text
p[mbar] = 10^(1.667 x U - 11.33)
```

### Pfeiffer IKR251

```text
p[mbar] = 10^(U - 10.5)
```

### Edwards WRG

```text
p[mbar] = 10^(1.5 x U - 12)
```

`U` is the reconstructed gauge-output voltage before the divider.

## Measurement states

Each gauge profile uses its manufacturer-specified voltage ranges.

| State | Display | LED |
|---|---|---|
| Valid measurement | `OK` | Green |
| Below measurement range | `UNDER` | Yellow |
| Above measurement range | `OVER` | Yellow |
| Low sensor signal | `ERR LOW` | Red |
| High sensor signal | `ERR HIGH` | Red |

Invalid measurements are not inserted into the graph as real pressure values.

## Simulation mode

For testing without a gauge or ADS1115:

```cpp
constexpr bool SIMULATION_MODE = true;
```

The simulation repeats a 28-second scenario:

- 0-18 seconds: normal pressure sweep
- 18-21 seconds: underrange
- 21-24 seconds: overrange
- 24-28 seconds: sensor error

For the physical controller, set:

```cpp
constexpr bool SIMULATION_MODE = false;
```

## Sampling intervals

```text
1 second
10 seconds
2 minutes
```

The program uses `millis()`-based non-blocking timing instead of long `delay()` calls, so buttons and display updates remain responsive.

## Pressure graph

The latest 126 valid measurements are stored in a circular buffer. Because vacuum pressure spans many decades, the large display plots `log10(p)`.

Approximate displayed time span:

| Sampling interval | Time span |
|---|---:|
| 1 second | 126 seconds |
| 10 seconds | 21 minutes |
| 2 minutes | 4.2 hours |

## Serial output

Set the Serial Monitor to `115200 baud`. Example:

```text
gauge=PKR251, adc_V=2.5000, gauge_V=5.0000, pressure_mbar=0.00100000, state=OK
```

## Build and upload

1. Open `VacuumGaugeControllerR4.ino` in Arduino IDE.
2. Install the required libraries.
3. Select Arduino UNO R4 WiFi.
4. Run Verify first.
5. When the board is connected, select the correct port and run Upload.

## Initial physical-test checklist

1. Check all ground connections while power is off.
2. Measure the divider resistors and compare them with the source constants.
3. Before connecting a gauge, apply a safe test voltage to the ADC input.
4. Scan the I2C bus and verify all addresses.
5. Compare ADC and reconstructed gauge voltages with a multimeter.
6. Adjust `VOLTAGE_GAIN` and `VOLTAGE_OFFSET_V` if calibration is required.
7. Verify that open D7 shows `ADC OFF` and connecting D7 to GND enables measurement.
8. Disable simulation mode before testing the physical gauge.

## Safety

- Never connect a 10.5 V gauge output directly to an Arduino or ADS1115 input.
- Keep the ADS1115 input within the limits allowed by the ADC-module supply voltage.
- The emergency stop must not depend only on software; it must interrupt hazardous energy in hardware.
- Follow the gauge manufacturer's grounding and signal-common recommendations.

## Known assumptions

- I2C addresses have not yet been confirmed on the physical controller.
- Divider resistors are currently assumed to be 10 kOhm / 10 kOhm.
- Gauge selection order is Edwards WRG, PKR251, and IKR251.
- Sampling order is 1 second, 10 seconds, and 2 minutes.
