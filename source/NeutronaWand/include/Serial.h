/**
 *   GPStar Neutrona Wand - Ghostbusters Proton Pack & Neutrona Wand.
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

// Forward function declarations.
#ifdef ESP32
void restartWireless(); // From Webhandler.h
void shutdownWireless(); // From Webhandler.h
void sendMusicVU(uint8_t i_vu, uint8_t i_zone, uint8_t i_position); // From Webhandler.h
#endif
void handlePacket(uint8_t i_packet_type);
void toggleStandaloneMode(bool); // From System.h

/*
 * Proton Pack communication.
 */
#ifdef ESP32
  // ESP32 allows defining custom objects, so create one using UART1.
  #ifndef PACK_RX_PIN
    #define PACK_RX_PIN 21
  #endif
  #ifndef PACK_TX_PIN
    #define PACK_TX_PIN 14
  #endif

  HardwareSerial PackSerial(1);
#else
  // ATMEGA 2560 has hardcoded serial UART objects, so use aliases instead.
  #define PackSerial Serial1
#endif
SerialTransfer packComs;

// Command and Message Data Packets
struct CommandPacket sendCmd;
struct CommandPacket recvCmd;
struct DataPacket sendData;
struct DataPacket recvData;

// Protocol signature for detecting incompatible firmware versions.
// Calculated from packet sizes and message type counts at compile time.
const uint16_t PROTOCOL_SIGNATURE = calculateProtocolSignature(
  sizeof(CommandPacket),         // cmd_packet_size
  sizeof(DataPacket),            // data_packet_size
  sizeof(PackPrefs),             // pack_prefs_size
  sizeof(WandPrefs),             // wand_prefs_size
  sizeof(SmokePrefs),            // smoke_prefs_size
  sizeof(WandSyncData),          // wand_sync_size
  sizeof(AttenuatorSyncData),    // atten_sync_size
  A_CMD_MAX                      // api_cmd_max
);

/*
 * Serial API Helper Functions
 */

// Common helper function to populate the wandConfig object with global variables.
void getWandPrefsObject() {
  sendDebug(F("Getting Wand Preferences"));

  uint8_t i_eeprom_volume_master_percentage = getVolumePercentage(i_volume_master_eeprom);

  // Return an indication of whether the device is an ESP32 or not.
#ifdef ESP32
  wandConfig.isESP32 = true;
  wandConfig.isWiFiEnabled = wirelessMgr->isWifiActive(); // Set true if Wifi is physically enabled.
  wandConfig.resetWifiPassword = false; // Always set to false to prevent repeated resets.
#else
  wandConfig.isESP32 = false;
  wandConfig.isWiFiEnabled = false;
  wandConfig.resetWifiPassword = false;
#endif

  // Boolean types will simply translate as 1/0, ENUMs should be converted.
  wandConfig.ledWandCount = (uint8_t)WAND_BARREL_LED;
  wandConfig.ledWandHue = i_spectral_wand_custom_colour;
  wandConfig.ledWandSat = i_spectral_wand_custom_saturation;
  wandConfig.defaultWandVolume = i_eeprom_volume_master_percentage;
  wandConfig.overheatEnabled = b_overheat_enabled;
  wandConfig.streamFlags = gpstarWand.getStreamModeOpts();
  wandConfig.defaultStreamMode = (uint8_t)DEFAULT_STREAM_MODE;
  wandConfig.defaultFiringMode = (uint8_t)gpstarWand.getFiringMode();
  wandConfig.wandSoundsToPack = b_extra_pack_sounds;
  wandConfig.quickVenting = b_quick_vent;
  wandConfig.rgbVentEnabled = b_rgb_vent_light;
  wandConfig.rgbVentColours = b_vent_light_stream_colours;
  wandConfig.rgbClippardEnable = b_rgb_clippard;
  wandConfig.rgbTopHatEnable = b_rgb_top_hat;
  wandConfig.autoVentLight = b_vent_light_control;
  wandConfig.wandBeepLoop = b_beep_loop;
  wandConfig.wandBootError = b_wand_boot_errors;
  wandConfig.extraProtonSounds = b_stream_effects;
  wandConfig.audioVolumeBoosted = b_audio_boost;
  wandConfig.gpstarAudioLed = b_gpstar_audio_led_enabled;

  switch(WAND_YEAR_MODE) {
    case YEAR_DEFAULT:
    default:
      wandConfig.defaultYearModeWand = SYSTEM_TOGGLE_SWITCH;
    break;
    case YEAR_1984:
      wandConfig.defaultYearModeWand = SYSTEM_1984;
    break;
    case YEAR_1989:
      wandConfig.defaultYearModeWand = SYSTEM_1989;
    break;
    case YEAR_AFTERLIFE:
      wandConfig.defaultYearModeWand = SYSTEM_AFTERLIFE;
    break;
    case YEAR_FROZEN_EMPIRE:
      wandConfig.defaultYearModeWand = SYSTEM_FROZEN_EMPIRE;
    break;
  }

  switch(WAND_YEAR_CTS) {
    case CTS_DEFAULT:
    default:
      wandConfig.defaultYearModeCTS = 1;
    break;
    case CTS_1984:
      wandConfig.defaultYearModeCTS = 2;
    break;
    case CTS_AFTERLIFE:
      wandConfig.defaultYearModeCTS = 4;
    break;
  }

  switch(BARREL_SWITCH_POLARITY) {
    case SWITCH_DEFAULT:
    default:
      wandConfig.barrelSwitchPolarity = 1;
    break;

    case SWITCH_INVERTED:
      wandConfig.barrelSwitchPolarity = 2;
    break;

    case SWITCH_DISABLED:
      wandConfig.barrelSwitchPolarity = 3;
    break;
  }

  if(VIBRATION_MODE_EEPROM > 0){
    wandConfig.wandVibration = VIBRATION_MODE_EEPROM;
  }

  wandConfig.invertWandBargraph = b_bargraph_invert;
  wandConfig.bargraphOverheatBlink = b_overheat_bargraph_blink;

  switch(BARGRAPH_TYPE_EEPROM) {
    case SEGMENTS_28:
    default:
      wandConfig.numBargraphSegments = 28;
    break;
    case SEGMENTS_30:
      wandConfig.numBargraphSegments = 30;
    break;
  }

  switch(BARGRAPH_MODE_EEPROM) {
    case BARGRAPH_EEPROM_DEFAULT:
    default:
      wandConfig.bargraphIdleAnimation = 1;
    break;
    case BARGRAPH_EEPROM_SUPER_HERO:
      wandConfig.bargraphIdleAnimation = 2;
    break;
    case BARGRAPH_EEPROM_ORIGINAL:
      wandConfig.bargraphIdleAnimation = 3;
    break;
  }

  switch(BARGRAPH_EEPROM_FIRING_ANIMATION) {
    case BARGRAPH_EEPROM_ANIMATION_DEFAULT:
    default:
      wandConfig.bargraphFireAnimation = 1;
    break;
    case BARGRAPH_EEPROM_ANIMATION_SUPER_HERO:
      wandConfig.bargraphFireAnimation = 2;
    break;
    case BARGRAPH_EEPROM_ANIMATION_ORIGINAL:
      wandConfig.bargraphFireAnimation = 3;
    break;
  }
}

