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

// Forward Declarations
void wandTipOn();
void wandTipOff();
void cyclotronSpeedUp(uint8_t i_switch);

// This function handles returning all bargraph lookup table values.
uint8_t bargraphLookupTable(uint8_t index) {
  if(BARGRAPH_TYPE == SEGMENTS_28) {
    if(b_bargraph_invert) {
      return PROGMEM_READU8(i_bargraph_invert[index]);
    }
    else {
      return PROGMEM_READU8(i_bargraph_normal[index]);
    }
  }
  else if(BARGRAPH_TYPE == SEGMENTS_30) {
    if(b_bargraph_invert) {
      return PROGMEM_READU8(i_bargraph_wamco_invert[index]);
    }
    else {
      return PROGMEM_READU8(i_bargraph_wamco_normal[index]);
    }
  }
  else {
  #ifndef ESP32
    if(b_bargraph_invert) {
      return PROGMEM_READU8(i_bargraph_5_led_invert[index]);
    }
    else {
      return PROGMEM_READU8(i_bargraph_5_led_normal[index]);
    }
  #else
    return 0; // Return 0 if in error.
  #endif
  }
}

void bargraphClearAlt() {
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    ht_bargraph.clearAll();

    i_bargraph_status_alt = 0;
  }
}

void resetBargraphSpeed() {
  // Sets the bargraph speed based on the bargraph animation type.
  switch(BARGRAPH_MODE) {
    case BARGRAPH_ORIGINAL:
      i_bargraph_multiplier_current = i_bargraph_multiplier_ramp_2021;
    break;

    case BARGRAPH_SUPER_HERO:
    default:
      i_bargraph_multiplier_current = i_bargraph_multiplier_ramp_1984;

      if(WAND_ACTION_STATUS == ACTION_OVERHEATING || (gpstarWand.getSystemMode() == MODE_ORIGINAL && WAND_STATUS == MODE_OFF)) {
        // Under these special conditions we need a faster ramp.
        i_bargraph_multiplier_current *= 2;
      }
    break;
  }
}

void wandBargraphControl(uint8_t i_t_level) {
#ifndef ESP32
  if(i_t_level > 4) {
    // On
    digitalWriteFast(bargraphLookupTable(5-1), LOW);
  }
  else {
    // Off
    digitalWriteFast(bargraphLookupTable(5-1), HIGH);
  }

  if(i_t_level > 3) {
    digitalWriteFast(bargraphLookupTable(4-1), LOW);
  }
  else {
    digitalWriteFast(bargraphLookupTable(4-1), HIGH);
  }

  if(i_t_level > 2) {
    digitalWriteFast(bargraphLookupTable(3-1), LOW);
  }
  else {
    digitalWriteFast(bargraphLookupTable(3-1), HIGH);
  }

  if(i_t_level > 1) {
    digitalWriteFast(bargraphLookupTable(2-1), LOW);
  }
  else {
    digitalWriteFast(bargraphLookupTable(2-1), HIGH);
  }

  if(i_t_level > 0) {
    digitalWriteFast(bargraphLookupTable(1-1), LOW);
  }
  else {
    digitalWriteFast(bargraphLookupTable(1-1), HIGH);
  }
#endif
}

void bargraphRamp() {
  if(BARGRAPH_TYPE == SEGMENTS_28) {
    /*
      // 28 Segment bargraph.
      Power Level 5: full: 23 - 27 (5 segments)
      Power Level 4: 3/4: 17 - 22  (6 segments)
      Power Level 3: 1/2: 12 - 16  (5 segments)
      Power Level 2: 1/4: 5 - 11   (7 segments)
      Power Level 1: none: 0 - 4   (5 segments)
    */

    switch(i_bargraph_status_alt) {
      case 0 ... 27:
        ht_bargraph.setLedNow(bargraphLookupTable(i_bargraph_status_alt));
        i_bargraph_status_alt++;

        if(i_bargraph_status_alt == 28) {
          // A little pause when we reach the top.
          ms_bargraph.start(i_bargraph_wait / 2);

          // Adjust the ramp down speed if necessary.
          if(BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
            i_bargraph_multiplier_current = i_bargraph_multiplier_ramp_2021 / 2;
          }
        }
        else {
          ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
        }
      break;

      case 28 ... 55:
        uint8_t i_tmp = i_bargraph_status_alt - (i_bargraph_segments - 3);
        i_tmp = (i_bargraph_segments - 2) - i_tmp;

        if(WAND_ACTION_STATUS == ACTION_OVERHEATING || b_pack_alarm) {
          ht_bargraph.clearLedNow(bargraphLookupTable(i_tmp));

          if(i_bargraph_status_alt == 55) {
            ms_bargraph.stop();
            b_bargraph_up = false;
            i_bargraph_status_alt = 0;
          }
          else {
            ms_bargraph.start(i_bargraph_ramp_interval_alt * 2);
            i_bargraph_status_alt++;
          }
        }
        else {
          if((gpstarWand.getPowerLevel() < MAX_POWER_LEVEL && BARGRAPH_MODE == BARGRAPH_ORIGINAL) || BARGRAPH_MODE == BARGRAPH_SUPER_HERO) {
            ht_bargraph.clearLedNow(bargraphLookupTable(i_tmp));
          }

          switch(BARGRAPH_MODE) {
            case BARGRAPH_SUPER_HERO:
              // Bargraph has ramped up and down. In 1984/1989 mode we want to start the ramping.
              if(i_bargraph_status_alt == 55) {
                ms_bargraph_alt.start(i_bargraph_wait / 2); // Start the alternate bargraph to ramp up and down continuously.
                ms_bargraph.stop();
                b_bargraph_up = true;
                i_bargraph_status_alt = 0;
                resetBargraphSpeed();
              }
              else {
                ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                i_bargraph_status_alt++;
              }
            break;

            case BARGRAPH_ORIGINAL:
              switch(gpstarWand.getPowerLevel()) {
                case LEVEL_5:
                default:
                  if(i_bargraph_status_alt == 55) {
                    ms_bargraph_alt.stop();
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 27;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 55 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                break;

                case LEVEL_4:
                  if(i_bargraph_status_alt == 32) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 22;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 32) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 55 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_3:
                  if(i_bargraph_status_alt == 38) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 16;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 38) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 55 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_2:
                  if(i_bargraph_status_alt == 43) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 11;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 43) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 55 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_1:
                  if(i_bargraph_status_alt == 50) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 4;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 50) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 55 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;
              }
            break;
          }
        }
      break;
    }
  }
  else if(BARGRAPH_TYPE == SEGMENTS_30) {
    /*
      // 30 Segment bargraph.
      Power Level 5: full: 24 - 29  (6 segments)
      Power Level 4: 3/4: 18 - 23   (6 segments)
      Power Level 3: 1/2: 12 - 17   (6 segments)
      Power Level 2: 1/4: 6 - 11    (6 segments)
      Power Level 1: none: 0 - 5    (6 segments)
    */

    switch(i_bargraph_status_alt) {
      case 0 ... 29:
        ht_bargraph.setLedNow(bargraphLookupTable(i_bargraph_status_alt));
        i_bargraph_status_alt++;

        if(i_bargraph_status_alt == 30) {
          // A little pause when we reach the top.
          ms_bargraph.start(i_bargraph_wait / 2);

          // Adjust the ramp down speed if necessary.
          if(BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
            i_bargraph_multiplier_current = i_bargraph_multiplier_ramp_2021 / 2;
          }
        }
        else {
          ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
        }
      break;

      case 30 ... 59:
        uint8_t i_tmp = i_bargraph_status_alt - (i_bargraph_segments - 1);
        i_tmp = i_bargraph_segments - i_tmp;

        if(WAND_ACTION_STATUS == ACTION_OVERHEATING || b_pack_alarm) {
            ht_bargraph.clearLedNow(bargraphLookupTable(i_tmp));

            if(i_bargraph_status_alt == 59) {
              ms_bargraph.stop();
              b_bargraph_up = false;
              i_bargraph_status_alt = 0;
            }
            else {
              ms_bargraph.start(i_bargraph_ramp_interval_alt * 2);
              i_bargraph_status_alt++;
            }
        }
        else {
          if((gpstarWand.getPowerLevel() < MAX_POWER_LEVEL && BARGRAPH_MODE == BARGRAPH_ORIGINAL) || BARGRAPH_MODE == BARGRAPH_SUPER_HERO) {
            ht_bargraph.clearLedNow(bargraphLookupTable(i_tmp));
          }

          switch(BARGRAPH_MODE) {
            case BARGRAPH_SUPER_HERO:
              // Bargraph has ramped up and down. In 1984/1989 mode we want to start the ramping.
              if(i_bargraph_status_alt == 59) {
                ms_bargraph_alt.start(i_bargraph_wait / 2); // Start the alternate bargraph to ramp up and down continuously.
                ms_bargraph.stop();
                b_bargraph_up = true;
                i_bargraph_status_alt = 0;
                resetBargraphSpeed();
              }
              else {
                ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                i_bargraph_status_alt++;
              }
            break;

            case BARGRAPH_ORIGINAL:
              switch(gpstarWand.getPowerLevel()) {
                case LEVEL_5:
                default:
                  if(i_bargraph_status_alt == 59) {
                    ms_bargraph_alt.stop();
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 29;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 59 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                break;

                case LEVEL_4:
                  if(i_bargraph_status_alt == 35) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 23;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 35) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 59 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_3:
                  if(i_bargraph_status_alt == 41) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 17;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 41) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 59 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_2:
                  if(i_bargraph_status_alt == 47) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 11;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 47) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 59 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;

                case LEVEL_1:
                  if(i_bargraph_status_alt == 53) {
                    ms_bargraph.stop();
                    b_bargraph_up = false;
                    i_bargraph_status_alt = 5;
                    resetBargraphSpeed();
                  }
                  else if(i_bargraph_status_alt > 53) {
                    ms_bargraph.stop();
                    b_bargraph_up = true;
                    i_bargraph_status_alt = 59 - i_bargraph_status_alt;
                    resetBargraphSpeed();
                  }
                  else {
                    ms_bargraph.start(i_bargraph_interval * i_bargraph_multiplier_current);
                    i_bargraph_status_alt++;
                  }
                break;
              }
            break;
          }
        }
      break;
    }
  }
