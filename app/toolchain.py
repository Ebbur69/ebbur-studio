"""Compiles C files into a Sega Genesis ROM with the bundled SGDK tools.

Every path handed to gcc is relative to the build folder, so the program works
from folders with long names, spaces or non-English letters.
"""
import os
import re
import struct
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
BUILD = os.path.join(ROOT, "build")
SGDK = os.path.join(ROOT, "tools", "sgdk")
REL_SGDK = "../tools/sgdk"
REL_ENGINE = "../engine"

INCLUDES = ["-I.", "-I" + REL_ENGINE, "-I" + REL_SGDK + "/inc", "-I" + REL_SGDK + "/res"]
BASE_FLAGS = [
    "-DSGDK_GCC", "-m68000", "-Wall", "-Winit-self", "-Wno-shift-negative-value", "-Wno-main",
    "-Wno-unused-parameter", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
    "-fms-extensions", "-B" + REL_SGDK + "/bin/",
] + INCLUDES
OPT_FLAGS = ["-O3", "-fno-web", "-fno-gcse", "-fomit-frame-pointer"]
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)


class BuildError(Exception):
    pass


def run(tool, args):
    exe = os.path.join(SGDK, "bin", tool + ".exe")
    env = dict(os.environ)
    env["PATH"] = os.path.join(SGDK, "bin") + os.pathsep + env.get("PATH", "")
    env["LC_ALL"] = "C"
    try:
        p = subprocess.run([exe] + args, cwd=BUILD, env=env, stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           creationflags=NO_WINDOW, timeout=180)
    except OSError as e:
        raise BuildError("Could not start %s: %s" % (tool, e))
    except subprocess.TimeoutExpired:
        raise BuildError("%s took too long and was stopped." % tool)
    out = p.stdout.decode("utf-8", "replace")
    if p.returncode:
        raise BuildError(out.strip() or "%s failed (code %d)" % (tool, p.returncode))
    return out


def _newer(target, sources):
    if not os.path.exists(target):
        return False
    t = os.path.getmtime(target)
    return all(os.path.getmtime(s) <= t for s in sources)


def compile_c(src, obj, deps=(), more=(), last=()):
    """src is relative to the build folder. Skipped when obj is up to date."""
    full = [os.path.join(BUILD, s) for s in (src,) + tuple(deps)]
    if _newer(os.path.join(BUILD, obj), full):
        return ""
    kind = ["-x", "assembler-with-cpp", "-Wa,--register-prefix-optional,--bitwise-or"] if src.endswith(".s") else []
    return run("gcc", kind + list(more) + BASE_FLAGS + OPT_FLAGS + list(last) + ["-c", src, "-o", obj])


def ascii_field(text, size):
    text = re.sub(r"[^\x20-\x7e]", "", text)
    return text[:size].ljust(size).encode("ascii")


def rom_header(title, author):
    name = ascii_field(title.upper() or "GENESIS GAME", 48)
    h = b"SEGA MEGA DRIVE " + ascii_field("(C)HOME 2026", 16) + name + name
    h += b"GM 00000000-00" + b"\0\0" + ascii_field("J", 16)
    h += struct.pack(">IIII", 0, 0xFFFFF, 0xE0FF0000, 0xE0FFFFFF)
    h += b"RA\xf8\x20" + struct.pack(">II", 0x200001, 0x203FFF) + b" " * 12     # memory with a battery: saved games
    h += ascii_field("BY " + author.upper() if author else "", 40) + ascii_field("JUE", 16)
    assert len(h) == 256, len(h)
    return h


def link(objs, header, rom_name):
    os.makedirs(os.path.join(BUILD, "out"), exist_ok=True)
    head = os.path.join(BUILD, "out", "rom_head.bin")
    old = open(head, "rb").read() if os.path.exists(head) else b""
    if old != header or not os.path.exists(os.path.join(BUILD, "sega.o")):
        with open(head, "wb") as f:
            f.write(header)
        run("gcc", ["-x", "assembler-with-cpp", "-Wa,--register-prefix-optional,--bitwise-or"]
            + BASE_FLAGS + ["-c", REL_SGDK + "/boot/sega.s", "-o", "sega.o"])
    run("gcc", ["-m68000", "-B" + REL_SGDK + "/bin/", "-n", "-T", REL_SGDK + "/md.ld", "-nostdlib",
                "sega.o"] + objs + [REL_SGDK + "/lib/libmd.a", REL_SGDK + "/lib/libgcc.a",
                                    "-o", "rom.out", "-Wl,--gc-sections"])
    run("objcopy", ["-O", "binary", "rom.out", "rom.bin"])
    with open(os.path.join(BUILD, "rom.bin"), "rb") as f:
        rom = bytearray(f.read())
    used = len(rom)
    rom += b"\0" * (-len(rom) % 131072)
    if len(rom) > 4 * 1024 * 1024:
        raise BuildError("The game is larger than 4 MB, the most a Genesis cartridge can hold.")
    struct.pack_into(">I", rom, 0x1A4, len(rom) - 1)
    total = sum(struct.unpack(">%dH" % ((len(rom) - 512) // 2), bytes(rom[512:]))) & 0xFFFF
    struct.pack_into(">H", rom, 0x18E, total)
    path = os.path.join(BUILD, rom_name)
    with open(path, "wb") as f:
        f.write(rom)
    return path, used
