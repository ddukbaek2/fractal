/* Fractal runtime. Pasted in front of every generated program. No libc: talks to the OS directly.
   Everything that differs between operating systems is in the first section. */
typedef signed long long i64;
typedef unsigned long long u64;
typedef unsigned int u32;
typedef u64 __attribute__((may_alias)) any64; /* memory that changes its type */
typedef void *__attribute__((may_alias)) anyptr;
typedef struct { const char *p; i64 n; } str;

#define RT_REGION (1ull << 32)
static char *rt_base, *rt_top, *rt_end;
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
int _fltused = 0;
static void *rt_handle(int fd) { return GetStdHandle(fd == 1 ? (u32)-11 : (u32)-12); }
static void os_write(int fd, const char *p, i64 n) {
  void *h = rt_handle(fd);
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
static int os_tty(int fd) { u32 m; return GetConsoleMode(rt_handle(fd), &m) != 0; }
static void os_exit(int code) { ExitProcess((u32)code); }
static char *os_reserve(u64 n) { return VirtualAlloc(0, n, 0x2000, 1); }
static int os_commit(char *p, u64 n) { return VirtualAlloc(p, n, 0x1000, 4) != 0; }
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
enum { SYS_WRITE = 1, SYS_IOCTL = 16, SYS_MMAP = 9, SYS_EXIT = 231 };
__asm__(".globl _start\n_start:\n xor %ebp,%ebp\n and $-16,%rsp\n call rt_start\n");
#else
enum { SYS_WRITE = 64, SYS_IOCTL = 29, SYS_MMAP = 222, SYS_EXIT = 94 };
__asm__(".globl _start\n_start:\n mov x29,#0\n bl rt_start\n");
#endif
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
static void os_exit(int code) { for (;;) os_call(SYS_EXIT, code, 0, 0, 0, 0, 0); }
static char *os_reserve(u64 n) {
  i64 r = os_call(SYS_MMAP, 0, n, 3, 0x4022, -1, 0);
  return r < 0 && r > -4096 ? 0 : (char *)r;
}
static int os_commit(char *p, u64 n) { return 1; }
#elif defined(__APPLE__)
/* macOS has no stable system call numbers: libSystem is its lowest stable layer. */
extern long write(int, const void *, unsigned long);
extern int isatty(int);
extern void *mmap(void *, unsigned long, int, int, int, long long);
extern void _exit(int);
static void os_write(int fd, const char *p, i64 n) {
  while (n > 0) {
    i64 k = write(fd, p, (unsigned long)n);
    if (k <= 0) return;
    p += k;
    n -= k;
  }
}
static int os_tty(int fd) { return isatty(fd); }
static void os_exit(int code) { _exit(code); }
static char *os_reserve(u64 n) {
  void *r = mmap(0, n, 3, 0x1042, -1, 0);
  return r == (void *)-1 ? 0 : r;
}
static int os_commit(char *p, u64 n) { return 1; }
#endif

/* ---------- memory: one stack of scopes ---------- */
#if !defined(__APPLE__)
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) { char *a = d; const char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, __SIZE_TYPE__ n) { char *a = d; while (n--) *a++ = (char)c; return d; }
#endif
static void rt_copy(char *d, const char *s, i64 n) { for (i64 i = 0; i < n; i++) d[i] = s[i]; }

