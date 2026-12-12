/**
 * @file IteratorChecks.cpp
 * @brief Проверки на этапе компиляции: итераторы графа — двунаправленные итераторы STL.
 *
 * Файл не содержит исполняемого кода: он гарантирует, что любое изменение
 * итераторов, нарушающее концепт std::bidirectional_iterator, не соберётся.
 */
#include <iterator>
#include <string>

#include "lab4/DirectedGraph.hpp"

namespace lab4 {
namespace {

using Graph = DirectedGraph<std::string>;

static_assert(std::bidirectional_iterator<Graph::vertex_iterator>);
static_assert(std::bidirectional_iterator<Graph::const_vertex_iterator>);
static_assert(std::bidirectional_iterator<Graph::reverse_vertex_iterator>);
static_assert(std::bidirectional_iterator<Graph::const_reverse_vertex_iterator>);
static_assert(std::bidirectional_iterator<Graph::edge_iterator>);
static_assert(std::bidirectional_iterator<Graph::reverse_edge_iterator>);
static_assert(std::bidirectional_iterator<Graph::incident_edge_iterator>);
static_assert(std::bidirectional_iterator<Graph::reverse_incident_edge_iterator>);
static_assert(std::bidirectional_iterator<Graph::adjacent_iterator>);
static_assert(std::bidirectional_iterator<Graph::const_adjacent_iterator>);
static_assert(std::bidirectional_iterator<Graph::reverse_adjacent_iterator>);
static_assert(std::bidirectional_iterator<Graph::const_reverse_adjacent_iterator>);

}  // namespace
}  // namespace lab4
