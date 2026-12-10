/**
 * @file GraphIterators.hpp
 * @brief Двунаправленные итераторы ориентированного графа (внутренняя реализация).
 *
 * Все итераторы удовлетворяют концепту std::bidirectional_iterator, поэтому для них
 * работают std::reverse_iterator и стандартные алгоритмы (std::for_each и т. д.).
 */
#pragma once

#include <cstddef>
#include <iterator>
#include <type_traits>

#include "lab4/GraphElements.hpp"

namespace lab4::detail {

/**
 * @brief Итератор по вершинам графа в порядке возрастания идентификаторов.
 * @tparam T       Тип значения вершины.
 * @tparam IsConst true — итератор только для чтения.
 */
template <typename T, bool IsConst>
class VertexIterator {
    using MapIterator = std::conditional_t<IsConst, typename VertexMap<T>::const_iterator,
                                           typename VertexMap<T>::iterator>;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Vertex<T>;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<IsConst, const Vertex<T>*, Vertex<T>*>;
    using reference = std::conditional_t<IsConst, const Vertex<T>&, Vertex<T>&>;

    VertexIterator() = default;

    /// Создаёт итератор из итератора внутреннего отображения.
    explicit VertexIterator(MapIterator position) : position_(position) {}

    /// Неявное преобразование изменяемого итератора в константный.
    template <bool OtherConst>
        requires(IsConst && !OtherConst)
    VertexIterator(const VertexIterator<T, OtherConst>& other) : position_(other.base())
    {
    }

    /// @return Итератор внутреннего отображения.
    MapIterator base() const { return position_; }

    reference operator*() const { return position_->second.vertex; }
    pointer operator->() const { return &position_->second.vertex; }

    VertexIterator& operator++()
    {
        ++position_;
        return *this;
    }

    VertexIterator operator++(int)
    {
        VertexIterator previous = *this;
        ++position_;
        return previous;
    }

    VertexIterator& operator--()
    {
        --position_;
        return *this;
    }

    VertexIterator operator--(int)
    {
        VertexIterator previous = *this;
        --position_;
        return previous;
    }

    friend bool operator==(const VertexIterator& left, const VertexIterator& right)
    {
        return left.position_ == right.position_;
    }

private:
    MapIterator position_{};
};

/**
 * @brief Итератор по вершинам, смежным данной (концы исходящих рёбер), в порядке возрастания идентификаторов.
 * @tparam T       Тип значения вершины.
 * @tparam IsConst true — итератор только для чтения.
 */
template <typename T, bool IsConst>
class AdjacentIterator {
    using MapPointer = std::conditional_t<IsConst, const VertexMap<T>*, VertexMap<T>*>;
    using ListIterator = OutgoingEdgeList::const_iterator;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Vertex<T>;
    using difference_type = std::ptrdiff_t;
    using pointer = std::conditional_t<IsConst, const Vertex<T>*, Vertex<T>*>;
    using reference = std::conditional_t<IsConst, const Vertex<T>&, Vertex<T>&>;

    AdjacentIterator() = default;

    /// Создаёт итератор по позиции в списке исходящих рёбер.
    AdjacentIterator(MapPointer vertices, ListIterator position) : vertices_(vertices), position_(position) {}

    /// Неявное преобразование изменяемого итератора в константный.
    template <bool OtherConst>
        requires(IsConst && !OtherConst)
    AdjacentIterator(const AdjacentIterator<T, OtherConst>& other) : vertices_(other.vertices_), position_(other.position_)
    {
    }

    reference operator*() const { return vertices_->find(position_->to)->second.vertex; }
    pointer operator->() const { return &**this; }

    AdjacentIterator& operator++()
    {
        ++position_;
        return *this;
    }

    AdjacentIterator operator++(int)
    {
        AdjacentIterator previous = *this;
        ++position_;
        return previous;
    }

    AdjacentIterator& operator--()
    {
        --position_;
        return *this;
    }

    AdjacentIterator operator--(int)
    {
        AdjacentIterator previous = *this;
        --position_;
        return previous;
    }

    friend bool operator==(const AdjacentIterator& left, const AdjacentIterator& right)
    {
        return left.position_ == right.position_;
    }

private:
    template <typename, bool>
    friend class AdjacentIterator;

    MapPointer vertices_ = nullptr;
    ListIterator position_{};
};

/**
 * @brief Итератор по всем рёбрам графа.
 *
 * Рёбра обходятся по вершинам в порядке возрастания идентификатора начала,
 * внутри вершины — в порядке возрастания конца. Рёбра неизменяемы, поэтому
 * итератор всегда доступен только для чтения.
 *
 * @tparam T Тип значения вершины.
 */
template <typename T>
class EdgeIterator {
    using MapIterator = typename VertexMap<T>::const_iterator;
    using ListIterator = OutgoingEdgeList::const_iterator;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Edge;
    using difference_type = std::ptrdiff_t;
    using pointer = const Edge*;
    using reference = const Edge&;

    EdgeIterator() = default;

    /// Создаёт итератор, указывающий на конкретное ребро.
    EdgeIterator(const VertexMap<T>& vertices, MapIterator vertex, ListIterator edge)
        : vertices_(&vertices), vertex_(vertex), edge_(edge)
    {
    }

    /// @return Итератор на первое ребро графа (или end(), если рёбер нет).
    static EdgeIterator begin(const VertexMap<T>& vertices)
    {
        EdgeIterator result(vertices, vertices.begin(), ListIterator{});
        result.skipVerticesWithoutEdges();
        return result;
    }

    /// @return Итератор «за последним ребром».
    static EdgeIterator end(const VertexMap<T>& vertices)
    {
        return EdgeIterator(vertices, vertices.end(), ListIterator{});
    }

