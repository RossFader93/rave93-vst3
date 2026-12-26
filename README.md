# ROSS FADER // RAVE 93 NATIVE

## JUNGLE TECHNOLOGY

**Windows 64-bit VST3 — v0.5.1 PIANO SYNDICATE public beta**

Five simultaneous sound layers: atmospheric jungle pads, rave chord stabs,
analogue-style bass, MUTATOR hoovers and Mentasm-style sounds, and the new
PCM PIANO SYNDICATE. An original instrument inspired by early 1990s rave
and jungle, inside your DAW with no FM-1 hardware required.

## Download

- [Windows x64 VST3 v0.5.1](https://github.com/RossFader93/rave93-vst3/releases/download/v0.5.1/RAVE93Native-v0.5.1-Windows-x64.zip)
- [Complete corresponding source](https://github.com/RossFader93/rave93-vst3/releases/download/v0.5.1/RAVE93Native-v0.5.1-complete-source.zip)
- [SHA-256 checksums](https://github.com/RossFader93/rave93-vst3/releases/download/v0.5.1/SHA256SUMS.txt)
- [User manual (PDF)](docs/RAVE93_Native_v0.5.1_User_Manual.pdf)
- [Website](https://rossfader93.github.io/rave93/vst3.html)
- [Previous releases](https://github.com/RossFader93/rave93-vst3/releases)

## What's new

- **PIANO SYNDICATE MKIII**: six original acoustic, house, digital, hardcore,
  jazz and vintage sampler-inspired piano sounds.
- 90 stereo multisamples, 30 sampled notes, three velocity layers and up to
  32 sounding pitches in PIANO; MIDI sustain and natural finite decay.
- 14 piano chord modes, including single-note, extended jazz voicings,
  custom intervals, inversions, spread and sub-octave doubling.
- 12 tone and FX controls, including hammer, brightness, body, detune,
  attack, release, crunch, drive, chorus, space, tempo echo and feedback.
- Factory selection restores piano settings and A/B/C tone offsets;
  mixer settings and shared chopper stay intact.
- The original 160-preset library and twelve MUTATOR patches are unchanged.

![PIANO tab in Cubase, edited REAL GRAND patch](docs/RAVE93_v0.5.1_Piano_Cubase.webp)

![Five-layer mixer in Cubase, PIANO enabled](docs/RAVE93_v0.5.1_Mixer_Cubase.webp)

Actual Cubase captures supplied by the project owner (edited settings shown).

## Core features

- A/B/C: independent 160-preset library per layer; four MIDI voices each.
- MUTATOR: 12 original PWM saw/pulse and detuned saw-stack starting patches,
  including four Mentasm-style variations; four MIDI voices.
- Independent on/off, level, stereo balance, MIDI key range and chop depth.
- Shared 16-step rhythmic chopper, tempo division, swing and gate; any layer
  can be chopped with MUTATOR disabled.
- Audition keyboard, native live voicing display and automatable controls.

## Compatibility and installation

Windows x64 VST3, unsigned public beta. The project owner confirmed the
v0.5.1 piano sound, preset resets, mixer settings and saved-project recall
in Cubase. macOS workflow is an experimental build candidate only; no Mac
binary is released or host-validated. Other hosts, macOS and Linux are
unvalidated. See [TEST_RESULTS.txt](TEST_RESULTS.txt) for precise scope.

The plugin identity and existing parameter IDs are retained. Only A is
enabled on a fresh instance. Back up old projects and the entire VST3
bundle outside plugin scan paths. Install the complete folder; the PIANO
engine requires the three included PCM banks in Contents/Resources.

Clicking a MUTATOR factory patch loads its shared rhythm parameters;
A/B/C and PIANO factory selection preserves them. Native chopper follows
native effects; MUTATOR and PIANO chopping precedes their spatial FX.
See [INSTALL.txt](INSTALL.txt), [PRESETS.md](PRESETS.md),
[PIANO_SYNDICATE.md](PIANO_SYNDICATE.md) and [RELEASE_NOTES.md](RELEASE_NOTES.md).

## Source, licences and support

The complete source package includes the exact tested source, PCM bank,
pinned DPF/Pugl source, licence notices and version records. GPL-3.0-only
code; piano PCM data is separately CC BY 3.0 (Salamander Grand Piano V3,
Alexander Holm; FLAC/SFZ remapping by kinwie). See [LICENSING.md](LICENSING.md).
No hardware ROM or commercial preset assets are included.

Optional support: [Donate via PayPal](https://paypal.me/RossFader93).
All RAVE 93 firmware and plugins remain free and open source.

- [YouTube](https://www.youtube.com/@RossFaderMusic)
- [Kniteforce Revolution](https://kniteforcerevolution.com/store)
- [RAVE 93 FM-1 firmware](https://rossfader93.github.io/rave93/)

RAVE 93 Native is an independent project.
