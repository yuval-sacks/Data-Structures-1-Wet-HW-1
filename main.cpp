#include "AutoFleetRegistry.h"
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <cassert>

static Status parseStatus(const char* str) {
    if (std::strcmp(str, "EN_ROUTE") == 0) return EN_ROUTE;
    if (std::strcmp(str, "CHARGING") == 0) return CHARGING;
    return IDLE;
}

static bool executeCommandLine(AutoFleetRegistry& reg, const char* line, char* msgOut, size_t msgSize) {
    char cmd[32] = {0};
    unsigned int plate = 0;
    char statusStr[32] = {0};

    int parsed = std::sscanf(line, "%31s %u %31s", cmd, &plate, statusStr);
    if (parsed <= 0 || cmd[0] == '#') {
        return true; // שורה ריקה או הערה
    }

    if (std::strcmp(cmd, "INSERT") == 0 && parsed >= 3) {
        reg.insert(plate, parseStatus(statusStr));
        std::snprintf(msgOut, msgSize, "INSERT %u %s -> OK", plate, statusStr);
    } else if (std::strcmp(cmd, "REMOVE") == 0 && parsed >= 2) {
        reg.remove(plate);
        std::snprintf(msgOut, msgSize, "REMOVE %u -> OK", plate);
    } else if (std::strcmp(cmd, "FIND") == 0 && parsed >= 2) {
        try {
            const VertexData* v = reg.find(plate);
            std::snprintf(msgOut, msgSize, "FIND %u -> FOUND (%s)", v->getLicensePlate(), statusToString(v->getStatus()));
        } catch (const NOT_FOUND&) {
            std::snprintf(msgOut, msgSize, "FIND %u -> NOT_FOUND", plate);
        }
    } else if (std::strcmp(cmd, "UPDATE_STATUS") == 0 && parsed >= 3) {
        bool ok = reg.updateStatus(plate, parseStatus(statusStr));
        std::snprintf(msgOut, msgSize, "UPDATE_STATUS %u %s -> %s",
                      plate, statusStr, ok ? "UPDATED" : "NOT_FOUND");
    } else if (std::strcmp(cmd, "RESET") == 0) {
        reg.reset();
        std::snprintf(msgOut, msgSize, "RESET -> OK");
    } else if (std::strcmp(cmd, "EXIT") == 0 || std::strcmp(cmd, "QUIT") == 0) {
        return false;
    } else {
        std::snprintf(msgOut, msgSize, "UNKNOWN_COMMAND: %s", cmd);
    }
    return true;
}

static void saveSnapshot(const AutoFleetRegistry& reg, const char* filename, const char* msg) {
    std::ofstream out(filename);
    if (out.is_open()) {
        reg.exportStateJson(out, msg);
    }
}

static void printTelemetrySummary(const AutoFleetRegistry& reg, const char* title) {
    const TreeTelemetry& m = reg.getTelemetry();
    std::cout << "=== " << title << " ===\n"
              << "Size: " << reg.size()
              << " | Current Height: " << m.currentHeight
              << " | Max Height: " << m.maxObservedHeight << "\n"
              << "Nodes Visited (Search): " << m.nodesVisitedSearch
              << " | Nodes Visited (Update): " << m.nodesVisitedUpdate << "\n"
              << "Single Rotations: " << m.singleRotations
              << " | Balancing Ptr Changes: " << m.balancingPointerChanges
              << " | Ordinary Ptr Changes: " << m.ordinaryPointerChanges
              << " | Height Updates: " << m.heightUpdates << "\n\n";
}

