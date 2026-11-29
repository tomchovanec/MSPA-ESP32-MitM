# MSpa Tribeca F-TR062W v ESPHome

[English](esphome-f-tr062w.en.md) · [Přehled](../README.md) · [Schéma a piny](wiring/README.md) · [Protokol UART](protocol.cs-CZ.md)

## Instalace

Konfigurace používají ESP32-WROOM-32U, desku `esp32dev`, Arduino a dva porty UART na 9600 Bd, 8N1. Sestavení bylo ověřeno v ESPHome 2026.11.0. Dosavadní zkoušky na zařízení proběhly v ESPHome 2026.11.1.

1. Do konfiguračního adresáře ESPHome vložte jeden soubor. Obě varianty mají stejné jméno zařízení `mspa-esp32`, stejné piny a stejné funkce. [Český YAML](../esphome/mspa-f-tr062w.cs-CZ.yaml) · [Anglický YAML](../esphome/mspa-f-tr062w.yaml)
2. Zkopírujte vzor do místního souboru `secrets.yaml` nebo přidejte uvedené klíče do existujícího. Doplňte vlastní síť `wifi_ssid` a `wifi_password`, API klíč `encryption_key` a samostatná hesla pro OTA, záložní přístupový bod a místní web. API klíč je 32 náhodných bajtů zakódovaných v Base64. Skutečné údaje uchovávejte místně. [Vzor secrets.yaml](../esphome/secrets.yaml.example) · [Šifrování ESPHome API](https://esphome.io/components/api/#configuration-variables)
3. V ESPHome ověřte konfiguraci a první firmware nahrajte přes USB. ESPHome při sestavení stáhne komponentu `mspa_uart` z verze Git uvedené v konfiguraci. U dalších vydání použijte YAML ze stejné označené verze jako komponentu. [Instalace ESPHome](https://esphome.io/install/getting-started/)
4. Připojte most podle schématu a ověřte teplotu v panelu a v ESPHome. Při prvním ověření stačí číst stav. Před ovládáním motoru, ohřevu nebo UV‑C připravte vířivku podle návodu výrobce. [Zapojení a kontrolní postup](wiring/README.md) · [Návod MSpa](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf)
5. V Home Assistantu otevřete **Nastavení → Zařízení a služby** a přidejte nalezené zařízení ESPHome. Při ručním přidání použijte `mspa-esp32.local` nebo jeho adresu z DHCP, port `6053` a stejný `encryption_key`. [Integrace ESPHome](https://www.home-assistant.io/integrations/esphome/)

Při přechodu ze starší konfigurace upravte původní zařízení v ESPHome a ponechte jeho jméno, API klíč a heslo potřebné k aktualizaci přes OTA. Změna jazyka může změnit identifikátory entit v Home Assistantu. Po přechodu zkontrolujte odkazy v automatizacích.

## Ovládání a stav

Cílovou teplotu lze nastavit od 20 do 40 °C v krocích po 0,5 °C. Bubliny mají tři stupně a vypnutý stav. Tyto dvě entity zobrazují poslední zpracovaný požadavek z panelu nebo Home Assistantu. Přepínače filtrace, ohřevu a UV‑C posílají požadavky a vyhodnocují zpětnou vazbu z dostupných rámců jednotky. Míru ověření jednotlivých funkcí najdete v záznamech. [Protokol a výsledky](STAV.md)

| Diagnostika | Co znamená |
| --- | --- |
| Požadavek filtrace | Poslední platný požadavek odeslaný přes `0x02`. |
| Stav vodního okruhu | Surová hodnota přijatého `0x08`. Hodnota `0x00` je obvyklá i v klidu. |
| F0 | Odvozuje se z teploty nad 50 °C v platném `0x06`. Na panelu bylo potvrzeno 50,0 °C bez F0, 50,5 °C s F0 a vymazání po návratu na 20,0 °C. Záporné teploty a závada snímače čekají na ověření. |
| F1 | Před potvrzením průtoku sleduje po požadavku filtrace souvislé `0x08=00` alespoň pět sekund. Potvrzení `0x08=03` nebo restart ESP32 stav vymaže. |
| Stav UART řídicí jednotky | Prvních pět sekund čeká na platnou teplotu. Pak odlišuje příjem `0x06`, chybějící teplotní rámce a výpadek všech platných rámců `A5`. |

Panel při ztrátě samotné teploty i při úplném přerušení odpovědí zobrazil `---`. Pět sekund je časový limit diagnostiky ESPHome. Samostatné signály `888` a `EEP` čekají na potvrzení. [Tabulka chyb výrobce, strana 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16)

Ozon a časovač se v této konfiguraci ovládají z původního panelu. Při simulovaném průtoku jsme zachytili povely panelu `0x0E` pro ozon. Nastavení TIMER na 1 h rozsvítilo ikonu budíku. V záznamu zatím nemáme povel s počtem hodin. [Záznamy z ověřování](STAV.md)

## Zkoušky s odpojenou jednotkou

Fyzicky odpojte řídicí jednotku i její napájení a ponechte připojený samostatně napájený panel a ESP32 podle schématu. Zkušební akce jsou dostupné přes šifrované ESPHome API a v Home Assistantu v **Nástroje pro vývojáře → Akce**. V seznamu hledejte následující názvy akcí. [Napájení při zkouškách](wiring/README.md) · [Akce ESPHome](https://esphome.io/components/api/#user-defined-actions)

| Akce | Použití |
| --- | --- |
| `f1_replay_sample` | S `request_filter: true` a `circuit_status: 0` ji volejte přibližně jednou za sekundu alespoň šest sekund. Vyhodnocení probíhá v paměti ESP32. |
| `f1_replay_stop` | Ukončí zkoušku F1 a obnoví skutečný stav. |
| `bench_panel_uart` | Pošle celý rámec s kontrolním součtem pouze na panel. Parametr `frame` je pole celých čísel. `[165, 6, 40, 211]` je 20,0 °C a `[165, 6, 101, 16]` je 50,5 °C pro zkoušku F0. |
| `bench_panel_stop` | Ukončí zkoušku panelu a obnoví běžné přeposílání a skutečné diagnostické stavy. |

Po studeném startu odpovězte na dotazy panelu `0x11` rámcem `[165, 17, 0, 182]` a `0x10` rámcem `[165, 16, 0, 181]`. Pro klidové zobrazení posílejte přibližně jednou za sekundu teplotu a stav okruhu `[165, 8, 0, 173]`. Vynecháním samotné teploty ověříte částečný výpadek. Zastavením všech rámců ověříte úplný výpadek. [Průběh ověřování panelu a rámce](STAV.md)

Zkušební akce vyžadují alespoň tři sekundy bez příjmu na UART jednotky. Při zkoušce panelu přibude ke stavu UART označení `(test)` a běžné odesílání povelů do jednotky se pozastaví. Režim zkoušky končí při příjmu dat ze skutečné jednotky nebo po dvou minutách. Před obnovením propojení s jednotkou použijte odpovídající ukončovací akci.

## Záznam UART a řešení potíží

- Podrobný záznam rámců zapnete změnou `mspa_log_level` z výchozí hodnoty `INFO` na `DEBUG` a nahráním konfigurace. V záznamu `[PANEL]` označuje port panelu a `[CONTROLLER]` port jednotky. `<<<` znamená příjem do ESP32 a `>>>` vysílání z ESP32. Pole `seq` čísluje dávky zvlášť pro každý port.
- Pokud stav UART po připojení ukazuje výpadek, zkontrolujte napájení převodníku, společnou zem a přiřazení RX/TX podle schématu. S přerušeným spojením lze původní přímé zapojení obnovit po odpojení napájení. [Schéma a návrat k původnímu zapojení](wiring/README.md)
- Pokud se zařízení v Home Assistantu neobjeví, ověřte jeho adresu v DHCP a přístup k portu `6053` z Home Assistantu. Poté přidejte ESPHome ručně. [Řešení potíží integrace](https://www.home-assistant.io/integrations/esphome/#troubleshooting)
