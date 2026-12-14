/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenNoteTemplates.h
 * @brief Which templates of journal entries there are and which of them are in use: for the plugin of the journal that makes entries, the SEN menu of the Deskbar that lists them
 * and Shoji that offers them for a kind.
 *
 * A template is a Markdown file; the person's own (`sen/notes/templates` in the settings) counts instead of one of the same name that the journal ontology brings
 * (`sen/ontologies/journal/templates` in the data folders). `kind` in its front matter says what kind of entry it is for (`log` without one). The settings of the journal
 * (`sen/notes/notes.settings`) have the list (`templates = a.md, -b.md`, a `-`: not offered) and the default (`default_template = a.md`).
 */

#include <stdio.h>

#include <algorithm>
#include <string>
#include <vector>

#include "SenNote.h"

#ifdef __HAIKU__
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>
#endif

namespace sen {
namespace note {

/** a template of the list: the name of its file and whether it is in use */
struct TemplateChoice {
	std::string name;
	bool use = false;
};

struct Template {
	std::string name;			///< the file name, `log-productivity.md`
	std::string kind = "log";	///< `log`, `reflection` or `plan`
	std::string description;	///< what it is for, from its front matter
	bool use = false;
};

/** the name of the template of a kind that comes with the journal */
inline std::string
TemplateFileFor(const std::string& kind)
{
	return kind == "reflection" ? "reflection-evening.md" : (kind == "plan" ? "plan-day.md" : "log-productivity.md");
}

/** what a person reads: `log-productivity.md` -> `Log productivity` */
inline std::string
TemplateLabel(const std::string& name)
{
	std::string label = name.size() > 3 && name.compare(name.size() - 3, 3, ".md") == 0 ? name.substr(0, name.size() - 3) : name;
	for (char& each : label) {
		if (each == '-' || each == '_')
			each = ' ';
	}
	if (!label.empty() && label[0] >= 'a' && label[0] <= 'z')
		label[0] += 'A' - 'a';
	return label;
}

/** the value of a key of a settings file (`key = value` lines, `#` starts a comment); the last line of a key counts */
inline std::string
SettingValue(const std::string& settings, const std::string& key)
{
	std::string value;
	for (size_t from = 0; from < settings.size();) {
		size_t next = 0;
		std::string line = detail::Line(settings, from, &next);
		from = next;
		line = line.substr(0, line.find('#'));
		const size_t equals = line.find('=');
		if (equals != std::string::npos && detail::Trimmed(line.substr(0, equals)) == key)
			value = detail::Trimmed(line.substr(equals + 1));
	}
	return value;
}

/** the list as the settings file has it: `a.md, -b.md` (a `-`: not in use) */
inline std::vector<TemplateChoice>
ParseTemplateList(const std::string& line)
{
	std::vector<TemplateChoice> list;
	for (size_t from = 0; from <= line.size();) {
		size_t to = line.find(',', from);
		if (to == std::string::npos)
			to = line.size();
		std::string name = detail::Trimmed(line.substr(from, to - from));
		from = to + 1;
		const bool use = name.empty() || name[0] != '-';
		if (!use)
			name = detail::Trimmed(name.substr(1));
		if (!name.empty() && name.find('/') == std::string::npos && name[0] != '.')
			list.push_back({name, use});
	}
	return list;
}

inline std::string
TemplateListLine(const std::vector<TemplateChoice>& templates)
{
	std::string line;
	for (const TemplateChoice& each : templates)
		line += (line.empty() ? "" : ", ") + std::string(each.use ? "" : "-") + each.name;
	return line;
}

/**
 * The list of the templates: those of @p stored that there are, in their order; then those of @p available that it does not name: the ones that the journal brings for the
 * three kinds are in use (and come first), the others are not. For a kind the first template of it that is in use counts.
 */
inline std::vector<TemplateChoice>
ArrangeTemplates(const std::vector<TemplateChoice>& stored, const std::vector<std::string>& available)
{
	std::vector<TemplateChoice> list;
	const auto there = [&available](const std::string& name) { return std::find(available.begin(), available.end(), name) != available.end(); };
	const auto listed = [&list](const std::string& name) {
		return std::any_of(list.begin(), list.end(), [&name](const TemplateChoice& each) { return each.name == name; });
	};
	for (const TemplateChoice& each : stored) {
		if (there(each.name) && !listed(each.name))
			list.push_back(each);
	}
	for (const char* kind : {"log", "reflection", "plan"}) {
		const std::string name = TemplateFileFor(kind);
		if (there(name) && !listed(name))
			list.push_back({name, true});
	}
	std::vector<std::string> others(available);
	std::sort(others.begin(), others.end());
	for (const std::string& name : others) {
		if (!listed(name))
			list.push_back({name, false});
	}
	return list;
}

/** what the front matter of a template says about it */
inline Template
TemplateOf(const std::string& name, const std::string& text)
{
	Template result;
	result.name = name;
	const auto fields = Fields(Split(text).front);
	const auto first = [&fields](const char* key) -> std::string {
		const auto hit = fields.find(key);
		return hit == fields.end() || hit->second.empty() ? std::string() : hit->second.front();
	};
	const std::string kind = first("kind");
	if (kind == "reflection" || kind == "plan")
		result.kind = kind;
	result.description = first("description");
	return result;
}

/**
 * The template that an entry gets when none is named: @p wanted (the setting) if there is one of that name, else the first log that is in use, else the first that is
 * in use; empty if there is none.
 */
inline std::string
DefaultTemplateName(const std::vector<Template>& templates, const std::string& wanted)
{
	for (const Template& each : templates) {
		if (each.name == wanted)
			return wanted;
	}
	for (const Template& each : templates) {
		if (each.use && each.kind == "log")
			return each.name;
	}
	for (const Template& each : templates) {
		if (each.use)
			return each.name;
	}
	return std::string();
}

#ifdef __HAIKU__

/** the folders of templates: the person's own first, then those that the journal brings */
inline std::vector<std::string>
TemplateFolders()
{
	std::vector<std::string> folders;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("sen/notes/templates") == B_OK)
		folders.push_back(path.Path());
	const directory_which kData[] = {B_USER_NONPACKAGED_DATA_DIRECTORY, B_USER_DATA_DIRECTORY, B_SYSTEM_NONPACKAGED_DATA_DIRECTORY, B_SYSTEM_DATA_DIRECTORY};
	for (const directory_which which : kData) {
		if (find_directory(which, &path) == B_OK && path.Append("sen/ontologies/journal/templates") == B_OK)
			folders.push_back(path.Path());
	}
	return folders;
}

inline bool
ReadSmallFile(const std::string& path, std::string* text)
{
	FILE* file = fopen(path.c_str(), "r");
	if (file == NULL)
		return false;
	text->clear();
	char buffer[4096];
	size_t count;
	while (text->size() < 1024 * 1024 && (count = fread(buffer, 1, sizeof(buffer), file)) > 0)
		text->append(buffer, count);
	fclose(file);
	return true;
}

inline bool
ReadTemplate(const std::string& name, std::string* text)
{
	for (const std::string& folder : TemplateFolders()) {
		if (ReadSmallFile(folder + "/" + name, text))
			return true;
	}
	return false;
}

/** the Markdown files of the folders of the templates */
inline std::vector<std::string>
TemplateNames()
{
	std::vector<std::string> names;
	for (const std::string& folder : TemplateFolders()) {
		BDirectory directory(folder.c_str());
		BEntry entry;
		while (directory.InitCheck() == B_OK && directory.GetNextEntry(&entry) == B_OK) {
			char name[B_FILE_NAME_LENGTH];
			if (!entry.IsFile() || entry.GetName(name) != B_OK)
				continue;
			const std::string file = name;
			if (file.size() > 3 && file.compare(file.size() - 3, 3, ".md") == 0 && std::find(names.begin(), names.end(), file) == names.end())
				names.push_back(file);
		}
	}
	std::sort(names.begin(), names.end());
	return names;
}

/** the templates there are, in the order of the settings, and the name of the default one (`default_template`, see DefaultTemplateName()) */
inline std::vector<Template>
LoadTemplates(std::string* defaultName = NULL)
{
	std::string settings;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("sen/notes/notes.settings") == B_OK)
		ReadSmallFile(path.Path(), &settings);
	std::vector<Template> templates;
	for (const TemplateChoice& choice : ArrangeTemplates(ParseTemplateList(SettingValue(settings, "templates")), TemplateNames())) {
		std::string text;
		ReadTemplate(choice.name, &text);
		Template each = TemplateOf(choice.name, text);
		each.use = choice.use;
		templates.push_back(each);
	}
	if (defaultName != NULL)
		*defaultName = DefaultTemplateName(templates, SettingValue(settings, "default_template"));
	return templates;
}

#endif	// __HAIKU__

}	// namespace note
}	// namespace sen
