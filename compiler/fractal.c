/* fractal: compiles a Fractal project to C and lets clang make the program.
   One pass per function instance: check() finds types and structure changes, then gen() writes C.
   Everything it cannot do yet is reported as "not implemented yet", never guessed. */
#define _CRT_SECURE_NO_WARNINGS
#include <ctype.h>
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
#else
#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#endif

static const char runtime_c[] = {
#embed "runtime.c"
    , 0};

/* ---------- small tools ---------- */
static void *need(size_t n) { void *p = calloc(1, n ? n : 1); if (!p) { fputs("fractal: out of memory\n", stderr); exit(2); } return p; }
static char *fmt(const char *f, ...) {
  va_list a, b;
  va_start(a, f);
  va_copy(b, a);
  int n = vsnprintf(0, 0, f, a);
  char *s = need((size_t)n + 1);
  vsnprintf(s, (size_t)n + 1, f, b);
  va_end(a);
  va_end(b);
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
typedef struct { char *path, *dir, *base, *text; } File;
static File **files;
static int nfiles, nerrors;
static jmp_buf give_up;

static void report(File *f, int pos, const char *msg) {
  int line = 1, col = 1;
  for (int i = 0; i < pos && f->text[i]; i++) if (f->text[i] == '\n') { line++; col = 1; } else col++;
  fprintf(stderr, "%s:%d:%d: error: %s\n", f->path, line, col, msg);
  nerrors++;
}
_Noreturn static void fail(File *f, int pos, const char *m, ...) {
  va_list a;
  char buf[1024];
  va_start(a, m);
  vsnprintf(buf, sizeof buf, m, a);
  va_end(a);
  report(f, pos, buf);
  longjmp(give_up, 1);
}
static int line_of(File *f, int pos) { int n = 1; for (int i = 0; i < pos; i++) n += f->text[i] == '\n'; return n; }

/* ---------- words ---------- */
typedef enum { K_END, K_ID, K_INT, K_FLOAT, K_STR, K_INTERP, K_SYM } Kind;
typedef struct { Kind k; int at, end; char *s; int64_t i; double f; } Tok;
typedef struct { File *f; Tok *t; int n, p; } Lex;

static char *slice(const char *s, int a, int b) { char *r = need((size_t)(b - a) + 1); memcpy(r, s + a, (size_t)(b - a)); return r; }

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
    default: fail(f, i - 1, "unknown escape \\%c", s[i]);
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
      if (base == 10 && (s[i] == 'e' || s[i] == 'E') && real) {
        d[n++] = s[i++];
        if (s[i] == '+' || s[i] == '-') d[n++] = s[i++];
        while (i < b && n < 78 && isdigit((unsigned char)s[i])) d[n++] = s[i++];
      }
      d[n] = 0;
      if (!n || isalpha((unsigned char)s[i])) fail(f, at, "not a number");
      PUSH(real ? K_FLOAT : K_INT, at, i);
      if (real) L->t[L->n - 1].f = strtod(d, 0); else L->t[L->n - 1].i = (int64_t)strtoull(d, 0, base);
      continue;
    }
    if (c == '"' || (c == '$' && s[i + 1] == '"')) {
      bool interp = c == '$';
      int in = 0;
      i += interp ? 2 : 1;
      int from = i;
      for (;; i++) {
        if (i >= b || s[i] == '\n') fail(f, at, "text is not closed");
        if (s[i] == '\\') { i++; continue; }
        if (!in && s[i] == '"') break;
        if (!interp) continue;
        if (in && s[i] == '"') { for (i++; i < b && s[i] != '"' && s[i] != '\n'; i++) if (s[i] == '\\') i++; continue; }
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
    if (len == 1 && !strchr("+-*/%<>!=|()[]{},.:;_", c)) fail(f, i, "'%c' is not used in Fractal", c);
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
    if (s[i] == '\\' || ((s[i] == '{' || s[i] == '}') && s[i + 1] == s[i])) { i += 2; continue; }
    if (s[i] != '{') { i++; continue; }
    put(b, slice(s, done, ++i));
    int a = i, depth = 0;
    for (; depth || (s[i] != '}' && s[i] != ',' && s[i] != ':'); i++) {
      if (s[i] == '"') { for (i++; s[i] != '"'; i++) if (s[i] == '\\') i++; continue; }
      if (s[i] == '(' || s[i] == '[') depth++;
      if (s[i] == ')' || s[i] == ']') depth--;
    }
    look(b, f, a, i, open, true);
    done = i;
    while (s[i] != '}') i++;
  }
  put(b, slice(s, done, t->end));
}
static void look(Buf *b, File *f, int from, int to, bool open, bool part) {
  Lex L;
  lex(&L, f, from, to);
  int level = 0, round = 0, tests = 0;
  bool line = true, names = false, first = true;
  for (int i = 0; L.t[i].k != K_END; i++) {
    Tok *t = &L.t[i], *p = i ? t - 1 : 0, *n = t + 1;
    bool sym = t->k == K_SYM, after = p && p->k == K_SYM;
#define S(T, X) ((T) && (T)->k == K_SYM && eq((T)->s, X))
    bool wordy = !sym, before = p && !after;
    if (S(t, "}")) level--;
    if (!part && !level && t->k == K_ID && eq(t->s, "test") && open && !tests++) put(b, "\n");
    if (line && open && !part) for (int k = 0; k < level; k++) put(b, "  ");
    bool space = wordy && before;
    if (open && p && !line) {
      static const char *both[] = {"+", "-", "*", "/", "%", "<", ">", "<=", ">=", "==", "!=", "&&", "||", "=", "|", 0};
      bool sign = S(p, "-") && (i < 2 || (L.t[i - 2].k == K_SYM && !S(&L.t[i - 2], ")") && !S(&L.t[i - 2], "]")) || (L.t[i - 2].k == K_ID && eq(L.t[i - 2].s, "return")));
      for (int k = 0; both[k]; k++) space |= S(t, both[k]) || (S(p, both[k]) && !sign);
      if (S(t, "-") && after && (S(p, "(") || S(p, "["))) space = false;
      space |= S(p, ",") || S(p, ":") || S(t, "{");
      if (p->k == K_ID && (S(t, "(") || S(t, "!") || S(t, "["))) {
        static const char *w[] = {"if", "while", "for", "match", "return", "in", "test", "where", 0};
        for (int k = 0; w[k]; k++) space |= eq(p->s, w[k]);
      }
      space |= wordy && (S(p, "]") || S(p, ")"));
    }
    if (S(t, "-") && S(p, "-")) space = true;
    if (space && !line) put(b, " ");
    line = false;
    if (t->k == K_INTERP) { put(b, "$\""); look_text(b, f, t, open); put(b, "\""); }
    else if (t->k == K_STR) { put(b, "\""); put(b, slice(f->text, t->at, t->end)); put(b, "\""); }
    else put(b, slice(f->text, t->at, t->end));
    if (first && t->k == K_ID && eq(t->s, "enum")) names = true;
    first = false;
    if (S(t, "(") || S(t, "[")) round++;
    if (S(t, ")") || S(t, "]")) round--;
    if (S(t, "{")) level++;
    if (part || round || n->k == K_END) continue;
    if (S(t, "}") && n->k == K_ID && eq(n->s, "else")) { if (open) put(b, " "); continue; }
    if (S(t, "{") && S(n, "}")) continue;
    if (S(t, ";") || S(t, "{") || S(t, "}") || (names && open && (S(t, ",") || S(n, "}")))) { put(b, "\n"); line = true; }
    else if (names && S(n, "}")) { put(b, "\n"); line = true; }
  }
  if (!part) put(b, "\n");
}

/* ---------- tree ---------- */
typedef enum { T_NONE, T_INT, T_FLOAT, T_BOOL, T_TEXT, T_LIST, T_STRUCT, T_ENUM, T_NULL, T_OPEN } TKind;
typedef struct Type Type;
typedef struct Def Def;
struct Type { TKind k; Type *of; Def *def; };
static Type t_none = {T_NONE}, t_int = {T_INT}, t_float = {T_FLOAT}, t_bool = {T_BOOL}, t_text = {T_TEXT}, t_null = {T_NULL};

