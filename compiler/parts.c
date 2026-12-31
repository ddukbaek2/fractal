/* Debug builds: only what changed is compiled again. The C of the program is cut into parts, and the runtime is a part of its own. A part is the text of some
   functions with just the types, prototypes and constants they speak of. Its object file is named by a hash of that text, so what is there and has the right
   name is right. The numbers in the names (f12_hit, S5_Enemy) come from the order in which things are met: here they become names that only depend on what
   they stand for, or else one new function would change all parts.
   In <project>/build/<name>.parts/ there is only what the last build needed. The runtime is in cache/ beside fractal: all projects use the same

   A release build of a large program is cut too, so that several processors work on it. What calls each other stays together, and a part sees the small functions
   of the others and of the runtime (BORROWED), so they still go into the code that calls them */

/* ---------- names that stay ---------- */
static uint64_t hash_of(uint64_t h, const char *s, size_t n) { for (size_t i = 0; i < n; i++) h = (h ^ (unsigned char)s[i]) * 0x100000001B3ull; return h; }
#define HASH_BEGIN 0xCBF29CE484222325ull
static uint64_t hash_text(const char *s) { return hash_of(HASH_BEGIN, s, strlen(s)); }
typedef struct { char *from, *to; } Rename;
static Rename *new_names; /* a hash table */
static size_t nnew_names;
static Rename *rename_of(const char *s, size_t n) {
  size_t i = (size_t)(hash_of(HASH_BEGIN, s, n) >> 7) & (nnew_names - 1);
  while (new_names[i].from && (strncmp(new_names[i].from, s, n) || new_names[i].from[n])) i = (i + 1) & (nnew_names - 1);
  return &new_names[i];
}
static char **used_names; /* the same: names that are taken */
static char *stable(const char *key) { /* 9 letters for the key. two things with the same key: the second gets others */
  for (int again = 0;; again++) {
    uint64_t h = hash_of(hash_text(key), (char *)&again, sizeof again);
    char *s = need(10);
    uint64_t x = h ^ h >> 32;
    for (int i = 0; i < 9; i++, x /= 26) s[i] = (char)('a' + x % 26);
    size_t i = (size_t)h & (nnew_names - 1);
    while (used_names[i] && !eq(used_names[i], s)) i = (i + 1) & (nnew_names - 1);
    if (!used_names[i]) return used_names[i] = s;
  }
}
static void renamed(char *from, char *to) { Rename *r = rename_of(from, strlen(from)); r->from = from; r->to = to; }
static char *type_key(Type *t) {
  if (!t) return "";
  t = real(t);
  Buf b = {0};
  put(&b, fmt("%d,%d,%d<%s%s", t->k, t->w, t->lib, t->k == T_STRUCT || t->k == T_ENUM || (t->k == T_FN && t->def) ? def_key(t->def) : "", t->k == T_OPEN ? "" : type_key(t->of)));
  if (t->key) put(&b, fmt(";%s", type_key(t->key)));
  for (int i = 0; i < t->nin; i++) put(&b, fmt("|%s", type_key(t->in[i])));
  put(&b, ">");
  return b.p;
}
static void find_names(Program *p) {
  int all = ndefs * 3 + ninsts * 9 + nmade * 2 + nmaps + nconstants * 2 + nthunks + nfamily + p->tests + p->ncases;
  for (nnew_names = 64; nnew_names < (size_t)all * 2; nnew_names *= 2);
  new_names = need(sizeof *new_names * nnew_names);
  used_names = need(sizeof *used_names * nnew_names);
  for (int i = 0; i < ndefs; i++) {
    Def *d = defs[i];
    char *s = stable(fmt("def %s", def_key(d)));
    renamed(fmt("S%d_%s", d->id, d->name), fmt("S_%s_%s", d->name, s));
    renamed(fmt("N%d_%s", d->id, d->name), fmt("N_%s_%s", d->name, s));
    renamed(fmt("c%d_%s", d->id, d->name), fmt("c_%s_%s", d->name, s));
  }
  for (int i = 0; i < ninsts; i++) {
    Inst *in = insts[i];
    Buf key = {0};
    put(&key, fmt("function %s %d %d", def_key(in->d), in->chooses, null_inside(in->rt)));
    for (int j = 0; j < in->d->nfields; j++) put(&key, type_key(in->pt[j]));
    char *s = stable(key.p);
    renamed(fmt("f%d_%s", in->id, in->d->name), fmt("f_%s_%s", in->d->name, s));
    renamed(fmt("spawn%d", in->id), fmt("spawn_%s", s));
    renamed(fmt("task%d", in->id), fmt("task_%s", s));
    renamed(fmt("T%d", in->id), fmt("T_%s", s));
    renamed(fmt("coroutine%d", in->id), fmt("coroutine_%s", s));
    renamed(fmt("corun%d", in->id), fmt("corun_%s", s));
    renamed(fmt("corise%d", in->id), fmt("corise_%s", s));
    renamed(fmt("CT%d", in->id), fmt("CT_%s", s));
  }
  for (int i = 0; i < nmade; i++) {
    char *s = stable(fmt("helper %d %s", made[i].k, type_key(made[i].t)));
    renamed(fmt("%s_%d", helpers_are[made[i].k], i), fmt("%s_%s", helpers_are[made[i].k], s));
  }
  for (int i = 0; i < nmaps; i++) renamed(fmt("M%d", i), fmt("M_%s", stable(fmt("map %s", type_key(maps[i])))));
  for (int i = 0; i < nthunks; i++) renamed(fmt("fn%d", i), fmt("fn_%s", stable(fmt("pointer %d %s %s", thunks[i].c, type_key(thunks[i].from), type_key(thunks[i].to)))));
  for (int i = 0; i < nconstants; i++) {
    char *s = stable(fmt("constant %s", constants[i]));
    renamed(fmt("k%d", i), fmt("k_%s", s));
    renamed(fmt("k%d_", i), fmt("kk_%s", s));
  }
  for (int i = 0; i < p->tests; i++) renamed(fmt("test%d", i), fmt("test_%s", stable(fmt("test %s", test_keys[i]))));
  for (int i = 0; i < p->ncases; i++) renamed(fmt("C%d", i), fmt("C_%s", stable(fmt("case %s %d", def_key(empty_of[i]), empty_tags[i]))));
  bool *taken = need(1 << 20);
  taken[0xFFFFF] = true; /* HANDLE in the runtime */
  for (int i = 0; i < nfamily; i++) {
    unsigned n = (unsigned)hash_text(type_key(family[i])) & 0xFFFFF;
    while (n < 2 || taken[n]) n = (n + 1) & 0xFFFFF;
    taken[n] = true;
    renamed(fmt("W%d", i + 1), fmt("%u", n));
  }
  renamed("W0", "0");
}

