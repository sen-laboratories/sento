/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenRdf.h: terms, the names of attributes as IRIs and N-Quads. Plain C++, no Haiku API. */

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

TEST_MAIN()
