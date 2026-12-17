/**
 *   GPStar Proton Pack - Ghostbusters Proton Pack & Neutrona Wand.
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

#include <ShuffleMusic.h>

/**
 ***** IMPORTANT *****
 * If using a WAV Trigger, please make sure you are running the custom GPStar version firmware version 1.40 or higher.
 * Information on how to update your WAV Trigger devices can be found on the GPStar github repository.
 * https://github.com/GPStarTechnologies/GPStar-Core-Source/blob/main/docs/WAVTRIGGER.md
 */
#include <GPStarAudio.h>
gpstarAudio audio;

// --- AudioSerial definition for ESP32 ---
// The ESP32 macro is automatically defined by the Arduino/PlatformIO toolchain
// when compiling for ESP32-based boards. No need to define it manually.
// HardwareSerial is provided by the ESP32 Arduino core and allows creation of
// additional UART serial ports. See: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/serial.html
#ifdef ESP32
  #ifndef AUDIO_RX_PIN
    #define AUDIO_RX_PIN 15
  #endif
  #ifndef AUDIO_TX_PIN
    #define AUDIO_TX_PIN 16
  #endif
  // Create a HardwareSerial instance for AudioSerial set to UART2.
  HardwareSerial AudioSerial(2);
#else
  // On Mega 2560, alias AudioSerial to Serial3 instead.
  #define AudioSerial Serial3
#endif

/*
 * Audio Devices
 */
enum AUDIO_DEVICES { AUDIO_NONE, AUDIO_GPSTAR, AUDIO_GPSTAR_ADV, AUDIO_WAV_TRIGGER };
enum AUDIO_DEVICES AUDIO_DEVICE;

/*
 * Audio Variables
 */
// This is here to make damn sure we are dealing with 5% increments. If we aren't, these arrays are invalid and must be remade by hand!
static_assert(VOLUME_MULTIPLIER == 5, "WARNING: Only a VOLUME_MULTIPLIER of 5 is supported! To support other increments, the gain LUTs must be rewritten!");

// Lookup tables to convert perceived loudness in 5% steps to amplifier gain. https://sengpielaudio.com/calculator-levelchange.htm
const int8_t i_volume_master_lookup_table[21] PROGMEM = { MINIMUM_VOLUME < -43 ? MINIMUM_VOLUME : -50, -43, -33, -27, -23, -20, -17, -15, -13, -12, -10, -9, -8, -7, -6, -5, -4, -3, -2, -1, 0 };
const int8_t i_boosted_volume_master_lookup_table[21] PROGMEM = { MINIMUM_VOLUME < -33 ? MINIMUM_VOLUME : -50, -33, -23, -17, -13, -10, -7, -5, -3, -2, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

// Lookup tables to convert dB to %.
const uint8_t i_volume_percentage_lookup_table[44] PROGMEM = { 100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50, 0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20, 0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };
const uint8_t i_pos_boosted_volume_percentage_lookup_table[11] PROGMEM = { 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100 };
const uint8_t i_neg_boosted_volume_percentage_lookup_table[34] PROGMEM = { 50, 0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20, 0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };

uint16_t i_max_track_count = 4096; // Contains the maximum allowable tracks on a microSD card.
int16_t i_music_track_count = 0; // Contains the total number of detected music tracks on the SD card.
uint16_t i_current_music_track = 0; // Sets the ID number for the music track to be played.
uint16_t i_audio_version = 0; // Contains the firmware version for GPStar Audio (if applicable).
const uint16_t i_music_track_start = 500; // Music tracks start on file named 500_ and higher.
const int8_t i_volume_abs_min = -70; // System (absolute) minimum volume possible.
int8_t i_volume_abs_max = 0; // System (absolute) maximum volume possible. 0 dB for WAV Trigger, +10 dB for GPStar Audio.
const int8_t i_track_volume_abs_max = 0; // Maximum gain for effects/music is 0 dB (unity gain).
const uint8_t i_firing_idle_level = 5; // This adjusts the volume of certain Afterlife / Frozen Empire sounds while the Neutrona Wand is firing.
const uint8_t i_wand_idle_level = 20; // This adjusts the volume of certain Afterlife / Frozen Empire Neutrona Wand idle sounds that the Proton pack can play.
const uint8_t i_brass_idle_level = 40; // This adjusts the volume of certain Afterlife / Frozen Empire Neutrona Wand idle sounds when in Brass Pack mode.
const uint8_t i_slime_bootup_level = 30; // This adjusts the volume of certain Afterlife / Frozen Empire startup sounds when in slime mode.
const uint8_t i_slime_idle_level = 40; // This adjusts the volume of certain Afterlife / Frozen Empire idle sounds when in slime mode.
bool b_playing_music = false; // Sets whether a music track is currently playing or not.
bool b_music_paused = false; // Sets whether a music track is currently paused or not.
bool b_repeat_track = false; // Sets whether to repeat one music track or loop through all music tracks.
bool b_shuffle_tracks = false; // Sets whether to shuffle all music tracks or not.
bool b_preload_tracks = false; // Sets whether to add a 50ms delay before playing any file to allow slower SD cards more time to fill the buffer.
bool b_audio_boost = false; // Sets whether or not to use the +10dB boosted audio range or not.
bool b_microsd_outdated = false; // Sets whether the microSD card sound effect contents are out of date for the current firmware version.
bool b_microsd_corrupt = false; // Sets whether the microSD card appears to be corrupt.
String s_track_listing = ""; // Utilized only for the web UI to display the music track listing.
const char* c_song_title = ""; // Music track title, supported only on GPStar Audio v112+
#ifdef ESP32
char c_song_title_buf[GP_TRACK_TITLE_MAX + 1] = ""; // Local copy of the title, since the library buffer is reset on each request.
bool b_song_title_pending = false; // Sets whether a title request is awaiting its reply from GPStar Audio.
#endif

#ifndef VERSION_STRING_LEN
// Necessary for newer GPStar Audio library.
#define VERSION_STRING_LEN 21
#endif

/*
 * Music Control/Checking
 */
StatelessShuffle shuffleSystem;
uint16_t i_current_shuffle_index = 0;
uint16_t i_first_shuffle_index = 0;
uint16_t i_last_shuffle_index = 0;

/**
 * Music Playback Detection States
 */
enum MUSIC_STATE {
  MUSIC_STATE_IDLE,     // No music playing
  MUSIC_STATE_PLAYING,  // Actively playing, send status request
  MUSIC_STATE_CHECKING, // Waiting for serial response, then check status
  MUSIC_STATE_WAITING   // Track ended, wait for device to settle, then start next track
};

/*
 * Volume percentage values (0 to 100)
 */
uint8_t i_volume_master_percentage = STARTUP_VOLUME; // Master overall volume.
uint8_t i_volume_effects_percentage = STARTUP_VOLUME_EFFECTS; // Sound effects.
uint8_t i_volume_music_percentage = STARTUP_VOLUME_MUSIC; // Music volume.

/*
 * General Volume
 * MINIMUM_VOLUME = Quietest, i_volume_abs_max = Loudest
 *
 * Note that these are set up properly in setupAudioDevice() below.
 */
int8_t i_volume_master = i_volume_abs_min; // Master overall volume.
int8_t i_volume_master_eeprom = i_volume_master; // Master overall volume that is saved into the eeprom menu and loaded during bootup.
int8_t i_volume_revert = i_volume_master; // Used to restore volume level from a muted state.
int8_t i_volume_effects = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_effects_percentage / 100); // Sound effects.
int8_t i_volume_music = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_music_percentage / 100); // Music volume.

