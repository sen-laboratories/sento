/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenExchange.h
 * @brief The objects of SEN as RDF statements and back, for export and import (plain C++, no Haiku API, tested on every platform in tests/SenExchangeTest.cpp).
 *
 * What a program that reads the disk (the server) hands over is a Dataset: the entities (the files that have a `SEN:ID`, with their attributes) and the
 * relations between them. ToQuads() makes statements of it, FromQuads() makes a Dataset of statements; the formats (N-Quads in SenRdf.h, `.gts`) only carry the
 * statements. Everything that is written is read back as it was written; what the format cannot say stays out and is named in `Dataset::notes`.
 *
 * **An entity** is `<urn:sen:TSID>` (SenId.h). It has
 *   - `rdf:type` the type of the file as an IRI (`https://sen-labs.org/ns/mime/entity/x-vnd.sen-labs.entity.book`), for the programs that ask for a type,
 *   - `sen:mimeType` (BEOS:TYPE, the technical type) and `sen:semanticType` (META:TYPE, what the file is), `sen:fileName`,
 *   - one statement for each attribute, the predicate is the IRI of its name (SenRdf.h Expand(): `dc:title` is `http://purl.org/dc/elements/1.1/title`): a string,
 *     `xsd:integer`, `xsd:double`, `xsd:boolean` or `xsd:dateTime` literal. A list that a file keeps in one string (`Andy Hunt;Dave Thomas`) is one literal as it
 *     is stored: RDF has no order of the values of a predicate, the order of the authors is what the file says,
 *   - `sen:content` (the IRI of the file's bytes, `urn:blake3:...` in a `.gts` file) and `sen:contentSize`, if the file is part of the exchange.
 *
 * **A relation** is a node of its own, `<urn:sen:rel:SOURCE:TYPE:TARGET>` (with `:1`, `:2` for several of one type between two files), of the type `sen:Relation`
 * with `sen:relationType`, `sen:source`, `sen:target`, and its properties as the attributes of an entity (the label of the relation, its confidence, its
 * provenance). A property that is a message of its own (`oa:hasTarget` with its selectors) is a node `<relation>/<name>[.n]` with the properties of the message.
 * Nothing in it is a blank node: the nodes keep their names when two files are merged. If the type of the relation has a predicate in an ontology
 * (`schema:isBasedOn`), the statement `<source> <predicate> <target>` is written as well, so that a reader who does not know SEN's relation nodes sees the link.
 *
 * **Lists of things** that a file keeps in one message (the authors of a paper `schema:author`, the places to read it `schema:encoding`) are written as one node for
 * each, with its class (`schema:Person`, `schema:MediaObject`), and are put together again when they are read.
 *
 * **Where it comes from** (SenSources.h): an object that refers to a record of a service (Wikidata, OpenStreetMap, ...) has `prov:wasDerivedFrom` the service, and
 * the node of the dataset names each of them once, with its licence and the line that goes with its data. Who shared the dataset and under which licence
 * (`dcterms:creator`, `dcterms:license`, `dcterms:rights` of the node) is said if the caller gave it.
 */

#include "SenId.h"
#include "SenRdf.h"
#include "SenSources.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace sen {
namespace exchange {

namespace pred {
inline const std::string kType			= std::string(rdf::ns::kRdf) + "type";
inline const std::string kMimeType		= std::string(rdf::ns::kSen) + "mimeType";
inline const std::string kSemanticType	= std::string(rdf::ns::kSen) + "semanticType";
inline const std::string kFileName		= std::string(rdf::ns::kSen) + "fileName";
inline const std::string kContent		= std::string(rdf::ns::kSen) + "content";
inline const std::string kContentSize	= std::string(rdf::ns::kSen) + "contentSize";
inline const std::string kRelationType	= std::string(rdf::ns::kSen) + "relationType";
inline const std::string kSource		= std::string(rdf::ns::kSen) + "source";
inline const std::string kTarget		= std::string(rdf::ns::kSen) + "target";
inline const std::string kRelation		= std::string(rdf::ns::kSen) + "Relation";
}	// namespace pred

inline const char kRelationIriPrefix[] = "urn:sen:rel:";
/** the node of the dataset itself, which has the title */
inline const std::string kDatasetIri = std::string(rdf::ns::kSen) + "dataset";
inline const std::string kTitleIri = "http://purl.org/dc/terms/title";

/** the vocabulary of the description of the data: PROV-O for where it comes from, OWL and RDFS for the ontologies and types it uses */
namespace meta {
inline const std::string kProv			= "http://www.w3.org/ns/prov#";
inline const std::string kRdfs			= "http://www.w3.org/2000/01/rdf-schema#";
inline const std::string kOwl			= "http://www.w3.org/2002/07/owl#";
inline const std::string kDcterms		= "http://purl.org/dc/terms/";
inline const std::string kOntologyIri	= "https://sen-labs.org/ns/ontology/";	///< + the name of the ontology: `.../people`
inline const std::string kActivityIri	= "urn:sen:export:";					///< + the time of the export
inline const std::string kAgentIri		= std::string(rdf::ns::kSen) + "server";
inline const std::string kPackage		= std::string(rdf::ns::kSen) + "package";
inline const std::string kDerivedFrom	= kProv + "wasDerivedFrom";
}	// namespace meta


/** A value of an attribute or a property. */
struct Property;

struct Value {
	enum Type { kString, kInteger, kReal, kBool, kTime, kGroup };

	Type					type = kString;
	std::string				text;		///< the value as text; a time as `2026-12-11T20:15:00Z`, a bool as `true` or `false`
	std::vector<Property>	group;		///< of a kGroup: the properties of the message
};

struct Property {
	std::string	name;	///< the name of the attribute (`dc:title`, `SEN:annotations`)
	Value		value;
};

inline Property
Text(const std::string& name, const std::string& text)
{
	Property p;
	p.name = name;
	p.value.text = text;
	return p;
}

inline Property
Of(const std::string& name, Value::Type type, const std::string& text)
{
	Property p;
	p.name = name;
	p.value.type = type;
	p.value.text = text;
	return p;
}

/** A file with a SEN:ID. */
struct Entity {
	std::string				id;				///< SEN:ID (the TSID)
	std::string				mimeType;		///< BEOS:TYPE
	std::string				semanticType;	///< META:TYPE, empty if the file has none
	std::string				fileName;
	std::vector<Property>	attributes;
	std::string				content;		///< the IRI of the bytes of the file in the exchange, empty if they are not part of it
	int64_t					contentSize = -1;
	bool					picture = false;	///< the file shows a picture of its own that is not in the exchange (a thumbnail); not written, for the list of credits
};

/** One relation: stored at the source, as SEN:REL:<type> with the target's id and these properties. */
struct Relation {
	std::string				type;			///< `relation/x-vnd.sen-labs.relation.docref`
	std::string				from, to;		///< SEN:IDs
	int						index = 0;		///< of several relations of one type between two files: which one (0 is the first)
	std::vector<Property>	properties;
	std::string				predicate;		///< the IRI of the type in an ontology (`https://schema.org/isBasedOn`), if it has one: written as a statement of its own (not read back: the type has it)
};

/** An ontology that the data needs (the types that it uses are defined by it). */
struct Ontology {
	std::string				name;			///< `people`
	std::string				version;		///< `0.1.0`
	std::string				description;
	std::string				source;			///< the schema it is made from (an IRI)
	std::string				package;		///< what installs it (`sen_ontology_people`)
	std::vector<std::string> dependencies;	///< names of ontologies that it builds on
};

/** A type that the data uses, with the ontology that defines it. */
struct TypeInfo {
	std::string				mimeType;		///< `entity/x-vnd.sen-labs.entity.person`, `relation/x-vnd.sen-labs.relation.authorship`
	std::string				label;			///< `Person`
	std::string				ontology;		///< the name of the ontology that defines it, empty if unknown
	bool					relation = false;
};

struct Dataset {
	std::vector<Entity>		entities;
	std::vector<Relation>	relations;
	std::vector<Ontology>	ontologies;		///< the ontologies the types come from: written as `owl:Ontology`, and as what the export `prov:used`
	std::vector<TypeInfo>	types;			///< the types used, written as `rdfs:Class` (entities) and `rdf:Property` (relations) with `rdfs:isDefinedBy` the ontology
	std::string				generatedAt;	///< when it was made (ISO time): `prov:generatedAtTime`; empty: no description of the origin is written
	std::string				software;		///< what made it (`SEN Server 1.0.0-beta.11`): a `prov:SoftwareAgent`
	std::string				title;			///< what the dataset is called (the contexts that were exported): written as `dcterms:title` of `sen:dataset`; a suggestion for the name of a context on import
	std::string				creator;		///< who shares it (`dcterms:creator`), empty if not said
	std::string				license;		///< the IRI of the licence that the creator gives for their own work (`dcterms:license`), empty if none
	std::string				rights;			///< what the recipient has to know about it, in words (`dcterms:rights`)
	std::vector<std::string> notes;			///< what could not be taken over (read: statements that are no attribute of SEN), at most a few lines
	size_t					ignored = 0;	///< how many statements of that kind
};


// ---- time ----

/** `2026-12-11T20:15:00Z` for the seconds since 1970 (UTC). */
inline std::string
TimeToIso(int64_t seconds)
{
	int64_t days = seconds / 86400;
	int64_t rest = seconds % 86400;
	if (rest < 0) {
		rest += 86400;
		days--;
	}
	// days -> civil date (H. Hinnant)
	days += 719468;
	const int64_t era = (days >= 0 ? days : days - 146096) / 146097;
	const int64_t dayOfEra = days - era * 146097;
	const int64_t yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
	int64_t year = yearOfEra + era * 400;
	const int64_t dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
	const int64_t mp = (5 * dayOfYear + 2) / 153;
	const int64_t day = dayOfYear - (153 * mp + 2) / 5 + 1;
	const int64_t month = mp < 10 ? mp + 3 : mp - 9;
	if (month <= 2)
		year++;
	char buffer[40];
	snprintf(buffer, sizeof(buffer), "%04lld-%02lld-%02lldT%02lld:%02lld:%02lldZ", static_cast<long long>(year), static_cast<long long>(month),
		static_cast<long long>(day), static_cast<long long>(rest / 3600), static_cast<long long>(rest % 3600 / 60), static_cast<long long>(rest % 60));
	return buffer;
}

namespace detail {

/** civil date -> days since 1970 (H. Hinnant) */
inline int64_t
DaysFromCivil(int year, int month, int day)
{
	const int64_t y = month <= 2 ? year - 1 : year;
	const int64_t era = (y >= 0 ? y : y - 399) / 400;
	const int64_t yearOfEra = y - era * 400;
	const int64_t dayOfYear = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
	const int64_t dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
	return era * 146097 + dayOfEra - 719468;
}

/** `1815`, `1945-07`, `1815-12-10` (with `-` before a year before the era, `Z` after it): the parts that are missing are the first */
inline bool
ParseDay(const std::string& text, int* year, int* month, int* day)
{
	size_t at = 0, end = text.size();
	if (end > 0 && text[end - 1] == 'Z')
		end--;
	const bool before = at < end && text[at] == '-';
	if (before)
		at++;
	auto number = [&](size_t least, size_t most, int* out) {
		size_t digits = 0;
		int value = 0;
		while (at < end && text[at] >= '0' && text[at] <= '9' && digits < most) {
			value = value * 10 + (text[at++] - '0');
			digits++;
		}
		*out = value;
		return digits >= least;
	};
	*month = 1;
	*day = 1;
	if (!number(4, 6, year))
		return false;
	if (before)
		*year = -*year;
	if (at < end) {
		if (text[at++] != '-' || !number(2, 2, month))
			return false;
		if (at < end && (text[at++] != '-' || !number(2, 2, day)))
			return false;
	}
	return at == end && *month >= 1 && *month <= 12 && *day >= 1 && *day <= 31;
}

}	// namespace detail

/**
 * The seconds since 1970 of a time as xsd:dateTime writes it (fraction of a second dropped, `Z` or `+hh:mm`; no zone is UTC), or of a day, a month or a year alone
 * (xsd:date, gYearMonth, gYear): the first moment of it. @return false if it is none
 */
inline bool
IsoToTime(const std::string& text, int64_t* seconds)
{
	int year, month, day, hour, minute, second;
	if (text.find('T') == std::string::npos) {
		if (!detail::ParseDay(text, &year, &month, &day))
			return false;
		*seconds = detail::DaysFromCivil(year, month, day) * 86400;
		return true;
	}
	int length = 0;
	if (sscanf(text.c_str(), "%d-%d-%dT%d:%d:%d%n", &year, &month, &day, &hour, &minute, &second, &length) != 6 || length <= 0)
		return false;
	if (month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 24 || minute < 0 || minute > 59 || second < 0 || second > 60)
		return false;
	size_t at = static_cast<size_t>(length);
	if (at < text.size() && text[at] == '.') {
		at++;
		while (at < text.size() && text[at] >= '0' && text[at] <= '9')
			at++;
	}
	int64_t offset = 0;
	if (at < text.size()) {
		if (text[at] == 'Z') {
			at++;
		} else if (text[at] == '+' || text[at] == '-') {
			int hours, minutes;
			if (sscanf(text.c_str() + at + 1, "%d:%d", &hours, &minutes) != 2)
				return false;
			offset = (hours * 3600 + minutes * 60) * (text[at] == '-' ? -1 : 1);
			at = text.size();
		}
	}
	if (at < text.size() && text[at] != 'Z')
		return false;
	*seconds = detail::DaysFromCivil(year, month, day) * 86400 + hour * 3600 + minute * 60 + second - offset;
	return true;
}


// ---- the names of the nodes ----

/** the IRI of an entity */
inline std::string
EntityIri(const std::string& id)
{
	return id::ToIri(id);
}

/** the IRI of a relation node */
inline std::string
RelationIri(const std::string& from, const std::string& type, const std::string& to, int index)
{
	std::string shortType = type;
	if (shortType.compare(0, 9, "relation/") == 0)
		shortType = shortType.substr(9);
	std::string iri = kRelationIriPrefix + id::FromIri(from) + ":" + shortType + ":" + id::FromIri(to);
	if (index > 0)
		iri += ":" + std::to_string(index);
	return iri;
}

/** the IRI of a type of file: `entity/x-vnd.sen-labs.entity.book` */
inline std::string
TypeIri(const std::string& mimeType)
{
	return std::string(rdf::ns::kMime) + mimeType;
}

inline bool
IsRelationIri(const std::string& iri)
{
	return iri.compare(0, sizeof(kRelationIriPrefix) - 1, kRelationIriPrefix) == 0;
}


// ---- Dataset -> statements ----

namespace detail {

inline rdf::Term P(const std::string& iri) { return rdf::Iri(iri); }

/** The description of where the data comes from and what it needs: the ontologies and types, `prov:used` by the activity that made it. */
inline void
AddMetadata(std::vector<rdf::Quad>* quads, const Dataset& dataset)
{
	using rdf::MakeQuad;
	const rdf::Term dataNode = P(kDatasetIri);
	const std::string rdfType = pred::kType;
	const std::string xsdDateTime = std::string(rdf::ns::kXsd) + "dateTime";

	if (!dataset.generatedAt.empty()) {
		const rdf::Term activity = P(meta::kActivityIri + dataset.generatedAt);
		quads->push_back(MakeQuad(dataNode, P(rdfType), P(meta::kProv + "Entity")));
		quads->push_back(MakeQuad(dataNode, P(meta::kProv + "generatedAtTime"), rdf::Typed(dataset.generatedAt, xsdDateTime)));
		quads->push_back(MakeQuad(dataNode, P(meta::kProv + "wasGeneratedBy"), activity));
		quads->push_back(MakeQuad(activity, P(rdfType), P(meta::kProv + "Activity")));
		quads->push_back(MakeQuad(activity, P(meta::kProv + "startedAtTime"), rdf::Typed(dataset.generatedAt, xsdDateTime)));
		if (!dataset.software.empty()) {
			quads->push_back(MakeQuad(activity, P(meta::kProv + "wasAssociatedWith"), P(meta::kAgentIri)));
			quads->push_back(MakeQuad(P(meta::kAgentIri), P(rdfType), P(meta::kProv + "SoftwareAgent")));
			quads->push_back(MakeQuad(P(meta::kAgentIri), P(meta::kRdfs + "label"), rdf::Literal(dataset.software)));
		}
		for (const Ontology& ontology : dataset.ontologies)
			quads->push_back(MakeQuad(activity, P(meta::kProv + "used"), P(meta::kOntologyIri + ontology.name)));
	}

	std::vector<const Ontology*> ontologies;
	for (const Ontology& ontology : dataset.ontologies)
		ontologies.push_back(&ontology);
	std::stable_sort(ontologies.begin(), ontologies.end(), [](const Ontology* a, const Ontology* b) { return a->name < b->name; });
	for (const Ontology* ontology : ontologies) {
		const rdf::Term node = P(meta::kOntologyIri + ontology->name);
		quads->push_back(MakeQuad(node, P(rdfType), P(meta::kOwl + "Ontology")));
		quads->push_back(MakeQuad(node, P(meta::kDcterms + "identifier"), rdf::Literal(ontology->name)));
		if (!ontology->version.empty())
			quads->push_back(MakeQuad(node, P(meta::kOwl + "versionInfo"), rdf::Literal(ontology->version)));
		if (!ontology->description.empty())
			quads->push_back(MakeQuad(node, P(meta::kRdfs + "comment"), rdf::Literal(ontology->description)));
		if (!ontology->source.empty())
			quads->push_back(MakeQuad(node, P(meta::kDcterms + "source"), P(ontology->source)));
		if (!ontology->package.empty())
			quads->push_back(MakeQuad(node, P(meta::kPackage), rdf::Literal(ontology->package)));
		std::vector<std::string> dependencies = ontology->dependencies;
		std::sort(dependencies.begin(), dependencies.end());
		for (const std::string& name : dependencies)
			quads->push_back(MakeQuad(node, P(meta::kDcterms + "requires"), P(meta::kOntologyIri + name)));
	}

	std::vector<const TypeInfo*> types;
	for (const TypeInfo& type : dataset.types)
		types.push_back(&type);
	std::stable_sort(types.begin(), types.end(), [](const TypeInfo* a, const TypeInfo* b) { return a->mimeType < b->mimeType; });
	for (const TypeInfo* type : types) {
		const rdf::Term node = P(TypeIri(type->mimeType));
		quads->push_back(MakeQuad(node, P(rdfType), P(type->relation ? std::string(rdf::ns::kRdf) + "Property" : meta::kRdfs + "Class")));
		if (!type->label.empty())
			quads->push_back(MakeQuad(node, P(meta::kRdfs + "label"), rdf::Literal(type->label)));
		if (!type->ontology.empty())
			quads->push_back(MakeQuad(node, P(meta::kRdfs + "isDefinedBy"), P(meta::kOntologyIri + type->ontology)));
	}
}

}	// namespace detail

namespace detail {

inline rdf::Term
Predicate(const std::string& name)
{
	return rdf::Iri(rdf::Expand(name));
}

inline rdf::Term
LiteralOf(const Value& value)
{
	const std::string xsd = rdf::ns::kXsd;
	switch (value.type) {
		case Value::kInteger:	return rdf::Typed(value.text, xsd + "integer");
		case Value::kReal:		return rdf::Typed(value.text, xsd + "double");
		case Value::kBool:		return rdf::Typed(value.text, xsd + "boolean");
		case Value::kTime:		return rdf::Typed(value.text, xsd + "dateTime");
		default:				return rdf::Literal(value.text);
	}
}

/** the statements of the properties of a node; the messages that are properties become nodes below it */
inline void
AddProperties(std::vector<rdf::Quad>* quads, const rdf::Term& node, const std::vector<Property>& properties)
{
	std::map<std::string, int> seen;
	for (const Property& property : properties) {
		if (property.name.empty())
			continue;
		if (property.value.type == Value::kGroup) {
			const int count = seen[property.name]++;
			std::string child = node.value + "/" + rdf::detail::Encode(property.name);
			if (count > 0)
				child += "." + std::to_string(count);
			quads->push_back(rdf::MakeQuad(node, Predicate(property.name), rdf::Iri(child)));
			AddProperties(quads, rdf::Iri(child), property.value.group);
		} else {
			quads->push_back(rdf::MakeQuad(node, Predicate(property.name), LiteralOf(property.value)));
		}
	}
}

/** A message that holds a list of things, each a message of the same name: written as one node for each. */
struct Wrapper {
	const char*	attribute;	///< the attribute of the file
	const char*	entry;		///< the name of each message in it
	const char*	klass;		///< the class of the node of one
};

inline const Wrapper kWrappers[] = {
	{"schema:author", "schema:author", "https://schema.org/Person"},
	{"schema:encoding", "schema:MediaObject", "https://schema.org/MediaObject"},
};

/** the wrapper that the property is, or NULL: its name is that of one, and it holds nothing but the entries */
inline const Wrapper*
WrapperOf(const Property& property)
{
	if (property.value.type != Value::kGroup || property.value.group.empty())
		return nullptr;
	for (const Wrapper& wrapper : kWrappers) {
		if (property.name != wrapper.attribute)
			continue;
		for (const Property& child : property.value.group) {
			if (child.name != wrapper.entry || child.value.type != Value::kGroup)
				return nullptr;
		}
		return &wrapper;
	}
	return nullptr;
}

/** the statements of the attributes of an entity: as AddProperties(), with the lists of things written as a node for each */
inline void
AddAttributes(std::vector<rdf::Quad>* quads, const rdf::Term& node, const std::vector<Property>& attributes)
{
	std::vector<Property> plain;
	for (const Property& attribute : attributes) {
		const Wrapper* wrapper = WrapperOf(attribute);
		if (wrapper == nullptr) {
			plain.push_back(attribute);
			continue;
		}
		int count = 0;
		for (const Property& entry : attribute.value.group) {
			std::string child = node.value + "/" + rdf::detail::Encode(attribute.name);
			if (count > 0)
				child += "." + std::to_string(count);
			count++;
			quads->push_back(rdf::MakeQuad(node, Predicate(attribute.name), rdf::Iri(child)));
			quads->push_back(rdf::MakeQuad(rdf::Iri(child), rdf::Iri(pred::kType), rdf::Iri(wrapper->klass)));
			AddProperties(quads, rdf::Iri(child), entry.value.group);
		}
	}
	AddProperties(quads, node, plain);
}

/** the reverse of AddAttributes(): the nodes of a list of things are put into one message again */
inline void
WrapAttributes(std::vector<Property>* attributes)
{
	for (const Wrapper& wrapper : kWrappers) {
		Property list;
		list.name = wrapper.attribute;
		list.value.type = Value::kGroup;
		std::vector<Property> rest;
		size_t position = 0;
		for (const Property& attribute : *attributes) {
			bool entry = attribute.name == wrapper.attribute && attribute.value.type == Value::kGroup;
			// (a node that holds entries is the message itself, not one of them)
			for (size_t i = 0; entry && i < attribute.value.group.size(); i++)
				entry = !(attribute.value.group[i].name == wrapper.entry && attribute.value.group[i].value.type == Value::kGroup);
			if (!entry) {
				rest.push_back(attribute);
				continue;
			}
			if (list.value.group.empty())
				position = rest.size();
			Property one = attribute;
			one.name = wrapper.entry;
			list.value.group.push_back(one);
		}
		if (list.value.group.empty())
			continue;
		rest.insert(rest.begin() + position, list);
		attributes->swap(rest);
	}
}

inline void
CollectSources(const std::vector<Property>& properties, std::set<const sources::Source*>* found)
{
	for (const Property& property : properties) {
		if (property.value.type == Value::kGroup) {
			CollectSources(property.value.group, found);
			continue;
		}
		for (const sources::Source* source : sources::Match(property.name, property.value.text))
			found->insert(source);
	}
}

/** in the order of the table of sources */
inline std::vector<const sources::Source*>
Ordered(const std::set<const sources::Source*>& found)
{
	std::vector<const sources::Source*> ordered;
	for (const sources::Source& source : sources::All()) {
		if (found.count(&source) != 0)
			ordered.push_back(&source);
	}
	return ordered;
}

}	// namespace detail

/** the sources that the attributes of an entity refer to */
inline std::vector<const sources::Source*>
SourcesOf(const std::vector<Property>& properties)
{
	std::set<const sources::Source*> found;
	detail::CollectSources(properties, &found);
	return detail::Ordered(found);
}

/** The statements of the dataset, in a fixed order (entities by id, relations by node), so that the same dataset is always the same text. */
inline std::vector<rdf::Quad>
ToQuads(const Dataset& dataset)
{
	std::vector<rdf::Quad> quads;
	if (!dataset.title.empty())
		quads.push_back(rdf::MakeQuad(rdf::Iri(kDatasetIri), rdf::Iri(kTitleIri), rdf::Literal(dataset.title)));
	if (!dataset.creator.empty())
		quads.push_back(rdf::MakeQuad(rdf::Iri(kDatasetIri), rdf::Iri(meta::kDcterms + "creator"), rdf::Literal(dataset.creator)));
	if (!dataset.license.empty())
		quads.push_back(rdf::MakeQuad(rdf::Iri(kDatasetIri), rdf::Iri(meta::kDcterms + "license"), rdf::Iri(dataset.license)));
	if (!dataset.rights.empty())
		quads.push_back(rdf::MakeQuad(rdf::Iri(kDatasetIri), rdf::Iri(meta::kDcterms + "rights"), rdf::Literal(dataset.rights)));
	detail::AddMetadata(&quads, dataset);
	std::set<const sources::Source*> used;

	std::vector<const Entity*> entities;
	for (const Entity& entity : dataset.entities)
		entities.push_back(&entity);
	std::stable_sort(entities.begin(), entities.end(), [](const Entity* a, const Entity* b) { return a->id < b->id; });
	for (const Entity* entity : entities) {
		const rdf::Term node = rdf::Iri(EntityIri(entity->id));
		const std::string& type = entity->semanticType.empty() ? entity->mimeType : entity->semanticType;
		if (!type.empty())
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kType), rdf::Iri(TypeIri(type))));
		if (!entity->mimeType.empty())
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kMimeType), rdf::Literal(entity->mimeType)));
		if (!entity->semanticType.empty())
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kSemanticType), rdf::Literal(entity->semanticType)));
		if (!entity->fileName.empty())
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kFileName), rdf::Literal(entity->fileName)));
		detail::AddAttributes(&quads, node, entity->attributes);
		for (const sources::Source* source : SourcesOf(entity->attributes)) {
			used.insert(source);
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(meta::kDerivedFrom), rdf::Iri(source->iri)));
		}
		if (!entity->content.empty()) {
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kContent), rdf::Iri(entity->content)));
			if (entity->contentSize >= 0)
				quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kContentSize), rdf::Typed(std::to_string(entity->contentSize), std::string(rdf::ns::kXsd) + "integer")));
		}
	}

	std::vector<const Relation*> relations;
	for (const Relation& relation : dataset.relations)
		relations.push_back(&relation);
	std::stable_sort(relations.begin(), relations.end(), [](const Relation* a, const Relation* b) {
		return RelationIri(a->from, a->type, a->to, a->index) < RelationIri(b->from, b->type, b->to, b->index);
	});
	for (const Relation* relation : relations) {
		const rdf::Term node = rdf::Iri(RelationIri(relation->from, relation->type, relation->to, relation->index));
		const rdf::Term source = rdf::Iri(EntityIri(relation->from)), target = rdf::Iri(EntityIri(relation->to));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kType), rdf::Iri(pred::kRelation)));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kRelationType), rdf::Literal(relation->type)));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kSource), source));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kTarget), target));
		detail::AddProperties(&quads, node, relation->properties);
		for (const sources::Source* from : SourcesOf(relation->properties))
			used.insert(from);
		if (!relation->predicate.empty())
			quads.push_back(rdf::MakeQuad(source, rdf::Iri(relation->predicate), target));
	}

	// the sources, each once: the dataset is derived from them
	for (const sources::Source* source : detail::Ordered(used)) {
		const rdf::Term node = rdf::Iri(source->iri);
		quads.push_back(rdf::MakeQuad(rdf::Iri(kDatasetIri), rdf::Iri(meta::kDerivedFrom), node));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(pred::kType), rdf::Iri(meta::kProv + "Entity")));
		quads.push_back(rdf::MakeQuad(node, rdf::Iri(kTitleIri), rdf::Literal(source->title)));
		if (source->license[0] != '\0')
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(meta::kDcterms + "license"), rdf::Iri(source->license)));
		if (source->terms[0] != '\0')
			quads.push_back(rdf::MakeQuad(node, rdf::Iri(meta::kDcterms + "rights"), rdf::Literal(source->terms)));
	}
	return quads;
}


