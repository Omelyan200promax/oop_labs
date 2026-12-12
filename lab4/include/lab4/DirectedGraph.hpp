/**
 * @file DirectedGraph.hpp
 * @brief Обобщённый ориентированный граф на упорядоченных списках рёбер (вариант 2.1.8).
 */
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <map>
#include <ostream>
#include <string>
#include <utility>

#include "lab4/GraphElements.hpp"
#include "lab4/GraphIterators.hpp"

namespace lab4 {

/// @cond INTERNAL
namespace detail {

/**
 * @brief Лексикографическое трёхзначное сравнение двух последовательностей.
 * @return -1, 0 или 1.
 */
template <typename FirstIterator, typename SecondIterator, typename ElementComparison>
int compareSequences(FirstIterator firstBegin, FirstIterator firstEnd, SecondIterator secondBegin,
                     SecondIterator secondEnd, ElementComparison compareElements)
{
    for (; firstBegin != firstEnd && secondBegin != secondEnd; ++firstBegin, ++secondBegin) {
        const int elementResult = compareElements(*firstBegin, *secondBegin);
        if (elementResult != 0) {
            return elementResult;
        }
    }
    if (firstBegin == firstEnd && secondBegin == secondEnd) {
        return 0;
    }
    return firstBegin == firstEnd ? -1 : 1;
}

}  // namespace detail
/// @endcond

/**
 * @brief Ориентированный граф без кратных рёбер (петли допускаются).
 *
 * Внутреннее представление — упорядоченные списки рёбер: у каждой вершины есть
 * список исходящих рёбер (упорядочен по концу) и список входящих (упорядочен по началу).
 * Наружу представление не раскрывается: доступны только методы и итераторы.
 *
 * Вершины идентифицируются значениями VertexId, которые выдаёт addVertex().
 * Идентификаторы не переиспользуются, поэтому итераторы и идентификаторы
 * остальных вершин не изменяются при удалении.
 *
 * Определения:
 *  - степень вершины = число входящих + число исходящих рёбер (петля учитывается дважды);
 *  - степень ребра = число других рёбер, имеющих с ним общую вершину;
 *  - смежные вершины данной — вершины, в которые ведут её исходящие рёбра;
 *  - инцидентные вершине рёбра — все исходящие и все входящие рёбра.
 *
 * Инвалидация итераторов: удаление вершины или ребра инвалидирует только итераторы,
 * указывающие на удаляемые элементы (в том числе на рёбра, инцидентные удаляемой вершине).
 *
 * @tparam T Тип значения, хранимого в вершине.
 */
template <typename T>
class DirectedGraph {
public:
    /// @name Типы
    /// @{
    using value_type = T;
    using vertex_id_type = VertexId;
    using vertex_type = Vertex<T>;
    using edge_type = Edge;
    using size_type = std::size_t;
    /// @}

    /// @name Итераторы по вершинам
    /// @{
    using vertex_iterator = detail::VertexIterator<T, false>;
    using const_vertex_iterator = detail::VertexIterator<T, true>;
    using reverse_vertex_iterator = std::reverse_iterator<vertex_iterator>;
    using const_reverse_vertex_iterator = std::reverse_iterator<const_vertex_iterator>;
    /// @}

    /// @name Итераторы по рёбрам (рёбра неизменяемы, поэтому константный вариант совпадает с обычным)
    /// @{
    using edge_iterator = detail::EdgeIterator<T>;
    using const_edge_iterator = edge_iterator;
    using reverse_edge_iterator = std::reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = reverse_edge_iterator;
    /// @}

    /// @name Итераторы по рёбрам, инцидентным вершине
    /// @{
    using incident_edge_iterator = detail::IncidentEdgeIterator<T>;
    using const_incident_edge_iterator = incident_edge_iterator;
    using reverse_incident_edge_iterator = std::reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = reverse_incident_edge_iterator;
    /// @}

