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

// Defined in System.h, which is included after this file.
inline uint8_t getBrightness(uint8_t i_percent);
uint8_t cyclotronLookupTable(uint8_t index);

/*
 * VU Meter - Settings and State
 *
 * NOTE: Relies on getMusicVU() from Audio.h to return the latest value from the GPStar Audio device.
 */
constexpr float f_vu_full_scale = 100.0f; // Full-scale raw VU value reported by the audio board. This value maps to 0 dB (top of the bar).
constexpr float f_db_floor = -48.0f; // Lowest dB level shown on the bar. Anything quieter than this sits at the bottom.
constexpr float f_peak_decay_per_sec = 1.5f; // Raw counts per second the running peak falls back toward the current level.
constexpr float f_floor_recover_per_sec = 0.5f; // Raw counts per second the running floor rises back toward the current level.
constexpr float f_min_span = 10.0f; // Minimum raw counts between the running peak and floor, so quiet passages don't stretch to the full bar.
constexpr float f_kick_threshold = 8.0f; // Raw count rise from one reading to the next that triggers a kick.
constexpr float f_kick_boost = 0.3f; // Position boost added when a kick triggers, from 0.0 to 1.0.
constexpr float f_kick_decay_per_sec = 2.0f; // Position boost lost per second after a kick.
constexpr uint8_t i_vu_brightness_floor = 50; // Brightness percentage of the lit LEDs at the softest level. Rises to 100% at the loudest.
constexpr uint16_t i_vu_attack_ms = 10; // Time in milliseconds for the VU level to step up by one LED. Lower is faster.
constexpr uint16_t i_vu_release_ms = 20; // Time in milliseconds for the VU level to step down by one LED. Lower is faster.
constexpr bool b_vu_cyc_reverse = true; // Outer Cyclotron lid bars fill from the bottom up when true, and from the top down when false.

// Defines the common struct for VU data, which can be used by other includes throughout the code.
struct VUData {
  uint8_t vu = 0;              // Current raw VU value from the sound card.
  uint8_t prev_vu = 0;         // Previous raw VU value, used to send only on change.
  float db = 0.0f;             // Approximate dB level relative to full scale.
  uint8_t zone = 0;            // Colour zone from 0 (softest) to 5 (loudest).
  uint8_t pcell = 0;           // Count of Power Cell LEDs to illuminate.
  uint8_t cycLid = 0;          // Count of outer Cyclotron LEDs to illuminate.
  uint8_t cycCake = 0;         // Count of inner Cyclotron LEDs to illuminate.
  float peak = 0.0f;           // Running peak raw VU value. Jumps up at once and decays slowly.
  float floor = 0.0f;          // Running floor raw VU value. Drops at once and recovers slowly.
  float kick = 0.0f;           // Temporary position boost after a sudden rise. Decays over time.
  float position = 0.0f;       // Normalized level from 0.0 to 1.0 within the running range, including any kick.
  uint32_t ms_last_update = 0; // Time of the last reading, used to scale decay and recovery. 0 means no reading since playback started.
};

/*
 * Class that owns all VU Meter state and drawing for the Power Cell and Cyclotron.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class VUMeter {
  public:
    // Read-only access to the latest VU state, for the web UI and animations.
    const VUData& getData() const {
      return vuData;
    }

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
    VUData vuData; // Single VU State.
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

// Define the VUMeter pointer globally (initialized to nullptr).
VUMeter* vuMeter = nullptr;

/**
 * Define all VUMeter class methods below, using the definition above as merely an interface.
 */

// Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
void VUMeter::update(uint8_t i_vu) {
  uint32_t ms_now = millis();
  bool b_first = (vuData.ms_last_update == 0); // First reading since playback started, so the range starts at this value.
  float f_elapsed_sec = b_first ? 0.0f : (ms_now - vuData.ms_last_update) / 1000.0f;
  vuData.ms_last_update = ms_now;

  vuData.prev_vu = vuData.vu; // Keep the previous value before storing the new one.
  vuData.vu = i_vu;

  // Level in dB relative to full scale. Not clamped here; the bar position below is clamped to the floor.
  // A VU of 0 has no defined dB value, so it is stored as the floor.
  vuData.db = (i_vu > 0) ? 20.0f * log10f(i_vu / f_vu_full_scale) : f_db_floor;

  // Running peak: jumps up to any higher reading, otherwise decays toward the current reading.
  if(b_first || i_vu > vuData.peak) {
    vuData.peak = i_vu;
  }
  else {
    vuData.peak = max((float)i_vu, vuData.peak - f_peak_decay_per_sec * f_elapsed_sec);
  }

  // Running floor: drops to any lower reading, otherwise recovers toward the current reading.
  if(b_first || i_vu < vuData.floor) {
    vuData.floor = i_vu;
  }
  else {
    vuData.floor = min((float)i_vu, vuData.floor + f_floor_recover_per_sec * f_elapsed_sec);
  }

  // Keep a minimum span so quiet passages don't stretch to the full bar.
  vuData.peak = max(vuData.peak, vuData.floor + f_min_span);

  // Position of this reading within the running range, from 0.0 to 1.0.
  float f_pos = constrain((i_vu - vuData.floor) / (vuData.peak - vuData.floor), 0.0f, 1.0f);

  // Kick: a sudden rise above the previous reading sets a boost that decays back to zero.
  if(!b_first && (float)i_vu - vuData.prev_vu > f_kick_threshold) {
    vuData.kick = f_kick_boost;
  }
  else {
    vuData.kick = max(0.0f, vuData.kick - f_kick_decay_per_sec * f_elapsed_sec);
  }

  vuData.position = constrain(f_pos + vuData.kick, 0.0f, 1.0f);

  // Lit LEDs, from 1 (always at least one) up to the device LED count. A device with no LEDs gets 0.
  auto litLeds = [this](uint8_t i_total) -> uint8_t {
    return (i_total > 0) ? 1 + (uint8_t)roundf(vuData.position * (i_total - 1)) : 0;
  };
  vuData.pcell = litLeds(i_powercell_num_leds);
  vuData.cycLid = litLeds(i_cyclotron_num_leds);
  vuData.cycCake = litLeds(i_inner_cyclotron_cake_num_leds);

  // Colour zone 0 to 5: each zone covers one sixth of the window (0 = softest, 5 = loudest).
  // The zones are indices only; the animation code decides the usage (colours, brightness, etc.).
  vuData.zone = (uint8_t)min(vuData.position * 6.0f, 5.0f);
}

// Loudness zone 0 to 5 for a displayed level of f_leds lit LEDs out of i_total.
// Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
uint8_t VUMeter::vuZoneFromLeds(float f_leds, uint8_t i_total) {
  if(i_total < 2) {
    return 0;
  }

  float f_frac = constrain((f_leds - 1.0f) / (i_total - 1), 0.0f, 1.0f);
  return (uint8_t)min(f_frac * 6.0f, 5.0f);
}

// Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
// The palette runs purple, blue, green, yellow, orange, red from bottom to top, but never goes above the loudness zone.
// The top LED (highest index) is always red.
ColorID VUMeter::vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone) {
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
uint8_t VUMeter::vuBrightness(uint8_t i_base, uint8_t i_zone) {
  uint8_t i_top = min(i_zone, (uint8_t)5);
  uint8_t i_percent = i_vu_brightness_floor + ((100 - i_vu_brightness_floor) * i_top) / 5;
  return (uint8_t)((uint16_t)i_base * i_percent / 100);
}

// Lights the Power Cell LEDs up to the displayed VU level, which rises and falls one LED at a time toward vuData.pcell.
// Colour follows the loudness: see vuLedColour(). Brightness follows the loudness: see vuBrightness().
void VUMeter::drawPowercell() {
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
void VUMeter::drawCyclotron() {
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
void VUMeter::drawInnerCake() {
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
