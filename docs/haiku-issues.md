<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->

# Problems of Haiku found while building SEN

What did not behave as documented or as POSIX says, with a small program that shows it, what SEN does about it, and whether it was reported. Since 2026-12-22 these are tracked for RenkuOS only: nothing is reported to Haiku, which does not accept AI-based work. Tested on Haiku R1/beta6 (x86_64,
hrev60299 nightlies) unless an entry says otherwise. Add new findings here as they turn up; a report to the Haiku bug tracker can be written from an entry.

| # | Where | Short | Reported to RenkuOS |
|---|---|---|---|
| 1 | libroot, `mktime` | one second late for times before 1970 | no |
| 2 | libroot, time zones | `tm_zone`/`tzname` are zone names, an unknown `TZ` is silently GMT | no |
| 3 | FileTypes | `-type <mime>` is ignored when FileTypes already runs | no |
| 4 | Support kit, `BPropertyInfo` | `FindMatch` did not match entries with index specifiers | no |
| 5 | package daemon | a second revision of a package makes it wait for a dialog, silently | no |
| 6 | kernel, VM guest | kernel page fault at shutdown after BFS index errors; the VM also freezes with QEMU at 300% CPU (not yet narrowed down) | no |
| 7 | BFS | indices keep entries of deleted files after a forced stop; queries silently return only a part | no |
| 8 | Debugger | no stack in a crash report, and it crashes or hangs while it tries | no |
| 9 | Interface kit | `SetHighUIColor()` with a link colour can draw black | no |
| 10 | `catattr` | `-r` frees its buffer twice | no |
| 11 | Support kit, `BUrl` | `UrlEncode()` garbles letters outside ASCII | no |
| 12 | Interface kit, `BGridLayout` | `ItemAt()` returns `0x1` for a cell that an item spans | no |
| 13 | app_server | crash while drawing a scaled bitmap with transparency | no |
| 14 | Support kit, `BDateTime` | `Time_t()` has no days before 1970 | no |
| 15 | app_server | crash in the bilinear scaler for an opaque bitmap, too | no |
| 16 | Media kit, ffmpeg plugin | no audio track can be written | no |
| 17 | kernel, VM guest | page fault in a kernel add-on at shutdown, after BFS "inode is already deleted" | no |

## 1. `mktime` is one second late before 1970

`mktime` of a time before 1970-01-01 returns a value that is one second too large; `localtime_r` of that value shows `00:00:01`. From 1970 on it is right. The zone does not matter
(the VM runs in Vienna, `TZ` unset).

```c
#include <stdio.h>
#include <string.h>
#include <time.h>
int main(void) {
	int years[] = {1939, 1950, 1969, 1970, 1971, 2024};
	for (int i = 0; i < 6; i++) {
		struct tm p; memset(&p, 0, sizeof p);
		p.tm_year = years[i] - 1900; p.tm_mon = 4; p.tm_mday = 5; p.tm_isdst = -1;      // 5 May, 00:00:00
		time_t r = mktime(&p);
		struct tm q; localtime_r(&r, &q);
		printf("%d: %lld -> %04d-%02d-%02d %02d:%02d:%02d\n", years[i], (long long)r,
			q.tm_year + 1900, q.tm_mon + 1, q.tm_mday, q.tm_hour, q.tm_min, q.tm_sec);
	}
}
```

```
1939: -967597199 -> 1939-05-05 00:00:01      (should be -967597200 -> 00:00:00)
1950: -620441999 -> 1950-05-05 00:00:01
1969: -20825999  -> 1969-05-05 00:00:01
1970: 10710000   -> 1970-05-05 00:00:00      (right from here on)
```

Expected: `mktime` and `localtime_r` are inverse to each other; the first line should read `-967597200`.
Found with a birthday of 1939 in a calendar file: its start was stored as 00:00:01. **SEN:** the calendar extractor looks at the result with `localtime_r` and moves it by the
difference when that is less than a minute (`CheckedMktime` in `sensei/plugins/calendar-extractor/core/IcsCalendar.cpp`).

## 2. Time zone names

