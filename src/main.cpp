#include <iostream>
#include <cstdlib>
#include <cstring>

#include <mpi.h>

#include "mesh_reader.h"
#include "partitioner.h"
#include "partition_writer.h"


int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    std::string input_file, output_file;
    int dim = 2;
    int num_parts = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            input_file = argv[++i];
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_file = argv[++i];
        } else if (strcmp(argv[i], "--dim") == 0 && i + 1 < argc) {
            dim = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--num-parts") == 0 && i + 1 < argc) {
            num_parts = std::stoi(argv[++i]);
        }
    }

    if (input_file.empty() || output_file.empty()) {
        if (rank == 0)
            std::cerr << "Usage: " << argv[0] 
                      << " --input <file> --output <file> --dim <2|3> --num-parts <N>" 
                      << std::endl;
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    MeshReader reader;
    MeshData mesh_data;
    if (rank == 0) {
        mesh_data = reader.read(input_file, dim);
    }

    MPI_Bcast(&mesh_data.num_points, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int xadj_size = 0;
    int adjncy_size = 0;
    if (rank == 0) {
        xadj_size = mesh_data.num_points + 1;
        adjncy_size = mesh_data.xadj[mesh_data.num_points];
    }

    MPI_Bcast(&xadj_size, 1, MPI_INT, 0, MPI_COMM_WORLD);

    mesh_data.xadj.resize(xadj_size);

    MPI_Bcast(mesh_data.xadj.data(), xadj_size, MPI_INT, 0, MPI_COMM_WORLD); // copy the adjacency matrix and offsets to all ranks (since the calculation is only on rank 0)

    // Ensure adjncy has a valid (non-null) buffer on non-root ranks for MPI_Scatterv
    // (Open MPI 5.0.5 dereferences the send buffer on all ranks, not just root)
    if (rank != 0) {
        mesh_data.adjncy.resize(1);
    }

    Partitioner partitioner;
    std::vector<int> parts = partitioner.partition(MPI_COMM_WORLD, mesh_data, num_parts);

    if (rank == 0) {
        PartitionWriter writer;
        writer.write(output_file, parts, mesh_data);
    }

    MPI_Finalize();
    return EXIT_SUCCESS;
}
