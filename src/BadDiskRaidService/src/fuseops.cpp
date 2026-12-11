#include "fuseops.h"
#include <cstring>
#include <cerrno>
#include <cstdio>

namespace baddiskraid {

RaidEngine* FuseOps::s_engine = nullptr;

void FuseOps::init(RaidEngine* engine) {
    s_engine = engine;
}

struct fuse_operations FuseOps::getOperations() {
    struct fuse_operations ops;
    std::memset(&ops, 0, sizeof(ops));
    
    ops.getattr = bdr_getattr;
    ops.readdir = bdr_readdir;
    ops.open = bdr_open;
    ops.read = bdr_read;
    ops.write = bdr_write;
    ops.truncate = bdr_truncate;
    ops.create = bdr_create;
    ops.release = bdr_release;
    ops.statfs = bdr_statfs;
    ops.init = bdr_init;
    ops.destroy = bdr_destroy;
    
    return ops;
}

int FuseOps::bdr_getattr(const char* path, struct stat* stbuf,
                          struct fuse_file_info* /*fi*/) {
    std::memset(stbuf, 0, sizeof(struct stat));
    
    if (std::strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }
    
    // Virtual file representing the raw RAID device
    if (std::strcmp(path, "/raid0") == 0) {
        stbuf->st_mode = S_IFREG | 0666;
        stbuf->st_nlink = 1;
        if (s_engine) {
            stbuf->st_size = static_cast<off_t>(s_engine->capacity());
        }
        return 0;
    }
    
    // Info file
    if (std::strcmp(path, "/info") == 0) {
        stbuf->st_mode = S_IFREG | 0444;
        stbuf->st_nlink = 1;
        if (s_engine) {
            std::string info = "Array: " + s_engine->name() + "\n"
                             + "Level: RAID" + std::to_string(static_cast<int>(s_engine->level())) + "\n"
                             + "Capacity: " + std::to_string(s_engine->capacity()) + " bytes\n"
                             + "Disks: " + std::to_string(s_engine->disks().size()) + "\n"
                             + "Bad sectors: " + std::to_string(s_engine->totalBadSectors()) + "\n"
                             + "Healthy: " + std::string(s_engine->isHealthy() ? "yes" : "no") + "\n";
            stbuf->st_size = static_cast<off_t>(info.size());
        }
        return 0;
    }
    
    return -ENOENT;
}

int FuseOps::bdr_readdir(const char* path, void* buf, fuse_fill_dir_t filler,
                          off_t offset, struct fuse_file_info* /*fi*/,
                          enum fuse_readdir_flags /*flags*/) {
    if (std::strcmp(path, "/") != 0) {
        return -ENOENT;
    }
    
    if (offset == 0) {
        struct stat st;
        std::memset(&st, 0, sizeof(st));
        st.st_ino = 1;
        st.st_mode = S_IFDIR | 0755;
        filler(buf, ".", &st, 0, static_cast<enum fuse_fill_dir_flags>(0));
        
        st.st_ino = 1;
        filler(buf, "..", &st, 0, static_cast<enum fuse_fill_dir_flags>(0));
    } else if (offset == 1) {
        struct stat st;
        std::memset(&st, 0, sizeof(st));
        st.st_ino = 2;
        st.st_mode = S_IFREG | 0666;
        if (s_engine) {
            st.st_size = static_cast<off_t>(s_engine->capacity());
        }
        filler(buf, "raid0", &st, 0, static_cast<enum fuse_fill_dir_flags>(0));
    } else if (offset == 2) {
        struct stat st;
        std::memset(&st, 0, sizeof(st));
        st.st_ino = 3;
        st.st_mode = S_IFREG | 0444;
        st.st_size = 256;
        filler(buf, "info", &st, 0, static_cast<enum fuse_fill_dir_flags>(0));
    }
    
