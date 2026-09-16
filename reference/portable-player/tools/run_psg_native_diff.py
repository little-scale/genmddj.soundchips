#!/usr/bin/env python3
"""Compare native-counter PSG state against a pinned Genesis Plus GX psg.c."""

from __future__ import annotations

import argparse
import subprocess
import tempfile
from pathlib import Path


PROFILE_VALUES = {
    "tone": (0, 1, 2, 15, 1023),
    "tone-exhaustive": tuple(
        value for value in range(1024)
        if value not in (0, 1, 2, 15, 1023)
    ),
    "noise": tuple(range(8)),
    "tone-attenuation": tuple(range(16)),
    "noise-attenuation": tuple(range(16)),
    "latch-reset": (0,),
    "dynamic": (0,),
}

DEFAULT_TICKS = 65536
PROFILE_TICKS = {
    # Two full periods of the slowest divider are sufficient to expose every
    # reload/counter boundary while keeping the 1,019-case sweep practical.
    "tone-exhaustive": 2048,
}


def compile_backends(root: Path, source: Path,
                     directory: Path) -> tuple[Path, Path]:
    (directory / "shared.h").write_text(
        "#include <stdint.h>\n"
        "#include <string.h>\n"
        "typedef uint8_t uint8;\n"
        "typedef uint16_t uint16;\n"
        "typedef enum { PSG_DISCRETE, PSG_INTEGRATED } PSG_TYPE;\n"
        "struct { int hq_psg; } config;\n"
        "struct { void *blips[1]; } snd;\n"
        "#define load_param(destination, size) do { memcpy((destination), state, (size)); state += (size); } while (0)\n"
        "#define save_param(source, size) do { memcpy(state, (source), (size)); state += (size); } while (0)\n",
        encoding="ascii",
    )
    harness = root / "tools" / "psg_native_trace.c"
    portable = directory / "portable"
    oracle = directory / "oracle"
    common = ["cc", "-std=c99", "-O2", "-Wall", "-Wextra", "-Werror"]
    subprocess.run(
        common + ["-DGMDJ_TRACE_PORTABLE", "-I", str(root / "include"),
                  str(root / "src" / "sn76489.c"), str(harness),
                  "-o", str(portable)],
        check=True,
    )
    source_define = f'-DGMDJ_GPGX_PSG_SOURCE="{source}"'
    subprocess.run(
        common + ["-Wno-sign-compare", "-DGMDJ_TRACE_GPGX", source_define,
                  "-I", str(directory), str(harness), "-o", str(oracle)],
        check=True,
    )
    return portable, oracle


def trace(executable: Path, profile: str, value: int,
          ticks: int) -> list[tuple[int, ...]]:
    result = subprocess.run(
        [str(executable), profile, str(value), str(ticks)],
        check=True, text=True, stdout=subprocess.PIPE,
    )
    return [tuple(int(field) for field in line.split(","))
            for line in result.stdout.splitlines()]


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--gpgx-source", type=Path, required=True)
    parser.add_argument("--ticks", type=int)
    parser.add_argument("--profile", action="append",
                        choices=tuple(PROFILE_VALUES))
    parser.add_argument("--summary-only", action="store_true")
    arguments = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    if arguments.ticks is not None and arguments.ticks <= 0:
        raise SystemExit("--ticks must be positive")

    failures = 0
    trace_count = 0
    with tempfile.TemporaryDirectory(prefix="gmdj-psg-native-") as temporary:
        portable, oracle = compile_backends(root, arguments.gpgx_source,
                                            Path(temporary))
        if not arguments.summary_only:
            print("profile value ticks exact first_difference")
        for profile in arguments.profile or list(PROFILE_VALUES):
            ticks = (arguments.ticks if arguments.ticks is not None else
                     PROFILE_TICKS.get(profile, DEFAULT_TICKS))
            for value in PROFILE_VALUES[profile]:
                candidate = trace(portable, profile, value, ticks)
                reference = trace(oracle, profile, value, ticks)
                first = next(
                    (index for index, pair in enumerate(zip(reference, candidate))
                     if pair[0] != pair[1]),
                    -1,
                )
                exact = first == -1 and len(candidate) == len(reference)
                trace_count += 1
                if not exact:
                    failures += 1
                if not arguments.summary_only or not exact:
                    print(f"{profile} {value} {ticks} "
                          f"{'yes' if exact else 'no'} {first}")
                if first >= 0:
                    print(f"  oracle:   {reference[first]}")
                    print(f"  portable: {candidate[first]}")
    if failures:
        raise SystemExit(f"{failures} PSG native trace(s) differ")
    print(f"PASS: {trace_count} PSG native trace(s) exact")


if __name__ == "__main__":
    main()