    /// @name Итераторы по смежным вершинам
    /// @{
    using adjacent_iterator = detail::AdjacentIterator<T, false>;
    using const_adjacent_iterator = detail::AdjacentIterator<T, true>;
    using reverse_adjacent_iterator = std::reverse_iterator<adjacent_iterator>;
    using const_reverse_adjacent_iterator = std::reverse_iterator<const_adjacent_iterator>;
    /// @}

    /// Создаёт пустой граф.
    DirectedGraph() = default;

    /// Конструктор копирования (глубокое копирование вершин и рёбер).
    DirectedGraph(const DirectedGraph& other) = default;

    /// Присваивание копированием.
    DirectedGraph& operator=(const DirectedGraph& other) = default;

    /// Деструктор; память освобождается стандартными контейнерами.
    ~DirectedGraph() = default;

    /// @return true, если в графе нет вершин.
    bool empty() const noexcept { return vertices_.empty(); }

    /// Удаляет все вершины и рёбра; нумерация идентификаторов начинается заново.
    void clear() noexcept
    {
        vertices_.clear();
        nextId_ = 0;
        edgeCount_ = 0;
    }

    /// @return Количество вершин.
    size_type vertexCount() const noexcept { return vertices_.size(); }

    /// @return Количество рёбер.
    size_type edgeCount() const noexcept { return edgeCount_; }

    /// @return true, если вершина с таким идентификатором есть в графе.
    bool hasVertex(VertexId id) const { return vertices_.contains(id); }

    /// @return true, если в графе есть ребро from -> to.
    bool hasEdge(VertexId from, VertexId to) const
    {
        const auto source = vertices_.find(from);
        return source != vertices_.end() && source->second.outgoing.contains(Edge{from, to});
    }

    /**
     * @brief Степень вершины: число входящих плюс число исходящих рёбер.
     * @throws GraphError если вершины нет.
     */
    size_type degree(VertexId id) const { return inDegree(id) + outDegree(id); }

    /// @brief Число входящих рёбер. @throws GraphError если вершины нет.
    size_type inDegree(VertexId id) const { return requireRecord(id).incoming.size(); }

    /// @brief Число исходящих рёбер. @throws GraphError если вершины нет.
    size_type outDegree(VertexId id) const { return requireRecord(id).outgoing.size(); }

    /**
     * @brief Степень ребра: число других рёбер, имеющих с ним общую вершину.
     * @throws GraphError если ребра нет.
     */
    size_type edgeDegree(VertexId from, VertexId to) const
    {
        requireEdge(from, to);
        const size_type fromIncident = incidentEdgeCount(requireRecord(from));
        if (from == to) {
            return fromIncident - 1;
        }
        const size_type toIncident = incidentEdgeCount(requireRecord(to));
        const size_type edgesBetween = hasEdge(to, from) ? 2 : 1;
        return fromIncident + toIncident - edgesBetween - 1;
    }

    /**
     * @brief Добавляет вершину.
     * @param value Значение вершины.
     * @return Идентификатор новой вершины.
     */
    VertexId addVertex(T value)
    {
        const VertexId id = nextId_;
        vertices_.emplace_hint(vertices_.end(), id, detail::VertexRecord<T>{Vertex<T>(id, std::move(value)), {}, {}});
        ++nextId_;
        return id;
    }

    /**
     * @brief Добавляет ребро from -> to.
     * @throws GraphError если одной из вершин нет или такое ребро уже есть.
     */
    void addEdge(VertexId from, VertexId to)
    {
        detail::VertexRecord<T>& source = requireRecord(from);
        detail::VertexRecord<T>& target = requireRecord(to);
        const Edge edge{from, to};
        if (!source.outgoing.insert(edge).second) {
            throw GraphError("Ребро " + describe(from, to) + " уже существует");
        }
        target.incoming.insert(edge);
        ++edgeCount_;
    }

