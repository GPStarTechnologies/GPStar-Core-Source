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

constexpr uint8_t VU_ZONE_COUNT = 8;
constexpr uint8_t VU_ZONE_MAX = VU_ZONE_COUNT - 1;

// Shared raw/calculated VU state; device-specific LED targets belong in the derived meter class.
struct VUData {
  uint8_t vu = 0;              // Current raw VU value from the sound card.
  uint8_t prev_vu = 0;         // Previous raw VU value, used to send only on change.
  float db = 0.0f;             // Approximate dB level relative to full scale.
  uint8_t zone = 0;            // Colour zone from 0 (softest) to VU_ZONE_MAX (loudest).
  float peak = 0.0f;           // Running peak raw VU value. Jumps up at once and decays slowly.
  float floor = 0.0f;          // Running floor raw VU value. Drops at once and recovers slowly.
  float kick = 0.0f;           // Temporary position boost after a sudden rise. Decays over time.
  float position = 0.0f;       // Normalized level from 0.0 to 1.0 within the running range, including any kick.
  uint32_t ms_last_update = 0; // Time of the last reading, used to scale decay and recovery. 0 means no reading since playback started.
};

/*
 * VUMeter: Standard VU management class for calculating intensity, approximate dB, colour
 * zones, and display position. It is the common base for device-specific meters such as the
 * Pack, Wand, and Attenuator, and is intended to be created once per device project.
 *
 * Device-specific code supplies readings; this class does not poll the audio card or set a
 * fixed sampling interval. Data enters through either of these methods:
 * - update() accepts a raw reading and timestamp, then calculates dB, peak/floor tracking,
 *   kick boost, normalized position, and zone.
 * - setData() stores a raw reading, zone, and normalized position calculated elsewhere,
 *   without recalculating dB or peak/floor tracking.
 *
 * update() tracks a peak that rises immediately and decays gradually, and a floor that drops
 * immediately and recovers upward gradually. A large sudden rise adds a temporary boost to
 * the normalized position. These are peak/floor envelopes, not running averages.
 * Display helpers smooth the position using attack/release times and map it to segments.
 * Device-specific subclasses provide activation and device-specific display integration.
 */
class VUMeter {
  public:
    // Creates the meter with its standard tuning settings.
    VUMeter();

    // Raw reading treated as 0 dB. Default: 100; one raw-reading unit is one increment in i_vu.
    // Expected range: greater than 0. Raising it lowers the calculated dB for the same raw reading.
    float f_vu_full_scale;

    // dB assigned when the raw reading is zero. Default: -48 dB; expected range: 0 dB or lower.
    // More negative values lower the reported dB for a zero reading.
    float f_db_floor;

    // Peak fall rate. Default: 1.5 raw-reading units/second; expected range: 0 or greater.
    // Higher values make the tracked peak fall faster.
    float f_peak_decay_per_sec;

    // Floor rise rate. Default: 0.5 raw-reading units/second; expected range: 0 or greater.
    // Higher values make the tracked floor rise faster.
    float f_floor_recover_per_sec;

    // Minimum peak-to-floor distance. Default: 10 raw-reading units; expected range: greater than 0.
    // When this minimum sets the peak, higher values widen the range and lower position for the same reading.
    float f_min_span;

    // Increase needed to trigger a kick. Default: 8 raw-reading units; expected range: 0 or greater.
    // Higher values require a larger jump, so kicks occur less often.
    float f_kick_vu_delta_threshold;

    // Amount added to meter position on a kick, where 0.0 is empty and 1.0 is full.
    // Default: 0.3 adds 30% of the full meter range; higher values make each kick jump larger.
    float f_kick_boost;

    // Fade rate for the temporary boost. At the default 2.0, a full-scale boost (1.0) fades to zero in 0.5 seconds.
    // The default boost (0.3) fades in about 0.15 seconds; actual updates occur when update() is called.
    // Expected range: 0 or greater. Higher values make the kick fade faster.
    float f_kick_decay_per_sec;

    // Base default is inactive. Device-specific subclasses override this to report whether their meter is active.
    virtual bool isVUActive() const {
      return false;
    }

    // Returns read-only access to the latest raw and calculated state.
    const VUData& getData() const {
      return vuData;
    }

    // Processes a new raw VU reading, updating dB, peak/floor tracking, kick boost,
    // normalized position, and colour zone.
    // i_vu is the raw reading; ms_now is the current timestamp in milliseconds for rate calculations.
    // The caller supplies time instead of this class calling millis(), keeping clock access platform-specific
    // and allowing tests to use controlled timestamps.
    void update(uint8_t i_vu, uint32_t ms_now);

    // Stores a raw reading and externally-calculated zone/position without recalculating dB or peak/floor state.
    // i_vu is the raw reading, i_zone is the supplied zone, and i_pos (0-255) is scaled to 0.0-1.0.
    void setData(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos);

    // Smooths the displayed position toward the latest position using attack/release durations in milliseconds.
    // ms_now is the current timestamp; ms_attack controls rising motion and ms_release controls falling motion.
    void updateDisplayPosition(uint32_t ms_now, uint16_t ms_attack, uint16_t ms_release);

    // Returns the smoothed display position in the normalized 0.0-1.0 range.
    float getDisplayPosition() const {
      return f_display_position;
    }

    // Maps the smoothed position to i_total bar segments; returns zero if there are no segments.
    // For a non-empty bar, at least one segment is selected.
    uint8_t getDisplaySegments(uint8_t i_total) const;

  protected:
    VUData vuData; // Latest raw and calculated state, available to device-specific subclasses.

  private:
    float f_display_position = 0.0f; // Smoothed position currently shown by the display (0.0-1.0).
    uint32_t ms_display_update = 0; // Timestamp of the previous display-smoothing update.
    bool b_display_initialized = false; // Whether display smoothing has received its first update.
};
