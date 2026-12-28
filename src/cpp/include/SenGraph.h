/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 SEN Labs e.U.
 */
#pragma once

#include <stdint.h>
#include <stdio.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @file SenGraph.h
 * @brief A small graph with a force layout and an SVG writer, for the objects of SEN and their relations. Plain C++ (no Haiku API, no libraries).
 *
 * The nodes are the files that have a `SEN:ID`, the edges are the entries of their `SEN:TO` lists (a relation in one direction; relations are stored
 * in both directions, so the two are one edge that is marked as reciprocal, with the label of each direction). The labels and the types are those of
 * the relations in `SEN:REL:*`. The layout is that of Fruchterman and Reingold (the nodes push each other away, the edges pull their ends together,
 * a weak pull to the middle keeps separate parts of the graph together), which is fine for some thousands of nodes. The same positions are drawn by
 * a view and written as SVG, see ToSvg().
 *
 * The other layout is circular (LayoutKind::kCircular): the nodes on one circle, arc by arc for each type (or for each connected part, if all are of one
 * type), the relations as curves that bend into the circle and are bundled between the arcs, the names pointing outward. What a view and ToSvg() need to
 * draw it alike is here as well: Graph::EdgeCurve(), Graph::RadialLabelAt(), Graph::RadialLabels().
 */
namespace sen {
namespace graph {

/** A node: a file with a SEN:ID. */
struct Node {
	std::string	id;			///< the SEN:ID
	std::string	label;		///< what is shown (the name)
	std::string	group;		///< what colours it (the type of the file)
	float		x = 0;
	float		y = 0;
	float		angle = 0;		///< circular layout: where on the circle, in radians, clockwise on the screen from three o'clock
	int			arc = -1;		///< circular layout: the arc of the circle that the node is on (see CircularGeometry)
	int			degree = 0;	///< the number of edges at it (see Graph::Layout())
	bool		ontology = false;	///< the file of an ontology (what defines the types: the meta level of SEN), which can be left out
	int			access = 0;			///< the access level of the thing, 0 public, 1 restricted, 2 private (see SenAccess.h): what is private can be left out
};

/** An edge: a relation from one node to another (and back, if it is reciprocal). */
struct Edge {
	int			from = 0;
	int			to = 0;
	std::string	label;			///< of the relation from -> to
	std::string	inverseLabel;	///< of the opposite direction (reciprocal edges)
	std::string	type;			///< the relation type
	bool		reciprocal = false;
	bool		directed = false;	///< both ways are stored, but from -> to is what the relation says forward ("cites", not "cited by"): see MarkDirected()
	bool		meta = false;	///< a meta relation (classification, context): drawn lighter
	int			access = -1;	///< the access level that the relation has of its own (0 public, 1 restricted, 2 private), -1 none: it is as open as its ends
};

/** How the nodes are placed: by the forces between them, or on a circle (arc by arc for each type). */
enum class LayoutKind { kNeural, kCircular };

/** A part of the circle of the circular layout, with the nodes of one type (or of one connected part, if all nodes are of one type). */
struct CircularArc {
	std::string	group;
	float		startAngle = 0, endAngle = 0, midAngle = 0;	///< radians, as Node::angle
	int			count = 0;
};

/** The circle of the circular layout, in the coordinates of the nodes. */
struct CircularGeometry {
	bool		active = false;	///< false: the graph is not laid out as a circle (or has fewer than two nodes)
	float		centerX = 0, centerY = 0, radius = 0;
	std::vector<CircularArc>	arcs;
};

struct Point {
	float	x = 0, y = 0;
};

/** A cubic Bezier curve. */
struct Curve {
	Point	p[4];
};

inline Point
BezierPoint(const Curve& curve, float t)
{
	const float u = 1 - t;
	const float a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
	return Point{a * curve.p[0].x + b * curve.p[1].x + c * curve.p[2].x + d * curve.p[3].x,
		a * curve.p[0].y + b * curve.p[1].y + c * curve.p[2].y + d * curve.p[3].y};
}

/** The distance of a point from a curve (made of ten straight pieces); @p bestT is where on the curve (0 at its start) it is nearest. */
inline float
DistanceToBezier(float x, float y, const Curve& curve, float* bestT = NULL)
{
	const int pieces = 10;
	float best = 1e30f, at = 0;
	Point from = curve.p[0];
	for (int i = 1; i <= pieces; i++) {
		const Point to = BezierPoint(curve, static_cast<float>(i) / pieces);
		const float dx = to.x - from.x, dy = to.y - from.y;
		const float length2 = dx * dx + dy * dy;
		float t = length2 > 0.0001f ? ((x - from.x) * dx + (y - from.y) * dy) / length2 : 0;
		t = std::min(std::max(t, 0.0f), 1.0f);
		const float distance = std::hypot(x - (from.x + t * dx), y - (from.y + t * dy));
		if (distance < best) {
			best = distance;
			at = (i - 1 + t) / pieces;
		}
		from = to;
	}
	if (bestT != NULL)
		*bestT = at;
	return best;
}

/** Where the name of a node of the circular layout goes: it reads outward from the circle (inward on the left half, so that it is never upside down). */
struct RadialLabel {
	float	x = 0, y = 0;		///< the end of the name that is nearest to the circle
	float	degrees = 0;		///< the turn of the text, clockwise on the screen, between -90 and 90
	bool	endsThere = false;	///< on the left half: the name ends at (x, y), else it starts there
};

/** How opaque a curve of the circular layout is (0..255): the selected ones stand out, the others are faint, more so in a large graph. */
inline int
CircularEdgeAlpha(bool emphasised, bool dimmed, size_t nodes)
{
	if (emphasised)
		return 255;
	if (dimmed)
		return nodes > 300 ? 20 : 35;
	return nodes > 300 ? 60 : 130;
}

struct Rgb {
	uint8_t	r, g, b;
};

/** A colour for a group, always the same one for the same name (a hue out of a hash); a bit lighter on a dark background. */
inline Rgb
GroupColor(const std::string& group, bool dark = false)
{
	uint32_t hash = 2166136261u;
	for (unsigned char c : group) {
		hash ^= c;
		hash *= 16777619u;
	}
	const float hue = (hash % 360) / 60.0f, saturation = dark ? 0.6f : 0.55f, lightness = dark ? 0.64f : 0.56f;
	const float chroma = (1 - std::fabs(2 * lightness - 1)) * saturation;
	const float second = chroma * (1 - std::fabs(std::fmod(hue, 2.0f) - 1));
	float r = 0, g = 0, b = 0;
	switch (static_cast<int>(hue)) {
		case 0: r = chroma; g = second; break;
		case 1: r = second; g = chroma; break;
		case 2: g = chroma; b = second; break;
		case 3: g = second; b = chroma; break;
		case 4: r = second; b = chroma; break;
		default: r = chroma; b = second; break;
	}
	const float match = lightness - chroma / 2;
	return Rgb{static_cast<uint8_t>((r + match) * 255), static_cast<uint8_t>((g + match) * 255), static_cast<uint8_t>((b + match) * 255)};
}

/** The colours of the graph, light or dark: the same for a view and for the SVG. */
struct Palette {
	Rgb	background;
	Rgb	text;		///< names of the nodes
	Rgb	edgeText;	///< labels of the edges
	Rgb	edge;
	Rgb	metaEdge;
	Rgb	emphasis;	///< the edges of the selected node, the ring of a selected node
};

inline Palette
PaletteFor(bool dark)
{
	if (dark)
		return Palette{{0x16, 0x18, 0x1d}, {0xe8, 0xea, 0xee}, {0x9a, 0xa1, 0xad}, {0x6c, 0x73, 0x80}, {0x3b, 0x40, 0x4a}, {0xff, 0xff, 0xff}};
	return Palette{{0xff, 0xff, 0xff}, {0x22, 0x22, 0x22}, {0x66, 0x66, 0x66}, {0x8a, 0x8a, 0x8a}, {0xd0, 0xd0, 0xd0}, {0x00, 0x00, 0x00}};
}

/** "#rrggbb" */
inline std::string
Hex(const Rgb& color)
{
	char buffer[8];
	snprintf(buffer, sizeof(buffer), "#%02x%02x%02x", color.r, color.g, color.b);
	return buffer;
}

/** The width of the lines: the others, and those of the selection. */
inline constexpr float kLineWidth = 1.2f;
inline constexpr float kStrongLineWidth = 2.0f;

/** The size (radius) of a node: more edges, bigger. */
inline float
NodeRadius(int degree)
{
	return 5.0f + 2.0f * std::sqrt(static_cast<float>(std::max(degree, 0)));
}

/** The size of a node when the graph is shown at a zoom: the nodes do not grow as fast as the distances do (a view and the SVG of it use this). */
inline float
NodeRadiusAt(int degree, float scale)
{
	return NodeRadius(degree) * std::min(std::max(scale, 0.7f), 1.6f);
}

/** The size of a node on the circle of the circular layout: the hubs of a large graph are not to hide their neighbours. */
inline float
CircularNodeRadius(int degree, float scale)
{
	return std::min(NodeRadiusAt(degree, scale), 14.0f);
}

/** A name as it is shown: not longer than 28 characters (UTF-8), cut with an ellipsis. */
inline std::string
ShownName(const std::string& name)
{
	const size_t limit = 28;
	size_t characters = 0, end = 0;
	for (size_t i = 0; i < name.size(); i++) {
		if ((static_cast<unsigned char>(name[i]) & 0xC0) != 0x80) {
			if (characters == limit - 1)
				end = i;
			characters++;
		}
	}
	return characters <= limit ? name : name.substr(0, end) + "\xE2\x80\xA6";
}

/**
 * What ToSvg() draws. By default the whole graph, in the size that it has (with a margin). Given the size, the zoom and the shift of a view, the selection and
 * the labels that the view shows, it is the picture of that view: what is seen there is in the SVG.
 */
struct SvgOptions {
	bool	nodeLabels = true;		///< the names of the nodes (if nodeLabelShown is not given: of all)
	bool	edgeLabels = true;
	bool	dark = false;
	float	margin = 50;
	float	fontSize = 10;

