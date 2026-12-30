/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenSupport.h
 * @brief The page where SEN can be supported (header only, Haiku only): the same for every "Support this project" button.
 */

#include <Application.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>
#include <Roster.h>
#include <Url.h>

namespace sen {

/** The page for donations, when the page of the documentation is not there (the button of Liberapay is a script, which needs a page). */
static const char* const kDonatePage = "https://liberapay.com/sen-labs/donate";


/** The support page of the documentation: next to the program in the folder that it is built in (docs/), or where the package of sen_core puts it. */
inline bool
FindSupportPage(BPath* page)
{
	BPath candidate;

	app_info info;
	if (be_app != NULL && be_app->GetAppInfo(&info) == B_OK) {
		BPath program(&info.ref);
		if (program.GetParent(&candidate) == B_OK && candidate.GetParent(&candidate) == B_OK
				&& candidate.Append("docs/support.html") == B_OK && BEntry(candidate.Path()).Exists()) {
			*page = candidate;
			return true;
		}
	}

	const directory_which folders[] = {B_USER_DOCUMENTATION_DIRECTORY, B_SYSTEM_DOCUMENTATION_DIRECTORY};
	static const char* const kPackaged[] = {"packages/sen_core/support.html", "sen_core/support.html"};
	for (directory_which folder : folders) {
		for (const char* relative : kPackaged) {
			if (find_directory(folder, &candidate) == B_OK && candidate.Append(relative) == B_OK && BEntry(candidate.Path()).Exists()) {
				*page = candidate;
				return true;
			}
		}
	}
	return false;
}


/** Opens the support page in the web browser. */
inline void
OpenSupportPage()
{
	BPath page;
	if (FindSupportPage(&page)) {
		BUrl address(page);
		address.OpenWithPreferredApplication();
	} else {
		BUrl address(kDonatePage, true);
		address.OpenWithPreferredApplication();
	}
}

}	// namespace sen
