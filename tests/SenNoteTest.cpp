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

TEST(PropertiesAreListedInOrder)
{
	const auto properties = Properties("---\n# a comment\nTitle: \"A: day\"\ntags:\n  - one\n  - two\nkeywords: [c, d]\nnested:\n  key: value\nmood:\n---\n");
	CHECK_EQ(properties.size(), 5u);
	CHECK_STR(properties[0].key, "Title");
	CHECK_STR(properties[0].value, "A: day");
	CHECK_STR(properties[1].value, "one, two");
	CHECK_STR(properties[2].value, "c, d");
	CHECK(!properties[3].editable);
	CHECK_STR(properties[4].value, "");
}

TEST(SetPropertyChangesOnlyItsKey)
{
	const std::string front = "---\n# mine\ntitle: One\ntags:\n  - a\nmood: good\n---\n";
	CHECK_STR(SetProperty(front, "TITLE", "Two: the day"), "---\n# mine\ntitle: \"Two: the day\"\ntags:\n  - a\nmood: good\n---\n");
	CHECK_STR(SetProperty(front, "tags", "a, #b, A"), "---\n# mine\ntitle: One\ntags: [a, b]\nmood: good\n---\n");
	CHECK_STR(SetProperty(front, "weather", "rain"), "---\n# mine\ntitle: One\ntags:\n  - a\nmood: good\nweather: rain\n---\n");
	CHECK_STR(SetProperty("", "mood", ""), "---\nmood:\n---\n");
	CHECK_STR(SetProperty("", "temperature", "-3"), "---\ntemperature: -3\n---\n");
	CHECK_STR(SetProperty("", "quote", "\"yes\" I said"), "---\nquote: '\"yes\" I said'\n---\n");
	// (what is no key is refused)
	CHECK_STR(SetProperty(front, "a:b", "x"), front);
	CHECK_STR(SetProperty(front, "  ", "x"), front);
}

TEST(RemoveAndRenameProperty)
{
	const std::string front = "---\ntitle: One\ntags:\n- a\n- b\n---\n";
	CHECK_STR(RemoveProperty(front, "tags"), "---\ntitle: One\n---\n");
	CHECK_STR(RemoveProperty(RemoveProperty(front, "tags"), "title"), "");
	CHECK_STR(RenameProperty(front, "tags", "keywords"), "---\ntitle: One\nkeywords:\n- a\n- b\n---\n");
	CHECK_STR(RenameProperty(front, "tags", "Title"), front);
	CHECK_STR(RenameProperty(front, "none", "x"), front);
}


TEST(AKeyMayHaveAColon)
{
	const std::string front = "---\nprov:used: \"https://example.org/a\"\nsimple:value\n---\n";
	CHECK_STR(Fields(front).at("prov:used").at(0), "https://example.org/a");
	CHECK_STR(Fields(front).at("simple").at(0), "value");
	CHECK_STR(Properties(front)[0].key, "prov:used");
	CHECK_STR(Properties(front)[0].value, "https://example.org/a");
	CHECK(HasProperty(front, "prov:used"));
	CHECK(!HasProperty(RemoveProperty(front, "prov:used"), "prov:used"));
}


TEST_MAIN()
