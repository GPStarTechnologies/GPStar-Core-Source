/**
 *   GPStar Attenuator - Ghostbusters Proton Pack & Neutrona Wand.
 *   Copyright (C) 2023-2026 Michael Rajotte <contact@gpstartechnologies.com>
 *                         & Dustin Grau <dustin.grau@gmail.com>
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

/**
 * Purpose: Control patterns displayed by the 28-segment bargraph device (mostly) independent of external factors.
 *
 * Patterns should not rely on hard-set values for position, but rather be relative to the min/max elements available.
 * Control of elements should be checked on each main loop of the program, but only updated at designated intervals as
 * set using a timer. This allows elements to linger in an on or off state for more than a single cycle, and offers
 * a chance to update timing values for the next iteration/change as necessary. Ideally, just setting a pattern name
 * should change behavior, though in some cases it may be necessary to clear, reset, or illuminate all elements prior
 * to the next change of the selected pattern. When possible, that should be done in the main program, not as part of
 * the pattern itself (though in some cases this is unavoidable or distinctly necessary).
 */

/***** Helper Functions *****/

void bargraphSetElement(int8_t i_element, bool b_power) {
  // This saves changes to the bargraph to memory but does not immediately commit them to the bargraph itself.
  if(i_element < 0) {
    i_element = 0; // Keep byte value in usable range.
  }
  else if(i_element >= i_bargraph_elements) {
    // Do not exceed the total addressable elements.
    i_element = i_bargraph_elements - 1;
  }

  if(b_bargraph_present) {
    // This simplifies the process of turning individual elements on or off.
    // Uses mapping information which accounts for installation orientation.
    if(b_power) {
      ht_bargraph.setLed(getBarGraphValue(i_element));
    }
    else {
      ht_bargraph.clearLed(getBarGraphValue(i_element));
    }
  }
}

void bargraphCommitChanges() {
  // This commits any changes created by bargraphSetElement to the bargraph.
  ht_bargraph.sendLed();
}

void bargraphReset() {
  // Sets the bargraph into a state where it can begin running.
  i_bargraph_element = 0;
  i_bargraph_step = 0;
  BARGRAPH_STATE = BG_ON;
  ms_bargraph.stop();
}

void bargraphFull() {
  // Illuminates all elements on the bargraph, marks state as full.
  if(b_bargraph_present) {
    for(uint8_t i = 0; i < i_bargraph_elements; i++) {
      bargraphSetElement(i, 1);
    }
  }
  i_bargraph_element = i_bargraph_elements - 1;
  BARGRAPH_STATE = BG_FULL; // Mark last known state.
}

void bargraphClear() {
  // Clears all elements from the bargraph, marks state as empty.
  if(b_bargraph_present) {
    ht_bargraph.clearAll();
  }
  i_bargraph_element = 0;
  BARGRAPH_STATE = BG_EMPTY; // Mark last known state.
}

void bargraphOff() {
  // Turns off the bargraph and prevents any animations.
  bargraphClear(); // Only clears elements, marks as empty.
  bargraphReset(); // Only clears timers, resets variables.
  BARGRAPH_STATE = BG_OFF;
}

void bargraphMusicVU() {
  // Display music VU intensity as a vertical bar meter (bottom to top).
  // Maps normalized audio level (0-255) to bargraph segments (0-elements).
  // 
  // NOTE: Future enhancement - Attack/Release timing (i_music_vu_attack, i_music_vu_release)
  // will be added to smooth envelope changes for synchronized LED animations on other
  // device components (top LED, power cell LEDs, etc.). The smoothed VU value
  // (i_music_vu_level_smoothed) will drive brightness/color changes in sync with
  // bargraph motion.
  //
  if(!b_bargraph_present || !vuMeter->isVUActive()) {
    return;
  }

  // Map VU level (0-255) to segment count (0 to i_bargraph_elements)
  uint8_t i_target_level = (vuMeter->getLevel() * i_bargraph_elements) / 256;
  if(i_target_level > i_bargraph_elements) {
    i_target_level = i_bargraph_elements;
  }

  // Update only on timer expiration to avoid excessive updates
  if(ms_bargraph.remaining() == 0) {
    static uint8_t i_last_level = 0;

    if(i_target_level != i_last_level) {
      // Clear segments from previous level up to max
      for(uint8_t i = i_last_level; i < i_bargraph_elements; i++) {
        bargraphSetElement(i, false);
      }

      // Light segments from 0 to target level
      for(uint8_t i = 0; i < i_target_level; i++) {
        bargraphSetElement(i, true);
      }

      i_last_level = i_target_level;
    }

    ms_bargraph.start(i_bargraph_delay);
  }
}

/***** Core Setup - Declared after helper functions *****/

