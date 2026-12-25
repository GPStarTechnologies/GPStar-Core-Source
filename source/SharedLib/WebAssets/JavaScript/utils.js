/** General Utility Functions - Device-agnostic helper functions **/

function isJsonString(str) {
  try {
    JSON.parse(str);
  } catch (e) {
    return false;
  }
  return true;
}

function handleStatus(response) {
  // Generic handler for a JSON response with a "status" field.
  if (!response) {
    // No response provided - typically indicates a network or server error
    console.warn("handleStatus: No response data");
    return; // Error already logged by XHRHelper
  }

  // If a response is not JSON then the original text is displayed.
  if (isJsonString(response || "")) {
    const jObj = JSON.parse(response || "");
    if (jObj.status && jObj.status != "success") {
      alert(jObj.status); // Report non-success status.
    }
  } else {
    alert(response); // Display plain text message.
  }
}

function openTab(evt, tabName) {
  // Hide all tab contents
  const tabs = document.getElementsByClassName("tab");
  for (let i = 0; i < tabs.length; i++) {
    tabs[i].style.display = "none";
  }

  // Remove the active class from all tab links
  const tablinks = document.getElementsByClassName("tablinks");
  for (let i = 0; i < tablinks.length; i++) {
    tablinks[i].className = tablinks[i].className.replace(" active", "");
  }

  // Show the current tab and add an "active" class to the button that opened the tab
  showEl(tabName);
  evt.currentTarget.className += " active";
}

function getStreamColor(cMode, iTheme) {
  let color = [0, 0, 0];

  switch (cMode) {
    case "Plasm System":
      if (iTheme == 3) {
        // Pink-Magenta (GB2 Theme)
        color[0] = 230;
        color[1] = 40;
        color[2] = 170;
      } else {
        // Deep Teal-Green
        color[0] = 50;
        color[1] = 120;
        color[2] = 90;
      }
      break;
    case "Dark Matter Gen.":
      // Bright Light Blue
      color[0] = 0;
      color[1] = 100;
      color[2] = 255;
      break;
    case "Particle System":
      // Vibrant Orange
      color[0] = 255;
      color[1] = 165;
      color[2] = 0;
      break;
    case "Settings":
      // Gray
      color[0] = 40;
      color[1] = 40;
      color[2] = 40;
      break;
    case "Halloween":
      // Solid Purple
      color[0] = 220;
      color[1] = 0;
      color[2] = 255;
      break;
    case "Christmas":
      // Bright Red
      color[0] = 255;
      color[1] = 0;
      color[2] = 0;
      break;
    case "Spectral Stream":
      // Default to Cyan
      color[0] = 100;
      color[1] = 200;
      color[2] = 255;
      break;
    case "Custom Stream":
      // Bright White
      color[0] = 255;
      color[1] = 255;
      color[2] = 255;
      break;
    case "Proton Stream":
      // Default Red
      color[0] = 180;
      color[1] = 0;
      color[2] = 0;
      break;
    default:
      // Default Off (already initialized to [0, 0, 0])
      break;
  }

  return color;
}

/** Music VU Meter - Shared by the Proton Pack, Attenuator, and Neutrona Wand index pages **/

// Viz Color Scheme: Zones 1-3 green, 4-6 yellow, 7-8 red (zero-based indices 0-7).
const viz_zone_colors = ["#32cd32", "#32cd32", "#32cd32", "#ffd700", "#ffd700", "#ffd700", "#ff0000", "#ff0000"];
let i_viz_steps = 16; // Number of steps across the bar, set to 2x the zone count.
let i_viz_rise_ms = 20; // Time in milliseconds to rise one step. Lower is faster.
let i_viz_fall_ms = 30; // Time in milliseconds to fall one step. Lower is faster.
let f_viz_display = 0; // Displayed fill, from 0 to 100 percent.
let f_viz_target = 0; // Latest fill from the firmware, from 0 to 100 percent.
let i_viz_timer = null; // Animation timer ID, started once per page.

// Moves the displayed fill toward the target one step at a time.
function stepMusicViz() {
  const fill = getEl("musicVizBar");
  if (!fill) return;

  const f_step = 100 / i_viz_steps;
  const f_tick = 10; // Milliseconds per timer tick.
  if (f_viz_display < f_viz_target) {
    f_viz_display = Math.min(f_viz_target, f_viz_display + f_step * f_tick / i_viz_rise_ms);
  } else if (f_viz_display > f_viz_target) {
    f_viz_display = Math.max(f_viz_target, f_viz_display - f_step * f_tick / i_viz_fall_ms);
  } else {
    return;
  }
  fill.style.height = f_viz_display + "%";
}

// Starts the meter animation. Call once from each page's load handler.
function startMusicViz() {
  if (i_viz_timer === null) {
    i_viz_timer = setInterval(stepMusicViz, 10);
  }
}

// Sets the meter target from "vu" event data (pos and zone), optionally using a fixed color.
function updateMusicViz(jObj, color = null) {
  const fill = getEl("musicVizBar");
  if (!fill) return;

  const f_pos = Math.max(0, Math.min(1, jObj.pos ?? 0));
  const zone = Math.max(0, Math.min(viz_zone_colors.length - 1, jObj.zone ?? 0));
  f_viz_target = Math.round(f_pos * i_viz_steps) / i_viz_steps * 100;
  fill.style.background = color ?? viz_zone_colors[zone];
}

// Resets the meter to zero. Called from the status update whenever music is not playing.
function clearMusicViz() {
  if (f_viz_display === 0 && f_viz_target === 0) return;

  const fill = getEl("musicVizBar");
  if (!fill) return;

  f_viz_display = 0;
  f_viz_target = 0;
  fill.style.height = "0%";
}
