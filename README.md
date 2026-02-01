# CascadeCBF

A header-only C++ library implementing multi-layer counting bloom filters for cardinality estimation of sparse spatial data.

## Features

- **CascadeCBF**: Multi-layer counting filter with cascading overflow via overflow bit protocol
- **Multiple Implementations**: 10 bloom filter variants with different trade-offs
- **Python Bindings**: pybind11 wrapper for Python integration
- **Experiments**: Benchmarks from the research paper

## Quick Start

```bash
# Clone with submodules
git clone --recursive https://github.com/your-org/cascade-cbf.git
cd cascade-cbf

# Or initialize submodules after clone
git submodule update --init --recursive

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)

# Run tests
./test_bloom_filter
./test_cascade_cbf
./test_spectral_bloom_filter
```

## Implementations

| Implementation | Description | Best For |
|----------------|-------------|----------|
| CascadeCBF | Multi-layer with overflow bit | Biased spatial data, high throughput |
| BloomFilter | Binary bloom filter | Simple membership, spatial rasterization |
| Spectral BF | Multiple variants (MS/MI/RM) | High-frequency detection |
| Count-Min Sketch | Probabilistic guarantees | Error-bounded counting |
| d-Left CBF | Cache-friendly with deletions | Cache-sensitive applications |
| Variable-Increment | 50% memory savings | Membership testing only |
| BlockedBF | Cache-line aligned | Memory-constrained systems |
| RegisterBlockedBF | 64-bit atomic masks | Very fast membership |
| SimdBF | AVX2 vectorized | High-throughput SIMD |
| PatternedSimdBF | Advanced SIMD | Best accuracy/throughput balance |

## Usage

```cpp
#include "cascade_cbf.hpp"
using namespace bf;

// Pre-defined 12+20 bit configuration
CCBF_12_20 filter;
filter.configure(8, {20, 14}, true);  // k=8, layer0=2^20, layer1=2^14, MI mode

std::vector<uint64_t> point = {123, 456};
for (int i = 0; i < 5000; ++i) filter.put(point);
uint64_t count = filter.get_min(point);  // Exactly 5000

// Multi-category support
filter.put({100, 200, 1});  // Category 1 at (100, 200)
filter.put({100, 200, 2});  // Category 2 at (100, 200)
uint64_t cat1 = filter.get_min({100, 200, 1});  // Isolated count for category 1
```

## Running Experiments

```bash
# Prepare datasets (requires HDF5 files in datasets/hdf5/)
uv sync
uv run datasets/utils/csv_to_hdf5.py --dataset all

# Run all experiments
./run_experiments.sh

# Results saved to results/ directory
```

## Dependencies

All dependencies are vendored as git submodules:
- **HighFive** - HDF5 C++ wrapper
- **tqdm-cpp** - Progress bars
- **pybind11** - Python bindings
- **boost-headers-only** - Boost utilities

System requirements:
- CMake 3.12+
- C++17 compiler with OpenMP
- HDF5 library (libhdf5-dev on Debian/Ubuntu)

## License

See LICENSE file.
