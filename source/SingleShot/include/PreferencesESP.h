/**
 *   GPStar Single-Shot Blaster
 *   Copyright (C) 2024-2026 Michael Rajotte <contact@gpstartechnologies.com>
 *                    & Dustin Grau <dustin.grau@gmail.com>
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

/*
 * User Preference Storage/Retrieval via EEPROM
 *
 * This library of functions controls the storing, clearing, reading, and management
 * of user preferences by way of the EEPROM storage area of the ATMega2560 chipset.
 * Values are stored a simple integer types, though they are mapped to boolean and
 * other datatypes as necessary during the reading/storing actions. Additionally,
 * a user may not even be using the EEPROM storage area and thus defaults may be
 * set when values are not present.
 */

/*
 * Function prototypes.
 */
void readEEPROM();
void clearConfigEEPROM();
void saveConfigEEPROM();

// Reference global instances defined elsewhere
extern Axis3F accelOffsets;
extern Axis3F gyroOffsets;

// Include ESP32 Preferences library
#include <Preferences.h>

// Save config settings to Preferences
void saveConfigEEPROM() {
  Preferences preferences;

  if(preferences.begin("config", false)) {
    preferences.putBytes("config", &blasterConfig, sizeof(blasterConfig));
    preferences.end();
  }
}

// Clear configuration preferences in NVS (ESP32)
void clearConfigEEPROM() {
  Preferences preferences;

  if(preferences.begin("config", false)) {
    preferences.clear();
    preferences.end();
  }

  blasterConfig = {};
  saveConfigEEPROM();
}

// Read configuration preferences from NVS (ESP32)
void readEEPROM() {
  Preferences preferences;
  bool b_config_loaded = false;

  if(preferences.begin("config", true)) {
    if(preferences.isKey("config")) {
      // Validate stored size matches current struct size
      size_t i_stored_size = preferences.getBytesLength("config");
      if(i_stored_size == sizeof(blasterConfig)) {
        size_t i_bytes_read = preferences.getBytes("config", &blasterConfig, sizeof(blasterConfig));
        b_config_loaded = (i_bytes_read == sizeof(blasterConfig));
      }
    }
    preferences.end();
  }

  if(b_config_loaded) {
    // Successfully loaded a valid configuration, apply to other variables.
    toggleAudioBoost(blasterConfig.audioVolumeBoosted);
    i_volume_master_percentage = blasterConfig.defaultSystemVolume;
    i_volume_master = AudioCore::getGainValue(i_volume_master_percentage, b_audio_boost);
    i_volume_revert = i_volume_master;
    setAudioLED(blasterConfig.gpstarAudioLed);
    setVUColorTheme(blasterConfig.vuColorTheme);
  }
  else {
    // Failed to load valid config; reset to defaults
    playEffect(S_VOICE_EEPROM_LOADING_FAILED_RESET);
    clearConfigEEPROM();
  }
}

// Used to get UI preferences from the device namespace.
void getSpecialPreferences() {
  // Create Preferences object to handle non-volatile storage (NVS).
  Preferences preferences;

  // Accesses the "device" namespace in read-only mode.
  if(preferences.begin("device", true)) {
    // Restore the IR while firing flag from preferences.
    b_ir_while_firing = preferences.getBool("ir_while_firing", false);

    // Return stored values if available, otherwise use a default value.
    s_track_listing = preferences.getString("track_list", "");

    // Restore the magnetometer calibration data from preferences.
    if(preferences.isKey("orientation")) {
      switch(preferences.getUChar("orientation", 0)) {
        case 0:
        default:
          INSTALL_ORIENTATION = COMPONENTS_NOT_ORIENTED;
        break;
        case 1:
          INSTALL_ORIENTATION = COMPONENTS_UP_USB_FRONT;
        break;
        case 2:
          INSTALL_ORIENTATION = COMPONENTS_UP_USB_REAR;
        break;
        case 3:
          // Default for HasLab.
          INSTALL_ORIENTATION = COMPONENTS_DOWN_USB_FRONT;
        break;
        case 4:
          INSTALL_ORIENTATION = COMPONENTS_DOWN_USB_REAR;
        break;
        case 5:
          INSTALL_ORIENTATION = COMPONENTS_LEFT_USB_FRONT;
        break;
        case 6:
          INSTALL_ORIENTATION = COMPONENTS_LEFT_USB_REAR;
        break;
        case 7:
          // Default for Mack's Factory.
          INSTALL_ORIENTATION = COMPONENTS_RIGHT_USB_FRONT;
        break;
        case 8:
          INSTALL_ORIENTATION = COMPONENTS_RIGHT_USB_REAR;
        break;
        case 9:
          // Special debug mode for bench testing without orientation.
          INSTALL_ORIENTATION = COMPONENTS_FACTORY_DEFAULT;
        break;
      }
    }

    // Restore the magnetometer calibration data from preferences.
    if(preferences.isKey("mag_cal")) {
      preferences.getBytes("mag_cal", &magCalData, sizeof(magCalData));

      if(preferences.isKey("accel_cal")) {
        size_t readA = preferences.getBytes("accel_cal", &accelOffsets, sizeof(accelOffsets));
        if(readA == sizeof(accelOffsets)) {
          calibratedOffsets.accelX = accelOffsets.x;
          calibratedOffsets.accelY = accelOffsets.y;
          calibratedOffsets.accelZ = accelOffsets.z;
        }
      }

      if(preferences.isKey("gyro_cal")) {
        size_t readG = preferences.getBytes("gyro_cal", &gyroOffsets, sizeof(gyroOffsets));
        if(readG == sizeof(gyroOffsets)) {
          calibratedOffsets.gyroX = gyroOffsets.x;
          calibratedOffsets.gyroY = gyroOffsets.y;
          calibratedOffsets.gyroZ = gyroOffsets.z;
        }
      }
    }

    preferences.end();
  }
  else {
    // If namespace is not initialized, open in read/write mode and set defaults.
    if(preferences.begin("device", false)) {
      preferences.putBool("ir_while_firing", b_ir_while_firing);
      preferences.putString("track_list", "");
      preferences.putUChar("orientation", 3); // COMPONENTS_DOWN_USB_FRONT
      preferences.putBytes("mag_cal", &magCalData, sizeof(magCalData));
      preferences.end();
    }
  }

  // Fallback to the HasLab as default if not set.
  if(INSTALL_ORIENTATION == COMPONENTS_NOT_ORIENTED) {
    INSTALL_ORIENTATION = COMPONENTS_DOWN_USB_FRONT;
  }
}