void getSmokePrefsObject() {
  sendDebug(F("Getting Smoke Preferences"));

  // Determines whether overheating is enabled for a power level.
  smokeConfig.overheatLevel5 = b_overheat_level_5;
  smokeConfig.overheatLevel4 = b_overheat_level_4;
  smokeConfig.overheatLevel3 = b_overheat_level_3;
  smokeConfig.overheatLevel2 = b_overheat_level_2;
  smokeConfig.overheatLevel1 = b_overheat_level_1;

  // Time (seconds) before an overheat event takes place by level.
  smokeConfig.overheatDelay5 = (uint8_t)(i_ms_overheat_initiate_level_5 / 1000);
  smokeConfig.overheatDelay4 = (uint8_t)(i_ms_overheat_initiate_level_4 / 1000);
  smokeConfig.overheatDelay3 = (uint8_t)(i_ms_overheat_initiate_level_3 / 1000);
  smokeConfig.overheatDelay2 = (uint8_t)(i_ms_overheat_initiate_level_2 / 1000);
  smokeConfig.overheatDelay1 = (uint8_t)(i_ms_overheat_initiate_level_1 / 1000);
}

/*
 * Serial API Communication Handlers
 */

 // Helper function to check if a command is excluded from WebSocket notifications.
bool isExcludedCommand(uint16_t i_command) {
  return i_command == A_HANDSHAKE ||
         i_command == A_SYNC_WAND ||
         i_command == A_SYNCHRONIZED ||
         i_command == A_SAVE_CONFIG_EEPROM_SETTINGS ||
         i_command == A_CLEAR_CONFIG_EEPROM_SETTINGS ||
         i_command == A_SAVE_LED_EEPROM_SETTINGS ||
         i_command == A_CLEAR_LED_EEPROM_SETTINGS ||
         i_command == A_SEND_PREFERENCES_WAND ||
         i_command == A_SEND_PREFERENCES_SMOKE;
}

