#pragma once

#include "AVLTree.h"
#include <chrono>
#include <cstdint>
#include <exception>
#include <ostream>

enum Status { CHARGING, EN_ROUTE, IDLE };

inline const char* statusToString(Status st) {
    switch (st) {
        case IDLE:     return "IDLE";
        case EN_ROUTE: return "EN_ROUTE";
        case CHARGING: return "CHARGING";
    }
    return "IDLE";
}

struct VertexData {
    unsigned int licensePlate;
    Status status;

    VertexData(unsigned int licensePlate, Status status)
        : licensePlate(licensePlate), status(status) {}

    [[nodiscard]] unsigned int getLicensePlate() const { return licensePlate; }
    [[nodiscard]] Status getStatus() const { return status; }

    void setStatus(const Status s) { status = s; }
    void setLicensePlate(unsigned int plate) { licensePlate = plate; }

    bool operator==(const VertexData& other) const {
        return licensePlate == other.licensePlate;
    }
    bool operator>(const VertexData& other) const {
        return licensePlate > other.licensePlate;
    }
    bool operator<(const VertexData& other) const {
        return licensePlate < other.licensePlate;
    }
};

class NOT_FOUND : public std::exception {
public:
    const char* what() const noexcept override {
        return "NOT_FOUND";
    }
};

struct OpTimingStats {
    uint64_t count = 0;
    uint64_t minNs = 0;
    uint64_t maxNs = 0;
    uint64_t totalNs = 0;

    void record(uint64_t durationNs) {
        if (count == 0 || durationNs < minNs) {
            minNs = durationNs;
        }
        if (count == 0 || durationNs > maxNs) {
            maxNs = durationNs;
        }
        totalNs += durationNs;
        ++count;
    }

    double avgNs() const {
        return (count == 0) ? 0.0 : static_cast<double>(totalNs) / static_cast<double>(count);
    }

    void reset() {
        count = 0;
        minNs = 0;
        maxNs = 0;
        totalNs = 0;
    }
};

class AutoFleetRegistry {
private:
    AVLTree<VertexData> tree;
    mutable OpTimingStats insertStats;
    mutable OpTimingStats removeStats;
    mutable OpTimingStats findStats;
    mutable OpTimingStats updateStatusStats;

    using Clock = std::chrono::high_resolution_clock;

    static uint64_t elapsedNs(const Clock::time_point& start, const Clock::time_point& end) {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count()
        );
    }

public:
    AutoFleetRegistry() = default;
    ~AutoFleetRegistry() = default;

    // INSERT(plate, status) - O(log n)
    void insert(unsigned int plate, Status status);

    // REMOVE(plate) - O(log n)
    void remove(unsigned int plate);

    // FIND(plate) - O(log n), מחזיר מצביע לנתוני הרכב או זורק NOT_FOUND
    [[nodiscard]] const VertexData* find(unsigned int plate) const;
    [[nodiscard]] VertexData* find(unsigned int plate);

    // UPDATE_STATUS(plate, status) - O(log n), עדכון במקום ללא שינוי מבני
    bool updateStatus(unsigned int plate, Status status);

    // RESET() - O(n), מנקה צמתים ומאפס מונים וזמנים
    void reset();

    int size() const { return tree.size(); }
    bool empty() const { return tree.empty(); }
    const TreeTelemetry& getTelemetry() const { return tree.getTelemetry(); }
    const OpTimingStats& getInsertStats() const { return insertStats; }
    const OpTimingStats& getRemoveStats() const { return removeStats; }
    const OpTimingStats& getFindStats() const { return findStats; }
    const OpTimingStats& getUpdateStatusStats() const { return updateStatusStats; }

    void exportStateJson(std::ostream& out, const char* lastMessage = "OK") const;
};