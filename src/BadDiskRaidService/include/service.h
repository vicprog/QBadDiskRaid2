#ifndef BAD_DISK_RAID_SERVICE_H
#define BAD_DISK_RAID_SERVICE_H

#include "baddiskraid/raidengine.h"
#include "tcpserver.h"
#include <string>
#include <memory>
#include <atomic>

namespace baddiskraid {

/**
 * @brief Main service class that ties together FUSE and TCP
 * 
 * This is the daemon process that:
 * 1. Mounts a FUSE filesystem backed by the RAID engine
 * 2. Runs a TCP server for remote control
 * 3. Manages the RAID array lifecycle
 */
class Service {
public:
    Service();
    ~Service();

    /**
     * @brief Initialize the service
     * @param mountPoint FUSE mount point
     * @param tcpPort TCP server port
     * @param configPath Path to array config file
     * @return true on success
     */
    bool init(const std::string& mountPoint, uint16_t tcpPort,
              const std::string& configPath = "");

    /**
     * @brief Run the service (blocks until shutdown)
     */
    void run();

    /**
     * @brief Request service shutdown
     */
    void shutdown();

    /**
     * @brief Check if service is running
     */
    bool isRunning() const;

private:
    std::unique_ptr<RaidEngine> m_engine;
    std::unique_ptr<TcpServer> m_tcpServer;
    std::string m_mountPoint;
    std::string m_configPath;
    std::atomic<bool> m_running;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_SERVICE_H
