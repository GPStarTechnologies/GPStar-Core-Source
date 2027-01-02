/**
 *   VUMeter - Defines common structs for VU Meter feature.
 *   Provides helper methods for managing changes to properties/states.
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
#include <math.h>

// Library Header
#include <VUMeter.h>

constexpr VUColorTheme VUMeter::VU_COLOR_THEMES[];

// Start with the standard settings; callers can adjust these public fields afterward.
VUMeter::VUMeter()
  : f_vu_full_scale(100.0f),
    f_db_floor(-48.0f),
    f_peak_decay_per_sec(1.5f),
    f_floor_recover_per_sec(0.5f),
    f_min_span(10.0f),
    f_kick_vu_delta_threshold(8.0f),
    f_kick_boost(0.3f),
    f_kick_decay_per_sec(2.0f) {
}

void VUMeter::setData(uint8_t i_vu, uint8_t i_zone, uint8_t i_pos) {
  vuData.prev_vu = vuData.vu;
  vuData.vu = i_vu;
  vuData.zone = i_zone;
  // Convert the received 0-255 position to the normalized 0-1 range.
  vuData.position = i_pos / 255.0f;
}

void VUMeter::updateDisplayPosition(uint32_t ms_now, uint16_t ms_attack, uint16_t ms_release) {
  // Measure time since the previous display update, or zero on the first update.
  uint32_t ms_elapsed = b_display_initialized ? ms_now - ms_display_update : 0;
  ms_display_update = ms_now;
  b_display_initialized = true;

  // Move by the elapsed fraction of the full-range attack or release time, without passing the target.
  // A zero duration moves directly to the target.
  if(f_display_position < vuData.position) {
    float f_step = ms_attack == 0 ? 1.0f : (float)ms_elapsed / ms_attack;
    f_display_position = fminf(vuData.position, f_display_position + f_step);
  }
  else if(f_display_position > vuData.position) {
    float f_step = ms_release == 0 ? 1.0f : (float)ms_elapsed / ms_release;
    f_display_position = fmaxf(vuData.position, f_display_position - f_step);
  }
}

uint8_t VUMeter::getDisplaySegments(uint8_t i_total) const {
  // Round the normalized position across the remaining segments, keeping one lit when enabled.
  return i_total == 0 || i_vu_color_theme == VU_COLOR_THEME_DISABLED
    ? 0 : 1 + (uint8_t)(f_display_position * (i_total - 1) + 0.5f);
}

void VUMeter::update(uint8_t i_vu, uint32_t ms_now) {
  // Calculate elapsed seconds for the envelope and kick rates; the first reading has no elapsed time.
  bool b_first = (vuData.ms_last_update == 0);
  float f_elapsed_sec = b_first ? 0.0f : (ms_now - vuData.ms_last_update) / 1000.0f;
  vuData.ms_last_update = ms_now;

  vuData.prev_vu = vuData.vu;
  vuData.vu = i_vu;
  // Convert the reading to dB relative to full scale; silence uses the configured floor.
  f_vu_full_scale = fmaxf(f_vu_full_scale, 1.0f);
  vuData.db = (i_vu > 0) ? 20.0f * log10f(i_vu / f_vu_full_scale) : f_db_floor;

  // Raise the peak immediately, or decay it toward the current reading over time.
  if(b_first || i_vu > vuData.peak) {
    vuData.peak = i_vu;
  }
  else {
    vuData.peak = fmaxf((float)i_vu, vuData.peak - f_peak_decay_per_sec * f_elapsed_sec);
  }

  // Lower the floor immediately, or let it recover toward the current reading over time.
  if(b_first || i_vu < vuData.floor) {
    vuData.floor = i_vu;
  }
  else {
    vuData.floor = fminf((float)i_vu, vuData.floor + f_floor_recover_per_sec * f_elapsed_sec);
  }

  // Enforce the minimum range and normalize the reading within it; use zero if the span is not positive.
  vuData.peak = fmaxf(vuData.peak, vuData.floor + f_min_span);
  float f_span = vuData.peak - vuData.floor;
  float f_pos = f_span > 0.0f ? fmaxf(0.0f, fminf((i_vu - vuData.floor) / f_span, 1.0f)) : 0.0f;

  // Boost sudden rises, otherwise decay the previous kick toward zero.
  if(!b_first && (float)i_vu - vuData.prev_vu > f_kick_vu_delta_threshold) {
    vuData.kick = f_kick_boost;
  }
  else {
    vuData.kick = fmaxf(0.0f, vuData.kick - f_kick_decay_per_sec * f_elapsed_sec);
  }

  // Clamp the boosted position to 0-1 and map it to the available color zones.
  vuData.position = fmaxf(0.0f, fminf(f_pos + vuData.kick, 1.0f));
  vuData.zone = (uint8_t)fminf(vuData.position * VU_ZONE_COUNT, VU_ZONE_MAX);
}
