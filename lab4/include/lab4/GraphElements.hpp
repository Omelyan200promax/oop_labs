/**
 * @file GraphElements.hpp
 * @brief Элементы ориентированного графа: идентификатор, вершина, ребро, исключение.
 */
#pragma once

#include <compare>
#include <cstddef>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace lab4 {

/// Непрозрачный идентификатор вершины; выдаётся графом и никогда не переиспользуется.
using VertexId = std::size_t;

/**
 * @brief Исключение, выбрасываемое графом при ошибочной ситуации
 *        (нет вершины или ребра, повторное добавление ребра, недопустимый итератор).
 */
class GraphError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Ориентированное ребро: пара «откуда — куда».
 *
 * Аналог std::pair<VertexId, VertexId> с именованными полями.
 */
struct Edge {
    VertexId from;  ///< Вершина, из которой выходит ребро.
    VertexId to;    ///< Вершина, в которую входит ребро.

    /// Сравнение рёбер: сначала по началу, затем по концу.
    auto operator<=>(const Edge& other) const noexcept = default;
};

/**
 * @brief Вершина графа: неизменяемый идентификатор и хранимое значение.
 * @tparam T Тип значения, хранимого в вершине.
 */
template <typename T>
class Vertex {
public:
    /// Тип хранимого значения.
    using value_type = T;

    /**
     * @brief Создаёт вершину.
     * @param id    Идентификатор.
     * @param value Хранимое значение.
     */
    Vertex(VertexId id, T value) : id_(id), value_(std::move(value)) {}

    /// @return Идентификатор вершины.
    VertexId id() const noexcept { return id_; }

    /// @return Значение вершины (для изменения).
    T& value() noexcept { return value_; }

    /// @return Значение вершины (только для чтения).
    const T& value() const noexcept { return value_; }

private:
    VertexId id_;
    T value_;
};

/// @cond INTERNAL
namespace detail {

/// Порядок исходящих рёбер: по номеру конечной вершины.
struct EdgeByTarget {
    bool operator()(const Edge& left, const Edge& right) const noexcept { return left.to < right.to; }
};

/// Порядок входящих рёбер: по номеру начальной вершины.
struct EdgeBySource {
    bool operator()(const Edge& left, const Edge& right) const noexcept { return left.from < right.from; }
};

/// Упорядоченный список исходящих рёбер вершины.
using OutgoingEdgeList = std::set<Edge, EdgeByTarget>;

/// Упорядоченный список входящих рёбер вершины.
using IncomingEdgeList = std::set<Edge, EdgeBySource>;

/**
 * @brief Внутренняя запись о вершине: сама вершина и два упорядоченных списка рёбер.
 * @tparam T Тип значения вершины.
 */
template <typename T>
struct VertexRecord {
    Vertex<T> vertex;            ///< Вершина.
    OutgoingEdgeList outgoing;   ///< Исходящие рёбра, упорядоченные по концу.
    IncomingEdgeList incoming;   ///< Входящие рёбра, упорядоченные по началу.
};

/// Вершины графа, упорядоченные по идентификатору.
template <typename T>
using VertexMap = std::map<VertexId, VertexRecord<T>>;

}  // namespace detail
/// @endcond

}  // namespace lab4
