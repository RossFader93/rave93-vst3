# RAVE 93 Native v0.4.1 — Public Beta

ROSS FADER // RAVE 93 // JUNGLE TECHNOLOGY

An independent four-layer jungle and rave synthesiser for Windows x64 VST3.

## New instrument features

- Layers A, B and C: three independent instances of the original 160-preset bank.
- MUTATOR: an original PWM saw/pulse and detuned saw-stack engine, continuously morphable.
- Twelve MUTATOR factory starting patches, including MENTASM 91, DARK MENTASM, MUTATED MENTASM and MENTASM CHOP.
- Pitch contour, PWM, filter, drive, stereo chorus and ping-pong echo.
- Four MIDI voices per layer, 16 total when all are enabled.
- Independent layer level, stereo balance, on/off, MIDI key range and chop depth.
- Shared tempo-synchronised 16-step chopper with swing and gate length. Native pads, stabs, chords and bass can be chopped even with MUTATOR disabled.
- Retains original preset search, keyboard audition and live native layer chord display.

## Upgrade and compatibility

Windows x64 VST3, unsigned public beta. The owner tested this build in Cubase:
plugin playback, four-layer project recall, independent instances, offline
WAV export and older v0.3.0 project compatibility passed. The original
plugin identity and first eleven parameter IDs are retained. New layers
default to off, so only Layer A plays unless enabled.

Take a backup before upgrading. See INSTALL.txt for instructions and
TEST_RESULTS.txt for the exact tested source and VST3 binary hash.
Other hosts and macOS/Linux are not validated; broad automation and
host-tempo edge cases have not been exhaustively tested.

MUTATOR waveforms are an original mathematical synthesis implementation,
inspired by classic early rave techniques, not an exact Roland emulation.
GPL-3.0-only. Complete corresponding source and licence notices accompany
the Windows binary release.
