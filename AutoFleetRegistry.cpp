#include "AutoFleetRegistry.h"

void AutoFleetRegistry::insert(unsigned int plate, Status status) {
    Clock::time_point t0 = Clock::now();
    tree.insert(VertexData(plate, status));
    Clock::time_point t1 = Clock::now();
    insertStats.record(elapsedNs(t0, t1));
}

void AutoFleetRegistry::remove(unsigned int plate) {
    Clock::time_point t0 = Clock::now();
    tree.remove(VertexData(plate, IDLE));
    Clock::time_point t1 = Clock::now();
    removeStats.record(elapsedNs(t0, t1));
}

const VertexData* AutoFleetRegistry::find(unsigned int plate) const {
    Clock::time_point t0 = Clock::now();
    VertexData dummy(plate, IDLE);
    const VertexData* helper = tree.find(dummy);
    Clock::time_point t1 = Clock::now();
    findStats.record(elapsedNs(t0, t1));

    if (helper) {
        return helper;
    }
    throw NOT_FOUND();
}

VertexData* AutoFleetRegistry::find(unsigned int plate) {
    Clock::time_point t0 = Clock::now();
    VertexData dummy(plate, IDLE);
    VertexData* helper = tree.find(dummy);
    Clock::time_point t1 = Clock::now();
    findStats.record(elapsedNs(t0, t1));

    if (helper) {
        return helper;
    }
    throw NOT_FOUND();
}

bool AutoFleetRegistry::updateStatus(unsigned int plate, Status status) {
    Clock::time_point t0 = Clock::now();
    VertexData dummy(plate, IDLE);
    VertexData* helper = tree.find(dummy);
    bool updated = false;
    if (helper) {
        helper->setStatus(status);
        updated = true;
    }
    Clock::time_point t1 = Clock::now();
    updateStatusStats.record(elapsedNs(t0, t1));
    return updated;
}

void AutoFleetRegistry::reset() {
    tree.clear();
    insertStats.reset();
    removeStats.reset();
    findStats.reset();
    updateStatusStats.reset();
}

void AutoFleetRegistry::exportStateJson(std::ostream& out, const char* lastMessage) const {
    const TreeTelemetry& m = tree.getTelemetry();
    out << "{\n"
        << "  \"lastMessage\": \"" << lastMessage << "\",\n"
        << "  \"size\": " << tree.size() << ",\n"
        << "  \"telemetry\": {\n"
        << "    \"nodesVisitedSearch\": " << m.nodesVisitedSearch << ",\n"
        << "    \"nodesVisitedUpdate\": " << m.nodesVisitedUpdate << ",\n"
        << "    \"singleRotations\": " << m.singleRotations << ",\n"
        << "    \"balancingPointerChanges\": " << m.balancingPointerChanges << ",\n"
        << "    \"ordinaryPointerChanges\": " << m.ordinaryPointerChanges << ",\n"
        << "    \"heightUpdates\": " << m.heightUpdates << ",\n"
        << "    \"currentHeight\": " << m.currentHeight << ",\n"
        << "    \"maxObservedHeight\": " << m.maxObservedHeight << "\n"
        << "  },\n"
        << "  \"timings\": {\n"
        << "    \"INSERT\": {\"count\":" << insertStats.count << ",\"minNs\":" << insertStats.minNs
        << ",\"maxNs\":" << insertStats.maxNs << ",\"avgNs\":" << insertStats.avgNs() << "},\n"
        << "    \"REMOVE\": {\"count\":" << removeStats.count << ",\"minNs\":" << removeStats.minNs
        << ",\"maxNs\":" << removeStats.maxNs << ",\"avgNs\":" << removeStats.avgNs() << "},\n"
        << "    \"FIND\": {\"count\":" << findStats.count << ",\"minNs\":" << findStats.minNs
        << ",\"maxNs\":" << findStats.maxNs << ",\"avgNs\":" << findStats.avgNs() << "},\n"
        << "    \"UPDATE_STATUS\": {\"count\":" << updateStatusStats.count << ",\"minNs\":" << updateStatusStats.minNs
        << ",\"maxNs\":" << updateStatusStats.maxNs << ",\"avgNs\":" << updateStatusStats.avgNs() << "}\n"
        << "  },\n"
        << "  \"tree\": ";

    tree.exportTreeJson(out, [](std::ostream& os, const VertexData& v) {
        os << "\"plate\":" << v.getLicensePlate()
           << ",\"status\":\"" << statusToString(v.getStatus()) << "\"";
    });
    out << "\n}\n";
}