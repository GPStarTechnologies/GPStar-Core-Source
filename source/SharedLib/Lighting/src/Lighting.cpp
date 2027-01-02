/**
 *   Lighting - LED color abstraction utilities for GPStar devices.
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

// Standard library headers
#include <stdint.h>  // uint8_t, uint16_t, int16_t (portable across Arduino and desktop platforms)
#include <string.h>  // memset

// Library Header
#include <Lighting.h>

// Constructor: Initialize Lighting instance for deviceCount devices with specified refresh rate (default: 5ms).
// Optional color correction applied to all RGB output.
Lighting::Lighting(uint8_t deviceCount, uint16_t refreshRateMs, LEDStripType stripType) 
  : numDevices(deviceCount > 0 ? deviceCount : 1),
    deviceRefreshMs(refreshRateMs >= 5 ? refreshRateMs : 5) {
  // Initialize color correction based on stripType
  setColorCorrection(stripType);
  // Allocate state arrays for each device slot.
  customColorHSV = new LED_HSV[numDevices];
  deviceColorOrder = new ColorOrder[numDevices];
  dynamicCounter = new uint8_t[numDevices];
  dynamicHue = new uint8_t[numDevices];
  dynamicBright = new uint8_t[numDevices];
  dynamicNextBright = new int16_t[numDevices];
  paletteIndex = new uint16_t[numDevices];
  paletteAnimationCycle = new uint8_t[numDevices];

  // Initialize all arrays to default values
  resetDynamicColors();
}

// Destructor: Clean up dynamically allocated arrays
Lighting::~Lighting() {
  delete[] customColorHSV;
  delete[] deviceColorOrder;
  delete[] dynamicCounter;
  delete[] dynamicHue;
  delete[] dynamicBright;
  delete[] dynamicNextBright;
  delete[] paletteIndex;
  delete[] paletteAnimationCycle;
}

// Reset all dynamic color state to initial values
void Lighting::resetDynamicColors() {
  for(uint8_t i = 0; i < numDevices; i++) {
    customColorHSV[i] = {0, 0, 0};  // Default custom color: black
    deviceColorOrder[i] = ORDER_RGB;  // Default color order: RGB (for 3-wire WS2811/WS2812)
    dynamicCounter[i] = 0;  // Frame counter starts at 0 (animations advance on first call)
    dynamicHue[i] = 0;  // Default hue: red (0) (animations set on first call)
    dynamicBright[i] = 0;  // Default brightness: none (animations set on first call)
    dynamicNextBright[i] = -1;  // Direction for brightness fading: uninitialized
    paletteIndex[i] = 0;  // Start at beginning of palette
    paletteAnimationCycle[i] = 0;  // Start at frame 0
  }
}

// Helper method: Get static color definition (extracted from getColorHSV switch)
LED_HSV Lighting::getStaticColorDefinition(ColorID color) const {
  switch(color) {
    case C_WHITE:
      return {100, 0, 255};  // White = no saturation, full brightness
    
    case C_BLACK:
      return {0, 0, 0};  // Black = all zeros
    
    case C_WARM_WHITE:
      return {36, 183, 255};
    
    case C_PINK:
      return {244, 255, 255};
    
    case C_PASTEL_PINK:
      return {244, 128, 255};
    
    case C_RED:
      return {0, 255, 255};
    
    case C_LIGHT_RED:
      return {0, 192, 255};
    
    case C_RED2:
      return {5, 255, 255};
    
    case C_RED3:
      return {10, 255, 255};
    
    case C_RED4:
      return {15, 255, 255};
    
    case C_RED5:
      return {20, 255, 255};
    
    case C_ORANGE:
      return {32, 255, 255};
    
    case C_BEIGE:
      return {43, 128, 255};
    
    case C_YELLOW:
      return {64, 255, 255};
    
    case C_CHARTREUSE:
      return {80, 255, 255};
    
    case C_GREEN:
      return {96, 255, 255};
    
    case C_DARK_GREEN:
      return {96, 255, 128};
    
    case C_MINT:
      return {112, 120, 255};
    
    case C_AQUA:
      return {128, 255, 255};
    
    case C_LIGHT_BLUE:
      return {145, 255, 255};
    
    case C_MID_BLUE:
      return {160, 255, 255};
    
    case C_NAVY_BLUE:
      return {170, 200, 112};
    
    case C_BLUE:
      return {180, 255, 255};
    
    case C_PURPLE:
      return {192, 255, 255};
    
    default:
      // WARNING: Do NOT recursively call getDynamicColorHSV() here as it will cause an infinite loop!
      return {100, 0, 255};  // Default to white
  }
}

// Animation config for all dynamic colors. Each entry explicitly maps a ColorID to its animation config.
//
// Mode Enumeration Meanings:
//   ANIM_ALTERNATE:  value1/value2 = hues to flip between
//   ANIM_FADE:       value1/value2 = brightness min/max, fixedHue = hue to fade on
//   ANIM_PULSE:      value1/value2 = hue min/max, reverses at boundaries
//   ANIM_CYCLE_HUE:  value2 = hue increment/frame, saturation = fixed sat level
//   ANIM_DECAY_HUE:  value1 = start hue, value2 = end hue, decays then wraps
//
// Special Field Meanings:
//   fixedHue: Only used by ANIM_FADE — which hue (0-255) to fade brightness on
//   saturation: Only used by ANIM_CYCLE_HUE — fixed saturation level (128=pastel, 255=vivid)
//   adjustBrightness: Only used by ANIM_ALTERNATE — darken value2 by 50% (e.g., green in C_REDGREEN)
//
static constexpr AnimationMapping ANIMATION_CONFIGS[] = {
// {colorId,       {cycleMs, mode,          value1, value2, fixedHue, saturation, adjustBright}},
  {C_REDGREEN,     {240,  ANIM_ALTERNATE,        0,     96,       0,       255,        true}},
  {C_ORANGEPURPLE, {240,  ANIM_ALTERNATE,       15,    210,       0,       255,       false}},
  {C_BLUEGREEN,    {240,  ANIM_ALTERNATE,      145,     96,       0,       255,       false}},
  {C_REDPURPLE,    {240,  ANIM_ALTERNATE,        0,    210,       0,       255,       false}},
  {C_AMBER_PULSE,  { 48,  ANIM_PULSE,           24,     32,       0,       255,       false}},
  {C_BLUE_FADE,    {  6,  ANIM_DECAY_HUE,      160,    146,       0,       255,       false}},
  {C_ORANGE_FADE,  { 48,  ANIM_FADE,            50,    255,      28,       255,       false}},
  {C_RED_FADE,     { 48,  ANIM_FADE,            50,    255,       0,       255,       false}},
  {C_PASTEL,       { 48,  ANIM_CYCLE_HUE,        0,      5,       0,       128,       false}},
  {C_RAINBOW,      { 48,  ANIM_CYCLE_HUE,        0,      5,       0,       255,       false}},
};

// Helper method: Get animation configuration for a dynamic color
const AnimationConfig& Lighting::getAnimationConfig(ColorID color) const {
  // Search through the explicit ColorID-to-AnimationConfig mappings
  for(const auto& mapping : ANIMATION_CONFIGS) {
    if(mapping.colorId == color) {
      return mapping.config;
    }
  }
  // Not found, return C_RAINBOW as default (should not happen in production)
  for(const auto& mapping : ANIMATION_CONFIGS) {
    if(mapping.colorId == C_RAINBOW) {
      return mapping.config;
    }
  }
  // Fallback (should never reach here)
  return ANIMATION_CONFIGS[0].config;
}

// Get HSV color values for standard colors.
LED_HSV Lighting::getColorHSV(ColorID color, uint8_t brightness, uint8_t saturation) const {
  // Returns LED_HSV with appropriate hue, saturation, and brightness.
  // Some colors override saturation or brightness with fixed values.

  LED_HSV result = getStaticColorDefinition(color);
  
  // Apply requested brightness and saturation (unless they're fixed by the color definition)
  if(color == C_DARK_GREEN || color == C_NAVY_BLUE) {
    // Deliberately dark colours: keep their defined darkness, scaled by the requested brightness.
    result.v = (uint8_t)(((uint16_t)result.v * brightness) / 255);
  }
  else if(color != C_BLACK) {  // Black always stays black (don't override brightness)
    result.v = brightness;
  }
  
  // Only override saturation for colors that don't have fixed saturation
  switch(color) {
    case C_WHITE:
    case C_WARM_WHITE:
    case C_PASTEL_PINK:
    case C_LIGHT_RED:
    case C_BEIGE:
    case C_DARK_GREEN:
    case C_MINT:
    case C_NAVY_BLUE:
      // These have fixed saturation - don't override
      break;
    
    default:
      // All other colors use requested saturation
      result.s = saturation;
      break;
  }
  
  return result;
}

// Convert brightness percentage (0-100) to byte value (0-255).
uint8_t Lighting::getBrightness(uint8_t percent) {
  // Brightness as percentage (0-100), converted to range 0-255
  if(percent > 100) {
    percent = 100;
  }
  return (uint8_t)((255 * percent) / 100);
}

// Scale RGB color by brightness factor (0-255).
LED_RGB Lighting::scaleBrightness(const LED_RGB &color, uint8_t brightness) {
  // Scale each channel by brightness factor (0-255)
  LED_RGB result;
  result.r = (uint8_t)((color.r * brightness) / 255);
  result.g = (uint8_t)((color.g * brightness) / 255);
  result.b = (uint8_t)((color.b * brightness) / 255);
  return result;
}

// Color Channel Ordering

// Apply color channel ordering for different LED strip types.
LED_RGB Lighting::applyColorOrder(const LED_RGB &color, ColorOrder order) {
  switch(order) {
    case ORDER_RGB:
    default:
      return color;

    case ORDER_GRB:
      // Swap red and green channels
      return {color.g, color.r, color.b};

    case ORDER_GBR:
      // Rotate channels: G->R, B->G, R->B
      return {color.g, color.b, color.r};

    case ORDER_RBG:
      // Swap blue and green channels
      return {color.r, color.b, color.g};

    case ORDER_BRG:
      // Rotate channels: B->R, R->G, G->B
      return {color.b, color.r, color.g};

    case ORDER_BGR:
      // Reverse channels: B->R, G stays, R->B
      return {color.b, color.g, color.r};
  }
}

// Animation Helper Methods
// Each method handles one animation mode. All follow the same frame-based counter pattern:
// if(dynamicCounter[slot] % cycle == 0) { advance state; reset counter to 1; }
// else { increment counter; }

// ANIM_ALTERNATE: Discrete flip between two values (no interpolation)
LED_HSV Lighting::animateAlternate(uint8_t deviceSlot, const AnimationConfig& cfg, uint8_t cycle, uint8_t brightness) {
  if(dynamicHue[deviceSlot] != cfg.value1 && dynamicHue[deviceSlot] != cfg.value2) {
    dynamicHue[deviceSlot] = cfg.value1;  // Initialize
  }

  if(dynamicCounter[deviceSlot] % cycle == 0) {
    dynamicHue[deviceSlot] = (dynamicHue[deviceSlot] == cfg.value1) ? cfg.value2 : cfg.value1;
    dynamicCounter[deviceSlot] = 1;
  } else {
    dynamicCounter[deviceSlot]++;
  }

  uint8_t displayBrightness = brightness;
  if(cfg.adjustBrightness && dynamicHue[deviceSlot] == cfg.value2) {
    displayBrightness = brightness / 2;  // Darken green on C_REDGREEN
  }

  return {dynamicHue[deviceSlot], 255, displayBrightness};
}

// ANIM_FADE: Continuous fade between value1 and value2, reversing at boundaries
LED_HSV Lighting::animateFade(uint8_t deviceSlot, const AnimationConfig& cfg, uint8_t cycle, uint8_t brightness) {
  if(dynamicBright[deviceSlot] == 0) {
    dynamicBright[deviceSlot] = cfg.value1;
    dynamicNextBright[deviceSlot] = (cfg.value2 > cfg.value1) ? 5 : -5;
  }

  if(dynamicCounter[deviceSlot] % cycle == 0) {
    int16_t newBright = (int16_t)dynamicBright[deviceSlot] + dynamicNextBright[deviceSlot];
    if(newBright > cfg.value2) { newBright = cfg.value2; dynamicNextBright[deviceSlot] = -5; }
    if(newBright < cfg.value1) { newBright = cfg.value1; dynamicNextBright[deviceSlot] = 5; }
    dynamicBright[deviceSlot] = (uint8_t)newBright;
    dynamicCounter[deviceSlot] = 1;
  } else {
    dynamicCounter[deviceSlot]++;
  }

  // Use fixed hue from config (e.g., 28 for orange, 0 for red)
  return {cfg.fixedHue, 255, dynamicBright[deviceSlot]};
}

// ANIM_PULSE: Fade that reverses at boundaries (breathing effect)
LED_HSV Lighting::animatePulse(uint8_t deviceSlot, const AnimationConfig& cfg, uint8_t cycle, uint8_t brightness) {
  if(dynamicHue[deviceSlot] < cfg.value1 || dynamicHue[deviceSlot] > cfg.value2) {
    dynamicHue[deviceSlot] = cfg.value1;
    dynamicNextBright[deviceSlot] = 1;  // Increment direction
  }

  if(dynamicCounter[deviceSlot] % cycle == 0) {
    dynamicHue[deviceSlot] += (uint8_t)dynamicNextBright[deviceSlot];

    // Reverse direction at boundaries
    if(dynamicHue[deviceSlot] >= cfg.value2) {
      dynamicNextBright[deviceSlot] = -1;
    } else if(dynamicHue[deviceSlot] <= cfg.value1) {
      dynamicNextBright[deviceSlot] = 1;
    }

    dynamicCounter[deviceSlot] = 1;
  } else {
    dynamicCounter[deviceSlot]++;
  }

  return {dynamicHue[deviceSlot], 255, brightness};
}

// ANIM_CYCLE_HUE: Smooth hue progression through full color wheel
LED_HSV Lighting::animateCycleHue(uint8_t deviceSlot, const AnimationConfig& cfg, uint8_t cycle, uint8_t brightness) {
  if(dynamicCounter[deviceSlot] % cycle == 0) {
    dynamicHue[deviceSlot] = (dynamicHue[deviceSlot] + cfg.value2) % 256;  // value2 = hue increment per cycle
    dynamicCounter[deviceSlot] = 1;
  } else {
    dynamicCounter[deviceSlot]++;
  }

  // Use saturation from config (128 for PASTEL, 255 for RAINBOW)
  return {dynamicHue[deviceSlot], cfg.saturation, brightness};
}

// ANIM_DECAY_HUE: Hue that moves in one direction with wrap (smooth fade between two hues)
LED_HSV Lighting::animateDecayHue(uint8_t deviceSlot, const AnimationConfig& cfg, uint8_t cycle, uint8_t brightness) {
  if(dynamicHue[deviceSlot] < cfg.value2 || dynamicHue[deviceSlot] > cfg.value1) {
    dynamicHue[deviceSlot] = cfg.value1;  // Reset if out of range
  }

  if(dynamicCounter[deviceSlot] % cycle == 0) {
    dynamicHue[deviceSlot] -= 1;  // Decay hue downward
    
    // Wrap around if we go below minimum
    if(dynamicHue[deviceSlot] < cfg.value2) {
      dynamicHue[deviceSlot] = cfg.value1;
    }
    
    dynamicCounter[deviceSlot] = 1;
  } else {
    dynamicCounter[deviceSlot]++;
  }

  return {dynamicHue[deviceSlot], 255, brightness};
}

// Set the color correction profile based on LED strip type.
// Applies correction factors to account for different LED strip characteristics.
void Lighting::setColorCorrection(LEDStripType stripType) {
  switch (stripType) {
    case LED_TYPICAL_STRIP:
      // SMD5050 strips: Red=255, Green=176, Blue=240 (blue-shifted)
      colorCorrection = {255, 176, 240};
      break;
    case LED_UNCORRECTED:
    default:
      // No correction: all channels at full strength
      colorCorrection = {255, 255, 255};
      break;
  }
}

// Apply the current color correction factor to an RGB color.
// Scales each channel by the correction factor and divides by 255.
LED_RGB Lighting::applyColorCorrection(const LED_RGB &color) const {
  return {
    (uint8_t)((color.r * colorCorrection.r) / 255),
    (uint8_t)((color.g * colorCorrection.g) / 255),
    (uint8_t)((color.b * colorCorrection.b) / 255)
  };
}

// Convert HSV color to RGB color using perceptually-accurate brightness algorithm.
// Based on FastLED 3.6.0 hsv2rgb_rainbow() - MIT License
// https://github.com/FastLED/FastLED
//
// This implementation converts HSV to RGB using the full 0-255 hue range with special
// handling for yellow brightness (which is perceptually brighter than other colors).
// It divides the color wheel into 8 sections and applies sophisticated saturation
// and brightness scaling for perceptually accurate color output.
LED_RGB Lighting::hsv2rgb(const LED_HSV &hsv) {
  // Hue constants for reference
  const uint8_t K255 = 255;
  const uint8_t K171 = 171;
  const uint8_t K170 = 170;
  const uint8_t K85 = 85;

  uint8_t hue = hsv.h;
  uint8_t sat = hsv.s;
  uint8_t val = hsv.v;

  uint8_t offset = hue & 0x1F;  // 0..31 (5-bit offset within each 32-hue section)

  // Calculate offset8 = offset * 8 (scale 0..31 to 0..248)
  uint8_t offset8 = offset << 3;

  // third = scaled offset (max = 85, which is roughly 1/3 of 255)
  // This is used for smooth transitions between colors within each section
  uint8_t third = (offset8 * 85) / 256;  // Equivalent to scale8(offset8, 256/3)

  uint8_t r, g, b;

  // Divide hue wheel into 8 sections based on the high 3 bits of hue
  // Section numbering in binary: 0XX (0-3), 1XX (4-7) where XX is the hue & 0x60
  if (!(hue & 0x80)) {
    // Upper nibble 0: hue 0-127 (Red → Green → Cyan)
    if (!(hue & 0x40)) {
      // Sections 0-1: hue 0-63 (Red → Yellow)
      if (!(hue & 0x20)) {
        // Section 0: hue 0-31 (Red → Orange)
        //   R: 255 → 171, G: 0 → 85, B: 0
        r = K255 - third;
        g = third;
        b = 0;
      } else {
        // Section 1: hue 32-63 (Orange → Yellow)
        //   R: 171, G: 85 → 170, B: 0
        r = K171;
        g = K85 + third;
        b = 0;
      }
    } else {
      // Sections 2-3: hue 64-127 (Yellow → Cyan)
      if (!(hue & 0x20)) {
        // Section 2: hue 64-95 (Yellow → Green)
        //   R: 171 → 0, G: 170 → 255, B: 0
        uint8_t twothirds = (offset8 * 170) / 256;  // scale8(offset8, 256*2/3)
        r = K171 - twothirds;
        g = K170 + third;
        b = 0;
      } else {
        // Section 3: hue 96-127 (Green → Aqua/Cyan)
        //   R: 0, G: 255 → 170, B: 0 → 85
        r = 0;
        g = K255 - third;
        b = third;
      }
    }
  } else {
    // Upper nibble 1: hue 128-255 (Cyan → Blue → Red)
    if (!(hue & 0x40)) {
      // Sections 4-5: hue 128-191 (Cyan → Blue)
      if (!(hue & 0x20)) {
        // Section 4: hue 128-159 (Cyan → Blue)
        //   R: 0, G: 170 → 85, B: 85 → 170
        uint8_t twothirds = (offset8 * 170) / 256;
        r = 0;
        g = K171 - twothirds;
        b = K85 + twothirds;
      } else {
        // Section 5: hue 160-191 (Blue → Magenta)
        //   R: 0 → 85, G: 0, B: 255 → 170
        r = third;
        g = 0;
        b = K255 - third;
      }
    } else {
      // Sections 6-7: hue 192-255 (Magenta → Red)
      if (!(hue & 0x20)) {
        // Section 6: hue 192-223 (Magenta → Pink)
        //   R: 85 → 170, G: 0, B: 170 → 85
        r = K85 + third;
        g = 0;
        b = K171 - third;
      } else {
        // Section 7: hue 224-255 (Pink → Red)
        //   R: 170 → 255, G: 0, B: 85 → 0
        r = K170 + third;
        g = 0;
        b = K85 - third;
      }
    }
  }

  // Apply saturation: desaturate by mixing with white (255,255,255)
  if (sat != 255) {
    if (sat == 0) {
      // Fully desaturated = white
      r = 255;
      g = 255;
      b = 255;
    } else {
      // Partial desaturation: blend color with white based on saturation
      uint8_t desat = 255 - sat;
      // Video scaling: desat = sqrt(desat^2) for perceptual linearity
      desat = (desat * desat) / 256;

      uint8_t satscale = 255 - desat;

      // Scale each channel by satscale, with proper rounding
      if (r) r = ((r * satscale) / 256) + 1;
      if (g) g = ((g * satscale) / 256) + 1;
      if (b) b = ((b * satscale) / 256) + 1;

      // Add brightness floor (desaturation amount)
      uint8_t brightness_floor = desat;
      r += brightness_floor;
      g += brightness_floor;
      b += brightness_floor;
    }
  }

  // Apply value (brightness): scale all channels by value
  if (val != 255) {
    // Video scaling: val = sqrt(val^2) for perceptual linearity
    uint8_t val_scaled = (val * val) / 256;

    if (val_scaled == 0) {
      r = 0;
      g = 0;
      b = 0;
    } else {
      // Scale each channel by val_scaled, with proper rounding
      if (r) r = ((r * val_scaled) / 256) + 1;
      if (g) g = ((g * val_scaled) / 256) + 1;
      if (b) b = ((b * val_scaled) / 256) + 1;
    }
  }

  return {r, g, b};
}

// Get HSV color values for dynamic/animated colors
//
// This function uses frame counting instead of real-time delays (avoiding timers).
// Each call to this function = 1 frame. The dynamicCounter[] increments every call.
// When counter reaches the cycle value (calculated from millisecond config), the animation advances.
// Frames are dependent on the update speed used for "show" of the LEDs.
//
// - No dependency on timing libraries (millis(), millisDelay, etc.)
// - Simpler state management - just increment a counter
// - Self-regulating speed: animation rate = LED update rate
// - Frame-based timing allows consistent behavior across different update intervals
//
// The actual timing for each animation is defined in ANIMATION_CONFIGS[] lookup table.
// Configuration is millisecond-based, automatically converted to frame cycles via:
//   cycle = animationConfig.cycleMs / deviceRefreshMs
// Call this function every time you update a chain of LEDs.
LED_HSV Lighting::getDynamicColorHSV(uint8_t deviceSlot, ColorID color, uint8_t brightness, uint8_t saturation) {
  // Validate deviceSlot is within range, default to 0 if out of bounds
  if(deviceSlot >= numDevices) {
    return getColorHSV(color, brightness, saturation);
  }

  // Handle custom color (special case - not animated)
  if(color == C_CUSTOM) {
    return getCustomColorHSV(deviceSlot);
  }

  // Handle static colors (anything below dynamic color range)
  if(color < 100) {
    return getColorHSV(color, brightness, saturation);
  }

  // Get animation configuration for this dynamic color
  const AnimationConfig& cfg = getAnimationConfig(color);
  
  // Convert millisecond-based timing to frame cycles based on device refresh rate
  // Minimum 1 frame to ensure animation progresses
  uint8_t cycle = (cfg.cycleMs / deviceRefreshMs);
  if(cycle < 1) cycle = 1;

  // Dispatch to animation helper based on mode
  switch(cfg.mode) {
    case ANIM_ALTERNATE:
      return animateAlternate(deviceSlot, cfg, cycle, brightness);
    
    case ANIM_FADE:
      return animateFade(deviceSlot, cfg, cycle, brightness);
    
    case ANIM_PULSE:
      return animatePulse(deviceSlot, cfg, cycle, brightness);
    
    case ANIM_CYCLE_HUE:
      return animateCycleHue(deviceSlot, cfg, cycle, brightness);
    
    case ANIM_DECAY_HUE:
      return animateDecayHue(deviceSlot, cfg, cycle, brightness);
    
    default:
      // Unknown animation mode, return safe default (white)
      return getColorHSV(C_WHITE, brightness, saturation);
  }
}

// Set a custom static color HSV value for the device (default slot 0 for single-device projects).
void Lighting::setCustomColorHSV(const LED_HSV &hsv, uint8_t deviceSlot) {
  // For single-device instances, always use slot 0
  // Multi-device instances should override this behavior if needed
  if(deviceSlot < numDevices) {
    customColorHSV[deviceSlot] = hsv;
  }
}

// Get the currently stored custom color HSV value for the device (default slot 0 for single-device projects).
LED_HSV Lighting::getCustomColorHSV(uint8_t deviceSlot) const {
  if(deviceSlot < numDevices) {
    return customColorHSV[deviceSlot];
  } else {
    return getColorHSV(C_WHITE, 255, 255); // Return white as a default value.
  }
}

// Set the color channel order for a specific device slot.
void Lighting::setColorOrder(uint8_t deviceSlot, ColorOrder order) {
  if(deviceSlot < numDevices) {
    deviceColorOrder[deviceSlot] = order;
  }
}

// Get the color channel order for a specific device slot.
ColorOrder Lighting::getColorOrder(uint8_t deviceSlot) const {
  if(deviceSlot < numDevices) {
    return deviceColorOrder[deviceSlot];
  } else {
    return ORDER_RGB;
  }
}

// Get an interpolated palette color with smooth animation and speed control.
LED_RGB Lighting::getPaletteColor(uint8_t deviceSlot,
                                  const LED_Palette16& palette, 
                                  float speedMultiplier,
                                  uint8_t phaseOffset, 
                                  uint8_t brightness,
                                  bool reverse) {
  if(deviceSlot >= numDevices) {
    return LED_RGB_BLACK;
  }
  
  // Clamp speed multiplier to reasonable range (0.1x to 10x)
  if(speedMultiplier < 0.1f) speedMultiplier = 0.1f;
  if(speedMultiplier > 10.0f) speedMultiplier = 10.0f;

  // Calculate animation increment using normalization formula
  // baseIncrement = 5 (5ms baseline = 200fps, minimum refresh rate across all devices)
  // refreshRateMs = device refresh rate in ms (5ms, 8ms, 16ms, etc.)
  // increment = (5 * 256 * speedMultiplier) / refreshRateMs
  // We use fixed-point (16-bit) to preserve fractional movement across all refresh rates
  const uint16_t BASE_INCREMENT = 5;  // Reference baseline (5ms = 200fps, minimum device refresh rate)
  uint16_t increment = (uint16_t)((BASE_INCREMENT * 256 * speedMultiplier) / deviceRefreshMs);
  
  // Advance palette index with full fractional precision (16-bit accumulation)
  // This preserves sub-pixel movement even on slower refresh rates
  paletteAnimationCycle[deviceSlot]++;
  if(reverse) {
    paletteIndex[deviceSlot] -= increment;  // Reverse: decrement instead of increment
  } else {
    paletteIndex[deviceSlot] += increment;  // Normal: increment position (full 16-bit value)
  }
  
  // Get current palette position (0-255 maps to 16 colors) with position offset applied
  // Upper 8 bits of paletteIndex map to visible palette position (0-255)
  uint8_t currentPos = (paletteIndex[deviceSlot] >> 8) + phaseOffset;
  
  // Calculate which two palette colors to interpolate between
  uint8_t palettePos = (currentPos >> 4);  // Map 0-255 to 0-15 (16 palette colors)
  uint8_t nextPos = (palettePos + 1) & 0x0F;  // Wrap around at 16
  uint8_t fraction = currentPos & 0x0F;  // Interpolation fraction (0-15)
  
  // Get the two adjacent palette colors as HSV
  LED_HSV hsv1 = getColorHSV(palette.colors[palettePos], brightness);
  LED_HSV hsv2 = getColorHSV(palette.colors[nextPos], brightness);
  
  // Convert both neighbours to RGB first, then blend the RGB values.
  // Blending hue/saturation/value directly makes a fade pass through unrelated
  // hues (eg. blue fading to black went via green and yellow), because black
  // and white have no real hue of their own.
  LED_RGB rgb1 = hsv2rgb(hsv1);
  LED_RGB rgb2 = hsv2rgb(hsv2);
  LED_RGB rgb = {
    (uint8_t)(rgb1.r + (((int16_t)rgb2.r - rgb1.r) * fraction) / 16),
    (uint8_t)(rgb1.g + (((int16_t)rgb2.g - rgb1.g) * fraction) / 16),
    (uint8_t)(rgb1.b + (((int16_t)rgb2.b - rgb1.b) * fraction) / 16)
  };

  // Correct the true R/G/B values first, then put them in the device's channel order.
  // (Correcting after re-ordering applied the green factor to the wrong channel.)
  return applyColorOrder(applyColorCorrection(rgb), deviceColorOrder[deviceSlot]);
}

// ============================================================================
// Math Utilities
// ============================================================================

// Scale a byte value by another byte (0-255) with proper rounding.
// Based on FastLED 3.10.3's scale8() with FASTLED_SCALE8_FIXED=1 (default).
// Copyright (c) 2013 FastLED (MIT License)
// Formula: (value * (scale + 1)) >> 8
// This rounding behavior ensures no LED values are lost during scaling.
uint8_t Lighting::nscale8(uint8_t value, uint8_t scale) {
  uint16_t result = (uint16_t)value * ((uint16_t)scale + 1);
  return (uint8_t)(result >> 8);
}

// Scale a byte value with video-safe behavior (FastLED 3.10.3's scale8_video()).
// Based on FastLED 3.10.3's scale8_video() implementation.
// Copyright (c) 2013 FastLED (MIT License)
// Preserves zero values and ensures non-zero values don't drop completely to zero.
// Formula: ((value * scale) >> 8) + ((value && scale) ? 1 : 0)
// This prevents LED flicker/dropout during fade transitions by adding 1 only when
// both value and scale are non-zero, maintaining minimum brightness without
// lighting up completely black pixels.
uint8_t Lighting::scale8_video(uint8_t value, uint8_t scale) {
  // Apply scale with bit-shift, then add 1 if both value and scale are non-zero
  // This ensures LEDs don't fade completely to black during dimming transitions
  uint8_t scaled = (uint16_t)value * (uint16_t)scale >> 8;
  
  // Add 1 if both value and scale are non-zero
  // (This condition matches FastLED's video-safe behavior)
  if(value && scale) {
    scaled++;
  }

  return scaled;
}
