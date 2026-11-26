// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Prim's algorithm for the Rectilinear Minimum Spanning Tree (RMST).
//
// Algorithm overview:
//   Dense-graph Prim (O(n²)), which is optimal for complete graphs:
//   1. key[v]  = minimum edge weight to connect v to the MST so far (∞ init).
//   2. Repeat n times: pick the unvisited vertex with minimum key[], add it
//      to the MST, then relax keys of its unvisited neighbors.
//   Total: O(n²)  (better than Kruskal's O(n² log n) for dense graphs).
//
// Output: stt-compatible rsmt::Tree rooted at driver_index.

#pragma once

#include <cstdlib>
#include <limits>
#include <vector>

#include "rsmt/Tree.h"

namespace rsmt {

// ---------------------------------------------------------------------------
// primRMST
//   x, y         — coordinates of the n terminal nodes
//   driver_index — index of the driver/source node (root of the output tree)
//
// Returns a rsmt::Tree with:
//   - deg     = n
//   - length  = total RMST wirelength
//   - branch  = Flute-style adjacency rooted at driver_index
// ---------------------------------------------------------------------------
inline Tree primRMST(const std::vector<int>& x,
                     const std::vector<int>& y,
                     int driver_index)
{
  const int n   = static_cast<int>(x.size());
  const int INF = std::numeric_limits<int>::max();

  std::vector<int>  key(n, INF);     // cheapest edge weight to reach node i
  std::vector<int>  parent(n, -1);   // MST parent of node i
  std::vector<bool> inMST(n, false);

  key[driver_index] = 0;  // start from driver

  int total_length = 0;

  for (int iter = 0; iter < n; ++iter) {
    // --- Pick the unvisited node with minimum key (naive O(n) scan) ---
    int u   = -1;
    int best = INF;
    for (int v = 0; v < n; ++v) {
      if (!inMST[v] && key[v] < best) {
        best = key[v];
        u    = v;
      }
    }
    if (u == -1) {
      break;  // disconnected (should not happen with complete graph)
    }

    inMST[u] = true;
    if (parent[u] != -1) {
      total_length += key[u];
    }

    // --- Relax neighbors ---
    for (int v = 0; v < n; ++v) {
      if (inMST[v]) {
        continue;
      }
      int w = std::abs(x[u] - x[v]) + std::abs(y[u] - y[v]);
      if (w < key[v]) {
        key[v]    = w;
        parent[v] = u;
      }
    }
  }

  // --- Pack into rsmt::Tree (Flute-style) ---
  Tree tree;
  tree.deg    = n;
  tree.length = total_length;
  tree.branch.resize(n);

  for (int i = 0; i < n; ++i) {
    tree.branch[i].x = x[i];
    tree.branch[i].y = y[i];
    // Root node points to itself (Flute convention)
    tree.branch[i].n = (parent[i] == -1) ? i : parent[i];
  }

  return tree;
}

}  // namespace rsmt