// Sends the latest orientation to the pack as its own packet type.
#ifdef ESP32
void sendWandOrientation() {
  if(b_wand_standalone) {
    return;
  }

  OrientationPacket orientation = {
    spatialData.quaternion[0], spatialData.quaternion[1],
    spatialData.quaternion[2], spatialData.quaternion[3],
    spatialData.roll, spatialData.pitch, spatialData.yaw
  };
  packComs.sendData(packComs.txObj(orientation), (uint8_t) PACKET_MOTION);
}
#endif

// Outgoing commands to the pack.
void packSerialSend(uint16_t i_command, uint16_t i_value) {
  uint16_t i_send_size = 0;

#ifdef ESP32
  // Send latest status to the WebSocket (ESP32 only), skipping this action on certain commands.
  // We make a special case for a disconnected pack, or one in standalone mode, so that the WebSocket gets updates.
  if((WAND_CONN_STATE == PACK_DISCONNECTED || WAND_CONN_STATE == NC_BENCHTEST) && !isExcludedCommand(i_command)) {
    notifyWSClients();
  }
#endif

  // Leave when a pack is not intended to be connected.
  if(b_wand_standalone) {
    return;
  }

  // sendDebug(String(F("Command to Pack: ")) + String(i_command));

  switch(i_command) {
    case A_SEND_PREFERENCES_WAND:
      getWandPrefsObject(); // Call common function (also used by local web UI)
      i_send_size = packComs.txObj(wandConfig);
      packComs.sendData(i_send_size, (uint8_t) PACKET_WAND);
    break;

    case A_SEND_PREFERENCES_SMOKE:
      getSmokePrefsObject(); // Call common function (also used by local web UI)
      i_send_size = packComs.txObj(smokeConfig);
      packComs.sendData(i_send_size, (uint8_t) PACKET_SMOKE);
    break;

    default:
      sendCmd.s = A_COM_START;
      sendCmd.c = i_command;
      sendCmd.d1 = i_value;
      sendCmd.e = A_COM_END;

      if(WAND_CONN_STATE == PACK_CONNECTED) {
        // Once connected, each send of data should restart the timer.
        ms_handshake.restart();
      }

      i_send_size = packComs.txObj(sendCmd);
      packComs.sendData(i_send_size, (uint8_t) PACKET_COMMAND);
    break;
  }
}
// Override function to handle calls with a single parameter.
void packSerialSend(uint16_t i_command) {
  packSerialSend(i_command, 0);
}

// Forward function declarations.
bool handlePackCommand(uint16_t i_command, uint16_t i_value);