void setupBargraph() {
  Wire.begin();
  Wire.setClock(400000UL); // Sets the i2c bus to 400kHz

  // Scan i2c for 28/30 segment bargraph.
  Wire.beginTransmission(0x70);
  if(Wire.endTransmission() == 0) {
    b_bargraph_present = true;
  }
  else {
    b_bargraph_present = false;
  }

  if(b_bargraph_present) {
    ht_bargraph.begin(0x00);
  }

  bargraphOff(); // Turn off the bargraph.
}

/***** Animation Controls *****/

void bargraphPowerCheck(uint8_t i_level) {
  // Alternates between ramping up and down.
  if(BARGRAPH_STATE == BG_EMPTY) {
    // When known empty, ramp up.
    BARGRAPH_PATTERN = BG_POWER_UP;
  }
  else if(BARGRAPH_STATE == BG_FULL) {
    // When known full, ramp down.
    BARGRAPH_PATTERN = BG_POWER_DOWN;
  }

  // Ensure bargraph stops at the correct element based on a given power level.
  // Account for uneven division by using the remainder as the base for level 1.
  uint8_t i_bargraph_base = (i_bargraph_elements % i_bargraph_levels);
  i_bargraph_sim_max = i_bargraph_base + (i_bargraph_levels * i_level);

  // Protect against integer underflows later on.
  if(i_bargraph_sim_max > i_bargraph_elements) {
    i_bargraph_sim_max = i_bargraph_elements;
  }
}

