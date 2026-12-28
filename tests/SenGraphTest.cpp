/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */

/** Tests of SenGraph.h: the graph of the objects of SEN, its layout and its SVG. Plain C++, no Haiku API. */

#include <algorithm>
#include <chrono>
#include <cstdlib>

#include "TestHarness.h"
#include "../src/cpp/include/SenGraph.h"

using namespace sen::graph;

static float Distance(const Graph& graph, int a, int b)
{
	const Node& first = graph.Nodes()[a];
	const Node& second = graph.Nodes()[b];
	return std::sqrt((first.x - second.x) * (first.x - second.x) + (first.y - second.y) * (first.y - second.y));
}

TEST(NodesAreUniqueById)
{
	Graph graph;
	CHECK_EQ(graph.AddNode("A", "Anna", "person"), 0);
	CHECK_EQ(graph.AddNode("B", "Ben", "person"), 1);
	CHECK_EQ(graph.AddNode("A", "other name", "x"), 0);
	CHECK_EQ(graph.Nodes().size(), 2u);
	CHECK_STR(graph.Nodes()[0].label, "Anna");
	CHECK_EQ(graph.IndexOf("B"), 1);
	CHECK_EQ(graph.IndexOf("Z"), -1);
}

TEST(EdgesNeedNodesAndAreNoLoops)
{
	Graph graph;
	graph.AddNode("A", "Anna", "person");
	graph.AddNode("B", "Ben", "person");
	CHECK(!graph.AddEdge("A", "Z", "knows", "knows"));
	CHECK(!graph.AddEdge("Z", "A", "knows", "knows"));
	CHECK(!graph.AddEdge("A", "A", "knows", "knows"));
	CHECK(graph.AddEdge("A", "B", "knows", "knows"));
	CHECK(graph.AddEdge("A", "B", "knows", "knows"));	// the same direction again: it is there
	CHECK_EQ(graph.Edges().size(), 1u);
}

TEST(TheOppositeDirectionIsTheSameEdge)
{
	Graph graph;
	graph.AddNode("A", "Anna", "person");
	graph.AddNode("B", "Ben", "person");
	graph.AddEdge("A", "B", "parent of", "family");
	graph.AddEdge("B", "A", "child of", "family");
	CHECK_EQ(graph.Edges().size(), 1u);
	CHECK(graph.Edges()[0].reciprocal);
	CHECK_STR(graph.Edges()[0].label, "parent of");
	CHECK_STR(graph.Edges()[0].inverseLabel, "child of");
}

TEST(ConnectedKeepsWhatHasEdges)
{
	Graph graph;
	for (const char* id : {"A", "B", "C", "D", "E"})
		graph.AddNode(id, id, "g");
	graph.AddEdge("A", "B", "x", "t");
	graph.AddEdge("C", "D", "in", "association", true);	// meta
	Graph all = graph.Connected(true);
	CHECK_EQ(all.Nodes().size(), 4u);
	CHECK_EQ(all.Edges().size(), 2u);
	Graph noMeta = graph.Connected(false);
	CHECK_EQ(noMeta.Nodes().size(), 2u);
	CHECK_EQ(noMeta.Edges().size(), 1u);
	CHECK_STR(noMeta.Nodes()[noMeta.Edges()[0].to].id, "B");
}

TEST(FilteredKeepsWhatIsWanted)
{
	Graph graph;
	for (const char* id : {"A", "B", "C", "D", "E"})
		graph.AddNode(id, id, "g");
	graph.AddEdge("A", "B", "x", "t");
	graph.AddEdge("C", "D", "in", "association", true);
	Graph everything = graph.Filtered(true, true);
	CHECK_EQ(everything.Nodes().size(), 5u);
	CHECK_EQ(everything.Edges().size(), 2u);
	Graph withoutMeta = graph.Filtered(false, true);	// C and D stay, as nodes without an edge
	CHECK_EQ(withoutMeta.Nodes().size(), 5u);
	CHECK_EQ(withoutMeta.Edges().size(), 1u);
	CHECK(graph.Filtered(false, false).IndexOf("C") < 0);
	CHECK(graph.Filtered(true, false).IndexOf("C") >= 0);
	CHECK(graph.Filtered(true, false).IndexOf("E") < 0);
}

