# Wiring the MSpa Tribeca F-TR062W

[Česky](README.md) · [Project overview](../../README.en.md) · [ESPHome setup](../esphome-f-tr062w.en.md)

This diagram shows an active bridge with an ESP32-WROOM-32U development board between the control unit and the original `M22W(T)-DB(WIFI) Rev2.0` panel. Each side uses its own UART at 9600 baud, 8 data bits, no parity and one stop bit.

![Wiring diagram for the control unit, ESP32, level shifter and original panel](mspa-esp32-mitm-navrh.svg)

## Parts

- ESP32-WROOM-32U development board and a compatible external 2.4 GHz antenna. Development board pins are marked with their GPIO numbers. [ESP32 board photo](../../assets/images/esp32-wroom-32u.png)
- Four-channel logic level shifter suitable for the measured UART levels. The photos show the MH module with separate `LV` and `HV` reference pins. [Front](../../assets/images/level-converter-front.png) · [Back](../../assets/images/level-converter-back.png)
- An adapter harness for the original four-wire connection, insulated joints and an enclosure with suitable protection. The adapter makes it easy to restore the original connection between the control unit and panel.

## Signals and power

On the tested control-unit harness, red measured +5 V and white is ground. A passive capture on the green wire recorded `A5:06:2C:D7`, matching the 22.0 °C shown on the panel. This confirms the green signal from the unit to the panel. Black is the other data wire. Its expected direction follows from the two-wire UART pair and needs checking on your harness. [Control-unit harness photo](../../assets/images/konektor-ridici-jednotky.png)

| Direction | Harness end | Level shifter channel | ESP32 pin |
| --- | --- | --- | --- |
| Control unit TX → ESP32 RX | Green from the unit, confirmed by passive capture | `HV1 → LV1` | `GPIO16` |
| ESP32 TX → control unit RX | Black to the unit, verify on your harness | `LV2 → HV2` | `GPIO17` |
| Panel TX → ESP32 RX | Black from the panel when retaining the original wire colours | `HV3 → LV3` | `GPIO14` |
| ESP32 TX → panel RX | Green to the panel when retaining the original wire colours | `LV4 → HV4` | `GPIO13` |

In the [solder-pad close-up](../../assets/images/f-tr062w-connector.png), pin 1 is at the top and pin 4 is at the bottom. Measurement confirmed pin 4 as GND. Pin 1 is the expected +5 V connection. Before making the adapter, verify its continuity with the red wire and trace the two data pads to green and black. The mating connector face can be mirrored. [Full panel PCB photo](../../assets/images/f-tr062w-panel-pcb.jpg)

| Supply connection | Wiring |
| --- | --- |
| Red +5 V wire | Pass directly from the unit to the panel. Feed the development board `5V`/`VIN` only after verifying its input and the supply's current capacity. |
| White GND wire | Pass directly from the unit to the panel and branch to ESP32 `GND` and both `GND` pins on the level shifter. |
| `LV` reference | Connect to `3V3` on the development board. |
| `HV` reference | Match the verified UART logic level on both sides. Use the +5 V branch when the measured levels and shifter requirements support it. |

With the USB connector pointing down in the ESP32 photo, `3V3` is at the top left. `GPIO14` and `GPIO13` are on the left, with `GND` between `GPIO12` and `GPIO13`. `GPIO16` and `GPIO17` are on the right. The development board's `5V` pin is at the bottom left. The shifter pairs equally numbered pins from `LV1/HV1` through `LV4/HV4`.

The ESP32 module uses 3.3 V signals. Applying 5 V directly to GPIO or the module supply pin can damage it. When powering through `5V`/`VIN`, disconnect USB unless your board explicitly provides backfeed protection. [Espressif datasheet](https://documentation.espressif.com/esp32-wroom-32d_esp32-wroom-32u_datasheet_en.pdf)

## Assembly and first test

1. Disconnect the spa from mains power. With everything unpowered, check connector orientation and harness continuity. Maintain the original protective devices, enclosure protection and strain relief.
2. Verify the supply, UART voltage and signal direction on both sides. A multimeter can check supply and continuity. Use an oscilloscope, a suitable logic analyser or passive UART reception with appropriate level shifting for data checks.
3. To use the active bridge, split the green and black connections into a unit side and a panel side. Route all four signal ends through separate level shifter channels as shown in the table. Keep the panel power and ground continuous. For passive capture, keep the data wires continuous too and attach only suitably protected RX inputs.
4. After powering up, check the actual temperature on the original panel and in Home Assistant. Check control from the panel and recovery after an ESP32 restart. Test pump and heater commands under the manufacturer's operating conditions. [MSpa Tribeca owner's manual](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf)
5. For a `bench_panel_uart` test, disconnect the control unit's power and data connections. Use a verified separate supply for the panel and ESP32. After ending simulation, `---` is expected on the isolated panel. [ESPHome bench test procedure](../esphome-f-tr062w.en.md)

Losing the ESP32 can interrupt communication with the original panel. To restore the original connection, remove the adapter and reconnect the original harness with the power disconnected. Verify operation and loss-of-power behaviour on your own setup before regular use.
