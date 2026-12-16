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

/*
 * Function prototypes.
 */
void powercellDrawVU();
void cyclotronDrawVU();

/*
 * VU Meter - Settings and State
 *
 * NOTE: Relies on i_music_vu from Audio.h to hold the data from the GPStar Audio device.
 */
constexpr float f_vu_full_scale = 100.0f; // Full-scale raw VU value reported by the audio board. This value maps to 0 dB (top of the bar).
constexpr float f_db_floor = -48.0f; // Lowest dB level shown on the bar. Anything quieter than this sits at the bottom.
constexpr uint8_t i_vu_brightness_floor = 50; // Brightness percentage of the lit LEDs at the softest level. Rises to 100% at the loudest.
uint16_t i_vu_rise_ms = 10; // Time in milliseconds for the VU level to rise by one LED. Lower is faster.
uint16_t i_vu_fall_ms = 20; // Time in milliseconds for the VU level to fall by one LED. Lower is faster.
float f_vu_led_level[MAX_POWERCELL_LED_COUNT] = { 0 }; // Current brightness of each Power Cell LED while fading, from 0.0 to 1.0.
uint32_t ms_vu_last_draw = 0; // Timestamp of the last Power Cell VU draw, used to step the displayed level.
float f_vu_display_leds = 0.0f; // Displayed Power Cell VU level in LEDs, rising and falling toward vuData.pcell.
uint32_t ms_vu_cyc_last_draw = 0; // Timestamp of the last Cyclotron lid VU draw.
float f_vu_display_cyc = 0.0f; // Displayed Cyclotron lid VU level in LEDs, rising and falling toward vuData.cycLid.
struct VUData {
  uint8_t vu = 0;      // Current raw VU value from the sound card.
  uint8_t prev_vu = 0; // Previous raw VU value, used to send only on change.
  float db = 0.0f;     // Approximate dB level relative to full scale.
  uint8_t zone = 0;    // Colour zone from 0 (softest) to 5 (loudest).
  uint8_t pcell = 0;   // Count of Power Cell LEDs to illuminate.
  uint8_t cycLid = 0;  // Count of outer Cyclotron LEDs to illuminate.
  uint8_t cycCake = 0; // Count of inner Cyclotron LEDs to illuminate.
};
VUData vuData; // Single VU State.

// Converts the latest raw VU value into dB, colour zone, and the LED counts to illuminate for each device.
void updateVUData(uint8_t i_vu) {
  vuData.prev_vu = vuData.vu; // Keep the previous value before storing the new one.
  vuData.vu = i_vu;

  // Level in dB relative to full scale. Not clamped here; the bar position below is clamped to the floor.
  // A VU of 0 has no defined dB value, so it is stored as the floor.
  vuData.db = (i_vu > 0) ? 20.0f * log10f(i_vu / f_vu_full_scale) : f_db_floor;

  // Position within the floor-to-0 dB window, from 0.0 to 1.0.
  float f_level = constrain((vuData.db - f_db_floor) / -f_db_floor, 0.0f, 1.0f);

  // Lit LEDs, from 1 (always at least one) up to the device LED count. A device with no LEDs gets 0.
  auto litLeds = [f_level](uint8_t i_total) -> uint8_t {
    return (i_total > 0) ? 1 + (uint8_t)roundf(f_level * (i_total - 1)) : 0;
  };
  vuData.pcell = litLeds(i_powercell_num_leds);
  vuData.cycLid = litLeds(i_cyclotron_num_leds);
  vuData.cycCake = litLeds(i_inner_cyclotron_cake_num_leds);

  // Colour zone 0 to 5: each zone covers one sixth of the window (0 = softest, 5 = loudest).
  // The zones are indices only; the animation code decides the usage (colours, brightness, etc.).
  vuData.zone = (uint8_t)min(f_level * 6.0f, 5.0f);
}

// Loudness zone 0 to 5 for a displayed level of f_leds lit LEDs out of i_total.
// Uses the eased display level, not the raw packet value, so zones only change as LEDs actually light or go dark.
uint8_t vuZoneFromLeds(float f_leds, uint8_t i_total) {
  if(i_total < 2) {
    return 0;
  }

  float f_frac = constrain((f_leds - 1.0f) / (i_total - 1), 0.0f, 1.0f);
  return (uint8_t)min(f_frac * 6.0f, 5.0f);
}

