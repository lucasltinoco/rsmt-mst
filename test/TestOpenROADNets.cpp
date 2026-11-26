// RSMT-MST Project — INE410104 Projeto e Análise de Algoritmos
// Tests using the EXACT same input nets from OpenROAD's stt test suite.
//
// OpenROAD test files consumed here:
//   - stt/test/pd1.tcl  → hand-crafted small nets (dup1..dup5)
//   - stt/test/pd2.tcl  → real VLSI coordinate nets (lalaland1, lalaland2)
//   - stt/test/gcd.nets → 145 real nets from gcd_nangate45_placed circuit
//
// OpenROAD expected outputs (.ok files) run PrimDijkstra with alpha > 0,
// which produces a *Steiner* tree (adds Steiner points beyond the MST).
// Our Kruskal/Prim produce only the MST, so:
//   - Our wirelength >= OpenROAD's wirelength  (we are an upper bound)
//   - Both our algorithms must agree with each other
//   - The gcd.nets benchmark measures real circuit performance

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "rsmt/Kruskal.h"
#include "rsmt/Prim.h"
#include "rsmt/Tree.h"

// ---------------------------------------------------------------------------
// gcd.nets parser
//   Format (from stt/test/stt_helpers.tcl and gcd.nets):
//
//   Net <net_name> <drvr_index>
//   <pin_name> <x> <y>
//   <pin_name> <x> <y>
//   ...
//   <blank line>
//   Net ...
// ---------------------------------------------------------------------------
namespace rsmt {
namespace test {

struct NetData
{
  std::string name;
  int         driver_index;
  std::vector<int> x, y;
};

static std::vector<NetData> parseNetsFile(const std::string& path)
{
  std::ifstream f(path);
  if (!f) {
    return {};
  }
  std::vector<NetData> nets;
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    std::istringstream hdr(line);
    std::string token;
    hdr >> token;
    if (token != "Net") {
      continue;
    }
    NetData nd;
    hdr >> nd.name >> nd.driver_index;
    // Read pin lines until blank
    while (std::getline(f, line) && !line.empty()) {
      std::istringstream pin(line);
      std::string pin_name;
      int px, py;
      pin >> pin_name >> px >> py;
      nd.x.push_back(px);
      nd.y.push_back(py);
    }
    if (!nd.x.empty()) {
      nets.push_back(std::move(nd));
    }
  }
  return nets;
}

// Path to OpenROAD's gcd.nets relative to the workspace root.
// Adjust if running from a different CWD.
static const char* kGcdNetsPath
    = "/home/lucasltinoco/workspace/OpenROAD/openroad/stt/test/gcd.nets";

}  // namespace test
}  // namespace rsmt

using namespace rsmt;
using namespace rsmt::test;

// ===========================================================================
// Tests from pd1.tcl — hand-crafted small nets
// (alpha=0.4 in OpenROAD; we compare our MST wirelengths, not the Steiner ones)
// ===========================================================================

// dup1: 4 pins, driver=0
// Coords: p0(0,0) p1(10,10) p2(10,20) p3(10,10)
// OpenROAD PD output: Wire length = 30
// MST upper bound: Kruskal=Prim must be <= their Steiner result is impossible
// (MST >= Steiner), but both our algorithms must agree.
TEST(OpenROADNets_pd1, dup1_AlgorithmsAgree)
{
  std::vector<int> x = {0,  10, 10, 10};
  std::vector<int> y = {0,  10, 20, 10};
  int drvr = 0;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  // Both algorithms find the same RMST wirelength
  EXPECT_EQ(tk.length, tp.length);
  // OpenROAD reports WL=30 with Steiner points; our MST must be >= 30
  EXPECT_GE(tk.length, 30);
  std::cout << "  dup1: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=30\n";
}

// dup2: 3 pins with duplicates, driver=2
// Coords: p0(29,43) p1(28,45) p2(28,44)
// OpenROAD PD output: Wire length = 3
TEST(OpenROADNets_pd1, dup2_AlgorithmsAgree)
{
  std::vector<int> x = {29, 28, 28};
  std::vector<int> y = {43, 45, 44};
  int drvr = 2;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, tp.length);
  EXPECT_GE(tk.length, 3);
  std::cout << "  dup2: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=3\n";
}

// dup3: 3 pins, driver=2
// Coords: p0(100,56) p1(65,37) p2(65,38)
// OpenROAD PD output: Wire length = 54
TEST(OpenROADNets_pd1, dup3_AlgorithmsAgree)
{
  std::vector<int> x = {100, 65, 65};
  std::vector<int> y = {56,  37, 38};
  int drvr = 2;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, tp.length);
  EXPECT_GE(tk.length, 54);
  std::cout << "  dup3: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=54\n";
}

// dup4: 2 coincident pins, driver=0
// OpenROAD PD output: Wire length = 0
TEST(OpenROADNets_pd1, dup4_ZeroLength)
{
  std::vector<int> x = {10, 10};
  std::vector<int> y = {10, 10};
  int drvr = 0;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, 0);
  EXPECT_EQ(tp.length, 0);
  std::cout << "  dup4: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=0\n";
}