/* ---------- cutting C into cuts ---------- */
typedef enum { P_OTHER, P_TYPE, P_PROTO, P_FUNCTION, P_VARIABLE } PKind; /* other: directives, and what cannot be named */
typedef struct { PKind k; const char *p; size_t n; char *name; char *text; int *needs, nneeds; int proto, mark; bool inside; } Cut; /* inside: only one part speaks of it */
static bool in_word(char c) { return isalnum((unsigned char)c) || c == '_'; }
static const char *over(const char *p) { /* a text, a character or a comment: what stands behind it */
  if (*p == '/' && p[1] == '*') { p = strstr(p + 2, "*/"); return p ? p + 2 : p; }
  if (*p == '/' && p[1] == '/') return p + strcspn(p, "\n");
  char q = *p++;
  while (*p && *p != q) p += *p == '\\' && p[1] ? 2 : 1;
  return *p ? p + 1 : p;
}
static const char *over_line(const char *p) { /* a directive with all its lines */
  for (;; p++) {
    p += strcspn(p, "\n/");
    if (*p == '/') { if (p[1] == '*') p = over(p) - 1; continue; }
    if (!*p) return p;
    if (p[-1] != '\\') return p + 1;
  }
}
static const char *next_cut(const char *p, Cut *out) { /* one thing at the outermost level */
  p += strspn(p, " \n");
  *out = (Cut){.p = p, .proto = -1};
  if (!*p) return 0;
  if (*p == '#') { const char *e = over_line(p); out->n = (size_t)(e - p); return e; }
  if (*p == '/') { const char *e = over(p); out->n = (size_t)(e - p); return e; }
  const char *from = p, *name = 0, *end_of_name = 0, *word = 0, *word_end = 0;
  bool given = false, named = false, body = false;
  int depth = 0;
  for (;;) {
    char c = *p;
    if (!c) return 0;
    if (c == '"' || c == '\'' || (c == '/' && (p[1] == '*' || p[1] == '/'))) { p = over(p); continue; }
    if (in_word(c)) {
      const char *w = p;
      while (in_word(*p)) p++;
      if (!depth && !named) { word = w; word_end = p; }
      continue;
    }
    if (c == '#' && p[-1] == '\n') { p = over_line(p); continue; }
    if (c == '=' && !depth) { given = true; if (!named) { named = true; name = word; end_of_name = word_end; if (out->k == P_OTHER) out->k = P_VARIABLE; } }
    if (c == '(' && !depth && !named && !(word_end - word == 13 && !strncmp(word, "__attribute__", 13)) && !(word_end - word == 10 && !strncmp(word, "__declspec", 10))) { named = true; name = word; end_of_name = word_end; out->k = P_PROTO; }
    if (c == '[' && !depth && !named) { named = true; name = word; end_of_name = word_end; out->k = P_VARIABLE; }
    if (c == '{' && !depth && !given && !named) { named = true; name = word; end_of_name = word_end; out->k = P_TYPE; }
    if (c == '{' && !depth && out->k == P_PROTO) body = true;
    if (strchr("([{", c)) depth++;
    if (strchr(")]}", c)) depth--;
    p++;
    if (body && c == '}' && (depth == 0 || p[-2] == '\n')) { out->k = P_FUNCTION; break; } /* the end of a function stands at the beginning of its line, whatever #if left open */
    if (c == ')' && !depth && *p == '\n' && name == from) { out->k = P_OTHER; break; } /* a macro that makes a function */
    if (c == ';' && !depth) { if (!named) { name = word; end_of_name = word_end; out->k = P_VARIABLE; } break; }
  }
  out->n = (size_t)(p - from);
  out->name = slice(name ? name : "", 0, (int)(end_of_name - name));
  return p;
}
static bool starts_with(const char *p, const char *with) { return !strncmp(p, with, strlen(with)); }
static char *without_values(const char *p, size_t n) { /* static int a = 1, b[] = {1}; gives extern int a, b[]; */
  Buf b = {0};
  put(&b, "extern ");
  if (starts_with(p, "static ")) { p += 7; n -= 7; }
  int depth = 0;
  bool value_ = false;
  for (const char *e = p + n; p < e;) {
    const char *from = p;
    char c = *p;
    if (c == '"' || c == '\'' || (c == '/' && (p[1] == '*' || p[1] == '/'))) p = over(p); else p++;
    if (!depth && c == '=') value_ = true;
    if (strchr("([{", c)) depth++;
    if (strchr(")]}", c)) depth--;
    if (!depth && (c == ',' || c == ';')) value_ = false;
    if (!value_) put(&b, slice(from, 0, (int)(p - from)));
  }
  return b.p;
}