	// as a view shows the graph (all optional)
	float	width = 0;				///< the size of the picture: 0 is the size of the graph with the margin
	float	height = 0;
	float	scale = 1;				///< (with the size) the positions of the nodes are x * scale + offsetX
	float	offsetX = 0;
	float	offsetY = 0;
	int		selectedNode = -1;		///< emphasised with its relations, the rest is dimmed
	int		selectedEdge = -1;
	bool	emphasiseLines = true;	///< the lines of the selection are emphasised and the rest is dimmed (not for a picture of the selection alone: only the node stands out)
	const std::vector<bool>*	nodeLabelShown = NULL;	///< which names are there (the view leaves out those that would lie on others)
	const std::vector<bool>*	edgeLabelShown = NULL;

	// the circular layout
	float	nodeExtent = 0;			///< the radius of the largest node as the view draws it (the names are outside of it); 0: as the SVG draws the nodes
	const std::map<std::string, std::string>*	groupNames = NULL;	///< the names of the types for the legend (else the types themselves)
	const std::vector<std::string>*	nodeTexts = NULL;	///< the names as the view shows them around the circle (shortened to fit); empty: ShownName()
};

class Graph {
public:
	/** The access level that is private (the number of access::kPrivate in SenAccess.h; the graph has no need of the rest of it). */
	static constexpr int kPrivateLevel = 2;

	/** Add a node; the node of the id that is there is returned if there is one. @return its index */
	int AddNode(const std::string& id, const std::string& label, const std::string& group, bool ontology = false)
	{
		auto found = fIndex.find(id);
		if (found != fIndex.end())
			return found->second;
		Node node;
		node.id = id;
		node.label = label;
		node.group = group;
		node.ontology = ontology;
		fNodes.push_back(node);
		fIndex[id] = static_cast<int>(fNodes.size()) - 1;
		return fIndex[id];
	}

	/** @return the index of the node of an id, or -1 */
	int IndexOf(const std::string& id) const
	{
		auto found = fIndex.find(id);
		return found == fIndex.end() ? -1 : found->second;
	}

	/**
	 * Add a relation. Both nodes must be there (else false). A relation to itself is none. When the opposite direction is there already, it is the
	 * same edge (reciprocal) that gets the label of this direction; the same direction twice is one edge.
	 * @return true if the graph has the relation now (new, or merged)
	 */
	bool AddEdge(const std::string& fromId, const std::string& toId, const std::string& label, const std::string& type, bool meta = false, int access = -1)
	{
		const int from = IndexOf(fromId), to = IndexOf(toId);
		if (from < 0 || to < 0 || from == to)
			return false;
		if (fEdges.count(Key(from, to)) != 0)
			return true;	// that direction is there

		auto opposite = fEdges.find(Key(to, from));
		if (opposite != fEdges.end()) {
			Edge& edge = fList[opposite->second];
			edge.reciprocal = true;
			edge.inverseLabel = label;
			edge.access = std::max(edge.access, access);	// (the two directions are one edge: the one that holds back more counts)
			return true;
		}

		Edge edge;
		edge.from = from;
		edge.to = to;
		edge.label = label;
		edge.type = type;
		edge.meta = meta;
		edge.access = access;
		fList.push_back(edge);
		fEdges[Key(from, to)] = static_cast<int>(fList.size()) - 1;
		return true;
	}

	/**
	 * The relation between two nodes says something else in each direction, and the edge goes from the forward one ("cites") to the other: the circular
	 * layout draws it with an arrow although it is stored both ways. The edge has to be there in this direction.
	 */
	void MarkDirected(const std::string& fromId, const std::string& toId)
	{
		auto found = fEdges.find(Key(IndexOf(fromId), IndexOf(toId)));
		if (found != fEdges.end())
			fList[found->second].directed = true;
	}