/*
 * Function Prototypes
 */
void playEffect(uint16_t i_track_id, bool b_track_loop = false, int8_t i_track_volume = i_volume_effects, bool b_fade_in = false, uint16_t i_fade_time = 0, bool b_lock = true);
void stopEffect(uint16_t i_track_id);
void stopEffectLoop(uint16_t i_track_id);
void playTransitionEffect(uint16_t i_track_id, uint16_t i_track_id2, bool b_track2_loop = false, uint16_t i_track2_offset = 0, int8_t i_track_volume = i_volume_effects, bool b_fade_in = false, uint16_t i_fade_time = 0, bool b_lock = true);
void playRapidEffect(uint16_t i_track_id, uint16_t i_cycle_rate, int8_t i_track_volume = i_volume_effects);
void rapidEffectDelay(uint16_t i_track_id, uint16_t i_cycle_rate);
void adjustGainEffect(uint16_t i_track_id, int8_t i_track_volume = i_volume_effects, bool b_fade = false, uint16_t i_fade_time = 0);
void fadeoutEffect(uint16_t i_track_id, uint16_t i_fade_time = 50);
int8_t getGainValue(uint8_t percentage);
void updateMasterVolume(bool startup = false);
uint8_t getVolumePercentage(int8_t gain);
bool setMasterVolumePercentage(uint8_t percentage);
void toggleMute(bool enable);
void toggleAudioBoost(bool enable);
void toggleMusicLoop(bool enable);
void toggleMusicShuffle(bool enable);

/*
 * Audio playback functions.
 */

// Play a sound effect using certain defaults.
void playEffect(uint16_t i_track_id, bool b_track_loop, int8_t i_track_volume, bool b_fade_in, uint16_t i_fade_time, bool b_lock) {
  if(i_track_volume < i_volume_abs_min) {
    i_track_volume = i_volume_abs_min;
  }

  if(i_track_volume > i_track_volume_abs_max) {
    i_track_volume = i_track_volume_abs_max;
  }

  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
      if(b_fade_in) {
        audio.trackGain(i_track_id, i_volume_abs_min);
        audio.trackPlayPoly(i_track_id, b_lock);
        audio.trackFade(i_track_id, i_track_volume, i_fade_time);
      }
      else {
        audio.trackGain(i_track_id, i_track_volume);
        audio.trackPlayPoly(i_track_id, b_lock);
      }

      if(b_track_loop) {
        audio.trackLoop(i_track_id, true);
      }
      else {
        audio.trackLoop(i_track_id, false);
      }
    break;

    case AUDIO_GPSTAR_ADV:
      if(b_fade_in) {
        audio.trackGain(i_track_id, i_volume_abs_min);
        audio.trackPlayPoly(i_track_id, b_lock, b_preload_tracks ? 50 : 0);
        audio.trackFade(i_track_id, i_track_volume, i_fade_time);
      }
      else {
        audio.trackGain(i_track_id, i_track_volume);
        audio.trackPlayPoly(i_track_id, b_lock, b_preload_tracks ? 50 : 0);
      }

      if(b_track_loop) {
        audio.trackLoop(i_track_id, true);
      }
      else {
        audio.trackLoop(i_track_id, false);
      }
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }
}

void stopEffect(uint16_t i_track_id) {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      audio.trackStop(i_track_id);
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }
}

// Tell a looping track to stop looping and finish playing the current iteration.
void stopEffectLoop(uint16_t i_track_id) {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      audio.trackLoop(i_track_id, false);
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }
}

// Play a sound effect that plays a second sound effect once complete.
void playTransitionEffect(uint16_t i_track_id, uint16_t i_track_id2, bool b_track2_loop, uint16_t i_track2_offset, int8_t i_track_volume, bool b_fade_in, uint16_t i_fade_time, bool b_lock) {
  if(i_track_volume < i_volume_abs_min) {
    i_track_volume = i_volume_abs_min;
  }

  if(i_track_volume > i_track_volume_abs_max) {
    i_track_volume = i_track_volume_abs_max;
  }

  switch(AUDIO_DEVICE) {
    case AUDIO_GPSTAR_ADV:
      if(b_fade_in) {
        audio.trackGain(i_track_id, i_volume_abs_min);
        audio.trackGain(i_track_id2, i_track_volume);
        audio.trackPlayPoly(i_track_id, b_lock, b_preload_tracks ? 50 : 0, i_track_id2, b_track2_loop, i_track2_offset);
        audio.trackFade(i_track_id, i_track_volume, i_fade_time);
      }
      else {
        audio.trackGain(i_track_id, i_track_volume);
        audio.trackGain(i_track_id2, i_track_volume);
        audio.trackPlayPoly(i_track_id, b_lock, b_preload_tracks ? 50 : 0, i_track_id2, b_track2_loop, i_track2_offset);
      }
    break;

    default:
      // No valid audio device connected.
    break;
  }
}

// Play a sound effect rapid-fire using two channels for polyphony.
void playRapidEffect(uint16_t i_track_id, uint16_t i_cycle_rate, int8_t i_track_volume) {
  if(i_track_volume < i_volume_abs_min) {
    i_track_volume = i_volume_abs_min;
  }

  if(i_track_volume > i_track_volume_abs_max) {
    i_track_volume = i_track_volume_abs_max;
  }

  switch(AUDIO_DEVICE) {
    case AUDIO_GPSTAR_ADV:
      if(i_audio_version >= 109) {
        // This feature is only supported by GPStar Audio v1.09 or later.
        audio.trackGain(i_track_id, i_track_volume);
        audio.trackRapidPlay(i_track_id, i_cycle_rate);
      }
    break;

    default:
      // No valid audio device connected.
    break;
  }
}

// Update the delay that the current rapid-fire track is using.
void rapidEffectDelay(uint16_t i_track_id, uint16_t i_cycle_rate) {
  switch(AUDIO_DEVICE) {
    case AUDIO_GPSTAR_ADV:
      if(i_audio_version >= 109) {
        // This feature is only supported by GPStar Audio v1.09 or later.
        audio.trackRapidDelay(i_track_id, i_cycle_rate);
      }
    break;

    default:
      // No valid audio device connected.
    break;
  }
}

