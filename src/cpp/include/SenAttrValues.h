/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenAttrValues.h
 * @brief The common values of an attribute of a type (the kinds of an event), as the ontology gives them (header only, Haiku only).
 *
 * An attribute whose range in the schema is an enum is text that has common values (`Birthday`, `Wedding`, `Meeting`), each with what it means (a Wikidata item), and
 * the schema says whether other text is allowed (`allow_custom`, yes by default). The ontology installer keeps them in the attribute `SEN:ATTR:VALUES` of the entry of the type
 * in the MIME database, keyed by the NAME of the attribute: not in the attribute info, which FileTypes rewrites and which is read by position.
 *
 *     sen::attrvalues::Values values;
 *     if (sen::attrvalues::Load("entity/x-vnd.sen-labs.entity.event", "SEN:eventType", &values)) {
 *         // values.texts[i], values.meanings[i] (Wikidata item, may be empty), values.allowCustom
 *     }
 *
 * A value can stand for something else that is stored in its place: the service of an account is SHOWN as `Bluesky` and STORED as the address of its home page
 * (`https://bsky.app`, which the ontology asks for). The ontology gives it as the annotation `value` of the value of the enum; `stored` then has as many entries as `texts`.
 * A control shows ShownText() of what the attribute holds and writes StoredText() of what was chosen or typed.
 */

#include <Message.h>
#include <Node.h>
#include <Path.h>
#include <FindDirectory.h>
#include <fs_attr.h>

#include <ctype.h>
#include <string.h>
#include <string>
#include <vector>

#include "SenAttributes.h"

namespace sen {
namespace attrvalues {

struct Values {
	std::vector<std::string>	texts;		///< what is stored
	std::vector<std::string>	meanings;	///< what each stands for (`Q47223`), as many as the texts, empty if it has none
	std::vector<std::string>	descriptions;	///< what each means, in a sentence (the description of the value in the schema), as many as the texts or none
	std::vector<std::string>	stored;		///< what is stored for each text (`https://bsky.app` for `Bluesky`); empty if the texts are stored themselves
	bool						allowCustom = true;		///< other text may be entered
	bool						allowMultiple = false;	///< several values at once (for a control that offers it; no attribute of the ontologies asks for it yet)

	bool IsEmpty() const { return texts.empty(); }
};


/** The common values of the attribute of a type from the MIME database of the user; false if the type has none for it. */
inline bool
Load(const char* mimeType, const char* attribute, Values* values)
{
	BPath path;
	if (mimeType == NULL || attribute == NULL || find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK || path.Append("mime_db") != B_OK || path.Append(mimeType) != B_OK)
		return false;
	BNode node(path.Path());
	attr_info info;
	if (node.InitCheck() != B_OK || node.GetAttrInfo(attr::kAttributeValues, &info) != B_OK || info.type != B_MESSAGE_TYPE || info.size <= 0 || info.size > 256 * 1024)
		return false;
	std::vector<char> buffer((size_t)info.size);
	if (node.ReadAttr(attr::kAttributeValues, B_MESSAGE_TYPE, 0, buffer.data(), buffer.size()) != info.size)
		return false;
	BMessage all, own;
	if (all.Unflatten(buffer.data()) != B_OK || all.FindMessage(attribute, &own) != B_OK)
		return false;

	Values found;
	const char* text;
	for (int32 i = 0; own.FindString("text", i, &text) == B_OK; i++) {
		found.texts.push_back(text);
		const char* meaning = "";
		own.FindString("meaning", i, &meaning);
		found.meanings.push_back(meaning != NULL ? meaning : "");
	}
	// (the descriptions: all of them or none)
	const char* description;
	if (own.FindString("description", 0, &description) == B_OK) {
		for (size_t i = 0; i < found.texts.size(); i++) {
			if (own.FindString("description", (int32)i, &description) != B_OK || description == NULL)
				description = "";
			found.descriptions.push_back(description);
		}
	}
	// (all of them or none: a value without its own is stored as its text)
	const char* stored;
	if (own.FindString("value", 0, &stored) == B_OK) {
		for (size_t i = 0; i < found.texts.size(); i++) {
			if (own.FindString("value", (int32)i, &stored) != B_OK || stored == NULL || stored[0] == '\0')
				stored = found.texts[i].c_str();
			found.stored.push_back(stored);
		}
	}
	found.allowCustom = own.GetBool("allow_custom", true);
	found.allowMultiple = own.GetBool("allow_multiple", false);
	if (found.IsEmpty())
		return false;
	*values = found;
	return true;
}

namespace detail {
inline bool
SameText(const std::string& a, const char* b)
{
	if (b == NULL || a.size() != strlen(b))
		return false;
	for (size_t i = 0; i < a.size(); i++) {
		if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
			return false;
	}
	return true;
}
}	// namespace detail

/** What a control shows for what the attribute holds: the text of the value that is stored as @p stored (`Bluesky` for `https://bsky.app`), else @p stored itself. */
inline std::string
ShownText(const Values& values, const char* stored)
{
	if (stored == NULL)
		return std::string();
	for (size_t i = 0; i < values.stored.size() && i < values.texts.size(); i++) {
		if (detail::SameText(values.stored[i], stored))
			return values.texts[i];
	}
	return stored;
}

/** What is stored for what was chosen or typed: the stored form of the value with that text (case does not count), else @p shown itself (another text, if the ontology allows it). */
inline std::string
StoredText(const Values& values, const char* shown)
{
	if (shown == NULL)
		return std::string();
	for (size_t i = 0; i < values.stored.size() && i < values.texts.size(); i++) {
		if (detail::SameText(values.texts[i], shown))
			return values.stored[i];
	}
	return shown;
}

/** Whether a value stands for something else that is stored in its place (see ShownText, StoredText). */
inline bool
HasStoredForms(const Values& values)
{
	return !values.stored.empty();
}

}	// namespace attrvalues
}	// namespace sen
