<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->

# SEN 1.0.0 Beta 10 "Sofia" — *Citations, References, and Bibliographies*

> Every work stands in a web of works—on your drive, in your bibliographies, and across the open web.

Beta 9 connected scientific papers to their authors and institutions. Beta 10 connects **works to one another**: introducing the **Reference** entity (`fabio:Work`) to separate an intellectual work from the PDFs, preprints, EPUBs, and web bookmarks that publish it; **lazy citation extraction** in **Paperboy** with local bibliography parsing, in-text pinpoints, CiTO citation intents, open-access fetching, web essay discovery, and **PlutoBook**-rendered web previews; and **SEN Habibi**, turning `.bib` BibTeX files into live semantic containers.

Across the desktop, **Akita**, **Shoji**, **SEN Settings**, and **Check & Repair** gain **Reveal source / Reveal target** navigation, responsive two-column forms, standalone Markdown **Description** files, feature-grouped Deskbar plugin menus, grouped settings boxes with a shared **Myself** identity, a step-by-step **Check & Repair** verification log, one-click **Send server log…** diagnostics, and release-optimized plugin builds.

**SEN (Semantic Extensions Native)** runs on **Haiku R1/beta6 nightlies (x86_64), from hrev60402 on**. If you have Beta 9 installed, `pkgman update` upgrades your system (see *Upgrading from Beta 9* below).

> [!IMPORTANT]
> **Minimum Haiku nightly bumped to `hrev60402`**: Beta 10 binaries build against `BMenuItem` shortcut symbols introduced in `hrev60402`, so packages now declare `haiku >= r1~beta6_hrev60402` (still with no upper version cap so `pkgman` never holds back system updates). Update Haiku alongside SEN if you are on an earlier nightly.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/shoji-reference-web-publication.png" alt="A web publication Reference in Shoji's two-column Reference form, showing its PlutoBook web page preview thumbnail, clickable Abstract, Source, and Citations links, and typed Authors, Topics, and Publications lists" width="640">

## Works, Publications, and Web Previews

A PDF on disk is one edition of a work—not the work itself. *SEN Papers* now models that distinction cleanly:

* **The `Reference` Entity & `Publication` Relation**: A **Reference** (`entity/x-vnd.sen-labs.entity.reference`, `fabio:Work`) represents the work itself, linked to its concrete files via **Publication** (`schema:exampleOfWork`, *"publication of"* / *"published as"*, recording version stage such as *preprint*). Enriching a paper finds an existing Reference across volumes by indexed DOI, `SEN:arxivId`, or `SEN:openAlexId`—or creates one in your current context's Library—links authors to both the work and the file, and attaches **Source Institution** to the work.
* **Opening a Reference Opens Its Best Copy**: Thanks to the new `SEN:opensSource` relation behavior, double-clicking a Reference opens its best local publication automatically (preferring a published edition over a preprint), falling back to **Shoji** when you have no local copy yet.
* **Enriching Standalone References**: Choose **Enrich** on any Reference (such as one materialized from a citation or `.bib` file) to resolve it by DOI, arXiv ID, or strict **Crossref** bibliographic matching (requiring ≥ 85% title match, year within ±1, and matching first author—never guessing).
* **Cited Essays, Web Publications & Web Search**: Modern papers frequently cite technical reports, essays, and blog posts that no academic index covers. Paperboy captures URLs printed in reference entries or embedded in PDF links (stripping tracking parameters), reads metadata directly from article and web pages (JSON-LD, Highwire `citation_*` tags including `citation_abstract`, `citation_pdf_url`, and `citation_reference` lists, Dublin Core, and Open Graph), and stores web works as native bookmark publications. Optionally, enable **Context.dev** or **Marginalia** in Paperboy's settings to search the open web for unindexed essays—ranking multiple matches with Wayback Machine earliest-capture dates.
* **PlutoBook Web Previews & Crisp 800 px Thumbnails**: Bookmark publications of web works receive a clean first-screen preview rendered in the background by **PlutoBook** (fetched over a single persistent HTTP connection—twice as fast, without executing JavaScript) and shared with their Reference. PDF and EPUB title-page thumbnails have been upgraded from 320 px to **800 px** so enlarged previews in Shoji are sharp and readable.

## Paperboy: The Living Citation Graph

**Paperboy** now resolves and navigates **Citation** relations (`cito:cites`) lazily on demand, turning static bibliographies into a navigable research graph:

