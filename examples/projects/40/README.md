# Project 40: Binary/Hex Converter

A multi-base number converter supporting decimal, binary, hexadecimal, octal, and text encoding conversions.

## What You'll Learn

- Number base conversion algorithms
- Bitwise representation concepts
- ASCII/character encoding
- Binary arithmetic operations

## How It Works

### Step 1: Base Conversion
Each conversion function works by repeatedly dividing by the target base and collecting remainders. For example, `decToBin` divides by 2 and concatenates remainders in reverse.

### Step 2: Reverse Conversion
`binToDec`, `hexToDec`, and `octToDec` multiply accumulated result by the base and add each digit's value.

### Step 3: Text Encoding
Converts each character to its ASCII code, then to binary (8-bit padded) and hex (2-digit padded) representations.

### Step 4: Binary Calculator
Converts binary inputs to decimal, performs arithmetic, then converts results back to binary.

## Modes

| Mode | Description |
|------|-------------|
| `dec` | Decimal → Binary, Hex, Octal |
| `bin` | Binary → Decimal, Hex, Octal |
| `hex` | Hex → Decimal, Binary, Octal |
| `oct` | Octal → Decimal, Binary, Hex |
| `text` | Text → ASCII, Binary, Hex |
| `calc` | Binary arithmetic calculator |
| `table` | Conversion reference table |

## Modules Used

- **math** — Floor, abs for division algorithms
- **string** — Character access, formatting, padding

## Challenge

- Add support for arbitrary bases (base 2-36)
- Add IEEE 754 floating-point visualization
- Add two's complement for negative binary numbers
