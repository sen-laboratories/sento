/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenImportMap.h: linked data of other programs as objects and relations of SEN. Plain C++, no Haiku API. */

#include <algorithm>
#include "TestHarness.h"
#include "../src/cpp/include/SenImportMap.h"

using namespace sen::exchange;

// (the forms that other programs write: http://schema.org/, `@type: @id`, nested parts, relation nodes and direct links, days as text)
static const char* kForeign = R"json({
  "@context": {"schema": "http://schema.org/", "cito": "http://purl.org/spar/cito/", "sen_rel": "https://sen-labs.org/relations/",
    "source": {"@id": "sen_rel:source", "@type": "@id"}, "target": {"@id": "sen_rel:target", "@type": "@id"}, "intent": "sen_rel:intent"},
  "@graph": [
    {"@id": "urn:x:person:ada", "@type": ["schema:Person", "http://xmlns.com/foaf/0.1/Person"], "schema:name": "Ada Lovelace", "schema:birthDate": "1815-12-10",
     "schema:affiliation": {"@id": "urn:x:inst:cam"}},
    {"@id": "urn:x:inst:cam", "@type": "schema:ResearchOrganization", "schema:name": "University of Cambridge", "schema:url": "https://www.cam.ac.uk",
     "http://purl.org/dc/terms/identifier": "https://ror.org/013meh722",
     "schema:address": {"@type": "schema:PostalAddress", "schema:addressLocality": "Cambridge", "schema:addressCountry": "GB"}},
    {"@id": "urn:x:work:notes", "@type": "schema:ScholarlyArticle", "schema:name": "Notes: the Engine", "schema:author": [{"@id": "urn:x:person:ada"}],
     "schema:datePublished": "1843", "schema:pagination": "666-731", "schema:isPartOf": {"@type": "schema:Periodical", "schema:name": "Scientific Memoirs", "schema:volumeNumber": "3"},
     "schema:about": {"@set": [{"@id": "urn:x:topic:computing"}]}},
    {"@id": "urn:x:topic:computing", "@type": "schema:DefinedTerm", "schema:name": "Early Computing"},
    {"@id": "urn:x:rel:aff", "@type": "schema:OrganizationRole", "source": "urn:x:person:ada", "target": "urn:x:inst:cam", "schema:roleName": "Visitor", "schema:startDate": "1828"},
    {"@id": "urn:x:thing", "@type": "schema:Recipe", "schema:name": "Cake"}
  ]})json";

static Dataset
Read(const char* text, ImportReport* report)
{
	std::vector<sen::rdf::Quad> quads;
	std::string error;
	CHECK_EQ(sen::rdf::ParseJsonLd(text, &quads, &error), 0);
	return FromAnyQuads(quads, report);
}

static const Entity*
Named(const Dataset& dataset, const std::string& name)
{
	for (const Entity& entity : dataset.entities) {
		if (entity.fileName == name)
			return &entity;
	}
	return nullptr;
}

static std::string
Attribute(const Entity* entity, const std::string& name)
{
	if (entity == nullptr)
		return "(no entity)";
	std::string values;
	for (const Property& p : entity->attributes) {
		if (p.name == name)
			values += (values.empty() ? "" : "|") + p.value.text;
	}
	return values;
}

static const Relation*
Between(const Dataset& dataset, const std::string& type, const Entity* from, const Entity* to)
{
	for (const Relation& relation : dataset.relations) {
		if (from != nullptr && to != nullptr && relation.type == "relation/x-vnd.sen-labs.relation." + type && relation.from == from->id && relation.to == to->id)
			return &relation;
	}
	return nullptr;
}

