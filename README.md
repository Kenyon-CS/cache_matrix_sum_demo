# Cache Locality Demo: Row-wise vs Column-wise Matrix Sums

This small C++ program demonstrates **cache effects** when summing a square matrix
stored in **row-major order**.

It times two ways of computing per-row and per-column sums over the same `N x N` matrix:

- **Row-wise sum**: inner loop walks across columns (`a[r*N + c]`) — **contiguous** access.
- **Column-wise sum**: inner loop walks down rows (`a[r*N + c]`) — **strided** access.

On most CPUs, the column-wise version is significantly slower for large `N`.

## Build

```bash
make
```

## Run

```bash
./cache_demo <N> [reps]
```

- `N` is the matrix dimension (square).
- `reps` is how many timing repetitions to do (program reports the **best** time).

Example:

```bash
./cache_demo 4096 5
```

## What you should see

For small `N`, times may be similar.
For larger `N`, **row-wise** usually achieves much higher effective bandwidth.

The program also prints an **effective read bandwidth** estimate:

- `GiB_read / seconds`

This makes the performance difference more tangible.

## Why column-wise is slower (discussion points)

Assume a typical CPU cache line is 64 bytes = **8 doubles**.

### Row-wise (good locality)

When you read `a[r*N + c]` with increasing `c`, the next few doubles are already in the
same cache line. The CPU prefetcher also does a good job because access is sequential.

Result: **high cache-line utilization** and fewer cache misses.

### Column-wise (poor locality)

When you read `a[r*N + c]` with increasing `r`, each access jumps by `N` doubles.
For large `N`, that stride is much bigger than a cache line.

So you tend to pull in a cache line and use **only 1 double out of 8**, wasting bandwidth.
This also increases pressure on:

- **L1/L2/L3 caches** (misses)
- **hardware prefetchers** (harder to predict large strides)
- **TLB** (more distinct pages touched)

Result: **lower effective bandwidth** and longer runtime.

## Teaching tip: choose N

Try values like:

- `N=512` (often similar)
- `N=2048` (difference starts showing)
- `N=4096` or `8192` (difference becomes obvious on many systems)

Note: `8192 x 8192` doubles is ~0.5 GiB, so be mindful of memory.

## Files

- `src/main.cpp` — implementation
- `Makefile` — build rules

