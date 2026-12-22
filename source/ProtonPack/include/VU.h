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
 * VU Meter Constants
 * Attack/Release Timing: Smooth LED response to music dynamics
 *
 * NOTE: Relies on audio.getVU() from a GPStar Audio device to return the latest value from the GPStar Audio device.
 */
constexpr uint8_t i_vu_brightness_floor = 50;  // Brightness percentage of the lit LEDs at the softest level. Rises to 100% at the loudest.
constexpr uint8_t i_music_vu_attack_ms = 50;   // Attack time for LED envelope (rapid response). Lower is faster; higher is slower.
constexpr uint8_t i_music_vu_release_ms = 150; // Release time for LED envelope (smooth fade). Lower is faster; higher is slower.
constexpr bool b_vu_cyc_reverse = true;        // Outer Cyclotron lid bars fill from the bottom up when true, and from the top down when false.
uint8_t i_vu_color_theme = VU_COLOR_THEME_DEFAULT;

/*
 * Class that owns all VU Meter state and drawing for the Power Cell and Cyclotron.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class LocalVUMeter : public VUMeter {
  public:
    // Override with pack-specific variables and state checks.
    bool isVUActive() const override {
      // Music is playing (and not paused), and pack is powered off (and not ramping down).
      return (b_playing_music && !b_music_paused) && (PACK_STATE == MODE_OFF && !b_ramp_down);
    }

    // Obtains the latest VU data from the audio library's serial buffer and updates properties accordingly.
    uint8_t getMusicVU();

    // Checks if new VU data should result in a change or propagation of data.
    bool pollMusicVU();

    // Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
    void update(uint8_t i_vu);

    // Changes the eight colors used by the Pack VU display.
    void setPalette(const LED_Palette8& palette) {
      c_vu_palette = palette;
    }

    bool setColorTheme(uint8_t i_theme) {
      if(!isValidVUColorTheme(i_theme)) {
        return false;
      }
      i_vu_color_theme = i_theme;
      return true;
    }

    void applyColorTheme() {
      uint8_t i_theme = i_vu_color_theme;
      if(i_theme != i_applied_vu_theme) {
        setPalette(getPaletteVUForTheme(i_theme));
        i_applied_vu_theme = i_theme;
      }
    }

    // Returns whether the VU display has written to the Pack LEDs.
    bool hasDisplayed() const {
      return b_vu_displayed;
    }

    // Clears the LEDs used by the VU display.
    void clear();

    // Lights the Power Cell LEDs up to the displayed VU level, easing across the full LED range toward i_vu_pcell_target.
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
    bool b_vu_displayed = false; // Whether VU rendering has written to the Pack LEDs.
    uint8_t i_vu_pcell_target = 0; // Target Power Cell LED count derived from the current VU position.
    uint8_t i_vu_cyc_lid_target = 0; // Target outer Cyclotron LED count derived from the current VU position.
    uint8_t i_vu_cyc_cake_target = 0; // Target inner Cyclotron cake LED count derived from the current VU position.
    float f_vu_led_level[MAX_POWERCELL_LED_COUNT] = { 0 }; // Current brightness of each Power Cell LED while fading, from 0.0 to 1.0.
    uint32_t ms_vu_last_draw = 0; // Timestamp of the last Power Cell VU draw, used to step the displayed level.
    float f_vu_display_leds = 0.0f; // Displayed Power Cell VU level in LEDs, rising and falling toward i_vu_pcell_target.
    uint32_t ms_vu_cyc_last_draw = 0; // Timestamp of the last Cyclotron lid VU draw.
    float f_vu_display_cyc = 0.0f; // Displayed Cyclotron lid VU level in LEDs, rising and falling toward i_vu_cyc_lid_target.
    uint32_t ms_vu_cake_last_draw = 0; // Timestamp of the last Inner Cyclotron cake VU draw.
    float f_vu_display_cake = 0.0f; // Displayed Inner Cyclotron cake VU level in LEDs, rising and falling toward i_vu_cyc_cake_target.
    LED_Palette8 c_vu_palette = getPaletteVUDefault();
    uint8_t i_applied_vu_theme = VU_COLOR_THEME_DEFAULT;

    // Moves a displayed LED count toward its target in normalized full-range attack/release time.
    static float easeDisplayLevel(float f_display, uint8_t i_target, uint8_t i_total, float f_elapsed_ms);

    // Loudness zone 0 to 7 for a displayed level of f_leds lit LEDs out of i_total.
    // Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
    static uint8_t vuZoneFromLeds(float f_leds, uint8_t i_total);

    // Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
    // The selected palette runs from lowest to highest level, but never goes above the loudness zone.
    // The top LED (highest index) uses the palette's final color.
    ColorID vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone);

    // Scales a base brightness by loudness: i_vu_brightness_floor% at zone 0, rising to 100% at zone 7.
    static uint8_t vuBrightness(uint8_t i_base, uint8_t i_zone);
};

// Define the LocalVUMeter pointer globally (initialized to nullptr).
LocalVUMeter* vuMeter = nullptr;

void setVUColorTheme(uint8_t i_theme) {
  if(vuMeter) {
    if(!vuMeter->setColorTheme(i_theme)) {
      sendDebug(F("Invalid VU color theme"));
    }
  }
  else if(isValidVUColorTheme(i_theme)) {
    i_vu_color_theme = i_theme;
  }
  else {
    sendDebug(F("Invalid VU color theme"));
  }
}

// Clear the VU display on music stop only while the Pack's normal lights are off.
void clearMusicVU() {
  if(vuMeter->hasDisplayed() && PACK_STATE == MODE_OFF && !b_ramp_down) {
    vuMeter->clear();
  }
}

/**
 * Define all LocalVUMeter class methods below, using the definition above as merely an interface.
 */

