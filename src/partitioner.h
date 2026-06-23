#ifndef PARTITIONER_H
#define PARTITIONER_H

#include <vector>
#include <parmetis.h>
#include "mesh_reader.h"

class Partitioner {
    public: 
        std::vector<int> partition(MPI_Comm comm, const MeshData& mesh_data, int num_partitions);
        std::vector<int> partitionV2(MPI_Comm comm, const MeshData& mesh_data, int num_partitions);
};

#endif