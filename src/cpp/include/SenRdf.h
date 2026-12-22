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
 * graph; an empty graph is the default graph), and the plain-text formats N-Quads (RDF 1.1) and JSON-LD (WriteJsonLd(), ParseJsonLd()), one statement per line, which every RDF tool reads and the
 * `gts` tool of GTS (`from-nq`) packs into a `.gts` file. N-Quads is exact and has no layout to get wrong: what is written is what a reader parses.
 *
 * The attributes of SEN are named by compact IRIs (`dc:title`, `schema:isbn`, `SEN:ID`): Expand() and Compact() translate between those names and IRIs with
 * the table of prefixes of the ontologies.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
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

/** Other spellings of a namespace that other programs write. What is read is taken as the one of Prefixes(); what SEN writes is that one only. */
struct Alias {
	const char*	iri;
	const char*	canonical;
};

inline const std::vector<Alias>&
Aliases()
{
	static const std::vector<Alias> aliases = {
		{"http://schema.org/", "https://schema.org/"},
		{"https://xmlns.com/foaf/0.1/", "http://xmlns.com/foaf/0.1/"},
		{"https://purl.org/dc/terms/", "http://purl.org/dc/terms/"},
		{"https://purl.org/dc/elements/1.1/", "http://purl.org/dc/elements/1.1/"},
		// (namespaces for SEN that were used before the ontologies named their own)
		{"https://sen-labs.org/ontology/", ns::kSen},
		{"https://sen-labs.org/relations/", ns::kSen},
	};
	return aliases;
}