	const std::vector<Node>& Nodes() const { return fNodes; }
	std::vector<Node>& Nodes() { return fNodes; }
	const std::vector<Edge>& Edges() const { return fList; }

	/**
	 * A part of the graph: without the meta relations (classification, context) unless they are wanted, without the nodes that have no edge
	 * (counting the edges that are wanted) unless the unconnected ones are wanted, and without the ontologies (and so their relations) unless they are
	 * wanted, and without the private things (and so their relations) unless they are wanted. The positions are not taken over: Layout() it.
	 */
	Graph Filtered(bool withMeta, bool withUnconnected, bool withOntologies = true, bool withPrivate = true) const
	{
		// a node is left out if it is an ontology that is not wanted or a private thing that is not wanted
		auto hidden = [&](const Node& node) {
			return (node.ontology && !withOntologies) || (node.access >= kPrivateLevel && !withPrivate);
		};
		// an edge is left out if it is a meta relation nobody wants, or if it ends at a node that is left out
		auto skipped = [&](const Edge& edge) {
			return (edge.meta && !withMeta) || hidden(fNodes[edge.from]) || hidden(fNodes[edge.to]);
		};
		std::vector<int> degree(fNodes.size(), 0);
		for (const Edge& edge : fList) {
			if (skipped(edge))
				continue;
			degree[edge.from]++;
			degree[edge.to]++;
		}
		Graph result;
		for (size_t i = 0; i < fNodes.size(); i++) {
			if (hidden(fNodes[i]))
				continue;
			if (withUnconnected || degree[i] > 0)
				result.fNodes[result.AddNode(fNodes[i].id, fNodes[i].label, fNodes[i].group, fNodes[i].ontology)].access = fNodes[i].access;
		}
		for (const Edge& edge : fList) {
			if (skipped(edge))
				continue;
			Edge copy = edge;
			copy.from = result.IndexOf(fNodes[edge.from].id);
			copy.to = result.IndexOf(fNodes[edge.to].id);
			result.fList.push_back(copy);
			result.fEdges[Key(copy.from, copy.to)] = static_cast<int>(result.fList.size()) - 1;
		}
		return result;
	}

	/**
	 * The part whose access level is in @p levels (bits: `1 << level`, the levels of SenAccess.h): the nodes of these levels, and the edges between them that
	 * have no level of their own or one of these. All of them, connected or not. The positions are not taken over.
	 */
	Graph WithLevels(unsigned levels) const
	{
		auto allowed = [levels](int level) { return (levels & (1u << level)) != 0; };
		Graph result;
		for (const Node& node : fNodes) {
			if (allowed(node.access))
				result.fNodes[result.AddNode(node.id, node.label, node.group, node.ontology)].access = node.access;
		}
		for (const Edge& edge : fList) {
			if ((edge.access >= 0 && !allowed(edge.access)) || !allowed(fNodes[edge.from].access) || !allowed(fNodes[edge.to].access))
				continue;
			Edge copy = edge;
			copy.from = result.IndexOf(fNodes[edge.from].id);
			copy.to = result.IndexOf(fNodes[edge.to].id);
			result.fList.push_back(copy);
			result.fEdges[Key(copy.from, copy.to)] = static_cast<int>(result.fList.size()) - 1;
		}
		return result;
	}

	/** Without the nodes that have no edge (and optionally without the meta relations): Filtered(withMeta, false). */
	Graph Connected(bool withMeta) const { return Filtered(withMeta, false); }

	/**
	 * A part of the graph with the positions that it has now (it is not laid out again, so it looks as it does in the whole): the nodes and the edges (indices
	 * of this graph; the nodes at the ends of the edges are in it too). A node keeps the number of edges that it has in the whole (its size).
	 */
	Graph Subgraph(const std::vector<int>& nodes, const std::vector<int>& edges) const
	{
		Graph result;
		auto take = [&](int index) {
			const Node& node = fNodes[index];
			const int added = result.AddNode(node.id, node.label, node.group, node.ontology);
			result.fNodes[added].access = node.access;
			result.fNodes[added].x = node.x;
			result.fNodes[added].y = node.y;
			result.fNodes[added].degree = node.degree;
			result.fNodes[added].angle = node.angle;
			result.fNodes[added].arc = node.arc;
		};
		result.fCircular = fCircular;
		for (int index : nodes)
			take(index);
		for (int index : edges) {
			take(fList[index].from);
			take(fList[index].to);
			Edge copy = fList[index];
			copy.from = result.IndexOf(fNodes[copy.from].id);
			copy.to = result.IndexOf(fNodes[copy.to].id);
			result.fList.push_back(copy);
			result.fEdges[Key(copy.from, copy.to)] = static_cast<int>(result.fList.size()) - 1;
		}
		return result;
	}

	/** A node with the nodes that it is directly connected to, and the edges that it has (not those between the others). */
	Graph Neighborhood(int node) const
	{
		std::vector<int> nodes(1, node), edges;
		for (size_t i = 0; i < fList.size(); i++) {
			if (fList[i].from == node || fList[i].to == node)
				edges.push_back(static_cast<int>(i));
		}
		return Subgraph(nodes, edges);
	}

	/**
	 * A part of the graph: the nodes of @p seedIds (those that are there), with the nodes that they are directly connected to (if @p includeNeighbors), and
	 * all edges among these nodes. Lay it out again.
	 */
	Graph InducedNeighborhood(const std::vector<std::string>& seedIds, bool includeNeighbors = true) const
	{
		std::vector<bool> seed(fNodes.size(), false), taken(fNodes.size(), false);
		for (const std::string& id : seedIds) {
			const int index = IndexOf(id);
			if (index >= 0)
				seed[index] = taken[index] = true;
		}
		if (includeNeighbors) {
			for (const Edge& edge : fList) {
				if (seed[edge.from])
					taken[edge.to] = true;
				if (seed[edge.to])
					taken[edge.from] = true;
			}
		}
		std::vector<int> nodes, edges;
		for (size_t i = 0; i < fNodes.size(); i++) {
			if (taken[i])
				nodes.push_back(static_cast<int>(i));
		}
		for (size_t i = 0; i < fList.size(); i++) {
			if (taken[fList[i].from] && taken[fList[i].to])
				edges.push_back(static_cast<int>(i));
		}
		return Subgraph(nodes, edges);
	}

	/** Place the nodes by forces or on a circle (x and y of each, from 0 on) and count the degrees. The same graph always gets the same layout. */
	void Layout(LayoutKind kind, int iterations = 0)
	{
		fCircular = CircularGeometry();
		for (Node& node : fNodes) {
			node.angle = 0;
			node.arc = -1;
		}
		if (kind == LayoutKind::kCircular) {
			_CountDegrees();
			_CircularLayout();
		} else
			Layout(iterations);
	}

	/** The circle of the circular layout (not active after a layout by forces). */
	const CircularGeometry& Circular() const { return fCircular; }

