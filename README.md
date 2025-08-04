
# Guttman Scale Evaluation Tool

This is a command-line tool written in C for evaluating **Guttman scalability** of binary questionnaire data (e.g., Yes/No responses). It reads a CSV file and computes Guttman violations, maximum possible errors, and the reproducibility coefficient.

## Features

- Input: CSV file with subject IDs and binary responses
- Output:
  - Guttman matrix in original item order
  - Optionally: sorted by item easiness (SP-style)
  - Guttman violation count
  - Maximum possible errors
  - Reproducibility coefficient
- Supports POSIX-style long options using `getopt_long`

## Build

```bash
gcc -o guttman guttman.c