TEST(WithLevelsKeepsWhatIsAllowed)
{
	Graph graph;
	for (const char* id : {"A", "B", "C", "D"})
		graph.AddNode(id, id, "g");
	graph.Nodes()[2].access = 1;	// C is restricted
	graph.Nodes()[3].access = 2;	// D is private
	graph.AddEdge("A", "B", "x", "t", false, 1);	// a restricted relation between public things
	graph.AddEdge("A", "C", "x", "t");
	graph.AddEdge("A", "D", "x", "t");
	Graph open = graph.WithLevels(1u << 0);
	CHECK_EQ(open.Nodes().size(), 2u);
	CHECK_EQ(open.Edges().size(), 0u);
	Graph more = graph.WithLevels((1u << 0) | (1u << 1));
	CHECK_EQ(more.Nodes().size(), 3u);
	CHECK_EQ(more.Edges().size(), 2u);
	CHECK_EQ(graph.WithLevels(7u).Edges().size(), 3u);
	// of the two directions of a relation, the one that holds back more counts
	Graph both;
	both.AddNode("A", "A", "g");
	both.AddNode("B", "B", "g");
	both.AddEdge("A", "B", "x", "t", false, 0);
	both.AddEdge("B", "A", "y", "t", false, 2);
	CHECK_EQ(both.WithLevels((1u << 0) | (1u << 1)).Edges().size(), 0u);
}

TEST(OntologiesCanBeLeftOut)
{
	Graph graph;
	graph.AddNode("P", "Person", "g");
	graph.AddNode("Q", "Other", "g");
	graph.AddNode("R", "Alone", "g");
	graph.AddNode("O", "people", "ontology", true);
	graph.AddEdge("O", "P", "defines", "dependency");
	graph.AddEdge("P", "Q", "knows", "friend");

	// everything is there by default, and the flag is kept
	Graph everything = graph.Filtered(true, true);
	CHECK_EQ(everything.Nodes().size(), 4u);
	CHECK_EQ(everything.Edges().size(), 2u);
	CHECK(everything.Nodes()[everything.IndexOf("O")].ontology);
	CHECK(!everything.Nodes()[everything.IndexOf("P")].ontology);

	// without the ontologies: the node and its relations are gone, the others stay as they are
	Graph without = graph.Filtered(true, true, false);
	CHECK_EQ(without.Nodes().size(), 3u);
	CHECK(without.IndexOf("O") < 0);
	CHECK_EQ(without.Edges().size(), 1u);
	CHECK(without.IndexOf("P") >= 0);

	// a node that was only connected to an ontology is without relations then
	graph.AddNode("S", "Only in the ontology", "g");
	graph.AddEdge("O", "S", "defines", "dependency");
	CHECK(graph.Filtered(true, false, true).IndexOf("S") >= 0);
	CHECK(graph.Filtered(true, false, false).IndexOf("S") < 0);
	CHECK(graph.Filtered(true, true, false).IndexOf("S") >= 0);
	CHECK(graph.Filtered(true, true, false).IndexOf("O") < 0);	// (the ontology is out even if the unconnected are wanted)
}

TEST(LayoutIsTheSameEveryTime)
{
	auto make = [] {
		Graph graph;
		for (int i = 0; i < 30; i++)
			graph.AddNode("n" + std::to_string(i), "n", "g");
		for (int i = 1; i < 30; i++)
			graph.AddEdge("n" + std::to_string(i), "n" + std::to_string(i / 2), "to", "t");
		return graph;
	};
	Graph first = make(), second = make();
	first.Layout();
	second.Layout();
	for (size_t i = 0; i < first.Nodes().size(); i++) {
		CHECK(first.Nodes()[i].x == second.Nodes()[i].x);
		CHECK(first.Nodes()[i].y == second.Nodes()[i].y);
		CHECK(first.Nodes()[i].x >= 0 && first.Nodes()[i].y >= 0);
	}
	CHECK_EQ(first.Nodes()[1].degree, 3);	// n1: its parent n0 and its children n2 and n3
}

