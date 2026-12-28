# Reverb Engine

Ambient delay and reverb plugin for macOS. Phase 1 ships a stereo AU effect (`aufx`) and a Standalone app.

Company: Dreamvine Music  
Bundle ID: `com.dreamvine.reverbengine`  
Manufacturer code: `Drvn`  
Plugin code: `Dvsm`

## Requirements

- CMake 3.22 or newer
- C++20 compiler
- macOS 11.0 or newer for the AU and Standalone builds
- Xcode for Universal (`arm64` + `x86_64`) plugin binaries

JUCE 9.0.7 is fetched automatically by CMake.

## macOS build

```bash
cmake -B build -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The AU is copied to `~/Library/Audio/Plug-Ins/Components/` after the build. Code signing is skipped.

Validate on a Mac:

```bash
lipo -info "$HOME/Library/Audio/Plug-Ins/Components/Reverb Engine.component/Contents/MacOS/Reverb Engine"
auval -v aufx Dvsm Drvn
```

## Engine tests

The DSP engine is independent of JUCE and can be compiled on Linux or macOS:

```bash
cmake -B build-tests -DREVERB_ENGINE_BUILD_PLUGIN=OFF
cmake --build build-tests
./build-tests/EngineTests
```

## License

This project is licensed under the GNU Affero General Public License v3.0 for personal studio use. See `LICENSE`.
