# PAYMENTS-CORE Deployment Guide

This guide explains how to compile, install, and deploy PAYMENTS-CORE on your system.

## System Requirements

### Minimum Requirements
- **CPU:** ARMv7 or x86_64
- **RAM:** 256 MB (512 MB recommended)
- **Storage:** 100 MB for installation
- **OS:** Debian/Raspbian or compatible

### Development Environment
- GCC 11+ or Clang 12+
- SQLite 3.30+
- Lua 5.4 (optional, for full functionality)
- pkg-config
- Make

### Runtime Requirements
- SQLite 3.30+
- Lua 5.4 (optional)
- curl (for batch processing)

## Compilation

### 1. Install Dependencies (Raspberry Pi Zero 2 W / Debian)

```bash
# Update package lists
sudo apt-get update

# Core dependencies
sudo apt-get install -y \
  build-essential \
  sqlite3 libsqlite3-dev \
  lua5.4 liblua5.4-dev \
  pkg-config \
  curl

# Optional: for development
sudo apt-get install -y \
  git \
  vim \
  tmux
```

### 2. Clone/Extract the Repository

```bash
git clone https://github.com/DavidDevGt/payments-core.git
cd payments-core
```

### 3. Compile the Binary

```bash
# Clean previous builds
make clean

# Compile
make

# Run tests (optional but recommended)
make test

# Expected output
./payments-core
# or
./test-runner
```

### 4. Verify Compilation

```bash
# Check binary exists
ls -lh payments-core
# Expected: executable, ~2-3 MB

# Test binary
./payments-core --help
```

## Installation

### 1. Create System User (Optional but Recommended)

```bash
# Create dedicated user for payments service
sudo useradd -r -s /usr/sbin/nologin -d /var/lib/payments-core payments

# Create home directory
sudo mkdir -p /var/lib/payments-core
sudo chown payments:payments /var/lib/payments-core
sudo chmod 750 /var/lib/payments-core
```

### 2. Install Binaries and Configuration

```bash
# Install using Makefile
sudo make install

# Manually verify installation
ls -l /usr/local/bin/payments-core
ls -l /etc/payments-core/

# Verify permissions
ls -la /var/lib/payments-core/
```

### 3. Create Database

```bash
# Initialize database (runs on first start)
# The binary will create ledger.db automatically

# Test database creation
sqlite3 /var/lib/payments-core/ledger.db "SELECT * FROM sqlite_master;"
```

## Deployment (systemd)

### 1. Install systemd Services

```bash
# Install service files
sudo cp payments-core.service /etc/systemd/system/
sudo cp payments-batch.service /etc/systemd/system/
sudo cp payments-batch.timer /etc/systemd/system/

# Reload systemd daemon
sudo systemctl daemon-reload
```

### 2. Start the Service

```bash
# Start the main service
sudo systemctl start payments-core

# Check status
sudo systemctl status payments-core

# Enable auto-start on boot
sudo systemctl enable payments-core
```

### 3. Enable Daily Batch Processing

```bash
# Start the timer
sudo systemctl start payments-batch.timer

# Check timer status
sudo systemctl status payments-batch.timer
systemctl list-timers payments-batch.timer

# Enable auto-start
sudo systemctl enable payments-batch.timer
```

### 4. Verify Service is Running

```bash
# Check if service is active
sudo systemctl is-active payments-core

# Check logs
sudo journalctl -u payments-core -f

# Test API endpoint
curl http://localhost:3000/api/v1/health | jq
```

## Configuration

### Directory Structure

```
/etc/payments-core/
├── categories.lua      # Transaction categories
├── rules.lua           # Validation rules
├── budget.lua          # Budget limits
└── reports.lua         # Report formatting

/var/lib/payments-core/
└── ledger.db           # SQLite database

/var/log/payments-core/
└── payments.log        # Application logs (via syslog)
```

### Editing Configuration

```bash
# Edit categories
sudo nano /etc/payments-core/categories.lua

# Edit budget limits
sudo nano /etc/payments-core/budget.lua

# Reload configuration without restart
curl -X POST http://localhost:3000/api/v1/config/reload

# Or using systemctl
sudo systemctl reload payments-core  # SIGHUP
```

## Usage

### API Endpoints

#### Health Check
```bash
curl http://localhost:3000/api/v1/health | jq
```

#### Create Transaction
```bash
curl -X POST http://localhost:3000/api/v1/transactions \
  -H "Content-Type: application/json" \
  -d '{
    "amount": -500.0,
    "category": "groceries",
    "type": "expense",
    "description": "Weekly shopping"
  }' | jq
```

#### Get Balance
```bash
curl http://localhost:3000/api/v1/balance | jq
```

#### List Transactions
```bash
curl "http://localhost:3000/api/v1/transactions?limit=20&offset=0" | jq
```

#### Export to CSV
```bash
curl "http://localhost:3000/api/v1/export/csv?month=2025-04" > payments-2025-04.csv
cat payments-2025-04.csv
```

#### Export to JSON
```bash
curl "http://localhost:3000/api/v1/export/json?year=2025" > payments-2025.json
jq . payments-2025.json
```

### Manual Batch Processing

```bash
# Trigger batch processing manually
curl -X POST http://localhost:3000/api/v1/batch/daily | jq

# Or via systemctl
sudo systemctl start payments-batch.service
```

## Monitoring and Logs

### View Logs

