<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->

# SEN 1.0.0 Beta 9 "Sofia" — *Institutions, Accounts, and Research*

> Connect papers, people, and the places where knowledge is made.

After places in Beta 6, people and ambient location in Beta 7, and time and events in Beta 8, Beta 9 brings together the **research graph** and **online identities**: a new **Institution** entity and the **SEN Campus** enricher for universities, institutes, libraries, and museums; **Paperboy** linking scientific papers to their authors and source institutions with combined confidence scores; and first-class **Account** entities with vector service icons managed by **Robin** and **Shoji**'s new two-column forms.

Across the desktop, **Akita**, **Shoji**, **SEN FileTypes**, and **Check & Repair** receive extensive everyday polish—from *Add to Library* context menus, unified list editing, and bold indexed attributes to non-destructive Trash relations, automatic `SEN:ID` copy deduplication, and BFS index repair.

**SEN (Semantic Extensions Native)** runs on **Haiku R1/beta6 nightlies (x86_64), from hrev60299 on**. If you have Beta 8 installed, `pkgman update` upgrades your system (see *Upgrading from Beta 8* below).

> [!IMPORTANT]
> **SEN follows Haiku nightlies**: packages for Akita and SEN FileTypes require `haiku >= r1~beta6_hrev60299_1` and define no upper version limit, ensuring `pkgman` never holds back system updates.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-institution-logo.png" alt="University of Cambridge in Shoji's two-column Institution form, showing its coat of arms, ROR ID, works, citations, types, and topics" width="640">

## Institutions and SEN Campus

The *SEN People* ontology introduces **Institution** (`schema:ResearchOrganization`) to represent universities, research institutes, libraries, archives, and museums—complete with a dedicated HVIF vector icon (created by Gregor B. Rosenauer with Google Gemini) and three new research relations: **Affiliation** (person to institution, with role and start/end dates), **Part Of** (department or unit to parent institution), and **Research Focus**.

Select an Institution file in Akita and choose **Enrich** to run the new **SEN Campus** plugin (`sen_plugin_institution_enricher`):

* **ROR & OpenAlex Enrichment**: Looks up institutions directly by their **ROR ID** (`dc:identifier`, indexed) or searches by name using the Research Organization Registry's affiliation matcher—so author-written strings like *"Vienna University of Technology"* cleanly resolve to *TU Wien*. When multiple candidates match, an interactive chooser ranks them by relevance alongside city and country. SEN Campus then queries **OpenAlex** (sharing Paperboy's polite-pool email and optional API key) to populate publication counts, citation counts, top research topics, aliases/acronyms, institution types (*Education*, *Funder*, *Facility*, etc.), and cross-reference links (ROR, Wikidata, Wikipedia, OpenAlex, ISNI, GRID).
* **Institutional Hierarchy**: Automatically creates a standalone entity in your Library for a parent organization and links it via **Part Of**; child units and faculties can be materialized on demand (`--units <n>`).
* **Emblems, Seals, and Logos**: Fetches clean, roughly square emblems—small logos, seals, or coats of arms rather than wide wordmarks that vanish at icon size—from **Wikidata** and **Wikimedia Commons**. Logos are stored as the file's `Media:Thumbnail` alongside full source URL, license, and author credit attributes (`schema:logo`, `schema:license`, `schema:creditText`), leaving the file's native type icon untouched.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/campus-icon-view-logos.png" alt="Institutions in Akita icon view displaying Wikimedia Commons seals and logos alongside the native Institution icon" width="640">

## Paperboy: Connecting Papers, Authors, and Institutions

**Paperboy** now maps the full provenance chain from a scientific PDF to the people who wrote it and the organizations behind it:

* **Author Affiliations**: Institutional affiliations reported by OpenAlex and ORCID are created or matched as **Institution** entities, linking each author via **Affiliation** complete with employment dates, role, and department when available from ORCID.
* **Source Institutions**: A new **Source Institution** relation (`schema:sourceOrganization`, *"produced at"* / *"produced"*) in *SEN Papers* links papers directly to the institutions named on the publication—and, even when OpenAlex lists none, infers them from institutions where an author held an active ORCID position on the paper's publication date.
* **Relation Confidence**: Paperboy computes and stores a confidence score (`SEN:REL:Confidence`, `0.0`–`1.0`) for *Authorship*, *Affiliation*, and *Source Institution* relations, aggregating corroborating evidence across co-authors.
* **Cross-Volume Deduplication**: Existing people and institutions are matched by ORCID iD and ROR ID across **all mounted BFS volumes** (ignoring items in the Trash), preventing duplicate entities when papers live on a secondary drive.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-paper-source-institution.png" alt="Navigating from a scientific paper to its Source Institutions via Open related in Akita" width="640">

