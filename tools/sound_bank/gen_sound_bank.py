#!/usr/bin/env python3
"""gen_sound_bank.py - makes every Pip sound, in several variants, as one firmware header.

Run:  python3 gen_sound_bank.py [out_dir]
Out:  sound_bank.h (copy into firmware/Trackbot/), previews/<NAME>.wav (all variants of one sound, back to back)

Order of CATS must match the SoundId enum in SoundEngine.h (S_HM .. S_HIC).
Everything is synthesized here (no samples), so the output is original and safe to commit.
Same seed -> same sounds. Change SEED to get a fresh batch.
"""
import sys, os, wave
import numpy as np
from scipy.signal import butter, sosfiltfilt, resample_poly

SR, OUT_SR, SEED = 44100, 8000, 2612
rng = np.random.default_rng(SEED)

# ---------------- building blocks ----------------
def t_(dur): return np.arange(int(dur * SR)) / SR
def z(dur): return np.zeros(int(dur * SR))
def curve(pts, n):                      # piecewise-linear frequency curve through pts over n samples
    return np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(pts)), pts)
def osc(f, wave="sin", harm=None):
    ph = 2 * np.pi * np.cumsum(f) / SR
    if harm: return sum(a * np.sin((k + 1) * ph) for k, a in enumerate(harm))
    if wave == "sin": return np.sin(ph)
    if wave == "tri": return 2 / np.pi * np.arcsin(np.sin(ph))
    if wave == "buzz": return sum(np.sin((2 * k + 1) * ph) / (2 * k + 1) ** 1.2 for k in range(6))
    raise ValueError(wave)
def env(n, att=0.006, rel=0.03, shape=1.0):
    t = np.arange(n) / SR; d = n / SR
    return (np.minimum(1, t / att) * np.minimum(1, np.maximum(d - t, 0) / rel)) ** shape
def voice(dur, pts, wave="sin", vib=(0, 0), trem=(0, 0), att=0.006, rel=0.03, harm=None, amp=1.0):
    n = int(dur * SR); t = np.arange(n) / SR
    f = curve(pts, n) * (1 + vib[1] * np.sin(2 * np.pi * vib[0] * t))
    s = osc(f, wave, harm) * env(n, att, rel)
    if trem[0]: s *= 1 - trem[1] + trem[1] * (0.5 + 0.5 * np.sin(2 * np.pi * trem[0] * t))
    return amp * s
def bp(x, lo, hi, order=2):
    return sosfiltfilt(butter(order, [lo / (SR / 2), hi / (SR / 2)], "band", output="sos"), x)
def noise(dur, lo, hi): return bp(rng.standard_normal(int(dur * SR)), lo, hi)
def cat(*parts): return np.concatenate(parts)
def mix(a, b, at=0.0):                 # add b into a starting at time `at`
    i = int(at * SR); out = np.zeros(max(len(a), i + len(b))); out[:len(a)] += a; out[i:i + len(b)] += b; return out
def U(a, b): return float(rng.uniform(a, b))
def I(a, b): return int(rng.integers(a, b + 1))

# ---------------- the sounds (each returns one variant) ----------------
def HM(i):
    f0, f1 = U(430, 620), U(950, 1400)
    one = voice(U(0.15, 0.24), [f0, f0 * 0.95, f1], "tri", vib=(U(5, 8), 0.02), rel=0.04)
    if i % 3 == 1: return cat(voice(0.09, [f0 * 1.1, f0], "tri"), z(0.05), one)          # "hm-hm?"
    if i % 3 == 2: return cat(one, z(0.04), voice(0.07, [f1 * 0.9, f1 * 1.05], "sin", amp=0.6))   # "hm? ..mm"
    return one
def TRILL(i):
    a = U(1250, 1650); b = a * U(1.22, 1.42); n = I(4, 7); out = []
    for k in range(n):
        f = (a, b)[k % 2] if i % 2 == 0 else a * (1 + 0.09 * k)              # alternate, or climb a ladder
        out += [voice(U(0.038, 0.052), [f, f * 1.03], "sin", rel=0.01), z(0.009)]
    out.append(voice(U(0.07, 0.1), [b, U(2100, 2700)], "sin"))
    return cat(*out)
def SAD(i):
    f0, f1 = U(640, 820), U(290, 380)
    if i % 2: return cat(voice(0.28, [f0, f0 * 0.8], "sin", vib=(6, 0.025)), z(0.05),
                         voice(U(0.35, 0.5), [f0 * 0.86, f1], "sin", vib=(5.5, 0.035), rel=0.12))
    return voice(U(0.45, 0.7), [f0, f0 * 0.9, f1], "sin", vib=(U(5, 7), 0.03), rel=0.15)
