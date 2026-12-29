/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

/**
 * @file SenImportMap.h
 * @brief Linked data that another program wrote, turned into the statements of SEN before they are read (plain C++, no Haiku API, tests/SenImportMapTest.cpp).
 *
 * "Be tolerant in what you receive": what SEN writes stays as it is (an object of SEN has a `sen:fileName`, a relation of SEN is named `urn:sen:rel:...`); the rest is
 * understood where the meaning is clear.
 *
 *  - An object is taken for what its class says (`schema:Person`, `schema:ScholarlyArticle`, `skos:Concept`, ...), with a name for its file and the attributes of SEN
 *    for those that other vocabularies call differently (`schema:name`, `schema:datePublished`).
 *  - Nodes that only hold parts of an object (`schema:PostalAddress`, `schema:GeoCoordinates`, `schema:Periodical`) become attributes of it.
 *  - A node that describes a relation (`cito:Citation`, `schema:OrganizationRole`, a `schema:Role` with two ends) and a direct link between two objects
 *    (`schema:author`, `schema:affiliation`, ...) become relations; the same relation said twice is one.
 *  - An identifier that is no SEN:ID gets one that is made from it, so that importing again finds the same object; the old one is kept in `schema:sameAs`.
 */

#include "SenExchange.h"

#include <ctype.h>

