/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenExchange.h: the objects of SEN as statements and back. Plain C++, no Haiku API. */

#include "TestHarness.h"
#include "../src/cpp/include/SenAttribution.h"

using namespace sen::exchange;
using sen::rdf::WriteNQuads;
using sen::rdf::ParseNQuads;

static Entity
Book()
{
	Entity book;
	book.id = "03DMJS5M7PM21";
	book.mimeType = "text/x-vnd.sen-labs.book";
	book.semanticType = "entity/x-vnd.sen-labs.entity.book";
	book.fileName = "Dune";
	book.attributes = {
		Text("dc:title", "Dune"),
		Text("dc:creator", "Frank Herbert;\"Herbert, Brian\""),
		Of("schema:numberOfPages", Value::kInteger, "412"),
		Of("dc:date", Value::kTime, "1965-08-01T00:00:00Z"),
		Of("SEN:citationCount", Value::kInteger, "7"),
		Of("schema:rating", Value::kReal, "4.5"),
		Of("SEN:reviewed", Value::kBool, "true"),
		Text("PDF:Title", "A line\nand a \"quote\""),
	};
	return book;
}

static Property
Group(const std::string& name, std::vector<Property> properties)
{
	Property p;
	p.name = name;
	p.value.type = Value::kGroup;
	p.value.group = properties;
	return p;
}

static Relation
Citation()
{
	Relation relation;
	relation.type = "relation/x-vnd.sen-labs.relation.citation";
	relation.from = "03DMJS5M7PM21";
	relation.to = "03DMJSG1VPN6G";
	relation.properties = {
		Text("SEN:REL:Label", "cites"),
		Of("SEN:REL:Confidence", Value::kReal, "0.9"),
		Group("oa:hasTarget", {
			Text("type", "oa:SpecificResource"),
			Group("oa:hasSelector", {Text("type", "oa:FragmentSelector"), Text("rdf:value", "page=3")}),
			Group("oa:hasSelector", {Text("type", "oa:TextQuoteSelector"), Text("oa:exact", "a quote")}),
		}),
	};
	return relation;
}

static const Property*
Find(const std::vector<Property>& properties, const std::string& name)
{
	for (const Property& p : properties) {
		if (p.name == name)
			return &p;
	}
	return nullptr;
}

TEST(AnEntityAsStatements)
{
	Dataset dataset;
	dataset.entities.push_back(Book());
	const std::string text = WriteNQuads(ToQuads(dataset));
	CHECK(text.find("<urn:sen:03DMJS5M7PM21> <http://www.w3.org/1999/02/22-rdf-syntax-ns#type> <https://sen-labs.org/ns/mime/entity/x-vnd.sen-labs.entity.book> .") != std::string::npos);
	CHECK(text.find("<http://purl.org/dc/elements/1.1/title> \"Dune\" .") != std::string::npos);
	CHECK(text.find("<https://schema.org/numberOfPages> \"412\"^^<http://www.w3.org/2001/XMLSchema#integer> .") != std::string::npos);
	CHECK(text.find("<https://sen-labs.org/ns/sen#citationCount> \"7\"^^<http://www.w3.org/2001/XMLSchema#integer> .") != std::string::npos);
	CHECK(text.find("<http://purl.org/dc/elements/1.1/date> \"1965-08-01T00:00:00Z\"^^<http://www.w3.org/2001/XMLSchema#dateTime> .") != std::string::npos);
	CHECK(text.find("<https://sen-labs.org/ns/attr/PDF:Title> \"A line\\nand a \\\"quote\\\"\" .") != std::string::npos);
	CHECK(text.find("<https://sen-labs.org/ns/sen#mimeType> \"text/x-vnd.sen-labs.book\" .") != std::string::npos);
}