    /**
     * @brief Удаляет вершину вместе со всеми инцидентными рёбрами.
     * @throws GraphError если вершины нет.
     */
    void removeVertex(VertexId id)
    {
        detachEdges(id);
        vertices_.erase(id);
    }

    /**
     * @brief Удаляет ребро from -> to.
     * @throws GraphError если ребра нет.
     */
    void removeEdge(VertexId from, VertexId to)
    {
        requireEdge(from, to);
        const Edge edge{from, to};
        requireRecord(from).outgoing.erase(edge);
        requireRecord(to).incoming.erase(edge);
        --edgeCount_;
    }

    /**
     * @brief Удаляет вершину по итератору.
     * @param position Итератор на удаляемую вершину этого графа.
     * @return Итератор на следующую вершину.
     * @throws GraphError если @p position равен endVertices().
     */
    vertex_iterator eraseVertex(const_vertex_iterator position)
    {
        if (position == cendVertices()) {
            throw GraphError("Нельзя удалить вершину по итератору end()");
        }
        detachEdges(position->id());
        return vertex_iterator(vertices_.erase(position.base()));
    }

    /**
     * @brief Удаляет ребро по итератору.
     * @param position Итератор на удаляемое ребро этого графа.
     * @return Итератор на следующее ребро.
     * @throws GraphError если @p position равен endEdges().
     */
    edge_iterator eraseEdge(const_edge_iterator position)
    {
        if (position == endEdges()) {
            throw GraphError("Нельзя удалить ребро по итератору end()");
        }
        const Edge edge = *position;
        const edge_iterator next = std::next(position);
        removeEdge(edge.from, edge.to);
        return next;
    }

    /// @name Доступ к вершинам
    /// @{

    /// @brief Вершина по идентификатору. @throws GraphError если вершины нет.
    vertex_type& getVertex(VertexId id) { return requireRecord(id).vertex; }

    /// @brief Вершина по идентификатору (только чтение). @throws GraphError если вершины нет.
    const vertex_type& getVertex(VertexId id) const { return requireRecord(id).vertex; }

    /// @return Итератор на вершину или endVertices(), если вершины нет.
    vertex_iterator findVertex(VertexId id) { return vertex_iterator(vertices_.find(id)); }

    /// @return Итератор на вершину или cendVertices(), если вершины нет.
    const_vertex_iterator findVertex(VertexId id) const { return const_vertex_iterator(vertices_.find(id)); }

    /// @return Итератор на ребро или endEdges(), если ребра нет.
    const_edge_iterator findEdge(VertexId from, VertexId to) const
    {
        const auto source = vertices_.find(from);
        if (source == vertices_.end()) {
            return endEdges();
        }
        const auto edge = source->second.outgoing.find(Edge{from, to});
        return edge == source->second.outgoing.end() ? endEdges() : edge_iterator(vertices_, source, edge);
    }
    /// @}

    /// @name Итераторы по вершинам
    /// @{
    vertex_iterator beginVertices() { return vertex_iterator(vertices_.begin()); }
    vertex_iterator endVertices() { return vertex_iterator(vertices_.end()); }
    const_vertex_iterator beginVertices() const { return cbeginVertices(); }
    const_vertex_iterator endVertices() const { return cendVertices(); }
    const_vertex_iterator cbeginVertices() const { return const_vertex_iterator(vertices_.begin()); }
    const_vertex_iterator cendVertices() const { return const_vertex_iterator(vertices_.end()); }
    reverse_vertex_iterator rbeginVertices() { return reverse_vertex_iterator(endVertices()); }
    reverse_vertex_iterator rendVertices() { return reverse_vertex_iterator(beginVertices()); }
    const_reverse_vertex_iterator crbeginVertices() const { return const_reverse_vertex_iterator(cendVertices()); }
    const_reverse_vertex_iterator crendVertices() const { return const_reverse_vertex_iterator(cbeginVertices()); }
    /// @}

