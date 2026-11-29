# Protokol UART / UART protocol

Měření odpovídají MSpa Tribeca F-TR062W s panelem M22W(T)-DB(WIFI) Rev2.0. ESP32-WROOM-32U používá dvě linky 9600 baudů, 8N1.

Measurements apply to the MSpa Tribeca F-TR062W with the M22W(T)-DB(WIFI) Rev2.0 panel. The ESP32-WROOM-32U bridge uses two 9600 baud, 8N1 UARTs.

| Port | RX ESP32 | TX ESP32 |
| --- | --- | --- |
| Řídicí jednotka / Control box | GPIO16 | GPIO17 |
| Původní panel / Original panel | GPIO14 | GPIO13 |

Použijte převodník úrovní podle návodu k zapojení. Follow the wiring guide for the level shifter. [Česky](wiring/README.md) · [English](wiring/README.en.md)

## Rámce / Frames

Běžný rámec má čtyři bajty: `A5 ID HODNOTA SOUČET`. Kontrolní součet je součet všech předchozích bajtů modulo 256. V tabulce jsou hexadecimální hodnoty. Most přeposílá bajty jednotky na panel a ve směru k jednotce propouští rozpoznané platné rámce.

A typical frame is four bytes, `A5 ID VALUE CHECKSUM`. The checksum is the sum of the preceding bytes modulo 256. Values in the table are hexadecimal. The bridge forwards control-box bytes to the panel and forwards recognized valid frames to the control box.

| ID | Směr / Direction | Pozorování a použití | Observation and use |
| --- | --- | --- | --- |
| `01` | Panel → jednotka / control box | Požadavek ohřevu. Vlastní záznam obsahuje `00`; zapnutí `01` je doloženo na jiné Tribece. | Heating request. Local captures show `00`; `01` was observed on another Tribeca. |
| `02` | Panel → jednotka / control box | Požadavek filtrace. `A5:02:01:A8` zapíná, `A5:02:00:A7` vypíná. | Filtration request. `A5:02:01:A8` starts filtration and `A5:02:00:A7` stops it. |
| `03` | Panel → jednotka / control box | Bubliny. `00` vypnuto, `01`–`03` jsou úrovně 1–3. | Bubbles. `00` is off, `01`–`03` select levels 1–3. |
| `04` | Panel → jednotka / control box | Požadovaná teplota. `A5:04:4B:F4` je 37,5 °C. | Target temperature. `A5:04:4B:F4` is 37.5 °C. |
| `06` | Jednotka / Control box → panel | Teplota vody. Hodnota dělená dvěma dává °C. `A5:06:2C:D7` je 22 °C. | Water temperature. Divide the value by two for °C. `A5:06:2C:D7` is 22 °C. |
| `08` | Jednotka / Control box → panel | Stav vodního okruhu. `00` chod nepotvrzuje a běžně přichází i v klidu. `03` potvrdil průtok v testu panelu. | Water-circuit status. `00` does not confirm flow and also occurs at idle. `03` confirmed flow in the panel test. |
| `09` | Panel → jednotka / control box | `A5:09:00:AE` se objevil při výpadku teploty i všech odpovědí. Přesný význam je neověřený. | `A5:09:00:AE` appeared during both missing-temperature and total outages. Its exact meaning is unverified. |
| `0B` | Oba směry / Both | Zachycena výměna `A5:0B:00:B0`. Při změně časovače na 1 h ani při dřívějším testu s 5 h jsme nezachytili povel s počtem hodin. | `A5:0B:00:B0` was observed in both directions. Neither the one-hour nor the earlier five-hour timer test showed a command carrying the number of hours. |
| `0D` | Panel → jednotka / control box | Opakovaný dotaz `A5:0D:00:B2` také v klidu. | Periodic `A5:0D:00:B2` request, including at idle. |
| `0E` | Panel → jednotka / control box | Ozon. Při simulovaném potvrzení průtoku panel po zapnutí O₃ opakovaně vyslal `A5:0E:01:B4`. Po vypnutí se vrátil `A5:0E:00:B3`. | Ozone. With simulated flow confirmation, the keypad repeatedly sent `A5:0E:01:B4` after turning O₃ on. After turning it off, `A5:0E:00:B3` returned. |
| `10`, `11` | Oba směry / Both | Při startu izolovaného panelu se osvědčilo potvrdit `A5:11:00:B6` a `A5:10:00:B5` zopakováním rámce. | Echoing `A5:11:00:B6` and `A5:10:00:B5` worked when starting the isolated panel. |
| `12` | Jednotka / Control box → panel | `A5:12:01:B8` se objevil při všech třech úrovních bublinek. | `A5:12:01:B8` appeared at all three bubble levels. |
| `15` | Panel → jednotka / control box | UV-C. Zachyceno `A5:15:01:BB` a `A5:15:00:BA`. | UV-C. Captures include `A5:15:01:BB` and `A5:15:00:BA`. |

Komponenta zachovává podporu zděděných rámců `1A` a `1B`. Vlastní záznam F-TR062W je zatím nepotvrdil. `1A` se používá pro zpětnou vazbu přepínačů a `1B` je pětibajtový rámec pro úroveň bublinek a žádanou teplotu.

