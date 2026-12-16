# GiffyPlus

A lightweight, keyboard-friendly video editor for Windows — trim, splice, transform, apply a signature black-sweep intro/outro, record your screen, and export to animated WebP, GIF, MP4, MOV, MKV or WebM.

<img width="941" height="554" alt="Screenshot" src="https://github.com/user-attachments/assets/a9eb3886-be32-48f0-a868-673e36771ad8" />

## Features

- **Timeline editing**
  - Import video files and stack them as clips.
  - Split at the playhead, drag clips to reorder, drag clip edges to trim.
  - Per-clip playback speed from `0.10x` to `8.00x`.
  - 50-step undo stack (in-memory).
- **Preview & framing**
  - Live preview at the playhead position.
  - **Canvas crop** — drag a rectangle over the preview to crop-and-recompose the output.
  - **Clip transform** — pan and zoom the selected clip with the mouse (wheel zooms, drag pans).
- **Effects**
  - Optional **Black Sweep** intro/outro: a diagonal wipe to near-black that plays for a configurable duration at the start and end of the export.
- **Screen recording**
  - Built-in screen recorder (H.264 / MP4, ultrafast preset, CRF 20).
  - Optional **capture cursor**.
  - Window minimizes automatically when recording starts; restoring it stops the recording.
  - After stopping, choose to open the recording in the editor or discard it.
- **Export**
  - Formats: **WebP (animated)**, **GIF**, **MP4 (H.264)**, **MOV (H.264)**, **MKV (H.264)**, **WebM (VP9)**.
  - Adjustable framerate, resolution (relative % of canvas), and quality slider (0–100).
  - Four save modes:
    - Overwrite existing file (same folder as the source, extension normalized to the chosen format).
    - Save a numbered copy (`name_1.ext`, `name_2.ext`, …).
    - **Save To…** via the native file dialog.
    - Overwrite last save.
  - Background export with progress bar and cancellation.
- **Persistence**
  - Recording folder, export defaults (format, fps, resolution, quality), and Black Sweep settings are saved to `%APPDATA%\VideoEditor\settings.json` and restored on next launch.
- **Keyboard-driven workflow**
  - Full shortcut set for editing, playback, zooming, and exporting (see below).
- **First-run setup**
  - Prompts for a recordings folder the first time the app is launched.

## Installation

### Pre-built binaries

1. Download the latest Windows release from the [Releases](../../releases) page.
2. Extract the archive to any folder.
3. Run `GiffyPlus.exe`.

### Build from source

GiffyPlus has no build script checked in yet, but it is a plain C++ project. You'll need:

- **Visual Studio 2022** (or MSVC compatible toolchain) with the C++20 toolset
- **CMake ≥ 3.20**
- **SDL3** (only `SDL3` itself is required)
- **Dear ImGui** with the SDL3 + SDLRenderer3 backends
- **FFmpeg** shared or static libs — `libavcodec`, `libavformat`, `libavutil`, `libswscale`
- **nlohmann/json** (single-header)
- On Windows, the **`ScreenCaptureWindows`** implementation is compiled in automatically.

Rough build steps:

```bat
:: From the repository root, with the above libraries available on the include/link path:
mkdir build && cd build
cmake -G "Visual Studio 17 2022" -A x64 ..
cmake --build . --config Release
```

The resulting binary is `build\Release\GiffyPlus.exe`.

> Encoder availability depends on the FFmpeg build you link against. You need `libx264` for MP4/MOV/MKV and `libvpx-vp9` for WebM. Animated WebP and GIF use FFmpeg's native encoders.

## Usage

1. **Open a video** — `File → Open video…` (`Ctrl+O`), or drag & drop when the welcome screen is showing.
2. **Trim & split** — drag the clip edges, or press `S` to split at the playhead.
3. **Reorder** — drag clips along the timeline.
4. **Speed** — select a clip and use the `Speed:` slider in the timeline toolbar (or `Edit → Selected clip speed`).
5. **Crop / transform** — toggle `Crop` in the timeline toolbar (or press `C`) to switch between Canvas Crop and Clip Transform modes, then drag in the preview.
6. **Effects** — enable and tune the Black Sweep under `Edit → Black sweep intro/outro effect`.
7. **Record** — `Record → Start recording`. The window minimizes; restore it (or click **Stop** in the floating banner) to end the recording.
8. **Export** — pick a format, framerate, resolution and quality in the right-hand Export panel, then choose one of the save buttons. `Ctrl+E` expands the panel.