// Play a music track using certain defaults.
void playMusic() {
  if(i_music_track_count > 0 && i_current_music_track >= i_music_track_start) {
    b_playing_music = true;

    switch(AUDIO_DEVICE) {
      case AUDIO_WAV_TRIGGER:
      case AUDIO_GPSTAR:
        // Loop the music track.
        if(b_repeat_track) {
          audio.trackLoop(i_current_music_track, true);
        }
        else {
          audio.trackLoop(i_current_music_track, false);
        }

        audio.trackGain(i_current_music_track, i_volume_music);
        audio.trackPlayPoly(i_current_music_track, true);

        audio.resetTrackCounter();
      break;

      case AUDIO_GPSTAR_ADV:
        // Loop the music track.
        if(b_repeat_track) {
          audio.trackLoop(i_current_music_track, true);
        }
        else {
          audio.trackLoop(i_current_music_track, false);
        }

        audio.trackGain(i_current_music_track, i_volume_music);
        audio.trackPlayPoly(i_current_music_track, true, b_preload_tracks ? 50 : 0);

        audio.resetTrackCounter();

      #ifdef ESP32
        if(i_audio_version >= 112) {
          // Enable tracking of VU levels as of the V112 firmware.
          audio.setTrackVu(i_current_music_track, true);
        }

        // Request the current track title when playing starts.
        b_song_title_pending = true;
        audio.requestTrackTitle(i_current_music_track);
      #endif
      break;

      case AUDIO_NONE:
      default:
        // Nothing.
      break;
    }

    // Tell connected wand that music playback has started.
    wandSerialSend(A_MUSIC_STATUS, b_playing_music ? 2 : 1);

    // Tell connected serial device music playback has started.
    attenuatorSerialSend(A_MUSIC_IS_PLAYING, i_current_music_track);
  }
}

void stopMusic() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      if(i_music_track_count > 0 && i_current_music_track >= i_music_track_start) {
        audio.trackStop(i_current_music_track);
      }
    break;

    case AUDIO_NONE:
    default:
      // Nothing.
    break;
  }

  b_music_paused = false;
  b_playing_music = false;

  // Tell connected wand that music playback has started.
  wandSerialSend(A_MUSIC_STATUS, b_playing_music ? 2 : 1);

  // Tell connected serial device music playback has stopped.
  attenuatorSerialSend(A_MUSIC_IS_NOT_PLAYING, i_current_music_track);
}

void pauseMusic() {
  if(b_playing_music && !b_music_paused) {
    // Pause music playback on the Proton Pack
    switch(AUDIO_DEVICE) {
      case AUDIO_WAV_TRIGGER:
      case AUDIO_GPSTAR:
      case AUDIO_GPSTAR_ADV:
        if(AUDIO_DEVICE != AUDIO_WAV_TRIGGER && i_audio_version < 106) {
          // GPStar Audio firmwares before v1.06 have a pause bug workaround.
          if(i_volume_music_percentage < 100) {
            audio.trackGain(i_current_music_track, 0);
          }

          audio.trackPause(i_current_music_track);

          if(i_volume_music_percentage < 100) {
            delay(15);
            audio.trackGain(i_current_music_track, i_volume_music);
          }
        }
        else {
          audio.trackPause(i_current_music_track);
        }
      break;

      case AUDIO_NONE:
      default:
        // Nothing.
      break;
    }

    b_music_paused = true;

    // Tell connected wand that music playback is paused.
    wandSerialSend(A_MUSIC_STATUS, b_music_paused ? 4 : 3);

    // Tell connected devices music playback is paused.
    attenuatorSerialSend(A_MUSIC_IS_PAUSED);
  }
}

void resumeMusic() {
  if(b_music_paused) {
    // Resume music playback on the Proton Pack
    switch(AUDIO_DEVICE) {
      case AUDIO_WAV_TRIGGER:
      case AUDIO_GPSTAR:
      case AUDIO_GPSTAR_ADV:
        audio.resetTrackCounter();
        audio.trackResume(i_current_music_track);
      break;

      case AUDIO_NONE:
      default:
        // Nothing.
      break;
    }

    b_music_paused = false;

    // Tell connected wand that music playback is paused.
    wandSerialSend(A_MUSIC_STATUS, b_music_paused ? 4 : 3);

    // Tell connected devices music playback has resumed.
    attenuatorSerialSend(A_MUSIC_IS_NOT_PAUSED);
  }
}

void musicNextTrack(boolean b_advance = b_playing_music) {
  int16_t i_temp_track = i_current_music_track; // Used for music navigation.

  if(b_shuffle_tracks) {
    // Reset the shuffle index just in case the user manually selected a track before this.
    i_current_shuffle_index = shuffleSystem.ShuffledIndexToIndex(i_temp_track - i_music_track_start);

    if(i_current_shuffle_index == i_last_shuffle_index) {
      // If we reached the end of the shuffle, restart the shuffle.
      i_current_shuffle_index = 0;
    }
    else {
      // Advance the shuffle index.
      i_current_shuffle_index++;
    }

    // Get the shuffled track number.
    i_temp_track = shuffleSystem.IndexToShuffledIndex(i_current_shuffle_index);

    while(i_temp_track >= i_music_track_count) {
      // Shuffle could include invalid values, so skip forward until we have a valid value.
      i_current_shuffle_index++;
      i_temp_track = shuffleSystem.IndexToShuffledIndex(i_current_shuffle_index);
    }

    // Finally, convert to a proper track number.
    i_temp_track = i_temp_track + i_music_track_start;
  }
  else {
    // Determine the next track.
    if(i_current_music_track + 1 > i_music_track_start + i_music_track_count - 1) {
      // Start at the first track if already on the last.
      i_temp_track = i_music_track_start;
    }
    else {
      i_temp_track++;
    }
  }

  // Switch to the next track.
  if(b_advance) {
    // Stops music using the current track number as the identifier.
    stopMusic();

    i_current_music_track = i_temp_track; // Change only AFTER stopping music playback.
    c_song_title = "";

    // Play the appropriate track on pack and wand, and notify the Attenuator.
    playMusic();
  }
  else {
    // Set the new track.
    i_current_music_track = i_temp_track;
    c_song_title = "";

    attenuatorSerialSend(A_MUSIC_IS_NOT_PLAYING, i_current_music_track); // Updates the music track on the attenuator.
  }
}

