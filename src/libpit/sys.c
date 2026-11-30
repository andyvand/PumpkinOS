#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#if defined(WINDOWS)
#include <winsock2.h>
#include <ws2ipdef.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <winnls.h>
#include <wchar.h>
#include <io.h>
#include <stdio.h>

#ifdef __MINGW32__
#include <sys/stat.h>
#endif

#ifdef _MSC_VER
#include "../winpthreads/misc.h"
#endif

#ifndef _WIN32_WCE
#include <dbghelp.h>
#else
#include <process.h>
#endif

#define _WINSOCK2API_
#include <stdio.h>

#include <time.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>

#ifndef _MSC_VER
#include <sys/time.h>
#endif

#elif defined(__GNUC__) || defined(__clang__)
#ifdef ANDROID
#ifndef SSIZE_MAX
#define SSIZE_MAX UINT32_MAX
#endif
#endif

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#define __USE_GNU
#ifndef DOS
#include <pthread.h>
#else
typedef uint32_t in_addr_t;

#ifndef SHUT_RD
#define SHUT_RD 0
#endif

#ifndef SHUT_WR
#define SHUT_WR 1
#endif
#endif
#undef __USE_GNU
#include <signal.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>
#include <fcntl.h>
#if !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
// the devkitA64 and pspdev newlibs ship termios.h without the sys/termios.h it includes
#include <termios.h>
#endif
#if !defined(KERNEL)
#include <dirent.h>
#endif

#ifdef ESP32
#include <esp_dlfcn.h>
#elif !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
#include <dlfcn.h>
#endif

#include <errno.h>
#if !defined(DOS) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
#include <sys/ioctl.h>
#endif
#include <sys/socket.h>
#if defined(SERENITY) || defined(ESP32) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
#include <sys/select.h>

#ifdef ESP32
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
#include <sys/statvfs.h>
#endif
#elif !defined(PS2) && !defined(PS3) && !defined(MACCLASSIC)
// (the ps2sdk newlib and PSL1GHT have no statvfs)
#include <sys/statvfs.h>
#endif
#else
#if !defined(DOS) && !defined(HAIKU) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
#include <sys/syscall.h>
#endif

#if defined(DARWIN)
#include <sys/mount.h>
#include <mach/mach_init.h>
#include <mach/thread_act.h>
#include <mach/mach_time.h>
#include <mach/task.h>
#else
#include <sys/vfs.h>
#endif
#endif

#include <sys/wait.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#ifndef PS3
#include <netinet/tcp.h>
#else
// (PSL1GHT has no netinet/tcp.h: the BSD value)
#define TCP_NODELAY 0x01
#endif
#include <netdb.h>
#ifdef PSP
// the pspsdk newlib glue has no getaddrinfo(): libpit supplies one (pspnet.c)
#include "pspnetdb.h"
#include <pspthreadman.h>
#endif
#if defined(GAMECUBE) || defined(WII)
// libogc declares getaddrinfo() but defines neither it nor gai_strerror()
// (libpit supplies both, gcnet.c), nor select() (gcnet.c, on top of its
// poll())
const char *gai_strerror(int errcode);
#endif
#ifdef PS2
// ps2sdk: the EE bus clock counter (timer.h, see sys_get_clock) and the
// gai_strerror() its netdb.h does not declare (libpit supplies it, ps2net.c)
extern unsigned long long GetTimerSystemTime(void);
const char *gai_strerror(int errcode);
// its lwIP is built without IPv6, so tcpip.h has no sockaddr_in6: this only
// lets the generic code compile (no IPv6 socket is ever created, see
// ipv4_only in sys_tcpip_fill_addr)
struct sockaddr_in6 {
  uint8_t sin6_len;
  sa_family_t sin6_family;
  in_port_t sin6_port;
  uint32_t sin6_flowinfo;
  struct in6_addr sin6_addr;
  uint32_t sin6_scope_id;
};
#endif
#ifdef PS3
// PSL1GHT: LV2 sockets (libnet). A socket is an LV2 socket number tagged
// with SOCKET_FD_MASK (0x40000000): read(), write() and close() pass such
// descriptors on to recv(), send() and closesocket(), but they are far
// beyond FD_SETSIZE, so select() / FD_SET cannot take them (the waits use
// poll(), which handles the mask), and there is no fcntl() (non-blocking
// mode is the SO_NBIO socket option). libnet is IPv4 only and has neither
// getaddrinfo() nor gai_strerror() (libpit supplies both, ps3net.c), nor
// sockaddr_in6 / sockaddr_storage (declared here only to let the generic
// code compile: no IPv6 socket is ever created, see ipv4_only in
// sys_tcpip_fill_addr).
#include <net/net.h>
#include <net/poll.h>
#include <lv2/systime.h>
#include <sys/systime.h>
struct in6_addr {
  uint8_t s6_addr[16];
};
struct sockaddr_in6 {
  uint8_t sin6_len;
  sa_family_t sin6_family;
  in_port_t sin6_port;
  uint32_t sin6_flowinfo;
  struct in6_addr sin6_addr;
  uint32_t sin6_scope_id;
};
struct sockaddr_storage {
  uint8_t ss_len;
  sa_family_t ss_family;
  uint8_t ss_data[126];
};
int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **res);
void freeaddrinfo(struct addrinfo *res);
const char *gai_strerror(int errcode);
#ifndef EAI_NONAME
#define EAI_NONAME  -2
#define EAI_FAMILY  -6
#define EAI_MEMORY  -10
#endif
#endif
#ifdef WIIU
// wut: nsysnet sockets are IPv4 only. Its sockaddr_storage is just 16 bytes
// (a sockaddr_in), too small for the sockaddr_in6 the generic code may
// write into it, and there is no sockaddr_in6 at all: a full size storage
// (renamed, the address family first as in wut's sockaddr) and an IPv6
// address are declared here only to let the generic code compile (no IPv6
// socket is ever created, see ipv4_only in sys_tcpip_fill_addr).
#define sockaddr_storage pit_sockaddr_storage
struct pit_sockaddr_storage {
  sa_family_t ss_family;
  uint8_t ss_data[126];
};
struct in6_addr {
  uint8_t s6_addr[16];
};
struct sockaddr_in6 {
  sa_family_t sin6_family;
  in_port_t sin6_port;
  uint32_t sin6_flowinfo;
  struct in6_addr sin6_addr;
  uint32_t sin6_scope_id;
};
#ifndef AF_INET6
#define AF_INET6 23
#endif
#endif
#if defined(HAIKU)
#include <OS.h>
#endif
#endif

#ifdef DOS
// DJGPP has neither struct timespec nor clock_gettime: emulate them with
// gettimeofday (wall clock) and uclock (high resolution monotonic clock)
#if 0
struct timespec {
  time_t tv_sec;
  long tv_nsec;
};
#endif
typedef int clockid_t;
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
#define CLOCK_MONOTONIC_RAW CLOCK_MONOTONIC
#define _POSIX_TIMERS 1

static int clock_gettime(clockid_t clockid, struct timespec *tp) {
  struct timeval tv;
  uclock_t uc;

  if (clockid == CLOCK_MONOTONIC) {
    uc = uclock();
    tp->tv_sec = uc / UCLOCKS_PER_SEC;
    tp->tv_nsec = (long)(((uc % UCLOCKS_PER_SEC) * 1000000000LL) / UCLOCKS_PER_SEC);
  } else {
    gettimeofday(&tv, NULL);
    tp->tv_sec = tv.tv_sec;
    tp->tv_nsec = tv.tv_usec * 1000L;
  }

  return 0;
}
#endif

#ifdef MACCLASSIC
// classic Mac OS (Retro68): the file, directory, clock and socket calls
// below go to the File Manager / MacTCP implementations in macsys.c and
// macnet.c (the newlib syscalls of Retro68 take HFS paths and have no
// directories, stat() or sockets)
#include "macsys.h"
#endif

#if defined(DARWIN)
#define SYS_C
#endif

#include "sys.h"
#include "thread.h"
#include "endianness.h"
#include "ptr.h"
#include "debug.h"

#if defined(KERNEL)
#include "ff.h"
#include "bcm2835.h"
#include "qsort.h"
#endif

#if defined(KERNEL) || defined(_WIN32_WCE)
#include "vsnprintf.h"
#include "vsscanf.h"
#endif

#define EN_US "en_US"

#ifndef S_ISREG
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#endif

#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#endif

#ifndef S_IWUSR 
#define S_IWUSR 0
#endif

#ifndef S_IRUSR
#define S_IRUSR 0
#endif

#ifdef ESP32
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#endif

#ifdef ANDROID
#include <errno.h>
#include <dirent.h>
#endif

struct sys_dir_t {
#if defined(WINDOWS)
  int first;
  HANDLE handle;
  WIN32_FIND_DATAA ffd;
  WIN32_FIND_DATAW ffdw;
  char buf[FILE_PATH];
#elif defined(KERNEL)
  DIR dir;
#else
  DIR *dir;
#endif
};

#if !defined(WINDOWS) && !defined(KERNEL)
#define closesocket(s) close(s)
#endif

#if defined(DOS)
#include <sys/fsext.h>

// Watt-32 sockets are DJGPP file system extension descriptors: everything
// else is a plain DOS file (or device), which never blocks and for which
// select() is unreliable (a file at EOF is reported as not ready)
static int dos_is_socket(int fd) {
  return fd >= 0 && __FSEXT_get_function(fd) != NULL;
}
#endif

#if defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
// The vitasdk newlib keeps files and SceNet sockets in one descriptor table,
// but select() and recv() only work on sockets. getsockopt() fails with
// EBADF on anything that is not a socket, which makes it a cheap test.
static int vita_is_socket(int fd) {
#if defined(PS3)
  // (LV2 sockets carry a tag bit, see the PSL1GHT notes above)
  return fd >= 0 && (fd & SOCKET_FD_MASK) != 0;
#else
  int type = 0;
  socklen_t len = sizeof(type);
#endif
#if defined(PS3)
#elif defined(PSP)
  // the pspsdk glue answers EBADF itself for anything that is not a socket,
  // whatever sceNetInet thinks of the option
  return fd >= 0 && (getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) == 0 || errno != EBADF);
#else
  return fd >= 0 && getsockopt(fd, SOL_SOCKET, SO_TYPE, &type, &len) == 0;
#endif
}
#endif

#if defined(SWITCH)
// largest socket read passed to the bsd service in one call (see sys_read_timeout)
#define SWITCH_SOCKET_CHUNK 16384
#endif

#if defined(ESP32)
static void sys_tmpfile_closed(int fd);
#endif

#ifdef ESP32
int64_t sys_get_thread_time_esp32(void) {
    TaskStatus_t taskStatus;
    
    // Verkrijg runtime statistieken voor de huidige task
    // De teller eenheid hangt af van de klokconfiguratie (vaak 10-100µs of CPU cycles)
    vTaskGetInfo(NULL, &taskStatus, pdTRUE, eDeleted);
    
    // ulRunTimeCounter is de totale tijd die de task heeft verbruikt
    return (int64_t)taskStatus.ulRunTimeCounter;
}
#endif

#ifndef ESP32
void sys_init(void) {
#if defined(WINDOWS)
  WORD version;
  WSADATA data;
  int err;

  version = MAKEWORD(2, 2);
  if ((err = WSAStartup(version, &data)) != 0) {
    debug(DEBUG_ERROR, "SYS", "WSAStartup error %d", err);
  }
#endif
}
#endif

#if defined(PS3)
// an LV2 socket cannot go into an fd_set (see the PSL1GHT notes above): the
// wait polls it instead, yielding to the other tasks in between like on the
// other consoles; events is POLLIN (readable) or POLLOUT (writable,
// connected); returns 1 when ready, 0 on timeout, -1 on error
static int socket_poll(int socket, uint32_t us, int events) {
  struct pollfd pfd;
  uint64_t t0, t;
  int n;

  t0 = sys_get_clock();
  for (;;) {
    pfd.fd = socket;
    pfd.events = events;
    pfd.revents = 0;
    n = poll(&pfd, 1, 0);
    if (n < 0) {
      debug_errno("SYS", "poll socket");
      return -1;
    }
    if (n > 0) {
      // a connection that failed is reported as an error (or a hang up)
      if (events == POLLOUT && (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))) return -1;
      return (pfd.revents & (events | POLLERR | POLLHUP)) ? 1 : 0;
    }
    if (us != ((uint32_t)-1)) {
      t = sys_get_clock();
      if ((uint64_t)(t - t0) >= us) return 0;
    }
    thread_yield(0);
    if (thread_must_end()) return 0;
    usleep(1000);
  }
}
#endif

#if !defined(KERNEL) && !defined(WINDOWS)
// puts a socket in non-blocking mode; returns 0 on success
static int socket_nonblock(int sock) {
#if defined(PS3)
  int one = 1;
  return setsockopt(sock, SOL_SOCKET, SO_NBIO, &one, sizeof(one)) == 0 ? 0 : -1;
#else
  return fcntl(sock, F_SETFL, O_NONBLOCK) == 0 ? 0 : -1;
#endif
}
#endif

#if !defined(KERNEL)
static int socket_select(int socket, uint32_t us, int nf) {
#if defined(PS3)
  return socket_poll(socket, us, POLLIN);
#else
#if defined(WINDOWS)
  TIMEVAL tv;
#else
  struct timeval tv;
#endif
  fd_set fds;
  int n, r;
#if defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  uint64_t t0, t;

  // cooperative threads: do not block in select() for the whole timeout
  // (the DJGPP select busy-polls and nothing else would run), poll the
  // socket and yield to the other tasks in between (same on the Vita, where
  // the threads are the same coroutines)
  t0 = sys_get_clock();
  for (;;) {
    FD_ZERO(&fds);
    FD_SET(socket, &fds);
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    n = select(nf ? (socket + 1) : 0, &fds, NULL, NULL, &tv);
    if (n != 0) break;
    if (us != ((uint32_t)-1)) {
      t = sys_get_clock();
      if ((uint64_t)(t - t0) >= us) break;
    }
    thread_yield(0);
    if (thread_must_end()) break;
    usleep(1000);
  }
#else
  FD_ZERO(&fds);
  FD_SET(socket, &fds);

  tv.tv_sec = us / 1000000;
  tv.tv_usec = us % 1000000;
  n = select(nf ? (socket + 1) : 0, &fds, NULL, NULL, us == ((uint32_t)-1) ? NULL : &tv);
#endif

  if (n == -1) {
    r = (errno == EINTR) ? 0 : -1; // a SIGCHLD can cause EINTR and it should not terminate the main thread wainting on its DGRAM socket
    debug_errno("SYS", "select socket");
  } else if (n == 0 || !FD_ISSET(socket, &fds)) {
    r = 0;
  } else {
    r = 1;
  }

  return r;
#endif
}
#endif

#if defined(KERNEL)
#define TAG_FD "SYS_FD"

#define fd_lock(fd) ptr_lock(fd, TAG_FD)
#define fd_unlock(fd) ptr_unlock(fd, TAG_FD)
#define fd_free(fd) ptr_free(fd, TAG_FD)

#define FD_FILE   1

#define MAX_FNAME 16

typedef struct {
  char *tag;
  int type;
  FIL fil;
  char name[MAX_FNAME];
} fd_t;

static void fd_destructor(void *p) {
  fd_t *f;

  f = (fd_t *)p;

  if (f) {
    debug(DEBUG_INFO, "SYS", "fd_destructor type=%d f=%p", f->type, f);

    switch (f->type) {
      case FD_FILE:
        f_close(&f->fil);
        break;
    }
    sys_free(f);
  }
}

static int fd_open(int type, FIL *fil, char *name) {
  fd_t *f;
  int fd;

  if ((f = sys_calloc(1, sizeof(fd_t))) == NULL) {
    return -1;
  }

  f->tag = TAG_FD;
  f->type = type;
  sys_memcpy(&f->fil, fil, sizeof(FIL));
  sys_strncpy(f->name, name, MAX_FNAME-1);

  if ((fd = ptr_new(f, fd_destructor)) == -1) {
    f_close(&f->fil);
    sys_free(f);
    return -1;
  }
  debug(DEBUG_INFO, "SYS", "fd_open type=%d ptr=%d f=%p", type, fd, f);

  return fd;
}

static int fd_read_timeout(fd_t *f, unsigned char *buf, int n, int *nread, uint32_t us) {
  UINT br;
  int r = -1;

  *nread = 0;

  switch (f->type) {
    case FD_FILE:
      if (f_read(&f->fil, buf, n, &br) == FR_OK) {
        *nread = br;
        r = 1;
      }
      break;
  }

  return r;
}

static int fd_write(fd_t *f, uint8_t *buf, int n) {
  UINT bw;
  int r = -1;

  switch (f->type) {
    case FD_FILE:
      if (f_write(&f->fil, buf, n, &bw) == FR_OK) {
        r = n;
      }
      break;
  }

  return r;
}
#endif

#if defined(WINDOWS)
#define TAG_FD "SYS_FD"

#define FD_FILE   1
#define FD_PIPE   2
#define FD_SERIAL 3
#define FD_SOCKET 4

#define MAXBUF 65536

typedef uint32_t in_addr_t;

typedef struct {
  char *tag;
  int type;
  HANDLE handle;
  OVERLAPPED ovlr;
  OVERLAPPED ovlw;
  int socket;
  int waiting;
  uint8_t buf[MAXBUF];
} fd_t;

// On Windows a descriptor is not the ptr id itself but a small index into
// fd_table (which holds the ptr id): ptr ids grow without bound, and a
// descriptor must fit in a sys_fdset_t (0 .. FDSET_SIZE-1) for
// sys_select_fds() / NetLibSelect() to work.
static volatile LONG fd_table[FDSET_SIZE];

static int fd_alloc(int id) {
  int i;

  for (i = 1; i < FDSET_SIZE; i++) {
    if (InterlockedCompareExchange(&fd_table[i], id, 0) == 0) {
      return i;
    }
  }

  debug(DEBUG_ERROR, "SYS", "max descriptors reached");
  return -1;
}

static int fd_id(int fd) {
  int id = 0;

  if (fd > 0 && fd < FDSET_SIZE) {
    id = fd_table[fd];
  }

  if (id == 0) {
    debug(DEBUG_ERROR, "SYS", "invalid descriptor %d", fd);
  }

  return id;
}

static fd_t *fd_lock(int fd) {
  int id;

  if ((id = fd_id(fd)) == 0) {
    return NULL;
  }

  return (fd_t *)ptr_lock(id, TAG_FD);
}

static void fd_unlock(int fd) {
  int id;

  if ((id = fd_id(fd)) != 0) {
    ptr_unlock(id, TAG_FD);
  }
}

static int fd_free(int fd) {
  LONG id;

  if (fd <= 0 || fd >= FDSET_SIZE) {
    debug(DEBUG_ERROR, "SYS", "invalid descriptor %d", fd);
    return -1;
  }

  if ((id = InterlockedExchange(&fd_table[fd], 0)) == 0) {
    debug(DEBUG_ERROR, "SYS", "invalid descriptor %d", fd);
    return -1;
  }

  return ptr_free(id, TAG_FD);
}

