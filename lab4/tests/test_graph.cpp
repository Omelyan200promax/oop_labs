#include <sstream>
#include <string>
#include <vector>

#include "lab4/DirectedGraph.hpp"
#include "test_framework.hpp"

using lab4::DirectedGraph;
using lab4::Edge;
using lab4::GraphError;
using lab4::VertexId;

using Graph = DirectedGraph<std::string>;

TEST("Graph: пустой граф")
{
    Graph graph;
    CHECK(graph.empty());
    CHECK_EQ(graph.vertexCount(), 0u);
    CHECK_EQ(graph.edgeCount(), 0u);
    CHECK(graph.beginVertices() == graph.endVertices());
    CHECK(graph.beginEdges() == graph.endEdges());
    CHECK(!graph.hasVertex(0));
}

TEST("Graph: addVertex выдаёт уникальные идентификаторы и хранит значения")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    CHECK(a != b);
    CHECK_EQ(graph.vertexCount(), 2u);
    CHECK(graph.hasVertex(a) && graph.hasVertex(b));
    CHECK_EQ(graph.getVertex(a).value(), std::string("a"));
    CHECK_EQ(graph.getVertex(b).id(), b);
    graph.getVertex(a).value() = "changed";
    CHECK_EQ(graph.getVertex(a).value(), std::string("changed"));
}

TEST("Graph: идентификаторы не переиспользуются после удаления")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    graph.removeVertex(a);
    const VertexId b = graph.addVertex("b");
    CHECK(a != b);
    CHECK(!graph.hasVertex(a));
}

TEST("Graph: addEdge, hasEdge, направленность")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(a, b);
    CHECK(graph.hasEdge(a, b));
    CHECK(!graph.hasEdge(b, a));
    CHECK_EQ(graph.edgeCount(), 1u);
    graph.addEdge(b, a);
    CHECK_EQ(graph.edgeCount(), 2u);
}

TEST("Graph: addEdge — ошибки")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(a, b);
    CHECK_THROWS_AS(graph.addEdge(a, b), GraphError);        // дубликат
    CHECK_THROWS_AS(graph.addEdge(a, 999), GraphError);      // нет конца
    CHECK_THROWS_AS(graph.addEdge(999, a), GraphError);      // нет начала
    CHECK_EQ(graph.edgeCount(), 1u);
}

TEST("Graph: петля")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    graph.addEdge(a, a);
    CHECK(graph.hasEdge(a, a));
    CHECK_EQ(graph.edgeCount(), 1u);
    CHECK_EQ(graph.inDegree(a), 1u);
    CHECK_EQ(graph.outDegree(a), 1u);
    CHECK_EQ(graph.degree(a), 2u);  // петля считается дважды
    CHECK_EQ(graph.edgeDegree(a, a), 0u);
}

TEST("Graph: степени вершин")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    const VertexId c = graph.addVertex("c");
    graph.addEdge(a, b);
    graph.addEdge(a, c);
    graph.addEdge(c, a);
    CHECK_EQ(graph.outDegree(a), 2u);
    CHECK_EQ(graph.inDegree(a), 1u);
    CHECK_EQ(graph.degree(a), 3u);
    CHECK_EQ(graph.degree(b), 1u);
    CHECK_THROWS_AS(graph.degree(999), GraphError);
    CHECK_THROWS_AS(graph.inDegree(999), GraphError);
    CHECK_THROWS_AS(graph.outDegree(999), GraphError);
}

TEST("Graph: степень ребра")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    const VertexId c = graph.addVertex("c");
    const VertexId d = graph.addVertex("d");
    graph.addEdge(a, b);
    graph.addEdge(b, a);
    graph.addEdge(a, c);
    graph.addEdge(c, b);
    graph.addEdge(c, d);
    CHECK_EQ(graph.edgeDegree(a, b), 3u);  // b->a, a->c, c->b
    CHECK_EQ(graph.edgeDegree(c, d), 2u);  // a->c, c->b
    CHECK_THROWS_AS(graph.edgeDegree(d, c), GraphError);
}

TEST("Graph: removeEdge")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(a, b);
    graph.removeEdge(a, b);
    CHECK(!graph.hasEdge(a, b));
    CHECK_EQ(graph.edgeCount(), 0u);
    CHECK_EQ(graph.degree(a), 0u);
    CHECK_EQ(graph.degree(b), 0u);
    CHECK_THROWS_AS(graph.removeEdge(a, b), GraphError);
    CHECK_THROWS_AS(graph.removeEdge(a, 999), GraphError);
}

TEST("Graph: removeVertex удаляет инцидентные рёбра (в т. ч. петли)")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    const VertexId c = graph.addVertex("c");
    graph.addEdge(a, b);
    graph.addEdge(b, a);
    graph.addEdge(b, b);
    graph.addEdge(b, c);
    graph.addEdge(a, c);
    graph.removeVertex(b);
    CHECK(!graph.hasVertex(b));
    CHECK_EQ(graph.vertexCount(), 2u);
    CHECK_EQ(graph.edgeCount(), 1u);
    CHECK(graph.hasEdge(a, c));
    CHECK_EQ(graph.degree(a), 1u);
    CHECK_EQ(graph.degree(c), 1u);
    CHECK_THROWS_AS(graph.removeVertex(b), GraphError);
}

