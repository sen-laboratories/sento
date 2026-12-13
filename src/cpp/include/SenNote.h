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
 * below the key, and quotes around a value; what else it holds is left as it is: Split() and Join() keep the text, and SetProperty(), RenameProperty() and RemoveProperty()
 * change only the lines of the key that they are given (for an editor of the front matter).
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


namespace detail {

/** where the key of a line ends: the first colon that a blank or the end of the line follows (`prov:used: x` is the key `prov:used`), else the first colon (`key:value`) */
inline size_t
KeyEnd(const std::string& line)
{
	for (size_t at = line.find(':'); at != std::string::npos; at = line.find(':', at + 1)) {
		if (at + 1 >= line.size() || isspace((unsigned char) line[at + 1]))
			return at;
	}
	return line.find(':');
}

}	// namespace detail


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
		const size_t colon = detail::KeyEnd(line);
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

/** a key of front matter with its value as a person reads it (a list: `a, b`); what is not a plain value or a list (nested, a block of text) cannot be edited */
struct Property {
	std::string key;
	std::string value;
	bool editable = true;
};

namespace detail {

/** the lines of front matter between its dashes, cut into the lines of one key each (key, what belongs to it below) and the others (comments, blank lines) */
struct Block {
	std::string key;		///< empty: a line that belongs to no key
	std::vector<std::string> lines;
};

inline std::vector<Block>
Blocks(const std::string& front)
{
	std::vector<std::string> lines;
	size_t next = 0;
	while (next < front.size()) {
		size_t after = 0;
		lines.push_back(Line(front, next, &after));
		next = after;
	}
	std::vector<Block> blocks;
	bool open = false;		// the last block is a key that takes what follows it
	for (size_t i = 1; i + 1 < lines.size(); i++) {
		const std::string& line = lines[i];
		const std::string trimmed = Trimmed(line);
		const bool below = !line.empty() && (isspace((unsigned char) line[0]) || trimmed == "-" || trimmed.compare(0, 2, "- ") == 0);
		if (open && below && !trimmed.empty()) {
			blocks.back().lines.push_back(line);
			continue;
		}
		Block block;
		block.lines.push_back(line);
		const size_t colon = KeyEnd(line);
		if (!trimmed.empty() && trimmed[0] != '#' && colon != std::string::npos && !below)
			block.key = Trimmed(line.substr(0, colon));
		open = !block.key.empty();
		blocks.push_back(block);
	}
	return blocks;
}

inline bool
SameKey(const std::string& a, const std::string& b)
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); i++) {
		if (tolower((unsigned char) a[i]) != tolower((unsigned char) b[i]))
			return false;
	}
	return true;
}

/** whether the lines of a key are a list (`[a, b]`, or entries below) */
inline bool
IsList(const Block& block)
{
	const std::string value = Trimmed(block.lines[0].substr(KeyEnd(block.lines[0]) + 1));
	if (value.size() >= 2 && value.front() == '[' && value.back() == ']')
		return true;
	return value.empty() && block.lines.size() > 1 && Trimmed(block.lines[1]).compare(0, 1, "-") == 0;
}

/** the lines of a key with a new value */
inline std::string
PropertyLine(const std::string& key, const std::string& value, bool list)
{
	std::string text = value;
	for (char& c : text) {
		if (c == '\n' || c == '\r')
			c = ' ';
	}
	text = Trimmed(text);
	if (list)
		return key + ": [" + JoinTags(SplitTags(text)) + "]";
	if (text.empty())
		return key + ":";
	const bool quote = std::string("[]{}\"'#&*!|>%@`,-?:").find(text[0]) != std::string::npos || text.find(": ") != std::string::npos
		|| text.find(" #") != std::string::npos || text.back() == ':';
	// (a single word that starts with a dash or so and is a number stays as it is typed)
	const bool number = text.find_first_not_of("-+.0123456789") == std::string::npos;
	if (!quote || number)
		return key + ": " + text;
	const char mark = text.find('"') == std::string::npos ? '"' : '\'';
	return key + ": " + mark + text + mark;
}

