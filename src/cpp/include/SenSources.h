/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenSources.h
 * @brief The services that SEN's plugins get data from, with the terms under which it may be passed on (plain C++, no Haiku API).
 *
 * An export names, for each object, the sources that its attributes refer to (a link to their record, the credit of a picture, the service a copy was found at), and
 * for each source its licence or terms and the line that they ask for. What is said here is what the services say about their data; a picture, an abstract or a file
 * has rights of its own, which the attributes of the object record (`schema:license`, `schema:creditText`) if they are known.
 */

#include <string>
#include <vector>

namespace sen {
namespace sources {

struct Source {
	const char*	id;			///< `wikidata`
	const char*	title;		///< `Wikidata`
	const char*	iri;		///< the home page of the source, which names its node in an export
	const char*	license;	///< the IRI of the licence of its data, empty if it has no single one
	const char*	licenseName;	///< `CC0 1.0`, empty if it has no single one
	const char*	terms;		///< the line that goes with the data: the attribution that is asked for, or what to watch out for
	std::vector<const char*>	hosts;		///< the hosts of the links that point to a record or picture of the source
	std::vector<const char*>	credits;	///< what a `schema:creditText` says if it is from the source (a part of the text)
	std::vector<const char*>	services;	///< what a `SEN:source` of a copy says
};

inline const std::vector<Source>&
All()
{
	static const char kCc0[] = "https://creativecommons.org/publicdomain/zero/1.0/";
	static const std::vector<Source> sources = {
		{"arxiv", "arXiv", "https://arxiv.org/", kCc0, "CC0 1.0",
			"The metadata is free to reuse; each paper keeps the licence that its authors chose.", {"arxiv.org"}, {}, {"arxiv"}},
		{"crossref", "Crossref", "https://www.crossref.org/", "", "",
			"Bibliographic metadata is free to reuse; abstracts stay the property of their publishers or authors.", {"api.crossref.org", "crossref.org"}, {}, {"crossref"}},
		{"dblp", "dblp", "https://dblp.org/", kCc0, "CC0 1.0", "", {"dblp.org", "dblp.uni-trier.de"}, {}, {"dblp"}},
		{"gravatar", "Gravatar", "https://gravatar.com/", "", "",
			"A picture or profile belongs to the person whose account it is.", {"gravatar.com", "secure.gravatar.com"}, {"Gravatar"}, {}},
		{"libravatar", "Libravatar", "https://www.libravatar.org/", "", "",
			"A picture belongs to the person whose account it is.", {"seccdn.libravatar.org", "cdn.libravatar.org", "libravatar.org"}, {"Libravatar"}, {}},
		{"github", "GitHub", "https://github.com/", "", "",
			"A picture belongs to the person or organisation whose account it is.", {"avatars.githubusercontent.com"}, {"GitHub"}, {}},
		{"fediverse", "Fediverse accounts", "https://joinfediverse.wiki/", "", "",
			"A picture or text belongs to the person whose account it is.", {}, {"Fediverse", "Bluesky", "Mastodon"}, {}},
		{"openalex", "OpenAlex", "https://openalex.org/", kCc0, "CC0 1.0", "", {"openalex.org", "api.openalex.org"}, {"OpenAlex"}, {"openalex"}},
		{"openlibrary", "Open Library", "https://openlibrary.org/", "", "",
			"See https://openlibrary.org/developers/licensing; book covers and descriptions belong to their publishers or authors.",
			{"openlibrary.org", "covers.openlibrary.org"}, {"Open Library"}, {}},
		{"orcid", "ORCID", "https://orcid.org/", kCc0, "CC0 1.0", "", {"orcid.org", "pub.orcid.org"}, {}, {}},
		{"osm", "OpenStreetMap", "https://www.openstreetmap.org/", "https://opendatacommons.org/licenses/odbl/1-0/", "ODbL 1.0",
			"© OpenStreetMap contributors (https://www.openstreetmap.org/copyright). A database made from it has to be shared under the same licence.",
			{"openstreetmap.org", "nominatim.openstreetmap.org"}, {"OpenStreetMap"}, {}},
		{"ror", "Research Organization Registry (ROR)", "https://ror.org/", kCc0, "CC0 1.0", "", {"ror.org", "api.ror.org"}, {}, {}},
		{"semanticscholar", "Semantic Scholar", "https://www.semanticscholar.org/", "", "",
			"Data from Semantic Scholar (https://www.semanticscholar.org/?utm_source=api); see https://www.semanticscholar.org/product/api/license.",
			{"semanticscholar.org", "api.semanticscholar.org"}, {}, {"semanticscholar", "semantic scholar"}},
		{"tmdb", "The Movie Database (TMDB)", "https://www.themoviedb.org/", "", "",
			"This product uses the TMDB API but is not endorsed or certified by TMDB. Commercial use needs an agreement with TMDB (https://www.themoviedb.org/api-terms-of-use).",
			{"themoviedb.org", "image.tmdb.org"}, {"The Movie Database", "TMDB"}, {}},
		{"unpaywall", "Unpaywall", "https://unpaywall.org/", "", "", "See https://unpaywall.org/ for its terms.", {"unpaywall.org", "api.unpaywall.org"}, {}, {"unpaywall"}},
		{"wikidata", "Wikidata", "https://www.wikidata.org/", kCc0, "CC0 1.0", "The data is free to reuse; pictures are files of Wikimedia Commons with licences of their own.",
			{"wikidata.org"}, {"Wikidata"}, {}},
		{"commons", "Wikimedia Commons", "https://commons.wikimedia.org/", "", "",
			"Each file has its own licence: see the credit and licence of the picture.", {"commons.wikimedia.org", "upload.wikimedia.org"}, {"Wikimedia Commons"}, {}},
	};
	return sources;
}

/** the source whose node has this IRI, or NULL */
inline const Source*
ByIri(const std::string& iri)
{
	for (const Source& source : All()) {
		if (iri == source.iri)
			return &source;
	}
	return nullptr;
}

namespace detail {

/** whether the text has a link to this host: `://host/`, `://www.host` (the end of the host, not a part of a longer name) */
inline bool
LinksTo(const std::string& text, const char* host)
{
	for (size_t at = text.find("://"); at != std::string::npos; at = text.find("://", at + 3)) {
		size_t start = at + 3;
		if (text.compare(start, 4, "www.") == 0)
			start += 4;
		const size_t length = std::char_traits<char>::length(host);
		if (text.compare(start, length, host) != 0)
			continue;
		const size_t end = start + length;
		if (end >= text.size() || std::string("/?#:,; \t\n\"').>").find(text[end]) != std::string::npos)
			return true;
	}
	return false;
}

}	// namespace detail

/**
 * The sources that the value of an attribute refers to: a link to one of their hosts, the service that a `SEN:source` names, the credit of a picture. A plain mention of a
 * name in a text is not one.
 */
inline std::vector<const Source*>
Match(const std::string& attribute, const std::string& value)
{
	std::vector<const Source*> found;
	for (const Source& source : All()) {
		bool match = false;
		for (const char* host : source.hosts)
			match = match || detail::LinksTo(value, host);
		if (attribute == "schema:creditText") {
			for (const char* credit : source.credits)
				match = match || value.find(credit) != std::string::npos;
		}
		if (attribute == "SEN:source") {
			for (const char* service : source.services)
				match = match || value == service;
		}
		if (attribute == "SEN:openAlexId" || attribute == "openAlexId")
			match = match || (std::string(source.id) == "openalex" && !value.empty());
		if (match)
			found.push_back(&source);
	}
	return found;
}

}	// namespace sources
}	// namespace sen
