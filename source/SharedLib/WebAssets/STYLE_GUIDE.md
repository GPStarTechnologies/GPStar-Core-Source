# GPStar device UI style guide

Use this guide for shared web controls and device settings pages. Start with the smallest supported phone and check the same layout on desktop. The interface must work offline.

## 1. Visual identity

Use a black page, green-tinted charcoal cards and left-aligned white headings on a blue-gray bar. Keep instructions readable and group related controls together. Reserve scanlines and glow for live equipment displays.

Group settings by function. Use a common heading for related controls, and keep instructions close to the action they explain. Use the same visual language across devices while allowing equipment artwork and readings to vary.

## 2. Colors and typography

| Role | Web color | Where to use it |
|---|---|---|
| Page | `#000000` | Background around controls and cards |
| Header | `#151920` | Left-aligned `h1` on page and section bars |
| Cards | `#161C18` | Settings, audio groups and volume panel |
| Fields | `#151920` | Text inputs and text areas |
| Raised surface | `#242833` | Default buttons, selects and dialogs |
| Equipment display | `#000` | Artwork, scanlines and live readings |
| Primary text | `#FFF` | Headings, values and labels on dark surfaces |
| Secondary text | White at 75% | Captions, footer and connection attempts |
| Boundaries | `#64748B` or white at 55% | Slate for buttons and tabs, translucent white for fields |
| Action and selection | `#334FB4` | Primary actions, selected tabs and text selection |
| Hover | `#2A476B` | Tabs and music controls |
| Links and focus | `#60A5FA` | Links, help and focus indicators |
| On or healthy | `#22C55E` | Telemetry and green button borders. Button fill `#166534` |
| Off | `#475569` | Unchecked switch track. Keep the OFF label visible |
| Warning | `#F59E0B` | Amber readings on black or dark text on amber buttons |
| Fault | `#EF4444` | Critical readings and red button borders. Button fill `#B91C1C` |
| Recovery | `#60A5FA` | Equipment recovering from a fault |

### Cross-platform typography

Use the same declaration for `html` and `.infoLabel` across all device projects.

```css
font-family: Tahoma, Verdana, Arial, sans-serif;
```

Browsers on Windows, macOS, iOS and Android use the first available family for each character. The generic fallback lets the browser supply a local sans-serif font. The interface works offline without downloading a text font. Roboto remains a website reference.

Keep the 16px base, monospace state readouts and embedded power symbol. Shared pages should remain readable when the browser substitutes a wider font. Check long labels, tabs and form controls on a narrow phone and desktop with enlarged text. Line breaks may differ across platforms.

Use the palette for the shared web interface. The blue action colors come from the GPStar website. The black canvas and green-tinted cards follow the mobile application. Equipment indicators communicate operating state independently of navigation and selection.

## 3. Mobile-first layout

The homepage tab strip and settings page share a 400px maximum width. Only settings pages constrain the whole body. 

### Align the outer edges

Start every label at the left edge of the setting row. End every dropdown and switch at its right edge. A switch leaves more room for its label than a dropdown. The gap varies with the label and control, with a 10px minimum.

| Element | Phone | Larger screens |
|---|---|---|
| Page | Full width, 16px section gutters | Centered, up to 400px |
| Setting row | Available width, 40px minimum height, 10px vertical margin | Up to 368px inside the gutters |
| Dropdown | 55% of the row, capped at 200px | 200px when space permits |
| Switch | 65px wide | Same right edge as dropdowns |
| Label | Wrap and stay vertically centered | Keep the same left edge |

At a 360px viewport, a 328px row allows about 180px for the dropdown and 138px for its label. A switch leaves 253px for its label. Multiline labels can increase row height. These are web layout choices.

## 4. Shared components

| Component | Shared styling |
|---|---|
| Page and section headings | Left-aligned, weight 500. Use 1.5rem and 8px padding for `h1` |
| Cards | 360px maximum width, 16px radius and padding, 12px vertical margin |
| Buttons and fields | 10px button radius, 8px field radius |
| Help dialogs and volume panels | 12px radius |
| Music controls | 10px outer corners on the group, weight 600 for volume labels |

Use subtle shadows to separate surfaces. Pair each status color with text, a switch position or an icon. Make it clear whether a device is off or a control is unavailable.

Use `base.css` for typography, page structure, fields and dialogs. Use `controls.css` for music controls, switches and settings layouts. Keep equipment effects and their timing in `animations.css`.

## 5. Homepage and telemetry

Center the tab strip and equipment view. Keep the display’s 360px by 500px coordinate system and 12px corners in sync with artwork and overlays. Check for clipping on screens narrower than 360px.

The tab button filter applies grayscale to the entire button. Provide a visible selection cue and keyboard focus indicator that remain distinguishable in grayscale.

Keep device readings distinct from UI selection. A selected tab identifies the visible page. A checked switch reports a setting. Device artwork, LED indicators and animation triggers retain their device-specific meaning.

## 6. Settings page implementation

Use `settings-page` on the body to enable the layout. Use `select-row` only on a row that contains a direct label and dropdown. This lets the shared stylesheet distinguish the two-column layout from sliders and compound controls without relying on `:has()`.

### Shared layout rules

