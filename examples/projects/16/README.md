# Project 16 — Encryption Tool

**Difficulty:** Intermediate  
**Skills:** Cryptography, file I/O, error handling

## What You'll Build
A CLI encryption tool supporting AES encryption/decryption, hashing, and file encryption.

## Features
- AES text encryption/decryption
- SHA-256, MD5, SHA-512 hashing
- File encryption/decryption
- Random key generation

## How It Works

### Encryption
```vs
var encrypted = crypto.encrypt(text, key)
```
Uses AES encryption with the provided key.

### Hashing
```vs
crypto.hash(text, "sha256")
```
One-way hash — cannot be reversed.

### File Encryption
Reads entire file, encrypts contents, writes to `.enc` file.

## Running
```bash
verss run main.vs
```

## Challenge
- Add password strength validation before encrypting
- Support RSA key pairs for asymmetric encryption
- Add a secure password vault using encrypted JSON
