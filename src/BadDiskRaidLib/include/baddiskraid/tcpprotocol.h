#ifndef BAD_DISK_RAID_TCP_PROTOCOL_H
#define BAD_DISK_RAID_TCP_PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <map>

namespace baddiskraid {

/**
 * @brief TCP command types for service control
 */
enum class TcpCommand : uint32_t {
    // Array management
    CMD_CREATE_ARRAY      = 0x0001,
    CMD_LOAD_ARRAY        = 0x0002,
    CMD_SAVE_ARRAY        = 0x0003,
    CMD_GET_ARRAY_INFO    = 0x0004,
    CMD_DESTROY_ARRAY     = 0x0005,

    // Disk management
    CMD_ADD_DISK          = 0x0010,
    CMD_REMOVE_DISK       = 0x0011,
    CMD_SCAN_DISK         = 0x0012,
    CMD_GET_DISK_INFO     = 0x0013,
    CMD_GET_ALL_DISKS     = 0x0014,

    // Bad block management
    CMD_GET_BAD_BLOCKS    = 0x0020,
    CMD_ADD_BAD_BLOCK     = 0x0021,
    CMD_REMOVE_BAD_BLOCK  = 0x0022,
    CMD_GET_BAD_BLOCK_MAP = 0x0023,

    // Status
    CMD_PING              = 0x00F0,
    CMD_STATUS            = 0x00F1,
    CMD_SHUTDOWN          = 0x00FF
};

/**
 * @brief TCP response status codes
 */
enum class TcpStatus : uint32_t {
    OK              = 0x0000,
    ERROR           = 0x0001,
    INVALID_CMD     = 0x0002,
    NOT_FOUND       = 0x0003,
    ALREADY_EXISTS  = 0x0004,
    ARRAY_NOT_READY = 0x0005,
    DISK_FAILED     = 0x0006
};

/**
 * @brief TCP message header
 */
struct TcpHeader {
    uint32_t magic;         ///< Magic number (0xBADRA1D)
    uint32_t command;       ///< TcpCommand value
    uint32_t payloadSize;   ///< Size of payload following header
    uint32_t sequenceNum;   ///< Sequence number for request/response matching

    static constexpr uint32_t MAGIC = 0x0BAD0A1D;
    static constexpr size_t SIZE = 16;
};

/**
 * @brief TCP message (header + payload)
 */
struct TcpMessage {
    TcpHeader header;
    std::vector<uint8_t> payload;

    /**
     * @brief Create a request message
     */
    static TcpMessage createRequest(TcpCommand cmd, const std::vector<uint8_t>& payload = {});

    /**
     * @brief Create a response message
     */
    static TcpMessage createResponse(TcpCommand cmd, TcpStatus status,
                                      const std::vector<uint8_t>& payload = {});

    /**
     * @brief Serialize to bytes for sending
     */
    std::vector<uint8_t> serialize() const;

    /**
     * @brief Deserialize from received bytes
     */
    static bool deserialize(const std::vector<uint8_t>& data, TcpMessage& msg);

    /**
     * @brief Get payload as string
     */
    std::string payloadAsString() const;

    /**
     * @brief Set payload from string
     */
    void setPayloadFromString(const std::string& str);
};

/**
 * @brief TCP client for communicating with the service
 */
class TcpClient {
public:
    TcpClient();
    ~TcpClient();

    /**
     * @brief Connect to the service
     * @param host Hostname or IP
     * @param port Port number
     * @return true on success
     */
    bool connect(const std::string& host, uint16_t port);

    /**
     * @brief Disconnect from the service
     */
    void disconnect();

    /**
     * @brief Check if connected
     */
    bool isConnected() const;

    /**
     * @brief Send a command and wait for response
     * @param cmd Command to send
     * @param payload Optional payload
     * @return Response message
     */
    TcpMessage sendCommand(TcpCommand cmd, const std::vector<uint8_t>& payload = {});

    /**
     * @brief Send raw message
     */
    bool sendMessage(const TcpMessage& msg);

    /**
     * @brief Receive a message
     */
    bool receiveMessage(TcpMessage& msg);

private:
    int m_socket;
    uint32_t m_sequenceNum;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_TCP_PROTOCOL_H
