/* fractal: compiles a Fractal project to C and lets clang make the program.
   parser -> check.c (types, names) -> write.c (C). library.c: the part of the standard library written in C, the rest is in std/.
   Everything it cannot do yet is reported as "not implemented yet", never guessed. */
#define _CRT_SECURE_NO_WARNINGS
#define _GNU_SOURCE /* else Linux hides setenv and realpath from C23 */
#include <ctype.h>
#include <errno.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#define getcwd _getcwd
#define chdir _chdir
#else
#include <dirent.h>
#include <poll.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#endif

static const char runtime_c[] = {
#embed "runtime.c"
    , 0};
static const char unicode_c[] = {
#embed "unicode.c"
    , 0};
static const char library_text[] = { /* std/, packed by build.sh: \1 path \n text */
#embed "library.txt"
    , 0};

#if defined(_WIN32)
/* what is put right is read again by a new process, and this one waits for it: there can be 80 of them. so all its memory is in one heap, that goes before it waits */
static HANDLE heap_;
typedef struct { size_t n, own; } Head; /* in front of each piece. own: it is one of the heap. the small ones are cut from a large one, and stay until all of it goes */
static char *rest_;
static size_t nrest_;
static void *heap_calloc(size_t n, size_t size) {
  size_t all = (n * size + 15) / 16 * 16;
  bool own = all > 4096;
  if (!heap_) heap_ = HeapCreate(0, 0, 0);
  if (!own && nrest_ < all + sizeof(Head)) {
    if (!(rest_ = HeapAlloc(heap_, HEAP_ZERO_MEMORY, 1 << 20))) { nrest_ = 0; return 0; }
    nrest_ = 1 << 20;
  }
  Head *h = own ? HeapAlloc(heap_, HEAP_ZERO_MEMORY, all + sizeof *h) : (Head *)rest_;
  if (!h) return 0;
  if (!own) { rest_ += all + sizeof *h; nrest_ -= all + sizeof *h; }
  *h = (Head){all, own};
  return h + 1;
}
static void *heap_realloc(void *p, size_t n) {
  if (!p) return heap_calloc(1, n);
  Head *h = (Head *)p - 1;
  if (n <= h->n) return p;
  if (h->own) {
    size_t all = (n + 15) / 16 * 16;
    if (!(h = HeapReAlloc(heap_, 0, h, all + sizeof *h))) return 0;
    h->n = all;
    return h + 1;
  }
  void *to = heap_calloc(1, n);
  if (to) memcpy(to, p, h->n);
  return to;
}
static void heap_free(void *p) { if (p && ((Head *)p - 1)->own) HeapFree(heap_, 0, (Head *)p - 1); }
#define malloc(n) heap_calloc(1, n)
#define calloc heap_calloc
#define realloc heap_realloc
#define free heap_free
#endif

/* ---------- small tools ---------- */
static void *need(size_t n) { void *p = calloc(1, n ? n : 1); if (!p) { fputs("fractal: out of memory\n", stderr); exit(2); } return p; }
/* qsort leaves what counts as equal in any order, and another one on each system. here it stays as it was: two changes at one place come one after the other */
static void in_order(void *all, size_t n, size_t size, int (*compare)(const void *, const void *)) {
  char *from = all, *to = need(n * size + 1), *spare = to;
  for (size_t run = 1; run < n; run *= 2) {
    for (size_t at = 0; at < n; at += 2 * run) {
      size_t a = at, middle = at + run < n ? at + run : n, b = middle, end = middle + run < n ? middle + run : n;
      for (size_t k = at; k < end; k++) { bool first = a < middle && (b == end || compare(from + a * size, from + b * size) <= 0); memcpy(to + k * size, from + (first ? a++ : b++) * size, size); }
    }
    char *other = from;
    from = to;
    to = other;
  }
  if (from != all) memcpy(all, from, n * size);
  free(spare);
}
static char *put_together(const char *f, va_list a) { /* most of them only have %s and %d in them, and there are a million of them in a check */
  static char *to;
  static size_t cap;
  size_t n = 0;
  va_list b;
  va_copy(b, a);
  for (const char *p = f; ; p++) {
    char digits[16];
    const char *s = p;
    size_t k = 1;
    if (*p == '%') {
      if (*++p == 's') { s = va_arg(b, const char *); if (!s) s = "(null)"; k = strlen(s); }
      else if (*p == 'd') {
        int v = va_arg(b, int);
        unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
        char *d = digits + sizeof digits;
        do *--d = (char)('0' + u % 10); while (u /= 10);
        if (v < 0) *--d = '-';
        s = d;
        k = (size_t)(digits + sizeof digits - d);
      } else if (*p == '%') s = p;
      else { /* anything else */
        va_end(b);
        va_copy(b, a);
        int all = vsnprintf(0, 0, f, a);
        char *r = need((size_t)all + 1);
        vsnprintf(r, (size_t)all + 1, f, b);
        va_end(b);
        return r;
      }
    } else if (*p) k = strcspn(p, "%");
    if (n + k + 1 > cap) { cap = (n + k + 1) * 2; to = realloc(to, cap); if (!to) { fputs("fractal: out of memory\n", stderr); exit(2); } }
    if (!*p) break;
    memcpy(to + n, s, k);
    n += k;
    if (*s && s == p && *p != '%') p += k - 1;
  }
  va_end(b);
  char *r = need(n + 1);
  memcpy(r, to, n);
  return r;
}
static char *fmt(const char *f, ...) {
  va_list a;
  va_start(a, f);
  char *s = put_together(f, a);
  va_end(a);
  return s;
}
typedef struct { char *p; size_t n, cap; } Buf;
static void put(Buf *b, const char *s) {
  size_t k = strlen(s);
  if (b->n + k + 1 > b->cap) {
    b->cap = (b->n + k + 1) * 2;
    b->p = realloc(b->p, b->cap);
    if (!b->p) exit(2);
  }
  memcpy(b->p + b->n, s, k + 1);
  b->n += k;
}
#define ADD(v, n, x) do { if (((n) & ((n) - 1)) == 0) (v) = realloc((v), sizeof *(v) * (size_t)((n) ? (n) * 2 : 1)); (v)[(n)++] = (x); } while (0)
static bool eq(const char *a, const char *b) { return a && b && !strcmp(a, b); }

/* ---------- files and errors ---------- */
typedef struct { char *path, *dir, *base, *text; bool lib; } File; /* lib: part of the standard library */
static File **files;
static int nfiles, nerrors;
static jmp_buf give_up;

typedef struct { char *path, *text, *msg; int pos, nbefores; bool lib; } Mistake;
static Mistake *errors; /* of this pass, nerrors of them. most are put right and never printed: where they stand in the text as it came is only looked for when they are */
static int nbefores;
static void where_it_came(char **path, char **text, int *pos);
static void report(File *f, int pos, const char *msg) { ADD(errors, nerrors, ((Mistake){f->path, f->text, fmt("%s", msg), pos, nbefores, f->lib})); }
static char *all_errors(void) {
  Buf b = {0};
  put(&b, "");
  for (int k = 0; k < nerrors; k++) {
    int line = 1, col = 1, pos = errors[k].pos, all = nbefores;
    char *path = errors[k].path, *text = errors[k].text;
    nbefores = errors[k].nbefores; /* as it was then */
    if (!errors[k].lib) where_it_came(&path, &text, &pos);
    nbefores = all;
    for (int i = 0; i < pos && text[i]; i++) if (text[i] == '\n') { line++; col = 1; } else col++;
    char *s = fmt("%s:%d:%d: error: %s\n", path, line, col, errors[k].msg);
    if (!strstr(b.p, s)) put(&b, s); /* not the same line in another copy */
  }
  return b.p;
}
static File *lib_file; /* inside a library function a mistake belongs to who called it */
static int lib_at;
static bool unsure; /* a variable of this function has only been null so far, or a mistake was met before something was put into some []: mistakes wait in doubt */
static bool still_open(void);
static File *doubt_f;
static int doubt_at;
static int line_of(File *f, int pos) { int n = 1; for (int i = 0; i < pos; i++) n += f->text[i] == '\n'; return n; }
static void complain(File *f, int pos, char *m) {
  if (f->lib && lib_file && !lib_file->lib) report(lib_file, lib_at, fmt("%s (in %s:%d)", m, f->path, line_of(f, pos)));
  else report(f, pos, m);
}
/* xs.append(1); and thirty lines more like it: a statement that is put right is passed over, and the others of the same function are looked at too, so that
   all of them are put right at once. behind it not everything is known as it will be: only what was already said about another line is put right there */
typedef struct { File *f; int from, to; char *text; } Spot;
static Spot *mends, *weak; /* what can only mean one thing, and how it is written: habits.c. weak: only when there is no other one in the whole program */
static bool in_body, put_off, skipped; /* in_body: the body of a function is checked. put_off: it has a mistake that is put right already, so there is no code for it */
static bool one_each_; /* nothing is put right any more: say the first mistake of each function */
static bool own_text; /* $"{pet}" where Pet has to_string(): it is used, also when nothing else is wrong */
static int nmends, nweak, kept; /* kept: the mends that are sure */
static bool only_checks; /* write_program first looks whether something is put right: then the program begins again, and no code is needed */
static void make_weak(void) { for (int i = kept; i < nmends; i++) ADD(weak, nweak, mends[i]); nmends = kept; }
static char **told_;
static int ntold;
static void begin_body(void) { in_body = !one_each_; put_off = skipped = false; kept = nmends; ntold = 0; }
static char *doubt;
static bool puts_right(const char *m) { /* there was the mistake m. is it put right? */
  if (nmends == kept) return false;
  bool before = !skipped && !doubt;
  for (int i = 0; i < ntold && !before; i++) before = eq(told_[i], m);
  if (!before) { make_weak(); return false; }
  char *copy = fmt("%s", m);
  kept = nmends;
  ADD(told_, ntold, copy);
  return true;
}
static bool put_now; /* the mistake that was just met is put right */
_Noreturn static void fail(File *f, int pos, const char *m, ...) {
  va_list a;
  char buf[2048];
  va_start(a, m);
  vsnprintf(buf, sizeof buf, m, a);
  va_end(a);
  if (!unsure) unsure = still_open();
  put_now = in_body && puts_right(buf) && !unsure;
  if (!unsure) complain(f, pos, buf);
  else if (!doubt) { doubt = fmt("%s", buf); doubt_f = f; doubt_at = pos; }
  longjmp(give_up, 1);
}
static void no_doubt(void) { /* nothing new was learned: the mistake is real */
  unsure = false;
  if (!doubt) return;
  complain(doubt_f, doubt_at, doubt);
  longjmp(give_up, 1);
}

/* ---------- words ---------- */
typedef enum { K_END, K_ID, K_INT, K_FLOAT, K_STR, K_CHAR, K_INTERP, K_SYM } Kind;
static int escape_end(const char *s, int i) { /* behind \n or \u{1F600} */
  int k = i + 3;
  if (s[i + 1] != 'u' || s[i + 2] != '{') return s[i + 1] ? i + 2 : i + 1;
  while (isxdigit((unsigned char)s[k])) k++;
  return s[k] == '}' ? k + 1 : i + 2;
}
static int quoted_end(const char *s, int i) { /* the ' that closes '(' or '\n' at i. i itself when it is no character */
  int k = i + 1;
  if (s[i] != '\'' || !s[k] || s[k] == '\n' || s[k] == '\'') return i;
  if (s[k] == '\\') k = escape_end(s, k); else for (k++; (s[k] & 0xC0) == 0x80; k++) {}
  return s[k] == '\'' ? k : i;
}
static int text_end(const char *s, int i) { /* behind the " that closes the text at i. between its { } there can be a text with { } again */
  bool filled = s[i] == '$';
  int in = 0;
  for (i += filled ? 2 : 1; s[i] && s[i] != '\n'; i++) {
    if (s[i] == '\\') { if (s[i + 1]) i++; continue; }
    if (!in && s[i] == '"') return i + 1;
    if (!filled) continue;
    if (in && quoted_end(s, i) > i) { i = quoted_end(s, i); continue; }
    if (s[i] == '"') { i = text_end(s, i - (s[i - 1] == '$')) - 1; continue; }
    if (!in && (s[i] == '{' || s[i] == '}') && s[i + 1] == s[i]) { i++; continue; }
    if (s[i] == '{') in++;
    if (s[i] == '}' && in) in--;
  }
  return i;
}
typedef struct { Kind k; int at, end; char *s; int64_t i; double f; } Tok;
typedef struct { File *f; Tok *t; int n, p; } Lex;

static char *slice(const char *s, int a, int b) { char *r = need((size_t)(b - a) + 1); memcpy(r, s + a, (size_t)(b - a)); return r; }

/* numbers that need more than 64 bits: two halves */
static bool one_digit(uint64_t *high, uint64_t *low, int base, int digit) { /* one more digit. false: it does not fit in an i128 any more */
  uint64_t a = (*low & 0xffffffff) * (uint64_t)base + (uint64_t)digit, b = (*low >> 32) * (uint64_t)base + (a >> 32), c = (*high & 0xffffffff) * (uint64_t)base + (b >> 32), d = (*high >> 32) * (uint64_t)base + (c >> 32);
  if (d >> 32 || (d >> 31 && (d != 1ull << 31 || (c & 0xffffffff) || (b & 0xffffffff) || (a & 0xffffffff)))) return false;
  *low = b << 32 | (a & 0xffffffff);
  *high = d << 32 | (c & 0xffffffff);
  return true;
}
static char *big_text(uint64_t high, uint64_t low) { /* C */
  char *r = need(100);
  snprintf(r, 100, "(i128)((u128)0x%llxull << 64 | 0x%llxull)", (unsigned long long)high, (unsigned long long)low);
  return r;
}

static char *unescape(File *f, int a, int b, bool braces, int *len) {
  const char *s = f->text;
  char *r = need((size_t)(b - a) + 1);
  int n = 0;
  for (int i = a; i < b; i++) {
    if (braces && (s[i] == '{' || s[i] == '}')) { r[n++] = s[i++]; continue; }
    if (s[i] != '\\') { r[n++] = s[i]; continue; }
    switch (s[++i]) {
    case 'n': r[n++] = '\n'; break;
    case 't': r[n++] = '\t'; break;
    case 'r': r[n++] = '\r'; break;
    case '0': r[n++] = 0; break;
    case '"': case '\'': case '\\': r[n++] = s[i]; break;
    case 'u': {
      char *e;
      if (s[i + 1] != '{') fail(f, i, "write \\u{1F600}");
      unsigned long c = strtoul(s + i + 2, &e, 16);
      if (*e != '}' || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000)) fail(f, i, "not a Unicode character");
      i = (int)(e - s);
      if (c < 0x80) r[n++] = (char)c;
      else if (c < 0x800) { r[n++] = (char)(0xC0 | c >> 6); r[n++] = (char)(0x80 | (c & 63)); }
      else if (c < 0x10000) { r[n++] = (char)(0xE0 | c >> 12); r[n++] = (char)(0x80 | (c >> 6 & 63)); r[n++] = (char)(0x80 | (c & 63)); }
      else { r[n++] = (char)(0xF0 | c >> 18); r[n++] = (char)(0x80 | (c >> 12 & 63)); r[n++] = (char)(0x80 | (c >> 6 & 63)); r[n++] = (char)(0x80 | (c & 63)); }
      break;
    }
    case '{': case '}': if (braces) { r[n++] = s[i]; break; } /* $"\{": {{ */ /* fall through */
    default: fail(f, i - 1, "there is no \\%c in a text: write \\\\%c", s[i], s[i]);
    }
  }
  *len = n;
  return r;
}

