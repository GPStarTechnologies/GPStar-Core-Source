/**
 *   Infrared - IR communication methods for GPStar devices.
 *   Handles all sending/receiving logic for Infrared devices.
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

// Only compile this code for ESP32 or ATTINY1616 platforms
#if (defined(ESP32) || defined(__AVR_ATtiny1616__))

#include <Arduino.h>
#ifdef ESP32
#include <ArduinoJson.h>
#include <Preferences.h>
#endif
#include <millisDelay.h>

// Disables static receiver code like receive timer ISR handler and static IRReceiver and irparams data.
// Saves 450 bytes program memory and 269 bytes RAM if receiving functions are not required.
#ifdef GPSTAR_IR_TX_ONLY // Only disable the receiver if the device requests it explicitly.
#define DISABLE_CODE_FOR_RECEIVER
#else
#ifndef IR_RECEIVER_PIN
#ifdef __AVR_ATtiny1616__
#define IR_RECEIVER_PIN 4
#else
#define IR_RECEIVER_PIN 12
#endif // ifdef __AVR_ATtiny1616__
#endif // ifndef IR_RECEIVER_PIN
#endif // ifdef GPSTAR_IR_TX_ONLY

// Do not use a feedback LED for the IR signal.
#define NO_LED_FEEDBACK_CODE

/**
 * IR Protocol Constants
 */
#define EXCLUDE_UNIVERSAL_PROTOCOLS // Disable universal protocols; we only use NEC.
#define EXCLUDE_EXOTIC_PROTOCOLS // Disable exotic protocols; we only use NEC.
#define CARRIER_KHZ 38 // Defines the standard IR carrier frequency in kHz.
#if !defined(IR_LED_PIN) && !defined(__AVR_ATtiny1616__) // Only set a default pin number if not already set.
  #define IR_LED_PIN 17 // Standard IR LED pin for GPStar devices
#endif

/**
 * GPStar devices will use a modified address space around the NEC Extended protocol
 * which requires full construction and sending via IrSender.sendNECRaw(addr, cmd)
 *
 * The address is a 16-bit value with the command as an 8-bit value, where the type
 * of device and a unique 12-bit ID from the chip is custom-built for the address.
 *
 * This allows easy identification of the type of device sending the command and can
 * identify a sender uniquely, making the chance of overlap 1:4096 per device type.
 * - Address: 2-bit preamble (0b11) + 2-bit device code + 12-bit unique device ID.
 * - Command: 8-bit command value (providing up to 256 commands).
 */
#define IR_GPSTAR_PREAMBLE 0b11  // 0x3

// Device type codes (2 bits)
#define IR_DEVICE_NEUTRONA_WAND 0b00 // 0x0
#define IR_DEVICE_SINGLE_SHOT   0b01 // 0x1
#define IR_DEVICE_GHOST_TRAP    0b10 // 0x2
#define IR_DEVICE_PSTT          0b11 // 0x3

// Command base values for firing commands
#define IR_COMMAND_PROTON         0x20 // 0x20, Proton Stream
#define IR_COMMAND_BOSON_DART     0x25 // 0x25, Boson Dart -> Proton Stream (Alt)
#define IR_COMMAND_SLIME          0x30 // 0x30, Slime Blower
#define IR_COMMAND_SLIME_BLAST    0x35 // 0x35, Slime Blast -> Slime Blower (Alt)
#define IR_COMMAND_STASIS         0x40 // 0x40, Dark Matter Generator
#define IR_COMMAND_SHOCK_BLAST    0x45 // 0x45, Shock Blast -> Dark Matter Generator (Alt)
#define IR_COMMAND_MESON          0x50 // 0x50, Composite Particle System
#define IR_COMMAND_OVERLOAD_PULSE 0x55 // 0x55, Overload Pulse -> Composite Particle System (Alt)
#define IR_COMMAND_CTS            0x60 // 0x60, Crossing The Streams -> Proton Stream (Alt *)
#define IR_COMMAND_TEST           0xFF // 0xFF, Test Command

// Stream mode constants for firing commands (should match STREAM_MODES enum in Streams.h)
// Note: All "Spectral" stream modes are treated as cosmetically custom Proton streams.
#define IR_STREAM_PROTON 0 // Proton Stream
#define IR_STREAM_STASIS 1 // Dark Matter Generator
#define IR_STREAM_SLIME  2 // Slime Blower
#define IR_STREAM_MESON  3 // Composite Particle System

// IR Stream Type. Sending a stream, a crossing the streams, or a blast.
enum IR_STREAM_INFO {
  IR_CMD_STREAM, // Regular firing stream
  IR_CMD_CTS,    // Crossing the streams
  IR_CMD_BLAST   // Alt firing blasts such as: Boson Dart, Shock Blast, Overload Pulse and Slime Blast
};

