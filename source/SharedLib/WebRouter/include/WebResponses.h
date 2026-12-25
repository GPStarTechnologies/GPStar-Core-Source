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

// Create a standard JSON body for the Pack, Wand, and Attenuator devices.
// These typed defaults also define the OpenAPI status schema.
void initializeEquipmentStatus(JsonDocument& status) {
  // Common Status Properties
  status["mode"] = "";
  status["modeID"] = 0;
  status["theme"] = "";
  status["themeID"] = 0;
  status["switch"] = "";
  status["pack"] = "";
  status["power"] = "";
  status["safety"] = "";
  status["wandPower"] = "";
  status["wandMode"] = "";
  status["wandActivate"] = false;
  status["wandLowerToggle"] = false;
  status["wandUpperToggle"] = false;
  status["wandIntensify"] = false;
  status["wandBarrelWing"] = false;
  status["firing"] = "";
  status["crossedStreams"] = false;
  status["lockout"] = false;
  status["cable"] = "";
  status["cyclotron"] = "";
  status["cyclotronLid"] = false;
  status["temperature"] = "";
  status["musicPlaying"] = false;
  status["musicPaused"] = false;
  status["musicLooping"] = false;
  status["musicShuffled"] = false;
  status["musicCurrent"] = 0;
  status["musicTitle"] = "";
  status["musicStart"] = 0;
  status["musicEnd"] = 0;
  status["volMuted"] = false;
  status["volMaster"] = 0;
  status["volEffects"] = 0;
  status["volMusic"] = 0;

  // Pack-Specific
  status["vgMode"] = false;
  status["smoke"] = false;
  status["vibration"] = false;
  status["direction"] = false;
  status["ramping"] = false;
  status["wand"] = "";
  status["battVoltage"] = 0.0f;
  status["packTempC"] = 0.0f;
  status["packTempF"] = 0.0f;
  status["wandAmps"] = 0.0f;
  status["canChangeStream"] = false;

  // Wand-Specific
  status["standalone"] = false;
  status["sensors"] = "";
}

// Generic schema build for a JSON object (infers datatypes via properties).
void buildObjectSchema(JsonObjectConst sourceBody, JsonObject& schema) {
  schema["type"] = "object";
  JsonObject properties = schema["properties"].to<JsonObject>();

  for(JsonPairConst field : sourceBody) {
    JsonVariantConst value = field.value();
    const char* type = nullptr;

    if(value.is<const char*>()) {
      type = "string";
    }
    else if(value.is<bool>()) {
      type = "boolean";
    }
    else if(value.is<int>()) {
      type = "integer";
    }
    else if(value.is<float>()) {
      type = "number";
    }

    if(type != nullptr) {
      JsonObject property = properties[field.key()].to<JsonObject>();
      property["type"] = type;
    }
  }
}

// Dedicated schema builder for the default equipment status object.
void buildEquipmentStatusSchema(JsonObject& schema) {
  JsonDocument equipmentStatus;
  initializeEquipmentStatus(equipmentStatus);
  buildObjectSchema(equipmentStatus.as<JsonObjectConst>(), schema);
}
