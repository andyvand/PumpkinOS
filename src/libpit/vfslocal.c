#include "sys.h"
#include "vfs.h"
#include "script.h"
#include "vfslocal.h"
#include "xalloc.h"
#include "debug.h"

#define VFS_LOCAL "local filesystem"

typedef struct {
  char *local;
  vfs_ent_t current;
} vfsassets_mount_t;

typedef struct vfs_priv_t {
  vfs_ent_t current;
  char path[VFS_PATH];
  char aux[VFS_PATH];
  sys_dir_t *dir;
#ifdef DOS
  // On DOS the directory is snapshotted at opendir time (see
  // vfs_local_opendir): names and dir-flags are read with readdir only, then
  // the handle is closed, so that the per-entry stat() done later in
  // vfs_local_readdir cannot corrupt the findfirst/findnext enumeration (both
  // share the DOS DTA; stat()ing mid-loop truncated large directories).
  char (*names)[16];
  uint8_t *isdir;
  int nnames;
  int iname;
#endif
} vfs_priv_t;

typedef struct vfs_fpriv_t {
  int fd;
  vfs_ent_t current;
} vfs_fpriv_t;

static char *vfs_local_getmount(void *data);
static int vfs_local_checktype(char *path, void *data);
static vfs_priv_t *vfs_local_opendir(char *path, void *data);
static vfs_ent_t *vfs_local_readdir(vfs_priv_t *priv);
static int vfs_local_rewinddir(vfs_priv_t *priv);
static int vfs_local_closedir(vfs_priv_t *priv);

static vfs_fpriv_t *vfs_local_open(char *path, int mode, void *data);
static int vfs_local_peek(vfs_fpriv_t *fpriv, uint32_t us);
static int vfs_local_read(vfs_fpriv_t *fpriv, uint8_t *buf, uint32_t len);
static int vfs_local_write(vfs_fpriv_t *fpriv, uint8_t *buf, uint32_t len);
static int vfs_local_close(vfs_fpriv_t *fpriv);
static uint32_t vfs_local_seek(vfs_fpriv_t *fpriv, uint32_t pos, int fromend);
static int vfs_local_truncate(vfs_fpriv_t *fpriv, uint32_t offset);
static vfs_ent_t *vfs_local_fstat(vfs_fpriv_t *fpriv);
static vfs_ent_t *vfs_local_stat(char *path, void *data, vfs_ent_t *ent);

static int vfs_local_rename(char *path1, char *path2, void *data);
static int vfs_local_unlink(char *path, void *data);
static int vfs_local_mkdir(char *path, void *data);
static int vfs_local_statfs(char *path, uint64_t *total, uint64_t *free, void *data);
static void *vfs_local_loadlib(char *path, int *first_load, void *data);

static vfs_callback_t local_callback = {
  NULL,
  NULL,
  vfs_local_getmount,
  vfs_local_checktype,
  vfs_local_opendir,
  vfs_local_readdir,
  vfs_local_rewinddir,
  vfs_local_closedir,
  vfs_local_open,
  vfs_local_peek,
  vfs_local_read,
  vfs_local_write,
  vfs_local_close,
  vfs_local_seek,
  vfs_local_fstat,
  vfs_local_stat,
  vfs_local_rename,
  vfs_local_unlink,
  vfs_local_mkdir,
  vfs_local_statfs,
  vfs_local_loadlib,
  vfs_local_truncate
};

int vfs_local_mount(char *local, char *path) {
  vfsassets_mount_t dummy, *data;
  char *abspath;

  dummy.local = local;
  if (vfs_local_checktype("", &dummy) == -1) {
    return -1;
  }

  if ((abspath = vfs_abspath("/", path)) == NULL) {
    return -1;
  }

  if ((data = xcalloc(1, sizeof(vfsassets_mount_t))) == NULL) {
    xfree(abspath);
    return -1;
  }

  if ((data->local = xstrdup(local)) == NULL) {
    xfree(data);
    xfree(abspath);
    return -1;
  }

  if (vfs_map(VFS_LOCAL, abspath, data, &local_callback, 0) == -1) {
    xfree(data->local);
    xfree(data);
    xfree(abspath);
    return -1;
  }
  xfree(abspath);

  return 0;
}

