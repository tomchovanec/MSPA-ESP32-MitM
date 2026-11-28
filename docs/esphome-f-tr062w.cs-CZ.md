# ESPHome pro MSpa F-TR062W

[Konfigurace](../esphome/mspa-f-tr062w.yaml) vychází z původního řadiče a obsahuje čtyři sítě Wi-Fi ze vzoru, ESPHome API, OTA, webové rozhraní a entity vířivky. Používá DHCP; adresa `192.168.1.178` z původního příkladu patří jinému zařízení.

**Konfigurace je experimentální.** Při aktivním testu panel zobrazoval teplotu a ESP32 předával povely panelu řídicí jednotce. Zapojení i synchronizace s HA se stále ověřují. Pro další test je v YAML zapnuté obousměrné logování UART s označením obou portů. [Výsledky a postup testu](STAV.md) Převzatá komponenta není průhledný převodník: ze směru panel → vířivka předává pouze rámce, kterým rozumí a mají platný kontrolní součet. Ostatní může zahodit. Selhání ESP32 může vyřadit panel. Na skutečnou vířivku nepřipojujte konfiguraci před ověřením komunikace, napětí a chování na testovacím prostředí. Ověřte také chování nastavení teploty, filtrace, ohřevu a ochranných funkcí.

Starší verze tohoto YAML posílala při startu vypínací příkazy pro filtraci, ohřev a UVC. Aktuální verze nastavuje u všech tří přepínačů `restore_mode: DISABLED`, aby ESPHome tyto akce při startu samo nevyvolávalo. Zkontrolujte výsledek v logu po restartu s odpojenou vířivkou; uvedená změna nezaručuje další chování původní komponenty ani celého systému.

## Instalace

Do ESPHome Dashboardu zkopírujte konfiguraci `mspa-f-tr062w.yaml`. ESPHome si při sestavení stáhne komponentu `mspa_uart` z větve `main` tohoto repozitáře. Kontrolu změn provádí po uplynutí jedné minuty od posledního stažení. Po zveřejnění nové verze komponenty spusťte `Install`, aby se nová verze zkompilovala do firmwaru. Do svého `secrets.yaml` vedle YAML doplňte vlastní hodnoty:

```yaml
# Použijte své dosavadní klíče Wi-Fi a webového serveru:
wifi_ssid_iot: "..."
wifi_password_iot: "..."
wifi_ssid_dilna: "..."
wifi_password_dilna: "..."
wifi_ssid_pracovna: "..."
wifi_password_pracovna: "..."
wifi_ssid_tominet: "..."
wifi_password_tominet: "..."
wifi_password_n3: "..."

# API klíč použitý v lokální konfiguraci:
encryption_key: "BASE64_32_BAJTU"
```

API klíč musí být Base64 zakódovaných 32 náhodných bajtů, heslo hotspotu alespoň 8 znaků. Konfigurace používá `wifi_password_iot` i pro OTA a záložní hotspot; webové rozhraní používá `wifi_password_n3`. Zástupné hodnoty nahraďte skutečnými a nikdy je neukládejte do veřejného repozitáře. Vzorové hodnoty z dotazu pro jiné zařízení nejsou v repozitáři uložené. První nahrání proveďte přes USB podle pokynů ESPHome a teprve po ověření zařízení přidejte přes integraci ESPHome v Home Assistantu.

Piny jsou `GPIO16` RX a `GPIO17` TX na straně vířivky; `GPIO14` RX a `GPIO13` TX na straně panelu. `GPIO` nejsou 5V tolerantní; vhodnost převodníku a úrovně je nutné předem ověřit. Viz [návrh zapojení](wiring/README.md).

Entita `Bubbles` má volby `Off`, `Level 1`, `Level 2` a `Level 3` v pořadí podle hodnot UART. `Target Temperature` má krok 0,5 °C. Obě entity zobrazí požadavek při změně z panelu i z HA. Pro komunikaci s HA není potřeba Eedomus ani cloud MSpa. [Výsledky a stav ověření](STAV.md)

## Diagnostika F1