/** The IRI with the namespace that SEN uses (`http://schema.org/name` is `https://schema.org/name`). */
inline std::string
Canonical(const std::string& iri)
{
	for (const Alias& alias : Aliases()) {
		const size_t length = strlen(alias.iri);
		if (iri.compare(0, length, alias.iri) == 0)
			return alias.canonical + iri.substr(length);
	}
	return iri;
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
Compact(const std::string& given)
{
	const std::string iri = Canonical(given);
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

// ---- JSON-LD 1.1 (the flattened form: one node object for each subject) ----

namespace detail {

/** writes the text as a JSON string (with the quotes); UTF-8 stays as it is */
inline void
AppendJsonString(std::string* out, const std::string& text)
{
	*out += '"';
	for (unsigned char c : text) {
		switch (c) {
			case '"':	*out += "\\\""; break;
			case '\\':	*out += "\\\\"; break;
			case '\n':	*out += "\\n"; break;
			case '\r':	*out += "\\r"; break;
			case '\t':	*out += "\\t"; break;
			default:
				if (c < 0x20 || c == 0x7F) {
					char buffer[8];
					snprintf(buffer, sizeof(buffer), "\\u%04X", c);
					*out += buffer;
				} else
					*out += static_cast<char>(c);
		}
	}
	*out += '"';
}

/** An IRI as the JSON-LD of SEN writes it as a key or a type: a compact IRI (`dc:title`) when a prefix of the context starts it, else the IRI. */
inline std::string
CompactForJson(const std::string& iri, std::set<std::string>* used)
{
	for (const Prefix& known : Prefixes()) {
		const std::string base = known.iri;
		if (iri.size() > base.size() && iri.compare(0, base.size(), base) == 0 && iri.compare(base.size(), 2, "//") != 0) {
			used->insert(known.name);
			return std::string(known.name) + ":" + iri.substr(base.size());
		}
	}
	return iri;
}

inline std::string
NodeId(const Term& term)
{
	return term.kind == Kind::kBlank ? "_:" + term.value : term.value;
}

}	// namespace detail

/**
 * The statements as JSON-LD: `{"@context": {prefixes}, "@graph": [nodes]}`, a node for each subject with its properties as arrays of values (the flattened form of JSON-LD 1.1,
 * which any processor expands and turns into RDF). Types are `@type`; an IRI is `{"@id": ...}`; a literal is a string, or `{"@value", "@type"}` / `{"@value", "@language"}`: nothing is
 * turned into a number, so that what was written is what is read. Statements of a named graph are in a node `{"@id": graph, "@graph": [nodes]}`.
 */
inline std::string
WriteJsonLd(const std::vector<Quad>& quads)
{
	std::set<std::string> used;
	// (graph -> subject -> predicate -> objects, in the order that they come)
	struct Node {
		std::vector<std::string> properties;
		std::map<std::string, std::vector<std::string> > values;
		std::vector<std::string> types;
	};
	std::vector<Term> graphs;
	std::map<Term, std::vector<Term> > subjects;
	std::map<std::pair<Term, Term>, Node> nodes;
	const std::string type = std::string(ns::kRdf) + "type";
	for (const Quad& quad : quads) {
		if (subjects.find(quad.graph) == subjects.end())
			graphs.push_back(quad.graph);
		std::vector<Term>& list = subjects[quad.graph];
		if (std::find(list.begin(), list.end(), quad.subject) == list.end())
			list.push_back(quad.subject);
		Node& node = nodes[std::make_pair(quad.graph, quad.subject)];
		if (quad.predicate.value == type && quad.object.kind == Kind::kIri) {
			node.types.push_back(detail::CompactForJson(quad.object.value, &used));
			continue;
		}
		std::string value;
		const Term& object = quad.object;
		if (object.kind == Kind::kLiteral) {
			if (object.language.empty() && object.datatype.empty()) {
				detail::AppendJsonString(&value, object.value);
			} else {
				value = "{\"@value\": ";
				detail::AppendJsonString(&value, object.value);
				if (!object.language.empty()) {
					value += ", \"@language\": ";
					detail::AppendJsonString(&value, object.language);
				} else {
					value += ", \"@type\": ";
					detail::AppendJsonString(&value, detail::CompactForJson(object.datatype, &used));
				}
				value += "}";
			}
		} else {
			value = "{\"@id\": ";
			detail::AppendJsonString(&value, detail::NodeId(object));
			value += "}";
		}
		const std::string key = detail::CompactForJson(quad.predicate.value, &used);
		if (node.values.find(key) == node.values.end())
			node.properties.push_back(key);
		node.values[key].push_back(value);
	}

	auto writeNodes = [&](std::string* out, const Term& graph, const std::string& indent) {
		bool first = true;
		for (const Term& subject : subjects[graph]) {
			const Node& node = nodes[std::make_pair(graph, subject)];
			*out += first ? "\n" : ",\n";
			first = false;
			*out += indent + "{\"@id\": ";
			detail::AppendJsonString(out, detail::NodeId(subject));
			if (!node.types.empty()) {
				*out += ", \"@type\": [";
				for (size_t i = 0; i < node.types.size(); i++) {
					if (i > 0)
						*out += ", ";
					detail::AppendJsonString(out, node.types[i]);
				}
				*out += "]";
			}
			for (const std::string& key : node.properties) {
				*out += ",\n" + indent + "  ";
				detail::AppendJsonString(out, key);
				*out += ": [";
				const std::vector<std::string>& values = node.values.at(key);
				for (size_t i = 0; i < values.size(); i++) {
					if (i > 0)
						*out += ", ";
					*out += values[i];
				}
				*out += "]";
			}
			*out += "}";
		}
	};

	std::string body;
	bool first = true;
	for (const Term& graph : graphs) {
		if (graph.IsEmpty()) {
			writeNodes(&body, graph, "    ");
			first = false;
			continue;
		}
		body += first ? "\n" : ",\n";
		first = false;
		body += "    {\"@id\": ";
		detail::AppendJsonString(&body, detail::NodeId(graph));
		body += ", \"@graph\": [";
		writeNodes(&body, graph, "      ");
		body += "]}";
	}

	std::string text = "{\n  \"@context\": {";
	bool firstPrefix = true;
	for (const Prefix& known : Prefixes()) {
		if (used.find(known.name) == used.end())
			continue;
		text += firstPrefix ? "\n    " : ",\n    ";
		firstPrefix = false;
		detail::AppendJsonString(&text, known.name);
		text += ": ";
		detail::AppendJsonString(&text, known.iri);
	}
	text += firstPrefix ? "},\n" : "\n  },\n";
	text += "  \"@graph\": [" + body + "]\n}\n";
	return text;
}

namespace detail {

/** A JSON value (what JSON-LD needs: no numbers beyond their text). */
struct Json {
	enum Type { kNull, kBool, kNumber, kString, kArray, kObject } type = kNull;
	std::string					text;			///< a string, or the text of a number or of true/false
	std::vector<Json>			items;
	std::vector<std::pair<std::string, Json> >	members;	///< in the order of the file

	const Json* Find(const std::string& key) const
	{
		for (const auto& member : members) {
			if (member.first == key)
				return &member.second;
		}
		return nullptr;
	}
};

class JsonReader {
public:
	JsonReader(const std::string& text) : fText(text), fAt(0) {}

	bool Read(Json* value, std::string* error)
	{
		if (!Value(value, 0)) {
			*error = fError.empty() ? "not JSON" : fError;
			return false;
		}
		Space();
		if (fAt != fText.size()) {
			*error = "text after the end of the JSON";
			return false;
		}
		return true;
	}

private:
	void Space() { while (fAt < fText.size() && isspace(static_cast<unsigned char>(fText[fAt]))) fAt++; }
	bool Fail(const char* what) { if (fError.empty()) fError = what; return false; }

	bool Value(Json* value, int depth)
	{
		if (depth > 64)
			return Fail("nested too deep");
		Space();
		if (fAt >= fText.size())
			return Fail("the JSON ends too soon");
		const char c = fText[fAt];
		if (c == '{') {
			fAt++;
			value->type = Json::kObject;
			Space();
			if (fAt < fText.size() && fText[fAt] == '}') { fAt++; return true; }
			while (true) {
				Space();
				std::string key;
				if (fAt >= fText.size() || fText[fAt] != '"' || !String(&key))
					return Fail("a key is missing");
				Space();
				if (fAt >= fText.size() || fText[fAt] != ':')
					return Fail("a colon is missing");
				fAt++;
				Json member;
				if (!Value(&member, depth + 1))
					return false;
				value->members.push_back(std::make_pair(key, member));
				Space();
				if (fAt < fText.size() && fText[fAt] == ',') { fAt++; continue; }
				if (fAt < fText.size() && fText[fAt] == '}') { fAt++; return true; }
				return Fail("a comma or } is missing");
			}
		}
		if (c == '[') {
			fAt++;
			value->type = Json::kArray;
			Space();
			if (fAt < fText.size() && fText[fAt] == ']') { fAt++; return true; }
			while (true) {
				Json item;
				if (!Value(&item, depth + 1))
					return false;
				value->items.push_back(item);
				Space();
				if (fAt < fText.size() && fText[fAt] == ',') { fAt++; continue; }
				if (fAt < fText.size() && fText[fAt] == ']') { fAt++; return true; }
				return Fail("a comma or ] is missing");
			}
		}
		if (c == '"') {
			value->type = Json::kString;
			return String(&value->text);
		}
		const char* words[] = {"true", "false", "null"};
		for (const char* word : words) {
			const size_t length = strlen(word);
			if (fText.compare(fAt, length, word) == 0) {
				value->type = word[0] == 'n' ? Json::kNull : Json::kBool;
				value->text = word;
				fAt += length;
				return true;
			}
		}
		const size_t start = fAt;
		while (fAt < fText.size() && (isdigit(static_cast<unsigned char>(fText[fAt])) || strchr("+-.eE", fText[fAt]) != nullptr))
			fAt++;
		if (fAt == start)
			return Fail("not a JSON value");
		value->type = Json::kNumber;
		value->text = fText.substr(start, fAt - start);
		return true;
	}

	int Hex4(size_t at)
	{
		if (at + 4 > fText.size())
			return -1;
		int code = 0;
		for (size_t i = at; i < at + 4; i++) {
			const char h = fText[i];
			code <<= 4;
			if (h >= '0' && h <= '9') code |= h - '0';
			else if (h >= 'a' && h <= 'f') code |= h - 'a' + 10;
			else if (h >= 'A' && h <= 'F') code |= h - 'A' + 10;
			else return -1;
		}
		return code;
	}

	bool String(std::string* out)
	{
		fAt++;	// the quote
		while (fAt < fText.size()) {
			const char c = fText[fAt++];
			if (c == '"')
				return true;
			if (c != '\\') {
				*out += c;
				continue;
			}
			if (fAt >= fText.size())
				break;
			const char e = fText[fAt++];
			switch (e) {
				case 'n': *out += '\n'; break;
				case 'r': *out += '\r'; break;
				case 't': *out += '\t'; break;
				case 'b': *out += '\b'; break;
				case 'f': *out += '\f'; break;
				case '/': case '\\': case '"': *out += e; break;
				case 'u':
				{
					int code = Hex4(fAt);
					if (code < 0)
						return Fail("a bad \\u escape");
					fAt += 4;
					if (code >= 0xD800 && code < 0xDC00 && fText.compare(fAt, 2, "\\u") == 0) {
						const int low = Hex4(fAt + 2);
						if (low >= 0xDC00 && low < 0xE000) {
							code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
							fAt += 6;
						}
					}
					AppendUtf8(out, static_cast<uint32_t>(code));
					break;
				}
				default:
					return Fail("a bad escape in a string");
			}
		}
		return Fail("a string does not end");
	}

	const std::string&	fText;
	size_t				fAt;
	std::string			fError;
};

/** the state of one JSON-LD document that is read: the prefixes of its context, the blank nodes that it makes */
struct JsonLdReader {
	/** what a term of the context says about its values */
	struct Coercion {
		std::string type;		///< `@id`, `@vocab` or the IRI of a datatype; empty: the value is what it is
		std::string language;
	};

	std::map<std::string, std::string>	prefixes;
	std::map<std::string, Coercion>		coercions;	///< by the term
	std::string							vocab;
	std::vector<Quad>*					quads;
	std::string							error;
	size_t								skipped = 0;
	int									blanks = 0;

	std::string Expand(const std::string& name, bool isVocab) const
	{
		const size_t colon = name.find(':');
		if (colon != std::string::npos && name.compare(colon + 1, 2, "//") != 0) {
			const auto found = prefixes.find(name.substr(0, colon));
			if (found != prefixes.end())
				return found->second + name.substr(colon + 1);
		}
		if (colon == std::string::npos && isVocab && !vocab.empty())
			return vocab + name;
		const auto term = prefixes.find(name);
		if (colon == std::string::npos && term != prefixes.end())
			return term->second;
		return name;
	}

	void ReadContext(const Json& context)
	{
		if (context.type == Json::kArray) {
			for (const Json& item : context.items)
				ReadContext(item);
			return;
		}
		if (context.type != Json::kObject)
			return;
		for (const auto& member : context.members) {
			if (member.first == "@vocab" && member.second.type == Json::kString)
				vocab = member.second.text;
			else if (member.second.type == Json::kString && member.first[0] != '@') {
				prefixes[member.first] = member.second.text;
				coercions.erase(member.first);
			} else if (member.second.type == Json::kObject && !member.first.empty() && member.first[0] != '@') {
				const Json* id = member.second.Find("@id");
				if (id != nullptr && id->type == Json::kString)
					prefixes[member.first] = id->text;
				Coercion coercion;
				const Json* type = member.second.Find("@type");
				if (type != nullptr && type->type == Json::kString)
					coercion.type = type->text;
				const Json* language = member.second.Find("@language");
				if (language != nullptr && language->type == Json::kString)
					coercion.language = language->text;
				if (!coercion.type.empty() || !coercion.language.empty())
					coercions[member.first] = coercion;
			}
		}
		// (a term may be written with another, and that one with a third: until nothing changes, but not for ever)
		for (int pass = 0; pass < 8; pass++) {
			bool changed = false;
			for (auto& entry : prefixes) {
				const std::string expanded = Expand(entry.second, false);
				if (expanded != entry.second && expanded.size() < 4096) {
					entry.second = expanded;
					changed = true;
				}
			}
			if (!changed)
				break;
		}
	}

	Term NodeTerm(const std::string& id) const
	{
		if (id.compare(0, 2, "_:") == 0)
			return Blank(id.substr(2));
		return Iri(Expand(id, false));
	}

	/** reads a value of a property: adds the statement; a node object inside is read as a node of its own */
	void ReadValue(const Term& subject, const Term& predicate, const Json& value, const Term& graph, const std::string& language, const Coercion& coercion)
	{
		Quad quad;
		quad.subject = subject;
		quad.predicate = predicate;
		quad.graph = graph;
		switch (value.type) {
			case Json::kString:
				if (coercion.type == "@id")
					quad.object = NodeTerm(value.text);
				else if (coercion.type == "@vocab")
					quad.object = Iri(Expand(value.text, true));
				else if (!coercion.type.empty() && coercion.type[0] != '@')
					quad.object = Typed(value.text, Expand(coercion.type, true));
				else if (!coercion.language.empty())
					quad.object = Language(value.text, coercion.language);
				else
					quad.object = language.empty() ? Literal(value.text) : Language(value.text, language);
				break;
			case Json::kNumber:
				quad.object = Typed(value.text, std::string(ns::kXsd) + (value.text.find_first_of(".eE") == std::string::npos ? "integer" : "double"));
				break;
			case Json::kBool:
				quad.object = Typed(value.text, std::string(ns::kXsd) + "boolean");
				break;
			case Json::kArray:
				for (const Json& item : value.items)
					ReadValue(subject, predicate, item, graph, language, coercion);
				return;
			case Json::kObject:
			{
				const Json* literal = value.Find("@value");
				if (literal != nullptr) {
					std::string text = literal->text;
					const Json* typeMember = value.Find("@type");
					const Json* languageMember = value.Find("@language");
					if (literal->type == Json::kNull)
						return;
					if (languageMember != nullptr && languageMember->type == Json::kString)
						quad.object = Language(text, languageMember->text);
					else if (typeMember != nullptr && typeMember->type == Json::kString)
						quad.object = Typed(text, Expand(typeMember->text, true));
					else if (literal->type == Json::kBool)
						quad.object = Typed(text, std::string(ns::kXsd) + "boolean");
					else if (literal->type == Json::kNumber)
						quad.object = Typed(text, std::string(ns::kXsd) + (text.find_first_of(".eE") == std::string::npos ? "integer" : "double"));
					else
						quad.object = Literal(text);
					break;
				}
				// (`@set` and `@list` are the values of the property; the order of a list is that of the statements)
				const Json* set = value.Find("@set");
				if (set == nullptr)
					set = value.Find("@list");
				if (set != nullptr) {
					ReadValue(subject, predicate, *set, graph, language, coercion);
					return;
				}
				const Json* id = value.Find("@id");
				// (a node object: with its own properties it is a node that is read too; `{"@id": ...}` alone is a reference)
				if (id != nullptr && id->type == Json::kString)
					quad.object = NodeTerm(id->text);
				else
					quad.object = Blank("j" + std::to_string(++blanks));
				quads->push_back(quad);
				if (value.members.size() > (id != nullptr ? 1u : 0u))
					ReadNode(value, graph, quad.object);
				return;
			}
			case Json::kNull:
				return;
		}
		quads->push_back(quad);
	}

	void ReadNode(const Json& node, const Term& graph, const Term& knownSubject = Term())
	{
		const Json* graphMember = node.Find("@graph");
		const Json* id = node.Find("@id");
		Term subject = knownSubject;
		if (subject.IsEmpty()) {
			if (id != nullptr && id->type == Json::kString)
				subject = NodeTerm(id->text);
			else
				subject = Blank("j" + std::to_string(++blanks));
		}
		if (graphMember != nullptr) {
			// (a graph object: its nodes belong to the graph that it names, no further)
			const Term inner = (id != nullptr && id->type == Json::kString) ? NodeTerm(id->text) : graph;
			ReadGraph(*graphMember, inner);
			return;
		}
		for (const auto& member : node.members) {
			const std::string& key = member.first;
			if (key == "@id" || key == "@context")
				continue;
			if (key == "@type") {
				std::vector<const Json*> types;
				if (member.second.type == Json::kArray)
					for (const Json& item : member.second.items)
						types.push_back(&item);
				else
					types.push_back(&member.second);
				for (const Json* item : types) {
					if (item->type != Json::kString)
						continue;
					quads->push_back(MakeQuad(subject, Iri(std::string(ns::kRdf) + "type"), Iri(Expand(item->text, true))));
					quads->back().graph = graph;
				}
				continue;
			}
			if (key[0] == '@') {
				skipped++;
				continue;
			}
			const auto coercion = coercions.find(key);
			ReadValue(subject, Iri(Expand(key, true)), member.second, graph, "", coercion == coercions.end() ? Coercion() : coercion->second);
		}
	}

	void ReadGraph(const Json& list, const Term& graph)
	{
		if (list.type == Json::kArray) {
			for (const Json& item : list.items) {
				if (item.type == Json::kObject)
					ReadNode(item, graph);
			}
		} else if (list.type == Json::kObject)
			ReadNode(list, graph);
	}
};

}	// namespace detail

/**
 * Reads JSON-LD (the statements are added to `quads`): the form that WriteJsonLd() writes, and the common forms of other programs (an object or an array of node objects, `@graph`, a
 * context with prefixes and `@vocab`, `@type`, `@id`, value objects, nested nodes). What it does not read (remote contexts, `@reverse`...) is skipped and counted.
 * @return how many parts were skipped, or -1 if it is not JSON (the reason in `error`)
 */
inline int
ParseJsonLd(const std::string& text, std::vector<Quad>* quads, std::string* error = nullptr)
{
	detail::Json root;
	std::string problem;
	detail::JsonReader reader(text);
	if (!reader.Read(&root, &problem)) {
		if (error != nullptr)
			*error = problem;
		return -1;
	}
	detail::JsonLdReader state;
	state.quads = quads;
	const detail::Json* context = root.type == detail::Json::kObject ? root.Find("@context") : nullptr;
	if (context != nullptr)
		state.ReadContext(*context);
	if (root.type == detail::Json::kObject && root.Find("@graph") != nullptr && root.Find("@id") == nullptr)
		state.ReadGraph(*root.Find("@graph"), Term());
	else
		state.ReadGraph(root, Term());
	if (error != nullptr)
		*error = state.error;
	return static_cast<int>(state.skipped);
}

/** @return true if the text looks like JSON (an object or an array) and not like N-Quads: the first character that is no space says it */
inline bool
LooksLikeJson(const std::string& text)
{
	for (unsigned char c : text) {
		if (isspace(c) || c == 0xEF || c == 0xBB || c == 0xBF)	// (a byte order mark)
			continue;
		return c == '{' || c == '[';
	}
	return false;
}

}	// namespace rdf
}	// namespace sen
