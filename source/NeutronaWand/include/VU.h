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
uint8_t bargraphLookupTable(uint8_t index);
void bargraphMusicVU();

/*
 * Music Volume Unit (VU) Meter - Settings and State
 *
 * Displays music intensity on the bargraph (HT16K33 segment display or 5 LEDs)
 * and barrel LEDs with envelope smoothing and color gradients.
 * 
 * Triggered by A_MUSIC_VU API command from the Proton Pack.
 * Only active when: wand is OFF, pack is OFF, and music is playing.
 * Exits when: pack powers on, wand is activated, OR music stops.
 */

/*
 * VU Meter Constants
 * Attack/Release Timing: Smooth LED response to music dynamics
 */
constexpr uint8_t i_music_vu_attack_ms = 50;                // Attack time for LED envelope (rapid response)
constexpr uint8_t i_music_vu_release_ms = 150;              // Release time for LED envelope (smooth fade)

/*
 * Class that owns all VU Meter state and display for the Neutrona Wand.
 * Manages bargraph VU display and barrel LED rendering.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class WandVUMeter : public VUMeter {
  public:
    // Music is playing, not paused, and the pack and wand are off.
    bool isVUActive() const override {
      return b_playing_music && !b_music_paused && !b_pack_on && !b_pack_shutting_down && WAND_STATUS == MODE_OFF
        && WAND_ACTION_STATUS != ACTION_ACTIVATE && WAND_ACTION_STATUS != ACTION_FIRING && WAND_ACTION_STATUS != ACTION_OVERHEATING;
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

    // Updates the bargraph and barrel LEDs based on current VU level
    void draw() {
      if(!isVUActive()) {
        return; // Only update when VU display is active
      }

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

      // Update bargraph VU display
      bargraphMusicVU();
      
      // Update barrel with VU intensity
      //updateBarrelMusicVULEDs();
    }

  private:
    // VU State Variables
    uint8_t i_music_vu_level_smoothed = 0;                  // Envelope-smoothed VU level (0-255) for LED brightness
    bool b_music_vu_envelope_rising = false;                // true = attack phase, false = release phase
    millisDelay ms_music_vu_envelope;                       // Timing for LED envelope attack/release
};

// Define the WandVUMeter pointer globally (initialized to nullptr).
WandVUMeter* vuMeter = nullptr;

/*
 * WandVUMeter::update() - Updates VU meter with new data from the pack
 *
 * Receives raw VU level, frequency zone, and position values.
 * d[0] = raw VU (0-255)
 * d[1] = frequency zone (0-5)
 * d[2] = normalized position (0-255)
 */
void WandVUMeter::update(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos) {
  if(!isVUActive()) {
    return;
  }

  setData(i_vu, i_zone, i_pos);
}

/*
 * WandVUMeter::updateState() - Updates VU meter state machine
 *
 * Checks the current playback and device state.
 * Returns true if VU mode is currently active, false otherwise.
 */
bool WandVUMeter::updateState() {
  return isVUActive();
}