With `TZ` set to an IANA name (`Europe/Vienna`) the library finds the rules, but:

```
TZ=Europe/Vienna    tm_zone=[GMT+2] gmtoff=7200 isdst=1 tzname=[Europe/Vienna,GMT+2]     (POSIX: CEST, tzname = CET, CEST)
TZ=America/New_York tm_zone=[EDT]   gmtoff=-14400 isdst=1 tzname=[America/New_York,EDT]  (tzname[0] should be EST)
TZ=Not/AZone        tm_zone=[GMT]   gmtoff=0 isdst=0 tzname=[GMT,GMT]                    (no error: a typo is UTC)
```

- `tzname[0]` is the name that was set, not the abbreviation of the standard time; `tm_zone` is `GMT+2` for Vienna (a zone for which the data has no abbreviation) but `EDT` for New York.
- A name that is not a zone is not an error: the time is GMT, and the program cannot tell it from a real zone with offset 0 except by trying January and July.

**SEN:** zone names are checked by their offsets in January and July (`PosixZoneOffset` in the calendar extractor); a few names that are UTC all year are listed by name.

## 3. FileTypes: `-type` only works at the start

`FileTypes -type <mime>` selects the type in the list, but only when the process starts and opens its window (`FileTypes::MessageReceived`, `kMsgOpenTypesWindow`: `fArgvType` is applied once).
When FileTypes runs already, the argument arrives as `B_ARGV_RECEIVED`, the type is stored and nothing changes on the screen. A bare MIME type as argument is taken for a path and ignored. The
window understands `kMsgSelectNewType` with a string field `type`, but no message that selects a type that exists.
Expected: opening FileTypes again with `-type` shows that type (and brings the window to the front). **SEN:** the FileTypes of SEN (`sen_filetypes`, signature `application/x-vnd.sen-labs.FileTypes`) is asked by a message (`sen::cmd::kOpenMimeAttribute`) and selects the type also when it runs; the SEN server decides which of the two to ask (`kUiOpenType`, the setting *Use the FileTypes of SEN*), and Shoji's link on `META:TYPE` sends that message to the server (without a server it starts the one of Haiku with `-type`).

## 4. `BPropertyInfo::FindMatch` and index specifiers

Seen while writing the scripting suite of Toji: an entry of the property table that is declared with `B_INDEX_SPECIFIER` or `B_RANGE_SPECIFIER` was not matched by `FindMatch`, a
handler that matched by its own code worked. Not re-checked in this repository, no small program yet. **SEN:** a small matcher of its own.

## 5. Package daemon waits for a dialog

Two revisions of one package in `~/config/packages` (or a package that is installed from a repository in `/boot/system` as well) make the package daemon open a "Package changes" window that asks which
to keep, and nothing is activated until someone answers. The syslog says only `Volume::_PackagesEntryCreated`. Expected at least a line in the log; a test that copies packages into a VM looks as if
the package did not install. **SEN:** the test scripts delete the older revision first.

## 6. The VM hangs at shutdown when it has the emulated Intel HD Audio (`hda`)

The guest of the test VM (UTM, QEMU, "Sound card: Intel HDA" = PCI 8086:293e) hangs at "Asking other processes to quit" on every restart (`shutdown -r`); QEMU spins at about 300 % CPU, ssh does not answer.
The log of the boot that hung ends with `msi_free_vectors: freeing 1 vectors starting from 35`: the vector of the `hda` driver (once followed by a kernel page fault in an add-on). Seen on hrev60455 and hrev60493,
with and without a package update before it. **Workaround:** no sound device in UTM; the card `virtio-sound-pci` does the same, because Haiku has no driver for it (no output in the sound preferences). The restart works every time since. The VM has no sound then. Evidence and the way it was found:
[analysis-vm-shutdown-hang.md](analysis-vm-shutdown-hang.md). Not reported upstream (see the notes on contributions). The BFS lines in the same logs (`inode ... is already deleted`) are unrelated to the hang.
**SEN:** the reverse relations take every file once, keyed by its `SEN:ID` (a query could list a file several times).

