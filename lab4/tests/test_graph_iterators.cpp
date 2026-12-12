#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include "lab4/DirectedGraph.hpp"
#include "test_framework.hpp"

using lab4::DirectedGraph;
using lab4::Edge;
using lab4::GraphError;
using lab4::VertexId;

using Graph = DirectedGraph<int>;

namespace {

/// Граф: вершины 0..3, рёбра 0->1, 0->2, 2->0, 1->3, 3->3, 2->1
Graph makeSample()
{
    Graph graph;
    for (int i = 0; i < 4; ++i) {
        graph.addVertex(i * 10);
    }
    graph.addEdge(2, 1);
    graph.addEdge(3, 3);
    graph.addEdge(0, 2);
    graph.addEdge(1, 3);
    graph.addEdge(2, 0);
    graph.addEdge(0, 1);
    return graph;
}

template <typename It>
std::vector<Edge> collectEdges(It first, It last)
{
    return std::vector<Edge>(first, last);
}

}  // namespace

TEST("Итераторы: концепты bidirectional_iterator")
{
    static_assert(std::bidirectional_iterator<Graph::vertex_iterator>);
    static_assert(std::bidirectional_iterator<Graph::const_vertex_iterator>);
    static_assert(std::bidirectional_iterator<Graph::edge_iterator>);
    static_assert(std::bidirectional_iterator<Graph::incident_edge_iterator>);
    static_assert(std::bidirectional_iterator<Graph::adjacent_iterator>);
    static_assert(std::bidirectional_iterator<Graph::const_adjacent_iterator>);
    CHECK(true);
}

TEST("Итераторы вершин: порядок по идентификатору, прямой и обратный")
{
    Graph graph = makeSample();
    std::vector<int> forward;
    for (auto it = graph.beginVertices(); it != graph.endVertices(); ++it) {
        forward.push_back(it->value());
    }
    CHECK_EQ(forward, (std::vector<int>{0, 10, 20, 30}));

    std::vector<int> backward;
    for (auto it = graph.rbeginVertices(); it != graph.rendVertices(); ++it) {
        backward.push_back(it->value());
    }
    CHECK_EQ(backward, (std::vector<int>{30, 20, 10, 0}));

    const Graph& constGraph = graph;
    std::vector<VertexId> ids;
    for (auto it = constGraph.crbeginVertices(); it != constGraph.crendVertices(); ++it) {
        ids.push_back(it->id());
    }
    CHECK_EQ(ids, (std::vector<VertexId>{3, 2, 1, 0}));
}

TEST("Итераторы вершин: изменение значения через неконстантный итератор")
{
    Graph graph = makeSample();
    for (auto it = graph.beginVertices(); it != graph.endVertices(); ++it) {
        it->value() += 1;
    }
    CHECK_EQ(graph.getVertex(0).value(), 1);
    CHECK_EQ(graph.getVertex(3).value(), 31);
}

TEST("Итераторы вершин: пост-инкремент, декремент, std::distance, std::find_if")
{
    Graph graph = makeSample();
    auto it = graph.beginVertices();
    auto old = it++;
    CHECK_EQ(old->id(), 0u);
    CHECK_EQ(it->id(), 1u);
    --it;
    CHECK_EQ(it->id(), 0u);
    auto last = graph.endVertices();
    --last;
    CHECK_EQ(last->id(), 3u);
    CHECK_EQ(std::distance(graph.beginVertices(), graph.endVertices()), 4);
    auto found = std::find_if(graph.beginVertices(), graph.endVertices(), [](const auto& v) { return v.value() == 20; });
    CHECK(found != graph.endVertices());
    CHECK_EQ(found->id(), 2u);
}

TEST("Итераторы рёбер: порядок (откуда, куда), прямой и обратный")
{
    const Graph graph = makeSample();
    const std::vector<Edge> expected{{0, 1}, {0, 2}, {1, 3}, {2, 0}, {2, 1}, {3, 3}};
    CHECK(collectEdges(graph.beginEdges(), graph.endEdges()) == expected);
    CHECK(collectEdges(graph.cbeginEdges(), graph.cendEdges()) == expected);

    std::vector<Edge> reversed(expected.rbegin(), expected.rend());
    CHECK(collectEdges(graph.rbeginEdges(), graph.rendEdges()) == reversed);
    CHECK(collectEdges(graph.crbeginEdges(), graph.crendEdges()) == reversed);
}

