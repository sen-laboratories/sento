/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenRdf.h
 * @brief RDF terms and statements, the prefixes of the ontologies and N-Quads (plain C++, no Haiku API, tested on every platform in tests/SenRdfTest.cpp).
 *
 * What SEN exchanges with the rest of the world is RDF (see SenExchange.h for how the objects of SEN become statements). This is the small part that every
 * format of the exchange needs: a term (an IRI, a blank node, a literal with a datatype or a language), a statement of four terms (subject, predicate, object,
 * graph; an empty graph is the default graph), and the plain-text format N-Quads (RDF 1.1), one statement per line, which every RDF tool reads and the
 * `gts` tool of GTS (`from-nq`) packs into a `.gts` file. N-Quads is exact and has no layout to get wrong: what is written is what a reader parses.
 *
 * The attributes of SEN are named by compact IRIs (`dc:title`, `schema:isbn`, `SEN:ID`): Expand() and Compact() translate between those names and IRIs with
 * the table of prefixes of the ontologies.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

namespace sen {
namespace rdf {

/** Namespaces that the exchange uses. */
namespace ns {
inline constexpr char kRdf[]	= "http://www.w3.org/1999/02/22-rdf-syntax-ns#";
inline constexpr char kXsd[]	= "http://www.w3.org/2001/XMLSchema#";
inline constexpr char kSen[]	= "https://sen-labs.org/ns/sen#";
/** the names of the attributes that no ontology has a prefix for (BeOS and Haiku attributes, the attributes of other programs) */
inline constexpr char kAttr[]	= "https://sen-labs.org/ns/attr/";
/** the types of files: `https://sen-labs.org/ns/mime/entity/x-vnd.sen-labs.entity.book` */
inline constexpr char kMime[]	= "https://sen-labs.org/ns/mime/";
}	// namespace ns


enum class Kind { kIri, kBlank, kLiteral };

/** A term of a statement. A literal has a datatype (an IRI; empty: a plain string), or a language (then its datatype is rdf:langString). */
struct Term {
	Kind		kind = Kind::kIri;
	std::string	value;			///< the IRI, the label of the blank node (without `_:`), the text of the literal
	std::string	datatype;		///< of a literal; empty for xsd:string
	std::string	language;		///< of a literal, lower case; empty if it has none

	bool IsEmpty() const { return value.empty() && kind != Kind::kLiteral; }
	bool operator==(const Term& other) const
	{
		return kind == other.kind && value == other.value && datatype == other.datatype && language == other.language;
	}
	bool operator!=(const Term& other) const { return !(*this == other); }
	bool operator<(const Term& other) const
	{
		if (kind != other.kind)
			return kind < other.kind;
		if (value != other.value)
			return value < other.value;
		if (datatype != other.datatype)
			return datatype < other.datatype;
		return language < other.language;
	}
};

inline Term Iri(const std::string& iri) { Term t; t.kind = Kind::kIri; t.value = iri; return t; }
inline Term Blank(const std::string& label) { Term t; t.kind = Kind::kBlank; t.value = label; return t; }
inline Term Literal(const std::string& text) { Term t; t.kind = Kind::kLiteral; t.value = text; return t; }
inline Term Typed(const std::string& text, const std::string& datatype)
{
	Term t = Literal(text);
	if (datatype != std::string(ns::kXsd) + "string")	// (a plain literal is an xsd:string, RDF 1.1)
		t.datatype = datatype;
	return t;
}
/** a literal with a language; the tags are case-insensitive, they are kept in lower case so that two of them compare equal */
inline Term Language(const std::string& text, const std::string& language)
{
	Term t = Literal(text);
	for (char c : language)
		t.language += static_cast<char>(tolower(static_cast<unsigned char>(c)));
	return t;
}

/** One statement. The graph is empty (an empty IRI) for the default graph. */
struct Quad {
	Term	subject, predicate, object, graph;