TEST(ConnectedNodesAreCloserThanOthers)
{
	// two chains of 6 nodes that have nothing to do with each other
	Graph graph;
	for (int i = 0; i < 12; i++)
		graph.AddNode("n" + std::to_string(i), "n", "g");
	for (int i = 0; i < 5; i++) {
		graph.AddEdge("n" + std::to_string(i), "n" + std::to_string(i + 1), "to", "t");
		graph.AddEdge("n" + std::to_string(6 + i), "n" + std::to_string(7 + i), "to", "t");
	}
	graph.Layout();
	float near = 0, far = 0;
	for (int i = 0; i < 5; i++) {
		near += Distance(graph, i, i + 1);
		near += Distance(graph, 6 + i, 7 + i);
	}
	near /= 10;
	for (int i = 0; i < 6; i++)
		far += Distance(graph, i, 6 + i);
	far /= 6;
	CHECK(near < far);
	// no two nodes in one place
	for (int i = 0; i < 12; i++)
		for (int j = i + 1; j < 12; j++)
			CHECK(Distance(graph, i, j) > 1.0f);
}

TEST(SeparatePartsAreLaidOutByThemselvesAndDoNotLookLikeAFrame)
{
	// twelve stars of different sizes that have nothing to do with each other (the types that the ontologies define)
	Graph graph;
	std::vector<std::vector<int>> stars;
	int total = 0;
	for (int s = 0; s < 12; s++) {
		const int leaves = 3 + (s * 5) % 9;
		const std::string hub = "hub" + std::to_string(s);
		graph.AddNode(hub, hub, "ontology");
		for (int l = 0; l < leaves; l++) {
			graph.AddNode(hub + "." + std::to_string(l), "leaf", "type");
			graph.AddEdge(hub, hub + "." + std::to_string(l), "defines", "dependency");
		}
		total += leaves + 1;
	}
	graph.Layout();

	float left, top, right, bottom;
	graph.Bounds(&left, &top, &right, &bottom);
	const float width = right - left, height = bottom - top;
	CHECK(width / height < 3.0f && height / width < 3.0f);

	// no node is on top of another, and a star holds together: its leaves are near their hub
	for (size_t i = 0; i < graph.Nodes().size(); i++)
		for (size_t j = i + 1; j < graph.Nodes().size(); j++)
			CHECK(Distance(graph, static_cast<int>(i), static_cast<int>(j)) > 3.0f);
	for (const Edge& edge : graph.Edges())
		CHECK(Distance(graph, edge.from, edge.to) < 0.5f * std::max(width, height));

	// the nodes of a star are closer to each other than to those of the next star
	float inside = 0, between = 0;
	int insideCount = 0, betweenCount = 0;
	for (const Edge& edge : graph.Edges()) {
		inside += Distance(graph, edge.from, edge.to);
		insideCount++;
	}
	for (int s = 0; s + 1 < 12; s++) {
		between += Distance(graph, graph.IndexOf("hub" + std::to_string(s)), graph.IndexOf("hub" + std::to_string(s + 1)));
		betweenCount++;
	}
	CHECK(inside / insideCount < between / betweenCount);
	(void)total;
}

TEST(OneNodeAndNoNode)
{
	Graph empty;
	empty.Layout();
	CHECK(empty.ToSvg().find("</svg>") != std::string::npos);
	Graph one;
	one.AddNode("A", "Anna", "person");
	one.Layout();
	CHECK_EQ(one.Nodes()[0].degree, 0);
	CHECK(one.Nodes()[0].x >= 0);
}

