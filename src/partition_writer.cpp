#include "partition_writer.h"
#include <iomanip>

void PartitionWriter::write(const std::string& filename, const std::vector<int>& partitions, const MeshData& mesh) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening output file: " << filename << "\n";
        exit(EXIT_FAILURE);
    }

    file << std::fixed << std::setprecision(15);

    int dim = mesh.dim;
    file << mesh.num_points << "\n";

    switch (dim) {
        case 2:
            for (int i = 0; i < mesh.num_points; i++) {
                const Point2D& p = mesh.point_data[i];
                file << partitions[i] << " "
                     << i + 1 << " " << p.x << " " << p.y << " "
                     << p.left << " " << p.right << " "
                     << p.status << " " << p.geo_index << " "
                     << p.min_dist << " " << p.vor_area << " "
                     << p.nbhs;
                for (int j = 0; j < p.nbhs; j++) {
                    file << " " << p.conn[j] + 1;
                }
                file << "\n";
            }
            break;

        case 3:
            for (int i = 0; i < mesh.num_points; i++) {
                const Point3D& p = mesh.point_data_3d[i];
                file << partitions[i] << " "
                     << i + 1 << " " << p.x << " " << p.y << " " << p.z << " "
                     << p.status << " " << p.min_dist << " "
                     << p.tan1[0] << " " << p.tan1[1] << " " << p.tan1[2] << " "
                     << p.tan2[0] << " " << p.tan2[1] << " " << p.tan2[2] << " "
                     << p.nor[0] << " " << p.nor[1] << " " << p.nor[2] << " "
                     << p.nbhs;
                for (int j = 0; j < p.nbhs; j++) {
                    file << " " << p.conn[j] + 1;
                }
                file << "\n";
            }
            break;

        default:
            std::cerr << "Unsupported dimension: " << dim << "\n";
            exit(EXIT_FAILURE);
    }

    file.close();
    std::cout << "Partitioned mesh written to " << filename << std::endl;
}

void PartitionWriter::writeV2(const std::string& filename, const std::vector<int>& local_partitions, const MeshData& mesh, MPI_Comm comm) {
    int rank, size;
    MPI_Comm_rank(comm, &rank);
    MPI_Comm_size(comm, &size);

    int local_points = mesh.num_points;
    int total_points;
    MPI_Allreduce(&local_points, &total_points, 1, MPI_INT, MPI_SUM, comm);

    for (int r = 0; r < size; r++) {
        if (rank == r) {
            std::ofstream file;
            if (r == 0) {
                // Rank 0 creates the file and writes the header
                file.open(filename);
                if (!file.is_open()) {
                    std::cerr << "Error opening output file: " << filename << "\n";
                    exit(EXIT_FAILURE);
                }
                file << std::fixed << std::setprecision(15);
                file << total_points << "\n";
            } else {
                // Other ranks append to the file
                file.open(filename, std::ios::app);
                file << std::fixed << std::setprecision(15);
                if (!file.is_open()) {
                    std::cerr << "Error opening output file: " << filename << "\n";
                    exit(EXIT_FAILURE);
                }
            }

            int dim = mesh.dim;
            switch (dim) {
                case 2:
                    for (int i = 0; i < local_points; i++) {
                        const Point2D& p = mesh.point_data[i];
                        file << local_partitions[i] << " "
                             << i + 1 << " " << p.x << " " << p.y << " "
                             << p.left << " " << p.right << " "
                             << p.status << " " << p.geo_index << " "
                             << p.min_dist << " " << p.vor_area << " "
                             << p.nbhs;
                        for (int j = 0; j < p.nbhs; j++) {
                            file << " " << p.conn[j] + 1;
                        }
                        file << "\n";
                    }
                    break;

                case 3:
                    for (int i = 0; i < local_points; i++) {
                        const Point3D& p = mesh.point_data_3d[i];
                        file << local_partitions[i] << " "
                             << i + 1 << " " << p.x << " " << p.y << " " << p.z << " "
                             << p.status << " " << p.min_dist << " "
                             << p.tan1[0] << " " << p.tan1[1] << " " << p.tan1[2] << " "
                             << p.tan2[0] << " " << p.tan2[1] << " " << p.tan2[2] << " "
                             << p.nor[0] << " " << p.nor[1] << " " << p.nor[2] << " "
                             << p.nbhs;
                        for (int j = 0; j < p.nbhs; j++) {
                            file << " " << p.conn[j] + 1;
                        }
                        file << "\n";
                    }
                    break;

                default:
                    std::cerr << "Unsupported dimension: " << dim << "\n";
                    exit(EXIT_FAILURE);
            }

            file.close();
            std::cout << "Rank " << rank << " wrote " << local_points << " points." << std::endl;
        }
        MPI_Barrier(comm);
    }

    if (rank == 0) {
        std::cout << "Partitioned mesh written to " << filename << std::endl;
    }
}
