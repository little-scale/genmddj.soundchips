#!/usr/bin/env python3
"""Build and compare native-rate YM2612 traces against a pinned GPGX source."""

from __future__ import annotations

import argparse
import math
import subprocess
import tempfile
from pathlib import Path


def compile_backends(root: Path, source: Path, directory: Path) -> tuple[Path, Path]:
    shared = directory / "shared.h"
    shared.write_text(
        "#include <stdint.h>\n"
        "#include <stdlib.h>\n"
        "#include <string.h>\n"
        "#include <math.h>\n"
        "typedef uint8_t UINT8;\n"
        "typedef uint16_t UINT16;\n"
        "typedef uint32_t UINT32;\n"
        "typedef int32_t INT32;\n"
        "typedef uint8_t uint8;\n"
        "#define INLINE static inline\n"
        "#define YM2612_DISCRETE 0\n"
        "#define YM2612_INTEGRATED 1\n"
        "#define YM2612_ENHANCED 2\n"
        "#define load_param(destination, size) do { memcpy((destination), state, (size)); state += (size); } while (0)\n"
        "#define save_param(source, size) do { memcpy(state, (source), (size)); state += (size); } while (0)\n",
        encoding="ascii",
    )
    harness = root / "tools" / "ym_native_trace.c"
    portable = directory / "portable"
    oracle = directory / "oracle"
    common = ["cc", "-std=c99", "-O2", "-Wall", "-Wextra", "-Werror"]
    subprocess.run(common + ["-DGMDJ_TRACE_PORTABLE", "-I", str(root / "include"),
                             str(root / "src" / "ym2612.c"), str(harness),
                             "-o", str(portable)], check=True)
    subprocess.run(common + ["-DGMDJ_TRACE_GPGX", "-I", str(directory),
                             str(source), str(harness), "-o", str(oracle)],
                   check=True)
    return portable, oracle


PROFILE_VALUES = {
    "sine": (0,),
    "feedback": tuple(range(8)),
    "algorithm": tuple(range(8)),
    "detune": tuple(range(8)),
    "detune-keycode": tuple(range(256)),
    "multiplier": tuple(range(16)),
    "total-level": tuple(range(128)),
    "block": tuple(range(8)),
    "fnum": (0, 1, 255, 256, 511, 512, 1023, 1024,
             1535, 1536, 2046, 2047),
    "pan": tuple(range(4)),
    "key-mask": tuple(range(16)),
    "attack": tuple(range(32)),
    "decay": tuple(range(32)),
    "second-decay": tuple(range(32)),
    "sustain-level": tuple(range(16)),
    "release": tuple(range(16)),
    "rate-scale-keycode": tuple(range(128)),
    "lfo-rate": tuple(range(8)),
    "fms": tuple(range(8)),
    "ams": tuple(range(4)),
    "ssg": tuple(range(8, 16)),
    "ssg-slow": tuple(range(8, 16)),
    "ssg-release": tuple(range(8, 16)),
    "special": (0, 1, 2, 3),
    "special-lfo": tuple(range(8)),
    "dynamic-operator": (0,),
    "dynamic-ssg": (0,),
    "dynamic-special": (0,),
    "dynamic-dac": (0,),
    "stress": tuple(range(8)),
    "dac": (0, 1, 2),
    "csm": (1, 2, 16, 256),
    "timer-status": (0,),
}


def trace(executable: Path, profile: str, value: int,
          count: int) -> list[float]:
    result = subprocess.run([str(executable), profile, str(value), str(count)],
                            check=True, text=True, stdout=subprocess.PIPE)
    return [float(line) for line in result.stdout.splitlines()]


def rms(values: list[float]) -> float:
    return math.sqrt(sum(value * value for value in values) / len(values))


def correlation(left: list[float], right: list[float]) -> float:
    left_mean = sum(left) / len(left)
    right_mean = sum(right) / len(right)
    left_ac = [value - left_mean for value in left]
    right_ac = [value - right_mean for value in right]
    denominator = math.sqrt(sum(value * value for value in left_ac) *
                            sum(value * value for value in right_ac))
    return (sum(a * b for a, b in zip(left_ac, right_ac)) / denominator
            if denominator else 0.0)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--gpgx-source", type=Path, required=True)
    parser.add_argument("--samples", type=int, default=65536)
    parser.add_argument("--skip", type=int, default=4096)
    parser.add_argument("--dump-directory", type=Path)
    parser.add_argument("--profile", action="append",
                        choices=tuple(PROFILE_VALUES))
    arguments = parser.parse_args()
    root = Path(__file__).resolve().parent.parent
    if arguments.skip >= arguments.samples:
        raise SystemExit("--skip must be smaller than --samples")
    with tempfile.TemporaryDirectory(prefix="gmdj-ym-native-") as temporary:
        portable, oracle = compile_backends(root, arguments.gpgx_source,
                                            Path(temporary))
        print("profile value exact correlation level_db first_difference")
        profiles = arguments.profile or ["feedback"]
        for profile in profiles:
            for value in PROFILE_VALUES[profile]:
                candidate = trace(portable, profile, value, arguments.samples)
                reference = trace(oracle, profile, value, arguments.samples)
                if arguments.dump_directory is not None:
                    arguments.dump_directory.mkdir(parents=True, exist_ok=True)
                    for name, values in (("portable", candidate),
                                         ("oracle", reference)):
                        path = arguments.dump_directory / f"{profile}-{value}-{name}.txt"
                        path.write_text(
                            "".join(f"{int(sample)}\n" for sample in values),
                            encoding="ascii",
                        )
                first = next(
                    (index for index, pair in enumerate(zip(reference, candidate))
                     if pair[0] != pair[1]),
                    -1,
                )
                candidate_window = candidate[arguments.skip:]
                reference_window = reference[arguments.skip:]
                candidate_rms = rms(candidate_window)
                reference_rms = rms(reference_window)
                level = (20.0 * math.log10(candidate_rms / reference_rms)
                         if candidate_rms and reference_rms else 0.0)
                exact = first == -1
                measured_correlation = (1.0 if exact else
                                        correlation(reference_window,
                                                    candidate_window))
                print(f"{profile} {value} {'yes' if exact else 'no'} "
                      f"{measured_correlation:.9f} "
                      f"{level:+.6f} {first}")


if __name__ == "__main__":
    main()
