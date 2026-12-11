#include "service.h"
#include "fuseops.h"
#include <iostream>
#include <csignal>
#include <cstring>

#define FUSE_USE_VERSION 35
#include <fuse3/fuse.h>

namespace baddiskraid {

static Service* g_service = nullptr;

static void signalHandler(int sig) {
    if (g_service) {
        g_service->shutdown();
    }
}

Service::Service()
    : m_engine(std::make_unique<RaidEngine>())
    , m_running(false)
{
}

Service::~Service() {
    shutdown();
}

bool Service::init(const std::string& mountPoint, uint16_t tcpPort,
                   const std::string& configPath) {
    m_mountPoint = mountPoint;
    m_configPath = configPath;
    
    // Initialize RAID engine
    m_engine->createArray(RaidLevel::RAID1, "baddiskraid0");
    
    // Load config if specified
    if (!configPath.empty()) {
        m_engine->loadArray(configPath);
    }
    
    // Initialize FUSE operations
    FuseOps::init(m_engine.get());
    
    // Initialize TCP server
    m_tcpServer = std::make_unique<TcpServer>(m_engine.get(), tcpPort);
    
    return true;
}

void Service::run() {
    m_running = true;
    g_service = this;
    
    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    // Start TCP server
    if (!m_tcpServer->start()) {
        std::cerr << "Failed to start TCP server" << std::endl;
        return;
    }
    
    // Setup FUSE arguments
    const char* fuse_argv[] = {
        "BadDiskRaidService",
        "-f",           // foreground
        "-o", "allow_other",
        m_mountPoint.c_str(),
        nullptr
    };
    int fuse_argc = 4;
    
    // Get FUSE operations
    struct fuse_operations ops = FuseOps::getOperations();
    
    // Run FUSE (blocks until unmount)
    std::cout << "Mounting FUSE filesystem at " << m_mountPoint << std::endl;
    struct fuse_args fuseArgs = FUSE_ARGS_INIT(fuse_argc, const_cast<char**>(fuse_argv));
    struct fuse* fuse = fuse_new(&fuseArgs, &ops, sizeof(ops), nullptr);
    
    if (fuse == nullptr) {
        std::cerr << "Failed to create FUSE session" << std::endl;
        m_tcpServer->stop();
        return;
    }
    
    if (fuse_mount(fuse, m_mountPoint.c_str()) != 0) {
        std::cerr << "Failed to mount FUSE at " << m_mountPoint << std::endl;
        fuse_destroy(fuse);
        m_tcpServer->stop();
        return;
    }
    
    if (fuse_daemonize(0) != 0) {
        // Continue in foreground (we want -f behavior)
    }
    
    struct fuse_session* se = fuse_get_session(fuse);
    
    if (fuse_set_signal_handlers(se) != 0) {
        std::cerr << "Failed to set FUSE signal handlers" << std::endl;
    }
    
    // Main loop
    fuse_session_loop(se);
    
    // Cleanup
    fuse_unmount(fuse);
    fuse_destroy(fuse);
    
    m_tcpServer->stop();
    m_running = false;
    
    // Save config
    if (!m_configPath.empty()) {
        m_engine->saveArray(m_configPath);
    }
    
    std::cout << "BadDiskRaid service stopped" << std::endl;
}

void Service::shutdown() {
    m_running = false;
    if (m_tcpServer) {
        m_tcpServer->stop();
    }
}

bool Service::isRunning() const {
    return m_running;
}

} // namespace baddiskraid
