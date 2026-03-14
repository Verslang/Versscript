# Project 48: Crypto Wallet Simulator

A cryptocurrency wallet simulator with address generation, transactions, digital signatures, and balance tracking.

## What You'll Learn

- Cryptographic key generation (hash-based)
- Transaction creation and signing
- Digital signature verification
- Wallet state persistence

## How It Works

### Step 1: Wallet Generation
A private key is generated with `crypto.randomHex(32)`. The public key is derived via SHA-256, and the address is the first 40 hex chars of the public key hash.

### Step 2: Transactions
Each transaction includes sender, recipient, amount, fee (1%), nonce (prevents replay), and a hash. Balance is updated and persisted after each transaction.

### Step 3: Digital Signatures
`signMessage()` creates a signature by hashing the message with the public key. `verifySignature()` reproduces the hash to validate.

### Step 4: Persistence
Wallet data (excluding private key) is saved to `wallet.json`. On restart, the wallet is loaded automatically.

## Commands

| Command | Description |
|---------|-------------|
| `balance` | Show current balance and address |
| `send` | Send VRS to an address |
| `receive` | Simulate receiving VRS |
| `history` | View transaction log |
| `sign` | Digitally sign a message |
| `verify` | Verify a message signature |
| `address` | Display wallet address |
| `export` | Export wallet summary as JSON |

## Modules Used

- **crypto** — Key generation, SHA-256 hashing, digital signatures
- **json** — Wallet serialization
- **file** — Persistent wallet storage
- **string** — Address formatting
- **math** — Fee calculation, rounding
- **time** — Transaction timestamps

## Challenge

- Add multi-wallet support (HD wallet)
- Add a blockchain ledger with mining simulation
- Add QR code generation for addresses
