/*
 * LuminaOS Virtual File System (VFS)
 * Hierarchical filesystem interface
 * Based on Silberschatz, Galvin, Gagne - Operating System Concepts
 */

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "kernel/vfs/vfs.h"
#include "kernel/mm/memory.h"

/* Maximum path length */
#define MAX_PATH_LEN    4096

/* Maximum filesystem name */
#define MAX_FS_NAME     32

/* VFS superblock */
static vfs_superblock_t superblock;

/* Root directory */
static vfs_inode_t *root_inode;

/* Current working directory */
static vfs_inode_t *current_cwd;

/* Filesystem registry */
static vfs_filesystem_t *filesystems[MAX_FS_TYPES] = {NULL};
static size_t fs_count = 0;

/* Mount points */
static vfs_mount_t *mounts[MAX_MOUNTS] = {NULL};
static size_t mount_count = 0;

/* VFS lock */
static spinlock_t vfs_lock;

/*
 * Initialize the VFS
 */
int vfs_init(void) {
    spinlock_init(&vfs_lock);

    /* Initialize superblock */
    memset(&superblock, 0, sizeof(vfs_superblock_t));
    superblock.block_size = 4096;
    superblock.max_inodes = 1024;
    superblock.free_blocks = 0;
    superblock.total_blocks = 0;

    /* Create root inode */
    root_inode = vfs_alloc_inode();
    if (!root_inode) {
        return -1;
    }

    root_inode->mode = VFS_DIR | VFS_IRWXU | VFS_IRGRP | VFS_IXGRP;
    root_inode->nlink = 2;
    root_inode->uid = 0;
    root_inode->gid = 0;
    root_inode->size = 0;
    root_inode->atime = 0;
    root_inode->mtime = 0;
    root_inode->ctime = 0;
    root_inode->ino = 0;
    root_inode->type = VFS_IFDIR;
    root_inode->fsid = 0;
    INIT_LIST_HEAD(&root_inode->children);
    INIT_LIST_HEAD(&root_inode->siblings);
    root_inode->mount = NULL;
    root_inode->private_data = NULL;

    /* Set root directory as current working directory */
    current_cwd = root_inode;
    vfs_inode_ref(root_inode);

    /* Register built-in filesystems */
    vfs_register_filesystem(&procfs);
    vfs_register_filesystem(&devfs);
    vfs_register_filesystem(&initrd_fs);

    return 0;
}

/*
 * Register a filesystem
 */
int vfs_register_filesystem(vfs_filesystem_t *fs) {
    if (!fs || fs_count >= MAX_FS_TYPES) {
        return -1;
    }

    filesystems[fs_count] = fs;
    fs_count++;

    return 0;
}

/*
 * Find a registered filesystem by name
 */
vfs_filesystem_t *vfs_find_filesystem(const char *name) {
    for (size_t i = 0; i < fs_count; i++) {
        if (filesystems[i] && strcmp(filesystems[i]->name, name) == 0) {
            return filesystems[i];
        }
    }
    return NULL;
}

/*
 * Allocate a new inode
 */
vfs_inode_t *vfs_alloc_inode(void) {
    vfs_inode_t *inode = kmalloc(sizeof(vfs_inode_t));
    if (!inode) {
        return NULL;
    }

    memset(inode, 0, sizeof(vfs_inode_t));
    inode->ref_count = 1;
    INIT_LIST_HEAD(&inode->children);
    INIT_LIST_HEAD(&inode->siblings);
    INIT_LIST_HEAD(&inode->dentries);

    return inode;
}

/*
 * Reference an inode
 */
void vfs_inode_ref(vfs_inode_t *inode) {
    if (inode) {
        inode->ref_count++;
    }
}

/*
 * Release an inode reference
 */
void vfs_inode_put(vfs_inode_t *inode) {
    if (!inode) {
        return;
    }

    inode->ref_count--;

    if (inode->ref_count == 0) {
        /* Last reference, free inode */
        if (inode->fs_ops && inode->fs_ops->release) {
            inode->fs_ops->release(inode);
        }
        kfree(inode);
    }
}

/*
 * Get dentry for a path component
 */
