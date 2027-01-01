/* Fractal runtime. Pasted in front of every generated program. No libc: talks to the OS directly.
   Everything that differs between operating systems is in the first section. */
typedef signed long long i64;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef __int128 __attribute__((aligned(8))) i128; /* objects stand at multiples of 8 */
typedef unsigned __int128 u128;
typedef u64 __attribute__((may_alias)) any64; /* memory that changes its type */
typedef u32 __attribute__((may_alias)) any32;
typedef struct __attribute__((packed, may_alias)) { u64 v; } rt_8; /* numbers that stand anywhere. every system here has the lowest byte first */
typedef struct __attribute__((packed, may_alias)) { u32 v; } rt_4;
typedef struct __attribute__((packed, may_alias)) { unsigned short v; } rt_half;
typedef unsigned char rt_16 __attribute__((vector_size(16), aligned(1), may_alias));
typedef void *__attribute__((may_alias)) anyptr;
typedef struct { const char *p; i64 n; } str;
/* a number that can also be null */
typedef struct { i64 v; _Bool some; } mi;
typedef struct { u64 v; _Bool some; } mu;
typedef struct { i128 v; _Bool some; } mx;
typedef struct { double v; _Bool some; } mf;
typedef struct { _Bool v, some; } mb;
typedef struct { u32 v; _Bool some; } mc;

/* a program with tasks has TASKS defined: every task has its own text, objects and blocks, and what is LOCAL exists once for each task.
   A task runs on a stack of its own, in a cell of 512 MB of addresses. What is LOCAL stands at the end of the cell, so the stack pointer says where it is:
   nothing changes when the task goes on in another thread. Every group of LOCAL variables has a struct after it, and their names mean the fields of it.
   A name that was forgotten there cannot be linked on Windows: _tls_index is missing */
#ifdef TASKS
#define LOCAL _Thread_local
#define CELL (1ull << 29)
#define OWNS 1024 /* bytes for the LOCAL variables */
#define STACK_TOP (CELL - OWNS - 512) /* LOCAL variables from here on, and behind them the text. all of it is in the last page of the cell */
__attribute__((const, always_inline)) static inline char *rt_cell(void) {
  char *p;
#if defined(__x86_64__)
  __asm__("movq %%rsp, %0\n\tandq $-536870912, %0" : "=r"(p));
#else
  __asm__("mov %0, sp\n\tand %0, %0, #-536870912" : "=r"(p));
#endif
  return p;
}
#define MY(type) ((struct type *)(rt_cell() + STACK_TOP))
#define OWN(x) __typeof__(x) x
#else
#define LOCAL
#endif
#define RT_REGION (1ull << 32)
static LOCAL char *rt_base, *rt_top, *rt_end;
#ifdef TASKS
static LOCAL u64 rt_text_room; /* a task gets less than main: of this, of the stack and of the blocks */
struct rt_my1 { OWN(rt_base); OWN(rt_top); OWN(rt_end); OWN(rt_text_room); };
static void rt_text_at(char *cell, char *from, char *end, u64 room) { *(struct rt_my1 *)(cell + STACK_TOP) = (struct rt_my1){from, from, end, room}; } /* for a task that has not begun */
static u64 rt_text_after(char *cell) { char *end = ((struct rt_my1 *)(cell + STACK_TOP))->rt_end; return end > cell + CELL ? (u64)(end - cell - CELL) : 0; } /* bytes behind its cell */
#define rt_base MY(rt_my1)->rt_base
#define rt_top MY(rt_my1)->rt_top
#define rt_end MY(rt_my1)->rt_end
#define rt_text_room MY(rt_my1)->rt_text_room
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
OS(u32) GetCurrentDirectoryW(u32, unsigned short *);
OS(void *) AddVectoredExceptionHandler(u32, void *);
OS(int) SetThreadStackGuarantee(u32 *);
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
OS(int) AttachConsole(u32);
OS(u32) GetFileType(void *);
OS(u32) GetSystemDirectoryW(unsigned short *, u32);
OS(u32) GetFullPathNameW(const unsigned short *, u32, unsigned short *, void *);
OS(void *) CreateThread(void *, u64, void *, void *, u32, u32 *);
__attribute__((used)) int _fltused = 0;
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
static void os_stack_room(void) { u32 n = 32 << 10; SetThreadStackGuarantee(&n); } /* what stays free of a full stack, for rt_trouble. without it that is one page or two, and with AVX-512 the registers alone take most of one */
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
OS(int) SwitchToThread(void);
OS(void *) CreateEventW(void *, int, int, const unsigned short *);
OS(int) SetEvent(void *);
OS(u32) WaitForMultipleObjects(u32, void *const *, int, u32);
typedef void *os_mutex;
#define OS_MUTEX 0
typedef struct { u32 ready; void *signal; } os_bell; /* one thread sleeps until another one rings */
#define OS_BELL {0}
static void os_lock(os_mutex *m) { AcquireSRWLockExclusive(m); }
static void os_unlock(os_mutex *m) { ReleaseSRWLockExclusive(m); }
static void os_sleep(os_bell *b, os_mutex *m) { while (!b->ready) SleepConditionVariableSRW(&b->signal, m, ~0u, 0); b->ready = 0; } /* m is locked before and after */
static void os_wake(os_bell *b) { WakeConditionVariable(&b->signal); } /* after b->ready was set to 1 under m */
typedef struct { void *event, *timer; } os_alarm; /* the same with an end, as exact as the system can */
static void os_alarm_begin(os_alarm *a) {
  a->event = CreateEventW(0, 0, 0, 0);
  a->timer = CreateWaitableTimerExW(0, 0, 2, 0x1F0003); /* 2: a precise one, since Windows 10 */
  if (!a->timer) a->timer = CreateWaitableTimerExW(0, 0, 0, 0x1F0003);
}
static void os_alarm_wait(os_alarm *a, os_mutex *m, i64 ns) { /* ns < 0: until it rings */
  i64 due = -((ns + 99) / 100);
  os_unlock(m);
  if (ns < 0) WaitForSingleObject(a->event, ~0u);
  else if (ns > 0) { SetWaitableTimer(a->timer, &due, 0, 0, 0, 0); WaitForMultipleObjects(2, &a->event, 0, ~0u); }
  os_lock(m);
}
static void os_alarm_ring(os_alarm *a) { SetEvent(a->event); }
static int os_processors(void) { return (int)GetActiveProcessorCount(0xFFFF); }
static void os_yield(void) { SwitchToThread(); }
static int os_thread(void (*f)(void *), void *with) { void *h = CreateThread(0, 1 << 20, (void *)f, with, 0x10000, 0); if (h) CloseHandle(h); return h != 0; }
static char *os_spare; /* the stack of a task grows page by page. when no memory is left, this lets it grow so far that the program can say so and end */
static void os_spare_free(void) { if (os_spare) VirtualFree(os_spare, 0, 0x8000); }
static int os_cell_open(char *top, char *lowest) { return VirtualAlloc(top, 4096, 0x1000, 4) && VirtualAlloc(top - 4096, 4096, 0x1000, 0x104); } /* the last page of a stack, and the one that makes it grow */
static void os_forget(char *p, u64 n) { if (n) VirtualFree(p, n, 0x4000); } /* what is there is not needed any more */
static void os_stack_shorter(char *top, char *lowest) { /* only its last 64 KB stay, if it was much longer. it is not longer than that now */
  char **limit, *keep = top - (64 << 10);
#if defined(__x86_64__)
  __asm__("movq %%gs:0x30, %0" : "=r"(limit));
#else
  __asm__("mov %0, x18" : "=r"(limit));
#endif
  if (top - limit[2] <= 256 << 10) return;
  limit[2] = keep;
  VirtualFree(lowest, (u64)(keep - 4096 - lowest), 0x4000);
  VirtualAlloc(keep - 4096, 4096, 0x1000, 0x104);
}
static void os_stack_forget(char *top, char *lowest) { (void)lowest; os_forget(top - (320 << 10), 320 << 10); } /* after os_stack_shorter there is no more. one call for all of its addresses takes longer than everything else that a task needs */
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
#ifdef TASKS
#if defined(__x86_64__)
enum { SYS_MADVISE = 28, SYS_YIELD = 24 };
#else
enum { SYS_MADVISE = 233, SYS_YIELD = 124 };
#endif
static void os_yield(void) { os_call(SYS_YIELD, 0, 0, 0, 0, 0, 0); }
static void os_forget(char *p, u64 n) { if (n) os_call(SYS_MADVISE, (i64)p, n, 4, 0, 0, 0); }
static int os_cell_open(char *top, char *lowest) { /* its lower end cannot be written to. every such place counts as two maps, and a process gets 65,530: the later ones are made in the other way, since Linux 6.13 */
  static int count;
  (void)top;
  if (__atomic_add_fetch(&count, 1, __ATOMIC_RELAXED) > 25000 || os_call(SYS_MPROTECT, (i64)lowest, 1 << 20, 0, 0, 0, 0) < 0) os_call(SYS_MADVISE, (i64)lowest, 1 << 16, 102, 0, 0, 0);
  return 1;
}
#if !defined(FOREIGN) /* without a C library */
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
static void os_doze(os_bell *b, os_mutex *m, i64 ns) { /* m is locked before and after. ns < 0: until it rings */
  i64 t[2] = {ns / 1000000000, ns % 1000000000};
  while (!__atomic_load_n(&b->ready, __ATOMIC_ACQUIRE)) {
    os_unlock(m);
    os_call(SYS_FUTEX, (i64)&b->ready, 128, 0, ns < 0 ? 0 : (i64)t, 0, 0);
    os_lock(m);
    if (ns >= 0) break; /* who asked looks at the time again */
  }
  b->ready = 0;
}
static void os_sleep(os_bell *b, os_mutex *m) { os_doze(b, m, -1); }
static void os_wake(os_bell *b) { os_call(SYS_FUTEX, (i64)&b->ready, 129, 1, 0, 0, 0); } /* after b->ready was set to 1 under m */
i64 rt_clone_thread(u64 flags, void **stack); /* the new thread takes a function and its value from its stack */
#if defined(__x86_64__)
__asm__(".globl rt_clone_thread\nrt_clone_thread:\n xor %edx,%edx\n xor %r10d,%r10d\n xor %r8d,%r8d\n mov $56,%eax\n syscall\n test %rax,%rax\n jnz 1f\n xor %ebp,%ebp\n pop %rax\n pop %rdi\n call *%rax\n hlt\n1: ret\n");
#else
__asm__(".globl rt_clone_thread\nrt_clone_thread:\n mov x2,#0\n mov x3,#0\n mov x4,#0\n mov x8,#220\n svc 0\n cbnz x0,1f\n mov x29,#0\n ldp x1,x0,[sp],#16\n blr x1\n brk #0\n1: ret\n");
#endif
static int os_thread(void (*f)(void *), void *with) {
  char *room = os_reserve(1 << 20);
  if (!room) return 0;
  void **stack = (void **)(room + (1 << 20));
  *--stack = with;
  *--stack = (void *)f;
  return rt_clone_thread(0x50F00, stack) > 0; /* the same memory, files and process */
}
static int os_processors(void) {
  u64 set[128] = {0};
  int n = 0;
  os_call(SYS_AFFINITY, 0, sizeof set, (i64)set, 0, 0, 0);
  for (int i = 0; i < 128; i++) n += __builtin_popcountll(set[i]);
  return n;
}
#endif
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
extern int pthread_detach(void *);
extern long sysconf(int);
typedef struct { u64 kind, more[7]; } os_mutex;
typedef struct { u32 ready; os_mutex signal; } os_bell; /* one thread sleeps until another one rings */
static void os_lock(os_mutex *m) { pthread_mutex_lock(m); }
static void os_unlock(os_mutex *m) { pthread_mutex_unlock(m); }
static void os_sleep(os_bell *b, os_mutex *m) { while (!b->ready) pthread_cond_wait(&b->signal, m); b->ready = 0; } /* m is locked before and after */
static void os_wake(os_bell *b) { pthread_cond_signal(&b->signal); } /* after b->ready was set to 1 under m */
#if defined(__APPLE__)
#define OS_MUTEX {0x32AAABA7}
#define OS_BELL {0, {0x3CB0B1BB}}
extern int pthread_cond_timedwait_relative_np(void *, void *, const i64 *);
extern int sched_yield(void);
extern int mprotect(void *, unsigned long, int);
extern int madvise(void *, unsigned long, int);
static void os_yield(void) { sched_yield(); }
static void os_forget(char *p, u64 n) { if (n) madvise(p, n, 5); }
static int os_cell_open(char *top, char *lowest) { (void)top; mprotect(lowest, 1 << 20, 0); return 1; } /* its lower end cannot be written to */
static void os_doze(os_bell *b, os_mutex *m, i64 ns) { i64 t[2] = {ns / 1000000000, ns % 1000000000}; if (ns < 0) { os_sleep(b, m); return; } if (!b->ready) pthread_cond_timedwait_relative_np(&b->signal, m, t); b->ready = 0; }
static int os_processors(void) { return (int)sysconf(58); }
#else
#define OS_MUTEX {0}
#define OS_BELL {0}
extern int pthread_cond_timedwait(void *, void *, const i64 *);
static void os_doze(os_bell *b, os_mutex *m, i64 ns) { /* ns < 0: until it rings */
  i64 t[2];
  if (ns < 0) { os_sleep(b, m); return; }
  os_call(SYS_CLOCK, 0, (i64)t, 0, 0, 0, 0);
  t[0] += (t[1] + ns) / 1000000000;
  t[1] = (t[1] + ns) % 1000000000;
  if (!b->ready) pthread_cond_timedwait(&b->signal, m, t);
  b->ready = 0;
}
static int os_processors(void) { return (int)sysconf(84); }
#endif
static int os_thread(void (*f)(void *), void *with) { void *thread; if (!os_begin_thread(&thread, (void *(*)(void *))f, with, 1 << 20)) return 0; pthread_detach(thread); return 1; }
#endif
#endif
#ifdef TASKS
#if !defined(_WIN32)
typedef os_bell os_alarm;
#define os_alarm_begin(a) (*(a) = (os_alarm)OS_BELL) /* on a Mac it is not all zeros */
#define os_alarm_wait os_doze
static void os_alarm_ring(os_alarm *a) { a->ready = 1; os_wake(a); }
#endif
/* the thread goes on with another stack. what it leaves is kept there, and *from says where: from then on another thread may go on with it */
void rt_switch(void **from, void *to) __asm__("rt_switch");
void rt_first(void) __asm__("rt_first");
#if defined(__x86_64__)
#if defined(_WIN32) /* the system wants to know where the stack is: the entries 8, 0x10 and 0x1478 of the thread */
__asm__(".text\n.p2align 4\n.globl rt_switch\nrt_switch:\n push %rbx\n push %rbp\n push %rdi\n push %rsi\n push %r12\n push %r13\n push %r14\n push %r15\n sub $168,%rsp\n"
  " movaps %xmm6,(%rsp)\n movaps %xmm7,16(%rsp)\n movaps %xmm8,32(%rsp)\n movaps %xmm9,48(%rsp)\n movaps %xmm10,64(%rsp)\n movaps %xmm11,80(%rsp)\n movaps %xmm12,96(%rsp)\n movaps %xmm13,112(%rsp)\n movaps %xmm14,128(%rsp)\n movaps %xmm15,144(%rsp)\n"
  " pushq %gs:0x10\n pushq %gs:0x1478\n pushq %gs:8\n mov %rsp,(%rcx)\n mov %rdx,%rsp\n popq %gs:8\n popq %gs:0x1478\n popq %gs:0x10\n"
  " movaps (%rsp),%xmm6\n movaps 16(%rsp),%xmm7\n movaps 32(%rsp),%xmm8\n movaps 48(%rsp),%xmm9\n movaps 64(%rsp),%xmm10\n movaps 80(%rsp),%xmm11\n movaps 96(%rsp),%xmm12\n movaps 112(%rsp),%xmm13\n movaps 128(%rsp),%xmm14\n movaps 144(%rsp),%xmm15\n"
  " add $168,%rsp\n pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rsi\n pop %rdi\n pop %rbp\n pop %rbx\n ret\n"
  "rt_first:\n sub $32,%rsp\n call *%rbx\n int3\n");
#define FRAME 33 /* words */
static void *os_first(char *top, char *lowest, void (*f)(void)) { u64 *p = (u64 *)top; p[-1] = (u64)rt_first; p[-2] = (u64)f; p[-3] = 0; p -= FRAME; p[0] = (u64)top; p[1] = (u64)lowest; p[2] = (u64)top & ~4095ull; return p; }
#else
__asm__(".text\n.p2align 4\n.globl rt_switch\nrt_switch:\n push %rbx\n push %rbp\n push %r12\n push %r13\n push %r14\n push %r15\n mov %rsp,(%rdi)\n mov %rsi,%rsp\n pop %r15\n pop %r14\n pop %r13\n pop %r12\n pop %rbp\n pop %rbx\n ret\n"
  "rt_first:\n call *%rbx\n hlt\n");
static void *os_first(char *top, char *lowest, void (*f)(void)) { u64 *p = (u64 *)top; (void)lowest; p[-1] = (u64)rt_first; p[-2] = (u64)f; p[-3] = 0; return p - 7; }
#endif
#else
#if defined(_WIN32)
#define KEEP_LIMITS " ldr x9,[x18,#8]\n ldr x10,[x18,#16]\n mov x12,#0x1478\n ldr x11,[x18,x12]\n stp x9,x10,[sp,#160]\n str x11,[sp,#176]\n"
#define TAKE_LIMITS " ldp x9,x10,[sp,#160]\n ldr x11,[sp,#176]\n mov x12,#0x1478\n str x9,[x18,#8]\n str x10,[x18,#16]\n str x11,[x18,x12]\n"
#else
#define KEEP_LIMITS
#define TAKE_LIMITS
#endif
__asm__(".text\n.p2align 4\n.globl rt_switch\nrt_switch:\n sub sp,sp,#192\n stp x19,x20,[sp]\n stp x21,x22,[sp,#16]\n stp x23,x24,[sp,#32]\n stp x25,x26,[sp,#48]\n stp x27,x28,[sp,#64]\n stp x29,x30,[sp,#80]\n"
  " stp d8,d9,[sp,#96]\n stp d10,d11,[sp,#112]\n stp d12,d13,[sp,#128]\n stp d14,d15,[sp,#144]\n" KEEP_LIMITS " mov x9,sp\n stlr x9,[x0]\n mov sp,x1\n" TAKE_LIMITS
  " ldp x19,x20,[sp]\n ldp x21,x22,[sp,#16]\n ldp x23,x24,[sp,#32]\n ldp x25,x26,[sp,#48]\n ldp x27,x28,[sp,#64]\n ldp x29,x30,[sp,#80]\n ldp d8,d9,[sp,#96]\n ldp d10,d11,[sp,#112]\n ldp d12,d13,[sp,#128]\n ldp d14,d15,[sp,#144]\n add sp,sp,#192\n ret\n"
  "rt_first:\n blr x19\n brk #0\n");
static void *os_first(char *top, char *lowest, void (*f)(void)) { u64 *p = (u64 *)(top - 192); p[0] = (u64)f; p[10] = 0; p[11] = (u64)rt_first; p[20] = (u64)top; p[21] = (u64)top & ~4095ull; p[22] = (u64)lowest; return p; }
#endif
__attribute__((noreturn)) static inline void os_restart(char *top, void (*f)(void)) { /* everything that is on this stack is forgotten */
#if defined(__x86_64__)
  __asm__ volatile("movq %0, %%rsp\n\tsubq $32, %%rsp\n\tcall *%1\n\tint3" : : "r"(top), "r"(f) : "memory");
#else
  __asm__ volatile("mov sp, %0\n\tblr %1\n\tbrk #0" : : "r"(top), "r"(f) : "memory");
#endif
  __builtin_unreachable();
}
#if !defined(_WIN32)
static void os_stack_shorter(char *top, char *lowest) { /* the system does not say how long it was: what is written 256 KB from here does */
  u64 *p = (u64 *)(top - (256 << 10)), any = 0;
  for (int i = 0; i < 2048; i += 16) any |= p[i];
  if (!any) return;
  os_forget(lowest + (1 << 20), (u64)(top - (64 << 10) - lowest - (1 << 20)));
  for (int i = 0; i < 2048; i += 16) p[i] = 0;
}
static void os_stack_forget(char *top, char *lowest) { os_forget(lowest + (1 << 20), (u64)(top - lowest - (1 << 20))); }
#endif
static inline void os_relax(void) {
#if defined(__x86_64__)
  __asm__ volatile("pause");
#else
  __asm__ volatile("isb");
#endif
}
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
/* d may lie before s in the same memory: everything is read before something else is written there */
__attribute__((noinline)) static void rt_copy_(char *d, const char *s, i64 n) {
#define PART(T, x) (((T *)(x))->v)
  if (n < 16) {
    if (n >= 8) { __typeof__(PART(rt_8, s)) a = PART(rt_8, s), b = PART(rt_8, s + n - 8); PART(rt_8, d) = a; PART(rt_8, d + n - 8) = b; }
    else if (n >= 4) { __typeof__(PART(rt_4, s)) a = PART(rt_4, s), b = PART(rt_4, s + n - 4); PART(rt_4, d) = a; PART(rt_4, d + n - 4) = b; }
    else if (n > 0) { char a = s[0], b = s[n >> 1], c = s[n - 1]; d[0] = a; d[n >> 1] = b; d[n - 1] = c; }
    return;
  }
  rt_16 last = *(const rt_16 *)(s + n - 16);
  if (n > 32) {
    rt_16 more = *(const rt_16 *)(s + n - 32);
    i64 i = 0;
    do { rt_16 a = *(const rt_16 *)(s + i), b = *(const rt_16 *)(s + i + 16); *(rt_16 *)(d + i) = a; *(rt_16 *)(d + i + 16) = b; } while ((i += 32) < n - 32);
    *(rt_16 *)(d + n - 32) = more;
  } else { rt_16 a = *(const rt_16 *)s; *(rt_16 *)d = a; }
  *(rt_16 *)(d + n - 16) = last;
#undef PART
}
/* p, when more is read there than the text has: the page can be read, but C knows no such thing. where clang sees that p is a short constant like ".exe", it
   takes it that this never runs, and leaves out what leads there. so it does not get to see that. the "m" says that the bytes are read: without it, what was
   just written to a short array would be left out */
#define BEHIND(p) ({ const char *p_ = (p); __asm__("" : "+r"(p_) : "m"(*p_)); p_; })
static inline void rt_copy(char *d, const char *s, i64 n) { if (__builtin_constant_p(n)) for (i64 i = 0; i < n; i++) d[i] = s[i]; else rt_copy_(d, s, n); }

static char rt_out[1 << 16] __attribute__((aligned(16))); /* else the linker of an arm64 Mac chooses 32 KB, and warns that this is too much */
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
/* a line is written at once, so that whoever reads it has it when the program runs on or is ended from outside. only when there are very many, they
   are collected: of what is printed in about a hundredth of a second, the first 32 lines are written one by one */
static u64 rt_moment;
static int rt_lines;
static int rt_few_lines(void) {
  u64 now;
#if defined(__x86_64__)
  now = __builtin_ia32_rdtsc() >> 25;
#else
  u64 rate;
  __asm__("mrs %0, cntvct_el0" : "=r"(now));
  __asm__("mrs %0, cntfrq_el0" : "=r"(rate));
  now = now * 64 / rate;
#endif
  if (now != rt_moment) { rt_moment = now; rt_lines = 0; }
  return rt_lines++ < 32;
}
static void rt_flush(void) { OUTPUT_BEGIN; rt_flush_(); OUTPUT_END; }
#if defined(WATCHED) || defined(TAKEN)
static u64 rt_taken; /* from the system, for what the program makes */
#endif
__attribute__((noreturn)) static void rt_exit(int code) {
  rt_flush();
#ifdef TAKEN
  char t[] = "taken: 0000 MB\n"; /* for tests */
  u64 n = rt_taken >> 20;
  for (int i = 10; i > 6; i--, n /= 10) t[i] = (char)('0' + n % 10);
  os_write(2, t, sizeof t - 1);
#endif
  for (;;) os_exit(code);
}
static i64 rt_cstr(const char *s) { i64 n = 0; while (s[n]) n++; return n; }
__attribute__((noreturn, cold, noinline)) static void rt_stop_(const char *where, const char *why, i64 n) {
  OUTPUT_BEGIN; /* for good: the first one that stops is the one that says why */
#if defined(TASKS) && defined(_WIN32)
  os_spare_free();
#endif
  rt_flush_();
  i64 w = 0;
  while (where[w] && where[w] != '\t') w++; /* file.fractal:12, and after a tab what it was */
  os_write(2, where, w);
  os_write(2, ": stopped: ", 11);
  os_write(2, why, n);
  if (where[w]) { os_write(2, ": ", 2); os_write(2, where + w + 1, rt_cstr(where + w + 1)); }
  os_write(2, "\n", 1);
  for (;;) os_exit(101);
}
__attribute__((noreturn, cold, noinline)) static void rt_stop(const char *where, const char *why) { rt_stop_(where, why, rt_cstr(why)); }
__attribute__((noreturn, cold, noinline)) static void rt_stop_at(const char *where, const char *why, i64 i, const char *of, i64 n) { /* index out of range: 3 in a list of 3 */
  char all[160];
  i64 k = 0;
  for (int part = 0; part < 4; part++) {
    if (part % 2 == 0) { for (const char *t = part ? of : why; *t; t++) all[k++] = *t; continue; }
    char digits[20];
    int d = 0;
    i64 v = part == 1 ? i : n;
    u64 u = v < 0 ? 0 - (u64)v : (u64)v;
    do digits[d++] = (char)('0' + u % 10); while (u /= 10);
    if (v < 0) all[k++] = '-';
    while (d) all[k++] = digits[--d];
  }
  rt_stop_(where, all, k);
}
#if defined(WATCHED) || defined(TAKEN)
static int os_more(char *p, u64 n) { /* a debug build: a loop that keeps everything shall not take the memory of the whole computer */
  if (__atomic_add_fetch(&rt_taken, n, 0) > 4ull << 30) rt_stop("program", "more than 4 GB of memory: something keeps what it does not need any more. take it out of its list or map, or destroy(x); it. (a --release build has no such limit)");
  return os_commit(p, n);
}
#else
#define os_more os_commit
#endif
static void rt_need(i64 n) {
  if (rt_end - rt_top >= n) return;
#ifdef TASKS
  u64 has = (u64)(rt_end - rt_base), more = ((u64)n > has ? (u64)n : has) + 4095 & ~4095ull; /* most tasks need little */
  if (more > 1 << 20) more = (u64)n > 1 << 20 ? (u64)n + 4095 & ~4095ull : 1 << 20;
#else
  u64 more = ((u64)n + 0xFFFFF) & ~0xFFFFFull;
#endif
  if ((u64)(rt_end - rt_base) + more > rt_text_room || !os_more(rt_end, more)) rt_stop("program", "out of memory");
  rt_end += more;
}
/* a string leaving its scope moves down to the start of that scope */
static inline str rt_keep(char *mark, str s) {
  if (s.p >= mark && s.p < rt_end) {
    rt_copy(mark, s.p, s.n);
    s.p = mark;
    rt_top = mark + s.n;
  } else rt_top = s.p < mark && s.p >= rt_base && s.p + s.n > mark ? (char *)s.p + s.n : mark; /* a text from outside may have grown past mark where it stands */
  return s;
}

/* ---------- objects ---------- */
/* The compiler decides where an object ends: it stands in a block of the running code, or in another object that is the only one to refer to it, and ends
   with that, whole trees at once. Nothing is counted and nothing is collected.

   What an object refers to never ends before it. depth is the number of the block at the root of its tree: a block inside another one has a higher
   number and ends earlier. So one comparison when a reference is stored is enough: what would end too early moves to the block of what now refers to it,
   see rt_lift. A reference is just a number that needs no check.

   In a program with destroy a reference also says how often its place had been given back: when that is not the same any more, it reads as null.
   What was destroyed stays as an empty shell until no variable can hold it. */
#define HP_REGION (1ull << 35)
#define BLOCKS (1u << 20)
typedef struct {
  u32 parent, child;
  union { u32 next, loop; };
  u32 prev;
  union { u32 depth, birth; };
#if defined(ENDS) || defined(BORN)
  u32 gen, born;
#endif
  u32 cls : 8, kind : 3, known : 1, type : 20; /* the last one: it stands right before a text, see IN_STRIP */
} rt_obj;
/* parent, child, next, prev: numbers of objects, in units of 8 bytes. 0: none
   prev of a block: the innermost block that holds the rounds of a loop. loop of such a block: how many loops had begun, else 0
   birth of a text, born of an object: how many loops had begun
   known: an object may refer to it that nobody asked, so it belongs to no other one. type: which struct it is, where that can be one of several. of a list: the size of its elements together, see hp_class */