	bool operator==(const Quad& other) const
	{
		return subject == other.subject && predicate == other.predicate && object == other.object && graph == other.graph;
	}
	bool operator<(const Quad& other) const
	{
		if (graph != other.graph)
			return graph < other.graph;
		if (subject != other.subject)
			return subject < other.subject;
		if (predicate != other.predicate)
			return predicate < other.predicate;
		return object < other.object;
	}
};

inline Quad
MakeQuad(const Term& subject, const Term& predicate, const Term& object)
{
	Quad quad;
	quad.subject = subject;
	quad.predicate = predicate;
	quad.object = object;
	return quad;
}


/** The prefixes of the ontologies of SEN (the `prefixes` of their schemas) and a few more that the attributes of other programs have. */
struct Prefix {
	const char*	name;
	const char*	iri;
};

inline const std::vector<Prefix>&
Prefixes()
{
	static const std::vector<Prefix> prefixes = {
		{"sen", ns::kSen},
		{"dc", "http://purl.org/dc/elements/1.1/"},
		{"dcterms", "http://purl.org/dc/terms/"},
		{"schema", "https://schema.org/"},
		{"oa", "http://www.w3.org/ns/oa#"},
		{"prov", "http://www.w3.org/ns/prov#"},
		{"foaf", "http://xmlns.com/foaf/0.1/"},
		{"bf", "http://id.loc.gov/ontologies/bibframe/"},
		{"skos", "http://www.w3.org/2004/02/skos/core#"},
		{"geo", "http://www.w3.org/2003/01/geo/wgs84_pos#"},
		{"bibo", "http://purl.org/ontology/bibo/"},
		{"pav", "http://purl.org/pav/"},
		{"rdf", ns::kRdf},
		{"rdfs", "http://www.w3.org/2000/01/rdf-schema#"},
		{"xsd", ns::kXsd},
	};
	return prefixes;
}

namespace detail {

inline bool
IsNameChar(unsigned char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
}

inline const char kHex[] = "0123456789ABCDEF";

/** percent-encodes what is not safe in the last part of an IRI of ours (the name of an attribute: `Media:Thumbnail`, `PDF:Title`) */
inline std::string
Encode(const std::string& text)
{
	std::string out;
	for (unsigned char c : text) {
		if (IsNameChar(c) || c == ':' || c >= 0x80) {
			out += static_cast<char>(c);
		} else {
			out += '%';
			out += kHex[c >> 4];
			out += kHex[c & 15];
		}
	}
	return out;
}

inline int
HexValue(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

inline std::string
Decode(const std::string& text)
{
	std::string out;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '%' && i + 2 < text.size() && HexValue(text[i + 1]) >= 0 && HexValue(text[i + 2]) >= 0) {
			out += static_cast<char>(HexValue(text[i + 1]) * 16 + HexValue(text[i + 2]));
			i += 2;
		} else {
			out += text[i];
		}
	}
	return out;
}

}	// namespace detail


/**
 * The IRI of the name of an attribute (a compact IRI of an ontology `dc:title`; `SEN:annotations`, SEN's own with the capital prefix, is `sen:annotations`). A
 * name that is no compact IRI of a known prefix (`META:keyword`, `Media:Thumbnail`, `PDF:Title`) is under `https://sen-labs.org/ns/attr/`, so that every name
 * has exactly one IRI and Compact() returns it.
 */
inline std::string
Expand(const std::string& name)
{
	if (name.compare(0, 4, "SEN:") == 0)
		return std::string(ns::kSen) + detail::Encode(name.substr(4));
	const size_t colon = name.find(':');
	if (colon != std::string::npos && colon > 0 && name.find("://") == std::string::npos) {
		const std::string prefix = name.substr(0, colon);
		for (const Prefix& known : Prefixes()) {
			if (prefix == known.name && prefix != "sen")	// (`sen:` as the name of an attribute is not SEN's own: those have the capital prefix)
				return std::string(known.iri) + detail::Encode(name.substr(colon + 1));
		}
	}
	return std::string(ns::kAttr) + detail::Encode(name);
}

/** The name of the attribute that has the IRI (the opposite of Expand()); an empty string for an IRI that no attribute has (the caller decides). */
inline std::string
Compact(const std::string& iri)
{
	const std::string sen = ns::kSen;
	if (iri.compare(0, sen.size(), sen) == 0)
		return "SEN:" + detail::Decode(iri.substr(sen.size()));
	const std::string attr = ns::kAttr;
	if (iri.compare(0, attr.size(), attr) == 0)
		return detail::Decode(iri.substr(attr.size()));
	for (const Prefix& known : Prefixes()) {
		const std::string base = known.iri;
		if (strcmp(known.name, "sen") != 0 && iri.compare(0, base.size(), base) == 0 && iri.size() > base.size())
			return std::string(known.name) + ":" + detail::Decode(iri.substr(base.size()));
	}
	return std::string();
}


// ---- N-Quads (RDF 1.1) ----

namespace detail {

inline void
AppendUChar(std::string* out, uint32_t code)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), code > 0xFFFF ? "\\U%08X" : "\\u%04X", code);
	*out += buffer;
}

/** writes the text with the escapes of N-Quads: in an IRI what an IRIREF may not have, in a literal the quote, the backslash and the control characters (UTF-8 stays as it is) */
inline void
AppendEscaped(std::string* out, const std::string& text, bool iri)
{
	for (unsigned char c : text) {
		if (c == '\\' || (!iri && c == '"')) {
			*out += '\\';
			*out += static_cast<char>(c);
		} else if (!iri && c == '\n') {
			*out += "\\n";
		} else if (!iri && c == '\r') {
			*out += "\\r";
		} else if (!iri && c == '\t') {
			*out += "\\t";
		} else if (c < 0x20 || c == 0x7F || (iri && (c == '<' || c == '>' || c == '"' || c == '{' || c == '}' || c == '|' || c == '^' || c == '`' || c == ' '))) {
			AppendUChar(out, c);
		} else {
			*out += static_cast<char>(c);
		}
	}
}

