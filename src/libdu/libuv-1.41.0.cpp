
#include <uv.h>
#include "fs-poll.c"
#include "idna.c"
#include "inet.c"
#include "random.c"
#include "strscpy.c"
#define once threadpool_once
#include "threadpool.c"
#undef once
#include "timer.c"
#include "uv-common.c"
#include "uv-data-getter-setters.c"
#include "version.c"

#ifdef WIN32
    #include "win/async.c"
    #include "win/core.c"
    #include "win/detect-wakeup.c"
    #include "win/dl.c"
    #include "win/error.c"
    #include "win/fs.c"
    #include "win/fs-event.c"
    #include "win/getaddrinfo.c"
    #include "win/getnameinfo.c"
    #include "win/handle.c"
    #include "win/loop-watcher.c"
    #define uv_zero_ uv_pipe_zero_
    #define uv_null_buf_ uv_pipe_null_buf_
    #include "win/pipe.c"
    #undef uv_null_buf_
    #undef uv_zero_
    #include "win/thread.c"
    #include "win/poll.c"
    #include "win/process.c"
    #include "win/process-stdio.c"
    #include "win/signal.c"
    #include "win/snprintf.c"
    #include "win/stream.c"
    #include "win/tcp.c"
    #define uv_null_buf_ uv_tty_null_buf_
    #include "win/tty.c"
    #undef uv_null_buf_
    #define uv_zero_ uv_udp_zero_
    #include "win/udp.c"
    #undef uv_zero_
    #include "win/util.c"
    #include "win/winapi.c"
    #include "win/winsock.c"
#else
    #define _LARGEFILE_SOURCE
    #define _FILE_OFFSET_BITS 64
    #include "unix/async.c"
    #include "unix/core.c"
    #include "unix/dl.c"
    #include "unix/fs.c"
    #include "unix/getaddrinfo.c"
    #include "unix/getnameinfo.c"
    #include "unix/loop-watcher.c"
    #include "unix/loop.c"
    #include "unix/pipe.c"
    #include "unix/poll.c"
    #include "unix/process.c"
    #define once unix_random_devurandom_once
    #include "unix/random-devurandom.c"
    #undef once
    #define once unix_random_getrandom_once
    #include "unix/random-getrandom.c"
    #undef once
    #ifndef __APPLE__
    #include "unix/random-sysctl-linux.c"
    #endif 
    #include "unix/signal.c"
    #include "unix/stream.c"
    #include "unix/tcp.c"
    #define once unix_thread_once
    #include "unix/thread.c"
    #undef once
    #include "unix/tty.c"
    #define once unix_udp_once
    #include "unix/udp.c"
    #undef once
    #define uv_loadavg unix_linux__core_uv_loadavg
    #include "unix/linux-core.c"
    #include "unix/linux-syscalls.c"
    #ifdef ANDROID
        #include "unix/android-ifaddrs.c"
    #endif
        #undef  uv_loadavg 
        #include "unix/linux-inotify.c"
        #include "unix/procfs-exepath.c"
        #include "unix/pthread-fixes.c"
        #define uv_loadavg sysinfo__loadavg_uv_loadavg
        #include "unix/sysinfo-loadavg.c"
        #undef uv_loadavg
        #include "unix/proctitle.c"
    
    #ifdef __APPLE__
        #include "unix/kqueue.c"
        #include "unix/darwin.c"
        #include "unix/fsevents.c"
        #define once random_getentropy_once
        #include "unix/random-getentropy.c"
        #undef once
    #endif

#endif

