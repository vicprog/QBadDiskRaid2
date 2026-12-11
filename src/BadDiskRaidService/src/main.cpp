#include "service.h"
#include <iostream>
#include <string>
#include <cstring>
#include <getopt.h>

void printUsage(const char* progName) {
    std::cout << "Usage: " << progName << " [options] <mountpoint>\n"
              << "\n"
              << "BadDiskRaid Service - RAID filesystem for disks with bad blocks\n"
              << "\n"
              << "Options:\n"
              << "  -p, --port <port>    TCP control port (default: 9527)\n"
              << "  -c, --config <path>  Configuration file path\n"
              << "  -h, --help           Show this help\n"
              << "  -v, --version        Show version\n"
              << "\n"
              << "Example:\n"
              << "  " << progName << " -p 9527 -c /etc/baddiskraid.conf /mnt/raid\n";
}

int main(int argc, char* argv[]) {
    uint16_t port = 9527;
    std::string configPath;
    std::string mountPoint;
    
    static struct option longOptions[] = {
        {"port",    required_argument, nullptr, 'p'},
        {"config",  required_argument, nullptr, 'c'},
        {"help",    no_argument,       nullptr, 'h'},
        {"version", no_argument,       nullptr, 'v'},
        {nullptr,   0,                 nullptr,  0 }
    };
    
    int opt;
    while ((opt = getopt_long(argc, argv, "p:c:hv", longOptions, nullptr)) != -1) {
        switch (opt) {
            case 'p':
                port = static_cast<uint16_t>(std::stoi(optarg));
                break;
            case 'c':
                configPath = optarg;
                break;
            case 'h':
                printUsage(argv[0]);
                return 0;
            case 'v':
                std::cout << "BadDiskRaid Service v1.0.0" << std::endl;
                return 0;
            default:
                printUsage(argv[0]);
                return 1;
        }
    }
    
    if (optind < argc) {
        mountPoint = argv[optind];
    } else {
        std::cerr << "Error: mount point is required" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    std::cout << "BadDiskRaid Service v1.0.0" << std::endl;
    std::cout << "Mount point: " << mountPoint << std::endl;
    std::cout << "TCP port: " << port << std::endl;
    if (!configPath.empty()) {
        std::cout << "Config: " << configPath << std::endl;
    }
    
    baddiskraid::Service service;
    
    if (!service.init(mountPoint, port, configPath)) {
        std::cerr << "Failed to initialize service" << std::endl;
        return 1;
    }
    
    service.run();
    
    return 0;
}
