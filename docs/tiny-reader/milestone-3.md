# Milestone 3: readable starter stories

Implemented Gabriel, Unicorn, and Puppy as SD-backed stories, each with a title,
six illustrated sentences and The End. Five later-story covers remain previews.
Controls and the ten-second button-2 parent gesture are unchanged. Short power
returns home after saving; long power flushes before sleep. A completed story
reopens at its title. Revisions invalidate incompatible saved positions.

The activity owns a bounded JSON arena (6 KB), 1 KB input buffer, fixed IDs for
at most 32 entries, eight metadata records and one current page. These live in
the activity's existing checked heap allocation rather than the task stack.
The arena is reset and reused per parse; illustrations are vector operations or
streamed 100-byte BMP rows into the existing framebuffer. HalFile's internal
handle allocation follows the existing HAL API. No second framebuffer is added.

## Verification

Run `python3 test/tiny_reader/run.py` after PlatformIO has installed ArduinoJson.
This covers controls/parent timing, 0/1/5/8/10-book navigation, JSON validation
and repeated arena reuse, checksum/revision/sequence handling, SD starter
installation, reboot resume, failed writes, corrupt-newest-slot fallback,
completion restart, malformed page handling and computer pack validation.

The 18-page host art preview is in
`build/tiny-reader-milestone-3/story-preview.png`. It uses actual theme drawing
code with substitute host fonts; actual device legibility remains a hardware
acceptance check. This is intentionally simple prototype art.

On the X3:

1. Open Gabriel, read three pages, short-press power, reopen: same sentence.
2. Sleep midway, wake to shelf, reopen: same sentence. Repeat with a reboot.
3. Check buttons 1/2 next, 3/4 previous; back from title goes home.
4. Advance past The End: home; reopening starts at the title.
5. Open Unicorn and Puppy; verify independent saved positions.
6. Repeat shelf/story/sleep cycles while sampling serial heap. Remain above
   50 KB; confirm no downward trend, unintended actions or excessive ghosting.
7. Hold button 2 for ten seconds, enter regular CrossPoint, check portrait
   navigation, then re-enable Tiny Reader in settings.
8. Review the sentences with a parent before Joanna's independent reading.

The previous working firmware is retained under `build/tiny-reader-milestone-2/`.
M3 only adds `/stories/{gabriel,unicorn,puppy}` when absent and progress under
`/.crosspoint/stories/`. Rolling firmware back leaves these harmless extra files;
copy them before deleting if progress/content should be retained.

See [story-packs.md](story-packs.md) for packaging and the planned phone editor /
staged upload workflow. The phone editor itself is not in this deployment.

## Deployment result

- Focused host suite passed; repository formatting and `git diff --check` passed.
- Default firmware build passed: static RAM 54,076 bytes; flash 5,725,843 bytes.
- Flashed the X3 on `/dev/ttyACM0`; esptool verified hashes and restarted it.
- Three post-startup serial samples held at 134,684 bytes free heap, with a
  114,676-byte largest free block. These idle samples exceed the 50 KB target;
  physical navigation/sleep-cycle testing remains necessary.
- Build, upload and serial logs plus firmware/checksums are retained in
  `build/tiny-reader-milestone-3/`. No commits or remote pushes were made.