TEST(ObjectsOfAnotherProgramGetTheTypeAndTheAttributesOfSen)
{
	ImportReport report;
	const Dataset dataset = Read(kForeign, &report);
	CHECK_EQ(dataset.entities.size(), static_cast<size_t>(4));
	CHECK_EQ(report.adapted, static_cast<size_t>(4));
	CHECK_EQ(report.unknownTypes.size(), static_cast<size_t>(1));
	if (!report.unknownTypes.empty())
		CHECK_STR(report.unknownTypes[0], "schema:Recipe");

	const Entity* ada = Named(dataset, "Ada Lovelace");
	CHECK(ada != nullptr);
	if (ada == nullptr)
		return;
	CHECK_STR(ada->mimeType, "entity/x-vnd.sen-labs.entity.person");
	CHECK(sen::id::IsValid(ada->id.c_str()));
	CHECK_STR(Attribute(ada, "foaf:name"), "Ada Lovelace");
	CHECK_STR(Attribute(ada, "schema:birthDate"), "1815-12-10T00:00:00Z");

	const Entity* cambridge = Named(dataset, "University of Cambridge");
	CHECK_STR(Attribute(cambridge, "foaf:homepage"), "https://www.cam.ac.uk");
	CHECK_STR(Attribute(cambridge, "dc:identifier"), "013meh722");
	CHECK_STR(Attribute(cambridge, "schema:sameAs"), "urn:x:inst:cam|https://ror.org/013meh722");
	CHECK_STR(Attribute(cambridge, "schema:addressLocality"), "Cambridge");
	CHECK_STR(Attribute(cambridge, "schema:addressCountry"), "GB");

	const Entity* notes = Named(dataset, "Notes - the Engine");
	CHECK_STR(Attribute(notes, "dc:title"), "Notes: the Engine");
	CHECK_STR(Attribute(notes, "dc:creator"), "Ada Lovelace");
	CHECK_STR(Attribute(notes, "dc:date"), "1843-01-01T00:00:00Z");
	CHECK_STR(Attribute(notes, "dcterms:isPartOf"), "Scientific Memoirs, 3, pp. 666-731");
	CHECK_STR(Attribute(notes, "dc:type"), "article");
}

TEST(RelationNodesAndDirectLinksBecomeRelationsOnce)
{
	ImportReport report;
	const Dataset dataset = Read(kForeign, &report);
	CHECK_EQ(dataset.relations.size(), static_cast<size_t>(3));
	CHECK_EQ(dataset.ignored, static_cast<size_t>(1));		// (the name of the recipe: it is no object of SEN)
	const Entity* ada = Named(dataset, "Ada Lovelace");
	const Entity* notes = Named(dataset, "Notes - the Engine");
	CHECK(Between(dataset, "authorship", ada, notes) != nullptr);
	CHECK(Between(dataset, "association", notes, Named(dataset, "Early Computing")) != nullptr);
	const Relation* affiliation = Between(dataset, "person.affiliation", ada, Named(dataset, "University of Cambridge"));
	CHECK(affiliation != nullptr);
	if (affiliation == nullptr)
		return;
	CHECK_EQ(affiliation->properties.size(), static_cast<size_t>(2));
	for (const Property& p : affiliation->properties)
		CHECK(p.name == "SEN:REL:Role" || (p.name == "SEN:REL:since" && p.value.type == Value::kTime));
}

TEST(ASecondImportFindsTheSameObjects)
{
	ImportReport first, second;
	const Dataset a = Read(kForeign, &first), b = Read(kForeign, &second);
	CHECK_EQ(a.entities.size(), b.entities.size());
	for (size_t i = 0; i < a.entities.size() && i < b.entities.size(); i++)
		CHECK_STR(a.entities[i].id, b.entities[i].id);
}

TEST(WhatSenWroteComesBackUnchanged)
{
	Dataset dataset;
	Entity paper;
	paper.id = "03DMJS5M7PM21";
	paper.mimeType = paper.semanticType = "entity/x-vnd.sen-labs.entity.reference";
	paper.fileName = "A paper: with a colon";
	Property author;
	author.name = "schema:author";
	author.value.type = Value::kGroup;
	author.value.group = {Text("schema:name", "Ada Lovelace"), Text("schema:identifier", "https://orcid.org/0000-0001-2345-6789")};
	Property authors;
	authors.name = "schema:author";
	authors.value.type = Value::kGroup;
	authors.value.group = {author, author};
	paper.attributes = {Text("schema:name", "kept as it is"), authors};
	dataset.entities.push_back(paper);

	ImportReport report;
	const std::vector<sen::rdf::Quad> quads = ToQuads(dataset);
	const std::vector<sen::rdf::Quad> adapted = Adapt(quads, &report);
	CHECK_EQ(adapted.size(), quads.size());
	CHECK_EQ(report.adapted, static_cast<size_t>(0));
	const Dataset back = FromQuads(adapted);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	// (the fields of a message come back sorted by name: the statements are the same, their order need not be)
	auto sorted = [](std::vector<sen::rdf::Quad> statements) {
		std::vector<std::string> lines;
		for (const sen::rdf::Quad& quad : statements)
			lines.push_back(sen::rdf::WriteNQuad(quad));
		std::sort(lines.begin(), lines.end());
		return lines;
	};
	if (back.entities.size() == 1)
		CHECK(sorted(ToQuads(back)) == sorted(quads));
}

TEST_MAIN()