TEST("Итераторы рёбер: пропуск вершин без исходящих рёбер, ->, декремент от end")
{
    Graph graph;
    for (int i = 0; i < 5; ++i) {
        graph.addVertex(i);
    }
    graph.addEdge(1, 2);
    graph.addEdge(3, 0);  // вершины 0, 2, 4 без исходящих
    auto it = graph.beginEdges();
    CHECK_EQ(it->from, 1u);
    ++it;
    CHECK_EQ(it->from, 3u);
    CHECK_EQ(it->to, 0u);
    ++it;
    CHECK(it == graph.endEdges());
    --it;
    CHECK(*it == (Edge{3, 0}));
    --it;
    CHECK(*it == (Edge{1, 2}));
    CHECK(it == graph.beginEdges());
}

TEST("Итераторы рёбер: граф без рёбер и с вершинами")
{
    Graph graph;
    graph.addVertex(1);
    graph.addVertex(2);
    CHECK(graph.beginEdges() == graph.endEdges());
    CHECK(graph.rbeginEdges() == graph.rendEdges());
}

TEST("Итераторы инцидентных рёбер: сначала исходящие, затем входящие, петля один раз")
{
    const Graph graph = makeSample();
    // вершина 0: исходящие 0->1, 0->2; входящие 2->0
    CHECK(collectEdges(graph.beginIncidentEdges(0), graph.endIncidentEdges(0)) ==
          (std::vector<Edge>{{0, 1}, {0, 2}, {2, 0}}));
    // вершина 1: исходящие 1->3; входящие 0->1, 2->1
    CHECK(collectEdges(graph.beginIncidentEdges(1), graph.endIncidentEdges(1)) ==
          (std::vector<Edge>{{1, 3}, {0, 1}, {2, 1}}));
    // вершина 3: исходящие 3->3 (петля); входящие 1->3 (петля не повторяется)
    CHECK(collectEdges(graph.beginIncidentEdges(3), graph.endIncidentEdges(3)) ==
          (std::vector<Edge>{{3, 3}, {1, 3}}));
}

TEST("Итераторы инцидентных рёбер: обратный обход зеркален прямому")
{
    const Graph graph = makeSample();
    for (VertexId id = 0; id < 4; ++id) {
        auto forward = collectEdges(graph.beginIncidentEdges(id), graph.endIncidentEdges(id));
        std::reverse(forward.begin(), forward.end());
        CHECK(collectEdges(graph.rbeginIncidentEdges(id), graph.rendIncidentEdges(id)) == forward);
        CHECK(collectEdges(graph.crbeginIncidentEdges(id), graph.crendIncidentEdges(id)) == forward);
    }
}

TEST("Итераторы инцидентных рёбер: только входящие, только исходящие, изолированная вершина, ошибка")
{
    Graph graph;
    const VertexId a = graph.addVertex(0);
    const VertexId b = graph.addVertex(0);
    const VertexId c = graph.addVertex(0);
    graph.addEdge(a, b);
    CHECK(collectEdges(graph.beginIncidentEdges(a), graph.endIncidentEdges(a)) == (std::vector<Edge>{{a, b}}));
    CHECK(collectEdges(graph.beginIncidentEdges(b), graph.endIncidentEdges(b)) == (std::vector<Edge>{{a, b}}));
    CHECK(graph.beginIncidentEdges(c) == graph.endIncidentEdges(c));
    CHECK_THROWS_AS(graph.beginIncidentEdges(999), GraphError);
    CHECK_THROWS_AS(graph.endIncidentEdges(999), GraphError);
    CHECK_THROWS_AS(graph.rbeginIncidentEdges(999), GraphError);
}

TEST("Итераторы инцидентных рёбер: число рёбер совпадает со степенью (с поправкой на петли)")
{
    const Graph graph = makeSample();
    for (VertexId id = 0; id < 4; ++id) {
        const auto count = static_cast<std::size_t>(std::distance(graph.beginIncidentEdges(id), graph.endIncidentEdges(id)));
        const std::size_t loops = graph.hasEdge(id, id) ? 1u : 0u;
        CHECK_EQ(count, graph.degree(id) - loops);
    }
}