namespace sen {
namespace exchange {

/** What the mapping did, to be told to the user. */
struct ImportReport {
	size_t						adapted = 0;	///< objects of another program that were taken as objects of SEN
	size_t						relations = 0;	///< relations made of their nodes and links
	std::vector<std::string>	unknownTypes;	///< classes that SEN has no type for, each once
	std::vector<std::string>	notes;			///< what could not be taken over
};

namespace importmap {

inline const char kRdfsIri[] = "http://www.w3.org/2000/01/rdf-schema#";
inline const char kCitoIri[] = "http://purl.org/spar/cito/";

/** the classes of other vocabularies and the type of SEN that each is, the most specific first */
struct ClassType {
	const char*	klass;
	const char*	type;
};

inline const std::vector<ClassType>&
ClassTypes()
{
	static const std::vector<ClassType> types = {
		{"https://schema.org/ScholarlyArticle", "entity/x-vnd.sen-labs.entity.reference"},
		{"http://purl.org/spar/fabio/ResearchPaper", "entity/x-vnd.sen-labs.entity.reference"},
		{"http://purl.org/spar/fabio/JournalArticle", "entity/x-vnd.sen-labs.entity.reference"},
		{"http://purl.org/ontology/bibo/AcademicArticle", "entity/x-vnd.sen-labs.entity.reference"},
		{"http://purl.org/spar/fabio/Work", "entity/x-vnd.sen-labs.entity.reference"},
		{"https://schema.org/Book", "entity/x-vnd.sen-labs.entity.book"},
		{"http://purl.org/ontology/bibo/Book", "entity/x-vnd.sen-labs.entity.book"},
		{"http://purl.org/spar/fabio/Book", "entity/x-vnd.sen-labs.entity.book"},
		{"https://schema.org/Movie", "entity/x-vnd.sen-labs.entity.movie"},
		{"https://schema.org/ResearchOrganization", "entity/x-vnd.sen-labs.entity.institution"},
		{"https://schema.org/CollegeOrUniversity", "entity/x-vnd.sen-labs.entity.institution"},
		{"https://schema.org/EducationalOrganization", "entity/x-vnd.sen-labs.entity.institution"},
		{"https://schema.org/Person", "entity/x-vnd.sen-labs.entity.person"},
		{"http://xmlns.com/foaf/0.1/Person", "entity/x-vnd.sen-labs.entity.person"},
		{"https://schema.org/Organization", "entity/x-vnd.sen-labs.entity.organization"},
		{"http://xmlns.com/foaf/0.1/Organization", "entity/x-vnd.sen-labs.entity.organization"},
		{"https://schema.org/Place", "entity/x-vnd.sen-labs.entity.place"},
		{"http://purl.org/dc/terms/Location", "entity/x-vnd.sen-labs.entity.location"},
		{"https://schema.org/Event", "entity/x-vnd.sen-labs.entity.event"},
		{"https://schema.org/DefinedTerm", "classification/x-vnd.sen-labs.entity.topic"},
		{"http://www.w3.org/2004/02/skos/core#Concept", "classification/x-vnd.sen-labs.entity.topic"},
		{"http://xmlns.com/foaf/0.1/OnlineAccount", "entity/x-vnd.sen-labs.entity.account"},
		{"https://schema.org/Article", "entity/x-vnd.sen-labs.entity.reference"},
	};
	return types;
}

/** names that are used for a type of SEN but are none */
inline std::string
TypeAlias(const std::string& type)
{
	if (type == "entity/x-vnd.sen-labs.entity.research-institution")
		return "entity/x-vnd.sen-labs.entity.institution";
	if (type == "entity/x-vnd.sen-labs.entity.scientific-paper" || type == "entity/x-vnd.sen-labs.entity.paper")
		return "entity/x-vnd.sen-labs.entity.reference";
	return type;
}

/** the types of objects of the ontologies of SEN */
inline bool
IsKnownType(const std::string& type)
{
	static const char* kEntities[] = {"account", "book", "calendar", "document.outline-item", "event", "institution", "journal-entry", "location", "movie", "movie.medium",
		"music-composition", "object", "organization", "person", "place", "play", "radio-play", "reference", "theater-event", "theatrical-production", "video-game"};
	static const char* kClassifications[] = {"collection", "concept", "context", "label", "topic"};
	for (const char* name : kEntities) {
		if (type == std::string("entity/x-vnd.sen-labs.entity.") + name)
			return true;
	}
	for (const char* name : kClassifications) {
		if (type == std::string("classification/x-vnd.sen-labs.entity.") + name)
			return true;
	}
	return false;
}

/** `entity/x-vnd.sen-labs.entity.person` is `person` */
inline std::string
ShortType(const std::string& type)
{
	const size_t at = type.rfind(".entity.");
	return at == std::string::npos ? type : type.substr(at + 8);
}

/** a relation type of SEN for the name that another program gives it (`relation/...located-at`, `located_at`), empty if there is none */
inline std::string
RelationType(const std::string& name)
{
	std::string key = name;
	static const char kPrefix[] = "relation/x-vnd.sen-labs.relation.";
	if (key.compare(0, sizeof(kPrefix) - 1, kPrefix) == 0)
		key = key.substr(sizeof(kPrefix) - 1);
	for (char& c : key)
		c = c == '_' ? '-' : static_cast<char>(tolower(static_cast<unsigned char>(c)));
	static const char* kKnown[] = {"adaptation", "association", "authorship", "citation", "contains", "contribution", "example-of-work", "institution.part-of",
		"institution.research-focus", "person.affiliation", "person.employment", "person.membership", "reference", "retraction", "source-institution",
		"spatial.located-near", "spatial.nearby", "spatial.within", "supersedes", "updates", "event.location", "event.attendee"};
	static const struct { const char* from; const char* to; } kSynonyms[] = {
		{"affiliation", "person.affiliation"}, {"affiliated-with", "person.affiliation"}, {"employment", "person.employment"}, {"works-for", "person.employment"},
		{"membership", "person.membership"}, {"member-of", "person.membership"}, {"located-at", "spatial.located-near"}, {"located-in", "spatial.located-near"},
		{"located-near", "spatial.located-near"}, {"location", "spatial.located-near"}, {"produced-by", "source-institution"}, {"published-by", "source-institution"},
		{"source-organization", "source-institution"}, {"researches", "institution.research-focus"}, {"research-focus", "institution.research-focus"},
		{"knows-about", "institution.research-focus"}, {"authored-by", "authorship"}, {"author", "authorship"}, {"cites", "citation"}, {"about", "association"},
		{"subject", "association"}, {"part-of", "institution.part-of"}, {"based-on", "adaptation"}, {"within", "spatial.within"},
	};
	for (const auto& synonym : kSynonyms) {
		if (key == synonym.from) {
			key = synonym.to;
			break;
		}
	}
	for (const char* known : kKnown) {
		if (key == known)
			return kPrefix + key;
	}
	return std::string();
}

/** an identifier of SEN that is made from a text: the same text gives the same one, so that a second import finds what the first made */
inline std::string
IdFor(const std::string& text)
{
	uint64_t hash = 1469598103934665603ULL;
	for (unsigned char c : text)
		hash = (hash ^ c) * 1099511628211ULL;
	// (the time in it is in the first two years of the ids, the rest is the hash)
	const uint64_t time = id::kEpochMs + ((hash >> 22) & ((1ULL << 36) - 1));
	char buffer[id::kLength];
	id::Encode(id::Compose(time, hash >> 12, hash), buffer);
	return buffer;
}

/** a name for a file: no slash or colon, no blanks at the ends, not too long (cut between characters) */
inline std::string
FileName(const std::string& text)
{
	std::string name;
	for (size_t i = 0; i < text.size(); i++) {
		const char c = text[i];
		if (c == ':' && i + 1 < text.size() && text[i + 1] == ' ')
			name += i > 0 && text[i - 1] == ' ' ? "-" : " -";	// (`Title: subtitle`, `Titre : sous-titre`)
		else
			name += (c == '/' || c == ':') ? '-' : (static_cast<unsigned char>(c) < 0x20 ? ' ' : c);
	}
	const size_t start = name.find_first_not_of(' ');
	if (start == std::string::npos)
		return std::string();
	name = name.substr(start, name.find_last_not_of(' ') - start + 1);
	if (name.size() > 200) {
		size_t end = 200;
		while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xC0) == 0x80)
			end--;
		name.resize(end);
	}
	return name;
}


class Adapter {
public:
	Adapter(const std::vector<rdf::Quad>& quads, ImportReport* report)
		: fReport(report)
	{
		fQuads = quads;
		for (rdf::Quad& quad : fQuads) {
			quad.predicate.value = rdf::Canonical(quad.predicate.value);
			if (quad.predicate.value == pred::kType && quad.object.kind == rdf::Kind::kIri)
				quad.object.value = rdf::Canonical(quad.object.value);
		}
		fGone.assign(fQuads.size(), false);
		for (size_t i = 0; i < fQuads.size(); i++) {
			const std::pair<int, std::string> key = Key(fQuads[i].subject);
			if (fNodes.find(key) == fNodes.end())
				fOrder.push_back(key);
			fNodes[key].push_back(i);
		}
	}