enum { LIST = 1, BLOCK = 2, ENDED = 3, TEXT = 4, IN_STRIP = 5, MAP = 6 }; /* kind */
#ifndef CASES /* State.Idle of an enum with cases that hold values: the program has one of each. they stand before the first block, and belong to nobody */
#define CASES 0
static const int rt_tags[1];
#endif
#define FIRST_BLOCK (1 + 2 * CASES)
#define CASE(i) AT(NTH(1 + 2 * (i)))
#ifndef AGES /* the tests try smaller limits */
#define AGES 0xFFFFFFFFu /* the last number for a loop */
#endif
typedef unsigned _BitInt(32) rt_len; /* a type that no element has: writing an element cannot change the length of its list, and clang knows that */
typedef struct { rt_obj h; char *p; rt_len n, cap; } rt_list; /* h.type: the size of what p is, see hp_class */
typedef struct {
  char *top[2], *end[2]; /* 0: the elements of lists, 1: objects */
#ifdef TASKS
  void *(*free)[160]; /* of 2: they stand before the blocks of the task */
#else
  void *free[2][160];
#endif
  u32 age; /* how many loops have begun */
  u32 kept; /* the patterns that were read, see rt_kept_map */
#ifdef TASKS
  u32 pieces, now, handles; /* its memory, the piece that new objects come from, its Tasks and Channels */
  int step[2]; /* the size of the next piece */
#ifdef SHARES
  u32 live; struct rt_task *unfinished; /* the coroutines that share it and have not ended */
  struct rt_context *head; /* the one that they belong to */
  /* what lost its place, see rt_way_shared */
  u32 limbo, count; /* the first of two blocks for it, by number. how many objects came into the one that is filled now */
  u32 counted, old, seen; /* what the others can have, as it was at this age */
  u32 owed; /* so many have to end a round before the other block does */
  unsigned char turn, waits, busy; /* the block that is filled. the other one waits. it ends just now */
#endif
#else
  char *rest, *rest_end; /* 0, or top and end of the elements that hp_more goes back to */
#endif
} rt_heap;
static char *rt_region[2]; /* object 0 is an ended one: null */
#define bf_base rt_region[0]
#define hp_base rt_region[1]
static LOCAL rt_heap rt_h;
#define hp_free rt_h.free
#define rt_age rt_h.age
static LOCAL u32 rt_blocks; /* the next block */
static LOCAL rt_obj *rt_forever; /* the block of the whole program, or of the task */
static LOCAL rt_obj *rt_to; /* where a function of the library puts what it is about to make */
#ifdef TASKS
static LOCAL u32 rt_blocks_from, rt_blocks_end;
struct rt_my2 { struct rt_my1 before; OWN(rt_h); OWN(rt_blocks); OWN(rt_forever); OWN(rt_to); OWN(rt_blocks_from); OWN(rt_blocks_end); };
#ifdef SHARES
static void rt_blocks_of(char *cell, u32 *from, u32 *to) { struct rt_my2 *m = (struct rt_my2 *)(cell + STACK_TOP); *from = m->rt_blocks_from; *to = m->rt_blocks; }
#endif
#define rt_h MY(rt_my2)->rt_h
#define rt_blocks MY(rt_my2)->rt_blocks
#define rt_forever MY(rt_my2)->rt_forever
#define rt_to MY(rt_my2)->rt_to
#define rt_blocks_from MY(rt_my2)->rt_blocks_from
#define rt_blocks_end MY(rt_my2)->rt_blocks_end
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
#ifdef ENDS
typedef u64 ref; /* what a field or an element holds */
#define REF(o) ((u64)(o)->gen << 32 | NO(o))
#elif defined(WORDS)
typedef u64 ref;
#define REF(o) ((u64)(o))
#else
typedef u32 ref;
#define REF(o) NO(o)
#endif
/* Value.Int(3) of an enum Value{Int(int n),...,List(Value[] all)}: small values need no object. they stand in the reference itself:
   the lowest bit is 1, then comes the case, then the number. b: how many bits stand before the number. a number that is too large gets an object.
   a number that could be null has one more bit before it: 1 is null */
#ifdef WORDS
#define IS_WORD(v) ((u64)(v) & 1)
#else
#define IS_WORD(v) 0
#endif
#define NO_OBJECT(v) (!(v) || IS_WORD(v))
#define RT_OWN(f, h, v) ({ void *v_ = (v); NO_OBJECT(v_) ? (ref)(u64)v_ : f(h, v_); }) /* only an object has to be copied */
#define WORD(n, k, b) ((void *)((u64)(n) << (b) | (u64)(k) << 1 | 1))
#define WORD_CASE(v, b) ((i64)((u64)(v) >> 1 & ((1ull << ((b) - 1)) - 1)))
#define WORD_INT(v, b) ((i64)(u64)(v) >> (b))
#define WORD_UINT(v, b) ((u64)(v) >> (b))
#define WORD_FITS(n, b) ((i64)((u64)(n) << (b)) >> (b) == (i64)(n))
#define WORD_UFITS(n, b) (!((u64)(n) >> (64 - (b))))

/* sizes: steps of 8 bytes up to 1024, then powers of two */
static inline int hp_class(u64 n) { return n <= 1024 ? (int)((n + 7) / 8) - 1 : 64 - __builtin_clzll(n - 1) - 11 + 128; }
#define RT_LARGE 133 /* the class of 64 KB */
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
/* a small spinning lock, for a few steps that never wait */
typedef u32 rt_spin;
__attribute__((noinline, cold)) static void rt_spin_wait(rt_spin *l) {
  for (int i = 0; __atomic_load_n(l, __ATOMIC_RELAXED) || __atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE); i++) if (i & 63) os_relax(); else if (i) os_yield(); /* the one that has it may have lost its processor */
}
static inline void rt_hold_on(rt_spin *l) { if (RARE(__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE))) rt_spin_wait(l); }
static inline void rt_let_go(rt_spin *l) { __atomic_store_n(l, 0, __ATOMIC_RELEASE); }

/* where a task runs. it is used by one task after the other. it is never given back, so another thread may always look at it */
typedef struct rt_context {
  void *sp; /* where it goes on. 0: it runs */
  struct rt_task *task;
  struct rt_worker *on, *bound; /* the thread that runs it. bound: only this one may, because C functions were called */
  str fleeting;
  int waits, why, blocked, away; /* waits: 0 it runs or is about to, 1 it waits, 2 not even stop() ends it. why it goes on: 0 what it waited for came, 1 the time is over, 2 stop(). away: how many rt_away inside each other */
  const char *where, *what;
  i64 until; /* when the time is over */
  u32 clock; /* its place among those that wait for a time */
  rt_spin lock; /* for task */
  struct rt_context *next; /* the next free one */
#ifdef SHARES
  struct rt_family *family; /* those that share its objects, or 0 */
  u32 seg; /* a coroutine: the number of its segment + 1 */
  u32 last, began; /* while it waits: the age when it began to, and that of the loop around all others that it is in, or 0 */
  int owes;
#endif
  char *cell, *row, *row_end, *row_usable; /* its end is where the LOCAL variables stand. the row: its blocks */
} __attribute__((aligned(64))) rt_context;
#define CONTEXTS (1u << 17)
static rt_context *rt_contexts;
static u32 rt_ncontexts, rt_contexts_usable;
static LOCAL rt_context *rt_me;
static LOCAL u64 rt_number; /* no other task had it */
struct rt_my3 { struct rt_my2 before; OWN(rt_me); OWN(rt_number); };
static void rt_me_at(char *cell, rt_context *c) { ((struct rt_my3 *)(cell + STACK_TOP))->rt_me = c; }
#define rt_me MY(rt_my3)->rt_me
#define rt_number MY(rt_my3)->rt_number

/* every thread keeps some small pieces */
#define KEEP_SIZES 3
#define KEEP 64
typedef struct { u32 n, no[KEEP]; } rt_kept_pieces;
static rt_kept_pieces *rt_pieces_here(int obj, int size);
static u32 rt_piece_find(int obj, int size) { /* under rt_memory. 0: there is no memory */
  int k = size;
  while (k < SIZES && !rt_spare[obj][k]) k++;
  if (k < SIZES) {
    u32 no = rt_spare[obj][k];
    rt_spare[obj][k] = rt_pieces[obj][no - 1].next;
    while (k > size) { u32 half = no + (1u << --k); rt_pieces[obj][half - 1] = (rt_piece){rt_spare[obj][k]}; rt_spare[obj][k] = half; }
    return no;
  }
  u64 n = PIECE << size;
  if ((u64)(rt_usable[obj] - rt_unused[obj]) < n) {
    u64 more = (n + 0xFFFFF) & ~0xFFFFFull, i = (u64)(rt_usable[obj] - rt_region[obj]) / PIECE;
    if ((u64)(rt_until[obj] - rt_usable[obj]) < more || !os_more(rt_usable[obj], more) || !os_commit((char *)&rt_pieces[obj][i], more / PIECE * sizeof(rt_piece))) return 0;
    rt_usable[obj] += more;
  }
  rt_unused[obj] += n;
  return (u32)((u64)(rt_unused[obj] - n - rt_region[obj]) / PIECE) + 1;
}
static u32 rt_piece_take(int obj, int size) {
  rt_kept_pieces *k = size < KEEP_SIZES ? rt_pieces_here(obj, size) : 0;
  u32 no;
  if (k && k->n) no = k->no[--k->n];
  else {
    os_lock(&rt_memory);
    no = rt_piece_find(obj, size);
    if (k) while (no && k->n < KEEP / 2 && (k->no[k->n] = rt_piece_find(obj, size))) k->n++;
    os_unlock(&rt_memory);
    if (!no) rt_stop("program", "out of memory");
  }
  rt_pieces[obj][no - 1] = (rt_piece){0, 0, (unsigned char)size, (unsigned char)obj};
  return no;
}
static void rt_pieces_end(u32 no) { /* a whole row. the number of a piece of objects has 1 added at the top */
  int locked = 0;
  while (no) {
    int obj = (int)(no >> 31);
    u32 i = no & 0x7FFFFFFF;
    rt_piece *p = &rt_pieces[obj][i - 1];
    rt_kept_pieces *k = p->size < KEEP_SIZES ? rt_pieces_here(obj, p->size) : 0;
    no = p->next;
    if (k && k->n < KEEP) { k->no[k->n++] = i; continue; }
    if (!locked) os_lock(&rt_memory);
    locked = 1;
    p->next = rt_spare[obj][p->size];
    rt_spare[obj][p->size] = i;
    if (k) while (k->n > KEEP / 2) { u32 j = k->no[--k->n]; rt_pieces[obj][j - 1].next = rt_spare[obj][p->size]; rt_spare[obj][p->size] = j; }
  }
  if (locked) os_unlock(&rt_memory);
}

/* every task has its own row of blocks. they stand at the end of the region of the objects, and can be used as they are needed.
   a row is as long as 170,000 calls inside each other need. when there are very many tasks, a new row gets the second half of another one that did not need it */
#define ROW (4ull << 20)
#define LISTS (2 * 160 * sizeof(void *)) /* rt_h.free, before the first block */
static int rt_row_new(rt_context *c) { /* under rt_memory */
  static u32 next, rows;
  if (rows < 4000 && (u64)(rt_until[1] - rt_usable[1]) >= 2 * ROW) {
    rows++;
    rt_until[1] -= ROW;
    c->row = rt_until[1];
    c->row_end = c->row + ROW;
    return 1;
  }
  for (u32 i = 0; i < CONTEXTS; i++) {
    rt_context *o = &rt_contexts[next];
    u64 half = (u64)(o->row_end - o->row) / 2;
    if (++next >= rt_ncontexts) next = 0;
    if (half < 64 << 10 || o->row_usable > o->row + half) continue;
    c->row = o->row + half;
    c->row_end = o->row_end;
    o->row_end = c->row;
    return 1;
  }
  return 0;
}
#ifdef SHARES
/* The blocks of a coroutine stand behind those of the one that started it, so what it makes ends earlier: rt_store can compare as always. Each one gets the
   first free segment that has a higher number. */
