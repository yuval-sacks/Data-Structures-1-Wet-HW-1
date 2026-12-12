#include "AutoFleetRegistry.h"

const VertexData* AutoFleetRegistry::find(unsigned int plate) const {
    VertexData dummy = VertexData(plate,IDLE);
    const VertexData* helper = root.find(dummy);
    if (helper)
        return helper;
    throw NOT_FOUND();
}

VertexData* AutoFleetRegistry::find(unsigned int plate) {
    VertexData dummy = VertexData(plate,IDLE);
    VertexData* helper = root.find(dummy);
    if (helper)
        return helper;
    throw NOT_FOUND();
}