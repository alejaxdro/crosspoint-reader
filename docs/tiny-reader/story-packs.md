# Stories now, phone authoring next

The eight stories are Gabriel, Unicorn, Scout (stable ID `puppy`), Dragon,
Kitten, Prince, Witch, and Wolf. Each has a title,
six sentence pages, and The End. They use original, simple prototype line art.
Names and words such as Gabriel/unicorn need grown-up help; these are early-reader
practice stories, not a claim that every word follows one phonics progression.
Gabriel's friend is a girl in the last two scenes.

## SD format v1

`/stories/<id>/manifest.json`:

```json
{"version":1,"id":"gabriel","revision":1,"title":"Gabriel","art":"gabriel","pages":6}
```

`01.json` through `06.json`, in reading order:

```json
{"text":"Gabriel has a ball.","scene":"ball"}
```

Optional manifest `cover` and page `image` refer to filenames in the same folder.
Supported images are uncompressed 1-bit BMP, BITMAPINFOHEADER (40 bytes), an exact
black/white palette, at most 792 x 528. Images are scaled to fit the available
layout, streamed a row at a time through HAL, without another framebuffer.
An unavailable image falls back to the pack's built-in cartoon.

Limits: lowercase ASCII IDs of 1–32 letters/digits/hyphens/underscores; title
1–24 printable ASCII characters; sentence 1–64; 1–16 body pages; JSON files
at most 1024 bytes. English-only text is intentional for this prototype.
Image filenames use lowercase letters/digits/hyphens/underscores plus `.bmp`.
No nested asset paths. The desktop validator conservatively limits sentences
to 12 words and 14 characters per word. The device additionally checks actual
font widths and shows an error instead of clipping an overlong sentence.

`art`: gabriel, unicorn, puppy, dragon, kitten, prince, witch, wolf.
`scene`: hello, ball, roll, box, friends, play, hat, wind, get-hat, mat, nap.
These scenes are prototype combinations for the starter characters.

The eight prototype slots retain their order. Up to 24 additional valid packs
are discovered by directory scan and alphabetized by ID. Only eight metadata
records and one current page are retained. Invalid manifests/pages are logged
and additional invalid packs are excluded. Starter slots remain visible with
an unavailable-message fallback if their files cannot be read.

## Computer packaging

Edit the single authoring JSON files in `data/tiny-stories/`, whose `pages` is
an array of page objects. Then run:

```sh
python3 scripts/tiny_reader/pack.py data/tiny-stories/*.json --output build/tiny-reader-stories
```

Copy the resulting `stories` tree to the SD root. The firmware's pre-build step
also embeds these tiny starter JSON files and installs each absent starter pack
on first entry into child mode. Existing manifests are preserved. Assets/pages
are written before the manifest. Existing custom content is never upgraded by
silently overwriting it. A targeted migration recognizes the exact original Pip
pack, moves it to `/.crosspoint/story-backups/puppy-v1`, then installs Scout
revision 2. Customized packs are preserved. Interrupted installation retries on
the next startup; the complete original remains in its backup folder. Increment `revision` whenever page order/content changes;
old positions then reset to the title. New packs are discovered on re-entry to
child mode or restart.

Progress lives in `/.crosspoint/stories/<id>.a` and `.b`: two checksummed 20-byte
records with revision, sequence, page and completion. Page changes debounce for
one second, writes are spaced by at least three seconds, and home/sleep flush
immediately. An incomplete latest record falls back to its valid predecessor.
A failed write is logged and displayed; leaving the story/sleep waits for a
successful save. Abrupt power loss can lose the last debounced page turn.

## Phone roadmap (not implemented in this milestone)

Use the existing CrossPoint File Transfer web interface as the entry point.
Current `/mkdir` and `/upload?path=...` endpoints can carry these ordinary files;
upload refuses overwriting existing files. No cloud account is required for
local transfer. The parent leaves child mode to start File Transfer, then
returns to child mode to rescan the library.

1. Add a mobile-friendly Stories section with title, character, and one sentence
   per page; add/remove/reorder pages and preview the landscape reading layout.
2. Keep the same v1 manifest/page schema. Offer built-in scenes initially. Add
   phone-side image cropping, resizing and black/white thresholding, exporting
   the supported BMP format. Validate all pages before transfer.
3. Upload to a staging folder, stream to SD using HAL, then validate and publish
   the manifest last. Add a bounded server publish endpoint before supporting
   replacement: ordinary upload currently rejects overwrites. Preserve the
   previous revision until new publication succeeds and recover interrupted
   transfers without exposing a half-uploaded story.
4. Retain stable IDs, increment revisions for edits, refresh the library after
   transfer, and offer download/export plus clear upload errors and retry.
5. Evaluate optional assisted story generation separately. Keep any service
   credentials on the phone/backend, never embed them in reader firmware.

Acceptance for that phase: complete the workflow in a phone browser; interrupted
upload leaves the old story readable; edited revisions reset progress; malformed
packs cannot appear as readable books; heap stays above 50 KB during transfer.