    reference operator*() const { return *edge_; }
    pointer operator->() const { return &*edge_; }

    EdgeIterator& operator++()
    {
        ++edge_;
        if (edge_ == vertex_->second.outgoing.end()) {
            ++vertex_;
            skipVerticesWithoutEdges();
        }
        return *this;
    }

    EdgeIterator operator++(int)
    {
        EdgeIterator previous = *this;
        ++*this;
        return previous;
    }

    EdgeIterator& operator--()
    {
        if (isAtEnd() || edge_ == vertex_->second.outgoing.begin()) {
            do {
                --vertex_;
            } while (vertex_->second.outgoing.empty());
            edge_ = vertex_->second.outgoing.end();
        }
        --edge_;
        return *this;
    }

    EdgeIterator operator--(int)
    {
        EdgeIterator previous = *this;
        --*this;
        return previous;
    }

    friend bool operator==(const EdgeIterator& left, const EdgeIterator& right)
    {
        if (left.vertex_ != right.vertex_) {
            return false;
        }
        return left.isAtEnd() || left.edge_ == right.edge_;
    }

private:
    bool isAtEnd() const { return vertices_ != nullptr && vertex_ == vertices_->end(); }

    /// Переходит к ближайшей вершине (начиная с текущей), у которой есть исходящие рёбра.
    void skipVerticesWithoutEdges()
    {
        while (vertex_ != vertices_->end() && vertex_->second.outgoing.empty()) {
            ++vertex_;
        }
        if (vertex_ != vertices_->end()) {
            edge_ = vertex_->second.outgoing.begin();
        }
    }

    const VertexMap<T>* vertices_ = nullptr;
    MapIterator vertex_{};
    ListIterator edge_{};
};

/**
 * @brief Итератор по рёбрам, инцидентным вершине: сначала исходящие, затем входящие.
 *
 * Петля (ребро из вершины в неё же) обходится один раз. Рёбра неизменяемы,
 * поэтому итератор всегда доступен только для чтения.
 *
 * @tparam T Тип значения вершины.
 */
template <typename T>
class IncidentEdgeIterator {
    using OutgoingIterator = OutgoingEdgeList::const_iterator;
    using IncomingIterator = IncomingEdgeList::const_iterator;

public:
    using iterator_category = std::bidirectional_iterator_tag;
    using value_type = Edge;
    using difference_type = std::ptrdiff_t;
    using pointer = const Edge*;
    using reference = const Edge&;

    IncidentEdgeIterator() = default;

    /// @return Итератор на первое инцидентное ребро (или end(), если рёбер нет).
    static IncidentEdgeIterator begin(const VertexRecord<T>& record)
    {
        IncidentEdgeIterator result(record);
        if (record.outgoing.empty()) {
            result.enterIncomingPhase();
        } else {
            result.outgoing_ = record.outgoing.begin();
        }
        return result;
    }

    /// @return Итератор «за последним инцидентным ребром».
    static IncidentEdgeIterator end(const VertexRecord<T>& record)
    {
        IncidentEdgeIterator result(record);
        result.isIncomingPhase_ = true;
        result.incoming_ = record.incoming.end();
        return result;
    }

    reference operator*() const { return isIncomingPhase_ ? *incoming_ : *outgoing_; }
    pointer operator->() const { return &**this; }

    IncidentEdgeIterator& operator++()
    {
        if (isIncomingPhase_) {
            ++incoming_;
            skipLoopsForward();
            return *this;
        }
        ++outgoing_;
        if (outgoing_ == record_->outgoing.end()) {
            enterIncomingPhase();
        }
        return *this;
    }

    IncidentEdgeIterator operator++(int)
    {
        IncidentEdgeIterator previous = *this;
        ++*this;
        return previous;
    }

    IncidentEdgeIterator& operator--()
    {
        if (!isIncomingPhase_) {
            --outgoing_;
        } else if (!stepBackInIncoming()) {
            isIncomingPhase_ = false;
            outgoing_ = record_->outgoing.end();
            --outgoing_;
        }
        return *this;
    }

    IncidentEdgeIterator operator--(int)
    {
        IncidentEdgeIterator previous = *this;
        --*this;
        return previous;
    }

    friend bool operator==(const IncidentEdgeIterator& left, const IncidentEdgeIterator& right)
    {
        if (left.record_ != right.record_ || left.isIncomingPhase_ != right.isIncomingPhase_) {
            return false;
        }
        return left.isIncomingPhase_ ? left.incoming_ == right.incoming_ : left.outgoing_ == right.outgoing_;
    }

private:
    explicit IncidentEdgeIterator(const VertexRecord<T>& record) : record_(&record) {}

    static bool isLoop(const Edge& edge) { return edge.from == edge.to; }

    /// Переходит к входящим рёбрам; петли пропускаются, т. к. они уже обойдены среди исходящих.
    void enterIncomingPhase()
    {
        isIncomingPhase_ = true;
        incoming_ = record_->incoming.begin();
        skipLoopsForward();
    }

    void skipLoopsForward()
    {
        while (incoming_ != record_->incoming.end() && isLoop(*incoming_)) {
            ++incoming_;
        }
    }

    /// Сдвигает итератор назад по входящим рёбрам, минуя петли; false, если предыдущего нет.
    bool stepBackInIncoming()
    {
        IncomingIterator candidate = incoming_;
        while (candidate != record_->incoming.begin()) {
            --candidate;
            if (!isLoop(*candidate)) {
                incoming_ = candidate;
                return true;
            }
        }
        return false;
    }

    const VertexRecord<T>* record_ = nullptr;
    bool isIncomingPhase_ = false;
    OutgoingIterator outgoing_{};
    IncomingIterator incoming_{};
};

}  // namespace lab4::detail
