# RAVE93 Native v0.5.1 — PIANO SYNDICATE public beta

ROSS FADER // RAVE 93 // JUNGLE TECHNOLOGY

A free, open-source five-layer jungle and rave VST3 instrument for Windows x64.
The original native sounds and MUTATOR hoovers now share the instrument
with a dedicated stereo PCM piano engine.

## New in v0.5.0 / v0.5.1

- PIANO SYNDICATE MKIII: REAL GRAND, WAREHOUSE 91, DIGITAL RUSH,
  HARDCORE PRESSURE, JAZZ CELLAR and JUNGLE SAMPLER.
- 90 sampled isolated piano notes, three playing strengths, 30 sampled
  keyboard positions, 32 sounding pitches and MIDI sustain.
- 14 chord modes, including extended jazz voicings, custom intervals,
  inversions, spread and octave doubling.
- Piano tone shaping, saturation, detune, stereo effects, vintage crunch,
  tempo echo and independent chop depth.
- v0.5.1 fixes factory selection: PIANO reloads sound/voicing controls;
  A/B/C reset tone offsets. Mixer controls and shared rhythm are retained.
  The existing MUTATOR patch-load behavior is unchanged.
- A/B/C retain the 160 original presets; MUTATOR retains its 12 starting
  patches, including four dedicated Mentasm-style variations.

## Install and compatibility

The owner confirmed piano playback, preset reset, mixer settings and
saved-project recall in Windows Cubase. Windows x64 only, unsigned public
beta; no macOS binary is included. Other hosts and OSes are unvalidated.
The original plugin identity and parameter IDs are unchanged. PIANO is
disabled by default on a fresh instance.

Back up the previous bundle outside VST scan locations and your projects.
Extract the complete ZIP, copy the *entire* RAVE93Native.vst3 bundle to
C:\Program Files\Common Files\VST3 and reopen the DAW. Never remove
Contents/Resources; it contains the required piano data and licences.

See the exact build and hash in TEST_RESULTS.txt, the instructions in
INSTALL.txt, and the complete source archive for corresponding sources.
Mac candidate workflow is experimental and requires real Mac testing;
there is no Mac download for this release.

## Licences and provenance

GPL-3.0-only code; piano sample data CC BY 3.0 (Salamander Grand Piano V3,
Alexander Holm, SFZ/FLAC remapping by kinwie). Attribution and licence
included. Original piano sound designs and synthesis, not commercial
ROMs or factory-preset copies. No Pattern Machine.