#ifndef ESP32
  else {
    uint8_t t_bargraph_ramp_multiplier = 1;

    if(WAND_ACTION_STATUS == ACTION_OVERHEATING || b_pack_alarm) {
      t_bargraph_ramp_multiplier = 2;
    }

    switch(i_bargraph_status) {
      case 0:
        wandBargraphControl(1);
        ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        i_bargraph_status++;
      break;

      case 1:
        wandBargraphControl(2);
        ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        i_bargraph_status++;
      break;

      case 2:
        wandBargraphControl(3);
        ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        i_bargraph_status++;
      break;

      case 3:
        wandBargraphControl(4);
        ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        i_bargraph_status++;
      break;

      case 4:
        wandBargraphControl(5);

        if(i_bargraph_status + 1 == gpstarWand.getPowerLevel() && WAND_ACTION_STATUS != ACTION_OVERHEATING) {
          ms_bargraph.stop();
          i_bargraph_status = 0;
        }
        else {
          i_bargraph_status++;
          ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        }
      break;

      case 5:
        wandBargraphControl(4);

        if(i_bargraph_status - 1 == gpstarWand.getPowerLevel() && WAND_ACTION_STATUS != ACTION_OVERHEATING) {
          ms_bargraph.stop();
          i_bargraph_status = 0;
        }
        else {
          i_bargraph_status++;
          ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        }
      break;

      case 6:
        wandBargraphControl(3);

        if(i_bargraph_status - 3 == gpstarWand.getPowerLevel() && WAND_ACTION_STATUS != ACTION_OVERHEATING) {
          ms_bargraph.stop();
          i_bargraph_status = 0;
        }
        else {
          i_bargraph_status++;
          ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        }
      break;

      case 7:
        wandBargraphControl(2);

        if(i_bargraph_status - 5 == gpstarWand.getPowerLevel() && WAND_ACTION_STATUS != ACTION_OVERHEATING) {
          ms_bargraph.stop();
          i_bargraph_status = 0;
        }
        else {
          i_bargraph_status++;
          ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
        }
      break;

      case 8:
        wandBargraphControl(1);

        if(i_bargraph_status - 7 == gpstarWand.getPowerLevel() && WAND_ACTION_STATUS != ACTION_OVERHEATING) {
          ms_bargraph.stop();
          i_bargraph_status = 0;
        }
        else {
          ms_bargraph.start(i_bargraph_ramp_interval * t_bargraph_ramp_multiplier);
          i_bargraph_status++;
        }
      break;

      case 9:
        wandBargraphControl(0);

        ms_bargraph.stop();
        i_bargraph_status = 0;
      break;
    }
  }
#endif
}

// Returns the top segment for a given power level for the 28 or 30 segment bargraphs.
uint8_t bargraphPowerLookupTable(uint8_t index) {
  if(BARGRAPH_TYPE == SEGMENTS_28) {
    return PROGMEM_READU8(i_bargraph_power_table_28[index]);
  }
  else if(BARGRAPH_TYPE == SEGMENTS_30) {
    return PROGMEM_READU8(i_bargraph_power_table_wamco[index]);
  }
  else {
    return 1;
  }
}

// Draw the bargraph to the current power level instantly.
void bargraphRedraw() {
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    /*
      // 28 segment bargraph
      Power Level 5: full: 23 - 27  (5 segments)
      Power Level 4: 3/4: 17 - 22   (6 segments)
      Power Level 3: 1/2: 12 - 16   (5 segments)
      Power Level 2: 1/4: 5 - 11    (7 segments)
      Power Level 1: none: 0 - 4    (5 segments)
    */

    /*
      // 30 Segment bargraph.
      Power Level 5: full: 24 - 29  (6 segments)
      Power Level 4: 3/4: 18 - 23   (6 segments)
      Power Level 3: 1/2: 12 - 17   (6 segments)
      Power Level 2: 1/4: 6 - 11    (6 segments)
      Power Level 1: none: 0 - 5    (6 segments)
    */

    uint8_t i_segment_adjust = 2;

    if(BARGRAPH_TYPE == SEGMENTS_30) {
      i_segment_adjust = 0;
    }

    switch(gpstarWand.getPowerLevel()) {
      case LEVEL_1 ... LEVEL_4:
        for(uint8_t i = 0; i < i_bargraph_segments - i_segment_adjust; i++) {
          if(i <= bargraphPowerLookupTable((uint8_t)gpstarWand.getPowerLevel())) {
            ht_bargraph.setLed(bargraphLookupTable(i));
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(i));
          }
        }

        ht_bargraph.sendLed(); // Commit the changes.
        i_bargraph_status_alt = bargraphPowerLookupTable((uint8_t)gpstarWand.getPowerLevel());
      break;

      case LEVEL_5:
      default:
        for(uint8_t i = 0; i < i_bargraph_segments - i_segment_adjust; i++) {
          ht_bargraph.setLed(bargraphLookupTable(i));
        }

        ht_bargraph.sendLed(); // Commit the changes.
        i_bargraph_status_alt = i_bargraph_segments - i_segment_adjust;
      break;
    }
  }
  else {
    // Stock Hasbro bargraph control.
    switch(gpstarWand.getPowerLevel()) {
      case LEVEL_1:
        wandBargraphControl(1);
      break;

      case LEVEL_2:
        wandBargraphControl(2);
      break;

      case LEVEL_3:
        wandBargraphControl(3);
      break;

      case LEVEL_4:
        wandBargraphControl(4);
      break;

      case LEVEL_5:
      default:
        wandBargraphControl(5);
      break;
    }
  }
}

