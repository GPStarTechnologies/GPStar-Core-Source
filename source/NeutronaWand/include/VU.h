/**
 *   GPStar Neutrona Wand - Ghostbusters Proton Pack & Neutrona Wand.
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

// Forward Declarations
void bargraphMusicVU();
void bargraphClearAlt();
void wandBargraphControl(uint8_t i_t_level);
void wandBarrelLightsOff();

/*
 * Music Volume Unit (VU) Meter - Settings and State
 *
 * Displays music intensity on the bargraph (HT16K33 segment display or 5 LEDs)
 * and barrel LEDs with envelope smoothing and color gradients.
 * 
 * Receives A_MUSIC_VU data from the Proton Pack or polls local audio in standalone mode.
 * Only active when: wand is OFF, pack is OFF or standalone, and music is playing without being paused.
 * Exits when: pack powers on, wand is activated, OR music stops.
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
 * Class that owns all VU Meter state and display for the Neutrona Wand.
 * Manages bargraph VU display and barrel LED rendering.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class LocalVUMeter : public VUMeter {
  private:
    bool b_vu_displayed = false;
    uint8_t i_applied_vu_theme = VU_COLOR_THEME_DEFAULT;
    LED_Palette8 c_vu_palette = getPaletteVUDefault();
    millisDelay ms_music_vu_draw;
    void drawBarrel();

  public:
    // Determines when the VU data is actively read and reported across serial devices.
    bool isVUActive() const override {
    #ifdef ESP32
      // Music is playing (includes paused state), which may come from the pack or wand.
      return b_playing_music;
    #else
      // Only report music VU while playback is active (from pack or wand) and the wand is off and idle.
      return b_playing_music && WAND_STATUS == MODE_OFF &&
            (WAND_ACTION_STATUS == ACTION_IDLE || WAND_ACTION_STATUS == ACTION_OFF);
    #endif
    }

    // Determines when the VU data is utilized for display via LEDs as a jukebox mode.
    bool isVUDisplayed() const override {
      if(isVUActive()) {
        // Only show music VU while playback is active and the wand is off and idle.
        if(WAND_STATUS != MODE_OFF || (WAND_ACTION_STATUS != ACTION_IDLE && WAND_ACTION_STATUS != ACTION_OFF)) {
          return false;
        }

        // Standalone playback has no pack to check; connected playback requires the pack to be off.
        return b_wand_standalone || (!b_pack_on && !b_pack_shutting_down);
      }

      return false; // Fallback response when VU data is not actively being read.
    }

    // Polls the local audio device and updates the VU data when the level changes.
    bool pollMusicVU();

    // Updates VU meter with new VU data from the pack
    // d[0] = raw VU (0-255)
    // d[1] = frequency zone (0-7)
    // d[2] = normalized position (0-255)
    void update(uint8_t i_vu, uint8_t i_zone = 0, uint8_t i_pos = 0);

    // Changes the eight colors used by the Wand VU display.
    void setPalette(const LED_Palette8& palette) {
      c_vu_palette = palette;
    }

    // Returns true if VU mode is currently active, false otherwise.
    bool updateState();

    // Returns whether the VU display has written to the Wand LEDs or bargraph.
    bool hasDisplayed() const {
      return b_vu_displayed;
    }

    // Clears the LEDs and bargraph used by the VU display.
    void clear() {
      wandBarrelLightsOff();
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        bargraphClearAlt();
      } else {
        wandBargraphControl(0);
      }
      b_vu_displayed = false;
    }

    // Updates the bargraph and barrel LEDs based on current VU level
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
        bargraphMusicVU();
        drawBarrel();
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
}

/*
 * Bridges stopMusic() in Audio.h to the VU meter's clear method.
 * Audio.h is included before the VU meter class is defined.
 */
void clearMusicVU() {
  if(vuMeter->hasDisplayed() && (b_wand_standalone || (!b_pack_on && !b_pack_shutting_down)) && WAND_STATUS == MODE_OFF
    && (WAND_ACTION_STATUS == ACTION_IDLE || WAND_ACTION_STATUS == ACTION_OFF)) {
    vuMeter->clear();
  }
}

bool LocalVUMeter::pollMusicVU() {
  if(!b_wand_standalone || !isVUActive()) {
    return false;
  }

  uint8_t i_vu = AUDIO_DEVICE == AUDIO_GPSTAR_ADV && i_audio_version >= 112 ? audio.getVu() : 0;
  if(i_vu == vuData.vu) {
    return false;
  }

  VUMeter::update(i_vu, millis());
  return true;
}

/*
 * LocalVUMeter::update() - Updates VU meter with new data from the pack
 *
 * Receives raw VU level, frequency zone, and position values.
 * d[0] = raw VU (0-255)
 * d[1] = frequency zone (0-7)
 * d[2] = normalized position (0-255)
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

  updateDisplayPosition(millis(), i_music_vu_attack_ms, i_music_vu_release_ms);
  return true;
}

void LocalVUMeter::drawBarrel() {
  const uint8_t* p_barrel = nullptr;
  uint8_t i_rows = 12;
  uint8_t i_leds_per_row = 4;

  switch(WAND_BARREL_LED) {
    case FRUTTO_BARREL:
      p_barrel = frutto_barrel;
    break;

    case GPSTAR_BARREL:
      p_barrel = gpstar_barrel;
    break;

    case GPSTAR_BARREL_II:
      p_barrel = gpstar_barrel_ii;
    break;

    case HASBRO_BARREL:
      i_rows = 4;
      i_leds_per_row = 1;
    break;

    case GPSTAR_BARREL_MINI:
      return; // Both LEDs are part of the tip.

    default:
      return;
  }

  uint8_t i_zone = min((uint8_t)(getDisplayPosition() * VU_ZONE_COUNT), VU_ZONE_MAX);
  uint8_t i_lit_rows = getDisplaySegments(i_rows);
  uint8_t i_brightness_percent = i_vu_brightness_floor + (uint16_t)i_zone * (100 - i_vu_brightness_floor) / VU_ZONE_MAX;
  uint8_t i_brightness = (uint8_t)((uint16_t)i_brightness_percent * 255 / 100);
  ColorOrder i_color_order = WAND_BARREL_LED == HASBRO_BARREL ? ORDER_GRB : ORDER_RGB;
  auto& barrelMgr = LightingManager::getInstance(CHAIN_BARREL);

  for(uint8_t i_row = 0; i_row < i_rows; i_row++) {
    uint8_t i_color = ((uint16_t)i_row * VU_ZONE_MAX * 2 + i_rows - 1) / (2 * (i_rows - 1));
    LED_RGB c_color = i_row < i_lit_rows
      ? barrelMgr.getColorRaw(c_vu_palette.colors[min(i_color, i_zone)], i_brightness, i_color_order)
      : LED_RGB_BLACK;

    for(uint8_t i_led = 0; i_led < i_leds_per_row; i_led++) {
      uint8_t i_index = i_row * i_leds_per_row + i_led;
      barrelMgr.setPixelColor(p_barrel ? PROGMEM_READU8(p_barrel[i_index]) : i_index, c_color);
    }
  }
}