## Keyboard shortcuts

| Shortcut                        | Action                                                   |
| ------------------------------- | -------------------------------------------------------- |
| `Space`                         | Play / Pause                                             |
| `S`                             | Split clip at playhead                                   |
| `Ctrl + S`                      | Quick-save (overwrite last save, otherwise Save As…)     |
| `Ctrl + O`                      | Open video…                                              |
| `Ctrl + E`                      | Expand the Export panel                                  |
| `Ctrl + Z`                      | Undo                                                     |
| `Delete` / `Backspace`          | Delete the selected clip                                 |
| `C`                             | Toggle Canvas Crop / Clip Transform drag mode            |
| `F`                             | Fit timeline to view                                     |
| `←` / `→`                       | Step playhead by one frame (hold `Shift` for one second) |
| `Home` / `End`                  | Jump to start / end of timeline                          |
| `-` / `+` (or numpad `-` / `+`) | Zoom timeline out / in                                   |

## Supported formats

**Input:** any container/codec FFmpeg can decode with a video stream.

**Export:**

| Format        | Encoder                                  | Notes                                                             |
| ------------- | ---------------------------------------- | ----------------------------------------------------------------- |
| Animated WebP | `libwebp` / native                       | Loops infinitely.                                                 |
| GIF           | native GIF encoder                       | Quality slider currently has no effect — see _Known limitations_. |
| MP4           | `libx264` (fallback: any H.264 encoder)  | CRF mapped from the quality slider.                               |
| MOV           | `libx264`                                | Same encoding as MP4.                                             |
| MKV           | `libx264`                                | Same encoding as MP4.                                             |
| WebM          | `libvpx-vp9` (fallback: any VP9 encoder) | CRF mapped from the quality slider.                               |

## Configuration

Settings live at:

```
%APPDATA%\VideoEditor\settings.json
```

They include:

- `recordingFolder` — where screen recordings are written
- `blackSweepEnabled`, `sweepDurationSec`
- `exportFormat`, `exportFps`, `exportWidth`, `exportHeight`, `exportQuality`

Deleting the file resets everything to defaults.

## Known limitations

- **Windows-only.** Non-Windows builds compile a stub screen-capture backend that cannot record.
- **GIF export** uses FFmpeg's native GIF encoder without a palette-generation pass, so colors and file size are not optimal; the quality slider is ignored for GIF.
- **Black Sweep in export** is currently implemented as a per-pixel post-process on the composited frame in the preview path; the FFmpeg filter-graph version is a placeholder (chroma is fixed to 128) and is not wired into the exporter yet.
- **Undo history is in-memory only** and is not persisted across launches.
- **Canvas crop** and **clip transform** are nearest-neighbor; no antialiased scaling is performed for those operations.
- The **Fit** button estimates the available timeline width and may not match the exact viewport width.

## Project layout

```
src/
  app/        Application, SaveManager, Settings
  capture/    ScreenRecorder + Win32 GDI capture backend
  effects/    BlackSweepEffect
  export/     Exporter (FFmpeg encode/mux)
  media/      MediaSource, FrameCompositor, PreviewPlayer
  project/    Project, ExportFormat helpers
  timeline/   Clip, Timeline
  ui/         UIManager, panels, dialogs, theme
  main.cpp
```

## Tools used for preparing this README

- [README Img Border (GitHub Repo)](https://github.com/effessdev/readme-img-border)
- [Border for GitHub READMEs (Live Website)](https://effessdev.github.io/readme-img-border/)

## License

GiffyPlus is licensed under the **GNU General Public License v3.0**.

See the [LICENSE](LICENSE) file for the full text, or read it online at
<https://www.gnu.org/licenses/gpl-3.0.html>.
