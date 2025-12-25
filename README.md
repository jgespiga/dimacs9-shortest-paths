# Highly Efficient 9th DIMACS Shortest Path Solver developed in C++

This project was developed for the Heuristics and Optimization course. It implements a solver for the [DIMACS Challenge maps](https://www.diag.uniroma1.it/challenge9/download.shtml).

### Key features

- **CSR graph for map representation**
- **Dijkstra's Algorithm**
- **A\* Search using ALT(A\*, Landmarks, Triangle Inequality) Heuristic**

## Run solver:

A Python wrapper script is provided to streamline the compilation and execution process. Alternatively, you can build and run the C++ binary manually.

```bash
./solver.py origin dest map outfile
```