TEST(AnEntityComesBackAsItWas)
{
	Dataset dataset;
	dataset.entities.push_back(Book());
	std::vector<sen::rdf::Quad> quads;
	CHECK_EQ(ParseNQuads(WriteNQuads(ToQuads(dataset)), &quads), static_cast<size_t>(0));
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	if (back.entities.size() != 1)
		return;
	const Entity& book = back.entities[0];
	CHECK_STR(book.id, "03DMJS5M7PM21");
	CHECK_STR(book.mimeType, "text/x-vnd.sen-labs.book");
	CHECK_STR(book.semanticType, "entity/x-vnd.sen-labs.entity.book");
	CHECK_STR(book.fileName, "Dune");
	CHECK_EQ(book.attributes.size(), Book().attributes.size());
	for (const Property& original : Book().attributes) {
		const Property* got = Find(book.attributes, original.name);
		CHECK(got != nullptr);
		if (got != nullptr) {
			CHECK_STR(got->value.text, original.value.text);
			CHECK_EQ(static_cast<int>(got->value.type), static_cast<int>(original.value.type));
		}
	}
}

TEST(TheAnnotationsOfAFileAreAMessageAttributeThatComesBack)
{
	// SEN:annotations: oa: statements, a target with a selector below the annotation
	Property selector;
	selector.name = "oa:hasSelector";
	selector.value.type = Value::kGroup;
	selector.value.group = {Text("rdf:type", "oa:FragmentSelector"), Text("rdf:value", "page=12")};
	Property target;
	target.name = "oa:hasTarget";
	target.value.type = Value::kGroup;
	target.value.group = {selector};
	Property annotation;
	annotation.name = "urn:uuid:7c0a4c5e-2d62-4a21-9d3b-0a5a1d6f8e11";
	annotation.value.type = Value::kGroup;
	annotation.value.group = {Text("oa:motivatedBy", "oa:highlighting"), target, Text("oa:motivatedBy", "oa:commenting")};
	Property annotations;
	annotations.name = "SEN:annotations";
	annotations.value.type = Value::kGroup;
	annotations.value.group = {annotation};

	Dataset dataset;
	Entity book = Book();
	book.attributes.push_back(annotations);
	dataset.entities.push_back(book);
	std::vector<sen::rdf::Quad> quads;
	CHECK_EQ(ParseNQuads(WriteNQuads(ToQuads(dataset)), &quads), static_cast<size_t>(0));
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	if (back.entities.size() != 1)
		return;
	const Property* got = Find(back.entities[0].attributes, "SEN:annotations");
	CHECK(got != nullptr);
	if (got == nullptr || got->value.type != Value::kGroup || got->value.group.size() != 1)
		return;
	const Property& each = got->value.group[0];
	CHECK_STR(each.name, "urn:uuid:7c0a4c5e-2d62-4a21-9d3b-0a5a1d6f8e11");
	CHECK_EQ(each.value.group.size(), static_cast<size_t>(3));
	const Property* motive = Find(each.value.group, "oa:motivatedBy");
	CHECK(motive != nullptr && motive->value.text == "oa:highlighting");
	const Property* targetBack = Find(each.value.group, "oa:hasTarget");
	CHECK(targetBack != nullptr && targetBack->value.type == Value::kGroup && targetBack->value.group.size() == 1);
	if (targetBack != nullptr && targetBack->value.group.size() == 1) {
		const Property& found = targetBack->value.group[0];
		CHECK_STR(found.name, "oa:hasSelector");
		const Property* page = Find(found.value.group, "rdf:value");
		CHECK(page != nullptr && page->value.text == "page=12");
		const Property* kind = Find(found.value.group, "rdf:type");		// (a field of a message, not the type of the node)
		CHECK(kind != nullptr && kind->value.text == "oa:FragmentSelector");
	}
}

