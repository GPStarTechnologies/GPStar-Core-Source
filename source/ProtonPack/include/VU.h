/**
 *   GPStar Proton Pack - Ghostbusters Proton Pack & Neutrona Wand.
 *   Copyright (C) 2023-2026 Michael Rajotte <contact@gpstartechnologies.com>
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, see <https://www.gnu.org/licenses/>.
 *
 */

#pragma once

// Include the custom VUMeter class and its structs.
#include "VUMeter.h"

// Defined in System.h, which is included after this file.
inline uint8_t getBrightness(uint8_t i_percent);
uint8_t cyclotronLookupTable(uint8_t index);

/*
 * VU Meter - Settings and State
 *
 * NOTE: Relies on getMusicVU() from Audio.h to return the latest value from the GPStar Audio device.
 */
constexpr uint8_t i_vu_brightness_floor = 50; // Brightness percentage of the lit LEDs at the softest level. Rises to 100% at the loudest.
constexpr uint16_t i_vu_attack_ms = 10; // Time in milliseconds for the VU level to step up by one LED. Lower is faster.
constexpr uint16_t i_vu_release_ms = 20; // Time in milliseconds for the VU level to step down by one LED. Lower is faster.
constexpr bool b_vu_cyc_reverse = true; // Outer Cyclotron lid bars fill from the bottom up when true, and from the top down when false.

/*
 * Class that owns all VU Meter state and drawing for the Power Cell and Cyclotron.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class PackVUMeter : public VUMeter {
  public:
    // Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
    void update(uint8_t i_vu);

    // Lights the Power Cell LEDs up to the displayed VU level, which rises and falls one LED at a time toward vuData.pcell.
    // Colour follows the loudness: see vuLedColour(). Brightness follows the loudness: see vuBrightness().
    void drawPowercell();

    // Lights the Cyclotron lid using the same attack/release timing and colour ramp as the Power Cell.
    // Lids of 20 or more LEDs show two bars, one per side: the right bar runs from top right down to bottom right (LED 1 upward),
    // and the left bar runs from top left down to bottom left (or bottom up when b_vu_cyc_reverse is set). Smaller lids (4 or 12 LEDs) pulse together instead.
    void drawCyclotron();

    // Lights the Inner Cyclotron cake LEDs up to the displayed VU level, using the same attack/release timing and colour ramp as the lid.
    // The LEDs run from the first cake LED through the last in sequence, one LED per step of the level.
    void drawInnerCake();

  private:
    float f_vu_led_level[MAX_POWERCELL_LED_COUNT] = { 0 }; // Current brightness of each Power Cell LED while fading, from 0.0 to 1.0.
    uint32_t ms_vu_last_draw = 0; // Timestamp of the last Power Cell VU draw, used to step the displayed level.
    float f_vu_display_leds = 0.0f; // Displayed Power Cell VU level in LEDs, rising and falling toward vuData.pcell.
    uint32_t ms_vu_cyc_last_draw = 0; // Timestamp of the last Cyclotron lid VU draw.
    float f_vu_display_cyc = 0.0f; // Displayed Cyclotron lid VU level in LEDs, rising and falling toward vuData.cycLid.
    uint32_t ms_vu_cake_last_draw = 0; // Timestamp of the last Inner Cyclotron cake VU draw.
    float f_vu_display_cake = 0.0f; // Displayed Inner Cyclotron cake VU level in LEDs, rising and falling toward vuData.cycCake.

    // Loudness zone 0 to 5 for a displayed level of f_leds lit LEDs out of i_total.
    // Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
    static uint8_t vuZoneFromLeds(float f_leds, uint8_t i_total);

    // Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
    // The palette runs purple, blue, green, yellow, orange, red from bottom to top, but never goes above the loudness zone.
    // The top LED (highest index) is always red.
    static ColorID vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone);

    // Scales a base brightness by loudness: i_vu_brightness_floor% at zone 0, rising to 100% at zone 5.
    static uint8_t vuBrightness(uint8_t i_base, uint8_t i_zone);
};

// Define the PackVUMeter pointer globally (initialized to nullptr).
PackVUMeter* vuMeter = nullptr;

/**
 * Define all PackVUMeter class methods below, using the definition above as merely an interface.
 */

// Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
void PackVUMeter::update(uint8_t i_vu) {
  VUMeter::update(i_vu, millis());

  // Lit LEDs, from 1 (always at least one) up to the device LED count. A device with no LEDs gets 0.
  auto litLeds = [this](uint8_t i_total) -> uint8_t {
    return (i_total > 0) ? 1 + (uint8_t)roundf(vuData.position * (i_total - 1)) : 0;
  };
  vuData.pcell = litLeds(i_powercell_num_leds);
  vuData.cycLid = litLeds(i_cyclotron_num_leds);
  vuData.cycCake = litLeds(i_inner_cyclotron_cake_num_leds);
}

// Loudness zone 0 to 5 for a displayed level of f_leds lit LEDs out of i_total.
// Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
uint8_t PackVUMeter::vuZoneFromLeds(float f_leds, uint8_t i_total) {
  if(i_total < 2) {
    return 0;
  }

  float f_frac = constrain((f_leds - 1.0f) / (i_total - 1), 0.0f, 1.0f);
  return (uint8_t)min(f_frac * 6.0f, 5.0f);
}

// Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
// The palette runs purple, blue, green, yellow, orange, red from bottom to top, but never goes above the loudness zone.
// The top LED (highest index) is always red.
ColorID PackVUMeter::vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone) {
  const ColorID c_vu_palette[] = { C_PURPLE, C_BLUE, C_GREEN, C_YELLOW, C_ORANGE, C_RED };

  if(i_total > 0 && i == i_total - 1) {
    return C_RED;
  }

  if(i_total < 2) {
    return c_vu_palette[0];
  }

  // Palette step for this position, rounded to the nearest step across the full bar.
  uint8_t i_position = ((uint16_t)i * 5 * 2 + (i_total - 1)) / (2 * (i_total - 1));
  return c_vu_palette[min(i_position, min(i_zone, (uint8_t)5))];
}

// Scales a base brightness by loudness: i_vu_brightness_floor% at zone 0, rising to 100% at zone 5.
uint8_t PackVUMeter::vuBrightness(uint8_t i_base, uint8_t i_zone) {
  uint8_t i_top = min(i_zone, (uint8_t)5);
  uint8_t i_percent = i_vu_brightness_floor + ((100 - i_vu_brightness_floor) * i_top) / 5;
  return (uint8_t)((uint16_t)i_base * i_percent / 100);
}

// Lights the Power Cell LEDs up to the displayed VU level, which rises and falls one LED at a time toward vuData.pcell.
// Colour follows the loudness: see vuLedColour(). Brightness follows the loudness: see vuBrightness().
void PackVUMeter::drawPowercell() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  // Returns without touching the LEDs when not OFF or while ramping down, so powercellLoop() keeps control.
  if(PACK_STATE != MODE_OFF || b_ramp_down) {
    return;
  }

  bool b_vu_active = (PACK_STATE == MODE_OFF && b_playing_music && !b_music_paused);
  auto& powercellMgr = LightingManager::getInstance(DEVICE_POWERCELL);
  uint8_t i_brightness = getBrightness(i_powercell_brightness);
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_last_draw);
  ms_vu_last_draw = ms_now;

  // Move the displayed level toward the target: one LED per i_vu_attack_ms going up, one per i_vu_release_ms going down.
  // A time of 0 means no easing, so the level jumps straight to the target.
  if(!b_vu_active) {
    f_vu_display_leds = 0.0f; // Blank right away when not playing.
    vuData.ms_last_update = 0; // The next reading starts a fresh running range.
  }
  else if(f_vu_display_leds < vuData.pcell) {
    f_vu_display_leds = (i_vu_attack_ms == 0) ? (float)vuData.pcell : min((float)vuData.pcell, f_vu_display_leds + f_elapsed / i_vu_attack_ms);
  }
  else {
    f_vu_display_leds = (i_vu_release_ms == 0) ? (float)vuData.pcell : max((float)vuData.pcell, f_vu_display_leds - f_elapsed / i_vu_release_ms);
  }

  uint8_t i_zone = vuZoneFromLeds(f_vu_display_leds, i_powercell_num_leds);

  for(uint8_t i = 0; i < i_powercell_num_leds; i++) {
    ColorID i_colour = vuLedColour(i, i_powercell_num_leds, i_zone);

    uint8_t i_tmp_powercell_led = 0;

    if(b_powercell_invert) {
      if(i_powercell_num_leds == HASLAB_POWERCELL_LED_COUNT) {
        i_tmp_powercell_led = PROGMEM_READU8(powercell_13_invert[i]);
      }
      else {
        i_tmp_powercell_led = PROGMEM_READU8(powercell_15_invert[i]);
      }
    }
    else {
      if(i_powercell_num_leds == HASLAB_POWERCELL_LED_COUNT) {
        i_tmp_powercell_led = PROGMEM_READU8(powercell_13[i]);
      }
      else {
        i_tmp_powercell_led = PROGMEM_READU8(powercell_15[i]);
      }
    }

    // Each LED fills across its own step of the displayed level, so the bar builds from the bottom one LED at a time.
    f_vu_led_level[i] = constrain(f_vu_display_leds - i, 0.0f, 1.0f);

    if(f_vu_led_level[i] > 0.0f) {
      powercellMgr.setPixelColor(i_tmp_powercell_led, powercellMgr.getColorRGB(i_colour, (uint8_t)(vuBrightness(i_brightness, i_zone) * f_vu_led_level[i])));
    }
    else {
      powercellMgr.setPixelColor(i_tmp_powercell_led, C_BLACK, i_brightness);
    }
  }
}

