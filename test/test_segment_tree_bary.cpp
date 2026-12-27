#include "test_common.hpp"
#include "test_tree.hpp"
#include "util.hpp"

template <int i, template <uint32_t, class> typename Tree, typename Node>
struct test {
    static void run() {
        const uint64_t n = sizes[i];
        const uint32_t height = util::ceil_log(Node::fanout, n);
        typedef typename Tree<height, Node>::tree_type tree_type;
        test_tree<tree_type>(n);
        test<i + 1, Tree, Node>::run();
    }
};

template <template <uint32_t, class> typename Tree, typename Node>
struct test<sizeof(sizes) / sizeof(sizes[0]), Tree, Node> {
    static void run() {}
};

TEST_CASE("test segment_tree_bary_node64") {
    test<0, segment_tree_bary, node64>::run();
}

TEST_CASE("test segment_tree_bary_node64_restricted") {
    test<0, segment_tree_bary, node64_restricted>::run();
}

TEST_CASE("test segment_tree_bary_node256") {
    test<0, segment_tree_bary, node256>::run();
}

TEST_CASE("test segment_tree_bary_node256_restricted") {
    test<0, segment_tree_bary, node256_restricted>::run();
}

namespace {

template <uint32_t Height, typename Node>
void verify_edge_case(uint64_t n) {
    using tree_type = segment_tree_bary<Height, Node>;

    std::vector<int64_t> A(n);
    for (uint64_t i = 0; i != n; ++i) {
        int64_t v = static_cast<int64_t>((i * 1315423911ULL) % 2001ULL) - 1000;
        A[i] = v;
    }

    tree_type tree;
    tree.build(A.data(), n);
    REQUIRE(tree.size() == n);

    // 1. Exhaustive prefix-sum parity after build
    int64_t expected = 0;
    for (uint64_t i = 0; i != n; ++i) {
        expected += A[i];
        REQUIRE_MESSAGE(tree.sum(i) == expected,
                        "build parity mismatch for "
                            << tree_type::name() << " H=" << Height
                            << " n=" << n << " i=" << i);
    }

    // 2. Point updates including boundary indices and >256 flushes on index 0
    for (int step = 0; step < 260; ++step) {
        int8_t delta = static_cast<int8_t>((step % 2 == 0) ? 7 : -5);
        uint64_t idx = (step < 258) ? 0 : (n - 1);
        tree.update(idx, delta);
        A[idx] += delta;
    }
    const uint64_t boundaries[] = {
        0, n - 1, n / 2, Node::fanout > 0 ? Node::fanout - 1 : 0, Node::fanout};
    for (uint64_t idx : boundaries) {
        if (idx < n) {
            int8_t delta = (idx % 2 == 0) ? int8_t(19) : int8_t(-13);
            tree.update(idx, delta);
            A[idx] += delta;
        }
    }

    expected = 0;
    for (uint64_t i = 0; i != n; ++i) {
        expected += A[i];
        REQUIRE_MESSAGE(tree.sum(i) == expected,
                        "update parity mismatch for "
                            << tree_type::name() << " H=" << Height
                            << " n=" << n << " i=" << i);
    }

    // 3. Prefix-sum search (lower_bound on non-negative array) + rebuild reuse
    std::vector<int64_t> nonneg(n);
    std::vector<int64_t> prefix(n);
    int64_t total = 0;
    for (uint64_t i = 0; i != n; ++i) {
        nonneg[i] = static_cast<int64_t>((i % 17) + 1);
        total += nonneg[i];
        prefix[i] = total;
    }
    tree.build(nonneg.data(), n);  // rebuild into same instance after updates

    const int64_t probes[] = {0,         1,         nonneg[0], total / 3,
                              total / 2, total - 1, total};
    for (int64_t target : probes) {
        uint64_t lo = 0, hi = n;
        while (lo < hi) {
            uint64_t mid = lo + (hi - lo) / 2;
            if (tree.sum(mid) < target) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        uint64_t ref_idx = static_cast<uint64_t>(
            std::lower_bound(prefix.begin(), prefix.end(), target) -
            prefix.begin());
        REQUIRE_MESSAGE(lo == ref_idx, "search mismatch for "
                                           << tree_type::name()
                                           << " H=" << Height << " n=" << n
                                           << " target=" << target);
    }

    // 4. Narrow input type (int32_t) requiring 64-bit accumulation
    if (n <= 257) {
        std::vector<int32_t> narrow(n, 1000000000);
        tree.build(narrow.data(), n);
        for (uint64_t i = 0; i != n; ++i) {
            int64_t exp64 = static_cast<int64_t>(i + 1) * 1000000000LL;
            REQUIRE(tree.sum(i) == exp64);
        }
    }
}

template <typename Node>
void run_edge_suite() {
    static constexpr uint64_t edge_sizes[] = {
        1, 2, 15, 16, 63, 64, 65, 255, 256, 257, 4095, 4096, 4097, 10000};
    for (uint64_t n : edge_sizes) {
        if (n <= Node::fanout) { verify_edge_case<1, Node>(n); }
        if (n <= Node::fanout * Node::fanout) { verify_edge_case<2, Node>(n); }
        if (n <= Node::fanout * Node::fanout * Node::fanout) {
            verify_edge_case<3, Node>(n);
        }
    }
}

}  // namespace

TEST_CASE("test segment_tree_bary edge sizes parity and rebuild") {
    run_edge_suite<node64>();
    run_edge_suite<node64_restricted>();
    run_edge_suite<node256>();
    run_edge_suite<node256_restricted>();
}