void musicPrevTrack() {
  int16_t i_temp_track = i_current_music_track; // Used for music navigation.

  if(b_shuffle_tracks) {
    // Reset the shuffle index just in case the user manually selected a track before this.
    i_current_shuffle_index = shuffleSystem.ShuffledIndexToIndex(i_temp_track - i_music_track_start);

    if(i_current_shuffle_index == i_first_shuffle_index) {
      // If we reached the end of the shuffle, restart the shuffle.
      i_current_shuffle_index = i_last_shuffle_index;
    }
    else {
      // Rewind the shuffle index.
      i_current_shuffle_index--;
    }

    // Get the shuffled track number.
    i_temp_track = shuffleSystem.IndexToShuffledIndex(i_current_shuffle_index);

    while(i_temp_track >= i_music_track_count) {
      // Shuffle could include invalid values, so skip backward until we have a valid value.
      i_current_shuffle_index--;
      i_temp_track = shuffleSystem.IndexToShuffledIndex(i_current_shuffle_index);
    }

    // Finally, convert to a proper track number.
    i_temp_track = i_temp_track + i_music_track_start;
  }
  else {
    // Determine the previous track.
    if(i_current_music_track - 1 < i_music_track_start) {
      // Start at the last track if already on the first.
      i_temp_track = i_music_track_start + (i_music_track_count - 1);
    }
    else {
      i_temp_track--;
    }
  }

  // Switch to the previous track.
  if(b_playing_music) {
    // Stops music using the current track number as the identifier.
    stopMusic();

    i_current_music_track = i_temp_track; // Change only AFTER stopping music playback.
    c_song_title = "";

    // Play the appropriate track on pack and wand, and notify the Attenuator.
    playMusic();
  }
  else {
    // Set the new track.
    i_current_music_track = i_temp_track;
    c_song_title = "";

    attenuatorSerialSend(A_MUSIC_IS_NOT_PLAYING, i_current_music_track); // Updates the music track on the attenuator.
  }
}

// Adjust the gain of a single track.
void adjustGainEffect(uint16_t i_track_id, int8_t i_track_volume, bool b_fade, uint16_t i_fade_time) {
  if(i_track_volume < i_volume_abs_min) {
    i_track_volume = i_volume_abs_min;
  }

  if(i_track_volume > i_track_volume_abs_max) {
    i_track_volume = i_track_volume_abs_max;
  }

  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      if(b_fade) {
        audio.trackFade(i_track_id, i_track_volume, i_fade_time);
      }
      else {
        audio.trackGain(i_track_id, i_track_volume);
      }
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }
}

// Fades out a single track.
void fadeoutEffect(uint16_t i_track_id, uint16_t i_fade_time) {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      audio.trackFade(i_track_id, i_volume_abs_min, i_fade_time, true);
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }
}

// Returns the correct audio gain value for a given percentage.
int8_t getGainValue(uint8_t percentage) {
  // Range validation: clamp to 0-100
  if(percentage > 100) {
    percentage = 100;
  }

  // Round to nearest VOLUME_MULTIPLIER step (5% increments)
  uint8_t step_size = VOLUME_MULTIPLIER;
  if(percentage % step_size != 0) {
    percentage = ((percentage + step_size / 2) / step_size) * step_size;
  }

  // Ensure we don't exceed 100% after stepping
  if(percentage > 100) {
    percentage = 100;
  }

  // Determine if our gain range is boosted.
  if(b_audio_boost) {
    // Return the boosted range value.
    return PROGMEM_READI8(i_boosted_volume_master_lookup_table[percentage / step_size]);
  }
  else {
    // Return the non-boosted range value.
    return PROGMEM_READI8(i_volume_master_lookup_table[percentage / step_size]);
  }
}

void updateMasterVolume(bool startup) {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      audio.masterGain(i_volume_master);
    break;

    case AUDIO_NONE:
    default:
      // Nothing.
    break;
  }

  if(!startup) {
    i_volume_master_percentage = getVolumePercentage(i_volume_master); // Sync percentage

    // If this isn't being called at boot, provide audio feedback and report the change.
    if(PACK_STATE != MODE_ON && !b_pack_shutting_down && !(b_playing_music && !b_music_paused)) {
      if(i_volume_master_percentage == 50) {
        // Provide a distinct sound when set to 50%.
        stopEffect(S_BEEPS);
        playEffect(S_BEEPS, false, 0, false, 0, false);
      }
      else {
        // Provide feedback when the Proton Pack is not running.
        stopEffect(S_BEEPS_ALT);
        playEffect(S_BEEPS_ALT, false, 0, false, 0, false);
      }
    }

    attenuatorSerialSend(A_VOLUME_SYNC); // Tell the connected device about this change.
  }
}

void increaseVolumeEEPROM() {
  if(i_volume_master_eeprom == i_volume_abs_max) {
    // Cannot go any higher.
  }
  else {
    if(i_volume_master_percentage + VOLUME_MULTIPLIER > 100) {
      i_volume_master_percentage = 100;
    }
    else {
      i_volume_master_percentage += VOLUME_MULTIPLIER;
    }

    i_volume_master_eeprom = getGainValue(i_volume_master_percentage);
    i_volume_master = i_volume_master_eeprom;
    i_volume_revert = i_volume_master_eeprom;

    updateMasterVolume();
  }
}

void decreaseVolumeEEPROM() {
  if(i_volume_master_eeprom == MINIMUM_VOLUME) {
    // Cannot go any lower.
  }
  else {
    if(i_volume_master_percentage - VOLUME_MULTIPLIER < 0) {
      i_volume_master_percentage = 0;
    }
    else {
      i_volume_master_percentage -= VOLUME_MULTIPLIER;
    }

    i_volume_master_eeprom = getGainValue(i_volume_master_percentage);
    i_volume_master = i_volume_master_eeprom;
    i_volume_revert = i_volume_master_eeprom;

    updateMasterVolume();
  }
}

void increaseVolume() {
  if(i_volume_master == i_volume_abs_max) {
    // Cannot go any higher.
  }
  else {
    if(i_volume_master_percentage + VOLUME_MULTIPLIER > 100) {
      i_volume_master_percentage = 100;
    }
    else {
      i_volume_master_percentage += VOLUME_MULTIPLIER;
    }

    i_volume_master = getGainValue(i_volume_master_percentage);
    i_volume_revert = i_volume_master;

    updateMasterVolume();
  }
}

void decreaseVolume() {
  if(i_volume_master == MINIMUM_VOLUME) {
    // Cannot go any lower.
  }
  else {
    if(i_volume_master_percentage - VOLUME_MULTIPLIER < 0) {
      i_volume_master_percentage = 0;
    }
    else {
      i_volume_master_percentage -= VOLUME_MULTIPLIER;
    }

    i_volume_master = getGainValue(i_volume_master_percentage);
    i_volume_revert = i_volume_master;

    updateMasterVolume();
  }
}

// Return the percentage value for a particular dB gain
uint8_t getVolumePercentage(int8_t gain) {
  if(b_audio_boost) {
    // We are using the boosted curve so we need special handling.
    if(gain > 0) {
      return PROGMEM_READU8(i_pos_boosted_volume_percentage_lookup_table[gain]);
    }
    else if(gain < -33) {
      // Minimum is 0%.
      return 0;
    }
    else {
      return PROGMEM_READU8(i_neg_boosted_volume_percentage_lookup_table[abs(gain)]);
    }
  }
  else {
    // Use the standard curve.
    if(gain < -43) {
      // Minimum is 0%.
      return 0;
    }
    else if(gain > 0) {
      // Maximum is 100%.
      return 100;
    }
    else {
      return PROGMEM_READU8(i_volume_percentage_lookup_table[abs(gain)]);
    }
  }
}

