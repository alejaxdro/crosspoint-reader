# Joanna's Tiny Reader — milestone 1

This deployment checks landscape orientation and physical controls before adding
books. It contains a diagnostic home screen, a reading-control test, a parent
menu, and a temporary landscape sleep screen. There are no story packs,
bookshelf covers, saved story pages, unicorn artwork, or EPUB child controls yet.

## Enable and leave child mode

In regular CrossPoint, open Settings → System → Joanna's Tiny Reader and turn it
on, then return home. The persisted `childMode` setting defaults to off, so an
upgrade does not replace the existing home screen unexpectedly. Existing adult
button mappings, orientation, sleep artwork, and short-power preference are not
changed.

Hold button 2 for ten seconds on the diagnostic home
screen to open the parent menu. Return to Tiny Reader is selected initially.
Either outer button changes the selected option; either middle button selects.
Selecting Regular CrossPoint saves child mode as off and returns to the normal
home screen. Re-enable it from System settings when ready. A failed settings
write keeps the parent menu open and displays an error.

## Build and installation

The validation environment uses PlatformIO Core 6.1.18. Core 6.2.0 conflicted
with the pinned platform's SCons installation before application compilation
(`SCons.Tool.FortranCommon` missing). The repository's platform version is
unchanged. The temporary tools used here are `/tmp/tiny-reader-tools/bin/pio`
and `PLATFORMIO_CORE_DIR=/tmp/tiny-reader-pio`; these are not permanent installs.

1. Back up the SD card's `/.crosspoint/` directory and keep a known-working
   firmware binary before uploading. Do not clear reading caches or progress.
2. Initialize the pinned dependency: `git submodule update --init freeink-sdk`.
3. Build the combined X3/X4 target: `pio run -e default`.
4. With the X3 connected, upload with
   `pio run -e default -t upload --upload-port <device-port>`.
5. Open `pio device monitor --port <device-port>` for diagnostic logs.

If rollback is needed, flash the retained working firmware using the same
installation method. Restore the backed-up SD settings if necessary. No story
or cache migration is introduced by this milestone.

## X3 parent-gesture constraint

The planned 2+3 chord is not available with the pinned SDK: all four front
buttons share one ADC ladder and InputManager reports only one front key per
sample (`freeink-sdk/libs/hardware/InputManager/src/InputManager.cpp:145`).
The prototype uses a ten-second button-2 hold instead, without modifying SDK
thresholds or guessing analog values. Verify this fallback during acceptance.

## Device acceptance gate

Hold the reader with its four-button edge on the right. Number buttons from
bottom (1) to top (4). This is renderer LandscapeCounterClockwise; the layout
uses the detected screen dimensions, including the X3's 792×528 panel.

- Home: button 1 reports Next; button 4 reports Previous.
- Home: either button 2 or 3 opens the reading test. Its release must not also
  advance within that test.
- Reading: buttons 1 and 2 report Next; buttons 3 and 4 report Previous.
- Hold button 2 on home: nothing opens early; at ten seconds the parent menu
  opens exactly once. Release and verify that release does not select an item.
- Release button 2 before ten seconds: this is an ordinary select and opens
  the reading test. Holding button 2 in that test never opens the parent menu.
- Short power from reading or parent menu returns home. On home it does nothing.
- Hold power for just over one second to sleep. Waking also requires the child
  mode's one-second hold; release after waking must not trigger another action.
- Wake and cold boot land at child home, even if an adult book was open earlier.
- Check inactivity sleep as well as manual sleep. The temporary sleep title must
  remain horizontal. Personalized artwork is milestone 4.
- Repeat 20 home/reading/parent cycles and five sleep/wake cycles. Inspect CHILD
  entry/exit free-heap logs; require more than 50 KB free and no downward trend
  across equivalent states. Confirm legibility and acceptable refresh ghosting.
- Disable child mode and verify normal home, reading, power actions, and all four
  adult reader orientations still work.

Record device/controller variant, firmware build, each result, and any input
that felt confusing. Do not deploy milestone 2 until this gate passes on the X3.

## Host verification

The input classifier has no Arduino dependency and no dynamic allocation:

```sh
c++ -std=c++20 -Wall -Wextra -Werror -I. \
  test/tiny_reader/ControlsTest.cpp -o /tmp/tiny-reader-controls-test
/tmp/tiny-reader-controls-test
```

It also participates in the existing CMake test suite as
`TinyReaderControlsTest`. Tests exercise individual releases, held-entry
suppression, parent-hold timing, short selections, held-release consumption,
reader hold behavior, invalid multi-key states, and timer rollover.

The only new explicit heap allocation is the activity itself, using
`makeUniqueNoThrow` with an OOM check. It must outlive the home-routing function
and is owned by ActivityManager, so a stack object is unsuitable. The classifier
and status fields are activity members; no additional framebuffer, task, image
buffer, or per-input allocation is introduced. Rendering reuses UITheme helpers.

## Validation result

- Default X3/X4 firmware build: passed with PlatformIO 6.1.18.
- Standalone input tests: passed with `-Wall -Wextra -Werror`.
- Translation generation and repository formatting wrapper: passed.
- Build warnings came from dependency/framework sources; hardware behavior and
  sustained free-heap behavior remains unverified.
- Built images are retained locally in `build/tiny-reader-milestone-1/`, with
  SHA256 sums. This ignored directory is not part of the source changes.
- The ten-second hold build was deployed to the connected X3 on 2026-10-12
  (local time), via `/dev/ttyACM0`. Esptool verified the written data and reset
  the reader. A post-upload serial sample reported 119,412 bytes of free heap.
- A full 16 MB pre-deployment flash backup is retained locally at
  `build/tiny-reader-backups/x3-before-10s-20261013.bin` with a SHA256 checksum.
- Physical button timing, orientation, and the full acceptance checklist still
  require device testing; the serial sample is not an interaction test.
- PlatformIO's `nobuild` upload failed before writing because its upload command
  omitted the application offset. Deployment used esptool with the platform's
  offsets: bootloader 0x0, partition table 0x8000, initial OTA data 0xe000,
  application 0x10000. The compiled application was not rebuilt for upload.

## Remaining deployments

2. Eight illustrated placeholder covers: two rows of four, selection outline,
   wrapping, empty slots, and additional shelf screens.
3. Gabriel story pack: title, six sentence pages, end page, and durable resume.
4. Finished Gabriel/unicorn/puppy illustrations and personalized sleep artwork.
5. Parent-curated EPUBs using the same child navigation and home behavior.

Each deployment gets its own build and device acceptance gate. Storygen remains
an unmodified flow reference. Content packaging and persistence tests arrive
with milestone 3 rather than being claimed by the control-only prototype.
