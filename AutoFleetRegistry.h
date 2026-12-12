#pragma once

/**
 * The status of the engine
 */
enum Status {CHARGING ,EN_ROUTE ,IDLE};

class AutoFleetRegistry {
    struct VertexData {
        unsigned int licensePlate;
        Status status;
        VertexData(unsigned int licensePlate, Status status) : licensePlate(licensePlate),status(status){}
        [[nodiscard]] unsigned int getLicensePlate() const { return licensePlate;}
        [[nodiscard]] Status getStatus() const { return status;}
        void setStatus(const Status s){ status = s;}
        void setLicensePlate(unsigned int plate) { licensePlate = plate;}
    };


    AutoFleetRegistry() = default;
    ~AutoFleetRegistry() = default;

};