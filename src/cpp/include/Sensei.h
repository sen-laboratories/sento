/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2024-2026 SEN Labs e.U.
 */
#pragma once

#include <stdint.h>

/**
 * @file Sensei.h
 * @note Contract of every plugin: the attributes of a file that has been extracted come before its content (the original file is never written back to). See "Attributes before content" in the developer guide.
 * @brief The plugin protocol of SENSEI: features, commands, message fields.
 *
 * A plugin is an application that carries the plugin type (sen::mime::kPlugin) and one boolean attribute per supported
 * feature, `SEN:plugin:<feature>`.
 *
 * The signature of a plugin starts with kSignaturePrefix, followed by the vendor and the name of the plugin, separated by dots:
 * `application/x-vnd.sen-plugin.sen-labs.pdf-extractor`. The server finds plugins with a query on `BEOS:APP_SIG` for
 * kSignaturePattern: that attribute is indexed on every volume, also on those of installed packages (packagefs can only
 * query a few attributes, and `META:TYPE` is not among them). The candidates are then checked by their plugin type and by the
 * feature attributes.
 */

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmultichar"

namespace sensei {

namespace cmd {
inline constexpr uint32_t kExtract  = 'SEex';
inline constexpr uint32_t kEnrich   = 'SEer';
inline constexpr uint32_t kIdentify = 'SEid';
inline constexpr uint32_t kNavigate = 'SEnv';
/** a plugin's reply */
inline constexpr uint32_t kResult   = 'SErs';
/**
 * Open the journal entry of a day, made from a template if there is none yet (the notes plugin; sent by the Add Journal Entry item of the SEN menu). Optional: `kind` (string: log,
 * reflection, plan, spark; default log) and `date` (int64, any time of the day; default now).
 */
inline constexpr uint32_t kDailyNote = 'SEdn';

/**
 * Two questions of an editor of a journal entry to the notes plugin, which answers them without changing anything: the plugin knows the templates and how entries are named.
 * The request has `text` (string: the whole note as the editor has it), `kind` (string) and `date` (string, YYYY-MM-DD) of the entry, `fromKind` and `fromDate` (what they were)
 * and `reply_to` (BMessenger); the answer is kNoteAnswer with `result` (status).
 *
 * kNoteTemplate: the note with the template of `kind` applied; what was written is in it (the headings of the template of `fromKind` are not taken over). The answer has `text`.
 *
 * kNoteMoved: the entry has another day or kind now; also `title` and `name` (the file name). The answer has what was made automatically and follows, each only if it
 * changes: `title`, `name`, `text` (the heading with the date).
 */
inline constexpr uint32_t kNoteTemplate = 'SEnt';
inline constexpr uint32_t kNoteMoved = 'SEnm';
inline constexpr uint32_t kNoteAnswer = 'SEna';

/**
 * Resolve a dynamic relation between files (a relation type with `SEN:dynamic` that is not a self relation: the spatial relations within, touches...). The server asks the navigator
 * plugin that handles the type (its preferred application, `META:PREF_APP`, which the plugin gets by naming the relation type in its file types) when the relations of that type of a file
 * are asked for, i.e. when the user opens the relation in the menu: nothing is stored, so what is found is right at that moment.
 *
 * Request: `refs` is the source file (a ref), sen::key::kRelationType the relation type, key::kLibraries the folders to make entities in; the message is sent to the plugin that the server started for it (a multiple launch
 * application) and is answered with a reply, as usual.
 *
 * Reply: kResult (int32, B_OK if there is nothing to find too), and kTargets: one message for each related file, with
 *  - sen::key::kTargetRef: the related file (a ref; a file that does not exist is not a target),
 *  - the properties of the relation seen from the source: SEN:REL:Label is the label of the direction (`within` for the file that the source is in, `contains` for a file in it:
 *    a relation type has one label for each direction, see `label` and `inverse_label` of the relation types of the ontologies), and any other property that the type has
 *    (SEN:REL:Kind...).
 * The server gives each target its `SEN:ID` (a file that has none gets one) and answers like for a stored relation, so the menus and the relation views need nothing of their own.
 */
inline constexpr uint32_t kResolve  = 'SErv';

/**
 * Make the entity that an item of a contained relation stands for (a relation type with `SEN:materialiseAs`, see sen::conf::kMaterialiseAs; asked by the server for sen::cmd::kRelationsMaterialise).
 * The plugin is the one that extracts the relation (its preferred application).
 *
 * Request: `refs` is the file that holds the items (a ref), sen::key::kRelationType the relation type, key::kLibraries the folders to make entities in (one for the entity type), and key::kItems
 * a message for each item, with its properties as the file of the item has them as attributes (the identifier `dc:identifier`, the times, sen::key::kItemId).
 *
 * Reply: kResult, and kTargets: one message for each item that has an entity now, with sen::key::kTargetRef (the file of the entity, found if it was made earlier: the plugin recognizes an
 * entity by what makes it the same, the identifier) and sen::key::kItemId of the item. Any other field of the message is kept as a property of the relation Contains that the server stores
 * between the file and the entity (the file contains the entity, the entity is contained in the file): the plugin puts the identifier of the item there (`dc:identifier`), which finds the
 * item again. The id of the item itself is made new at every listing and is not kept. Every entity has a `SEN:ID`, which the server gives it.
 */
inline constexpr uint32_t kMaterialise = 'SEmt';

// ---- the settings of a plugin (see docs/spec-settings-and-message-template.md in sento). The plugin keeps and validates its settings itself, in the place and
// format of its choice; SEN never reads or writes them. The settings window starts the plugin with kSettings if it is not running.
/** Ask for the settings. The reply has `settings`, `schema` and `defaults` (messages, see SenSettingsForm.h; the last two may be left out), and `result`. This starts a settings
 *  session of the plugin: it stays until it gets kSettingsClose, until the window that asked is gone, or until it has heard nothing for a minute. */
inline constexpr uint32_t kSettings      = 'SEse';
/** Change settings: `settings` holds the changed values, each under its path key (the whole message after a revert or defaults). The plugin validates and stores what is valid
 *  and applies it as it sees fit (a job that runs keeps the settings it started with). The reply has `result`, `detail` (why a value was refused) and `settings`, as the plugin
 *  now has them. */
inline constexpr uint32_t kSettingsSet   = 'SEss';
/** The window is done with the settings; the plugin ends the session (no reply). A plugin that was running for a job is not stopped by it. */
inline constexpr uint32_t kSettingsClose = 'SEsc';
/** The answer to kSettings that is sent to the messenger in the field kReplyTo of the request: a plugin that was started for the request has nobody that waits for a reply
 *  (the roster delivers the message, with no return address). Its content is that of the reply, with the signature of the plugin in kPlugin and the `serial` of the request;
 *  the return address of the message is the instance of the plugin that has the session (many plugins are multiple launch applications), where kSettingsSet goes. */
inline constexpr uint32_t kSettingsReply = 'SEsr';
}

/** The signature of every plugin starts with this, then comes `<vendor>.<name>` (e.g. `sen-labs.pdf-extractor`). */
inline constexpr char kSignaturePrefix[] = "application/x-vnd.sen-plugin.";
/** The pattern of a query for the signatures of all plugins. */
inline constexpr char kSignaturePattern[] = "application/x-vnd.sen-plugin.*";

/** Prefix of the feature attributes of a plugin: `SEN:plugin:extract` and so on. */
inline constexpr char kFeatureAttrPrefix[] = "SEN:plugin";

/** The attribute (bool, or a number) of a plugin that says whether it has settings that the settings window can show: `SEN:plugin:hasSettings`. A plugin that does not have it (an older
 *  one, none of which has settings) or has it set to false is not listed in the settings window at all. */
inline constexpr char kHasSettingsAttr[] = "SEN:plugin:hasSettings";

/** The attribute (bool, or a number) of a plugin that says that it works on this computer alone and sends nothing anywhere: `SEN:plugin:localOnly`. A plugin without it counts as one
 *  that looks things up online, and is held back for restricted and private files (sen::privacy). */
inline constexpr char kLocalOnlyAttr[] = "SEN:plugin:localOnly";

/** The features; the attribute of a feature is kFeatureAttrPrefix + ":" + feature. */
namespace feature {
inline constexpr char kSearch[]   = "search";
inline constexpr char kExtract[]  = "extract";
inline constexpr char kNavigate[] = "navigate";
inline constexpr char kEnrich[]   = "enrich";
inline constexpr char kIdentify[] = "identify";
}

/** Command line option shared by plugins, to ask for contained (self) relations. */
inline constexpr char kOptionSelf[] = "--self";

namespace key {

// ---- plugin configuration, as attributes of the plugin and as message fields of the server
inline constexpr char kTypeMapping[]   = "SEN:typeMapping";		///< short alias to relation type
inline constexpr char kAttrMapping[]   = "SEN:attrMapping";		///< short property key to attribute name
inline constexpr char kPluginConfig[]  = "SEN:pluginConfig";
inline constexpr char kPlugin[]        = "SEN:plugin";
inline constexpr char kTypesPlugins[]  = "SEN:typesPlugins";
inline constexpr char kDefaultType[]   = "SEN:defaultType";
/** key in the type mapping that names the type used when an item has none */
inline constexpr char kDefault[]       = "SEN:default";

// ---- fields of a plugin's result. The leading underscore marks them as transient protocol fields that are never
// written to attributes.
inline constexpr char kResult[] = "result";		///< int32 status_t of the plugin
inline constexpr char kItem[]   = "_item";
inline constexpr char kLabel[]  = "_label";
inline constexpr char kName[]   = "_name";
inline constexpr char kType[]   = "_type";
/**
 * ID to uniquely label nodes for tracking (e.g. Tracker maps selected nested menu items to relation folders).
 * Set by the plugin to a custom value or to kToSelf to let SEN resolve it from the source.
 */
inline constexpr char kItemId[] = "_itemId";
/**
 * Result of the feature `identify`: the semantic type of the file (`text/x-python`), the value that a plugin has set as the attribute META:TYPE of the file.
 * A plugin that identifies a file also returns it in its reply under this name.
 */
inline constexpr char kSemanticType[] = "META:TYPE";
/** BMessenger in a settings request: where a plugin that was started for it sends kSettingsReply (it answers a request that is waited for with a reply as usual). */
inline constexpr char kReplyTo[] = "reply_to";
/**
 * In a kResolve request: the Library folders of the entity types that the relation is between, so that the plugin can make an entity (a place that is missing) without asking the server,
 * which waits for the answer of the plugin and could not answer it. A message with a field for each entity type (`entity/x-vnd.sen-labs.entity.place`) that holds the folder as a ref.
 * Use it with sensei::FindOrCreateEntityFile() (the parameter @p library).
 */
inline constexpr char kLibraries[] = "SEN:libraries";
/** the reply to kResolve and kMaterialise: a message for each related file or entity (see there) */
inline constexpr char kTargets[] = "SEN:targets";
/** in a kMaterialise request: a message for each item, with its properties (the attributes of the file of the item) */
inline constexpr char kItems[] = "SEN:items";
/** shortcut for the relation target id: a `SEN:ID` or one of the placeholders below */
inline constexpr char kTo[]     = "_to";

}	// namespace key

/** Placeholder values of key::kTo. */
namespace to {
inline constexpr char kSelf[] = "_self";
inline constexpr char kPath[] = "_path";
}

}	// namespace sensei

#pragma GCC diagnostic pop
