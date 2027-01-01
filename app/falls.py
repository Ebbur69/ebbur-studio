"""Waterfalls in a background. The picture stays as it was drawn; from the pixels inside a waterfall's box come eight
frames where the water falls 16 lines and is back where it began. The engine loads one of them at a time.
app/ui/falls.js shows the same in the editor: change both."""

FRAMES, LOOP, STEP = 8, 16, 2
MOST, ROOM = 12, 64                     # boxes in a picture, and moving patterns in a level


def boxes(pic, w, h):
    """The boxes [x, y, width, height] that make sense for a picture of this size."""
    out = []
    for q in (pic.get("falls") or [])[:MOST]:
        if isinstance(q, (list, tuple)) and len(q) == 4 and all(isinstance(v, int) for v in q):
            x, y = max(0, q[0]), max(0, q[1])
            wide, high = min(w, q[0] + q[2]) - x, min(h, q[1] + q[3]) - y
            if wide > 0 and high > 0:
                out.append((x, y, wide, high))
    return out


def lane(run, shades, x):
    """16 pixels of falling water. A column that is all one colour gets a dash of another, or nothing would move."""
    out = [run[n % len(run)] for n in range(LOOP)]
    most = max(sorted(set(out)), key=out.count)
    other = next((s for s in shades if s != most), None)
    if other and out.count(most) > LOOP - 3:
        for n in range(4):
            out[(x * 7 + n) % LOOP] = other
    return out


def patterns(rows, falls):
    """{(row, column): the eight frames} of every 8 x 8 pattern that moves. rows: the picture, a hex digit a pixel."""
    shown = [[list(r) for r in rows] for _ in range(FRAMES)]
    touched = set()
    for x, y, w, h in falls:
        middle = [rows[b][a] for a in range(x + w // 3, x + w - w // 3) for b in range(y, y + h)]
        shades = sorted(set(middle), key=lambda s: (-middle.count(s), s))       # the water has the colours in its middle
        for a in range(x, x + w):
            b = y
            while b < y + h:
                end = b
                while end < y + h and rows[end][a] in shades:
                    end += 1
                if end > b:
                    water = lane([rows[n][a] for n in range(b, end)], shades, a)
                    for f in range(FRAMES):
                        for n in range(b, end):
                            shown[f][n][a] = water[(n - b - f * STEP) % LOOP]
                    touched |= {(n >> 3, a >> 3) for n in range(b, end)}
                b = end + 1
    out = {}
    for r, c in sorted(touched):
        frames = [tuple("".join(p[n][c * 8:c * 8 + 8]) for n in range(r * 8, r * 8 + 8)) for p in shown]
        if len(set(frames)) > 1:
            out[r, c] = frames
    return out


def load(bank, moving, change):
    """Puts the frames in the ROM, all of the first one and then all of the next. change: into the level's colours.
    Returns the first pattern, how many a frame has, and {(row, column): its number in the frame}."""
    done = {at: tuple(tuple(change(p)) for p in frames) for at, frames in moving.items()}
    order = sorted(set(done.values()))
    if not order or len(order) > ROOM:
        return 0, 0, {}
    key = tuple(order)
    if key not in bank.falls:
        bank.falls[key] = len(bank.data)
        bank.data += [frames[f] for f in range(FRAMES) for frames in order]
    return bank.falls[key], len(order), {at: order.index(v) for at, v in done.items()}


def title_strips(strips, down):
    """A background's strips as the title shows them: moved down with the picture, and never in a hurry."""
    fast = max([abs(v) for s in strips for v in (s[1], s[3])] + [1])
    slow = lambda v: v if fast <= 10 else round(v * 10 / fast)
    return [(min(s[0] + down, 256), slow(s[1]), s[2], slow(s[3]), s[4]) for s in strips]
