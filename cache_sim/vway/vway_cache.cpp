// This file contains the implementation of a V-Way Cache.

#include "vway_cache.h"

CacheStatistics::CacheStatistics()
: reads(0),
readMisses(0),
writes(0),
writeMisses(0),
writeBacks(0),
victimRequests(0),
totalVictimDistance(0),
worstVictimDistance(0) {};

void CacheStatistics::updateStats(uint32_t flags) {
    if (flags & READ) {
        reads ++;
    }
    if (flags & READ_MISS) {
        readMisses ++;
    }
    if (flags & WRITE) {
        writes ++;
    }
    if (flags & WRITE_MISS) {
        writeMisses ++;
    }
    if (flags & WRITE_BACK) {
        writeBacks ++;
    }
}

void CacheStatistics::updateVictimStats(uint32_t distance) {
    victimRequests ++;
    totalVictimDistance += distance;
    worstVictimDistance = max(worstVictimDistance, distance);
}

std::vector<uint32_t> CacheStatistics::getStats() {
    return {reads, readMisses, writes, writeMisses, writeBacks, victimRequests, totalVictimDistance, worstVictimDistance};
}

TagEntry::TagEntry() 
: valid(false), 
dirty(false), 
tag(0), 
fptr(0) {};

TagStore::TagStore(uint32_t _ASSOC, uint32_t _TDR, uint32_t _NUM_TAG_SETS) 
: ASSOC(_ASSOC), 
TDR(_TDR), 
NUM_TAG_SETS(_NUM_TAG_SETS), 
TAG_SET_SIZE(_ASSOC * _TDR),
tagStore(vector<vector<TagEntry>>(_NUM_TAG_SETS, vector<TagEntry>(_TDR*_ASSOC, TagEntry()))),
lru(vector<list<uint32_t>>(_NUM_TAG_SETS, list<uint32_t>())) {};

bool TagStore::isValid(uint32_t index) {
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;
    return tagStore[tagSetIndex][tagEntryIndex].valid;
}

bool TagStore::isDirty(uint32_t index){
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;
    return tagStore[tagSetIndex][tagEntryIndex].dirty;
}

uint32_t TagStore::getTag(uint32_t index){
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;
    return tagStore[tagSetIndex][tagEntryIndex].tag;
}

uint32_t TagStore::getFptr(uint32_t index){
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;
    return tagStore[tagSetIndex][tagEntryIndex].fptr;
}

vector<int> TagStore::getLruList(uint32_t index) {
    return vector<int>(lru[index].begin(), lru[index].end());
}

uint32_t TagStore::searchTagEntry(uint32_t tagSetIndex, uint32_t tag) {
    for (uint32_t i = 0; i < TAG_SET_SIZE; i ++) {
        auto &tagEntry = tagStore[tagSetIndex][i];
        if (tagEntry.valid && tagEntry.tag == tag) {
            return i;
        }
    }
    return TAG_SET_SIZE;
}

uint32_t TagStore::getFreeTagEntry(uint32_t tagSetIndex) {
    for (uint32_t i = 0; i < TAG_SET_SIZE; i ++) {
        auto &tagEntry = tagStore[tagSetIndex][i];
        if (!tagEntry.valid) {
            return i;
        }
    }
    return TAG_SET_SIZE;
}

uint32_t TagStore::getLruTagEntry(uint32_t tagSetIndex) {
    return lru[tagSetIndex].back();
}

void TagStore::evictTagEntry(uint32_t index) {
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;

    auto &tagEntry = tagStore[tagSetIndex][tagEntryIndex];
    tagEntry.valid = false;
    tagEntry.dirty = false;
    tagEntry.tag = 0;
    tagEntry.fptr = 0;

    auto &tagSetLru = lru[tagSetIndex];
    for (auto it = tagSetLru.begin(); it != tagSetLru.end(); ++it) {
        if (*it == tagEntryIndex) {
            tagSetLru.erase(it);
            break;
        }
    }
}

void TagStore::updateTagEntry(uint32_t index, bool dirty) {
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;

    auto &tagEntry = tagStore[tagSetIndex][tagEntryIndex];
    tagEntry.dirty = dirty;

    auto &tagSetLru = lru[tagSetIndex];
    for (auto it = tagSetLru.begin(); it != tagSetLru.end(); ++it) {
        if (*it == tagEntryIndex) {
            tagSetLru.erase(it);
            break;
        }
    }
    tagSetLru.push_front(tagEntryIndex);
}

void TagStore::updateTagEntry(uint32_t index, bool dirty, uint32_t tag, uint32_t fptr) {
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;

    auto &tagEntry = tagStore[tagSetIndex][tagEntryIndex];
    tagEntry.dirty = dirty;
    tagEntry.tag = tag;
    tagEntry.fptr = fptr;

    auto &tagSetLru = lru[tagSetIndex];
    for (auto it = tagSetLru.begin(); it != tagSetLru.end(); ++it) {
        if (*it == tagEntryIndex) {
            tagSetLru.erase(it);
            break;
        }
    }
    tagSetLru.push_front(tagEntryIndex);
}

