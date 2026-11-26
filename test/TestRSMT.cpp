// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// GTest unit tests — mirrors OpenROAD's test/cpp/TestSteinerTreeBuilder.cpp style.
//
// Compile via CMake (GTest must be installed):
//   cmake -B build && cmake --build build && ctest --test-dir build

#include <cstdlib>
#include <vector>

#include "gtest/gtest.h"
#include "rsmt/Kruskal.h"
#include "rsmt/Prim.h"
#include "rsmt/Tree.h"

namespace rsmt {
namespace {

using std::vector;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static int treeLength(const Tree& tree)
{
  // Sum Manhattan distance for every non-self branch.
  // Each directed edge u->parent(u) appears exactly once
  // (the root points to itself, contributing 0), so no division by 2 needed.
  int len = 0;
  for (int i = 0; i < tree.branchCount(); ++i) {
    const Branch& b  = tree.branch[i];
    const Branch& nb = tree.branch[b.n];
    if (b.n != i) {  // skip the root self-loop
      len += std::abs(b.x - nb.x) + std::abs(b.y - nb.y);
    }
  }
  return len;
}

// ---------------------------------------------------------------------------
// 2-pin tests
// ---------------------------------------------------------------------------

TEST(KruskalTest, TwoPin)
{
  vector<int> x = {0, 10};
  vector<int> y = {0,  0};
  Tree t = kruskalRMST(x, y, 0);
  EXPECT_EQ(t.deg, 2);
  EXPECT_EQ(t.length, 10);
  EXPECT_EQ(treeLength(t), 10);
}

TEST(PrimTest, TwoPin)
{
  vector<int> x = {0, 10};
  vector<int> y = {0,  0};
  Tree t = primRMST(x, y, 0);
  EXPECT_EQ(t.deg, 2);
  EXPECT_EQ(t.length, 10);
  EXPECT_EQ(treeLength(t), 10);
}

// ---------------------------------------------------------------------------
// 4-pin square
// ---------------------------------------------------------------------------

TEST(KruskalTest, FourPinSquare)
{
  vector<int> x = {0, 10, 10,  0};
  vector<int> y = {0,  0, 10, 10};
  Tree t = kruskalRMST(x, y, 0);
  EXPECT_EQ(t.deg, 4);
  EXPECT_EQ(t.length, 30);
}

TEST(PrimTest, FourPinSquare)
{
  vector<int> x = {0, 10, 10,  0};
  vector<int> y = {0,  0, 10, 10};
  Tree t = primRMST(x, y, 0);
  EXPECT_EQ(t.deg, 4);
  EXPECT_EQ(t.length, 30);
}

// ---------------------------------------------------------------------------
// Kruskal and Prim must agree on wirelength
// ---------------------------------------------------------------------------

TEST(ConsistencyTest, SmallRandom)
{
  // 5-pin net from OpenROAD pd1 test
  vector<int> x = {10, 50, 10, 90, 40};
  vector<int> y = {30, 10, 10, 50, 90};
  Tree tk = kruskalRMST(x, y, 0);
  Tree tp = primRMST(x, y, 0);
  EXPECT_EQ(tk.length, tp.length);
}

TEST(ConsistencyTest, CollinearPoints)
{
  // All points on the x-axis → MST is a straight line
  vector<int> x = {0, 10, 30, 60};
  vector<int> y = {0,  0,  0,  0};
  Tree tk = kruskalRMST(x, y, 0);
  Tree tp = primRMST(x, y, 0);
  EXPECT_EQ(tk.length, 60);
  EXPECT_EQ(tp.length, 60);
}

TEST(ConsistencyTest, AllSamePoint)
{
  // Degenerate: all pins at the same location → wirelength 0
  vector<int> x = {5, 5, 5};
  vector<int> y = {5, 5, 5};
  Tree tk = kruskalRMST(x, y, 0);
  Tree tp = primRMST(x, y, 0);
  EXPECT_EQ(tk.length, 0);
  EXPECT_EQ(tp.length, 0);
}

// ---------------------------------------------------------------------------
// Branch array validity
// ---------------------------------------------------------------------------

TEST(ValidityTest, BranchIndicesInRange)
{
  vector<int> x = {0, 5, 10, 15, 20};
  vector<int> y = {0, 3,  1,  7,  4};
  for (const Tree& t : {kruskalRMST(x, y, 2), primRMST(x, y, 2)}) {
    ASSERT_EQ(t.branchCount(), 5);
    for (int i = 0; i < 5; ++i) {
      EXPECT_GE(t.branch[i].n, 0);
      EXPECT_LT(t.branch[i].n, 5);
    }
  }
}

}  // namespace
}  // namespace rsmt
