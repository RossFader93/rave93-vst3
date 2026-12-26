# RAVE93 Native v0.5.1 — PCM PIANO SYNDICATE MKIII

Windows x64 public beta based on the v0.4.1 foundation. No Pattern Machine.
The piano sounds are based on the six approved MKIII offline auditions.

## The engine
- 90 isolated stereo grand-piano samples: 30 chromatic anchors in minor thirds
  from A0 to C8, three velocity layers, with pitch interpolation between roots.
- 44.1 kHz / 16-bit PCM, three bank files (~81 MiB total); tails are capped at
  5.5 seconds with a fade. Natural decay; no indefinite sample looping.
- Up to 32 sounding pitches per piano layer, shared sample memory between
  instances using the same bank path. Independent MIDI sustain and effects.
- REAL GRAND, WAREHOUSE 91, DIGITAL RUSH, HARDCORE PRESSURE, JAZZ CELLAR,
  JUNGLE SAMPLER. Original piano sound designs, not literal M1/JD-800 ROM presets.
- Hammer, brightness, body, detune, attack, release, crunch, drive, chorus,
  space, tempo echo and feedback offsets; velocity response, 14 chord modes,
  inversions, spread, sub octave, four editable custom intervals.
- PIANO layer has independent on/off, volume, stereo balance, note range
  and shared 16-step chopper depth, even with MUTATOR disabled.
- A/B/C and MUTATOR remain available. Piano is OFF by default to preserve
  existing projects. Old parameter indices and plugin identity remain unchanged.

## Operation
Enable PIANO from the layer tabs or mixer. To audition only the piano,
disable A/B/C and MUTATOR. Choose a preset. SINGLE is the default chord mode:
play your own chords, or select a chord type for a one-key voicing.
Clicking a piano factory preset (including the current one) restores its
12 tone/FX offsets to zero relative to its own factory sound, restores
100% velocity response, SINGLE chord mode, close voicing, zero inversions,
sub octave off and the original custom intervals. Mixer level, pan,
on/off, split and chop depth do not change. The shared chopper settings
are not changed. A/B/C factory selection similarly resets its four tone
offsets. MUTATOR factory selection retains its existing full-patch behavior.
Host parameter automation and project recall continue to set parameters
independently; they do not implicitly clear saved/automated edits.
Use the MUTATOR or PIANO page to edit the shared chopper steps, division,
swing and gate. Chopper depth can be set independently in the mixer.
The piano chopper precedes its spatial effects, so tails may ring through.
The bank-ready indicator confirms the plugin loaded all three files;
if it is not ready, check the bundle's Contents/Resources directory.
No piano audio is generated if a bank is missing or malformed.

## Packing and source
The CMake VST3 target copies the PCM banks and sample licence into
RAVE93Native.vst3/Contents/Resources. Keep the complete folder together.
The Windows CI artifact verifies the bank copies and records SHA-256 hashes.
The adapted data is CC BY 3.0, derived from Salamander Grand Piano V3
(Alexander Holm; kinwie SFZ conversion). The code is GPL-3.0-only.
See LICENSES/Salamander-CC-BY-3.0.txt, resources/PIANO_SAMPLE_ATTRIBUTION.txt,
resources/SALAMANDER_SOURCE_SHA256.txt and resources/PIANO_BANK_SHA256.txt.
Rebuild the bank if needed using Python 3, NumPy, curl and FFmpeg:
```sh
python tools/fetch_piano_samples.py piano-sample-source
(cd piano-sample-source/samples && sha256sum -c ../../resources/SALAMANDER_SOURCE_SHA256.txt)
python tools/make_piano_bank.py piano-sample-source/samples resources
```
The upstream sample hashes pin the input bytes; different FFmpeg/NumPy
versions may change generated PCM bytes. The delivered bank hashes pin the
exact tested output. The approved audition used offline processing; the native
engine implements comparable real-time processing, not a bit-identical render.

## Validation and troubleshooting
1. Download the official release ZIP and verify its SHA-256.
2. Back up v0.4.1 outside VST3 scan paths; install the complete new bundle.
3. Create a fresh Cubase project. Enable PIANO; check PCM BANK READY.
4. Solo and audition all six sounds; play low/high notes and soft/loud notes.
5. Check extended chords, sustain, mixer layers, chop with MUTATOR off,
   and saved project reload. Test old project copies and offline WAV export.
6. Check memory and CPU, quality at normal project sample rates, and
   independent instances. Report issues with your OS, DAW and sample rate.
The owner confirmed piano playback, factory preset reset, mixer settings
and saved-project recall in Cubase. See TEST_RESULTS.txt for exact scope.