TEST(TheSvgHasWhatIsInTheGraph)
{
	Graph graph;
	graph.AddNode("A", "Anna <&> \"Co\"", "person");
	graph.AddNode("B", "Ben", "person");
	graph.AddNode("C", "Carl", "book");
	graph.AddEdge("A", "B", "parent of", "family");
	graph.AddEdge("B", "A", "child of", "family");
	graph.AddEdge("A", "C", "reads", "reading");
	graph.Layout();
	const std::string svg = graph.ToSvg();
	CHECK(svg.find("<svg ") == 0 || svg.find("<svg ") != std::string::npos);
	CHECK(svg.find("Anna &lt;&amp;&gt; &quot;Co&quot;") != std::string::npos);
	CHECK(svg.find("parent of / child of") != std::string::npos);
	CHECK(svg.find("reads") != std::string::npos);
	size_t arrows = 0;
	for (size_t at = svg.find("marker-end"); at != std::string::npos; at = svg.find("marker-end", at + 1))
		arrows++;
	CHECK_EQ(arrows, 1u);	// only the relation in one direction has an arrow
	size_t circles = 0;
	for (size_t at = svg.find("<circle"); at != std::string::npos; at = svg.find("<circle", at + 1))
		circles++;
	CHECK_EQ(circles, 3u);

	SvgOptions plain;
	plain.nodeLabels = false;
	plain.edgeLabels = false;
	// the halo of a name is a text of its own below it (paint-order is not known to every viewer: the stroke would lie over the letters)
	CHECK(svg.find("paint-order") == std::string::npos);
	size_t names = 0;
	for (size_t at = svg.find(">Ben</text>"); at != std::string::npos; at = svg.find(">Ben</text>", at + 1))
		names++;
	CHECK_EQ(names, 2u);	// the halo and the name
	CHECK(svg.find("font-weight=\"normal\"") != std::string::npos);

	SvgOptions dark;
	dark.dark = true;
	const std::string night = graph.ToSvg(dark);
	CHECK(night.find("#16181d") != std::string::npos);	// the dark background
	CHECK(svg.find("#16181d") == std::string::npos);
	CHECK(svg.find("#ffffff") != std::string::npos);
	const std::string small = graph.ToSvg(plain);
	CHECK(small.find("reads") == std::string::npos);
	CHECK(small.find(">Ben</text>") == std::string::npos);
}

static Graph Star()
{
	// a - b, a - c, a - d (the node a and its three), b - c (between two of them), e - f (apart)
	Graph graph;
	for (const char* id : {"a", "b", "c", "d", "e", "f"})
		graph.AddNode(id, std::string("node ") + id, "g");
	graph.AddEdge("a", "b", "x", "t");
	graph.AddEdge("a", "c", "x", "t");
	graph.AddEdge("a", "d", "x", "t");
	graph.AddEdge("b", "c", "y", "t");
	graph.AddEdge("e", "f", "z", "t");
	graph.Layout();
	return graph;
}

TEST(NeighborhoodIsTheNodeItsNeighboursAndItsOwnEdges)
{
	Graph graph = Star();
	Graph part = graph.Neighborhood(graph.IndexOf("a"));
	CHECK_EQ(part.Nodes().size(), 4u);	// a, b, c, d (not e and f)
	CHECK_EQ(part.Edges().size(), 3u);	// the three of a, not the one between b and c
	CHECK(part.IndexOf("e") < 0);
	// it looks as it does in the whole: the same places, the same sizes
	for (const Node& node : part.Nodes()) {
		const Node& whole = graph.Nodes()[graph.IndexOf(node.id)];
		CHECK(node.x == whole.x && node.y == whole.y);
		CHECK_EQ(node.degree, whole.degree);
	}
	CHECK_EQ(graph.Nodes()[graph.IndexOf("a")].degree, 3);
}

TEST(SubgraphOfAnEdgeHasItsTwoNodes)
{
	Graph graph = Star();
	Graph part = graph.Subgraph({}, {3});	// the edge between b and c
	CHECK_EQ(part.Nodes().size(), 2u);
	CHECK_EQ(part.Edges().size(), 1u);
}

TEST(TheSvgOfAViewIsWhatTheViewShows)
{
	Graph graph = Star();
	SvgOptions view;
	view.width = 800;
	view.height = 500;
	view.scale = 2;
	view.offsetX = 10;
	view.offsetY = 20;
	view.selectedNode = graph.IndexOf("a");
	std::vector<bool> nodeLabels(graph.Nodes().size(), false), edgeLabels(graph.Edges().size(), false);
	nodeLabels[graph.IndexOf("a")] = true;
	edgeLabels[0] = true;
	view.nodeLabelShown = &nodeLabels;
	view.edgeLabelShown = &edgeLabels;

	const std::string svg = graph.ToSvg(view);
	CHECK(svg.find("width=\"800\" height=\"500\"") != std::string::npos);
	CHECK(svg.find(">node a</text>") != std::string::npos);		// the name that the view shows
	CHECK(svg.find(">node b</text>") == std::string::npos);		// the names that it does not
	CHECK(svg.find("opacity=\"0.35\"") != std::string::npos);	// e and f are dimmed
	CHECK(svg.find("opacity=\"0.2\"") != std::string::npos);		// and so are the lines that are not the selected ones
	CHECK(svg.find("stroke=\"#000000\" stroke-width=\"2.0\"") != std::string::npos);	// the lines of the selected node
	CHECK(svg.find("marker-end=\"url(#arrow-strong)\"") == std::string::npos || svg.find("arrow-strong") != std::string::npos);

	// the picture of a selection alone: the lines are plain, only the node stands out
	SvgOptions alone = view;
	alone.emphasiseLines = false;
	const std::string only = graph.ToSvg(alone);
	CHECK(only.find("stroke-width=\"2.0\"") != std::string::npos);		// (the ring of the node)
	CHECK(only.find("stroke=\"#000000\" stroke-width=\"2.0\"/>") == std::string::npos);	// but no line
	CHECK(only.find("opacity=") == std::string::npos);

	// without a selection nothing is dimmed
	SvgOptions plain;
	plain.width = 800;
	plain.height = 500;
	const std::string flat = graph.ToSvg(plain);
	CHECK(flat.find("opacity=") == std::string::npos);

	// the places are those of the view: x * scale + offset
	const Node& a = graph.Nodes()[graph.IndexOf("a")];
	char expected[64];
	snprintf(expected, sizeof(expected), "cx=\"%.1f\" cy=\"%.1f\"", a.x * 2 + 10, a.y * 2 + 20);
	CHECK(svg.find(expected) != std::string::npos);
}