TEST(ARelationWithMessagesAsProperties)
{
	Dataset dataset;
	dataset.relations.push_back(Citation());
	dataset.relations.back().predicate = "https://schema.org/citation";
	const std::string text = WriteNQuads(ToQuads(dataset));
	CHECK(text.find("<urn:sen:rel:03DMJS5M7PM21:x-vnd.sen-labs.relation.citation:03DMJSG1VPN6G> <https://sen-labs.org/ns/sen#relationType> \"relation/x-vnd.sen-labs.relation.citation\" .")
		!= std::string::npos);
	// the direct statement for the programs that do not know the node of the relation
	CHECK(text.find("<urn:sen:03DMJS5M7PM21> <https://schema.org/citation> <urn:sen:03DMJSG1VPN6G> .") != std::string::npos);
	// the second message of the same name has its own node
	CHECK(text.find("/oa:hasTarget/oa:hasSelector> ") != std::string::npos);
	CHECK(text.find("/oa:hasTarget/oa:hasSelector.1> ") != std::string::npos);

	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(text, &quads);
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_EQ(back.relations.size(), static_cast<size_t>(1));
	if (back.relations.size() != 1)
		return;
	const Relation& relation = back.relations[0];
	CHECK_STR(relation.type, "relation/x-vnd.sen-labs.relation.citation");
	CHECK_STR(relation.from, "03DMJS5M7PM21");
	CHECK_STR(relation.to, "03DMJSG1VPN6G");
	const Property* label = Find(relation.properties, "SEN:REL:Label");
	CHECK(label != nullptr && label->value.text == "cites");
	const Property* target = Find(relation.properties, "oa:hasTarget");
	CHECK(target != nullptr && target->value.type == Value::kGroup);
	if (target == nullptr || target->value.type != Value::kGroup)
		return;
	CHECK_EQ(target->value.group.size(), static_cast<size_t>(3));
	std::vector<std::string> selectors;
	for (const Property& p : target->value.group) {
		if (p.name == "oa:hasSelector") {
			const Property* type = Find(p.value.group, "type");
			selectors.push_back(type == nullptr ? "" : type->value.text);
		}
	}
	// the messages of one name keep their order
	CHECK_EQ(selectors.size(), static_cast<size_t>(2));
	if (selectors.size() == 2) {
		CHECK_STR(selectors[0], "oa:FragmentSelector");
		CHECK_STR(selectors[1], "oa:TextQuoteSelector");
	}
}

TEST(SeveralRelationsBetweenTwoFiles)
{
	Dataset dataset;
	Relation first = Citation(), second = Citation();
	second.index = 1;
	second.properties = {Text("SEN:REL:Label", "cites again")};
	dataset.relations = {second, first};
	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(WriteNQuads(ToQuads(dataset)), &quads);
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.relations.size(), static_cast<size_t>(2));
	if (back.relations.size() == 2) {
		CHECK_EQ(back.relations[0].index + back.relations[1].index, 1);
		for (const Relation& relation : back.relations) {
			const Property* label = Find(relation.properties, "SEN:REL:Label");
			CHECK(label != nullptr);
			if (label != nullptr)
				CHECK_STR(label->value.text, relation.index == 0 ? "cites" : "cites again");
		}
	}
}

TEST(TheSameDatasetIsTheSameText)
{
	Dataset a, b;
	Entity other = Book();
	other.id = "03DMJ0000AAAA";
	a.entities = {Book(), other};
	b.entities = {other, Book()};
	a.relations = {Citation()};
	b.relations = {Citation()};
	CHECK_STR(WriteNQuads(ToQuads(a)), WriteNQuads(ToQuads(b)));
}

TEST(TheFileTravelsAsContent)
{
	Dataset dataset;
	Entity pdf;
	pdf.id = "03DNA920VPMM4";
	pdf.mimeType = "application/pdf";
	pdf.fileName = "paper.pdf";
	pdf.content = "urn:blake3:ab12cd";
	pdf.contentSize = 991081;
	dataset.entities = {pdf};
	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(WriteNQuads(ToQuads(dataset)), &quads);
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	if (back.entities.size() == 1) {
		CHECK_STR(back.entities[0].content, "urn:blake3:ab12cd");
		CHECK_EQ(back.entities[0].contentSize, static_cast<int64_t>(991081));
		CHECK_STR(back.entities[0].semanticType, "");
	}
}

