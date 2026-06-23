#include "partitioner.h"
#include <cstring>
#include <iostream>
#include <cstdlib>
#include <mpi.h>


std::vector<int> Partitioner::partitionV2(MPI_Comm comm, const MeshData& mesh_data, int num_partitions) {
    int rank, size;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &size);

    int local_points = mesh_data.num_points;

    // Debug: print local info
    // std::cout << "Rank " << rank << ": local_points=" << local_points
    //           << " xadj.size=" << mesh_data.xadj.size()
    //           << " adjncy.size=" << mesh_data.adjncy.size()
    //           << std::endl;

    std::vector<int> local_xadj = mesh_data.xadj;
    std::vector<int> local_adjncy = mesh_data.adjncy;

    std::vector<int> vtxdist(size + 1, 0);
    MPI_Allgather(&local_points, 1, MPI_INT, vtxdist.data() + 1, 1, MPI_INT, comm);
    for (int i = 0; i < size; i++) {
        vtxdist[i + 1] += vtxdist[i];
    }

    if (rank == 0) {
        std::cout << "vtxdist: ";
        for (int i = 0; i <= size; i++) std::cout << vtxdist[i] << " ";
        std::cout << std::endl;
    }

    std::vector<int> local_part(local_points);
    int edgecut;
    
    // ParMETIS options
    int wgtflag = 0;   // No weights (0), or use vertex weights (1), edge weights (2), both (3)
    int numflag = 0;  // C-style numbering (0) or Fortran-style (1)     
    int ncon = 1;      // Number of balancing constraints
    int options[3] = {1, 0, 0};  // {1, ...} = use default options
    
    // tpwgts: target partition weights (uniform distribution)
    // ParMETIS 4.0.3 requires non-NULL tpwgts when ncon > 0
    std::vector<float> tpwgts(num_partitions, 1.0f / num_partitions);
    
    // ubvec: imbalance tolerance (default 1.05)
    float ubvec = 1.05f;
    
    // Call ParMETIS
    ParMETIS_V3_PartKway(
        vtxdist.data(),     // Vertex distribution across ranks
        local_xadj.data(),  // Local adjacency offsets (adjusted)
        local_adjncy.data(),// Local adjacency list
        NULL,               // Vertex weights (NULL = uniform)
        NULL,               // Edge weights (NULL = uniform)
        &wgtflag,           // Weight flag
        &numflag,           // Numbering flag
        &ncon,              // Number of constraints
        &num_partitions,    // Number of partitions
        tpwgts.data(),      // Target partition weights (uniform)
        &ubvec,             // Imbalance tolerance
        options,            // Options array
        &edgecut,           // Output: edge cut
        local_part.data(),  // Output: partition IDs
        &comm               // MPI communicator
    );

    if (rank == 0) {
        std::cout << "ParMETIS partitioning complete." << std::endl;
        std::cout << "  Vertices: " << vtxdist[size] << std::endl;
        std::cout << "  Partitions: " << num_partitions << std::endl;
        std::cout << "  Edge cut: " << edgecut << std::endl;
        std::cout << "  MPI ranks: " << size << std::endl;
    }

    return local_part;
}

std::vector<int> Partitioner::partition(MPI_Comm comm, const MeshData& mesh_data, int num_partitions) {
    int rank, size;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &size);

    int n = mesh_data.num_points;

    const std::vector<int>& xadj = mesh_data.xadj;
    const std::vector<int>& adjncy = mesh_data.adjncy;

    std::vector<int> vtxdist(size + 1, 0);
    int base = n / size;
    int remainder = n % size;
    for (int i = 0; i < size; ++i) {
        vtxdist[i + 1] = vtxdist[i] + base + (i < remainder ? 1 : 0); 
    }
    int local_n = vtxdist[rank + 1] - vtxdist[rank]; // Number of vertices for this rank
    int start = vtxdist[rank]; // Starting index for this rank

    std::vector<int> adjncy_counts(size, 0);
    std::vector<int> adjncy_displs(size, 0);
    
    for (int r = 0; r < size; r++) {
        int r_start = vtxdist[r]; // starting index of this rank
        int r_end = vtxdist[r + 1]; // starting index of next rank
        adjncy_counts[r] = xadj[r_end] - xadj[r_start]; // number of neighbours in this rank
    }
    for (int r = 1; r < size; r++) {
        adjncy_displs[r] = adjncy_displs[r - 1] + adjncy_counts[r - 1]; // starting index for each rank in the adjacency array (flattened matrix)
    }

    std::vector<int> local_xadj(local_n + 1);
    std::copy(xadj.begin() + start, xadj.begin() + start + local_n + 1, local_xadj.begin());
    int base_offset = local_xadj[0];
    for (int i = 0; i <= local_n; i++) {
        local_xadj[i] -= base_offset; // Adjust to start from 0 for ParMETIS
    }

    int local_adjncy_size = adjncy_counts[rank];
    std::vector<int> local_adjncy(local_adjncy_size);
    MPI_Scatterv(adjncy.data(), adjncy_counts.data(), adjncy_displs.data(), MPI_INT,
                 local_adjncy.data(), local_adjncy_size, MPI_INT,
                 0, comm);

    std::vector<int> local_part(local_n); 
    int edgecut;                           // Total edge cuts
    
    // ParMETIS options
    int wgtflag = 0;   // No weights (0), or use vertex weights (1), edge weights (2), both (3)
    int numflag = 0;  // C-style numbering (0) or Fortran-style (1)     
    int ncon = 1;      // Number of balancing constraints
    int options[3] = {1, 0, 0};  // {1, ...} = use default options
    
    // tpwgts: target partition weights (uniform distribution)
    // ParMETIS 4.0.3 requires non-NULL tpwgts when ncon > 0
    std::vector<float> tpwgts(num_partitions, 1.0f / num_partitions);
    
    // ubvec: imbalance tolerance (default 1.05)
    float ubvec = 1.05f;
    
    // Call ParMETIS
    ParMETIS_V3_PartKway(
        vtxdist.data(),     // Vertex distribution across ranks
        local_xadj.data(),  // Local adjacency offsets (adjusted)
        local_adjncy.data(),// Local adjacency list
        NULL,               // Vertex weights (NULL = uniform)
        NULL,               // Edge weights (NULL = uniform)
        &wgtflag,           // Weight flag
        &numflag,           // Numbering flag
        &ncon,              // Number of constraints
        &num_partitions,    // Number of partitions
        tpwgts.data(),      // Target partition weights (uniform)
        &ubvec,             // Imbalance tolerance
        options,            // Options array
        &edgecut,           // Output: edge cut
        local_part.data(),  // Output: partition IDs
        &comm               // MPI communicator
    );

    std::vector<int> all_partitions;
    if (rank == 0) {
        all_partitions.resize(n);
    }
    
    std::vector<int> part_counts(size);
    std::vector<int> part_displs(size);
    for (int r = 0; r < size; r++) {
        part_counts[r] = vtxdist[r + 1] - vtxdist[r];
        part_displs[r] = vtxdist[r];
    }
    
    MPI_Gatherv(local_part.data(), local_n, MPI_INT,
                all_partitions.data(), part_counts.data(), part_displs.data(), MPI_INT,
                0, comm);

    if (rank == 0) {
        std::cout << "ParMETIS partitioning complete." << std::endl;
        std::cout << "  Vertices: " << n << std::endl;
        std::cout << "  Partitions: " << num_partitions << std::endl;
        std::cout << "  Edge cut: " << edgecut << std::endl;
        std::cout << "  MPI ranks: " << size << std::endl;
    }

    return all_partitions;
}
