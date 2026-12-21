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
constexpr uint16_t i_music_vu_timeout = 2000;               // Exit VU mode after 2 seconds of inactivity
constexpr uint16_t i_music_vu_decay_timeout = 500;          // Time to wait at 0 before returning to idle

/*
 * Class that owns all VU Meter state and display for the Neutrona Wand.
 * Manages bargraph VU display and barrel LED rendering.
 * Created once in setup() in main.cpp, and accessed through the vuMeter pointer.
 */
class VUMeter {
  public:
    // Returns true if VU display is currently active
    bool isActive() const {
      return b_music_vu_active;
    }

    // Returns the current raw VU level (0-255)
    uint8_t getLevel() const {
      return i_music_vu_level;
    }

    // Returns the frequency zone (0-5)
    uint8_t getFrequencyZone() const {
      return i_music_vu_frequency_zone;
    }

    // Returns the normalized VU position (0-255)
    uint8_t getPosition() const {
      return i_music_vu_position;
    }

    // Updates VU meter with new VU data from the pack
    // d[0] = raw VU (0-255)
    // d[1] = frequency zone (0-5)
    // d[2] = normalized position (0-255)
    void update(uint8_t i_vu, uint8_t i_zone = 0, uint8_t i_pos = 0);

    // Updates VU meter state machine (decay detection, timeout, pack/wand power detection)
    // Returns true if VU mode is currently active, false otherwise
    bool updateState();

    // Updates the bargraph and barrel LEDs based on current VU level
    void draw() {
      if(!b_music_vu_active) {
        return; // Only update when VU display is active
      }

      // Envelope smoothing: Attack (50ms) rises quickly to peaks, Release (150ms) fades smoothly
      uint8_t i_target_level = i_music_vu_level;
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
    uint8_t i_music_vu_level = 0;                           // Current raw VU level (0-255)
    uint8_t i_music_vu_frequency_zone = 0;                  // Frequency zone (0-5)
    uint8_t i_music_vu_position = 0;                        // Normalized VU position (0-255)
    uint8_t i_music_vu_level_smoothed = 0;                  // Envelope-smoothed VU level (0-255) for LED brightness
    bool b_music_vu_active = false;                         // Currently displaying music VU
    bool b_music_vu_envelope_rising = false;                // true = attack phase, false = release phase
    millisDelay ms_music_vu_timeout;                        // Timeout to exit VU mode if no new updates
    millisDelay ms_music_vu_envelope;                       // Timing for LED envelope attack/release
    millisDelay ms_music_vu_decay;                          // Timer to detect when music has fully stopped
};

// Define the VUMeter pointer globally (initialized to nullptr).
VUMeter* vuMeter = nullptr;

/*
 * VUMeter::update() - Updates VU meter with new data from the pack
 *
 * Receives raw VU level, frequency zone, and position values.
 * d[0] = raw VU (0-255)
 * d[1] = frequency zone (0-5)
 * d[2] = normalized position (0-255)
 */
void VUMeter::update(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos) {
  // On first activation, initialize the envelope timer
  if(!b_music_vu_active) {
    ms_music_vu_envelope.start(8); // Initialize envelope timer (8ms ~125Hz update rate)
  }
  
  i_music_vu_level = i_vu;
  i_music_vu_frequency_zone = i_zone;
  i_music_vu_position = i_pos;
  b_music_vu_active = true;
  
  // Reset the inactivity timeout whenever new VU data arrives
  ms_music_vu_timeout.start(i_music_vu_timeout);
}

/*
 * VUMeter::updateState() - Updates VU meter state machine
 *
 * Handles VU mode activation/deactivation, decay detection, and timeout.
 * Call this every loop iteration to manage VU display lifecycle.
 * Returns true if VU mode is currently active, false otherwise.
 */
bool VUMeter::updateState() {
  if(!b_music_vu_active) {
    return false; // VU not active
  }

  // If pack powered on OR wand activated while VU was active, exit VU mode
  if(b_pack_on || (WAND_ACTION_STATUS == ACTION_FIRING || WAND_ACTION_STATUS == ACTION_OVERHEATING)) {
    b_music_vu_active = false;
    i_music_vu_level = 0;
    i_music_vu_level_smoothed = 0;
    
    // Clear bargraph for clean transition
    if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
      ht_bargraph.clearAll();
    }
    else {
      // Clear 5-LED bargraph
      for(uint8_t i = 0; i < 5; i++) {
        digitalWriteFast(bargraphLookupTable(i), HIGH);
      }
    }
    
    return false;
  }

  // Check if music has stopped (smoothed level decayed to zero)
  if(i_music_vu_level_smoothed == 0 && i_music_vu_level == 0) {
    // VU level has decayed to 0 (music stopped), wait a moment before exiting
    if(ms_music_vu_decay.remaining() == 0) {
      ms_music_vu_decay.start(i_music_vu_decay_timeout);
    }
    
    if(ms_music_vu_decay.remaining() == 0 && ms_music_vu_timeout.remaining() > 0) {
      // Decay timeout expired and VU still at 0, exit VU mode
      b_music_vu_active = false;
      
      // Clear bargraph
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ht_bargraph.clearAll();
      }
      else {
        for(uint8_t i = 0; i < 5; i++) {
          digitalWriteFast(bargraphLookupTable(i), HIGH);
        }
      }
      
      return false;
    }
  } else if(ms_music_vu_timeout.remaining() == 0) {
    // No VU update for timeout period, exit VU mode
    b_music_vu_active = false;
    i_music_vu_level = 0;
    i_music_vu_level_smoothed = 0;
    
    // Clear bargraph
    if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
      ht_bargraph.clearAll();
    }
    else {
      for(uint8_t i = 0; i < 5; i++) {
        digitalWriteFast(bargraphLookupTable(i), HIGH);
      }
    }
    
    return false;
  } else {
    // Reset decay timer since VU is non-zero
    ms_music_vu_decay.stop();
  }

  return true; // VU mode is active
}