static void fd_destructor(void *p) {
  fd_t *f;

  f = (fd_t *)p;

  if (f) {
    debug(DEBUG_INFO, "SYS", "fd_destructor type=%d f=%p", f->type, f);

    switch (f->type) {
      case FD_FILE:
      case FD_PIPE:
      case FD_SERIAL:
        if (f->ovlr.hEvent) CloseHandle(f->ovlr.hEvent);
        if (f->ovlw.hEvent) CloseHandle(f->ovlw.hEvent);
        CloseHandle(f->handle);
        break;
      case FD_SOCKET:
        closesocket(f->socket);
        break;
    }
    sys_free(f);
  }
}

static int fd_open(int type, HANDLE handle, HANDLE eventr, HANDLE eventw, int socket) {
  fd_t *f;
  int fd, id;

  if ((f = sys_calloc(1, sizeof(fd_t))) == NULL) {
    return -1;
  }

  f->tag = TAG_FD;
  f->type = type;
  f->handle = handle;
  f->ovlr.hEvent = eventr;
  f->ovlw.hEvent = eventw;
  f->socket = socket;

  if ((id = ptr_new(f, fd_destructor)) == -1) {
    if (f->ovlr.hEvent) CloseHandle(f->ovlr.hEvent);
    if (f->ovlw.hEvent) CloseHandle(f->ovlw.hEvent);
    if (f->handle) CloseHandle(f->handle);
    if (f->socket != -1) closesocket(f->socket);
    sys_free(f);
    return -1;
  }

  if ((fd = fd_alloc(id)) == -1) {
    // the destructor closes the handles and frees f
    ptr_free(id, TAG_FD);
    return -1;
  }
  debug(DEBUG_INFO, "SYS", "fd_open type=%d fd=%d ptr=%d f=%p", type, fd, id, f);

  return fd;
}

static int fd_read_timeout(fd_t *f, unsigned char *buf, int n, int *nread, uint32_t us) {
  DWORD nbread, ms;
  int nr, r;

  *nread = 0;

  if (f->type == FD_SOCKET) {
    if ((r = socket_select(f->socket, us, 0)) <= 0) {
      return r;
    }

    nr = recv(f->socket, (char *)buf, n, 0);
    if (nr == -1) {
      debug_errno("SYS", "recv");
      return -1;
    }
    *nread = nr;
    return 1;
  }

  if (n > MAXBUF) n = MAXBUF;

  // if not waiting for data to arrive
  if (!f->waiting) {
    // try to read
    // XXX if ReadFile uses ovrl, file pointer does not advance
    if (ReadFile(f->handle, f->buf, n, &nbread, f->type == FD_FILE ? NULL : &f->ovlr)) {
      // data was read, return immediatelly
      sys_memcpy(buf, f->buf, nbread);
      *nread = nbread;
      return nbread ? 1 : 0;
    }
    // data was not available
    if (GetLastError() != ERROR_IO_PENDING) {
      // if the cause was not ERROR_IO_PENDING, return error
      debug_errno("SYS", "ReadFile");
      return -1;
    }
    // set waiting flag
    f->waiting = 1;
  }

  // if waiting for data to arrive
  if (f->waiting) {
    ms = us / 1000;
    // wait at most ms milliseconds for data to arrive
    switch (WaitForSingleObject(f->ovlr.hEvent, ms)) {
      case WAIT_OBJECT_0:
        f->waiting = 0;
        // data is available, try to read it
        if (GetOverlappedResult(f->handle, &f->ovlr, &nbread, TRUE)) {
          ResetEvent(f->ovlr.hEvent);
          // success
          if (nbread) {
            sys_memcpy(buf, f->buf, nbread);
            *nread = nbread;
            return 1;
          } else {
            return 0;
          }
        } else {
          // error
          debug(DEBUG_ERROR, "SYS", "overlapped read error");
        }
        break;
      case WAIT_TIMEOUT:
        // data is not available after timeout expired, return 0
        return 0;
      default:
        debug(DEBUG_ERROR, "SYS", "read wait error");
        break;
    }
  }

  return -1;
}

static int fd_write(fd_t *f, uint8_t *buf, int n) {
  DWORD written;
  int r = -1;

  switch (f->type) {
    case FD_FILE:
    case FD_PIPE:
      if (WriteFile(f->handle, buf, n, &written, NULL)) {
        r = written;
      } else {
        debug_errno("SYS", "WriteFile");
      }
      break;
    case FD_SERIAL:
      if (n > MAXBUF) n = MAXBUF;
      sys_memcpy(f->buf, buf, n);
      if (WriteFile(f->handle, f->buf, n, &written, &f->ovlw)) {
        r = written;
      } else {
        if (GetLastError() != ERROR_IO_PENDING) {
          debug_errno("SYS", "WriteFile");
        } else {
          switch (WaitForSingleObject(f->ovlw.hEvent, INFINITE)) {
            case WAIT_OBJECT_0:
              if (GetOverlappedResult(f->handle, &f->ovlw, &written, TRUE)) {
                ResetEvent(f->ovlw.hEvent);
                r = written;
              } else {
                debug(DEBUG_ERROR, "SYS", "overlapped write error");
              }
              break;
            case WAIT_TIMEOUT:
              break;
            default:
              debug(DEBUG_ERROR, "SYS", "write wait error");
              break;
          }
        }
      }
      break;
    case FD_SOCKET:
      if ((r = send(f->socket, (char *)buf, n, 0)) == -1) {
        debug_errno("SYS", "send");
      }
      break;
  }

  return r;
}
#endif

void sys_usleep(uint32_t us) {
#if defined(KERNEL) && defined(RPI)
  bcm2835_delayMicroseconds(us);
#elif defined(WINDOWS)
  Sleep(us / 1000 + (us % 1000 ? 1 : 0));
#elif defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  // cooperative threads: a sleeping task gives the other tasks a turn,
  // long sleeps are sliced so that they keep getting turns
  uint64_t t0, t;

  thread_yield(0);
  if (us <= 1000) {
    usleep(us);
    return;
  }
  t0 = sys_get_clock();
  for (;;) {
    t = sys_get_clock();
    if ((uint64_t)(t - t0) >= us) break;
    usleep(1000);
    thread_yield(0);
  }
#else
  usleep(us);
#endif
}

int sys_setenv(char *name, char *value) {
#if defined(_WIN32_WCE) // Use the registry for windows CE
	WCHAR szBuf[MAX_PATH];
	WCHAR nameW[MAX_PATH];
	WCHAR valueW[MAX_PATH];
	HKEY hKey = NULL;
	DWORD dwType = REG_SZ;
	DWORD dwSize = sizeof(szBuf);
	DWORD dwDisp = 0;
#if __STDC_WANT_SECURE_LIB__
	size_t valuelen = 0;
	size_t namelen = 0;
	mbstowcs_s(&namelen, nameW, MAX_PATH, name, MAX_PATH);
	mbstowcs_s(&valuelen, valueW, MAX_PATH, value, MAX_PATH);
#else
	mbstowcs(nameW, name, MAX_PATH);
	mbstowcs(valueW, value, MAX_PATH);
#endif

	if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"Software\\PumpkinOS", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
	  RegSetValueExW(HKEY_LOCAL_MACHINE, nameW, 0, dwType, (LPBYTE)valueW, dwSize);
  	  RegCloseKey(hKey);
	} else {
	  if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, L"Software\\PumpkinOS", 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &hKey, &dwDisp) == ERROR_SUCCESS) {
		RegSetValueExW(HKEY_LOCAL_MACHINE, nameW, 0, dwType, (LPBYTE)valueW, dwSize);
		RegCloseKey(hKey);
	  } else {
		return -1;
	  }
	}

	return 0;
#elif defined(KERNEL) || defined(WINDOWS)
	(void)name;
	(void)value;

	return 0;
#else
	return setenv(name, value, 1);
#endif
}

char *sys_getenv(char *name) {
#if defined(_WIN32_WCE) // Use the registry for windows CE
  WCHAR szBuf[MAX_PATH];
  WCHAR nameW[MAX_PATH];
  char value[MAX_PATH] = { 0 };
  HKEY hKey = NULL;
  DWORD dwType = REG_SZ;
  DWORD dwSize = sizeof(szBuf);
#if __STDC_WANT_SECURE_LIB__
  size_t namelen = 0;
#endif

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&namelen, nameW, MAX_PATH, name, strlen(name) + 1);
#else
  mbstowcs(nameW, name, MAX_PATH);
#endif

  if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"Software\\PumpkinOS", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
	if (RegQueryValueExW(hKey, nameW, NULL, &dwType, (LPBYTE)szBuf, &dwSize) == ERROR_SUCCESS) {
#if __STDC_WANT_SECURE_LIB__
      wcstombs_s(&namelen, value, MAX_PATH, szBuf, MAX_PATH);
#else
      wcstombs(value, szBuf, MAX_PATH);
#endif
	}

	RegCloseKey(hKey);
  }

  return sys_strdup(value);
#elif defined(KERNEL)
  return NULL;
#else
#if __STDC_WANT_SECURE_LIB__
  char *ret = NULL;
  size_t retsz = 0;
  _dupenv_s(&ret, &retsz, name);
  return ret;
#else
  return getenv(name);
#endif
#endif
}

/*
The name of a locale consists of language codes, character encoding, and the description of a selected variant.

A name starts with an ISO 639-1 lowercase two-letter language code, or an ISO 639-2 three-letter language code if the language has no two-letter code. For example, it is de for German, fr for French, and cel for Celtic. The code is followed for many but not all languages by an underscore _ and by an ISO 3166 uppercase two-letter country code. For example, this leads to de_CH for Swiss German, and fr_CA for a French-speaking system for a Canadian user likely to be located in Quebec.

Optionally, a dot . follows the name of the character encoding such as UTF-8, or ISO-8859-1, and the @ sign followed by the name of a variant. For example, the name en_IE.UTF-8@euro describes the setup for an English system for Ireland with UTF-8 character encoding, and the Euro as the currency symbol.
*/

int sys_country(char *country, int len) {
  int r = -1;

#if defined(_WIN32_WCE)
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
  // Windows CE gebruikt GetLocaleInfoW met LCTYPE LOCALE_SISO3166CTRYNAME
  WCHAR wBuf[4]; // ISO codes zijn 2 tekens + null
  if (GetLocaleInfoW(LOCALE_USER_DEFAULT, LOCALE_SISO3166CTRYNAME, wBuf, 4)) {
	  // Converteer Unicode naar MultiByte (char)
#if __STDC_WANT_SECURE_LIB__
	  wcstombs_s(&buflen, country, len, wBuf, 4);
#else
	  wcstombs(country, wBuf, len);
#endif
	  r = 0;
  }
#elif defined(WINDOWS)
  char buf[32];
  GEOID myGEO = GetUserGeoID(GEOCLASS_NATION);
  if (GetGeoInfoA(myGEO, GEO_ISO2, buf, sizeof(buf), 0)) {
    sys_strncpy(country, buf, len-1);
    r = 0;
  }
#else
  char *s, *p, buf[32];
  if ((s = sys_getenv("LANG")) != NULL) {
    sys_strncpy(buf, s, sizeof(buf)-1);
    if ((p = sys_strchr(buf, '.')) != NULL) {
      // "pt_BR.UTF-8" -> "pt_BR"
      *p = 0;
    }
    if (!sys_strcmp(buf, "C")) {
      sys_strncpy(buf, EN_US, sizeof(buf)-1);
    }
    if ((p = sys_strchr(buf, '_')) != NULL) {
      // "pt_BR" -> "BR"
      sys_strncpy(country, p+1, len-1);
      r = 0;
    }
  }
#endif

  return r;
}

int sys_language(char *language, int len) {
  int r = -1;

#if defined(WINDOWS)
  char buf[32];
  WCHAR wbuf[32];
  LCID lcid = GetUserDefaultLCID();
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
  if (GetLocaleInfoW(lcid, LOCALE_SISO639LANGNAME, wbuf, 32)) {
    // 2 letter country code
#if __STDC_WANT_SECURE_LIB__
	wcstombs_s(&buflen, buf, 32, wbuf, 32);
#else
	wcstombs(buf, wbuf, 32);
#endif
    sys_strncpy(language, buf, len-1);
    r = 0;
  } else if (GetLocaleInfoW(lcid, LOCALE_SISO639LANGNAME2, wbuf, 32)) {
    // 3 letter country code
#if __STDC_WANT_SECURE_LIB__
	wcstombs_s(&buflen, buf, 32, wbuf, 32);
#else
	wcstombs(buf, wbuf, 32);
#endif
	sys_strncpy(language, buf, len - 1);
    r = 0;
  }
#else
  char *s, *p, buf[32];
  if ((s = sys_getenv("LANG")) != NULL) {
    sys_strncpy(buf, s, sizeof(buf)-1);
    if ((p = sys_strchr(buf, '.')) != NULL) {
      // "pt_BR.UTF-8" -> "pt_BR"
      *p = 0;
    }
    if (!sys_strcmp(buf, "C")) {
      sys_strncpy(buf, EN_US, sizeof(buf)-1);
    }
    if ((p = sys_strchr(buf, '_')) != NULL) {
      // "pt_BR" -> "pt"
      *p = 0;
    }
    sys_strncpy(language, buf, len-1);
    r = 0;
  }
#endif

  return r;
}

uint32_t sys_get_pid(void) {
#if defined(KERNEL)
  return 0;
#elif defined(WINDOWS)
  return (uint32_t)GetCurrentProcessId();
#else
  return getpid();
#endif
}

uint32_t sys_get_tid(void) {
#if defined(WINDOWS)
  return (uint32_t)GetCurrentThreadId();
#endif
#if defined(DARWIN)
  uint64_t tid = 0;
  pthread_threadid_np(NULL, &tid); // NULL pakt de huidige thread
  return (uint32_t)tid;
#endif
#if defined(LINUX)
  return syscall(SYS_gettid);
#endif
#if defined(SERENITY)
  return gettid();
#endif
#if defined(EMSCRIPTEN)
  return 0;
#endif
#if defined(HAIKU)
  thread_id id = find_thread(NULL);
  return id;
#endif
#if defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return 0;
#endif
}

#if defined(ESP32_ERRNO)
#if (ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0))
int __THREAD_LOCAL_ERRNO errno = 0;
#endif
#endif

int sys_errno(void) {
#if defined(WINDOWS)
  int err;
  err = GetLastError();
  if (!err) err = WSAGetLastError();
  return err;
#elif defined(KERNEL)
  return 0;
#else
  return errno;
#endif
}

void sys_strerror(int err, char *msg, int len) {
#if defined(KERNEL)
  msg[0] = 0;
#elif defined(WINDOWS)
  int i;
  WCHAR *wmsg = (WCHAR *)sys_malloc((len + 1) * sizeof(WCHAR));
#if __STDC_WANT_SECURE_LIB__
  size_t msglen = 0;
#endif

  msg[0] = 0;
  FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM, NULL, err, 0, wmsg, len-1, NULL);

#if __STDC_WANT_SECURE_LIB__
  wcstombs_s(&msglen, msg, len, wmsg, len);
#else
  wcstombs(msg, wmsg, len);
#endif

  for (i = 0; msg[i]; i++) {
    if (msg[i] == '\r' || msg[i] == '\n') msg[i] = ' ';
  }
  for (i--; i >= 0; i--) {
    if (msg[i] != ' ') break;
    msg[i] = 0;
  }
#else
  strerror_r(err, msg, len);
#endif
}

#if defined(WINDOWS)
static void normalize_path(const char *src, char *dst, int len) {
  int i;

  for (i = 0; src[i] && i < len-1; i++) {
    if (src[i] == '/') dst[i] = FILE_SEP;
    else dst[i] = src[i];
  }

  dst[i] = 0;
}
#endif

sys_dir_t *sys_opendir(const char *pathname) {
  sys_dir_t *dir;
#ifdef WINDOWS
  int len = 0;
  WCHAR wbuf[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
#endif
  if ((dir = sys_calloc(1, sizeof(sys_dir_t))) == NULL) {
    return NULL;
  }

#if defined(KERNEL)
  if (f_opendir(&dir->dir, pathname) != FR_OK) {
    debug_errno("SYS", "opendir(\"%s\")", pathname);
    sys_free(dir);
    dir = NULL;
  }
#elif defined(WINDOWS)
  normalize_path(pathname, dir->buf, FILE_PATH);

  len = (int)sys_strlen(dir->buf);

  if (len && dir->buf[len - 2] == FILE_SEP && dir->buf[len - 1] == FILE_SEP) {
    dir->buf[len - 1] = 0;
	len--;
  }

  if (len && dir->buf[len - 1] == FILE_SEP) {
    dir->buf[len] = '*';
    dir->buf[len+1] = 0;
  }
  dir->first = 1;
#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, FILE_PATH, dir->buf, FILE_PATH);
#else
  mbstowcs(wbuf, dir->buf, FILE_PATH);
#endif

  dir->handle = FindFirstFileW(wbuf, &dir->ffdw);
  if (dir->handle == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "FindFirstFile(\"%s\")", dir->buf);
    sys_free(dir);
    dir = NULL;
  }
#else
  dir->dir = opendir(pathname);
  if (dir->dir == NULL) {
    debug_errno("SYS", "opendir(\"%s\")", pathname);
    sys_free(dir);
    dir = NULL;
  }
#endif

  return dir;
}

