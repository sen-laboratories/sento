<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->

# SEN User Guide

SEN turns your files—papers, books, movies, events, places, people, and notes—into a connected personal knowledge base. Instead of relying on rigid folder hierarchies alone, SEN lets you attach rich details (**attributes**) and meaningful links (**relations**) directly to your files, then browse them as lists, interactive maps, or a visual network.

A few names you will see throughout this guide:

- **Akita** is SEN's enhanced file manager (replacing Haiku's Tracker).
- **Shoji** opens tracked files as clean, readable forms showing their details, preview images, or maps.
- **Contexts** act like separate workspaces (such as *Research*, *Personal*, or *Teaching*), each with its own Library of people, places, and reference items. **Classifications** (such as Labels, Topics, and Projects) help you group items across folders.
- **Ontologies** are installable packs that teach SEN new kinds of items—such as *Scientific Papers*, *Books*, *Movies*, *Places*, or *Events*—and how they connect to one another.

## The SEN Item in the Deskbar

When the SEN server starts, it places its knot icon in the Deskbar.

- **Click** the icon to open a flat list of every item SEN tracks.
- **Hold the SEN key (Command) and click** to open the visual [Graph](#the-graph) instead.
- **Right-click** the icon to open the SEN menu:

  - **Context**: Lists your configured contexts (stored in `~/config/settings/sen/contexts`), with the active one checked. Choose a context to switch to it, or click **Context** itself to open the contexts folder. To create a new context, use **New related... › Context** in the file manager. Each context has its own [Library](#the-library).
  - **Library**: Browses the [Library](#the-library) of your current context, folder by folder. Folders with nothing in them are greyed out. **Browse root...** opens the Library folder itself.
  - **Journal**: Opens today's [Journal](#journal) entry in your current context (creating it from the active template if needed), with a submenu listing all of your enabled templates.
  - **Classifications** (**Labels**, **Topics**, **Projects**, and so on): Each classification type gets its own submenu, which lists those of the **current context** first and then, after a line, those of all other contexts. Where there are more than 30 in either part, **More...** opens the folder with the rest (if the rest is kept in several contexts, there is one such item for each). Click a submenu heading to open the folder of that kind in the current context, or pick a specific entry to open a window of every matching file (for example, *"Files with Label 'Homework'"*—the same view you get from **Open related...** on that classification).
  - **Info**: Displays an overview tree of everything SEN manages across your drives, including installed item types, relation types, and file counts.
  - **SENricherr**: Says how many files of the current context have no metadata yet, and enriches them in one go (see [Files without metadata](#files-without-metadata)).
  - **Check & Repair**: Scans for problems such as damaged search indexes, broken links to deleted files, items whose type is no longer installed, drives missing an index, or files accidentally sharing the same internal SEN ID.
    - A damaged index (which can happen after a crash or sudden power loss) can silently hide links between files. Clicking **Repair** rebuilds the index in seconds, refreshes SEN metadata, and cleans up links to files deleted outside SEN.
    - When SEN is running, copying a file automatically gives the copy a fresh identity—it starts without the original's links, while the original keeps them. If a file was copied while SEN was *not* running, both files end up sharing the same ID. **Check & Repair** lists these duplicates so you can clear the SEN attributes from the copy (SEN cannot guess which file is the original).
    - *Terminal equivalent:* `sen repair` (or `repair-sen-indices.sh`).
  - **Ontologies**: Lists your installed ontologies. Each expands to show its item types (entities, relations, classifications) and their attributes. Clicking an ontology opens its folder; clicking a type or attribute opens it in FileTypes (using SEN's enhanced FileTypes, `sen_filetypes`, if installed and enabled in Settings). Clicking **Ontologies** itself opens `~/config/settings/sen/ontologies`, showing each ontology's version, description, author, and schema in Akita. **Update** refreshes ontologies from currently installed packages (which also happens automatically at startup and whenever packages are installed or removed).
  - **Graph...**: Opens the interactive [Graph](#the-graph) of your items and their connections.
  - **Flow...**: Launches [Flow](#flow), a calm, animated flight through your graph accompanied by generative music.
  - **Restart** and **Restart Akita** *(shown if Akita is installed)*: Restarts the SEN server or Akita—useful for picking up updates without logging out (`Restart Akita` does the same as `akita restart`).
  - **Settings**, **About**, and **Quit**: Opens the [Settings window](#the-settings-window), displays version info, or stops the SEN server. Quitting asks for confirmation first: while SEN is stopped, copying files will duplicate their internal IDs and disrupt lookups. SEN remains off until you start it again (`sen start`) or log in next time.

*Tip:* You can check the same status information from Terminal with `sen info`, `sen types`, and `sen check` (see the `sen-core` README).

## The Graph

The Graph visualizes your SEN collection as an interactive network: each **dot (node)** is a tracked item, and each **line (edge)** is a relation connecting two items. Related items naturally cluster together, making it easy to see at a glance what belongs together—a book and its author, a paper and the studies it cites, or a film and its cast.

![The graph of SEN in dark mode](images/beta2/graph-dark.png)

### Opening the Graph

- Hold the **SEN key (Command)** and click the SEN icon in the Deskbar, or choose **Graph...** from its right-click menu.
- In Akita, hold the **SEN key** and **double-click a file** to open the Graph centered on and highlighting that file. You get the same result by selecting a file in Akita and Command-clicking the Deskbar icon. (With nothing selected—or without Akita—the entire graph opens.)
- To look at just a part of your collection, hold the **SEN key** and double-click a **folder**, or one of **several selected files** (Command-clicking the Deskbar icon works too). See [A Part of the Graph](#a-part-of-the-graph).

### A Part of the Graph

Opened on a folder or on several files, the Graph shows only the items in it (the files directly in the folder) together with their **direct neighbors**, the items they are related to. The status line names what you are looking at and how many of its files are in the graph.

- **Show › Direct neighbors:** Turn it off to see only the chosen items and the relations among them.
- **Show › Selection only:** Turn it off to return to the whole graph.

### Layouts

Choose the arrangement with **Layout** above the graph. Your choice is remembered.

- **Neural** (the default): Related items pull each other together into clusters. Good for discovering which groups your collection falls into.
- **Circular:** All items sit on one circle, ordered into colored arcs by type (when there is only one type, by connected group). Relations are curves through the middle, and those between the same two arcs run together in bundles. Names point outward; where there is no room for all of them, the best-connected items are named first. A legend in the corner names the colors. Arrows also show which way a relation reads when its two directions differ, for example from the citing paper to the cited one. Line labels appear for what you select or point at, or for all lines in a very small graph. This layout works best for a part of your collection, such as a folder or a few selected files.

Switching layouts keeps your selection, and everything below works the same in both.

### What You See

- **Color and size:** Each dot's color reflects its type (people, documents, places, and so on), and its size grows with the number of connections it has. Well-connected hubs display their names right away; other names appear as you zoom in or select a dot.
- **Thumbnails:** When you zoom in, items with a thumbnail—such as a paper preview, book cover, portrait, or institution logo—display it as a circular image framed in their type's color. Toggling **Preview** off hides both thumbnails and hover cards.
- **Direction of links:** Because most relations work both ways, lines show both labels (for example, *"parent of / child of"*). An arrow indicates a one-way relation (the [Circular](#layouts) layout shows more of them).
- **Keeping clutter down:** By default, classifications (labels, topics), contexts, and unconnected items are hidden so they do not overwhelm the layout; you can toggle any of them on using the controls above the graph. Ontologies (which define SEN's types rather than your content) are not shown. The Graph loads up to 2,000 items at once and notifies you in the status bar if your collection is larger.

### Working With the Graph

- **Select and open items:** **Click** a dot to highlight it and its connections, dim unrelated items, and reveal the names of its neighbors. **Double-click** a dot to open the file, just as in Akita.
- **Inspect links:** **Click** a line to select a relation. **Double-click** it to open the corresponding relation folder from the perspective of whichever dot you clicked nearer to (just like **Open related...**).
- **Hover cards:** Point at any dot or line to bring up a translucent preview card. An item's card shows its image, title, key attributes (the same fields shown in Shoji), and connection count. A line's card shows the relation's icon, label from the nearer item's perspective, both connected items, and the number of targets on that side. Move your pointer onto the card and **click** to open the file or relation folder directly. Uncheck **Preview** above the graph to turn hover cards off.
- **Pan and zoom:** **Drag** to move around, use the **mouse wheel** (or `+` / `-`) to zoom toward the pointer, and press **F** to fit the whole graph back into view. Resizing the window automatically refits the graph until you manually pan or zoom.
- **Dark mode:** Toggle **Dark** to switch between light and dark themes. By default it follows your system colors; once you toggle it, your preference is remembered (`SEN:darkMode` in `~/config/settings/sen/sen.settings`).
- **Sync with Akita:** Toggle **Sync with Akita** above the graph (your choice is remembered) to keep the Graph and your file manager linked in both directions. Select a file in Akita and the Graph selects and centers on it; select multiple files or open a folder and the Graph highlights and frames them while dimming the rest. Click a dot in the Graph and Akita opens its folder with that file selected (respecting Akita's **single window** preference).
- **Live updates:** The Graph monitors up to 1,500 files in real time. As you add, remove, or enrich files (for example, extracting authors from a paper), new items and links appear automatically after a brief pause without resetting your zoom, position, or selection. If you open the Graph on a file that has no connections yet, it lets you know and reveals the item as soon as links are added.

![The graph centered on a movie](images/beta5/graph-movie.png)

- Click **Refresh** to reload the graph manually.
- Press **Alt+W** to close the window (the SEN server keeps running in the background).

### Saving as SVG

- **Save... › Graph as SVG...** exports the current view exactly as you see it—same dimensions, zoom level, position, highlighted selection, and visible labels.
- **Save... › Selection as SVG...** *(available when a dot or line is selected)* exports just the selected item along with its direct neighbors, or the two endpoints of a selected line, preserving their layout. Suggested filenames automatically avoid spaces and characters that cause trouble in file paths or URLs.

## Flow

Flow offers an entirely different way to experience your knowledge graph: rather than a map to manage, it is a slow, meditative **flight through your collection**. Items drift toward you out of the dark, illuminate with their names and types as they pass through the center of view, and generate an evolving musical score shaped by what you pass. Think of it as an ambient screensaver woven from your own work and interests.

Flow runs as its own separate program (**SEN Flow**, bundled with the SEN server), so its visuals and audio never interfere with SEN's background work.

![A flight through the graph in the Afterglow theme](images/beta12/flow-epic.png)

### Starting Flow

- Choose **Flow...** from the SEN Deskbar menu (below **Graph...**). Choosing it again brings an already-running Flow window to the front.
- Flow loads up to 5,000 items and arranges connected items near one another so your flight drifts naturally through related clusters.
- Music begins immediately with a sustained bass note in a chosen musical key. Whenever you drift into a new **Context**, it establishes a new key from that point forward.

### What You See and Hear

- Items passing through the central focus band display their names and types, along with circular thumbnails for people, papers, books, or places that have images.
- Every layer of your graph plays a distinct musical role: the **Context** sets the key and holds a continuous bass drone; **Topics** play deeper keyboard or string harmonies; **Concepts**, **Labels**, and **Tags** weave the middle voices; and individual **items** carry the melody. As an item drifts into focus, its connected topics, concepts, labels, and tags sound alongside it, giving every neighborhood of your graph a rich, layered harmony.
- Audio requires a SoundFont. Flow automatically uses *GeneralUser GS* (package `generaluser_gs`) if installed, or falls back to whichever SoundFont is selected in Haiku's Midi preferences. If no SoundFont or audio device is available, Flow runs silently and lets you know why—the visuals work normally.

### Themes

A theme pairs a color palette, flight pace, and musical arrangement. Press keys **1** through **7** to switch themes:

| Key | Theme | Musical Character |
|---|---|---|
| **1** | **Classical** | Concert hall atmosphere: contrabass, dulcimer, bells, kalimba, and koto over a light, steady Taiko pulse, with a flute weaving delicate runs between notes. |
| **2** | **Cathedral** | Expansive stone acoustics: church organ, slow strings, reed organ, and choir voices. Unhurried and solemn. |
| **3** | **Modern** | Soft ambient pads (warm, bowed, and halo), crystal chimes, kalimba, and electric piano. Open and slightly brisker. |
| **4** | **Asian (Zen)** | Pentatonic scale with Taiko drums, shakuhachi flute, koto, and dulcimer, all moving in step with the Taiko pulse. |
| **5** | **Deep Space** | Lush synthesizer pads, deep sub-bass, cavernous reverb, and gently cross-fading notes. |
| **6** | **Warm Groove** | Around 108 BPM: patterned bass, muted guitar chops, Rhodes electric piano, vibraphone, and soft piano. The most upbeat theme. |
| **7** | **Afterglow** | Ambient progressive rock in E minor, at an unhurried 68 BPM in a cavernous hall: a singing fretless bass, a Rhodes piano with tremolo, chamber strings, rolling acoustic guitar arpeggios for individual items, and a lead guitar with stereo echoes for labels. |

![The same graph in the Classical theme](images/beta12/flow-classical.png)

### Keyboard and Mouse Controls

| Control | Action |
|---|---|
| **1** – **7** | Select a theme and **save it** for future sessions (briefly shows the theme name and theme list at the bottom). |
| **T** | Cycle to the next theme without changing your saved default. |
| **A** | Toggle automatic theme switching whenever you enter a new Context *(saved)*. |
| **M** | Mute or unmute sound *(saved)*. If it is muted, Flow says so briefly when it starts. |
| **Space** | Pause or resume the flight. |
| **R** | Gently bank and steer toward another dense cluster in the graph. Turn speed matches the theme's tempo (slow in *Afterglow*, brisk in *Warm Groove*). |
| **F** | Toggle full-screen mode (**Esc** exits). In full-screen mode, the mouse pointer hides automatically when idle. |
| **S** | Save a screenshot of the current frame to your Desktop. |
| **I** | Toggle technical stats (frame rate, timing, dimensions) in the top-left corner. |
| **V** | Open the [Render movie](#rendering-a-movie) dialog. |
| **Click**, **Enter** | **Click** any glowing item under the pointer—or press **Enter** for the last-clicked item (or the item currently in focus)—to open it in its default app, just like double-clicking in Akita. **In full-screen mode, opening items is disabled** so apps don't open hidden behind Flow; press **Esc** or **F** to exit full screen first. |
| **H** | Show or hide this help overlay on screen. |
| **Alt+Q**, **Alt+W** | Quit Flow. |

![The help overlay over the flight (key H)](images/beta12/flow-help.png)

When you quit, the visuals gently fade to black and the music fades out over about two seconds. Issuing a second quit command closes Flow immediately.

### What Flow Remembers

Flow remembers your chosen theme (when selected with **1**–**7**), mute state, per-context theme switching, **window position and size**, full-screen state, and all movie export settings. Everything is saved in `~/config/settings/sen/flow`; deleting that file resets Flow to its initial defaults.

*Tip:* Launching `sen_flow --theme 3` from Terminal starts Flow in that theme for a single session without changing your saved preference.

### Rendering a Movie

Press **V** to open the **Render movie** dialog and export a flight as video. Movies render offline as fast as your computer can process them—not in real time.

![The Render movie dialog](images/beta12/flow-render-movie.png)

**Movie**

- **Theme:** Choose **Auto-Cycle** (which switches to a new theme each time the flight enters a new Context—just like pressing **A** in Flow, starting with the theme currently playing) or pick any one of the seven themes. By default, it matches whichever mode is currently active in Flow.
- **Rotation:** Soft turns of the view during the flight, each with a change of direction towards another dense part of the graph, like pressing **R** in Flow. It is **Off** by default; choose **Occasionally** or **Often** to turn it on.
- **Length:** 10 seconds to 10 minutes, or **Complete tour**: the flight visits each chosen context and shows everything in it. It then brings items back, but only where that shows a relation that has not been on the screen yet (that an item belongs to a context is not counted: that is what the context's own part of the tour shows). Then the movie ends by itself. Nothing is repeated to fill time, so a small context makes a short movie. Every movie ends by fading to black.
- **Size** (854 × 480, 1280 × 720, or 1920 × 1080—limited to sizes that fit your screen), **Speed** (24, 25, or 30 fps), and **Format** (Matroska, AVI, or Ogg Theora).

**Scope** (what the movie shows)

- **Access:** Tick the [access levels](#access-levels) that the movie may show. Only **Public** is ticked each time the dialog opens, so restricted and private items (and their links) stay out unless you tick them.
- **Contexts:** The movie shows the **current context**, or the **selected contexts** that you tick in the list. A context holds what is associated with it (and the labels and topics of those items), wherever the files are kept. The default context means everything.
- **Time frame** *(review mode)*: Filter the flight to items modified within a chosen period (*Last week*, *Last month*, *Last quarter*, *Last 6 months*, or *Last year*, plus the items connected to them; *Everything* includes your whole graph). If nothing changed during that window, Flow lets you know and skips rendering.

**Output**

- **Export theme music:** Generates the matching soundtrack using Flow's synthesizer, fading out at the end of the movie, and saves it as a **WAV file** alongside the video (for example, `SEN Flow.mkv` and `SEN Flow.wav`). Haiku's media system cannot yet embed audio tracks directly into these video formats, so combine or play the two files together in your video editor or player.
- **File:** Where the movie is written. **Choose...** opens a file panel.

**Attribution / End Credits**

- **Add credits** closes the movie with credits for what it shows. After the flight they appear over the darkened picture: who shared it (the name and licence of your last [export](#exporting), if you gave them), the pictures whose licence asks to be named, the public domain pictures, and the data sources, followed by **Made with SEN**. They are added to the **Length** you chose. Left to the text (**As long as the text needs**), they take about a fifth of the movie at most and roll faster to fit, though never more than three times their normal speed, so after a short flight a long list takes a larger share; the roll slows down once only **Made with SEN** is left, and that last picture stays as long as ever. You can also choose a length for the credits yourself.
- **Duration:** **Fit to text length** (the default), or a fixed time from 10 seconds to 2 minutes.
- **Rolling credits:** The credits scroll up. Untick it to show them as still pages, one after the other.
- The credits can only be as complete as what SEN has recorded. A picture marked *license not recorded* is one to check before you publish the movie.

**Before the movie renders**

If files that the movie would show don't contain metadata, **SENricherr** says so first. It covers all the contexts that you chose for the movie, and warns that it could take some time if more than 100 files are affected. **Enrich now** looks them up (see [Files without metadata](#files-without-metadata)) and then offers **Continue**; **Ignore** renders the movie as it is; **Cancel** does not render it.

**While the movie renders**

- **Background rendering:** Recording runs in a hidden second instance of Flow so your live flight continues uninterrupted. The dialog closes and a progress bar (*"Rendering movie..."*) appears over the screen. Click the bar at any time to stop early and keep everything rendered so far. When the movie is done, Flow tells you over the flight. (With the flight closed, the dialog stays and shows the progress and the result.)
- **Closing Flow:** The movie does not depend on the Flow window. If you close it while the **Render movie** dialog is open, only the flight ends: the dialog stays, so you can still render from there, and choosing **Flow...** again brings the flight back. You can also close Flow and the rendering goes on in the background. When you open Flow again, the progress bar is back, and you can stop the movie there as before. If Flow is closed when the movie is done, a system notification tells you; click it to open the movie.

Your movie settings are saved automatically for next time.

## Access Levels

You can mark how far something in your collection is meant to travel. Items, classifications, and documents can carry an **access level** (the attribute `dcterms:accessRights`, using the terms of the EU access rights vocabulary):

| Level | Intended for | Flow | Graph | Export | Online lookups |
|---|---|---|---|---|---|
| **Public** | Everything you have not marked | Shown | Shown | Included | Allowed |
| **Restricted** | Yours, not meant to be passed on | Shown | Shown | Only if you tick **Restricted** | Only when you ask, after a question |
| **Private** | Personal matters | Only while a private context is current | Only with **Show › Private objects** | Only if you tick **Private** | Only when you ask, after a question |

> [!NOTE]
> This is a **privacy setting, not security**. It does not lock or encrypt anything: whoever can use your computer can still open the files, and programs that are not part of SEN (Terminal among them) see everything.

### Setting a Level

1. Select one or more files or folders in Akita, right-click, and choose **Add-ons › Set Access to…**.
2. Choose **Public**, **Restricted**, or **Private**. If the selected files have different levels, none is chosen beforehand.
3. For folders, tick **Apply recursively** to include everything inside them. Without it, only the folder itself is marked.
4. Click **Apply**. While a large folder is being worked through, **Cancel** becomes **Stop**.

You can also add the **Access Rights** column to an Akita window and choose the level there; for a folder, Akita asks whether its contents get the level too.

Choosing **Public** removes the mark again. From Terminal, `sen_access <file>...` opens the same window.

### New Things Take the Level

While the SEN server is running:

- While a private context is current, **every new file** is marked private, whatever made it: SEN, Akita, another program, a copy, or a download. This includes files that programs write for themselves, such as settings and caches. Folders and the templates of the **New** menu are not marked.
- A new file inside a restricted or private folder takes the folder's level.
- What SEN makes from a restricted or private file (a person, a note, a bookmark) takes over that level.

This only ever raises a level. Moving a file keeps its level, and a copy keeps the level of the original if it is copied with its attributes.

### Private Contexts

Set the level of a context's folder (in `~/config/settings/sen/contexts`) to **Private** to make the context private. While it is the current context, private files are shown, **Open related** and **Associate with** include private items, the Graph turns on **Show › Private objects**, and the flight in Flow shows private items.

### What a Level Affects

- **Akita** hides private files in folder windows, on the Desktop, and in searches. The status line says how many are hidden, and **Window › Show private files** shows them in that window. The menu item turns itself on while a private context is current. Open and Save panels and the Deskbar show everything.
- **Menus and relations:** private items and their links are left out of **Open related**, **Associate with**, relation folders, and lists of classifications. Lists of contexts always show all contexts.
- **Online lookups:** SEN does not look up a restricted or private file by itself. If you ask, by choosing **Enrich**, opening the folder of a relation that is looked up online, or clicking the map of a place, SEN asks first. Your answer counts for that request only, and several files get one question. Menus that list the items of a relation do not ask: they say that nothing was looked up. Plugins that work only on your computer, such as reading the contents of a PDF, run as usual.
- **Flow** leaves private items and their links out of the flight unless a private context is current. A [rendered movie](#rendering-a-movie) shows only the levels you tick, **public** ones by default.
- **The Graph** leaves private items and their links out unless **Show › Private objects** is on.
- **[Export](#export-and-import-as-rdf)** includes only the levels you tick. Links to an item that is left out are left out too, as are its file contents, and the summary tells you how many items were left out. Exported items keep their level when imported again.

> [!IMPORTANT]
> **Changed in Beta 12:** an export now contains **public items only** by default. Beta 11 exported everything. For a complete backup, tick **Restricted** and **Private** as well.

### Current Limitations

- **Names inside other items stay.** Leaving an item out of an export or a view does not remove its name elsewhere: a person's name stays in a paper's attributes and in the contents of files.
- **Levels on new files need the SEN server.** A file made while it is not running gets no level of its own.

## Export and Import as RDF

To back up, archive, or share a workspace—or move your research graph into external linked-data tools—choose **Context › Export...** (below **New...**) in the SEN Deskbar menu.

SEN exports in two standard RDF formats:

- **N-Quads** (`.sen.nq`): One fact per line; compact and easy to process or pack into `.gts` files with the `gts` tool.
- **JSON-LD** (`.sen.jsonld`): The standard web format, grouping each item into a clean JSON object with ontology prefixes in `@context`.

The `.sen` part of the filename identifies the file as a SEN export; switching the format automatically updates the file extension.

### Exporting

1. **Source:** Choose either the **current context** or **selected contexts**. Choosing *selected contexts* enables the checklist (click to select one, **Shift+click** for a range, **Command+click** or click a checkbox to toggle individual contexts).
2. **Scope:** Tick the [access levels](#access-levels) to include. Only **Public** is ticked to begin with.
3. **Target:** Pick the destination **File** with **Browse...**, and the **Format**.
4. **Attribution:** Under **Shared by**, give your name or that of your project or organisation (or leave it empty), and pick the **Licence** of your own work: what you wrote and how you put it together. Data and pictures from other sources keep their own terms.

The export captures every item of the ticked access levels that is associated with the chosen contexts, wherever its file is kept, with the labels and topics of those items (the default context means everything). It takes their attributes—**including annotations** such as highlights, comments, and bookmarks—and all links between them. Links pointing to items outside the exported contexts are omitted (and noted in the summary when the export finishes). That an item belongs to a context is not counted among them: contexts are not exported, and importing associates the items with the context you import into.

- **Include file contents** *(off by default to keep exports small)*: Without this checked, the export contains only SEN's metadata and connections. Check it to also bundle the actual files (PDFs, movies, images) inside a matching `.files` folder next to the export (for example, `demo.sen.nq` and `demo.sen.nq.files`—keep both together). Files are stored by their SHA-256 fingerprint so duplicates are only copied once.
- **Attributions:** Every export comes with a list of credits beside it (for example, `demo.sen.nq.attribution.md`): who to name for pictures and under which licence, and where the data came from. Pass it on with the export. The summary tells you how many pictures have no recorded licence.
- Every export also records which **ontologies** and **item types** it uses (including the package names needed to install them), along with the SEN version and export timestamp.

### Importing

Choose **Context › Import...** (below **Export...**) to read an N-Quads or JSON-LD file. SEN detects the format automatically from the file's contents rather than its filename. JSON-LD exported by other applications is also supported as long as it uses `@id`, `@type`, prefixes, and standard values (unsupported structures like JSON-LD lists are skipped and reported).

- **Import from:** Choose the file to import.
- **Into context:** Import into the **current context**, another **selected context**, or a **new context** (whose name is pre-filled from the export's title or filename).
- **Context membership:** Everything you import (other than labels and topics), including items that were already there, is associated with the context that you import into. The default context needs no association.
- **Non-destructive merging:** Items that already exist in SEN (matching internal ID) are never overwritten—only missing attributes are filled in, and their file contents remain untouched. Labels and topics with the same name as existing ones are merged into them.
- **Restoring attached files:** Documents that are not already on your system (such as a PDF) can be recreated only if the export included their contents and the `.files` folder sits alongside the export file. When available, **Restore file contents (N)** is checked by default (otherwise it is shown greyed out). Every file is verified against its SHA-256 checksum during import; any corrupted file is skipped. Restored documents are placed in the target context's Library rather than their original folder paths.
- **Missing ontology check:** Before importing, SEN compares the export's required ontologies against what you have installed. A green indicator reads **All required ontologies are installed.**; an orange warning lists any missing or outdated ontologies (for example, **2 ontologies missing: people, books**). Click **Install...** to open Terminal with `pkgman install` ready to review and confirm—once installation finishes, the import window automatically rechecks.

## The Settings Window

Choose **Settings** from the SEN Deskbar menu to adjust all SEN preferences in one place. Select a category in the tree on the left to edit its options on the right (rendered as a standard Shoji form). Click **Defaults** to restore the selected section's standard values, or **Revert** to undo unsaved changes.

![SEN > Core](images/beta5/settings-core.png)

### SEN › Core

- **SEN key:** The modifier key used for SEN actions (Command-dragging to link files, clicking the Deskbar icon, or opening the Graph in Akita). Defaults to Haiku's standard shortcut key, and can be switched to Option, Control, or Shift.
- **Use Akita instead of Tracker:** Makes Akita your default file manager starting at your next login. *(To switch immediately from Terminal, run `akita start` or `akita stop`.)*
- **Use SEN FileTypes instead of Haiku's:** Replaces Haiku's default FileTypes utility—including its entry in the Deskbar's **Preferences** menu—with SEN's enhanced version.
- **Library name:** Sets the folder name for your [Library](#the-library) (default: `Library`). Renaming this setting does not move an existing Library folder.
- **Add new objects to the current context:** Automatically links newly created files and extracted entities to whichever context is active (see [The Library](#the-library)).

### SEN › Location *(requires Basho)*

This section appears if the optional location service [Basho](https://github.com/sen-laboratories/basho) is installed. Basho is a standalone service that lets SEN and other apps look up your computer's approximate location while keeping you in control of your privacy:

- **Lookup permission:** Choose whether Basho may determine your rough location from your IP address (**Ask me**, **Allow**, or **Never**). Because IP lookup shares your network address with an external service, Basho asks before doing so by default.
- **Default precision:** Decide how much detail apps may see—exact city, a radius between 10 and 500 km, region only, or country only.
- **Per-app permissions:** The table below lists every program that has requested your location. Click a checkbox to allow or block that app, or click its precision level to grant it more or less detail than the default.

Changes take effect immediately, even for apps currently running. *(Terminal equivalents: `location config` and `location grant`.)*

### Plugins

Shared settings that apply across all plugins:

![Plugins](images/beta5/settings-plugins.png)

- **Store extracted entities as:** Choose **Files** to create a dedicated file for every person (author, actor, director) a plugin discovers, or **Attributes** to simply store their names in the file's metadata.
- **Ask when multiple matches are found:** When looking up a book, movie, or paper returns multiple possible matches, displays a picker window so you can choose the right one. Turn this off to automatically accept the top match.
- **Max. entities to extract:** Caps how many people a plugin extracts from long lists (taking the first entries), using a slider from **None** to **All** (unlimited).

### Enrich

- **Enrich automatically on demand:** When you explore spatial relations for a place that only has an address (no coordinates yet), SEN automatically looks up its coordinates via OpenStreetMap and Wikidata first, then computes the relations. Turn this off if you prefer a notification prompting you to enrich the place manually.

### Individual Plugin Settings

Below **Plugins**, categories such as **Enrich** and **Identify** list only the plugins that offer their own settings—for example:

- **Paperboy:** Your email address and optional OpenAlex API key (for faster, friendlier API access), which scholarly sources to query, and whether and how to automatically rename enriched paper PDFs. (If the OpenAlex sign-up page says you look like a bot, create the key with another browser or device and paste it here.)
- **Akari:** Your TMDB API key and preferred language for movie descriptions.

API keys are masked as dots, and if a plugin rejects an invalid setting it explains why. Clicking any category heading automatically selects the first item beneath it.

## The Library

When SEN or a plugin creates supporting items—such as a paper's authors, a movie's cast, or a new label—it **does not clutter the folder where your original file lives**. Instead, those items are organized neatly in your **Library**:

- The default context's Library lives at **`~/Library`** (customizable in **SEN › Core**). Every other context has its own Library at **`~/Library/<context name>`** (or a custom folder specified in the context folder's `SEN:libraryPath` attribute).
- Inside each Library, items are sorted into plural folders by type: **People**, **Books**, **Movies**, and so on. A new context starts with folders for every installed entity type (and an empty Library initializes them the first time you open its menu). If you delete a folder you don't need, it stays gone until an item of that type is created.
- **No duplicate people:** If a person already exists (matched by name and identifier—whether in the Library or beside a file from an older SEN version), SEN updates the existing entry in place rather than creating a duplicate.
- *Terminal helper:* `sen --library person` prints the Library folder path for a given type (add `--create` to create it, or `--context <name>` for a specific context).

### Adding and Moving Items Between Contexts

- **Add to Library:** Select a person, book, or other entity (this also works inside a relation window, such as a paper's **Authorship** folder) and choose **Add to Library** from the context menu.
  - Clicking **Add to Library** itself adds the item to your **current context**.
  - Its submenu lists all contexts (with the active one in **bold**), letting you add the item to a specific context without touching copies in other Libraries.
  - Contexts that already include the item (or all selected items) are greyed out. The default context encompasses all files and always remains available.
  - The item and its attributes are copied into the matching type folder of that Library; if it (or another file with the same name) is already there, SEN leaves it untouched and lets you know.
- **Move to context:** Located just below **Add to Library**, this reassigns an entity exclusively to another context without making a copy.
  - The entity is linked to the chosen context and **unlinked from all other contexts**.
  - If the file lives inside any Library, it is moved into the target context's Library folder for its type. Files stored outside a Library stay where they are—only their context membership changes.
  - Labels, topics, and other classifications remain untouched. Contexts that already contain the entity are greyed out, and the default context is not listed. If a file with the same name already exists in the destination folder, SEN leaves it alone and notifies you.
  - This is handy for tidying up items created in the wrong context or populating a brand-new context.

### Automatic Context Membership

By default, **Add new objects to the current context**: anything you create while a context is active—a new file, a relation, or people extracted by a plugin—is automatically associated with that context, just as if it were a [sticky classification](#sticky-classifications). Choosing **Open related...** on the context reveals everything belonging to it.

You can turn this off in **Settings › SEN › Core**, after which only classifications you explicitly mark as sticky are applied automatically. (The default context represents all files and is never explicitly attached.)

## Open and Open With

In Akita's context menu and File menu, **Open** and **Open with...** share a single slot:

- **Open** launches the selected files in their preferred application.
- Hold **Shift** when opening the menu—or press **Shift** while the menu is already open—and the item switches to **Open with...**. Clicking it lets you pick an application (with the option to make it the new default), and its submenu lists compatible apps. *(**Enrich** uses the same Shift trick, switching to **Enrich (Overwrite)**.)*
- Keyboard shortcuts remain unchanged: **Command+O** for Open, **Command+Control+O** for Open with.

### Which Application Opens a Type

When you install a new ontology or plugin, Haiku can occasionally assign the **plugin itself** as the default app for a file type—meaning double-clicking such a file would silently trigger a background plugin instead of opening a viewer. Whenever SEN detects this, it automatically opens the **Preferred applications** dialog listing the affected types.

Click the middle column (or press **Space**) to choose the app you want—such as **Shoji**—or pick *(automatic)* to let the system decide. Click **Apply** to save your choices, or **Keep current** to leave settings untouched. This dialog only appears when there is actually something to decide.

## Enriching a File

Right-click a file in Akita and choose **Enrich** to look up rich metadata and connections automatically. *(Hold **Shift** for **Enrich (Overwrite)**, which replaces existing metadata rather than only filling in blanks.)* Depending on the file type, SEN calls the matching plugin:

- **Scientific paper PDFs (Paperboy):** Queries OpenAlex, arXiv, Semantic Scholar, and DBLP to fill in bibliographic details and create **Person** entries for the authors.
- **Books (BERT):** Queries OpenLibrary for book metadata, downloads the cover as a thumbnail, creates **Person** entries for the authors, and turns book subjects into **Topics** in your current context.
- **Movies (Akari):** Queries The Movie Database (TMDB) for title, release year, runtime, genres, external links, and poster thumbnail. Creates **Person** entries for the director, crew, and cast—each linked via a **Contribution** relation noting their role, character, and credit order. Movie genres can also become **Topics** (enabled via **Create topics for genres** in Akari's settings), seamlessly shared with books and papers on the same subjects.
  - *Setup:* Akari requires a free **TMDB key**. Register at [themoviedb.org](https://www.themoviedb.org), copy your *API Key* (or *API Read Access Token*) from *Settings › API*, and paste it into **Settings › Plugins › Enrich › SEN Akari**.
- **Places and locations (Spaces):** Queries OpenStreetMap and Wikidata for names, categories, coordinates, addresses, links, and photos (see [Places and Spatial Relations](#places-and-spatial-relations)).

### Refreshing Enriched Metadata

Re-running **Enrich** manually cleanly refreshes the links that plugin previously created: SEN removes the plugin's earlier relations (tracked via their **Provenance**) from both sides and recreates them from the latest lookup. Outdated or renamed links don't pile up alongside new ones, and nothing gets duplicated. Any relations you added yourself—or that another app created—are never touched. If the lookup finds nothing or the online service is unreachable, your previous links are safely restored. *(This refresh applies when you trigger enrichment yourself, not during automatic background lookups. For papers, Paperboy similarly refreshes the linked Reference's authors, institutions, and topics while keeping links to other versions of the work.)*

### Files without metadata

A file that no plugin has described yet shows up in the [graph](#the-graph) with little more than its name. Choose **SENricherr** from the SEN menu in the Deskbar to find such files in the current context: its window says how many files don't contain metadata. **Enrich now** looks them all up, one kind of file after the other, and shows the progress with the icon of the plugin at work; **Stop** ends it after what the plugin is working on. A line below the progress bar counts the files that were enriched, those that were skipped (no plugin for them) and those that could not be enriched (nothing was found).

From the Deskbar this covers the current context only, as **Enrich** does elsewhere. To enrich another context, make it current first.

What is found (authors, places, topics) goes into the context of the file that it was found for: from the Deskbar the current context, before a movie the chosen contexts that the file is in. A new item that belongs to several contexts is kept in your main Library (`~/Library`) and is part of all of them.

This runs on its own: no questions are asked (the best match is taken), no notifications appear, and nothing that a file already says is overwritten. Looking files up means that the plugins may send titles, names, or places to online services, just like **Enrich** does.

A file counts as described when a plugin has saved metadata for it (SEN notes this in the attribute `pav:importedBy`). Files that you imported or filled in yourself are listed once, until a plugin has looked at them.

### Progress, Choices, and Results

While a plugin is working, a notification shows its progress (*Enriching movie*, *Enriching book*, *Enriching paper*), then updates with a summary of what was found (or why nothing matched).

![Akari: the notification at the start and at the end](images/beta5/akari-notify-start.png) ![](images/beta5/akari-notify-done.png)

![Choosing the movie](images/beta5/akari-chooser.png)

- If several matches come back, a chooser window lets you pick the right one (unless you disabled this in Settings). Clicking **Cancel** leaves the file untouched.
- Your file keeps its standard Haiku file type; SEN adds a **semantic type** (such as *Movie* or *Scientific paper*) so Shoji and Akita's **Attributes** menu display tailored fields.
- Extracted people are saved according to your **Plugins** settings and placed in the [Library](#the-library). Multi-value fields such as genres, countries, and links are stored as comma-separated lists so Shoji displays each entry on its own line.

![Contributions of a movie: role, character, place in the credits, provenance](images/beta5/akari-contributions.png)

- If someone held multiple roles on a movie (for instance, both director and producer), they appear once per role, labeled clearly: *Ang Lee (Director)*, *Ang Lee (Producer)*.
- Every relation has a **Provenance** column showing which plugin or tool created it. Where a relation was taken from a source on the web (OpenStreetMap, Wikidata), the column **Origin** names it.
- If a linked file is later deleted outside SEN, its entry remains visible with Haiku's broken-link icon and appears disabled in **Open related...** menus (showing *Missing file* or its last known name).

## Retracted, Corrected, and Replaced Papers

Scientific papers are sometimes corrected, replaced, or retracted long after you download them. Whenever Paperboy enriches a paper, it checks **Crossref**—which incorporates **Retraction Watch** data—for post-publication notices (**Check for retractions and corrections** in Paperboy's settings, on by default). If anything is found, the notification highlights it first: *This work was retracted*, *was corrected*, *has a newer version*, or *has an expression of concern*.

- **Searchable status:** The paper and its linked **Reference** receive a **Status** attribute (`retracted`, `expression of concern`, `superseded`, or `corrected`), which you can show as a column or search for in Akita.
- **Linked notices:** The publisher's notice is created as its own Reference and connected to the paper via a **Retraction** (*retracts* / *retracted by*), **Revision** (*updates* / *updated by*, carrying the publisher's description), or **Supersession** (*supersedes* / *superseded by*) relation. Use **Open related...** on either item to jump straight to the other.
- **Clear visual cues, clean titles:** Any retracted work displays as **`<Title> (retracted)`** in its Reference filename, menus, and relation folders—while keeping its underlying title attribute clean. Retraction notices themselves are named after the work without repeating the publisher's `"Retraction:"` prefix, since the relation already makes that clear.
- **Visual stamp in Shoji:** Shoji places a prominent **Retracted** stamp across the preview image of any retracted work.
- **Retracted citations:** When viewing a paper's citations, any cited paper that has been retracted is also flagged as *(retracted)* (checked via OpenAlex).

![A retracted work in Shoji](images/beta11/shoji-retracted-paper.png)

Statuses are checked whenever you enrich a paper—simply enrich a paper again anytime you want a fresh check.

## What a Work Is Based On

Films are often adapted from novels, plays, or other works. The **Adaptation** relation (*based on* / *adapted as*) connects them, powered by the optional **Creative work** ontology and the **Hashi** plugin, which queries [Wikidata](https://www.wikidata.org).

Right-click a movie or book and choose **Open related... › Adaptation**. Rather than guessing from titles, Hashi follows the work's verified external links (*Same As*), which Akari adds for movies and BERT adds for books—so **enrich the file first**. The menu lists every adaptation or source work Wikidata knows about, including works you don't have in your collection yet.

![Open related > Adaptation at a film](images/beta11/akita-open-related-adaptation.png)

Clicking an entry—or opening the **Adaptation** relation folder—creates a corresponding Book or Movie in your [Library](#the-library) with its title, publication year, and external IDs (run **Enrich** on it anytime to fill in the rest). Works already in your collection are linked directly without duplication, and the original work immediately shows your adaptations under *adapted as*. If you permanently delete a generated work (by emptying the Trash), Hashi will offer it again next time you look. Plays, radio plays, operas, and video games each have their own dedicated item types.

## Places and Spatial Relations

The **SEN Spatial** ontology introduces two location-aware types, both available under **New › Spatial** in Akita:

- A **Place** represents somewhere with a name and identity (such as *Karlskirche*, *Vienna*, or *Café Central*).
- A **Location** represents a spot on the map without necessarily being a named place (such as where a photo was taken or a meeting point).

Both store a name, category, coordinates, bounding box, address, web links, and an image.

![New › Spatial › Location, Place](images/beta6/new-spatial-file.png)

### Looking a Place Up (Spaces)

Create a Place or Location, give it a name (as its title or filename)—plus a city, region, or country if you know it—and choose **Enrich**. The **Spaces** plugin queries [OpenStreetMap](https://www.openstreetmap.org) (Nominatim) and Wikidata to fill in alternate names, category, coordinates, map outline and bounding box, address, links (OpenStreetMap, Wikidata, Wikipedia), and a credited **picture** (such as a photo or coat of arms, complete with its license).

If multiple places match, a picker window lists the best matches first, showing each place's category, transit line or operator (so you can tell a subway station apart from a main railway station of the same name), and distance if your file already has coordinates.

![Which place is yours?](images/beta6/enrich-location.png)

- **Narrowing your search:** If you fill in a city, region, or country, Spaces restricts the search to that country—so looking up *Westbahnhof* in *Wien* won't suggest the one in Budapest. Without location hints, searches are worldwide and the top result may be in another country.
- **Privacy:** Coordinates you enter manually are used only to rank results locally and are **never sent** to external servers. GPS coordinates embedded in another file (such as a photo) are sent only if you explicitly enable **Use GPS location for lookup** in Spaces' settings.
- **Polite, key-free access:** No API key is needed. Spaces limits requests to at most once per second, caches answers for a week, and identifies itself cleanly as requested by the services. Map data is © OpenStreetMap contributors (ODbL), descriptions come from Wikidata (CC0), and images come from Wikimedia Commons under their respective licenses.

### Places in Shoji, With a Map

Opening a Place or Location in **Shoji** displays its details alongside an interactive **map** pinned to the place and zoomed to fit its boundaries.

Right-click the map to switch between four free public map styles—no API key required, with map credits shown on screen: **OpenTopoMap** (terrain relief), **OpenStreetMap** (standard), **Humanitarian** (warm, high-clarity), and **CyclOSM** (cycling). Choosing the first menu item resets to your default style, which you can change globally in **Settings › Plugins › Navigate › SEN Spatial Navigator › Map style**. If a tile server doesn't respond, SEN automatically falls back to the standard OpenStreetMap view.

![A place in Shoji with the map and the menu of styles](images/beta6/shoji-place-westbahnhof.png)

![A place with a picture (Karlskirche)](images/beta6/place-karlskirche-shoji.png)

### Spatial Relations

Right-click any place and open **Open related... › Spatial** to explore how it relates geographically to other places:

![Open related › Spatial](images/beta6/open-related-spatial.png)

- **Containment and boundaries** (**Within** / **Contains**, **Covered by** / **Covers**, **Touch**, **Overlap**, and **Equal**): Computed on the fly from the geographic outlines of places in your collection—so they are always accurate, even right after you refine a boundary. **Within** also follows Wikidata's *"located in"* hierarchy (for example, *Stephansdom* → *Innere Stadt* → *Vienna* → *Austria*) and adds any missing places along that chain to your Library, ready to enrich. Each relation includes a plain-English **Kind** description (and an internal RCC-8 code) plus its **Provenance** showing whether SEN calculated it locally or pulled it from Wikidata.
- **Nearby:** Lists named places OpenStreetMap knows around that spot—cafés, sights, transit stops, shops, parks—along with each place's category and **distance in meters**, sorted nearest-first with notable landmarks prioritized ahead of shops. Closed, abandoned, or planned places are filtered out. Every result is created as a Place in your Library, and the first dozen with Wikidata entries are enriched automatically in the background (with images). Because this queries OpenStreetMap's **Overpass API**, it can take up to 30 seconds when servers are busy: the menu opens immediately with *Fetching relations…* and a spinner, filling in as soon as results arrive. You can configure the mirror server (or use your own), search radius, result cap, and cache duration in the spatial navigator's settings.
- **Located near:** A stored relation that Spaces automatically creates to record where a Location or geotagged photo sits.

![The settings of the spatial navigator](images/beta6/geo-settings.png)

![Nearby places of a place](images/beta6/nearby-places.png)

### Folders of Spatial Relations

Click the **Open related › Spatial** menu heading itself to open a window containing a **folder for each spatial relation** (*Covered By*, *Equal*, *Nearby*, and so on), marked with a globe-in-folder icon. These folders start empty and populate only **when you open them** (refreshing automatically if you reopen them more than five minutes later), so SEN never runs online lookups you didn't ask for. The same on-demand folders appear inside **All relations**.

![The spatial relations of a place](images/beta6/spatial-relations-folder.png)

To **keep** a spatial relation folder for quick access, simply drag it to your Home folder or Desktop like any regular folder. The copy remembers where it came from and **refreshes automatically whenever you open it**, while letting you sort, copy, or drag out its files just like any other folder.

![A kept folder of what is nearby](images/beta6/kept-nearby-folder.png)

## Calendar Files and Events

Drop in a calendar invite or exported calendar file (`.ics` or older `.vcs` files from Google Calendar, Outlook, Apple Calendar, Thunderbird, and others), select it in Akita, and choose **Enrich**. Everything runs **completely offline**—nothing is sent over the network.

- SEN marks the file as an **Event** and writes its start/end times, location, organizer, status, and video-call link (recognizing Zoom, Google Meet, Microsoft Teams, Webex, Jitsi, GoToMeeting, Whereby, and Skype) into searchable attributes you can display as columns and sort by.
- Times are stored independently of your time zone and automatically displayed in whatever time zone your computer is set to.
- By default, the file is **renamed with its date, time, and title**—for example, `2026-11-12_0930_Planning.ics`. You can customize the format in the calendar extractor's **Name pattern** setting using `{date}`, `{time}`, `{year}`, `{month}`, `{day}`, `{hour}`, `{minute}`, and `{title}` (default: `{date}_{time}_{title}`).
- The event's formatted description and links are saved beside it as a clean **Markdown file** (`2026-11-12_0930_Planning.md`).
- If a file contains **multiple events** (such as a full calendar export), SEN treats it as a **Calendar**, recording its name, event count, and overall date span.

### Exploring Event Relations

Open **Open related... › Temporal** on an event or calendar to explore its connections:

- **Attendee:** Lists everyone invited, along with each person's role (*organizer*, *required*, *optional*, *resource*) and RSVP response (*accepted*, *declined*, *tentative*, *needs action*). Because responses belong to the event link rather than the person, the same contact can accept one meeting and decline another. Each attendee becomes a **Person** in your Library (matched by email address so duplicates aren't created). Your own entry is marked *you* once you configure **Myself** in settings.
- **Takes place at:** Links to the event's venue as a **Place** in your Library (including coordinates if the invite provided them, ready for Spaces to enrich).
- **Series:** For repeating events, shows the occurrence immediately **before** and **after** this one—respecting exceptions and rescheduled dates. On the main repeating event itself, *next* and *previous* are anchored to **today**, just like in a traditional calendar app (for example, showing the next upcoming birthday and the last one).
- **Description:** Opens the event's companion Markdown description.
- **Events** *(on a Calendar)*: Lists every event inside the calendar file in chronological order, much like an outline of a document. Opening an event in **Shoji** displays all of its details clearly—including a plain-English recurrence summary, attendees with roles and responses, status, and clickable web and meeting links.

The entries inside a calendar's **Events** folder are lightweight views into the calendar file. To **save an event as its own standalone file**, select one or more entries and choose **Add to Library**—SEN extracts each one into its own `.ics` file in your Library's `Events` folder, named and enriched just like an individual invite (running it again simply finds the existing file). You can also **drag events out** of the folder (or use **Copy to**) to save them as standalone event files in any folder you choose. Even before saving them out, you can use **Open related...** on any entry to inspect its surrounding events and links.

Like spatial folders, these relation folders are generated on demand when you open them, so you can peek inside or drag them somewhere to keep.

In **Settings › Plugins** (under **Enrich**, **Identify**, or **Navigate** › **SEN Calendar Extractor**), you can disable automatic file renaming or Markdown descriptions and set **Myself**—either by typing `Name <email>` or picking yourself from people already in SEN.

### How an Event Repeats, and What the File Says

The **Repeats** field lets you choose common schedules (*every day*, *every weekday*, *every week*, *every month*, *every year*) or type simple natural phrases like *every 2 weeks*. **Your current attributes always take priority:** the **Series** and **Takes place at** relations follow the event's current start, end, location, and recurrence attributes—even if you edited them to differ from the original `.ics` file (which SEN never modifies). Events you create manually from scratch support repeating series too.

Behind the readable **Repeats** text sits a hidden machine-readable rule (`SEN:recurrence`, such as `FREQ=WEEKLY;INTERVAL=2`) that can express complex patterns like *"every Monday and Wednesday"*.

- Whenever you pick a preset or type a simple phrase in Shoji or Akita, SEN updates the underlying rule automatically. If you type an informal phrase SEN can't parse (like *"every second Friday after payday"*), your wording is preserved without overwriting the rule.
- Pick **Custom…** at the bottom of the **Repeats** menu to open a dedicated recurrence dialog where you can choose the interval, specific weekdays, and an end condition (never, after *N* occurrences, or on a specific date), with a live plain-English preview. Click **OK** to save both the readable text and rule, or **Doesn't repeat** to clear them.
- Clearing the **Repeats** field stops the event from repeating, even if the original `.ics` file contained a recurrence rule. *(Note for script authors: if a script updates one attribute, update both or clear the readable text—when readable text conflicts with the hidden rule, the readable text wins.)*

### Event Types

Every event has an **Event Type** field (`SEN:eventType`) mapped to Wikidata concepts. Built-in types cover everyday gatherings (*Meeting, Conference, Telephone call, Video conference, Party, Birthday, Anniversary, Wedding anniversary, Jubilee, Death anniversary, Wedding, Funeral, Graduation, Baptism, Dinner party, Housewarming, Farewell party, Baby shower, Ceremony*) as well as calendar days (**Holiday, Public holiday, National day, Religious holiday, Festival, Observance**). You can also type any custom category you like.

Both Shoji and Akita's list view provide an **auto-filtering dropdown** as you type: it prioritizes types that **start** with your text, falling back to types that **contain** it anywhere, with matching letters highlighted in **bold**. Navigate with the arrow keys, press **Enter** to accept, **Escape** to dismiss, or click the small arrow on the right to view the full list even when the field is empty.

### Days and Times in Shoji

**Start** and **End** fields on events (and any other dated items) pair a locale-aware **date field**—type a date directly or click its arrow button for a pop-up calendar—with a **time field**. Check **All day** to omit the time (dimming the time field). While you type, edits stay pending until you press **Enter**, move to another field, pick a date from the calendar, or toggle **All day**; press **Escape** to revert. Across every field in Shoji, **Enter** confirms your edit and **Escape** cancels it.

**An event can never end before it starts.** Entering an end time earlier than the start snaps the end to match the start; moving the start time past the end automatically shifts the end forward to preserve the event's duration.

**Approximate and historical dates:** When an exact date isn't known—such as *"around May 1994"*, *"uncertain 1994"*, or *"sometime in the 2020s"*—SEN supports the **Extended Date/Time Format (EDTF)**: `1994-05~` (approximate), `1994?` (uncertain), or `202X` (unspecified year in the 2020s). SEN stores the earliest possible moment for a start date (and latest for an end date) so sorting and searching keep working, while preserving your exact EDTF text (`SEN:startDateEdtf`, `SEN:endDateEdtf`). Events that already use an approximate date let you edit the EDTF text directly; the standard date and time pickers handle exact timestamps.

### Temporal Relations: Before, Meets, Overlaps

Opening **Open related... › Temporal** on an event shows how it lines up in time with your other events—and with any other file that has a start date (such as a photo or document). These relationships (based on Allen's interval algebra) are calculated on the fly, so they update immediately whenever you adjust a date:

- **Between** *(items before and after)*, **Meets** *(one ends right as another begins—including consecutive days)*, **Overlaps**, **During** *(and contains)*, and **Equals**. Each file inside the folder shows its relationship *from the perspective of the event you opened*.
- Approximate (EDTF) dates are evaluated across their widest possible span so SEN never claims a precise ordering that the uncertain dates don't support.
- Whole **Calendars** are excluded, since their time span simply wraps their individual events.

<!-- screenshot to add: images/beta8/temporal-relations.png (Open related, group Temporal, at an event) -->
<!-- screenshot to add: images/beta8/shoji-event.png (an event in Shoji: Event Type list, Start/End controls) -->
<!-- screenshot to add: images/beta8/akita-edit-cell.png (the outlined cell and the list of event types in the list view) -->

## Journal

SEN includes a built-in journal stored as plain **Markdown** files (`text/markdown`, semantic type **Journal Entry**), so your notes stay portable and readable in any text editor while participating fully in your knowledge graph. Entries are saved in the `Journal` folder of your current context's [Library](#the-library) (for example, `~/Library/<Context>/Journal`). The journal is powered by the **SEN Notes** plugin (`sen_plugin_notes_enricher`) and the journal ontology (`sen_ontology_journal`).

### Opening an Entry

- Right-click the SEN icon in the Deskbar and choose **Journal** to open today's entry—if none exists yet, SEN creates one automatically from the active template.
- Open the **Journal** submenu to choose from any of your enabled templates; the template that **Journal** would currently select is shown in **bold** (none is bolded when the active rule depends on your location). Each template keeps its own separate entry per day, so a morning plan, a daytime log, and an evening reflection can all coexist cleanly.
- Double-clicking a journal entry opens it in **Shoji** (while **Open with...** still offers any of your text editors).

![The Journal submenu in the SEN menu of the Deskbar](images/beta12/deskbar-journal.png)

### Writing and Editing in Shoji

Opening a journal entry in Shoji displays its **Title**, **Date** (with a day picker—both past and future dates are allowed), **Kind**, **Tags**, and the Markdown text area itself.

- **Four entry kinds:** **log**, **reflection**, **plan**, and **spark** (for creative thoughts, hypotheses, or emerging connections).
- **Switching kinds safely:** Changing an entry's kind offers to apply a template for the new kind (letting you choose if several templates share that kind) while **preserving everything you have already written**.
- **Front matter panel:** When enabled in settings, a collapsible **Meta** block appears above the text area showing the file's YAML front matter.
- **Quick access to settings:** Click **Settings...** directly inside the journal window—or open **Settings › SEN › Journal** (also under **Plugins › Enrich › SEN Notes (journal)**)—to configure templates, rules, and styling.
- **Safe alongside external editors:** If another editor modifies the file on disk while you have it open in Shoji, Shoji detects the change and prompts you rather than silently overwriting your edits.

![A journal entry in Shoji](images/beta12/shoji-journal-entry.png)

### Tags, Labels, and Front Matter

- **Tags become Labels:** Add tags in Shoji's **Tags** list (double-click to add or edit an entry, **Delete** to remove one—or enter comma-separated tags in YAML front matter or Akita's attribute column). Whenever you change tags in Shoji—or run **Enrich** on the file—each tag is automatically linked as a **Label** in your current context. Removing a tag unlinks its label, while labels you attached manually and the entry's context stay untouched.
- **Non-destructive front matter:** If a Markdown file contains YAML front matter (`date`, `kind`, `title`, `tags`, or `keywords`), SEN uses it **only to fill attributes that are still empty**. Once an attribute is set, it takes precedence, and SEN never rewrites the body text of your file behind your back.

### Templates

Four ready-to-use templates are included out of the box: **Log productivity** (*log*), **Plan day** (*plan*), **Reflection evening** (*reflection*), and **Creative thought** (*spark*).

- **Managing templates:** In Journal settings, each template appears with a checkbox (checked templates appear in the Deskbar's **Journal** submenu), a description of the selected template below the list, and a **Default template** chooser. Drag rows to reorder them—when SEN needs a template for a given kind, it prefers the highest checked template of that kind.
- **Editing and adding your own:** Click any template's name to create an editable personal copy in `~/config/settings/sen/notes/templates` and open it; your copy automatically overrides the built-in template of the same name. Click **Browse...** to open that folder—any additional `.md` files you drop there appear in the list automatically.
- **Placeholders:** Templates support Obsidian-style placeholders that expand when a new entry is created: `{{longdate}}` (full localized date), `{{date}}`, `{{date:D MMMM YYYY}}` (custom date format), `{{time}}`, `{{title}}`, `{{kind}}`, `{{weekday}}`, `{{context}}`, and `{{template}}`.

### Automatic Rules: Choosing the Right Template

Clicking **Journal** itself opens the **Default template**—unless a rule matches first. Journal settings include a compact **Rules** table (**+** and **−** to add or remove rows) where each row reads as *use this template at this time, in this context, at this place* (any condition can be left open as *Any time*, *Any context*, or *Anywhere*).

Rules only decide **which template gets picked** when you open the journal—they never file or link entries elsewhere (entries are always saved in your current context's Journal), and switching contexts or traveling never creates entries automatically.

- **Time:** *Morning* (5:00–11:00), *Daytime* (11:00–17:00), *Evening* (17:00–23:00), *Night* (23:00–5:00), or *Any time*.
- **Context:** Matches only while that context is active (or *Any context*).
- **Place** *(requires Basho)*: Matches only while you are in that city or country, as reported by the optional [Basho](https://github.com/sen-laboratories/basho) location service (or *Anywhere*). New installations of the journal bring Basho along; without it, the settings don't offer this column.

Rules are checked from top to bottom—drag rows to set priority. The first matching rule wins; otherwise SEN falls back to the **Default template**. By default, SEN starts with *Plan day* in the morning, *Log productivity* during the daytime, *Reflection evening* in the evening, and *Creative thought* otherwise.

### Titles and File Names

Each template has its own **Title pattern** and **File name pattern** in settings, so the filename does not have to match the entry's title. Defaults are `Log {{date}}`, `Plan {{date}}`, `Reflection {{date}}`, and `Thought {{date}}` (for example, `Reflection 2026-12-18.md` with the title *Reflection 2026-12-18*). File name patterns must include `{{date}}`. Clearing either field restores its default.

### Visual Style

Each template can have its own look—**font**, **size**, and **background color**—stored cleanly in the template's front matter under **Template style**. Only the writing area is styled, never the front matter.

- **Live preview:** Click **Preview** to open a read-only sample that updates as you switch templates or adjust settings.
- **Apply to all:** Copies the selected template's look to every template, asking for confirmation before replacing any custom styling you already chose yourself.
- **Fonts:** Installing the optional `journal_fonts` package adds a curated set of free writing fonts, listed first in the menu. Any font not installed on your system is automatically omitted.
- **Front matter display:** Controls whether the **Meta** panel in Shoji starts hidden (**Hide**, the default), **Collapsed**, or **Open**.

![The journal settings: templates, style and rules](images/beta12/journal-settings.png)

*Terminal shortcuts:* You can also open, create, or sync journal entries from the command line:

```sh
SenNotes --today [--kind plan | --template plan-day.md] [--no-open]
SenNotes --date 2026-12-24 --kind plan
SenNotes --sync note.md
```

## Editing an Attribute in the List

In Akita's list view, editing metadata feels like working in a spreadsheet—you can click **anywhere inside an editable cell**, even if it is currently empty:

- A single click selects the row and **outlines the cell** with a dotted grey border; after a brief pause, the cell becomes editable. (A quick double-click still opens the file as usual.)
- Press **Enter** to save, **Escape** to cancel, or click directly into another cell to save and start editing the next one.
- The **Name** column keeps its familiar file-manager behavior: clicking the empty space past the filename starts a drag-selection box, a first click on the name selects it, and a second click renames it. **Shift+click** and **Command+click** always select rows without starting an edit.

### Finding by Time

In the **Find...** window (*by attribute*), date and time fields offer **before**, **after**, and **is**, complete with the same pop-up calendar arrow:

- **is** matches anything within the granularity you enter—a full day, a month (`2026-11`), a year (`1994`), or a specific minute.
- **after `2026-11-12`** starts from November 13 onward.
- Date searches and sorting work accurately across all eras, including historical dates before 1902 and future dates beyond 2037.

### The Right Control for the Kind of Attribute

Inline editing adapts automatically to each attribute's type (as defined by its ontology or FileTypes):

- **Yes/No fields** appear as inline **checkboxes**. Click once to toggle (the cell outlines first, and a quick double-click still opens the file). Checkboxes are greyed out for read-only attributes or files on read-only drives.
- **Date and time fields** include a small **arrow** at the right edge of the cell that opens a pop-up **calendar** (with month/year navigation, plus hour, minute, and **All day** controls for timestamps). Choosing a day finishes the edit immediately. You can also type dates directly—such as `2026-11-12 09:30`, `2026-11-12`, approximate EDTF dates like `1994-05~`, or natural phrasing like `12 Nov 2026 9:30`. Invalid entries are safely rejected, and clearing the field removes the attribute. *(Read-only drives omit the calendar arrow.)*
- Just as in Shoji, an event's **end** can never precede its **start**, approximate dates display exactly as you entered them, and dates sort accurately before 1902 and after 2037.

## Updating Akita

Akita monitors its own installed package in the background. Whenever `pkgman update` installs a newer version of Akita, a small prompt offers **Later** or **Restart**—choosing **Restart** launches the updated Akita and restores your open windows right where you left them.

## Shoji, the Form for a File

Shoji opens any tracked file—a paper, person, movie, place, or event—as a structured, easy-to-read form. Launch it from the SEN Deskbar menu or via **Open with... › Shoji**, or make it your default viewer for additional types in Shoji's settings.

![A movie in Shoji](images/beta5/shoji-movie.png)

A few helpful details:

- **Durations** are displayed and entered as `hh:mm:ss` (and stored cleanly in standard ISO 8601 format, such as `PT2H16M`); **dates** provide a built-in date picker.
- **Lists** (such as genres, groups, or web links) appear stacked one entry per line: double-click to edit or add an entry, and press **Delete** to remove one.
- **Read-only fields** are subtly greyed out while keeping their labels easy to read.
- **Click any preview image** to view a larger version (it closes automatically when you close the Shoji window).

## Relating Files With Command+Drag

To connect any two files manually, hold the **Command** key (Apple key on a Mac keyboard, Alt on a PC keyboard—customizable in **Settings › SEN › Core**), drag one file onto another file or folder, and release. Instead of moving or copying anything, a menu pops up at the pointer listing every valid relation between them. Pick one to create the link (typically in both directions), or press **Esc** / click outside to cancel. Your files stay right where they are.

- **Adding a custom label:** Hold **Shift** when you drop the files (you can release Shift once the menu opens) or while picking the relation from the menu. A small prompt asks for an optional label—clicking **Cancel** or pressing **Esc** cancels creating the relation. The reverse direction keeps its own default label if the relation defines one.
- **Linking multiple files at once:** Drag a group of selected files onto a target file to link all of them at once. If the file you drop onto is itself part of a multi-file selection, SEN creates the relation between every dragged file and every selected target.
- **Smart suggestions:** The menu only shows relations that make sense for the types of files on both sides—for example, linking a label (classification) to a file offers an association, while linking two files offers the relations valid between them.
- Files in the Trash and the Desktop folder itself cannot be linked, and dropping files onto themselves does nothing.
- If any links fail to create (for instance, because a relation is read-only), SEN reports how many failed and why.

## Deleting Files That Have Relations

Deleting linked files behaves safely and predictably—just like deleting ordinary files, with the Trash as your safety net:

- **Moving to the Trash preserves everything:** Akita doesn't interrupt you with warnings. The file's relations stay attached to it so restoring it brings every link back. While a file sits in the Trash, however, SEN treats it as gone: it disappears from **Open related...** menus, the Graph, contexts, and link targets.
- **Emptying the Trash cleans up cleanly:** When you empty the Trash (or delete a file permanently), SEN removes its relations from **both sides** so no other file is left pointing to something that no longer exists. This includes incoming links stored on other files—for example, deleting an institution removes everyone's affiliation with it, and deleting a label, topic, or context unassigns it from every file that had it.
- **Permanent deletion warns you first:** If you bypass the Trash (**Shift+Delete**, or deleting from a drive without a Trash) on a file that still has links or references (such as *"This Context is referenced by 12 files."*), Akita confirms before deleting because the links cannot be undone. Click **Show in Tracker** in that alert to inspect the file's relations first.
- Ontology relations are read-only and remain intact. If a file is deleted outside SEN (such as from Terminal, or while SEN isn't running), stale references remain until you run **Check & Repair**.
- **The Default context cannot be deleted:** Because it represents your entire collection, Akita prevents deleting, trashing, renaming, or moving the Default context (or the parent contexts folder). If the folder is removed externally, the SEN server recreates it automatically.

## Associating Files With Labels and Topics

Right-click a file in Akita, choose **Associate with...** and then the kind (**Label**, **Topic**, **Collection**, and so on). The list starts with the entries of the **current context**, followed after a line by those of all other contexts. Where two of them have the same name, the one from another context says which it comes from. Where either part has more than 30 entries, the rest is in **More...**, a submenu at its end. **New...** at the top creates the entry in the current context.

## Sticky Classifications

Marking a classification (such as a label, topic, collection, or context) as **sticky** automatically applies it to everything you create while it is active—new files, newly created linked files, and new relations—making it effortless to group everything from a research session or project without tagging each item by hand.

- In the SEN Deskbar menu, **Shift+click** any label, topic, collection, or context to toggle it sticky. Sticky entries appear in **bold**.
- **Shift+click** again to turn it off. A normal click still opens the list of files with that classification.
- Only one **context** can be sticky at a time: switching to another context clears the previous sticky context, and Shift+clicking a context makes it both active and sticky. The Default context cannot be sticky.
- Click the **Context** heading itself to open the contexts folder. By default, your active context already behaves as sticky (see [The Library](#the-library)).

## New Objects From the Ontologies

Whenever you install an ontology, its entity types (*Book*, *Person*, *Place*, and so on) are automatically added to Akita's **New** menu (via *Tracker New Templates*, organized into one submenu per ontology). This lets you create a blank item of any installed type right away. Any template you edit or delete yourself is left untouched, and uninstalling an ontology removes only the unmodified templates it originally added.

## Relations in Folders

SEN represents every relation as a familiar **folder window** so you can browse, sort, and manage connections using the same file-manager skills you already know.

- Choose **Open related...** from a file's context menu and pick a relation type to open a folder containing one entry for each linked item.
- Choose **New related...** to create a brand-new file already linked to the current one. Hold **Shift** when choosing the file type to enter a custom label for the relation right away (just like Shift-dropping with Command+drag).
- **Ontologies** (in `~/config/settings/sen/ontologies`, opened via the Deskbar's **Ontologies** item) appear as relation folders too: double-clicking an ontology in Akita opens its **Dependency** relations (showing what it defines and what it requires), and picking a type under **Open related... › Dependency** opens it in FileTypes.

### A Relation File Stands for the File It Points To

The items inside a relation folder are **placeholders** representing the linked files at the other end. Their columns display details about the link itself (such as a label or page number), while acting as direct stand-ins for the target file:

- **Double-click** opens the linked file itself—carrying any link details along (for example, a bookmark to page 12 of a PDF opens that PDF directly at page 12).
- **Open related...** and **Open contained...** on a placeholder explore what is connected to, or inside, the linked file.
- **Editing a column** on the placeholder (such as its label) updates the relation itself.
- **Deleting** a placeholder removes only the link—not the target file. Conversely, **dragging a file into** the relation window creates a new link to it.

Some relations are read-only (such as the types defined by an ontology): you can browse them freely, but cannot edit or remove them.

### Folders Inside a Relation Window

A **folder** appearing inside a relation window represents a multi-part relation of its own (such as a chapter linking together several sections). Actions you perform on that folder apply to that entire relation.

*Coming soon:* Using **New related...** on a relation or relation folder will let you attach additional items to it (turning a two-item link into a three-item link, and so on).

### Choosing the Columns

Akita's **Attributes** menu includes both each file's regular Haiku attributes and those of its **semantic type** (such as *Scientific paper*), so you can display rich research metadata right in your folder columns.

Each type of relation also has its own column group in the **Attributes** menu, all enabled by default when you open a relation window. When right-clicking the column header bar, hold **Shift** while clicking items to keep the menu open and toggle several columns in one go—or click a relation's group name to select all of its columns at once.
