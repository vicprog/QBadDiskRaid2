#include <gtest/gtest.h>
#include "baddiskraid/badblockmap.h"

using namespace baddiskraid;

class BadBlockMapTest : public ::testing::Test {
protected:
    void SetUp() override {
        map = std::make_unique<BadBlockMap>("test_disk_0");
    }

    std::unique_ptr<BadBlockMap> map;
};

TEST_F(BadBlockMapTest, InitialState) {
    EXPECT_EQ(map->size(), 0u);
    EXPECT_EQ(map->totalBadSectors(), 0u);
    EXPECT_EQ(map->diskId(), "test_disk_0");
    EXPECT_TRUE(map->badBlocks().empty());
}

TEST_F(BadBlockMapTest, AddSingleBadBlock) {
    EXPECT_TRUE(map->addBadBlock(100, 1));
    EXPECT_EQ(map->size(), 1u);
    EXPECT_EQ(map->totalBadSectors(), 1u);
    EXPECT_TRUE(map->isBad(100));
    EXPECT_FALSE(map->isBad(99));
    EXPECT_FALSE(map->isBad(101));
}

TEST_F(BadBlockMapTest, AddMultipleBadBlocks) {
    EXPECT_TRUE(map->addBadBlock(100, 1));
    EXPECT_TRUE(map->addBadBlock(200, 1));
    EXPECT_TRUE(map->addBadBlock(300, 1));
    
    EXPECT_EQ(map->size(), 3u);
    EXPECT_EQ(map->totalBadSectors(), 3u);
    EXPECT_TRUE(map->isBad(100));
    EXPECT_TRUE(map->isBad(200));
    EXPECT_TRUE(map->isBad(300));
    EXPECT_FALSE(map->isBad(150));
}

TEST_F(BadBlockMapTest, AddConsecutiveBadBlock) {
    EXPECT_TRUE(map->addBadBlock(100, 10));
    EXPECT_EQ(map->size(), 1u);
    EXPECT_EQ(map->totalBadSectors(), 10u);
    
    // All sectors in range should be bad
    for (uint64_t i = 100; i < 110; ++i) {
        EXPECT_TRUE(map->isBad(i)) << "Sector " << i << " should be bad";
    }
    EXPECT_FALSE(map->isBad(99));
    EXPECT_FALSE(map->isBad(110));
}

TEST_F(BadBlockMapTest, DuplicateBlockReturnsFalse) {
    EXPECT_TRUE(map->addBadBlock(100, 1));
    EXPECT_FALSE(map->addBadBlock(100, 1)); // Duplicate
    EXPECT_EQ(map->size(), 1u);
}

TEST_F(BadBlockMapTest, OverlappingBlocksMerge) {
    EXPECT_TRUE(map->addBadBlock(100, 10));
    EXPECT_TRUE(map->addBadBlock(105, 10)); // Overlaps with first
    
    // Should merge into single block 100-114
    EXPECT_EQ(map->totalBadSectors(), 15u); // 100-114
    
    for (uint64_t i = 100; i < 115; ++i) {
        EXPECT_TRUE(map->isBad(i)) << "Sector " << i << " should be bad";
    }
    EXPECT_FALSE(map->isBad(115));
}

TEST_F(BadBlockMapTest, RemoveBadBlock) {
    map->addBadBlock(100, 5);
    EXPECT_EQ(map->totalBadSectors(), 5u);
    
    // Remove middle sector
    EXPECT_TRUE(map->removeBadBlock(102));
    
    EXPECT_TRUE(map->isBad(100));
    EXPECT_TRUE(map->isBad(101));
    EXPECT_FALSE(map->isBad(102)); // Removed
    EXPECT_TRUE(map->isBad(103));
    EXPECT_TRUE(map->isBad(104));
}

TEST_F(BadBlockMapTest, RemoveNonExistentBlock) {
    map->addBadBlock(100, 5);
    EXPECT_FALSE(map->removeBadBlock(200));
    EXPECT_EQ(map->totalBadSectors(), 5u);
}

TEST_F(BadBlockMapTest, NextGoodSector) {
    map->addBadBlock(100, 5);  // 100-104 are bad
    map->addBadBlock(200, 3);  // 200-202 are bad
    
    // From sector 100, next good is 105
    EXPECT_EQ(map->nextGoodSector(100, 1000), 105u);
    
    // From sector 102, next good is 105
    EXPECT_EQ(map->nextGoodSector(102, 1000), 105u);
    
    // From sector 105, it's already good
    EXPECT_EQ(map->nextGoodSector(105, 1000), 105u);
    
    // From sector 200, next good is 203
    EXPECT_EQ(map->nextGoodSector(200, 1000), 203u);
    
    // From sector 50, it's already good
    EXPECT_EQ(map->nextGoodSector(50, 1000), 50u);
}

TEST_F(BadBlockMapTest, NextGoodSectorNoGoodFound) {
    map->addBadBlock(0, 1000);
    
    // No good sector available
    EXPECT_EQ(map->nextGoodSector(0, 500), UINT64_MAX);
}

TEST_F(BadBlockMapTest, SerializeDeserialize) {
    map->addBadBlock(100, 5, 1000);
    map->addBadBlock(200, 3, 2000);
    map->addBadBlock(500, 10, 3000);
    
    std::vector<uint8_t> data = map->serialize();
    EXPECT_FALSE(data.empty());
    
    BadBlockMap map2;
    EXPECT_TRUE(map2.deserialize(data));
    
    EXPECT_EQ(map2.diskId(), "test_disk_0");
    EXPECT_EQ(map2.size(), 3u);
    EXPECT_EQ(map2.totalBadSectors(), 18u);
    EXPECT_TRUE(map2.isBad(100));
    EXPECT_TRUE(map2.isBad(200));
    EXPECT_TRUE(map2.isBad(500));
    EXPECT_FALSE(map2.isBad(150));
}

TEST_F(BadBlockMapTest, SaveLoadFile) {
    map->addBadBlock(100, 5);
    map->addBadBlock(200, 3);
    
    std::string path = "/tmp/test_badblockmap.bin";
    EXPECT_TRUE(map->saveToFile(path));
    
    BadBlockMap map2;
    EXPECT_TRUE(map2.loadFromFile(path));
    
    EXPECT_EQ(map2.diskId(), "test_disk_0");
    EXPECT_EQ(map2.size(), 2u);
    EXPECT_EQ(map2.totalBadSectors(), 8u);
    
    // Cleanup
    std::remove(path.c_str());
}

TEST_F(BadBlockMapTest, Clear) {
    map->addBadBlock(100, 5);
    map->addBadBlock(200, 3);
    EXPECT_EQ(map->size(), 2u);
    
    map->clear();
    EXPECT_EQ(map->size(), 0u);
    EXPECT_EQ(map->totalBadSectors(), 0u);
    EXPECT_FALSE(map->isBad(100));
}

TEST_F(BadBlockMapTest, SetDiskId) {
    map->setDiskId("new_disk_id");
    EXPECT_EQ(map->diskId(), "new_disk_id");
}