	/**
	 * Circular layout: the curve of an edge in the coordinates of a view (position * scale + offset). It bends towards the middle of the circle, more the
	 * farther apart its ends are; between two arcs it is drawn towards the middle of each arc, so that the curves between two arcs run together. It starts
	 * and ends at the rim of the nodes (@p startRadius, @p endRadius).
	 */
	Curve EdgeCurve(int index, float scale, float offsetX, float offsetY, float startRadius, float endRadius) const
	{
		const Edge& edge = fList[index];
		const Node& from = fNodes[edge.from];
		const Node& to = fNodes[edge.to];
		const Point a{from.x * scale + offsetX, from.y * scale + offsetY}, b{to.x * scale + offsetX, to.y * scale + offsetY};
		const Point center{fCircular.centerX * scale + offsetX, fCircular.centerY * scale + offsetY};
		const float radius = fCircular.radius * scale;

		float apart = std::fabs(from.angle - to.angle);
		while (apart > 2 * kPi)
			apart -= 2 * kPi;
		if (apart > kPi)
			apart = 2 * kPi - apart;
		const float bend = 0.35f + 0.35f * (apart / kPi);

		const bool between = from.arc != to.arc && fCircular.arcs.size() > 1 && from.arc >= 0 && to.arc >= 0;
		auto towards = [&](const Node& node) {
			if (!between)
				return center;
			const float mid = fCircular.arcs[node.arc].midAngle;
			const Point hub{center.x + 0.45f * radius * std::cos(mid), center.y + 0.45f * radius * std::sin(mid)};
			return Point{(hub.x + center.x) / 2, (hub.y + center.y) / 2};
		};
		const Point first = towards(from), second = towards(to);

		Curve curve;
		curve.p[1] = Point{a.x + bend * (first.x - a.x), a.y + bend * (first.y - a.y)};
		curve.p[2] = Point{b.x + bend * (second.x - b.x), b.y + bend * (second.y - b.y)};
		auto trimmed = [](Point end, Point toward, float length) {
			const float dx = toward.x - end.x, dy = toward.y - end.y;
			const float distance = std::max(std::hypot(dx, dy), 0.01f);
			return Point{end.x + dx / distance * length, end.y + dy / distance * length};
		};
		curve.p[0] = trimmed(a, curve.p[1], startRadius);
		curve.p[3] = trimmed(b, curve.p[2], endRadius);
		return curve;
	}

	/** Circular layout: how far from the middle of a node its name starts, outside of the largest node (@p nodeExtent) and of the arcs. */
	float RadialLabelDistance(float nodeExtent) const { return nodeExtent + (fCircular.arcs.size() > 1 ? 13 : 8); }

	/** Circular layout: where the name of a node goes, in the coordinates of a view. */
	RadialLabel RadialLabelAt(int index, float scale, float offsetX, float offsetY, float nodeExtent) const
	{
		const Node& node = fNodes[index];
		const float distance = RadialLabelDistance(nodeExtent);
		RadialLabel label;
		label.x = node.x * scale + offsetX + distance * std::cos(node.angle);
		label.y = node.y * scale + offsetY + distance * std::sin(node.angle);
		label.endsThere = std::cos(node.angle) < -0.0001f;
		label.degrees = node.angle * 180 / kPi + (label.endsThere ? -180 : 0);
		while (label.degrees > 180)
			label.degrees -= 360;
		return label;
	}

	/**
	 * Circular layout: which names are shown so that none lies on another. @p priority has a value for each node, -1 for a name that is not wanted, else the
	 * smaller the more it counts. Of equal ones the first around the circle wins, which spaces them evenly. @p labelRadius is the radius (in the view) on
	 * which the names start, @p lineHeight the height of a line of text.
	 */
	std::vector<bool> RadialLabels(const std::vector<int>& priority, float labelRadius, float lineHeight) const
	{
		std::vector<bool> shown(fNodes.size(), false);
		std::vector<int> order;
		for (size_t i = 0; i < fNodes.size() && i < priority.size(); i++) {
			if (priority[i] >= 0)
				order.push_back(static_cast<int>(i));
		}
		std::sort(order.begin(), order.end(), [&](int a, int b) {
			if (priority[a] != priority[b])
				return priority[a] < priority[b];
			return fNodes[a].angle < fNodes[b].angle;
		});
		const float least = lineHeight * 0.9f / std::max(labelRadius, 1.0f);
		std::vector<float> placed;
		for (int index : order) {
			const float angle = fNodes[index].angle;
			bool free = true;
			for (size_t i = 0; free && i < placed.size(); i++) {
				float apart = std::fmod(std::fabs(angle - placed[i]), 2 * kPi);
				if (apart > kPi)
					apart = 2 * kPi - apart;
				free = apart >= least;
			}
			if (free) {
				placed.push_back(angle);
				shown[index] = true;
			}
		}
		return shown;
	}

	/**
	 * Place the nodes (x and y of each, from 0 on) and count the degrees. Every connected part of the graph is laid out by itself (the nodes push each
	 * other away, the edges pull their ends together), then the parts are put next to each other, the biggest first: the many small parts of a graph
	 * of ontologies and documents do not push each other around, and each is as readable as if it was alone. The same graph always gets the same layout.
	 */
	void Layout(int iterations = 0)
	{
		const int count = static_cast<int>(fNodes.size());
		fCircular = CircularGeometry();
		_CountDegrees();
		if (count == 0)
			return;

		// the connected parts
		std::vector<int> parent(count);
		for (int i = 0; i < count; i++)
			parent[i] = i;
		auto root = [&parent](int i) {
			while (parent[i] != i) {
				parent[i] = parent[parent[i]];
				i = parent[i];
			}
			return i;
		};
		for (const Edge& edge : fList)
			parent[root(edge.from)] = root(edge.to);

		std::vector<std::vector<int>> parts;
		std::unordered_map<int, int> partOf;
		for (int i = 0; i < count; i++) {
			const int r = root(i);
			if (partOf.find(r) == partOf.end()) {
				partOf[r] = static_cast<int>(parts.size());
				parts.emplace_back();
			}
			parts[partOf[r]].push_back(i);
		}
		std::stable_sort(parts.begin(), parts.end(), [](const std::vector<int>& a, const std::vector<int>& b) { return a.size() > b.size(); });

		// each part by itself
		struct Placed {
			std::vector<int>	members;
			float				width, height;
		};
		std::vector<Placed> placed;
		std::unordered_map<int, int> localIndex;
		std::vector<std::vector<std::pair<int, int>>> partEdges(parts.size());
		std::vector<int> partIndex(count);
		for (size_t p = 0; p < parts.size(); p++) {
			for (size_t j = 0; j < parts[p].size(); j++) {
				partIndex[parts[p][j]] = static_cast<int>(p);
				localIndex[parts[p][j]] = static_cast<int>(j);
			}
		}
		for (const Edge& edge : fList)
			partEdges[partIndex[edge.from]].push_back(std::make_pair(localIndex[edge.from], localIndex[edge.to]));

		for (size_t p = 0; p < parts.size(); p++) {
			Placed part;
			part.members = parts[p];
			const int m = static_cast<int>(parts[p].size());
			std::vector<float> x(m, 0.0f), y(m, 0.0f);
			ForceLayout(&x, &y, partEdges[p], iterations);
			float left = x[0], right = x[0], top = y[0], bottom = y[0];
			for (int j = 0; j < m; j++) {
				left = std::min(left, x[j]);
				right = std::max(right, x[j]);
				top = std::min(top, y[j]);
				bottom = std::max(bottom, y[j]);
			}
			for (int j = 0; j < m; j++) {
				fNodes[part.members[j]].x = x[j] - left;
				fNodes[part.members[j]].y = y[j] - top;
			}
			part.width = right - left;
			part.height = bottom - top;
			placed.push_back(part);
		}

		// the parts in rows, the biggest first, in a field that is wider than high
		double area = 0;
		for (const Placed& part : placed)
			area += static_cast<double>(part.width + gap) * (part.height + gap);
		float rowWidth = std::max(static_cast<float>(std::sqrt(area) * 1.5), placed[0].width);
		float x = 0, y = 0, rowHeight = 0;
		for (const Placed& part : placed) {
			if (x > 0 && x + part.width > rowWidth) {
				x = 0;
				y += rowHeight + gap;
				rowHeight = 0;
			}
			for (int index : part.members) {
				fNodes[index].x += x;
				fNodes[index].y += y;
			}
			x += part.width + gap;
			rowHeight = std::max(rowHeight, part.height);
		}
	}

