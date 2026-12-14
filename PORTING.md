# LCR-T10H / LGT8F328P port

This branch is a port of **m-firmware 1.57m** to the **LCR-T10H** tester with
an **LGT8F328P** MCU.

## Repository model

- `vendor` — untouched extracted m-firmware sources; tags `v1.57m`, ...
- `lgt8f328p-port` — active port for LCR-T10H.
- `v1.57m` — pristine 1.57m baseline.

Upstream:

- https://github.com/kubi48/TransistorTester-source

The `vendor` branch is an orphan branch containing only the extracted
m-firmware tree. Future upstream releases are imported as new vendor commits
and tags, then the port branch is rebased onto the new tag.

## Target hardware

| Function | Pin |
|---|---|
| MCU | LGT8F328P QFP32L, 16 MHz crystal, 32 KB flash, 2 KB RAM |
| Test pins TP1/TP2/TP3 | PC0/PC1/PC2 |
| Rl (680 Ω) TP1/TP2/TP3 | PB0/PB2/PB4 |
| Rh (470 kΩ) TP1/TP2/TP3 | PB1/PB3/PB5 |
| LCD ST7565R/UC1701X | PD0 /RES, PD1 A0, PD2 SCL, PD4 SI; CS tied |
| IR receiver | PD3 |
| Power latch | PD6 |
| Test button | PD7 |
| 2.5 V reference (TL431) | PC4 |
| Battery | PC5 |

PC3 is probably not connected; do not enable the Zener option without
verification.

## First-build baseline

Only hardware adaptation. All optional functions stay at the **upstream
1.57m author defaults** — if a feature is enabled by default, leave it
enabled; if it is disabled by default, leave it disabled.

Do not modify `config.h` beyond what the hardware requires: display, pin
mapping, power latch, button, IR, battery, EEPROM and ADC. Additional
features are separate commits after the baseline works.

## LGT8F328P specifics

- Switch to the external 16 MHz crystal at startup.
- Enable 1 KB emulated EEPROM: `LGT_ECCR = 0x4c`; write sequence
  `EECR = 0x04` then `EECR = 0x02`.
- Use `DATA_FLASH`; keep `DATA_EEPROM` disabled.
- ADC is 12-bit: `ADC_DIV=4096`, `ADC_RAW10=ADCW>>2`.
- Internal reference is 1.024 V; `ADC_CHAN_BANDGAP (0x0e)` is AGND on LGT.
- Keep ADC clock at 125 kHz.
- Enable the internal DAC for the analog comparator (AC0/`C0BG`), otherwise
  small capacitors read far too low.
- Program limit with the emulated EEPROM is about **30 720 B**.

## Status

Baseline validated on hardware on **2026-12-14**:

- build: **28 350 B**, 0 warnings, `.eeprom` 22 B,
- flash: **28 350 B verified**,
- LCD ST7565R/UC1701X works; font 6×8 and `v1.57m` welcome screen visible,
- battery monitoring: `Bat 3.98V ok`,
- test button works,
- first boot after flashing shows `Checksum Error!` (expected),
- after `Kompensacja` + save, power-cycle shows no checksum error,
- capacitor measurement was close to the value marked on the component.

Still to validate in later stages:

- menu navigation and all UI screens,
- resistor, diode, transistor and inductor measurements,
- ESR accuracy,
- long-term stability and battery thresholds.

Component measurements and ESR are not part of the first baseline.