void bargraphPowerCheck() {
  // Control for the 28 and 30 segment bargraph.
  /*
    // 28 Segment bargraph.
    Power Level 5: full: 23 - 27  (5 segments)
    Power Level 4: 3/4: 17 - 22   (6 segments)
    Power Level 3: 1/2: 12 - 16   (5 segments)
    Power Level 2: 1/4: 5 - 11    (7 segments)
    Power Level 1: none: 0 - 4    (5 segments)
  */

  /*
    // 30 Segment bargraph.
    Power Level 5: full: 24 - 29  (6 segments)
    Power Level 4: 3/4: 18 - 23   (6 segments)
    Power Level 3: 1/2: 12 - 17   (6 segments)
    Power Level 2: 1/4: 6 - 11    (6 segments)
    Power Level 1: none: 0 - 5    (6 segments)
  */

  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    if(ms_bargraph_alt.justFinished()) {
      uint8_t i_segment_adjust = 2;

      if(BARGRAPH_TYPE == SEGMENTS_30) {
        i_segment_adjust = 0;
      }

      uint8_t i_bargraph_multiplier[5] = { 7, 6, 5, 4, 3 };

      if(BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
        for(uint8_t i = 0; i <= 4; i++) {
          i_bargraph_multiplier[i] = 10;
        }
      }

      if(b_bargraph_up) {
        if(i_bargraph_status_alt < i_bargraph_segments - i_segment_adjust) {
          ht_bargraph.setLedNow(bargraphLookupTable(i_bargraph_status_alt));
        }

        switch(gpstarWand.getPowerLevel()) {
          case LEVEL_1 ... LEVEL_4:
            if(i_bargraph_status_alt > bargraphPowerLookupTable((uint8_t)gpstarWand.getPowerLevel()) - 1) {
              b_bargraph_up = false;

              if(BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
                // We stop when we reach our target.
                ms_bargraph_alt.stop();
              }
              else {
                // A little pause when we reach the top.
                ms_bargraph_alt.start(i_bargraph_wait / 2);
              }
            }
            else {
              ms_bargraph_alt.start(i_bargraph_interval * i_bargraph_multiplier[(uint8_t)gpstarWand.getPowerLevel() - 1]);
            }
          break;

          case LEVEL_5:
          default:
            if(i_bargraph_status_alt > i_bargraph_segments - i_segment_adjust) {
              b_bargraph_up = false;

              i_bargraph_status_alt = i_bargraph_segments - i_segment_adjust;

              if(BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
                // We stop when we reach our target.
                ms_bargraph_alt.stop();
              }
              else {
                // A little pause when we reach the top.
                ms_bargraph_alt.start(i_bargraph_wait / 2);
              }
            }
            else {
              ms_bargraph_alt.start(i_bargraph_interval * i_bargraph_multiplier[(uint8_t)gpstarWand.getPowerLevel() - 1]);
            }
          break;
        }

        if(b_bargraph_up) {
          i_bargraph_status_alt++;
        }
      }
      else {
        if(i_bargraph_status_alt < i_bargraph_segments - i_segment_adjust) {
          ht_bargraph.clearLedNow(bargraphLookupTable(i_bargraph_status_alt));
        }

        if(i_bargraph_status_alt == 0) {
          b_bargraph_up = true;

          // A little pause when we reach the bottom.
          ms_bargraph_alt.start(i_bargraph_wait / 2);
        }
        else {
          i_bargraph_status_alt--;

          uint8_t i_bargraph_power_lookup_adjust = 1;

          if(BARGRAPH_TYPE == SEGMENTS_30) {
            i_bargraph_power_lookup_adjust = 0;
          }

          switch(gpstarWand.getPowerLevel()) {
            case LEVEL_1 ... LEVEL_4:
              if(BARGRAPH_MODE == BARGRAPH_ORIGINAL && i_bargraph_status_alt < bargraphPowerLookupTable((uint8_t)gpstarWand.getPowerLevel()) + i_bargraph_power_lookup_adjust) {
                // We stop when we reach our target.
                ms_bargraph_alt.stop();
              }
              else {
                ms_bargraph_alt.start(i_bargraph_interval * i_bargraph_multiplier[(uint8_t)gpstarWand.getPowerLevel() - 1]);
              }
            break;

            case LEVEL_5:
            default:
              if(BARGRAPH_MODE == BARGRAPH_ORIGINAL && i_bargraph_status_alt < i_bargraph_segments - i_segment_adjust) {
                // We stop when we reach our target.
                ms_bargraph_alt.stop();
              }
              else {
                ms_bargraph_alt.start(i_bargraph_interval * i_bargraph_multiplier[(uint8_t)gpstarWand.getPowerLevel() - 1]);
              }
            break;
          }
        }
      }
    }
  }
  else {
    // Stock Hasbro bargraph control.
    switch(gpstarWand.getPowerLevel()) {
      case LEVEL_1:
        wandBargraphControl(1);
      break;

      case LEVEL_2:
        wandBargraphControl(2);
      break;

      case LEVEL_3:
        wandBargraphControl(3);
      break;

      case LEVEL_4:
        wandBargraphControl(4);
      break;

      case LEVEL_5:
      default:
        wandBargraphControl(5);
      break;
    }
  }
}

// Afterlife and Frozen Empire mode for the 28 and 30 segment bargraph.
// Checks if we ramp up or down when changing power levels.
// Forces the bargraph to redraw itself to the current power level.
void bargraphPowerCheck2021Alt(bool b_override) {
  if((WAND_ACTION_STATUS != ACTION_FIRING && WAND_ACTION_STATUS != ACTION_SETTINGS && WAND_ACTION_STATUS != ACTION_OVERHEATING) || b_override) {
    if(gpstarWand.getPowerLevel() != gpstarWand.getPreviousPowerLevel() || b_override) {
      if(gpstarWand.getPowerLevel() > gpstarWand.getPreviousPowerLevel()) {
        b_bargraph_up = true;
      }
      else {
        b_bargraph_up = false;
      }

      switch(gpstarWand.getPowerLevel()) {
        case LEVEL_5:
        default:
          ms_bargraph_alt.start(i_bargraph_wait / 3);
        break;

        case LEVEL_4:
          ms_bargraph_alt.start(i_bargraph_wait / 4);
        break;

        case LEVEL_3:
          ms_bargraph_alt.start(i_bargraph_wait / 5);
        break;

        case LEVEL_2:
          ms_bargraph_alt.start(i_bargraph_wait / 6);
        break;

        case LEVEL_1:
          ms_bargraph_alt.start(i_bargraph_wait / 7);
        break;
      }
    }
  }
}

