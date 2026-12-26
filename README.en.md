<div align="center">

<p>
  <a href="README.md"><strong>🇹🇷 Türkçe</strong></a> &nbsp;|&nbsp;
  <strong>🇬🇧 English</strong>
</p>

# Smart RGBW Desk Lamp — 3-Board Single-Sided DIY Hardware Project

**A compact, home-etchable (`F.Cu` only, `0 vias`, `0 B.Cu` tracks), `64 × 64 mm` stacked smart RGBW desk lamp powered by a single 1S Li-Ion cell or USB-C.**

[![KiCad](https://img.shields.io/badge/KiCad-10.0.9-314CB0?style=for-the-badge&logo=kicad&logoColor=white)](https://www.kicad.org/)
[![MCU](https://img.shields.io/badge/MCU-ATmega328P--AU%208MHz-00979D?style=for-the-badge&logo=arduino&logoColor=white)](board2_mcu_ui/)
[![PCB](https://img.shields.io/badge/PCB-Single--Sided%2064x64mm-2E7D32?style=for-the-badge)](#3d-pcb-previews)
[![ERC/DRC](https://img.shields.io/badge/ERC%20%2F%20DRC-0%20Errors-16A34A?style=for-the-badge)](#verified-erc--drc--mechanical-alignment)
[![License](https://img.shields.io/badge/License-MIT-F59E0B?style=for-the-badge)](LICENSE)

<br>

<img src="docs/images/hero_lamp.jpg" alt="Smart RGBW Desk Lamp — 3-Board Modular Stack" width="880" />

</div>

---

> [!WARNING]
> **Hardware Build & Test Status:** All three boards have been verified in `KiCad 10.0.9` with **0 ERC violations**, **0 critical DRC violations**, and **0.000 mm** inter-board alignment tolerance; however, **this design has not yet been physically fabricated or tested on real hardware.** If you build it, bring up the stack one board at a time—verify the 5V/battery rail and 11.4V boost output on Board 1 first, confirm the `3.3V` rail on Board 2 next, and only then mate all three boards together.

## Overview

This open-source hardware project is a portable, rechargeable smart desk lamp engineered specifically for **at-home single-sided PCB fabrication** (toner transfer or UV exposure) without plated through-hole vias or double-sided alignment headaches.

- **True Dual-Purpose Lighting:** Combines **12× 2835 Warm White (3000K, 0.5W, CRI>80)** LEDs for comfortable task lighting with **12× 5050 3-chip RGB** LEDs for ambient color and animations.
- **Modular 3-Deck Stack (`64.0 × 64.0 mm`):** Separates high-current power conversion, MCU/UI logic, and high-heat LEDs across three vertically stacked boards joined by standard `2.54 mm` headers and M3 corner standoffs.
- **Zero-Compromise Power & Safety:** `TP4056` 800 mA USB-C charger, `DW01A` + dual `AO3400A` Li-Ion protection BMS, seamless power-path switching, `MT3608` 11.4V boost converter with true `0 µA` high-side shutdown (`Q_BST_HI`), and an onboard `10k NTC` thermal throttle (60°C onset).
- **Direct USB-C Programming & Tactile Controls:** Built-in `CH340C` USB-to-UART bridge (isolated on its own USB-only LDO so it draws `0 µA` on battery), `EC11` rotary encoder with push switch, 3 tactile buttons, and a 5-LED battery gauge.

---

## 3D PCB Previews

| Bottom Deck — Board 1 (`Power & Boost`) | Middle Deck — Board 2 (`MCU & UI`) | Top Deck — Board 3 (`LED & Thermal`) |
| :---: | :---: | :---: |
| <img src="docs/images/board1_3d.png" alt="Board 1 Power & Boost 3D PCB" width="270"/> | <img src="docs/images/board2_3d.png" alt="Board 2 MCU & UI 3D PCB" width="270"/> | <img src="docs/images/board3_3d.png" alt="Board 3 LED & Thermal 3D PCB" width="270"/> |
| USB-C, `TP4056`, `DW01A` BMS, `MT3608` 11.4V Boost, `4× AO3400A` PWM MOSFETs | `ATmega328P-AU` (8 MHz), `CH340C`, Dual `3.3V` LDOs, `EC11`, 3 Buttons, 5-LED Gauge | `12× 2835` Warm White + `12× 5050` RGB LEDs, `10k NTC`, Copper Thermal Pour |
| [Files](board1_power_boost/) · [Schematic PDF](board1_power_boost/board1_schematic.pdf) | [Files](board2_mcu_ui/) · [Schematic PDF](board2_mcu_ui/board2_schematic.pdf) | [Files](board3_led_thermal/) · [Schematic PDF](board3_led_thermal/board3_schematic.pdf) |

---

## System Architecture & Inter-Board Bus

<div align="center">
  <img src="docs/images/stack_architecture_en.svg" alt="3-Board Stack Architecture" width="760"/>
</div>

<br>

<div align="center">
  <img src="docs/images/jpwr_pinout_en.svg" alt="J_PWR 1x8 Inter-Board Header Pinout" width="740"/>
</div>

### Inter-Board Headers (`2.54 mm` Pitch, `0.000 mm` Stack Alignment)
- **`J_PWR` (`1×8`, Board 1 ↔ Board 2):** `1:GND` · `2:VSYS` · `3:VBAT_DIV` · `4:CHRG_ADC` · `5:VBUS_5V` · `6:USB_DP` · `7:USB_DN` · `8:BOOST_EN`
- **`J_PWM` (`1×4`, Board 2 → Board 1):** `1:PWM_G (D5)` · `2:PWM_R (D3)` · `3:PWM_B (D6)` · `4:PWM_W (D9)`
- **`J_LED` (`1×7` long stackable, Board 1 ↔ Board 2 ↔ Board 3):** `1:G_DRV` · `2:R_DRV` · `3:B_DRV` · `4:+11V4` · `5:NTC_SENSE (A6)` · `6:AGND` · `7:W_DRV` *(Pins 1–4 and 7 pass straight through Board 2; Board 2 taps only Pins 5–6 for NTC sensing).*

---

## ATmega328P-AU Pinout Diagram

<div align="center">
  <img src="docs/images/atmega328p_pinout_en.svg" alt="ATmega328P-AU TQFP-32 Pinout Diagram" width="760"/>
</div>

---

## Verified ERC / DRC & Mechanical Alignment

Every board was audited via `kicad-cli` (KiCad 10.0.9) and a cross-board alignment script:

| Board | Dimensions | Vias / B.Cu Tracks | ERC | DRC Unconnected | Shorts / Clearance / Crossings | 0Ω Bridges |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Board 1** (`board1_power_boost`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `0` |
| **Board 2** (`board2_mcu_ui`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `57` *(22× 0603 SMD, 23× 0805 SMD, 12× B.Cu Axial)* |
| **Board 3** (`board3_led_thermal`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `0` |

- **Mechanical & Electrical Registration:** M3 mounting holes `H1..H4` at `(4,4)`, `(60,4)`, `(60,60)`, `(4,60) mm` and every pin of `J_PWR`, `J_PWM`, and `J_LED` match across all mating boards to **`0.000 mm`**.
- **Board 2 Single-Sided Routing:** Uses standard `0Ω` jumper resistors (`0603`/`0805` on `F.Cu`, plus 12 through-hole `1/4W` axial `0Ω` resistors mounted on the non-copper `B.Cu` side) to eliminate all vias and bottom-layer copper while maintaining verified single-net continuity across `GND` and `MCU_MOSI`.

---

## Repository Layout & Home Fabrication

```text
rgbw_desk_lamp/
├── board1_power_boost/   # Bottom deck KiCad project + 1:1 Toner/UV/Assembly/Schematic PDFs + SVG
├── board2_mcu_ui/        # Middle deck KiCad project + 1:1 Toner/UV/Assembly/Schematic PDFs + SVG
├── board3_led_thermal/   # Top deck KiCad project + 1:1 Toner/UV/Assembly/Schematic PDFs + SVG
├── firmware/             # ATmega328P-AU Arduino firmware (.ino)
├── docs/images/          # 3D PCB renders & vector pinout diagrams (EN + TR)
├── BOM_Malzeme_Listesi.csv
├── PIN_DIYAGRAMI.md
└── RGBW_Masa_Lambasi_Pin_Diyagrami_ve_Teknik_Kilavuz.pdf
```

### Printing 1:1 Etch Artwork
- **Toner Transfer:** Print `*_TONER_TRANSFER_AYNALI_1to1.pdf` (mirrored, B&W) at **100% / Actual Size** on a laser printer.
- **UV Photoresist:** Print `*_UV_DUZ_1to1.pdf` (non-mirrored, B&W) at **100% / Actual Size** onto transparency film.
- **Assembly Reference:** Use `*_MONTAJ_HARITASI.pdf` and [BOM_Malzeme_Listesi.csv](BOM_Malzeme_Listesi.csv) during soldering.

---

## License

Released under the **MIT License** — see [LICENSE](LICENSE) for details.
