# Zapojení MSpa Tribeca F-TR062W

[English](README.en.md) · [Přehled projektu](../../README.md) · [Instalace ESPHome](../esphome-f-tr062w.cs-CZ.md)

Schéma popisuje aktivní most s deskou ESP32-WROOM-32U mezi řídicí jednotkou a původním panelem `M22W(T)-DB(WIFI) Rev2.0`. Obě strany komunikují přes samostatné UART linky rychlostí 9600 baudů, 8 datových bitů, bez parity a s jedním stop bitem.

![Schéma propojení jednotky, ESP32, převodníku a původního panelu](mspa-esp32-mitm-navrh.svg)

## Součástky

- Vývojová deska s modulem ESP32-WROOM-32U a odpovídající externí anténa pro 2,4 GHz. Piny na vývojové desce jsou označené číslem GPIO. [Fotografie desky ESP32](../../assets/images/esp32-wroom-32u.png)
- Čtyřkanálový převodník logických úrovní vhodný pro naměřené napětí UART. Na fotografiích je převodník MH s oddělenými referencemi `LV` a `HV`. [Přední strana](../../assets/images/level-converter-front.png) · [Zadní strana](../../assets/images/level-converter-back.png)
- Propojovací mezikus k původnímu čtyřvodičovému kabelu, izolované spoje a odpovídající ochrana skříně. S mezikusem lze snadno obnovit přímé propojení jednotky s panelem.

## Signály a napájení

Na zkoušeném kabelu od jednotky je červený vodič naměřených +5 V a bílý je GND. Pasivní odposlech zachytil na zeleném vodiči rámec teploty `A5:06:2C:D7` odpovídající 22,0 °C na displeji. Tím je doložen směr zeleného vodiče od jednotky k panelu. Černý je druhá datová linka. Její směr vychází z dvojice datových vodičů a je třeba jej na konkrétním kabelu ověřit. [Fotografie kabelu jednotky](../../assets/images/konektor-ridici-jednotky.png)

| Směr | Konec kabelu | Kanál převodníku | Pin ESP32 |
| --- | --- | --- | --- |
| Jednotka TX → ESP32 RX | Zelený od jednotky, ověřeno odposlechem | `HV1 → LV1` | `GPIO16` |
| ESP32 TX → jednotka RX | Černý k jednotce, ověřte na svém kabelu | `LV2 → HV2` | `GPIO17` |
| Panel TX → ESP32 RX | Černý od panelu při zachování barev původního kabelu | `HV3 → LV3` | `GPIO14` |
| ESP32 TX → panel RX | Zelený k panelu při zachování barev původního kabelu | `LV4 → HV4` | `GPIO13` |

Na [detailu plošek](../../assets/images/f-tr062w-connector.png) je pin 1 nahoře a pin 4 dole. Měření potvrdilo pin 4 jako GND. Pin 1 je předpokládaný +5 V. Před výrobou mezikusu ověřte jeho návaznost na červený vodič a přiřazení obou datových plošek k zelenému a černému vodiči. Pohled na nasazovací stranu konektoru může být zrcadlový. [Fotografie celé desky panelu](../../assets/images/f-tr062w-panel-pcb.jpg)

| Napájecí spoj | Připojení |
| --- | --- |
| Červený vodič +5 V | Z jednotky přímo do panelu. Přívod do pinu `5V`/`VIN` vývojové desky použijte pouze po ověření vstupu desky a proudové rezervy zdroje. |
| Bílý vodič GND | Z jednotky přímo do panelu, s odbočkami na ESP32 `GND` a oba `GND` převodníku. |
| Reference `LV` | Z pinu `3V3` vývojové desky. |
| Reference `HV` | Podle naměřené logické úrovně UART na obou stranách. Odbočku z +5 V použijte, pokud měření a převodník potvrdí vhodnost této reference. |

Na fotografii ESP32 s USB konektorem dole je pin `3V3` vlevo nahoře. `GPIO14` a `GPIO13` jsou vlevo a mezi `GPIO12` a `GPIO13` je `GND`. `GPIO16` a `GPIO17` jsou vpravo. Pin `5V` u vývojové desky je vlevo dole. Převodník propojuje stejně očíslované kanály `LV1/HV1` až `LV4/HV4`.

Piny modulu ESP32 pracují na 3,3 V. Přímé připojení 5 V na GPIO nebo napájecí pin modulu ho může poškodit. Při napájení přes `5V`/`VIN` odpojte USB, pokud zapojení desky výslovně nepotvrzuje ochranu proti zpětnému napájení. [Datasheet Espressif](https://documentation.espressif.com/esp32-wroom-32d_esp32-wroom-32u_datasheet_en.pdf)

## Zapojení a první zkouška

1. Odpojte vířivku od sítě. Při odpojeném napájení ověřte orientaci konektoru a průchodnost mezikusu. Ponechte v provozu ochranné prvky, krytí a odlehčení kabelu původního zařízení.
2. Ověřte napájení, úroveň a směr UART na obou stranách. Multimetr poslouží k ověření napájení a průchodnosti. K ověření datových úrovní a směru použijte osciloskop, vhodný logický analyzátor nebo pasivní příjem s převodníkem odpovídajícím naměřeným úrovním.
3. U aktivního mostu rozdělte zelenou a černou linku na stranu jednotky a stranu panelu. Přiveďte všechny čtyři konce přes vlastní kanál převodníku podle tabulky. Napájení a zem panelu ponechte průchozí. U pasivního odposlechu ponechte i datové linky průchozí a připojte jen vhodně chráněný vstup RX.
4. Po zprovoznění ověřte skutečnou teplotu na původním panelu a v Home Assistantu. Ověřte i ovládání z panelu a jeho návrat po restartu ESP32. Povely pro čerpadlo a ohřev zkoušejte v provozních podmínkách podle návodu výrobce. [Návod MSpa Tribeca](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf)
5. Při laboratorním testu přes `bench_panel_uart` odpojte řídicí jednotku včetně napájení a dat. Použijte ověřené samostatné napájení panelu a ESP32. Po ukončení simulace je `---` na odpojeném panelu očekávané. [Postup zkoušky v ESPHome](../esphome-f-tr062w.cs-CZ.md)

Při výpadku ESP32 může aktivní most přerušit komunikaci s panelem. Obnovení původního propojení vyžaduje při odpojeném napájení vyjmout mezikus a připojit původní kabel. Před běžným používáním ověřte funkci a chování při výpadku na vlastní sestavě.
