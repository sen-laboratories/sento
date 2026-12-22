/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenAttribution.h
 * @brief What the recipient of an export has to know before passing it on, in words: who shares it under which licence, where the data comes from, whose pictures
 * and copies are in it and what is not known (plain C++, no Haiku API).
 */

#include "SenExchange.h"

#include <ctype.h>

namespace sen {
namespace exchange {

/** a licence that someone who exports can give for their own work */
struct License {
	const char*	iri;
	const char*	name;
};

inline const std::vector<License>&
Licenses()
{
	static const std::vector<License> licenses = {
		{"https://creativecommons.org/publicdomain/zero/1.0/", "CC0 1.0"},
		{"https://creativecommons.org/licenses/by/4.0/", "CC BY 4.0"},
		{"https://creativecommons.org/licenses/by-sa/4.0/", "CC BY-SA 4.0"},
		{"https://creativecommons.org/licenses/by-nc/4.0/", "CC BY-NC 4.0"},
		{"https://creativecommons.org/licenses/by-nc-sa/4.0/", "CC BY-NC-SA 4.0"},
	};
	return licenses;
}

/** `CC BY 4.0` for its IRI; the IRI itself for one that is not in the list */
inline std::string
LicenseName(const std::string& iri)
{
	for (const License& license : Licenses()) {
		if (iri == license.iri)
			return license.name;
	}
	return iri;
}

/** the rights of the dataset in words, for its `dcterms:rights` */
inline std::string
DatasetRights(const std::string& creator, const std::string& license)
{
	const std::string who = creator.empty() ? "the person who shared this" : creator;
	std::string text = license.empty() ? "No licence is given for the work of " + who + " itself: ask before passing it on."
		: "The work of " + who + " itself is shared under " + LicenseName(license) + ".";
	return text + " Data, pictures and texts from other sources keep their own terms, which are named with each source.";
}

/** what is to be said of one object of an imported dataset, empty if the dataset says nothing of who shares it */
inline std::string
RightsOf(const Dataset& dataset, const Entity& entity)
{
	if (dataset.creator.empty() && dataset.license.empty())
		return std::string();
	std::string text = "Shared by " + (dataset.creator.empty() ? std::string("someone who is not named") : dataset.creator);
	text += dataset.license.empty() ? ", no licence given." : " under " + LicenseName(dataset.license) + ".";
	std::string from;
	for (const sources::Source* source : SourcesOf(entity.attributes)) {
		from += (from.empty() ? "" : ", ") + std::string(source->title);
		if (source->licenseName[0] != '\0')
			from += std::string(" (") + source->licenseName + ")";
	}
	return from.empty() ? text : text + " Data from " + from + " stays under its own terms.";
}

namespace detail {

/** the address of the text of a Creative Commons licence that is named as `CC BY-SA 2.0` or `CC0`; empty for any other name */
inline std::string
CreativeCommonsLink(const std::string& name)
{
	if (name == "CC0" || name == "CC0 1.0")
		return "https://creativecommons.org/publicdomain/zero/1.0/";
	const size_t space = name.find(' ', 3);
	if (name.compare(0, 3, "CC ") != 0 || space == std::string::npos)
		return std::string();
	std::string terms = name.substr(3, space - 3);
	const std::string version = name.substr(space + 1);
	for (char& c : terms)
		c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
	if (terms.compare(0, 2, "by") != 0 || terms.find_first_not_of("bynsacd-") != std::string::npos
			|| version.empty() || version.find_first_not_of("0123456789.") != std::string::npos)
		return std::string();
	return "https://creativecommons.org/licenses/" + terms + "/" + version + "/";
}

inline std::string
AttributeOf(const Entity& entity, const std::string& name)
{
	std::string values;
	for (const Property& property : entity.attributes) {
		if (property.name == name && property.value.type != Value::kGroup && !property.value.text.empty())
			values += (values.empty() ? "" : ", ") + property.value.text;
	}
	return values;
}

/** a cell of a Markdown table: one line, no bar */
inline std::string
Cell(const std::string& text)
{
	std::string out;
	for (char c : text) {
		if (c == '|')
			out += "\\|";
		else
			out += (c == '\n' || c == '\r') ? ' ' : c;
	}
	return out.empty() ? "-" : out;
}

/** the licence that an object records for its picture: its own, else what its credit line says */
inline std::string
PictureLicense(const std::string& license, const std::string& credit)
{
	if (!license.empty())
		return license;
	for (const char* mark : {"CC BY", "CC0", "CC-BY", "Public domain", "public domain", "GFDL"}) {
		if (credit.find(mark) != std::string::npos)
			return "see the credit";
	}
	return std::string();
}

}	// namespace detail

/** what has no recorded licence in a list of credits */
struct Gaps {
	size_t	pictures = 0;
	size_t	files = 0;
};

/** The list of credits of a dataset, as Markdown: to go with the export, and with what is shown of it (a video, a slide). */
inline std::string
AttributionText(const Dataset& dataset, Gaps* gaps = nullptr)
{
	std::vector<const Entity*> entities;
	for (const Entity& entity : dataset.entities)
		entities.push_back(&entity);
	std::stable_sort(entities.begin(), entities.end(), [](const Entity* a, const Entity* b) { return a->fileName < b->fileName; });

	std::map<const sources::Source*, size_t> used;
	std::set<std::string> earlier;	// who shared what is in here before (an import keeps it)
	std::string pictures, files, copies;
	size_t unlicensed = 0, unlicensedFiles = 0;
	for (const Entity* entity : entities) {
		for (const sources::Source* source : SourcesOf(entity->attributes))
			used[source]++;
		// (a program that made something is attributed by its signature: it has not shared anything)
		const std::string sharer = detail::AttributeOf(*entity, "prov:wasAttributedTo");
		if (!sharer.empty() && sharer != dataset.creator && sharer.compare(0, 12, "application/") != 0)
			earlier.insert(sharer);

		std::string picture = detail::AttributeOf(*entity, "schema:image");
		if (picture.empty())
			picture = detail::AttributeOf(*entity, "schema:logo");
		const std::string credit = detail::AttributeOf(*entity, "schema:creditText");
		if (!picture.empty() || !credit.empty() || entity->picture) {
			std::string license = detail::PictureLicense(detail::AttributeOf(*entity, "schema:license"), credit);
			if (license.empty()) {
				license = "**not recorded**";
				unlicensed++;
			}
			const std::string link = detail::CreativeCommonsLink(license);
			if (!link.empty())
				license = "[" + license + "](" + link + ")";
			pictures += "| " + detail::Cell(entity->fileName) + " | " + detail::Cell(picture) + " | " + detail::Cell(credit) + " | " + detail::Cell(license) + " |\n";
		}

		std::string copyLicense;
		for (const Property& property : entity->attributes) {
			if (property.name != "schema:encoding" || property.value.type != Value::kGroup)
				continue;
			for (const Property& copy : property.value.group) {
				std::string url, license;
				for (const Property& field : copy.value.group) {
					if (field.name == "schema:contentUrl")
						url = field.value.text;
					else if (field.name == "schema:license")
						license = field.value.text;
				}
				if (copyLicense.empty())
					copyLicense = license;
				copies += "| " + detail::Cell(entity->fileName) + " | " + detail::Cell(url) + " | " + detail::Cell(license.empty() ? "not recorded" : license) + " |\n";
			}
		}

		if (!entity->content.empty()) {
			std::string license = detail::AttributeOf(*entity, "dcterms:license");
			if (license.empty())
				license = copyLicense;
			if (license.empty()) {
				license = "**not recorded**";
				unlicensedFiles++;
			}
			files += "| " + detail::Cell(entity->fileName) + " | " + detail::Cell(license) + " |\n";
		}
	}
	for (const Relation& relation : dataset.relations) {
		for (const sources::Source* source : SourcesOf(relation.properties))
			used.insert({source, 0});
	}

	std::string text = "# Attribution" + (dataset.title.empty() ? std::string() : ": " + dataset.title) + "\n\n";
	text += "- Shared by: " + (dataset.creator.empty() ? std::string("not stated") : dataset.creator) + "\n";
	text += "- Licence of their own work: "
		+ (dataset.license.empty() ? std::string("none given") : LicenseName(dataset.license) + " (" + dataset.license + ")") + "\n";
	if (!dataset.generatedAt.empty())
		text += "- Exported: " + dataset.generatedAt + (dataset.software.empty() ? std::string() : " with " + dataset.software) + "\n";
	if (!earlier.empty()) {
		std::string names;
		for (const std::string& name : earlier)
			names += (names.empty() ? "" : ", ") + name;
		text += "- Holds objects that were shared by: " + names + "\n";
	}
	text += "\n## Before you pass it on\n\n";
	text += "- Data, pictures and texts from other sources keep their own terms.\n";
	if (unlicensed > 0)
		text += "- **Pictures without a recorded licence: " + std::to_string(unlicensed) + ".** Check them before you publish them.\n";
	if (unlicensedFiles > 0)
		text += "- **Files without a recorded licence: " + std::to_string(unlicensedFiles) + ".** Do not pass them on unless you know that you may.\n";
	if (!pictures.empty())
		text += "- The pictures are kept scaled down. Where you show one, give its credit and licence with it (Creative Commons licences ask to say so, too, if it was changed).\n";
	text += "- Descriptions and abstracts can be protected by the rights of their authors or publishers, also where the data around them is free.\n";

	if (!used.empty()) {
		text += "\n## Data sources\n\n| Source | Licence | Objects | What to know |\n|---|---|---|---|\n";
		for (const sources::Source& source : sources::All()) {
			auto found = used.find(&source);
			if (found == used.end())
				continue;
			const std::string license = source.licenseName[0] != '\0' ? std::string("[") + source.licenseName + "](" + source.license + ")" : "see the notes";
			text += "| [" + std::string(source.title) + "](" + source.iri + ") | " + license + " | " + std::to_string(found->second) + " | "
				+ detail::Cell(source.terms) + " |\n";
		}
	}
	if (!pictures.empty())
		text += "\n## Pictures and logos\n\n| Of | Picture | Credit | Licence |\n|---|---|---|---|\n" + pictures;
	if (!copies.empty())
		text += "\n## Copies of publications (links)\n\n| Publication | Copy | Licence |\n|---|---|---|\n" + copies;
	if (!files.empty())
		text += "\n## Files that are part of the export\n\n| File | Licence |\n|---|---|\n" + files;
	if (gaps != nullptr) {
		gaps->pictures = unlicensed;
		gaps->files = unlicensedFiles;
	}
	return text;
}

}	// namespace exchange
}	// namespace sen
