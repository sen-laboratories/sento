# SEN 1.0 Beta 10 "Sofia": When Every Citation Becomes a Doorway

What happens when the bibliography at the back of a PDF—or a `.bib` file sitting in your project folder—stops being a dead wall of text and becomes a living part of your file system?

In Beta 9, SEN connected papers to their authors and institutions. **SEN 1.0 Beta 10** connects **works to one another**—across PDFs, preprints, BibTeX collections, and essays on the open web—without cluttering your drive until the exact moment you ask to explore.

As always, SEN runs natively on **Haiku R1/beta6 nightlies (x86_64)** (now requiring **`hrev60402` or newer**) and keeps every relation and attribute right inside BFS.

---

### Works Beyond Files: `Reference`, Web Essays & PlutoBook Previews

A preprint from arXiv, a publisher's PDF, an EPUB, and a web bookmark can all be editions of the very same intellectual work. Beta 10 introduces the **Reference** entity (`fabio:Work`), linked to its concrete files via **Publication** (*"published as"*):

* **Open the Work, Get the Best Copy**: Double-clicking a Reference automatically opens your best local edition (preferring a published paper over a preprint), or opens **Shoji**'s new two-column Reference form when you don't have a file yet.
* **Web Publications & Essays**: Contemporary papers don't just cite journals—they cite technical reports, lab posts, and web essays that no academic database indexes. **Paperboy** captures URLs from reference lists and PDF links, reads structured metadata right off web and journal pages, and can even search **Context.dev** or **Marginalia** (using Wayback Machine timestamps to spot the original source) when no link was printed.
* **Rendered Web Thumbnails**: Web publications are saved as native bookmarks and rendered in the background with **PlutoBook** (over a single persistent connection—twice as fast, zero JavaScript) to give both the bookmark and its Reference a crisp first-screen preview, alongside sharper **800 px** title-page thumbnails for PDFs and EPUBs.
* **Editable Markdown Abstracts**: Paper abstracts and event descriptions now live in real `<name>.md` Markdown files linked via a unified **Description** relation—ready to read, edit, or keep in multiple languages.