/* ---------- the runtime ---------- */
#define BORROWED "extern inline __attribute__((gnu_inline)) "
static char **unseen; /* variables of the runtime that only the runtime itself can see */
static int nunseen;
static void not_seen(const char *s) { /* static struct { ... } rt_clock;  void *rt_args; */
  int deep = 0;
  for (const char *p = s; *p && !(deep == 0 && (*p == '=' || *p == ';')); p++) {
    if (*p == '{') deep++; else if (*p == '}') deep--;
    if (deep || strncmp(p, "rt_", 3) || (p > s && (isalnum((unsigned char)p[-1]) || p[-1] == '_'))) continue;
    int n = 0;
    while (isalnum((unsigned char)p[n]) || p[n] == '_') n++;
    ADD(unseen, nunseen, slice(p, 0, n));
    p += n - 1;
  }
}
static bool can_lend(const char *text, bool runtime) { /* the runtime: a variable in a function is there once */
  return strlen(text) < 1600 && !strstr(text, "noinline") && !strstr(text, "noreturn") && !strstr(text, "cold") && !strstr(text, "asm") && !strstr(text, "...") && !(runtime && (strstr(text, "static ") || strstr(text, "#") || strstr(text, "uc_") || strstr(text, "rt_region")));
}
static bool sees_all(const char *text) { for (int i = 0; i < nunseen; i++) if (strstr(text, unseen[i])) return false; return true; }
static void cut_runtime(const char *whole, Buf *head, Buf *body, bool lend) { /* head: what the parts of the program see. body: C that makes all of it */
  Cut one;
  for (const char *p = whole; (p = next_cut(p, &one));) {
    char *s = slice(one.p, 0, (int)one.n), *open_ = strpbrk(s, "{;"), *hidden = strstr(s, "static ");
    if (hidden && open_ && hidden > open_) hidden = 0;
    bool inline_ = strstr(slice(s, 0, open_ ? (int)(open_ - s) : 0), "static inline"), assembler = starts_with(s, "__asm__") || starts_with(s, "asm");
    if (one.k == P_TYPE && !starts_with(s, "struct") && !starts_with(s, "typedef") && !starts_with(s, "enum") && !starts_with(s, "union")) { put(body, s); not_seen(s); } /* a variable with a type of its own */
    else if (one.k == P_TYPE || one.k == P_OTHER || one.k == P_PROTO || inline_ || starts_with(s, "typedef") || starts_with(s, "extern")) {
      if (hidden && !inline_ && one.k == P_PROTO) memset(hidden, ' ', 6);
      if (!assembler) put(head, s);
      put(body, s);
    } else {
      if (hidden) memset(hidden, ' ', 6);
      put(body, s);
      if (one.k == P_FUNCTION && lend && hidden && can_lend(s, true) && sees_all(s)) { put(head, BORROWED); put(head, s); }
      else if (one.k == P_FUNCTION) { put(head, slice(s, 0, (int)(open_ - s))); put(head, ";"); }
      else if (lend && hidden && strstr(s, "char *rt_region[2];")) put(head, "extern char *const rt_region[2];"); /* where the memory begins is set before anything of the program runs. when clang knows that it stays so, loops do not read it again */
      else if (hidden) put(head, without_values(s, one.n));
      else not_seen(s);
    }
    put(head, "\n");
    put(body, "\n");
  }
}

