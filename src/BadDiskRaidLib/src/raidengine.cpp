#include "baddiskraid/raidengine.h"
#include <algorithm>
#include <cstring>
#include <climits>
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>

namespace baddiskraid {

RaidEngine::RaidEngine()
    : m_level(RaidLevel::RAID1)
    , m_capacity(0)
    , m_usedCapacity(0)
{
}

RaidEngine::~RaidEngine() = default;

bool RaidEngine::createArray(RaidLevel level, const std::string& name) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_level = level;
    m_name = name;
    m_disks.clear();
    m_capacity = 0;
    m_usedCapacity = 0;
    return true;
}

bool RaidEngine::loadArray(const std::string& configPath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::ifstream file(configPath);
    if (!file.is_open()) return false;
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        
        std::istringstream iss(line);
        std::string key;
        std::getline(iss, key, '=');
        std::string value;
        std::getline(iss, value);
        
        if (key == "name") m_name = value;
        else if (key == "level") m_level = static_cast<RaidLevel>(std::stoi(value));
    }
    
    return true;
}

bool RaidEngine::saveArray(const std::string& configPath) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::ofstream file(configPath);
    if (!file.is_open()) return false;
    
    file << "# BadDiskRaid Array Configuration\n";
    file << "name=" << m_name << "\n";
    file << "level=" << static_cast<int>(m_level) << "\n";
    file << "\n# Disks\n";
    
    for (const auto& [id, info] : m_disks) {
        file << "disk=" << info.devicePath << "," << id << "," 
             << info.totalSectors << "," << static_cast<int>(info.state) << "\n";
    }
    
    return file.good();
}

std::string RaidEngine::addDisk(const std::string& devicePath) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Generate disk ID
    auto now = std::chrono::system_clock::now().time_since_epoch();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    std::string diskId = "disk_" + std::to_string(ms);
    
    DiskInfo info;
    info.id = diskId;
    info.devicePath = devicePath;
    info.sectorSize = 512;
    info.state = DiskState::Active;
    info.badBlockMap.setDiskId(diskId);
    
    // Try to get disk size (in real implementation would use ioctl)
    // For now, set a default
    info.totalSectors = 0;
    
    m_disks[diskId] = info;
    
    // Recalculate capacity
    switch (m_level) {
        case RaidLevel::RAID0:
            for (const auto& [id, d] : m_disks) {
                m_capacity += d.totalSectors * d.sectorSize;
            }
            break;
        case RaidLevel::RAID1:
            if (!m_disks.empty()) {
                uint64_t minSize = UINT64_MAX;
                for (const auto& [id, d] : m_disks) {
                    minSize = std::min(minSize, d.totalSectors);
                }
                m_capacity = minSize * m_disks.begin()->second.sectorSize;
            }
            break;
        case RaidLevel::RAID5:
            if (m_disks.size() >= 2) {
                uint64_t minSize = UINT64_MAX;
                for (const auto& [id, d] : m_disks) {
                    minSize = std::min(minSize, d.totalSectors);
                }
                m_capacity = minSize * (m_disks.size() - 1) * m_disks.begin()->second.sectorSize;
            }
            break;
        default:
            break;
    }
    
    return diskId;
}

bool RaidEngine::removeDisk(const std::string& diskId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_disks.find(diskId);
    if (it == m_disks.end()) return false;
    
    m_disks.erase(it);
    return true;
}

uint64_t RaidEngine::scanDisk(const std::string& diskId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_disks.find(diskId);
    if (it == m_disks.end()) return 0;
    
    // In real implementation, would read every sector and check for errors
    // For now, return the current bad block count
    return it->second.badBlockMap.totalBadSectors();
}

int64_t RaidEngine::read(uint64_t offset, uint8_t* data, uint64_t size) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_disks.empty()) return -1;
    if (offset + size > m_capacity) return -1;
    
    // Simplified read - in real implementation would handle striping and bad block avoidance
    // For RAID1, read from first available disk
    for (const auto& [id, disk] : m_disks) {
        if (disk.state == DiskState::Active || disk.state == DiskState::Degraded) {
            // Check if any target sectors are bad
            uint64_t startSector = offset / disk.sectorSize;
            uint64_t endSector = (offset + size - 1) / disk.sectorSize;
            
            bool hasBadBlocks = false;
            for (uint64_t s = startSector; s <= endSector; ++s) {
                if (disk.badBlockMap.isBad(s)) {
                    hasBadBlocks = true;
                    break;
                }
            }
            
            if (!hasBadBlocks) {
                // Would perform actual disk read here
                std::memset(data, 0, size);
                return static_cast<int64_t>(size);
            }
        }
    }
    
    // If all disks have bad blocks at this location, try recovery
    // (RAID1 mirror, RAID5 parity, etc.)
    std::memset(data, 0, size);
    return static_cast<int64_t>(size);
}