// Colour for LED i of i_total LEDs, set by its fixed position on the bar so colours don't shift as the level changes.
// The palette runs purple, blue, green, yellow, orange, red from bottom to top, but never goes above the loudness zone.
// The top LED (highest index) is always red.
ColorID vuLedColour(uint8_t i, uint8_t i_total, uint8_t i_zone) {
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
uint8_t vuBrightness(uint8_t i_base, uint8_t i_zone) {
  uint8_t i_top = min(i_zone, (uint8_t)5);
  uint8_t i_percent = i_vu_brightness_floor + ((100 - i_vu_brightness_floor) * i_top) / 5;
  return (uint8_t)((uint16_t)i_base * i_percent / 100);
}

// Lights the Power Cell LEDs up to the displayed VU level, which rises and falls one LED at a time toward vuData.pcell.
// Colour follows the loudness: see vuLedColour(). Brightness follows the loudness: see vuBrightness().
void powercellDrawVU() {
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

  // Move the displayed level toward the target: one LED per i_vu_rise_ms going up, one per i_vu_fall_ms going down.
  // A time of 0 means no easing, so the level jumps straight to the target.
  if(!b_vu_active) {
    f_vu_display_leds = 0.0f; // Blank right away when not playing.
  }
  else if(f_vu_display_leds < vuData.pcell) {
    f_vu_display_leds = (i_vu_rise_ms == 0) ? (float)vuData.pcell : min((float)vuData.pcell, f_vu_display_leds + f_elapsed / i_vu_rise_ms);
  }
  else {
    f_vu_display_leds = (i_vu_fall_ms == 0) ? (float)vuData.pcell : max((float)vuData.pcell, f_vu_display_leds - f_elapsed / i_vu_fall_ms);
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

// Lights the Cyclotron lid LEDs up to the displayed VU level, using the same rise/fall timing and colour ramp as the Power Cell.
// The first LED is at top centre, and the LEDs run clockwise from there in lookup table order, skipping empty slots.
void cyclotronDrawVU() {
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

  // Move the displayed level toward the target: one LED per i_vu_rise_ms going up, one per i_vu_fall_ms going down.
  // A time of 0 means no easing, so the level jumps straight to the target.
  if(!b_vu_active) {
    f_vu_display_cyc = 0.0f; // Blank right away when not playing.
  }
  else if(f_vu_display_cyc < vuData.cycLid) {
    f_vu_display_cyc = (i_vu_rise_ms == 0) ? (float)vuData.cycLid : min((float)vuData.cycLid, f_vu_display_cyc + f_elapsed / i_vu_rise_ms);
  }
  else {
    f_vu_display_cyc = (i_vu_fall_ms == 0) ? (float)vuData.cycLid : max((float)vuData.cycLid, f_vu_display_cyc - f_elapsed / i_vu_fall_ms);
  }

  // Build the physical LED order from the lookup table: top centre first, then clockwise. Empty slots (0) are skipped.
  uint8_t i_order[OUTER_CYCLOTRON_LED_MAX] = { 0 };
  uint8_t i_found = 0;

  for(uint8_t i = 0; i < OUTER_CYCLOTRON_LED_MAX && i_found < i_cyclotron_num_leds; i++) {
    uint8_t i_tmp = cyclotronLookupTable(i);

    if(i_tmp > 0) {
      i_order[i_found++] = i_tmp + i_cyclotron_led_start - 1;
    }
  }

  uint8_t i_brightness = getBrightness(i_cyclotron_brightness);
  auto& cyclotronLidMgr = LightingManager::getInstance(DEVICE_CYCLOTRON_LID);

  uint8_t i_zone = vuZoneFromLeds(f_vu_display_cyc, i_cyclotron_num_leds);

  for(uint8_t i = 0; i < i_found; i++) {
    ColorID i_colour = vuLedColour(i, i_cyclotron_num_leds, i_zone);

    // Each LED fills across its own step of the displayed level, so the ring builds one LED at a time.
    float f_level = constrain(f_vu_display_cyc - i, 0.0f, 1.0f);

    if(f_level > 0.0f) {
      cyclotronLidMgr.setPixelColor(i_order[i], cyclotronLidMgr.getColorRGB(i_colour, (uint8_t)(vuBrightness(i_brightness, i_zone) * f_level)));
    }
    else {
      cyclotronLidMgr.setPixelColor(i_order[i], C_BLACK, i_brightness);
    }
  }
}
