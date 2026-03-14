# Project 38: Inventory System

A full inventory management system with SKU generation, stock tracking, low-stock alerts, and transaction history.

## What You'll Learn

- Business logic for inventory management
- Transaction logging and audit trails
- Auto-generated identifiers (SKUs)
- Inventory valuation and reporting

## How It Works

### Step 1: Product Registration
Each product gets a name, category, price, initial quantity, and minimum stock threshold. An SKU is auto-generated from the category prefix.

### Step 2: Stock Management
Track stock movements with in/out transactions. Each movement is logged with a timestamp and note for audit purposes.

### Step 3: Alert System
Products at or below their minimum stock level trigger alerts, helping identify items that need reordering.

### Step 4: Financial Reporting
Calculate total inventory value by multiplying quantity × price per item, with category breakdowns.

## Commands

| Command | Description |
|---------|-------------|
| `add` | Register a new product |
| `stock` | Record stock in or stock out |
| `list` | Display all products with status |
| `search` | Search by name or category |
| `alerts` | Show low-stock warnings |
| `value` | Calculate inventory value |
| `history` | View transaction log |
| `categories` | Items grouped by category |

## Modules Used

- **file** — Persistent data storage
- **json** — Serialize inventory data
- **string** — Formatting, search, padding
- **time** — Transaction timestamps
- **math** — Rounding financial values

## Challenge

- Add barcode/QR code generation for items
- Add purchase order generation when stock is low
- Add multi-warehouse support