## People, Online Accounts, and Two-Column Forms

Online profiles are now first-class semantic entities rather than flat URL strings:

* **Account Entities & Service Icons**: The new **Account** entity (`foaf:OnlineAccount`, storing service, handle, and profile URL) connects to a person via the **Account** relation (`foaf:holdsAccount`). Account files sit cleanly alongside the person (`Ada Example (Bluesky)`) sporting crisp HVIF vector icons for **Bluesky, GitHub, Mastodon (Fediverse), Matrix**, and **X**.
* **Managed by Robin & Shoji**: **Robin** creates Account entities automatically during enrichment or on demand via *Add account…* in Shoji (and `robin --account <handle-or-url> [--service github|x|bluesky]` on the CLI), accepting Fediverse handles, Bluesky domains, Matrix IDs, logins, and bare profile URLs like `x.com/alice`. If you pick a specific service whose handle syntax looks unusual, your chosen service is preserved and Shoji displays a gentle verification hint.
* **Two-Column Person & Institution Forms**: Shoji lays out **Person** and **Institution** windows in two balanced columns—core fields on the left, multi-value lists (Accounts with service icons, Groups, Topics, Aliases, Same-as links) on the right. Entering a *Full name* automatically populates *First name* and *Last name*, while *ORCID* and *Company* join *Homepage*, *E-Mail*, and *Location* as clickable links.
* **Person vs. Contact**: Haiku's legacy `application/x-person` file type is now clearly labeled **Contact** (updating Tracker's *New* menu template automatically) to distinguish it from SEN's richer **Person** entity. Both share `META:nickname` seamlessly, and Robin now requires at least a two-word name match (or a matching ORCID iD) before confirming candidates in `--auto` mode.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-person-two-columns.png" alt="Shoji's two-column Person form showing contact fields on the left and online Accounts with service icons on the right" width="640">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-person-accounts.png" alt="Person and standalone Account files in Akita with vector icons for Bluesky, GitHub, Mastodon, and Matrix" width="560">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-account-form.png" alt="An online Account entity in Shoji with Service selector and Handle" width="460">

## Shoji: Unified Lists, Scrolling Forms, and Field Help

* **Consistent List Behavior Everywhere**: Attribute lists, account lists, and the message inspector now share identical mouse and keyboard ergonomics:
  * **Single click** selects; **double-click** opens the item (URLs, accounts, nested messages, references) or adds a new entry when clicking empty space; a **slow second click** edits inline.
  * **Unified Context Menu**: Right-clicking any list offers **New…**, **Open**, **Edit**, and **Delete** (dimming actions that do not apply).
  * **Keyboard Shortcuts**: `Space` or `Cmd+E` edits inline, `Enter` edits (or opens external targets), `+` or `Insert` adds, and `Delete` removes.
* **Schema-Driven Tooltips**: Every form field displays a concise tooltip drawn directly from its ontology attribute description (`SEN:description`).
* **Adaptive Scrolling & Link Polish**: Entity forms open sized to their content and smoothly gain a scrollbar only when resized shorter than the form. Every entity template now includes a clickable **Semantic Type** link that opens SEN FileTypes at that type, link labels render reliably in Haiku's native link color, and the date-picker calendar popup no longer steals focus from the form window.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-list-context-menu.png" alt="Unified list context menu and attribute tooltip in Shoji" width="460">

## Akita & SEN FileTypes: Everyday Desktop Polish