def PURR(i):
    def breath(dur, c0, c1, rate, amp):
        n = int(dur * SR); t = np.arange(n) / SR
        f = np.linspace(c0, c1, n); ph = 2 * np.pi * np.cumsum(f) / SR
        car = np.sin(ph) + .5 * np.sin(3 * ph) + .25 * np.sin(5 * ph) + .12 * np.sin(7 * ph) + .25 * rng.standard_normal(n)
        rp = 2 * np.pi * np.cumsum(rate * (1 + .06 * np.sin(2 * np.pi * 1.3 * t))) / SR
        return amp * car * (0.5 + 0.5 * np.cos(rp)) ** 3 * np.sin(np.pi * np.clip(t / dur, 0, 1)) ** 0.7
    c = U(175, 225); r = U(21, 28)
    parts = [breath(U(0.5, 0.7), c, c * 1.12, r, 1.0)]
    if i != 2: parts += [z(0.06), breath(U(0.55, 0.8), c * 1.05, c * 0.9, r * 0.9, 0.85)]
    if i in (0, 3): parts += [z(0.05), voice(0.11, [U(1200, 1400), U(2200, 2600)], "sin", amp=0.45, rel=0.05)]   # little "mrrp!"
    return cat(*parts)
def STARTLE(i):
    click = rng.standard_normal(int(0.005 * SR)) * np.linspace(1, 0, int(0.005 * SR)) ** 2 * 0.7
    top = U(2300, 3000)
    eep = cat(voice(U(0.05, 0.07), [U(1300, 1700), top], "sin", rel=0.005), voice(U(0.12, 0.18), [top * 0.95, U(800, 1100)], "sin"))
    if i % 2: return cat(click, voice(0.05, [1500, top], "sin"), z(0.03), eep)              # "ee-EEP!"
    return cat(click, eep)
def GRUMBLE(i):
    out = []
    for k in range(I(2, 3)):
        f = U(195, 265) * (1 - 0.05 * k)
        out += [voice(U(0.2, 0.32), [f, f * 0.85], "buzz", vib=(U(8, 11), 0.05), trem=(U(24, 34), 0.5), rel=0.06), z(U(0.03, 0.06))]
    return cat(*out)
def YAWN(i):
    a, p = U(420, 520), U(780, 950)
    s = cat(voice(U(0.28, 0.38), [a, p], "sin", att=0.08, rel=0.01), voice(U(0.6, 0.85), [p, p * 0.8, U(300, 360)], "sin", vib=(4, 0.03), att=0.01, rel=0.2))
    s = s + 0.18 * noise(len(s) / SR, 600, 2600) * env(len(s), 0.1, 0.3)
    if i % 2: s = cat(s, z(0.05), voice(0.14, [420, 380], "tri", amp=0.4))                  # sleepy "mm"
    return s
def HUFF(i):
    d = U(0.12, 0.2)
    return mix(0.8 * noise(d, 900, 3200) * env(int(d * SR), 0.004, d * 0.7, 1.5),
               voice(d * 0.9, [U(380, 460), U(230, 280)], "buzz", amp=0.6))
def MRRP(i):
    a, b = U(560, 680), U(1150, 1400)
    one = voice(U(0.15, 0.24), [a, b], "tri", vib=(U(28, 40), 0.08), rel=0.04)
    if i % 2: return cat(voice(0.09, [a * 1.1, a * 1.3], "tri", vib=(32, 0.08)), z(0.03), one)
    return one
def GIGGLE(i):
    f = U(1150, 1500); out = []
    for k in range(I(4, 7)):
        f = float(np.clip(f * U(0.88, 1.14), 1000, 1900))
        out += [voice(U(0.045, 0.06), [f, f * 1.12], "sin", rel=0.012), z(U(0.03, 0.045))]
    out.append(voice(U(0.08, 0.11), [f, f * U(1.25, 1.45)], "sin"))
    return cat(*out)
def PHEW(i):
    d = U(0.33, 0.5)
    return voice(d, [U(880, 1000), U(360, 420)], "sin", rel=0.12) + 0.3 * noise(d, 700, 3000) * env(int(d * SR), 0.02, 0.2)
def WHEE(i):
    top = U(2100, 2700)
    s = voice(U(0.38, 0.58), [U(600, 720), top], "sin", vib=(U(6, 8), 0.04), rel=0.05)
    if i % 2: s = cat(s, voice(0.12, [top, top * 0.85], "sin", amp=0.7))
    return s
