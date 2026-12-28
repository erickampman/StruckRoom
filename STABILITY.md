# StruckRoom stability

Which parts of StruckRoom can run away (output growing without limit, or turning into NaN), under what
conditions, and what is planned about it. Reviewed 2026-12-27 at `ba3ab5a`. The open work is in
[MILESTONES.md](MILESTONES.md), section "Stability".

## Summary

- **Fixed 2026-12-27:** the modal bank can no longer run away, and a NaN no longer stays in the output stage.
- **Up to 0.9.5 it can become unstable.** The modal bank's lowest modes can have a pole outside the circle.
- Measured: note 0, Pitch -4, T60 20 s, first material: NaN 7.3 s after the note at 48 kHz and 1.7 s at 192 kHz.
- The ringing walls are modal banks too, tuned as low as 1/16 of the note. Measured at default Pitch, 192 kHz, Ring 2,
  ratio 1/16, material index 7: notes 33, 37 and 38 were at full scale 4 s after the strike.
- All factory presets are safe at 48, 96 and 192 kHz.
- After a NaN, the instrument stays broken until the host reactivates the plugin.

"Unstable" here means a pole outside the unit circle, a feedback loop with gain above 1, or state that
grows although every fixed setting is stable. "Measured" means the project's own source was compiled and run;
"by reading" means it was not.

## The modal bank at very low frequencies (fixed)

**Fixed 2026-12-27.** The coefficients and the state are now `double`. The design radius is capped at 0.9999995,
which keeps `1 - a1 - a2` at 2.5e-13 or more at any frequency, hundreds of times what rounding a `double` can move
it, so no setting, note or preset can put a pole on or outside the circle. `test/pm_stability_test.cpp` sweeps
0.1 to 40 Hz, and the same seven octaves lower, at the four rates below. The cost is about 30% more in the bank:
0.14% of a core instead of 0.11% for 64 modes at 48 kHz (Apple silicon). Ordinary notes keep their level. Rounding
had also put low modes very slightly out of tune, so a long render drifts apart from the old one in phase.

What follows describes the `float` bank, up to 0.9.5.

`src/Module/ModalBank.cpp` runs each mode as `y = g*x + a1*y1 + a2*y2`, with `a1 = 2 r cos(w)` and
`a2 = -r*r`. The design radius `r` is below 1, but the coefficients are stored as `float`. At a very low `w` the
two poles are so close to each other, and to 1, that rounding can split them into two real poles, one of
them outside the circle. The condition is `a1 + a2 > 1`; at exactly 1 a pole sits on the circle and the mode
doesn't decay.

A sweep of the real `ModalBank` (one mode, 0.1 to 40 Hz, T60 0.05 to 60 s) found unstable modes:

| Sample rate | Up to about | Fastest growth |
|---|---|---|
| 44.1 kHz | 1.2 Hz | 92 dB/s |
| 48 kHz | 1.3 Hz | 100 dB/s |
| 96 kHz | 2.5 Hz | 200 dB/s |
| 192 kHz | 5 Hz | 400 dB/s |

Below those limits the failure is patchy: it depends on how one frequency and T60 happen to round. Short
decays are safe (at 192 kHz it starts at a T60 of about 0.3 s, at 48 kHz at about 1 s).

**Reach in StruckRoom.** Over all fixed materials, four stretch values and T60 of 2, 10, 20 and 60 s, the highest
note whose object has an unstable mode was:

| Pitch knob | 48 kHz | 96 kHz | 192 kHz |
|---|---|---|---|
| 0 | none | none | 3 |
| -2 | 8 | 15 | 27 |
| -4 | 32 | 39 | 51 |

## NaN stays in the output stage (fixed)

**Fixed 2026-12-27.** The output stage turns a non-finite sample into silence and empties its DC blocker, and it has
a reset procedure that does the same. `ModalBank` clears a NaN from its state at the end of each block, so one bad sample
costs a block rather than the instrument. What follows describes 0.9.5.

