#ifndef PARTITION_WRITER_H
#define PARTITION_WRITER_H

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <mpi.h>
#include "mesh_reader.h"

class PartitionWriter {
    public:
        void write(const std::string& filename, const std::vector<int>& partitions, const MeshData& mesh);
        void writeV2(const std::string& filename, const std::vector<int>& local_partitions, const MeshData& mesh, MPI_Comm comm);
};

#endif // PARTITION_WRITER_H
