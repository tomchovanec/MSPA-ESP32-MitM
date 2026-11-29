# MSpa Tribeca F-TR062W UART protocol

[Česky](protocol.cs-CZ.md) · [ESPHome setup and bench actions](esphome-f-tr062w.en.md) · [Wiring and photos](wiring/README.en.md)

This reference covers the F-TR062W with the `M22W(T)-DB(WIFI) Rev2.0` panel. The evidence column distinguishes traffic captured on this installation, tests that simulated the control box with it physically disconnected, and interpretations inherited from other models. A request on the wire and its physical result are separate observations.

## UART transport

Both links use **9600 baud, 8N1**. Each byte is transmitted as one start bit, eight data bits with the least significant bit first, no parity, and one stop bit. GPIO directions and log arrows are relative to the ESP32. Use the documented common ground and logic-level shifter. [Wiring, pin numbers and supply](wiring/README.en.md)

| ESP32 UART | ESP32 RX | ESP32 TX | RX log | TX log |
| --- | --- | --- | --- | --- |
| Control box | GPIO16 | GPIO17 | `[CONTROLLER] <<<` receives from the box | `[CONTROLLER] >>>` sends to the box |
| Original panel | GPIO14 | GPIO13 | `[PANEL] <<<` receives from the panel | `[PANEL] >>>` sends to the panel |

The bridge forwards control-box bytes to the panel as they arrive and independently validates frames for ESPHome. On the return path it validates the panel's framing and checksum before forwarding. Standard frames with IDs that have no assigned meaning can still pass. Home Assistant commands also appear as control-box TX. During isolated panel tests the bridge suspends panel-to-box forwarding and labels the UART status `(test)`. [ESPHome component](../esphome/components/mspa_uart/mspa_uart.h)

## Frame bytes and checksum

Byte positions start at zero. All byte values and frame examples below are hexadecimal, except the explicitly labelled decimal arrays for the test API.

### Standard four-byte frame

| Byte | Field | Meaning |
| --- | --- | --- |
| 0 | `A5` | Frame start. |
| 1 | `ID` | Operation or report type. Meaning depends on the transmitter. |
| 2 | `D1` | Value for that ID. It can be a state, a level, a temperature, or a byte whose meaning is still unknown. |
| 3 | `CS` | Low byte of the sum `(A5 + ID + D1) & FF`. |

For `A5 06 2C D7`, the sum of the first three bytes is `D7`. ID `06` is the water-temperature report. Its value `2C` is decimal 44, which represents 22.0 °C. The checksum wraps at one byte. For `A5 06 65 10`, the full sum is `0x110` and its low byte is `0x10`.

### Five-byte and legacy forms handled by the bridge

| Form | Byte 0 | Byte 1 | Byte 2 | Byte 3 | Byte 4 |
| --- | --- | --- | --- | --- | --- |
| Extended feedback | `A5` | `1B` | `D1`, bubble level `00`–`03` | `D2`, signed offset from 30 °C | `(A5 + 1B + D1 + D2) & FF` |
| Legacy panel frame | `00` | Field 1 | Field 2 | Field 3 | `(field 1 + field 2 + field 3 - 11) & FF` |

For `1B`, decode byte 3 as an 8-bit two's-complement integer and add 30 °C. For example, constructed frame `A5 1B 02 FD BF` decodes to level 2 and 27 °C because `FD` is −3. The checksum uses the original byte value. The component forwards a valid legacy `00` frame from the panel. The three field meanings remain unverified, and neither form has been observed in live F-TR062W captures. [Upstream protocol](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS/blob/main/archive/docs/old_protocol_mspa.md) · [ESPHome parser](../esphome/components/mspa_uart/mspa_uart.h)

The parser checks the expected full frame before resynchronizing. A payload or checksum byte can also equal `A5`. In a capture, group bytes by UART and direction before applying the length and checksum rules.

## ID and value reference