int sys_readdir(sys_dir_t *dir, char *name, int len) {
#if defined(WINDOWS)
#if __STDC_WANT_SECURE_LIB__
  size_t namelen = 0;
#endif
  if (dir->first) {
    dir->first = 0;
  } else {
    if (!FindNextFileW(dir->handle, &dir->ffdw)) return -1;
  }
#if __STDC_WANT_SECURE_LIB__
  wcstombs_s(&namelen, name, len, dir->ffdw.cFileName, sizeof(dir->ffdw.cFileName) / sizeof(WCHAR));
#else
  wcstombs(name, dir->ffdw.cFileName, len);
#endif
#elif defined(KERNEL)
  FILINFO fno;
  if (f_readdir(&dir->dir, &fno) != FR_OK) {
    return -1;
  }
  if (fno.fname[0] == 0) {
    return -1;
  }
  sys_strncpy(name, fno.fname, len);
#else
  struct dirent *ent;
  errno = 0;
  if ((ent = readdir(dir->dir)) == NULL) {
#ifdef PS2
    // (the CD file system driver ends a listing with EPERM)
    if (errno && errno != EPERM) {
#else
    if (errno) {
#endif
      debug_errno("SYS", "readdir");
    }
    return -1;
  }
  sys_strncpy(name, ent->d_name, len);
#endif

  return 0;
}

#ifdef DOS
// Like sys_readdir but also returns whether the entry is a directory, taken
// from the DJGPP dirent d_type. This lets the caller avoid stat() while
// enumerating: on DOS stat() uses the same findfirst/findnext DTA as
// readdir(), so stat()ing each entry mid-loop corrupts the enumeration and
// truncates large directories.
int sys_readdir_isdir(sys_dir_t *dir, char *name, int len, int *isdir) {
  struct dirent *ent;
  errno = 0;
  if ((ent = readdir(dir->dir)) == NULL) {
    if (errno) debug_errno("SYS", "readdir");
    return -1;
  }
  sys_strncpy(name, ent->d_name, len);
  if (isdir) *isdir = (ent->d_type == DT_DIR) ? 1 : 0;
  return 0;
}
#endif

int sys_rewinddir(sys_dir_t *dir) {
  int r = -1;
#if defined(WINDOWS)
  WCHAR wbuf[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
#endif

  if (dir) {
#if defined(WINDOWS)
    if (dir->handle != INVALID_HANDLE_VALUE) {
      FindClose(dir->handle);
#if __STDC_WANT_SECURE_LIB__
	  mbstowcs_s(&buflen, wbuf, FILE_PATH, dir->buf, sizeof(dir->buf));
#else
	  mbstowcs(wbuf, dir->buf, sizeof(dir->buf));
#endif

      dir->handle = FindFirstFileW(wbuf, &dir->ffdw);
      if (dir->handle == INVALID_HANDLE_VALUE) {
        debug_errno("SYS", "FindFirstFile(\"%s\")", dir->buf);
      } else {
        dir->first = 1;
        r = 0;
      }
    }
#elif defined(LINUX) || defined(DARWIN)
    rewinddir(dir->dir);
    r = 0;
#endif
  }

  return r;
}

int sys_closedir(sys_dir_t *dir) {
  int r = -1;

  if (dir) {
#if defined(WINDOWS)
    FindClose(dir->handle);
    r = 0;
#elif defined(KERNEL)
    r = f_closedir(&dir->dir) == FR_OK ? 0 : -1;
#else
    r = closedir(dir->dir);
#endif
    sys_free(dir);
  }

  return r;
}

#ifdef _WIN32_WCE
char pathdir[FILE_PATH] = { 0 };
#endif

int sys_chdir(char *path) {
#ifdef _WIN32_WCE
	sys_strncpy(pathdir, path, FILE_PATH);
	return 0;
#else
	int r = -1;
	char buf[FILE_PATH];
#ifdef WINDOWS
#if __STDC_WANT_SECURE_LIB__
	size_t pathlen = FILE_PATH;
#endif
	WCHAR wpathdir[FILE_PATH];
	normalize_path(path, buf, FILE_PATH);

#if __STDC_WANT_SECURE_LIB__
	mbstowcs_s(&pathlen, wpathdir, FILE_PATH, buf, FILE_PATH);
#else
	mbstowcs(wpathdir, buf, FILE_PATH);
#endif
#endif

	if (path) {
#if defined(WINDOWS)
		r = (SetCurrentDirectoryW(wpathdir) == FALSE);

#if __STDC_WANT_SECURE_LIB__
		wcstombs_s(&pathlen, path, FILE_PATH, wpathdir, FILE_PATH);
#else
		wcstombs(path, wpathdir, FILE_PATH);
#endif
#elif defined(KERNEL)
		sys_strncpy(buf, path, FILE_PATH);
		r = f_chdir(buf) == FR_OK ? 0 : -1;
#else
		sys_strncpy(buf, path, FILE_PATH);
		r = chdir(buf);
#endif
}

#if defined(WINDOWS)
	return r ? -1 : 0;
#else
	return r;
#endif
#endif
}

int sys_getcwd(char *buf, int len) {
#ifdef _WIN32_WCE
	WCHAR szFullPath[FILE_PATH];
	WCHAR *lastBackslash = NULL;
#if __STDC_WANT_SECURE_LIB__
	size_t pathlen = FILE_PATH;
#endif

	if (pathdir[0] == 0) {
		GetModuleFileNameW(NULL, szFullPath, FILE_PATH);

		// Verwijder de filenaam om de map over te houden
		lastBackslash = wcsrchr(szFullPath, L'\\');
		if (lastBackslash) *lastBackslash = L'\0';

#if __STDC_WANT_SECURE_LIB__
		wcstombs_s(&pathlen, pathdir, FILE_PATH, szFullPath, FILE_PATH);
#else
		wcstombs(buf, pathdir, FILE_PATH);
#endif
	}

	sys_strncpy(buf, pathdir, len);

	return 0;
#else
#ifdef WINDOWS
	WCHAR szFullPath[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
	size_t pathlen = FILE_PATH;
#endif
	int r = 0;

	r = (GetCurrentDirectoryW(FILE_PATH, szFullPath) == 0);

#if __STDC_WANT_SECURE_LIB__
	wcstombs_s(&pathlen, buf, len, szFullPath, FILE_PATH);
#else
	wcstombs(buf, szFullPath, len);
#endif

	return r ? -1 : 0;
#else
	int r;

#if defined(KERNEL)
	r = f_getcwd(buf, len) == FR_OK;
#else
	r = getcwd(buf, len) ? 0 : -1;
#endif

	return r;
#endif
#endif
}

int sys_open(const char *pathname, int flags) {
  int r;

#if defined(WINDOWS)
  char buf[FILE_PATH];
  WCHAR wbuf[FILE_PATH];
  HANDLE handle;
  DWORD access = 0;
  DWORD disposition = OPEN_EXISTING;
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif

  if (flags & SYS_READ)  access |= GENERIC_READ;
  if (flags & SYS_WRITE) access |= GENERIC_WRITE;
  if (flags & SYS_TRUNC) disposition = CREATE_ALWAYS;

  normalize_path(pathname, buf, FILE_PATH);

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, FILE_PATH, buf, FILE_PATH);
#else
  mbstowcs(wbuf, buf, FILE_PATH);
#endif

  handle = CreateFileW(wbuf, access, 0, 0, disposition, FILE_ATTRIBUTE_NORMAL, 0);
  if (handle == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "sys_open CreateFile(\"%s\", 0x%08X)", buf, flags);
    return -1;
  }

  r = fd_open(FD_FILE, handle, NULL, NULL, -1);

#elif defined(KERNEL)
  FIL fil;
  BYTE fmode = 0;
  int rd, wr;

  rd = (flags & SYS_READ);
  wr = (flags & SYS_WRITE);

  if (rd && wr) fmode |= FA_READ | FA_WRITE;
  else if (rd)  fmode |= FA_READ;
  else if (wr)  fmode |= FA_WRITE;

  if ((r = f_open(&fil, pathname, fmode)) == -1) {
    debug(DEBUG_ERROR, "SYS", "f_open(\"%s\") failed", pathname);
    return -1;
  }

  r = fd_open(FD_FILE, &fil, (char *)pathname);

#else
  uint32_t f = 0;
  int rd, wr;

  rd = (flags & SYS_READ);
  wr = (flags & SYS_WRITE);

  if (rd && wr) f |= O_RDWR;
  else if (rd)  f |= O_RDONLY;
  else if (wr)  f |= O_WRONLY;
  if (flags & SYS_NONBLOCK) f |= O_NONBLOCK;
  if (flags & SYS_TRUNC)    f |= O_TRUNC;

  if ((r = open(pathname, f)) == -1) {
    debug_errno("SYS", "open(\"%s\")", pathname);
  }
#endif

  return r;
}

int sys_create(const char *pathname, int flags, uint32_t mode) {
  int r;

#if defined(WINDOWS)
  char buf[FILE_PATH];
  WCHAR wbuf[FILE_PATH];
  HANDLE handle;
  DWORD access = 0;
  DWORD disposition = CREATE_NEW;
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif

  if (flags & SYS_READ)  access |= GENERIC_READ;
  if (flags & SYS_WRITE) access |= GENERIC_WRITE;
  if (flags & SYS_TRUNC) disposition = CREATE_ALWAYS;

  normalize_path(pathname, buf, FILE_PATH);

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, FILE_PATH, buf, FILE_PATH);
#else
  mbstowcs(wbuf, buf, FILE_PATH);
#endif

  handle = CreateFileW(wbuf, access, 0, 0, disposition, FILE_ATTRIBUTE_NORMAL, 0);
  if (handle == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "sys_create CreateFile(\"%s\", 0x%08X)", buf, flags);
    return -1;
  }

  r = fd_open(FD_FILE, handle, NULL, NULL, -1);
#elif defined(KERNEL)

  FIL fil;
  BYTE fmode = FA_CREATE_ALWAYS;
  int rd, wr;

  rd = (flags & SYS_READ);
  wr = (flags & SYS_WRITE);

  if (rd && wr) fmode |= FA_READ | FA_WRITE;
  else if (rd)  fmode |= FA_READ;
  else if (wr)  fmode |= FA_WRITE;

  if ((r = f_open(&fil, pathname, fmode)) == -1) {
    debug(DEBUG_ERROR, "SYS", "f_open(\"%s\") failed", pathname);
    return -1;
  }

  r = fd_open(FD_FILE, &fil, (char *)pathname);

#else
  uint32_t f = O_CREAT;
  int rd, wr;

  rd = (flags & SYS_READ);
  wr = (flags & SYS_WRITE);

  if (rd && wr) f |= O_RDWR;
  else if (rd)  f |= O_RDONLY;
  else if (wr)  f |= O_WRONLY;
  if (flags & SYS_NONBLOCK) f |= O_NONBLOCK;
  if (flags & SYS_TRUNC)    f |= O_TRUNC;

  if ((r = open(pathname, f, mode)) == -1) {
    debug_errno("SYS", "open(\"%s\")", pathname);
  }
#endif

  return r;
}

// return -1: error
// return  0: fd is not set within tv
// return  1, fd is set
int sys_select(int fd, uint32_t us) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  fd_t *f;
#ifndef _WIN32_WCE
  DWORD available;
#endif
  int r = -1;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  switch (f->type) {
    case FD_FILE:
      r = 1;
      break;

    case FD_PIPE:
#ifdef _WIN32_WCE
	  /* WinCE pipes are emulated via sockets. Use socket_select. */
	  /* Note: f->handle must contain the SOCKET handle cast to HANDLE */
	  r = socket_select((SOCKET)f->handle, us, 0);
#else
	  if (PeekNamedPipe(f->handle, NULL, 0, NULL, &available, NULL)) {
        r = available > 0 ? 1 : 0;
        if (r == 0 && us > 0) {
#ifdef WINDOWS
	      Sleep(us / 1000 + (us % 1000 ? 1 : 0));
#else
          usleep(us); // XXX always sleeps for us microseconds
#endif
          if (PeekNamedPipe(f->handle, NULL, 0, NULL, &available, NULL)) {
            r = available > 0 ? 1 : 0;
          } else {
            debug_errno("SYS", "PeekNamedPipe (1)");
            r = -1;
          }
        }
      } else {
        debug_errno("SYS", "PeekNamedPipe (2)");
      }
#endif
	  break;

    case FD_SERIAL:
      // XXX
      debug(DEBUG_ERROR, "SYS", "select on serial not implemented");
      break;

    case FD_SOCKET:
      r = socket_select(f->socket, us, 0);
      break;
  }

  fd_unlock(fd);
  return r;
#elif defined(DOS)
  return dos_is_socket(fd) ? socket_select(fd, us, 1) : 1;
#elif defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  // newlib's select() only knows sockets; a plain file never blocks
  return vita_is_socket(fd) ? socket_select(fd, us, 1) : 1;
#else
  return socket_select(fd, us, 1);
#endif
}

void sys_fdclr(int n, sys_fdset_t *fds) {
  int slot = n / 32;
  int idx = n % 32;
  if (n < 0 || n >= FDSET_SIZE) return;
  fds->mask[slot] &= ~(1 << idx);
}

void sys_fdset(int n, sys_fdset_t *fds) {
  int slot = n / 32;
  int idx = n % 32;
  if (n < 0 || n >= FDSET_SIZE) return;
  fds->mask[slot] |= (1 << idx);
}

void sys_fdzero(sys_fdset_t *fds) {
  int slot;
  for (slot = 0; slot < 32; slot++) {
    fds->mask[slot] = 0;
  }
}

int sys_fdisset(int n, sys_fdset_t *fds) {
  int slot = n / 32;
  int idx = n % 32;
  if (n < 0 || n >= FDSET_SIZE) return 0;
  return (fds->mask[slot] & (1 << idx)) ? 1 : 0;
}

int sys_select_fds(int nfds, sys_fdset_t *readfds, sys_fdset_t *writefds, sys_fdset_t *exceptfds, sys_timeval_t *timeout) {
#if defined(KERNEL)
  return -1;
#else
  fd_set rfds, wfds, efds;
  int r, i, isset;
#if defined(WINDOWS)
  TIMEVAL tv;
  fd_t *f;
  int map[FDSET_SIZE];
  int s, count;
#else
  struct timeval tv;
#endif

  if (timeout) {
    tv.tv_sec = timeout->tv_sec;
    tv.tv_usec = timeout->tv_usec;
  }

#if defined(WINDOWS)
  for (i = 0; i < FDSET_SIZE; i++) {
    map[i] = 0;
  }
  nfds = 0;
  count = 0;
#endif

  if (readfds) {
    FD_ZERO(&rfds);
    for (i = 0; i < FDSET_SIZE; i++) {
      if (sys_fdisset(i, readfds)) {
#if defined(WINDOWS)
        if (i > 0 && (f = fd_lock(i)) != NULL) {
          if (f->type == FD_SOCKET) {
            FD_SET(f->socket, &rfds);
            map[i] = f->socket;
            count++;
          }
          fd_unlock(i);
        }
#else
        FD_SET(i, &rfds);
#endif
      }
    }
  }

  if (writefds) {
    FD_ZERO(&wfds);
    for (i = 0; i < FDSET_SIZE; i++) {
      if (sys_fdisset(i, writefds)) {
#if defined(WINDOWS)
        if (i > 0 && (f = fd_lock(i)) != NULL) {
          if (f->type == FD_SOCKET) {
            FD_SET(f->socket, &wfds);
            map[i] = f->socket;
            count++;
          }
          fd_unlock(i);
        }
#else
        FD_SET(i, &wfds);
#endif
      }
    }
  }

  if (exceptfds) {
    FD_ZERO(&efds);
    for (i = 0; i < FDSET_SIZE; i++) {
      if (sys_fdisset(i, exceptfds)) {
#if defined(WINDOWS)
        if (i > 0 && (f = fd_lock(i)) != NULL) {
          if (f->type == FD_SOCKET) {
            FD_SET(f->socket, &efds);
            map[i] = f->socket;
            count++;
          }
          fd_unlock(i);
        }
#else
        FD_SET(i, &efds);
#endif
      }
    }
  }

#if defined(WINDOWS)
  if (count == 0) {
    // Winsock select() fails with WSAEINVAL when no socket is given: just wait
    if (timeout) sys_usleep(timeout->tv_sec * 1000000 + timeout->tv_usec);
    r = 0;
  } else
#endif
  r = select(nfds, readfds ? &rfds : NULL, writefds ? &wfds : NULL, exceptfds ? &efds : NULL, timeout ? &tv : NULL);

  if (readfds) {
    sys_fdzero(readfds);
    for (i = 0; i < FDSET_SIZE; i++) {
#if defined(WINDOWS)
      s = map[i];
      isset = s > 0 && FD_ISSET(s, &rfds);
#else
      isset = FD_ISSET(i, &rfds);
#endif
      if (isset) {
        sys_fdset(i, readfds);
      } else {
        sys_fdclr(i, readfds);
      }
    }
  }

  if (writefds) {
    sys_fdzero(writefds);
    for (i = 0; i < FDSET_SIZE; i++) {
#if defined(WINDOWS)
      s = map[i];
      isset = s > 0 && FD_ISSET(s, &wfds);
#else
      isset = FD_ISSET(i, &wfds);
#endif
      if (isset) {
        sys_fdset(i, writefds);
      } else {
        sys_fdclr(i, writefds);
      }
    }
  }

  if (exceptfds) {
    sys_fdzero(exceptfds);
    for (i = 0; i < FDSET_SIZE; i++) {
#if defined(WINDOWS)
      s = map[i];
      isset = s > 0 && FD_ISSET(s, &efds);
#else
      isset = FD_ISSET(i, &efds);
#endif
      if (isset) {
        sys_fdset(i, exceptfds);
      } else {
        sys_fdclr(i, exceptfds);
      }
    }
  }

  return r;
#endif
}

// return -1: error
// return  0: nothing to read from fd
// return  1, nread = 0: nothing was read from fd
// return  1, nread > 0: read nread bytes from fd
int sys_read_timeout(int fd, uint8_t *buf, int len, int *nread, uint32_t us) {
  int r;
#if defined(WINDOWS)
  DWORD nbread;
  fd_t *f;
#endif

  *nread = 0;

#if defined(WINDOWS)
  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_FILE) {
    if (ReadFile(f->handle, buf, len, &nbread, NULL)) {
      *nread = nbread;
      r = 1;
    } else {
      r = -1;
    }
  } else {
    r = fd_read_timeout(f, buf, len, nread, us);
  }

  fd_unlock(fd);

  return r;

#elif defined(KERNEL)

  fd_t *f;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  r = fd_read_timeout(f, buf, len, nread, us);

  fd_unlock(fd);

  return r;

#else
  if ((r = sys_select(fd, us)) <= 0) {
    return r;
  }

#if defined(SWITCH)
  // Ryujinx (1.2) truncates the length of the bsd Recv/Read buffer to a
  // signed 16-bit value: a 64KB read returns 0 bytes (the connection looks
  // closed) and a 32KB read crashes the emulator. Real hardware does not
  // care. A socket is a stream and the callers loop anyway, so read it in
  // smaller pieces (OpenSSL does the same, which is why HTTPS worked).
  if (len > SWITCH_SOCKET_CHUNK && vita_is_socket(fd)) {
    len = SWITCH_SOCKET_CHUNK;
  }
#endif
  if ((r = read(fd, buf, len)) < 0) {
    debug_errno("SYS", "read");
    return r;
  }
  if (r > len) {
    // never trust a count larger than the buffer (a broken socket layer,
    // seen on the PSP with a corrupt import table): the callers would walk
    // past the buffer and corrupt memory
    debug(DEBUG_ERROR, "SYS", "read returned %d bytes for a %d bytes buffer", r, len);
    return -1;
  }

  *nread = r;
  return 1;
#endif
}

int sys_read(int fd, uint8_t *buf, int len) {
  int nread = 0, r;

  for (;;) {
    r = sys_read_timeout(fd, buf, len, &nread, 100000);
    if (r == -1) return -1;
    if (r > 0) break;
    if (nread >= len) break;
  }

  return nread ? nread : 0;
}

int sys_write(int fd, uint8_t *buf, int len) {
  int i;
#if defined(WINDOWS) || defined(KERNEL)
  fd_t *f;
#endif

  if (fd < 0) {
    debug(DEBUG_ERROR, "SYS", "write to fd %d", fd);
    return -1;
  }

  if (buf == NULL) {
    debug(DEBUG_ERROR, "SYS", "write NULL buffer");
    return -1;
  }

  if (len < 0) {
    debug(DEBUG_ERROR, "SYS", "write len %d", len);
    return -1;
  }

#if defined(WINDOWS) || defined(KERNEL)
  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  i = fd_write(f, buf, len);

  fd_unlock(fd);

#else
  int j, r;

  for (i = 0, j = 0; i < len && j < 20; j++) {
    r = write(fd, buf+i, len-i);

    if (r == -1) {
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        //debug(DEBUG_ERROR, "SYS", "write %d bytes to socket %d would block", len-i, fd);
        sys_usleep(1000);
        continue;
      }
      debug_errno("SYS", "write(%d, buf, %d)", fd, len-i);
      i = -1;
      break;
    }
    i += r;
  }
#endif

  if (i >= 0 && i < len) {
    debug(DEBUG_ERROR, "SYS", "write only %d/%d bytes", i, len);
  }

  return i;
}

