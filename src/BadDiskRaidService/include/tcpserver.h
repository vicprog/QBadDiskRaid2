#ifndef BAD_DISK_RAID_TCP_SERVER_H
#define BAD_DISK_RAID_TCP_SERVER_H

#include "baddiskraid/tcpprotocol.h"
#include "baddiskraid/raidengine.h"
#include <thread>
#include <atomic>
#include <functional>
#include <vector>
#include <mutex>

namespace baddiskraid {

/**
 * @brief TCP server for handling control commands
 * 
 * Listens for incoming TCP connections from QBadDiskRaid GUI
 * and processes control commands (add disk, scan, status, etc.)
 */
class TcpServer {
public:
    using CommandHandler = std::function<TcpMessage(const TcpMessage&)>;

    explicit TcpServer(RaidEngine* engine, uint16_t port = 9527);
    ~TcpServer();

    /**
     * @brief Start listening for connections
     * @return true on success
     */
    bool start();

    /**
     * @brief Stop the server
     */
    void stop();

    /**
     * @brief Check if server is running
     */
    bool isRunning() const;

    /**
     * @brief Get the port the server is listening on
     */
    uint16_t port() const;

private:
    /**
     * @brief Accept loop thread
     */
    void acceptLoop();

    /**
     * @brief Handle a single client connection
     */
    void handleClient(int clientSocket);

    /**
     * @brief Process a command message
     */
    TcpMessage processCommand(const TcpMessage& request);

    /**
     * @brief Handle specific commands
     */
    TcpMessage handlePing(const TcpMessage& request);
    TcpMessage handleStatus(const TcpMessage& request);
    TcpMessage handleCreateArray(const TcpMessage& request);
    TcpMessage handleAddDisk(const TcpMessage& request);
    TcpMessage handleRemoveDisk(const TcpMessage& request);
    TcpMessage handleScanDisk(const TcpMessage& request);
    TcpMessage handleGetArrayInfo(const TcpMessage& request);
    TcpMessage handleGetAllDisks(const TcpMessage& request);
    TcpMessage handleGetDiskInfo(const TcpMessage& request);
    TcpMessage handleShutdown(const TcpMessage& request);

    RaidEngine* m_engine;
    uint16_t m_port;
    int m_serverSocket;
    std::atomic<bool> m_running;
    std::thread m_acceptThread;
    std::vector<std::thread> m_clientThreads;
    std::mutex m_clientsMutex;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_TCP_SERVER_H