static char *vfs_local_getmount(void *_data) {
  vfsassets_mount_t *data;

  data = (vfsassets_mount_t *)_data;
  return data->local;
}

static int vfs_local_checktype(char *path, void *_data) {
  vfsassets_mount_t *data;
  sys_stat_t st;
  char *aux;

  data = (vfsassets_mount_t *)_data;

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
#ifdef _DEBUG
	debug(DEBUG_ERROR, "VFS", "xcalloc failed of %d bytes", VFS_PATH);
#endif
    return -1;
  }
  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);

  if (sys_stat(aux, &st) == -1) {
#ifdef _DEBUG
	debug(DEBUG_ERROR, "VFS", "stat \"%s\" failed", aux);
#endif
	xfree(aux);
    return -1;
  }

  if (st.mode & SYS_IFDIR) {
#ifdef _DEBUG
    debug(DEBUG_ERROR, "VFS", "\"%s\" is directory", aux);
#endif
    xfree(aux);
    return VFS_DIR;
  }

  if (st.mode & SYS_IFREG) {
#ifdef _DEBUG
    debug(DEBUG_ERROR, "VFS", "\"%s\" is file", aux);
#endif
    xfree(aux);
    return VFS_FILE;
  }

  debug(DEBUG_ERROR, "VFS", "\"%s\" is not file or directory", aux);
  xfree(aux);
  return -1;
}

static vfs_ent_t *vfs_local_readdir(vfs_priv_t *priv) {
  char name[FILE_PATH];
  sys_stat_t st;

  if (!priv) {
    return NULL;
  }
#ifndef DOS
  if (!priv->dir) {
    return NULL;
  }
#endif

  for (;;) {
#ifdef DOS
    // Return the next entry from the snapshot taken at opendir time, then
    // stat() it for size/times. The enumeration is already complete and the
    // directory handle closed, so this stat() cannot corrupt it.
    int isdir;
    if (priv->iname >= priv->nnames) {
      return NULL;
    }
    sys_strncpy(name, priv->names[priv->iname], sizeof(name)-1);
    isdir = priv->isdir[priv->iname];
    priv->iname++;

    if (name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0))) {
      continue;
    }

    sys_strncpy(priv->aux, priv->path, VFS_PATH-1);
    sys_strncat(priv->aux, name, VFS_PATH-sys_strlen(priv->aux)-1);

    sys_memset(&st, 0, sizeof(st));
    if (sys_stat(priv->aux, &st) == -1) {
      // fall back to the type from the directory snapshot (size unknown)
      st.mode = isdir ? SYS_IFDIR : SYS_IFREG;
    }
    break;
#else
    if (sys_readdir(priv->dir, name, sizeof(name)-1) == -1) {
      return NULL;
    }

    // skip "." and ".." so they never need to be stat'd (on some DOS/FAT
    // setups stat of these fails and must not abort the whole enumeration)
    if (name[0] == '.' && (name[1] == 0 || (name[1] == '.' && name[2] == 0))) {
      continue;
    }

    sys_strncpy(priv->aux, priv->path, VFS_PATH-1);
    sys_strncat(priv->aux, name, VFS_PATH-sys_strlen(priv->aux)-1);

    // a single entry that cannot be stat'd must be skipped, not end the
    // directory read (otherwise one bad entry hides every entry after it,
    // which on MS-DOS left StoInit with no databases and deploy with no PRCs)
    if (sys_stat(priv->aux, &st) == -1) {
      continue;
    }

    if (st.mode & (SYS_IFREG | SYS_IFDIR)) {
      break;
    }
#endif
  }

  sys_memset(&priv->current, 0, sizeof(vfs_ent_t));
  sys_strncpy(priv->current.name, name, VFS_NAME-1);
  priv->current.size  = (uint32_t)st.size;
  priv->current.atime = st.atime;
  priv->current.mtime = st.mtime;
  priv->current.ctime = st.ctime;
  priv->current.type  = (st.mode & SYS_IFREG) ? VFS_FILE : VFS_DIR;
  priv->current.rd    = (st.mode & SYS_IRUSR) ? 1 : 0;
  priv->current.wr    = (st.mode & SYS_IWUSR) ? 1 : 0;

  return &priv->current;
}