def OOPS(i):
    a = U(820, 980)
    return cat(voice(U(0.08, 0.1), [a, a * 0.85], "sin"), z(U(0.03, 0.05)), voice(U(0.15, 0.2), [a * 0.7, a * 0.5], "sin", rel=0.06))
def WHO(i):
    a = U(560, 660)
    return cat(voice(U(0.1, 0.13), [a, a * 1.3], "sin"), z(U(0.05, 0.07)), voice(U(0.16, 0.22), [a * 1.3, a * U(1.9, 2.3)], "sin", rel=0.05))
def SNORE(i):
    d = U(0.55, 0.75); f = U(140, 180)
    inhale = voice(d, [f, f * 1.25], "buzz", trem=(U(15, 20), 0.6), att=0.15, rel=0.1) + 0.25 * noise(d, 500, 2000) * env(int(d * SR), 0.15, 0.1)
    w = U(820, 980)
    return cat(inhale, z(U(0.15, 0.25)), voice(U(0.25, 0.35), [w, w * 0.78], "sin", att=0.05, rel=0.12, amp=0.6))
def OK(i):
    a = U(950, 1150)
    if i % 3 == 0: return cat(voice(0.06, [a, a], "sin"), z(0.02), voice(0.09, [a * 1.5, a * 1.5], "sin"))
    if i % 3 == 1: return cat(voice(0.05, [a, a], "sin"), z(0.02), voice(0.05, [a * 1.26, a * 1.26], "sin"), z(0.02), voice(0.09, [a * 1.5, a * 1.6], "sin"))
    return cat(voice(0.07, [a, a * 1.1], "tri"), z(0.03), voice(0.1, [a * 1.33, a * 1.5], "sin"))
def DIZZY(i):
    d = U(0.75, 1.05)
    s = voice(d, [U(850, 980), U(700, 800), U(480, 560)], "sin", vib=(U(14, 20), U(0.05, 0.08)), rel=0.15)
    return s * (0.75 + 0.25 * np.sin(2 * np.pi * U(3, 5) * t_(d))[:len(s)])
def ANGRY(i):
    out = []
    for k in range(I(2, 3)):
        a = U(290, 350) * (1 + 0.06 * k)
        d = U(0.16, 0.3)
        growl = voice(d, [a, a * 0.75], "buzz", vib=(U(12, 15), 0.08), rel=0.05)
        out += [growl + 0.3 * noise(d, 400, 1800)[:len(growl)] * env(len(growl), 0.01, 0.05), z(U(0.03, 0.05))]
    return cat(*out)
SNEEZE_MS = dict(AH1=0, AH2=350, CHOO=850, SNIFF=1330, END=1400)
def SNEEZE(i):                          # every variant keeps the SNEEZE_MS timing so PF_SNEEZE stays in sync
    def ah(dur, f0, f1, amp):
        n = int(dur * SR); t = np.arange(n) / SR
        ph = 2 * np.pi * np.cumsum(f0 * (f1 / f0) ** (t / dur)) / SR
        buzz = sum(np.sin(k * ph) / k for k in range(1, 9))
        v = bp(buzz, 600, 2600) + 0.35 * noise(dur, 1500, 4000)
        return amp * v * np.minimum(1, t / (dur * 0.6)) ** 1.5 * np.minimum(1, (dur - t) / 0.03)
    p = U(0.9, 1.15)
    out = z(1.45)
    out = mix(out, ah(0.23, 370 * p, 510 * p, 0.45), 0.0)
    out = mix(out, ah(0.34, 420 * p, U(640, 720) * p, 0.6), 0.35)
    d = 0.34; t = t_(d)
    hiss = noise(d, U(1600, 2000), U(3600, 3950)) * np.exp(-t / U(0.05, 0.07))
    f = U(1500, 1900) * (U(500, 700) / 1700) ** (t / d)
    tone = (osc(f) + 0.4 * np.sin(3 * 2 * np.pi * np.cumsum(f) / SR)) * np.minimum(1, t / 0.004) * np.exp(-t / 0.09)
    out = mix(out, 1.1 * hiss + 0.8 * tone, 0.85)
    if i != 1:
        sn = noise(0.09, 2000, 3800) * np.sin(np.pi * t_(0.09) / 0.09) ** 2 * 0.25
        out = mix(out, sn, 1.33)
    return out
def HIC(i):
    click = rng.standard_normal(int(0.006 * SR)) * np.linspace(1, 0, int(0.006 * SR)) ** 2 * 0.8
    lo, hi = U(620, 800), U(1800, 2500)
    n = int(0.085 * SR); hic = voice(0.085, [lo, hi, hi * 1.15, hi * 0.7], harm=[1, .45, .2])
    hic *= np.exp(-np.arange(n) / SR / U(0.035, 0.055))
    s = cat(click, hic)
    if i % 2 == 0: s = cat(s, z(U(0.07, 0.11)), voice(0.07, [U(1050, 1200), U(1300, 1450), 1250], "sin", amp=0.35, att=0.02, rel=0.03))
    return s

