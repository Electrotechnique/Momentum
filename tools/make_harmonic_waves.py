"""Makes Momentum/HarmonicWaves.cpp from tools/harmonic_waves/list.txt and its .wav files.

Each wave is stored as 8 tables, one per octave of pitch, each with only the harmonics that
fit below the sample rate there (see Momentum/HarmonicWaves.h, whose sizes must match).
Needs numpy. Run from anywhere: python tools/make_harmonic_waves.py
"""
import os
import wave
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "harmonic_waves")
OUT = os.path.join(HERE, "..", "Momentum", "HarmonicWaves.cpp")
RATE = 44117.64706
BITS = [10, 10, 10, 9, 8, 8, 8, 8]  # log2 of the table sizes, HARMONIC_LEVEL_BITS
# Harmonics may pass half the sample rate a little: they fold back to above 18kHz
TOP_HZ = 26000.0
PEAK = 24500.0  # the filter rounds off peaks above 24576: see SOFT_CLIP_KNEE in filter_variable.cpp
KEEP_LEVEL = ("HARMONIC_WAVE", "PPG_WAVE")  # used by existing patches: their level doesn't change


def harmonics(path):
    with wave.open(path) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, w.getnchannels())[:, 0].astype(float)
    spec = np.fft.rfft(x) / len(x)
    spec[0] = 0  # no DC
    if len(x) % 2 == 0:
        spec = spec[:-1]
    return spec


def table(spec, size, top):
    s = np.zeros(size // 2 + 1, complex)
    n = min(top, len(spec) - 1, size // 2 - 1) + 1
    s[:n] = spec[:n]
    return np.fft.irfft(s, size) * size


def peak_of(spec, tops):
    """Largest value in any of the tables: one with fewer harmonics can peak higher (Gibbs)"""
    return max(np.abs(table(spec, 2048, t)).max() for t in tops)


def a_weight(f):
    f2 = f * f
    return 1.2589 * 12194 ** 2 * f2 * f2 / (
        (f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2))


def loudness(spec):
    """A-weighted level in dB, averaged over C2, C3, C4 and C5"""
    h = np.arange(1, len(spec))
    levels = []
    for f in (65.4, 130.8, 261.6, 523.3):
        k = h * f < 20000
        levels.append(10 * np.log10((2 * (np.abs(spec[1:][k]) * a_weight(h[k] * f)) ** 2).sum()))
    return np.mean(levels)


def main():
    rows = []
    with open(os.path.join(SRC, "list.txt")) as f:
        for line in f:
            if line.strip() and not line.startswith("#"):
                name, src = (p.strip() for p in line.split(" = "))
                if len(name) > 15:
                    raise SystemExit("Name too long: " + name)
                rows.append((name, src, harmonics(os.path.join(SRC, src + ".wav"))))
    if len(rows) > 128 or len({r[0] for r in rows}) != len(rows):
        raise SystemExit("More than 128 waves, or a name used twice")

    tops = [int(TOP_HZ / (RATE * 2.0 ** (23 + i - 32))) for i in range(len(BITS))]
    # The other waves are matched to the loudness that 80% of them can reach within PEAK
    target = np.percentile([loudness(r[2]) + 20 * np.log10(PEAK / peak_of(r[2], tops))
                            for r in rows if r[1] not in KEEP_LEVEL], 20)
    data, peaks, report = [], [], []
    for name, src, spec in rows:
        most = peak_of(spec, tops)
        gain = 1.0 if src in KEEP_LEVEL else 10 ** ((target - loudness(spec)) / 20)
        gain = min(gain, (32767.0 if src in KEEP_LEVEL else PEAK) / most)
        tabs = [np.round(table(spec, 1 << b, t) * gain).astype(int) for b, t in zip(BITS, tops)]
        data.append(np.concatenate(tabs))
        peaks.append(np.abs(tabs[2]).max())
        report.append((loudness(spec) + 20 * np.log10(gain) - target, name))

    total = sum(1 << b for b in BITS)
    with open(OUT, "w", newline="\r\n") as f:
        f.write("// Made by tools/make_harmonic_waves.py from tools/harmonic_waves/list.txt: don't edit.\n"
                "// Most are Adventure Kid Waveforms (AKWF) by Kristoffer Ekstrand, public domain (CC0).\n"
                "// Harmonics in each table: %s\n\n"
                '#include "HarmonicWaves.h"\n\n' % ", ".join(map(str, tops)))
        f.write("const uint8_t HARMONIC_WAVE_COUNT = %d;\n\n" % len(rows))
        f.write("const char *const HARMONIC_WAVE_NAMES[%d] = {\n" % len(rows))
        f.writelines('    "%s",\n' % r[0] for r in rows)
        f.write("};\n\n// Largest value of each wave's HARMONIC_DRAW_LEVEL table, to draw them full height\n"
                "const int16_t HARMONIC_WAVE_PEAKS[%d] = {%s};\n\n" % (len(rows), ", ".join(map(str, peaks))))
        f.write("const int16_t PROGMEM HARMONIC_WAVES[%d][HARMONIC_WAVE_SIZE] = {\n" % len(rows))
        for (name, src, _), d in zip(rows, data):
            assert len(d) == total
            f.write("    // %s: %s\n    {" % (name, src))
            for i in range(0, total, 32):
                f.write(("" if i == 0 else "     ") + ",".join(map(str, d[i:i + 32])) + (",\n" if i + 32 < total else "},\n"))
        f.write("};\n")
    report.sort()
    print("%d waves, %d bytes; harmonics per table %s" % (len(rows), len(rows) * total * 2, tops))
    print("Over 1dB from the target (limited by their peak, or an original level kept): " +
          ", ".join("%s %+.1f" % (n, d) for d, n in report if abs(d) > 1))


if __name__ == "__main__":
    main()