	std::vector<rdf::Quad> Run()
	{
		Classify();
		Objects();
		Relations();
		Links();
		Creators();

		std::vector<rdf::Quad> out;
		for (size_t i = 0; i < fQuads.size(); i++) {
			if (fGone[i])
				continue;
			rdf::Quad quad = fQuads[i];
			Rename(&quad.subject);
			Rename(&quad.object);
			out.push_back(quad);
		}
		for (rdf::Quad quad : fAdded) {
			Rename(&quad.subject);
			Rename(&quad.object);
			out.push_back(quad);
		}
		return out;
	}

private:
	typedef std::pair<int, std::string> NodeKey;

	struct Object {
		std::string	type;		///< the type of SEN
		bool		foreign;	///< made by another program: its attributes are mapped
	};

	static NodeKey Key(const rdf::Term& term) { return {static_cast<int>(term.kind), term.value}; }

	/** the new name of a node, if it got one */
	void Rename(rdf::Term* term) const
	{
		if (term->kind == rdf::Kind::kLiteral)
			return;
		auto found = fNames.find(Key(*term));
		if (found != fNames.end()) {
			term->kind = rdf::Kind::kIri;
			term->value = found->second;
		}
	}

	std::string Literal(const NodeKey& node, const std::string& predicate) const
	{
		auto found = fNodes.find(node);
		if (found == fNodes.end())
			return std::string();
		for (size_t i : found->second) {
			if (!fGone[i] && fQuads[i].predicate.value == predicate && fQuads[i].object.kind == rdf::Kind::kLiteral)
				return fQuads[i].object.value;
		}
		return std::string();
	}

	bool Has(const NodeKey& node, const std::string& predicate) const
	{
		auto found = fNodes.find(node);
		if (found != fNodes.end()) {
			for (size_t i : found->second) {
				if (!fGone[i] && fQuads[i].predicate.value == predicate)
					return true;
			}
		}
		return !Added(node.second, {predicate}).empty();
	}

	/** what was added to a node with one of these predicates, the first of the predicates that it has: the value of the statement, or empty */
	std::string Added(const std::string& subject, const std::vector<std::string>& predicates) const
	{
		auto found = fAddedBySubject.find(subject);
		if (found == fAddedBySubject.end())
			return std::string();
		for (const std::string& predicate : predicates) {
			for (size_t i : found->second) {
				if (fAdded[i].predicate.value == predicate && !fAdded[i].object.value.empty())
					return fAdded[i].object.value;
			}
		}
		return std::string();
	}

	bool HasClass(const NodeKey& node, const std::string& klass) const
	{
		auto found = fNodes.find(node);
		if (found == fNodes.end())
			return false;
		for (size_t i : found->second) {
			if (fQuads[i].predicate.value == pred::kType && fQuads[i].object.value == klass)
				return true;
		}
		return false;
	}

	void Add(const rdf::Term& subject, const std::string& predicate, const rdf::Term& object)
	{
		fAddedBySubject[subject.value].push_back(fAdded.size());
		fAdded.push_back(rdf::MakeQuad(subject, rdf::Iri(predicate), object));
	}

	static rdf::Term TermOf(const NodeKey& node)
	{
		rdf::Term term;
		term.kind = static_cast<rdf::Kind>(node.first);
		term.value = node.second;
		return term;
	}

	bool IsMetadata(const std::string& iri) const
	{
		return iri == kDatasetIri || iri == meta::kAgentIri || iri.compare(0, meta::kActivityIri.size(), meta::kActivityIri) == 0
			|| iri.compare(0, meta::kOntologyIri.size(), meta::kOntologyIri) == 0 || iri.compare(0, sizeof(rdf::ns::kMime) - 1, rdf::ns::kMime) == 0
			|| sources::ByIri(iri) != nullptr;
	}

	static bool IsWrapperClass(const std::string& klass)
	{
		return klass == "https://schema.org/PostalAddress" || klass == "https://schema.org/GeoCoordinates" || klass == "https://schema.org/Periodical";
	}