typedef struct { int id; char *name; Type *type; bool param; } Slot;
typedef struct Inst Inst;
typedef enum {
  N_INT, N_FLOAT, N_BOOL, N_TEXT, N_NULL, N_NAME, N_INTERP, N_CALL, N_BUILD, N_FIELD, N_INDEX, N_LIST, N_COMP, N_RANGE, N_NEG, N_NOT, N_BIN,
  N_SET, N_IF, N_WHILE, N_FOR, N_BREAK, N_RETURN, N_EXPR, N_BLOCK, N_MATCH, N_ARM
} NKind;
typedef struct Node Node;
struct Node {
  NKind k;
  int at, i, n;
  Node *a, *b, *c, *d;
  Node **kids;
  char *s, *fmt, **names;
  int64_t v;
  double f;
  bool safe;    /* an index already proven to be in range */
  bool escapes; /* a loop body that gives text or an object to an outer variable */
  /* filled by check */
  Type *t;
  Slot *slot;
  Inst *inst;
  Node *value; /* constant */
};
typedef struct { char *name; int at; char *tname; Node *where; Type *t; bool remove; Node *te; } Field;
typedef enum { D_FUNCTION, D_STRUCT, D_ENUM, D_CONST } DKind;
struct Def {
  DKind k;
  File *f;
  int at;
  char *name;
  Field *fields; int nfields;
  Node *ret, *where, *body;
  Node **tests; int ntests;
  char **from; int nfrom;
  Def **origin;
  int state; /* 0 new, 1 resolving, 2 done */
  Type type;
  Type *t;
  bool emitted;
};
struct Inst { Def *d; Type **pt; Type *rt; int id; bool done; };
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
static void want(Lex *L, const char *s) { if (!got(L, s)) fail(L->f, cur(L)->at, "expected '%s' but found %s", s, seen(L)); }
static bool word(const char *s) {
  static const char *w[] = {"void", "function", "struct", "enum", "public", "from", "if", "else", "match", "for", "in", "while", "break", "return", "try", "as", "test", "where", "raw", "spawn", "true", "false", "null", 0};
  for (int i = 0; w[i]; i++) if (eq(s, w[i])) return true;
  return false;
}
static char *ident(Lex *L, const char *what) {
  Tok *t = cur(L);
  if (t->k != K_ID) fail(L->f, t->at, "expected %s but found %s", what, seen(L));
  if (word(t->s)) fail(L->f, t->at, "'%s' is a keyword", t->s);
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
/* a type: N_NAME, or N_LIST with a */
static Node *type_expr(Lex *L) {
  int at = cur(L)->at;
  Node *n = node(L, N_NAME, at);
  n->s = path_name(L, "a type");
  if (is(L, "<")) fail(L->f, at, "%s<...> is not implemented yet", n->s);
  while (got(L, "[")) {
    want(L, "]");
    Node *l = node(L, N_LIST, at);
    l->a = n;
    n = l;
  }
  return n;
}
static Node *interp(Lex *L, Tok *t) {
  File *f = L->f;
  const char *s = f->text;
  Node *n = node(L, N_INTERP, t->at);
  int i = t->at, from = i;
  while (i <= t->end) {
    bool twice = i < t->end && (s[i] == '{' || s[i] == '}') && s[i + 1] == s[i];
    if (i < t->end && s[i] == '\\') { i += 2; continue; }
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
      if (s[i] == '"') { for (i++; s[i] != '"'; i++) if (s[i] == '\\') i++; continue; }
      if (s[i] == '(' || s[i] == '[') depth++;
      if (s[i] == ')' || s[i] == ']') depth--;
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
      if (e != s + (colon >= 0 ? colon : i)) fail(f, cut, "expected a width after ,");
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
  if (t->k == K_INT) { L->p++; n = node(L, N_INT, t->at); n->v = t->i; return n; }
  if (t->k == K_FLOAT) { L->p++; n = node(L, N_FLOAT, t->at); n->f = t->f; return n; }
  if (t->k == K_STR) { L->p++; n = node(L, N_TEXT, t->at); n->s = t->s; n->v = t->i; return n; }
  if (t->k == K_INTERP) { L->p++; return interp(L, t); }
  if (got(L, "(")) { n = expr(L); want(L, ")"); return n; }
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
    if (got(L, "true") || got(L, "false")) { n = node(L, N_BOOL, t->at); n->v = eq(t->s, "true"); return n; }
    if (got(L, "null")) return node(L, N_NULL, t->at);
    if (is(L, "try") || is(L, "spawn")) fail(L->f, t->at, "%s is not implemented yet", t->s);
    n = node(L, N_NAME, t->at);
    n->s = ident(L, "a value");
    return n;
  }
  if (L->p && t->k == K_SYM && *t->s == '=' && L->t[L->p - 1].k == K_SYM && strchr("+-*/%", *L->t[L->p - 1].s)) fail(L->f, L->t[L->p - 1].at, "write x=x%s...;", L->t[L->p - 1].s);
  if (L->p && t->k == K_SYM && eq(t->s, ";") && L->t[L->p - 1].k == K_SYM && strchr("+-", *L->t[L->p - 1].s)) fail(L->f, L->t[L->p - 1].at, "write x=x%s1;", L->t[L->p - 1].s);
  if (L->p && t->k == K_SYM && eq(t->s, "+") && L->t[L->p - 1].k == K_SYM && eq(L->t[L->p - 1].s, "+")) fail(L->f, L->t[L->p - 1].at, "write x=x+1;");
  fail(L->f, t->at, "expected a value but found %s", seen(L));
}
static char *path_text(Node *n) { return n->k == N_NAME ? n->s : n->k == N_FIELD && path_text(n->a) ? fmt("%s.%s", path_text(n->a), n->s) : 0; }
static Node *postfix(Lex *L) {
  Node *e = primary(L);
  for (;;) {
    int at = cur(L)->at;
    if (got(L, "(")) {
      Node *n = node(L, N_CALL, e->at);
      n->s = path_text(e);
      if (!n->s) fail(L->f, at, "only a named function can be called");
      const char *last = strrchr(n->s, '.');
      if (isupper((unsigned char)(last ? last[1] : n->s[0]))) n->k = N_BUILD;
      while (!is(L, ")")) {
        if (is(L, "..")) fail(L->f, cur(L)->at, "..x is not implemented yet");
        char *name = 0;
        if (n->k == N_BUILD) { name = ident(L, "a field name"); want(L, ":"); }
        Node *v = expr(L);
        int k = n->n;
        ADD(n->names, k, name);
        ADD(n->kids, n->n, v);
        if (!got(L, ",")) break;
      }
      want(L, ")");
      e = n;
    } else if (got(L, "[")) {
      Node *n = node(L, N_INDEX, at);
      n->a = e;
      n->b = expr(L);
      if (is(L, "..")) fail(L->f, at, "slices are not implemented yet");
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
    Node *a = unary(L);
    if (a->k == N_INT) { a->v = (int64_t)(0 - (uint64_t)a->v); return a; }
    if (a->k == N_FLOAT) { a->f = -a->f; return a; }
    Node *n = node(L, N_NEG, at);
    n->a = a;
    return n;
  }
  if (got(L, "!")) { Node *n = node(L, N_NOT, at); n->a = unary(L); return n; }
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
static Node *block(Lex *L);
static Node *condition(Lex *L) { want(L, "("); Node *n = expr(L); want(L, ")"); return n; }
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
    if (L->t[L->p + 1].k == K_ID && !eq(L->t[L->p + 1].s, "in")) fail(L->f, cur(L)->at, "write for(i in 0..n){ or for(x in list){");
    n->s = got(L, "_") ? "_" : ident(L, "a name");
    want(L, "in");
    n->a = range_or_expr(L);
    want(L, ")");
    n->b = block(L);
    return n;
  }
  if (got(L, "match")) {
    n = node(L, N_MATCH, t->at);
    n->a = condition(L);
    want(L, "{");
    while (!got(L, "}")) {
      Node *arm = node(L, N_ARM, cur(L)->at);
      if (!got(L, "_")) do { Node *p = postfix(L); ADD(arm->kids, arm->n, p); } while (got(L, "|"));
      arm->b = block(L);
      ADD(n->kids, n->n, arm);
    }
    return n;
  }
  if (is(L, "raw") || is(L, "destroy")) fail(L->f, t->at, "%s is not implemented yet", t->s);
  if (got(L, "break")) n = node(L, N_BREAK, t->at);
  else if (got(L, "return")) { n = node(L, N_RETURN, t->at); if (!is(L, ";")) n->a = expr(L); }
  else {
    bool list = L->t[L->p + 1].k == K_SYM && eq(L->t[L->p + 1].s, "[") && L->t[L->p + 2].k == K_SYM && eq(L->t[L->p + 2].s, "]");
    if (t->k == K_ID && !word(t->s) && (L->t[L->p + 1].k == K_ID || list)) fail(L->f, t->at, "a variable is written without a type: %s=...;", list ? "x" : L->t[L->p + 1].s);
    Node *e = expr(L);
    Tok *o = cur(L);
    if (o->k == K_SYM && strchr("+-*/%", *o->s) && L->t[L->p + 1].k == K_SYM) fail(L->f, o->at, "write x=x%s...;", o->s);
    if (is(L, "=")) {
      n = node(L, N_SET, cur(L)->at);
      L->p++;
      if (e->k != N_NAME && e->k != N_FIELD && e->k != N_INDEX) fail(L->f, e->at, "cannot give this a value");
      n->a = e;
      n->b = expr(L);
    } else { n = node(L, N_EXPR, t->at); n->a = e; }
  }
  want(L, ";");
  return n;
}
static Node *block(Lex *L) {
  Node *n = node(L, N_BLOCK, cur(L)->at);
  want(L, "{");
  while (!got(L, "}")) { Node *s = statement(L); ADD(n->kids, n->n, s); }
  return n;
}
static void parse_file(File *f) {
  Lex L;
  lex(&L, f, 0, (int)strlen(f->text));
  static const char *taken[] = {"io", "list", "string", "char", "map", "set", "math", "bits", "file", "time", "foreign", 0};
  for (int i = 0; taken[i]; i++) if (eq(f->dir, taken[i]) || !strncmp(f->dir, fmt("%s/", taken[i]), strlen(taken[i]) + 1)) fail(f, 0, "the codespace %s belongs to the standard library: give this folder another name", taken[i]);
  Def *d = need(sizeof *d);
  d->f = f;
  if (got(&L, "public")) {}
  if (is(&L, "struct") || is(&L, "enum")) {
    d->k = is(&L, "enum") ? D_ENUM : D_STRUCT;
    L.p++;
    d->at = cur(&L)->at;
    d->name = ident(&L, "a name");
    if (is(&L, ":")) fail(f, cur(&L)->at, "an enum with a number type is not implemented yet");
    if (d->k == D_STRUCT && got(&L, "from")) do { char *s = path_name(&L, "a struct"); ADD(d->from, d->nfrom, s); } while (got(&L, ","));
    if (is(&L, "where")) fail(f, cur(&L)->at, "a struct with a condition is not implemented yet");
    want(&L, "{");
    int64_t next = 0;
    while (!got(&L, "}")) {
      Field p = {.at = cur(&L)->at};
      if (d->k == D_ENUM) {
        p.name = ident(&L, "a name");
        if (is(&L, "(")) fail(f, cur(&L)->at, "enum cases with data are not implemented yet");
        if (got(&L, "=")) { Node *v = unary(&L); if (v->k != N_INT) fail(f, v->at, "expected a number"); next = v->v; }
        p.where = node(&L, N_INT, p.at);
        p.where->v = next++;
        if (!is(&L, "}")) want(&L, ",");
      } else {
        if (got(&L, "-")) p.remove = true; else p.te = type_expr(&L);
        p.name = ident(&L, "a name");
        want(&L, ";");
      }
      ADD(d->fields, d->nfields, p);
    }
  } else {
    if (is(&L, "function")) fail(f, cur(&L)->at, "write the type of the result first: int name(int x){...}. no result: void");
    if (!got(&L, "void")) d->ret = type_expr(&L);
    d->at = cur(&L)->at;
    d->name = ident(&L, "a name");
    if (d->ret && got(&L, "=")) {
      d->k = D_CONST;
      d->body = expr(&L);
      want(&L, ";");
    } else {
      d->k = D_FUNCTION;
      want(&L, "(");
      while (!is(&L, ")")) {
        Field p = {0};
        p.te = type_expr(&L);
        p.at = cur(&L)->at;
        p.name = ident(&L, "a parameter");
        if (got(&L, "where")) p.where = expr(&L);
        ADD(d->fields, d->nfields, p);
        if (!got(&L, ",")) break;
      }
      want(&L, ")");
      if (got(&L, "where")) d->where = expr(&L);
      if (is(&L, "{")) d->body = block(&L); else want(&L, ";");
      while (is(&L, "test")) {
        Node *t = node(&L, N_EXPR, cur(&L)->at);
        L.p++;
        if (is(&L, "{")) t->b = block(&L);
        else { t->a = expr(&L); want(&L, ";"); }
        ADD(d->tests, d->ntests, t);
      }
    }
  }
  if (cur(&L)->k != K_END) fail(f, cur(&L)->at, "one definition per file: found %s after it", seen(&L));
  if (!eq(d->name, f->base)) fail(f, d->at, "the file is named %s but defines %s", f->base, d->name);
  if (d->k == D_FUNCTION ? !islower((unsigned char)d->name[0]) : !isupper((unsigned char)d->name[0])) fail(f, d->at, "functions start with a small letter, types and constants with a capital");
  d->type.k = d->k == D_ENUM ? T_ENUM : T_STRUCT;
  d->type.def = d;
  ADD(defs, ndefs, d);
}

/* ---------- names and types ---------- */
static Type *real(Type *t) { while (t->k == T_OPEN && t->of) t = t->of; return t; }
static char *tname(Type *t) {
  t = real(t);
  switch (t->k) {
  case T_NONE: return "nothing";
  case T_INT: return "int";
  case T_FLOAT: return "float";
  case T_BOOL: return "bool";
  case T_TEXT: return "string";
  case T_NULL: return "null";
  case T_OPEN: return "?";
  case T_LIST: return fmt("%s[]", tname(t->of));
  default: return t->def->name;
  }
}
static bool same(Type *a, Type *b) {
  a = real(a);
  b = real(b);
  if (a == b) return true;
  if (a->k == T_OPEN) { a->of = b; return true; }
  if (b->k == T_OPEN) { b->of = a; return true; }
  if (a->k != b->k) return false;
  return a->k == T_LIST ? same(a->of, b->of) : a->k == T_STRUCT || a->k == T_ENUM ? a->def == b->def : true;
}
static bool is_ref(Type *t) { t = real(t); return t->k == T_LIST || t->k == T_STRUCT; }
static bool heavy(Type *t) { t = real(t); return is_ref(t) || t->k == T_TEXT || t->k == T_NULL; }

/* Where something is declared never matters. A name that exists once is found from anywhere. Functions may share a name
   when their first parameters differ: the type of the first value chooses. What is left over needs the full codespace. */
static char *full_name(Def *d) {
  char *s = *d->f->dir ? fmt("%s.%s", d->f->dir, d->name) : d->name;
  for (char *c = s; *c; c++) if (*c == '/') *c = '.';
  return s;
}
static Type *type_of(File *f, Node *n);
static void resolve_struct(Def *d);
static Def *only_one(File *from, int at, const char *name, Def **hit, int n) {
  if (n < 2) return n ? hit[0] : 0;
  Buf b = {0};
  for (int i = 0; i < n; i++) put(&b, fmt("%s%s", i ? " or " : "", full_name(hit[i])));
  fail(from, at, "%s is defined in %d places: write %s", name, n, b.p);
}
static Def *lookup(File *from, int at, const char *name, DKind k1, DKind k2) {
  Def **hit = 0;
  int n = 0;
  bool path = strchr(name, '.') != 0;
  for (int i = 0; i < ndefs; i++)
    if ((defs[i]->k == k1 || defs[i]->k == k2) && eq(path ? full_name(defs[i]) : defs[i]->name, name)) ADD(hit, n, defs[i]);
  if (!n) fail(from, at, "%s is not defined", name);
  return only_one(from, at, name, hit, n);
}
static Def *lookup_function(File *from, int at, Type *first, const char *name) {
  Def **all = 0, **hit = 0, **line_ = 0;
  int n = 0, m = 0, k = 0;
  bool path = strchr(name, '.') != 0;
  for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_FUNCTION && eq(path ? full_name(defs[i]) : defs[i]->name, name)) ADD(all, n, defs[i]);
  if (path || !n) return only_one(from, at, name, all, n);
  first = first ? real(first) : 0;
  if (first && (first->k == T_STRUCT || first->k == T_ENUM)) { /* the type itself, then its originals */
    ADD(line_, k, first->def);
    for (int i = 0; i < k; i++) {
      for (int j = 0; j < n; j++) {
        if (!all[j]->nfields) continue;
        Type *t = type_of(all[j]->f, all[j]->fields[0].te);
        if ((t->k == T_STRUCT || t->k == T_ENUM) && t->def == line_[i]) ADD(hit, m, all[j]);
      }
      if (m) return only_one(from, at, name, hit, m);
      for (int j = 0; j < line_[i]->nfrom; j++) if (line_[i]->origin && line_[i]->origin[j]) ADD(line_, k, line_[i]->origin[j]);
    }
  } else if (first && n > 1) {
    for (int j = 0; j < n; j++) if (all[j]->nfields && eq(tname(type_of(all[j]->f, all[j]->fields[0].te)), tname(first))) ADD(hit, m, all[j]);
    if (m) return only_one(from, at, name, hit, m);
  }
  return only_one(from, at, name, all, n);
}
static Type *type_of(File *f, Node *n) {
  if (n->k == N_LIST) { Type *t = need(sizeof *t); t->k = T_LIST; t->of = type_of(f, n->a); return t; }
  if (eq(n->s, "int")) return &t_int;
  if (eq(n->s, "float")) return &t_float;
  if (eq(n->s, "bool")) return &t_bool;
  if (eq(n->s, "string")) return &t_text;
  static const char *later[] = {"char", "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize", "isize", "f32", "Map", "Set", "Chan", "Result", 0};
  for (int i = 0; later[i]; i++) if (eq(n->s, later[i])) fail(f, n->at, "%s is not implemented yet", n->s);
  return &lookup(f, n->at, n->s, D_STRUCT, D_ENUM)->type;
}
static Field *field_of(Def *d, const char *name) { for (int i = 0; i < d->nfields; i++) if (eq(d->fields[i].name, name)) return &d->fields[i]; return 0; }
static void resolve_struct(Def *d) {
  if (d->state == 2) return;
  if (d->state == 1) fail(d->f, d->at, "%s is a copy of itself", d->name);
  d->state = 1;
  Field *own = d->fields, *all = 0;
  int nown = d->nfields, n = 0;
  d->origin = need(sizeof(Def *) * (size_t)(d->nfrom + 1));
  for (int i = 0; i < d->nfrom; i++) {
    Def *o = d->origin[i] = lookup(d->f, d->at, d->from[i], D_STRUCT, D_STRUCT);
    resolve_struct(o);
    for (int j = 0; j < o->nfields; j++) {
      bool twice = false, mine = false;
      for (int m = 0; m < n; m++) twice |= eq(all[m].name, o->fields[j].name);
      for (int m = 0; m < nown; m++) mine |= eq(own[m].name, o->fields[j].name);
      if (twice && !mine) fail(d->f, d->at, "%s comes from two originals: name it here to choose its type, or remove it", o->fields[j].name);
      if (!twice) ADD(all, n, o->fields[j]);
    }
  }
  for (int i = 0; i < nown; i++) {
    int j = 0;
    while (j < n && !eq(all[j].name, own[i].name)) j++;
    if (own[i].remove) {
      if (j == n) fail(d->f, own[i].at, "%s is not in the original", own[i].name);
      memmove(all + j, all + j + 1, sizeof *all * (size_t)(n - j - 1));
      n--;
      continue;
    }
    own[i].t = type_of(d->f, own[i].te);
    if (j < n) all[j] = own[i]; else ADD(all, n, own[i]);
  }
  d->fields = all;
  d->nfields = n;
  d->state = 2;
}
static bool copy_of(Def *a, Def *b) {
  if (a == b) return true;
  for (int i = 0; i < a->nfrom; i++) if (copy_of(a->origin[i], b)) return true;
  return false;
}