// Fully lights up the bargraph.
void bargraphFull() {
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    uint8_t i_segment_adjust = 2;

    if(BARGRAPH_TYPE == SEGMENTS_30) {
      i_segment_adjust = 0;
    }

    for(uint8_t i = 0; i < i_bargraph_segments - i_segment_adjust; i++) {
      ht_bargraph.setLed(bargraphLookupTable(i));
    }

    ht_bargraph.sendLed(); // Commit the changes.
  }
  else {
    wandBargraphControl(5);
  }
}

void prepBargraphRampDown() {
  uint8_t i_segment_adjust = 2;
  if(BARGRAPH_TYPE == SEGMENTS_30) {
    i_segment_adjust = 0;
  }

  // Reset some bargraph levels before we ramp the bargraph down.
  i_bargraph_status_alt = i_bargraph_segments - i_segment_adjust; // For 28 and 30 segment bargraph
  i_bargraph_status = i_bargraph_segments_5_led; // For Hasbro 5 LED bargraph.

  bargraphFull();

  ms_bargraph.start(i_bargraph_ramp_interval);

  // Prepare to make the bargraph ramp down now.
  bargraphRamp();
}

void prepBargraphRampUp() {
  bargraphClearAlt();

  ms_settings_blink.stop();

  // Prepare a few things before ramping the bargraph back up from a full ramp down.
  if(!b_overheat_bargraph_blink) {
    resetBargraphSpeed();

    // If using the 28 and 30 segment bargraph, in Afterlife, we need to redraw the segments.
    // 1984/1989 years will go in to a auto ramp and do not need a manual refresh.
    if((BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) && BARGRAPH_MODE == BARGRAPH_ORIGINAL) {
      bargraphPowerCheck2021Alt(false);
    }

    bargraphRamp();
  }
}

// This is the Super Hero bargraph firing animation. Ramping up and down from the middle to the top/bottom and back to the middle again.
void bargraphSuperHeroRampFiringAnimation() {
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    if(BARGRAPH_TYPE == SEGMENTS_30) {
      switch(i_bargraph_status_alt) {
        case 0:
          ht_bargraph.setLed(bargraphLookupTable(14));
          ht_bargraph.setLed(bargraphLookupTable(15));

          i_bargraph_status_alt++;

          if(!b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(13));
            ht_bargraph.clearLed(bargraphLookupTable(16));
          }

          b_bargraph_up = true;

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 1:
          ht_bargraph.setLed(bargraphLookupTable(13));
          ht_bargraph.setLed(bargraphLookupTable(16));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(14));
            ht_bargraph.clearLed(bargraphLookupTable(15));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(12));
            ht_bargraph.clearLed(bargraphLookupTable(17));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 2:
          ht_bargraph.setLed(bargraphLookupTable(12));
          ht_bargraph.setLed(bargraphLookupTable(17));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(13));
            ht_bargraph.clearLed(bargraphLookupTable(16));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(11));
            ht_bargraph.clearLed(bargraphLookupTable(18));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 3:
          ht_bargraph.setLed(bargraphLookupTable(11));
          ht_bargraph.setLed(bargraphLookupTable(18));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(12));
            ht_bargraph.clearLed(bargraphLookupTable(17));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(10));
            ht_bargraph.clearLed(bargraphLookupTable(19));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 4:
          ht_bargraph.setLed(bargraphLookupTable(10));
          ht_bargraph.setLed(bargraphLookupTable(19));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(11));
            ht_bargraph.clearLed(bargraphLookupTable(18));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(9));
            ht_bargraph.clearLed(bargraphLookupTable(20));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 5:
          ht_bargraph.setLed(bargraphLookupTable(9));
          ht_bargraph.setLed(bargraphLookupTable(20));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(10));
            ht_bargraph.clearLed(bargraphLookupTable(19));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(8));
            ht_bargraph.clearLed(bargraphLookupTable(21));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 6:
          ht_bargraph.setLed(bargraphLookupTable(8));
          ht_bargraph.setLed(bargraphLookupTable(21));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(9));
            ht_bargraph.clearLed(bargraphLookupTable(20));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(7));
            ht_bargraph.clearLed(bargraphLookupTable(22));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 7:
          ht_bargraph.setLed(bargraphLookupTable(7));
          ht_bargraph.setLed(bargraphLookupTable(22));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(8));
            ht_bargraph.clearLed(bargraphLookupTable(21));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(6));
            ht_bargraph.clearLed(bargraphLookupTable(23));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 8:
          ht_bargraph.setLed(bargraphLookupTable(6));
          ht_bargraph.setLed(bargraphLookupTable(23));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(7));
            ht_bargraph.clearLed(bargraphLookupTable(22));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(5));
            ht_bargraph.clearLed(bargraphLookupTable(24));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 9:
          ht_bargraph.setLed(bargraphLookupTable(5));
          ht_bargraph.setLed(bargraphLookupTable(24));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(6));
            ht_bargraph.clearLed(bargraphLookupTable(23));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(4));
            ht_bargraph.clearLed(bargraphLookupTable(25));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 10:
          ht_bargraph.setLed(bargraphLookupTable(4));
          ht_bargraph.setLed(bargraphLookupTable(25));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(5));
            ht_bargraph.clearLed(bargraphLookupTable(24));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(3));
            ht_bargraph.clearLed(bargraphLookupTable(26));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 11:
          ht_bargraph.setLed(bargraphLookupTable(3));
          ht_bargraph.setLed(bargraphLookupTable(26));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(4));
            ht_bargraph.clearLed(bargraphLookupTable(25));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(2));
            ht_bargraph.clearLed(bargraphLookupTable(27));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 12:
          ht_bargraph.setLed(bargraphLookupTable(2));
          ht_bargraph.setLed(bargraphLookupTable(27));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(3));
            ht_bargraph.clearLed(bargraphLookupTable(26));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(1));
            ht_bargraph.clearLed(bargraphLookupTable(28));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 13:
          ht_bargraph.setLed(bargraphLookupTable(1));
          ht_bargraph.setLed(bargraphLookupTable(28));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(2));
            ht_bargraph.clearLed(bargraphLookupTable(27));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(0));
            ht_bargraph.clearLed(bargraphLookupTable(29));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 14:
          ht_bargraph.setLed(bargraphLookupTable(0));
          ht_bargraph.setLed(bargraphLookupTable(29));

          ht_bargraph.clearLed(bargraphLookupTable(1));
          ht_bargraph.clearLed(bargraphLookupTable(28));

          i_bargraph_status_alt--;

          b_bargraph_up = false;

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        default:
          // We should not be here. Do nothing.
        break;
      }
    }
    else {
      switch(i_bargraph_status_alt) {
        case 0:
          ht_bargraph.setLed(bargraphLookupTable(13));
          ht_bargraph.setLed(bargraphLookupTable(14));

          i_bargraph_status_alt++;

          if(!b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(12));
            ht_bargraph.clearLed(bargraphLookupTable(15));
          }

          b_bargraph_up = true;

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 1:
          ht_bargraph.setLed(bargraphLookupTable(12));
          ht_bargraph.setLed(bargraphLookupTable(15));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(13));
            ht_bargraph.clearLed(bargraphLookupTable(14));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(11));
            ht_bargraph.clearLed(bargraphLookupTable(16));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 2:
          ht_bargraph.setLed(bargraphLookupTable(11));
          ht_bargraph.setLed(bargraphLookupTable(16));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(12));
            ht_bargraph.clearLed(bargraphLookupTable(15));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(10));
            ht_bargraph.clearLed(bargraphLookupTable(17));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 3:
          ht_bargraph.setLed(bargraphLookupTable(10));
          ht_bargraph.setLed(bargraphLookupTable(17));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(11));
            ht_bargraph.clearLed(bargraphLookupTable(16));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(9));
            ht_bargraph.clearLed(bargraphLookupTable(18));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 4:
          ht_bargraph.setLed(bargraphLookupTable(9));
          ht_bargraph.setLed(bargraphLookupTable(18));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(10));
            ht_bargraph.clearLed(bargraphLookupTable(17));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(8));
            ht_bargraph.clearLed(bargraphLookupTable(19));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 5:
          ht_bargraph.setLed(bargraphLookupTable(8));
          ht_bargraph.setLed(bargraphLookupTable(19));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(9));
            ht_bargraph.clearLed(bargraphLookupTable(18));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(7));
            ht_bargraph.clearLed(bargraphLookupTable(20));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 6:
          ht_bargraph.setLed(bargraphLookupTable(7));
          ht_bargraph.setLed(bargraphLookupTable(20));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(8));
            ht_bargraph.clearLed(bargraphLookupTable(19));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(6));
            ht_bargraph.clearLed(bargraphLookupTable(21));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 7:
          ht_bargraph.setLed(bargraphLookupTable(6));
          ht_bargraph.setLed(bargraphLookupTable(21));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(7));
            ht_bargraph.clearLed(bargraphLookupTable(20));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(5));
            ht_bargraph.clearLed(bargraphLookupTable(22));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 8:
          ht_bargraph.setLed(bargraphLookupTable(5));
          ht_bargraph.setLed(bargraphLookupTable(22));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(6));
            ht_bargraph.clearLed(bargraphLookupTable(21));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(4));
            ht_bargraph.clearLed(bargraphLookupTable(23));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 9:
          ht_bargraph.setLed(bargraphLookupTable(4));
          ht_bargraph.setLed(bargraphLookupTable(23));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(5));
            ht_bargraph.clearLed(bargraphLookupTable(22));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(3));
            ht_bargraph.clearLed(bargraphLookupTable(24));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 10:
          ht_bargraph.setLed(bargraphLookupTable(3));
          ht_bargraph.setLed(bargraphLookupTable(24));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(4));
            ht_bargraph.clearLed(bargraphLookupTable(23));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(2));
            ht_bargraph.clearLed(bargraphLookupTable(25));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 11:
          ht_bargraph.setLed(bargraphLookupTable(2));
          ht_bargraph.setLed(bargraphLookupTable(25));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(3));
            ht_bargraph.clearLed(bargraphLookupTable(24));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(1));
            ht_bargraph.clearLed(bargraphLookupTable(26));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOff();
        break;

        case 12:
          ht_bargraph.setLed(bargraphLookupTable(1));
          ht_bargraph.setLed(bargraphLookupTable(26));

          if(b_bargraph_up) {
            ht_bargraph.clearLed(bargraphLookupTable(2));
            ht_bargraph.clearLed(bargraphLookupTable(25));

            i_bargraph_status_alt++;
          }
          else {
            ht_bargraph.clearLed(bargraphLookupTable(0));
            ht_bargraph.clearLed(bargraphLookupTable(27));

            i_bargraph_status_alt--;
          }

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        case 13:
          ht_bargraph.setLed(bargraphLookupTable(0));
          ht_bargraph.setLed(bargraphLookupTable(27));

          ht_bargraph.clearLed(bargraphLookupTable(1));
          ht_bargraph.clearLed(bargraphLookupTable(26));

          i_bargraph_status_alt--;

          b_bargraph_up = false;

          ht_bargraph.sendLed(); // Commit the changes.
          wandTipOn();
        break;

        default:
          // We should not be here. Do nothing.
        break;
      }
    }
  }
