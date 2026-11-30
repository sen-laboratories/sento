/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

#include <string.h>

#include <string>
#include <vector>

#include <Entry.h>
#include <MimeType.h>
#include <Node.h>
#include <NodeInfo.h>
#include <Query.h>
#include <String.h>
#include <Volume.h>
#include <VolumeRoster.h>

#include "SenAttributes.h"
#include "SenIdList.h"
#include "SenRelationViews.h"
#include "SenTrash.h"

/**
 * @file SenLookup.h
 * @brief Read the targets of the relations of a file without the SEN server (header only, Haiku only).
 *
 * The relations are in the attributes of the files, so programs that only need to know where a relation leads (installers,
 * scripts, tools that run before the server does) can follow it themselves: the targets of a file are the ids in its `SEN:TO`
 * attributes (see SenIdList.h), and a file is found by its id with a query on `SEN:ID`. Adding, changing and removing relations
 * stays with the server, which keeps both sides of a relation consistent. Also what a file is: its type, the type that a file of the MIME
 * database stands for, and the name of a type in words.
 */
namespace sen {
namespace lookup {

/**
 * @brief The `SEN:ID`s of the targets of the normal relations of a node.
 * @param base the list to read: attr::kTo (relations) or attr::kMeta (classification and context)
 * @return B_OK, also for a node without targets (the list is empty)
 */
inline status_t
TargetIds(BNode& node, std::vector<std::string>* ids, const char* base = attr::kTo)
{
	ids->clear();
	status_t result = node.InitCheck();
	if (result != B_OK)
		return result;

	for (size_t chunk = 0; chunk < idlist::kMaxChunks; chunk++) {
		BString value;
		if (node.ReadAttrString(idlist::ChunkName(base, chunk).c_str(), &value) != B_OK)
			continue;
		for (const std::string& id : idlist::Split(value.String()))
			ids->push_back(id);
	}
	return B_OK;
}

/**
 * @brief The file that has a `SEN:ID`, searched on all volumes that can be queried.
 *
 * A file in the Trash does not count (it is as good as gone until it is restored, see SenTrash.h): the id of a file that was thrown away is not found, so the
 * relations to it lead nowhere, and are there again when it is restored. @p includeTrash finds it anyway (a file in the Trash is taken if there is no other).
 * The placeholders of the relation views of Akita are never taken (SenRelationViews.h).
 */
inline status_t
EntryForId(const std::string& id, entry_ref* ref, bool includeTrash = false)
{
	BString predicate;
	predicate << attr::kId << "==\"" << id.c_str() << "\"";

	bool inTrash = false;
	entry_ref trashed;
	BVolumeRoster roster;
	BVolume volume;
	while (roster.GetNextVolume(&volume) == B_OK) {
		if (!volume.KnowsQuery() || !volume.KnowsAttr())
			continue;
		BQuery query;
		if (query.SetVolume(&volume) != B_OK || query.SetPredicate(predicate.String()) != B_OK || query.Fetch() != B_OK)
			continue;
		entry_ref found;
		while (query.GetNextRef(&found) == B_OK) {
			if (views::IsInRelationViews(found))
				continue;
			if (!trash::IsInTrash(found)) {
				*ref = found;
				return B_OK;
			}
			if (!inTrash) {
				trashed = found;
				inTrash = true;
			}
		}
	}
	if (includeTrash && inTrash) {
		*ref = trashed;
		return B_OK;
	}
	return B_ENTRY_NOT_FOUND;
}

/**
 * @brief The files that the normal relations of a file lead to (targets that are gone are left out).
 */
inline status_t
Targets(const entry_ref& source, std::vector<entry_ref>* refs)
{
	refs->clear();
	BNode node(&source);
	std::vector<std::string> ids;
	status_t result = TargetIds(node, &ids);
	if (result != B_OK)
		return result;

	for (const std::string& id : ids) {
		entry_ref ref;
		if (EntryForId(id, &ref) == B_OK)
			refs->push_back(ref);
	}
	return B_OK;
}

/**
 * @brief The type of a file: its semantic type (`META:TYPE`) if it has one, else its MIME type; empty if it has none.
 *
 * The semantic type says what a file is for SEN (a scientific paper, an entity of a book), the MIME type what its format is (a PDF).
 */
inline std::string
TypeOf(BNode& node)
{
	BString type;
	if (node.InitCheck() == B_OK && node.ReadAttrString(attr::kType, &type) == B_OK && !type.IsEmpty())
		return type.String();
	char mime[B_MIME_TYPE_LENGTH];
	if (node.InitCheck() == B_OK && BNodeInfo(&node).GetType(mime) == B_OK)
		return mime;
	return std::string();
}

/**
 * @brief The type that a file stands for when it is the file of a type, else empty.
 *
 * The file of a type (the one that holds the attributes of `entity/x-vnd.sen-labs.entity.book`) is no file of its own type: it has the type
 * as its `META:TYPE` and is named like the subtype ("x-vnd.sen-labs.entity.book"). So a file stands for the type of its `META:TYPE` when that is
 * an installed type, and the file is named like its subtype. (The other files of that type, the books, have names of their own.) The type system
 * says what is installed and what the supertype is, the folder of the MIME database is not looked at.
 */
inline std::string
TypeOfDatabaseEntry(const entry_ref& ref)
{
	BNode node(&ref);
	BString type;
	if (node.InitCheck() != B_OK || node.ReadAttrString(attr::kType, &type) != B_OK || type.IsEmpty())
		return std::string();

	BMimeType mime(type.String());
	BMimeType supertype;
	if (!mime.IsValid() || mime.IsSupertypeOnly() || !mime.IsInstalled() || mime.GetSupertype(&supertype) != B_OK || supertype.Type() == NULL)
		return std::string();

	const std::string subtype = std::string(type.String()).substr(strlen(supertype.Type()) + 1);
	return subtype == ref.name ? std::string(type.String()) : std::string();
}

/** @brief The name of a type for people (its short description: "Music album"); the type itself if it has none. */
inline std::string
NameOfType(const char* type)
{
	char shortName[B_MIME_TYPE_LENGTH];
	if (type != NULL && type[0] != '\0' && BMimeType(type).GetShortDescription(shortName) == B_OK && shortName[0] != '\0')
		return shortName;
	return type != NULL ? type : "";
}

}	// namespace lookup
}	// namespace sen
