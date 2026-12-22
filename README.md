# ROSS FADER // RAVE 93 NATIVE

## JUNGLE TECHNOLOGY

**Windows 64-bit VST3 — v0.4.1 Mentasm development candidate**

The v0.3.0 public beta remains the published, Cubase-tested release.
This branch is a development candidate, not a validated Windows build.

### New in v0.4.1

- Four dedicated Mentasm-style original sounds: MENTASM 91, DARK MENTASM, MUTATED MENTASM and MENTASM CHOP. All eight earlier MUTATOR presets remain unchanged.
- Same plugin identity, layer architecture and parameter IDs.

### Introduced in v0.4.0

- Three independent native preset layers (A/B/C), each with the complete original 160-sound library.
- Fourth layer: MUTATOR, an original Alpha/Juno-inspired PWM saw/pulse and detuned saw-stack synthesiser with continuous morph, pitch sweep/rebound, PWM, filter, drive, stereo chorus and echo.
- Up to four simultaneous MIDI voices per layer (16 total when all layers are enabled).
- Mixer with individual level, stereo balance, MIDI key range, on/off and chopper depth.
- One shared editable 16-step rhythm with division, swing and gate; each layer chooses its chop depth. Native layer chops follow native effects; MUTATOR chop precedes its chorus and echo.
- Twelve MUTATOR starting patches. Selecting one also changes the shared rhythm settings.
- Legacy parameter IDs and plugin identity retained. A is on by default; B, C and MUTATOR are off.

The timing follows host beat position where the host supplies it, otherwise an internal 140 BPM clock. Changes to key range affect new notes only; enable a layer before triggering notes. See [TEST_RESULTS.txt](TEST_RESULTS.txt) for offline checks and pending Windows/DAW validation. The screenshot and download below represent the original v0.3.0 release.

An original synthesiser inspired by early 1990s jungle and rave music.

## Download

[Download RAVE 93 Native](https://github.com/RossFader93/rave93-vst3/releases/tag/v0.3.0)

## Original v0.3.0 features

- 160 original factory presets
- Atmospheric jungle pads
- Rave chord stabs
- Analogue-style chords and bass
- Live MIDI chord identification
- Four simultaneous voices
- Colour-coded audition keyboard
- Searchable preset library
- Automatable sound controls
- Offline audio rendering

![RAVE 93 Native](docs/RAVE93_Live_Chord_Preview.png)

## Compatibility

v0.3.0 was tested in Cubase on Windows x64. v0.4.0 loaded and played successfully in Cubase in the initial owner test. v0.4.1 requires fresh Windows CI and Cubase validation. Other DAWs remain untested.
macOS is not currently supported.

## Installation

See [INSTALL.txt](INSTALL.txt).

## Source code

The complete source archive includes the pinned DPF and Pugl dependencies.
See [LICENSING.md](LICENSING.md) for attribution and licence information.

GPL-3.0-only.

## Ross Fader Music

- [YouTube](https://www.youtube.com/@RossFaderMusic)
- [Kniteforce Revolution](https://kniteforcerevolution.com/store)
- [RAVE 93 FM-1 firmware](https://rossfader93.github.io/rave93/)

RAVE 93 Native is an independent project.