// Perform update of the wand preferences based on the current configuration object.
void handleWandPrefsUpdate() {
  sendDebug(F("Saving Wand Preferences"));

  WAND_BARREL_LED = (WAND_BARREL_LEDS)wandConfig.ledWandCount;

  if(WAND_BARREL_LED == HASBRO_BARREL) {
    // Hasbro barrel has 5 LEDs.
    i_num_barrel_leds = 5;
  }
  else if(WAND_BARREL_LED == GPSTAR_BARREL_MINI) {
    // GPStar Barrel LED Mini has only 2 LEDs.
    i_num_barrel_leds = 2;
  }
  else {
    // Frutto/GPStar have 48 main body LEDs.
    i_num_barrel_leds = 48;
  }

  b_overheat_enabled = wandConfig.overheatEnabled;
  i_spectral_wand_custom_colour = wandConfig.ledWandHue;
  i_spectral_wand_custom_saturation = wandConfig.ledWandSat;

  // Transfer custom color to the Lighting library for both barrel and vent light
  LED_HSV barrelCustom = {i_spectral_wand_custom_colour, i_spectral_wand_custom_saturation, 255};
  LightingManager::getInstance(CHAIN_BARREL).setCustomColorHSV(barrelCustom);
  LightingManager::getInstance(CHAIN_VENT).setCustomColorHSV(barrelCustom);

  // Set the updated stream mode flags.
  gpstarWand.setStreamModeOpts(wandConfig.streamFlags);

  // Make sure we have the correct flag enabled for the currently active stream mode.
  switch(gpstarWand.getStreamMode()) {
    case PROTON:
    default:
      // Do nothing.
    break;
    case STASIS:
      gpstarWand.enableStasisStream();
    break;
    case SLIME:
      gpstarWand.enableSlimeStream();
    break;
    case MESON:
      gpstarWand.enableMesonStream();
    break;
    case SPECTRAL:
      gpstarWand.enableSpectralStream();
    break;
    case SPECTRAL_CUSTOM:
      gpstarWand.enableSpectralCustomStream();
    break;
    case HOLIDAY_HALLOWEEN:
      gpstarWand.enableHalloweenStream();
    break;
    case HOLIDAY_CHRISTMAS:
      gpstarWand.enableChristmasStream();
    break;
  }

  // Set the default stream mode.
  DEFAULT_STREAM_MODE = (STREAM_MODES)wandConfig.defaultStreamMode;

  // Make sure we have the correct flag enabled for default stream mode.
  switch(DEFAULT_STREAM_MODE) {
    case PROTON:
    default:
      // Do nothing.
    break;
    case STASIS:
      gpstarWand.enableStasisStream();
    break;
    case SLIME:
      gpstarWand.enableSlimeStream();
    break;
    case MESON:
      gpstarWand.enableMesonStream();
    break;
    case SPECTRAL:
      gpstarWand.enableSpectralStream();
    break;
    case SPECTRAL_CUSTOM:
      gpstarWand.enableSpectralCustomStream();
    break;
    case HOLIDAY_HALLOWEEN:
      gpstarWand.enableHalloweenStream();
    break;
    case HOLIDAY_CHRISTMAS:
      gpstarWand.enableChristmasStream();
    break;
  }

  switch(wandConfig.defaultFiringMode) {
    case 0:
    default:
      // First set into VG mode with default stream flags.
      gpstarWand.setFiringModeVG();
      packSerialSend(A_SET_FIRING_MODE, FLAG_VG_MODE); // Tell the pack about the change.
    break;

    case 1:
      // Cross the Streams (CTS)
      gpstarWand.setFiringModeCTS();
      packSerialSend(A_SET_FIRING_MODE, FLAG_CTS_MODE); // Tell the pack about the change.

      if(gpstarWand.setStreamMode(PROTON)) {
        streamModeCheck();
      }
    break;

    case 3:
      // CTS Mix
      gpstarWand.setFiringModeCTSMix();
      packSerialSend(A_SET_FIRING_MODE, FLAG_CTS_MIX_MODE); // Tell the pack about the change.

      if(gpstarWand.setStreamMode(PROTON)) {
        streamModeCheck();
      }
    break;
  }

  switch(wandConfig.barrelSwitchPolarity) {
    case 1:
    default:
      // Reset the barrel state to prevent repeated sounds.
      gpstarWand.setBarrelState(BARREL_UNKNOWN);
      BARREL_SWITCH_POLARITY = SWITCH_DEFAULT;
    break;

    case 2:
      // Reset the barrel state to prevent repeated sounds.
      gpstarWand.setBarrelState(BARREL_UNKNOWN);
      BARREL_SWITCH_POLARITY = SWITCH_INVERTED;
    break;

    case 3:
      // Reset the barrel state to prevent repeated sounds.
      gpstarWand.setBarrelState(BARREL_UNKNOWN);
      BARREL_SWITCH_POLARITY = SWITCH_DISABLED;
    break;
  }

  switch(wandConfig.wandVibration) {
    case 1:
      b_vibration_switch_on = true; // Override the Proton Pack vibration toggle switch.
      VIBRATION_MODE_EEPROM = VIBRATION_ALWAYS;
      gpstarWand.setVibrationMode(VIBRATION_MODE_EEPROM);
    break;

    case 2:
      b_vibration_switch_on = true; // Override the Proton Pack vibration toggle switch.
      VIBRATION_MODE_EEPROM = VIBRATION_FIRING_ONLY;
      gpstarWand.setVibrationMode(VIBRATION_MODE_EEPROM);
    break;

    case 3:
      VIBRATION_MODE_EEPROM = VIBRATION_NEVER;
      gpstarWand.setVibrationMode(VIBRATION_MODE_EEPROM);
    break;

    case 4:
    default:
      VIBRATION_MODE_EEPROM = VIBRATION_DEFAULT;
      gpstarWand.setVibrationMode(VIBRATION_FIRING_ONLY);
    break;
  }

  b_extra_pack_sounds = wandConfig.wandSoundsToPack;
  b_quick_vent = wandConfig.quickVenting;
  #ifndef ESP32
  b_rgb_vent_light = wandConfig.rgbVentEnabled;
  #endif
  b_vent_light_stream_colours = wandConfig.rgbVentColours;
  b_rgb_clippard = wandConfig.rgbClippardEnable;
  b_rgb_top_hat = wandConfig.rgbTopHatEnable;
  b_vent_light_control = wandConfig.autoVentLight;
  b_beep_loop = wandConfig.wandBeepLoop;
  b_wand_boot_errors = wandConfig.wandBootError;
  b_stream_effects = wandConfig.extraProtonSounds;
  b_gpstar_audio_led_enabled = wandConfig.gpstarAudioLed;

  switch(wandConfig.defaultYearModeWand) {
    case 1:
    default:
      WAND_YEAR_MODE = YEAR_DEFAULT;
    break;
    case 2:
      WAND_YEAR_MODE = YEAR_1984;
    break;
    case 3:
      WAND_YEAR_MODE = YEAR_1989;
    break;
    case 4:
      WAND_YEAR_MODE = YEAR_AFTERLIFE;
    break;
    case 5:
      WAND_YEAR_MODE = YEAR_FROZEN_EMPIRE;
    break;
  }

  switch(wandConfig.defaultYearModeCTS) {
    case 1:
    default:
      WAND_YEAR_CTS = CTS_DEFAULT;
    break;
    case 2:
      WAND_YEAR_CTS = CTS_1984;
    break;
    case 4:
      WAND_YEAR_CTS = CTS_AFTERLIFE;
    break;
  }

  b_bargraph_invert = wandConfig.invertWandBargraph;
  b_overheat_bargraph_blink = wandConfig.bargraphOverheatBlink;

  switch(wandConfig.numBargraphSegments) {
    case 28:
    default:
      BARGRAPH_TYPE_EEPROM = SEGMENTS_28;
    break;
    case 30:
      BARGRAPH_TYPE_EEPROM = SEGMENTS_30;
    break;
  }

  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    // Only change bargraph types if we are not using the stock Hasbro bargraph.
    BARGRAPH_TYPE = BARGRAPH_TYPE_EEPROM;
  }

  switch(wandConfig.bargraphIdleAnimation) {
    case 1:
    default:
      BARGRAPH_MODE_EEPROM = BARGRAPH_EEPROM_DEFAULT;
    break;
    case 2:
      BARGRAPH_MODE = BARGRAPH_SUPER_HERO;
      BARGRAPH_MODE_EEPROM = BARGRAPH_EEPROM_SUPER_HERO;
    break;
    case 3:
      BARGRAPH_MODE = BARGRAPH_ORIGINAL;
      BARGRAPH_MODE_EEPROM = BARGRAPH_EEPROM_ORIGINAL;
    break;
  }

  switch(wandConfig.bargraphFireAnimation) {
    case 1:
    default:
      BARGRAPH_EEPROM_FIRING_ANIMATION = BARGRAPH_EEPROM_ANIMATION_DEFAULT;
    break;
    case 2:
      BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_SUPER_HERO;
      BARGRAPH_EEPROM_FIRING_ANIMATION = BARGRAPH_EEPROM_ANIMATION_SUPER_HERO;
    break;
    case 3:
      BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_ORIGINAL;
      BARGRAPH_EEPROM_FIRING_ANIMATION = BARGRAPH_EEPROM_ANIMATION_ORIGINAL;
    break;
  }

  // Update and reset wand components.
  setAudioLED(b_gpstar_audio_led_enabled);
  toggleAudioBoost(wandConfig.audioVolumeBoosted);
  i_volume_master_eeprom = getGainValue(wandConfig.defaultWandVolume);
  bargraphYearModeUpdate();
  updateOverheatLevels();
  resetWhiteLEDBlinkRate();

  // Offer some feedback to the user
  stopEffect(S_BEEPS);
  playEffect(S_BEEPS);

  // Inform the pack of our current stream flags.
  packSerialSend(A_STREAM_FLAGS, gpstarWand.getStreamModeOpts());