#ifndef ESP32
  else {
    // Hasbro 5 LED Bargraph.
    switch(i_bargraph_status) {
      case 1:
        digitalWriteFast(bargraphLookupTable(1-1), LOW);
        digitalWriteFast(bargraphLookupTable(2-1), HIGH);
        digitalWriteFast(bargraphLookupTable(3-1), HIGH);
        digitalWriteFast(bargraphLookupTable(4-1), HIGH);
        digitalWriteFast(bargraphLookupTable(5-1), LOW);
        i_bargraph_status++;

        wandTipOn();
      break;

      case 2:
        digitalWriteFast(bargraphLookupTable(1-1), HIGH);
        digitalWriteFast(bargraphLookupTable(2-1), LOW);
        digitalWriteFast(bargraphLookupTable(3-1), HIGH);
        digitalWriteFast(bargraphLookupTable(4-1), LOW);
        digitalWriteFast(bargraphLookupTable(5-1), HIGH);
        i_bargraph_status++;

        wandTipOff();
      break;

      case 3:
        digitalWriteFast(bargraphLookupTable(1-1), HIGH);
        digitalWriteFast(bargraphLookupTable(2-1), HIGH);
        digitalWriteFast(bargraphLookupTable(3-1), LOW);
        digitalWriteFast(bargraphLookupTable(4-1), HIGH);
        digitalWriteFast(bargraphLookupTable(5-1), HIGH);
        i_bargraph_status++;

        wandTipOn();
      break;

      case 4:
        digitalWriteFast(bargraphLookupTable(1-1), HIGH);
        digitalWriteFast(bargraphLookupTable(2-1), LOW);
        digitalWriteFast(bargraphLookupTable(3-1), HIGH);
        digitalWriteFast(bargraphLookupTable(4-1), LOW);
        digitalWriteFast(bargraphLookupTable(5-1), HIGH);
        i_bargraph_status++;

        wandTipOff();
      break;

      case 5:
        digitalWriteFast(bargraphLookupTable(1-1), LOW);
        digitalWriteFast(bargraphLookupTable(2-1), HIGH);
        digitalWriteFast(bargraphLookupTable(3-1), HIGH);
        digitalWriteFast(bargraphLookupTable(4-1), HIGH);
        digitalWriteFast(bargraphLookupTable(5-1), LOW);
        i_bargraph_status = 1;

        wandTipOn();
      break;
    }
  }
#endif
}

