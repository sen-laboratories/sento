/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenNote.h (front matter and tags of a Markdown note). Plain C++, no Haiku API: runs on Linux, macOS and Haiku. */

#include <string>
#include <vector>

#include "TestHarness.h"
#include "../src/cpp/include/SenNoteStyle.h"
#include "../src/cpp/include/SenNoteTemplates.h"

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


TEST(Templates)
{
	CHECK_STR(TemplateLabel("log-productivity.md"), "Log productivity");
	CHECK_STR(TemplateLabel("my_week.md"), "My week");
	const std::string settings = "templates = week.md, -plan-day.md, ../x.md\ndefault_template = week.md # mine\n";
	CHECK_STR(TemplateListLine(ParseTemplateList(SettingValue(settings, "templates"))), "week.md, -plan-day.md");
	CHECK_STR(SettingValue(settings, "default_template"), "week.md");
	CHECK_STR(SettingValue(settings, "file_name"), "");
	const Template reflection = TemplateOf("r.md", "---\nkind: reflection\ndescription: \"For evenings\"\n---\n# x\n");
	CHECK_STR(reflection.kind, "reflection");
	CHECK_STR(reflection.description, "For evenings");
	CHECK_STR(TemplateOf("n.md", "# x\n").kind, "log");
	CHECK_STR(TemplateOf("s.md", "---\nkind: spark\n---\n").kind, "spark");
	CHECK_STR(TemplateFileFor("spark"), "creative-thought.md");

	std::vector<Template> templates = {reflection, TemplateOf("l.md", "# x\n")};
	templates[0].use = templates[1].use = true;
	// (the one that is set, else the first log in use, else the first in use)
	CHECK_STR(DefaultTemplateName(templates, "r.md"), "r.md");
	CHECK_STR(DefaultTemplateName(templates, "gone.md"), "l.md");
	templates[1].use = false;
	CHECK_STR(DefaultTemplateName(templates, ""), "r.md");
	CHECK_STR(DefaultTemplateName({}, ""), "");
}


TEST_MAIN()

TEST(StyleOfFrontMatter)
{
	const Style flow = StyleOf("---\ntitle: x\nstyle: { font: \"Courier Prime\", size: 13, background: \"#fbf7ee\" }\n---\n");
	CHECK_STR(flow.font, "Courier Prime");
	CHECK(flow.size == 13);
	CHECK_STR(flow.background, "#fbf7ee");
	const Style block = StyleOf("---\nstyle:\n  font: Inter, Display\n  face: Italic\n  size: 400\n  background: red\nkind: log\n---\n");
	CHECK_STR(block.font, "Inter, Display");
	CHECK_STR(block.face, "Italic");
	CHECK(block.size == 0);
	CHECK_STR(block.background, "");
	// (an editor of properties may quote the whole of it)
	CHECK_STR(StyleOf("---\nstyle: '{ font: \"Lekton\" }'\n---\n").font, "Lekton");
	CHECK(StyleOf("---\ntitle: x\n---\n").IsEmpty());
	CHECK(StyleOf("").IsEmpty());
}

TEST(SetStyleChangesOnlyItsLine)
{
	Style style;
	style.font = "Patrick Hand";
	style.size = 16;
	const std::string front = "---\ntitle: x\nstyle:\n  font: Inter\nkind: log\n---\n";
	CHECK_STR(SetStyle(front, style), "---\ntitle: x\nstyle: { font: \"Patrick Hand\", size: 16 }\nkind: log\n---\n");
	CHECK_STR(SetStyle(front, Style()), "---\ntitle: x\nkind: log\n---\n");
	CHECK(StyleOf(SetStyle("", style)) == style);
	CHECK_STR(SetStyle("", Style()), "");
}

TEST(TemplateRulesRoundTrip)
{
	const std::vector<TemplateRule> rules = ParseTemplateRules("plan-day.md|morning|| ;; log.md|sometimes|Work|Vienna ;; |day|| ;; ../x.md|||");
	CHECK(rules.size() == 2);
	CHECK_STR(rules[1].when, "");
	CHECK_STR(TemplateRulesLine(rules), "plan-day.md|morning|| ;; log.md||Work|Vienna");

	// the rules that the journal starts with, until the settings say something about them
	CHECK(TemplateRulesOf("front_matter = yes\n").size() == 4);
	CHECK(TemplateRulesOf("rules =\n").empty());
	CHECK_STR(TemplateRulesLine(TemplateRulesOf("")),
		"plan-day.md|morning|| ;; log-productivity.md|day|| ;; reflection-evening.md|evening|| ;; creative-thought.md|||");
}

TEST(FirstRuleThatFitsWins)
{
	std::vector<Template> templates(3);
	templates[0].name = "plan.md";
	templates[1].name = "log.md";
	templates[2].name = "evening.md";
	const std::vector<TemplateRule> rules = ParseTemplateRules(
		"gone.md||| ;; log.md||Work|AT ;; plan.md|morning|| ;; evening.md|night||");
	Moment moment;
	moment.hour = 5;
	moment.context = "default";
	moment.country = "AT";
	CHECK_STR(TemplateByRules(rules, templates, moment), "plan.md");
	moment.hour = 11;
	CHECK_STR(TemplateByRules(rules, templates, moment), "");
	moment.hour = 2;
	CHECK_STR(TemplateByRules(rules, templates, moment), "evening.md");
	moment.context = "work";
	CHECK_STR(TemplateByRules(rules, templates, moment), "log.md");
	moment.placeKnown = false;
	bool unsure = false;
	CHECK_STR(TemplateByRules(rules, templates, moment, &unsure), "");
	CHECK(unsure);
}