#ifdef ESP32
  if(wandConfig.resetWifiPassword) {
    // Reset the Wifi password to the system default.
    wirelessMgr->resetWifiPassword();

    // Immediately reset the config object to prevent repeat calls.
    wandConfig.resetWifiPassword = false;
  }

  if(wandConfig.isWiFiEnabled) {
    // Flag indicates WiFi should be enabled, whether by default or user choice.
    if(WIFI_USER_MODE != WIFI_ENABLED && !wirelessMgr->isWifiActive()) {
      // If the WiFi user-mode is default or disabled, and WiFi is not already active,
      // then explicitly enable WiFi as the new user mode and restart the service.
      WIFI_USER_MODE = WIFI_ENABLED;
      playEffect(S_VOICE_WAND_WIFI_ENABLED);
      restartWireless();
    }
  } else {
    // Flag indicates WiFi should be disabled.
    if(WIFI_USER_MODE != WIFI_DISABLED) {
      // Whether WiFi is active or not, set the user mode to disabled.
      WIFI_USER_MODE = WIFI_DISABLED;
      playEffect(S_VOICE_WAND_WIFI_DISABLED);
      shutdownWireless();
    }
  }
#endif
}

// Pack communication to the wand.
void checkPack() {
  // Leave when a pack is not intended to be connected.
  if(b_wand_standalone) {
    return;
  }

  if(packComs.available() > 0) {
    uint8_t i_packet_id = packComs.currentPacketID();
    // sendDebug(String(F("PacketID: ")) + String(i_packet_id));

    if(i_packet_id > 0) {
      // Determine the type of packet which was sent by the Pack.
      switch(i_packet_id) {
        case PACKET_COMMAND:
          packComs.rxObj(recvCmd);
        break;
        case PACKET_DATA:
          packComs.rxObj(recvData);
        break;
        case PACKET_WAND:
          packComs.rxObj(wandConfig);
        break;
        case PACKET_SMOKE:
          packComs.rxObj(smokeConfig);
        break;
        case PACKET_SYNC:
          packComs.rxObj(wandSyncData);
        break;
      }

      handlePacket(i_packet_id);
      return;
    }
  }
}

