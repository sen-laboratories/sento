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
	std::string kind = "log";	///< `log`, `reflection`, `plan` or `spark`
	std::string description;	///< what it is for, from its front matter
	bool use = false;
};

/** the name of the template of a kind that comes with the journal */
inline std::string
TemplateFileFor(const std::string& kind)
{
	if (kind == "reflection")
		return "reflection-evening.md";
	if (kind == "plan")
		return "plan-day.md";
	return kind == "spark" ? "creative-thought.md" : "log-productivity.md";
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

/** the value of a key of a settings file (`key = value` lines, `#` starts a comment); the last line of a key counts. @p found: whether there is such a line */
inline std::string
SettingValue(const std::string& settings, const std::string& key, bool* found = nullptr)
{
	if (found != nullptr)
		*found = false;
	std::string value;
	for (size_t from = 0; from < settings.size();) {
		size_t next = 0;
		std::string line = detail::Line(settings, from, &next);
		from = next;
		line = line.substr(0, line.find('#'));
		const size_t equals = line.find('=');
		if (equals != std::string::npos && detail::Trimmed(line.substr(0, equals)) == key) {
			value = detail::Trimmed(line.substr(equals + 1));
			if (found != nullptr)
				*found = true;
		}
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
	for (const char* kind : {"log", "reflection", "plan", "spark"}) {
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
	if (kind == "reflection" || kind == "plan" || kind == "spark")
		result.kind = kind;
	result.description = first("description");
	return result;
}

/**
 * A rule of the selection of templates: what a person who asks for an entry (and names no template) gets while it fits. An empty condition fits always. The first rule that
 * fits wins; without one the default template is used. The settings have them in one line: `rules = plan-day.md|morning|| ;; log.md|day|Work|Vienna`.
 */
struct TemplateRule {
	std::string templateName;
	std::string when;			///< a time of day: `morning`, `day`, `evening`, `night`
	std::string context;		///< the name of a context
	std::string place;			///< a city, or a country (its two letters)
};

/** what a rule is compared with */
struct Moment {
	int hour = 12;
	std::string context;
	std::string city;
	std::string country;
	bool placeKnown = true;		///< false: where the machine is was not asked for
};

/** the hours of a time of day: from the first to before the second (the night goes over midnight); false if @p when names none */
inline bool
HoursOf(const std::string& when, int* from, int* to)
{
	static const struct { const char* name; int from; int to; } kTimes[] = {{"morning", 5, 11}, {"day", 11, 17}, {"evening", 17, 23}, {"night", 23, 5}};
	for (const auto& each : kTimes) {
		if (when == each.name) {
			*from = each.from;
			*to = each.to;
			return true;
		}
	}
	return false;
}

inline std::vector<TemplateRule>
ParseTemplateRules(const std::string& line)
{
	std::vector<TemplateRule> rules;
	for (size_t from = 0; from < line.size();) {
		size_t to = line.find(";;", from);
		if (to == std::string::npos)
			to = line.size();
		const std::string text = line.substr(from, to - from);
		from = to + 2;
		std::vector<std::string> parts;
		for (size_t at = 0; at <= text.size();) {
			size_t bar = text.find('|', at);
			if (bar == std::string::npos)
				bar = text.size();
			parts.push_back(detail::Trimmed(text.substr(at, bar - at)));
			at = bar + 1;
		}
		parts.resize(4);
		int start, end;
		TemplateRule rule{parts[0], HoursOf(parts[1], &start, &end) ? parts[1] : std::string(), parts[2], parts[3]};
		if (!rule.templateName.empty() && rule.templateName.find('/') == std::string::npos && rule.templateName[0] != '.')
			rules.push_back(rule);
	}
	return rules;
}

/** a condition as the line of the settings can hold it */
inline std::string
RuleText(const std::string& text)
{
	std::string result;
	for (const char c : text) {
		if (c != '|' && c != ';' && c != '#' && c != '\n' && c != '\r')
			result += c;
	}
	return result;
}

inline std::string
TemplateRulesLine(const std::vector<TemplateRule>& rules)
{
	std::string line;
	for (const TemplateRule& each : rules) {
		line += (line.empty() ? "" : " ;; ") + RuleText(each.templateName) + "|" + RuleText(each.when) + "|" + RuleText(each.context) + "|"
			+ RuleText(each.place);
	}
	return line;
}

/** the rules that the journal starts with: a plan in the morning, a log by day, a reflection in the evening, else a creative thought */
inline std::vector<TemplateRule>
DefaultTemplateRules()
{
	return ParseTemplateRules("plan-day.md|morning|| ;; log-productivity.md|day|| ;; reflection-evening.md|evening|| ;; creative-thought.md|||");
}

/** the rules of the settings; the ones that the journal starts with if it says nothing about them (a line without a rule: none) */
inline std::vector<TemplateRule>
TemplateRulesOf(const std::string& settings)
{
	bool found = false;
	const std::string line = SettingValue(settings, "rules", &found);
	return found ? ParseTemplateRules(line) : DefaultTemplateRules();
}

/** the same text, letters told apart by no case (those of ASCII) */
inline bool
SameText(const std::string& a, const std::string& b)
{
	return detail::SameKey(a, b);
}

/**
 * The template of the first rule that fits @p moment; empty if none does. Rules of a template that @p templates does not have are left out. A rule that asks for a place
 * while it is not known cannot be told: then nothing is answered and @p unsure is set.
 */
inline std::string
TemplateByRules(const std::vector<TemplateRule>& rules, const std::vector<Template>& templates, const Moment& moment, bool* unsure = NULL)
{
	if (unsure != NULL)
		*unsure = false;
	for (const TemplateRule& rule : rules) {
		if (std::none_of(templates.begin(), templates.end(), [&rule](const Template& each) { return each.name == rule.templateName; }))
			continue;
		int from, to;
		if (HoursOf(rule.when, &from, &to)
			&& !(from < to ? moment.hour >= from && moment.hour < to : moment.hour >= from || moment.hour < to))
			continue;
		if (!rule.context.empty() && !SameText(rule.context, moment.context))
			continue;
		if (!rule.place.empty()) {
			if (!moment.placeKnown) {
				if (unsure != NULL)
					*unsure = true;
				return std::string();
			}
			if (!SameText(rule.place, moment.city) && !SameText(rule.place, moment.country))
				continue;
		}
		return rule.templateName;
	}
	return std::string();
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

/** the text of the settings of the journal */
inline std::string
NoteSettingsText()
{
	std::string settings;
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK && path.Append("sen/notes/notes.settings") == B_OK)
		ReadSmallFile(path.Path(), &settings);
	return settings;
}

/** the rules of the selection of templates */
inline std::vector<TemplateRule>
LoadTemplateRules()
{
	return TemplateRulesOf(NoteSettingsText());
}

/** the templates there are, in the order of the settings, and the name of the default one (`default_template`, see DefaultTemplateName()) */
inline std::vector<Template>
LoadTemplates(std::string* defaultName = NULL)
{
	const std::string settings = NoteSettingsText();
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