/* ---------- check ---------- */
typedef struct { char *name; Slot *slot; bool mixed; Type *was; } Var;
static File *F;
static Inst *I;
static Var *vars;
static int nvars;
static Slot **slots;
static int nslots;
static Inst **insts;
static int ninsts;
static int loops;

static Slot *slot_for(char *name, Type *t) {
  for (int i = 0; i < nslots; i++)
    if (eq(slots[i]->name, name) && real(slots[i]->type)->k != T_OPEN && real(t)->k != T_OPEN && real(slots[i]->type)->k == real(t)->k && (real(t)->k != T_LIST || real(real(t)->of)->k != T_OPEN) && same(slots[i]->type, t)) return slots[i];
  Slot *s = need(sizeof *s);
  s->id = nslots;
  s->name = name;
  s->type = t;
  ADD(slots, nslots, s);
  return s;
}
static Var *find_var(const char *name) { for (int i = nvars - 1; i >= 0; i--) if (eq(vars[i].name, name)) return &vars[i]; return 0; }
static void add_var(char *name, Slot *s) { Var v = {name, s, false, 0}; ADD(vars, nvars, v); }

static Type *check(Node *n);
static void check_block(Node *n);
/* may a value of type t be stored where want is declared? */
static void fits(Node *n, Type *want, const char *where) {
  Type *t = real(n->t), *w = real(want);
  if (same(t, w)) return;
  if ((t->k == T_INT || t->k == T_FLOAT) && (w->k == T_INT || w->k == T_FLOAT)) return;
  if (t->k == T_NULL && is_ref(w)) return;
  if (t->k == T_NULL) fail(F, n->at, "null in a %s is not implemented yet", tname(w));
  if (t->k == T_STRUCT && w->k == T_STRUCT && copy_of(t->def, w->def)) fail(F, n->at, "keeping a %s in a place declared as %s is not implemented yet", tname(t), tname(w));
  fail(F, n->at, "%s needs %s but this is %s", where, tname(w), tname(t));
}
static Inst *instance(Def *d, Type **pt, Node *at) {
  for (int i = 0; i < ninsts; i++) {
    bool ok = insts[i]->d == d;
    for (int j = 0; ok && j < d->nfields; j++) ok = same(insts[i]->pt[j], pt[j]);
    if (ok) return insts[i];
  }
  Inst *n = need(sizeof *n);
  n->d = d;
  n->pt = pt;
  n->rt = d->ret ? type_of(d->f, d->ret) : &t_none;
  for (int j = 0; j < d->nfields; j++) {
    Type *declared = type_of(d->f, d->fields[j].te);
    if (real(declared)->k == T_STRUCT && real(n->rt) == real(declared)) n->rt = pt[j];
  }
  n->id = ninsts;
  if (!d->body) fail(at ? F : d->f, at ? at->at : d->at, "%s is only a requirement here: write it for this struct", d->name);
  ADD(insts, ninsts, n);
  return n;
}
typedef enum { B_NO, B_PRINT, B_PRINT_ERROR, B_LENGTH, B_PUSH, B_ABS, B_MIN, B_MAX, B_SQRT, B_POWER, B_AND, B_OR, B_XOR, B_NOT, B_SHL, B_SHR, B_JOIN } Built;
/* the standard library: always written with its codespace */
static const struct { const char *name; Built b; int args; } library[] = {
  {"io.print", B_PRINT, 1}, {"io.print_error", B_PRINT_ERROR, 1}, {"list.length", B_LENGTH, 1}, {"list.push", B_PUSH, 2},
  {"string.length", B_LENGTH, 1}, {"string.join", B_JOIN, 2}, {"math.absolute", B_ABS, 1}, {"math.minimum", B_MIN, 2}, {"math.maximum", B_MAX, 2},
  {"math.square_root", B_SQRT, 1}, {"math.power", B_POWER, 2}, {"bits.and", B_AND, 2}, {"bits.or", B_OR, 2}, {"bits.xor", B_XOR, 2},
  {"bits.not", B_NOT, 1}, {"bits.shift_left", B_SHL, 2}, {"bits.shift_right", B_SHR, 2}};