| ID | Observed direction | Values and evidence |
| --- | --- | --- |
| `01` | Panel → box | Heating request. `A5 01 00 A6` was captured on this panel. Another Tribeca recorded `A5 01 01 A7` for on. The bridge sends `00` for off and `01` for on. The request alone does not establish that the heater started. |
| `02` | Panel → box | Filtration request. `A5 02 00 A7` is off and `A5 02 01 A8` is on. Both were captured here. ESPHome tracks the last forwarded or generated request. |
| `03` | Panel → box | Bubbles. `00` is off and `01`, `02`, and `03` select levels 1, 2, and 3. The four full frames are `A5 03 00 A8`, `A5 03 01 A9`, `A5 03 02 AA`, and `A5 03 03 AB`. |
| `04` | Panel → box | Requested temperature. Divide the unsigned byte by two to get °C. `A5 04 4B F4` is 37.5 °C, and `A5 04 50 F9` is 40.0 °C. The ESPHome control permits 20–40 °C in 0.5 °C steps. |
| `06` | Box → panel | Measured water temperature. Divide the unsigned byte by two to decode the positive values verified here. `A5 06 28 D3` is 20.0 °C, `A5 06 2B D6` is 21.5 °C, and `A5 06 2C D7` is 22.0 °C. Reports typically arrived about once a second. |
| `08` | Box → panel | Water-circuit status. `A5 08 00 AD` occurs at idle and provides no flow confirmation. Simulated `A5 08 03 B0` kept the isolated panel in filtration mode. The bridge publishes the raw value, uses bit 0 with inherited `1A` feedback for pump state, and takes an exact value of `03` as confirmation in the F1 logic. The two examples do not establish the meaning of each individual flag. |
| `09` | Panel → box | `A5 09 00 AE` appeared when only `06` stopped, when all replies stopped, and during the incomplete startup exchange. The exact meaning remains unverified. A comparison trace from Aurora shows the same bytes in the opposite direction during startup. |
| `0B` | Both | `A5 0B 00 B0` appeared as a request and reply. Aurora interprets this ID as a timer query or report. The F-TR062W captures at one and five hours did not establish a value carrying the selected hours. |
| `0D` | Panel → box | Periodic `A5 0D 00 B2` request, including while idle. Its precise function remains unverified. |
| `0E` | Panel → box | Ozone. Without flow confirmation the request stayed `00`. With filtration requested and `08=03` simulated, the panel repeatedly sent `A5 0E 01 B4` while O₃ was on and returned to `A5 0E 00 B3` when O₃ was turned off. The UV-C request `15` stayed at `00`. |
| `0F` | Panel → box | `A5 0F 00 B4` was captured from the isolated panel after startup and during other exchanges. The purpose remains unverified. |
| `10` | Both in the isolated test | The panel sent `A5 10 00 B5` after an echo of `11`. Echoing the same `10` frame was part of the successful startup sequence. |
| `11` | Both in the isolated test | The panel sent `A5 11 00 B6` while waiting for the box. Echoing the frame advanced the isolated startup exchange. |
| `12` | Box → panel | `A5 12 01 B8` appeared at all three bubble levels. Upstream interprets `01` as a blower presence or activity indication. This value does not identify which of the three levels was selected. |
| `15` | Panel → box | Captures from the panel show `A5 15 00 BA` for off and `A5 15 01 BB` for UV-C requested. Standalone UV-C activation from HA still needs verification with the connected spa and water. |
| `1A` | Box → panel in upstream captures | Inherited indicator bitmask. Local `1A` bytes were simulated by the bench ESP32, so genuine F-TR062W feedback remains unconfirmed. The firmware reads masks `01` for filtration, `02` for heating, and `04` for UV-C. It ignores bits 3–7. Upstream identifies mask `08` as ready. The inherited filter alert uses a blinking bit 0 while `08` does not report the pump on. |
| `1B` | Box → panel in upstream captures | Inherited five-byte feedback for bubble level and target temperature. The current component handles it as described above. |

