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

#ifdef __AVR__
#include <avr/pgmspace.h>
#define VOLUME_LUT_STORAGE PROGMEM
#else
#define VOLUME_LUT_STORAGE
#endif

// Library Header
#include <AudioCore.h>

// Central device identifier (discoverable via version checks)
enum AUDIO_DEVICES AUDIO_DEVICE = AUDIO_NONE;

namespace {
  // Lookup tables to convert perceived loudness in 5% steps to amplifier gain: https://sengpielaudio.com/calculator-levelchange.htm
  constexpr int8_t i_default_volume_master_lut[21] VOLUME_LUT_STORAGE = { MINIMUM_VOLUME < -43 ? MINIMUM_VOLUME : -50, -43, -33, -27, -23, -20, -17, -15, -13, -12, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0 };
  constexpr int8_t i_boosted_volume_master_lut[21] VOLUME_LUT_STORAGE = { MINIMUM_VOLUME < -33 ? MINIMUM_VOLUME : -50, -33, -23, -17, -13, -10, -7, -5, -3, -2, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

  // Lookup tables to convert dB to %, used with boost conversions or passed/stored values.
  constexpr uint8_t i_default_volume_percentage_lut[44] VOLUME_LUT_STORAGE = { 100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50, 0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20, 0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };
  constexpr uint8_t i_pos_boosted_volume_percentage_lut[11] VOLUME_LUT_STORAGE = { 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100 };
  constexpr uint8_t i_neg_boosted_volume_percentage_lut[34] VOLUME_LUT_STORAGE = { 50, 0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20, 0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };

  template<typename T>
  T readAudioLookup(const T* table, uint8_t index) {
  #ifdef __AVR__
    T value;
    memcpy_P(&value, &table[index], sizeof(value));
    return value;
  #else
    return table[index];
  #endif
  }
}

#undef VOLUME_LUT_STORAGE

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
    return readAudioLookup(i_boosted_volume_master_lut, percentage / step_size);
  }
  else {
    // Return the non-boosted range value.
    return readAudioLookup(i_default_volume_master_lut, percentage / step_size);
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
      return readAudioLookup(i_pos_boosted_volume_percentage_lut, gain);
    }
    else if(gain < -33) {
      return 0; // Minimum is 0%.
    }
    else {
      return readAudioLookup(i_neg_boosted_volume_percentage_lut, abs(gain));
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
      return readAudioLookup(i_default_volume_percentage_lut, abs(gain));
    }
  }
}