	bool IsRelationNode(const NodeKey& node) const
	{
		if (!Literal(node, pred::kRelationType).empty() || Literal(node, pred::kMimeType).compare(0, 9, "relation/") == 0)
			return true;
		if (HasClass(node, pred::kRelation) || HasClass(node, std::string(kCitoIri) + "Citation") || HasClass(node, "https://schema.org/OrganizationRole"))
			return true;
		return HasClass(node, "https://schema.org/Role") && !End(node, true).value.empty() && !End(node, false).value.empty();
	}

	/** the source (or the target) of a relation node */
	rdf::Term End(const NodeKey& node, bool source) const
	{
		const std::string own = source ? pred::kSource : pred::kTarget;
		const std::string cito = std::string(kCitoIri) + (source ? "hasCitingEntity" : "hasCitedEntity");
		auto found = fNodes.find(node);
		if (found != fNodes.end()) {
			for (const std::string& predicate : {own, cito}) {
				for (size_t i : found->second) {
					if (fQuads[i].predicate.value == predicate)
						return fQuads[i].object;
				}
			}
		}
		return rdf::Term();
	}

	std::string ClassType(const NodeKey& node) const
	{
		for (const importmap::ClassType& entry : ClassTypes()) {
			if (HasClass(node, entry.klass))
				return entry.type;
		}
		return std::string();
	}

	/** which nodes are objects of SEN, which describe relations; an identifier for each object */
	void Classify()
	{
		for (const NodeKey& node : fOrder) {
			const std::string& name = node.second;
			const bool iri = node.first == static_cast<int>(rdf::Kind::kIri);
			// (the description of the data, and the nodes below a node of SEN: `urn:sen:ID/schema:author`)
			if (iri && (IsMetadata(name) || (name.compare(0, 8, "urn:sen:") == 0 && name.find('/') != std::string::npos)))
				continue;
			const std::string mimeType = Literal(node, pred::kMimeType);
			const std::string semanticType = Literal(node, pred::kSemanticType);
			const bool own = iri && Has(node, pred::kFileName) && (!mimeType.empty() || !semanticType.empty());
			if (!own && iri && (IsRelationIri(name) && !Literal(node, pred::kRelationType).empty()))
				continue;	// (a relation as SEN writes it)
			if (!own && IsRelationNode(node)) {
				fRelationNodes.push_back(node);
				continue;
			}
			if (!iri)
				continue;

			Object object;
			object.foreign = !own;
			if (own) {
				object.type = semanticType.empty() ? mimeType : semanticType;
			} else {
				const std::string declared = TypeAlias(semanticType.empty() ? mimeType : semanticType);
				const std::string byClass = ClassType(node);
				if (IsKnownType(declared) || (byClass.empty() && !declared.empty()))
					object.type = declared;
				else
					object.type = byClass;
			}
			if (object.type.empty()) {
				NoteUnknown(node);
				continue;
			}
			fObjects[node] = object;

			std::string identifier = id::FromIri(name);
			if (!id::IsValid(identifier.c_str())) {
				identifier = IdFor(name);
				fNames[node] = EntityIri(identifier);
				// (a link or another name of the object is worth keeping; a made up `urn:sen:` is not)
				if (name.compare(0, 8, "urn:sen:") != 0 && Literal(node, "https://schema.org/sameAs") != name)
					Add(TermOf(node), "https://schema.org/sameAs", rdf::Literal(name));
			} else if (name != EntityIri(identifier))
				fNames[node] = EntityIri(identifier);
			fIds[node] = identifier;
		}
	}

	void NoteUnknown(const NodeKey& node)
	{
		for (size_t i : fNodes[node]) {
			const rdf::Quad& quad = fQuads[i];
			if (quad.predicate.value != pred::kType || quad.object.kind != rdf::Kind::kIri || IsWrapperClass(quad.object.value)
					|| quad.object.value == "https://schema.org/Role")
				continue;
			std::string name = rdf::Compact(quad.object.value);
			if (name.empty())
				name = quad.object.value;
			if (std::find(fReport->unknownTypes.begin(), fReport->unknownTypes.end(), name) == fReport->unknownTypes.end())
				fReport->unknownTypes.push_back(name);
		}
	}

