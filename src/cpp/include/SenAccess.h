/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

#include <string>

/**
 * @file SenAccess.h
 * @brief The access level of a thing (`dcterms:accessRights`): public, restricted or private. Plain C++, no Haiku API.
 *
 * The attribute is on every entity, classification, relation, document and meta type (the schema of sen-oni); its values are terms of the access rights vocabulary of the EU
 * (`http://publications.europa.eu/resource/authority/access-right/`): `public` is PUBLIC, `restricted` is RESTRICTED (left out of exports unless asked for) and `private`
 * is NON_PUBLIC (kept out of the flythrough, and out of the graph and exports unless asked for). Nothing else acts on the level yet: online lookups, suggestions and links ignore it.
 * It is a privacy setting, not security: Haiku is a single user system.
 *
 * A thing without the attribute is public. A value that is none of the three is read as private (what nobody can place is not given away).
 */

namespace sen {
namespace access {

/** The attribute that holds the level. */
inline constexpr char kAttribute[] = "dcterms:accessRights";

/** The levels, in the order of how much they hold back. */
enum Level {
	kPublic = 0,
	kRestricted = 1,
	kPrivate = 2
};

/** A set of levels, as bits: `Bit(kPublic) | Bit(kRestricted)`. */
typedef unsigned Levels;

inline constexpr Levels Bit(Level level) { return 1u << level; }
inline constexpr Levels kAllLevels = (1u << kPublic) | (1u << kRestricted) | (1u << kPrivate);
/** What goes into a view or an export that is shown to others, without any choice made. */
inline constexpr Levels kOnlyPublic = 1u << kPublic;

/** The level that a stored text means: the key (`private`), the term of the EU (`NON_PUBLIC`) or its address; empty is public. */
inline Level
Parse(const std::string& text)
{
	std::string word;
	const size_t slash = text.rfind('/');
	for (size_t i = slash == std::string::npos ? 0 : slash + 1; i < text.size(); i++) {
		const char c = text[i];
		if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
			word += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
	}
	if (word.empty() || word == "public")
		return kPublic;
	if (word == "restricted")
		return kRestricted;
	return kPrivate;	// ("private", "non_public", and what is none of them)
}

/** The text that is stored for a level. */
inline const char*
Key(Level level)
{
	return level == kPublic ? "public" : level == kRestricted ? "restricted" : "private";
}

/** The term of the EU that the level stands for. */
inline const char*
Term(Level level)
{
	return level == kPublic ? "PUBLIC" : level == kRestricted ? "RESTRICTED" : "NON_PUBLIC";
}

inline bool
Allowed(Levels levels, Level level)
{
	return (levels & Bit(level)) != 0;
}

}	// namespace access
}	// namespace sen