// dup5: 4 pins with duplicates, driver=2
// OpenROAD PD output: Wire length = 7
TEST(OpenROADNets_pd1, dup5_AlgorithmsAgree)
{
  std::vector<int> x = {123, 123, 123, 122};
  std::vector<int> y = {209, 209, 215, 211};
  int drvr = 2;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, tp.length);
  EXPECT_GE(tk.length, 7);
  std::cout << "  dup5: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=7\n";
}

// ===========================================================================
// Tests from pd2.tcl — real VLSI coordinates
// ===========================================================================

// lalaland1: 11 pins, driver=0 — OpenROAD PD WL = 919025
TEST(OpenROADNets_pd2, lalaland1_AlgorithmsAgree)
{
  std::vector<int> x = {2013675, 1730950, 1742950, 1958747,
                        1919867, 1961350, 1874470, 1757627,
                        1965947, 2005787, 1965947};
  std::vector<int> y = {1174195, 624475,  751015,  834065,
                        767465,  840725,  807425,  854045,
                        1087145, 1127105, 1100465};
  int drvr = 0;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, tp.length);
  EXPECT_GE(tk.length, 919025);  // MST >= Steiner tree WL
  std::cout << "  lalaland1: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=919025\n";
}

// lalaland2: 30 pins, driver=0 — OpenROAD PD WL = 1246871
TEST(OpenROADNets_pd2, lalaland2_AlgorithmsAgree)
{
  std::vector<int> x = {
    2013675, 1705307, 1687067, 1710587, 1689417, 1701467, 1769627, 1711067,
    1694747, 1711547, 1666907, 1714427, 1782107, 1724987, 1712507, 1740347,
    1678427, 1745147, 1796987, 1745097, 1730950, 1742950, 1958747, 1919867,
    1961350, 1874470, 1757627, 1965947, 2005787, 1965947
  };
  std::vector<int> y = {
    1174195, 714185,  740825,  694205,  717715,  740825,  667565,  631135,
    597835,  697735,  731035,  724375,  680885,  640925,  607625,  711055,
    720845,  697735,  687545,  684415,  624475,  751015,  834065,  767465,
    840725,  807425,  854045,  1087145, 1127105, 1100465
  };
  int drvr = 0;
  Tree tk = kruskalRMST(x, y, drvr);
  Tree tp = primRMST(x, y, drvr);
  EXPECT_EQ(tk.length, tp.length);
  EXPECT_GE(tk.length, 1246871);
  std::cout << "  lalaland2: Kruskal=" << tk.length
            << "  Prim=" << tp.length
            << "  OpenROAD_PD=1246871\n";
}

// ===========================================================================
// gcd.nets — real benchmark: 145 nets from gcd_nangate45_placed circuit
// Both algorithms must agree on EVERY net.
// ===========================================================================

TEST(OpenROADNets_gcd, AllNetsKruskalEqualsPrim)
{
  const auto nets = parseNetsFile(kGcdNetsPath);
  ASSERT_GT(nets.size(), 0u) << "Could not read " << kGcdNetsPath;

  int mismatches  = 0;
  int skipped     = 0;  // single-pin nets
  long long kruskal_total = 0;
  long long prim_total    = 0;

  for (const auto& nd : nets) {
    if (nd.x.size() < 2) {
      ++skipped;
      continue;
    }
    Tree tk = kruskalRMST(nd.x, nd.y, nd.driver_index);
    Tree tp = primRMST(nd.x, nd.y, nd.driver_index);
    kruskal_total += tk.length;
    prim_total    += tp.length;
    if (tk.length != tp.length) {
      ++mismatches;
      ADD_FAILURE() << "Net '" << nd.name << "': Kruskal=" << tk.length
                    << " Prim=" << tp.length;
    }
  }

  std::cout << "  gcd.nets: " << nets.size() << " nets parsed, "
            << skipped << " skipped (single-pin)\n"
            << "  Total Kruskal WL = " << kruskal_total << "\n"
            << "  Total Prim    WL = " << prim_total    << "\n"
            << "  Mismatches: " << mismatches << "\n";

  EXPECT_EQ(mismatches, 0);
}

// Individual net from gcd.nets: the clock net (clk) has 36 sinks
TEST(OpenROADNets_gcd, ClkNetParsedCorrectly)
{
  const auto nets = parseNetsFile(kGcdNetsPath);
  ASSERT_GT(nets.size(), 0u);
  auto it = std::find_if(nets.begin(), nets.end(),
                         [](const NetData& n) { return n.name == "clk"; });
  ASSERT_NE(it, nets.end()) << "clk net not found in gcd.nets";
  EXPECT_EQ(it->driver_index, 0);
  EXPECT_EQ(static_cast<int>(it->x.size()), 36);  // 1 driver + 35 sinks

  Tree tk = kruskalRMST(it->x, it->y, it->driver_index);
  Tree tp = primRMST(it->x, it->y, it->driver_index);
  EXPECT_EQ(tk.length, tp.length);
  std::cout << "  clk net (36 pins): Kruskal=" << tk.length
            << "  Prim=" << tp.length << "\n";
}
