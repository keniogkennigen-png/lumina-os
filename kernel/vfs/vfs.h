/*
 * LuminaOS Virtual File System (VFS) Header
 */

#ifndef __VFS_H
#define __VFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "kernel/libc/list.h"

/*
 * Filesystem limits
 */
#define VFS_NAME_LEN       255
#define VFS_PATH_LEN       4096
#define MAX_FS_TYPES       16
#define MAX_MOUNTS         32

/*
 * VFS error codes
 */
#define VFS_ERR_OK         0
#define VFS_ERR_PERM       -1
#define VFS_ERR_NOENT      -2
#define VFS_ERR_IO         -5
#define VFS_ERR_EXIST      -17
#define VFS_ERR_NOTDIR     -20
#define VFS_ERR_ISDIR      -21
#define VFS_ERR_NOMEM      -12
#define VFS_ERR_ACCES      -13
#define VFS_ERR_INVAL      -22
#define VFS_ERR_NOSPC      -28
#define VFS_ERR_ROFS       -30

/*
 * File open flags
 */
#define VFS_O_RDONLY       0x0000
#define VFS_O_WRONLY       0x0001
#define VFS_O_RDWR         0x0002
#define VFS_O_CREAT        0x0040
#define VFS_O_EXCL         0x0080
#define VFS_O_TRUNC        0x0200
#define VFS_O_APPEND       0x0400
#define VFS_O_DIRECTORY    0x10000

/*
 * File types
 */
#define VFS_IFMT           0xF000
#define VFS_IFDIR          0x4000
#define VFS_IFREG          0x8000
#define VFS_IFLNK          0xA000
#define VFS_IFCHR          0x2000
#define VFS_IFBLK          0x6000

/*
 * File modes
 */
#define VFS_IRWXU          00700
#define VFS_IRUSR          00400
#define VFS_IWUSR          00200
#define VFS_IXUSR          00100
#define VFS_IRWXG          00070
#define VFS_IRGRP          00040
#define VFS_IWGRP          00020
#define VFS_IXGRP          00010
#define VFS_IRWXO          00007
#define VFS_IROTH          00004
#define VFS_IWOTH          00002
#define VFS_IXOTH          00001

/*
 * File seek positions
 */
#define VFS_SEEK_SET       0
#define VFS_SEEK_CUR       1
#define VFS_SEEK_END       2

/*
 * Forward declarations
 */
typedef struct vfs_inode vfs_inode_t;
typedef struct vfs_dentry vfs_dentry_t;
typedef struct vfs_file vfs_file_t;
typedef struct vfs_mount vfs_mount_t;
typedef struct vfs_filesystem vfs_filesystem_t;
typedef struct vfs_stat vfs_stat_t;
typedef struct vfs_dirent vfs_dirent_t;

/*
 * Inode operations
 */
typedef struct {
    int (*lookup)(vfs_inode_t *dir, const char *name, vfs_inode_t **result);
    int (*open)(vfs_inode_t *inode, vfs_file_t *file);
    int (*close)(vfs_file_t *file);
    ssize_t (*read)(vfs_file_t *file, void *buf, size_t count);
    ssize_t (*write)(vfs_file_t *file, const void *buf, size_t count);
    off_t (*lseek)(vfs_file_t *file, off_t offset, int whence);
    int (*mkdir)(vfs_inode_t *parent, const char *name, mode_t mode);
    int (*rmdir)(vfs_inode_t *inode);
    int (*unlink)(vfs_inode_t *inode);
    int (*readdir)(vfs_file_t *dir, vfs_dirent_t *entry);
    int (*stat)(vfs_inode_t *inode, vfs_stat_t *st);
    int (*release)(vfs_inode_t *inode);
} vfs_inode_ops_t;

/*
 * Filesystem operations
 */
typedef struct {
    const char *name;
    int (*mount)(const char *device, uint32_t flags, void *data,
                 vfs_inode_t **root);
    int (*unmount)(vfs_mount_t *mount);
    int (*sync)(void);
    vfs_inode_t *(*alloc_inode)(void);
    void (*free_inode)(vfs_inode_t *inode);
} vfs_filesystem_ops_t;

/*
 * Superblock
 */
typedef struct {
    size_t block_size;
    size_t max_inodes;
    size_t free_blocks;
    size_t total_blocks;
    uint32_t fsid;
} vfs_superblock_t;

