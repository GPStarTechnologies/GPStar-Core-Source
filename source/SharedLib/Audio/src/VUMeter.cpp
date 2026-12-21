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

namespace {
constexpr float VU_FULL_SCALE = 100.0f;
constexpr float DB_FLOOR = -48.0f;
constexpr float PEAK_DECAY_PER_SEC = 1.5f;
constexpr float FLOOR_RECOVER_PER_SEC = 0.5f;
constexpr float MIN_SPAN = 10.0f;
constexpr float KICK_THRESHOLD = 8.0f;
constexpr float KICK_BOOST = 0.3f;
constexpr float KICK_DECAY_PER_SEC = 2.0f;
}

VUMeter::VUMeter() = default;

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
  vuData.db = (i_vu > 0) ? 20.0f * log10f(i_vu / VU_FULL_SCALE) : DB_FLOOR;

  if(b_first || i_vu > vuData.peak) {
    vuData.peak = i_vu;
  }
  else {
    vuData.peak = fmaxf((float)i_vu, vuData.peak - PEAK_DECAY_PER_SEC * f_elapsed_sec);
  }

  if(b_first || i_vu < vuData.floor) {
    vuData.floor = i_vu;
  }
  else {
    vuData.floor = fminf((float)i_vu, vuData.floor + FLOOR_RECOVER_PER_SEC * f_elapsed_sec);
  }

  vuData.peak = fmaxf(vuData.peak, vuData.floor + MIN_SPAN);
  float f_pos = fmaxf(0.0f, fminf((i_vu - vuData.floor) / (vuData.peak - vuData.floor), 1.0f));

  if(!b_first && (float)i_vu - vuData.prev_vu > KICK_THRESHOLD) {
    vuData.kick = KICK_BOOST;
  }
  else {
    vuData.kick = fmaxf(0.0f, vuData.kick - KICK_DECAY_PER_SEC * f_elapsed_sec);
  }

  vuData.position = fmaxf(0.0f, fminf(f_pos + vuData.kick, 1.0f));
  vuData.zone = (uint8_t)fminf(vuData.position * 6.0f, 5.0f);
}
