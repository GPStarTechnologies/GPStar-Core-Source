/**
 *   GPStar Attenuator - Ghostbusters Proton Pack & Neutrona Wand.
 *   Copyright (C) 2023-2026 Michael Rajotte <contact@gpstartechnologies.com>
 *                         & Dustin Grau <dustin.grau@gmail.com>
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

/*
 * Music Volume Unit (VU) Meter - Settings and State
 *
 * Displays music intensity on the bargraph (HT16K33 segment display)
 * and upper/lower indicator LEDs using the selected VU palette.
 * 
 * Triggered by A_MUSIC_VU API command from the Proton Pack.
 * Only active when: pack is OFF and music is playing.
 * Exits when: pack powers on OR music stops.
 */

#include "LightConfig.h"

void bargraphOff();
void deviceBodyLightsOff();

/*
 * VU Meter Constants
 * Attack/Release Timing: Smooth LED response to music dynamics
 *
 * NOTE: Relies on audio.getVU() from a GPStar Audio device to return the latest value from the GPStar Audio device.
 */
constexpr uint8_t i_music_vu_attack_ms = 50;   // Attack time for LED envelope (rapid response). Lower is faster; higher is slower.
constexpr uint8_t i_music_vu_release_ms = 150; // Release time for LED envelope (smooth fade). Lower is faster; higher is slower.

/*
 * Class that owns all VU Meter state and display for the Attenuator.
 * Manages bargraph VU display and upper/lower LED color gradients.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class LocalVUMeter : public VUMeter {
  private:
    bool b_vu_displayed = false;
    LED_Palette8 c_vu_palette = getPaletteVUDefault();
    uint8_t i_applied_vu_theme = VU_COLOR_THEME_DEFAULT;

  public:
    // Determines when the VU data is actively read and reported across serial devices.
    bool isVUActive() const override {
    #ifdef ESP32
      // Music is playing (includes paused state).
      return b_playing_music;
    #else
      // Music is playing (includes paused state), and the pack and wand are off.
      return b_playing_music && !b_pack_on && !b_pack_shutting_down && !b_wand_on;
    #endif
    }

    // Determines when the VU data is utilized for display via LEDs as a jukebox mode.
    bool isVUDisplayed() const override {
      if(isVUActive()) {
        // The pack is powered off (and not ramping down) and wand is off.
        return !b_pack_on && !b_pack_shutting_down && !b_wand_on;
      }

      return false; // Fallback response when VU data is not actively being read.
    }

    // Updates VU meter with new VU data from the pack
    // d[0] = raw VU (0-255)
    // d[1] = frequency zone (0-7)
    // d[2] = normalized position (0-255)
    void update(uint8_t i_vu, uint8_t i_zone = 0, uint8_t i_pos = 0);

    // Changes the eight colors used by the Attenuator VU display.
    void setPalette(const LED_Palette8& palette) {
      c_vu_palette = palette;
    }

    // Returns true if VU mode is currently active, false otherwise.
    bool updateState();

    // Tracks whether the VU display has written to the LEDs or bargraph.
    bool hasDisplayed() const {
      return b_vu_displayed;
    }

    void markDisplayed() {
      b_vu_displayed = true;
    }

    // Clears the LEDs and bargraph used by the VU display.
    void clear() {
      deviceBodyLightsOff();
      bargraphOff();
      b_vu_displayed = false;
    }

    // Updates the upper/lower LED colors based on current VU level and selected palette.
    void draw() {
      if(!isVUDisplayed()) {
        return; // Only update when VU display is active
      }

      uint8_t i_theme = getColorTheme();
      if(i_theme != i_applied_vu_theme) {
        setPalette(getPaletteVUForTheme(i_theme));
        i_applied_vu_theme = i_theme;
      }

      if(i_theme == VU_COLOR_THEME_DISABLED) {
        return;
      }

      auto& mgr = LightingManager::getInstance();
      uint8_t led_upper = mgr.getMappedIndex(UPPER_LED);
      uint8_t led_lower = mgr.getMappedIndex(LOWER_LED);

      uint8_t i_zone = min((uint8_t)(getDisplayPosition() * VU_ZONE_COUNT), VU_ZONE_MAX);
      uint8_t i_zone_level = (uint8_t)(getDisplayPosition() * 255.0f + 0.5f);

      // Upper LED uses the brighter half of the VU palette.
      if(i_zone >= VU_ZONE_COUNT / 2) {
        mgr.setPixelColor(led_upper, c_vu_palette.colors[i_zone], i_zone_level);
      } else {
        mgr.setPixelColor(led_upper, C_BLACK, 0);
      }

      uint8_t i_lower_level = i_zone_level > 127 ? 127 : i_zone_level;
      uint8_t i_lower_zone = min(i_zone, (uint8_t)(VU_ZONE_COUNT / 2 - 1));
      mgr.setPixelColor(led_lower, c_vu_palette.colors[i_lower_zone], i_lower_level);
      markDisplayed();
    }
};

// Define the LocalVUMeter pointer globally (initialized to nullptr).
LocalVUMeter* vuMeter = nullptr;

/*
 * LocalVUMeter::update() - Updates VU meter with new data from the pack
 *
 * Receives VU data while the display is active.
 */
void LocalVUMeter::update(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos) {
  if(!isVUActive()) {
    return;
  }

  setData(i_vu, i_zone, i_pos);
}

/*
 * LocalVUMeter::updateState() - Updates VU meter state machine
 *
 * Checks the current playback and device state.
 * Returns true if VU mode is currently active, false otherwise.
 */
bool LocalVUMeter::updateState() {
  if(!isVUDisplayed()) {
    return false;
  }

  if(getColorTheme() == VU_COLOR_THEME_DISABLED && hasDisplayed()) {
    clear();
  }

  updateDisplayPosition(millis(), i_music_vu_attack_ms, i_music_vu_release_ms);
  return true;
}
