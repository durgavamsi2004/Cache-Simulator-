// This file contains the implementation of a set associative cache.
// It includes the Block, Set, and SetAssociativeCache classes, as well as the Stats class for tracking cache statistics.

#include "set_associative_cache.h"

// Block
Block::Block(uint32_t _SIZE) {
    SIZE = _SIZE;
    valid = false;
    dirty = false;
    tag = 0;
}

uint32_t Block::getTag() {
    return tag;
}

int Block::searchTag(uint32_t _tag) {
    if (valid && tag == _tag) {
        return 0;
    } else {
        return -1;
    }
}

bool Block::isValid() {
    return valid;
}

bool Block::isDirty() {
    return dirty;
}

int Block::update(bool _dirty) {
    dirty = _dirty;
    return 0;
}

int Block::update(bool _dirty, uint32_t _tag) {
    dirty = _dirty;
    tag = _tag;
    return 0;
}

int Block::update(bool _valid, bool _dirty, uint32_t _tag) {
    valid = _valid;
    dirty = _dirty;
    tag = _tag;
    return 0;
}

int Block::clean() {
    valid = false;
    dirty = false;
    tag = 0;
    return 0;
}



// Set
Set::Set(uint32_t _BLOCK_SIZE, uint32_t _ASSOC) {
    BLOCK_SIZE = _BLOCK_SIZE;
    ASSOC = _ASSOC;
    for (int i = 0; i < ASSOC; i++) {
        blocks.push_back(Block(BLOCK_SIZE));
        LRU.push_back(0);
    }
}

int Set::getFreeBlockNumber() {
    for (int i = 0; i < ASSOC; i++) {
        if (blocks[i].isValid()) {
            continue;
        } else {
            return i;
        }
    }
    return -1;
}

int Set::getLRUBlockNumber() {
    int index = 0;
    for (int i = 0; i < ASSOC; i++) {
        if (LRU[index] < LRU[i]) {
            index = i;
        }
    }
    return index;
}

int Set::searchTag(uint32_t _tag) {
    for (int i = 0; i < ASSOC; i++) {
        if (blocks[i].searchTag(_tag) == 0) {
            return i;
        }
    }
    return -1;
}

int Set::performRead(int blockNumber) {
    if (blockNumber < 0 || blockNumber >= ASSOC) {
        return -1;
    } else {
        updateLRU(blockNumber);
        return 0;
    }
}

int Set::performWrite(int blockNumber) {
    if (blockNumber < 0 || blockNumber >= ASSOC) {
        return -1;
    } else {
        blocks[blockNumber].update(true);
        updateLRU(blockNumber);
        return 0;
    }
}

int Set::insertBlock(int blockNumber, uint32_t _tag, bool _dirty) {
    if (blockNumber < 0 || blockNumber >= ASSOC) {
        return -1;
    }
    blocks[blockNumber].update(true, _dirty, _tag);
    return 0;
}

// for every eviction there's a insertion before it. . . 
Block Set::evictBlock(int blockNumber) {
    Block blockToBeEvicted = blocks[blockNumber];
    blocks[blockNumber].clean();
    return blockToBeEvicted;
}

std::vector<std::pair<uint32_t, bool>> Set::getContents() {
    // return the contents of the set in LRU order
    std::vector<std::pair<uint32_t, bool>> contents;
    for (int i = 0; i < ASSOC; i++) {
        for (int j = 0; j < ASSOC; j++) {
            if (LRU[j] == i) {
                contents.push_back({blocks[j].getTag(), blocks[j].isDirty()});
            }
        }
    }
    return contents;
}

int Set::updateLRU(int blockNumber) {

    for (int i = 0; i < ASSOC; i++) {
        if (i == blockNumber) {
            continue;
        }
        if (LRU[i] <= LRU[blockNumber]) {
            LRU[i]++;
        }
    }
    LRU[blockNumber] = 0;
    return 0;
}