int64_t sys_seek(int fd, int64_t offset, sys_seek_t whence) {
  int64_t r = -1;

#if defined(WINDOWS)
  fd_t *f;
  LONG high;
  DWORD method, pos;

  switch (whence) {
    case SYS_SEEK_SET: method = FILE_BEGIN;   break;
    case SYS_SEEK_CUR: method = FILE_CURRENT; break;
    case SYS_SEEK_END: method = FILE_END;     break;
    default: return -1;
  }

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_FILE) {
    high = offset >> 32;
    pos = (DWORD)SetFilePointer(f->handle, (LONG)offset, &high, method);
    if (pos != INVALID_SET_FILE_POINTER) {
       r = (((int64_t)high) << 32) | pos;
    } else {
      debug_errno("SYS", "SetFilePointer");
    }
  }

  fd_unlock(fd);

#elif defined(KERNEL)
  fd_t *f;
  int32_t pos;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  switch (whence) {
    case SYS_SEEK_SET: pos = offset; break;
    case SYS_SEEK_CUR: pos = f_tell(&f->fil) + offset; break;
    case SYS_SEEK_END: pos = f_size(&f->fil) - offset; break;
    default:
      fd_unlock(fd);
      return -1;
  }

  if (f->type == FD_FILE) {
    r = f_lseek(&f->fil, pos) == FR_OK ? pos : -1;
    if (r == -1) {
      debug(DEBUG_ERROR, "SYS", "f_lseek(%d) failed", pos);
    }
  }

  fd_unlock(fd);

#else
  switch (whence) {
    case SYS_SEEK_SET: r = lseek(fd, offset, SEEK_SET); break;
    case SYS_SEEK_CUR: r = lseek(fd, offset, SEEK_CUR); break;
    case SYS_SEEK_END: r = lseek(fd, offset, SEEK_END); break;
    default: return -1;
  }

  if (r == -1) {
    debug_errno("SYS", "lseek");
  }
#endif

  return r;
}

int sys_truncate(int fd, int64_t offset) {
  int64_t r = -1;

#if defined(WINDOWS)
  fd_t *f;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_FILE) {
    if (sys_seek(fd, offset, SYS_SEEK_SET) != -1) {
      r = SetEndOfFile(f->handle) ? 0 : -1;
    }
  }

  fd_unlock(fd);

#elif defined(KERNEL)
  fd_t *f;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_FILE) {
    r = f_truncate(&f->fil) == FR_OK ? 0 : -1;
  }

  fd_unlock(fd);
#else
  r = ftruncate(fd, offset);
#endif

  return (int)r;
}

int sys_pipe(int *fd) {
#if defined(WINDOWS) && !defined(_WIN32_WCE)
  HANDLE r, w;
  int fd0, fd1;

  if (!CreatePipe(&r, &w, NULL, 0)) {
    debug_errno("SYS", "CreatePipe");
    return -1;
  }

  if ((fd0 = fd_open(FD_PIPE, r, NULL, NULL, -1)) == -1) {
    CloseHandle(r);
    CloseHandle(w);
    return -1;
  }

  if ((fd1 = fd_open(FD_PIPE, w, NULL, NULL, -1)) == -1) {
    CloseHandle(r);
    CloseHandle(w);
    fd_free(fd0);
    return -1;
  }

  fd[0] = fd0;
  fd[1] = fd1;

  return 0;
#elif defined(_WIN32_WCE)
  SOCKET listener = INVALID_SOCKET;
  SOCKET r = INVALID_SOCKET;
  SOCKET w = INVALID_SOCKET;
  struct sockaddr_in addr;
  int addrlen = sizeof(addr);
  int fd0, fd1;

  // 1. Create a listener socket on loopback
  listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (listener == INVALID_SOCKET) return -1;

  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = 0; // Windows CE will assign an ephemeral port

  if (bind(listener, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) goto fail;
  if (listen(listener, 1) == SOCKET_ERROR) goto fail;

  // Get the port assigned by the OS
  getsockname(listener, (struct sockaddr*)&addr, &addrlen);

  // 2. Create the "Write" end and connect
  w = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (w == INVALID_SOCKET) goto fail;
  if (connect(w, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) goto fail;

  // 3. Accept on the listener to get the "Read" end
  r = accept(listener, (struct sockaddr*)&addr, &addrlen);
  if (r == INVALID_SOCKET) goto fail;

  // Listener is no longer needed
  closesocket(listener);

  // 4. Map sockets to your internal file descriptors
  // Assuming FD_PIPE or FD_SOCKET is compatible with your fd_open logic
  if ((fd0 = fd_open(FD_PIPE, (HANDLE)r, NULL, NULL, -1)) == -1) goto fail;

  if ((fd1 = fd_open(FD_PIPE, (HANDLE)w, NULL, NULL, -1)) == -1) {
    // Cleanup fd0 if fd1 fails
    fd_free(fd0);
    goto fail;
  }

  fd[0] = fd0;
  fd[1] = fd1;
  return 0;

fail:
  if (listener != INVALID_SOCKET) closesocket(listener);
  if (r != INVALID_SOCKET) closesocket(r);
  if (w != INVALID_SOCKET) closesocket(w);

  return -1;
#elif defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return -1;
#else
  if (socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == -1) {
    debug_errno("SYS", "socketpair");
    return -1;
  }

  return 0;
#endif
}

// return -1: error or client disconnected
// return  0: nothing to read from fd
// return  1, something to read from fd
int sys_peek(int fd) {
#if defined(KERNEL)
  return 0;
#else
#if defined(WINDOWS)
  fd_t *f;
#endif
  char buf;
  int r;

  if ((r = sys_select(fd, 0)) <= 0) {
    return r;
  }

#if defined(DOS)
  if (!dos_is_socket(fd)) {
    return r;
  }
#endif
#if defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  if (!vita_is_socket(fd)) {
    return r;
  }
#endif

#if defined(WINDOWS)
  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    if ((r = recv(f->socket, &buf, 1, MSG_PEEK)) < 0) {
      if (WSAGetLastError() == WSAEMSGSIZE) {
        // a datagram bigger than the buffer: there is something to read
        r = 1;
      } else {
        debug_errno("SYS", "recv");
      }
    }
  }

  fd_unlock(fd);
#else
  if ((r = recv(fd, &buf, 1, MSG_PEEK)) < 0) {
    debug_errno("SYS", "recv");
  }
#endif

  return r;
#endif
}

int sys_fstat(int fd, sys_stat_t *st) {
  int r = -1;

#if defined(WINDOWS)
  BY_HANDLE_FILE_INFORMATION info;
  fd_t *f;

  if (st) {
    sys_memset(st, 0, sizeof(sys_stat_t));

    if ((f = fd_lock(fd)) != NULL) {
      if (f->type == FD_FILE) {
        if (GetFileInformationByHandle(f->handle, &info)) {
          st->mode = SYS_IFREG;
          st->mode |= SYS_IRUSR;
          st->mode |= SYS_IWUSR;
          st->size = (((uint64_t)info.nFileSizeHigh) << 32) | info.nFileSizeLow;
          r = 0;
        }
      } else if (f->type == FD_FILE) {
        st->mode = SYS_IFDIR;
        r = 0;
      }
      fd_unlock(fd);
    }
  }

#elif defined(KERNEL)
  FILINFO fno;
  fd_t *f;

  if (st) {
    sys_memset(st, 0, sizeof(sys_stat_t));

    if ((f = fd_lock(fd)) != NULL) {
      if (f->type == FD_FILE) {
        if (f_stat(f->name, &fno) == FR_OK) {
          st->mode = SYS_IFREG;
          st->size = fno.fsize;
          r = 0;
        }
      }
      fd_unlock(fd);
    }
  }

#else
  struct stat sb;

  if (st) {
    if ((r = fstat(fd, &sb)) == 0) {
      st->mode = 0;
      if (S_ISREG(sb.st_mode)) st->mode |= SYS_IFREG;
      if (S_ISDIR(sb.st_mode)) st->mode |= SYS_IFDIR;
      if (sb.st_mode & S_IRUSR) st->mode |= SYS_IRUSR;
      if (sb.st_mode & S_IWUSR) st->mode |= SYS_IWUSR;

      st->size = sb.st_size;
      st->atime = sb.st_atime;
      st->mtime = sb.st_mtime;
      st->ctime = sb.st_ctime;
    } else {
      debug_errno("SYS", "fstat");
    }
  }
#endif

  return r;
}

#ifdef _WIN32_WCE
int __cdecl _stat64(_In_z_ const char * _Name, _Out_ struct _stat64 * _Stat);
#endif

int sys_stat(const char *pathname, sys_stat_t *st) {
  int r = -1;
  char buf[FILE_PATH];

  if (pathname && st) {
#if defined(KERNEL)
    FILINFO fno;

    sys_strncpy(buf, pathname, FILE_PATH);

    if (f_stat(buf, &fno) == FR_OK) {
      st->mode = 0;
      if (fno.fattrib & AM_DIR) st->mode |= SYS_IFDIR; else st->mode |= SYS_IFREG;
      st->size = fno.fsize;
      st->atime = 0;
      st->mtime = 0;
      st->ctime = 0;
      r = 0;
    } else {
      debug(DEBUG_ERROR, "SYS", "f_stat(\"%s\") failed", buf);
    }
#else

#if defined(WINDOWS)
	struct _stat64 sb;
	  
	normalize_path(pathname, buf, FILE_PATH);

	if (buf[strlen(buf) - 1] == FILE_SEP) {
	  buf[strlen(buf) - 1] = 0;
	}
#else
	struct stat sb;

    sys_strncpy(buf, pathname, FILE_PATH);
#endif

#ifdef WINDOWS
	if ((r = _stat64(buf, &sb)) == 0) {
#else
    if ((r = stat(buf, &sb)) == 0) {
#endif
#ifdef PS2
      // the memory card driver (mcman) answers getstat() for a path that
      // does not exist with success and a directory mode without the owner
      // bits (0260, a real entry always has 0777): check such an answer by
      // opening the directory
      if ((buf[0] == 'm' && buf[1] == 'c' && buf[3] == ':') && S_ISDIR(sb.st_mode) && (sb.st_mode & S_IRUSR) == 0) {
        DIR *dir;
        if ((dir = opendir(buf)) == NULL) {
          errno = ENOENT;
          return -1;
        }
        closedir(dir);
      }
      // the CD file system driver (cdfs.irx, a legacy ioman device) is not
      // reliable through getstat(): iomanX does not translate its mode bits
      // (a directory comes out as S_IRGRP, a file as S_IWGRP), and a path
      // that does not exist "succeeds" with the fields of the previous
      // lookup (the driver returns the boolean result of its search). Its
      // directory listings are right (dread() is translated), so the entry
      // is looked up in its parent directory instead.
      if (!strncmp(buf, "cdfs:", 5)) {
        char parent[FILE_PATH], name[FILE_PATH], *p;
        struct dirent *ent;
        DIR *dir;
        int found = 0, isdir = 0, len;

        sys_strncpy(parent, buf, FILE_PATH-1);
        parent[FILE_PATH-1] = 0;
        name[0] = 0;
        len = sys_strlen(parent);
        while (len > 6 && parent[len-1] == '/') parent[--len] = 0;
        if (len <= 6) {
          // the root of the disc ("cdfs:" or "cdfs:/")
          found = isdir = 1;
        } else {
          if ((p = sys_strrchr(parent, '/')) == NULL) p = &parent[4];  // "cdfs:NAME"
          sys_strncpy(name, p+1, FILE_PATH-1);
          name[FILE_PATH-1] = 0;
          *p = 0;
          if (parent[5] == 0) {
            // an entry of the root directory
            parent[5] = '/';
            parent[6] = 0;
          }
          if ((dir = opendir(parent)) != NULL) {
            while ((ent = readdir(dir)) != NULL) {
              if (!strcasecmp(ent->d_name, name)) {
                found = 1;
                isdir = ent->d_type == DT_DIR;
                break;
              }
            }
            closedir(dir);
          }
        }
        debug(DEBUG_TRACE, "SYS", "cdfs stat(\"%s\"): raw mode 0%o, parent \"%s\" name \"%s\" %s", buf, (int)sb.st_mode, parent, name, found ? (isdir ? "is a directory" : "is a file") : "not found");
        if (!found) {
          errno = ENOENT;
          return -1;
        }
        sb.st_mode = (isdir ? S_IFDIR : S_IFREG) | S_IRUSR;
        if (isdir) sb.st_size = 0;
      }
#endif
      st->mode = 0;
      if (S_ISREG(sb.st_mode)) st->mode |= SYS_IFREG;
      if (S_ISDIR(sb.st_mode)) st->mode |= SYS_IFDIR;
      if (sb.st_mode & S_IRUSR) st->mode |= SYS_IRUSR;
      if (sb.st_mode & S_IWUSR) st->mode |= SYS_IWUSR;

      st->size = sb.st_size;
      st->atime = sb.st_atime;
      st->mtime = sb.st_mtime;
      st->ctime = sb.st_ctime;
    } else {
#ifdef PS2
      if (errno != ENOENT || !strncmp(buf, "cdfs:", 5)) {
#else
      if (errno != ENOENT) {
#endif
        debug_errno("SYS", "stat(\"%s\")", buf);
      }
    }
  }
#endif

  return r;
}

int sys_statfs(const char *pathname, sys_statfs_t *st) {
  int r = -1;

#if defined(WINDOWS)
  char buf[FILE_PATH];
  WCHAR wbuf[FILE_PATH];
  ULARGE_INTEGER lpTotalNumberOfBytes;
  ULARGE_INTEGER lpTotalNumberOfFreeBytes;
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif

  normalize_path(pathname, buf, FILE_PATH);

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, FILE_PATH, buf, FILE_PATH);
#else
  mbstowcs(wbuf, buf, FILE_PATH);
#endif

  if (GetDiskFreeSpaceExW(wbuf, NULL, &lpTotalNumberOfBytes, &lpTotalNumberOfFreeBytes)) {
    st->total = lpTotalNumberOfBytes.QuadPart;
    st->free = lpTotalNumberOfFreeBytes.QuadPart;
    r = 0;
  }
#endif
#if defined(LINUX) || defined(EMSCRIPTEN) || defined(DARWIN)
  struct statfs sb;

  if (statfs(pathname, &sb) == 0) {
    st->total = sb.f_blocks * sb.f_bsize;
    st->free = sb.f_bfree * sb.f_bsize;
    r = 0;
  }
#endif
#if defined(SERENITY)
  struct statvfs sb;

  if (statvfs(pathname, &sb) == 0) {
    r = 0;
  }
#endif
#if defined(VITA) || defined(SWITCH) || defined(PSP) || defined(GAMECUBE) || defined(WII) || defined(WIIU)
  // (no statvfs on the PS2: sys_statfs fails there)
  struct statvfs sb;

  if (statvfs(pathname, &sb) == 0) {
    st->total = (uint64_t)sb.f_blocks * sb.f_frsize;
    st->free = (uint64_t)sb.f_bfree * sb.f_frsize;
    r = 0;
  }
#endif

  return r;
}

int sys_close(int fd) {
  int r = -1;

#if defined(WINDOWS) || defined(KERNEL)
  r = fd_free(fd);
#else
  if (fd != -1) {
    r = close(fd);
#if defined(ESP32)
    sys_tmpfile_closed(fd);
#endif
  }
#endif

  return r;
}

int sys_rename(const char *pathname1, const char *pathname2) {
  char buf1[FILE_PATH], buf2[FILE_PATH];
  int r;

#if defined(WINDOWS)
  normalize_path(pathname1, buf1, FILE_PATH);
  normalize_path(pathname2, buf2, FILE_PATH);
  r = rename(buf1, buf2);
#elif defined(KERNEL)
  sys_strncpy(buf1, pathname1, FILE_PATH);
  sys_strncpy(buf2, pathname2, FILE_PATH);
  r = f_rename(buf1, buf2) == FR_OK ? 0 : -1;
#else
  sys_strncpy(buf1, pathname1, FILE_PATH);
  sys_strncpy(buf2, pathname2, FILE_PATH);
  r = rename(buf1, buf2);
#endif

  if (r == -1) {
    debug_errno("SYS", "rename(\"%s\", \"%s\")", buf1, buf2);
  }

  return r;
}

int sys_unlink(const char *pathname) {
  char buf[FILE_PATH];
#if defined(WINDOWS)
  WCHAR wbuf[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
#endif
  int r;

#if defined(WINDOWS)
  normalize_path(pathname, buf, FILE_PATH);
#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, FILE_PATH, buf, FILE_PATH);
#else
  mbstowcs(wbuf, buf, FILE_PATH);
#endif

  r = (DeleteFileW(wbuf) == FALSE) ? -1 : 0;
  if (r == -1) {
    debug_errno("SYS", "unlink(\"%s\")", buf);
  }
#elif defined(KERNEL)
  sys_strncpy(buf, pathname, FILE_PATH);
  r = f_unlink(buf) == FR_OK ? 0 : -1;
  if (r == -1) {
    debug(DEBUG_ERROR, "SYS", "f_unlink(\"%s\") failed", buf);
  }
#else
  sys_strncpy(buf, pathname, FILE_PATH);
  r = unlink(buf);
  if (r == -1) {
    debug_errno("SYS", "unlink(\"%s\")", buf);
  }
#endif


  return r;
}

int sys_rmdir(const char *pathname) {
	char buf[FILE_PATH];
#ifdef WINDOWS
	WCHAR wbuf[FILE_PATH];
#endif
#if __STDC_WANT_SECURE_LIB__
	size_t buflen = FILE_PATH;
#endif
	int r;

#if defined(WINDOWS)
	normalize_path(pathname, buf, FILE_PATH);

#if __STDC_WANT_SECURE_LIB__
	mbstowcs_s(&buflen, wbuf, FILE_PATH, buf, FILE_PATH);
#else
	mbstowcs(wbuf, buf, FILE_PATH);
#endif

	r = (RemoveDirectoryW(wbuf) == FALSE) ? -1 : 0;
#elif defined(KERNEL)
	sys_strncpy(buf, pathname, FILE_PATH);
	r = f_rmdir(buf) == FR_OK ? 0 : -1;
#else
	sys_strncpy(buf, pathname, FILE_PATH);
	r = rmdir(buf);
#endif

	if (r == -1) {
		debug_errno("SYS", "rmdir(\"%s\")", buf);
	}

	return r;
}

int sys_mkdir(const char *pathname) {
  char buf[FILE_PATH];
  int r;

#if defined(WINDOWS)
  DWORD err;
  WCHAR wbuf[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif

  normalize_path(pathname, buf, FILE_PATH);
  
  if (buf[strlen(buf) - 1] == FILE_SEP) {
    buf[strlen(buf) - 1] = 0;
  }

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, sizeof(wbuf) / sizeof(WCHAR), buf, sizeof(buf));
#else
  mbstowcs(wbuf, buf, sizeof(buf));
#endif

  if (!CreateDirectoryW(wbuf, NULL)) {
    err = GetLastError();
    r = (err == ERROR_ALREADY_EXISTS) ? 0 : -1;
  } else {
    r = 0;
  }
  if (r == -1) {
    debug_errno("SYS", "mkdir(\"%s\")", buf);
  }
#elif defined(KERNEL)
  sys_strncpy(buf, pathname, FILE_PATH);
  r = f_mkdir(buf) == FR_OK ? 0 : -1;
  if (r == -1) {
    debug(DEBUG_ERROR, "SYS", "f_mkdir(\"%s\") failed", buf);
  }
#else
  sys_strncpy(buf, pathname, FILE_PATH);
  r = mkdir(buf, 0755);
  if (r == -1) {
    debug_errno("SYS", "mkdir(\"%s\")", buf);
  }
#endif

  return r;
}

int sys_serial_open(char *device, char *w, int baud) {
#if defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return -1;
#elif defined(WINDOWS)
  WCHAR *wbuf = (WCHAR *)sys_malloc((strlen(device) + 1) * sizeof(WCHAR));
  HANDLE handle, eventr, eventw;
  COMMTIMEOUTS timeouts;
  DCB dcb;
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif

  if ((eventr = CreateEvent(NULL, TRUE, FALSE, NULL)) == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "CreateEvent");
    return -1;
  }

  if ((eventw = CreateEvent(NULL, TRUE, FALSE, NULL)) == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "CreateEvent");
    CloseHandle(eventr);
    return -1;
  }

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, strlen(device), device, strlen(device) + 1);
#else
  mbstowcs(wbuf, device, strlen(device) + 1);