static int vfs_local_rewinddir(vfs_priv_t *priv) {
  int r = -1;

  if (priv) {
#ifdef DOS
    priv->iname = 0;
    r = 0;
#else
    if (priv->dir) {
      r = sys_rewinddir(priv->dir);
    }
#endif
  }

  return r;
}

static int vfs_local_closedir(vfs_priv_t *priv) {
  int r = -1;

  if (priv) {
    if (priv->dir) {
      r = sys_closedir(priv->dir);
    }
#ifdef DOS
    if (priv->names) sys_free(priv->names);
    if (priv->isdir) sys_free(priv->isdir);
    r = 0;
#endif
    xfree(priv);
  }

  return r;
}

static vfs_priv_t *vfs_local_opendir(char *path, void *_data) {
  vfsassets_mount_t *data;
  vfs_priv_t *priv;

  data = (vfsassets_mount_t *)_data;

  if ((priv = xcalloc(1, sizeof(vfs_priv_t))) == NULL) {
    return NULL;
  }

#ifdef _DEBUG
  debug(DEBUG_TRACE, "VFS", "vfs_local_opendir \"%s\"", path);
#endif

  if (path[0] == 0) {
    sys_strncpy(priv->path, data->local, VFS_PATH-1);
  } else {
    sys_snprintf(priv->path, VFS_PATH-1, "%s%s%c", data->local, path, '/');
  }

#ifdef _DEBUG
  debug(DEBUG_TRACE, "VFS", "aux \"%s\"", priv->path);
#endif

  if ((priv->dir = sys_opendir(priv->path)) == NULL) {
    xfree(priv);
    return NULL;
  }

#ifdef DOS
  // Snapshot the whole directory now, using readdir only (the entry type comes
  // from the DJGPP dirent, no stat). Then close the handle. vfs_local_readdir
  // walks this snapshot and stat()s each entry for its size — safe, because the
  // findfirst/findnext enumeration (which shares the DOS DTA with stat) is
  // already finished. Without this, stat()ing each entry mid-enumeration
  // corrupted the DTA and truncated large directories (e.g. Space Trader's
  // ~625-file database returned only ~85 entries, losing most resources).
  {
    char name[FILE_PATH];
    int isdir, cap = 0;

    for (;;) {
      if (sys_readdir_isdir(priv->dir, name, sizeof(name)-1, &isdir) == -1) break;
      if (priv->nnames >= cap) {
        int ncap = cap ? cap * 2 : 64;
        char (*nn)[16] = sys_realloc(priv->names, ncap * 16);
        uint8_t *nd = sys_realloc(priv->isdir, ncap);
        if (nn == NULL || nd == NULL) { if (nn) priv->names = nn; if (nd) priv->isdir = nd; break; }
        priv->names = nn; priv->isdir = nd; cap = ncap;
      }
      sys_strncpy(priv->names[priv->nnames], name, 15);
      priv->names[priv->nnames][15] = 0;
      priv->isdir[priv->nnames] = (uint8_t)isdir;
      priv->nnames++;
    }
    sys_closedir(priv->dir);
    priv->dir = NULL;
    priv->iname = 0;
  }
#endif

  return priv;
}

static int vfs_local_peek(vfs_fpriv_t *fpriv, uint32_t us) {
  uint32_t pos1, pos2;

  pos1 = (uint32_t)sys_seek(fpriv->fd, 0, SYS_SEEK_CUR);
  if (pos1 == -1) return -1;
  pos2 = (uint32_t)sys_seek(fpriv->fd, 0, SYS_SEEK_END);
  if (pos2 == -1) return -1;
  if (sys_seek(fpriv->fd, pos1, SYS_SEEK_SET) == -1) return -1;

  return pos1 < pos2 ? 1 : 0;
}