	/** the name of the attribute of SEN for a predicate of another vocabulary, for an object of this type; empty: it stays as it is */
	static std::string Synonym(const std::string& predicate, const std::string& type)
	{
		const std::string shortType = ShortType(type);
		const bool agent = shortType == "person" || shortType == "organization" || shortType == "institution" || shortType == "account";
		const std::string schema = "https://schema.org/", dc = "http://purl.org/dc/elements/1.1/", foaf = "http://xmlns.com/foaf/0.1/";
		if (predicate == schema + "name" || predicate == std::string(kRdfsIri) + "label" || predicate == schema + "headline")
			return agent ? foaf + "name" : dc + "title";
		if (predicate == schema + "description" || predicate == std::string(kRdfsIri) + "comment")
			return dc + "description";
		if (predicate == schema + "url" && agent)
			return foaf + "homepage";
		if (predicate == schema + "datePublished")
			return dc + "date";
		if (predicate == schema + "inLanguage")
			return dc + "language";
		if (predicate == schema + "givenName")
			return foaf + "givenName";
		if (predicate == schema + "familyName")
			return foaf + "familyName";
		if (predicate == "http://purl.org/dc/terms/identifier")
			return dc + "identifier";
		if (predicate == std::string(rdf::ns::kSen) + "citedByCount")
			return std::string(rdf::ns::kSen) + "citationCount";
		if (predicate == schema + "author")
			return dc + "creator";
		return std::string();
	}

	static bool IsDateName(const std::string& predicate)
	{
		return predicate == "https://schema.org/birthDate" || predicate == "https://schema.org/deathDate" || predicate == "http://purl.org/dc/elements/1.1/date"
			|| predicate == "https://schema.org/startDate" || predicate == "https://schema.org/endDate" || predicate == std::string(rdf::ns::kSen) + "REL:since"
			|| predicate == std::string(rdf::ns::kSen) + "REL:until";
	}

	/** a day, month or year that is written as text is a time */
	static rdf::Term AsDate(const std::string& predicate, const rdf::Term& object)
	{
		int64_t seconds;
		if (object.kind != rdf::Kind::kLiteral || !IsDateName(predicate) || (!object.datatype.empty() && object.datatype != std::string(rdf::ns::kXsd) + "string")
				|| !IsoToTime(object.value, &seconds))
			return object;
		return rdf::Typed(object.value, std::string(rdf::ns::kXsd) + (object.value.find('T') == std::string::npos ? "date" : "dateTime"));
	}

	/** the value of a part of an object: the literal, or the name of a node (`{"name": "Austria"}`) */
	std::string PartText(const rdf::Term& object) const
	{
		if (object.kind == rdf::Kind::kLiteral)
			return object.value;
		std::string name = Literal(Key(object), "https://schema.org/name");
		return name.empty() ? object.value : name;
	}

	bool Flatten(const NodeKey& owner, size_t at)
	{
		const rdf::Quad link = fQuads[at];
		const NodeKey part = Key(link.object);
		auto found = fNodes.find(part);
		if (found == fNodes.end() || fObjects.count(part) != 0)
			return false;
		const std::string schema = "https://schema.org/";
		const bool address = HasClass(part, schema + "PostalAddress") || link.predicate.value == schema + "address";
		const bool geo = HasClass(part, schema + "GeoCoordinates") || link.predicate.value == schema + "geo";
		const bool periodical = HasClass(part, schema + "Periodical");
		if (!address && !geo && !periodical)
			return false;

		const rdf::Term node = TermOf(owner);
		if (address || geo) {
			static const char* kAddress[] = {"addressLocality", "addressRegion", "addressCountry", "postalCode", "streetAddress"};
			static const char* kGeo[] = {"latitude", "longitude", "elevation"};
			const char* const* names = address ? kAddress : kGeo;
			const size_t count = address ? 5 : 3;
			for (size_t i : found->second) {
				for (size_t n = 0; n < count; n++) {
					const std::string predicate = schema + names[n];
					if (fQuads[i].predicate.value != predicate || Has(owner, predicate))
						continue;
					const std::string text = PartText(fQuads[i].object);
					Add(node, predicate, geo ? rdf::Typed(text, std::string(rdf::ns::kXsd) + "double") : rdf::Literal(text));
				}
			}
		} else {
			// `Scientific Memoirs, 3(2), pp. 666-731`
			std::string text = Literal(part, schema + "name");
			const std::string volume = Literal(part, schema + "volumeNumber");
			std::string issue = Literal(part, schema + "issueNumber");
			if (issue.empty())
				issue = Literal(owner, schema + "issueNumber");
			std::string pages = Literal(part, schema + "pagination");
			if (pages.empty())
				pages = Literal(owner, schema + "pagination");
			if (!volume.empty())
				text += ", " + volume;
			if (!issue.empty())
				text += "(" + issue + ")";
			if (!pages.empty())
				text += ", pp. " + pages;
			const std::string isPartOf = "http://purl.org/dc/terms/isPartOf";
			if (!text.empty() && !Has(owner, isPartOf))
				Add(node, isPartOf, rdf::Literal(text));
			for (size_t i : fNodes[owner]) {
				if (fQuads[i].predicate.value == schema + "pagination" || fQuads[i].predicate.value == schema + "issueNumber")
					fGone[i] = true;
			}
		}
		fGone[at] = true;
		for (size_t i : found->second)
			fGone[i] = true;
		return true;
	}

