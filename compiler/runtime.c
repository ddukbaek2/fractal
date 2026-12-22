/* Fractal runtime. Pasted in front of every generated program. No libc: talks to the OS directly.
   Everything that differs between operating systems is in the first section. */
typedef signed long long i64;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef u64 __attribute__((may_alias)) any64; /* memory that changes its type */
typedef u32 __attribute__((may_alias)) any32;
typedef void *__attribute__((may_alias)) anyptr;
typedef struct { const char *p; i64 n; } str;
/* a number that can also be null */
typedef struct { i64 v; _Bool some; } mi;
typedef struct { u64 v; _Bool some; } mu;
typedef struct { double v; _Bool some; } mf;
typedef struct { _Bool v, some; } mb;
typedef struct { u32 v; _Bool some; } mc;

/* a program with tasks has TASKS defined: every task has its own text, objects and blocks, and what is LOCAL exists once for each thread */
#ifdef TASKS
#define LOCAL _Thread_local
#else
#define LOCAL
#endif
#define RT_REGION (1ull << 32)
static LOCAL char *rt_base, *rt_top, *rt_end;
#ifdef TASKS
static LOCAL u64 rt_text_room; /* a task gets a quarter of what main has: of this, of the stack and of the blocks */
#else
#define rt_text_room RT_REGION
#endif
static int rt_tty[3];
static i64 fractal_main(void);

/* ---------- operating system ---------- */
#if defined(_WIN32)
#define OS(r) __declspec(dllimport) r __stdcall
OS(void *) GetStdHandle(u32);
OS(int) WriteFile(void *, const void *, u32, u32 *, void *);
OS(int) WriteConsoleW(void *, const void *, u32, u32 *, void *);
OS(int) GetConsoleMode(void *, u32 *);
OS(int) MultiByteToWideChar(u32, u32, const char *, int, unsigned short *, int);
OS(void *) VirtualAlloc(void *, u64, u32, u32);
OS(void) ExitProcess(u32);
OS(int) ReadFile(void *, void *, u32, u32 *, void *);
OS(int) ReadConsoleW(void *, void *, u32, u32 *, void *);
OS(int) WideCharToMultiByte(u32, u32, const unsigned short *, int, char *, int, const char *, int *);
OS(void *) CreateFileW(const unsigned short *, u32, u32, void *, u32, u32, void *);
OS(int) CloseHandle(void *);
OS(u32) GetFileAttributesW(const unsigned short *);
OS(int) GetFileAttributesExW(const unsigned short *, int, void *);
OS(int) MoveFileExW(const unsigned short *, const unsigned short *, u32);
OS(int) CopyFileW(const unsigned short *, const unsigned short *, int);
OS(int) DeleteFileW(const unsigned short *);
OS(int) SetFileAttributesW(const unsigned short *, u32);
OS(int) RemoveDirectoryW(const unsigned short *);
OS(int) CreateDirectoryW(const unsigned short *, void *);
OS(void *) FindFirstFileW(const unsigned short *, void *);
OS(int) FindNextFileW(void *, void *);
OS(int) FindClose(void *);
OS(u32) GetLastError(void);
OS(int) QueryPerformanceCounter(i64 *);
OS(void) GetSystemTimePreciseAsFileTime(i64 *);
OS(int) FileTimeToSystemTime(const i64 *, unsigned short *);
OS(int) SystemTimeToTzSpecificLocalTimeEx(const void *, const unsigned short *, unsigned short *);
OS(int) SystemTimeToFileTime(const unsigned short *, i64 *);
OS(int) QueryPerformanceFrequency(i64 *);
OS(void) Sleep(u32);
OS(void *) LoadLibraryW(const unsigned short *);
OS(void *) GetProcAddress(void *, const char *);
OS(unsigned short *) GetCommandLineW(void);
OS(u32) GetEnvironmentVariableW(const unsigned short *, unsigned short *, u32);
OS(void *) AddVectoredExceptionHandler(u32, void *);
OS(int) VirtualFree(void *, u64, u32);
OS(int) CreatePipe(void **, void **, void *, u32);
OS(int) SetHandleInformation(void *, u32, u32);
OS(int) InitializeProcThreadAttributeList(void *, u32, u32, u64 *);
OS(int) UpdateProcThreadAttribute(void *, u32, u64, void *, u64, void *, void *);
OS(void) DeleteProcThreadAttributeList(void *);
OS(int) CreateProcessW(const unsigned short *, unsigned short *, void *, void *, int, u32, void *, const unsigned short *, void *, void *);
OS(int) GetExitCodeProcess(void *, u32 *);
OS(u32) WaitForSingleObject(void *, u32);
OS(void *) CreateWaitableTimerExW(void *, const unsigned short *, u32, u32);
OS(int) SetWaitableTimer(void *, const i64 *, int, void *, void *, int);
OS(void *) CreateJobObjectW(void *, const unsigned short *);
OS(int) SetInformationJobObject(void *, int, void *, u32);
OS(int) AssignProcessToJobObject(void *, void *);
OS(int) TerminateJobObject(void *, u32);
OS(u32) ResumeThread(void *);
OS(unsigned short *) GetEnvironmentStringsW(void);
OS(int) FreeEnvironmentStringsW(unsigned short *);
OS(u32) GetConsoleCP(void);
OS(u32) GetSystemDirectoryW(unsigned short *, u32);
OS(u32) GetFullPathNameW(const unsigned short *, u32, unsigned short *, void *);
OS(void *) CreateThread(void *, u64, void *, void *, u32, u32 *);
int _fltused = 0;
/* a function with a large frame touches the stack page by page */
#if defined(__x86_64__)
__asm__(".globl __chkstk\n__chkstk:\n push %rcx\n push %rax\n lea 24(%rsp),%rcx\n1: cmp $0x1000,%rax\n jb 2f\n sub $0x1000,%rcx\n test %rcx,(%rcx)\n sub $0x1000,%rax\n jmp 1b\n2: sub %rax,%rcx\n test %rcx,(%rcx)\n pop %rax\n pop %rcx\n ret\n");
#else
__asm__(".globl __chkstk\n__chkstk:\n lsl x16,x15,#4\n mov x17,sp\n1: sub x17,x17,#4096\n subs x16,x16,#4096\n ldr xzr,[x17]\n b.gt 1b\n ret\n");
#endif
static void *os_stream(int fd) { return GetStdHandle(fd == 1 ? (u32)-11 : (u32)-12); }
static void os_write(int fd, const char *p, i64 n) {
  void *h = os_stream(fd);
  u32 done;
  while (n > 0) {
    i64 k = n;
    if (rt_tty[fd]) {
      unsigned short w[512];
      if (k > 512) for (k = 512; k > 1 && ((unsigned char)p[k] & 0xC0) == 0x80; k--) {}
      int m = MultiByteToWideChar(65001, 0, p, (int)k, w, 512);
      if (!WriteConsoleW(h, w, (u32)m, &done, 0)) return;
    } else {
      if (k > (1 << 30)) k = 1 << 30;
      if (!WriteFile(h, p, (u32)k, &done, 0) || !done) return;
      k = done;
    }
    p += k;
    n -= k;
  }
}
static int os_tty(int fd) { u32 m; return GetConsoleMode(os_stream(fd), &m) != 0; }
static void os_exit(int code) { ExitProcess((u32)code); }
static char *os_block(u64 n) { return VirtualAlloc(0, n, 0x3000, 4); }
static void os_block_end(char *p, u64 n) { VirtualFree(p, 0, 0x8000); }
#define OS_PLATFORM 0
static char *os_reserve(u64 n) { return VirtualAlloc(0, n, 0x2000, 1); }
static int os_commit(char *p, u64 n) { return VirtualAlloc(p, n, 0x1000, 4) != 0; }
#ifdef TASKS
OS(void) AcquireSRWLockExclusive(void **);
OS(void) ReleaseSRWLockExclusive(void **);
OS(int) SleepConditionVariableSRW(void **, void **, u32, u32);
OS(void) WakeConditionVariable(void **);
OS(u32) GetActiveProcessorCount(unsigned short);
/* what a C library would say about the variables that exist once for each thread */
u32 _tls_index;
__attribute__((section(".tls"))) u64 rt_tls_from = 0;
__attribute__((section(".tls$ZZZ"))) u64 rt_tls_to = 0;
__attribute__((section(".rdata$T"), used)) const struct { void *from, *to, *index, *calls; u32 more, how; } _tls_used = {&rt_tls_from, &rt_tls_to, &_tls_index, 0, 0, 0};
typedef void *os_mutex;
#define OS_MUTEX 0
typedef struct { u32 ready; void *signal; } os_bell; /* one thread sleeps until another one rings */
#define OS_BELL {0}
static void os_lock(os_mutex *m) { AcquireSRWLockExclusive(m); }
static void os_unlock(os_mutex *m) { ReleaseSRWLockExclusive(m); }
static void os_sleep(os_bell *b, os_mutex *m) { while (!b->ready) SleepConditionVariableSRW(&b->signal, m, ~0u, 0); b->ready = 0; } /* m is locked before and after */
static void os_ring(os_bell *b) { b->ready = 1; WakeConditionVariable(&b->signal); }
static int os_processors(void) { return (int)GetActiveProcessorCount(0xFFFF); }
static void rt_worker(void *job);
static u32 __stdcall os_begin(void *job) { rt_worker(job); return 0; }
static int os_thread(void *job) { return CreateThread(0, 1ull << 28, (void *)os_begin, job, 0x10000, 0) != 0; }
#endif
#elif defined(__linux__)
static i64 os_call(i64 n, i64 a, i64 b, i64 c, i64 d, i64 e, i64 f) {
#if defined(__x86_64__)
  register i64 r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = f;
  i64 r;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
  return r;
#else
  register i64 x8 __asm__("x8") = n, x0 __asm__("x0") = a, x1 __asm__("x1") = b, x2 __asm__("x2") = c;
  register i64 x3 __asm__("x3") = d, x4 __asm__("x4") = e, x5 __asm__("x5") = f;
  __asm__ volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5) : "memory");
  return x0;
