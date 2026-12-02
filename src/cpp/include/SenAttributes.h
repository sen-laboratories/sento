/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2024-2026 SEN Labs e.U.
 */
#pragma once

#include <stddef.h>
#include <time.h>

#include <SupportDefs.h>
#include <TypeConstants.h>

/**
 * @file SenAttributes.h
 * @brief Names of the file system attributes (and MIME resources) that SEN reads and writes.
 *
 * These are the names of attributes of files, folders and MIME types. They follow `<prefix>:<name>`, with an established
 * vocabulary where one exists (see the developer guide, "Names: three layers"). The names of message fields are in
 * SenMessages.h, MIME types in SenMimeTypes.h.
 */
namespace sen {

/**
 * The type of the BFS index for an attribute of a type: the same type, except for a time. BFS indexes integers, not the type code TIME (fs_create_index refuses it with "bad argument
 * type"): the index of a time is the integer that holds it, 64 bits for the `time_t` of Haiku on a 64-bit system. The times of an indexed attribute must be written with that size.
 */
inline uint32
IndexTypeOf(uint32 attributeType)
{
	if (attributeType == B_TIME_TYPE)
		return sizeof(time_t) == 8 ? B_INT64_TYPE : B_INT32_TYPE;
	return attributeType;
}

namespace attr {

/** Prefix of every attribute that SEN manages. */
inline constexpr char kPrefix[] = "SEN:";

/**
 * Semantic type of a file, e.g. `document/scientific-paper`, set by identify plugins.
 * Haiku itself only knows the technical MIME type (`application/pdf`).
 */
inline constexpr char kType[] = "META:TYPE";

/** Display name of a folder when its real name is too cumbersome to read (also useful for translation). */
inline constexpr char kFolderName[] = "META:FOLDER_NAME";

// ---- identity: the only attributes that must be indexed to link the object graph

/** The unique identifier of a file, a TSID (see SenId.h). */
inline constexpr char kId[] = "SEN:ID";

/**
 * The `SEN:ID`s of the targets of the normal relations of a file, comma separated, at most
 * sen::id::kMaxPerAttribute per attribute (BFS indexes only the first 255 bytes of a string): `SEN:TO`,
 * `SEN:TO:1`, `SEN:TO:2`, ...
 */
inline constexpr char kTo[] = "SEN:TO";

/** Same for the targets of meta relations (classification and context). */
inline constexpr char kMeta[] = "SEN:META";

/**
 * bool, an attribute of the classification supertype (labels, topics, collections, contexts...): what is made new is put into the classification
 * automatically, and so are the relations that are made (their property sen::key::kClassifications). The user sets it with Shift+click on the
 * classification or context in the menu of SEN (shown in bold). Only one context is sticky: choosing another one clears the others.
 */
inline constexpr char kSticky[] = "SEN:sticky";
/** string on a query file: the MIME type whose attributes are the columns of the query (the file manager shows them instead of the usual ones) */
inline constexpr char kColumnsType[] = "SEN:columnsType";

/** A target given as a static path: the most fragile way to name a target. */
inline constexpr char kToPath[] = "SEN:TO:PATH";

// ---- relations

/** Prefix of the attributes that hold relations (`SEN:REL:<relation type without "relation/">`) and relation properties. */
inline constexpr char kRelationPrefix[] = "SEN:REL:";
/** bool, field of the attribute info (META:ATTR_INFO) of a MIME type, one entry per attribute like the fields of Haiku: the attribute is
 *  indexed so that it can be queried. A SEN extension, hence not in the "attr:" namespace of Haiku. */
inline constexpr char kAttrInfoSearchable[] = "SEN:searchable";
/** bool, field of the attribute info of a MIME type, one entry per attribute: the value of the attribute is a list in one string (authors, subjects), see
 *  SenList.h. Without it a value is one value, whatever it contains. */
inline constexpr char kAttrInfoIsList[] = "SEN:is_list";
/** string, field of the attribute info of a MIME type, one entry per attribute: the ONE character that separates the values of a list (";"), empty for an
 *  attribute that is no list. The values can be put in quotes to hold the separator itself. */
inline constexpr char kAttrInfoListSeparator[] = "SEN:list_separator";
/** string, field of the attribute info of a MIME type, one entry per attribute: what the attribute is, in a sentence for the user (the description of its slot in the
 *  schema); programs show it as the help of a field. Empty if there is none. */
inline constexpr char kAttrInfoDescription[] = "SEN:description";
/** bool, property of a relation: it cannot be changed or removed by users (the relations of the ontologies to their types) */
inline constexpr char kRelationReadOnly[] = "SEN:REL:readonly";
inline constexpr size_t kRelationPrefixLength = sizeof(kRelationPrefix) - 1;

/** In a relation file: the `SEN:ID` (or inode for dynamic relations) of the source. */
inline constexpr char kRelationSource[] = "SEN:REL:ID";
/** In a relation file: the `SEN:ID` of the target. */
inline constexpr char kRelationTarget[] = "SEN:REL:TO";
/** In a relation file: the entry_ref of the source (for sources without a `SEN:ID`). */
inline constexpr char kRelationSourceRef[] = "SEN:REL:SRC";
/** In a relation file: the entry_ref of the target. */
inline constexpr char kRelationTargetRef[] = "SEN:REL:TRG";
/** Label of a particular relation (also the file name of a relation file), and a key of the relation config. */
inline constexpr char kRelationLabel[] = "SEN:REL:Label";
/** string, property of a relation: the kind of a dependency (provides, requires, uses, ...), see DependencyKind in the core ontology */
inline constexpr char kRelationKind[]  = "SEN:REL:Kind";
/** string, property of a relation: the code of what the relation is in a formal system that works it out, e.g. the one of the Region Connection Calculus for the spatial relations (`NTPP`, `TPP`, `EC`, `PO`, `EQ`); kRelationKind has its name for people */
inline constexpr char kRelationRcc8[]  = "SEN:REL:Rcc8";
/** Resource and attribute that hold the configuration of a relation type (see namespace sen::conf). */
inline constexpr char kRelationConfig[] = "SEN:REL:CONFIG";
/** string, resource and attribute of a type (written by the ontology installer from the slot `plural` of the class Entity, which every entity type sets): the plural of its name (`People`, `Books`, `Movies`). It names
 *  the folder of an entity type in the Library of a context, and is what a list of the things of the type is called. Without it the short description of the type is used. */
inline constexpr char kPlural[] = "SEN:PLURAL";
/** string, attribute of the folder of a context: where the Library of the context is (an absolute path). Without it the Library is in the default place, see sen::library. */
inline constexpr char kLibraryPath[] = "SEN:libraryPath";
/** Resource of a relation type with the vector icon of its relation folder. */
inline constexpr char kRelationFolderIcon[] = "SEN:ICON:FOLDER";
/** message, attribute of the entry of a type in the MIME database: the common values of its attributes that have an enum in the schema, keyed by the name of the attribute (see SenAttrValues.h) */
inline constexpr char kAttributeValues[] = "SEN:ATTR:VALUES";

// ---- ontologies (written by the ontology installer)

inline constexpr char kOntologyAuthor[]      = "SEN:onto:author";
inline constexpr char kOntologySchemaUrl[]   = "SEN:onto:schema_url";
inline constexpr char kOntologyVersion[]     = "SEN:onto:version";
inline constexpr char kOntologyDescription[] = "SEN:onto:description";
inline constexpr char kOntologyStable[]      = "SEN:onto:stable";

}	// namespace attr
}	// namespace sen