void handlePacket(uint8_t i_packet_type) {
  // Take action based on the packet type and extracted data object.
  switch(i_packet_type) {
    case PACKET_COMMAND:
      // Immediately and always check for a loopback echo FIRST before general command handler, and assuming it came from the Proton Pack.
      if(recvCmd.s == A_COM_START && recvCmd.c == A_SYNC_WAND && recvCmd.d1 == PROTOCOL_SIGNATURE && recvCmd.e == A_COM_END) {
        // The user shorted the Tx/Rx pins on the Neutrona Wand, creating a loopback (echo) of the request to start synchronization.
        // This is a special case where the wand is not connected to a Proton Pack, but the user wants to use it in standalone mode.
        toggleStandaloneMode(true);

        // Immediately exit the serial data functions because there is no true hardware serial connection.
        return;
      }
      // Handle all other commands from the pack which are a non-zero value.
      else if(recvCmd.c > 0 && recvCmd.s == A_COM_START && recvCmd.e == A_COM_END) {
        sendDebug(String(F("Recv. Command: ")) + String(recvCmd.c));
        if(handlePackCommand(recvCmd.c, recvCmd.d1)) {
          // Begin timer for future keepalive handshakes from the wand.
          ms_handshake.start(i_heartbeat_delay);

          // Turn off the sync indicator LED as the sync is completed.
          ventTopLightControl(false);
          digitalWriteFast(WAND_STATUS_LED_PIN, LOW);

          // Indicate that a pack is now connected.
          WAND_CONN_STATE = PACK_CONNECTED;

          // Set the first boot variable to 10 to make sure this doesn't run twice.
          i_boot_connection_count = 10;

          // Disable the built-in wifi as the pack now handles it.
          #ifdef ESP32
          if(WIFI_USER_MODE == WIFI_DEFAULT) {
            WIFI_USER_MODE = WIFI_DISABLED; // Disable WiFi as the Pack handles it.
          }
          #endif
        }
      }
    break;

    case PACKET_DATA:
      if(recvData.c > 0 && recvData.s == A_COM_START && recvData.e == A_COM_END) {
        sendDebug(String(F("Recv. Message: ")) + String(recvData.c));

        switch(recvData.c) {
        #ifdef ESP32
          case A_MUSIC_VU:
            /*
             * Music VU bar meter data from ProtonPack.
             * Only activate display when: wand OFF, action is IDLE or OFF (not ACTIVATE/FIRING).
             * This prevents interference with firing/overheat/venting animations.
             * d[0] = raw VU (0-255)
             * d[1] = frequency zone (0-5) [not used currently]
             * d[2] = normalized position (0-255)
             */
            
            // Check power state: Wand must be off AND action must NOT be firing/activating
            if(WAND_STATUS == MODE_OFF && WAND_ACTION_STATUS != ACTION_ACTIVATE && WAND_ACTION_STATUS != ACTION_FIRING && WAND_ACTION_STATUS != ACTION_OVERHEATING && vuMeter) {
              // Update VU meter with new data (also initializes envelope timer on first call)
              // d[0] = raw VU, d[1] = zone, d[2] = position
              vuMeter->update(recvData.d[0], recvData.d[1], recvData.d[2]);
            }
            
            // Always forward VU data to web clients for UI display
            sendMusicVU(recvData.d[0], recvData.d[1], recvData.d[2]);
          break;
        #endif

          default:
            // Nothing here yet.
          break;
        }
      }
    break;

    case PACKET_WAND:
      sendDebug(F("Recv. Wand Config"));

      // Writes new preferences back to runtime variables.
      // This action does not save changes to the EEPROM!
      handleWandPrefsUpdate();
    break;

    case PACKET_SMOKE:
      sendDebug(F("Recv. Smoke Config"));

      // Writes new preferences back to runtime variables.
      // This action does not save changes to the EEPROM!
      b_overheat_level_5 = smokeConfig.overheatLevel5;
      b_overheat_level_4 = smokeConfig.overheatLevel4;
      b_overheat_level_3 = smokeConfig.overheatLevel3;
      b_overheat_level_2 = smokeConfig.overheatLevel2;
      b_overheat_level_1 = smokeConfig.overheatLevel1;

      // Values are sent as seconds, must convert to milliseconds.
      i_ms_overheat_initiate_level_5 = smokeConfig.overheatDelay5 * 1000;
      i_ms_overheat_initiate_level_4 = smokeConfig.overheatDelay4 * 1000;
      i_ms_overheat_initiate_level_3 = smokeConfig.overheatDelay3 * 1000;
      i_ms_overheat_initiate_level_2 = smokeConfig.overheatDelay2 * 1000;
      i_ms_overheat_initiate_level_1 = smokeConfig.overheatDelay1 * 1000;

      // Update and reset wand components.
      updateOverheatLevels();
    break;

    case PACKET_SYNC:
      sendDebug(F("Recv. Sync Payload"));

      // Set whether the Proton Pack is currently on or off.
      if(wandSyncData.packOn) {
        // Pack is on.
        b_pack_on = true;
      }
      else {
        // Pack is off.
        if(b_pack_on) {
          // Turn wand off.
          if(WAND_STATUS != MODE_OFF) {
            if(WAND_STATUS == MODE_ERROR) {
              b_wand_mash_lockout = false;
              wandOff();
            }
            else {
              b_wand_mash_lockout = false;
              WAND_ACTION_STATUS = ACTION_OFF;
            }
          }
        }

        // Reset our power-on indicator in case it is currently blinking.
        if(ms_power_indicator.isRunning()) {
          setClippardLED(false);
        }
        setPowerOnReminder(true);
        b_pack_on = false;
      }

      // Import sync data into DeviceState using centralized method
      gpstarWand.importData(wandSyncData);
      i_pack_vibration_level = wandSyncData.packVibrationLevel;

      vgModeCheck(); // Re-check VG/CTS mode.

      // Set whether the switch under the ion arm is on or off.
      changeIonArmSwitchState(wandSyncData.ionArmSwitch);

      // Reset the bargraph now that we have our gpstarWand.systemMode and gpstarWand.systemTheme set.
      bargraphYearModeUpdate();

      // Reset the white LED blink rate in case we changed wand year.
      resetWhiteLEDBlinkRate();

      // Set up master vibration switch if not configured to override it.
      if(VIBRATION_MODE_EEPROM == VIBRATION_DEFAULT) {
        b_vibration_switch_on = wandSyncData.vibrationToggle;
      }

      // Update cyclotron lid status.
      b_pack_cyclotron_lid_on = wandSyncData.cyclotronLidState;

      // Update pack board audio revision.
      i_pack_audio_version = wandSyncData.packAudioVersion;

      // Update music status.
      b_repeat_track = wandSyncData.repeatMusicTrack;
      b_shuffle_tracks = wandSyncData.shuffleMusicTracks;
      switch(wandSyncData.musicStatus) {
        case 1:
        default:
          // Music stopped.
          b_playing_music = false;
          b_music_paused = false;
        break;
        case 2:
          // Music started.
          b_playing_music = true;
          b_music_paused = false;
        break;
        case 3:
          // Music resumed.
          b_playing_music = true;
          b_music_paused = false;
        break;
        case 4:
          // Music paused.
          b_playing_music = true;
          b_music_paused = true;
        break;
      }

      // Set the percentage volume.
      i_volume_effects_percentage = wandSyncData.effectsVolume;

      // Set the decibel volume.
      i_volume_effects = MINIMUM_VOLUME - (MINIMUM_VOLUME * i_volume_effects_percentage / 100);
      updateEffectsVolume();

      if(wandSyncData.masterMuted) {
        // Remember the current master volume level.
        i_volume_revert = i_volume_master;

        // The pack is telling us to be silent.
        i_volume_master = i_volume_abs_min;
        updateMasterVolume();
      }
    break;
  }
}

