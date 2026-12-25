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

#pragma once

#include <stdint.h>

/*
 * Minimum volume that the audio device can achieve.
 * Values must be from 0 to -70. 0 = the loudest and -70 = the quietest (no audible sound).
 * Volume changes are based on percentages which are converted to the appropriate decibel value.
 * Using the default of -60dB, the device will be nearly silent at 0% volume, but not off.
 */
constexpr int8_t MINIMUM_VOLUME = -60;

/*
 * Percentage increments of main volume change.
 * This directly alters the lookup tables and so must NOT be modified!
 */
constexpr uint8_t VOLUME_MULTIPLIER = 5;

/*
 * Audio Devices
 */
enum AUDIO_DEVICES { AUDIO_NONE, AUDIO_GPSTAR, AUDIO_GPSTAR_ADV, AUDIO_WAV_TRIGGER };
extern enum AUDIO_DEVICES AUDIO_DEVICE;

/*
 * Music Playback Detection States
 */
enum MUSIC_STATE {
  MUSIC_STATE_IDLE,     // No music playing
  MUSIC_STATE_PLAYING,  // Actively playing, send status request
  MUSIC_STATE_CHECKING, // Waiting for serial response, then check status
  MUSIC_STATE_WAITING   // Track ended, wait for device to settle, then start next track
};

/*
 * Core Audio Functionality Class
 */
class AudioCore {
  public:
    static int8_t getGainValue(uint8_t percentage, bool audioBoost = false);
    static uint8_t getVolumePercentage(int8_t gain, bool audioBoost = false);
};
