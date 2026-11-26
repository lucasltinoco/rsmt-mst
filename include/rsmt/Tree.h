// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Mirrors stt::Branch / stt::Tree from OpenROAD/openroad/stt so that results
// can be compared against the reference implementations (Flute, PrimDijkstra).

#pragma once

#include <cstdlib>
#include <vector>
#include <iostream>

namespace rsmt {

// A single branch of a Steiner/spanning tree.
// Identical layout to stt::Branch (OpenROAD/openroad/stt/include/stt/SteinerTreeBuilder.h).
struct Branch
{
  int x, y;  // starting point of the branch (terminal or Steiner node)
  int n;     // index of the neighbor this branch connects to
};

// A Rectilinear (Minimal) Spanning Tree encoded in Flute-style adjacency.
// branch[i].n == j  means node i connects to node j (Manhattan edges).
// Identical layout to stt::Tree.
struct Tree
{
  int deg;                    // number of terminal (sink/driver) nodes
  int length;                 // total Manhattan wirelength
  std::vector<Branch> branch; // size = deg + number_of_steiner_points

  int branchCount() const { return static_cast<int>(branch.size()); }

  // Recompute wirelength from branch array (useful for validation).
  int computeLength() const
  {
    int total = 0;
    for (const Branch& b : branch) {
      const Branch& nb = branch[b.n];
      total += std::abs(b.x - nb.x) + std::abs(b.y - nb.y);
    }
    // Each edge counted twice (once per endpoint) — divide by 2.
    return total / 2;
  }

  void print() const
  {
    std::cout << "Tree  deg=" << deg << "  length=" << length
              << "  branches=" << branchCount() << "\n";
    for (int i = 0; i < branchCount(); ++i) {
      std::cout << "  branch[" << i << "]  ("
                << branch[i].x << ", " << branch[i].y
                << ")  -> " << branch[i].n << "\n";
    }
  }
};

}  // namespace rsmt