TEST("Graph: eraseVertex / eraseEdge по итераторам")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    const VertexId c = graph.addVertex("c");
    graph.addEdge(a, b);
    graph.addEdge(a, c);
    graph.addEdge(b, c);

    auto edgeIt = graph.eraseEdge(graph.findEdge(a, b));
    CHECK(!graph.hasEdge(a, b));
    CHECK(edgeIt != graph.endEdges());
    CHECK(*edgeIt == (Edge{a, c}));
    CHECK_THROWS_AS(graph.eraseEdge(graph.endEdges()), GraphError);

    auto vertexIt = graph.eraseVertex(graph.findVertex(b));
    CHECK(vertexIt != graph.endVertices());
    CHECK_EQ(vertexIt->id(), c);
    CHECK_EQ(graph.vertexCount(), 2u);
    CHECK_EQ(graph.edgeCount(), 1u);
    CHECK_THROWS_AS(graph.eraseVertex(graph.endVertices()), GraphError);
}

TEST("Graph: findVertex / findEdge / getVertex")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(a, b);
    CHECK(graph.findVertex(a) != graph.endVertices());
    CHECK(graph.findVertex(999) == graph.endVertices());
    CHECK(graph.findEdge(a, b) != graph.endEdges());
    CHECK(graph.findEdge(b, a) == graph.endEdges());
    CHECK(graph.findEdge(999, a) == graph.endEdges());
    CHECK_THROWS_AS(graph.getVertex(999), GraphError);
    const Graph& constGraph = graph;
    CHECK_THROWS_AS(constGraph.getVertex(999), GraphError);
    CHECK(constGraph.findVertex(999) == constGraph.cendVertices());
}

TEST("Graph: clear сбрасывает всё, включая нумерацию")
{
    Graph graph;
    graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(0, b);
    graph.clear();
    CHECK(graph.empty());
    CHECK_EQ(graph.edgeCount(), 0u);
    CHECK_EQ(graph.addVertex("x"), 0u);
}

TEST("Graph: копирование глубокое")
{
    Graph graph;
    const VertexId a = graph.addVertex("a");
    const VertexId b = graph.addVertex("b");
    graph.addEdge(a, b);

    Graph copy(graph);
    CHECK(copy == graph);
    copy.getVertex(a).value() = "z";
    copy.removeEdge(a, b);
    CHECK_EQ(graph.getVertex(a).value(), std::string("a"));
    CHECK(graph.hasEdge(a, b));

    Graph assigned;
    assigned = graph;
    CHECK(assigned == graph);
    CHECK(assigned.hasEdge(a, b));
}

TEST("Graph: сравнение графов")
{
    Graph first, second;
    CHECK(first == second);
    CHECK(!(first < second));
    CHECK(first <= second && first >= second);

    first.addVertex("a");
    CHECK(first != second);
    CHECK(second < first);   // префикс меньше
    CHECK(first > second);

    second.addVertex("b");
    CHECK(first < second);   // значения вершин: "a" < "b"

    Graph withEdge1, withEdge2;
    for (Graph* g : {&withEdge1, &withEdge2}) {
        g->addVertex("a");
        g->addVertex("a");
    }
    withEdge1.addEdge(0, 1);
    CHECK(withEdge1 != withEdge2);
    CHECK(withEdge2 < withEdge1);
    withEdge2.addEdge(0, 1);
    CHECK(withEdge1 == withEdge2);
}

TEST("Graph: вывод в поток")
{
    Graph graph;
    const VertexId a = graph.addVertex("x");
    const VertexId b = graph.addVertex("y");
    graph.addEdge(a, b);
    std::ostringstream out;
    out << graph;
    const std::string text = out.str();
    CHECK(text.find("0(x)") != std::string::npos);
    CHECK(text.find("1(y)") != std::string::npos);
    CHECK(text.find("0->1") != std::string::npos);
}

TEST("Graph<int>: ошибки и сообщения исключений")
{
    DirectedGraph<int> graph;
    const VertexId a = graph.addVertex(1);
    const VertexId b = graph.addVertex(2);
    graph.addEdge(a, b);
    CHECK_THROWS_AS(graph.addEdge(a, b), GraphError);
    CHECK_THROWS_AS(graph.edgeDegree(b, a), GraphError);
    CHECK_THROWS_AS(graph.removeEdge(b, a), GraphError);
    CHECK(graph.findEdge(b, a) == graph.endEdges());
    CHECK(graph.findEdge(99, a) == graph.endEdges());
    try {
        graph.addEdge(a, b);
        CHECK(false);
    } catch (const GraphError& error) {
        CHECK(std::string(error.what()).find("0 -> 1") != std::string::npos);
    }
    try {
        graph.removeEdge(b, a);
        CHECK(false);
    } catch (const GraphError& error) {
        CHECK(std::string(error.what()).find("1 -> 0") != std::string::npos);
    }
}

TEST("Graph<int>: сравнение графов по идентификаторам, значениям и рёбрам")
{
    using IntGraph = DirectedGraph<int>;
    IntGraph first, second;
    first.addVertex(1);
    second.addVertex(2);
    CHECK(first < second);
    CHECK(second > first);
    IntGraph third = first;
    third.addVertex(0);
    CHECK(first < third);
    CHECK(first != third);

    IntGraph e1, e2;
    for (IntGraph* g : {&e1, &e2}) {
        g->addVertex(0);
        g->addVertex(0);
        g->addVertex(0);
    }
    e1.addEdge(0, 1);
    e2.addEdge(0, 2);
    CHECK(e1 < e2);
    CHECK(e2 > e1);
    e2.removeEdge(0, 2);
    e2.addEdge(1, 2);
    CHECK(e1 < e2);  // начало ребра 0 < 1
}