static char rt_out[1 << 16];
static i64 rt_outn;
static void rt_flush(void) { os_write(1, rt_out, rt_outn); rt_outn = 0; }
static void rt_exit(int code) { rt_flush(); os_exit(code); }
static i64 rt_cstr(const char *s) { i64 n = 0; while (s[n]) n++; return n; }
__attribute__((noreturn, cold, noinline)) static void rt_stop(const char *where, const char *why) {
  rt_flush();
  os_write(2, where, rt_cstr(where));
  os_write(2, ": stopped: ", 11);
  os_write(2, why, rt_cstr(why));
  os_write(2, "\n", 1);
  for (;;) os_exit(101);
}
static void rt_need(i64 n) {
  if (rt_end - rt_top >= n) return;
  u64 more = ((u64)n + 0xFFFFF) & ~0xFFFFFull;
  if ((u64)(rt_end - rt_base) + more > RT_REGION || !os_commit(rt_end, more)) rt_stop("program", "out of memory");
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

/* ---------- objects: every object has one parent ---------- */
/* Objects and blocks live in one region and name each other by 32-bit numbers (units of 8 bytes), so a link costs 4 bytes.
   A new object has no parent until something stores it: a value that is stored at once never enters a block. */
#define HP_REGION (1ull << 35)
#define BLOCKS (1u << 20)
typedef struct { u32 parent, child, next, prev, gen; unsigned char cls, kind, holds; } rt_obj; /* kind: 0 struct or text, 1 list, 2 block. holds: an object, not only text, was stored in it */
typedef struct { u32 gen, at; } ref; /* what a field or an element holds. in this order one shift gives the address */
typedef struct { rt_obj h; char *n, *p, *cap; int cls; } rt_list; /* n and cap are numbers kept as pointers so that writing an int element cannot change them */
static char *hp_base, *hp_top, *hp_end; /* objects */
static char *bf_base, *bf_top, *bf_end; /* the elements of lists */
static void *hp_free[2][160];
static u32 rt_blocks = 1; /* number of the next block; 0 means no parent */
#define AT(i) ((rt_obj *)(hp_base + (u64)(i) * 8))
#define NO(o) ((u32)(((char *)(o) - hp_base) >> 3))
#define BLOCK(b) ((b) * (u32)(sizeof(rt_obj) / 8))

/* sizes: steps of 8 bytes up to 1024, then powers of two */
static inline int hp_class(u64 n) { return n <= 1024 ? (int)((n + 7) / 8) - 1 : 64 - __builtin_clzll(n - 1) - 11 + 128; }
static inline u64 hp_size(int c) { return c < 128 ? ((u64)c + 1) * 8 : 2048ull << (c - 128); }
__attribute__((noinline)) static void *hp_more(int obj, int c) {
  char **top = obj ? &hp_top : &bf_top, **end = obj ? &hp_end : &bf_end, *base = obj ? hp_base : bf_base;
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
static inline void *hp_alloc(int obj, int c) {
  void *r = hp_free[obj][c];
  if (__builtin_expect(!r, 0)) return hp_more(obj, c);
  hp_free[obj][c] = obj ? (((rt_obj *)r)->next ? (void *)AT(((rt_obj *)r)->next) : 0) : *(anyptr *)r;
  return r;
}
static void hp_raw_free(void *p, int c) { *(anyptr *)p = hp_free[0][c]; hp_free[0][c] = p; }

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
__attribute__((returns_nonnull)) static inline void *rt_new(u64 size) {
  int c = hp_class(size);
  rt_obj *o = hp_alloc(1, c);
  any64 *w = (any64 *)(o + 1);
  for (u64 i = 0; i < (size - sizeof(rt_obj) + 7) / 8; i++) w[i] = 0;
  o->parent = o->child = o->next = o->prev = 0;
  o->cls = (unsigned char)c;
  o->kind = o->holds = 0;
  return o;
}
static inline rt_obj *rt_block(void) {
  if (__builtin_expect(rt_blocks == BLOCKS, 0)) rt_stop("program", "too many nested calls");
  rt_obj *b = AT(BLOCK(rt_blocks++));
  b->child = 0;
  b->kind = 2;
  return b;
}
/* end every child of an object or block, without recursion: go down to the first leaf, free it, go on to its neighbor or back up */
__attribute__((noinline)) static void rt_end_all(rt_obj *top) {
  rt_obj *o = AT(top->child);
  top->child = 0;
  for (;;) {
    if (o->child) { rt_obj *c = AT(o->child); o->child = 0; o = c; continue; }
    u32 next = o->next, parent = o->parent;
    if (o->kind == 1 && ((rt_list *)o)->p) hp_raw_free(((rt_list *)o)->p, ((rt_list *)o)->cls);
    void **list = &hp_free[1][o->cls];
    o->gen++;
    o->parent = 0;
    o->next = *list ? NO(*list) : 0;
    *list = o;
    if (next) o = AT(next);
    else if ((o = AT(parent)) == top) return;
  }
}
static inline void rt_end_children(rt_obj *top) { if (top->child) rt_end_all(top); }
static inline void rt_block_end(rt_obj *b) { rt_end_children(b); rt_blocks--; }
/* a new object that a variable is about to hold: the block owns it */
static inline void *rt_own(rt_obj *block, void *v) {
  rt_obj *o = v;
  if (o && !o->parent) rt_attach(block, o);
  return v;
}
/* storing: a new object, or one owned by a block, moves to its new place, unless that place is inside the object itself */
static int rt_inside(rt_obj *to, rt_obj *o) { for (;; to = AT(to->parent)) { if (to == o) return 1; if (!to->parent) return 0; } }
/* the same for an object that is being built: nothing can contain it yet */
static inline ref rt_store_new(rt_obj *to, void *v) {
  rt_obj *o = v;
  if (!o) return (ref){0, 0};
  to->holds = 1;
  if (!o->parent) rt_attach(to, o);
  else if (AT(o->parent)->kind == 2) { rt_detach(o); rt_attach(to, o); }
  return (ref){o->gen, NO(o)};
}
static inline ref rt_store(rt_obj *block, rt_obj *to, void *v) {
  rt_obj *o = v;
  if (!o) return (ref){0, 0};
  to->holds = 1;
  if (!o->parent) rt_attach((o->holds || o == to) && rt_inside(to, o) ? block : to, o);
  else if (AT(o->parent)->kind == 2 && !((o->holds || o == to) && rt_inside(to, o))) { rt_detach(o); rt_attach(to, o); }
  return (ref){o->gen, NO(o)};
}
/* a null ref is {0, 0} and object 0 has gen 1, so one comparison finds both null and ended objects */
__attribute__((noreturn, cold, noinline)) static void rt_bad_ref(ref r, const char *w) { for (;;) rt_stop(w, r.at ? "used an object that has ended" : "used null"); }
__attribute__((returns_nonnull)) static inline void *rt_load_some(ref r, const char *w) { rt_obj *o = AT(r.at); if (__builtin_expect(o->gen != r.gen, 0)) rt_bad_ref(r, w); return o; }
static inline void *rt_load(ref r, const char *w) {
  rt_obj *o = AT(r.at);
  if (__builtin_expect(o->gen == r.gen, 1)) return o;
  if (r.at) rt_bad_ref(r, w);
  return 0;
}
static inline void rt_some(const void *p, const char *w) { if (__builtin_expect(!p, 0)) rt_stop(w, "used null"); }
static str rt_store_text(rt_obj *to, str s) {
  int moving = (s.p >= rt_base && s.p < rt_end) || (s.p >= hp_base && s.p < hp_end);
  if (!moving) return s;
  rt_obj *o = rt_new(sizeof(rt_obj) + (u64)s.n);
  rt_attach(to, o);
  rt_copy((char *)(o + 1), s.p, s.n);
  return (str){(char *)(o + 1), s.n};
}
/* text leaving a function whose objects are about to end */
static str rt_keep_copy(char *mark, str s) {
  if (s.p >= hp_base && s.p < hp_end) {
    rt_top = mark;
    rt_need(s.n);
    rt_copy(mark, s.p, s.n);
    rt_top = mark + s.n;
    return (str){mark, s.n};
  }
  return rt_keep(mark, s);
}

/* ---------- lists ---------- */
static rt_list *rt_list_new(void) { rt_list *l = rt_new(sizeof(rt_list)); l->h.kind = 1; return l; }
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

/* ---------- numbers ---------- */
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
static i64 rt_shl(i64 a, i64 n) { return n < 0 || n > 63 ? 0 : (i64)((u64)a << n); }
static i64 rt_shr(i64 a, i64 n) { return n < 0 || n > 63 ? 0 : (i64)((u64)a >> n); }

/* ---------- text ---------- */
static int rt_cmp(str a, str b) {
  i64 n = a.n < b.n ? a.n : b.n;
  for (i64 i = 0; i < n; i++)
    if (a.p[i] != b.p[i]) return (unsigned char)a.p[i] < (unsigned char)b.p[i] ? -1 : 1;
  return a.n < b.n ? -1 : a.n > b.n;
}
static int rt_eq(str a, str b) { return a.n == b.n && rt_cmp(a, b) == 0; }

static void sb_put(const char *p, i64 n) { rt_need(n); rt_copy(rt_top, p, n); rt_top += n; }
static void sb_c(char c) { sb_put(&c, 1); }
static void sb_fill(char c, i64 n) { while (n-- > 0) sb_c(c); }
static str sb_end(char *s) { return (str){s, rt_top - s}; }
static str rt_join(const rt_list *l, str sep) {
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

/* big integers, only for exact float printing */
typedef struct { int n; u32 w[72]; } big;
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

/* ---------- std.io ---------- */
static void rt_print(str s) {
  if (rt_outn + s.n + 1 > (i64)sizeof rt_out) rt_flush();
  if (s.n + 1 > (i64)sizeof rt_out) os_write(1, s.p, s.n);
  else { rt_copy(rt_out + rt_outn, s.p, s.n); rt_outn += s.n; }
  rt_out[rt_outn++] = '\n';
  if (rt_tty[1]) rt_flush();
}
static void rt_eprint(str s) { rt_flush(); os_write(2, s.p, s.n); os_write(2, "\n", 1); }

/* ---------- start ---------- */
#if defined(__APPLE__)
int main(void) {
#else
void rt_start(void) {
#endif
  rt_tty[1] = os_tty(1);
  rt_tty[2] = os_tty(2);
  rt_base = rt_top = rt_end = os_reserve(RT_REGION);
  hp_base = os_reserve(HP_REGION);
  bf_base = bf_top = bf_end = os_reserve(HP_REGION);
  hp_top = hp_end = hp_base + ((BLOCK((u64)BLOCKS) * 8 + 0xFFFFF) & ~0xFFFFFull);
  if (!rt_base || !hp_base || !bf_base || !os_commit(hp_base, (u64)(hp_top - hp_base))) rt_stop("program", "out of memory");
  AT(0)->gen = 1;
  rt_exit((int)fractal_main());
#if defined(__APPLE__)
  return 0;
#endif
}
/* ---------- program ---------- */
