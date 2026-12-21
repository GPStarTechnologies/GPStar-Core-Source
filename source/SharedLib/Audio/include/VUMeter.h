/**
 *   VUMeter - Defines common structs for VU Meter feature.
 *   Copyright (C) 2023-2026 Michael Rajotte, Dustin Grau, Nomake Wan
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

// Standard library includes for integer type definitions
#include <stdint.h>  // Provides uint8_t, uint16_t, etc.

// Library Structs/ENUMs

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
 * VUMeter: Standard VU management class which performs calculations for intensity, color, fading, etc.
 *
 * Intended to be created as a single instance for a device project (eg. Pack, Wand, Attenuator)
 */
class VUMeter {
  public:
    VUMeter();

    // Returns whether the device's VU display should be active; made virtual to allow override by-device.
    virtual bool isVUActive() const {
      return false;
    }

    // Read-only access to the latest VU state, for the web UI and animations.
    const VUData& getData() const {
      return vuData;
    }

    // Converts the raw VU value into dB, normalized position, and colour zone.
    // The timestamp is in milliseconds.
    void update(uint8_t i_vu, uint32_t ms_now);

    // Stores received VU data without recalculating it. Position is scaled from 0-255 to 0.0-1.0.
    void setData(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos);

    // Smooths the received position using full-range attack and release times.
    void updateDisplayPosition(uint32_t ms_now, uint16_t ms_attack, uint16_t ms_release);

    float getDisplayPosition() const {
      return f_display_position;
    }

    // Maps the smoothed position to a bar with one segment lit at minimum.
    uint8_t getDisplaySegments(uint8_t i_total) const;

  protected:
    VUData vuData; // Single VU State.

  private:
    float f_display_position = 0.0f;
    uint32_t ms_display_update = 0;
    bool b_display_initialized = false;
};
