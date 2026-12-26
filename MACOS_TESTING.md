# Experimental macOS VST3 candidate

The manually triggered GitHub Actions workflow is preparation, not a Mac
release. It builds a Universal VST3 (arm64 and x86_64), aimed at macOS 11+
as a compiler deployment target, checks the two slices and bank hashes,
and ad-hoc signs the complete bundle after adding the PCM files. This is
not Developer ID signing or Apple notarization. Minimum supported OS and
DAW versions will only be announced after testing.

Once the workflow is on the default branch, use GitHub Actions > Native
VST3 experimental candidate (macOS Universal) > Run workflow. Download
the outer Actions artifact and extract the inner experimental ZIP; keep
its folder structure and executable permissions. Verify SHA256SUMS and
record the build source commit and DPF revisions.

Test on an Intel Mac and Apple Silicon Mac in a VST3-capable DAW, starting
with fresh projects and retaining previous plugins and projects separately.
Standard per-user location: ~/Library/Audio/Plug-Ins/VST3/
Copy the complete RAVE93Native.vst3 folder, not its Mach-O file.
Do not bypass macOS security controls. If Gatekeeper blocks the candidate,
record the message; a trusted distribution signing/notarization plan is
needed before a public Mac release.

Check scan/open, user interface and PCM BANK READY. Test all six piano
sounds, low/high keys, velocity, sustain, preset-reset, mixer layers,
chopper, project recall, automation, offline rendering and multiple
instances. Check no duplicate plugin IDs or broken project recall.
Record macOS version, CPU architecture and DAW version for each result.
There is no Audio Unit or Logic-compatible build in this workflow.