/*
 * VFS inode
 */
struct vfs_inode {
    /* Inode number */
    uint64_t ino;

    /* File type and mode */
    mode_t mode;
    uint32_t type;

    /* Timestamps */
    uint64_t atime;
    uint64_t mtime;
    uint64_t ctime;

    /* Ownership */
    uid_t uid;
    gid_t gid;

    /* Links */
    uint32_t nlink;

    /* Size */
    off_t size;
    uint64_t blocks;

    /* Filesystem info */
    uint32_t fsid;
    void *private_data;

    /* Operations */
    vfs_inode_ops_t *fs_ops;

    /* Parent and mount info */
    vfs_inode_t *parent;
    vfs_mount_t *mount;

    /* Reference counting */
    uint32_t ref_count;

    /* Child relationships */
    list_t children;
    list_t siblings;
    list_t dentries;
};

/*
 * Directory entry
 */
struct vfs_dentry {
    char name[VFS_NAME_LEN];
    vfs_inode_t *inode;
    vfs_inode_t *parent;
    list_t list;
    list_t child_list;
};

/*
 * Open file structure
 */
struct vfs_file {
    vfs_inode_t *inode;
    off_t offset;
    uint32_t flags;
    uint32_t ref_count;
    void *private_data;
};

/*
 * Mount structure
 */
struct vfs_mount {
    char *device;
    vfs_inode_t *mount_point;
    vfs_inode_t *root;
    vfs_filesystem_t *fs_type;
    uint32_t flags;
    void *private_data;
};

/*
 * Filesystem structure
 */
struct vfs_filesystem {
    char name[MAX_FS_NAME];
    vfs_filesystem_ops_t *ops;
};

/*
 * File status structure
 */
struct vfs_stat {
    uint64_t st_ino;
    mode_t st_mode;
    uint32_t st_nlink;
    uid_t st_uid;
    gid_t st_gid;
    off_t st_size;
    uint64_t st_atime;
    uint64_t st_mtime;
    uint64_t st_ctime;
    size_t st_blksize;
    uint64_t st_blocks;
};

/*
 * Directory entry structure
 */
struct vfs_dirent {
    uint64_t d_ino;
    char d_name[VFS_NAME_LEN];
    uint8_t d_type;
};

/*
 * File types (for d_type)
 */
#define VFS_DT_UNKNOWN     0
#define VFS_DT_FIFO        1
#define VFS_DT_CHR         2
#define VFS_DT_DIR         4
#define VFS_DT_BLK         6
#define VFS_DT_REG         8
#define VFS_DT_LNK         10
#define VFS_DT_SOCK        12

/*
 * VFS initialization and management
 */
int vfs_init(void);
int vfs_register_filesystem(vfs_filesystem_t *fs);
vfs_filesystem_t *vfs_find_filesystem(const char *name);

/*
 * Inode management
 */
vfs_inode_t *vfs_alloc_inode(void);
void vfs_inode_ref(vfs_inode_t *inode);
void vfs_inode_put(vfs_inode_t *inode);

/*
 * Path operations
 */
vfs_inode_t *vfs_lookup(const char *path);

/*
 * File operations
 */
int vfs_open(const char *path, int flags, vfs_file_t **file);
int vfs_close(vfs_file_t *file);
ssize_t vfs_read(vfs_file_t *file, void *buf, size_t count);
ssize_t vfs_write(vfs_file_t *file, const void *buf, size_t count);
off_t vfs_lseek(vfs_file_t *file, off_t offset, int whence);

/*
 * Directory operations
 */
int vfs_mkdir(const char *path, mode_t mode);
int vfs_rmdir(const char *path);
int vfs_readdir(vfs_file_t *dir, vfs_dirent_t *entry);
int vfs_unlink(const char *path);

/*
 * Mount operations
 */
int vfs_mount(const char *device, const char *mount_point,
              const char *fs_type, uint32_t flags, void *data);
int vfs_unmount(const char *mount_point);
vfs_mount_t *vfs_find_mount(vfs_inode_t *inode);

/*
 * File status
 */
int vfs_stat(const char *path, vfs_stat_t *st);

/*
 * Working directory
 */
int vfs_chdir(const char *path);
vfs_inode_t *vfs_getcwd(void);

/*
 * Filesystem sync
 */
void vfs_sync(void);

#endif /* __VFS_H */
