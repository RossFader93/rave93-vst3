# Licensing and attribution

Native RAVE 93, GPL-3.0-only. The original firmware is
https://github.com/RossFader93/rave93 by Ross Fader; it is based on
FOMA (https://github.com/konsumer/foma), Felucca, SLOOP and Dinghy.
The PCM data, preset definitions, motion and analogue wave tables, and
sustain loop metadata are ported directly from RAVE 93 v1.2.0; see the
original repository's SOUND_LIBRARY.md for sound provenance. The note
increment helper is adapted from FOMA platform/common.c. The source and
notice remain available under the original GPL. No M-VAVE proprietary
firmware, factory ROM, or external samples are bundled.

The DAW wrapper uses the DISTRHO Plugin Framework
(https://github.com/DISTRHO/DPF), under its own permissive licence terms.
The Windows build records the exact DPF commit and recursive submodule
revisions. Retain the applicable dependency licence notices and complete
corresponding source when preparing any public binary distribution.
For public distribution, provide the tested binary and its complete corresponding
source archive, including pinned DPF and its recursive submodules.

## Native editor resources
The native editor and derived preset catalogue are GPL-3.0-only. Chord
metadata derives from the original RAVE 93 generator history and current
factory definitions. The Ross Fader logo is provided by the project owner.
Embedded ASCII subsets of the DejaVu Sans regular and bold oblique fonts
are covered by the notices in LICENSES/DejaVu.txt. Retain those notices
alongside future distributed binaries and source.

## MUTATOR integration

The new MUTATOR oscillator, voice synthesis, modulation, pitch contour,
chopper and FX implementation are original GPL-3.0-only code. They use
mathematically generated waveforms, not Roland firmware, ROMs, factory
samples, recordings, or third-party instrument assets. Alpha/Juno-style
references describe a synthesis inspiration, not an exact emulation or
an affiliation with Roland. The original RAVE 93 asset notices above
remain applicable. DPF and font notices remain unchanged.
