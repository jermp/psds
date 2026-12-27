#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

#include "macros.hpp"

namespace psds {

template <uint32_t Height, typename Node>
struct segment_tree_bary {
    static_assert(Height > 0);
    typedef segment_tree_bary<Height, Node> tree_type;

    segment_tree_bary()
        : m_size(0), m_num_nodes_per_level(nullptr), m_ptr(nullptr) {}

    template <typename T>
    void build(T const* input, uint64_t n) {
        assert(n > 0);
        m_size = n;
        std::vector<uint32_t> num_nodes_per_level(Height);
        uint64_t m = n;
        uint64_t total_nodes = 0;
        for (int h = Height - 1; h >= 0; --h) {
            m = std::ceil(static_cast<double>(m) / Node::fanout);
            num_nodes_per_level[h] = m;
            total_nodes += m;
        }
        assert(m == 1);

        uint64_t total_size =
            total_nodes * Node::bytes + Height * sizeof(uint32_t);
        m_data.resize(total_size);

        m_num_nodes_per_level = reinterpret_cast<uint32_t*>(m_data.data());
        for (uint32_t i = 0; i != Height; ++i) {
            m_num_nodes_per_level[i] = num_nodes_per_level[i];
        }
        m_ptr = m_data.data() + Height * sizeof(uint32_t);

        uint8_t* begin = m_data.data() + total_size;  // end

        uint64_t leaf_nodes = num_nodes_per_level[Height - 1];
        begin -= leaf_nodes * Node::bytes;
        uint8_t* out = begin;

        std::vector<int64_t> prev_sums;
        if constexpr (Height > 1) { prev_sums.resize(leaf_nodes); }

        uint64_t full_leaves = n / Node::fanout;
        for (uint64_t i = 0, base = 0; i != full_leaves;
             ++i, base += Node::fanout) {
            Node::build(input + base, out);
            if constexpr (Height > 1) {
                prev_sums[i] = Node(out).sum(Node::fanout - 1);
            }
            out += Node::bytes;
        }

        uint64_t rem = n % Node::fanout;
        if (rem != 0) {
            int64_t tmp[Node::fanout];
            uint64_t base = full_leaves * Node::fanout;
            for (uint64_t k = 0; k != rem; ++k) tmp[k] = input[base + k];
            std::fill(tmp + rem, tmp + Node::fanout, 0);
            Node::build(tmp, out);
            if constexpr (Height > 1) {
                prev_sums[full_leaves] = Node(out).sum(Node::fanout - 1);
            }
        }

        if constexpr (Height > 1) {
            int64_t tmp[Node::fanout];
            std::vector<int64_t> cur_sums;
            for (int h = Height - 2; h >= 0; --h) {
                uint64_t nodes = num_nodes_per_level[h];
                uint64_t prev_nodes = num_nodes_per_level[h + 1];
                begin -= nodes * Node::bytes;
                out = begin;
                if (h > 0) cur_sums.resize(nodes);

                for (uint64_t i = 0, base = 0; i != nodes;
                     ++i, base += Node::fanout) {
                    uint64_t count =
                        std::min<uint64_t>(Node::fanout, prev_nodes - base);
                    tmp[0] = 0;
                    uint64_t limit =
                        std::min<uint64_t>(count, Node::fanout - 1);
                    for (uint64_t k = 0; k != limit; ++k) {
                        tmp[k + 1] = prev_sums[base + k];
                    }
                    if (limit + 1 < Node::fanout) {
                        std::fill(tmp + limit + 1, tmp + Node::fanout, 0);
                    }

                    Node::build(tmp, out);
                    if (h > 0) {
                        int64_t total = Node(out).sum(Node::fanout - 1);
                        if (count == Node::fanout) {
                            total += prev_sums[base + Node::fanout - 1];
                        }
                        cur_sums[i] = total;
                    }
                    out += Node::bytes;
                }
                if (h > 0) prev_sums.swap(cur_sums);
            }
        }
    }

    static std::string name() {
        return "segment_tree_bary_" + Node::name();
    }

    uint32_t size() const {
        return m_size;
    }

    int64_t sum(uint64_t i) const {
        assert(i < size());
        if constexpr (Height == 1) { SUM_H1 }
        if constexpr (Height == 2) { SUM_H2 }
        if constexpr (Height == 3) { SUM_H3 }
        if constexpr (Height == 4) { SUM_H4 }
        if constexpr (Height == 5) { SUM_H5 }
    }

    void update(uint64_t i, int64_t delta) {
        assert(i < size());
        if constexpr (Height == 1) { UPDATE_H1 }
        if constexpr (Height == 2) { UPDATE_H2 }
        if constexpr (Height == 3) { UPDATE_H3 }
        if constexpr (Height == 4) { UPDATE_H4 }
        if constexpr (Height == 5) { UPDATE_H5 }
    }

private:
    uint32_t m_size;
    uint32_t* m_num_nodes_per_level;
    uint8_t* m_ptr;
    std::vector<uint8_t> m_data;
};

}  // namespace psds