#endif

  if (wbuf != NULL) {
    handle = CreateFileW(wbuf, GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, 0);
    sys_free(wbuf);
  } else {
    handle = INVALID_HANDLE_VALUE;
  }

  if (handle == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "CreateFile");
    CloseHandle(eventr);
    CloseHandle(eventw);
    return -1;
  }

  sys_memset(&dcb, 0, sizeof(dcb));

  if (!GetCommState(handle, &dcb)) {
    debug_errno("SYS", "GetCommState");
    CloseHandle(eventr);
    CloseHandle(eventw);
    CloseHandle(handle);
    return -1;
  }

  dcb.DCBlength = sizeof(dcb);
  dcb.BaudRate = baud;
  dcb.fBinary = TRUE;
  dcb.fParity = TRUE;
  dcb.fOutxCtsFlow = FALSE;
  dcb.fOutxDsrFlow = FALSE;
  dcb.fDtrControl = DTR_CONTROL_DISABLE;
  dcb.fOutX = FALSE;
  dcb.fInX = FALSE;
  dcb.fNull = FALSE;
  dcb.fRtsControl = RTS_CONTROL_DISABLE;
  dcb.fAbortOnError = FALSE;

  switch (sys_tolower(w[0])) {
    case 'n': dcb.Parity = NOPARITY; break;
    case 'o': dcb.Parity = ODDPARITY; break;
    case 'e': dcb.Parity = EVENPARITY; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid parity %c", w[0]);
      return -1;
  }

  switch (w[1]) {
    case '5': dcb.ByteSize = 5; break;
    case '6': dcb.ByteSize = 6; break;
    case '7': dcb.ByteSize = 7; break;
    case '8': dcb.ByteSize = 8; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid w size %c", w[1]);
      return -1;
  }

  switch (w[2]) {
    case '1': dcb.StopBits = ONESTOPBIT; break;
    case '2': dcb.StopBits = TWOSTOPBITS; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid stop bits %c", w[2]);
      return -1;
  }

  if (!SetCommState(handle, &dcb)) {
    debug_errno("SYS", "SetCommState");
    CloseHandle(eventr);
    CloseHandle(eventw);
    CloseHandle(handle);
    return -1;
  }

  if (!GetCommTimeouts(handle, &timeouts)) {
    debug_errno("SYS", "GetCommTimeouts");
    CloseHandle(eventr);
    CloseHandle(eventw);
    CloseHandle(handle);
    return -1;
  }
  debug(DEBUG_INFO, "SYS", "read timeouts interval=%d, mult=%d, const=%d",
    (int32_t)timeouts.ReadIntervalTimeout, (int32_t)timeouts.ReadTotalTimeoutMultiplier, (int32_t)timeouts.ReadTotalTimeoutConstant);

  timeouts.ReadIntervalTimeout = MAXDWORD;
  timeouts.ReadTotalTimeoutMultiplier = MAXDWORD;
  timeouts.ReadTotalTimeoutConstant = 100;
  timeouts.WriteTotalTimeoutMultiplier = 0;
  timeouts.WriteTotalTimeoutConstant = 0;

  if (!SetCommTimeouts(handle, &timeouts)) {
    debug_errno("SYS", "SetCommTimeouts");
  }

  return fd_open(FD_SERIAL, handle, eventr, eventw, -1);
#else
  int serial;

  debug(DEBUG_INFO, "SYS", "trying to connect to device %s", device);

  if ((serial = open(device, O_RDWR | O_NONBLOCK)) == -1) {
    debug_errno("SYS", "open \"%s\"", device);
    return -1;
  }

  if (sys_serial_baud(serial, baud) == -1) {
    close(serial);
    return -1;
  }

  if (sys_serial_word(serial, w) == -1) {
    close(serial);
    return -1;
  }

  debug(DEBUG_INFO, "SYS", "fd %d connected to device %s at %d", serial, device, baud);

  return serial;
#endif
}

int sys_serial_baud(int serial, int baud) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  debug(DEBUG_ERROR, "SYS", "sys_serial_baud not implemented");
  return -1;
#else
  struct termios termios;

  switch (baud) {
    case     50: baud = B50; break;
    case     75: baud = B75; break;
    case    110: baud = B110; break;
    case    134: baud = B134; break;
    case    150: baud = B150; break;
    case    200: baud = B200; break;
    case    300: baud = B300; break;
    case    600: baud = B600; break;
    case   1200: baud = B1200; break;
    case   1800: baud = B1800; break;
    case   2400: baud = B2400; break;
    case   4800: baud = B4800; break;
    case   9600: baud = B9600; break;
    case  19200: baud = B19200; break;
    case  38400: baud = B38400; break;
    case  57600: baud = B57600; break;
#if defined(B115200)
    case 115200: baud = B115200; break;
#endif
#if defined(B230400)
    case 230400: baud = B230400; break;
#endif
#if defined(B460800)
    case 460800: baud = B460800; break;
#endif
#if defined(B921600)
    case 921600: baud = B921600; break;
#endif
#if defined(B1000000)
    case 1000000: baud = B1000000; break;
#endif
#if defined(B2000000)
    case 2000000: baud = B2000000; break;
#endif
#if defined(B3000000)
    case 3000000: baud = B3000000; break;
#endif
#if defined(B4000000)
    case 4000000: baud = B4000000; break;
#endif

    default:
      debug(DEBUG_ERROR, "SYS", "invalid baud rate %d", baud);
      return -1;
  }

  if (tcgetattr(serial, &termios) == -1) {
    debug_errno("SYS", "tcgetattr");
    return -1;
  }

  cfmakeraw(&termios);
  cfsetispeed(&termios, baud);
  cfsetospeed(&termios, baud);

  if (tcsetattr(serial, TCIOFLUSH | TCSANOW, &termios) == -1) {
    debug_errno("SYS", "tcsetattr");
    return -1;
  }

  return 0;
#endif
}

int sys_serial_word(int serial, char *w) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  debug(DEBUG_ERROR, "SYS", "sys_serial_word not implemented");
  return -1;
#else
  struct termios termios;
  int parity = 0, wordsize = 0, stopbits = 0;

  if (!w || sys_strlen(w) != 3) {
    debug(DEBUG_ERROR, "SYS", "invalid word specification");
    return 1;
  }

  switch (sys_tolower(w[0])) {
    case 'n': parity = 0; break;
    case 'o': parity = PARENB | PARODD; break;
    case 'e': parity = PARENB; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid parity %c", w[0]);
      return -1;
  }

  switch (w[1]) {
    case '5': wordsize = CS5; break;
    case '6': wordsize = CS6; break;
    case '7': wordsize = CS7; break;
    case '8': wordsize = CS8; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid word size %c", w[1]);
      return -1;
  }

  switch (w[2]) {
    case '1': stopbits = 0; break;
    case '2': stopbits = CSTOPB; break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid stop bits %c", w[2]);
      return -1;
  }

  if (tcgetattr(serial, &termios) == -1) {
    debug_errno("SYS", "tcgetattr");
    return -1;
  }

  termios.c_iflag = parity ? IGNPAR | INPCK | ISTRIP : 0;
  termios.c_oflag = 0;
  termios.c_lflag = 0;

  termios.c_cc[VEOF] = 1; // VMIN
  termios.c_cc[VEOL] = 0; // VTIME

  termios.c_cflag &= ~(CSIZE | PARENB | PARODD | CSTOPB);
  termios.c_cflag |= wordsize | parity | stopbits | CREAD;

  if (tcsetattr(serial, TCIOFLUSH | TCSANOW, &termios) == -1) {
    debug_errno("SYS", "tcsetattr");
    return -1;
  }

  return 0;
#endif
}

void *sys_tty_raw(int fd) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return NULL;
#else
  struct termios term;
  struct termios *orig;

  if ((orig = sys_calloc(1, sizeof(struct termios))) == NULL) {
    return NULL;
  }

  tcgetattr(fd, orig);
  tcgetattr(fd, &term);
  cfmakeraw(&term);
  term.c_lflag &= ~ECHO;
  tcsetattr(fd, TCIOFLUSH | TCSANOW, &term);

  return orig;
#endif
}

int sys_tty_restore(int fd, void *p) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return 0;
#else
  int r = -1;

  if (p) {
    r = tcsetattr(fd, TCIOFLUSH | TCSANOW, (struct termios *)p);
    sys_free(p);
  }

  return r;
#endif
}

int sys_termsize(int fd, int *cols, int *rows) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return -1;
#else
  struct winsize ws;
  int r = -1;

  if (ioctl(fd, TIOCGWINSZ, &ws) == 0) {
    *cols = ws.ws_col;
    *rows = ws.ws_row;
    r = 0;
  } else {
    debug_errno("SYS", "ioctl");
  }

  return r;
#endif
}

int sys_rand(void) {
  return rand();
}

void sys_srand(unsigned int seed) {
  /*return*/ srand(seed);
}

int sys_isatty(int fd) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return 0;
#else
  return isatty(fd);
#endif
}

int sys_daemonize(void) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return -1;
#else
  pid_t pid;

  // first fork to become a daemon
  if ((pid = fork()) == -1) {
    debug_errno("SYS", "fork");
    return -1;
  }

  if (pid) {
    // parent exits
    exit(0);
  }

  // child continues

  if (setsid() == -1) {
    debug_errno("SYS", "setsid");
    return -1;
  }

  // second fork to prevent a controlling tty
  if ((pid = fork()) == -1) {
    debug_errno("SYS", "fork");
    return -1;
  }

  if (pid) {
    // child exits
    exit(0);
  }

  // grand-child continues

  // close file descriptoes 0, 1, 2 (stdin, stdout and stderr)
  if (close(0) == -1 || close(1) == -1 || close(2) == -1) {
    debug_errno("SYS", "close");
    return -1;
  }

  // assign file descriptor 0
  if (open("/dev/null", O_RDONLY) == -1) {
    debug_errno("SYS", "open");
    return -1;
  }

  // assign file descriptor 1
  if (open("/dev/null", O_RDONLY) == -1) {
    debug_errno("SYS", "open");
    return -1;
  }

  // assign file descriptor 2
  if (open("/dev/null", O_RDONLY) == -1) {
    debug_errno("SYS", "open");
    return -1;
  }

  return 0;
#endif
}

#ifdef _WIN32_WCE
void GetSystemTimeAsFileTimeCE(LPFILETIME lpFileTime) {
	SYSTEMTIME st;
	// GetSystemTime is de standaard op CE
	GetSystemTime(&st);
	SystemTimeToFileTime(&st, lpFileTime);
}
#endif

static int my_clock_gettime(clockid_t clockid, struct timespec *tp) {
#if defined(KERNEL) && defined(RPI)
  uint64_t t = bcm2835_st_read();
  tp->tv_sec = t / 1000000;
  t = t % 1000000;;
  tp->tv_nsec = t * 1000;
  return 0;
#elif defined(WINDOWS)
  FILETIME tm;
  ULARGE_INTEGER ull;
  const unsigned __int64 UNIX_EPOCH_BIAS = 116444736000000000ULL;
  unsigned __int64 relative_100ns = 0;

#ifdef _WIN32_WCE
  GetSystemTimeAsFileTimeCE(&tm);
#else
  GetSystemTimePreciseAsFileTime(&tm);
#endif

  ull.LowPart = tm.dwLowDateTime;
  ull.HighPart = tm.dwHighDateTime;

  // 1. Adjust for the 134,774 day difference between epochs
  // 116,444,736,000,000,000 is the number of 100ns intervals 
  // between Jan 1, 1601 and Jan 1, 1970 UTC.
  relative_100ns = ull.QuadPart - UNIX_EPOCH_BIAS;

  // 2. Convert to seconds and nanoseconds
  tp->tv_sec = (time_t)(relative_100ns / 10000000ULL);          // 10^7 intervals/sec
  tp->tv_nsec = (long)((relative_100ns % 10000000ULL) * 100);  // 100ns to ns

  return 0;
#elif defined(ESP32)
  return clock_gettime(CLOCK_REALTIME, tp);
#elif defined(PS3)
  // PSL1GHT has no clock_gettime(): the LV2 wall clock (sys_time_get_current_time)
  u64 sec = 0, nsec = 0;
  (void)clockid;
  if (sysGetCurrentTime(&sec, &nsec) != 0) return -1;
  tp->tv_sec = (time_t)sec;
  tp->tv_nsec = (long)nsec;
  return 0;
#else
  return clock_gettime(clockid, tp);
#endif
}

uint64_t sys_time(void) {
#if defined(KERNEL) && defined(RPI)
  struct timespec t;
  my_clock_gettime(CLOCK_REALTIME, &t);
  return t.tv_sec;
#else
  time_t t;
  return time(&t);
#endif
}

#ifndef ESP32
#ifndef WINDOWS
#if _POSIX_TIMERS > 0 && !defined(PSP) && !defined(PS2)
static int64_t gettime(int type) {
  struct timespec tp;
  int64_t ts = -1;

  if (my_clock_gettime(type, &tp) == 0) {
    ts = ((int64_t)tp.tv_sec) * 1000000 + ((int64_t)tp.tv_nsec) / 1000;
  } else {
    debug_errno("SYS", "clock_gettime");
  }

  return ts;
}
#endif
#endif
#endif

int64_t sys_get_clock(void) {
  int64_t ts = -1;
#if defined(DARWIN)
  static mach_timebase_info_data_t info;
  uint64_t now = 0;
#endif

#if defined(WINDOWS)
  LARGE_INTEGER ticks_per_second, ticks;
  QueryPerformanceFrequency(&ticks_per_second);
  QueryPerformanceCounter(&ticks);
  ticks.QuadPart *= 1000000;
  ticks.QuadPart /= ticks_per_second.QuadPart;
  ts = ticks.QuadPart;
#elif defined(DARWIN)
    // macOS specifieke aanpak voor microseconden
  if (info.denom == 0) mach_timebase_info(&info);

  now = mach_absolute_time();
  // mach_absolute_time * numer / denom = nanoseconden
  // Deel door 1000 voor microseconden
  ts = (int64_t)((now * info.numer) / (info.denom * 1000));
#elif defined(ESP32)
  ts = esp_timer_get_time();
#elif defined(PSP)
  // microseconds since boot (clock_gettime() only knows the wall clock there)
  ts = (int64_t)sceKernelGetSystemTimeWide();
#elif defined(PS2)
  // the EE bus clock counter (147.456 MHz = 18432/125 ticks per microsecond)
  // since boot; clock_gettime() only knows the wall clock there too
  ts = (int64_t)((GetTimerSystemTime() * 125) / 18432);
#elif defined(PS3)
  // microseconds since boot (the LV2 system time)
  ts = (int64_t)sysGetSystemTime();
#elif defined(MACCLASSIC)
  // microseconds since startup (the Time Manager)
  ts = (int64_t)mac_microseconds();
#elif defined(EMSCRIPTEN) || defined(HAIKU) || defined(VITA) || defined(SWITCH) || defined(GAMECUBE) || defined(WII) || defined(WIIU)
  // (libogc and wut: the time base counter since boot)
  ts = gettime(CLOCK_MONOTONIC);
#else
#if _POSIX_TIMERS > 0
  ts = gettime(CLOCK_MONOTONIC_RAW);
#else
  debug(DEBUG_ERROR, "SYS", "clock_gettime is not implemented");
#endif
#endif

  return ts;
}

int sys_get_clock_ts(sys_timespec_t *ts) {
  struct timespec t;
  int r;

#ifdef WINDOWS
  r = my_clock_gettime(CLOCK_REALTIME, &t);
#else
#ifdef DARWIN
  r = my_clock_gettime(CLOCK_REALTIME, &t);
#else
#if defined(ESP32) || defined(PS3) || defined(MACCLASSIC)
  r = my_clock_gettime(CLOCK_REALTIME, &t);
#else
#if _POSIX_TIMERS > 0
  r = my_clock_gettime(CLOCK_REALTIME, &t);
#else
  debug(DEBUG_ERROR, "SYS", "clock_gettime is not implemented");
  r = -1;
#endif
#endif
#endif
#endif

  ts->tv_sec = t.tv_sec;
  ts->tv_nsec = t.tv_nsec;

  return r;
}

int64_t sys_get_process_time(void) {
  int64_t ts = -1;
#if defined(DARWIN)
  struct task_thread_times_info thread_info_data;
  mach_msg_type_number_t count = 0;
#endif

#if defined(WINDOWS)
  FILETIME creationTime, exitTime, kernelTime, userTime;
  if (GetProcessTimes(GetCurrentProcess(), &creationTime, &exitTime, &kernelTime, &userTime)) {
    ts = ((((int64_t)userTime.dwHighDateTime) << 32) | userTime.dwLowDateTime) / 10;
  } else {
    debug(DEBUG_ERROR, "SYS", "GetProcessTimes failed");
  }
#elif defined(DARWIN)
    // Gebruik Mach task_info voor CPU-gebruik van het huidige proces
  count = TASK_THREAD_TIMES_INFO_COUNT;

  if (task_info(mach_task_self(), TASK_THREAD_TIMES_INFO, (task_info_t)&thread_info_data, &count) == KERN_SUCCESS) {
    // Combineer user-time en system-time naar microseconden
    ts = ((int64_t)thread_info_data.user_time.seconds * 1000000) + thread_info_data.user_time.microseconds;
    // Optioneel: voeg kernel-time toe als je de totale CPU-tijd wilt (zoals Linux vaak doet)
    // ts += ((int64_t)thread_info_data.system_time.seconds * 1000000) + thread_info_data.system_time.microseconds;
  }
#elif defined(ESP32)
  ts = esp_timer_get_time();
#elif defined(LINUX)
  ts = gettime(CLOCK_PROCESS_CPUTIME_ID);
#else
  debug(DEBUG_ERROR, "SYS", "CLOCK_PROCESS_CPUTIME_ID is not implemented");
#endif

  return ts;
}