## 7. BFS indices keep entries of deleted files after a forced stop

After the VM was stopped by force (it was frozen), queries on an index silently returned a part of the files: `query "SEN:TO==*"` found 146 of the 245 files that have the attribute, and the
syslog had `bfs: inode N is already deleted!`, `IndexIteratorGetEntry:199: Bad data` and `could not get inode N in index!` on every run of the query. The query (and `BQuery::GetNextRef()`) stops at
the first such entry, so everything behind it is lost without a clear error; the chunk indices (`SEN:TO:7`) were damaged, too. `checkfs` does not repair the indices. **Workaround:** remove the
index, create it again and write the attribute of the files again: `rmindex -d <volume> <attr>`, `mkindex -d <volume> -t string <attr>`, `reindex -r <attr> <folder>` (the options are `-d` and `-r`,
not `-p`). SEN does it with *Check & Repair* (`sen repair`); a loop over a query skips an entry that cannot be read (`sen::ReadQuery`). Not reported upstream (see the notes on contributions).

## 8. Debugger writes no stack into a crash report, and crashes or hangs while it tries

hrev60531, 2026-12-03. WebPositive crashed in its window thread (segment violation) after a link was opened from Shoji; the report on the Desktop names the threads and the faulting one, but has no
stack. The Debugger that wrote it crashed itself in a worker thread (invalid opcode in `libbe.so`, below `Worker::_WorkerLoop()`) and left a second report. The same day a Tracker build (Akita)
that crashed (its executable was replaced while it ran, a mistake of the test) got the same short report, and `Debugger --save-report --team N` stayed behind after the team was gone, until it was
killed. Not reproduced on purpose; what makes WebPositive crash is not known (the report has nothing). **SEN:** Shoji opens a link once per double click (no second invocation that could start
the browser twice); for a frozen program take the stack with `gdb` or the Debugger's `sc` by hand before killing it. Not reported upstream (see the notes on contributions).

## 9. `SetHighUIColor()` with a link colour can draw black

hrev60550, 2026-12-03. Shoji's link labels set their colour with `SetHighUIColor(B_LINK_TEXT_COLOR)` in `Draw()`. They came out black (the panel text colour), turned blue only after the mouse had
been over them, and went black again where a part of them was drawn again (another window over it). `ui_color(B_LINK_TEXT_COLOR)` in the same session is blue (51,102,187). Likely cause, from the
sources: the client's `ui_color()` replaces a colour that the appearance settings never stored (`B_TRANSPARENT_COLOR` in the shared table) with Haiku's default, while the app_server, which
resolves a `SetHighUIColor()` itself (`ServerWindow`, `AS_VIEW_SET_HIGH_UI_COLOR` -> `DesktopSettings::UIColor()`), takes the table as it is. **Workaround:** `SetHighColor(ui_color(...))` (the
colour is looked up in the program); the labels are blue at once since. Not reported upstream (see the notes on contributions).

## 10. `catattr -r` frees its buffer twice

hrev60550, 2026-12-04. `catattr -r Media:Thumbnail <file>` stopped with "bogus pointer (double free?)" in `free()` called from `main` (the report names the semaphore `BLocale`, which only
belongs to the locale roster and has nothing to do with it). Cause, from the sources: commit 54e0bf0d0b (2026-11-20, "Use BStackOrHeapArray for char* buffers in multiple places") made the read
buffer of `catAttr()` a `BStackOrHeapArray<char, 512>` and removed the `free()` calls, except the one at the end of the raw branch (`if (keepRaw) { ... free(buffer); ... }`). The array converts
to `char*`, so this compiles; it frees a stack address (attributes of up to 512 bytes) or the heap block that the destructor frees again. Every `catattr -r` crashes since. **Workaround:**
`catattr` without `-r` (a hex dump of the first 64 KiB) or a small `fs_read_attr()` program; SEN does not call `catattr -r`. Not reported upstream (see the notes on contributions). Still so with hrev60580 (2026-12-08).

## 11. `BUrl::UrlEncode()` garbles letters outside ASCII

