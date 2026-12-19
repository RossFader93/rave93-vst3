# ROSS FADER // RAVE 93 NATIVE

## Windows x64 VST3 — private live-chord UI prototype 0.3.0

A native DAW instrument separate from the FM-1 firmware and its browser
emulator. The 0.3.0 update includes the complete custom Ross Fader interface and
adds MIDI-driven voice feedback. Factory sound data is unchanged. The only
engine code addition is a read-only snapshot of its four voice slots.

### What is included
- All 160 original factory presets, four voices, pad crossfade sustain,
  sampled rave chords, analogue chord and bass synthesis, stereo delay
  and modulation.
- A 1024 × 760 aqua/pink desktop interface with the supplied Ross Fader logo.
- Preset categories, searchable names and chord qualities, scrollable list,
  previous/next and a reference voicing for every preset.
- Cutoff, attack, release, space and output controls connected to the
  original six host parameters (including factory preset). Their parameter
  IDs, ranges, ordering and plugin ID have not changed.
- Audition keyboard, octave controls and a live chord panel showing up to
  four held/sustained voices, each with the patch used at note-on.
- Aqua incoming MIDI keys and pink generated nominal chord pitches, with
  automatic keyboard octave following when an input note is outside the
  visible range.
- Last-trigger fallback for short notes and a C4 factory reference before
  playing. Five non-automatable output parameters carry voice telemetry;
  the original six instrument parameters retain their IDs and ranges.

### Chord information
All presets preserve the original source voicing; no new PCM or synthesis
behavior was introduced by this update. PRESETS.md gives each patch's source
intervals, factory tuning and example notes. The sample voicings come from
the original RAVE 93 v0.2 / v0.3 pad-generator definitions and v0.4 analogue
stab definitions; historical v0.6 PCM was compared against current data
and all twelve pad arrays and eight decoded stab arrays matched. Live
analogue intervals and transposition come directly from factory tables.
Chord names describe nominal programmed pitches, not detected pitches.
The actual sound includes drift, detune, modulation, filtering and pitch
range limits. The display follows MIDI entering the processor, including
DAW clips and external controllers, rather than analysing audio; the chord
labels are factory qualities. Clamped transposition / oscillator range limits
are shown as "limited." Held or sustained voices appear until released,
stolen, or naturally ended. Release and stereo-delay tails are intentionally
excluded. The last input remains a reference after every voice is released.
Delivery of output parameter updates depends on the VST3 host and is
sampled per processing block; very short overlapping notes may not all
appear simultaneously. The last MIDI trigger is retained even when a note
begins and ends within one block. On-screen audition has its own immediate
local keyboard preview.
Playing one key already triggers the selected voicing. Bass presets have
root and sub-octave oscillators, not major/minor chords.

### Build a private Windows test
Use the existing rave93-vst3 repository (NOT the FM-1 firmware repository).
Make a development branch named native-ui-dev (or use it if it already exists),
overlay the update archive
at the repository root and commit all files. Push that branch to the private
repository. The included workflow builds on main and native-ui-dev.
Download the RAVE93Native-Windows-x64-CHORD-PROTOTYPE artifact once build/tests
succeed. Install using INSTALL.txt. Keep the verified 0.1.0 bundle for rollback.

### Native build from source
Install C++17 compiler, CMake, Ninja and Git. The dependency-free core test:

    cmake -S . -B build-core -G Ninja -DRAVE93_BUILD_VST3=OFF
    cmake --build build-core
    ctest --test-dir build-core --output-on-failure

For Windows, use MinGW-w64 x64 as in the CI workflow:

    git clone --recursive https://github.com/DISTRHO/DPF.git DPF
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target RAVE93Native-vst3

The CI workflow records the DPF commit/submodule revisions and binary
checksum. Pin the DPF revision after the verified UI build.

### Testing and limits
0.1.0's actual MIDI playback and fast offline export were confirmed by the
project owner in Cubase. Local tests for the unchanged DSP were rerun with
all 160 patches; see TEST_RESULTS.txt. The custom editor's event handling
was exercised locally using a mock UI API and the visual layout preview
is generated from those same draw commands (not a Windows screenshot).
The actual 0.3.0 DPF/OpenGL wrapper has not yet been built or tested on
Windows here. Validate host parameter sync, keyboard focus, audition
routing, desktop scaling, state restoration, MIDI and offline export.
The mock test is not proof that Cubase forwards VST3 output parameters.
Validate live chord updates from clips and keyboards, sustain, overlapping
notes, preset changes, short notes and transport stop in Cubase.

No internal sequencer, expanded polyphony, editable chord voicings, preset
favourites or DAW tempo sync in this update. The core has a 44.1 kHz
internal rate with causal linear conversion at other rates; this is an early
resampler, not a production-quality arbitrary-rate anti-aliasing converter.
Offsets update per audio block. FM-1 saved patterns and edited patches
are not portable to this native prototype.