#define SEGMENT (256ull << 10)
#define SEGMENTS 32768u
#define LIMBOS 4096 /* the last segments are for what lost its place while others may still have it in a variable */
static u64 rt_segments[SEGMENTS / 64];
static u32 rt_segment_usable[SEGMENTS];
#define SEGMENT_AT(seg) (rt_region[1] + HP_REGION - (u64)(SEGMENTS - ((seg) - 1)) * SEGMENT)
static u32 rt_segment_take(u32 after) { /* after: a number + 1, or 0 */
  os_lock(&rt_memory);
  u32 i = after;
  while (i < SEGMENTS - LIMBOS && rt_segments[i / 64] >> i % 64 & 1) i = rt_segments[i / 64] >> i % 64 == ~0ull >> i % 64 ? (i / 64 + 1) * 64 : i + 1;
  if (i < SEGMENTS - LIMBOS) rt_segments[i / 64] |= 1ull << i % 64;
  os_unlock(&rt_memory);
  if (i >= SEGMENTS - LIMBOS) rt_stop("program", "too many coroutines at once");
  if (!rt_segment_usable[i]) { if (!os_commit(SEGMENT_AT(i + 1), 4096)) rt_stop("program", "out of memory"); rt_segment_usable[i] = 4096; }
  return i + 1;
}
static void rt_segment_end(u32 seg) {
  if (rt_segment_usable[seg - 1] > 65536) { os_forget(SEGMENT_AT(seg) + 4096, rt_segment_usable[seg - 1] - 4096); rt_segment_usable[seg - 1] = 4096; }
  os_lock(&rt_memory);
  rt_segments[(seg - 1) / 64] &= ~(1ull << (seg - 1) % 64);
  os_unlock(&rt_memory);
}
#endif
__attribute__((noinline, cold)) static void rt_blocks_more(void) {
  rt_context *c = rt_me;
#ifdef SHARES
  if (c->seg) {
    u32 has = rt_segment_usable[c->seg - 1], more = has < 0x10000 ? has : 0x10000;
    if (has + more > SEGMENT) rt_stop("program", "too many nested calls in a coroutine");
    if (!os_commit(SEGMENT_AT(c->seg) + has, more)) rt_stop("program", "out of memory");
    rt_segment_usable[c->seg - 1] = has + more;
    rt_blocks_end = (u32)((u64)(SEGMENT_AT(c->seg) + has + more - rt_region[1]) / sizeof(rt_obj));
    return;
  }
#endif
  if (c == rt_contexts) rt_stop("program", "too many nested calls");
  os_lock(&rt_memory);
  u64 has = (u64)(c->row_usable - c->row), more = has < 0x10000 ? has : 0x10000;
  if (more > (u64)(c->row_end - c->row_usable)) more = (u64)(c->row_end - c->row_usable);
  char *from = c->row_usable;
  c->row_usable += more;
  os_unlock(&rt_memory);
  if (!more) rt_stop("program", "too many nested calls");
  if (!os_commit(from, more)) rt_stop("program", "out of memory");
  rt_blocks_end = (u32)((u64)(c->row_usable - rt_region[1]) / sizeof(rt_obj));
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
/* What a function made that runs only once, as main does: nothing is given back when it ends, only when more memory would be taken. Most programs print then, and end.
   block: where it stood. another one stands there by now, but the way back up only compares that place */
typedef struct { rt_obj *block; u32 child; } rt_later;
static rt_later rt_waits[16];
static int rt_nwaits;
static void rt_end_all(rt_obj *top);
__attribute__((noinline)) static void rt_end_later(void) {
  rt_later w = rt_waits[--rt_nwaits];
  u32 child = w.block->child;
  w.block->child = w.child;
  rt_end_all(w.block);
  w.block->child = child;
}
__attribute__((noinline)) static void *hp_more(int obj, int c) {
  char **top = &rt_h.top[obj], **end = &rt_h.end[obj], *base = rt_region[obj];
  u64 n = hp_size(c);
  while (RARE(rt_nwaits) && (u64)(*end - *top) < n) {
    rt_end_later();
    void *r = hp_free[obj][c];
    if (!r) continue;
    hp_free[obj][c] = obj ? (((rt_obj *)r)->next ? (void *)AT(((rt_obj *)r)->next) : 0) : *(anyptr *)r;
    return r;
  }
  if (!obj && (u64)(*end - *top) < n) { /* a list that grew has left large places behind: small ones go there before more memory is taken */
    int k = 160;
    if (n <= 4096) for (k = RT_LARGE; k < 160 && !hp_free[0][k]; k++);
    if (k < 160) {
      if (!rt_h.rest) { rt_h.rest = *top; rt_h.rest_end = *end; }
      *top = hp_free[0][k];
      *end = *top + hp_size(k);
      hp_free[0][k] = *(anyptr *)*top;
    } else if (rt_h.rest && n <= 4096) { *top = rt_h.rest; *end = rt_h.rest_end; rt_h.rest = 0; }
    else if (rt_h.rest) { top = &rt_h.rest; end = &rt_h.rest_end; }
  }
  if ((u64)(*end - *top) < n) {
    u64 more = (n + 0xFFFFF) & ~0xFFFFFull;
    if ((u64)(*end - base) + more > HP_REGION || !os_more(*end, more)) rt_stop("program", "out of memory");
    *end += more;
  }
  void *r = *top;
  *top += n;
  return r;
}
#endif
static inline void *hp_alloc(int obj, int c) {
  void *r = hp_free[obj][c];
  if (RARE(!r)) return hp_more(obj, c);
  hp_free[obj][c] = obj ? (((rt_obj *)r)->next ? (void *)AT(((rt_obj *)r)->next) : 0) : *(anyptr *)r;
  return r;
}
#ifdef DIRTY
static void hp_dirty(void *p, u64 n) { for (u64 i = 0; i < n; i++) ((unsigned char *)p)[i] = 0xDB; }
static void hp_raw_free(void *p, int c) { hp_dirty(p, hp_size(c)); }
#else
static void hp_raw_free(void *p, int c) { *(anyptr *)p = hp_free[0][c]; hp_free[0][c] = p; }
#endif
static void *rt_raw(u64 n) { int c = hp_class(n + 16); char *p = hp_alloc(0, c); *(any64 *)p = (u64)c; return p + 16; }
static void rt_raw_end(void *p) { char *b = (char *)p - 16; hp_raw_free(b, (int)*(any64 *)b); }
static inline u64 rt_mix(u64 h) { h ^= h >> 32; h *= 0x9E3779B97F4A7C15ull; h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; return h ^ h >> 32; }

/* the tree */
static inline void rt_attach(rt_obj *to, rt_obj *o) {
  u32 no = NO(o), first = to->child;
  o->parent = NO(to);
  o->prev = 0;
  o->next = first;
  if (first) AT(first)->prev = no;
  to->child = no;
}
static inline void rt_detach(rt_obj *o) {
  if (o->prev) AT(o->prev)->next = o->next; else if (o->parent) AT(o->parent)->child = o->next;
  if (o->next) AT(o->next)->prev = o->prev;
  o->parent = o->next = o->prev = 0;
}
static inline void rt_put(rt_obj *to, rt_obj *o) { rt_detach(o); rt_attach(to, o); }
static inline void rt_head(rt_obj *o, rt_obj h) { /* what a new object says about itself */
#if defined(ENDS) || defined(BORN)
  h.gen = o->gen;
  h.born = rt_age;
#endif
  *o = h;
}
__attribute__((returns_nonnull)) static inline void *rt_new(rt_obj *to, u64 size, u32 type) {
  int c = hp_class(size);
  rt_obj *o = hp_alloc(1, c);
  any64 *w = (any64 *)(o + 1);
  for (u64 i = 0; i < (size - sizeof(rt_obj) + 7) / 8; i++) w[i] = 0;
  rt_head(o, (rt_obj){.depth = to->depth, .cls = (u32)c, .type = type});
  rt_attach(to, o);
  return o;
}
__attribute__((noinline, cold)) static void *rt_large_word(rt_obj *to, u64 n, i64 k, u64 size, _Bool maybe) { /* it does not fit: the case and the number stand in an object, as those of the other cases do */
  rt_obj *o = rt_new(to, size, 0);
  any64 *w = (any64 *)(o + 1);
  w[0] = (u64)k;
  w[1] = n;
  if (maybe) w[2] = 1; /* not null */
  return o;
}
/* a float: 11 - b of the 11 bits of the exponent are enough for what is not very large or very small. the sign goes to the end. 0.0 stands where the smallest one would */
#define WORD_FLOAT_FROM(b) ((u64)(1024 - (1 << (10 - (b)))) << 53)
static inline void *rt_word_float(rt_obj *to, double x, i64 k, int b, u64 size, _Bool maybe) {
  union { double x; u64 u; } v = {x};
  u64 r = (v.u << 1 | v.u >> 63) - WORD_FLOAT_FROM(b);
  if (!v.u) r = 0; else if (RARE(r >> (64 - b) || !r)) return rt_large_word(to, v.u, k, size, maybe);
  return WORD(r, k, b);
}
static inline double rt_float_word(const void *w, int b) {
  u64 r = (u64)w >> b;
  union { u64 u; double x; } v = {r ? r + WORD_FLOAT_FROM(b) : 0};
  v.u = v.u >> 1 | v.u << 63;
  return v.x;
}
static inline float rt_float32_word(const void *w, int b) { union { u32 u; float x; } v = {(u32)((u64)w >> b)}; return v.x; }
static inline u32 rt_float_bits(float x) { union { float x; u32 u; } v = {x}; return v.u; }
/* the next object of a tree, the object first, then what is in it */
static rt_obj *rt_step(rt_obj *o, rt_obj *top) {
  if (o->child) return AT(o->child);
  for (;;) {
    if (o == top) return 0;
    if (o->next) return AT(o->next);
    o = AT(o->parent);
  }
}
#define EACH(x, top) for (rt_obj *x = top; x; x = rt_step(x, top))

/* what a field or an element of h refers to */
static inline ref rt_ref(const void *v) { return v ? REF((rt_obj *)v) : 0; } /* that it lives long enough is known */
typedef void rt_lifter(void *); /* calls rt_rises for everything that an object refers to */
static void rt_lift(rt_obj *to, void *v, rt_lifter *f);
static inline rt_obj *rt_home(const void *h) { u32 d = ((const rt_obj *)h)->depth; return d ? AT(d) : rt_forever; } /* the block that it ends with */
#ifdef SHARES
#define LIMBO 0xFFFFFFFFu /* `loop` of such a block */
#define IN_LIMBO(o) ((o)->depth >= (u32)((HP_REGION - (u64)LIMBOS * SEGMENT) / 8))
__attribute__((noinline)) static void rt_from_limbo(rt_obj *h) { rt_put(rt_forever, h); h->depth = 0; } /* something is put into it: that has to last as long, so now it lasts like all else */
#endif
static inline ref rt_store(const void *h, void *v, rt_lifter *f) {
  rt_obj *o = v;
  if (NO_OBJECT(o)) return (ref)(u64)o;
#ifdef SHARES
  if (RARE(IN_LIMBO((const rt_obj *)h))) rt_from_limbo((rt_obj *)h);
#endif
  if (RARE(o->depth > ((const rt_obj *)h)->depth)) rt_lift(rt_home(h), v, f);
  return REF((rt_obj *)o);
}

/* ending */
#ifdef TASKS
#define HANDLE 0xFFFFF /* the type of a job and a Channel */
static void rt_handle_ends(rt_obj *o);
#define HANDLE_ENDS(o) if (RARE(o->type == HANDLE)) rt_handle_ends(o);
#ifdef SHARES
static void rt_jobs_end(rt_obj *top); /* what a coroutine works with stands in its job, or lives as long: so the job waits for it before anything ends */
#define JOBS_END(top) if (RARE(rt_h.live)) rt_jobs_end(top);
#else
#define JOBS_END(top)
#endif
#else
#define HANDLE_ENDS(o)
#define JOBS_END(top)
#endif
static inline void rt_give_back(rt_obj *o) { /* its place */
  void **list = &hp_free[1][o->cls];
  o->kind = ENDED;
  o->parent = o->child = 0;
#ifdef DIRTY
  hp_dirty(o + 1, hp_size(o->cls) - sizeof *o);
  if (list) return;
#endif
  o->next = *list ? NO(*list) : 0;
  *list = o;
}
__attribute__((noinline)) static void rt_end_all(rt_obj *top) { /* every child, without recursion: down to the first leaf, then on to its neighbor or back up */
  JOBS_END(top)
  if (!top->child) return;
  rt_obj *o = AT(top->child);
  top->child = 0;
  for (;;) {
    if (o->child) { rt_obj *c = AT(o->child); o->child = 0; o = c; continue; }
    u32 next = o->next, parent = o->parent;
    if (o->kind == LIST && ((rt_list *)o)->p) hp_raw_free(((rt_list *)o)->p, ((rt_list *)o)->h.type);
    HANDLE_ENDS(o)
    rt_give_back(o);
    if (next) o = AT(next);
    else if ((o = AT(parent)) == top) return;
  }
}
static void rt_gone(void *v) { /* this one, before its owner ends: nothing refers to it any more */
  rt_obj *o = v;
  if (IS_WORD(o)) return;
  JOBS_END(o)
  rt_detach(o);
  if (o->child) rt_end_all(o);
  if (o->kind == LIST && ((rt_list *)o)->p) hp_raw_free(((rt_list *)o)->p, ((rt_list *)o)->h.type);
  HANDLE_ENDS(o)
  rt_give_back(o);
}
/* the last number for a loop was given out: count again from the loops that run now. every text counts as old as the round it lives in */
__attribute__((noinline)) static void rt_count_again(void) {
  u32 age = 0;
#ifdef SHARES
  if (rt_me->family) { /* the loops of all that share these objects. what is there counts as older than all of them */
    for (u32 i = 0; i < __atomic_load_n(&rt_ncontexts, __ATOMIC_ACQUIRE); i++) if (rt_contexts[i].family == rt_me->family) {
      u32 b, end;
      rt_blocks_of(rt_contexts[i].cell, &b, &end);
      for (; b < end; b++) {
        rt_obj *top = AT(NTH(b));
        if (top->loop) top->loop = ++age;
        EACH(x, top) if (x != top) {
          if (x->kind == TEXT) x->birth = 0;
#if defined(ENDS) || defined(BORN)
          x->born = 0;
#endif
        }
      }
    }
    for (u32 i = 0; i < __atomic_load_n(&rt_ncontexts, __ATOMIC_ACQUIRE); i++) if (rt_contexts[i].family == rt_me->family) { rt_contexts[i].last = age; rt_contexts[i].began = 0; } /* that is too much, and it changes when they go on */
    rt_h.counted = 0;
    rt_age = age;
    return;
  }
#endif
  for (u32 b = rt_blocks_from + 1; b < rt_blocks; b++) {
    rt_obj *top = AT(NTH(b));
    if (top->loop) top->loop = ++age;
    EACH(x, top) if (x != top) {
      if (x->kind == TEXT) x->birth = age;
#if defined(ENDS) || defined(BORN)
      x->born = age;
#endif
    }
  }
  rt_age = age;
}
static inline rt_obj *rt_block(void) {
#ifdef TASKS
  if (RARE(rt_blocks == rt_blocks_end)) rt_blocks_more();
#else
  if (RARE(rt_blocks == rt_blocks_end)) rt_stop("program", "too many nested calls");
#endif
  rt_obj *b = AT(NTH(rt_blocks));
  *b = (rt_obj){.prev = AT(NTH(rt_blocks - 1))->prev, .kind = BLOCK, .depth = NTH(rt_blocks)};
  rt_blocks++;
  return b;
}
#ifdef SHARES
static void rt_passes(void);
#define PASSES(b) if (RARE(rt_h.live | rt_h.owed | rt_h.count) && (b)->loop && !((b) - 1)->prev) rt_passes(); /* a round of the loop around all others is over */
#else
#define PASSES(b)
#endif
static inline void rt_block_end(rt_obj *b) { PASSES(b) if (b->child) rt_end_all(b); rt_blocks--; }
#if defined(TASKS) || defined(DIRTY) /* a job ends with its owner, not later */
#define rt_block_ends rt_block_end
#else
static void rt_block_ends(rt_obj *b) { /* of a function that runs only once */
  if (b->child && rt_nwaits < 16) rt_waits[rt_nwaits++] = (rt_later){b, b->child};
  else if (b->child) rt_end_all(b);
  rt_blocks--;
}
#endif
static inline rt_obj *rt_loop(void) { /* the block of the rounds of a loop that begins */
  if (RARE(rt_age >= AGES)) rt_count_again();
  rt_obj *b = rt_block();
  b->loop = ++rt_age;
  b->prev = NO(b);
  return b;
}
static inline void rt_next_round(rt_obj *b) { PASSES(b) if (b->child) rt_end_all(b); }

/* state=step(state); in a loop: the compiler knows that nothing but the variable refers to its value. so an old one ends with the round that replaced it.
   what such a round makes stands in its second block, but counts as living as long as what keeps the variable: it may be the value that stays */
static inline rt_obj *rt_hold(rt_obj *keep) { rt_obj *b = rt_block(); b->depth = keep->depth; return b; }
static inline void rt_renew(rt_obj *keep, rt_obj *hold, _Bool *mine, void *was, void *v) { /* mine: the loop made what the variable holds */
  rt_obj *old = was, *o = v;
  if (old == o) return;
  if (*mine && !NO_OBJECT(old) && old->parent == NO(keep) && !old->known) rt_put(hold, old);
  *mine = !NO_OBJECT(o) && o->parent == NO(hold);
  if (*mine) rt_put(keep, o);
}

static inline void rt_hand(rt_obj *to, rt_obj *hold, void *v) { /* return v; in a loop: only this one of all that it made goes to the caller */
  rt_obj *o = v;
  if (NO_OBJECT(o) || o->depth != hold->depth) return;
  while (o->parent && o->parent != NO(hold) && AT(o->parent)->kind != BLOCK) o = AT(o->parent); /* return v.inner; and what that is in goes along */
  if (o->parent == NO(hold)) rt_put(to, o);
}

static LOCAL int rt_stay_deep; /* see rt_stayer */
/* text of an object */
#ifdef TASKS
static LOCAL int rt_abroad; /* a copy for another task, or of what another one gave: everything that can be reached is copied */
struct rt_my3b { struct rt_my3 before; OWN(rt_abroad); OWN(rt_stay_deep); };
#define rt_stay_deep MY(rt_my3b)->rt_stay_deep
#define rt_abroad MY(rt_my3b)->rt_abroad
#else
#define rt_abroad 0
#endif
/* what the program itself has written needs no copy */
#define STAYS_TEXT(s) (rt_abroad ? !(s).p : !((s).p >= rt_base && (s).p < rt_end) && !IN_HEAP((s).p))
/* The texts of a list or a Map stand one behind the other in strips. Before each one stands a number with IN_STRIP and how far the head of its strip is,
   where a text of its own has the end of its head. So a word of 5 letters takes 9 bytes and no object. A strip ends with the list, or when none of its texts is needed */
typedef struct { rt_obj h; u32 used, gone, room; } rt_strip;
#define STRIP 512 /* a text that stays keeps so much at most */
#define STRIP_OF(s) ((rt_strip *)((s).p - (((const rt_4 *)((s).p - 4))->v >> 12)))
static inline void rt_copy_short(char *to, str s, u64 room) { /* room: so much may be written there */
  if (s.n <= 16 && room >= 16 && ((u64)s.p & 4095) <= 4080) *(rt_16 *)to = *(const rt_16 *)BEHIND(s.p); /* the bytes behind it can be read, and nobody looks at the copy of them */
  else rt_copy(to, s.p, s.n);
}
static __attribute__((noinline)) str rt_strip_more(rt_obj *to, str s) { /* a long one, or a new strip */
  rt_strip *t = to->child ? (rt_strip *)AT(to->child) : 0;
  u64 n = (u64)s.n + 4;
  if (!t || t->h.kind != TEXT || !t->h.type || n > t->room - t->used) {
    u64 size = t && t->h.kind == TEXT && t->h.type ? hp_size((int)t->h.cls) * 2 : 64;
    if (size > STRIP) size = STRIP;
    if (size < sizeof *t + n) size = sizeof *t + n;
    int c = hp_class(size);
    t = hp_alloc(1, c);
    rt_head(&t->h, (rt_obj){.birth = rt_age, .cls = (u32)c, .kind = TEXT, .type = 1});
    t->used = t->gone = 0;
    t->room = (u32)(hp_size(c) - sizeof *t);
    rt_attach(to, &t->h);
  }
  char *p = (char *)(t + 1) + t->used + 4;
  ((rt_4 *)(p - 4))->v = (u32)(p - (char *)t) << 12 | IN_STRIP << 8;
  rt_copy_short(p, s, t->room - t->used - 4);
  t->used += (u32)n;
  return (str){p, s.n};
}
static inline str rt_strip_text(rt_obj *to, str s) { /* most texts are short, and there is room for them */
  if (STAYS_TEXT(s)) return s;
  rt_strip *t = to->child ? (rt_strip *)AT(to->child) : 0;
  if (s.n > 16 || !t || t->h.kind != TEXT || !t->h.type || t->room - t->used < 20 || ((u64)s.p & 4095) > 4080) return rt_strip_more(to, s);
  char *p = (char *)(t + 1) + t->used + 4;
  ((rt_4 *)(p - 4))->v = (u32)(p - (char *)t) << 12 | IN_STRIP << 8;
  *(rt_16 *)p = *(const rt_16 *)BEHIND(s.p);
  t->used += (u32)s.n + 4;
  return (str){p, s.n};
}
static str rt_list_text(rt_list *to, str s) { return rt_strip_text(&to->h, s); }
static str rt_store_text(void *to, str s) {
  if (((rt_obj *)to)->kind == LIST || ((rt_obj *)to)->kind == MAP) return rt_strip_text(to, s);
  if (STAYS_TEXT(s)) return s;
  int c = hp_class(sizeof(rt_obj) + (u64)s.n + !s.n); /* 8 bytes at least: so many are written */
  rt_obj *o = hp_alloc(1, c);
  rt_head(o, (rt_obj){.birth = rt_age, .cls = (u32)c, .kind = TEXT});
  rt_attach(to, o);
  if (s.n > 8) rt_copy_short((char *)(o + 1), s, 16);
  else if (((u64)s.p & 4095) <= 4088) *(rt_8 *)(o + 1) = *(const rt_8 *)BEHIND(s.p);
  else rt_copy((char *)(o + 1), s.p, s.n);
  return (str){(char *)(o + 1), s.n};
}
#define rt_store_text(to, s) _Generic((to), rt_list *: rt_list_text, default: rt_store_text)(to, s) /* C knows most lists */
/* the block where something ends that lost its place in an object, but that a variable may still hold: the one of the running round of a loop,
   if it was made after that loop began. then no variable outside of the loop can hold it, except those the loop itself gives a value, and they are
   looked after when the round ends. if it is older, an outer loop is tried. if there is none, it stays as long as its owner */
#ifdef SHARES
static rt_obj *rt_way_shared(rt_obj *o, u32 birth, u32 home);
#endif
static rt_obj *rt_way_out(rt_obj *o, u32 birth) {
  rt_obj *p = AT(o->parent);
  u32 home = p->kind == BLOCK ? NO(p) : p->depth ? p->depth : NO(rt_forever), round = AT(NTH(rt_blocks - 1))->prev;
#ifdef SHARES
  if (RARE(rt_h.live)) return rt_way_shared(o, birth, home);
#endif
  if (AT(round)->loop > birth) { /* made before this loop began */
    u32 lo = home / NTH(1), hi = round / NTH(1); /* the round of lo is old enough or does not matter, that of hi is not */
    while (hi - lo > 1 && hi > lo) { u32 m = lo + (hi - lo) / 2; if (AT(AT(NTH(m))->prev)->loop <= birth) lo = m; else hi = m; }
    round = AT(NTH(lo))->prev;
  }
  return AT(round > home ? round : home);
}
static void rt_counts_as(rt_obj *o, u32 depth) { /* made in the block with that number */
  rt_obj *x = o;
  if (x->depth != depth) for (;;) {
    if (x->kind != TEXT) { x->depth = depth; if (x->child) { x = AT(x->child); continue; } }
    while (x != o && !x->next) x = AT(x->parent);
    if (x == o) break;
    x = AT(x->next);
  }
}
static void rt_way(rt_obj *o, u32 birth) { /* it goes there, and counts as made there: whoever keeps it for longer moves it once more */
  rt_obj *to = rt_way_out(o, birth);
  rt_counts_as(o, to->depth);
  rt_put(to, o);
}
static void rt_drop_text(str s) { /* another one took its place */
  if (!IN_HEAP(s.p)) return;
  rt_obj *o = (rt_obj *)s.p - 1;
  if ((((const rt_4 *)(s.p - 4))->v >> 8 & 7) == IN_STRIP) {
    rt_strip *t = STRIP_OF(s);
    if ((t->gone += (u32)s.n + 4) < t->used) return;
    o = &t->h;
  }
  rt_put(rt_way_out(o, o->birth), o);
}

#if defined(ENDS) || defined(BORN)
/* v ends early. what is in it and may be known elsewhere goes to the block `to`, where v would have ended. the compiler writes such a function for each type */
typedef void rt_stayer(rt_obj *to, void *v);
static inline void *rt_load(ref r);
static void rt_all_stay(rt_obj *to, void *v) {
  for (rt_obj *o = v, *x = o->child ? AT(o->child) : 0, *next; x; x = next) {
    next = x->next ? AT(x->next) : 0;
    if (x->kind != TEXT) rt_put(to, x);
  }
}
static void rt_part_stays(rt_obj *to, rt_obj *in, rt_obj *aside, ref r, rt_stayer *f) { /* an element: it ends with what it is in, but not all that it has */
  rt_obj *x = rt_load(r);
  if (NO_OBJECT(x) || x->parent != NO(in)) return;
  if (f) f(to, x);
  rt_put(aside, x);
}
static void rt_rest_stays(rt_obj *to, rt_obj *in, rt_obj *aside) { /* what is not an element any more */
  rt_all_stay(to, in);
  while (aside->child) rt_put(in, AT(aside->child));
  rt_blocks--;
}
#endif

/* destroy: only this object ends. what is in it goes when no variable can hold it any more, or stays where it is if something else may refer to it */
#ifdef ENDS
static void rt_destroy(void *v, rt_stayer *f) {
  rt_obj *top = v;
  if (!top || top->kind == ENDED || !top->parent) return;
  if (f) f(rt_home(top), top);
  for (rt_obj *x = top->child ? AT(top->child) : 0, *next; x; x = next) {
    next = x->next ? AT(x->next) : 0;
    if (x->kind != TEXT) rt_way(x, x->born);
  }
  rt_put(rt_way_out(top, top->born), top);
  if (top->kind == LIST && ((rt_list *)top)->p) { hp_raw_free(((rt_list *)top)->p, ((rt_list *)top)->h.type); ((rt_list *)top)->p = 0; ((rt_list *)top)->n = ((rt_list *)top)->cap = 0; }
  HANDLE_ENDS(top)
  top->kind = ENDED;
  top->type = 0;
  top->gen++;
}
static inline void *rt_load(ref r) { rt_obj *o = AT((u32)r); return RARE(o->gen != (u32)(r >> 32)) ? 0 : o; }
static void rt_destroy_in(ref *p, rt_stayer *f) { ref r = *p; *p = 0; rt_destroy(rt_load(r), f); } /* what a field or an element holds */
#else
#ifdef WORDS
static inline void *rt_load(ref r) { return (void *)r; }
#else
static inline void *rt_load(ref r) { return r ? AT(r) : 0; }
#endif
#endif
#if defined(ENDS) || defined(BORN)
static _Bool rt_drop(void *h, ref r, rt_stayer *f) { /* a field of h that nothing else refers to got another value. f: something in it may be known elsewhere */
  rt_obj *o = rt_load(r);
  if (NO_OBJECT(o) || o->parent != NO((rt_obj *)h)) return 0;
  if (f) f(rt_home(o), o);
  rt_way(o, o->born);
  return 1;
}
static _Bool rt_all_belong(int deep, void *h) { /* h is in a list, and so on: something else refers to it when it does not belong to that */
  rt_obj *x = h;
  int ends = deep < 0;
  for (deep = ends ? -deep : deep; deep > 0; deep--, ends = 0) {
    x = x->parent ? AT(x->parent) : 0;
    if (!x) return 0;
    if (x->kind == BLOCK) return ends;
  }
  return 1;
}
static _Bool rt_drop_deep(int deep, void *h, ref r, rt_stayer *f) { return rt_all_belong(deep, h) && rt_drop(h, r, f); }
/* c=undo.pop(); redo.push(c); nothing but variables knows it in between. it belongs to redo then, when it did to undo */
static _Bool rt_leaves_it(int deep, void *h, ref r) { rt_obj *o = rt_load(r); return !NO_OBJECT(o) && o->parent == NO((rt_obj *)h) && rt_all_belong(deep, h); }
static ref rt_take_over(char *left, void *h, void *v, rt_lifter *f) {
  rt_obj *o = v;
  ref r = rt_store(h, v, f);
  if (!*left || NO_OBJECT(o)) return r;
  *left = 0;
#ifdef SHARES
  if (rt_h.live) return r; /* a variable of another coroutine may have it for longer than h is there */
#endif
  int far = 0;
  for (rt_obj *x = h; x->parent && x->kind != BLOCK; x = AT(x->parent)) if (x == o || ++far > 32) return r; /* redo is in it, or that would take long to find out */
  rt_counts_as(o, ((rt_obj *)h)->depth);
  rt_put(h, o);
  return r;
}
/* while(c!=null){...c=undo.pop();} it lasts for the next round, and ends with the round that gives c another value, if nothing took it */
static void rt_outlive(void *v, rt_obj *to) {
  rt_obj *o = v;
  if (NO_OBJECT(o) || AT(o->parent)->kind != BLOCK || AT(o->parent) <= to) return;
#ifdef SHARES
  if (IN_LIMBO(o)) to = rt_forever; /* another coroutine may have it too */
#endif
  rt_counts_as(o, to->depth);
  rt_put(to, o);
}
static void rt_release(void *v, rt_stayer *f) {
  rt_obj *o = v;
  if (NO_OBJECT(o) || AT(o->parent)->kind != BLOCK) return;
  if (f) f(rt_home(o), o);
  rt_way(o, o->born);
}
static void rt_leave(void *v, rt_stayer *f) { rt_obj *o = v; if (!NO_OBJECT(o) && AT(o->parent)->kind == BLOCK) { if (f) f(rt_home(o), o); rt_way(o, o->born); } } /* a list that only one variable had, and that has another one now */
static void rt_moves(void *v, void *old) { /* this list took elements over from the old one, whose place it gets: those that belonged to that belong to it now */
  rt_list *l = v;
  if (l) for (i64 i = 0; i < (i64)l->n; i++) {
    rt_obj *o = rt_load(((ref *)l->p)[i]);
    if (!NO_OBJECT(o) && old && o->parent == NO((rt_obj *)old)) rt_put(&l->h, o);
  }
}
#else
#define rt_moves(v, old) /* nothing ends before its block: the old list lasts as long as what it was in */
#endif

#if defined(WORDS) && !defined(ENDS)
#define rt_get rt_load
#define AT_REF(r) ((void *)(r))
#else
#define AT_REF(r) AT((u32)(r))
static inline void *rt_get(ref r) { return r ? AT((u32)r) : 0; } /* an object of a type that no destroy of the program ends */
#endif

/* something that lasts longer refers to v now: v moves to the block `to`, with everything that can be reached from it and would end before that */
typedef struct { void *o; rt_lifter *f; } rt_rising;
static LOCAL rt_obj *rt_rise_to;
static LOCAL rt_rising *rt_risen;
static LOCAL i64 rt_nrisen, rt_rise_room;
static LOCAL _Bool rt_left; /* a function that gives what it took out of a list says whether it belonged to that */
#ifdef TASKS
struct rt_my4 { struct rt_my3b before; OWN(rt_rise_to); OWN(rt_risen); OWN(rt_nrisen); OWN(rt_rise_room); OWN(rt_left); };
#define rt_rise_to MY(rt_my4)->rt_rise_to
#define rt_risen MY(rt_my4)->rt_risen
#define rt_nrisen MY(rt_my4)->rt_nrisen
#define rt_rise_room MY(rt_my4)->rt_rise_room
#define rt_left MY(rt_my4)->rt_left
#endif
static void rt_rise(rt_obj *o, rt_lifter *f) {
  rt_obj *in = AT(o->parent);
  if (in->kind == BLOCK || in->depth > rt_rise_to->depth) rt_put(rt_rise_to, o); /* else it goes along with what it is in */
  o->depth = rt_rise_to->depth;
  if (!f) return;
  if (rt_nrisen == rt_rise_room) {
    rt_rising *more = rt_raw((u64)rt_rise_room * 4 * sizeof *more);
    for (i64 i = 0; i < rt_nrisen; i++) more[i] = rt_risen[i];
    if (rt_rise_room > 64) rt_raw_end(rt_risen);
    rt_risen = more;
    rt_rise_room *= 4;
  }
  rt_risen[rt_nrisen++] = (rt_rising){o, f};
}
static void rt_rises(ref r, rt_lifter *f) { rt_obj *o = rt_load(r); if (!NO_OBJECT(o) && o->depth > rt_rise_to->depth) rt_rise(o, f); }
__attribute__((noinline)) static void rt_lift(rt_obj *to, void *v, rt_lifter *f) {
  rt_rising few[64];
  rt_rise_to = to;
  rt_risen = few;
  rt_nrisen = 0;
  rt_rise_room = 64;
  rt_rise(v, f);
  while (rt_nrisen) { rt_rising x = rt_risen[--rt_nrisen]; x.f(x.o); }
  if (rt_rise_room > 64) rt_raw_end(rt_risen);
}
/* got=step(v);v=got.value; in a loop: got ends with the round, and v has a part of it. what belonged to got belongs to nobody else, so the variable alone keeps it from now on */
static inline _Bool rt_part_lasts(rt_obj *keep, void *v, rt_lifter *f) {
  rt_obj *o = v;
  if (NO_OBJECT(o)) return 0;
  if (o->depth <= keep->depth) { /* another variable has it already: then it stays, whatever they get later */
    if (AT(o->parent)->kind == BLOCK) { if (o->parent != o->depth) rt_put(rt_home(o), o); o->known = 1; }
    return 0;
  }
  _Bool mine = AT(o->parent)->kind != BLOCK && !o->known;
  rt_lift(keep, o, f);
  return mine && o->parent == NO(keep);
}
static inline void rt_renew_part(rt_obj *keep, rt_obj *hold, const rt_obj *own, _Bool *mine, void *was, void *v, rt_lifter *f) {
  rt_obj *old = was;
  if (old == v) return;
  if (*mine && !NO_OBJECT(old) && old->parent == NO(keep) && !old->known) rt_put(hold, old);
  rt_obj *o = v;
  if (NO_OBJECT(o) || o->parent != NO(hold)) { _Bool new_ = !NO_OBJECT(o) && o->depth >= NO(own); *mine = rt_part_lasts(keep, v, f) && new_; }
  else { rt_put(keep, o); *mine = 1; } /* it was replaced in this round, and is back */
}
static inline ref rt_take(void *h, void *v, rt_lifter *f) { /* nothing but h refers to v, and variables: it ends with h */
  rt_obj *o = v;
  ref r = rt_store(h, v, f);
  if (!NO_OBJECT(o) && AT(o->parent)->kind == BLOCK && !o->known) rt_put(h, o);
  return r;
}
static inline ref rt_take_near(void *h, void *v, rt_lifter *f) { /* the same for something that h could be in: then it stays where it is */
  int far = 0;
  if (NO_OBJECT(v)) return (ref)(u64)v;
  for (rt_obj *o = h; o != v; o = AT(o->parent)) if (!o->parent || o->kind == BLOCK) return rt_take(h, v, f); else if (++far > 32) break;
  return rt_store(h, v, f);
}

/* a variable that holds an ended object is null. when it is used anyway, say why */
static inline void rt_alive(const void *v, const char *w) { if (RARE(v && ((const rt_obj *)v)->kind == ENDED)) rt_stop(w, "used an object that has ended"); }
#define RT_HERE(v) do { if (RARE(v && ((rt_obj *)v)->kind == ENDED)) v = 0; } while (0)
__attribute__((noreturn, cold, noinline)) static void rt_bad_ref(ref r, const char *w) { for (;;) rt_stop(w, r ? "used an object that has ended" : "used null"); }
__attribute__((returns_nonnull)) static inline void *rt_load_some(ref r, const char *w) { void *o = rt_load(r); if (RARE(!o)) rt_bad_ref(r, w); return o; }
__attribute__((returns_nonnull)) static inline void *rt_get_some(ref r, const char *w) { if (RARE(!r)) rt_stop(w, "used null"); return AT_REF(r); }
static inline void rt_some(const void *p, const char *w) { if (RARE(!p)) rt_stop(w, "used null"); }
static inline void rt_stays(rt_obj *to, void *v, const rt_obj *own, rt_lifter *f) { /* v leaves the function whose first block is own */
  if (!NO_OBJECT(v) && ((const rt_obj *)v)->depth >= NO(own)) rt_lift(to, v, f);
}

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
__attribute__((noinline)) static str rt_text_out_(str s) {
  rt_need(s.n);
  char *p = rt_top;
  rt_copy(p, s.p, s.n);
  rt_top += s.n;
  return (str){p, s.n};
}
static inline str rt_text_out(str s) { return IN_HEAP(s.p) ? rt_text_out_(s) : s; }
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
    rt_head(&g->h, (rt_obj){.birth = rt_age, .cls = (u32)hp_class(sizeof *g + (u64)room), .kind = TEXT});
    g->cap = room;
    rt_copy(GROWING(g), s.p, s.n);
    rt_attach(block, &g->h);
  }
  rt_copy(GROWING(g) + s.n, from, k);
  g->n = n;
  rt_top = from;
  return (str){GROWING(g), n};
}
/* the end of a round of a loop: of the text above mark only what these variables hold stays, moved together. for one variable whose text does not grow: rt_keep(mark, rt_text_out(v)), then the variable can stay in a register */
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
static rt_list *rt_list_new(void *to) { rt_list *l = rt_new(to, sizeof(rt_list), 0); l->h.kind = LIST; return l; }
__attribute__((noinline)) static void rt_grow(rt_list *l, u64 elem, u64 want) {
  u64 n = (u64)l->n * elem, need = want * elem;
  if (RARE(want >> 32)) rt_stop("program", "out of memory");
  int c = hp_class(need + !need);
  char *p = hp_alloc(0, c);
  if (l->p) {
    rt_copy(p, l->p, (i64)n);
    hp_raw_free(l->p, l->h.type);
  }
  l->p = p;
  l->h.type = (u32)c;
  u64 cap = elem & (elem - 1) ? hp_size(c) / elem : hp_size(c) >> __builtin_ctzll(elem); /* a division takes long */
  l->cap = (rt_len)(cap >> 32 ? 0xFFFFFFFF : cap);
}
/* one more element: twice the room, so that all the copies together are no longer than the list. not one element more: that would be four times the room */
#define RT_MORE(l, elem) ((u64)(l)->n * (elem) < 32 ? 63 / (elem) + 1 : (u64)(l)->n * 2)
#define RT_ADD(T, l, v) do { if ((l)->n == (l)->cap) rt_grow(l, sizeof(T), RT_MORE(l, sizeof(T))); ((T *)(l)->p)[(u64)(l)->n] = (v); (l)->n++; } while (0)
/* word=[]; the compiler knows that nothing refers to the old list any more: the new one is the same, and has its room already */
__attribute__((noinline, cold)) static void rt_shrink(rt_list *l) { hp_raw_free(l->p, l->h.type); l->p = 0; l->cap = 0; l->h.type = 0; }
static inline rt_list *rt_clear(rt_list *l) {
#ifdef DIRTY
  if (l->p) rt_shrink(l);
#endif
  l->n = 0;
  if (RARE(l->h.type >= RT_LARGE)) rt_shrink(l);
  return l;
}
/* room for a list whose length is known before it is filled */
static void rt_room(rt_list *l, u64 elem, i64 n, const char *w) {
  if (n <= (i64)l->cap) return;
  if ((u64)n > HP_REGION / 16) rt_stop(w, "out of memory");
  rt_grow(l, elem, (u64)n);
}
static inline void rt_at(const rt_list *l, i64 i, const char *w) { if (__builtin_expect((u64)i >= (u64)l->n, 0)) rt_stop_at(w, "index out of range: ", i, " in a list of ", (i64)l->n); }