// Set master volume to a specific percentage with range checking and stepping
bool setMasterVolumePercentage(uint8_t percentage) {
  // Range validation: clamp to 0-100
  if(percentage > 100) {
    percentage = 100;
  }

  // Round to nearest VOLUME_MULTIPLIER step (5% increments)
  if(percentage % VOLUME_MULTIPLIER != 0) {
    uint8_t step_size = VOLUME_MULTIPLIER;
    percentage = ((percentage + step_size / 2) / step_size) * step_size;
  }

  // Ensure we don't exceed 100% after stepping
  if(percentage > 100) {
    percentage = 100;
  }

  // Update percentage value
  i_volume_master_percentage = percentage;

  // Convert to decibel value using lookup table
  i_volume_master = getGainValue(percentage);

  // Check against system min/max bounds
  if(i_volume_master > i_volume_abs_max) {
    i_volume_master = i_volume_abs_max;
    i_volume_master_percentage = 100;
  }
  else if(i_volume_master < MINIMUM_VOLUME) {
    i_volume_master = MINIMUM_VOLUME;
    i_volume_master_percentage = 0;
  }

  // Update revert volume for mute functionality
  i_volume_revert = i_volume_master;

  // Apply the change to audio system
  updateMasterVolume();

  return true;
}

void toggleMute(bool enable) {
  if(i_volume_master == i_volume_abs_min) {
    if(!enable) {
      i_volume_master = i_volume_revert;

      updateMasterVolume();
    }
  }
  else {
    if(enable) {
      i_volume_revert = i_volume_master;
      i_volume_master = i_volume_abs_min;
      i_volume_master_percentage = 0; // Sync percentage when muting

      updateMasterVolume(true); // set to true to stop sound playback
    }
  }
}

// Toggles doubling the volume output on or off.
void toggleAudioBoost(bool enable) {
  // Set the flag.
  b_audio_boost = enable;

  // If enabled, max gain is +10dB, otherwise unity gain.
  i_volume_abs_max = b_audio_boost ? 10 : 0;

  // If current volume percentage is greater than 50%, force to 50%.
  if(enable && i_volume_master_percentage > 50) {
    i_volume_master_percentage = 50;
  }

  // Finally, reset our current volume to the new paradigm.
  i_volume_master = getGainValue(i_volume_master_percentage);
  i_volume_revert = i_volume_master;
  updateMasterVolume(true); // set to true to stop sound playback
}

void updateEffectsVolume() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      // Only effects that are long or looped require adjustment.
      audio.trackGain(S_BEEP_8, i_volume_effects);
      audio.trackGain(S_WAND_BOOTUP, i_volume_effects);
      audio.trackGain(S_PACK_RIBBON_ALARM_1, i_volume_effects);
      audio.trackGain(S_ALARM_LOOP, i_volume_effects);
      audio.trackGain(S_RIBBON_CABLE_START, i_volume_effects);
      audio.trackGain(S_STEAM_LOOP, i_volume_effects);
      audio.trackGain(S_SHUTDOWN, i_volume_effects);

      if(b_wand_mash_lockout) {
        if(gpstarPack.getSystemTheme() == SYSTEM_FROZEN_EMPIRE) {
          audio.trackGain(S_STASIS_IDLE_LOOP, i_volume_effects);
        }
        else {
          audio.trackGain(S_MASH_ERROR_LOOP, i_volume_effects);
        }
      }

      switch(gpstarPack.getSystemTheme()) {
        case SYSTEM_1984:
          audio.trackGain(S_GB1_1984_BOOT_UP, i_volume_effects);
          audio.trackGain(S_GB1_1984_PACK_LOOP, i_volume_effects);
        break;

        case SYSTEM_1989:
          audio.trackGain(S_GB2_PACK_START, i_volume_effects);
          audio.trackGain(S_GB2_PACK_LOOP, i_volume_effects);
        break;

        case SYSTEM_AFTERLIFE:
        case SYSTEM_FROZEN_EMPIRE:
        default:
          audio.trackGain(S_POWERCELL, i_volume_effects - i_wand_idle_level);

          if(gpstarPack.inStreamMode(SLIME)) {
            // In slime blower mode these sounds have lower volume than normal.
            if(gpstarPack.getSystemTheme() == SYSTEM_AFTERLIFE) {
              audio.trackGain(S_AFTERLIFE_PACK_STARTUP, i_volume_effects - i_slime_bootup_level);
              audio.trackGain(S_AFTERLIFE_PACK_IDLE_LOOP, i_volume_effects - i_slime_idle_level);
            }
            else {
              audio.trackGain(S_FROZEN_EMPIRE_PACK_STARTUP, i_volume_effects - i_slime_bootup_level);
              audio.trackGain(S_FROZEN_EMPIRE_PACK_IDLE_LOOP, i_volume_effects - i_slime_idle_level);
            }
            audio.trackGain(S_BOOTUP, i_volume_effects - i_slime_bootup_level);
            audio.trackGain(S_AFTERLIFE_BEEP_WAND_S1, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_BEEP_WAND_S2, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_BEEP_WAND_S3, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_BEEP_WAND_S4, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_BEEP_WAND_S5, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_1, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_2, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_2_FADE_IN, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_IDLE_1, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_IDLE_2, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2_FADE_OUT, i_volume_effects - i_slime_idle_level);
            audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_1, i_volume_effects - i_slime_idle_level);
          }
          else {
            if(gpstarPack.getSystemTheme() == SYSTEM_AFTERLIFE) {
              audio.trackGain(S_AFTERLIFE_PACK_STARTUP, i_volume_effects);
              audio.trackGain(S_AFTERLIFE_PACK_IDLE_LOOP, i_volume_effects);
            }
            else {
              audio.trackGain(S_FROZEN_EMPIRE_PACK_STARTUP, i_volume_effects);
              audio.trackGain(S_FROZEN_EMPIRE_PACK_IDLE_LOOP, i_volume_effects);
            }
            audio.trackGain(S_BOOTUP, i_volume_effects);

            if(b_brass_pack_sound_loop) {
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_1, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_2, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_2_FADE_IN, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_IDLE_1, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_IDLE_2, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2_FADE_OUT, i_volume_effects - i_brass_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_1, i_volume_effects - i_brass_idle_level);
            }
            else {
              audio.trackGain(S_AFTERLIFE_BEEP_WAND_S1, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_BEEP_WAND_S2, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_BEEP_WAND_S3, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_BEEP_WAND_S4, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_BEEP_WAND_S5, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_1, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_2, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_2_FADE_IN, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_IDLE_1, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_IDLE_2, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_2_FADE_OUT, i_volume_effects - i_wand_idle_level);
              audio.trackGain(S_AFTERLIFE_WAND_RAMP_DOWN_1, i_volume_effects - i_wand_idle_level);
            }
          }

          if(gpstarPack.getSystemTheme() == SYSTEM_AFTERLIFE) {
            audio.trackGain(S_PACK_SHUTDOWN_AFTERLIFE_ALT, i_volume_effects);
            audio.trackGain(S_AFTERLIFE_FIRE_END_LONG, i_volume_effects);
          }
          else {
            audio.trackGain(S_FROZEN_EMPIRE_PACK_SHUTDOWN, i_volume_effects);
            audio.trackGain(S_FROZEN_EMPIRE_BRASS_SHUTDOWN, i_volume_effects);
          }
          audio.trackGain(S_PACK_BEEPS_OVERHEAT, i_volume_effects);
          audio.trackGain(S_PACK_OVERHEAT_HOT, i_volume_effects);

          if(b_brass_pack_sound_loop) {
            if(b_brass_startup_loop) {
              audio.trackGain(S_FROZEN_EMPIRE_BOOT_EFFECT_LOOP, i_volume_effects);
            }
            else {
              audio.trackGain(S_FROZEN_EMPIRE_BRASS_IDLE, i_volume_effects);
            }
          }
        break;
      }

      switch(gpstarPack.getStreamMode()) {
        case PROTON:
        default:
          if(b_wand_firing) {
            audio.trackGain(S_GB1_FIRE_HIGH_POWER_LOOP, i_volume_effects);
            audio.trackGain(S_GB1_1984_FIRE_LOOP_PACK, i_volume_effects);
            audio.trackGain(S_GB1_1984_FIRE_HIGH_POWER_LOOP, i_volume_effects);
            audio.trackGain(S_GB2_FIRE_LOOP, i_volume_effects);
            audio.trackGain(S_FIRING_LOOP_GB1, i_volume_effects);
          }
        break;

        case SLIME:
          audio.trackGain(S_PACK_SLIME_TANK_LOOP, i_volume_effects);
          audio.trackGain(S_SLIME_REFILL, i_volume_effects);

          if(b_wand_firing) {
            audio.trackGain(S_SLIME_LOOP, i_volume_effects);
          }
        break;

        case STASIS:
          audio.trackGain(S_STASIS_IDLE_LOOP, i_volume_effects);

          if(b_wand_firing) {
            audio.trackGain(S_STASIS_LOOP, i_volume_effects);
          }
        break;

        case MESON:
          audio.trackGain(S_MESON_IDLE_LOOP, i_volume_effects);
        break;
      }
    break;

    case AUDIO_NONE:
    default:
      // No audio device connected.
    break;
  }

  attenuatorSerialSend(A_VOLUME_SYNC); // Tell the connected device about this change.
}

