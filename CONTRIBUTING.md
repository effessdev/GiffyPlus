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
