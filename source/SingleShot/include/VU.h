/**
 *   GPStar Single-Shot Blaster
 *   Copyright (C) 2024-2026 Michael Rajotte <contact@gpstartechnologies.com>
 *                    & Dustin Grau <dustin.grau@gmail.com>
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
 * Displays music intensity on the 28-segment bargraph
 * and mini cyclotron LEDs with envelope smoothing and color gradients.
 *
 * Only active when the device is off and music is playing.
 */

/*
 * VU Meter Constants
 * Attack/Release Timing: Smooth LED response to music dynamics
 *
 * NOTE: Relies on audio.getVu() from a GPStar Audio device to return the latest value.
 */
constexpr uint8_t i_vu_brightness_floor = 50;  // Brightness percentage at the softest level. Rises to 100% at the loudest.
constexpr uint8_t i_music_vu_attack_ms = 50;   // Attack time for LED envelope (rapid response). Lower is faster; higher is slower.
constexpr uint8_t i_music_vu_release_ms = 150; // Release time for LED envelope (smooth fade). Lower is faster; higher is slower.

/*
 * Class that owns all VU Meter state and display for the Single-Shot Blaster.
 * Manages bargraph VU display and mini cyclotron LED rendering.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class LocalVUMeter : public VUMeter {
  private:
    void drawCyclotron();
    bool b_vu_displayed = false;
    LED_Palette8 c_vu_palette = getPaletteVUDefault();
    uint8_t i_applied_vu_theme = VU_COLOR_THEME_DEFAULT;
    millisDelay ms_music_vu_draw;

  public:
    // Determines when the VU data is actively read and reported across serial devices.
    bool isVUActive() const override {
    #ifdef ESP32
      // Music is playing (includes paused state).
      return b_playing_music;
    #else
      // Music is playing (includes paused state), and device is powered off.
      return b_playing_music && DEVICE_STATUS == MODE_OFF
            && (DEVICE_ACTION_STATUS == ACTION_IDLE || DEVICE_ACTION_STATUS == ACTION_OFF);
    #endif
    }

    // Determines when the VU data is utilized for display via LEDs as a jukebox mode.
    bool isVUDisplayed() const override {
      if(isVUActive()) {
        return DEVICE_STATUS == MODE_OFF && (DEVICE_ACTION_STATUS == ACTION_IDLE || DEVICE_ACTION_STATUS == ACTION_OFF);
      }

      return false; // Fallback response when VU data is not actively being read.
    }

    // Processes a changed VU reading from the local audio device.
    void pollMusicVU();

    // Changes the eight colors used by the VU display.
    void setPalette(const LED_Palette8& palette) {
      c_vu_palette = palette;
    }

    // Returns true if VU mode is currently active, false otherwise.
    bool updateState();

    // Returns whether the VU display has written to the LEDs or bargraph.
    bool hasDisplayed() const {
      return b_vu_displayed;
    }

    // Clears the LEDs and bargraph used by the VU display.
    void clear() {
      auto& cyclotronMgr = LightingManager::getInstance(CHAIN_SYSTEM);
      for(uint8_t i = 0; i < i_num_cyclotron_leds - 1; i++) {
        cyclotronMgr.setPixelColor(i_cyclotron_led_start + i, C_BLACK);
      }
      bargraph.off();
      bargraph.commit();
      b_vu_displayed = false;
    }

    // Updates the bargraph and mini cyclotron LEDs based on current VU level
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
        if(hasDisplayed()) {
          clear();
        }
        return;
      }

      if(ms_music_vu_draw.remaining() == 0) {
        uint8_t i_lit_segments = getDisplaySegments(Bargraph::Elements);
        for(uint8_t i = 0; i < Bargraph::Elements; i++) {
          bargraph.setElement(i, i < i_lit_segments);
        }
        bargraph.commit();
        drawCyclotron();
        b_vu_displayed = true;
        ms_music_vu_draw.start(DEVICE_REFRESH_MS);
      }
    }
};

// Define the LocalVUMeter pointer globally (initialized to nullptr).
LocalVUMeter* vuMeter = nullptr;

void setVUColorTheme(uint8_t i_theme) {
  if(!vuMeter->setColorTheme(i_theme)) {
    sendDebug(F("Invalid VU color theme"));
  }
  else {
    blasterConfig.vuColorTheme = i_theme;
  }
}

/*
 * Bridges music playback controls in Audio.h to the VU meter's clear method.
 * Audio.h is included before the VU meter class is defined.
 */
void clearMusicVU() {
  if(vuMeter->hasDisplayed() && DEVICE_STATUS == MODE_OFF
    && (DEVICE_ACTION_STATUS == ACTION_IDLE || DEVICE_ACTION_STATUS == ACTION_OFF)) {
    vuMeter->clear();
  }
}

/*
 * Updates VU data from the local GPStar Audio device when available.
 */
void LocalVUMeter::pollMusicVU() {
  if(isVUActive() && AUDIO_DEVICE == AUDIO_GPSTAR_ADV && i_audio_version >= 112) {
    uint8_t i_vu = audio.getVu();
    if(i_vu != vuData.vu) {
      VUMeter::update(i_vu, millis());
    }
  }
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

  updateDisplayPosition(millis(), i_music_vu_attack_ms, i_music_vu_release_ms);
  return true;
}

void LocalVUMeter::drawCyclotron() {
  if(!isVUDisplayed()) {
    return;
  }

  const uint8_t i_rows = i_num_cyclotron_leds - 1;
  uint8_t i_zone = min((uint8_t)(getDisplayPosition() * VU_ZONE_COUNT), VU_ZONE_MAX);
  uint8_t i_lit_rows = getDisplaySegments(i_rows);
  uint8_t i_brightness_percent = i_vu_brightness_floor + (uint16_t)i_zone * (100 - i_vu_brightness_floor) / VU_ZONE_MAX;
  uint8_t i_brightness = (uint8_t)((uint16_t)i_brightness_percent * 255 / 100);
  auto& cyclotronMgr = LightingManager::getInstance(CHAIN_SYSTEM);

  for(uint8_t i_row = 0; i_row < i_rows; i_row++) {
    uint8_t i_color = ((uint16_t)i_row * VU_ZONE_MAX * 2 + i_rows - 1) / (2 * (i_rows - 1));
    ColorID c_color = i_row < i_lit_rows ? c_vu_palette.colors[min(i_color, i_zone)] : C_BLACK;
    cyclotronMgr.setPixelColor(i_cyclotron_led_start + i_row, c_color, i_brightness);
  }
}
