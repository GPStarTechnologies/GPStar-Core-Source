# Shared Web Assets

Contains files which are identical for every project, either acting as a distinct file or part of a larger library.

See the [GPStar device UI style guide](./STYLE_GUIDE.md) for shared colors, typography, mobile-first layouts and settings page examples.

## Direct Files

The `prepare_assets.py` script gzips these files only when the source is newer than the existing `.gz` output:

- Data
  - help.json --> `help.json.gz`
- HTML
  - swaggerui.html --> `swaggerui.html.gz`
- Images
  - favicon.ico --> `favicon.ico.gz`
  - favicon.svg --> `favicon.svg.gz`

## Combined Files

The `prepare_assets.py` script combines these files IN ORDER into one file per project. If any shared file or the project's local file has changed since the current per-project `.gz` was written, the script re-combines and re-compresses it for that project:

- JavaScript --> `<project>/assets/common.js.gz`
  - Shared:
    - api.js
    - dom.js
    - help.js
    - utils.js
  - Project:
    - common.js
- StyleSheets --> `<project>/assets/style.css.gz`
  - Shared:
    - base.css
    - controls.css
    - animations.css
  - Project:
    - style.css

## Common Include

`CommonAssets.h` declares `extern` symbols for the 8 shared outputs listed above. Projects include it from `include/Webhandler.h`, for example `source/Toaster/include/Webhandler.h:28` and `source/ProtonPack/include/Webhandler.h:29`. Each project also declares its own page symbols in `Webhandler.h`, and some redeclare shared symbols there too. For example, `source/Toaster/include/Webhandler.h:30` redeclares `_binary_assets_common_js_gz_start`. Every declaration must match the `.gz` names the script produces and the project's `board_build.embed_files`.

## SCons Build Process

### Overview

The SCons build process manages asset preparation for each project during the PlatformIO build phase. The shared script `SharedLib/WebAssets/prepare_assets.py` handles all copy, combine, and compress operations with dependency tracking:

- Files are rebuilt only when their sources change
- Single source of truth in SharedLib/WebAssets
- Output is the same for every project, since the shared sources are identical

### Architecture

**Shared Build Script Location:**
```
source/SharedLib/WebAssets/prepare_assets.py
```
This SCons-based script is referenced by all projects.

**Per-Project Configuration:**
Each project's `platformio.ini` includes:
```ini
extra_scripts = pre:../SharedLib/WebAssets/prepare_assets.py
```

**Output Location:**
All generated `.gz` files are placed in each project's `assets/` directory:
```
<project>/assets/
├── help.json.gz
├── swaggerui.html.gz
├── favicon.ico.gz
├── favicon.svg.gz
├── common.js.gz
└── style.css.gz
```

### Build Workflow

**Phase 1: Pre-Build Preparation (via SCons)**
1. Script runs BEFORE PlatformIO build
2. SCons checks dependency timestamps for each asset type
3. Executes only the required operations (see phases below)

**Phase 2: Direct File Compression**
For each direct file, if source is newer than output, gzip it directly into `assets/` (no uncompressed copy is written):
- `../SharedLib/WebAssets/Data/help.json` → `assets/help.json.gz`
- `../SharedLib/WebAssets/HTML/swaggerui.html` → `assets/swaggerui.html.gz`
- `../SharedLib/WebAssets/Images/favicon.ico` → `assets/favicon.ico.gz`
- `../SharedLib/WebAssets/Images/favicon.svg` → `assets/favicon.svg.gz`

**Phase 3: Combined File Generation**
For each combined file, if ANY source is newer than output:

*JavaScript Concatenation → Compression:*
- Combine in order:
  1. `../SharedLib/WebAssets/JavaScript/api.js` (shared)
  2. `../SharedLib/WebAssets/JavaScript/dom.js` (shared)
  3. `../SharedLib/WebAssets/JavaScript/help.js` (shared)
  4. `../SharedLib/WebAssets/JavaScript/utils.js` (shared)
  5. `assets/common.js` (project-specific, last)
- Output: `assets/common.js.gz`

*StyleSheet Concatenation → Compression:*
- Combine in order:
  1. `../SharedLib/WebAssets/StyleSheets/base.css` (shared)
  2. `../SharedLib/WebAssets/StyleSheets/controls.css` (shared)
  3. `../SharedLib/WebAssets/StyleSheets/animations.css` (shared)
  4. `assets/style.css` (project-specific)