// ---- statements -> Dataset ----

namespace detail {

inline bool
EndsWith(const std::string& text, const std::string& end)
{
	return text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0;
}

inline Value
ValueOf(const rdf::Term& literal)
{
	Value value;
	value.text = literal.value;
	const std::string& type = literal.datatype;
	const std::string xsd = rdf::ns::kXsd;
	if (type.compare(0, xsd.size(), xsd) != 0)
		return value;
	const std::string local = type.substr(xsd.size());
	if (local == "integer" || local == "int" || local == "long" || local == "short" || local == "byte" || local == "nonNegativeInteger" || local == "positiveInteger"
			|| local == "negativeInteger" || local == "nonPositiveInteger" || local == "unsignedInt" || local == "unsignedLong" || local == "unsignedShort"
			|| local == "unsignedByte")
		value.type = Value::kInteger;
	else if (local == "double" || local == "float" || local == "decimal")
		value.type = Value::kReal;
	else if (local == "boolean")
		value.type = Value::kBool;
	else if (local == "dateTime")
		value.type = Value::kTime;
	else if (local == "date" || local == "gYearMonth" || local == "gYear") {
		// a day, a month or a year alone is the first moment of it
		int64_t seconds;
		if (IsoToTime(literal.value, &seconds)) {
			value.type = Value::kTime;
			value.text = TimeToIso(seconds);
		}
	}
	return value;
}


/** a statement of the description of the data (the origin, an ontology, a type): taken into the dataset; false for any other subject */
inline bool
ReadMetadata(const std::string& iri, const std::vector<const rdf::Quad*>& statements, Dataset* dataset)
{
	auto literal = [&](const std::string& predicate) {
		for (const rdf::Quad* quad : statements) {
			if (quad->predicate.value == predicate && quad->object.kind == rdf::Kind::kLiteral)
				return quad->object.value;
		}
		return std::string();
	};
	auto objectName = [](const std::string& value, const std::string& prefix) {
		return value.compare(0, prefix.size(), prefix) == 0 ? value.substr(prefix.size()) : std::string();
	};
	auto hasType = [&](const std::string& type) {
		for (const rdf::Quad* quad : statements) {
			if (quad->predicate.value == pred::kType && quad->object.kind == rdf::Kind::kIri && quad->object.value == type)
				return true;
		}
		return false;
	};

	if (iri == kDatasetIri) {
		dataset->title = literal(kTitleIri);
		dataset->creator = literal(meta::kDcterms + "creator");
		dataset->rights = literal(meta::kDcterms + "rights");
		for (const rdf::Quad* quad : statements) {
			if (quad->predicate.value == meta::kDcterms + "license")
				dataset->license = quad->object.value;
		}
		dataset->generatedAt = literal(meta::kProv + "generatedAtTime");
		return true;
	}
	if (iri == meta::kAgentIri) {
		dataset->software = literal(meta::kRdfs + "label");
		return true;
	}
	if (iri.compare(0, meta::kActivityIri.size(), meta::kActivityIri) == 0)
		return true;
	if (iri.compare(0, meta::kOntologyIri.size(), meta::kOntologyIri) == 0) {
		Ontology ontology;
		ontology.name = iri.substr(meta::kOntologyIri.size());
		ontology.version = literal(meta::kOwl + "versionInfo");
		ontology.description = literal(meta::kRdfs + "comment");
		ontology.package = literal(meta::kPackage);
		for (const rdf::Quad* quad : statements) {
			if (quad->object.kind != rdf::Kind::kIri)
				continue;
			if (quad->predicate.value == meta::kDcterms + "source")
				ontology.source = quad->object.value;
			else if (quad->predicate.value == meta::kDcterms + "requires")
				ontology.dependencies.push_back(objectName(quad->object.value, meta::kOntologyIri));
		}
		if (!ontology.name.empty())
			dataset->ontologies.push_back(ontology);
		return true;
	}
	if (iri.compare(0, sizeof(rdf::ns::kMime) - 1, rdf::ns::kMime) == 0) {
		TypeInfo type;
		type.mimeType = iri.substr(sizeof(rdf::ns::kMime) - 1);
		type.relation = hasType(std::string(rdf::ns::kRdf) + "Property");
		type.label = literal(meta::kRdfs + "label");
		for (const rdf::Quad* quad : statements) {
			if (quad->predicate.value == meta::kRdfs + "isDefinedBy" && quad->object.kind == rdf::Kind::kIri)
				type.ontology = objectName(quad->object.value, meta::kOntologyIri);
		}
		if (!type.mimeType.empty())
			dataset->types.push_back(type);
		return true;
	}
	return false;
}

struct Reader {
	std::map<std::pair<int, std::string>, std::vector<const rdf::Quad*>>	bySubject;
	std::set<const rdf::Quad*>												used;
	Dataset*																dataset;