// This is the Mode Original bargraph firing animation. The top portion fluctuates during firing and becomes more erratic the longer firing continues.
void bargraphModeOriginalRampFiringAnimation() {
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    /*
      // For 28 Segments
      Power Level 5: full: 23 - 27  (5 segments)
      Power Level 4: 3/4: 17 - 22   (6 segments)
      Power Level 3: 1/2: 12 - 16   (5 segments)
      Power Level 2: 1/4: 5 - 11    (7 segments)
      Power Level 1: none: 0 - 4    (5 segments)
    */

    /*
      // 30 Segment bargraph.
      Power Level 5: full: 24 - 29  (6 segments)
      Power Level 4: 3/4: 18 - 23   (6 segments)
      Power Level 3: 1/2: 12 - 17   (6 segments)
      Power Level 2: 1/4: 6 - 11    (6 segments)
      Power Level 1: none: 0 - 5    (6 segments)
    */

    uint8_t i_segment_adjust = 2;

    if(BARGRAPH_TYPE == SEGMENTS_30) {
      i_segment_adjust = 0;
    }

    // When firing starts, i_bargraph_status_alt resets to 0 in modeFireStart();
    if(i_bargraph_status_alt == 0) {
      // Set our target.
      switch(gpstarWand.getPowerLevel()) {
        case LEVEL_5:
        default:
          i_bargraph_status_alt = random(18, i_bargraph_segments - i_segment_adjust);
        break;

        case LEVEL_4:
          i_bargraph_status_alt = random(13, 25);
        break;

        case LEVEL_3:
          i_bargraph_status_alt = random(9, 19);
        break;

        case LEVEL_2:
          i_bargraph_status_alt = random(3, 13);
        break;

        case LEVEL_1:
          // Not used in MODE_ORIGINAL.
          //i_bargraph_status_alt = random(0, 6);
        break;
      }
    }

    bool b_tmp_down = true;

    for(uint8_t i = 0; i < i_bargraph_segments - i_segment_adjust; i++) {
      if(!ht_bargraph.getLed(bargraphLookupTable(i)) && i < i_bargraph_status_alt) {
        b_tmp_down = false;
        break;
      }
    }

    switch(gpstarWand.getPowerLevel()) {
      case LEVEL_5:
      default:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments - (i_segment_adjust + 1); i >= i_bargraph_status_alt; i--) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(6, i_bargraph_segments - i_segment_adjust);
                break;

                case 4:
                  i_bargraph_status_alt = random(9, i_bargraph_segments - i_segment_adjust);
                break;

                case 3:
                  i_bargraph_status_alt = random(12, i_bargraph_segments - i_segment_adjust);
                break;

                case 2:
                  i_bargraph_status_alt = random(15, i_bargraph_segments - i_segment_adjust);
                break;

                case 1:
                default:
                  i_bargraph_status_alt = random(18, i_bargraph_segments - i_segment_adjust);
                break;
              }
            }

            if(ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.clearLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status_alt; i++) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(8, i_bargraph_segments - i_segment_adjust);
                break;

                case 4:
                  i_bargraph_status_alt = random(12, i_bargraph_segments - i_segment_adjust);
                break;

                case 3:
                  i_bargraph_status_alt = random(14, i_bargraph_segments - i_segment_adjust);
                break;

                case 2:
                  i_bargraph_status_alt = random(16, i_bargraph_segments - i_segment_adjust);
                break;

                case 1:
                  i_bargraph_status_alt = random(18, i_bargraph_segments - i_segment_adjust);
                break;

                default:
                  i_bargraph_status_alt = random(0, i_bargraph_segments - i_segment_adjust);
                break;
              }
            }

            if(!ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.setLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
      break;

      case LEVEL_4:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = 25; i >= i_bargraph_status_alt; i--) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 25);
                break;

                case 4:
                  i_bargraph_status_alt = random(4, 25);
                break;

                case 3:
                  i_bargraph_status_alt = random(7, 25);
                break;

                case 2:
                  i_bargraph_status_alt = random(10, 25);
                break;

                case 1:
                  i_bargraph_status_alt = random(13, 25);
                break;

                default:
                  i_bargraph_status_alt = random(0, 25);
                break;
              }
            }

            if(ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.clearLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status_alt; i++) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 25);
                break;

                case 4:
                  i_bargraph_status_alt = random(4, 25);
                break;

                case 3:
                  i_bargraph_status_alt = random(7, 25);
                break;

                case 2:
                  i_bargraph_status_alt = random(10, 25);
                break;

                case 1:
                  i_bargraph_status_alt = random(13, 25);
                break;

                default:
                  i_bargraph_status_alt = random(0, 25);
                break;
              }
            }

            if(!ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.setLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
      break;

      case LEVEL_3:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = 19; i >= i_bargraph_status_alt; i--) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 19);
                break;

                case 4:
                  i_bargraph_status_alt = random(3, 19);
                break;

                case 3:
                  i_bargraph_status_alt = random(5, 19);
                break;

                case 2:
                  i_bargraph_status_alt = random(7, 19);
                break;

                case 1:
                  i_bargraph_status_alt = random(9, 19);
                break;

                default:
                  i_bargraph_status_alt = random(0, 19);
                break;
              }
            }

            if(ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.clearLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status_alt; i++) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 19);
                break;

                case 4:
                  i_bargraph_status_alt = random(3, 19);
                break;

                case 3:
                  i_bargraph_status_alt = random(5, 19);
                break;

                case 2:
                  i_bargraph_status_alt = random(7, 19);
                break;

                case 1:
                  i_bargraph_status_alt = random(9, 19);
                break;

                default:
                  i_bargraph_status_alt = random(0, 19);
                break;
              }
            }

            if(!ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.setLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
      break;

      case LEVEL_2:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = 13; i >= i_bargraph_status_alt; i--) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 13);
                break;

                case 4:
                  i_bargraph_status_alt = random(2, 13);
                break;

                case 3:
                case 2:
                case 1:
                  i_bargraph_status_alt = random(3, 13);
                break;

                default:
                  i_bargraph_status_alt = random(0, 13);
                break;
              }
            }

            if(ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.clearLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status_alt; i++) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(1, 13);
                break;

                case 4:
                  i_bargraph_status_alt = random(2, 13);
                break;

                case 3:
                case 2:
                case 1:
                  i_bargraph_status_alt = random(3, 13);
                break;

                default:
                  i_bargraph_status_alt = random(0, 13);
                break;
              }
            }

            if(!ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.setLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
      break;

      case LEVEL_1:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = 7; i >= i_bargraph_status_alt; i--) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(0, 10);
                break;

                case 4:
                  i_bargraph_status_alt = random(0, 9);
                break;

                case 3:
                case 2:
                case 1:
                  i_bargraph_status_alt = random(0, 8);
                break;

                default:
                  i_bargraph_status_alt = random(0, 7);
                break;
              }
            }

            if(ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.clearLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status_alt; i++) {
            if(i_bargraph_status_alt == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status_alt = random(0, 10);
                break;

                case 4:
                  i_bargraph_status_alt = random(0, 9);
                break;

                case 3:
                case 2:
                case 1:
                  i_bargraph_status_alt = random(0, 8);
                break;

                default:
                  i_bargraph_status_alt = random(0, 7);
                break;
              }
            }

            if(!ht_bargraph.getLed(bargraphLookupTable(i))) {
              ht_bargraph.setLed(bargraphLookupTable(i));

              break;
            }
          }

          ht_bargraph.sendLed(); // Commit the changes.
        }
      break;
    }
  }
  else {
    // When firing starts, i_bargraph_status resets to 0 in modeFireStart();
    if(i_bargraph_status == 0) {
      // Set our target.
      switch(gpstarWand.getPowerLevel()) {
        case LEVEL_5:
        default:
          i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
        break;

        case LEVEL_4:
          i_bargraph_status = random(2, i_bargraph_segments_5_led);
        break;

        case LEVEL_3:
          i_bargraph_status = random(1, i_bargraph_segments_5_led - 1);
        break;

        case LEVEL_2:
          i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
        break;

        case LEVEL_1:
          i_bargraph_status = random(0, i_bargraph_segments_5_led - 3);
        break;
      }
    }

    bool b_tmp_down = true;

    for(uint8_t i = 0; i < i_bargraph_segments_5_led; i++) {
      if(digitalReadFast(bargraphLookupTable(i)) == HIGH && i <= i_bargraph_status) {
        b_tmp_down = false;
        break;
      }
    }

    switch(gpstarWand.getPowerLevel()) {
      case LEVEL_5:
      default:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments_5_led; i >= i_bargraph_status; i--) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;
              }
            }


            if(digitalReadFast(bargraphLookupTable(i-1)) == LOW) {
              wandBargraphControl(i-1);
              break;
            }
          }
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status; i++) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i)) == HIGH) {
              wandBargraphControl(i+1);
              break;
            }
          }
        }
      break;

      case LEVEL_4:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments_5_led; i >= i_bargraph_status; i--) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;
              }
            }


            if(digitalReadFast(bargraphLookupTable(i-1)) == LOW) {
              wandBargraphControl(i-1);
              break;
            }
          }
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status; i++) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(2, i_bargraph_segments_5_led + 1);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i)) == HIGH) {
              wandBargraphControl(i+1);
              break;
            }
          }
        }
      break;

      case LEVEL_3:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments_5_led; i >= i_bargraph_status; i--) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led - 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led - 1);
                break;
              }
            }


            if(digitalReadFast(bargraphLookupTable(i-1)) == LOW) {
              wandBargraphControl(i-1);
              break;
            }
          }
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status; i++) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led - 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led - 1);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i)) == HIGH) {
              wandBargraphControl(i+1);
              break;
            }
          }
        }
      break;

      case LEVEL_2:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments_5_led; i >= i_bargraph_status; i--) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 1:
                default:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;
              }
            }


            if(digitalReadFast(bargraphLookupTable(i-1)) == LOW) {
              wandBargraphControl(i-1);
              break;
            }
          }
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status; i++) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(1, i_bargraph_segments_5_led + 1);
                break;

                case 2:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;

                case 1:
                default:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i)) == HIGH) {
              wandBargraphControl(i+1);
              break;
            }
          }
        }
      break;

      case LEVEL_1:
        if(b_tmp_down) {
          // Moving down.
          for(uint8_t i = i_bargraph_segments_5_led; i >= i_bargraph_status; i--) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led);
                break;

                case 2:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;

                case 1:
                default:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i-1)) == LOW) {
              wandBargraphControl(i-1);
              break;
            }
          }
        }
        else {
          // Need to move up.
          for(uint8_t i = 0; i <= i_bargraph_status; i++) {
            if(i_bargraph_status == i) {
              switch(i_cyclotron_multiplier) {
                case 5:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 4:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led + 1);
                break;

                case 3:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led);
                break;

                case 2:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;

                case 1:
                default:
                  i_bargraph_status = random(0, i_bargraph_segments_5_led - 2);
                break;
              }
            }

            if(digitalReadFast(bargraphLookupTable(i)) == HIGH) {
              wandBargraphControl(i+1);
              break;
            }
          }
        }
      break;
    }
  }
}

