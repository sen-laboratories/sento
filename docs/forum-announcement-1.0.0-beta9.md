# SEN 1.0 Beta 9 "Sofia": Institutions, Accounts, and the Research Graph

Places arrived in Beta 6, people and ambient location in Beta 7, and time and events in Beta 8. **SEN 1.0 Beta 9** connects them into a living **research graph** and brings **online identities** right to the file system: introducing **Institution** entities and the **SEN Campus** enricher, full **paper → author → institution** provenance in **Paperboy**, standalone **Account** entities with crisp vector service icons, two-column entity forms in **Shoji**, and major everyday polish across **Akita**, **SEN FileTypes**, and **Check & Repair**.

As always, SEN runs natively on **Haiku R1/beta6 nightlies (x86_64)** (from `hrev60299_1` onward) and stores every piece of semantic knowledge directly inside native BFS file attributes.

---

### Institutions & SEN Campus: Where Knowledge Is Made

Universities, research institutes, libraries, and museums are now first-class **Institution** entities (`schema:ResearchOrganization`), powered by the new **SEN Campus** enricher (`sen_plugin_institution_enricher`):

* **ROR & OpenAlex Lookup**: Choose *Enrich* on an Institution file to resolve it by **ROR ID** or name using the Research Organization Registry's affiliation matcher—so author-written names like *"Vienna University of Technology"* find *TU Wien* right away. SEN Campus then queries **OpenAlex** (sharing Paperboy's polite-pool email and API key) to pull in publication and citation counts, top research topics, acronyms/aliases, institution types (*Education*, *Funder*, etc.), and external identifiers.
* **Parent Hierarchies**: Parent organizations are automatically created in your Library and linked via **Part Of** (with optional child faculties/units via `--units <n>`).
* **Coats of Arms, Seals & Logos**: Fetches square-friendly emblems and seals from **Wikidata** and **Wikimedia Commons**, storing them as the file's thumbnail alongside full Commons source URL, license, and author credit attributes—without overwriting the file's native HVIF type icon.

![University of Cambridge in Shoji's two-column Institution form, complete with coat of arms, ROR ID, works, citations, and topics](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-institution-logo.png)

![Enriched institutions in Akita icon view displaying Wikimedia Commons seals and logos](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/campus-icon-view-logos.png)

---

### Paperboy: Papers → Authors → Source Institutions

Dropping a scientific PDF onto **Paperboy** now maps the entire institutional trail behind the research:

* **Author Affiliations**: Author institutions from OpenAlex and ORCID become **Institution** entities, linked to each researcher via **Affiliation** (complete with ORCID employment dates, role, and department).
* **Source Institutions**: A new **Source Institution** relation (*"produced at"*) connects papers directly to the institutions named on the work—and even infers them from ORCID positions active on the paper's publication date when OpenAlex lists none.
* **Confidence & Cross-Volume Matching**: Relations carry an aggregated **confidence score** (`0.0`–`1.0`) across co-authors, and ORCID/ROR lookups span **all mounted BFS volumes** (skipping the Trash) so you never get duplicates across drives.

![Navigating from a scientific paper to its Source Institutions in Akita](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-paper-source-institution.png)

---

### Online Accounts & Two-Column Forms

Online profiles graduate from plain URL text into standalone **Account** entities (`foaf:OnlineAccount`) linked via *holdsAccount*:

* **Native Service Icons**: Account files (`Ada Example (Bluesky)`) sit right beside the person and carry crisp HVIF vector icons for **Bluesky, GitHub, Mastodon (Fediverse), Matrix**, and **X**.
* **Robin & Shoji Integration**: **Robin** creates Account files automatically when enriching a person, or you can add one anytime via *Add account…* in Shoji (or `robin --account <handle-or-url>`). Your chosen service is always respected, with a friendly check if a handle looks unusual for that platform.
* **Two-Column Layouts & Smart Names**: Shoji now presents **Person** and **Institution** forms in two clean columns—fields on the left, interactive lists on the right. Typing a *Full name* fills in *First* and *Last name* automatically, and Haiku's legacy People file type is now labeled **Contact** so it stands cleanly apart from SEN's **Person** entity while sharing `META:nickname`.

![Two-column Person form in Shoji with online Accounts and service icons](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/shoji-person-two-columns.png)

![Person and standalone Account files with vector service icons in Akita](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-person-accounts.png)

---

### Unified Lists in Shoji & Everyday Polish in Akita

* **One List Experience Everywhere (Shoji)**: Every list in Shoji—attributes, accounts, and the message inspector—now behaves identically: click to select, double-click to open (or add in empty space), slow-click or press `Space` / `Cmd+E` to edit inline, and right-click for a unified **New… / Open / Edit / Delete** menu. Forms scroll smoothly when resized smaller than their content, every field has a concise ontology-driven tooltip, and clicking **Semantic Type** jumps straight to SEN FileTypes.
* **Add to Library (Akita)**: Right-click any entity and choose **Add to Library** to file it into any workspace context—with your active context in **bold** and contexts that already hold it dimmed.
* **Shift for Open With**: *Open* and *Open with…* share a single menu slot that flips live when you hold `Shift`.
* **Trash Preserves Relations**: Moving files to the Trash keeps all relations intact until permanent deletion, while hiding trashed items from live menus.
* **Thumbnails Where They Shine**: Icon views showcase coats of arms and portraits, while list views keep crisp semantic type icons for fast scanning (image files keep thumbnails everywhere).
* **Bold Indexed Attributes (`Get Info` & `SEN FileTypes`)**: Resizable *Get Info* attribute columns and *SEN FileTypes* now highlight **BFS-indexed (searchable) attributes in bold**, add attribute description tooltips, and link a file's *Kind* straight to FileTypes.
* **Self-Healing Copies & Indices**: Copying a semantic file via Tracker or `cp` automatically gives the copy its own fresh `SEN:ID` via live attribute watching, and **Check & Repair** (`sen repair`) now detects and rebuilds damaged BFS indices on the spot.

![Add to Library context submenu in Akita](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/akita-add-to-library.png)

![Get Info in Akita showing resizable columns and BFS-indexed attributes in bold](https://raw.githubusercontent.com/sen-laboratories/sento/main/docs/images/beta9/get-info-institution-indexed-bold.png)

---

### Upgrading from Beta 8

Stop SEN services while updating packages, then restart them:

```sh
sen stop
pkgman update
sen start       # Akita will offer to restart automatically if running
pkgman install sen_plugin_institution_enricher
```

Updated ontologies install automatically on startup, and running **Check & Repair…** once from the SEN Deskbar menu is recommended to verify all BFS indices.

New to SEN? Add the repo and grab the suite:
```sh
pkgman add-repo https://kiri.sen-labs.org/x86_64
pkgman install sen_core sen_plugins akita sen_filetypes shoji basho sen_plugin_institution_enricher
```
along with your favorite `sen_ontology_*` packages. Requires a Haiku **nightly from hrev60299_1 onward** on BFS volumes.

---

**Links:** [Release Notes](https://github.com/sen-laboratories/sento/releases/tag/v1.0.0-beta.9) · [Source Code](https://github.com/sen-laboratories) · Package Repository `https://kiri.sen-labs.org/x86_64` · Support SEN Labs on [Liberapay](https://liberapay.com/sen-labs/).

Give **SEN Campus** and the new two-column forms a spin—and let us know which research or desktop workflows you're connecting next!
