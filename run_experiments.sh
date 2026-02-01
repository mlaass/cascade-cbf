#!/usr/bin/env bash

# Experiment Runner Script
# Runs shortpaper experiments and collects results

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Build directory
BUILD_DIR="build"

# Check if build directory exists
if [ ! -d "$BUILD_DIR" ]; then
    echo -e "${RED}Error: Build directory $BUILD_DIR not found${NC}"
    echo "Please run 'mkdir build && cd build && cmake .. && make' first"
    exit 1
fi

# Create results directory structure
RESULTS_DIR="results"
mkdir -p "$RESULTS_DIR"/{k_sensitivity,multicategory_fair,timeseries,taxi,zipfian_memory,dataset_comparison,logs}

echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}CascadeCBF Experiment Runner${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""
echo -e "Results directory: ${GREEN}$RESULTS_DIR${NC}"
echo ""

# Track experiment status
declare -a PASSED=()
declare -a FAILED=()
TOTAL_START=$(date +%s)

# Function to run an experiment
run_experiment() {
    local name=$1
    local executable=$2
    local description=$3

    echo -e "${YELLOW}---${NC} ${BLUE}$name${NC} ${YELLOW}---${NC}"
    echo "$description"
    echo ""

    EXP_START=$(date +%s)

    if [ -f "$BUILD_DIR/$executable" ]; then
        if "$BUILD_DIR/$executable" > "$RESULTS_DIR/logs/${name}_output.log" 2>&1; then
            EXP_END=$(date +%s)
            DURATION=$((EXP_END - EXP_START))
            echo -e "${GREEN}✓ PASSED${NC} (${DURATION}s)"
            PASSED+=("$name")
        else
            EXP_END=$(date +%s)
            DURATION=$((EXP_END - EXP_START))
            echo -e "${RED}✗ FAILED${NC} (${DURATION}s)"
            echo -e "${YELLOW}  See log: $RESULTS_DIR/logs/${name}_output.log${NC}"
            FAILED+=("$name")
        fi
    else
        echo -e "${RED}✗ EXECUTABLE NOT FOUND${NC}"
        echo -e "${YELLOW}  Expected: $BUILD_DIR/$executable${NC}"
        FAILED+=("$name")
    fi

    echo ""
}

# Run experiments in order
echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Running Experiments${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

# 1. Quick baseline comparison
run_experiment \
    "compare_all" \
    "compare_all_implementations" \
    "Quick synthetic baseline (3 scenarios: tiny/medium/large budgets)"

# 2. K parameter sensitivity
run_experiment \
    "k_sensitivity" \
    "cbf_test_k_compare" \
    "K parameter sweep (k=1,2,4,8,16,32 on 100K points)"

# 3. Memory efficiency on Zipfian distribution
run_experiment \
    "zipfian_memory" \
    "cbf_test_zipfian_memory" \
    "Memory efficiency on Zipfian data distribution"

# 4. Fair multi-category comparison
run_experiment \
    "multicategory_fair" \
    "cbf_test_multicategory_fair" \
    "Multi-category isolation with fixed memory budget"

# 5. Time-series COVID-19 evolution
run_experiment \
    "timeseries" \
    "cbf_test_timeseries" \
    "COVID-19 time-series accuracy across snapshots"

# 6. NYC Taxi urban mobility
run_experiment \
    "taxi" \
    "cbf_test_taxi" \
    "NYC Taxi urban hotspot detection"

# 7. Dataset comparison (GDELT + COVID)
run_experiment \
    "dataset_compare" \
    "cbf_test_dataset_compare" \
    "Real HDF5 datasets comparison"

# Calculate total runtime
TOTAL_END=$(date +%s)
TOTAL_DURATION=$((TOTAL_END - TOTAL_START))
TOTAL_MINUTES=$((TOTAL_DURATION / 60))
TOTAL_SECONDS=$((TOTAL_DURATION % 60))

# Print summary
echo -e "${BLUE}========================================${NC}"
echo -e "${BLUE}Summary${NC}"
echo -e "${BLUE}========================================${NC}"
echo ""

echo -e "Total runtime: ${GREEN}${TOTAL_MINUTES}m ${TOTAL_SECONDS}s${NC}"
echo ""

echo -e "${GREEN}Passed:${NC} ${#PASSED[@]}"
for exp in "${PASSED[@]}"; do
    echo -e "  ${GREEN}✓${NC} $exp"
done
echo ""

if [ ${#FAILED[@]} -gt 0 ]; then
    echo -e "${RED}Failed:${NC} ${#FAILED[@]}"
    for exp in "${FAILED[@]}"; do
        echo -e "  ${RED}✗${NC} $exp"
    done
    echo ""
fi

echo -e "Results saved to: ${GREEN}$RESULTS_DIR/${NC}"
echo ""

# Exit with error if any experiments failed
if [ ${#FAILED[@]} -gt 0 ]; then
    exit 1
fi

exit 0