/* ---------- processes ---------- */
#if defined(_WIN32)
typedef HANDLE Process;
static Process start_process(const char *cmd) {
  STARTUPINFOA start = {.cb = sizeof start};
  PROCESS_INFORMATION made = {0};
  char *line = fmt("%s", cmd);
  if (!CreateProcessA(0, line, 0, 0, TRUE, 0, 0, 0, &start, &made)) return 0;
  CloseHandle(made.hThread);
  return made.hProcess;
}
static int end_process(Process p) { DWORD code = 255; if (!p) return 255; WaitForSingleObject(p, INFINITE); GetExitCodeProcess(p, &code); CloseHandle(p); return (int)code; }
static int processors(void) { SYSTEM_INFO s; GetSystemInfo(&s); return (int)s.dwNumberOfProcessors; }
static long this_process(void) { return (long)GetCurrentProcessId(); }
#else
typedef pid_t Process;
static Process start_process(const char *cmd) {
  fflush(0);
  pid_t p = fork();
  if (!p) { execl("/bin/sh", "sh", "-c", fmt("exec %s", cmd), (char *)0); _exit(127); }
  return p < 0 ? 0 : p;
}
static int end_process(Process p) { int r = 0; if (!p) return 255; while (waitpid(p, &r, 0) < 0) if (errno != EINTR) return 255; return WIFEXITED(r) ? WEXITSTATUS(r) : 255; }
static int processors(void) { return (int)sysconf(_SC_NPROCESSORS_ONLN); }
static long this_process(void) { return (long)getpid(); }
#endif
static bool run_all(char **cmd, int n) { /* some beside each other: half of the processors, at most 4 */
  int many = processors() / 2;
  many = many < 1 ? 1 : many > 4 ? 4 : many;
  Process p[4];
  bool good = true;
  for (int i = 0; i < n + many; i++) {
    if (i >= many && i - many < n) good &= !end_process(p[i % many]);
    if (i < n) p[i % many] = start_process(cmd[i]);
  }
  return good;
}

/* ---------- files ---------- */
#if defined(_WIN32)
#define CACHE "fractal"
#else
#define CACHE ".fractal"
#endif
static bool there_is(const char *path) { FILE *f = fopen(path, "rb"); if (f) fclose(f); return f != 0; }
static bool write_file(const char *path, const char *text) { FILE *f = fopen(path, "wb"); return f && (fputs(text, f), !fclose(f)); }
static void make_folder(const char *path) {
#if defined(_WIN32)
  _mkdir(path);
#else
  mkdir(path, 0777);
#endif
}
static bool move_file(const char *from, const char *to) { /* another build may have made the same */
#if defined(_WIN32)
  return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) || (remove(from), there_is(to));
#else
  return !rename(from, to);