* **Lazy Citation Resolution (`SEN:lazy`)**: The first time you inspect a paper's *Open related → Citation* menu, `sen_server` asks Paperboy once and caches the result on the file. Cited works already on your machine link immediately across all mounted BFS volumes; remaining entries are stored compactly as *pending items* that appear directly in the menu with the Reference icon and materialize into Library **Reference** entities only when you open one or open the Citation relation folder. (If the paper itself was never enriched, Paperboy automatically enriches it right after extracting citations.)
* **Local Reference & In-Text Citation Parser**: Extracts reference lists and in-text citations offline via MuPDF across numbered (`[1]`, `1.`), alpha (`[ADG+16]`), ACL (given-name-first, multi-line), and author-year (IEEE, Vancouver, APA, Harvard, Chicago, ACM) formats. Handles scholarly citing vocabulary in English, German, and Latin (*et al.*, *cf.*, *vgl.*, *n.d.*, *in press*, and back-references *ibid.*, *idem*, *op. cit.*), accented initials and elided names (*d'Amato*), reassembles DOIs broken across line breaks while ignoring truncated ones, matches untagged local works by title + year + first author, and falls back to OpenAlex `referenced_works` only for scanned PDFs without readable text.
* **Pinpoints & Direct Page Jumps**: Captures in-text pinpoints (`p. 46`, `p46ff`, `pp. 45–67`, `S. 12 f.`, `Sec. 3.2`, `Chapter 2`) on each citation (`schema:pageStart`, `schema:pageEnd`, `SEN:REL:section`, `SEN:REL:marker`). Double-clicking a citation opens the cited work's best local PDF directly at that printed page—translating PDF page labels via MuPDF before handing off to **Toji** or **BePDF**.
* **CiTO Intents & Influential Citations**: Queries **Semantic Scholar** in a single keyless request per paper to annotate citations with **CiTO intents** (*background*, *methodology*, *result*) and an **Influential** indicator.
* **Polite Open-Access Fetching**: Double-clicking a cited work that has no local copy looks up an open-access PDF via OpenAlex and Unpaywall and respects your download preference (*Ask first* by default, *Always*, or *Never*). The confirmation dialog includes **More information…** (opening the paper's landing page in your browser while staying open on top) and **Remember decision**, saving downloaded PDFs into `Publications` of your current context's Library without sending your email address to download hosts.
* **Context-Scoped Topics & Labels**: OpenAlex topics and arXiv categories become **Topic** entities and keywords become **Label** entities inside your **current context** (keeping contexts cleanly namespaced and `default` uncluttered), associated with both the paper and its Reference.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/akita-open-related-citations.png" alt="Browsing a paper's lazy Citation list via Open related in Akita, mixing already-local papers with on-demand Reference items" width="640">

## SEN Habibi: BibTeX Bibliographies

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/habibi-logo.png" alt="SEN Habibi logo: an open book overlaid with knowledge graph nodes" width="128">

The new **SEN Habibi** plugin (*HArvesting BIBliographic Information*, `sen_plugin_habibi`) brings existing `.bib` collections straight into your file system without touching the source file or requiring network access:

* **Browse `.bib` Files with *Open Contained***: Introduces `document/bibliography` (`biro:BibliographicCollection`), `text/x-bibtex` (with automatic sniffer detection), and the **lists / listed in** (`dcterms:references`) Composition kind. Choosing *Open contained* on any `.bib` file (up to 32 MB) lists its works with title, author, and year—automatically grouping larger bibliographies by conference, journal, or year.
* **Rich BibTeX Parsing & On-Demand References**: Resolves all entry types, `@string` macros, `#` concatenation, LaTeX accents and symbols, personal and braced corporate authors, DOIs, and arXiv IDs (skipping malformed entries gracefully). Opening, dragging out, or adding any entry to your Library materializes it as a **Reference**—reusing any matching Reference already on your system—linked back to the bibliography via *listed in*.

## Standalone Descriptions & Shoji Two-Column Polish

* **Markdown `Description` Files & `document/abstract`**: Long-form descriptions are now real files you can read and edit in your favorite Markdown editor. A generic **Description** relation (`SEN:REL:Kind`, `dc:language`, *"describes"* / *"described by"*) replaces inline paper/Reference abstract attributes and the old temporal event-description relation. Paperboy stores abstracts as `<name>.md` (or `<name>.<lang>.md` for multilingual abstracts) typed as `document/abstract` (`fabio:Abstract`, excluded from citation extraction) and shared between a paper and its Reference. Existing files can be migrated offline via `SenPaperboy --move-abstracts` and `SenCalendarExtractor --link-descriptions`.
* **Two-Column Reference Form in Shoji**:
  * Displays the 800 px title-page or web-page preview on the left, bibliographic fields in the center, and typed-icon lists with alternating row backgrounds (**Authors**, **Topics**, and read-only **Publications** with version-stage tooltips) on the right.
  * Paper and Reference links are now clearly labeled **Abstract** (opening or creating the linked Markdown file), **Source** (turning into **Find source** when empty to search the web by title and author, with custom UTF-8 percent-encoding working around Haiku's `BUrl::UrlEncode()` non-ASCII bug), **Full text**, and **Citations** (showing global and local counts such as `130611 (3 local)` and opening incoming local citations).
* **Full-Width Responsive Columns**: Fixed a `BGridLayout` constraint where fixed-width date controls held back column expansion—both columns of two-column Shoji forms now grow smoothly with the window, **Institution** fields open wider, and link labels redraw cleanly during live resizing.

## Akita: Reveal Source & Target, Live Relation Folders, and Header Tooltips

* **Reveal Source, Reveal Target & Reveal Location**:
  * Inside any relation folder, right-clicking an entry now offers **Reveal source** and **Reveal target**—clearly naming both ends of the relation and replacing Shift-click target revealing (which conflicted with multi-selection). For entities configured with `SEN:opensSource` (like a Reference), **Reveal target** highlights the actual publication file that *Open* launches.
  * Outside relation folders, entities offer **Reveal location** to jump straight to their Library or parent folder with the file selected.
* **Instant, Self-Tracking Relation Folders**: Relation folders open immediately, follow their source file via `SEN:ID` even when renamed (updating the window title live), group *Open related → Association* targets by entity type, bound long relation proxy names while distinguishing multiple citations to the same work by role or pinpoint, dim *Enrich* and *Identify* on relation entries, and automatically apply type-specific attribute columns in Library, classification, and Contexts folders.
* **Column Header Tooltips**: Hovering over any attribute column header in Akita displays its ontology description (`SEN:description`).

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/akita-reveal-source-target.png" alt="Reveal source and Reveal target in the context menu of a Citation relations window showing Year, Intent, and Influential columns" width="600">

## Deskbar, Settings, Diagnostics & Icons

* **Plugins Grouped by Feature in Deskbar**: The SEN Deskbar **Plugins** menu now organizes plugins under **Enrich**, **Extract**, **Identify**, and **Navigate** (plus *Search* / *Other* as applicable) using concise names (*Akari*, *Campus*, *Paperboy*, *Robin*, *Spaces*…). Clicking a plugin opens its About dialog, while clicking the feature header itself opens a live query of all plugins offering that capability. Classification menus now show crisp icons, open folders in the active context, and removing an item from a classification folder cleanly unclassifies the file.
* **Grouped Settings Forms & Shared `Myself` Identity**: Settings panels (including Paperboy and Spatial Navigator) now organize fields into titled group boxes with inline **Get key…** web buttons, `!=` enablement rules, and preservation of edits across plugin session restarts. Under *Plugins*, a new shared **Myself** setting stores your contact/email once for all plugins (automatically supplying Paperboy's polite-pool address and Calendar Extractor's self-matching).
* **Step-by-Step Check & Repair Log**: **SEN Check & Repair** now logs every volume, BFS index, file reference check, `SEN:ID` uniqueness check, and installed semantic type line by line as it runs—with green checkmarks, orange warnings, or red crosses, plus inline reporting of repairs.
* **Send Server Log (`Send server log…`)**: `sen_server` maintains rotating logs (`~/config/settings/sen/sen_server.log` and the two previous runs). Choosing **Send server log…** from the SEN Deskbar menu—or accepting the prompt after a crash—packages server logs, debug reports, and installed versions into a `.zip` file on your Desktop for easy inspection and bug reporting; nothing is ever sent over the network automatically.
* **New Vector Icons & Performance**: Fresh HVIF vector icons for **Reference**, **Citation** (tuned for small list sizes), **Publication**, **Affiliation**, **Bibliography**, **Context**, **Label**, and a new compass icon for **Topic**, plus renaming recurring event links to **Event Series**. All plugins and `sen_oni` now compile with full release optimizations (removing `-O0` debug flags), forward relation labels are written consistently on creation so inverse directions like *describes* always carry their label, and `SenId` reads `/dev/urandom` unbuffered for instant ID generation.
* **Ontology Scope for 1.0**: The early draft `sen_ontology_music` package has been retired for 1.0 so every shipped ontology meets the same quality bar; music returns redesigned in SEN 1.x.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/deskbar-plugins-by-feature.png" alt="SEN Deskbar menu showing Plugins grouped by feature (Enrich, Extract, Identify, Navigate), classification icons, and Send server log" width="520">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/paperboy-settings.png" alt="Paperboy settings in SEN Settings organized into grouped boxes with inline Get key buttons and feature-grouped plugins in the sidebar" width="680">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta10/check-and-repair-log.png" alt="SEN Check & Repair window showing a step-by-step verification log with green checkmarks across indices, references, IDs, and types" width="580">

## Packages

* **Core & UI**: `sen_core` (`1.0.0~beta10-14`), `akita` (`1.0.0~beta10-13`), `shoji` (`1.0.0~beta10-18`), `sen_oni` (`1.0.0~beta10-42`), `sen_filetypes` (`1.0.0~beta4-3`).
* **Libraries & Location Service**: **New** `plutobook` and `plutobook_devel` (`0.21.0-1`); `basho` and `basho_devel` (`0.1.0~develop.1-7`).
* **Plugins (`sen_plugins` `1.0.0~beta8-5`)**:
  * **New**: `sen_plugin_habibi` (`0.1.0~beta1-9`).
  * **Updated**: `sen_plugin_paperboy` (`0.1.0~beta7-41`), `sen_plugin_calendar_extractor` (`0.1.0~beta8-12`), `sen_plugin_spatial_navigator` (`0.1.0~beta8-13`), `sen_plugin_temporal_navigator` (`0.1.0~beta8-8`), `sen_plugin_person_enricher` (Robin, `0.1.0~beta7-19`), `sen_plugin_institution_enricher` (SEN Campus, `0.1.0~beta1-7`), `sen_plugin_place_enricher` (Spaces, `0.1.0~beta8-5`), `sen_plugin_movie_enricher` (Akari, `0.1.0~beta7-4`), `sen_plugin_book_enricher` (`0.1.0~beta6-4`), `sen_plugin_sourcecode_extractor` (`0.4.0~beta5-2`), `sen_plugin_document_reference_navigator` (`0.0.1~beta5-2`), alongside the authorship, personal, text, reference, and relation navigators and PDF, Markdown, and MIME extractors.
* **Ontologies**: `sen_ontology_papers` (`0.1.0-50`), `sen_ontology_people` (`0.1.0-50`), `sen_ontology_core` (`0.1.0-45`), `sen_ontology_spatial` (`0.1.0-46`), `sen_ontology_movies` (`0.1.0-37`), `sen_ontology_books` (`0.1.0-36`), `sen_ontology_sourcecode` (`0.1.0-34`), `sen_ontology_temporal` (`0.1.0-18`). *(Removed for 1.0: `sen_ontology_music`.)*

## Upgrading from Beta 9

Ensure your Haiku nightly is at **`hrev60402` or newer**, then stop SEN services before updating packages and restart them:

```sh
sen stop
pkgman update
sen start       # Akita will prompt to restart automatically if running
```

If you installed individual plugins rather than the `sen_plugins` meta-package, add Habibi with `pkgman install sen_plugin_habibi` (and if you previously installed the draft music ontology, remove it with `pkgman uninstall sen_ontology_music`).

To migrate existing inline paper abstracts or event descriptions into standalone linked Markdown files offline, you can optionally run:

```sh
SenPaperboy --move-abstracts /path/to/papers/*.pdf
SenCalendarExtractor --link-descriptions /path/to/events/*
```

First-time installation? Add the repository and install the suite:
```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho
```
along with your desired `sen_ontology_*` packages.

## Known Limitations

* **Web Publication Previews**: PlutoBook renders static HTML and CSS without executing JavaScript, so single-page web apps whose content is populated purely client-side do not receive a web thumbnail.
* **Citation Intents & Scanned PDFs**: Semantic Scholar provides CiTO citation intents for a subset of indexed literature (very recent preprints may have plain citations), and scanned PDFs without a text layer fall back to OpenAlex's reference list rather than local in-text pinpoint parsing.
* **Web Essay Search Providers**: Context.dev and Marginalia web search are opt-in in Paperboy settings; Marginalia focuses on independent sites rather than large corporate blogs and requires a free API key.
* **Filesystem & System**: Requires BFS volumes and Haiku nightlies `hrev60402` or newer.

## What's Next

**Beta 11**—the final beta milestone before the **SEN 1.0 Release Candidate**—will round out the 1.0 experience with:

* **Classification for Books and Movies**: Automatic Topic and Label classification entities for enriched books and films.
* **Research Retractions**: Retraction status detection and provenance relations across papers and References.
* **Previews in the Graph**: Rich visual thumbnails and previews directly inside the interactive graph view.
* **Semantic Journaling Support**: Connecting daily notes and journal entries into your personal temporal and entity graph.
* **Open Graph Exchange (GTS)** *(tentative)*: Portable import and export of your semantic graph using a new open standard.

## Support the Project

If you enjoy native semantic computing on Haiku, please consider clicking the "Support" button in the About dialog or contributing directly via [SEN Labs Liberapay](https://liberapay.com/sen-labs/).

## Feedback & Community

Discussions, bug reports, and ideas are always welcome on the [Haiku Community Forum](https://discuss.haiku-os.org/) and at [SEN Laboratories on GitHub](https://github.com/sen-laboratories).
