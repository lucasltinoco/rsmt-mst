// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Prim's algorithm using a binary min-heap (priority queue).
//
// Algorithm overview:
//   1. Initialize key[], parent[] and inMST[] → O(n).
//   2. Insert the driver into the binary min-heap → O(log n).
//   3. Repeat until the heap is empty:
//      - Extract the vertex with minimum key → O(log n).
//      - Relax all unvisited vertices → O(n).
//      - Insert updated priorities into the heap → O(log n) per insertion.
//   4. Pack the resulting MST into rsmt::Tree → O(n).
//
// Complexity analysis for a complete graph:
//   - Each vertex is extracted from the heap at most once successfully.
//   - Each iteration scans all n vertices to relax their connections.
//   - Each successful relaxation may insert a new heap entry.
//   - There can be O(n²) successful relaxations in total.
//   - Each heap insertion/extraction costs O(log n).
//
//   Total time: O(n² log n).
//   Auxiliary space: O(n²) due to potentially outdated heap entries.
//   Note: std::priority_queue does not support decrease-key, so we allow outdated entries
//         in the heap. These are ignored when extracted.
//
// Note: Unlike the dense Prim implementation (O(n²)), this version uses
// a binary min-heap. It is generally more suitable for sparse graphs,
// where the number of edges is significantly smaller than O(n²).
//
// Output: stt-compatible rsmt::Tree rooted at driver_index.

#pragma once

#include <cstdlib>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

#include "rsmt/Tree.h"

namespace rsmt {

inline Tree primRMSTHeap(const std::vector<int>& x,
                         const std::vector<int>& y,
                         int driver_index)
{
  const int n = static_cast<int>(x.size());
  const int INF = std::numeric_limits<int>::max();

  // Initialize auxiliary arrays: O(n) time and space.
  std::vector<int> key(n, INF);
  std::vector<int> parent(n, -1);
  std::vector<bool> inMST(n, false);

  // Min-heap storing pairs {key, vertex}.
  // The smallest key is always available at the top.
  using HeapNode = std::pair<int, int>;

  std::priority_queue<
      HeapNode,
      std::vector<HeapNode>,
      std::greater<HeapNode>
  > pq;

  // Initialize the source vertex: O(log n).
  key[driver_index] = 0;
  pq.push({0, driver_index});

  int total_length = 0;

  // Each vertex is successfully extracted at most once.
  // However, outdated entries may remain in the heap.
  while (!pq.empty()) {

    // Extract the vertex with the smallest key: O(log n).
    auto [current_key, u] = pq.top();
    pq.pop();

    // Ignore outdated entries or vertices already in the MST.
    // This is O(1).
    if (inMST[u] || current_key != key[u]) {
      continue;
    }

    inMST[u] = true;

    if (parent[u] != -1) {
      total_length += current_key;
    }

    // Relax all unvisited vertices.
    // Since the graph is complete, this scans up to n vertices
    // per successful extraction: O(n) per iteration.
    for (int v = 0; v < n; ++v) {

      if (inMST[v]) {
        continue;
      }

      // Manhattan distance calculation: O(1).
      int w = std::abs(x[u] - x[v]) +
              std::abs(y[u] - y[v]);

      if (w < key[v]) {
        key[v] = w;
        parent[v] = u;

        // Insert the updated priority: O(log n).
        // Old entries are not removed; they are ignored when extracted.
        pq.push({key[v], v});
      }
    }
  }

  // Pack the resulting MST into rsmt::Tree: O(n).
  Tree tree;
  tree.deg = n;
  tree.length = total_length;
  tree.branch.resize(n);

  for (int i = 0; i < n; ++i) {
    tree.branch[i].x = x[i];
    tree.branch[i].y = y[i];
    tree.branch[i].n = (parent[i] == -1) ? i : parent[i];
  }

  return tree;
}

} // namespace rsmt
