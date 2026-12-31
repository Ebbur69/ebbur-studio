"""Recorded sounds: 8-bit signed samples at 16 kHz, played by the Z80. The drum kits are worked out here."""
import base64
import math
import random

RATE = 16000
KITS = ("chip", "studio", "deep", "electro")        # "chip" uses the FM and noise channels, no recordings
HITS = ("kick", "snare", "hat", "tom", "crash")


def decode(text):
    """The project's base64 text as bytes, or b'' when it is broken."""
    try:
        return base64.b64decode(text or "", validate=True)
    except (ValueError, TypeError):
        return b""


def pad(data):
    """The driver plays whole blocks of 256 bytes."""
    return data + bytes(-len(data) % 256)


def recorded(sound):
    """A sound's own recording at its volume, or b'' when it has none."""
    if sound.get("wave") != "recorded":
        return b""
    v = sound.get("volume", 15)
    v = max(0, min(15, v)) if isinstance(v, (int, float)) else 15
    turn = bytes(int((b - 256 if b > 127 else b) * v / 15) & 255 for b in range(256))
    return pad(decode(sound.get("pcm")).translate(turn))


def _tone(n, f0, f1, fall, decay):
    """A sine that falls from f0 to f1."""
    out, ph = [], 0.0
    for i in range(n):
        t = i / RATE
        ph += (f1 + (f0 - f1) * math.exp(-t * fall)) / RATE
        out.append(math.sin(ph * 2 * math.pi) * math.exp(-t * decay))
    return out


def _noise(n, decay, low, high, seed):
    """Noise with the bass (low) and the treble (high) taken off; both 0..1."""
    r, out, a, b = random.Random(seed), [], 0.0, 0.0
    for i in range(n):
        v = r.uniform(-1, 1)
        a += (v - a) * high
        b += (a - b) * low
        out.append((a - b) * math.exp(-i / RATE * decay))
    return out


def _metal(n, decay, seed):
    """Six clashing squares, the way drum machines make cymbals."""
    fs = [2050, 2960, 3690, 4610, 5230, 6170]
    hiss = _noise(n, decay, .5, 1, seed)
    return [(sum(1 if (i * f / RATE) % 1 < .5 else -1 for f in fs) / 6 * math.exp(-i / RATE * decay) + h) * .5 for i, h in enumerate(hiss)]


def _mix(level, drive, *parts):
    """Adds (volume, wave) pairs, drives them a little and turns them into signed bytes."""
    n = max(len(w) for _, w in parts)
    s = [math.tanh(sum(v * w[i] for v, w in parts if i < len(w)) * drive) for i in range(n)]
    top = max(map(abs, s)) or 1
    fade = min(n, 256)
    return bytes(int(round(v / top * level * min(1, (n - i) / fade))) & 255 for i, v in enumerate(s))


def drum(kit, hit):
    if kit == "deep":
        return {"kick": lambda: _mix(118, 2.2, (1, _tone(5600, 150, 42, 26, 8)), (.4, _noise(250, 160, .1, .6, 1))),
                "snare": lambda: _mix(104, 1.8, (.8, _tone(3600, 260, 150, 40, 20)), (.9, _noise(4600, 13, .12, .6, 2))),
                "hat": lambda: _mix(58, 1, (1, _noise(1100, 70, .7, 1, 3))),
                "tom": lambda: _mix(110, 1.8, (1, _tone(5600, 190, 82, 14, 9)), (.2, _noise(400, 90, .1, .5, 4))),
                "crash": lambda: _mix(72, 1.2, (1, _noise(13000, 4.5, .45, 1, 5)))}[hit]()
    if kit == "electro":
        return {"kick": lambda: _mix(118, 3, (1, _tone(6600, 320, 46, 48, 6))),
                "snare": lambda: _mix(100, 2.4, (.6, _tone(2600, 330, 190, 30, 26)), (1, _noise(3400, 20, .3, 1, 6))),
                "hat": lambda: _mix(58, 1, (1, _metal(900, 75, 7))),
                "tom": lambda: _mix(108, 2, (1, _tone(5200, 340, 110, 16, 10))),
                "crash": lambda: _mix(68, 1.2, (1, _metal(12000, 5, 8)))}[hit]()
    return {"kick": lambda: _mix(120, 2, (1, _tone(3900, 210, 52, 42, 14)), (.5, _noise(300, 130, .15, .8, 9))),
            "snare": lambda: _mix(112, 2.2, (.7, _tone(2400, 310, 185, 50, 26)), (1, _noise(3300, 21, .2, .85, 10))),
            "hat": lambda: _mix(60, 1, (.8, _noise(800, 90, .75, 1, 11)), (.5, _metal(800, 90, 12))),
            "tom": lambda: _mix(112, 1.7, (1, _tone(4300, 240, 108, 20, 12)), (.25, _noise(300, 120, .1, .6, 13))),
            "crash": lambda: _mix(74, 1.3, (.8, _noise(11500, 5.5, .5, 1, 14)), (.5, _metal(11500, 6, 15)))}[hit]()
