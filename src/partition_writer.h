#ifndef PARTITION_WRITER_H
#define PARTITION_WRITER_H

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include "mesh_reader.h"

class PartitionWriter {
    public:
        void write(const std::string& filename, const std::vector<int>& partitions, const MeshData& mesh);
};

#endif // PARTITION_WRITER_H
