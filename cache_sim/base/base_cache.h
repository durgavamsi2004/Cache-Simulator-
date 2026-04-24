#pragma once

#include <bits/stdc++.h>
using namespace std;

// BaseCache is an abstract class that defines the interface for a cache.
// It provides a pure virtual function for accessing the cache and a function for getting statistics.
class BaseCache {
public:
    virtual ~BaseCache() = default;
    virtual void access(uint32_t blockAddress, bool isWrite) = 0;
    virtual std::vector<uint32_t> getStats() = 0;
};