void TagStore::updateTagEntry(uint32_t index, bool dirty, uint32_t tag, uint32_t fptr, bool valid) {
    auto tagSetIndex = index / TAG_SET_SIZE;
    auto tagEntryIndex = index % TAG_SET_SIZE;

    auto &tagEntry = tagStore[tagSetIndex][tagEntryIndex];
    tagEntry.valid = valid;
    tagEntry.dirty = dirty;
    tagEntry.tag = tag;
    tagEntry.fptr = fptr;

    auto &tagSetLru = lru[tagSetIndex];
    for (auto it = tagSetLru.begin(); it != tagSetLru.end(); ++it) {
        if (*it == tagEntryIndex) {
            tagSetLru.erase(it);
            break;
        }
    }
    tagSetLru.push_front(tagEntryIndex);
}

DataVictimInfo::DataVictimInfo() 
: index(0), 
evictionNeeded(false), 
tagEntryToBeEvicted(0),
victimDistance(0) {};

DataEntry::DataEntry(uint32_t REUSE_COUNTER_WIDTH) 
: valid(false), 
rptr(0),
MAX_COUNTER_VALUE((1 << REUSE_COUNTER_WIDTH) - 1),
isInitialized(false),
counterValue(0) {};

void DataEntry::reuse() {
    valid = true;
    if (isInitialized) {
        counterValue = min(counterValue+1, MAX_COUNTER_VALUE);
    } else {
        isInitialized = true;
        counterValue = 0;
    }
}

bool DataEntry::test() {
    if (counterValue > 0) {
        counterValue --;
        return true;
    } else {
        isInitialized = false;
        valid = false;
        return false;
    }
}

DataStore::DataStore(uint32_t _NUM_BLOCKS, uint32_t REUSE_COUNTER_WIDTH) 
: NUM_BLOCKS(_NUM_BLOCKS), 
ptr(0), 
dataStore(vector<DataEntry>(_NUM_BLOCKS,DataEntry(REUSE_COUNTER_WIDTH))) {};

bool DataStore::isValid(uint32_t index) {
    return dataStore[index].valid;
}

uint32_t DataStore::getRptr(uint32_t index) {
    return dataStore[index].rptr;
}

uint32_t DataStore::getCounterValue(uint32_t index) {
    return dataStore[index].counterValue;
}

void DataStore::accessDataEntry(uint32_t index) {
    dataStore[index].reuse();
}

void DataStore::accessDataEntry(uint32_t index, uint32_t rptr) {
    dataStore[index].reuse();
    dataStore[index].rptr = rptr;
}

void DataStore::cleanDataEntry(uint32_t index) {
    dataStore[index].valid = false;
    dataStore[index].rptr = 0;
    dataStore[index].counterValue = 0;
    dataStore[index].isInitialized = false;
}

DataVictimInfo DataStore::getDataVictim() {
    uint32_t victimDistance = 0;

    while (dataStore[ptr].test()) {
        ptr = (ptr + 1) % NUM_BLOCKS;
        victimDistance ++;
    }

    DataVictimInfo dataVictimInfo;
    dataVictimInfo.index = ptr;
    dataVictimInfo.evictionNeeded = dataStore[ptr].valid;
    dataVictimInfo.tagEntryToBeEvicted = dataStore[ptr].rptr;
    dataVictimInfo.victimDistance = victimDistance;

    ptr = (ptr + 1) % NUM_BLOCKS;
    return dataVictimInfo;
}

VWayCache::VWayCache(uint32_t _SIZE, uint32_t _BLOCK_SIZE, uint32_t _ASSOC, uint32_t _TDR, uint32_t REUSE_COUNTER_WIDTH, BaseCache* _nextLevelMemory)
: SIZE(_SIZE), 
BLOCK_SIZE(_BLOCK_SIZE), 
ASSOC(_ASSOC), 
TDR(_TDR), 
NUM_BLOCKS(_SIZE / _BLOCK_SIZE),
NUM_TAG_SETS(_SIZE/(_ASSOC * _BLOCK_SIZE)),
TAG_SET_SIZE(_ASSOC * _TDR),
OFFSET_MASK(_BLOCK_SIZE - 1), // 000 000 XXX
INDEX_MASK((_SIZE/(_ASSOC * _BLOCK_SIZE) - 1) * _BLOCK_SIZE), // 000 XXX 000
TAG_MASK((0-1) ^ ((_SIZE/(_ASSOC * _BLOCK_SIZE) - 1) * _BLOCK_SIZE) ^ (_BLOCK_SIZE - 1)), // XXX 000 000
tagStore(TagStore(_ASSOC, _TDR, _SIZE/(_ASSOC *_BLOCK_SIZE))), 
dataStore(DataStore((_SIZE/_BLOCK_SIZE), REUSE_COUNTER_WIDTH)),
nextLevelMemory(_nextLevelMemory) {};

