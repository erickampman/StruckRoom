# Changelog

All notable changes to StruckRoom. Versions follow the git tags; the format is
[Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

### Changed

- The editor's knobs are flat: a solid cap with a pointer, and a ring in the panel's colour that
  shows the value. On Pitch, Stretch, Bell Amt, Brightness and the Expression knobs the ring fills
  from the value that does nothing, which has a small mark.
- Modes and Stretch turn in whole steps, and a click of the wheel is one step. Stretch has a tick at each.
- **Hardness turns up for a harder mallet**: 1 is now the hardest, brightest strike and 0 the
  softest, the other way up from before. Saved patches and host projects from before load sounding
  as they did; host automation of Hardness recorded before this plays inverted.
- **StruckRoom opens on a fuller sound.** Init, the default patch, is now a struck string, bright, with
  a 6-second decay, in the same room. It was a metal bar that thinned to a single tone within half a
  second. The defaults of Level, Hardness (0.92), Material, Decay, Damp, Strike Pos and Brightness
  follow it. Projects and saved patches keep the values they were saved with.
- **The factory presets play at about the same loudness**, set again on the corrected room (see
  Fixed), and 15 of them have harder mallets: Bending Room, Celesta, Hand Drum, Kalimba Box, Marimba,
  Metal Closet, Rattle Can, Steel Pan, Struck String, Temple Gong, Tine EP, Tubular Chime, Upright
  Piano, Vibraphone and Wood Block. The short ones (Hand Drum, Wood Block, Rattle Can) still measure
  lower. A firm note on some presets now reaches the output's soft knee.
- The output is 8.2 dB louder, so the synths play at about the same level: about −18 dBFS RMS for
  the middle C of the Init it had then; the new Init is louder. Presets and saved projects come out 8.2 dB louder
  too.

### Fixed

- **The room is tuned to the note you play.** It was tuned to about the pitch its voice had played
  before, so the same note changed in tone and in loudness (by up to 13 dB in Temple Gong) with the
  notes before it, and the first note after loading got a wrong room too. Patches with a strong room
  sound different from before, and even across the keyboard: check the Level of your own.
- A ringing note keeps its level when its pitch moves (a bend, a glide or the Pitch knob). It could
  get up to 4 times louder two octaves down.
- A mode dropped by the Modes knob is cleared. It used to come back, frozen, when the count went up
  again.
- Very low, long-ringing modes could run away and break the sound. They are now stable at every
  pitch and decay.
- A numerical fault (a NaN) in the modes or the output stage now gives silence for a moment, and the
  sound starts again. It used to silence the synth until it was reloaded.
- A note that takes over a sounding voice now starts on time, whatever the buffer size, after a 5 ms
  fade of the old note, and nothing of the old note carries into it. A release that arrives during
  that fade is no longer lost. When every voice is already being taken over, the newest note wins.
- All Sound Off and a host reset fade the sound out instead of clicking, and leave nothing of the
  old note in the next one.

## [0.9.5] - 2026-12-24

### Fixed

- Linux: the VST3 could crash its host when its editor was opened a second time (in REAPER,
  clicking the plugin's name in the FX window does this). The CLAP and the macOS builds were not
  affected.

## [0.9.4] - 2026-12-24

### Added

- The editor's header shows the version; a build off a release's tag adds its commit.

## [0.9.3] - 2026-12-19

### Fixed

- macOS: after the editor was dragged to a display with a different scale (a Retina and a
  non-Retina screen), it kept its old look until clicked. It now redraws once the move settles.
- macOS: on a Retina display the editor could open at a quarter of its area, undoing the size
  the host gave it.

## [0.9.2] - 2026-12-08

### Added

- Fifteen factory presets: Vibraphone, Celesta, Tubular Chime, Steel Pan, Hand Drum, Kalimba Box,
  Struck String, Dulcimer, Upright Piano, Temple Gong, Fibonacci Cloud, Rattle Can, Metal Closet,
  Bending Room and Glide Bar, each in a room of its own.

### Changed

- Marimba, Glass Bell, Tine EP and Wood Block each have a room of their own.

### Fixed

- A click at the note-on of a voice that was still ringing, with Room Track on: the room's retune
  moved the tail's reflections at once. The tail now finishes along the old paths.

## [0.9.1] - 2026-11-26

### Added

- VST® 3 and, on the Mac, AUv2 in the download, beside the CLAP.

### Changed

- Help opens the help page in a window of the plugin's own, not in the web browser. Nothing is
  written to the temp folder, and on Linux no web server runs in the host any more.

## [0.9.0] - 2026-11-14

First public preview.

### Added

- StruckSynth's struck object in a room whose every length is measured in wavelengths of the note,
  so the whole room transposes with it.
- Wall effects (Shift, Flex, Rattle, Gap) and wall materials; with tracking off, a plain physical
  room.
- MIDI 2.0 notes taken directly, so a Pitch 7.9 note plays its exact pitch; MPE and CLAP note
  expressions too.
- CLAP plugin for Linux (x86-64) and macOS 26 or later (Apple Silicon).

### Known gaps

- See the README's Known gaps section.

VST is a registered trademark of Steinberg Media Technologies GmbH.