static void lex(Lex *L, File *f, int a, int b) { /* spaces and line ends mean nothing */
  const char *s = f->text;
  int i = a;
  L->f = f;
  L->t = 0;
  L->n = L->p = 0;
#define PUSH(K, A, B) do { Tok t = {.k = (K), .at = (A), .end = (B)}; ADD(L->t, L->n, t); } while (0)
  while (i < b) {
    char c = s[i];
    if (c == ' ' || c == '\n' || c == '\t') { i++; continue; }
    if (c == '#' || (c == '/' && s[i + 1] == '/')) fail(f, i, "no comments in Fractal");
    int at = i;
    if (isalpha((unsigned char)c) || c == '_') {
      while (i < b && (isalnum((unsigned char)s[i]) || s[i] == '_')) i++;
      PUSH(K_ID, at, i);
      L->t[L->n - 1].s = slice(s, at, i);
      continue;
    }
    if (isdigit((unsigned char)c)) {
      char d[80];
      int n = 0, base = 10;
      bool real = false;
      if (c == '0' && s[i + 1] == 'x') { base = 16; i += 2; }
      else if (c == '0' && s[i + 1] == 'b') { base = 2; i += 2; }
      while (i < b && n < 78) {
        if (s[i] == '_') i++;
        else if (base == 16 ? isxdigit((unsigned char)s[i]) : isdigit((unsigned char)s[i])) d[n++] = s[i++];
        else if (base == 10 && !real && s[i] == '.' && isdigit((unsigned char)s[i + 1])) { real = true; d[n++] = s[i++]; }
        else break;
      }
      if (base == 10 && (s[i] == 'e' || s[i] == 'E') && (isdigit((unsigned char)s[i + 1]) || ((s[i + 1] == '-' || s[i + 1] == '+') && isdigit((unsigned char)s[i + 2])))) {
        real = true;
        d[n++] = s[i++];
        if (s[i] == '+' || s[i] == '-') d[n++] = s[i++];
        while (i < b && n < 78 && isdigit((unsigned char)s[i])) d[n++] = s[i++];
      }
      d[n] = 0;
      if (!n || isalpha((unsigned char)s[i])) fail(f, at, s[i] == 'm' || s[i] == 'M' ? "there is no decimal: count money in cents with int, or use a float, 2.5" : "not a number: they are written without letters behind them, 5 or 2.5");
      errno = 0;
      uint64_t high = 0, low = 0;
      for (int k = 0; !real && k < n; k++) {
        int digit = isdigit((unsigned char)d[k]) ? d[k] - '0' : (d[k] | 32) - 'a' + 10;
        if (!one_digit(&high, &low, base, digit)) fail(f, at, "this number does not fit in 128 bits");
      }
      PUSH(real ? K_FLOAT : K_INT, at, i);
      if (real) { L->t[L->n - 1].f = strtod(d, 0); continue; }
      L->t[L->n - 1].i = (int64_t)low;
      if (high || (base == 10 && low >> 63)) L->t[L->n - 1].s = big_text(high, low); /* only i128 and u64 hold it */
      else if (low >> 63) L->t[L->n - 1].f = 1; /* 0xffffffffffffffff is -1, and in an i128 it is not */
      continue;
    }
    if (c == '\'') {
      for (i++; i < b && s[i] != '\'' && s[i] != '\n'; i++) if (s[i] == '\\') i++;
      if (i >= b || s[i] != '\'') fail(f, at, "a character is not closed");
      int n;
      const unsigned char *u = (const unsigned char *)unescape(f, at + 1, i, false, &n);
      int k = n < 1 ? 0 : u[0] < 0x80 ? 1 : u[0] < 0xE0 ? 2 : u[0] < 0xF0 ? 3 : 4;
      if (n < 1 || n != k) fail(f, at, "one character between ' and '. text is written \"...\"");
      i++;
      PUSH(K_CHAR, at, i);
      L->t[L->n - 1].i = k == 1 ? u[0] : k == 2 ? (u[0] & 31) << 6 | (u[1] & 63) : k == 3 ? (u[0] & 15) << 12 | (u[1] & 63) << 6 | (u[2] & 63) : (u[0] & 7) << 18 | (u[1] & 63) << 12 | (u[2] & 63) << 6 | (u[3] & 63);
      continue;
    }
    if (c == '"' || (c == '$' && s[i + 1] == '"')) {
      bool interp = c == '$';
      int in = 0;
      i += interp ? 2 : 1;
      int from = i;
      for (;; i++) {
        if (i >= b || s[i] == '\n') fail(f, at, "text is not closed. a line end in it is written \\n");
        if (s[i] == '\\') { i = escape_end(s, i) - 1; continue; }
        if (!in && s[i] == '"') break;
        if (!interp) continue;
        if (in && quoted_end(s, i) > i) { i = quoted_end(s, i); continue; }
        if (in && s[i] == '"') { i = text_end(s, i - (s[i - 1] == '$')) - 1; continue; }
        if (!in && (s[i] == '{' || s[i] == '}') && s[i + 1] == s[i]) { i++; continue; }
        if (s[i] == '{') in++;
        if (s[i] == '}' && --in < 0) fail(f, i, "write }} for a brace in text");
      }
      PUSH(interp ? K_INTERP : K_STR, from, i);
      if (!interp) { int n; L->t[L->n - 1].s = unescape(f, from, i, false, &n); L->t[L->n - 1].i = n; }
      i++;
      continue;
    }
    static const char *two[] = {"==", "!=", "<=", ">=", "&&", "||", "..", 0};
    int len = 1;
    for (int k = 0; two[k]; k++) if (!strncmp(s + i, two[k], 2)) len = 2;
    if (len == 1 && !strchr("+-*/%<>!=|()[]{},.:;_", c)) fail(f, i, c == '?' ? "'%c' does not work at this place%s" : "'%c' is not used in Fractal%s", c, c == '?' ? s[i + 1] == '.' ? ": write q=find(x); in a line of its own before it, and then q!=null&&q.name" : s[i + 1] == '?' ? ": write x=a??b; in a line of its own before it" : ": write x=c?a:b; in a line of its own before it" : c == '&' ? ": bits.and(a,b)" : c == '^' ? ": math.power(x,n), or bits.xor(a,b)" : c == '~' ? ": bits.not(a)" : c == '@' ? ": there are no decorators" : c == '`' ? ": text is written \"...\"" : "");
    i += len;
    PUSH(K_SYM, at, i);
    L->t[L->n - 1].s = slice(s, at, i);
  }
  PUSH(K_END, b, b);
}

/* ---------- the two looks of the same code ---------- */
/* packed: what is stored and what an AI reads. no indentation, a space only between two words, one statement per line.
   open: what a person reads. both come from the words alone, so nothing else can change. */
static void look(Buf *b, File *f, int from, int to, bool open, bool part);
static void look_text(Buf *b, File *f, Tok *t, bool open) { /* code inside $"..." */
  const char *s = f->text;
  int i = t->at, done = i;
  while (i < t->end) {
    if (s[i] == '\\') { i = escape_end(s, i); continue; }
    if ((s[i] == '{' || s[i] == '}') && s[i + 1] == s[i]) { i += 2; continue; }
    if (s[i] != '{') { i++; continue; }
    put(b, slice(s, done, ++i));
    int a = i, depth = 0;
    for (; depth || (s[i] != '}' && s[i] != ',' && s[i] != ':'); i++) {
      if (i >= t->end || depth < 0) { put(b, slice(s, a, t->end)); return; } /* {a)}: the parser says it */
      if (quoted_end(s, i) > i) { i = quoted_end(s, i); continue; }
      if (s[i] == '"') { i = text_end(s, i - (s[i - 1] == '$')) - 1; continue; }
      if (s[i] == '(' || s[i] == '[') depth++;
      if (s[i] == ')' || s[i] == ']') depth--;
    }
    look(b, f, a, i, open, true);
    done = i;
    while (s[i] != '}') i++;
  }
  put(b, slice(s, done, t->end));
}
static bool takes_types(Tok *t) { /* Map<K,V> */
  static const char *w[] = {"Map", "Set", "Result", "Task", "Channel", "Ptr", 0};
  if (t && t->k == K_ID) for (int i = 0; w[i]; i++) if (eq(t->s, w[i])) return true;
  return false;
}
static void look(Buf *b, File *f, int from, int to, bool open, bool part) {
  Lex L;
  lex(&L, f, from, to);
  enum { CODE, TYPE, CASES } in[256] = {CODE}; /* what each open { holds */
  int level = 0, round = 0, tests = 0, item = 0, generic = 0;
  bool line = true, was_function = false;
  for (int i = 0; L.t[i].k != K_END; i++) {
    Tok *t = &L.t[i], *p = i ? t - 1 : 0, *n = t + 1;
    bool sym = t->k == K_SYM, after = p && p->k == K_SYM;
#define S(T, X) ((T) && (T)->k == K_SYM && eq((T)->s, X))
#define W(T, X) ((T) && (T)->k == K_ID && eq((T)->s, X))
    bool wordy = !sym, before = p && !after;
    if (S(t, "}") && level) level--;
    if (line) {
      item = i;
      if (open && !part && !level && W(t, "test") && !tests++) put(b, "\n");
      if (open && level && in[level] == TYPE && !S(t, "}") && !W(t, "test")) { /* functions and types inside a type stand apart */
        bool function = false;
        for (int k = i; L.t[k].k != K_END && !S(&L.t[k], ";") && !function; k++) function = S(&L.t[k], "{") || (S(&L.t[k], "(") && k > i && L.t[k - 1].k == K_ID && L.t[k + 1].k != K_END);
        if (!S(p, "{") && (function || was_function)) put(b, "\n");
        was_function = function;
      }
    }
    if (line && open && !part) for (int k = 0; k < level; k++) put(b, "  ");
    bool space = wordy && before;
    bool opens = S(t, "<") && takes_types(p), closes = generic && S(t, ">");
    if (open && p && !line && !opens && !closes) {
      static const char *both[] = {"+", "-", "*", "/", "%", "<", ">", "<=", ">=", "==", "!=", "&&", "||", "=", "|", 0};
      bool sign = S(p, "-") && (i < 2 || (L.t[i - 2].k == K_SYM && !S(&L.t[i - 2], ")") && !S(&L.t[i - 2], "]")) || W(&L.t[i - 2], "return"));
      bool typed = S(p, "<") && i > 1 && takes_types(&L.t[i - 2]);
      for (int k = 0; both[k] && !(typed || (S(p, ">") && !wordy)); k++) space |= S(t, both[k]) || (S(p, both[k]) && !sign);
      if (S(t, "-") && after && (S(p, "(") || S(p, "["))) space = false;
      space |= S(p, ",") || S(p, ":") || S(t, "{");
      if (p->k == K_ID && (S(t, "(") || S(t, "!") || S(t, "["))) {
        static const char *w[] = {"if", "while", "for", "match", "return", "in", "test", "where", 0};
        for (int k = 0; w[k]; k++) space |= eq(p->s, w[k]);
      }
      space |= wordy && (S(p, "]") || S(p, ")") || S(p, "}"));
    }
    if (S(t, "-") && S(p, "-")) space = !(p->end == t->at && (i < 2 || (L.t[i - 2].k == K_SYM && !S(&L.t[i - 2], ")") && !S(&L.t[i - 2], "]")) || W(&L.t[i - 2], "return"))); /* --x stays, and is refused */
    if (space && !line) put(b, " ");
    line = false;
    if (t->k == K_INTERP) { put(b, "$\""); look_text(b, f, t, open); put(b, "\""); }
    else if (t->k == K_STR) { put(b, "\""); put(b, slice(f->text, t->at, t->end)); put(b, "\""); }
    else put(b, slice(f->text, t->at, t->end));
    if (opens) generic++;
    if (closes) generic--;
    if (S(t, "(") || S(t, "[")) round++;
    if (S(t, ")") || S(t, "]")) round--;
    if (S(t, "{") && level < 255) { Tok *k = &L.t[item]; if (W(k, "public")) k++; in[++level] = W(k, "struct") ? TYPE : W(k, "enum") ? CASES : CODE; }
    if (part || round || n->k == K_END) continue;
    if (S(t, "}") && W(n, "else")) { if (open) put(b, " "); continue; }
    if (S(t, "{") && S(n, "}")) continue;
    bool cases = level && in[level] == CASES;
    if (S(t, ";") && cases) in[level] = TYPE;
    if (S(t, ";") || S(t, "{") || S(t, "}") || (cases && (S(n, "}") || (open && S(t, ","))))) { put(b, "\n"); line = true; }
  }
  if (!part) put(b, "\n");
}

/* ---------- tree ---------- */
typedef enum { T_NONE, T_INT, T_FLOAT, T_BOOL, T_CHAR, T_TEXT, T_LIST, T_MAP, T_SET, T_STRUCT, T_ENUM, T_RESULT, T_TASK, T_CHANNEL, T_FN, T_PTR, T_MAYBE, T_NULL, T_OPEN } TKind;
typedef struct Type Type;
typedef struct Def Def;
typedef struct Node Node;
/* T_INT and T_FLOAT: w = bits in a field or an element, negative when unsigned, 0 = the usual 64. u64 and i128 have theirs in a variable too.
   of: the element, the value of a Map, the Ok of a Result, the result of a function, what a T_MAYBE is when it is not null.
   key: the key of a Map, the Err of a Result.  T_FN with def or lib: this very function, so calls go straight to it.
   T_PTR: of = what it points to, 0 when nobody said. always can be null.
   from: the code that made the list, Map or Result, or, if written, the type in a definition: that is where it says that it holds null. */
struct Type { TKind k; int w; Type *of, *key; Def *def; Type **in; int nin, lib; Node *from; bool written; };
static Type t_none = {T_NONE}, t_int = {T_INT}, t_u64 = {T_INT, .w = -64}, t_i128 = {T_INT, .w = 128}, t_float = {T_FLOAT}, t_bool = {T_BOOL}, t_char = {T_CHAR}, t_text = {T_TEXT}, t_null = {T_NULL};

/* what is known about a value, see lifetime.c. lo, hi: the longest and the shortest it may live. in: the longest that something in it may live. need: how long that is needed.
   is, part, holds: it may be this parameter, a part of it, or have something of it inside */
