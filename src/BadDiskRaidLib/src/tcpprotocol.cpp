#include "baddiskraid/tcpprotocol.h"
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>

namespace baddiskraid {

// TcpMessage implementation

TcpMessage TcpMessage::createRequest(TcpCommand cmd, const std::vector<uint8_t>& payload) {
    TcpMessage msg;
    msg.header.magic = TcpHeader::MAGIC;
    msg.header.command = static_cast<uint32_t>(cmd);
    msg.header.payloadSize = static_cast<uint32_t>(payload.size());
    msg.header.sequenceNum = 0; // Will be set by client
    msg.payload = payload;
    return msg;
}

TcpMessage TcpMessage::createResponse(TcpCommand cmd, TcpStatus status,
                                       const std::vector<uint8_t>& payload) {
    TcpMessage msg;
    msg.header.magic = TcpHeader::MAGIC;
    msg.header.command = static_cast<uint32_t>(cmd);
    // Encode status in upper bits of command for responses
    msg.header.command |= (static_cast<uint32_t>(status) << 16);
    msg.header.payloadSize = static_cast<uint32_t>(payload.size());
    msg.header.sequenceNum = 0;
    msg.payload = payload;
    return msg;
}

std::vector<uint8_t> TcpMessage::serialize() const {
    std::vector<uint8_t> data(TcpHeader::SIZE + payload.size());
    
    std::memcpy(data.data(), &header.magic, 4);
    std::memcpy(data.data() + 4, &header.command, 4);
    std::memcpy(data.data() + 8, &header.payloadSize, 4);
    std::memcpy(data.data() + 12, &header.sequenceNum, 4);
    
    if (!payload.empty()) {
        std::memcpy(data.data() + TcpHeader::SIZE, payload.data(), payload.size());
    }
    
    return data;
}

bool TcpMessage::deserialize(const std::vector<uint8_t>& data, TcpMessage& msg) {
    if (data.size() < TcpHeader::SIZE) return false;
    
    std::memcpy(&msg.header.magic, data.data(), 4);
    if (msg.header.magic != TcpHeader::MAGIC) return false;
    
    std::memcpy(&msg.header.command, data.data() + 4, 4);
    std::memcpy(&msg.header.payloadSize, data.data() + 8, 4);
    std::memcpy(&msg.header.sequenceNum, data.data() + 12, 4);
    
    if (data.size() < TcpHeader::SIZE + msg.header.payloadSize) return false;
    
    msg.payload.resize(msg.header.payloadSize);
    if (msg.header.payloadSize > 0) {
        std::memcpy(msg.payload.data(), data.data() + TcpHeader::SIZE, msg.header.payloadSize);
    }
    
    return true;
}

std::string TcpMessage::payloadAsString() const {
    return std::string(payload.begin(), payload.end());
}

void TcpMessage::setPayloadFromString(const std::string& str) {
    payload.assign(str.begin(), str.end());
    header.payloadSize = static_cast<uint32_t>(payload.size());
}

// TcpClient implementation

TcpClient::TcpClient()
    : m_socket(-1)
    , m_sequenceNum(0)
{
}

TcpClient::~TcpClient() {
    disconnect();
}

bool TcpClient::connect(const std::string& host, uint16_t port) {
    m_socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (m_socket < 0) return false;
    
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    
    struct hostent* server = gethostbyname(host.c_str());
    if (!server) {
        ::close(m_socket);
        m_socket = -1;
        return false;
    }
    
    std::memcpy(&addr.sin_addr.s_addr, server->h_addr, server->h_length);
    
    if (::connect(m_socket, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) < 0) {
        ::close(m_socket);
        m_socket = -1;
        return false;
    }
    
    return true;
}

void TcpClient::disconnect() {
    if (m_socket >= 0) {
        ::close(m_socket);
        m_socket = -1;
    }
}

bool TcpClient::isConnected() const {
    return m_socket >= 0;
}

TcpMessage TcpClient::sendCommand(TcpCommand cmd, const std::vector<uint8_t>& payload) {
    TcpMessage request = TcpMessage::createRequest(cmd, payload);
    request.header.sequenceNum = ++m_sequenceNum;
    
    if (!sendMessage(request)) {
        return TcpMessage{};
    }
    
    TcpMessage response;
    if (!receiveMessage(response)) {
        return TcpMessage{};
    }
    
    return response;
}

bool TcpClient::sendMessage(const TcpMessage& msg) {
    if (m_socket < 0) return false;
    
    std::vector<uint8_t> data = msg.serialize();
    ssize_t sent = ::send(m_socket, data.data(), data.size(), 0);
    return sent == static_cast<ssize_t>(data.size());
}

bool TcpClient::receiveMessage(TcpMessage& msg) {
    if (m_socket < 0) return false;
    
    // Read header first
    uint8_t headerBuf[TcpHeader::SIZE];
    ssize_t received = 0;
    while (received < static_cast<ssize_t>(TcpHeader::SIZE)) {
        ssize_t n = ::recv(m_socket, headerBuf + received, 
                          TcpHeader::SIZE - received, 0);
        if (n <= 0) return false;
        received += n;
    }
    
    std::vector<uint8_t> headerData(headerBuf, headerBuf + TcpHeader::SIZE);
    if (!TcpMessage::deserialize(headerData, msg)) return false;
    
    // Read payload if any
    if (msg.header.payloadSize > 0) {
        msg.payload.resize(msg.header.payloadSize);
        received = 0;
        while (received < static_cast<ssize_t>(msg.header.payloadSize)) {
            ssize_t n = ::recv(m_socket, msg.payload.data() + received,
                              msg.header.payloadSize - received, 0);
            if (n <= 0) return false;
            received += n;
        }
    }
    
    return true;
}

} // namespace baddiskraid