// SetAssociativeSetAssociativeCache
SetAssociativeCache::SetAssociativeCache(uint32_t _SIZE, uint32_t _ASSOC, uint32_t _BLOCK_SIZE, BaseCache* _nextLevelMemory) {
    SIZE = _SIZE;
    ASSOC = _ASSOC;
    BLOCK_SIZE = _BLOCK_SIZE;
    NUM_BLOCKS = SIZE / BLOCK_SIZE;
    NUM_SETS = NUM_BLOCKS / ASSOC;

    // generate masks
    OFFSET_MASK = BLOCK_SIZE - 1;
    INDEX_MASK = (NUM_SETS - 1) * BLOCK_SIZE;
    TAG_MASK = (0-1) ^ INDEX_MASK ^ OFFSET_MASK;

    sets.reserve(NUM_SETS);
    for (int i = 0; i < NUM_SETS; i++) {
        sets.push_back(Set(BLOCK_SIZE, ASSOC));
    }

    stats = new Stats();
    nextLevelMemory = _nextLevelMemory;
}

void SetAssociativeCache::access(uint32_t blockAddress, bool isWrite) {

    uint32_t index = (blockAddress & INDEX_MASK) / BLOCK_SIZE;
    uint32_t tag = blockAddress & TAG_MASK;
    int blockNumber = sets[index].searchTag(tag);

    if (blockNumber >= 0) { // SetAssociativeCache hit

        if (isWrite) {
            sets[index].performWrite(blockNumber);
            stats->incrementWrites();
        } else {
            sets[index].performRead(blockNumber);
            stats->incrementReads();
        }

    } else { // SetAssociativeCache miss

        int freeBlockNumber = sets[index].getFreeBlockNumber();

        if (freeBlockNumber >= 0) { // set has free block

            if (nextLevelMemory != nullptr) {
                nextLevelMemory->access(blockAddress, false);
            }

            sets[index].insertBlock(freeBlockNumber, tag, false);

            if (isWrite) {
                sets[index].performWrite(freeBlockNumber);
                stats->incrementWrites();
                stats->incrementWriteMisses();
            } else {
                sets[index].performRead(freeBlockNumber);
                stats->incrementReads();
                stats->incrementReadMisses();
            }

        } else { // set is full

            int evictingSetBlockNumber = sets[index].getLRUBlockNumber();
            Block evictedBlockFromSet = sets[index].evictBlock(evictingSetBlockNumber);

            if (evictedBlockFromSet.isDirty()) {

                if (nextLevelMemory != nullptr) {
                    int evictedBlockAddress = evictedBlockFromSet.getTag() | (index * BLOCK_SIZE);
                    nextLevelMemory->access(evictedBlockAddress, true);
                }

                stats->incrementWriteBacks();

            }

            if (nextLevelMemory != nullptr) {
                nextLevelMemory->access(blockAddress, false);
            }

            sets[index].insertBlock(evictingSetBlockNumber, tag, false);

            if (isWrite) {
                sets[index].performWrite(evictingSetBlockNumber);
                stats->incrementWrites();
                stats->incrementWriteMisses();
            } else {
                sets[index].performRead(evictingSetBlockNumber);
                stats->incrementReads();
                stats->incrementReadMisses();
            }
            
        }
    }
}

std::vector<uint32_t> SetAssociativeCache::getConfiguration() {
    return {SIZE, ASSOC, BLOCK_SIZE};
}

std::vector<uint32_t> SetAssociativeCache::getStats() {
    return stats->getStats();
}

std::vector<std::vector<std::pair<uint32_t, bool>>> SetAssociativeCache::getContents() {
    std::vector<std::vector<std::pair<uint32_t, bool>>> contents;
    for (int i = 0; i < NUM_SETS; i++) {
        contents.push_back(sets[i].getContents());
    }
    return contents;
}

Stats::Stats() {
    reads = 0;
    readMisses = 0;
    writes = 0;
    writeMisses = 0;
}

void Stats::incrementReads() {
    reads++;
}

void Stats::incrementReadMisses() {
    readMisses++;
}

void Stats::incrementWrites() {
    writes++;
}

void Stats::incrementWriteMisses() {
    writeMisses++;
}

void Stats::incrementWriteBacks() {
    writeBacks++;
}

uint32_t Stats::getReads() {
    return reads;
}

uint32_t Stats::getReadMisses() {
    return readMisses;
}

uint32_t Stats::getWrites() {
    return writes;
}

uint32_t Stats::getWriteMisses() {
    return writeMisses;
}

uint32_t Stats::getWriteBacks() {
    return writeBacks;
}

std::vector<uint32_t> Stats::getStats() {
    return {reads, readMisses, writes, writeMisses, writeBacks, 0, 0, 0};
}


