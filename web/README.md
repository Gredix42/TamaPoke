# TamaPoke web installer

A one-click page that flashes the firmware and loads the sprites from the browser
(Chrome/Edge), with no Arduino or drivers. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/) to flash and **Web
Serial** to push the sprites to the SD with the firmware's `PUT` protocol (the
same one as `tools/send_sd.py`).

## Contents

- `index.html` — the page (flashing + sprite loader).
- `visor.html` — sprite viewer: every evolution line, animated, normal/shiny, all
  actions, with checks (no board needed).
- `bundle.js` — shared sprite access for both pages.
- `manifest.json` — ESP Web Tools config, **multi-part**: `firmware/bootloader.bin`
  at `0x0`, `firmware/partitions.bin` at `0x8000`, `firmware/boot_app0.bin` at
  `0xe000`, `firmware/app.bin` at `0x10000` (built by option 5 of `TamaPoke.bat`).
- `mons.json` — index of the sprites (name and size of every file in
  `../tools/sdcard/mons/`). **Generated** by `tools/pack_bundle.py`.
- `dex.json` — Pokédex data for the viewer. **Generated** by `tools/gen_dex.py`.

## How the sprites are served

The sprites are **not** bundled. They live in the repo, one file each, in
`tools/sdcard/mons/` (987 files, ~140 MB for the 493 Pokémon, all well under
GitHub's 100 MB per-file limit). The page:

1. reads `mons.json`,
2. asks the board what is already on the card (`LS`),
3. downloads and sends **only the missing or changed files**, one by one.

So updating after adding sprites only sends the new ones. Because the page reads
`../tools/sdcard/mons/`, the server must serve the **whole project folder**, not
just `web/`.

After changing sprites (`pack_pmd.py`, `make_thumbs.py`), run
`python tools/pack_bundle.py` to refresh `mons.json` (option 6 of the menu does it).

## Test locally

Web Serial and ESP Web Tools need a **secure context**: `https://` or
`http://localhost`. From the project folder:

```bash
python3 -m http.server 8000 --bind 127.0.0.1
# open http://localhost:8000/web/ in Chrome/Edge
```

On Windows, option 6 of `TamaPoke.bat` does all of this.

## End-user flow

1. **Install TamaPoke** → flashes the firmware (pick the USB port; tick "Erase
   device" for a fresh board).
2. **Connect board** + **Load sprites** → copies the missing sprites to the
   microSD over USB (progress bar with time left). Close the step-1 install tab
   first: only one program can use the port at a time. The card must be FAT32.
3. Choose your starter and play.

A hidden "pick them manually" option lets advanced users send their own `.bin`.

All sprites are from PMD SpriteCollab, CC BY-NC (non-commercial sharing with
attribution is allowed); see [`../CREDITS.md`](../CREDITS.md).

## Deploy (GitHub Pages)

1. Repo settings → Pages → deploy from branch `main`, folder **`/ (root)`** (not
   `/web`: the page needs `tools/sdcard/mons/` too). Pages gives HTTPS
   automatically.
2. The installer ends up at `https://<user>.github.io/<repo>/web/`.

> **Pages on private repos** needs GitHub Pro/Team. If you make the repo
> **public** to use Pages for free, check the sprites licence first (CREDITS).

## Limitations

- Desktop **Chrome/Edge** only (Web Serial isn't in Firefox/Safari).