#define LIBRARY (int)(sizeof library / sizeof *library)
static int built(const char *s) { /* its place in the library, or -1 */
  for (int i = 0; i < LIBRARY; i++) if (eq(s, library[i].name)) return i;
  return -1;
}
static char *library_name(const char *s) { /* where the library has a function of this name */
  Buf b = {0};
  const char *dot = strrchr(s, '.');
  for (int i = 0; i < LIBRARY; i++) if (eq(strchr(library[i].name, '.') + 1, dot ? dot + 1 : s)) put(&b, fmt("%s%s", b.n ? " or " : "", library[i].name));
  return b.n ? b.p : 0;
}
static void number(Node *n) { TKind k = real(n->t)->k; if (k != T_INT && k != T_FLOAT) fail(F, n->at, "expected a number but this is %s", tname(n->t)); }
static void only(Node *n, Type *t) { if (!same(n->t, t)) fail(F, n->at, "expected %s but this is %s", tname(t), tname(n->t)); }
static Type *check_built(Node *n, int at) {
  Built b = library[at].b;
  if (n->n != library[at].args) fail(F, n->at, "%s takes %d values", n->s, library[at].args);
  Type *t = real(n->kids[0]->t);
  n->v = b;
  switch (b) {
  case B_PRINT: case B_PRINT_ERROR: only(n->kids[0], &t_text); return &t_none;
  case B_LENGTH: if (t->k != (*n->s == 's' ? T_TEXT : T_LIST)) fail(F, n->at, t->k == T_TEXT ? "this is string: write string.length" : t->k == T_LIST ? "this is %s: write list.length" : "%s has no length", tname(t)); return &t_int;
  case B_JOIN: if (t->k != T_LIST || real(t->of)->k != T_TEXT) fail(F, n->kids[0]->at, "string.join needs string[] but this is %s", tname(t)); only(n->kids[1], &t_text); return &t_text;
  case B_PUSH: if (t->k != T_LIST) fail(F, n->at, "list.push needs a list but this is %s", tname(t)); fits(n->kids[1], t->of, "this list"); return &t_none;
  case B_ABS: number(n->kids[0]); return t;
  case B_SQRT: number(n->kids[0]); return &t_float;
  case B_POWER: number(n->kids[0]); only(n->kids[1], &t_int); return t;
  case B_MIN: case B_MAX: number(n->kids[0]); number(n->kids[1]); return t->k == T_FLOAT || real(n->kids[1]->t)->k == T_FLOAT ? &t_float : &t_int;
  default: for (int i = 0; i < n->n; i++) only(n->kids[i], &t_int); return &t_int;
  }
}
static Type *element(Node *n) {
  Type *t = real(n->t);
  if (n->k == N_RANGE) return &t_int;
  if (t->k != T_LIST) fail(F, n->at, "cannot go through %s", tname(t));
  return t->of;
}
static char *last_part(char *path) { char *dot = strrchr(path, '.'); return dot ? dot + 1 : path; }
static char *outside(Node *n) { /* the text of a.b.C when it starts with a codespace or a type, not with a variable */
  Node *root = n;
  while (root->k == N_FIELD) root = root->a;
  return root->k == N_NAME && !find_var(root->s) ? path_text(n) : 0;
}
static Type *constant(Node *n, char *name) {
  Def *d = lookup(F, n->at, name, D_CONST, D_CONST);
  Type *t = type_of(d->f, d->ret);
  n->value = need(sizeof *n);
  *n->value = *d->body;
  File *keep = F;
  F = d->f;
  check(n->value);
  fits(n->value, t, d->name);
  F = keep;
  return t;
}
static Type *check_(Node *n) {
  switch (n->k) {
  case N_INT: return &t_int;
  case N_FLOAT: return &t_float;
  case N_BOOL: return &t_bool;
  case N_TEXT: return &t_text;
  case N_NULL: return &t_null;
  case N_NAME: {
    Var *v = find_var(n->s);
    n->value = 0;
    if (v) {
      if (v->mixed) fail(F, n->at, "%s is %s on one path and %s on another: give it a new value first", n->s, tname(v->was), tname(v->slot->type));
      n->slot = v->slot;
      return v->slot->type;
    }
    if (isupper((unsigned char)n->s[0])) {
      if (eq(n->s, "PI")) { n->value = need(sizeof *n); *n->value = (Node){.k = N_FLOAT, .f = 3.141592653589793, .t = &t_float}; return &t_float; }
      return constant(n, n->s);
    }
    fail(F, n->at, "%s has no value yet", n->s);
  }
  case N_INTERP:
    for (int i = 0; i < n->n; i++) {
      Node *p = n->kids[i];
      if (p->k != N_EXPR) continue;
      TKind k = real(check(p->a))->k;
      if (k != T_INT && k != T_FLOAT && k != T_BOOL && k != T_TEXT) fail(F, p->at, "%s in text is not implemented yet", tname(p->a->t));
      if (p->fmt) {
        char c = p->fmt[0], *e;
        long d = p->fmt[1] ? strtol(p->fmt + 1, &e, 10) : -1;
        if (p->fmt[1] && (*e || d < 0 || d > 99)) fail(F, p->at, "unknown format %s", p->fmt);
        if (c == 'E') fail(F, p->at, "format E is not implemented yet");
        if (!c || !strchr("FNXxD", c)) fail(F, p->at, "unknown format %s", p->fmt);
        if (strchr("XxD", c) && k != T_INT) fail(F, p->at, "format %c needs an int but this is %s", c, tname(p->a->t));
        if (strchr("FN", c) && k != T_INT && k != T_FLOAT) fail(F, p->at, "format %c needs a number but this is %s", c, tname(p->a->t));
      }
    }
    return &t_text;
  case N_NEG: check(n->a); number(n->a); return n->a->t;
  case N_NOT: check(n->a); only(n->a, &t_bool); return &t_bool;
  case N_BIN: {
    TKind a = real(check(n->a))->k, b = real(check(n->b))->k;
    bool nums = (a == T_INT || a == T_FLOAT) && (b == T_INT || b == T_FLOAT);
    if (eq(n->s, "&&") || eq(n->s, "||")) { only(n->a, &t_bool); only(n->b, &t_bool); return &t_bool; }
    if (strchr("+-*/%", n->s[0])) {
      if (a == T_TEXT || b == T_TEXT) fail(F, n->at, "build text with $\"{a}{b}\"");
      number(n->a);
      number(n->b);
      return a == T_FLOAT || b == T_FLOAT ? &t_float : &t_int;
    }
    bool equal = eq(n->s, "==") || eq(n->s, "!=");
    if (nums) return &t_bool;
    if (equal && ((is_ref(n->a->t) && b == T_NULL) || (is_ref(n->b->t) && a == T_NULL))) return &t_bool;
    if (!same(n->a->t, n->b->t)) fail(F, n->at, "cannot compare %s with %s", tname(n->a->t), tname(n->b->t));
    if (a == T_LIST || a == T_STRUCT) fail(F, n->at, "comparing %s is not implemented yet", tname(n->a->t));
    if (!equal && a != T_TEXT) fail(F, n->at, "%s has no order", tname(n->a->t));
    return &t_bool;
  }
  case N_LIST: {
    Type *t = need(sizeof *t), *of = need(sizeof *of);
    of->k = T_OPEN;
    t->k = T_LIST;
    t->of = of;
    for (int i = 0; i < n->n; i++) {
      check(n->kids[i]);
      if (i && real(of)->k == T_INT && real(n->kids[i]->t)->k == T_FLOAT) of->of = &t_float;
      fits(n->kids[i], of, "this list");
    }
    return t;
  }
  case N_COMP: {
    int keep = nvars;
    check(n->b);
    Slot *s = slot_for(n->s, element(n->b));
    n->slot = s;
    add_var(n->s, s);
    if (n->c) { check(n->c); only(n->c, &t_bool); }
    check(n->a);
    nvars = keep;
    if (real(n->a->t)->k == T_NONE || real(n->a->t)->k == T_NULL) fail(F, n->a->at, "a list of %s", tname(n->a->t));
    Type *t = need(sizeof *t);
    t->k = T_LIST;
    t->of = n->a->t;
    return t;
  }
  case N_RANGE: check(n->a); check(n->b); only(n->a, &t_int); only(n->b, &t_int); return &t_int;
  case N_INDEX:
    check(n->a);
    check(n->b);
    only(n->b, &t_int);
    if (real(n->a->t)->k != T_LIST) fail(F, n->at, "cannot index %s", tname(n->a->t));
    return real(n->a->t)->of;
  case N_FIELD: {
    char *path = outside(n), *left = outside(n->a);
    if (path && isupper((unsigned char)n->s[0]) && !(left && isupper((unsigned char)last_part(left)[0]))) return constant(n, path);
    if (left && isupper((unsigned char)last_part(left)[0])) {
      Def *d = lookup(F, n->at, left, D_ENUM, D_ENUM);
      Field *c = field_of(d, n->s);
      if (!c) fail(F, n->at, "%s has no case %s", d->name, n->s);
      n->value = c->where;
      n->value->t = &t_int;
      return &d->type;
    }
    n->value = 0;
    Type *t = real(check(n->a));
    if (t->k != T_STRUCT) fail(F, n->at, "%s has no fields", tname(t));
    Field *f = field_of(t->def, n->s);
    if (!f) fail(F, n->at, "%s has no field %s", t->def->name, n->s);
    return f->t;
  }
  case N_BUILD: {
    Def *d = lookup(F, n->at, n->s, D_STRUCT, D_STRUCT);
    for (int i = 0; i < n->n; i++) {
      Field *f = field_of(d, n->names[i]);
      check(n->kids[i]);
      if (!f) fail(F, n->kids[i]->at, "%s has no field %s", d->name, n->names[i]);
      for (int j = 0; j < i; j++) if (eq(n->names[j], n->names[i])) fail(F, n->kids[i]->at, "%s is given twice", n->names[i]);
      fits(n->kids[i], f->t, f->name);
    }
    for (int i = 0; i < d->nfields; i++) {
      bool given = is_ref(d->fields[i].t);
      for (int j = 0; j < n->n; j++) given |= eq(n->names[j], d->fields[i].name);
      if (!given) fail(F, n->at, "%s is not given: null in a %s is not implemented yet", d->fields[i].name, tname(d->fields[i].t));
    }
    return &d->type;
  }
  case N_CALL: {
    for (int i = 0; i < n->n; i++) if (real(check(n->kids[i]))->k == T_NONE) fail(F, n->kids[i]->at, "this gives no value");
    n->inst = 0;
    if (find_var(n->s)) fail(F, n->at, "functions in variables are not implemented yet");
    int b = built(n->s);
    if (b >= 0) return check_built(n, b);
    Def *d = lookup_function(F, n->at, n->n ? n->kids[0]->t : 0, n->s);
    if (!d && library_name(n->s)) fail(F, n->at, "%s is in the standard library: write %s", n->s, library_name(n->s));
    if (!d) fail(F, n->at, "%s is not defined, or not implemented yet", n->s);
    if (n->n != d->nfields) fail(F, n->at, "%s takes %d values but got %d", d->name, d->nfields, n->n);
    Type **pt = need(sizeof *pt * (size_t)(n->n + 1));
    for (int i = 0; i < n->n; i++) {
      Type *w = type_of(d->f, d->fields[i].te), *t = real(n->kids[i]->t);
      pt[i] = w;
      if (t->k == T_STRUCT && w->k == T_STRUCT && copy_of(t->def, w->def)) pt[i] = t;
      else fits(n->kids[i], w, d->fields[i].name);
    }
    n->inst = instance(d, pt, n);
    return n->inst->rt;
  }
  default: fail(F, n->at, "not a value");
  }
}
static Type *check(Node *n) { return n->t = check_(n); }