// IR Protocol Enum - Determines the mechanism for sending the signal
enum IR_PROTOCOL : uint8_t {
  IR_NEC         = 0,  // NEC or NEC Extended, as based on address size
  IR_NEC_RAW     = 1,  // NEC address/command sent as a raw frame
  IR_RAW_TIMINGS = 2   // Raw timings over 38kHz carrier
};

// IR Protection Enum - Denotes when a command entry may be user-modified
enum IR_PROTECTION : uint8_t {
  IR_READ_WRITE = 0,  // User-defined entry which may be changed/deleted
  IR_READ_ONLY  = 1,  // System-defined static entry which cannot be removed
  IR_DYNAMIC    = 2   // System-defined dynamic entry generated at runtime
};

// IR Command Enum - Special system-reserved command indexes
enum IR_COMMAND_INDEX : uint8_t {
  IR_GPSTAR_TEST   = 0,
  IR_DEVICE_FIRING = 1,
  IR_RESERVED_1    = 2,
  IR_RESERVED_2    = 3,
  IR_TRAP_OPEN     = 4,
  IR_TRAP_CLOSE    = 5,
  IR_TRAP_FAIL     = 6,
  IR_TRAP_CAPTURE  = 7,
  IR_TRAP_RESERVED = 8,
  IR_GHOST_IN_TRAP = 9,
  IR_NULL_COMMAND  = 255
};

// Limits and constants for the command array entries.
static constexpr uint8_t IR_COMMAND_MAX = 20;
static constexpr uint8_t IR_COMMAND_NAME_MAX = 20;
static constexpr uint8_t IR_COMMAND_RAW_MAX = 40;
static constexpr uint8_t IR_COMMAND_INDEX_INVALID = 0xFF;

// Infrared Command Entry - Defines a standard or custom IR command
struct IR_COMMAND_ENTRY {
  char name[IR_COMMAND_NAME_MAX + 1] = {}; // Command name + null terminator; empty == unused slot.
  uint8_t protocol = 0;    // Protocol for IR signaling (eg. NEC or Timings).
  uint8_t protection = 0;  // Indicate read/write ability for this entry.
  uint8_t address[2] = {}; // NEC: Low byte first, matching captured NEC byte order.
  uint8_t command[2] = {}; // NEC: Captured command and inverse; sendNEC uses the first byte.
  uint16_t rawData[IR_COMMAND_RAW_MAX] = {}; // Data values (up to max) for RAW_TIMINGS protocol.
  uint16_t rawDataLength = 0; // Actual length of any raw data timings entered.
};

/**
 * Infrared Communication Manager Class
 *
 * Handles all IR transmission for GPStar devices with device-specific configuration.
 * Each device creates an instance with its specific device type during initialization.
 */
#include <IRremote.hpp>

class InfraredManager {
public:
  /**
   * Constructor - Initialize the IR handler for a specific device type
   * @param deviceType The device type constant (IR_DEVICE_NEUTRONA_WAND, IR_DEVICE_SINGLE_SHOT, etc.)
   * @param deviceID The unique device identifier (typically from wireless manager)
   *
   * NOTE: This class requires WirelessManager to be initialized first to provide the deviceID,
   * which is derived from the WiFi adapter's MAC address for unique device identification.
   */
  InfraredManager(uint8_t deviceType, uint16_t deviceID);

#ifdef ESP32
  /**
   * Send an infrared command
   * @param commandIndex Command slot index containing all necessary info for use
   * @param streamMode Stream mode for firing commands (0=PROTON, 1=SLIME, 2=STASIS, 3=MESON)
   * @param powerLevel Power level for firing commands (1-5)
   * @param streamInfo Firing a stream, crossing the streams or a blast (alt firing) (0-1-2)
   * @return JsonDocument with command result and debugging information
   */
  JsonDocument sendCommand(uint8_t commandIndex = IR_COMMAND_INDEX_INVALID, uint8_t streamMode = IR_STREAM_PROTON, uint8_t powerLevel = 5, uint8_t streamInfo = 0);

  /**
   * Copy a configured custom command from its slot.
   * @return True if the index is valid and the slot is configured.
   */
  bool getCommandEntry(uint8_t index, IR_COMMAND_ENTRY& entry) const;

  /**
   * Copy all command slots, including unconfigured slots.
   * @return True if command storage is available.
   */
  bool getCommandEntries(IR_COMMAND_ENTRY (&entries)[IR_COMMAND_MAX]) const;

  /**
   * Persist all editable command slots together, preserving protected slots.
   * @return True if the entries are valid and persistence succeeds.
   */
  bool setCommandEntries(const IR_COMMAND_ENTRY (&entries)[IR_COMMAND_MAX]);

  /**
   * Store or replace a custom command and persist the full slot array.
   * @return True if the entry is valid and persistence succeeds.
   */
  bool setCommandEntry(uint8_t index, const IR_COMMAND_ENTRY& entry);

