/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

#include <string.h>

#include <Entry.h>
#include <FindDirectory.h>
#include <OS.h>
#include <Path.h>

/**
 * @file SenRelationViews.h
 * @brief Whether a file is part of a relation view (header only, Haiku only).
 *
 * Akita shows the relations of a file as folders of placeholder files below `<system temp>/sen` (see TrackerSenRelations). A placeholder carries attributes of the
 * file it stands for (its type, `META:TYPE`, the icon, the properties of the relation), so queries over the volumes find it as if it were that file. It is a picture of
 * a relation, never an object of SEN: it has no `SEN:ID`, it does not go away when the file it stands for is thrown away, and it is gone when the machine restarts.
 * So lookups and queries of SEN leave everything below that folder out, as they leave out what is in the Trash (SenTrash.h). The one rule for it is here, so that
 * every program agrees.
 */
namespace sen {
namespace views {

/** The folder of the relation views: `<system temp>/sen`. Returns false if it cannot be found. */
inline bool
Root(char* buffer, size_t size)
{
	BPath path;
	if (find_directory(B_SYSTEM_TEMP_DIRECTORY, &path) != B_OK || path.Append("sen") != B_OK)
		return false;
	strlcpy(buffer, path.Path(), size);
	return true;
}

/** Whether a path is in a relation view (at any depth; the folder of the views itself is not). */
inline bool
IsInRelationViews(const char* path)
{
	char root[B_PATH_NAME_LENGTH];
	if (path == NULL || !Root(root, sizeof(root)))
		return false;
	const size_t length = strlen(root);
	return strncmp(path, root, length) == 0 && path[length] == '/';
}

/** Whether a file is in a relation view. A file that does not exist (any more) is not. */
inline bool
IsInRelationViews(const entry_ref& ref)
{
	BPath path(&ref);
	return path.InitCheck() == B_OK && IsInRelationViews(path.Path());
}

}	// namespace views
}	// namespace sen
