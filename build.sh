#!/bin/bash

. /apps/spack/share/spack/setup-env.sh

spack load openmpi
spack load parmetis
spack load metis


rm -rf build
mkdir build
cd build
cmake -DMETIS_ROOT=$(spack location -i metis) -DPARMETIS_ROOT=$(spack location -i parmetis) ..
make