hrev60580, 2026-12-08. `BUrl::UrlEncode(BString("Über"), true)` gives `%FFFF%FFFFber` instead of `%C3%9Cber`; ASCII (spaces, `&`, `#`, `%`, quotes) is encoded right. Likely cause (from the output,
not checked in the sources): the byte is formatted as a signed `char`, so a UTF-8 byte becomes `FFFFFFC3` and is cut to the first four digits. Repro: print the result of that call (`g++ x.cpp -lbe`).
**Workaround:** encode the bytes as `unsigned char` in own code (`EncodeForAddress()` in Shoji's `ShojiLinkLabel.cpp`; the plugins have their own encoders already). Not reported upstream (see the
notes on contributions).


## 12. `BGridLayout::ItemAt(column, row)` returns `0x1` for a cell that an item spans

hrev60402 sources (`src/kits/interface/GridLayout.cpp`), seen 2026-12-09. An item that spans several cells is stored in the first one only; the others hold the private mark
`OCCUPIED_GRID_CELL`, `(BLayoutItem*)0x1`, and the public `ItemAt()` returns it, so a `NULL` check passes and using the item crashes. Repro: `grid->AddView(view, 0, 0, 2, 1)`, then
`grid->ItemAt(1, 0)->View()`. **Workaround:** accept only pointers that are among `BLayout::ItemAt(index)` (`LetFieldsGrow()` in Shoji's `FormColumns.cpp`), or read the cells before anything spans them
(`ReadFormRows()` in `ShojiTemplateView.cpp`). Not reported upstream (see the notes on contributions).

## 13. `app_server` crashes while it draws a scaled bitmap with transparency

hrev60609, 2026-12-13. The whole desktop stopped, the console Debugger held `app_server`: segmentation violation in
`BitmapPainterPrivate::BilinearDefault<ColorTypeRgba, DrawModeAlphaOverlay>::DrawToClipRect()`, reading a source pixel outside the bitmap, called through `DrawingEngine::DrawBitmap()`. It happened
in the graph of SEN at a high zoom while the mouse hovered over relations: `DrawBitmap(bitmap, source, dest, B_FILTER_BITMAP_BILINEAR)` with `B_OP_ALPHA` / `B_PIXEL_ALPHA` / `B_ALPHA_OVERLAY`, a
72 x 72 `B_RGBA32` bitmap scaled to the size of the node, clipped by the view and drawn again for every hover. The exact sizes and clipping that trigger it are not known (no repro program yet).
**Workaround:** scale the bitmap in the program to the size it is shown at and draw it unscaled at whole pixels (`GraphView::_Disc()` in sen-core's `GraphWindow.cpp`). Not reported upstream (see the
notes on contributions).

## 14. `BDateTime::Time_t()` has no days before 1970, so a date field shows 01.01.1970

hrev60609, 2026-12-14. `BDateTime(BDate(1941, 7, 6), BTime(12, 0, 0)).Time_t()` returns -1 (also for 1969), and `BDateFormat::Format()` makes `01.01.70` of it. `BPrivate::DateEdit` (the date field of the
Time preferences) builds its text this way, so it shows 01.01.1970 for any older date, although `GetDate()` still has the right one. Repro: print both calls for a year before 1970 (`g++ x.cpp -lbe`).
**Workaround:** format the day and month in a leap year after 1970 and put the real year in its place (`ShojiDateControl::_Layout()` in Shoji). Not reported upstream (see the notes on contributions).

## 15. `app_server` crashes in the bilinear scaler also for an OPAQUE bitmap (a part of it drawn stretched)

hrev60609, 2026-12-19. Same crash as no. 13, but in `BitmapPainterPrivate::BilinearDefault<ColorTypeRgb, DrawModeCopy>::DrawToClipRect()` (called through `Painter::BitmapPainter::Draw()`,
`Painter::DrawBitmap()`, `DrawingEngine::DrawBitmap()`, `ServerWindow::_DispatchViewDrawingMessage()`): the desktop stopped and the console Debugger held `app_server` (the Debugger shows only
"thread stopped: w:<team>:<window>", and `kill`ing it leaves the guest at 300 % CPU for good: the VM had to be stopped by force). The bitmap is a plain `B_RGB32` bitmap WITHOUT alpha, so no. 13's
"with transparency" is not the whole story. Found in SEN Flow (sen_flow, the flythrough): the software rasteriser draws a frame into a `B_RGB32` bitmap that is smaller than the view (an internal
resolution of 70 % of a 1891 x 1121 window, bitmap 1324 x 784), and `Draw(updateRect)` drew only the invalidated part: `DrawBitmap(bitmap, from, to, B_FILTER_BITMAP_BILINEAR)` with `from` the update
rectangle scaled into the bitmap (rounded outwards to whole pixels) and `to` the same rectangle scaled back to the view. Several small rectangles per frame, 30 frames a second; the first run of a few
minutes was fine, the crash came in a later run. Not reproducible on demand, the exact rectangles are not known.
**Workaround:** draw a stretched bitmap whole (`DrawBitmap(bitmap, bitmap->Bounds(), Bounds(), B_FILTER_BITMAP_BILINEAR)`, never a part of it, and no source rectangle that is not the whole bitmap);
draw parts only at 1:1 (`DrawBitmap(bitmap, part, part)` has no scaler). Both crashes are a read outside the source bitmap in the scaler of `BitmapPainter` for rectangles that the clipping cuts; to be
fixed in the app_server of SENryu and RenkuOS (look at how `BitmapPainter::Draw()` rounds the source rectangle against the clip rectangle). Not reported upstream (see the notes on contributions).

## 16. The ffmpeg media plugin cannot write an audio track (`BMediaFile` / `BMediaTrack::WriteFrames()`)

hrev60659, 2026-12-20 (the ffmpeg plugin of that nightly: libavcodec 6). Video works (MPEG-4, Theora and MJPEG in Matroska, AVI and Ogg: `get_next_encoder()` lists them and `WriteFrames()` writes them), audio does not.
Repro: a 40-line program that finds a writable file format with `get_next_file_format()`, an encoder with `get_next_encoder(&cookie, &format, &rawAudio, &encodedAudio, &info, &in, &out)` for a raw 16 bit or float
stereo 44100 Hz input (`channel_mask` 3, `valid_bits` set), `CreateTrack()`, `CommitHeader()` and then `WriteFrames()` of 1024..4096 frames: **AAC and AC-3** (Matroska, AVI, MPEG) fail with "Initialization failed" at the
first write (`AVCodecEncoder::_OpenCodecIfNeeded()` cannot open the codec: the native encoders of ffmpeg want planar float, `AVCodecEncoder::SetUp()` hands them the interleaved format of the input and does not convert);
**FLAC** fails at `CommitHeader()` (Matroska: "General system error") or after the first frames (AVI, WAV), **PCM** (WAV, Matroska) fails at the first write with "General system error", Ogg audio says
"No extradata present". So no audio track can be written through the Media Kit at the moment. **Workaround:** SEN Flow writes the music of a film as a WAV file of its own (`WaveWriter`, `src/flow/FlowWave.cpp` in sen-core)
beside the video and leaves the muxing to `ffmpeg` on the Mac (`ffmpeg -i film.mkv -i film.wav -c:v copy -c:a aac film-with-sound.mkv`). To be fixed in `AVCodecEncoder` (convert to the sample format that the codec
lists in `sample_fmts` with libswresample, and open the codec when the header is committed so that the extradata exists). Not reported upstream (see the notes on contributions).

## 17. Kernel page fault in an add-on at shutdown, after BFS "inode is already deleted"

hrev60659, x86_64, test VM (UTM, QEMU, 4 CPUs); found on 2026-12-22 in `/var/log/previous_syslog`, which was written by an earlier boot that had run for about 45 hours. The log ends like this:

```
bfs: inode at 1577817 is already deleted!
bfs: inode at 1572901 is already deleted!
msi_free_vectors: freeing 1 vectors starting from 35
free_io_interrupt_vectors: freeing 1 vectors starting from 35
vm_page_fault: vm_soft_fault returned error 'Bad address' on fault at 0xc, ip 0xffffffff8059fa77, write 0, kernel, exec 0, thread 106
```

A kernel read at address `0xc`, that is a field behind a null pointer. The address of the instruction is above the kernel's `_end` (`0xffffffff8023f000`), so it is in a loaded add-on; which one is not
known (there is no stack in the log). The `msi_free_vectors` lines show that the system was shutting down (compare no. 6). Whether the BFS messages (no. 7) have to do with the fault or only come before it
is not known. No repro, and not checked on RenkuOS.

A freeze on hrev60677 (2026-12-22, during a `make -j4` build: mouse and ssh dead, QEMU at 300 to 370 % CPU) is **not** this: after the forced stop the syslog of that boot had neither a page fault nor an
"already deleted" line, and `checkfs -c` found both volumes consistent. Its cause is not known.

## 18. `rmattr` fails with "Invalid Argument" for every attribute

Seen on hrev60677 (nightly of 2026-12-20). `rmattr abc file` answers `error removing attribute abc from file: Invalid Argument` and the attribute stays. `rmattr` opens the file read only
and calls `fs_remove_attr()` on that descriptor, which is now refused:

| call | result |
|---|---|
| `fs_remove_attr()`, file opened `O_RDONLY` | Invalid Argument |
| `fs_remove_attr()`, file opened `O_RDWR` | ok |
| `BNode::RemoveAttr()` on a file | ok |
| `BNode::RemoveAttr()` on a folder | Invalid Argument (a folder cannot be opened for writing) |

**Workaround:** in C++ use `BNode::RemoveAttr()`, or open the file for writing. A shell script has no way to remove an attribute: overwrite it (`addattr`) with a value that its reader takes as
none. Note that `rmattr` exits with 0 although it failed, so a script does not notice by itself.

`sen-oni/scripts/oni.sh` overwrites since 2026-12-22: an empty checksum (`SEN:onto:sum`) matches no folder, and the file manager reads saved columns only as raw data, so `_trk/columns_le` and
`_trk/columns` written as an empty string give the default columns (checked in Akita).

**Fixed upstream.** A check of the open mode added on 2026-12-19 (`2c9bb44079`) was taken out of `attr_remove()` and `attr_rename()` again on 2026-12-24 (`17694f2746`, ticket 20611). Checked on hrev60751: `rmattr` removes the attribute.
On a nightly in between, everything that removes an attribute from a folder fails (the **public** level of a folder, for one); Akita says so instead of dropping the change. A RenkuOS that takes the first change needs the second one, too.

## 19. Many see-through lines on top of each other leave black patches

Seen on hrev60677. A view draws hundreds of thin lines or curves in `B_OP_ALPHA` with a solid pattern: where faint, nearly level ones lie on each other, the pixels get darker than the background and end up black, often with a
sharp flat edge. The fast path for a run of pixels in one colour (`DrawingModeAlphaPOSolid.h`) passes `alpha >> 8` to `blend_line32()` (`headers/private/app/drawing_support.h`), which computes `(pixel * (255 - a)) >> 8`
for each channel. With little coverage `a` is 0: nothing is added, and the pixel still loses 1/256 every time.

**Workaround:** a pattern that is not solid takes the other blend path, which rounds correctly. Set the high and the low colour to the same colour and draw with `B_MIXED_COLORS`
(`StrokeBezier(points, B_MIXED_COLORS)`): it looks the same as solid. The circular layout of the SEN graph does that (`sen-core/src/ui/GraphWindow.cpp`).

## 20. WebPositive: double free when a browser window is closed

Seen once on hrev60677. WebPositive ends in the debugger with `double free` in `SettingsMessage::RemoveListener()`, called from `BrowserWindow::~BrowserWindow()`. A save panel had been opened before (its thread was still
there) and a page had been saved from the window shortly before it was closed. `RemoveListener()` locks the list, so the memory was likely damaged earlier and only found here. No way to repeat it is known yet.

**Workaround:** none needed: SEN only hands WebPositive an address to open, and it starts again as usual.