TEST(WhatSENDoesNotKnowIsCounted)
{
	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(
		"<http://example.org/x> <http://example.org/p> \"a stranger\" .\n"
		"<urn:sen:03DMJS5M7PM21> <https://sen-labs.org/ns/sen#mimeType> \"application/pdf\" .\n"
		"<urn:sen:03DMJS5M7PM21> <http://example.org/unknown> \"x\" .\n", &quads);
	const Dataset dataset = FromQuads(quads);
	CHECK_EQ(dataset.entities.size(), static_cast<size_t>(1));
	CHECK_EQ(dataset.ignored, static_cast<size_t>(2));
	CHECK_EQ(dataset.notes.size(), static_cast<size_t>(2));
}

TEST(Time)
{
	int64_t seconds = 0;
	CHECK_STR(TimeToIso(0), "1970-01-01T00:00:00Z");
	CHECK_STR(TimeToIso(1797020100), "2026-12-11T20:15:00Z");
	CHECK_STR(TimeToIso(-86400), "1969-12-31T00:00:00Z");
	CHECK_STR(TimeToIso(951782400), "2000-02-29T00:00:00Z");
	CHECK(IsoToTime("2026-12-11T20:15:00Z", &seconds) && seconds == 1797020100);
	CHECK(IsoToTime("2026-12-11T21:15:00+01:00", &seconds) && seconds == 1797020100);
	CHECK(IsoToTime("2026-12-11T20:15:00.250", &seconds) && seconds == 1797020100);
	CHECK(IsoToTime("1969-12-31T00:00:00Z", &seconds) && seconds == -86400);
	// a day, a month or a year alone is its first moment
	CHECK(IsoToTime("2026-12-11", &seconds) && seconds == 1796947200);
	CHECK(IsoToTime("1945-07", &seconds) && TimeToIso(seconds) == "1945-07-01T00:00:00Z");
	CHECK(IsoToTime("1843", &seconds) && TimeToIso(seconds) == "1843-01-01T00:00:00Z");
	CHECK(!IsoToTime("2026-13-11", &seconds));
	CHECK(!IsoToTime("2026-12-11 or so", &seconds));
	CHECK(!IsoToTime("12", &seconds));
	CHECK(!IsoToTime("yesterday", &seconds));
	for (int64_t value : {0LL, 1LL, 86399LL, 86400LL, 951782400LL, 1797020100LL, 4102444800LL, -1LL, -2208988800LL}) {
		CHECK(IsoToTime(TimeToIso(value), &seconds) && seconds == value);
	}
}

TEST(TheDatasetHasATitle)
{
	Dataset dataset;
	dataset.title = "Demo, Research";
	dataset.entities = {Book()};
	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(WriteNQuads(ToQuads(dataset)), &quads);
	const Dataset back = FromQuads(quads);
	CHECK_STR(back.title, "Demo, Research");
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
}