The Aurora startup trace also shows `07` and `0A`. Aurora uses `16` for inflation and whole degrees Celsius with `04`. Another Tribeca capture shows `A5 19 01 BF` alongside `A5 15 01 BB` when requesting UV-C. The F-TR062W bridge sends `15` for UV-C. [Upstream Tribeca state map](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS/blob/main/docs/mspa_full_reverse.md) · [Upstream heating capture](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS/blob/main/archive/logs/2026-03-21_05_Heating.txt) · [Upstream UV-C capture](https://raw.githubusercontent.com/EtienneESP32/MSPA-ESP32-EEDOMUS/main/archive/logs/2026-03-21_09_UVC_State_Audit_60s_utf8.txt) · [Aurora UART traces](https://github.com/johannesc/mspa-wifi#power-on-sequence)

### Panel behaviour and Home Assistant feedback

- `02` and `03` describe separate functions. Bubbles can be requested without asserting filtration. A valid `02` request can be shown in HA before the physical pump state changes.
- `04` and `03` update requested values shown in HA. Confirming that an HA target-temperature change reaches the panel display still requires a connected test. HA switch feedback for heating, filtration and UV-C depends on reports from the controller. The component checks pending HA retries every 2.5 seconds and cancels retries for the same function when a relevant panel request is forwarded.
- In the isolated ozone test, we selected filtration first and simulated flow confirmation. After O₃ was switched off, the filtration icon also went out and the following capture included both `0E=00` and `02=00`. Ozone operation at the box still needs a connected test.
- Setting TIMER to one hour made the clock icon flash. The display returned to 20.0 °C after about three seconds. Holding TIMER cleared the icon. Across that run, 103 temperature frames were sent with a maximum gap of 1.07 seconds. The relevant captures contained normal panel requests. The encoding of the selected delay and the behaviour at timer expiry remain open. Ozone and TIMER are operated from the panel in the supplied configuration. [Validation notes](STAV.md)

## Startup and diagnostics

An isolated panel could show 20.0 °C after the ESP32 echoed the panel's `A5 11 00 B6` and `A5 10 00 B5` and supplied periodic water-temperature and water-circuit reports. When the `10` reply was withheld after sending `11`, the panel sent one `10` request and repeatedly sent `09`. In a separate cold-start check with the box disconnected, the panel showed `---`. The first ESPHome Wi-Fi capture after that restart was about 32 seconds into ESP32 uptime, which leaves the first moments at power-up outside that recording.

| State | Link evidence | ESPHome indication |
| --- | --- | --- |
| F0 | The panel showed 50.0 °C for `A5 06 64 0F`, F0 for `A5 06 65 10` at 50.5 °C, then 20.0 °C after `A5 06 28 D3` resumed. | The inferred temperature fault turns on above 50 °C. It clears on a valid report at or below 50 °C. Sub-zero and sensor-failure encodings remain unverified. |
| F1 | The isolated panel showed F1 about five seconds after FILTER while receiving repeated `08=00`. In the comparison run, simulated `08=03` kept it in filtration mode. | After a filtration request, five seconds of continuous `08=00` without prior confirmation sets inferred F1. A gap longer than 2.5 seconds resets the pending window. A subsequent `08=03` or an ESP32 restart clears the latched fault. |
| `---` | The panel showed dashes after either loss of `06` alone or loss of all replies. The `09` request was seen in both conditions. | The device starts at `Waiting for temperature`, then reports `Receiving temperature` on valid `06`. After the five-second window, `Temperature frames missing` means other valid `A5` traffic continues. `No valid controller frames` means all valid `A5` traffic has gone stale. |
| `888`, `EEP` | The model manual groups these with `---` under connection and communication faults. Their individual conditions and UART encodings remain unverified. | The UART status reports transport evidence. |

F0 and F1 were checked on the isolated panel and through ESPHome and Home Assistant. Diagnostics are inferred from frames and timing. The manual also lists conditions that the current UART captures do not distinguish. [MSpa manual, error chart on page 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16) · [Test results](STAV.md)

## Capturing and replaying a trace

Set `mspa_log_level: DEBUG` and upload the configuration. Each UART debug line describes bytes grouped by direction and by a 15 ms pause or 32-byte limit. `seq` numbers groups for that port and helps spot missing log lines. `uptime` is the ESP32 time in milliseconds at logging. For comparisons, capture idle traffic, change one panel control, mark its displayed effect, then capture recovery. Treat a panel RX frame and its matching control-box TX as the same forwarded request.

For bench verification, physically disconnect the control box and use the separate panel and ESP32 supply in the wiring guide. The `bench_panel_uart` action accepts complete `A5` frames as decimal byte arrays and checks their length, byte range, checksum and three seconds of controller UART silence. Useful examples are the startup echoes `[165, 17, 0, 182]` and `[165, 16, 0, 181]`, the 20.0 °C report `[165, 6, 40, 211]`, and isolated water-circuit reports `[165, 8, 0, 173]` or `[165, 8, 3, 176]`. The panel test ends on `bench_panel_stop`, incoming control-box traffic or 120 seconds after the first accepted frame. The `f1_replay_sample` action exercises the F1 diagnostic in ESP32 memory. `f1_replay_stop` restores its live status. [Bench test procedure and stop actions](esphome-f-tr062w.en.md#test-with-the-control-unit-disconnected)
