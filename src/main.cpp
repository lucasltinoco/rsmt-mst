// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Benchmarking + correctness tests for Kruskal and Prim RMST.
//
// Build (standalone, no OpenROAD deps):
//   g++ -std=c++17 -O2 -I../include main.cpp -o rsmt_bench
//
// Run:
//   ./rsmt_bench

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "rsmt/Kruskal.h"
#include "rsmt/Prim.h"
#include "rsmt/PrimMinHeap.h"
#include "rsmt/Tree.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static std::vector<std::pair<int,int>> generateRandomPins(int n, int seed = 42)
{
  std::mt19937 rng(seed);
  std::uniform_int_distribution<int> dist(0, 10000);
  std::vector<std::pair<int,int>> pins(n);
  for (auto& [x, y] : pins) {
    x = dist(rng);
    y = dist(rng);
  }
  return pins;
}

static void splitXY(const std::vector<std::pair<int,int>>& pins,
                    std::vector<int>& xs,
                    std::vector<int>& ys)
{
  xs.resize(pins.size());
  ys.resize(pins.size());
  for (int i = 0; i < static_cast<int>(pins.size()); ++i) {
    xs[i] = pins[i].first;
    ys[i] = pins[i].second;
  }
}

using Clock = std::chrono::high_resolution_clock;
using Ms    = std::chrono::duration<double, std::milli>;

// ---------------------------------------------------------------------------
// Correctness checks
// ---------------------------------------------------------------------------

static bool checkTree(const rsmt::Tree& tree, int n)
{
  if (tree.branchCount() != n) {
    std::cerr << "  FAIL: branch count " << tree.branchCount() << " != " << n << "\n";
    return false;
  }
  // Every branch index must be in range
  for (int i = 0; i < n; ++i) {
    if (tree.branch[i].n < 0 || tree.branch[i].n >= n) {
      std::cerr << "  FAIL: branch[" << i << "].n = " << tree.branch[i].n << " out of range\n";
      return false;
    }
  }
  return true;
}

static void runCorrectnessTests()
{
  std::cout << "=== Correctness Tests ===\n";

  // Test 1: 2-pin net — both algorithms must agree
  {
    std::vector<int> x = {0, 10};
    std::vector<int> y = {0,  0};
    auto tk = rsmt::kruskalRMST(x, y, 0);
    auto tp = rsmt::primRMST(x, y, 0);
    auto tph = rsmt::primRMSTHeap(x, y, 0);
    bool ok = (tk.length == 10) && (tp.length == 10) && (tph.length == 10);
    std::cout << "  2-pin straight:  Kruskal=" << tk.length
              << "  Prim=" << tp.length
              << "  PrimHeap=" << tph.length
              << "  expected=10  " << (ok ? "PASS" : "FAIL") << "\n";
  }

  // Test 2: 4-pin square — MST wirelength must be 30
  {
    std::vector<int> x = {0, 10, 10,  0};
    std::vector<int> y = {0,  0, 10, 10};
    auto tk = rsmt::kruskalRMST(x, y, 0);
    auto tp = rsmt::primRMST(x, y, 0);
    auto tph = rsmt::primRMSTHeap(x, y, 0);
    // A square of side 10 → MST picks 3 edges of weight 10 → length = 30
    bool ok = (tk.length == 30) && (tp.length == 30) && (tph.length == 30);
    std::cout << "  4-pin square:    Kruskal=" << tk.length
              << "  Prim=" << tp.length
              << "  PrimHeap=" << tph.length
              << "  expected=30  " << (ok ? "PASS" : "FAIL") << "\n";
  }

  // Test 3: Same net — Kruskal and Prim must produce identical wirelength
  {
    auto pins = generateRandomPins(20, 7);
    std::vector<int> x, y;
    splitXY(pins, x, y);
    auto tk = rsmt::kruskalRMST(x, y, 0);
    auto tp = rsmt::primRMST(x, y, 0);
    auto tph = rsmt::primRMSTHeap(x, y, 0);
    bool ok = (tk.length == tp.length) && (tp.length == tph.length);
    std::cout << "  20-pin random:   Kruskal=" << tk.length
              << "  Prim=" << tp.length
              << "  PrimHeap=" << tph.length
              << "  " << (ok ? "MATCH (PASS)" : "MISMATCH (FAIL)") << "\n";
    checkTree(tk, 20);
    checkTree(tp, 20);
  }

  // Test 4: 5-pin L-shape from OpenROAD test/pd1
  {
    std::vector<int> x = {10, 50, 10, 90, 40};
    std::vector<int> y = {30, 10, 10, 50, 90};
    auto tk = rsmt::kruskalRMST(x, y, 0);
    auto tp = rsmt::primRMST(x, y, 0);
    auto tph = rsmt::primRMSTHeap(x, y, 0);
    bool ok = (tk.length == tp.length) && (tp.length == tph.length);
    std::cout << "  5-pin L-shape:   Kruskal=" << tk.length
              << "  Prim=" << tp.length
              << "  PrimHeap=" << tph.length
              << "  " << (ok ? "MATCH (PASS)" : "MISMATCH (FAIL)") << "\n";
  }

  std::cout << "\n";
}

// ---------------------------------------------------------------------------
// Benchmarks
// ---------------------------------------------------------------------------

static void runBenchmarks()
{
  std::cout << "=== Benchmarks (1000 random nets each) ===\n";
  std::cout << std::setw(8) << "n"
            << std::setw(18) << "Kruskal (ms)"
            << std::setw(18) << "Prim (ms)"
            << std::setw(18) << "PrimHeap (ms)"
            << std::setw(14) << "Kruskal WL"
            << std::setw(14) << "Prim WL"
            << std::setw(14) << "Heap WL"
            << "\n";
  std::cout << std::string(72, '-') << "\n";

  for (int n : {5, 10, 20, 50, 100, 200, 500}) {
    const int reps = (n <= 50) ? 1000 : 100;

    double kruskal_ms = 0, prim_ms = 0, heap_ms = 0;
    long long kruskal_wl = 0, prim_wl = 0, heap_wl = 0;

    for (int r = 0; r < reps; ++r) {
      auto pins = generateRandomPins(n, r);
      std::vector<int> x, y;
      splitXY(pins, x, y);

      {
        auto t0 = Clock::now();
        auto tree = rsmt::kruskalRMST(x, y, 0);
        kruskal_ms += Ms(Clock::now() - t0).count();
        kruskal_wl += tree.length;
      }
      {
        auto t0 = Clock::now();
        auto tree = rsmt::primRMST(x, y, 0);
        prim_ms  += Ms(Clock::now() - t0).count();
        prim_wl  += tree.length;
      }
      {
        auto t0 = Clock::now();
        auto tree = rsmt::primRMSTHeap(x, y, 0);
        heap_ms  += Ms(Clock::now() - t0).count();
        heap_wl  += tree.length;
      }
    }

    std::cout << std::setw(8) << n
              << std::setw(18) << std::fixed << std::setprecision(3) << kruskal_ms
              << std::setw(18) << std::fixed << std::setprecision(3) << prim_ms
              << std::setw(18) << std::fixed << std::setprecision(3) << heap_ms
              << std::setw(14) << kruskal_wl / reps
              << std::setw(14) << prim_wl    / reps
              << std::setw(14) << heap_wl    / reps
              << "\n";
  }
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------

int main()
{
  runCorrectnessTests();
  runBenchmarks();
  return 0;
}
