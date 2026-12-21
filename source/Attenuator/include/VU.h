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

// Forward Declarations
void bargraphClear();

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
constexpr uint16_t i_music_vu_timeout = 2000;               // Exit VU mode after 2 seconds of inactivity
constexpr uint16_t i_music_vu_decay_timeout = 500;          // Time to wait at 0 before returning to idle

/*
 * Class that owns all VU Meter state and display for the Attenuator.
 * Manages bargraph VU display and upper/lower LED color gradients.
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

    // Updates the upper/lower LED colors based on current VU level with named colors
    void draw() {
      if(!b_music_vu_active) {
        return; // Only update when VU display is active
      }

      auto& mgr = LightingManager::getInstance();
      uint8_t led_upper = mgr.getMappedIndex(UPPER_LED);
      uint8_t led_lower = mgr.getMappedIndex(LOWER_LED);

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
 * Receives raw VU level and starts/resets the inactivity timeout.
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

  // If pack or wand powered on while VU was active, exit VU mode and return to idle pattern
  if(b_pack_on || b_wand_on) {
    b_music_vu_active = false;
    i_music_vu_level = 0;
    i_music_vu_level_smoothed = 0;
    BARGRAPH_PATTERN = BG_POWER_RAMP;
    bargraphClear();
    
    // Turn off VU LEDs
    auto& mgr = LightingManager::getInstance();
    mgr.setPixelColor(mgr.getMappedIndex(UPPER_LED), C_BLACK);
    mgr.setPixelColor(mgr.getMappedIndex(LOWER_LED), C_BLACK);
    
    return false;
  }

  // Check if music has stopped (smoothed level decayed to zero)
  if(i_music_vu_level_smoothed == 0) {
    // VU level has decayed to 0 (music stopped or ended)
    if(ms_music_vu_decay.remaining() == 0) {
      // Start decay timer once smoothed level reaches 0
      ms_music_vu_decay.start(i_music_vu_decay_timeout);
    }
    
    if(ms_music_vu_decay.remaining() == 0 && i_music_vu_level == 0) {
      // Decay timeout expired and no new VU data received, return to idle
      b_music_vu_active = false;
      BARGRAPH_PATTERN = BG_POWER_RAMP;
      bargraphClear();
      
      // Turn off VU LEDs
      auto& mgr = LightingManager::getInstance();
      mgr.setPixelColor(mgr.getMappedIndex(UPPER_LED), C_BLACK);
      mgr.setPixelColor(mgr.getMappedIndex(LOWER_LED), C_BLACK);
      
      return false;
    }
  } else if(ms_music_vu_timeout.remaining() == 0) {
    // No VU update for timeout period, return to idle pattern
    b_music_vu_active = false;
    i_music_vu_level = 0;
    i_music_vu_level_smoothed = 0;
    BARGRAPH_PATTERN = BG_POWER_RAMP;
    bargraphClear();
    
    // Turn off VU LEDs
    auto& mgr = LightingManager::getInstance();
    mgr.setPixelColor(mgr.getMappedIndex(UPPER_LED), C_BLACK);
    mgr.setPixelColor(mgr.getMappedIndex(LOWER_LED), C_BLACK);
    
    return false;
  } else {
    // VU is active and level is non-zero, reset decay timer
    ms_music_vu_decay.stop();
  }

  return true; // VU mode is active
}
