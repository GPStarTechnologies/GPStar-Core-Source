/**
 *   Communications - Serial communication packet definitions for GPStar devices.
 *   Provides common objects and enums for serial data exchange.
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
#include <set>

// JSON Includes
#include <ArduinoJson.h>

// Create a standard JSON body for the Pack, Wand, an Attenuator devices.
void initializeEquipmentStatus(JsonDocument& status) {
  // Common Status Properties
  status["mode"] = nullptr;
  status["modeID"] = nullptr;
  status["theme"] = nullptr;
  status["themeID"] = nullptr;
  status["switch"] = nullptr;
  status["pack"] = nullptr;
  status["power"] = nullptr;
  status["safety"] = nullptr;
  status["wandPower"] = nullptr;
  status["wandMode"] = nullptr;
  status["wandActivate"] = nullptr;
  status["wandLowerToggle"] = nullptr;
  status["wandUpperToggle"] = nullptr;
  status["wandIntensify"] = nullptr;
  status["wandBarrelWing"] = nullptr;
  status["firing"] = nullptr;
  status["crossedStreams"] = nullptr;
  status["lockout"] = nullptr;
  status["cable"] = nullptr;
  status["cyclotron"] = nullptr;
  status["cyclotronLid"] = nullptr;
  status["temperature"] = nullptr;
  status["musicPlaying"] = nullptr;
  status["musicPaused"] = nullptr;
  status["musicLooping"] = nullptr;
  status["musicShuffled"] = nullptr;
  status["musicCurrent"] = nullptr;
  status["musicTitle"] = nullptr;
  status["musicStart"] = nullptr;
  status["musicEnd"] = nullptr;
  status["volMuted"] = nullptr;
  status["volMaster"] = nullptr;
  status["volEffects"] = nullptr;
  status["volMusic"] = nullptr;

  // Pack-Specific
  status["vgMode"] = nullptr;
  status["smoke"] = nullptr;
  status["vibration"] = nullptr;
  status["direction"] = nullptr;
  status["ramping"] = nullptr;
  status["wand"] = nullptr;
  status["battVoltage"] = nullptr;
  status["packTempC"] = nullptr;
  status["packTempF"] = nullptr;
  status["wandAmps"] = nullptr;
  status["canChangeStream"] = nullptr;

  // Wand-Specific
  status["standalone"] = nullptr;
  status["sensors"] = nullptr;
}

void addEquipmentStatusSchemaFields(JsonObject& properties, const char* const* fields, size_t count, const char* type) {
  for(size_t i = 0; i < count; i++) {
    JsonObject field = properties[fields[i]].to<JsonObject>();
    field["type"] = type;
    field["nullable"] = true;
  }
}

void buildEquipmentStatusSchema(JsonObject& schema) {
  const char* const stringFields[] = {
    "mode", "theme", "switch", "pack", "power", "safety", "wandPower", "wandMode",
    "firing", "cable", "cyclotron", "temperature", "musicTitle", "wand", "sensors"
  };
  const char* const integerFields[] = {
    "modeID", "themeID", "musicCurrent", "musicStart", "musicEnd",
    "volMaster", "volEffects", "volMusic"
  };
  const char* const numberFields[] = {
    "battVoltage", "packTempC", "packTempF", "wandAmps"
  };
  const char* const booleanFields[] = {
    "wandActivate", "wandLowerToggle", "wandUpperToggle", "wandIntensify", "wandBarrelWing",
    "crossedStreams", "lockout", "cyclotronLid", "musicPlaying", "musicPaused", "musicLooping",
    "musicShuffled", "volMuted", "vgMode", "smoke", "vibration", "direction", "ramping",
    "canChangeStream", "standalone"
  };

  schema["type"] = "object";
  schema["nullable"] = true;
  JsonObject properties = schema["properties"].to<JsonObject>();
  addEquipmentStatusSchemaFields(properties, stringFields, sizeof(stringFields) / sizeof(stringFields[0]), "string");
  addEquipmentStatusSchemaFields(properties, integerFields, sizeof(integerFields) / sizeof(integerFields[0]), "integer");
  addEquipmentStatusSchemaFields(properties, numberFields, sizeof(numberFields) / sizeof(numberFields[0]), "number");
  addEquipmentStatusSchemaFields(properties, booleanFields, sizeof(booleanFields) / sizeof(booleanFields[0]), "boolean");
}