	static std::pair<int, std::string> Key(const rdf::Term& term) { return {static_cast<int>(term.kind), term.value}; }

	const std::vector<const rdf::Quad*>* Describe(const std::string& iri) const
	{
		auto found = bySubject.find(Key(rdf::Iri(iri)));
		return found == bySubject.end() ? nullptr : &found->second;
	}

	static std::string LiteralValue(const std::vector<const rdf::Quad*>& quads, const std::string& predicate)
	{
		for (const rdf::Quad* quad : quads) {
			if (quad->predicate.value == predicate && quad->object.kind == rdf::Kind::kLiteral)
				return quad->object.value;
		}
		return std::string();
	}

	/** the properties of a node: the literals, and the nodes below it (`<node>/<name>[.n]`) as messages */
	void ReadProperties(const std::string& node, const std::vector<const rdf::Quad*>& quads, std::vector<Property>* out, const std::set<std::string>& skip, int depth)
	{
		struct Found { std::string name; Value value; long order; };
		std::vector<Found> found;
		long order = 0;
		for (const rdf::Quad* quad : quads) {
			const std::string& predicate = quad->predicate.value;
			// (what the node says about itself is only at its top: below it a message may have a field `rdf:type`, as the selector of an annotation has)
			if (depth == 0 && (skip.count(predicate) != 0 || predicate == pred::kType)) {
				used.insert(quad);
				continue;
			}
			// (where it comes from is found again from the attributes when it is written)
			if (depth == 0 && predicate == meta::kDerivedFrom && quad->object.kind == rdf::Kind::kIri && sources::ByIri(quad->object.value) != nullptr) {
				used.insert(quad);
				continue;
			}
			const std::string name = rdf::Compact(predicate);
			if (name.empty())
				continue;	// (a predicate that no attribute has)
			if (quad->object.kind == rdf::Kind::kLiteral) {
				found.push_back({name, ValueOf(quad->object), order++});
				used.insert(quad);
			} else if (quad->object.kind == rdf::Kind::kIri && depth < 8) {
				// a message of the node: its IRI is <node>/<name>[.n]
				const std::string prefix = node + "/" + rdf::detail::Encode(name);
				const std::string& child = quad->object.value;
				if (child.compare(0, prefix.size(), prefix) != 0) {
					// an IRI that is no node of the data is a value (a link: `schema:sameAs <https://...>`)
					if (predicate != pred::kType && child.compare(0, 8, "urn:sen:") != 0 && Describe(child) == nullptr) {
						Value value;
						value.text = child;
						found.push_back({name, value, order++});
						used.insert(quad);
					}
					continue;
				}
				long index = 0;
				if (child.size() > prefix.size()) {
					char* end = nullptr;
					if (child[prefix.size()] != '.')
						continue;
					index = strtol(child.c_str() + prefix.size() + 1, &end, 10);
					if (end == nullptr || *end != '\0')
						continue;
				}
				Found message;
				message.name = name;
				message.value.type = Value::kGroup;
				message.order = index * 1000 + order++ % 1000;
				const std::vector<const rdf::Quad*>* childQuads = Describe(child);
				if (childQuads != nullptr)
					ReadProperties(child, *childQuads, &message.value.group, skip, depth + 1);
				found.push_back(message);
				used.insert(quad);
			}
		}
		// the same name keeps the order of the numbers, the names are sorted: the same statements are always the same dataset
		std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
			return a.name != b.name ? a.name < b.name : a.order < b.order;
		});
		for (const Found& item : found) {
			Property property;
			property.name = item.name;
			property.value = item.value;
			out->push_back(property);
		}
	}
};

}	// namespace detail

