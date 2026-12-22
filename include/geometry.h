#pragma once
#include "mesh.h"

Mesh createCylinderLineMesh();
Mesh createSpaceStationLineMesh();



void destroyMesh(const Mesh& mesh);

Mesh createCylinderTriangleMesh(
    float frontRadius,
    float backRadius,
    float length,
    int segments,
    int rings
);

Mesh createSpaceStationTriangleMesh();

