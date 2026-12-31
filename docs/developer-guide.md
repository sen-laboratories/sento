<!--
SPDX-License-Identifier: MIT
SPDX-FileCopyrightText: 2026 SEN Labs e.U.
-->
# SEN developer guide

How SEN works inside, and the rules for extending it. Written from the review of the whole code base in October 2026; where the code
does not yet follow a rule, the text says **Target** (what it will be) and **Today** (what the code does).

## 1. Principles

- **The file system is the single source of truth.** Everything SEN knows about a file is in the attributes of that file (and of
  the MIME database for types). There is no SEN database. Applications are *visitors*: they exchange state through attributes.
- **Loose coupling through messages and queries.** `sen_server` is the only process that touches relation data; Tracker/Akita,
  applications and plugins talk to it with `BMessage`s. Plugins are found at runtime with a `BQuery` for their signature
  (`application/x-vnd.sen-plugin.*`) and a check of their feature attributes: there is no plugin registry.
- **Relations are native.** A relation is a typed, labelled link between two files (entities). It is stored with the source file,
  and the other end is found by query.
- **Standards first.** Names, selectors and identifiers come from established vocabularies (Dublin Core, schema.org, W3C Web
  Annotation), see the metadata skill (`haiku-agent-skills/skills/haiku-metadata-schema`).
- No backward compatibility until 1.0.

## 2. Components

| Repo | Role |
|------|------|
| `sento` | the SEN API: headers for constants, message codes and shared helpers (this guide) |
| `sen-core` | `sen_server`: relation handling, plugin invocation, classification/config, `create-sen-indices.sh` |
| `sen-oni` | ontologies: MIME types for entities, relations and plugins as `.rdef`, installed by `oni.sh` (to be generated from a LinkML schema) |
| `sensei` | plugins: extractors, navigators, enrichers (and later identifiers) |
| `senryu` / `akita` | Tracker with SEN menus (`src/kits/tracker/*Sen*`); Akita is the later standalone fork |
| `shoji` | template-based entity editor, reads the same attributes |
| `senpai` | rule-based reasoning, later AI (not part of the release) |

```mermaid
flowchart LR
  subgraph OS["Haiku OS"]
    BFS[("BFS: attributes,<br/>indices, queries")]
    MIME["MIME database:<br/>types, attribute info,<br/>relation configs"]
  end
  subgraph SEN
    SENTO["sento: constants, message API,<br/>TSID, Web Annotation"]
    ONI["sen-oni: ontologies,<br/>LinkML schema, generated rdef"]
    SERVER["sen_server (sen-core)"]
    subgraph SENSEI["sensei plugins"]
      EXT["extractors"]
      NAV["navigators"]
      ENR["enrichers / identifiers"]
    end
  end
  subgraph UI["User interface"]
    TRK["Tracker / Akita:<br/>menus, relation views"]
    APP["Applications: Toji, Shoji, ..."]
  end
  ONI -. installs types .-> MIME
  SERVER -.-> SENTO
  TRK -.-> SENTO
  APP -.-> SENTO
  EXT -.-> SENTO
  NAV -.-> SENTO
  TRK -- "BMessage: get / add / remove / update relations" --> SERVER
  APP -- BMessage --> SERVER
  SERVER -- "read/write attributes, BQuery<br/>SEN:ID, SEN:TO, SEN:META" --> BFS
  SERVER -- relation configs --> MIME
  SERVER -- "BQuery plugin type + feature,<br/>launch, B_REFS_RECEIVED" --> EXT
  EXT -- "reply: relation tree" --> SERVER
  TRK -- "materialized relation files<br/>(temporary folder)" --> BFS
  TRK -- "open relation target<br/>(preferred app of the type)" --> NAV
  NAV -- "go to place: page, range, ..." --> APP
```

### 2.1 The graph and the helpers of sento

The graph window of the server (`sen-core`: `src/graph/GraphData`, `src/ui/GraphWindow`) is made of a few parts that other programs can use:

- **`SenGraph.h`** (sento, plain C++, no Haiku API, tested on every platform in `tests/SenGraphTest.cpp`): `sen::graph::Graph` with the nodes (`SEN:ID`, name, group), the edges (a relation in one direction, or
  both: the two directions of a relation are one reciprocal edge with both labels), the force layout (`Layout()`: Fruchterman and Reingold, every connected part by itself, the parts packed in rows,
  deterministic) and a second, circular layout (`Layout(LayoutKind::kCircular)`: arcs by type, curves bundled between them, names outward; `EdgeCurve()` and `RadialLabels()` are used by the view and by `ToSvg()`), the filters (`Filtered(withMeta, withUnconnected, withOntologies)`, where a node is an ontology if its file has the ontology type `application/x-vnd.sen-labs.ontology`; `Subgraph()`, `Neighborhood()`, `InducedNeighborhood()` for a folder or a selection) and the SVG writer (`ToSvg()`). With `SvgOptions` the writer draws a *view*: its size, zoom and shift, the selection
  (emphasised, the rest dimmed) and the labels that the view decided to show, so that a view and its SVG are the same picture. The palette (`PaletteFor()`, light or dark) and the sizes are shared.
