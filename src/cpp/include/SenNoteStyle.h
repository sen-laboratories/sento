/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenNoteStyle.h
 * @brief The look of the text of a note, which its front matter says: `style: { font: "Courier Prime", size: 13, background: "#fbf7ee" }` (also as lines below `style:`).
 * Only the text is styled, never the front matter. Plain C++, no Haiku API.
 */

#include <stdlib.h>

#include <string>
#include <vector>

#include "SenNote.h"

namespace sen {
namespace note {

struct Style {
	std::string font;			///< the family of the font; empty: that of the editor
	std::string face;			///< its style (`Italic`...); empty: the regular one
	int size = 0;				///< in points; 0: that of the editor
	std::string background;		///< `#rrggbb`; empty: that of the editor

	bool IsEmpty() const { return font.empty() && face.empty() && size == 0 && background.empty(); }
	bool operator==(const Style& other) const
	{
		return font == other.font && face == other.face && size == other.size && background == other.background;
	}
};

/** `#rrggbb` into its parts; false if @p color is none */
inline bool
ParseColor(const std::string& color, int* red, int* green, int* blue)
{
	if (color.size() != 7 || color[0] != '#' || color.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos)
		return false;
	const long value = strtol(color.c_str() + 1, NULL, 16);
	*red = (int) (value >> 16) & 0xff;
	*green = (int) (value >> 8) & 0xff;
	*blue = (int) value & 0xff;
	return true;
}

namespace detail {

/** one `key: value` of a style into @p style; what is not known or not valid is left out */
inline void
StylePart(const std::string& part, Style* style)
{
	const size_t colon = part.find(':');
	if (colon == std::string::npos)
		return;
	const std::string key = Unquoted(Trimmed(part.substr(0, colon)));
	const std::string value = Unquoted(Trimmed(part.substr(colon + 1)));
	int red, green, blue;
	if (SameKey(key, "font"))
		style->font = value;
	else if (SameKey(key, "face"))
		style->face = value;
	else if (SameKey(key, "size")) {
		const int size = atoi(value.c_str());
		style->size = size >= 6 && size <= 72 ? size : 0;
	} else if (SameKey(key, "background") && ParseColor(value, &red, &green, &blue))
		style->background = value;
}

/** the parts of `a: 1, b: "x, y"`: a comma in quotes is none */
inline std::vector<std::string>
FlowParts(const std::string& text)
{
	std::vector<std::string> parts(1);
	char quote = '\0';
	for (const char c : text) {
		if (quote != '\0') {
			if (c == quote)
				quote = '\0';
		} else if (c == '"' || c == '\'') {
			quote = c;
		} else if (c == ',') {
			parts.push_back(std::string());
			continue;
		}
		parts.back() += c;
	}
	return parts;
}

/** a name in a style: without what would end it */
inline std::string
StyleName(const std::string& name)
{
	std::string result;
	for (const char c : name) {
		if (c != '"' && c != '\n' && c != '\r')
			result += c;
	}
	return result;
}

}	// namespace detail


/** the style that front matter (Document::front) says */
inline Style
StyleOf(const std::string& front)
{
	Style style;
	for (const detail::Block& block : detail::Blocks(front)) {
		if (!detail::SameKey(block.key, "style"))
			continue;
		std::string value = detail::Trimmed(block.lines[0].substr(detail::KeyEnd(block.lines[0]) + 1));
		// (an editor of properties may have put quotes around the whole of it)
		value = detail::Unquoted(value);
		if (value.size() >= 2 && value.front() == '{' && value.back() == '}') {
			for (const std::string& part : detail::FlowParts(value.substr(1, value.size() - 2)))
				detail::StylePart(part, &style);
		} else {
			for (size_t i = 1; i < block.lines.size(); i++)
				detail::StylePart(block.lines[i], &style);
		}
		break;
	}
	return style;
}


/** `style: { ... }`; empty for a style that says nothing */
inline std::string
StyleLine(const Style& style)
{
	std::string parts;
	const auto add = [&parts](const std::string& part) { parts += (parts.empty() ? "" : ", ") + part; };
	if (!style.font.empty())
		add("font: \"" + detail::StyleName(style.font) + "\"");
	if (!style.face.empty())
		add("face: \"" + detail::StyleName(style.face) + "\"");
	if (style.size > 0)
		add("size: " + std::to_string(style.size));
	if (!style.background.empty())
		add("background: \"" + detail::StyleName(style.background) + "\"");
	return parts.empty() ? std::string() : "style: { " + parts + " }";
}


/** @p front with @p style instead of what it said (none is added if the style is empty); front matter is made if there was none */
inline std::string
SetStyle(const std::string& front, const Style& style)
{
	const std::string line = StyleLine(style);
	std::vector<detail::Block> blocks = detail::Blocks(front);
	for (size_t i = 0; i < blocks.size(); i++) {
		if (!detail::SameKey(blocks[i].key, "style"))
			continue;
		if (line.empty())
			blocks.erase(blocks.begin() + i);
		else
			blocks[i].lines.assign(1, line);
		return detail::Assemble(blocks);
	}
	if (line.empty())
		return front;
	detail::Block block;
	block.key = "style";
	block.lines.push_back(line);
	blocks.push_back(block);
	return detail::Assemble(blocks);
}

}	// namespace note
}	// namespace sen
