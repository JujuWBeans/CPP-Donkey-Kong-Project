# Phase 6B audio provenance

Every `.wav` below this directory is original procedural audio generated for this project by Codex using [`generate_arcade_audio.py`](../../tools/generate_arcade_audio.py). The original phrases, sweep parameters, and rendered WAVs are dedicated to the public domain under [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/). This dedication covers the Phase 6B audio only.

The generator renders mono 22,050 Hz, signed 16-bit PCM. It uses triangle, square, and pulse waves, linear frequency sweeps, seeded low-pass noise, a short attack and release ramp, and a mild decay. Music uses short gated notes, rests, and occasional triangle-wave bass. The generator checks silent boundaries and peak limits of 0.30 for effects and 0.24 for music. Run `python3 tools/generate_arcade_audio.py` at the repository root to regenerate the WAVs. Python is only needed for regeneration.

The arcade references informed cue placement and sound design. The WAVs contain only the samples synthesized by this generator. For the full file inventory and routing, see [Audio design](../../docs/AUDIO.md).
