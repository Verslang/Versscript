# Project 29 — Hash Cracker (Educational)

**Difficulty:** Advanced  
**Skills:** Cryptography, brute force algorithms, performance analysis

## What You'll Build
An educational tool demonstrating dictionary and brute-force attacks against hashed passwords.

⚠️ **For educational purposes only.** Understanding how passwords are cracked helps you create better security.

## Modes
1. **Dictionary Attack** — Tests common passwords + variations against a hash
2. **Brute Force** — Tries all combinations up to N characters
3. **Hash Generator** — Hash a password for testing
4. **Hash Comparison** — Compare two hashes

## Key Takeaways
- Short passwords are trivially crackable
- Common passwords appear in dictionaries
- SHA-256 is one-way — you can't reverse it, only guess
- Longer, random passwords resist brute force

## Running
```bash
verss run main.vs
```

## Challenge
- Add salt support for testing salted hashes
- Add rainbow table lookup
- Add password strength estimator based on crack time
