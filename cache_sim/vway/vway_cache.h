// This is the header file for V-Way Cache Implementation.

#include "../base/base_cache.h"
#define READ 0x1
#define WRITE 0x2
#define READ_MISS 0x4
#define WRITE_MISS 0x8
#define WRITE_BACK 0x10

// CacheStatistics class to keep track of cache statistics
// It includes the number of reads, read misses, writes, write misses, write backs, and victim requests
// It also includes the total victim distance and the worst victim distance
class CacheStatistics {
public:
    CacheStatistics();

    void updateStats(uint32_t flags);
    void updateVictimStats(uint32_t distance);
    std::vector<uint32_t> getStats();

private:
    uint32_t reads;
    uint32_t readMisses;
    uint32_t writes;
    uint32_t writeMisses;
    uint32_t writeBacks;
    uint32_t victimRequests;
    uint32_t totalVictimDistance;
    uint32_t worstVictimDistance;
};

// TagEntry class to represent a tag entry in the Tag Store
// It includes the valid bit, dirty bit, tag, and fptr
class TagEntry{
    public:
    TagEntry();
    bool valid;
    bool dirty;
    uint32_t tag;
    uint32_t fptr;
};

// TagStore class to represent the Tag Store
// It includes the associativity, TDR, number of tag sets, and a vector of tag entries
// It also includes a vector for LRU tracking
class TagStore{
public:
    TagStore(uint32_t _ASSOC, uint32_t _TDR, uint32_t _NUM_TAG_SETS);
    bool isValid(uint32_t index);
    bool isDirty(uint32_t index);
    uint32_t getTag(uint32_t index);
    uint32_t getFptr(uint32_t index);
    vector<int> getLruList(uint32_t index);

    uint32_t searchTagEntry(uint32_t tagSetIndex, uint32_t tag);
    uint32_t getFreeTagEntry(uint32_t tagSetIndex);
    uint32_t getLruTagEntry(uint32_t tagSetIndex);

    void evictTagEntry(uint32_t index);
    void updateTagEntry(uint32_t index, bool dirty);
    void updateTagEntry(uint32_t index, bool dirty, uint32_t tag, uint32_t fptr);
    void updateTagEntry(uint32_t index, bool dirty, uint32_t tag, uint32_t fptr, bool valid);
    
private:
    const uint32_t ASSOC;
    const uint32_t TDR;
    const uint32_t NUM_TAG_SETS;
    const uint32_t TAG_SET_SIZE;
    vector<vector<TagEntry>> tagStore;
    vector<list<uint32_t>> lru;
};

// DataVictimInfo class to encapsulate information about a data victim
// It includes the index of the data entry, a flag to indicate if eviction is needed,
// the tag entry to be evicted, and the victim distance
class DataVictimInfo {
public:
    DataVictimInfo();
    uint32_t index;
    bool evictionNeeded;
    uint32_t tagEntryToBeEvicted;
    uint32_t victimDistance;
};

// DataEntry class to represent a data entry in the Data Store
// It includes the valid bit, reuse counter, and a flag to indicate if it is initialized
class DataEntry {
public:
    DataEntry(uint32_t REUSE_COUNTER_WIDTH);
    void reuse();
    bool test();

    bool valid;
    uint32_t rptr;

    const uint32_t MAX_COUNTER_VALUE;
    bool isInitialized;
    uint32_t counterValue;
};

// DataStore class to represent the Data Store
// It includes the number of blocks, a pointer to the current block, and a vector of data entries
// It also includes a method to get the data victim information
class DataStore {
public:
    DataStore(uint32_t _NUM_BLOCKS, uint32_t REUSE_COUNTER_WIDTH);
    bool isValid(uint32_t index);
    uint32_t getRptr(uint32_t index);
    uint32_t getCounterValue(uint32_t index);

    void accessDataEntry(uint32_t index);
    void accessDataEntry(uint32_t index, uint32_t rptr);
    void cleanDataEntry(uint32_t index);

    DataVictimInfo getDataVictim();

private:
    const uint32_t NUM_BLOCKS;
    uint32_t ptr;
    vector<DataEntry> dataStore;
};

// VWayCache class to represent a V-Way Cache
// It includes the size, block size, associativity, TDR, and a pointer to the next level memory
// Implements WBWA (Write Back, Write Allocate) policy in the access method
class VWayCache : public BaseCache {
public:
    VWayCache(uint32_t _SIZE, uint32_t _BLOCK_SIZE, uint32_t _ASSOC, uint32_t _TDR, uint32_t REUSE_COUNTER_WIDTH, BaseCache* _nextLevelMemory);
    void access(uint32_t blockAddress, bool isWrite);
    void printContents();
    std::vector<uint32_t> getStats();

private:
    const uint32_t SIZE;
    const uint32_t BLOCK_SIZE;
    const uint32_t ASSOC;
    const uint32_t TDR;
    
    const uint32_t NUM_BLOCKS;
    const uint32_t NUM_TAG_SETS;
    const uint32_t TAG_SET_SIZE;
    const uint32_t OFFSET_MASK;
    const uint32_t INDEX_MASK;
    const uint32_t TAG_MASK;

    TagStore tagStore;
    DataStore dataStore;
    BaseCache* nextLevelMemory;

    CacheStatistics stats;
};
