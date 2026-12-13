# GPStar Technologies | Device UI style guide

**Shared web interface · First pass · December 2026**

## Look and feel

The interface should feel like a compact instrument panel. Dark blue-gray surfaces keep the controls quiet, white labels make settings easy to scan, and a black telemetry display gives the equipment artwork and live readings visual priority. Keep the CRT texture and glow inside the display. Everyday controls should stay clean and familiar.

**Blue shows what the user selected. Green shows what the equipment is doing.** For example, the Music tab stays selected even when playback stops. A switch turns green when its setting is on. A disconnected device can still have controls available.

The website supplies the blue palette and neutral surfaces. The Proton Pack and Neutrona Wand app screens guide the emphasis on green telemetry, grouped information and clearly labeled states. The shared web CSS assigns blue to selected tabs where the mobile samples use green. The values below describe the shared web CSS.

## Global design choices

| Role | Web color | Where to use it |
|---|---|---|
| Page | `#131418` | Background around controls and cards |
| Surface | `#151920` | Header, cards, text fields and volume panel |
| Raised surface | `#242833` | Default buttons, selects and dialogs |
| Equipment display | `#000` | Artwork, scanlines and live readings |
| Primary text | `#FFF` | Headings, values and labels on dark surfaces |
| Secondary text | White at 75% | Captions, footer and connection attempts |
| Boundaries | `#64748B` or white at 55% | Slate for buttons and tabs, translucent white for fields |
| Action and selection | `#334FB4` | Primary actions, selected tabs and text selection |
| Hover | `#2A476B` | Tabs and music controls |
| Links and focus | `#60A5FA` | Links, help and focus indicators |
| On or healthy | `#22C55E` | Telemetry and green button borders. Use `#166534` behind white labels |
| Off | `#475569` | Unchecked switch track. Keep the OFF label visible |
| Warning | `#F59E0B` | Amber readings on black or dark text on amber buttons |
| Fault | `#EF4444` | Critical readings and red button borders. Use `#B91C1C` behind white labels |
| Recovery | `#60A5FA` | Equipment recovering from a fault |

### What stays consistent

- **Typography** — Keep the existing 16px base, Tahoma/Verdana/Arial stack, monospace state readouts and embedded power symbol. The website’s Roboto font is a reference only.
- **Shape and spacing** — Keep the 12px card and display corners, 8px standard button corners, existing padding and device artwork coordinates. Retain the current page layout and navigation.
- **Feedback** — Pair color with a label, switch position or icon. Keep warnings distinct from the existing yellow active reading. Preserve the current press and animation behavior.
- **Implementation** — Use literal colors in existing rules. Keep selector specificity, source order and existing priority flags. No new classes, CSS variables, fonts or dependencies are needed.

## Original and aligned CSS

Tables compare the supplied originals with the first-pass revisions. Paired colors follow the order in the property column. A dash means the original rule omitted that property. Values describe declarations before device overrides. White percentages retain transparency.

### base.css

#### Page and content

| Selector | Property | Original | Aligned |
|---|---|---|---|
| `body` | Background / text | — / — | `#131418` / `#FFF` |
| `.dark` | Background | `#444` | `#131418` |
| `h1` | Background / text | `#222` / `#EEE` | `#151920` / `#FFF` |
| `h3` | Text | `#333` | `#FFF` |
| `a` | Text | `#2478AB` | `#60A5FA` |
| `small` | Text | `#666` | White 75% |
| `.footer` | Text | `#CCC` | White 75% |
| `::selection` | Background | `#3498DB` | `#334FB4` |
| `.card` | Background / text | `#DDD` / `#444` | `#151920` / `#FFF` |
| `.card h3` | Text | `#222` | `#FFF` |
| `#audio-toggles` | Background | `#FFF` | `#151920` |

#### Buttons, forms and tabs

