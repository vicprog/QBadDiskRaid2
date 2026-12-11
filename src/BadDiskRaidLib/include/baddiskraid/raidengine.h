#ifndef BAD_DISK_RAID_RAID_ENGINE_H
#define BAD_DISK_RAID_RAID_ENGINE_H

#include "badblockmap.h"
#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <mutex>

namespace baddiskraid {

/**
 * @brief RAID level enumeration
 */
enum class RaidLevel {
    RAID0,  ///< Striping (no redundancy, bad blocks = data loss)
    RAID1,  ///< Mirroring (bad blocks recovered from mirror)
    RAID5,  ///< Striping with parity (bad blocks recovered from parity)
    RAID10  ///< Mirror of stripes
};

/**
 * @brief Disk state in the array
 */
enum class DiskState {
    Active,     ///< Disk is healthy and active
    Degraded,   ///< Disk has bad blocks but still in use
    Failed,     ///< Disk has too many bad blocks, removed from array
    Rebuilding  ///< Disk is being rebuilt
};

/**
 * @brief Information about a disk in the array
 */
struct DiskInfo {
    std::string id;           ///< Unique disk identifier
    std::string devicePath;   ///< /dev/sdX path
    uint64_t totalSectors;    ///< Total sectors on disk
    uint64_t sectorSize;      ///< Sector size in bytes
    DiskState state;          ///< Current state
    BadBlockMap badBlockMap;  ///< Map of bad blocks
};

/**
 * @brief Core RAID engine that manages the array and handles bad blocks
 * 
 * This is the heart of BadDiskRaid. It manages multiple disks,
 * tracks bad blocks, and performs I/O operations while avoiding
 * bad sectors.
 */
class RaidEngine {
public:
    RaidEngine();
    ~RaidEngine();

    /**
     * @brief Initialize a new RAID array
     * @param level RAID level
     * @param name Array name
     * @return true on success
     */
    bool createArray(RaidLevel level, const std::string& name);

    /**
     * @brief Load existing array configuration
     * @param configPath Path to configuration file
     * @return true on success
     */
    bool loadArray(const std::string& configPath);

    /**
     * @brief Save array configuration
     * @param configPath Path to save configuration
     * @return true on success
     */
    bool saveArray(const std::string& configPath) const;

    /**
     * @brief Add a disk to the array
     * @param devicePath Path to block device (e.g., /dev/sda)
     * @return Disk ID on success, empty string on failure
     */
    std::string addDisk(const std::string& devicePath);

    /**
     * @brief Remove a disk from the array
     * @param diskId Disk identifier
     * @return true on success
     */
    bool removeDisk(const std::string& diskId);

    /**
     * @brief Scan a disk for bad blocks
     * @param diskId Disk identifier
     * @return Number of bad blocks found
     */
    uint64_t scanDisk(const std::string& diskId);

    /**
     * @brief Read data from the array
     * @param offset Byte offset in virtual array
     * @param data Buffer to read into
     * @param size Number of bytes to read
     * @return Number of bytes read, or -1 on error
     */
    int64_t read(uint64_t offset, uint8_t* data, uint64_t size);

    /**
     * @brief Write data to the array
     * @param offset Byte offset in virtual array
     * @param data Buffer to write from
     * @param size Number of bytes to write
     * @return Number of bytes written, or -1 on error
     */
    int64_t write(uint64_t offset, const uint8_t* data, uint64_t size);

    /**
     * @brief Get array capacity in bytes
     */
    uint64_t capacity() const;

    /**
     * @brief Get used capacity in bytes
     */
    uint64_t usedCapacity() const;

    /**
     * @brief Get RAID level
     */
    RaidLevel level() const;

    /**
     * @brief Get array name
     */
    const std::string& name() const;

    /**
     * @brief Get information about all disks
     */
    std::vector<DiskInfo> disks() const;

    /**
     * @brief Get information about a specific disk
     */
    DiskInfo diskInfo(const std::string& diskId) const;

    /**
     * @brief Check if array is healthy
     */
    bool isHealthy() const;

    /**
     * @brief Get total bad sectors across all disks
     */
    uint64_t totalBadSectors() const;

private:
    /**
     * @brief Map virtual sector to physical disk+sector, avoiding bad blocks
     */
    bool mapSector(uint64_t virtualSector, std::string& diskId, uint64_t& physicalSector) const;

    /**
     * @brief Calculate stripe layout
     */
    void calculateStripe(uint64_t virtualSector, uint32_t& diskIndex, uint64_t& stripeOffset) const;

    std::string m_name;
    RaidLevel m_level;
    std::map<std::string, DiskInfo> m_disks;
    mutable std::mutex m_mutex;
    uint64_t m_capacity;
    uint64_t m_usedCapacity;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_RAID_ENGINE_H
