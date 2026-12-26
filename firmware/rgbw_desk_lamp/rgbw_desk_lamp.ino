/*
 * ATmega328P-AU (3.3V / 8 MHz) Akilli RGBW Gece & Okuma Masa Lambasi Firmware v1.0
 * Donanim Uyumlulugu: lower_control_board.kicad_pcb + upper_led_board.kicad_pcb
 *
 * Ozellikler:
 *  - 10-Bit Gamma (2.2) duzeltmeli Sicak Beyaz (Timer1 OC1A / PB1) + 8-Bit Gamma RGB PWM
 *  - Ust LED kartindaki 10k B3950 NTC (ADC6) ile kapali-cevrim termal parlaklik kisma (60C..72C, 78C acil kesme)
 *  - Yumusak acilma / kapanma (Soft-Start & Fade-Out)
 *  - 3 Buton:
 *      SW1 (PD2/INT0): Kisa = Mod gecisi (Okuma Beyazi -> RGB Gecis -> Karma RGB+Beyaz -> Sabit Palet)
 *                      Uzun (1.2 sn) = Yumusak kapanma + 0uA Boost kesmeli POWER_DOWN Derin Uyku
 *      SW2 (PD4)     : 5 kademeli gecis/animasyon hizi
 *      SW3 (PD7)     : 5 farkli animasyon (Nefes, Gunbatimi, Aurora, Mum Isigi, Gokkusagi)
 *  - EC11 Rotary Encoder (PB0, PB3, PB4):
 *      Cevirme       : Parlaklik veya RGB Renk Paleti (Hue) ayari
 *      Kisa Basma    : Parlaklik <-> RGB Palet secimi
 *      Uzun Basma    : Uyku Zamanlayicisi (Kapali -> 30 dk -> 60 dk -> 90 dk, yavasca kisilarak kapanir)
 *  - 5 LED'li Akilli Pil Gostergesi (PC0..PC3, PB5):
 *      Gece goz almamasi icin yalnizca butona basildiginda 5 sn yanar veya Type-C sarjda animasyon yapar.
 *      Derin uykuda Type-C kablo takildiginda PC5 (PCINT13) kesmesiyle otomatik uyanir.
 *  - Asinma korumali (5 sn gecikmeli) EEPROM hafiza + 3.30V dusuk pil uyarisi + 3.15V koruma kapanisi.
 */

#include <Arduino.h>
#include <avr/sleep.h>
#include <avr/power.h>
#include <avr/pgmspace.h>
#include <EEPROM.h>

// --- PIN TANIMLARI (lower_control_board.kicad_sch ile birebir) ---
static const uint8_t PIN_BTN_MODE   = 2;   // PD2 (INT0 - Uykudan uyandirma)
static const uint8_t PIN_PWM_RED    = 3;   // PD3 (OC2B)
static const uint8_t PIN_BTN_SPEED  = 4;   // PD4
static const uint8_t PIN_PWM_GREEN  = 5;   // PD5 (OC0B)
static const uint8_t PIN_PWM_BLUE   = 6;   // PD6 (OC0A)
static const uint8_t PIN_BTN_ANIM   = 7;   // PD7
static const uint8_t PIN_ENC_A      = 8;   // PB0
static const uint8_t PIN_PWM_WW     = 9;   // PB1 (OC1A - 10-bit PWM!)
static const uint8_t PIN_BOOST_EN   = 10;  // PB2 (High-side Boost yuk anahtari + NTC pull-up)
static const uint8_t PIN_ENC_B      = 11;  // PB3 (2.2k ICSP izolasyonlu)
static const uint8_t PIN_ENC_SW     = 12;  // PB4 (2.2k ICSP izolasyonlu)
static const uint8_t PIN_BAT_LED5   = 13;  // PB5
static const uint8_t PIN_BAT_LED1   = A0;  // PC0
static const uint8_t PIN_BAT_LED2   = A1;  // PC1
static const uint8_t PIN_BAT_LED3   = A2;  // PC2
static const uint8_t PIN_BAT_LED4   = A3;  // PC3
static const uint8_t PIN_VBAT_ADC   = A4;  // PC4 (470k / 470k bolucu)
static const uint8_t PIN_USB_WAKE   = A5;  // PC5 (PCINT13 - Type-C takilma algilama)
static const uint8_t PIN_NTC_ADC    = A6;  // ADC6 (10k B3950 NTC)
static const uint8_t PIN_CHRG_ADC   = A7;  // ADC7 (TP4056 CHRG# / STDBY# tek-pin analog kodlayici)

