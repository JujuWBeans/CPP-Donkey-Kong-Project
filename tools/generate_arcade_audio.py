#!/usr/bin/env python3
"""Regenerate Phase 6B's original mono PCM audio with Python 3."""

import math
from pathlib import Path
import random
import struct
import wave

RATE = 22050
DESTINATION = Path(__file__).resolve().parents[1] / "assets" / "audio"


def tone(seconds, start, end=None, shape="triangle", level=0.24, grit=0.0):
    """Linear frequency sweep, with a short edge ramp and seeded low-pass noise."""
    end = start if end is None else end
    rng = random.Random(3150)
    phase = filtered_noise = 0.0
    count = round(seconds * RATE)
    for sample in range(count):
        fraction = sample / count
        phase = (phase + (start + (end - start) * fraction) / RATE) % 1
        if shape == "pulse":
            signal = 1 if phase < 0.29 else -0.29 / 0.71
        elif shape == "square":
            signal = 1 if phase < 0.5 else -1
        else:
            signal = 1 - 4 * abs(phase - 0.5)
        filtered_noise += 0.28 * (rng.uniform(-1, 1) - filtered_noise)
        envelope = min(1.0, sample / 44, (count - sample - 1) / 128) * (1 - 0.26 * fraction)
        yield level * envelope * ((1 - grit) * signal + grit * filtered_noise)


def silence(seconds):
    return [0.0] * round(seconds * RATE)


def notes(pitches, beat, shape="pulse", level=0.16):
    samples = []
    for pitch in pitches:
        slot = silence(beat)
        if pitch is not None:
            frequency = 440 * 2 ** ((pitch - 69) / 12)
            audible = beat * 0.78
            for i, sample in enumerate(tone(audible, frequency, shape=shape, level=level)):
                slot[i] = sample
        samples.extend(slot)
    return samples


def phrase(lead, beat, bass=None):
    primary = notes(lead, beat)
    if bass is None:
        return primary
    backing = notes(bass, beat * 2, "triangle", 0.08)
    assert len(primary) == len(backing)
    return [a + b for a, b in zip(primary, backing)]


def write(name, samples, peak_limit):
    samples = list(samples)
    assert 0 < max(map(abs, samples)) <= peak_limit
    assert samples[0] == samples[-1] == 0
    path = DESTINATION / (name + ".wav")
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as output:
        output.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes(struct.pack("<" + "h" * len(samples), *(round(x * 32767) for x in samples)))


def main():
    # All pitches and timings are original to this project.
    effects = {
        "mario/step": tone(0.046, 360, 210, "pulse", 0.19, 0.20),
        "mario/jump": tone(0.18, 230, 950, "square", 0.25),
        "kong/thud": tone(0.10, 155, 65, "triangle", 0.28, 0.28),
        "hazards/barrel_release": tone(0.078, 290, 145, "triangle", 0.17, 0.23),
        "hazards/special_release": tone(0.13, 640, 170, "pulse", 0.22, 0.07),
        "hazards/oil_feed": tone(0.095, 195, 80, "triangle", 0.20, 0.30),
        "hazards/ignition": tone(0.19, 140, 720, "pulse", 0.27, 0.38),
        "hazards/fireball": tone(0.12, 370, 800, "triangle", 0.21, 0.12),
        "items/hammer_pickup": notes([66, 78], 0.052, level=0.22),
        "hazards/smash": tone(0.15, 490, 78, "square", 0.30, 0.44),
        "items/collectible": notes([76, 81, 80], 0.054, level=0.22),
        "items/rivet": tone(0.092, 940, 355, "pulse", 0.24, 0.13),
        "hazards/spring_impact": tone(0.084, 290, 620, "triangle", 0.17),
        "items/clearance": notes([81, 88], 0.034, level=0.17),
        "kong/collapse": tone(0.28, 160, 62, "square", 0.29, 0.60),
        "kong/fall": tone(0.56, 610, 98, "triangle", 0.25, 0.07),
        "kong/impact": tone(0.24, 140, 49, "square", 0.30, 0.41),
    }
    for name, samples in effects.items():
        write("sfx/" + name, samples, 0.30)

    # The beats chosen for layered phrases have exact frame counts at RATE.
    music = {
        "stages/girders": phrase([57, None, 60, None, 55, None, 58, None], 0.20),
        "stages/conveyor": phrase([62, None, 65, 64, None, 69, 64, None], 0.16),
        "stages/elevator": phrase([64, None, 59, None, 67, None, None, 62], 0.22),
        "stages/rivets": phrase([60, None, 63, 65, 58, None, 62, None], 0.18),
        "stages/bonus": phrase([74, None, 77, 74, 73, None, 75, None], 0.11),
        "hammer/hammer": phrase([69, 72, 76, 74, 67, 71, 75, 71], 0.12, [45, 48, 43, 47]),
        "sequences/opening": phrase([55, 58, 62, None, 65, 61, 67, None], 0.18, [43, 46, 41, 43]),
        "sequences/introduction": phrase([62, 66, 73, 74, 69, None], 0.12),
        "sequences/death": phrase([76, 71, 73, 67, 62, 65, 53, None], 0.14, [52, 47, 45, 41]),
        "sequences/stage_clear": phrase([67, 72, 76, 74, 79, 77, 81, None], 0.10),
        "sequences/reunion": phrase([69, 73, 78, 76, 71, 74, 81, None], 0.12, [50, 54, 55, 57]),
    }
    for name, samples in music.items():
        write("music/" + name, samples, 0.24)


if __name__ == "__main__":
    main()
