#ifndef BAD_DISK_RAID_BAD_BLOCK_MAP_H
#define BAD_DISK_RAID_BAD_BLOCK_MAP_H

#include <cstdint>
#include <vector>
#include <set>
#include <string>
#include <mutex>
#include <fstream>
#include <cstddef>

namespace baddiskraid {

/**
 * @brief Represents a single bad block entry
 */
struct BadBlock {
    uint64_t sector;        ///< Sector number on disk
    uint32_t count;         ///< Number of consecutive bad sectors
    uint64_t timestamp;     ///< When it was detected (unix timestamp)

    bool operator<(const BadBlock& other) const {
        return sector < other.sector;
    }

    bool operator==(const BadBlock& other) const {
        return sector == other.sector && count == other.count;
    }
};

/**
 * @brief Manages the map of bad blocks for a single disk
 * 
 * Stores and manages bad block information for a disk in the RAID array.
 * Supports serialization/deserialization, lookup, and range queries.
 */
class BadBlockMap {
public:
    BadBlockMap();
    explicit BadBlockMap(const std::string& diskId);
    ~BadBlockMap();

    /**
     * @brief Add a bad block to the map
     * @param sector Starting sector number
     * @param count Number of consecutive bad sectors
     * @param timestamp Detection timestamp
     * @return true if block was added (not duplicate)
     */
    bool addBadBlock(uint64_t sector, uint32_t count = 1, uint64_t timestamp = 0);

    /**
     * @brief Remove a bad block from the map (e.g., after reallocation)
     * @param sector Sector number
     * @return true if block was found and removed
     */
    bool removeBadBlock(uint64_t sector);

    /**
     * @brief Check if a sector is bad
     * @param sector Sector number to check
     * @return true if the sector is in the bad block map
     */
    bool isBad(uint64_t sector) const;

    /**
     * @brief Find the next good sector at or after the given position
     * @param sector Starting sector to search from
     * @param totalSectors Total number of sectors on disk
     * @return Next good sector number, or UINT64_MAX if none found
     */
    uint64_t nextGoodSector(uint64_t sector, uint64_t totalSectors) const;

    /**
     * @brief Get all bad blocks
     * @return Set of all bad blocks
     */
    const std::set<BadBlock>& badBlocks() const;

    /**
     * @brief Get total count of bad sectors
     * @return Sum of all bad sector counts
     */
    uint64_t totalBadSectors() const;

    /**
     * @brief Get the disk ID this map belongs to
     */
    const std::string& diskId() const;

    /**
     * @brief Set the disk ID
     */
    void setDiskId(const std::string& diskId);

    /**
     * @brief Save map to file
     * @param path File path to save to
     * @return true on success
     */
    bool saveToFile(const std::string& path) const;

    /**
     * @brief Load map from file
     * @param path File path to load from
     * @return true on success
     */
    bool loadFromFile(const std::string& path);

    /**
     * @brief Serialize map to binary data
     * @return Serialized data
     */
    std::vector<uint8_t> serialize() const;

    /**
     * @brief Deserialize map from binary data
     * @param data Binary data
     * @return true on success
     */
    bool deserialize(const std::vector<uint8_t>& data);

    /**
     * @brief Clear all bad blocks
     */
    void clear();

    /**
     * @brief Get number of bad block entries
     */
    size_t size() const;

private:
    std::string m_diskId;
    std::set<BadBlock> m_badBlocks;
    mutable std::mutex m_mutex;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_BAD_BLOCK_MAP_H