int64_t sys_get_thread_time(void) {
  int64_t ts = -1;
#if defined(DARWIN)
  thread_basic_info_data_t info;
  mach_msg_type_number_t count = 0;
#endif

#if defined(WINDOWS)
  FILETIME creationTime, exitTime, kernelTime, userTime;
  if (GetThreadTimes(GetCurrentThread(), &creationTime, &exitTime, &kernelTime, &userTime)) {
    ts = ((((int64_t)userTime.dwHighDateTime) << 32) | userTime.dwLowDateTime) / 10;
  } else {
    debug(DEBUG_ERROR, "SYS", "GetThreadTimes failed");
  }
#else
#if defined(DARWIN)
  // macOS specifieke thread CPU-tijd
  count = THREAD_BASIC_INFO_COUNT;
    
  if (thread_info(mach_thread_self(), THREAD_BASIC_INFO, (thread_info_t)&info, &count) == KERN_SUCCESS) {
    // Omzetting naar microseconden (user_time)
    ts = ((int64_t)info.user_time.seconds * 1000000) + info.user_time.microseconds;
    // Voeg eventueel info.system_time toe voor totale CPU belasting
  }
#else
#if defined(LINUX)
  ts = gettime(CLOCK_THREAD_CPUTIME_ID);
#elif defined(ESP32)
  ts = sys_get_thread_time_esp32();
#else
  debug(DEBUG_ERROR, "SYS", "CLOCK_THREAD_CPUTIME_ID is not implemented");
#endif
#endif
#endif

  return ts;
}

int sys_set_thread_name(char *name) {
#if defined(DARWIN)
  pthread_setname_np(name);
#else
#if defined(LINUX) || defined(ESP32)
#if defined(LINUX) && !defined pthread_setname_np
  extern int pthread_setname_np (pthread_t __target_thread, const char *__name);
#endif
  pthread_setname_np(pthread_self(), name);
#endif
#endif

  return 0;
}

#if !defined(WINDOWS) && !defined(KERNEL) && !defined(DOS) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
static void sys_set_signals(int op) {
  sigset_t set;

  sigemptyset(&set);
  sigaddset(&set, SIGINT);
  sigaddset(&set, SIGTERM);
  sigaddset(&set, SIGQUIT);
#ifndef DOS
  sigaddset(&set, SIGTTIN);
  sigaddset(&set, SIGTTOU);
  sigaddset(&set, SIGCHLD);
#endif
  sigaddset(&set, SIGUSR1);
  sigaddset(&set, SIGUSR2);

  pthread_sigmask(op, &set, NULL);
}
#endif

void sys_block_signals(void) {
#if !defined(WINDOWS) && !defined(KERNEL) && !defined(DOS) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
  sys_set_signals(SIG_BLOCK);
#endif
}

void sys_unblock_signals(void) {
#if !defined(WINDOWS) && !defined(KERNEL) && !defined(DOS) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
  sys_set_signals(SIG_UNBLOCK);
#endif
}

void sys_install_handler(int signum, void (*handler)(int)) {
#if !defined(KERNEL)

#if defined(WINDOWS) || defined(ESP32)
#ifdef ESP32
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(6, 0, 0)
  signal(signum, handler);
#endif
#else
  signal(signum, handler);
#endif
#else
#if defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  // no signals on the Vita
#elif !defined(ESP32)
  struct sigaction action;
  sys_memset(&action, 0, sizeof(action));
  action.sa_handler = handler;
  sigaction(signum, &action, NULL);
#endif
#endif
#endif
}

void sys_wait(int *status) {
#if !defined(WINDOWS) && !defined(KERNEL) && !defined(ESP32) && !defined(VITA) && !defined(SWITCH) && !defined(PSP) && !defined(PS2) && !defined(GAMECUBE) && !defined(WII) && !defined(PS3) && !defined(WIIU) && !defined(MACCLASSIC)
  wait(status);
#endif
}

void *sys_lib_load(char *libname, int *first_load) {
  void *lib;
#if defined(WINDOWS)
  char buf[FILE_PATH];
  WCHAR wbuf[FILE_PATH];
  int len;
#if __STDC_WANT_SECURE_LIB__
  size_t buflen = 0;
#endif
#endif

  *first_load = 0;

#if defined(KERNEL) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  // no dynamic loading (on the Vita everything is linked statically)
  return NULL;
#elif defined(WINDOWS)
  normalize_path(libname, buf, FILE_PATH-1);
  len = (int)sys_strlen(buf);
  if (sys_strstr(buf, ".dll") == NULL && sys_strchr(buf, '.') == NULL && FILE_PATH-len > 5) {
    sys_strcat(buf, ".dll");
  }

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&buflen, wbuf, sizeof(wbuf) / sizeof(WCHAR), buf, sizeof(buf));
#else
  mbstowcs(wbuf, buf, sizeof(buf));
#endif

  // check if library is already loaded
  lib = (void *)GetModuleHandleW(wbuf);

  if (lib == NULL) {
    // not loaded yet: load it
    lib = (void *)LoadLibraryW(wbuf);

    if (lib != NULL) {
      debug(DEBUG_INFO, "SYS", "library %s loaded", buf);
      *first_load = 1;
    } else {
      debug_errno("SYS", "LoadLibrary \"%s\" failed", buf);
    }
  } else {
    // already loaded
    debug(DEBUG_INFO, "SYS", "library %s already loaded", buf);
  }
#else
  char buf[FILE_PATH];
  int len;

  sys_strncpy(buf, libname, FILE_PATH-1);
  len = sys_strlen(buf);
#ifdef DARWIN
  if (sys_strstr(buf, ".dylib") == NULL && sys_strchr(buf, '.') == NULL && FILE_PATH-len > 7) {
    sys_strcat(buf, ".dylib");
  }
#else
  if (sys_strstr(buf, ".so") == NULL && sys_strchr(buf, '.') == NULL && FILE_PATH-len > 4) {
    sys_strcat(buf, ".so");
  }
#endif

  // check if library is already loaded
  dlerror();

/* XXX RTLD_NODELETE can cause problems since global variables are not reinitialized
#if defined(RTLD)_NODELETE
#define NODELETE RTLD_NODELETE
#else
#define NODELETE 0
#endif
*/
#define NODELETE 0

#if defined(ESP32)
  lib = dlopen(buf, RTLD_LAZY);

  if (lib == NULL) {
    debug(DEBUG_ERROR, "SYS", "dlopen \"%s\"", dlerror());
  }
#else
#if defined(RTLD_NOLOAD)
  lib = dlopen(buf, RTLD_NOW | RTLD_NOLOAD);
#else
  lib = NULL;
#endif

  if (lib == NULL) {
    // not loaded yet: load it
    dlerror();
    lib = dlopen(buf, RTLD_NOW | NODELETE);

    if (lib != NULL) {
      debug(DEBUG_INFO, "SYS", "library %s loaded", buf);
      *first_load = 1;
    } else {
      debug(DEBUG_ERROR, "SYS", "dlopen \"%s\"", dlerror());
    }
  } else {
    // already loaded
    debug(DEBUG_INFO, "SYS", "library %s already loaded", buf);
  }
#endif
#endif

  return lib;
}

void *sys_lib_defsymbol(void *lib, char *name, int mandatory) {
  void *sym;

#if defined(KERNEL) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  sym = NULL;
#elif defined(WINDOWS)
#if defined(_WIN32_WCE) && !defined(REGULAR_GETPROCADDRESS)
  WCHAR wname[FILE_PATH];
#if __STDC_WANT_SECURE_LIB__
  size_t namelen = 0;
#endif

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&namelen, wname, FILE_PATH, name, strlen(name) + 1);
#else
  mbstowcs(wname, name, FILE_PATH);
#endif

  sym = (void *)GetProcAddressW((HMODULE)lib, wname);
#elif defined(REGULAR_GETPROCADDRESS) && defined(_WIN32_WCE)
  sym = (void *)GetProcAddressA((HMODULE)lib, name);
#else
  sym = (void *)GetProcAddress((HMODULE)lib, name);
#endif

  if (sym == NULL && mandatory) {
    debug_errno("SYS", "GetProcAddress \"%s\"", name);
  }
#else
  dlerror();
  sym = dlsym(lib, name);

#if defined(DOS)
  // DJGPP: a DXE3 module's export table holds the COFF symbol names, with the
  // leading underscore the compiler adds to C symbols, and dlsym() looks the
  // name up verbatim: "PilotMain" is exported as "_PilotMain".
  if (sym == NULL) {
    char uname[FILE_PATH];
    sys_snprintf(uname, sizeof(uname), "_%s", name);
    dlerror();
    sym = dlsym(lib, uname);
  }
#endif

  if (sym == NULL && mandatory) {
    debug(DEBUG_ERROR, "SYS", "dlsym \"%s\"", dlerror());
  }
#endif

  return sym;
}

int sys_lib_close(void *lib) {
#if defined(KERNEL) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return 0;
#elif defined(WINDOWS)
  return FreeLibrary((HMODULE)lib);
#else
  return dlclose(lib);
#endif
}

void sys_exit(int r) {
#if !defined(ANDROID) && !defined(KERNEL)
  exit(r);
#endif
}

void sys_set_finish(int status) {
  debug(DEBUG_INFO, "SYS", "received finish request %d", status);
  thread_set_status(status);
  thread_set_flags(FLAG_FINISH);
}

#if !defined(KERNEL)

static const char *sys_inet_ntop(int af, const void *a0, char *s, uint32_t l) {
  const unsigned char *a = a0;
  int i, j, max, best;
  char buf[100];

  switch (af) {
  case AF_INET:
	if (sys_snprintf(s, (sys_size_t)l, "%d.%d.%d.%d", (int)a[0], (int)a[1], (int)a[2], (int)a[3]) < (int)l)
      return s;
    break;
  case AF_INET6:
    if (sys_memcmp(a, "\0\0\0\0\0\0\0\0\0\0\377\377", 12))
      sys_snprintf(buf, sizeof buf,
        "%x:%x:%x:%x:%x:%x:%x:%x",
        256*a[0]+a[1],256*a[2]+a[3],
        256*a[4]+a[5],256*a[6]+a[7],
        256*a[8]+a[9],256*a[10]+a[11],
        256*a[12]+a[13],256*a[14]+a[15]);
    else
      sys_snprintf(buf, sizeof buf,
        "%x:%x:%x:%x:%x:%x:%d.%d.%d.%d",
        256*a[0]+a[1],256*a[2]+a[3],
        256*a[4]+a[5],256*a[6]+a[7],
        256*a[8]+a[9],256*a[10]+a[11],
        a[12],a[13],a[14],a[15]);
    // Replace longest /(^0|:)[:0]{2,}/ with "::"
    for (i=best=0, max=2; buf[i]; i++) {
      if (i && buf[i] != ':') continue;
      j = (int)sys_strspn(buf+i, ":0");
      if (j>max) best=i, max=j;
    }
    if (max>3) {
      buf[best] = buf[best+1] = ':';
      sys_memmove(buf+best+2, buf+best+max, i-best-max+1);
    }
    if (sys_strlen(buf) < l) {
      sys_strcpy(s, buf);
      return s;
    }
    break;
  default:
    errno = EAFNOSUPPORT;
    return 0;
  }
  errno = ENOSPC;
  return 0;
}

static int hexval(unsigned int c) {
  if (c-'0'<10) return c-'0';
  c |= 32;
  if (c-'a'<6) return c-'a'+10;
  return -1;
}

static int sys_inet_pton(int af, const char *s, void *a0) {
  uint16_t ip[8];
  unsigned char *a = a0;
  int i, j, v, d, brk=-1, need_v4=0;

  if (af==AF_INET) {
    for (i=0; i<4; i++) {
      for (v=j=0; j<3 && sys_isdigit(s[j]); j++)
        v = 10*v + s[j]-'0';
      if (j==0 || (j>1 && s[0]=='0') || v>255) return 0;
      a[i] = v;
      if (s[j]==0 && i==3) return 1;
      if (s[j]!='.') return 0;
      s += j+1;
    }
    return 0;
  } else if (af!=AF_INET6) {
    errno = EAFNOSUPPORT;
    return -1;
  }

  if (*s==':' && *++s!=':') return 0;

  for (i=0; ; i++) {
    if (s[0]==':' && brk<0) {
      brk=i;
      ip[i&7]=0;
      if (!*++s) break;
      if (i==7) return 0;
      continue;
    }
    for (v=j=0; j<4 && (d=hexval(s[j]))>=0; j++)
      v=16*v+d;
    if (j==0) return 0;
    ip[i&7] = v;
    if (!s[j] && (brk>=0 || i==7)) break;
    if (i==7) return 0;
    if (s[j]!=':') {
      if (s[j]!='.' || (i<6 && brk<0)) return 0;
      need_v4=1;
      i++;
      ip[i&7]=0;
      break;
    }
    s += j+1;
  }
  if (brk>=0) {
    sys_memmove(ip+brk+7-i, ip+brk, 2*(i+1-brk));
    for (j=0; j<7-i; j++) ip[brk+j] = 0;
  }
  for (j=0; j<8; j++) {
    *a++ = ip[j]>>8;
    *a++ = (unsigned char)ip[j];
  }
  if (need_v4 && sys_inet_pton(AF_INET, (void *)s, a-4) <= 0) return 0;
  return 1;
}

static int __inet_aton(const char *s0, struct in_addr *dest) {
  const char *s = s0;
  unsigned char *d = (void *)dest;
  unsigned long a[4] = { 0 };
  char *z;
  int i;

  for (i=0; i<4; i++) {
    a[i] = sys_strtoul(s, &z, 0);
    if (z==s || (*z && *z != '.') || !sys_isdigit(*s))
      return 0;
    if (!*z) break;
    s=z+1;
  }
  if (i==4) return 0;
  switch (i) {
  case 0:
    a[1] = a[0] & 0xffffff;
    a[0] >>= 24;
    a[2] = a[1] & 0xffff;
    a[1] >>= 16;
    a[3] = a[2] & 0xff;
    a[2] >>= 8;
    break;
  case 1:
    a[2] = a[1] & 0xffff;
    a[1] >>= 16;
    a[3] = a[2] & 0xff;
    a[2] >>= 8;
    break;
  case 2:
    a[3] = a[2] & 0xff;
    a[2] >>= 8;
    break;
  }
  for (i=0; i<4; i++) {
    if (a[i] > 255) return 0;
    d[i] = (unsigned char)a[i];
  }
  return 1;
}

static in_addr_t sys_inet_addr(const char *p) {
  struct in_addr a;
  if (!__inet_aton(p, &a)) return -1;
  return a.s_addr;
}

static char *sys_inet_ntoa(struct in_addr in) {
  static char buf[16];
  unsigned char *a = (void *)&in;
  sys_snprintf(buf, sizeof buf, "%d.%d.%d.%d", a[0], a[1], a[2], a[3]);
  return buf;
}