| Selector | Property | Original | Aligned |
|---|---|---|---|
| `button` | Fill / border | `#555` / `#333` | `#242833` / `#64748B` |
| `button:focus` | Outline | `#5DADE2` | `#60A5FA` |
| `button:disabled`, `button[disabled]` | Fill / border / text | `#CCC` / `#999` / `#555` | `#242833` / `#64748B` / `#B8C2D0` |
| `input`, `select`, `textarea` | Fill / text / border | — / — / `#333` | `#151920` / `#FFF` / white 55% |
| Same fields on focus | Border / halo | `#3498DB` / same at 10% | `#60A5FA` / same at 10% |
| `select` | Final fill | `#555` | `#242833` |
| `.custom-select` arrows | Triangle borders | `#000` | `#FFF` |
| `.blue` | Fill / border | `#008CBA` / `#006C9A` | `#334FB4` / `#2A476B` |
| `.green` | Fill / border | `#4CAF50` / `#2C8F30` | `#166534` / `#22C55E` |
| `.orange` | Fill / border / text | `#FFAC1C` / `#DD9A0A` / — | `#F59E0B` / `#B45309` / `#131418` |
| `.red` | Fill / border | `#F44336` / `#D42316` | `#B91C1C` / `#EF4444` |
| `.tabs`, `.tabs button` | Divider / button border | `#000` / `#333` | `#64748B` / `#64748B` |
| `.tabs button:hover` | Fill | `#AAA` | `#2A476B` |
| `.tabs button.active` | Fill | `#999` | `#334FB4` |

**Tab rendering** — The existing `.tabs button` rule applies `grayscale(100%)` to the whole button, including the selected state. The blue fills below will appear gray unless a device overrides the filter. This pass preserves that behavior.

The four named button colors retain their own fill on hover. The later `select` rule overrides the shared field fill. Disabled buttons retain their existing priority flags.

#### Equipment and dialogs

| Selector | Property | Original | Aligned |
|---|---|---|---|
| `.equipment` | Border / text | `#009600` / `#00A000` | Both `#22C55E` |
| `.equipment.state-active` | Border / text | `#00C800` / `#FFE600` | `#22C55E` / `#FFE600` |
| `.equipment.state-warning` | Border / text | `#FF6400` / `#FF6400` | Both `#F59E0B` |
| `.equipment.state-critical` | Border / text | `#FF0000` / `#FF3C00` | Both `#EF4444` |
| `.equipment.state-recovery` | Border / text | `#0000FF` / `#643CFF` | Both `#60A5FA` |
| `.help-icon`, `.help-modal-content h3` | Text | `#2478AB` | `#60A5FA` |
| `.help-icon:hover` | Text | `#1A5A85` | `#BFDBFE` |
| `.help-modal-content` | Background / text | `#FFF` / `#333` | `#242833` / `#FFF` |
| `.help-modal-close` | Normal / hover and focus | `#AAA` / `#000` | White 75% / `#FFF` |
| `.connection-overlay-content` | Background | `#323232` at 95% | `#242833` at 95% |
| `.connection-overlay-attempt` | Text | `#CCC` | White 75% |

### controls.css

| Selector or component | Property | Original | Aligned |
|---|---|---|---|
| `.bar` | Fill / border | `lightgray` / `#222` | Both `#64748B` |
| `.volume-control` | Background | `#FFF` | `#151920` |
| `.volume-control button` | Fill / border | `#008CBA` / `#006C9A` | `#334FB4` / `#2A476B` |
| `.music-navigation button` | Fill / border | `#008CBA` / `#006C9A` | `#334FB4` / `#2A476B` |
| Both button groups on hover | Fill | `#009DCB` | `#2A476B` |
| `.toggle-switchy` adjacent label | Text | `#000` | `#FFF` |
| Checked switch | Track and thumb border | `#3498DB` | `#166534` |
| Unchecked switch | Track and thumb border | `#CCC` | `#475569` |

### animations.css

| Feature | Original | Aligned |
|---|---|---|
| Equipment effects | RGB, scan, flicker, distortion, shake, degauss and icing | Unchanged |
| Activation and timing | Existing effect attributes, combinations and keyframes | Unchanged |

## Device integration

The build combines `base.css`, `controls.css`, `animations.css` and each device’s `assets/style.css`, in that order, into `assets/style.css.gz`. A later device rule wins when importance and specificity match. A local rule that sets only a white background can still inherit white text from the shared theme.

Before release, check the combined pages on each device.

- Check headings, labels and fields on any locally defined light background.
- Compare off, disabled, selected and focused controls. Pay particular attention to tabs, where the existing rule suppresses the outline.
- Exercise equipment states, help dialogs and connection overlays. Confirm labels remain legible over the artwork and effects.

**Scope** — This guide documents the shared CSS comparison. Device-specific styles, rendered contrast and firmware builds have not been verified.