  /**
   * Clear a custom command slot and persist the full slot array.
   * @return True if the index is valid and persistence succeeds.
   */
  bool clearCommandEntry(uint8_t index);
#endif

  /**
   * Update the device ID (useful when wireless manager reconnects)
   * @param deviceID The new device identifier
   */
  void setDeviceID(uint16_t deviceID);

  /**
   * Get the current device ID
   * @return The current device identifier
   */
  uint16_t getDeviceID() const;

  /**
   * Get the device type
   * @return The device type constant
   */
  uint8_t getDeviceType() const;

#ifndef GPSTAR_IR_RX_ONLY
  /**
   * Start the infrared transmit timer (for automatic firing signals)
   * @param delay Timer delay in milliseconds (default: 1000ms)
   */
  void startTXTimer(uint16_t delay = 1000);

  /**
   * Restart the infrared transmit timer (for automatic firing signals)
   * Uses the last duration value from startTXTimer.
   */
  void restartTXTimer();

  /**
  * Stop the infrared transmit timer (for automatic firing signals)
  */
  void stopTXTimer();

  /**
   * Check if the infrared transmit timer has finished
   * @return True if timer has finished and can send signal
   */
  bool isTXTimerExpired();
#endif // ifndef GPSTAR_IR_TX_ONLY

#ifndef GPSTAR_IR_TX_ONLY
  /**
   * Start the infrared receive timer (for automatic firing signals)
   * @param delay Timer delay in milliseconds (default: 500ms)
   */
  void startRXTimer(uint16_t delay = 500);

  /**
   * Restart the infrared receive timer (for automatic firing signals)
   * Uses the last duration value from startRXTimer.
   */
  void restartRXTimer();

  /**
  * Stop the infrared receive timer (for automatic firing signals)
  */
  void stopRXTimer();

  /**
   * Check if the infrared receive timer has finished
   * @return True if timer has finished and can receive signal
   */
  bool isRXTimerExpired();

  /**
  * Decode any data we have received
  * @return True if we have valid data to decode
  */
  bool decodeData();

  /**
  * Commands IR receiver to resume receiving new data
  */
  void resumeData();

  /**
  * Check if the received data protocol is NEC
  * @return True if the data protocol is NEC
  */
  bool dataIsNEC();

  /**
  * Get the preamble of the decoded data
  * @return The IR data preamble
  */
  uint8_t dataPreamble();

  /**
  * Get the device type of the decoded data
  * @return The IR data device type
  */
  uint8_t dataDeviceType();

  /**
  * Get the device ID of the decoded data
  * @return The IR data device ID
  */
  uint16_t dataDeviceID();

  /**
  * Gets the command from the decoded data
  * @return The IR command received
  */
  uint8_t dataCommand();
#endif // ifndef GPSTAR_IR_TX_ONLY

private:
  uint8_t m_deviceType;  // Device type constant
  uint16_t m_deviceID;   // Unique device identifier
#ifndef GPSTAR_IR_RX_ONLY
  millisDelay tx_timer;  // Timer for transmit signals
#endif // ifndef GPSTAR_IR_RX_ONLY
#ifndef GPSTAR_IR_TX_ONLY
  millisDelay rx_timer;  // Timer for receive signals
#endif // ifndef GPSTAR_IR_TX_ONLY
#ifdef ESP32
  IR_COMMAND_ENTRY m_Entries[IR_COMMAND_MAX] = {};
  bool m_EntriesAvailable = false; // False when loading the saved slots fails.

  bool loadFromPreferences();
  bool saveAllCommands(const IR_COMMAND_ENTRY* entries);
  bool isValidCommand(const IR_COMMAND_ENTRY& entry) const;
  void sendGPStarTestCommand(JsonDocument& jsonResult, const IR_COMMAND_ENTRY& commandEntry);
  void sendFiringCommand(JsonDocument& jsonResult, const IR_COMMAND_ENTRY& commandEntry, uint8_t streamMode, uint8_t powerLevel, uint8_t streamInfo);
  void sendGhostInTrapCommand(JsonDocument& jsonResult, const IR_COMMAND_ENTRY& commandEntry);
  void sendConfiguredProtocolCommand(JsonDocument& jsonResult, const IR_COMMAND_ENTRY& commandEntry);
#endif // ifdef ESP32
  /**
   * Build a 16-bit NEC address from device type and device ID
   * Format: [2-bit preamble][2-bit device type][12-bit device ID]
   * @param deviceType The 2-bit device type
   * @param deviceId The 12-bit device identifier
   * @return 16-bit NEC address
   */
  uint16_t buildIRAddress(uint8_t deviceType, uint16_t deviceId);
};

#endif // (defined(ESP32) || defined(__AVR_ATtiny1616__))
