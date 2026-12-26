# Akıllı RGBW Masa Lambası — 3 Kartlı Pin Diyagramı ve Bağlantı Haritası

Bu belge, `board1_power_boost`, `board2_mcu_ui` ve `board3_led_thermal` kartlarının KiCad PCB netlist'lerinden doğrudan çıkarılmış **1:1 pin bağlantı tablosudur**.

---

## 1. 3 Kartlı Üst Üste Dizilim (Stacking) Şeması

```text
+-------------------------------------------------------------------+
|  BOARD 3 (ÜST): LED & TERMAL (board3_led_thermal)                 |
|  12× 2835 Warm White + 12× 5050 RGB + 10k NTC                     |
+-------------------------------------------------------------------+
         ||  J_LED (1×7, Uzun Stackable Header)
         ||  [1:G_DRV, 2:R_DRV, 3:B_DRV, 4:+11V4, 5:NTC, 6:AGND, 7:W_DRV]
         vv
+-------------------------------------------------------------------+
|  BOARD 2 (ORTA): MCU & UI (board2_mcu_ui)                         |
|  ATmega328P-AU (8MHz) + CH340C + 2× LDO + EC11 + 3 Buton + 5 LED  |
|  * J_LED üzerinden sadece Pin 5 (NTC_SENSE) ve Pin 6 (AGND) alır  |
|  * Pin 1,2,3,4,7 Board 2'den direkt geçer (pass-through)          |
+-------------------------------------------------------------------+
    ||  J_PWR (1×8)                      ||  J_PWM (1×4)            ||  J_LED (1×7)
    ||  Güç, Pil ADC, USB D+/D-, BST_EN  ||  R/G/B/W PWM Sinyali    ||  LED Sürücü + 11.4V
    vv                                   vv                         vv
+-------------------------------------------------------------------+
|  BOARD 1 (ALT): GÜÇ & BOOST (board1_power_boost)                  |
|  USB-C + TP4056 + DW01A BMS + Power-Path + MT3608 11.4V + 4×MOSFET|
+-------------------------------------------------------------------+
```

---

## 2. Katlar Arası Konnektörler (2.54 mm, 0.000 mm Hizalı)

### A. `J_PWR` — Güç, USB ve Kontrol (1×8, Board 1 ↔ Board 2)
*Koordinat: Pin 1 = `(23.11, 5.0) mm`, Açı = `90°`*

| Pin | Net Adı | Yön | Açıklama |
| :-: | :--- | :---: | :--- |
| **1** | `GND` | Ortak | Ana şasi toprak hattı |
| **2** | `VSYS` | B1 → B2 | Power-Path çıkış voltajı (USB varken ~4.7V, pilde 3.0–4.2V) → `U_LDO` (MCP1700 3.3V) |
| **3** | `VBAT_DIV` | B1 → B2 | Pil voltajı bölücü çıkışı → ATmega328P `PC4 / A4` (Pin 27) |
| **4** | `CHRG_ADC` | B1 → B2 | TP4056 şarj/dolu durum okuma (ADC) → ATmega328P `ADC7 / A7` (Pin 22) |
| **5** | `VBUS_5V` | B1 → B2 | USB 5V hattı → `U_ULDO` (XC6206 3.3V USB regülatörü) |
| **6** | `USB_DP` | B1 ↔ B2 | USB D+ (ESD korumalı) → `CH340C` Pin 5 |
| **7** | `USB_DN` | B1 ↔ B2 | USB D- (ESD korumalı) → `CH340C` Pin 6 |
| **8** | `BOOST_EN` | B2 → B1 | MT3608 11.4V Boost + NTC pull-up açma sinyali ← ATmega328P `PB2 / D10` (Pin 14) |

---

### B. `J_PWM` — 4 Kanal LED PWM Sürücü (1×4, Board 2 → Board 1)
*Koordinat: Pin 1 = `(59.0, 28.19) mm`, Açı = `0°`*