	/** the attributes of the objects of other programs */
	void Objects()
	{
		const std::string schema = "https://schema.org/";
		for (const NodeKey& node : fOrder) {
			auto object = fObjects.find(node);
			if (object == fObjects.end() || !object->second.foreign)
				continue;
			fReport->adapted++;
			const std::string& type = object->second.type;
			const rdf::Term term = TermOf(node);

			// the parts first: what they hold may be named by the object
			for (size_t i : fNodes[node]) {
				if (!fGone[i] && fQuads[i].object.kind != rdf::Kind::kLiteral && fQuads[i].predicate.value != pred::kType)
					Flatten(node, i);
			}
			// an author or publisher that is a node without a name of its own is a name
			for (size_t i : fNodes[node]) {
				rdf::Quad& quad = fQuads[i];
				if (fGone[i] || quad.object.kind != rdf::Kind::kBlank)
					continue;
				const std::string name = Literal(Key(quad.object), schema + "name");
				std::string to;
				if (quad.predicate.value == schema + "author")
					to = "http://purl.org/dc/elements/1.1/creator";
				else if (quad.predicate.value == schema + "publisher")
					to = "http://purl.org/dc/elements/1.1/publisher";
				if (name.empty() || to.empty())
					continue;
				Add(term, to, rdf::Literal(name));
				fGone[i] = true;
				for (size_t j : fNodes[Key(quad.object)])
					fGone[j] = true;
			}

			const size_t count = fNodes[node].size();
			for (size_t n = 0; n < count; n++) {
				const size_t i = fNodes[node][n];
				if (fGone[i] || fQuads[i].object.kind != rdf::Kind::kLiteral)
					continue;
				const std::string predicate = fQuads[i].predicate.value;
				if (predicate == pred::kMimeType || predicate == pred::kSemanticType) {
					fGone[i] = true;	// (set below)
					continue;
				}
				// (the identifier of an institution is its ROR id; the link is in schema:sameAs)
				static const char kRor[] = "https://ror.org/";
				if ((predicate == "http://purl.org/dc/terms/identifier" || predicate == "http://purl.org/dc/elements/1.1/identifier") && ShortType(type) == "institution"
						&& fQuads[i].object.value.compare(0, sizeof(kRor) - 1, kRor) == 0) {
					const std::string link = fQuads[i].object.value;
					bool linked = false;
					for (size_t j : fNodes[node])
						linked = linked || (fQuads[j].predicate.value == "https://schema.org/sameAs" && fQuads[j].object.value == link);
					if (!linked)
						Add(term, "https://schema.org/sameAs", rdf::Literal(link));
					fQuads[i].object.value = link.substr(sizeof(kRor) - 1);
				}
				const std::string synonym = Synonym(predicate, type);
				if (!synonym.empty() && !Has(node, synonym)) {
					Add(term, synonym, AsDate(synonym, fQuads[i].object));
					fGone[i] = true;
					continue;
				}
				fQuads[i].object = AsDate(predicate, fQuads[i].object);
			}
			Add(term, pred::kMimeType, rdf::Literal(type));
			if (!Has(node, pred::kFileName)) {
				std::string name;
				for (const char* predicate : {"http://purl.org/dc/elements/1.1/title", "http://xmlns.com/foaf/0.1/name", "https://schema.org/name"}) {
					name = Literal(node, predicate);
					if (name.empty())
						name = Added(node.second, {predicate});
					if (!name.empty())
						break;
				}
				if (name.empty())
					name = node.second.substr(node.second.find_last_of("/#:") + 1);
				Add(term, pred::kFileName, rdf::Literal(FileName(name).empty() ? "Imported" : FileName(name)));
			}
			if (ShortType(type) == "reference" && HasClass(node, schema + "ScholarlyArticle") && !Has(node, "http://purl.org/dc/elements/1.1/type"))
				Add(term, "http://purl.org/dc/elements/1.1/type", rdf::Literal("article"));
		}
	}

	/** adds the relation once; @return its name, empty if it is there already */
	std::string Relate(const std::string& type, const std::string& from, const std::string& to, const std::vector<rdf::Quad>& properties, bool always)
	{
		const std::string key = from + " " + type + " " + to;
		int& count = fRelated[key];
		if (count > 0 && !always)
			return std::string();
		const std::string name = RelationIri(from, type, to, count++);
		const rdf::Term node = rdf::Iri(name);
		Add(node, pred::kType, rdf::Iri(pred::kRelation));
		Add(node, pred::kRelationType, rdf::Literal(type));
		Add(node, pred::kSource, rdf::Iri(EntityIri(from)));
		Add(node, pred::kTarget, rdf::Iri(EntityIri(to)));
		for (const rdf::Quad& property : properties)
			Add(node, property.predicate.value, property.object);
		fReport->relations++;
		fPairs.push_back({type, from, to});
		return name;
	}