static int vfs_local_read(vfs_fpriv_t *fpriv, uint8_t *buf, uint32_t len) {
  int r = -1;

  if (fpriv && buf) {
    if (fpriv->fd) {
      r = sys_read(fpriv->fd, buf, len);
      debug(DEBUG_TRACE, "VFS", "read fd %d r %d", fpriv->fd, r);
    }
  }

  return r;
}

static int vfs_local_write(vfs_fpriv_t *fpriv, uint8_t *buf, uint32_t len) {
  int r = -1;

  if (fpriv && buf) {
    if (fpriv->fd) {
      r = sys_write(fpriv->fd, buf, len);
    }
  }

  return r;
}

static int vfs_local_close(vfs_fpriv_t *fpriv) {
  int r = -1;

  if (fpriv) {
    if (fpriv->fd) {
      r = sys_close(fpriv->fd);
      debug(DEBUG_TRACE, "VFS", "close fd %d r %d", fpriv->fd, r);
    }
    xfree(fpriv);
  }

  return r;
}

static vfs_ent_t *vfs_local_fstat(vfs_fpriv_t *fpriv) {
  sys_stat_t st;
  vfs_ent_t *ent = NULL;

  if (fpriv && fpriv->fd) {
    if (sys_fstat(fpriv->fd, &st) == 0) {
      if (st.mode & (SYS_IFREG | SYS_IFDIR)) {
        xmemset(&fpriv->current, 0, sizeof(vfs_ent_t));
        fpriv->current.type = (st.mode & SYS_IFREG) ? VFS_FILE : VFS_DIR;
        fpriv->current.size = (uint32_t)st.size;
        fpriv->current.atime = st.atime;
        fpriv->current.mtime = st.mtime;
        fpriv->current.ctime = st.ctime;
        ent = &fpriv->current;
      }
    } else {
      debug_errno("VFS", "sys_fstat(%d)", fpriv->fd);
    }
  }

  return ent;
}

static vfs_ent_t *vfs_local_stat(char *path, void *_data, vfs_ent_t *ent) {
  vfsassets_mount_t *data;
  char *aux;
  sys_stat_t st;
  vfs_ent_t *r = NULL;

  data = (vfsassets_mount_t *)_data;

#ifdef _DEBUG
  debug(DEBUG_TRACE, "VFS", "vfs_local_stat \"%s\"", path);
#endif

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return NULL;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);

#ifdef _DEBUG
  debug(DEBUG_TRACE, "VFS", "aux \"%s\"", aux);
#endif

  if (sys_stat(aux, &st) == 0) {
    if (st.mode & (SYS_IFREG | SYS_IFDIR)) {
      xmemset(ent, 0, sizeof(vfs_ent_t));
      ent->type = (st.mode & SYS_IFREG) ? VFS_FILE : VFS_DIR;
      ent->size = (uint32_t)st.size;
      ent->atime = st.atime;
      ent->mtime = st.mtime;
      ent->ctime = st.ctime;
      r = ent;
    }
  } else {
    debug_errno("VFS", "sys_stat(\"%s\")", aux);
  }

  xfree(aux);

  return r;
}

static uint32_t vfs_local_seek(vfs_fpriv_t *fpriv, uint32_t pos, int fromend) {
  int whence = SYS_SEEK_SET;
  uint32_t r = -1;

  switch (fromend) {
    case -1: whence = SYS_SEEK_CUR; break;
    case  0: whence = SYS_SEEK_SET; break;
    case  1: whence = SYS_SEEK_END; break;
  }

  if (fpriv && fpriv->fd) {
    r = (uint32_t)sys_seek(fpriv->fd, (int64_t)(int32_t)pos, whence);
  }

  return r;
}

static int vfs_local_truncate(vfs_fpriv_t *fpriv, uint32_t offset) {
  int r = -1;

  if (fpriv && fpriv->fd) {
    r = sys_truncate(fpriv->fd, offset);
  }

  return r;
}