typedef struct { int lo, hi, in, need; uint64_t is, part, holds; } Life;
typedef struct Slot {
  int id;
  char *name;
  Type *type;
  bool param, grows; /* grows: text that is made longer with s=$"{s}..." */
  int home, need, inner, site, pull, loop; /* levels: where it is declared, how long its value is needed, and what is in that. the outermost loop that gives it a new value. who else needs that */
  Life life;
  bool again, mine; /* again: in each round of `loop` it gets a new object, and nothing else has the old one. mine: a C variable knows whether the loop made it */
  struct Slot *feeds; /* its value goes to such a variable */
  uint64_t up; /* it may go into something that was there before: see demand() */
  bool changes; struct Node *first, *put, *into; /* it gets another value. the one place that puts it into an object, and that object */
  int leaks; bool mixed; Node *sink; /* who else refers to its value, see leaks(). mixed: it is not always something new. sink: the one place that it is put into */
  struct Field *in_case; /* match(v){Many(items){...}} */
  Node *by; /* the line that begins it. a variable with the same name in another block is another one */
  bool outs, twice, stored; /* c=undo.pop(); outs: a line gives it what left a list. twice: the same value can be put into two places. stored: it is put into one */
  bool asks; Node *sure; /* asks: a C variable says whether nothing else has its value. sure: the only line that puts it anywhere, and that always comes */
  bool in_branch; /* the statement that branches_own() looks at gives it a value */
  bool looked; /* alone() and deep() are at it: a=b;b=a; */
  Node *turns; bool turns_more; /* the loop, in the block that it begins in, that gives it new values. more: there are several */
  Node *stands; bool within, made; /* row=rows[i]; what it is, or what it is something of. made: it can be a new one too */
  Node *fixed; bool not_fixed; /* steps=[-1,1,-w,w]; and nothing changes it or gets hold of it */
  bool lone, not_lone, renewed; /* word=[]; nothing but this variable ever refers to its list: there is one, and it becomes empty. renewed: in a loop */
  int reads; /* a whole number: how often it is read where a float with the same value could give something else */
  Node *goal, *filled; /* this.shots=next; the one such line, and the one that puts what was in this.shots before into next */
} Slot;
typedef struct { char *name; Slot *slot; bool mixed, gone, unset, some; Type *was; } Var; /* unset: some way that leads here gave it no value. some: could hold null, but does not here */
typedef struct Inst Inst;
typedef enum {
  N_INT, N_FLOAT, N_BOOL, N_CHAR, N_TEXT, N_NULL, N_NAME, N_KNOWN, N_SOME, N_SLICE, N_TRY, N_SPAWN, N_FN, N_CASE, N_CAST, N_DESTROY, N_INTERP, N_CALL, N_BUILD, N_FIELD, N_INDEX, N_LIST, N_COMP, N_RANGE, N_NEG, N_NOT, N_BIN,
  N_SET, N_IF, N_WHILE, N_FOR, N_BREAK, N_CONTINUE, N_RETURN, N_EXPR, N_BLOCK, N_MATCH, N_ARM
} NKind;
typedef struct Field Field;
struct Node {
  NKind k;
  int at, i, n;
  Node *a, *b, *c, *d;
  Node **kids;
  char *s, *fmt, **names;
  int64_t v;
  double f;
  bool safe;    /* an index already proven to be in range */
  bool some;    /* a variable that could hold null, but does not here */
  int outside;  /* a loop: how many variables there are outside of it. a variable that is set: its place among all */
  Var *before;  /* a loop: these variables */
  /* filled by check */
  Type *t;
  Slot *slot;
  Inst *inst;
  Def *foreign; /* a call of this C function */
  Node *te;     /* Enemy[].from_json(text): the type */
  bool floats;  /* float[] xs=...; Map<string,float> m=...; there has to be a float in it: see still_whole. int[] xs=...; where the project has an i128: there must be none in it */
  Node *value; /* constant */
  Field *field; /* the field this reads, or the case it names */
  Type *hint, *hint_key; int epoch; /* what a later line of the same function told about it */
  int nulls; /* what it makes holds null: in this epoch. in a written type: not 0 */
  /* filled by lifetime.c, for what makes an object */
  int level, inner; /* how many loops are around the block that owns it, and how long what is in it is needed */
  bool inside;  /* it belongs to what it is written in */
  Node *block;  /* a statement: the block it stands in */
  Node *goes;   /* it is put into this at once, and made where that lives */
  bool sole;    /* nothing else will refer to it: it ends with that */
  bool lent;    /* job of finish(job,done): when nothing but variables refers to it, done can have it */
  bool take;    /* what is put into an object here belongs to it from now on */
  Node *copy;   /* best=v; in a loop: stands for the value of an enum that the variable gets for itself */
  Node *over;   /* redo.push(undo.pop()); this pop. nothing but undo refered to it, so it can belong to redo now */
  Slot *asks;   /* redo.push(c); the same for a variable */
  Def *says;    /* Boss(..x): what x is as it is written, see narrowed() */
  Slot *tells;  /* the same, but other places may know what is in redo, so it does not belong to that: it stays until the block of c ends, and not until c gets another value */
  char *left;   /* C, of that pop: did it belong to undo? */
  int lets;     /* of that pop. 1: somebody asks `left`. 2: and takes it for sure, so it stays where it is until then */
  bool had;     /* return c; it was put somewhere before */
  bool copies;  /* an enum value is put into an object here, and something else has it too: it gets its own, as it would with a number or a text */
  uint64_t *lost; /* of a loop: a bit for each type of which something can lose its place in it, see can_end() */
  bool swaps;   /* t=a[i];a[i]=a[j];a[j]=t; one of the two that give: the list has the same things after it */
  bool filters; /* this.shots=[s for(s in this.shots) if(s.on)]; what stays belongs to the new list */
  Node *round;  /* a call: the loop around it */
  Field *whole; /* a name: the field of a new object that it goes into */
  uint64_t up;  /* like Slot.up */
  bool fits, sound; /* it, or what is in it, is known to outlive what holds it */
  Slot *carried;
  char *into;   /* C: the block or the object that it is made in */
  char *lone;   /* C: a list that nobody needs any more. what makes this one empties it and takes it */
  char *put;    /* C: a push in a loop that made room for all of them: where the next one goes */
};
struct Field { char *name; int at; Node *where; Type *t; bool remove, numbered; Node *te; Field *sub; int nsub; Def *by; int asks, leaks; bool varies; /* a line of the program gives it another value */ char *preset; int preset_from, preset_to; }; /* sub: the values of an enum case. by: the type it was written in. asks: 2 when the function compares this parameter with null, 1 when not */
typedef struct { Field *f; int how; } Lent;
typedef enum { D_FUNCTION, D_STRUCT, D_ENUM, D_CONST } DKind;
struct Def {
  DKind k;
  File *f;
  int at;
  char *name, *full; /* full: with its codespace, see full_name */
  Field *fields; int nfields;
  Node *ret, *where, *body;
  Node **tests; int ntests;
  char **from; int nfrom;
  Def **origin;
  Def *limit; Type *base;   /* struct Health from int where it>=0{}: the function that checks a value, and what it is */
  int preset_from, preset_to; /* int stock=2; in a struct: where =2 stands. each Item(...) that leaves it out gets it, and it goes (mend_left_out) */
  Def *outer;               /* the struct or enum it was written in */
  Def *next;                /* see bucket_of */
  Def **members; int nmembers; /* functions, types and constants written in it */
  char **gone; int ngone;      /* members of the originals that this copy leaves out */
  int state; /* 0 new, 1 resolving, 2 done */
  Type type;
  Type *t;
  int id;
  bool data;  /* an enum with a case that holds values: an object, like a struct */
  bool null;  /* a function that can give null */
  bool ends;  /* a function that can destroy something */
  bool mortal; /* a type of which some destroy of the program ends an object */
  bool drops; /* a function that can do that, or take a text out of its place */
  Life gives; /* what its result has to do with its parameters */
  uint64_t *keeps; /* for each parameter: into which ones it, or something of it, is put. 64 further on: only it, not something of it. the last of each stands for what the function gives */
  uint64_t leaks[3]; /* a bit for each parameter: something else refers to it, to something in it, or to something behind a field of that, after the call */
  Lent *lends; int nlends; /* it returns what this field holds, or an element of that. see leaks() */
  uint64_t stands_in; /* a bit for each parameter: it is in something new that is given, itself and not only a part of it */
  uint64_t takes, shared; /* a bit for each parameter: it is put into one object, that it belongs to then. some call gives it what something else knows */
  bool valued; /* used as a value: nobody knows who calls it */
  uint64_t lost[4]; /* a bit for each type of which something can lose its place while it runs */
  uint64_t asked, common; int deep[16]; /* a bit for each parameter: is it the only list or Map that refers to what is in it? common: not in every call. deep: how many lists that one is in, see alone() */
  bool no_fill; /* it gives a list of numbers, but not one that its caller could have made for it: see fills() */
  bool known; /* something else can refer to what it gives */
  bool others, hands; /* Job next(){return this.jobs.remove(0);} hands: it gives what it took out of a list. others: not in every return, something else may refer to that */
  bool old_result; /* the Result it gives may have existed before */
  Def **kept; int nkept; /* the copies of this struct that are kept in places declared as this one */
  bool family; /* it is one of them, or has some: its objects say what they are */
  bool limits; /* the function that checks a value for a struct with a condition */
  bool flat, changed; /* flat: small, nothing but numbers in it, and never changed. it stands where it is kept and is no object. changed: it cannot be that */
};
struct Inst { Def *d; Type **pt, **env; Type *rt; int id; File *f; int at; bool chooses, spawned, often, once; char *head; }; /* f, at: who first asked for it. chooses: looks at what the object is and calls the function of that copy */
static Def **defs;
static int ndefs;

