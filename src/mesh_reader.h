#ifndef MESH_READER_H
#define MESH_READER_H

#include <vector>
#include <string>
#include <set>
#include <mpi.h>

struct Point2D{
    double x;
    double y;
    int left;
    int right;
    int status;
    int geo_index;
    double min_dist;
    double vor_area;
    int nbhs;
    std::vector<int> conn;
};

struct Point3D{
    double x;
    double y;
    double z;
    int status;
    double min_dist;
    double tan1[3];
    double tan2[3];
    double nor[3];
    int nbhs;
    std::vector<int> conn;
};

struct MeshData{
    int num_points;
    int num_edges;
    int dim;
    std::set<int> ghosts;
    std::vector<Point2D> point_data;
    std::vector<Point3D> point_data_3d;
    std::vector<int> xadj;
    std::vector<int> adjncy;
};

class MeshReader {
    public:
        MeshData read(const std:: string& filename, int dim);
        MeshData readV2(const std:: string& filename, int dim, MPI_Comm comm);
};

#endif // MESH_READER_H
