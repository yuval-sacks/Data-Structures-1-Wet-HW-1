#pragma once
#include "AVLTree.h"

/**
 * The status of the engine
 */
enum Status {CHARGING ,EN_ROUTE ,IDLE};

struct VertexData {

    unsigned int licensePlate;
    Status status;

    VertexData(unsigned int licensePlate, Status status) : licensePlate(licensePlate),status(status){}

    [[nodiscard]] unsigned int getLicensePlate() const { return licensePlate;}
    [[nodiscard]] Status getStatus() const { return status;}

    void setStatus(const Status s){ status = s;}
    void setLicensePlate(unsigned int plate) { licensePlate = plate;}

    bool operator==(VertexData other) const {
            return licensePlate == other.licensePlate;
    }
    bool operator>(VertexData other) const {
        return licensePlate > other.licensePlate;
    }
    bool operator<(VertexData other) const {
        return licensePlate < other.licensePlate;
    }
};

class NOT_FOUND : std::exception{};

class AutoFleetRegistry {

    AVLTree<VertexData> root;

    AutoFleetRegistry() = default;
    ~AutoFleetRegistry() = default;

    [[nodiscard]] const VertexData* find(unsigned int plate) const;
    [[nodiscard]] VertexData* find(unsigned int plate);

};