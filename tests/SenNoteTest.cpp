/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenNote.h (front matter and tags of a Markdown note). Plain C++, no Haiku API: runs on Linux, macOS and Haiku. */

#include <string>
#include <vector>

#include "TestHarness.h"
#include "../src/cpp/include/SenNote.h"

using namespace sen::note;

TEST(SplitKeepsTheTextExactly)
{
	const std::string text = "---\r\ndate: 2026-12-12\r\ntags: [a, b]\r\n---\r\n# Title\r\n\r\nText\r\n";
	const Document document = Split(text);
	CHECK_STR(document.front, "---\r\ndate: 2026-12-12\r\ntags: [a, b]\r\n---\r\n");
	CHECK_STR(document.body, "# Title\r\n\r\nText\r\n");
	CHECK_STR(Join(document), text);
}

TEST(SplitWithoutFrontMatter)
{
	CHECK_STR(Split("# Title\n---\nmore\n").front, "");
	CHECK_STR(Split("---\nonly a rule, never closed\n").body, "---\nonly a rule, never closed\n");
	CHECK_STR(Split("").body, "");
	// (a byte order mark does not hide it)
	CHECK_STR(Split("\xEF\xBB\xBF---\ntitle: x\n...\nbody").body, "body");
}

TEST(FieldsReadsValuesAndLists)
{
	const auto fields = Fields("---\nTitle: \"A: day\"\ntags:\n  - one\n  - 'two'\nkeywords: [c, d]\nnested:\n  key: value\nempty:\n# a comment\n---\n");
	CHECK_STR(fields.at("title").at(0), "A: day");
	CHECK_EQ(fields.at("tags").size(), 2u);
	CHECK_STR(fields.at("tags").at(1), "two");
	CHECK_EQ(fields.at("keywords").size(), 2u);
	CHECK(fields.at("empty").empty());
	CHECK(fields.count("key") == 0);
}

TEST(TagsAreTrimmedAndNotTwice)
{
	const std::vector<std::string> tags = SplitTags(" #Haiku, sen ,, SEN, haiku , knowledge graph ");
	CHECK_EQ(tags.size(), 3u);
	CHECK_STR(JoinTags(tags), "Haiku, sen, knowledge graph");
	CHECK(SplitTags("").empty());
}

TEST_MAIN()