![A web publication Reference in Shoji's two-column form, complete with PlutoBook page preview, clickable Citations count, and linked Publication](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/shoji-reference-web-publication.png)

---

### Lazy Citations, Page Pinpoints & Polite Open-Access Downloads

Right-click any scientific paper in **Akita** and choose **Open related… → Citation**:

* **Zero Up-Front Clutter (`SEN:lazy`)**: Instead of flooding your disk with dozens of files the moment you drop a PDF, SEN resolves citations **lazily** on first look. Papers you already own across any mounted BFS volume connect immediately; everything else waits as a lightweight pending entry in the menu and materializes into a **Reference** in your Library only when you open it.
* **Speaks Scholarly**: Paperboy parses numbered, alpha (`[ADG+16]`), ACL, and author-year bibliographies locally with MuPDF—understanding English, German, and Latin citing conventions (*et al.*, *cf.*, *vgl.*, *ibid.*, *op. cit.*) and matching untagged citations to local files by title, year, and author.
* **Jump Straight to `p. 46`—and Know *Why* It Was Cited**: In-text pinpoints (`p. 46`, `pp. 45–67`, `Sec. 3.2`) are captured on each citation so double-clicking jumps **Toji** or **BePDF** straight to that printed page. A single keyless Semantic Scholar lookup tags citations with **CiTO intents** (*background*, *methodology*, *result*) and highlights **Influential** works.
* **Polite Open-Access Fetching**: Double-click a cited work you don't have locally and Paperboy can fetch an open-access PDF into `Publications` in your Library—asking first by default, with a **More information…** button that stays afloat while you preview the abstract in your browser, plus **Remember decision**.
* **Context-Scoped Topics & Labels**: Enriching a paper automatically turns its research topics and arXiv categories into **Topic** entities and its keywords into **Label** entities inside your **active context**.

![Browsing a paper's lazy Citation list via Open related in Akita](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/akita-open-related-citations.png)

---

### Meet SEN Habibi: BibTeX Files as Live Folders

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/habibi-logo.png" alt="SEN Habibi logo: an open book overlaid with knowledge graph nodes" width="128">

Already have years of `.bib` files? The new **SEN Habibi** plugin (*HArvesting BIBliographic Information*, `sen_plugin_habibi`) lets you right-click any `.bib` bibliography and choose **Open contained**—completely offline and without altering your `.bib` file. Large bibliographies group themselves by conference, journal, or year; open or drag out any entry and it becomes a live **Reference** linked back via *listed in* (deduplicating automatically against works already in your Library).

---

### Desktop Navigation, Grouped Settings & Transparent Diagnostics

* **Reveal Source & Reveal Target (Akita)**: Inside any relation window, right-clicking an entry now offers explicit **Reveal source** and **Reveal target** items (and **Reveal location** everywhere else)—taking you straight to the file in its folder, or to the underlying publication of a Reference, without colliding with Shift multi-selection. Hovering any Akita column header now shows a schema description tooltip, and relation folders track their source across renames in real time.
* **Plugins by Feature & `Send server log…` (Deskbar)**: The SEN Deskbar **Plugins** menu now organizes your tools cleanly by what they do—**Enrich**, **Extract**, **Identify**, and **Navigate** (clicking a feature header opens a live query for those plugins!). And if anything ever goes wrong, **Send server log…** packs rotating server logs, crash reports, and package versions into a `.zip` on your Desktop—never sending a byte automatically.
* **Grouped Settings & Shared `Myself` Identity**: Settings panels now use clean titled group boxes with one-click **Get key…** buttons and a single shared **Myself** contact setting under *Plugins* so you don't repeat your email across plugins.
* **Visual Check & Repair Log**: **SEN Check & Repair** now streams every volume, BFS index, reference, `SEN:ID`, and type check line by line with clear status checkmarks as it runs.

![Reveal source and Reveal target in a Citation relations window showing Year, CiTO Intent, and Influential columns](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/akita-reveal-source-target.png)

![SEN Deskbar menu with Plugins grouped by feature and the new Send server log item](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/deskbar-plugins-by-feature.png)

![Paperboy settings organized in group boxes with inline Get key buttons and web essay search options](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/paperboy-settings.png)

![SEN Check & Repair logging every index and integrity verification step](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/check-and-repair-log.png)

---

### Notable Fixes & Speedups

* **Snappier Plugins & IDs**: All SENSEI plugins and `sen_oni` are now built with full release optimizations (dropping debug `-O0` flags), and `SEN:ID` generation reads `/dev/urandom` unbuffered, eliminating multi-millisecond buffered I/O overhead per ID.
* **Responsive Two-Column Forms in Shoji**: Fixed a `BGridLayout` sizing quirk where fixed-width date controls kept sibling fields from stretching—both columns now grow smoothly when you resize a window, Institution fields have more breathing room, and clickable link labels redraw cleanly during live resizing.
* **Line-Broken DOIs & Non-ASCII Web Searches**: Paperboy now stitches DOIs split across PDF line breaks back together (while rejecting truncated ones) and verifies later-page DOIs against page-1 titles. Shoji's new *Find source* link uses custom UTF-8 URL encoding to work around Haiku's `BUrl::UrlEncode()` garbling non-ASCII characters.
* **Complete Relation Labels & Settings Persistence**: Creating a relation now writes the forward label at both ends so inverse views (such as *describes*) never appear unlabeled, and **SEN Settings** preserves unsaved changes even when a plugin session restarts in the background. *(Note: the early draft `sen_ontology_music` package has been retired for 1.0 so every ontology ships with full polish; music will return redesigned in 1.x.)*

---

### Upgrading & Installing

Make sure your Haiku nightly is at **`hrev60402` or newer**, then update:

```sh
sen stop
pkgman update
sen start       # Akita will offer to restart automatically if running
```

*(If you install plugins individually instead of `sen_plugins`, grab Habibi with `pkgman install sen_plugin_habibi`; if you had the draft music ontology installed, remove it with `pkgman uninstall sen_ontology_music`.)*

New to SEN? Add the repository and install the suite on any BFS volume:
```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho
```
along with your favorite `sen_ontology_*` packages.

---

### Outlook: Beta 11 — The Final Beta Before Release Candidate!

The finish line for **SEN 1.0** is in sight! **Beta 11** will be the **last beta before the 1.0 Release Candidate**, bringing together:

* **Classification for Books and Movies**: Automatic Topic and Label connections across your reading and film libraries.
* **Research Retraction Status & Relations**: Surfacing whether a cited paper or Reference has been retracted—along with its retraction notice relations—right in your research graph.
* **Previews in the Graph**: Visual thumbnails and previews directly inside the interactive graph view.
* **Semantic Journaling Support**: Weaving daily thoughts and journal entries natively into your timeline, places, people, and topics.
* **And maybe… Portable Graph Import/Export (GTS)**: Exchanging your semantic graph using a brand-new open standard!

---

**Links:** [Release Notes](https://github.com/sen-laboratories/sento/releases/tag/v1.0.0-beta.10) · [Source Code](https://github.com/sen-laboratories) · Package Repository `https://kiri.sen-labs.org/x86_64` · Support SEN Labs on [Liberapay](https://liberapay.com/sen-labs/).

Drop a paper with a dense bibliography—or your favorite `.bib` collection—into Beta 10, follow a citation straight to its page, and let us know what you discover!