// סדרת בדיקות אוטומטית מלאה לחלק A (שלבים 1-5 + בדיקות קצה)
static void runPartATests() {
    std::cout << "Running Part A Verification Suite...\n\n";
    AutoFleetRegistry reg;

    // שלב 1: הכנסת 50, 20, 80, 10, 30 -> בניית עץ מאוזן ללא גלגולים (h=2)
    // (הערה: סדר זה מייצר את המבנה המדויק שעליו מתבססים שלבים 2, 3 ו-4)
    const unsigned int step1Keys[5] = {50, 20, 80, 10, 30};
    for (int i = 0; i < 5; ++i) {
        reg.insert(step1Keys[i], IDLE);
    }
    assert(reg.size() == 5);
    assert(reg.getTelemetry().singleRotations == 0);
    assert(reg.getTelemetry().currentHeight == 2);
    assert(reg.getTelemetry().ordinaryPointerChanges == 5);
    assert(reg.getTelemetry().balancingPointerChanges == 0);
    printTelemetrySummary(reg, "Step 1: After inserting 50, 20, 80, 10, 30");
    saveSnapshot(reg, "partA_step1.json", "Step 1 complete");

    // שלב 2: הכנסת 35 -> הפרת איזון בשורש 50 (BF=+2) וגלגול כפול LR (מעלה את 30 לשורש)
    reg.insert(35, EN_ROUTE);
    assert(reg.size() == 6);
    assert(reg.getTelemetry().singleRotations == 2);
    assert(reg.getTelemetry().currentHeight == 2);
    assert(reg.getTelemetry().balancingPointerChanges == 6);
    printTelemetrySummary(reg, "Step 2: After INSERT 35 (LR rotation at 50 -> new root 30)");
    saveSnapshot(reg, "partA_step2.json", "Step 2: LR rotation after INSERT 35");

    // שלב 3: FIND 30 (1 ביקור צומת, כי 30 כעת השורש) + INSERT 90 (ללא גלגול)
    uint64_t searchBefore = reg.getTelemetry().nodesVisitedSearch;
    const VertexData* found30 = reg.find(30);
    assert(found30 != nullptr && found30->getLicensePlate() == 30);
    assert(reg.getTelemetry().nodesVisitedSearch - searchBefore == 1);

    reg.insert(90, CHARGING);
    assert(reg.size() == 7);
    assert(reg.getTelemetry().singleRotations == 2);
    assert(reg.getTelemetry().currentHeight == 3);
    printTelemetrySummary(reg, "Step 3: After FIND 30 (1 node visited) and INSERT 90");
    saveSnapshot(reg, "partA_step3.json", "Step 3: FIND 30 + INSERT 90");

    // שלב 4: REMOVE 10 -> הפרת איזון בשורש 30 (BF=-2) וגלגול יחיד RR (rotateLeft(30))
    uint64_t ordBefore = reg.getTelemetry().ordinaryPointerChanges;
    uint64_t balBefore = reg.getTelemetry().balancingPointerChanges;
    uint64_t rotBefore = reg.getTelemetry().singleRotations;

    reg.remove(10);
    assert(reg.size() == 6);
    assert(reg.getTelemetry().singleRotations - rotBefore == 1);
    assert(reg.getTelemetry().ordinaryPointerChanges - ordBefore == 1);
    assert(reg.getTelemetry().balancingPointerChanges - balBefore == 3);
    assert(reg.getTelemetry().currentHeight == 2);
    printTelemetrySummary(reg, "Step 4: After REMOVE 10 (+1 Ordinary Ptr, +3 Balancing Ptr)");
    saveSnapshot(reg, "partA_step4.json", "Step 4: RR rotation after REMOVE 10");

    // בדיקות נוספות לממשק: עדכון סטטוס בהכנסת מפתח קיים, UPDATE_STATUS, חריגת NOT_FOUND, ומחיקת צומת עם 2 בנים
    reg.insert(50, CHARGING); // מפתח קיים -> מעדכן סטטוס בלי להגדיל size
    assert(reg.size() == 6);
    assert(reg.find(50)->getStatus() == CHARGING);

    assert(reg.updateStatus(80, EN_ROUTE) == true);
    assert(reg.find(80)->getStatus() == EN_ROUTE);
    assert(reg.updateStatus(999999, IDLE) == false);

    bool threwNotFound = false;
    try {
        (void)reg.find(999999);
    } catch (const NOT_FOUND&) {
        threwNotFound = true;
    }
    assert(threwNotFound);

    reg.remove(50); // מחיקת השורש שיש לו שני בנים (30 ו-80)
    assert(reg.size() == 5);

    // שלב 5: RESET מלא ובדיקת איפוס כל המונים
    reg.reset();
    assert(reg.size() == 0);
    assert(reg.empty());
    assert(reg.getTelemetry().currentHeight == -1);
    assert(reg.getTelemetry().nodesVisitedSearch == 0);
    assert(reg.getTelemetry().nodesVisitedUpdate == 0);
    assert(reg.getTelemetry().singleRotations == 0);
    assert(reg.getTelemetry().balancingPointerChanges == 0);
    assert(reg.getTelemetry().ordinaryPointerChanges == 0);
    assert(reg.getInsertStats().count == 0);
    assert(reg.getRemoveStats().count == 0);
    assert(reg.getFindStats().count == 0);
    assert(reg.getUpdateStatusStats().count == 0);
    printTelemetrySummary(reg, "Step 5: After RESET");
    saveSnapshot(reg, "partA_step5.json", "Step 5: RESET complete");

    std::cout << "All Part A assertions passed successfully!\n";
}

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::strcmp(argv[1], "--test-a") == 0) {
        runPartATests();
        return 0;
    }

    AutoFleetRegistry reg;
    char msg[256] = "Initialized";

    // מצב טעינת קובץ פקודות: ./autofleet --file commands.txt
    if (argc >= 3 && std::strcmp(argv[1], "--file") == 0) {
        std::ifstream inFile(argv[2]);
        if (!inFile.is_open()) {
            std::cerr << "Failed to open command file: " << argv[2] << "\n";
            return 1;
        }
        char line[256];
        while (inFile.getline(line, sizeof(line))) {
            if (!executeCommandLine(reg, line, msg, sizeof(msg))) break;
            std::cout << msg << "\n";
        }
        saveSnapshot(reg, "state.json", msg);
        printTelemetrySummary(reg, "Batch Execution Summary");
        return 0;
    }

    // מצב CLI אינטראקטיבי המייצא state.json לאחר כל פקודה
    saveSnapshot(reg, "state.json", msg);
    std::cout << "AutoFleet AVL CLI Ready (commands: INSERT, REMOVE, FIND, UPDATE_STATUS, RESET, EXIT)\n";
    char line[256];
    while (std::cout << "> " && std::cin.getline(line, sizeof(line))) {
        if (!executeCommandLine(reg, line, msg, sizeof(msg))) break;
        std::cout << msg << "\n";
        saveSnapshot(reg, "state.json", msg);
    }

    return 0;
}