// Performs update on bargraph elements based given a pattern.
void bargraphUpdate(uint8_t i_delay_divisor) {
  if(i_delay_divisor == 0) {
    i_delay_divisor = 1; // Avoid divide by zero.
  }

  if(BARGRAPH_PATTERN == BG_POWER_RAMP ||
     BARGRAPH_PATTERN == BG_POWER_DOWN ||
     BARGRAPH_PATTERN == BG_POWER_UP) {
    // Use the current power level to set some global variables, such as the simulated maximum elements.
    // This will determine whether to ramp up or down, and must be called prior to the switch statement below.
    bargraphPowerCheck(gpstarSystem.getPowerLevel());
  }

  // Set the current delay by dividing the base delay by some value (Min: 2).
  // For most normal usage, the divisor will be 1 (thus, no change in delay).
  uint8_t i_current_delay = max(2, int(i_bargraph_delay / i_delay_divisor));

  // Adjust the delay based on the number of total elements to be illuminated.
  // Primarily affects BG_POWER_RAMP at levels 1-4 to slow the ramp animation.
  i_current_delay = i_current_delay + (i_bargraph_elements - i_bargraph_sim_max);

  // Declare variables used by multiple case statements
  uint8_t i_element_max = i_bargraph_elements - 1;
  uint8_t i_step_mid = i_bargraph_steps - 1;

  // If bargraph is not in an OFF state and timer is off/finished, perform an update of element(s).
  if(BARGRAPH_STATE != BG_OFF && ms_bargraph.remaining() == 0) {

    // Animations should be based on a set pattern and logic here must only affect the bargraph device.
    switch(BARGRAPH_PATTERN) {
      case BG_POWER_RAMP:
        BARGRAPH_PATTERN = BG_POWER_UP; // Set the initial direction for the power ramp (up).
      break;

      case BG_RAMP_UP:
        // This is intended to be a single action, ramping the bargraph up then stopping animations.

        // Turn on only the current element.
        bargraphSetElement(i_bargraph_element, 1);
        bargraphCommitChanges();

        // Increment to the next element.
        i_bargraph_element++;

        if(i_bargraph_element > i_bargraph_elements) {
          // Make note that the bargraph is full;
          BARGRAPH_STATE = BG_FULL;

          // Once the ramp up is complete the bargraph should be off.
          BARGRAPH_STATE = BG_OFF;
        }
        else {
          // Reset timer for next iteration, increasing the delay as elements are lit (easing out).
          ms_bargraph.start(i_current_delay + int(i_bargraph_element / 2));
        }
      break;

      case BG_POWER_UP:
        // This is part of a continuous animation BG_POWER_RAMP which ramps up then back down.

        // Turn on only the current element.
        bargraphSetElement(i_bargraph_element, 1);
        bargraphCommitChanges();

        // Increment to the next element.
        i_bargraph_element++;

        if(i_bargraph_element > i_bargraph_sim_max) {
          // Make note that the bargraph is full;
          BARGRAPH_STATE = BG_FULL;

          // Set an extra delay at end of sequence, before the ramp-down.
          ms_bargraph.start(i_current_delay * 3);
        }
        else {
          // Reset timer for next iteration, increasing the delay as elements are lit (easing out).
          ms_bargraph.start(i_current_delay + int(i_bargraph_element / 2));
        }
      break;

      case BG_RAMP_DOWN:
        // This is intended to be a single action, ramping the bargraph down then stopping animations.

        // Turn off only the current element.
        bargraphSetElement(i_bargraph_element, 0);
        bargraphCommitChanges();

        // Add a significant slowdown to this ramp-down.
        i_current_delay = i_current_delay * 4;

        // Decrement to the next element.
        i_bargraph_element--;

        if(i_bargraph_element < 0) {
          // Make sure bargraph is cleared;
          bargraphClear();

          // Once the ramp up is complete the bargraph should be off.
          BARGRAPH_STATE = BG_OFF;
        }
        else {
          // Reset timer for next iteration.
          ms_bargraph.start(i_current_delay);
        }
      break;

      case BG_POWER_DOWN:
        // This is part of a continuous animation BG_POWER_RAMP which ramps up then back down.

        // Turn off only the current element.
        bargraphSetElement(i_bargraph_element, 0);
        bargraphCommitChanges();

        if(BARGRAPH_PATTERN == BG_RAMP_DOWN) {
          // Add a significant slowdown to a standalone ramp-down.
          i_current_delay = i_current_delay * 4;
        }

        // Decrement to the next element.
        i_bargraph_element--;

        if(i_bargraph_element < 0) {
          // Make sure bargraph is cleared;
          bargraphClear();

          // Set an extra delay at end of sequence, before ramp-up.
          ms_bargraph.start(i_current_delay * 3);
        }
        else {
          // Reset timer for next iteration.
          ms_bargraph.start(i_current_delay);
        }
      break;

      case BG_INNER_PULSE:
      case BG_OUTER_INNER:
        if(BARGRAPH_STATE != BG_EMPTY && BARGRAPH_STATE != BG_MID) {
          // Make sure bargraph is empty before starting the pattern.
          bargraphClear();

          // Prepare to begin on appropriate step for the pattern.
          if(BARGRAPH_PATTERN == BG_INNER_PULSE) {
            // This pattern begins at the ends and so it must step backwards once it reaches the midpoint.
            i_bargraph_step = i_bargraph_steps - 1;
          }
          else {
            // All other patterns (read: BG_INNER_PULSE) starts and ends its steps at the midpoint.
            i_bargraph_step = 0;
          }
        }

        // Set special values when at either end of the bargraph.
        if(i_bargraph_step == 0) {
          // Denote that the bargraph is now empty, meaning it likely has not yet begun or just completed.
          BARGRAPH_STATE = BG_EMPTY;

          // Illuminate the first and last elements.
          bargraphSetElement(i_bargraph_step, 1);
          bargraphSetElement(i_element_max, 1);

          if(BARGRAPH_PATTERN == BG_OUTER_INNER) {
            // Clear the next inner elements.
            bargraphSetElement(i_bargraph_step + 1, 0);
            bargraphSetElement(i_element_max - 1, 0);
          }

          bargraphCommitChanges();
        }
        else if(i_bargraph_step == i_step_mid) {
          // Denote that we are at the midpoint step, which is technically the endpoint for these patterns.
          BARGRAPH_STATE = BG_MID;

          // Illuminate the middle elements.
          bargraphSetElement(i_step_mid, 1);
          bargraphSetElement(i_step_mid + 1, 1);

          // Clear the next middle elements.
          bargraphSetElement(i_step_mid - 1, 0);
          bargraphSetElement(i_step_mid + 2, 0);

          bargraphCommitChanges();
        }
        else {
          // This covers all steps between the starting point and endpoint for the patterns.

          // Illuminate elements N steps from each end of the device.
          bargraphSetElement(i_bargraph_step, 1);
          bargraphSetElement(i_element_max - i_bargraph_step, 1);

          // Clear the next outer elements at N-1 steps.
          bargraphSetElement(i_bargraph_step - 1, 0);
          bargraphSetElement(i_element_max - (i_bargraph_step - 1), 0);

          // Clear the next inner elements at N+1 steps.
          if(BARGRAPH_PATTERN == BG_OUTER_INNER) {
            bargraphSetElement(i_bargraph_step + 1, 0);
            bargraphSetElement(i_element_max - (i_bargraph_step + 1), 0);
          }

          bargraphCommitChanges();
        }

        if(BARGRAPH_STATE != BG_MID) {
          // Continue the pattern until it reaches the midpoint.
          i_bargraph_step++;
        }
        else {
          // Reverse direction at the midpoint state.
          i_bargraph_step--;
        }

        // Reset timer for next iteration, with slight delay as the steps increase.
        ms_bargraph.start(i_current_delay + i_bargraph_step);
      break;

      case BG_MUSIC_VU:
        bargraphMusicVU();
      break;
    }
  }
}
