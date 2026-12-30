/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenContexts.h
 * @brief The contexts that are set up and the current one (Haiku only).
 *
 * A context is a folder in the contexts folder of the settings of SEN (`~/config/settings/sen/contexts/<name>`); the current one is a setting of the SEN server
 * (`SEN:currentContext` in `sen.settings`), the default one when none was chosen. The Deskbar menu shows the same list. The Library of a context, where the entities
 * of that context are, is asked of the server: see SenLibrary.h.
 */

#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Node.h>
#include <Path.h>
#include <String.h>
#include <string.h>
#include <strings.h>

#include <algorithm>
#include <string>
#include <vector>

#include "SenAccess.h"
#include "SenMessages.h"

namespace sen {
namespace contexts {

/**
 * The contexts that what this program makes goes into, when it was told (a plugin that was asked to enrich files of particular contexts: kContext in the request, one for each).
 * Empty: the current one, as usual. The names, the first one first (the current context if it is among them). One list for the process: a plugin does one request at a time.
 */
inline std::vector<std::string>&
Targets()
{
	static std::vector<std::string> targets;
	return targets;
}

/** The Library that a new file goes into: that of the one context; with several, that of the default context, which belongs to none of them. NULL: that of the current context. */
inline const char*
TargetLibrary()
{
	if (Targets().empty())
		return NULL;
	return Targets().size() == 1 ? Targets().front().c_str() : sen::config::kContextDefault;
}

/** Hands the contexts on with a message (a plugin that asks for the enrichment of what it made). */
inline void
AddTargets(BMessage& message)
{
	for (const std::string& context : Targets())
		message.AddString(sen::key::kContext, context.c_str());
}

/**
 * The names of the contexts, the default one first, the others in alphabetical order, and the name of the current one (the default one if none was chosen, or if the one that was
 * chosen is gone).
 * @return B_OK; B_ERROR if the settings folder cannot be found (the default context alone is still returned)
 */
inline status_t
List(std::vector<std::string>* names, std::string* current)
{
	names->clear();
	*current = sen::config::kContextDefault;

	BPath settings;
	status_t result = find_directory(B_USER_SETTINGS_DIRECTORY, &settings);
	if (result == B_OK)
		result = settings.Append("sen");
	if (result == B_OK) {
		BPath folder(settings);
		if (folder.Append(sen::config::kContextsDir) == B_OK) {
			BDirectory directory(folder.Path());
			entry_ref ref;
			while (directory.GetNextRef(&ref) == B_OK) {
				BEntry entry(&ref, true);
				if (entry.IsDirectory())
					names->push_back(ref.name);
			}
		}
		BPath file(settings);
		if (file.Append(sen::config::kSettingsFile) == B_OK) {
			BFile settingsFile(file.Path(), B_READ_ONLY);
			BMessage message;
			if (settingsFile.InitCheck() == B_OK && message.Unflatten(&settingsFile) == B_OK)
				*current = message.GetString(sen::key::kCurrentContext, sen::config::kContextDefault);
		}
	}

	std::sort(names->begin(), names->end(), [](const std::string& a, const std::string& b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
	auto defaultContext = std::find(names->begin(), names->end(), std::string(sen::config::kContextDefault));
	if (defaultContext != names->end())
		names->erase(defaultContext);
	names->insert(names->begin(), sen::config::kContextDefault);

	if (std::find(names->begin(), names->end(), *current) == names->end())
		*current = sen::config::kContextDefault;
	return result;
}


/** The name of the current context, as the settings of the server say it: the default one if none was chosen. */
inline std::string
Current()
{
	BPath file;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &file) != B_OK || file.Append("sen") != B_OK || file.Append(sen::config::kSettingsFile) != B_OK)
		return sen::config::kContextDefault;
	BFile settings(file.Path(), B_READ_ONLY);
	BMessage message;
	if (settings.InitCheck() != B_OK || message.Unflatten(&settings) != B_OK)
		return sen::config::kContextDefault;
	return message.GetString(sen::key::kCurrentContext, sen::config::kContextDefault);
}


/** The access level of a file or folder: public when it says nothing, or cannot be read. */
inline access::Level
LevelOf(const entry_ref& ref)
{
	BNode node(&ref);
	BString text;
	if (node.InitCheck() != B_OK || node.ReadAttrString(access::kAttribute, &text) != B_OK)
		return access::kPublic;
	return access::Parse(text.String());
}


/** Whether a file or folder is private. */
inline bool
IsPrivate(const entry_ref& ref)
{
	return LevelOf(ref) == access::kPrivate;
}


/** Whether a context is private: what its folder says. The default context holds everything and is never private. */
inline bool
IsPrivateContext(const char* name)
{
	if (name == NULL || name[0] == '\0' || strcmp(name, sen::config::kContextDefault) == 0)
		return false;
	BPath folder;
	entry_ref ref;
	return find_directory(B_USER_SETTINGS_DIRECTORY, &folder) == B_OK && folder.Append("sen") == B_OK
		&& folder.Append(sen::config::kContextsDir) == B_OK && folder.Append(name) == B_OK && get_ref_for_path(folder.Path(), &ref) == B_OK
		&& IsPrivate(ref);
}


/**
 * Whether private things are shown now: while the current context is private. Otherwise they are left out of views, menus and lists (contexts are always listed).
 * A privacy setting, not security: programs that are not SEN's see everything.
 */
inline bool
ShowsPrivate()
{
	return IsPrivateContext(Current().c_str());
}


/** Whether private things are in the answer to @p request: what it asks for with key::kWithPrivate, else whether @p current is private. */
inline bool
ShowsPrivate(const BMessage& request, const char* current)
{
	bool with;
	if (request.FindBool(sen::key::kWithPrivate, &with) == B_OK)
		return with;
	return IsPrivateContext(current);
}

}	// namespace contexts
}	// namespace sen