/* ---------- parser ---------- */
static Tok *cur(Lex *L) { return &L->t[L->p]; }
static bool is(Lex *L, const char *s) { Tok *t = cur(L); return (t->k == K_SYM || t->k == K_ID) && eq(t->s, s); }
static bool got(Lex *L, const char *s) { if (is(L, s)) { L->p++; return true; } return false; }
static const char *seen(Lex *L) {
  Tok *t = cur(L);
  switch (t->k) {
  case K_END: return "the end";
  default: return fmt("'%s'", slice(L->f->text, t->at, t->end));
  }
}
/* what other languages have and this one has not: say at once how it is written here */
static void habit(File *f, int at, const char *w) {
  if (eq(w, "new")) {
    const char *next = f->text + at;
    while (islower((unsigned char)*next) || isspace((unsigned char)*next)) next++;
    if (!strncmp(next, "SortedDictionary", 16) || !strncmp(next, "SortedList", 10) || !strncmp(next, "SortedSet", 9)) fail(f, at, "nothing here keeps itself sorted: a Map or a Set, and to go over it ks=m.keys();ks.sort();for(k in ks){...}. a Set: ks=[v for v in s]");
  }
  static const char *known_[][2] = {
    {"u128", "the largest whole numbers are in an i128, up to 38 digits: i128 x=...;"}, {"UInt128", "the largest whole numbers are in an i128, up to 38 digits: i128 x=...;"}, {"BigInteger", "the largest whole numbers are in an i128, up to 38 digits: i128 x=...;"}, {"BigInt", "the largest whole numbers are in an i128, up to 38 digits: i128 x=...;"},
    {"not", "write !x"}, {"and", "write &&"}, {"or", "write ||"}, {"True", "write true"}, {"False", "write false"},
    {"None", "write null"}, {"nil", "write null"}, {"NULL", "write null"}, {"nullptr", "write null"}, {"undefined", "write null"},
    {"do", "there is no do: while(true){... if(c){break;}}"},
    {"throw", "there are no exceptions: return Err(e);"}, {"raise", "there are no exceptions: return Err(e);"}, {"catch", "there are no exceptions: match(result){Ok(x){...}Err(e){...}}"}, {"except", "there are no exceptions: match(result){Ok(x){...}Err(e){...}}"},
    {"new", "write Name(field:value), without new"}, {"delete", "write destroy(x);"}, {"free", "write destroy(x);"}, {"del", "write destroy(x);"},
    {"switch", "write match(x){PATTERN{...}PATTERN{...}}"}, {"case", "write match(x){PATTERN{...}PATTERN{...}}"}, {"foreach", "write for(x in xs){...}"},
    {"elif", "write else if(...){...}"}, {"elseif", "write else if(...){...}"}, {"elsif", "write else if(...){...}"}, {"pass", "an empty block is { }"},
    {"self", "write this"}, {"super", "write base"}, {"class", "write struct"}, {"interface", "write struct: a function without a body has to be written by every copy"}, {"trait", "write struct: a function without a body has to be written by every copy"},
    {"extends", "write struct Boss from Enemy{...}"}, {"implements", "write struct Boss from Enemy{...}"},
    {"import", "there are no imports: everything is found by its name"}, {"using", "there are no imports: everything is found by its name"}, {"include", "there are no imports: everything is found by its name"},
    {"def", "write the type of the result first: int name(int x){...}. no result: void"}, {"fn", "write the type of the result first: int name(int x){...}. no result: void"}, {"func", "write the type of the result first: int name(int x){...}. no result: void"}, {"fun", "write the type of the result first: int name(int x){...}. no result: void"},
    {"lambda", "no lambdas: write [x.price for x in cards if x.price>5], cards.sort_by([x.price for x in cards]), or a function and give its name"},
    {"is", "nothing asks for a type here: write a function that every copy has in its own way, or an enum"}, {"instanceof", "nothing asks for a type here: write a function that every copy has in its own way, or an enum"}, {"typeof", "nothing asks for a type here: write a function that every copy has in its own way, or an enum"},
    {"as", "no casts: mixed numbers compute together. from float to int: math.floor(x) math.round(x)"}, {"int", "no casts: math.floor(x) math.round(x) text.parse_int()"}, {"float", "no casts: mixed numbers compute together, x*1.0 is a float. text.parse_float()"}, {"string", "write $\"{x}\""}, {"str", "write $\"{x}\""}, {"bool", "no casts: write x!=0"},
    {"len", "write x.length()"}, {"range", "write a..b"}, {"yield", "a function gives its values at once: fill a list, xs.push(x);, and return it"}, {"static", "there is no static: a function without an object stands on its own, and what everybody changes is in an object that you hand on"},
    {"private", "everything in a project can be seen: leave it out"}, {"protected", "everything in a project can be seen: leave it out"}, {"override", "a function with the same name takes the place of the original's: leave it out"}, {"virtual", "a function with the same name takes the place of the original's: leave it out"}, {"abstract", "a function without a body has to be written by every copy: int area();"},
    {"async", "leave it out: task=spawn f(x); runs f at the same time"}, {"await", "write task.join()"}, {"go", "write task=spawn f(x);"}, {"thread", "write task=spawn f(x);"}, {"Thread", "write task=spawn f(x);"}, {"Promise", "write task=spawn f(x);"}, {"Future", "write task=spawn f(x);"},
    {"Mutex", "tasks share nothing, so nothing is locked: join() or a Channel brings results together"}, {"Lock", "tasks share nothing, so nothing is locked: join() or a Channel brings results together"}, {"lock", "tasks share nothing, so nothing is locked: join() or a Channel brings results together"}, {"synchronized", "tasks share nothing, so nothing is locked: join() or a Channel brings results together"}, {"atomic", "tasks share nothing, so nothing is locked: join() or a Channel brings results together"}, {"Chan", "write Channel"}, {"assert", "write test f(x)==y; behind the function, or a where"},
    {"input", "write io.read_line()"}, {"printf", "write io.print($\"{x}\")"}, {"println", "write io.print(s)"}, {"puts", "write io.print(s)"}, {"echo", "write io.print(s)"}, {"console", "write io.print(s)"}, {"Console", "write io.print(s)"}, {"System", "write io.print(s)"}, {"std", "the library is called by its codespace: io.print(s) math.power(x,2)"},
    {"dict", "write Map()"}, {"HashMap", "write Map()"}, {"Dictionary", "write Map()"}, {"HashSet", "write Set()"}, {"List", "write []"}, {"Array", "write []"}, {"Vec", "write []"}, {"vector", "write []"}};
  for (size_t i = 0; i < sizeof known_ / sizeof *known_; i++) if (eq(w, known_[i][0])) fail(f, at, "%s is not a word of Fractal: %s", w, known_[i][1]);
}
static bool symbol(Tok *t, const char *s) { return t->k == K_SYM && eq(t->s, s); }
static void habits(Lex *L) { /* something else was expected here: is it a habit from another language? */
  Tok *t = cur(L), *p = L->p ? t - 1 : t, *pp = L->p > 1 ? t - 2 : t, *first_ = t;
  while (first_ > L->t && !(first_[-1].k == K_SYM && strchr(";{}", *first_[-1].s))) first_--;
  Tok *look_at[] = {t, p, first_};
  if (symbol(t, ",") && symbol(pp, "<") && L->p > 2 && t[-3].k == K_ID) fail(L->f, t[-3].at, "write m=Map(); what goes in says the types. only fields, parameters and results are written with a type");
  if (symbol(t, "/") && symbol(t + 1, "*")) fail(L->f, t->at, "no comments in Fractal");
  for (Tok *k = t > L->t + 1 ? t - 2 : L->t; k <= t; k++) if (k->k == K_ID && (eq(k->s, "out") || eq(k->s, "ref")) && k[1].k == K_ID) fail(L->f, k->at, "there is no %s: a function gives its result back. several values: a struct. what can fail: a Result, or null", k->s);
  if (symbol(p, "(") && pp->k == K_ID && L->p > 2 && t->k == K_ID && t[1].k == K_ID && strchr("{};", t[-3].k == K_SYM ? *t[-3].s : '(')) fail(L->f, pp->at, "a function says the type of its result first, or void. what a constructor does is a function of its own: Item make_item(string name){...return Item(name:name);}");
  if (symbol(t, "=") && symbol(t + 1, ">")) fail(L->f, t->at, "no lambdas: [x.price for x in cards if x.price>5]. sorted: ys=xs.clone();ys.sort_by([y.price for y in ys]);, or by two keys with a function of the struct: Comparison compare(Card other){...} and ys.sort()");
  if (symbol(t, ">") && symbol(p, ">")) fail(L->f, p->at, "write bits.shift_right_signed(a,n). bits.shift_right(a,n): 0 comes in from the left, also when a<0");
  if (symbol(t, ">=") && symbol(p, ">")) fail(L->f, p->at, "write a=bits.shift_right_signed(a,n);. bits.shift_right(a,n): 0 comes in from the left, also when a<0");
  if (symbol(t, "{") && p->k == K_ID && eq(p->s, "try")) fail(L->f, p->at, "there are no exceptions: what can fail gives a Result: match(r){Ok(x){...}Err(e){...}}");
  for (Tok *k = t > L->t ? t - 1 : t; k <= t; k++) if (symbol(k, "[") && symbol(k + 1, ",")) fail(L->f, k->at, "rows of rows instead: int[][] rows, made with rows=[[0 for x in 0..width] for y in 0..height], read with rows[y][x]");
  if (t->k == K_ID && eq(t->s, "in")) fail(L->f, t->at, "write xs.contains(x)");
  if (t->k == K_ID && eq(t->s, "if")) fail(L->f, t->at, "if is a statement: if(c){x=a;}else{x=b;}");
  if (p == first_ && p < t && p->k == K_ID && (eq(p->s, "if") || eq(p->s, "while") || eq(p->s, "match"))) fail(L->f, t->at, "write %s(...){...}", p->s);
  if (symbol(t, "=") && (eq(first_->s ? first_->s : "", "if") || eq(first_->s ? first_->s : "", "while"))) fail(L->f, t->at, "write == to compare");
  for (int i = 0; i < 3; i++) if (look_at[i]->k == K_ID && !(look_at[i] < t && (symbol(look_at[i] + 1, "=") || symbol(look_at[i] + 1, ".")))) habit(L->f, look_at[i]->at, look_at[i]->s);
  if (t->k == K_ID && symbol(p, ")") && (eq(first_->s, "if") || eq(first_->s, "while") || eq(first_->s, "for"))) fail(L->f, t->at, "a block always has { }: %s(...){...}", first_->s);
  if (first_ < t && first_->k == K_ID && eq(first_->s, "for")) fail(L->f, t->at, "write for(i in 0..n){ or for(x in list){ or for(k in map){v=map.get(k);");
  if (symbol(p, ")") && pp->k == K_ID && L->p > 2 && symbol(t - 3, "(")) habit(L->f, pp->at, pp->s);
  if (symbol(t, "{") && symbol(p, "=")) fail(L->f, t->at, "write m=Map(); m.put(key,value);");
  if (symbol(t, "<") && symbol(p, "<")) fail(L->f, p->at, "write bits.shift_left(x,n)");
  if (symbol(t, ">") && symbol(p, ">")) fail(L->f, p->at, "write bits.shift_right(x,n)");
  if (symbol(t, "*") && symbol(p, "*")) fail(L->f, p->at, "write math.power(x,n)");
  if (symbol(t, "=") && symbol(p, "==")) fail(L->f, p->at, "write ==");
  if (symbol(t, ">") && (symbol(p, "=") || symbol(p, "-"))) fail(L->f, p->at, "no lambdas: write [x.price for x in cards if x.price>5], cards.sort_by([x.price for x in cards]), or a function and give its name");
  if (symbol(t, ":") && first_ < t) for (Tok *x = p; x > first_ && x->k != K_END; x--) if (symbol(x, "[")) fail(L->f, t->at, "write xs[a..b]");
  if (symbol(p, "*") && symbol(pp, "/")) fail(L->f, pp->at, "no comments in Fractal");
}
static void want(Lex *L, const char *s) {
  if (got(L, s)) return;
  if (is(L, "where")) fail(L->f, cur(L)->at, "where stands only after a parameter, or after the ( ) of a function, and says which values the caller may give: int half(int x where it>=0){...}. anywhere else: if(...){...}");
  habits(L);
  fail(L->f, cur(L)->at, "expected '%s' but found %s", s, seen(L));
}
static bool symbol(Tok *t, const char *s);
static bool copying; /* inside a struct or enum that is a copy: base is the original there */
static bool word(const char *s) { /* from, where, as, test and raw mean something only in places where no name can stand */
  static const char *w[] = {"void", "struct", "enum", "public", "if", "else", "match", "for", "in", "while", "break", "continue", "return", "try", "this", "spawn", "true", "false", "null", 0};
  for (int i = 0; w[i]; i++) if (eq(s, w[i])) return true;
  return false;
}
static char *ident(Lex *L, const char *what) {
  Tok *t = cur(L);
  if (t->k != K_ID) habits(L);
  if (t->k != K_ID) fail(L->f, t->at, "expected %s but found %s", what, seen(L));
  if (L->p > 0 && t[1].k == K_ID && symbol(t + 2, "(") && !symbol(t - 1, ".") && eq(t->s, "void")) fail(L->f, t->at, "no functions inside functions: %s gets a definition of its own, and what it uses as parameters", t[1].s);
  if (eq(t->s, "match")) fail(L->f, t->at, "a match gives a value in a line of its own: x=match(y){1=>a,_=>b};");
  if (word(t->s)) fail(L->f, t->at, eq(t->s, "spawn") && L->p && symbol(t - 1, ".") ? "write Command(program:\"git\",arguments:[\"log\"]).start()" : "'%s' is a keyword", t->s);
  if (copying && eq(t->s, "base")) fail(L->f, t->at, "base is a word of the language: base.f(...) calls the function this struct was copied from");
  L->p++;
  return t->s;
}
static Node *node(Lex *L, NKind k, int at) { Node *n = need(sizeof *n); n->k = k; n->at = at; (void)L; return n; }
static Node *expr(Lex *L);
static Node *range_or_expr(Lex *L);