inline void
AppendTerm(std::string* out, const Term& term)
{
	switch (term.kind) {
		case Kind::kIri:
			*out += '<';
			AppendEscaped(out, term.value, true);
			*out += '>';
			break;
		case Kind::kBlank:
			*out += "_:";
			*out += term.value;
			break;
		case Kind::kLiteral:
			*out += '"';
			AppendEscaped(out, term.value, false);
			*out += '"';
			if (!term.language.empty()) {
				*out += '@';
				*out += term.language;
			} else if (!term.datatype.empty()) {
				*out += "^^<";
				AppendEscaped(out, term.datatype, true);
				*out += '>';
			}
			break;
	}
}

}	// namespace detail

/** One statement as a line of N-Quads (without the line break). */
inline std::string
WriteNQuad(const Quad& quad)
{
	std::string line;
	detail::AppendTerm(&line, quad.subject);
	line += ' ';
	detail::AppendTerm(&line, quad.predicate);
	line += ' ';
	detail::AppendTerm(&line, quad.object);
	if (!quad.graph.IsEmpty()) {
		line += ' ';
		detail::AppendTerm(&line, quad.graph);
	}
	line += " .";
	return line;
}

/** The statements as N-Quads, a line each, in the order that they have. */
inline std::string
WriteNQuads(const std::vector<Quad>& quads)
{
	std::string text;
	for (const Quad& quad : quads) {
		text += WriteNQuad(quad);
		text += '\n';
	}
	return text;
}

namespace detail {

/** appends the UTF-8 of a code point */
inline void
AppendUtf8(std::string* out, uint32_t code)
{
	if (code < 0x80) {
		*out += static_cast<char>(code);
	} else if (code < 0x800) {
		*out += static_cast<char>(0xC0 | (code >> 6));
		*out += static_cast<char>(0x80 | (code & 0x3F));
	} else if (code < 0x10000) {
		*out += static_cast<char>(0xE0 | (code >> 12));
		*out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		*out += static_cast<char>(0x80 | (code & 0x3F));
	} else {
		*out += static_cast<char>(0xF0 | (code >> 18));
		*out += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
		*out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		*out += static_cast<char>(0x80 | (code & 0x3F));
	}
}

/** A reader of one line. */
class LineReader {
public:
	LineReader(const std::string& line) : fLine(line), fAt(0) {}

	void SkipBlanks() { while (fAt < fLine.size() && (fLine[fAt] == ' ' || fLine[fAt] == '\t')) fAt++; }
	bool AtEnd() { SkipBlanks(); return fAt >= fLine.size(); }
	bool AtComment() { SkipBlanks(); return fAt < fLine.size() && fLine[fAt] == '#'; }
	bool Accept(char c) { SkipBlanks(); if (fAt < fLine.size() && fLine[fAt] == c) { fAt++; return true; } return false; }
	bool Peek(char c) { SkipBlanks(); return fAt < fLine.size() && fLine[fAt] == c; }

	/** an escape sequence after the backslash; false if it is none */
	bool ReadEscape(std::string* out)
	{
		if (fAt >= fLine.size())
			return false;
		const char c = fLine[fAt++];
		switch (c) {
			case 't': *out += '\t'; return true;
			case 'b': *out += '\b'; return true;
			case 'n': *out += '\n'; return true;
			case 'r': *out += '\r'; return true;
			case 'f': *out += '\f'; return true;
			case '"': *out += '"'; return true;
			case '\'': *out += '\''; return true;
			case '\\': *out += '\\'; return true;
			case 'u':
			case 'U': {
				const int digits = c == 'u' ? 4 : 8;
				if (fAt + digits > fLine.size())
					return false;
				uint32_t code = 0;
				for (int i = 0; i < digits; i++) {
					const int value = HexValue(fLine[fAt++]);
					if (value < 0)
						return false;
					code = code * 16 + value;
				}
				if (code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF))
					return false;
				AppendUtf8(out, code);
				return true;
			}
		}
		return false;
	}

	/** `<iri>` */
	bool ReadIri(std::string* iri)
	{
		if (!Accept('<'))
			return false;
		while (fAt < fLine.size() && fLine[fAt] != '>') {
			if (fLine[fAt] == '\\') {
				fAt++;
				if (!ReadEscape(iri))
					return false;
			} else {
				*iri += fLine[fAt++];
			}
		}
		if (fAt >= fLine.size())
			return false;
		fAt++;
		return true;
	}