vfs_dentry_t *vfs_lookup_dentry(vfs_inode_t *dir, const char *name) {
    if (!dir || !name || dir->type != VFS_IFDIR) {
        return NULL;
    }

    /* Search in dentry cache */
    list_t *entry;
    list_for_each(entry, &dir->dentries) {
        vfs_dentry_t *dentry = list_entry(entry, vfs_dentry_t, list);
        if (strcmp(dentry->name, name) == 0) {
            return dentry;
        }
    }

    /* Not in cache, call filesystem lookup */
    if (dir->fs_ops && dir->fs_ops->lookup) {
        vfs_inode_t *inode = dir->fs_ops->lookup(dir, name);
        if (inode) {
            /* Create new dentry */
            vfs_dentry_t *dentry = kmalloc(sizeof(vfs_dentry_t));
            if (!dentry) {
                vfs_inode_put(inode);
                return NULL;
            }

            memset(dentry, 0, sizeof(vfs_dentry_t));
            strncpy(dentry->name, name, VFS_NAME_LEN - 1);
            dentry->inode = inode;
            dentry->parent = dir;

            /* Add to dentry lists */
            list_add(&dentry->list, &dir->dentries);
            list_add(&dentry->child_list, &inode->dentries);

            return dentry;
        }
    }

    return NULL;
}

/*
 * Look up a path and return the final inode
 */
vfs_inode_t *vfs_lookup(const char *path) {
    if (!path || path[0] != '/') {
        return NULL;
    }

    vfs_inode_t *current = root_inode;
    vfs_inode_ref(current);

    /* Skip leading slash */
    path++;

    char *path_copy = strdup(path);
    if (!path_copy) {
        vfs_inode_put(current);
        return NULL;
    }

    char *token = strtok(path_copy, "/");
    while (token) {
        /* Handle . and .. */
        if (strcmp(token, ".") == 0) {
            token = strtok(NULL, "/");
            continue;
        }

        if (strcmp(token, "..") == 0) {
            if (current->parent) {
                vfs_inode_t *parent = current->parent;
                vfs_inode_ref(parent);
                vfs_inode_put(current);
                current = parent;
            }
            token = strtok(NULL, "/");
            continue;
        }

        /* Check for mount point */
        vfs_mount_t *mount = vfs_find_mount(current);
        if (mount && mount->mount_point != current) {
            vfs_inode_t *mount_root = mount->root;
            vfs_inode_ref(mount_root);
            vfs_inode_put(current);
            current = mount_root;
        }

        /* Look up next component */
        vfs_dentry_t *dentry = vfs_lookup_dentry(current, token);
        if (!dentry) {
            vfs_inode_put(current);
            free(path_copy);
            return NULL;
        }

        vfs_inode_t *next = dentry->inode;
        vfs_inode_ref(next);
        vfs_inode_put(current);
        current = next;

        token = strtok(NULL, "/");
    }

    free(path_copy);
    return current;
}

/*
 * Open a file
 */
int vfs_open(const char *path, int flags, vfs_file_t **file) {
    if (!path || !file) {
        return -VFS_ERR_INVALID;
    }

    vfs_inode_t *inode = vfs_lookup(path);
    if (!inode && !(flags & VFS_O_CREAT)) {
        return -VFS_ERR_NOENT;
    }

    /* Create file if needed */
    if (!inode && (flags & VFS_O_CREAT)) {
        /* Get parent directory */
        char *path_copy = strdup(path);
        if (!path_copy) {
            return -VFS_ERR_NOMEM;
        }

        char *filename = strrchr(path_copy, '/');
        if (!filename) {
            free(path_copy);
            return -VFS_ERR_INVALID;
        }
        *filename = '\0';
        filename++;

        vfs_inode_t *parent = vfs_lookup(path_copy[0] ? path_copy : "/");
        free(path_copy);

        if (!parent) {
            return -VFS_ERR_NOENT;
        }

        if (parent->type != VFS_IFDIR) {
            vfs_inode_put(parent);
            return -VFS_ERR_NOTDIR;
        }

        /* Create inode */
        inode = vfs_alloc_inode();
        if (!inode) {
            vfs_inode_put(parent);
            return -VFS_ERR_NOMEM;
        }

        /* TODO: Call filesystem create operation */
        (void)parent;
    }

    /* Allocate file structure */
    vfs_file_t *filp = kmalloc(sizeof(vfs_file_t));
    if (!filp) {
        vfs_inode_put(inode);
        return -VFS_ERR_NOMEM;
    }

    memset(filp, 0, sizeof(vfs_file_t));
    filp->inode = inode;
    filp->offset = 0;
    filp->flags = flags;
    filp->ref_count = 1;

    /* Call filesystem open */
    if (inode->fs_ops && inode->fs_ops->open) {
        int result = inode->fs_ops->open(inode, filp);
        if (result < 0) {
            kfree(filp);
            vfs_inode_put(inode);
            return result;
        }
    }

    *file = filp;
    return 0;
}

/*
 * Close a file
 */
int vfs_close(vfs_file_t *file) {
    if (!file) {
        return -VFS_ERR_INVALID;
    }

    file->ref_count--;

    if (file->ref_count == 0) {
        if (file->inode->fs_ops && file->inode->fs_ops->close) {
            file->inode->fs_ops->close(file);
        }
        vfs_inode_put(file->inode);
        kfree(file);
    }

    return 0;
}

