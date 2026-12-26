# ROSS FADER // RAVE 93 NATIVE

## JUNGLE TECHNOLOGY

**Windows 64-bit VST3 — v0.5.1 PIANO SYNDICATE development candidate**

This branch adds a fifth independent stereo PCM piano layer, with six original sound designs, jazz chord voicing and shared chopping. The public release remains v0.4.1 until Windows CI and owner Cubase validation pass. [PIANO_SYNDICATE.md](PIANO_SYNDICATE.md) covers the new engine and sample bank. The rest of this README describes the validated v0.4.1 foundation. Clicking a factory preset in A/B/C or PIANO restores its sound settings, while preserving mixer controls and chopper configuration.

The new images are mock-rendered editor draw commands, not DAW screenshots.

An original synthesiser inspired by early 1990s jungle and rave music.
Four simultaneous sound layers combine atmospheric jungle pads, rave chords,
analogue-style stabs and bass with the MUTATOR hoover and Mentasm-style engine.

## Download

[RAVE 93 Native releases](https://github.com/RossFader93/rave93-vst3/releases)

Choose the latest published Windows x64 ZIP and matching complete-source
archive. The v0.3.0 release remains available as a rollback option.

## Features

- Three independent native preset layers (A/B/C), each with all 160 original factory sounds.
- MUTATOR: 12 original hoover, Mentasm-style and hybrid starting patches.
- Alpha/Juno-inspired PWM saw/pulse, detuned octave saw stack and continuous morph.
- Pitch sweep/rebound, PWM, filter, drive, stereo chorus and echo.
- Up to four simultaneous MIDI voices per layer (16 total with all four enabled).
- Mixer with independent level, stereo balance, key range, on/off and chop depth.
- Shared 16-step chopper with division, swing and gate; native layers can be chopped even when MUTATOR is off.
- Searchable native library, live MIDI chord voicing display and audition keyboard.
- Automatable sound controls and offline audio rendering.

![MUTATOR editor preview](docs/RAVE93_v0.4.1_MUTATOR_Preview.png)

![Four-layer mixer preview](docs/RAVE93_v0.4.1_Mixer_Preview.png)

The images above are editor draw-command previews, not Cubase screenshots.

## What's new

See [RELEASE_NOTES.md](RELEASE_NOTES.md) for v0.4.1 changes and test status.
See [PRESETS.md](PRESETS.md) for the original native bank and MUTATOR patches.

## Compatibility

Windows x64, tested in Cubase by the project owner. Initial old-project
compatibility, four-layer project recall, independent instances and offline WAV
export passed. Other DAWs and operating systems have not been validated.
The prior v0.4.1 is an unsigned public beta. The owner confirmed playback of v0.5.0 in Cubase; v0.5.1 is a development candidate with a factory preset reset fix.

The plugin retains its original identity and parameter IDs. A is enabled
by default; B, C, MUTATOR and PIANO are off. Back up your previous plugin and projects
before upgrading. Native layer chopping runs after its native effects;
MUTATOR chopping precedes chorus and echo. The rhythmic clock follows host beat
position when supplied, otherwise an internal 140 BPM clock. Each layer has its
own chop depth; the pattern is shared, and selecting a MUTATOR factory patch
also loads its shared rhythm settings. Enable layers before triggering notes.

## Installation

See [INSTALL.txt](INSTALL.txt).

## Source code

The complete corresponding source archive belongs with the Windows release
and includes the pinned DPF and Pugl dependencies. The exact tested binary
source revision and SHA-256 are in [TEST_RESULTS.txt](TEST_RESULTS.txt).
See [LICENSING.md](LICENSING.md) for attribution and licence information.

GPL-3.0-only code. New piano sample data: CC BY 3.0 (see LICENSING.md).

## Ross Fader Music

- [YouTube](https://www.youtube.com/@RossFaderMusic)
- [Kniteforce Revolution](https://kniteforcerevolution.com/store)
- [RAVE 93 FM-1 firmware](https://rossfader93.github.io/rave93/)

RAVE 93 Native is an independent project.
