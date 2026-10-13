# Eight-story prototype library

- Gabriel's friend uses a girl cartoon in the final two sentence scenes.
- Puppy is titled Scout, and every occurrence of Pip in its sentences is Scout.
- Dragon, Kitten, Prince, Witch and Wolf now have title pages, six short
  illustrated sentences and The End. All eight shelf slots open real stories.
- The original controls, parent gesture, page saving and completion behavior
  remain unchanged. The new artwork uses the existing vector drawing path and
  framebuffer; it adds no heap buffer.

The Scout migration compares every original v1 file against its bundled checksum.
Only an unchanged original pack is moved to
`/.crosspoint/story-backups/puppy-v1`; the installer then installs revision 2.
Customized puppy packs are preserved. A failed backup leaves the original pack
in place. Scout's revision change resets its saved position to the title.
Gabriel's sentence order/revision is unchanged, so its position is retained.
Migration uses the existing reusable JSON buffer; no new allocation is needed.

Focused host tests cover all eight readable packs, the original-to-Scout
migration, customized-pack preservation, failed-backup handling, plus existing
controls, persistence, parser and packaging checks. Run:

```sh
python3 test/tiny_reader/run.py
```

Host previews using the actual theme drawing code (substitute host font) are
in `build/tiny-reader-library-update/gabriel-friend.png` and `all-stories.png`.
Hardware acceptance: check Gabriel's last two scenes, Scout's cover and sentences,
open each new book, then check home/reopen and sleep/reopen progress behavior.
The previous deployed firmware is in `build/tiny-reader-milestone-3/`.

Deployment: focused host checks passed; default firmware build passed (54,076
bytes static RAM, 5,729,207 bytes flash). Esptool verified the upload and restarted
the X3. Two post-startup samples held at 134,684 bytes free heap, above the 50 KB
target. On-device visual and interaction acceptance remains with the user.
Firmware, checksums, previews and logs are retained in
`build/tiny-reader-library-update/`. No commits or pushes were made.