	std::string IdOf(const rdf::Term& term) const
	{
		auto found = fIds.find(Key(term));
		if (found != fIds.end())
			return found->second;
		// (an end that is written as text: the identifier of an object)
		if (term.kind == rdf::Kind::kLiteral) {
			found = fIds.find(Key(rdf::Iri(term.value)));
			if (found != fIds.end())
				return found->second;
		}
		return std::string();
	}

	/** the relations that are nodes of their own */
	void Relations()
	{
		// (the relations as SEN writes them are there already)
		for (const NodeKey& node : fOrder) {
			if (!IsRelationIri(node.second) || Literal(node, pred::kRelationType).empty())
				continue;
			const std::string from = IdOf(End(node, true)), to = IdOf(End(node, false));
			const std::string type = Literal(node, pred::kRelationType);
			if (from.empty() || to.empty())
				continue;
			fRelated[from + " " + type + " " + to]++;
			fPairs.push_back({type, from, to});
		}
		const std::string sen = rdf::ns::kSen, schema = "https://schema.org/";
		for (const NodeKey& node : fRelationNodes) {
			const std::string from = IdOf(End(node, true)), to = IdOf(End(node, false));
			if (from.empty() || to.empty()) {
				Note("relation skipped because one or both endpoints aren't in the file: " + node.second);
				continue;
			}
			std::string given = Literal(node, pred::kRelationType);
			if (given.empty())
				given = Literal(node, pred::kMimeType);
			if (given.empty())
				given = HasClass(node, std::string(kCitoIri) + "Citation") ? "citation" : "affiliation";
			std::string type = RelationType(given);
			const bool generic = type.empty();
			if (generic)
				type = "relation/x-vnd.sen-labs.relation.reference";

			std::vector<rdf::Quad> properties;
			bool labelled = false;
			for (size_t i : fNodes[node]) {
				fGone[i] = true;
				rdf::Quad quad = fQuads[i];
				const std::string predicate = quad.predicate.value;
				if (predicate == pred::kType || predicate == pred::kMimeType || predicate == pred::kSemanticType || predicate == pred::kRelationType
						|| predicate == pred::kSource || predicate == pred::kTarget || predicate == std::string(kCitoIri) + "hasCitingEntity"
						|| predicate == std::string(kCitoIri) + "hasCitedEntity" || predicate == sen + "inverseLabel")
					continue;
				std::string to_ = predicate;
				if (predicate == schema + "roleName")
					to_ = sen + "REL:Role";
				else if (predicate == schema + "startDate")
					to_ = sen + "REL:since";
				else if (predicate == schema + "endDate")
					to_ = sen + "REL:until";
				else if (predicate == schema + "department")
					to_ = sen + "REL:note";
				else if (predicate == schema + "description")
					to_ = sen + "REL:Desc";
				else if (predicate == sen + "intent") {
					to_ = sen + "REL:Intent";
					if (quad.object.kind == rdf::Kind::kLiteral && quad.object.value.find(':') == std::string::npos)
						quad.object.value = "cito:" + quad.object.value;
				} else if (predicate == sen + "forwardLabel") {
					// (a relation type of SEN has its own label: the one of the file only where there is no type for it)
					if (!generic)
						continue;
					to_ = sen + "REL:Label";
					std::replace(quad.object.value.begin(), quad.object.value.end(), '_', ' ');
					labelled = true;
				}
				quad.object = AsDate(to_, quad.object);
				if (quad.object.kind == rdf::Kind::kBlank)
					continue;
				quad.predicate.value = to_;
				properties.push_back(quad);
			}
			if (generic && !labelled)
				properties.push_back(rdf::MakeQuad(rdf::Term(), rdf::Iri(sen + "REL:Label"), rdf::Literal(given)));
			Relate(type, from, to, properties, true);
		}
	}

