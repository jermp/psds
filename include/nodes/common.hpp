#pragma once

#include <algorithm>
#include <cstdint>

namespace psds {

template <typename T>
void build_node_prefix_sums(T const* input, uint8_t* out, uint64_t segment_size,
                            uint64_t bytes) {
    int64_t* summary = reinterpret_cast<int64_t*>(out);
    int64_t* keys = summary + segment_size;
    int64_t total = 0;
    for (uint64_t i = 0; i != segment_size; ++i) {
        summary[i] = total;
        int64_t acc = input[0];
        keys[0] = acc;
        for (uint64_t j = 1; j != segment_size; ++j) {
            acc += input[j];
            keys[j] = acc;
        }
        total += acc;
        input += segment_size;
        keys += segment_size;
    }
    uint64_t prefix_bytes =
        (segment_size + segment_size * segment_size) * sizeof(int64_t);
    if (bytes > prefix_bytes) { std::fill(out + prefix_bytes, out + bytes, 0); }
}

}  // namespace psds