/**
 * The dataset in statements: the entities (what has `sen:mimeType` or `sen:semanticType`) and the relations (what has `sen:relationType`). The statements that
 * are neither (the direct statement of a relation, `rdf:type`) are taken for what they are written for; the rest is counted in `ignored` and the first of them
 * named in `notes`.
 */
inline Dataset
FromQuads(const std::vector<rdf::Quad>& quads)
{
	Dataset dataset;
	detail::Reader reader;
	reader.dataset = &dataset;
	for (const rdf::Quad& quad : quads)
		reader.bySubject[detail::Reader::Key(quad.subject)].push_back(&quad);

	const std::set<std::string> entitySpecial = {pred::kMimeType, pred::kSemanticType, pred::kFileName, pred::kContent, pred::kContentSize};
	const std::set<std::string> relationSpecial = {pred::kRelationType, pred::kSource, pred::kTarget};

	for (const auto& subject : reader.bySubject) {
		if (subject.first.first != static_cast<int>(rdf::Kind::kIri))
			continue;
		const std::string& iri = subject.first.second;
		const std::vector<const rdf::Quad*>& statements = subject.second;
		if (detail::ReadMetadata(iri, statements, &dataset)) {
			for (const rdf::Quad* quad : statements)
				reader.used.insert(quad);
			continue;
		}
		if (sources::ByIri(iri) != nullptr) {
			for (const rdf::Quad* quad : statements)
				reader.used.insert(quad);
			continue;
		}
		if (IsRelationIri(iri)) {
			const std::string type = detail::Reader::LiteralValue(statements, pred::kRelationType);
			if (type.empty())
				continue;
			Relation relation;
			relation.type = type;
			for (const rdf::Quad* quad : statements) {
				if (quad->object.kind != rdf::Kind::kIri)
					continue;
				if (quad->predicate.value == pred::kSource)
					relation.from = id::FromIri(quad->object.value);
				else if (quad->predicate.value == pred::kTarget)
					relation.to = id::FromIri(quad->object.value);
			}
			if (relation.from.empty() || relation.to.empty())
				continue;
			// the number at the end of the name of the node: `...:TARGET:1`
			const std::string base = RelationIri(relation.from, relation.type, relation.to, 0);
			if (iri.size() > base.size() && iri.compare(0, base.size() + 1, base + ":") == 0)
				relation.index = atoi(iri.c_str() + base.size() + 1);
			reader.ReadProperties(iri, statements, &relation.properties, relationSpecial, 0);
			// the direct statement of the relation, <source> <predicate> <target>, says nothing that the node does not (the predicate of the type is the ontology's)
			for (const rdf::Quad* quad : reader.bySubject[detail::Reader::Key(rdf::Iri(EntityIri(relation.from)))]) {
				if (quad->object.kind == rdf::Kind::kIri && id::FromIri(quad->object.value) == relation.to)
					reader.used.insert(quad);
			}
			dataset.relations.push_back(relation);
			continue;
		}

		const std::string mimeType = detail::Reader::LiteralValue(statements, pred::kMimeType);
		const std::string semanticType = detail::Reader::LiteralValue(statements, pred::kSemanticType);
		if (mimeType.empty() && semanticType.empty())
			continue;
		Entity entity;
		entity.id = id::FromIri(iri);
		entity.mimeType = mimeType;
		entity.semanticType = semanticType;
		entity.fileName = detail::Reader::LiteralValue(statements, pred::kFileName);
		for (const rdf::Quad* quad : statements) {
			if (quad->predicate.value == pred::kContent && quad->object.kind == rdf::Kind::kIri)
				entity.content = quad->object.value;
			else if (quad->predicate.value == pred::kContentSize && quad->object.kind == rdf::Kind::kLiteral)
				entity.contentSize = atoll(quad->object.value.c_str());
		}
		reader.ReadProperties(iri, statements, &entity.attributes, entitySpecial, 0);
		detail::WrapAttributes(&entity.attributes);
		dataset.entities.push_back(entity);
	}

	// what is left: the direct statements of relations (the ones above are used) and the rest, which a reader of SEN does not know
	for (const rdf::Quad& quad : quads) {
		if (reader.used.count(&quad) != 0)
			continue;
		if (quad.predicate.value == pred::kType && (quad.object.kind == rdf::Kind::kIri))
			continue;
		dataset.ignored++;
		if (dataset.notes.size() < 5)
			dataset.notes.push_back(rdf::WriteNQuad(quad));
	}
	return dataset;
}

}	// namespace exchange
}	// namespace sen
