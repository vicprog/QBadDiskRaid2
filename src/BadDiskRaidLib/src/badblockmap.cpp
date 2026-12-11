#include "baddiskraid/badblockmap.h"
#include <algorithm>
#include <cstring>
#include <chrono>

namespace baddiskraid {

BadBlockMap::BadBlockMap() = default;

BadBlockMap::BadBlockMap(const std::string& diskId)
    : m_diskId(diskId)
{
}

BadBlockMap::~BadBlockMap() = default;

bool BadBlockMap::addBadBlock(uint64_t sector, uint32_t count, uint64_t timestamp) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (timestamp == 0) {
        timestamp = static_cast<uint64_t>(
            std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()));
    }

    BadBlock block{sector, count, timestamp};
    
    // Check if already exists
    auto it = m_badBlocks.find(block);
    if (it != m_badBlocks.end()) {
        return false; // Already in map
    }

    // Check for overlapping ranges
    for (const auto& existing : m_badBlocks) {
        uint64_t existingEnd = existing.sector + existing.count;
        uint64_t newEnd = sector + count;
        
        if (sector < existingEnd && newEnd > existing.sector) {
            // Overlapping - merge
            BadBlock merged;
            merged.sector = std::min(sector, existing.sector);
            merged.count = static_cast<uint32_t>(
                std::max(newEnd, existingEnd) - merged.sector);
            merged.timestamp = timestamp;
            
            m_badBlocks.erase(existing);
            m_badBlocks.insert(merged);
            return true;
        }
    }

    m_badBlocks.insert(block);
    return true;
}

bool BadBlockMap::removeBadBlock(uint64_t sector) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_badBlocks.begin();
    while (it != m_badBlocks.end()) {
        if (sector >= it->sector && sector < it->sector + it->count) {
            // Found the bad block containing this sector
            BadBlock block = *it;
            m_badBlocks.erase(it);
            
            // If the block was larger than 1 sector, split it
            if (block.count > 1) {
                // Add sectors before
                if (sector > block.sector) {
                    BadBlock before;
                    before.sector = block.sector;
                    before.count = static_cast<uint32_t>(sector - block.sector);
                    before.timestamp = block.timestamp;
                    m_badBlocks.insert(before);
                }
                // Add sectors after
                uint64_t afterSector = sector + 1;
                uint64_t blockEnd = block.sector + block.count;
                if (afterSector < blockEnd) {
                    BadBlock after;
                    after.sector = afterSector;
                    after.count = static_cast<uint32_t>(blockEnd - afterSector);
                    after.timestamp = block.timestamp;
                    m_badBlocks.insert(after);
                }
            }
            return true;
        }
        ++it;
    }
    return false;
}

bool BadBlockMap::isBad(uint64_t sector) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    for (const auto& block : m_badBlocks) {
        if (sector >= block.sector && sector < block.sector + block.count) {
            return true;
        }
        if (block.sector > sector) {
            break; // Past our sector (set is ordered)
        }
    }
    return false;
}

uint64_t BadBlockMap::nextGoodSector(uint64_t sector, uint64_t totalSectors) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    while (sector < totalSectors) {
        bool foundBad = false;
        for (const auto& block : m_badBlocks) {
            if (sector >= block.sector && sector < block.sector + block.count) {
                sector = block.sector + block.count;
                foundBad = true;
                break;
            }
            if (block.sector > sector) {
                break;
            }
        }
        if (!foundBad) {
            return sector;
        }
    }
    return UINT64_MAX; // No good sector found
}

const std::set<BadBlock>& BadBlockMap::badBlocks() const {
    return m_badBlocks;
}

uint64_t BadBlockMap::totalBadSectors() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint64_t total = 0;
    for (const auto& block : m_badBlocks) {
        total += block.count;
    }
    return total;
}

const std::string& BadBlockMap::diskId() const {
    return m_diskId;
}

void BadBlockMap::setDiskId(const std::string& diskId) {
    m_diskId = diskId;
}

bool BadBlockMap::saveToFile(const std::string& path) const {
    std::vector<uint8_t> data = serialize();
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return file.good();
}

bool BadBlockMap::loadFromFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;
    
    auto size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<uint8_t> data(size);
    if (!file.read(reinterpret_cast<char*>(data.data()), size)) {
        return false;
    }
    
    return deserialize(data);
}

std::vector<uint8_t> BadBlockMap::serialize() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<uint8_t> data;
    
    // Write disk ID length + string
    uint32_t idLen = static_cast<uint32_t>(m_diskId.size());
    data.resize(4);
    std::memcpy(data.data(), &idLen, 4);
    data.insert(data.end(), m_diskId.begin(), m_diskId.end());
    
    // Write number of bad blocks
    uint32_t count = static_cast<uint32_t>(m_badBlocks.size());
    size_t offset = data.size();
    data.resize(offset + 4);
    std::memcpy(data.data() + offset, &count, 4);
    
    // Write each bad block
    for (const auto& block : m_badBlocks) {
        offset = data.size();
        data.resize(offset + sizeof(uint64_t) + sizeof(uint32_t) + sizeof(uint64_t));
        std::memcpy(data.data() + offset, &block.sector, sizeof(uint64_t));
        offset += sizeof(uint64_t);
        std::memcpy(data.data() + offset, &block.count, sizeof(uint32_t));
        offset += sizeof(uint32_t);
        std::memcpy(data.data() + offset, &block.timestamp, sizeof(uint64_t));
    }
    
    return data;
}

bool BadBlockMap::deserialize(const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_badBlocks.clear();
    
    if (data.size() < 4) return false;
    
    size_t offset = 0;
    
    // Read disk ID
    uint32_t idLen;
    std::memcpy(&idLen, data.data() + offset, 4);
    offset += 4;
    
    if (offset + idLen > data.size()) return false;
    m_diskId = std::string(data.begin() + offset, data.begin() + offset + idLen);
    offset += idLen;
    
    // Read count
    if (offset + 4 > data.size()) return false;
    uint32_t count;
    std::memcpy(&count, data.data() + offset, 4);
    offset += 4;
    
    // Read bad blocks
    size_t entrySize = sizeof(uint64_t) + sizeof(uint32_t) + sizeof(uint64_t);
    for (uint32_t i = 0; i < count; ++i) {
        if (offset + entrySize > data.size()) return false;
        
        BadBlock block;
        std::memcpy(&block.sector, data.data() + offset, sizeof(uint64_t));
        offset += sizeof(uint64_t);
        std::memcpy(&block.count, data.data() + offset, sizeof(uint32_t));
        offset += sizeof(uint32_t);
        std::memcpy(&block.timestamp, data.data() + offset, sizeof(uint64_t));
        offset += sizeof(uint64_t);
        
        m_badBlocks.insert(block);
    }
    
    return true;
}

void BadBlockMap::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_badBlocks.clear();
}

size_t BadBlockMap::size() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_badBlocks.size();
}

} // namespace baddiskraid
