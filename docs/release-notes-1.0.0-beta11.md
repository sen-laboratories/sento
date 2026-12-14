<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->

# SEN 1.0.0 Beta 11 "Sofia" — *Retractions, Adaptations, and a Portable Graph*

> Know what happened to a paper after it was published, trace a story across media, and take your graph anywhere.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/feature-beta11.png" alt="SEN 1.0 Beta 11: Retractions, Adaptations, and a Portable Graph — Semantic Extensions Native for Haiku" width="800">

Beta 10 connected works to one another through citations and bibliographies. Beta 11 tracks **how works evolve, transform, and travel**: **Paperboy** checks **Crossref** (including **Retraction Watch**) and **OpenAlex** for retractions, expressions of concern, corrections, and newer versions—stamping retracted previews in **Shoji** and flagging retracted citations; **SEN Hashi** and the new **Creative work** ontology connect films, books, plays, radio dramas, musical compositions, and video games across media via **Wikidata**; and native **RDF Export & Import** lets you move contexts—attributes, relations, annotations, and optional file contents—in and out of SEN as **N-Quads** or **JSON-LD**.

Across the desktop, the interactive **Graph** gains circular node **thumbnails** and two-way **Sync with Akita**, **BERT** and **Akari** join **Paperboy** in building a shared **Topic** graph from book subjects and movie genres, **Shoji** renders multi-page documents as layered **page stacks** with richer citation tooltips, re-enriching a file cleanly refreshes its plugin-created relations, and a new **Preferred applications** dialog prevents background plugins from hijacking double-clicks.

**SEN (Semantic Extensions Native)** runs on **Haiku R1/beta6 nightlies (x86_64), from hrev60402 on**, as Beta 10 did. If you already have Beta 10 installed, `pkgman update` upgrades your system (see *Upgrading from Beta 10* below).

## Retracted, Corrected, and Replaced Papers

A paper can be corrected, superseded, or withdrawn years after it lands on your drive. *SEN Papers* and **Paperboy** now surface post-publication notices right where you read and cite:

* **Crossref, Retraction Watch & OpenAlex Checks**: When enriching a paper (*Check for retractions and corrections* in Paperboy settings, enabled by default), Paperboy queries **Crossref** (`updated-by` and `update-to`, incorporating **Retraction Watch** data) alongside **OpenAlex**. Whenever a post-publication notice exists, the completion notification leads with it (*"This work was retracted"*, *"was corrected"*, *"has a newer version"*, or *"has an expression of concern"*).
* **Searchable `Status` & Notice Relations**: The highest-severity state (`retracted`, `expression of concern`, `superseded`, or `corrected`) is recorded in the indexed **Status** attribute (`bibo:status`) on both the paper file and its **Reference**, ready to display as an Akita column or filter in queries. Each notice is materialized as its own **Reference** linked to the work via three new relations (with dedicated HVIF icons):
  * **Retraction** (*retracts* / *retracted by*)
  * **Revision** (*updates* / *updated by*, carrying the publisher's update label)
  * **Supersession** (*supersedes* / *superseded by*)
* **Clear Visual Warnings, Clean Titles**: A retracted work is labeled **`<title> (retracted)`** in Reference file names (and renamed paper files), relation windows, and *Open related* menus, and **Shoji** overlays a red **RETRACTED** stamp across its preview image. The work's bibliographic title (`dc:title`) stays untouched—stripping publisher-prepended *"RETRACTED:"* prefixes—and retraction notice files are named cleanly after the work without repeating *"Retraction:"*.
* **Retracted Works in Citations**: When resolving a paper's citations, Paperboy batch-checks cited DOIs against OpenAlex (up to 50 DOIs per request). Cited works that have been retracted are marked with *(retracted)* directly in the *Open related → Citation* menu, receive `bibo:status` upon materialization, and are tallied in enrichment notifications.

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/shoji-retracted-paper.png" alt="A retracted Reference in Shoji showing the red RETRACTED stamp across its page preview, page count caption, and linked publication" width="640">

## SEN Hashi & Creative Works: What a Work Is Based On

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/hashi-logo.png" alt="SEN Hashi logo: three linked Noh masks representing one story across different forms" width="128">

Stories cross media constantly—a film adapted from a novel, a stage play turned into an opera or radio drama, a novelization of a movie. The new **SEN Hashi** navigator (*Hybrid Adaptation & Semantic Hyperlink Integrator*, `sen_plugin_work_navigator`—from 橋, *hashi*, a bridge) traces those lineages lazily on demand:

* **The `Adaptation` Relation**: Connects derivative and source works via *based on* / *adapted as* (`schema:isBasedOn`, `bf:hasDerivative`), recording the specific adaptation kind (*film adaptation*, *stage adaptation*, *radio adaptation*, *game adaptation*, *novelization*, *remake*, and more).
* **Identifier-First Wikidata Lookup**: Hashi never guesses from titles. Starting from the external identifiers stored in `schema:sameAs` by **Akari** (Wikidata, TMDB, IMDb) and **BERT** (OpenLibrary, Wikidata), it resolves the work's Wikidata item, follows *based on* (`P144`), and classifies each source work through Wikidata's class hierarchy and form of creative work (`P7937`).
* **On-Demand Library Works**: Right-click an enriched film or book and choose **Open related… → Adaptation**. Works already on your computer link immediately across BFS volumes; works you don't own yet appear directly in the menu with their semantic icon and publication year, materializing in your Library (complete with title, year, and `schema:sameAs` identifiers ready for *Enrich*) when opened or viewed as a relation folder. Once materialized, the source work lists its local adaptations under *adapted as*.
* **New `Creative work` Ontology (`sen_ontology_creative_work`)**: Introduces dedicated semantic entity types—each with its own HVIF vector icon—for **Play**, **Theatrical Production**, **Theater Event**, **Music Composition**, **Radio Play**, and **Video Game** (with human-readable *New → Creative work* templates, falling back gracefully to **Book** when the optional ontology is not installed).

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/akita-open-related-adaptation.png" alt="Choosing Open related → Adaptation on Crouching Tiger, Hidden Dragon in Akita to reveal the 1941 novel it is based on" width="640">

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/akita-adaptation-relations.png" alt="The Adaptation relations window in Akita showing Kind (film adaptation), Label (based on), and Wikidata provenance" width="640">

## Portable Graph: RDF Export & Import

Your personal knowledge graph is never locked inside a single machine or file system. SEN can now export and import entire workspace contexts as standard linked data:

* **N-Quads & JSON-LD 1.1 in the Deskbar**: Choose **Context → Export…** or **Context → Import…** from the SEN Deskbar menu to exchange data as **N-Quads** (`.sen.nq`) or flattened **JSON-LD 1.1** (`.sen.jsonld`, with ontology prefixes in `@context` for seamless interoperability with `rdflib`, SPARQL stores, and linked-data tools).
* **Attributes, Relations, Annotations & Optional File Bytes**: Export your active context or any selection of contexts. Exports capture entities (`urn:sen:<TSID>`), typed attributes, relations, **Web Annotations** (`SEN:annotations` highlights, comments, and bookmarks serialized as nested `oa:` nodes), required ontology metadata (`owl:Ontology`, `rdfs:Class`), and `prov:Activity` provenance. Tick **Include the content of the files** to bundle underlying documents alongside the graph in `<export>.files/<sha256>`, deduplicated by SHA-256 content hash.
* **Safe, Merge-Friendly Import & Ontology Verification**: Import auto-detects N-Quads or JSON-LD (including common external JSON-LD `@graph` documents) and targets the current context, an existing context, or a newly created context. Existing files with a matching `SEN:ID` are never overwritten—only missing attributes are completed—while **Topics** and **Labels** merge cleanly by name and optional `.files` payloads are verified against their SHA-256 checksums on restore. Before importing, SEN checks every ontology referenced by the dataset and offers a one-click **Install…** button (`pkgman install`) if any ontology package is missing or outdated.

## Interactive Graph: Node Thumbnails & Sync with Akita

* **Circular Node Thumbnails**: Zooming into the graph window now reveals each entity's thumbnail—book covers, movie posters, paper title pages, portraits, and institutional seals—as a crisp circular preview framed in its semantic type color (toggled together with hover cards via **Preview**, and software-scaled to avoid an `app_server` alpha-bitmap scaling crash).
* **Two-Way `Sync with Akita`**: Enable **Sync with Akita** in the graph toolbar (remembered across sessions, replacing the meta-level *Ontologies* checkbox) to pair visual exploration with file browsing:
  * **Akita → Graph**: Selecting a file in Akita selects and centers its node in the graph; selecting multiple files or opening a folder highlights and fits those nodes into view while dimming unrelated ones.
  * **Graph → Akita**: Clicking a node in the graph opens its containing folder in Akita with the file selected, respecting Akita's single-window preference.

## Shared Topics, Shoji Page Stacks & Desktop Polish

* **Shared Topics for Books and Movies**: **BERT** now converts cleaned OpenLibrary book subjects (filtering out store tags, award noise, and library codes) into **Topic** entities, and **Akari** converts movie genres into **Topics** (*Make topics of the genres* in Akari settings). Books, films, and scientific papers now meet naturally inside the same context-scoped Topic classifications. BERT also records OpenLibrary work URIs in `schema:sameAs` while preserving existing links.
* **Page Stacks, Page Counts & Citation Tooltips in Shoji**:
  * Multi-page PDFs and their References render as a layered **stack of sheets** in Shoji's preview stripe with a page-count caption underneath (`schema:numberOfPages`, e.g., *"12 pages"*), expanding into a soft-shadowed sheet stack when clicked.
  * **Citations** becomes an active link as soon as citations can be resolved from a local publication, with a hover tooltip breaking down outgoing cited works, incoming citing works, and how many of each are available locally.
* **Paperboy Thumbnail Sizes & Vector Icon**: Paperboy adds a **Thumbnail size** setting (*Small* `320 px`, *Medium* `640 px`, or *Large* `800 px` by default) and sports a new HVIF application icon drawn from the Paperboy emblem.
* **Preferred Application Prompt**: When installing an ontology or plugin causes Haiku to assign a headless SENSEI plugin as the preferred handler for a semantic type, SEN automatically opens a **Preferred applications** dialog so you can choose **Shoji** (or another viewer) for affected types with one click.
* **Deskbar Menu Layout**: **Settings** now sits in the final section of the SEN Deskbar menu right above *About* and *Quit*.

## Bug Fixes

* **Clean, Idempotent Re-Enrichment**: Manually re-enriching a file now removes the relations previously created by that plugin (at both ends—and across authorship, source institutions, and topic associations on a paper's Reference, while keeping its publication links) before writing fresh ones. User-created relations are untouched, and a snapshot restores the prior relations automatically if a lookup fails or the network is unavailable.
* **Re-Offering Deleted Lazy Relation Targets**: Permanently deleting a materialized target of a lazy relation (such as a cited Reference or an adapted work) now clears the cached resolution so *Open related* offers the item again.
* **Dates Before 1970 in Shoji**: Fixed date fields displaying pre-1970 dates (negative Unix timestamps) as `01.01.1970`.
* **Single-Font PDF Title Extraction**: Paperboy now requires a first-page heading to be distinctly larger than surrounding body text before treating it as a document title, preventing false titles on uniform-font pages.
* **Shoji in *Open With* & Deskbar**: Shoji now declares `application/octet-stream` support so it appears reliably in *Open with…* menus, and its SEN Deskbar launch link works again.

## Packages

* **Core & UI**: `sen_core` (`1.0.0~beta11-16`), `akita` (`1.0.0~beta11-5`), `shoji` (`1.0.0~beta11-26`), `sen_oni` (`1.0.0~beta11-4`).
* **Plugins (`sen_plugins` `1.0.0~beta8-6`)**:
  * **New**: `sen_plugin_work_navigator` (SEN Hashi, `0.1.0~beta1-4`).
  * **Updated**: `sen_plugin_paperboy` (`0.1.0~beta7-58`), `sen_plugin_book_enricher` (BERT, `0.1.0~beta6-5`), `sen_plugin_movie_enricher` (Akari, `0.1.0~beta7-5`).
* **Ontologies**:
  * **New**: `sen_ontology_creative_work` (`0.1.0-4`).
  * **Updated**: `sen_ontology_papers` (`0.1.0-55`), `sen_ontology_core` (`0.1.0-47`), `sen_ontology_books` (`0.1.0-37`).

## Upgrading from Beta 10

Stop SEN services before updating packages, then start them again:

```sh
sen stop
pkgman update
sen start       # Akita will prompt to restart automatically if running
```

If you installed individual plugins instead of the `sen_plugins` meta-package, install Hashi (which also pulls in `sen_ontology_creative_work`) with:

```sh
pkgman install sen_plugin_work_navigator
```

First-time installation? Add the package repository and install the suite on any BFS volume (Haiku R1/beta6 nightly `hrev60402` or newer):

```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho
```
along with your desired `sen_ontology_*` packages.

## Known Limitations

* **Point-in-Time Retraction Lookup**: Retraction and correction notices are checked when a paper is enriched; enrich a paper again later to re-check its status. (arXiv- and Zenodo-only DOIs are not registered with Crossref update feeds.)
* **Adaptation Lookup Direction**: Hashi queries what an enriched work is *based on* (`P144`). Source works list their adaptations (*adapted as*) once those adaptations have been resolved from the derivative work's side, so enrich and inspect the film or adaptation first.
* **RDF Container Packaging**: Built-in exports write standard N-Quads (`.sen.nq`) or JSON-LD (`.sen.jsonld`) plus an optional `.files` content directory; packing N-Quads into a single `.gts` archive is handled by the standalone `gts` tool.
* **Filesystem & System**: Requires BFS volumes and Haiku nightlies `hrev60402` or newer.

## What's Next

* **Journal Entries**: Daily notes created from templates and woven natively into your semantic graph *(moved from Beta 11)*.
* **Meditative Flow Mode**: An ambient, contemplative motion mode for exploring your graph.

## Support the Project

If you enjoy native semantic computing on Haiku, please consider clicking the "Support" button in the About dialog or contributing directly via [SEN Labs Liberapay](https://liberapay.com/sen-labs/).

## Feedback & Community

Discussions, bug reports, and ideas are always welcome on the [Haiku Community Forum](https://discuss.haiku-os.org/) and at [SEN Laboratories on GitHub](https://github.com/sen-laboratories).