static char *path_name(Lex *L, const char *what) { /* Name, or codespace.Name */
  char *s = ident(L, what);
  while (got(L, ".")) s = fmt("%s.%s", s, ident(L, what));
  return s;
}
/* a type: N_NAME with kids for Map<K,V>, N_LIST of a, or N_FN: a function that gives a and takes kids */
static Node *type_expr(Lex *L) {
  int at = cur(L)->at;
  Node *n = node(L, N_NAME, at);
  if (got(L, "void")) { n->s = "void"; if (!is(L, "(")) fail(L->f, at, "void is not a type of a value"); }
  else n->s = path_name(L, "a type");
  if (got(L, "<")) {
    do {
      Node *k;
      if (eq(n->s, "Task") && is(L, "void")) { k = node(L, N_NAME, cur(L)->at); k->s = "void"; L->p++; }
      else k = type_expr(L);
      ADD(n->kids, n->n, k);
    } while (got(L, ","));
    want(L, ">");
  }
  for (;;) {
    if (got(L, "[")) {
      want(L, "]");
      Node *l = node(L, N_LIST, at);
      l->a = n;
      n = l;
    } else if (got(L, "(")) {
      Node *f = node(L, N_FN, at);
      f->a = n;
      while (!is(L, ")")) { Node *k = type_expr(L); ADD(f->kids, f->n, k); if (!got(L, ",")) break; }
      want(L, ")");
      n = f;
    } else return n;
  }
}
static Node *interp(Lex *L, Tok *t) {
  File *f = L->f;
  const char *s = f->text;
  Node *n = node(L, N_INTERP, t->at);
  int i = t->at, from = i;
  while (i <= t->end) {
    bool twice = i < t->end && (s[i] == '{' || s[i] == '}') && s[i + 1] == s[i];
    if (i < t->end && s[i] == '\\') { i = escape_end(s, i); continue; }
    if (twice) { i += 2; continue; }
    if (i < t->end && s[i] != '{') { i++; continue; }
    if (i > from) {
      int len;
      Node *p = node(L, N_TEXT, from);
      p->s = unescape(f, from, i, true, &len);
      p->v = len;
      ADD(n->kids, n->n, p);
    }
    if (i >= t->end) break;
    int a = ++i, depth = 0, cut = -1, colon = -1;
    for (; s[i] != '}' || depth; i++) {
      if (i >= t->end) fail(f, a - 1, "a ( or [ in this { } is not closed");
      if (quoted_end(s, i) > i) { i = quoted_end(s, i); continue; }
      if (s[i] == '"') { i = text_end(s, i - (s[i - 1] == '$')) - 1; continue; }
      if (s[i] == '(' || s[i] == '[') depth++;
      if ((s[i] == ')' || s[i] == ']') && --depth < 0) fail(f, i, "expected } but found %c", s[i]);
      if (!depth && s[i] == ',' && cut < 0 && colon < 0) cut = i;
      if (!depth && s[i] == ':' && colon < 0) colon = i;
    }
    int stop = cut >= 0 ? cut : colon >= 0 ? colon : i;
    Lex in;
    lex(&in, f, a, stop);
    Node *p = expr(&in);
    if (cur(&in)->k != K_END) fail(f, cur(&in)->at, "expected } but found %s", seen(&in));
    Node *w = node(L, N_EXPR, a);
    w->a = p;
    if (cut >= 0) {
      char *e;
      w->v = strtol(s + cut + 1, &e, 10);
      if (e == s + cut + 1 || e != s + (colon >= 0 ? colon : i)) { /* {name,-width} */
        w->v = 0;
        Lex wide;
        lex(&wide, f, cut + 1, colon >= 0 ? colon : i);
        if (cur(&wide)->k == K_END) fail(f, cut, "expected a width after ,");
        w->b = expr(&wide);
        if (cur(&wide)->k != K_END) fail(f, cur(&wide)->at, "expected } but found %s", seen(&wide));
      }
    }
    if (colon >= 0) w->fmt = slice(s, colon + 1, i);
    ADD(n->kids, n->n, w);
    from = ++i;
  }
  return n;
}
static Node *primary(Lex *L) {
  Tok *t = cur(L);
  Node *n;
  if (t->k == K_INT) { L->p++; n = node(L, N_INT, t->at); n->v = t->i; n->s = t->s; n->f = t->f; return n; }
  if (t->k == K_FLOAT) { L->p++; n = node(L, N_FLOAT, t->at); n->f = t->f; return n; }
  if (t->k == K_STR) { L->p++; n = node(L, N_TEXT, t->at); n->s = t->s; n->v = t->i; return n; }
  if (t->k == K_CHAR) { L->p++; n = node(L, N_CHAR, t->at); n->v = t->i; return n; }
  if (t->k == K_INTERP) { L->p++; return interp(L, t); }
  if (got(L, "(")) { n = expr(L); if (is(L, ",") && t[2].k == K_SYM && t[3].k == K_ID && symbol(t + 4, ")") && symbol(t + 5, "=") && symbol(t + 6, ">")) habit(L->f, t->at, "lambda"); /* (a,b)=> */ if (is(L, ",")) fail(L->f, cur(L)->at, "there are no tuples: write a struct for what belongs together: struct Pair{int a;int b;}, Pair(a:1,b:2)"); want(L, ")"); return n; }
  if (got(L, "[")) {
    n = node(L, N_LIST, t->at);
    if (got(L, "]")) return n;
    Node *e = expr(L);
    if (got(L, "for")) {
      n->k = N_COMP;
      n->a = e;
      n->s = got(L, "_") ? "_" : ident(L, "a name");
      want(L, "in");
      n->b = range_or_expr(L);
      if (got(L, "if")) n->c = expr(L);
      want(L, "]");
      return n;
    }
    ADD(n->kids, n->n, e);
    while (got(L, ",")) { e = expr(L); ADD(n->kids, n->n, e); }
    want(L, "]");
    return n;
  }
  if (t->k == K_ID) {
    Tok *e = t + 1;
    while (symbol(e, ".") && e[1].k == K_ID) e += 2;
    if ((symbol(e, "[") && symbol(e + 1, "]")) || (symbol(e, "<") && e == t + 1 && (eq(t->s, "Map") || eq(t->s, "Set")))) { /* Enemy[].from_json(text) */
      n = node(L, N_CALL, t->at);
      n->te = type_expr(L);
      if (symbol(e, "<") && symbol(&L->t[L->p - 1], ")")) fail(L->f, t->at, eq(t->s, "Map") ? "write m=Map(); what goes in says the types" : "write s=Set(); what goes in says the type");
      if (!is(L, ".") || !L->t[L->p + 1].s || !eq(L->t[L->p + 1].s, "from_json")) fail(L->f, t->at, "a type stands here only in Enemy[].from_json(text). a new list is [], a new Map is Map()");
      L->p += 2;
      n->s = "from_json";
      want(L, "(");
      Node *text = expr(L);
      ADD(n->kids, n->n, text);
      want(L, ")");
      return n;
    }
    if (got(L, "true") || got(L, "false")) { n = node(L, N_BOOL, t->at); n->v = eq(t->s, "true"); return n; }
    if (got(L, "null")) return node(L, N_NULL, t->at);

    if (is(L, "this") || (is(L, "base") && symbol(t + 1, "."))) {
      L->p++;
      n = node(L, N_NAME, t->at);
      n->s = t->s;
      return n;
    }
    n = node(L, N_NAME, t->at);
    n->s = ident(L, "a value");
    return n;
  }
  if (L->p && t->k == K_SYM && *t->s == '=' && L->t[L->p - 1].k == K_SYM && strchr("+-*/%", *L->t[L->p - 1].s)) fail(L->f, L->t[L->p - 1].at, "write x=x%s...;", L->t[L->p - 1].s);
  if (L->p && t->k == K_SYM && eq(t->s, ";") && L->t[L->p - 1].k == K_SYM && strchr("+-", *L->t[L->p - 1].s)) fail(L->f, L->t[L->p - 1].at, "write x=x%s1;", L->t[L->p - 1].s);
  if (L->p && t->k == K_SYM && eq(t->s, "+") && L->t[L->p - 1].k == K_SYM && eq(L->t[L->p - 1].s, "+")) fail(L->f, L->t[L->p - 1].at, "write x=x+1;");
  if (t->k == K_SYM && eq(t->s, "..")) fail(L->f, t->at, "write 0 in front of ..");
  habits(L);
  if (symbol(t, "{") && t[1].k == K_STR && symbol(t + 2, ":")) fail(L->f, t->at, "a Map is filled in lines of its own: m=Map();m.put(key,value);");
  fail(L->f, t->at, "expected a value but found %s", seen(L));
}
static char *path_text(Node *n) { return n->k == N_NAME ? n->s : n->k == N_FIELD && path_text(n->a) ? fmt("%s.%s", path_text(n->a), n->s) : 0; }
static Node *postfix(Lex *L) {
  Node *e = primary(L);
  for (;;) {
    int at = cur(L)->at;
    if (got(L, "(")) {
      Node *n = node(L, N_CALL, e->at);
      if (e->k != N_NAME && e->k != N_FIELD) fail(L->f, at, "only a named function can be called");
      n->s = e->s;
      if (isupper((unsigned char)e->s[0])) { n->k = N_BUILD; n->s = path_text(e); if (!n->s) fail(L->f, e->at, "a type is written by its name"); }
      else if (e->k == N_FIELD) { n->a = e->a; n->at = e->at; } /* object.f(...) or codespace.f(...) */
      bool plain = eq(e->s, "Ok") || eq(e->s, "Err"), copies = n->k == N_CALL && eq(e->s, "clone");
      while (!is(L, ")")) {
        if (n->k == N_BUILD && !n->a && (!n->n || (n->n == 1 && !n->names[0])) && got(L, "..")) { n->a = expr(L); if (!got(L, ",")) break; continue; }
        char *name = 0;
        Tok *next = &L->t[L->p + 1];
        bool named = cur(L)->k == K_ID && next->k == K_SYM && eq(next->s, ":");
        if (n->k == N_BUILD && !plain && !named) { /* User32.MessageBoxW(...) keeps its C name */
          if (e->k == N_FIELD && !n->a && !n->n) {
            n->k = N_CALL;
            n->a = e->a;
            n->s = e->s;
            n->at = e->at;
          }
        }
        if (named) {
          if (n->k == N_CALL && !copies && !isupper((unsigned char)n->s[0])) fail(L->f, cur(L)->at, "values are given in order, without names: %s(a,b)", n->s);
          name = ident(L, "a field name");
          want(L, ":");
        }
        Node *v = expr(L);
        int k = n->n;
        ADD(n->names, k, name);
        ADD(n->kids, n->n, v);
        if (!got(L, ",")) break;
      }
      want(L, ")");
      e = n;
      if (n->k == N_CALL && eq(n->s, "from_json") && n->a) { /* Enemy.from_json(text) */
        char *path = path_text(n->a), *last = path ? strrchr(path, '.') ? strrchr(path, '.') + 1 : path : "";
        if (!isupper((unsigned char)*last) && !eq(last, "int") && !eq(last, "float") && !eq(last, "bool") && !eq(last, "string")) fail(L->f, n->at, "write the type in front: Enemy.from_json(text) or Enemy[].from_json(text), or Json.from_json(text) when it is not known");
        if (n->n != 1) fail(L->f, n->at, "from_json takes the text");
        n->te = node(L, N_NAME, n->a->at);
        n->te->s = path;
        n->a = 0;
      }
    } else if (got(L, "[")) {
      Node *n = node(L, N_INDEX, at);
      n->a = e;
      n->b = expr(L);
      if (got(L, "..")) { n->k = N_SLICE; if (!is(L, "]")) n->c = expr(L); }
      want(L, "]");
      e = n;
    } else if (got(L, ".")) {
      Node *n = node(L, N_FIELD, at);
      n->a = e;
      n->s = ident(L, "a field");
      e = n;
    } else return e;
  }
}
static Node *unary(Lex *L) {
  int at = cur(L)->at;
  if (got(L, "-")) {
    if (is(L, "-") && L->t[L->p].at == L->t[L->p - 1].end) fail(L->f, L->t[L->p - 1].at, "write x=x-1; first: --x is no value. - -x is x"); /* what it would mean here is not what is meant */
    Node *a = unary(L);
    if (a->k == N_INT) {
      if (a->s) a->s = eq(a->s, big_text(0, 1ull << 63)) ? 0 : fmt("(i128)(0 - (u128)%s)", a->s);
      a->v = (int64_t)(0 - (uint64_t)a->v);
      a->f = 0;
      return a;
    }
    if (a->k == N_FLOAT) { a->f = -a->f; return a; }
    Node *n = node(L, N_NEG, at);
    n->a = a;
    return n;
  }
  if (is(L, "(") && L->t[L->p + 1].k == K_ID && symbol(&L->t[L->p + 2], ")") && (L->t[L->p + 3].k != K_SYM || symbol(&L->t[L->p + 3], "(") || symbol(&L->t[L->p + 3], "-") || (symbol(&L->t[L->p + 3], "[") && (eq(L->t[L->p + 1].s, "double") || eq(L->t[L->p + 1].s, "float") || eq(L->t[L->p + 1].s, "int")))) && L->t[L->p + 3].k != K_END) { /* (int)x: what is put right depends on the type of x */
    static const char *const casts[] = {"int", "long", "char", "double", "float", "byte", "u8", "uint8_t", "ushort", "u16", "uint16_t", "uint", "u32", "uint32_t", "sbyte", "i8", "int8_t", "short", "i16", "int16_t", "i32", "int32_t", "ulong", "u64", "uint64_t", "f32", "i128", "Int128", "__int128", "int128_t", "__int128_t", 0};
    for (int i = 0; casts[i]; i++) if (eq(L->t[L->p + 1].s, casts[i])) { L->p += 3; Node *n = node(L, N_CAST, at); n->s = (char *)casts[i]; n->a = is(L, "-") || (is(L, "(") && L->t[L->p + 1].k == K_ID && symbol(&L->t[L->p + 2], ")")) ? unary(L) : postfix(L); return n; }
    if (isupper((unsigned char)*L->t[L->p + 1].s) && !symbol(&L->t[L->p + 3], "-")) { Node *n = node(L, N_CAST, at); n->s = L->t[L->p + 1].s; L->p += 3; n->a = is(L, "(") && L->t[L->p + 1].k == K_ID && symbol(&L->t[L->p + 2], ")") ? unary(L) : postfix(L); return n; } /* (Level)n */
  }
  if (cur(L)->k == K_ID && symbol(cur(L) + 1, "(") && !symbol(cur(L) + 2, ")") && (eq(cur(L)->s, "int") || eq(cur(L)->s, "float") || eq(cur(L)->s, "u8") || eq(cur(L)->s, "u16") || eq(cur(L)->s, "u32") || eq(cur(L)->s, "i128"))) { /* int(x), u8(x): from number to number it is (int)x. double(x) and long(x) can be functions of the project */
    Node *n = node(L, N_CAST, at);
    n->s = cur(L)->s;
    n->v = 1;
    L->p += 2;
    n->a = expr(L);
    want(L, ")");
    return n;
  }
  if (got(L, "!")) { Node *n = node(L, N_NOT, at); n->a = unary(L); return n; }
  if (got(L, "try")) {
    Node *n = node(L, N_TRY, at);
    n->a = postfix(L);
    if (got(L, "as")) n->s = path_name(L, "a case");
    return n;
  }
  if (got(L, "spawn")) {
    Node *n = node(L, N_SPAWN, at);
    n->a = postfix(L);
    if (n->a->k == N_CALL && !n->a->n && n->a->a && n->a->a->k == N_CALL && eq(n->a->s, "join")) fail(L->f, at, "spawn f(x) gives a Task: task=spawn f(x); and later task.join()");
    if (n->a->k != N_CALL) fail(L->f, at, "spawn stands in front of a call: task=spawn f(x);");
    return n;
  }
  return postfix(L);
}
static Node *binary(Lex *L, int level) {
  static const char *ops[][7] = {{"||"}, {"&&"}, {"==", "!=", "<=", ">=", "<", ">"}, {"+", "-"}, {"*", "/", "%"}};
  if (level == 5) return unary(L);
  Node *a = binary(L, level + 1);
  for (;;) {
    int at = cur(L)->at;
    const char *op = 0;
    for (int i = 0; i < 7 && ops[level][i]; i++) if (is(L, ops[level][i])) op = ops[level][i];
    if (!op) return a;
    L->p++;
    Node *n = node(L, N_BIN, at);
    n->s = (char *)op;
    n->a = a;
    n->b = binary(L, level + 1);
    a = n;
    if (level == 2) return a;
  }
}
static Node *expr(Lex *L) { return binary(L, 0); }
static Node *range_or_expr(Lex *L) {
  Node *a = expr(L);
  if (!is(L, "..")) return a;
  Node *n = node(L, N_RANGE, cur(L)->at);
  L->p++;
  n->a = a;
  n->b = expr(L);
  return n;
}
/* u32 h=5;  u8[] d=[];  i128 x=5;  the only variables that are written with a type: their numbers have that size, whatever they get later */
typedef struct { char *name; Node *te; } Small;
static Small *smalls;
static int nsmalls;
static bool small_type(Tok *t) {
  static const char *const all[] = {"u8", "u16", "u32", "u64", "i8", "i16", "i32", "i64", "i128", "f32", 0};
  if (t->k == K_ID) for (int i = 0; all[i]; i++) if (eq(t->s, all[i])) return true;
  return false;
}
static bool has_small(Node *te) { Tok t = {.k = K_ID, .s = te->s}; if (te->k == N_NAME && te->s && small_type(&t)) return true; for (int i = 0; i < te->n; i++) if (has_small(te->kids[i])) return true; return te->a && has_small(te->a); }
static bool is_number(Node *te) { return te->k == N_NAME && te->s && !te->n && (eq(te->s, "int") || eq(te->s, "float")); }
static bool declares_small(Tok *t) { /* a type with such a number in it, a name and = */
  bool found = false;
  for (int i = 0; t[i].k == K_ID || (t[i].k == K_SYM && strchr("<>,.[]", *t[i].s) && !t[i].s[1]); i++) {
    found |= small_type(t + i);
    if (i && t[i].k == K_ID && symbol(t + i + 1, "=")) return found && (t[i - 1].k == K_ID || symbol(t + i - 1, "]") || symbol(t + i - 1, ">"));
    if (t[i].k == K_ID && t[i + 1].k == K_ID && !symbol(t + i + 2, "=")) return false;
  }
  return false;
}
static bool declares_floats(Tok *t, const char *kind) { /* float[] xs=  Map<string,float> m=  Map<string,float[]> m= */
  int last = 0, i = 0;
  for (; t[i].k == K_ID || (t[i].k == K_SYM && strchr("<>,.[]", *t[i].s) && !t[i].s[1]); i++) {
    if (i > 1 && t[i].k == K_ID && symbol(t + i + 1, "=")) return eq(t[last].s, kind) && (symbol(t + i - 1, "]") || symbol(t + i - 1, ">"));
    if (t[i].k == K_ID) last = i;
    if (t[i].k == K_ID && t[i + 1].k == K_ID && !symbol(t + i + 2, "=")) return false;
  }
  return false;
}
static void named(char *name, Node *te) { Small s = {name, te}; ADD(smalls, nsmalls, s); }
static Node *small_of(char *name) { for (int i = nsmalls; i--;) if (eq(smalls[i].name, name)) return smalls[i].te; return 0; }
static Node *block(Lex *L);
static Node *pattern(Lex *L) { /* a number, a text, null, a case, or Case(names) */
  Tok *t = cur(L);
  if (t->k != K_ID || word(t->s)) return unary(L);
  Node *n = node(L, N_CASE, t->at);
  n->s = path_name(L, "a pattern");
  if (got(L, "(")) {
    n->v = 1;
    while (!is(L, ")")) {
      char *name = got(L, "_") ? "_" : ident(L, "a name for the value inside");
      if (is(L, ".") || is(L, "(")) fail(L->f, cur(L)->at, "a pattern goes one level deep: give the value a name and match on it inside");
      ADD(n->names, n->n, name);
      if (!got(L, ",")) break;
    }
    want(L, ")");
  }
  return n;
}
static Node *condition(Lex *L) { want(L, "("); Node *n = expr(L); want(L, ")"); return n; }
static bool has_wide(const char *text) { /* are there numbers that do not fit into an int? then int x=y; is not always x=y; */
  static int known = -1;
  static bool found;
  if (known != nfiles) { found = false; for (int i = 0; i < nfiles; i++) found |= !files[i]->lib && (strstr(files[i]->text, "i128") || strstr(files[i]->text, ".wide(") || strstr(files[i]->text, "u64")); known = nfiles; }
  return found || strstr(text, "i128") || strstr(text, ".wide(") || strstr(text, "u64");
}
static Node *statement(Lex *L) {
  Tok *t = cur(L);
  Node *n;
  if (got(L, "if")) {
    n = node(L, N_IF, t->at);
    n->a = condition(L);
    n->b = block(L);
    if (is(L, "else")) {
      L->p++;
      n->c = is(L, "if") ? statement(L) : block(L);
    }
    return n;
  }
  if (got(L, "while")) { n = node(L, N_WHILE, t->at); n->a = condition(L); n->b = block(L); return n; }
  if (got(L, "for")) {
    n = node(L, N_FOR, t->at);
    want(L, "(");
    if (L->t[L->p + 1].k == K_ID && !eq(L->t[L->p + 1].s, "in")) fail(L->f, cur(L)->at, "write for(i in 0..n){ or for(x in list){ or for(k in map){v=map.get(k);");
    n->s = got(L, "_") ? "_" : ident(L, "a name");
    want(L, "in");
    n->a = range_or_expr(L);
    want(L, ")");
    int was = nsmalls;
    named(n->s, 0);
    n->b = block(L);
    nsmalls = was;
    return n;
  }
  if (got(L, "match")) {
    n = node(L, N_MATCH, t->at);
    n->a = condition(L);
    want(L, "{");
    while (!got(L, "}")) {
      Node *arm = node(L, N_ARM, cur(L)->at);
      if (!got(L, "_")) do { Node *p = pattern(L); ADD(arm->kids, arm->n, p); } while (got(L, "|"));
      int was = nsmalls;
      for (int i = 0; i < arm->n; i++) if (arm->kids[i]->k == N_CASE) for (int j = 0; arm->kids[i]->names && j < arm->kids[i]->n; j++) named(arm->kids[i]->names[j], 0);
      arm->b = block(L);
      nsmalls = was;
      ADD(n->kids, n->n, arm);
    }
    return n;
  }
  if (is(L, "raw") && symbol(t + 1, "{")) { L->p++; n = block(L); n->v = 1; return n; }
  if (is(L, "destroy")) {
    L->p++;
    n = node(L, N_DESTROY, t->at);
    n->a = condition(L);
    if (n->a->k != N_NAME && n->a->k != N_FIELD && n->a->k != N_INDEX) fail(L->f, n->a->at, "destroy a variable, a field or an element");
  } else if (got(L, "break")) n = node(L, N_BREAK, t->at);
  else if (got(L, "continue")) n = node(L, N_CONTINUE, t->at);
  else if (got(L, "return")) { n = node(L, N_RETURN, t->at); if (!is(L, ";")) n->a = expr(L); }
  else if (declares_small(t)) {
    Node *te = type_expr(L);
    char *name = ident(L, "a name");
    n = node(L, N_SET, cur(L)->at);
    want(L, "=");
    n->a = node(L, N_NAME, t->at);
    n->a->s = name;
    n->b = expr(L);
    n->te = te;
    n->v = 1; /* it begins here */
    named(name, te);
  }
  else if (declares_floats(t, "float") || (has_wide(L->f->text) && declares_floats(t, "int"))) {
    type_expr(L);
    char *name = ident(L, "a name");
    n = node(L, N_SET, cur(L)->at);
    want(L, "=");
    n->a = node(L, N_NAME, t->at);
    n->a->s = name;
    n->b = expr(L);
    n->floats = true;
    n->v = t->at;
  }
  else {
    bool list = L->t[L->p + 1].k == K_SYM && eq(L->t[L->p + 1].s, "[") && L->t[L->p + 2].k == K_SYM && eq(L->t[L->p + 2].s, "]");
    if (t->k == K_ID && L->t[L->p + 1].k != K_SYM && !eq(t->s, "int") && !eq(t->s, "float") && !eq(t->s, "string") && !eq(t->s, "bool")) habit(L->f, t->at, t->s);
    if (t->k == K_ID && !word(t->s) && symbol(t + 1, "<") && t[2].k == K_ID && (symbol(t + 3, ",") || symbol(t + 3, ">")) && isupper((unsigned char)*t->s)) fail(L->f, t->at, "a variable is written without a type: x=...;");
    if (t->k == K_ID && (eq(t->s, "print") || eq(t->s, "echo") || eq(t->s, "println")) && (L->t[L->p + 1].k == K_ID || L->t[L->p + 1].k == K_STR)) fail(L->f, t->at, "write io.print($\"{x}\");");
    bool real_ = t->k == K_ID && (eq(t->s, "float") || eq(t->s, "double")) && t[1].k == K_ID && symbol(t + 2, "="); /* float half=n/2;: what is put right depends on the type of n */
    bool whole_ = t->k == K_ID && (eq(t->s, "int") || eq(t->s, "long")) && t[1].k == K_ID && symbol(t + 2, "=") && (has_wide(L->f->text) || !L->f->lib); /* int r=math.wide(a)*b%m; cuts. int code=s[0]; is a number */
    if (real_ || whole_) L->p++;
    real_ |= whole_;
    if (!real_ && t->k == K_ID && !word(t->s) && t[1].k == K_ID && symbol(t + 2, "(")) fail(L->f, t->at, "no functions inside functions: %s gets a definition of its own, and what it uses as parameters", t[1].s);
    if (!real_ && t->k == K_ID && !word(t->s) && (L->t[L->p + 1].k == K_ID || list)) fail(L->f, t->at, "a variable is written without a type: %s=...;", list ? "x" : L->t[L->p + 1].s);
    Node *e = expr(L);
    Tok *o = cur(L);
    if (o->k == K_SYM && strchr("+-*/%", *o->s) && L->t[L->p + 1].k == K_SYM) fail(L->f, o->at, "write x=x%s...;", o->s);
    if (is(L, "=")) {
      n = node(L, N_SET, cur(L)->at);
      L->p++;
      if (e->k != N_NAME && e->k != N_FIELD && e->k != N_INDEX) fail(L->f, e->at, e->k == N_CALL && !e->a && (eq(e->s, "var") || eq(e->s, "let") || eq(e->s, "auto")) ? "there are no tuples: p=two(); gives a struct, and then p.a and p.b" : "cannot give this a value");
      n->a = e;
      n->b = expr(L);
      if (e->k == N_NAME && !real_) n->te = small_of(e->s);
      if (real_) { n->fmt = whole_ ? "int" : "float"; n->v = t->at; }
    } else { n = node(L, N_EXPR, t->at); n->a = e; }
  }
  want(L, ";");
  return n;
}
static Node *block(Lex *L) {
  Node *n = node(L, N_BLOCK, cur(L)->at);
  int was = nsmalls;
  want(L, "{");
  while (!got(L, "}")) { Node *s = statement(L); ADD(n->kids, n->n, s); }
  nsmalls = was;
  return n;
}
static void not_taken(File *f) { /* the codespaces of the standard library */
  static const char *taken[] = {"io", "list", "string", "char", "map", "set", "math", "pattern", "bits", "file", "time", "foreign", "pointer", 0};
  for (int i = 0; taken[i]; i++) if (eq(f->dir, taken[i]) || !strncmp(f->dir, fmt("%s/", taken[i]), strlen(taken[i]) + 1)) fail(f, 0, "the codespace %s belongs to the standard library: give this folder another name", taken[i]);
}
static char *last_part(char *path);
static void check_name(File *f, Def *d) {
  bool small = d->k == D_FUNCTION;
  if (small && d->outer && d->outer->nfrom && !d->body && eq(last_part(d->outer->from[0]), "Library")) return; /* C has its own names */
  if (small ? !islower((unsigned char)d->name[0]) : !isupper((unsigned char)d->name[0])) fail(f, d->at, small ? "functions start with a small letter" : d->k == D_STRUCT || d->k == D_ENUM ? "types start with a capital letter" : "constants start with a capital letter: LIMIT. there are no variables outside of functions: give such a value to the functions that need it, or keep it in an object");
}
static bool basic_type(char *s) { return strstr(" void int float bool string char u8 u16 u32 u64 i8 i16 i32 i64 i128 f32 ", fmt(" %s ", s)) != 0; }
static void parse_function(Lex *L, Def *d) { /* after the name: (parameters) where ... {body} tests */
  File *f = L->f;
  d->k = D_FUNCTION;
  if (d->outer) { Field me = {.name = "this", .at = d->at}; ADD(d->fields, d->nfields, me); }
  if (is(L, "<")) fail(f, cur(L)->at, "there are no type parameters: write the function for the type that it is for, int largest(int[] items). what every type can do is in the library");
  want(L, "(");
  while (!is(L, ")")) {
    Field p = {0};
    Tok *t = cur(L);
    if (t->k == K_ID && islower((unsigned char)*t->s) && (symbol(t + 1, ",") || symbol(t + 1, ")"))) fail(f, t->at, basic_type(t->s) ? "a name stands behind the type: %s x" : "write the type of %s in front of it: int %s", t->s, t->s); /* f(x) f(int) */
    p.te = type_expr(L);
    p.at = cur(L)->at;
    p.name = ident(L, "a parameter");
    if (got(L, "where")) p.where = expr(L);
    ADD(d->fields, d->nfields, p);
    if (!got(L, ",")) break;
  }
  want(L, ")");
  if (is(L, "from")) fail(f, cur(L)->at, "a function is not a copy by itself: it comes along with its struct or enum");
  if (got(L, "where")) d->where = expr(L);
  int was = nsmalls;
  for (int i = 0; i < d->nfields; i++) named(d->fields[i].name, d->fields[i].te && (has_small(d->fields[i].te) || is_number(d->fields[i].te)) ? d->fields[i].te : 0); /* a parameter keeps its type */
  if (is(L, "{")) d->body = block(L); else want(L, ";");
  nsmalls = was;
}
static Def *parse_type(Lex *L, Def *outer);
static Def *parse_definition(Lex *L, Def *outer) { /* a type, a function or a constant */
  File *f = L->f;
  if (is(L, "static") && symbol(L->t + L->p + 1, "(")) fail(f, L->t[L->p + 1].at, "there are no tuples: a function that gives several values gives a struct: struct Pair{int a;int b;} Pair two(){return Pair(a:1,b:2);}");
  if (is(L, "static")) habit(f, cur(L)->at, "static");
  if (is(L, "struct") || is(L, "enum")) return parse_type(L, outer);
  if (is(L, "function")) fail(f, cur(L)->at, "write the type of the result first: int name(int x){...}. no result: void");
  if (cur(L)->k == K_ID && islower((unsigned char)*cur(L)->s) && symbol(cur(L) + 1, "(") && !basic_type(cur(L)->s)) fail(f, cur(L)->at, "write the type of the result first: int %s(int x){...}. no result: void", cur(L)->s); /* area(int x){...} */
  Def *d = need(sizeof *d);
  d->f = f;
  d->outer = outer;
  if (is(L, "void") && L->t[L->p + 1].k == K_ID) L->p++; else d->ret = type_expr(L);
  d->at = cur(L)->at;
  d->name = ident(L, "a name");
  if (d->ret && got(L, "=")) {
    d->k = D_CONST;
    bool field = outer && (islower((unsigned char)d->name[0]) || *d->name == '_');
    d->preset_from = L->t[L->p - 1].at;
    d->body = expr(L);
    d->preset_to = cur(L)->at;
    want(L, ";");
    if (field && (f->lib || outer->k != D_STRUCT)) fail(f, d->at, "a field has no value here: give it when the object is made: %s(%s:value)", outer->name, d->name);
    if (field) d->k = D_STRUCT;
  } else if (d->ret && outer && got(L, ";")) d->k = D_STRUCT; /* a field: the caller takes it apart */
  else parse_function(L, d);
  if (d->k != D_STRUCT) { check_name(f, d); d->id = ndefs; ADD(defs, ndefs, d); }
  return d;
}
static Def *parse_type(Lex *L, Def *outer) {
  File *f = L->f;
  Def *d = need(sizeof *d);
  d->f = f;
  d->outer = outer;
  d->k = is(L, "enum") ? D_ENUM : D_STRUCT;
  L->p++;
  d->at = cur(L)->at;
  d->name = ident(L, "a name");
  check_name(f, d);
  d->type.k = d->k == D_ENUM ? T_ENUM : T_STRUCT;
  d->type.def = d;
  d->id = ndefs;
  ADD(defs, ndefs, d);
  if (d->k == D_ENUM && got(L, ":")) d->ret = type_expr(L);
  if (got(L, "from")) do { char *s = path_name(L, d->k == D_ENUM ? "an enum" : "a struct"); ADD(d->from, d->nfrom, s); } while (got(L, ","));
  if (is(L, "[") || is(L, "<")) fail(f, cur(L)->at, "a condition is for numbers, string, char and bool");
  if (is(L, "where")) {
    int at = cur(L)->at;
    if (d->k == D_ENUM || d->nfrom != 1) fail(f, at, "a condition is for a struct from one number type, string, char or bool: struct Health from int where it>=0{}");
    L->p++;
    Def *c = d->limit = need(sizeof *c); /* what fits is given back: base Health(base value where ...){return value;} */
    *c = (Def){.k = D_FUNCTION, .limits = true, .f = f, .at = at, .name = d->name, .ret = node(L, N_NAME, at), .body = node(L, N_BLOCK, at)};
    c->ret->s = d->from[0];
    d->nfrom = 0;
    Field p = {.name = "value", .at = at, .te = c->ret, .where = expr(L)};
    ADD(c->fields, c->nfields, p);
    Node *back = node(L, N_RETURN, at);
    back->a = node(L, N_NAME, at);
    back->a->s = "value";
    ADD(c->body->kids, c->body->n, back);
    want(L, "{");
    if (!is(L, "}")) fail(f, cur(L)->at, "a struct with a condition is just the value: nothing else is in it");
    L->p++;
    return d;
  }
  want(L, "{");
  bool keep_copying = copying;
  copying = d->nfrom > 0;
  int64_t next = 0;
  bool cases = d->k == D_ENUM;
  while (cases && !is(L, "}") && !got(L, ";")) {
    Field p = {.at = cur(L)->at, .by = d};
    if (got(L, "-")) p.remove = true;
    p.name = ident(L, "a case");
    if (p.remove) {}
    else if (got(L, "(")) {
      d->data = true;
      while (!is(L, ")")) {
        Field q = {.by = d};
        q.te = type_expr(L);
        q.at = cur(L)->at;
        q.name = ident(L, "a name");
        ADD(p.sub, p.nsub, q);
        if (!got(L, ",")) break;
      }
      want(L, ")");
    } else if (got(L, "=")) { Node *v = unary(L); if (v->k != N_INT) fail(f, v->at, "expected a number"); next = v->v; p.numbered = true; }
    p.where = node(L, N_INT, p.at);
    p.where->v = next++;
    p.where->t = &t_int;
    for (int i = 0; i < d->nfields; i++) if (eq(d->fields[i].name, p.name)) fail(f, p.at, "%s is already in %s", p.name, d->name);
    ADD(d->fields, d->nfields, p);
    if (cur(L)->k == K_ID) fail(f, cur(L)->at, "a , between two cases, and a ; before the functions: enum %s{%s,...;int f(){...}}", d->name, d->fields[0].name);
    if (!is(L, "}") && !is(L, ";")) want(L, ",");
  }
  while (!got(L, "}")) {
    Field p = {.at = cur(L)->at, .by = d};
    if (is(L, "test")) fail(f, p.at, "tests stand at the end of the file, after the last } of %s", d->name);
    if (d->k == D_STRUCT && got(L, "-")) { p.remove = true; p.name = L->t[L->p].k == K_ID ? L->t[L->p++].s : ident(L, "a name"); want(L, ";"); }
    else {
      Def *m = parse_definition(L, d);
      p.name = m->name;
      p.at = m->at;
      for (int i = 0; i < d->nmembers; i++) if (eq(d->members[i]->name, p.name)) fail(f, p.at, "%s is already in %s", p.name, d->name);
      if (m->k != D_STRUCT || m->type.def) { ADD(d->members, d->nmembers, m); continue; }
      if (d->k == D_ENUM) fail(f, p.at, "an enum has no fields: its cases hold values: %s(int x)", d->name);
      if (isupper((unsigned char)p.name[0])) fail(f, p.at, "fields start with a small letter");
      p.te = m->ret;
      if (m->preset_to) p.preset_from = m->preset_from, p.preset_to = m->preset_to, p.preset = slice(f->text, m->preset_from + 1, m->preset_to);
    }
    for (int i = 0; i < d->nfields; i++) if (eq(d->fields[i].name, p.name)) fail(f, p.at, "%s is already in %s", p.name, d->name);
    ADD(d->fields, d->nfields, p);
  }
  copying = keep_copying;
  return d;
}
static void parse_file(File *f) {
  copying = false;
  Lex L;
  lex(&L, f, 0, (int)strlen(f->text));
  if (!f->lib) not_taken(f);
  if (got(&L, "public")) {}
  int first = ndefs;
  Def *d = parse_definition(&L, 0);
  while (is(&L, "test")) {
    Node *t = node(&L, N_EXPR, cur(&L)->at);
    L.p++;
    if (is(&L, "{")) t->b = block(&L);
    else { t->a = expr(&L); want(&L, ";"); }
    ADD(d->tests, d->ntests, t);
  }
  if (cur(&L)->k != K_END) fail(f, cur(&L)->at, "one file holds one definition, with everything that belongs to it inside: found %s after it", seen(&L));
  if (!eq(d->name, f->base)) { ndefs = first; fail(f, d->at, "the file is named %s but defines %s", f->base, d->name); }
}