// Bargraph ramping during firing.
// Optional barrel LED tip strobing is controlled from here to give it a ramp effect if the Proton Pack and Neutrona Wand are going to overheat.
void bargraphRampFiring() {
  switch(BARGRAPH_FIRING_ANIMATION) {
    case BARGRAPH_ANIMATION_SUPER_HERO:
      bargraphSuperHeroRampFiringAnimation();
    break;
    case BARGRAPH_ANIMATION_ORIGINAL:
    default:
      bargraphModeOriginalRampFiringAnimation();

      // Strobe the optional tip light on even barrel LED numbers.
      if((i_barrel_light & 0x01) == 0) {
        wandTipOn();
      }
      else {
        wandTipOff();
      }
    break;
  }

  uint8_t i_ramp_interval = i_bargraph_ramp_interval;

  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    // Switch to a different ramp speed if using the 28 or 30 segment bargraph.
    i_ramp_interval = i_bargraph_ramp_interval_alt;
  }

  // If in a power level on the wand that can overheat, change the speed of the bargraph ramp during firing based on time remaining before we overheat.
  if(ms_overheat_initiate.isRunning()) {
    if(ms_overheat_initiate.remaining() < i_ms_overheat_initiate[(uint8_t)gpstarWand.getPowerLevel() - 1] / 6) {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ms_bargraph_firing.start((i_ramp_interval / 8) + 2); // 7ms per segment
      }
      else {
        ms_bargraph_firing.start(i_ramp_interval / 5); // 24ms per LED
      }

      cyclotronSpeedUp(6);
    }
    else if(ms_overheat_initiate.remaining() < i_ms_overheat_initiate[(uint8_t)gpstarWand.getPowerLevel() - 1] / 5) {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ms_bargraph_firing.start((i_ramp_interval / 8) + 4); // 9ms per segment
      }
      else {
        ms_bargraph_firing.start(i_ramp_interval / 4); // 30ms per LED
      }

      cyclotronSpeedUp(5);
    }
    else if(ms_overheat_initiate.remaining() < i_ms_overheat_initiate[(uint8_t)gpstarWand.getPowerLevel() - 1] / 4) {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ms_bargraph_firing.start((i_ramp_interval / 4) + 1); // 11ms per segment
      }
      else {
        ms_bargraph_firing.start(i_ramp_interval / 3); // 40ms per LED
      }

      cyclotronSpeedUp(4);
    }
    else if(ms_overheat_initiate.remaining() < i_ms_overheat_initiate[(uint8_t)gpstarWand.getPowerLevel() - 1] / 3) {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ms_bargraph_firing.start((i_ramp_interval / 4) + 3); // 13ms per segment
      }
      else {
        ms_bargraph_firing.start((i_ramp_interval / 2) - 10); // 50ms per LED
      }

      cyclotronSpeedUp(3);
    }
    else if(ms_overheat_initiate.remaining() < i_ms_overheat_initiate[(uint8_t)gpstarWand.getPowerLevel() - 1] / 2) {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        ms_bargraph_firing.start((i_ramp_interval / 4) + 5); // 15ms per segment
      }
      else {
        ms_bargraph_firing.start(i_ramp_interval / 2); // 60ms per LED
      }

      cyclotronSpeedUp(2);
    }
    else {
      if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
        switch(gpstarWand.getPowerLevel()) {
          case LEVEL_5:
          default:
            ms_bargraph_firing.start((i_ramp_interval / 2) - 5); // 15ms per segment
          break;

          case LEVEL_4:
            ms_bargraph_firing.start(i_ramp_interval / 2); // 20ms per segment
          break;

          case LEVEL_3:
            ms_bargraph_firing.start((i_ramp_interval / 2) + 5); // 25ms per segment
          break;

          case LEVEL_2:
            ms_bargraph_firing.start((i_ramp_interval / 2) + 10); // 30ms per segment
          break;

          case LEVEL_1:
            ms_bargraph_firing.start((i_ramp_interval / 2) + 15); // 35ms per segment
          break;
        }
      }
      else {
        if(BARGRAPH_FIRING_ANIMATION == BARGRAPH_ANIMATION_ORIGINAL) {
          switch(gpstarWand.getPowerLevel()) {
            case LEVEL_5:
            default:
              ms_bargraph_firing.start(i_ramp_interval / 2); // 60ms per LED
            break;

            case LEVEL_4:
              ms_bargraph_firing.start((i_ramp_interval / 2) + 30); // 90ms per LED
            break;

            case LEVEL_3:
              ms_bargraph_firing.start(i_ramp_interval); // 120ms per LED
            break;

            case LEVEL_2:
              ms_bargraph_firing.start(i_ramp_interval * 2); // 240ms per LED
            break;

            case LEVEL_1:
              ms_bargraph_firing.start(i_ramp_interval * 3); // 360ms per LED
            break;
          }
        }
        else {
          ms_bargraph_firing.start(i_ramp_interval / 2); // 60ms per LED
        }
      }

      i_cyclotron_multiplier = 1;
    }
  }
  else {
    if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
      switch(gpstarWand.getPowerLevel()) {
        case LEVEL_5:
        default:
          ms_bargraph_firing.start((i_ramp_interval / 2) - 7); // 13ms per segment
        break;

        case LEVEL_4:
          ms_bargraph_firing.start((i_ramp_interval / 2) - 3); // 15ms per segment
        break;

        case LEVEL_3:
          ms_bargraph_firing.start(i_ramp_interval / 2); // 20ms per segment
        break;

        case LEVEL_2:
          ms_bargraph_firing.start((i_ramp_interval / 2) + 7); // 25ms per segment
        break;

        case LEVEL_1:
          ms_bargraph_firing.start((i_ramp_interval / 2) + 12); // 30ms per segment
        break;
      }
    }
    else {
      if(BARGRAPH_FIRING_ANIMATION == BARGRAPH_ANIMATION_ORIGINAL) {
        switch(gpstarWand.getPowerLevel()) {
          case LEVEL_5:
          default:
            ms_bargraph_firing.start(i_ramp_interval / 2); // 60ms per LED
          break;

          case LEVEL_4:
            ms_bargraph_firing.start((i_ramp_interval / 2) + 30); // 90ms per LED
          break;

          case LEVEL_3:
            ms_bargraph_firing.start(i_ramp_interval); // 120ms per LED
          break;

          case LEVEL_2:
            ms_bargraph_firing.start(i_ramp_interval * 2); // 240ms per LED
          break;

          case LEVEL_1:
            ms_bargraph_firing.start(i_ramp_interval * 3); // 360ms per LED
          break;
        }
      }
      else {
        ms_bargraph_firing.start(i_ramp_interval / 2); // 60ms per LED
      }
    }
  }
}

