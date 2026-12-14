# SEN 1.0 Beta 11 "Sofia": Retractions, Adaptations, and a Portable Graph

![SEN 1.0 Beta 11: Retractions, Adaptations, and a Portable Graph — Semantic Extensions Native for Haiku](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/feature-beta11.png)

Beta 10 connected works to one another through citations and bibliographies. **SEN 1.0 Beta 11** tells you what happened to a paper after it was published, traces creative works across media, and lets your semantic graph travel anywhere as standard RDF.

As always, SEN runs natively on **Haiku R1/beta6 nightlies (x86_64, `hrev60402` or newer)** and stores attributes and relations directly in BFS.

---

### Retracted, Corrected & Replaced Papers

Enriching a paper with **Paperboy** now checks **Crossref** (including **Retraction Watch**) and **OpenAlex** for post-publication updates—leading the notification whenever a work was retracted, corrected, superseded, or received an expression of concern:

* **Status & Notice Relations**: Writes a searchable **Status** (`bibo:status`) to the paper and its **Reference**, and links each notice as its own Reference via **Retraction** (*retracts*), **Revision** (*updates*), or **Supersession** (*supersedes*).
* **Visible Everywhere, Clean Titles**: Retracted works appear as **`<title> (retracted)`** in file names, menus, relation folders, and cited-work lists—and carry a red **RETRACTED** stamp across their preview in **Shoji**—while keeping `dc:title` clean.

![A retracted Reference in Shoji with the red RETRACTED stamp across its preview](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/shoji-retracted-paper.png)

---

### Meet SEN Hashi: What a Work Is Based On

<img src="https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/hashi-logo.png" alt="SEN Hashi logo: three linked Noh masks" width="96">

Right-click an enriched movie or book in **Akita** and choose **Open related… → Adaptation**. The new **SEN Hashi** navigator (`sen_plugin_work_navigator`) follows external identifiers (`schema:sameAs`)—never guessing by title—to query **Wikidata** for the novels, plays, or other works behind it. Works you don't own yet appear right in the menu and materialize in your Library on demand, backed by the new optional **Creative work** ontology (**Play**, **Theatrical Production**, **Theater Event**, **Music Composition**, **Radio Play**, and **Video Game**, each with its own HVIF icon).

![Choosing Open related → Adaptation on a film in Akita to reveal the novel it is based on](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta11/akita-open-related-adaptation.png)

---

### Portable RDF Graph, Live Graph Sync & Desktop Polish

* **RDF Export & Import**: Choose **Context → Export…** or **Import…** in the SEN Deskbar menu to move contexts in and out as **N-Quads** (`.sen.nq`) or **JSON-LD** (`.sen.jsonld`)—including attributes, relations, **annotations**, and optional SHA-256-verified file contents, with non-destructive merging and one-click missing-ontology installation.
* **Graph Thumbnails & `Sync with Akita`**: Zoom in on the interactive graph to see circular thumbnails inside nodes, and toggle **Sync with Akita** so selecting files or folders in Akita and clicking nodes in the graph follow each other in both directions.
* **Shared Topics, Page Stacks & Fixes**: **BERT** and **Akari** now create **Topics** from book subjects and movie genres (shared with papers); **Shoji** renders multi-page papers as layered sheet stacks with page counts, adds richer **Citations** tooltips, and fixes pre-1970 dates; **Paperboy** lets you pick thumbnail sizes (`320` / `640` / `800 px`); SEN prompts for **Preferred applications** whenever a plugin claims a semantic type; re-enriching cleanly refreshes prior plugin relations; and permanently deleted lazy-relation targets are offered again.

---

### Upgrading & Installing

```sh
sen stop
pkgman update
sen start       # Akita will offer to restart automatically if running
```

*(Installed plugins individually instead of `sen_plugins`? Add Hashi with `pkgman install sen_plugin_work_navigator`.)*

New to SEN? Add the repo and install the suite on any BFS volume:
```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho
```

**Up next:** Template-driven **Journal entries** woven into your graph *(moved from Beta 11)* and a **meditative flow mode** for the graph.

**Links:** [Release Notes](https://github.com/sen-laboratories/sento/releases/tag/v1.0.0-beta.11) · [Source Code](https://github.com/sen-laboratories) · Package Repository `https://kiri.sen-labs.org/x86_64` · Support SEN Labs on [Liberapay](https://liberapay.com/sen-labs/).