static void merge(Var *a, int na, Var *b) { /* into vars: a and b are two ways to get here */
  for (int i = 0; i < na; i++) {
    Var r = a[i];
    if (a[i].mixed || b[i].mixed) { r.mixed = true; if (!r.was) r.was = b[i].was ? b[i].was : b[i].slot->type; }
    else if (a[i].slot != b[i].slot) { r.mixed = true; r.was = b[i].slot->type; }
    vars[i] = r;
  }
}
static bool ends(Node *n) { /* does control never pass the end of n? */
  switch (n->k) {
  case N_RETURN: case N_BREAK: return true;
  case N_BLOCK: return n->n && ends(n->kids[n->n - 1]);
  case N_IF: return n->c && ends(n->b) && ends(n->c);
  case N_MATCH: for (int i = 0; i < n->n; i++) if (!ends(n->kids[i]->b)) return false; return n->n > 0;
  case N_WHILE: return n->a->k == N_BOOL && n->a->v && !n->i;
  default: return false;
  }
}
static bool has_break(Node *n) {
  if (!n) return false;
  if (n->k == N_BREAK) return true;
  if (n->k == N_WHILE || n->k == N_FOR) return false;
  if (n->k == N_IF) return has_break(n->b) || has_break(n->c);
  if (n->k == N_ARM) return has_break(n->b);
  if (n->k == N_BLOCK || n->k == N_MATCH) for (int i = 0; i < n->n; i++) if (has_break(n->kids[i])) return true;
  return false;
}
static Var *snap(void) { Var *s = need(sizeof *s * (size_t)(nvars + 1)); memcpy(s, vars, sizeof *s * (size_t)nvars); return s; }
static int outer_from; /* variables below this index belong to code outside the innermost loop */
static bool outer_heavy;

static void check_loop(Node *n, Node *body, char *name, Type *of) {
  int base = nvars, keep_from = outer_from;
  bool keep_heavy = outer_heavy;
  for (int round = 0;; round++) {
    Var *before = snap();
    outer_from = base;
    outer_heavy = false;
    if (name) { n->slot = slot_for(name, of); add_var(name, n->slot); }
    if (n->k == N_WHILE) { check(n->a); only(n->a, &t_bool); }
    loops++;
    check_block(body);
    loops--;
    nvars = base;
    n->escapes = outer_heavy;
    Var *after = snap();
    bool changed = false;
    for (int i = 0; i < base; i++) changed |= before[i].slot != after[i].slot && !before[i].mixed;
    merge(before, base, after);
    if (!changed || round > 8) break;
  }
  outer_from = keep_from;
  outer_heavy = keep_heavy || n->escapes;
}
static void check_statement(Node *n) {
  switch (n->k) {
  case N_BLOCK: check_block(n); break;
  case N_EXPR:
    check(n->a);
    if (n->a->k != N_CALL) fail(F, n->a->at, "this value is not used");
    break;
  case N_SET: {
    Type *t = check(n->b);
    if (real(t)->k == T_NONE) fail(F, n->b->at, "this gives no value");
    if (n->a->k != N_NAME) { check(n->a); if (n->a->value) fail(F, n->a->at, "cannot change this"); fits(n->b, n->a->t, "this place"); break; }
    char *name = n->a->s;
    if (isupper((unsigned char)name[0])) fail(F, n->a->at, "%s is a constant", name);
    if (eq(name, "it")) fail(F, n->a->at, "%s is a word of the language", name);
    Var *v = find_var(name);
    if (v && v - vars < outer_from && heavy(t)) outer_heavy = true;
    if (v && !v->mixed) {
      Type *o = real(v->slot->type);
      if (o->k == T_NULL && is_ref(t)) { v->slot->type = t; }
      else if (real(t)->k == T_NULL && is_ref(o)) {}
      else if (!same(o, t)) v->slot = slot_for(name, t);
    } else if (v) { v->slot = slot_for(name, t); v->mixed = false; v->was = 0; }
    else { add_var(name, slot_for(name, t)); v = &vars[nvars - 1]; }
    n->a->slot = v->slot;
    n->a->value = 0;
    n->a->t = v->slot->type;
    break;
  }
  case N_IF: {
    check(n->a);
    only(n->a, &t_bool);
    int base = nvars;
    Var *before = snap();
    check_block(n->b);
    nvars = base;
    Var *one = snap();
    memcpy(vars, before, sizeof *vars * (size_t)base);
    if (n->c) { if (n->c->k == N_IF) check_statement(n->c); else check_block(n->c); }
    nvars = base;
    Var *two = snap();
    if (ends(n->b)) memcpy(vars, two, sizeof *vars * (size_t)base);
    else if (n->c && ends(n->c)) memcpy(vars, one, sizeof *vars * (size_t)base);
    else merge(one, base, two);
    break;
  }
  case N_MATCH: {
    Type *t = real(check(n->a));
    if (t->k != T_ENUM && t->k != T_INT && t->k != T_TEXT && t->k != T_BOOL) fail(F, n->a->at, "match on %s is not implemented yet", tname(t));
    int base = nvars;
    Var *before = snap(), *sum = 0;
    bool rest = false;
    int covered = 0;
    for (int i = 0; i < n->n; i++) {
      Node *arm = n->kids[i];
      if (rest) fail(F, arm->at, "nothing is left for this pattern");
      rest = !arm->n;
      for (int j = 0; j < arm->n; j++) {
        check(arm->kids[j]);
        only(arm->kids[j], t);
        if (!arm->kids[j]->value && arm->kids[j]->k != N_INT && arm->kids[j]->k != N_TEXT && arm->kids[j]->k != N_BOOL) fail(F, arm->kids[j]->at, "a pattern is a case, a number or a text");
        covered++;
      }
      memcpy(vars, before, sizeof *vars * (size_t)base);
      check_block(arm->b);
      nvars = base;
      if (ends(arm->b)) continue;
      if (sum) { Var *now = snap(); merge(sum, base, now); }
      sum = snap();
    }
    memcpy(vars, sum ? sum : before, sizeof *vars * (size_t)base);
    if (!rest) {
      if (t->k != T_ENUM && !(t->k == T_BOOL && covered >= 2)) fail(F, n->at, "add _ for everything else");
      if (t->k == T_ENUM) for (int c = 0; c < t->def->nfields; c++) {
        bool hit = false;
        for (int i = 0; i < n->n; i++) for (int j = 0; j < n->kids[i]->n; j++) hit |= n->kids[i]->kids[j]->value == t->def->fields[c].where;
        if (!hit) fail(F, n->at, "%s.%s is not covered", t->def->name, t->def->fields[c].name);
      }
    }
    break;
  }
  case N_WHILE: n->i = has_break(n->b); check_loop(n, n->b, 0, 0); break;
  case N_FOR: check(n->a); check_loop(n, n->b, n->s, element(n->a)); break;
  case N_BREAK: if (!loops) fail(F, n->at, "break outside a loop"); break;
  case N_RETURN:
    if (n->a) check(n->a);
    if (!n->a && real(I->rt)->k != T_NONE) fail(F, n->at, "return needs %s", tname(I->rt));
    if (n->a && real(I->rt)->k == T_NONE) fail(F, n->at, "%s has no result: leave out the value, or add : Type", I->d->name);
    if (n->a) fits(n->a, I->rt, "the result");
    break;
  default: fail(F, n->at, "not a statement");
  }
}
static void check_block(Node *n) {
  int keep = nvars;
  for (int i = 0; i < n->n; i++) {
    if (i && ends(n->kids[i - 1])) fail(F, n->kids[i]->at, "this can never run");
    check_statement(n->kids[i]);
  }
  nvars = keep;
}

/* ---------- write C ---------- */
static Buf protos, bodies, *O;
static int temps, level;
typedef struct { int objects, text; } Scope; /* open blocks that own things, innermost last */
static Scope scopes[256];
static int nscopes, scope_ids;
static bool *owns; /* which blocks really own something: the others cost nothing */
static int nowns;

