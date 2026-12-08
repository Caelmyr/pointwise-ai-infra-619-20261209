# Scratch Planner

Replay work-space operations from a compiled inference schedule. The planner emits the offsets used by the fast execution lane. An unsuccessful in-arena placement emits `spill`; callers may use the separate slow workspace and the rejected offset must never reach the fast lane.

```sh
make
make test
./scratch-plan fixtures/edge.plan --stats
./scratch-plan - --stats < fixtures/edge.plan
python3 fixtures/make_load.py
./scratch-plan fixtures/load.plan --stats > load.receipt
```

`INPUT` accepts a path or `-` for stdin. Whitespace-separated ASCII starts `batches N`; each `plan LABEL CAPACITY OPERATIONS` introduces an independent plan in the order submitted, even when labels repeat. Capacity is in 64-byte blocks; positions and lengths in all actions and receipts use these same blocks. Up to 1,048,576 blocks per arena and up to 4,096 live numeric handle names (`0`–`4095`).

- `new ID LENGTH ALIGN` uses the lowest nonnegative aligned start with a contiguous free extent of the requested length. Alignment is in blocks and must be a nonzero power of two. Success prints `place ID START LENGTH`. An otherwise valid request with no room prints `spill ID` and creates no local handle.
- `view ID PARENT OFFSET LENGTH` attaches inside an existing live handle's half-open extent, with offset relative to that handle. It prints `view ID ABSOLUTE_START LENGTH`. A view can outlive its parent and can be the parent of another view. All views pin the original full backing extent until the last handle to that backing ends.
- `use ID` emits `use ID START LENGTH` for the historical address and exact extent of a live handle. `end ID` closes just that handle. Reusing a handle name after `end` is legal even while some of its old views live.
- Semantic errors such as reusing a live name, zero length, out-of-bounds view, invalid alignment or unknown local handle emit `invalid ID` and have no effect. Malformed input exits 2 and preserves prior valid receipts.

`--stats` reports real arena search inspections and peak arena bookkeeping bytes to stderr, including storage of the arena implementation and excluding the separate handle ledger. One inspection is a unit, a segment or a machine word, depending on the planner's representation. Peak RSS covers the whole process independently. The benchmark runner times both output streams and startup using Python's standard library and GNU `/usr/bin/time`.
