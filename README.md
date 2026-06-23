# Patricia

## What is it?
Patricia is an all-in-one distributed partitioner for meshfree grids that uses parmetis. It can run on both 2D and 3D grids with no modifications required.  

## How to Use it?
Tested on annapurna
```
# Load required libraries
spack load openmpi
spack load parmetis
spack load metis

# Build executable
mkdir build
cd build
cmake ..
make

# Run executable with mpirun
mpirun -np <no-processes> ./build/patricia --input <input-file-path> --output <output-file-path> --dim <2|3> --num-parts <num-partitions-required>
```

## Benchmarks
TODO
