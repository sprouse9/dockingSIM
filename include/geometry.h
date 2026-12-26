#pragma once
#include "mesh.h"

Mesh createCylinderLineMesh();
Mesh createSpaceStationLineMesh();
Mesh createISSInspiredStationMesh();


void destroyMesh(const Mesh& mesh);

Mesh createCylinderTriangleMesh(
    float frontRadius,
    float backRadius,
    float length,
    int segments,
    int rings
);

Mesh createSpaceStationTriangleMesh();

Mesh createSpacecraftTriangleMesh();