static void line(const char *f, ...) {
  va_list a, b;
  va_start(a, f);
  va_copy(b, a);
  int n = vsnprintf(0, 0, f, a);
  char *s = need((size_t)n + 1);
  vsnprintf(s, (size_t)n + 1, f, b);
  va_end(a);
  va_end(b);
  for (int i = 0; i < level; i++) put(O, "  ");
  put(O, s);
  put(O, "\n");
  free(s);
}
static void own_line(int id, const char *text) { /* a line that is left out when the block owns nothing */
  put(O, fmt("\001%d\002", id));
  line("%s", text);
}
static char *ctype(Type *t) { /* in a variable */
  t = real(t);
  switch (t->k) {
  case T_FLOAT: return "double";
  case T_BOOL: return "_Bool";
  case T_TEXT: return "str";
  case T_NONE: return "void";
  case T_LIST: return "rt_list *";
  case T_STRUCT: return fmt("struct S_%s_%p *", t->def->name, (void *)t->def);
  case T_NULL: return "void *";
  default: return "i64";
  }
}
static char *stype(Type *t) { return is_ref(t) ? "ref" : ctype(t); } /* in a field or element */
static char *where(Node *n) { return fmt("\"%s:%d\"", F->path, line_of(F, n->at)); }
static char *var(Slot *s) { return fmt("v%d_%s", s->id, s->name); }
static char *temp(Type *t, const char *v) { char *n = fmt("t%d", temps++); line("%s %s = %s;", ctype(t), n, v); return n; }
static char *literal(const char *s, int64_t n) {
  Buf b = {0};
  put(&b, "(str){\"");
  for (int64_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    put(&b, c < 32 || c > 126 || c == '"' || c == '\\' || c == '?' ? fmt("\\%03o", c) : fmt("%c", c));
  }
  put(&b, fmt("\", %lld}", (long long)n));
  return b.p;
}
static char *gen(Node *n);
static char *gen_new(Node *n);
static char *owner_block(void);
static char *as(Node *n, Type *want) { /* the value, in the type of the place it goes to */
  char *v = gen(n);
  TKind a = real(n->t)->k, b = real(want)->k;
  if (a == T_INT && b == T_FLOAT) return n->k == N_INT ? fmt("%lld.0", (long long)n->v) : fmt("(double)%s", v);
  if (a == T_FLOAT && b == T_INT) return fmt("rt_f2i(%s)", v);
  return v;
}
static bool fresh(Node *n) { return !n->value && is_ref(n->t) && (n->k == N_BUILD || n->k == N_LIST || n->k == N_COMP || (n->k == N_CALL && n->inst)); }
/* the value on its way to a field, an element or the result: a new object goes there directly */
static char *as_new(Node *n, Type *want) { return fresh(n) ? gen_new(n) : as(n, want); }
static bool clean(Node *n) { /* built here from nothing that already exists, so it cannot contain the place it goes to */
  if (!is_ref(n->t) || n->k == N_NULL) return true;
  if (n->k != N_BUILD && n->k != N_LIST && n->k != N_COMP) return false;
  for (int i = 0; i < n->n; i++) if (!clean(n->kids[i])) return false;
  return n->k != N_COMP || clean(n->a);
}
static char *stored(char *v, Type *t, const char *owner, bool building) {
  if (is_ref(t)) return building ? fmt("rt_store_new((rt_obj *)%s, %s)", owner, v) : fmt("rt_store(%s, (rt_obj *)%s, %s)", owner_block(), owner, v);
  if (real(t)->k == T_TEXT) return fmt("rt_store_text((rt_obj *)%s, %s)", owner, v);
  return v;
}
static char *loaded(char *place, Type *t, Node *n) { return is_ref(t) ? fmt("rt_load(%s, %s)", place, where(n)) : place; }
static bool sure(Node *n) { return n->k == N_BUILD || n->k == N_LIST || n->k == N_COMP; }
static char *place(Node *n);
static char *object(Node *n) {
  if ((n->k == N_FIELD || n->k == N_INDEX) && !n->value && is_ref(n->t)) return temp(n->t, fmt("rt_load_some(%s, %s)", place(n), where(n)));
  char *v = gen(n); if (!sure(n)) line("rt_some(%s, %s);", v, where(n));
  return v;
}
static char *place(Node *n) { /* a field or element, checked, ready to read or write */
  if (n->k == N_FIELD) return fmt("%s->f_%s", object(n->a), n->s);
  if (n->safe) { char *v = gen(n->a); return fmt("((%s *)%s->p)[%s]", stype(n->t), v, gen(n->b)); }
  char *l = object(n->a), *i = gen(n->b);
  line("rt_at(%s, %s, %s);", l, i, where(n));
  return fmt("((%s *)%s->p)[%s]", stype(n->t), l, i);
}
static char *owner_block(void) { /* newest block that owns objects */
  for (int i = nscopes - 1; i >= 0; i--) if (scopes[i].objects) { owns[scopes[i].objects] = true; return fmt("own%d", scopes[i].objects); }
  return "0";
}
static char *open_for(char *name, Node *src, Type *of, Node *at) { /* opens a C loop that gives name each element */
  int id = temps++;
  if (src->k == N_RANGE) {
    char *a = temp(&t_int, gen(src->a)), *b = temp(&t_int, gen(src->b));
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, a, id, b, id);
    level++;
    line("%s = at%d;", name, id);
    return 0;
  }
  char *l = temp(src->t, object(src));
  line("for (i64 at%d = 0; at%d < (i64)%s->n; at%d++) {", id, id, l, id);
  level++;
  line("%s = %s;", name, loaded(fmt("((%s *)%s->p)[at%d]", stype(of), l, id), of, at));
  return l;
}
static char *gen_call(Node *n) {
  char *a[2] = {0};
  if (n->inst) {
    Buf b = {0};
    put(&b, fmt("f%d_%s(", n->inst->id, n->inst->d->name));
    for (int i = 0; i < n->n; i++) {
      char *v = as(n->kids[i], n->inst->pt[i]);
      NKind k = n->kids[i]->k;
      if (n->n > 1 && k != N_NAME && k != N_INT && k != N_FLOAT) v = temp(n->inst->pt[i], v);
      put(&b, i ? ", " : "");
      put(&b, v);
    }
    put(&b, ")");
    if (real(n->t)->k == T_NONE) { line("%s;", b.p); return ""; }
    char *r = temp(n->t, b.p);
    return r;
  }
  Built f = (Built)n->v;
  Type *t = real(n->kids[0]->t);
  if (f == B_PUSH) {
    char *l = object(n->kids[0]);
    char *v = temp(real(t->of), as_new(n->kids[1], t->of));
    char *s = stored(v, t->of, l, clean(n->kids[1]));
    char *k = fmt("t%d", temps++);
    line("%s %s = %s;", stype(t->of), k, s);
    line("RT_ADD(%s, %s, %s);", stype(t->of), l, k);
    return "";
  }
  if (f == B_LENGTH) return t->k == T_TEXT ? fmt("%s.n", temp(t, gen(n->kids[0]))) : fmt("((i64)%s->n)", object(n->kids[0]));
  for (int i = 0; i < n->n; i++) {
    Type *w = f == B_MIN || f == B_MAX || f == B_SQRT ? n->t : n->kids[i]->t;
    a[i] = temp(w, as(n->kids[i], w));
  }
  switch (f) {
  case B_PRINT: line("rt_print(%s);", a[0]); return "";
  case B_PRINT_ERROR: line("rt_eprint(%s);", a[0]); return "";
  case B_JOIN: return temp(n->t, fmt("rt_join(%s, %s)", a[0], a[1]));
  case B_ABS: return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("__builtin_fabs(%s)", a[0]) : fmt("%s < 0 ? (i64)(0 - (u64)%s) : %s", a[0], a[0], a[0]));
  case B_MIN: return temp(n->t, fmt("%s < %s ? %s : %s", a[1], a[0], a[1], a[0]));
  case B_MAX: return temp(n->t, fmt("%s > %s ? %s : %s", a[1], a[0], a[1], a[0]));
  case B_SQRT: return temp(n->t, fmt("__builtin_sqrt(%s)", a[0]));
  case B_POWER: return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("rt_fpow(%s, %s)", a[0], a[1]) : fmt("rt_ipow(%s, %s, %s)", a[0], a[1], where(n)));
  case B_AND: return temp(n->t, fmt("%s & %s", a[0], a[1]));
  case B_OR: return temp(n->t, fmt("%s | %s", a[0], a[1]));
  case B_XOR: return temp(n->t, fmt("%s ^ %s", a[0], a[1]));
  case B_NOT: return temp(n->t, fmt("~%s", a[0]));
  case B_SHL: return temp(n->t, fmt("rt_shl(%s, %s)", a[0], a[1]));
  default: return temp(n->t, fmt("rt_shr(%s, %s)", a[0], a[1]));
  }
}
static char *gen(Node *n) {
  char *v = gen_new(n);
  if (fresh(n)) line("rt_own(%s, %s);", owner_block(), v);
  return v;
}
static char *gen_new(Node *n) {
  if (n->value) { char *v = as(n->value, real(n->t)->k == T_ENUM ? &t_int : n->t); return v; }
  switch (n->k) {
  case N_INT: return n->v == INT64_MIN ? "(-0x7FFFFFFFFFFFFFFFll - 1)" : fmt("%lldll", (long long)n->v);
  case N_FLOAT: return fmt("%.17g%s", n->f, strpbrk(fmt("%.17g", n->f), ".en") ? "" : ".0");
  case N_BOOL: return n->v ? "1" : "0";
  case N_TEXT: return literal(n->s, n->v);
  case N_NULL: return "0";
  case N_NAME: return var(n->slot);
  case N_CALL: return gen_call(n);
  case N_NEG: return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("-%s", gen(n->a)) : fmt("(i64)(0 - (u64)%s)", gen(n->a)));
  case N_NOT: return temp(n->t, fmt("!%s", gen(n->a)));
  case N_FIELD: case N_INDEX: return temp(n->t, loaded(place(n), n->t, n));
  case N_INTERP: {
    char **v = need(sizeof *v * (size_t)(n->n + 1));
    for (int i = 0; i < n->n; i++) if (n->kids[i]->k == N_EXPR) v[i] = temp(n->kids[i]->a->t, gen(n->kids[i]->a));
    char *s = fmt("t%d", temps++);
    line("char *%s = rt_top;", s);
    for (int i = 0; i < n->n; i++) {
      Node *p = n->kids[i];
      if (p->k == N_TEXT) { char *t = literal(p->s, p->v); line("sb_put(%s, %lld);", fmt("(%s).p", t), (long long)p->v); continue; }
      TKind k = real(p->a->t)->k;
      char *from = s;
      if (p->v) { from = fmt("t%d", temps++); line("char *%s = rt_top;", from); }
      char c = p->fmt ? p->fmt[0] : 0;
      int d = p->fmt && p->fmt[1] ? atoi(p->fmt + 1) : c == 'F' || c == 'N' ? 2 : 0;
      if (c == 'F' || c == 'N') line("sb_fixed(%s%s, %d, %d);", k == T_INT ? "(double)" : "", v[i], d, c == 'N');
      else if (c == 'X' || c == 'x') line("sb_hex(%s, %d, %d);", v[i], d, c == 'X');
      else if (k == T_INT) line("sb_int(%s, %d, 0);", v[i], d);
      else if (k == T_FLOAT) line("sb_float(%s);", v[i]);
      else if (k == T_BOOL) line("sb_bool(%s);", v[i]);
      else line("sb_put(%s.p, %s.n);", v[i], v[i]);
      if (p->v) line("sb_align(%s, %lld);", from, (long long)p->v);
    }
    return temp(&t_text, fmt("sb_end(%s)", s));
  }
  case N_LIST: {
    char *l = temp(n->t, "rt_list_new()");
    Type *of = real(real(n->t)->of);
    if (n->n) line("rt_grow(%s, sizeof(%s), %d);", l, stype(of), n->n);
    for (int i = 0; i < n->n; i++) {
      char *v = temp(of, as_new(n->kids[i], of)), *k = fmt("t%d", temps++);
      line("%s %s = %s;", stype(of), k, stored(v, of, l, true));
      line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    }
    return l;
  }
  case N_COMP: {
    char *l = temp(n->t, "rt_list_new()");
    Type *of = real(real(n->t)->of);
    bool known = n->b->k == N_RANGE && !n->c;
    char *va = 0, *vb = 0, *nth = 0;
    if (known) {
      va = temp(&t_int, gen(n->b->a));
      vb = temp(&t_int, gen(n->b->b));
      line("rt_room(%s, sizeof(%s), %s < %s ? (i64)((u64)%s - (u64)%s) : 0, %s);", l, stype(of), va, vb, vb, va, where(n));
      int id = temps++;
      line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
      level++;
      line("%s = at%d;", var(n->slot), id);
      nth = fmt("(at%d - %s)", id, va);
    } else open_for(var(n->slot), n->b, element(n->b), n);
    if (n->c) { line("if (%s) {", gen(n->c)); level++; }
    char *v = temp(of, gen_new(n->a)), *k = fmt("t%d", temps++);
    line("%s %s = %s;", stype(of), k, stored(v, of, l, true));
    if (known) line("((%s *)%s->p)[%s] = %s;", stype(of), l, nth, k);
    else line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    if (n->c) { level--; line("}"); }
    level--;
    line("}");
    if (known) line("%s->n = (char *)(%s < %s ? (u64)%s - (u64)%s : 0);", l, va, vb, vb, va);
    return l;
  }
  case N_BUILD: {
    Def *d = real(n->t)->def;
    char **v = need(sizeof *v * (size_t)(n->n + 1));
    for (int i = 0; i < n->n; i++) { Type *ft = field_of(d, n->names[i])->t; v[i] = temp(ft, as_new(n->kids[i], ft)); }
    char *o = temp(n->t, fmt("rt_new(sizeof(struct S_%s_%p))", d->name, (void *)d));
    for (int i = 0; i < n->n; i++) line("%s->f_%s = %s;", o, n->names[i], stored(v[i], field_of(d, n->names[i])->t, o, true));
    return o;
  }
  case N_BIN: {
    char *op = n->s;
    if (eq(op, "&&") || eq(op, "||")) {
      char *r = temp(&t_bool, gen(n->a));
      line("if (%s%s) {", eq(op, "||") ? "!" : "", r);
      level++;
      line("%s = %s;", r, gen(n->b));
      level--;
      line("}");
      return r;
    }
    TKind a = real(n->a->t)->k, b = real(n->b->t)->k;
    if (a == T_TEXT) {
      char *x = temp(&t_text, gen(n->a)), *y = temp(&t_text, gen(n->b));
      if (eq(op, "==")) return temp(&t_bool, fmt("rt_eq(%s, %s)", x, y));
      if (eq(op, "!=")) return temp(&t_bool, fmt("!rt_eq(%s, %s)", x, y));
      return temp(&t_bool, fmt("rt_cmp(%s, %s) %s 0", x, y, op));
    }
    bool real_ = a == T_FLOAT || b == T_FLOAT;
    Type *w = real_ ? &t_float : a == T_NULL ? n->b->t : n->a->t;
    char *x = as(n->a, w);
    if (n->a->k == N_CALL || n->b->k == N_CALL) x = temp(w, x);
    char *y = as(n->b, w);
    if (strchr("=!<>", op[0])) return temp(&t_bool, fmt("%s %s %s", x, op, y));
    if (real_) return temp(n->t, op[0] == '%' ? fmt("rt_fmod(%s, %s)", x, y) : fmt("%s %s %s", x, op, y));
    if (op[0] == '/' || op[0] == '%') {
      if (n->b->k == N_INT && n->b->v == 0) fail(F, n->at, "divided by zero");
      return temp(n->t, fmt("rt_%s(%s, %s, %s)", op[0] == '/' ? "div" : "mod", x, y, where(n)));
    }
    return temp(n->t, fmt("(i64)((u64)%s %s (u64)%s)", x, op, y));
  }
  default: fail(F, n->at, "not a value");
  }
}
static void gen_block(Node *n);
static void close_scopes(int down_to) { /* for return and break: end what the open blocks own */
  for (int i = nscopes - 1; i >= down_to; i--) {
    if (scopes[i].objects) own_line(scopes[i].objects, fmt("rt_block_end(own%d);", scopes[i].objects));
    if (scopes[i].text) line("rt_top = mark%d;", scopes[i].text);
  }
}
static int loop_scope; /* nscopes outside the innermost loop */
static void gen_body(Node *n, bool own) { /* a loop body: what it makes ends with each round */
  int keep = loop_scope;
  loop_scope = nscopes;
  if (own) {
    int id = ++scope_ids;
    scopes[nscopes++] = (Scope){id, id};
    ADD(owns, nowns, false);
    own_line(id, fmt("rt_obj *own%d = rt_block();", id));
    line("char *mark%d = rt_top;", id);
  }
  gen_block(n);
  if (own) {
    if (!ends(n)) close_scopes(nscopes - 1);
    nscopes--;
  }
  loop_scope = keep;
}
static bool makes(Node *n) { /* could this code make text or objects? */
  if (!n) return false;
  if (n->k == N_INTERP || n->k == N_LIST || n->k == N_COMP || n->k == N_BUILD) return true;
  if (n->k == N_CALL && (n->inst ? heavy(n->inst->rt) : n->v == B_JOIN)) return true;
  for (int i = 0; i < n->n; i++) if (makes(n->kids[i])) return true;
  return makes(n->a) || makes(n->b) || makes(n->c);
}
/* Range checks leave inner loops: for j in a..b, every index of the form j, x + j, x - ... + j is checked once
   before the loop. If all of them stay in range the loop runs without checks, otherwise the checked loop runs. */
