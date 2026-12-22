/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenRdf.h: terms, the names of attributes as IRIs and N-Quads. Plain C++, no Haiku API. */

#include <algorithm>
#include "TestHarness.h"
#include "../src/cpp/include/SenRdf.h"

using namespace sen::rdf;

static Quad
Statement(const Term& s, const char* p, const Term& o, const Term& g = Term{Kind::kIri, "", "", ""})
{
	Quad quad = MakeQuad(s, Iri(p), o);
	quad.graph = g;
	return quad;
}

TEST(WriteTheKindsOfTerms)
{
	CHECK_STR(WriteNQuad(Statement(Iri("urn:sen:A"), "http://purl.org/dc/elements/1.1/title", Literal("Dune"))),
		"<urn:sen:A> <http://purl.org/dc/elements/1.1/title> \"Dune\" .");
	CHECK_STR(WriteNQuad(Statement(Iri("urn:sen:A"), "https://schema.org/numberOfPages", Typed("412", std::string(ns::kXsd) + "integer"))),
		"<urn:sen:A> <https://schema.org/numberOfPages> \"412\"^^<http://www.w3.org/2001/XMLSchema#integer> .");
	CHECK_STR(WriteNQuad(Statement(Blank("b1"), "urn:p", Language("Sand", "de"))), "_:b1 <urn:p> \"Sand\"@de .");
	CHECK_STR(WriteNQuad(Statement(Iri("urn:s"), "urn:p", Iri("urn:o"), Iri("urn:g"))), "<urn:s> <urn:p> <urn:o> <urn:g> .");
	// a plain literal and xsd:string are one thing
	CHECK(Typed("x", std::string(ns::kXsd) + "string") == Literal("x"));
}

TEST(EscapesInLiterals)
{
	CHECK_STR(WriteNQuad(Statement(Iri("urn:s"), "urn:p", Literal("say \"hi\"\nnew line\ttab\\ \r"))),
		"<urn:s> <urn:p> \"say \\\"hi\\\"\\nnew line\\ttab\\\\ \\r\" .");
	CHECK_STR(WriteNQuad(Statement(Iri("urn:s"), "urn:p", Literal(std::string("a") + '\x01' + "b"))), "<urn:s> <urn:p> \"a\\u0001b\" .");
	// UTF-8 stays as it is
	CHECK_STR(WriteNQuad(Statement(Iri("urn:s"), "urn:p", Literal("Ärger, 橋"))), "<urn:s> <urn:p> \"Ärger, 橋\" .");
	// an IRI has no blank, no angle bracket
	CHECK_STR(WriteNQuad(Statement(Iri("urn:a b<c>"), "urn:p", Iri("urn:o"))), "<urn:a\\u0020b\\u003Cc\\u003E> <urn:p> <urn:o> .");
}

TEST(ReadWhatWasWritten)
{
	const std::vector<Quad> quads = {
		Statement(Iri("urn:sen:A"), "http://purl.org/dc/elements/1.1/title", Literal("Say \"hi\"\n\\ end \t")),
		Statement(Iri("urn:sen:A"), "https://schema.org/numberOfPages", Typed("412", std::string(ns::kXsd) + "integer")),
		Statement(Blank("b1"), "urn:p", Language("Sand", "de-AT")),
		Statement(Iri("urn:s"), "urn:p", Iri("urn:o"), Iri("urn:g")),
		Statement(Iri("urn:s"), "urn:p", Literal(std::string("a") + '\x01' + "b ä 橋 😀")),
		Statement(Iri("urn:a b<c>"), "urn:p", Blank("x.y")),
	};
	std::vector<Quad> back;
	std::string error;
	CHECK_EQ(ParseNQuads(WriteNQuads(quads), &back, &error), static_cast<size_t>(0));
	CHECK_EQ(back.size(), quads.size());
	for (size_t i = 0; i < back.size() && i < quads.size(); i++)
		CHECK(back[i] == quads[i]);
}

TEST(ReadForeignNQuads)
{
	std::vector<Quad> quads;
	std::string error;
	const std::string text =
		"# a comment\n"
		"\n"
		"<http://example.org/a> <http://example.org/p> \"x\"^^<http://www.w3.org/2001/XMLSchema#string> .\n"
		"<http://example.org/a>\t<http://example.org/p>\t\"\\u00E4\\U0001F600\"   .   # trailing comment\n"
		"_:n1 <http://example.org/p> <http://example.org/b> <http://example.org/g> .\r\n";
	CHECK_EQ(ParseNQuads(text, &quads, &error), static_cast<size_t>(0));
	CHECK_EQ(quads.size(), static_cast<size_t>(3));
	CHECK(quads[0].object == Literal("x"));
	CHECK_STR(quads[1].object.value, "ä😀");
	CHECK(quads[2].subject == Blank("n1"));
	CHECK(quads[2].graph == Iri("http://example.org/g"));
}