static int sys_tcpip_fill_addr(struct sockaddr_storage *a, char *host, int port, int *len, int ipv4_only) {
  struct sockaddr_in *addr;
  struct sockaddr_in6 *addr6;
  struct addrinfo hints, *res, *pr;
  char name[256], *s;
  in_addr_t ip;
  int i, r = -1;

  sys_memset((char *)a, 0, sizeof(struct sockaddr_storage));

#if defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  // Watt-32 (DOS) and SceNet (Vita) have no IPv6 transport: never pick an
  // IPv6 address for a host name (the connect would fail or hang, e.g.
  // https://en.wikipedia.org)
  ipv4_only = 1;
#endif

  if (sys_strchr(host, ':') != NULL) {
    // ipv6 numeric address
    addr6 = (struct sockaddr_in6 *)a;
    sys_memset((char *)addr6, 0, sizeof(struct sockaddr_in6));
    if ((r = sys_inet_pton(AF_INET6, host, &(addr6->sin6_addr))) != 1) {
      if (r == 0) {
        debug(DEBUG_ERROR, "SYS", "invalid ipv6 address %s", host);
      } else {
        debug_errno("SYS", "inet_pton");
      }
      r = -1;
    } else {
      addr6->sin6_family = AF_INET6;
      addr6->sin6_port = sys_htobe16(port);
      //__be32 sin6_flowinfo;
      //addr6->sin6_scope_id = htonl(0x20);
      *len = sizeof(struct sockaddr_in6);
      r = 1;
    }

  } else if (host[0] && !isalpha((int)host[sys_strlen(host)-1])) {
    // ipv4 numeric address
    addr = (struct sockaddr_in *)a;
    sys_memset((char *)addr, 0, sizeof(struct sockaddr_in));
    if ((ip = sys_inet_addr(host)) == INADDR_NONE && sys_strcmp(host, "255.255.255.255")) {
      debug(DEBUG_ERROR, "SYS", "invalid ipv4 address %s", host);
    }
    addr->sin_family = AF_INET;
    addr->sin_addr.s_addr = ip;
    addr->sin_port = sys_htobe16(port);
    *len = sizeof(struct sockaddr_in);
    r = 0;

  } else {
    // host name
    sys_memset((char *)&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = ipv4_only ? AF_INET : AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    if ((r = getaddrinfo(host, NULL, &hints, &res)) != 0) {
#ifdef ESP32
      debug(DEBUG_ERROR, "SYS", "getaddrinfo %s error \"%d\"", host, r);
#else
      debug(DEBUG_ERROR, "SYS", "getaddrinfo %s error \"%s\"", host, gai_strerror(r));
#endif
      r = -1;

    } else {
      for (pr = res, i = 0, r = -1; pr && r == -1; pr = pr->ai_next, i++) {
        switch (pr->ai_family) {
          case AF_INET:
            addr = (struct sockaddr_in *)a;
            sys_memcpy(addr, pr->ai_addr, pr->ai_addrlen);
            s = sys_inet_ntoa(addr->sin_addr);
            if (s) {
              addr->sin_family = AF_INET;
              addr->sin_port = sys_htobe16(port);
              debug(DEBUG_INFO, "SYS", "host %s resolves to ipv4 address %s len %d", host, s, (int)pr->ai_addrlen);
              *len = (int)pr->ai_addrlen;
              r = 0;
            }
            break;
          case AF_INET6:
            if (!ipv4_only) {
              addr6 = (struct sockaddr_in6 *)a;
              sys_memcpy(addr6, pr->ai_addr, pr->ai_addrlen);
              sys_memset(name, 0, sizeof(name));
              if (sys_inet_ntop(AF_INET6, &(addr6->sin6_addr), name, sizeof(name)-1)) {
                addr6->sin6_family = AF_INET6;
                addr6->sin6_port = sys_htobe16(port);
                debug(DEBUG_INFO, "SYS", "host %s resolves to ipv6 address %s len %d", host, name, (int)pr->ai_addrlen);
                *len = (int)pr->ai_addrlen;
                r = 1;
              }
            }
            break;
        }
      }
      freeaddrinfo(res);
    }
  }

  return r;
}

#endif

uint32_t sys_socket_ipv4(char *host) {
#if defined(KERNEL)
  return -1;
#else
  struct sockaddr_storage a;
  struct sockaddr_in *addr;
  int len;
  uint32_t r = -1;

  if (sys_tcpip_fill_addr(&a, host, 0, &len, 1) == 0) {
    addr = (struct sockaddr_in *)&a;
    r = addr->sin_addr.s_addr;
  }

  return r;
#endif
}

int sys_socket_fill_addr(void *a, char *host, int port, int *len) {
#if defined(KERNEL)
  return -1;
#else
  return sys_tcpip_fill_addr((struct sockaddr_storage *)a, host, port, len, 0);
#endif
}

#if !defined(KERNEL)

static int sys_tcpip_type(int *type, int *proto) {
  switch (*type) {
    case IP_STREAM:
      *type = SOCK_STREAM;
      if (proto) *proto = IPPROTO_TCP;
      break;
    case IP_DGRAM:
      *type = SOCK_DGRAM;
      if (proto) *proto = IPPROTO_UDP;
      break;
    default:
      debug(DEBUG_ERROR, "SYS", "invalid socket type %d", *type);
      return -1;
  }

  return 0;
}

static int sys_tcpip_socket(char *host, int port, int *type, struct sockaddr_storage *addr, int *addrlen, int *ipv6, char *label) {
  int sock, proto;

  if (sys_tcpip_type(type, &proto) == -1) {
    return -1;
  }

  if (host && addr) {
    if ((*ipv6 = sys_tcpip_fill_addr(addr, host, port, addrlen, 0)) == -1) {
      return -1;
    }

    if (label) {
      debug(DEBUG_INFO, "SYS", "trying to %s to %s host %s port %d (ipv%d)",
            label, *type == SOCK_STREAM ? "TCP" : "UDP", host, port, *ipv6 ? 6 : 4);
    }
  }

  if ((sock = (int)socket(*ipv6 ? AF_INET6 : AF_INET, *type, proto)) == -1) {
    debug_errno("SYS", "socket");
    return -1;
  }

  return sock;
}

// connects a native socket, waiting up to us microseconds (-1: forever).
// The socket is left open on failure: it belongs to the caller (upstream
// closes it here, which closes a descriptor still owned by the application
// in sys_socket_connect_timeout and closes it twice in
// sys_socket_open_connect_timeout).
static int sys_tcpip_connect(int sock, struct sockaddr *addr, int addrlen, uint32_t us) {
  int r;
#if defined(WINDOWS)
  u_long nonblock;
#elif !defined(PS3)
  sys_timeval_t timeout;
  sys_fdset_t fds;
#endif

#if defined(WINDOWS)
  nonblock = 1;
  if (ioctlsocket(sock, FIONBIO, &nonblock) != 0) {
    debug_errno("SYS", "ioctlsocket FIONBIO");
    return -1;
  }
#else
  if (socket_nonblock(sock) != 0) {
    debug_errno("SYS", "fcntl O_NONBLOCK");
    return -1;
  }
#endif

  if (connect(sock, addr, addrlen) == -1) {
#if defined(WINDOWS)
    if (WSAGetLastError() != WSAEWOULDBLOCK) {
#else
    if (sys_errno() != EINPROGRESS) {
#endif
      debug_errno("SYS", "connect");
      return -1;
    }
#if defined(PS3)
    // (an LV2 socket cannot go into an fd_set)
    r = socket_poll(sock, us, POLLOUT);
#elif defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(WIIU) || defined(MACCLASSIC)
    // cooperative threads: poll the connection and yield in between (see socket_select)
    {
      uint64_t t0 = sys_get_clock(), t;
      for (;;) {
        sys_fdzero(&fds);
        sys_fdset(sock, &fds);
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;
        r = sys_select_fds(sock+1, NULL, &fds, NULL, &timeout);
        if (r != 0) break;
        if (us != (uint32_t)-1) {
          t = sys_get_clock();
          if ((uint64_t)(t - t0) >= us) break;
        }
        thread_yield(0);
        if (thread_must_end()) break;
        usleep(1000);
      }
    }
#elif defined(WINDOWS)
    {
      // sock is a native socket, not a descriptor: select() on it directly
      // (Winsock reports a failed connection in the exception set)
      fd_set wfds, efds;
      TIMEVAL tv;
      int err, errlen;

      FD_ZERO(&wfds);
      FD_SET(sock, &wfds);
      FD_ZERO(&efds);
      FD_SET(sock, &efds);
      tv.tv_sec = us / 1000000;
      tv.tv_usec = us % 1000000;
      r = select(0, NULL, &wfds, &efds, us == ((uint32_t)-1) ? NULL : &tv);
      if (r > 0 && FD_ISSET(sock, &efds)) {
        err = 0;
        errlen = sizeof(err);
        getsockopt(sock, SOL_SOCKET, SO_ERROR, (char *)&err, &errlen);
        WSASetLastError(err);
        r = -1;
      }
    }
#else
    sys_fdzero(&fds);
    sys_fdset(sock, &fds);
    timeout.tv_sec = us / 1000000;
    timeout.tv_usec = us % 1000000;
    r = sys_select_fds(sock+1, NULL, &fds, NULL, us == -1 ? NULL : &timeout);
#endif
    if (r == -1) {
      debug_errno("SYS", "connect");
      return -1;
    }
    if (r == 0) {
      debug(DEBUG_ERROR, "SYS", "connect timeout");
      return -1;
    }
  }

#if defined(WINDOWS)
  // the descriptor layer guards recv() with select(): back to blocking mode
  nonblock = 0;
  ioctlsocket(sock, FIONBIO, &nonblock);
#endif

  debug(DEBUG_TRACE, "SYS", "fd %d connected", sock);

  return 0;
}

#endif

int sys_socket_open_connect_timeout(char *host, int port, int type, uint32_t us) {
#if defined(KERNEL)
  return -1;
#else
  struct sockaddr_storage addr;
  int sock, addrlen, ipv6;

  if ((sock = sys_tcpip_socket(host, port, &type, &addr, &addrlen, &ipv6, "connect")) == -1) {
    return -1;
  }

  if (sys_tcpip_connect(sock, (struct sockaddr *)&addr, addrlen, us) == -1) {
    closesocket(sock);
    return -1;
  }

#if defined(WINDOWS)
  return fd_open(FD_SOCKET, NULL, NULL, NULL, sock);
#else
  return sock;
#endif
#endif
}

int sys_socket_open_connect(char *host, int port, int type) {
  return sys_socket_open_connect_timeout(host, port, type, -1);
}

int sys_socket_open(int type, int ipv6) {
#if defined(KERNEL)
  return -1;
#else
  int sock, addrlen;

  if ((sock = sys_tcpip_socket(NULL, 0, &type, NULL, &addrlen, &ipv6, NULL)) == -1) {
    return -1;
  }

#if defined(WINDOWS)
  return fd_open(FD_SOCKET, NULL, NULL, NULL, sock);
#else
  return sock;
#endif
#endif
}

int sys_socket_connect_timeout(int sock, char *host, int port, uint32_t us) {
#if defined(WINDOWS)
  fd_t *f;
#endif

#if defined(KERNEL)
  return -1;
#else
  struct sockaddr_storage addr;
  int ipv6, len;

  if ((ipv6 = sys_tcpip_fill_addr(&addr, host, port, &len, 0)) == -1) {
    return -1;
  }

#if defined(WINDOWS)
  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type != FD_SOCKET) {
    fd_unlock(sock);
    return -1;
  }

  if (sys_tcpip_connect(f->socket, (struct sockaddr *)&addr, len, us) == -1) {
    fd_unlock(sock);
    debug_errno("SYS", "connect to %s port %d (ipv%d)", host, port, ipv6 ? 6 : 4);
    return -1;
  }

  fd_unlock(sock);
#else
  if (sys_tcpip_connect(sock, (struct sockaddr *)&addr, len, us) == -1) {
    debug_errno("SYS", "connect to %s port %d (ipv%d)", host, port, ipv6 ? 6 : 4);
    return -1;
  }
#endif

  return 0;
#endif
}

int sys_socket_connect(int sock, char *host, int port) {
  return sys_socket_connect_timeout(sock, host, port, -1);
}

#if !defined(KERNEL)
static int sys_tcpip_bind(int sock, char *host, int *pport) {
  struct sockaddr_storage addr;
  struct sockaddr_in *addr4;
  struct sockaddr_in6 *addr6;
  int addrlen, ipv6, type, bcast;
#ifndef EMSCRIPTEN
  int reuse;
#endif
  socklen_t socklen;
  char *s, aux[256];
  int port, r;

  port = *pport;

  if ((ipv6 = sys_tcpip_fill_addr(&addr, host, port, &addrlen, 0)) == -1) {
    return -1;
  }

#ifndef EMSCRIPTEN
  reuse = 1;
  if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse)) == -1) {
    debug_errno("SYS", "setsockopt SO_REUSEADDR");
    return -1;
  }
#endif

  socklen = sizeof(type);
  if (getsockopt(sock, SOL_SOCKET, SO_TYPE, (char *)&type, &socklen) == 0 && type == SOCK_DGRAM) {
    bcast = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (const char *)&bcast, sizeof(bcast)) == -1) {
      debug_errno("SYS", "setsockopt SO_BROADCAST");
#ifndef SERENITY
      closesocket(sock);
      return -1;
#endif
    } else {
      debug(DEBUG_INFO, "SYS", "broadcast enabled");
    }
  }

#ifndef WINDOWS
  if (socket_nonblock(sock) != 0) {
    debug_errno("SYS", "fcntl O_NONBLOCK");
    return -1;
  }
#endif

#if defined(SERENITY)
  if (port == 0) {
    // XXX if port==0, bind() should pick a randon port number, but
    // SerenityOS does not do that. So we do the hard and inneficient way.
    r = -1;
    for (port = 16384; port < 65536; port++) {
      sys_tcpip_fill_addr(&addr, host, port, &addrlen, 0);
      r = bind(sock, (struct sockaddr *)&addr, addrlen);
      if (r == 0) break;
    }
  } else {
    r = bind(sock, (struct sockaddr *)&addr, addrlen);
  }
#else
  r = bind(sock, (struct sockaddr *)&addr, addrlen);
#endif
  if (r != 0) {
    debug_errno("SYS", "bind to port %d", port);
    return -1;
  }

  sys_memset(&addr, 0, sizeof(addr));
  socklen = sizeof(addr);
  if (getsockname(sock, (struct sockaddr *)&addr, &socklen) == -1) {
    debug_errno("SYS", "getsockname");
    return -1;
  }

  switch (addr.ss_family) {
    case AF_INET:
      addr4 = (struct sockaddr_in *)&addr;
      s = sys_inet_ntoa(addr4->sin_addr);
      *pport = sys_be16toh(addr4->sin_port);
      break;
    case AF_INET6:
      addr6 = (struct sockaddr_in6 *)&addr;
      sys_inet_ntop(AF_INET6, &(addr6->sin6_addr), aux, sizeof(aux)-1);
      s = aux;
      *pport = sys_be16toh(addr6->sin6_port);
      break;
    default:
      debug(DEBUG_ERROR, "SYS", "fd %d received invalid address family %d", sock, addr.ss_family);
      return -1;
  }

  debug(DEBUG_INFO, "SYS", "fd %d bound to host %s port %d (ipv%d)", sock, s, *pport, ipv6 ? 6 : 4);

  return 0;
}
#endif

int sys_socket_binds(int sock, char *host, int *port) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  fd_t *f;
  int r = -1;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  r = sys_tcpip_bind(f->socket, host, port);

  fd_unlock(sock);

  return r;
#else
  return sys_tcpip_bind(sock, host, port);
#endif
}

#if !defined(KERNEL)
static int sys_tcpip_listen(int sock, int n) {
  if (listen(sock, n) == -1) {
    debug_errno("SYS", "listen");
    return -1;
  }

  return 0;
}
#endif

int sys_socket_listen(int sock, int n) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  fd_t *f;
  int r = -1;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    r = sys_tcpip_listen(f->socket, n);
  }

  fd_unlock(sock);

  return r;
#else
  return sys_tcpip_listen(sock, n);
#endif
}

int sys_socket_bind(char *host, int *port, int type) {
#if defined(KERNEL)
  return -1;
#else
  struct sockaddr_storage addr;
  int sock, addrlen, ipv6;

  if ((sock = sys_tcpip_socket(host, *port, &type, &addr, &addrlen, &ipv6, NULL)) == -1) {
    return -1;
  }

  if (sys_tcpip_bind(sock, host, port) == -1) {
    closesocket(sock);
    return -1;
  }

  if (type == SOCK_STREAM) {
    if (sys_tcpip_listen(sock, 5) == -1) {
      closesocket(sock);
      return -1;
    }
  }

#if defined(WINDOWS)
  return fd_open(FD_SOCKET, NULL, NULL, NULL, sock);
#else
  return sock;
#endif
#endif
}

#if !defined(KERNEL)
static int sys_tcpip_bind_connect(char *src_host, int src_port, char *host, int port, int type) {
  struct sockaddr_storage src_addr, addr;
  int sock, addrlen, src_ipv6, ipv6, len;
#ifndef EMSCRIPTEN
  int reuse;
#endif

  if ((sock = sys_tcpip_socket(host, port, &type, &addr, &addrlen, &ipv6, "connect")) == -1) {
    return -1;
  }

#if !defined(EMSCRIPTEN)
  reuse = 1;
  if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof(reuse)) == -1) {
    debug_errno("SYS", "setsockopt SO_REUSEADDR");
    closesocket(sock);
    return -1;
  }
#endif

  if ((src_ipv6 = sys_tcpip_fill_addr(&src_addr, src_host, src_port, &len, 0)) == -1) {
    closesocket(sock);
    return -1;
  }

  if (bind(sock, (struct sockaddr *)&src_addr, len) != 0) {
    debug_errno("SYS", "bind to port %d", src_port);
    closesocket(sock);
    return -1;
  }

  if (connect(sock, (struct sockaddr *)&addr, addrlen) == -1) {
    debug_errno("SYS", "connect to %s port %d (ipv%d)", host, port, ipv6 ? 6 : 4);
    closesocket(sock);
    return -1;
  }

  debug(DEBUG_INFO, "SYS", "fd %d connected to %s host %s port %d (ipv%d)",
        sock, type == SOCK_STREAM ? "TCP" : "UDP", host, port, ipv6 ? 6 : 4);

  return sock;
}
#endif

int sys_socket_bind_connect(char *src_host, int src_port, char *host, int port, int type) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  int sock;

  if ((sock = sys_tcpip_bind_connect(src_host, src_port, host, port, type)) == -1) {
    return -1;
  }

  return fd_open(FD_SOCKET, NULL, NULL, NULL, sock);
#else
  return sys_tcpip_bind_connect(src_host, src_port, host, port, type);
#endif
}

#if !defined(KERNEL)
static int sys_tcpip_accept(int sock, char *host, int hlen, int *port, sys_timeval_t *tv, int nf) {
  struct sockaddr_storage addr;
  struct sockaddr_in *addr4;
  struct sockaddr_in6 *addr6;
  socklen_t addrlen;
  char *s;
  int csock, ipv6, r;

  if ((r = socket_select(sock, tv ? (tv->tv_sec * 1000000 + tv->tv_usec) : -1, nf)) <= 0) {
    return r;
  }

  sys_memset((char *)&addr, 0, sizeof(addr));
  addrlen = sizeof(addr);
  csock = (int)accept(sock, (struct sockaddr *)&addr, &addrlen);

  if (csock == -1) {
    debug_errno("SYS", "accept");
    return -1;
  }

  sys_memset(host, 0, hlen);

  switch (addr.ss_family) {
    case AF_INET:
      addr4 = (struct sockaddr_in *)&addr;
      s = sys_inet_ntoa(addr4->sin_addr);
      if (s) sys_strncpy(host, s, hlen-1);
      *port = sys_be16toh(addr4->sin_port);
      ipv6 = 0;
      break;
    case AF_INET6:
      addr6 = (struct sockaddr_in6 *)&addr;
      sys_inet_ntop(AF_INET6, &(addr6->sin6_addr), host, hlen-1);
      *port = sys_be16toh(addr6->sin6_port);
      ipv6 = 1;
      break;
    default:
      debug(DEBUG_ERROR, "SYS", "fd %d accepted invalid address family %d", csock, addr.ss_family);
      closesocket(csock);
      return -1;
  }

#ifndef WINDOWS
  if (socket_nonblock(csock) != 0) {
    debug_errno("SYS", "fcntl");
    closesocket(csock);
    return -1;
  }
#endif

  debug(DEBUG_INFO, "SYS", "fd %d accepted from host %s port %d (ipv%d)", csock, host, *port, ipv6 ? 6 : 4);

  return csock;
}
#endif

int sys_socket_accept(int sock, char *host, int hlen, int *port, sys_timeval_t *tv) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  fd_t *f;
  int csock = -1;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    csock = sys_tcpip_accept(f->socket, host, hlen, port, tv, 0);
  }

  fd_unlock(sock);

  return csock > 0 ? fd_open(FD_SOCKET, NULL, NULL, NULL, csock) : csock;
#else
  return sys_tcpip_accept(sock, host, hlen, port, tv, 1);
#endif
}

#if !defined(KERNEL)
static int sys_tcpip_sendto(int sock, char *host, int port, unsigned char *buf, int n) {
  struct sockaddr_storage addr;
  int len, r;

  if (sys_tcpip_fill_addr(&addr, host, port, &len, 0) == -1) {
    return -1;
  }

  r = sendto(sock, (const char *)buf, n, 0, (struct sockaddr *)&addr, len);
  if (r == -1) {
    debug_errno("SYS", "sendto");
  }

  return r;
}
#endif

int sys_socket_sendto(int sock, char *host, int port, unsigned char *buf, int n) {
  int r = -1;

#if defined(WINDOWS)
  fd_t *f;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    r = sys_tcpip_sendto(f->socket, host, port, buf, n);
  }

  fd_unlock(sock);
#elif !defined(KERNEL)
  r = sys_tcpip_sendto(sock, host, port, buf, n);
#endif

  return r;
}

#if !defined(KERNEL)
static int sys_tcpip_recvfrom(int sock, char *host, int hlen, int *port, unsigned char *buf, int n, sys_timeval_t *tv, int nf) {
  struct sockaddr_storage addr;
  struct sockaddr_in *addr4;
  struct sockaddr_in6 *addr6;
  socklen_t addrlen;
  char *s;
  int r;

  if ((r = socket_select(sock, tv ? (tv->tv_sec * 1000000 + tv->tv_usec) : -1, nf)) <= 0) {
    return r;
  }

  addrlen = sizeof(addr);
  sys_memset(&addr, 0, addrlen);
  r = recvfrom(sock, (char *)buf, n, 0, (struct sockaddr *)&addr, &addrlen);

  if (r != -1) {
    debug(DEBUG_INFO, "SYS", "fd %d received %d bytes", sock, r);
    sys_memset(host, 0, hlen);

    switch (addr.ss_family) {
      case AF_INET:
        addr4 = (struct sockaddr_in *)&addr;
        s = sys_inet_ntoa(addr4->sin_addr);
        if (s) sys_strncpy(host, s, hlen-1);
        *port = sys_be16toh(addr4->sin_port);
        break;
      case AF_INET6:
        addr6 = (struct sockaddr_in6 *)&addr;
        sys_inet_ntop(AF_INET6, &(addr6->sin6_addr), host, hlen-1);
        *port = sys_be16toh(addr6->sin6_port);
        break;
      default:
        debug(DEBUG_ERROR, "SYS", "fd %d received invalid address family %d", sock, addr.ss_family);
        return -1;
    }
  } else {
    debug_errno("SYS", "recvfrom");
  }

  return r;
}
#endif