static bool sets(Node *n, const char *name) { /* could running n change the variable, or the length of any list? */
  if (!n) return false;
  if (n->k == N_SET && n->a->k == N_NAME && eq(n->a->s, name)) return true;
  if ((n->k == N_FOR || n->k == N_COMP) && eq(n->s, name)) return true;
  if (n->k == N_CALL && (n->inst || n->v == B_PUSH)) return true;
  for (int i = 0; i < n->n; i++) if (sets(n->kids[i], name)) return true;
  return sets(n->a, name) || sets(n->b, name) || sets(n->c, name);
}
static bool inner(Node *n) { /* no loops inside */
  if (!n) return true;
  if (n->k == N_FOR || n->k == N_WHILE || n->k == N_COMP) return false;
  for (int i = 0; i < n->n; i++) if (!inner(n->kids[i])) return false;
  return inner(n->a) && inner(n->b) && inner(n->c);
}
static bool fixed(Node *n, Node *body, const char *name) { /* a whole number that stays the same during the loop */
  if (n->k == N_INT) return true;
  if (n->k == N_NAME) return !n->value && real(n->t)->k == T_INT && !eq(n->s, name) && !sets(body, n->s);
  return n->k == N_BIN && strchr("+-*", n->s[0]) && real(n->t)->k == T_INT && fixed(n->a, body, name) && fixed(n->b, body, name);
}
static bool moves(Node *n, Node *body, const char *name) { /* name, or name plus or minus something fixed */
  if (n->k == N_NAME) return eq(n->s, name);
  if (n->k != N_BIN) return false;
  if (eq(n->s, "+")) return (moves(n->a, body, name) && fixed(n->b, body, name)) || (fixed(n->a, body, name) && moves(n->b, body, name));
  return eq(n->s, "-") && moves(n->a, body, name) && fixed(n->b, body, name);
}
static void find_indexes(Node *n, Node *loop, Node ***out, int *count) {
  if (!n) return;
  if (n->k == N_INDEX && n->a->k == N_NAME && !n->a->value && !sets(loop->b, n->a->s) && !eq(n->a->s, loop->s) && moves(n->b, loop->b, loop->s)) ADD(*out, *count, n);
  for (int i = 0; i < n->n; i++) find_indexes(n->kids[i], loop, out, count);
  find_indexes(n->a, loop, out, count);
  find_indexes(n->b, loop, out, count);
  find_indexes(n->c, loop, out, count);
}
static void gen_for(Node *n) {
  open_for(var(n->slot), n->a, element(n->a), n);
  gen_body(n->b, makes(n->b) && !n->escapes);
  level--;
  line("}");
}
static void gen_loop(Node *n) {
  Node **x = 0;
  int count = 0;
  if (n->a->k == N_RANGE && inner(n->b) && !sets(n->b, n->s)) find_indexes(n->b, n, &x, &count);
  if (!count) { gen_for(n); return; }
  char *va = temp(&t_int, gen(n->a->a)), *vb = temp(&t_int, gen(n->a->b));
  char *ok = temp(&t_bool, "1"), *name = var(n->slot);
  for (int i = 0; i < count; i++) {
    char *l = gen(x[i]->a);
    line("%s = %s;", name, va);
    char *lo = temp(&t_int, gen(x[i]->b));
    line("%s = (i64)((u64)%s - 1);", name, vb);
    char *hi = temp(&t_int, gen(x[i]->b));
    line("%s = %s && %s && %s >= 0 && %s >= %s && %s < (i64)%s->n;", ok, ok, l, lo, hi, lo, hi, l);
  }
  for (int pass = 0; pass < 2; pass++) {
    line(pass ? "} else {" : "if (%s && %s < %s) {", ok, va, vb);
    level++;
    for (int i = 0; i < count; i++) x[i]->safe = !pass;
    int id = temps++;
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
    level++;
    line("%s = at%d;", name, id);
    gen_body(n->b, makes(n->b) && !n->escapes);
    level--;
    line("}");
    level--;
  }
  line("}");
}
static void gen_statement(Node *n) {
  switch (n->k) {
  case N_BLOCK: gen_block(n); break;
  case N_EXPR: gen(n->a); break;
  case N_SET:
    if (n->a->k == N_NAME) { char *v = as(n->b, n->a->t); line("%s = %s;", var(n->a->slot), v); }
    else {
      char *v = as_new(n->b, n->a->t);
      if (n->b->k != N_NAME && n->b->k != N_INT && n->b->k != N_FLOAT) v = temp(n->a->t, v);
      Node *o = n->a;
      if (o->k == N_FIELD) { char *w = object(o->a); line("%s->f_%s = %s;", w, o->s, stored(v, o->t, w, clean(n->b))); }
      else {
        char *l = o->safe ? gen(o->a) : object(o->a), *i = gen(o->b);
        if (!o->safe) line("rt_at(%s, %s, %s);", l, i, where(o));
        line("((%s *)%s->p)[%s] = %s;", stype(o->t), l, i, stored(v, o->t, l, clean(n->b)));
      }
    }
    break;
  case N_IF:
    line("if (%s) {", gen(n->a));
    level++;
    gen_block(n->b);
    level--;
    if (n->c) { line("} else {"); level++; gen_statement(n->c); level--; }
    line("}");
    break;
  case N_MATCH: {
    char *v = temp(n->a->t, gen(n->a));
    int open = 0;
    for (int i = 0; i < n->n; i++) {
      Node *arm = n->kids[i];
      Buf c = {0};
      for (int j = 0; j < arm->n; j++) {
        char *p = gen(arm->kids[j]);
        put(&c, j ? " || " : "");
        put(&c, real(n->a->t)->k == T_TEXT ? fmt("rt_eq(%s, %s)", v, p) : fmt("%s == %s", v, p));
      }
      bool last = i == n->n - 1; /* check proved that nothing else is left */
      if (last) line("{"); else line("if (%s) {", c.p);
      level++;
      gen_block(arm->b);
      level--;
      if (last) line("}"); else { line("} else {"); level++; open++; }
    }
    while (open--) { level--; line("}"); }
    break;
  }
  case N_WHILE:
    line("for (;;) {");
    level++;
    if (!(n->a->k == N_BOOL && n->a->v)) line("if (!%s) break;", gen(n->a));
    gen_body(n->b, makes(n->b) && !n->escapes);
    level--;
    line("}");
    break;
  case N_FOR: gen_loop(n); break;
  case N_BREAK: close_scopes(loop_scope); line("break;"); break;
  case N_RETURN: {
    Type *t = real(I->rt);
    if (!n->a) { close_scopes(0); line("return;"); break; }
    char *v = temp(t, as_new(n->a, t));
    if (t->k == T_TEXT) {
      line("%s = rt_keep_copy(mark0, %s);", v, v);
      for (int i = nscopes - 1; i >= 0; i--) if (scopes[i].objects) own_line(scopes[i].objects, fmt("rt_block_end(own%d);", scopes[i].objects));
    } else if (is_ref(t) && sure(n->a)) close_scopes(0); /* just built: nothing here owns it */
    else if (is_ref(t)) {
      for (int i = 0; i < nscopes; i++) if (scopes[i].objects) own_line(scopes[i].objects, fmt("if (%s && ((rt_obj *)%s)->parent == NO(own%d)) rt_detach((rt_obj *)%s);", v, v, scopes[i].objects, v));
      line("u32 g%s = %s ? ((rt_obj *)%s)->gen : 0;", v, v, v);
      close_scopes(0);
      line("if (%s && ((rt_obj *)%s)->gen != g%s) rt_stop(%s, \"the result ended with the object it belongs to\");", v, v, v, where(n));
    } else close_scopes(0);
    line("return %s;", v);
    break;
  }
  default: fail(F, n->at, "not a statement");
  }
}
static void gen_block(Node *n) { for (int i = 0; i < n->n; i++) gen_statement(n->kids[i]); }