TEST(BadLinesAreSkippedAndNamed)
{
	std::vector<Quad> quads;
	std::string error;
	const std::string text =
		"<urn:a> <urn:p> \"ok\" .\n"
		"<urn:a> <urn:p> \"no dot\"\n"
		"<urn:a> \"literal predicate\" <urn:o> .\n"
		"<urn:a> <urn:p> \"bad \\q escape\" .\n"
		"<urn:a> <urn:p> \"unterminated .\n"
		"<urn:a> <urn:p> <urn:o> .\n";
	CHECK_EQ(ParseNQuads(text, &quads, &error), static_cast<size_t>(4));
	CHECK_EQ(quads.size(), static_cast<size_t>(2));
	CHECK_STR(error, "line 2: the statement does not end with a dot");
}

TEST(AttributeNamesAndTheirIris)
{
	CHECK_STR(Expand("dc:title"), "http://purl.org/dc/elements/1.1/title");
	CHECK_STR(Expand("schema:isbn"), "https://schema.org/isbn");
	CHECK_STR(Expand("SEN:annotations"), "https://sen-labs.org/ns/sen#annotations");
	CHECK_STR(Expand("Media:Thumbnail"), "https://sen-labs.org/ns/attr/Media:Thumbnail");
	CHECK_STR(Expand("PDF:Title"), "https://sen-labs.org/ns/attr/PDF:Title");
	CHECK_STR(Expand("with space"), "https://sen-labs.org/ns/attr/with%20space");

	// every name has one IRI, and the IRI gives the name back
	const char* const names[] = {"dc:title", "dcterms:isPartOf", "schema:numberOfPages", "oa:hasTarget", "prov:wasAttributedTo", "SEN:annotations", "SEN:REL:Label",
		"Media:Thumbnail", "PDF:Title", "toji:viewState", "with space", "META:keyword", "foaf:name", "bf:hasDerivative"};
	for (const char* name : names)
		CHECK_STR(Compact(Expand(name)), name);

	CHECK_STR(Compact("http://example.org/unknown"), "");
	CHECK_STR(Compact("http://purl.org/dc/elements/1.1/"), "");
}

TEST(JsonLdRoundTrip)
{
	std::vector<Quad> quads;
	const Term book = Iri("urn:sen:01ABC");
	quads.push_back(MakeQuad(book, Iri(std::string(ns::kRdf) + "type"), Iri(std::string(ns::kSen) + "Entity")));
	quads.push_back(MakeQuad(book, Iri("http://purl.org/dc/elements/1.1/title"), Literal("A \"quoted\"\ntitle \xC3\xA4 \x01")));
	quads.push_back(MakeQuad(book, Iri("http://purl.org/dc/elements/1.1/title"), Language("Titel", "DE")));
	quads.push_back(MakeQuad(book, Iri("https://schema.org/numberOfPages"), Typed("12", std::string(ns::kXsd) + "integer")));
	quads.push_back(MakeQuad(book, Iri("https://schema.org/author"), Iri("urn:sen:02DEF")));
	quads.push_back(MakeQuad(book, Iri("https://sen-labs.org/ns/attr/SEN:odd name"), Blank("b1")));
	quads.push_back(MakeQuad(Blank("b1"), Iri("http://example.org/p"), Literal("")));
	Quad inGraph = MakeQuad(book, Iri("http://example.org/q"), Literal("in a graph"));
	inGraph.graph = Iri("urn:sen:graph:1");
	quads.push_back(inGraph);

	const std::string text = WriteJsonLd(quads);
	CHECK(LooksLikeJson(text));
	CHECK(text.find("\"dc\": \"http://purl.org/dc/elements/1.1/\"") != std::string::npos);
	CHECK(text.find("\"dc:title\"") != std::string::npos);
	CHECK(text.find("\"schema:numberOfPages\"") != std::string::npos);
	CHECK(!LooksLikeJson("<urn:a> <urn:b> \"c\" ."));

	std::vector<Quad> back;
	std::string error;
	CHECK_EQ(ParseJsonLd(text, &back, &error), 0);
	std::sort(quads.begin(), quads.end());
	std::sort(back.begin(), back.end());
	CHECK_EQ(back.size(), quads.size());
	for (size_t i = 0; i < quads.size() && i < back.size(); i++)
		CHECK(back[i] == quads[i]);
}