	/** `"text"` with the language or the datatype */
	bool ReadLiteral(Term* term)
	{
		if (!Accept('"'))
			return false;
		std::string text;
		while (fAt < fLine.size() && fLine[fAt] != '"') {
			if (fLine[fAt] == '\\') {
				fAt++;
				if (!ReadEscape(&text))
					return false;
			} else {
				text += fLine[fAt++];
			}
		}
		if (fAt >= fLine.size())
			return false;
		fAt++;
		std::string datatype, language;
		if (fAt < fLine.size() && fLine[fAt] == '@') {
			fAt++;
			while (fAt < fLine.size() && (isalnum(static_cast<unsigned char>(fLine[fAt])) || fLine[fAt] == '-'))
				language += static_cast<char>(tolower(static_cast<unsigned char>(fLine[fAt++])));
			if (language.empty())
				return false;
		} else if (fAt + 1 < fLine.size() && fLine[fAt] == '^' && fLine[fAt + 1] == '^') {
			fAt += 2;
			if (!ReadIri(&datatype))
				return false;
		}
		*term = language.empty() ? Typed(text, datatype.empty() ? std::string(ns::kXsd) + "string" : datatype) : Language(text, language);
		return true;
	}

	/** `_:label` */
	bool ReadBlank(std::string* label)
	{
		SkipBlanks();
		if (fAt + 1 >= fLine.size() || fLine[fAt] != '_' || fLine[fAt + 1] != ':')
			return false;
		fAt += 2;
		while (fAt < fLine.size() && fLine[fAt] != ' ' && fLine[fAt] != '\t')
			*label += fLine[fAt++];
		// a dot inside a label is part of it, the dots at its end are the end of the statement
		while (!label->empty() && label->back() == '.') {
			label->pop_back();
			fAt--;
		}
		return !label->empty();
	}

	bool ReadSubject(Term* term)
	{
		std::string text;
		if (Peek('<')) {
			if (!ReadIri(&text))
				return false;
			*term = Iri(text);
			return true;
		}
		if (ReadBlank(&text)) {
			*term = Blank(text);
			return true;
		}
		return false;
	}

	bool ReadObject(Term* term)
	{
		if (Peek('"'))
			return ReadLiteral(term);
		return ReadSubject(term);
	}

private:
	const std::string&	fLine;
	size_t				fAt;
};

}	// namespace detail

/**
 * Reads one line of N-Quads. @return 1 if the line is a statement (in `quad`), 0 if it is empty or a comment, -1 if it is not N-Quads (the reason in `error`).
 */
inline int
ParseNQuad(const std::string& line, Quad* quad, std::string* error = nullptr)
{
	detail::LineReader reader(line);
	if (reader.AtEnd() || reader.AtComment())
		return 0;

	Quad parsed;
	std::string predicate;
	const char* problem = nullptr;
	if (!reader.ReadSubject(&parsed.subject))
		problem = "no subject";
	else if (!reader.Peek('<') || !reader.ReadIri(&predicate))
		problem = "no predicate";
	else if (!reader.ReadObject(&parsed.object))
		problem = "no object";
	if (problem == nullptr) {
		parsed.predicate = Iri(predicate);
		if (reader.AtEnd()) {
			problem = "the statement does not end with a dot";
		} else if (!reader.Peek('.')) {
			Term graph;
			if (!reader.ReadSubject(&graph))
				problem = "no graph and no end of the statement";
			else
				parsed.graph = graph;
		}
	}
	if (problem == nullptr && !reader.Accept('.'))
		problem = "the statement does not end with a dot";
	if (problem == nullptr && !reader.AtEnd() && !reader.AtComment())
		problem = "text after the end of the statement";
	if (problem != nullptr) {
		if (error != nullptr)
			*error = problem;
		return -1;
	}
	*quad = parsed;
	return 1;
}

/**
 * Reads N-Quads (the statements are added to `quads`). A line that is not N-Quads is skipped and counted; the first of them is named in `firstError`
 * ("line 12: no object"). @return how many lines were skipped
 */
inline size_t
ParseNQuads(const std::string& text, std::vector<Quad>* quads, std::string* firstError = nullptr)
{
	size_t skipped = 0;
	size_t number = 0;
	size_t start = 0;
	while (start <= text.size()) {
		size_t end = text.find('\n', start);
		if (end == std::string::npos)
			end = text.size();
		number++;
		std::string line = text.substr(start, end - start);
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		Quad quad;
		std::string error;
		const int result = ParseNQuad(line, &quad, &error);
		if (result > 0) {
			quads->push_back(quad);
		} else if (result < 0) {
			if (skipped == 0 && firstError != nullptr)
				*firstError = "line " + std::to_string(number) + ": " + error;
			skipped++;
		}
		start = end + 1;
	}
	return skipped;
}

}	// namespace rdf
}	// namespace sen