Entita `F1 Flow Fault (Inferred)` je dostupná ve webovém rozhraní ESPHome a v Home Assistantu. Po žádosti o filtraci vyhodnotí souvislou sérii stavů `0x08=00` trvající alespoň pět sekund. Stav hlásí odvozenou F1 ověřenou na samostatném panelu. Po detekci se uchová do potvrzení chodu stavem `0x08=03` nebo do restartu ESP32. Výpadek komunikace sám entitu neaktivuje. Pro aktualizaci z dřívější verze nahrajte i nový YAML, který tuto entitu registruje.

Pro funkční zkoušku s fyzicky odpojenou řídicí jednotkou zavolejte `f1_replay_sample` s `request_filter: true` a `circuit_status: 0` zhruba jednou za sekundu. Simulovaný rámec se zpracuje v odděleném diagnostickém stavu a změní zobrazení entity F1, pokud je podmínka splněná. Rámce zůstávají v paměti ESP32. Simulaci ukončí akce `f1_replay_stop`, příjem skutečného bajtu z jednotky nebo uplynutí 120 sekund. Akce odmítne zahájit zkoušku při aktuálním provozu na straně jednotky.

S fyzicky odpojenou řídicí jednotkou lze přes `bench_panel_uart` poslat testovací rámec přímo na původní displej. Parametr `frame` je pole bajtů včetně kontrolního součtu. Například `[165, 6, 40, 211]` odpovídá `A5:06:28:D3` a teplotě 20,0 °C. Přenos povelů k řídicí jednotce se během testu pozastaví. Obnoví ho akce `bench_panel_stop`, příjem skutečného bajtu z jednotky nebo uplynutí 120 sekund od prvního testovacího rámce.

## Diagnostika F0

Entita `F0 Temperature Fault (Inferred)` vyhodnocuje platné teplotní rámce `0x06` z řídicí jednotky. Při hodnotě nad 50 °C hlásí F0 a po návratu do rozsahu se stav vymaže. Samostatný panel zobrazil při `A5:06:64:0F` 50,0 °C, při `A5:06:65:10` F0 a při návratu na `A5:06:28:D3` opět 20,0 °C. Návod uvádí také teplotu pod 0 °C a závadu snímače. Jejich přesný zápis na UART zatím není ověřený. [Návod MSpa, strana 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16)

S fyzicky odpojenou řídicí jednotkou lze použít stávající `bench_panel_uart` i pro zkoušku F0 na displeji a v Home Assistantu. ESPHome při testovacím rámci `0x06` dočasně vyhodnotí F0 z testovací hodnoty. Ukončení přes `bench_panel_stop` obnoví poslední skutečný stav nebo stav bez údaje, pokud jednotka žádnou teplotu neposlala.

## Stav komunikace UART

Entita `Controller UART Status` je dostupná v ESPHome i Home Assistantu. Po startu čeká až pět sekund na první platnou teplotu. Pak rozlišuje tyto případy.

| Stav entity | Příjem z řídicí jednotky |
| --- | --- |
| `Receiving temperature` | V posledních pěti sekundách přišel platný teplotní rámec `0x06`. |
| `Temperature frames missing` | Platné rámce `A5` dál přicházejí, ale teplotní `0x06` chybí alespoň pět sekund. |
| `No valid controller frames` | Alespoň pět sekund nepřišel žádný platný rámec `A5`. |

Pět sekund je časový limit diagnostiky ESPHome. Při úplném přerušení odpovědí zobrazil testovaný panel `---`. Významy `888` a `EEP` jsou v návodu uvedeny společně s `---`. Jejich rozlišení na UART zůstává neověřené. [Návod MSpa, strana 16](https://the-mspa.com/wp-content/uploads/2023/03/E0502574-2023-TRIBECA-MANUAL-EN.pdf#page=16)

Při zkoušce přes `bench_panel_uart` vychází entita z rámců skutečně poslaných na izolovaný panel a přidá ke stavu označení `(test)`. Po ukončení zkoušky opět ukazuje příjem z řídicí jednotky.