void increaseVolumeEffects() {
  if(i_volume_effects_percentage + VOLUME_EFFECTS_MULTIPLIER > 100) {
    i_volume_effects_percentage = 100;

    // Provide feedback at maximum volume.
    stopEffect(S_BEEPS_ALT);
    playEffect(S_BEEPS_ALT, false, 0, false, 0, false);
  }
  else {
    i_volume_effects_percentage += VOLUME_EFFECTS_MULTIPLIER;
  }

  i_volume_effects = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_effects_percentage / 100);

  updateEffectsVolume();
}

void decreaseVolumeEffects() {
  if(i_volume_effects_percentage - VOLUME_EFFECTS_MULTIPLIER < 0) {
    i_volume_effects_percentage = 0;

    // Provide feedback at minimum volume.
    stopEffect(S_BEEPS_ALT);
    playEffect(S_BEEPS_ALT, false, 0, false, 0, false);
  }
  else {
    i_volume_effects_percentage -= VOLUME_EFFECTS_MULTIPLIER;
  }

  i_volume_effects = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_effects_percentage / 100);

  updateEffectsVolume();
}

void updateMusicVolume() {
  if(i_music_track_count > 0) {
    switch(AUDIO_DEVICE) {
      case AUDIO_WAV_TRIGGER:
      case AUDIO_GPSTAR:
      case AUDIO_GPSTAR_ADV:
        audio.trackGain(i_current_music_track, i_volume_music);
      break;

      case AUDIO_NONE:
      default:
        // Nothing.
      break;
    }
  }

  attenuatorSerialSend(A_VOLUME_SYNC); // Tell the connected device about this change.
}

void increaseVolumeMusic() {
  if(i_volume_music_percentage + VOLUME_MUSIC_MULTIPLIER > 100) {
    i_volume_music_percentage = 100;

    // Provide feedback at maximum volume.
    stopEffect(S_BEEPS_ALT);
    playEffect(S_BEEPS_ALT, false, 0, false, 0, false);
  }
  else {
    i_volume_music_percentage += VOLUME_MUSIC_MULTIPLIER;
  }

  i_volume_music = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_music_percentage / 100);

  updateMusicVolume();
}

void decreaseVolumeMusic() {
  if(i_volume_music_percentage - VOLUME_MUSIC_MULTIPLIER < 0) {
    i_volume_music_percentage = 0;

    // Provide feedback at minimum volume.
    stopEffect(S_BEEPS_ALT);
    playEffect(S_BEEPS_ALT, false, 0, false, 0, false);
  }
  else {
    i_volume_music_percentage -= VOLUME_MUSIC_MULTIPLIER;
  }

  i_volume_music = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_music_percentage / 100);

  updateMusicVolume();
}

void buildMusicCount(uint16_t i_num_tracks) {
  // Build the music track count.
  i_music_track_count = i_num_tracks - i_last_effects_track;
  int16_t i_max_music_tracks = i_max_track_count - i_last_effects_track;

  if(i_music_track_count == 0) {
    // Do nothing, we have no music.
  }
  else if(i_music_track_count < 0) {
    // If we have a negative music track count, this means the user needs to update their microSD card.
    i_music_track_count = 0; // If the music count is negative, make it 0
    b_microsd_outdated = true; // Set the flag indicating our microSD card contents are outdated.
    sendDebug(F("Warning: Track count does not match firmware! Please update the microSD card sound effects."));
  }
  else if(i_music_track_count < i_max_music_tracks && i_num_tracks <= i_max_track_count) {
    i_current_music_track = i_music_track_start; // Set the first track of music as file 500_

    // Build the shuffled music track system.
    uint32_t currentTime = millis() + random(256);
    uint32_t seed = MurmurHash2A(&currentTime, sizeof(currentTime), 0x1337beef);
    shuffleSystem.SetItemCount(i_music_track_count);
    shuffleSystem.SetSeed(seed);
    i_first_shuffle_index = 0;
    i_last_shuffle_index = 0;

    // Need to identify the index of the first and last items in the shuffle so we know when to loop back around.
    bool firstLoop = true;
    for(int16_t i = 0; i < i_music_track_count; i++) {
      int16_t i_last_shuffled_track = shuffleSystem.IndexToShuffledIndex(i_last_shuffle_index);
      while(i_last_shuffled_track >= i_music_track_count) {
        i_last_shuffle_index++;
        i_last_shuffled_track = shuffleSystem.IndexToShuffledIndex(i_last_shuffle_index);
      }
      if(firstLoop) {
        i_first_shuffle_index = i_last_shuffle_index;
        firstLoop = false;
      }
      if(i != i_music_track_count - 1) {
        // Only advance if we aren't on the final iteration.
        i_last_shuffle_index++;
      }
    }

    // Set the shuffle to start at the first track by default.
    i_current_shuffle_index = shuffleSystem.ShuffledIndexToIndex(i_current_music_track - i_last_effects_track);
  }
  else {
    // If we somehow underflowed, treat the microSD card as corrupt.
    i_music_track_count = 0; // If the music count is corrupt, make it 0
    b_microsd_corrupt = true; // Set the flag indicating our microSD card is corrupt.
    sendDebug(F("Warning: Calculated music count exceeds maximum possible; SD card corruption likely!"));
  }
}