    return 0;
}

int FuseOps::bdr_open(const char* path, struct fuse_file_info* fi) {
    if (std::strcmp(path, "/raid0") == 0) {
        return 0;
    }
    if (std::strcmp(path, "/info") == 0) {
        if ((fi->flags & O_ACCMODE) != O_RDONLY) {
            return -EACCES;
        }
        return 0;
    }
    return -ENOENT;
}

int FuseOps::bdr_read(const char* path, char* buf, size_t size,
                       off_t offset, struct fuse_file_info* /*fi*/) {
    if (!s_engine) return -EIO;
    
    if (std::strcmp(path, "/raid0") == 0) {
        uint64_t capacity = s_engine->capacity();
        if (static_cast<uint64_t>(offset) >= capacity) {
            return 0;
        }
        if (static_cast<uint64_t>(offset) + size > capacity) {
            size = capacity - offset;
        }
        int64_t result = s_engine->read(offset, reinterpret_cast<uint8_t*>(buf), size);
        if (result < 0) return -EIO;
        return static_cast<int>(result);
    }
    
    if (std::strcmp(path, "/info") == 0) {
        std::string info = "Array: " + s_engine->name() + "\n"
                         + "Level: RAID" + std::to_string(static_cast<int>(s_engine->level())) + "\n"
                         + "Capacity: " + std::to_string(s_engine->capacity()) + " bytes\n"
                         + "Disks: " + std::to_string(s_engine->disks().size()) + "\n"
                         + "Bad sectors: " + std::to_string(s_engine->totalBadSectors()) + "\n"
                         + "Healthy: " + std::string(s_engine->isHealthy() ? "yes" : "no") + "\n";
        
        if (static_cast<uint64_t>(offset) >= info.size()) return 0;
        size_t available = info.size() - offset;
        size_t toRead = std::min(size, available);
        std::memcpy(buf, info.c_str() + offset, toRead);
        return static_cast<int>(toRead);
    }
    
    return -ENOENT;
}

int FuseOps::bdr_write(const char* path, const char* buf, size_t size,
                        off_t offset, struct fuse_file_info* /*fi*/) {
    if (!s_engine) return -EIO;
    
    if (std::strcmp(path, "/raid0") == 0) {
        int64_t result = s_engine->write(offset, reinterpret_cast<const uint8_t*>(buf), size);
        if (result < 0) return -EIO;
        return static_cast<int>(result);
    }
    
    if (std::strcmp(path, "/info") == 0) {
        return -EACCES; // Read-only
    }
    
    return -ENOENT;
}

int FuseOps::bdr_truncate(const char* path, off_t /*size*/,
                           struct fuse_file_info* /*fi*/) {
    if (std::strcmp(path, "/raid0") == 0) {
        return 0; // Cannot truncate RAID device
    }
    if (std::strcmp(path, "/info") == 0) {
        return -EACCES;
    }
    return -ENOENT;
}

int FuseOps::bdr_create(const char* path, mode_t /*mode*/,
                         struct fuse_file_info* fi) {
    if (std::strcmp(path, "/raid0") == 0) {
        fi->direct_io = 1;
        return 0;
    }
    return -EACCES;
}

int FuseOps::bdr_release(const char* /*path*/, struct fuse_file_info* /*fi*/) {
    return 0;
}

int FuseOps::bdr_statfs(const char* /*path*/, struct statvfs* stbuf) {
    std::memset(stbuf, 0, sizeof(struct statvfs));
    
    if (s_engine) {
        uint64_t capacity = s_engine->capacity();
        uint64_t blockSize = 4096;
        stbuf->f_bsize = blockSize;
        stbuf->f_frsize = blockSize;
        stbuf->f_blocks = capacity / blockSize;
        stbuf->f_bfree = (capacity - s_engine->usedCapacity()) / blockSize;
        stbuf->f_bavail = stbuf->f_bfree;
        stbuf->f_files = 2;
        stbuf->f_ffree = 0;
        stbuf->f_namemax = 255;
    }
    
    return 0;
}

void* FuseOps::bdr_init(struct fuse_conn_info* /*conn*/,
                         struct fuse_config* cfg) {
    cfg->direct_io = 1;
    cfg->kernel_cache = 0;
    return nullptr;
}

void FuseOps::bdr_destroy(void* /*private_data*/) {
    // Cleanup if needed
}

} // namespace baddiskraid