TEST(OntologiesTypesAndOriginAreWrittenAndRead)
{
	Dataset dataset;
	dataset.entities = {Book()};
	dataset.generatedAt = "2026-12-11T21:00:00Z";
	dataset.software = "SEN Server 1.0.0-beta.11";
	Ontology books;
	books.name = "books";
	books.version = "0.1.0";
	books.description = "Books and their authors";
	books.source = "https://example.org/sen-books.yaml";
	books.package = "sen_ontology_books";
	books.dependencies = {"core"};
	Ontology core;
	core.name = "core";
	core.version = "0.1.0";
	core.package = "sen_ontology_core";
	dataset.ontologies = {books, core};
	TypeInfo type;
	type.mimeType = "entity/x-vnd.sen-labs.entity.book";
	type.label = "Book";
	type.ontology = "books";
	TypeInfo relation;
	relation.mimeType = "relation/x-vnd.sen-labs.relation.authorship";
	relation.label = "Authorship";
	relation.ontology = "books";
	relation.relation = true;
	dataset.types = {type, relation};

	const std::string text = WriteNQuads(ToQuads(dataset));
	CHECK(text.find("http://www.w3.org/ns/prov#used> <https://sen-labs.org/ns/ontology/books>") != std::string::npos);
	CHECK(text.find("http://www.w3.org/2002/07/owl#versionInfo> \"0.1.0\"") != std::string::npos);

	std::vector<sen::rdf::Quad> quads;
	ParseNQuads(text, &quads);
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_STR(back.generatedAt, "2026-12-11T21:00:00Z");
	CHECK_STR(back.software, "SEN Server 1.0.0-beta.11");
	CHECK_EQ(back.ontologies.size(), static_cast<size_t>(2));
	CHECK_STR(back.ontologies[0].name, "books");
	CHECK_STR(back.ontologies[0].package, "sen_ontology_books");
	CHECK_STR(back.ontologies[0].source, "https://example.org/sen-books.yaml");
	CHECK_EQ(back.ontologies[0].dependencies.size(), static_cast<size_t>(1));
	CHECK_STR(back.ontologies[0].dependencies[0], "core");
	CHECK_EQ(back.types.size(), static_cast<size_t>(2));
	CHECK_STR(back.types[0].mimeType, "entity/x-vnd.sen-labs.entity.book");
	CHECK_STR(back.types[0].ontology, "books");
	CHECK(!back.types[0].relation);
	CHECK(back.types[1].relation);
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	// the description comes back as it was written (the order of the attributes of an entity is its own business)
	Dataset again = back;
	again.entities.clear();
	Dataset original = dataset;
	original.entities.clear();
	CHECK_STR(WriteNQuads(ToQuads(again)), WriteNQuads(ToQuads(original)));
}

TEST(TheSourcesOfAnObjectAndTheSharerAreSaid)
{
	Dataset dataset;
	dataset.creator = "A. Sharer";
	dataset.license = "https://creativecommons.org/licenses/by/4.0/";
	dataset.rights = "Ask before commercial use.";
	Entity place;
	place.id = "03DMJS5M7PM21";
	place.mimeType = "entity/x-vnd.sen-labs.entity.place";
	place.fileName = "Vienna";
	place.attributes = {Text("schema:sameAs", "https://www.openstreetmap.org/relation/109166,https://www.wikidata.org/wiki/Q1741"),
		Text("dc:description", "A note about openstreetmap.org without a link"), Text("schema:creditText", "A. Author, CC BY-SA 4.0 (Wikimedia Commons)")};
	dataset.entities.push_back(place);

	const std::vector<const sen::sources::Source*> used = SourcesOf(place.attributes);
	CHECK_EQ(used.size(), static_cast<size_t>(3));
	const std::string text = WriteNQuads(ToQuads(dataset));
	CHECK(text.find("<urn:sen:03DMJS5M7PM21> <http://www.w3.org/ns/prov#wasDerivedFrom> <https://www.openstreetmap.org/> .") != std::string::npos);
	CHECK(text.find("<https://sen-labs.org/ns/sen#dataset> <http://www.w3.org/ns/prov#wasDerivedFrom> <https://www.wikidata.org/> .") != std::string::npos);
	CHECK(text.find("<https://www.openstreetmap.org/> <http://purl.org/dc/terms/license> <https://opendatacommons.org/licenses/odbl/1-0/> .") != std::string::npos);
	CHECK(text.find("<https://sen-labs.org/ns/sen#dataset> <http://purl.org/dc/terms/license> <https://creativecommons.org/licenses/by/4.0/> .") != std::string::npos);

	std::vector<sen::rdf::Quad> quads;
	CHECK_EQ(ParseNQuads(text, &quads), static_cast<size_t>(0));
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.ignored, static_cast<size_t>(0));
	CHECK_STR(back.creator, "A. Sharer");
	CHECK_STR(back.license, "https://creativecommons.org/licenses/by/4.0/");
	CHECK_STR(back.rights, "Ask before commercial use.");
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	if (back.entities.size() == 1)
		CHECK_EQ(back.entities[0].attributes.size(), place.attributes.size());
}