/* the standard library: files packed into fractal itself */
static void read_library(void) {
  for (const char *s = library_text; *s == 1;) {
    const char *name = s + 1, *text = strchr(name, '\n') + 1, *end = strchr(text, 1);
    if (!end) end = text + strlen(text);
    File *f = need(sizeof *f);
    f->lib = true;
    char *path = slice(name, 0, (int)(text - name) - 1), *cut = strrchr(path, '/');
    f->path = fmt("std/%s", path);
    f->dir = cut ? slice(path, 0, (int)(cut - path)) : "";
    f->base = cut ? slice(cut + 1, 0, (int)strlen(cut + 1) - 8) : slice(path, 0, (int)strlen(path) - 8);
    f->text = slice(text, 0, (int)(end - text));
    ADD(files, nfiles, f);
    s = end;
  }
}

static void mend_call(Node *n, bool value, const char *hint);
static void mend_name(int at, const char *old, const char *new_);
static void mend_second(int at, const char *first, const char *new_);
static void mend_field(int at, const char *name, const char *new_);
static void mend_key(int at);
static void mend_found(int at, bool there);
static void mend_left_out(int at, const char *values);
static bool presets_go(void);
static void mend_case(Node *n, Field *sub, int count);
static void mend_plus(int at);
static void mend_group(int at);
static void mend_capital(int at, const char *name);
static void mend_bytes(int at, const char *name);
static void mend_text(Node *n);
static void mend_sorted(Node *n);
static void mend_last(int at);
static void mend_char(int at);
static void mend_letter(Node *n);
static void mend_width(Node *p, bool left);
static void mend_truth(Node *n);
static void mend_letter_code(Node *n);
static void mend_truth_bits(Node *n, bool asks);
static void mend_place(Node *n, bool last);
static void mend_small_call(Node *n);
static void mend_compared(Def *d, Def *by);
static bool calls(Node *n);
static void mend_own_text(Node *n, bool maybe);
static void mend_shown(Node *n, const char *type);
static void mend_added(Node *n);
static void mend_no_value(int at, const char *name);
static void mend_its_name(Node *n);
static void mend_other_name(int at, const char *old);
static void mend_own_copy(int at, const char *name);
static void mend_other_kind(int at, const char *name);
static void mend_clear(Node *n, const char *space);
static void mend_alone(Node *n);
static void mend_compare(Node *n);
static void mend_or(Node *n);
static void mend_this(Node *n);
static void mend_out(Node *n);
static void mend_listed(Node *n);
static void mend_as_code(Node *n);
static bool call_is_asked(Node *n);
static bool takes_out(Node *n);
static void mend_taken(Node *n);
static void mend_front(int at, const char *field);
static void mend_setter(Node *n);
static char *zero_format(const char *f, int n);
static void mend_zeros(Node *p);
static void mend_or_none(Node *n, Type *of);
static void mend_pieces(Node *n, bool puts);
static void mend_text_char(int at);
static void mend_made(Node *n, Def *d);
static void mend_cast(Node *n, Type *t);
static void mend_to_enum(Node *n, Def *d);
static void mend_or_zero(Node *n);
static void mend_no_cast(Node *n);
static void mend_call_cast(Node *n);
static void mend_zero(Node *n);
static void mend_order(Node *n);
static void mend_code(int at, bool left, bool right);
static void mend_float(Node *n, bool whole);
static void mend_in_float(Node *n);
static void mend_operator(Node *n, Type *a, Type *b);
static void mend_minus(Node *n, Type *t);
static void mend_no_type(Node *n);
static bool mend_int_list(File *f, Node *n, Type *t);
static void mend_whole(Node *n);
static char *small_name(const char *s);
static void mend_join(Node *n);
static void mend_reversed(Node *n, bool text);
static void mend_same_things(Node *n);
static void mend_bound(int at, const char *name, bool list);
static bool read_behind(int at, const char *name);
static void mend_since(Node *n);
static void mend_no_null(int at);
static void mend_two_lists(int at);
static void mend_else(Node *n);
static void mend_static(Node *n, const char *new_);
static char *static_name(const char *name, const char *type);
#include "check.c"
#include "lifetime.c"
#include "write.c"