#endif
}
static char *stamp_of(const char *path) { /* its size and when it was written */
#if defined(_WIN32)
  WIN32_FILE_ATTRIBUTE_DATA d;
  return GetFileAttributesExA(path, GetFileExInfoStandard, &d) ? fmt("%lu %lu %lu", d.nFileSizeLow, d.ftLastWriteTime.dwHighDateTime, d.ftLastWriteTime.dwLowDateTime) : "";
#else
  struct stat s;
  return stat(path, &s) ? "" : fmt("%lld %lld", (long long)s.st_size, (long long)s.st_mtime);
#endif
}
static void each_file(const char *folder, void (*f)(const char *folder, const char *name)) {
#if defined(_WIN32)
  WIN32_FIND_DATAA e;
  HANDLE h = FindFirstFileA(fmt("%s/*", folder), &e);
  if (h == INVALID_HANDLE_VALUE) return;
  do if (e.cFileName[0] != '.') f(folder, e.cFileName); while (FindNextFileA(h, &e));
  FindClose(h);
#else
  DIR *h = opendir(folder);
  if (!h) return;
  for (struct dirent *e; (e = readdir(h));) if (e->d_name[0] != '.') f(folder, e->d_name);
  closedir(h);
#endif
}
static char **keep_files; /* what the build that just ended used */
static int nkeep_files;
static void drop_file(const char *folder, const char *name) { for (int i = 0; i < nkeep_files; i++) if (eq(keep_files[i], name)) return; remove(fmt("%s/%s", folder, name)); }
static struct { char *name, *stamp; } *old_files;
static int nold_files;
static char *age_of(const char *path) { /* texts that can be compared */
#if defined(_WIN32)
  WIN32_FILE_ATTRIBUTE_DATA d;
  return GetFileAttributesExA(path, GetFileExInfoStandard, &d) ? fmt("%08lx%08lx", d.ftLastWriteTime.dwHighDateTime, d.ftLastWriteTime.dwLowDateTime) : "";
#else
  struct stat s;
  return stat(path, &s) ? "" : fmt("%016llx", (unsigned long long)s.st_mtime);
#endif
}
static void note_file(const char *folder, const char *name) { if (starts_with(name, "kernel32")) return; char *path = fmt("%s/%s", folder, name); old_files = realloc(old_files, sizeof *old_files * (size_t)(nold_files + 1)); old_files[nold_files].name = path; old_files[nold_files++].stamp = age_of(path); }
static size_t stem_of(const char *path) { const char *p = path; for (const char *q = path; *q; q++) if (*q == '/' || *q == '\\') p = q + 1; return (size_t)(p - path) + strcspn(p, ".-"); }
static bool made_together(int i, int j) { size_t n = stem_of(old_files[i].name); return n == stem_of(old_files[j].name) && !strncmp(old_files[i].name, old_files[j].name, n); }
static void keep_newest(const char *folder, int most) { /* what was made together goes together: 12ab.h, 12ab.o and 12ab.pch. one without the others is of no use */
  nold_files = 0;
  each_file(folder, note_file);
  for (;;) {
    int groups = 0, oldest = -1;
    char *age = 0;
    for (int i = 0; i < nold_files; i++) if (old_files[i].stamp) {
      char *newest = old_files[i].stamp;
      bool first = true;
      for (int j = 0; j < nold_files; j++) if (old_files[j].stamp && made_together(i, j)) { if (j < i) first = false; if (strcmp(old_files[j].stamp, newest) > 0) newest = old_files[j].stamp; }
      groups += first;
      if (first && (!age || strcmp(newest, age) < 0)) { oldest = i; age = newest; }
    }
    if (groups <= most) return;
    for (int j = nold_files - 1; j >= 0; j--) if (j != oldest && old_files[j].stamp && made_together(oldest, j)) { remove(old_files[j].name); old_files[j].stamp = 0; }
    remove(old_files[oldest].name);
    old_files[oldest].stamp = 0;
  }
}
static char *cache_folder(void) { /* beside fractal, or where the system wants such things when that place cannot be written */
  static char *found;
  if (found) return found;
  char p[4096] = {0};
  own_path(p, sizeof p);
  char *cut = strrchr(p, '/');
  if (cut) *cut = 0;
  const char *home_ = getenv(
#if defined(_WIN32)
    "LOCALAPPDATA"
#else
    "HOME"
#endif
  );
  char *all[] = {fmt("%s/cache", p), home_ ? fmt("%s/" CACHE, home_) : 0};
  for (int i = 0; i < 2 && all[i]; i++) {
    make_folder(all[i]);
    char *probe = fmt("%s/try%ld", all[i], this_process());
    if (!write_file(probe, "")) continue;
    remove(probe);
    return found = all[i];
  }
  return found = "";
}

static bool still_linked(const char *folder, const char *exe, uint64_t what) { /* the program that is there was made of just this */
  char *path = fmt("%s/linked", folder), *stamp = stamp_of(exe);
  return *stamp && there_is(path) && eq(read_file(path), fmt("%016llx %s", (unsigned long long)what, stamp));
}
static void now_linked(const char *folder, const char *exe, uint64_t what) { write_file(fmt("%s/linked", folder), fmt("%016llx %s", (unsigned long long)what, stamp_of(exe))); }

