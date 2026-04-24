// This file contains the cache simulator implementation.

#include "vway/vway_cache.h"
#include "set_associative/set_associative_cache.h"

uint32_t L1_SIZE, L1_BLOCK_SIZE, L1_ASSOC, L1_TDR;
uint32_t L2_SIZE, L2_BLOCK_SIZE, L2_ASSOC, L2_TDR;
string trace_file;
BaseCache* L1;
BaseCache* L2;

int runSimulation() {

    ifstream file(trace_file);
    if (!file.is_open()) {
        cerr << "Invalid trace file" << endl;
        return 1;
    }

    int lineCount = 1;

    string line;
    while (getline(file, line)) {
        
        if (line.empty()) {
            continue;
        }

        stringstream ss(line);
        char operation;
        string address;
        ss >> operation >> address;

        uint32_t memoryAddress;
        stringstream(address) >> hex >> memoryAddress;
        uint32_t blockAddress = memoryAddress & ~(L1_BLOCK_SIZE - 1);

        L1->access(blockAddress, operation == 'w');

        lineCount ++;
    }
    return 0;
}

void printStats() {
    const int W1 = 16;
    const int W2 = 10;
    auto l1stats = L1->getStats();
    auto l2stats = L2 ? L2->getStats() : vector<uint32_t>(8, 0);
    auto l1AvgVictimDistance = (l1stats[5] > 0) ? float(l1stats[6]) / l1stats[5] : 0.0;
    auto l1WorstVictimDistance = l1stats[7];
    auto l2AvgVictimDistance = (l2stats[5] > 0) ? float(l2stats[6]) / l2stats[5] : 0.0;
    auto l2WorstVictimDistance = l2stats[7];

    cout << left;

    cout << "===== SIMULATOR CONFIGURATION =====" << endl;
    cout << setw(W1) << "CACHE" << setw(W2) << "L1" << setw(W2) << "L2" << endl;
    cout << setw(W1) << "SIZE" << setw(W2) << L1_SIZE << setw(W2) << L2_SIZE << endl;
    cout << setw(W1) << "BLOCK_SIZE" << setw(W2) << L1_BLOCK_SIZE << setw(W2) << L2_BLOCK_SIZE << endl;
    cout << setw(W1) << "ASSOC" << setw(W2) << L1_ASSOC << setw(W2) << L2_ASSOC << endl;
    cout << setw(W1) << "TDR" << setw(W2) << L1_TDR << setw(W2) << L2_TDR << endl;
    cout << setw(W1) << "TRACE_FILE" << setw(W2) << trace_file << endl;
    cout << endl;
    cout << "======= SIMULATION RESULTS ========" << endl;
    cout << setw(W1) << "CACHE" << setw(W2) << "L1" << setw(W2) << "L2" << endl;
    cout << setw(W1) << "READS" << setw(W2) << l1stats[0] << setw(W2) << l2stats[0] << endl;
    cout << setw(W1) << "READ MISSES" << setw(W2) << l1stats[1] << setw(W2) << l2stats[1] << endl;
    cout << setw(W1) << "WRITES" << setw(W2) << l1stats[2] << setw(W2) << l2stats[2] << endl;
    cout << setw(W1) << "WRITE MISSES" << setw(W2) << l1stats[3] << setw(W2) << l2stats[3] << endl;
    cout << setw(W1) << "WRITEBACKS" << setw(W2) << l1stats[4] << setw(W2) << l2stats[4] << endl;
    cout << setw(W1) << "AVG. V. DST." << setw(W2) << l1AvgVictimDistance << setw(W2) << l2AvgVictimDistance << endl;
    cout << setw(W1) << "WORST. DST." << setw(W2) << l1WorstVictimDistance << setw(W2) << l2WorstVictimDistance << endl;
    cout << endl;
}

int main(int args, char* argv[]) {
    if (args != 10) {
        cerr << "usage: ./exec <L1_SIZE> <L1_BLOCK_SIZE> <L1_ASSOC> <L1_TDR> <L2_SIZE> <L2_BLOCK_SIZE> <L2_ASSOC> <L2_TDR> <trace_file>" << endl;
        return 1;
    }

    L1_SIZE = stoi(argv[1]);
    L1_BLOCK_SIZE = stoi(argv[2]);
    L1_ASSOC = stoi(argv[3]);
    L1_TDR = stoi(argv[4]);
    L2_SIZE = stoi(argv[5]);
    L2_BLOCK_SIZE = stoi(argv[6]);
    L2_ASSOC = stoi(argv[7]);
    L2_TDR = stoi(argv[8]);
    trace_file = argv[9];

    uint32_t REUSE_COUNTER_WIDTH = 2; // default value

    if (L2_SIZE > 0) {
        if (L2_TDR == 0) {
            L2 = new SetAssociativeCache(L2_SIZE, L2_ASSOC, L2_BLOCK_SIZE, nullptr);
        } else {
            L2 = new VWayCache(L2_SIZE, L2_BLOCK_SIZE, L2_ASSOC, L2_TDR, REUSE_COUNTER_WIDTH, nullptr);
        }
    } else {
        L2 = nullptr;
    }

    if (L1_TDR == 0) {
        L1 = new SetAssociativeCache(L1_SIZE, L1_ASSOC, L1_BLOCK_SIZE, L2);
    } else {
        L1 = new VWayCache(L1_SIZE, L1_BLOCK_SIZE, L1_ASSOC, L1_TDR, REUSE_COUNTER_WIDTH, L2);
    }

    cout << "SIMULATION START . . . ";
    runSimulation();
    cout << "FINISH\n" << endl;
    printStats();
    return 0;
}