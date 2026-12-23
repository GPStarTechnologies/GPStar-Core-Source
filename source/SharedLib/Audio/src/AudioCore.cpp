/**
 *   AudioCore - Sound card abstractions for GPStar devices.
 *   Provides LED-library-independent color types and conversions.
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

// Standard library headers
#include <stdint.h>  // uint8_t, uint16_t, int16_t (portable across Arduino and desktop platforms)
#include <stdlib.h>  // abs

// Library Header
#include <AudioCore.h>

// Central device identifier (discoverable via version checks)
enum AUDIO_DEVICES AUDIO_DEVICE = AUDIO_NONE;

constexpr int8_t AudioCore::i_volume_master_lookup_table[21];
constexpr int8_t AudioCore::i_boosted_volume_master_lookup_table[21];
constexpr uint8_t AudioCore::i_volume_percentage_lookup_table[44];
constexpr uint8_t AudioCore::i_pos_boosted_volume_percentage_lookup_table[11];
constexpr uint8_t AudioCore::i_neg_boosted_volume_percentage_lookup_table[34];

// Returns the correct audio gain value for a given percentage.
int8_t AudioCore::getGainValue(uint8_t percentage, bool audioBoost) {
  // Range validation: clamp to 0-100
  if(percentage > 100) {
    percentage = 100; // Maximum is 100%.
  }

  // Round to nearest VOLUME_MULTIPLIER step (5% increments)
  uint8_t step_size = VOLUME_MULTIPLIER;
  if(percentage % step_size != 0) {
    percentage = ((percentage + step_size / 2) / step_size) * step_size;
  }

  // Ensure we don't exceed 100% after stepping
  if(percentage > 100) {
    percentage = 100; // Maximum is 100%.
  }

  // Determine if our gain range is boosted.
  if(audioBoost) {
    // Return the boosted range value.
    return i_boosted_volume_master_lookup_table[percentage / step_size];
  }
  else {
    // Return the non-boosted range value.
    return i_volume_master_lookup_table[percentage / step_size];
  }
}

// Return the percentage value for a particular dB gain
uint8_t AudioCore::getVolumePercentage(int8_t gain, bool audioBoost) {
  if(audioBoost) {
    // We are using the boosted curve so we need special handling.
    if(gain > 10) {
      return 100; // Maximum is 100%.
    }
    else if(gain > 0) {
      return i_pos_boosted_volume_percentage_lookup_table[gain];
    }
    else if(gain < -33) {
      return 0; // Minimum is 0%.
    }
    else {
      return i_neg_boosted_volume_percentage_lookup_table[abs(gain)];
    }
  }
  else {
    // Use the standard curve.
    if(gain < -43) {
      return 0; // Minimum is 0%.
    }
    else if(gain > 0) {
      return 100; // Maximum is 100%.
    }
    else {
      return i_volume_percentage_lookup_table[abs(gain)];
    }
  }
}
