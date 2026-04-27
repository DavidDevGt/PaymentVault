# CONSTITUTION.md - PAYMENTS-CORE Architecture

This document describes the complete architecture, design principles, and implementation strategy for PAYMENTS-CORE.

## 1. VISIÓN Y PROBLEMA

### Problema
Necesidad de **rastrear y controlar pagos mensuales** con la capacidad de:
- Registrar ingresos y gastos con categorización
- Detectar patrones de gasto recurrente
- Generar reportes de control mensual
- Evolucionar la lógica sin modificar el código del core

### Solución: Vault Lite
Arquitectura de **dos capas** inspirada en Thought Machine Vault pero adaptada a escala personal:

1. **Platform Layer (C)**: Inmutable, eficiente, responsable de persistencia y APIs
2. **Configuration Layer (Lua)**: Flexible, dinámica, responsable de reglas y lógica de negocio

## 2. PRINCIPIOS ARQUITECTÓNICOS

| Principio | Descripción |
|-----------|-------------|
| **Separación de capas** | Platform ≠ Configuration |
| **Single source of truth** | Un ledger en SQLite |
| **API-first** | Todo accesible vía REST |
| **Portabilidad** | Datos abiertos, sin vendor lock-in |
| **Zero external deps** | Mínimas librerías externas |
| **Real-time ready** | Base para streaming futuro |

## 3. STACK TÉCNICO

| Componente | Tecnología | Razón |
|------------|-----------|-------|
| **Compilador** | GCC | C11 support, disponible en Raspbian |
| **Core** | C | Eficiencia en ARM, bajo overhead |
| **DB** | SQLite 3.x | Embedded, cero dependencias, ACID |
| **HTTP Server** | civetweb | Lightweight, embebido |
| **JSON** | jsmn | Parser minimal |
| **Config** | Lua 5.4 | Dinámico, embebible |
| **IPC** | Unix sockets + HTTP | Config reload sin reinicio |
| **Logging** | syslog | Integrado con systemd |

## 4. MODELO DE DATOS

### SQLite Schema

```sql
-- Tabla principal: ledger inmutable
CREATE TABLE transactions (
  id              INTEGER PRIMARY KEY AUTOINCREMENT,
  timestamp       DATETIME DEFAULT CURRENT_TIMESTAMP,
  amount          REAL NOT NULL CHECK(amount != 0),
  category        TEXT NOT NULL,
  type            TEXT NOT NULL CHECK(type IN ('income', 'expense', 'adjustment')),
  description     TEXT,
  recurring_id    INTEGER REFERENCES recurring_payments(id),
  metadata        JSON,
  is_deleted      BOOLEAN DEFAULT 0,
  created_at      DATETIME DEFAULT CURRENT_TIMESTAMP,
  updated_at      DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Tabla: pagos automáticos
CREATE TABLE recurring_payments (
  id              INTEGER PRIMARY KEY AUTOINCREMENT,
  category        TEXT NOT NULL,
  amount          REAL NOT NULL,
  description     TEXT,
  frequency       TEXT NOT NULL,
  day_of_month    INTEGER,
  next_run        DATE NOT NULL,
  enabled         BOOLEAN DEFAULT 1,
  created_at      DATETIME DEFAULT CURRENT_TIMESTAMP,
  updated_at      DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- Tabla: cache de resúmenes
CREATE TABLE monthly_summary (
  year_month      TEXT NOT NULL,
  category        TEXT NOT NULL,
  total_income    REAL DEFAULT 0,
  total_expense   REAL DEFAULT 0,
  balance         REAL DEFAULT 0,
  last_updated    DATETIME DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (year_month, category)
);

-- Tabla: reglas de presupuesto
CREATE TABLE budget_rules (
  id              INTEGER PRIMARY KEY,
  category        TEXT NOT NULL,
  monthly_limit   REAL,
  alert_threshold REAL,
  enabled         BOOLEAN DEFAULT 1
);

-- Tabla: versión del schema
CREATE TABLE _schema_version (
  version         INTEGER PRIMARY KEY
);
```

### Índices para Performance

```sql
CREATE INDEX idx_transactions_timestamp ON transactions(timestamp DESC);
CREATE INDEX idx_transactions_category ON transactions(category);
CREATE INDEX idx_transactions_type ON transactions(type);
CREATE INDEX idx_recurring_next_run ON recurring_payments(next_run);
CREATE INDEX idx_summary_year_month ON monthly_summary(year_month DESC);
```

## 5. STRUCTURE DEL PROYECTO

```
payments-core/
├── src/
│   ├── core/              # C implementation
│   │   ├── main.c         # Entry point, signal handling
│   │   ├── db.c           # SQLite wrapper, schema, migrations
│   │   ├── ledger.c       # Transaction CRUD operations
│   │   ├── api.c          # HTTP API (Hito 2)
│   │   └── config.c       # Lua integration (Hito 3)
│   └── config/            # Lua configuration files
│       ├── categories.lua  # Category definitions
│       ├── rules.lua       # Validation rules
│       ├── budget.lua      # Budget limits
│       └── reports.lua     # Report formatting
├── include/               # Header files
│   ├── db.h
│   ├── ledger.h
│   ├── api.h
│   └── config.h
├── tests/                 # Test suite
│   ├── test_basic.c
│   ├── test_db.c
│   ├── test_ledger.c
│   ├── test_runner.c
│   └── integration.sh
├── build/                 # Build artifacts (generated)
├── Makefile
├── README.md
├── CONSTITUTION.md        # This file
└── .gitignore
```

## 6. API ENDPOINTS