TEST(ReadForeignJsonLd)
{
	const std::string text = "{\"@context\": {\"@vocab\": \"https://schema.org/\", \"dc\": \"http://purl.org/dc/elements/1.1/\"},"
		"\"@id\": \"http://example.org/a\", \"@type\": \"Book\", \"name\": \"Hamlet\", \"dc:date\": 1603, \"inStock\": true,"
		"\"author\": {\"@id\": \"http://example.org/w\", \"name\": \"W. S.\"}, \"publisher\": {\"name\": \"Anon\"},"
		"\"about\": [{\"@id\": \"http://example.org/x\"}, \"plain\"], \"@reverse\": {}}";
	std::vector<Quad> quads;
	std::string error;
	CHECK_EQ(ParseJsonLd(text, &quads, &error), 1);	// (@reverse is left out)
	bool type = false, name = false, date = false, flag = false, authorName = false, blankName = false, about = false;
	for (const Quad& quad : quads) {
		if (quad.predicate.value == std::string(ns::kRdf) + "type" && quad.object.value == "https://schema.org/Book") type = true;
		if (quad.subject.value == "http://example.org/a" && quad.predicate.value == "https://schema.org/name" && quad.object == Literal("Hamlet")) name = true;
		if (quad.predicate.value == "http://purl.org/dc/elements/1.1/date" && quad.object == Typed("1603", std::string(ns::kXsd) + "integer")) date = true;
		if (quad.object == Typed("true", std::string(ns::kXsd) + "boolean")) flag = true;
		if (quad.subject.value == "http://example.org/w" && quad.object == Literal("W. S.")) authorName = true;
		if (quad.subject.kind == Kind::kBlank && quad.object == Literal("Anon")) blankName = true;
		if (quad.predicate.value == "https://schema.org/about" && quad.object == Iri("http://example.org/x")) about = true;
	}
	CHECK(type && name && date && flag && authorName && blankName && about);

	// an array of nodes without a context, and a document that is no JSON
	quads.clear();
	CHECK_EQ(ParseJsonLd("[{\"@id\": \"urn:a\", \"http://example.org/p\": [\"x\", \"y\"]}]", &quads, &error), 0);
	CHECK_EQ(quads.size(), static_cast<size_t>(2));
	CHECK_EQ(ParseJsonLd("{\"@id\": ", &quads, &error), -1);
	CHECK(!error.empty());
}

TEST(OtherSpellingsOfANamespaceAreRead)
{
	CHECK_STR(Compact("http://schema.org/name"), "schema:name");
	CHECK_STR(Compact("https://xmlns.com/foaf/0.1/name"), "foaf:name");
	CHECK_STR(Compact("https://purl.org/dc/terms/title"), "dcterms:title");
	CHECK_STR(Expand("schema:name"), "https://schema.org/name");
}

TEST(TheContextOfJsonLdSaysWhatAValueIs)
{
	std::vector<Quad> quads;
	std::string error;
	CHECK_EQ(ParseJsonLd(R"({"@context": {"a": "urn:a:", "b": "a:b/", "link": {"@id": "b:link", "@type": "@id"}, "day": {"@id": "urn:day", "@type": "http://www.w3.org/2001/XMLSchema#date"}},
		"@id": "urn:s", "link": ["urn:o1", "a:o2"], "day": "2026-12-22", "a:list": {"@list": ["x", "y"]}, "a:set": {"@set": ["z"]}})", &quads, &error), 0);
	CHECK_EQ(quads.size(), static_cast<size_t>(6));
	if (quads.size() != 6)
		return;
	CHECK(quads[0] == Statement(Iri("urn:s"), "urn:a:b/link", Iri("urn:o1")));
	CHECK(quads[1] == Statement(Iri("urn:s"), "urn:a:b/link", Iri("urn:a:o2")));
	CHECK(quads[2] == Statement(Iri("urn:s"), "urn:day", Typed("2026-12-22", "http://www.w3.org/2001/XMLSchema#date")));
	CHECK(quads[3] == Statement(Iri("urn:s"), "urn:a:list", Literal("x")));
	CHECK(quads[5] == Statement(Iri("urn:s"), "urn:a:set", Literal("z")));
}

TEST_MAIN()
