# Tested environments

## Release validation

The complete data-free validation suite passed with:

- ROOT 6.28/04;
- Python 3.6.9;
- Ubuntu C++ 9.4.0.

The command was:

```bash
python3 scripts/run_checks.py --root require
```

It covered the repository/publication boundary, Python syntax, all data-free
Python tests, all ROOT-independent C++ tests, and both synthetic ROOT tests.
The internal validation log has SHA-256
`a7d62b42fe41412031e128ef445f91daaceda380559145076b1dd836f697f4fc`.

## Additional numerical environments

- the final weighted HMT fit agrees under Python 3.6.9 / NumPy 1.17.4 and
  Python 3.11 / NumPy 1.26.0;
- the fast-background figure was checked under Python 3.6.9 / NumPy 1.17.4 /
  Matplotlib 3.3.1 and under Python 3.11 / NumPy 1.26.0 / Matplotlib 3.10.6;
- local ROOT 6.24 is not a validated runtime because its precompiled modules
  are incompatible with the current macOS SDK. `run_checks.py` detects that
  failure and does not report the ROOT tests as passed.

These environment records do not replace the hash-registered external-input
contracts in `REGISTERED_INPUTS.md`.