/*
 * Read from a file
 */
ssize_t vfs_read(vfs_file_t *file, void *buf, size_t count) {
    if (!file || !buf || count == 0) {
        return -VFS_ERR_INVALID;
    }

    if (!(file->flags & VFS_O_RDONLY)) {
        return -VFS_ERR_ACCES;
    }

    if (!file->inode->fs_ops || !file->inode->fs_ops->read) {
        return -VFS_ERR_PERM;
    }

    ssize_t result = file->inode->fs_ops->read(file, buf, count);

    if (result > 0) {
        file->offset += result;
    }

    return result;
}

/*
 * Write to a file
 */
ssize_t vfs_write(vfs_file_t *file, const void *buf, size_t count) {
    if (!file || !buf || count == 0) {
        return -VFS_ERR_INVALID;
    }

    if (!(file->flags & VFS_O_WRONLY) && !(file->flags & VFS_O_RDWR)) {
        return -VFS_ERR_ACCES;
    }

    if (!file->inode->fs_ops || !file->inode->fs_ops->write) {
        return -VFS_ERR_PERM;
    }

    ssize_t result = file->inode->fs_ops->write(file, buf, count);

    if (result > 0) {
        file->offset += result;
    }

    return result;
}

/*
 * Seek in a file
 */
off_t vfs_lseek(vfs_file_t *file, off_t offset, int whence) {
    if (!file) {
        return -VFS_ERR_INVALID;
    }

    if (!file->inode->fs_ops || !file->inode->fs_ops->lseek) {
        return -VFS_ERR_PERM;
    }

    return file->inode->fs_ops->lseek(file, offset, whence);
}

/*
 * Create a directory
 */
int vfs_mkdir(const char *path, mode_t mode) {
    if (!path) {
        return -VFS_ERR_INVALID;
    }

    /* Get parent directory */
    char *path_copy = strdup(path);
    if (!path_copy) {
        return -VFS_ERR_NOMEM;
    }

    char *dirname = strrchr(path_copy, '/');
    if (!dirname) {
        free(path_copy);
        return -VFS_ERR_INVALID;
    }
    *dirname = '\0';
    dirname++;

    vfs_inode_t *parent = vfs_lookup(path_copy[0] ? path_copy : "/");
    free(path_copy);

    if (!parent) {
        return -VFS_ERR_NOENT;
    }

    if (parent->type != VFS_IFDIR) {
        vfs_inode_put(parent);
        return -VFS_ERR_NOTDIR;
    }

    if (!parent->fs_ops || !parent->fs_ops->mkdir) {
        vfs_inode_put(parent);
        return -VFS_ERR_PERM;
    }

    int result = parent->fs_ops->mkdir(parent, dirname, mode);
    vfs_inode_put(parent);

    return result;
}

/*
 * Remove a directory
 */
int vfs_rmdir(const char *path) {
    if (!path) {
        return -VFS_ERR_INVALID;
    }

    vfs_inode_t *inode = vfs_lookup(path);
    if (!inode) {
        return -VFS_ERR_NOENT;
    }

    if (inode->type != VFS_IFDIR) {
        vfs_inode_put(inode);
        return -VFS_ERR_NOTDIR;
    }

    if (!inode->fs_ops || !inode->fs_ops->rmdir) {
        vfs_inode_put(inode);
        return -VFS_ERR_PERM;
    }

    int result = inode->fs_ops->rmdir(inode);
    vfs_inode_put(inode);

    return result;
}

/*
 * Remove a file
 */
int vfs_unlink(const char *path) {
    if (!path) {
        return -VFS_ERR_INVALID;
    }

    vfs_inode_t *inode = vfs_lookup(path);
    if (!inode) {
        return -VFS_ERR_NOENT;
    }

    if (inode->type == VFS_IFDIR) {
        vfs_inode_put(inode);
        return -VFS_ERR_ISDIR;
    }

    if (!inode->fs_ops || !inode->fs_ops->unlink) {
        vfs_inode_put(inode);
        return -VFS_ERR_PERM;
    }

    int result = inode->fs_ops->unlink(inode);
    vfs_inode_put(inode);

    return result;
}

/*
 * Mount a filesystem
 */
