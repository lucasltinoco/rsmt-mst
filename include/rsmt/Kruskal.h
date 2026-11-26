// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Kruskal's algorithm for the Rectilinear Minimum Spanning Tree (RMST).
//
// Algorithm overview:
//   1. Build all O(n²) candidate edges with Manhattan distance weights.
//   2. Sort edges by weight  → O(n² log n).
//   3. Union-Find greedy merge (classic Kruskal) → O(n² α(n)).
//   Total: O(n² log n).
//
// Output: stt-compatible rsmt::Tree with the RMST edges.
// Note: this produces a *spanning* tree, not necessarily a *Steiner* tree
// (Steiner points are not added here).  Your team can add a steinerize()
// step similar to OpenROAD's pdr::steinerize() to reduce wirelength further.

#pragma once

#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <vector>

#include "rsmt/Tree.h"

namespace rsmt {

// ---------------------------------------------------------------------------
// Union-Find (Disjoint-Set Union) with path compression + union by rank
// ---------------------------------------------------------------------------
struct UnionFind
{
  std::vector<int> parent, rank_;

  explicit UnionFind(int n) : parent(n), rank_(n, 0)
  {
    std::iota(parent.begin(), parent.end(), 0);  // parent[i] = i
  }

  int find(int x)
  {
    while (parent[x] != x) {
      parent[x] = parent[parent[x]];  // path compression (halving)
      x = parent[x];
    }
    return x;
  }

  // Returns true if the two nodes were in different components (i.e., merged).
  bool unite(int a, int b)
  {
    a = find(a);
    b = find(b);
    if (a == b) {
      return false;
    }
    if (rank_[a] < rank_[b]) {
      std::swap(a, b);
    }
    parent[b] = a;
    if (rank_[a] == rank_[b]) {
      ++rank_[a];
    }
    return true;
  }
};

// ---------------------------------------------------------------------------
// kruskalRMST
//   x, y         — coordinates of the n terminal nodes (index 0 … n-1)
//   driver_index — index of the driver/source node
//
// Returns a rsmt::Tree with:
//   - deg     = n  (number of terminals)
//   - length  = total RMST wirelength
//   - branch  = Flute-style adjacency (branch[i].n is i's parent in the MST
//               rooted at driver_index)
// ---------------------------------------------------------------------------
inline Tree kruskalRMST(const std::vector<int>& x,
                        const std::vector<int>& y,
                        int driver_index)
{
  const int n = static_cast<int>(x.size());

  // --- 1. Build candidate edge list ---
  struct Edge {
    int u, v, weight;
  };
  std::vector<Edge> edges;
  edges.reserve(n * (n - 1) / 2);

  for (int i = 0; i < n; ++i) {
    for (int j = i + 1; j < n; ++j) {
      int w = std::abs(x[i] - x[j]) + std::abs(y[i] - y[j]);
      edges.push_back({i, j, w});
    }
  }

  // --- 2. Sort by Manhattan weight ---
  std::sort(edges.begin(), edges.end(),
            [](const Edge& a, const Edge& b) { return a.weight < b.weight; });

  // --- 3. Kruskal greedy merge ---
  UnionFind uf(n);
  // parent_of[v] = u means u is the MST parent of v (rooted at driver_index)
  std::vector<int> parent_of(n, -1);
  int total_length = 0;
  int edges_added  = 0;

  for (const Edge& e : edges) {
    if (uf.unite(e.u, e.v)) {
      total_length += e.weight;
      // Record adjacency: arbitrarily assign u as parent of v
      // (we'll reroot below if needed)
      parent_of[e.v] = e.u;
      ++edges_added;
      if (edges_added == n - 1) {
        break;
      }
    }
  }

  // --- 4. Reroot the tree at driver_index (BFS) ---
  // Build adjacency list from parent_of[] (undirected)
  std::vector<std::vector<int>> adj(n);
  for (int v = 0; v < n; ++v) {
    if (parent_of[v] != -1) {
      adj[v].push_back(parent_of[v]);
      adj[parent_of[v]].push_back(v);
    }
  }

  // BFS from driver_index to assign directed parents
  std::vector<int> rooted_parent(n, -1);
  std::vector<bool> visited(n, false);
  std::vector<int> queue;
  queue.reserve(n);
  queue.push_back(driver_index);
  visited[driver_index] = true;

  for (int qi = 0; qi < static_cast<int>(queue.size()); ++qi) {
    int u = queue[qi];
    for (int v : adj[u]) {
      if (!visited[v]) {
        visited[v]       = true;
        rooted_parent[v] = u;
        queue.push_back(v);
      }
    }
  }

  // --- 5. Pack into rsmt::Tree (Flute-style) ---
  Tree tree;
  tree.deg    = n;
  tree.length = total_length;
  tree.branch.resize(n);

  for (int i = 0; i < n; ++i) {
    tree.branch[i].x = x[i];
    tree.branch[i].y = y[i];
    // Root node points to itself (Flute convention)
    tree.branch[i].n = (rooted_parent[i] == -1) ? i : rooted_parent[i];
  }

  return tree;
}

}  // namespace rsmt
