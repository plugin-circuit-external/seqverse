# SeqVerse

WCLAP of [SeqVerse](https://github.com/travisdk/seqverse) 1.1.0 by Henrik (AGPL-3.0-only). Not an official build.

Build: `scripts/build-port.sh ../seqverse` in `circuit-forge`.

## What was changed

- The silent stereo output is left out, SeqVerse only makes notes.
- A take is written in the page and offered as a download: the button "Open folder" is now "Download take", and dragging the page icon
  downloads, too. A web page can't start a drag into another program. The last take is kept as long as the plugin is loaded, no files are kept.
- The main thread does what the original's take writer does on a thread of its own, which browsers refuse.
- Notes that still sounded when the host deactivated the plugin end in the next block. The original forgets them, so they hang in a host that
  doesn't end them itself.

## What to know

- SeqVerse needs a host that sends its notes on to an instrument, and a playing transport.
- After the editor is opened again, the last take has the time of the opening in its file name.
- With the seed on "Auto" everything random is different every time, as in the original.
- Not tested: in a DAW and in openDAW.