int vfs_mount(const char *device, const char *mount_point,
              const char *fs_type, uint32_t flags, void *data) {
    if (!device || !mount_point || !fs_type) {
        return -VFS_ERR_INVALID;
    }

    if (mount_count >= MAX_MOUNTS) {
        return -VFS_ERR_NOMEM;
    }

    /* Find filesystem */
    vfs_filesystem_t *fs = vfs_find_filesystem(fs_type);
    if (!fs) {
        return -VFS_ERR_NOENT;
    }

    /* Get mount point inode */
    vfs_inode_t *mount_inode = vfs_lookup(mount_point);
    if (!mount_inode) {
        return -VFS_ERR_NOENT;
    }

    if (mount_inode->type != VFS_IFDIR) {
        vfs_inode_put(mount_inode);
        return -VFS_ERR_NOTDIR;
    }

    /* Allocate mount structure */
    vfs_mount_t *mount = kmalloc(sizeof(vfs_mount_t));
    if (!mount) {
        vfs_inode_put(mount_inode);
        return -VFS_ERR_NOMEM;
    }

    memset(mount, 0, sizeof(vfs_mount_t));
    mount->device = strdup(device);
    mount->mount_point = mount_inode;
    mount->fs_type = fs;
    mount->flags = flags;
    mount->root = NULL;

    /* Call filesystem mount */
    if (fs->mount) {
        int result = fs->mount(device, flags, data, &mount->root);
        if (result < 0 || !mount->root) {
            free(mount->device);
            kfree(mount);
            vfs_inode_put(mount_inode);
            return result;
        }
    } else {
        mount->root = mount_inode;
    }

    mount->root->mount = mount;

    /* Add to mount list */
    mounts[mount_count] = mount;
    mount_count++;

    return 0;
}

/*
 * Unmount a filesystem
 */
int vfs_unmount(const char *mount_point) {
    if (!mount_point) {
        return -VFS_ERR_INVALID;
    }

    /* Find mount point */
    for (size_t i = 0; i < mount_count; i++) {
        vfs_mount_t *mount = mounts[i];
        if (mount && strcmp(mount->mount_point->name, mount_point) == 0) {
            /* Call filesystem unmount */
            if (mount->fs_type->unmount) {
                mount->fs_type->unmount(mount);
            }

            mount->root->mount = NULL;
            vfs_inode_put(mount->mount_point);
            vfs_inode_put(mount->root);

            free(mount->device);
            kfree(mount);

            /* Remove from list */
            mounts[i] = NULL;
            mount_count--;

            return 0;
        }
    }

    return -VFS_ERR_NOENT;
}

/*
 * Find mount point for an inode
 */
vfs_mount_t *vfs_find_mount(vfs_inode_t *inode) {
    vfs_mount_t *found = NULL;

    for (size_t i = 0; i < mount_count; i++) {
        if (mounts[i] && mounts[i]->mount_point == inode) {
            found = mounts[i];
            break;
        }
    }

    return found;
}

/*
 * Get file status
 */
int vfs_stat(const char *path, vfs_stat_t *st) {
    if (!path || !st) {
        return -VFS_ERR_INVALID;
    }

    vfs_inode_t *inode = vfs_lookup(path);
    if (!inode) {
        return -VFS_ERR_NOENT;
    }

    st->st_ino = inode->ino;
    st->st_mode = inode->mode;
    st->st_nlink = inode->nlink;
    st->st_uid = inode->uid;
    st->st_gid = inode->gid;
    st->st_size = inode->size;
    st->st_atime = inode->atime;
    st->st_mtime = inode->mtime;
    st->st_ctime = inode->ctime;
    st->st_blksize = superblock.block_size;
    st->st_blocks = (inode->size + superblock.block_size - 1) /
                    superblock.block_size;

    vfs_inode_put(inode);
    return 0;
}

/*
 * Change current working directory
 */
int vfs_chdir(const char *path) {
    if (!path) {
        return -VFS_ERR_INVALID;
    }

    vfs_inode_t *inode = vfs_lookup(path);
    if (!inode) {
        return -VFS_ERR_NOENT;
    }

    if (inode->type != VFS_IFDIR) {
        vfs_inode_put(inode);
        return -VFS_ERR_NOTDIR;
    }

    vfs_inode_put(current_cwd);
    current_cwd = inode;

    return 0;
}

/*
 * Get current working directory
 */
vfs_inode_t *vfs_getcwd(void) {
    return current_cwd;
}

/*
 * Read directory entries
 */
int vfs_readdir(vfs_file_t *dir, vfs_dirent_t *entry) {
    if (!dir || !entry || dir->inode->type != VFS_IFDIR) {
        return -VFS_ERR_INVALID;
    }

    if (!dir->inode->fs_ops || !dir->inode->fs_ops->readdir) {
        return -VFS_ERR_PERM;
    }

    return dir->inode->fs_ops->readdir(dir, entry);
}

/*
 * Sync all filesystems
 */
void vfs_sync(void) {
    for (size_t i = 0; i < fs_count; i++) {
        if (filesystems[i] && filesystems[i]->sync) {
            filesystems[i]->sync();
        }
    }
}