	/** The area of the nodes (after Layout()), without the margin. */
	void Bounds(float* left, float* top, float* right, float* bottom) const
	{
		*left = *top = 0;
		*right = *bottom = 1;
		if (fNodes.empty())
			return;
		*left = *right = fNodes[0].x;
		*top = *bottom = fNodes[0].y;
		for (const Node& node : fNodes) {
			*left = std::min(*left, node.x);
			*right = std::max(*right, node.x);
			*top = std::min(*top, node.y);
			*bottom = std::max(*bottom, node.y);
		}
	}

	/**
	 * The graph (after Layout()) as an SVG document: the edges (with arrows for relations that are in one direction only), then the nodes, with a title each,
	 * the names. With the options of a view it is the picture of the view: its selection is emphasised, what is not connected to it is dimmed.
	 */
	std::string ToSvg(const SvgOptions& options = SvgOptions()) const
	{
		const Palette palette = PaletteFor(options.dark);
		const std::string backgroundHex = Hex(palette.background), edgeHex = Hex(palette.edge), metaHex = Hex(palette.metaEdge);
		const std::string emphasisHex = Hex(palette.emphasis);

		float width = options.width, height = options.height, scale = options.scale, offsetX = options.offsetX, offsetY = options.offsetY;
		const bool circular = fCircular.active;
		if (width <= 0) {
			float left, top, right, bottom;
			Bounds(&left, &top, &right, &bottom);
			float margin = options.margin;
			if (circular) {
				// (the curves reach into the circle, and the names stand out of it)
				for (size_t i = 0; i < fList.size(); i++) {
					const Curve curve = EdgeCurve(static_cast<int>(i), 1, 0, 0, 0, 0);
					for (const Point& point : curve.p) {
						left = std::min(left, point.x);
						right = std::max(right, point.x);
						top = std::min(top, point.y);
						bottom = std::max(bottom, point.y);
					}
				}
				float longest = 0;
				for (const Node& node : fNodes) {
					const std::string name = ShownName(node.label);
					size_t characters = 0;
					for (unsigned char c : name)
						characters += (c & 0xC0) != 0x80 ? 1 : 0;
					longest = std::max(longest, characters * options.fontSize * 0.6f);
				}
				margin = 20 + longest + RadialLabelDistance(_LargestNode(1, options.nodeExtent));
			}
			scale = 1;
			width = right - left + 2 * margin;
			height = bottom - top + 2 * margin;
			offsetX = margin - left;
			offsetY = margin - top;
		}
		const float extent = _LargestNode(scale, options.nodeExtent);
		auto X = [&](const Node& node) { return node.x * scale + offsetX; };
		auto Y = [&](const Node& node) { return node.y * scale + offsetY; };

		// what is emphasised: the selected node and its edges, the selected edge
		const bool selectingNode = options.selectedNode >= 0 && options.selectedNode < static_cast<int>(fNodes.size());
		const bool selectingEdge = options.selectedEdge >= 0 && options.selectedEdge < static_cast<int>(fList.size());
		const bool selecting = (selectingNode || selectingEdge) && options.emphasiseLines;
		std::vector<bool> related(fNodes.size(), false);
		if (selectingNode) {
			related[options.selectedNode] = true;
			for (const Edge& edge : fList) {
				if (edge.from == options.selectedNode)
					related[edge.to] = true;
				else if (edge.to == options.selectedNode)
					related[edge.from] = true;
			}
		}
		if (selectingEdge) {
			related[fList[options.selectedEdge].from] = true;
			related[fList[options.selectedEdge].to] = true;
		}

		std::string svg;
		char buffer[640];
		snprintf(buffer, sizeof(buffer),
			"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%.0f\" height=\"%.0f\" viewBox=\"0 0 %.0f %.0f\" "
			"font-family=\"sans-serif\" font-size=\"%.1f\" font-weight=\"normal\">\n<title>SEN: objects and relations</title>\n"
			"<defs><marker id=\"arrow\" viewBox=\"0 0 10 10\" refX=\"9\" refY=\"5\" markerWidth=\"7\" markerHeight=\"7\" orient=\"auto\">"
			"<path d=\"M 0 0 L 10 5 L 0 10 z\" fill=\"%s\"/></marker>"
			"<marker id=\"arrow-strong\" viewBox=\"0 0 10 10\" refX=\"9\" refY=\"5\" markerWidth=\"7\" markerHeight=\"7\" orient=\"auto\">"
			"<path d=\"M 0 0 L 10 5 L 0 10 z\" fill=\"%s\"/></marker></defs>\n<rect width=\"100%%\" height=\"100%%\" fill=\"%s\"/>\n",
			width, height, width, height, options.fontSize, edgeHex.c_str(), emphasisHex.c_str(), backgroundHex.c_str());
		svg += buffer;

		// circular: the arcs of the types around the circle (those that have a node here)
		if (circular && fCircular.arcs.size() > 1) {
			std::vector<bool> there(fCircular.arcs.size(), false);
			for (const Node& node : fNodes) {
				if (node.arc >= 0 && node.arc < static_cast<int>(there.size()))
					there[node.arc] = true;
			}
			const float cx = fCircular.centerX * scale + offsetX, cy = fCircular.centerY * scale + offsetY;
			const float radius = fCircular.radius * scale + extent + 6;
			for (size_t i = 0; i < fCircular.arcs.size(); i++) {
				const CircularArc& arc = fCircular.arcs[i];
				if (!there[i])
					continue;
				snprintf(buffer, sizeof(buffer), "<path d=\"M %.1f %.1f A %.1f %.1f 0 %d 1 %.1f %.1f\" fill=\"none\" stroke=\"%s\" stroke-width=\"3\" "
					"opacity=\"0.43\"/>\n", cx + radius * std::cos(arc.startAngle), cy + radius * std::sin(arc.startAngle), radius, radius,
					arc.endAngle - arc.startAngle > kPi ? 1 : 0, cx + radius * std::cos(arc.endAngle), cy + radius * std::sin(arc.endAngle),
					Hex(GroupColor(arc.group, options.dark)).c_str());
				svg += buffer;
			}
		}

		auto strong = [&](size_t index) {
			const Edge& edge = fList[index];
			return options.emphasiseLines && ((selectingNode && (edge.from == options.selectedNode || edge.to == options.selectedNode))
				|| static_cast<int>(index) == options.selectedEdge);
		};

		for (size_t index = 0; index < fList.size(); index++) {
			const Edge& edge = fList[index];
			const Node& from = fNodes[edge.from];
			const Node& to = fNodes[edge.to];
			const bool emphasised = strong(index), active = !selecting || emphasised;
			if (circular) {
				const bool oneWay = !edge.reciprocal || edge.directed;
				const float startRadius = _RadiusAt(from, scale), endRadius = _RadiusAt(to, scale) + (oneWay ? 1 : 0);
				const Curve curve = EdgeCurve(static_cast<int>(index), scale, offsetX, offsetY, startRadius, endRadius);
				const bool arrow = oneWay && std::hypot(X(to) - X(from), Y(to) - Y(from)) > startRadius + endRadius + 8;
				const std::string color = emphasised ? emphasisHex : (edge.meta ? metaHex : edgeHex);
				snprintf(buffer, sizeof(buffer),
					"<path d=\"M %.1f %.1f C %.1f %.1f %.1f %.1f %.1f %.1f\" fill=\"none\" stroke=\"%s\" stroke-width=\"%.1f\" opacity=\"%.2f\"%s/>\n",
					curve.p[0].x, curve.p[0].y, curve.p[1].x, curve.p[1].y, curve.p[2].x, curve.p[2].y, curve.p[3].x, curve.p[3].y, color.c_str(),
					emphasised ? kStrongLineWidth : kLineWidth, CircularEdgeAlpha(emphasised, selecting, fNodes.size()) / 255.0f,
					!arrow ? "" : (emphasised ? " marker-end=\"url(#arrow-strong)\"" : " marker-end=\"url(#arrow)\""));
				svg += buffer;
				continue;
			}
			float deltaX = X(to) - X(from), deltaY = Y(to) - Y(from);
			const float length = std::max(std::sqrt(deltaX * deltaX + deltaY * deltaY), 0.01f);
			deltaX /= length;
			deltaY /= length;
			// the line ends at the rim of the nodes, so that the arrow is seen
			const float startR = NodeRadiusAt(from.degree, scale), endR = NodeRadiusAt(to.degree, scale) + (edge.reciprocal ? 0 : 1);
			const std::string color = emphasised ? emphasisHex : (edge.meta ? metaHex : edgeHex);
			snprintf(buffer, sizeof(buffer),
				"<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"%s\" stroke-width=\"%.1f\"%s%s/>\n",
				X(from) + deltaX * startR, Y(from) + deltaY * startR, X(to) - deltaX * endR, Y(to) - deltaY * endR, color.c_str(), emphasised ? kStrongLineWidth : kLineWidth,
				active ? "" : " opacity=\"0.2\"",
				edge.reciprocal || length <= startR + endR + 8 ? "" : (emphasised ? " marker-end=\"url(#arrow-strong)\"" : " marker-end=\"url(#arrow)\""));
			svg += buffer;
		}

		const float font = options.fontSize;
		const std::string edgeTextHex = Hex(palette.edgeText), textHex = Hex(palette.text);

		// a name on the background: the halo is a text of its own below the one that is read, so that it looks the same in every viewer
		auto drawLabel = [&](float x, float y, const std::string& text, const std::string& color) {
			char line[400];
			snprintf(line, sizeof(line), "<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" fill=\"%s\" stroke=\"%s\" stroke-width=\"3\" stroke-linejoin=\"round\">",
				x, y, backgroundHex.c_str(), backgroundHex.c_str());
			svg += line;
			svg += XmlEscape(text) + "</text>\n";
			snprintf(line, sizeof(line), "<text x=\"%.1f\" y=\"%.1f\" text-anchor=\"middle\" fill=\"%s\">", x, y, color.c_str());
			svg += line;
			svg += XmlEscape(text) + "</text>\n";
		};

		for (size_t index = 0; index < fList.size(); index++) {
			const Edge& edge = fList[index];
			const bool wanted = options.edgeLabelShown != NULL ? (index < options.edgeLabelShown->size() && (*options.edgeLabelShown)[index]) : options.edgeLabels;
			if (!wanted)
				continue;
			std::string label = edge.label;
			if (edge.reciprocal && !edge.inverseLabel.empty() && edge.inverseLabel != edge.label)
				label += label.empty() ? edge.inverseLabel : " / " + edge.inverseLabel;
			if (label.empty())
				continue;
			const Node& from = fNodes[edge.from];
			const Node& to = fNodes[edge.to];
			Point middle{(X(from) + X(to)) / 2, (Y(from) + Y(to)) / 2};
			if (circular) {
				middle = BezierPoint(EdgeCurve(static_cast<int>(index), scale, offsetX, offsetY, _RadiusAt(from, scale),
					_RadiusAt(to, scale)), 0.5f);
			}
			drawLabel(middle.x, middle.y + font * 0.35f, label, strong(index) ? textHex : edgeTextHex);
		}

		for (size_t index = 0; index < fNodes.size(); index++) {
			const Node& node = fNodes[index];
			const bool dimmed = selecting && !related[index];
			const bool chosen = static_cast<int>(index) == options.selectedNode;
			const float radius = _RadiusAt(node, scale) + (chosen ? 2 : 0);
			const Rgb color = GroupColor(node.group, options.dark);
			snprintf(buffer, sizeof(buffer),
				"<circle cx=\"%.1f\" cy=\"%.1f\" r=\"%.1f\" fill=\"#%02x%02x%02x\" stroke=\"%s\" stroke-width=\"%.1f\"%s>",
				X(node), Y(node), radius, color.r, color.g, color.b, chosen ? emphasisHex.c_str() : backgroundHex.c_str(), chosen ? 2.0f : 1.2f,
				dimmed ? " opacity=\"0.35\"" : "");
			svg += buffer;
			svg += "<title>" + XmlEscape(node.label) + (node.group.empty() ? "" : " (" + XmlEscape(node.group) + ")") + "</title></circle>\n";
		}

		for (size_t index = 0; index < fNodes.size(); index++) {
			const Node& node = fNodes[index];
			const bool wanted = options.nodeLabelShown != NULL ? (index < options.nodeLabelShown->size() && (*options.nodeLabelShown)[index]) : options.nodeLabels;
			if (!wanted)
				continue;
			if (circular) {
				const RadialLabel label = RadialLabelAt(static_cast<int>(index), scale, offsetX, offsetY, extent);
				char line[240];
				snprintf(line, sizeof(line), "<text transform=\"translate(%.1f %.1f) rotate(%.1f)\" y=\"%.1f\" text-anchor=\"%s\" fill=\"%s\">",
					label.x, label.y, label.degrees, font * 0.35f, label.endsThere ? "end" : "start", textHex.c_str());
				svg += line;
				const bool given = options.nodeTexts != NULL && index < options.nodeTexts->size() && !(*options.nodeTexts)[index].empty();
				svg += XmlEscape(given ? (*options.nodeTexts)[index] : ShownName(node.label)) + "</text>\n";
				continue;
			}
			drawLabel(X(node), Y(node) + NodeRadiusAt(node.degree, scale) + font + 2, ShownName(node.label), textHex);
		}

		// circular: which colour is which type
		if (circular) {
			float top = 14;
			size_t more = 0;
			for (const std::string& group : LegendGroups(std::max(1, static_cast<int>((height - 4) / (font + 6))), &more)) {
				const auto name = options.groupNames != NULL ? options.groupNames->find(group) : std::map<std::string, std::string>::const_iterator();
				const std::string shown = options.groupNames != NULL && name != options.groupNames->end() ? name->second : group;
				snprintf(buffer, sizeof(buffer), "<circle cx=\"14\" cy=\"%.1f\" r=\"4\" fill=\"%s\"/>\n<text x=\"24\" y=\"%.1f\" fill=\"%s\">", top,
					Hex(GroupColor(group, options.dark)).c_str(), top + font * 0.35f, textHex.c_str());
				svg += buffer;
				svg += XmlEscape(shown) + "</text>\n";
				top += font + 6;
			}
			if (more > 0) {
				snprintf(buffer, sizeof(buffer), "<text x=\"24\" y=\"%.1f\" fill=\"%s\">+ %zu more</text>\n", top + font * 0.35f, edgeTextHex.c_str(), more);
				svg += buffer;
			}
		}

		svg += "</svg>\n";
		return svg;
	}

