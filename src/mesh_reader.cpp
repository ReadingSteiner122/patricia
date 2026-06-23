#include "mesh_reader.h"
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <sstream>

// xadj is the prefix sum of neighbours upto a given point, and adjncy is the list of those neighbours. 

static void build_adjacency_list(MeshData& mesh_data) {
    mesh_data.xadj.resize(mesh_data.num_points + 1);
    mesh_data.xadj[0] = 0;
    int edge_count = 0;
    for (int i = 0; i < mesh_data.num_points; ++i) {
        int nbhs = (mesh_data.dim == 2) ? mesh_data.point_data[i].nbhs : mesh_data.point_data_3d[i].nbhs;
        mesh_data.xadj[i + 1] = mesh_data.xadj[i] + nbhs;
        edge_count += nbhs;
    }
    mesh_data.adjncy.resize(edge_count);
    for (int i = 0; i < mesh_data.num_points; ++i) {
        const std::vector<int>& neighbors = (mesh_data.dim == 2) ? mesh_data.point_data[i].conn : mesh_data.point_data_3d[i].conn;
        std::copy(neighbors.begin(), neighbors.end(), mesh_data.adjncy.begin() + mesh_data.xadj[i]);
    }
    mesh_data.num_edges = edge_count / 2;
}

MeshData MeshReader::readV2(const std::string& filename, int dim, MPI_Comm comm) {
    int rank, size;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &size);

    MeshData mesh_data;
    mesh_data.dim = dim;

    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << "\n";
        exit(EXIT_FAILURE);
    }
    int total_points;
    file >> total_points;
    file.ignore(); // skip the newline after total_points

    int points_per_rank = total_points / size;
    int remainder = total_points % size;
    int local_num_points = points_per_rank + (rank < remainder ? 1 : 0);
    int start_index = rank * points_per_rank + std::min(rank, remainder);

    mesh_data.num_points = local_num_points;

    std::string line;
    int point_idx = 0; // 0-based index of current point in file
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        if (point_idx >= start_index && point_idx < start_index + local_num_points) {
            std::istringstream iss(line);
            int file_idx;
            iss >> file_idx;
            switch (dim) {
                case 2: {
                    Point2D point;
                    iss >> point.x >> point.y >> point.left >> point.right
                        >> point.status >> point.geo_index
                        >> point.min_dist >> point.vor_area >> point.nbhs;
                    for (int j = 0; j < point.nbhs; ++j) {
                        int neighbour;
                        iss >> neighbour;
                        point.conn.push_back(neighbour - 1);
                    }
                    mesh_data.point_data.push_back(point);
                    break;
                }
                case 3: {
                    Point3D point;
                    iss >> point.x >> point.y >> point.z
                        >> point.status >> point.min_dist;
                    for (int j = 0; j < 3; ++j) iss >> point.tan1[j];
                    for (int j = 0; j < 3; ++j) iss >> point.tan2[j];
                    for (int j = 0; j < 3; ++j) iss >> point.nor[j];
                    iss >> point.nbhs;
                    for (int j = 0; j < point.nbhs; ++j) {
                        int neighbour;
                        iss >> neighbour;
                        point.conn.push_back(neighbour - 1);
                    }
                    mesh_data.point_data_3d.push_back(point);
                    break;
                }
            }
        }
        point_idx++;
    }

    file.close();
    build_adjacency_list(mesh_data);
    return mesh_data;
}

MeshData MeshReader::read(const std::string& filename, int dim) {
    MeshData mesh_data;
    mesh_data.dim = dim;
    
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << "\n";
        exit(EXIT_FAILURE);
    }
    int total_points; 
    file >> total_points;
    mesh_data.num_points = total_points;
    switch(dim) {
        case 2:
         for(int i = 0; i < total_points; ++i) {
            Point2D point;
            int idx;
            file >> idx >> point.x >> point.y >> point.left >> point.right >> point.status >> point.geo_index >> point.min_dist >> point.vor_area >> point.nbhs;
            for(int j = 0; j < point.nbhs; ++j) {
                int neighbour;
                file >> neighbour;
                point.conn.push_back(neighbour - 1);
            }
            mesh_data.point_data.push_back(point);
        }
        break;
        case 3:
        for(int i = 0; i < total_points; ++i) {
            Point3D point;
            int idx;
            file >> idx >> point.x >> point.y >> point.z >> point.status >> point.min_dist;
            for(int j = 0; j < 3; ++j) {
                file >> point.tan1[j];
            }
            for(int j = 0; j < 3; ++j) {
                file >> point.tan2[j];
            }
            for(int j = 0; j < 3; ++j) {
                file >> point.nor[j];
            }
            file >> point.nbhs;
            for(int j = 0; j < point.nbhs; ++j) {
                int neighbour;
                file >> neighbour;
                point.conn.push_back(neighbour - 1);  // Convert to 0-based for ParMETIS (numflag=0)
            }
            mesh_data.point_data_3d.push_back(point);
        }
        break;
        default:
            std::cerr << "Unsupported dimension: " << dim << "\n";
            exit(EXIT_FAILURE);
    }
    file.close();
    build_adjacency_list(mesh_data);
    return mesh_data;
}