/* ---------- operating system ---------- */
static char *read_file(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return 0;
  Buf b = {0};
  char t[4096];
  put(&b, "");
  for (size_t n; (n = fread(t, 1, sizeof t - 1, f)) > 0;) { t[n] = 0; put(&b, t); }
  fclose(f);
  size_t w = 0;
  for (size_t i = 0; i < b.n; i++) if (b.p[i] != '\r') b.p[w++] = b.p[i];
  b.p[w] = 0;
  return b.p;
}
static void add_file(const char *root, const char *rel) {
  size_t n = strlen(rel);
  if (n < 9 || strcmp(rel + n - 8, ".fractal")) return;
  File *f = need(sizeof *f);
  f->path = fmt("%s", rel);
  f->text = read_file(fmt("%s/%s", root, rel));
  const char *s = strrchr(rel, '/');
  f->dir = s ? slice(rel, 0, (int)(s - rel)) : "";
  s = s ? s + 1 : rel;
  f->base = slice(s, 0, (int)strlen(s) - 8);
  if (!f->text) { fprintf(stderr, "fractal: cannot read %s\n", rel); exit(2); }
  ADD(files, nfiles, f);
}
static void walk(const char *root, const char *rel) {
  if (eq(rel, "build")) return;
#if defined(_WIN32)
  WIN32_FIND_DATAA e;
  HANDLE h = FindFirstFileA(fmt("%s/%s/*", root, rel), &e);
  if (h == INVALID_HANDLE_VALUE) return;
  do {
    if (e.cFileName[0] == '.') continue;
    char *p = *rel ? fmt("%s/%s", rel, e.cFileName) : fmt("%s", e.cFileName);
    if (e.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) walk(root, p); else add_file(root, p);
  } while (FindNextFileA(h, &e));
  FindClose(h);
#else
  DIR *h = opendir(fmt("%s/%s", root, rel));
  if (!h) return;
  for (struct dirent *e; (e = readdir(h));) {
    if (e->d_name[0] == '.') continue;
    char *p = *rel ? fmt("%s/%s", rel, e->d_name) : fmt("%s", e->d_name);
    struct stat st;
    if (stat(fmt("%s/%s", root, p), &st)) continue;
    if (S_ISDIR(st.st_mode)) walk(root, p); else add_file(root, p);
  }
  closedir(h);
#endif
}
static int by_path(const void *a, const void *b) { return strcmp((*(File *const *)a)->path, (*(File *const *)b)->path); }
static int run(const char *cmd) {
#if defined(_WIN32)
  return system(fmt("\"%s\"", cmd));
#else
  int r = system(cmd);
  return WIFEXITED(r) ? WEXITSTATUS(r) : 255;
#endif
}
static int run_with(const char *exe, char **arguments) { /* the program with what stands behind -- */
#if defined(_WIN32)
  wchar_t *c = GetCommandLineW(), w[4096];
  for (bool found = false; !found;) { /* as the system takes the line apart: word by word */
    wchar_t *from = c;
    int back = 0;
    for (bool in = false; *c && (in || (*c != ' ' && *c != '\t')); c++) { if (*c == '"' && back % 2 == 0) in = !in; back = *c == '\\' ? back + 1 : 0; }
    found = c - from == 2 && from[0] == '-' && from[1] == '-';
    if (!*c) break;
    while (*c == ' ' || *c == '\t') c++;
  }
  w[0] = '"';
  int n = MultiByteToWideChar(CP_ACP, 0, exe, -1, w + 1, 4090);
  w[n] = '"';
  w[n + 1] = 0;
  for (wchar_t *x = w; *x; x++) if (*x == '/') *x = '\\';
  size_t all = wcslen(w) + wcslen(c) + 2;
  wchar_t *line = need(all * sizeof *line);
  wcscat(wcscat(wcscpy(line, w), L" "), c);
  STARTUPINFOW start = {.cb = sizeof start};
  PROCESS_INFORMATION made;
  DWORD code = 255;
  if (!CreateProcessW(0, line, 0, 0, TRUE, 0, 0, 0, &start, &made)) { fprintf(stderr, "fractal: cannot start %s\n", exe); return 2; }
  WaitForSingleObject(made.hProcess, INFINITE);
  GetExitCodeProcess(made.hProcess, &code);
  (void)arguments;
  return (int)code;
#else
  Buf b = {0};
  put(&b, fmt("\"%s\"", exe));
  for (char **a = arguments; *a; a++) {
    put(&b, " '");
    for (char *c = *a; *c; c++) if (*c == '\'') put(&b, "'\\''"); else put(&b, (char[]){*c, 0});
    put(&b, "'");
  }
  return run(b.p);
#endif
}
static void own_path(char *p, int size) { /* where fractal itself is */
#if defined(_WIN32)
  GetModuleFileNameA(0, p, (DWORD)size - 1);
  for (char *c = p; *c; c++) if (*c == '\\') *c = '/';
#elif defined(__APPLE__)
  uint32_t n = (uint32_t)size - 1;
  _NSGetExecutablePath(p, &n);
#else
  if (readlink("/proc/self/exe", p, (size_t)size - 1) < 0) p[0] = 0;
#endif
}
static char *tool_dir(void) { /* .toolchain/llvm beside or above fractal itself, or "" for the clang that is installed */
  char p[4096] = {0};
  own_path(p, sizeof p);
  for (char *s; (s = strrchr(p, '/'));) {
    *s = 0;
    for (int i = 0; i < 2; i++) {
      char *c = fmt("%s/.toolchain/llvm/bin/clang%s", p, i ? "" : ".exe");
      FILE *f = fopen(c, "rb");
      if (f) { fclose(f); return fmt("%s/.toolchain/llvm/bin/", p); }
    }
  }
#if defined(_WIN32)
  if (!run("clang --version >nul 2>nul")) return "";
#else
  if (!run("clang --version >/dev/null 2>&1")) return "";
#endif
  fputs("fractal: clang was not found. install LLVM (clang and lld), or put it into .toolchain/llvm beside fractal\n", stderr);
  exit(2);
}
#if defined(_WIN32)
#define HOST "windows"
#elif defined(__APPLE__)
#define HOST "mac"
#else
#define HOST "linux"
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
#define CPU "arm64"
#else
#define CPU "x64"
#endif

#define KERNEL32 "LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle\nWriteFile\nReadFile\nWriteConsoleW\nReadConsoleW\nGetConsoleMode\nMultiByteToWideChar\nWideCharToMultiByte\nVirtualAlloc\nExitProcess\n" \
  "CreateFileW\nCloseHandle\nGetFileAttributesW\nGetFileAttributesExW\nMoveFileExW\nCopyFileW\nDeleteFileW\nSetFileAttributesW\nRemoveDirectoryW\nCreateDirectoryW\nFindFirstFileW\nFindNextFileW\nFindClose\nGetLastError\nGetSystemTimePreciseAsFileTime\nFileTimeToSystemTime\nSystemTimeToTzSpecificLocalTimeEx\nSystemTimeToFileTime\nQueryPerformanceCounter\nQueryPerformanceFrequency\n" \
  "LoadLibraryW\nGetProcAddress\nSleep\nGetCommandLineW\nGetEnvironmentVariableW\nGetCurrentDirectoryW\nAddVectoredExceptionHandler\nSetThreadStackGuarantee\n" \
  "AcquireSRWLockExclusive\nReleaseSRWLockExclusive\nSleepConditionVariableSRW\nWakeConditionVariable\nCreateThread\nGetActiveProcessorCount\nSwitchToThread\nCreateEventW\nSetEvent\nWaitForMultipleObjects\nCreateIoCompletionPort\nGetQueuedCompletionStatusEx\nDeviceIoControl\nCancelIoEx\nWaitForSingleObjectEx\nQueueUserAPC\nCancelSynchronousIo\nOpenThread\nGetCurrentThreadId\n" \
  "VirtualFree\nCreatePipe\nSetHandleInformation\nInitializeProcThreadAttributeList\nUpdateProcThreadAttribute\nDeleteProcThreadAttributeList\nCreateProcessW\nGetExitCodeProcess\nWaitForSingleObject\nCreateWaitableTimerExW\nSetWaitableTimer\nGetConsoleCP\nGetSystemDirectoryW\nGetFullPathNameW\nAttachConsole\nGetFileType\nCreateJobObjectW\nSetInformationJobObject\nAssignProcessToJobObject\nTerminateJobObject\nResumeThread\nGetEnvironmentStringsW\nFreeEnvironmentStringsW\n"
#if defined(_WIN32)
#define HOST_EXE "%s.exe"
#else
#define HOST_EXE "%s"
#endif
#include "parts.c"
#include "server.c"