	/**
	 * Circular layout: the types that the legend names, in the order around the circle; none if there is only one type among the nodes.
	 * With `lines` (the lines that there is room for) a longer list leaves the last line for saying how many are not named (`more`).
	 */
	std::vector<std::string> LegendGroups(size_t lines = 0, size_t* more = NULL) const
	{
		if (more != NULL)
			*more = 0;
		std::vector<std::string> groups;
		if (!fCircular.active)
			return groups;
		std::vector<const Node*> around;
		for (const Node& node : fNodes)
			around.push_back(&node);
		std::stable_sort(around.begin(), around.end(), [](const Node* a, const Node* b) { return a->angle < b->angle; });
		for (const Node* node : around) {
			if (!node->group.empty() && std::find(groups.begin(), groups.end(), node->group) == groups.end())
				groups.push_back(node->group);
		}
		if (groups.size() < 2)
			groups.clear();
		if (lines > 0 && groups.size() > lines) {
			if (more != NULL)
				*more = groups.size() - (lines - 1);
			groups.resize(lines - 1);
		}
		return groups;
	}

	/** Text for an XML attribute or element. */
	static std::string XmlEscape(const std::string& text)
	{
		std::string result;
		for (char c : text) {
			switch (c) {
				case '&': result += "&amp;"; break;
				case '<': result += "&lt;"; break;
				case '>': result += "&gt;"; break;
				case '"': result += "&quot;"; break;
				default: result += c;
			}
		}
		return result;
	}

private:
	static constexpr float gap = 70;
	static constexpr float kPi = 3.14159265358979f;

