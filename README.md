# Capstone Project: Hybrid Inventory Manager

## Architecture

```
┌─────────────────────────────────────────┐
│           C++ UI Layer (main.cpp)       │
│  InventoryManager class · STL vector   │
│  sort / search / stats / ANSI colours  │
└──────────────┬──────────────────────────┘
               │  calls extern "C"
┌──────────────▼──────────────────────────┐
│           C Data Layer                  │
│  inventory.h  ─  Item struct + API     │
│  inventory.c  ─  binary file I/O       │
│  inventory.dat ─ persisted binary file │
└─────────────────────────────────────────┘
```

## Files

| File | Language | Role |
|---|---|---|
| `inventory.h` | C | `Item` struct definition + C API prototypes |
| `inventory.c` | C | Binary file CRUD (`fread`/`fwrite`) |
| `main.cpp` | C++ | `InventoryManager` class, STL, menu/UI |
| `Makefile` | — | One-command build |

## Compile & Run

```bash
# Requires g++ (GCC 9+ or Clang 10+)
make
./inventory_manager
```

Or manually:
```bash
g++ -std=c++17 -Wall -o inventory_manager main.cpp inventory.c
./inventory_manager
```

## Features (CRUD + extras)

| # | Feature | Notes |
|---|---|---|
| 1 | **View all** | Tabular output with ID, Name, Category, Qty, Price |
| 2 | **Add item** | Auto-incremented ID; appended to `inventory.dat` |
| 3 | **Update item** | In-place overwrite via `fseek` |
| 4 | **Delete item** | Rewrites file minus the deleted record |
| 5 | **Search** | Case-insensitive substring match on name/category |
| 6 | **Sort & view** | Name / Category / Qty / Price / ID (STL `std::sort`) |
| 7 | **Statistics** | Total SKUs, quantity, value, most expensive, categories |
| 8 | **Low-stock alert** | Filter items at or below a given quantity threshold |

## Data Persistence

All data is written to **`inventory.dat`** as raw binary records
(`sizeof(Item)` bytes each). The file survives program restarts.

## Design Notes

- The C layer knows nothing about C++ — it uses only `<stdio.h>` and `<stdlib.h>`.
- The C++ layer uses `extern "C"` linkage to call C functions safely.
- `std::vector<Item>` is the in-memory mirror of the file; writes go through the C API.
- ANSI escape codes provide coloured terminal output (works on Linux/macOS; use Windows Terminal on Windows).
