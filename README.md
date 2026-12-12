# Video Editor

A lightweight desktop app combining a screen recorder with a non-destructive
video editor, built on FFmpeg (libavformat/libavcodec/libavfilter/libswscale),
SDL3, and Dear ImGui.

This is a real, from-scratch project skeleton meant to be built on over
time, not a single demo file. It's organized so each concern lives in its
own module and can be worked on (and tested) independently.

## Status at a glance

| Spec item                                             | Status                                                                                                                |
| ----------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------- |
| 1. Open existing video file                           | **Done** - `Application::openVideoFile`, File > Open video...                                                         |
| 2. Record button, minimize, stop, keep/discard        | **Done** on Windows; capture backend stubbed on Linux/macOS (see below)                                               |
| 3. Trim / split / move in-out / reorder clips         | **Done** - `timeline/`, `ui/TimelinePanel`                                                                            |
| 4. Per-clip speed                                     | **Done** - `Clip::setSpeed`, timeline speed slider                                                                    |
| 5. Canvas resolution via drag-crop in preview         | **Done** - `ui/PreviewPanel` canvas-crop handles, `CanvasSettings::region`                                            |
| 6. Move/zoom clips                                    | **Done** - `ui/PreviewPanel` clip-transform mode, `Transform::panX/panY/zoom`                                         |
| 7. Preview accurate on timing, lower-res OK           | **Done** - `media/FrameCompositor.cpp` is shared by preview and export                                                |
| 8. Export to WebP/GIF/MP4/MOV/MKV/WebM                | **Done**, with caveats on GIF/WebP quality (see below)                                                                |
| 9. Resolution/FPS/quality controls                    | **Done** - `ui/ExportDialog`                                                                                          |
| 10. 4 save modes                                      | **Done** - `app/SaveManager`                                                                                          |
| 11. Configurable recording folder, asked on first run | **Done** - `app/Settings`                                                                                             |
| 12. Black-sweep effect toggle                         | **Done** for preview + the general approach for export; the exact `geq` export expression is a rough edge (see below) |

## Building

Requires a C++20 compiler, CMake 3.21+, and a system FFmpeg install
(`libavformat`, `libavcodec`, `libavfilter`, `libavutil`, `libswscale`,
`libswresample` - dev packages, discoverable via pkg-config). SDL3, Dear
ImGui and nlohmann/json are fetched automatically via `FetchContent`.

```bash
# Linux (Debian/Ubuntu example)
sudo apt install libavformat-dev libavcodec-dev libavfilter-dev \
                  libavutil-dev libswscale-dev libswresample-dev \
                  pkg-config

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/bin/VideoEditor
```

On Windows, point `CMAKE_PREFIX_PATH` at an FFmpeg dev build (e.g. from
vcpkg: `vcpkg install ffmpeg[avcodec,avformat,avfilter,swscale,swresample]`)
so `pkg_check_modules` can find it; the Windows GDI capture backend is
enabled automatically (`VE_ENABLE_WINDOWS_CAPTURE`).

This project has not been built or run in the environment it was written
in (no display, no FFmpeg/SDL3 dev headers, no ability to record a
screen), so treat it as carefully-written but **uncompiled** code. Expect
to fix a handful of real-world build errors (header paths, FFmpeg version
API drift, etc.) on first build - the architecture and logic are the
deliverable here, not a guarantee of a clean first compile.

## Project layout

```
src/
  app/        Application lifecycle (SDL3+ImGui), Settings, SaveManager
  project/    Project (the serializable edit: timeline, canvas, effects, export settings)
  timeline/   Clip + Timeline - the non-destructive edit model
  media/      MediaSource (FFmpeg demux/decode), FrameCompositor (shared preview/export render), PreviewPlayer
  effects/    BlackSweepEffect
  export/     Exporter (encodes the composited frames to the chosen format)
  capture/    IScreenCapture + ScreenRecorder (screen recording pipeline)
  ui/         UIManager + panels (Dear ImGui)
```

### Why a shared `FrameCompositor`

Item 7 asks for the preview to be accurate about speed/order/trims while
allowing lower resolution. `media/FrameCompositor.cpp` is the single
function that resolves timeline → source timestamp → decoded frame →
transform → canvas crop → black-sweep overlay. `PreviewPlayer` calls it at
a capped decode width (960px) and a fixed preview buffer size;
`Exporter` calls the _exact same function_ at full export resolution with
unlimited decode width. Preview and export can't disagree about timing or
ordering because they're not two implementations - they're one.