TEST(LongNamesAreCutLikeTheViewDoes)
{
	CHECK_STR(ShownName("short"), "short");
	CHECK_STR(ShownName("0123456789012345678901234567"), "0123456789012345678901234567");	// 28: as it is
	CHECK_STR(ShownName("01234567890123456789012345678"), std::string("012345678901234567890123456") + "\xE2\x80\xA6");	// 29: 27 and an ellipsis
	CHECK_STR(ShownName("\xC3\xA4\xC3\xB6\xC3\xBC"), "\xC3\xA4\xC3\xB6\xC3\xBC");	// characters, not bytes
}

TEST(TheSameGroupHasTheSameColour)
{
	Rgb a = GroupColor("entity/x-vnd.sen-labs.entity.person"), b = GroupColor("entity/x-vnd.sen-labs.entity.person");
	CHECK(a.r == b.r && a.g == b.g && a.b == b.b);
	Rgb c = GroupColor("application/pdf");
	CHECK(!(a.r == c.r && a.g == c.g && a.b == c.b));
}

TEST(ManyNodesAreLaidOutInAFewSeconds)
{
	Graph graph;
	const int count = 1500;
	for (int i = 0; i < count; i++)
		graph.AddNode("n" + std::to_string(i), "n" + std::to_string(i), "g" + std::to_string(i % 7));
	srand(7);
	for (int i = 1; i < count; i++)
		graph.AddEdge("n" + std::to_string(i), "n" + std::to_string(rand() % i), "to", "t");
	const auto start = std::chrono::steady_clock::now();
	graph.Layout();
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	printf("  (%d nodes laid out in %.2f s)\n", count, seconds);
	CHECK(seconds < 10);
}

TEST(PrivateThingsCanBeLeftOut)
{
	Graph graph;
	graph.AddNode("A", "Anna", "person");
	graph.AddNode("B", "Ben", "person");
	graph.AddNode("S", "Secret", "person");
	graph.AddNode("R", "Restricted", "person");
	graph.AddNode("L", "Lonely secret", "person");
	graph.Nodes()[graph.IndexOf("S")].access = 2;
	graph.Nodes()[graph.IndexOf("L")].access = 2;
	graph.Nodes()[graph.IndexOf("R")].access = 1;
	graph.AddEdge("A", "B", "knows", "relation/x");
	graph.AddEdge("A", "S", "knows", "relation/x");
	graph.AddEdge("A", "R", "knows", "relation/x");

	Graph all = graph.Filtered(true, true, true, true);
	CHECK(all.IndexOf("S") >= 0);
	CHECK_EQ(all.Edges().size(), 3u);
	CHECK_EQ(all.Nodes()[all.IndexOf("S")].access, 2);

	Graph open = graph.Filtered(true, true, true, false);
	CHECK(open.IndexOf("S") < 0);			// (and its relation with it)
	CHECK(open.IndexOf("L") < 0);			// (also where nodes without a relation are wanted)
	CHECK(open.IndexOf("R") >= 0);			// (restricted stays in the graph: its level only matters for exports)
	CHECK_EQ(open.Edges().size(), 2u);
	CHECK_EQ(open.Nodes()[open.IndexOf("R")].access, 1);

	// the default keeps what was there
	CHECK(graph.Filtered(true, true).IndexOf("S") >= 0);
	// a part of the graph keeps the level
	Graph part = graph.Subgraph({graph.IndexOf("S")}, {});
	CHECK_EQ(part.Nodes()[0].access, 2);
}

