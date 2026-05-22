# Loan Amortization Schedule Generator

A C++ project that calculates monthly EMI (Equated Monthly Installment) and generates a complete loan amortization schedule with exact payment dates in JSON format.

This project uses:
- Modern C++
- JSON serialization using nlohmann/json
- Precise calendar handling
- Leap year validation
- File output generation

---

## Features

- EMI calculation using standard banking formula
- Generates complete amortization schedule
- Exact monthly payment dates
- Leap year handling
- JSON export support
- Input validation
- Handles month-end edge cases
  - Example:
    - Jan 31 → Feb 28/29
- Clean structured output

---

## Project Structure

```bash
.
├── sample.cpp      # Main source code
├── json.hpp        # nlohmann JSON library
├── sample.exe      # Compiled executable
└── README.md