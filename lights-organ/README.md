# Orgă de lumini cu ESP32

Patru matrici WS2812B 8x8 (256 LED-uri) care reacționează la muzică.

| Matrice | Culoare | Se aprinde la |
|---|---|---|
| 1 | roșu | bas, 40-250 Hz |
| 2 | verde | medii, 250-2000 Hz |
| 3 | albastru | înalte, 2-8 kHz |
| 4 | portocaliu | liniște de cel puțin 1 s |
| toate | alb | beat, flash de ~50 ms |

> **Atenție:** flash-urile puternice pot declanșa crize la persoanele cu epilepsie
> fotosensibilă. Codul le limitează la cel mult 3 pe secundă.

## Componente

- placă ESP32 clasică (ESP32-WROOM DevKit; codul nu este făcut pentru S2/S3/C3)
- microfon cu preamplificator MAX4466
- 4 matrici WS2812B 8x8
- 74AHCT125 (ridică semnalul de date de la 3,3 V la 5 V) și un condensator de 100 nF
- o rezistență de 330 Ω
- 4 condensatoare de 1000 µF / minimum 6,3 V
- sursă de 5 V: 10 A pentru setările implicite, 20 A pentru luminozitate maximă
- 4 siguranțe de 5 A, câte una pe matrice

## Schema de conexiuni

### Alimentare

```
Sursa 5 V (+) ──┬── siguranță 5 A ── matricea 1, 5V
                ├── siguranță 5 A ── matricea 2, 5V
                ├── siguranță 5 A ── matricea 3, 5V
                ├── siguranță 5 A ── matricea 4, 5V
                ├── 74AHCT125, pin 14 (VCC)
                └── ESP32, pin 5V / VIN

Sursa 5 V (-) ──┬── GND matricile 1-4 (fir separat la fiecare)
                ├── 74AHCT125, pin 7 (GND)
                └── ESP32, GND
```

- La fiecare matrice, un condensator de 1000 µF între 5V și GND (atenție la polaritate).
- Condensatorul de 100 nF, între pinii 14 și 7 ai 74AHCT125, cât mai aproape de el.
- Toate masele (GND) trebuie legate împreună.
- Fire de minimum 1 mm² (18 AWG) către fiecare matrice, mai groase pe traseul comun.

### Semnalul de date

```
ESP32         74AHCT125
GPIO18 ───► pin 2 │ pin 3 ───[330 Ω]───► DIN matricea 1 (bas)
                                         DOUT ───► DIN matricea 2 (medii)
                                                   DOUT ───► DIN matricea 3 (înalte)
                                                             DOUT ───► DIN matricea 4 (liniște)

74AHCT125, pinul 1 (activare canal folosit)    ───► GND
74AHCT125, pinii 4, 10, 13 (canale nefolosite) ───► 5 V
74AHCT125, pinii 5, 9, 12 (intrări nefolosite) ───► GND
74AHCT125, pinii 6, 8, 11 (ieșiri nefolosite)  ───► neconectați
```

Doar **datele** se înseriază. Alimentarea (5V și GND) vine separat de la sursă la fiecare
matrice, ca în schema de mai sus. Dacă o matrice se defectează, cele de după ea nu mai
primesc date.

### Microfon

```
MAX4466 VCC ───► ESP32 3V3   (nu 5 V!)
MAX4466 GND ───► ESP32 GND
MAX4466 OUT ───► ESP32 GPIO34
```

Ține firul OUT scurt și departe de firele de alimentare ale LED-urilor.

> Dacă sursa de 5 V este conectată la pinul 5V/VIN, deconectează-o de la placă înainte
> să conectezi USB-ul, dacă nu știi sigur că placa ta are protecție între cele două.
> GND rămâne conectat.

## Încărcarea codului

### Arduino IDE

1. În *Boards Manager*, instalează **esp32** de la Espressif, versiunea **3.x**.
2. În *Library Manager*, instalează **FastLED** și **arduinoFFT** (versiunea 2.x).
3. Deschide `lights-organ.ino`, alege placa **ESP32 Dev Module** și portul, apoi Upload.

### PlatformIO

1. Instalează VS Code și extensia **PlatformIO IDE**.
2. Deschide folderul `lights-organ` și apasă → (Upload) în bara de jos.

## Prima pornire și reglaje

La pornire, matricile se aprind pe rând: roșu, verde, albastru, portocaliu. Dacă ordinea
diferă, verifică ordinea în care sunt înseriate. Dacă de la o matrice încolo nu se mai aprinde
nimic, verifică legătura DOUT → DIN dinaintea ei. Dacă diferă culorile, schimbă `COLOR_ORDER`.

Deschide Serial Monitor la 115200 baud ca să vezi nivelurile, apoi modifică `config.h`:

| Problemă | Ce modifici |
|---|---|
| matricea 4 nu se aprinde în liniște | mărește `SILENCE_RMS` puțin peste `rms` afișat în liniște |
| matricea 4 se aprinde când muzica e înceată | micșorează `SILENCE_RMS` sau mărește câștigul microfonului |
| benzile se aprind fără muzică | mărește `*_MIN_LEVEL` |
| o bandă stă aprinsă prea mult | mărește `BAND_ON_RATIO` și `BAND_OFF_RATIO` |
| prea multe flash-uri | mărește `BEAT_RATIO` (ex. 1.6) |
| prea puține flash-uri | micșorează `BEAT_RATIO` (ex. 1.25) |

Câștigul microfonului se reglează din potențiometrul mic de pe spatele MAX4466.

**Luminozitate maximă:** cu o sursă de 5 V / 20 A, pune `BRIGHTNESS` la 255 și
`MAX_MILLIAMPS` la 16000.
