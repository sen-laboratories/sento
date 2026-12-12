/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenNote.h
 * @brief A Markdown note: its YAML front matter apart from its text, the fields of the front matter, and lists of tags. Plain C++, no Haiku API.
 *
 * The front matter is the block between a first line `---` and the next line `---` (or `...`). Only what notes use of YAML is read: `key: value`, a list as `[a, b]` or as lines `- a`
 * below the key, and quotes around a value; what else it holds is left as it is, because it is never written back from the fields: Split() and Join() keep the text.
 */

#include <ctype.h>
#include <stddef.h>

#include <map>
#include <string>
#include <vector>

namespace sen {
namespace note {

struct Document {
	std::string front;		///< the front matter with its two lines of dashes, exactly as in the file (empty: none)
	std::string body;		///< everything after it
};

namespace detail {

inline std::string
Trimmed(const std::string& text)
{
	size_t start = 0, end = text.size();
	while (start < end && isspace((unsigned char) text[start]))
		start++;
	while (end > start && isspace((unsigned char) text[end - 1]))
		end--;
	return text.substr(start, end - start);
}

/** the line that starts at @p from (without its end) and, in @p next, where the next one starts */
inline std::string
Line(const std::string& text, size_t from, size_t* next)
{
	const size_t end = text.find('\n', from);
	*next = end == std::string::npos ? text.size() : end + 1;
	std::string line = text.substr(from, (end == std::string::npos ? text.size() : end) - from);
	if (!line.empty() && line.back() == '\r')
		line.pop_back();
	return line;
}

inline std::string
Unquoted(const std::string& value)
{
	if (value.size() >= 2 && (value.front() == '"' || value.front() == '\'') && value.back() == value.front())
		return value.substr(1, value.size() - 2);
	return value;
}

}	// namespace detail


inline Document
Split(const std::string& text)
{
	Document document;
	// (an editor may write a byte order mark first)
	const size_t start = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
	size_t next = 0;
	if (detail::Line(text, start, &next) == "---") {
		while (next < text.size()) {
			size_t after = 0;
			const std::string line = detail::Line(text, next, &after);
			next = after;
			if (line == "---" || line == "...") {
				document.front = text.substr(0, next);
				document.body = text.substr(next);
				return document;
			}
		}
		// (no line closes it: it is not front matter but a text that starts with a rule)
	}
	document.body = text;
	return document;
}


inline std::string
Join(const Document& document)
{
	std::string text = document.front;
	if (!text.empty() && text.back() != '\n' && !document.body.empty())
		text += '\n';
	return text + document.body;
}


/**
 * The tags of a list that is typed as text: separated by commas, without the blanks around them and without a leading `#`; empty ones and those that are there already (as
 * letters) are left out.
 */
inline std::vector<std::string>
SplitTags(const std::string& list)
{
	std::vector<std::string> tags;
	size_t from = 0;
	while (from <= list.size()) {
		size_t comma = list.find(',', from);
		if (comma == std::string::npos)
			comma = list.size();
		std::string tag = detail::Trimmed(list.substr(from, comma - from));
		if (!tag.empty() && tag[0] == '#')
			tag = detail::Trimmed(tag.substr(1));
		from = comma + 1;
		if (tag.empty())
			continue;
		bool known = false;
		for (const std::string& each : tags) {
			if (each.size() != tag.size())
				continue;
			size_t i = 0;
			while (i < tag.size() && tolower((unsigned char) each[i]) == tolower((unsigned char) tag[i]))
				i++;
			known = known || i == tag.size();
		}
		if (!known)
			tags.push_back(tag);
	}
	return tags;
}


inline std::string
JoinTags(const std::vector<std::string>& tags)
{
	std::string list;
	for (const std::string& tag : tags)
		list += list.empty() ? tag : ", " + tag;
	return list;
}


/** The fields of front matter (Document::front): the key in lower case, a value for each entry (one for a plain value, several for a list). */
inline std::map<std::string, std::vector<std::string>>
Fields(const std::string& front)
{
	std::map<std::string, std::vector<std::string>> fields;
	std::string key;
	size_t next = 0;
	while (next < front.size()) {
		size_t after = 0;
		const std::string line = detail::Line(front, next, &after);
		next = after;
		const std::string trimmed = detail::Trimmed(line);
		if (trimmed.empty() || trimmed[0] == '#' || trimmed == "---" || trimmed == "...")
			continue;
		if (trimmed == "-" || trimmed.compare(0, 2, "- ") == 0) {
			// (an entry of the list of the key above)
			const std::string value = detail::Unquoted(detail::Trimmed(trimmed.substr(1)));
			if (!key.empty() && !value.empty())
				fields[key].push_back(value);
			continue;
		}
		const size_t colon = line.find(':');
		if (colon == std::string::npos || isspace((unsigned char) line[0])) {
			key.clear();	// (something nested, which is not read)
			continue;
		}
		key = detail::Trimmed(line.substr(0, colon));
		for (char& c : key)
			c = (char) tolower((unsigned char) c);
		const std::string value = detail::Trimmed(line.substr(colon + 1));
		std::vector<std::string>& values = fields[key];
		values.clear();
		if (value.size() >= 2 && value.front() == '[' && value.back() == ']') {
			for (const std::string& entry : SplitTags(value.substr(1, value.size() - 2)))
				values.push_back(detail::Unquoted(entry));
		} else if (!value.empty()) {
			values.push_back(detail::Unquoted(value));
		}
	}
	return fields;
}

}	// namespace note
}	// namespace sen
