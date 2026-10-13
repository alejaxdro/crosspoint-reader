# Joanna's Tiny Reader — milestone 2

A landscape bookshelf replaces the diagnostic home. There are eight built-in
placeholder books, ordered Gabriel, Unicorn, Puppy, Dragon, Kitten, Prince,
Witch, and Wolf. They are navigation previews, not finished stories.

## Interaction

- Four books per shelf, two shelves. A thick outline marks the selection.
- Button 1 advances across the top shelf, then the bottom. Button 4 reverses.
  Moving past either end wraps to the opposite end.
- Either middle button opens the highlighted cover. Buttons 1/2 advance to a
  "Your story will be here soon" preview, then return to the shelf. Buttons 3/4
  go back to the cover, or from the cover to the shelf.
- Short power returns to the shelf with the same selection. Returning from the
  parent menu or preview also preserves selection. Selection is held in the
  activity, not written to SD; wake/cold boot starts with Gabriel selected.
- Hold button 2 for ten seconds on the shelf for parent access. Sleep, wake,
  parent access, and adult settings retain milestone-one behavior.

## Device acceptance gate

Ask Joanna to find Puppy, open it, then return to the books. Repeat with Unicorn
and Gabriel. Observe whether she can identify the cartoons and tell which cover
is selected without relying on the button hints.

Check 1→2→3→4→5 across the row boundary, 8→1 forward wrap, and 1→8 backward
wrap. Open a non-first book and return using power, previous-from-cover, and
next-from-preview; each should retain that book's outline. Confirm both middle
buttons open and both reading pairs work. Recheck ten-second parent access.

Cycle the shelf at least three times and open/return from each book. Look for
stale outlines and clipped cover titles. The renderer uses fast monochrome
refreshes with a full refresh every eight renders to clear accumulated ghosting.
Watch CHILD serial logs for steady free heap above 50 KB across equivalent
states. Check sleep and wake, then regular CrossPoint after leaving child mode.

The generic selection model is host-tested with zero, one, five, eight, and ten
entries, including additional shelf pages. This deployment deliberately displays
only the eight built-in covers; loading a variable library comes with story packs.

## Implementation and verification

All cover and cartoon drawing passes through UITheme. Simple vector strokes
render directly into the existing framebuffer; no image decoding buffer, new
heap allocation, SD write, or render task is added. Layout derives from the
oriented viewport and bezel margins. The existing child activity is reused for
short-power home, preserving selection without allocating another activity.

Host tests:

```sh
c++ -std=c++20 -Wall -Wextra -Werror -I. test/tiny_reader/ControlsTest.cpp -o /tmp/tiny-reader-controls-test
/tmp/tiny-reader-controls-test
c++ -std=c++20 -Wall -Wextra -Werror -I. test/tiny_reader/ShelfTest.cpp -o /tmp/tiny-reader-shelf-test
/tmp/tiny-reader-shelf-test
```

Both are also registered in the CMake test suite. The shelf art was inspected
with a host raster preview of the actual theme drawing code, using substitute
host fonts. Device screenshot and physical display checks remain authoritative.

The working ten-second milestone-one images remain under
`build/tiny-reader-milestone-1/`; the original device flash backup remains under
`build/tiny-reader-backups/`. Keep those for rollback. Build directories are
ignored and must not be committed. Story packs, reading progress persistence,
and finished artwork remain subsequent milestones.

## Deployment result

- Default X3/X4 build passed with PlatformIO 6.1.18; both host tests passed.
- Flashed the connected X3 on `/dev/ttyACM0` with esptool; hashes verified and
  the device restarted. Milestone-two images and checksums are retained in
  `build/tiny-reader-milestone-2/`.
- Post-upload serial samples reported 144,260 bytes free heap and a 114,676-byte
  largest free block. These idle samples do not replace the interaction tests.
- The existing serial SCREENSHOT command returned an incomplete framebuffer
  (808 of 52,272 expected bytes). No complete device screenshot was obtained;
  visual acceptance must be performed on the reader. The screenshot transport
  was not changed in this milestone.