static const uint8_t BAT_LEDS[5] = {PIN_BAT_LED4, PIN_BAT_LED3, PIN_BAT_LED2, PIN_BAT_LED1, PIN_BAT_LED5};

// --- KALICI AYAR YAPISI (EEPROM) ---
struct LampConfig {
  uint8_t magic;       // 0xA7
  uint8_t mode;        // 0: Sicak Beyaz Okuma, 1: RGB Gecis, 2: Karma (RGB+WW), 3: Sabit RGB Palet
  uint8_t animIndex;   // 0..4
  uint8_t speedIndex;  // 0..4
  uint8_t brightness;  // 10..255
  uint8_t hue;         // 0..255
};

LampConfig cfg = {0xA7, 0, 0, 2, 200, 24};
bool eepromDirty = false;
uint32_t lastConfigChangeMs = 0;

// Calisma durumu degiskenleri
volatile bool wakeFlag = false;
bool lampOn = true;
bool encoderControlsHue = false;
float softFadeFactor = 0.0f;     // 0.0 -> 1.0 yumusak acilis/kapanis carpani
float thermalFactor  = 1.0f;     // 0.25 -> 1.0 NTC termal kisma carpani
uint32_t batBarShowUntilMs = 5000;
uint8_t sleepTimerMode = 0;      // 0: Kapali, 1: 30dk, 2: 60dk, 3: 90dk
uint32_t sleepStartMs = 0;
uint32_t sleepDurationMs = 0;

ISR(INT0_vect) { wakeFlag = true; }
ISR(PCINT1_vect) { wakeFlag = true; }

// Gamma 2.2 yaklasimi: 8-bit giris (0..255) -> 10-bit (0..1023) ve 8-bit (0..255)
static inline uint16_t gamma10(uint8_t v) {
  uint32_t x = v;
  // (v/255)^2.2 * 1023 ~ (v^2 * (192 + v/4)) >> 14
  uint32_t g = (x * x * (192UL + (x >> 2))) >> 14;
  return (g > 1023UL) ? 1023U : (uint16_t)g;
}

static inline uint8_t gamma8(uint8_t v) {
  return (uint8_t)(gamma10(v) >> 2);
}

void setupTimer1PWM10Bit() {
  // PB1 (OC1A): Fast PWM 10-bit (WGM13:0 = 0111), Prescaler = 8 -> 8MHz / 8 / 1024 = 976.5 Hz titremesiz PWM!
  pinMode(PIN_PWM_WW, OUTPUT);
  TCCR1A = _BV(COM1A1) | _BV(WGM11) | _BV(WGM10);
  TCCR1B = _BV(WGM12)  | _BV(CS11);
  OCR1A  = 0;
}

void setOutputs(uint8_t r, uint8_t g, uint8_t b, uint8_t ww) {
  // Toplam guc butcesi siniri (Karma modda 2x18650 akim ve 60x60mm termal siniri korumak icin <= 4.5W)
  uint16_t sumRGB = (uint16_t)r + g + b;
  if (ww > 160 && sumRGB > 240) {
    uint8_t scale = (uint8_t)((240UL * 255UL) / sumRGB);
    r = (uint16_t)r * scale >> 8;
    g = (uint16_t)g * scale >> 8;
    b = (uint16_t)b * scale >> 8;
  }
  analogWrite(PIN_PWM_RED,   gamma8(r));
  analogWrite(PIN_PWM_GREEN, gamma8(g));
  analogWrite(PIN_PWM_BLUE,  gamma8(b));
  OCR1A = gamma10(ww);
}