/** three papers that cite each other and a fourth, and two authors */
static Graph Papers()
{
	Graph graph;
	graph.AddNode("transformer", "Attention Is All You Need", "paper");
	graph.AddNode("bert", "BERT", "paper");
	graph.AddNode("gpt3", "GPT-3", "paper");
	graph.AddNode("elmo", "ELMo", "paper");
	graph.AddNode("vaswani", "Vaswani", "person");
	graph.AddNode("devlin", "Devlin", "person");
	graph.AddEdge("bert", "transformer", "cites", "citation");
	graph.AddEdge("gpt3", "transformer", "cites", "citation");
	graph.AddEdge("gpt3", "bert", "cites", "citation");
	graph.AddEdge("transformer", "vaswani", "written by", "authorship");
	graph.AddEdge("bert", "devlin", "written by", "authorship");
	return graph;
}

TEST(TheCircleHasAnArcForEachTypeTheLargestFirst)
{
	Graph graph = Papers();
	graph.Layout(LayoutKind::kCircular);
	const CircularGeometry& circle = graph.Circular();
	CHECK(circle.active);
	CHECK_EQ(circle.arcs.size(), 2u);
	CHECK_STR(circle.arcs[0].group, "paper");	// four papers, two persons
	CHECK_EQ(circle.arcs[0].count, 4);
	CHECK_STR(circle.arcs[1].group, "person");
	CHECK(circle.radius >= 160);
	CHECK(circle.arcs[0].endAngle < circle.arcs[1].startAngle);	// (a gap between them)
	for (const Node& node : graph.Nodes()) {
		CHECK(std::fabs(std::hypot(node.x - circle.centerX, node.y - circle.centerY) - circle.radius) < 0.1f);
		const CircularArc& arc = circle.arcs[node.arc];
		CHECK_STR(arc.group, node.group);
		CHECK(node.angle > arc.startAngle && node.angle < arc.endAngle);
	}
	CHECK_EQ(graph.Nodes()[graph.IndexOf("bert")].degree, 3);

	// the same graph gets the same circle
	Graph again = Papers();
	again.Layout(LayoutKind::kCircular);
	for (size_t i = 0; i < graph.Nodes().size(); i++)
		CHECK(graph.Nodes()[i].angle == again.Nodes()[i].angle);

	// a layout by forces has no circle
	graph.Layout(LayoutKind::kNeural);
	CHECK(!graph.Circular().active);
	CHECK_EQ(graph.Nodes()[0].arc, -1);
}

TEST(OneTypeIsPartedByWhatIsConnected)
{
	Graph graph;
	for (const char* id : {"a", "b", "c", "d", "e"})
		graph.AddNode(id, id, "paper");
	graph.AddEdge("a", "b", "cites", "c");
	graph.AddEdge("c", "d", "cites", "c");
	graph.AddEdge("d", "e", "cites", "c");
	graph.Layout(LayoutKind::kCircular);
	CHECK_EQ(graph.Circular().arcs.size(), 2u);
	CHECK_EQ(graph.Circular().arcs[0].count, 3);	// c, d, e
	CHECK_EQ(graph.Nodes()[graph.IndexOf("a")].arc, 1);
	CHECK(graph.LegendGroups().empty());	// one type: nothing to tell apart
}

TEST(LooseNodesShareOneArc)
{
	Graph graph;
	for (int i = 0; i < 40; i++)
		graph.AddNode("n" + std::to_string(i), "n" + std::to_string(i), "g");
	graph.AddEdge("n0", "n1", "x", "t");
	graph.Layout(LayoutKind::kCircular);
	CHECK_EQ(graph.Circular().arcs.size(), 2u);	// the pair, and the rest
	CHECK_EQ(graph.Circular().arcs[1].count, 38);
}

