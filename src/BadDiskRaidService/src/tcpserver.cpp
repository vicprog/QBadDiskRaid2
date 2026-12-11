#include "tcpserver.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <sstream>

namespace baddiskraid {

TcpServer::TcpServer(RaidEngine* engine, uint16_t port)
    : m_engine(engine)
    , m_port(port)
    , m_serverSocket(-1)
    , m_running(false)
{
}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    m_serverSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (m_serverSocket < 0) {
        std::cerr << "Failed to create server socket" << std::endl;
        return false;
    }
    
    // Allow socket reuse
    int opt = 1;
    setsockopt(m_serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(m_port);
    
    if (::bind(m_serverSocket, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Failed to bind server socket to port " << m_port << std::endl;
        ::close(m_serverSocket);
        m_serverSocket = -1;
        return false;
    }
    
    if (::listen(m_serverSocket, 5) < 0) {
        std::cerr << "Failed to listen on server socket" << std::endl;
        ::close(m_serverSocket);
        m_serverSocket = -1;
        return false;
    }
    
    m_running = true;
    m_acceptThread = std::thread(&TcpServer::acceptLoop, this);
    
    std::cout << "TCP server listening on port " << m_port << std::endl;
    return true;
}

void TcpServer::stop() {
    m_running = false;
    
    if (m_serverSocket >= 0) {
        ::shutdown(m_serverSocket, SHUT_RDWR);
        ::close(m_serverSocket);
        m_serverSocket = -1;
    }
    
    if (m_acceptThread.joinable()) {
        m_acceptThread.join();
    }
    
    // Join all client threads
    std::lock_guard<std::mutex> lock(m_clientsMutex);
    for (auto& t : m_clientThreads) {
        if (t.joinable()) {
            t.join();
        }
    }
    m_clientThreads.clear();
}

bool TcpServer::isRunning() const {
    return m_running;
}

uint16_t TcpServer::port() const {
    return m_port;
}

void TcpServer::acceptLoop() {
    while (m_running) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
        int clientSocket = ::accept(m_serverSocket,
                                    reinterpret_cast<struct sockaddr*>(&clientAddr),
                                    &clientLen);
        
        if (clientSocket < 0) {
            if (m_running) {
                std::cerr << "Accept failed" << std::endl;
            }
            continue;
        }
        
        std::cout << "New client connection from " 
                  << inet_ntoa(clientAddr.sin_addr) << std::endl;
        
        std::lock_guard<std::mutex> lock(m_clientsMutex);
        m_clientThreads.emplace_back(&TcpServer::handleClient, this, clientSocket);
    }
}

void TcpServer::handleClient(int clientSocket) {
    while (m_running) {
        // Read message header
        uint8_t headerBuf[TcpHeader::SIZE];
        ssize_t received = 0;
        while (received < static_cast<ssize_t>(TcpHeader::SIZE)) {
            ssize_t n = ::recv(clientSocket, headerBuf + received,
                              TcpHeader::SIZE - received, 0);
            if (n <= 0) {
                ::close(clientSocket);
                return;
            }
            received += n;
        }
        
        TcpMessage request;
        std::vector<uint8_t> headerData(headerBuf, headerBuf + TcpHeader::SIZE);
        if (!TcpMessage::deserialize(headerData, request)) {
            std::cerr << "Invalid message from client" << std::endl;
            ::close(clientSocket);
            return;
        }
        
        // Read payload
        if (request.header.payloadSize > 0) {
            request.payload.resize(request.header.payloadSize);
            received = 0;
            while (received < static_cast<ssize_t>(request.header.payloadSize)) {
                ssize_t n = ::recv(clientSocket, request.payload.data() + received,
                                  request.header.payloadSize - received, 0);
                if (n <= 0) {
                    ::close(clientSocket);
                    return;
                }
                received += n;
            }
        }
        
        // Process command
        TcpMessage response = processCommand(request);
        
        // Send response
        std::vector<uint8_t> responseData = response.serialize();
        ssize_t sent = 0;
        while (sent < static_cast<ssize_t>(responseData.size())) {
            ssize_t n = ::send(clientSocket, responseData.data() + sent,
                              responseData.size() - sent, 0);
            if (n <= 0) {
                ::close(clientSocket);
                return;
            }
            sent += n;
        }
    }
    
    ::close(clientSocket);
}

TcpMessage TcpServer::processCommand(const TcpMessage& request) {
    TcpCommand cmd = static_cast<TcpCommand>(request.header.command & 0xFFFF);
    
    switch (cmd) {
        case TcpCommand::CMD_PING:
            return handlePing(request);
        case TcpCommand::CMD_STATUS:
            return handleStatus(request);
        case TcpCommand::CMD_CREATE_ARRAY:
            return handleCreateArray(request);
        case TcpCommand::CMD_ADD_DISK:
            return handleAddDisk(request);
        case TcpCommand::CMD_REMOVE_DISK:
            return handleRemoveDisk(request);
        case TcpCommand::CMD_SCAN_DISK:
            return handleScanDisk(request);
        case TcpCommand::CMD_GET_ARRAY_INFO:
            return handleGetArrayInfo(request);
        case TcpCommand::CMD_GET_ALL_DISKS:
            return handleGetAllDisks(request);
        case TcpCommand::CMD_GET_DISK_INFO:
            return handleGetDiskInfo(request);
        case TcpCommand::CMD_SHUTDOWN:
            return handleShutdown(request);
        default:
            return TcpMessage::createResponse(cmd, TcpStatus::INVALID_CMD);
    }
}

TcpMessage TcpServer::handlePing(const TcpMessage& request) {
    return TcpMessage::createResponse(TcpCommand::CMD_PING, TcpStatus::OK);
}

TcpMessage TcpServer::handleStatus(const TcpMessage& request) {
    std::ostringstream oss;
    oss << "status=running\n";
    oss << "array=" << m_engine->name() << "\n";
    oss << "level=" << static_cast<int>(m_engine->level()) << "\n";
    oss << "disks=" << m_engine->disks().size() << "\n";
    oss << "capacity=" << m_engine->capacity() << "\n";
    oss << "bad_sectors=" << m_engine->totalBadSectors() << "\n";
    oss << "healthy=" << (m_engine->isHealthy() ? "1" : "0") << "\n";
    
    TcpMessage response = TcpMessage::createResponse(
        TcpCommand::CMD_STATUS, TcpStatus::OK);
    response.setPayloadFromString(oss.str());
    return response;
}

TcpMessage TcpServer::handleCreateArray(const TcpMessage& request) {
    std::string payload = request.payloadAsString();
    // Parse: "name=level" e.g. "myarray=1"
    auto pos = payload.find('=');
    if (pos == std::string::npos) {
        return TcpMessage::createResponse(TcpCommand::CMD_CREATE_ARRAY, TcpStatus::ERROR);
    }
    
    std::string name = payload.substr(0, pos);
    int level = std::stoi(payload.substr(pos + 1));
    
    if (m_engine->createArray(static_cast<RaidLevel>(level), name)) {
        return TcpMessage::createResponse(TcpCommand::CMD_CREATE_ARRAY, TcpStatus::OK);
    }
    return TcpMessage::createResponse(TcpCommand::CMD_CREATE_ARRAY, TcpStatus::ERROR);
}

TcpMessage TcpServer::handleAddDisk(const TcpMessage& request) {
    std::string devicePath = request.payloadAsString();
    std::string diskId = m_engine->addDisk(devicePath);
    
    if (!diskId.empty()) {
        TcpMessage response = TcpMessage::createResponse(
            TcpCommand::CMD_ADD_DISK, TcpStatus::OK);
        response.setPayloadFromString(diskId);
        return response;
    }
    return TcpMessage::createResponse(TcpCommand::CMD_ADD_DISK, TcpStatus::ERROR);
}

TcpMessage TcpServer::handleRemoveDisk(const TcpMessage& request) {
    std::string diskId = request.payloadAsString();
    if (m_engine->removeDisk(diskId)) {
        return TcpMessage::createResponse(TcpCommand::CMD_REMOVE_DISK, TcpStatus::OK);
    }
    return TcpMessage::createResponse(TcpCommand::CMD_REMOVE_DISK, TcpStatus::NOT_FOUND);
}

TcpMessage TcpServer::handleScanDisk(const TcpMessage& request) {
    std::string diskId = request.payloadAsString();
    uint64_t badCount = m_engine->scanDisk(diskId);
    
    TcpMessage response = TcpMessage::createResponse(
        TcpCommand::CMD_SCAN_DISK, TcpStatus::OK);
    response.setPayloadFromString(std::to_string(badCount));
    return response;
}

TcpMessage TcpServer::handleGetArrayInfo(const TcpMessage& request) {
    std::ostringstream oss;
    oss << "name=" << m_engine->name() << "\n";
    oss << "level=" << static_cast<int>(m_engine->level()) << "\n";
    oss << "capacity=" << m_engine->capacity() << "\n";
    oss << "used=" << m_engine->usedCapacity() << "\n";
    oss << "bad_sectors=" << m_engine->totalBadSectors() << "\n";
    oss << "healthy=" << (m_engine->isHealthy() ? "1" : "0") << "\n";
    
    TcpMessage response = TcpMessage::createResponse(
        TcpCommand::CMD_GET_ARRAY_INFO, TcpStatus::OK);
    response.setPayloadFromString(oss.str());
    return response;
}

TcpMessage TcpServer::handleGetAllDisks(const TcpMessage& request) {
    std::ostringstream oss;
    auto disks = m_engine->disks();
    oss << "count=" << disks.size() << "\n";
    for (const auto& disk : disks) {
        oss << "disk=" << disk.id << "," << disk.devicePath << ","
            << disk.totalSectors << "," << static_cast<int>(disk.state) << ","
            << disk.badBlockMap.totalBadSectors() << "\n";
    }
    
    TcpMessage response = TcpMessage::createResponse(
        TcpCommand::CMD_GET_ALL_DISKS, TcpStatus::OK);
    response.setPayloadFromString(oss.str());
    return response;
}

TcpMessage TcpServer::handleGetDiskInfo(const TcpMessage& request) {
    std::string diskId = request.payloadAsString();
    DiskInfo info = m_engine->diskInfo(diskId);
    
    if (info.id.empty()) {
        return TcpMessage::createResponse(TcpCommand::CMD_GET_DISK_INFO, TcpStatus::NOT_FOUND);
    }
    
    std::ostringstream oss;
    oss << "id=" << info.id << "\n";
    oss << "path=" << info.devicePath << "\n";
    oss << "sectors=" << info.totalSectors << "\n";
    oss << "sector_size=" << info.sectorSize << "\n";
    oss << "state=" << static_cast<int>(info.state) << "\n";
    oss << "bad_sectors=" << info.badBlockMap.totalBadSectors() << "\n";
    oss << "bad_blocks=" << info.badBlockMap.size() << "\n";
    
    TcpMessage response = TcpMessage::createResponse(
        TcpCommand::CMD_GET_DISK_INFO, TcpStatus::OK);
    response.setPayloadFromString(oss.str());
    return response;
}

TcpMessage TcpServer::handleShutdown(const TcpMessage& request) {
    return TcpMessage::createResponse(TcpCommand::CMD_SHUTDOWN, TcpStatus::OK);
}

} // namespace baddiskraid