bool handlePackCommand(uint16_t i_command, uint16_t i_value) {
  // This function returns true only when the synchronization process is completed.
  (void)(i_value); // Suppress unused variable warning.

  switch(i_command) {
    case A_PACK_VIBRATION:
      if(i_value <= 255) {
        i_pack_vibration_level = (uint8_t)i_value;
      }
      else {
        sendDebug(F("Invalid pack vibration level"));
      }
    break;

#ifdef ESP32
    case A_REQUEST_WAND_ORIENTATION:
      b_send_wand_orientation = true;
    break;
#endif

    case A_HANDSHAKE:
      // Check protocol signature to ensure firmware compatibility.
      if(i_value != PROTOCOL_SIGNATURE) {
        sendDebug(F("Pack protocol mismatch!"));
        WAND_CONN_STATE = PACK_MISMATCH;
        if(!ms_packsync.isRunning()) {
          ms_packsync.start(0); // Restart the pack sync timer
        }
        #ifdef ESP32
        if(WIFI_USER_MODE == WIFI_DISABLED) {
          // Switch the WiFi mode back to default just in case.
          WIFI_USER_MODE = WIFI_DEFAULT;
        }
        #endif
        return false; // Block sync due to incompatible firmware.
      }

      // The pack is asking us if we are still here so respond accordingly.
      if(WAND_CONN_STATE != PACK_CONNECTED) {
        // If still waiting for the pack, trigger an immediate synchronization.
        packSerialSend(A_SYNC_WAND, PROTOCOL_SIGNATURE);
      }
      else {
        // The wand had already synchronized with the pack, so respond with handshake.
        packSerialSend(A_HANDSHAKE, PROTOCOL_SIGNATURE);
      }
    break;

    case A_SYNC_START:
      sendDebug(F("Pack Sync Start"));

      if(i_value == 1) {
        // Pack is currently performing a POST sequence, so set that variable to delay our control loop.
        b_pack_post_finish = false;
      }

      // Stop regular sync attempts while communicating with the pack.
      ms_packsync.stop();
    break;

    case A_SYNC_END:
      sendDebug(F("Pack Sync End"));

      // Start control-state comparisons from the default after every synchronization.
      deserializeWandControlState(0, wandControlState);
      deserializeWandControlState(0, lastWandControlState);

      // Acknowledgement that the wand is now synchronized.
      packSerialSend(A_SYNCHRONIZED);

      // Inform the pack of our audio configuration.
      packSerialSend(A_WAND_AUDIO_VERSION, i_audio_version);

      // Inform the pack of our current stream flags.
      packSerialSend(A_STREAM_FLAGS, gpstarWand.getStreamModeOpts());

      // If pack is off, switch to our default stream mode before proceeding.
      if(!b_pack_on) {
        gpstarWand.setStreamMode(DEFAULT_STREAM_MODE);
        streamModeCheck();
      }

      // Need to re-check for VG mode adjustments
      if(!gpstarWand.inStreamMode(PROTON)) {
        gpstarWand.setFiringModeVG();
      }
      else {
        if(gpstarWand.isFiringModeCTS()) {
          // If we are in CTS or CTS Mix, make sure the pack knows.
          packSerialSend(A_SET_FIRING_MODE, gpstarWand.isFiringModeCTSMix() ? FLAG_CTS_MIX_MODE : FLAG_CTS_MODE); // Tell the pack about the change.
        }
        else {
          // Make sure the pack knows we are in VG mode.
          packSerialSend(A_SET_FIRING_MODE, FLAG_VG_MODE);
        }
      }

      // Tell the pack the status of the proton stream effects flag.
      packSerialSend(A_SET_PROTON_STREAM_IMPACT, b_stream_effects ? 4 : 3);

      if(gpstarWand.getBarrelState() == BARREL_UNKNOWN) {
        // If the barrel state is unknown, this function will automatically report upstream.
        switchBarrel();
      }
      else {
        // Tell the pack the status of the Neutrona Wand barrel.
        packSerialSend(gpstarWand.getBarrelState() == BARREL_EXTENDED ? A_BARREL_EXTENDED : A_BARREL_RETRACTED);
      }

      return true;
    break;

    case A_SYSTEM_LOCKOUT:
      // Pack just said we need to start lockout if applicable.
      if(!b_wand_mash_lockout) {
        // Setting i_bmash_count to the max value will trigger the lockout.
        i_bmash_count = i_bmash_max;
      }
    break;

    case A_CANCEL_LOCKOUT:
      // Pack just said we need to cancel the lockout if applicable.
      if(b_wand_mash_lockout) {
        // Stopping the timer will trigger the restart sequence.
        ms_bmash.stop();
      }
    break;

    case A_POST_FINISH:
      // Pack has completed the Power On Self Test sequence.
      b_pack_post_finish = true;
    break;

    case A_REQUEST_BEEP_SYNC:
      // Pack is requesting we re-sync our beep loop, if applicable.
      b_beeping = false;
      ms_reset_sound_beep.start(0);
    break;

    case A_SEND_PREFERENCES_WAND:
      // The pack wants the latest wand preferences.
      packSerialSend(A_SEND_PREFERENCES_WAND);
    break;

    case A_SEND_PREFERENCES_SMOKE:
      // The pack wants the latest smoke preferences.
      packSerialSend(A_SEND_PREFERENCES_SMOKE);
    break;

    default:
      // Fall through to the generic command handler.
      executeCommand(i_command, i_value);
    break;
  }

  return false; // Default return value.
}