bool musicIsTrackCounterReset() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      return audio.isTrackCounterReset();
    break;

    case AUDIO_NONE:
    default:
      return false;
    break;
  }
}

void musicTrackPlayingStatus() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      audio.trackPlayingStatus(i_current_music_track);
    break;

    case AUDIO_NONE:
    default:
      // Do nothing.
    break;
  }
}

bool musicTrackStatus() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      return audio.currentTrackStatus(i_current_music_track);
    break;

    case AUDIO_NONE:
    default:
      return false;
    break;
  }
}

/**
 * Music Playback & Auto-Advance State Machine
 * 
 * State Flow (250ms per cycle):
 *   IDLE
 *     -> PLAYING (when playMusic() called externally, b_playing_music=true)
 *     -> CHECKING (send trackPlayingStatus request async)
 *     -> WAITING (when track ends per device status)
 *     -> PLAYING (after 500ms settle, call playMusic() for next track)
 *     -> IDLE (if playMusic() fails)
 */
void checkMusicAdvance() {
  // Current state of music playback, held as a local static variable.
  static MUSIC_STATE music_state = MUSIC_STATE_IDLE;
  
  // Counter for the 500ms wait period. Only meaningful in WAITING state.
  // Since this function runs by the task scheduler every 250ms:
  // - i_wait_counter = 0: Just detected track end, waiting starts
  // - i_wait_counter = 1: 250ms has passed
  // - i_wait_counter = 2: 500ms has passed, safe to play next track
  static uint8_t i_wait_counter = 0;

  // Track status variables used in CHECKING state.
  bool track_status = false;
  bool counter_reset = false;

  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      
      // Safety catch-all: If user manually stops during PLAYING state,
      // reset to IDLE immediately. Only trigger during PLAYING to avoid
      // interrupting the auto-advance sequence (WAITING state).
      if(!b_playing_music && music_state == MUSIC_STATE_PLAYING) {
        sendDebug(F("MUSIC: User stopped music, resetting to IDLE"));
        i_wait_counter = 0;
        c_song_title = "";
        music_state = MUSIC_STATE_IDLE;
      }

      switch(music_state) {
        case MUSIC_STATE_IDLE:
          // No music playing. Wait for external playMusic() call to start.
          if(b_playing_music) {
            music_state = MUSIC_STATE_PLAYING;
            sendDebug(String(F("MUSIC: Transitioned IDLE -> PLAYING, track ")) + String(i_current_music_track));
          }
        break;

        case MUSIC_STATE_PLAYING:
          // Music is actively playing. Send status request and prepare to check response.
          musicTrackPlayingStatus();  // Send async request
          music_state = MUSIC_STATE_CHECKING;  // Transition to check response next cycle
          sendDebug(F("MUSIC: PLAYING, sent status request -> CHECKING"));
        break;

        case MUSIC_STATE_CHECKING:
          // Previous cycle sent status request. Now read the response.
          // Response should be in cached state via updateAudio() from main loop.
          
          track_status = musicTrackStatus();
          counter_reset = musicIsTrackCounterReset();
          
          sendDebug(String(F("MUSIC: CHECKING - track_status=")) + String(track_status) + 
                    String(F(" counter_reset=")) + String(counter_reset) +
                    String(F(" b_playing_music=")) + String(b_playing_music));
          
          // Detect natural track completion:
          // - Must still be in PLAYING intent (b_playing_music = true)
          // - Track must have stopped (!track_status = true)
          // - Counter must not be reset (!counter_reset = true)
          // - Not repeating or paused
          if(b_playing_music && !track_status && !counter_reset && !b_repeat_track && !b_music_paused) {
            sendDebug(F("MUSIC: Track ended, calculating next track and transitioning to WAITING"));
            
            // Transition to waiting state for 500ms device settle gap.
            i_wait_counter = 0;
            music_state = MUSIC_STATE_WAITING;
          }
          else {
            // Track still playing or conditions not met, go back to PLAYING to check again
            music_state = MUSIC_STATE_PLAYING;
          }
        break;

        case MUSIC_STATE_WAITING:
          // Waiting for audio device to settle between tracks.
          // Increment counter on each 250ms task execution.
          i_wait_counter++;
          sendDebug(String(F("MUSIC: WAITING state, counter=")) + String(i_wait_counter) + F(" (need 2 for 500ms)"));
          
          // Safety check: cap counter
          if(i_wait_counter > 2) {
            i_wait_counter = 2;
          }
          
          // When counter reaches 2, full 500ms settle time has elapsed, start the next track.
          if(i_wait_counter >= 2) {
            sendDebug(String(F("MUSIC: 500ms settle complete, starting track ")) + String(i_current_music_track));

            // Calculate next track (i_current_music_track) and force the call of stopMusic() then playMusic().
            musicNextTrack(true);
            i_wait_counter = 0;
            
            // Check if playMusic() succeeded before resuming status checks
            if(b_playing_music) {
              music_state = MUSIC_STATE_PLAYING;
              sendDebug(F("MUSIC: Next track playing -> PLAYING"));
            } else {
              music_state = MUSIC_STATE_IDLE;
              sendDebug(F("MUSIC: playMusic() failed -> IDLE"));
            }
          }
        break;

        default:
          music_state = MUSIC_STATE_IDLE;
        break;
      }
    break;

    case AUDIO_NONE:
    default:
      // No audio device is connected, so nothing to check
    break;
  }
}

void toggleMusicLoop(bool enable) {
  b_repeat_track = enable;

  if(i_music_track_count > 0) {
    // Loop the current music track.
    audio.trackLoop(i_current_music_track, b_repeat_track);
  }
}

void toggleMusicShuffle(bool enable) {
  b_shuffle_tracks = enable;
}

void setAudioLED(bool on) {
  switch(AUDIO_DEVICE) {
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      // Set GPStar Audio LED state immediately.
      audio.gpstarLEDStatus(on);
    break;

    default:
      // Do nothing if not GPStar Audio.
    break;
  }
}