    /// @name Итераторы по рёбрам
    /// @{
    edge_iterator beginEdges() const { return edge_iterator::begin(vertices_); }
    edge_iterator endEdges() const { return edge_iterator::end(vertices_); }
    const_edge_iterator cbeginEdges() const { return beginEdges(); }
    const_edge_iterator cendEdges() const { return endEdges(); }
    reverse_edge_iterator rbeginEdges() const { return reverse_edge_iterator(endEdges()); }
    reverse_edge_iterator rendEdges() const { return reverse_edge_iterator(beginEdges()); }
    const_reverse_edge_iterator crbeginEdges() const { return rbeginEdges(); }
    const_reverse_edge_iterator crendEdges() const { return rendEdges(); }
    /// @}

    /// @name Итераторы по рёбрам, инцидентным вершине (все методы бросают GraphError, если вершины нет)
    /// @{
    incident_edge_iterator beginIncidentEdges(VertexId id) const
    {
        return incident_edge_iterator::begin(requireRecord(id));
    }
    incident_edge_iterator endIncidentEdges(VertexId id) const { return incident_edge_iterator::end(requireRecord(id)); }
    const_incident_edge_iterator cbeginIncidentEdges(VertexId id) const { return beginIncidentEdges(id); }
    const_incident_edge_iterator cendIncidentEdges(VertexId id) const { return endIncidentEdges(id); }
    reverse_incident_edge_iterator rbeginIncidentEdges(VertexId id) const
    {
        return reverse_incident_edge_iterator(endIncidentEdges(id));
    }
    reverse_incident_edge_iterator rendIncidentEdges(VertexId id) const
    {
        return reverse_incident_edge_iterator(beginIncidentEdges(id));
    }
    const_reverse_incident_edge_iterator crbeginIncidentEdges(VertexId id) const { return rbeginIncidentEdges(id); }
    const_reverse_incident_edge_iterator crendIncidentEdges(VertexId id) const { return rendIncidentEdges(id); }
    /// @}

    /// @name Итераторы по смежным вершинам (все методы бросают GraphError, если вершины нет)
    /// @{
    adjacent_iterator beginAdjacentVertices(VertexId id)
    {
        return adjacent_iterator(&vertices_, requireRecord(id).outgoing.begin());
    }
    adjacent_iterator endAdjacentVertices(VertexId id)
    {
        return adjacent_iterator(&vertices_, requireRecord(id).outgoing.end());
    }
    const_adjacent_iterator beginAdjacentVertices(VertexId id) const { return cbeginAdjacentVertices(id); }
    const_adjacent_iterator endAdjacentVertices(VertexId id) const { return cendAdjacentVertices(id); }
    const_adjacent_iterator cbeginAdjacentVertices(VertexId id) const
    {
        return const_adjacent_iterator(&vertices_, requireRecord(id).outgoing.begin());
    }
    const_adjacent_iterator cendAdjacentVertices(VertexId id) const
    {
        return const_adjacent_iterator(&vertices_, requireRecord(id).outgoing.end());
    }
    reverse_adjacent_iterator rbeginAdjacentVertices(VertexId id)
    {
        return reverse_adjacent_iterator(endAdjacentVertices(id));
    }
    reverse_adjacent_iterator rendAdjacentVertices(VertexId id)
    {
        return reverse_adjacent_iterator(beginAdjacentVertices(id));
    }
    const_reverse_adjacent_iterator crbeginAdjacentVertices(VertexId id) const
    {
        return const_reverse_adjacent_iterator(cendAdjacentVertices(id));
    }
    const_reverse_adjacent_iterator crendAdjacentVertices(VertexId id) const
    {
        return const_reverse_adjacent_iterator(cbeginAdjacentVertices(id));
    }
    /// @}