- **`SenStripeDialog.h`, `SenAbout.h`, `SenChoice.h`, `SenVersion.h`** (sento, Haiku, header only): the windows of SEN have one look, the dark stripe with a picture across its edge. `StripeDialog` is the window,
  `AboutDialog` an About window (with `AddContent()` and `AddButton()` for a link or a button of the program), `sen::ShowAbout()` the About window of a plugin from its version resource.
  `ChooseCandidate()` (`SenChoice.h`) is for plugins that look something up and get **more than one answer** (a book from OpenLibrary, a paper from arXiv or ResearchGate): the plugin describes each answer as a
  `sen::Candidate` (title, subtitle, detail, source, and a `score` from 0 to 1 that says how good it is: the plugin knows what that is) and the window shows them, the best first, with the score as a bar and the source
  on the right, and waits for the choice (the index in the caller's list, -1 for a cancel). It is made for the thread of a plugin: the window has a thread of its own and Alt+Q cancels. While it waits, the application
  thread of the plugin does not answer messages (scripting of its windows does not work then). `tests/vm/ChoiceTest.cpp` shows it and takes `hey` commands (cancel, choose). The version of a program is
  `sen::VersionText()` of the version resource, `1.0.0-beta.4` (see the skill *haiku-packaging-release*).
- **Enriching files: ask the server (`sen::cmd::kEnrichRefs`)**. A client (Akita, a script) that wants files enriched sends the server `refs`, and `wipe` and `auto` if it wants: the **server** chooses the plugin, the enrichment
  plugins (found by their application signature, so packaged plugins as well) whose `file_types` resource says that they handle the type of the file. **Each plugin is started once, with all of its files** (`refs`), so that it
  can keep to the limits of a service across them; a plugin goes through a list with `sensei::ForEachFile()` (`sensei/common/FileList.h`), as if each file had been asked for alone. A file that no plugin
  handles is told to the user with a notification, and the reply says `B_NOT_SUPPORTED`; the `refs` of the reply are the files that a plugin was found for. A plugin for PDFs does not get a book, and a client never looks for plugins itself. Plugins say what they did with a
  **notification** (`sensei/common/Notice.h`), not with a dialog that blocks them.
  - **`SEN:quiet`** (`sen::key::kQuiet`): nothing is asked and nothing is told on the screen (no dialog, no notification; the best match is taken), and no relations are removed first. A list alone does not mean quiet: *Enrich* for
    several selected files in Akita keeps its notifications and choices.
  - **`SEN:context`** (`sen::key::kContext`, one for each): what the plugin makes of the files goes into these contexts instead of the current one. New files are made in the Library of the context; with several, in the default Library
    (`~/Library`), and they are associated with all of them. A file that is there already in one of those Libraries is used again and put into the contexts as well. A plugin gets this through `sensei::ForEachFile()`
    and hands it on with `sensei::PassOn()` when it asks for a further enrichment (`sen::contexts::Targets()`, `SenContexts.h`).
  - **`reply_to`** (`sensei::key::kReplyTo`, a `BMessenger`): the plugin sends it one message for each file (`sensei::cmd::kResult`: `refs`, `result`, `SEN:detail`), and the server one with `SEN:enrichDone` and the `refs` when a plugin has ended.
- **`SenEntityCard.h`** (sento, Haiku, header only): a small read-only **card** that a view draws over itself with a translucent background (`B_OP_ALPHA`; Haiku has no translucent
  windows, but a view can draw so that what is below shows through). `Load(ref)` reads the thumbnail (else the icon), the title (`dc:title` or `META:name`, else the file name) and the values that the file has; **which**
  attributes, in which order and under which labels is what the Shoji template of the MIME type says (`shoji/templates/<type>/template.view` of the data folders; the controls are named after the attributes), without
  a template the viewable attributes of the attribute info. Lists are shown as simple CSV and cut in the middle if they are too long. A card can also be filled by hand (`SetTitle()`, `SetPicture()`, `AddRow()`): the
  graph does that for a relation (its icon and label). `SetFooter()` adds a line at the bottom (the number of relations or targets). `Frame()` says where the card is, so that the view knows when the mouse is on it
  (and `Draw(..., highlight)` lights it up a little), `Align` puts it above or below its anchor so that a line does not run under it. The graph of SEN shows the card of what is under the mouse ("Preview" in its window);
  a click on the card does what a double click on the object does.
- **List values: `SenList.h`, `SenAttrInfo.h`** (sento; the first is plain C++ and tested on every platform in `tests/SenListTest.cpp`): an attribute can hold a **list in one string** (authors, subjects, the groups of a person).
  Storage and representation are separate: the file keeps `Andy Hunt,Dave Thomas`, a program that knows it is a list shows the values one by one (Shoji does). The attribute info of the MIME type says so: `SEN:is_list`
  and the one character `SEN:list_separator` (written by the ontology installer from the schema: `is_list: true` in the annotations of the slot, the separator is `,` unless `list_separator` says otherwise; a comma
  is what Haiku's People uses in `META:group`); `sen::ListConfigOf(attrInfo, name)` reads it. The values are split and joined as in CSV: blanks around a value do not belong to it, a value in quotes (`"..."` or `'...'`) is
  taken as it is (`"Hunt, Andy",Dave Thomas`), the other kind of quote is an ordinary character inside, a backslash escapes the closing quote and the backslash, empty values are no values. `sen::list::Join()` puts a value
  in quotes only if it has to, so `Split(Join(v, c), c) == v` and plain lists look the way people always wrote them. A schema can also describe a type of the system (an `overlay: true` class, e.g. `application/x-person`
  of People): only its attribute info is written, to the user's MIME database, where it adds to the type of the system.
- **`SenLookup.h`** (sento, Haiku): besides the targets of relations, the functions for types: `TypeOf(node)` is the semantic type (`META:TYPE`) of a file, else its MIME type; `TypeOfDatabaseEntry(ref)` tells which type a
  file of the MIME database stands for (such a file has no type of its own, it has its type as `META:TYPE` and is named like the subtype, and the type system says that the type is installed: the folder of the database
  is not parsed); `NameOfType(type)` is the type in words ("Music album").
- **`GraphData`** (sen-core) reads the graph from the disk without the relation handler: a query for `SEN:ID` on all volumes gives the nodes, the lists `SEN:TO` and `SEN:META` of each file the edges, and the labels and
  types of the relations come from the attributes `SEN:REL:*` of the source (see 3.2). `tests/vm/graph.sh` checks it on a live system without the server.
- **Messages.** `sen::cmd::kUiOpenGraph` (`'SUgr'`) opens the window, with `refs` it is centred on that file (a folder or several refs: the window shows only those objects and their neighbours); without, the server asks Tracker for the selection with `sen::cmd::kGetSelection` (`'STgs'`, answered by Akita
  with the selected files of its active window; stock Tracker does not know it). In Akita, SEN key + double click on a file, a folder or a selection sends `kUiOpenGraph`. `kOpenRelationsOfType` is what a double click on a line sends to Akita.
- **Setting.** `sen::key::kDarkMode` (`SEN:darkMode`), a bool in `sen.settings`, for the windows of SEN that have a light and a dark look; not there means that the colours of the system decide.
- **Testing a server next to a running one.** The Deskbar loads the knot as an add-on from the file of the server: a second server of another version would put a second image of the same classes into the Deskbar. A server that
  is started for a test sets `SEN_NO_DESKBAR=1` and leaves the Deskbar alone.

### 2.2 Scripting the server, and SEN Flow

`sen_server` has the scripting suite `suite/vnd.sen-labs.sen-server` (`sen-core/src/server/Scripting.*`): `GET Attributions` (Markdown: of objects by ref, of an export file, or of contexts) and `DO Export` (path, context, format, creator, license, restricted, private, content, overwrite).
A program that needs one of the two asks the server for it and does not read the exchange formats itself. `hey` cannot write `Export of x with y=z` for a direct property: name the object (`DO Export /path with context=Demo`).

**SEN Flow** (`sen-core/src/flow/`) is a program of its own that flies through the graph with music; it reads the graph as the graph window does (`GraphData`). A movie is rendered by a second process of the program
(`--render <file> <seconds|all> [<width>x<height> [<fps>]]`, with `--theme`, `--cycle`, `--access public,restricted,private`, `--context <name>` (repeatable), `--since`, `--credits`), so the dialog
only builds its command line. `all` runs until every context was visited and its nodes shown. The end credits come from what the movie shows: Flow asks the server for the attributions of those objects.

## 3. The data model

### 3.1 Identity: `SEN:ID` and `SEN:TO`

These two are not relation attributes; they identify an object in the graph, and are the only attributes that must be indexed for it.
Their names are deliberately short because they exist on every linked file.

| Attribute | Type | Meaning |
|-----------|------|---------|
| `SEN:ID` | string | the file's identifier: a TSID (13 characters Crockford Base32, 42 bit ms since 2026-01-01, 10 bit machine, 12 bit counter), as an IRI `urn:sen:<tsid>`. Created on first linking. |
| `SEN:TO` | string | the `SEN:ID`s of the targets of **normal** relations of this file, comma separated. Queried as `SEN:TO == '*<id>*'` to find inbound relations. **Chunked:** BFS indexes only the first ~255 bytes of a string (verified: ids beyond about the 17th are not found), so a file holds at most 16 ids per attribute: `SEN:TO`, `SEN:TO:1`, `SEN:TO:2`, ... and an inbound query asks all indexed chunks. |
| `SEN:META` | string | Same for **meta** relations (classification *and* context, handled alike, chunked the same way). Keeps `SEN:TO` for normal relations and lets "what is labelled X" be one query.|

`SEN:TO` may also contain the pseudo target `_self` (the relation points to its own source), resolved when read.
Targets can be identified by `SEN:ID` (best, stable), `entry_ref` (stable on one device) or path (fragile).
Nested relations (3.3) are **not** listed in `SEN:TO`: they are resolved dynamically when their parent relation is resolved, down to a fixed depth
limit, so that the cost of a lookup stays bounded.

**Every chunk attribute must be indexed.** A query for an id asks all of them joined by `||`, and BFS silently ignores a branch without an index: measured with an id in the last chunk,
the query over `SEN:TO` ... `SEN:TO:7` found 5 files, with the indices of `:6` and `:7` removed it found 4, without an error and without being faster (`sen-core/tests/vm/perf.sh`). The
ontology creates all eight indices, the server checks them on every volume at start and on mount. The cost of the extra terms is small, because the indices of the higher chunks are nearly empty and
the time goes into the scan of the `SEN:TO` index (a wildcard on both sides cannot use the order of the index): 5,000 files, average of 20 runs:

| files | 1 attribute | 2 | 6 | 8 |
|-------|------------|---|---|---|
| realistic (96% of the files link 3 targets, 3% 20, 1% more) | 16.0 ms | 16.5 ms | 16.9 ms | 17.0 ms |
| extreme (30% of the files link more than 16 targets) | 20.3 ms | 26.7 ms | 30.9 ms | 31.4 ms |

The scan grows with the number of files that have a list (about 3 microseconds per 1,000 files and index): a graph of 100,000 linked files would need a few hundred milliseconds per lookup. If that becomes
a problem, the answer is not fewer chunks but a different lookup (e.g. a cache of the inbound ids in the server).

**Symlinks** are resolved: a symbolic link is the same object as its target, so relations of a file are found, shown and written the same way
through a link to it (traverse links when turning a path or ref into a node, before reading or creating a `SEN:ID`).

**Copies are new objects.** A copy (Akita, `cp -a`, a restored backup) is a new file with all the attributes of its original, among them its `SEN:ID`, and it loses its identity: `SEN:ID`, `SEN:TO*`, `SEN:META*` and `SEN:REL:*`
(other attributes, such as annotations, are about the content and stay). Which of two files is the copy is **never guessed** from times or inode numbers (Tracker gives a copy the creation time of its original in whole seconds, so it looks
older). `sen_server` watches all volumes that can be queried (`B_WATCH_NAME | B_WATCH_ATTR`): a copy is a node that it saw being created and that then gets a `SEN:ID` that the server did not write itself (`SenDuplicates.h`).
Two files that share an id without these events (copied while the server did not run) are only reported by *Check & Repair*: the user decides. Known limit: a move to another volume is a copy followed by a delete, and looks like a copy until the
original is gone.

### 3.2 A relation

A relation type is a MIME type below `relation/` (e.g. `relation/x-vnd.sen-labs.relation.docref`), defined in an ontology.

Stored on the **source** file as **one message attribute per relation type**, `SEN:REL:<type without "relation/">`:

```
SEN:REL:x-vnd.sen-labs.relation.docref   (B_MESSAGE_TYPE)
  <targetId> = { properties of relation 1 }
  <targetId> = { properties of relation 2 }      // several relations of one type to the same target are allowed
  <otherId>  = { ... }
```

Adding an identical property set twice is a no-op (`HasSameData`). Source and target of a relation are known from the materialized file
(`SEN:REL:ID`, `SEN:REL:TO`); a single relation is therefore identified by source, type and target. Only when there are **several property sets of one type
between the same two files** (several references to different pages of one document) each of them also gets a relation id (a TSID in its property message),
added when the second set is created, so that it can be updated or deleted individually. Properties are *not* individually queryable (they are nested
in the message): to search by property, the property must be a first-class attribute of a *materialized* relation file or of the entity.

**Target:** the property that locates a place in the target (page, text range, section, time) is a W3C Web Annotation target
(`oa:hasTarget` with `oa:hasSelector`, see the WebAnnotation code in Toji, `lib/WebAnnotation.h`). The relation types
`docref`, `textref`, and others translate it into flat attributes when a relation is shown as a file (section 5).

### 3.3 Relation flavors

Defined in the ontology resource `SEN:REL:CONFIG` of the relation type, in a message with the code `SEN_RELATION_DEFINITION` (`'SCrd'`) per direction:

| Flag | Meaning |
|------|---------|
| `SEN:bidir` (default **true**) | relations are always bidirectional unless declared otherwise: SEN writes the opposite relation to the target, using `SEN:inverse` for its label and properties. |
| `SEN:dynamic` | resolved at run time (by a plugin or a query), never stored, read-only. |
| `SEN:self` | reflexive: the relation lives *inside* the source file (headings of a document, includes of a source file, files of an archive). Resolved by `extract` plugins; Tracker shows these in a separate menu (currently "Open self...", to be called **"Open contained..."**). Self relations are what allow looking *into* a file. |
| `SEN:inverseOnly` | the relation is offered from the side of its target only: the relations of a file that say its forward direction (the label, *contains*) are not listed with its relations, the opposite one (*contained in*) is. For a relation whose forward direction is what the self relation of the file shows (*Open contained*), so that it is not there twice. Schema annotation `inverse_only`. |
| `SEN:materialiseAs` | an entity type (`entity/x-vnd.sen-labs.entity.event`): what an *item* of the relation stands for. A contained item is a place in the file of the source, not a file of its own; with this flag the plugin of the relation can make the entity (see "Items that are entities" below). Without it the relation file is what is kept (a deep link). Schema annotation `materialise_as`. |
| `SEN:lazy` | worked out once by the plugin of the type, the first time it is opened at a file, and **stored** (the citations of a paper: they do not change). Items that are no files yet are kept as *pending items* in the same attribute and become entities (`SEN:materialiseAs`) when they are opened (see "Lazy relations" below). Schema annotation `lazy`. |
| `SEN:relation` | config of the forward direction (label, ...) |
| `SEN:inverse` | config of the opposite direction (label, ...) |

Directions: outbound relations are stored on the source; inbound ones are found by query (`SEN:TO`), or, for bidirectional relations,
exist as an explicitly written opposite relation. **There is no separate direction flag**; what to show is decided by `bidir`, `self`, `dynamic`.

### 3.4 Meta relations: classification and context

Classification (labels, topics, collections, concepts) and context (a project, domain or life area) are modelled as relations of
the type `relation/x-vnd.sen-labs.relation.association` to special entities of the `classification/` supertype. They are **unidirectional**
(`SEN:bidir = false`): a label file would otherwise hold a link to every labelled file. The inverse ("what has this label") is resolved by
reverse query on `SEN:META`, except for links between two classification entities, which stay bidirectional. Handled in code, see
`GetCompatibleTargetTypes` and `SEN_ASSOC_RELATION_TYPE`.

A **context** is an object (`classification/x-vnd.sen-labs.entity.context`) with a `SEN:ID`, kept as a folder `~/config/settings/sen/contexts/<name>`, which also holds its classifications. Contexts are not nested; the default one is there from the start.

**Membership of a context is the association, not the folder.**

- A file belongs to a context if it has an association with its Context object (the id of the object in its `SEN:META`), and it can belong to **several**. Only Import targets one context at a time, and it adds an association without removing others;
  *Move to context* in Akita is the action that unlinks a file from the others.
- The folders of a Library are where new files go and keep them in order. They say nothing about membership: never decide it from a path.
- The **default** context is everything: nothing is associated with it. A context without a `SEN:ID` has no members yet.
- The classifications made in a context are kept in its `classifications` folder and are normally **not** associated with the Context object. Whoever shows or hands out a context takes them along from the members that carry them.
- Code that brings files into a context **associates** them: plugins with `ApplyStickyClassifications()` (sensei `common/EntityFile.h`), Import with `RelationHandler::Associate()`, which does nothing where there is an association already, however it
  was made (`AddRelationTx()` only drops a property set that is identical).
- Code that asks what is in a context **follows the association**: in the server `RelationHandler::AssociatedWith()` (the reverse lookup, used by Export), in Flow, which has only the graph, `flow::ScopeToContexts()` (`FlowScope.h`). The folder of a
  context is `SenConfigHandler::GetContextDir()`, which answers only for one that exists.

**Sticky classifications.** The classification supertype has the bool attribute `SEN:sticky` (`sen::attr::kSticky`; BFS cannot index a bool, so the sticky ones are found by a query for
`BEOS:TYPE == "classification/*"` and a look at the attribute: the server creates the index `BEOS:TYPE` on the volumes that lack it, see `EnsureIndices`). What the file manager makes is put into
the sticky classifications: it sends `sen::cmd::kClassificationApplySticky` (`refs`) for a new file (Tracker: `BPoseView::NewFileFromTemplate`), and the server relates each file to each sticky
classification by an association (`RelationSticky.cpp`). A relation that is added lists the sticky classifications in its properties (`sen::key::kClassifications`, SEN:IDs, not for the relations
of the ontologies and not for the associations themselves), so that relations can be filtered by context later. The user sets the attribute with Shift+click in the Deskbar menu (the Deskbar view tells the server how the key was held, `sen::key::kShift`, since the menu item
only sends its message). Contexts are handled alike (the menu clears the attribute of the other contexts when one is chosen or locked; the default one never sticks).

**Relation views.** Akita shows the relations of a file as folders of placeholder files below `<system temp>/sen`: `<SEN:ID of the source>/<menu path>/relation/<relation>/<target>`. The menu path is what the user
chose, with `_` for `/` (`all`, `all_Places`, the relation type, for a self relation the chosen item after it; a file without a `SEN:ID` is anchored by `i<device>_<inode>`, a selection of several files by
`common_<hash of their ids>`), so the same view of the same file is always the same folder: opening it again replaces it (`TrackerSenRelations::ViewId()` and `ClearView()`; `RelationFolders::Forget()` first, or deleting a
placeholder would remove its relation) and the temp folder does not fill with copies. A placeholder carries the type, `META:TYPE`, icon and properties of the file it stands for, so a query by type or date finds it as if it
were that file, and it does not go away when that file is thrown away. `sen::views::IsInRelationViews()` (`SenRelationViews.h`) is the one rule for "is only a picture": `sen::lookup::EntryForId()`, `sen::QueryAllVolumes()`, the
Deskbar menu and the plugins that look for entities (Paperboy, the place enricher, the spatial and temporal navigators, the calendar store) leave such files out.

**Deleting and the Trash.** A file that is moved to the Trash keeps its relations, just like it keeps its attributes: Akita asks nothing and the server is not told. They come back with it when it is restored, and go
when it is deleted for good (the Trash is emptied, or a delete on the spot). In between, a file in the Trash is **as good as gone** for everything that looks at relations: `sen::trash::IsInTrash()` (`SenTrash.h`) is the one rule;
`sen::lookup::EntryForId()`, `sen::QueryAllVolumes()` and `RelationHandler::QueryForUniqueSenId()` leave files in the Trash out (each has an `includeTrash` argument for what must reach them anyway: removing references, the
check of the indices, the other side of a relation that is removed), so menus, the graph, the counts and the enrichers (Paperboy looks for a person or paper that is there, not a thrown away one) do not see them, and the
relations to them lead nowhere until the file is restored. A clean-up of stale relations counts only what is gone for good.

What is deleted for good goes through `FSRemoveEntry()` in the file manager (`FSUtils.cpp`: the one place that removes a file or an empty folder when the Trash is emptied, a delete on the spot, or a file is replaced by a copy). It reads the `SEN:ID`
before the file is removed and, when that worked, tells the server `kRelationsRemoveReferences` (the id, and the entry that was deleted): the server removes every reference to the id from other files (`SEN:TO` and `SEN:META`:
the opposite side of bidirectional relations, one-way relations such as an affiliation, the associations with a context, topic or label), unless another file has the same id (a copy that is kept). The message is asynchronous and
not waited for; a server that is not running leaves the references behind, which **Check & Repair** finds (*references to deleted files*) and removes (it sends the same message for each id). A file without a `SEN:ID` costs one attribute read.

The only question is asked for what is deleted **on the spot** (`TrackerSenRelations::ConfirmDeletion`: Shift+Delete, or a volume without a Trash): a file that still has relations to files that are there, or that other files refer to
(a label, context or topic), is asked about once, with a button that shows the relations (`ShowRelationsInTracker`). Nothing is removed there any more: the relations go when the file is really deleted, so a user who cancels later loses nothing.
The Default context may never be deleted (`CanDelete`). Moving a *relation file* out of a relation folder, into the Trash or anywhere, is still the gesture for removing that relation (see 3.4).

### 3.5 Entities

Entities are files whose MIME type is below `entity/` (Book, Movie, Person, ...). Their attributes follow the naming rules below, with
established names (`dc:`, `schema:`, `foaf:`) wherever they exist: **no attributes invented per file type**.

### 3.6 Dependencies

A **dependency** (`relation/x-vnd.sen-labs.relation.dependency`) relates two things the way the packages of Haiku are related. The **kind** is the property `SEN:REL:Kind` (`DependencyKind` in
the core ontology): the kinds of the relations of Haiku packages (`.PackageInfo`) `provides`, `requires`, `supplements`, `conflicts`, `freshens`, `replaces`, and `uses`, a loose dependency, which they do not have (the source makes use of
the target without needing it). The label of the relation says it the way of the kind ("provides"), and the opposite direction says it the other way ("provided by"; `SEN:inverseProperties` of the add command).
`Kind` is the same in both directions. The ontologies relate to their types with the kind `provides`, which the label says as "defines" (and "defined by" from the type); the relations are read-only (`SEN:REL:readonly`).

The kinds correspond to other vocabularies: Debian and RPM have Depends/Requires, Recommends, Suggests, Enhances/Supplements, Conflicts, Replaces/Obsoletes, Provides; SPDX has `dependsOn` and its variants.

### 3.7 Access levels

`dcterms:accessRights` (`SenAccess.h`, `sen::access`) says who a thing is for: `public` (also when the attribute is missing), `restricted` or `private`; any other value counts as private. It is a privacy setting, not security: Haiku is a single user system.

- A relation can carry a level of its own in its properties; without one it is as open as its ends.
- What is shown to others filters by level: an export and a movie of Flow have only public things unless more is asked for.
- **New files** (`SenPrivacy.h`, `sen::privacy`): the server stamps every file that is made on a watched volume with the level of the current context (private or nothing) and of its folders. What makes a file from others stamps it itself as well (`Stamp(made, {&source})`), at once and with the source's level, which the server cannot know. A level is only raised, never lowered. Folders, the files of relation views and the templates of the **New** menu are left out (a template would hand its level to every file made from it).
- **Online lookups** of restricted and private things happen only by hand, after a question; the answer counts for one request (`kLookupAllowed`). A plugin that sends nothing anywhere declares `SEN:plugin:localOnly` in its resources; **one that declares nothing counts as online**. The server asks before it starts a plugin (`relations/LookupConsent.h`, `server/Enrichment.cpp`), a plugin that is given files directly asks itself (`sensei/common/LookupGate.h`), and Shoji holds the map of a place back. A request that a menu makes sets `kNoQuestion` and reads `kHeldBack` in the reply. A new way to the network needs the same check.
- **Views** leave private things out unless the current context is private (`sen::contexts::ShowsPrivate()`; a request can ask with `kWithPrivate`): relations, **Open related**, **Associate with**, classification lists, the graph, the flight, and Akita's folder and query windows (**Show private files**). Lists of contexts have all of them. The Deskbar hides nothing: what is browsed on purpose is shown.
- A text about privacy (tool tip, description, guide, release notes) claims only what the code enforces.

### 3.8 The RDF exchange

**What goes into an export** is chosen by context and follows the association (3.4), wherever the files are kept: the members of each chosen context and the classifications that they carry (one step). The default context is every object with a `SEN:ID`.
Levels that were not asked for are left out, and with them their relations. Beside the dataset the server writes `<file>.attribution.md` (who shares it under which licence, where the data comes from, whose pictures and copies are in it and what is not
known: `SenAttribution.h`). **Import** associates what it makes or merges (classifications excepted) with the context that it imports into, unless that is the default one.


Export and import are two windows of the server (`sen-core/src/ui/ExchangeWindows.*`, shown by `kUiShowExport` and `kUiShowImport` of the Deskbar menu), the work is `sen-core/src/exchange/` (`Collect`, `Apply`,
`DescribeDataset`, `CheckOntologies`, `InstallPackages`) and the mapping to statements is header only in sento, so that it is tested without Haiku (`SenRdf.h`: terms and N-Quads, `SenExchange.h`: the dataset).

- An entity is `<urn:sen:TSID>` (`sen::id::ToIri()`) with `rdf:type` the IRI of its type (`https://sen-labs.org/ns/mime/entity/...`), `sen:mimeType`, `sen:semanticType`, `sen:fileName`, and its attributes as
  statements: the name of the attribute is the predicate (`dc:title` the Dublin Core IRI, `SEN:x` `https://sen-labs.org/ns/sen#x`, a name without a vocabulary `https://sen-labs.org/ns/attr/<name>`), the type of the attribute the
  datatype of the literal (`xsd:integer`, `xsd:double`, `xsd:boolean`, `xsd:dateTime`). A list attribute stays one literal as it is stored: RDF has no order, and the order of authors matters.
- A relation is a node `urn:sen:rel:SOURCE:TYPE:TARGET[:n]` with `sen:relationType`, `sen:source`, `sen:target` and its properties (a nested message is a node of its own). Relations are exported as they are stored, in both
  directions where both ends store them, so import writes them forward only (`RelationHandler::StoreImportedRelation()`) and makes no inverse. A pending item of a lazy relation is not exported: it is worked out again.
- Formats: the exchange makes statements (`ToQuads()` / `FromQuads()`), the formats carry them: N-Quads (`rdf::WriteNQuads()` / `ParseNQuads()`, files `*.sen.nq`) and JSON-LD 1.1 (`rdf::WriteJsonLd()` / `ParseJsonLd()` in `SenRdf.h`, files `*.sen.jsonld`, type `application/ld+json`). The writer makes the flattened form (`{"@context": {prefixes}, "@graph": [nodes]}`, a node for each subject, `@type` for `rdf:type`, values as arrays; typed values are `{"@value", "@type"}`, nothing is turned into a JSON number, so that what was written is what is read; rdflib and other processors read it). The reader takes that and the usual forms of other programs (`@graph`, a context with prefixes and `@vocab`, nested nodes, value objects) and counts what it leaves out (`@list`, `@set`, `@reverse`, remote contexts). `LooksLikeJson()` tells the format by the first character of the file, so the import does not depend on the name. The `.sen` before the suffix marks a file that SEN made; `SuggestContextName()` and `ContentFolderOf()` (`demo.sen.nq.files`) go with it.
- The bytes of files are optional (Export: checkbox *Include the content of the files*, default off; Import: *Restore file contents*, shown only when the dataset has `sen:content` and the folder is there). `exchange::Collect()` copies a regular file with bytes into `<export file>.files/<sha256 hex>` (`ContentFolderOf()`; one copy per content, `.incoming-<id>` while copying, renamed after the hash is known) and sets the entity's `sen:content` to `urn:sha256:<hex>` and `sen:contentSize`; `exchange::Apply()` makes a file of a type that is no entity type (a PDF) in the Library root of the context from the blob, and the entity types with their bytes; it recomputes the SHA-256 while copying (`B_BAD_DATA`: the file is removed again and counted as skipped, with a note in the server log) and never touches an entity that is there already. A native `.gts` container will name the same bytes `urn:blake3:` (SenExchange.h) and hold them inside. The hash is `sento/src/cpp/include/SenSha256.h`.
- What is left out: `BEOS:*`, `be:*`, `SYS:*`, thumbnails, the identity and relation attributes (they are the statements above), raw data and attributes that are messages, except `SEN:annotations`: that one is data of the user, and its annotations travel as nested nodes below the file (`<file>/SEN%3Aannotations`, one node per annotation, its `oa:` statements and selectors below it, the order of values kept), and come back as the same message attribute. The messages of other programs (their window state) are counted and left out.
- The description of the data: `sen:dataset` (`dcterms:title`, `prov:generatedAtTime`, `prov:wasGeneratedBy` an activity that `prov:used` each ontology), `owl:Ontology` nodes (`https://sen-labs.org/ns/ontology/<name>`:
  version, schema, `sen:package`, `dcterms:requires` the core), the types as `rdfs:Class` (entities) and `rdf:Property` (relations) with `rdfs:isDefinedBy`. The ontology of a type is the target of the relation
  *provides* (defined by) that the installer puts on the type in the MIME database. The e-mail address of the author of an ontology is not exported.
- Import never overwrites: an object with the same SEN:ID gets the attributes it lacks; one that is not an entity type of an installed ontology is not made. The window of the import is the place to flag what is
  missing, and `InstallPackages()` only opens the Terminal with `pkgman install` (names are checked to be package names, pkgman asks the user).

## 4. Names: three layers, three conventions

Names serve different purposes and are therefore written differently.

| Layer | Convention | Examples |
|-------|-----------|----------|
| **File attribute** | `<prefix>:<name>`; established vocabulary first (`dc:`, `dcterms:`, `schema:`, `foaf:`, `oa:`, `be:`), else `SEN:`. Short names for what exists on every file (`SEN:ID`, `SEN:TO`, `SEN:META`). Relation data below `SEN:REL:`. Application state in one message attribute `<app>:viewState`. | `dc:title`, `schema:isbn`, `SEN:annotations`, `SEN:REL:x-vnd.sen-labs.relation.docref` |
| **Message field** (BMessage key) | `SEN:camelCase` for SEN protocol fields; Haiku conventions kept (`refs`); Web Annotation structures use their compact IRIs. `what` codes are four character codes. | `SEN:relationType`, `oa:hasTarget`, `'SRad'` |
| **Constant in code** | one name for each string used in more than one place; no literals. `inline constexpr` in namespaces, `k` prefix (like Toji's `WebAnnotation`): `sen::attr::kId`, `sen::key::kRelationType`, `sen::cmd::kRelationAdd`; for plugins `sensei::`. | |

Types: dates `B_TIME_TYPE`, counts `B_INT32_TYPE`, structured data a flattened `B_MESSAGE_TYPE`. Define attributes on the MIME type
(`META:ATTR_INFO`, with translated public names) so Tracker shows them as columns; make an index per volume only for what is queried
(`create-sen-indices.sh`). Only the **first** predicate of a query needs an index. An index can be damaged by a crash or a forced stop (BFS keeps entries of deleted files and a
query stops at the first one, or an attribute is missing from the index): read a query with `sen::ReadQuery()` (`QueryUtil.h`), which skips an entry that cannot be read instead of ending
the list, never with a loop `while (query.GetNextRef(&ref) == B_OK)`. `sen::stats::CheckIndices()` finds a damaged index by comparing it with the files, `RepairIndices()` (the message
`sen::cmd::kRepairIndices`, `sen repair`, `repair-sen-indices.sh`) makes it again.

`META:TYPE` is the **semantic** type of a file (e.g. `document/scientific-paper`), set by `identify` plugins; Haiku itself only knows the
technical MIME type (`application/pdf`). Do not use it for anything else.

### 4.1 Messages and replies

Requests are messages with a `what` code (`sen::cmd::...`) and SEN keys. Every reply carries the same three fields, whatever the request:

| Field | Type | Meaning |
|-------|------|---------|
| `status` | int32 | SEN status code, telling like an HTTP status (200 ok, 201 created, 204 nothing to return, 400 bad request, 404 not found, 409 conflict, 500 failed, 503 unavailable); the technical `status_t` of a failed Haiku call goes into `detail`, not the code |
| `detail` | string | text that says what happened, for people and logs |
| `apiVersion` | int32 | version of the SEN API of the server, so that clients can check what they talk to |

These three envelope keys are the exception to the `SEN:` prefix rule: they are protocol level and read like `refs`.
Operations that change several attributes (add, update, remove a relation) are transactional: they either complete or leave nothing half done
(the order of writes is made so that a repeat completes it, and `SEN_CORE_CHECK` repairs what a crash left).
A request is never blocked by another one: the server works plugin calls and long queries in worker threads with a timeout.

## 5. Relations as views: materialized relations

A menu in BeOS and Haiku is a possible view: clicking a folder in a menu opens that folder in Tracker. SEN extends this to relations.
"Open Related..." lists the relation types of a file, each type expands to its targets, and choosing one opens a **folder that shows the
relation as files**, the same way as a folder menu opens a folder. Nobody has to learn a new kind of window: it is a view on a more
abstract level, like a database view, but for the user it is a folder, only a dynamic one.

Because the relations are shown as ordinary files, everything Tracker knows about files works for them. The relation properties are
file attributes, so a list of document references can be sorted by page or chapter, a list of quotes by position, and each property
is a column that the relation type defines (`META:ATTR_INFO` of its MIME type).

Every relation has the property **Provenance** (`pav:importedBy`, `sen::onto::core::attr::kRelProvenance`): the signature of the program that made it. Where the relation was taken from a source on the web, its address is the
**Origin** (`pav:importedFrom`, `kRelOrigin`), which a plugin sets itself. **Updated** (`pav:lastRefreshedOn`, `kRelRefreshed`, `B_TIME_TYPE`) is when the relation was written last, set by the server. Both belong to the Relation type, so every relation type has them. The server sets it from the sender of the
`kRelationAdd` request (a program that is no application is named by its command), unless the request brings one; the sticky classifications that the server applies carry the signature of the server.
It is not part of what makes two relations the same: making a relation again does not make a second one; a relation that has no provenance (made by an earlier version) gets it then, one that has it keeps its first creator. A relation window names its entries after their targets; if several
entries of the window have the same name (a person with two Contributions), each is named `<target> (<role>)` with the Role of its relation, and only a second one with the same role is numbered.

A relation that a program **estimates** (an enricher that matches by a name, a date or a register's id) carries the property **Confidence** (`SEN:REL:Confidence`, `sen::onto::core::attr::kRelConfidence`, a float from 0 to 1,
a percentage or a probability; an estimate, not a measurement). `SenConfidence.h` (header only, plain C++) is the one place for how it is made: the program lists the evidence for the relation, each with a weight
(`sen::confidence::weight`: an identifier that both sides share 0.97, the source states it 0.90, a stay with start and end that covers the day 0.75, a stay that goes on 0.55, no dates 0.35, the name alone 0.50), and
`Combine()` gives the confidence (the relation is wrong only if all the evidence is; evidence from one source or from people who copy each other counts less: the `correlation`; `Share()` divides the evidence among things that it
fits equally). The program never says 1 (`kMaxEstimate`, 0.99). **A relation without the property** was made or confirmed by a person, or is stated by its source, and counts as 1; setting or editing a relation by hand
therefore removes an estimate. Like the provenance it is not part of what makes two relations the same: the server (`relation::MergeConfidence()`) keeps the relation that is there and raises its value when the same relation is made
again with a higher estimate (an enrichment never lowers it, and never changes one that has none or has 1). A program that finds more evidence over several calls (the authors of a paper, one after the other) collects it and
writes the relation once with the combined value. Paperboy is the first user (`core/PaperConfidence.h` has the table).

```mermaid
sequenceDiagram
  actor User
  participant Tracker
  participant Server as sen_server
  participant BFS
  participant Plugin as Plugin (extractor)
  User->>Tracker: Open Related... / Open contained...
  Tracker->>Server: SEN_RELATIONS_GET_ALL / GET_ALL_SELF (refs)
  Server->>BFS: read SEN:REL:* attributes of the source
  opt contained (self) or dynamic relations
    Server->>BFS: BQuery plugin type + feature extract + file type
    Server->>Plugin: launch, B_REFS_RECEIVED (refs, SEN:self)
    Plugin-->>Server: result tree (_label, _type, _to, _itemId, nested)
  end
  Server-->>Tracker: relation types, config map, targets (SEN:ID to ref)
  Tracker-->>User: menu: types, then the targets of each type
  User->>Tracker: chooses a type or a target
  Tracker->>Server: SEN_RELATIONS_GET (type, source)
  Server-->>Tracker: relations with properties
  Tracker->>BFS: temporary folder <TSID>/..., one file per relation: SEN:REL:ID, SEN:REL:TO, properties as attributes
  Tracker-->>User: opens the folder: sortable, columns from the attribute info
```

How it is built:

1. Tracker asks `sen_server` for the relations of the selected files (`SEN_RELATIONS_GET_ALL`, `..._GET_SELF`, `..._GET_COMPATIBLE`). The reply lists the relation types, a config map
   and the targets, which the menu shows per type.
2. On a menu choice `TTracker::PrepareRelationFolder` / `PrepareRelationTargetFolder` create a temporary folder
   (`TrackerSenRelations::CreateRelationDirectory`) of the relation's MIME type, marked `META:TYPE = application/x-vnd.sen-labs.sen-relation-folder`,
   which carries the identity of the real source in `SEN:REL:ID`.
3. `WriteTargetRelations` creates one file per relation (a **directory** for relations that have nested relations), named after the relation label (`#n` appended when not unique), typed with the relation type,
   with `SEN:REL:ID` (source), `SEN:REL:TO` (target), the refs, and **every property as an attribute**; name and type of each come from the attribute info of the relation type. Properties starting with `_` are internal.
4. Dynamic relations are created read-only; static ones are writable.

**Nested relations** model n-ary relations: a relation can carry nested relation messages, which are shown as a sub folder. A relation between
an Author and a Book can have a Reader relation attached. The same code that writes the self relation tree writes these.

**The temporary folder is unique.** Every view has its own folder, named by a fresh TSID: `<temp>/sen/<tsid>/relation/<type>/` (an inode is only unique on one volume, while the temp folder is shared by all
of them, and two views of the same file must not overwrite each other). The real source is named by the `SEN:REL:ID` attribute of the folder and of each file, and the refs; browsing never writes a `SEN:ID`
to a file. Relation files carry the target as `SEN:REL:TO`, never as `SEN:TO` (they would be taken for files that link to the target).

A relation is shown by a file named after its **target**; a relation to a file that does not exist (any more) is shown with `(missing)` in its name and the attribute `SEN:REL:missing`.

### 5.1 Editing relations by working with the files

`RelationFolders` (`senryu/src/kits/tracker`) watches every relation folder with the node monitor and sends the matching command to the server. Relation folders and files are registered when they are made.
Relations of plugins (dynamic, contained) are not registered: they are read-only.

One watch per folder is enough: `watch_node(folder, B_WATCH_DIRECTORY | B_WATCH_CHILDREN | B_WATCH_ATTR)` reports the entries that are created, removed, moved or renamed
**and the attribute changes of every file directly in the folder**, including files created after the watch was set (measured on Haiku R1/beta6; without `B_WATCH_CHILDREN` attribute changes
are reported only for nodes that are watched themselves, and entries of sub folders are never reported). The folder is watched whether or not a window shows it, and whoever changes it: Tracker, a shell, another program. The pose view is only involved in the drop of files.

| User does in a relation view | Relation does |
|------------------------------|---------------|
| drops a file into the folder of a type | **create**: a relation of that type to the dropped file (`SEN_RELATION_ADD`); the file for it appears; the same relation is not created twice |
| drops a file into the top level (the folder of all types) | creates a generic relation (`relation/x-vnd.sen-labs.relation.reference`), and the folder of that type if it is not there yet |
| deletes a relation file, or moves it out of the folder (Trash, any other folder) | **delete** (`SEN_RELATION_REMOVE`), including the opposite side of a bidirectional one |
| edits an attribute of a relation file | **update** the properties (`SEN_RELATION_UPDATE`); the identity attributes (`SEN:REL:ID`, `TO`, `SRC`, `TRG`, the relation id) are not properties |
| moves a relation file to the folder of another type of the same source | **update**: the relation gets the other type (`SEN:newRelationType`) and the file follows |

```mermaid
sequenceDiagram
  actor User
  participant Tracker
  participant Server as sen_server
  participant BFS
  Note over User,BFS: create
  User->>Tracker: drops a file into a relation target folder
  Tracker->>Server: SEN_RELATION_ADD (source, type, target)
  Server->>BFS: SEN:REL:type, SEN:TO or SEN:META, inverse side if bidirectional
  Server-->>Tracker: status, detail
  Note right of Tracker: dropped on the top level (relation types only): a generic reference relation
  Note over User,BFS: update
  User->>Tracker: edits an attribute of a relation file (B_ATTR_CHANGED)
  Tracker->>Server: SEN_RELATION_UPDATE (source, type, target, new properties)
  Server->>BFS: replace the property set (and the inverse's)
  User->>Tracker: moves a relation file to another target folder
  Tracker->>Server: SEN_RELATION_UPDATE (new target / type)
  Note over User,BFS: delete
  User->>Tracker: deletes a relation file (B_ENTRY_REMOVED)
  Tracker->>Server: SEN_RELATION_REMOVE (source, type, target)
  Server->>BFS: remove the property set; when none is left: SEN:TO / SEN:META entry and the inverse side
  Note over Tracker,Server: dynamic relations are read-only, nothing is watched
```

Dropped files are never copied or moved into a relation folder by Tracker: `HandleDropCommon` hands the drop to `RelationFolders::HandleDrop` first. Renaming a file is not an edit of the relation (the name is the name of the target); editing the label attribute is.
The attribute changes that Tracker's own writing of a new file causes are ignored for a short time (1.5 seconds after the file is registered).

Known limits: a file that is restored from the Trash into a relation folder is not made a relation again; the reports reach the server synchronously (a few milliseconds; a window waits at most 5 seconds if the server hangs).
Tests: `sen-core/tests/vm/tracker-folders.sh` runs these operations with the real code of the Tracker and a live server.

### 5.2 Relation files are proxies for their target

A relation that is shown as a file is a **proxy** (a placeholder): from the point of view of the relation the file *represents the target*.
The file shows the properties of the relation (its attributes are the columns), but whatever is done *with* the file is done with the file
at the end of the relation, the actual target.

| What the user does with the relation file | What it applies to |
|-------------------------------------------|--------------------|
| double-click (Open) | the **target** is opened, with the navigator of the relation type; the properties of the relation come along (the navigator maps the ones that the application understands: a document reference gives the page to the PDF viewer, see `document-reference-navigator`). |
| *Open related...*, *Open contained...* | the **target**: the menus list the relations that apply to the file that the relation points to. |
| edit an attribute of the file | the **relation**: the properties of the relation change (5.1). |
| delete, move, drop (5.1) | the **relation**. |

The target is carried by each file: `SEN:REL:TRG` (a ref), written by `TrackerSenRelations::RelationsToList` when the view is made, next to `SEN:REL:ID` (source)
and `SEN:REL:TO` (target id). `TrackerSenRelations::RelationTargetOrSelf` is what Tracker uses for the relation menus; the navigators resolve the proxy the same way when they
are given a relation file (`document-reference-navigator`, `reference-navigator`). A file without `SEN:REL:TRG` is an ordinary file and stands for itself.

**Nested (n-ary) relations are not proxies.** A nested relation is shown as a **folder**, and everything that is done with that folder is done with the relation itself. Contained
relations of a plugin (a bookmark in a document) are files whose target is the file that contains them.

*Planned, not implemented yet:* *New related...* on a relation file or folder acts on the relation, not on its target: it adds a **dimension** to it. A binary relation
(source and target) becomes a ternary one by relating it to a third file (dimension 1 to 2), and an n-ary relation that is already there gets another dimension in the same way (2 to 3, ...).
In the view that is a nested folder inside the folder of the relation (see the nested relations above).

Read-only relations (`SEN:REL:readonly`, e.g. the relations of an ontology to its types) are created as read-only files and are not registered for editing; the server refuses to change or
remove them (status 403) unless the sender passes `SEN:override`, which only the installer of the ontologies does.

### 5.3 The menus of relations and their context

The menus of relations ("Open related...", "Open contained...", "New related...") are built from answers of the server: the relation types and the config of each, for relations that
plugins resolve the config of the plugin and the tree of what the plugin found. When an item of such a menu is chosen the handler needs some of that (the config of the relation to open its target, the
tree to show contained relations as folders), but it gets the message of the item later through the queue of the application, when the menu may be gone.

The data is kept in a **`RelationContext`** (`RelationContext.h` in Tracker), once for a build of the menus, and an item only carries the id of it (`sen::key::kRelationContext`, an int64). The handlers find
the context again by that id (`RelationContexts::Find(message)`). The contexts of the latest 64 menu builds are kept; a message with the id of a dropped context (a menu that was open for a very long time)
is ignored with a note in the log: open the menu again. There are no pointers in the messages: whatever they would point to belongs to a menu, which can be deleted before the message is handled.

The tree of the contained relations is set in the context by the menu when the answer of the server arrives (`SetRoot`). A click that is faster than the menu (it is built in a thread of its own) asks the server itself.
Test: `senryu/src/tests/kits/tracker/RelationContextTest.cpp` (standalone, on Haiku).

## 6. Plugins (SENSEI)

A plugin is a Haiku application with `B_MULTIPLE_LAUNCH | B_BACKGROUND_APP` and these resources:

- the signature `application/x-vnd.sen-plugin.<vendor>.<name>` (`sensei::kSignaturePrefix`), e.g. `application/x-vnd.sen-plugin.sen-labs.pdf-extractor`. It is how the server finds plugins (below). The name is what the plugin does, like the folder of the plugin in `sensei/plugins`.
- the plugin type `application/x-vnd.sen-labs.plugin` (as the attribute `META:TYPE`, the semantic type).
- feature flags, one int32 attribute per feature, prefix `SEN:plugin` (`sensei::kFeatureAttrPrefix`): `SEN:plugin:extract`, `:enrich`, `:identify`, `:navigate` (and `search`). The flags are not indexed (BFS cannot index 16 bit values at all, so keep them 32 bit). A plugin that has settings for the settings window of SEN says so with the bool attribute `SEN:plugin:hasSettings` (`resource(20, "SEN:plugin:hasSettings") true;` in its rdef; `sensei::kHasSettingsAttr`); a plugin that sets it to false, or does not have it, is not listed there. What all plugins share (where entities go, ask if several, the most entities) is read with `sen::plugins::LoadSharedSettings()` (`SenPluginSettings.h`) and is not a setting of the plugin: a command line option such as `--auto` wins for one run.
- `file_types`: the MIME types it can handle.
- optional `SEN:type_mapping` (short alias to relation type, `SEN:default` is the default type) and `SEN:attr_mapping` (short property key to attribute name): they only keep messages small.

The server finds plugins with a `BQuery` for the signature pattern (`BEOS:APP_SIG==application/x-vnd.sen-plugin.*`, `sensei::kSignaturePattern`) on **all mounted volumes** (`sen::QueryAllVolumes`). `BEOS:APP_SIG` is the one attribute of the plugin that is indexed everywhere: the files of installed packages are on packagefs, which answers queries for only `name`, `size`, `last_modified` and `BEOS:APP_SIG` (it has no other indices and cannot create any), so a query for `META:TYPE` would not find a packaged plugin. The candidates are then checked for the plugin type and the feature flag, which are read from their attributes, and for the supported file type, every time (`sen::FindPlugins`, `GetPluginsForTypeAndFeature`).

### Identifiers set the semantic type

A plugin with the feature `identify` finds out what a file is and sets its **semantic type**, the attribute `META:TYPE` (`text/x-python`, `document/scientific-paper`), which says more than the Haiku type. It
makes sure that the file has its Haiku type (`BEOS:TYPE`) first: Haiku takes a file with `META:TYPE` and without `BEOS:TYPE` for an entry of the MIME database. The type is returned in the reply as `sensei::key::kSemanticType`. The source code
extractor of sensei is an example: Haiku gives every source file `text/x-source-code`, the plugin names the language and then reads the references with the scanner of that language.

### Two types: the technical type stays, the semantic type is added

A file has a **technical type**, `BEOS:TYPE` (`application/pdf`, `text/calendar`, `text/x-source-code`): what Haiku, its applications and the preferred-application lookup go by, and a **semantic type**, `META:TYPE` (`document/scientific-paper`,
`entity/x-vnd.sen-labs.entity.event`): what the file means. The rules:

- **A plugin only adds the semantic type**, in `identify` or `enrich`; it never changes the technical type. It sets `BEOS:TYPE` only when the file has none (then from the guess of the MIME database, or the one type of its format), because a file with
  `META:TYPE` and without `BEOS:TYPE` is taken for an entry of the MIME database. The files that a plugin makes itself (an entity in the Library, the Markdown file of a description) get their own technical type.
- **Whatever is looked up by a type is looked up by both**, the technical type first, then the semantic type if the file has one that is another (`RelationHandler::GetTypesForRef`; the enrichment of the server does the same): a type names a file if either does.
  This holds for the types of a **relation** (`SEN:sourceTypes`, `SEN:targetTypes` and what they exclude: the relation is offered at the file if either type fits, and excluded if either is excluded) and for the `file_types` of a **plugin**
  (which plugin enriches or extracts a file). A relation or a plugin may therefore name what it means: a generic `application/pdf`, or the abstract `document/scientific-paper`, or both. The matching is by prefix (`document/`, `audio`).
- The split keeps the semantic layer independent of the platform: the technical type is what the operating system says (a MIME type on Haiku, a UTI such as `public.calendar-event` on macOS, and a UTI conforms to others as a prefix does), the semantic type is SEN's own, so a port needs a mapping for the first only.
- A navigator opens the target the way the file manager does (`sensei/common/OpenTarget.h`, also used by `TargetOpenerApp`): a file with an entity type as its semantic type opens with the application of that type, any other file with the one of its technical type.
- The ontologies need no list of file types for the entity (`entity/x-vnd.sen-labs.entity.event` is enough for a `.ics` that was enriched as an event); older entries that name both the entity and its file type (`application/x-person`) are harmless.

### Extractors look *inside* a file, and return normal and contained relations

An extractor reads a file's content and may find **both** kinds of relation:
- *normal* (outgoing) relations to other files: the `#include`s of a source file, the links of a document;
- *contained* (`SEN:self`) relations to parts of the same file: the outline of a document, the declarations of a source file.

The request says which is wanted: `SEN:self = true` asks for the contained ones, otherwise the outgoing ones. A plugin has to read that flag
and answer only that. The relation type of each returned item says what it is. When the server lists contained relations it takes the relation types of the plugins' type mappings
and keeps those whose relation config has `SEN:self` (**Today** it lists all of them; outgoing relations from extractors are not implemented yet).

```mermaid
sequenceDiagram
  participant Server as sen_server (RelationHandler)
  participant BFS
  participant Plugin as Plugin (B_MULTIPLE_LAUNCH)
  participant Collector as Reply collector (looper owned by the server)
  Server->>BFS: BQuery type=plugin, SEN:plugin:extract=1, file_types match
  BFS-->>Server: plugin ref(s), type_mapping, attr_mapping
  Server->>Plugin: be_roster->Launch(signature), remembers the team
  Server->>Collector: create, Run()
  Server->>Plugin: B_REFS_RECEIVED (refs, SEN:self = true or false), reply to Collector
  Plugin->>Plugin: read the file, build the relation tree
  Plugin-->>Collector: SENSEI_MESSAGE_RESULT (result, items)
  Collector-->>Server: reply (semaphore; fails if the team is gone)
  Server->>Server: map aliases (type_mapping, attr_mapping), _to/_item to SEN names, unique item ids
  Plugin->>Plugin: quits
```

This is what `ResolveSelfRelationsWithPlugin` does (the name says self, the mechanism is the same for both):
1. the server launches the plugin (`be_roster->Launch`) and remembers its team: a second instance must not be addressed by signature alone;
2. it sends `B_REFS_RECEIVED` with `refs` and the flag, and a reply target owned by the server (a looper that collects the reply);
3. the plugin replies with `sensei::cmd::kResult` and a tree of items; each level has parallel fields `_label`, `_type`, `_to`, `_itemId` (arrays of equal length), with nested levels under `_item` / `SEN:relations`.
   **This format is deliberate:** a BMessage collects same-named fields into one array per name, so a flat list of entries would lose the order between different names. The parallel arrays with one `_item` message per entry keep the order of the
   entries (and so the order of the bookmarks of a PDF in the Tracker menu) and their nesting. Do not flatten it;
4. the server maps the aliases and `_to`/`_item` to the real names (`TransformPluginResult`), adds a unique id to each node and returns the result.

Rules for plugins: use the shared constants, never literals; a plugin writes no files itself.

### Navigators: opening the target of a relation

A navigator is the application that opens the target of a relation (the preferred application of the relation type, a plugin with the feature `navigate`). **Navigators are named for the relation that they navigate**, not for a kind of file: `document-reference-navigator` (DocumentReference), `text-reference-navigator` (TextReference, and the source code includes), `authorship-navigator` (Authorship), `personal-relation-navigator` (PersonalRelation and its special cases, Employment, Membership), `reference-navigator` (Reference, Dependency, Contains) and `relation-navigator` (all the others). A navigator whose target needs no arguments from the relation (a person is simply opened by its application) is `sensei::TargetOpenerApp` (sensei, `common/TargetOpener.h`) with its own signature. `document-reference-navigator` gives the place in a PDF to the
viewer that is installed (Toji, BePDF), `reference-navigator` is the one of generic references, of dependencies and of what a type contains (its attributes): what the target is decides how it is opened. `relation-navigator` is the default for all other relations (it declares the supertype `relation`): it shows the target in Tracker, in its folder, selected (a folder is opened); `reference-navigator` hands every target that is not a type or an attribute of the MIME database to it when a relation file is opened. The server gives each installed relation type that has no preferred application the navigator that declares the type, or else the one for the supertype, when it starts (the roster does not look at the supertype for a file). A type of the MIME
database is shown in FileTypes; an attribute of a type opens in the dialog of that attribute.

FileTypes is a single launch application, so there is one instance, and it is not asked to quit. The navigator finds out which one is installed by the signature:

* the **FileTypes of SEN** (`sen::kFileTypesSignature`, `application/x-vnd.sen-labs.FileTypes`) is sent `sen::cmd::kOpenMimeAttribute` with the type (`SEN:mimeType`) and the attribute (`SEN:attr:name`) and decides what to do:
  it selects the type, closes the dialog of any other attribute (the only kind of dialog that can be open: types of applications have a window of their own) and opens a new one for the attribute;
* the **FileTypes of Haiku** is started with `-type` if it is not running (and an attribute is then opened by scripting it like a person would: "Item n of View listview attr of Window w", with
  the window found by the list it has), or only brought to the front if it is running.

### Technical provenance: `pav:importedBy`

A plugin that saves or changes metadata of a file says so on the file: `pav:importedBy` ([PAV](https://pav-ontology.github.io/pav/), a string) holds its signature, written with `sen::provenance::Stamp(node)` (`SenProvenance.h`). Only the last one is kept. Identifying a file (its semantic type alone) is not describing it and does not count. `Stamp()` notes the time as well, in `pav:lastRefreshedOn` (`B_TIME_TYPE`). Data taken from the web has the public address of the record in `pav:importedFrom`, on the file as on a relation (`Stamp(node, address)`; never a request address, which can carry a key, nor the hash of an e-mail address). The `pav:` properties have one value each, that of the last write; earlier states are a matter of the snapshots of the volume. `Stamp(node)` without an address keeps the one that the same plugin noted (a further step of its import) and removes that of another program. A file that is made from another one (the abstract of a paper) takes the address along with `OriginOf(node)`. Until 1.0 relations kept this under `prov:wasAttributedTo`: migration step 4 moves it (`sen --migrate`), and the import converts older exports (`sen::provenance::ConvertRelation()`). This is technical provenance, the same properties as on relations; `prov:wasAttributedTo` stays what it says to a reader, who the content is attributed to. A file of no SEN type (neither an entity type as its file type nor `META:TYPE`), or without `pav:importedBy`, is what **SENricherr** (`sen::cmd::kUiShowMetadata`, `sen-core/src/ui/MetadataWindow`) counts and enriches: the current context from the Deskbar menu, the contexts that a program names when it asks (Flow, before a movie).

### Enrichers write attributes

An enricher (`enrich`, the message `sensei::cmd::kEnrich`, or the *Enrich* of the file manager (Akita), which sends `B_REFS_RECEIVED` without `SEN:self`) reads what it can about a file, from the file itself or from a service, and writes it into the **attributes of the file**. What a
person or another program put there stays (`wipe`, Shift in the menu, or `--overwrite` replaces it); a notification says what is being enriched and the answer replaces it with what was found. Examples: `paperboy` (a paper), `movie-enricher`, `person-enricher`, `place-enricher`
(their shared base is `sensei/common/BaseEnricher`). An enricher that does not need the network reads the content of the file: the attributes are then a view of what the file says. An enricher that creates other things (the cast of a movie, the authors of a book) makes **entity files** for them

**An enrichment makes its relations new.** When a person asks for an enrichment (`kEnrichRefs` with `auto` false), the server, before it starts the plugin for a file (`server/Enrichment.cpp`), removes the relations that the plugin made of it: `RelationHandler::RemoveRelationsMadeBy()` takes every set of every relation type whose provenance (`pav:importedBy`, the signature of the program that sent the request that made it) is the signature of the plugin, at the file and, as the opposite direction, at the other files (also those that point to the file and have lost the other direction), skipping read-only sets and those of other programs. A lazy relation that lost sets is worked out again when it is next asked for (its `SEN:REL:resolvedAt` goes). The old state is kept in an `AttrSnapshot`: if the plugin made no relation at all this time, it is put back. So an enricher must make *all* its relations again on every run (idempotently: `kRelationAdd` does not add a set twice) and may not make them only when it creates an entity; it should not make relations of one run depend on those of an earlier one. An automatic enrichment (`auto`, from another plugin) does not remove anything. For an entity that is not the file but that the plugin makes relations of as well (the Reference of a paper, which other files are publications of), the plugin asks for the same itself with `kRelationsRemoveMadeBy` (the file, and the relation types to clear: Paperboy names the authorship, the source institutions and the associations, and leaves the links to the publications), before it makes them again.
(below) and relates them to the file.

### Choosing the path: which feature for which relation

The server has **four paths to a plugin**; the flags of the relation type in its ontology (`dynamic`, `self`, `source_types`, `app`, see section 3.3) decide which one a relation takes, and the plugin declares the matching feature:

| What the plugin does | Feature | Relation type | Request and answer |
|---|---|---|---|
| says what a file *is* (the semantic type) | `identify` | none | `'SEid'`; the reply has `META:TYPE` |
| writes what the file says or what a service knows into its attributes | `enrich` | none (it may create relations and entities) | `'SEer'` / `B_REFS_RECEIVED` |
| lists the **parts of the file itself** (outline, declarations): contained relations | `extract` | `self` (and `dynamic`) | `B_REFS_RECEIVED` with `SEN:self`; a tree of items (`_label`, `_type`, `_to`, `_itemId` and `_item`), see above |
| works out a relation **between files** when the user opens it, nothing stored: `within`, `nearby`, `before`, attendees | `navigate` | `dynamic`, **not** `self` | `sensei::cmd::kResolve` (`Sensei.h`); a message `kTargets` for each related file |

The rule in the server is `dynamic && !self`: a relation that is `dynamic` and not `self` is resolved by the navigator that is the preferred application of the type (`app:` in the ontology), at the files of the types in `source_types`. A plugin may have several features and the
same signature serves all of them (Paperboy identifies and enriches); the navigator of a relation type can be the plugin that also enriches the files that the relation starts at.

### Attributes before content (a contract of every plugin)

After a file has been extracted, **the attributes of the file are what is true about the thing; the content of the file is only what the attributes were made from.** The original file is never written back to: the user changes
what is known about it in the attributes (the form of Shoji, a cell of the list of Akita, the popup of values), and the semantic type says how to read them. So a plugin that works with a file that has been extracted
(it resolves a relation, enriches again, reads a value) **reads the attributes of the ontology first and the content only for what the attributes do not have**:

- a relation that is worked out from the file (the series of an event, the place of an event) uses the attributes as they are NOW (`schema:repeatFrequency`, `schema:startDate`, `schema:location`...), also when they differ from the content of the file;
- an object that has no content that the plugin knows (an event made by hand in Shoji, a person made by hand) is read from its attributes alone and must work, too: no content is not an error, and an empty result is an empty relation;
- an attribute that the plugin wrote itself from the content is not a reason to read the content again: Enrich (without Overwrite) keeps what is there, Enrich (Overwrite) is the user's decision to take the content again;
- a value that is only said in words by an attribute (`every 2 weeks`) is turned into what the plugin needs (a rule) by the plugin; a value that it cannot read leaves the content as it was.

**The exception: relations that are a structure of the content** (self relations such as the attendees of an event, the outline or the parts of a file). They are **always extracted from the content**. The attributes cannot stand in for them: such a relation may have been
materialised, but even then there is no way to know that it was materialised completely, so an attribute (or a stored copy) is at most a hint, never the answer. A file without content gives the empty relation. The rule of this section is for what a user can *say*
about the thing (a value, a type, a place), not for what the file *contains*.

**A technical value beside the words** (how something repeats, as an example). A value that people say in words and programs need exactly has two attributes: the words for people (`schema:repeatFrequency`, shown, edited, with a popup of usual values) and the technical value (`SEN:recurrence`, the RRULE, not shown),
as the time has its EDTF text beside it (`SenTimeAttributes.h`). `SenRecurrence.h` (sento) is the one place that turns words into the rule (`RuleFromWords()`: every day, every weekday, every 2 weeks...) and that keeps them in step: whoever changes the words (Shoji, a column of Akita) calls
`SyncFromText()` after it. Simple words set the rule, words that cannot be read leave it, empty words write an empty rule, which says *does not repeat* and overrides the content (a missing rule leaves it to the content). Whoever reads (`SeriesEventOf()`) takes the rule if the words are those of the rule,
the words if they differ and can be read (they were changed alone), else the rule. `SenRepeatPicker.h` is the window for a repeat cycle (`RepeatPickerWindow`: every N units, weekdays, how long; it writes both attributes itself) and `FilterPopUpMenu::SetExtraItem()` puts its opener, `Custom...`, at the end of the list. There is no watcher for low-level changes with `addattr`: a script that changes one of the two changes both.

The calendar extractor is the reference: `SeriesEventOf()` and `ResolvePlace()` in `plugins/calendar-extractor/CalendarService.cpp` (start, end, how it repeats and the location come from the attributes; the file content fills what is missing; `RuleFromWords()` reads the field Repeats).

### Dynamic relations and entities in the temporary relation folder

When the user opens a dynamic relation (*Open related*), the server starts the navigator with `kResolve`: `refs` is the source, `sen::key::kRelationType` the type, and `sensei::key::kLibraries` has the Library folder of each entity type that the relation is between. The plugin
works the relation out and answers with `kResult` and one `kTargets` message for each related file: `sen::key::kTargetRef` (a ref to an existing file) and the properties of the relation seen from the source (`SEN:REL:Label`, the label of the direction: a type has `label` and `inverse_label`;
`SEN:REL:Kind`, `pav:importedBy`, any other attribute of the type). The server adds the `SEN:ID`s and answers as for a stored relation, so the menus and the relation views need nothing of their own. A relation folder of such a relation is **temporary**: it
shows what was true when it was opened (peek); a folder that the user keeps (dragged to the Desktop or Home) keeps the query and works the relation out again each time it is opened.

The targets do not have to exist yet: the plugin makes the **entity files** it needs with `sensei::FindOrCreateEntityFile()` (`common/EntityFile.h`) in the Library folder that came with the request (a person in `~/Library/People`, a place in `Places`), or finds the one that is there and
updates it in place, so that nothing is made twice. The attendees of an event are people and its location a place: they are entities in the relation folder, and they are the Person and Place of the Library from then on. The new entities can be handed to the enrichers afterwards (`sen::cmd::kEnrichRefs`
with `auto`), as the spatial navigator does for the places that it made. A plugin never writes anything else: the relation itself is never stored.

### Several relations to one file: places inside it

A file can be the target of many relations, each at **another place in it**: the pages of a PDF that a document refers to (`docref`), the lines of a source file, the events of a calendar. The place is part of the relation, not of the file: the target is the same file and a
**selector** (W3C Web Annotation: `oa:hasTarget` with `oa:hasSelector`, a `oa:FragmentSelector` `page=3`, a text quote, an EPUB CFI; section 3.2) says where. The navigator of the relation type opens the file at that place (`document-reference-navigator` gives the page to the viewer that is installed). A relation
type that points *into* a file needs no new file for each place; one that points to **another thing** (a person, a place) points to an entity file.

### Items that are entities: `SEN:materialiseAs`

The items of a contained relation are places in the file of the source (`SEN:REL:TRG` is that file). For the references into a PDF that is what is wanted: a copy of the relation file is a deep link, and the target is always the same PDF. For the events of a calendar it is not: they
are **entities** in their own right, which a person wants to keep, search and relate (before, after, overlaps). A relation type that says so (`materialise_as: entity/...` in the schema, `SEN:materialiseAs` in its config) has its items turned into the entities **when they are needed, never when
they are listed** (a peek makes no files):

- the server command `sen::cmd::kRelationsMaterialise` (`refs` the file that holds the items, `kRelationType`, and one `kRelationProperties` message for each item, with its attributes). The server asks the plugin of the relation (its preferred application) with `sensei::cmd::kMaterialise`: `refs`, `kRelationType`,
  `kLibraries` (the Library folder of the entity type) and `sensei::key::kItems` (the properties of the items). The plugin answers `kResult` and a `kTargets` message for each item that has an entity now, with `sen::key::kTargetRef` and the `sen::key::kItemId` of the item. A relation without
  `SEN:materialiseAs` is answered with `B_NOT_SUPPORTED`. The server gives every entity its `SEN:ID` and stores the relation **Contains** of the core ontology between the file and the entity (the file *contains* the entity, the entity is *contained in* the file: the relation is reused, not made again
  for each ontology); the properties of that relation are the fields of the `kTargets` message besides the entity and the item (the plugin puts the identifier there, which is what finds the item again; the id of the item is new at every listing and is not kept).
- the entity is **found by its identifier** (`dc:identifier`, the UID of a calendar event; an event without one gets a key made of what it says, `sen-<hash>`), so that keeping an event twice finds the file that is there; the plugin writes it again if the source says it differently now. The file that the plugin
  makes has the type of the entity (`entity/x-vnd.sen-labs.entity.event`, as one made from a template has, so it opens in Shoji) and the plugin adds the semantic type like any enrichment (see "Two types"); a calendar file that was only
  identified keeps its technical type (`text/calendar`).
- `sen::key::kDestinationRef` (optional) is a folder to make the entities in: **dragging items out of a relation view** (or *Copy to* / *Move to*) makes them in the folder they were dropped in, a copy of one that is kept in the Library too (the plugin finds only what is in that folder, so dropping twice makes no second file). Links and the Trash are not affected; the other files of a selection are copied as before.
- When an entity that was deleted (or is in the Trash) is made again it is a new file with a new `SEN:ID`: the server takes the stored relation to the old one away (same identifier, target gone) and stores the new one, so there is one relation for the item.
- Akita does it for *Add to Library* (the menu item for items of such a relation, and for entities) and for *Open related* on an item: the menu asks for the relations of the entity, not of the file that holds it. `TrackerSenRelations::IsMaterialisableItem()` tells whether an item is one (the config of its type in the MIME database).

### Lazy relations: worked out once, stored, made into entities on demand

A relation that a plugin works out from a file that does not change (the citations of a paper) is `lazy` (`SEN:lazy`): it is worked out once and stored like any other relation, in stages: IDs and flat data first, entities only when they are asked for.
It is not `dynamic`.

- **Offered before it is worked out:** a file of its `source_types` has the relation in *Open related* when the preferred application of the type is a plugin that names the type in its file types (as for a navigator). A file where it was worked out and nothing was found does not have it.
- **Worked out the first time it is opened:** `kRelationsGet` of a file whose attribute does not say `SEN:REL:resolvedAt` (`sen::key::kResolvedAt`, `B_TIME_TYPE`) asks the plugin with `sensei::cmd::kResolve`, in the channel of the plugin, as for a dynamic relation. The answer is a
  `kTargets` message for each item: `sen::key::kItemId` is its key (`doi:...`, `arxiv:...`, `openalex:W...`, else a hash of what identifies it), `sensei::key::kName` what the menu shows (authors, year, title), `sen::key::kTargetRef` the file if the plugin found it (a local query on the indexed
  IDs), the other fields are the properties of the relation, named like the attributes of the entity (`dc:title`, `dc:identifier`, `schema:pageStart`...). The server stores it (`StoreItems()` in `LazyRelations.cpp`): an item with a file is a relation to it (both directions, `SEN:TO`); an item
  without one is a **pending item**: a field of the same attribute like a target, with its sets of properties, but named by the key of the item instead of a `SEN:ID`, and each set has `SEN:REL:pending` (`sen::key::kPending`, true). It is in no `SEN:TO` and has no inverse. The server's reading of a relation (`ReadRelationsOfType()`) leaves such fields out unless it is asked for them (`sen::key::kResolvePending` in `kRelationsGet`); a program that reads the attribute itself skips the sets that have `kPending`. Then the attribute says `SEN:REL:resolvedAt`, also when
  nothing was found, and the plugin is not asked again. A plugin that fails (or no plugin) leaves it unmarked, so it is asked next time.
- **A plugin can hand items over** at other times (at enrich): `sen::cmd::kRelationsStoreItems` with `refs`, `kRelationType` and the same `kTargets` messages; the items of a key replace the pending items of that key. A plugin never writes `SEN:REL:*` itself.
- **Several items of one key** are several places that cite one work (pages 46 and 50): each becomes its own set of properties of the one relation.
- **The answer:** `kRelations` has the targets only; with `kResolvePending` the pending items are `sen::key::kPendingItems` of the reply, one message for each key (the menus ask for them). Akita lists them after the targets, by their name, with the icon of the entity type.
- **Made into entities when they are opened:** one item from the menu (`kRelationsMaterialise` with its `kItemId`; Akita opens the entity), or all of them when the relation is opened as a folder (`kRelationsGet` with `sen::key::kMaterialisePending`, which Akita sends for every folder). The server
  asks the plugin with `sensei::cmd::kMaterialise` (once per key), stores each item of the key as a relation **of the lazy type itself** to the entity (not Contains), with the inverse (*cited by*), and takes the key out of the pending items.

Tests: `tests/vm/lazy-relations.sh` in sen-core (a stub plugin, `LazyStub.cpp`).

### Rules for everything that looks something up

- **Staged and lazy, the same in every plugin:** identifiers first (DOI, arXiv id, ROR, ORCID), without the network where possible; then only the flat data that a menu needs; entities when they are asked for. Ask the **local files** (an indexed query on all
  volumes) before a service: the identifiers are indexed, so the file system is the cache. Never fetch remote data to build a menu.
- **What a person wrote wins.** Enrich fills what is missing and does not overwrite. Fields that the user filled (city, country) are binding for a search; the file name only refines it.
- **Several answers:** let the user choose (`SenChoice.h`); `--auto` takes the best.
- **New entities** go into the Library of the current context and are associated with it (3.4).
- **Addresses:** encode query values with `sensei::EncodeQueryValue()` (`common/UrlQuery.h`), not `BUrl::UrlEncode()`, which garbles letters outside ASCII (`haiku-issues.md`, 11). HTTP goes through `BaseEnricher` / `SenSocketHttp.h`: Haiku's client aborts on
  the empty header that Wikimedia sends.
- **A test run writes into the current context** (authors, topics, institutions): use a context of its own and remove what it made.

### A new plugin: the steps

1. Name the folder for what it does (`sensei/plugins/<name>`); signature `application/x-vnd.sen-plugin.sen-labs.<name>`; the features it needs; `file_types`; `Resources.rdef` (the version in `app_version`, nowhere else).
2. Put what can be tested without Haiku into a plain C++ `core/` (no BeAPI) with `tests/run.sh` on the Mac; the application (`App.cpp`) only translates between messages and the core.
3. Features: `identify` sets `META:TYPE` and makes sure `BEOS:TYPE` exists; `enrich` writes attributes with the names of `SenOnto<Name>.h` (never string literals); a relation type that the plugin resolves needs an entry in the ontology (`sen-oni`, section 8) with `dynamic`, `source_types`, `label`, `inverse_label`, `app`.
4. Settings (if any) through `common/SettingsSession.h` and the form of Shoji (spec in `spec-settings-and-message-template.md`); a plugin without settings has `SEN:plugin:hasSettings` false or no such attribute.
5. `./build.sh` in the VM, `REVISION=N ./package.sh <name>`; the plugin lists itself in `PLUGINS.md` (generated: `tools/overview.py`).
6. **Always query all volumes** when looking for something that exists (a person by an ORCID iD, an institution by a ROR id, a paper by its DOI, a place, an event). A BFS query is made per volume (`BQuery::SetVolume()`), and
   what is looked for is often not on the volume of the file that is being worked on: the Library is in the home folder, a paper may be on another disk. A query on one volume makes **duplicates** (a second institution of
   the same ROR id; a person that is matched by name alone and gets a lower confidence) and nobody notices until the volumes differ. The pattern: the volume of the file first (and make the index there if it is missing), then
   every other volume of the `BVolumeRoster` that `KnowsQuery()` and has the index (a query on an attribute without an index does not work, so skip such a volume; indices are made per volume by `create-sen-indices.sh`).
   `FindLocalFile()` in `plugins/paperboy/PaperStore.cpp` and `AuthorMaker::_FindByOrcid()` are the reference; `sen::lookup::EntryForId()` (`SenLookup.h`) asks all volumes already. Test it with a file on a second volume
   (the VM has `/Develop` next to the boot volume), not only on the boot volume.

## 7. Code conventions

- C++20; native Haiku API at the boundary (BMessage, BNode, BQuery, BEntry), the standard library for internal logic.
- `#pragma once`, never header guards.
- Own classes have no `B` prefix (that is Haiku's). Use the public Haiku API where it serves well; avoid only what is broken, incomplete or private.
- How a relation behaves comes from the config of its type in the ontology (`materialiseAs`, `opensSource`, `inverseOnly`, ...), not from a type name in code.
- Wrong or incomplete data is fixed in the code that writes it, not filled in when it is read.
- The settings of a program are one flattened, typed `BMessage` in `~/config/settings`.
- Words: the file manager of SEN is **Akita**; an attribute has one label everywhere (ontology, Shoji template, Akita); export and provenance say **Attribution(s)**, the movie of Flow says **Credits**.
- Doxygen Javadoc comments: `/** @brief ... @param ... @return ... */`. Comments say why, not what.
- File header (every source, script and resource file):
  `SPDX-License-Identifier: MIT` and `SPDX-FileCopyrightText: <years> SEN Labs e.U.`
- Logging: `spdlog` (HaikuPorts `spdlog_devel`, links `spdlog` and `fmt`, defines `SPDLOG_COMPILED_LIB SPDLOG_FMT_EXTERNAL`) in all SEN code except the Tracker, which is part of the Haiku tree and logs with the platform's macros (`PRINT()` for traces, `ERROR()` from `TrackerSenLog.h`, which writes to the system log); no `printf`/`fprintf` logging and no macros in public headers. Sinks and levels are configuration, not code: `sen_server` reads `SEN_LOG_LEVEL` (`trace`..`off`).
- `BMenu::SetTargetForItems()` sets the target of the items of that menu only, not those of its submenus (`BMenuItem` has no hand in it): a menu of several levels needs the target of every item (`SetTargetOfAllItems()` in the Deskbar view),
  or the messages of the inner items go to the window of the menu and are lost without a trace.
- A window of the server must not quit the server: the shortcut Alt+Q of every window posts `B_QUIT_REQUESTED` to the application. `SenUi::_Show()` replaces it by a close of the window. (`SenServer::QuitRequested()` takes
  the knot away only when the server really quits.)
- A file panel (`BFilePanel`) is in `libtracker`, the server links it. A name of a file that a program suggests should have no characters that mean something in a path or a URL: a browser opens a local SVG
  through a page that names the file by its URL.
- Do not touch legacy attributes of other programs (`META:*` of People, `bepdf:*`); new ones are written beside them.
- Tests run in CI. Logic that needs no BeAPI is tested on Linux; attribute, query and message behaviour runs in a Haiku VM
  (see `haiku-agent-skills/skills/haiku-vm-workflow`).

## 8. Ontologies and the generator

The types of SEN (entities, relations, classification, plugins) are described as [LinkML](https://linkml.io) schemas in `sen-oni/schema/`. A generator
(`sen-oni/generator/oni_gen.py`, see its README) writes from them the Haiku resource definitions (with an `ontology.rdef` that holds the metadata of the ontology) and a C++ header per ontology
(`SenOnto<Name>.h`, namespace `sen::onto::<name>`, with the attribute names, MIME types and the list of indices). Code uses these constants, never string
literals of attribute names; the constants of the core API (`SenAttributes.h`, ...) stay hand written, and a test compares them with the schema.

- **One attribute name, one type.** The generator refuses a schema that defines an attribute twice with a different type or index flag.
- **Shared vocabulary for properties.** Relation properties use the same attribute names as the entities and as Toji (`schema:pageStart`, `oa:start`, `be:line`), so
  columns and queries work across relation types.
- **Indices** are created by the ontology installer (`sen-oni/bin/mime`) and by the SEN server (at start and when a volume is mounted) on every mounted volume that supports
  them; an index is never removed (attribute names are shared with other programs). BFS indexes only the first 255 bytes of a string and no 16 bit values.
- **Times are `B_TIME_TYPE`, indexed as the integer that holds them.** BFS refuses to index the type TIME, so the indices of a time attribute (`schema:startDate`, `schema:endDate`) are made as 64-bit integers (`sen::IndexTypeOf`, used by the server and the installer), and a time is written as a `time_t` (8 bytes). Start and end are kept **only** through `SenTimeAttributes.h` (`sen::timeattr::Store/FuzzyText`): the earliest moment of a start, the latest of an end, and the text of a not-exact value (EDTF, `SenEdtf.h`) in `SEN:startDateEdtf` / `SEN:endDateEdtf` beside it. Shoji, Akita and the temporal navigator all go through it. Dynamic relations that need an interval (Allen's algebra in `sensei/plugins/temporal-navigator`) derive it from these attributes, never from a type: any file with a start has one.
- **Allowed values of an attribute.** An `enum` of the schema is published for each attribute that uses it in the MIME database (`SEN:ATTR:VALUES`, with the Wikidata item as `meaning`, the description of each value as `description` and `allow_custom`; the aliases are not emitted yet). `SenAttrValues.h` reads them, and `sen::FilterPopUpMenu` (`SenFilterMenu.h`) offers them as a list that follows a text field: Shoji and Akita use the same control and the same data, so a new enum value needs a schema change and nothing else. Mind the locking of the control (it is a `BPopUpMenu` whose track thread and menu window the field's window must not wait for under a lock) and read the header comments before changing it.
- **Tests:** `python3 -m unittest discover -s sen-oni/tests` (also in CI) checks the generator, that the committed files are up to date, and that `sento` and `sensei` agree with the schema;
  `sento/tests` runs the TSID tests on Linux, macOS and Haiku; `sen-core/tests/vm/run.sh` is the end-to-end test in the Haiku VM.