* **Add to Library**: Right-clicking any entity offers **Add to Library** with a submenu of your contexts—highlighting the active context in **bold**, dimming contexts that already contain the entity, and omitting the catch-all `default` context.
* **Live Shift-Toggle for Open**: *Open* and *Open with…* are consolidated into a single menu item that dynamically flips to **Open with…** while `Shift` is held—even while the menu is already open.
* **Non-Destructive Trash & Smart Deletion**:
  * Moving a file to the Trash **preserves all of its relations** (while hiding trashed targets from live menus and enrichment lookups); relations are only removed when the file is permanently deleted.
  * Permanently deleting an entity that other files point to via one-way relations (such as an Institution) prompts once and cleans up incoming references. Deleting a referenced Context, Topic, or Label prompts once with the affected file count, while plain tags/contexts on a deleted file are detached silently without nagging.
  * The `default` context is protected against deletion, renaming, or moving, and automatically recreates its folder if missing.
* **Thumbnails in Icon View, Type Icons in Lists**: Icon views display rich entity thumbnails (institution seals, portraits), while list views keep crisp semantic type icons for visual scannability—except image files, which retain photo thumbnails in every view.
* **Two-Level Composition & Target-Typed Relations**: *Open related › Composition* now organizes directions cleanly into **contains** and **contained in** submenus and folders, matching spatial and temporal navigators. Relation items record their target's type (`META:TYPE`) so navigators always open targets with their true entity application.
* **Smarter Get Info & SEN FileTypes**:
  * Akita's **Get Info** window opens fitted to its attributes with resizable columns, displays **BFS-indexed attributes in bold**, turns the file's *Kind* into a clickable link to FileTypes (with the full MIME string as a tooltip), and edits enum attributes in their clean display form (*Bluesky* for `https://bsky.app`).
  * **SEN FileTypes** adds a **Description** field for attributes, shows descriptions as tooltips, and highlights **searchable (indexed) attributes in bold**.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-add-to-library.png" alt="Add to Library submenu in Akita showing the active context in bold" width="480">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/get-info-institution-indexed-bold.png" alt="Get Info window in Akita showing resizable attribute columns and indexed attributes in bold" width="480">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/filetypes-institution-type.png" alt="Institution entity definition in SEN FileTypes with searchable attributes highlighted in bold" width="640">

## Check & Repair, Deskbar, and Places

* **BFS Index Repair & Copy Identity**:
  * *Check & Repair* (as well as `sen repair` and `repair-sen-indices.sh`) detects damaged BFS attribute indices and rebuilds them automatically, while live queries gracefully skip unreadable index entries.
  * **Automatic Copy Deduplication**: Using filesystem node-creation and attribute-watch events (`B_WATCH_ATTR`), SEN recognizes when a file is duplicated via Tracker or `cp`—even when attributes are copied asynchronously—and assigns the copy its own fresh `SEN:ID`. Pre-existing duplicates and dangling references to deleted files are reported and cleaned up by *Check & Repair*.
* **Deskbar Contexts**: *Context → New…* creates a new workspace context, switches to it immediately, and opens its folder in Akita with the name ready for inline editing; renaming the active context keeps it active.
* **Spatial Navigator**: Only the primary public Overpass server is enabled out of the box; toggling on an alternate mirror automatically runs a connection test and switches it back off if unreachable, alongside the inline **Get key…** shortcut.

## Under the Hood

* **Relation Confidence (`SenConfidence.h`)**: Standardized `SEN:REL:Confidence` (`0.0`–`1.0`) across `sen-core` and plugins; confidence is excluded from relation identity and increases monotonically when corroborated.
* **Inverse-Only Relations & Attribute Metadata**: Added `SEN:inverseOnly` so container relations like *Composition* only appear from the target side (*Open contained* handles the forward direction), `SEN:description` for schema-to-UI field tooltips, and `ShownText`/`StoredText` enum value mapping (`https://bsky.app` ↔ *Bluesky*).
* **Reliable `sen_oni` Updates**: Exported `PATH` when invoked by `sen_server` (fixing missing `md5sum` checksums that masked ontology updates), eliminated named pipes, and ensured packages installed mid-run are picked up cleanly without dropping type lists.
* **Clean Relation Views & Timeouts**: Relation view folders reuse one directory per view path and are excluded from queries and plugin lookups. Every Akita IPC call to `sen_server` now enforces a timeout, broken relation configs are isolated without aborting sibling menus, and legacy Graphviz `sen-graph` demo scripts were retired in favor of native SVG graph export.

## Packages