// Obtain the latest VU data from the audio buffer (currently only supported on ESP32).
uint8_t LocalVUMeter::getMusicVU() {
  if(!isVUActive()) {
    return 0;
  }

  if(AUDIO_DEVICE == AUDIO_GPSTAR_ADV && i_audio_version >= 112) {
  #ifdef ESP32
    return audio.getVu(); // Get the latest music VU level.
  #else
    return 0; // Always returns 0 for ATMega.
  #endif
  }
  else {
    return 0; // Reset when track stops or VU is not available.
  }
}

bool LocalVUMeter::pollMusicVU() {
  if(!isVUActive()) {
    return false;
  }

  uint8_t i_vu = getMusicVU();
  if(i_vu == vuData.vu) {
    return false;
  }

  update(i_vu);
  return true;
}

// Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
void LocalVUMeter::update(uint8_t i_vu) {
  VUMeter::update(i_vu, millis());

  // Lit LEDs, from 1 (always at least one) up to the device LED count. A device with no LEDs gets 0.
  auto litLeds = [this](uint8_t i_total) -> uint8_t {
    return (i_total > 0) ? 1 + (uint8_t)roundf(vuData.position * (i_total - 1)) : 0;
  };

  // VU state has a non-zero LED count, get the correct count by configured device total.
  i_vu_pcell_target = litLeds(i_powercell_num_leds);
  i_vu_cyc_lid_target = litLeds(i_cyclotron_num_leds);
  i_vu_cyc_cake_target = litLeds(i_inner_cyclotron_cake_num_leds);
}

// Clear only the LED ranges used by the VU display; other lights share these chains.
void LocalVUMeter::clear() {
  auto& powercellMgr = LightingManager::getInstance(DEVICE_POWERCELL);
  for(uint8_t i = 0; i < i_powercell_num_leds; i++) {
    powercellMgr.setPixelColor(i, C_BLACK);
  }

  auto& cyclotronLidMgr = LightingManager::getInstance(DEVICE_CYCLOTRON_LID);
  for(uint8_t i = 0; i < i_cyclotron_num_leds; i++) {
    cyclotronLidMgr.setPixelColor(i_cyclotron_led_start + i, C_BLACK);
  }

  auto& innerCakeMgr = LightingManager::getInstance(DEVICE_INNER_CAKE);
  for(uint8_t i = 0; i < i_inner_cyclotron_cake_num_leds; i++) {
    innerCakeMgr.setPixelColor(i_ic_cake_start + i, C_BLACK);
  }

  b_vu_displayed = false;
}

// Loudness zone 0 to 7 for a displayed level of f_leds lit LEDs out of i_total.
// Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
uint8_t LocalVUMeter::vuZoneFromLeds(float f_leds, uint8_t i_total) {
  if(i_total < 2) {
    return 0;
  }

  float f_frac = constrain((f_leds - 1.0f) / (i_total - 1), 0.0f, 1.0f);
  return (uint8_t)min(f_frac * VU_ZONE_COUNT, (float)VU_ZONE_MAX);
}

// Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
// Its palette colour is capped at the current loudness zone; the top LED uses the palette's final colour.
ColorID LocalVUMeter::vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone) {
  if(i_total > 0 && i == i_total - 1) {
    return c_vu_palette.colors[VU_ZONE_MAX];
  }

  if(i_total < 2) {
    return c_vu_palette.colors[0];
  }

  // Palette step for this position, rounded to the nearest step across the full bar.
  uint8_t i_position = ((uint16_t)i * VU_ZONE_MAX * 2 + (i_total - 1)) / (2 * (i_total - 1));
  uint8_t i_zone_limit = min(i_zone, VU_ZONE_MAX);
  return c_vu_palette.colors[min(i_position, i_zone_limit)];
}

// Apply attack/release time to the full 1-to-i_total LED range, so duration does not depend on bar size.
float LocalVUMeter::easeDisplayLevel(float f_display, uint8_t i_target, uint8_t i_total, float f_elapsed_ms) {
  if(i_total == 0 || i_target == 0) {
    return 0.0f;
  }

  if(i_total == 1) {
    return (float)i_target;
  }

  // Match the other VU displays, which show at least one segment at normalized position 0.
  if(f_display < 1.0f) {
    f_display = 1.0f;
  }

  if(f_display < i_target) {
    if(i_music_vu_attack_ms == 0) {
      return (float)i_target;
    }

    float f_step = (float)(i_total - 1) * f_elapsed_ms / i_music_vu_attack_ms;
    return min((float)i_target, f_display + f_step);
  }

  if(f_display > i_target) {
    if(i_music_vu_release_ms == 0) {
      return (float)i_target;
    }

    float f_step = (float)(i_total - 1) * f_elapsed_ms / i_music_vu_release_ms;
    return max((float)i_target, f_display - f_step);
  }

  return f_display;
}

// Scales a base brightness by loudness: i_vu_brightness_floor% at zone 0, rising to 100% at zone 7.
uint8_t LocalVUMeter::vuBrightness(uint8_t i_base, uint8_t i_zone) {
  uint8_t i_top = min(i_zone, VU_ZONE_MAX);
  uint8_t i_percent = i_vu_brightness_floor + ((100 - i_vu_brightness_floor) * i_top) / VU_ZONE_MAX;
  return (uint8_t)((uint16_t)i_base * i_percent / 100);
}

// Lights the Power Cell LEDs up to the displayed VU level, which rises and falls one LED at a time toward i_vu_pcell_target.
// Colour follows the loudness: see vuLedColour(). Brightness follows the loudness: see vuBrightness().
void LocalVUMeter::drawPowercell() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  if(!isVUActive()) {
    return;
  }

  applyColorTheme();
  b_vu_displayed = true;
  auto& powercellMgr = LightingManager::getInstance(DEVICE_POWERCELL);
  uint8_t i_brightness = getBrightness(i_powercell_brightness);
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_last_draw);
  ms_vu_last_draw = ms_now;

  f_vu_display_leds = easeDisplayLevel(f_vu_display_leds, i_vu_pcell_target, i_powercell_num_leds, f_elapsed);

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
void LocalVUMeter::drawCyclotron() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  if(!isVUActive() || i_cyclotron_num_leds == 0) {
    return;
  }

  applyColorTheme();
  b_vu_displayed = true;
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_cyc_last_draw);
  ms_vu_cyc_last_draw = ms_now;

  f_vu_display_cyc = easeDisplayLevel(f_vu_display_cyc, i_vu_cyc_lid_target, i_cyclotron_num_leds, f_elapsed);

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

    // Colour is the palette step for this zone, from purple at zone 0 up to red at zone 7.
    ColorID i_colour = vuLedColour(i_zone, VU_ZONE_COUNT, i_zone);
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
void LocalVUMeter::drawInnerCake() {
#ifndef ESP32
  return; // VU is only supported on ESP32.
#endif

  if(!isVUActive() || i_inner_cyclotron_cake_num_leds == 0) {
    return;
  }

  applyColorTheme();
  b_vu_displayed = true;
  uint32_t ms_now = millis();
  float f_elapsed = (float)(ms_now - ms_vu_cake_last_draw);
  ms_vu_cake_last_draw = ms_now;

  f_vu_display_cake = easeDisplayLevel(f_vu_display_cake, i_vu_cyc_cake_target, i_inner_cyclotron_cake_num_leds, f_elapsed);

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
