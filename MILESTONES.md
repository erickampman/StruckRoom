# StruckRoom milestones

Cloned from StruckSynth on 2026-10-22; M1-M4 below are StruckSynth's, inherited with its history.

## M5: The room
- [x] roomlab offline renderer and four experiments (tools/roomlab)
- [x] Room core + RoomModule per voice: direct, 4 reflections, 4 wall resonators, room modes, M/S pair
- [x] 29 host parameters (room, placement, mix, two wall pairs), presets, Poly 4 default, Width = M/S side
- [x] ss-room fuzz test; ctest 13/13; clap-validator 35 pass, 0 fail
- [x] By hand: play it in a host and decide which controls matter (2026-10-25; the wall effects came out of it)
- [x] Editor tabs: Object / Room (draggable map) / Walls (decay plot)
- [x] By hand: check the tabs at several window sizes, Retina and non-Retina (2026-11-07)
- [x] Rename leftovers: the help page describes the room, its tabs and the wall effects
- [x] Help page: what costs CPU and how to manage it (Detail and voices, with measured numbers)
- [x] roomlab exp5: wall effects (frequency shift, flex, soft clip, rattle) rendered, measured and timed
- [x] Listened to exp5 (2026-10-25): all four go in, one knob each
- [x] Wall effects in the plugin: Shift, Flex, Rattle, Gap (Rattle's) per wall pair (8 params, appended),
      third row of the Walls tab. Shift Spread (the far wall's shift from opposite to the same way) was
      tried in Clip's slot and dropped: the direction barely changes the beating, and F/B barely at all.
      Clip was tried and dropped before release: walls don't clip, it read as distortion rather than a
      material, it barely followed velocity, and Flex already bends the reflection with level
- [x] Wall materials: the object's full list (26), generators included
- [x] By hand: the Walls tab's three rows checked (2026-10-25)
- [x] By hand: listen to the wall effects in a host (all four heard in StageHand, 2026-11-07)
- [x] Room modes 29% cheaper: each mode's input gain folded into its output gains, so two groups of
      eight fit the baseline's registers (720 -> 510 ns a sample per voice at Detail 12, i3-9100); output
      the same to float rounding (-84..-93 dB; -66 dB after a four-octave mono retune)
- [x] Room modes driven or heard 40 dB under an antinode left out (5-9% less time); voices freed at
      -90 dB rather than -100 (11-13% sooner after note-off). Listened: no difference

## Save and Load (2026-10-27)
- [x] Save / Load in the header write the patch as the factory presets' JSON and read it back (src/UI/PresetFile.hpp),
      through DPF's file dialog; MPE left out, loaded values clamped to each param's range.
      Ported from StruckGaussian. Fixed on the way:
      the dumper wrote no Room, Placement, Mix, SideWalls or FrontBackWalls section, so dumped patches lost the room.
      ss-presetfile checks the round trip, every factory preset, and non-presets
- [x] AUv2: clap-wrapper gives no timers and (unpatched) never calls gui show(), so the UI's idle never ran and DPF would never
      collect the dialog's result. The GUI now runs its own main-run-loop timer when the host has none, started at
      set_parent; the home folder comes from the account, not the sandboxed $HOME; failures show in the Preset menu
      (StruckGaussian 3f0c97c)
- [x] By hand on Linux (2026-11-01): Save and Load (DPF's own dialog)
- [x] By hand on the Mac (2026-11-01): Save and Load in Logic Pro (AUv2) and StageHand (CLAP)

## Tests
- all: cmake --build build -j && ctest --test-dir build --output-on-failure

## M1: Core struck-resonator synth
- [x] Strike exciter: Mallet / Noise burst, hardness, velocity → level / hardness, contact mode
- [x] ModalBank: up to 64 modes, material presets, stretch, T60 decay, damp tilt+bell, strike position, brightness, stereo spread
- [x] PitchConverter + Slew (glide); poly/mono with legato note stack
- [x] Expression panel: Pressure→Decay, Timbre→Damp Tilt, Timbre→Strike Position
- [x] Factory presets baked in; DPF/NanoVG UI

## M2: MIDI 2.0 and MPE port
- [x] Raw CLAP entry point (DPF as GUI only, MIDI 2.0 dialect available)
- [x] Per-note UMP decode; note matching on note + channel + group; RC 7 bend range; Pitch 7.25
- [x] CLAP note ids; note expressions (tuning as Pitch 7.25; pressure/brightness decoded)
- [x] `CLAP_EVENT_NOTE_END` after ring-out; voice-info extension
- [x] MPE lower zone: RPN 0 bend range, released-note control freeze, MPE on/off switch
- [x] Pressure and Timbre (CC 74) as per-note modulation sources
- [x] MIDI 1.0→2.0 Min-Center-Max upscale; MIDI 2.0 velocity-0 note-on treated as note-on
- [x] All Notes Off (CC 123) and All Sound Off (CC 120), per channel
- [x] Linux CI (Ubuntu gcc + clang with -Werror)

## M3: VST3 / AUv2 via clap-wrapper
- [x] VST3 (macOS + Linux) and AUv2 (macOS, `aumu StRm nLKL`) through clap-wrapper v0.16.0, wrapping the same CLAP
- [x] VST3 note expressions: Tuning + Brightness offered via `CLAP_PLUGIN_AS_VST3` (Pressure as before)
- [x] clap-wrapper AUv2 GUI patch carried in `patches/` (calls `gui->show()`, which starts the render timer)
- [x] Validated on macOS (Xcode 26.3, Ninja, 2026-10-21): ctest 12/12; clap-validator 35 pass, 0 fail;
      auval passes; Steinberg's VST3 validator 47 pass, 0 fail (lists Tuning + Brightness)
- [ ] By hand: GUI, notes, automation and state recall in Logic (AUv2), REAPER (VST3 + AUv2), Bitwig (VST3) (Logic done 2026-11-01);
      Bitwig per-note Tuning in the VST3
- [ ] Linux: VST3 build in CI; not yet loaded in a Linux host

## M4: Later
- [x] Pitch 7.25 as persistent per-key tuning table (CLAP tuning stays per-note)
- [x] Move onto the DPF fork (erickampman/DPF) with own DGL_NAMESPACE (2026-10-23)

## Stability (2026-12-27)
The review, its evidence and its limits: [STABILITY.md](STABILITY.md).

### Fixes
- [x] `ModalBank`: coefficients and state in `double` (2026-12-27). About 30% more CPU in the bank, 0.14% of a core for 64 modes at 48 kHz. This covers the walls as well
- [ ] Compare the presets by ear, before and after
- [x] `FinalModule`: a non-finite sample becomes silence and empties the DC blocker; a reset procedure empties it too (2026-12-27)
- [x] `ModalBank`: each ringing mode's amplitude and phase carry over a retune, as in StruckKit, and a mode dropped from the count is cleared (2026-12-28)

### Unit tests
In `test/pm_stability_test.cpp` (ctest `pm-stability`). It fails on the 0.9.5 bank and output stage; the retune checks fail without the carry-over.
- [x] Poles: for 0.1 to 40 Hz, T60 0.05 to 60 s, at 44.1, 48, 96 and 192 kHz, every `ModalBank` mode has both poles strictly inside the circle
- [x] Long ring: note 0, Pitch -4, T60 20 s, for 12 s at 48 kHz and 6 s at 192 kHz stays finite and ends quieter than it began
- [x] Walls: Ring 2, ratio 1/16, T60 20 s, material index 7, notes 28 to 41 at 192 kHz die away
- [x] Room modes: a room without wall absorption, at fundamentals of 21, 55 and 220 Hz, dies away at 48 and 192 kHz
- [x] Factory presets: covered by the pole sweep, since the `double` bank is stable at every frequency and T60
- [x] Non-finite input: feed `FinalModule` NaN and infinity, then a sine; the output is finite throughout and the sine comes back
- [x] Retune: a ringing mode jumped down three octaves or up two stays within 2% of its level, one under vibrato within 3%, and a held note moved by the Pitch knob within 5%