- Output: `assets/style.css.gz`

**Phase 3b: Project File Compression**
Project-specific files already in `assets/` are also gzipped if newer than their `.gz` output. Files compressed:
- `*.html`, `*.svg`, `*.ico`, `*.stl`
- `index.js`, `three.min.js`

Intermediate `assets/combined.js` and `assets/combined.css` are deleted after compression.

**Build Cache Reset**
If any step above produced an update, `.pio/buildcache/` is removed so the link phase picks up the new symbols.

**Phase 4: PlatformIO Embedding**
Each project's `board_build.embed_files` lists only `assets/*.gz` files, and the list differs by project. Shared outputs appear in every project, and project pages are added on top. ProtonPack is an example (`source/ProtonPack/platformio.ini`, lines 101–117):
```ini
board_build.embed_files =
  assets/help.json.gz
  assets/swaggerui.html.gz
  assets/favicon.ico.gz
  assets/favicon.svg.gz
  assets/common.js.gz
  assets/style.css.gz
  assets/equipment.svg.gz
  assets/index.html.gz
  assets/index.js.gz
  assets/device.html.gz
  assets/network.html.gz
  assets/password.html.gz
  assets/pack.html.gz
  assets/wand.html.gz
  assets/smoke.html.gz
```
Toaster is a smaller example (`source/Toaster/platformio.ini`, lines 67–79). It has no `equipment.svg`, `pack.html`, `wand.html`, or `smoke.html`.

### Symbol Name Generation

Because all embedded files are in the local `assets/` directory, binary symbols are generated consistently:
- `assets/help.json.gz` → `_binary_assets_help_json_gz_start`, `_binary_assets_help_json_gz_end`
- `assets/swaggerui.html.gz` → `_binary_assets_swaggerui_html_gz_start`, `_binary_assets_swaggerui_html_gz_end`
- `assets/favicon.ico.gz` → `_binary_assets_favicon_ico_gz_start`, `_binary_assets_favicon_ico_gz_end`
- `assets/favicon.svg.gz` → `_binary_assets_favicon_svg_gz_start`, `_binary_assets_favicon_svg_gz_end`
- `assets/common.js.gz` → `_binary_assets_common_js_gz_start`, `_binary_assets_common_js_gz_end`
- `assets/style.css.gz` → `_binary_assets_style_css_gz_start`, `_binary_assets_style_css_gz_end`

### Shared CommonAssets.h

Projects include this header from `include/Webhandler.h`. It declares only the 8 shared symbols and has no `#include` of its own, so the including file must already provide `uint8_t`. Projects declare their page symbols in their own `Webhandler.h`.

**Location:** `source/SharedLib/WebAssets/CommonAssets.h`

**Include in each project:**
```c
#include "../../SharedLib/WebAssets/CommonAssets.h"
```

**File contents:**
```c
#pragma once

// Direct files
extern const uint8_t _binary_assets_help_json_gz_start[];
extern const uint8_t _binary_assets_help_json_gz_end[];
extern const uint8_t _binary_assets_swaggerui_html_gz_start[];
extern const uint8_t _binary_assets_swaggerui_html_gz_end[];
extern const uint8_t _binary_assets_favicon_ico_gz_start[];
extern const uint8_t _binary_assets_favicon_ico_gz_end[];
extern const uint8_t _binary_assets_favicon_svg_gz_start[];
extern const uint8_t _binary_assets_favicon_svg_gz_end[];

// Combined files
extern const uint8_t _binary_assets_common_js_gz_start[];
extern const uint8_t _binary_assets_common_js_gz_end[];
extern const uint8_t _binary_assets_style_css_gz_start[];
extern const uint8_t _binary_assets_style_css_gz_end[];
```

### Dependency Tracking

SCons automatically tracks:
- **Direct files:** Source file mtime vs. output `.gz` mtime
- **Combined files:** All input source files vs. output `.gz` mtime
- **First build:** All operations execute (files don't exist)
- **Subsequent builds:** Only changed sources trigger rebuild

Example:
- Edit `../SharedLib/WebAssets/JavaScript/api.js` → Next build rebuilds `common.js.gz`
- Edit `assets/style.css` → Next build rebuilds `style.css.gz`
- No changes → Next build skips all operations (SCons handles this)

### Git Ignore

The generated `.gz` files are ignored by the root `.gitignore` (line 11, `source/*/assets/*.gz`). The per-project `.gitignore` files do not repeat this rule.