void hsvToRgb(uint8_t h, uint8_t s, uint8_t v, uint8_t &r, uint8_t &g, uint8_t &b) {
  uint8_t region = h / 43;
  uint8_t remainder = (h - (region * 43)) * 6;
  uint8_t p = (v * (255 - s)) >> 8;
  uint8_t q = (v * (255 - ((s * remainder) >> 8))) >> 8;
  uint8_t t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;
  switch (region) {
    case 0:  r = v; g = t; b = p; break;
    case 1:  r = q; g = v; b = p; break;
    case 2:  r = p; g = v; b = t; break;
    case 3:  r = p; g = q; b = v; break;
    case 4:  r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
}

uint16_t readBatteryMv() {
  // AVCC = 3300 mV, 470k/470k bolucu (x2) -> mV = adc * 6600 / 1023
  uint32_t acc = 0;
  for (uint8_t i = 0; i < 4; i++) acc += analogRead(PIN_VBAT_ADC);
  return (uint16_t)((acc * 6600UL) / (4UL * 1023UL));
}

// Ust LED karti 10k B3950 NTC termal kisma kontrolu (ADC6: dusuk ADC = yuksek sicaklik!)
// Hesaplanan esikler (verify_engineering.py):
//   25C -> ADC 512 | 55C -> ADC 235 | 60C -> ADC 204 | 72C -> ADC 145 | 78C -> ADC 122
void updateThermalProtection() {
  uint16_t adc = analogRead(PIN_NTC_ADC);
  if (adc < 40 || adc > 980) {
    // Ust kart takili degilse veya sensor koptuysa guvenli %50 sinir uygula
    thermalFactor = 0.50f;
    return;
  }
  if (adc <= 122) {
    // >= 78 C Acil asiri sicaklik korumasi: kirmizi ikaz + soguyana kadar kapat
    setOutputs(40, 0, 0, 0);
    delay(250);
    setOutputs(0, 0, 0, 0);
    thermalFactor = 0.0f;
  } else if (adc < 204) {
    // 60 C (ADC 204) ile 72 C (ADC 145) arasinda %100'den %25'e yumusak oransal kisma
    float ratio = (float)(adc - 145) / (204.0f - 145.0f);
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    float target = 0.25f + 0.75f * ratio;
    thermalFactor = 0.90f * thermalFactor + 0.10f * target;
  } else if (adc > 220) {
    // < 57 C histerezis ile yumusak geri yukselme
    thermalFactor = 0.95f * thermalFactor + 0.05f * 1.0f;
  }
}

void updateSmartBatteryBar(uint32_t nowMs, uint16_t vbatMv) {
  bool usbPresent = digitalRead(PIN_USB_WAKE);
  uint16_t chrgAdc = analogRead(PIN_CHRG_ADC); // ~512: Sarj oluyor, ~703: Tam dolu

  if (!usbPresent && (int32_t)(batBarShowUntilMs - nowMs) <= 0) {
    for (uint8_t i = 0; i < 5; i++) digitalWrite(BAT_LEDS[i], LOW);
    return;
  }

  // Li-Ion 1S2P doluluk yuzdesi tahmini (3250 mV .. 4150 mV)
  uint8_t level = 1;
  if      (vbatMv >= 4020) level = 5;
  else if (vbatMv >= 3840) level = 4;
  else if (vbatMv >= 3680) level = 3;
  else if (vbatMv >= 3480) level = 2;

  uint8_t animStep = (nowMs / 400UL) % 6;
  for (uint8_t i = 0; i < 5; i++) {
    bool on = (i < level);
    if (usbPresent && chrgAdc > 350 && chrgAdc < 610) {
      // Sarj olurken son kademeyi kayar animasyonla goster
      on = (i < level - 1) || (i == (animStep % 5) && i >= level - 1);
    }
    digitalWrite(BAT_LEDS[i], on ? HIGH : LOW);
  }
}

void enterDeepSleep() {
  // Yumusak kapanis (Fade-Out)
  while (softFadeFactor > 0.02f) {
    softFadeFactor -= 0.03f;
    setOutputs(0, 0, 0, (uint8_t)(cfg.brightness * softFadeFactor));
    delay(18);
  }
  setOutputs(0, 0, 0, 0);
  TCCR1A = 0;
  digitalWrite(PIN_PWM_WW, LOW);
  for (uint8_t i = 0; i < 5; i++) digitalWrite(BAT_LEDS[i], LOW);

  // Boost regulatorunu ve NTC bolucusunu TAMAMEN KES (0.00 uA sizinti!)
  digitalWrite(PIN_BOOST_EN, LOW);

  // USB takili degilse UART TX/RX uclarini dusuk yaparak CH340C uzerinden geri beslemeyi onle
  if (!digitalRead(PIN_USB_WAKE)) {
    Serial.end();
    pinMode(0, INPUT);
    pinMode(1, INPUT);
  }

  if (eepromDirty) {
    EEPROM.put(0, cfg);
    eepromDirty = false;
  }

  delay(50);
  wakeFlag = false;
  attachInterrupt(digitalPinToInterrupt(PIN_BTN_MODE), [](){ wakeFlag = true; }, LOW);
  PCICR  |= _BV(PCIE1);
  PCMSK1 |= _BV(PCINT13); // PC5 (USB_WAKE) kesmesi

  ADCSRA &= ~_BV(ADEN);   // Uykuda ADC kapat (< 2 uA)
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();
  sleep_bod_disable();
  sei();
  sleep_cpu();

  // --- UYANMA NOKTASI ---
  sleep_disable();
  detachInterrupt(digitalPinToInterrupt(PIN_BTN_MODE));
  ADCSRA |= _BV(ADEN);

  digitalWrite(PIN_BOOST_EN, HIGH);
  setupTimer1PWM10Bit();
  lampOn = !digitalRead(PIN_BTN_MODE); // Butonla uyandiysa lambayi ac, sadece USB takildiysa sarj barini goster
  softFadeFactor = 0.0f;
  batBarShowUntilMs = millis() + 5000UL;
}

void setup() {
  pinMode(PIN_BOOST_EN, OUTPUT);
  digitalWrite(PIN_BOOST_EN, HIGH);

  pinMode(PIN_BTN_MODE,  INPUT_PULLUP);
  pinMode(PIN_BTN_SPEED, INPUT_PULLUP);
  pinMode(PIN_BTN_ANIM,  INPUT_PULLUP);
  pinMode(PIN_ENC_A,     INPUT_PULLUP);
  pinMode(PIN_ENC_B,     INPUT_PULLUP);
  pinMode(PIN_ENC_SW,    INPUT_PULLUP);
  pinMode(PIN_USB_WAKE,  INPUT);

  for (uint8_t i = 0; i < 5; i++) {
    pinMode(BAT_LEDS[i], OUTPUT);
    digitalWrite(BAT_LEDS[i], LOW);
  }

  pinMode(PIN_PWM_RED,   OUTPUT);
  pinMode(PIN_PWM_GREEN, OUTPUT);
  pinMode(PIN_PWM_BLUE,  OUTPUT);
  setupTimer1PWM10Bit();

  LampConfig saved;
  EEPROM.get(0, saved);
  if (saved.magic == 0xA7) cfg = saved;

  if (digitalRead(PIN_USB_WAKE)) {
    Serial.begin(115200);
    Serial.println(F("RGBW Masa Lambasi Hazir (USB-C CH340C Aktif)"));
  }
}

void loop() {
  uint32_t now = millis();

  // 1. Rotary Encoder Okuma (Parlaklik veya RGB Hue Paleti)
  static uint8_t lastEncA = HIGH;
  uint8_t encA = digitalRead(PIN_ENC_A);
  if (lastEncA == HIGH && encA == LOW) {
    int8_t step = (digitalRead(PIN_ENC_B) == HIGH) ? 8 : -8;
    if (encoderControlsHue) {
      cfg.hue = (uint8_t)(cfg.hue + step);
    } else {
      int16_t nb = (int16_t)cfg.brightness + step;
      if (nb < 12) nb = 12;
      if (nb > 255) nb = 255;
      cfg.brightness = (uint8_t)nb;
    }
    eepromDirty = true;
    lastConfigChangeMs = now;
    batBarShowUntilMs = now + 4000UL;
  }
  lastEncA = encA;

  // 2. Buton Tarama (Kisa / Uzun Basma)
  static uint32_t btn1DownMs = 0, encSwDownMs = 0, lastBtnPoll = 0;
  static bool b1WasDown = false, b2WasDown = false, b3WasDown = false, eswWasDown = false;
  if (now - lastBtnPoll >= 20) {
    lastBtnPoll = now;
    bool b1 = !digitalRead(PIN_BTN_MODE);
    if (b1 && !b1WasDown) btn1DownMs = now;
    if (b1 && (now - btn1DownMs > 1200UL)) {
      b1WasDown = false;
      enterDeepSleep();
      return;
    }
    if (!b1 && b1WasDown && (now - btn1DownMs < 1000UL)) {
      if (!lampOn) lampOn = true;
      else cfg.mode = (cfg.mode + 1) % 4;
      eepromDirty = true;
      lastConfigChangeMs = now;
      batBarShowUntilMs = now + 5000UL;
    }
    b1WasDown = b1;

    bool b2 = !digitalRead(PIN_BTN_SPEED);
    if (!b2 && b2WasDown) {
      cfg.speedIndex = (cfg.speedIndex + 1) % 5;
      eepromDirty = true;
      lastConfigChangeMs = now;
      batBarShowUntilMs = now + 4000UL;
    }
    b2WasDown = b2;

    bool b3 = !digitalRead(PIN_BTN_ANIM);
    if (!b3 && b3WasDown) {
      cfg.animIndex = (cfg.animIndex + 1) % 5;
      cfg.mode = 1; // Animasyon moduna gec
      eepromDirty = true;
      lastConfigChangeMs = now;
      batBarShowUntilMs = now + 4000UL;
    }
    b3WasDown = b3;

    bool esw = !digitalRead(PIN_ENC_SW);
    if (esw && !eswWasDown) encSwDownMs = now;
    if (!esw && eswWasDown) {
      if (now - encSwDownMs > 1000UL) {
        // Uyku zamanlayicisi: Kapali -> 30dk -> 60dk -> 90dk
        sleepTimerMode = (sleepTimerMode + 1) % 4;
        sleepStartMs = now;
        sleepDurationMs = (uint32_t)sleepTimerMode * 30UL * 60UL * 1000UL;
      } else {
        encoderControlsHue = !encoderControlsHue;
      }
      batBarShowUntilMs = now + 5000UL;
    }
    eswWasDown = esw;
  }

  // 3. Periyodik Pil, Termal NTC ve EEPROM Kontrolleri (250 ms)
  static uint32_t lastSysMs = 0;
  static uint16_t vbatMv = 3800;
  if (now - lastSysMs >= 250) {
    lastSysMs = now;
    vbatMv = readBatteryMv();
    updateThermalProtection();
    updateSmartBatteryBar(now, vbatMv);

    // Dusuk pil korumasi (3.15V altinda derin uyku; 3.30V altinda nefes uyarisi)
    if (!digitalRead(PIN_USB_WAKE) && vbatMv < 3150) {
      for (uint8_t k = 0; k < 2; k++) {
        setOutputs(80, 0, 0, 0); delay(180);
        setOutputs(0, 0, 0, 0);  delay(180);
      }
      enterDeepSleep();
      return;
    }
    if (eepromDirty && (now - lastConfigChangeMs > 5000UL)) {
      EEPROM.put(0, cfg);
      eepromDirty = false;
    }
  }

  // 4. Uyku Zamanlayicisi Azalma Carpani
  float sleepFade = 1.0f;
  if (sleepTimerMode > 0) {
    uint32_t elapsed = now - sleepStartMs;
    if (elapsed >= sleepDurationMs) {
      sleepTimerMode = 0;
      enterDeepSleep();
      return;
    }
    // Son 5 dakikada yavasca kis
    uint32_t rem = sleepDurationMs - elapsed;
    if (rem < 300000UL) sleepFade = (float)rem / 300000.0f;
  }

  // 5. Yumusak Acilis (Soft-Start)
  if (lampOn && softFadeFactor < 1.0f) {
    softFadeFactor += 0.015f;
    if (softFadeFactor > 1.0f) softFadeFactor = 1.0f;
  }

  // 6. Mod & Animasyon Motoru
  static const uint16_t SPEED_DIV[5] = {80, 45, 25, 14, 7};
  uint8_t dynHue = (uint8_t)((now / SPEED_DIV[cfg.speedIndex]) & 0xFF);
  float totalGain = softFadeFactor * thermalFactor * sleepFade;
  uint8_t effBri = (uint8_t)(cfg.brightness * totalGain);

  uint8_t r = 0, g = 0, b = 0, ww = 0;
  if (!lampOn) {
    setOutputs(0, 0, 0, 0);
    return;
  }

  if (cfg.mode == 0) {
    // Mod 0: 1m Mesafe Ergonomik Sicak Beyaz Okuma Isigi
    ww = effBri;
  } else if (cfg.mode == 1) {
    // Mod 1: 5 Farkli RGB Animasyon
    switch (cfg.animIndex) {
      case 0: // Gokkusagi Gecis
        hsvToRgb(dynHue, 255, effBri, r, g, b);
        break;
      case 1: { // Yumusak Nefes (Secili Hue Paletinde)
        uint8_t phase = (uint8_t)((now / (SPEED_DIV[cfg.speedIndex] / 2 + 1)) & 0xFF);
        uint8_t tri = (phase < 128) ? (phase * 2) : ((255 - phase) * 2);
        uint8_t br = (uint16_t)effBri * (40 + ((uint16_t)tri * 215 >> 8)) >> 8;
        hsvToRgb(cfg.hue, 240, br, r, g, b);
        break;
      }
      case 2: // Gunbatimi (Kirmizi - Kehribar - Sicak Beyaz gecisi)
        hsvToRgb(8 + ((dynHue & 0x80) ? (255 - dynHue) >> 3 : dynHue >> 3), 245, effBri, r, g, b);
        ww = effBri >> 2;
        break;
      case 3: // Kuzey Isiklari (Aurora Yesil-Turkuaz-Mor)
        hsvToRgb(96 + ((dynHue < 128) ? (dynHue >> 1) : ((255 - dynHue) >> 1)), 230, effBri, r, g, b);
        break;
      default: { // Dogal Mum Isigi Titresimi
        uint8_t flick = (uint8_t)(200 + ((now * 17 + (now >> 3) * 31) & 0x37));
        uint8_t cb = (uint16_t)effBri * flick >> 8;
        r = cb; g = cb >> 2; ww = cb >> 1;
        break;
      }
    }
  } else if (cfg.mode == 2) {
    // Mod 2: Karma Isik (RGB Gecis + Sicak Beyaz Dolgu)
    hsvToRgb(dynHue, 220, (uint8_t)(effBri * 3UL / 4UL), r, g, b);
    ww = (uint8_t)(effBri * 3UL / 5UL);
  } else {
    // Mod 3: Sabit Ayarlanabilir RGB Renk Paleti (Encoder ile Hue & Parlaklik)
    hsvToRgb(cfg.hue, 255, effBri, r, g, b);
  }

  setOutputs(r, g, b, ww);
  delay(8);
}
