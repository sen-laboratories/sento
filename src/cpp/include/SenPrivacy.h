/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenPrivacy.h
 * @brief What SEN makes takes over the level of what it is made in and from, and what may be looked up online (header only).
 *
 * The level of a thing is its attribute (SenAccess.h); it is read from the file, never worked out from its folders later. So it is written when SEN makes the file:
 * the stricter of the current context (private), the folders that the file is made in and the files that it is made from (LevelForNew(), Raise()). A level is only ever
 * raised by SEN: lowering one is for the user.
 *
 * The SEN server gives every file that is made on a watched volume the level of the current context and of its folders. What makes a file itself stamps it as well (at once, and with
 * the level of what it is made from, which the server cannot know).
 *
 * Looking something up online: restricted and private files are never looked up by themselves. By hand the user is asked, and the answer (key::kLookupAllowed) counts for that
 * request alone. A plugin that says it works on this computer alone (sensei::kLocalOnlyAttr) is not held back.
 */

#include <Entry.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <OS.h>

#include <fs_attr.h>

#include <string.h>

#include <initializer_list>

#include "SenAccess.h"
#include "SenContexts.h"
#include "Sensei.h"

namespace sen {
namespace privacy {

/** A file is new for this long (seconds): what made it may not have given it its level yet, so a lookup also looks at where it is and at the current context. */
inline constexpr time_t kNewFor = 60;


inline access::Level
Stricter(access::Level one, access::Level other)
{
	return one > other ? one : other;
}


/** The level that the current context gives to what is made now. */
inline access::Level
CurrentLevel()
{
	return contexts::ShowsPrivate() ? access::kPrivate : access::kPublic;
}


/** The strictest level of the folders that @p ref is in. */
inline access::Level
FolderLevel(const entry_ref& ref)
{
	access::Level level = access::kPublic;
	BEntry entry(&ref);
	BEntry parent;
	while (level < access::kPrivate && entry.GetParent(&parent) == B_OK) {
		entry_ref folder;
		if (parent.GetRef(&folder) != B_OK)
			break;
		level = Stricter(level, contexts::LevelOf(folder));
		entry = parent;
	}
	return level;
}


/** The level of something that is made now as the file @p made, from @p sources (the file that an author or a topic is made for). */
inline access::Level
LevelForNew(const entry_ref& made, std::initializer_list<const entry_ref*> sources = {})
{
	access::Level level = Stricter(CurrentLevel(), FolderLevel(made));
	for (const entry_ref* source : sources) {
		if (source != NULL)
			level = Stricter(level, contexts::LevelOf(*source));
	}
	return level;
}


/** Gives a file the level if that is stricter than what it has. It never lowers one. */
inline status_t
Raise(BNode& node, access::Level level)
{
	BString text;
	const access::Level has = node.ReadAttrString(access::kAttribute, &text) == B_OK ? access::Parse(text.String()) : access::kPublic;
	if (level <= has)
		return B_OK;
	BString key(access::Key(level));
	return node.WriteAttrString(access::kAttribute, &key);
}


/** Whether @p ref is a template of the New menu. What it had, every file made from it would have, so it is given no level. */
inline bool
IsTemplate(const entry_ref& ref)
{
	BPath path(&ref);
	return path.InitCheck() == B_OK && strstr(path.Path(), "/Tracker New Templates/") != NULL;
}


/** Gives a file that SEN has just made its level (see LevelForNew()). */
inline status_t
Stamp(const entry_ref& made, std::initializer_list<const entry_ref*> sources = {})
{
	if (IsTemplate(made))
		return B_OK;
	BNode node(&made);
	const status_t result = node.InitCheck();
	return result == B_OK ? Raise(node, LevelForNew(made, sources)) : result;
}


/** The level that counts when a file is to be looked up online: its own, and for a file that was just made also what it would be given. */
inline access::Level
LookupLevel(const entry_ref& ref)
{
	access::Level level = contexts::LevelOf(ref);
	BEntry entry(&ref);
	time_t created;
	if (level < access::kPrivate && entry.GetCreationTime(&created) == B_OK && real_time_clock() - created < kNewFor)
		level = Stricter(level, LevelForNew(ref));
	return level;
}

/** Whether the plugin (its executable) says that it sends nothing anywhere; one that says nothing does not count as that. */
inline bool
IsLocalOnly(const entry_ref& plugin)
{
	BNode node(&plugin);
	attr_info info;
	int32 flag = 0;
	return node.InitCheck() == B_OK && node.GetAttrInfo(sensei::kLocalOnlyAttr, &info) == B_OK && info.size >= 1 && info.size <= (off_t)sizeof(flag)
		&& node.ReadAttr(sensei::kLocalOnlyAttr, info.type, 0, &flag, info.size) == info.size && flag != 0;
}

}	// namespace privacy
}	// namespace sen
