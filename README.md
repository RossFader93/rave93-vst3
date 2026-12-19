# ROSS FADER // RAVE 93 NATIVE

## Windows x64 VST3 prototype 0.1.0

Private development project separate from the released FM-1 firmware.
This prototype does not emulate FM-1 hardware and does not load FWSC
packages. It ports the RAVE 93 synthesis and original factory data into
an instance-local C++ engine that renders synchronously in the DAW.

### Implemented
- All 160 original factory presets, four voices, pad looping, PCM stabs,
  analogue-style oscillator synthesis, stereo delay and modulation.
- Note-on, note-off, velocity, MIDI sustain and all-notes-off in the DSP.
- 44.1 kHz internal DSP, causal linear-rate conversion at other DAW rates.
- Factory preset selection, gain, and cutoff/attack/release/space offsets
  through generic host parameters; state intended to be restored by host.
- No emulation thread, waits, USB or FM-1 hardware.
- Automatic engine checks before the Windows plugin build.

### Not implemented or verified
- The branded custom interface, preset favourites, increased polyphony,
  sequencer and DAW tempo sync are later milestones.
- The external DPF VST3 wrapper has not been compiled here; Windows CI and
  Cubase testing are required before claiming that the plugin works.
- The core supports sustain/CC panic; verify their actual VST3 host delivery.
- Linear sample-rate conversion is an initial implementation, not a
  production-quality arbitrary-rate anti-aliasing resampler.
- Offsets are block-updated; per-sample MIDI offsets are handled within the
  buffer (quantised to the internal sample grid at non-native host rates).
- No compatibility with FM-1 saved patterns or user-edited patches yet.

### Build a private Windows test using GitHub Desktop
1. Create a new PRIVATE repository named rave93-vst3, not rave93.
2. Extract this archive, copy all contents (including .github) into that
   new local repository, commit and publish the private repository.
3. In the repository's Actions tab, run "Native VST3 prototype (Windows x64)"
   from main. Download the artifact after both tests and build succeed.
4. Read INSTALL.txt and install only this prototype bundle.
5. Validate in Cubase before making a new release. The hardware project
   and Firmware Hub listing do not change.

### Native build from source
Install a C++17 compiler, CMake, Ninja and Git. For the dependency-free DSP
test, run:

    cmake -S . -B build-core -G Ninja -DRAVE93_BUILD_VST3=OFF
    cmake --build build-core
    ctest --test-dir build-core --output-on-failure

For Windows use MinGW-w64 x64 as in the CI configuration, then:

    git clone --recursive https://github.com/DISTRHO/DPF.git DPF
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target RAVE93Native-vst3

The prototype uses the DPF default branch initially, records the exact
commit and all submodule revisions in the build artifact, and should
pin that revision after the first validated Windows build.

### Cubase test
- Add RAVE 93 as an instrument. Use the generic editor.
- Test a pad, stab, analogue patch, bass, velocity and release.
- Open two instances with different presets and check isolation.
- Save a project, close it, reopen and check the chosen sound.
- Export WAV at 44.1, 48 and 96 kHz with Real Time Export disabled.
- Check both output channels, sound, timing, note releases and tails.

Factory preset indices (zero-based) are listed in PRESETS.md.

### Validation here
Linux native engine tests passed for every factory preset, 44.1/48/96 kHz
buffer invariance (64 vs 4096 frames), independent instances, note velocity,
sustain and tail decay. ASan/UBSan also passed (leak checking unavailable
in this executor). At 44.1 kHz four representative patches (0, 12, 128,
144) matched 23,040 stereo frames of the original firmware audio callback
exactly. These are DSP tests, not a successful Cubase plug-in test.
