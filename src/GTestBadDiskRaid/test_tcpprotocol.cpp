#include <gtest/gtest.h>
#include "baddiskraid/tcpprotocol.h"

using namespace baddiskraid;

class TcpProtocolTest : public ::testing::Test {
protected:
    void SetUp() override {
    }
};

TEST_F(TcpProtocolTest, CreateRequest) {
    TcpMessage msg = TcpMessage::createRequest(TcpCommand::CMD_PING);
    
    EXPECT_EQ(msg.header.magic, TcpHeader::MAGIC);
    EXPECT_EQ(msg.header.command, static_cast<uint32_t>(TcpCommand::CMD_PING));
    EXPECT_EQ(msg.header.payloadSize, 0u);
    EXPECT_TRUE(msg.payload.empty());
}

TEST_F(TcpProtocolTest, CreateRequestWithPayload) {
    std::vector<uint8_t> payload = {0x01, 0x02, 0x03, 0x04};
    TcpMessage msg = TcpMessage::createRequest(TcpCommand::CMD_ADD_DISK, payload);
    
    EXPECT_EQ(msg.header.magic, TcpHeader::MAGIC);
    EXPECT_EQ(msg.header.command, static_cast<uint32_t>(TcpCommand::CMD_ADD_DISK));
    EXPECT_EQ(msg.header.payloadSize, 4u);
    EXPECT_EQ(msg.payload.size(), 4u);
    EXPECT_EQ(msg.payload[0], 0x01);
}

TEST_F(TcpProtocolTest, CreateResponse) {
    TcpMessage msg = TcpMessage::createResponse(
        TcpCommand::CMD_STATUS, TcpStatus::OK);
    
    EXPECT_EQ(msg.header.magic, TcpHeader::MAGIC);
    EXPECT_EQ(msg.header.payloadSize, 0u);
}

TEST_F(TcpProtocolTest, SerializeDeserialize) {
    std::vector<uint8_t> payload = {0xAA, 0xBB, 0xCC};
    TcpMessage original = TcpMessage::createRequest(TcpCommand::CMD_ADD_DISK, payload);
    original.header.sequenceNum = 42;
    
    std::vector<uint8_t> data = original.serialize();
    EXPECT_EQ(data.size(), TcpHeader::SIZE + 3);
    
    TcpMessage deserialized;
    EXPECT_TRUE(TcpMessage::deserialize(data, deserialized));
    
    EXPECT_EQ(deserialized.header.magic, TcpHeader::MAGIC);
    EXPECT_EQ(deserialized.header.command, static_cast<uint32_t>(TcpCommand::CMD_ADD_DISK));
    EXPECT_EQ(deserialized.header.payloadSize, 3u);
    EXPECT_EQ(deserialized.header.sequenceNum, 42u);
    EXPECT_EQ(deserialized.payload.size(), 3u);
    EXPECT_EQ(deserialized.payload[0], 0xAA);
    EXPECT_EQ(deserialized.payload[1], 0xBB);
    EXPECT_EQ(deserialized.payload[2], 0xCC);
}

TEST_F(TcpProtocolTest, DeserializeInvalidMagic) {
    std::vector<uint8_t> data(TcpHeader::SIZE, 0);
    data[0] = 0xFF; // Wrong magic
    
    TcpMessage msg;
    EXPECT_FALSE(TcpMessage::deserialize(data, msg));
}

TEST_F(TcpProtocolTest, DeserializeTooShort) {
    std::vector<uint8_t> data(5); // Too short for header
    
    TcpMessage msg;
    EXPECT_FALSE(TcpMessage::deserialize(data, msg));
}

TEST_F(TcpProtocolTest, PayloadAsString) {
    TcpMessage msg = TcpMessage::createRequest(TcpCommand::CMD_ADD_DISK);
    msg.setPayloadFromString("/dev/sda");
    
    EXPECT_EQ(msg.payloadAsString(), "/dev/sda");
    EXPECT_EQ(msg.header.payloadSize, 8u);
}

TEST_F(TcpProtocolTest, SetPayloadFromString) {
    TcpMessage msg = TcpMessage::createRequest(TcpCommand::CMD_STATUS);
    msg.setPayloadFromString("test data");
    
    EXPECT_EQ(msg.payload.size(), 9u);
    EXPECT_EQ(msg.payloadAsString(), "test data");
}

TEST_F(TcpProtocolTest, SerializeEmptyPayload) {
    TcpMessage msg = TcpMessage::createRequest(TcpCommand::CMD_PING);
    std::vector<uint8_t> data = msg.serialize();
    
    EXPECT_EQ(data.size(), TcpHeader::SIZE);
    
    TcpMessage deserialized;
    EXPECT_TRUE(TcpMessage::deserialize(data, deserialized));
    EXPECT_TRUE(deserialized.payload.empty());
}

TEST_F(TcpProtocolTest, HeaderSize) {
    EXPECT_EQ(TcpHeader::SIZE, 16u);
    EXPECT_EQ(TcpHeader::MAGIC, 0x0BAD0A1Du);
}

TEST_F(TcpProtocolTest, TcpClientInitialState) {
    TcpClient client;
    EXPECT_FALSE(client.isConnected());
}

TEST_F(TcpProtocolTest, CommandValues) {
    EXPECT_EQ(static_cast<uint32_t>(TcpCommand::CMD_PING), 0x00F0u);
    EXPECT_EQ(static_cast<uint32_t>(TcpCommand::CMD_SHUTDOWN), 0x00FFu);
    EXPECT_EQ(static_cast<uint32_t>(TcpCommand::CMD_CREATE_ARRAY), 0x0001u);
    EXPECT_EQ(static_cast<uint32_t>(TcpCommand::CMD_ADD_DISK), 0x0010u);
}

TEST_F(TcpProtocolTest, StatusValues) {
    EXPECT_EQ(static_cast<uint32_t>(TcpStatus::OK), 0x0000u);
    EXPECT_EQ(static_cast<uint32_t>(TcpStatus::ERROR), 0x0001u);
    EXPECT_EQ(static_cast<uint32_t>(TcpStatus::NOT_FOUND), 0x0003u);
}