TEST(FewNodesOnTheCircle)
{
	Graph none;
	none.Layout(LayoutKind::kCircular);
	CHECK(!none.Circular().active);

	Graph one;
	one.AddNode("a", "a", "g");
	one.Layout(LayoutKind::kCircular);
	CHECK(!one.Circular().active);
	CHECK(one.Nodes()[0].x == 0 && one.Nodes()[0].y == 0);

	Graph two;
	two.AddNode("a", "a", "g");
	two.AddNode("b", "b", "h");
	two.AddEdge("a", "b", "x", "t");
	two.Layout(LayoutKind::kCircular);
	CHECK(two.Circular().active);
	CHECK(std::fabs(two.Circular().radius - 160) < 0.1f);
	CHECK(std::fabs(Distance(two, 0, 1) - 320) < 0.1f);	// opposite
}

TEST(TheOrderOnAnArcFollowsWhereTheNeighboursAre)
{
	// some persons and the paper of each, named so that the first order of the arcs is the same or the opposite: the curves do not have to cross
	for (int pairs : {2, 4, 9}) {
		for (bool opposite : {false, true}) {
			Graph graph;
			for (int i = 0; i < pairs; i++) {
				graph.AddNode("p" + std::to_string(i), "paper " + std::to_string(i), "paper");
				graph.AddNode("a" + std::to_string(i), "author " + std::to_string(opposite ? pairs - 1 - i : i), "person");
				graph.AddEdge("p" + std::to_string(i), "a" + std::to_string(i), "by", "t");
			}
			graph.Layout(LayoutKind::kCircular);
			// two chords (a, b) and (c, d) cross if just one of c and d lies on the arc from a to b
			auto crosses = [&](const Edge& first, const Edge& second) {
				float a = graph.Nodes()[first.from].angle, b = graph.Nodes()[first.to].angle;
				if (a > b)
					std::swap(a, b);
				auto inside = [&](int node) { return graph.Nodes()[node].angle > a && graph.Nodes()[node].angle < b; };
				return inside(second.from) != inside(second.to);
			};
			int crossings = 0;
			for (size_t i = 0; i < graph.Edges().size(); i++) {
				for (size_t j = i + 1; j < graph.Edges().size(); j++)
					crossings += crosses(graph.Edges()[i], graph.Edges()[j]) ? 1 : 0;
			}
			CHECK_EQ(crossings, 0);
		}
	}
}

TEST(CurvesStartAndEndAtTheRimAndBendInward)
{
	Graph graph = Papers();
	graph.Layout(LayoutKind::kCircular);
	const CircularGeometry& circle = graph.Circular();
	for (size_t i = 0; i < graph.Edges().size(); i++) {
		const Edge& edge = graph.Edges()[i];
		const Curve curve = graph.EdgeCurve(static_cast<int>(i), 2, 10, 20, 8, 9);
		const Node& from = graph.Nodes()[edge.from];
		const Node& to = graph.Nodes()[edge.to];
		CHECK(std::fabs(std::hypot(curve.p[0].x - (from.x * 2 + 10), curve.p[0].y - (from.y * 2 + 20)) - 8) < 0.05f);
		CHECK(std::fabs(std::hypot(curve.p[3].x - (to.x * 2 + 10), curve.p[3].y - (to.y * 2 + 20)) - 9) < 0.05f);
		const Point middle = BezierPoint(curve, 0.5f);
		CHECK(std::hypot(middle.x - (circle.centerX * 2 + 10), middle.y - (circle.centerY * 2 + 20)) < circle.radius * 2 * 0.95f);
		float t = -1;
		CHECK(DistanceToBezier(middle.x, middle.y, curve, &t) < 0.5f);
		CHECK(std::fabs(t - 0.5f) < 0.02f);
		CHECK(DistanceToBezier(middle.x + 500, middle.y, curve) > 100);
	}
}

TEST(TheNamesPointOutwardAndAreNeverUpsideDown)
{
	Graph graph = Papers();
	graph.Layout(LayoutKind::kCircular);
	const CircularGeometry& circle = graph.Circular();
	for (size_t i = 0; i < graph.Nodes().size(); i++) {
		const RadialLabel label = graph.RadialLabelAt(static_cast<int>(i), 1, 0, 0, 10);
		CHECK(label.degrees >= -90.01f && label.degrees <= 90.01f);
		CHECK_EQ(label.endsThere, graph.Nodes()[i].x < circle.centerX - 0.1f);
		CHECK(std::hypot(label.x - circle.centerX, label.y - circle.centerY) > circle.radius + 10);
	}
}

