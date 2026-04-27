# PAYMENTS-CORE

Personal Payment Tracking System - Two-tier architecture inspired by Thought Machine Vault.

**Status:** Hito 0 (Foundation) ✓
**Platform:** Raspberry Pi Zero 2 W (armv7l) or any Linux/macOS system
**Language:** C11 + Lua 5.4

## Overview

PAYMENTS-CORE is a lightweight, efficient payment tracking system that separates concerns into two layers:

- **Platform Layer (C):** Immutable, efficient, responsible for persistence and APIs
- **Configuration Layer (Lua):** Flexible, dynamic, responsible for rules and business logic

Benefits:
- Change budgets, categories, or validation rules without recompiling
- Efficient on minimal hardware (< 50MB memory)
- SQLite for portable, schema-based persistence
- REST API for client-agnostic access

## Architecture

```
┌─────────────────────────┐
│  Frontend (HTTP REST)   │
└────────────┬────────────┘
             │
┌────────────▼────────────┐
│   API Layer (C)         │
└────────────┬────────────┘
             │
┌────────────▼────────────┐
│  Core Logic (C)         │
│ - Ledger, DB, Config    │
└────────────┬────────────┘
             │
┌────────────▼────────────┐
│  Lua Configuration      │
│ - Categories, Rules     │
└────────────┬────────────┘
             │
┌────────────▼────────────┐
│  SQLite Ledger          │
└─────────────────────────┘
```

## Building

### Requirements

**Debian/Raspbian:**
```bash
sudo apt-get install -y \
  build-essential \
  sqlite3 libsqlite3-dev \
  lua5.4 liblua5.4-dev \
  pkg-config
```

**macOS (with Homebrew):**
```bash
brew install sqlite lua@5.4 pkg-config
```

### Compilation

```bash
# Build the main binary
make

# Run tests
make test

# Clean build artifacts
make clean
```

### Executable Location

After successful compilation:
```bash
./payments-core --help
```

## Quick Start

```bash
# Compile
make

# Run with default settings (port 3000, in-memory DB for demo)
./payments-core

# In another terminal, test the API
curl http://localhost:3000/api/v1/health
```

## Development Phases

- **Hito 0:** ✓ Project setup, build system, structure
- **Hito 1:** Ledger & Database (SQLite CRUD, schema)
- **Hito 2:** HTTP API Layer (civetweb, REST endpoints)
- **Hito 3:** Lua Configuration (dynamic rules, validation)
- **Hito 4:** Export & Batch (CSV/JSON, recurring payments)
- **Hito 5:** Production (systemd, documentation)

## Project Structure

```
payments-core/
├── src/
│   ├── core/          # C source files
│   │   ├── main.c
│   │   ├── db.c       # SQLite wrapper
│   │   ├── ledger.c   # Transaction CRUD
│   │   ├── api.c      # HTTP API
│   │   └── config.c   # Lua integration
│   └── config/        # Lua configuration files
│       ├── categories.lua
│       ├── rules.lua
│       └── budget.lua
├── include/           # Header files (.h)
├── tests/             # Test suite
├── build/             # Build artifacts (generated)
├── Makefile           # Build configuration
└── README.md
```

## Documentation

- `README.md` - This file
- `CONSTITUTION.md` - Full architecture and design (TODO)
- `src/core/*.c` - Inline code documentation

## API Endpoints (Planned)

### Transactions
- `POST /api/v1/transactions` - Create transaction
- `GET /api/v1/transactions` - List transactions
- `DELETE /api/v1/transactions/:id` - Delete transaction

### Reports
- `GET /api/v1/balance` - Current balance
- `GET /api/v1/summary/:month` - Monthly summary
- `GET /api/v1/export/csv` - Export as CSV

### Administration
- `GET /api/v1/health` - Server status
- `POST /api/v1/config/reload` - Reload Lua config
- `POST /api/v1/batch/daily` - Process recurring payments

## Configuration

Configuration is managed through Lua files in `src/config/`:

```lua
-- categories.lua
Categories = {
  income = {
    salary = { color = "#51cf66" },
  },
  expense = {
    rent = { color = "#ff6b6b" },
  }
}
```

Changes take effect without restart via `POST /api/v1/config/reload`.

## Performance Targets

| Operation | Target | Hardware |
|-----------|--------|----------|
| Insert transaction | < 5ms | Raspi Zero 2 W |
| Get balance | < 10ms | Raspi Zero 2 W |
| Monthly summary | < 50ms | Raspi Zero 2 W |
| HTTP throughput | > 50 req/s | Raspi Zero 2 W |
| Memory usage | < 50MB | Raspi Zero 2 W |

## Contributing

This is a personal project. For suggestions or bug reports, please open an issue.

## License

See LICENSE file (if applicable).

---

**Created:** 2025-04-27
**Author:** David (Josue David Vargas Lopez)
**Version:** 1.0 (MVP)
