/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2024-2026 SEN Labs e.U.
 */
#pragma once

#include <stdint.h>

/**
 * @file SenMessages.h
 * @brief The message protocol of the SEN server: commands, message fields, relation config keys and status codes.
 *
 * Requests are BMessages whose `what` is a command of sen::cmd and whose fields are named by sen::key. SEN fields are
 * `SEN:camelCase`; the three fields of the reply envelope (`status`, `detail`, `apiVersion`) and `refs` are the exception
 * and read like the usual Haiku fields.
 */

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmultichar"

namespace sen {

/** Version of the message protocol, reported in every reply as sen::key::kApiVersion. */
inline constexpr int32_t kApiVersion = 1;

namespace cmd {

// ---- core
inline constexpr uint32_t kCoreInfo   = 'SCin';
inline constexpr uint32_t kCoreStatus = 'SCst';
/** validate and repair the configuration and the relations of a file */
inline constexpr uint32_t kCoreCheck  = 'SCck';
/** some sanity testing */
inline constexpr uint32_t kCoreTest   = 'SCts';
/** find the entry_ref for a `SEN:ID` */
inline constexpr uint32_t kQueryRefForId = 'SQri';
/** find the `SEN:ID` for an entry_ref */
inline constexpr uint32_t kQueryIdForRef = 'SQir';

// ---- the settings of the server (the settings window, sen_settings, asks for them; the plugins have their own, see sensei::cmd::kSettings)
/** The settings of the server for the form of the settings window (see SenSettingsForm.h): the reply has `settings`, `schema` and `defaults` (messages) and `result`. */
inline constexpr uint32_t kCoreSettings    = 'SCsg';
/** Change settings of the server: `settings` holds the changed values, each under its path key (the whole message after a revert or defaults); the server checks them,
 *  applies what is valid and stores it. The reply has `result` and `detail` (why a value was refused) and the settings as the server now has them (`settings`). */
inline constexpr uint32_t kCoreSettingsSet = 'SCss';

/** `what` of the messages that hold the flavor of a relation direction in resource files (see sen::conf). */
inline constexpr uint32_t kRelationDefinition = 'SCrd';

// ---- the Library of a context
/**
 * Where entities (people, books, movies...) that SEN or a plugin makes are put: every context has a Library, a folder with a folder for each entity type
 * (`People`, `Books`...), and what is made new goes into the Library of the current context, not into the folder of the file that it was found at. Request fields:
 * `SEN:context` (the name of a context; default the current one), `SEN:type` (an entity type, `entity/x-vnd.sen-labs.entity.person`: the answer is the folder of that type, else the Library
 * itself), `SEN:create` (bool, default true: folders that are not there are made). The reply has `refs` (the folder), `SEN:libraryPath` (its path) and `SEN:context` (the context that was
 * used), and `result` (B_ENTRY_NOT_FOUND: no such context; B_BAD_VALUE: not an entity type). A program that has no answer (no server) puts its entities where it did before. See SenLibrary.h.
 */
inline constexpr uint32_t kContextLibrary = 'SClb';

// ---- configuration and classification
/** returns the static configuration as a message, read-only for now */
inline constexpr uint32_t kConfigGet = 'SCge';
/** add a classification entity (fields: context, type, name) */
inline constexpr uint32_t kClassificationAdd  = 'SZad';
/** get a classification by context and name */
inline constexpr uint32_t kClassificationGet  = 'SZge';
/** find classifications, optionally filtered by context(s), type(s) and/or names */
inline constexpr uint32_t kClassificationFind = 'SZfi';
/** Put the files (refs) into all sticky classifications (see attr::kSticky): the file manager sends it for a file that it has made. */
inline constexpr uint32_t kClassificationApplySticky = 'SZas';

// ---- relations
inline constexpr uint32_t kRelationsGet                 = 'SRge';
inline constexpr uint32_t kRelationsGetAll              = 'SRga';
/** contained (self) relations of one type */
inline constexpr uint32_t kRelationsGetSelf             = 'SRsg';
/**
 * Make the entities that the items of a relation stand for (a relation with `SEN:materialiseAs`, see conf::kMaterialiseAs: the events of a calendar). Request: key::kSourceRef is the
 * file that holds the items (the calendar), key::kRelationType the relation type, and key::kRelationProperties one message for each item, as the file of the item has its attributes
 * (the identifier, the times, key::kItemId). An entity that is there already (found by its identifier) is found again, none is made twice. Answered with sen::key::kResult and one
 * sensei::key::kTargets message for each item that has an entity now, with key::kTargetRef (the entity file) and key::kItemId (the item). B_NOT_SUPPORTED: the relation makes no entities
 * (it has no `SEN:materialiseAs`): what is kept is the file of the relation. Optional: key::kDestinationRef, a folder to make the entities in (what is dropped in a folder is made there,
 * and a copy of an entity that is kept elsewhere is made too); without it they are made in the Library of the entity type, and an entity that is kept is found. The server also stores the
 * relation Contains between the file and each entity, and takes away such a relation to an entity of the same item that is gone (deleted, or in the Trash). For a lazy relation (conf::kLazy)
 * the items are pending items (only key::kItemId is needed): each becomes the relation itself to its entity, and is no longer pending.
 */
inline constexpr uint32_t kRelationsMaterialise         = 'SRmt';
/**
 * A plugin hands the items of a relation of a file to the server, which stores them (a plugin never writes a relation attribute itself): a relation type with `SEN:lazy` (conf::kLazy), the
 * citations of a paper. Request: key::kSourceRef, key::kRelationType, and sensei::key::kTargets one message for each item, as for sensei::cmd::kResolve: key::kItemId is the key of the
 * item (`doi:...`, `arxiv:...`, `openalex:W...`, else a hash of what identifies it), sensei::key::kName what the menus show for an item that is no file yet (authors, year, title), the
 * other fields are the properties of the relation (named like the attributes of the entity, so that it is made from them: dc:title, dc:identifier...). An item with
 * key::kTargetRef (a file that is there: found by a local query) becomes a relation to that file; an item without one is kept as a pending item (key::kPending) in the attribute of the
 * relation, until the entity it stands for is made (key::kMaterialisePending, or kRelationsMaterialise with the item). The items of a key replace the pending items of that key that were
 * stored before; several items of one key are several places that cite the same work (one set of properties each). Answered with key::kResult and kCount (the items stored).
 */
inline constexpr uint32_t kRelationsStoreItems          = 'SRst';
inline constexpr uint32_t kRelationsGetAllSelf          = 'SRsa';
inline constexpr uint32_t kRelationsGetCompatible       = 'SRgc';
inline constexpr uint32_t kRelationsGetCompatibleTypes  = 'SRgt';
inline constexpr uint32_t kRelationsGetNewTarget        = 'SRgn';
inline constexpr uint32_t kRelationAdd                  = 'SRad';
inline constexpr uint32_t kRelationRemove               = 'SRrm';
/** change the properties, target or type of an existing relation */
inline constexpr uint32_t kRelationUpdate               = 'SRup';
inline constexpr uint32_t kRelationsRemoveAll           = 'SRra';
/** Take away every reference to a file that is gone for good: what other files keep of it in SEN:TO and SEN:META (one-way relations, the inverse side of the others, associations
 *  with a context or topic). Sent by Akita when files are deleted (the Trash is emptied, or a delete on the spot), before the file is removed. A file that is moved to the Trash keeps
 *  its relations (they come back when it is restored); sen::trash::IsInTrash() files do not count as present in the meantime. Request: sen::attr::kId (the SEN:ID that the file has),
 *  key::kSourceRef (the file, optional: it is the one that is deleted). Nothing is removed when another file has the ID (a copy that is kept). Needs no answer; kCount of the reply is
 *  the number of references removed. */
inline constexpr uint32_t kRelationsRemoveReferences    = 'SRrr';
/** Remove the relations that the sender made of a file (the sets whose provenance is the signature of the program that sends this, or `pav:importedBy` of the request), at the file and,
 *  as the opposite direction, at the others, also those that point to the file; read-only sets and those of other programs stay. For a program that makes relations again from what it
 *  knows now (an enricher) and has to take away what it made before, for an entity that the server does not clear itself because it is not the file that was enriched (the Reference of
 *  a paper). Request: key::kSourceRef (the file), "types" (strings, relation types: only those; default all). The reply has key::kCount, the number of relations removed. */
inline constexpr uint32_t kRelationsRemoveMadeBy        = 'SRrb';

// ---- plugins
/** Enrich files with a plugin (refs: the files; wipe: replace what they have, default true; auto: take the best answer without asking). The server chooses the plugin: the
 *  enrichment plugins that say in their file types that they handle the type of a file, the first of them gets the file. A file that no plugin handles is told to the user with a
 *  notification. Answered with sen::key::kResult (B_OK if a plugin was started for at least one file). Any client (Akita, a script) asks the server and none looks for plugins itself. */
inline constexpr uint32_t kEnrichRefs = 'SEnr';

// ---- maintenance
/** Repair the indices of SEN on all volumes (see sen::stats::RepairIndices): an index whose query stops at a stale entry or does not find files that have the attribute is made again
 *  and the files that carry the attribute are reindexed. Only the damaged ones, with kForce all indices of SEN. Fast: the files are the SEN objects (those with a SEN:ID), kDeep opens every
 *  file of the volume (found through the name index; a minute on a large one, and needed when the index of SEN:ID itself is damaged). Runs in a thread of its own and is answered when done: sen::key::kResult (B_OK if
 *  everything that was damaged is repaired), kDetail (the report as text), kIndicesDamaged, kIndicesRepaired and kAttributesRewritten (int32). After the indices the references to files that are gone (a file deleted with another program) are removed
 *  (kRelationsRemoveReferences for each id that the check finds, see RunCheck), kDanglingRemoved says how many. One repair at a time: B_BUSY otherwise. */
inline constexpr uint32_t kRepairIndices = 'SRix';

// ---- Tracker integration
inline constexpr uint32_t kOpenRelationTarget     = 'STot';
inline constexpr uint32_t kOpenRelationView       = 'STrv';
/** open a folder with all outgoing relations of a file in one list, of all types (refs: the file): "Open related..." itself */
inline constexpr uint32_t kOpenAllRelationsView   = 'STra';
/** the server asks the file manager (Akita) to open the folder of the relations of one type of a file (refs: the file, SEN:relationType): what a
 *  classification chosen in the menu of SEN shows, the files that have it. Answered with sen::key::kResult; a Tracker without SEN does not know it. */
inline constexpr uint32_t kOpenRelationsOfType    = 'STro';
/** ask Tracker (Akita) for the files that are selected in its active window: the reply has them as refs (none if there is no selection) */
inline constexpr uint32_t kGetSelection           = 'STgs';

// ---- what is open and selected in Akita, for a view that follows it (the graph window): the view observes Akita with BHandler::StartWatching(Akita, kSelectionNotice)
/** what of the notices of Akita (BHandler::SendNotices): "folder" (ref, the folder of the window that is used), and "refs", the selected files, or, with nothing
 *  selected, "shown", the files of the folder (the targets of links; at most 2000). Sent when one of these changes. */
inline constexpr uint32_t kSelectionNotice        = 'STsn';
/** ask Akita to send the notice now, also if nothing changed (after StartWatching) */
inline constexpr uint32_t kReportSelection        = 'STsq';
/** ask Akita to show a file in its folder, selected (refs): a window for each folder, or in the window that is used if Akita browses in a single window */
inline constexpr uint32_t kShowFile               = 'STsf';
inline constexpr uint32_t kOpenRelationTargetView = 'STtv';

// ---- applications that manage the types (our FileTypes, see sen::kFileTypesSignature)
/** Open an attribute of a MIME type: the type that has it (kMimeType) and the name of the attribute (kAttributeName). The application
 *  decides what to do: the one of SEN selects the type, closes the dialog of any other attribute and opens one for this. */
inline constexpr uint32_t kOpenMimeAttribute      = 'SOma';

// ---- replies
inline constexpr uint32_t kReplyInfo      = 'SCri';
inline constexpr uint32_t kReplyStatus    = 'SCrs';
inline constexpr uint32_t kReplyRelations = 'SCre';

// ---- the Deskbar menu of SEN (messages of the item in the Deskbar to the server, which shows the windows)
/** show the window with the overview of SEN: objects, types and relations */
inline constexpr uint32_t kUiShowInfo     = 'SUin';
/** show the window that checks for inconsistencies */
inline constexpr uint32_t kUiShowCheck    = 'SUck';
/** report a problem: the server asks how, packs its log into a file on the Desktop and opens a message in Mail or a new issue for the user to send */
inline constexpr uint32_t kUiSendLog      = 'SUlg';
inline constexpr uint32_t kUiShowSettings = 'SUse';
inline constexpr uint32_t kUiShowAbout    = 'SUab';
/** open the query with all SEN objects (the files with a SEN:ID): the knowledge graph as a flat list */
inline constexpr uint32_t kUiOpenObjects  = 'SUob';
/** open the graph of the objects and their relations (the Knot with the SEN key, or its menu): a window with the nodes, the relations as edges; with a file (refs) the graph is centred on it, and without one on the file that is selected in Tracker */
inline constexpr uint32_t kUiOpenGraph          = 'SUgr';
/** open the query with the entities of a classification type (kType) */
inline constexpr uint32_t kUiOpenClassification = 'SUcl';
/** open the query with the files that are classified by an entity (refs: the file of the entity) */
inline constexpr uint32_t kUiOpenClassified = 'SUcd';
/** open the query with the SEN plugins that are installed (with key::kFeature: only those that offer that feature) */
inline constexpr uint32_t kUiOpenPlugins = 'SUpl';
/** show the About window of a plugin: it is started with B_ABOUT_REQUESTED (kPluginSignature: its signature) */
inline constexpr uint32_t kUiShowPluginAbout = 'SUpa';
/** make a context the current one (kContext: its name) */
inline constexpr uint32_t kUiSetContext   = 'SUcx';
/** the user wants to quit SEN: asks first, as copies of files get no new SEN:ID without the server */
inline constexpr uint32_t kUiRequestQuit  = 'SUqt';
/** restart the server: it quits and is started again (by the launch daemon, as a service, or by a command of its own if it was started by hand) */
inline constexpr uint32_t kUiRequestRestart = 'SUrs';
/** restart Akita (the Tracker of SEN, the command `akita restart`: it quits and is started again), if it is installed */
inline constexpr uint32_t kUiRestartAkita = 'SUra';
/** open the folder with the contexts (the Context item of the Deskbar menu itself) */
inline constexpr uint32_t kUiOpenContexts = 'SUoc';
/** show the window that exports contexts as RDF (N-Quads) */
inline constexpr uint32_t kUiShowExport = 'SUxp';
/** show the window that imports RDF (N-Quads) into a context */
inline constexpr uint32_t kUiShowImport = 'SUim';
/** make a new context: its folder is made in the folder of the contexts, which is shown in Tracker with the new one selected and its name being edited */
inline constexpr uint32_t kUiNewContext = 'SUnx';
/** open the folder with the ontologies (a file for each, with the attributes of the ontology) in Tracker */
inline constexpr uint32_t kUiOpenOntologies = 'SUon';
/** show an ontology in Tracker, in its folder, selected (refs: its file) */
inline constexpr uint32_t kUiOpenOntology = 'SUoo';
/** show a type of an ontology in FileTypes (kType: the MIME type), at one of its attributes if there is kAttributeName */
inline constexpr uint32_t kUiOpenType = 'SUot';
/** have the installer of the ontologies (sen_oni) bring them up to date with the packages now, without waiting for a package to change */
inline constexpr uint32_t kUiUpdateOntologies = 'SUou';
/** ask which application opens the entity types that a plugin is the preferred application of (the server asks by itself after the ontologies were installed) */
inline constexpr uint32_t kUiShowTypeApps = 'SUta';
/** show SENricherr, the window for missing metadata: the files of contexts that no plugin has described (no semantic type, or no technical provenance, SenProvenance.h), and enrich them.
 *  Without a messenger (the Deskbar menu) it works on the current context only.
 *  A program that wants to know before it shows the graph names the contexts (kContext, one for each; none: all) and the access levels that it shows (kAccessLevels), and puts its
 *  messenger in sensei::key::kReplyTo: the server answers with kReplyStatus (kStatus 200), and later sends kUiMetadataChecked. Nothing is shown when no file is missing anything. */
inline constexpr uint32_t kUiShowMetadata = 'SUmd';
/** to the program that asked with kUiShowMetadata: whether it shall go on (kProceed) */
inline constexpr uint32_t kUiMetadataChecked = 'SUmc';

}	// namespace cmd

namespace key {

// ---- reply envelope: in every reply, whatever the request
/** int32: a SEN status code, see sen::status */
inline constexpr char kStatus[]     = "status";
/** string: what happened, for people and logs */
inline constexpr char kDetail[]     = "detail";
/** int32: sen::kApiVersion of the server */
inline constexpr char kApiVersion[] = "apiVersion";
/** int32: the technical `status_t` of the operation (what `strerror()` understands) */
inline constexpr char kResult[]     = "result";

// ---- common request fields
/** string, field of kCoreSettings and kCoreSettingsSet: whose settings are meant. kScopeCore (default): the server itself; kScopePlugins: what all plugins share (key::kExtractInto, kAskIfSeveral, kMaxEntities, kMyself). */
inline constexpr char kScope[]   = "SEN:scope";
inline constexpr char kScopeCore[]    = "core";
inline constexpr char kScopePlugins[] = "plugins";
/** bool, field of kCoreSettings: only the values are wanted (a plugin reads them), not the choices of the fields of the settings window, which take a while to collect. */
inline constexpr char kValuesOnly[] = "SEN:valuesOnly";
/** kScope: the settings of the feature Enrich (the node *Enrich* below *Plugins*): key::kEnrichOnDemand. Read it with sen::plugins::EnrichOnDemand(). */
inline constexpr char kScopeEnrich[]  = "enrich";

/** uint32 command to perform, sent by Tracker */
inline constexpr char kAction[]         = "SEN:action";
inline constexpr char kFilter[]         = "SEN:filter";
inline constexpr char kContext[]        = "SEN:context";
inline constexpr char kName[]           = "SEN:name";
/** bool: the Shift key was held when a menu item was chosen (the Deskbar menu tells the server: it makes a classification or a context sticky or not) */
inline constexpr char kShift[]          = "SEN:shift";
inline constexpr char kType[]           = "SEN:type";
/** string: the path of a folder (the Library, in the answer to kContextLibrary) */
inline constexpr char kLibraryPath[]     = "SEN:libraryPath";
/** bool, with kContextLibrary: make the folders that are not there (default true) */
inline constexpr char kCreate[]          = "SEN:create";
/** string: the application signature of a plugin */
inline constexpr char kPluginSignature[] = "SEN:pluginSignature";
/** string: a feature of plugins (sensei::feature: "enrich", "navigate"...) */
inline constexpr char kFeature[]         = "SEN:feature";
inline constexpr char kCount[]          = "SEN:count";
/** bool, with kRepairIndices: make all indices of SEN again, not only the damaged ones */
inline constexpr char kForce[]          = "SEN:force";
/** bool, with kRepairIndices: find the files to reindex through the name index of the volume (all files), not through the index of SEN:ID (the SEN objects) */
inline constexpr char kDeep[]           = "SEN:deep";
/** int32 in the answer to kRepairIndices: the indices that were found damaged / that were made again / the attributes that were written again */
inline constexpr char kIndicesDamaged[]   = "SEN:indicesDamaged";
inline constexpr char kIndicesRepaired[]  = "SEN:indicesRepaired";
inline constexpr char kAttributesRewritten[] = "SEN:attributesRewritten";
/** (int32) the references to files that do not exist any more that Check & Repair removed: in the answer to kRepairIndices */
inline constexpr char kDanglingRemoved[]  = "SEN:danglingRemoved";
/**
 * kEnrichRefs gives a plugin all the files of the request that are for it, as one list: it enriches them one after the other. With a messenger in the field
 * sensei::key::kReplyTo, the plugin sends it a message for every file (sensei::cmd::kResult: `refs` the file, sensei::key::kResult, kDetail), and the server one with
 * kEnrichDone and the `refs` of the list when the plugin has ended; the answer of the server has the `refs` of the files that a plugin was found for.
 */
// (kEnrichRefs may name contexts, kContext for each: what a plugin makes of the files goes into them instead of the current one; see sen::contexts::Targets())
/** bool, with kEnrichRefs: ask and tell nothing on the screen (no dialog, no notification: the best match is taken) */
inline constexpr char kQuiet[]            = "SEN:quiet";
/** bool, with kClassificationApplySticky: only the contexts that the request names (kContext), nothing that is locked: for a file that was there before */
inline constexpr char kContextsOnly[]     = "SEN:contextsOnly";
/** bool: the message says that a plugin has ended with the files in `refs` */
inline constexpr char kEnrichDone[]       = "SEN:enrichDone";
/** bool, with kUiMetadataChecked: the program that asked shall go on */
inline constexpr char kProceed[]          = "SEN:proceed";
/** int32, with kUiShowMetadata: the access levels (sen::access::Levels) of what is looked at; missing: all */
inline constexpr char kAccessLevels[]     = "SEN:accessLevels";
/** bool: also return the properties of relations */
inline constexpr char kWithProperties[] = "SEN:withProperties";
/** bool: also return the configuration of relations */
inline constexpr char kWithConfigs[]    = "SEN:withConfigs";
/**
 * bool, with a request for relations or classifications: whether private things are in the answer. Missing: only while the current context is private (sen::contexts::ShowsPrivate()).
 * A program that asks for its own work, not to show what it finds, asks with true.
 */
inline constexpr char kWithPrivate[]    = "SEN:withPrivate";
/** bool: the user was asked and said yes: the restricted and private files of this request may be looked up online. It counts for this request alone, and goes to the plugin with it. */
inline constexpr char kLookupAllowed[]  = "SEN:lookupAllowed";
/** bool, with a request for relations: never ask the user whether something may be looked up (a menu that is only looked at): what is held back is not looked up then */
inline constexpr char kNoQuestion[]     = "SEN:noQuestion";
/** bool, in a reply about relations: something was not looked up online, as the file is restricted or private */
inline constexpr char kHeldBack[]       = "SEN:heldBack";
/** bool in kRelationsGet: only the config of the type (and the SEN:ID of the source) is wanted, not the targets: answered at once also for a relation that a plugin works out slowly (the file manager makes the folder first, and asks for the targets after it) */
inline constexpr char kConfigOnly[]     = "SEN:configOnly";
inline constexpr char kIncludeTypes[]   = "SEN:includeTypes";
inline constexpr char kExcludeTypes[]   = "SEN:excludeTypes";

// ---- configuration paths in the config message
inline constexpr char kConfigPath[]            = "SEN:configPath";
inline constexpr char kClassificationPath[]    = "SEN:classificationPath";
inline constexpr char kClassificationPathRef[] = "SEN:classificationPathRef";
inline constexpr char kContextPath[]           = "SEN:contextPath";
/** int32 in the settings: the modifier key of the SEN mode of a drag (B_COMMAND_KEY, B_OPTION_KEY, B_CONTROL_KEY or B_SHIFT_KEY) */
inline constexpr char kModifierKey[]           = "SEN:modifierKey";
/** bool in the settings: no longer used (the file ~/config/settings/launch/akita says whether Akita is used instead of Tracker, see the command akita) */
inline constexpr char kUseAkita[]              = "SEN:useAkita";
/** bool in the settings: the FileTypes of SEN (sen::kFileTypesSignature) is used where SEN shows a type, if it is installed; default true */
inline constexpr char kUseSenFileTypes[]       = "SEN:useFileTypes";
/** bool in the settings: the windows of SEN that have a dark and a light look (the graph window, for now) are dark (true) or light (false); not there: as the colours of the system are */
inline constexpr char kDarkMode[]               = "SEN:darkMode";
/** bool in the settings: the graph follows what is open and selected in Akita, and shows there what is clicked in it; default false */
inline constexpr char kGraphSync[]              = "SEN:graphSync";
inline constexpr char kGraphLayout[]            = "SEN:graphLayout";   ///< string: "neural" (the default) or "circular"
/** string in the settings: the name of the current context (global if there is none) */
inline constexpr char kCurrentContext[]        = "SEN:currentContext";
inline constexpr char kContextPathRef[]        = "SEN:contextPathRef";
/** bool in the settings: what is made new (a file, a relation, the entities that plugins make) belongs to the current context as if it were sticky: it gets an association relation to
 *  it (default true; off: only the classifications and the context that were locked in the menu, SEN:sticky, are applied). The default context is every file and never applies. */
inline constexpr char kAssociateContext[]      = "SEN:associateCurrentContext";
/** string in the settings: the name of the Library folder in the home folder (default config::kLibraryDir, `Library`); an existing folder is not moved */
inline constexpr char kLibraryName[]           = "SEN:libraryName";
/** string in the settings: where plugins put the entities that they find in a file (the authors of a book, the cast of a movie): kExtractIntoFiles (default, a file for each in the
 *  Library, related to the file) or kExtractIntoAttributes (only as names in the attributes of the file itself). Read it with sen::plugins::ExtractEntitiesIntoFiles(). */
inline constexpr char kExtractInto[]           = "SEN:extractEntitiesInto";
inline constexpr char kExtractIntoFiles[]      = "files";
inline constexpr char kExtractIntoAttributes[] = "attributes";
/** bool in the settings: if a lookup of a plugin finds several answers (several books for a title), ask which one is meant (default true); off: the best one is taken.
 *  Read it with sen::plugins::LoadSharedSettings(). */
inline constexpr char kAskIfSeveral[]          = "SEN:askIfSeveral";
/** int32 in the settings: the most entities of a type that a plugin makes of one file (authors, actors, ...; default 10): 0 (None) to kMaxEntitiesLimit, which is "All" (no limit of
 *  the user's: a plugin gets kMaxEntitiesInternal). Read it with sen::plugins::LoadSharedSettings(). */
inline constexpr char kMaxEntities[]           = "SEN:maxEntities";
inline constexpr int32 kMaxEntitiesDefault     = 10;
inline constexpr int32 kMaxEntitiesLimit       = 100;
/** what a plugin gets as the most entities when the setting is "All" (a number of its own so that a plugin never has to ask whether there is a limit) */
inline constexpr int32 kMaxEntitiesInternal    = 255;
/** string in the settings: who the user is, `Name <address>`, an address, or the name of a person (the field *Myself* of the node *Plugins*; "" if the user did not say). Read it with
 *  sen::plugins::LoadSharedSettings(). */
inline constexpr char kMyself[]                = "SEN:myself";
/** bool in the settings of the scope kScopeEnrich: a plugin that needs a place or a thing to be enriched first (the spatial navigator, for a place that has no position yet) enriches it
 *  when the user asks for what it needs (default true); off: it says what is missing and the user enriches it. Read it with sen::plugins::EnrichOnDemand(). */
inline constexpr char kEnrichOnDemand[]        = "SEN:enrichOnDemand";

// ---- relations
/** the relations of a source: relation type names in a request, nested relation messages in a result */
inline constexpr char kRelations[]          = "SEN:relations";
/** short name of the relation type */
inline constexpr char kRelationName[]       = "SEN:relationName";
/** label used for a particular relation */
inline constexpr char kRelationLabel[]      = "SEN:relationLabel";
/** unique relation MIME type */
inline constexpr char kRelationType[]       = "SEN:relationType";
/** relation root (pointer), used in nested relations (self or n-ary) */
inline constexpr char kRelationRoot[]       = "SEN:relationRoot";
/** properties of one relation */
inline constexpr char kRelationProperties[] = "SEN:relationProperties";
/**
 * identifier of a single relation (a TSID). It is named like an attribute of a relation file because the properties of a
 * relation are shown as attributes of the file, and edited there. Only present where several property sets of one type exist between the same
 * two files; it is the same for a relation and its opposite direction.
 */
inline constexpr char kRelationId[]         = "SEN:REL:relationId";
/** in the properties of a relation: the SEN:IDs of the sticky classifications of the time when it was made (a string field, one value each) */
inline constexpr char kClassifications[]    = "SEN:classifications";
/** in the properties of a relation: bool, the target does not exist (any more); a dangling relation */
inline constexpr char kTargetMissing[]      = "SEN:REL:missing";
/** remove: bool, remove all relations of the type to the target, not only one */
inline constexpr char kAllRelations[]       = "SEN:allRelations";
/** update: the new target of the relation (entry_ref), it moves to that target */
inline constexpr char kNewTargetRef[]       = "SEN:newTargetRef";
/** update: the new type of the relation, it becomes a relation of that type */
inline constexpr char kNewRelationType[]    = "SEN:newRelationType";
/** the configurations of several relation types, keyed by relation type */
inline constexpr char kRelationConfigMap[]  = "SEN:relationConfigMap";
/** the configuration of one relation type (from the MIME type of the relation) */
inline constexpr char kRelationConfig[]     = "SEN:relationConfig";
/** selected relation target in nested relations (self or n-ary) */
inline constexpr char kItemId[]             = "SEN:itemId";
/**
 * A pending item of a lazy relation (conf::kLazy): what stands for a file that is not there yet (a work that a paper cites, before it is an entity). It is stored like any other relation in
 * the attribute of the relation, a field with one or more sets of properties, but the field is named by the key of the item (`doi:...`, `arxiv:...`: key::kItemId of the plugin's item) and not
 * by the `SEN:ID` of a target, and each set has this property (bool, true). The server leaves such fields out when it resolves a relation (they have no target to resolve, are not in `SEN:TO`
 * and have no inverse); key::kResolvePending asks for them. The set keeps the properties of the relation to be, and sensei::key::kName for the menus.
 */
inline constexpr char kPending[]            = "SEN:REL:pending";
/** bool in kRelationsGet: also answer the pending items of a lazy relation (key::kPendingItems), for the menus */
inline constexpr char kResolvePending[]     = "SEN:resolvePending";
/** in the reply of kRelationsGet with key::kResolvePending: a message (B_MESSAGE_TYPE) for each key of a pending item, the first of its sets with key::kItemId, next to key::kRelations */
inline constexpr char kPendingItems[]       = "SEN:pendingItems";
/** in the attribute of a lazy relation (conf::kLazy): when its items were worked out (B_TIME_TYPE, seconds); a file with it is not asked again, also when nothing was found */
inline constexpr char kResolvedAt[]         = "SEN:REL:resolvedAt";
/** bool in kRelationsGet: make the entities of the pending items first (the folder of a lazy relation), so that every item is a target */
inline constexpr char kMaterialisePending[] = "SEN:materialisePending";
/** the source of a relation as entry_ref, named the way Haiku names it */
inline constexpr char kSourceRef[]          = "refs";
inline constexpr char kSourceId[]           = "SEN:sourceId";
inline constexpr char kTargetId[]           = "SEN:targetId";
inline constexpr char kTargetRef[]          = "SEN:targetRef";
/** where the entities of a materialise request are made (an entry_ref of a folder), instead of the Library of their type */
inline constexpr char kDestinationRef[]     = "SEN:destination";
/** the type of a target, used to find compatible relations */
inline constexpr char kTargetType[]         = "SEN:targetType";
/** maps `SEN:ID` to entry_refs, sent in relation replies */
inline constexpr char kIdToRefMap[]         = "SEN:idToRef";
/** message: the name to show for each target (by SEN:ID), next to kIdToRefMap: the title of the file (dc:title), the short
 *  description of a MIME type, else the name of the file */
inline constexpr char kIdToNameMap[]        = "SEN:idToName";
/** string, with kOpenMimeAttribute: the MIME type that has the attribute */
inline constexpr char kMimeType[]           = "SEN:mimeType";
/** string, with kOpenMimeAttribute: the name of the attribute (SEN:attr:name) */
inline constexpr char kAttributeName[]      = "SEN:attr:name";
/** int64: the context of the relation menus of Tracker (its configs, the result of the server) that an item belongs to: the item message carries
 *  this id, not a copy of the data (see RelationContext in Tracker) */
inline constexpr char kRelationContext[]    = "SEN:relationContext";
inline constexpr char kRelationNode[]       = "SEN:relationNode";	// ref of a file in a view of contained relations (a bookmark)
/** message, with add: properties of the opposite direction that replace the ones it gets from the relation (e.g. its own label) */
inline constexpr char kInverseProperties[]  = "SEN:inverseProperties";
/** bool, with removeAll: only stale relations are removed: those that are read-only (what the installer of ontologies made) and those whose
 *  target is gone (its file was replaced), not the relations that users made to files that exist; it implies kOverride */
inline constexpr char kStaleOnly[]          = "SEN:staleOnly";
/** bool, with remove, update and removeAll: also changes the relations that are read-only (for the installer of ontologies) */
inline constexpr char kOverride[]           = "SEN:override";

}	// namespace key

/** Values of sen::key::kFilter. */
namespace filter {
inline constexpr char kCompatible[] = "compatible";
}

/**
 * Keys of the configuration of a relation type: the resource `SEN:REL:CONFIG` of the MIME type of the relation, and the
 * message fields derived from it. The `SEN:relation` and `SEN:inverse` entries are messages (what `'SCrd'`) that hold the
 * label and properties of the relation and of its opposite direction.
 */
namespace conf {

/** the forward direction (label, default properties) */
inline constexpr char kRelation[]      = "SEN:relation";
/** the opposite direction; written to the target of a bidirectional relation */
inline constexpr char kInverse[]       = "SEN:inverse";
/** bool, default true: SEN writes the opposite relation to the target. Associations are unidirectional. */
inline constexpr char kBidirectional[] = "SEN:bidir";
/** bool: resolved at run time (by a plugin or a query), never stored, read-only */
inline constexpr char kDynamic[]       = "SEN:dynamic";
/** bool: reflexive; the relation lives inside the source file (shown as "contained") */
inline constexpr char kSelf[]          = "SEN:self";
/**
 * string: the entity type (`entity/x-vnd.sen-labs.entity.event`) that an item of the relation stands for. The items of a contained relation are places in the file of the source (the
 * events of a calendar file), not files of their own. With this the plugin of the relation can make the entity of an item (see cmd::kRelationsMaterialise): an item that is kept in the
 * Library is the entity, and the relations of the entity are those of the item. Without it the file of the relation is what is kept (a deep link: the references of a PDF).
 */
inline constexpr char kMaterialiseAs[] = "SEN:materialiseAs";
/**
 * string, a property of an ITEM: the signature of the plugin that makes the entity of the item. For a relation type that many plugins use and that so says neither what its items are
 * nor who makes them (Contains): the item says both, with kMaterialiseAs, e.g. the works of a bibliography, which are made References by the plugin of papers. Only the signature
 * of a SEN plugin counts.
 */
inline constexpr char kMaterialiseBy[] = "SEN:materialiseBy";
/**
 * message, in the config of a relation type: the kinds of the relation that are read their own way, each a string named after the kind with the label of the opposite direction
 * ("lists" = "listed in"). A set with that kind (SEN:REL:Kind) is labelled with it, and the other end with the opposite one. Schema annotation `kind_labels`.
 */
inline constexpr char kKindLabels[]     = "SEN:kindLabels";
/**
 * bool: opening a target of the relation leads to one of its sources: a Reference is read in a file that publishes it (the relation Publication). The file manager shows that file in its
 * folder ("Reveal target"). Schema annotation `opens_source`.
 */
inline constexpr char kOpensSource[]    = "SEN:opensSource";
/**
 * bool: working the relation out asks a service on the internet (slow, and the place of a quota or a permission): a view that
 * shows many relations at once ("all relations") does not ask for it; opening the relation itself does. Independent of kDynamic and kSelf.
 */
inline constexpr char kRemote[]        = "SEN:remote";
/**
 * bool: the relation is offered from the side of its target only: its forward direction (the label of the relation, "contains") is not listed with the relations of a file, the opposite one
 * ("contained in") is. For a relation whose forward direction is shown by the self relation of the same file ("Open contained" lists what a file contains), so that it is not there twice.
 * Schema annotation `inverse_only`.
 */
inline constexpr char kInverseOnly[]    = "SEN:inverseOnly";
/**
 * string: a relation type by which one target of this relation can be another form of another target, as a file is a publication of a work. Such a target is left out of the
 * list while what it is a form of is in it: the authorship of an author lists a work once, not again for each of its files. The relation itself stays, at both ends. Which of
 * two targets is the form is told by the source types of the named relation. Schema annotation `folded_by`.
 */
inline constexpr char kFoldedBy[]       = "SEN:foldedBy";
/**
 * bool: the relation is worked out once and then stored (lazily): the first time it is asked for at a file that has no stored set of it, the server asks the application of the
 * relation (as for a dynamic one) and stores the answer at the source; later the stored set is read. Items whose targets are no files yet are kept as pending items and become
 * entities (kMaterialiseAs) when the relation is opened as a folder. The citations of a paper. Schema annotation `lazy`.
 */
inline constexpr char kLazy[]           = "SEN:lazy";
/**
 * strings: the relation can start only at files of these types (without it, at any file). A type is a MIME type or the
 * start of one, e.g. a supertype ("audio"), like the filters for the templates of a new file.
 */
inline constexpr char kSourceTypes[]        = "SEN:sourceTypes";
/**
 * strings: attributes that make a file a start of the relation (a relation that is worked out when it is asked for: dynamic): it is offered at every file that has one of them, whatever its type
 * (the temporal relations at any file that has a `schema:startDate`). It is an alternative to kSourceTypes: a file that fits one of the two gets it; kExcludeSourceTypes still wins.
 */
inline constexpr char kSourceAttributes[]   = "SEN:sourceAttributes";
/** strings: the relation cannot start at files of these types (same kind of types); this wins over kSourceTypes */
inline constexpr char kExcludeSourceTypes[] = "SEN:excludeSourceTypes";
/**
 * strings: the relation can end only at files of these types (same kind of types). Without it a relation that is stored at both ends (kBidirectional) ends at
 * the files that it can start at (kSourceTypes), and one that is not at any file.
 */
inline constexpr char kTargetTypes[]        = "SEN:targetTypes";
/** strings: the relation cannot end at files of these types; this wins over kTargetTypes */
inline constexpr char kExcludeTargetTypes[] = "SEN:excludeTargetTypes";
/** string: the name of the group of relations that this one belongs to (Personal, Family, Professional...): the menus of relations show the group as a submenu */
inline constexpr char kGroup[]              = "SEN:group";

}	// namespace conf

/** Names of folders below the SEN settings folder. */
namespace config {
inline constexpr char kClassificationsDir[] = "classifications";
inline constexpr char kContextsDir[]        = "contexts";
/** the context that is there at first and when none was chosen: contexts are not nested, it is only the default one (it was called "global" before) */
inline constexpr char kContextDefault[]     = "default";
/** the old name of the default context: its folder is renamed when the server starts */
inline constexpr char kContextGlobalLegacy[] = "global";
/** the file with the settings of SEN in its settings folder (~/config/settings/sen), a flattened message */
inline constexpr char kSettingsFile[]       = "sen.settings";
/** the Library of the default context, in the home folder (`~/Library`, the name can be set: key::kLibraryName); that of another context is `~/Library/<name>`, unless the context says otherwise (attr::kLibraryPath) */
inline constexpr char kLibraryDir[]         = "Library";
/** the folder with the query files that the Deskbar menu opens */
inline constexpr char kQueriesDir[]         = "queries";
/** the folder of the settings of SEN with a file for each installed ontology (the attributes of the ontology, the relations to its types) */
inline constexpr char kOntologiesDir[]      = "ontologies";
}

/**
 * SEN status codes, in the `status` field of every reply. Like HTTP they are telling on the domain level; the first digit
 * is the class (2 ok, 4 the request cannot be done as asked, 5 SEN or the system failed). The technical `status_t` goes
 * into `result`, the explanation into `detail`.
 */
namespace status {

/** The first digit is the class of the result: 2 ok, 4 the request cannot be done as asked, 5 SEN or the system failed. */

inline constexpr int32_t kOk        = 200;
inline constexpr int32_t kCreated   = 201;
/** nothing to return, e.g. a file without relations */
inline constexpr int32_t kNoContent = 204;

inline constexpr int32_t kErrBadRequest           = 400;
inline constexpr int32_t kErrForbidden            = 403;	///< e.g. the relation is read-only (SEN:REL:readonly)
inline constexpr int32_t kErrNotFound             = 404;
inline constexpr int32_t kErrConflict             = 409;
inline constexpr int32_t kErrRelationResolveFailed = 4001;	///< the relation could not be resolved
inline constexpr int32_t kErrRelationTargetMissing = 4002;	///< dangling: the target does not exist any more
inline constexpr int32_t kErrRelationNotFound      = 4003;
inline constexpr int32_t kErrIdNotUnique           = 4004;	///< two files carry the same `SEN:ID`
inline constexpr int32_t kErrUnknownRelationType   = 4005;
inline constexpr int32_t kErrTooManyTargets        = 4006;	///< the list of targets of a file is full (sen::idlist::kMaxIds)
inline constexpr int32_t kErrAmbiguousRelation     = 4007;	///< several relations match: name one by SEN:REL:relationId

inline constexpr int32_t kErrFailed               = 500;
inline constexpr int32_t kErrUnavailable          = 503;
inline constexpr int32_t kErrPluginFailed         = 5001;
inline constexpr int32_t kErrPluginTimeout        = 5002;
inline constexpr int32_t kErrAttributeWriteFailed = 5003;
inline constexpr int32_t kErrIndexMissing         = 5004;	///< no BFS index for an attribute that is queried

}	// namespace status
}	// namespace sen

#pragma GCC diagnostic pop