    /// @name Сравнение графов
    /// Графы сравниваются лексикографически: сначала последовательности вершин
    /// (идентификатор, затем значение), затем последовательности рёбер.
    /// Для сравнения T должен поддерживать operator<.
    /// @{
    friend bool operator==(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) == 0; }
    friend bool operator!=(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) != 0; }
    friend bool operator<(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) < 0; }
    friend bool operator>(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) > 0; }
    friend bool operator<=(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) <= 0; }
    friend bool operator>=(const DirectedGraph& left, const DirectedGraph& right) { return left.compare(right) >= 0; }
    /// @}

private:
    using Record = detail::VertexRecord<T>;

    static std::string describe(VertexId from, VertexId to)
    {
        return std::to_string(from) + " -> " + std::to_string(to);
    }

    static size_type incidentEdgeCount(const Record& record)
    {
        const bool hasLoop = record.outgoing.contains(Edge{record.vertex.id(), record.vertex.id()});
        return record.outgoing.size() + record.incoming.size() - (hasLoop ? 1 : 0);
    }

    Record& requireRecord(VertexId id)
    {
        const auto found = vertices_.find(id);
        if (found == vertices_.end()) {
            throw GraphError("Вершина " + std::to_string(id) + " не найдена");
        }
        return found->second;
    }

    const Record& requireRecord(VertexId id) const
    {
        const auto found = vertices_.find(id);
        if (found == vertices_.end()) {
            throw GraphError("Вершина " + std::to_string(id) + " не найдена");
        }
        return found->second;
    }

    void requireEdge(VertexId from, VertexId to) const
    {
        if (!hasEdge(from, to)) {
            throw GraphError("Ребро " + describe(from, to) + " не найдено");
        }
    }

    /// Удаляет все рёбра, инцидентные вершине, из списков соседних вершин и уменьшает счётчик рёбер.
    void detachEdges(VertexId id)
    {
        Record& record = requireRecord(id);
        for (const Edge& edge : record.outgoing) {
            if (edge.to != id) {
                vertices_.at(edge.to).incoming.erase(edge);
            }
        }
        for (const Edge& edge : record.incoming) {
            if (edge.from != id) {
                vertices_.at(edge.from).outgoing.erase(edge);
            }
        }
        edgeCount_ -= incidentEdgeCount(record);
    }

    int compare(const DirectedGraph& other) const
    {
        const int verticesResult = detail::compareSequences(
            cbeginVertices(), cendVertices(), other.cbeginVertices(), other.cendVertices(), compareVertices);
        if (verticesResult != 0) {
            return verticesResult;
        }
        return detail::compareSequences(beginEdges(), endEdges(), other.beginEdges(), other.endEdges(), compareEdges);
    }

    static int compareVertices(const Vertex<T>& left, const Vertex<T>& right)
    {
        if (left.id() != right.id()) {
            return left.id() < right.id() ? -1 : 1;
        }
        if (left.value() < right.value()) {
            return -1;
        }
        return right.value() < left.value() ? 1 : 0;
    }

    static int compareEdges(const Edge& left, const Edge& right)
    {
        if (left < right) {
            return -1;
        }
        return right < left ? 1 : 0;
    }

    detail::VertexMap<T> vertices_;
    VertexId nextId_ = 0;
    size_type edgeCount_ = 0;
};

/**
 * @brief Выводит граф: вершины и рёбра.
 *
 * Текстовое представление строится только с помощью итераторов графа и std::for_each.
 * Требует operator<< для T.
 *
 * @param output Поток вывода.
 * @param graph  Выводимый граф.
 * @return Тот же поток.
 */
template <typename T>
std::ostream& operator<<(std::ostream& output, const DirectedGraph<T>& graph)
{
    output << "Вершины:";
    std::for_each(graph.cbeginVertices(), graph.cendVertices(), [&output](const Vertex<T>& vertex) {
        output << ' ' << vertex.id() << '(' << vertex.value() << ')';
    });
    output << "\nРёбра:";
    std::for_each(graph.cbeginEdges(), graph.cendEdges(), [&output](const Edge& edge) {
        output << ' ' << edge.from << "->" << edge.to;
    });
    return output;
}

}  // namespace lab4