```bash
# Real-time logs
sudo journalctl -u payments-core -f

# Last 50 lines
sudo journalctl -u payments-core -n 50

# Logs from batch service
sudo journalctl -u payments-batch -f

# Full system log search
sudo journalctl -e | grep payments
```

### Monitor Service Status

```bash
# Watch service status
watch sudo systemctl status payments-core

# Check resource usage
ps aux | grep payments-core

# Monitor database size
ls -lh /var/lib/payments-core/ledger.db
du -sh /var/lib/payments-core/
```

## Troubleshooting

### Service Won't Start

```bash
# Check for errors
sudo systemctl status payments-core
sudo journalctl -u payments-core -e

# Verify database permissions
sudo ls -la /var/lib/payments-core/

# Test binary manually
sudo -u payments /usr/local/bin/payments-core --port 3000

# Check port availability
sudo lsof -i :3000
```

### Database Locked

```bash
# Check for stuck processes
sudo lsof | grep ledger.db

# Kill stuck processes
sudo pkill -f payments-core

# Restart service
sudo systemctl restart payments-core
```

### API Not Responding

```bash
# Check service is running
sudo systemctl is-active payments-core

# Check port is listening
sudo ss -tlnp | grep 3000

# Test with curl
curl -v http://localhost:3000/api/v1/health
```

### Memory Issues

```bash
# Check memory usage
free -m
watch -n 1 free -m

# Check process memory
ps aux | grep payments-core

# Enable swap (if needed)
sudo fallocate -l 1G /swapfile
sudo chmod 600 /swapfile
sudo mkswap /swapfile
sudo swapon /swapfile
```

## Backup and Recovery

### Backup Database

```bash
# Manual backup
sudo cp /var/lib/payments-core/ledger.db /var/lib/payments-core/ledger.db.backup

# Automated backup (add to crontab)
0 2 * * * /usr/bin/cp /var/lib/payments-core/ledger.db /var/lib/payments-core/ledger.db.$(date +\%Y\%m\%d)
```

### Export Data for Safety

```bash
# Export all data as JSON
curl "http://localhost:3000/api/v1/export/json?year=2025" > /backup/payments-2025.json

# Export as CSV
curl "http://localhost:3000/api/v1/export/csv?month=2025-04" > /backup/payments-2025-04.csv
```

### Restore Database

```bash
# Stop service
sudo systemctl stop payments-core

# Restore backup
sudo cp /var/lib/payments-core/ledger.db.backup /var/lib/payments-core/ledger.db

# Restart service
sudo systemctl start payments-core
```

## Uninstall

### Remove Systemd Services

```bash
# Stop services
sudo systemctl stop payments-core
sudo systemctl stop payments-batch.timer
sudo systemctl disable payments-core
sudo systemctl disable payments-batch.timer

# Remove service files
sudo rm /etc/systemd/system/payments-core.service
sudo rm /etc/systemd/system/payments-batch.service
sudo rm /etc/systemd/system/payments-batch.timer
sudo systemctl daemon-reload
```

### Remove Installation

```bash
# Using Makefile
sudo make uninstall

# Manual removal
sudo rm -f /usr/local/bin/payments-core
sudo rm -rf /etc/payments-core/
```

### Remove User and Data

```bash
# Keep data, just remove user
sudo userdel payments

# Remove everything (WARNING: data loss!)
sudo rm -rf /var/lib/payments-core/
```

## Security Considerations

### File Permissions

```bash
# Database should be readable/writable only by payments user
sudo chmod 600 /var/lib/payments-core/ledger.db
sudo chown payments:payments /var/lib/payments-core/ledger.db

# Configuration should be readable only
sudo chmod 644 /etc/payments-core/*.lua
sudo chown root:root /etc/payments-core/
```

### Network Security

```bash
# Default: only localhost
# To restrict further, use firewall:
sudo ufw default deny incoming
sudo ufw allow from 127.0.0.1 to any port 3000
sudo ufw enable

# Or use iptables:
sudo iptables -A INPUT -p tcp --dport 3000 -j DROP
sudo iptables -A INPUT -s 127.0.0.1 -p tcp --dport 3000 -j ACCEPT
```

## Performance Tuning

### SQLite Optimization

```bash
# Run VACUUM to optimize database
sqlite3 /var/lib/payments-core/ledger.db "VACUUM;"

# Analyze tables for better query plans
sqlite3 /var/lib/payments-core/ledger.db "ANALYZE;"

# Check index usage
sqlite3 /var/lib/payments-core/ledger.db ".indices"
```

### System Optimization for Raspberry Pi

```bash
# Increase file descriptor limit
echo "payments soft nofile 8192" | sudo tee -a /etc/security/limits.conf
echo "payments hard nofile 8192" | sudo tee -a /etc/security/limits.conf

# Add swap for low-memory systems
sudo dphys-swapfile swapon
```

## Post-Deployment Verification

```bash
# Run all tests
make test

# Check API responses
curl -s http://localhost:3000/api/v1/health | jq .

# Verify database
sqlite3 /var/lib/payments-core/ledger.db "SELECT COUNT(*) FROM transactions;"

# Check logs
sudo journalctl -u payments-core --no-pager | head -20
```

## Support and Debugging

For detailed debugging, compile with debug symbols:

```bash
CFLAGS="-g -O0" make clean && make
```

Then run under gdb:

```bash
sudo gdb /usr/local/bin/payments-core
```

See CONSTITUTION.md for architecture details and troubleshooting.

---

**Last Updated:** 2025-04-27
**Version:** 1.0 (MVP)