	void _CountDegrees()
	{
		for (Node& node : fNodes)
			node.degree = 0;
		for (const Edge& edge : fList) {
			fNodes[edge.from].degree++;
			fNodes[edge.to].degree++;
		}
	}

	/** the radius of a node at a zoom, in the layout that the graph has */
	float _RadiusAt(const Node& node, float scale) const
	{
		return fCircular.active ? CircularNodeRadius(node.degree, scale) : NodeRadiusAt(node.degree, scale);
	}

	/** the radius of the largest node at a zoom, or the one that is given */
	float _LargestNode(float scale, float given) const
	{
		if (given > 0)
			return given;
		float largest = 0;
		for (const Node& node : fNodes)
			largest = std::max(largest, _RadiusAt(node, scale));
		return largest;
	}

	/** an angle difference as one between -pi and pi */
	static float _Turn(float angle)
	{
		while (angle > kPi)
			angle -= 2 * kPi;
		while (angle <= -kPi)
			angle += 2 * kPi;
		return angle;
	}

	/**
	 * The circular layout: the nodes on one circle, clockwise from the top. An arc for each type (the largest first), or for each connected part if all
	 * are of one type (the loose nodes share one), with a gap between the arcs. On an arc the hubs come first; then three passes order the nodes of each arc by where their
	 * neighbours are (the barycentre), which takes most crossings of the curves away.
	 */
	void _CircularLayout()
	{
		const int count = static_cast<int>(fNodes.size());
		if (count < 2) {
			for (Node& node : fNodes)
				node.x = node.y = 0;
			return;
		}

		std::vector<std::vector<int>> parts;
		std::map<std::string, std::vector<int>> byGroup;
		for (int i = 0; i < count; i++)
			byGroup[fNodes[i].group].push_back(i);
		if (byGroup.size() > 1) {
			for (const auto& group : byGroup)
				parts.push_back(group.second);
		} else {
			std::vector<int> parent(count);
			for (int i = 0; i < count; i++)
				parent[i] = i;
			auto root = [&parent](int i) {
				while (parent[i] != i) {
					parent[i] = parent[parent[i]];
					i = parent[i];
				}
				return i;
			};
			for (const Edge& edge : fList)
				parent[root(edge.from)] = root(edge.to);
			std::unordered_map<int, int> partOf;
			for (int i = 0; i < count; i++) {
				const int r = root(i);
				if (partOf.find(r) == partOf.end()) {
					partOf[r] = static_cast<int>(parts.size());
					parts.emplace_back();
				}
				parts[partOf[r]].push_back(i);
			}
		}
		std::stable_sort(parts.begin(), parts.end(), [](const std::vector<int>& a, const std::vector<int>& b) { return a.size() > b.size(); });
		if (byGroup.size() <= 1) {
			// (loose nodes, and more small parts than can be told apart, share the last arc: an arc and a gap for each would only blow up the circle)
			const size_t most = 12;
			std::vector<int> rest;
			while (!parts.empty() && (parts.back().size() < 2 || parts.size() > most)) {
				rest.insert(rest.end(), parts.back().begin(), parts.back().end());
				parts.pop_back();
			}
			if (!rest.empty())
				parts.push_back(rest);
		}
		for (std::vector<int>& part : parts) {
			std::sort(part.begin(), part.end(), [this](int a, int b) {
				const Node& first = fNodes[a];
				const Node& second = fNodes[b];
				if (first.degree != second.degree)
					return first.degree > second.degree;
				if (first.label != second.label)
					return first.label < second.label;
				return first.id < second.id;
			});
		}

		// a slot for each node, and one and a half between two arcs
		const float between = parts.size() > 1 && count > 2 ? 1.5f : 0;
		const float slots = count + between * parts.size();
		const float radius = std::max(160.0f, slots * 28.0f / (2 * kPi));
		const float step = 2 * kPi / slots;
		std::vector<float> first(parts.size());
		float slot = 0;
		for (size_t p = 0; p < parts.size(); p++) {
			first[p] = -kPi / 2 + step * slot;
			for (size_t j = 0; j < parts[p].size(); j++) {
				fNodes[parts[p][j]].angle = first[p] + step * j;
				fNodes[parts[p][j]].arc = static_cast<int>(p);
			}
			slot += parts[p].size() + between;
		}

		std::vector<std::vector<int>> neighbors(count);
		for (const Edge& edge : fList) {
			neighbors[edge.from].push_back(edge.to);
			neighbors[edge.to].push_back(edge.from);
		}
		for (int pass = 0; pass < 3; pass++) {
			for (size_t p = 0; p < parts.size(); p++) {
				const float middle = first[p] + step * (parts[p].size() - 1) / 2;
				std::vector<std::pair<float, int>> keys;
				for (int index : parts[p]) {
					// where on this arc the neighbours want the node: on the side of a neighbour of the same arc; for one of another arc
					// the order is mirrored (the next one clockwise wants the end, the one before the start), so that the curves do not cross
					float wanted = 0;
					for (int other : neighbors[index]) {
						const float turn = _Turn(fNodes[other].angle - middle);
						if (fNodes[other].arc == static_cast<int>(p))
							wanted += turn;
						else
							wanted += turn >= 0 ? kPi - turn : -kPi - turn;
					}
					wanted = neighbors[index].empty() ? _Turn(fNodes[index].angle - middle) : wanted / neighbors[index].size();
					keys.push_back(std::make_pair(wanted, index));
				}
				std::stable_sort(keys.begin(), keys.end(), [](const std::pair<float, int>& a, const std::pair<float, int>& b) { return a.first < b.first; });
				for (size_t j = 0; j < keys.size(); j++) {
					parts[p][j] = keys[j].second;
					fNodes[keys[j].second].angle = first[p] + step * j;
				}
			}
		}

		fCircular.active = true;
		fCircular.centerX = fCircular.centerY = fCircular.radius = radius;
		for (Node& node : fNodes) {
			node.x = radius + radius * std::cos(node.angle);
			node.y = radius + radius * std::sin(node.angle);
		}
		for (size_t p = 0; p < parts.size(); p++) {
			CircularArc arc;
			arc.group = fNodes[parts[p].front()].group;
			arc.count = static_cast<int>(parts[p].size());
			arc.startAngle = first[p] - step / 2;
			arc.endAngle = first[p] + step * (arc.count - 1) + step / 2;
			arc.midAngle = (arc.startAngle + arc.endAngle) / 2;
			fCircular.arcs.push_back(arc);
		}
	}