Define the settings layout once in `controls.css`. All devices load these rules. The page class limits their scope to settings screens.

Use border-box sizing. The shared `.setting` row has a 480px maximum, but the page and its gutters limit the usable width to 368px. Set the toggle wrapper to full width and allow its label to shrink with `min-width: 0`. Allow action buttons to wrap.

#### Shared settings rules in controls.css

```css
/* Opt in on settings pages only. */
body.settings-page {
  max-width: 400px;
  margin-inline: auto;
}
.settings-page .block {
  width: 100%;
  margin: 0 auto 12px;
  padding: 10px 16px;
}
.settings-page .setting {
  padding-inline: 0;
}
.settings-page .setting.select-row,
.settings-page .setting > .toggle-switchy[data-label="left"] {
  display: grid;
  grid-template-columns: minmax(0, 1fr) auto;
  min-height: 40px;
  column-gap: 10px;
  align-items: center;
}
.settings-page .setting.select-row {
  grid-template-columns: minmax(0, 1fr) min(55%, 200px);
}
.settings-page .select-row > label,
.settings-page .setting > .toggle-switchy[data-label="left"] > input + .toggle + .label {
  grid-column: 1;
  grid-row: 1;
  text-align: left;
  margin: 0;
  font-weight: bold;
  overflow-wrap: anywhere;
}
.settings-page .select-row > select,
.settings-page .setting > .toggle-switchy[data-label="left"] > .toggle {
  grid-column: 2;
  grid-row: 1;
  justify-self: end;
  margin: 0;
}
.settings-page .select-row > select {
  width: 100%;
  min-width: 0;
  max-width: 100%;
}
.settings-page input[type="range"] {
  max-width: calc(100% - 4rem);
}
```

### Page structure

Use `settings-page` on the body of a settings screen. Keep dashboards and telemetry screens outside this scope.

```html
<body class="settings-page">
  <h1 id="top">Device Settings</h1>
  <div class="block left">
    <p>Choose the device options, then select Update Settings.</p>
  </div>

  <h1>General Options</h1>
  <div class="block left">
    <!-- Place sibling setting rows here. -->
  </div>
</body>
```

Keep device-specific instructions and conditional sections. Remove trailing line breaks used only for spacing. Keep intentional breaks between a slider caption and its track.

### Dropdowns

Place the label and select directly inside `.setting.select-row`. Match the label’s `for` attribute to the select’s unique ID. Let the grid control width and spacing.

```html
<div class="setting select-row">
  <label for="defaultYearThemePack">Default Theme:</label>
  <select id="defaultYearThemePack" name="defaultYearThemePack">
    <option value="2">1984</option>
    <option value="3">1989</option>
  </select>
</div>
```

### Switches

The label is the grid container. Place the checkbox, track and label text in that order so the adjacent sibling selectors can match. Use `data-text` for the switch wording.

```html
<div class="setting">
  <label class="toggle-switchy" data-text="yesno" data-label="left">
    <input id="overheatLightsOff" name="overheatLightsOff" type="checkbox" />
    <span class="toggle"><span class="switch"></span></span>
    <span class="label">Lights Off During Overheat:</span>
  </label>
</div>
```

Let the text wrap without moving the switch. Avoid manual spaces or positioning offsets.

### Other controls

- **Sliders** — Keep the range input, output, swatch and update handlers together. Check the widest live value. The shared 4rem allowance may need adjustment for longer units.
- **Text fields and custom selectors** — The two-column rules target direct dropdowns and left-labeled switches only. Keep other fields in separate rows. If a field is too wide, put its label above it and constrain the field to the available width.
- **Long dropdown values** — If the selected value is truncated on a phone, give that dropdown its own full-width line. Keep the switch geometry unchanged. Avoid widening the entire page.
- **Conditional rows** — Preserve wrapper IDs and visibility logic. Confirm hidden controls stay hidden and return in the right position when enabled.

- **Actions** — Keep save, reset, import and export actions clearly labeled. Allow the button group to wrap on narrow screens.

## 7. Device integration and validation

The build combines `base.css`, `controls.css`, `animations.css` and each device’s `assets/style.css`, in that order, into `assets/style.css.gz`. A later device rule wins when importance and specificity match. A local rule that sets only a white background can still inherit white text from the shared theme.

1. Start at 320px, 360px and 390px in portrait. Check the longest label, selected option, slider value and action buttons. Inspect both edges because the shared stylesheet hides horizontal overflow.
2. Enlarge text and check that labels wrap without covering switches. Tap each label and confirm it activates the intended control. Check keyboard focus and disabled states.
3. At 400px and desktop widths, check that headings and instructions stay in the centered page column. Check the left edges of labels and the right edges of dropdowns and switches across sections.
4. Build each project using the shared asset pipeline. Inspect the combined stylesheet if a device differs. Check local rules for `.block`, `.setting`, `.label`, `select` and `.toggle-switchy` before changing shared CSS.
5. Recheck the homepage, music controls and equipment display. Confirm settings layout rules do not apply there.

- Check headings, labels and fields on any locally defined light background.
- Compare off, disabled, selected and focused controls. Pay particular attention to tabs, where the rule suppresses the outline.
- Exercise equipment states, help dialogs and connection overlays. Confirm labels remain legible over the artwork and effects.