static void gen_struct(Def *d) {
  if (d->emitted) return;
  d->emitted = true;
  put(&protos, fmt("struct S_%s_%p {\n  rt_obj h;\n", d->name, (void *)d));
  for (int i = 0; i < d->nfields; i++) put(&protos, fmt("  %s f_%s;\n", stype(d->fields[i].t), d->fields[i].name));
  put(&protos, "};\n");
}
static void begin(void) {
  vars = 0;
  slots = 0;
  nvars = nslots = temps = loops = nscopes = scope_ids = outer_from = loop_scope = 0;
  outer_heavy = false;
  owns = 0;
  nowns = 0;
  ADD(owns, nowns, false);
  ADD(owns, nowns, false);
}
static void finish(const char *head, Buf *body) {
  put(&bodies, head);
  put(&bodies, " {\n");
  for (int i = 0; i < nslots; i++) if (!slots[i]->param) put(&bodies, fmt("  %s %s = {0};\n", ctype(slots[i]->type), var(slots[i])));
  if (owns[1]) put(&bodies, "  rt_obj *own1 = rt_block();\n");
  put(&bodies, "  char *mark0 = rt_top;\n  (void)mark0;\n");
  for (char *l = body->p, *e; l && *l; l = e) { /* drop the lines of blocks that own nothing */
    e = strchr(l, '\n');
    *e++ = 0;
    if (*l == 1) { int id = (int)strtol(l + 1, &l, 10); l++; if (!owns[id]) continue; }
    put(&bodies, l);
    put(&bodies, "\n");
  }
  put(&bodies, "}\n");
}
static void compile_function(Inst *in) {
  Def *d = in->d;
  Buf body = {0};
  begin();
  F = d->f;
  I = in;
  Buf head = {0};
  put(&head, fmt("static %s f%d_%s(", ctype(in->rt), in->id, d->name));
  for (int i = 0; i < d->nfields; i++) {
    Slot *s = slot_for(d->fields[i].name, in->pt[i]);
    s->param = true;
    add_var(d->fields[i].name, s);
    put(&head, fmt("%s%s %s", i ? ", " : "", ctype(in->pt[i]), var(s)));
  }
  put(&head, d->nfields ? ")" : "void)");
  O = &body;
  level = 1;
  scope_ids = 1;
  scopes[nscopes++] = (Scope){1, 0};
  for (int i = 0; i <= d->nfields; i++) {
    Node *w = i < d->nfields ? d->fields[i].where : d->where;
    if (!w) continue;
    int keep = nvars;
    if (i < d->nfields) add_var("it", vars[i].slot);
    check(w);
    only(w, &t_bool);
    nvars = keep;
    line("if (!%s) rt_stop(%s, \"a where of %s is false\");", gen(w), where(w), d->name);
  }
  check_block(d->body);
  bool done = ends(d->body);
  if (!done && real(in->rt)->k != T_NONE) fail(F, d->at, "%s must return %s on every path", d->name, tname(in->rt));
  gen_block(d->body);
  if (!done) { own_line(1, "rt_block_end(own1);"); line("rt_top = mark0;"); }
  put(&protos, head.p);
  put(&protos, ";\n");
  finish(head.p, &body);
}
static void compile_test(Def *d, Node *t, int id) {
  static Inst none;
  static Def test = {.name = "test"};
  none.d = &test;
  none.rt = &t_none;
  Buf body = {0};
  begin();
  F = d->f;
  I = &none;
  O = &body;
  level = 1;
  scope_ids = 1;
  scopes[nscopes++] = (Scope){1, 0};
  Node *last = t->a;
  if (t->b) {
    for (int i = 0; i < t->b->n - 1; i++) { check_statement(t->b->kids[i]); gen_statement(t->b->kids[i]); }
    last = t->b->kids[t->b->n - 1];
    if (last->k != N_EXPR) fail(F, last->at, "the last line of a test is a bool");
    last = last->a;
  }
  check(last);
  only(last, &t_bool);
  char *v = temp(&t_bool, gen(last));
  own_line(1, "rt_block_end(own1);");
  line("rt_top = mark0;");
  line("return %s;", v);
  char *head = fmt("static _Bool test%d(void)", id);
  put(&protos, fmt("%s;\n", head));
  finish(head, &body);
}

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
static char *tool_dir(void) { /* .toolchain/llvm beside or above fractal itself */
  char p[4096] = {0};
#if defined(_WIN32)
  GetModuleFileNameA(0, p, sizeof p - 1);
  for (char *c = p; *c; c++) if (*c == '\\') *c = '/';
#elif defined(__APPLE__)
  uint32_t n = sizeof p - 1;
  _NSGetExecutablePath(p, &n);
#else
  if (readlink("/proc/self/exe", p, sizeof p - 1) < 0) p[0] = 0;
#endif
  for (char *s; (s = strrchr(p, '/'));) {
    *s = 0;
    for (int i = 0; i < 2; i++) {
      char *c = fmt("%s/.toolchain/llvm/bin/clang%s", p, i ? "" : ".exe");
      FILE *f = fopen(c, "rb");
      if (f) { fclose(f); return fmt("%s/.toolchain/llvm/bin", p); }
    }
  }
  fputs("fractal: .toolchain/llvm was not found\n", stderr);
  exit(2);
}
static int run(const char *cmd) {
#if defined(_WIN32)
  return system(fmt("\"%s\"", cmd));
#else
  int r = system(cmd);
  return WIFEXITED(r) ? WEXITSTATUS(r) : 255;
#endif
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

int main(int argc, char **argv) {
  const char *what = argc > 1 ? argv[1] : "", *root = 0, *target = HOST "-" CPU;
  bool release = false, keep = false;
  for (int i = 2; i < argc; i++) {
    if (eq(argv[i], "--release")) release = true;
    else if (eq(argv[i], "--keep-c")) keep = true;
    else if (!strncmp(argv[i], "--target=", 9)) target = argv[i] + 9;
    else root = argv[i];
  }
  bool test = eq(what, "test"), go = eq(what, "run") || test, show = eq(what, "show"), pack = eq(what, "pack");
  if (!root || !(go || show || pack || eq(what, "build") || eq(what, "check"))) {
    fputs("fractal show <file or project folder>   prints the code for people to read\n"
          "fractal pack <file or project folder>   writes the files in the form they are stored in\n"
          "fractal check|build|run|test <project folder> [--release] [--target=windows-x64|windows-arm64|linux-x64|linux-arm64|mac-x64|mac-arm64] [--keep-c]\n", stderr);
    return 2;
  }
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
  if (!nfiles) { fprintf(stderr, "fractal: no .fractal files in %s\n", root); return 2; }
  qsort(files, (size_t)nfiles, sizeof *files, by_path);
  for (int i = 0; i < nfiles; i++) if (!setjmp(give_up)) parse_file(files[i]);
  if (nerrors) return 1;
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
  for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_STRUCT && !setjmp(give_up)) resolve_struct(defs[i]);
  if (nerrors) return 1;
  for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_STRUCT) gen_struct(defs[i]);

  Inst *entry = 0;
  for (int i = 0; i < ndefs; i++) {
    Def *d = defs[i];
    if (d->k != D_FUNCTION || !d->body || setjmp(give_up)) continue;
    F = d->f;
    Type **pt = need(sizeof *pt * (size_t)(d->nfields + 1));
    for (int j = 0; j < d->nfields; j++) pt[j] = type_of(d->f, d->fields[j].te);
    Inst *in = instance(d, pt, 0);
    if (eq(d->name, "main") && !*d->f->dir) {
      if (d->nfields || real(in->rt)->k != T_INT) fail(d->f, d->at, "write int main()");
      entry = in;
    }
  }
  volatile int made = 0;
  for (; made < ninsts; made++) if (!setjmp(give_up)) compile_function(insts[made]);
  int ntests = 0;
  Buf start = {0};
  if (test) {
    put(&start, "static i64 fractal_main(void) {\n  i64 bad = 0;\n");
    for (volatile int i = 0; i < ndefs; i++) for (volatile int j = 0; j < defs[i]->ntests; j++) {
      if (setjmp(give_up)) continue;
      compile_test(defs[i], defs[i]->tests[j], ntests);
      put(&start, fmt("  if (!test%d()) { bad++; rt_print((str){\"FAIL %s:%d\", %d}); }\n", ntests, defs[i]->f->path, line_of(defs[i]->f, defs[i]->tests[j]->at),
                      (int)strlen(fmt("FAIL %s:%d", defs[i]->f->path, line_of(defs[i]->f, defs[i]->tests[j]->at)))));
      ntests++;
    }
    for (; made < ninsts; made++) if (!setjmp(give_up)) compile_function(insts[made]); /* copies used only by tests */
    put(&start, "  return bad ? 1 : 0;\n}\n");
  } else if (entry) put(&start, fmt("static i64 fractal_main(void) { return f%d_main(); }\n", entry->id));
  else if (!nerrors) { fprintf(stderr, "fractal: no main.fractal in %s\n", root); return 1; }
  if (nerrors) return 1;
  if (eq(what, "check")) return 0;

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
  FILE *f = fopen(c, "wb");
  if (!f) { fprintf(stderr, "fractal: cannot write %s\n", c); return 2; }
  fputs(runtime_c, f);
  fputs(protos.p ? protos.p : "", f);
  fputs(bodies.p ? bodies.p : "", f);
  fputs(start.p, f);
  fclose(f);
  char *link;
  if (win) {
    char *def = fmt("%s/build/kernel32.def", full), *lib = fmt("%s/build/kernel32.lib", full);
    if ((f = fopen(def, "wb"))) {
      fputs("LIBRARY kernel32.dll\nEXPORTS\nGetStdHandle\nWriteFile\nWriteConsoleW\nGetConsoleMode\nMultiByteToWideChar\nVirtualAlloc\nExitProcess\n", f);
      fclose(f);
    }
    if (run(fmt("\"%s/llvm-dlltool\" -m %s -d \"%s\" -l \"%s\"", tools, arm ? "arm64" : "i386:x86-64", def, lib))) return 2;
    link = fmt("--target=%s-pc-windows-msvc -fuse-ld=lld -Wl,-entry:rt_start -Wl,-subsystem:console \"%s\"", arm ? "aarch64" : "x86_64", lib);
  } else if (mac) link = fmt("--target=%s-apple-macos13", arm ? "arm64" : "x86_64");
  else link = fmt("--target=%s-linux-gnu -fuse-ld=lld -static", arm ? "aarch64" : "x86_64");
  int r = run(fmt("\"%s/clang\" -std=gnu11 %s -w -ffreestanding %s -fstrict-aliasing -fno-math-errno -ffp-contract=off -fno-stack-protector -fno-ident \"%s\" -o \"%s\" %s", tools, release ? "-O2" : "-O0", mac ? "" : "-nostdlib", c, exe, link));
  if (win) { remove(fmt("%s/build/kernel32.def", full)); remove(fmt("%s/build/kernel32.lib", full)); }
  if (r) { fprintf(stderr, "fractal: clang could not build %s (this is a bug in fractal)\n", c); return 2; }
  if (!keep) remove(c);
  if (!go) return 0;
  r = run(fmt("\"%s\"", exe));
  if (test && !r) printf("%d tests passed\n", ntests);
  return r;
}