/*
 * Enabled by default, GPStar Audio will detect multiple versions of the same sound playing
 * in succession and prevent it from overloading and taking too many audio channels, instead
 * replaying the file to save system resources.
 */
void useShortTrackOverload(bool enabled) {
  switch(AUDIO_DEVICE) {
    case AUDIO_GPSTAR:
    case AUDIO_GPSTAR_ADV:
      // Enable or disable short track overload.
      audio.gpstarShortTrackOverload(enabled);
    break;

    default:
      // Do nothing if not GPStar Audio.
    break;
  }
}

/*
 * Audio Setup Routines
 * Used to detect, update, and reset the available audio devices.
 */
bool setupAudioDevice() {
  // Before we do anything, set up our initial volume parameters.
  i_volume_master = PROGMEM_READI8(i_volume_master_lookup_table[i_volume_master_percentage / 5]); // Master overall volume.
  i_volume_master_eeprom = i_volume_master; // Master overall volume that is saved into the eeprom menu and loaded during bootup.
  i_volume_revert = i_volume_master; // Used to restore volume level from a muted state.

  char gVersion[VERSION_STRING_LEN];

#ifdef ESP32
  AudioSerial.begin(57600, SERIAL_8N1, AUDIO_RX_PIN, AUDIO_TX_PIN);
#else
  AudioSerial.begin(57600);
#endif

  audio.start(AudioSerial);

  uint16_t i_timeout = millis() + 1000;
  uint16_t i_num_tracks = 0;

  while(!audio.gpstarAudioHello() && millis() < i_timeout) {
    audio.hello();
    delay(10);
  }

  if(audio.gpstarAudioHello()) {
    i_audio_version = audio.getVersionNumber();

    if(i_audio_version != 0) {
      AUDIO_DEVICE = AUDIO_GPSTAR_ADV;

      if(i_audio_version >= 109) {
        // Version 1.09 does not require short track overload.
        useShortTrackOverload(false);
      }
    }
    else {
      AUDIO_DEVICE = AUDIO_GPSTAR;
      i_audio_version = 100; // Set to 100 to indicate old version.
    }

    sendDebug(String(F("Using GPStar Audio Version: ")) + String(audio.getVersionNumber()));

    i_num_tracks = audio.getNumTracks();
    buildMusicCount(i_num_tracks);
    setAudioLED(b_gpstar_audio_led_enabled);

    // Reset the master gain db. Range is -70 to 0. Bootup the system muted, then we reset it after the system is loaded.
    audio.masterGain(i_volume_abs_min);

    // Stop all tracks.
    audio.stopAllTracks();

    if(b_microsd_corrupt || b_microsd_outdated) {
      // If we ran into an error, attempt to play an alarm sound and exit.
      if(i_num_tracks >= S_BEEP_8) {
        playEffect(S_BEEP_8, false, 0, false, 0, false);
      }

      return false;
    }

    return true;
  }

  // Reset the master gain db. Range is -70 to 0. Bootup the system muted, then we reset it after the system is loaded.
  audio.masterGain(i_volume_abs_min);

  // Stop all tracks.
  audio.stopAllTracks();

  // Ask for some WAV Trigger information.
  audio.requestVersionString();
  audio.requestSystemInfo();

  // Delay to allow time for WAV Trigger to respond.
  delay(10);

  if(audio.getVersion(gVersion)) {
    // We found a WAV Trigger. Build the music track count.
    if(audio.wasSysInfoRcvd()) {
      // Only attempt to build a music track count if the WAV Trigger responded with RSP_SYSTEM_INFO.
      i_max_track_count = 2048; // WAV Trigger has lower maximum track count.
      i_num_tracks = audio.getNumTracks();
      buildMusicCount(i_num_tracks);
    }
    else {
      sendDebug(F("Warning: RSP_SYSTEM_INFO not received!"));

      AUDIO_DEVICE = AUDIO_NONE;
      AudioSerial.end();

      return false;
    }

    // Reset the sample rate offset. Only for the WAV Trigger.
    audio.samplerateOffset(0);

    // Onboard amplifier on or off. Only for the WAV Trigger.
    audio.setAmpPwr(b_onboard_amp_enabled);

    // Enable track reporting. Only for the WAV Trigger.
    audio.setReporting(true);

    AUDIO_DEVICE = AUDIO_WAV_TRIGGER;
    i_audio_version = 1; // Set to 1 to indicate WAV Trigger.

    sendDebug(F("Using WAV Trigger"));

    if(b_microsd_corrupt || b_microsd_outdated) {
      // If we ran into an error, attempt to play an alarm sound and exit.
      if(i_num_tracks >= S_BEEP_8) {
        playEffect(S_BEEP_8, false, 0, false, 0, false);
      }

      return false;
    }

    return true;
  }
  else {
    // No audio devices connected.
    AUDIO_DEVICE = AUDIO_NONE;
    AudioSerial.end();

    sendDebug(F("No Audio Device"));

    return false;
  }
}

// Obtain the latest VU data from the audio buffer (currently only supported on ESP32).
uint8_t getMusicVU() {
  if(b_playing_music && AUDIO_DEVICE == AUDIO_GPSTAR_ADV && i_audio_version >= 112) {
  #ifdef ESP32
    // Get the latest music VU level when music is playing.
    return audio.getVu();
  #else
    return 0; // Always returns 0 for ATMega.
  #endif
  }
  else {
    return 0; // Reset when track stops or VU is not available.
  }
}

bool checkTrackTitle() {
  // Only look for a title while music is playing on firmware v112+ and a request is awaiting its reply.
  if(!b_playing_music || i_audio_version < 112) {
    return false;
  }

#ifdef ESP32
  if(!b_song_title_pending) {
    return false;
  }

  // Accept only the reply for the track that is currently playing.
  if(audio.trackTitleReceived() && audio.getTrackTitleNumber() == i_current_music_track) {
    // The reply is consumed once, even if empty, so it does not retrigger on every loop.
    b_song_title_pending = false;

    // An empty title means GPStar Audio has no name for this track.
    if(audio.getTrackTitle()[0] == '\0') {
      return false;
    }

    strncpy(c_song_title_buf, audio.getTrackTitle(), GP_TRACK_TITLE_MAX);
    c_song_title_buf[GP_TRACK_TITLE_MAX] = '\0';
    c_song_title = c_song_title_buf;
    return true;
  }
#endif

  return false; 
}

void updateAudio() {
  switch(AUDIO_DEVICE) {
    case AUDIO_WAV_TRIGGER:
    case AUDIO_GPSTAR:
      audio.update();
    break;

    case AUDIO_GPSTAR_ADV:
      audio.update();

      getMusicVU(); // Check for latest VU level from music (if playing).
    break;

    case AUDIO_NONE:
    default:
      // Nothing.
    break;
  }
}