### Transactions
- `POST /api/v1/transactions` - Create transaction
- `GET /api/v1/transactions` - List with filters
- `DELETE /api/v1/transactions/:id` - Soft delete

### Reports
- `GET /api/v1/balance` - Current balance
- `GET /api/v1/summary/:month` - Monthly summary
- `GET /api/v1/export/csv?month=YYYY-MM` - Export CSV
- `GET /api/v1/export/json?year=YYYY` - Export JSON

### Admin
- `GET /api/v1/config` - Get config
- `POST /api/v1/config/reload` - Reload Lua config
- `POST /api/v1/batch/daily` - Process recurring
- `GET /api/v1/health` - Server status

## 7. CONFIGURATION LAYER (Lua)

### categories.lua
Define all transaction categories with metadata:

```lua
Categories = {
  income = {
    salary = { color = "#51cf66", description = "Main salary" },
  },
  expense = {
    rent = { color = "#ff6b6b", description = "Housing" },
  }
}
```

### rules.lua
Validation rules for transactions:

```lua
function validate_transaction(tx)
  if tx.amount == 0 then
    return { valid = false, errors = {"Amount cannot be zero"} }
  end
  return { valid = true }
end
```

### budget.lua
Monthly budget limits and alerts:

```lua
Budget = {
  monthly = {
    groceries = 5000.00,
  },
  alert_threshold = 0.80
}
```

### reports.lua
Report formatting functions:

```lua
function generate_markdown_summary(month)
  -- Format monthly summary as Markdown
end
```

## 8. DEVELOPMENT PHASES

### Hito 0: Setup Base ✓
- Git repo, directory structure
- Makefile with build system
- Header files with interfaces
- Stub implementations
- Basic documentation

### Hito 1: Ledger & Database (In Progress)
- Complete db.c with SQLite schema
- Full CRUD operations in ledger.c
- Transaction insert, update, delete
- Balance and summary queries
- Comprehensive test suite

### Hito 2: HTTP API Layer
- Embed civetweb HTTP server
- JSON parsing and generation
- REST endpoints for all operations
- Proper error handling
- Request validation

### Hito 3: Lua Configuration
- Embed Lua 5.4
- Load and parse Lua config files
- Transaction validation via Lua
- Category and budget management
- Dynamic config reload

### Hito 4: Export & Batch
- CSV export functionality
- JSON export
- Recurring payment processing
- Daily batch job
- Admin API endpoints

### Hito 5: Production
- Performance optimization
- Memory leak detection
- Syslog integration
- Systemd service file
- Deployment documentation

## 9. PERFORMANCE TARGETS

| Operation | Target | Notes |
|-----------|--------|-------|
| Insert transaction | < 5ms | Per transaction |
| Get balance | < 10ms | Caché potential |
| Month summary (1000 tx) | < 50ms | Aggregation |
| Export CSV (1 year) | < 1s | Disk I/O |
| Memory usage | < 50MB | Lua + SQLite + HTTP |
| HTTP throughput | > 50 req/s | Single-threaded OK |

## 10. HARDWARE TARGET

**Raspberry Pi Zero 2 W:**
- CPU: ARMv7 4-core @ 1.0 GHz
- RAM: 512 MB (no SWAP)
- Storage: microSD ext4
- Network: WiFi 2.4 GHz
- Power: ~2.5W idle

This is the baseline hardware. The application should run efficiently on this.

## 11. COMPILATION & DEPLOYMENT

### Compilation
```bash
make clean && make && make test
```

### Installation
```bash
sudo make install
sudo systemctl start payments-core
```

### Database Location
```bash
/var/lib/payments-core/ledger.db
```

### Configuration
```bash
/etc/payments-core/categories.lua
/etc/payments-core/rules.lua
/etc/payments-core/budget.lua
```

## 12. TESTING STRATEGY

### Unit Tests (C)
- Database initialization and schema
- CRUD operations
- Aggregation queries
- Error handling

### Integration Tests (curl)
- HTTP endpoints
- JSON request/response
- Authentication
- Error responses

### Performance Tests
- Apache bench for throughput
- SQLite EXPLAIN QUERY PLAN
- Memory profiling

### Manual Testing
```bash
./payments-core &
curl http://localhost:3000/api/v1/health
```

## 13. RISK MITIGATION

| Risk | Probability | Impact | Mitigation |
|------|------------|--------|-----------|
| SQLite lock | Medium | Low | Serial writes, no concurrent access |
| Memory overflow | Low | High | Malloc checks, query limits |
| Lua error | Medium | Low | Validation on load, error handling |
| Data corruption | Low | High | ACID transactions, WAL, backups |
| API injection | Low | Medium | Input validation, prepared statements |

## 14. FUTURE ENHANCEMENTS

### Phase 2: Analytics
- Web dashboard (React/Astro)
- Chart visualization (Recharts)
- Expense prediction

### Phase 3: Streaming
- Kafka integration
- Real-time alerts
- Device synchronization

### Phase 4: Mobile
- Flutter/React Native app
- Offline-first sync
- Mobile notifications

### Phase 5: Banking
- Open Banking API integration
- Automatic transaction import
- Intelligent reconciliation

## 15. REFERENCES

- Thought Machine Vault: Two-tier architecture inspiration
- SQLite: Database engine and best practices
- Lua: Configuration language
- civetweb: Embedded HTTP server
- jsmn: JSON parsing library

---

**Document Version:** 1.0
**Created:** 2025-04-27
**Last Updated:** 2025-04-27
**Author:** David (Josue David Vargas Lopez)