* **Core & UI**: `sen_core` (`1.0.0~beta9-11`), `akita` (`1.0.0~beta9-41`), `shoji` (`1.0.0~beta9-43`), `sen_oni` (`1.0.0~beta9-41`), `sen_filetypes` (`1.0.0~beta4-3`).
* **Location Service**: `basho` and `basho_devel` (`0.1.0~develop.1-7`).
* **Plugins (`sen_plugins` `1.0.0~beta8-4`)**:
  * **New**: `sen_plugin_institution_enricher` (SEN Campus, `0.1.0~beta1-4`).
  * **Updated**: `sen_plugin_person_enricher` (Robin, `0.1.0~beta7-16`), `sen_plugin_paperboy` (`0.1.0~beta7-8`), `sen_plugin_spatial_navigator` (`0.1.0~beta8-11`), `sen_plugin_personal_relation_navigator` (`0.1.0~beta7-7`), `sen_plugin_calendar_extractor` (`0.1.0~beta8-9`), `sen_plugin_temporal_navigator` (`0.1.0~beta8-7`), `sen_plugin_place_enricher` (Spaces, `0.1.0~beta8-2`), and the authorship, reference, and relation navigators (`0.1.0~beta5-6`).
* **Ontologies**: `sen_ontology_people` (`0.1.0-47`), `sen_ontology_core` (`0.1.0-40`), `sen_ontology_papers` (`0.1.0-38`), `sen_ontology_spatial` (`0.1.0-45`), `sen_ontology_temporal` (`0.1.0-16`), `sen_ontology_movies` (`0.1.0-36`), `sen_ontology_sourcecode` and `sen_ontology_books` (`0.1.0-34`).

## Upgrading from Beta 8

Stop SEN services before updating packages, then restart them:

```sh
sen stop
pkgman update
sen start       # Akita will prompt to restart automatically if running
pkgman install sen_plugin_institution_enricher
```

Updated ontologies install automatically when `sen_server` starts, migrating existing People contact nicknames once and relabeling legacy Haiku People files as *Contact*. Running **Check & Repair…** from the SEN Deskbar menu once after upgrading is recommended to verify BFS indices and clean up any older stale references.

First-time installation? Add the repository and install the core suite:
```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho sen_plugin_institution_enricher
```
along with your desired `sen_ontology_*` packages.

## Known Limitations

* **Institution Logos**: Logos are retrieved exclusively via Wikidata and Wikimedia Commons; institutions without an emblem on Wikidata (such as the Max Planck Institute for Informatics) retain the default Institution icon, and wide wordmarks appear small at icon size.
* **Institutional Relations**: The *Research Focus* relation is defined in the schema but not yet populated (until Topics become standalone files), and ROR's *related*, *predecessor*, and *successor* links are not yet materialized.
* **List View Icons**: Entities with both a custom icon and a `Media:Thumbnail` display their semantic type icon in list view and their thumbnail in icon view.
* **Locale Name Order**: Person names are currently composed in Western *First Last* order rather than following locale-specific name ordering.
* **Service Trademarks**: Bluesky, GitHub Invertocat, Mastodon, Matrix, and X icons on Account files are trademarks of their respective owners, used unmodified solely to identify user profile links (full trademark notices ship in `sen_oni`).
* **Filesystem**: Requires BFS volumes and Haiku nightlies `hrev60299_1` or newer.

## What's Next

Beta 10—the final beta milestone on the road to SEN 1.0—focuses on interoperability, media, and completing the research & configuration workflows:

* **Graph & Schema Import/Export (GTS)** for portable knowledge exchange.
* **Music Ontology & Audio Enrichment**: Refactored music entities with metadata and tonality extraction.
* **Paperboy Citation Graph**: Dynamic citation and reference relations between scientific papers.
* **WebFinger & AT Protocol Account Discovery** in Robin, alongside **Fotoshi** place photography.
* **Feature-Oriented Deskbar Plugin Menus** and **Required-Field Validation** in settings forms.

## Support the Project

If you enjoy native semantic computing on Haiku, please consider clicking the "Support" button in the About dialog or contributing directly via [SEN Labs Liberapay](https://liberapay.com/sen-labs/).

## Feedback & Community

Discussions, bug reports, and ideas are always welcome on the [Haiku Community Forum](https://discuss.haiku-os.org/) and at [SEN Laboratories on GitHub](https://github.com/sen-laboratories).
