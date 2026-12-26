# Changelog

All notable changes to StruckRoom. Versions follow the git tags; the format is
[Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

### Changed

- The editor's knobs are flat: a solid cap with a pointer, and a ring in the panel's colour that
  shows the value. On Pitch, Stretch, Bell Amt, Brightness and the Expression knobs the ring fills
  from the value that does nothing, which has a small mark.
- Modes and Stretch turn in whole steps, and a click of the wheel is one step. Stretch has a tick at each.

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
