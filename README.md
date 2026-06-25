# Patricia

## What is it?
Patricia is an all-in-one distributed partitioner for meshfree grids, using ParMETIS. It can run on both 2D and 3D grids with no modifications required.  

## How to Use it?
Tested on Annapurna
```
# Run build script
./build.sh

# Run executable with mpirun
mpirun -np <no-processes> ./build/patricia --input <input-file-path> --output <output-file-path> --dim <2|3> --num-parts <num-partitions-required>
```

## Benchmarks
TODO: Add benchmarks

## Motivation
I wanted to work on structuring code for actual proper projects in C++. I also wanted to work on some MPI concepts (which explains the V1 variant's suboptimal structure). While I did have an idea of distributed programming, I had never written a program from scratch with these concepts. It was fun to learn and try different paradigms I'd read about. 

V1 has a root node that splits work into various children, which it then collects at the end of processing to output to a file. This does have its drawbacks: while you do get the speedup associated with distributed computing, you miss out on handling large files that might not fit on a single node. Still pretty fun to analyse how much time it takes to communicate between processes/nodes and figure out the optimal amount of transfers required to speed up processing. I had also never really worked with ParMETIS properly before, so it took some time to figure out just what the API structure looks like and what I needed to do to prepare it. Once I got more familiar with it, I started work on V2. This as it turns out is a partial SPMD approach. 

The memory issue served as the primary motivation for V2. With additional familiarity with the ParMETIS API, I realised that it is very easy to create the adjacency list and displacement list in the initial reading phase. Once the adjacency matrix was built, all that was needed was to gather the number of points each rank worked on to pass to the ParMETIS API as the vertex index distribution. The next issue was writing: since we couldn't gather all the points in a single node (due to memory constraints), we just needed to ensure synchronous behaviour between the ranks. So all we needed to do was add an MPI Barrier at the end of a selective loop (iterate from 0 to total_ranks, at each iteration, check which rank the iteration belongs to, and only let it write the file, the other ranks hit the barrier and wait for the write to finish). Lo and behold, no more memory constraints. This was the fully SPMD approach. 

I primarily used AI as a code reviewer and a buddy/guide to bounce ideas off of. 

## Known Issues

- If your grid is not symmetric (i.e. a is a neighbour of b, but b is not a neighbour of a), the multinode implementation fails. In that case, just run with one process (-np 1) instead of N processes. 