void VWayCache::access(uint32_t blockAddress, bool isWrite) {
    uint32_t statFlag = 0;

    uint32_t tagSetIndex = (blockAddress & INDEX_MASK) / BLOCK_SIZE;
    uint32_t tag = blockAddress & TAG_MASK;

    statFlag |= isWrite ? WRITE : READ;

    auto tagEntryOffset = tagStore.searchTagEntry(tagSetIndex, tag);

    if (tagEntryOffset < TAG_SET_SIZE) { // Cache HIT

        auto tagEntryIndex = tagSetIndex * TAG_SET_SIZE + tagEntryOffset;
        tagStore.updateTagEntry(tagEntryIndex, isWrite);

        uint32_t fptr = tagStore.getFptr(tagEntryIndex);
        dataStore.accessDataEntry(fptr);

    } else { // Cache MISS

        statFlag |= isWrite ? WRITE_MISS : READ_MISS;

        auto freeTagEntryOffset = tagStore.getFreeTagEntry(tagSetIndex);

        if (freeTagEntryOffset < TAG_SET_SIZE) { // Free TAG ENTRY found

            auto dataVictim = dataStore.getDataVictim();

            stats.updateVictimStats(dataVictim.victimDistance);

            if (dataVictim.evictionNeeded) {

                auto victimDataEntryIndex = dataVictim.index;
                auto victimTagEntryIndex = dataVictim.tagEntryToBeEvicted;
                auto victimTag = tagStore.getTag(victimTagEntryIndex);
                auto victimBlockAddress = victimTag + (tagSetIndex * BLOCK_SIZE);

                if (tagStore.isDirty(victimTagEntryIndex)) {

                    statFlag |= WRITE_BACK;

                    if (nextLevelMemory) {
                        nextLevelMemory->access(victimBlockAddress, true);
                    }
                }

                dataStore.cleanDataEntry(victimDataEntryIndex);
                tagStore.evictTagEntry(dataVictim.tagEntryToBeEvicted);
            }

            if (nextLevelMemory) {
                nextLevelMemory->access(blockAddress, false);
            }

            auto freeTagEntryIndex = tagSetIndex * TAG_SET_SIZE + freeTagEntryOffset;
            dataStore.accessDataEntry(dataVictim.index, freeTagEntryIndex);
            tagStore.updateTagEntry(freeTagEntryIndex, isWrite, tag, dataVictim.index, true);

        } else { // TAG SET is full

            auto lruTagEntryOffset = tagStore.getLruTagEntry(tagSetIndex);
            auto lruTagEntryIndex = tagSetIndex * TAG_SET_SIZE + lruTagEntryOffset;
            
            auto victimTag = tagStore.getTag(lruTagEntryIndex);
            auto victimBlockAddress = victimTag + (tagSetIndex * BLOCK_SIZE);
            auto victimDataEntryIndex = tagStore.getFptr(lruTagEntryIndex);

            if (tagStore.isDirty(lruTagEntryIndex)) {
                statFlag |= WRITE_BACK;
                if (nextLevelMemory) {
                    nextLevelMemory->access(victimBlockAddress, true);
                }
            }

            tagStore.evictTagEntry(lruTagEntryIndex);
            dataStore.cleanDataEntry(victimDataEntryIndex);

            if (nextLevelMemory) {
                nextLevelMemory->access(blockAddress, false);
            }

            tagStore.updateTagEntry(lruTagEntryIndex, isWrite, tag, victimDataEntryIndex, true);
            dataStore.accessDataEntry(victimDataEntryIndex, lruTagEntryIndex);
        }
    }
    
    stats.updateStats(statFlag);
}

void VWayCache::printContents() {

    cout << "======================" << endl;

    for (uint32_t i = 0; i < NUM_TAG_SETS; i ++) {
        bool oneValid = false;
        for (uint32_t j = 0; j < TAG_SET_SIZE; j ++) {
            uint32_t index = i * TAG_SET_SIZE + j;
            auto valid = tagStore.isValid(index);
            if (!valid) {
                continue;
            }
            auto tag = tagStore.getTag(index);
            auto dirty = tagStore.isDirty(index);
            auto fptr = tagStore.getFptr(index);
            auto TEindex = i * TAG_SET_SIZE + j;


            auto dataValid = dataStore.isValid(fptr);
            auto dataRptr = dataStore.getRptr(fptr);
            auto dataCounterValue = dataStore.getCounterValue(fptr);

            printf("\t%d) %x %s %d", TEindex, tag, dirty ? "DRITY" : "CLEAN", fptr);
            printf(" --> %s %d [%d]\n", dataValid ? "VALID" : "NTVLD", dataRptr, dataCounterValue);
            fflush(stdout);
            oneValid = true;
        }
        if (oneValid) {
            cout << "    LRU ==> ";
            for (auto num: tagStore.getLruList(i)) {
                cout << num << " ";
            }
            cout << endl << endl;
        }
    }

    fflush(stdout);
}

std::vector<uint32_t> VWayCache::getStats() {
    return stats.getStats();
}






