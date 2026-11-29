# MSpa Tribeca F-TR062W · ESPHome bridge for the original panel

[Česky](README.md) · [Documentation](docs/INDEX.md) · [UART protocol](docs/protocol.en.md)

An ESP32-WROOM-32U connects the original keypad to the **MSpa Tribeca F-TR062W** control unit over UART. It exposes controls and diagnostics to Home Assistant on the local network and runs without an MSpa account or cloud service. The wiring guide is based on the `M22W(T)-DB(WIFI) Rev2.0` keypad PCB.

**Project status · In development.** Water-temperature reporting, target-temperature requests and bubble commands have been observed on this keypad. F0, F1 and UART outage diagnostics were tested with the original control unit disconnected and verified in Home Assistant. Feedback for the physical operation of filtration, heating and UV-C depends on controller status frames. The keypad's `0x0E` ozone requests have been captured. The control box's physical response to an ozone command from Home Assistant and the timer protocol remain unverified. [Validation notes](docs/STAV.md)

## Install

1. Check your keypad revision, supply voltage and connector orientation. Prepare an ESP32-WROOM-32U and a logic-level shifter. [Wiring, pin assignments and photos](docs/wiring/README.en.md)
2. Choose one language and add your credentials to your local `secrets.yaml`. [English YAML](esphome/mspa-f-tr062w.yaml) · [Czech YAML](esphome/mspa-f-tr062w.cs-CZ.yaml)
3. Flash with ESPHome and add the device in Home Assistant. Verify the temperature and UART traffic in both directions before using the controls. [Installation and checks](docs/esphome-f-tr062w.en.md)

The bridge sits between the keypad and the control unit. Removing the ESP32 or losing its power can interrupt the keypad connection. Keep the spa's original protections operational. [Wiring and direct-connection rollback](docs/wiring/README.en.md)

![MSpa Tribeca F-TR062W keypad PCB, revision 2.0](assets/images/f-tr062w-panel-pcb.jpg)

## Attribution and license

This project builds on Etienne's French-language MSPA-ESP32-EEDOMUS project. The MIT license includes the original copyright notice. [Original project](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS) · [License](LICENSE)
