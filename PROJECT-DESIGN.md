# Existing planner

- `route.c` validates placement requests, sends unplaceable kernels to the slow lane, and exposes an address to the fast lane only for a successful placement.
- `arena.c` maintains physical free space and computes the lowest aligned placement. It neither assigns handle IDs nor infers lifetime.
- `lease.c` maps visible handles, views and nested views to their backing group and its lifetime. Original offsets remain stable through other allocations.
- `input.c` and `main.c` run the file/stdin protocol, keep repeats isolated, and connect these decisions through the only production CLI.

The executable uses C11 and libc. The included generator and runner use Python's standard library.