static vfs_fpriv_t *vfs_local_open(char *path, int mode, void *_data) {
  vfsassets_mount_t *data;
  vfs_fpriv_t *fpriv;
  char *aux;
  int fd;

  data = (vfsassets_mount_t *)_data;
  debug(DEBUG_TRACE, "VFS", "vfs_local_open \"%s\" mode 0x%04X", path, mode);

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return NULL;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);
  debug(DEBUG_TRACE, "VFS", "aux \"%s\"", aux);

  // vfs mode == sys mode
  if (mode & VFS_TRUNC) {
    fd = sys_create(aux, mode, 0644);
  } else {
    fd = sys_open(aux, mode);
  }
  debug(DEBUG_TRACE, "VFS", "open fd %d", fd);

  if (fd == -1) {
    debug_errno("VFS", "open(\"%s\", %d)", aux, mode);
    xfree(aux);
    return NULL;
  }

  xfree(aux);
  if ((fpriv = xcalloc(1, sizeof(vfs_fpriv_t))) == NULL) {
    sys_close(fd);
    return NULL;
  }

  fpriv->fd = fd;

  return fpriv;
}

static int vfs_local_rename(char *path1, char *path2, void *_data) {
  vfsassets_mount_t *data;
  char *aux1, *aux2;
  int r;

  data = (vfsassets_mount_t *)_data;

  if (vfs_local_checktype(path1, _data) == -1) {
    return -1;
  }

  if ((aux1 = xcalloc(1, VFS_PATH)) == NULL) {
    return -1;
  }

  if ((aux2 = xcalloc(1, VFS_PATH)) == NULL) {
    xfree(aux1);
    return -1;
  }

  sys_snprintf(aux1, VFS_PATH-1, "%s%s", data->local, path1);
  sys_snprintf(aux2, VFS_PATH-1, "%s%s", data->local, path2);

  r = sys_rename(aux1, aux2);
  xfree(aux2);
  xfree(aux1);

  return r;
}

static int vfs_local_unlink(char *path, void *_data) {
  vfsassets_mount_t *data;
  char *aux;
  int r;

  data = (vfsassets_mount_t *)_data;
  debug(DEBUG_TRACE, "VFS", "vfs_local_unlink \"%s\"", path);

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return -1;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);

  switch (vfs_local_checktype(path, _data)) {
    case VFS_FILE:
      if ((r = sys_unlink(aux)) == -1) {
        debug_errno("VFS", "unlink(\"%s\")", aux);
      }
      break;
    case VFS_DIR:
      if ((r = sys_rmdir(aux)) == -1) {
        debug_errno("VFS", "rmdir(\"%s\")", aux);
      }
      break;
    default:
      r = -1;
      break;
  }

  xfree(aux);

  return r;
}

static int vfs_local_mkdir(char *path, void *_data) {
  vfsassets_mount_t *data;
  char *aux;
  int r;

  data = (vfsassets_mount_t *)_data;
  debug(DEBUG_TRACE, "VFS", "vfs_local_mkdir \"%s\"", path);

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return -1;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);
  r = sys_mkdir(aux);
  xfree(aux);

  return r;
}

static int vfs_local_statfs(char *path, uint64_t *total, uint64_t *free, void *_data) {
  vfsassets_mount_t *data;
  sys_statfs_t sb;
  char *aux;
  int r;

  data = (vfsassets_mount_t *)_data;
  debug(DEBUG_TRACE, "VFS", "vfs_local_statfs \"%s\"", path);

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return -1;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);
  r = sys_statfs(aux, &sb);
  xfree(aux);

  if (r == 0) {
    *total = sb.total;
    *free = sb.free;
  }

  return r;
}

static void *vfs_local_loadlib(char *path, int *first_load, void *_data) {
  vfsassets_mount_t *data;
  char *aux;
  void *lib = NULL;

  data = (vfsassets_mount_t *)_data;
  debug(DEBUG_TRACE, "VFS", "vfs_local_loadlib \"%s\"", path);

  if ((aux = xcalloc(1, VFS_PATH)) == NULL) {
    return NULL;
  }

  sys_snprintf(aux, VFS_PATH-1, "%s%s", data->local, path);
  if (vfs_local_checktype(path, _data) == VFS_FILE) {
    lib = sys_lib_load(aux, first_load);
  }
  xfree(aux);

  return lib;
}
