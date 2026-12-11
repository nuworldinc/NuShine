# NuShine v1.0.0

Vocal finisher by NuWorld Inc ("NuShine by Nu Legacy"). Working name —
pending Evelyn's clearance, internal use only.

The polish at the end of the chain: tame harsh S sounds, add air, add
presence. Three jobs in one — a split-band de-esser, a 10 kHz air
shelf and a 3.5 kHz presence peak — behind the SHINE CURVE window,
which draws the plugin's real combined frequency response (with the
de-esser's notch tracking live gain reduction).

## Parameters

| ID | Name | Range | Default |
|---|---|---|---|
| shineOn | Shine On | on/off | on |
| bypass | Bypass | on/off | off |
| deessOn | De-Ess On | on/off | on |
| deessAmount | De-Ess Amount | 0 … 100 % | 55 % |
| deessFreq | De-Ess Freq | 3.0 … 10.0 kHz | 6.5 kHz |
| deessListen | De-Ess Listen | on/off | off |
| airOn | Air On | on/off | on |
| airAmount | Air Amount | 0 … +12 dB | +3.0 dB |
| presOn | Presence On | on/off | on |
| presAmount | Presence Amount | 0 … +8 dB | +2.0 dB |
| output | Output | −12 … +12 dB | 0.0 dB |

## Engine design (choices where the face spec was silent)

- **De-esser — split-band.** A bandpass biquad (RBJ, constant 0 dB
  peak gain, Q = 1.2) centred at DE-ESS FREQ extracts the sibilant
  band per channel. An envelope follower (attack ~1 ms / release
  ~60 ms) tracks the band level; gain reduction grows above a
  threshold set by AMOUNT sensitivity — threshold dB = −0.40 ×
  AMOUNT %, so −22 dB at the 55 % face default, 0 dB at AMOUNT 0 —
  with a soft 0.5 ratio above threshold, capped at −12 dB, smoothed
  at the same ~1 ms / ~60 ms rates so it catches S sounds without
  pumping. The reduction is applied to the band component only:
  `out = in + band × (grLin − 1)`, so material outside the band is
  untouched. AMOUNT 0 gates GR to exactly 0. The live GR (worst
  channel) drives the face's DE-ESS chips and the curve notch.
- **LISTEN** outputs the component being removed,
  `band × (1 − grLin)` — exactly what the de-esser is catching,
  band-limited by design. When no reduction is happening it is
  near-silent, which is the honest answer: nothing is being caught.
- **AIR** is a high-shelf biquad at 10 kHz (Q ≈ 0.707), gain =
  AMOUNT. **PRESENCE** is a peaking biquad at 3.5 kHz, Q = 0.8,
  gain = AMOUNT. Chain order: de-ess → presence → air → output trim.
  All parameters are smoothed (~20 ms); filter coefficients refresh
  once per block from the smoothed values.
- **Section ON pills genuinely remove their section**: a section
  that is off (or at 0 dB gain) is skipped in the signal path
  entirely — the bench measures ~0.00 dB of its effect.
- **Latency — stated honestly: 0 samples.** The whole chain is
  zero-latency IIR; `getLatencySamples()` returns 0 and bench check 2
  measures an impulse arriving with 0 samples of delay. Host BYPASS
  and SHINE ON off are both bit-exact pass-through.
- **SHINE CURVE is the real response**: the editor sums the actual
  presence + air biquad magnitudes and subtracts a notch at the
  de-ess frequency whose depth is the live GR, so the drawn curve is
  computed, not pictured.

## Build

JUCE 8 (shared dev-tree checkout), VST3 + Standalone, company
"NuWorld Inc", plugin code `NuSh`.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

## Harnesses (Tests/)

- `NuShineTest` — Duke's bench (bypass bit-exact, latency 0, AIR and
  PRESENCE accuracy by DFT, de-esser GR on sibilance vs a 1 kHz tone,
  AMOUNT 0, FREQ shift, section-off checks, SHINE ON off bit-exact,
  output trim, LISTEN band-limit, soak).
- `NuShineShot <outDir>` — editor screenshots (live.png /
  bypassed.png / deess-listen.png) from the real built editor, fed a
  sibilant-rich signal so GR/meters/notch are live.
- `NuShineRender <in.wav> <outDir>` — raw vs shined A/B renders at
  the face defaults, level-matched, delta printed.