void bargraphYearModeUpdate() {
  // Set the bargraph settings based on data saved in the EEPROM.
  switch(BARGRAPH_MODE_EEPROM) {
    case BARGRAPH_EEPROM_ORIGINAL:
      BARGRAPH_MODE = BARGRAPH_ORIGINAL;
    break;

    case BARGRAPH_EEPROM_SUPER_HERO:
      BARGRAPH_MODE = BARGRAPH_SUPER_HERO;
    break;

    case BARGRAPH_EEPROM_DEFAULT:
    default:
      switch(gpstarWand.getSystemMode()) {
        case MODE_ORIGINAL:
          BARGRAPH_MODE = BARGRAPH_ORIGINAL;
        break;

        case MODE_SUPER_HERO:
        default:
          switch(getNeutronaWandYearMode()) {
            case SYSTEM_1984:
            case SYSTEM_1989:
              BARGRAPH_MODE = BARGRAPH_SUPER_HERO;
            break;

            case SYSTEM_AFTERLIFE:
            case SYSTEM_FROZEN_EMPIRE:
            default:
              BARGRAPH_MODE = BARGRAPH_ORIGINAL;
            break;
          }
        break;
      }
    break;
  }

  // Set the bargraph firing animation settings based on data saved in the EEPROM.
  switch(BARGRAPH_EEPROM_FIRING_ANIMATION) {
    case BARGRAPH_EEPROM_ANIMATION_SUPER_HERO:
      BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_SUPER_HERO;
    break;

    case BARGRAPH_EEPROM_ANIMATION_ORIGINAL:
      BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_ORIGINAL;
    break;

    case BARGRAPH_EEPROM_ANIMATION_DEFAULT:
    default:
      switch(gpstarWand.getSystemMode()) {
        case MODE_ORIGINAL:
          BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_ORIGINAL;
        break;

        case MODE_SUPER_HERO:
        default:
          BARGRAPH_FIRING_ANIMATION = BARGRAPH_ANIMATION_SUPER_HERO;
        break;
      }
    break;
  }

  // Set the bargraph speed.
  resetBargraphSpeed();
}

/*
 * Music VU Bar Meter Display Functions (Phase 2)
 * 
 * These functions map normalized VU levels (0-255) to bargraph segments/LEDs.
 * They respect the bargraph inversion setting and work with both Hasbro 5-LED
 * and HT16K33 segment modes (28/30).
 */

void bargraphMusicVU5LED() {
  /*
   * For 5-LED (Hasbro) bargraph mode.
   * Maps normalized VU (0-255) to 5 discrete levels (0-5 LEDs on).
   * Level 1-5: Light up LED 1 through LED 5 sequentially.
   */
  
  // Calculate which LED level to display (0-5)
  // 0-51: 0 LEDs
  // 52-102: 1 LED
  // 103-153: 2 LEDs
  // 154-204: 3 LEDs
  // 205-255: 4-5 LEDs
  uint8_t i_target_level = (vuMeter->getLevel() + 25) / 51; // Round to nearest 5th
  if(i_target_level > 5) {
    i_target_level = 5;
  }

  // Control each LED based on target level
  for(uint8_t i = 1; i <= 5; i++) {
    if(i <= i_target_level) {
      // Light this LED (active low, so write LOW)
      digitalWriteFast(bargraphLookupTable(i - 1), LOW);
    }
    else {
      // Turn off this LED (active high, so write HIGH)
      digitalWriteFast(bargraphLookupTable(i - 1), HIGH);
    }
  }
}

void bargraphMusicVU28_30() {
  /*
   * For 28 or 30 segment (HT16K33) bargraph modes.
   * Maps normalized VU (0-255) to full segment count with proportional fill.
   * Segments light from bottom to top, respecting inversion setting.
   */
  
  uint8_t i_num_segments = (BARGRAPH_TYPE == SEGMENTS_30) ? 30 : 28;
  
  // Map VU level (0-255) to segment count
  uint8_t i_target_level = (vuMeter->getLevel() * i_num_segments) / 256;
  if(i_target_level > i_num_segments) {
    i_target_level = i_num_segments;
  }

  // Clear all segments, then light up to target level
  if(ms_bargraph.remaining() == 0) {
    static uint8_t i_last_level = 0;

    if(i_target_level != i_last_level) {
      // Clear segments from i_last_level down to i_target_level (descending)
      for(uint8_t i = i_last_level; i < i_num_segments; i++) {
        ht_bargraph.clearLedNow(bargraphLookupTable(i));
      }

      // Light up segments from 0 to i_target_level (ascending)
      for(uint8_t i = 0; i < i_target_level; i++) {
        ht_bargraph.setLedNow(bargraphLookupTable(i));
      }

      i_last_level = i_target_level;
    }
    
    // Reset timer for next check
    ms_bargraph.start(50);
  }
}

void bargraphMusicVU() {
  /*
   * Main Music VU display handler.
   * Routes to appropriate function based on bargraph type.
   * Also manages mode restoration when exiting VU display.
   */
  
  if(BARGRAPH_TYPE == SEGMENTS_28 || BARGRAPH_TYPE == SEGMENTS_30) {
    // HT16K33 segment bargraph (28 or 30 LEDs)
    bargraphMusicVU28_30();
  }
  else {
    // Hasbro 5-LED bargraph (ATmega only)
    bargraphMusicVU5LED();
  }
}

