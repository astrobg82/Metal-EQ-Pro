# ATRANIUM METAL EQ PRO — V0.1 development source
Original, native 64-bit Windows VST3 project for metal mixing. Designed for the user's
Superior Drummer 3 five-tom kit and Fender Studio Pro workflow. This is a **source
release**, not a prebuilt VST3, and the JUCE wrapper/editor has not yet been compiled
or exercised in a Windows DAW. The dependency-free EQ core has been compiled and
tested in this Linux development environment.

## Build on Windows 11
1. Install Visual Studio 2022 Community (Desktop development with C++ workload, x64 toolchain and Windows SDK).
2. Install Git for Windows and CMake 3.22+ (add both to PATH).
3. Extract this ZIP into a new writable folder.
4. Double-click **BUILD-WINDOWS.bat**. It configures the 64-bit build, obtains the pinned
   JUCE 8.0.8 dependency from its official repository (internet required), builds and
   runs the DSP tests, and builds the VST3 bundle.
   Alternatively, put an existing JUCE 8.0.8 checkout in `vendor/JUCE` or configure
   CMake with `-DJUCE_DIR=C:/path/to/JUCE`.
5. If the build completes, close your DAW and run **INSTALL-VST3.bat** as administrator.
   This copies the whole VST3 bundle to the standard Common Files/VST3 folder.
6. Open Fender Studio Pro, verify the plugin is present, and rescan if necessary.
   Insert Atranium Metal EQ Pro on a mono or stereo channel.

The build does not download a random precompiled plugin. It compiles this source.
JUCE is a third-party framework with its own licence; review the JUCE licence terms,
including those for any distribution or commercial use. This project does not ship
JUCE itself. No installer downloads or admin actions occur automatically here.

## Workflow
- Assign individual Superior Drummer 3 outputs to DAW channels: Kick 1 / Kick 2,
  Snare, Tom 1–5 (highest to lowest), Hi-Hat, Crash Cymbals, Ride, Overheads, Room.
- Insert the EQ on each track as needed. Select a category and a factory preset.
- With a single mono track, the plugin works in mono. Stereo supports Linked,
  Left/Right (separate banks) and Mid/Side (separate mid and side banks).
  Choose which bank to edit using the bank menu. Preset loading sets both banks.
- Adjust frequency, gain and Q where applicable. The low and high shelves have
  fixed slope/Q; the HPF and LPF are 12 dB/octave and have no gain control.
  Drag graph points to change frequency and gain. Toggle individual bands.
- Intensity scales the EQ, with 0% giving a flat filter response; input/output trim
  and optional auto gain remain independent. Bypass fades to dry signal.
- Smart EQ: press ANALYSE during roughly three seconds of audio. It compares four
  broad spectral regions with the selected preset profile and applies bounded
  corrections (up to +/-3 dB, scaled by Smart Strength). It is not AI mastering
  or a guarantee of a perfect sound. In L/R or M/S mode it measures and applies corrections to the selected
  channel or mid/side bank. In linked stereo it measures a representative channel. The editor applies results after analysis; no data leaves DAW.
- Input spectrum display is measured before EQ, the red line is the calculated EQ
  frequency response (excludes input/output trim and dynamic auto gain).
- SAVE/LOAD use local .atreq XML preset files. A/B holds two in-session comparisons;
  the active settings and factory preset reference are restored by DAW project
  state; both comparison slots are not persisted.
- Use auto gain and A/B to compare level-matched where possible. Auto gain estimates
  EQ level change; it is not a limiter. Positive boosts may clip your downstream
  chain: leave headroom and adjust output.

## Factory presets
122 instrument and bus-specific starting points, including separate high-to-low
Tom 1, 2, 3, 4 and 5 categories. The five tom fundamental ranges are estimates,
not measurements of your SD3 library. A drum's actual tuning, mic channel, samples,
and rest of the mix determine whether a preset needs adjustment.

See FACTORY-PRESETS.txt for the full list.

## DSP tests
The independent C++17 core is tested across 44.1, 48, 96, and 192 kHz; mono and
stereo channel paths; linked, independent L/R, and M/S modes; response mathematics;
all factory presets; intensity zero; bypass; bounded smart corrections and silence
rejection. This does not validate the VST3 wrapper, Windows display, or DAW scanning.
Test again using your DAW once compiled.

Linux/macOS independent core test (no JUCE needed):
```
g++ -std=c++17 -O2 Tests/CoreTests.cpp -o core_tests
./core_tests
```

## Project contents
- Source/EQCore.h — realtime EQ and analysis algorithms
- Source/Presets.h — factory preset data
- Source/PluginProcessor.* — JUCE parameters, host state, audio process and routing
- Source/PluginEditor.* — original dark-metal interface, plot, meters and controls
- Design/Approved_Interface_Concept.png — visual reference only; not a screenshot
  of the built plugin
- Tests/CoreTests.cpp — standalone DSP regression checks
- BUILD-WINDOWS.bat and INSTALL-VST3.bat — Windows build and install scripts
