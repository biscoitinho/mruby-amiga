/*
** amiga_errno.c - errno that matches what AmigaDOS said
**
** See Copyright Notice in mruby.h
**
** Some libnix calls fail without setting errno (opendir() of a missing
** directory, for one), so the program read whatever errno an earlier call
** had left: Dir.open("T:nothing") raised "Text file busy".  Linked with
** -Wl,--wrap for each call below, errno is cleared first, and a failure that
** leaves it unset gets the errno that matches dos.library's IoErr().
**
** open() also honours O_EXCL, which libnix ignores: File.open(f, "wx") on an
** existing file fails with EEXIST.
*/

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/dos.h>

static int
errno_from_ioerr(void)
{
  switch (IoErr()) {
  case ERROR_NO_FREE_STORE:          return ENOMEM;
  case ERROR_OBJECT_IN_USE:          return EBUSY;
  case ERROR_OBJECT_EXISTS:          return EEXIST;
  case ERROR_DIR_NOT_FOUND:
  case ERROR_OBJECT_NOT_FOUND:
  case ERROR_DEVICE_NOT_MOUNTED:     return ENOENT;
  case ERROR_BAD_STREAM_NAME:
  case ERROR_INVALID_COMPONENT_NAME: return EINVAL;
  case ERROR_INVALID_LOCK:           return EBADF;
  case ERROR_OBJECT_WRONG_TYPE:      return ENOTDIR;
  case ERROR_DISK_NOT_VALIDATED:
  case ERROR_DISK_WRITE_PROTECTED:
  case ERROR_WRITE_PROTECTED:        return EROFS;
  case ERROR_RENAME_ACROSS_DEVICES:  return EXDEV;
  case ERROR_DIRECTORY_NOT_EMPTY:    return ENOTEMPTY;
  case ERROR_DISK_FULL:              return ENOSPC;
  case ERROR_DELETE_PROTECTED:
  case ERROR_READ_PROTECTED:         return EACCES;
  case ERROR_NOT_A_DOS_DISK:
  case ERROR_NO_DISK:                return ENODEV;
  case ERROR_SEEK_ERROR:             return EINVAL;
  case 0:                            return ENOENT;
  default:                           return EIO;
  }
}

#define FIX_ERRNO(failed) do { if ((failed) && errno == 0) errno = errno_from_ioerr(); } while (0)

/* exists, as far as AmigaDOS can tell */
static int
path_exists(const char *path)
{
  BPTR lock = Lock((STRPTR)path, SHARED_LOCK);
  if (lock) {
    UnLock(lock);
    return 1;
  }
  return IoErr() == ERROR_OBJECT_IN_USE;
}

int __real_open(const char *, int, ...);
DIR *__real_opendir(const char *);
int __real_mkdir(const char *, mode_t);
int __real_rmdir(const char *);
int __real_chdir(const char *);
int __real_unlink(const char *);
int __real_rename(const char *, const char *);
int __real_stat(const char *, struct stat *);
int __real_lstat(const char *, struct stat *);
ssize_t __real_readlink(const char *, char *, size_t);

int
__wrap_open(const char *path, int flags, ...)
{
  int mode = 0, fd;

  if (flags & O_CREAT) {
    va_list ap;
    va_start(ap, flags);
    mode = va_arg(ap, int);
    va_end(ap);
    if ((flags & O_EXCL) && path_exists(path)) {
      errno = EEXIST;
      return -1;
    }
  }
  errno = 0;
  fd = __real_open(path, flags, mode);
  FIX_ERRNO(fd < 0);
  return fd;
}

DIR *
__wrap_opendir(const char *path)
{
  DIR *d;
  errno = 0;
  d = __real_opendir(path);
  FIX_ERRNO(d == NULL);
  return d;
}

#define WRAP1(name)                                     \
  int __wrap_##name(const char *path)                   \
  {                                                     \
    int r;                                              \
    errno = 0;                                          \
    r = __real_##name(path);                            \
    FIX_ERRNO(r < 0);                                   \
    return r;                                           \
  }

WRAP1(rmdir)
WRAP1(chdir)
WRAP1(unlink)

int
__wrap_mkdir(const char *path, mode_t mode)
{
  int r;
  errno = 0;
  r = __real_mkdir(path, mode);
  FIX_ERRNO(r < 0);
  return r;
}

int
__wrap_rename(const char *from, const char *to)
{
  int r;
  errno = 0;
  r = __real_rename(from, to);
  FIX_ERRNO(r < 0);
  return r;
}

int
__wrap_stat(const char *path, struct stat *st)
{
  int r;
  errno = 0;
  r = __real_stat(path, st);
  FIX_ERRNO(r < 0);
  return r;
}

int
__wrap_lstat(const char *path, struct stat *st)
{
  int r;
  errno = 0;
  r = __real_lstat(path, st);
  FIX_ERRNO(r < 0);
  return r;
}

ssize_t
__wrap_readlink(const char *path, char *buf, size_t size)
{
  ssize_t r;
  errno = 0;
  r = __real_readlink(path, buf, size);
  if (r < 0) {
    /* POSIX: EINVAL for something that exists but is no link */
    if (path_exists(path)) errno = EINVAL;
    else FIX_ERRNO(1);
  }
  return r;
}
