#define NPY_NO_DEPRECATED_API NPY_1_7_API_VERSION

#include <functional>
#include <iostream>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

namespace py = pybind11;

// Include binary BloomFilter implementation (must be first due to hashfn.hpp)
#include "bloom_filter.hpp"

// Include CascadeCBF implementation
#include "cascade_cbf.hpp"

// Include BlockedBF implementation
#include "blocked_bloom_filter.hpp"

// Type alias for binary BloomFilter
using BloomFilterDefault = BloomFilter<bool>;

// Type alias for default CascadeCBF
using CascadeCBFDefault = bf::CCBF_16_16;

// Python module definition
PYBIND11_MODULE(cascade_cbf, m) {
    m.doc() = "CascadeCBF: Multi-layer counting bloom filter for cardinality estimation";

    // ========================================================================
    // CascadeCBF Bindings
    // ========================================================================

    py::class_<CascadeCBFDefault>(m, "CascadeCBF")
        .def(py::init<>(), "Create an empty CascadeCBF filter")

        .def("configure",
             [](CascadeCBFDefault &self, unsigned k, std::vector<unsigned> logsizes, bool minimal_increment) {
                 if (logsizes.size() != 2) {
                     throw std::invalid_argument("CCBF_16_16 requires exactly 2 layer sizes");
                 }
                 std::array<unsigned, 2> arr = {logsizes[0], logsizes[1]};
                 self.configure(k, arr, minimal_increment);
             },
             py::arg("k"), py::arg("logsizes"), py::arg("minimal_increment") = false,
             "Configure the filter with k hash functions and layer sizes.\n\n"
             "Args:\n"
             "    k (int): Number of hash functions\n"
             "    logsizes (list): List of log2(layer_size) for each layer\n"
             "    minimal_increment (bool): Use conservative update (MI mode)")

        // Insert operations
        .def("put",
             &CascadeCBFDefault::put,
             py::arg("point"),
             "Insert a point (coordinate pair) into the filter.\n\n"
             "Args:\n"
             "    point (list): [x, y, ...] coordinates as uint64 values")

        // Query operations
        .def("get_bool",
             &CascadeCBFDefault::get_bool,
             py::arg("point"),
             "Check if a point exists (probabilistic membership test).\n\n"
             "Args:\n"
             "    point (list): [x, y, ...] coordinates\n"
             "Returns:\n"
             "    bool: True if point may exist (with false positives), False if definitely not")

        .def("get_min",
             &CascadeCBFDefault::get_min,
             py::arg("point"),
             "Get minimum count estimate across all hash functions (min-count estimator).\n\n"
             "Args:\n"
             "    point (list): [x, y, ...] coordinates\n"
             "Returns:\n"
             "    int: Estimated count/cardinality for this point")

        // Statistics
        .def("memory_usage",
             &CascadeCBFDefault::memory_usage,
             "Get total memory usage in bytes.\n\n"
             "Returns:\n"
             "    int: Total bytes used by all layers")

        .def("summary",
             &CascadeCBFDefault::summary,
             "Get detailed summary of filter state as JSON string.\n\n"
             "Returns:\n"
             "    str: JSON-formatted summary with layer statistics")

        .def("hash_k",
             &CascadeCBFDefault::hash_k,
             "Get number of hash functions.")

        .def("__repr__", [](const CascadeCBFDefault &f) {
            return "<CascadeCBF k=" + std::to_string(f.hash_k()) +
                   " memory=" + std::to_string(f.memory_usage()) + "B>";
        });

    // ========================================================================
    // Binary BloomFilter Bindings
    // ========================================================================

    py::class_<BloomFilterDefault>(m, "BloomFilter")
        .def(py::init<>(), "Create an empty binary bloom filter")

        .def("configure", &BloomFilterDefault::configure,
             py::arg("k"), py::arg("logm"),
             "Configure the filter with k hash functions and 2^logm bits")

        .def("put", &BloomFilterDefault::put,
             py::arg("point"),
             "Insert a point into the filter")

        .def("get", &BloomFilterDefault::get,
             py::arg("point"),
             "Check if a point exists in the filter")

        .def("clear", &BloomFilterDefault::clear,
             "Clear the filter and error correction data")

        .def("summary", &BloomFilterDefault::summary,
             "Get JSON summary of filter state")

        .def("add_error", &BloomFilterDefault::add_error,
             py::arg("point"),
             "Register a false positive for error correction")

        // Map a 2D numpy array to the filter
        .def("map", [](BloomFilterDefault &self, py::array_t<double> arr, uint64_t x, uint64_t y) {
            auto buf = arr.request();
            if (buf.ndim != 2) {
                throw std::runtime_error("Input array must be 2D");
            }
            double *ptr = static_cast<double*>(buf.ptr);
            size_t rows = buf.shape[0];
            size_t cols = buf.shape[1];

            for (size_t i = 0; i < rows; ++i) {
                for (size_t j = 0; j < cols; ++j) {
                    if (ptr[i * cols + j] != 0) {
                        self.put({x + i, y + j});
                    }
                }
            }
        }, py::arg("arr"), py::arg("x"), py::arg("y"),
           "Map non-zero values from a 2D array into the filter")

        // Add error correction for false positives
        .def("enforce", [](BloomFilterDefault &self, py::array_t<double> arr, uint64_t x, uint64_t y) {
            auto buf = arr.request();
            if (buf.ndim != 2) {
                throw std::runtime_error("Input array must be 2D");
            }
            double *ptr = static_cast<double*>(buf.ptr);
            size_t rows = buf.shape[0];
            size_t cols = buf.shape[1];

            // Find false positives (filter says yes, but array says no)
            for (size_t i = 0; i < rows; ++i) {
                for (size_t j = 0; j < cols; ++j) {
                    if (ptr[i * cols + j] == 0 && self.get({x + i, y + j})) {
                        self.add_error({static_cast<uint32_t>(x + i), static_cast<uint32_t>(y + j)});
                    }
                }
            }
        }, py::arg("arr"), py::arg("x"), py::arg("y"),
           "Find and register false positives for error correction")

        // Rasterize returns a numpy array
        .def("rasterize", [](BloomFilterDefault &self, uint64_t x, uint64_t y, uint32_t width, uint32_t height) {
            auto &storage = self.rasterize(x, y, width, height);
            py::array_t<double> result({height, width});
            auto buf = result.request();
            double *ptr = static_cast<double*>(buf.ptr);
            std::copy(storage.begin(), storage.end(), ptr);
            return result;
        }, py::arg("x"), py::arg("y"), py::arg("width"), py::arg("height"),
           "Rasterize a rectangular region into a numpy array")

        // Apply correction and return numpy array
        .def("correct", [](BloomFilterDefault &self, uint64_t x, uint64_t y, uint32_t width, uint32_t height) {
            auto &storage = self.apply_correction(x, y, width, height);
            py::array_t<double> result({height, width});
            auto buf = result.request();
            double *ptr = static_cast<double*>(buf.ptr);
            std::copy(storage.begin(), storage.end(), ptr);
            return result;
        }, py::arg("x"), py::arg("y"), py::arg("width"), py::arg("height"),
           "Apply error correction to rasterized region")

        // Serialization
        .def("get_buffer", [](BloomFilterDefault &self) {
            std::string buf;
            self.tobuffer(buf);
            return py::bytes(buf);
        }, "Serialize filter to bytes")

        .def("from_buffer", [](BloomFilterDefault &self, py::bytes data) {
            std::string buf = data;
            self._frombuffer(buf);
        }, py::arg("data"),
           "Deserialize filter from bytes")

        .def("__repr__", [](const BloomFilterDefault &g) {
            return "<BloomFilter size=" + std::to_string(g.filter.size()) + " bits>";
        });

    // ========================================================================
    // BlockedBloomFilter Bindings
    // ========================================================================

    // Expose IntraBlockStrategy enum for BlockedBloomFilter
    py::enum_<bf::IntraBlockStrategy>(m, "IntraBlockStrategy")
        .value("DOUBLE_HASH", bf::IntraBlockStrategy::DOUBLE_HASH)
        .value("PATTERN_LOOKUP", bf::IntraBlockStrategy::PATTERN_LOOKUP);

    py::class_<bf::BlockedBFConfig>(m, "BlockedBFConfig")
        .def(py::init<>())
        .def_readwrite("num_blocks", &bf::BlockedBFConfig::num_blocks,
            "Number of 256-bit blocks (direct mode, overrides expected_items if > 0)")
        .def_readwrite("hash_k", &bf::BlockedBFConfig::hash_k,
            "Number of hash functions (direct mode, required when num_blocks > 0)")
        .def_readwrite("expected_items", &bf::BlockedBFConfig::expected_items,
            "Expected number of items (legacy mode, used if num_blocks == 0)")
        .def_readwrite("false_positive_rate", &bf::BlockedBFConfig::false_positive_rate,
            "Target false positive rate (legacy mode)")
        .def_readwrite("intra_strategy", &bf::BlockedBFConfig::intra_strategy,
            "Intra-block hashing strategy (DOUBLE_HASH or PATTERN_LOOKUP)")
        .def_readwrite("pattern_table_size", &bf::BlockedBFConfig::pattern_table_size,
            "Pattern table size for PATTERN_LOOKUP (256, 512, 1024, or 2048)")
        .def("computed_k", &bf::BlockedBFConfig::computed_k,
            "Get computed k value")
        .def("computed_num_blocks", &bf::BlockedBFConfig::computed_num_blocks,
            "Get computed number of blocks")
        .def("computed_bits", &bf::BlockedBFConfig::computed_bits,
            "Get computed number of bits")
        .def("__repr__", &bf::BlockedBFConfig::to_string);

    using BlockedBF = bf::BlockedBloomFilter<>;
    py::class_<BlockedBF>(m, "BlockedBloomFilter")
        .def(py::init<const bf::BlockedBFConfig&>(),
             py::arg("config"),
             "Create a Blocked Bloom Filter with the given configuration")
        .def("put", &BlockedBF::put,
             py::arg("point"),
             "Insert a point (list of uint64 coordinates)")
        .def("query", &BlockedBF::get_bool,
             py::arg("point"),
             "Query membership for a point")
        .def("clear", &BlockedBF::clear,
             "Clear all blocks")
        .def("memory_bytes", &BlockedBF::memory_usage,
             "Get memory usage in bytes")
        .def("num_blocks", &BlockedBF::num_blocks,
             "Get number of blocks")
        .def("hash_k", &BlockedBF::hash_k,
             "Get number of hash functions")
        .def("summary", &BlockedBF::summary,
             "Get JSON summary of filter state")
        .def_readonly("config", &BlockedBF::config)
        .def("__repr__", [](const BlockedBF &f) {
            return "<BlockedBloomFilter blocks=" + std::to_string(f.num_blocks()) +
                   " k=" + std::to_string(f.hash_k()) +
                   " memory=" + std::to_string(f.memory_usage()) + "B>";
        });
}
