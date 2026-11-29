# UART protokol MSpa Tribeca F-TR062W

[English](protocol.en.md) · [Záznamy měření](STAV.md) · [Zapojení](wiring/README.md) · [Zkoušky v ESPHome](esphome-f-tr062w.cs-CZ.md)

Tato reference platí pro F-TR062W s původním panelem `M22W(T)-DB(WIFI) Rev2.0` a komponentou `mspa_uart`. Záznam ze skutečné jednotky, odpověď simulátoru a chování převzaté z původního projektu jsou níže výslovně označené.

## Linky a směr přenosu

Oba sériové porty používají `9600 8N1`. Každý bajt se přenáší s jedním startovacím bitem, osmi datovými bity od nejnižšího bitu a jedním stop bitem, bez parity. ESP32 vede panel a jednotku na samostatných UART linkách s převodníkem logických úrovní. [Schéma a ověřené vodiče](wiring/README.md)

| Port v logu | `<<<` znamená RX ESP32 | `>>>` znamená TX ESP32 |
| --- | --- | --- |
| `[CONTROLLER]` | Jednotka → GPIO16 | GPIO17 → jednotka |
| `[PANEL]` | Panel → GPIO14 | GPIO13 → panel |

Při aktivním mostu tvoří jedna zpráva od panelu obvykle dvojici `[PANEL] <<<` a `[CONTROLLER] >>>`. Zpráva od jednotky tvoří dvojici `[CONTROLLER] <<<` a `[PANEL] >>>`. Povel vytvořený Home Assistantem začíná vysíláním na portu `[CONTROLLER]`. Při izolovaném testu jsou zprávy od simulátoru na `[PANEL] >>>`.

## Čtyřbajtový rámec

Bajty v příkladech jsou hexadecimální. Číslování začíná nulou.

| Bajt | Pole | Funkce |
| --- | --- | --- |
| B0 | `A5` | Začátek standardního rámce. |
| B1 | `ID` | Typ zprávy. Výklad je svázaný se směrem a ID. |
| B2 | `D1` | Hodnota, bitové příznaky nebo parametr žádosti podle ID. |
| B3 | `CS` | Kontrolní součet `(B0 + B1 + B2) & 0xFF`. Na lince zůstane nejnižší bajt součtu. |

Příklad `A5 04 4B F4`. `A5` začíná rámec, `04` označuje cílovou teplotu a `4B` je dekadicky 75. Dělením dvěma vyjde 37,5 °C. Kontrolní součet je `(0xA5 + 0x04 + 0x4B) & 0xFF = 0xF4`.

Příklad `A5 08 03 B0`. `08` označuje vodní okruh a `03` je hodnota stavu. `0xA5 + 0x08 + 0x03 = 0xB0`. V izolovaném testu simulátor tímto rámcem potvrzoval průtok.

## Přehled zachycených ID

U požadavků `01`, `02`, `03`, `04`, `0E` a `15` tabulka popisuje hodnotu, kterou vysílá panel. Skutečný stav zařízení může přijít v jiném rámci od řídicí jednotky.