inline std::string
Assemble(const std::vector<Block>& blocks)
{
	bool any = false;
	std::string text = "---\n";
	for (const Block& block : blocks) {
		for (const std::string& line : block.lines) {
			text += line + "\n";
			any = any || !Trimmed(line).empty();
		}
	}
	// (front matter with nothing in it is none)
	return any ? text + "---\n" : std::string();
}

}	// namespace detail


/** the keys of front matter in their order */
inline std::vector<Property>
Properties(const std::string& front)
{
	std::vector<Property> properties;
	for (const detail::Block& block : detail::Blocks(front)) {
		if (block.key.empty())
			continue;
		Property property;
		property.key = block.key;
		const std::string value = detail::Trimmed(block.lines[0].substr(detail::KeyEnd(block.lines[0]) + 1));
		if (detail::IsList(block)) {
			std::vector<std::string> entries;
			if (!value.empty()) {
				for (const std::string& entry : SplitTags(value.substr(1, value.size() - 2)))
					entries.push_back(detail::Unquoted(entry));
			}
			for (size_t i = 1; i < block.lines.size(); i++) {
				const std::string entry = detail::Trimmed(block.lines[i]);
				if (entry.compare(0, 1, "-") == 0)
					entries.push_back(detail::Unquoted(detail::Trimmed(entry.substr(1))));
			}
			property.value = JoinTags(entries);
		} else if (block.lines.size() > 1 || value == "|" || value == ">") {
			property.value = "\xE2\x80\xA6";
			property.editable = false;
		} else {
			property.value = detail::Unquoted(value);
		}
		properties.push_back(property);
	}
	return properties;
}


inline bool
HasProperty(const std::string& front, const std::string& key)
{
	for (const Property& property : Properties(front)) {
		if (detail::SameKey(property.key, key))
			return true;
	}
	return false;
}


/** @p front with the value of @p key (not told apart by case); a key that is not there is added at the end. Tags stay a list. */
inline std::string
SetProperty(const std::string& front, const std::string& key, const std::string& value)
{
	std::vector<detail::Block> blocks = detail::Blocks(front);
	const bool tags = detail::SameKey(key, "tags") || detail::SameKey(key, "keywords");
	for (detail::Block& block : blocks) {
		if (!detail::SameKey(block.key, key))
			continue;
		const std::string line = detail::PropertyLine(block.key, value, tags || detail::IsList(block));
		block.lines.assign(1, line);
		return detail::Assemble(blocks);
	}
	const std::string name = detail::Trimmed(key);
	if (name.empty() || name.find_first_of(":\n\r") != std::string::npos || name[0] == '#' || name[0] == '-')
		return front;
	detail::Block block;
	block.key = name;
	block.lines.push_back(detail::PropertyLine(name, value, tags));
	blocks.push_back(block);
	return detail::Assemble(blocks);
}


/** @p front without @p key; empty when nothing is left in it */
inline std::string
RemoveProperty(const std::string& front, const std::string& key)
{
	std::vector<detail::Block> blocks = detail::Blocks(front);
	for (size_t i = 0; i < blocks.size(); i++) {
		if (detail::SameKey(blocks[i].key, key)) {
			blocks.erase(blocks.begin() + i);
			return detail::Assemble(blocks);
		}
	}
	return front;
}


/** @p front with another name for @p key; unchanged if the name is no key or another key has it */
inline std::string
RenameProperty(const std::string& front, const std::string& key, const std::string& name)
{
	const std::string wanted = detail::Trimmed(name);
	if (wanted.empty() || wanted.find_first_of("\n\r") != std::string::npos || wanted.find(": ") != std::string::npos || wanted[0] == '#' || wanted[0] == '-'
		|| (!detail::SameKey(wanted, key) && HasProperty(front, wanted)))
		return front;
	std::vector<detail::Block> blocks = detail::Blocks(front);
	for (detail::Block& block : blocks) {
		if (detail::SameKey(block.key, key)) {
			block.lines[0] = wanted + block.lines[0].substr(detail::KeyEnd(block.lines[0]));
			block.key = wanted;
			return detail::Assemble(blocks);
		}
	}
	return front;
}

}	// namespace note
}	// namespace sen
