# MSpa Tribeca F-TR062W · ESPHome pro původní panel

[English](README.en.md) · [Dokumentace](docs/INDEX.md) · [Protokol UART](docs/protocol.cs-CZ.md)

ESP32-WROOM-32U propojuje původní ovládací panel a řídicí jednotku vířivky **MSpa Tribeca F-TR062W**. Zpřístupňuje ovládání a diagnostiku v Home Assistantu přes místní síť. Funguje bez účtu a cloudu MSpa. Návod vychází z panelu `M22W(T)-DB(WIFI) Rev2.0`.

**Stav projektu · Ve vývoji.** Na tomto panelu byl ověřen přenos teploty, nastavení cílové teploty a povely pro bubliny. Diagnostiku F0, F1 a výpadků UART jsme ověřili s odpojenou řídicí jednotkou, včetně zobrazení v Home Assistantu. Zpětná vazba fyzického chodu filtrace, ohřevu a UV-C závisí na stavových rámcích jednotky. U ozonu jsme zachytili povely panelu `0x0E`. Fyzická reakce řídicí jednotky na povel z Home Assistantu a protokol časovače zůstávají neověřené. [Záznamy z ověřování](docs/STAV.md)

## Instalace

1. Ověřte revizi panelu, napájení a orientaci konektoru. Připravte ESP32-WROOM-32U a převodník úrovní. [Schéma, piny a fotografie](docs/wiring/README.md)
2. Vyberte jednu jazykovou variantu a přidejte přihlašovací údaje do místního `secrets.yaml`. [Český YAML](esphome/mspa-f-tr062w.cs-CZ.yaml) · [Anglický YAML](esphome/mspa-f-tr062w.yaml)
3. Nahrajte firmware přes ESPHome a přidejte zařízení do Home Assistantu. Před prvním ovládáním zkontrolujte teplotu a stav obou směrů UART. [Instalační postup a zkoušky](docs/esphome-f-tr062w.cs-CZ.md)

Most je zapojený mezi panel a jednotku. Při odpojení nebo poruše ESP32 může panel ztratit spojení. Původní ochrany vířivky musejí zůstat v provozu. [Zapojení a původní přímé propojení](docs/wiring/README.md)

![Ovládací deska MSpa Tribeca F-TR062W, revize 2.0](assets/images/f-tr062w-panel-pcb.jpg)

## Původ a licence

Projekt vychází z francouzského projektu MSPA-ESP32-EEDOMUS od Etienna. Jeho autorské uvedení je součástí licence MIT. [Původní projekt ve francouzštině](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS) · [Licence](LICENSE)
