// This is the header file for Set Associative Cache Implementation.

#include "../base/base_cache.h"

// Stats class to keep track of cache statistics
// It includes the number of reads, read misses, writes, write misses, and write backs
class Stats {
public:
    Stats();
    void incrementReads();
    void incrementReadMisses();
    void incrementWrites();
    void incrementWriteMisses();
    void incrementWriteBacks();
    uint32_t getReads();
    uint32_t getReadMisses();
    uint32_t getWrites();
    uint32_t getWriteMisses();
    uint32_t getWriteBacks();
    std::vector<uint32_t> getStats();

private:
    uint32_t reads;
    uint32_t readMisses;
    uint32_t writes;
    uint32_t writeMisses;
    uint32_t writeBacks;
};

// Block class to represent a block in the cache
// It includes the size of the block, valid bit, dirty bit, and tag
class Block {
public:
    Block(uint32_t _SIZE);
    uint32_t getTag();
    int searchTag(uint32_t _tag);
    bool isValid();
    bool isDirty();
    int update(bool _dirty);
    int update(bool _dirty, uint32_t _tag);
    int update(bool _valid, bool _dirty, uint32_t _tag);
    int clean();

private:
    bool valid;
    bool dirty;
    uint32_t SIZE;
    uint32_t tag;
};

// Set class to represent a set in the cache
// It includes the block size, associativity, and a vector of blocks
// It also includes a vector for LRU tracking
class Set {
public:
    Set(uint32_t _BLOCK_SIZE, uint32_t _ASSOC);
    int getFreeBlockNumber();
    int getLRUBlockNumber();
    int searchTag(uint32_t _tag);
    int performRead(int blockNumber);
    int performWrite(int blockNumber);
    int insertBlock(int blockNumber, uint32_t _tag, bool _dirty);
    Block evictBlock(int blockNumber);
    std::vector<std::pair<uint32_t, bool>> getContents();

private:
    uint32_t BLOCK_SIZE, ASSOC;
    std::vector<Block> blocks;
    std::vector<int> LRU;
    int updateLRU(int blockNumber);
};

// SetAssociativeCache class to represent a set associative cache
// It includes the size, associativity, block size, and a vector of sets
// It also includes a pointer to the next level memory (if any) and a stats object
// Implements WBWA (Write Back, Write Allocate) policy in the access method
class SetAssociativeCache : public BaseCache {
public:
    SetAssociativeCache(uint32_t _SIZE, uint32_t _ASSOC, uint32_t _BLOCK_SIZE, BaseCache* _nextLevelMemory=nullptr);
    void access(uint32_t address, bool isWrite);
    std::vector<uint32_t> getStats();
    std::vector<uint32_t> getConfiguration();
    std::vector<std::vector<std::pair<uint32_t, bool>>> getContents();

private:
    uint32_t SIZE, ASSOC, BLOCK_SIZE;
    uint32_t NUM_BLOCKS, NUM_SETS;
    uint32_t TAG_MASK, INDEX_MASK, OFFSET_MASK;
    std::vector<Set> sets;
    Stats* stats;
    BaseCache* nextLevelMemory;
};

