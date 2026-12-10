/**
 * @file graph_menu.cpp
 * @brief Реализация меню работы с ориентированным графом.
 */
#include "graph_menu.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace lab4::app {

namespace {

const std::vector<std::string> kSampleVertexValues{"A", "B", "C", "D", "E"};
const std::vector<std::pair<VertexId, VertexId>> kSampleEdges{{0, 1}, {0, 2}, {1, 2}, {2, 0}, {2, 3}, {3, 3}, {4, 0}};

std::string yesNo(bool value)
{
    return value ? "да" : "нет";
}

void printVertex(std::ostream& output, const Vertex<std::string>& vertex)
{
    output << ' ' << vertex.id() << '(' << vertex.value() << ')';
}

void printEdge(std::ostream& output, const Edge& edge)
{
    output << ' ' << edge.from << "->" << edge.to;
}

/// Печатает диапазон вершин в одной строке.
template <typename Iterator>
void printVertices(std::ostream& output, const std::string& label, Iterator first, Iterator last)
{
    output << label << ':';
    std::for_each(first, last, [&output](const Vertex<std::string>& vertex) { printVertex(output, vertex); });
    output << '\n';
}

/// Печатает диапазон рёбер в одной строке.
template <typename Iterator>
void printEdges(std::ostream& output, const std::string& label, Iterator first, Iterator last)
{
    output << label << ':';
    std::for_each(first, last, [&output](const Edge& edge) { printEdge(output, edge); });
    output << '\n';
}

}  // namespace

GraphMenu::GraphMenu(ConsoleIo& io) : io_(io) {}

void GraphMenu::run()
{
    const std::vector<MenuItem> items{
        {"Добавить вершину", [this] { addVertex(); }},
        {"Добавить ребро", [this] { addEdge(); }},
        {"Удалить вершину", [this] { removeVertex(); }},
        {"Удалить ребро", [this] { removeEdge(); }},
        {"Проверить наличие вершины", [this] { checkVertex(); }},
        {"Проверить наличие ребра", [this] { checkEdge(); }},
        {"Степень вершины", [this] { showVertexDegrees(); }},
        {"Степень ребра", [this] { showEdgeDegree(); }},
        {"Показать граф и количество вершин и рёбер", [this] { showGraph(); }},
        {"Обход вершин и рёбер (прямой и обратный)", [this] { showTraversals(); }},
        {"Рёбра, инцидентные вершине", [this] { showIncidentEdges(); }},
        {"Вершины, смежные вершине", [this] { showAdjacentVertices(); }},
        {"Удалить вершину по итератору", [this] { eraseVertexByIterator(); }},
        {"Удалить ребро по итератору", [this] { eraseEdgeByIterator(); }},
        {"Копирование, присваивание и сравнение графов", [this] { demonstrateCopyAndComparison(); }},
        {"Загрузить пример графа", [this] { loadSampleGraph(); }},
        {"Очистить граф", [this] { clearGraph(); }},
    };
    runMenuLoop(io_, "Ориентированный граф", items, "Назад");
}

VertexId GraphMenu::askVertexId(const std::string& prompt)
{
    return io_.askNumber<VertexId>(prompt);
}

void GraphMenu::addVertex()
{
    const std::string value = io_.askLine("Значение вершины: ");
    const VertexId id = graph_.addVertex(value);
    io_.out() << "Добавлена вершина с идентификатором " << id << ".\n";
}

void GraphMenu::addEdge()
{
    const VertexId from = askVertexId("Из вершины: ");
    const VertexId to = askVertexId("В вершину: ");
    graph_.addEdge(from, to);
    io_.out() << "Ребро добавлено.\n";
}

void GraphMenu::removeVertex()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    graph_.removeVertex(id);
    io_.out() << "Вершина удалена вместе с инцидентными рёбрами.\n";
}

void GraphMenu::removeEdge()
{
    const VertexId from = askVertexId("Из вершины: ");
    const VertexId to = askVertexId("В вершину: ");
    graph_.removeEdge(from, to);
    io_.out() << "Ребро удалено.\n";
}

void GraphMenu::checkVertex()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    io_.out() << "Вершина есть в графе: " << yesNo(graph_.hasVertex(id)) << '\n';
}

void GraphMenu::checkEdge()
{
    const VertexId from = askVertexId("Из вершины: ");
    const VertexId to = askVertexId("В вершину: ");
    io_.out() << "Ребро есть в графе: " << yesNo(graph_.hasEdge(from, to)) << '\n';
}

void GraphMenu::showVertexDegrees()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    io_.out() << "Степень: " << graph_.degree(id) << " (входящих: " << graph_.inDegree(id)
              << ", исходящих: " << graph_.outDegree(id) << ")\n";
}

