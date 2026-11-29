# MSpa Tribeca F-TR062W in ESPHome

[Česky](esphome-f-tr062w.cs-CZ.md) · [Overview](../README.en.md) · [Wiring and pin assignments](wiring/README.en.md) · [UART protocol](protocol.en.md)

## Install

Use an ESP32-WROOM-32U with the `esp32dev` board, Arduino and two UART ports at 9600 baud, 8N1. Builds were checked in ESPHome 2026.11.0. Previous device tests used ESPHome 2026.11.1.

1. Copy one configuration into your ESPHome configuration directory. Both variants use the `mspa-esp32` device name, the same pins and the same features. [English YAML](../esphome/mspa-f-tr062w.yaml) · [Czech YAML](../esphome/mspa-f-tr062w.cs-CZ.yaml)
2. Copy the example to your local `secrets.yaml` or add its keys to your existing file. Set `wifi_ssid` and `wifi_password`, the API `encryption_key` and separate credentials for OTA, the fallback access point and the local web interface. The API key is 32 random bytes encoded in Base64. Store real credentials locally. [Secrets example](../esphome/secrets.yaml.example) · [ESPHome API encryption](https://esphome.io/components/api/#configuration-variables)
3. Validate the configuration in ESPHome and flash the first firmware over USB. ESPHome fetches the `mspa_uart` component from the Git version specified in the configuration during the build. When upgrading, use the YAML from the same tag as the component. [Installing ESPHome](https://esphome.io/install/getting-started/)
4. Wire the bridge as shown and check the temperature on the keypad and in ESPHome. Start by reading the device states. Prepare the spa as specified by the manufacturer before operating the pump, heater or UV‑C. [Wiring and checks](wiring/README.en.md) · [MSpa owner's manual](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf)
5. In Home Assistant open **Settings → Devices & services** and add the discovered ESPHome device. For manual configuration enter `mspa-esp32.local` or its DHCP address, port `6053` and the same `encryption_key`. [ESPHome integration](https://www.home-assistant.io/integrations/esphome/)

When migrating an existing installation, update the existing ESPHome device and keep its device name, API key and current password for the first OTA upgrade. Switching languages can change entity IDs in Home Assistant. Check any automation references after migration.

## Controls and state

The target temperature ranges from 20 to 40 °C in 0.5 °C steps. Bubbles have three levels and an off setting. These two entities show the latest request processed from the keypad or Home Assistant. The filtration, heating and UV‑C switches send requests and use feedback from available control-unit frames. See the validation notes for the evidence behind each function. [Protocol and validation notes](STAV.md)

| Diagnostic | Meaning |
| --- | --- |
| Filtration Requested | The last valid filtration request sent through the bridge via `0x02`. |
| Water Circuit Status | Raw value from `0x08`. A value of `0x00` also occurs when idle. |
| F0 Temperature Fault (Inferred) | A valid `0x06` reports a temperature above 50 °C. The keypad showed 50.0 °C without F0, displayed F0 at 50.5 °C and cleared it after returning to 20.0 °C. Negative temperatures and sensor failure still need verification. |
| F1 Flow Fault (Inferred) | After filtration is requested, looks for a continuous sequence of `0x08=00` for at least five seconds before flow confirmation. A valid `0x08=03` or an ESP32 restart clears the fault. |
| Controller UART Status | Waits up to five seconds for the first valid temperature report. It then distinguishes receiving `0x06`, missing temperature frames and no valid `A5` frames. |

The keypad displayed `---` both when temperature frames stopped and when all replies stopped. The five-second timeout is the ESPHome diagnostic threshold. Separate signals for `888` and `EEP` still need verification. [Manufacturer error chart, page 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16)

This configuration leaves ozone and timer control on the original keypad. We captured the keypad's `0x0E` ozone requests with simulated flow. Setting TIMER to one hour lit the clock icon. A command carrying the number of hours remains unverified. [Test results](STAV.md)

## Test with the control unit disconnected

Physically disconnect the original control unit and its power. Leave the keypad and ESP32 on the separate bench supply described in the wiring guide. The bench actions are available on the encrypted ESPHome API and in Home Assistant under **Developer tools → Actions**. Search for the action names below. [Bench wiring](wiring/README.en.md) · [ESPHome actions](https://esphome.io/components/api/#user-defined-actions)

| Action | Use |
| --- | --- |
| `f1_replay_sample` | Call about once per second for at least six seconds with `request_filter: true` and `circuit_status: 0`. The replay is evaluated in ESP32 memory. |
| `f1_replay_stop` | Ends the F1 replay and restores live state. |
| `bench_panel_uart` | Sends one frame with its checksum to the keypad. The `frame` input is an array of integers. Use `[165, 6, 40, 211]` for 20.0 °C and `[165, 6, 101, 16]` for 50.5 °C to test F0. |
| `bench_panel_stop` | Ends the keypad test and restores normal forwarding and live diagnostics. |

After a cold start, answer keypad requests `0x11` and `0x10` with `[165, 17, 0, 182]` and `[165, 16, 0, 181]`, respectively. For an idle display, send the temperature and a water-circuit report `[165, 8, 0, 173]` about once per second. Suspend temperature reports to verify a partial outage. Suspend every frame to verify a full outage. [Bench results and frames](STAV.md)

Bench actions require at least three seconds without traffic arriving on the control-unit UART. During a keypad test, the UART status has a `(test)` suffix and normal commands to the control unit are suspended. The test ends when real controller traffic returns or after two minutes. Use the corresponding stop action before reconnecting the control unit.

## UART logs and troubleshooting

- Change `mspa_log_level` from the default `INFO` to `DEBUG` and upload the configuration to log raw frames. `[PANEL]` is the keypad UART and `[CONTROLLER]` the control-unit UART. `<<<` means ESP32 receive and `>>>` means ESP32 transmit. `seq` numbers bursts independently per port.
- If the UART status shows a fault after wiring, check the level shifter supply, common ground and RX/TX mapping against the diagram. With the power disconnected you can restore the original direct connection. [Wiring and rollback](wiring/README.en.md)
- If Home Assistant does not discover the device, check its address in your DHCP leases and reachability of port `6053` from Home Assistant. Then add the ESPHome device manually. [Troubleshooting the integration](https://www.home-assistant.io/integrations/esphome/#troubleshooting)