	/**
	 * The force layout of one connected part (Fruchterman and Reingold): positions of x and y are made for the edges (pairs of indices). There is no wall: a weak
	 * pull to the middle keeps the part together, and the part is as big as its forces make it.
	 */
	static void ForceLayout(std::vector<float>* xs, std::vector<float>* ys, const std::vector<std::pair<int, int>>& edges, int iterations)
	{
		std::vector<float>& x = *xs;
		std::vector<float>& y = *ys;
		const int count = static_cast<int>(x.size());
		if (count == 1)
			return;
		const float side = std::max(160.0f, 75.0f * std::sqrt(static_cast<float>(count)));
		if (iterations <= 0)
			iterations = std::max(60, std::min(300, static_cast<int>(4.0e7 / (static_cast<double>(count) * count + 1))));

		// start on a spiral (it is the same every time, and no two nodes are in one place)
		for (int i = 0; i < count; i++) {
			const float radius = std::sqrt((i + 0.5f) / count) * 0.45f * side;
			const float angle = i * 2.39996323f;
			x[i] = side / 2 + radius * std::cos(angle);
			y[i] = side / 2 + radius * std::sin(angle);
		}

		const float k = 0.75f * std::sqrt(side * side / count);
		const float gravity = 0.8f * k / (side / 2);
		float temperature = side / 6;
		const float cooling = temperature / (iterations + 1);
		std::vector<float> dx(count), dy(count);

		for (int step = 0; step < iterations; step++) {
			std::fill(dx.begin(), dx.end(), 0.0f);
			std::fill(dy.begin(), dy.end(), 0.0f);
			for (int i = 0; i < count; i++) {
				for (int j = i + 1; j < count; j++) {
					const float deltaX = x[i] - x[j], deltaY = y[i] - y[j];
					const float distance2 = std::max(deltaX * deltaX + deltaY * deltaY, 0.01f);
					const float push = k * k / distance2;	// k^2 / d, as a factor of the vector
					dx[i] += deltaX * push;
					dy[i] += deltaY * push;
					dx[j] -= deltaX * push;
					dy[j] -= deltaY * push;
				}
			}
			for (const std::pair<int, int>& edge : edges) {
				const float deltaX = x[edge.first] - x[edge.second], deltaY = y[edge.first] - y[edge.second];
				const float distance = std::max(std::sqrt(deltaX * deltaX + deltaY * deltaY), 0.1f);
				const float pull = distance / k;	// d^2 / k, as a factor of the vector
				dx[edge.first] -= deltaX * pull;
				dy[edge.first] -= deltaY * pull;
				dx[edge.second] += deltaX * pull;
				dy[edge.second] += deltaY * pull;
			}
			for (int i = 0; i < count; i++) {
				dx[i] -= (x[i] - side / 2) * gravity;
				dy[i] -= (y[i] - side / 2) * gravity;
				const float length = std::max(std::sqrt(dx[i] * dx[i] + dy[i] * dy[i]), 0.0001f);
				const float move = std::min(length, temperature) / length;
				x[i] += dx[i] * move;
				y[i] += dy[i] * move;
			}
			temperature -= cooling;
		}
	}

	static uint64_t Key(int from, int to) { return (static_cast<uint64_t>(from) << 32) | static_cast<uint32_t>(to); }

	std::vector<Node>					fNodes;
	std::vector<Edge>					fList;
	std::unordered_map<std::string, int>	fIndex;
	std::unordered_map<uint64_t, int>	fEdges;
	CircularGeometry					fCircular;
};

}	// namespace graph
}	// namespace sen