static void rt_check_part(i64 a, i64 b, i64 n, const char *w) { if (a < 0 || b < a || b > n) rt_stop(w, "this part is out of range"); }
static void rt_fill(rt_list *l, const char *p, u64 elem, i64 n) { if (n > 0) { rt_grow(l, elem, (u64)n); rt_copy(l->p, p, n * (i64)elem); l->n = (rt_len)n; } }
static rt_list *rt_list_from(const char *p, u64 elem, i64 n) { rt_list *l = rt_list_new(rt_to); rt_fill(l, p, elem, n); return l; }
static rt_list *rt_slice(const rt_list *l, u64 elem, i64 a, i64 b, const char *w) { rt_check_part(a, b, (i64)l->n, w); return rt_list_from(l->p + (u64)a * elem, elem, b - a); }
static rt_list *rt_slice_refs(const rt_list *l, i64 a, i64 b, const char *w, rt_lifter *f) { /* of objects that may end before the new list */
  rt_list *r = rt_slice(l, sizeof(ref), a, b, w);
  for (u64 i = 0; i < (u64)r->n; i++) rt_store(r, rt_load(((ref *)r->p)[i]), f);
  return r;
}
static rt_list *rt_slice_own(const rt_list *l, i64 a, i64 b, const char *w, ref (*own)(void *, void *)) { /* each has its own value of an enum */
  rt_list *r = rt_slice(l, sizeof(ref), a, b, w);
  for (u64 i = 0; i < (u64)r->n; i++) ((ref *)r->p)[i] = own(r, rt_load(((ref *)r->p)[i]));
  return r;
}
static void rt_gap(rt_list *l, u64 elem, i64 i, const char *w) { /* one more element at i */
  i64 n = (i64)l->n;
  if (i < 0 || i > n) rt_stop_at(w, "index out of range: ", i, " in a list of ", n);
  if (l->n == l->cap) rt_grow(l, elem, RT_MORE(l, elem));
  for (i64 k = n * (i64)elem - 1; k >= i * (i64)elem; k--) l->p[k + (i64)elem] = l->p[k];
  l->n = (rt_len)(n + 1);
}
static void rt_close(rt_list *l, u64 elem, i64 i) { i64 n = (i64)l->n; rt_copy(l->p + (u64)i * elem, l->p + (u64)(i + 1) * elem, (n - i - 1) * (i64)elem); l->n = (rt_len)(n - 1); }
static void rt_arrange(rt_list *l, u64 elem, const rt_list *order, const char *w) { /* element order[i] goes to i */
  i64 n = (i64)l->n;
  if ((i64)order->n != n) rt_stop(w, "sort_by takes one key for each element");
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
static inline u64 rt_begin(str s) { u64 k = 0; if (s.n >= 8) return __builtin_bswap64(((const rt_8 *)s.p)->v); for (i64 i = 0; i < s.n; i++) k |= (u64)(unsigned char)s.p[i] << (56 - 8 * i); return k; }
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
   the index is a table of n places, a power of two: the place of an entry + 1 in the lower bits, which is always less than n, and above that what the hash has there */
typedef struct { rt_obj h; rt_list *e, *x; u64 live, last; } rt_map; /* last: the entry found last, + 1: get(k) is often followed by put(k,...) */
static u64 rt_hash_text(str s) {
  u64 h = (u64)s.n * 0x9E3779B97F4A7C15ull;
  if (!s.p) return 7;
  if (s.n > 8) {
    for (i64 i = 0; i + 8 < s.n; i += 8) h = rt_mix(h ^ ((const rt_8 *)(s.p + i))->v);
    return rt_mix(h ^ ((const rt_8 *)(s.p + s.n - 8))->v); /* some bytes twice: cheaper than one by one */
  }
  if (s.n >= 4) return rt_mix(h ^ (((const rt_4 *)s.p)->v | (u64)((const rt_4 *)(s.p + s.n - 4))->v << 32));
  return s.n ? rt_mix(h ^ ((u64)(unsigned char)s.p[0] | (u64)(unsigned char)s.p[s.n >> 1] << 8 | (u64)(unsigned char)s.p[s.n - 1] << 16)) : rt_mix(h);
}
static u64 rt_hash_big(i128 x) { return rt_mix(rt_mix((u64)x) ^ (u64)((u128)x >> 64)); }
static u64 rt_hash_float(double x) { union { double d; u64 u; } v = {x == 0 ? 0 : x}; return x != x ? 11 : rt_mix(v.u); }
static inline u32 rt_short(u64 h) { u32 s = (u32)h; return s ? s : 1; }
static rt_map *rt_map_new(void *to) {
  rt_map *m = rt_new(to, sizeof *m, 0);
  m->h.kind = MAP;
  m->e = rt_list_new(m);
  m->x = rt_list_new(m);
  return m;
}
static rt_map *rt_kept_map(void) { if (!rt_h.kept) rt_h.kept = NO(rt_map_new(rt_forever)); return (rt_map *)AT(rt_h.kept); }
static rt_map *rt_map_copy(void *to, const rt_map *a, u64 size) {
  rt_map *m = rt_map_new(to);
  rt_fill(m->e, a->e->p, size, (i64)a->e->n);
  rt_fill(m->x, a->x->p, 4, (i64)a->x->n);
  m->live = a->live;
  return m;
}
static i64 rt_map_room(rt_map *m, u64 size, u32 h) { /* a new entry at the end, already in the index */
  rt_list *e = m->e, *x = m->x;
  if (((u64)e->n + 1) * 2 > (u64)x->n) { /* leave out the removed ones and make a larger index */
    u64 w = 0, n = 16;
    for (u64 i = 0; i < (u64)e->n; i++) if (*(any32 *)(e->p + i * size)) { if (w != i) rt_copy(e->p + w * size, e->p + i * size, (i64)size); w++; }
    e->n = (rt_len)w;
    m->last = 0;
    while (n < w * 3 + 3) n *= 2;
    x->n = 0;
    if ((u64)x->cap < n) rt_grow(x, 4, n);
    x->n = (rt_len)n;
    any32 *t = (any32 *)x->p;
    for (u64 i = 0; i < n; i++) t[i] = 0;
    for (u64 i = 0; i < w; i++) { u32 k = *(any32 *)(e->p + i * size); u64 j = k & (n - 1); while (t[j]) j = (j + 1) & (n - 1); t[j] = (u32)((k & ~(n - 1)) | (i + 1)); }
  }
  if (e->n == e->cap) rt_grow(e, size, RT_MORE(e, size));
  u64 at = (u64)e->n, n = (u64)x->n, j = h & (n - 1);
  any32 *t = (any32 *)x->p;
  while (t[j]) j = (j + 1) & (n - 1);
  t[j] = (u32)((h & ~(n - 1)) | (at + 1));
  e->n = (rt_len)(at + 1);
  return (i64)at;
}

/* ---------- clone ---------- */
/* a copy of an object with everything that can be reached from it. what was in there twice is in the copy twice too */
typedef struct { rt_obj *top, *made, *to; u32 few[8][2]; u32 (*more)[2]; u64 n, size; } rt_copies;
typedef void *rt_cloner(void *, void *, rt_copies *, u64);
static rt_obj *rt_copy_of(rt_copies *c, rt_obj *o) {
  u32 no = NO(o);
  if (!c->more) { for (u64 i = 0; i < c->n; i++) if (c->few[i][0] == no) return AT(c->few[i][1]); return 0; }
  for (u64 i = rt_mix(no) & (c->size - 1); c->more[i][0]; i = (i + 1) & (c->size - 1)) if (c->more[i][0] == no) return AT(c->more[i][1]);
  return 0;
}
#ifdef TASKS
static int rt_packs(void); /* see rt_pack_begin */
#else
#define rt_packs() 0
#endif
static void rt_copied(rt_copies *c, void *from, void *to) {
  if (from == c->top) c->made = to;
  if (!c->more && c->n < 8) { c->few[c->n][0] = NO(from); c->few[c->n++][1] = NO(to); return; }
  if (!c->more || c->n * 2 > c->size) {
    u32 (*old)[2] = c->more ? c->more : c->few;
    u64 k = c->more ? c->size : c->n;
    c->size = c->more ? c->size * 4 : 64;
    u32 (*t)[2] = rt_raw(c->size * 8);
    for (u64 i = 0; i < c->size; i++) t[i][0] = 0;
    for (u64 i = 0; i < k; i++) if (old[i][0]) { u64 j = rt_mix(old[i][0]) & (c->size - 1); while (t[j][0]) j = (j + 1) & (c->size - 1); t[j][0] = old[i][0]; t[j][1] = old[i][1]; }
    if (c->more && !rt_packs()) rt_raw_end(c->more);
    c->more = t;
  }
  u64 j = rt_mix(NO(from)) & (c->size - 1);
  while (c->more[j][0]) j = (j + 1) & (c->size - 1);
  c->more[j][0] = NO(from);
  c->more[j][1] = NO(to);
  c->n++;
}
static ref rt_clone_ref(rt_copies *c, void *from, void *to, ref r, rt_cloner *f) { /* from holds r, to is the copy of from */
  rt_obj *o = rt_load(r), *me = to, *k;
  if (NO_OBJECT(o)) return r;
  int own = o->parent == NO(from);
  if (!(k = rt_copy_of(c, o))) k = f(own ? me : c->made ? c->made : c->to, o, c, 0);
  else if (own && k->parent != NO(me)) rt_put(me, k); /* something else in there referred to it first */
  return rt_ref(k);
}
static void *rt_clone(void *to, void *o, rt_cloner *f, u64 skip) {
  rt_copies c = {.top = o, .to = to};
  if (NO_OBJECT(o)) return o;
  rt_obj *r = f(to, o, &c, skip);
  if (c.more) rt_raw_end(c.more);
  return r;
}

/* ---------- comparing objects that can refer back to themselves ---------- */
static LOCAL int rt_deep, rt_steps; /* comparisons inside each other, and how many there were */
static LOCAL int rt_hash_deep, rt_hash_left;
static LOCAL rt_copies rt_pairs;
#ifdef TASKS
struct rt_my5 { struct rt_my4 before; OWN(rt_deep); OWN(rt_steps); OWN(rt_hash_deep); OWN(rt_hash_left); OWN(rt_pairs); };
#define rt_deep MY(rt_my5)->rt_deep
#define rt_steps MY(rt_my5)->rt_steps
#define rt_hash_deep MY(rt_my5)->rt_hash_deep
#define rt_hash_left MY(rt_my5)->rt_hash_left
#define rt_pairs MY(rt_my5)->rt_pairs
#endif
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
static inline i64 rt_edge_mod(i64 a, i64 b, const char *w) { /* a is a sum, mostly from 0 to 2*b */
  if (RARE((u64)b - 1 >= 1ull << 62 || (u64)a >= (u64)b << 1)) return rt_mod(a, b, w);
  i64 r = a >= b ? a - b : a;
  __builtin_assume((u64)r < (u64)b);
  return r;
}
/* the compiler knows: when b is at least `least`, a is from 0 to 3*b, or from 0 to 2*b (up). see wraps() */
static inline i64 rt_wrap(i64 a, i64 b, i64 least, const char *w) {
  if (RARE((u64)b - (u64)least > 1ull << 60)) return rt_mod(a, b, w);
  i64 r = a - b;
  r = r < 0 ? r + b : r;
  r = r >= b ? r - b : r;
  __builtin_assume((u64)r < (u64)b);
  return r;
}
static inline i64 rt_wrap_up(i64 a, i64 b, i64 least, const char *w) {
  if (RARE((u64)b - (u64)least > 1ull << 60)) return rt_mod(a, b, w);
  i64 r = a >= b ? a - b : a;
  __builtin_assume((u64)r < (u64)b);
  return r;
}
/* i128. no function of a C library: Windows and Linux link none */
static u64 rt_divide(u64 high, u64 low, u64 by, u64 *left) { /* high < by */
#ifdef __x86_64__
  u64 q, r;
  __asm__("divq %4" : "=a"(q), "=d"(r) : "0"(low), "1"(high), "r"(by) : "cc");
  *left = r;
  return q;
#else
  int s = __builtin_clzll(by); /* in base 2^32, two digits */
  by <<= s;
  u64 b1 = by >> 32, b0 = by & 0xffffffff, n2 = s ? high << s | low >> (64 - s) : high, n10 = low << s, n1 = n10 >> 32, n0 = n10 & 0xffffffff;
  u64 q1 = n2 / b1, r = n2 - q1 * b1;
  while (q1 >> 32 || q1 * b0 > (r << 32 | n1)) { q1--; r += b1; if (r >> 32) break; }
  u64 n21 = (n2 << 32 | n1) - q1 * by, q0 = n21 / b1;
  r = n21 - q0 * b1;
  while (q0 >> 32 || q0 * b0 > (r << 32 | n0)) { q0--; r += b1; if (r >> 32) break; }
  *left = ((n21 << 32 | n0) - q0 * by) >> s;
  return q1 << 32 | q0;
#endif
}
static u128 rt_big_parts(u128 a, u128 b, u128 *left) {
  u64 ah = (u64)(a >> 64), al = (u64)a, bh = (u64)(b >> 64), bl = (u64)b, r;
  if (!bh) {
    if (!ah) { *left = al % bl; return al / bl; }
    u64 high = ah < bl ? 0 : ah / bl, low = rt_divide(ah < bl ? ah : ah % bl, al, bl, &r);
    *left = r;
    return (u128)high << 64 | low;
  }
  if (a < b) { *left = a; return 0; }
  int s = __builtin_clzll(bh);
  u128 half = a >> 1;
  u64 q = (u64)((u128)rt_divide((u64)(half >> 64), (u64)half, (u64)((b << s) >> 64), &r) << s >> 63);
  if (q) q--;
  u128 rest = a - (u128)q * b;
  if (rest >= b) { rest -= b; q++; }
  *left = rest;
  return q;
}
static u128 rt_big_size(i128 a) { return a < 0 ? 0 - (u128)a : (u128)a; }
static i128 rt_big_div(i128 a, i128 b, const char *w) {
  if (b == 0) rt_stop(w, "integer divided by zero");
  u128 left, q = rt_big_parts(rt_big_size(a), rt_big_size(b), &left);
  return (i128)((a < 0) != (b < 0) ? 0 - q : q);
}
static i128 rt_big_mod(i128 a, i128 b, const char *w) {
  if (b == 0) rt_stop(w, "integer divided by zero");
  u128 left;
  rt_big_parts(rt_big_size(a), rt_big_size(b), &left);
  return (i128)(a < 0 ? 0 - left : left);
}
static double rt_big_float(i128 v) { /* the nearest float */
  u128 u = rt_big_size(v);
  if (!(u >> 64)) { double d = (double)(u64)u; return v < 0 ? -d : d; }
  int s = __builtin_clzll((u64)(u >> 64));
  u <<= s;
  union { u64 u; double d; } k = {(u64)(1023 + 64 - s) << 52};
  double d = (double)((u64)(u >> 64) | ((u64)u != 0)) * k.d;
  return v < 0 ? -d : d;
}
static i128 rt_float_big(double x) {
  if (x != x) return 0;
  if (x >= 0x1p127) return (i128)(~(u128)0 >> 1);
  if (x < -0x1p127) return (i128)((u128)1 << 127);
  double a = x < 0 ? -x : x;
  if (a < 0x1p63) return (i64)x;
  union { double d; u64 u; } k = {a};
  u128 u = (u128)((k.u & 0xfffffffffffffull) | 1ull << 52) << ((k.u >> 52) - 1075);
  return (i128)(x < 0 ? 0 - u : u);
}
static i128 rt_big_power(i128 a, i64 n, const char *w) {
  if (n < 0) rt_stop(w, "power of an int needs an exponent >= 0");
  u128 r = 1, b = (u128)a;
  for (; n; n >>= 1, b *= b) if (n & 1) r *= b;
  return (i128)r;
}
static i128 rt_big_shl(i128 a, i64 n) { return n < 0 || n > 127 ? 0 : (i128)((u128)a << n); }
static i128 rt_big_sar(i128 a, i64 n) { return n < 0 ? 0 : a >> (n > 127 ? 127 : n); }
static i128 rt_big_shr(i128 a, i64 n) { return n < 0 || n > 127 ? 0 : (i128)((u128)a >> n); }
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
static i64 rt_ceiling(double x) { i64 i = rt_f2i(x); return (double)i < x && i < 0x7FFFFFFFFFFFFFFFll ? i + 1 : i; }
static i64 rt_round(double x) { /* halves go away from zero */
  double a = x < 0 ? -x : x;
  if (!(a < 4503599627370496.0)) return rt_f2i(x); /* these have no parts any more, or do not fit */
  i64 i = (i64)a;
  if (a - (double)i >= 0.5) i++;
  return x < 0 ? -i : i;
}
static i64 rt_round_even(double x) { /* halves go to the even number */
  double a = x < 0 ? -x : x;
  if (!(a < 4503599627370496.0)) return rt_f2i(x);
  i64 i = (i64)a;
  double more = a - (double)i;
  if (more > 0.5 || (more == 0.5 && (i & 1))) i++;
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
static i64 rt_sar(i64 a, i64 n) { return n < 0 ? 0 : a >> (n > 63 ? 63 : n); }
static i64 rt_shr(i64 a, i64 n) { return n < 0 || n > 63 ? 0 : (i64)((u64)a >> n); }

/* ---------- text ---------- */
static int rt_cmp(str a, str b) {
  i64 n = a.n < b.n ? a.n : b.n, i = 0;
  while (i + 8 <= n && ((const rt_8 *)(a.p + i))->v == ((const rt_8 *)(b.p + i))->v) i += 8;
  for (; i < n; i++)
    if (a.p[i] != b.p[i]) return (unsigned char)a.p[i] < (unsigned char)b.p[i] ? -1 : 1;
  return a.n < b.n ? -1 : a.n > b.n;
}
static int rt_eq(str a, str b) {
  if (a.n != b.n) return 0;
  if (a.n >= 8) {
    for (i64 i = 0; i + 8 < a.n; i += 8) if (((const rt_8 *)(a.p + i))->v != ((const rt_8 *)(b.p + i))->v) return 0;
    return ((const rt_8 *)(a.p + a.n - 8))->v == ((const rt_8 *)(b.p + b.n - 8))->v;
  }
  if (a.n >= 4) return !((((const rt_4 *)a.p)->v ^ ((const rt_4 *)b.p)->v) | (((const rt_4 *)(a.p + a.n - 4))->v ^ ((const rt_4 *)(b.p + b.n - 4))->v)); /* one branch: which of them differs is not known before */
  if (a.n >= 2) return !((((const rt_half *)a.p)->v ^ ((const rt_half *)b.p)->v) | (((const rt_half *)(a.p + a.n - 2))->v ^ ((const rt_half *)(b.p + b.n - 2))->v));
  return !a.n || a.p[0] == b.p[0];
}
static int rt_same(str a, str b) { return !a.p || !b.p ? !a.p && !b.p : rt_eq(a, b); } /* either can be null */
typedef struct { u32 c, size; } rt_one;
__attribute__((noinline)) static rt_one rt_next_wide(const char *from, i64 left) { /* one character that is not ASCII. what is not UTF-8 gives U+FFFD */
  const unsigned char *p = (const unsigned char *)from;
  u32 c = *p;
  int k = c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
  if (!k || left < k) return (rt_one){0xFFFD, 1};
  c &= 0x7Fu >> k;
  for (int i = 1; i < k; i++) { if ((p[i] & 0xC0) != 0x80) return (rt_one){0xFFFD, 1}; c = c << 6 | (p[i] & 63); }
  if ((k == 3 && (c < 0x800 || (c >= 0xD800 && c < 0xE000))) || (k == 4 && (c < 0x10000 || c > 0x10FFFF))) return (rt_one){0xFFFD, 1};
  return (rt_one){c, (u32)k};
}
static inline u32 rt_next(str s, i64 *at) { /* one character. the place is not given to the other function: so it can stay in a register */
  u32 c = (unsigned char)s.p[*at];
  if (c < 0x80) { ++*at; return c; }
  rt_one o = rt_next_wide(s.p + *at, s.n - *at);
  *at += o.size;
  return o.c;
}
static i64 rt_char_end(str s, i64 i) { /* a part holds whole characters: a place inside of one means its end. so s[..i] and s[i..] together are always s */
  if (i <= 0 || i >= s.n || ((unsigned char)s.p[i] & 0xC0) != 0x80) return i;
  i64 a = i, e;
  while (a > 0 && i - a < 3 && ((unsigned char)s.p[a] & 0xC0) == 0x80) a--;
  e = a;
  rt_next(s, &e);
  return e > i ? e : i;
}
static str rt_part(str s, i64 a, i64 b, const char *w) {
  rt_check_part(a, b, s.n, w);
  a = rt_char_end(s, a);
  b = rt_char_end(s, b);
  return (str){s.p + a, b - a};
}

#define RT_REST 0x200000u /* s[i] inside of a character: its rest. it belongs to the same kind (is_letter), is equal to no other character and writes nothing, so a loop over all places copies the text */
static u32 rt_char_far(str s, i64 i, const char *w) {
  if (i < 0 || i >= s.n) rt_stop_at(w, "this place is behind the end of the text: ", i, " in a text of ", s.n);
  i64 a = i;
  while (a > 0 && i - a < 3 && ((unsigned char)s.p[a] & 0xC0) == 0x80) a--;
  int rest = a < i;
  u32 c = rt_next(s, &a);
  return rest ? c | RT_REST : c;
}
static inline u32 rt_char_at(str s, i64 i, const char *w) { return (u64)i < (u64)s.n && !(s.p[i] & 0x80) ? (u32)s.p[i] : rt_char_far(s, i, w); }

static void sb_put(const char *p, i64 n) {
  if (n <= 16 && rt_end - rt_top >= 16 && (p + 16 <= rt_top || p >= rt_end) && ((u64)p & 4095) <= 4080) *(rt_16 *)rt_top = *(const rt_16 *)BEHIND(p); /* 16 bytes at once are faster than n */
  else { rt_need(n); rt_copy(rt_top, p, n); }
  rt_top += n;
}
static void sb_c(char c) { rt_need(1); *rt_top++ = c; }
static void sb_char(u32 c) {
  char t[4];
  if (c < 0x80) { sb_c((char)c); return; }
  if (c & RT_REST) return;
  if (c < 0x800) { t[0] = (char)(0xC0 | c >> 6); t[1] = (char)(0x80 | (c & 63)); sb_put(t, 2); return; }
  if (c < 0x10000) { t[0] = (char)(0xE0 | c >> 12); t[1] = (char)(0x80 | (c >> 6 & 63)); t[2] = (char)(0x80 | (c & 63)); sb_put(t, 3); return; }
  t[0] = (char)(0xF0 | c >> 18); t[1] = (char)(0x80 | (c >> 12 & 63)); t[2] = (char)(0x80 | (c >> 6 & 63)); t[3] = (char)(0x80 | (c & 63));
  sb_put(t, 4);
}
static void sb_fill(char c, i64 n) { while (n-- > 0) sb_c(c); }
static str sb_end(char *s) { return (str){s, rt_top - s}; }
static inline void sb_part(char *end, str s, const char *at) { /* the text ends at `end`, and s is what comes next. mostly it was written there. whatever else was written behind the end goes */
  if (!s.p) rt_stop(at, "used null");
  if (s.p != end) {
    rt_top = end;
    rt_need(s.n);
    rt_copy(end, s.p, s.n);
  }
  rt_top = end + s.n;
}
static str rt_join(const rt_list *l, str sep, const char *at) {
  for (i64 i = 0; i < (i64)l->n; i++) if (!((str *)l->p)[i].p) rt_stop(at, "used null");
  i64 n = (i64)l->n, all = 0;
  const str *p = (const str *)l->p;
  for (i64 i = 0; i < n; i++) all += p[i].n + (i ? sep.n : 0);
  rt_need(all + 16); /* 16 bytes are written for a short one */
  char *s = rt_top, *to = s;
  for (i64 i = 0; i < n; i++) {
    if (i) { if (sep.n == 1) *to = *sep.p; else rt_copy(to, sep.p, sep.n); to += sep.n; }
    if (p[i].n <= 16 && ((u64)p[i].p & 4095) <= 4080) *(rt_16 *)to = *(const rt_16 *)BEHIND(p[i].p);
    else rt_copy(to, p[i].p, p[i].n);
    to += p[i].n;
  }
  rt_top = to;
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
static void sb_big(i128 v, i64 min, int group) {
  char t[40], *e = t + 40;
  u128 u = rt_big_size(v), left;
  while (u >> 64) {
    u = rt_big_parts(u, 10000000000000000000ull, &left);
    i64 n = rt_utoa((u64)left, e);
    e -= n;
    for (; n < 19; n++) *--e = '0';
  }
  if (u || e == t + 40) e -= rt_utoa((u64)u, e);
  if (v < 0) sb_c('-');
  sb_digits(e, t + 40 - e, min, group);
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
static void sb_big_hex(i128 v, i64 min, int upper) { u64 high = (u64)((u128)v >> 64); if (!high) { sb_hex((i64)v, min, upper); return; } sb_hex((i64)high, min - 16, upper); sb_hex((i64)v, 16, upper); }
static void sb_bool(int b) { if (b) sb_put("true", 4); else sb_put("false", 5); }
static LOCAL int rt_show_deep;
#ifdef TASKS
struct rt_my6 { struct rt_my5 before; OWN(rt_show_deep); };
#define rt_show_deep MY(rt_my6)->rt_show_deep
#endif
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
#ifdef TASKS
struct rt_my7 { struct rt_my6 before; OWN(rt_json_deep); };
#define rt_json_deep MY(rt_my7)->rt_json_deep
#endif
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
    int middle = w < a.n && !(a.w[w] & ((1u << b) - 1)); /* exactly between two: the even one, as in C#, C and Python */
    for (int i = 0; i < w && middle; i++) middle = !a.w[i];
    if (w >= a.n) a.n = 0;
    else {
      for (int i = 0; i < a.n - w; i++) a.w[i] = b ? (u32)((a.w[i + w] >> b) | (i + w + 1 < a.n ? (u64)a.w[i + w + 1] << (32 - b) : 0)) : a.w[i + w];
      a.n -= w;
      if (middle && (a.w[0] & 1)) a.w[0]--;
      while (a.n && !a.w[a.n - 1]) a.n--;
    }
  }
  while (a.n) { u32 r = big_div(&a, 1000000000); for (int i = 0; i < 9; i++) { d[719 - n++] = (char)('0' + r % 10); r /= 10; } }
  while (n && d[720 - n] == '0') n--;
  while (n <= dec) d[719 - n++] = '0';
  sb_digits(d + 720 - n, n - dec, 0, group);
  if (dec) { sb_c('.'); sb_put(d + 720 - dec, dec); }
}

/* d.ddd E+000, halves to the even one */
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
    int more = big_cmp(&r, &s);
    if (more > 0 || (!more && (d[n - 1] & 1))) {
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
static rt_list *rt_chars_in(rt_list *l, str s) {
  if (s.n > (i64)l->cap) rt_grow(l, 4, s.n < 1024 ? (u64)s.n : (u64)s.n / 3 + 256); /* never more characters than bytes */
  for (i64 i = 0; i < s.n;) { u32 c = rt_next(s, &i); RT_ADD(u32, l, c); }
  return l;
}
static i64 rt_count_chars(str s) {
  i64 k = 0;
  for (i64 i = 0; i < s.n; k++) if (s.p[i] & 0x80) rt_next(s, &i); else i++;
  return k;
}
static rt_list *rt_bytes(str s) { return rt_list_from(s.p, 1, s.n); }
static rt_list *rt_chars(str s) { return rt_chars_in(rt_list_new(rt_to), s); }
static str rt_from_chars(const rt_list *l) {
  const u32 *c = (const u32 *)l->p;
  i64 n = (i64)l->n;
  rt_need(n);
  char *s = rt_top, *to = s;
  for (i64 i = 0; i < n; i++) if (c[i] < 0x80) *to++ = (char)c[i]; else { rt_top = to; sb_char(c[i]); rt_need(n - i - 1); to = rt_top; } /* there is always room for the rest, if it is ASCII */
  rt_top = to;
  return sb_end(s);
}
static str rt_utf8(const rt_list *l) { /* null when it is not UTF-8 */
  str s = {l->n ? l->p : "", (i64)l->n};
  for (i64 i = 0; i < s.n;) { i64 a = i; if (rt_next(s, &i) == 0xFFFD && !(i - a == 3 && (unsigned char)s.p[a] == 0xEF)) return (str){0}; }
  char *p = rt_top;
  sb_put(s.p, s.n);
  return sb_end(p);
}
static rt_list *rt_utf16(str s) {
  rt_list *l = rt_list_new(rt_to);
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
  mi at = rt_find(s, from, 0);
  if (!at.some) return s;
  for (i64 i = 0;; at = rt_find(s, from, i)) {
    i64 e = at.some ? at.v : s.n;
    sb_put(s.p + i, e - i);
    if (!at.some) return sb_end(p);
    sb_put(to.p, to.n);
    i = e + from.n;
  }
}
__attribute__((noinline)) static int uc_space_wide(u32 c) { c &= ~RT_REST; return c == 0x85 || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000; }
static inline int uc_space(u32 c) { return c < 128 ? c == 32 || c - 9 < 5 : uc_space_wide(c); }
static str rt_trim(str s, int sides) { /* 1: the start, 2: the end */
  i64 a = 0, b = s.n;
  if (sides & 1) for (i64 i = 0; i < s.n && uc_space(rt_next(s, &i));) a = i;
  while (sides & 2 && b > a) {
    i64 i = b - 1;
    while (i > a && ((unsigned char)s.p[i] & 0xC0) == 0x80) i--;
    i64 k = i;
    if (!uc_space(rt_next(s, &k))) break;
    b = i;
  }
  return (str){s.p + a, b - a};
}
static int rt_one_of(u32 c, str set) { for (i64 i = 0; i < set.n;) if (rt_next(set, &i) == c) return 1; return 0; }
static str rt_trim_of(str s, str set, int sides) {
  i64 a = 0, b = s.n;
  if (sides & 1) for (i64 i = 0; i < s.n && rt_one_of(rt_next(s, &i), set);) a = i;
  while (sides & 2 && b > a) {
    i64 i = b - 1;
    while (i > a && ((unsigned char)s.p[i] & 0xC0) == 0x80) i--;
    i64 k = i;
    if (!rt_one_of(rt_next(s, &k), set)) break;
    b = i;
  }
  return (str){s.p + a, b - a};
}
@UNICODE@
#define UC_COUNT(t) (int)(sizeof t / sizeof *t)
__attribute__((noinline)) static int uc_letter_wide(u32 c) {
  c &= ~RT_REST;
  int a = 0, b = UC_COUNT(uc_letters) / 2;
  while (b - a > 1) { int m = (a + b) / 2; if (uc_letters[m * 2] <= c) a = m; else b = m; }
  return c >= uc_letters[a * 2] && c <= uc_letters[a * 2 + 1];
}
static inline int uc_letter(u32 c) { return c < 128 ? (c | 32) - 'a' < 26 : uc_letter_wide(c); }
__attribute__((noinline)) static int uc_digit_wide(u32 c) {
  c &= ~RT_REST;
  for (int i = 0; i < UC_COUNT(uc_zeros); i++) if (c - uc_zeros[i] < 10) return 1;
  return 0;
}
static inline int uc_digit(u32 c) { return c < 128 ? c - '0' < 10 : uc_digit_wide(c); }
static u32 uc_map(u32 c, const int (*t)[4], int n) {
  int a = 0, b = n;
  while (b - a > 1) { int m = (a + b) / 2; if ((u32)t[m][0] <= c) a = m; else b = m; }
  return c >= (u32)t[a][0] && c <= (u32)t[a][1] && (c - (u32)t[a][0]) % (u32)t[a][3] == 0 ? (u32)((int)c + t[a][2]) : c;
}
static u32 uc_upper(u32 c) { return c < 128 ? (c >= 'a' && c <= 'z' ? c - 32 : c) : uc_map(c & ~RT_REST, uc_up, UC_COUNT(uc_up)) | (c & RT_REST); }
static u32 uc_lower(u32 c) { return c < 128 ? (c >= 'A' && c <= 'Z' ? c + 32 : c) : uc_map(c & ~RT_REST, uc_low, UC_COUNT(uc_low)) | (c & RT_REST); }
static rt_list *rt_ranges(int letters) { /* first and last of every range of letters or digits */
  int n = letters ? UC_COUNT(uc_letters) : UC_COUNT(uc_zeros) * 2;
  i64 all[sizeof uc_letters / 4 + sizeof uc_zeros / 2];
  for (int i = 0; i < n; i++) all[i] = letters ? uc_letters[i] : uc_zeros[i / 2] + (i % 2 ? 9 : 0);
  return rt_list_from((const char *)all, 8, n);
}
static str rt_case(str s, int up) {
  char *p = rt_top;
  unsigned char from = up ? 'a' : 'A';
  for (i64 i = 0; i < s.n;) {
    i64 a = i;
    while (i + 16 <= s.n && !((((const rt_8 *)(s.p + i))->v | ((const rt_8 *)(s.p + i + 8))->v) & 0x8080808080808080ull)) i += 16;
    if (i > a) { /* ASCII: 16 at once */
      rt_need(i - a);
      char *to = rt_top;
      for (i64 k = 0; k < i - a; k++) { unsigned char c = (unsigned char)s.p[a + k]; to[k] = (char)(c ^ ((unsigned char)(c - from) < 26) << 5); }
      rt_top += i - a;
    }
    for (int k = 0; k < 16 && i < s.n; k++) { u32 c = rt_next(s, &i); sb_char(up ? uc_upper(c) : uc_lower(c)); }
  }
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
static mx rt_parse_big(str s) { /* the same in 128 bits */
  i64 i = s.n && (s.p[0] == '-' || s.p[0] == '+');
  u128 v = 0, top = (~(u128)0 >> 1) + (s.n && s.p[0] == '-'), most = (u128)922337203685477580ull << 64 | 14757395258967641292ull; /* top / 10 */
  if (i == s.n) return (mx){0};
  for (; i < s.n; i++) {
    u64 d = (u64)(unsigned char)s.p[i] - '0';
    if (d > 9 || v > most || v * 10 + d > top) return (mx){0};
    v = v * 10 + d;
  }
  return (mx){(i128)(s.p[0] == '-' ? 0 - v : v), 1};
}
static mf rt_parse_float(str s) { /* the nearest float. digits, a point, an exponent, and NaN and Infinity as they are printed */
  i64 i = s.n && (s.p[0] == '-' || s.p[0] == '+'), digits = 0, exp = 0;
  double sign = s.n && s.p[0] == '-' ? -1 : 1;
  str rest = {s.p + i, s.n - i};
  if (rt_eq(rest, (str){"Infinity", 8})) return (mf){sign / 0.0, 1};
  if (rt_eq(s, (str){"NaN", 3})) return (mf){0.0 / 0.0, 1};
#ifdef TASKS
  big m, a, b, t;
#else
  static big m, a, b, t; /* large, so not on the stack */
#endif
  u64 v = 0;
  int used = 0, point = 0, over = 0;
  m.n = 0;
  for (; i < s.n; i++) {
    char c = s.p[i];
    if (c == '.' && !point) { point = 1; continue; }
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
  if (!digits) return (mf){0}; /* .5 and 5. are numbers */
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
#ifdef TASKS
struct rt_my8 { struct rt_my7 before; OWN(rt_refused); };
#define rt_refused MY(rt_my8)->rt_refused
#endif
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
static int rt_json_big(rt_json *j, i128 *to) {
  str s;
  int whole;
  if (!rt_json_digits(j, &s, &whole, "a whole number")) return 0;
  mx v = rt_parse_big(s);
  if (!whole) { double d = rt_parse_float(s).v; v = d >= -9007199254740992.0 && d <= 9007199254740992.0 && d == (double)(i64)d ? (mx){(i64)d, 1} : (mx){0}; }
  if (!v.some) return rt_json_fail(j, s.p, whole ? "a number that fits" : "a whole number");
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

static inline i64 rt_bytes_to_int(const rt_list *l, i64 at, i64 size, int from_big, const char *w) {
  if (__builtin_expect(at < 0 || size > (i64)l->n - at, 0)) rt_stop(w, "index out of range");
  const char *p = l->p + at;
  if (size == 8) { u64 v = ((const rt_8 *)p)->v; return (i64)(from_big ? __builtin_bswap64(v) : v); }
  if (size == 4) { u32 v = ((const rt_4 *)p)->v; return from_big ? __builtin_bswap32(v) : v; }
  u64 v = 0;
  for (i64 i = 0; i < size; i++) v = v << 8 | (unsigned char)p[from_big ? i : size - 1 - i];
  return (i64)v;
}

/* ---------- std.io ---------- */
static void rt_write(str s) { OUTPUT_BEGIN; rt_flush_(); os_write(1, s.p, s.n); OUTPUT_END; } /* a question to whoever sits there */
static void rt_write_bytes(const rt_list *l) { /* as they are, whether they are a text or not. many small ones go out together */
  OUTPUT_BEGIN;
  i64 n = (i64)l->n;
  if (rt_outn + n + 1 > (i64)sizeof rt_out) rt_flush_();
  if (n + 1 > (i64)sizeof rt_out) os_write(1, l->p, n);
  else { rt_copy(rt_out + rt_outn, l->p, n); rt_outn += n; }
  OUTPUT_END;
}
static void rt_print(str s) {
  OUTPUT_BEGIN;
  if (rt_outn + s.n + 1 > (i64)sizeof rt_out) rt_flush_();
  if (s.n + 1 > (i64)sizeof rt_out) os_write(1, s.p, s.n);
  else { rt_copy(rt_out + rt_outn, s.p, s.n); rt_outn += s.n; }
  rt_out[rt_outn++] = '\n';
  if (rt_tty[1] || rt_few_lines()) rt_flush_();
  OUTPUT_END;
}
static void rt_eprint(str s) { OUTPUT_BEGIN; rt_flush_(); os_write(2, s.p, s.n); os_write(2, "\n", 1); OUTPUT_END; }

/* ---------- input, files, time ---------- */
static i64 rt_no_zero(str s) { for (i64 i = 0; i < s.n; i++) if (!s.p[i]) return 0; return s.n; } /* for the system a text ends at a 0: "a.txt\0.png" would be a.txt. it is "" there, which is nowhere */
static LOCAL i64 rt_error, rt_error_code; /* 1 not found, 2 not allowed, 3 the end of the input, 4 something else, 5 what rt_said says */
static LOCAL char rt_said[400];
#ifdef TASKS
struct rt_my9 { struct rt_my8 before; OWN(rt_error); OWN(rt_error_code); OWN(rt_said); };
#define rt_error MY(rt_my9)->rt_error
#define rt_error_code MY(rt_my9)->rt_error_code
#define rt_said MY(rt_my9)->rt_said
static str rt_net_text(i64 e);
#else
#define rt_net_text(e) ((str){0})
#endif
static void rt_fail(str s) { /* the reason that io.error() gives. of a long one the start and the end are kept, cut between two characters */
  i64 n = s.n;
  if (n > 400) {
    i64 a = 150, b = s.n - 240;
    while (a && (s.p[a] & 0xC0) == 0x80) a--;
    while (b < s.n && (s.p[b] & 0xC0) == 0x80) b++;
    rt_copy(rt_said, s.p, a);
    rt_copy(rt_said + a, "...", 3);
    rt_copy(rt_said + a + 3, s.p + b, s.n - b);
    n = a + 3 + s.n - b;
  } else rt_copy(rt_said, s.p, n);
  rt_error = 5;
  rt_error_code = n;
}
static str rt_error_text(void) { if (rt_error == 5) { char *s = rt_top; sb_put(rt_said, rt_error_code); return sb_end(s); } str known = rt_net_text(rt_error_code); if (known.p) return known; char *s = rt_top; sb_put("system error ", 13); sb_int(rt_error_code, 0, 0); return sb_end(s); }
#if defined(_WIN32)
typedef unsigned short wide;
static wide *os_wide(str s) { /* a text for the system, on the text stack, ends with 0 */
  rt_need(s.n * 2 + 18);
  wide *w = (wide *)(((u64)rt_top + 1) & ~1ull);
  int n = rt_no_zero(s) ? MultiByteToWideChar(65001, 0, s.p, (int)s.n, w, (int)s.n) : 0;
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
  if (!path.n) { rt_error = 1; rt_error_code = 3; return 0; } /* "" and "/*" would be all of the drive, and delete_all("") would delete it */
  char *mark = rt_top;
  sb_put(path.p, path.n);
  sb_put("/*", 2);
  void *h = FindFirstFileW(os_wide(sb_end(mark)), found);
  rt_top = mark;
  if (h == (void *)-1) { os_failed(); return 0; }
  rt_list *l = rt_list_new(rt_to);
  do {
    wide *w = (wide *)((char *)found + 44);
    i64 n = 0;
    while (w[n]) n++;
    if (w[0] == '.' && (n == 1 || (n == 2 && w[1] == '.'))) continue;
    str s = rt_strip_text(&l->h, os_narrow(w, n));
    RT_ADD(str, l, s);
    rt_top = mark;
  } while (FindNextFileW(h, found));
  FindClose(h);
  return l;
}
static rt_list *rt_arguments(void) { /* split as every Windows program does, without the program itself */
  rt_list *l = rt_list_new(rt_to);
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
    if (!first) { str s = rt_strip_text(&l->h, os_narrow(out, n)); RT_ADD(str, l, s); }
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
static str rt_current_folder(void) {
  char *mark = rt_top;
  rt_need(1 << 16);
  wide *out = (wide *)(((u64)rt_top + 1) & ~1ull);
  u32 n = GetCurrentDirectoryW(1 << 14, out);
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
#ifdef TASKS
  os_spare_free();
#endif
  if (rt_outn && !os_tty(1)) WriteFile(os_stream(1), rt_out, (u32)rt_outn, &done, 0); /* there is little room here for more */
  WriteFile(os_stream(2), m, sizeof m - 1, &done, 0);
  ExitProcess(101);
  return 0;
}
static void rt_watch(void) { os_stack_room(); AddVectoredExceptionHandler(1, (void *)rt_trouble); }
#else
static char *os_path(str s) { rt_need(s.n + 1); i64 n = rt_no_zero(s); rt_copy(rt_top, s.p, n); rt_top[n] = 0; return rt_top; }
static void rt_entry(rt_list *l, const char *name) { /* one entry of a folder */
  if (name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2]))) return;
  char *mark = rt_top;
  sb_put(name, rt_cstr(name));
  str s = rt_strip_text(&l->h, sb_end(mark));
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
  rt_list *l = rt_list_new(rt_to);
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
static int os_waited(i64 child, int *how) { return os_call(SYS_WAIT4, child, (i64)how, 1, 0, 0, 0) == child; } /* 0: it still runs */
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
#else /* the place for the way back is there too, only nobody has to fill it in */
    struct { void *f; u64 flags; void *back; u64 mask; } was = {0}, act = {(void *)os_end_asked, 0, 0, 0};
#endif
    if (!os_call(SYS_SIGACTION, asked[i], 0, (i64)&was, 8, 0, 0) && !was.f) os_call(SYS_SIGACTION, asked[i], (i64)&act, 0, 8, 0, 0);
  }
}
static u64 os_signals; /* the same for all threads */
static const u64 os_broken = 1 << 12; /* writing to a program that does not read any more is no reason to end */
static void os_quiet(int fd) { os_control(fd, 4, 04000); os_call(SYS_SIGMASK, 0, (i64)&os_broken, (i64)&os_signals, 8, 0, 0); }
static void os_loud(void) { i64 now[2] = {0}; os_call(SYS_SIGWAIT, (i64)&os_broken, 0, (i64)now, 8, 0, 0); os_call(SYS_SIGMASK, 2, (i64)&os_signals, 0, 8, 0, 0); }
/* a stack that is as large on every machine */
static u64 os_most;
char *rt_stack(void) {
  u64 about[16] = {0}, most = 1ull << 30; /* a quarter of the memory: the program says that it is used up before the system ends it */
#if defined(__x86_64__)
  os_call(99, (i64)about, 0, 0, 0, 0, 0);
#else
  os_call(179, (i64)about, 0, 0, 0, 0, 0);
#endif
  about[4] = about[4] * (u32)about[13] / 4 & ~0xFFFFull;
  os_most = about[4] > 1 << 24 && about[4] < most ? about[4] : most;
  char *top = os_stack(os_most);
  if (!top) for (;;) os_exit(101);
  return top;
}
static void rt_trouble(int n) { static const char m[] = "program: stopped: too many nested calls\n"; rt_flush_(); os_write(2, m, sizeof m - 1); os_exit(101); }
#define TROUBLE_STACK 16384
static void rt_watch_thread(char *other) { struct { void *p; int flags; u64 n; } alt = {other, 0, TROUBLE_STACK}; os_call(SYS_SIGALTSTACK, (i64)&alt, 0, 0, 0, 0, 0); }
static void rt_watch(void) { /* touching what is below the stack ends the program with a message */
  static char other[TROUBLE_STACK] __attribute__((aligned(16)));
  rt_watch_thread(other);
#if defined(__x86_64__)
  static struct { void *f; u64 flags; void *back; u64 mask; } act = {(void *)rt_trouble, 0x0C000000, (void *)rt_trouble, 0};
#else
  static struct { void *f; u64 flags; void *back; u64 mask; } act = {(void *)rt_trouble, 0x08000000, 0, 0};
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
  rt_list *l = rt_list_new(rt_to);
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
static int os_waited(i64 child, int *how) { return waitpid((int)child, how, 1) == child; } /* 0: it still runs */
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
extern int sigaltstack(const void *, void *);
extern int sigaction(int, const void *, void *);
static void rt_trouble(int n) { static const char m[] = "program: stopped: too many nested calls\n"; rt_flush_(); os_write(2, m, sizeof m - 1); os_exit(101); }
#define TROUBLE_STACK (1 << 17)
static void rt_watch_thread(char *other) { struct { void *p; u64 n; int flags; } alt = {other, TROUBLE_STACK, 0}; sigaltstack(&alt, 0); }
static void rt_watch(void) { /* touching what is below the stack ends the program with a message. a Mac says that in two ways */
  static struct { void *f; u32 mask; int flags; } act = {(void *)rt_trouble, 0, 1};
  char *other = os_reserve(TROUBLE_STACK);
  if (!other) return;
  rt_watch_thread(other);
  sigaction(10, &act, 0);
  sigaction(11, &act, 0);
}
#endif
static i64 os_read(void *h, char *p, i64 n) { return os_some((i64)h - 1, p, n, 0); }
static void *os_open(str path, int write) { i64 fd = os_openat(path, write == 2 ? OS_APPEND_FLAGS : write ? OS_WRITE_FLAGS : 0); return fd < 0 ? 0 : (void *)(fd + 1); } /* write: 1 anew, 2 at the end */
static int os_put(void *h, const char *p, i64 n) { while (n > 0) { i64 k = os_some((i64)h - 1, (char *)p, n, 1); if (k < 0) return 0; p += k; n -= k; } return 1; }
static rt_list *rt_arguments(void) { rt_list *l = rt_list_new(rt_to); for (int i = 1; i < os_argc(); i++) { str s = {os_argv()[i], rt_cstr(os_argv()[i])}; RT_ADD(str, l, s); } return l; }
static str rt_environment(str name) { /* or null */
  for (char **e = os_env(); *e; e++) { i64 n = rt_cstr(*e); if (n > name.n && (*e)[name.n] == '=' && rt_eq((str){*e, name.n}, name)) return (str){*e + name.n + 1, n - name.n - 1}; }
  return (str){0};
}
static str rt_current_folder(void) {
  char *mark = rt_top;
  rt_need(5000);
  if (os_folder(mark, 4096) <= 0) return (str){".", 1};
  rt_top = mark + rt_cstr(mark);
  return (str){mark, rt_top - mark};
}
static i64 os_input(char *p, i64 n) { return os_read((void *)1, p, n); }
#endif
#ifdef TASKS
static void rt_away(void), rt_back(void); /* this thread waits for something outside of the program: another one can use the processor */
#else
#define rt_away()
#define rt_back()
#define rt_bind()
#endif
#ifdef STOPS /* the program has a task.stop() */
#define STOPPABLE 1
static int rt_quits(void); /* it was called for this task */
__attribute__((noreturn, cold, noinline)) static void rt_quit(void); /* whatever this task was doing, it does not go on */
#define rt_may_stop() do { if (rt_quits()) rt_quit(); } while (0) /* wherever a task may wait it can be ended, also when it does not have to wait */
static void rt_blocked(int is) { __atomic_store_n(&rt_me->blocked, is, __ATOMIC_SEQ_CST); } /* the system waits for something, and stop() wakes it up */
#if defined(_WIN32)
OS(u32) WaitForSingleObjectEx(void *, u32, int);
OS(u32) QueueUserAPC(void *, void *, u64);
OS(int) CancelSynchronousIo(void *);
OS(void *) OpenThread(u32, int, u32);
OS(u32) GetCurrentThreadId(void);
static void __stdcall os_woken(u64 none) {}
static int os_await(void *h, i64 until) { /* 0: the time is over, or stop() was called. until 0: as long as it takes */
  u32 why = 192;
  rt_blocked(1);
  while (why == 192 && !rt_quits()) {
    i64 left = until ? (until - os_clock() + 999999) / 1000000 : 0;
    why = WaitForSingleObjectEx(h, !until ? ~0u : left < 0 ? 0 : left > 1000000000 ? 1000000000 : (u32)left, 1);
  }
  rt_blocked(0);
  return !why;
}
#endif
#else
#define STOPPABLE 0
#define rt_quits() 0
#define rt_quit() ((void)0)
#define rt_may_stop()
#define rt_fleeting(place) ((void)0)
#define rt_blocked(is)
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
  rt_list *l = rt_list_new(rt_to);
  char *mark = rt_top;
  if (raw) {
    i64 head[2] = {code, out->n};
    rt_room(l, 1, 16 + out->n + err->n, "program");
    rt_copy(l->p, (char *)head, 16);
    rt_copy(l->p + 16, out->p, out->n);
    rt_copy(l->p + 16 + out->n, err->p, err->n);
    l->n = (rt_len)(u64)(16 + out->n + err->n);
    if (out->p) os_block_end(out->p, out->room);
    if (err->p) os_block_end(err->p, err->room);
    return l;
  }
  sb_int(code, 0, 0);
  str s = rt_strip_text(&l->h, sb_end(mark));
  RT_ADD(str, l, s);
  rt_top = mark;
  for (int i = 0; i < 2; i++) {
    os_pile *a = i ? err : out;
    str t = {a->n ? a->p : "", a->n};
    if (!rt_is_text(t)) t = os_other_text(t);
    else { sb_put(t.p, t.n); t = sb_end(mark); }
    s = rt_strip_text(&l->h, t);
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
  if (!os_launch(&c, program, arguments, folder, more, at, 0, ms > 0 || STOPPABLE)) return 0;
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
#ifdef STOPS
    if (!late && !os_await(wait[i], ms > 0 ? end : 0)) { late = 1; TerminateJobObject(c.job, 1); }
#else
    if (ms > 0 && !late && WaitForSingleObject(wait[i], left > 0 ? (u32)left : 0) == 258) { late = 1; TerminateJobObject(c.job, 1); }
#endif
    WaitForSingleObject(wait[i], ~0u);
    if (!i) GetExitCodeProcess(c.process, &code);
    CloseHandle(wait[i]);
  }
  if (c.job) CloseHandle(c.job);
  rt_back();
  rt_list *ran = rt_ran(late ? RT_LATE : (int)code, &out, &err, raw);
  rt_may_stop();
  return ran;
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
  if (!os_launch(&c, program, arguments, folder, more, at, 0, ms > 0 || STOPPABLE)) return 0;
  int late = 0;
  i64 end = os_clock() + ms * 1000000;
  rt_away();
  os_pile a[2] = {{0}, {0}};
  int full = !input.n;
  os_quiet(c.in);
  if (full) os_shut(&c.in);
  while (c.in >= 0 || c.out >= 0 || c.err >= 0) {
    i64 left = ms > 0 ? (end - os_clock() + 999999) / 1000000 : -1;
    if ((ms > 0 && left <= 0) || rt_quits()) { late = 1; os_kill(c.process); break; }
    if (STOPPABLE && (left < 0 || left > 100)) left = 100;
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
  if (ms > 0 || STOPPABLE) os_beside_put(c.process, 0);
  rt_back();
  rt_list *ran = rt_ran(late ? RT_LATE : how & 127 ? 128 + (how & 127) : how >> 8 & 255, &a[0], &a[1], raw);
  rt_may_stop();
  return ran;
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
#ifndef TASKS
static void rt_sleep(i64 ns) { rt_flush(); rt_pause(ns); }
#endif
#ifdef TASKS
static i64 rt_input(char *p, i64 n);
static void rt_input_begin(void), rt_input_end(void);
#else
#define rt_input os_input
#define rt_input_begin()
#define rt_input_end()
#endif
static str rt_next_line(int all) { /* without the line end. null at the end of the input, with rt_error set. all: everything that is left, as it is */
  static char in[1 << 16];
  static i64 at, end;
  static int over;
  rt_need(1);
  char *s = rt_top;
  for (int any = 0;; any = 1) {
    if (at == end) {
      end = over ? 0 : rt_input(in, sizeof in);
      at = 0;
      if (end < 0) { end = 0; return (str){0}; }
      if (!end) { over = 1; if (any || all) return sb_end(s); rt_error = 3; return (str){0}; }
    }
    i64 i = at;
    while (i < end && (all || in[i] != '\n')) i++;
    sb_put(in + at, i - at);
    at = i;
    if (i < end) { at++; if (rt_top > s && rt_top[-1] == '\r') rt_top--; return sb_end(s); }
  }
}
static str rt_read_line(int all) {
  rt_flush();
  rt_input_begin();
  str s = rt_next_line(all);
  rt_input_end();
  return s;
}
static rt_list *rt_file_read(str path) {
  rt_may_stop();
  rt_away();
  void *h = os_open(path, 0);
  if (!h) { rt_back(); return 0; }
  rt_list *l = rt_list_new(rt_to);
  for (;;) {
    if ((u64)l->cap - (u64)l->n < 1 << 12) rt_grow(l, 1, (u64)l->n + ((u64)l->n >> 1) + (1 << 16));
    i64 k = os_read(h, l->p + (u64)l->n, (i64)((u64)l->cap - (u64)l->n));
    if (k < 0) { os_close(h); rt_back(); rt_gone(l); return 0; }
    if (!k) break;
    l->n += k;
  }
  os_close(h);
  rt_back();
  return l;
}
static void os_folders(str path) { if (!rt_no_zero(path)) return; for (i64 i = 1; i < path.n; i++) if (path.p[i] == '/' && path.p[i - 1] != ':') os_make_folder((str){path.p, i}); }
static int os_save(str path, const char *p, i64 n, int how) { /* makes the folders it needs. how: 1 anew, 2 at the end */
  rt_away();
  void *h = os_open(path, how);
  if (!h && rt_error == 1) { os_folders(path); h = os_open(path, how); }
  int ok = h && os_put(h, p, n);
  if (h) os_close(h);
  rt_back();
  return ok;
}
static int rt_file_write(str path, str s, int how) { rt_may_stop(); return os_save(path, s.p, s.n, how); }
static int rt_file_write_bytes(str path, const rt_list *l) { rt_may_stop(); return os_save(path, l->p, (i64)l->n, 1); }
static rt_list *rt_file_facts(str path) { i64 a[3]; return os_facts(path, a) ? rt_list_from((char *)a, 8, 3) : 0; }
#if !defined(_WIN32)
static int os_two(str from, str to, int copy) {
  char *mark = rt_top, *a = os_path(from);
  rt_top = a + from.n + 1;
  char *b = os_path(to);
  int ok = !copy && os_try(os_rename(a, b)) >= 0;
  if (copy || (!ok && rt_error_code == 18)) { /* to another disk */
    rt_top = b + to.n + 1;
    rt_to = rt_forever;
    rt_list *l = rt_file_read(from);
    ok = l && os_save(to, l->p, (i64)l->n, 1);
    if (l) rt_gone(l);
    if (ok) os_same_rights(a, b);
    if (ok && !copy) ok = rt_file_delete(from);
  }
  rt_top = mark;
  return ok;
}
#endif
static int rt_file_two(str from, str to, int copy) { /* it is copied or moved, onto what was there. makes the folders it needs */
  rt_may_stop();
  rt_away();
  int ok = os_two(from, to, copy);
  if (!ok) {
    i64 kind = rt_file_kind(from);
    if (rt_error == 1 && kind) { os_folders(to); ok = os_two(from, to, copy); }
  }
  rt_back();
  return ok;
}

/* ---------- tasks ---------- */
#ifdef TASKS
/* A task has a heap of its own. What it is given, what it gives back and what goes through a Channel are copies, made into a heap that then
   changes its owner. So nothing but Tasks and Channels is ever seen by two tasks.

   A task is not a thread. A few threads, one for each processor, run all of them: one that waits leaves its thread, which goes on with the next one that
   is ready, and any thread may go on with it later. A new task costs little until it begins, then it gets a context: a stack, a place for text and a row
   of blocks. That stays with it until it ends.

   Who waits puts an rt_wait where the others find it, sets rt_me->waits and calls rt_rest. Whoever has what it waits for, or finds that its time is over,
   claims it with rt_claim: only the first one succeeds. Then rt_ready puts it where the threads look for work. Before it goes on, it takes its rt_wait
   out again if that is still there. So nobody can claim it for something that it waited for before */
typedef struct { u32 pieces, handles; } rt_kept; /* what is left of a heap that nobody works with */
typedef struct { int count; int task; } rt_shared; /* count: how many handles refer to it. a Channel (0), a job (1), a socket (2), a program (3) or an answer (4) */
typedef struct rt_handle { rt_obj h; rt_shared *what; u32 next, prev; } rt_handle; /* the object that stands for it in a heap */
typedef struct rt_wait { struct rt_wait *next, *before; rt_context *who; void *got; int in; } rt_wait; /* in: it is still in the list */
typedef struct { rt_wait *first, *last; } rt_line; /* they stand in a line: the first one gets the next message */
typedef struct rt_task {
  rt_shared h;
  int done;
  struct rt_task *next, *before; /* in a queue */
  struct rt_queue *in;
  rt_context *c; /* where it runs. 0: it has not begun */
  void (*f)(struct rt_task *);
  const char *where;
  rt_line waiting; /* for its end */
  rt_spin lock; /* for done and waiting. the last thing that is done with a task that ends */
  int alone, none; /* alone: nobody has it, it goes away when it is done (2: the runtime made it, nobody waits for it). none: stop() ended it, so there is no result */
#ifdef STOPS
  int stopped, ends, over; /* stop() was called, for it or for the one that started it. it is about to end: nothing stops it any more. it is not in the tree any more */
  struct rt_task *parent, *child, *left, *right; /* the one that started it, and those that it started */
#endif
#ifdef SHARES
  struct rt_family *family; /* it is a coroutine */
  struct rt_handle *handle; /* its job. what it was given and its result stand in there, or live as long */
  u32 after, age; /* the segment of the one that started it, and when that was */
  void (*rise)(struct rt_task *); /* the job lasts longer now */
  struct rt_task *newer, *older; /* in rt_h.unfinished */
#endif
  rt_heap heap; /* what it was given */
  rt_kept out; /* what its result refers to */
  u64 result[3];
  u64 given[];
} rt_task;
typedef struct rt_message { struct rt_message *next; rt_kept kept; u64 v[3]; } rt_message;
typedef struct { rt_shared h; int closed; rt_spin lock; rt_message *first, *last; rt_line waiting; } rt_channel;
typedef struct rt_queue { rt_spin lock; u32 count, taken; rt_task *first[2], *last[2]; } __attribute__((aligned(64))) rt_queue; /* 0: those that go on, 1: those that begin */
typedef struct rt_worker { /* a thread */
  rt_queue queue;
  rt_task *next; /* goes on next: it got something from the one that runs, which mostly waits soon. others take it only when it stays here for long */
  rt_task *first; /* goes on at once, see rt_turn_to */
  u32 turns, ticked; /* how many tasks it ran, and how many at the last tick */
  u32 quick; /* how often it took what it had put there soon enough itself. then it does not wake up another thread for that */
  int searching, away; /* away: it is inside of a call of the system, or only works for one task */
  void *sp, *left; /* where its own stack goes on. left: for stacks that nobody goes on with */
#if defined(STOPS) && defined(_WIN32)
  void *thread;
#endif
  os_bell bell;
  struct rt_worker *below; /* the next one that sleeps */
  rt_context *spare, *bound;
  u32 nspare, no, chance;
  u64 numbers;
  u32 seen_taken[64], seen_turns[64]; /* of the others, when it looked at them */
  rt_kept_pieces pieces[2][KEEP_SIZES];
  void *lists[2][160]; /* for a heap that is packed: all 0 in between */
} rt_worker;

#ifdef SHARES
/* world.enemy=other; the old enemy may still be in a variable of another coroutine. That one can only have it if it ran after the enemy was made. If it did,
   and the loop around all its other loops began before that, then the variable is in there and is gone with the round: see rt_way_out. So the enemy goes to a
   block for such things, and that ends when everybody who was in such a loop has ended a round. There are two blocks: one is filled while the other one waits.
   What was made before that loop, or while there was none, stays until its owner ends. */
static u32 rt_outer_loop(void) { /* the number that it got when it began, or 0 */
  u32 b = AT(NTH(rt_blocks - 1))->prev;
  if (!b) return 0;
  for (u32 out; (out = (AT(b) - 1)->prev);) b = out;
  return AT(b)->loop;
}
static void rt_older(void) { if (RARE(rt_age >= AGES)) rt_count_again(); rt_age++; }
static void rt_limbo_ends(void) {
  rt_h.busy = 1;
  rt_obj *b = AT(NTH(rt_h.limbo + !rt_h.turn));
  if (b->child) rt_end_all(b);
  rt_h.waits = rt_h.busy = 0;
}
static void rt_limbo_turns(void) { /* what is in there now waits */
  rt_h.owed = 0;
  for (rt_task *t = rt_h.unfinished; t; t = t->older) if (t->c) { t->c->owes = t->c == rt_me ? rt_outer_loop() != 0 : t->c->began != 0; rt_h.owed += (u32)t->c->owes; }
  rt_context *c = rt_h.head;
  c->owes = c == rt_me ? rt_outer_loop() != 0 : c->began != 0;
  rt_h.owed += (u32)c->owes;
  rt_h.waits = 1;
  rt_h.turn = !rt_h.turn;
  rt_h.count = 0;
}
static void rt_paid(rt_context *c) {
  if (!c->owes) return;
  c->owes = 0;
  if (!--rt_h.owed && rt_h.waits && !rt_h.busy) rt_limbo_ends();
}
__attribute__((noinline)) static void rt_passes(void) {
  rt_context *c = rt_me;
  if (!c->family) return;
  rt_paid(c);
  if (rt_h.live || rt_h.busy) return;
  if (rt_h.count) { if (rt_h.waits) rt_limbo_ends(); rt_limbo_turns(); rt_paid(c); }
}
static rt_obj *rt_way_shared(rt_obj *o, u32 birth, u32 home) {
  rt_context *c = rt_me;
  if (AT(home)->loop == LIMBO) return AT(home);
  if (rt_h.live > 256) return AT(home); /* it would take long to ask them all */
#if defined(ENDS) || defined(BORN)
  if (o->child && o->kind != TEXT && o->kind != IN_STRIP) EACH(x, o) { u32 b = x->kind == TEXT ? x->birth : x->born; if (b < birth) birth = b; }
#endif
  if (rt_h.counted != rt_age) { /* the others do not run now, so this is right until rt_age changes */
    u32 old = 0, seen = 0;
    for (rt_task *t = rt_h.unfinished; t; t = t->older) {
      rt_context *x = t->c;
      if (x == c) continue;
      u32 last = x ? x->last : t->age, began = x ? x->began : 0;
      if (last > seen) seen = last;
      if ((began ? began : last) > old) old = began ? began : last;
    }
    if (rt_h.head != c) { rt_context *x = rt_h.head; if (x->last > seen) seen = x->last; if ((x->began ? x->began : x->last) > old) old = x->began ? x->began : x->last; }
    rt_h.old = old;
    rt_h.seen = seen;
    rt_h.counted = rt_age;
  }
  u32 mine = rt_outer_loop();
  if (birth <= rt_h.old || !mine || birth < mine) return AT(home);
  if (birth > rt_h.seen) { /* nobody else ran since it was made */
    u32 round = AT(NTH(rt_blocks - 1))->prev;
    while (AT(round)->loop > birth) round = (AT(round) - 1)->prev;
    return AT(round > home || home >= NTH(rt_blocks_end) ? round : home);
  }
  if (!rt_h.limbo) {
    u32 seg = 0;
    os_lock(&rt_memory);
    for (u32 i = SEGMENTS - LIMBOS; i < SEGMENTS && !seg; i++) if (!(rt_segments[i / 64] >> i % 64 & 1)) { rt_segments[i / 64] |= 1ull << i % 64; seg = i + 1; }
    os_unlock(&rt_memory);
    if (!seg) return AT(home);
    if (!rt_segment_usable[seg - 1]) { if (!os_commit(SEGMENT_AT(seg), 4096)) rt_stop("program", "out of memory"); rt_segment_usable[seg - 1] = 4096; }
    rt_h.limbo = (u32)(((u64)(SEGMENT_AT(seg) - rt_region[1]) + sizeof(rt_obj) - 1) / sizeof(rt_obj));
    for (u32 i = 0; i < 2; i++) *AT(NTH(rt_h.limbo + i)) = (rt_obj){.kind = BLOCK, .depth = NTH(rt_h.limbo + i), .loop = LIMBO};
  }
  if (rt_h.count >= 64 && !rt_h.waits && !rt_h.busy) rt_limbo_turns();
  rt_h.count++;
  return AT(NTH(rt_h.limbo + rt_h.turn));
}
/* A task and the coroutines that it and they started: they share its objects, and one of them runs at a time, always in the same thread. When it waits,
   the next one that is ready goes on. rt_h goes from hand to hand */
typedef struct rt_family {
  rt_heap heap; /* while none of them runs, or is about to */
  rt_spin lock;
  int runs;
  rt_task *first, *last; /* they are ready */
  rt_obj *forever;
  struct rt_worker *on;
} rt_family;
static rt_task *rt_family_next(rt_family *f) {
  rt_hold_on(&f->lock);
  rt_task *t = f->first;
  if (t) { f->first = t->next; if (!f->first) f->last = 0; } else f->runs = 0;
  rt_let_go(&f->lock);
  return t;
}
static int rt_family_in(rt_family *f, rt_task *t) { /* 1: nobody runs, so the thread has to be told */
  rt_hold_on(&f->lock);
  int was = f->runs;
  f->runs = 1;
  t->next = 0;
  if (f->last) f->last->next = t; else f->first = t;
  f->last = t;
  rt_let_go(&f->lock);
  return !was;
}
#endif
static os_mutex rt_lock = OS_MUTEX; /* for the threads that sleep, and how many do not */
static rt_worker *rt_sleeping;
#define WORKERS (1u << 16)
static rt_worker **rt_workers;
static int rt_nworkers;
static rt_queue rt_common; /* for those that got ready without a thread: their time was over, or the network has something */
static int rt_active = 1, rt_searching, rt_limit, rt_more; /* threads that work, those of them that look for work, how many may work, and how many more because all of them are busy for long */
static int rt_outside, rt_outer; /* threads inside of a call of the system. tasks that wait for something outside of the program: a time, the network */
static int rt_alone, rt_alone_ends; /* how many tasks nobody has. the program is at its end and waits for them */
static rt_context *rt_free_contexts;
static u32 rt_nfree;

static rt_kept_pieces *rt_pieces_here(int obj, int size) { return &rt_me->on->pieces[obj][size]; }
static void *rt_shared_new(u64 n) { any64 *p = (any64 *)PIECE_AT(0, rt_piece_take(0, rt_piece_for(n))); for (u64 i = 0; i < (n + 7) / 8; i++) p[i] = 0; return p; }
static void rt_shared_end(void *p) { rt_pieces_end((u32)((u64)((char *)p - bf_base) / PIECE) + 1); }

/* lists of those that wait. under the lock of what they wait for */
static void rt_line_in(rt_line *l, rt_wait *w) { w->next = 0; w->before = l->last; if (l->last) l->last->next = w; else l->first = w; l->last = w; w->in = 1; }
static void rt_line_out(rt_line *l, rt_wait *w) { if (!w->in) return; if (w->before) w->before->next = w->next; else l->first = w->next; if (w->next) w->next->before = w->before; else l->last = w->before; w->in = 0; }

/* queues */
static void rt_queue_in(rt_queue *q, rt_task *t, int begins) {
  rt_hold_on(&q->lock);
  t->next = 0;
  t->before = q->last[begins];
  if (t->before) t->before->next = t; else q->first[begins] = t;
  q->last[begins] = t;
  __atomic_store_n(&t->in, q, __ATOMIC_RELEASE);
  __atomic_store_n(&q->count, q->count + 1, __ATOMIC_RELAXED);
  rt_let_go(&q->lock);
}
static void rt_queue_out(rt_queue *q, rt_task *t, int begins) { /* under q->lock */
  if (t->before) t->before->next = t->next; else q->first[begins] = t->next;
  if (t->next) t->next->before = t->before; else q->last[begins] = t->before;
  __atomic_store_n(&t->in, 0, __ATOMIC_RELAXED);
  __atomic_store_n(&q->count, q->count - 1, __ATOMIC_RELAXED);
  __atomic_store_n(&q->taken, q->taken + 1, __ATOMIC_RELAXED);
}
static rt_task *rt_queue_take(rt_queue *q) { /* what goes on comes before what begins, but not always */
  if (!__atomic_load_n(&q->count, __ATOMIC_RELAXED)) return 0;
  rt_hold_on(&q->lock);
  int begins = !q->first[0] || (q->taken % 16 == 15 && q->first[1]);
  rt_task *t = q->first[begins];
  if (t) rt_queue_out(q, t, begins);
  rt_let_go(&q->lock);
  return t;
}
static int rt_unqueue(rt_task *t) { /* it is ready: the one that calls this goes on with it now. 0: another one does, or it waits */
  rt_queue *q = __atomic_load_n(&t->in, __ATOMIC_ACQUIRE);
  if (!q) return 0;
  rt_hold_on(&q->lock);
  int ok = t->in == q;
  if (ok) rt_queue_out(q, t, !t->c);
  rt_let_go(&q->lock);
  if (ok && q == &rt_me->on->queue) rt_me->on->quick++;
  return ok;
}
static int rt_steal(rt_worker *w, rt_worker *from) { /* half of what another thread has */
  rt_task *got = 0, *last = 0;
  int n = 0;
  from->quick = 0;
  rt_hold_on(&from->queue.lock);
  for (int most = (int)(from->queue.count + 1) / 2, b = 0; b < 2; b++) while (n < most && n < 32 && from->queue.first[b]) {
    rt_task *t = from->queue.first[b];
    rt_queue_out(&from->queue, t, b);
    t->next = 0;
    if (last) last->next = t; else got = t;
    last = t;
    n++;
  }
  rt_let_go(&from->queue.lock);
  for (rt_task *t = got, *next; t; t = next) { next = t->next; rt_queue_in(&w->queue, t, !t->c); }
  return n;
}
static rt_task *rt_next_of(rt_worker *w) { return __atomic_load_n(&w->next, __ATOMIC_RELAXED) ? __atomic_exchange_n(&w->next, 0, __ATOMIC_ACQ_REL) : 0; }
static int rt_too_many(void) { return RARE(__atomic_load_n(&rt_active, __ATOMIC_RELAXED) > rt_limit + __atomic_load_n(&rt_more, __ATOMIC_RELAXED)); }
static rt_task *rt_search(rt_worker *w, int round);
static rt_task *rt_at_hand(rt_worker *w) { /* the next one for this thread, without a long search */
  u32 turn = w->turns;
  rt_task *t = 0;
  if (rt_too_many()) return 0;
  __atomic_store_n(&w->turns, turn + 1, __ATOMIC_RELAXED);
  if (turn % 64 == 63 && (t = turn % 1024 == 1023 ? rt_search(w, 1) : rt_queue_take(&rt_common))) return t; /* nobody is forgotten */
  if (turn % 64 != 31 && (t = rt_next_of(w))) { w->quick++; return t; }
  if ((t = rt_queue_take(&w->queue)) || (t = rt_next_of(w))) return t;
  return rt_queue_take(&rt_common);
}
static int rt_any_work(void) {
  if (__atomic_load_n(&rt_common.count, __ATOMIC_RELAXED)) return 1;
  for (int i = 0, n = __atomic_load_n(&rt_nworkers, __ATOMIC_ACQUIRE); i < n; i++) if (__atomic_load_n(&rt_workers[i]->queue.count, __ATOMIC_RELAXED) || __atomic_load_n(&rt_workers[i]->next, __ATOMIC_RELAXED)) return 1;
  return 0;
}
static rt_task *rt_search(rt_worker *w, int round) { /* at the others. what has just been put there is mostly wanted by its own thread: it is taken when nothing happened there since the last round */
  rt_task *t = rt_queue_take(&rt_common);
  if (t) return t;
  int n = __atomic_load_n(&rt_nworkers, __ATOMIC_ACQUIRE);
  w->chance = w->chance * 5 + 1;
  for (int i = 0, k = (int)(w->chance % (u32)n); i < n; i++, k = k + 1 == n ? 0 : k + 1) {
    rt_worker *from = rt_workers[k];
    if (from == w) continue;
    int away = __atomic_load_n(&from->away, __ATOMIC_RELAXED);
    u32 has = __atomic_load_n(&from->queue.count, __ATOMIC_RELAXED), taken = __atomic_load_n(&from->queue.taken, __ATOMIC_RELAXED);
    int still = away || (round && w->seen_taken[k & 63] == taken);
    w->seen_taken[k & 63] = taken;
    if (has && (has > 1 || still) && rt_steal(w, from)) return rt_queue_take(&w->queue);
    if (round & 3 && !away) continue;
    u32 turns = __atomic_load_n(&from->turns, __ATOMIC_RELAXED);
    still = away || (round && w->seen_turns[k & 63] == turns);
    w->seen_turns[k & 63] = turns;
    if (still && (t = rt_next_of(from))) { from->quick = 0; return t; }
  }
  return 0;
}

/* threads */
static void rt_work(void *w);
static rt_worker *rt_worker_new(void) {
  rt_worker *w = (rt_worker *)os_block(sizeof *w + 63 & ~63ull);
  if (!w) rt_stop("program", "out of memory");
  *w = (rt_worker){.bell = OS_BELL, .searching = 1};
  os_lock(&rt_lock);
  if (rt_nworkers == WORKERS || !os_commit((char *)&rt_workers[rt_nworkers], sizeof *rt_workers)) rt_stop("program", "the system cannot start more threads");
  w->no = w->chance = (u32)rt_nworkers;
  rt_workers[rt_nworkers] = w;
  __atomic_store_n(&rt_nworkers, rt_nworkers + 1, __ATOMIC_RELEASE);
  os_unlock(&rt_lock);
  return w;
}
__attribute__((noinline)) static void rt_call_one(void) {
  os_lock(&rt_lock);
  rt_worker *w = 0;
  int calls = !rt_searching && rt_active < rt_limit + rt_more;
  if (calls) {
    __atomic_store_n(&rt_active, rt_active + 1, __ATOMIC_SEQ_CST);
    __atomic_add_fetch(&rt_searching, 1, __ATOMIC_SEQ_CST); /* others count themselves without the lock */
    if ((w = rt_sleeping)) { rt_sleeping = w->below; w->searching = 1; w->bell.ready = 1; }
  }
  os_unlock(&rt_lock);
  if (w) os_wake(&w->bell);
  else if (calls && !os_thread(rt_work, rt_worker_new())) rt_stop("program", "the system cannot start more threads");
}
static inline void rt_call(void) { /* there is something to do: a thread that sleeps should come, if none is looking for work already */
  __atomic_thread_fence(__ATOMIC_SEQ_CST);
  if (!__atomic_load_n(&rt_searching, __ATOMIC_RELAXED) && __atomic_load_n(&rt_active, __ATOMIC_RELAXED) < rt_limit + __atomic_load_n(&rt_more, __ATOMIC_RELAXED)) rt_call_one();
}
static int rt_watched; /* the clock looks every 2 ms if something that is ready waits for a thread */
static void rt_watch_now(void);
static inline void rt_look_after(void) { if (RARE(!__atomic_load_n(&rt_watched, __ATOMIC_RELAXED))) rt_watch_now(); }
static inline void rt_offer(rt_worker *w) { /* w put something there that it mostly takes soon itself */
  if (w->quick < 4) rt_call();
  rt_look_after();
}
static void rt_found(rt_worker *w) { /* it does not search any more */
  if (!w->searching) return;
  w->searching = 0;
  if (!__atomic_sub_fetch(&rt_searching, 1, __ATOMIC_SEQ_CST) && rt_any_work()) rt_call();
}
static void rt_stuck(void) { /* nothing runs and nothing ever will */
  static char all[2048];
  i64 n = 0;
  int count = 0, receives = 0;
  const char *seen[8], *s = "everything waits, so nothing can go on: ";
  while (*s) all[n++] = *s++;
  for (u32 i = 0; i < rt_ncontexts; i++) { /* the first task first. it always waits here */
    rt_context *c = &rt_contexts[i];
    int known = !c->waits;
    if (known) continue;
    receives |= c->what[0] == 'r';
    for (int i = 0; i < count; i++) known |= seen[i] == c->where;
    if (known || count == 8) continue;
    seen[count++] = c->where;
    if (count > 1) for (s = ", "; *s;) all[n++] = *s++;
    for (s = c->what; *s;) all[n++] = *s++;
    for (s = " at "; *s;) all[n++] = *s++;
    for (s = c->where; *s && n < 1900;) all[n++] = *s++;
  }
  if (receives) for (s = ". when nothing more is sent, close() ends receive() and for"; *s;) all[n++] = *s++;
  all[n] = 0;
  rt_stop(rt_contexts[0].where, all);
}
static void rt_maybe_stuck(void) { if (!rt_active && !rt_outside && !__atomic_load_n(&rt_outer, __ATOMIC_SEQ_CST) && !rt_any_work()) rt_stuck(); } /* under rt_lock */
static rt_task *rt_next_task(rt_worker *w) { /* the next one for this thread. it sleeps until there is one */
  for (rt_task *t;;) {
    if (rt_too_many()) for (;;) { /* another thread takes what is here */
      if (!(t = rt_queue_take(&w->queue)) && !(t = rt_next_of(w))) break;
      rt_queue_in(&rt_common, t, !t->c);
    } else {
      if ((t = rt_at_hand(w))) { rt_found(w); return t; }
      if (!w->searching && 2 * __atomic_load_n(&rt_searching, __ATOMIC_RELAXED) < __atomic_load_n(&rt_active, __ATOMIC_RELAXED)) { w->searching = 1; __atomic_add_fetch(&rt_searching, 1, __ATOMIC_SEQ_CST); }
      if (w->searching) for (int round = 0; round < 40; round++) {
        if ((t = rt_search(w, round))) { rt_found(w); return t; }
        for (int i = 0; i < 16; i++) os_relax();
      }
    }
    os_lock(&rt_lock);
    if (w->searching) { w->searching = 0; __atomic_sub_fetch(&rt_searching, 1, __ATOMIC_SEQ_CST); }
    __atomic_store_n(&rt_active, rt_active - 1, __ATOMIC_SEQ_CST);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    if (rt_active < rt_limit + rt_more && rt_any_work()) { /* it came at the last moment */
      __atomic_store_n(&rt_active, rt_active + 1, __ATOMIC_SEQ_CST);
      if (!rt_searching) { w->searching = 1; __atomic_add_fetch(&rt_searching, 1, __ATOMIC_SEQ_CST); }
      os_unlock(&rt_lock);
      os_relax();
      continue;
    }
    rt_maybe_stuck();
    w->below = rt_sleeping;
    rt_sleeping = w;
    os_sleep(&w->bell, &rt_lock); /* the one that wakes it has counted it already */
    os_unlock(&rt_lock);
  }
}

/* contexts */
static void rt_begun(void);
static void rt_context_open(rt_context *c) { /* its memory. most tasks need three pages: the end of the stack with the LOCAL variables and the first text, the first blocks, and one that makes the stack grow */
  char *top = c->cell + STACK_TOP;
  if (!os_cell_open(top + OWNS + 512 - 4096, c->cell + CELL / 2) || !os_commit(c->row, 4096)) rt_stop("program", "out of memory: too many tasks wait");
  os_lock(&rt_memory);
  c->row_usable = c->row + 4096;
  os_unlock(&rt_memory);
  rt_me_at(c->cell, c);
  rt_text_at(c->cell, top + OWNS, c->cell + CELL, (c - rt_contexts < 1024 ? 1ull << 30 : CELL / 2) - 4096);
}
static char *rt_cells(u32 no) { /* addresses for the stack of a context, and for its text behind it. the first 1,024 have room for 1 GB of text, all others for 256 MB */
  static char *from;
  static u32 first, end; /* those that have a place in from.. */
  u32 step = no < 1024 ? 4 : 1;
  while (no >= end) {
    u64 n = no < 1024 ? 4096 : 2048; /* Windows is slow at finding addresses when many are taken */
    for (from = 0; n >= 64 && !(from = os_reserve((n + 2) * CELL)); n /= 4) {} /* some systems have only 512 GB */
    if (!from) rt_stop("program", "out of memory: too many tasks wait");
    from = (char *)(((u64)from + CELL - 1) & ~(CELL - 1));
    first = no;
    end = no + (u32)n / step;
    if (no < 1024 && end > 1024) end = 1024;
  }
  return from + (u64)(no - first) * step * CELL;
}
static rt_context *rt_context_new(void) {
  os_lock(&rt_memory);
  rt_context *c = rt_free_contexts;
  if (c) { rt_free_contexts = c->next; rt_nfree--; }
  else {
    u32 no = rt_ncontexts;
    if (no == rt_contexts_usable) {
      if (no == CONTEXTS || !os_commit((char *)&rt_contexts[no], 512 * sizeof *c)) rt_stop("program", "too many tasks wait at once");
      rt_contexts_usable += 512;
    }
    c = &rt_contexts[no];
    c->cell = rt_cells(no);
    if (!rt_row_new(c)) rt_stop("program", "out of memory: too many tasks wait");
    __atomic_store_n(&rt_ncontexts, no + 1, __ATOMIC_RELEASE);
  }
  os_unlock(&rt_memory);
  if (!c->row_usable) rt_context_open(c);
  return c;
}
static void rt_context_close(rt_context *c) { /* its memory goes back to the system. its place stays */
  u64 text = rt_text_after(c->cell);
  os_lock(&rt_memory);
  u64 row = (u64)(c->row_usable - c->row);
  c->row_usable = 0;
  os_unlock(&rt_memory);
  os_forget(c->row, row);
  os_stack_forget(c->cell + CELL, c->cell + CELL / 2);
  os_forget(c->cell + CELL, text);
}
static void rt_context_free(rt_worker *w, rt_context *c) { /* a thread keeps a few, all threads together 256 more */
  c->next = w->spare;
  w->spare = c;
  if (++w->nspare < 16) return;
  rt_context *more = 0;
  os_lock(&rt_memory);
  for (; w->nspare > 8; w->nspare--) {
    rt_context *o = c->next; /* c itself still runs */
    c->next = o->next;
    if (rt_nfree >= 256) { o->next = more; more = o; }
    else { o->next = rt_free_contexts; rt_free_contexts = o; rt_nfree++; }
  }
  os_unlock(&rt_memory);
  if (!more) return;
  rt_context *last = more;
  for (rt_context *o = more; o; o = o->next) { rt_context_close(o); last = o; }
  os_lock(&rt_memory);
  last->next = rt_free_contexts;
  rt_free_contexts = more;
  os_unlock(&rt_memory);
}

static void rt_turn_to(rt_worker *w, void **from, rt_task *t) { /* this thread goes on with t, or looks for something to do */
  void *to = w->sp;
  if (t) {
    rt_context *c = t->c;
    if (!c) { /* it begins */
      if ((c = w->spare)) { w->spare = c->next; w->nspare--; } else c = rt_context_new();
      c->task = t;
#ifdef SHARES
      c->family = t->family;
#endif
      __atomic_store_n(&t->c, c, __ATOMIC_SEQ_CST);
      to = os_first(c->cell + STACK_TOP, c->cell + (c == rt_contexts ? 0 : CELL / 2), rt_begun);
    } else for (int i = 0; !(to = __atomic_load_n(&c->sp, __ATOMIC_ACQUIRE)); i++) { /* the thread that it waited in is about to leave it */
      if (i < 100) os_relax();
      else if (from != &w->sp) { /* that thread may wait in the same way for the task that this one leaves: leave it first */
        w->first = t;
        rt_switch(from, w->sp);
        return;
      } else if (i < 500) os_relax();
      else os_yield();
    }
    c->sp = 0;
    c->on = w;
  }
  rt_switch(from, to);
}
static void rt_work(void *with) { /* a thread. it does not use anything that is LOCAL: that belongs to tasks */
  rt_worker *w = with;
#if defined(_WIN32)
  if (w->no) os_stack_room();
#else
  char *other = w->no ? os_reserve(TROUBLE_STACK) : 0;
  if (other) rt_watch_thread(other);
#endif
#if defined(STOPS) && defined(_WIN32)
  w->thread = OpenThread(0x1FFFFF, 0, GetCurrentThreadId());
#endif
  for (;;) {
    rt_task *t = w->first;
    w->first = 0;
    rt_turn_to(w, &w->sp, t ? t : rt_next_task(w));
    while (w->bound && !w->first) { /* it only works for one task, and that one waits */
      rt_context *c = w->bound;
      os_lock(&rt_lock);
      __atomic_store_n(&w->away, 1, __ATOMIC_RELAXED);
      __atomic_store_n(&rt_active, rt_active - 1, __ATOMIC_SEQ_CST);
      rt_maybe_stuck();
      os_unlock(&rt_lock);
      if (rt_any_work()) rt_call();
      os_lock(&rt_lock);
      os_sleep(&w->bell, &rt_lock);
      os_unlock(&rt_lock);
      __atomic_store_n(&w->away, 0, __ATOMIC_RELAXED);
#ifdef SHARES
      rt_task *next = c->family ? rt_family_next(c->family) : c->task;
      if (next) rt_turn_to(w, &w->sp, next);
#else
      rt_turn_to(w, &w->sp, c->task);
#endif
    }
  }
}

/* waiting */
static void rt_clock_in(rt_context *c, i64 until), rt_clock_out(rt_context *c);
static int rt_claim(rt_context *c, int why) { /* c goes on because of this. 0: it does so already */
  int was = __atomic_load_n(&c->waits, __ATOMIC_ACQUIRE);
  while (was && !(was == 2 && why == 2)) if (__atomic_compare_exchange_n(&c->waits, &was, 0, 0, __ATOMIC_SEQ_CST, __ATOMIC_ACQUIRE)) { c->why = why; return 1; }
  return 0;
}
static void rt_ring(rt_worker *w) { /* it only works for one task, and that can go on */
  os_lock(&rt_lock);
  __atomic_store_n(&rt_active, rt_active + 1, __ATOMIC_SEQ_CST);
  w->bell.ready = 1;
  os_unlock(&rt_lock);
  os_wake(&w->bell);
}
static void rt_ready(rt_worker *w, rt_context *c) { /* after it was claimed. w: this thread, or 0 */
#ifdef SHARES
  if (c->family) {
    if (rt_family_in(c->family, c->task)) rt_ring(c->family->on);
    return;
  }
#endif
  if (c->bound) { rt_ring(c->bound); return; }
  if (w && !__atomic_load_n(&w->next, __ATOMIC_RELAXED)) { __atomic_store_n(&w->next, c->task, __ATOMIC_RELEASE); rt_offer(w); return; }
  rt_queue_in(w ? &w->queue : &rt_common, c->task, 0);
  rt_call();
  rt_look_after();
}
static void rt_will_wait(const char *where, const char *what, int how) { /* how: 1, or 2 when not even stop() ends it. from here on it can be claimed */
  rt_context *c = rt_me;
  c->where = where;
  c->what = what;
  c->why = 0;
#ifdef STOPS
  if (c->task->ends) how = 2;
#endif
  __atomic_store_n(&c->waits, how, __ATOMIC_SEQ_CST);
}
static int rt_rest(rt_task *first, i64 until) { /* after rt_will_wait: until it is claimed, or until this time (0: as long as it takes). gives why. first: it goes on instead, if there is one */
  rt_context *c = rt_me;
  rt_worker *w = c->on;
#ifdef STOPS
  if (__atomic_load_n(&c->task->stopped, __ATOMIC_SEQ_CST) && rt_claim(c, 2)) { if (first) { rt_queue_in(&w->queue, first, !first->c); rt_call(); } return 2; }
#endif
  if (until) { __atomic_add_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST); rt_clock_in(c, until); }
#ifdef SHARES
  if (c->family) {
    rt_family *f = c->family;
    if (first) { rt_queue_in(&w->queue, first, !first->c); rt_call(); }
    c->last = rt_age;
    c->began = rt_outer_loop();
    f->heap = rt_h;
    rt_task *next = rt_family_next(f);
    if (next != c->task) rt_turn_to(w, &c->sp, next);
    rt_h = f->heap;
    rt_older();
  } else
#endif
  if (c->bound) { if (first) { rt_queue_in(&w->queue, first, !first->c); rt_call(); } rt_turn_to(w, &c->sp, 0); }
  else if (!first && (first = rt_at_hand(w)) == c->task) {} /* it is ready again already */
  else rt_turn_to(w, &c->sp, first);
  if (until) { rt_clock_out(c); __atomic_sub_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST); }
  return c->why;
}
static void rt_away(void) { /* this thread waits for something outside of the program: another one can use the processor */
  rt_worker *w = rt_me->on;
  if (rt_me->away++) return;
  os_lock(&rt_lock);
  __atomic_store_n(&w->away, 1, __ATOMIC_RELAXED);
  __atomic_store_n(&rt_active, rt_active - 1, __ATOMIC_SEQ_CST);
  rt_outside++;
  os_unlock(&rt_lock);
  if (rt_any_work()) rt_call();
}
static void rt_back(void) {
  if (--rt_me->away) return;
  os_lock(&rt_lock);
  __atomic_store_n(&rt_active, rt_active + 1, __ATOMIC_SEQ_CST);
  rt_outside--;
  os_unlock(&rt_lock);
  __atomic_store_n(&rt_me->on->away, 0, __ATOMIC_RELAXED);
}
static inline void rt_bind(void) { /* a C function is called: it may keep something for this thread, like a window. so this task stays in it from now on */
  rt_context *c = rt_me;
#ifdef SHARES
  if (c->family) return;
#endif
  if (RARE(!c->bound)) { c->bound = c->on; c->on->bound = c; }
}

/* the time. one thread sleeps until the next task wants to go on */
static struct { os_mutex lock; os_alarm alarm; int runs; u32 n; i64 next; rt_context **heap; } rt_clock = {.lock = OS_MUTEX}; /* heap[1] is the first one. each one is not later than the two at twice its place */
static void rt_clock_put(rt_context *c, u32 i) { rt_clock.heap[i] = c; c->clock = i; }
static void rt_clock_move(rt_context *c, u32 i) { /* c gets the place i, or one near it */
  for (; i > 1 && rt_clock.heap[i / 2]->until > c->until; i /= 2) rt_clock_put(rt_clock.heap[i / 2], i);
  for (u32 k; (k = i * 2) <= rt_clock.n; i = k) {
    if (k < rt_clock.n && rt_clock.heap[k + 1]->until < rt_clock.heap[k]->until) k++;
    if (rt_clock.heap[k]->until >= c->until) break;
    rt_clock_put(rt_clock.heap[k], i);
  }
  rt_clock_put(c, i);
}
static void rt_clock_drop(rt_context *c) { /* under its lock */
  u32 i = c->clock;
  if (!i) return;
  rt_context *last = rt_clock.heap[rt_clock.n--];
  c->clock = 0;
  if (last != c) rt_clock_move(last, i);
}
#define NEVER 0x7FFFFFFFFFFFFFFFll
static void rt_tick(void) { /* what is ready and has waited for 2 ms gets a thread. what has begun gets one even if as many as there are processors work already: the system shares the processors between them */
  static u32 seen;
  static int quiet;
  int any = 0, begun = 0;
  for (int i = 0, n = __atomic_load_n(&rt_nworkers, __ATOMIC_ACQUIRE); i <= n; i++) {
    rt_worker *w = i ? rt_workers[i - 1] : 0;
    rt_queue *q = w ? &w->queue : &rt_common;
    u32 now = __atomic_load_n(w ? &w->turns : &q->taken, __ATOMIC_RELAXED), *was = w ? &w->ticked : &seen;
    int goes_on = __atomic_load_n(&q->first[0], __ATOMIC_RELAXED) || (w && __atomic_load_n(&w->next, __ATOMIC_RELAXED));
    if (now == *was && (goes_on || __atomic_load_n(&q->first[1], __ATOMIC_RELAXED))) { any = 1; begun |= goes_on; if (w) w->quick = 0; }
    *was = now;
  }
  if (any) quiet = 0;
  else if (++quiet > 10) { quiet = 0; __atomic_store_n(&rt_more, 0, __ATOMIC_RELAXED); __atomic_store_n(&rt_watched, 0, __ATOMIC_SEQ_CST); return; }
  int over = __atomic_load_n(&rt_active, __ATOMIC_RELAXED) - rt_limit;
  if (begun && over >= rt_more && over < 256) __atomic_store_n(&rt_more, over + 1, __ATOMIC_SEQ_CST);
  if (any) rt_call();
}
static void rt_clock_work(void *none) {
  (void)none;
  i64 tick = 0;
  os_lock(&rt_clock.lock);
  for (;;) {
    i64 now = os_clock();
    while (rt_clock.n && rt_clock.heap[1]->until <= now) { rt_context *c = rt_clock.heap[1]; rt_clock_drop(c); if (rt_claim(c, 1)) { os_unlock(&rt_clock.lock); rt_ready(0, c); os_lock(&rt_clock.lock); } }
    rt_clock.next = rt_clock.n ? rt_clock.heap[1]->until : NEVER;
    if (__atomic_load_n(&rt_watched, __ATOMIC_SEQ_CST)) {
      if (now >= tick) { rt_tick(); tick = now + 2000000; }
      if (tick < rt_clock.next) rt_clock.next = tick;
    }
    os_alarm_wait(&rt_clock.alarm, &rt_clock.lock, rt_clock.next == NEVER ? -1 : rt_clock.next - now);
  }
}
static void rt_clock_begin(void) { /* under its lock */
  if (rt_clock.runs) return;
  rt_clock.runs = 1;
  rt_clock.next = NEVER;
  os_alarm_begin(&rt_clock.alarm);
  if (!(rt_clock.heap = (rt_context **)os_block((CONTEXTS + 2) * 8)) || !os_thread(rt_clock_work, 0)) rt_stop("program", "the system cannot start more threads");
}
static void rt_clock_in(rt_context *c, i64 until) {
  os_lock(&rt_clock.lock);
  rt_clock_begin();
  c->until = until;
  rt_clock_move(c, ++rt_clock.n);
  int sooner = until < rt_clock.next;
  if (sooner) { rt_clock.next = until; os_alarm_ring(&rt_clock.alarm); }
  os_unlock(&rt_clock.lock);
}
static void rt_clock_out(rt_context *c) {
  os_lock(&rt_clock.lock);
  rt_clock_drop(c);
  os_unlock(&rt_clock.lock);
}
__attribute__((noinline)) static void rt_watch_now(void) {
  if (__atomic_exchange_n(&rt_watched, 1, __ATOMIC_SEQ_CST)) return;
  os_lock(&rt_clock.lock);
  rt_clock_begin();
  os_alarm_ring(&rt_clock.alarm);
  os_unlock(&rt_clock.lock);
}

/* a task begins and ends */
static void rt_let_all(rt_kept k);
#ifdef STOPS
static rt_spin rt_tree;
static void rt_tree_in(rt_task *t) {
  rt_task *p = rt_me->task;
  rt_hold_on(&rt_tree);
  t->parent = p;
  t->right = p->child;
  if (t->right) t->right->left = t;
  p->child = t;
  t->stopped = p->stopped;
  rt_let_go(&rt_tree);
}
static void rt_tree_out(rt_task *t) { /* what it started and did not wait for belongs to the one above it now */
  if (!t->parent) return;
  rt_hold_on(&rt_tree);
  rt_task *p = t->parent; /* the one that started t may have ended */
  if (t->left) t->left->right = t->right; else p->child = t->right;
  if (t->right) t->right->left = t->left;
  for (rt_task *c = t->child, *next; c; c = next) {
    next = c->right;
    c->parent = p;
    c->left = 0;
    c->right = p->child;
    if (c->right) c->right->left = c;
    p->child = c;
  }
  t->over = 1;
  rt_let_go(&rt_tree);
}
#else
#define rt_tree_in(t)
#define rt_tree_out(t)
#endif
static void rt_task_begins(rt_context *c, rt_task *t) { /* what is LOCAL */
  static void *lists[2][160]; /* of main */
  rt_worker *w = c->on;
  int first = c == rt_contexts;
  rt_top = rt_base;
  rt_number = (u64)w->no << 40 | ++w->numbers;
  rt_h = t->heap;
  rt_h.free = first ? lists : (void *(*)[160])c->row;
  rt_blocks = first ? FIRST_BLOCK : (u32)(((u64)(c->row - rt_region[1]) + LISTS + sizeof(rt_obj) - 1) / sizeof(rt_obj));
  rt_blocks_end = first ? BLOCKS : (u32)((u64)(c->row_usable - rt_region[1]) / sizeof(rt_obj));
#ifdef SHARES
  c->seg = t->family ? rt_segment_take(t->after) : 0;
  if (c->seg) {
    rt_h = t->family->heap;
    rt_blocks = (u32)(((u64)(SEGMENT_AT(c->seg) - rt_region[1]) + sizeof(rt_obj) - 1) / sizeof(rt_obj));
    rt_blocks_end = (u32)((u64)(SEGMENT_AT(c->seg) + rt_segment_usable[c->seg - 1] - rt_region[1]) / sizeof(rt_obj));
  }
#endif
  rt_blocks_from = rt_blocks++;
  rt_forever = AT(NTH(rt_blocks_from));
  *rt_forever = (rt_obj){.kind = BLOCK};
#ifdef SHARES
  if (c->seg) { rt_older(); c->owes = 0; rt_forever->depth = NTH(rt_blocks_from); rt_forever = t->family->forever; }
#endif
  rt_to = 0;
  rt_abroad = 0;
  rt_pairs = (rt_copies){0};
  rt_deep = rt_steps = rt_hash_deep = rt_hash_left = rt_show_deep = rt_json_deep = rt_refused = 0;
  rt_error = rt_error_code = 0;
}
#define KEEPS (64ull << 10) /* what a stack, a text or a row of blocks keeps for the next task when it was much longer */
static void rt_shorter(rt_context *c) { /* a task that needed much gives it back */
  if ((u64)(rt_end - rt_base) > 4 * KEEPS && c != rt_contexts) {
    char *from = (char *)(((u64)rt_base + 2 * KEEPS - 1) & ~(KEEPS - 1)), *end = rt_end;
    rt_end = from;
    os_forget(from, (u64)(end - from));
  }
  if ((u64)(c->row_usable - c->row) > 4 * KEEPS) {
    os_lock(&rt_memory);
    char *from = c->row + KEEPS, *end = c->row_usable;
    c->row_usable = from;
    os_unlock(&rt_memory);
    os_forget(from, (u64)(end - from));
  }
  os_stack_shorter(c->cell + CELL, c->cell + CELL / 2);
}
static rt_spin rt_ending;
static void rt_done(rt_context *c, rt_task *t) { /* who waits for its end goes on. t may be gone afterwards */
  rt_hold_on(&t->lock);
  t->done = 1;
  rt_context *all = 0;
  for (rt_wait *w; (w = t->waiting.first);) { rt_context *who = w->who; rt_line_out(&t->waiting, w); if (rt_claim(who, 0)) { who->next = all; all = who; } }
  rt_let_go(&t->lock);
  for (rt_context *who; (who = all);) { all = who->next; rt_ready(c->on, who); }
}
#ifdef SHARES
static int rt_wait_for(rt_task *t, const char *where, const char *what, int how, i64 until);
static void rt_family_wait(void) { /* the first one is about to end: for the coroutines that belong to nobody else */
  while (rt_h.unfinished) rt_wait_for(rt_h.unfinished, rt_h.unfinished->where, "the end of the coroutine started", 2, 0);
}
static void rt_coroutine_ended(rt_context *c, rt_task *t) {
  rt_worker *w = c->on;
  rt_family *f = c->family;
  while (rt_blocks > rt_blocks_from) rt_block_end(AT(NTH(rt_blocks - 1))); /* more than the first one when stop() ended it */
  rt_paid(c);
  rt_shorter(c);
  rt_tree_out(t);
  if (t->newer) t->newer->older = t->older; else rt_h.unfinished = t->older;
  if (t->older) t->older->newer = t->newer;
  rt_h.live--;
  rt_h.counted = 0;
  rt_segment_end(c->seg);
  c->seg = 0;
  int alone = t->alone;
  rt_handle *h = t->handle;
  rt_done(c, t);
  if (alone) rt_gone(h);
  f->heap = rt_h;
  rt_task *next = rt_family_next(f);
  c->family = 0;
  rt_context_free(w, c);
  rt_turn_to(w, &w->left, next);
}
#endif
static void rt_ended(void) { /* its function returned, or stop() ended it. at the top of its stack */
  rt_context *c = rt_me;
  rt_task *t = c->task;
#ifdef STOPS
  t->ends = 1;
#endif
#ifdef SHARES
  if (t->family) rt_coroutine_ended(c, t);
  if (c->family) {
    rt_family_wait();
    if (rt_h.limbo) rt_segment_end((u32)(((u64)rt_h.limbo * sizeof(rt_obj)) / SEGMENT) - (u32)(HP_REGION / SEGMENT - SEGMENTS) + 1);
    rt_shared_end(c->family);
    c->family = 0;
  }
#endif
  u32 had = rt_h.pieces;
  rt_let_all((rt_kept){had, rt_h.handles}); /* this waits for the tasks that it started */
  if (had) for (int i = 0; i < 160; i++) rt_h.free[0][i] = rt_h.free[1][i] = 0;
  rt_shorter(c);
  rt_tree_out(t);
  if (t->alone) {
    int counts = t->alone == 1;
    rt_let_all(t->out);
    rt_shared_end(t);
    if (counts && !__atomic_sub_fetch(&rt_alone, 1, __ATOMIC_SEQ_CST) && __atomic_load_n(&rt_alone_ends, __ATOMIC_SEQ_CST) && rt_claim(rt_contexts, 0)) rt_ready(c->on, rt_contexts);
  } else rt_done(c, t);
  rt_worker *w = c->on;
  if (c->bound) { c->bound = 0; w->bound = 0; }
  t = rt_at_hand(w);
  if (t && !t->c) { /* it can have this stack */
    c->task = t;
    __atomic_store_n(&t->c, c, __ATOMIC_SEQ_CST);
    os_restart(c->cell + STACK_TOP, rt_begun);
  }
  rt_context_free(w, c);
  rt_turn_to(w, &w->left, t);
}
static void rt_begun(void) {
  rt_context *c = rt_me;
  rt_task *t = c->task;
  rt_task_begins(c, t);
#ifdef STOPS
  if (__atomic_load_n(&t->stopped, __ATOMIC_SEQ_CST)) t->none = 1; else
#endif
  t->f(t);
  rt_ended();
}
#ifdef STOPS
static void rt_quit(void) {
  rt_context *c = rt_me;
  if (c->fleeting.n) { rt_file_delete(c->fleeting); c->fleeting.n = 0; }
  c->task->none = 1;
  os_restart(c->cell + STACK_TOP, rt_ended);
}
static void rt_fleeting(str place) { rt_me->fleeting = place; } /* a file that goes away with this task, if stop() ends it. "": it is gone */
static int rt_quits(void) { rt_task *t = rt_me->task; return RARE(__atomic_load_n(&t->stopped, __ATOMIC_SEQ_CST) && !t->ends); }
#endif
static int rt_wait_for(rt_task *t, const char *where, const char *what, int how, i64 until) { /* gives why it goes on */
  rt_hold_on(&t->lock);
  if (t->done) { rt_let_go(&t->lock); return 0; }
  rt_wait w = {.who = rt_me};
  rt_will_wait(where, what, how);
  rt_line_in(&t->waiting, &w);
  rt_let_go(&t->lock);
  int why = rt_rest(rt_unqueue(t) ? t : 0, until); /* it only waits for a thread: this one does it now */
  if (why) { rt_hold_on(&t->lock); rt_line_out(&t->waiting, &w); rt_let_go(&t->lock); }
  return why;
}
static void rt_sleep(i64 ns) {
  rt_flush();
  rt_may_stop();
#ifdef SHARES
  if (ns <= 0 && rt_me->family) { /* the others that are ready go first */
    rt_will_wait("program", "sleep()", 1);
    if (rt_claim(rt_me, 0)) rt_family_in(rt_me->family, rt_me->task);
    if (rt_rest(0, 0) == 2) rt_quit();
    return;
  }
#endif
  if (ns <= 0) return;
  rt_will_wait("program", "sleep()", 1);
  if (rt_rest(0, os_clock() + ns) == 2) rt_quit();
}
__attribute__((noreturn)) static void rt_tasks_begin(u64 blocks, void (*f)(rt_task *)) { /* the first thread works like all others. main is the first task */
  static rt_task first = {.h = {1, 1}};
  for (int i = 0; i < 2; i++) {
    rt_unused[i] = rt_usable[i] = rt_region[i] + (i ? blocks : 0);
    rt_until[i] = rt_region[i] + HP_REGION;
#ifdef SHARES
    if (i) rt_until[i] -= SEGMENTS * SEGMENT;
#endif
    rt_pieces[i] = (rt_piece *)os_reserve(HP_REGION / PIECE * sizeof(rt_piece));
  }
  rt_contexts = (rt_context *)os_reserve(CONTEXTS * sizeof(rt_context));
  rt_workers = (rt_worker **)os_reserve(WORKERS * sizeof(rt_worker *));
  char *text = os_reserve(RT_REGION);
  if (!rt_pieces[0] || !rt_pieces[1] || !rt_contexts || !rt_workers || !text || !os_commit((char *)rt_contexts, 512 * sizeof(rt_context))) rt_stop("program", "out of memory");
#ifdef PROCESSORS /* the tests try fewer */
  rt_limit = PROCESSORS;
#else
  rt_limit = os_processors();
  if (rt_limit < 1) rt_limit = 1;
#endif
  rt_worker *w = rt_worker_new();
  rt_context *c = rt_contexts;
  rt_ncontexts = 1;
  rt_contexts_usable = 512;
  c->cell = rt_cells(0);
  char *top = c->cell + STACK_TOP;
  char *lowest = c->cell;
#if defined(__linux__) && !defined(FOREIGN)
  if (os_most < CELL) lowest += CELL - os_most; /* see rt_stack */
#endif
  if (!os_cell_open(top + OWNS + 512 - 4096, lowest)) rt_stop("program", "out of memory");
#if defined(_WIN32)
  os_spare = VirtualAlloc(0, 64 << 10, 0x3000, 4);
#endif
  rt_me_at(c->cell, c);
  rt_text_at(c->cell, text, text, RT_REGION);
  first.f = f;
  w->searching = 0;
  w->spare = c;
  w->nspare = 1;
  w->next = &first;
  rt_work(w);
  __builtin_unreachable();
}

/* handles */
static rt_handle *rt_handle_new(rt_obj *to, rt_shared *what) {
  rt_handle *o = rt_new(to, sizeof *o, HANDLE);
  o->what = what;
  o->next = rt_h.handles;
  if (o->next) ((rt_handle *)AT(o->next))->prev = NO(o);
  rt_h.handles = NO(o);
  return o;
}
static rt_handle *rt_handle_copy(rt_obj *to, rt_handle *a, rt_copies *c, u64 skip) {
  (void)skip;
#ifdef SHARES
  if (a->what->task == 1 && ((rt_task *)a->what)->family) rt_stop("program", "the job of a coroutine cannot be copied: it stays with the objects that it works with");
#endif
  __atomic_add_fetch(&a->what->count, 1, __ATOMIC_RELAXED);
  rt_handle *o = rt_handle_new(to, a->what);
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
    rt_wait_for(t, t->where, "the end of the thread started", 2, 0);
    rt_let_all(t->out);
  } else for (rt_message *m = ((rt_channel *)x)->first, *next; m; m = next) { next = m->next; rt_let_all(m->kept); rt_shared_end(m); }
  rt_shared_end(x);
}
static void rt_let_all(rt_kept k) {
  while (k.handles) { rt_handle *h = (rt_handle *)AT(k.handles); k.handles = h->next; rt_let(h->what); }
  rt_pieces_end(k.pieces);
}
#ifdef SHARES
static void rt_job_ends(rt_task *t) {
  if (t->c == rt_me) rt_stop(t->where, "a coroutine cannot end what its own job belongs to");
  rt_wait_for(t, t->where, "the end of the coroutine started", 2, 0);
}
__attribute__((noinline)) static void rt_jobs_end(rt_obj *top) {
  for (rt_task *t = rt_h.unfinished, *older; t; t = older) {
    older = t->older;
    rt_obj *x = &t->handle->h;
    while (x != top && x->parent) x = AT(x->parent);
    if (x != top) continue;
    rt_job_ends(t);
    older = rt_h.unfinished; /* others may have ended or begun meanwhile */
  }
}
#endif
static void rt_handle_ends(rt_obj *o) {
  rt_handle *h = (rt_handle *)o;
#ifdef SHARES
  if (h->what->task == 1 && ((rt_task *)h->what)->family && !((rt_task *)h->what)->done) rt_job_ends((rt_task *)h->what); /* destroy(job) */
#endif
  if (h->next) ((rt_handle *)AT(h->next))->prev = h->prev;
  if (h->prev) ((rt_handle *)AT(h->prev))->next = h->next; else rt_h.handles = h->next;
  rt_let(h->what);
}

/* copies for another task, and of what came from one */
typedef struct { rt_heap mine; rt_copies c; } rt_pack;
static int rt_packs(void) { return rt_h.free == rt_me->on->lists; }
static void rt_pack_begin(rt_pack *p) { /* until rt_pack_end everything is made in a new heap. one object owns it all: it lives as long as the heap */
  rt_obj none = {0};
  *p = (rt_pack){.mine = rt_h};
  rt_h = (rt_heap){.free = rt_me->on->lists};
  rt_abroad = 1;
  rt_obj *box = hp_alloc(1, hp_class(sizeof none));
  rt_head(box, (rt_obj){.cls = (u32)hp_class(sizeof none)});
  p->c.to = box;
}
static rt_heap rt_pack_end(rt_pack *p) { /* a table for many copies stays in there: nothing is freed, so the lists are empty for the next one */
  rt_heap made = rt_h;
#ifdef PROCESSORS
  for (int i = 0; i < 160; i++) if (rt_h.free[0][i] || rt_h.free[1][i]) rt_stop("program", "something was freed in a pack");
#endif
  rt_h = p->mine;
  rt_abroad = 0;
  return made;
}
static rt_kept rt_kept_of(rt_heap h) { return (rt_kept){h.pieces, h.handles}; }
static void *rt_along(rt_copies *c, void *o, rt_cloner *f) {
  if (IS_WORD(o)) return o;
  if (!o || ((rt_obj *)o)->kind == ENDED) return 0;
  rt_obj *r = rt_copy_of(c, o);
  return r ? r : f(c->to, o, c, 0);
}
static void *rt_bring(void *to, void *o, rt_cloner *f) {
  rt_copies c = {.top = o, .to = to}; /* what is in there without an owner belongs to the copy of o: it goes where that goes */
  rt_abroad = 1;
  void *r = rt_along(&c, o, f);
  rt_abroad = 0;
  if (c.more) rt_raw_end(c.more);
  return r;
}
static str rt_text_along(str s) { /* a text that nothing owns: it lives as long as the heap */
  if (!s.p) return s;
  int c = hp_class(sizeof(rt_obj) + (u64)s.n);
  rt_obj *o = hp_alloc(1, c);
  rt_head(o, (rt_obj){.cls = (u32)c, .kind = TEXT});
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

/* spawn f(x), task.join() and task.stop() */
static i64 rt_nanoseconds(double seconds) { return seconds > 0 ? seconds < 4e9 ? (i64)(seconds * 1e9) : 4000000000000000000 : 0; }
static rt_task *rt_task_new(u64 given, void (*f)(rt_task *), const char *where) {
  rt_task *t = rt_shared_new(sizeof *t + given);
  t->h = (rt_shared){1, 1};
  t->f = f;
  t->where = where;
  return t;
}
static void rt_go_(rt_task *t, int alone) {
  rt_worker *w = rt_me->on;
  if (alone) { t->alone = 1; __atomic_add_fetch(&rt_alone, 1, __ATOMIC_SEQ_CST); }
  rt_tree_in(t);
  int only = !__atomic_load_n(&w->queue.count, __ATOMIC_RELAXED);
  rt_queue_in(&w->queue, t, 1);
  if (only) rt_offer(w); else rt_call();
}
#ifdef SHARES
static rt_handle *rt_coroutine_new(rt_obj *to, rt_task *t, int alone) { /* alone: nobody has the job. it lasts until it is done, and what it was given as long as the family */
  rt_context *c = rt_me;
  if (!c->family) {
    rt_bind();
    rt_family *f = rt_shared_new(sizeof *f);
    f->runs = 1;
    f->forever = rt_forever;
    f->on = c->on;
    c->family = f;
    c->owes = 0;
    rt_h.head = c;
  }
  t->family = c->family;
  t->after = c->seg;
  t->alone = alone;
  return t->handle = rt_handle_new(alone ? rt_forever : to, &t->h);
}
static void rt_coroutine_go(rt_task *t) { /* it begins when the one that runs waits */
  rt_tree_in(t);
  t->older = rt_h.unfinished;
  if (t->older) t->older->newer = t;
  rt_h.unfinished = t;
  rt_h.live++;
  t->age = rt_age;
  rt_older(); /* what is made from here on cannot be in what it got */
  rt_family_in(t->family, t);
}
static void rt_job_rises(void *v) { rt_shared *x = ((rt_handle *)v)->what; if (x->task == 1 && ((rt_task *)x)->rise) ((rt_task *)x)->rise((rt_task *)x); }
#endif
static rt_handle *rt_go(rt_obj *to, rt_task *t) { rt_handle *h = rt_handle_new(to, &t->h); rt_go_(t, 0); return h; }
static void rt_alone_end(void) { /* main is done */
#ifdef SHARES
  if (rt_me->family) rt_family_wait();
#endif
  rt_will_wait("the end of main", "the end of the threads started", 2);
  __atomic_store_n(&rt_alone_ends, 1, __ATOMIC_SEQ_CST);
  if (__atomic_load_n(&rt_alone, __ATOMIC_SEQ_CST) || !rt_claim(rt_me, 0)) rt_rest(0, 0);
}
static rt_task *rt_join_task(rt_handle *h, const char *at, i64 ns) { /* ns < 0: as long as it takes. 0: the time is over, or stop() ended it */
  rt_task *t = (rt_task *)h->what;
  rt_may_stop();
  int why = rt_wait_for(t, at, "await", 1, ns < 0 ? 0 : os_clock() + ns);
  if (why == 2) rt_quit();
  return why || t->none ? 0 : t;
}
#ifdef STOPS
static void rt_task_stop(rt_handle *h) { /* with all that it started */
  rt_task *t = (rt_task *)h->what, *d = t;
  rt_hold_on(&rt_tree);
  if (!t->over) for (;;) {
    int was = d->stopped;
    if (!was) {
      __atomic_store_n(&d->stopped, 1, __ATOMIC_SEQ_CST);
      rt_context *c = __atomic_load_n(&d->c, __ATOMIC_SEQ_CST);
      if (c && rt_claim(c, 2)) rt_ready(rt_me->on, c);
#if defined(_WIN32)
      else if (c && c != rt_me && __atomic_load_n(&c->blocked, __ATOMIC_SEQ_CST)) {
        void *thread = c->on->thread;
        QueueUserAPC(os_woken, thread, 0);
        for (int i = 0; i < 1000 && __atomic_load_n(&c->blocked, __ATOMIC_SEQ_CST); i++) { CancelSynchronousIo(thread); if (i < 100) os_yield(); else rt_pause(1000000); }
      }
#endif
    }
    if (d->child && !was) { d = d->child; continue; }
    while (d != t && !d->right) d = d->parent;
    if (d == t) break;
    d = d->right;
  }
  rt_let_go(&rt_tree);
}
#endif

/* lines of input. one task after the other reads. with stop() a task of its own waits for the system: what comes when nobody waits any more is for the next one */
static struct { rt_spin lock; int busy, reads; rt_line waiting; rt_context *who; char *p; i64 room, n; } rt_in; /* reads: 1 the system was asked, 2 it answered: n */
static void rt_input_begin(void) {
  rt_may_stop();
  rt_hold_on(&rt_in.lock);
  rt_wait w = {.who = rt_me};
  int free = !rt_in.busy;
  rt_in.busy = 1;
  if (!free) { rt_will_wait("program", "a line of input", 1); rt_line_in(&rt_in.waiting, &w); }
  rt_let_go(&rt_in.lock);
  if (free) return;
  __atomic_add_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
  int why = rt_rest(0, 0);
  __atomic_sub_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
  if (!why) return;
  rt_hold_on(&rt_in.lock);
  rt_line_out(&rt_in.waiting, &w);
  rt_let_go(&rt_in.lock);
  rt_quit();
}
static void rt_input_end(void) {
  rt_hold_on(&rt_in.lock);
  for (rt_wait *w; (w = rt_in.waiting.first);) { rt_context *who = w->who; rt_line_out(&rt_in.waiting, w); if (rt_claim(who, 0)) { rt_let_go(&rt_in.lock); rt_ready(rt_me->on, who); return; } }
  rt_in.busy = 0;
  rt_let_go(&rt_in.lock);
}
#ifdef STOPS
static void rt_input_task(rt_task *t) {
  rt_away();
  i64 n = os_input(rt_in.p, rt_in.room);
  rt_back();
  rt_hold_on(&rt_in.lock);
  rt_context *who = rt_in.who;
  rt_in.n = n;
  rt_in.reads = 2;
  rt_in.who = 0;
  if (who && rt_claim(who, 0)) rt_ready(rt_me->on, who);
  rt_let_go(&rt_in.lock);
}
static i64 rt_input(char *p, i64 n) {
  rt_hold_on(&rt_in.lock);
  int asks = !rt_in.reads, why = 0;
  if (rt_in.reads != 2) { rt_in.reads = 1; rt_in.p = p; rt_in.room = n; rt_in.who = rt_me; rt_will_wait("program", "a line of input", 1); }
  int waits = rt_in.reads == 1;
  rt_let_go(&rt_in.lock);
  if (waits) {
    if (asks) { rt_task *t = rt_task_new(0, rt_input_task, "program"); t->alone = 2; rt_queue_in(&rt_me->on->queue, t, 1); rt_call(); }
    __atomic_add_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
    why = rt_rest(0, 0);
    __atomic_sub_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
  }
  rt_hold_on(&rt_in.lock);
  rt_in.who = 0;
  if (!why) rt_in.reads = 0;
  n = rt_in.n;
  rt_let_go(&rt_in.lock);
  if (why) { rt_input_end(); rt_quit(); }
  return n;
}
#else
static i64 rt_input(char *p, i64 n) { rt_away(); n = os_input(p, n); rt_back(); return n; }
#endif

/* Channel */
static rt_handle *rt_channel_new(rt_obj *to) { rt_channel *c = rt_shared_new(sizeof *c); c->h.count = 1; return rt_handle_new(to, &c->h); }
static rt_message *rt_message_new(u64 more) { return rt_shared_new(sizeof(rt_message) + more); }
static void rt_message_end(rt_message *m) { rt_let_all(m->kept); rt_shared_end(m); }
static void rt_send(rt_handle *h, rt_message *m, const char *at) {
  rt_channel *c = (rt_channel *)h->what;
  if (rt_quits()) { rt_message_end(m); rt_quit(); }
  rt_hold_on(&c->lock);
  if (c->closed) rt_stop(at, "send() to a channel that is closed");
  for (rt_wait *w; (w = c->waiting.first);) {
    rt_context *who = w->who;
    rt_line_out(&c->waiting, w);
    if (!rt_claim(who, 0)) continue; /* its time is over */
    w->got = m;
    rt_let_go(&c->lock);
    rt_ready(rt_me->on, who);
    return;
  }
  if (c->last) c->last->next = m; else c->first = m;
  c->last = m;
  rt_let_go(&c->lock);
}
static rt_message *rt_receive(rt_handle *h, const char *at, i64 ns) { /* 0: closed and empty, or the time is over. ns < 0: as long as it takes */
  rt_channel *c = (rt_channel *)h->what;
  rt_may_stop();
  rt_hold_on(&c->lock);
  rt_message *m = c->first;
  if (m && !(c->first = m->next)) c->last = 0;
  if (m || c->closed || !ns) { rt_let_go(&c->lock); return m; }
  rt_wait w = {.who = rt_me};
  rt_will_wait(at, "receive()", 1);
  rt_line_in(&c->waiting, &w);
  rt_let_go(&c->lock);
  int why = rt_rest(0, ns < 0 ? 0 : os_clock() + ns);
  if (!why) return w.got;
  rt_hold_on(&c->lock);
  rt_line_out(&c->waiting, &w);
  rt_let_go(&c->lock);
  if (why == 2) rt_quit();
  return 0;
}
static void rt_close_channel(rt_handle *h) {
  rt_channel *c = (rt_channel *)h->what;
  rt_hold_on(&c->lock);
  c->closed = 1;
  for (rt_wait *w; (w = c->waiting.first);) { rt_context *who = w->who; rt_line_out(&c->waiting, w); if (rt_claim(who, 0)) rt_ready(rt_me->on, who); }
  rt_let_go(&c->lock);
}

/* ---------- network ---------- */
/* h.task is 2. door: it waits for connections. answered: how many answers were given. ended: the other side sends nothing more.
   rest: what the system did not take yet, from..to of it. it goes out in rt_net_ready, which only the thread that made the socket calls. last: nothing comes after it.
   busy: how many use the number of the system now, and one more while it is open. it is given back at 0, since another connection gets the same number then */
typedef struct { rt_shared h; i64 fd; struct rt_eye *watch; int closed, busy, door, answered, ended, last, linger; u64 owner; char *rest; i64 from, to; } rt_socket; /* linger: see rt_net_end */
typedef struct { unsigned char b[32]; int n; } os_address; /* what the system calls a sockaddr */
#if defined(_WIN32)
typedef struct {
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
  int (__stdcall *WSAIoctl)(i64, u32, void *, u32, void *, u32, u32 *, void *, void *);
  int (__stdcall *setsockopt)(i64, int, int, const void *, int);
  int (__stdcall *getsockopt)(i64, int, int, void *, int *);
  int (__stdcall *getsockname)(i64, void *, int *);
  int (__stdcall *getpeername)(i64, void *, int *);
  int (__stdcall *WSAGetLastError)(void);
  int (__stdcall *GetAddrInfoW)(const wide *, const wide *, const void *, void **);
  void (__stdcall *FreeAddrInfoW)(void *);
} os_network;
static os_network os_ws;
static int os_ready_net; /* 1: it can be used */
static void os_net(void) {
  static const wide file[] = {'w', 's', '2', '_', '3', '2', '.', 'd', 'l', 'l', 0};
  static const char names[] = "WSAStartup\0socket\0connect\0bind\0listen\0accept\0send\0recv\0shutdown\0closesocket\0ioctlsocket\0WSAIoctl\0setsockopt\0getsockopt\0getsockname\0getpeername\0WSAGetLastError\0GetAddrInfoW\0FreeAddrInfoW\0";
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
#define n_option(fd, level, what, p) os_ws.setsockopt(fd, level, what, p, 4)
#define n_ask_option(fd, level, what, p, n) os_ws.getsockopt(fd, level, what, p, n)
#define n_name(fd, a) os_ws.getsockname(fd, (a)->b, &(a)->n)
#define n_peer(fd, a) os_ws.getpeername(fd, (a)->b, &(a)->n)
static i64 n_accept(i64 door) { i64 fd = os_ws.accept(door, 0, 0); u32 yes = 1; if (fd != -1) os_ws.ioctlsocket(fd, 0x8004667E, &yes); return fd; }
enum { N_AGAIN = 10035, N_BEGUN = 10035, N_INTERRUPTED = 10004, N_REFUSED = 10061, N_TIME = 10060, N_USED = 10048, N_RESET = 10054, N_GONE = 10053, N_NO_WAY = 10051, N_NO_HOST = 10065, N_BROKEN = 10058, N_SIX = 23, N_LEVEL = 0xFFFF, N_ONLY_SIX = 27, N_ERROR = 0x1007 };
#elif defined(__linux__)
#if defined(__x86_64__)
enum { SYS_SOCKET = 41, SYS_CONNECT = 42, SYS_ACCEPT4 = 288, SYS_SENDTO = 44, SYS_RECVFROM = 45, SYS_SHUTDOWN = 48, SYS_BIND = 49, SYS_LISTEN = 50, SYS_GETSOCKNAME = 51, SYS_GETPEERNAME = 52, SYS_SETSOCKOPT = 54, SYS_GETSOCKOPT = 55 };
#else
enum { SYS_SOCKET = 198, SYS_CONNECT = 203, SYS_ACCEPT4 = 242, SYS_SENDTO = 206, SYS_RECVFROM = 207, SYS_SHUTDOWN = 210, SYS_BIND = 200, SYS_LISTEN = 201, SYS_GETSOCKNAME = 204, SYS_GETPEERNAME = 205, SYS_SETSOCKOPT = 208, SYS_GETSOCKOPT = 209 };
#endif
#define os_net()
static LOCAL int os_net_error;
struct rt_my10 { struct rt_my9 before; OWN(os_net_error); };
_Static_assert(sizeof(struct rt_my10) <= OWNS, "the LOCAL variables have no room");
#define os_net_error MY(rt_my10)->os_net_error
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
#define n_option(fd, level, what, p) os_call(SYS_SETSOCKOPT, fd, level, what, (i64)(p), 4, 0)
#define n_ask_option(fd, level, what, p, n) os_call(SYS_GETSOCKOPT, fd, level, what, (i64)(p), (i64)(n), 0)
#define n_name(fd, a) os_call(SYS_GETSOCKNAME, fd, (i64)(a)->b, (i64)&(a)->n, 0, 0, 0)
#define n_peer(fd, a) os_call(SYS_GETPEERNAME, fd, (i64)(a)->b, (i64)&(a)->n, 0, 0, 0)
enum { N_AGAIN = 11, N_BEGUN = 115, N_INTERRUPTED = 4, N_REFUSED = 111, N_TIME = 110, N_USED = 98, N_RESET = 104, N_GONE = 103, N_NO_WAY = 101, N_NO_HOST = 113, N_BROKEN = 32, N_SIX = 10, N_LEVEL = 1, N_ONLY_SIX = 26, N_ERROR = 4 };
#else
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
#define n_option(fd, level, what, p) setsockopt((int)(fd), level, what, p, 4)
#define n_ask_option(fd, level, what, p, n) getsockopt((int)(fd), level, what, p, (u32 *)(n))
#define n_name(fd, a) getsockname((int)(fd), (a)->b, (u32 *)&(a)->n)
#define n_peer(fd, a) getpeername((int)(fd), (a)->b, (u32 *)&(a)->n)
enum { N_AGAIN = 35, N_BEGUN = 36, N_INTERRUPTED = 4, N_REFUSED = 61, N_TIME = 60, N_USED = 48, N_RESET = 54, N_GONE = 53, N_NO_WAY = 51, N_NO_HOST = 65, N_BROKEN = 32, N_SIX = 30, N_LEVEL = 0xFFFF, N_ONLY_SIX = 27, N_ERROR = 0x1007 };
#endif
/* waiting for the network. one thread asks the system about all sockets that somebody waits for: Windows tells it through a completion port, Linux through epoll, macOS through kqueue.
   every socket has an rt_eye: the system is asked once, for everything that somebody wants to know, and again when it answered and others still wait */
typedef struct { rt_wait w; int want, is; int *came; } rt_wish; /* is: what happened. came: how many answers there are for the one that waits */
typedef struct rt_eye {
  rt_line waiting;
  i64 fd;
  struct rt_eye *next; /* when it is free */
  rt_spin lock;
  int asked, closed, gone; /* asked: for what. closed: nothing more happens here. gone: the system does not know it any more */
#if defined(_WIN32)
  struct { i64 time; u32 n, alone; i64 fd; u32 events; int status; } facts;
  struct { u64 status, more, at; void *event; } over;
  i64 base; /* the socket below all others. 0: it is not known to the port yet */
#else
  u32 turn; /* how often it was used for another socket */
  int known;
#endif
} rt_eye;
enum { N_OVER = 1 << 20 }; /* it failed, or it was closed */
static struct { os_mutex lock; rt_eye *free; int runs; i64 port; } rt_net = {.lock = OS_MUTEX};
static void rt_came(rt_eye *w, int is, int answered);
#if defined(_WIN32)
OS(void *) CreateIoCompletionPort(void *, void *, u64, u32);
OS(int) GetQueuedCompletionStatusEx(void *, void *, u32, u32 *, u32, int);
OS(int) DeviceIoControl(void *, u32, void *, u32, void *, u32, u32 *, void *);
OS(int) CancelIoEx(void *, void *);
enum { N_READ = 0x100, N_WRITE = 0x10 };
static int os_watch_begin(void) { return (rt_net.port = (i64)CreateIoCompletionPort((void *)-1, 0, 0, 1)) != 0; }
static int os_watch(rt_eye *w, int want) { /* a socket has only one question at a time. 0: it failed */
  u32 n = 0;
  if (w->asked) { CancelIoEx((void *)w->base, &w->over); return 1; } /* the answer comes at once, then it is asked again */
  if (!w->base) {
    if (os_ws.WSAIoctl(w->fd, 0x48000022, 0, 0, &w->base, 8, &n, 0, 0)) w->base = w->fd;
    if (!CreateIoCompletionPort((void *)w->base, (void *)rt_net.port, 0, 0)) return 0;
  }
  w->facts.time = NEVER;
  w->facts.n = 1;
  w->facts.alone = 0;
  w->facts.fd = w->base;
  w->facts.events = 0x138 | (want & N_READ ? 0x81 : 0) | (want & N_WRITE ? 4 : 0);
  w->facts.status = 0;
  w->over.status = w->over.more = w->over.at = 0;
  w->over.event = 0;
  if (!DeviceIoControl((void *)w->base, 0x12024, &w->facts, sizeof w->facts, &w->facts, sizeof w->facts, &n, &w->over) && GetLastError() != 997) return 0;
  w->asked = want;
  return 1;
}
static void os_watch_work(void *none) {
  struct { u64 key; char *over; u64 status; u32 n; } came[64];
  for (u32 n;;) {
    if (!GetQueuedCompletionStatusEx((void *)rt_net.port, came, 64, &n, ~0u, 0)) continue;
    for (u32 i = 0; i < n; i++) {
      rt_eye *w = (rt_eye *)(came[i].over - (u64)&((rt_eye *)0)->over);
      u32 e = (u32)w->over.status ? 0 : w->facts.n ? w->facts.events : 0;
      rt_came(w, (e & 0x99 ? N_READ : 0) | (e & 0x114 ? N_WRITE : 0) | (e & 0x130 || ((u32)w->over.status && (u32)w->over.status != 0xC0000120) ? N_OVER : 0), ~0);
    }
  }
}
#elif defined(__linux__)
enum { N_READ = 1, N_WRITE = 4 };
#if defined(__x86_64__)
enum { SYS_EPOLL_MAKE = 291, SYS_EPOLL_ASK = 233, SYS_EPOLL_WAIT = 281 };
typedef struct __attribute__((packed)) { u32 is; u64 who; } os_came;
#else
enum { SYS_EPOLL_MAKE = 20, SYS_EPOLL_ASK = 21, SYS_EPOLL_WAIT = 22 };
typedef struct { u32 is; u64 who; } os_came;
#endif
static int os_watch_begin(void) { return (rt_net.port = os_call(SYS_EPOLL_MAKE, 02000000, 0, 0, 0, 0, 0)) >= 0; }
static int os_watch(rt_eye *w, int want) { /* it answers once */
  os_came e = {(u32)want | 0x2000 | 1u << 30, (u64)w | (u64)(w->turn & 0xFFFF) << 48};
  if (os_call(SYS_EPOLL_ASK, rt_net.port, w->known ? 3 : 1, w->fd, (i64)&e, 0, 0) < 0) return 0;
  w->known = 1;
  w->asked = want;
  return 1;
}
static void os_watch_work(void *none) {
  os_came came[64];
  for (;;) {
    i64 n = os_call(SYS_EPOLL_WAIT, rt_net.port, (i64)came, 64, -1, 0, 0);
    for (i64 i = 0; i < n; i++) {
      rt_eye *w = (rt_eye *)(came[i].who << 16 >> 16);
      u32 e = came[i].is;
      if ((u32)(came[i].who >> 48) == (__atomic_load_n(&w->turn, __ATOMIC_ACQUIRE) & 0xFFFF)) rt_came(w, (e & 0x2001 ? N_READ : 0) | (e & 4 ? N_WRITE : 0) | (e & 0x18 ? N_OVER : 0), ~0);
    }
  }
}
#else
enum { N_READ = 1, N_WRITE = 4 };
typedef struct { u64 fd; short filter; unsigned short flags; u32 more; i64 data; u64 who; } os_came;
extern int kqueue(void);
extern int kevent(int, const os_came *, int, os_came *, int, const void *);
static int os_watch_begin(void) { return (rt_net.port = kqueue()) >= 0; }
static int os_watch(rt_eye *w, int want) { /* reading and writing are asked for on their own. each answers once */
  for (int i = 0; i < 2; i++) {
    int one = i ? N_WRITE : N_READ;
    os_came e = {(u64)w->fd, (short)(-1 - i), 0x11, 0, 0, (u64)w | (u64)(w->turn & 0xFFFF) << 48};
    if (want & ~w->asked & one) { if (kevent((int)rt_net.port, &e, 1, 0, 0, 0) < 0) return 0; w->asked |= one; }
  }
  return 1;
}
static void os_watch_work(void *none) {
  os_came came[64];
  for (;;) {
    int n = kevent((int)rt_net.port, 0, 0, came, 64, 0);
    for (int i = 0; i < n; i++) {
      rt_eye *w = (rt_eye *)(came[i].who << 16 >> 16);
      int one = came[i].filter == -2 ? N_WRITE : N_READ;
      if ((u32)(came[i].who >> 48) == (__atomic_load_n(&w->turn, __ATOMIC_ACQUIRE) & 0xFFFF)) rt_came(w, one | (came[i].flags & 0xC000 ? N_OVER : 0), one);
    }
  }
}
#endif
static rt_eye *rt_eye_new(i64 fd) {
  os_lock(&rt_net.lock);
  if (!rt_net.runs && (!os_watch_begin() || !os_thread(os_watch_work, 0))) rt_stop("program", "the system cannot wait for the network");
  rt_net.runs = 1;
  if (!rt_net.free) {
    rt_eye *w = (rt_eye *)os_block(256 * sizeof *w);
    if (!w) rt_stop("program", "out of memory");
    for (int i = 0; i < 256; i++) { w[i].next = rt_net.free; rt_net.free = &w[i]; }
  }
  rt_eye *w = rt_net.free;
  rt_net.free = w->next;
  os_unlock(&rt_net.lock);
  w->fd = fd;
  return w;
}
static void rt_eye_free(rt_eye *w) { /* the system does not answer any more */
#if defined(_WIN32)
  w->base = 0;
#else
  __atomic_store_n(&w->turn, w->turn + 1, __ATOMIC_RELEASE);
  w->known = 0;
#endif
  w->gone = w->closed = w->asked = 0;
  os_lock(&rt_net.lock);
  w->next = rt_net.free;
  rt_net.free = w;
  os_unlock(&rt_net.lock);
}
static void rt_tell(rt_eye *w, int is) { /* under its lock: all that wait for this */
  for (rt_wait *i = w->waiting.first, *next; i; i = next) {
    rt_wish *a = (rt_wish *)i;
    rt_context *who = i->who;
    next = i->next;
    if (!(is & (a->want | N_OVER))) continue;
    rt_line_out(&w->waiting, i);
    a->is = is & (a->want | N_OVER);
    __atomic_add_fetch(a->came, 1, __ATOMIC_SEQ_CST);
    if (rt_claim(who, 0)) rt_ready(0, who);
  }
}
static void rt_ask(rt_eye *w) { /* under its lock: for all that is wanted and was not asked yet */
  int want = 0;
  for (rt_wait *i = w->waiting.first; i; i = i->next) want |= ((rt_wish *)i)->want;
  if (want & ~w->asked && !os_watch(w, want | w->asked)) rt_tell(w, N_OVER);
}
static void rt_came(rt_eye *w, int is, int answered) {
  rt_hold_on(&w->lock);
  w->asked &= ~answered;
  int gone = w->gone;
  if (!gone) { rt_tell(w, is); rt_ask(w); }
  rt_let_go(&w->lock);
  if (gone) rt_eye_free(w);
}
static void rt_eye_close(rt_eye *w) { /* closes the socket, too. nobody waits for it any more */
  i64 fd = w->fd;
  rt_hold_on(&w->lock);
#if defined(_WIN32)
  int waits = w->asked; /* closing it is an answer */
#else
  int waits = 0;
#endif
  w->gone = 1;
  rt_let_go(&w->lock);
#if !defined(_WIN32)
  rt_eye_free(w); /* before the number can belong to another one */
#endif
  n_close(fd);
#if defined(_WIN32)
  if (!waits) rt_eye_free(w);
#endif
}
static int rt_net_look(rt_eye **w, rt_wish *a, i64 n, i64 ms) { /* waits until one of them has something. ms < 0: as long as it takes. gives why it goes on, as rt_rest */
  int came = 0, why = 0;
  rt_flush();
  for (i64 i = 0; i < n; i++) {
    a[i].w.who = rt_me;
    a[i].is = 0;
    a[i].came = &came;
    rt_hold_on(&w[i]->lock);
    rt_line_in(&w[i]->waiting, &a[i].w);
    if (w[i]->closed) rt_tell(w[i], N_OVER); else if (a[i].want & ~w[i]->asked) rt_ask(w[i]);
    rt_let_go(&w[i]->lock);
  }
  if (ms) {
    if (ms < 0) __atomic_add_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
    rt_will_wait("program", "the network", 1);
    if (!__atomic_load_n(&came, __ATOMIC_SEQ_CST) || !rt_claim(rt_me, 0)) why = rt_rest(0, ms < 0 ? 0 : os_clock() + ms * 1000000);
    if (ms < 0) __atomic_sub_fetch(&rt_outer, 1, __ATOMIC_SEQ_CST);
  }
  for (i64 i = 0; i < n; i++) { rt_hold_on(&w[i]->lock); rt_line_out(&w[i]->waiting, &a[i].w); rt_let_go(&w[i]->lock); }
  return why == 1 && __atomic_load_n(&came, __ATOMIC_RELAXED) ? 0 : why;
}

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
  rt_list *l = rt_list_new(rt_to);
  if (!rt_no_zero(host)) return l; /* "" would be this computer */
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
  if (bad || rt_quits()) found = 0;
  for (typeof(found) a = found; a; a = a->next) {
    char *top = rt_top;
    str s = rt_strip_text(&l->h, rt_net_written(a->address));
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
static rt_handle *rt_net_new(i64 fd, rt_eye *w, int door) {
  rt_socket *s = rt_shared_new(sizeof *s);
  s->h = (rt_shared){1, 2};
  s->fd = fd;
  s->watch = w ? w : rt_eye_new(fd);
  s->door = door;
  s->busy = 1;
  s->owner = rt_number;
  int yes = 1;
  if (!door) n_option(fd, 6, 1, &yes); /* what is sent goes out at once */
  return rt_handle_new(rt_to, &s->h);
}
#define CLOSED(s) __atomic_load_n(&(s)->closed, __ATOMIC_ACQUIRE)
static int rt_net_use(rt_socket *s) { /* 0: it is closed */
  int n = __atomic_load_n(&s->busy, __ATOMIC_ACQUIRE);
  while (n && !CLOSED(s)) if (__atomic_compare_exchange_n(&s->busy, &n, n + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return 1;
  return 0;
}
static void rt_net_used(rt_socket *s) { if (!__atomic_sub_fetch(&s->busy, 1, __ATOMIC_ACQ_REL)) rt_eye_close(s->watch); }
static void rt_net_shut(rt_socket *s) {
  if (__atomic_exchange_n(&s->closed, 1, __ATOMIC_ACQ_REL)) return;
  rt_hold_on(&s->watch->lock);
  s->watch->closed = 1;
  rt_tell(s->watch, N_OVER);
  rt_let_go(&s->watch->lock);
  if (!s->door) n_shutdown(s->fd, 2);
  rt_net_used(s);
}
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
static void rt_net_finish(rt_socket *s) { if (s->owner == rt_number && s->rest) s->last = 1; else if (rt_net_use(s)) { n_shutdown(s->fd, 1); rt_net_used(s); } }
static int rt_net_wait(rt_socket *s, int want, i64 ms) { /* until it can go on, or was closed. ms < 0: as long as it takes. 0: the time is over */
  rt_wish a = {.want = want};
  int why = rt_net_look(&s->watch, &a, 1, ms);
  if (why == 2) { rt_net_used(s); rt_quit(); }
  return why != 1;
}
static rt_handle *rt_net_connect(str address, i64 port, i64 ms) {
  os_address a;
  rt_may_stop();
  os_net();
  if (!rt_net_address(&a, address, port)) return rt_net_failed(N_NO_HOST);
  i64 fd = n_socket(a.n == 28 ? N_SIX : 2, 1);
  if (fd < 0) return rt_net_failed(n_error());
  int e = n_connect(fd, &a) < 0 ? n_error() : 0;
  rt_eye *w = rt_eye_new(fd);
  if (e == N_BEGUN || e == N_AGAIN || e == N_INTERRUPTED) {
    rt_wish a = {.want = N_WRITE};
    int why = rt_net_look(&w, &a, 1, ms > 0 ? ms : 1), n = 4;
    if (why == 2) { rt_eye_close(w); rt_quit(); }
    e = N_TIME;
    if (!why) n_ask_option(fd, N_LEVEL, N_ERROR, &e, &n);
  }
  if (e) { rt_eye_close(w); return rt_net_failed(e); }
  return rt_net_new(fd, w, 0);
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
    if (n_bind(fd, &a) >= 0 && n_listen(fd) >= 0) return rt_net_new(fd, 0, 1);
    int e = n_error();
    n_close(fd);
    rt_net_failed(e);
    if (e == N_USED || e == 13 || e == 10013) { if (e != N_USED) rt_error = 2; break; }
  }
  return 0;
}
static rt_handle *rt_net_accept(rt_handle *h, int wait) { /* wait: 0 when it is only asked */
  rt_socket *s = (rt_socket *)h->what;
  rt_may_stop();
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
  return fd >= 0 ? rt_net_new(fd, 0, 0) : 0;
}
static rt_list *rt_net_receive(rt_handle *h, i64 ms) { /* what has come. nothing: the other side is done, or it was closed here. null: it failed, or the time is over */
  rt_socket *s = (rt_socket *)h->what;
  rt_may_stop();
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
  later = later && s->owner == rt_number;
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
  if (rt_me->task->none) return; /* stop() ended it */
  for (i64 left = 0; s->rest && left != s->to - s->from; rt_net_rest(s)) {
    rt_wish a = {.want = N_WRITE};
    left = s->to - s->from;
    if (rt_net_look(&s->watch, &a, 1, 10000) == 2) return;
  }
}
static void rt_net_end(rt_shared *x) { /* nobody has it any more. what is left goes out, if the other side reads it */
  rt_socket *s = (rt_socket *)x;
  rt_net_drain(s);
  if (s->rest) rt_net_let(s);
  if (s->linger && !s->closed && !s->ended && !rt_me->task->none) { /* the other side may still send: closing now could take away what it has not read yet. it gets 2 seconds to end */
    char b[4096];
    for (i64 until = os_clock() + 2000000000, left; (left = until - os_clock()) > 0;) {
      rt_wish a = {.want = N_READ};
      if (rt_net_look(&s->watch, &a, 1, left / 1000000 + 1) || n_recv(s->fd, b, sizeof b) <= 0) break;
    }
  }
  if (!s->closed) rt_eye_close(s->watch);
}
static void rt_net_close(rt_handle *h) { rt_net_shut((rt_socket *)h->what); }
static i64 rt_net_port(rt_handle *h) { os_address a = {.n = 28}; rt_socket *s = (rt_socket *)h->what; if (rt_net_use(s)) { n_name(s->fd, &a); rt_net_used(s); } return a.b[2] << 8 | a.b[3]; }
static str rt_net_peer(rt_handle *h) { os_address a = {.n = 28}; rt_socket *s = (rt_socket *)h->what; if (!rt_net_use(s)) return (str){"", 0}; n_peer(s->fd, &a); rt_net_used(s); return rt_net_written(a.b); }
static void rt_net_answer(rt_handle *h) { __atomic_add_fetch(&((rt_socket *)h->what)->answered, 1, __ATOMIC_ACQ_REL); }
/* an answer that goes out in parts. it is complete when nobody has it any more. how: 1 the length of each part stands before it, 2 the other side wants no body, 4 nothing comes after it,
   8 a WebSocket: its end is said with a frame, 16 the same for the side that asked for it. over: the end went out */
typedef struct { rt_shared h; rt_shared *to; int how, over; } rt_stream; /* h.task is 4 */
static rt_handle *rt_stream_new(rt_handle *h, i64 how) {
  rt_stream *x = rt_shared_new(sizeof *x);
  x->h = (rt_shared){1, 4};
  __atomic_add_fetch(&h->what->count, 1, __ATOMIC_RELAXED);
  x->to = h->what;
  x->how = (int)how;
  return rt_handle_new(rt_to, &x->h);
}
static int rt_stream_put(rt_socket *s, const char *p, i64 n) {
  if (s->owner == rt_number) rt_net_drain(s);
  if (!s->rest && rt_net_put(s, p, n, 0)) return 1;
  rt_net_shut(s); /* a part of it may be missing: nothing can follow */
  rt_net_failed(N_BROKEN);
  return 0;
}
static int rt_stream_send(rt_handle *h, const char *p, i64 n) {
  rt_stream *x = (rt_stream *)h->what;
  rt_socket *s = (rt_socket *)x->to;
  if (CLOSED(s) || __atomic_load_n(&x->over, __ATOMIC_ACQUIRE)) { rt_net_failed(N_BROKEN); return 0; }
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
static void rt_stream_last(rt_stream *x, const char *p, i64 n) { /* nothing goes out after this */
  rt_socket *s = (rt_socket *)x->to;
  if (__atomic_exchange_n(&x->over, 1, __ATOMIC_ACQ_REL)) return;
  if (n && !CLOSED(s)) rt_stream_put(s, p, n);
  if (x->how & 4) rt_net_finish(s);
}
static void rt_stream_end(rt_shared *h) {
  rt_stream *x = (rt_stream *)h;
  rt_socket *s = (rt_socket *)x->to;
  if (x->how & 16) rt_stream_last(x, "\x88\x82\0\0\0\0\x03\xE8", 8);
  else if (x->how & 8) rt_stream_last(x, "\x88\x02\x03\xE8", 4);
  else rt_stream_last(x, "0\r\n\r\n", (x->how & 3) == 1 ? 5 : 0);
  if (x->how & 16) s->linger = 1;
  __atomic_add_fetch(&s->answered, 1, __ATOMIC_ACQ_REL);
  rt_let(x->to);
}
static i64 rt_net_answered(rt_handle *h) { return __atomic_load_n(&((rt_socket *)h->what)->answered, __ATOMIC_ACQUIRE); }
static i64 rt_net_left(rt_handle *h) { rt_socket *s = (rt_socket *)h->what; return s->to - s->from; }
static i64 rt_net_users(rt_handle *h) { return __atomic_load_n(&h->what->count, __ATOMIC_ACQUIRE); }
static rt_list *rt_net_ready(const rt_list *all, i64 ms) { /* sends what is left. gives the places of those that have something to read */
  i64 n = 0;
  char *mark = rt_top;
  rt_need(((i64)all->n + 1) * (i64)(sizeof(rt_wish) + 16));
  rt_wish *a = (rt_wish *)(((u64)rt_top + 7) & ~7ull);
  rt_eye **w = (rt_eye **)(a + (i64)all->n);
  i64 *place = (i64 *)(w + (i64)all->n);
  rt_list *l = rt_list_new(rt_to);
#define SOCKET(i) ((rt_socket *)((rt_handle *)AT_REF(((ref *)all->p)[i]))->what)
  rt_may_stop();
  for (i64 i = 0; i < (i64)all->n; i++) {
    rt_socket *s = SOCKET(i);
    int want = (s->ended ? 0 : N_READ) | (s->rest ? N_WRITE : 0);
    if (want && rt_net_use(s)) { a[n].want = want; w[n] = s->watch; place[n++] = i; }
    else if (want & N_READ) { RT_ADD(i64, l, i); ms = 0; } /* closed here: there is an end to read */
  }
  int why = rt_net_look(w, a, n, ms);
  for (i64 i = 0; i < n; i++) {
    rt_socket *s = SOCKET(place[i]);
    if (a[i].is) {
      if (s->rest) rt_net_rest(s);
      if (!s->ended && a[i].is & ~N_WRITE) RT_ADD(i64, l, place[i]);
    }
    rt_net_used(s);
  }
#undef SOCKET
  if (why == 2) rt_quit();
  rt_top = mark;
  return l;
}
static rt_list *rt_net_ask(str address, i64 port, const rt_list *question, i64 ms) { /* one packet there and one back */
  os_address a;
  os_net();
  if (!rt_net_address(&a, address, port)) return rt_net_failed(N_NO_HOST);
  i64 fd = n_socket(a.n == 28 ? N_SIX : 2, 2), n = -1;
  if (fd < 0) return rt_net_failed(n_error());
  rt_eye *w = rt_eye_new(fd);
  rt_need(1 << 16);
  if (n_connect(fd, &a) >= 0 && n_send(fd, question->p, (i64)question->n) >= 0) {
    rt_wish a = {.want = N_READ};
    int why = rt_net_look(&w, &a, 1, ms);
    if (why) { rt_eye_close(w); if (why == 2) rt_quit(); return rt_net_failed(N_TIME); }
    n = n_recv(fd, rt_top, 1 << 16);
  }
  int e = n < 0 ? n_error() : 0;
  rt_eye_close(w);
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
  return rt_handle_new(rt_to, &x->h);
}
static i64 rt_child_wait(rt_handle *h) {
  rt_child *x = (rt_child *)h->what;
  rt_flush();
  rt_away();
  for (int none; __atomic_load_n(&x->waited, __ATOMIC_ACQUIRE) != 2 && !rt_quits();) {
    if (none = 0, !__atomic_compare_exchange_n(&x->waited, &none, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) { rt_pause(5000000); continue; } /* another task waits for it */
#if defined(_WIN32)
    u32 code = 0;
#ifdef STOPS
    if (!os_await(x->c.process, 0)) { __atomic_store_n(&x->waited, 0, __ATOMIC_RELEASE); continue; }
#else
    WaitForSingleObject(x->c.process, ~0u);
#endif
    GetExitCodeProcess(x->c.process, &code);
    x->code = (int)code;
#else
    int how = 0;
#ifdef STOPS
    i64 pause = 100000;
    while (!os_waited(x->c.process, &how) && !rt_quits()) { rt_pause(pause); if (pause < 20000000) pause *= 2; }
    if (rt_quits()) { __atomic_store_n(&x->waited, 0, __ATOMIC_RELEASE); continue; }
#else
    how = os_wait(x->c.process);
#endif
    os_beside_put(x->c.process, 0);
    x->code = how & 127 ? 128 + (how & 127) : how >> 8 & 255;
#endif
    __atomic_store_n(&x->waited, 2, __ATOMIC_RELEASE);
  }
  rt_back();
  rt_may_stop();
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
  rt_blocked(1);
  int ok = !rt_quits() && ReadFile(((rt_child *)h->what)->c.out, rt_top, 1 << 16, &done, 0);
  rt_blocked(0);
  rt_back();
  rt_may_stop();
  return rt_list_from(rt_top, 1, ok ? done : 0);
}
static int rt_child_send(rt_handle *h, str s) {
  rt_child *x = (rt_child *)h->what;
  if (!x->c.in) return rt_refuse(4, 232);
  rt_away();
  rt_blocked(1);
  int ok = !rt_quits() && os_put(x->c.in, s.p, s.n);
  rt_blocked(0);
  rt_back();
  rt_may_stop();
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
    int stopped = __atomic_load_n(&x->stopped, __ATOMIC_ACQUIRE) || rt_quits();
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
  rt_may_stop();
  return rt_list_from(rt_top, 1, n);
}
static int rt_child_send(rt_handle *h, str s) {
  rt_child *x = (rt_child *)h->what;
  int fd = x->c.in, ok = 1;
  if (fd < 0 || x->input) return rt_refuse(4, 32);
  rt_away();
  os_quiet(fd);
  while (s.n > 0 && ok && !rt_quits()) {
    i64 k = os_some(fd, (char *)s.p, s.n, 1);
    if (k > 0) s.p += k, s.n -= k;
    else if (k < 0 && rt_error_code == OS_AGAIN) { struct { int fd; short want, is; } f = {fd, 4, 0}; os_poll(&f, 1, 200); }
    else if (k < 0 && rt_error_code != 4) ok = 0;
  }
  os_loud();
  rt_back();
  rt_may_stop();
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
#ifdef TASKS
static void rt_first_task(rt_task *t) {
#ifdef CALLS_C
  rt_bind(); /* windows and menus often work only in the first thread */
#endif
  rt_exit((int)rt_whole());
}
#endif
static void rt_first_things(void) { /* a program with tasks does not come back from here */
#if defined(_WIN32) && defined(WINDOW)
  if (!GetFileType(GetStdHandle((u32)-11))) AttachConsole((u32)-1); /* the one it was started from, if there is one: a program with a window gets none of its own */
#endif
  rt_tty[1] = os_tty(1);
  rt_tty[2] = os_tty(2);
  u64 blocks = ((u64)NTH(BLOCKS) * 8 + 0xFFFFF) & ~0xFFFFFull;
  bf_base = os_reserve(HP_REGION);
  hp_base = os_reserve(HP_REGION);
  if (!hp_base || !bf_base || !os_commit(hp_base, blocks)) rt_stop("program", "out of memory");
  AT(0)->kind = ENDED;
  for (int i = 0; i < CASES; i++) *(any64 *)(CASE(i) + 1) = (u64)rt_tags[i];
#ifdef ENDS
  AT(0)->gen = 1; /* no reference says that */
#endif
#ifdef TASKS
  rt_watch();
  rt_tasks_begin(blocks, rt_first_task);
#else
  rt_base = rt_top = rt_end = os_reserve(RT_REGION);
  if (!rt_base) rt_stop("program", "out of memory");
  rt_h.top[0] = rt_h.end[0] = bf_base;
  rt_h.top[1] = rt_h.end[1] = hp_base + blocks;
  rt_blocks = FIRST_BLOCK;
  rt_forever = rt_block();
  rt_forever->depth = 0;
  rt_watch();
#endif
}
#if defined(__APPLE__)
static void *rt_main(void *none) { rt_watch(); rt_exit((int)rt_whole()); return none; } /* what rt_watch() does counts for one thread */
int main(int argc, char **argv) {
  rt_argc = argc;
  rt_argv = argv;
  rt_first_things();
  void *thread; /* a thread, because its stack can be large */
  if (!os_begin_thread(&thread, rt_main, 0, 1ull << 30)) rt_stop("program", "out of memory");
  pthread_join(thread, 0);
  return 0;
}
#else
void rt_start(void) {
  rt_first_things();
  rt_exit((int)rt_whole());
}
#endif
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
#else
static void *rt_foreign(str file, const char *name, const char *at, const char *no_name, const char *no_file) { rt_stop(at, no_file); }
#endif
static str rt_c_text(const char *p) { /* up to the 0. null when it is not UTF-8 */
  if (!p) return (str){0};
  u64 n = 0;
  while (p[n]) n++;
  return rt_utf8(&(rt_list){.p = (char *)p, .n = (rt_len)n});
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