# name, generator, variants   (ORDER = SoundId enum)
CATS = [("HM", HM, 6), ("TRILL", TRILL, 6), ("SAD", SAD, 4), ("PURR", PURR, 4), ("STARTLE", STARTLE, 6),
        ("GRUMBLE", GRUMBLE, 5), ("YAWN", YAWN, 4), ("HUFF", HUFF, 6), ("MRRP", MRRP, 6), ("GIGGLE", GIGGLE, 6),
        ("PHEW", PHEW, 4), ("WHEE", WHEE, 5), ("OOPS", OOPS, 5), ("WHO", WHO, 5), ("SNORE", SNORE, 3),
        ("OK", OK, 6), ("DIZZY", DIZZY, 4), ("ANGRY", ANGRY, 5), ("SNEEZE", SNEEZE, 3), ("HIC", HIC, 6)]

# ---------------- render ----------------
SOS_BAND = butter(4, [250 / (SR / 2), 3800 / (SR / 2)], "band", output="sos")
def finish(x, keep_lead):
    x = sosfiltfilt(SOS_BAND, x)
    x = resample_poly(x, 80, 441)                                      # 44.1k -> 8k
    x = x / (np.max(np.abs(x)) + 1e-9) * 0.95
    rms = np.sqrt(np.mean(x ** 2)); x *= min(1.0, 0.38 / max(rms, 1e-6))   # loud but even across sounds
    a = np.abs(x) > 0.02; idx = np.nonzero(a)[0]
    end = min(len(x), idx[-1] + 80) if len(idx) else len(x)
    start = 0 if keep_lead or not len(idx) else max(0, idx[0] - 16)
    x = x[start:end]
    fade = min(48, len(x)); x[-fade:] *= np.linspace(1, 0, fade)
    return np.clip(np.round(x * 127 + 128), 0, 255).astype(np.uint8)

def main(out):
    os.makedirs(os.path.join(out, "previews"), exist_ok=True)
    lines = ["// sound_bank.h - GENERATED by tools/sound_bank/gen_sound_bank.py (seed %d). Do not edit by hand." % SEED,
             "// Every Pip sound in several variants (8 kHz, 8-bit unsigned mono). Original/synthesized: safe to commit.",
             "#pragma once", "#include <Arduino.h>", "", "#define BANK_RATE %d" % OUT_SR, ""]
    clips, first, count, total = [], [], [], 0
    for name, fn, nv in CATS:
        first.append(len(clips)); count.append(nv); prev = []
        for v in range(nv):
            d = finish(fn(v), keep_lead=(name == "SNEEZE"))
            cname = "BK_%s_%d" % (name, v); clips.append((cname, len(d))); total += len(d)
            rows = ",\n".join("  " + ",".join(str(b) for b in d[i:i + 32]) for i in range(0, len(d), 32))
            lines += ["const uint8_t %s[] PROGMEM = {\n%s\n};" % (cname, rows)]
            prev += [d, np.full(int(0.35 * OUT_SR), 128, np.uint8)]
        w = wave.open(os.path.join(out, "previews", "%02d_%s.wav" % (len(first) - 1, name)), "wb")
        w.setnchannels(1); w.setsampwidth(1); w.setframerate(OUT_SR); w.writeframes(np.concatenate(prev).tobytes()); w.close()
    lines += ["", "struct BankClip { const uint8_t* d; uint32_t len; };",
              "const BankClip BANK_CLIPS[] = {\n" + ",\n".join("  {%s, %d}" % c for c in clips) + "\n};",
              "// per SoundId (S_HM..S_HIC): index of its first clip in BANK_CLIPS, and how many variants",
              "const uint8_t BANK_FIRST[] = {%s};" % ", ".join(map(str, first)),
              "const uint8_t BANK_COUNT[] = {%s};" % ", ".join(map(str, count)),
              "#define BANK_SOUNDS %d" % len(CATS), "",
              "// Sneeze sync points (ms from playback start); identical in every sneeze variant.",
              ] + ["const uint16_t PIP_SNEEZE_%s_MS = %d;" % (k, v) for k, v in SNEEZE_MS.items()]
    open(os.path.join(out, "sound_bank.h"), "w").write("\n".join(lines) + "\n")
    print("%d clips, %.1f s of audio, %.0f KB flash" % (len(clips), total / OUT_SR, total / 1024))

if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
