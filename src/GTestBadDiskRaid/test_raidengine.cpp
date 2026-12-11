#include <gtest/gtest.h>
#include "baddiskraid/raidengine.h"

using namespace baddiskraid;

class RaidEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        engine = std::make_unique<RaidEngine>();
    }

    std::unique_ptr<RaidEngine> engine;
};

TEST_F(RaidEngineTest, CreateArray) {
    EXPECT_TRUE(engine->createArray(RaidLevel::RAID1, "test_array"));
    EXPECT_EQ(engine->name(), "test_array");
    EXPECT_EQ(engine->level(), RaidLevel::RAID1);
    EXPECT_EQ(engine->capacity(), 0u); // No disks yet
}

TEST_F(RaidEngineTest, CreateArrayRAID0) {
    EXPECT_TRUE(engine->createArray(RaidLevel::RAID0, "stripe_array"));
    EXPECT_EQ(engine->level(), RaidLevel::RAID0);
}

TEST_F(RaidEngineTest, CreateArrayRAID5) {
    EXPECT_TRUE(engine->createArray(RaidLevel::RAID5, "parity_array"));
    EXPECT_EQ(engine->level(), RaidLevel::RAID5);
}

TEST_F(RaidEngineTest, AddDisk) {
    engine->createArray(RaidLevel::RAID1, "test");
    std::string diskId = engine->addDisk("/dev/sda");
    EXPECT_FALSE(diskId.empty());
    EXPECT_EQ(engine->disks().size(), 1u);
}

TEST_F(RaidEngineTest, AddMultipleDisks) {
    engine->createArray(RaidLevel::RAID1, "test");
    std::string disk1 = engine->addDisk("/dev/sda");
    std::string disk2 = engine->addDisk("/dev/sdb");
    
    EXPECT_FALSE(disk1.empty());
    EXPECT_FALSE(disk2.empty());
    EXPECT_NE(disk1, disk2);
    EXPECT_EQ(engine->disks().size(), 2u);
}

TEST_F(RaidEngineTest, RemoveDisk) {
    engine->createArray(RaidLevel::RAID1, "test");
    std::string diskId = engine->addDisk("/dev/sda");
    
    EXPECT_TRUE(engine->removeDisk(diskId));
    EXPECT_EQ(engine->disks().size(), 0u);
}

TEST_F(RaidEngineTest, RemoveNonExistentDisk) {
    engine->createArray(RaidLevel::RAID1, "test");
    EXPECT_FALSE(engine->removeDisk("nonexistent"));
}

TEST_F(RaidEngineTest, GetDiskInfo) {
    engine->createArray(RaidLevel::RAID1, "test");
    std::string diskId = engine->addDisk("/dev/sda");
    
    DiskInfo info = engine->diskInfo(diskId);
    EXPECT_EQ(info.id, diskId);
    EXPECT_EQ(info.devicePath, "/dev/sda");
    EXPECT_EQ(info.state, DiskState::Active);
}

TEST_F(RaidEngineTest, GetDiskInfoNonExistent) {
    engine->createArray(RaidLevel::RAID1, "test");
    DiskInfo info = engine->diskInfo("nonexistent");
    EXPECT_TRUE(info.id.empty());
}

TEST_F(RaidEngineTest, IsHealthyNoDisks) {
    engine->createArray(RaidLevel::RAID1, "test");
    EXPECT_FALSE(engine->isHealthy()); // No disks = not healthy
}

TEST_F(RaidEngineTest, IsHealthyWithDisks) {
    engine->createArray(RaidLevel::RAID1, "test");
    engine->addDisk("/dev/sda");
    engine->addDisk("/dev/sdb");
    EXPECT_TRUE(engine->isHealthy());
}

TEST_F(RaidEngineTest, TotalBadSectorsEmpty) {
    engine->createArray(RaidLevel::RAID1, "test");
    EXPECT_EQ(engine->totalBadSectors(), 0u);
}

TEST_F(RaidEngineTest, ReadWriteNoDisks) {
    engine->createArray(RaidLevel::RAID1, "test");
    uint8_t buffer[512];
    EXPECT_EQ(engine->read(0, buffer, 512), -1);
    EXPECT_EQ(engine->write(0, buffer, 512), -1);
}

TEST_F(RaidEngineTest, SaveLoadConfig) {
    engine->createArray(RaidLevel::RAID5, "test_config");
    engine->addDisk("/dev/sda");
    engine->addDisk("/dev/sdb");
    engine->addDisk("/dev/sdc");
    
    std::string configPath = "/tmp/test_raid_config.conf";
    EXPECT_TRUE(engine->saveArray(configPath));
    
    RaidEngine engine2;
    EXPECT_TRUE(engine2.loadArray(configPath));
    EXPECT_EQ(engine2.name(), "test_config");
    EXPECT_EQ(engine2.level(), RaidLevel::RAID5);
    
    // Cleanup
    std::remove(configPath.c_str());
}

TEST_F(RaidEngineTest, ScanDiskNoBadBlocks) {
    engine->createArray(RaidLevel::RAID1, "test");
    std::string diskId = engine->addDisk("/dev/sda");
    
    uint64_t badCount = engine->scanDisk(diskId);
    EXPECT_EQ(badCount, 0u);
}

TEST_F(RaidEngineTest, ScanNonExistentDisk) {
    engine->createArray(RaidLevel::RAID1, "test");
    uint64_t badCount = engine->scanDisk("nonexistent");
    EXPECT_EQ(badCount, 0u);
}
