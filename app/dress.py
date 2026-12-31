"""Ground with a big picture in it: every tile shows its own piece of a wall of 128 x 128 pixels.

A tile has "wall" (a name in the project's "walls"), a "mask" with one digit per pixel, and maybe a "drop":
  0  the tile's own pixel         1  the wall shows through          2  the same wall, small and dark, far behind
  3  the tile's own pixel, but the edge of the tile above may hang down over it
"outline" is the picture of a loop without what is drawn round it: that is what a runner feels.
The drop is what hangs down into the tile below: the lower half of thick grass, snow or a stone slab.
app/ui/terrain.js has the same few lines for the editor."""
SIZE = 128


def dark(wall, x, y):
    """The wall far behind. Its colour is e, or the digit after the picture of the wall."""
    return "1" if wall[y * 2 % SIZE * SIZE + x * 2 % SIZE] in "1237" else wall[SIZE * SIZE:] or "e"


def dressed(tile, above, walls, x, y):
    """The pixels of a tile at a place in a level. above: the tile over it, or None."""
    mask, wall = tile.get("mask"), walls.get(tile.get("wall"))
    px = tile["px"]
    if not mask or not wall or len(mask) != 256 or len(wall) not in (SIZE * SIZE, SIZE * SIZE + 1):
        return px
    drop = above.get("drop") if above and above.get("wall") == tile["wall"] else None
    ax, ay = x % 8 * 16, y % 8 * 16
    out = []
    for i in range(256):
        c, k, a, b = px[i], mask[i], i % 16, i // 16
        if k != "0" and drop and drop[i] != "0" and k != "2":
            c = drop[i]
        elif k == "1" and c == wall[b * SIZE + a]:              # a pixel somebody painted over stays
            c = wall[(ay + b) * SIZE + ax + a]
        elif k == "2" and c == dark(wall, a, b):
            c = dark(wall, ax + a, ay + b)
        out.append(c)
    return "".join(out)


def level(tiles, walls, m, w, made=None):
    """The map with a tile of its own for every look. Gives the new map and the tiles with the new ones last."""
    tiles, out, known, made = list(tiles), [], {}, {} if made is None else made
    for i, v in enumerate(m):
        t = tiles[v] if 0 <= v < len(tiles) else tiles[0]
        if not t.get("mask"):
            out.append(v)
            continue
        x, y = i % w, i // w
        a = m[i - w] if y else -1
        above = tiles[a] if 0 <= a < len(tiles) and tiles[a].get("drop") else None
        key = v, a if above else -1, x % 8, y % 8
        if key not in known:
            look = dressed(t, above, walls, x, y), t.get("type"), t.get("pal"), bool(t.get("front")), t.get("outline")
            if look not in made:
                made[look] = len(tiles)
                tiles.append(dict(t, px=look[0], mask=None, drop=None))
            known[key] = made[look]
        out.append(known[key])
    return out, tiles