| Pin | Net Adı | ATmega328P Pin | Arduino Pin | Board 1 MOSFET |
| :-: | :--- | :---: | :---: | :--- |
| **1** | `PWM_G_RAW` | Pin 9 (`PD5 / OC0B`) | **D5** | `Q_G` (AO3400A Yeşil) |
| **2** | `PWM_R_RAW` | Pin 1 (`PD3 / OC2B`) | **D3** | `Q_R` (AO3400A Kırmızı) |
| **3** | `PWM_B_RAW` | Pin 10 (`PD6 / OC0A`) | **D6** | `Q_B` (AO3400A Mavi) |
| **4** | `PWM_W_RAW` | Pin 13 (`PB1 / OC1A`) | **D9** | `Q_W` (AO3400A Sıcak Beyaz) |

---

### C. `J_LED` — LED Güç ve NTC Sensör (1×7, Board 1 ↔ Board 2 ↔ Board 3)
*Koordinat: Pin 1 = `(24.38, 59.0) mm`, Açı = `90°` (Uzun bacaklı stackable header)*

| Pin | Net Adı | Board 1 | Board 2 | Board 3 | Açıklama |
| :-: | :--- | :---: | :---: | :---: | :--- |
| **1** | `G_DRV` | `Q_G` Drain | *Geçiş (NC)* | Yeşil LED Katot | Yeşil kanal sürücü hattı |
| **2** | `R_DRV` | `Q_R` Drain | *Geçiş (NC)* | Kırmızı LED Katot | Kırmızı kanal sürücü hattı |
| **3** | `B_DRV` | `Q_B` Drain | *Geçiş (NC)* | Mavi LED Katot | Mavi kanal sürücü hattı |
| **4** | `+11V4` | MT3608 Çıkış | *Geçiş (NC)* | Tüm LED Anotları | 11.4V sabit besleme hattı |
| **5** | `NTC_SENSE` | *Boş (NC)* | `ADC6` (Pin 19) | `TH1` (10k NTC) | Termal koruma sensör hattı |
| **6** | `AGND` | *Boş (NC)* | `R_AGND` (Star-GND) | `TH1` Dönüş | Analog gürültüsüz NTC şasisi |
| **7** | `W_DRV` | `Q_W` Drain | *Geçiş (NC)* | Beyaz LED Katot | Sıcak beyaz kanal sürücü hattı |

---

## 3. ATmega328P-AU (TQFP-32) Tam Pin Haritası (`U_MCU` — Board 2)