`src/Module/FinalModule.cpp` has a DC blocker (stable, pole about 10 Hz) and a limiter. The limiter bounds
large values, but NaN passes through it. The DC blocker comes first and keeps what it is given: an infinity turns
into NaN there one sample later, and a NaN never leaves. The module has
no reset procedure. One bad voice therefore silences or corrupts the whole instrument until the host
deactivates and reactivates the plugin, which rebuilds the voices. Measured: after the fault, `VoiceManager::reset()` and a new note at ordinary settings still gave NaN.

## Pitch moves on a ringing mode (fixed)

**Fixed 2026-12-28.** When a mode's coefficients change, `ModalBank` rebuilds its stored samples so that the ring
keeps its amplitude and phase (`retuneState()`, as in StruckKit). Pitch moves, stretch and material changes no longer
add or remove level. A mode dropped by the Modes knob is now cleared; before, it froze and came back when the knob
went up again. `test/pm_stability_test.cpp` checks jumps of one to three octaves down and up to two up, vibrato of 3 to
8 Hz on 4 to 200 Hz for 10 s, and the Pitch knob on a held note. What follows describes 0.9.5.

A mode's two stored samples mean a different amplitude at a different frequency (roughly 1/sin w), so moving a
ringing mode down makes it louder. Measured: a jump from 220 to 55 Hz doubled the peak (0.71 to 1.49). Vibrato
of 3 to 8 Hz was swept over fundamentals from 4 to 200 Hz with T60 of 2, 10 and 60 s: it grew over 10 s in 35 of
16,758 combinations, all with a T60 of 10 s or more, worst at 4 Hz. Pitch is read once per block here from
bend and glide, so ordinary playing gives a level change rather than a runaway.

## The room and its walls

- **Ringing walls** (`mWallBank` in `src/Module/Room.cpp`) share the modal bank's fault. With the ratio down to 1/16, unstable
  poles reach note 17 at 48 kHz, 29 at 96 kHz and 41 at 192 kHz. The 48 kHz ones were found as poles only: notes 0 to
  17 played for 10 s didn't run away. A wall whose pitch changes starts clean, so walls have no retune problem.
- **Room modes** use the same `float` recursion, but modes under 20 Hz are silenced, well above the 5 Hz limit in the
  table. Stable, and their state is carried over a retune.
- **Shift, flex and rattle** are bounded: the allpass coefficients are below 1, the oscillator is renormalised, and the
  displacement is clamped. Nothing feeds the room's output back into it.
- `Room.cpp` is built with `-ffast-math`, which lets the compiler drop NaN checks. A guard must not go in that file.

## Every recursive part

| Part | Verdict | Why |
|---|---|---|
| Modal bank modes | Stable since 2026-12-27 | `double` coefficients and state; see above |
| Modal bank under pitch moves | Stable since 2026-12-28 | Amplitude and phase are carried over a retune; see above |
| Final DC blocker and limiter | Stable; clears NaN since 2026-12-27 | See above |
| Slew limiters | Stable | Bounded steps toward the target. They recover after a NaN input |
| Ringing walls | Stable since 2026-12-27 | Modal banks at the note times the wall ratio; see above |
| Room modes | Stable | Nothing below 20 Hz |
| Wall shift, flex and rattle | Bounded | By reading; see above |
| Low-pass (`LPFilterModule`) | Not in the signal path | Instantiated, but `buildDefaultPatch()` never connects it. This copy applies Q to both stages, so it would thump harder than the other synths' if it were connected |

Fixes, tests and what is still open: the "Stability" section of [MILESTONES.md](MILESTONES.md).

## Limits of this review

- Sweeps sample the settings; they don't prove every combination safe.
- The builds were Apple clang on arm64. Rounding, and so the exact notes that fail, can differ with another
  compiler, with fused multiply-add, or on x86.
- The room's shift, flex and rattle were checked by reading. The preset check treats a linked wall by its own stored settings.
