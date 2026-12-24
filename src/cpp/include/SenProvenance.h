/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenProvenance.h
 * @brief Which program wrote the metadata of a file (header only).
 *
 * A plugin that writes or changes metadata of a file says so with `pav:importedBy` (PAV: the agent, usually software, that transcribed the data from an original source): its
 * signature. This is the technical provenance, of files and relations alike, one value each; who a thing is to be credited to stays in `prov:wasAttributedTo`.
 *
 * A file without it has no metadata that a plugin found: it was made by hand, imported, or only identified (META:TYPE). Saying what a file is (identification) does not count.
 */

#include <Application.h>
#include <Node.h>
#include <Roster.h>
#include <Message.h>
#include <String.h>
#include <TypeConstants.h>

#include <string.h>
#include <time.h>

#include <string>


namespace sen {
namespace provenance {

/** the attribute of a file that names the program which wrote its metadata last */
inline constexpr char kImportedBy[] = "pav:importedBy";
/** the attribute (B_TIME_TYPE) with the time at which that program wrote last */
inline constexpr char kLastRefreshedOn[] = "pav:lastRefreshedOn";
/** the attribute with the web address of the record that the metadata was taken from */
inline constexpr char kImportedFrom[] = "pav:importedFrom";
/** who something is to be credited to; until 1.0 also where relations had their provenance */
inline constexpr char kAttributedTo[] = "prov:wasAttributedTo";

/** the signature of the running program, empty if there is no application */
inline const BString&
OwnSignature()
{
	static const BString signature = [] {
		app_info info;
		return be_app != NULL && be_app->GetAppInfo(&info) == B_OK ? BString(info.signature) : BString();
	}();
	return signature;
}

/**
 * To be called by a program after it wrote or changed metadata of a file: it is the one that did so last, and now. The pav: properties have one value each, the one of the
 * last write (earlier states are a matter of the snapshots of the volume).
 * @param origin the public address of the record on the web that the metadata was taken from (pav:importedFrom; never the address of a request, which can carry a key).
 *        NULL: none; the one that this program noted before stays (a further step of the same import), one of another program goes.
 */
inline status_t
Stamp(BNode& node, const char* origin = NULL)
{
	const BString& signature = OwnSignature();
	if (signature.IsEmpty())
		return B_NO_INIT;

	BString previous;
	if (origin != NULL && origin[0] != '\0') {
		// (without the address nothing is noted: the signature would stand next to the address of an earlier program)
		const ssize_t length = strlen(origin) + 1;
		const ssize_t stored = node.WriteAttr(kImportedFrom, B_STRING_TYPE, 0, origin, length);
		if (stored != length)
			return stored < 0 ? static_cast<status_t>(stored) : B_IO_ERROR;
	} else if (node.ReadAttrString(kImportedBy, &previous) != B_OK || previous != signature)
		node.RemoveAttr(kImportedFrom);

	const time_t now = time(NULL);
	ssize_t size = sizeof(now);
	ssize_t written = node.WriteAttr(kLastRefreshedOn, B_TIME_TYPE, 0, &now, size);
	if (written == size) {
		size = signature.Length() + 1;
		written = node.WriteAttr(kImportedBy, B_STRING_TYPE, 0, signature.String(), size);
	}
	return written == size ? B_OK : (written < 0 ? static_cast<status_t>(written) : B_IO_ERROR);
}


/** The address of the record that the metadata of @p node was taken from; empty for what did not come from the web. */
inline BString
OriginOf(BNode& node)
{
	BString origin;
	if (node.ReadAttrString(kImportedFrom, &origin) != B_OK)
		origin = "";
	return origin;
}


/**
 * A relation of before 1.0 had one property for its provenance (prov:wasAttributedTo): the program that made it, or the web source that it was taken from. It gets the
 * names of now (pav:importedBy, or pav:importedFrom for a web address).
 * @return whether the properties were changed
 */
inline bool
ConvertRelation(BMessage* properties)
{
	const char* value;
	if (properties->FindString(kAttributedTo, &value) != B_OK)
		return false;
	const BString old(value);
	properties->RemoveName(kAttributedTo);
	const char* name = old.FindFirst("://") >= 0 ? kImportedFrom : kImportedBy;
	if (!old.IsEmpty() && !properties->HasString(name))
		properties->AddString(name, old.String());
	return true;
}

/** whether a program has written metadata of the file */
inline bool
HasMetadataOfAPlugin(BNode& node)
{
	BString current;
	return node.ReadAttrString(kImportedBy, &current) == B_OK && !current.IsEmpty();
}

}	// namespace provenance
}	// namespace sen