/* ---------- a build of parts ---------- */
typedef struct { char *clang, *options, *runtime, *folder, *exe, *link, *level; bool release; } Job; /* link: the command, up to the object files. level: how much clang does for speed */
static int cut_of(char **names, int *at, size_t size, const char *s, size_t n) {
  size_t i = (size_t)(hash_of(HASH_BEGIN, s, n) >> 7) & (size - 1);
  while (names[i] && (strncmp(names[i], s, n) || names[i][n])) i = (i + 1) & (size - 1);
  return names[i] ? at[i] : -1 - (int)i;
}
static char *with_names(const char *p, size_t n, Buf *b) { /* the text with the names that stay */
  for (const char *e = p + n, *q = p; p < e;) {
    if (*p == '"' || *p == '\'') p = over(p);
    else if (in_word(*p)) {
      const char *w = p;
      while (in_word(*p)) p++;
      Rename *r = strchr("SNcfsTthrRMkCWjplod", *w) || islower((unsigned char)*w) ? rename_of(w, (size_t)(p - w)) : 0;
      if (r && !r->from) { /* sort3_after */
        const char *cut = w + 1;
        while (cut < p && !(*cut == '_' && isdigit((unsigned char)cut[-1]))) cut++;
        if (cut < p) { r = rename_of(w, (size_t)(cut - w)); if (r->from) p = cut; }
      }
      if (r && r->from) { put(b, slice(q, 0, (int)(w - q))); put(b, r->to); q = p; }
      if (p < e) continue;
    } else p++;
    if (p >= e) put(b, slice(q, 0, (int)(e - q)));
  }
  return b->p;
}
static Cut *cuts;
static int ncuts;
static char **cut_names;
static int *cut_places;
static size_t cut_room;
static void find_needs(Cut *x) { /* what it speaks of */
  for (const char *p = x->text; *p;) {
    if (*p == '"' || *p == '\'') { p = over(p); continue; }
    if (!in_word(*p)) { p++; continue; }
    const char *w = p;
    while (in_word(*p)) p++;
    int i = cut_of(cut_names, cut_places, cut_room, w, (size_t)(p - w));
    if (i < 0 || cuts[i].mark == -1 || &cuts[i] == x) continue;
    cuts[i].mark = -1;
    ADD(x->needs, x->nneeds, i);
  }
  for (int i = 0; i < x->nneeds; i++) cuts[x->needs[i]].mark = 0;
}
static void needed(int i, int part) { /* the declaration of it */
  if (cuts[i].k == P_FUNCTION) i = cuts[i].proto;
  if (cuts[i].mark == part) return;
  cuts[i].mark = part;
  for (int j = 0; j < cuts[i].nneeds; j++) if (cuts[cuts[i].needs[j]].k == P_TYPE) needed(cuts[i].needs[j], part);
}
static const char *for_all(const char *s) { /* seen by all parts */
  if (starts_with(s, "__attribute__((noinline)) ")) s += 26;
  return s + (starts_with(s, "static inline ") ? 14 : starts_with(s, "static ") ? 7 : 0);
}
static void cut_program(const char *code) {
  Cut one;
  cuts = 0;
  ncuts = 0;
  for (const char *p = code; (p = next_cut(p, &one));) {
    Buf text = {0};
    one.text = with_names(one.p, one.n, &text);
    ADD(cuts, ncuts, one);
  }
  int n = ncuts;
  for (int i = 0; i < n; i++) if (cuts[i].k == P_FUNCTION) { /* each gets a prototype */
    Cut proto = {.k = P_PROTO, .proto = -1};
    proto.text = fmt("%s;", slice(cuts[i].text, 0, (int)strcspn(cuts[i].text, "{")));
    cuts[i].proto = ncuts;
    ADD(cuts, ncuts, proto);
  }
  for (cut_room = 64; cut_room < (size_t)ncuts * 2; cut_room *= 2);
  cut_names = need(sizeof *cut_names * cut_room);
  cut_places = need(sizeof *cut_places * cut_room);
  for (int i = 0; i < n; i++) if (cuts[i].k == P_FUNCTION || cuts[i].k == P_TYPE || cuts[i].k == P_VARIABLE) {
    Buf name = {0};
    cuts[i].name = with_names(cuts[i].name, strlen(cuts[i].name), &name);
    int at = cut_of(cut_names, cut_places, cut_room, cuts[i].name, strlen(cuts[i].name));
    if (at < 0) { cut_names[-1 - at] = cuts[i].name; cut_places[-1 - at] = i; }
  }
  for (int i = 0; i < ncuts; i++) if (cuts[i].k != P_OTHER) find_needs(&cuts[i]);
}
static int *near_order, nnear; /* functions, what one calls behind it */
static void near_to(int i) {
  if (cuts[i].k != P_FUNCTION || cuts[i].mark == -2) return;
  cuts[i].mark = -2;
  ADD(near_order, nnear, i);
  for (int j = 0; j < cuts[i].nneeds; j++) near_to(cuts[i].needs[j]);
}
static size_t times(const char *s, const char *what) { size_t n = 0; for (; (s = strstr(s, what)); s++) n++; return n; }
static size_t work_of(const char *text) { return strlen(text) + 4000 * (times(text, "for (") + times(text, "rt_store_text(")); } /* measured: what clang does with a function takes as long as these say */
static int *shares(int parts) { /* which part gets it. the parts take about the same time */
  int *of = need(sizeof *of * (size_t)ncuts);
  size_t size = 0;
  nnear = 0;
  for (int i = 0; i < ncuts; i++) if (cuts[i].k == P_FUNCTION) size += work_of(cuts[i].text);
  for (int i = ncuts - 1; i >= 0; i--) near_to(i); /* main comes late, and what calls others comes behind it */
  size_t done = 0;
  for (int i = 0; i < nnear; i++) { size_t n = work_of(cuts[near_order[i]].text); of[near_order[i]] = (int)((done + n / 2) * (size_t)parts / (size + 1)); done += n; }
  for (int i = 0; i < ncuts; i++) cuts[i].mark = 0;
  return of;
}
static char *lent_to(const char *in) { /* small functions of other parts that this one gets a copy of. 1: one that it calls, 2: one that such a copy calls */
  char *lent = need((size_t)ncuts);
  for (int deep = 0; deep < 2; deep++) for (int i = 0; i < ncuts; i++) if (deep ? lent[i] == 1 : in[i]) for (int j = 0; j < cuts[i].nneeds; j++) {
    int k = cuts[i].needs[j];
    if (!in[k] && !lent[k] && cuts[k].k == P_FUNCTION && can_lend(cuts[k].text, false)) lent[k] = (char)(deep + 1);
  }
  return lent;
}
static char *own_of(int part, int parts, const int *share) { /* what stands in this part */
  char *in = need((size_t)ncuts);
  for (int i = 0; i < ncuts; i++) in[i] = (cuts[i].k == P_FUNCTION || cuts[i].k == P_VARIABLE) && (share && cuts[i].k == P_FUNCTION ? share[i] : (int)(hash_text(cuts[i].name) % (uint64_t)parts)) == part;
  return in;
}
static char *seen_outside(int parts, const int *share) { /* functions that another part speaks of too. the others stay static: then clang knows every call, and puts one that is called once where it is called */
  char *seen = need((size_t)ncuts);
  for (int part = 0; part < parts; part++) {
    char *in = own_of(part, parts, share), *lent = lent_to(in);
    for (int i = 0; i < ncuts; i++) if (in[i] || lent[i]) for (int j = 0; j < cuts[i].nneeds; j++) if (!in[cuts[i].needs[j]]) seen[cuts[i].needs[j]] = true;
  }
  return seen;
}
static bool build_parts(Job *job, Program *p, const char *defines) {
  char *folder = job->folder, *cache = cache_folder();
  if (!*cache) return false;
  make_folder(folder);
  /* the runtime */
  char *given = fmt("%s#define CASES rt_cases\nextern const int rt_cases, rt_tags[];\n", defines);
  uint64_t h = hash_of(hash_text(given), job->options, strlen(job->options));
  h = hash_of(h, job->level, strlen(job->level));
  h = hash_of(h, job->runtime, strlen(job->runtime));
  char me[4096] = {0};
  own_path(me, sizeof me);
  char *same = fmt("%s %s %s", job->clang, stamp_of(job->clang), stamp_of(me));
  h = hash_of(h, same, strlen(same));
  char *mine = fmt("%s/%016llx", cache, (unsigned long long)h), *rt = fmt("%s.o", mine), *seen_ = fmt("%s.pch", mine);
  char *hc = fmt("%s.h", mine);
  if (!there_is(rt) || !there_is(seen_) || !there_is(hc)) {
    Buf head = {0}, body = {0};
    put(&head, given);
    put(&body, given);
    cut_runtime(job->runtime, &head, &body, job->release);
    char *part = fmt("%s-%ld", mine, this_process()), *bc = fmt("%s.c", part);
    if ((!there_is(hc) && !write_file(hc, head.p)) || !write_file(bc, body.p)) return false;
    char *cmd[2] = {fmt("\"%s\" %s %s -c \"%s\" -o \"%s.o\"", job->clang, job->options, job->release ? job->level : "-O2", bc, part), fmt("\"%s\" %s %s -x c-header \"%s\" -o \"%s.pch\"", job->clang, job->options, job->level, hc, part)};
    bool good = run_all(cmd, 2);
    if (!getenv("FRACTAL_PARTS")) remove(bc);
    if (!good || !move_file(fmt("%s.o", part), rt) || !move_file(fmt("%s.pch", part), seen_)) return false;
    keep_newest(cache, 16);
  }
  /* the program */
  find_names(p);
  cut_program(p->code);
  size_t size = 0;
  for (int i = 0; i < ncuts; i++) if (cuts[i].k == P_FUNCTION) size += strlen(cuts[i].text);
  int parts = 1, ncmd = 0, npart = 0;
  if (job->release) parts = 4; else while (parts < 64 && size / (size_t)parts > 48000) parts *= 2;
  int *share = job->release ? shares(parts) : 0;
  char **cmd = need(sizeof *cmd * (size_t)parts), **from = need(sizeof *from * (size_t)parts), **to = need(sizeof *to * (size_t)parts);
  nkeep_files = 0;
  Buf objects = {0};
  uint64_t all = hash_of(h, job->link, strlen(job->link));
  char *seen = share ? seen_outside(parts, share) : 0;
  if (seen) for (int i = 0; i < ncuts; i++) if (cuts[i].k == P_FUNCTION && !seen[i] && !strstr(job->runtime, cuts[i].name)) cuts[i].inside = cuts[cuts[i].proto].inside = true;
  for (int part = 0; part < parts; part++) {
    Buf t = {0};
    char *in = own_of(part, parts, share);
    for (int i = 0; i < ncuts; i++) {
      Cut *x = &cuts[i];
      if (!in[i]) continue;
      if (x->k == P_FUNCTION) needed(i, part + 1);
      for (int j = 0; j < x->nneeds; j++) needed(x->needs[j], part + 1);
    }
    char *lent = share ? lent_to(in) : 0;
    for (int k = 0; lent && k < ncuts; k++) if (lent[k]) {
      needed(k, part + 1);
      for (int l = 0; l < cuts[k].nneeds; l++) needed(cuts[k].needs[l], part + 1);
    }
    for (int i = 0; i < ncuts; i++) if (cuts[i].mark == part + 1 && cuts[i].k == P_TYPE) put(&t, fmt("struct %s;\n", cuts[i].name));
    for (int i = 0; i < ncuts; i++) if (cuts[i].mark == part + 1 && cuts[i].k == P_TYPE) { put(&t, cuts[i].text); put(&t, "\n"); }
    for (int i = 0; i < ncuts; i++) if (cuts[i].mark == part + 1) {
      if (cuts[i].k == P_PROTO) { put(&t, cuts[i].inside ? cuts[i].text : for_all(cuts[i].text)); put(&t, "\n"); }
      else if (cuts[i].k == P_VARIABLE) { put(&t, without_values(cuts[i].text, strlen(cuts[i].text))); put(&t, "\n"); }
    }
    Buf cases = {0};
    if (p->ncases) for (int i = 0; i < p->ncases; i++) put(&cases, fmt("%s int %s%s;\n", part ? "extern const" : "const", rename_of(fmt("C%d", i), strlen(fmt("C%d", i)))->to, part ? "" : fmt(" = %d", i)));
    if (!part) {
      put(&cases, fmt("const int rt_cases = %d, rt_tags[] = {", p->ncases));
      for (int i = 0; i < p->ncases; i++) put(&cases, fmt("%d,", p->cases[i]));
      put(&cases, "0};\n");
    }
    if (!part) put(&t, cases.p);
    Buf code = {0};
    for (int i = 0; lent && i < ncuts; i++) if (lent[i]) { put(&code, BORROWED); put(&code, for_all(cuts[i].text)); put(&code, "\n"); }
    for (int i = 0; i < ncuts; i++) if (in[i]) { put(&code, cuts[i].inside ? cuts[i].text : for_all(cuts[i].text)); put(&code, "\n"); }
    if (part) for (char *l = cases.p, *e; l && *l; l = e + 1) { /* only those that it uses */
      e = strchr(l, '\n');
      char *name = slice(l, 17, (int)(e - l) - 1);
      if (code.p && strstr(code.p, name)) put(&t, slice(l, 0, (int)(e - l) + 1));
    }
    if (!code.p && part) continue;
    if (code.p) put(&t, code.p);
    char *name = fmt("%016llx.o", (unsigned long long)hash_of(h, t.p, t.n)), *path = fmt("%s/%s", folder, name);
    ADD(keep_files, nkeep_files, name);
    put(&objects, fmt(" \"%s\"", path));
    all = hash_of(all, name, strlen(name));
    npart++;
    if (there_is(path)) continue;
    char *c = fmt("%s/%.16s-%ld.c", folder, name, this_process());
    if (!write_file(c, t.p)) return false;
    from[ncmd] = c;
    to[ncmd] = path;
    cmd[ncmd++] = fmt("\"%s\" %s %s -include-pch \"%s\" -c \"%s\" -o \"%s.o\"", job->clang, job->options, job->level, seen_, c, c);
  }
  bool good = run_all(cmd, ncmd);
  for (int i = 0; i < ncmd; i++) {
    if (good || !getenv("FRACTAL_PARTS")) remove(from[i]);
    good &= move_file(fmt("%s.o", from[i]), to[i]);
  }
  if (getenv("FRACTAL_WHY")) fprintf(stderr, "%d of %d parts compiled\n", ncmd, npart);
  if (!good) { remove(rt); remove(seen_); return false; }
  if (!still_linked(folder, job->exe, all)) {
    if (end_process(start_process(fmt("%s \"%s\"%s", job->link, rt, objects.p)))) { remove(rt); return false; }
    now_linked(folder, job->exe, all);
  }
  ADD(keep_files, nkeep_files, "linked");
  each_file(folder, drop_file);
  return true;
}