// Lights the Cyclotron lid using the same attack/release timing and colour ramp as the Power Cell.
// Lids of 20 or more LEDs show two bars: the right bar runs from top right down to bottom right, and the left bar runs from top left down to bottom left.
// Smaller lids (4 or 12 LEDs) pulse together instead, with every LED lit at the same level.
void PackVUMeter::drawCyclotron() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  // Returns without touching the LEDs when not OFF or while ramping down, so cyclotronControl() keeps control.
  if(PACK_STATE != MODE_OFF || b_ramp_down || i_cyclotron_num_leds == 0) {
    return;
  }

  bool b_vu_active = (b_playing_music && !b_music_paused);
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_cyc_last_draw);
  ms_vu_cyc_last_draw = ms_now;

  // Nothing to clear when the lid is already blank and not playing, so the lid is left alone for its own fade-out.
  if(!b_vu_active && f_vu_display_cyc == 0.0f) {
    return;
  }

  // Move the displayed level toward the target: one LED per i_vu_attack_ms going up, one per i_vu_release_ms going down.
  // A time of 0 means no easing, so the level jumps straight to the target.
  if(!b_vu_active) {
    f_vu_display_cyc = 0.0f; // Blank right away when not playing.
  }
  else if(f_vu_display_cyc < vuData.cycLid) {
    f_vu_display_cyc = (i_vu_attack_ms == 0) ? (float)vuData.cycLid : min((float)vuData.cycLid, f_vu_display_cyc + f_elapsed / i_vu_attack_ms);
  }
  else {
    f_vu_display_cyc = (i_vu_release_ms == 0) ? (float)vuData.cycLid : max((float)vuData.cycLid, f_vu_display_cyc - f_elapsed / i_vu_release_ms);
  }

  // Build the physical LED order from the lookup table, clockwise from top right. Empty slots (0) are skipped.
  uint8_t i_ring[OUTER_CYCLOTRON_LED_MAX] = { 0 };
  uint8_t i_found = 0;

  for(uint8_t i = 0; i < OUTER_CYCLOTRON_LED_MAX && i_found < i_cyclotron_num_leds; i++) {
    uint8_t i_tmp = cyclotronLookupTable(i);

    if(i_tmp > 0) {
      i_ring[i_found++] = i_tmp + i_cyclotron_led_start - 1;
    }
  }

  uint8_t i_brightness = getBrightness(i_cyclotron_brightness);
  auto& cyclotronLidMgr = LightingManager::getInstance(DEVICE_CYCLOTRON_LID);

  // Layouts under 20 LEDs are too small for two bars, so the whole lid pulses together with the level instead.
  if(i_found < 20) {
    uint8_t i_zone = vuZoneFromLeds(f_vu_display_cyc, i_found);

    // Colour is the palette step for this zone, from purple at zone 0 up to red at zone 5.
    ColorID i_colour = vuLedColour(i_zone, 6, i_zone);
    float f_pulse = constrain(f_vu_display_cyc / i_found, 0.0f, 1.0f);

    for(uint8_t i = 0; i < i_found; i++) {
      if(f_pulse > 0.0f) {
        cyclotronLidMgr.setPixelColor(i_ring[i], cyclotronLidMgr.getColorRGB(i_colour, (uint8_t)(vuBrightness(i_brightness, i_zone) * f_pulse)));
      }
      else {
        cyclotronLidMgr.setPixelColor(i_ring[i], C_BLACK, i_brightness);
      }
    }
    return;
  }

  // The first half of the ring is the right side (top right to bottom right). The second half is the left side,
  // read backwards so its first LED is top left and it runs down to bottom left.
  uint8_t i_half = i_found / 2;

  if(i_half == 0) {
    return;
  }

  // Each bar shows half of the lid level, so both bars fill together from the top.
  float f_bar_leds = f_vu_display_cyc / 2.0f;
  uint8_t i_zone = vuZoneFromLeds(f_bar_leds, i_half);

  for(uint8_t i = 0; i < i_half; i++) {
    ColorID i_colour = vuLedColour(i, i_half, i_zone);

    // Each LED fills across its own step of the bar level, so each bar builds one LED at a time.
    float f_level = constrain(f_bar_leds - i, 0.0f, 1.0f);
    uint8_t i_right_idx = b_vu_cyc_reverse ? (i_half - 1 - i) : i; // Ring index on the right side, counted from the bottom when reversed.
    uint8_t i_right_led = i_ring[i_right_idx];
    uint8_t i_left_led = i_ring[i_found - 1 - i_right_idx];

    if(f_level > 0.0f) {
      auto c_lit = cyclotronLidMgr.getColorRGB(i_colour, (uint8_t)(vuBrightness(i_brightness, i_zone) * f_level));
      cyclotronLidMgr.setPixelColor(i_right_led, c_lit);
      cyclotronLidMgr.setPixelColor(i_left_led, c_lit);
    }
    else {
      cyclotronLidMgr.setPixelColor(i_right_led, C_BLACK, i_brightness);
      cyclotronLidMgr.setPixelColor(i_left_led, C_BLACK, i_brightness);
    }
  }
}