TEST(TheCreditsSayWhatIsNotKnown)
{
	Dataset dataset;
	dataset.title = "History";
	Entity person;
	person.id = "03DMJS5M7PM21";
	person.mimeType = "entity/x-vnd.sen-labs.entity.person";
	person.fileName = "Ada | Lovelace";
	person.attributes = {Text("schema:image", "https://commons.wikimedia.org/wiki/Special:FilePath/Ada.jpg"), Text("schema:creditText", "Wikidata")};
	dataset.entities.push_back(person);
	Entity institution;
	institution.id = "03DMJS5M7PM22";
	institution.mimeType = "entity/x-vnd.sen-labs.entity.institution";
	institution.fileName = "Cambridge";
	institution.picture = true;		// (a logo that is stored, with nothing said of it)
	dataset.entities.push_back(institution);
	Entity paper;
	paper.id = "03DMJS5M7PM23";
	paper.mimeType = "application/pdf";
	paper.fileName = "Notes.pdf";
	paper.content = "urn:sha256:00";
	dataset.entities.push_back(paper);

	Gaps gaps;
	const std::string text = AttributionText(dataset, &gaps);
	CHECK_EQ(gaps.pictures, static_cast<size_t>(2));
	CHECK_EQ(gaps.files, static_cast<size_t>(1));
	CHECK(text.find("# Attribution: History") == 0);
	CHECK(text.find("Shared by: not stated") != std::string::npos);
	CHECK(text.find("Ada \\| Lovelace") != std::string::npos);
	CHECK(text.find("Pictures without a recorded licence: 2.") != std::string::npos);
	CHECK(text.find("Wikimedia Commons") != std::string::npos);
	CHECK(RightsOf(dataset, person).empty());

	// who shared something before is named, a plugin that made something is not
	dataset.entities[0].attributes.push_back(Text("prov:wasAttributedTo", "application/x-vnd.sen-plugin.sen-labs.pdf-extractor"));
	CHECK(AttributionText(dataset).find("that were shared by") == std::string::npos);
	dataset.entities[1].attributes.push_back(Text("prov:wasAttributedTo", "B. Earlier"));
	CHECK(AttributionText(dataset).find("that were shared by: B. Earlier\n") != std::string::npos);
	dataset.entities[0].attributes.pop_back();
	dataset.entities[1].attributes.pop_back();

	dataset.creator = "A. Sharer";
	dataset.license = "https://creativecommons.org/licenses/by/4.0/";
	dataset.entities[0].attributes.push_back(Text("schema:license", "CC BY-SA 4.0"));
	AttributionText(dataset, &gaps);
	CHECK_EQ(gaps.pictures, static_cast<size_t>(1));
	CHECK(AttributionText(dataset).find("[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)") != std::string::npos);
	CHECK_STR(RightsOf(dataset, dataset.entities[0]), "Shared by A. Sharer under CC BY 4.0. Data from Wikidata (CC0 1.0), Wikimedia Commons stays under its own terms.");
}

TEST(ALinkThatIsWrittenAsAnIriIsAValue)
{
	std::vector<sen::rdf::Quad> quads;
	ParseNQuads("<urn:sen:03DMJS5M7PM21> <https://sen-labs.org/ns/sen#mimeType> \"entity/x-vnd.sen-labs.entity.person\" .\n"
		"<urn:sen:03DMJS5M7PM21> <https://schema.org/sameAs> <https://orcid.org/0000-0001-2345-6789> .\n", &quads);
	const Dataset back = FromQuads(quads);
	CHECK_EQ(back.entities.size(), static_cast<size_t>(1));
	if (back.entities.size() != 1)
		return;
	const Property* sameAs = Find(back.entities[0].attributes, "schema:sameAs");
	CHECK(sameAs != nullptr);
	if (sameAs != nullptr)
		CHECK_STR(sameAs->value.text, "https://orcid.org/0000-0001-2345-6789");
}

TEST_MAIN()