#endif
}
#if defined(__x86_64__)
enum { SYS_KILL = 62, SYS_GROUP = 109, SYS_READLINKAT = 267, SYS_RENAMEAT = 264, SYS_FCHMODAT = 268, SYS_PIPE2 = 293, SYS_DUP3 = 292, SYS_EXECVE = 59, SYS_WAIT4 = 61, SYS_PPOLL = 271, SYS_CHDIR = 80, SYS_GETCWD = 79, SYS_FCNTL = 72, SYS_MUNMAP = 11, SYS_SIGMASK = 14, SYS_SIGWAIT = 128, SYS_GETRANDOM = 318, SYS_CLONE = 56, SYS_FUTEX = 202, SYS_MPROTECT = 10, SYS_AFFINITY = 204, SYS_READ = 0, SYS_WRITE = 1, SYS_CLOSE = 3, SYS_IOCTL = 16, SYS_MMAP = 9, SYS_NANOSLEEP = 35, SYS_EXIT = 231, SYS_GETDENTS = 217, SYS_CLOCK = 228, SYS_OPENAT = 257, SYS_MKDIRAT = 258, SYS_UNLINKAT = 263, SYS_STATX = 332, SYS_SIGALTSTACK = 131, SYS_SIGACTION = 13 };
__asm__(".globl _start\n_start:\n xor %ebp,%ebp\n mov %rsp,rt_args(%rip)\n and $-16,%rsp\n call rt_stack\n mov %rax,%rsp\n call rt_start\n");
#else
enum { SYS_KILL = 129, SYS_GROUP = 154, SYS_READLINKAT = 78, SYS_RENAMEAT = 38, SYS_FCHMODAT = 53, SYS_PIPE2 = 59, SYS_DUP3 = 24, SYS_EXECVE = 221, SYS_WAIT4 = 260, SYS_PPOLL = 73, SYS_CHDIR = 49, SYS_GETCWD = 17, SYS_FCNTL = 25, SYS_MUNMAP = 215, SYS_SIGMASK = 135, SYS_SIGWAIT = 137, SYS_GETRANDOM = 278, SYS_CLONE = 220, SYS_FUTEX = 98, SYS_MPROTECT = 226, SYS_AFFINITY = 123, SYS_READ = 63, SYS_WRITE = 64, SYS_CLOSE = 57, SYS_IOCTL = 29, SYS_MMAP = 222, SYS_NANOSLEEP = 101, SYS_EXIT = 94, SYS_GETDENTS = 61, SYS_CLOCK = 113, SYS_OPENAT = 56, SYS_MKDIRAT = 34, SYS_UNLINKAT = 35, SYS_STATX = 291, SYS_SIGALTSTACK = 132, SYS_SIGACTION = 134 };
__asm__(".globl _start\n_start:\n mov x29,#0\n mov x9,sp\n adrp x10,rt_args\n str x9,[x10,:lo12:rt_args]\n bl rt_stack\n mov sp,x0\n bl rt_start\n");
#endif
void *rt_args; /* where the system put the arguments: how many, their texts, 0, the environment */
static void os_write(int fd, const char *p, i64 n) {
  while (n > 0) {
    i64 k = os_call(SYS_WRITE, fd, (i64)p, n, 0, 0, 0);
    if (k == -4) continue;
    if (k <= 0) return;
    p += k;
    n -= k;
  }
}
static int os_tty(int fd) { char t[256]; return os_call(SYS_IOCTL, fd, 0x5401, (i64)t, 0, 0, 0) == 0; }
static void os_kill(i64 child) { os_call(SYS_KILL, -child, 9, 0, 0, 0, 0); } /* and all that it started */
static int os_beside[256]; /* programs that run beside this one: each is a group with all that it started. they end with this one */
static void os_beside_end(void) { for (int i = 0; i < 256; i++) { int p = __atomic_exchange_n(&os_beside[i], 0, __ATOMIC_ACQ_REL); if (p) os_kill(p); } }
static void os_beside_put(i64 was, i64 now) { for (int i = 0; i < 256; i++) { int old = (int)was; if (__atomic_compare_exchange_n(&os_beside[i], &old, (int)now, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return; } }
static void os_exit(int code) { os_beside_end(); for (;;) os_call(SYS_EXIT, code, 0, 0, 0, 0, 0); }
static char *os_reserve(u64 n) {
  i64 r = os_call(SYS_MMAP, 0, n, 3, 0x4022, -1, 0);
  return r < 0 && r > -4096 ? 0 : (char *)r;
}
static int os_commit(char *p, u64 n) { return 1; }
#define os_block os_reserve
static void os_block_end(char *p, u64 n) { os_call(SYS_MUNMAP, (i64)p, n, 0, 0, 0, 0); }
#define OS_PLATFORM 1
static char *os_stack(u64 n) { /* its lower end cannot be written to: too many nested calls end there. gives the upper end */
  char *p = os_reserve(n);
  if (!p) return 0;
  os_call(SYS_MPROTECT, (i64)p, 1 << 20, 0, 0, 0, 0);
  return p + n;
}
#if defined(TASKS) && !defined(FOREIGN) /* without a C library */
/* variables that exist once for each thread stand around the address in a register: below it on x64, above it on arm64. all of them start as 0 */
#define TLS (128 << 10)
static char *rt_tls(char *top) {
  char *at = top - TLS / 2;
  *(void **)at = at;
  return at;
}
typedef u32 os_mutex; /* 0 free, 1 taken, 2 taken and others wait */
#define OS_MUTEX 0
typedef struct { u32 ready; } os_bell; /* one thread sleeps until another one rings */
#define OS_BELL {0}
static void os_lock(os_mutex *m) {
  u32 was = 0;
  if (__atomic_compare_exchange_n(m, &was, 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) return;
  while (__atomic_exchange_n(m, 2, __ATOMIC_ACQUIRE)) os_call(SYS_FUTEX, (i64)m, 128, 2, 0, 0, 0);
}
static void os_unlock(os_mutex *m) { if (__atomic_exchange_n(m, 0, __ATOMIC_RELEASE) == 2) os_call(SYS_FUTEX, (i64)m, 129, 1, 0, 0, 0); }
static void os_sleep(os_bell *b, os_mutex *m) { /* m is locked before and after */
  while (!__atomic_load_n(&b->ready, __ATOMIC_ACQUIRE)) { os_unlock(m); os_call(SYS_FUTEX, (i64)&b->ready, 128, 0, 0, 0, 0); os_lock(m); }
  b->ready = 0;
}
static void os_ring(os_bell *b) { __atomic_store_n(&b->ready, 1, __ATOMIC_RELEASE); os_call(SYS_FUTEX, (i64)&b->ready, 129, 1, 0, 0, 0); }
i64 rt_clone_thread(u64 flags, void **stack, void *none, void *a, void *b); /* the new thread takes a function and its value from its stack */
#if defined(__x86_64__)
__asm__(".globl rt_clone_thread\nrt_clone_thread:\n mov %rcx,%r10\n mov $56,%eax\n syscall\n test %rax,%rax\n jnz 1f\n xor %ebp,%ebp\n pop %rax\n pop %rdi\n call *%rax\n hlt\n1: ret\n");
#define CLONE(flags, stack, tls) rt_clone_thread(flags, stack, 0, 0, tls)
#else
__asm__(".globl rt_clone_thread\nrt_clone_thread:\n mov x8,#220\n svc 0\n cbnz x0,1f\n mov x29,#0\n ldp x1,x0,[sp],#16\n blr x1\n brk #0\n1: ret\n");
#define CLONE(flags, stack, tls) rt_clone_thread(flags, stack, 0, tls, 0)
#endif
static void rt_worker(void *job);
static int os_thread(void *job) {
  char *top = os_stack(1ull << 28);
  if (!top) return 0;
  void *tls = rt_tls(top), **stack = (void **)(top - TLS);
  *--stack = job;
  *--stack = (void *)rt_worker;
  return CLONE(0xD0F00, stack, tls) > 0; /* the same memory, files and process */
}
static int os_processors(void) {
  u64 set[128] = {0};
  int n = 0;
  os_call(SYS_AFFINITY, 0, sizeof set, (i64)set, 0, 0, 0);
  for (int i = 0; i < 128; i++) n += __builtin_popcountll(set[i]);
  return n;
}
#endif
#elif defined(__APPLE__)
/* macOS has no stable system call numbers: libSystem is its lowest stable layer. */
extern long write(int, const void *, unsigned long);
extern int isatty(int);
extern void *mmap(void *, unsigned long, int, int, int, long long);
extern void _exit(int);
extern int munmap(void *, unsigned long);
static void os_write(int fd, const char *p, i64 n) {
  while (n > 0) {
    i64 k = write(fd, p, (unsigned long)n);
    if (k <= 0) return;
    p += k;
    n -= k;
  }
}
static int os_tty(int fd) { return isatty(fd); }
extern int kill(int, int);
static void os_kill(i64 child) { kill((int)-child, 9); } /* and all that it started */
static int os_beside[256]; /* programs that run beside this one: each is a group with all that it started. they end with this one */
static void os_beside_end(void) { for (int i = 0; i < 256; i++) { int p = __atomic_exchange_n(&os_beside[i], 0, __ATOMIC_ACQ_REL); if (p) os_kill(p); } }
static void os_beside_put(i64 was, i64 now) { for (int i = 0; i < 256; i++) { int old = (int)was; if (__atomic_compare_exchange_n(&os_beside[i], &old, (int)now, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return; } }
static void os_exit(int code) { os_beside_end(); _exit(code); }
static char *os_reserve(u64 n) {
  void *r = mmap(0, n, 3, 0x1042, -1, 0);
  return r == (void *)-1 ? 0 : r;
}
static int os_commit(char *p, u64 n) { return 1; }
#define os_block os_reserve
static void os_block_end(char *p, u64 n) { munmap(p, (unsigned long)n); }
#define OS_PLATFORM 2
#endif
#if defined(__APPLE__) || defined(FOREIGN)
extern int pthread_attr_init(void *);
extern int pthread_attr_setstacksize(void *, unsigned long);
extern int pthread_create(void **, const void *, void *(*)(void *), void *);
extern int pthread_join(void *, void **);
static int os_begin_thread(void **thread, void *(*f)(void *), void *with, u64 stack) {
  char attributes[64] __attribute__((aligned(16)));
  pthread_attr_init(attributes);
  pthread_attr_setstacksize(attributes, stack);
  return !pthread_create(thread, attributes, f, with);
}
#ifdef TASKS
extern int pthread_mutex_lock(void *);
extern int pthread_mutex_unlock(void *);
extern int pthread_cond_wait(void *, void *);
extern int pthread_cond_signal(void *);
extern long sysconf(int);
typedef struct { u64 kind, more[7]; } os_mutex;
typedef struct { u32 ready; os_mutex signal; } os_bell; /* one thread sleeps until another one rings */
#if defined(__APPLE__)
#define OS_MUTEX {0x32AAABA7}
#define OS_BELL {0, {0x3CB0B1BB}}
#else
#define OS_MUTEX {0}
#define OS_BELL {0}
#endif
static void os_lock(os_mutex *m) { pthread_mutex_lock(m); }
static void os_unlock(os_mutex *m) { pthread_mutex_unlock(m); }
static void os_sleep(os_bell *b, os_mutex *m) { while (!b->ready) pthread_cond_wait(&b->signal, m); b->ready = 0; } /* m is locked before and after */
static void os_ring(os_bell *b) { b->ready = 1; pthread_cond_signal(&b->signal); }
static void rt_worker(void *job);
static void *os_begin(void *job) { rt_worker(job); return 0; }
static int os_thread(void *job) { void *thread; return os_begin_thread(&thread, os_begin, job, 1ull << 28); }
static int os_processors(void) {
#if defined(__APPLE__)
  return (int)sysconf(58);
#else
  return (int)sysconf(84);
#endif
}
#endif
#endif

/* ---------- memory: one stack of scopes ---------- */
#if !defined(__APPLE__)
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, __SIZE_TYPE__ n) { char *a = d; while (n--) *a++ = (char)c; return d; }
void *memmove(void *d, const void *s, __SIZE_TYPE__ n) { char *a = d; const char *b = s; if (a < b) while (n--) *a++ = *b++; else while (n--) a[n] = b[n]; return d; }
int memcmp(const void *x, const void *y, __SIZE_TYPE__ n) { const unsigned char *a = x, *b = y; for (; n--; a++, b++) if (*a != *b) return *a - *b; return 0; }
#else
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memset(void *, int, __SIZE_TYPE__);
int memcmp(const void *, const void *, __SIZE_TYPE__);
#endif
static void rt_copy(char *d, const char *s, i64 n) { for (i64 i = 0; i < n; i++) d[i] = s[i]; }

static char rt_out[1 << 16];
static i64 rt_outn;
#ifdef TASKS
static os_mutex rt_output = OS_MUTEX; /* for rt_out */
#define OUTPUT_BEGIN os_lock(&rt_output)
#define OUTPUT_END os_unlock(&rt_output)
#else
#define OUTPUT_BEGIN
#define OUTPUT_END
#endif
static void rt_flush_(void) { os_write(1, rt_out, rt_outn); rt_outn = 0; }
static void rt_flush(void) { OUTPUT_BEGIN; rt_flush_(); OUTPUT_END; }
static void rt_exit(int code) { rt_flush(); os_exit(code); }
static i64 rt_cstr(const char *s) { i64 n = 0; while (s[n]) n++; return n; }
__attribute__((noreturn, cold, noinline)) static void rt_stop(const char *where, const char *why) {
  OUTPUT_BEGIN; /* for good: the first one that stops is the one that says why */
  rt_flush_();
  os_write(2, where, rt_cstr(where));
  os_write(2, ": stopped: ", 11);
  os_write(2, why, rt_cstr(why));
  os_write(2, "\n", 1);
  for (;;) os_exit(101);
}
static void rt_need(i64 n) {
  if (rt_end - rt_top >= n) return;
  u64 more = ((u64)n + 0xFFFFF) & ~0xFFFFFull;
  if ((u64)(rt_end - rt_base) + more > rt_text_room || !os_commit(rt_end, more)) rt_stop("program", "out of memory");
  rt_end += more;
}
/* a string leaving its scope moves down to the start of that scope */
static str rt_keep(char *mark, str s) {
  if (s.p >= mark && s.p < rt_end) {
    rt_copy(mark, s.p, s.n);
    s.p = mark;
    rt_top = mark + s.n;
  } else rt_top = mark;
  return s;
}

/* ---------- objects ---------- */
/* Every object stands in a tree: its parent is another object, or a block of the running code. What a block owns ends with it, whole trees at once.
   An object lives as long as something holds it. refs counts the fields and elements that do. Variables are not counted: what only variables
   hold belongs to a block that ends after them. So nothing is counted while functions pass objects around, and trees cost one count per object.

   What an object refers to never ends before it. That is why a stored object moves to the holder that lives longer, and it is the reason
   why a reference is just a number and needs no check of its age. Only destroy ends something that is still held: the object then stays
   as an empty shell for as long as something refers to it, and reads as null.

   When the last field lets go of an object, a variable may still hold it. It goes to the block of the running round of a loop, if it was made
   after that loop began: then no variable outside of the loop can hold it, except those the loop itself gives a value, and they are looked
   after when the round ends. If it is older, an outer loop is tried. If there is none, it stays in the block it lived in.

   Objects that refer to each other in a circle keep their counts. When a parent lets go of an object that others still refer to, it becomes a suspect.
   Before memory would grow to twice what is in use, all suspects are tried together: without the references among them, is anything left?
   If not, they go too. */
#define HP_REGION (1ull << 35)
#define BLOCKS (1u << 20)
typedef struct { u32 parent, child, next, prev, birth; u32 cls : 8, refs : 6, kind : 2, holds : 5, type : 11; } rt_obj;
/* parent, child, next, prev: numbers of objects, in units of 8 bytes. 0: none
   birth: how many loops had begun. never later than that of a child. a block that is a round of a loop: the number of the loop. prev of a block: the innermost round
   next of a block: the size of what rt_collect put into it, in units of 8 bytes
   type: which references are in it, see rt_walk. 0: none */
enum { LIST = 1, BLOCK = 2, ENDED = 3 }; /* kind */
enum {
  OUT = 1,     /* something in it refers to an object that is not its child. set in everything above it too */
  SHARED = 2,  /* it, or something in it, is referred to by something that is not its parent. set in everything above it too */
  SUSPECT = 4, /* its parent may not refer to it */
  MARK = 8, TREE = 16 /* only used while a tree is looked at */
};
#ifndef MANY /* the tests try smaller limits */
#define MANY 63 /* refs: so many that they are counted in a table */
#define DEEP 24 /* what stands deeper gets a place near the top of its tree */
#define AGES 0xFFFFFFFFu /* the last number for a loop */
#define HEAP (1 << 20) /* less memory than this is not worth a look */
#define GROW 2
#endif
typedef u32 ref; /* what a field or an element holds */
typedef struct { rt_obj h; char *n, *p, *cap; int cls; } rt_list; /* n and cap are numbers kept as pointers so that writing an int element cannot change them */
typedef struct { u32 *p; u64 n, room; } rt_row; /* a row of numbers that grows */
typedef struct {
  char *top[2], *end[2]; /* 0: the elements of lists, 1: objects */
  void *free[2][160];
  i64 used; /* bytes in use, without what rt_collect has found and what ends with its block */
  i64 used_ok;
  u32 age; /* how many loops have begun */
  int changed; /* a reference went away from something that others still refer to. only that can leave a circle behind */
  u32 (*many)[2]; /* object, count */
  u64 many_n, many_size;
  rt_row suspects;
#ifdef TASKS
  u32 pieces, now, handles; /* its memory, the piece that new objects come from, its Tasks and Channels */
  int step[2]; /* the size of the next piece */
#endif
} rt_heap;
static char *rt_region[2]; /* object 0 is an ended one: null */
#define bf_base rt_region[0]
#define hp_base rt_region[1]
static LOCAL rt_heap rt_h;
#define hp_free rt_h.free
#define rt_used rt_h.used
#define rt_age rt_h.age
static LOCAL u32 rt_blocks; /* the next block */
#ifdef TASKS
static LOCAL u32 rt_blocks_from, rt_blocks_end;
static LOCAL char *rt_row_usable, *rt_row_end; /* the memory for the blocks of this thread */
#define IN_HEAP(p) ((p) >= hp_base && (p) < hp_base + HP_REGION)
#else
#define rt_blocks_from 0
#define rt_blocks_end BLOCKS
#define IN_HEAP(p) ((p) >= hp_base && (p) < rt_h.end[1])
#endif
#define AT(i) ((rt_obj *)(hp_base + (u64)(i) * 8))
#define NO(o) ((u32)(((char *)(o) - hp_base) >> 3))
#define NTH(b) ((b) * (u32)(sizeof(rt_obj) / 8)) /* the number of block b */
#define RARE(x) __builtin_expect(!!(x), 0)
typedef void rt_visit(rt_obj *o, rt_obj *me, void *with);
static void rt_walk(rt_obj *me, rt_visit *f, void *with); /* calls f for every object that me refers to. part of the written program */

/* sizes: steps of 8 bytes up to 1024, then powers of two */
static inline int hp_class(u64 n) { return n <= 1024 ? (int)((n + 7) / 8) - 1 : 64 - __builtin_clzll(n - 1) - 11 + 128; }
static inline u64 hp_size(int c) { return c < 128 ? ((u64)c + 1) * 8 : 2048ull << (c - 128); }
#ifdef TASKS
/* All tasks take their memory from the same two regions, in pieces of 256 << size bytes. The pieces of a heap go back all at once.
   So a reference is valid in every task, but an object belongs to one task only: the others get copies, see "tasks" */
#define PIECE 256ull
#define SIZES 27
typedef struct { u32 next, used; unsigned char size, obj; } rt_piece; /* next: the number of another one + 1. used: for objects, in units of 8 bytes */
static rt_piece *rt_pieces[2]; /* what is known about the piece that starts at PIECE * i */
static u32 rt_spare[2][SIZES];
static char *rt_unused[2], *rt_usable[2], *rt_until[2]; /* the rest of the region, how much of it can be used already, and its end */
static os_mutex rt_memory = OS_MUTEX;
#define PIECE_AT(obj, i) (rt_region[obj] + (u64)((i) - 1) * PIECE)
static u32 rt_piece_take(int obj, int size) {
  u32 no;
  int k = size;
  os_lock(&rt_memory);
  while (k < SIZES && !rt_spare[obj][k]) k++;
  if (k < SIZES) {
    no = rt_spare[obj][k];
    rt_spare[obj][k] = rt_pieces[obj][no - 1].next;
    while (k > size) { u32 half = no + (1u << --k); rt_pieces[obj][half - 1] = (rt_piece){rt_spare[obj][k]}; rt_spare[obj][k] = half; }
  } else {
    u64 n = PIECE << size;
    if ((u64)(rt_usable[obj] - rt_unused[obj]) < n) {
      u64 more = (n + 0xFFFFF) & ~0xFFFFFull, i = (u64)(rt_usable[obj] - rt_region[obj]) / PIECE;
      if ((u64)(rt_until[obj] - rt_usable[obj]) < more || !os_commit(rt_usable[obj], more) || !os_commit((char *)&rt_pieces[obj][i], more / PIECE * sizeof(rt_piece))) rt_stop("program", "out of memory");
      rt_usable[obj] += more;
    }
    no = (u32)((u64)(rt_unused[obj] - rt_region[obj]) / PIECE) + 1;
    rt_unused[obj] += n;
  }
  os_unlock(&rt_memory);
  rt_pieces[obj][no - 1] = (rt_piece){0, 0, (unsigned char)size, (unsigned char)obj};
  return no;
}
static void rt_pieces_end(u32 no) { /* a whole row. the number of a piece of objects has 1 added at the top */
  if (!no) return;
  os_lock(&rt_memory);
  while (no) {
    int obj = (int)(no >> 31);
    u32 i = no & 0x7FFFFFFF;
    rt_piece *p = &rt_pieces[obj][i - 1];
    no = p->next;
    p->next = rt_spare[obj][p->size];
    rt_spare[obj][p->size] = i;
  }
  os_unlock(&rt_memory);
}
/* every thread has its own row of blocks. they stand at the end of the region of the objects, and can be used as they are needed */
#define THREAD_BLOCKS (4ull << 20) /* 170,000 */
static void rt_thread_begin(void) {
  static char *room; /* for 16 threads at once: Windows is slow at finding addresses when many are taken */
  static int left;
  os_lock(&rt_memory);
  if (!left) {
    room = os_reserve(RT_REGION * 4);
    if (!room) rt_stop("program", "out of memory");
    left = 16;
  }
  rt_base = rt_top = rt_end = room;
  rt_text_room = RT_REGION / 4;
  room += rt_text_room;
  left--;
  if ((u64)(rt_until[1] - rt_usable[1]) < THREAD_BLOCKS) rt_stop("program", "out of memory");
  rt_until[1] -= THREAD_BLOCKS;
  rt_row_usable = rt_until[1];
  os_unlock(&rt_memory);
  rt_row_end = rt_row_usable + THREAD_BLOCKS;
  rt_blocks = rt_blocks_end = (u32)(((u64)(rt_row_usable - rt_region[1]) + sizeof(rt_obj) - 1) / sizeof(rt_obj));
}
__attribute__((noinline, cold)) static void rt_blocks_more(void) {
  if (rt_row_usable == rt_row_end) rt_stop("program", "too many nested calls");
  if (!os_commit(rt_row_usable, 0x10000)) rt_stop("program", "out of memory");
  rt_row_usable += 0x10000;
  rt_blocks_end = (u32)((u64)(rt_row_usable - rt_region[1]) / sizeof(rt_obj));
}
static inline int rt_piece_for(u64 n) { return n <= PIECE ? 0 : 64 - __builtin_clzll(n - 1) - 8; }
__attribute__((noinline)) static void *hp_more(int obj, int c) {
  char **top = &rt_h.top[obj], **end = &rt_h.end[obj];
  u64 n = hp_size(c);
  if ((u64)(*end - *top) < n) {
    int step = rt_h.step[obj], size = rt_piece_for(n), large = size > step;
    if (!large) size = step;
    if (size >= SIZES) rt_stop("program", "out of memory");
    u32 no = rt_piece_take(obj, size);
    rt_piece *p = &rt_pieces[obj][no - 1];
    p->next = rt_h.pieces;
    rt_h.pieces = no | (u32)obj << 31;
    char *from = PIECE_AT(obj, no);
    if (large) { p->used = (u32)(n / 8); return from; } /* the small ones go on where they were */
    if (obj) { if (rt_h.now) rt_pieces[1][rt_h.now - 1].used = (u32)((u64)(*top - PIECE_AT(1, rt_h.now)) / 8); rt_h.now = no; }
    *top = from;
    *end = from + (PIECE << size);
    if (step < 12) rt_h.step[obj]++;
  }
  void *r = *top;
  *top += n;
  return r;
}
#else
static char *hp_first;
__attribute__((noinline)) static void *hp_more(int obj, int c) {
  char **top = &rt_h.top[obj], **end = &rt_h.end[obj], *base = rt_region[obj];
  u64 n = hp_size(c);
  if ((u64)(*end - *top) < n) {
    u64 more = (n + 0xFFFFF) & ~0xFFFFFull;
    if ((u64)(*end - base) + more > HP_REGION || !os_commit(*end, more)) rt_stop("program", "out of memory");
    *end += more;
  }
  void *r = *top;
  *top += n;
  return r;
}
#endif
static inline void *hp_alloc(int obj, int c) {
  void *r = hp_free[obj][c];
  rt_used += (i64)hp_size(c);
  if (RARE(!r)) return hp_more(obj, c);
  hp_free[obj][c] = obj ? (((rt_obj *)r)->next ? (void *)AT(((rt_obj *)r)->next) : 0) : *(anyptr *)r;
  return r;
}
static void hp_raw_free(void *p, int c) { rt_used -= (i64)hp_size(c); *(anyptr *)p = hp_free[0][c]; hp_free[0][c] = p; }
static void *rt_raw(u64 n) { int c = hp_class(n + 16); char *p = hp_alloc(0, c); *(any64 *)p = (u64)c; return p + 16; }
static void rt_raw_end(void *p) { char *b = (char *)p - 16; hp_raw_free(b, (int)*(any64 *)b); }
static inline u64 rt_mix(u64 h) { h ^= h >> 32; h *= 0x9E3779B97F4A7C15ull; h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; return h ^ h >> 32; }
static void rt_widen(rt_row *r) {
  u32 *more = rt_raw((r->room = r->room ? r->room * 2 : 64) * 4);
  for (u64 i = 0; i < r->n; i++) more[i] = r->p[i];
  if (r->p) rt_raw_end(r->p);
  r->p = more;
}
static void rt_add(rt_row *r, u32 x) { if (r->n == r->room) rt_widen(r); r->p[r->n++] = x; }

/* counting */
#define rt_many rt_h.many
#define rt_many_n rt_h.many_n
#define rt_many_size rt_h.many_size
static u64 rt_many_at(u32 no) { u64 i = rt_mix(no) & (rt_many_size - 1); while (rt_many[i][0] && rt_many[i][0] != no) i = (i + 1) & (rt_many_size - 1); return i; }
static void rt_many_put(u32 no, u32 count) { u64 i = rt_many_at(no); rt_many[i][0] = no; rt_many[i][1] = count; }
__attribute__((noinline)) static void rt_many_more(rt_obj *o) {
  if (o->refs == MANY) { rt_many[rt_many_at(NO(o))][1]++; return; }
  if ((rt_many_n + 1) * 2 > rt_many_size) {
    u32 (*old)[2] = rt_many;
    u64 k = rt_many_size;
    rt_many = rt_raw((rt_many_size = k ? k * 2 : 64) * 8);
    for (u64 i = 0; i < rt_many_size; i++) rt_many[i][0] = 0;
    for (u64 i = 0; i < k; i++) if (old[i][0]) rt_many_put(old[i][0], old[i][1]);
    if (old) rt_raw_end(old);
  }
  rt_many_put(NO(o), MANY);
  rt_many_n++;
  o->refs = MANY;
}
static void rt_many_forget(rt_obj *o) {
  u64 i = rt_many_at(NO(o)), m = rt_many_size - 1;
  rt_many[i][0] = 0;
  rt_many_n--;
  for (i = (i + 1) & m; rt_many[i][0]; i = (i + 1) & m) { u32 no = rt_many[i][0]; rt_many[i][0] = 0; rt_many_put(no, rt_many[i][1]); }
}
__attribute__((noinline)) static void rt_many_less(rt_obj *o) {
  if (--rt_many[rt_many_at(NO(o))][1] >= MANY) return;
  rt_many_forget(o);
  o->refs = MANY - 1;
}
static inline void rt_more(rt_obj *o) { if (RARE(o->refs >= MANY - 1)) rt_many_more(o); else o->refs++; }
static inline void rt_less(rt_obj *o) { if (RARE(o->refs == MANY)) rt_many_less(o); else o->refs--; }

/* the tree */
__attribute__((noinline)) static void rt_flag(rt_obj *o, u32 flag) { for (; (o->holds & flag) != flag; o = AT(o->parent)) { o->holds |= flag; if (!o->parent) return; } }
__attribute__((noinline)) static void rt_older(rt_obj *o, u32 birth) { for (; o->kind != BLOCK && o->birth > birth; o = AT(o->parent)) { o->birth = birth; if (!o->parent) return; } }
static inline void rt_attach(rt_obj *to, rt_obj *o) {
  u32 no = NO(o), first = to->child;
  o->parent = NO(to);
  o->prev = 0;
  o->next = first;
  if (first) AT(first)->prev = no;
  to->child = no;
  if (RARE(o->holds & (OUT | SHARED))) rt_flag(to, o->holds & (OUT | SHARED));
  if (RARE(to->birth > o->birth)) rt_older(to, o->birth);
}
static inline void rt_detach(rt_obj *o) {
  if (o->prev) AT(o->prev)->next = o->next; else if (o->parent) AT(o->parent)->child = o->next;
  if (o->next) AT(o->next)->prev = o->prev;
  o->parent = o->next = o->prev = 0;
}
__attribute__((returns_nonnull)) static inline void *rt_new(u64 size, u32 type) {
  int c = hp_class(size);
  rt_obj *o = hp_alloc(1, c);
  any64 *w = (any64 *)(o + 1);
  for (u64 i = 0; i < (size - sizeof(rt_obj) + 7) / 8; i++) w[i] = 0;
  *o = (rt_obj){.birth = rt_age, .cls = (u32)c, .type = type};
  return o;
}
/* the next object of a tree, the object first, then what is in it. only what has the flag is looked into, 0: everything. over: not into o itself */
static rt_obj *rt_step(rt_obj *o, rt_obj *top, u32 flag, int over) {
  u32 n = over ? 0 : o->child;
  for (;;) {
    for (; n; n = AT(n)->next) if (!flag || AT(n)->holds & flag) return AT(n);
    if (o == top) return 0;
    n = o->next;
    o = AT(o->parent);
  }
}
#define EACH(x, top, flag) for (rt_obj *x = top; x; x = rt_step(x, top, flag, 0))
static void rt_mark(rt_obj *top) { EACH(x, top, SHARED) x->holds |= MARK; }
static void rt_unmark(rt_obj *top) { EACH(x, top, SHARED) x->holds &= ~(u32)(MARK | TREE); }

/* suspects */
#define ALL(o, row) for (u64 i_ = 0; i_ < row.n; i_++) for (rt_obj *o = AT(row.p[i_]), *one_ = o; one_; one_ = 0)
#define rt_suspects rt_h.suspects
#define rt_changed rt_h.changed
#define rt_used_ok rt_h.used_ok
static void rt_sift(void) { /* forget those that have ended, or are no suspects any more */
  u64 n = 0;
  ALL(o, rt_suspects) if (o->kind != ENDED && o->holds & SUSPECT) { o->holds &= ~(u32)SUSPECT; rt_suspects.p[n++] = NO(o); }
  rt_suspects.n = n;
  ALL(o, rt_suspects) o->holds |= SUSPECT;
}
static void rt_suspect(rt_obj *o) {
  rt_flag(o, SHARED);
  if (o->holds & SUSPECT) return;
  if (rt_suspects.n == rt_suspects.room) { rt_sift(); if (rt_suspects.n * 2 >= rt_suspects.room) rt_widen(&rt_suspects); }
  o->holds |= SUSPECT;
  rt_add(&rt_suspects, NO(o));
}

/* the block o lives in: one inside another has a higher number and ends earlier. 0: nothing owns it yet.
   an object that stands very deep, as in a long chain, gets a place near the top, so that this never takes long */
static u32 rt_home(rt_obj *o) {
  int n = 0;
  for (rt_obj *top = o;; n++) {
    rt_obj *p = AT(top->parent);
    if (top->parent && p->kind != BLOCK) { top = p; continue; }
    u32 home = top->parent;
    if (n > DEEP) { rt_flag(AT(o->parent), OUT); rt_detach(o); rt_attach(top, o); rt_suspect(o); }
    return home;
  }
}
static void rt_move(rt_obj *to, rt_obj *o) { /* the old parent still refers to it, the new one does too */
  if (o->parent && AT(o->parent)->kind != BLOCK) { rt_flag(AT(o->parent), OUT); o->holds |= SHARED; }
  if (o->parent) rt_detach(o);
  o->holds &= ~(u32)SUSPECT;
  rt_attach(to, o);
}
/* top lives in the block `home` from now on: what it refers to in blocks that end earlier comes along */
static void rt_along(rt_obj *o, rt_obj *me, void *with) {
  if (o->parent == NO(me) || !o->parent || o->holds & MARK || rt_home(o) <= *(u32 *)with) return;
  rt_move(me, o);
  rt_mark(o);
}
__attribute__((noinline)) static void rt_follow(rt_obj *top, u32 home) {
  if (!(top->holds & OUT)) return;
  rt_mark(top);
  EACH(x, top, OUT) rt_walk(x, rt_along, &home);
  rt_unmark(top);
}

/* storing o in a field or an element of h */
__attribute__((noinline)) static void rt_store_far(rt_obj *h, rt_obj *o) {
  if (o->parent == NO(h)) return;
  u32 top = NTH(rt_blocks - 1), home;
  rt_obj *root = h;
  int depth = 0;
  while (root != o && root->parent && AT(root->parent)->kind != BLOCK) { root = AT(root->parent); depth++; }
  if (root == o) { /* h is in o */
    if (!o->parent) rt_attach(AT(top), o);
    rt_flag(h, OUT);
    rt_flag(o, SHARED);
    return;
  }
  home = root->parent;
  if (depth > DEEP) rt_home(h);
  if (!o->parent) { /* new */
    rt_attach(h, o);
    if (home) rt_follow(o, home);
    return;
  }
  int only = AT(o->parent)->kind == BLOCK; /* until now only variables held it */
  u32 was = only ? o->parent : home ? rt_home(o) : 0;
  if (only ? home ? home <= was : was == top : home < was) {
    rt_move(h, o);
    if (home && home < was) rt_follow(o, home);
    return;
  }
  rt_flag(h, OUT);
  rt_flag(o, SHARED);
}
static inline ref rt_store(rt_obj *h, void *v) {
  rt_obj *o = v;
  if (!o) return 0;
  rt_more(o);
  if (!(o->parent | o->child) && !(o->holds & OUT)) rt_attach(h, o);
  else rt_store_far(h, o);
  return NO(o);
}
static inline ref rt_store_new(rt_obj *h, void *v) { /* h is just being built: it does not take what a variable has. Enemy(world:world) must not own the world */
  rt_obj *o = v;
  if (!o) return 0;
  rt_more(o);
  if (!o->parent) rt_attach(h, o);
  else { rt_flag(h, OUT); rt_flag(o, SHARED); }
  return NO(o);
}

/* letting go */
static rt_obj *rt_way_out(rt_obj *o) { /* the block that o goes to when nothing but variables can hold it any more */
  u32 home = rt_home(o), top = rt_blocks - 1, round = AT(NTH(top))->prev;
  if (!home) home = NTH(top);
  if (AT(round)->birth > o->birth) { /* made before this loop began */
    u32 lo = home / NTH(1), hi = round / NTH(1); /* the round of lo is old enough or does not matter, that of hi is not */
    while (hi - lo > 1 && hi > lo) { u32 m = lo + (hi - lo) / 2; if (AT(AT(NTH(m))->prev)->birth <= o->birth) lo = m; else hi = m; }
    round = AT(NTH(lo))->prev;
  }
  return AT(round > home ? round : home);
}
static void rt_leave(rt_obj *o) {
  rt_obj *to = rt_way_out(o);
  rt_detach(o);
  o->holds &= ~(u32)SUSPECT;
  rt_attach(to, o);
}
static void rt_leave_behind(rt_obj *top) { /* top is about to leave. what others may refer to stays with its parent */
  rt_obj *to = AT(top->parent), *next;
  for (rt_obj *o = rt_step(top, top, SHARED, 0); o; o = next) {
    int stays = o->refs > (AT(o->parent)->kind != ENDED) || o->holds & SUSPECT; /* an ended parent refers to nothing */
    next = rt_step(o, top, SHARED, stays);
    if (!stays) continue;
    u32 was = o->holds & SUSPECT;
    rt_move(to, o);
    o->holds |= was;
    rt_suspect(o);
  }
}
static void rt_let_go(rt_obj *o) { /* there is one reference less */
  if (!o->parent || AT(o->parent)->kind == BLOCK) return;
  if (o->refs) { rt_changed = 1; rt_suspect(o); return; }
  if (o->holds & SHARED) rt_leave_behind(o);
  rt_leave(o);
}
static void rt_collect(void);
static inline void rt_tidy(void) { if (RARE(rt_used > rt_used_ok) && rt_changed) rt_collect(); }
__attribute__((noinline)) static void rt_drop_far(rt_obj *o) { rt_let_go(o); rt_tidy(); }
static inline void rt_drop(rt_obj *h, ref r) { /* another value took the place of r in h */
  rt_obj *o = AT(r);
  if (!r) return;
  rt_less(o);
  if (!o->refs || o->parent == NO(h) || o->holds & SUSPECT) rt_drop_far(o);
  else rt_changed = 1;
}

/* are the suspects, and what is in them, only referred to from within? */
static void rt_try(rt_obj *o, rt_obj *me, void *with) { (void)me; (void)with; if (o->holds & TREE) rt_less(o); }
static void rt_tried(rt_obj *o, rt_obj *me, void *with) { (void)me; (void)with; if (o->holds & TREE) rt_more(o); }
static void rt_reach(rt_obj *o, rt_obj *me, void *with) {
  if (o->holds & TREE ? !(o->holds & MARK) : o->parent != NO(me) || !(o->holds & OUT)) return;
  o->holds &= ~(u32)MARK;
  rt_add(with, NO(o));
}
__attribute__((noinline)) static void rt_collect(void) {
  rt_row tops = {0}, stay = {0}, gone = {0}, work = {0};
  rt_sift();
  ALL(o, rt_suspects) { /* MARK: nothing found yet that holds it */
    int over;
    if (!(o->holds & TREE)) for (rt_obj *x = o; x; x = rt_step(x, o, SHARED, over)) { over = x->holds & TREE; x->holds |= TREE | MARK; }
  }
  ALL(o, rt_suspects) if (!(AT(o->parent)->holds & TREE)) rt_add(&tops, NO(o));
  ALL(t, tops) EACH(x, t, OUT | SHARED) rt_walk(x, rt_try, 0);
  ALL(t, tops) EACH(x, t, SHARED) if (x->holds & MARK && x->refs) {
    x->holds &= ~(u32)MARK;
    rt_add(&work, NO(x));
    while (work.n) rt_walk(AT(work.p[--work.n]), rt_reach, &work);
  }
  ALL(t, tops) EACH(x, t, OUT | SHARED) rt_walk(x, rt_tried, 0);
  ALL(t, tops) EACH(x, t, SHARED) {
    int parent_goes = x != t && AT(x->parent)->holds & MARK;
    if (x->holds & MARK) { if (!parent_goes) rt_add(&gone, NO(x)); }
    else if (parent_goes) { rt_add(&stay, NO(x)); rt_add(&stay, t->parent); }
  }
  ALL(t, tops) rt_unmark(t);
  for (u64 i = 0; i < stay.n; i += 2) {
    rt_obj *o = AT(stay.p[i]);
    u32 was = o->holds & SUSPECT;
    rt_move(AT(stay.p[i + 1]), o);
    o->holds |= was;
    rt_suspect(o);
  }
  ALL(o, gone) {
    u64 size = 0;
    EACH(x, o, 0) size += hp_size(x->cls) + (x->kind == LIST && ((rt_list *)x)->p ? hp_size(((rt_list *)x)->cls) : 0);
    rt_leave(o);
    AT(o->parent)->next += (u32)(size / 8);
    rt_used -= (i64)size;
  }
  ALL(o, gone) rt_follow(o, o->parent);
  if (tops.p) rt_raw_end(tops.p);
  if (stay.p) rt_raw_end(stay.p);
  if (gone.p) rt_raw_end(gone.p);
  if (work.p) rt_raw_end(work.p);
  rt_changed = 0;
  rt_used_ok = rt_used * GROW > HEAP ? rt_used * GROW : HEAP;
}

/* ending */
#ifdef TASKS
#define HANDLE 2047 /* the type of a Task and a Channel */
static void rt_handle_ends(rt_obj *o);
#define HANDLE_ENDS(o) if (RARE(o->type == HANDLE)) rt_handle_ends(o);
#else
#define HANDLE_ENDS(o)
#endif
__attribute__((noinline)) static void rt_end_all(rt_obj *top) { /* every child, without recursion: down to the first leaf, then on to its neighbor or back up */
  rt_obj *o = AT(top->child);
  u64 ended = 0;
  top->child = 0;
  for (;;) {
    if (o->child) { rt_obj *c = AT(o->child); o->child = 0; o = c; continue; }
    u32 next = o->next, parent = o->parent;
    if (o->kind == LIST && ((rt_list *)o)->p) hp_raw_free(((rt_list *)o)->p, ((rt_list *)o)->cls);
    if (RARE(o->refs == MANY)) rt_many_forget(o);
    HANDLE_ENDS(o)
    void **list = &hp_free[1][o->cls];
    ended += hp_size((int)o->cls);
    o->kind = ENDED;
    o->parent = 0;
    o->next = *list ? NO(*list) : 0;
    *list = o;
    if (next) o = AT(next);
    else if ((o = AT(parent)) == top) { rt_used -= (i64)ended; return; }
  }
}
static void rt_let_down(rt_obj *o, rt_obj *me, void *with) { /* me ends */
  (void)with;
  if (o->parent == NO(me) || o->holds & MARK) return; /* o ends too */
  rt_less(o);
  if (o->refs) rt_changed = 1; else rt_let_go(o);
}
__attribute__((noinline)) static void rt_end_children(rt_obj *b) {
  if (b->holds & OUT) for (u32 done = 0; b->child != done;) { /* what they were the last to refer to may come into this block too */
    u32 first = b->child;
    for (u32 n = first; n != done; n = AT(n)->next) if (AT(n)->holds & SHARED) rt_mark(AT(n));
    for (u32 n = first; n != done; n = AT(n)->next) if (AT(n)->holds & OUT) EACH(x, AT(n), OUT) rt_walk(x, rt_let_down, 0);
    done = first;
  }
  b->holds = 0;
  rt_used += (i64)b->next * 8;
  b->next = 0;
  if (b->child) rt_end_all(b);
}
/* the last number for a loop was given out: count again from the loops that run now. every object counts as old as the round it lives in */
__attribute__((noinline)) static void rt_count_again(void) {
  u32 age = 0;
  for (u32 b = rt_blocks_from + 1; b < rt_blocks; b++) if (AT(NTH(b))->birth) age++;
  rt_age = age;
#ifdef TASKS
  if (rt_h.now) rt_pieces[1][rt_h.now - 1].used = (u32)((u64)(rt_h.top[1] - PIECE_AT(1, rt_h.now)) / 8);
  for (u32 no = rt_h.pieces; no; no = rt_pieces[no >> 31][(no & 0x7FFFFFFF) - 1].next) if (no >> 31) {
    char *p = PIECE_AT(1, no & 0x7FFFFFFF);
    for (char *end = p + (u64)rt_pieces[1][(no & 0x7FFFFFFF) - 1].used * 8; p < end; p += hp_size(((rt_obj *)p)->cls)) ((rt_obj *)p)->birth = age;
  }
#else
  for (char *p = hp_first; p < rt_h.top[1]; p += hp_size(((rt_obj *)p)->cls)) ((rt_obj *)p)->birth = age;
#endif
  age = 0;
  for (u32 b = rt_blocks_from + 1; b < rt_blocks; b++) {
    rt_obj *top = AT(NTH(b));
    if (top->birth) top->birth = ++age;
    EACH(x, top, 0) if (x != top) x->birth = age;
  }
}
static inline rt_obj *rt_block(void) {
#ifdef TASKS
  if (RARE(rt_blocks == rt_blocks_end)) rt_blocks_more();
#else
  if (RARE(rt_blocks == rt_blocks_end)) rt_stop("program", "too many nested calls");
#endif
  rt_obj *b = AT(NTH(rt_blocks));
  *b = (rt_obj){.prev = AT(NTH(rt_blocks - 1))->prev, .kind = BLOCK};
  rt_blocks++;
  return b;
}
static inline void rt_block_end(rt_obj *b) { if (b->child) rt_end_children(b); rt_blocks--; }
static inline rt_obj *rt_loop(void) { /* the block of the rounds of a loop that begins */
  if (RARE(rt_age >= AGES)) rt_count_again();
  rt_obj *b = rt_block();
  b->birth = ++rt_age;
  b->prev = NO(b);
  return b;
}
static inline void rt_next_round(rt_obj *b) { if (b->child) rt_end_children(b); }

/* a new object that a variable is about to hold: the block owns it */
static inline void *rt_own(rt_obj *block, void *v) {
  rt_obj *o = v;
  if (o && !o->parent) rt_attach(block, o);
  return v;
}
/* v leaves the blocks from `from` on, which are about to end: it is the result, or a variable outside of the loop holds it */
static void rt_out_of(rt_obj *from, void *v) {
  rt_obj *o = v;
  if (!o || !o->parent || o->birth < from->birth || (o->parent != NO(from) && rt_home(o) < NO(from))) return;
  rt_obj *p = AT(o->parent);
  if (p->kind != BLOCK) { rt_flag(p, OUT); o->holds |= SHARED; }
  rt_detach(o);
  o->holds &= ~(u32)SUSPECT;
}
static void rt_out_with(rt_obj *from, void *v) { /* and what it refers to in them */
  rt_obj *o = v;
  if (!o || o->parent || !(o->holds & OUT)) return;
  for (u32 b = NTH(rt_blocks - 1); b >= NO(from); b -= NTH(1)) if (AT(b)->child) { rt_follow(o, NO(from) - 1); return; }
}
/* a round ends and a variable outside of the loop goes on: rt_carry, rt_out_with, the end of the round, rt_carried.
   when something in the round was the last to refer to v, v would leave into this very round: hold it until it is over */
static _Bool rt_carry(rt_obj *round, void *v) {
  rt_obj *o = v;
  rt_out_of(round, v);
  if (!o || !o->parent || o->birth < round->birth) return 0;
  rt_more(o);
  rt_flag(o, SHARED);
  return 1;
}
static void rt_carried(rt_obj *block, void *v, _Bool held) {
  rt_own(block, v);
  if (!held) return;
  rt_less(v);
  if (!((rt_obj *)v)->refs) rt_let_go(v);
}

/* destroy */
static void rt_lost(rt_obj *o, rt_obj *me, void *with) { rt_less(o); rt_changed = 1; if (!o->refs && !(o->holds & MARK) && o->parent != NO(me)) rt_add(with, NO(o)); }
static void rt_destroy(void *v) {
  rt_obj *top = v;
  if (!top || top->kind == ENDED) return;
  if (!top->parent) rt_attach(AT(NTH(rt_blocks - 1)), top);
  rt_row held = {0}, lost = {0};
  rt_mark(top);
  EACH(x, top, 0) rt_walk(x, rt_lost, &lost);
  EACH(x, top, SHARED) if (x != top && x->refs) rt_add(&held, NO(x));
  rt_unmark(top);
  EACH(x, top, 0) {
    if (x->kind == LIST && ((rt_list *)x)->p) { hp_raw_free(((rt_list *)x)->p, ((rt_list *)x)->cls); ((rt_list *)x)->p = 0; }
    HANDLE_ENDS(x)
    x->kind = ENDED;
    x->type = x->holds = 0;
  }
  rt_obj *to = AT(top->parent);
  ALL(o, held) { rt_detach(o); o->holds = SHARED; rt_attach(to, o); if (to->kind != BLOCK) rt_suspect(o); }
  if (held.p) rt_raw_end(held.p);
  if (top->refs) rt_flag(top, SHARED);
  rt_let_go(top);
  ALL(o, lost) rt_let_go(o);
  if (lost.p) rt_raw_end(lost.p);
}

static void rt_destroy_in(ref *p) { /* what a field or an element holds */
  ref r = *p;
  if (!r) return;
  *p = 0;
  rt_less(AT(r));
  if (AT(r)->kind == ENDED) rt_let_go(AT(r)); else rt_destroy(AT(r));
}

/* a variable that holds an ended object is null. when it is used anyway, say why */
static inline void rt_alive(const void *v, const char *w) { if (RARE(v && ((const rt_obj *)v)->kind == ENDED)) rt_stop(w, "used an object that has ended"); }
#define RT_HERE(v) do { if (RARE(v && ((rt_obj *)v)->kind == ENDED)) v = 0; } while (0)
__attribute__((noreturn, cold, noinline)) static void rt_bad_ref(ref r, const char *w) { for (;;) rt_stop(w, r ? "used an object that has ended" : "used null"); }
__attribute__((returns_nonnull)) static inline void *rt_load_some(ref r, const char *w) { rt_obj *o = AT(r); if (RARE(o->kind == ENDED)) rt_bad_ref(r, w); return o; }
static inline void *rt_load(ref r) { rt_obj *o = AT(r); return RARE(o->kind == ENDED) ? 0 : o; }
static inline void rt_some(const void *p, const char *w) { if (RARE(!p)) rt_stop(w, "used null"); }

/* text of an object: a child without references */
#ifdef TASKS
static LOCAL int rt_abroad; /* a copy for another task, or of what another one gave: everything that can be reached is copied */
#else
#define rt_abroad 0
#endif
static str rt_store_text(rt_obj *to, str s) {
  if (rt_abroad ? !s.p : !(s.p >= rt_base && s.p < rt_end) && !IN_HEAP(s.p)) return s; /* written in the program */
  int c = hp_class(sizeof(rt_obj) + (u64)s.n);
  rt_obj *o = hp_alloc(1, c);
  *o = (rt_obj){.birth = rt_age, .cls = (u32)c};
  rt_attach(to, o);
  rt_copy((char *)(o + 1), s.p, s.n);
  return (str){(char *)(o + 1), s.n};
}
static void rt_drop_text(str s) { if (IN_HEAP(s.p)) rt_leave((rt_obj *)s.p - 1); } /* another one took its place */
/* text leaving a function whose objects are about to end */
static str rt_keep_copy(char *mark, str s) {
  if (IN_HEAP(s.p)) {
    rt_top = mark;
    rt_need(s.n);
    rt_copy(mark, s.p, s.n);
    rt_top = mark + s.n;
    return (str){mark, s.n};
  }
  return rt_keep(mark, s);
}

/* text a variable holds must not depend on an object that may end */
static str rt_text_out(str s) {
  if (!IN_HEAP(s.p)) return s;
  rt_need(s.n);
  char *p = rt_top;
  rt_copy(p, s.p, s.n);
  rt_top += s.n;
  return (str){p, s.n};
}
/* s=$"{s}...": the new part stands at the end of the text stack, from `from` on. s grows where it stands when nothing is in between.
   else a long one moves to a place of its own with room to grow, so that it is not copied again for every part */
typedef struct { rt_obj h; i64 n, cap; } rt_growing;
#define GROWING(g) ((char *)((g) + 1))
static str rt_append(rt_obj *block, rt_growing **at, str s, char *from) {
  rt_growing *g = *at;
  i64 k = rt_top - from, n = s.n + k;
  if (s.p + s.n == from && s.p >= rt_base) return (str){s.p, n};
  if (n <= 256 && !(g && s.p == GROWING(g))) { /* short: put it in front of the new part */
    rt_need(s.n);
    for (i64 i = k - 1; i >= 0; i--) from[s.n + i] = from[i];
    rt_copy(from, s.p, s.n);
    rt_top += s.n;
    return (str){from, n};
  }
  if (!g || s.p != GROWING(g) || s.n != g->n || n > g->cap) {
    i64 room = n * 2 + 64;
    g = *at = (rt_growing *)hp_alloc(1, hp_class(sizeof *g + (u64)room));
    g->h = (rt_obj){.birth = rt_age, .cls = (u32)hp_class(sizeof *g + (u64)room)};
    g->cap = room;
    rt_copy(GROWING(g), s.p, s.n);
    rt_attach(block, &g->h);
  }
  rt_copy(GROWING(g) + s.n, from, k);
  g->n = n;
  rt_top = from;
  return (str){GROWING(g), n};
}
/* the end of a round of a loop: of the text above mark only what these variables hold stays, moved together */
static void rt_keep_texts(char *mark, str **t, rt_growing ***own, int n) {
  str *a[64];
  int k = 0;
  for (int i = 0; i < n; i++) {
    if (own[i] && *own[i] && t[i]->p == GROWING(*own[i])) continue;
    *t[i] = rt_text_out(*t[i]);
    if (t[i]->p + t[i]->n <= mark || t[i]->p >= rt_end || t[i]->p < rt_base) continue;
    int j = k++;
    for (; j > 0 && a[j - 1]->p > t[i]->p; j--) a[j] = a[j - 1];
    a[j] = t[i];
  }
  char *to = mark;
  for (int i = 0; i < k;) {
    const char *p = a[i]->p < mark ? mark : a[i]->p, *e = a[i]->p + a[i]->n; /* one from before the loop may have grown past mark */
    int j = i + 1;
    for (; j < k && a[j]->p <= e; j++) if (a[j]->p + a[j]->n > e) e = a[j]->p + a[j]->n;
    if (to != p) rt_copy(to, p, e - p);
    for (; i < j; i++) a[i]->p = to + (a[i]->p - p);
    to += e - p;
  }
  rt_top = to;
}

/* ---------- lists ---------- */
static rt_list *rt_list_new(void) { rt_list *l = rt_new(sizeof(rt_list), 0); l->h.kind = LIST; return l; }
static rt_list *rt_refs_new(void) { rt_list *l = rt_list_new(); l->h.type = 1; return l; } /* a list of objects */
__attribute__((noinline)) static void rt_grow(rt_list *l, u64 elem, u64 want) {
  u64 n = (u64)l->n * elem, need = want * elem;
  int c = hp_class(need < 64 ? 64 : need);
  char *p = hp_alloc(0, c);
  rt_copy(p, l->p, (i64)n);
  if (l->p) hp_raw_free(l->p, l->cls);
  l->p = p;
  l->cls = c;
  l->cap = (char *)(hp_size(c) / elem);
}
#define RT_ADD(T, l, v) do { if ((l)->n == (l)->cap) rt_grow(l, sizeof(T), (u64)(l)->n + 1); ((T *)(l)->p)[(u64)(l)->n] = (v); (l)->n = (char *)((u64)(l)->n + 1); } while (0)
/* room for a list whose length is known before it is filled */
static void rt_room(rt_list *l, u64 elem, i64 n, const char *w) {
  if (n <= 0) return;
  if ((u64)n > HP_REGION / 16) rt_stop(w, "out of memory");
  rt_grow(l, elem, (u64)n);
}
static inline void rt_at(const rt_list *l, i64 i, const char *w) { if (__builtin_expect((u64)i >= (u64)l->n, 0)) rt_stop(w, "index out of range"); }

static void rt_check_part(i64 a, i64 b, i64 n, const char *w) { if (a < 0 || b < a || b > n) rt_stop(w, "this part is out of range"); }
static void rt_fill(rt_list *l, const char *p, u64 elem, i64 n) { if (n > 0) { rt_grow(l, elem, (u64)n); rt_copy(l->p, p, n * (i64)elem); l->n = (char *)n; } }
static rt_list *rt_list_from(const char *p, u64 elem, i64 n) { rt_list *l = rt_list_new(); rt_fill(l, p, elem, n); return l; }
static rt_list *rt_slice(const rt_list *l, u64 elem, i64 a, i64 b, const char *w) { rt_check_part(a, b, (i64)l->n, w); return rt_list_from(l->p + (u64)a * elem, elem, b - a); }
static rt_list *rt_slice_refs(const rt_list *l, i64 a, i64 b, const char *w) {
  rt_check_part(a, b, (i64)l->n, w);
  rt_list *r = rt_refs_new();
  if (a < b) rt_grow(r, sizeof(ref), (u64)(b - a));
  for (i64 i = a; i < b; i++) { ref x = rt_store_new(&r->h, rt_load(((ref *)l->p)[i])); RT_ADD(ref, r, x); }
  return r;
}
static void rt_gap(rt_list *l, u64 elem, i64 i, const char *w) { /* one more element at i */
  i64 n = (i64)l->n;
  if (i < 0 || i > n) rt_stop(w, "index out of range");
  if (l->n == l->cap) rt_grow(l, elem, (u64)n + 1);
  for (i64 k = n * (i64)elem - 1; k >= i * (i64)elem; k--) l->p[k + (i64)elem] = l->p[k];
  l->n = (char *)(n + 1);
}
static void rt_close(rt_list *l, u64 elem, i64 i) { i64 n = (i64)l->n; rt_copy(l->p + (u64)i * elem, l->p + (u64)(i + 1) * elem, (n - i - 1) * (i64)elem); l->n = (char *)(n - 1); }
static void rt_arrange(rt_list *l, u64 elem, const rt_list *order, const char *w) { /* element order[i] goes to i */
  i64 n = (i64)l->n;
  if ((i64)order->n != n) rt_stop(w, "the list changed while it was being sorted");
  char *t = rt_raw((u64)n * elem);
  for (i64 i = 0; i < n; i++) { i64 j = ((const i64 *)order->p)[i]; if ((u64)j >= (u64)n) rt_stop(w, "index out of range"); rt_copy(t + (u64)i * elem, l->p + (u64)j * elem, (i64)elem); }
  rt_copy(l->p, t, n * (i64)elem);
  rt_raw_end(t);
}

/* numbers are put in order by their bytes, from the lowest one on: stable, and faster than comparing */
static double rt_nan(void);
static inline u64 rt_key_float(double x) { union { double d; u64 u; } v = {x}; return x != x ? ~0ull : v.u >> 63 ? ~v.u : v.u | 1ull << 63; } /* nan is the last */
static inline double rt_float_key(u64 k) { union { u64 u; double d; } v = {k >> 63 ? k & ~(1ull << 63) : ~k}; return k == ~0ull ? rt_nan() : v.d; }
#define RT_BYTES 256 /* fewer are compared */
typedef struct { u64 k; i64 i; } rt_ranked;
typedef struct { u64 k; str s; } rt_begins; /* k: the first 8 bytes, the first one is the highest */
static inline u64 rt_begin(str s) { u64 k = 0; if (s.n >= 8) return __builtin_bswap64(*(const any64 *)s.p); for (i64 i = 0; i < s.n; i++) k |= (u64)(unsigned char)s.p[i] << (56 - 8 * i); return k; }
static int rt_counted(const char *a, i64 n, int step, u32 (*c)[256]) { /* how often each byte stands at each of the 8 places. 0: they are in order already */
  int turned = 0;
  u64 was = 0;
  for (int i = 0; i < 8; i++) for (int j = 0; j < 256; j++) c[i][j] = 0;
  for (i64 i = 0; i < n; i++) {
    u64 k = *(const any64 *)(a + i * step);
    turned |= k < was;
    was = k;
    for (int j = 0; j < 8; j++) c[j][k >> (j * 8) & 255]++;
  }
  return turned;
}
#define RT_BY_BYTES(NAME, TYPE, KEY) \
static TYPE *NAME(TYPE *a, TYPE *b, i64 n) { /* gives a or b: where they are in order */ \
  u32 c[8][256]; \
  if (n >> 32 || !rt_counted((const char *)a, n, sizeof(TYPE), c)) return a; \
  for (int j = 0; j < 8; j++) { \
    u32 to[256], sum = 0; \
    int only = 0; \
    for (int i = 0; i < 256; i++) { only |= c[j][i] == (u32)n; to[i] = sum; sum += c[j][i]; } \
    if (only) continue; \
    for (i64 i = 0; i < n; i++) b[to[KEY >> (j * 8) & 255]++] = a[i]; \
    TYPE *t = a; a = b; b = t; \
  } \
  return a; \
}
RT_BY_BYTES(rt_sorted_numbers, u64, a[i])
RT_BY_BYTES(rt_sorted_ranks, rt_ranked, a[i].k)

/* ---------- Map and Set ---------- */
/* the entries stand in the order they were put in, each starts with the hash of its key, 0 = removed.
   the index is a table of a power of two: place of the entry + 1, and the hash again */
typedef struct { rt_obj h; rt_list *e, *x; u64 live, last; } rt_map; /* last: the entry found last, + 1: get(k) is often followed by put(k,...) */
static u64 rt_hash_text(str s) {
  u64 h = (u64)s.n * 0x9E3779B97F4A7C15ull;
  if (!s.p) return 7;
  i64 i = 0;
  for (; i + 8 <= s.n; i += 8) h = rt_mix(h ^ *(const any64 *)(s.p + i));
  u64 last = 0;
  for (int k = 0; i < s.n; i++, k += 8) last |= (u64)(unsigned char)s.p[i] << k;
  return rt_mix(h ^ last);
}
static u64 rt_hash_float(double x) { union { double d; u64 u; } v = {x == 0 ? 0 : x}; return x != x ? 11 : rt_mix(v.u); }
static inline u32 rt_short(u64 h) { u32 s = (u32)h; return s ? s : 1; }
static rt_map *rt_map_new(u32 type) {
  rt_map *m = rt_new(sizeof *m, type);
  m->e = rt_list_new();
  m->x = rt_list_new();
  rt_attach(&m->h, &m->e->h);
  rt_attach(&m->h, &m->x->h);
  return m;
}
static rt_map *rt_map_copy(const rt_map *a, u64 size) {
  rt_map *m = rt_map_new(a->h.type);
  rt_fill(m->e, a->e->p, size, (i64)a->e->n);
  rt_fill(m->x, a->x->p, 8, (i64)a->x->n);
  m->live = a->live;
  return m;
}
static i64 rt_map_room(rt_map *m, u64 size, u32 h) { /* a new entry at the end, already in the index */
  rt_list *e = m->e, *x = m->x;
  if (((u64)e->n + 1) * 2 > (u64)x->n) { /* leave out the removed ones and make a larger index */
    u64 w = 0, n = 16;
    for (u64 i = 0; i < (u64)e->n; i++) if (*(any32 *)(e->p + i * size)) { if (w != i) rt_copy(e->p + w * size, e->p + i * size, (i64)size); w++; }
    e->n = (char *)w;
    m->last = 0;
    while (n < w * 3 + 3) n *= 2;
    x->n = 0;
    if ((u64)x->cap < n) rt_grow(x, 8, n);
    x->n = (char *)n;
    any64 *t = (any64 *)x->p;
    for (u64 i = 0; i < n; i++) t[i] = 0;
    for (u64 i = 0; i < w; i++) { u32 k = *(any32 *)(e->p + i * size); u64 j = k & (n - 1); while (t[j]) j = (j + 1) & (n - 1); t[j] = (i + 1) << 32 | k; }
  }
  if (e->n == e->cap) rt_grow(e, size, (u64)e->n + 1);
  u64 at = (u64)e->n, n = (u64)x->n, j = h & (n - 1);
  any64 *t = (any64 *)x->p;
  while (t[j]) j = (j + 1) & (n - 1);
  t[j] = (at + 1) << 32 | h;
  e->n = (char *)(at + 1);
  return (i64)at;
}

/* ---------- clone ---------- */
/* a copy of an object with everything it owns. what refers to something inside refers to its copy, what is outside stays the same */
typedef struct { rt_obj *top; u32 few[8][2]; u32 (*more)[2]; u64 n, size, loose; } rt_copies;
typedef void *rt_cloner(void *, rt_copies *, u64);
static int rt_inside(rt_obj *o, rt_obj *in) { for (;; o = AT(o->parent)) { if (o == in || o->holds & MARK) return 1; if (!o->parent) return 0; } }
static rt_obj *rt_copy_of(rt_copies *c, rt_obj *o) {
  u32 no = NO(o);
  if (!c->more) { for (u64 i = 0; i < c->n; i++) if (c->few[i][0] == no) return AT(c->few[i][1]); return 0; }
  for (u64 i = rt_mix(no) & (c->size - 1); c->more[i][0]; i = (i + 1) & (c->size - 1)) if (c->more[i][0] == no) return AT(c->more[i][1]);
  return 0;
}
static void rt_copied(rt_copies *c, void *from, void *to) {
  if (!c->more && c->n < 8) { c->few[c->n][0] = NO(from); c->few[c->n++][1] = NO(to); return; }
  if (!c->more || c->n * 2 > c->size) {
    u32 (*old)[2] = c->more ? c->more : c->few;
    u64 k = c->more ? c->size : c->n;
    c->size = c->more ? c->size * 4 : 64;
    u32 (*t)[2] = rt_raw(c->size * 8);
    for (u64 i = 0; i < c->size; i++) t[i][0] = 0;
    for (u64 i = 0; i < k; i++) if (old[i][0]) { u64 j = rt_mix(old[i][0]) & (c->size - 1); while (t[j][0]) j = (j + 1) & (c->size - 1); t[j][0] = old[i][0]; t[j][1] = old[i][1]; }
    if (c->more) rt_raw_end(c->more);
    c->more = t;
  }
  u64 j = rt_mix(NO(from)) & (c->size - 1);
  while (c->more[j][0]) j = (j + 1) & (c->size - 1);
  c->more[j][0] = NO(from);
  c->more[j][1] = NO(to);
  c->n++;
}
static ref rt_clone_ref(rt_copies *c, void *from, void *to, ref r, rt_cloner *f) { /* from holds r, to is the copy of from */
  rt_obj *o = AT(r), *me = to, *k;
  if (o->kind == ENDED) return 0;
  int own = o->parent == NO(from);
  if (!(k = rt_copy_of(c, o))) {
    if (!own && !rt_abroad && !rt_inside(o, c->top)) return rt_store_new(me, o);
    k = f(o, c, 0);
    if (!own) c->loose++;
  } else if (own && !k->parent && o != c->top && !(rt_abroad && k->holds & TREE)) c->loose--;
  rt_more(k);
  if (own && !k->parent && o != c->top) rt_attach(me, k);
  else if (k->parent != NO(me)) { rt_flag(me, OUT); rt_flag(k, SHARED); }
  return NO(k);
}
/* what a variable had when the object was built is still in a block. when nothing else refers to it, it is copied too: MARK */
typedef struct { rt_obj *root; rt_row found; } rt_with;
static void rt_found(rt_obj *o, rt_obj *me, void *with) {
  (void)me;
  rt_with *w = with;
  if (o->holds & TREE || o == w->root || o->kind == ENDED || !o->parent || AT(o->parent)->kind != BLOCK) return;
  o->holds |= TREE | MARK;
  rt_add(&w->found, NO(o));
}
static void rt_elsewhere(rt_obj *o, rt_obj *me, void *with) { (void)me; if (o->holds & TREE && o->holds & MARK) { o->holds &= ~(u32)MARK; rt_add(with, NO(o)); } }
__attribute__((noinline)) static rt_row rt_only_here(rt_obj *top) {
  rt_with w = {.root = top};
  rt_row work = {0};
  while (w.root->parent && AT(w.root->parent)->kind != BLOCK) w.root = AT(w.root->parent);
  EACH(x, top, OUT) rt_walk(x, rt_found, &w);
  for (u64 i = 0; i < w.found.n; i++) EACH(x, AT(w.found.p[i]), OUT) rt_walk(x, rt_found, &w);
  if (!w.found.n) return w.found;
  EACH(x, top, OUT) rt_walk(x, rt_try, 0);
  ALL(o, w.found) EACH(x, o, OUT) rt_walk(x, rt_try, 0);
  ALL(o, w.found) if (o->refs && o->holds & MARK) { o->holds &= ~(u32)MARK; rt_add(&work, NO(o)); }
  while (work.n) { rt_obj *o = AT(work.p[--work.n]); EACH(x, o, OUT) rt_walk(x, rt_elsewhere, &work); }
  EACH(x, top, OUT) rt_walk(x, rt_tried, 0);
  ALL(o, w.found) EACH(x, o, OUT) rt_walk(x, rt_tried, 0);
  ALL(o, w.found) o->holds &= ~(u32)TREE;
  if (work.p) rt_raw_end(work.p);
  return w.found;
}
static void *rt_clone(void *o, rt_cloner *f, u64 skip) {
  rt_copies c = {.top = o};
  rt_row with = {0};
  if (!o) return 0;
  if (((rt_obj *)o)->holds & OUT) with = rt_only_here(o);
  rt_obj *r = f(o, &c, skip);
  if (with.p) { ALL(x, with) x->holds &= ~(u32)MARK; rt_raw_end(with.p); }
  if (c.loose) { /* copies whose owner does not refer to them */
    u32 (*t)[2] = c.more ? c.more : c.few;
    for (u64 i = 0; i < (c.more ? c.size : c.n); i++) if (t[i][0] && AT(t[i][1]) != r && !AT(t[i][1])->parent) { rt_attach(r, AT(t[i][1])); rt_suspect(AT(t[i][1])); }
  }
  if (c.more) rt_raw_end(c.more);
  return r;
}

/* ---------- comparing objects that can refer back to themselves ---------- */
static LOCAL int rt_deep, rt_steps; /* comparisons inside each other, and those of objects that several refer to: only they can come back */
static LOCAL int rt_hash_deep, rt_hash_left;
static LOCAL rt_copies rt_pairs;
static int rt_met(rt_obj *a, rt_obj *b) { /* is this pair already being compared, or was it equal? then it makes no difference */
  rt_copies *c = &rt_pairs;
  u32 x = NO(a), y = NO(b);
  if (!c->more) { for (u64 i = 0; i < c->n; i++) if (c->few[i][0] == x && c->few[i][1] == y) return 1; }
  else for (u64 i = rt_mix(x) & (c->size - 1); c->more[i][0]; i = (i + 1) & (c->size - 1)) if (c->more[i][0] == x && c->more[i][1] == y) return 1;
  rt_copied(c, a, b);
  return 0;
}
static void rt_forget_pairs(void) { if (rt_pairs.more) rt_raw_end(rt_pairs.more); rt_pairs = (rt_copies){0}; }

/* ---------- numbers ---------- */
static u64 rt_udiv(u64 a, u64 b, const char *w) { if (!b) rt_stop(w, "integer divided by zero"); return a / b; }
static u64 rt_umod(u64 a, u64 b, const char *w) { if (!b) rt_stop(w, "integer divided by zero"); return a % b; }
static i64 rt_div(i64 a, i64 b, const char *w) {
  if (b == 0) rt_stop(w, "integer divided by zero");
  return b == -1 ? (i64)(0 - (u64)a) : a / b;
}
static i64 rt_mod(i64 a, i64 b, const char *w) {
  if (b == 0) rt_stop(w, "integer divided by zero");
  return b == -1 ? 0 : a % b;
}
static double rt_fmod(double a, double b) {
  if (a != a || b != b || b == 0 || a - a != 0) return 0.0 / 0.0 * (a - a);
  double x = a < 0 ? -a : a, y = b < 0 ? -b : b;
  if (y - y != 0) return a;
  while (x >= y) {
    double t = y;
    while (t + t <= x && t + t > t) t += t;
    x -= t;
  }
  return a < 0 ? -x : x;
}
static i64 rt_f2i(double x) {
  if (x != x) return 0;
  if (x >= 9223372036854775808.0) return 0x7FFFFFFFFFFFFFFFll;
  if (x < -9223372036854775808.0) return -0x7FFFFFFFFFFFFFFFll - 1;
  return (i64)x;
}
static i64 rt_floor(double x) { i64 i = rt_f2i(x); return (double)i > x && i > -0x7FFFFFFFFFFFFFFFll ? i - 1 : i; }
static i64 rt_round(double x) { /* halves go away from zero */
  double a = x < 0 ? -x : x;
  i64 i = rt_floor(a);
  if (a - (double)i >= 0.5) i++;
  return x < 0 ? -i : i;
}
static double rt_scale(double x, i64 n) { /* x * 2^n */
  union { u64 u; double d; } k;
  for (; n > 1023; n -= 1023) { x *= 0x1p1023; if (x - x != 0) return x; }
  for (; n < -1022; n += 969) { x *= 0x1p-969; if (x == 0) return x; } /* not further at once: only the last step may round */
  k.u = (u64)(n + 1023) << 52;
  return x * k.d;
}
static i64 rt_exponent_of(double x) { /* x = m * 2^n with m from 1 up to 2 */
  union { double d; u64 u; } v = {x};
  i64 e = (i64)(v.u >> 52 & 2047);
  if (!x || e == 2047) return 0;
  if (!e) { v.d = x * 0x1p54; return (i64)(v.u >> 52 & 2047) - 1023 - 54; }
  return e - 1023;
}
/* ---------- sine and the others: the same result on every machine ---------- */
static double rt_nan(void) { union { u64 u; double d; } v = {0x7FF8000000000000ull}; return v.d; }
/* x as q quarter turns and a rest between -pi/4 and pi/4, kept in two parts. only the part of 2/pi that matters for x is used */
static int rt_turns(double x, double *rest, double *more) {
  static const u64 two_over_pi[] = {0x0000000000000000ull, 0xA2F9836E4E441529ull, 0xFC2757D1F534DDC0ull, 0xDB6295993C439041ull, 0xFE5163ABDEBBC561ull, 0xB7246E3A424DD2E0ull, 0x06492EEA09D1921Cull, 0xFE1DEB1CB129A73Eull, 0xE88235F52EBB4484ull, 0xE99C7026B45F7E41ull, 0x3991D639835339F4ull, 0x9C845F8BBDF9283Bull, 0x1FF897FFDE05980Full, 0xEF2F118B5A0A6D1Full, 0x6D367ECF27CB09B7ull, 0x4F463F669E5FEA2Dull, 0x7527BAC7EBE5F17Bull, 0x3D0739F78A5292EAull, 0x6BFB5FB11F8D5D08ull, 0x56033046FC7B6BABull, 0xF0CFBC209AF4361Dull, 0xA9E391615EE61B08ull};
  union { double d; u64 u; } v = {x < 0 ? -x : x};
  *rest = x;
  *more = 0;
  if (v.d <= 0.7853981633974483) return 0;
  int e = (int)(v.u >> 52) - 1075, at = e - 2 + 64, w = at >> 6, k = at & 63;
  u64 m = (v.u & 0xFFFFFFFFFFFFFull) | 1ull << 52, part[3];
  for (int i = 0; i < 3; i++) part[i] = k ? two_over_pi[w + i] << k | two_over_pi[w + i + 1] >> (64 - k) : two_over_pi[w + i];
  unsigned __int128 low = (unsigned __int128)m * part[2], middle = (unsigned __int128)m * part[1] + (u64)(low >> 64);
  u64 a = m * part[0] + (u64)(middle >> 64), b = (u64)middle, c = (u64)low; /* x * 2/pi: two bits for the turns, then the rest */
  int q = (int)(a >> 62);
  a = a << 2 | b >> 62;
  b = b << 2 | c >> 62;
  c <<= 2;
  int minus = (int)(a >> 63);
  if (minus) { q++; c = 0 - c; b = ~b + !c; a = ~a + (!c && !b); }
  int z = 0;
  if (!a) { a = b; b = c; c = 0; z = 64; }
  k = __builtin_clzll(a | 1);
  if (k) { a = a << k | b >> (64 - k); b = b << k | c >> (64 - k); }
  double h = rt_scale((double)(a & ~0x7FFull), -64 - z - k), l = rt_scale((double)((a & 0x7FF) << 53 | b >> 11), -117 - z - k);
  const double P = 0x1.921fb54442d18p+0, p = 0x1.1a62633145c07p-54; /* pi/2 in two parts */
  double r = h * P, t = h * 134217729.0, h1 = t - (t - h), h2 = h - h1, P1, P2;
  t = P * 134217729.0;
  P1 = t - (t - P);
  P2 = P - P1;
  l = ((h1 * P1 - r) + h1 * P2 + h2 * P1) + h2 * P2 + h * p + l * P;
  h = r + l;
  l = r - h + l;
  if (minus ^ (x < 0)) { h = -h; l = -l; }
  *rest = h;
  *more = l;
  return (x < 0 ? -q : q) & 3;
}
static double rt_sine_of(double r, double l) {
  double z = r * r;
  return r + (r * z * (-1.0 / 6 + z * (1.0 / 120 + z * (-1.0 / 5040 + z * (1.0 / 362880 + z * (-1.0 / 39916800 + z * (1.0 / 6227020800 + z * (-1.0 / 1307674368000 + z / 355687428096000))))))) + l * (1 - 0.5 * z));
}
static double rt_cosine_of(double r, double l) {
  double z = r * r, half = 0.5 * z, w = 1 - half;
  return w + (((1 - w) - half) + (z * z * (1.0 / 24 + z * (-1.0 / 720 + z * (1.0 / 40320 + z * (-1.0 / 3628800 + z * (1.0 / 479001600 + z * (-1.0 / 87178291200 + z / 20922789888000)))))) - r * l));
}
static double rt_sine(double x) {
  double r, l;
  if (x - x != 0) return rt_nan();
  int q = rt_turns(x, &r, &l);
  if (!q && r * r == 0) return x;
  double v = q & 1 ? rt_cosine_of(r, l) : rt_sine_of(r, l);
  return q & 2 ? -v : v;
}
static double rt_cosine(double x) {
  double r, l;
  if (x - x != 0) return rt_nan();
  int q = rt_turns(x, &r, &l);
  double v = q & 1 ? rt_sine_of(r, l) : rt_cosine_of(r, l);
  return q == 1 || q == 2 ? -v : v;
}
static double rt_tangent(double x) {
  double r, l;
  if (x - x != 0) return rt_nan();
  int q = rt_turns(x, &r, &l);
  if (!q && r * r == 0) return x;
  double s = rt_sine_of(r, l), c = rt_cosine_of(r, l);
  return q & 1 ? -c / s : s / c;
}
static double rt_arc_tangent(double y, double x) { /* the angle of the point x, y */
  static const double known[9][2] = {{0x0.0p+0, 0x0.0p+0}, {0x1.fd5ba9aac2f6ep-4, -0x1.cd37686760c17p-59}, {0x1.f5b75f92c80ddp-3, 0x1.8ab6e3cf7afbdp-57}, {0x1.6f61941e4def1p-2, -0x1.c63aae6f6e918p-56}, {0x1.dac670561bb4fp-2, 0x1.a2b7f222f65e2p-56}, {0x1.1e00babdefeb4p-1, -0x1.928df287a668fp-58}, {0x1.4978fa3269ee1p-1, 0x1.2419a87f2a458p-56}, {0x1.700a7c5784634p-1, -0x1.8c34d25aadef6p-56}, {0x1.921fb54442d18p-1, 0x1.1a62633145c07p-55}}; /* of 0/8 to 8/8 */
  if (x != x || y != y) return rt_nan();
  double p = __builtin_fabs(y), q = __builtin_fabs(x), a, l;
  int turned = p > q;
  if (turned) { double t = p; p = q; q = t; }
  if (p == q && p - p != 0) { a = known[8][0]; l = known[8][1]; }
  else if (p == 0 || q - q != 0) a = l = 0;
  else {
    if (q > 0x1p1000) { p *= 0x1p-60; q *= 0x1p-60; } else if (q < 0x1p-900) { p *= 0x1p120; q *= 0x1p120; }
    int i = (int)(8 * (p / q) + 0.5);
    double c = i / 8.0, t = i ? (p - c * q) / (q + c * p) : p / q, z = t * t;
    double s = t * z * (-1.0 / 3 + z * (1.0 / 5 + z * (-1.0 / 7 + z * (1.0 / 9 + z * (-1.0 / 11 + z * (1.0 / 13 - z / 15)))))) + known[i][1];
    a = known[i][0] + (t + s);
    l = known[i][0] - a + t + s;
  }
  const double P = 0x1.921fb54442d18p+0, r = 0x1.1a62633145c07p-54;
  if (turned) { double t = P - a; l = P - t - a + (r - l); a = t; }
  if (__builtin_signbit(x)) { double t = 2 * P - a; l = 2 * P - t - a + (2 * r - l); a = t; }
  a += l;
  return __builtin_signbit(y) ? -a : a;
}
static double rt_exponential(double x) {
  if (x != x) return x;
  if (x > 709.79) return 1 / 0.0;
  if (x < -745.2) return 0;
  double n = (double)rt_floor(x * 0x1.71547652b82fep+0 + 0.5), h = x - n * 0x1.62e4200000000p-1, l = n * 0x1.fdf473de6af28p-22, r = h - l;
  l = h - r - l;
  double s = r * r * (0.5 + r * (1.0 / 6 + r * (1.0 / 24 + r * (1.0 / 120 + r * (1.0 / 720 + r * (1.0 / 5040 + r * (1.0 / 40320 + r * (1.0 / 362880 + r * (1.0 / 3628800 + r * (1.0 / 39916800 + r * (1.0 / 479001600 + r / 6227020800)))))))))));
  return rt_scale(1 + (r + (s + (l + l * r))), (i64)n);
}
static double rt_logarithm(double x) {
  if (x != x || x < 0) return rt_nan();
  if (x == 0) return -1 / 0.0;
  if (x - x != 0) return x;
  i64 n = rt_exponent_of(x);
  double m = rt_scale(x, -n);
  if (m > 1.4142135623730951) { m *= 0.5; n++; }
  double f = m - 1, s = f / (2 + f), z = s * s, half = 0.5 * f * f;
  double r = z * (2.0 / 3 + z * (2.0 / 5 + z * (2.0 / 7 + z * (2.0 / 9 + z * (2.0 / 11 + z * (2.0 / 13 + z * (2.0 / 15 + z * (2.0 / 17 + z * (2.0 / 19 + z * 2.0 / 21)))))))));
  return (double)n * 0x1.62e4200000000p-1 - ((half - (s * (half + r) + (double)n * 0x1.fdf473de6af28p-22)) - f);
}
static double rt_bits_to_float(i64 bits, i64 size) {
  union { u64 u; double d; } a = {(u64)bits};
  union { u32 u; float f; } b = {(u32)bits};
  return size == 4 ? (double)b.f : a.d;
}
static i64 rt_ipow(i64 a, i64 n, const char *w) {
  if (n < 0) rt_stop(w, "power of an int needs an exponent >= 0");
  u64 r = 1, b = (u64)a;
  for (; n; n >>= 1, b *= b) if (n & 1) r *= b;
  return (i64)r;
}
static double rt_fpow(double a, i64 n) {
  double r = 1;
  u64 k = n < 0 ? 0 - (u64)n : (u64)n;
  for (; k; k >>= 1, a *= a) if (k & 1) r *= a;
  return n < 0 ? 1 / r : r;
}
typedef struct { double h, l; } rt_two; /* one number in two: h rounded, and l, what is missing from it */
static rt_two two_add(rt_two a, rt_two b) { double s = a.h + b.h, k = s - a.h, l = (a.h - (s - k)) + (b.h - k) + (a.l + b.l), h = s + l; return (rt_two){h, l - (h - s)}; }
static rt_two two_times(rt_two a, rt_two b) {
  double p = a.h * b.h, x = a.h * 134217729, y = b.h * 134217729, ah = x - (x - a.h), bh = y - (y - b.h), al = a.h - ah, bl = b.h - bh;
  double l = ((ah * bh - p) + ah * bl + al * bh) + al * bl + (a.h * b.l + a.l * b.h), h = p + l;
  return (rt_two){h, l - (h - p)};
}
static double rt_power(double x, double y) {
  if (y == 0 || x == 1) return 1;
  if (x != x || y != y) return x + y;
  double a = x < 0 ? -x : x, whole = y < 0 ? -y : y;
  int even = whole >= 0x1p53 || (double)(i64)whole != whole || !((i64)whole & 1);
  int minus = __builtin_signbit(x) && !even;
  if (whole - whole != 0) return a == 1 ? 1 : (a > 1) == (y > 0) ? 1 / 0.0 : 0;
  if (a == 0 || a - a != 0) { double r = (a == 0) == (y > 0) ? 0 : 1 / 0.0; return minus ? -r : r; }
  if (x < 0 && whole < 0x1p53 && (double)(i64)whole != whole) return rt_nan();
  if (a == 1) return minus ? -1 : 1;
  i64 n = rt_exponent_of(a);
  double m = rt_scale(a, -n);
  if (m > 1.4142135623730951) { m *= 0.5; n++; }
  rt_two k = two_add((rt_two){m, 0}, (rt_two){1, 0}); /* the logarithm of m from s=(m-1)/(m+1) */
  double f = m - 1, s = f / k.h;
  rt_two t = two_times((rt_two){s, 0}, k), S = {s, ((f - t.h) - t.l) / k.h}, z = two_times(S, S);
  double u = z.h, last = 1.0 / 9 + u * (1.0 / 11 + u * (1.0 / 13 + u * (1.0 / 15 + u * (1.0 / 17 + u * (1.0 / 19 + u * (1.0 / 21 + u * (1.0 / 23 + u * (1.0 / 25 + u / 27))))))));
  rt_two q = two_add((rt_two){0x1.2492492492492p-3, 0x1.2492492492492p-57}, (rt_two){u * last, 0});
  q = two_add((rt_two){0x1.999999999999ap-3, -0x1.999999999999ap-57}, two_times(z, q));
  q = two_add((rt_two){0x1.5555555555555p-2, 0x1.5555555555555p-56}, two_times(z, q));
  q = two_times(S, two_add((rt_two){1, 0}, two_times(z, q)));
  q = two_add(two_times((rt_two){(double)n, 0}, (rt_two){0x1.62e42fefa39efp-1, 0x1.abc9e3b39803fp-56}), (rt_two){2 * q.h, 2 * q.l});
  double r = y * q.h;
  if (r > 800) r = 1 / 0.0;
  else if (r < -800) r = 0;
  else {
    n = rt_floor(r * 0x1.71547652b82fep+0 + 0.5);
    t = two_add(two_times((rt_two){y, 0}, q), two_times((rt_two){-(double)n, 0}, (rt_two){0x1.62e42fefa39efp-1, 0x1.abc9e3b39803fp-56}));
    double e = t.h;
    e = e * e * e * (1.0 / 6 + e * (1.0 / 24 + e * (1.0 / 120 + e * (1.0 / 720 + e * (1.0 / 5040 + e * (1.0 / 40320 + e * (1.0 / 362880 + e * (1.0 / 3628800 + e * (1.0 / 39916800 + e * (1.0 / 479001600 + e / 6227020800))))))))));
    z = two_times(t, t);
    t = two_add((rt_two){1, 0}, two_add(t, two_add((rt_two){z.h / 2, z.l / 2}, (rt_two){e, 0})));
    r = rt_scale(t.h, n);
  }
  return minus ? -r : r;
}
static i64 rt_shl(i64 a, i64 n) { return n < 0 || n > 63 ? 0 : (i64)((u64)a << n); }
static i64 rt_shr(i64 a, i64 n) { return n < 0 || n > 63 ? 0 : (i64)((u64)a >> n); }

/* ---------- text ---------- */
static int rt_cmp(str a, str b) {
  i64 n = a.n < b.n ? a.n : b.n;
  for (i64 i = 0; i < n; i++)
    if (a.p[i] != b.p[i]) return (unsigned char)a.p[i] < (unsigned char)b.p[i] ? -1 : 1;
  return a.n < b.n ? -1 : a.n > b.n;
}
static int rt_eq(str a, str b) {
  if (a.n != b.n) return 0;
  i64 i = 0;
  for (; i + 8 <= a.n; i += 8) if (*(const any64 *)(a.p + i) != *(const any64 *)(b.p + i)) return 0;
  for (; i < a.n; i++) if (a.p[i] != b.p[i]) return 0;
  return 1;
}
static int rt_same(str a, str b) { return !a.p || !b.p ? !a.p && !b.p : rt_eq(a, b); } /* either can be null */
static u32 rt_next(str s, i64 *at) { /* one character. what is not UTF-8 gives U+FFFD */
  const unsigned char *p = (const unsigned char *)s.p + *at;
  i64 left = s.n - *at;
  u32 c = *p;
  int k = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
  if (k == 1) { ++*at; return c; }
  if (!k || left < k) { ++*at; return 0xFFFD; }
  c &= 0x7Fu >> k;
  for (int i = 1; i < k; i++) { if ((p[i] & 0xC0) != 0x80) { ++*at; return 0xFFFD; } c = c << 6 | (p[i] & 63); }
  if ((k == 3 && (c < 0x800 || (c >= 0xD800 && c < 0xE000))) || (k == 4 && (c < 0x10000 || c > 0x10FFFF))) { ++*at; return 0xFFFD; }
  *at += k;
  return c;
}
static str rt_part(str s, i64 a, i64 b, const char *w) {
  rt_check_part(a, b, s.n, w);
  if ((a < s.n && ((unsigned char)s.p[a] & 0xC0) == 0x80) || (b < s.n && ((unsigned char)s.p[b] & 0xC0) == 0x80)) rt_stop(w, "this part cuts a character in two");
  return (str){s.p + a, b - a};
}

static void sb_put(const char *p, i64 n) { rt_need(n); rt_copy(rt_top, p, n); rt_top += n; }
static void sb_c(char c) { sb_put(&c, 1); }
static void sb_char(u32 c) {
  char t[4];
  if (c < 0x80) { sb_c((char)c); return; }
  if (c < 0x800) { t[0] = (char)(0xC0 | c >> 6); t[1] = (char)(0x80 | (c & 63)); sb_put(t, 2); return; }
  if (c < 0x10000) { t[0] = (char)(0xE0 | c >> 12); t[1] = (char)(0x80 | (c >> 6 & 63)); t[2] = (char)(0x80 | (c & 63)); sb_put(t, 3); return; }
  t[0] = (char)(0xF0 | c >> 18); t[1] = (char)(0x80 | (c >> 12 & 63)); t[2] = (char)(0x80 | (c >> 6 & 63)); t[3] = (char)(0x80 | (c & 63));
  sb_put(t, 4);
}
static void sb_fill(char c, i64 n) { while (n-- > 0) sb_c(c); }
static str sb_end(char *s) { return (str){s, rt_top - s}; }
static str rt_join(const rt_list *l, str sep, const char *at) {
  for (i64 i = 0; i < (i64)l->n; i++) if (!((str *)l->p)[i].p) rt_stop(at, "used null");
  i64 n = (i64)l->n, all = 0;
  const str *p = (const str *)l->p;
  for (i64 i = 0; i < n; i++) all += p[i].n + (i ? sep.n : 0);
  rt_need(all);
  char *s = rt_top;
  for (i64 i = 0; i < n; i++) { if (i) sb_put(sep.p, sep.n); sb_put(p[i].p, p[i].n); }
  return sb_end(s);
}
/* C# alignment: n > 0 right-aligns, n < 0 left-aligns. counts characters, not bytes */
static void sb_align(char *s, i64 n) {
  i64 len = 0, w = n < 0 ? -n : n;
  for (char *p = s; p < rt_top; p++) len += ((unsigned char)*p & 0xC0) != 0x80;
  if (len >= w) return;
  i64 pad = w - len, bytes = rt_top - s;
  sb_fill(' ', pad);
  if (n > 0) {
    for (i64 i = bytes - 1; i >= 0; i--) s[i + pad] = s[i];
    for (i64 i = 0; i < pad; i++) s[i] = ' ';
  }
}
/* digits of an unsigned number: group = thousands separators, at least min digits */
static void sb_digits(const char *d, i64 n, i64 min, int group) {
  if (min < n) min = n;
  for (i64 i = 0; i < min; i++) {
    if (group && i && (min - i) % 3 == 0) sb_c(',');
    sb_c(i < min - n ? '0' : d[i - (min - n)]);
  }
}
static i64 rt_utoa(u64 u, char *end) { i64 n = 0; do { *--end = (char)('0' + u % 10); u /= 10; n++; } while (u); return n; }
static void sb_int(i64 v, i64 min, int group) {
  char t[20];
  i64 n = rt_utoa(v < 0 ? 0 - (u64)v : (u64)v, t + 20);
  if (v < 0) sb_c('-');
  sb_digits(t + 20 - n, n, min, group);
}
static void sb_uint(u64 v, i64 min, int group) { char t[20]; i64 n = rt_utoa(v, t + 20); sb_digits(t + 20 - n, n, min, group); }
static void sb_hex(i64 v, i64 min, int upper) {
  const char *h = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  char t[16];
  i64 n = 0;
  u64 u = (u64)v;
  do { t[15 - n++] = h[u & 15]; u >>= 4; } while (u);
  sb_fill('0', min - n);
  sb_put(t + 16 - n, n);
}
static void sb_bool(int b) { if (b) sb_put("true", 4); else sb_put("false", 5); }
static LOCAL int rt_show_deep;
static void sb_escaped(u32 c, u32 quote) {
  static const char from[] = "\n\t\r\\", to[] = "ntr\\";
  for (int i = 0; i < 4; i++) if (c == (u32)from[i]) { sb_c('\\'); sb_c(to[i]); return; }
  if (c == quote) sb_c('\\');
  if (c < 32) { sb_put("\\u{", 3); sb_hex(c, 0, 1); sb_c('}'); } else sb_char(c);
}
static void sb_quoted(str s) {
  if (!s.p) { sb_put("null", 4); return; }
  sb_c('"');
  for (i64 i = 0; i < s.n; i++) if ((unsigned char)s.p[i] < 128) sb_escaped((u32)s.p[i], '"'); else sb_c(s.p[i]);
  sb_c('"');
}
static void sb_quoted_char(u32 c) { sb_c('\''); sb_escaped(c, '\''); sb_c('\''); }
static void sb_cut(char *from, i64 most) { /* not more than that from here on */
  if (rt_top - from <= most) return;
  for (rt_top = from + most; ((unsigned char)*rt_top & 0xC0) == 0x80;) rt_top--;
  sb_put("...", 3);
}

/* ---------- JSON ---------- */
static LOCAL int rt_json_deep;
static void rt_json_nested(const char *at) { if (RARE(++rt_json_deep > 1000)) rt_stop(at, "this has no JSON: it goes around in circles, or is more than 1000 deep"); }
static void sb_json_text(str s) {
  if (!s.p) { sb_put("null", 4); return; }
  sb_c('"');
  for (i64 i = 0, from = 0; i <= s.n; i++) {
    unsigned char c = i < s.n ? (unsigned char)s.p[i] : 0;
    if (i < s.n && c >= 32 && c != '"' && c != '\\') continue;
    if (i > from) sb_put(s.p + from, i - from);
    from = i + 1;
    if (i == s.n) break;
    char e = c == '"' || c == '\\' ? (char)c : c == '\n' ? 'n' : c == '\t' ? 't' : c == '\r' ? 'r' : 0;
    sb_c('\\');
    if (e) sb_c(e); else { sb_put("u00", 3); sb_hex(c, 2, 0); }
  }
  sb_c('"');
}
static str rt_json_pretty(str s) { /* a line for each value, two spaces deeper in each { or [ */
  char *p = rt_top;
  i64 deep = 0;
  int text = 0;
  for (i64 i = 0; i < s.n; i++) {
    char c = s.p[i];
    if (text) { sb_c(c); if (c == '\\') sb_c(s.p[++i]); else text = c != '"'; continue; }
    int opens = c == '{' || c == '[', ends = c == '}' || c == ']';
    if (opens && s.p[i + 1] == c + 2) { sb_put(s.p + i++, 2); continue; }
    deep -= ends;
    if (ends) { sb_c('\n'); sb_fill(' ', deep * 2); }
    sb_c(c);
    text = c == '"';
    deep += opens;
    if (opens || c == ',') { sb_c('\n'); sb_fill(' ', deep * 2); }
    if (c == ':') sb_c(' ');
  }
  return sb_end(p);
}
static void sb_float(double x);
static void sb_json_float(double x) { if (x - x == 0) sb_float(x); else sb_put("null", 4); }
static void sb_json_char(u32 c) { char *p = rt_top; sb_char(c); char t[4]; int n = (int)(rt_top - p); rt_copy(t, p, n); rt_top = p; sb_json_text((str){t, n}); }

static void sb_json_moved(char *to, str s) { /* a text that was made behind to */
  char t[64];
  i64 n = s.n < 64 ? s.n : 64;
  rt_copy(t, s.p, n);
  rt_top = to;
  sb_json_text((str){t, n});
}

/* big integers, only for exact float printing */
typedef struct { int n; u32 w[128]; } big;
static void big_set(big *a, u64 v) { a->n = 0; while (v) { a->w[a->n++] = (u32)v; v >>= 32; } }
static void big_mul(big *a, u32 m) {
  u64 c = 0;
  for (int i = 0; i < a->n; i++) { c += (u64)a->w[i] * m; a->w[i] = (u32)c; c >>= 32; }
  if (c) a->w[a->n++] = (u32)c;
}
static void big_pow10(big *a, int k) { for (; k >= 9; k -= 9) big_mul(a, 1000000000); for (; k > 0; k--) big_mul(a, 10); }
static void big_shl(big *a, int k) {
  int w = k / 32, b = k % 32;
  if (!a->n) return;
  if (b) { u32 c = 0; for (int i = 0; i < a->n; i++) { u32 x = a->w[i]; a->w[i] = x << b | c; c = x >> (32 - b); } if (c) a->w[a->n++] = c; }
  if (w) { for (int i = a->n - 1; i >= 0; i--) a->w[i + w] = a->w[i]; for (int i = 0; i < w; i++) a->w[i] = 0; a->n += w; }
}
static int big_cmp(const big *a, const big *b) {
  if (a->n != b->n) return a->n < b->n ? -1 : 1;
  for (int i = a->n - 1; i >= 0; i--) if (a->w[i] != b->w[i]) return a->w[i] < b->w[i] ? -1 : 1;
  return 0;
}
static void big_add(big *a, const big *b) {
  u64 c = 0;
  int n = a->n > b->n ? a->n : b->n;
  for (int i = 0; i < n; i++) { c += (u64)(i < a->n ? a->w[i] : 0) + (i < b->n ? b->w[i] : 0); a->w[i] = (u32)c; c >>= 32; }
  a->n = n;
  if (c) a->w[a->n++] = (u32)c;
}
static void big_sub(big *a, const big *b) {
  i64 c = 0;
  for (int i = 0; i < a->n; i++) { c += (i64)a->w[i] - (i < b->n ? b->w[i] : 0); a->w[i] = (u32)c; c >>= 32; }
  while (a->n && !a->w[a->n - 1]) a->n--;
}
static u32 big_div(big *a, u32 d) {
  u64 r = 0;
  for (int i = a->n - 1; i >= 0; i--) { r = r << 32 | a->w[i]; a->w[i] = (u32)(r / d); r %= d; }
  while (a->n && !a->w[a->n - 1]) a->n--;
  return (u32)r;
}
static int big_sum_cmp(const big *a, const big *b, const big *s) { big t = *a; big_add(&t, b); return big_cmp(&t, s); }

static u64 rt_split(double x, int *e) {
  union { double d; u64 u; } v = {x};
  u64 m = v.u & 0xFFFFFFFFFFFFFull;
  int k = (int)(v.u >> 52 & 2047);
  if (k) m |= 1ull << 52; else k = 1;
  *e = k - 1075;
  return m;
}
static int rt_special(double x) {
  if (x != x) { sb_put("NaN", 3); return 1; }
  union { double d; u64 u; } v = {x};
  if (v.u >> 63) sb_c('-');
  if (x - x != 0) { sb_put("Infinity", 8); return 1; }
  return 0;
}
/* fewest digits that read back as the same number (Steele-White / dragon4) */
static int rt_shortest(double x, char *out, int *point) {
  int e, k, n = 0, bits = 0;
  u64 m = rt_split(x, &e);
  int even = !(m & 1), edge = m == 1ull << 52 && e > -1074;
  for (u64 t = m; t; t >>= 1) bits++;
  big r, s, hi, lo;
  big_set(&r, m); big_set(&s, 1); big_set(&hi, 1); big_set(&lo, 1);
  big_shl(&r, (e > 0 ? e : 0) + 1 + edge);
  big_shl(&s, (e < 0 ? -e : 0) + 1 + edge);
  big_shl(&hi, (e > 0 ? e : 0) + edge);
  big_shl(&lo, e > 0 ? e : 0);
  double est = (e + bits - 1) * 0.30102999566398119521 - 1e-10;
  k = (int)est;
  if (est > k) k++;
  if (k >= 0) big_pow10(&s, k); else { big_pow10(&r, -k); big_pow10(&hi, -k); big_pow10(&lo, -k); }
  int c = big_sum_cmp(&r, &hi, &s);
  if (even ? c >= 0 : c > 0) k++;
  else { big_mul(&r, 10); big_mul(&hi, 10); big_mul(&lo, 10); }
  for (;;) {
    int d = 0;
    while (big_cmp(&r, &s) >= 0) { big_sub(&r, &s); d++; }
    int a = big_cmp(&r, &lo), b = big_sum_cmp(&r, &hi, &s);
    int low = even ? a <= 0 : a < 0, high = even ? b >= 0 : b > 0;
    if (!low && !high) { out[n++] = (char)('0' + d); big_mul(&r, 10); big_mul(&hi, 10); big_mul(&lo, 10); continue; }
    if (high && (!low || big_sum_cmp(&r, &r, &s) >= 0)) d++;
    out[n++] = (char)('0' + d);
    break;
  }
  *point = k;
  return n;
}
static void sb_float(double x) {
  if (rt_special(x)) return;
  if (x == 0) { sb_c('0'); return; }
  char d[24];
  int point, n = rt_shortest(x, d, &point);
  if (point > 15 || point < -3) {
    sb_c(d[0]);
    if (n > 1) { sb_c('.'); sb_put(d + 1, n - 1); }
    sb_put(point > 0 ? "E+" : "E-", 2);
    sb_int(point > 0 ? point - 1 : 1 - point, 2, 0);
    return;
  }
  for (int i = 0; i < point; i++) sb_c(i < n ? d[i] : '0');
  if (point <= 0) sb_c('0');
  if (n > point) { sb_c('.'); sb_fill('0', -point); sb_put(d + (point > 0 ? point : 0), n - (point > 0 ? point : 0)); }
}
/* exactly dec decimals, halves away from zero */
static void sb_fixed(double x, i64 dec, int group) {
  if (rt_special(x)) return;
  int e, n = 0;
  big a;
  char d[720];
  big_set(&a, rt_split(x, &e));
  big_pow10(&a, (int)dec);
  if (e >= 0) big_shl(&a, e);
  else {
    big half;
    big_set(&half, 1);
    big_shl(&half, -e - 1);
    big_add(&a, &half);
    int w = -e / 32, b = -e % 32;
    if (w >= a.n) a.n = 0;
    else {
      for (int i = 0; i < a.n - w; i++) a.w[i] = b ? (u32)((a.w[i + w] >> b) | (i + w + 1 < a.n ? (u64)a.w[i + w + 1] << (32 - b) : 0)) : a.w[i + w];
      a.n -= w;
      while (a.n && !a.w[a.n - 1]) a.n--;
    }
  }
  while (a.n) { u32 r = big_div(&a, 1000000000); for (int i = 0; i < 9; i++) { d[719 - n++] = (char)('0' + r % 10); r /= 10; } }
  while (n && d[720 - n] == '0') n--;
  while (n <= dec) d[719 - n++] = '0';
  sb_digits(d + 720 - n, n - dec, 0, group);
  if (dec) { sb_c('.'); sb_put(d + 720 - dec, dec); }
}

/* d.ddd E+000, halves away from zero */
static void sb_exponent(double x, i64 dec) {
  if (rt_special(x)) return;
  int e, point = 1;
  char d[104];
  i64 n = 0;
  if (x == 0) { for (; n <= dec; n++) d[n] = '0'; }
  else {
    big r, s;
    rt_shortest(x, d, &point);
    big_set(&r, rt_split(x, &e));
    big_set(&s, 1);
    if (e > 0) big_shl(&r, e); else big_shl(&s, -e);
    if (point > 1) big_pow10(&s, point - 1); else big_pow10(&r, 1 - point);
    if (big_cmp(&r, &s) < 0) { big_mul(&r, 10); point--; } /* 9.99...: the shortest form had gone up */
    for (; n <= dec; n++) { int k = 0; while (big_cmp(&r, &s) >= 0) { big_sub(&r, &s); k++; } d[n] = (char)('0' + k); big_mul(&r, 10); }
    big_mul(&s, 5);
    if (big_cmp(&r, &s) >= 0) {
      i64 i = n - 1;
      for (; i >= 0 && d[i] == '9'; i--) d[i] = '0';
      if (i >= 0) d[i]++; else { d[0] = '1'; point++; }
    }
  }
  sb_c(d[0]);
  if (dec) { sb_c('.'); sb_put(d + 1, dec); }
  sb_put(point > 0 ? "E+" : "E-", 2);
  sb_int(point > 0 ? point - 1 : 1 - point, 3, 0);
}

/* ---------- string and char ---------- */
static rt_list *rt_chars(str s) { rt_list *l = rt_list_new(); for (i64 i = 0; i < s.n;) { u32 c = rt_next(s, &i); RT_ADD(u32, l, c); } return l; }
static rt_list *rt_bytes(str s) { return rt_list_from(s.p, 1, s.n); }
static str rt_from_chars(const rt_list *l) { char *s = rt_top; for (i64 i = 0; i < (i64)l->n; i++) sb_char(((u32 *)l->p)[i]); return sb_end(s); }
static str rt_utf8(const rt_list *l) { /* null when it is not UTF-8 */
  str s = {l->n ? l->p : "", (i64)l->n};
  for (i64 i = 0; i < s.n;) { i64 a = i; if (rt_next(s, &i) == 0xFFFD && !(i - a == 3 && (unsigned char)s.p[a] == 0xEF)) return (str){0}; }
  char *p = rt_top;
  sb_put(s.p, s.n);
  return sb_end(p);
}
static rt_list *rt_utf16(str s) {
  rt_list *l = rt_list_new();
  for (i64 i = 0; i < s.n;) {
    u32 c = rt_next(s, &i);
    if (c >= 0x10000) { unsigned short h = (unsigned short)(0xD800 + ((c - 0x10000) >> 10)); RT_ADD(unsigned short, l, h); c = 0xDC00 + ((c - 0x10000) & 1023); }
    unsigned short u = (unsigned short)c;
    RT_ADD(unsigned short, l, u);
  }
  return l;
}
static int rt_starts(str s, str p) { return s.n >= p.n && rt_eq((str){s.p, p.n}, p); }
static int rt_ends(str s, str p) { return s.n >= p.n && rt_eq((str){s.p + s.n - p.n, p.n}, p); }
typedef unsigned char rt_16 __attribute__((vector_size(16), aligned(1), may_alias));
typedef u64 rt_2 __attribute__((vector_size(16)));
static mi rt_find(str s, str p, i64 from) { /* 16 places at once: where the first and the last letter are right */
  if (from < 0) from = 0;
  if (!p.n) return from <= s.n ? (mi){from, 1} : (mi){0};
  i64 i = from;
  rt_16 first = (rt_16){0} + (unsigned char)p.p[0], last = (rt_16){0} + (unsigned char)p.p[p.n - 1];
  for (; i + p.n + 15 <= s.n; i += 16) {
    rt_2 hit = (rt_2)((*(const rt_16 *)(s.p + i) == first) & (*(const rt_16 *)(s.p + i + p.n - 1) == last));
    if (!(hit[0] | hit[1])) continue;
    for (int half = 0; half < 2; half++) for (u64 h = hit[half]; h;) {
      int k = __builtin_ctzll(h) >> 3;
      if (p.n < 3 || rt_eq((str){s.p + i + half * 8 + k, p.n}, p)) return (mi){i + half * 8 + k, 1};
      h &= ~(255ull << (k * 8));
    }
  }
  for (; i + p.n <= s.n; i++) if (s.p[i] == p.p[0] && rt_eq((str){s.p + i, p.n}, p)) return (mi){i, 1};
  return (mi){0};
}
static str rt_replace(str s, str from, str to, const char *w) {
  if (!from.n) rt_stop(w, "the text to replace is empty");
  char *p = rt_top;
  for (i64 i = 0;;) {
    mi at = rt_find(s, from, i);
    i64 e = at.some ? at.v : s.n;
    sb_put(s.p + i, e - i);
    if (!at.some) return sb_end(p);
    sb_put(to.p, to.n);
    i = e + from.n;
  }
}
static int uc_space(u32 c) { return c == 32 || (c >= 9 && c <= 13) || c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000; }
static str rt_trim(str s) {
  i64 a = 0, b = s.n;
  for (i64 i = 0; i < s.n && uc_space(rt_next(s, &i));) a = i;
  while (b > a) {
    i64 i = b - 1;
    while (i > a && ((unsigned char)s.p[i] & 0xC0) == 0x80) i--;
    i64 k = i;
    if (!uc_space(rt_next(s, &k))) break;
    b = i;
  }
  return (str){s.p + a, b - a};
}
@UNICODE@
#define UC_COUNT(t) (int)(sizeof t / sizeof *t)
static int uc_letter(u32 c) {
  if (c < 128) return (c | 32) >= 'a' && (c | 32) <= 'z';
  int a = 0, b = UC_COUNT(uc_letters) / 2;
  while (b - a > 1) { int m = (a + b) / 2; if (uc_letters[m * 2] <= c) a = m; else b = m; }
  return c >= uc_letters[a * 2] && c <= uc_letters[a * 2 + 1];
}
static int uc_digit(u32 c) {
  if (c < 128) return c >= '0' && c <= '9';
  for (int i = 0; i < UC_COUNT(uc_zeros); i++) if (c - uc_zeros[i] < 10) return 1;
  return 0;
}
static u32 uc_map(u32 c, const int (*t)[4], int n) {
  int a = 0, b = n;
  while (b - a > 1) { int m = (a + b) / 2; if ((u32)t[m][0] <= c) a = m; else b = m; }
  return c >= (u32)t[a][0] && c <= (u32)t[a][1] && (c - (u32)t[a][0]) % (u32)t[a][3] == 0 ? (u32)((int)c + t[a][2]) : c;
}
static u32 uc_upper(u32 c) { return c < 128 ? (c >= 'a' && c <= 'z' ? c - 32 : c) : uc_map(c, uc_up, UC_COUNT(uc_up)); }
static u32 uc_lower(u32 c) { return c < 128 ? (c >= 'A' && c <= 'Z' ? c + 32 : c) : uc_map(c, uc_low, UC_COUNT(uc_low)); }
static str rt_case(str s, int up) {
  char *p = rt_top;
  for (i64 i = 0; i < s.n;) { u32 c = rt_next(s, &i); sb_char(up ? uc_upper(c) : uc_lower(c)); }
  return sb_end(p);
}
static u32 rt_scalar(i64 n, const char *w) { if (n < 0 || n > 0x10FFFF || (n >= 0xD800 && n < 0xE000)) rt_stop(w, "not a Unicode character"); return (u32)n; }
static mi rt_parse_int(str s) { /* digits with a sign in front, that fit */
  i64 i = s.n && (s.p[0] == '-' || s.p[0] == '+'), safe = i + 18; /* so many digits always fit */
  int minus = s.n && s.p[0] == '-';
  u64 v = 0, top = 0x7FFFFFFFFFFFFFFFull + (u64)minus;
  if (i == s.n) return (mi){0};
  for (; i < s.n; i++) {
    u64 d = (u64)(unsigned char)s.p[i] - '0';
    if (d > 9 || (i >= safe && v > (top - d) / 10)) return (mi){0};
    v = v * 10 + d;
  }
  return (mi){minus ? (i64)(0 - v) : (i64)v, 1};
}
static mf rt_parse_float(str s) { /* the nearest float. digits, a point, an exponent, and NaN and Infinity as they are printed */
  i64 i = s.n && (s.p[0] == '-' || s.p[0] == '+'), digits = 0, exp = 0;
  double sign = s.n && s.p[0] == '-' ? -1 : 1;
  str rest = {s.p + i, s.n - i};
  if (rt_eq(rest, (str){"Infinity", 8})) return (mf){sign / 0.0, 1};
  if (rt_eq(s, (str){"NaN", 3})) return (mf){0.0 / 0.0, 1};
  static LOCAL big m, a, b, t; /* large, so not on the stack */
  u64 v = 0;
  int used = 0, point = 0, over = 0;
  m.n = 0;
  for (; i < s.n; i++) {
    char c = s.p[i];
    if (c == '.' && !point && digits) { point = 1; continue; }
    if (c < '0' || c > '9') break;
    digits++;
    if (used < 800) { /* 767 digits decide everything */
      if (used || c != '0') used++;
      if (used <= 18) v = v * 10 + (u64)(c - '0');
      big_mul(&m, 10);
      if (c != '0') { big_set(&t, (u64)(c - '0')); big_add(&m, &t); }
      if (point) exp--;
    } else { over |= c != '0'; if (!point) exp++; }
  }
  if (!digits || s.p[i - 1] == '.') return (mf){0};
  if (i < s.n && (s.p[i] == 'e' || s.p[i] == 'E')) {
    mi k = rt_parse_int((str){s.p + i + 1, s.n - i - 1});
    if (!k.some) return (mf){0};
    exp += k.v > 100000 ? 100000 : k.v < -100000 ? -100000 : k.v;
    i = s.n;
  }
  if (i < s.n) return (mf){0};
  if (!m.n) return (mf){sign * 0.0, 1};
  if (used <= 15 && exp >= -22 && exp <= 22) { /* both sides are exact */
    double p = 1;
    for (i64 k = exp < 0 ? -exp : exp; k; k--) p *= 10;
    return (mf){sign * (exp < 0 ? (double)v / p : (double)v * p), 1};
  }
  if (used + exp > 310) return (mf){sign / 0.0, 1};
  if (used + exp < -326) return (mf){sign * 0.0, 1};
  /* m * 10^exp = q * 2^k with 53 bits in q, and what is left over decides the last bit */
  a = m;
  big_set(&b, 1);
  if (exp > 0) big_pow10(&a, (int)exp); else big_pow10(&b, (int)-exp);
  int k = a.n * 32 - __builtin_clz(a.w[a.n - 1]) - (b.n * 32 - __builtin_clz(b.w[b.n - 1])) - 53;
  if (k < -1074) k = -1074;
  u64 q;
  for (;; k++) {
    big x = a, y = b;
    if (k > 0) big_shl(&y, k); else big_shl(&x, -k);
    q = 0;
    for (int bit = 54; bit >= 0; bit--) { t = y; big_shl(&t, bit); if (big_cmp(&x, &t) >= 0) { big_sub(&x, &t); q |= 1ull << bit; } }
    if (q >> 53) continue; /* one bit too many */
    big_shl(&x, 1);
    int c = big_cmp(&x, &y);
    if (c > 0 || (c == 0 && (q & 1 || over))) q++;
    break;
  }
  union { u64 u; double d; } r; /* the bits themselves: nothing rounds a second time */
  if (q >> 53) { q >>= 1; k++; }
  if (q >> 52) { i64 e = k + 1075; if (e >= 2047) return (mf){sign / 0.0, 1}; r.u = (u64)e << 52 | (q & 0xFFFFFFFFFFFFFull); }
  else r.u = q;
  return (mf){sign * r.d, 1};
}
/* reading JSON. every function goes over what it reads and gives 0 when it is not what was asked: then bad says why */
typedef struct rt_spot { struct rt_spot *up; str name; i64 i; } rt_spot; /* a field, or the element i of a list when there is no name */
typedef struct { const char *p, *end, *from; rt_spot *spot; int deep; str bad; } rt_json;
static const char rt_asks[] = ""; /* a condition that is only asked and not a reason to stop: at is rt_asks */
static LOCAL int rt_refused;
static void rt_json_path(rt_spot *s) {
  if (!s) return;
  rt_json_path(s->up);
  if (!s->name.p) { sb_c('['); sb_int(s->i, 0, 0); sb_c(']'); return; }
  if (s->up) sb_c('.');
  sb_put(s->name.p, s->name.n);
}
static void rt_json_line(rt_json *j, const char *p) {
  i64 n = 1;
  for (const char *q = j->from; q < p && q < j->end; q++) n += *q == '\n';
  sb_put("line ", 5);
  sb_int(n, 0, 0);
  sb_put(": ", 2);
  if (j->spot) { rt_json_path(j->spot); sb_put(": ", 2); }
}
__attribute__((cold, noinline)) static int rt_json_say(rt_json *j, const char *p, const char *why) { char *s = rt_top; rt_json_line(j, p); sb_put(why, rt_cstr(why)); j->bad = sb_end(s); return 0; }
__attribute__((cold, noinline)) static int rt_json_fail(rt_json *j, const char *p, const char *want) { /* what was expected, and what stands at p */
  char *s = rt_top;
  rt_json_line(j, p);
  sb_put("expected ", 9);
  sb_put(want, rt_cstr(want));
  sb_put(" but found ", 11);
  if (p >= j->end) sb_put("the end", 7);
  else {
    const char *q = p;
    int quoted = *p == '"';
    if (quoted) { for (q++; q < j->end && *q != '"' && *q != '\n'; q++) if (*q == '\\' && q + 1 < j->end) q++; if (q < j->end && *q == '"') q++; }
    else { while (q < j->end && !(*q == ',' || *q == '}' || *q == ']' || *q == ':' || (unsigned char)*q <= ' ')) q++; if (q == p) q++; }
    if (q > j->end) q = j->end;
    if (q - p > 40) { for (q = p + 40; ((unsigned char)*q & 0xC0) == 0x80;) q--; sb_put(p, q - p); sb_put("...", 3); } else sb_put(p, q - p);
  }
  j->bad = sb_end(s);
  return 0;
}
static inline void rt_json_space(rt_json *j) { while (j->p < j->end && (*j->p == ' ' || *j->p == '\n' || *j->p == '\r' || *j->p == '\t')) j->p++; }
static inline char rt_json_peek(rt_json *j) { rt_json_space(j); return j->p < j->end ? *j->p : 0; }
static int rt_json_word(rt_json *j, const char *w) { i64 n = rt_cstr(w); if (rt_json_peek(j) != *w || j->end - j->p < n || memcmp(j->p, w, (u64)n)) return 0; j->p += n; return 1; }
static int rt_json_null(rt_json *j) { return rt_json_word(j, "null"); }
static int rt_json_open(rt_json *j, char c, const char *want) {
  if (rt_json_peek(j) != c) return rt_json_fail(j, j->p, want);
  if (++j->deep > 1000) return rt_json_say(j, j->p, "this is nested more than 1000 deep");
  j->p++;
  return 1;
}
static int rt_json_more(rt_json *j, char close, int first) { /* 1: one more, 0: it was closed, -1: neither */
  char c = rt_json_peek(j);
  if (c == close && c) { j->p++; j->deep--; return 0; }
  if (first) return 1;
  if (c != ',') { rt_json_fail(j, j->p, close == '}' ? ", or }" : ", or ]"); return -1; }
  j->p++;
  return 1;
}
static int rt_json_hex(rt_json *j, const char *p, u32 *to) {
  u32 v = 0;
  if (j->end - p < 4) return 0;
  for (int i = 0; i < 4; i++) { u32 c = (unsigned char)p[i], d = c - '0' < 10 ? c - '0' : (c | 32) - 'a' < 6 ? (c | 32) - 'a' + 10 : 99; if (d == 99) return 0; v = v * 16 + d; }
  *to = v;
  return 1;
}
static int rt_json_string(rt_json *j, str *to, const char *want) { /* a part of the text itself, or a new one when it has escapes */
  if (rt_json_peek(j) != '"') return rt_json_fail(j, j->p, want);
  const char *start = j->p, *p = start + 1, *from = p;
  while (p < j->end && *p != '"' && *p != '\\' && (unsigned char)*p >= 32) p++;
  if (p < j->end && *p == '"') { *to = (str){from, p - from}; j->p = p + 1; return 1; }
  char *s = rt_top;
  for (;;) {
    sb_put(from, p - from);
    if (p >= j->end || (unsigned char)*p < 32) { rt_top = s; return rt_json_say(j, start, "this text has no \" at its end"); }
    if (*p == '"') break;
    char c = ++p < j->end ? *p : 0;
    p++;
    u32 u, low;
    switch (c) {
    case 'n': sb_c('\n'); break;
    case 't': sb_c('\t'); break;
    case 'r': sb_c('\r'); break;
    case 'b': sb_c('\b'); break;
    case 'f': sb_c('\f'); break;
    case '"': case '\\': case '/': sb_c(c); break;
    case 'u':
      if (rt_json_hex(j, p, &u)) {
        p += 4;
        if (u >> 10 == 0x36 && j->end - p > 5 && p[0] == '\\' && p[1] == 'u' && rt_json_hex(j, p + 2, &low) && low >> 10 == 0x37) { u = 0x10000 + ((u & 1023) << 10 | (low & 1023)); p += 6; }
        if (u >> 11 != 0x1B) { sb_char(u); break; }
      } /* fall through */
    default: rt_top = s; j->p = start; return rt_json_say(j, p, "this \\ is not right in JSON");
    }
    from = p;
    while (p < j->end && *p != '"' && *p != '\\' && (unsigned char)*p >= 32) p++;
  }
  j->p = p + 1;
  *to = sb_end(s);
  return 1;
}
static int rt_json_digits(rt_json *j, str *to, int *whole, const char *want) { /* a number, as it is written */
  char c = rt_json_peek(j);
  const char *start = j->p, *p = start + (c == '-'), *q = p;
#define DIGITS while (p < j->end && *p >= '0' && *p <= '9') p++
  *whole = 1;
  DIGITS;
  if (p == q || (*q == '0' && p > q + 1)) return rt_json_fail(j, start, want);
  if (p < j->end && *p == '.') { q = ++p; *whole = 0; DIGITS; if (p == q) return rt_json_fail(j, start, want); }
  if (p < j->end && (*p == 'e' || *p == 'E')) { p++; if (p < j->end && (*p == '+' || *p == '-')) p++; q = p; *whole = 0; DIGITS; if (p == q) return rt_json_fail(j, start, want); }
#undef DIGITS
  *to = (str){start, p - start};
  j->p = p;
  return 1;
}
static int rt_json_float(rt_json *j, double *to) { str s; int whole; if (!rt_json_digits(j, &s, &whole, "a number")) return 0; *to = rt_parse_float(s).v; return *to - *to == 0 || rt_json_fail(j, s.p, "a number that fits"); }
static int rt_json_int(rt_json *j, i64 *to, i64 least, i64 most) {
  str s;
  int whole;
  if (!rt_json_digits(j, &s, &whole, "a whole number")) return 0;
  mi v = rt_parse_int(s);
  if (!whole) { double d = rt_parse_float(s).v; v = d >= -9007199254740992.0 && d <= 9007199254740992.0 && d == (double)(i64)d ? (mi){(i64)d, 1} : (mi){0}; }
  if (!v.some && !whole) return rt_json_fail(j, s.p, "a whole number");
  if (!v.some || v.v < least || v.v > most) return rt_json_fail(j, s.p, "a number that fits");
  *to = v.v;
  return 1;
}
static int rt_json_uint(rt_json *j, u64 *to) {
  str s;
  int whole;
  u64 v = 0;
  if (!rt_json_digits(j, &s, &whole, "a whole number")) return 0;
  if (!whole || *s.p == '-') return rt_json_fail(j, s.p, "a whole number from 0 on");
  for (i64 i = 0; i < s.n; i++) { u64 d = (u64)(s.p[i] - '0'); if (v > (~0ull - d) / 10) return rt_json_fail(j, s.p, "a number that fits"); v = v * 10 + d; }
  *to = v;
  return 1;
}
static int rt_json_bool(rt_json *j, _Bool *to) { *to = rt_json_word(j, "true"); return *to || rt_json_word(j, "false") || rt_json_fail(j, j->p, "true or false"); }
static int rt_json_one_char(rt_json *j, u32 *to) {
  str s;
  i64 i = 0;
  rt_json_space(j);
  const char *start = j->p;
  if (!rt_json_string(j, &s, "a text of one character")) return 0;
  *to = s.n ? rt_next(s, &i) : 0;
  return (s.n && i == s.n) || rt_json_fail(j, start, "a text of one character");
}
static int rt_json_key(rt_json *j, str *to) {
  if (!rt_json_string(j, to, "a name in \" \"")) return 0;
  if (rt_json_peek(j) != ':') return rt_json_fail(j, j->p, ":");
  j->p++;
  return 1;
}
static int rt_json_skip(rt_json *j) { /* a value that nobody asked for */
  str s;
  _Bool b;
  int whole, m;
  char c = rt_json_peek(j), *mark = rt_top;
  if (c == '"') { m = rt_json_string(j, &s, ""); if (m) rt_top = mark; return m; }
  if (c == '{' || c == '[') {
    if (!rt_json_open(j, c, "")) return 0;
    for (int first = 1; (m = rt_json_more(j, c == '{' ? '}' : ']', first)) > 0; first = 0) {
      if (c == '{') { if (!rt_json_key(j, &s)) return 0; rt_top = mark; }
      if (!rt_json_skip(j)) return 0;
    }
    return m == 0;
  }
  if (c == 't' || c == 'f') return rt_json_bool(j, &b);
  if (c == 'n' && rt_json_null(j)) return 1;
  return rt_json_digits(j, &s, &whole, "a value");
}
static int rt_json_field(const str *names, int n, str key, int next) { /* they mostly come in the same order */
  if (next < n && rt_eq(names[next], key)) return next;
  for (int i = 0; i < n; i++) if (rt_eq(names[i], key)) return i;
  return -1;
}
static int rt_json_end(rt_json *j) { return !rt_json_peek(j) && j->p >= j->end ? 1 : rt_json_fail(j, j->p, "the end"); }

static i64 rt_bytes_to_int(const rt_list *l, i64 at, i64 size, int from_big, const char *w) {
  if (at < 0 || size > (i64)l->n - at) rt_stop(w, "index out of range");
  u64 v = 0;
  for (i64 i = 0; i < size; i++) v = v << 8 | (unsigned char)l->p[at + (from_big ? i : size - 1 - i)];
  return (i64)v;
}

/* ---------- std.io ---------- */
static void rt_print(str s) {
  OUTPUT_BEGIN;
  if (rt_outn + s.n + 1 > (i64)sizeof rt_out) rt_flush_();
  if (s.n + 1 > (i64)sizeof rt_out) os_write(1, s.p, s.n);
  else { rt_copy(rt_out + rt_outn, s.p, s.n); rt_outn += s.n; }
  rt_out[rt_outn++] = '\n';
  if (rt_tty[1]) rt_flush_();
  OUTPUT_END;
}
static void rt_eprint(str s) { OUTPUT_BEGIN; rt_flush_(); os_write(2, s.p, s.n); os_write(2, "\n", 1); OUTPUT_END; }

/* ---------- input, files, time ---------- */
static LOCAL i64 rt_error, rt_error_code; /* 1 not found, 2 not allowed, 3 the end of the input, 4 something else */
#ifdef TASKS
static str rt_net_text(i64 e);
#else
#define rt_net_text(e) ((str){0})
#endif
static str rt_error_text(void) { str known = rt_net_text(rt_error_code); if (known.p) return known; char *s = rt_top; sb_put("system error ", 13); sb_int(rt_error_code, 0, 0); return sb_end(s); }
#if defined(_WIN32)
typedef unsigned short wide;
static wide *os_wide(str s) { /* a text for the system, on the text stack, ends with 0 */
  rt_need(s.n * 2 + 18);
  wide *w = (wide *)(((u64)rt_top + 1) & ~1ull);
  int n = s.n ? MultiByteToWideChar(65001, 0, s.p, (int)s.n, w, (int)s.n) : 0;
  w[n] = 0;
  return w;
}
static str os_narrow(const wide *w, i64 n) { rt_need(n * 3 + 1); char *s = rt_top; int k = n ? WideCharToMultiByte(65001, 0, w, (int)n, s, (int)n * 3, 0, 0) : 0; rt_top += k; return (str){s, k}; }
static int os_failed(void) { u32 e = GetLastError(); rt_error_code = e; rt_error = e == 2 || e == 3 || e == 123 || e == 161 || e == 267 ? 1 : e == 5 || e == 19 || e == 32 || e == 33 ? 2 : 4; return 0; }
static void *os_open(str path, int write) { /* write: 1 anew, 2 at the end */
  void *h = CreateFileW(os_wide(path), write == 2 ? 4 : write ? 0x40000000u : 0x80000000u, write == 2 ? 3 : write ? 0 : 7, 0, write == 2 ? 4 : write ? 2 : 3, 0x80, 0);
  if (h == (void *)-1) { os_failed(); return 0; }
  return h;
}
static i64 os_read(void *h, char *p, i64 n) {
  u32 done = 0;
  if (ReadFile(h, p, n > 1 << 30 ? 1u << 30 : (u32)n, &done, 0)) return done;
  u32 e = GetLastError();
  if (e == 109 || e == 38) return 0;
  os_failed();
  return -1;
}
static int os_put(void *h, const char *p, i64 n) { u32 done; for (; n > 0; p += done, n -= done) if (!WriteFile(h, p, n > 1 << 30 ? 1u << 30 : (u32)n, &done, 0)) return os_failed(); return 1; }
static void os_close(void *h) { CloseHandle(h); }
static int os_make_folder(str path) { return CreateDirectoryW(os_wide(path), 0) != 0; }
static i64 rt_file_kind(str path) { u32 a = GetFileAttributesW(os_wide(path)); return a == (u32)-1 ? 0 : a & 16 ? 2 : 1; }
static int rt_file_link(str path) { /* it only points to another place */
  u32 found[160];
  void *h = FindFirstFileW(os_wide(path), found);
  if (h != (void *)-1) FindClose(h);
  return h != (void *)-1 && found[0] & 0x400 && (found[9] == 0xA000000C || found[9] == 0xA0000003);
}
static int os_facts(str path, i64 *to) { /* bytes, and when it was changed: seconds since 1970 and nanoseconds */
  u32 a[9];
  if (!GetFileAttributesExW(os_wide(path), 0, a)) return os_failed();
  i64 t = (i64)((u64)a[6] << 32 | a[5]) - 116444736000000000;
  to[0] = (i64)((u64)a[7] << 32 | a[8]);
  to[1] = (t - (t % 10000000 + 10000000) % 10000000) / 10000000;
  to[2] = (t % 10000000 + 10000000) % 10000000 * 100;
  return 1;
}
static int os_two(str from, str to, int copy) {
  char *mark = rt_top;
  wide *a = os_wide(from);
  rt_top = (char *)a + from.n * 2 + 2;
  wide *b = os_wide(to);
  int ok = copy ? CopyFileW(a, b, 0) : MoveFileExW(a, b, 3);
  rt_top = mark;
  return ok ? 1 : os_failed();
}
static int rt_file_delete(str path) { /* one that may only be read goes too, as on the other systems */
  int folder = rt_file_kind(path) == 2;
  wide *w = os_wide(path);
  u32 a = GetFileAttributesW(w);
  if (folder ? RemoveDirectoryW(w) : DeleteFileW(w)) return 1;
  int why = os_failed();
  if (a == (u32)-1 || !(a & 1) || !SetFileAttributesW(w, a & ~1u)) return why;
  if (folder ? RemoveDirectoryW(w) : DeleteFileW(w)) return 1;
  why = os_failed();
  SetFileAttributesW(w, a);
  return why;
}
static rt_list *rt_file_list(str path) {
  u32 found[160]; /* the name starts after 44 bytes */
  char *mark = rt_top;
  sb_put(path.p, path.n);
  sb_put("/*", 2);
  void *h = FindFirstFileW(os_wide(sb_end(mark)), found);
  rt_top = mark;
  if (h == (void *)-1) { os_failed(); return 0; }
  rt_list *l = rt_list_new();
  do {
    wide *w = (wide *)((char *)found + 44);
    i64 n = 0;
    while (w[n]) n++;
    if (w[0] == '.' && (n == 1 || (n == 2 && w[1] == '.'))) continue;
    str s = rt_store_text(&l->h, os_narrow(w, n));
    RT_ADD(str, l, s);
    rt_top = mark;
  } while (FindNextFileW(h, found));
  FindClose(h);
  return l;
}
static rt_list *rt_arguments(void) { /* split as every Windows program does, without the program itself */
  rt_list *l = rt_list_new();
  const wide *c = GetCommandLineW();
  char *mark = rt_top;
  for (int first = 1;; first = 0) {
    while (*c == ' ' || *c == '\t') c++;
    if (!*c) break;
    i64 n = 0;
    while (c[n]) n++;
    rt_need(n * 2 + 8);
    wide *out = (wide *)(((u64)rt_top + 1) & ~1ull);
    int in = 0;
    for (n = 0; *c && (in || (*c != ' ' && *c != '\t'));) {
      int k = 0;
      while (c[k] == '\\') k++;
      if (c[k] == '"' && !first) {
        for (int i = 0; i < k / 2; i++) out[n++] = '\\';
        c += k + 1;
        if (k & 1) out[n++] = '"';
        else if (in && *c == '"') { out[n++] = '"'; c++; }
        else in = !in;
      } else if (*c == '"') { in = !in; c++; }
      else if (k) { for (int i = 0; i < k; i++) out[n++] = '\\'; c += k; }
      else out[n++] = *c++;
    }
    rt_top = (char *)(out + n);
    if (!first) { str s = rt_store_text(&l->h, os_narrow(out, n)); RT_ADD(str, l, s); }
    rt_top = mark;
  }
  return l;
}
static str rt_environment(str name) { /* or null */
  char *mark = rt_top;
  wide *w = os_wide(name);
  rt_top = (char *)w + name.n * 2 + 2;
  rt_need(1 << 16);
  wide *out = (wide *)rt_top;
  u32 n = GetEnvironmentVariableW(w, out, 1 << 15);
  if (!n && GetLastError() == 203) { rt_top = mark; return (str){0}; }
  rt_top = (char *)(out + n);
  str s = os_narrow(out, n);
  rt_copy(mark, s.p, s.n);
  rt_top = mark + s.n;
  return (str){mark, s.n};
}
static i64 os_input(char *p, i64 n) { /* the keyboard gives UTF-16, everything else gives bytes */
  void *h = GetStdHandle((u32)-10);
  u32 mode, done = 0;
  if (!GetConsoleMode(h, &mode)) return os_read(h, p, n);
  wide w[256];
  if (!ReadConsoleW(h, w, 255, &done, 0) || !done || w[0] == 26) return 0;
  if ((w[done - 1] & 0xFC00) == 0xD800) { u32 one; if (ReadConsoleW(h, w + done, 1, &one, 0)) done += one; }
  return WideCharToMultiByte(65001, 0, w, (int)done, p, (int)n, 0, 0);
}
static i64 os_clock(void) { i64 t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return t / f * 1000000000 + t % f * 1000000000 / f; }
static i64 os_date(void) { i64 t; GetSystemTimePreciseAsFileTime(&t); return (t - 116444736000000000) * 100; }
static mi os_offset(i64 second) { /* minutes between here and UTC at that time. null: read what the system says in its files */
  i64 utc = (second + 11644473600) * 10000000, here;
  unsigned short u[8], h[8];
  return FileTimeToSystemTime(&utc, u) && SystemTimeToTzSpecificLocalTimeEx(0, u, h) && SystemTimeToFileTime(h, &here) ? (mi){(here - utc) / 600000000, 1} : (mi){0, 1};
}
static int os_random(char *p, i64 n) {
  static const wide file[] = {'a', 'd', 'v', 'a', 'p', 'i', '3', '2', '.', 'd', 'l', 'l', 0};
  void *h = LoadLibraryW(file);
  unsigned char (__stdcall *f)(void *, u32) = h ? GetProcAddress(h, "SystemFunction036") : 0;
  for (i64 k; f && n > 0; p += k, n -= k) if (k = n > 1 << 30 ? 1 << 30 : n, !f(p, (u32)k)) return 0;
  return f != 0;
}
static void rt_pause(i64 ns) { /* Sleep alone wakes up only every 15.6 ms */
  void *timer = ns > 0 && ns < 1000000000 ? CreateWaitableTimerExW(0, 0, 2, 0x1F0003) : 0; /* 2: a precise one, since Windows 10 */
  i64 due = -((ns + 99) / 100);
  int done = timer && SetWaitableTimer(timer, &due, 0, 0, 0, 0) && !WaitForSingleObject(timer, ~0u);
  if (timer) CloseHandle(timer);
  if (ns > 0 && !done) for (u64 ms = ((u64)ns + 999999) / 1000000; ms;) { u32 k = ms > 1000000000 ? 1000000000 : (u32)ms; Sleep(k); ms -= k; }
}
/* the stack is used up: say it instead of just disappearing */
static int __stdcall rt_trouble(u32 ***e) {
  static const char m[] = "program: stopped: too many nested calls\n";
  u32 done;
  if (**(u32 **)e != 0xC00000FD) return 0;
  if (rt_outn && !os_tty(1)) WriteFile(os_stream(1), rt_out, (u32)rt_outn, &done, 0); /* there is little room here for more */
  WriteFile(os_stream(2), m, sizeof m - 1, &done, 0);
  ExitProcess(101);
  return 0;
}
static void rt_watch(void) { AddVectoredExceptionHandler(1, (void *)rt_trouble); }
#else
static char *os_path(str s) { rt_need(s.n + 1); rt_copy(rt_top, s.p, s.n); rt_top[s.n] = 0; return rt_top; }
static void rt_entry(rt_list *l, const char *name) { /* one entry of a folder */
  if (name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2]))) return;
  char *mark = rt_top;
  sb_put(name, rt_cstr(name));
  str s = rt_store_text(&l->h, sb_end(mark));
  RT_ADD(str, l, s);
  rt_top = mark;
}
#if defined(__linux__)
static i64 os_try(i64 r) { if (r < 0) { rt_error_code = -r; rt_error = r == -2 || r == -20 ? 1 : r == -1 || r == -13 || r == -30 ? 2 : 4; return -1; } return r; }
#define HERE (-100)
static i64 os_openat(str path, int flags) { return os_try(os_call(SYS_OPENAT, HERE, (i64)os_path(path), flags, 0666, 0, 0)); }
static i64 os_some(i64 fd, char *p, i64 n, int write) { i64 r; while ((r = os_call(write ? SYS_WRITE : SYS_READ, fd, (i64)p, n, 0, 0, 0)) == -4) {} return os_try(r); }
static void os_close(void *h) { os_call(SYS_CLOSE, (i64)h - 1, 0, 0, 0, 0, 0); }
static int os_make_folder(str path) { return os_call(SYS_MKDIRAT, HERE, (i64)os_path(path), 0777, 0, 0, 0) == 0; }
static i64 rt_file_kind(str path) { unsigned short st[128]; return os_call(SYS_STATX, HERE, (i64)os_path(path), 0, 1, (i64)st, 0) < 0 ? 0 : (st[14] & 0xF000) == 0x4000 ? 2 : 1; }
static int rt_file_link(str path) { char b[8]; return os_call(SYS_READLINKAT, HERE, (i64)os_path(path), (i64)b, sizeof b, 0, 0) >= 0; }
static int os_facts(str path, i64 *to) { /* bytes, and when it was changed: seconds since 1970 and nanoseconds */
  i64 st[32];
  if (os_try(os_call(SYS_STATX, HERE, (i64)os_path(path), 0, 0x7ff, (i64)st, 0)) < 0) return 0;
  to[0] = st[5];
  to[1] = st[14];
  to[2] = (u32)st[15];
  return 1;
}
static i64 os_rename(const char *from, const char *to) { return os_call(SYS_RENAMEAT, HERE, (i64)from, HERE, (i64)to, 0, 0); }
static void os_same_rights(const char *from, const char *to) { unsigned short st[128]; if (os_call(SYS_STATX, HERE, (i64)from, 0, 2, (i64)st, 0) >= 0) os_call(SYS_FCHMODAT, HERE, (i64)to, st[14] & 0777, 0, 0, 0); }
#define OS_APPEND_FLAGS (1 | 0100 | 02000)
static int rt_file_delete(str path) { int folder = rt_file_kind(path) == 2 && !rt_file_link(path); return os_try(os_call(SYS_UNLINKAT, HERE, (i64)os_path(path), folder ? 0x200 : 0, 0, 0, 0)) >= 0; }
static i64 os_clock(void) { i64 t[2]; os_call(SYS_CLOCK, 1, (i64)t, 0, 0, 0, 0); return t[0] * 1000000000 + t[1]; }
static mi os_offset(i64 second) { return (mi){0, 0}; }
static i64 os_date(void) { i64 t[2]; os_call(SYS_CLOCK, 0, (i64)t, 0, 0, 0, 0); return t[0] * 1000000000 + t[1]; }
static int os_random(char *p, i64 n) {
  while (n > 0) {
    i64 k = os_call(SYS_GETRANDOM, (i64)p, n > 1 << 20 ? 1 << 20 : n, 0, 0, 0, 0);
    if (k == -4) continue;
    if (k <= 0) return 0;
    p += k;
    n -= k;
  }
  return 1;
}
static void rt_pause(i64 ns) { i64 t[2] = {ns / 1000000000, ns % 1000000000}; if (ns > 0) while (os_call(SYS_NANOSLEEP, (i64)t, (i64)t, 0, 0, 0, 0) == -4) {} }
static char **os_argv(void) { return (char **)rt_args + 1; }
static int os_argc(void) { return (int)*(i64 *)rt_args; }
static char **os_env(void) { return os_argv() + os_argc() + 1; }
static rt_list *rt_file_list(str path) {
  i64 fd = os_openat(path, SYS_OPENAT == 56 ? 0x4000 : 0x10000);
  if (fd < 0) return 0;
  rt_list *l = rt_list_new();
  char b[8192];
  for (i64 n; (n = os_call(SYS_GETDENTS, fd, (i64)b, sizeof b, 0, 0, 0)) > 0;) for (i64 i = 0; i < n; i += *(unsigned short *)(b + i + 16)) rt_entry(l, b + i + 19);
  os_close((void *)(fd + 1));
  return l;
}
#define OS_WRITE_FLAGS (1 | 0100 | 01000)
#define OS_DUPLICATE 1030
#define OS_AGAIN 11
static i64 os_pipe_(int *p) { return os_call(SYS_PIPE2, (i64)p, 02000000, 0, 0, 0, 0); }
static i64 os_control(int fd, int what, i64 value) { return os_call(SYS_FCNTL, fd, what, value, 0, 0, 0); }
static i64 os_folder(char *p, i64 n) { return os_call(SYS_GETCWD, (i64)p, n, 0, 0, 0, 0); }
static i64 os_fork(void) { return os_call(SYS_CLONE, 17, 0, 0, 0, 0, 0); }
static void os_place(int from, int to) { os_call(SYS_DUP3, from, to, 0, 0, 0, 0); }
static int os_enter(const char *folder) { return (int)-os_call(SYS_CHDIR, (i64)folder, 0, 0, 0, 0, 0); }
static int os_become(const char *file, char **argv, char **env) { return (int)-os_call(SYS_EXECVE, (i64)file, (i64)argv, (i64)env, 0, 0, 0); }
static int os_wait(i64 child) { int how = 0; while (os_call(SYS_WAIT4, child, (i64)&how, 0, 0, 0, 0) == -4) {} return how; }
static void os_why(int code) { os_try(-code); }
static i64 os_poll(void *f, i64 n, i64 ms) { i64 t[2] = {ms / 1000, ms % 1000 * 1000000}; return os_call(SYS_PPOLL, (i64)f, n, ms < 0 ? 0 : (i64)t, 0, 8, 0); } /* ms < 0: as long as it takes */
static void os_group(void) { os_call(SYS_GROUP, 0, 0, 0, 0, 0, 0); }
static void os_end_asked(int n) { os_exit(128 + n); }
static void os_careful(void) { /* asked to end, this program ends the others first */
  static const int asked[3] = {1, 2, 15};
  for (int i = 0; i < 3; i++) {
#if defined(__x86_64__)
    struct { void *f; u64 flags; void *back; u64 mask; } was = {0}, act = {(void *)os_end_asked, 0x04000000, (void *)os_end_asked, 0};
#else
    struct { void *f; u64 flags; u64 mask; } was = {0}, act = {(void *)os_end_asked, 0, 0};
#endif
    if (!os_call(SYS_SIGACTION, asked[i], 0, (i64)&was, 8, 0, 0) && !was.f) os_call(SYS_SIGACTION, asked[i], (i64)&act, 0, 8, 0, 0);
  }
}
static LOCAL u64 os_signals;
static const u64 os_broken = 1 << 12; /* writing to a program that does not read any more is no reason to end */
static void os_quiet(int fd) { os_control(fd, 4, 04000); os_call(SYS_SIGMASK, 0, (i64)&os_broken, (i64)&os_signals, 8, 0, 0); }
static void os_loud(void) { i64 now[2] = {0}; os_call(SYS_SIGWAIT, (i64)&os_broken, 0, (i64)now, 8, 0, 0); os_call(SYS_SIGMASK, 2, (i64)&os_signals, 0, 8, 0, 0); }
/* a stack that is as large on every machine */
char *rt_stack(void) {
  u64 about[16] = {0}, most = 1ull << 30; /* a quarter of the memory: the program says that it is used up before the system ends it */
#if defined(__x86_64__)
  os_call(99, (i64)about, 0, 0, 0, 0, 0);
#else
  os_call(179, (i64)about, 0, 0, 0, 0, 0);
#endif
  about[4] = about[4] * (u32)about[13] / 4 & ~0xFFFFull;
  char *top = os_stack(about[4] > 1 << 24 && about[4] < most ? about[4] : most);
  if (!top) for (;;) os_exit(101);
#if defined(TASKS) && !defined(FOREIGN)
  char *tls = rt_tls(top);
#if defined(__x86_64__)
  os_call(158, 0x1002, (i64)tls, 0, 0, 0, 0);
#else
  __asm__ volatile("msr tpidr_el0, %0" : : "r"(tls));
#endif
  top -= TLS;
#endif
  return top;
}
static void rt_trouble(int n) { static const char m[] = "program: stopped: too many nested calls\n"; rt_flush_(); os_write(2, m, sizeof m - 1); os_exit(101); }
static void rt_watch_thread(char *other) { struct { void *p; int flags; u64 n; } alt = {other, 0, 16384}; os_call(SYS_SIGALTSTACK, (i64)&alt, 0, 0, 0, 0, 0); }
static void rt_watch(void) { /* touching what is below the stack ends the program with a message */
  static char other[16384] __attribute__((aligned(16)));
  rt_watch_thread(other);
#if defined(__x86_64__)
  static struct { void *f; u64 flags; void *back; u64 mask; } act = {(void *)rt_trouble, 0x0C000000, (void *)rt_trouble, 0};
#else
  static struct { void *f; u64 flags; u64 mask; } act = {(void *)rt_trouble, 0x08000000, 0};
#endif
  os_call(SYS_SIGACTION, 11, (i64)&act, 0, 8, 0, 0);
}
#else
extern int open(const char *, int, ...);
extern long read(int, void *, unsigned long);
extern int close(int);
extern int mkdir(const char *, unsigned short);
extern int unlink(const char *);
extern int rmdir(const char *);
extern int access(const char *, int);
extern long readlink(const char *, char *, unsigned long);
extern int rename(const char *, const char *);
extern int chmod(const char *, unsigned short);
#if defined(__x86_64__)
extern int os_stat(const char *, void *) __asm__("_stat$INODE64");
#else
extern int os_stat(const char *, void *) __asm__("_stat");
#endif
extern int *__error(void);
extern char ***_NSGetEnviron(void);
extern u64 clock_gettime_nsec_np(int);
extern void arc4random_buf(void *, unsigned long);
extern void *localtime_r(const i64 *, void *);
extern int nanosleep(const i64 *, i64 *);
extern int closedir(void *);
#if defined(__x86_64__)
extern void *opendir(const char *) __asm("_opendir$INODE64");
extern char *readdir(void *) __asm("_readdir$INODE64");
#else
extern void *opendir(const char *);
extern char *readdir(void *);
#endif
static int rt_argc;
static char **rt_argv;
static i64 os_try(i64 r) { if (r < 0) { int e = *__error(); rt_error_code = e; rt_error = e == 2 || e == 20 ? 1 : e == 1 || e == 13 || e == 30 ? 2 : 4; return -1; } return r; }
static i64 os_openat(str path, int flags) { return os_try(open(os_path(path), flags, 0666)); }
static i64 os_some(i64 fd, char *p, i64 n, int out) { if (n > 1 << 30) n = 1 << 30; return os_try(out ? write((int)fd, p, (unsigned long)n) : read((int)fd, p, (unsigned long)n)); }
static void os_close(void *h) { close((int)((i64)h - 1)); }
static int os_make_folder(str path) { return mkdir(os_path(path), 0777) == 0; }
static i64 rt_file_kind(str path) { char *p = os_path(path); if (access(p, 0)) return 0; void *d = opendir(p); if (d) closedir(d); return d ? 2 : 1; }
static int rt_file_link(str path) { char b[8]; return readlink(os_path(path), b, sizeof b) >= 0; }
static int os_facts(str path, i64 *to) { /* bytes, and when it was changed: seconds since 1970 and nanoseconds */
  i64 st[32];
  if (os_try(os_stat(os_path(path), st)) < 0) return 0;
  to[0] = st[12];
  to[1] = st[6];
  to[2] = st[7];
  return 1;
}
static i64 os_rename(const char *from, const char *to) { return rename(from, to); }
static void os_same_rights(const char *from, const char *to) { i64 st[32]; if (os_stat(from, st) >= 0) chmod(to, ((unsigned short *)st)[2] & 0777); }
#define OS_APPEND_FLAGS (1 | 0x200 | 8)
static int rt_file_delete(str path) { int folder = rt_file_kind(path) == 2 && !rt_file_link(path); char *p = os_path(path); return os_try(folder ? rmdir(p) : unlink(p)) >= 0; }
static i64 os_clock(void) { return (i64)clock_gettime_nsec_np(8); }
static i64 os_date(void) { return (i64)clock_gettime_nsec_np(0); }
static mi os_offset(i64 second) { i64 parts[8] = {0}; localtime_r(&second, parts); return (mi){parts[5] / 60, 1}; } /* after nine numbers: the seconds between here and UTC */
static int os_random(char *p, i64 n) { arc4random_buf(p, (unsigned long)n); return 1; }
static void rt_pause(i64 ns) { i64 t[2] = {ns / 1000000000, ns % 1000000000}; if (ns > 0) while (nanosleep(t, t)) {} }
static char **os_argv(void) { return rt_argv; }
static int os_argc(void) { return rt_argc; }
static char **os_env(void) { return *_NSGetEnviron(); }
static rt_list *rt_file_list(str path) {
  void *d = opendir(os_path(path));
  if (!d) { os_try(-1); return 0; }
  rt_list *l = rt_list_new();
  for (char *e; (e = readdir(d));) rt_entry(l, e + 21);
  closedir(d);
  return l;
}
#define OS_WRITE_FLAGS (1 | 0x200 | 0x400)
#define OS_DUPLICATE 67
#define OS_AGAIN 35
extern int pipe(int *);
extern int fcntl(int, int, ...);
extern char *getcwd(char *, unsigned long);
extern int fork(void);
extern int dup2(int, int);
extern int chdir(const char *);
extern int execve(const char *, char **, char **);
extern int waitpid(int, int *, int);
extern int poll(void *, u32, int);
static i64 os_control(int fd, int what, i64 value) { return fcntl(fd, what, (int)value); }
static i64 os_pipe_(int *p) { if (pipe(p)) return -1; os_control(p[0], 2, 1); os_control(p[1], 2, 1); return 0; }
static i64 os_folder(char *p, i64 n) { return getcwd(p, (unsigned long)n) != 0; }
static i64 os_fork(void) { return fork(); }
static void os_place(int from, int to) { dup2(from, to); }
static int os_enter(const char *folder) { return chdir(folder) ? *__error() : 0; }
static int os_become(const char *file, char **argv, char **env) { execve(file, argv, env); return *__error(); }
static int os_wait(i64 child) { int how = 0; while (waitpid((int)child, &how, 0) < 0 && *__error() == 4) {} return how; }
static void os_why(int code) { *__error() = code; os_try(-1); }
static i64 os_poll(void *f, i64 n, i64 ms) { return poll(f, (u32)n, (int)ms); } /* ms < 0: as long as it takes */
extern int setpgid(int, int);
extern void *signal(int, void *);
static void os_group(void) { setpgid(0, 0); }
static void os_end_asked(int n) { os_exit(128 + n); }
static void os_careful(void) { static const int asked[3] = {1, 2, 15}; for (int i = 0; i < 3; i++) { void *was = signal(asked[i], (void *)os_end_asked); if (was) signal(asked[i], was); } } /* asked to end, this program ends the others first */
static void os_quiet(int fd) { os_control(fd, 4, 4); os_control(fd, 73, 1); } /* writing to a program that does not read any more is no reason to end */
static void os_loud(void) {}
static void rt_watch(void) {}
#endif
static i64 os_read(void *h, char *p, i64 n) { return os_some((i64)h - 1, p, n, 0); }
static void *os_open(str path, int write) { i64 fd = os_openat(path, write == 2 ? OS_APPEND_FLAGS : write ? OS_WRITE_FLAGS : 0); return fd < 0 ? 0 : (void *)(fd + 1); } /* write: 1 anew, 2 at the end */
static int os_put(void *h, const char *p, i64 n) { while (n > 0) { i64 k = os_some((i64)h - 1, (char *)p, n, 1); if (k < 0) return 0; p += k; n -= k; } return 1; }
static rt_list *rt_arguments(void) { rt_list *l = rt_list_new(); for (int i = 1; i < os_argc(); i++) { str s = {os_argv()[i], rt_cstr(os_argv()[i])}; RT_ADD(str, l, s); } return l; }
static str rt_environment(str name) { /* or null */
  for (char **e = os_env(); *e; e++) { i64 n = rt_cstr(*e); if (n > name.n && (*e)[name.n] == '=' && rt_eq((str){*e, name.n}, name)) return (str){*e + name.n + 1, n - name.n - 1}; }
  return (str){0};
}
static i64 os_input(char *p, i64 n) { return os_read((void *)1, p, n); }
#endif
#ifdef TASKS
static void rt_away(void), rt_back(void); /* this thread waits for something outside of the program: another one can use the processor */
#else
#define rt_away()
#define rt_back()
#endif
/* ---------- other programs ---------- */
typedef struct { void *h; char *p; i64 n, room; } os_pile; /* what a program writes: in memory of its own */
static int os_pile_more(os_pile *a) { /* room for some more. 0: there is none */
  if (a->n < a->room) return 1;
  i64 room = a->room ? a->room * 2 : 1 << 16;
  char *p = os_block(room);
  if (!p) return 0;
  rt_copy(p, a->p, a->n);
  if (a->p) os_block_end(a->p, a->room);
  a->p = p;
  a->room = room;
  return 1;
}
#define RT_LATE (1ll << 40) /* it was stopped because its time was over */
static str os_other_text(str s);
static int rt_is_text(str s) { for (i64 i = 0; i < s.n;) { i64 was = i; if (rt_next(s, &i) == 0xFFFD && !(i - was == 3 && (unsigned char)s.p[was] == 0xEF)) return 0; } return 1; }
static rt_list *rt_ran(i64 code, os_pile *out, os_pile *err, int raw) { /* the number it ended with, what it printed and its errors. raw: in one list of bytes */
  rt_list *l = rt_list_new();
  char *mark = rt_top;
  if (raw) {
    i64 head[2] = {code, out->n};
    rt_room(l, 1, 16 + out->n + err->n, "program");
    rt_copy(l->p, (char *)head, 16);
    rt_copy(l->p + 16, out->p, out->n);
    rt_copy(l->p + 16 + out->n, err->p, err->n);
    l->n = (char *)(u64)(16 + out->n + err->n);
    if (out->p) os_block_end(out->p, out->room);
    if (err->p) os_block_end(err->p, err->room);
    return l;
  }
  sb_int(code, 0, 0);
  str s = rt_store_text(&l->h, sb_end(mark));
  RT_ADD(str, l, s);
  rt_top = mark;
  for (int i = 0; i < 2; i++) {
    os_pile *a = i ? err : out;
    str t = {a->n ? a->p : "", a->n};
    if (!rt_is_text(t)) t = os_other_text(t);
    else { sb_put(t.p, t.n); t = sb_end(mark); }
    s = rt_store_text(&l->h, t);
    RT_ADD(str, l, s);
    rt_top = mark;
    if (a->p) os_block_end(a->p, a->room);
  }
  return l;
}
static int rt_refuse(i64 kind, i64 code) { rt_error = kind; rt_error_code = code; return 0; }
#if defined(_WIN32)
typedef struct { void *h; const char *p; i64 n; } os_feed; /* what a program reads */
static u32 __stdcall os_feeds(void *with) { os_feed *f = with; u32 done; for (; f->n > 0; f->p += done, f->n -= done) if (!WriteFile(f->h, f->p, f->n > 1 << 20 ? 1 << 20 : (u32)f->n, &done, 0)) break; CloseHandle(f->h); return 0; }
static u32 __stdcall os_fills(void *with) { os_pile *a = with; u32 done; while (os_pile_more(a) && ReadFile(a->h, a->p + a->n, (u32)(a->room - a->n > 1 << 20 ? 1 << 20 : a->room - a->n), &done, 0)) a->n += done; CloseHandle(a->h); return 0; }
static void sb_argument(str s, int script) { /* as every Windows program takes it apart. script: as cmd.exe does it */
  int plain = s.n > 0 && s.p[s.n - 1] != '\\', k = 0;
  for (i64 i = 0; i < s.n && plain; i++) { char c = s.p[i]; plain = (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_' || c == '.' || c == '/' || c == ':' || c == '\\' || c == '+' || c == '@' || c == '=' || c == ',' || (unsigned char)c > 127; }
  if (!plain) sb_c('"');
  for (i64 i = 0; i < s.n; i++) {
    char c = s.p[i];
    if (c == '\\') k++;
    else {
      if (c == '"') { sb_fill('\\', k); sb_c(script ? '"' : '\\'); }
      if (c == '%' && script) sb_put("%%cd:~,", 7); /* no variable is put in its place */
      k = 0;
    }
    sb_c(c);
  }
  if (!plain) { sb_fill('\\', k); sb_c('"'); }
}
static str os_full(str path) { wide *w = os_wide(path); rt_top = (char *)w + path.n * 2 + 2; rt_need(1 << 16); wide *to = (wide *)(((u64)rt_top + 1) & ~1ull); u32 n = GetFullPathNameW(w, 32000, to, 0); rt_top = (char *)(to + n + 1); return os_narrow(to, n); }
static str os_which(str name, int *script) { /* the file of a program, found as a console finds it. or null */
  static const char ends[4][5] = {"", ".exe", ".cmd", ".bat"};
  int path = 0, dot = 0;
  for (i64 i = 0; i < name.n; i++) { char c = name.p[i]; if (c == '/' || c == '\\' || c == ':') path = 1, dot = 0; else if (c == '.') dot = 1; }
  str all = path ? (str){".", 1} : rt_environment((str){"PATH", 4});
  for (i64 i = 0, from = 0; i <= all.n; i++) if (i == all.n || all.p[i] == ';') {
    str folder = {all.p + from, i - from};
    from = i + 1;
    if (folder.n > 1 && folder.p[0] == '"' && folder.p[folder.n - 1] == '"') folder.p++, folder.n -= 2;
    if (!folder.n) continue;
    for (int e = !dot; e < 4 + (path && !dot); e++) { /* a name with a . is tried as it is, too */
      char *mark = rt_top;
      if (!path) { sb_put(folder.p, folder.n); sb_c('\\'); }
      sb_put(name.p, name.n);
      if (e < 4) sb_put(ends[e], rt_cstr(ends[e]));
      str file = sb_end(mark);
      if (rt_file_kind(file) == 1) { char *t = file.p + file.n - 4; *script = file.n > 4 && t[0] == '.' && (((t[1] | 32) == 'c' && (t[2] | 32) == 'm' && (t[3] | 32) == 'd') || ((t[1] | 32) == 'b' && (t[2] | 32) == 'a' && (t[3] | 32) == 't')); return os_full(file); }
      rt_top = mark;
    }
  }
  return (str){0};
}
static str os_other_text(str s) { /* not UTF-8: the letters that a console of this system has */
  if (s.n > 1 << 29) return (str){"", 0};
  rt_need(s.n * 2 + 2);
  wide *w = (wide *)(((u64)rt_top + 1) & ~1ull);
  int n = MultiByteToWideChar(1, 0, s.p, (int)s.n, w, (int)s.n);
  rt_top = (char *)(w + n);
  return os_narrow(w, n);
}
static wide *os_variables(const rt_list *more) { /* those of this program, and more: NAME=value. 0: only those of this program */
  if (!more->n) return 0;
  wide *all = GetEnvironmentStringsW(), *w;
  i64 n = 0, room = 0;
  while (all[n] || all[n + 1]) n++;
  for (i64 i = 0; i < (i64)more->n; i++) room += ((str *)more->p)[i].n + 1;
  rt_need((n + 2 * room + 8) * 2);
  wide *add = (wide *)(((u64)rt_top + 1) & ~1ull), *to = add + room + 1;
  w = add;
  for (i64 i = 0; i < (i64)more->n; i++) { str v = ((str *)more->p)[i]; w += v.n ? MultiByteToWideChar(65001, 0, v.p, (int)v.n, w, (int)v.n) : 0; *w++ = 0; }
  *w = 0;
  w = to;
  for (const wide *v = all; *v;) {
    int known = 0;
    i64 k = 0;
    for (const wide *m = add; *m; ) { /* names are the same in capital letters and small ones */
      for (k = 0; m[k] && m[k] != '=' && (m[k] == v[k] || ((m[k] | 32) == (v[k] | 32) && (m[k] | 32) >= 'a' && (m[k] | 32) <= 'z')); k++) {}
      known |= m[k] == '=' && v[k] == '=';
      while (*m) m++;
      m++;
    }
    for (k = 0; v[k]; k++) if (!known) *w++ = v[k];
    if (!known) *w++ = 0;
    v += k + 1;
  }
  for (const wide *m = add; *m || m[1]; m++) *w++ = *m;
  *w++ = 0;
  *w++ = 0;
  FreeEnvironmentStringsW(all);
  rt_top = (char *)w;
  return to;
}
typedef struct { void *process, *job, *in, *out, *err; } os_child;
static int os_launch(os_child *c, str program, const rt_list *arguments, str folder, const rt_list *more, const char *at, int beside, int limited) { /* 0: it did not start. beside: it ends with this program, and its errors come with its output */
  struct { u32 size; void *a, *b, *c; u32 x[7], flags; unsigned short show, n; void *d, *in, *out, *err, *list; } start = {.size = 112, .flags = 0x100};
  struct { void *process, *thread; u32 id, of; } made;
  struct { u32 size; void *safe; int inherit; } open = {24, 0, 1};
  char *mark = rt_top;
  int script = 0;
  str file = os_which(program, &script);
  if (!file.p) { rt_top = mark; rt_refuse(1, 2); return 0; }
  char *from = rt_top;
  if (script) {
    wide w[300];
    str cmd = os_narrow(w, GetSystemDirectoryW(w, 280)); /* it stands in front of the line as the program, too */
    sb_put("\\cmd.exe", 8);
    cmd.n += 8;
    from = rt_top;
    sb_c('"'); sb_put(cmd.p, cmd.n); sb_put("\" /e:ON /v:OFF /d /c \"\"", 23); sb_put(file.p, file.n); sb_c('"');
    file = cmd;
  } else { sb_c('"'); sb_put(file.p, file.n); sb_c('"'); }
  for (i64 i = 0; i < (i64)arguments->n; i++) {
    str s = ((str *)arguments->p)[i];
    if (!s.p) rt_stop(at, "used null");
    for (i64 k = 0; k < s.n; k++) if (!s.p[k] || (script && (s.p[k] == '\n' || s.p[k] == '\r'))) { rt_top = mark; rt_refuse(4, 87); return 0; } /* it cannot be handed over */
    sb_c(' ');
    sb_argument(s, script);
  }
  if (script) sb_c('"');
  str line = sb_end(from);
  wide *wline = os_wide(line);
  rt_top = (char *)wline + line.n * 2 + 2;
  wide *wfile = os_wide(file);
  rt_top = (char *)wfile + file.n * 2 + 2;
  wide *wfolder = folder.n ? os_wide(folder) : 0;
  if (wfolder) rt_top = (char *)wfolder + folder.n * 2 + 2;
  wide *variables = os_variables(more);
  void *ends[6] = {0}, *job = 0; /* in, out, err: first what the program gets, then what stays here */
  u64 list[16], room = sizeof list;
  int good = CreatePipe(&ends[0], &ends[3], &open, 1 << 16) && CreatePipe(&ends[4], &ends[1], &open, 1 << 16) && (beside || CreatePipe(&ends[5], &ends[2], &open, 1 << 16));
  for (int i = 3; i < 6 - beside && good; i++) good = SetHandleInformation(ends[i], 1, 0);
  good = good && InitializeProcThreadAttributeList(list, 1, 0, &room); /* only these three go over, not those of another task */
  if (good && (beside || limited)) { /* what it starts itself ends with it, too */
    u32 about[36] = {0};
    about[4] = beside ? 0x2000 : 0;
    job = CreateJobObjectW(0, 0);
    if (job) SetInformationJobObject(job, 9, about, sizeof about);
  }
  if (good) {
    start.in = ends[0], start.out = ends[1], start.err = beside ? ends[1] : ends[2], start.list = list;
    good = UpdateProcThreadAttribute(list, 0, 0x20002, ends, (beside ? 2 : 3) * sizeof *ends, 0, 0) && CreateProcessW(wfile, wline, 0, 0, 1, 0x80404 | (GetConsoleCP() ? 0 : 0x08000000), variables, wfolder, &start, &made);
    if (!good) os_failed();
    DeleteProcThreadAttributeList(list);
  } else os_failed();
  for (int i = 0; i < 6; i++) if (ends[i] && (i < 3 || !good)) CloseHandle(ends[i]);
  rt_top = mark;
  if (!good) { if (job) CloseHandle(job); return 0; }
  if (job) AssignProcessToJobObject(job, made.process);
  ResumeThread(made.thread);
  CloseHandle(made.thread);
  *c = (os_child){made.process, job, ends[3], ends[4], ends[5]};
  return 1;
}
static rt_list *rt_program(str program, const rt_list *arguments, str folder, str input, const rt_list *more, i64 ms, const char *at, int raw) { /* waits for it. null: it did not start. ms: 0 as long as it takes */
  os_child c;
  if (!os_launch(&c, program, arguments, folder, more, at, 0, ms > 0)) return 0;
  rt_away();
  os_feed feed = {c.in, input.p, input.n};
  os_pile out = {c.out}, err = {c.err};
  u32 code = 0;
  int late = 0;
  i64 end = os_clock() + ms * 1000000;
  void *wait[4] = {c.process, CreateThread(0, 1 << 16, os_fills, &out, 0x10000, 0), CreateThread(0, 1 << 16, os_fills, &err, 0x10000, 0)};
  if (input.n) wait[3] = CreateThread(0, 1 << 16, os_feeds, &feed, 0x10000, 0);
  else CloseHandle(c.in);
  for (int i = 0; i < 4; i++) if (wait[i]) {
    i64 left = (end - os_clock() + 999999) / 1000000;
    if (ms > 0 && !late && WaitForSingleObject(wait[i], left > 0 ? (u32)left : 0) == 258) { late = 1; TerminateJobObject(c.job, 1); }
    WaitForSingleObject(wait[i], ~0u);
    if (!i) GetExitCodeProcess(c.process, &code);
    CloseHandle(wait[i]);
  }
  if (c.job) CloseHandle(c.job);
  rt_back();
  return rt_ran(late ? RT_LATE : (int)code, &out, &err, raw);
}
#else
static str os_other_text(str s) { char *t = rt_top; for (i64 i = 0; i < s.n;) sb_char(rt_next(s, &i)); return sb_end(t); } /* not UTF-8: U+FFFD for what is wrong */
static int os_pipe(int *p) { /* neither end is one of the first three, and neither goes to another program */
  if (os_try(os_pipe_(p)) < 0) return 0;
  for (int i = 0; i < 2; i++) if (p[i] < 3) { int more = (int)os_control(p[i], OS_DUPLICATE, 3); os_close((void *)((i64)p[i] + 1)); p[i] = more; }
  return 1;
}
static void os_shut(int *fd) { if (*fd >= 0) os_close((void *)((i64)*fd + 1)); *fd = -1; }
static char **os_variables(const rt_list *more) { /* those of this program, and more: NAME=value */
  i64 n = 0, k = 0;
  char **all = os_env();
  if (!more->n) return all;
  while (all[n]) n++;
  rt_need((n + (i64)more->n + 2) * 8);
  char **to = (char **)(((u64)rt_top + 7) & ~7ull);
  rt_top = (char *)(to + n + (i64)more->n + 1);
  for (i64 i = 0; i < n; i++) {
    int known = 0;
    for (i64 j = 0; j < (i64)more->n; j++) { str m = ((str *)more->p)[j]; i64 e = 0; while (e < m.n && m.p[e] == all[i][e] && m.p[e] != '=') e++; known |= e < m.n && m.p[e] == '=' && all[i][e] == '='; }
    if (!known) to[k++] = all[i];
  }
  for (i64 j = 0; j < (i64)more->n; j++) { str m = ((str *)more->p)[j]; to[k++] = os_path(m); rt_top += m.n + 1; }
  to[k] = 0;
  return to;
}
typedef struct { i64 process; int in, out, err; } os_child;
static int os_launch(os_child *c, str program, const rt_list *arguments, str folder, const rt_list *more, const char *at, int beside, int limited) { /* 0: it did not start. beside: its errors come with its output */
  char *mark = rt_top;
  int path = 0, p[8] = {-1, -1, -1, -1, -1, -1, -1, -1}, *in = p, *out = p + 2, *err = p + 4, *say = p + 6; /* say: why it did not start */
  i64 n = (i64)arguments->n;
  for (i64 i = 0; i < program.n; i++) path |= program.p[i] == '/';
  for (i64 i = -1; i < n; i++) { str s = i < 0 ? program : ((str *)arguments->p)[i]; if (!s.p) rt_stop(at, "used null"); for (i64 k = 0; k < s.n; k++) if (!s.p[k]) { rt_refuse(4, 22); return 0; } }
  str all = path ? (str){"", 0} : rt_environment((str){"PATH", 4});
  if (!path && !all.n) all = (str){"/usr/local/bin:/usr/bin:/bin", 28};
  i64 places = 1;
  for (i64 i = 0; i < all.n; i++) places += all.p[i] == ':';
  rt_need((n + places + 4) * 8);
  char **argv = (char **)(((u64)rt_top + 7) & ~7ull), **files = argv + n + 2, *here = 0;
  rt_top = (char *)(files + places + 1);
  for (i64 i = -1; i < n; i++) { str s = i < 0 ? program : ((str *)arguments->p)[i]; argv[i + 1] = os_path(s); rt_top += s.n + 1; }
  argv[n + 1] = 0;
  if (path && folder.n && program.p[0] != '/') { rt_need(5000); if (os_folder(rt_top, 4096) > 0) { here = rt_top; rt_top += rt_cstr(here) + 1; } } /* it is meant from here, not from the folder */
  i64 k = 0;
  for (i64 i = 0, from = 0; i <= all.n; i++) if (i == all.n || all.p[i] == ':') {
    char *file = rt_top;
    if (here) { sb_put(here, rt_cstr(here)); sb_c('/'); }
    if (i > from) { sb_put(all.p + from, i - from); sb_c('/'); }
    sb_put(program.p, program.n);
    sb_c(0);
    files[k++] = file;
    from = i + 1;
  }
  files[k] = 0;
  char *to = folder.n ? os_path(folder) : 0;
  if (to) rt_top += folder.n + 1;
  char **variables = os_variables(more);
  i64 child = -1;
  if (beside || limited) os_careful();
  if (os_pipe(in) && os_pipe(out) && (beside || os_pipe(err)) && os_pipe(say) && !(child = os_try(os_fork()))) { /* the new process. it only calls the system */
    int why = 2;
    for (int i = 0; i < 256; i++) os_beside[i] = 0;
    if (beside || limited) os_group();
    for (int i = 0; i < 3; i++) os_place(i ? beside ? out[1] : p[i * 2 + 1] : in[0], i);
    for (int fd = 3; fd < 256; fd++) if (fd != say[1]) os_close((void *)((i64)fd + 1));
    if (to && (path = os_enter(to))) why = path;
    else for (char **f = files; *f; f++) { int e = os_become(*f, argv, variables); if (e != 2 && e != 20) why = e; }
    os_write(say[1], (char *)&why, 4);
    os_exit(127);
  }
  os_shut(&in[0]), os_shut(&out[1]), os_shut(&err[1]), os_shut(&say[1]);
  int why = 0;
  if (child > 0) { while (os_some(say[0], (char *)&why, 4, 0) < 0 && rt_error_code == 4) {} if (why) { os_wait(child); os_why(why); } }
  if (child < 0 || why) { for (int i = 0; i < 8; i++) os_shut(&p[i]); rt_top = mark; return 0; }
  os_shut(&say[0]);
  if (beside || limited) os_beside_put(0, child);
  rt_top = mark;
  *c = (os_child){child, in[1], out[0], err[0]};
  return 1;
}
static rt_list *rt_program(str program, const rt_list *arguments, str folder, str input, const rt_list *more, i64 ms, const char *at, int raw) { /* waits for it. null: it did not start. ms: 0 as long as it takes */
  os_child c;
  if (!os_launch(&c, program, arguments, folder, more, at, 0, ms > 0)) return 0;
  int late = 0;
  i64 end = os_clock() + ms * 1000000;
  rt_away();
  os_pile a[2] = {{0}, {0}};
  int full = !input.n;
  os_quiet(c.in);
  if (full) os_shut(&c.in);
  while (c.in >= 0 || c.out >= 0 || c.err >= 0) {
    i64 left = ms > 0 ? (end - os_clock() + 999999) / 1000000 : -1;
    if (ms > 0 && left <= 0) { late = 1; os_kill(c.process); break; }
    struct { int fd; short want, is; } f[3] = {{c.in, 4, 0}, {c.out, 1, 0}, {c.err, 1, 0}};
    if (os_poll(f, 3, left) <= 0) continue;
    if (f[0].is) {
      i64 done = os_some(c.in, (char *)input.p, input.n, 1);
      if (done > 0) input.p += done, input.n -= done;
      if ((done < 0 && rt_error_code != OS_AGAIN && rt_error_code != 4) || !input.n) os_shut(&c.in);
    }
    for (int i = 0; i < 2; i++) if (f[i + 1].is) {
      int *fd = i ? &c.err : &c.out;
      i64 done = os_pile_more(&a[i]) ? os_some(*fd, a[i].p + a[i].n, a[i].room - a[i].n, 0) : 0;
      if (done > 0) a[i].n += done;
      else if (!done || rt_error_code != 4) os_shut(fd);
    }
  }
  os_loud();
  os_shut(&c.in), os_shut(&c.out), os_shut(&c.err);
  int how = os_wait(c.process);
  if (ms > 0) os_beside_put(c.process, 0);
  rt_back();
  return rt_ran(late ? RT_LATE : how & 127 ? 128 + (how & 127) : how >> 8 & 255, &a[0], &a[1], raw);
}
#endif
static str rt_any_text(const rt_list *l) { /* what a program wrote, as text: UTF-8, or what a console of this system shows */
  char *s = rt_top;
  str t = {l->n ? l->p : "", (i64)l->n};
  if (!rt_is_text(t)) return os_other_text(t);
  sb_put(t.p, t.n);
  return sb_end(s);
}
static rt_list *rt_random_bytes(i64 n) { rt_need(n); if (!os_random(rt_top, n)) rt_stop("program", "the system gives no random numbers"); return rt_list_from(rt_top, 1, n); }
static void rt_sleep(i64 ns) { rt_flush(); rt_away(); rt_pause(ns); rt_back(); }
static str rt_next_line(void) { /* without the line end. null at the end of the input, with rt_error set */
  static char in[1 << 16];
  static i64 at, end;
  static int over;
  rt_need(1);
  char *s = rt_top;
  for (int any = 0;; any = 1) {
    if (at == end) {
      end = over ? 0 : os_input(in, sizeof in);
      at = 0;
      if (end < 0) { end = 0; return (str){0}; }
      if (!end) { over = 1; if (any) return sb_end(s); rt_error = 3; return (str){0}; }
    }
    i64 i = at;
    while (i < end && in[i] != '\n') i++;
    sb_put(in + at, i - at);
    at = i;
    if (i < end) { at++; if (rt_top > s && rt_top[-1] == '\r') rt_top--; return sb_end(s); }
  }
}
static str rt_read_line(void) {
  rt_flush();
#ifdef TASKS
  static os_mutex one = OS_MUTEX;
  rt_away();
  os_lock(&one);
  str s = rt_next_line();
  os_unlock(&one);
  rt_back();
  return s;
#else
  return rt_next_line();
#endif
}
static rt_list *rt_file_read(str path) {
  void *h = os_open(path, 0);
  if (!h) return 0;
  rt_list *l = rt_list_new();
  for (;;) {
    if ((u64)l->cap - (u64)l->n < 1 << 12) rt_grow(l, 1, (u64)l->n + ((u64)l->n >> 1) + (1 << 16));
    i64 k = os_read(h, l->p + (u64)l->n, (i64)((u64)l->cap - (u64)l->n));
    if (k < 0) { os_close(h); rt_destroy(l); return 0; }
    if (!k) break;
    l->n += k;
  }
  os_close(h);
  return l;
}
static void os_folders(str path) { for (i64 i = 1; i < path.n; i++) if (path.p[i] == '/' && path.p[i - 1] != ':') os_make_folder((str){path.p, i}); }
static int os_save(str path, const char *p, i64 n, int how) { /* makes the folders it needs. how: 1 anew, 2 at the end */
  void *h = os_open(path, how);
  if (!h && rt_error == 1) { os_folders(path); h = os_open(path, how); }
  if (!h) return 0;
  int ok = os_put(h, p, n);
  os_close(h);
  return ok;
}
static int rt_file_write(str path, str s, int how) { return os_save(path, s.p, s.n, how); }
static int rt_file_write_bytes(str path, const rt_list *l) { return os_save(path, l->p, (i64)l->n, 1); }
static rt_list *rt_file_facts(str path) { i64 a[3]; return os_facts(path, a) ? rt_list_from((char *)a, 8, 3) : 0; }
#if !defined(_WIN32)
static int os_two(str from, str to, int copy) {
  char *mark = rt_top, *a = os_path(from);
  rt_top = a + from.n + 1;
  char *b = os_path(to);
  int ok = !copy && os_try(os_rename(a, b)) >= 0;
  if (copy || (!ok && rt_error_code == 18)) { /* to another disk */
    rt_top = b + to.n + 1;
    rt_list *l = rt_file_read(from);
    ok = l && os_save(to, l->p, (i64)l->n, 1);
    if (l) rt_destroy(l);
    if (ok) os_same_rights(a, b);
    if (ok && !copy) ok = rt_file_delete(from);
  }
  rt_top = mark;
  return ok;
}
#endif
static int rt_file_two(str from, str to, int copy) { /* it is copied or moved, onto what was there. makes the folders it needs */
  if (os_two(from, to, copy)) return 1;
  i64 kind = rt_file_kind(from);
  if (rt_error != 1 || !kind) return 0;
  os_folders(to);
  return os_two(from, to, copy);
}

/* ---------- tasks ---------- */
#ifdef TASKS
/* A task has a heap of its own. What it is given, what it gives back and what goes through a Channel are copies, made into a heap that then
   changes its owner. So nothing but Tasks and Channels is ever seen by two threads, and what they are is only looked at under rt_lock.
   At most as many tasks run as there are processors. One that waits gives its place to the next one in the queue. */
typedef struct { u32 pieces, handles; } rt_kept; /* what is left of a heap that nobody works with */
typedef struct { int count; int task; } rt_shared; /* count: how many handles refer to it. a Channel (0), a Task (1), a socket (2) or a program (3) */
typedef struct { rt_obj h; rt_shared *what; u32 next, prev; } rt_handle; /* the object that stands for it in a heap */
typedef struct rt_thread {
  os_bell bell;
  struct rt_task *job;
  struct rt_thread *next, *before; /* among all that wait, or all that have nothing to do */
  struct rt_thread *beside; /* the next one that waits for the same Task or Channel */
  const char *where, *what;
} rt_thread;
typedef struct rt_task {
  rt_shared h;
  enum { QUEUED, RUNS, DONE } state;
  struct rt_task *next, *before; /* in the queue */
  void (*f)(struct rt_task *);
  const char *where;
  int alone; /* nobody has it: it goes away when it is done */
  rt_thread *waiting;
  rt_heap heap; /* what it was given */
  rt_kept out; /* what its result refers to */
  u64 result[2];
  u64 given[];
} rt_task;
typedef struct rt_message { struct rt_message *next; rt_kept kept; u64 v[2]; } rt_message;
typedef struct { rt_shared h; int closed; rt_message *first, *last; rt_thread *waiting, *latest; } rt_channel;

static os_mutex rt_lock = OS_MUTEX;
static rt_task *rt_first, *rt_last; /* the queue */
static rt_thread *rt_idle, *rt_waiting;
static int rt_alone, rt_alone_ends; /* how many tasks nobody has. the program is at its end and waits for them */
static int rt_running = 1, rt_outside, rt_limit; /* outside: they sleep, or wait for a line of input */
static LOCAL rt_thread *rt_self;
static rt_thread rt_main_thread = {.bell = OS_BELL};

static void *rt_shared_new(u64 n) { any64 *p = (any64 *)PIECE_AT(0, rt_piece_take(0, rt_piece_for(n))); for (u64 i = 0; i < (n + 7) / 8; i++) p[i] = 0; return p; }
static void rt_shared_end(void *p) { rt_pieces_end((u32)((u64)((char *)p - bf_base) / PIECE) + 1); }

/* waiting. all of this under rt_lock */
static void rt_dispatch(void) {
  while (rt_first && rt_running < rt_limit) {
    rt_task *t = rt_first;
    rt_thread *w = rt_idle;
    rt_first = t->next;
    if (rt_first) rt_first->before = 0; else rt_last = 0;
    t->state = RUNS;
    rt_running++;
    if (w) { rt_idle = w->next; w->job = t; os_ring(&w->bell); }
    else if (!os_thread(t)) rt_stop(t->where, "the system cannot start more threads");
  }
}
static void rt_stuck(void) { /* nothing runs and nothing ever will */
  static char all[2048];
  i64 n = 0;
  int count = 0, first = 1, receives = 0;
  const char *seen[8], *s = "every task waits, so none can go on: ";
  while (*s) all[n++] = *s++;
  for (rt_thread *w = &rt_main_thread; w; w = first ? rt_waiting : w->next, first = 0) { /* the first thread first. it always waits here */
    int known = 0;
    receives |= w->what[0] == 'r';
    for (int i = 0; i < count; i++) known |= seen[i] == w->where;
    if (known || count == 8) continue;
    seen[count++] = w->where;
    if (count > 1) for (s = ", "; *s;) all[n++] = *s++;
    for (s = w->what; *s;) all[n++] = *s++;
    for (s = " at "; *s;) all[n++] = *s++;
    for (s = w->where; *s && n < 1900;) all[n++] = *s++;
  }
  if (receives) for (s = ". when nothing more is sent, close() ends receive() and for"; *s;) all[n++] = *s++;
  all[n] = 0;
  rt_stop(rt_main_thread.where, all);
}
static void rt_rest(const char *where, const char *what) { /* until rt_ready */
  rt_thread *me = rt_self;
  me->where = where;
  me->what = what;
  me->before = 0;
  me->next = rt_waiting;
  if (rt_waiting) rt_waiting->before = me;
  rt_waiting = me;
  rt_running--;
  rt_dispatch();
  if (!rt_running && !rt_outside) rt_stuck();
  os_sleep(&me->bell, &rt_lock);
}
static void rt_ready(rt_thread *w) {
  if (w->before) w->before->next = w->next; else rt_waiting = w->next;
  if (w->next) w->next->before = w->before;
  rt_running++;
  os_ring(&w->bell);
}
static void rt_away(void) { os_lock(&rt_lock); rt_running--; rt_outside++; rt_dispatch(); os_unlock(&rt_lock); }
static void rt_back(void) { os_lock(&rt_lock); rt_running++; rt_outside--; os_unlock(&rt_lock); }

/* running */
static void rt_let_all(rt_kept k);
static void rt_run(rt_task *t) { /* in this thread, whatever it was doing */
  rt_heap heap = rt_h;
  rt_copies pairs = rt_pairs;
  char *top = rt_top;
  u32 from = rt_blocks_from, blocks = rt_blocks;
  i64 error = rt_error, code = rt_error_code;
  int deep = rt_deep, steps = rt_steps, hash_deep = rt_hash_deep, hash_left = rt_hash_left, show_deep = rt_show_deep;
  if (rt_blocks == rt_blocks_end) rt_blocks_more();
  *AT(NTH(rt_blocks)) = (rt_obj){.kind = BLOCK};
  rt_blocks_from = rt_blocks++;
  rt_h = t->heap;
  rt_pairs = (rt_copies){0};
  rt_deep = rt_steps = rt_hash_deep = rt_show_deep = 0;
  t->f(t);
  rt_let_all((rt_kept){rt_h.pieces, rt_h.handles});
  rt_h = heap;
  rt_pairs = pairs;
  rt_top = top;
  rt_blocks_from = from;
  rt_blocks = blocks;
  rt_error = error;
  rt_error_code = code;
  rt_deep = deep;
  rt_steps = steps;
  rt_hash_deep = hash_deep;
  rt_hash_left = hash_left;
  rt_show_deep = show_deep;
}
static void rt_done(rt_task *t) { t->state = DONE; for (rt_thread *w = t->waiting, *next; w; w = next) { next = w->beside; rt_ready(w); } t->waiting = 0; } /* under rt_lock */
static void rt_wait_for(rt_task *t, const char *where, const char *what) {
  os_lock(&rt_lock);
  if (t->state == QUEUED) { /* nobody has begun with it: this thread does it itself */
    if (t->before) t->before->next = t->next; else rt_first = t->next;
    if (t->next) t->next->before = t->before; else rt_last = t->before;
    t->state = RUNS;
    os_unlock(&rt_lock);
    rt_run(t);
    os_lock(&rt_lock);
    rt_done(t);
  }
  while (t->state != DONE) { rt_self->beside = t->waiting; t->waiting = rt_self; rt_rest(where, what); }
  os_unlock(&rt_lock);
}
static void rt_worker(void *job) {
  rt_thread me = {.bell = OS_BELL, .job = job};
  rt_self = &me;
#if defined(__linux__)
  char *other = os_reserve(16384);
  if (other) rt_watch_thread(other);
#endif
  rt_thread_begin();
  for (;;) {
    rt_task *t = me.job;
    rt_run(t);
    int alone = t->alone;
    if (alone) { rt_let_all(t->out); rt_shared_end(t); }
    os_lock(&rt_lock);
    if (!alone) rt_done(t);
    else if (!--rt_alone && rt_alone_ends) rt_ready(&rt_main_thread);
    rt_running--;
    me.next = rt_idle;
    rt_idle = &me;
    rt_dispatch();
    if (!rt_running && !rt_outside) rt_stuck();
    os_sleep(&me.bell, &rt_lock);
    os_unlock(&rt_lock);
  }
}
static void rt_tasks_begin(u64 blocks) { /* the first thread */
  rt_self = &rt_main_thread;
  for (int i = 0; i < 2; i++) {
    rt_unused[i] = rt_usable[i] = rt_region[i] + (i ? blocks : 0);
    rt_until[i] = rt_region[i] + HP_REGION;
    rt_pieces[i] = (rt_piece *)os_reserve(HP_REGION / PIECE * sizeof(rt_piece));
  }
  rt_base = rt_top = rt_end = os_reserve(RT_REGION);
  rt_text_room = RT_REGION;
  if (!rt_pieces[0] || !rt_pieces[1] || !rt_base) rt_stop("program", "out of memory");
  rt_h.used_ok = HEAP;
  rt_blocks = 1;
  rt_blocks_end = BLOCKS;
#ifdef PROCESSORS /* the tests try fewer */
  rt_limit = PROCESSORS;
#else
  rt_limit = os_processors();
  if (rt_limit < 1) rt_limit = 1;
#endif
}

/* handles */
static rt_handle *rt_handle_new(rt_shared *what) {
  rt_handle *o = rt_new(sizeof *o, HANDLE);
  o->what = what;
  o->next = rt_h.handles;
  if (o->next) ((rt_handle *)AT(o->next))->prev = NO(o);
  rt_h.handles = NO(o);
  return o;
}
static rt_handle *rt_handle_copy(rt_handle *a, rt_copies *c, u64 skip) {
  (void)skip;
  __atomic_add_fetch(&a->what->count, 1, __ATOMIC_RELAXED);
  rt_handle *o = rt_handle_new(a->what);
  rt_copied(c, a, o);
  return o;
}
static void rt_net_end(rt_shared *x), rt_child_end(rt_shared *x), rt_stream_end(rt_shared *x);
static void rt_let(rt_shared *x) { /* one handle less. a task that nobody can join any more is waited for */
  if (__atomic_sub_fetch(&x->count, 1, __ATOMIC_ACQ_REL)) return;
  if (x->task == 2) rt_net_end(x);
  else if (x->task == 3) rt_child_end(x);
  else if (x->task == 4) rt_stream_end(x);
  else if (x->task) {
    rt_task *t = (rt_task *)x;
    rt_wait_for(t, t->where, "the end of the task spawned");
    rt_let_all(t->out);
  } else for (rt_message *m = ((rt_channel *)x)->first, *next; m; m = next) { next = m->next; rt_let_all(m->kept); rt_shared_end(m); }
  rt_shared_end(x);
}
static void rt_let_all(rt_kept k) {
  while (k.handles) { rt_handle *h = (rt_handle *)AT(k.handles); k.handles = h->next; rt_let(h->what); }
  rt_pieces_end(k.pieces);
}
static void rt_handle_ends(rt_obj *o) {
  rt_handle *h = (rt_handle *)o;
  if (h->next) ((rt_handle *)AT(h->next))->prev = h->prev;
  if (h->prev) ((rt_handle *)AT(h->prev))->next = h->next; else rt_h.handles = h->next;
  rt_let(h->what);
}

/* copies for another task, and of what came from one */
static rt_heap rt_pack(void) { rt_heap mine = rt_h; rt_h = (rt_heap){.used_ok = HEAP}; rt_abroad = 1; return mine; } /* until rt_packed everything is made in a new heap */
static rt_heap rt_packed(rt_heap mine, rt_copies *c) { if (c->more) rt_raw_end(c->more); rt_heap made = rt_h; rt_h = mine; rt_abroad = 0; return made; }
static rt_kept rt_kept_of(rt_heap h) { return (rt_kept){h.pieces, h.handles}; }
static void *rt_along_with(rt_copies *c, void *o, rt_cloner *f) {
  if (!o || ((rt_obj *)o)->kind == ENDED) return 0;
  rt_obj *r = rt_copy_of(c, o);
  if (!r) {
    c->top = o;
    r = f(o, c, 0);
  }
  r->holds |= TREE; /* until rt_given: a variable will hold it */
  if (c->loose) { /* copies whose owner does not refer to them */
    u32 (*t)[2] = c->more ? c->more : c->few;
    for (u64 i = 0; i < (c->more ? c->size : c->n); i++) if (t[i][0]) {
      rt_obj *x = AT(t[i][1]);
      if (x->parent || x->holds & TREE) continue;
      rt_attach(r, x);
      rt_suspect(x);
    }
    c->loose = 0;
  }
  return r;
}
static void *rt_given(void *o) { if (o) ((rt_obj *)o)->holds &= ~(u32)TREE; return o; }
static void *rt_bring(void *o, rt_cloner *f) {
  rt_copies c = {0};
  rt_abroad = 1;
  void *r = rt_given(rt_along_with(&c, o, f));
  rt_abroad = 0;
  if (c.more) rt_raw_end(c.more);
  return r;
}
static str rt_text_along(str s) { /* a text that nothing owns: it lives as long as the heap */
  if (!s.p) return s;
  int c = hp_class(sizeof(rt_obj) + (u64)s.n);
  rt_obj *o = hp_alloc(1, c);
  *o = (rt_obj){.cls = (u32)c};
  rt_copy((char *)(o + 1), s.p, s.n);
  return (str){(char *)(o + 1), s.n};
}
static str rt_text_here(str s) {
  if (!s.p) return s;
  rt_need(s.n);
  char *p = rt_top;
  rt_copy(p, s.p, s.n);
  rt_top += s.n;
  return (str){p, s.n};
}

/* spawn f(x) and task.join() */
static rt_task *rt_task_new(u64 given, void (*f)(rt_task *), const char *where) {
  rt_task *t = rt_shared_new(sizeof *t + given);
  t->h = (rt_shared){1, 1};
  t->f = f;
  t->where = where;
  t->heap.used_ok = HEAP;
  return t;
}
static void rt_go_(rt_task *t, int alone) {
  os_lock(&rt_lock);
  t->alone = alone;
  rt_alone += alone;
  t->before = rt_last;
  if (rt_last) rt_last->next = t; else rt_first = t;
  rt_last = t;
  rt_dispatch();
  os_unlock(&rt_lock);
}
static rt_handle *rt_go(rt_task *t) { rt_handle *h = rt_handle_new(&t->h); rt_go_(t, 0); return h; }
static void rt_alone_end(void) { /* main is done */
  os_lock(&rt_lock);
  rt_alone_ends = 1;
  if (rt_alone) rt_rest("the end of main", "the end of the tasks spawned");
  os_unlock(&rt_lock);
}
static rt_task *rt_join_task(rt_handle *h, const char *at) { rt_task *t = (rt_task *)h->what; rt_wait_for(t, at, "join()"); return t; }

/* Channel */
static rt_handle *rt_channel_new(void) { rt_channel *c = rt_shared_new(sizeof *c); c->h.count = 1; return rt_handle_new(&c->h); }
static rt_message *rt_message_new(u64 more) { return rt_shared_new(sizeof(rt_message) + more); }
static void rt_send(rt_handle *h, rt_message *m, const char *at) {
  rt_channel *c = (rt_channel *)h->what;
  os_lock(&rt_lock);
  if (c->closed) { os_unlock(&rt_lock); rt_stop(at, "send() to a Channel that is closed"); }
  if (c->last) c->last->next = m; else c->first = m;
  c->last = m;
  rt_thread *w = c->waiting;
  if (w) { c->waiting = w->beside; rt_ready(w); }
  os_unlock(&rt_lock);
}
static rt_message *rt_receive(rt_handle *h, const char *at) { /* 0: closed and empty */
  rt_channel *c = (rt_channel *)h->what;
  os_lock(&rt_lock);
  while (!c->first && !c->closed) {
    rt_self->beside = 0;
    if (c->waiting) c->latest->beside = rt_self; else c->waiting = rt_self;
    c->latest = rt_self;
    rt_rest(at, "receive()");
  }
  rt_message *m = c->first;
  if (m && !(c->first = m->next)) c->last = 0;
  os_unlock(&rt_lock);
  return m;
}
static void rt_message_end(rt_message *m) { rt_let_all(m->kept); rt_shared_end(m); }
static void rt_close_channel(rt_handle *h) {
  rt_channel *c = (rt_channel *)h->what;
  os_lock(&rt_lock);
  c->closed = 1;
  for (rt_thread *w = c->waiting, *next; w; w = next) { next = w->beside; rt_ready(w); }
  c->waiting = 0;
  os_unlock(&rt_lock);
}

/* ---------- network ---------- */
/* h.task is 2. door: it waits for connections. answered: how many answers were given. ended: the other side sends nothing more.
   rest: what the system did not take yet, from..to of it. it goes out in rt_net_ready, which only the thread that made the socket calls. last: nothing comes after it.
   busy: how many use the number of the system now, and one more while it is open. it is given back at 0, since another connection gets the same number then */
typedef struct { rt_shared h; i64 fd; int closed, busy, door, answered, ended, last; void *owner; char *rest; i64 from, to; } rt_socket;
typedef struct { unsigned char b[32]; int n; } os_address; /* what the system calls a sockaddr */
#if defined(_WIN32)
typedef struct { i64 fd; short want, is; } os_asked;
static struct {
  int (__stdcall *WSAStartup)(u32, void *);
  i64 (__stdcall *socket)(int, int, int);
  int (__stdcall *connect)(i64, const void *, int);
  int (__stdcall *bind)(i64, const void *, int);
  int (__stdcall *listen)(i64, int);
  i64 (__stdcall *accept)(i64, void *, int *);
  int (__stdcall *send)(i64, const char *, int, int);
  int (__stdcall *recv)(i64, char *, int, int);
  int (__stdcall *shutdown)(i64, int);
  int (__stdcall *closesocket)(i64);
  int (__stdcall *ioctlsocket)(i64, u32, u32 *);
  int (__stdcall *WSAPoll)(os_asked *, u32, int);
  int (__stdcall *setsockopt)(i64, int, int, const void *, int);
  int (__stdcall *getsockopt)(i64, int, int, void *, int *);
  int (__stdcall *getsockname)(i64, void *, int *);
  int (__stdcall *getpeername)(i64, void *, int *);
  int (__stdcall *WSAGetLastError)(void);
  int (__stdcall *GetAddrInfoW)(const wide *, const wide *, const void *, void **);
  void (__stdcall *FreeAddrInfoW)(void *);
} os_ws;
static int os_ready_net; /* 1: it can be used */
static void os_net(void) {
  static const wide file[] = {'w', 's', '2', '_', '3', '2', '.', 'd', 'l', 'l', 0};
  static const char names[] = "WSAStartup\0socket\0connect\0bind\0listen\0accept\0send\0recv\0shutdown\0closesocket\0ioctlsocket\0WSAPoll\0setsockopt\0getsockopt\0getsockname\0getpeername\0WSAGetLastError\0GetAddrInfoW\0FreeAddrInfoW\0";
  os_lock(&rt_lock);
  if (!os_ready_net) {
    char data[512];
    void *h = LoadLibraryW(file), **f = (void **)&os_ws;
    for (const char *n = names; h && *n; n += rt_cstr(n) + 1) if (!(*f++ = GetProcAddress(h, n))) h = 0;
    if (!h || os_ws.WSAStartup(0x202, data)) rt_stop("program", "this system has no network");
    os_ready_net = 1;
  }
  os_unlock(&rt_lock);
}
static int n_error(void) { return os_ws.WSAGetLastError(); }
static i64 n_socket(int family, int kind) { i64 fd = os_ws.socket(family, kind, 0); u32 yes = 1; if (fd != -1) os_ws.ioctlsocket(fd, 0x8004667E, &yes); return fd; }
#define n_connect(fd, a) os_ws.connect(fd, (a)->b, (a)->n)
#define n_bind(fd, a) os_ws.bind(fd, (a)->b, (a)->n)
#define n_listen(fd) os_ws.listen(fd, 128)
#define n_send(fd, p, n) os_ws.send(fd, p, (int)(n), 0)
#define n_recv(fd, p, n) os_ws.recv(fd, p, (int)(n), 0)
#define n_shutdown(fd, how) os_ws.shutdown(fd, how)
#define n_close(fd) os_ws.closesocket(fd)
#define n_poll(f, n, ms) os_ws.WSAPoll(f, (u32)(n), ms)
#define n_option(fd, level, what, p) os_ws.setsockopt(fd, level, what, p, 4)
#define n_ask_option(fd, level, what, p, n) os_ws.getsockopt(fd, level, what, p, n)
#define n_name(fd, a) os_ws.getsockname(fd, (a)->b, &(a)->n)
#define n_peer(fd, a) os_ws.getpeername(fd, (a)->b, &(a)->n)
static i64 n_accept(i64 door) { i64 fd = os_ws.accept(door, 0, 0); u32 yes = 1; if (fd != -1) os_ws.ioctlsocket(fd, 0x8004667E, &yes); return fd; }
enum { N_AGAIN = 10035, N_BEGUN = 10035, N_INTERRUPTED = 10004, N_REFUSED = 10061, N_TIME = 10060, N_USED = 10048, N_RESET = 10054, N_GONE = 10053, N_NO_WAY = 10051, N_NO_HOST = 10065, N_BROKEN = 10058, N_SIX = 23, N_LEVEL = 0xFFFF, N_ONLY_SIX = 27, N_ERROR = 0x1007 };
#elif defined(__linux__)
typedef struct { int fd; short want, is; } os_asked;
#if defined(__x86_64__)
enum { SYS_SOCKET = 41, SYS_CONNECT = 42, SYS_ACCEPT4 = 288, SYS_SENDTO = 44, SYS_RECVFROM = 45, SYS_SHUTDOWN = 48, SYS_BIND = 49, SYS_LISTEN = 50, SYS_GETSOCKNAME = 51, SYS_GETPEERNAME = 52, SYS_SETSOCKOPT = 54, SYS_GETSOCKOPT = 55 };
#else
enum { SYS_SOCKET = 198, SYS_CONNECT = 203, SYS_ACCEPT4 = 242, SYS_SENDTO = 206, SYS_RECVFROM = 207, SYS_SHUTDOWN = 210, SYS_BIND = 200, SYS_LISTEN = 201, SYS_GETSOCKNAME = 204, SYS_GETPEERNAME = 205, SYS_SETSOCKOPT = 208, SYS_GETSOCKOPT = 209 };
#endif
#define os_net()
static LOCAL int os_net_error;
static i64 n_did(i64 r) { if (r < 0) { os_net_error = (int)-r; return -1; } return r; }
static int n_error(void) { return os_net_error; }
#define n_socket(family, kind) n_did(os_call(SYS_SOCKET, family, (kind) | 02004000, 0, 0, 0, 0)) /* it does not wait, and does not go to other programs */
#define n_connect(fd, a) n_did(os_call(SYS_CONNECT, fd, (i64)(a)->b, (a)->n, 0, 0, 0))
#define n_bind(fd, a) n_did(os_call(SYS_BIND, fd, (i64)(a)->b, (a)->n, 0, 0, 0))
#define n_listen(fd) n_did(os_call(SYS_LISTEN, fd, 128, 0, 0, 0, 0))
#define n_accept(fd) n_did(os_call(SYS_ACCEPT4, fd, 0, 0, 02004000, 0, 0))
#define n_send(fd, p, n) n_did(os_call(SYS_SENDTO, fd, (i64)(p), n, 0x4000, 0, 0))
#define n_recv(fd, p, n) n_did(os_call(SYS_RECVFROM, fd, (i64)(p), n, 0, 0, 0))
#define n_shutdown(fd, how) os_call(SYS_SHUTDOWN, fd, how, 0, 0, 0, 0)
#define n_close(fd) os_call(SYS_CLOSE, fd, 0, 0, 0, 0, 0)
static i64 n_poll(os_asked *f, i64 n, i64 ms) { i64 t[2] = {ms / 1000, ms % 1000 * 1000000}; return n_did(os_call(SYS_PPOLL, (i64)f, n, (i64)t, 0, 8, 0)); }
#define n_option(fd, level, what, p) os_call(SYS_SETSOCKOPT, fd, level, what, (i64)(p), 4, 0)
#define n_ask_option(fd, level, what, p, n) os_call(SYS_GETSOCKOPT, fd, level, what, (i64)(p), (i64)(n), 0)
#define n_name(fd, a) os_call(SYS_GETSOCKNAME, fd, (i64)(a)->b, (i64)&(a)->n, 0, 0, 0)
#define n_peer(fd, a) os_call(SYS_GETPEERNAME, fd, (i64)(a)->b, (i64)&(a)->n, 0, 0, 0)
enum { N_AGAIN = 11, N_BEGUN = 115, N_INTERRUPTED = 4, N_REFUSED = 111, N_TIME = 110, N_USED = 98, N_RESET = 104, N_GONE = 103, N_NO_WAY = 101, N_NO_HOST = 113, N_BROKEN = 32, N_SIX = 10, N_LEVEL = 1, N_ONLY_SIX = 26, N_ERROR = 4 };
#else
typedef struct { int fd; short want, is; } os_asked;
extern int socket(int, int, int);
extern int connect(int, const void *, u32);
extern int bind(int, const void *, u32);
extern int listen(int, int);
extern int accept(int, void *, u32 *);
extern long send(int, const void *, unsigned long, int);
extern long recv(int, void *, unsigned long, int);
extern int shutdown(int, int);
extern int setsockopt(int, int, int, const void *, u32);
extern int getsockopt(int, int, int, void *, u32 *);
extern int getsockname(int, void *, u32 *);
extern int getpeername(int, void *, u32 *);
extern int getaddrinfo(const char *, const char *, const void *, void **);
extern void freeaddrinfo(void *);
#define os_net()
static int n_error(void) { return *__error(); }
static i64 n_ours(i64 fd) { int yes = 1; if (fd >= 0) { os_control((int)fd, 4, 4); os_control((int)fd, 2, 1); setsockopt((int)fd, 0xFFFF, 0x1022, &yes, 4); } return fd; } /* it does not wait, does not go to other programs and sends no signal */
#define n_socket(family, kind) n_ours(socket(family, kind, 0))
#define n_connect(fd, a) connect((int)(fd), (a)->b, (u32)(a)->n)
#define n_bind(fd, a) bind((int)(fd), (a)->b, (u32)(a)->n)
#define n_listen(fd) listen((int)(fd), 128)
#define n_accept(fd) n_ours(accept((int)(fd), 0, 0))
#define n_send(fd, p, n) send((int)(fd), p, (unsigned long)(n), 0)
#define n_recv(fd, p, n) recv((int)(fd), p, (unsigned long)(n), 0)
#define n_shutdown(fd, how) shutdown((int)(fd), how)
#define n_close(fd) close((int)(fd))
#define n_poll(f, n, ms) poll(f, (u32)(n), (int)(ms))
#define n_option(fd, level, what, p) setsockopt((int)(fd), level, what, p, 4)
#define n_ask_option(fd, level, what, p, n) getsockopt((int)(fd), level, what, p, (u32 *)(n))
#define n_name(fd, a) getsockname((int)(fd), (a)->b, (u32 *)&(a)->n)
#define n_peer(fd, a) getpeername((int)(fd), (a)->b, (u32 *)&(a)->n)
enum { N_AGAIN = 35, N_BEGUN = 36, N_INTERRUPTED = 4, N_REFUSED = 61, N_TIME = 60, N_USED = 48, N_RESET = 54, N_GONE = 53, N_NO_WAY = 51, N_NO_HOST = 65, N_BROKEN = 32, N_SIX = 30, N_LEVEL = 0xFFFF, N_ONLY_SIX = 27, N_ERROR = 0x1007 };
#endif
static void *rt_net_failed(int e) { rt_error = 4; rt_error_code = e; return 0; }
static str rt_net_text(i64 e) { /* what went wrong, or null */
  static const struct { int e; str s; } all[] = {{N_REFUSED, {"connection refused", 18}}, {N_TIME, {"timed out", 9}}, {N_USED, {"this port is in use", 19}}, {N_RESET, {"the other side broke off", 24}}, {N_GONE, {"the other side broke off", 24}}, {N_BROKEN, {"the other side does not read any more", 37}}, {N_NO_WAY, {"no network", 10}}, {N_NO_HOST, {"no way to this address", 22}}};
  for (u64 i = 0; i < sizeof all / sizeof *all; i++) if (all[i].e == e) return all[i].s;
  return (str){0};
}
static int rt_net_address(os_address *a, str s, i64 port) { /* 127.0.0.1 or ::1. 0: it is neither */
  *a = (os_address){.n = 16};
  int six = 0, k = 0, digits = 0, gap = -1;
  u32 v = 0;
  unsigned char *to = a->b + 4;
  for (i64 i = 0; i < s.n; i++) six |= s.p[i] == ':';
  if (six) {
    a->n = 28;
    to = a->b + 8;
    for (i64 i = 0; i <= s.n; i++) {
      char c = i < s.n ? s.p[i] : ':';
      u32 d = (u32)(c - '0') < 10 ? (u32)(c - '0') : (u32)((c | 32) - 'a') < 6 ? (u32)((c | 32) - 'a' + 10) : 99;
      if (d < 99) { if (++digits > 4) return 0; v = v * 16 + d; continue; }
      if (c != ':') return 0;
      if (digits) { if (k > 14) return 0; to[k++] = (unsigned char)(v >> 8); to[k++] = (unsigned char)v; v = 0; digits = 0; }
      if (i + 1 < s.n && s.p[i + 1] == ':') { if (gap >= 0) return 0; gap = k; i++; }
      else if (i + 1 == s.n && !(gap == k)) return 0;
    }
    if (gap < 0 ? k != 16 : k > 14) return 0;
    if (gap >= 0) { int n = k - gap; for (int i = 1; i <= n; i++) { to[16 - i] = to[k - i]; if (k - i < 16 - n) to[k - i] = 0; } }
  } else {
    for (i64 i = 0; i <= s.n; i++) {
      u32 d = i < s.n ? (u32)(s.p[i] - '0') : 99;
      if (d < 10) { v = v * 10 + d; if (++digits > 3 || v > 255) return 0; continue; }
      if (!digits || k > 3 || (i < s.n && s.p[i] != '.')) return 0;
      to[k++] = (unsigned char)v;
      v = 0;
      digits = 0;
    }
    if (k != 4) return 0;
  }
#if defined(__APPLE__)
  a->b[0] = (unsigned char)a->n;
  a->b[1] = six ? N_SIX : 2;
#else
  a->b[0] = six ? N_SIX : 2;
#endif
  a->b[2] = (unsigned char)(port >> 8);
  a->b[3] = (unsigned char)port;
  return 1;
}
static str rt_net_written(const unsigned char *b) { /* the text of an address */
  int six = b[1] == N_SIX || b[0] == N_SIX, mapped = six;
  char *s = rt_top;
  for (int i = 0; i < 12 && mapped; i++) mapped = b[8 + i] == (i < 10 ? 0 : 255);
  if (!six || mapped) for (int i = 0; i < 4; i++) { if (i) sb_c('.'); sb_int(b[(mapped ? 20 : 4) + i], 0, 0); }
  else for (int i = 0; i < 16; i += 2) { if (i) sb_c(':'); sb_hex((u64)(b[8 + i] << 8 | b[9 + i]), 0, 0); }
  return sb_end(s);
}
static rt_list *rt_net_find(str host) { /* the addresses of a name, as the system finds them. null: it is asked in another way */
#if defined(__linux__)
  return 0;
#else
  os_net();
  rt_list *l = rt_list_new();
  char *mark = rt_top;
  struct { int flags, family, kind, protocol; u64 n; void *name; unsigned char *address; void *next; } want = {.kind = 1}, *found = 0;
#if defined(_WIN32)
  wide *w = os_wide(host);
  rt_top = (char *)w + host.n * 2 + 2;
  rt_away();
  int bad = os_ws.GetAddrInfoW(w, 0, &want, (void **)&found);
#else
  char *w = os_path(host);
  rt_top += host.n + 1;
  rt_away();
  int bad = getaddrinfo(w, 0, &want, (void **)&found);
#endif
  rt_back();
  if (bad) found = 0;
  for (typeof(found) a = found; a; a = a->next) {
    char *top = rt_top;
    str s = rt_store_text(&l->h, rt_net_written(a->address));
    RT_ADD(str, l, s);
    rt_top = top;
  }
#if defined(_WIN32)
  if (found) os_ws.FreeAddrInfoW(found);
#else
  if (found) freeaddrinfo(found);
#endif
  rt_top = mark;
  return l;
#endif
}
static rt_handle *rt_net_new(i64 fd, int door) {
  rt_socket *s = rt_shared_new(sizeof *s);
  s->h = (rt_shared){1, 2};
  s->fd = fd;
  s->door = door;
  s->busy = 1;
  s->owner = &rt_h;
  int yes = 1;
  if (!door) n_option(fd, 6, 1, &yes); /* what is sent goes out at once */
  return rt_handle_new(&s->h);
}
#define CLOSED(s) __atomic_load_n(&(s)->closed, __ATOMIC_ACQUIRE)
static int rt_net_use(rt_socket *s) { /* 0: it is closed */
  int n = __atomic_load_n(&s->busy, __ATOMIC_ACQUIRE);
  while (n && !CLOSED(s)) if (__atomic_compare_exchange_n(&s->busy, &n, n + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return 1;
  return 0;
}
static void rt_net_used(rt_socket *s) { if (!__atomic_sub_fetch(&s->busy, 1, __ATOMIC_ACQ_REL)) n_close(s->fd); }
static void rt_net_shut(rt_socket *s) { if (!__atomic_exchange_n(&s->closed, 1, __ATOMIC_ACQ_REL)) { if (!s->door) n_shutdown(s->fd, 2); rt_net_used(s); } }
static void rt_net_let(rt_socket *s) { rt_shared_end(s->rest); }
static void rt_net_rest(rt_socket *s) { /* sends what is left, as much as the system takes now */
  while (s->from < s->to) {
    i64 k = CLOSED(s) ? -1 : n_send(s->fd, s->rest + s->from, s->to - s->from > 1 << 24 ? 1 << 24 : s->to - s->from);
    if (k >= 0) { s->from += k; continue; }
    int e = CLOSED(s) ? N_BROKEN : n_error();
    if (e == N_AGAIN) return;
    if (e != N_INTERRUPTED) { s->from = s->to; rt_net_shut(s); }
  }
  if (s->rest) rt_net_let(s);
  s->rest = 0;
  s->from = s->to = 0;
  if (s->last && !CLOSED(s)) n_shutdown(s->fd, 1);
}
static void rt_net_later(rt_socket *s, const char *p, i64 n) {
  i64 old = s->to - s->from;
  char *b = PIECE_AT(0, rt_piece_take(0, rt_piece_for((u64)(old + n))));
  rt_copy(b, s->rest + s->from, old);
  rt_copy(b + old, p, n);
  if (s->rest) rt_net_let(s);
  s->rest = b;
  s->from = 0;
  s->to = old + n;
}
static void rt_net_finish(rt_socket *s) { if (s->owner == &rt_h && s->rest) s->last = 1; else if (rt_net_use(s)) { n_shutdown(s->fd, 1); rt_net_used(s); } }
static int rt_net_wait(rt_socket *s, int want, i64 ms) { /* until it can go on. ms < 0: as long as it takes. 0: the time is over */
  if (s->closed) return 1;
  rt_flush();
  rt_away();
  int ok = 0;
  while (!ok) {
    os_asked f = {s->fd, (short)want, 0};
    i64 now = s->door ? 200 : 5000; /* another task can close it. the system does not say that for a door */
    if (ms >= 0 && ms < now) now = ms;
    ok = n_poll(&f, 1, (int)now) > 0 || CLOSED(s);
    if (ms >= 0 && (ms -= now) <= 0) break;
  }
  rt_back();
  return ok;
}
#if defined(_WIN32)
enum { N_READ = 0x100, N_WRITE = 0x10 };
#else
enum { N_READ = 1, N_WRITE = 4 };
#endif
static rt_handle *rt_net_connect(str address, i64 port, i64 ms) {
  os_address a;
  os_net();
  if (!rt_net_address(&a, address, port)) return rt_net_failed(N_NO_HOST);
  i64 fd = n_socket(a.n == 28 ? N_SIX : 2, 1);
  if (fd < 0) return rt_net_failed(n_error());
  int e = n_connect(fd, &a) < 0 ? n_error() : 0;
  if (e == N_BEGUN || e == N_AGAIN || e == N_INTERRUPTED) {
    rt_away();
    for (e = N_TIME; ms > 0; ms -= 200) { /* old Windows does not wake up when it fails */
      os_asked f = {fd, N_WRITE, 0};
      int why = 0, n = 4;
      i64 r = n_poll(&f, 1, 200);
      n_ask_option(fd, N_LEVEL, N_ERROR, &why, &n);
      if (r > 0 || why) { e = why; break; }
    }
    rt_back();
  }
  if (e) { n_close(fd); return rt_net_failed(e); }
  return rt_net_new(fd, 0);
}
static rt_handle *rt_net_listen(i64 port, int open) { /* open: for other computers, too */
  os_net();
  for (int six = open; six >= 0; six--) {
    os_address a;
    int yes = 1, no = 0;
    rt_net_address(&a, six ? (str){"::", 2} : open ? (str){"0.0.0.0", 7} : (str){"127.0.0.1", 9}, port);
    i64 fd = n_socket(six ? N_SIX : 2, 1);
    if (fd < 0) { rt_net_failed(n_error()); continue; }
#if defined(_WIN32)
    n_option(fd, N_LEVEL, ~4, &yes); /* nobody else can take the port */
#else
    n_option(fd, N_LEVEL, N_LEVEL == 1 ? 2 : 4, &yes); /* it can be taken again right after the program ended */
#endif
    if (six) n_option(fd, 41, N_ONLY_SIX, &no);
    if (n_bind(fd, &a) >= 0 && n_listen(fd) >= 0) return rt_net_new(fd, 1);
    int e = n_error();
    n_close(fd);
    rt_net_failed(e);
    if (e == N_USED || e == 13 || e == 10013) { if (e != N_USED) rt_error = 2; break; }
  }
  return 0;
}
static rt_handle *rt_net_accept(rt_handle *h, int wait) { /* wait: 0 when it is only asked */
  rt_socket *s = (rt_socket *)h->what;
  if (!rt_net_use(s)) { rt_error = 3; return 0; }
  i64 fd = -1;
  for (;;) {
    if (CLOSED(s)) { rt_error = 3; break; }
    fd = n_accept(s->fd);
    if (fd >= 0) break;
    int e = n_error();
    if (e == N_AGAIN && wait) rt_net_wait(s, N_READ, -1);
    else if (e != N_INTERRUPTED && e != N_RESET && e != N_GONE) { rt_net_failed(e); break; }
  }
  rt_net_used(s);
  return fd >= 0 ? rt_net_new(fd, 0) : 0;
}
static rt_list *rt_net_receive(rt_handle *h, i64 ms) { /* what has come. nothing: the other side is done, or it was closed here. null: it failed, or the time is over */
  rt_socket *s = (rt_socket *)h->what;
  rt_need(1 << 16);
  i64 n = 0;
  int bad = 0;
  if (rt_net_use(s)) {
    while (!CLOSED(s) && !bad) {
      n = n_recv(s->fd, rt_top, 1 << 16);
      if (n >= 0) break;
      n = 0;
      int e = n_error();
      if (e == N_AGAIN) { if (!rt_net_wait(s, N_READ, ms)) bad = N_TIME; }
      else if (e != N_INTERRUPTED) bad = e;
    }
    rt_net_used(s);
  }
  if (bad) return rt_net_failed(bad);
  if (!n) s->ended = 1;
  return rt_list_from(rt_top, 1, n);
}
static int rt_net_put(rt_socket *s, const char *p, i64 n, int later) { /* later: it does not wait for a slow reader when rt_net_ready will send the rest */
  later = later && s->owner == &rt_h;
  if (later && s->rest) { rt_net_later(s, p, n); return 1; }
  if (!rt_net_use(s)) { rt_net_failed(N_BROKEN); return 0; }
  int bad = 0;
  while (n > 0 && !bad) {
    i64 k = CLOSED(s) ? -1 : n_send(s->fd, p, n > 1 << 24 ? 1 << 24 : n);
    if (k >= 0) { p += k; n -= k; continue; }
    int e = CLOSED(s) ? N_BROKEN : n_error();
    if (e == N_AGAIN && later) { rt_net_later(s, p, n); break; }
    if (e == N_AGAIN) { if (!rt_net_wait(s, N_WRITE, 60000)) bad = N_TIME; }
    else if (e != N_INTERRUPTED) bad = e;
  }
  rt_net_used(s);
  if (bad) rt_net_failed(bad);
  return !bad;
}
static void rt_net_drain(rt_socket *s) { /* waits until the other side took what is left, or takes nothing for 10 seconds */
  if (!s->rest) return;
  rt_away();
  for (i64 left = 0; s->rest && left != s->to - s->from; rt_net_rest(s)) {
    os_asked f = {s->fd, N_WRITE, 0};
    left = s->to - s->from;
    n_poll(&f, 1, 10000);
  }
  rt_back();
}
static void rt_net_end(rt_shared *x) { /* nobody has it any more. what is left goes out, if the other side reads it */
  rt_socket *s = (rt_socket *)x;
  rt_net_drain(s);
  if (s->rest) rt_net_let(s);
  if (!s->closed) n_close(s->fd);
}
static void rt_net_close(rt_handle *h) { rt_net_shut((rt_socket *)h->what); }
static i64 rt_net_port(rt_handle *h) { os_address a = {.n = 28}; rt_socket *s = (rt_socket *)h->what; if (rt_net_use(s)) { n_name(s->fd, &a); rt_net_used(s); } return a.b[2] << 8 | a.b[3]; }
static str rt_net_peer(rt_handle *h) { os_address a = {.n = 28}; rt_socket *s = (rt_socket *)h->what; if (!rt_net_use(s)) return (str){"", 0}; n_peer(s->fd, &a); rt_net_used(s); return rt_net_written(a.b); }
static void rt_net_answer(rt_handle *h) { __atomic_add_fetch(&((rt_socket *)h->what)->answered, 1, __ATOMIC_ACQ_REL); }
/* an answer that goes out in parts. it is complete when nobody has it any more. how: 1 the length of each part stands before it, 2 the other side wants no body, 4 nothing comes after it */
typedef struct { rt_shared h; rt_shared *to; int how; } rt_stream; /* h.task is 4 */
static rt_handle *rt_stream_new(rt_handle *h, i64 how) {
  rt_stream *x = rt_shared_new(sizeof *x);
  x->h = (rt_shared){1, 4};
  __atomic_add_fetch(&h->what->count, 1, __ATOMIC_RELAXED);
  x->to = h->what;
  x->how = (int)how;
  return rt_handle_new(&x->h);
}
static int rt_stream_put(rt_socket *s, const char *p, i64 n) {
  if (s->owner == &rt_h) rt_net_drain(s);
  if (!s->rest && rt_net_put(s, p, n, 0)) return 1;
  rt_net_shut(s); /* a part of it may be missing: nothing can follow */
  rt_net_failed(N_BROKEN);
  return 0;
}
static int rt_stream_send(rt_handle *h, const char *p, i64 n) {
  rt_stream *x = (rt_stream *)h->what;
  rt_socket *s = (rt_socket *)x->to;
  if (CLOSED(s)) { rt_net_failed(N_BROKEN); return 0; }
  if (!n || x->how & 2) return 1;
  if (!(x->how & 1)) return rt_stream_put(s, p, n);
  rt_need(n + 32);
  char *b = rt_top, *t = b;
  int k = 60;
  while (k && !(n >> k)) k -= 4;
  for (; k >= 0; k -= 4) *t++ = "0123456789abcdef"[n >> k & 15];
  *t++ = '\r'; *t++ = '\n';
  rt_copy(t, p, n);
  t += n;
  *t++ = '\r'; *t++ = '\n';
  return rt_stream_put(s, b, t - b);
}
static void rt_stream_end(rt_shared *h) {
  rt_stream *x = (rt_stream *)h;
  rt_socket *s = (rt_socket *)x->to;
  if ((x->how & 3) == 1 && !CLOSED(s)) rt_stream_put(s, "0\r\n\r\n", 5);
  if (x->how & 4) rt_net_finish(s);
  __atomic_add_fetch(&s->answered, 1, __ATOMIC_ACQ_REL);
  rt_let(x->to);
}
static i64 rt_net_answered(rt_handle *h) { return __atomic_load_n(&((rt_socket *)h->what)->answered, __ATOMIC_ACQUIRE); }
static i64 rt_net_left(rt_handle *h) { rt_socket *s = (rt_socket *)h->what; return s->to - s->from; }
static i64 rt_net_users(rt_handle *h) { return __atomic_load_n(&h->what->count, __ATOMIC_ACQUIRE); }
static rt_list *rt_net_ready(const rt_list *all, i64 ms) { /* sends what is left. gives the places of those that have something to read */
  i64 n = 0, r = 0;
  char *mark = rt_top;
  rt_need(((i64)all->n + 1) * 24);
  os_asked *f = (os_asked *)(((u64)rt_top + 7) & ~7ull);
  i64 *place = (i64 *)(f + (i64)all->n);
  rt_list *l = rt_list_new();
#define SOCKET(i) ((rt_socket *)((rt_handle *)AT(((ref *)all->p)[i]))->what)
  for (i64 i = 0; i < (i64)all->n; i++) {
    rt_socket *s = SOCKET(i);
    int want = (s->ended ? 0 : N_READ) | (s->rest ? N_WRITE : 0);
    if (want && rt_net_use(s)) { f[n] = (os_asked){s->fd, (short)want, 0}; place[n++] = i; }
    else if (want & N_READ) { RT_ADD(i64, l, i); ms = 0; } /* closed here: there is an end to read */
  }
  rt_flush();
  rt_away();
  if (n) r = n_poll(f, n, (int)ms); else rt_pause(ms * 1000000);
  rt_back();
  for (i64 i = 0; i < n; i++) {
    rt_socket *s = SOCKET(place[i]);
    if (r > 0 && f[i].is) {
      if (s->rest) rt_net_rest(s);
      if (!s->ended && f[i].is & ~N_WRITE) RT_ADD(i64, l, place[i]);
    }
    rt_net_used(s);
  }
#undef SOCKET
  rt_top = mark;
  return l;
}
static rt_list *rt_net_ask(str address, i64 port, const rt_list *question, i64 ms) { /* one packet there and one back */
  os_address a;
  os_net();
  if (!rt_net_address(&a, address, port)) return rt_net_failed(N_NO_HOST);
  i64 fd = n_socket(a.n == 28 ? N_SIX : 2, 2), n = -1;
  if (fd < 0) return rt_net_failed(n_error());
  rt_need(1 << 16);
  if (n_connect(fd, &a) >= 0 && n_send(fd, question->p, (i64)question->n) >= 0) {
    os_asked f = {fd, N_READ, 0};
    rt_away();
    i64 r = n_poll(&f, 1, (int)ms);
    rt_back();
    if (r > 0) n = n_recv(fd, rt_top, 1 << 16);
    else { n_close(fd); return rt_net_failed(N_TIME); }
  }
  int e = n < 0 ? n_error() : 0;
  n_close(fd);
  return n < 0 ? rt_net_failed(e) : rt_list_from(rt_top, 1, n);
}

/* ---------- a program that runs beside this one ---------- */
typedef struct { rt_shared h; os_child c; int stopped, waited, busy; i64 code; char *input; i64 left, room; } rt_child; /* h.task is 3. waited: 1 somebody waits for its end, 2 it ended with code. input: what it still gets */
static rt_handle *rt_child_start(str program, const rt_list *arguments, str folder, const rt_list *more, const char *at) {
  os_child c;
  rt_flush();
  if (!os_launch(&c, program, arguments, folder, more, at, 1, 0)) return 0;
  rt_child *x = rt_shared_new(sizeof *x);
  x->h = (rt_shared){1, 3};
  x->c = c;
  return rt_handle_new(&x->h);
}
static i64 rt_child_wait(rt_handle *h) {
  rt_child *x = (rt_child *)h->what;
  int none = 0;
  rt_flush();
  rt_away();
  if (__atomic_compare_exchange_n(&x->waited, &none, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
#if defined(_WIN32)
    u32 code = 0;
    WaitForSingleObject(x->c.process, ~0u);
    GetExitCodeProcess(x->c.process, &code);
    x->code = (int)code;
#else
    int how = os_wait(x->c.process);
    os_beside_put(x->c.process, 0);
    x->code = how & 127 ? 128 + (how & 127) : how >> 8 & 255;
#endif
    __atomic_store_n(&x->waited, 2, __ATOMIC_RELEASE);
  } else while (__atomic_load_n(&x->waited, __ATOMIC_ACQUIRE) != 2) rt_pause(5000000);
  rt_back();
  return x->code;
}
#if defined(_WIN32)
static void rt_child_stop(rt_handle *h) { rt_child *x = (rt_child *)h->what; __atomic_store_n(&x->stopped, 1, __ATOMIC_RELEASE); TerminateJobObject(x->c.job, 1); }
static void rt_child_last(rt_handle *h) { void *in = __atomic_exchange_n(&((rt_child *)h->what)->c.in, 0, __ATOMIC_ACQ_REL); if (in) CloseHandle(in); } /* it gets no more input */
static rt_list *rt_child_receive(rt_handle *h) { /* what it wrote. nothing: it writes no more */
  u32 done = 0;
  rt_need(1 << 16);
  rt_flush();
  rt_away();
  int ok = ReadFile(((rt_child *)h->what)->c.out, rt_top, 1 << 16, &done, 0);
  rt_back();
  return rt_list_from(rt_top, 1, ok ? done : 0);
}
static int rt_child_send(rt_handle *h, str s) {
  rt_child *x = (rt_child *)h->what;
  if (!x->c.in) return rt_refuse(4, 232);
  rt_away();
  int ok = os_put(x->c.in, s.p, s.n);
  rt_back();
  return ok;
}
static u32 __stdcall rt_child_feeds(void *with) { os_feed f = *(os_feed *)with; i64 all = f.n + (i64)sizeof f; os_feeds(&f); os_block_end(with, all); return 0; }
static void rt_child_feed(rt_handle *h, str s) { /* all its input, while this program goes on */
  void *in = __atomic_exchange_n(&((rt_child *)h->what)->c.in, 0, __ATOMIC_ACQ_REL), *thread = 0;
  os_feed *f = s.n ? (os_feed *)os_block(s.n + (i64)sizeof *f) : 0;
  if (f) {
    *f = (os_feed){in, (char *)(f + 1), s.n};
    rt_copy((char *)(f + 1), s.p, s.n);
    if ((thread = CreateThread(0, 1 << 16, rt_child_feeds, f, 0x10000, 0))) CloseHandle(thread);
  } else if (s.n) rt_stop("program", "out of memory");
  if (!thread) CloseHandle(in);
}
static void rt_child_end(rt_shared *h) {
  rt_child *x = (rt_child *)h;
  if (x->c.in) CloseHandle(x->c.in);
  if (x->c.job) { TerminateJobObject(x->c.job, 1); CloseHandle(x->c.job); }
  CloseHandle(x->c.out);
  CloseHandle(x->c.process);
}
#else
static void rt_child_stop(rt_handle *h) { rt_child *x = (rt_child *)h->what; __atomic_store_n(&x->stopped, 1, __ATOMIC_RELEASE); if (__atomic_load_n(&x->waited, __ATOMIC_ACQUIRE) != 2) os_kill(x->c.process); }
static void rt_child_last(rt_handle *h) { if (((rt_child *)h->what)->input) return; int in = __atomic_exchange_n(&((rt_child *)h->what)->c.in, -1, __ATOMIC_ACQ_REL); os_shut(&in); } /* it gets no more input */
static rt_list *rt_child_receive(rt_handle *h) { /* what it wrote. nothing: it writes no more */
  rt_child *x = (rt_child *)h->what;
  i64 n = -1;
  int feeds = x->input && !__atomic_exchange_n(&x->busy, 1, __ATOMIC_ACQ_REL);
  rt_need(1 << 16);
  rt_flush();
  rt_away();
  if (feeds) os_quiet(x->c.in);
  while (n < 0) {
    struct { int fd; short want, is; } f[2] = {{x->c.out, 1, 0}, {feeds && x->left ? x->c.in : -1, 4, 0}};
    int stopped = __atomic_load_n(&x->stopped, __ATOMIC_ACQUIRE);
    i64 any = os_poll(f, 2, stopped ? 0 : 200);
    if (any > 0 && f[1].is) {
      i64 k = os_some(x->c.in, x->input + (x->room - x->left), x->left, 1);
      if (k > 0) x->left -= k;
      else if (k < 0 && rt_error_code != OS_AGAIN && rt_error_code != 4) x->left = 0;
      if (!x->left) os_shut(&x->c.in);
    }
    if (any > 0 && f[0].is) { n = os_some(x->c.out, rt_top, 1 << 16, 0); if (n < 0 && rt_error_code != 4) n = 0; }
    else if (any <= 0 && stopped) n = 0; /* something that it started itself may still have the other end */
  }
  if (feeds) { os_loud(); __atomic_store_n(&x->busy, 0, __ATOMIC_RELEASE); }
  rt_back();
  return rt_list_from(rt_top, 1, n);
}
static int rt_child_send(rt_handle *h, str s) {
  rt_child *x = (rt_child *)h->what;
  int fd = x->c.in, ok = 1;
  if (fd < 0 || x->input) return rt_refuse(4, 32);
  rt_away();
  os_quiet(fd);
  while (s.n > 0 && ok) {
    i64 k = os_some(fd, (char *)s.p, s.n, 1);
    if (k > 0) s.p += k, s.n -= k;
    else if (k < 0 && rt_error_code == OS_AGAIN) { struct { int fd; short want, is; } f = {fd, 4, 0}; os_poll(&f, 1, 200); }
    else if (k < 0 && rt_error_code != 4) ok = 0;
  }
  os_loud();
  rt_back();
  return ok;
}
static void rt_child_feed(rt_handle *h, str s) { /* all its input: it goes over while its output is read */
  rt_child *x = (rt_child *)h->what;
  if (!s.n) { rt_child_last(h); return; }
  if (!(x->input = os_block(s.n))) rt_stop("program", "out of memory");
  rt_copy(x->input, s.p, s.n);
  x->left = x->room = s.n;
}
static void rt_child_end(rt_shared *h) {
  rt_child *x = (rt_child *)h;
  if (x->input) os_block_end(x->input, x->room);
  os_shut(&x->c.in), os_shut(&x->c.out);
  if (x->waited != 2) { os_kill(x->c.process); os_wait(x->c.process); os_beside_put(x->c.process, 0); }
}
#endif
#endif

/* ---------- start ---------- */
static i64 rt_whole(void) {
  i64 code = fractal_main();
#ifdef TASKS
  rt_alone_end();
#endif
  return code;
}
#if defined(__APPLE__)
static void *rt_main(void *none) { rt_exit((int)rt_whole()); return none; }
int main(int argc, char **argv) {
  rt_argc = argc;
  rt_argv = argv;
#else
void rt_start(void) {
#endif
  rt_tty[1] = os_tty(1);
  rt_tty[2] = os_tty(2);
  u64 blocks = ((u64)NTH(BLOCKS) * 8 + 0xFFFFF) & ~0xFFFFFull;
  bf_base = os_reserve(HP_REGION);
  hp_base = os_reserve(HP_REGION);
  if (!hp_base || !bf_base || !os_commit(hp_base, blocks)) rt_stop("program", "out of memory");
  AT(0)->kind = ENDED;
#ifdef TASKS
  rt_tasks_begin(blocks);
#else
  rt_base = rt_top = rt_end = os_reserve(RT_REGION);
  if (!rt_base) rt_stop("program", "out of memory");
  rt_h.top[0] = rt_h.end[0] = bf_base;
  hp_first = rt_h.top[1] = rt_h.end[1] = hp_base + blocks;
  rt_h.used_ok = HEAP;
  rt_blocks = 1;
#endif
  rt_watch();
#if defined(__APPLE__)
  void *thread; /* a thread, because its stack can be large */
  if (!os_begin_thread(&thread, rt_main, 0, 1ull << 30)) rt_stop("program", "out of memory");
  pthread_join(thread, 0);
  return 0;
#else
  rt_exit((int)rt_whole());
#endif
}
/* ---------- foreign code ---------- */
#if defined(_WIN32)
static void *rt_foreign(str file, const char *name, const char *at, const char *no_name, const char *no_file) {
  void *h = LoadLibraryW(os_wide(file)), *f = h ? GetProcAddress(h, name) : 0;
  if (!f) rt_stop(at, h ? no_name : no_file);
  return f;
}
#elif defined(__APPLE__) || defined(FOREIGN)
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
static void *rt_foreign(str file, const char *name, const char *at, const char *no_name, const char *no_file) {
  char path[1024], *p = path;
  void *h = 0, *f;
  for (int i = 0; !h && i < 3 && file.n < 1000; i++) { /* as it is written, libX.so, libX.dylib */
    p = path;
    if (i) { memcpy(p, "lib", 3); p += 3; }
    memcpy(p, file.p, (u64)file.n);
    p += file.n;
    memcpy(p, i == 1 ? ".so" : i == 2 ? ".dylib" : "", i == 1 ? 4 : i == 2 ? 7 : 1);
    h = dlopen(path, 1);
  }
  f = h ? dlsym(h, name) : 0;
  if (!f) rt_stop(at, h ? no_name : no_file);
  return f;
}
#endif
static str rt_c_text(const char *p) { /* up to the 0. null when it is not UTF-8 */
  if (!p) return (str){0};
  u64 n = 0;
  while (p[n]) n++;
  return rt_utf8(&(rt_list){.p = (char *)p, .n = (char *)n});
}
static str rt_c_wide(const unsigned short *p) {
  char *s = rt_top;
  if (!p) return (str){0};
  for (; *p; p++) {
    u32 c = *p;
    if (c >> 10 == 0x36 && p[1] >> 10 == 0x37) c = 0x10000 + ((c & 1023) << 10 | (*++p & 1023));
    else if (c >> 11 == 0x1B) { rt_top = s; return (str){0}; }
    sb_char(c);
  }
  return sb_end(s);
}

/* ---------- program ---------- */