TEST("Итераторы смежных вершин: концы исходящих рёбер, по возрастанию, прямой и обратный")
{
    Graph graph = makeSample();
    auto values = [&](VertexId id) {
        std::vector<VertexId> result;
        for (auto it = graph.beginAdjacentVertices(id); it != graph.endAdjacentVertices(id); ++it) {
            result.push_back(it->id());
        }
        return result;
    };
    CHECK_EQ(values(0), (std::vector<VertexId>{1, 2}));
    CHECK_EQ(values(2), (std::vector<VertexId>{0, 1}));
    CHECK_EQ(values(3), (std::vector<VertexId>{3}));

    std::vector<VertexId> backward;
    for (auto it = graph.rbeginAdjacentVertices(2); it != graph.rendAdjacentVertices(2); ++it) {
        backward.push_back(it->id());
    }
    CHECK_EQ(backward, (std::vector<VertexId>{1, 0}));

    const Graph& constGraph = graph;
    std::vector<int> constValues;
    for (auto it = constGraph.cbeginAdjacentVertices(0); it != constGraph.cendAdjacentVertices(0); ++it) {
        constValues.push_back(it->value());
    }
    CHECK_EQ(constValues, (std::vector<int>{10, 20}));
    std::vector<VertexId> constBackward;
    for (auto it = constGraph.crbeginAdjacentVertices(0); it != constGraph.crendAdjacentVertices(0); ++it) {
        constBackward.push_back(it->id());
    }
    CHECK_EQ(constBackward, (std::vector<VertexId>{2, 1}));
}

TEST("Итераторы смежных вершин: изменение значения, ошибка для несуществующей вершины")
{
    Graph graph = makeSample();
    for (auto it = graph.beginAdjacentVertices(0); it != graph.endAdjacentVertices(0); ++it) {
        it->value() = -1;
    }
    CHECK_EQ(graph.getVertex(1).value(), -1);
    CHECK_EQ(graph.getVertex(2).value(), -1);
    CHECK_EQ(graph.getVertex(3).value(), 30);
    CHECK_THROWS_AS(graph.beginAdjacentVertices(999), GraphError);
    CHECK_THROWS_AS(graph.cendAdjacentVertices(999), GraphError);
}

TEST("Итераторы: удаление не инвалидирует итераторы на другие элементы")
{
    Graph graph = makeSample();
    auto keep = graph.findVertex(1);
    auto keepEdge = graph.findEdge(1, 3);
    graph.removeVertex(2);
    CHECK_EQ(keep->id(), 1u);
    CHECK(*keepEdge == (Edge{1, 3}));
    graph.removeEdge(0, 1);
    CHECK_EQ(keep->value(), 10);
    CHECK(*keepEdge == (Edge{1, 3}));
}

TEST("Итераторы: std-алгоритмы работают с ними (count_if, for_each, copy)")
{
    const Graph graph = makeSample();
    const auto loops = std::count_if(graph.beginEdges(), graph.endEdges(), [](const Edge& e) { return e.from == e.to; });
    CHECK_EQ(loops, 1);
    std::vector<Edge> copied;
    std::copy(graph.beginEdges(), graph.endEdges(), std::back_inserter(copied));
    CHECK_EQ(copied.size(), graph.edgeCount());
}

TEST("Итераторы рёбер Graph<string>: декремент и пост-инкремент")
{
    DirectedGraph<std::string> graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    const VertexId c = graph.addVertex("c");
    graph.addEdge(a, b);
    graph.addEdge(a, c);
    graph.addEdge(c, a);
    auto it = graph.endEdges();
    --it;
    CHECK(*it == (Edge{c, a}));
    --it;  // переход к предыдущей вершине с рёбрами
    CHECK(*it == (Edge{a, c}));
    --it;  // внутри списка рёбер одной вершины
    CHECK(*it == (Edge{a, b}));
    auto copy = it++;
    CHECK(*copy == (Edge{a, b}));
    CHECK(*it == (Edge{a, c}));
}