| B1 | Směr podle záznamu | B2 a celý rámec | Funkce a rozsah ověření |
| --- | --- | --- | --- |
| `01` | Panel → jednotka | `00` v `A5 01 00 A6`. Povel `01` má tvar `A5 01 01 A7`. | Požadavek ohřevu. Hodnota `00` je z místního záznamu. Zapnutí `01` dokládá původní projekt na jiné Tribece a most ho používá pro požadavek z HA. |
| `02` | Panel → jednotka | `00` vypnout `A5 02 00 A7`, `01` zapnout `A5 02 01 A8`. | Ověřený požadavek filtrace. V ESPHome z něj vzniká `Filtration Requested`. |
| `03` | Panel → jednotka | `00` vypnuto, `01`–`03` úroveň 1–3. `A5 03 02 AA` je úroveň 2. | Ověřená volba bublin. Pořadí volby v obou YAML odpovídá hodnotě bajtu. |
| `04` | Panel → jednotka | `D1 / 2` v °C. `28` = 20,0 °C, `4B` = 37,5 °C, `50` = 40,0 °C. | Ověřená cílová teplota z panelu. ESPHome při zápisu používá `round(2 × °C)` a v YAML nabízí 20–40 °C s krokem 0,5 °C. Aktualizace cílové teploty na displeji při změně z HA čeká na ověření. |
| `06` | Jednotka → panel | `D1 / 2` v °C. `A5 06 28 D3` = 20,0 °C, `A5 06 2B D6` = 21,5 °C, `A5 06 2C D7` = 22,0 °C. | Teplota vody z reálné jednotky. Izolovaný panel rovněž zobrazil simulovaných 20,0 °C a 26,0 °C. F0 níže používá stejný datový bajt. |
| `08` | Jednotka → panel | `A5 08 00 AD` v klidu a při chybějícím potvrzení. `A5 08 03 B0` potvrzovalo průtok v simulaci. | Stav vodního okruhu. Komponenta vystavuje celé `D1`, bit 0 používá jako převzatý příznak čerpadla a pro F1 vyžaduje přesnou hodnotu `03`. Fyzický průtok nebyl při izolované zkoušce měřen. |
| `09` | Panel → ESP32 při izolované zkoušce | Pouze `00` v `A5 09 00 AE`. | Vysílá se jak při vynechání `06`, tak při úplném tichu a při nedokončené startovní výměně. Z jeho samotné přítomnosti nelze určit konkrétní výpadek ani kód displeje. |
| `0B` | Oba směry | Zachycena stejná žádost a odpověď `A5 0B 00 B0`. | Ověřená výměna s hodnotou `00`. Nastavení ani zrušení odloženého ohřevu neukázalo rámec s počtem hodin. U jiné Aurory se `0B` používá jako čítač. [Záznam Aurory](https://github.com/johannesc/mspa-wifi#decoded-protocol) |
| `0D` | Panel → jednotka | `00` v `A5 0D 00 B2`. | Pravidelný provozní rámec zachycený také v klidu. Přesnou funkci parametru a případnou odpověď z tohoto záznamu nelze určit. |
| `0E` | Panel → jednotka | `01` zapnout `A5 0E 01 B4`, `00` vypnout `A5 0E 00 B3`. | Ozon potvrzený u izolovaného panelu po dosažení simulovaného stavu `08=03`. Při vypnutí zhasla i ikona filtrace a později přišel `02=00`. Fyzická odezva jednotky na povel z HA čeká na ověření. |
| `0F` | Panel → ESP32 při izolované zkoušce | `00` v `A5 0F 00 B4`. | Zachycen v provozu panelu i po jeho restartu bez jednotky. Hodnota z aktuálních záznamů neurčuje konkrétní akci. |
| `10` | Panel → ESP32 a simulátor → panel | `00` v `A5 10 00 B5`. | Druhý krok ověřené startovní výměny. Simulátor odpovídá stejným rámcem. |
| `11` | Panel → ESP32 a simulátor → panel | `00` v `A5 11 00 B6`. | První krok ověřené startovní výměny. Simulátor odpovídá stejným rámcem. |
| `12` | Jednotka → panel | `01` v `A5 12 01 B8`. | Rámec přicházel při všech třech úrovních bublin a v zachyceném úseku po vypnutí zmizel. Hodnota `01` nerozlišuje úroveň bublinek. |
| `15` | Panel → jednotka | `00` vypnout `A5 15 00 BA`, `01` zapnout `A5 15 01 BB`. | Ověřené povely panelu pro UV-C. Během izolované zkoušky O₃ zůstal `15=00`. Reakce jednotky na samostatný požadavek UV-C z HA čeká na ověření. |

V dlouhém záznamu skutečné jednotky chodilo `06` i `08` v mediánu po 1 019 ms. Běžné žádosti panelu se v klidu v témže záznamu opakovaly přibližně po devíti sekundách. Povel po stisku tlačítka může přijít mimo tento cyklus. Naměřené intervaly popisují konkrétní záznam.

Při porovnání s Aurorou se ve startovní výměně objevují i `07` a `0A`. Aurora používá `16` k nafukování a pro `04` má celé stupně. V záznamu jiné Tribecy při UV-C byly vedle `A5 15 01 BB` zachyceny i povely `A5 19 01 BF`. Místní most pro F-TR062W vysílá `15`. [Startovní záznam Aurory](https://github.com/johannesc/mspa-wifi#power-on-sequence) · [Zapnutí ohřevu v původním projektu](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS/blob/main/archive/logs/2026-03-21_05_Heating.txt) · [Záznam UV-C z jiné Tribecy](https://raw.githubusercontent.com/EtienneESP32/MSPA-ESP32-EEDOMUS/main/archive/logs/2026-03-21_09_UVC_State_Audit_60s_utf8.txt)

## Převzaté formáty a zpětná vazba

V zaznamenaném provozu fyzické jednotky F-TR062W se neobjevila zpětná vazba `1A` nebo `1B` ani rámec s hlavičkou `00`. Výskyty `1A=08` v izolovaném záznamu byly rámce vyslané simulátorem do panelu. Následující příklady jsou výpočty podle implementace mostu a původního projektu. [Implementace komponenty](../esphome/components/mspa_uart/mspa_uart.h) · [Původní popis `08`, `1A` a `1B`](https://github.com/EtienneESP32/MSPA-ESP32-EEDOMUS/blob/main/docs/mspa_full_reverse.md)

### `A5 1A D1 CS`

`D1` na B2 obsahuje bitové příznaky. B0, B1 a součet na B3 mají stejnou funkci jako u standardního rámce.

| Bit B2 | Maska | Význam v komponentě |
| --- | --- | --- |
| 0 | `0x01` | Indikátor filtrace. Výpočet skutečného stavu filtrace vyžaduje i nastavený bit 0 v posledním `08`. |
| 1 | `0x02` | Indikátor ohřevu. |
| 2 | `0x04` | Indikátor UV-C. |
| 3–7 | `0xF8` | Komponenta je pro výpočet stavu nečte. Původní projekt uvádí hodnotu `08` jako příklad připravenosti. |

Komponenta bere nastavený příznak z posledních 1,5 s jako aktivní. U filtrace sleduje i opakovanou vzestupnou hranu bitu 0 s odstupem větším než 400 ms a kratším než 1 500 ms. Při takto rozpoznaném blikání a vypnutém příznaku čerpadla v `08` vystaví upozornění na filtr. Například `A5 1A 07 C6` má nastavené všechny tři sledované bity.

### `A5 1B D1 D2 CS`

| Bajt | Pole | Funkce |
| --- | --- | --- |
| B0 | `A5` | Začátek rámce. |
| B1 | `1B` | Typ pětibajtové zpětné vazby. |
| B2 | `D1` | Úroveň bublin `00`–`03`. Při běžícím opakování povelu může výměnu potvrdit shodná úroveň. |
| B3 | `D2` | Znaménkový osmibitový offset od 30 °C. Výpočet je `30 + int8(D2)`. Výsledek se publikuje v povoleném rozsahu cílové teploty. |
| B4 | `CS` | `(B0 + B1 + B2 + B3) & 0xFF`. |

V příkladu `A5 1B 02 FD BF` je `02` úroveň 2 a `FD` v dvojkovém doplňku znamená −3. Výsledná teplota je 27 °C. Formát `04` používá půlstupně a nemá druhý datový bajt.

### `00 B1 B2 B3 CS`

B0 je hlavička `00`, B1 až B3 tvoří tři datové bajty a B4 je `(B1 + B2 + B3 - 0x11) & 0xFF`. Například `00 03 02 00 F4` má správný součet podle převzaté větve parseru. Pole B1 až B3 z něj komponenta nijak nevykládá. Platný rámec předá z panelu jednotce, pokud je most odemčený.

## Jak rámce zpracovává ESP32

- Z řídicí jednotky most předává jednotlivé bajty panelu. Dekódování, kontrolní součet a výpočet stavů ESPHome probíhají souběžně.
- Z panelu most předává úplné rámce podporovaného formátu s platným součtem. Při výchozím odemčení propouští i platná ID s nezdokumentovaným významem. Interní softwarový zámek propouští z panelu pouze `0D` a výchozí YAML ho nechává vypnutý.
- Parser považuje `A5` uvnitř rozpracovaného rámce za běžný bajt až do ověření součtu. Po chybném součtu se pokusí pokračovat od dalšího `A5` v nasbíraných bajtech.
- HA může odeslat `01`, `02`, `03`, `04` a `15`. U binárních přepínačů most při chybějící shodě se stavem zopakuje povel nejvýše třikrát v přibližně 2,5s cyklu. Povel bublin lze zopakovat také třikrát. Novější platný povel panelu pro stejnou funkci čekající opakování ruší. Cílová teplota opakování nepoužívá.
- Příkazy `0E` z panelu procházejí mostem. Ve vydané verzi se ozon a časovač ovládají na původním panelu.

## Odvozené chyby a časovač

| Zobrazení nebo entita | Co víme z bajtů a měření |
| --- | --- |
| `F0` | Panel ukázal 50,0 °C po `A5 06 64 0F` a F0 po `A5 06 65 10`. Návrat na `A5 06 28 D3` chybu vymazal. ESPHome hlásí odvozenou F0 pro `D1 > 0x64` v platném `06`. Návod uvádí rovněž teplotu pod 0 °C nebo poruchu snímače. Jejich konkrétní kódování zůstává nedoložené. |
| `F1` | S pravidelným `08=00` se po stisku FILTER na panelu objevila F1 asi za pět sekund. S `08=03` panel zůstal v režimu filtrace. ESP32 začne měřit od prvního platného `08=00` po požadavku `02=01` a hlásí F1 po nejméně pěti sekundách souvislých nul bez potvrzení. Mezery přes 2,5 s, jiná hodnota nebo požadavek `02=00` přeruší rozpracované okno. Již aktivní příznak smaže `08=03` nebo restart ESP32. |
| `---` | Panel ukázal pomlčky při ztrátě teplotních rámců i při ztrátě všech odpovědí. V obou situacích vyslal `A5 09 00 AE`. |
| `Controller UART Status` | ESPHome sleduje platné rámce `A5` a zvlášť `06`. Prvních pět sekund čeká na teplotu, čerstvý `06` hlásí příjem, další čerstvé `A5` bez `06` hlásí chybějící teplotní rámce a bez platného `A5` hlásí úplný výpadek. Stáří se posuzuje vůči pěti sekundám, stav se v YAML kontroluje každou sekundu. |
| `888` a `EEP` | Návod je sdružuje s `---` při problému komunikace nebo kabelu. Místní zkoušky doložily `---`. Další dva kódy nemají místní rámec, podle kterého by je šlo rozpoznat. |
| `TIMER` | Nastavení 1 h při souvislé simulaci rozblikalo ikonu budíku a displej se vrátil na 20,0 °C. Podržení TIMER ikonu zhaslo a teplota zůstala. Zachycené rámce při těchto akcích neměly parametr hodin. Zkouška 5 h měla stejný výsledek v UART záznamu. Reakce panelu nebo jednotky po vypršení odpočtu nebyla měřena. |

Význam chyb a práce s časovačem v návodu výrobce. [Tabulka chyb, strana 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16) · [Odložený ohřev, strana 12](https://www.landema.cz/data/files/E0502650-2025-TRIBECA-MANUAL.pdf#page=12)

## Čtení logu a bezpečná simulace

`mspa_log_level: DEBUG` zapne výpis obou portů. Číslo `seq` čísluje bloky samostatně pro každý port a `uptime` je čas výpisu na ESP32 v milisekundách. Blok se ukončuje po 15 ms bez bajtu, při změně směru nebo dosažení 32 bajtů. Jeden řádek tak může obsahovat více rámců nebo část rámce. Při společném restartu panelu a ESP32 se síťový log obnoví až po připojení. [Nastavení záznamu](esphome-f-tr062w.cs-CZ.md)

Při zkoušce s fyzicky odpojenou řídicí jednotkou lze přes šifrované API použít `bench_panel_uart`. Akce bere celé čtyřbajtové nebo pětibajtové `A5` zprávy jako pole dekadických bajtů. Hlídá rozsah 0–255, délku, kontrolní součet a alespoň třísekundový klid na portu jednotky. Zkušební rámce posílá do panelu a jeho odpovědi směrem k jednotce během testu zadrží. Akce `bench_panel_stop`, příjem bajtu od jednotky nebo uplynutí 120 sekund od zahájení test ukončí. Po studeném startu se osvědčilo zopakovat dotazy `11` a `10` a pak zhruba každou sekundu vysílat `06` a `08`. [Postup a dekadické příklady](esphome-f-tr062w.cs-CZ.md#zkoušky-s-odpojenou-jednotkou)

Přes `f1_replay_sample` lze zvlášť ověřit entitu F1. Akce vyhodnocuje `08=00` nebo `08=03` a požadavek na filtraci v paměti ESP32. Teplotní rámec poslaný do izolovaného panelu může dočasně vyvolat F0 v ESPHome. Entita teploty vody dál vychází ze skutečného příjmu. Stav UART v testu má příponu `(test)`. Ukončením zkoušky se obnoví stav založený na skutečné telemetrii.