	/** direct links between objects: `work schema:author person` is the authorship of the person */
	void Links()
	{
		const std::string schema = "https://schema.org/", dc = "http://purl.org/dc/elements/1.1/", terms = "http://purl.org/dc/terms/";
		for (size_t i = 0; i < fQuads.size(); i++) {
			const rdf::Quad quad = fQuads[i];
			if (fGone[i] || quad.object.kind == rdf::Kind::kLiteral)
				continue;
			auto subject = fObjects.find(Key(quad.subject));
			auto object = fObjects.find(Key(quad.object));
			if (subject == fObjects.end() || object == fObjects.end() || !subject->second.foreign)
				continue;
			const std::string subjectType = ShortType(subject->second.type), objectType = ShortType(object->second.type);
			const bool objectAgent = objectType == "person" || objectType == "organization" || objectType == "institution";
			const bool classification = object->second.type.compare(0, 15, "classification/") == 0;
			const std::string& predicate = quad.predicate.value;
			std::string type, intent;
			bool reverse = false;
			if (predicate == schema + "author" || predicate == dc + "creator" || predicate == terms + "creator") {
				if (objectAgent) {
					type = "authorship";
					reverse = true;
				}
			} else if (predicate == schema + "affiliation") {
				type = "person.affiliation";
			} else if (predicate == schema + "worksFor") {
				type = "person.employment";
			} else if (predicate == schema + "memberOf") {
				type = "person.membership";
			} else if (predicate == schema + "location") {
				type = subjectType == "event" ? "event.location" : "spatial.located-near";
			} else if (predicate == schema + "containedInPlace") {
				type = "spatial.within";
			} else if (predicate == schema + "knowsAbout") {
				type = subjectType == "institution" || subjectType == "organization" ? "institution.research-focus" : "association";
			} else if (predicate == schema + "about" || predicate == dc + "subject" || predicate == terms + "subject" || predicate == schema + "keywords") {
				type = classification ? "association" : "reference";
			} else if (predicate == schema + "sourceOrganization" || predicate == schema + "publisher") {
				type = "source-institution";
			} else if (predicate == schema + "citation") {
				type = "citation";
			} else if (predicate.compare(0, sizeof(kCitoIri) - 1, kCitoIri) == 0) {
				type = "citation";
				const std::string local = predicate.substr(sizeof(kCitoIri) - 1);
				if (local != "cites")
					intent = "cito:" + local;
			} else if (predicate == schema + "isBasedOn") {
				type = "adaptation";
			} else if (predicate == schema + "parentOrganization") {
				type = "institution.part-of";
			}
			if (type.empty())
				continue;
			const std::string full = "relation/x-vnd.sen-labs.relation." + type;
			std::string from = fIds[Key(quad.subject)], to = fIds[Key(quad.object)];
			if (reverse)
				std::swap(from, to);
			std::vector<rdf::Quad> properties;
			if (!intent.empty())
				properties.push_back(rdf::MakeQuad(rdf::Term(), rdf::Iri(std::string(rdf::ns::kSen) + "REL:Intent"), rdf::Literal(intent)));
			Relate(full, from, to, properties, false);
			fGone[i] = true;
		}
	}

	/** a work of another program says who made it by a link: the attribute of SEN names them as text */
	void Creators()
	{
		const std::string creator = "http://purl.org/dc/elements/1.1/creator";
		std::map<std::string, NodeKey> byId;
		for (const auto& entry : fIds)
			byId.insert({entry.second, entry.first});
		std::set<std::string> named;	// works that name their makers already
		for (const auto& entry : fObjects) {
			if (Has(entry.first, creator))
				named.insert(entry.first.second);
		}
		for (const Pair& pair : std::vector<Pair>(fPairs)) {
			if (pair.type != "relation/x-vnd.sen-labs.relation.authorship")
				continue;
			auto work = byId.find(pair.to), author = byId.find(pair.from);
			if (work == byId.end() || author == byId.end() || !fObjects[work->second].foreign || named.count(work->second.second) != 0)
				continue;
			std::string name = Literal(author->second, "http://xmlns.com/foaf/0.1/name");
			if (name.empty())
				name = Added(author->second.second, {"http://xmlns.com/foaf/0.1/name", pred::kFileName});
			if (name.empty())
				name = Literal(author->second, pred::kFileName);
			if (!name.empty())
				Add(TermOf(work->second), creator, rdf::Literal(name));
		}
	}

	void Note(const std::string& note)
	{
		if (fReport->notes.size() < 5)
			fReport->notes.push_back(note);
	}

	struct Pair {
		std::string type, from, to;
	};

	ImportReport*							fReport;
	std::vector<rdf::Quad>					fQuads;
	std::vector<bool>						fGone;
	std::vector<rdf::Quad>					fAdded;
	std::map<std::string, std::vector<size_t>>	fAddedBySubject;
	std::map<NodeKey, std::vector<size_t>>	fNodes;
	std::vector<NodeKey>					fOrder;
	std::map<NodeKey, Object>				fObjects;
	std::map<NodeKey, std::string>			fIds;
	std::map<NodeKey, std::string>			fNames;
	std::vector<NodeKey>					fRelationNodes;
	std::map<std::string, int>				fRelated;
	std::vector<Pair>						fPairs;
};

}	// namespace importmap

/** The statements as SEN reads them; what SEN wrote itself comes back unchanged. */
inline std::vector<rdf::Quad>
Adapt(const std::vector<rdf::Quad>& quads, ImportReport* report = nullptr)
{
	ImportReport unused;
	importmap::Adapter adapter(quads, report != nullptr ? report : &unused);
	return adapter.Run();
}

/** The dataset of statements of any origin: Adapt() and FromQuads(). */
inline Dataset
FromAnyQuads(const std::vector<rdf::Quad>& quads, ImportReport* report = nullptr)
{
	return FromQuads(Adapt(quads, report));
}

}	// namespace exchange
}	// namespace sen
