#ifndef BAD_DISK_RAID_FUSE_OPS_H
#define BAD_DISK_RAID_FUSE_OPS_H

#define FUSE_USE_VERSION 35

#include <fuse3/fuse.h>
#include <fuse3/fuse_lowlevel.h>
#include "baddiskraid/raidengine.h"
#include <memory>
#include <string>

namespace baddiskraid {

/**
 * @brief FUSE filesystem operations for BadDiskRaid
 * 
 * Implements a virtual filesystem backed by the RAID engine.
 * All read/write operations go through the RAID engine which
 * handles bad block avoidance transparently.
 */
class FuseOps {
public:
    /**
     * @brief Initialize FUSE operations with a RAID engine
     */
    static void init(RaidEngine* engine);

    /**
     * @brief Get FUSE operations structure
     */
    static struct fuse_operations getOperations();

private:
    // FUSE callbacks
    static int bdr_getattr(const char* path, struct stat* stbuf,
                           struct fuse_file_info* fi);
    static int bdr_readdir(const char* path, void* buf, fuse_fill_dir_t filler,
                           off_t offset, struct fuse_file_info* fi,
                           enum fuse_readdir_flags flags);
    static int bdr_open(const char* path, struct fuse_file_info* fi);
    static int bdr_read(const char* path, char* buf, size_t size,
                        off_t offset, struct fuse_file_info* fi);
    static int bdr_write(const char* path, const char* buf, size_t size,
                         off_t offset, struct fuse_file_info* fi);
    static int bdr_truncate(const char* path, off_t size,
                            struct fuse_file_info* fi);
    static int bdr_create(const char* path, mode_t mode,
                          struct fuse_file_info* fi);
    static int bdr_release(const char* path, struct fuse_file_info* fi);
    static int bdr_statfs(const char* path, struct statvfs* stbuf);
    static void* bdr_init(struct fuse_conn_info* conn,
                          struct fuse_config* cfg);
    static void bdr_destroy(void* private_data);

    static RaidEngine* s_engine;
};

} // namespace baddiskraid

#endif // BAD_DISK_RAID_FUSE_OPS_H