| TQFP-32 Pin | Port / Fonksiyon | Arduino Pin | Net Adı | Bağlı Olduğu Birim |
| :-: | :--- | :---: | :--- | :--- |
| **1** | `PD3` (OC2B / PWM) | **D3** | `PWM_R_RAW` | `J_PWM.2` → Kırmızı LED MOSFET (`Q_R`) |
| **2** | `PD4` | **D4** | `BTN_SPEED` | `SW2` (Hız butonu, aktif LOW) |
| **3** | `GND` | GND | `GND` | Toprak |
| **4** | `VCC` | 3.3V | `3V3` | `U_LDO` (MCP1700 3.3V) |
| **5** | `GND` | GND | `GND` | Toprak |
| **6** | `VCC` | 3.3V | `3V3` | `U_LDO` (MCP1700 3.3V) |
| **7** | `PB6` (XTAL1) | — | `XTAL1` | `Y1` (8 MHz kristal) + `C_XT1` (18 pF) |
| **8** | `PB7` (XTAL2) | — | `XTAL2` | `Y1` (8 MHz kristal) + `C_XT2` (18 pF) |
| **9** | `PD5` (OC0B / PWM) | **D5** | `PWM_G_RAW` | `J_PWM.1` → Yeşil LED MOSFET (`Q_G`) |
| **10** | `PD6` (OC0A / PWM) | **D6** | `PWM_B_RAW` | `J_PWM.3` → Mavi LED MOSFET (`Q_B`) |
| **11** | `PD7` | **D7** | `BTN_ANIM` | `SW3` (Animasyon butonu, aktif LOW) |
| **12** | `PB0` | **D8** | `ENC_A` | `SW_ENC` Pin A (EC11 Rotary Encoder) |
| **13** | `PB1` (OC1A / PWM) | **D9** | `PWM_W_RAW` | `J_PWM.4` → Sıcak Beyaz LED MOSFET (`Q_W`) |
| **14** | `PB2` | **D10** | `BOOST_EN` | `J_PWR.8` (MT3608 Boost Enable) + `R_NTC_PU` |
| **15** | `PB3` (MOSI) | **D11** | `MCU_MOSI` | `J_ICSP.4` + `R_ENC_B` (2.2k) → `SW_ENC` Pin B |
| **16** | `PB4` (MISO) | **D12** | `MCU_MISO` | `J_ICSP.1` + `R_ENC_SW` (2.2k) → `SW_ENC` Switch (`S1`) |
| **17** | `PB5` (SCK) | **D13** | `MCU_SCK_LED5` | `J_ICSP.3` + `R_BL5` (330Ω) → `D_BAT5` (%100 LED) |
| **18** | `AVCC` | 3.3V | `AVCC` | `R_AVCC` (10Ω) + `C_AVCC` (100nF) analog filtre |
| **19** | `ADC6` | **A6** | `NTC_SENSE` | `J_LED.5` (10k NTC termistör) + `C_NTC` (100nF) |
| **20** | `AREF` | — | `AREF` | `C_AREF` (100nF) → GND |
| **21** | `GND` | GND | `GND` | Toprak |
| **22** | `ADC7` | **A7** | `CHRG_ADC` | `J_PWR.4` (TP4056 şarj/dolu sensörü) |
| **23** | `PC0` | **A0 / D14** | `BAT_LED1` | `R_BL4` (330Ω) → `D_BAT4` (%80 LED) |
| **24** | `PC1` | **A1 / D15** | `BAT_LED2` | `R_BL3` (330Ω) → `D_BAT3` (%60 LED) |
| **25** | `PC2` | **A2 / D16** | `BAT_LED3` | `R_BL2` (330Ω) → `D_BAT2` (%40 LED) |
| **26** | `PC3` | **A3 / D17** | `BAT_LED4` | `R_BL1` (330Ω) → `D_BAT1` (%20 LED) |
| **27** | `PC4` | **A4 / D18** | `VBAT_DIV` | `J_PWR.3` (Pil voltaj bölücü ADC) |
| **28** | `PC5` | **A5 / D19** | `USB_WAKE` | `R_UWAKE1/2` (10k/100k USB takılı algılama) |
| **29** | `PC6` (RESET#) | RESET | `MCU_RESET` | `J_ICSP.5` + `R_RST` (10k) + `D_RST` + `C_DTR` (100nF) |
| **30** | `PD0` (RXD) | **D0** | `MCU_RXD` | `R_TX` (1k) → `CH340C` TXD (Pin 2) |
| **31** | `PD1` (TXD) | **D1** | `MCU_TXD` | `R_RX` (1k) → `CH340C` RXD (Pin 3) |
| **32** | `PD2` (INT0) | **D2** | `BTN_MODE_PWR` | `SW1` (Güç/Mod uyandırma butonu, INT0 aktif LOW) |

---

## 4. Diğer Harici Konnektörler

### `J_ICSP` — AVR Programlama Portu (2×3, Board 2)
| Pin | Sinyal | Pin | Sinyal |
| :-: | :--- | :-: | :--- |
| **1** | `MISO` (D12) | **2** | `3V3` |
| **3** | `SCK` (D13) | **4** | `MOSI` (D11) |
| **5** | `RESET` | **6** | `GND` |

### `J_BAT` — 1S Li-Ion Pil Bağlantısı (1×2, Board 1)
- **Pin 1:** `VBAT` (Pil **+**, 3.0–4.2V)
- **Pin 2:** `CELL_NEG` (Pil **-**, DW01A + 2× AO3400A BMS üzerinden GND'ye gider)

### `J_USB` — USB-C Giriş Modülü / Soketi (1×6, Board 1)
- **Pin 1:** `VBUS_RAW` (5V → F1 2A PTC) | **Pin 2:** `USB_DN_RAW` | **Pin 3:** `USB_DP_RAW` | **Pin 4:** `USB_CC1` (5.1k → GND) | **Pin 5:** `USB_CC2` (5.1k → GND) | **Pin 6:** `GND`