## Known rough edges / what's deliberately deferred

This was scoped as "pick the most important things, do that, and save the
hard things for later," per the brief. In priority order, here's what
still needs real work:

1. **Screen capture on Linux/macOS.** `capture/ScreenCaptureStub` is a
   placeholder (`isAvailable() == false`). Linux needs a PipeWire/
   xdg-desktop-portal path for Wayland (with an X11+XShm fallback for
   older setups); macOS needs ScreenCaptureKit. Both are substantial,
   OS-specific pieces of work with their own permission models, which is
   why only the Windows GDI `BitBlt` backend (`ScreenCaptureWindows`) is
   implemented. GDI capture is also simple-but-dated: a DXGI Desktop
   Duplication backend would be the natural next step on Windows too
   (lower CPU, catches hardware overlays GDI misses).

2. **GIF/WebP export quality.** `Exporter` currently converts RGBA frames
   via a single generic `sws_scale` into whatever pixel format the chosen
   codec reports first (`codec->pix_fmts[0]`). For MP4/MOV/MKV/WebM
   (H.264/VP9, into YUV420P) this is the normal, correct path. For GIF in
   particular, real quality needs a proper two-pass palette: generate a
   palette per scene (or globally) and dither against it - the classic
   `palettegen`/`paletteuse` filter pair - rather than relying on
   whatever default quantization `sws_scale`/the bare encoder falls back
   to. WebP is in better shape (ffmpeg's native WebP encoder takes a
   `quality` option directly) but hasn't been tuned either.

3. **The black-sweep effect's export-side `geq` expression**
   (`BlackSweepEffect::buildGeqExpr`) is written out but not wired into
   the exporter's filter graph yet, and its chroma handling is a
   placeholder (`cb_expr`/`cr_expr` fixed at 128, i.e. it doesn't tint
   correctly away from pure grayscale sweeps). Right now the exporter
   gets correct behavior for this effect "for free" because
   `FrameCompositor` applies it in RGBA space before the frame is ever
   handed to the encoder - the `geq` path exists for a future where the
   effect should live in an actual `libavfilter` graph (e.g. once there's
   hardware-accelerated decode/encode and frames aren't round-tripping
   through a plain `std::vector<uint8_t>` RGBA buffer anymore). Until
   then, it's untested surface area - budget time to verify the
   expression syntax against a real ffmpeg build before relying on it.

4. **Project save/load (.vep file).** `Project` is structured to be easy
   to serialize (it's just the timeline + canvas + effects + export
   settings), but there's no JSON (de)serialization wired up yet the way
   there is for `Settings`. Needed before someone can close the app
   mid-edit and come back to it.

5. **Undo/redo.** Every edit (`Clip::setTrim`, `Timeline::reorder`,
   transform drags, etc.) is a plain mutation right now. A command
   pattern or snapshot-diff history would be the natural next layer once
   the core interactions above feel right.

6. **Frame-accurate preview playback / scrubbing performance.**
   `MediaSource::getFrameAtSec` does a backward seek + forward decode on
   every call, which is correct but not fast for real-time playback
   scrubbing on larger files. A small decode-ahead cache keyed by
   (source, approximate time) would smooth this out without touching the
   accuracy guarantees in `FrameCompositor`.

7. **Export performance.** The current exporter composites every frame
   on the CPU through `FrameCompositor` (per-pixel black-sweep math
   included) and encodes serially on one thread. Fine for short
   screen-recording-length clips; a longer timeline would benefit from
   multithreaded composition and/or hardware encode (`h264_nvenc`,
   `h264_videotoolbox`, etc. - `pickEncoder` in `Exporter.cpp` is the one
   place that would need alternatives tried first).

## Building

### MSYS2

Download and run the installer from [msys2.org](https://www.msys2.org/).

Then, open the "MSYS2 MinGW64" shell specifically (not the plain "MSYS2" shell — that one is for build tooling, not for compiling with the MinGW toolchain)

### Update and install the toolchain + dependencies

```bash
pacman -Syu   # may ask you to close and reopen the shell, then run again
pacman -S --needed \
  mingw-w64-x86_64-toolchain \
  mingw-w64-x86_64-cmake \
  mingw-w64-x86_64-ninja \
  mingw-w64-x86_64-ffmpeg \
  mingw-w64-x86_64-pkg-config \
  git
```

### Configure and build

```bash
cd /c/path/to/videoeditor   # MSYS2 maps C:\ to /c/
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### Run

```
./build/bin/VideoEditor.exe
```
