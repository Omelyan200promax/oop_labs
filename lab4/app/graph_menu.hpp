/**
 * @file graph_menu.hpp
 * @brief Меню работы с ориентированным графом.
 */
#pragma once

#include <string>

#include "console_io.hpp"
#include "lab4/DirectedGraph.hpp"

namespace lab4::app {

/**
 * @brief Подменю: операции над ориентированным графом со строковыми значениями вершин.
 */
class GraphMenu {
public:
    /// @param io Ввод-вывод, через который работает меню.
    explicit GraphMenu(ConsoleIo& io);

    /// Запускает подменю.
    void run();

private:
    using Graph = DirectedGraph<std::string>;

    void addVertex();
    void addEdge();
    void removeVertex();
    void removeEdge();
    void checkVertex();
    void checkEdge();
    void showVertexDegrees();
    void showEdgeDegree();
    void showGraph();
    void showTraversals();
    void showIncidentEdges();
    void showAdjacentVertices();
    void eraseVertexByIterator();
    void eraseEdgeByIterator();
    void demonstrateCopyAndComparison();
    void loadSampleGraph();
    void clearGraph();

    VertexId askVertexId(const std::string& prompt);

    ConsoleIo& io_;
    Graph graph_;
};

}  // namespace lab4::app
