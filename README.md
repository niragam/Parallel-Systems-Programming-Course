# Parallel Systems Programming Course

Systems programming portfolio spanning SIMD optimization, pthread-based graph processing, OpenMP parallelism, and Go concurrency. The repository is organized as four self-contained projects with runnable entry points and the original assignment briefs for reference.

## Projects

### 1. SIMD Math and String Processing

Directory: `assignment1-simd`

- AVX-based floating-point kernels
- x86-64 assembly implementation for one formula
- SIMD string processing for Hamming distance and Base64 distance

Run locally:

```bash
cd assignment1-simd/formulas && make && ./program
cd assignment1-simd/strings && make && ./main
```

### 2. Parallel PageRank

Directory: `assignment2-pagerank`

- Custom pthread thread pool
- Parallel preprocessing of reverse adjacency
- Iterative PageRank over a directed graph

Run locally:

```bash
cd assignment2-pagerank && make && ./pagerank
```

### 3. OpenMP Gaussian Blur and Concurrent BST

Directory: `assignment3-openmp`

- OpenMP-based Gaussian convolution
- Fine-grained synchronized binary search tree
- Sample input and output images included

Run locally:

```bash
cd assignment3-openmp && make && ./gaussian_filter
```

### 4. Concurrent Food Order Pipeline

Directory: `assignment4-food-orders`

- Goroutine and channel pipeline
- Fan-in merge and zone-based dispatch
- HTTP dashboard for processed orders

Run locally:

```bash
cd assignment4-food-orders && go run .
```

Then open `http://localhost:8080/orders`.

## Assignment Briefs

Assignment PDFs are available in `assignment-pdfs/`.

## Repository Layout

```text
assignment-pdfs/          Assignment briefs
assignment1-simd/         SIMD formulas and string routines
assignment2-pagerank/     Thread pool + PageRank
assignment3-openmp/       OpenMP blur + synchronized BST
assignment4-food-orders/  Go concurrency pipeline
```
