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
    MeshData mesh_data = reader.readV2(input_file, dim, MPI_COMM_WORLD);

    Partitioner partitioner;
    std::vector<int> local_parts = partitioner.partitionV2(MPI_COMM_WORLD, mesh_data, num_parts);

    PartitionWriter writer;
    writer.writeV2(output_file, local_parts, mesh_data, MPI_COMM_WORLD);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