TEST(NamesThatWouldLieOnEachOtherAreLeftOutByPriority)
{
	Graph graph;
	for (int i = 0; i < 60; i++)
		graph.AddNode("n" + std::to_string(100 + i), "n" + std::to_string(100 + i), "g");
	graph.Layout(LayoutKind::kCircular);
	std::vector<int> priority(60, 6);
	priority[31] = 0;
	priority[5] = -1;
	const float radius = graph.Circular().radius;
	// much room: all that are wanted
	std::vector<bool> all = graph.RadialLabels(priority, radius * 10, 12);
	CHECK_EQ(std::count(all.begin(), all.end(), true), 59);
	// little room: fewer, the one that counts among them
	std::vector<bool> few = graph.RadialLabels(priority, radius / 4, 12);
	CHECK(few[31]);
	CHECK(!few[5]);
	const long count = std::count(few.begin(), few.end(), true);
	CHECK(count > 20 && count <= 30);	// about every second one
}

TEST(ThePartOfASelectionIsItsNodesTheirNeighboursAndTheEdgesAmongThem)
{
	Graph graph = Star();
	Graph part = graph.InducedNeighborhood({"b", "unknown"});
	CHECK_EQ(part.Nodes().size(), 3u);	// b, a, c
	CHECK_EQ(part.Edges().size(), 3u);	// a-b, b-c and a-c (between two neighbours)
	CHECK(part.IndexOf("d") < 0);
	Graph seeds = graph.InducedNeighborhood({"b", "c", "e"}, false);
	CHECK_EQ(seeds.Nodes().size(), 3u);
	CHECK_EQ(seeds.Edges().size(), 1u);	// b-c
	CHECK(graph.InducedNeighborhood({}).Nodes().empty());
}

TEST(TheSvgOfTheCircleHasCurvesArcsTurnedNamesAndALegend)
{
	Graph graph = Papers();
	graph.Layout(LayoutKind::kCircular);
	std::map<std::string, std::string> names = {{"paper", "Scientific paper"}, {"person", "Person & co"}};
	SvgOptions options;
	options.groupNames = &names;
	const std::string svg = graph.ToSvg(options);
	CHECK(svg.find("<path d=\"M ") != std::string::npos);
	CHECK(svg.find(" C ") != std::string::npos);
	CHECK(svg.find("<line ") == std::string::npos);
	CHECK(svg.find(" A ") != std::string::npos);	// the arcs
	CHECK(svg.find("rotate(") != std::string::npos);
	CHECK(svg.find("text-anchor=\"end\"") != std::string::npos);
	CHECK(svg.find("marker-end=\"url(#arrow)\"") != std::string::npos);
	CHECK(svg.find(">Scientific paper</text>") != std::string::npos);
	CHECK(svg.find(">Person &amp; co</text>") != std::string::npos);
	CHECK(svg.find("nan") == std::string::npos);

	// the selection alone stays on the circle
	Graph part = graph.Neighborhood(graph.IndexOf("bert"));
	CHECK(part.Circular().active);
	const Node& whole = graph.Nodes()[graph.IndexOf("bert")];
	CHECK(part.Nodes()[part.IndexOf("bert")].x == whole.x);
	CHECK(part.ToSvg().find(" C ") != std::string::npos);
}

TEST(ARelationThatSaysSomethingElseEachWayHasAnArrowOnTheCircle)
{
	Graph graph;
	graph.AddNode("a", "a", "g");
	graph.AddNode("b", "b", "g");
	graph.AddEdge("a", "b", "cites", "citation");
	graph.AddEdge("b", "a", "cited by", "citation");
	graph.Layout(LayoutKind::kCircular);
	CHECK(graph.ToSvg().find("marker-end") == std::string::npos);	// both ways: no arrow by itself
	graph.MarkDirected("b", "a");	// (not the way the edge goes)
	CHECK(!graph.Edges()[0].directed);
	graph.MarkDirected("a", "b");
	graph.MarkDirected("a", "z");
	CHECK(graph.Edges()[0].directed);
	CHECK(graph.ToSvg().find("marker-end") != std::string::npos);
	graph.Layout(LayoutKind::kNeural);
	CHECK(graph.ToSvg().find("marker-end") == std::string::npos);	// the other layout is as it was
}

TEST_MAIN()