void GraphMenu::showEdgeDegree()
{
    const VertexId from = askVertexId("Из вершины: ");
    const VertexId to = askVertexId("В вершину: ");
    io_.out() << "Степень ребра (число других рёбер с общей вершиной): " << graph_.edgeDegree(from, to) << '\n';
}

void GraphMenu::showGraph()
{
    io_.out() << graph_ << '\n';
    io_.out() << "Вершин: " << graph_.vertexCount() << ", рёбер: " << graph_.edgeCount()
              << ", граф пуст: " << yesNo(graph_.empty()) << '\n';
}

void GraphMenu::showTraversals()
{
    std::ostream& output = io_.out();
    printVertices(output, "Вершины, прямой порядок", graph_.cbeginVertices(), graph_.cendVertices());
    printVertices(output, "Вершины, обратный порядок", graph_.crbeginVertices(), graph_.crendVertices());
    printEdges(output, "Рёбра, прямой порядок", graph_.cbeginEdges(), graph_.cendEdges());
    printEdges(output, "Рёбра, обратный порядок", graph_.crbeginEdges(), graph_.crendEdges());
}

void GraphMenu::showIncidentEdges()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    std::ostream& output = io_.out();
    printEdges(output, "Инцидентные рёбра, прямой порядок", graph_.cbeginIncidentEdges(id), graph_.cendIncidentEdges(id));
    printEdges(output, "Инцидентные рёбра, обратный порядок", graph_.crbeginIncidentEdges(id),
               graph_.crendIncidentEdges(id));
}

void GraphMenu::showAdjacentVertices()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    std::ostream& output = io_.out();
    printVertices(output, "Смежные вершины, прямой порядок", graph_.cbeginAdjacentVertices(id),
                  graph_.cendAdjacentVertices(id));
    printVertices(output, "Смежные вершины, обратный порядок", graph_.crbeginAdjacentVertices(id),
                  graph_.crendAdjacentVertices(id));
}

void GraphMenu::eraseVertexByIterator()
{
    const VertexId id = askVertexId("Идентификатор вершины: ");
    const Graph::vertex_iterator position = graph_.findVertex(id);
    if (position == graph_.endVertices()) {
        throw GraphError("Вершина " + std::to_string(id) + " не найдена");
    }
    const Graph::vertex_iterator next = graph_.eraseVertex(position);
    io_.out() << "Вершина удалена. ";
    if (next == graph_.endVertices()) {
        io_.out() << "Следующей вершины нет.\n";
        return;
    }
    io_.out() << "Следующая вершина: " << next->id() << '\n';
}

void GraphMenu::eraseEdgeByIterator()
{
    const VertexId from = askVertexId("Из вершины: ");
    const VertexId to = askVertexId("В вершину: ");
    const Graph::edge_iterator position = graph_.findEdge(from, to);
    if (position == graph_.endEdges()) {
        throw GraphError("Ребро " + std::to_string(from) + " -> " + std::to_string(to) + " не найдено");
    }
    const Graph::edge_iterator next = graph_.eraseEdge(position);
    io_.out() << "Ребро удалено. ";
    if (next == graph_.endEdges()) {
        io_.out() << "Следующего ребра нет.\n";
        return;
    }
    io_.out() << "Следующее ребро: " << next->from << "->" << next->to << '\n';
}

void GraphMenu::demonstrateCopyAndComparison()
{
    const Graph copy(graph_);
    Graph assigned;
    assigned = graph_;
    Graph extended(graph_);
    extended.addVertex("лишняя");

    std::ostream& output = io_.out();
    output << "Копия == оригинал: " << yesNo(copy == graph_) << ", присвоенный == оригинал: "
           << yesNo(assigned == graph_) << '\n';
    output << "После добавления вершины в копию:\n"
           << "  == " << yesNo(extended == graph_) << ", != " << yesNo(extended != graph_) << '\n'
           << "  >  " << yesNo(extended > graph_) << ", <  " << yesNo(extended < graph_) << '\n'
           << "  >= " << yesNo(extended >= graph_) << ", <= " << yesNo(extended <= graph_) << '\n';
}

void GraphMenu::loadSampleGraph()
{
    graph_.clear();
    for (const std::string& value : kSampleVertexValues) {
        graph_.addVertex(value);
    }
    for (const auto& [from, to] : kSampleEdges) {
        graph_.addEdge(from, to);
    }
    io_.out() << "Загружен пример:\n" << graph_ << '\n';
}

void GraphMenu::clearGraph()
{
    graph_.clear();
    io_.out() << "Граф очищен.\n";
}

}  // namespace lab4::app