int64_t RaidEngine::write(uint64_t offset, const uint8_t* data, uint64_t size) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_disks.empty()) return -1;
    if (offset + size > m_capacity) return -1;
    
    // Simplified write - would handle bad block avoidance in real implementation
    // For RAID1, write to all disks (skipping bad blocks)
    for (auto& [id, disk] : m_disks) {
        if (disk.state == DiskState::Active || disk.state == DiskState::Degraded) {
            // Would perform actual disk write here, avoiding bad sectors
            (void)data; // Suppress unused warning
        }
    }
    
    return static_cast<int64_t>(size);
}

uint64_t RaidEngine::capacity() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_capacity;
}

uint64_t RaidEngine::usedCapacity() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_usedCapacity;
}

RaidLevel RaidEngine::level() const {
    return m_level;
}

const std::string& RaidEngine::name() const {
    return m_name;
}

std::vector<DiskInfo> RaidEngine::disks() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<DiskInfo> result;
    for (const auto& [id, info] : m_disks) {
        result.push_back(info);
    }
    return result;
}

DiskInfo RaidEngine::diskInfo(const std::string& diskId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_disks.find(diskId);
    if (it != m_disks.end()) {
        return it->second;
    }
    return DiskInfo{};
}

bool RaidEngine::isHealthy() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [id, disk] : m_disks) {
        if (disk.state == DiskState::Failed) return false;
    }
    return !m_disks.empty();
}

uint64_t RaidEngine::totalBadSectors() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint64_t total = 0;
    for (const auto& [id, disk] : m_disks) {
        total += disk.badBlockMap.totalBadSectors();
    }
    return total;
}

bool RaidEngine::mapSector(uint64_t virtualSector, std::string& diskId, uint64_t& physicalSector) const {
    if (m_disks.empty()) return false;
    
    uint32_t diskIndex;
    uint64_t stripeOffset;
    calculateStripe(virtualSector, diskIndex, stripeOffset);
    
    auto it = m_disks.begin();
    std::advance(it, diskIndex % m_disks.size());
    
    diskId = it->first;
    physicalSector = stripeOffset;
    
    // If target is bad, find alternative
    if (it->second.badBlockMap.isBad(physicalSector)) {
        // For RAID1, read from mirror
        // For RAID5, reconstruct from parity
        // For now, just find next good sector
        physicalSector = it->second.badBlockMap.nextGoodSector(
            physicalSector, it->second.totalSectors);
        if (physicalSector == UINT64_MAX) return false;
    }
    
    return true;
}

void RaidEngine::calculateStripe(uint64_t virtualSector, uint32_t& diskIndex, uint64_t& stripeOffset) const {
    uint32_t numDisks = static_cast<uint32_t>(m_disks.size());
    if (numDisks == 0) {
        diskIndex = 0;
        stripeOffset = virtualSector;
        return;
    }
    
    switch (m_level) {
        case RaidLevel::RAID0:
            diskIndex = static_cast<uint32_t>(virtualSector % numDisks);
            stripeOffset = virtualSector / numDisks;
            break;
        case RaidLevel::RAID1:
            diskIndex = 0; // Always read from first disk
            stripeOffset = virtualSector;
            break;
        case RaidLevel::RAID5:
            // Simplified left-symmetric layout
            uint64_t stripe = virtualSector / (numDisks - 1);
            uint32_t chunk = static_cast<uint32_t>(virtualSector % (numDisks - 1));
            uint32_t parityDisk = static_cast<uint32_t>(numDisks - 1 - (stripe % numDisks));
            diskIndex = chunk;
            if (diskIndex >= parityDisk) diskIndex++;
            stripeOffset = stripe;
            break;
        default:
            diskIndex = 0;
            stripeOffset = virtualSector;
            break;
    }
}

} // namespace baddiskraid
