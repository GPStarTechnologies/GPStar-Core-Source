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
  vuData.position = i_pos / 255.0f;
}

void VUMeter::updateDisplayPosition(uint32_t ms_now, uint16_t ms_attack, uint16_t ms_release) {
  uint32_t ms_elapsed = b_display_initialized ? ms_now - ms_display_update : 0;
  ms_display_update = ms_now;
  b_display_initialized = true;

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
  return i_total == 0 ? 0 : 1 + (uint8_t)(f_display_position * (i_total - 1) + 0.5f);
}

void VUMeter::update(uint8_t i_vu, uint32_t ms_now) {
  bool b_first = (vuData.ms_last_update == 0);
  float f_elapsed_sec = b_first ? 0.0f : (ms_now - vuData.ms_last_update) / 1000.0f;
  vuData.ms_last_update = ms_now;

  vuData.prev_vu = vuData.vu;
  vuData.vu = i_vu;
  vuData.db = (i_vu > 0) ? 20.0f * log10f(i_vu / f_vu_full_scale) : f_db_floor;

  if(b_first || i_vu > vuData.peak) {
    vuData.peak = i_vu;
  }
  else {
    vuData.peak = fmaxf((float)i_vu, vuData.peak - f_peak_decay_per_sec * f_elapsed_sec);
  }

  if(b_first || i_vu < vuData.floor) {
    vuData.floor = i_vu;
  }
  else {
    vuData.floor = fminf((float)i_vu, vuData.floor + f_floor_recover_per_sec * f_elapsed_sec);
  }

  vuData.peak = fmaxf(vuData.peak, vuData.floor + f_min_span);
  float f_pos = fmaxf(0.0f, fminf((i_vu - vuData.floor) / (vuData.peak - vuData.floor), 1.0f));

  if(!b_first && (float)i_vu - vuData.prev_vu > f_kick_vu_delta_threshold) {
    vuData.kick = f_kick_boost;
  }
  else {
    vuData.kick = fmaxf(0.0f, vuData.kick - f_kick_decay_per_sec * f_elapsed_sec);
  }

  vuData.position = fmaxf(0.0f, fminf(f_pos + vuData.kick, 1.0f));
  vuData.zone = (uint8_t)fminf(vuData.position * VU_ZONE_COUNT, VU_ZONE_MAX);
}