static int failed(void) { char *s = all_errors(); put_all_back(); fputs(s, stderr); return 1; }
static int once_more(char **argv) { /* the texts were put right: from the beginning */
  char *n = getenv("FRACTAL_AGAIN"), *next = fmt("%d", (n ? atoi(n) : 0) + 1);
  if (getenv("FRACTAL_WORDS")) words_whole();
  hand_on();
#if defined(_WIN32)
  _putenv(fmt("FRACTAL_AGAIN=%s", next));
  STARTUPINFOW start = {.cb = sizeof start};
  PROCESS_INFORMATION made;
  DWORD code = 2;
  (void)argv;
  if (!CreateProcessW(0, GetCommandLineW(), 0, 0, TRUE, 0, 0, 0, &start, &made)) return failed();
  HeapDestroy(heap_);
  WaitForSingleObject(made.hProcess, INFINITE);
  GetExitCodeProcess(made.hProcess, &code);
  return (int)code;
#else
  char self[4096] = {0};
  setenv("FRACTAL_AGAIN", next, 1);
  own_path(self, sizeof self);
  execv(self, argv);
  return failed();
#endif
}
int main(int argc, char **argv) {
  const char *what = argc > 1 ? argv[1] : "", *root = 0, *target = HOST "-" CPU;
  if (eq(what, "language")) return show_language(argc - 2, argv + 2);
  bool release = false, keep = false, asked = false, users = false; /* asked: by the server, see server.c. what it wants comes from the input */
  char **given = 0;
  for (int i = 2; i < argc && !given; i++) {
    if (eq(argv[i], "--")) given = argv + i + 1;
    else if (eq(argv[i], "--release")) release = true;
    else if (eq(argv[i], "--keep-c")) keep = true;
    else if (eq(argv[i], "--asked")) asked = true;
    else if (eq(argv[i], "--users")) users = true;
    else if (!strncmp(argv[i], "--target=", 9)) target = argv[i] + 9;
    else if (!strncmp(argv[i], "--", 2)) { fprintf(stderr, "fractal: there is no %s. what the program itself is given comes last, behind --: fractal run <project folder> -- %s\n", argv[i], argv[i]); return 2; }
    else if (root) { fprintf(stderr, "fractal: one project folder. what the program itself is given comes last, behind --: fractal run %s -- %s\n", root, argv[i]); return 2; }
    else root = argv[i];
  }
  bool test = eq(what, "test"), go = eq(what, "run") || test, show = eq(what, "show"), pack = eq(what, "pack");
  if (eq(what, "serve")) return serve(root ? root : ".");
  if (eq(what, "write") && root) return write_code(root, given != 0, release, given, given ? (int)(argv + argc - given) : 0);
  if (!root || !(go || show || pack || eq(what, "build") || eq(what, "check") || (asked && (eq(what, "read") || eq(what, "rename"))))) {
    fputs("fractal language [http json ...]   how to write Fractal, and all about one part of the library\n"
          "fractal show <file or project folder>   prints the code for people to read\n"
          "fractal pack <file or project folder>   writes the files in the form they are stored in\n"
          "fractal check|build|run|test <project folder> [--release] [--target=windows-x64|windows-arm64|linux-x64|linux-arm64|mac-x64|mac-arm64] [--keep-c]\n"
          "fractal run <project folder> -- <what the program is given>\n"
          "fractal write <project folder> [--release] [-- <what the program is given>]   puts the definitions that come on its input into their files, checks and tests everything, builds the program, and runs it if there is a --\n"
          "fractal serve [project folder]   for AI tools: an MCP server on its input and output\n", stderr);
    return 2;
  }
  static const char *const targets[] = {"windows-x64", "windows-arm64", "linux-x64", "linux-arm64", "mac-x64", "mac-arm64"};
  bool known = false, here = eq(target, HOST "-" CPU) || (eq(CPU, "arm64") && !eq(HOST, "linux") && eq(target, HOST "-x64"));
  for (int i = 0; i < 6; i++) known |= eq(target, targets[i]);
  if (!known) { fprintf(stderr, "fractal: --target is one of windows-x64, windows-arm64, linux-x64, linux-arm64, mac-x64, mac-arm64, not %s\n", target); return 2; }
  if (eq(what, "run") && !here) { fprintf(stderr, "fractal: a program for %s cannot run on " HOST "-" CPU ": build it, and run it there\n", target); return 2; }
  size_t rn = strlen(root);
  bool single = (show || pack) && rn > 8 && eq(root + rn - 8, ".fractal");
  if (single) {
    char *path = fmt("%s", root);
    for (char *c = path; *c; c++) if (*c == '\\') *c = '/';
    char *cut = strrchr(path, '/');
    if (cut) *cut = 0;
    root = cut ? path : ".";
    add_file(root, cut ? cut + 1 : path);
  } else walk(root, "");
  the_root = root;
  if (!single) {
    from_before();
    take_apart(root);
    if (nerrors) return failed();
    if (problems.p) { put_all_back(); fputs(problems.p, stderr); return 1; }
    if (show || pack || eq(what, "read") || eq(what, "rename")) accepted();
  }
  char *text = 0;
  if (asked && !eq(what, "run") && !eq(what, "build") && !getenv("FRACTAL_AGAIN")) {
#if defined(_WIN32)
    _setmode(0, _O_BINARY);
    _setmode(1, _O_BINARY);
#endif
    text = all_input();
    if (test) { change(text); if (nwritten > 1) { putchar(problems.p ? 3 : 2); fflush(stdout); } } /* for step in server.c: it is kept, even with mistakes in it */
    if (problems.p) { fputs(problems.p, stdout); fflush(stdout); }
  }
  if (!nfiles && !eq(what, "read")) { fprintf(stderr, "fractal: no .fractal files in %s\n", root); return 2; }
  in_order(files, (size_t)nfiles, sizeof *files, by_path);
  if (!show && !pack) read_library();
  for (volatile int i = 0; i < nfiles; i++) if (!setjmp(give_up)) parse_file(files[i]);
  if (eq(what, "read")) return answer_read(text, users);
  if (nerrors) return failed();
  if (eq(what, "rename")) return answer_rename(text);
  if (show || pack) {
#if defined(_WIN32)
    SetConsoleOutputCP(65001);
#endif
    for (int i = 0; i < nfiles; i++) {
      Buf b = {0};
      look(&b, files[i], 0, (int)strlen(files[i]->text), show, false);
      if (show) {
        if (!single) printf("%s%s\n", i ? "\n" : "", files[i]->path);
        fputs(b.p, stdout);
      } else if (!eq(b.p, files[i]->text)) {
        FILE *f = fopen(fmt("%s/%s", root, files[i]->path), "wb");
        if (!f || fputs(b.p, f) < 0 || fclose(f)) { fprintf(stderr, "fractal: cannot write %s\n", files[i]->path); return 2; }
      }
    }
    return 0;
  }
  char *again_ = getenv("FRACTAL_AGAIN");
  bool may_mend = !again_ || atoi(again_) < 80; /* a+b of its own type takes a round for each step into it */
  one_each_ = !may_mend;
  if (!settle_types()) return may_mend && mended(root) ? once_more(argv) : failed();
  only_checks = may_mend;
  Program program = write_program(test);
  if (nerrors || (own_text && may_mend) || presets_go()) return may_mend && mended(root) ? once_more(argv) : failed();
  accepted();
  if (again_) {
#if defined(_WIN32)
    _putenv("FRACTAL_AGAIN=");
#else
    unsetenv("FRACTAL_AGAIN");
#endif
  }
  if (!program.entry && !test) { fprintf(stderr, "fractal: no main.fractal in %s\n", root); return 1; }
  if (eq(what, "check")) { puts("no mistakes"); return 0; }

  char *tools = tool_dir(), *full = fmt("%s", root), *base;
#if defined(_WIN32)
  char abs[4096];
  if (GetFullPathNameA(root, sizeof abs, abs, 0)) full = fmt("%s", abs);
  for (char *c = full; *c; c++) if (*c == '\\') *c = '/';
  _mkdir(fmt("%s/build", full));
#else
  char *abs = realpath(root, 0);
  if (abs) full = abs;
  mkdir(fmt("%s/build", full), 0777);
#endif
  while (strlen(full) > 1 && full[strlen(full) - 1] == '/') full[strlen(full) - 1] = 0;
  base = strrchr(full, '/') ? strrchr(full, '/') + 1 : full;
  bool win = !strncmp(target, "windows", 7), mac = !strncmp(target, "mac", 3), arm = strstr(target, "arm64") != 0;
  char *stem = fmt("%s/build/%s%s", full, base, test ? "-test" : ""), *c = fmt("%s.c", stem), *exe = fmt("%s%s", stem, win ? ".exe" : "");
  bool window = false;
  for (int i = 0; i < ninsts && !test; i++) window |= insts[i]->d->f->lib && eq(insts[i]->d->name, "open_window");
  char *defines = fmt("%s%s%s%s%s%s%s%s", window ? "#define WINDOW\n" : "", program.tasks ? "#define TASKS\n" : "", program.tasks && program.foreign ? "#define CALLS_C\n" : "", program.stops ? "#define STOPS\n" : "", program.ends ? "#define ENDS\n" : "", program.drops ? "#define BORN\n" : "", program.words ? "#define WORDS\n" : "",
                      getenv("FRACTAL_DIRTY") ? "#define DIRTY\n" : getenv("FRACTAL_TAKEN") ? "#define TAKEN\n" : release ? "" : "#define WATCHED\n"); /* DIRTY, for tests: what has ended is overwritten, and its place is not used again. what C leaves undefined ends the program */
  const char *cut = strstr(runtime_c, "@UNICODE@");
  char *runtime = fmt("%s%s%s", slice(runtime_c, 0, (int)(cut - runtime_c)), unicode_c, cut + 9);
#if defined(_WIN32)
  FILE *f = fopen(exe, "rb");
  if (f) { /* Windows does not let go of a program that runs */
    fclose(f);
    if (!(f = fopen(exe, "r+b"))) { fprintf(stderr, "fractal: %s still runs: stop it first\n", exe); return 2; }
    fclose(f);
  }
#endif
  if (program.foreign && !win && !mac) fputs("fractal: foreign code on Linux has never been tried yet\n", stderr);
  char *lib = 0;
  if (win) {
    static const char names[] = KERNEL32;
    char *cache = cache_folder(), *stem_ = fmt("%s/kernel32-%s-%08x", *cache ? cache : fmt("%s/build", full), arm ? "arm64" : "x64", (unsigned)hash_text(names));
    lib = fmt("%s.lib", stem_);
    if (!there_is(lib)) {
      char *def = fmt("%s-%ld.def", stem_, this_process()), *made_ = fmt("%s-%ld.lib", stem_, this_process());
      if (!write_file(def, names) || end_process(start_process(fmt("\"%sllvm-dlltool\" -m %s -d \"%s\" -l \"%s\"", tools, arm ? "arm64" : "i386:x86-64", def, made_))) || !move_file(made_, lib)) return 2;
      remove(def);
    }
  }
  /* objects stand at multiples of 8. on Windows clang would take the i128 in a struct for one at a multiple of 16 */
  char *system_ = win ? fmt("--target=%s-pc-windows-msvc -fpack-struct=8", arm ? "aarch64" : "x86_64") : mac ? fmt("--target=%s-apple-macos13", arm ? "arm64" : "x86_64") : fmt("--target=%s-linux-gnu%s%s", arm ? "aarch64" : "x86_64", program.foreign ? " -DFOREIGN" : "", arm ? " -mno-outline-atomics" : "");
  char *link = win ? fmt("-fuse-ld=lld -Wl,-entry:rt_start -Wl,-subsystem:%s -Wl,-stack:1073741824 \"%s\"", window ? "windows" : "console", lib)
             : mac ? "" : program.foreign ? "-fuse-ld=lld -lc" : "-fuse-ld=lld -static";
  char *options = fmt("-std=gnu11 -w -ffreestanding -fstrict-aliasing -fno-math-errno -ffp-contract=off -fno-stack-protector -fno-ident%s %s", getenv("FRACTAL_DIRTY") ? " -fsanitize=alignment,shift,signed-integer-overflow,integer-divide-by-zero,bool,return,unreachable,float-cast-overflow -fsanitize-trap=all" : "", system_), *clang = fmt("%sclang", tools);
  bool built = false;
  char *fast = fmt("-O3%s -falign-loops=32 -falign-functions=32", mac ? " -mllvm -slp-threshold=1" : ""); /* the alignment: else the speed of a loop depends on what stands before it, up to a quarter. the threshold: with it the clang of a Mac compares letters one by one, which is faster. LLVM 23 does that anyway, and with it calculates floats in pairs, which is slower */
  if (!keep && !getenv("FRACTAL_WHOLE") && (!release || strlen(program.code) > (getenv("FRACTAL_PARTS") ? 0 : 160000))) { /* a small program is ready soon, and in one piece it is faster */
    Job job = {fmt(HOST_EXE, clang), options, runtime, fmt("%s.parts", stem), exe, 0, "-O0", release};
    if (release) job.level = fmt("%s -ffunction-sections -fdata-sections -fvisibility=hidden", fast);
    job.link = win && *tools ? fmt("\"%slld-link\" -nologo -nodefaultlib%s -entry:rt_start -subsystem:%s -stack:1073741824 -out:\"%s\" \"%s\"", tools, release ? " -opt:ref" : "", window ? "windows" : "console", exe, lib)
                             : fmt("\"%s\" %s %s%s -o \"%s\" %s", clang, system_, mac ? "" : "-nostdlib", !release ? "" : win ? " -Wl,-opt:ref" : mac ? " -Wl,-dead_strip -Wl,-x" : " -Wl,--gc-sections -Wl,-s", exe, link);
    built = build_parts(&job, &program, defines);
    if (!built && getenv("FRACTAL_PARTS")) { fputs("fractal: the build of parts failed\n", stderr); return 2; }
  }
  if (!built) {
    Buf all = {0};
    put(&all, defines);
    if (program.ncases) {
      put(&all, fmt("#define CASES %d\nstatic const int rt_tags[] = {", program.ncases));
      for (int i = 0; i < program.ncases; i++) put(&all, fmt("%d,", program.cases[i]));
      put(&all, "};\n");
    }
    put(&all, runtime);
    put(&all, program.numbers);
    put(&all, program.code);
    char *cmd = fmt("\"%s\" %s %s %s \"%s\" -o \"%s\" %s", clang, options, release ? fast : "-O0", mac ? "" : "-nostdlib", c, exe, link), *parts = fmt("%s.parts", stem);
    if (keep || !still_linked(parts, exe, hash_of(hash_text(all.p), cmd, strlen(cmd)))) {
      if (!write_file(c, all.p)) { fprintf(stderr, "fractal: cannot write %s\n", c); return 2; }
      if (end_process(start_process(cmd))) { fprintf(stderr, "fractal: clang could not build %s (this is a bug in fractal)\n", c); return 2; }
      if (!keep) remove(c);
      make_folder(parts);
      now_linked(parts, exe, hash_of(hash_text(all.p), cmd, strlen(cmd)));
    }
  }
  char *near_ = fmt("%s/build/%s%s", asked && getenv("FRACTAL_FOLDER") ? getenv("FRACTAL_FOLDER") : root, base, win ? ".exe" : "");
  if (!test && (!go || (asked && (release || getenv("FRACTAL_FOLDER"))))) printf("built %s (%s)\n", strncmp(near_, "./", 2) ? near_ : near_ + 2, release ? "release" : "debug"); /* who hears nothing looks into the folder, or builds once more */
  if (!go) return 0;
  if (!here) { printf("%s: %d tests for %s, not run: run this file there\n", exe, program.tests, target); return 0; }
  if (asked) { putchar(1); fflush(stdout); } /* from here on the program speaks */
  int r = given && *given ? run_with(exe, given) : run(fmt("\"%s\"", exe));
  if (test && !r) printf(program.tests ? "%d tests passed\n" : "no mistakes, no tests\n", program.tests);
  return r ? r : problems.p != 0;
}
