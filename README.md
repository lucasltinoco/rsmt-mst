# RSMT-MST — Rectilinear Minimum Spanning Tree

> **INE410104 Projeto e Análise de Algoritmos**  
> Kruskal and Prim algorithms for the RSMT problem,
> structured to mirror and interface with OpenROAD's `stt` module.

---

## Context

The **Rectilinear Steiner Minimum Tree (RSMT)** problem asks for the shortest
tree connecting a set of terminal points under the Manhattan (L1) distance
metric, optionally using extra *Steiner points*.

This project implements the first essential step: building the
**Rectilinear Minimum Spanning Tree (RMST)** — a valid upper bound on the
RSMT, and the foundation for algorithms like Prim-Dijkstra (already in
OpenROAD's `stt/src/pdr/`).

---

## Directory layout

```
rsmt-mst/
├── CMakeLists.txt
├── include/
│   └── rsmt/
│       ├── Tree.h       ← data structures (mirrors stt::Branch / stt::Tree)
│       ├── Kruskal.h    ← Kruskal RMST   O(n² log n)
│       └── Prim.h       ← Prim RMST      O(n²)
├── src/
│   └── main.cpp         ← benchmark + correctness harness (no deps)
└── test/
    └── TestRSMT.cpp     ← GTest unit tests (optional)
```

The `include/rsmt/` headers are **header-only** — no compilation needed to
use them in another project.

---

## Build & run

```bash
# Quick build (no GTest needed)
cd rsmt-mst
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/rsmt_bench

# With GTest (if installed)
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

Or compile directly without CMake:
```bash
g++ -std=c++17 -O2 -Iinclude src/main.cpp -o rsmt_bench && ./rsmt_bench
```

---

## Connection to OpenROAD `stt`

| OpenROAD path | Role | Our equivalent |
|---|---|---|
| `stt/include/stt/SteinerTreeBuilder.h` | Public API, `stt::Tree`, `stt::Branch` | `rsmt/Tree.h` (identical layout) |
| `stt/include/stt/pd.h` | `pdr::primDijkstra()` entry point | `rsmt/Prim.h` → `rsmt::primRMST()` |
| `stt/src/pdr/src/pd.cpp` | PD spanning tree (Prim-style) + steinerize | our `Prim.h` without steinerize |
| `stt/src/flt/flute.cpp` | FLUTE lookup-table Steiner tree | our `Kruskal.h` (different approach) |
| `stt/test/cpp/TestSteinerTreeBuilder.cpp` | GTest fixture | `test/TestRSMT.cpp` |

**Key difference**: OpenROAD's `primDijkstra` adds a *steinerize()* pass
after building the spanning tree.  Our implementation stops at the RMST —
adding steinerization is a natural extension for the paper.

---

## Algorithm complexity

| Algorithm | Time | Space |
|---|---|---|
| Kruskal RMST | O(n² log n) | O(n²) edges |
| Prim RMST (dense) | O(n²) | O(n) |
| OpenROAD PrimDijkstra | O(n² α(n)) + steinerize | O(n) |

For the dense complete graph over n terminals (the typical case in VLSI),
**Prim is strictly better than Kruskal**.

---

## Extension ideas (for the paper)

1. **Add steinerize()** — port `pdr::steinerize()` to reduce wirelength
   after the MST step.
2. **Benchmark vs OpenROAD** — call `pdr::primDijkstra` with `alpha=0` and
   compare wirelengths; they should match.
3. **GCD net benchmark** — parse `stt/test/gcd.nets` and run all three
   algorithms, plotting wirelength vs runtime.
4. **Asymptotic experiments** — run the benchmark for n ∈ {5…500} and fit
   the empirical curves to validate O(n²) vs O(n² log n).