int sys_socket_recvfrom(int sock, char *host, int hlen, int *port, unsigned char *buf, int n, sys_timeval_t *tv) {
  int r = -1;

#if defined(WINDOWS)
  fd_t *f;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    r = sys_tcpip_recvfrom(f->socket, host, hlen, port, buf, n, tv, 0);
  }

  fd_unlock(sock);
#elif !defined(KERNEL)
  r = sys_tcpip_recvfrom(sock, host, hlen, port, buf, n, tv, 1);
#endif

  return r;
}

int sys_setsockopt(int sock, int level, int optname, const void *optval, int optlen) {
#if defined(KERNEL)
  return -1;
#else
  int ilevel, ioptname, r = -1;
#if defined(WINDOWS)
  fd_t *f;
#endif

  switch (level) {
    case SYS_LEVEL_IP:
      ilevel = IPPROTO_IP;
      break;
    case SYS_LEVEL_TCP:
      ilevel = IPPROTO_TCP;
      break;
    case SYS_LEVEL_SOCK:
      ilevel = SOL_SOCKET;
      break;
    default:
      return -1;
  }

  switch (optname) {
    case SYS_TCP_NODELAY:
      ioptname = TCP_NODELAY;
      break;
    case SYS_SOCK_LINGER:
      ioptname = SO_LINGER;
      break;
    default:
      return -1;
  }

#if defined(WINDOWS)
  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    r = setsockopt(f->socket, ilevel, ioptname, optval, optlen);
  }

  fd_unlock(sock);
#else
  r = setsockopt(sock, ilevel, ioptname, optval, optlen);
#endif

  return r;
#endif
}

int sys_socket_shutdown(int sock, int dir) {
  int r = -1;

#if defined(WINDOWS)
  fd_t *f;
  int d = 0;

  if (dir & SYS_SHUTDOWN_RD) d |= SD_RECEIVE;
  if (dir & SYS_SHUTDOWN_WR) d |= SD_SEND;

  if ((f = fd_lock(sock)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    r = shutdown(f->socket, d);
  }

  fd_unlock(sock);
#elif !defined(KERNEL)
  int d = 0;

  if (dir & SYS_SHUTDOWN_RD) d |= SHUT_RD;
  if (dir & SYS_SHUTDOWN_WR) d |= SHUT_WR;

  r = shutdown(sock, d);
#endif

  return r;
}

// the native socket behind a descriptor, for libraries that talk to the
// socket directly (SSL_set_fd); on POSIX systems it is the descriptor itself
int sys_socket_native(int fd) {
#if defined(KERNEL)
  return -1;
#elif defined(WINDOWS)
  fd_t *f;
  int sock = -1;

  if ((f = fd_lock(fd)) == NULL) {
    return -1;
  }

  if (f->type == FD_SOCKET) {
    sock = f->socket;
  }

  fd_unlock(fd);

  return sock;
#else
  return fd;
#endif
}

int sys_fork_exec(char *filename, char *argv[], int fd) {
#if defined(WINDOWS) || defined(KERNEL) || defined(ESP32) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return -1;
#else
  char *envp[] = { NULL };
  pid_t pid;
  int r = -1;

  if (filename && argv) {
    if ((pid = fork()) == -1) {
      debug_errno("SYS", "fork");
      return -1;
    }

    if (pid) {
      // parent
      r = 0;
    } else {
      // child

      if (fd != -1) {
        close(0);
        close(1);
        if (dup(fd)) {}
        if (dup(fd)) {}
      }

      execve(filename, argv, envp);
      exit(0);
    }
  }

  return r;
#endif
}

#if defined(WINDOWS)
#ifdef _WIN32_WCE
char* sys_tmpnam(char* s) {
	WCHAR wPath[MAX_PATH];
	WCHAR wFile[MAX_PATH];
	static char static_buf[MAX_PATH];
	char* target = s ? s : static_buf;
#if __STDC_WANT_SECURE_LIB__
	size_t len = 0;
#endif

	// 1. Haal de map voor tijdelijke bestanden op (\Temp op WinCE)
	if (GetTempPathW(MAX_PATH, wPath) == 0) {
#if __STDC_WANT_SECURE_LIB__
		wcscpy_s(wPath, MAX_PATH, L"\\Temp");
#else
		wcscpy(wPath, L"\\Temp"); // Fallback voor CE
#endif
	}

	// 2. Genereer een unieke bestandsnaam met prefix "tmp"
	// De '0' zorgt ervoor dat Windows zelf een uniek nummer kiest
	if (GetTempFileNameW(wPath, L"tmp", 0, wFile) != 0) {
		// 3. Converteer Unicode (UTF-16) naar ANSI/UTF-8 voor je char* buffer
#if __STDC_WANT_SECURE_LIB__
		wcstombs_s(&len, target, MAX_PATH, wFile, MAX_PATH);
#else
		wcstombs(target, wFile, MAX_PATH);
#endif
		return target;
	}

	return NULL;
}
#endif

int sys_tmpname(char *buf, int max) {
  char *t;
  int n, r = -1;
  char rbuf[FILE_PATH];

  if (max >= 256 + L_tmpnam + 1) {
    t = sys_getenv("TEMP");
    sys_memset(rbuf, 0, max);
    sys_strncpy(rbuf, t ? t : "\\", FILE_PATH);
    n = (int)sys_strlen(rbuf);
#ifdef _WIN32_WCE
	if (sys_tmpnam(&buf[n])) {
#else
#if __STDC_WANT_SECURE_LIB__
	if (tmpnam_s(&buf[n], max) == S_OK) {
#else
    if (tmpnam(&buf[n])) {
#endif
#endif
      r = 0;
    }
  }

  return r;
}
#endif

#if !defined(KERNEL)
#ifdef _WIN32_WCE
int wce_mkstemp(char* template_path) {
	char szTempFileName[MAX_PATH];
	WCHAR szTempPathW[MAX_PATH];
	WCHAR szTempFileNameW[MAX_PATH];
	int fd = 0;
#if __STDC_WANT_SECURE_LIB__
	size_t templen = 0;
#endif

	// 1. Get the directory for temp files (usually \Temp)
	if (GetTempPathW(MAX_PATH, szTempPathW) == 0) return -1;

	// 2. Generate a unique name AND create the file.
	// Setting the 3rd param to 0 creates the file and returns a unique number.
	if (GetTempFileNameW(szTempPathW, L"tmp", 0, szTempFileNameW) == 0) {
		return -1;
	}

#if __STDC_WANT_SECURE_LIB__
	wcstombs_s(&templen, szTempFileName, MAX_PATH, szTempFileNameW, MAX_PATH);
#else
	wcstombs(szTempFileName, szTempFileNameW, MAX_PATH);
#endif

	fd = sys_open(szTempFileName, SYS_READ | SYS_WRITE);

	// Copy the generated name back to the template if required
	sys_strcpy(template_path, szTempFileName);

	return fd;
}
#endif

int sys_mkstempfile(char *buf) {
#ifdef _WIN32_WCE
  return wce_mkstemp(buf);
#else
#if defined(_MSC_VER)
#if __STDC_WANT_SECURE_LIB__
  char temppath[FILE_PATH];
  sys_strncpy(temppath, buf, FILE_PATH);
  _mktemp_s(temppath, FILE_PATH);
  sys_strcpy(buf, temppath);
  return sys_open(temppath, SYS_READ | SYS_WRITE);
#else
  return sys_open(mktemp(buf), SYS_READ | SYS_WRITE);
#endif
#elif defined(WINDOWS)
  // MinGW: mkstemp() would return a C runtime descriptor, not one of ours
  if (_mktemp(buf) == NULL) return -1;
  return sys_create(buf, SYS_READ | SYS_WRITE, 0);
#else
  return mkstemp(buf);
#endif
#endif
}

// directory where sys_mkstemp() creates its files ("" = current directory).
// On ESP32 a bare relative name has no VFS mount prefix, so open() fails
// with ENOENT; main.c points this at the mounted storage instead.
static char sys_tmpdir[FILE_PATH] = "";

int sys_set_tmpdir(const char *dir) {
  int n;

  if (dir == NULL) dir = "";
  sys_memset(sys_tmpdir, 0, sizeof(sys_tmpdir));
  sys_strncpy(sys_tmpdir, dir, FILE_PATH - 2);
  n = (int)sys_strlen(sys_tmpdir);
  if (n > 0 && sys_tmpdir[n-1] != '/' && sys_tmpdir[n-1] != '\\') {
    sys_tmpdir[n] = '/';
  }

#if defined(ESP32)
  // temp files are only unlinked on close, so a reset can leave some behind:
  // purge anything matching tmpXXXXXX in the directory at startup
  if (sys_tmpdir[0]) {
    sys_dir_t *dir;
    char name[FILE_PATH], path[FILE_PATH];

    // open the directory without the trailing separator
    sys_strncpy(path, sys_tmpdir, FILE_PATH - 1);
    n = (int)sys_strlen(path);
    if (n > 1 && path[n-1] == '/') path[n-1] = 0;

    if ((dir = sys_opendir(path)) != NULL) {
      while (sys_readdir(dir, name, sizeof(name)) == 0) {
        if (!sys_strncmp(name, "tmp", 3) && sys_strlen(name) == 9) {
          sys_snprintf(path, sizeof(path) - 1, "%s%s", sys_tmpdir, name);
          debug(DEBUG_INFO, "SYS", "removing stale temp file \"%s\"", path);
          sys_unlink(path);
        }
      }
      sys_closedir(dir);
    }
  }
#endif

  return 0;
}

#if defined(ESP32)
// The ESP-IDF filesystems (LittleFS, SPIFFS, FAT with FS_LOCK=0) either refuse
// to unlink an open file or corrupt it, so the usual "create then unlink"
// trick does not work. Remember the name and unlink it in sys_close() instead.
#define MAX_TMPFILES 16

typedef struct {
  int fd;
  char path[64];
} sys_tmpfile_t;

static sys_tmpfile_t sys_tmpfiles[MAX_TMPFILES];
static portMUX_TYPE sys_tmpfiles_mux = portMUX_INITIALIZER_UNLOCKED;

static void sys_tmpfile_register(int fd, const char *path) {
  int i;

  taskENTER_CRITICAL(&sys_tmpfiles_mux);
  for (i = 0; i < MAX_TMPFILES; i++) {
    if (sys_tmpfiles[i].fd == 0) {
      sys_tmpfiles[i].fd = fd;
      sys_strncpy(sys_tmpfiles[i].path, path, sizeof(sys_tmpfiles[i].path) - 1);
      break;
    }
  }
  taskEXIT_CRITICAL(&sys_tmpfiles_mux);

  if (i == MAX_TMPFILES) {
    debug(DEBUG_ERROR, "SYS", "too many temp files, \"%s\" will not be removed", path);
  }
}

// called by sys_close() after the descriptor is closed
static void sys_tmpfile_closed(int fd) {
  char path[64];
  int i, found = 0;

  if (fd <= 0) return;

  taskENTER_CRITICAL(&sys_tmpfiles_mux);
  for (i = 0; i < MAX_TMPFILES; i++) {
    if (sys_tmpfiles[i].fd == fd) {
      sys_strncpy(path, sys_tmpfiles[i].path, sizeof(path) - 1);
      path[sizeof(path) - 1] = 0;
      sys_tmpfiles[i].fd = 0;
      sys_tmpfiles[i].path[0] = 0;
      found = 1;
      break;
    }
  }
  taskEXIT_CRITICAL(&sys_tmpfiles_mux);

  if (found) {
    sys_unlink(path);
  }
}
#endif

#if defined(WINDOWS) && !defined(_WIN32_WCE)
// GetTempFileName() creates a unique empty file in the temp directory; it is
// opened with FILE_FLAG_DELETE_ON_CLOSE because an open file can not be
// unlinked on Windows (and mkstemp() would return a C runtime descriptor,
// not one of ours: writes would end up on whatever has that number)
static int sys_tmpfile_windows(char *buf, int len) {
  WCHAR wdir[FILE_PATH], wname[MAX_PATH];
  HANDLE handle;
#if __STDC_WANT_SECURE_LIB__
  size_t n = 0;
#endif

#if __STDC_WANT_SECURE_LIB__
  mbstowcs_s(&n, wdir, FILE_PATH, sys_tmpdir[0] ? sys_tmpdir : ".", _TRUNCATE);
#else
  mbstowcs(wdir, sys_tmpdir[0] ? sys_tmpdir : ".", FILE_PATH);
#endif

  if (GetTempFileNameW(wdir, L"tmp", 0, wname) == 0) {
    debug_errno("SYS", "GetTempFileName(\"%s\")", sys_tmpdir[0] ? sys_tmpdir : ".");
    return -1;
  }

#if __STDC_WANT_SECURE_LIB__
  wcstombs_s(&n, buf, len, wname, _TRUNCATE);
#else
  wcstombs(buf, wname, len);
#endif

  handle = CreateFileW(wname, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
  if (handle == INVALID_HANDLE_VALUE) {
    debug_errno("SYS", "CreateFile(\"%s\")", buf);
    DeleteFileW(wname);
    return -1;
  }

  return fd_open(FD_FILE, handle, NULL, NULL, -1);
}
#endif

int sys_mkstemp(void) {
  char buf[FILE_PATH];
  int fd;
#if defined(_MSC_VER) && defined(_WIN32_WCE)
#if __STDC_WANT_SECURE_LIB__
  char temppath[FILE_PATH];
#endif
#endif

  sys_memset(buf, 0, sizeof(buf));
#ifdef DOS
  // 8.3 file name
  sys_snprintf(buf, sizeof(buf) - 1, "%stXXXXXX", sys_tmpdir);
#else
  sys_snprintf(buf, sizeof(buf) - 1, "%stmpXXXXXX", sys_tmpdir);
#endif
#if defined(WINDOWS) && !defined(_WIN32_WCE)
  fd = sys_tmpfile_windows(buf, sizeof(buf));
#elif defined(_MSC_VER)
#if __STDC_WANT_SECURE_LIB__
  sys_strncpy(temppath, buf, FILE_PATH);
  _mktemp_s(temppath, FILE_PATH);
  sys_strncpy(buf, temppath, FILE_PATH);
  fd = sys_open(temppath, SYS_READ | SYS_WRITE);
#else
  fd = sys_open(mktemp(buf), SYS_READ | SYS_WRITE);
#endif
#else
  fd = mkstemp(buf);
#endif

  if (fd == -1) {
    debug_errno("SYS", "mkstemp(\"%s\")", buf);
    return -1;
  }

#if defined(ESP32)
  sys_tmpfile_register(fd, buf);
#elif !defined(WINDOWS) || defined(_WIN32_WCE)
  // (on Windows the file is deleted when its last handle is closed)
  sys_unlink(buf);
#endif

  return fd;
}
#endif

int sys_abs(int x) {
  return x < 0 ? -x : x;
}

long double sys_fabsl(long double x) {
  return x < 0 ? -x : x;
}

double sys_fabs(double x) {
  return x < 0 ? -x : x;
}

#if !defined(KERNEL)
double sys_strtod(const char *s, char **p) {
  return strtod(s, p);
}
#endif

void sys_qsort(void *base, sys_size_t nmemb, sys_size_t size, int (*compar)(const void *, const void *)) {
#if defined(KERNEL)
  /*return*/ my_qsort(base, nmemb, size, compar);
#else
  /*return*/ qsort(base, nmemb, size, compar);
#endif
}

int sys_vsprintf(char *str, const char *format, sys_va_list ap) {
  // XXX 256 is wrong, but vsprintf is broken anyway
  return sys_vsnprintf(str, 256, format, ap);
}

int sys_vsnprintf(char *str, sys_size_t size, const char *format, sys_va_list ap) {
#if defined(KERNEL) || defined(_WIN32_WCE)
  return my_vsnprintf(str, size, format, ap);
#else
#if __STDC_WANT_SECURE_LIB__ && defined(WINDOWS)
  // vsprintf_s() does not truncate: when the formatted text does not fit it calls the CRT
  // invalid parameter handler, which terminates the process (seen with long HTTP headers
  // being logged by debug()). Use the truncating variant and keep C99 return semantics.
  sys_va_list ap2;
  int r;

  if (str == NULL || size == 0) {
    return _vscprintf(format, ap);
  }

  sys_va_copy(ap2, ap);
  r = _vsnprintf_s(str, size, _TRUNCATE, format, ap2);
  sys_va_end(ap2);

  if (r < 0) {
    // output was truncated: return the length that would have been written
    r = _vscprintf(format, ap);
  }

  return r;
#else
  return vsnprintf(str, size, format, ap);
#endif
#endif
}
int sys_sscanf(const char *str, const char *format, ...) {
  sys_va_list ap;
  int r;

  sys_va_start(ap, format);
#if defined(KERNEL) || defined(_WIN32_WCE)
  r = my_vsscanf(str, format, ap);
#else
  r = vsscanf(str, format, ap);
#endif
  sys_va_end(ap);

  return r;
}

sys_size_t sys_getpagesize(void) {
#if defined(WINDOWS) || defined(KERNEL) || defined(DOS) || defined(VITA) || defined(SWITCH) || defined(PSP) || defined(PS2) || defined(GAMECUBE) || defined(WII) || defined(PS3) || defined(WIIU) || defined(MACCLASSIC)
  return 4096; // XXX
#else
  return sysconf(_SC_PAGE_SIZE);
#endif
}

int sys_setjmp(sys_jmp_buf env) {
#if !defined(KERNEL)
  return setjmp(env);
#else
  return 0;
#endif
}

void sys_longjmp(sys_jmp_buf env, int val) {
#if !defined(KERNEL)
  longjmp(env, val);
#endif
}

/*
// link with -ldbghelp

#if defined(WINDOWS)
static BOOL CALLBACK EnumSymProc(PSYMBOL_INFO pSymInfo, ULONG SymbolSize, PVOID UserContext) {
  UNREFERENCED_PARAMETER(UserContext);
  debug(DEBUG_INFO, "SYS", "symbol %08X %4u %s", pSymInfo->Address, SymbolSize, pSymInfo->Name);
  return TRUE;
}
#endif

int sys_list_symbols(char *libname) {
#if defined(WINDOWS)
  HANDLE hProcess = GetCurrentProcess();
  DWORD64 BaseOfDll;
  char *Mask = "*";
  int r = 0;

  debug(DEBUG_INFO, "SYS", "listing symbols of \"%s\"", libname);

  if (!SymInitialize(hProcess, NULL, FALSE)) {
    return -1;
  }

  BaseOfDll = SymLoadModuleEx(hProcess, NULL, libname, NULL, 0, 0, NULL, 0);
  if (BaseOfDll == 0) {
    SymCleanup(hProcess);
    return -1;
  }

  if (!SymEnumSymbols(hProcess, BaseOfDll, Mask, EnumSymProc, NULL)) {
    debug_errno("SYS", "SymEnumSymbols");
    r = -1;
  }

  SymCleanup(hProcess);
  debug(DEBUG_INFO, "SYS", "end listing symbols");

  return r;
#else
  return -1;
#endif
}
*/


#ifdef WINDOWS
BOOL __stdcall DllMain(HANDLE hDLL, DWORD dwReason, LPVOID lpReserved)
{
	(void)hDLL;
	(void)dwReason;
	(void)lpReserved;

	return (TRUE);
}
#endif
