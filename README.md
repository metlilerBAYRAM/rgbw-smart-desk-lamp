<div align="center">

<p>
  <strong>🇹🇷 Türkçe</strong> &nbsp;|&nbsp;
  <a href="README.en.md"><strong>🇬🇧 English</strong></a>
</p>

# Akıllı RGBW Masa Lambası — 3 Katlı Tek Yüzlü (DIY) KiCad Projesi

**Evde üretilebilen (`F.Cu` tek yüzlü, `0 via`, `0 B.Cu` yol), `64 × 64 mm` üst üste takılan, USB-C şarjlı ve 1S Li-Ion pilli akıllı RGBW masa lambası donanım + yazılım projesi.**

[![KiCad](https://img.shields.io/badge/KiCad-10.0.9-314CB0?style=for-the-badge&logo=kicad&logoColor=white)](https://www.kicad.org/)
[![MCU](https://img.shields.io/badge/MCU-ATmega328P--AU%208MHz-00979D?style=for-the-badge&logo=arduino&logoColor=white)](board2_mcu_ui/)
[![PCB](https://img.shields.io/badge/PCB-Tek%20Y%C3%BCzl%C3%BC%2064x64mm-2E7D32?style=for-the-badge)](#3-kart-3d-pcb-%C3%B6nizlemeleri)
[![ERC/DRC](https://img.shields.io/badge/ERC%20%2F%20DRC-0%20Hata-16A34A?style=for-the-badge)](#do%C4%9Frulanm%C4%B1%C5%9F-erc--drc-ve-hizalama)
[![License](https://img.shields.io/badge/License-MIT-F59E0B?style=for-the-badge)](LICENSE)

<br>

<img src="docs/images/hero_lamp.jpg" alt="Akıllı RGBW Masa Lambası — 3 Katlı Modüler Donanım" width="880" />

</div>

---

> [!WARNING]
> **Fiziksel Prototip ve Test Durumu:** Bu proje yazılım/EDA ortamında (`KiCad 10.0.9`) **0 ERC**, **0 kritik DRC** ve **0.000 mm** 3-kart çapraz hizalama ile doğrulanmıştır; ancak **henüz fiziksel olarak üretilip (PCB basılıp) gerçek donanım üzerinde test edilmemiştir.** Üretmeyi düşünenlerin ilk enerji testini kademeli olarak (önce sadece Board 1 güç/boost ölçümü, ardından Board 2 `3.3V` kontrolü, en son 3 kart birleştirme şeklinde) yapması önemle tavsiye edilir.

## Bu Proje Nedir ve Ne İşe Yarar?

Tek bir **3.7V 18650 Li-Ion pil** veya **5V USB-C** ile çalışan, hem **gerçek sıcak beyaz çalışma ışığı (12× 2835 3000K, CRI>80)** hem de **tam renkli RGB efektler (12× 5050 RGB)** üretebilen, **evde toner transfer (ütü) veya UV pozlama ile basılabilen** modüler bir akıllı masa lambasıdır.

- **3 Katlı Kompakt Modüler Yapı (`64.0 × 64.0 mm`):** Güç/Boost, Mikrodenetleyici/UI ve LED/Termal katları M3 köşe vidaları ve 2.54 mm stackable header'larla üst üste takılır (**0.000 mm** pin hizalama).
- **Evde Üretime %100 Uygun:** 3 kartın tamamı yalnızca üst bakır (`F.Cu`) kullanır — **0 via**, **0 B.Cu bakır yol**.
- **Tam Pil & Termal Güvenlik:** `TP4056` (800 mA şarj) + `DW01A` / `2× AO3400A` BMS + `Power-Path` + `MT3608` 11.4V Boost (uykuda `0 µA` tam kesme) + `10k NTC` 60°C otomatik parlaklık kısma.
- **Tak-Çalıştır Programlama & Kontrol:** Dahili `CH340C` USB-UART ile USB-C üzerinden doğrudan Arduino IDE yazılım yükleme, `EC11` döner düğme, 3 taktil buton ve 5'li pil yüzde LED barı.

> **Yeni başlayanlar için görsel rehber:** Tüm pin açıklamaları, teknik özellikler ve montaj kontrol listesi için [RGBW_Masa_Lambasi_Pin_Diyagrami_ve_Teknik_Kilavuz.pdf](RGBW_Masa_Lambasi_Pin_Diyagrami_ve_Teknik_Kilavuz.pdf) ve [PIN_DIYAGRAMI.md](PIN_DIYAGRAMI.md) dosyalarına göz atabilirsiniz.

---

## 3 Kart 3D PCB Önizlemeleri

| Alt Kat — Board 1 (`Power & Boost`) | Orta Kat — Board 2 (`MCU & UI`) | Üst Kat — Board 3 (`LED & Thermal`) |
| :---: | :---: | :---: |
| <img src="docs/images/board1_3d.png" alt="Board 1 Power & Boost 3D PCB" width="270"/> | <img src="docs/images/board2_3d.png" alt="Board 2 MCU & UI 3D PCB" width="270"/> | <img src="docs/images/board3_3d.png" alt="Board 3 LED & Thermal 3D PCB" width="270"/> |
| USB-C, `TP4056`, `DW01A` BMS, `MT3608` 11.4V Boost, `4× AO3400A` PWM MOSFET | `ATmega328P-AU` (8 MHz), `CH340C`, `2× 3.3V LDO`, `EC11`, 3 Buton, 5 Pil LED'i | `12× 2835` Sıcak Beyaz + `12× 5050` RGB LED, `10k NTC`, Bakır Soğutma |
| [Klasör](board1_power_boost/) · [Şema PDF](board1_power_boost/board1_schematic.pdf) | [Klasör](board2_mcu_ui/) · [Şema PDF](board2_mcu_ui/board2_schematic.pdf) | [Klasör](board3_led_thermal/) · [Şema PDF](board3_led_thermal/board3_schematic.pdf) |

---

## Sistem Mimarisi ve Katlar Arası Bağlantı

<div align="center">
  <img src="docs/images/stack_architecture.svg" alt="3 Katlı Mimari ve Konnektör Bağlantı Şeması" width="760"/>
</div>

<br>

<div align="center">
  <img src="docs/images/jpwr_pinout.svg" alt="J_PWR 1x8 Konnektör Pinout" width="740"/>
</div>

---

## ATmega328P-AU Görsel Pin Diyagramı

<div align="center">
  <img src="docs/images/atmega328p_pinout.svg" alt="ATmega328P-AU TQFP-32 Görsel Pin Diyagramı" width="760"/>
</div>

---

## Doğrulanmış ERC / DRC ve Hizalama

Tüm 3 kart **KiCad 10.0.9 CLI** (`kicad-cli`) ile otomatik elektriksel (ERC), tasarım kuralı (DRC) ve 3 kart çapraz koordinat doğrulamasından geçirilmiştir:

| Kart | Boyut | Via / B.Cu | ERC | DRC Bağlantısız | Kısa Devre / Clearance / Crossing | 0Ω Köprü |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Board 1** (`board1_power_boost`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `0` |
| **Board 2** (`board2_mcu_ui`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `57` *(22× 0603, 23× 0805, 12× B.Cu Axial)* |
| **Board 3** (`board3_led_thermal`) | `64.0 × 64.0 mm` | `0 / 0` | **0** | **0** | `0 / 0 / 0` | `0` |

- **3 Kart Çapraz Hizalama:** `H1..H4` M3 delikleri `(4,4)–(60,60) mm` ile `J_PWR` (1×8), `J_PWM` (1×4) ve `J_LED` (1×7) soketlerinde maksimum pin sapması **`0.000 mm`**.

---

## Klasör Yapısı ve Evde Üretim Dosyaları

```text
rgbw_desk_lamp/
├── board1_power_boost/   # Alt kat KiCad projesi + Toner/UV/Montaj/Şema PDF + SVG
├── board2_mcu_ui/        # Orta kat KiCad projesi + Toner/UV/Montaj/Şema PDF + SVG
├── board3_led_thermal/   # Üst kat KiCad projesi + Toner/UV/Montaj/Şema PDF + SVG
├── firmware/             # ATmega328P-AU Arduino yazılımı (.ino)
├── docs/images/          # 3D PCB renderları ve vektörel pinout diyagramları
├── BOM_Malzeme_Listesi.csv
├── PIN_DIYAGRAMI.md
└── RGBW_Masa_Lambasi_Pin_Diyagrami_ve_Teknik_Kilavuz.pdf
```

### Evde Baskı (1:1 Ölçek)
- **Toner Transfer (Ütü Yöntemi):** Her kart klasöründeki `*_TONER_TRANSFER_AYNALI_1to1.pdf` dosyasını **%100 (Gerçek Boyut)** ayarıyla lazer yazıcıdan basın.
- **UV Pozlama:** `*_UV_DUZ_1to1.pdf` dosyasını kullanın.
- **Malzeme Listesi:** Tüm direnç, kapasitör, MOSFET, LED, stackable header ve 0Ω köprü adetleri [BOM_Malzeme_Listesi.csv](BOM_Malzeme_Listesi.csv) içindedir.

---

## Lisans

Bu proje **MIT Lisansı** altında açık kaynaklıdır — ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.
