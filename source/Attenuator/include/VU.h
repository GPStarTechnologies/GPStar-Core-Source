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
 * and upper/lower indicator LEDs with named RGB colors.
 * 
 * Triggered by A_MUSIC_VU API command from the Proton Pack.
 * Only active when: pack is OFF and music is playing.
 * Exits when: pack powers on OR music stops.
 */

#include "LightConfig.h"

/*
 * VU Meter Constants
 * Attack/Release Timing: Smooth LED response to music dynamics
 */
constexpr uint8_t i_music_vu_attack_ms = 50;                // Attack time for LED envelope (rapid response)
constexpr uint8_t i_music_vu_release_ms = 150;              // Release time for LED envelope (smooth fade)

/*
 * Class that owns all VU Meter state and display for the Attenuator.
 * Manages bargraph VU display and upper/lower LED color gradients.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class AttenuatorVUMeter : public VUMeter {
  public:
    // Music is playing, not paused, and the pack and wand are off.
    bool isVUActive() const override {
      return b_playing_music && !b_music_paused && !b_pack_on && !b_pack_shutting_down && !b_wand_on;
    }

    // Returns the current raw VU level (0-255)
    uint8_t getLevel() const {
      return vuData.vu;
    }

    // Returns the frequency zone (0-5)
    uint8_t getFrequencyZone() const {
      return vuData.zone;
    }

    // Returns the normalized VU position (0-255)
    uint8_t getPosition() const {
      return (uint8_t)(vuData.position * 255.0f + 0.5f);
    }

    // Updates VU meter with new VU data from the pack
    // d[0] = raw VU (0-255)
    // d[1] = frequency zone (0-5)
    // d[2] = normalized position (0-255)
    void update(uint8_t i_vu, uint8_t i_zone = 0, uint8_t i_pos = 0);

    // Returns true if VU mode is currently active, false otherwise.
    bool updateState();

    // Updates the upper/lower LED colors based on current VU level with named colors
    void draw() {
      if(!isVUActive()) {
        return; // Only update when VU display is active
      }

      auto& mgr = LightingManager::getInstance();
      uint8_t led_upper = mgr.getMappedIndex(UPPER_LED);
      uint8_t led_lower = mgr.getMappedIndex(LOWER_LED);

      // Envelope smoothing: Attack (50ms) rises quickly to peaks, Release (150ms) fades smoothly
      uint8_t i_target_level = vuData.vu;
      if(i_target_level > i_music_vu_level_smoothed) {
        // Attack phase: rise toward target quickly (50ms per step)
        b_music_vu_envelope_rising = true;
        if(ms_music_vu_envelope.remaining() == 0) {
          i_music_vu_level_smoothed = min(255, i_music_vu_level_smoothed + 1);
          ms_music_vu_envelope.start(i_music_vu_attack_ms);
        }
      } else if(i_target_level < i_music_vu_level_smoothed) {
        // Release phase: fall toward target slowly (150ms per step)
        b_music_vu_envelope_rising = false;
        if(ms_music_vu_envelope.remaining() == 0) {
          i_music_vu_level_smoothed = max(0, i_music_vu_level_smoothed - 1);
          ms_music_vu_envelope.start(i_music_vu_release_ms);
        }
      }

      uint8_t i_zone_level = i_music_vu_level_smoothed;

      // Upper LED: Warm colors for high VU levels (128-255)
      // Shows Yellow → Orange → Red as VU increases
      if(i_zone_level >= 128) {
        ColorID upper_color;
        uint8_t i_local_level = i_zone_level - 128; // Normalize to 0-127

        if(i_local_level >= 85) {
          // Red region: 213-255
          upper_color = C_RED;
        } else if(i_local_level >= 42) {
          // Orange region: 170-212
          upper_color = C_ORANGE;
        } else {
          // Yellow region: 128-169
          upper_color = C_YELLOW;
        }
        mgr.setPixelColor(led_upper, upper_color, i_music_vu_level_smoothed);
      } else {
        // Below 128: Turn off upper LED
        mgr.setPixelColor(led_upper, C_BLACK, 0);
      }

      // Lower LED: Cool colors for low VU levels (0-127)
      // Shows Purple → Blue → Aqua as VU increases
      if(i_zone_level <= 127) {
        ColorID lower_color;

        if(i_zone_level >= 85) {
          // Aqua region: 85-127
          lower_color = C_AQUA;
        } else if(i_zone_level >= 43) {
          // Blue region: 43-84
          lower_color = C_BLUE;
        } else {
          // Purple region: 0-42
          lower_color = C_PURPLE;
        }
        mgr.setPixelColor(led_lower, lower_color, i_music_vu_level_smoothed);
      } else {
        // Above 127: Turn off lower LED
        mgr.setPixelColor(led_lower, C_BLACK, 0);
      }
    }

  private:
    // VU State Variables
    uint8_t i_music_vu_level_smoothed = 0;                  // Envelope-smoothed VU level (0-255) for LED brightness
    bool b_music_vu_envelope_rising = false;                // true = attack phase, false = release phase
    millisDelay ms_music_vu_envelope;                       // Timing for LED envelope attack/release
};

// Define the AttenuatorVUMeter pointer globally (initialized to nullptr).
AttenuatorVUMeter* vuMeter = nullptr;

/*
 * AttenuatorVUMeter::update() - Updates VU meter with new data from the pack
 *
 * Receives VU data while the display is active.
 */
void AttenuatorVUMeter::update(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos) {
  if(!isVUActive()) {
    return;
  }

  setData(i_vu, i_zone, i_pos);
}

/*
 * AttenuatorVUMeter::updateState() - Updates VU meter state machine
 *
 * Checks the current playback and device state.
 * Returns true if VU mode is currently active, false otherwise.
 */
bool AttenuatorVUMeter::updateState() {
  return isVUActive();
}