void saveInfraredTriggerSettings(const IR_TRIGGER_CONFIG (&settings)[IR_TRIGGER_EVENT_COUNT]);

/**
 * Load and validate saved trigger settings before applying them to IR_TRIGGERS.
 * If the key is absent, save the disabled defaults. Errors leave the initialized defaults in place.
 */
void loadInfraredTriggerSettings() {
  for(uint8_t eventIndex = 0; eventIndex < IR_TRIGGER_EVENT_COUNT; eventIndex++) {
    IR_TRIGGERS[eventIndex] = {IR_NULL_COMMAND};
  }

  uint8_t storedSettings[IR_TRIGGER_EVENT_COUNT + 8] = {};
  Preferences preferences;
  // Open or create the namespace before checking or creating its key.
  if(!preferences.begin("infrared", false)) {
    sendDebug("Unable to open infrared preferences.");
    return;
  }

  // Persist the disabled defaults from Header.h on first use.
  if(!preferences.isKey("triggers")) {
    preferences.end();
    saveInfraredTriggerSettings(IR_TRIGGERS);
    return;
  }
  // Require the exact size and a complete read before decoding.
  if(preferences.getBytesLength("triggers") != sizeof(storedSettings) ||
     preferences.getBytes("triggers", storedSettings, sizeof(storedSettings)) != sizeof(storedSettings)) {
    preferences.end();
    sendDebug("Unable to read valid infrared trigger settings; defaults remain active.");
    return;
  }
  preferences.end();

  // The remaining eight bytes are reserved to preserve the stored format.
  IR_TRIGGER_CONFIG loadedSettings[IR_TRIGGER_EVENT_COUNT] = {};
  for(uint8_t eventIndex = 0; eventIndex < IR_TRIGGER_EVENT_COUNT; eventIndex++) {
    loadedSettings[eventIndex].entryIndex = storedSettings[eventIndex];
  }

  // Reject invalid slots before replacing the live settings.
  for(uint8_t eventIndex = 0; eventIndex < IR_TRIGGER_EVENT_COUNT; eventIndex++) {
    const IR_TRIGGER_CONFIG& trigger = loadedSettings[eventIndex];
    if(trigger.entryIndex != IR_NULL_COMMAND) {
      IR_COMMAND_ENTRY commandEntry = {};
      if(trigger.entryIndex < IR_TRIGGER_MIN_ENTRY_INDEX ||
         trigger.entryIndex >= IR_COMMAND_MAX ||
         irManager == nullptr) {
        sendDebug("Infrared trigger references an unavailable command; defaults remain active.");
        return;
      }
      irManager->getCommandEntry(trigger.entryIndex, commandEntry);
      if(commandEntry.name[0] == '\0') {
        sendDebug("Infrared trigger references an unavailable command; defaults remain active.");
        return;
      }
    }
  }

  for(uint8_t eventIndex = 0; eventIndex < IR_TRIGGER_EVENT_COUNT; eventIndex++) {
    IR_TRIGGERS[eventIndex] = loadedSettings[eventIndex];
  }
}

/**
 * Save validated trigger settings to the "triggers" key.
 */
void saveInfraredTriggerSettings(const IR_TRIGGER_CONFIG (&settings)[IR_TRIGGER_EVENT_COUNT]) {
  uint8_t storedSettings[IR_TRIGGER_EVENT_COUNT + 8] = {};
  // Preserve the existing stored format, including its eight reserved bytes.
  for(uint8_t eventIndex = 0; eventIndex < IR_TRIGGER_EVENT_COUNT; eventIndex++) {
    storedSettings[eventIndex] = settings[eventIndex].entryIndex;
  }

  Preferences preferences;
  if(!preferences.begin("infrared", false)) {
    sendDebug("Unable to open infrared preferences to save trigger settings.");
    return;
  }
  size_t bytesWritten = preferences.putBytes("triggers", storedSettings, sizeof(storedSettings));
  preferences.end();
  if(bytesWritten != sizeof(storedSettings)) {
    sendDebug("Unable to save infrared trigger settings.");
  }
}