// Lights the Inner Cyclotron cake LEDs up to the displayed VU level, using the same attack/release timing and colour ramp as the lid.
// The LEDs run from the first cake LED through the last in sequence, one LED per step of the level.
void PackVUMeter::drawInnerCake() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  // Returns without touching the LEDs when not OFF or while ramping down, so cyclotronControl() keeps control.
  if(PACK_STATE != MODE_OFF || b_ramp_down || i_inner_cyclotron_cake_num_leds == 0) {
    return;
  }

  bool b_vu_active = (b_playing_music && !b_music_paused);
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_cake_last_draw);
  ms_vu_cake_last_draw = ms_now;

  // Nothing to clear when the cake is already blank and not playing, so the cake is left alone for its own fade-out.
  if(!b_vu_active && f_vu_display_cake == 0.0f) {
    return;
  }

  // Move the displayed level toward the target: one LED per i_vu_attack_ms going up, one per i_vu_release_ms going down.
  // A time of 0 means no easing, so the level jumps straight to the target.
  if(!b_vu_active) {
    f_vu_display_cake = 0.0f; // Blank right away when not playing.
  }
  else if(f_vu_display_cake < vuData.cycCake) {
    f_vu_display_cake = (i_vu_attack_ms == 0) ? (float)vuData.cycCake : min((float)vuData.cycCake, f_vu_display_cake + f_elapsed / i_vu_attack_ms);
  }
  else {
    f_vu_display_cake = (i_vu_release_ms == 0) ? (float)vuData.cycCake : max((float)vuData.cycCake, f_vu_display_cake - f_elapsed / i_vu_release_ms);
  }

  uint8_t i_brightness = getBrightness(i_cyclotron_inner_brightness);
  auto& innerCakeMgr = LightingManager::getInstance(DEVICE_INNER_CAKE);

  uint8_t i_zone = vuZoneFromLeds(f_vu_display_cake, i_inner_cyclotron_cake_num_leds);

  for(uint8_t i = 0; i < i_inner_cyclotron_cake_num_leds; i++) {
    ColorID i_colour = vuLedColour(i, i_inner_cyclotron_cake_num_leds, i_zone);

    // Each LED fills across its own step of the displayed level, so the cake builds one LED at a time.
    float f_level = constrain(f_vu_display_cake - i, 0.0f, 1.0f);

    if(f_level > 0.0f) {
      innerCakeMgr.setPixelColor(i_ic_cake_start + i, innerCakeMgr.getColorRGB(i_colour, (uint8_t)(vuBrightness(i_brightness, i_zone) * f_level)));
    }
    else {
      innerCakeMgr.setPixelColor(i_ic_cake_start + i, C_BLACK, i_brightness);
    }
  }
}