The component retains support for the inherited `1A` and `1B` feedback messages. The local F-TR062W captures have not confirmed them. The component uses `1A` for switch feedback and the five-byte `1B` frame for bubble level and target-temperature feedback.

## Diagnostika / Diagnostics

| Stav / State | Výsledek zkoušky | Test result |
| --- | --- | --- |
| `F0` | Panel ukázal 50,0 °C při `0x06=0x64`, F0 při `0x65` a 20,0 °C po obnově. Ověřeno i v Home Assistantu. Záporné teploty a závada čidla po UART zůstávají neověřené. | The panel displayed 50.0 °C for `0x06=0x64`, F0 for `0x65` and 20.0 °C after recovery. Home Assistant showed F0. Sub-zero temperatures and sensor-failure encoding remain unverified. |
| `F1` | Po stisku FILTER a pravidelném `0x08=00` zobrazil panel F1 asi za pět sekund. S `0x08=03` zůstal v režimu filtrace. Zkouška F1 prošla v ESPHome i Home Assistantu. | After pressing FILTER, repeated `0x08=00` led to F1 after about five seconds. With `0x08=03` the panel remained in filtration mode. The F1 diagnostic was verified in ESPHome and Home Assistant. |
| `---` | Panel zobrazil pomlčky jak při vynechání samotného `0x06`, tak při výpadku všech odpovědí. Entita stavu UART oddělí oba případy podle platných rámců. Při úplném výpadku byl stav potvrzen v HA. | The panel displayed dashes both when only `0x06` was omitted and when all replies stopped. The UART status entity distinguishes the two cases using valid frames. The full-outage state was confirmed in Home Assistant. |

F1 používá pětisekundové okno souvislých rámců `0x08=00` od požadavku filtrace. Při mezeře delší než 2,5 sekundy začne nové okno. Aktivní F1 se vynuluje potvrzením `03` nebo restartem. Stav komunikace používá vlastní pětisekundový limit ESPHome. Význam `888` a `EEP` na UART zůstává neověřený.

F1 uses a five-second window of consecutive `0x08=00` reports after a filtration request. A gap longer than 2.5 seconds starts a new window. A confirmed `03` or a restart clears a latched F1. UART status uses its own five-second ESPHome timeout. The UART conditions for `888` and `EEP` remain unverified.

## Hranice ověření / Verification scope

- Home Assistant ukazuje požadavek pro bubliny a cílovou teplotu. Propis žádané teploty z HA na původní displej čeká na ověření. Samostatný povel UV-C z HA vyžaduje zkoušku se zapojenou jednotkou a běžným provozem s vodou.
- Home Assistant shows the requested value for bubbles and target temperature. HA-to-panel target-temperature display sync and standalone UV-C activation from HA still need verification with the connected spa under normal operation with water.
- V dřívější zkoušce bez potvrzení průtoku zůstal ozonový povel `0E` na `00`. V izolované zkoušce jsme nechali nejdřív zapnout filtraci a potom simulovali `0x08=03`. Po zapnutí O₃ se `0E` změnil na `01`, zatímco `15` zůstal `00`. Po vypnutí O₃ zhasla i ikona filtrace a následující záznam obsahoval `0E=00` a `02=00`. Fyzická jednotka byla odpojená, takže její reakci na povel z HA tento test neověřuje.
- In the earlier run without flow confirmation, ozone request `0E` stayed at `00`. In the isolated run, we first turned on filtration and simulated `0x08=03`. Turning on O₃ changed `0E` to `01` while `15` stayed at `00`. Turning off O₃ also extinguished the filtration icon. The next capture contained `0E=00` and `02=00`. The physical control box was disconnected, so this test does not verify how it responds to a Home Assistant command.
- Při souvislé simulaci se po nastavení TIMER na 1 h displej asi za tři sekundy vrátil na 20,0 °C a ikona budíku blikala. Po podržení TIMER ikona zhasla a teplota zůstala. ESP32 zaznamenalo 103 odeslaných teplotních rámců s největší mezerou 1,07 s. Při nastavení a zrušení se v záznamu objevovaly jen běžné obslužné rámce panelu. Povel nesoucí počet hodin a chování při vypršení časovače zůstávají neověřené.
- With continuous simulated telemetry, setting TIMER to one hour returned the display to 20.0 °C after about three seconds and the clock icon flashed. Holding TIMER extinguished the clock icon and kept the temperature visible. The ESP32 logged 103 outgoing temperature frames with a maximum gap of 1.07 s. The capture during setting and cancellation contained only normal keypad requests. The command carrying the delay and behaviour at timer expiry remain unverified.
- Pro diagnostiku nastavte `mspa_log_level: DEBUG`. Značky `<<<` a `>>>` odpovídají příjmu a vysílání ESP32 na uvedeném portu. `seq` čísluje bloky na portu a `uptime` udává čas ESP32 v milisekundách.
- For diagnostics, set `mspa_log_level: DEBUG`. `<<<` and `>>>` denote receive and transmit at the ESP32 on the stated port. `seq` numbers log chunks per port and `uptime` gives ESP32 time in milliseconds.

[Diagnostické postupy / Diagnostic procedures](INDEX.md) · [Návod výrobce / Manufacturer manual](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16) · [Původní projekt / Upstream project](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS) · [Srovnávací záznam Aurora / Aurora comparison trace](https://github.com/johannesc/mspa-wifi#power-on-sequence)
