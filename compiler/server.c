/* fractal serve: an MCP server on stdin and stdout, so that an AI coding tool can use the language. included by fractal.c

   What costs money is every word that the AI reads and writes, and each time it has to ask once more. So there are three tools with short
   descriptions, an answer has only what is needed next, and write does everything that comes after a change: check, tests, run.

   The server itself knows only the protocol. For each question it starts fractal again with --asked and passes on what that prints, so
   a mistake in there or a program that hangs cannot hurt it. A compiler that keeps the project in memory can take the place of ask()
   later: nothing else has to change. */

/* ---------- the pieces of a file ---------- */
/* The words alone say where a definition begins and ends. So this works on code with mistakes too: it is written into its file, and the check says what is wrong. */
typedef struct { int from, to; char k; } Word; /* k: a = a name, 0 = a number, " = text, ' = a character, or the sign itself */
typedef struct { char *s; Word *w; int n; int id; } Words; /* id: the same one, the same text. what is asked again and again is kept by it */
typedef struct { char k; int a, b, open, path, name, second; } Piece;
/* a..b: its words. open: its { or -1. path..name: the words of its name.
   k: s struct, e enum, f function, c constant, v field, t test, - to be taken away, = gets another name, { something in it is replaced by what is in the second { }, / a folder, ? unknown */

static bool name_sign(char c) { return isalnum((unsigned char)c) || c == '_'; }
static Words words_of(char *s) { /* never fails. a comment becomes spaces: there are none in Fractal, and nothing is lost without it */
  static int texts;
  Words all = {.s = s, .id = ++texts};
  for (int i = 0; s[i];) {
    Word w = {i, i + 1, s[i]};
    if (strchr(" \n\t\r", s[i])) { i++; continue; }
    if (s[i] == '#' || (s[i] == '/' && s[i + 1] == '/')) { while (s[i] && s[i] != '\n') s[i++] = ' '; continue; }
    if (s[i] == '/' && s[i + 1] == '*') {
      char *end = strstr(s + i + 2, "*/");
      for (int to = end ? (int)(end - s) + 2 : (int)strlen(s); i < to; i++) if (s[i] != '\n') s[i] = ' ';
      continue;
    }
    if (name_sign(s[i])) { w.k = isdigit((unsigned char)s[i]) ? '0' : 'a'; while (name_sign(s[w.to])) w.to++; }
    else if (s[i] == '"' || (s[i] == '$' && s[i + 1] == '"')) { w.k = '"'; w.to = text_end(s, i); }
    else if (s[i] == '\'') {
      int k = i + 1;
      if (s[k] == '\\' && s[k + 1] == 'u') while (s[k] && s[k] != '}' && s[k] != '\n') k++;
      else if (s[k] == '\\') k++;
      if (s[k]) for (k++; (s[k] & 0xC0) == 0x80; k++) {}
      if (s[k] != '\'') { for (k = i + 1; s[k] && s[k] != '\n' && s[k] != '\''; k++) if (s[k] == '\\' && s[k + 1]) k++; } /* 'abc', as in other languages */
      if (s[k] == '\'') w.to = k + 1;
    }
    ADD(all.w, all.n, w);
    i = w.to;
  }
  return all;
}
static void put_n(Buf *b, const char *s, size_t n);
static char *braces_twice(const char *t) { /* what stands in "...", for $"...": { is {{, but not the one of \u{1F600} */
  Buf b = {0};
  put(&b, "");
  for (int i = 0; t[i]; i++) {
    if (t[i] == '\\' && t[i + 1] == 'u' && t[i + 2] == '{') { int e = i; while (t[e] && t[e] != '}') e++; if (t[e]) e++; put_n(&b, t + i, (size_t)(e - i)); i = e - 1; continue; }
    if (t[i] == '\\' && t[i + 1]) { put_n(&b, t + i++, 2); continue; }
    put_n(&b, t + i, 1);
    if (t[i] == '{' || t[i] == '}') put_n(&b, t + i, 1);
  }
  return b.p;
}
static Words words_within(char *s, int a, int b) { /* only those from a to b, with their places in s: a program has thousands of { } in its texts, and s is all of it */
  char *part_ = slice(s, a, b);
  Words w = words_of(part_);
  for (int i = 0; i < w.n; i++) { w.w[i].from += a; w.w[i].to += a; }
  free(part_);
  w.s = s;
  return w;
}
static bool sign(Words *w, int i, char c) { return i >= 0 && i < w->n && w->w[i].k == c; }
static bool of_it(Words *w, int i) { return sign(w, i - 1, '.') && !(sign(w, i - 2, '.') && !sign(w, i - 3, '.')); } /* the b of a.b, and not that of a..b */
static bool same_word(Words *w, int i, const char *s) { return i >= 0 && i < w->n && w->s[w->w[i].from] == *s && strlen(s) == (size_t)(w->w[i].to - w->w[i].from) && !memcmp(w->s + w->w[i].from, s, strlen(s)); }
typedef struct Seen_ Seen_;
struct Seen_ { Seen_ *next; unsigned hash; int n; char s[]; };
static Seen_ **seen_words; /* every word once: a program is read hundreds of times while it is put right, and each time asks for all of them */
static int nseen, sseen;
static char *word_at(Words *w, int i) { /* nobody writes into it */
  if (i < 0 || i >= w->n) return fmt("%s", "");
  const char *from = w->s + w->w[i].from;
  int n = w->w[i].to - w->w[i].from;
  if (n > 200) return slice(w->s, w->w[i].from, w->w[i].to);
  unsigned h = 2166136261u;
  for (int k = 0; k < n; k++) h = (h ^ (unsigned char)from[k]) * 16777619u;
  if (nseen >= sseen) {
    int size = sseen ? sseen * 2 : 1024;
    Seen_ **all = need(sizeof *all * (size_t)size);
    for (int k = 0; k < sseen; k++) for (Seen_ *x = seen_words[k], *next; x; x = next) { next = x->next; x->next = all[x->hash & (unsigned)(size - 1)]; all[x->hash & (unsigned)(size - 1)] = x; }
    free(seen_words);
    seen_words = all;
    sseen = size;
  }
  Seen_ **at = &seen_words[h & (unsigned)(sseen - 1)];
  for (Seen_ *x = *at; x; x = x->next) if (x->hash == h && x->n == n && !memcmp(x->s, from, (size_t)n)) return x->s;
  Seen_ *x = need(sizeof *x + (size_t)n + 1);
  *x = (Seen_){*at, h, n};
  memcpy(x->s, from, (size_t)n);
  *at = x;
  nseen++;
  return x->s;
}
static void words_whole(void) { /* FRACTAL_WORDS=1: did somebody write into one? */
  for (int k = 0; k < sseen; k++) for (Seen_ *x = seen_words[k]; x; x = x->next) { unsigned h = 2166136261u; for (int q = 0; q < x->n; q++) h = (h ^ (unsigned char)x->s[q]) * 16777619u; if (h != x->hash || x->s[x->n]) fprintf(stderr, "SPOILED WORD %s\n", x->s); }
}
static int closing(Words *w, int i, int end) { /* the ) ] or } that belongs to the one at i, or end */
  int depth = 0;
  for (; i < end; i++) switch (w->w[i].k) {
    case '(': case '[': case '{': depth++; break;
    case ')': case ']': case '}': if (!--depth) return i;
  }
  return end;
}
static int find_sign(Words *w, int i, int end, char c) { /* the next c that is not in ( ) [ ] { } */
  for (; i < end && !sign(w, i, c); i++) if (strchr("([{", w->w[i].k)) i = closing(w, i, end);
  return i < end ? i : end;
}
static int path_end(Words *w, int i) { while (sign(w, i + 1, '.') && sign(w, i + 2, 'a')) i += 2; return i; }
static bool pair(Words *w, int i, const char *two);
static bool declared(Words *w, int a, int b, const char *name);
static char *free_name(Words *w, const char *want);
static char *guess(Words *w, int a, int b);
static char *guess_text(Words *w, int i, const char *expr);
static char *close_up(const char *s);
static bool bare_place(Words *w, int s);
static bool shuts_type(Words *w, int i);
static char *zip_places(Words *w);
static char *joined_text(char *text);
static char *faced_records(Words *w);
static char *no_ask(char *T);
static char *asked_there(Words *w, int o, int k);
static bool has_key(Words *w, const char *g);
static int opens_at(Words *w, int i);
static int whole_type(Words *w, int i, int end);
static int class_named(Words *w, const char *T);
static int base_of(Words *w, int k);
static char *general_ways(Words *w);
static bool none_said_(Words *w, int i);
static bool of_the_program(Words *w, int i);
static char *called_anew(Words *w, const char *name, const char *other);
static char *made_fields(Words *w);
static char *numbers_first(Words *w);
static char *sums_first(Words *w);
static char *kept_by_all(Words *w);
static char *taking_out(Words *w);
static char *array_ways(Words *w);
static char *angles_in_texts(Words *w);
static char *library_ways(Words *w);
static char *operator_gives(Words *w, char *T, int at);
static int path_start(Words *w, int k);
static char *no_bangs(Words *w);
static char *exception_words(Words *w);
static char *text_ways(Words *w);
static char *things_in(Words *w, int a, int b);
static char *outs_in_lambdas(Words *w);
static char *objects_as_keys(Words *w);
static char *grown_records(Words *w);
static char *same_objects(Words *w);
static void note_values(Words *w);
static char *escaped_texts(Words *w);
static char *null_keys(Words *w);
static char *like_a_class(Words *w);
static char *by_a_function(Words *w);
static char *asked_behind(Words *w);
static char *places_first(Words *w);
static char *switch_parts(Words *w);
static int header_start(Words *w, int name);
static char *plain_forms(Words *w);
static char *of_name(Words *w, int i);
static char *comparers(Words *w);
static char *struct_zeros(Words *w);
static char *struct_copies(Words *w);
static char *flat_copies(Words *w);
static char *builders_added(Words *w);
static char *static_props(Words *w);
static char *statics_joined(Words *w);
static char *own_and_library(Words *w);
static char *out_behind(Words *w);
static char *maps_named(Words *w);
static int made_start(Words *w, int p);
static char *asked_and_named(Words *w);
static char *one_more_item(Words *w);
static char *float_steps(Words *w);
static char *true_doubles(Words *w);
static int comma_between(Words *w, int k, int c);
static char *default_of(Words *w, char *T);
static bool always_leaves(Words *w, int a, int b);
static char *named_anew(const char *code, const char *old, const char *new_);
static char *asked_by_others(char *text, const char *K, const char *X);
static char *class_around(Words *w, int i);
static char *gap(Words *w, int i);
static bool is_field(Words *w, Piece *p, const char *name);
static Piece piece_at(Words *w, int a, int end, bool top) { /* top: not inside of a struct or enum */
  Piece p = {.k = '?', .a = a, .b = end, .open = -1, .path = -1, .name = -1, .second = -1};
#define UP_TO(I) ((I) < end ? (I) + 1 : end)
  int i = a + same_word(w, a, "public");
  while (sign(w, i, 'a') && sign(w, i + 1, 'a') && (same_word(w, i, "static") || same_word(w, i, "private") || same_word(w, i, "internal") || same_word(w, i, "abstract") || same_word(w, i, "sealed") || same_word(w, i, "partial") || same_word(w, i, "export"))) i++;
  if (same_word(w, i, "struct") || same_word(w, i, "enum") || ((same_word(w, i, "class") || same_word(w, i, "interface")) && sign(w, i + 1, 'a') && (sign(w, i + 2, '{') || sign(w, i + 2, ':') || same_word(w, i + 2, "extends") || same_word(w, i + 2, "implements")))) {
    p.k = !same_word(w, i, "struct") && !same_word(w, i, "enum") ? 's' : w->s[w->w[i].from];
    p.path = i + 1;
    p.name = path_end(w, i + 1);
    p.open = find_sign(w, i, end, '{');
    if (p.open < end) p.b = UP_TO(closing(w, p.open, end));
    else p.k = '?';
    return p;
  }
  if (top && same_word(w, a, "test")) { p.k = 't'; p.b = UP_TO(sign(w, a + 1, '{') ? closing(w, a + 1, end) : find_sign(w, a, end, ';')); return p; }
  if (sign(w, a, '-')) { p.k = '-'; p.path = a + 1; p.name = path_end(w, a + 1); p.b = sign(w, p.name + 1, ';') ? p.name + 2 : p.name + 1 < end ? p.name + 1 : end; return p; }
  if (top) {
    int j = a, q = path_end(w, a);
    while (sign(w, j, 'a') && sign(w, j + 1, '/')) j += 2;
    if (j == a && sign(w, a, '/')) j++;
    p.k = '/';
    if (sign(w, j, 'a') && sign(w, j + 1, '.') && same_word(w, j + 2, "fractal")) { p.b = j + 3; p.name = j; return p; } /* shop/total.fractal: the name says the rest */
    if (j > a) { p.b = j; p.name = j; return p; }
    p.k = '?';
    p.path = a;
    p.name = q;
    if (sign(w, a, 'a') && sign(w, q + 1, '=') && sign(w, q + 2, 'a') && !sign(w, path_end(w, q + 2) + 1, '(')) { p.k = '='; p.second = q + 2; i = path_end(w, q + 2); p.b = sign(w, i + 1, ';') ? i + 2 : i + 1; return p; }
    if (sign(w, a, 'a') && sign(w, q + 1, '{')) {
      p.open = q + 1;
      i = closing(w, q + 1, end);
      p.b = UP_TO(i);
      if (sign(w, i + 1, '=') && sign(w, i + 2, '{')) { p.k = '{'; p.second = i + 2; i = closing(w, i + 2, end); p.b = UP_TO(i); if (sign(w, p.b, ';')) p.b++; }
      return p;
    }
  }
  for (; i < end; i++) {
    if (sign(w, i, '(') || sign(w, i, '[')) { i = closing(w, i, end); continue; }
    if (strchr("{=;}", w->w[i].k) || (same_word(w, i, "where") && sign(w, i - 1, ')'))) break;
  }
  if (i >= end || i == a) return p;
  int e = i - 1;
  if (sign(w, e, ')')) {
    p.k = 'f';
    for (int depth = 0; e > a; e--) { if (strchr(")]", w->w[e].k)) depth++; if (strchr("([", w->w[e].k) && !--depth) break; }
    e--;
    if (sign(w, e, '>')) { int k = e; while (k > a && !sign(w, k, '<')) k--; if (k > a && sign(w, k - 1, 'a')) e = k - 1; } /* T largest<T>(...) */
    while (i < end && !sign(w, i, '{') && !sign(w, i, ';') && !(pair(w, i, "=>") && !sign(w, i + 2, '{'))) i++;
    if (pair(w, i, "=>")) i = find_sign(w, i, end, ';'); /* string size(int n)=>n switch{...}; */
    if (sign(w, i, '{')) { p.open = i; i = closing(w, i, end); }
  } else if (sign(w, i, '=')) { p.k = 'c'; i = find_sign(w, i, end, ';'); }
  else if (sign(w, i, ';')) p.k = 'v';
  else if (sign(w, i, '{')) i = closing(w, i, end);
  p.b = UP_TO(i);
  p.name = p.path = e;
  while (p.path - 2 > a && sign(w, p.path - 1, '.') && sign(w, p.path - 2, 'a')) p.path -= 2;
  if (e <= a || !sign(w, e, 'a')) p.k = '?';
  return p;
}
static int first_inside(Words *w, Piece *p) { /* what belongs to a struct begins behind its {, to an enum behind its cases */
  if (p->k != 'e') return p->open + 1;
  int i = find_sign(w, p->open + 1, p->b - 1, ';');
  return i < p->b - 1 ? i + 1 : i;
}
static bool is_holder(Piece *p) { return p->k == 's' || p->k == 'e'; }
static bool inside_named(Words *w, Piece *holder, const char *name, Piece *hit) {
  for (int i = first_inside(w, holder); i < holder->b - 1; i = hit->b) {
    *hit = piece_at(w, i, holder->b - 1, false);
    if (hit->k != '?' && same_word(w, hit->name, name)) return true;
  }
  return false;
}
static void put_words(Buf *b, Words *w, int a, int end) { /* packed: a space only between two words */
  for (int i = a; i < end; i++) {
    bool wordy = strchr("a0\"'", w->w[i].k) != 0;
    if (i > a && ((wordy && strchr("a0\"'", w->w[i - 1].k)) || (sign(w, i, '-') && sign(w, i - 1, '-')))) put(b, " ");
    put(b, word_at(w, i));
  }
}
static void signature(Buf *b, Words *w, Piece *p) { /* without bodies */
  if (is_holder(p)) {
    int i = first_inside(w, p);
    put_words(b, w, p->a, i);
    for (Piece in; i < p->b - 1; i = in.b) { in = piece_at(w, i, p->b - 1, false); signature(b, w, &in); }
    put(b, "}");
  } else if (p->k == 'f' && p->open >= 0) { put_words(b, w, p->a, p->open); put(b, ";"); }
  else if (p->k == 'c' && w->w[p->b - 1].to - w->w[p->name].to > 80) { put_words(b, w, p->a, p->name + 1); put(b, "=...;"); }
  else put_words(b, w, p->a, p->b);
}

/* ---------- names of the project ---------- */
static char *dotted(File *f) { char *s = *f->dir ? fmt("%s.%s", f->dir, f->base) : fmt("%s", f->base); for (char *c = s; *c; c++) if (*c == '/') *c = '.'; return s; }
static bool same_name(File *f) { for (int i = 0; i < nfiles; i++) if (files[i] != f && !files[i]->lib && eq(files[i]->base, f->base)) return true; return false; }
static char *short_name(File *f) { return same_name(f) ? dotted(f) : f->base; } /* as code calls it */
static char *begins_with(char *path, const char *name) { size_t k = strlen(name); return !strncmp(path, name, k) && (!path[k] || path[k] == '.') ? path + k + (path[k] != 0) : 0; }
static char *its_folder; /* a file is taken apart: each name stands for the one in its own folder */
/* The file of shop.Order.total, and in rest what comes behind it: total. folder: where a name alone is looked for first. 0: there is none, why says more when there are several. */
static char *begins_in(char *path, File *f, char *name) { /* like begins_with, but only a struct or an enum has something inside: diff.compact is not in the function cmd.diff */
  char *left = begins_with(path, name);
  if (!left || !*left) return left;
  Words w = words_of(f->text);
  Piece top = piece_at(&w, 0, w.n, true);
  return is_holder(&top) ? left : 0;
}
static File *locate(char *path, const char *folder, char **rest, char **why) {
  File *hit = 0;
  size_t longest = 0;
  if (its_folder) {
    for (int i = 0; i < nfiles; i++) {
      char *left = !files[i]->lib && eq(files[i]->dir, its_folder) ? begins_in(path, files[i], files[i]->base) : 0;
      if (left) { *rest = left; return files[i]; }
    }
    return 0;
  }
  for (int i = 0; i < nfiles; i++) {
    if (files[i]->lib) continue;
    char *full = dotted(files[i]), *left = begins_in(path, files[i], full);
    if (left && strlen(full) > longest) { hit = files[i]; longest = strlen(full); *rest = left; }
    if (folder && *folder && eq(files[i]->dir, folder) && (left = begins_in(path, files[i], files[i]->base))) { *rest = left; return files[i]; }
  }
  if (hit || (folder && !strchr(path, '.'))) return hit;
  int n = 0;
  Buf all = {0};
  for (int i = 0; i < nfiles; i++) {
    char *left = files[i]->lib ? 0 : begins_in(path, files[i], files[i]->base);
    if (!left) continue;
    put(&all, fmt("%s%s", n++ ? " or " : "", dotted(files[i])));
    hit = files[i];
    *rest = left;
  }
  if (n > 1) { *why = fmt("%s is defined in %d places: write %s", hit->base, n, all.p); return 0; }
  return hit;
}
static bool find_piece(Words *w, Piece *top, char *rest, Piece *hit) { /* rest: State.label, or nothing: the whole definition */
  *hit = *top;
  while (*rest) {
    Piece holder = *hit;
    size_t k = strcspn(rest, ".");
    if (!is_holder(&holder) || !inside_named(w, &holder, slice(rest, 0, (int)k), hit) || hit->k == '-') return false;
    rest += k + (rest[k] == '.');
  }
  return true;
}
static int by_folder(const void *a, const void *b) {
  File *x = *(File *const *)a, *y = *(File *const *)b;
  int d = strcmp(x->dir, y->dir);
  return d ? d : strcmp(x->base, y->base);
}
static bool in_folder(File *f, const char *folder) { size_t k = strlen(folder); return !f->lib && (!k || (!strncmp(f->dir, folder, k) && (!f->dir[k] || f->dir[k] == '/'))); }

/* ---------- read ---------- */
#define SIGNATURES 12000 /* bytes. more than that costs more than asking again: then only the names */
#define LONGEST 45000    /* bytes of one answer: AI tools take no more */
static void heading(Buf *b, File *f, const char **folder) { if (!eq(f->dir, *folder)) put(b, fmt("%s/\n", f->dir)); *folder = f->dir; }
static void signature_of(Buf *b, File *f) {
  Words w = words_of(f->text);
  Piece p = piece_at(&w, 0, w.n, true);
  if (p.k == '?') put(b, f->base); /* it has a mistake */
  else signature(b, &w, &p);
  put(b, "\n");
}
static void outline(Buf *out, const char *folder) {
  Buf b = {0};
  const char *now = "";
  for (int i = 0; i < nfiles && b.n < SIGNATURES; i++) if (in_folder(files[i], folder)) { heading(&b, files[i], &now); signature_of(&b, files[i]); }
  if (b.n >= SIGNATURES) {
    b = (Buf){0};
    put(&b, "only names, there are too many: read a folder or some names");
    now = 0;
    for (int i = 0; i < nfiles; i++) if (in_folder(files[i], folder)) {
      if (!eq(now, files[i]->dir)) put(&b, *files[i]->dir ? fmt("\n%s/", files[i]->dir) : "\n");
      put(&b, fmt("%s%s", b.p[b.n - 1] == '\n' ? "" : " ", files[i]->base));
      now = files[i]->dir;
    }
    put(&b, "\n");
  }
  if (b.p) put(out, b.p);
}
typedef struct { File *f; int from, to; bool whole; } Range;
static Range *shown;
static int nshown;
static void show_piece(Buf *b, File *f, Words *w, Piece *p, char *rest, const char **folder) { /* a whole file as it is, a part of it with its full name */
  if (b->n > LONGEST) { put(b, fmt("too long, ask for it alone: %s%s%s\n", short_name(f), *rest ? "." : "", rest)); return; }
  Range r = {f, w->w[p->a].from, w->w[p->b - 1].to, !*rest};
  if (r.whole) { r.from = 0; r.to = (int)strlen(f->text); }
  for (int i = 0; i < nshown; i++) if (shown[i].f == f && shown[i].from <= r.from && shown[i].to >= r.to) return;
  ADD(shown, nshown, r);
  heading(b, f, folder);
  if (r.whole) { put(b, f->text); if (b->p[b->n - 1] != '\n') put(b, "\n"); return; }
  if (p->k == 't') { put(b, slice(f->text, r.from, r.to)); put(b, "\n"); return; }
  put_words(b, w, p->a, p->path);
  put(b, fmt(" %s.%s", f->base, rest));
  put(b, slice(f->text, w->w[p->name].to, r.to));
  put(b, "\n");
}
static bool show_named(Buf *b, char *path, const char **folder) { /* a definition, or something in it: also what came along from its original */
  char *rest = "", *why = 0;
  File *f = locate(path, 0, &rest, &why);
  for (int depth = 0; f && depth < 50; depth++) {
    Words w = words_of(f->text);
    Piece top = piece_at(&w, 0, w.n, true), p;
    if (find_piece(&w, &top, rest, &p)) { show_piece(b, f, &w, &p, rest, folder); return true; }
    File *next = 0;
    if (is_holder(&top)) for (int i = top.name + 1; i < top.open && !next; i++) if (sign(&w, i, 'a') && !same_word(&w, i, "from")) {
      Buf from = {0};
      int e = path_end(&w, i);
      char *none;
      put_words(&from, &w, i, e + 1);
      File *o = locate(from.p, 0, &none, &why);
      if (o) { Words ow = words_of(o->text); Piece ot = piece_at(&ow, 0, ow.n, true); if (find_piece(&ow, &ot, rest, &p) || ot.open > ot.name + 1) next = o; }
      i = e;
    }
    f = next;
  }
  if (why) { put(b, fmt("%s\n", why)); return false; }
  Buf alike = {0};
  char *last = last_part(path);
  int n = 0;
  for (int i = 0; i < nfiles && n < 5; i++) if (!files[i]->lib) { /* does one contain the other? */
    char *x = fmt("%s", files[i]->base), *y = fmt("%s", last);
    for (char *c = x; *c; c++) *c = (char)tolower((unsigned char)*c);
    for (char *c = y; *c; c++) *c = (char)tolower((unsigned char)*c);
    if (strlen(x) > 2 && strlen(y) > 2 && (strstr(x, y) || strstr(y, x))) put(&alike, fmt("%s%s", n++ ? " " : ". there is ", short_name(files[i])));
  }
  put(b, fmt("%s is not defined%s\n", path, alike.p ? alike.p : ""));
  return false;
}
static bool settle_types(void) { /* the names, fields and cases of all types */
  for (volatile int i = 0; i < ndefs; i++) if (!setjmp(give_up)) find_origins(defs[i]);
  if (nerrors) return false;
  for (volatile int i = 0; i < ndefs; i++) if (is_type(defs[i]) && !setjmp(give_up)) resolve_type(defs[i]);
  if (nerrors) return false;
  for (volatile int i = 0; i < ndefs; i++) if (is_type(defs[i]) && !setjmp(give_up)) field_types(defs[i]);
  return !nerrors;
}
static int find_mentions(void) { /* fills mentions. 1: the project has mistakes, so some may be missing. 0: nothing is known */
  listening = true;
  if (nerrors || !settle_types()) return 0;
  write_program(true);
  return nerrors ? 1 : 2;
}
static bool points_into(Mention *m, Range *r) { return m->to == r->f && m->to_at >= r->from && m->to_at < r->to; }
static char *place_name(File *f, int at, Words *w, Piece *p, char **rest) { /* the definition that at stands in, or the function of a struct: Cart.add */
  *w = words_of(f->text);
  Piece top = *p = piece_at(w, 0, w->n, true);
  *rest = "";
  if (top.k == '?') return short_name(f);
  if (w->w[top.b - 1].to <= at) {
    for (int i = top.b; i < w->n; i = p->b) { *p = piece_at(w, i, w->n, true); if (w->w[p->b - 1].to > at) break; }
    *rest = "test";
    return short_name(f);
  }
  if (is_holder(&top)) for (int i = first_inside(w, &top); i < top.b - 1;) {
    Piece in = piece_at(w, i, top.b - 1, false);
    if (w->w[in.a].from <= at && w->w[in.b - 1].to > at && in.k != '?') { *p = in; *rest = word_at(w, in.name); return fmt("%s.%s", short_name(f), *rest); }
    i = in.b;
  }
  return short_name(f);
}
static bool had(char ***all, int *n, char *s) { for (int i = 0; i < *n; i++) if (eq((*all)[i], s)) return true; ADD(*all, *n, s); return false; }
static int answer_read(char *names, bool users) {
  bool any = false;
  for (int i = 0; i < nfiles; i++) any |= !files[i]->lib;
  if (!any) { fputs("nothing is defined yet", stdout); return 0; }
  in_order(files, (size_t)nfiles, sizeof *files, by_folder);
  Buf b = {0};
  put(&b, "");
  const char *folder = "";
  int asked = 0, found = 0;
  for (char *name = strtok(names, " ,;\n\t\r"); name || !asked; name = strtok(0, " ,;\n\t\r")) {
    asked++;
    if (!name || eq(name, ".") || eq(name, "/") || eq(name, "*")) { outline(&b, ""); found++; break; }
    char *path = fmt("%s", name);
    size_t k = strlen(path);
    if (k > 8 && eq(path + k - 8, ".fractal")) path[k -= 8] = 0;
    if (path[k - 1] == '/') path[--k] = 0;
    for (char *c = path; *c; c++) if (*c == '.' || *c == '\\') *c = '/';
    bool is_folder = false;
    for (int i = 0; i < nfiles; i++) is_folder |= *path && in_folder(files[i], path);
    for (char *c = path; *c && !is_folder; c++) if (*c == '/') *c = '.';
    if (is_folder) { outline(&b, path); folder = path; found++; } else found += show_named(&b, path, &folder);
  }
  fputs(b.p, stdout);
  fflush(stdout); /* whatever comes next, this is there */
  int wanted = nshown;
  if (!wanted) return !found;
  int known_ = find_mentions();
  bool complete = known_ == 2;
  if (!known_) { printf("what uses this is not known, there are mistakes:\n%s", all_errors()); return 0; }
  b = (Buf){0};
  Words w;
  Piece p;
  char *rest, **seen = 0;
  int nseen = 0;
  if (users) {
    folder = "?";
    for (int i = 0; i < nmentions; i++) for (int j = 0; j < wanted; j++) {
      Mention *m = &mentions[i];
      if (!points_into(m, &shown[j]) || (m->f == shown[j].f && m->at >= shown[j].from && m->at < shown[j].to)) continue;
      char *name = place_name(m->f, m->at, &w, &p, &rest);
      if (had(&seen, &nseen, fmt("%s %d", name, w.w[p.a].from))) continue;
      show_piece(&b, m->f, &w, &p, rest, &folder);
    }
    printf("%s%s%s", nseen ? "used by:\n" : "not used\n", nseen ? b.p : "", complete ? "" : "there are mistakes in the project: this may not be all\n");
    return 0;
  }
  for (int j = 0; j < wanted; j++) {
    int n = 0;
    nseen = 0;
    seen = 0;
    b = (Buf){0};
    for (int i = 0; i < nmentions; i++) {
      Mention *m = &mentions[i];
      if (!points_into(m, &shown[j]) || (m->f == shown[j].f && m->at >= shown[j].from && m->at < shown[j].to)) continue;
      char *name = place_name(m->f, m->at, &w, &p, &rest);
      if (!had(&seen, &nseen, name) && n++ < 20) put(&b, fmt(" %s", name));
    }
    char *name = place_name(shown[j].f, shown[j].whole ? 0 : shown[j].from, &w, &p, &rest);
    if (shown[j].whole) name = short_name(shown[j].f);
    if (n > 20) put(&b, fmt(" and %d more", n - 20));
    if (n) printf("%s is used by%s\n", name, b.p);
    else if (!eq(name, "main")) printf("%s is not used%s\n", name, complete ? "" : " (or in something with a mistake)");
  }
  b = (Buf){0};
  folder = "?";
  for (int i = 0; i < nfiles; i++) {
    bool whole = false, used_ = false;
    for (int j = 0; j < wanted; j++) {
      whole |= shown[j].f == files[i] && shown[j].whole;
      used_ |= shown[j].f == files[i];
      for (int k = 0; k < nmentions && !used_; k++) used_ = mentions[k].to == files[i] && mentions[k].f == shown[j].f && mentions[k].at >= shown[j].from && mentions[k].at < shown[j].to;
    }
    if (used_ && !whole) { heading(&b, files[i], &folder); signature_of(&b, files[i]); }
  }
  if (b.n) printf("uses:\n%s", b.p);
  return 0;
}

/* ---------- what is refused stays as it was written ---------- */
/* Files are put into the one form, and definitions into files of their own, before it is known whether the program is right. When it is not, every file gets back what stood in it,
   and a mistake is told at its place in the text that its writer knows. */
typedef struct { char *path, *of; bool was; Buf text; } Before; /* of: the file in which its definition was written, 0: this one. was: false for a new file */
static Before *befores;
static Buf notes; /* what was done to the files. it is said when they stay so */
static const char *the_root = ".";
static char *written_in; /* the file that is taken apart now */
static void put_n(Buf *b, const char *s, size_t n);
static bool read_whole(const char *path, Buf *b) {
  FILE *f = fopen(path, "rb");
  if (!f) return false;
  char t[4096];
  put(b, "");
  for (size_t n; (n = fread(t, 1, sizeof t, f)) > 0;) put_n(b, t, n);
  fclose(f);
  return true;
}
static void keep_before(const char *root, const char *path, const char *of) { /* before the file changes */
  if (of && eq(of, path)) of = 0;
  for (int i = 0; i < nbefores; i++) if (eq(befores[i].path, path)) { if (of) befores[i].of = fmt("%s", of); return; }
  Before b = {.path = fmt("%s", path), .of = of ? fmt("%s", of) : 0};
  b.was = read_whole(fmt("%s/%s", root, path), &b.text);
  ADD(befores, nbefores, b);
}
static void put_all_back(void) {
  for (int i = 0; i < nbefores; i++) if (!befores[i].was) remove(fmt("%s/%s", the_root, befores[i].path)); /* first: calc.fractal and Calc.fractal can be one file */
  for (int i = 0; i < nbefores; i++) if (befores[i].was) {
    FILE *f = fopen(fmt("%s/%s", the_root, befores[i].path), "wb");
    if (f) { fwrite(befores[i].text.p, 1, befores[i].text.n, f); fclose(f); }
  }
  nbefores = 0;
}
static void accepted(void) { if (notes.p) fputs(notes.p, stderr); notes = (Buf){0}; nbefores = 0; }
static void put_env(const char *name, const char *value) { /* "": none */
#if defined(_WIN32)
  _putenv(fmt("%s=%s", name, value));
#else
  if (*value) setenv(name, value, 1); else unsetenv(name);
#endif
}
static void hand_on(void) { /* to the next pass, see once_more */
  if (!nbefores && !notes.p) return;
  char *folder = getenv("TEMP");
  if (!folder) folder = getenv("TMPDIR");
  if (!folder) folder = "/tmp";
#if defined(_WIN32)
  char *path = fmt("%s/fractal-before-%lu", folder, (unsigned long)GetCurrentProcessId());
#else
  char *path = fmt("%s/fractal-before-%ld", folder, (long)getpid());
#endif
  FILE *f = fopen(path, "wb");
  if (!f) return;
  fprintf(f, "%zu\n", notes.n);
  fwrite(notes.p, 1, notes.n, f);
  for (int i = 0; i < nbefores; i++) {
    Before *b = &befores[i];
    fprintf(f, "%d %zu\n%s\n%s\n", b->was, b->text.n, b->path, b->of ? b->of : "");
    fwrite(b->text.p, 1, b->text.n, f);
  }
  fclose(f);
  put_env("FRACTAL_BEFORE", path);
}
static char *line_from(Buf *b, size_t *i) { size_t a = *i; while (*i < b->n && b->p[*i] != '\n') ++*i; char *s = slice(b->p, (int)a, (int)*i); ++*i; return s; }
static void from_before(void) { /* from the pass before */
  char *path = getenv("FRACTAL_BEFORE");
  Buf b = {0};
  if (!path || !*path) return;
  path = fmt("%s", path);
  put_env("FRACTAL_BEFORE", "");
  if (!read_whole(path, &b)) return;
  remove(path);
  size_t i = 0, n = strtoull(line_from(&b, &i), 0, 10);
  if (n) put_n(&notes, b.p + i, n);
  for (i += n; i < b.n; i += n) {
    char *how = line_from(&b, &i);
    Before x = {.was = *how == '1'};
    n = strtoull(how + 2, 0, 10);
    x.path = line_from(&b, &i);
    x.of = line_from(&b, &i);
    if (!*x.of) x.of = 0;
    put(&x.text, "");
    put_n(&x.text, b.p + i, n);
    ADD(befores, nbefores, x);
  }
}
static int same_words(Words *a, int i, Words *b, int k, int step) { /* how many are the same from here on, up to 60 */
  int n = 0;
  for (; n < 60 && i >= 0 && k >= 0 && i < a->n && k < b->n; n++, i += step, k += step) {
    int len = a->w[i].to - a->w[i].from;
    if (len != b->w[k].to - b->w[k].from || memcmp(a->s + a->w[i].from, b->s + b->w[k].from, (size_t)len)) break;
  }
  return n;
}
static int times_(const char *s, int from, int to, const char *word, int len, int stop, int *nth) { /* how often a word stands there, in texts too, and how many of them before stop. nth: where that one is */
  int n = 0, before = 0, want = nth ? *nth : -1;
  for (int i = from; i + len <= to; i++) if (s[i] == *word && !memcmp(s + i, word, (size_t)len) && (i == from || !name_sign(s[i - 1])) && !name_sign(s[i + len])) { if (n == want) *nth = i; if (i < stop) before++; n++; i += len - 1; }
  return stop >= 0 ? before : n;
}
static void between(const char *now, int pos, const char *old, int from, int to, int *lo, int *hi) { /* the words around it that stand as often in the one as in the other say where to look */
  int size = (int)strlen(now), least = to, most = from;
  for (int side = 0; side < 2; side++) for (int i = pos, found = 0, tries = 0; found < 2 && tries < 200; tries++) {
    int a, b;
    if (!side) { while (i > 0 && !name_sign(now[i - 1])) i--; b = i; while (i > 0 && name_sign(now[i - 1])) i--; a = i; }
    else { while (now[i] && name_sign(now[i])) i++; while (now[i] && !name_sign(now[i])) i++; a = i; while (now[i] && name_sign(now[i])) i++; b = i; }
    if (a >= b) break;
    int n = times_(now, 0, size, now + a, b - a, -1, 0);
    if (n != times_(old, from, to, now + a, b - a, -1, 0)) continue;
    int nth = times_(now, 0, size, now + a, b - a, a, 0);
    times_(old, from, to, now + a, b - a, -1, &nth);
    if (nth < least) least = nth;
    if (nth + b - a > most) most = nth + b - a;
    found++;
  }
  if (least < most) *lo = least, *hi = most;
}
static void where_it_came(char **path, char **text, int *pos) { /* the place in the text as it came */
  Before *b = 0, *o = 0;
  for (int i = 0; i < nbefores; i++) if (eq(befores[i].path, *path)) b = &befores[i];
  if (!b) return;
  for (int i = 0; i < nbefores; i++) if (eq(befores[i].path, b->of ? b->of : *path)) o = &befores[i];
  if (!o || !o->was) return;
  char *came = fmt("%s", o->text.p), *to = came;
  for (char *c = came; *c; c++) if (*c != '\r') *to++ = *c;
  *to = 0;
  Words now = words_of(fmt("%s", *text)), old = words_of(fmt("%s", came));
  int k = now.n - 1, best = -1, most = 0, from = 0, end = old.n;
  while (k > 0 && now.w[k].from > *pos) k--;
  char *cut = strrchr(*path, '/'), *base = cut ? cut + 1 : *path;
  base = slice(base, 0, (int)strlen(base) - 8);
  for (int i = 0; i < old.n;) { /* where its definition stands. nothing else says which of two equal lines it is */
    Piece p = piece_at(&old, i, old.n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.name >= 0 && p.name == p.path && same_word(&old, p.name, base)) { from = p.a; end = p.b; }
  }
  int in = k >= 0 ? *pos - now.w[k].from : 0, len = 0, first = k, lo = 0, hi = 0;
  if (end > from) between(*text, *pos, came, b->of ? old.w[from].from : 0, b->of ? old.w[end - 1].to : (int)strlen(came), &lo, &hi);
  int place = -1, points = 0;
  for (int c = lo; hi - lo < 600 && c < hi; c++) { /* there the place with the most of the same around it */
    int right = 0, left = 0;
    while (right < 60 && c + right < hi && came[c + right] == (*text)[*pos + right]) right++;
    while (left < 60 && c - left > 0 && *pos - left > 0 && came[c - left - 1] == (*text)[*pos - left - 1]) left++;
    if (!right || (name_sign(came[c]) && c > 0 && name_sign(came[c - 1]) != (*pos > 0 && name_sign((*text)[*pos - 1])))) continue;
    if (name_sign(came[c]) && right < 60 && (name_sign(came[c + right]) || name_sign((*text)[*pos + right])) && name_sign(came[c + right - 1])) continue; /* not all of the word */
    if (right + left > points) { points = right + left; place = c; }
  }
  if (place >= 0) {
    *path = o->path;
    *text = came;
    *pos = place;
    return;
  }
  while (name_sign((*text)[*pos + len])) len++;
  char *name = slice(*text, *pos, *pos + len);
  for (; k >= 0 && best < 0; k--, in = 0) for (int i = 0; i < old.n; i++) {
    int right = same_words(&old, i, &now, k, 1);
    if (!right) continue;
    points = (right + same_words(&old, i, &now, k, -1)) * 4 + (i >= from && i < end ? 100 : 0) + (old.w[i].to > lo && old.w[i].from < hi ? 400 : 0);
    if (points > most || (points == most && abs(i - from - k) < abs(best - from - k))) { best = i; most = points; }
  }
  if (best < 0) return;
  int size = old.w[best].to - old.w[best].from;
  *path = o->path;
  *text = came;
  *pos = old.w[best].from + (in < size ? in : size);
  if (k + 1 < first && len) for (char *c = came + *pos, *stop = c + 400; (c = strstr(c, name)) && c < stop; c++) /* the word itself was changed: "a"+b is $"a{b}" now */
    if ((c == came || !name_sign(c[-1])) && !name_sign(c[len])) { *pos = (int)(c - came); return; }
}

/* ---------- write ---------- */
static char *packed_text(char *text) { /* in the form it is stored in, or as it came when there is a mistake in it */
  static File f = {"", "", "", "", false};
  f.text = text;
  if (!setjmp(give_up)) { Buf b = {0}; look(&b, &f, 0, (int)strlen(text), false, false); return b.p; }
  nerrors = 0;
  size_t n = strlen(text);
  while (n && strchr(" \n\t", text[n - 1])) n--;
  return fmt("%.*s\n", (int)n, text);
}
static char *splice(char *s, int from, int to, const char *in) { return fmt("%.*s%s%s", from, s, in, s + to); }
static Buf problems; /* of the change itself. the check comes after it and finds the rest */
static void problem(const char *f, ...) {
  va_list a;
  char s[600];
  va_start(a, f);
  vsnprintf(s, sizeof s, f, a);
  va_end(a);
  put(&problems, s);
  put(&problems, "\n");
}
static char *beginning(Words *w, Piece *p) { Buf b = {0}; put_words(&b, w, p->a, p->b < p->a + 12 ? p->b : p->a + 12); return b.p ? b.p : ""; }
static bool is_link(const char *path) {
#if defined(_WIN32)
  DWORD a = GetFileAttributesA(path);
  return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT);
#else
  struct stat st;
  return !lstat(path, &st) && S_ISLNK(st.st_mode);
#endif
}
static bool save_file(File *f) { /* to the disk, never through a link that leads out of the project */
  char *path = fmt("%s", f->path);
  for (char *c = strchr(path, '/'); c; c = strchr(c + 1, '/')) {
    *c = 0;
#if defined(_WIN32)
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
    if (is_link(path)) { problem("%s leads out of the project: nothing is written there", path); return false; }
    *c = '/';
  }
  if (is_link(path)) { problem("%s leads out of the project: nothing is written there", path); return false; }
  if (written_in) keep_before(".", path, written_in);
  FILE *o = fopen(path, "wb");
  if (!o || fputs(f->text, o) < 0 || fclose(o)) { problem("cannot write %s", path); return false; }
  return true;
}
static void delete_file(File *f) { /* deletes it, and its folder when that is empty now */
  for (int i = 0; i < nfiles; i++) if (files[i] == f) { files[i] = files[--nfiles]; break; }
  if (is_link(f->path) || remove(f->path)) problem("cannot delete %s", f->path);
  for (char *dir = fmt("%s", f->dir); *dir;) {
#if defined(_WIN32)
    if (_rmdir(dir)) break;
#else
    if (rmdir(dir)) break;
#endif
    char *cut = strrchr(dir, '/');
    if (cut) *cut = 0; else break;
  }
}
static File *new_file(char *dir, char *base) { /* 0: there is one that Windows and Mac cannot tell from it */
  char *path = *dir ? fmt("%s/%s.fractal", dir, base) : fmt("%s.fractal", base);
  if (eq(dir, "build") || !strncmp(dir, "build/", 6)) { problem("the folder build is for finished programs: give this folder another name"); return 0; }
  for (int i = 0; i < nfiles; i++) {
    size_t k = 0;
    while (path[k] && tolower((unsigned char)path[k]) == tolower((unsigned char)files[i]->path[k])) k++;
    if (!path[k] && !files[i]->path[k]) { problem("%s and %s cannot be in the same folder: for Windows and Mac that is one file", files[i]->base, base); return 0; }
  }
  File *f = need(sizeof *f);
  *f = (File){path, dir, base, "", false};
  ADD(files, nfiles, f);
  return f;
}
static char *old_tests(char *text) { /* what stands behind the definition */
  Words w = words_of(text);
  Piece top = piece_at(&w, 0, w.n, true);
  return top.b < w.n ? text + w.w[top.b].from : "";
}
static void put_inside(File *f, char *rest, Words *code, Piece *p) { /* a function, field, type or constant of a struct or enum: replaces the one with that name, or is new. p with the kind -: it goes */
  Words w = words_of(f->text = fmt("%s", f->text));
  char *dot = strrchr(rest, '.'), *name = dot ? dot + 1 : rest;
  Piece top = piece_at(&w, 0, w.n, true), holder, old;
  if (!find_piece(&w, &top, dot ? slice(rest, 0, (int)(dot - rest)) : "", &holder) || !is_holder(&holder) || !sign(&w, holder.b - 1, '}')) { problem("%s.%s is not defined", f->base, dot ? slice(rest, 0, (int)(dot - rest)) : rest); return; }
  bool there = inside_named(&w, &holder, name, &old);
  if (p->k == '-') {
    if (there && old.k != '-') f->text = splice(f->text, w.w[old.a].from, w.w[old.b - 1].to, "");
    else if (!there && holder.open > holder.name + 1) f->text = splice(f->text, w.w[holder.open].to, w.w[holder.open].to, fmt("-%s;", name)); /* it came along from the original */
    else if (!there) problem("%s.%s is not defined", f->base, rest);
    return;
  }
  Buf text = {0};
  put(&text, slice(code->s, code->w[p->a].from, code->w[p->path].from));
  put(&text, slice(code->s, code->w[p->name].from, code->w[p->b - 1].to));
  if (there && old.k == p->k) { f->text = splice(f->text, w.w[old.a].from, w.w[old.b - 1].to, text.p); return; }
  if (there) { f->text = splice(f->text, w.w[old.a].from, w.w[old.b - 1].to, ""); w = words_of(f->text); top = piece_at(&w, 0, w.n, true); find_piece(&w, &top, dot ? slice(rest, 0, (int)(dot - rest)) : "", &holder); }
  if (p->k == 'v' && holder.k == 'e') { problem("an enum has no fields: write the whole enum to change its cases"); return; }
  int at = first_inside(&w, &holder);
  bool cases = holder.k == 'e' && !sign(&w, at - 1, ';');
  if (p->k == 'v') { for (Piece in; at < holder.b - 1; at = in.b) { in = piece_at(&w, at, holder.b - 1, false); if (in.k != 'v' && in.k != '-') break; } at = w.w[at - 1].to; } /* fields come first */
  else at = w.w[holder.b - 1].from;
  f->text = splice(f->text, at, at, fmt("%s%s", cases ? ";" : "", text.p));
}
static void replace_inside(File *f, char *rest, Words *code, Piece *p) { /* main{x=1;}={x=2;}: compared word by word, so spaces and lines do not matter */
  Words w = words_of(f->text = fmt("%s", f->text));
  Piece top = piece_at(&w, 0, w.n, true), in;
  if (!find_piece(&w, &top, rest, &in)) { problem("%s.%s is not defined", f->base, rest); return; }
  int from = p->open + 1, n = p->second - 2 - from, hits = 0, at = 0, a = *rest ? in.a : 0, end = *rest ? in.b : w.n;
  for (int i = a; n > 0 && i + n <= end; i++) {
    int k = 0;
    while (k < n && same_word(&w, i + k, word_at(code, from + k))) k++;
    if (k < n) continue;
    hits++;
    at = i;
    i += n - 1;
  }
  if (hits != 1) {
    Buf old = {0};
    put(&old, "");
    put_words(&old, code, from, n < 20 ? from + n : from + 20);
    char *name = fmt("%s%s%s", f->base, *rest ? "." : "", rest);
    if (n < 1) problem("%s{old}={new}: what is the old code?", name);
    else if (hits) problem("%s has this %d times, write more of what is around it: %s", name, hits, old.p);
    else problem("%s does not have this: %s", name, old.p);
    return;
  }
  int end_ = closing(code, p->second, code->n);
  f->text = splice(f->text, w.w[at].from, w.w[at + n - 1].to, slice(code->s, code->w[p->second].to, end_ < code->n ? code->w[end_].from : code->w[code->n - 1].to));
}
static char *tidy(char *text);
static char *told_apart(char *text);
static int nwritten; /* how many files the last change went into */
static void change(char *text) { /* what the AI wrote goes into the files */
  char *better = tidy(text);
  if (better) text = better;
  if ((better = told_apart(text))) text = better;
  Words w = words_of(text);
  char *folder = its_folder, *path, *rest, *why;
  File **changed = 0, *last = 0; /* last: tests that follow belong to it */
  int nchanged = 0;
  bool whole = false, first_test = false;
#define TOUCHED(F) do { bool in_ = false; for (int c_ = 0; c_ < nchanged; c_++) in_ |= changed[c_] == (F); if (!in_) ADD(changed, nchanged, F); } while (0)
  for (int i = 0; i < w.n;) {
    Piece p = piece_at(&w, i, w.n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.k == '=') continue; /* see answer_rename: that came first */
    if (p.k == '/') {
      Buf b = {0};
      put(&b, "");
      for (int k = p.a; k + 1 < p.name; k += 2) put(&b, fmt("%s%s", b.n ? "/" : "", word_at(&w, k)));
      folder = b.p;
      last = 0;
      continue;
    }
    if (p.k == 't') {
      char *one = slice(w.s, w.w[p.a].from, w.w[p.b - 1].to);
      if (!last) { problem("a test stands behind its definition: %s", beginning(&w, &p)); continue; }
      if (whole && first_test) last->text = slice(last->text, 0, (int)(strlen(last->text) - strlen(old_tests(last->text)))); /* new tests take the place of the old ones */
      first_test = false;
      Words have = words_of(fmt("%s", last->text)), mine = words_of(fmt("%s", one));
      bool there = false;
      for (int k = 0; k + mine.n <= have.n && !there; k++) { int m = 0; while (m < mine.n && same_word(&have, k + m, word_at(&mine, m))) m++; there = m == mine.n; }
      if (!there) last->text = fmt("%s\n%s", last->text, one);
      continue;
    }
    if (p.k == '?' || p.path < 0) { last = 0; problem("this is not a definition: %s", beginning(&w, &p)); continue; }
    Buf b = {0};
    put_words(&b, &w, p.path, p.name + 1);
    path = b.p;
    rest = "";
    why = 0;
    last = locate(path, folder, &rest, &why);
    if (why) { problem("%s", why); continue; }
    if (p.k == '-' || p.k == '{') {
      if (!last && folder) last = locate(path, 0, &rest, &why);
      if (!last) { problem("%s", why ? why : fmt("%s is not defined", path)); continue; }
      if (p.k == '{') replace_inside(last, rest, &w, &p);
      else if (*rest) put_inside(last, rest, &w, &p);
      else { for (int k = 0; k < nchanged; k++) if (changed[k] == last) changed[k] = changed[--nchanged]; delete_file(last); last = 0; continue; }
      TOUCHED(last);
      whole = false;
      continue;
    }
    if (p.k == 'v' && !*rest) { problem("this is not a definition: %s", beginning(&w, &p)); last = 0; continue; }
    whole = !last || !*rest;
    if (!whole) { put_inside(last, rest, &w, &p); TOUCHED(last); continue; }
    if (!last) { /* new */
      char *dot = strrchr(path, '.'), *dir = dot ? slice(path, 0, (int)(dot - path)) : folder ? folder : "";
      for (char *c = dir; *c; c++) if (*c == '.') *c = '/';
      bool holder = false;
      for (char *c = dir; *c; c++) holder |= isupper((unsigned char)*c) && (c == dir || c[-1] == '/');
      if (dot && holder) { problem("%s is not defined", slice(path, 0, (int)(dot - path))); continue; }
      last = new_file(dir, word_at(&w, p.name));
      if (!last) continue;
    }
    char *tests = old_tests(last->text);
    last->text = fmt("%s%s%s%s", slice(w.s, w.w[p.a].from, w.w[p.path].from), slice(w.s, w.w[p.name].from, w.w[p.b - 1].to), *tests ? "\n" : "", tests);
    first_test = true;
    TOUCHED(last);
  }
  for (int i = 0; i < nchanged; i++) { char *better = tidy(changed[i]->text); changed[i]->text = packed_text(better ? better : changed[i]->text); save_file(changed[i]); }
  nwritten = nchanged;
}
/* what the hand of an AI writes out of habit, and what can only mean one thing: int x=5; var x=5; x++; x+=2; new Item(...). it is put into the one form before anything else reads it.
   whatever is unclear stays, and the parser says what to write */
static void put_n(Buf *b, const char *s, size_t n);
typedef struct { int from, to; char *text; } Habit;
static Habit *habits_;
static int nhabits;
static void cut_words(Words *w, int a, int b, char *text) {
  size_t n = strlen(text);
  if (n && b < w->n && name_sign(text[n - 1]) && strchr("a0", w->w[b].k)) text = fmt("%s ", text);
  if (n && b > a && a < w->n && w->w[a].from > 0 && name_sign(*text) && name_sign(w->s[w->w[a].from - 1]) && !name_sign(w->s[w->w[a].from])) text = fmt(" %s", text); /* in[..]: in list */
  Habit k = {w->w[a].from, b < w->n ? w->w[b].from : w->w[b - 1].to, text}; ADD(habits_, nhabits, k); }
static int type_end(Words *w, int i, int end) { /* behind int, Map<string,int>, string[]. i: no type */
  static const char *const none[] = {"u128", "UInt128", "BigInteger", "BigInt", 0}; /* leaving them out would make another number of it */
  int a = i;
  for (int k = 0; none[k]; k++) if (same_word(w, i, none[k])) return a;
  if (!sign(w, i, 'a')) return a;
  i = path_end(w, i) + 1;
  if (sign(w, i, '<')) {
    int depth = 0;
    for (; i < end; i++) {
      if (sign(w, i, '<')) depth++;
      else if (sign(w, i, '>')) { if (!--depth) break; }
      else if (!strchr("a.,[]", w->w[i].k)) return a;
      for (int k = 0; none[k]; k++) if (same_word(w, i, none[k])) return a;
    }
    if (i++ >= end) return a;
  }
  for (;;) { if (sign(w, i, '[') && sign(w, i + 1, ']')) i += 2; else if (sign(w, i, '[') && sign(w, i + 1, ',') && sign(w, i + 2, ']')) i += 3; else break; } /* int[,] too */
  return i;
}
static bool reads_any(Words *w, int a, int b) { for (int i = a; i < b; i++) if (sign(w, i, 'a')) return true; return false; }
static bool gets_wide(Words *w, int name, int end) { /* int r=1; ... r=math.wide(r)*b%m; */
  for (int i = name + 1; i + 1 < end; i++) if (same_word(w, i, word_at(w, name)) && !of_it(w, i)) {
    int k = i + 1 + (strchr("+-*/%", w->w[i + 1].k) != 0);
    if (!sign(w, k, '=') || sign(w, k + 1, '=')) continue;
    for (int e = find_sign(w, k, end, ';'); k < e; k++) if (same_word(w, k, "wide") && sign(w, k - 1, '.')) return true;
  }
  return false;
}
static char *small_word(Words *w, int i) { /* 0: not one of the numbers that keep their type in a variable */
  static const char *const all[][2] = {{"u8", "u8"}, {"u16", "u16"}, {"u32", "u32"}, {"u64", "u64"}, {"i8", "i8"}, {"i16", "i16"}, {"i32", "i32"}, {"i64", "i64"}, {"int64_t", "i64"}, {"f32", "f32"}, {"byte", "u8"}, {"sbyte", "i8"}, {"ushort", "u16"}, {"short", "i16"},
    {"uint", "u32"}, {"ulong", "u64"}, {"uint8_t", "u8"}, {"uint16_t", "u16"}, {"uint32_t", "u32"}, {"uint64_t", "u64"}, {"int8_t", "i8"}, {"int16_t", "i16"}, {"int32_t", "i32"}, {"uint8", "u8"}, {"uint16", "u16"}, {"uint32", "u32"}, {"uint64", "u64"}, {"i128", "i128"}, {"Int128", "i128"}, {"__int128", "i128"}, {"int128_t", "i128"}, {"__int128_t", "i128"}};
  for (size_t k = 0; k < sizeof all / sizeof *all; k++) if (same_word(w, i, all[k][0]) && !of_it(w, i) && !sign(w, i + 1, '.')) return (char *)all[k][1];
  return 0;
}
static char *type_of_words(Words *w, int *at, int end);
static bool made_empty(Words *w, const char *name);
static int value_end(Words *w, int i, int end);
static char *small_name(const char *s);
static bool is_upper(const char *s) { for (; *s; s++) if (islower((unsigned char)*s)) return false; return true; }
static void tidy_code(Words *w, int from, int end) { /* the inside of a function */
  for (int i = from; i < end; i++) {
    if (same_word(w, i, "new")) {
      int t = type_end(w, i + 1, end);
      char *made = same_word(w, i + 1, "List") ? "[]" : same_word(w, i + 1, "Map") || same_word(w, i + 1, "Dictionary") || same_word(w, i + 1, "HashMap") ? "Map()" : same_word(w, i + 1, "Set") || same_word(w, i + 1, "HashSet") ? "Set()" : 0;
      if (made && sign(w, t, '(') && sign(w, t + 1, ')')) cut_words(w, i, t + 2, made);
      else if (!made && t == path_end(w, i + 1) + 1 && sign(w, t, '(') && isupper((unsigned char)w->s[w->w[t - 1].from])) {
        char *name = word_at(w, i + 1), *make = fmt("make_%s", small_name(name));
        if (t == i + 2 && sign(w, t + 1, ')') && !same_word(w, from - 4, make) && made_empty(w, name)) { cut_words(w, i, i + 2, make); continue; }
        cut_words(w, i, i + 1, "");
      }
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '<') && i > from && !same_word(w, i - 1, "new") && !strchr(".<,", w->w[i - 1].k)) { /* m=Map<string,int>() */
      int t = type_end(w, i, end);
      char *made = same_word(w, i, "List") ? "[]" : same_word(w, i, "Map") || same_word(w, i, "Dictionary") || same_word(w, i, "HashMap") ? "Map()" : same_word(w, i, "Set") || same_word(w, i, "HashSet") ? "Set()" : 0;
      if (made && t > i + 1 && sign(w, t, '(') && sign(w, t + 1, ')')) cut_words(w, i, t + 2, made);
    }
    if (same_word(w, i, "for") && sign(w, i + 1, '(')) { /* for(int x in xs) */
      int t = type_end(w, i + 2, end);
      if (t > i + 2 && sign(w, t, 'a') && same_word(w, t + 1, "in")) cut_words(w, i + 2, t, "");
    }
    if (i != from && !strchr(";{}", w->w[i - 1].k)) continue;
    int t = type_end(w, i, end);
    if (t > i && sign(w, t, 'a') && sign(w, t + 1, '=') && !sign(w, t + 2, '=')) {
      if (sign(w, t - 1, ']') && sign(w, t + 2, '{')) { /* int[] xs={1,2}; */
        int close_ = closing(w, t + 2, end);
        for (int k = t + 2; k <= close_ && close_ < end; k++) if (sign(w, k, '{') && strchr("={,", w->w[k - 1].k)) { cut_words(w, k, k + 1, "["); cut_words(w, closing(w, k, end), closing(w, k, end) + 1, "]"); }
      }
      /* only where the type changes nothing: float x=n; and u8 x=n; would, and int x=y*0.5; too */
      bool small_ = false;
      for (int k = i; k < t; k++) small_ |= small_word(w, k) != 0;
      if (small_) { /* u32 h=5; */
        int at = i;
        char *type = type_of_words(w, &at, t);
        if (type && at == t && !eq(type, slice(w->s, w->w[i].from, w->w[t - 1].to))) cut_words(w, i, t, fmt("%s ", type));
        continue;
      }
      bool real_ = false;
      int stop = find_sign(w, t, end, ';'), at_ = i;
      if (t > i + 1) for (int k = i; k < t; k++) real_ |= same_word(w, k, "float") || same_word(w, k, "double");
      if (!real_ && t > i + 1 && has_wide(w->s)) { /* int[] xs=[math.wide(a)*b]; */
        int last = t - 1;
        while (last > i && !sign(w, last, 'a')) last--;
        char *type = same_word(w, last, "int") || same_word(w, last, "long") ? type_of_words(w, &at_, t) : 0;
        if (type && at_ == t) {
          if (!eq(type, slice(w->s, w->w[i].from, w->w[t - 1].to))) cut_words(w, i, t, fmt("%s ", type));
          continue;
        }
        at_ = i;
      }
      if (real_) { /* float[] xs=[1,2]; what is in it says float too, or the type stays until all of the program is known: still_whole */
        int first = t + 2;
        while (sign(w, first, '[') || sign(w, first, '-')) first++;
        char *type = type_of_words(w, &at_, t), *n = first > t + 2 && sign(w, first, '0') ? word_at(w, first) : "";
        if (type && at_ == t && strstr(type, "float") && !strpbrk(n, ".eE") && !(sign(w, first + 1, '.') && sign(w, first + 2, '0'))) {
          if (!eq(type, slice(w->s, w->w[i].from, w->w[t - 1].to))) cut_words(w, i, t, fmt("%s ", type));
          continue;
        }
        real_ = false;
      }
      for (int k = t + 2; k < stop; k++) if (sign(w, k, '0')) { char *n = word_at(w, k); real_ |= n[0] == '0' && (n[1] | 32) == 'x' ? false : strpbrk(n, ".eE") != 0; if (sign(w, k + 1, '.') && sign(w, k + 2, '0')) real_ = true; }
      if (t == i + 1 && (same_word(w, i, "int") || same_word(w, i, "long")) && !real_ && has_wide(w->s) && gets_wide(w, t, end)) cut_words(w, i, t, "i64 ");
      else if (t == i + 1 && (same_word(w, i, "int") || same_word(w, i, "long")) && value_end(w, t + 2, stop) == stop && stop > t + 2 && (sign(w, stop - 1, ']') || sign(w, stop - 1, ')') || (stop == t + 3 && sign(w, t + 2, 'a')))) { if (same_word(w, i, "long")) cut_words(w, i, i + 1, "int"); } /* int code=s[0]; it may be a char: what it is has to be known first */
      else if (t > i + 1 || isupper((unsigned char)w->s[w->w[i].from]) || ((same_word(w, i, "int") || same_word(w, i, "long")) && !real_ && !(has_wide(w->s) && reads_any(w, t + 2, stop))) || same_word(w, i, "bool") || same_word(w, i, "char") || same_word(w, i, "string") || same_word(w, i, "var") || same_word(w, i, "let") || same_word(w, i, "auto")) cut_words(w, i, t, "");
      else if (same_word(w, i, "float") || same_word(w, i, "double")) {
        int n = t + 2 + sign(w, t + 2, '-');
        if (real_ && (stop == n + 1 || (stop == n + 3 && sign(w, n + 1, '.')))) cut_words(w, i, t, ""); /* 0.5 */
        else if (!real_ && sign(w, n, '0') && stop == n + 1) { cut_words(w, i, t, ""); cut_words(w, n, n + 1, fmt("%s.0", word_at(w, n))); } /* float sum=0; */
      }
      continue;
    }
    int up = sign(w, i, '+') && sign(w, i + 1, '+') ? 1 : sign(w, i, '-') && sign(w, i + 1, '-') ? -1 : 0, a = up ? i + 2 : i, b = a; /* a..b: what changes */
    if (!sign(w, a, 'a')) continue;
    bool plain_ = true;
    for (b = path_end(w, a) + 1; b < end && (sign(w, b, '[') || sign(w, b, '.'));) {
      if (sign(w, b, '.')) { b = path_end(w, b + 1) + 1; continue; }
      int close_ = closing(w, b, end);
      for (int k = b + 1; k < close_; k++) plain_ &= (!sign(w, k, '(') && !(sign(w, k, '"') && w->s[w->w[k].from] == '$')) || (sign(w, k, '(') && sign(w, k + 1, ')') && same_word(w, k - 1, "length"));
      b = close_ + 1;
    }
    if (!plain_ || b >= end) continue;
    char *what = slice(w->s, w->w[a].from, w->w[b - 1].to);
    if (up && sign(w, b, ';')) cut_words(w, i, b, fmt("%s=%s%c1", what, what, up > 0 ? '+' : '-'));
    else if (up) continue;
    else if ((sign(w, b, '+') || sign(w, b, '-')) && w->w[b + 1].k == w->w[b].k && sign(w, b + 2, ';')) cut_words(w, b, b + 2, fmt("=%s%c1", what, w->w[b].k));
    else if (strchr("+-*/%", w->w[b].k) && sign(w, b + 1, '=') && w->w[b + 1].from == w->w[b].to) {
      int stop = find_sign(w, b, end, ';');
      if (stop >= end || stop < b + 3) continue;
      char *more = slice(w->s, w->w[b + 2].from, w->w[stop - 1].to), kind = w->w[b + 2].k;
      if (sign(w, b, '+') && kind == '"' && stop == b + 3) {
        if (!strchr(what, '"')) cut_words(w, b, stop, more[0] == '$' ? fmt("=$\"{%s}%s", what, more + 2) : fmt("=$\"{%s}%s", what, braces_twice(more + 1)));
        continue;
      }
      cut_words(w, b, stop, stop == b + 3 ? fmt("=%s%c%s", what, w->w[b].k, more) : fmt("=%s%c(%s)", what, w->w[b].k, more));
    }
  }
}
static Piece *top_piece, *held_in;
#include "habits.c"
#include "pairs.c"
static void tidy_inside(Words *w, int from, int end) {
  int was = nhabits;
  if (from >= end) return;
  if (called_lambdas(w, from, end) || groups(w, from, end) || map_pairs(w, from, end) || pairs_of(w, from, end) || filled_map(w, from, end) || gives_out(w, from, end)) return;
  shape(w, from, end);
  if (nhabits == was && (counted(w, from, end) || orders(w, from, end) || searches(w, from, end) || built_text(w, from, end) || bit_signs(w, from, end) || with_null(w, from, end))) return;
  if (nhabits == was) { small_habits(w, from, end); tidy_code(w, from, end); }
  if (nhabits == was && !time_since(w, from, end) && !called_asks(w, from, end) && !range_ends(w, from, end) && !inner_match(w, from, end) && !inner_map(w, from, end) && !nested_lists(w, from, end) && !chosen_lists(w, from, end)) choices(w, from, end);
}
static Piece *top_piece, *held_in; /* the outermost definition, and the struct around the function */
static void no_type(Words *w, Piece *p) { /* push(int v){...}: void push(int v){...}. one that gives something has to say what */
  static const char *const not_[] = {"if", "while", "for", "switch", "match", "do", "else", "return", "test", 0};
  int a = p->path;
  while (a - 2 >= p->a && sign(w, a - 1, '.') && sign(w, a - 2, 'a')) a -= 2;
  if (p->open < 0 || a < 0 || p->name < a || !sign(w, p->name, 'a') || !sign(w, p->name + 1, '(') || in_words(w, a, not_) || (a > p->a && (sign(w, a - 1, ']') || sign(w, a - 1, '>') || sign(w, a - 1, 'a')))) return;
  if (held_in && !strcmp(word_at(w, held_in->name), word_at(w, p->name))) return; /* a constructor */
  int c = closing(w, p->name + 1, p->open), e = closing(w, p->open, w->n);
  if (c >= p->open || e >= w->n || (c > p->name + 2 && !(sign(w, c - 1, 'a') && strchr("a]>", w->w[c - 2].k)))) return;
  bool gives = false;
  for (int i = p->open + 1; i < e; i++) {
    if (pair(w, i, "=>") && sign(w, i + 2, '{')) { i = closing(w, i + 2, e); continue; }
    gives |= same_word(w, i, "return") && !sign(w, i + 1, ';');
  }
  if (gives && !(a == p->name && same_word(w, a, "main"))) return;
  Habit k = {w->w[a].from, w->w[a].from, gives ? "int " : "void "}; /* void main gets its return 0 */
  ADD(habits_, nhabits, k);
}
static bool added_function(Words *w, Piece *p) { /* string string.last(int n){... this ...}: string last(string text,int n){... text ...}. string Last(this string s,int n) of C# */
  static const char *const basic[] = {"string", "String", "int", "float", "double", "char", "bool", "u8", 0};
  if (p->k != 'f' || p->open < 0 || p->path < 0) return false;
  int o = p->name + 1, c = closing(w, o, p->open);
  if (!sign(w, o, '(') || c >= p->open) return false;
  if (same_word(w, o + 1, "this") && sign(w, o + 2, 'a')) { cut_words(w, o + 1, o + 2, ""); return true; }
  if (p->name != p->path + 2 || !in_words(w, p->path, basic)) return false;
  Words own = *w;
  char *type = word_at(w, p->path), *name = free_name(&own, same_word(w, p->path, "string") || same_word(w, p->path, "String") ? "text" : "value");
  cut_words(w, p->path, p->b, fmt("%s(%s %s%s%s)%s", word_at(w, p->name), type, name, c > o + 1 ? "," : "", part(w, o + 1, c), named_anew(part(w, c + 1, p->b), "this", name)));
  return true;
}
static void no_kind(Words *w, Piece *p) { /* LIMIT=5;: int LIMIT=5; */
  int a = p->a, v = a + 2;
  if (p->k != '?' || !sign(w, a, 'a') || !sign(w, a + 1, '=') || pair(w, a + 1, "==") || !sign(w, p->b - 1, ';')) return;
  bool list = sign(w, v, '[');
  v += list;
  v += sign(w, v, '-') && sign(w, v + 1, '0');
  const char *first = word_at(w, v), *kind = sign(w, v, '"') || (*first == '$' && first[1] == '"') ? "string" : sign(w, v, '\'') ? "char" : same_word(w, v, "true") || same_word(w, v, "false") ? "bool" : sign(w, v, '0') ? strpbrk(first, ".") || (sign(w, v + 1, '.') && sign(w, v + 2, '0')) ? "float" : "int" : sign(w, v, 'a') && isupper((unsigned char)*first) && sign(w, v + 1, '(') && strcmp(first, "Map") && strcmp(first, "Set") ? first : 0;
  if (!kind || (list && closing(w, a + 2, p->b) != p->b - 2)) return;
  Habit k = {w->w[a].from, w->w[a].from, fmt("%s%s ", kind, list ? "[]" : "")};
  ADD(habits_, nhabits, k);
}
static void tidy_piece(Words *w, Piece *p) {
  no_kind(w, p);
  if (constructor(w, p) || added_function(w, p)) return;
  no_type(w, p);
  tidy_head(w, p);
  bool outer = in_interface, held_ = in_holder;
  in_interface = is_holder(p) && (same_word(w, p->path - 1, "interface"));
  in_holder = is_holder(p);
  if (is_holder(p)) for (int i = first_inside(w, p); i < p->b - 1;) { Piece in = piece_at(w, i, p->b - 1, false), *was = held_in; held_in = p; tidy_piece(w, &in); held_in = was; i = in.b > i ? in.b : i + 1; }
  else if (p->k == 'f' && p->open >= 0) { if (!inner_functions(w, p) && !own_fields(w, p)) tidy_inside(w, p->open + 1, p->b - 1); }
  else if (p->k == 't' && sign(w, p->a + 1, '{')) tidy_inside(w, p->a + 2, p->b - 1);
  else if (p->k == 'c' && p->name >= 0 && sign(w, p->name + 1, '=')) tidy_value(w, p);
  in_interface = outer;
  in_holder = held_;
}
static int by_place(const void *a, const void *b) { /* what is only put in comes before what takes something away at the same place: or else it is lost */
  const Habit *x = a, *y = b;
  return x->from != y->from ? x->from - y->from : (x->to != x->from) - (y->to != y->from);
}
static char *plain_quotes(char *text) { /* $"{m.get(\"a\")}": inside the braces a text is written as everywhere, "a". 0: there was nothing to do */
  Buf b = {0};
  int done = 0;
  for (int i = 0; text[i];) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) break; i = (int)(e - text) + 2; continue; }
    if (text[i] == '\'') { for (i++; text[i] && text[i] != '\'' && text[i] != '\n'; i++) if (text[i] == '\\' && text[i + 1]) i++; if (text[i]) i++; continue; }
    if (text[i] != '"') { i++; continue; }
    bool open = i && text[i - 1] == '$';
    int deep = 0;
    for (i++; text[i] && text[i] != '\n';) {
      if (!deep) {
        if (text[i] == '\\' && text[i + 1]) { i += 2; continue; }
        if (text[i] == '"') { i++; break; }
        if (open && text[i] == '{') { if (text[i + 1] == '{') { i += 2; continue; } deep = 1; }
        i++;
        continue;
      }
      if (text[i] == '\\' && text[i + 1] == '"') {
        int e = i + 2;
        while (text[e] && text[e] != '\n' && text[e] != '"' && text[e] != '\\') e++;
        if (text[e] != '\\' || text[e + 1] != '"') return 0; /* unclear */
        put_n(&b, text + done, (size_t)(i - done));
        put_n(&b, text + i + 1, (size_t)(e - i - 1));
        put(&b, "\"");
        done = i = e + 2;
        continue;
      }
      if (text[i] == '"') { for (i++; text[i] && text[i] != '"' && text[i] != '\n'; i++) if (text[i] == '\\' && text[i + 1]) i++; if (text[i] == '"') i++; continue; }
      deep += text[i] == '{' ? 1 : text[i] == '}' ? -1 : 0;
      i++;
    }
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static int over_lines(const char *s, int i) { /* like text_end, where a value between { } goes over several lines. 0: it does not close */
  bool filled = s[i] == '$';
  int in = 0;
  for (i += filled ? 2 : 1; s[i]; i++) {
    if (!in && s[i] == '\n') return 0;
    if (s[i] == '\\') { if (s[i + 1]) i++; continue; }
    if (!in && s[i] == '"') return i + 1;
    if (!filled) continue;
    if (in && quoted_end(s, i) > i) { i = quoted_end(s, i); continue; }
    if (s[i] == '"') { i = over_lines(s, i - (s[i - 1] == '$')) - 1; if (i < 0) return 0; continue; }
    if (!in && (s[i] == '{' || s[i] == '}') && s[i + 1] == s[i]) { i++; continue; }
    if (s[i] == '{') in++;
    if (s[i] == '}' && in) in--;
    if (in && (s[i] == ';' || (s[i] == '/' && (s[i + 1] == '/' || s[i + 1] == '*')))) return 0;
  }
  return 0;
}
static char *on_one_line(char *s) { /* $"{(a\n?b\n:c)}": $"{(a ?b :c)}" */
  char *r = 0;
  for (int i = 0; s[i];) {
    if (s[i] == '/' && s[i + 1] == '/') { while (s[i] && s[i] != '\n') i++; continue; }
    if (s[i] == '/' && s[i + 1] == '*') { char *e = strstr(s + i + 2, "*/"); if (!e) break; i = (int)(e - s) + 2; continue; }
    if (s[i] == '\'') { int q = quoted_end(s, i); i = q > i ? q + 1 : i + 1; continue; }
    if (!strncmp(s + i, "\"\"\"", 3)) { char *e = strstr(s + i + 3, "\"\"\""); if (!e) break; i = (int)(e - s) + 3; continue; }
    if (s[i] == '@' && s[i + 1] == '"') { for (i += 2; s[i] && !(s[i] == '"' && s[i + 1] != '"'); i++) if (s[i] == '"') i++; if (s[i]) i++; continue; }
    if (s[i] == '$' && s[i + 1] == '"' && !(i && s[i - 1] == '@')) {
      int e = over_lines(s, i);
      if (e) { for (; i < e; i++) if (s[i] == '\n' || s[i] == '\r') { if (!r) r = s = fmt("%s", s); s[i] = ' '; } continue; }
    }
    i = s[i] == '"' ? text_end(s, i) : i + 1;
  }
  return r;
}
static char *with_habits(char *text) { /* 0: there was nothing to do */
  if (!nhabits) return 0;
  for (int i = 0; i < nhabits; i++) if (strchr(habits_[i].text, '\n') && strstr(habits_[i].text, "$\"")) { char *flat = on_one_line(habits_[i].text); if (flat) habits_[i].text = flat; }
  in_order(habits_, (size_t)nhabits, sizeof *habits_, by_place);
  Buf b = {0};
  int at = 0;
  for (int i = 0; i < nhabits; i++) if (habits_[i].from >= at) { put_n(&b, text + at, (size_t)(habits_[i].from - at)); put(&b, habits_[i].text); at = habits_[i].to; }
  put(&b, text + at);
  if (eq(b.p, text)) return 0; /* the same again: a step that says so would go on for ever */
  return b.p;
}
static bool stands_alone_(Words *w, int from, int end) { /* a class that only holds static functions: they need none */
  bool any = false;
  for (int i = from; i < end;) {
    Piece p = piece_at(w, i, end, false);
    bool fixed = p.k == 's' || p.k == 'e';
    for (int k = p.a; k < p.b && k < p.a + 4; k++) fixed |= same_word(w, k, "static") || same_word(w, k, "const");
    if (!fixed || p.k == '?') return false;
    any |= p.k == 'f' && p.open >= 0;
    i = p.b > i ? p.b : i + 1;
  }
  return any;
}
static char *called(const char *text, const char *name, const char *new_, bool bare);
static char *static_name(const char *name, const char *type) { return fmt("%s_%s", eq(small_name(name), "make") ? "new" : small_name(name), small_name(type)); } /* make_p is what makes an empty P */
static bool static_ones(Words *w) { /* struct World{... static World load(string text){...}}: World load_world(string text){...} stands behind it. World.load(x) is put right when it is asked for */
  static const char *const extra[] = {"public", "static", "private", "internal", "protected", 0};
  bool any = false;
  for (int i = 0; i < w->n;) {
    Piece p = piece_at(w, i, w->n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.k != 's' || p.open < 0 || p.name < 0 || !sign(w, p.name, 'a')) continue;
    char *names[64], *new_[64];
    int n = 0;
    Buf in_ = {0}, out = {0};
    put(&in_, part(w, p.a, p.open + 1));
    put(&out, "");
    for (int k = p.open + 1; k < p.b - 1;) {
      Piece f = piece_at(w, k, p.b - 1, false);
      int a = f.a, next = f.b > k ? f.b : k + 1;
      bool fixed = false;
      while (in_words(w, a, extra)) fixed |= same_word(w, a++, "static");
      int shut = f.name > a && sign(w, f.name + 1, '(') ? closing(w, f.name + 1, w->n) : w->n;
      if (fixed && ((f.k == 'f' && f.open >= 0) || pair(w, shut + 1, "=>")) && f.name > a && f.name == f.path && n < 64 && !same_word(w, f.name - 1, "operator") && !same_word(w, f.name, "Main") && !same_word(w, f.name, "main")) {
        names[n] = word_at(w, f.name);
        new_[n] = static_name(names[n], word_at(w, p.name));
        n++;
        if (sign(w, next, ';') && sign(w, next - 1, '}')) next++; /* static Dictionary<string,int> M()=new Dictionary<string,int>(){...}; */
        put(&out, fmt("\n%s", part(w, a, next)));
      } else put(&in_, fmt("%s%s", gap(w, k), part(w, k, next)));
      k = next;
    }
    if (!n) continue;
    char *all = fmt("%s%s}%s", in_.p, gap(w, p.b - 1), out.p);
    for (int k = 0; k < n; k++) { char *with = called(all, names[k], new_[k], true); if (with) all = with; }
    for (int k = 0; k < n; k++) if (isupper((unsigned char)*names[k])) { /* xs.Select(Align) */
      size_t len = strlen(names[k]);
      for (int from = 0; (from = (int)(strstr(all + from, names[k]) ? strstr(all + from, names[k]) - all : -1)) >= 0; from++) {
        int e = from + (int)len;
        if (from && strchr("(,", all[from - 1]) && all[from - 1] && strchr("),", all[e]) && all[e]) { all = fmt("%s%s%s", slice(all, 0, from), new_[k], all + e); }
      }
    }
    cut_words(w, p.a, p.b, all);
    any = true;
  }
  return any;
}
static bool base_is_in_; /* what a :base(...) does stands in the constructors by now, and who says none is not asked again */
static bool chained(Words *w) { /* class Dog:Animal{Dog(string n):base(n){...}}: what Animal(string name){...} does stands in the constructor of Dog. :this(...) too */
  bool some = false, left = false;
  for (int i = 2; i + 3 < w->n; i++) if (sign(w, i, ':') && sign(w, i - 1, ')') && (same_word(w, i + 1, "base") || same_word(w, i + 1, "this")) && sign(w, i + 2, '(')) {
    int c = closing(w, i + 2, w->n), o = i - 1, deep = 0, at = 0, n = 0, given[8][2];
    left = true;
    for (; o > 0; o--) if (sign(w, o, ')')) deep++; else if (sign(w, o, '(') && !--deep) break;
    if (c >= w->n || !sign(w, c + 1, '{') || o < 1 || !sign(w, o - 1, 'a')) continue;
    char *name = word_at(w, o - 1);
    for (int k = i + 3; k < c && n < 8; n++) { given[n][0] = k; k = find_sign(w, k, c, ','); given[n][1] = k++; }
    if (same_word(w, i + 1, "base")) { /* its original */
      for (int k = 0; k + 3 < o && !at; k++) if (same_word(w, k, "class") && same_word(w, k + 1, name) && sign(w, k + 2, ':') && sign(w, k + 3, 'a')) at = k + 3;
      if (!at) continue;
      name = word_at(w, at);
    }
    for (int k = 1; k + 2 < w->n; k++) if (same_word(w, k, name) && k != o - 1 && sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && !same_word(w, k - 1, "return")) {
      int z = closing(w, k + 1, w->n), m = 0;
      char *names[8];
      if (z + 1 >= w->n || !sign(w, z + 1, '{') || closing(w, z + 1, w->n) >= w->n) continue;
      for (int j = k + 2; j < z && m < 8; m++) { int e = find_sign(w, j, z, ','); names[m] = word_at(w, e - 1); j = e + 1; }
      if (m != n) continue;
      int class_ = k, body_end = closing(w, z + 1, w->n);
      while (class_ > 0 && !((same_word(w, class_, "class") || same_word(w, class_, "struct")) && same_word(w, class_ + 1, name))) class_--;
      Piece of = piece_at(w, class_, w->n, true);
      Buf b = {0};
      bool clear = of.k == 's';
      put(&b, "");
      for (int j = z + 2; j < body_end; j++) { /* its fields are said to be fields: the constructor that gets this may have a value of the same name */
        bool given_ = false;
        for (int q = 0; q < m; q++) given_ |= same_word(w, j, names[q]);
        put(&b, gap(w, j));
        if (sign(w, j, '"') && w->s[w->w[j].from] == '$') { /* $"w={w}": the names in its { } */
          char *t = word_at(w, j), *now = t, *had[32];
          int nh = 0;
          for (int d = 0, x = 2; t[x]; x++) {
            if (t[x] == '{') { if (!d && t[x + 1] == '{') { x++; continue; } d++; }
            if (t[x] == '}' && d) d--;
            if (!d || !name_sign(t[x]) || isdigit((unsigned char)t[x]) || name_sign(t[x - 1]) || t[x - 1] == '.') continue;
            int y = x;
            while (name_sign(t[y])) y++;
            char *N = slice(t, x, y);
            bool done = t[y] == '(' || nh == 32 || !is_field(w, &of, N);
            for (int q = 0; q < m && !done; q++) done = eq(N, names[q]);
            for (int q = 0; q < nh && !done; q++) done = eq(N, had[q]);
            if (!done) { had[nh++] = N; now = named_anew(now, N, fmt("this.%s", N)); }
            x = y - 1;
          }
          if (strstr(now, "this.this.")) clear = false;
          put(&b, now);
          continue;
        }
        put(&b, sign(w, j, 'a') && !given_ && !sign(w, j - 1, '.') && !sign(w, j + 1, '(') && clear && is_field(w, &of, word_at(w, j)) ? fmt("this.%s", word_at(w, j)) : word_at(w, j));
      }
      if (!clear) continue;
      char *does = b.p;
      for (int j = 0; j < n; j++) does = named_anew(does, names[j], fmt("\1%d\2", j));
      for (int j = 0; j < n; j++) {
        char *mark = fmt("\1%d\2", j), *value = slice(w->s, w->w[given[j][0]].from, w->w[given[j][1] - 1].to), *hit;
        if (given[j][1] > given[j][0] + 1) value = fmt("(%s)", value);
        while ((hit = strstr(does, mark))) does = fmt("%.*s%s%s", (int)(hit - does), does, value, hit + strlen(mark));
      }
      cut_words(w, i, c + 2, fmt("{%s", does));
      some = true;
      break;
    }
  }
  base_is_in_ |= some;
  if (some || left) return some;
  for (int i = 0; i + 4 < w->n; i++) if (same_word(w, i, "abstract") && same_word(w, i + 1, "class")) { /* nobody makes an Animal itself */
    int o = find_sign(w, i, w->n, '{'), e = closing(w, o, w->n);
    for (int k = o + 1; k < e && e < w->n; k++) {
      if (same_word(w, k, word_at(w, i + 2)) && sign(w, k + 1, '(')) {
        int z = closing(w, k + 1, e), a = k;
        if (!sign(w, z + 1, '{')) continue;
        while (same_word(w, a - 1, "protected") || same_word(w, a - 1, "public") || same_word(w, a - 1, "internal")) a--;
        cut_words(w, a, closing(w, z + 1, e) + 1, "");
        some = true;
        k = closing(w, z + 1, e);
      } else if (strchr("([{", w->w[k].k)) k = closing(w, k, e);
    }
  }
  return some;
}
static bool is_letter(Words *w, int i) { /* the variable at i was written as char c */
  for (int k = i - 1; k > 0; k--) if (same_word(w, k, word_at(w, i)) && sign(w, k - 1, 'a') && !same_word(w, k - 1, "return") && !same_word(w, k - 1, "in") && !same_word(w, k - 1, "else")) return same_word(w, k - 1, "char");
  return false;
}
static char *letters(Words *w) { /* char c='x';c++;: c=(char)(c+1);  for(char c='a';c<='z';c++){...}: over int, and c is made of it. 0: there is nothing like it */
  nhabits = 0;
  for (int i = 0; i + 8 < w->n; i++) if (same_word(w, i, "for") && sign(w, i + 1, '(') && same_word(w, i + 2, "char") && sign(w, i + 3, 'a') && sign(w, i + 4, '=')) {
    int c = closing(w, i + 1, w->n), one = find_sign(w, i + 5, c, ';'), two = one < c ? find_sign(w, one + 1, c, ';') : c;
    char *x = word_at(w, i + 3), *n = free_name(w, "code");
    if (two >= c || !same_word(w, one + 1, x) || !strchr("<>", w->w[one + 2].k)) continue;
    int from = one + 3 + sign(w, one + 3, '='), e = c + 1;
    if (sign(w, e, '{')) e = closing(w, e, w->n);
    else { if (same_word(w, e, "for") || same_word(w, e, "foreach") || same_word(w, e, "if") || same_word(w, e, "while")) continue; e = find_sign(w, e, w->n, ';'); }
    if (e >= w->n) continue;
    char *step = named_anew(part(w, two + 1, c), x, n);
    cut_words(w, i, c + 1, fmt("for(int %s=(int)(%s);%s%s(int)(%s);%s){char %s=(char)%s;", n, part(w, i + 5, one), n, part(w, one + 2, from), part(w, from, two), step, x, n));
    if (sign(w, c + 1, '{')) cut_words(w, c + 1, c + 2, "");
    else { Habit k = {w->w[e].to, w->w[e].to, "}"}; ADD(habits_, nhabits, k); }
    return with_habits(w->s);
  }
  for (int i = 1; i + 2 < w->n; i++) if (sign(w, i, 'a') && !of_it(w, i) && strchr("{};),", w->w[i - 1].k) && strchr("+-", w->w[i + 1].k) && is_letter(w, i)) {
    char *x = word_at(w, i);
    if ((pair(w, i + 1, "++") || pair(w, i + 1, "--")) && strchr(";)", w->w[i + 3].k)) { cut_words(w, i, i + 3, fmt("%s=(char)(%s%c1)", x, x, w->w[i + 1].k)); i += 2; }
    else if (sign(w, i + 2, '=') && !sign(w, i + 3, '=')) {
      int s = find_sign(w, i, w->n, ';');
      if (s < w->n) { cut_words(w, i, s, fmt("%s=(char)(%s%c(%s))", x, x, w->w[i + 1].k, part(w, i + 3, s))); i = s; }
    }
  }
  return with_habits(w->s);
}
static char *of_fixed(const char *text, const char *x, bool all) { /* Days.Length: Days.length()  Days.Contains(d): Days.contains(d). 0: it is nowhere */
  Buf b = {0};
  size_t n = strlen(x);
  bool any = false;
  put(&b, "");
  for (int i = 0; text[i];) {
    if (strncmp(text + i, x, n) || text[i + n] != '.' || !isupper((unsigned char)text[i + n + 1]) || (i && (name_sign(text[i - 1]) || text[i - 1] == '.'))) { put_n(&b, text + i++, 1); continue; }
    int a = i + (int)n + 1, e = a;
    while (name_sign(text[e])) e++;
    char *name = slice(text, a, e);
    bool many = eq(name, "Length") || eq(name, "Count");
    if ((text[e] != '(' && !many) || (!all && (text[e] == '(' || !many))) { put_n(&b, text + i++, 1); continue; }
    put(&b, fmt("%s.%s", x, many && text[e] != '(' ? "length()" : small_name(name)));
    any = true;
    i = e;
  }
  return any ? b.p : 0;
}
typedef struct { char *name, *names[12], *values[12]; int n; bool maker, bad; } LeftOut; /* int area(int w,int h=2): what a call may leave out */
static LeftOut *left_out;
static int nleft_out;
static bool defined_at(Words *w, int i, bool *maker) { /* is the name at i where a function, a constructor or a record begins? */
  static const char *const no[] = {"new", "return", "else", "in", "await", "def", "function", "fn", "func", "fun", "throw", "case", "when", "and", "or", "not", "is", "try", "yield", 0}, *const whose[] = {"public", "private", "protected", "internal", 0}, *const kinds[] = {"record", "struct", "class", 0};
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || i < 1) return false;
  int c = closing(w, i + 1, w->n);
  if (c >= w->n || !(sign(w, c + 1, '{') || sign(w, c + 1, ';') || sign(w, c + 1, ':') || pair(w, c + 1, "=>") || same_word(w, c + 1, "where"))) return false;
  *maker = in_words(w, i - 1, kinds);
  if (*maker) return true;
  if (strchr("{};", w->w[i - 1].k) || in_words(w, i - 1, whose)) { /* public Node(int v): only in class Node */
    if (sign(w, c + 1, ';')) return false;
    if (in_words(w, i, (const char *const[]){"if", "while", "for", "foreach", "switch", "catch", "using", "lock", 0})) return false;
    char *name = word_at(w, i);
    for (int k = 0; k < i; k++) if (same_word(w, k + 1, name) && in_words(w, k, kinds)) *maker = true;
    return *maker;
  }
  return (sign(w, i - 1, 'a') || sign(w, i - 1, ']') || sign(w, i - 1, '>') || sign(w, i - 1, '?')) && !in_words(w, i - 1, no) && !pair(w, i - 2, "=>");
}
static bool of_the_program(Words *w, int i);
static bool another_kind(Words *w, int i, int n) { /* DateTime.Parse(s) beside Csv.Parse(string s,char sep=','): the class said before the . has its own, and none with n values */
  if (!sign(w, i - 1, '.') || !sign(w, i - 2, 'a') || of_it(w, i - 2)) return false;
  int c = class_named(w, word_at(w, i - 2));
  if (c < 0) return false;
  int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
  bool own = false;
  for (int k = o + 1; k < z; k++) {
    bool maker = false;
    if (!same_word(w, k, word_at(w, i)) || !sign(w, k + 1, '(') || !defined_at(w, k, &maker)) continue;
    int e = closing(w, k + 1, w->n), m = 0;
    for (int q = k + 2; q < e; q = comma_between(w, q, e) + 1) m++;
    if (m == n) return false;
    own = true;
  }
  return own || find_sign(w, c, o, ':') >= o;
}
static char *filled_calls(char *text) { /* area(3): area(3,2). 0: nothing is left out */
  static const char *const theirs[] = {"Add", "Insert", "Remove", "Join", "Split", "Find", "Contains", "Push", "Pop", "Sort", "Format", "Append", "Write", "WriteLine", "Print", "Replace", "Count", "Max", "Min", "Sum", "Parse", "Trim", "PadLeft", "PadRight", "Substring", "IndexOf", "Range", "Round", "Log", "Pow", "Clear", "Select", "Where", "First", "Last", "Take", "Skip", 0};
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, filled_calls); continue; }
    bool maker = false;
    if (!sign(&w, i, 'a') || !sign(&w, i + 1, '(') || defined_at(&w, i, &maker)) continue;
    LeftOut *f = 0;
    for (int k = 0; k < nleft_out; k++) if (!left_out[k].bad && (same_word(&w, i, left_out[k].name) || (!f && !left_out[k].maker && eq(small_name(word_at(&w, i)), left_out[k].name))) && left_out[k].maker == same_word(&w, i - 1, "new")) f = &left_out[k];
    if (!f || (sign(&w, i - 1, '.') && !same_word(&w, i - 2, "this") && in_words(&w, i, theirs) && !of_the_program(&w, i))) continue;
    if (another_kind(&w, i, f->n)) continue;
    int c = closing(&w, i + 1, w.n), at = 0;
    char *given[12] = {0};
    bool well = c < w.n;
    for (int k = i + 2; k < c && well; at++) {
      int e = find_sign(&w, k, c, ','), slot = at;
      if (sign(&w, k, 'a') && sign(&w, k + 1, ':')) { for (slot = at; slot < f->n && !same_word(&w, k, f->names[slot]); slot++) {} k += 2; }
      if (slot >= f->n || slot < at || given[slot]) { well = false; break; }
      char *x = part(&w, k, e), *in = filled_calls(x);
      given[slot] = in ? in : x;
      at = slot;
      k = e + 1;
    }
    for (int k = 0; k < f->n && well; k++) if (!given[k]) { well = f->values[k] != 0; given[k] = f->values[k]; }
    if (!well) continue;
    put_n(&b, text + done, (size_t)(w.w[i + 1].to - done));
    for (int k = 0; k < f->n; k++) put(&b, fmt("%s%s", k ? ", " : "", given[k]));
    done = w.w[c].from;
    i = c;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *with_defaults(Words *w) { /* int area(int w,int h=2){...}: there are no default arguments, so each call says all of them. 0: there are none */
  nhabits = nleft_out = 0;
  bool any = false;
  for (int i = 1; i < w->n; i++) {
    bool maker = false;
    if (!defined_at(w, i, &maker)) continue;
    int c = closing(w, i + 1, w->n);
    LeftOut f = {word_at(w, i), {0}, {0}, 0, maker, false};
    int cuts[12][2];
    for (int k = i + 2; k < c; f.n++) {
      int e = comma_between(w, k, c), q = find_sign(w, k, e, '='), last = q < e ? q - 1 : e - 1;
      if (f.n == 12) { f.bad = true; break; }
      f.bad |= last <= k || !sign(w, last, 'a') || same_word(w, k, "this") || same_word(w, k, "params") || same_word(w, k, "out") || same_word(w, k, "ref");
      f.names[f.n] = word_at(w, last);
      cuts[f.n][0] = cuts[f.n][1] = 0;
      if (q < e) {
        int v = q + 1 + sign(w, q + 1, '-');
        bool path = sign(w, v, 'a') && (isupper((unsigned char)w->s[w->w[v].from]) || (sign(w, v + 1, '.') && in_words(w, v, (const char *const[]){"int", "long", "double", "string", "char", 0}))) && path_end(w, v) + 1 == e; /* =Mode.Fast, =int.MaxValue */
        bool tenth = v + 4 < e && same_word(w, v, "new") && same_word(w, v + 1, "Decimal") && sign(w, v + 2, '(') && closing(w, v + 2, e) == e - 1; /* decimal tax=0.2m */
        f.bad |= !(path || tenth || (v + 1 == e && ((strchr("0\"'", w->w[v].k) && w->s[w->w[v].from] != '$') || same_word(w, v, "true") || same_word(w, v, "false") || same_word(w, v, "null"))));
        f.values[f.n] = part(w, q + 1, e);
        cuts[f.n][0] = q;
        cuts[f.n][1] = e;
        any = true;
      }
      k = e + 1;
    }
    for (int k = 0; k < nleft_out; k++) if (eq(left_out[k].name, f.name) && left_out[k].maker == maker) { /* an override says it again, or not. another number of values: no way to know */
      bool same_ = left_out[k].n == f.n;
      for (int j = 0; j < f.n && same_; j++) { same_ = !left_out[k].values[j] || !f.values[j] || eq(left_out[k].values[j], f.values[j]); if (!f.values[j]) f.values[j] = left_out[k].values[j]; }
      if (!same_ || f.bad) left_out[k].bad = f.bad = true;
      else for (int j = 0; j < f.n; j++) left_out[k].values[j] = f.values[j];
    }
    ADD(left_out, nleft_out, f);
    if (!f.bad) for (int k = 0; k < f.n; k++) if (cuts[k][0]) { Habit h = {w->w[cuts[k][0] - 1].to, w->w[cuts[k][1] - 1].to, ""}; ADD(habits_, nhabits, h); }
  }
  if (!any || !nhabits) return 0;
  for (int k = 0; k < nleft_out; k++) if (left_out[k].bad) for (int j = 0; j < left_out[k].n; j++) if (left_out[k].values[j]) return 0;
  char *text = with_habits(w->s), *now = filled_calls(text);
  return now ? now : text;
}
static char *whole_tables(Words *w) { /* int[,] a: a.Length counts every cell, and foreach(var x in a) goes over every cell. 0: there is nothing like it */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    int name = -1, more = 0, e;
    if (sign(w, i, '[') && sign(w, i + 1, ',')) { for (e = i + 1; sign(w, e, ','); e++) more++; if (sign(w, e, ']') && sign(w, e + 1, 'a')) name = e + 1; }
    else if (sign(w, i, 'a') && sign(w, i + 1, '=') && same_word(w, i + 2, "new") && sign(w, i + 3, 'a') && sign(w, i + 4, '[') && !sign(w, i - 1, ']')) {
      e = closing(w, i + 4, w->n);
      for (int k = find_sign(w, i + 5, e, ','); k < e; k = find_sign(w, k + 1, e, ',')) more++;
      if (more && !sign(w, e + 1, '[')) name = i;
    }
    if (name < 0 || !more) continue;
    char *x = word_at(w, name), *cells = more == 1 ? ".flatten()" : more == 2 ? ".flatten().flatten()" : 0;
    if (!cells) continue;
    int from = 0, to = w->n, others = 0;
    for (int k = 1; k + 1 < w->n; k++) others += k != name && same_word(w, k, x) && ((sign(w, k - 1, ']') && !sign(w, k - 2, ',')) || (sign(w, k - 1, '>') && !pair(w, k - 2, "=>")) || (sign(w, k - 1, 'a') && !same_word(w, k - 1, "in") && !same_word(w, k - 1, "return")));
    if (others > (same_word(w, name - 1, "var") ? 1 : 0) || (others && !same_word(w, name - 1, "var"))) { /* another one has the name too: only where this one is */
      int deep = 0;
      for (from = name; from > 0; from--) { if (strchr("})", w->w[from].k)) deep++; if (strchr("{(", w->w[from].k) && deep-- == 0) break; }
      if (sign(w, from, '(')) { int c = closing(w, from, w->n); to = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : find_sign(w, c, w->n, ';'); }
      else to = closing(w, from, w->n);
    }
    size_t n = strlen(x);
    for (int k = from; k < to; k++) {
      int at = -1;
      if (same_word(w, k, x) && sign(w, k + 1, '.') && same_word(w, k + 2, "Length") && !sign(w, k + 3, '(')) at = w->w[k].to;
      if (same_word(w, k, x) && sign(w, k + 1, ')') && (same_word(w, k - 1, "in") || of_it(w, k))) { int p = of_it(w, k) ? path_start(w, k - 1) : k; if (p > 1 && same_word(w, p - 1, "in") && sign(w, p - 2, 'a')) at = w->w[k].to; } /* in a, in o.a */
      bool there = false;
      if (at >= 0) { for (int q = 0; q < nhabits; q++) there |= habits_[q].from == at; if (!there) { Habit h = {at, at, cells}; ADD(habits_, nhabits, h); } }
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') for (int c = w->w[k].from + 2; c + (int)n + 7 < w->w[k].to; c++) if (!strncmp(w->s + c, x, n) && !strncmp(w->s + c + n, ".Length", 7) && !name_sign(w->s[c - 1]) && !name_sign(w->s[c + n + 7])) {
        at = c + (int)n;
        there = false;
        for (int q = 0; q < nhabits; q++) there |= habits_[q].from == at;
        if (!there) { Habit h = {at, at, cells}; ADD(habits_, nhabits, h); }
      }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool real_word(Words *w, int i) { return same_word(w, i, "double") || same_word(w, i, "float") || same_word(w, i, "decimal"); }
static bool whole_number(Words *w, int i) { char *n = sign(w, i, '0') ? word_at(w, i) : ".."; return !strpbrk(n, ".xXeEbBfFdDmMuUlL_"); }
static bool says_real(Words *w, int a, int b) { /* 0.5*n, Math.Sqrt(n), 1.0*n: it is a float whatever n is */
  if (find_sign(w, a, b, '?') < b) return false;
  for (int i = a; i < b; i++) {
    if (sign(w, i, '(') && i > a && sign(w, i - 1, 'a')) i = closing(w, i, b);
    else if (i < b && sign(w, i, '0') && (strpbrk(word_at(w, i), ".") || (sign(w, i + 1, '.') && sign(w, i + 2, '0')))) return true;
  }
  return false;
}
static void as_real(Words *w, int a, int b) { /* 1: 1.0  n: 1.0*n  a+b: 1.0*(a+b) */
  if (a >= b || says_real(w, a, b) || (b - a > 3 && sign(w, b - 1, ')') && same_word(w, b - 3, "parse_float")) || (same_word(w, a, "1") && sign(w, a + 1, '.') && same_word(w, a + 2, "0") && sign(w, a + 3, '*'))) return;
  if (b == a + 1 + sign(w, a, '-') && whole_number(w, b - 1)) { cut_words(w, b - 1, b, fmt("%s.0", word_at(w, b - 1))); return; }
  if (sign(w, a, '"') || sign(w, a, '{') || same_word(w, a, "new") || same_word(w, a, "null") || same_word(w, a, "default") || (same_word(w, a, "double") && sign(w, a + 1, '.')) || (sign(w, a, '(') && real_word(w, a + 1) && sign(w, a + 2, ')'))) return;
  cut_words(w, a, b, fmt(has_signs(w, a, b) ? "1.0*(%s)" : "1.0*%s", part(w, a, b)));
}
static bool declared_as(Words *w, char *x, const char *type) { /* wherever it is declared, x is a type */
  bool any = false;
  for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, x) && !sign(w, k - 1, '.')) {
    if (same_word(w, k - 1, type)) any = true;
    else if (same_word(w, k - 1, "var") || sign(w, k - 1, ']') || (sign(w, k - 1, '>') && !pair(w, k - 2, "=>")) || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "not", "and", "or", "new", "case", "when", "else", "await", "yield", 0}))) return false;
  }
  return any;
}
static bool is_a_char(Words *w, int a, int b) { /* 'a'  c of char c or of foreach(var c in name)  name[i] of string name */
  if (b == a + 1 && sign(w, a, '\'')) return true;
  if (!sign(w, a, 'a')) return false;
  if (b > a + 2 && sign(w, a + 1, '[') && closing(w, a + 1, b) == b - 1 && !pair(w, b - 2, "..") && !strstr(part(w, a + 1, b), "..")) return declared_as(w, word_at(w, a), "string");
  if (b != a + 1) return false;
  if (declared_as(w, word_at(w, a), "char")) return true;
  bool all_ = false;
  for (int k = 1; k + 2 < w->n; k++) if (same_word(w, k, word_at(w, a)) && same_word(w, k - 1, "var")) { if (!same_word(w, k + 1, "in") || !sign(w, k + 2, 'a') || !sign(w, k + 3, ')') || !declared_as(w, word_at(w, k + 2), "string")) return false; all_ = true; }
  return all_;
}
static void as_codes(Words *w, int i) { /* new List<int>() at i, and then codes.Add('a'): 97 goes in */
  static const char *const puts_[] = {"Add", "Push", "Enqueue", "AddLast", "AddFirst", 0};
  int t = type_end(w, i + 1, w->n), n = i - 1, o, deep = 0;
  if (t != i + 5 || !sign(w, i + 2, '<') || !(same_word(w, i + 3, "int") || same_word(w, i + 3, "long")) || !sign(w, n, '=') || !sign(w, n - 1, 'a')) return;
  char *x = word_at(w, n - 1);
  for (o = n - 1; o > 0; o--) { if (sign(w, o, '}')) deep++; if (sign(w, o, '{') && deep-- == 0) break; }
  for (int k = t, end = sign(w, o, '{') ? closing(w, o, w->n) : w->n; k + 3 < end; k++) if (same_word(w, k, x) && sign(w, k + 1, '.') && in_words(w, k + 2, puts_) && sign(w, k + 3, '(')) {
    int c = closing(w, k + 3, end);
    if (c < end && is_a_char(w, k + 4, c)) cut_words(w, k + 4, c, fmt("(int)%s", part(w, k + 4, c)));
  }
}
static char *said_real(Words *w) { /* var xs=new List<double>(): List<double> xs=...  double x=0;x=1;: x=1.0  new Dictionary<string,double>{["a"]=1}: 1.0. the word double goes later, and 1/2 is 0. 0: there is nothing like it */
  nhabits = 0;
  for (int i = 0; i + 2 < w->n; i++) {
    bool begins = i == 0 || strchr("{};", w->w[i - 1].k);
    if (same_word(w, i, "new")) { /* what a Dictionary or a list holds from the beginning */
      as_codes(w, i);
      int t = type_end(w, i + 1, w->n), o = sign(w, t, '(') && sign(w, t + 1, ')') ? t + 2 : t, last = t - 1;
      while (last > i + 1 && strchr(">]?[", w->w[last].k)) last--;
      if (t > i + 1 && sign(w, o, '{') && real_word(w, last) && closing(w, o, w->n) < w->n && (sign(w, t - 1, '>') ? !sign(w, t - 2, '>') && !sign(w, t - 2, ']') : sign(w, t - 1, ']') && !sign(w, t - 3, ']') && !sign(w, t - 2, ','))) {
        int c = closing(w, o, w->n);
        for (int k = o + 1; k < c;) {
          int e = find_sign(w, k, c, ','), v = k;
          if (sign(w, k, '[')) { v = closing(w, k, e); v = sign(w, v + 1, '=') ? v + 2 : e; }
          else if (sign(w, k, '{')) { int z = closing(w, k, c + 1); v = find_sign(w, k + 1, z, ',') + 1; if (v < z) as_real(w, v, z); v = e; }
          else if (!same_word(w, i + 1, "Dictionary") && !(e == k + 1 + sign(w, k, '-') && whole_number(w, e - 1))) v = e; /* the type of the list says the rest */
          if (v < e) as_real(w, v, e);
          k = e + 1;
        }
      }
    }
    if (!begins) continue;
    int name = i + 1;
    if (same_word(w, i, "var") && sign(w, name, 'a') && sign(w, name + 1, '=') && same_word(w, name + 2, "new")) {
      int t = type_end(w, name + 3, w->n);
      bool real_ = false;
      for (int k = name + 3; k < t; k++) real_ |= real_word(w, k);
      if (real_ && t > name + 4 && (sign(w, t, '(') || sign(w, t, '{'))) cut_words(w, i, i + 1, part(w, name + 3, t));
      continue;
    }
    bool said = real_word(w, i) && sign(w, name, 'a') && (sign(w, name + 1, '=') || sign(w, name + 1, ';') || sign(w, name + 1, ',')), var = (same_word(w, i, "var") || same_word(w, i, "let")) && sign(w, name, 'a') && sign(w, name + 1, '=') && sign(w, name + 2 + sign(w, name + 2, '-'), '0');
    if (!said && !var) continue;
    int stop = find_sign(w, i, w->n, ';'), o = i - 1, deep = 0;
    if (!said && !says_real(w, name + 2, stop)) continue;
    for (; o > 0; o--) { if (sign(w, o, '}')) deep++; if (sign(w, o, '{') && deep-- == 0) break; }
    if (o < 1 || !(sign(w, o - 1, ')') || pair(w, o - 2, "=>") || same_word(w, o - 1, "else"))) continue; /* a field keeps its type */
    int over = closing(w, o, w->n);
    for (int k = name; k < stop; k = find_sign(w, k, stop, ',') + 1) {
      if (!sign(w, k, 'a') || !(sign(w, k + 1, '=') || sign(w, k + 1, ',') || k + 1 == stop)) break;
      char *x = word_at(w, k);
      if (sign(w, k + 1, '=') && (k != name || (said && find_sign(w, k, stop, '?') < stop))) as_real(w, k + 2, find_sign(w, k, stop, ','));
      for (int j = stop; j < over; j++) if (same_word(w, j, x) && sign(w, j + 1, '=') && !pair(w, j + 1, "==") && !pair(w, j + 1, "=>") && strchr("{};)", w->w[j - 1].k)) as_real(w, j + 2, find_sign(w, j, w->n, ';'));
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *builders_[32];
static int nbuilders_;
static bool builders_bad;
static bool is_builder(Words *w, int i) { for (int k = 0; k < nbuilders_; k++) if (same_word(w, i, builders_[k])) return true; return false; }
static char *piled_up(char *text) { /* out.Append(x).Append(',');: out.Add($"{x},");  out.ToString(): string.Join("",out). 0: nothing of it is here */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  bool hole = text[0] != ' ' || text[1] != '\n'; /* the whole file begins with " \n" */
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, piled_up); continue; }
    if (same_word(&w, i, "StringBuilder")) {
      int c = sign(&w, i + 1, '(') ? closing(&w, i + 1, w.n) : 0;
      char *in = c > i + 2 && !(c == i + 3 && sign(&w, i + 2, '0')) ? part(&w, i + 2, c) : "";
      put_n(&b, text + done, (size_t)(w.w[i].from - done));
      put(&b, !c ? "List<string>" : *in ? fmt("List<string>{%s}", in) : "List<string>()");
      done = w.w[c ? c : i].to;
      if (c) i = c;
      continue;
    }
    if (!is_builder(&w, i) || (sign(&w, i - 1, '.') && !same_word(&w, i - 2, "this")) || same_word(&w, i - 1, "StringBuilder") || (sign(&w, i + 1, '=') && !pair(&w, i + 1, "=="))) continue;
    int a = i - 2 * sign(&w, i - 1, '.');
    char *of = part(&w, a, i + 1), *all = fmt("string.Join(\"\",%s)", of);
    if (!sign(&w, i + 1, '.')) {
      bool alone = hole && a == 0 && i + 1 == w.n, shown = sign(&w, a - 1, '(') && sign(&w, i + 1, ')') && (same_word(&w, a - 2, "WriteLine") || same_word(&w, a - 2, "Write"));
      if (sign(&w, i + 1, '[')) { builders_bad = true; return 0; }
      if (alone || shown) { put_n(&b, text + done, (size_t)(w.w[a].from - done)); put(&b, all); done = w.w[i].to; }
      continue;
    }
    if (same_word(&w, i + 2, "ToString") && sign(&w, i + 3, '(') && sign(&w, i + 4, ')')) { put_n(&b, text + done, (size_t)(w.w[a].from - done)); put(&b, all); done = w.w[i + 4].to; i += 4; continue; }
    if (same_word(&w, i + 2, "Length")) {
      if ((sign(&w, i + 3, '=') && !pair(&w, i + 3, "==")) || (i + 4 < w.n && strchr("+-*/", w.w[i + 3].k) && (sign(&w, i + 4, '=') || w.w[i + 4].k == w.w[i + 3].k))) { builders_bad = true; return 0; }
      put_n(&b, text + done, (size_t)(w.w[a].from - done));
      put(&b, fmt("%s.Length", all));
      done = w.w[i + 2].to;
      i += 2;
      continue;
    }
    if (same_word(&w, i + 2, "Clear")) { i += 2; continue; }
    Buf more = {0};
    int k = i + 1;
    bool one = false;
    char *only_ = 0;
    put(&more, "");
    while (sign(&w, k, '.') && (same_word(&w, k + 1, "Append") || same_word(&w, k + 1, "AppendLine")) && sign(&w, k + 2, '(')) {
      int c = closing(&w, k + 2, w.n), z = c < w.n ? find_sign(&w, k + 3, c, ',') : 0;
      if (c >= w.n) break;
      char *x = part(&w, k + 3, z), *in = z > k + 3 ? piled_up(x) : 0;
      if (z == k + 4 && is_builder(&w, k + 3)) in = fmt("string.Join(\"\",%s)", x);
      if (in) x = in;
      if (z < c) x = fmt("new string(%s,%s)", x, part(&w, z + 1, c));
      one = !more.n;
      only_ = z == k + 4 && z == c && sign(&w, k + 3, '"') && same_word(&w, k + 1, "Append") ? x : 0;
      if (*x) { bool plain = z == k + 4 && z == c && sign(&w, k + 3, '"') && x[0] == '"' && !strpbrk(x, "{}"); put(&more, plain ? slice(x, 1, (int)strlen(x) - 1) : strpbrk(x, "?:") && x[0] != '"' ? fmt("{(%s)}", x) : fmt("{%s}", x)); }
      if (same_word(&w, k + 1, "AppendLine")) put(&more, "\\n");
      k = c + 1;
    }
    if (k == i + 1 || !(sign(&w, k, ';') || sign(&w, k, ')') || k == w.n)) { builders_bad = true; return 0; }
    put_n(&b, text + done, (size_t)(w.w[a].from - done));
    put(&b, one && only_ ? fmt("%s.Add(%s)", of, only_) : fmt("%s.Add($\"%s\")", of, more.p));
    done = w.w[k - 1].to;
    i = k - 1;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *shared_builders(Words *w) { /* a StringBuilder that is a field or a parameter: several write to it, so it is a list of texts. one inside of a function is a text: built_text. 0: there is none */
  bool shared = false;
  nbuilders_ = 0;
  builders_bad = false;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "StringBuilder")) {
    char *name = 0;
    if (same_word(w, i - 1, "new")) { if (sign(w, i - 2, '=') && sign(w, i - 3, 'a')) name = word_at(w, i - 3); }
    else if (sign(w, i + 1, 'a')) {
      int o = i, deep = 0;
      name = word_at(w, i + 1);
      for (; o > 0; o--) { if (strchr("})", w->w[o].k)) deep++; if (strchr("{(", w->w[o].k) && deep-- == 0) break; }
      if (sign(w, i + 2, '(')) { shared = true; name = 0; }
      else if (sign(w, o, '(')) shared = true;
      else { int k = o - 1; while (k > 0 && !strchr("{};", w->w[k].k)) { shared |= same_word(w, k, "class") || same_word(w, k, "struct"); k--; } shared |= same_word(w, 0, "class") && k == 0; }
    }
    if (name && nbuilders_ < 32) builders_[nbuilders_++] = name;
  }
  if (!shared) return 0;
  for (int k = 0; k < nbuilders_; k++) for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, builders_[k]) && (sign(w, i - 1, ']') || (sign(w, i - 1, '>') && !pair(w, i - 2, "=>")) || (sign(w, i - 1, 'a') && !same_word(w, i - 1, "StringBuilder") && !in_words(w, i - 1, (const char *const[]){"return", "in", "else", "is", "not", "case", "when", 0}) && !(same_word(w, i - 1, "var") && sign(w, i + 1, '='))))) return 0;
  char *now = piled_up(fmt(" \n%s", w->s));
  return builders_bad || !now ? 0 : now + 2;
}
static bool of_that(Words *w, int k, const char *C) { int a = value_start(w, k - 1); char *T = a < 0 ? 0 : guess(w, a, k - 1); return T && eq(no_ask(T), C); } /* the x of an object of class C */
static char *from_the_top(Words *w) { /* foreach(var x in stack), string.Join(",",stack), stack.ToArray(): a Stack of C# gives the last one first. and its Peek() is the last one, also of a field. 0: there is nothing like it */
  static const char *const all_[] = {"ToArray", "ToList", "Select", "Where", "First", "FirstOrDefault", "Last", "LastOrDefault", "Take", "Skip", "TakeWhile", "SkipWhile", "ElementAt", "Reverse", "Aggregate", "Zip", "SelectMany", "OrderBy", "OrderByDescending", "GroupBy", "Distinct", "Concat", 0};
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    bool stack = same_word(w, i, "Stack");
    if (!(stack || same_word(w, i, "Queue")) || !sign(w, i + 1, '<')) continue;
    int t = type_end(w, i, w->n), name = -1, from, to, deep = 0;
    if (sign(w, t, '?')) t++;
    if (t <= i || t >= w->n || sign(w, t - 1, ']')) continue;
    if (same_word(w, i - 1, "new")) { if (sign(w, i - 2, '=') && sign(w, i - 3, 'a') && same_word(w, i - 4, "var")) name = i - 3; }
    else if (sign(w, t, 'a') && (sign(w, t + 1, '=') || sign(w, t + 1, ';') || sign(w, t + 1, ',') || sign(w, t + 1, ')'))) name = t;
    if (name < 0) continue;
    for (from = name; from > 0; from--) { if (strchr("})", w->w[from].k)) deep++; if (strchr("{(", w->w[from].k) && deep-- == 0) break; }
    if (sign(w, from, '(')) { int c = closing(w, from, w->n); to = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : find_sign(w, c, w->n, ';'); }
    else to = sign(w, from, '{') ? closing(w, from, w->n) : w->n;
    char *x = word_at(w, name);
    size_t n = strlen(x);
    char *field = sign(w, from, '{') && class_around(w, name) && find_sign(w, class_named(w, class_around(w, name)) < 0 ? 0 : class_named(w, class_around(w, name)), w->n, '{') == from ? class_around(w, name) : 0;
    for (int k = field ? 0 : from; k < (field ? w->n : to); k++) {
      if (field && (k < from || k >= to) && !(same_word(w, k, x) && of_it(w, k))) continue; /* owner.stack, everywhere else */
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { /* $"{stack.Peek()} {string.Join(",",stack)}" */
        int deep_ = 0;
        for (int c = w->w[k].from + 2; c + (int)n < w->w[k].to; c++) {
          deep_ += w->s[c] == '{' ? 1 : w->s[c] == '}' ? -1 : 0;
          if (deep_ < 1 || strncmp(w->s + c, x, n) || name_sign(w->s[c - 1]) || w->s[c - 1] == '"') continue;
          int e = c + (int)n, z = e + 1;
          if (!strncmp(w->s + e, ".Peek()", 7)) { Habit h = {e, e + 7, stack ? "[^1]" : "[0]"}; ADD(habits_, nhabits, h); continue; }
          if (!stack) continue;
          while (name_sign(w->s[z])) z++;
          int back = c - 1;
          while (w->s[back] == ' ') back--;
          bool joined = w->s[e] == ')' && (w->s[back] == ',' || (w->s[back] == '(' && (w->s[back - 1] == '>' || (back > 6 && !strncmp(w->s + back - 6, "Concat", 6))))), some = false;
          if (w->s[e] == '.' && w->s[z] == '(') { char *f = slice(w->s, e + 1, z); for (int q = 0; all_[q]; q++) some |= eq(all_[q], f); }
          if (joined || some) { Habit h = {e, e, ".toReversed()"}; ADD(habits_, nhabits, h); }
        }
        continue;
      }
      if (!same_word(w, k, x) || k == name || (sign(w, k - 1, '.') && !same_word(w, k - 2, "this") && !(field && of_that(w, k, field)))) continue;
      if (sign(w, k + 1, '.') && same_word(w, k + 2, "Peek") && sign(w, k + 3, '(') && sign(w, k + 4, ')')) { cut_words(w, k + 1, k + 5, stack ? "[^1]" : "[0]"); k += 4; continue; }
      if (!stack) continue;
      int first = sign(w, k - 1, '.') && !same_word(w, k - 2, "this") ? value_start(w, k - 1) : k - 2 * sign(w, k - 1, '.');
      bool gone = sign(w, k + 1, '.') && in_words(w, k + 2, all_) && sign(w, k + 3, '('), over = sign(w, k + 1, ')') && same_word(w, first - 1, "in"), made = sign(w, k + 1, ')') && sign(w, first - 1, '(') && sign(w, first - 2, '>');
      bool joined = false;
      if (sign(w, k + 1, ')') && sign(w, first - 1, ',')) { int o = first - 1, d = 0; for (; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && d-- == 0) break; } joined = same_word(w, o - 1, "Join") || same_word(w, o - 1, "Concat") || same_word(w, o - 1, "InsertRange") || same_word(w, o - 1, "Zip"); }
      if (sign(w, k + 1, ')') && sign(w, first - 1, '(')) joined |= in_words(w, first - 2, (const char *const[]){"Concat", "AddRange", "SequenceEqual", "Zip", "Union", "Except", "Intersect", 0}); /* string.Concat(stack) */
      if (gone || over || made || joined) { Habit h = {w->w[k].to, w->w[k].to, ".toReversed()"}; ADD(habits_, nhabits, h); }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *const_old, *const_new, *const_of;
static int const_open, const_close; /* the words of its class */
static bool const_deep, const_in; /* inside of a text, that stands in the class or not */
static char *constant_uses(char *text) { /* Bad, Parser.Bad and this.Bad: BAD, Parser.BAD */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') {
      bool deep = const_deep, in = const_in;
      if (!deep) const_in = i > const_open && i < const_close;
      const_deep = true;
      inner_anew(text, w.w[i].from, &b, &done, constant_uses);
      const_deep = deep;
      const_in = in;
      continue;
    }
    if (!same_word(&w, i, const_old) || (sign(&w, i - 1, '.') && !same_word(&w, i - 2, const_of) && !same_word(&w, i - 2, "this"))) continue;
    if (!of_it(&w, i) && !(const_deep ? const_in : i > const_open && i < const_close)) continue;
    put_n(&b, text + done, (size_t)(w.w[same_word(&w, i - 2, "this") && sign(&w, i - 1, '.') ? i - 2 : i].from - done));
    put(&b, const_new);
    done = w.w[i].to;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *named_constants(Words *w) { /* class Parser{const int NotFound=-1;...}: const int NOT_FOUND=-1; or it would be a field of each Parser. 0: there is none */
  for (int i = 1; i + 4 < w->n; i++) {
    bool fixed_ = same_word(w, i, "static") && same_word(w, i + 1, "readonly");
    if (!(same_word(w, i, "const") || fixed_) || !(strchr("{};", w->w[i - 1].k) || in_words(w, i - 1, (const char *const[]){"public", "private", "internal", "protected", "static", 0}))) continue;
    int a = i + 1 + fixed_, name = type_end(w, a, w->n), open = i - 1, k;
    if (name <= a || !sign(w, name, 'a') || !sign(w, name + 1, '=') || !in_words(w, a, (const char *const[]){"int", "long", "string", "double", "char", "bool", "float", 0}) || name != a + 1) continue;
    char *x = word_at(w, name);
    bool small = false, holds = false, other = false;
    for (char *c = x; *c; c++) small |= islower((unsigned char)*c) != 0;
    if (!small || !isupper((unsigned char)*x)) continue;
    for (int deep = 0; open > 0; open--) { if (sign(w, open, '}')) deep++; if (sign(w, open, '{') && deep-- == 0) break; }
    for (k = open - 1; k >= 0 && !strchr("{};)", w->w[k].k); k--) if (same_word(w, k, "class") || same_word(w, k, "struct")) { holds = true; break; }
    if (!holds || same_word(w, k + 1, "Program")) continue;
    int close = closing(w, open, w->n);
    for (k = open; k < close; k++) if (same_word(w, k, "Main") && sign(w, k + 1, '(')) holds = false;
    Buf up = {0};
    put(&up, "");
    for (char *c = x; *c; c++) { if (c > x && isupper((unsigned char)*c) && (islower((unsigned char)c[-1]) || (c[1] && islower((unsigned char)c[1])))) put(&up, "_"); put(&up, fmt("%c", toupper((unsigned char)*c))); }
    const_old = x;
    const_new = up.p;
    for (k = open - 1; k > 0 && !same_word(w, k, "class") && !same_word(w, k, "struct"); k--) {}
    const_of = word_at(w, k + 1);
    for (k = 1; k < w->n; k++) { /* something else with this name, or with the new one: it stays */
      other |= same_word(w, k, const_new);
      if (k != name && k > open && k < close && same_word(w, k, x)) other |= (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "case", "else", "in", "is", "and", "or", "not", 0})) || (sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>"));
    }
    if (!holds || other) continue;
    const_open = open;
    const_close = close;
    const_deep = const_in = false;
    char *now = constant_uses(w->s);
    if (now) return now;
  }
  return 0;
}
static char *ordered_by_one(Words *w) { /* nodes.Sort((a,b)=>{...}); where what decides is no list of keys: class Node gets int CompareTo(Node b){...}, and nodes.Sort(); asks it. 0: there is nothing like it */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Sort") || !of_it(w, i) || !sign(w, i + 1, '(') || sign(w, i + 2, ')') || !sign(w, i - 2, 'a')) continue;
    int c = closing(w, i + 1, w->n), from = 0, to = 0;
    char *type = 0, *a = 0, *b = 0, *keys[6], *has = 0;
    bool named = c == i + 3 && sign(w, i + 2, 'a');
    if (c >= w->n) continue;
    if (named) for (int k = 1; k + 7 < w->n && !type; k++) {
      if (!same_word(w, k, word_at(w, i + 2)) || !same_word(w, k - 1, "int") || !sign(w, k + 1, '(')) continue;
      int z = closing(w, k + 1, w->n);
      if (z != k + 7 || !same_word(w, k + 2, word_at(w, k + 5))) break; /* (Card a,Card b) */
      if (!word_in(w, header_start(w, k), k, "static") && class_around(w, k)) break; /* a function of another object */
      type = word_at(w, k + 2);
      a = word_at(w, k + 3);
      b = word_at(w, k + 6);
      from = z + 1;
      to = sign(w, from, '{') ? closing(w, from, w->n) + 1 : pair(w, from, "=>") ? find_sign(w, from, w->n, ';') : w->n;
      if (pair(w, from, "=>")) from += 2;
    }
    if (!named && sign(w, i + 2, '(') && closing(w, i + 2, c) == i + 6 && pair(w, i + 7, "=>")) {
      a = word_at(w, i + 3);
      b = word_at(w, i + 5);
      from = i + 9;
      to = c;
      char *x = word_at(w, i - 2);
      for (int k = 0; k + 5 < w->n; k++) if (same_word(w, k, "List") && sign(w, k + 1, '<') && sign(w, k + 2, 'a') && sign(w, k + 3, '>') && (same_word(w, k + 4, x) || (same_word(w, k - 1, "new") && sign(w, k - 2, '=') && same_word(w, k - 3, x)))) {
        if (type && !same_word(w, k + 2, type)) { type = 0; break; }
        type = word_at(w, k + 2);
      }
    }
    if (!type && !named && a) type = things_in(w, i - 2, i - 1);
    if (!type || to >= w->n || from >= to || keys_of_two(w, a, b, from, to, keys, 0) > 0) continue;
    bool outer = false; /* (x,y)=>order.Compare(x,y): a function of the struct does not see order */
    for (int q = from; q < to && !outer && !named; q++) {
      if (sign(w, q, 'a') && !of_it(w, q) && sign(w, q + 1, '(') && isupper((unsigned char)*word_at(w, q))) for (int k = 1; k + 1 < w->n; k++) /* a function of another object */
        if (same_word(w, k, word_at(w, q)) && !of_it(w, k) && sign(w, k + 1, '(') && (sign(w, k - 1, 'a') || shuts_type(w, k - 1)) && !in_words(w, k - 1, (const char *const[]){"return", "new", "in", "is", "and", "or", "not", "else", 0}) && !word_in(w, header_start(w, k), k, "static") && class_around(w, k)) outer = true;
      if (!sign(w, q, 'a') || of_it(w, q) || sign(w, q + 1, '(') || same_word(w, q, a) || same_word(w, q, b) || !of_name(w, q)) continue;
      bool here = false;
      for (int k = from; k <= q && !here; k++) here = same_word(w, k, word_at(w, q)) && (sign(w, k - 1, 'a') || (sign(w, k - 1, '>') && !pair(w, k - 2, "=>")) || sign(w, k - 1, ']')) && !in_words(w, k - 1, (const char *const[]){"return", "is", "in", "and", "or", "not", "else", 0});
      outer = !here;
    }
    if (outer) continue;
    for (int k = 0; k + 2 < w->n; k++) if ((same_word(w, k, "class") || same_word(w, k, "struct")) && same_word(w, k + 1, type) && !sign(w, k - 1, 'a') + in_words(w, k - 1, (const char *const[]){"public", "internal", "sealed", 0})) {
      int o = find_sign(w, k, w->n, '{'), e = o < w->n ? closing(w, o, w->n) : w->n;
      bool taken = e >= w->n || o != k + 2;
      for (int j = o; j < e && !taken; j++) { /* it has an order, or something that has the name of what stands in the body */
        taken |= same_word(w, j, "CompareTo") || same_word(w, j, "Compare");
        if (sign(w, j, 'a')) for (int q = from; q < to && !taken && !named; q++) taken |= sign(w, q, 'a') && !sign(w, q - 1, '.') && !same_word(w, q, a) && !same_word(w, q, b) && !in_words(w, q, (const char *const[]){"int", "string", "if", "return", "else", "for", "var", "new", "Math", "double", "bool", "char", 0}) && eq(small_name(word_at(w, q)), small_name(word_at(w, j)));
        if (named) taken |= same_word(w, j, word_at(w, i + 2));
      }
      if (taken) break;
      char *by = named && eq(small_name(word_at(w, i + 2)), "compare") ? free_name(w, "CompareBoth") : 0; /* static int Compare(Route a,Route b): the struct has a compare then */
      has = named ? fmt(" public int CompareTo(%s other) { return %s(this, other); }", type, by ? by : word_at(w, i + 2)) : sign(w, from, '{') ? fmt(" public int CompareTo(%s %s) { %s %s = this; %s", type, b, type, a, part(w, from + 1, to)) : fmt(" public int CompareTo(%s %s) { %s %s = this; return %s; }", type, b, type, a, part(w, from, to));
      nhabits = 0;
      cut_words(w, i + 2, c, "");
      if (by) for (int q = 0; q < w->n; q++) if (same_word(w, q, word_at(w, i + 2)) && !of_it(w, q) && (q < i + 2 || q >= c)) cut_words(w, q, q + 1, by);
      Habit h = {w->w[o].to, w->w[o].to, has};
      ADD(habits_, nhabits, h);
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *many_name, *many_type;
static int many_before; /* how many parameters stand in front of it */
static bool many_bad, many_static;
static char *many_only; /* two classes have one: only J.List(...) is meant */
static char *many_calls(char *text) { /* total("a",1,2) of int total(string name,params int[] xs): total("a",new int[]{1,2}) */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, many_calls); continue; }
    if (same_word(&w, i, "params") && i > 1 && same_word(&w, i + 1, many_type)) {
      int o = i - 1;
      for (int deep = 0; o > 0; o--) { if (strchr(")>", w.w[o].k)) deep++; if (sign(&w, o, '<')) deep--; if (sign(&w, o, '(') && deep-- == 0) break; }
      if (!same_word(&w, o - 1, many_name)) continue;
      put_n(&b, text + done, (size_t)(w.w[i].from - done)); done = w.w[i + 1 < w.n ? i + 1 : i].from; continue; }
    if (!same_word(&w, i, many_name)) continue;
    if (many_only && !(sign(&w, i - 1, '.') && same_word(&w, i - 2, many_only))) continue;
    if (sign(&w, i - 1, '.')) { /* xs.Sum() is of the library, Tools.Sum(1,2) is this one */
      bool type = sign(&w, i - 2, 'a') && isupper((unsigned char)*word_at(&w, i - 2)) && !in_words(&w, i - 2, (const char *const[]){"String", "Console", "Math", "Enumerable", "Array", "File", "Path", 0});
      if (many_static ? !type : same_word(&w, i - 2, "string") || (!type && !sign(&w, i - 2, 'a') && !same_word(&w, i - 2, "this"))) continue;
      if (!many_static && in_words(&w, i, (const char *const[]){"Sum", "Max", "Min", "Contains", "Concat", "Add", "Any", "All", "Count", "Union", 0})) { many_bad = true; return 0; }
    }
    if (!sign(&w, i + 1, '(')) { many_bad = true; continue; } /* the function itself is handed on */
    int c = closing(&w, i + 1, w.n), at = i + 2, n = 0;
    if (c >= w.n) { many_bad = true; return 0; }
    if (i && (sign(&w, i - 1, 'a') || strchr("]>", w.w[i - 1].k)) && !in_words(&w, i - 1, (const char *const[]){"return", "in", "else", "await", "and", "or", "not", 0}) && !pair(&w, i - 2, "=>")) continue; /* where it is written */
    while (n < many_before && at < c) { at = find_sign(&w, at, c, ',') + 1; n++; }
    if (at > c) at = c;
    if (n < many_before) { many_bad = true; return 0; }
    if (at < c && find_sign(&w, at, c, ',') >= c) { /* one: it may be the whole list */
      int e = path_end(&w, at);
      bool single = w.w[at].k == '0' || w.w[at].k == '"' || w.w[at].k == '\'' || w.w[at].k == '-' || (same_word(&w, at, "new") && sign(&w, at + 1, 'a') && sign(&w, at + 2, '(') && closing(&w, at + 2, w.n) == c - 1);
      if (!single) {
        bool list = same_word(&w, at, "new") && (sign(&w, at + 1, '[') || sign(&w, at + 2, '['));
        char *T = list ? 0 : guess(&w, at, c);
        if (T) T = no_ask(close_up(T));
        if (T && eq(T, fmt("%s[]", many_type))) list = true; /* J.List(all.ToArray()) */
        if (T && !list && eq(T, many_type)) goto one_;
        if (!list) many_bad = true;
        (void)e;
        continue;
      }
    }
  one_:;
    char *in = at < c ? part(&w, at, c) : "", *more = at < c ? many_calls(fmt("%s", in)) : 0;
    put_n(&b, text + done, (size_t)(w.w[at < c ? at : c].from - done));
    put(&b, at < c ? fmt("new %s[] { %s }", many_type, more ? more : in) : fmt("%snew %s[0]", many_before ? ", " : "", many_type));
    done = w.w[c].from;
    i = c;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *many_given(Words *w) { /* int total(params int[] xs). 0: there is none, or a call of it is not clear */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "params") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '[') || !sign(w, i + 3, ']') || !sign(w, i + 4, 'a') || !sign(w, i + 5, ')')) continue;
    int o = i - 1, deep = 0, others = 0;
    for (; o > 0; o--) { if (strchr(")>", w->w[o].k)) deep++; if (sign(w, o, '<')) deep--; if (sign(w, o, '(') && deep-- == 0) break; }
    if (o < 1 || !sign(w, o - 1, 'a')) continue;
    many_name = word_at(w, o - 1);
    many_type = word_at(w, i + 1);
    many_before = 0;
    for (int k = o + 1; k < i; k++) if (sign(w, k, '<')) { while (k < i && !sign(w, k, '>')) k++; } else many_before += sign(w, k, ',');
    for (int k = 1; k + 1 < w->n; k++) others += same_word(w, k, many_name) && sign(w, k + 1, '(') && (sign(w, k - 1, ']') || (sign(w, k - 1, '>') && !pair(w, k - 2, "=>")) || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "new", "await", 0})));
    many_static = false;
    for (int k = o - 2; k > 0 && !strchr("{};", w->w[k].k); k--) many_static |= same_word(w, k, "static");
    many_only = 0;
    if (others != 1) { /* there is another one with this name: in another class? */
      char *C = class_around(w, o - 1);
      bool bare = false;
      int own = 0;
      for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, many_name) && sign(w, k + 1, '(') && !of_it(w, k) && class_around(w, k) && C && eq(class_around(w, k), C)) { own++; bare |= !(sign(w, k - 1, 'a') || strchr("]>", w->w[k - 1].k)) || in_words(w, k - 1, (const char *const[]){"return", "in", "else", "await", 0}); }
      if (!many_static || !C || bare || own != 1) continue;
      many_only = C;
    }
    many_bad = false;
    char *now = many_calls(w->s);
    if (now && !many_bad) return now;
  }
  return 0;
}
static char *last_one(char *text) { /* xs.Last(x=>x>3): xs.Where(x=>x>3).Last() */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, last_one); continue; }
    if (!sign(&w, i, '.') || !(same_word(&w, i + 1, "Last") || same_word(&w, i + 1, "LastOrDefault")) || !sign(&w, i + 2, '(') || !sign(&w, i + 3, 'a') || !pair(&w, i + 4, "=>")) continue;
    int c = closing(&w, i + 2, w.n);
    if (c >= w.n) continue;
    char *in = part(&w, i + 3, c), *more = last_one(fmt("%s", in));
    put_n(&b, text + done, (size_t)(w.w[i].from - done));
    put(&b, fmt(".Where(%s).%s()", more ? more : in, word_at(&w, i + 1)));
    done = w.w[c].to;
    i = c;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *no_notes(Words *w) { /* [Flags] enum, [Obsolete("x")], [Serializable]: they say something to other tools and change nothing here. [DllImport] and what is not known stay, and are refused */
  static const char *const known_[] = {"Flags", "FlagsAttribute", "Obsolete", "Serializable", "MethodImpl", "DebuggerDisplay", "SuppressMessage", "Pure", "ExcludeFromCodeCoverage", 0};
  nhabits = 0;
  for (int i = 0; i + 2 < w->n; i++) {
    if (!sign(w, i, '[') || !in_words(w, i + 1, known_) || (i && !strchr("{};]", w->w[i - 1].k))) continue;
    int e = sign(w, i + 2, '(') ? closing(w, i + 2, w->n) + 1 : i + 2;
    if (e + 1 < w->n && sign(w, e, ']') && sign(w, e + 1, 'a')) { cut_words(w, i, e + 1, ""); i = e; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *in_range(char *text) { /* n is >=1 and <=6: (n>=1&&n<=6)  c is 'x' or >='a': (c=='x'||c>='a'). 0: there is none */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 1; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, in_range); continue; }
    if (!same_word(&w, i, "is") || !strchr("a])", w.w[i - 1].k)) continue;
    int a = value_start(&w, i), z = i + 1, parts_ = 0;
    if (a < 0 || w.w[a].from < done) continue;
    char *x = part(&w, a, i), *all = "";
    bool sized = false, fine = !same_word(&w, a, "return") && !same_word(&w, a, "case");
    for (bool more = true; more && fine; parts_++) {
      bool no = same_word(&w, z, "not");
      z += no;
      char *how = "==";
      if (z + 1 < w.n && strchr("<>", w.w[z].k)) { bool with = sign(&w, z + 1, '=') && w.w[z + 1].from == w.w[z].to; how = fmt("%c%s", w.w[z].k, with ? "=" : ""); z += 1 + with; sized = true; }
      int v = z;
      if (sign(&w, z, '-')) z++;
      if (z >= w.n || !(strchr("0'\"", w.w[z].k) || (sign(&w, z, 'a') && !same_word(&w, z, "null")))) { fine = false; break; }
      z = sign(&w, z, 'a') ? path_end(&w, z) + 1 : z + 1;
      if (sign(&w, z, '(') || sign(&w, z, '{') || (sign(&w, z, 'a') && !in_words(&w, z, (const char *const[]){"and", "or", 0}))) { fine = false; break; }
      all = fmt(no ? "%s!(%s%s%s)" : "%s%s%s%s", all, x, how, part(&w, v, z));
      more = same_word(&w, z, "and") || same_word(&w, z, "or");
      if (more) { all = fmt("%s%s", all, same_word(&w, z, "and") ? "&&" : "||"); z++; }
    }
    if (!fine || !sized || (parts_ > 1 && strpbrk(x, "(+-="))) continue;
    put_n(&b, text + done, (size_t)(w.w[a].from - done));
    put(&b, fmt("(%s)", all));
    done = w.w[z - 1].to;
    i = z - 1;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *sorted_[32];
static char *sorted_taker[32]; /* the function that has it as a parameter */
static bool sorted_set[32];
static bool sorted_only[32]; /* nothing else in the program has this name */
static int nsorted_;
static bool sorted_bad;
static bool same_but_first(Words *w, int i, const char *name) { char *t = sign(w, i, 'a') ? word_at(w, i) : ""; return *t && tolower((unsigned char)*t) == tolower((unsigned char)*name) && !strcmp(t + 1, name + 1); } /* a property S{get;} is s already where it is written */
static bool sorted_case[32]; /* new SortedDictionary<string,int>(StringComparer.OrdinalIgnoreCase): a and A are one */
static bool comparer_at(Words *w, int i);
static char *sorted_uses(char *text) { /* foreach(var kv in ages) of a SortedDictionary: ages.OrderBy(kv=>kv.Key) */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  static const char *const fine[] = {"Add", "ContainsKey", "Contains", "Remove", "TryGetValue", "TryAdd", "Count", "Min", "Max", "Clear", "GetValueOrDefault", "OrderBy", "OrderByDescending", "Sum", "Any", "All", "MaxBy", "MinBy", 0};
  static const char *const goes[] = {"Select", "Where", "First", "FirstOrDefault", "Last", "LastOrDefault", "Take", "Skip", "TakeWhile", "SkipWhile", "ToList", "ToArray", "ElementAt", "Reverse", 0};
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, sorted_uses); continue; }
    if (same_word(&w, i, "SortedDictionary") || same_word(&w, i, "SortedSet")) {
      int t = type_end(&w, i, w.n);
      if (sign(&w, t, '(') && comparer_at(&w, t + 1) && closing(&w, t, w.n) == t + 4) { } /* it is seen to below */
      else if (sign(&w, t, '(') && !sign(&w, t + 1, ')') && (!same_word(&w, i, "SortedSet") || find_sign(&w, t + 1, closing(&w, t, w.n), ',') < closing(&w, t, w.n) || strstr(part(&w, t + 1, closing(&w, t, w.n)), "Compar"))) { sorted_bad = true; return 0; } /* new SortedSet<int>(xs), or with an order of its own */
      put_n(&b, text + done, (size_t)(w.w[i].from - done));
      put(&b, same_word(&w, i, "SortedSet") ? "HashSet" : "Dictionary");
      done = w.w[i].to;
      continue;
    }
    int is = -1;
    for (int k = 0; k < nsorted_ && is < 0; k++) if (same_but_first(&w, i, sorted_[k])) is = k;
    if (is < 0) continue;
    int other_at = -1; /* p.Ages of another object */
    if (sign(&w, i - 1, '.') && !same_word(&w, i - 2, "this")) {
      other_at = value_start(&w, i + 1);
      if (!sorted_only[is]) {
        char *T = other_at < 0 || other_at >= i - 1 ? 0 : guess(&w, other_at, i - 1); /* the class that has it says which one it is */
        int at_ = T ? class_named(&w, no_ask(T)) : -1, open_ = at_ < 0 ? w.n : find_sign(&w, at_, w.n, '{'), shut_ = open_ < w.n ? closing(&w, open_, w.n) : 0;
        int its_ = -1;
        for (int k = open_; k < shut_ && its_ < 0; k++) if (same_but_first(&w, k, sorted_[is]) && strchr("=;{,)", w.w[k + 1].k) && !of_it(&w, k) && strchr(">]?a", w.w[k - 1].k)) its_ = k;
        if (its_ < 0) { sorted_bad = true; return 0; }
        int o_ = its_ - 1;
        if (sign(&w, o_, '?')) o_--;
        if (!sign(&w, o_, '>')) continue;
        for (int d = 0; o_ > 0; o_--) { if (sign(&w, o_, '>')) d++; if (sign(&w, o_, '<') && --d == 0) break; }
        if (!same_word(&w, o_ - 1, "SortedDictionary") && !same_word(&w, o_ - 1, "SortedSet")) continue;
      }
      if (other_at < 0) { sorted_bad = true; return 0; }
    }
    if (sign(&w, i - 1, '>') && (sign(&w, i + 1, ',') || sign(&w, i + 1, ')'))) continue; /* where a parameter is written */
    int front_ = other_at >= 0 ? other_at : i;
    if (strchr("(,", w.w[front_ - 1].k) && (sign(&w, i + 1, ',') || sign(&w, i + 1, ')'))) { /* handed on to a function that takes such a one */
      int o = front_ - 1;
      bool taken = false;
      for (int d = 0; o > 0; o--) { if (sign(&w, o, ')')) d++; if (sign(&w, o, '(') && d-- == 0) break; }
      for (int k = 0; k < nsorted_; k++) taken |= sorted_taker[k] && same_word(&w, o - 1, sorted_taker[k]);
      if (taken) continue;
    }
    if (sign(&w, i - 1, '=') && strchr("},", w.w[i + 1].k)) { /* new Func1{Kind=1,U=u}, where U is one too */
      bool one = false;
      for (int k = 0; k < nsorted_; k++) one |= same_but_first(&w, i - 2, sorted_[k]);
      if (one) continue;
    }
    bool small = false;
    for (int k = 0; k < nsorted_; k++) small |= sorted_case[k] && same_but_first(&w, i, sorted_[k]);
    const char *by = sorted_set[is] ? small ? ".OrderBy(it_=>it_.ToUpperInvariant())" : ".OrderBy(it_=>it_)" : small ? ".OrderBy(it_=>it_.Key.ToUpperInvariant())" : ".OrderBy(it_=>it_.Key)", *more = 0;
    int to = i, from = other_at >= 0 ? other_at : i - 2 * sign(&w, i - 1, '.');
    if (sign(&w, i + 1, '=') || sign(&w, i + 1, ';') || sign(&w, i + 1, '[')) { if (sign(&w, i + 1, ';') && (same_word(&w, from - 1, "return") || sign(&w, from - 1, '='))) { sorted_bad = true; return 0; } continue; }
    if (sign(&w, i + 1, '.')) {
      if (small && in_words(&w, i + 2, (const char *const[]){"Min", "Max", 0})) { sorted_bad = true; return 0; }
      if (sorted_set[is] && (same_word(&w, i + 2, "Min") || same_word(&w, i + 2, "Max")) && !sign(&w, i + 3, '(')) { put_n(&b, text + done, (size_t)(w.w[i + 2].to - done)); put(&b, "()"); done = w.w[i + 2].to; continue; }
      if (in_words(&w, i + 2, fine)) continue;
      if (in_words(&w, i + 2, goes)) more = by;
      else if (!sorted_set[is] && same_word(&w, i + 2, "Keys")) { more = small ? ".OrderBy(it_=>it_.Key.ToUpperInvariant()).Select(it_=>it_.Key)" : ".Keys.OrderBy(it_=>it_)"; to = i + 2; }
      else if (!sorted_set[is] && same_word(&w, i + 2, "Values")) { more = small ? ".OrderBy(it_=>it_.Key.ToUpperInvariant()).Select(it_=>it_.Value)" : ".OrderBy(it_=>it_.Key).Select(it_=>it_.Value)"; to = i + 2; }
    }
    else if (sign(&w, i + 1, ')') && (same_word(&w, from - 1, "in") || (sorted_set[is] && sign(&w, from - 1, ',')))) more = by;
    if (!more) { sorted_bad = true; return 0; }
    put_n(&b, text + done, (size_t)(w.w[i].to - done));
    put(&b, more);
    done = w.w[to].to;
    i = to;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *kept_sorted(Words *w) { /* SortedDictionary and SortedSet: a Map or a Set, that is sorted where it is gone over. 0: not possible here */
  nsorted_ = 0;
  sorted_bad = false;
  for (int i = 0; i + 1 < w->n; i++) {
    bool set = same_word(w, i, "SortedSet");
    if (!set && !same_word(w, i, "SortedDictionary")) continue;
    int t = type_end(w, i, w->n), name = -1;
    if (same_word(w, i - 1, "new")) { if (!sign(w, i - 2, '=') || !sign(w, i - 3, 'a')) return 0; name = i - 3; }
    else if (sign(w, t, 'a') && (sign(w, t + 1, '=') || sign(w, t + 1, ';') || sign(w, t + 1, ',') || sign(w, t + 1, ')'))) name = t;
    if (name < 0 || nsorted_ > 31) return 0;
    sorted_set[nsorted_] = set;
    sorted_taker[nsorted_] = 0;
    int given = same_word(w, i - 1, "new") ? t : sign(w, t + 1, '=') && same_word(w, t + 2, "new") && sign(w, t + 3, '(') ? t + 3 : -1;
    sorted_case[nsorted_] = given > 0 && sign(w, given, '(') && comparer_at(w, given + 1);
    if (name == t && !same_word(w, i - 1, "new") && !strchr("=;", w->w[t + 1].k)) { int o = i; for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && d-- == 0) break; } if (o > 0) sorted_taker[nsorted_] = word_at(w, o - 1); }
    sorted_[nsorted_++] = word_at(w, name);
  }
  for (int k = 0; k < nsorted_; k++) { /* who else is called so */
    sorted_only[k] = true;
    for (int i = 2; i + 1 < w->n; i++) {
      if (!same_but_first(w, i, sorted_[k]) || !strchr("=;,){", w->w[i + 1].k)) continue;
      int e = i - (sign(w, i - 1, '?') ? 1 : 0);
      if (sign(w, e - 1, '>') && !sign(w, e - 2, '=')) {
        int o = e - 1;
        for (int d = 0; o > 0; o--) { if (sign(w, o, '>')) d++; if (sign(w, o, '<') && --d == 0) break; }
        if (!same_word(w, o - 1, "SortedDictionary") && !same_word(w, o - 1, "SortedSet")) sorted_only[k] = false;
      } else if (sign(w, e - 1, ']') || (sign(w, e - 1, 'a') && !in_words(w, e - 1, (const char *const[]){"return", "in", "var", "is", "case", "and", "or", "not", "new", "else", 0}))) sorted_only[k] = false;
    }
  }
  char *now = sorted_uses(w->s);
  return sorted_bad ? 0 : now;
}
static char *dice_[32];
static int ndice_;
static char *dice_name; /* var random=new Random(); would hide the random of the library: it gets this name. 0: there is none */
static char *thrown(char *text) { /* dice.Next(1,7): (1+dice.below(6))  dice.Next(n): dice.below(n)  dice.NextDouble(): dice.fraction()  new Random(): random.from_system(). 0: nothing of it is here */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, thrown); continue; }
    bool made = same_word(&w, i, "new") && same_word(&w, i + 1, "Random") && sign(&w, i + 2, '('), shared = same_word(&w, i, "Random") && sign(&w, i + 1, '.') && same_word(&w, i + 2, "Shared"), is = made || shared;
    int e = made ? closing(&w, i + 2, w.n) : shared ? i + 2 : i, at = i;
    char *of = shared || (made && e == i + 3) ? "random.from_system()" : made && e < w.n ? fmt("random.from_seed(%s)", part(&w, i + 3, e)) : 0;
    if (e >= w.n) break;
    if (made && find_sign(&w, i + 3, e, ',') < e) continue;
    for (int k = 0; k < ndice_ && !is; k++) is = same_word(&w, i, dice_[k]);
    if (!is) continue;
    if (!of) { if (sign(&w, i - 1, '.')) { if (!same_word(&w, i - 2, "this") && !same_word(&w, i - 2, "state") && !same_word(&w, i - 2, "shared")) continue; at = i - 2; } of = part(&w, at, i + 1); }
    bool other = !made && !shared && dice_name && same_word(&w, i, "random");
    if (other) of = fmt(at < i ? "this.%s" : "%s", dice_name);
    char *now = made || shared || other ? of : 0;
    int o = e + 3, c = sign(&w, e + 1, '.') && sign(&w, o, '(') ? closing(&w, o, w.n) : w.n;
    if (c < w.n) {
      int z = find_sign(&w, o + 1, c, ',');
      char *a = z < c ? part(&w, o + 1, z) : 0, *to = z < c ? part(&w, z + 1, c) : 0;
      if (same_word(&w, e + 2, "NextDouble") && c == o + 1) { now = fmt("%s.fraction()", of); e = c; }
      else if (same_word(&w, e + 2, "Next") && c == o + 1) { now = fmt("%s.below(2147483647)", of); e = c; }
      else if (same_word(&w, e + 2, "Next") && !a) { char *in = thrown(fmt("%s", part(&w, o + 1, c))); now = fmt("%s.below(%s)", of, in ? in : part(&w, o + 1, c)); e = c; }
      else if (same_word(&w, e + 2, "Next") && !strpbrk(a, "(+=\"") && !strstr(a, "--")) {
        bool plain = z == o + 2 && sign(&w, o + 1, '0') && c == z + 2 && sign(&w, z + 1, '0') && strlen(a) < 10 && strlen(to) < 10 && strspn(a, "0123456789") == strlen(a) && strspn(to, "0123456789") == strlen(to);
        now = eq(a, "0") ? fmt("%s.below(%s)", of, to) : plain ? fmt("(%s+%s.below(%d))", a, of, atoi(to) - atoi(a)) : fmt("(%s+%s.below((%s)-(%s)))", a, of, to, a);
        e = c;
      }
    }
    if (!now) continue;
    put_n(&b, text + done, (size_t)(w.w[at].from - done));
    put(&b, now);
    done = w.w[e].to;
    i = e;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *dice_of(Words *w) { /* the Random of C#. 0: there is none, or the program has its own */
  ndice_ = 0;
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) if (same_word(w, i, "Random") && sign(w, i + 1, 'a') && sign(w, i + 2, '=')) { /* static readonly Random Rng=new Random();: there is nothing to keep, so Rng is random.from_system() */
    int from = i, z = find_sign(w, i, w->n, ';');
    while (from > 0 && in_words(w, from - 1, (const char *const[]){"private", "public", "internal", "protected", "static", "readonly", 0})) from--;
    bool is = false, seeded = !(same_word(w, i + 3, "Random") && same_word(w, i + 5, "Shared") && z == i + 6) && !(same_word(w, i + 3, "new") && (z == i + 6 || (same_word(w, i + 4, "Random") && z == i + 7)));
    for (int k = from; k < i; k++) is |= same_word(w, k, "static");
    if (!is) continue;
    if (seeded || nhabits) return 0; /* Rng=new Random(5) goes on where it was: no function can keep that */
    char *name = word_at(w, i + 1);
    for (int k = 0; k + 1 < w->n; k++) if (k != i + 1 && same_word(w, k, name) && ((sign(w, k + 1, '=') && !pair(w, k + 1, "==")) || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", 0})))) return 0;
    cut_words(w, from, z + 1, "");
    for (int k = z; k < w->n; k++) if (same_word(w, k, name) && !sign(w, k - 1, '.')) cut_words(w, k, k + 1, "Random.Shared");
    for (int k = from - 1; k >= 0; k--) if (same_word(w, k, name) && !sign(w, k - 1, '.')) return 0;
    for (int k = 0; k < w->n; k++) if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), name)) return 0;
    i = z;
  }
  if (nhabits) return with_habits(w->s);
  for (int i = 0; i + 1 < w->n; i++) {
    if ((same_word(w, i, "class") || same_word(w, i, "struct")) && same_word(w, i + 1, "Random")) return 0;
    char *name = 0;
    if (same_word(w, i, "Random") && sign(w, i + 1, 'a') && !same_word(w, i - 1, "new")) name = word_at(w, i + 1);
    if (same_word(w, i, "new") && same_word(w, i + 1, "Random") && sign(w, i - 1, '=') && sign(w, i - 2, 'a')) name = word_at(w, i - 2);
    if (same_word(w, i, "Random") && sign(w, i + 1, '.') && same_word(w, i + 2, "Shared") && sign(w, i - 1, '=') && sign(w, i - 2, 'a')) name = word_at(w, i - 2);
    if (name && ndice_ < 32) dice_[ndice_++] = name;
  }
  dice_name = 0;
  for (int k = 0; k < ndice_; k++) if (eq(dice_[k], "random")) dice_name = free_name(w, "dice");
  for (int i = 2; i < w->n && dice_name; i++) if (same_word(w, i, "random") && sign(w, i - 1, '.') && !same_word(w, i - 2, "this")) dice_name = 0;
  for (int i = 0; i < nfiles; i++) if (strstr(files[i]->text, "struct Random") || strstr(files[i]->text, "class Random")) return 0;
  char *now = thrown(w->s);
  return now && !eq(now, w->s) ? now : 0;
}
static int type_before(Words *w, int name) { /* where the type in front of the name begins. -1: there is none */
  static const char *const no[] = {"return", "new", "in", "else", "var", "is", "case", "public", "private", "protected", "internal", "static", "readonly", "const", "await", "out", "ref", "not", 0};
  for (int s = name - 1; s >= 0 && s > name - 24 && !strchr("{};=", w->w[s].k); s--) if (sign(w, s, 'a') && !in_words(w, s, no) && !sign(w, s - 1, '.') && type_end(w, s, w->n) == name && (s == 0 || strchr("{};(", w->w[s - 1].k) || in_words(w, s - 1, no))) return s;
  return -1;
}
static char *new_of_a_type(Words *w) { /* private readonly Dictionary<string,int> seen=new();: new Dictionary<string,int>(). 0: there is nothing like it */
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !sign(w, i - 1, '=')) continue;
    int name = i - 2, s;
    if (sign(w, name, '}')) { int deep = 0; for (; name > 0; name--) { if (sign(w, name, '}')) deep++; if (sign(w, name, '{') && !--deep) break; } name--; } /* Items{get;}=new(); */
    if (name < 1 || !sign(w, name, 'a') || (sign(w, name - 1, '.') && !same_word(w, name - 2, "this"))) continue;
    s = type_before(w, name);
    if (s < 0 && strchr(">]?", w->w[name - 1].k)) continue; /* List<(string,int)> Items=new();: the step that takes the tuples comes first */
    if (s < 0) { int at = name; for (name = 1; name < w->n && s < 0; name++) if (name != at && same_word(w, name, word_at(w, at)) && !sign(w, name + 1, '(')) { s = type_before(w, name); if (s < 0 && sign(w, name - 1, '?') && sign(w, name - 2, '>') && strchr("{,", w->w[at - 1].k)) { int t = name - 2; for (int d = 0; t > 0; t--) { if (sign(w, t, '>')) d++; if (sign(w, t, '<') && --d == 0) break; } if (t > 1 && whole_type(w, t - 1, w->n) == name - 1 && !strchr(part(w, t, name), '(')) s = t - 1; } } name--; } /* seen=new();  new Row{Items=new(){1}} of a List<int>? Items */
    if (s >= 0 && !same_word(w, s, "StringBuilder")) cut_words(w, i, i + 1, fmt("new %s", part(w, s, name - sign(w, name - 1, '?'))));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static int header_start(Words *w, int o);
static char *small_like_a_field(Words *w) { /* public int N;  int Add(int k){int n=k;n+=N;...}: both would be n here. the variable becomes ownN in this function */
  static const char *const no[] = {"return", "in", "new", "else", "case", "await", "is", "throw", "goto", "and", "or", "not", "when", "yield", "out", "ref", 0};
  for (int i = 0; i < w->n;) {
    Piece p = piece_at(w, i, w->n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.k != 's' || p.open < 0) continue;
    for (int j = first_inside(w, &p); j < p.b - 1;) {
      Piece in = piece_at(w, j, p.b - 1, false);
      int from = j;
      j = in.b > j ? in.b : j + 1;
      if (in.k != 'f' || in.name < 0 || !sign(w, in.name + 1, '(')) continue;
      bool still = false;
      for (int k = from; k < in.name; k++) still |= same_word(w, k, "static");
      if (still) continue;
      int c = closing(w, in.name + 1, in.b);
      for (int k = in.name + 2; k + 1 < in.b; k++) {
        if (!sign(w, k, 'a') || !islower((unsigned char)*word_at(w, k)) || !(strchr("=;,)", w->w[k + 1].k) || same_word(w, k + 1, "in")) || pair(w, k + 1, "==") || pair(w, k + 1, "=>")) continue;
        if (!(sign(w, k - 1, 'a') ? !in_words(w, k - 1, no) : (sign(w, k - 1, ']') && sign(w, k - 2, '[')) || (sign(w, k - 1, '>') && !sign(w, k - 2, '=') && type_end(w, header_start(w, k), w->n) == k))) continue;
        if (k < c) { bool out = false; for (int m = k - 1; m > in.name + 1 && !sign(w, m, ','); m--) out |= same_word(w, m, "out"); if (!out) continue; }
        char *x = word_at(w, k), *up = fmt("%c%s", toupper((unsigned char)*x), x + 1);
        if (!is_field(w, &p, up)) continue;
        char *own = free_name(w, fmt("own%s", up));
        return fmt("%s%s%s", slice(w->s, 0, w->w[in.name + 1].from), named_anew(slice(w->s, w->w[in.name + 1].from, w->w[in.b - 1].to), x, own), w->s + w->w[in.b - 1].to);
      }
    }
  }
  return 0;
}
static char *named_like_a_field(Words *w) { /* int row;int Row(){return row;}: both would be row here. the function becomes GetRow. 0: there is nothing like it */
  for (int i = 0; i < w->n;) {
    Piece p = piece_at(w, i, w->n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.k != 's' || p.open < 0) continue;
    for (int j = first_inside(w, &p); j < p.b - 1;) {
      Piece in = piece_at(w, j, p.b - 1, false);
      j = in.b > j ? in.b : j + 1;
      if (in.k != 'f' || in.name < 0 || !isupper((unsigned char)*word_at(w, in.name)) || !sign(w, in.name + 1, '(')) continue;
      char *name = word_at(w, in.name), *small = small_name(name), *other = fmt("Get%s", name);
      if (eq(name, small) || !is_field(w, &p, small)) continue;
      bool well = true;
      for (int k = 0; k < w->n; k++) well &= !same_word(w, k, other) && (!same_word(w, k, name) || sign(w, k + 1, '('));
      if (well) return called_anew(w, name, other);
    }
  }
  return 0;
}
static char *plain_ways(char *text) { /* counts.MaxBy(p=>p.Value): counts.OrderByDescending(p=>p.Value).First()  Math.Sign(a-b): ((a-b)<0?-1:(a-b)>0?1:0)  xs.RemoveRange(i,n);  xs.InsertRange(i,ys);  0: there is nothing like it */
  Words w = words_of(text);
  Buf b = {0};
  int done = 0;
  put(&b, "");
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && text[w.w[i].from] == '$') { inner_anew(text, w.w[i].from, &b, &done, plain_ways); continue; }
    static const char *const single[] = {"else", "do", 0};
    int c, from = -1;
    char *now = 0;
    if (sign(&w, i, 'a') && (i == 0 || strchr("{};)", w.w[i - 1].k) || in_words(&w, i - 1, single)) && !in_words(&w, i, single) && sign(&w, path_end(&w, i) + 1, '[')) { /* counts[f(x)]++; */
      int o = path_end(&w, i) + 1, up;
      c = closing(&w, o, w.n);
      up = c + 3 < w.n && strchr("+-", w.w[c + 1].k) && sign(&w, c + 3, ';') ? w.w[c + 1].k : 0;
      if (up && sign(&w, c + 2, (char)up) && strchr(part(&w, o + 1, c), '(')) {
        bool one = i && !strchr("{};", w.w[i - 1].k);
        char *k = free_name(&w, "place");
        put_n(&b, text + done, (size_t)(w.w[i].from - done));
        put(&b, fmt("%svar %s=%s;%s[%s]%c%c;%s", one ? "{" : "", k, part(&w, o + 1, c), part(&w, i, o), k, up, up, one ? "}" : ""));
        done = w.w[c + 3].to;
        i = c + 3;
        continue;
      }
      if (c + 3 < w.n && strchr("+-*/%", w.w[c + 1].k) && sign(&w, c + 2, '=') && strchr(part(&w, o + 1, c), '(')) { /* counts[f(x)]+=2; */
        int e = find_sign(&w, c + 3, w.n, ';');
        bool one = i && !strchr("{};", w.w[i - 1].k);
        char *k = free_name(&w, "place"), *x = part(&w, c + 3, e), *in;
        if (e >= w.n) continue;
        if ((in = plain_ways(x))) x = in;
        put_n(&b, text + done, (size_t)(w.w[i].from - done));
        put(&b, fmt("%svar %s=%s;%s[%s]%c=%s;%s", one ? "{" : "", k, part(&w, o + 1, c), part(&w, i, o), k, w.w[c + 1].k, x, one ? "}" : ""));
        done = w.w[e].to;
        i = e;
        continue;
      }
    }
    if (same_word(&w, i, "foreach") && sign(&w, i + 1, '(') && same_word(&w, i + 2, "var") && sign(&w, i + 3, '(') && sign(&w, i + 4, 'a') && sign(&w, i + 5, ',') && sign(&w, i + 6, 'a') && sign(&w, i + 7, ')') && same_word(&w, i + 8, "in")) { /* foreach(var (x,i) in xs.Select((x,i)=>(x,i))){...}: the place is counted */
      int z = closing(&w, i + 1, w.n), g = z - 14, e = z + 1;
      if (z < w.n && g > i + 9 && sign(&w, g, '.') && same_word(&w, g + 1, "Select") && sign(&w, g + 2, '(') && sign(&w, g + 3, '(') && sign(&w, g + 5, ',') && sign(&w, g + 7, ')') && pair(&w, g + 8, "=>") && sign(&w, g + 10, '(') && sign(&w, g + 12, ',') && closing(&w, g + 2, w.n) == z - 1) {}
      else { g = z - 16; if (!(z < w.n && g > i + 9 && sign(&w, g, '.') && same_word(&w, g + 1, "Select") && sign(&w, g + 2, '(') && sign(&w, g + 3, '(') && sign(&w, g + 5, ',') && sign(&w, g + 7, ')') && pair(&w, g + 8, "=>") && sign(&w, g + 10, '(') && sign(&w, g + 12, ',') && closing(&w, g + 2, w.n) == z - 1)) g = -1; }
      if (g > 0) {
        bool turned = same_word(&w, g + 11, word_at(&w, g + 6)) && same_word(&w, g + 13, word_at(&w, g + 4)), straight = same_word(&w, g + 11, word_at(&w, g + 4)) && same_word(&w, g + 13, word_at(&w, g + 6));
        char *x = word_at(&w, turned ? i + 6 : i + 4), *at = word_at(&w, turned ? i + 4 : i + 6);
        bool one = i && !strchr("{};", w.w[i - 1].k), block = sign(&w, e, '{');
        if ((turned || straight) && !(one && !block) && strchr("{", w.w[e].k)) {
          int stop = closing(&w, e, w.n);
          put_n(&b, text + done, (size_t)(w.w[i].from - done));
          put(&b, fmt("%sint %s=-1;foreach(var %s in %s){%s++;", one ? "{" : "", at, x, part(&w, i + 9, g), at));
          done = w.w[e].to;
          if (one) { char *in = slice(text, w.w[e].to, w.w[stop].to), *now_ = plain_ways(in); put(&b, now_ ? now_ : in); put(&b, "}"); done = w.w[stop].to; i = stop; }
          else i = e;
          continue;
        }
        if ((turned || straight) && !one && !in_words(&w, e, (const char *const[]){"if", "for", "foreach", "while", "do", "switch", "try", "using", "lock", 0})) {
          int stop = find_sign(&w, e, w.n, ';');
          put_n(&b, text + done, (size_t)(w.w[i].from - done));
          put(&b, fmt("int %s=-1;foreach(var %s in %s){%s++;%s;}", at, x, part(&w, i + 9, g), at, part(&w, e, stop)));
          done = w.w[stop].to;
          i = stop;
          continue;
        }
      }
    }
    if (same_word(&w, i, "if") && sign(&w, i + 1, '(') && (pair(&w, i + 2, "++") || pair(&w, i + 2, "--")) && sign(&w, i + 4, 'a') && i && strchr("{};", w.w[i - 1].k)) { /* if(++n<size){...}: n++;if(n<size){...} */
      int e = path_end(&w, i + 4);
      if (strchr("<>=!%", w.w[e + 1].k)) {
        put_n(&b, text + done, (size_t)(w.w[i].from - done));
        put(&b, fmt("%s%s;if(", part(&w, i + 4, e + 1), sign(&w, i + 2, '+') ? "++" : "--"));
        done = w.w[i + 4].from;
        i = e;
        continue;
      }
    }
    if (same_word(&w, i, "if") && sign(&w, i + 1, '(')) { /* if(n>1&&!int.TryParse(s,out arg))arg=0;: if(n>1){if(!int.TryParse(s,out arg))arg=0;} */
      int z = closing(&w, i + 1, w.n), cut = 0, last = 0;
      for (int k = i + 2; k < z; k++) { if (pair(&w, k, "||")) { cut = -1; break; } if (pair(&w, k, "&&")) last = k, k++; else if (strchr("([{", w.w[k].k)) k = closing(&w, k, z); }
      if (!cut && last && z < w.n && z > last + 5 && sign(&w, z - 1, ')') && sign(&w, z - 2, 'a') && same_word(&w, z - 3, "out") && sign(&w, z - 4, ',') && !strstr(part(&w, i + 2, last), "out ")) {
        int e = sign(&w, z + 1, '{') ? closing(&w, z + 1, w.n) : in_words(&w, z + 1, (const char *const[]){"if", "for", "foreach", "while", "do", "switch", "try", 0}) ? w.n : find_sign(&w, z + 1, w.n, ';');
        if (e < w.n && !same_word(&w, e + 1, "else")) {
          char *in = part(&w, z + 1, e + 1), *now_ = plain_ways(in);
          put_n(&b, text + done, (size_t)(w.w[i].from - done));
          put(&b, fmt("if(%s){if(%s)%s}", part(&w, i + 2, last), part(&w, last + 2, z), now_ ? now_ : in));
          done = w.w[e].to;
          i = e;
          continue;
        }
      }
    }
    if (same_word(&w, i, "new") && same_word(&w, i + 1, "List") && sign(&w, i + 2, '<')) { /* new List<int>[n]: each is a new one, and none is null */
      int t = type_end(&w, i + 1, w.n), z = t < w.n && sign(&w, t, '[') ? closing(&w, t, w.n) : w.n;
      if (z < w.n && z > t + 1 && !sign(&w, z + 1, '{') && !sign(&w, z + 1, '[') && !strstr(text, "] == null") && !strstr(text, "]==null") && !strstr(text, "] != null") && !strstr(text, "]!=null") && !strstr(text, "is null") && !strstr(text, "??")) {
        put_n(&b, text + done, (size_t)(w.w[i].from - done));
        put(&b, fmt("Enumerable.Range(0,%s).Select(each=>new %s()).ToArray()", part(&w, t + 1, z), part(&w, i + 1, t)));
        done = w.w[z].to;
        i = z;
        continue;
      }
    }
    if (!sign(&w, i, '.') || !sign(&w, i + 2, '(')) continue;
    c = closing(&w, i + 2, w.n);
    if (same_word(&w, i + 1, "CompareOrdinal") && c + 3 < w.n && same_word(&w, c + 3, "0") && (pair(&w, c + 1, "==") || pair(&w, c + 1, "!="))) { /* string.CompareOrdinal(text,at,word,0,word.Length)==0: text.Substring(at).StartsWith(word) */
      int a2 = find_sign(&w, i + 3, c, ',') + 1, a3 = find_sign(&w, a2, c, ',') + 1, a4 = find_sign(&w, a3, c, ',') + 1, a5 = find_sign(&w, a4, c, ',') + 1;
      if (a5 < c && value_end(&w, i + 3, a2 - 1) == a2 - 1 && a5 == a4 + 2 && same_word(&w, a4, "0") && eq(part(&w, a5, c), fmt("%s.Length", part(&w, a3, a4 - 1)))) {
        put_n(&b, text + done, (size_t)(w.w[i - 1].from - done));
        put(&b, fmt("%s%s.Substring(%s).StartsWith(%s)", sign(&w, c + 1, '!') ? "!" : "", part(&w, i + 3, a2 - 1), part(&w, a2, a3 - 1), part(&w, a3, a4 - 1)));
        done = w.w[c + 3].to;
        i = c + 3;
      }
      continue;
    }
    if (same_word(&w, i + 1, "Sort") && c == i + 4 && sign(&w, i + 3, 'a')) { /* cards.Sort(Compare); with int Compare(Card a,Card b){...}: cards.Sort((a,b)=>{...}); */
      for (int k = 1; k + 7 < w.n; k++) if (same_word(&w, k, word_at(&w, i + 3)) && same_word(&w, k - 1, "int") && sign(&w, k + 1, '(')) {
        int z = closing(&w, k + 1, w.n), y = find_sign(&w, k + 2, z, ','), body = z + 1, e = sign(&w, body, '{') ? closing(&w, body, w.n) + 1 : pair(&w, body, "=>") ? find_sign(&w, body, w.n, ';') : w.n;
        if (z >= w.n || y >= z || e >= w.n || find_sign(&w, y + 1, z, ',') < z) break;
        put_n(&b, text + done, (size_t)(w.w[i + 3].from - done));
        put(&b, fmt("(%s,%s)=>%s", word_at(&w, y - 1), word_at(&w, z - 1), part(&w, sign(&w, body, '{') ? body : body + 2, e)));
        done = w.w[c].from;
        break;
      }
      continue;
    }
    if (c < w.n && same_word(&w, i + 1, "ConvertFromUtf32") && same_word(&w, i - 1, "char")) {
      put_n(&b, text + done, (size_t)(w.w[i - 1].from - done));
      put(&b, fmt("char.from_code(%s).ToString()", part(&w, i + 3, c)));
      done = w.w[c].to;
      i = c;
      continue;
    }
    if (c >= w.n || c == i + 3) continue;
    bool most = same_word(&w, i + 1, "MaxBy"), least = same_word(&w, i + 1, "MinBy"), plain = true;
    for (int k = i + 3; k < c; k++) plain &= strchr("a.0,-+*[]", w.w[k].k) != 0 && !(k > i + 3 && strchr("+-", w.w[k].k) && w.w[k].k == w.w[k - 1].k);
    if ((most || least) && sign(&w, i + 3, 'a') && pair(&w, i + 4, "=>") && c == i + 9 && same_word(&w, i + 6, word_at(&w, i + 3)) && (same_word(&w, i + 8, "Value") || same_word(&w, i + 8, "Key"))) {
      from = i;
      now = fmt(".%s(%s).First()", most ? "OrderByDescending" : "OrderBy", part(&w, i + 3, c));
    } else if (plain && same_word(&w, i + 1, "Sign") && same_word(&w, i - 1, "Math") && find_sign(&w, i + 3, c, ',') == c) {
      char *x = part(&w, i + 3, c);
      from = i - 1;
      now = fmt("((%s)<0?-1:(%s)>0?1:0)", x, x);
    } else if (((plain && same_word(&w, i + 1, "RemoveRange")) || same_word(&w, i + 1, "InsertRange")) && sign(&w, c + 1, ';')) {
      int e = find_sign(&w, i + 3, c, ',');
      plain = true;
      for (int k = i + 3; k < e; k++) plain &= strchr("a0-+.", w.w[k].k) != 0;
      if (!plain) continue;
      for (from = i - 1; from > 0 && strchr("a.", w.w[from - 1].k) && !in_words(&w, from - 1, (const char *const[]){"else", "do", 0}); from--) {}
      if (e >= c || from < 0 || !sign(&w, from, 'a') || !(strchr("{};)", from ? w.w[from - 1].k : ';') || in_words(&w, from - 1, (const char *const[]){"else", "do", 0}))) continue;
      char *of = part(&w, from, i), *at = part(&w, i + 3, e), *x = part(&w, e + 1, c), *k = free_name(&w, "place"), *v = free_name(&w, "added");
      bool one = from && !strchr("{};", w.w[from - 1].k); /* behind if(...) */
      char *loop = same_word(&w, i + 1, "RemoveRange") ? fmt("foreach(var %s in Enumerable.Range(0,%s)){%s.RemoveAt(%s);}", v, x, of, k) : eq(x, of) ? 0 : fmt("foreach(var %s in %s){%s.Insert(%s,%s);%s=%s+1;}", v, x, of, k, v, k, k);
      if (loop) now = fmt("%svar %s=%s;%s%s", one ? "{" : "", k, at, loop, one ? "}" : "");
      if (now) c++;
    }
    if (!now) continue;
    put_n(&b, text + done, (size_t)(w.w[from].from - done));
    put(&b, now);
    done = w.w[c].to;
    i = c;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *fixed_values(Words *w) { /* static readonly string[] Days={"mon"};: a list with [ ].  static readonly Dictionary<string,int> Prices=new Dictionary<string,int>{...};: a function that gives it. 0: there is nothing like it */
  static const char *const before_[] = {"static", "readonly", "private", "public", "internal", "protected", "const", 0}, *const changes[] = {"Add", "Remove", "Clear", "TryAdd", "UnionWith", "ExceptWith", "RemoveWhere", 0};
  for (int i = 0; i + 6 < w->n; i++) {
    if (!in_words(w, i, before_) || (i && !strchr("{};", w->w[i - 1].k))) continue;
    bool shared = false, fixed_ = false;
    int a = i;
    for (; in_words(w, a, before_); a++) { shared |= same_word(w, a, "static") || same_word(w, a, "const"); fixed_ |= same_word(w, a, "readonly") || same_word(w, a, "const"); }
    int name = type_end(w, a, w->n), v = name + 2, s = find_sign(w, name, w->n, ';');
    if (!shared || name <= a || !sign(w, name, 'a') || !sign(w, name + 1, '=') || s >= w->n) continue;
    if (sign(w, name - 1, ']') && sign(w, v, '{') && closing(w, v, w->n) == s - 1) {
      nhabits = 0;
      for (int k = v; k < s; k++) if (sign(w, k, '{')) { /* and {new[]{1,2},new[]{3,4}}: [[1,2],[3,4]] */
        int e = closing(w, k, w->n), new_ = k;
        if (sign(w, k - 1, ']')) { while (new_ > v && !same_word(w, new_, "new")) new_--; }
        else if (!strchr("{,=", w->w[k - 1].k)) { k = e; continue; }
        Habit h = {w->w[new_].from, w->w[k].to, "["}, z = {w->w[e].from, w->w[e].to, "]"};
        ADD(habits_, nhabits, h);
        ADD(habits_, nhabits, z);
      }
      return with_habits(w->s);
    }
    bool letters_ = fixed_ && name == a + 1 && (same_word(w, a, "string") || same_word(w, a, "String")); /* const string ORDER="cdhs"; ORDER.Length */
    if (sign(w, name - 1, ']') || same_word(w, a, "List") || same_word(w, a, "IReadOnlyList") || letters_) {
      char *x = word_at(w, name);
      nhabits = 0;
      for (int k = 0; k + 2 < w->n; k++) {
        char *more = 0;
        if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && (more = of_fixed(word_at(w, k), x, !letters_))) { cut_words(w, k, k + 1, more); continue; }
        if (same_word(w, k, x) && !sign(w, k - 1, '.') && sign(w, k + 1, '.') && sign(w, k + 2, 'a') && (more = of_fixed(part(w, k, k + 3 < w->n ? k + 4 : k + 3), x, !letters_))) { Habit h = {w->w[k].from, w->w[k + 2].to, sign(w, k + 3, '(') || !strchr("(", more[strlen(more) - 1]) ? of_fixed(fmt("%s%s", part(w, k, k + 3), sign(w, k + 3, '(') ? "(" : " "), x, !letters_) : more}; h.text = slice(h.text, 0, (int)strlen(h.text) - 1); ADD(habits_, nhabits, h); k += 2; }
      }
      if (nhabits) return with_habits(w->s);
    }
    if (!fixed_ || !(same_word(w, a, "Dictionary") || same_word(w, a, "HashSet")) || !same_word(w, v, "new") || !sign(w, s - 1, '}')) continue;
    char *x = word_at(w, name), *type = part(w, a, name);
    bool changed = !isupper((unsigned char)*x);
    char *fixed_in = class_around(w, i);
    for (int k = 0; k < w->n && !changed; k++) if (same_word(w, k, x) && k != name) {
      if (sign(w, k - 1, '.') && same_word(w, k - 2, fixed_in) && !sign(w, k - 3, '.')) { if (eq(fixed_in, "Program") || (sign(w, k + 1, '=') && !pair(w, k + 1, "=="))) changed = true; }
      else changed |= sign(w, k - 1, '.');
      changed |= sign(w, k + 1, '=') != pair(w, k + 1, "==") || (sign(w, k + 1, '.') && in_words(w, k + 2, changes)) || sign(w, k + 1, '(');
      if (sign(w, k + 1, '[')) { int c = closing(w, k + 1, w->n); changed |= (sign(w, c + 1, '=') && !pair(w, c + 1, "==")) || (c + 1 < w->n && strchr("+-*/", w->w[c + 1].k) && (sign(w, c + 2, '=') || w->w[c + 2].k == w->w[c + 1].k)); }
    }
    if (changed) continue;
    int o = find_sign(w, v, s, '{');
    char *made = same_word(w, v + 1, "Dictionary") || same_word(w, v + 1, "HashSet") ? part(w, v, s) : fmt("new %s%s", type, part(w, o, s)), *call = fmt("%s()", x);
    int open = i, close;
    for (int deep = 0; open > 0; open--) { if (sign(w, open, '}')) deep++; if (sign(w, open, '{') && deep-- == 0) break; }
    close = sign(w, open, '{') ? closing(w, open, w->n) : w->n;
    if (close >= w->n) continue;
    Buf t = {0};
    put_n(&t, w->s, (size_t)w->w[open].to);
    for (int k = open + 1; k < close;) { /* a function that needs it asks for it once: var prices=Prices(); */
      Piece in = piece_at(w, k, close, false);
      int z = in.b > k && in.b <= close ? in.b : k + 1;
      if (k < i && z > i) z = i; /* public int Now{get;private set;}=1; in front of it */
      char *gap_ = slice(w->s, w->w[k - 1].to, w->w[k].from), *was = slice(w->s, w->w[k].from, w->w[z - 1].to), *now = named_anew(was, x, call);
      if (k == i) { put(&t, fmt("%sstatic %s %s(){return %s;}", gap_, type, x, made)); k = s + 1; continue; }
      if (in.k == 'f' && in.open >= 0 && strcmp(was, now)) {
        char *own = free_name(w, small_name(x));
        now = fmt("%svar %s=%s;%s", slice(w->s, w->w[k].from, w->w[in.open].to), own, call, named_anew(slice(w->s, w->w[in.open].to, w->w[z - 1].to), x, own));
      }
      put(&t, fmt("%s%s", gap_, now));
      k = z;
    }
    put(&t, w->s + w->w[close - 1].to);
    return *fixed_in ? asked_by_others(t.p, fixed_in, x) : t.p;
  }
  return 0;
}
static bool given_as_function(Words *w, const char *name) { /* string Name=>"add"; or string Name{get{...}} stands somewhere */
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, name) && strchr("a>]?", w->w[i - 1].k) && (pair(w, i + 1, "=>") || (sign(w, i + 1, '{') && same_word(w, i + 2, "get") && !sign(w, i + 3, ';')))) return true;
  return false;
}
static char *properties(Words *w) { /* C#: int Size{get{return size;}set{if(value>0){size=value;}}}: int Size=>...; and void SetSize(int value){...}. 0: there are none */
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) if ((same_word(w, i, "class") || same_word(w, i, "interface") || same_word(w, i, "struct")) && sign(w, i + 1, 'a')) {
    int o = i + 2;
    while (o < w->n && !strchr("{;(", w->w[o].k)) o++;
    int c = sign(w, o, '{') ? closing(w, o, w->n) : w->n;
    if (c >= w->n) continue;
    for (int k = o + 1; k < c; k++) {
      if (sign(w, k, '{') || sign(w, k, '(')) { k = closing(w, k, c); continue; }
      if (!sign(w, k, 'a') || !isupper((unsigned char)*word_at(w, k)) || !strchr("a>]?", w->w[k - 1].k)) continue;
      char *name = word_at(w, k), *small = small_name(name), *own = fmt("own_%s", small);
      bool arrow = pair(w, k + 1, "=>"), gets = sign(w, k + 1, '{') && same_word(w, k + 2, "get");
      int from = k, e = gets ? closing(w, k + 1, c) : 0;
      if ((!arrow && !gets) || e >= c) continue;
      while (from > o + 1 && !strchr("{};", w->w[from - 1].k)) from--;
      bool nothing_ = same_word(w, i, "interface");
      for (int q = from; q < k; q++) nothing_ |= same_word(w, q, "abstract");
      if (gets && nothing_ && sign(w, k + 3, ';')) { /* interface Named{string Name{get;}} */
        if (given_as_function(w, name)) cut_words(w, k + 1, e + 1, "();");
        k = e;
        continue;
      }
      int a = 0, b = 0, put_a = 0, put_b = 0, s = 0; /* what gives the value and what takes it */
      if (arrow) { a = k + 3; b = find_sign(w, a, c, ';'); }
      else if (pair(w, k + 3, "=>")) { a = k + 5; b = find_sign(w, a, e, ';'); s = b + 1; }
      else if (sign(w, k + 3, '{')) { a = k + 4; b = closing(w, k + 3, e); s = b + 1; }
      if (!a || b >= c) continue;
      bool whole_body = !arrow && sign(w, k + 3, '{');
      if (whole_body && same_word(w, a, "return") && find_sign(w, a, b, ';') == b - 1) { a++; b--; whole_body = false; }
      if (!arrow) {
        while (same_word(w, s, "private") || same_word(w, s, "protected") || same_word(w, s, "internal")) s++;
        if (same_word(w, s, "set") || same_word(w, s, "init")) {
          if (pair(w, s + 1, "=>")) { put_a = s + 3; put_b = find_sign(w, put_a, e, ';') + 1; s = put_b; }
          else if (sign(w, s + 1, '{')) { put_a = s + 2; put_b = closing(w, s + 1, e); s = put_b + 1; }
          else if (sign(w, s + 1, ';')) s += 2;
        }
        if (s != e) continue;
      }
      bool same_field = false;
      for (int q = o + 1; q < c; q++) { if (sign(w, q, '{') || sign(w, q, '(')) { q = closing(w, q, c); continue; } same_field |= same_word(w, q, small) && strchr("a>]?", w->w[q - 1].k) && strchr(";=", w->w[q + 1].k) && !pair(w, q + 1, "=>"); }
      int g = same_word(w, a, "this") ? a + 2 : a, h = same_word(w, put_a, "this") ? put_a + 2 : put_a;
      bool only = !whole_body && g + 1 == b && same_word(w, g, small), sets_only = !put_a || (same_word(w, h, small) && sign(w, h + 1, '=') && same_word(w, h + 2, "value") && h + 4 == put_b);
      if (same_field && only && sets_only) { if (!arrow) { cut_words(w, from, e + 1, ""); k = e; } else k = b; continue; } /* size and Size are one */
      if (same_field && !strstr(w->s, own)) { /* another thing than the field: the field gets another name */
        Buf t = {0};
        put_n(&t, w->s, (size_t)w->w[o].to);
        for (int q = o + 1; q < c;) {
          Piece in = piece_at(w, q, c, false);
          int z = in.b > q && in.b <= c ? in.b : q + 1, end = z < c ? w->w[z].from : w->w[c].from;
          char *was = slice(w->s, w->w[q].from, end), *dot = fmt("this.%s", small), *at;
          bool has = in.k == 'f' && declared(w, in.name, z, small);
          Buf n = {0};
          put(&n, "");
          for (; (at = strstr(was, dot)); was = at + strlen(dot)) { put_n(&n, was, (size_t)(at - was)); put(&n, name_sign(at[strlen(dot)]) ? dot : fmt("this.%s", own)); }
          put(&n, was);
          put(&t, has ? n.p : named_anew(n.p, small, own));
          q = z;
        }
        put(&t, w->s + w->w[c].from);
        return t.p;
      }
      if (arrow || (!whole_body && !put_a)) { if (!arrow) cut_words(w, k + 1, e + 1, fmt("=>%s;", part(w, a, b))); k = arrow ? b : e; continue; }
      char *before = "";
      for (int q = from; q < k; q++) if (same_word(w, q, "public") || same_word(w, q, "override") || same_word(w, q, "virtual")) before = "public ";
      int type = from;
      while (type < k && (same_word(w, type, "public") || same_word(w, type, "private") || same_word(w, type, "protected") || same_word(w, type, "internal") || same_word(w, type, "override") || same_word(w, type, "virtual"))) type++;
      char *what = part(w, type, k);
      Buf t = {0};
      put(&t, whole_body ? fmt("%s%s %s(){%s}", before, what, name, part(w, a, b)) : fmt("%s%s %s(){return %s;}", before, what, name, part(w, a, b)));
      if (put_a) put(&t, fmt("%svoid Set%s(%s value){%s}", before, name, what, part(w, put_a, put_b)));
      cut_words(w, from, e + 1, t.p);
      if (put_a) for (int q = o + 1; q + 2 < c; q++) if (same_word(w, q, name) && (q < from || q > e)) { /* Size=3; in the class itself */
        int z = sign(w, q - 1, '.') && same_word(w, q - 2, "this") ? q - 2 : q, op = strchr("+-*/%", w->w[q + 1].k) ? q + 2 : q + 1, stop = find_sign(w, q, c, ';');
        if (!strchr("{};)", w->w[z - 1].k) || !sign(w, op, '=') || pair(w, op, "==") || pair(w, op, "=>") || stop >= c) continue;
        cut_words(w, z, stop + 1, op == q + 1 ? fmt("this.Set%s(%s);", name, part(w, op + 1, stop)) : fmt("this.Set%s(%s%s(%s));", name, fmt("this.%s()", name), word_at(w, q + 1), part(w, op + 1, stop)));
      }
      return with_habits(w->s);
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
#include "thrown.c"
#include "outs.c"
#include "csharp.c"
#include "results.c"
static bool leaves_with(Words *w, Thrower *f, int n, int a, int b, bool risky);
#include "inner.c"
#include "tuples.c"
static int whole_type(Words *w, int i, int end);
#include "queue.c"
#include "ways.c"
#include "throws.c"
#include "more.c"
#include "kinds.c"
#include "files.c"
#include "ops.c"
#include "big.c"
#include "bigs.c"
#include "dates.c"
#include "funcs.c"
#include "wraps.c"
#include "sorts.c"
#include "guess.c"
#include "shapes.c"
#include "top.c"
#include "picks.c"
#include "newer.c"
#include "generics.c"
#include "links.c"
#include "overs.c"
#include "idioms.c"
#include "spare.c"
#include "wider.c"
#include "decs.c"
static char *unwrapped(char *text) { /* using System; namespace Shop{...} static class Program{...}: only what is inside. 0: there is nothing like it */
  static const char *const extra[] = {"public", "static", "internal", "sealed", "abstract", "partial", 0};
  if (strstr(text, "\"\"\"") && (strstr(text, "using ") || strstr(text, "class ") || strstr(text, "Console."))) { char *plain = raw_texts(text); if (plain) return plain; }
  if (strstr(text, "@\"") && (strstr(text, "class ") || strstr(text, "Console.")) && hard_text(text)) { char *plain = joined_text(text); if (plain) return plain; }
  Words w = words_of(fmt("%s", text));
  char *names[16];
  int n = 0;
  char *without = (strstr(text, "using ") || strstr(text, "Console.")) && !strstr(text, "Main(") && !strstr(text, " main(") ? top_lines(&w) : 0;
  if (without) return without;
  if (strstr(text, "$\"") && (without = on_one_line(text))) return without;
  note_values(&w);
  if (strstr(text, "!") && strstr(text, "class ") && (without = no_bangs(&w))) return without;
  if (strstr(text, "InnerSaid") && strstr(text, "InnerException") && (without = inner_said(&w))) return without;
  if (strstr(text, "Exception") && strstr(text, "class ") && (without = no_inner_error(&w))) return without;
  if (strstr(text, "Exception(") && strstr(text, "class ") && (without = exception_words(&w))) return without;
  if (strstr(text, "record ") && strstr(text, "class ") && (without = grown_records(&w))) return without;
  if (strstr(text, ".Select(") && strstr(text, "class ") && (without = named_as_given(&w))) return without;
  if (strstr(text, "class ") && (without = like_its_type(&w))) return without;
  if (strstr(text, ".ToDictionary(") && strstr(text, "class ") && (without = table_apart(&w))) return without;
  if ((strstr(text, ".IsNullOr") || strstr(text, ".FindIndex(") || strstr(text, ".FindLastIndex(")) && strstr(text, "class ") && (without = empty_asked(&w))) return without;
  if (strstr(text, "$\"") && strstr(text, "class ") && (without = text_first(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "catch") && strstr(text, "class ") && (without = property_throws(&w))) return without;
  if (strstr(text, "decimal ") && strstr(text, "operator") && strstr(text, "class ") && (without = whole_for_decimal(&w))) return without;
  if (strstr(text, ".Aggregate(") && strstr(text, "class ") && (without = fold_apart(&w))) return without;
  if (strstr(text, "new string(") && strstr(text, "?") && strstr(text, "class ") && (without = count_chosen(&w))) return without;
  if (strstr(text, "class ") && (without = small_formats(&w))) return without;
  if (strstr(text, "this.") && strstr(text, "class ") && (without = both_fields(&w))) return without;
  if (strstr(text, "params object") && strstr(text, "class ") && (without = objects_shown(&w))) return without;
  if ((strstr(text, "foreach") || strstr(text, "readonly ")) && strstr(text, "class ") && (without = loop_over_lazy(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "=>") && strstr(text, "class ") && (without = soon_taken(&w))) return without;
  if (strstr(text, "null") && strstr(text, "switch") && strstr(text, "class ") && (without = null_arm_first(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "catch") && strstr(text, "class ") && (without = way_with_twin(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "++") && strstr(text, "class ") && (without = count_of_none(&w))) return without;
  if (strstr(text, ".Average()") && strstr(text, "By") && strstr(text, "class ") && (without = mean_as_key(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "Func<") && strstr(text, "class ") && (without = field_as_lambda(&w))) return without;
  if ((strstr(text, "new Dictionary<") || strstr(text, "new HashSet<") || strstr(text, "new SortedDictionary<")) && strstr(text, "class ") && (without = tables_in_list(&w))) return without;
  if ((strstr(text, "Func<") || strstr(text, "Action")) && strstr(text, "class ") && (without = inner_given(&w))) return without;
  if (strstr(text, "for") && strstr(text, "class ") && (without = line_first(&w))) return without;
  if (strstr(text, ">(") && strstr(text, "class ") && (without = general_like_class(&w))) return without;
  if (strstr(text, "enum ") && strstr(text, "class ") && (without = plain_enum(&w))) return without;
  if (strstr(text, "out ") && strstr(text, ".Try") && strchr(text, '?') && strstr(text, "class ") && (without = tried_argument(&w))) return without;
  if (strstr(text, "$\"") && strchr(text, '<') && strstr(text, "class ") && (without = general_in_text(&w))) return without;
  if (strstr(text, "throw") && strstr(text, "class ") && (strstr(text, "virtual ") || strstr(text, "override ")) && (without = arrow_throws(&w))) return without;
  if (strstr(text, "ref struct") && (without = plain_struct(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "class ") && (without = asked_cell(&w))) return without;
  if (strstr(text, ".TryGetValue(") && strstr(text, "class ") && (without = asked_or_none(&w))) return without;
  if (strstr(text, ".Compare") && strstr(text, "class ") && (without = ordinal_at(&w))) return without;
  if (strstr(text, "<KeyValuePair<") && strstr(text, "class ") && (without = pairs_given(&w))) return without;
  if (strstr(text, "object") && strstr(text, "class ") && (without = object_shown(&w))) return without;
  if (strstr(text, "throw ") && strchr(text, '?') && strstr(text, "class ") && (without = throw_in_choice(&w))) return without;
  if (strstr(text, "Array.Copy(") && strstr(text, "class ") && (without = tables_copied(&w))) return without;
  if (strstr(text, "class ") && (without = nothing_said(&w))) return without;
  if (strstr(text, "class ") && (without = given_in_loop(&w))) return without;
  if (strstr(text, "do") && strstr(text, "class ") && (without = counted_do(&w))) return without;
  if ((strstr(text, "++") || strstr(text, "--")) && strstr(text, "new ") && strstr(text, "class ") && (without = made_then_given(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "class ") && (without = null_in_switch(&w))) return without;
  if (strstr(text, "new Dictionary<") && strstr(text, "class ") && (without = map_copies(&w))) return without;
  if (strstr(text, "new ") && strstr(text, "class ") && (without = made_and_set(&w))) return without;
  if (strstr(text, "StringComparer.") && strstr(text, ".Contains") && strstr(text, "class ") && (without = asked_by_name(&w))) return without;
  if (strstr(text, ".Sort(") && strstr(text, "CompareTo(") && strstr(text, "class ") && (without = sorted_in_kind(&w))) return without;
  if (strstr(text, ".Concat(") && strstr(text, "class ") && (without = maps_joined(&w))) return without;
  if (strstr(text, ")new ") && strstr(text, "class ") && (without = cast_upwards(&w))) return without;
  if (strstr(text, "TimeSpan.") && strstr(text, "class ") && (without = spans_parsed(&w))) return without;
  if ((strstr(text, "++") || strstr(text, "--")) && strstr(text, "class ") && (without = counted_when_made(&w))) return without;
  if (strstr(text, ".Value.Select((") && strstr(text, "class ") && (without = value_with_places(&w))) return without;
  if (strstr(text, "StringSplitOptions") && strstr(text, "class ") && (without = split_by_several(&w))) return without;
  if (strstr(text, "<Match>()") && strstr(text, "class ") && (without = plain_matches(&w))) return without;
  if (strstr(text, ".CompareTo(") && strstr(text, "class ") && (without = group_compared(&w))) return without;
  if (strstr(text, "&&") && strstr(text, "class ") && (without = kept_behind(&w))) return without;
  if (strstr(text, "StringBuilder") && strstr(text, "class ") && (without = added_and_told(&w))) return without;
  if (strstr(text, " this[") && strstr(text, "class ") && (without = items_swapped(&w))) return without;
  if (strstr(text, "params object") && strstr(text, "class ") && (without = params_shown(&w))) return without;
  if (strstr(text, "Format(") && strstr(text, "class ") && (without = no_culture(&w))) return without;
  if ((strstr(text, "Date") || (strstr(text, "Format(") && strstr(text, "ecimal"))) && strstr(text, "class ") && (without = dates_by_number(&w))) return without;
  if (strstr(text, ".Zip(") && strstr(text, "class ") && (without = zipped_asked(&w))) return without;
  if (strchr(text, '=') && strstr(text, "class ") && (without = put_in_call(&w))) return without;
  if (strchr(text, '=') && strstr(text, "class ") && (without = defaults_by_class(&w))) return without;
  if (strstr(text, "out ") && strstr(text, " is ") && strstr(text, "class ") && (without = outs_asked(&w))) return without;
  if (strstr(text, "new(") && strchr(text, '?') && strstr(text, "class ") && (without = new_in_choice(&w))) return without;
  if ((strstr(text, "<(") || strstr(text, ")[]")) && strstr(text, "class ") && (without = tuples_alike(&w))) return without;
  if (strstr(text, "Exception") && strstr(text, "class ") && (without = never_thrown(&w))) return without;
  if ((strstr(text, "new Dictionary<") || strstr(text, "new HashSet<")) && strstr(text, "class ") && (without = more_of(&w))) return without;
  if (strstr(text, "CompareTo((") && (without = pairs_compared(&w))) return without;
  if (strstr(text, "GroupBy(") && strstr(text, "class ") && (without = groups_walked(&w))) return without;
  if (strstr(text, ".Select(") && strstr(text, ".OrderBy") && strstr(text, "class ") && (without = rows_sorted(&w))) return without;
  if (strstr(text, "var (") && strstr(text, "class ") && (without = var_pairs(&w))) return without;
  if (strstr(text, "case ") && strstr(text, "TryGetValue") && strstr(text, "Func<") && (without = found_in_case(&w))) return without;
  if (strstr(text, "Stack<") && strstr(text, "class ") && (without = stacks_given(&w))) return without;
  if (strstr(text, " is var ") && strstr(text, "while") && (without = asked_in_while(&w))) return without;
  if (strstr(text, "default") && strstr(text, "class ") && (without = asked_for_default(&w))) return without;
  if (strstr(text, "Func<") && strstr(text, "Math.") && strstr(text, "class ") && (without = named_in_pairs(&w))) return without;
  if (strstr(text, "=>") && strstr(text, "Dictionary<") && strstr(text, "].") && strstr(text, "class ") && (without = tables_by_keys(&w))) return without;
  if (strstr(text, "$\"") && strstr(text, "=>") && strstr(text, "class ") && (without = lambda_calls_first(&w))) return without;
  if (strstr(text, "tring.Compare") && (without = compared_parts(&w))) return without;
  if (strchr(text, '[') && strstr(text, "class ") && (without = marked_parameters(&w))) return without;
  if (strstr(text, " is ") && strstr(text, "&&") && strstr(text, "class ") && (without = kinds_of_calls(&w))) return without;
  if (strstr(text, "++]") && strstr(text, "$\"") && (without = stepped_in_text(&w))) return without;
  if (strstr(text, "ToLookup(") && strstr(text, "class ") && (without = lookup_both_ways(&w))) return without;
  if (strstr(text, "record Made") && (strstr(text, "record Pair") || strstr(text, "record Triple") || strstr(text, "record Four")) && (without = one_of_both(&w))) return without;
  if (strstr(text, ");") && strstr(text, "class ") && (without = made_for_nothing(&w))) return without;
  if (strstr(text, ".own__") && strstr(text, "StringBuilder") && strstr(text, "class ") && (without = builders_own(&w))) return without;
  if ((strstr(text, "CancellationToken") || strstr(text, "Task.Yield")) && strstr(text, "class ") && (without = no_tokens(&w))) return without;
  if (strstr(text, "void ") && strstr(text, "=>") && strstr(text, "class ") && (without = set_by_arrow(&w))) return without;
  if (strstr(text, " is ") && strstr(text, "class ") && (without = patterns_of_calls(&w))) return without;
  if ((strstr(text, "].TryGetValue(") || strstr(text, ".TryParse(")) && strstr(text, "class ") && (without = asked_by_place(&w))) return without;
  if (strstr(text, "Dictionary<") && strstr(text, ".Value.") && strstr(text, "class ") && (without = inner_table_ways(&w))) return without;
  if (strstr(text, "Dictionary<") && strstr(text, "class ") && (without = tables_in_tables(&w))) return without;
  if (strstr(text, "Regex") && strstr(text, ".Replace(") && strstr(text, "class ") && (without = put_by_way(&w))) return without;
  if (strstr(text, ".Groups[") && strstr(text, "].Success") && (without = groups_taken(&w))) return without;
  if (strstr(text, ".Groups[") && strstr(text, "class ") && (without = groups_said(&w))) return without;
  if ((strstr(text, ".AsReadOnly()") || strstr(text, ".Add)") || strstr(text, ".Add,") || strstr(text, ".Push)") || strstr(text, ".Enqueue)")) && strstr(text, "class ") && (without = lists_handed_on(&w))) return without;
  if (strstr(text, "enum ") && strstr(text, "class ") && (without = ways_beside_cases(&w))) return without;
  if (strstr(text, " is ") && strstr(text, "$\"") && strstr(text, "class ") && (without = asked_in_texts(&w))) return without;
  if ((strstr(text, "(in ") || strstr(text, ", in ") || strstr(text, ",in ")) && strstr(text, "class ") && (without = no_in(&w))) return without;
  if (strstr(text, "static readonly") && strstr(text, "class ") && ((without = statics_behind(&w, 3, w.n)) || (without = class_values(&w)))) return without;
  if (strstr(text, "static readonly") && strstr(text, "class ") && (without = constants_with_fields(&w))) return without;
  if (strstr(text, " Add(") && strstr(text, "class ") && (without = added_by_one(&w))) return without;
  if (strstr(text, "base.") && strstr(text, "class ") && (without = base_values(&w))) return without;
  if (strstr(text, "KeyValuePair<") && strstr(text, "class ") && (without = pairs_handed_out(&w))) return without;
  if (strstr(text, "=>") && strstr(text, "class ") && (without = sets_and_gives(&w))) return without;
  if (strstr(text, "enum ") && strstr(text, "$\"") && (without = kinds_in_texts(&w))) return without;
  if (strstr(text, "=>") && strstr(text, "class ") && (without = pair_bodies(&w))) return without;
  if (strstr(text, "=>") && strstr(text, "get;") && strstr(text, "class ") && (without = way_fields(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, ".Chunk(") || strstr(text, "ignoreCase") || strstr(text, ".Pad") || (strstr(text, "enum ") && (strstr(text, ".MaxBy(") || strstr(text, ".MinBy(")))) && (without = other_words(&w))) return without;
  if (strstr(text, "class ") && (without = field_behind(&w))) return without;
  if (strstr(text, "record ") && strstr(text, "decimal") && strstr(text, "class ") && (without = same_items(&w, 1, w.n))) return without;
  if (strstr(text, "static ") && strstr(text, "class ") && (without = statics_behind(&w, 3, w.n))) return without;
  if (strstr(text, "static ") && strstr(text, "class ") && (without = never_set(&w))) return without;
  if (strstr(text, "enum ") && strstr(text, ".ToString()") && strstr(text, "class ") && (without = kinds_said(&w))) return without;
  if (strstr(text, "class ") && (without = makers_apart(&w))) return without;
  if (strstr(text, "class ") && (without = text_ways(&w))) return without;
  if (strstr(text, "class ") && (without = library_ways(&w))) return without;
  if ((strstr(text, "static ") || strstr(text, "const ")) && strstr(text, "class ") && (without = big_names(&w))) return without;
  if (strstr(text, "char.") && strstr(text, "class ") && (without = member_letters(&w))) return without;
  if (strstr(text, "?.ToString(") && strstr(text, "class ") && (without = said_or(&w))) return without;
  if (strstr(text, "?.") && strstr(text, "class ") && (without = asked_call(&w))) return without;
  if (strstr(text, "=>") && strstr(text, "$\"") && (without = wide_holes(&w))) return without;
  if (strstr(text, "TryGetValue") && strstr(text, "while") && (without = keys_asked(&w))) return without;
  if (strstr(text, "in ") && strstr(text, "new") && strstr(text, "class ") && (without = deeper_call(&w))) return without;
  if (strstr(text, "scapeDataString(") && strstr(text, "class ") && class_named(&w, "Uri") < 0 && (without = web_texts(&w, 0, w.n))) return without;
  if (strstr(text, "typeof(") && strstr(text, "class ") && (without = types_named(&w, 0, w.n))) return without;
  if (strstr(text, "switch") && (strstr(text, "++]") || strstr(text, "--]")) && strstr(text, "class ") && (without = chosen_by_step(&w))) return without;
  if (strstr(text, "TryAdd(") && strstr(text, "class ") && (without = added_first(&w))) return without;
  if (strstr(text, "LinkedList<") && strstr(text, "IEnumerable<") && strstr(text, "class ") && (without = linked_given(&w))) return without;
  if (strstr(text, "$\"") && strstr(text, "Func<") && strstr(text, "class ") && (without = shown_ways(&w))) return without;
  if (strstr(text, "&&(") && strstr(text, "out ") && strstr(text, "class ") && (without = bare_parts(&w))) return without;
  if (strstr(text, "$\"") && strstr(text, "=>") && strstr(text, "class ") && (without = counts_in_texts(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "out ") && strstr(text, "class ") && (without = arms_that_read(&w))) return without;
  if (strstr(text, "class ") && (without = of_this_one(&w, 3, w.n))) return without;
  if (strstr(text, "switch") && strstr(text, "=>") && strstr(text, "class ") && (without = pairs_of_lists(&w))) return without;
  if (strstr(text, "[,]") && strstr(text, "class ") && (without = tables_said(&w))) return without;
  if (strstr(text, "TryParse(") && strstr(text, "class ") && (without = tried_value(&w))) return without;
  if (strstr(text, ".ToString(\"") && strstr(text, "$\"") && strstr(text, "class ") && (without = formats_shown(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, ".Select(") && strstr(text, "class ") && (without = thrown_in_select(&w))) return without;
  if ((strstr(text, "enum ") || strstr(text, ".CompareTo(")) && strstr(text, "class ") && (without = named_as_kind(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "switch") && strstr(text, "class ") && (without = throwing_pick_first(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "picked_=") && strstr(text, " switch") && strstr(text, "class ") && (without = switch_throws(&w))) return without;
  if (strstr(text, "new ") && strstr(text, "class ") && (without = made_then_asked(&w))) return without;
  if (strstr(text, "static readonly ") && strstr(text, "class ") && (without = fixed_objects(&w))) return without;
  if (strstr(text, "Regex.") && strstr(text, "(?") && strstr(text, "class ") && (without = looks_around(&w))) return without;
  if (strstr(text, "Regex") && strstr(text, ".Length") && strstr(text, "class ") && (without = match_length(&w))) return without;
  if (strstr(text, "Encoding.ASCII") && strstr(text, "class ") && (without = ascii_bytes(&w))) return without;
  if (strstr(text, "params ") && strstr(text, "class ") && (without = many_of_object(&w))) return without;
  if ((strstr(text, "BitConverter.") || strstr(text, "Convert.") || strstr(text, "Coded.")) && strstr(text, "class ") && (without = coded_bytes(&w))) return without;
  if (strstr(text, "OrderBy") && strstr(text, "class ") && (without = orders_apart(&w))) return without;
  if (strchr(text, ':') && strstr(text, "class ") && (without = casts_down(&w))) return without;
  if ((strstr(text, "class SortedMap") || strstr(text, "class SortedBag")) && (without = sorted_table_step(&w))) return without;
  if (strstr(text, ".TryGetValue(") && strstr(text, "class ") && (without = asked_first(&w))) return without;
  if (strstr(text, " is ") && strstr(text, "class ") && (without = is_with_parts(&w))) return without;
  if ((strstr(text, "DateTimeFormat") || strstr(text, "NamesOfMonths.")) && strstr(text, "class ") && (without = month_names(&w))) return without;
  if (strstr(text, "TryParse") && strstr(text, "DateTime") && strstr(text, "class ") && (without = asked_in_turn(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "class ") && (without = pair_first(&w))) return without;
  if (strstr(text, " is ") && strstr(text, ")?") && strstr(text, "class ") && (without = is_pair(&w))) return without;
  if (strstr(text, " when ") && strstr(text, "case ") && strstr(text, "class ") && (without = cases_when(&w))) return without;
  if (strstr(text, " with") && strstr(text, "class ") && (without = with_of_call(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "Join(") || strstr(text, "toReversed()") || strstr(text, ".Any(") || strstr(text, ".All(")) && (without = small_ones(&w))) return without;
  if (strstr(text, "lock") && strstr(text, "class ") && (without = no_locks(&w))) return without;
  if ((strstr(text, "int?") || strstr(text, "double?") || strstr(text, "long?") || strstr(text, "float?")) && strstr(text, "class ") && (without = empty_numbers(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "class ") && (without = throws_in_way(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "throw ") && strstr(text, "class ") && (without = told_first(&w))) return without;
  if (strstr(text, "TextWriter ") && strstr(text, "class ") && (without = writes_out(&w))) return without;
  if ((strstr(text, ".Append(") || strstr(text, "new string(")) && strstr(text, "class ") && (without = append_part(&w))) return without;
  if (strstr(text, ".BinarySearch(") && strstr(text, "class ") && (without = looked_up(&w))) return without;
  if (strstr(text, "TryGetValue(") && strstr(text, "class ") && (without = asked_twice(&w))) return without;
  if (strstr(text, "static readonly") && strstr(text, "class ") && (without = new_in_constants(&w))) return without;
  if (strstr(text, "class ") && (without = worked_out_small(&w))) return without;
  if ((strstr(text, ").Last()") || strstr(text, ").First()") || strstr(text, ").ElementAt(")) && strstr(text, "class ") && (without = last_of_call(&w))) return without;
  if (strstr(text, "IGrouping<") && strstr(text, "class ") && (without = groups_given(&w))) return without;
  if (strstr(text, "<T") && strstr(text, "class ") && (without = general_names(&w))) return without;
  if ((strstr(text, "By(") || strstr(text, ".Max(") || strstr(text, ".Min(") || strstr(text, ".Sum(") || strstr(text, ".Average(")) && strstr(text, "class ") && (without = named_ways(&w))) return without;
  if ((strstr(text, "RemoveAll(") || strstr(text, "RemoveWhere(")) && strstr(text, "class ") && (without = how_many_went(&w))) return without;
  if (strstr(text, ".RemoveWhere(") && strstr(text, "class ") && (without = set_without(&w))) return without;
  if (strstr(text, "this[") && strstr(text, "class ") && (without = filled_by_place(&w))) return without;
  if (strstr(text, "this[") && strstr(text, "class ") && (without = place_first(&w))) return without;
  if (strstr(text, "while") && (strstr(text, "++") || strstr(text, "--")) && strstr(text, "class ") && (without = counted_while(&w))) return without;
  if (strstr(text, "<(") && strstr(text, "class ") && (without = pair_of_pairs(&w))) return without;
  if (strstr(text, "out var") && strstr(text, "=>") && strstr(text, "class ") && (without = chosen_in_lambda(&w))) return without;
  if (strstr(text, "params ") && (without = many_packed(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "class ") && (without = list_given(&w))) return without;
  if (strstr(text, "delegate ") && strstr(text, "class ") && (without = delegates_plain(&w))) return without;
  if (strstr(text, "operator") && strstr(text, "throw ") && strstr(text, "class ") && (without = thrown_operators(&w))) return without;
  if (strstr(text, ".Clone()") && strstr(text, "var ") && strstr(text, "class ") && (without = clone_typed(&w))) return without;
  if (strstr(text, "null") && (strstr(text, "Func<") || strstr(text, "Action") || strstr(text, "Predicate<")) && strstr(text, "class ") && (without = none_given(&w))) return without;
  if ((strstr(text, "new()") || strstr(text, "new ()")) && strstr(text, "class ") && (without = new_asked(&w))) return without;
  if (strstr(text, "[,") && (without = rows_in_brackets(&w))) return without;
  if (strstr(text, ".Remove(") && strstr(text, "class ") && (without = removed_in_between(&w))) return without;
  if ((strstr(text, ".TakeWhile(") || strstr(text, ".SkipWhile(")) && strstr(text, "class ") && (without = taken_while(&w))) return without;
  if (strstr(text, "decimal ") && strstr(text, "class ") && (without = decimal_given(&w))) return without;
  if (strstr(text, ".Single") && strstr(text, "class ") && (without = the_single(&w))) return without;
  if (strstr(text, "[]") && strstr(text, "{") && strstr(text, "class ") && (without = array_fields(&w))) return without;
  if ((strstr(text, "(this ") || strstr(text, "(this\t")) && strstr(text, "class ") && (without = extensions(&w))) return without;
  if (strstr(text, "default") && strstr(text, "class ") && (without = default_given(&w))) return without;
  if ((strstr(text, ").") || strstr(text, ")!.")) && strstr(text, "class ") && (without = found_counted(&w))) return without;
  if (strstr(text, "quals(") && strstr(text, "class ") && (without = own_equality(&w))) return without;
  if (strstr(text, "class ") && (without = by_its_name(&w))) return without;
  if ((strstr(text, "OrDefault(") || strstr(text, ".Find(")) && strstr(text, "class ") && (without = first_of_pairs(&w))) return without;
  if (strstr(text, "ContainsValue(") && strstr(text, "class ") && (without = has_value(&w))) return without;
  if (strstr(text, "$\"") && (strstr(text, "out ") || strstr(text, "new ")) && strstr(text, "class ") && (without = holes_first(&w))) return without;
  if ((strstr(text, ";-") || strstr(text, ";(")) && strstr(text, "class ") && (without = signed_shown(&w))) return without;
  if (strstr(text, "((") && strstr(text, "=>") && (without = numbered_apart(&w))) return without;
  if (strstr(text, "Stack<") && strstr(text, "class ") && (without = stacks_from_top(&w))) return without;
  if (strstr(text, "ILookup<") && strstr(text, "class ") && (without = lookups(&w))) return without;
  if ((strstr(text, "GroupBy(") || strstr(text, "ToLookup(")) && (without = groups_named(&w))) return without;
  if (strstr(text, "IgnoreCase)") && strstr(text, "class ") && (without = no_case_lists(&w))) return without;
  if (strstr(text, "IgnoreCase)") && (without = no_case_all(&w))) return without;
  if (strstr(text, "var (") && (without = pair_in_pair(&w))) return without;
  if ((strstr(text, " Remove(") || strstr(text, " Pop(") || strstr(text, " Peek(") || strstr(text, " Dequeue(")) && (without = own_remove(&w))) return without;
  if (strstr(text, "out ") && strstr(text, "class ") && (without = outs_of_two(&w))) return without;
  if (strstr(text, "GroupBy(") && (strstr(text, ".Average(") || strstr(text, "By(")) && (without = average_of_group(&w))) return without;
  if (strstr(text, "GroupBy(") && strstr(text, "Select(") && (without = rows_of_groups(&w))) return without;
  if (strstr(text, ".ForEach(") && (without = each_said(&w))) return without;
  if (strstr(text, "?.") && strstr(text, "??") && (without = asked_or(&w))) return without;
  if ((strstr(text, " Ok") || strstr(text, " Err")) && (without = kinds_named(&w))) return without;
  if (strstr(text, ") with {") && (without = with_of_new(&w))) return without;
  if (strstr(text, "new") && (without = new_of_path(&w))) return without;
  if ((strstr(text, "++") || strstr(text, "--")) && (without = counted_and_read(&w))) return without;
  if (strstr(text, "RegexOptions.") && (without = regex_options(&w))) return without;
  if (strstr(text, ".OfType<") && (without = of_kind(&w))) return without;
  if ((strstr(text, "enum ") || strstr(text, "TimeOnly ")) && (without = enum_fields(&w))) return without;
  if (strstr(text, "TimeOnly") && (without = no_clock(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, " map") || strstr(text, " run")) && (without = named_map(&w))) return without;
  if ((strstr(text, "DefaultIfEmpty") || strstr(text, "?" "?=")) && (without = or_if_empty(&w))) return without;
  if ((strstr(text, "MinBy(") || strstr(text, "MaxBy(")) && (without = by_several(&w))) return without;
  if (strstr(text, "switch") && (without = all_arms(&w))) return without;
  if ((strstr(text, "is [") || strstr(text, "is not [") || ((strstr(text, "is {") || strstr(text, "is not {")) && strstr(text, "class ")) || (strstr(text, "switch") && strstr(text, "=>") && strchr(text, '['))) && (without = list_patterns(&w))) return without;
  if ((strstr(text, ".ParamName")) && (without = param_names(&w))) return without;
  if (strstr(text, "GetType()") && strstr(text, ":Exception{public string ") && (without = caught_kinds(&w))) return without;
  if (strstr(text, "uint ") && (without = uint_round(&w))) return without;
  if ((strstr(text, "ToString()")) && (without = family_says(&w))) return without;
  if ((strstr(text, " value)") || strstr(text, " value,")) && (without = out_value(&w))) return without;
  if ((strstr(text, "static ") && strstr(text, "=>")) && (without = only_in_main(&w))) return without;
  if ((strstr(text, "++") || strstr(text, "--")) && (without = counted_in_place(&w))) return without;
  if ((strstr(text, "params ") && strstr(text, "class ")) && (without = many_made(&w))) return without;
  if (strstr(text, "interface ") && strstr(text, "out ") && (without = only_a_promise(&w))) return without;
  if ((strstr(text, "? ")) && (without = many_or_null(&w))) return without;
  if ((strstr(text, "? ") && (strchr(text, '<') || strchr(text, '>'))) && (without = null_is_not_less(&w))) return without;
  if ((strstr(text, "HashSet<") || strstr(text, "SortedSet<")) && (without = sets_in_place(&w))) return without;
  if ((strstr(text, "in new ")) && (without = each_once(&w))) return without;
  if (strstr(text, "foreach") && strstr(text, "class ") && (without = way_of_each(&w))) return without;
  if (strstr(text, ".TryGetValue(") && strstr(text, "static readonly") && (without = asked_of_a_table(&w))) return without;
  if ((strstr(text, "record ")) && (without = family_shown(&w))) return without;
  if (strstr(text, "class ") && (without = one_letter(&w))) return without;
  if ((strstr(text, "(Func<") || strstr(text, "(Predicate<")) && strstr(text, "class ") && (without = own_where(&w))) return without;
  if (strstr(text, "decimal ") && strstr(text, "class ") && (without = dec_defaults(&w))) return without;
  if ((strstr(text, "StringBuilder")) && (without = builder_class(&w))) return without;
  if ((strstr(text, "class ")) && (without = said_private(&w))) return without;
  if ((strstr(text, "++") || strstr(text, "--")) && (without = counted_in_texts(&w))) return without;
  if ((strstr(text, "=new(") || strstr(text, "= new(")) && (without = chained_new(&w))) return without;
  if ((strstr(text, "switch") && strstr(text, "=>") && (strstr(text, "class ") || strstr(text, "record "))) && (without = parts_in_arms(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "=>") && strstr(text, "class ") && (without = pair_kinds(&w))) return without;
  if (strstr(text, "case ") && strstr(text, "class ") && (without = parts_in_cases(&w))) return without;
  if (strstr(text, "Main") && strstr(text, "=>") && (without = arrow_main(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "return") || strstr(text, "=>")) && (without = given_and_kept(&w))) return without;
  if (strstr(text, "Dispos") && strstr(text, "class ") && (without = disposed_by_face(&w))) return without;
  if (strstr(text, "Dispos") && (without = own_using(&w))) return without;
  if (strstr(text, "[Flags]") && (without = flags_and_field(&w))) return without;
  if (strstr(text, "enum ") && strchr(text, '|') && strstr(text, "class ") && (without = flags_of_flags(&w))) return without;
  if (strstr(text, "[Flags]") && (without = flags(&w))) return without;
  if (strstr(text, "Task") && strstr(text, "class ") && (without = tasks_at_once(&w))) return without;
  if (strstr(text, "Deconstruct") && (without = deconstructed(&w))) return without;
  if (strstr(text, "GetEnumerator") && (without = own_lists(&w))) return without;
  if (strstr(text, ".Cast<") && strstr(text, "class ") && (without = cells_cast(&w))) return without;
  if (strstr(text, ".Cast<") && strstr(text, "class ") && (without = cells_all(&w))) return without;
  if (strstr(text, "yield ") && strstr(text, "IEnumerable<") && strstr(text, "class ") && (without = yield_in_place(&w))) return without;
  if (strstr(text, "yield ") && (without = as_many(&w))) return without;
  if (strstr(text, "yield ") && strstr(text, "IEnumerable<") && strstr(text, "throw ") && strstr(text, "class ") && (without = no_yield(&w))) return without; /* and then a Result can hold it */
  if ((strstr(text, "++") || strstr(text, "--")) && strstr(text, "class ") && (without = counted_first(&w))) return without;
  if (strstr(text, "class ") && strchr(text, '+') && (without = numbers_first(&w))) return without;
  if (strstr(text, "class ") && strstr(text, "new ") && (without = made_fields(&w))) return without;
  if (strstr(text, "out ") && strstr(text, "class ") && (without = taking_out(&w))) return without;
  if (strstr(text, "class ") && (without = array_ways(&w))) return without;
  if (strstr(text, "Math.") && strstr(text, "class ") && (without = angles_in_texts(&w))) return without;
  if (strstr(text, "InvariantCulture;") && (without = named_culture(&w))) return without;
  if (strstr(text, "Exception()") && (without = silent_ones(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "class ") && (without = no_static_props(&w))) return without;
  if ((strstr(text, "HashSet<") || strstr(text, "Dictionary<")) && ((without = listed_sets(&w)) || (strstr(text, "class ") && (without = filled_fields(&w))))) return without;
  if (strstr(text, "IgnoreCase") && (without = no_ignored_case(&w))) return without;
  if (strstr(text, " Make") && strstr(text, "class ") && (without = no_make_names(&w))) return without;
  if (strstr(text, "CompareOrdinal(") && (without = compared_apart(&w))) return without;
  if (strstr(text, "GetValueOrDefault") && strstr(text, "bool>") && (without = asked_or_false(&w))) return without;
  if (strstr(text, "Dictionary<") && strstr(text, "class ") && (without = pairs_kept(&w))) return without;
  if ((strstr(text, ".SkipLast(") || strstr(text, ".TakeLast(")) && (without = no_last_ones(&w))) return without;
  if ((strstr(text, "interface ") || strstr(text, "abstract ")) && strstr(text, "get;") && strstr(text, "class ") && (without = two_kinds_of_get(&w))) return without;
  without = strstr(text, "class") || strstr(text, "interface") ? properties(&w) : 0;
  if (without && !eq(without, text)) return without;
  if (strstr(text, "System.")) { /* new System.Text.StringBuilder(): new StringBuilder() */
    static const char *const inner[] = {"Text", "Collections", "Generic", "IO", "Linq", "Globalization", "RegularExpressions", "Diagnostics", 0};
    nhabits = 0;
    for (int i = 0; i + 2 < w.n; i++) if (same_word(&w, i, "System") && sign(&w, i + 1, '.') && !of_it(&w, i) && !same_word(&w, i - 1, "using") && !same_word(&w, i - 1, "namespace") && !same_word(&w, i - 1, "static")) {
      int k = i + 2;
      while (in_words(&w, k, inner) && sign(&w, k + 1, '.')) k += 2;
      cut_words(&w, i, k, "");
      i = k;
    }
    if (nhabits) return with_habits(text);
  }
  if (strstr(text, "LinkedList<") && strstr(text, "class ") && (without = no_links(&w))) return without;
  if (strstr(text, ">(") && strstr(text, "class ") && (without = general_ways(&w))) return without;
  if (strchr(text, '<') && strstr(text, "class ") && (without = no_generals(&w))) return without;
  if (strstr(text, "class ") && strstr(text, "static ") && (without = no_taken_names(&w))) return without;
  if (strstr(text, "class ") && (without = no_classes_within(&w))) return without;
  if (strstr(text, "GetType") && strstr(text, "class ") && (without = no_type_names(&w))) return without;
  if (strstr(text, "GetType().Name") && strstr(text, "interface ") && (without = no_face_names(&w))) return without;
  if ((strstr(text, "typeof(") || strstr(text, "GetType()")) && (strstr(text, "Type ") || strstr(text, "Type,") || strstr(text, "Type>")) && strstr(text, "class ") && (without = types_by_name(&w))) return without;
  if (strstr(text, "BitOperations.") && strstr(text, "class ") && (without = bits_counted(&w))) return without;
  if (strstr(text, "params (") && strstr(text, "class ") && (without = many_pairs(&w))) return without;
  if (strstr(text, "class ") && strstr(text, "static ") && (without = handed_ways(&w))) return without;
  if (strstr(text, "class ") && strchr(text, ':') && (without = names_of_families(&w))) return without;
  if (strstr(text, "class ") && (without = no_same_names(&w))) return without;
  if (strstr(text, "class ") && (without = no_many_makers(&w))) return without;
  if (strstr(text, "GeneratedRegex") || strstr(text, "partial ") || strstr(text, "readonly Regex") || strstr(text, "EnumerateRunes")) if ((without = made_regex(&w))) return without;
  if (strstr(text, "class ") && (without = twice_in(&w))) return without;
  if ((strstr(text, ".GroupBy(") || strstr(text, "class GroupOf")) && strstr(text, "class ") && (without = groups_kept(&w))) return without;
  if (strstr(text, "].CompareTo(") && strstr(text, "class ") && (without = compared_places(&w))) return without;
  if (strstr(text, "tring.Empty") && strstr(text, "class ") && (without = no_empty(&w))) return without;
  if (strstr(text, "=>") && strchr(text, '?') && strstr(text, "class ") && (without = either_way(&w))) return without;
  if (strstr(text, "class ") && (without = like_functions(&w))) return without;
  if (strstr(text, "Array.") && strstr(text, "class ") && (without = arrays_asked(&w))) return without;
  if (strstr(text, "bool TryParse(") && strstr(text, "class ") && (without = own_try_parse(&w))) return without;
  if (strstr(text, "default") && (strstr(text, "class ") || strstr(text, "enum ")) && (without = no_default(&w))) return without;
  if (strstr(text, "out ") && strstr(text, "class ") && (without = outs_apart(&w))) return without;
  if (strstr(text, "out ") && strstr(text, "&&") && strstr(text, "static ") && (without = out_behind(&w))) return without;
  if (strstr(text, "catch") && strstr(text, "when") && strstr(text, "class ") && (without = catch_kinds(&w))) return without;
  if (strstr(text, "is ") && strstr(text, "class ") && (without = no_ranges(&w))) return without;
  if (strstr(text, "=>") && strstr(text, " is ") && strstr(text, "static ") && (without = asked_and_named(&w))) return without;
  if ((strstr(text, "is int ") || strstr(text, "is var ")) && strstr(text, "class ") && (without = no_int_named(&w))) return without;
  if (strstr(text, "OrDefault(") && strstr(text, "class ") && (without = first_or(&w))) return without;
  if (strstr(text, "Comparer<") && strstr(text, "class ") && (without = compared_by(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "class ") && (without = thrown_by_name(&w))) return without;
  if (strstr(text, "NumberStyles") && strstr(text, "class ") && (without = styled_numbers(&w))) return without;
  if (strstr(text, ".Select(") && strstr(text, "class ") && (without = several_named(&w))) return without;
  if (strstr(text, "record ") && strstr(text, "class ") && (without = records_apart(&w))) return without;
  if (strstr(text, "TryParse") && strstr(text, "out _") && strstr(text, "class ") && (without = only_whether(&w))) return without;
  if (strstr(text, "struct ") && strstr(text, "static ") && (without = own_values(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "HashSet<") || strstr(text, "Dictionary<") || strstr(text, "ToHashSet(") || strstr(text, "Distinct(") || strstr(text, "MapOf") || strstr(text, "SetOf")) && (without = objects_as_keys(&w))) return without;
  if (strstr(text, "ToHashSet(") && strstr(text, "class ") && (without = set_made(&w))) return without;
  if (strstr(text, "new HashSet<") && strstr(text, "class ") && (without = set_of_itself(&w))) return without;
  if (strstr(text, "GroupBy(") && strstr(text, "class ") && (without = group_first_shown(&w))) return without;
  if ((strstr(text, "IntersectWith(") || strstr(text, "ExceptWith(")) && strstr(text, "class ") && (without = sets_met(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "==") || strstr(text, "!=") || strstr(text, "ReferenceEquals") || strstr(text, "Contains(") || strstr(text, "IndexOf(") || strstr(text, "Remove(")) && (without = same_objects(&w))) return without;
  if (strstr(text, "struct ") && strstr(text, "class ") && (without = struct_copies(&w))) return without;
  if (strstr(text, "struct ") && strstr(text, "class ") && (without = struct_zeros(&w))) return without;
  if (strstr(text, "record ") && strstr(text, "class ") && (without = record_bases(&w))) return without;
  if (strstr(text, "record ") && strstr(text, "class ") && (without = records_shown(&w))) return without;
  if (strstr(text, "ToString") && strstr(text, "class ") && (without = new_ones_shown(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "case ") && strstr(text, "class ") && (without = switch_to_ifs(&w))) return without;
  if (strstr(text, "foreach") && strstr(text, "class ") && (without = counted_each(&w))) return without;
  if ((strstr(text, "new(") || strstr(text, "new (")) && strstr(text, "class ") && (without = no_bare_new(&w))) return without;
  if (strstr(text, "for") && strstr(text, "class ") && (without = float_steps(&w))) return without;
  if (strstr(text, ".Zip(") && (without = zip_places(&w))) return without;
  if ((strstr(text, "double") || strstr(text, "float ") || strstr(text, "Math.") || strstr(text, "foreach")) && strstr(text, "static ") && (without = true_doubles(&w))) return without;
  if ((strstr(text, ".Append(") || strstr(text, ".Prepend(")) && strstr(text, "static ") && (without = one_more_item(&w))) return without;
  if (strstr(text, "foreach") && strstr(text, "Dictionary<") && strstr(text, "static ") && (without = maps_named(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "class ") && (without = own_and_library(&w))) return without;
  if (strstr(text, "class ") && (without = like_a_class(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "By(") || strstr(text, "SelectMany(") || strstr(text, "ToLookup(") || strstr(text, "ToDictionary(")) && (without = by_a_function(&w))) return without;
  if (strstr(text, "StringBuilder") && strstr(text, "static ") && (without = builders_added(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "get;") && strstr(text, "set;") && (without = static_props(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "Clone(") || strstr(text, "Dictionary<") || strstr(text, "Enumerable.Reverse(") || (strstr(text, "struct ") && (strstr(text, ".ToArray(") || strstr(text, ".ToList(")))) && (without = flat_copies(&w))) return without;
  if (strstr(text, "IComparer<") && strstr(text, "class ") && (without = comparers(&w))) return without;
  if (strstr(text, "By(") && strstr(text, "class ") && strstr(text, "? ") && (without = null_keys(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "ToString(\"R\"") || strstr(text, "Math.Sign(") || strstr(text, "class ") || strstr(text, "] ") || strstr(text, "null!") || strstr(text, "default!")) && (without = plain_forms(&w))) return without;
  if (strstr(text, " is ") && strstr(text, "&&") && strstr(text, "? ") && strstr(text, "class ") && (without = asked_behind(&w))) return without;
  if (strstr(text, "ToLookup(") && strstr(text, "class ") && (without = no_lookup(&w))) return without;
  if (strstr(text, "(this ") && (without = no_this_way(&w))) return without;
  if (strstr(text, "class ") && strstr(text, "new ") && (without = made_and_filled(&w))) return without;
  if ((strstr(text, "HashSet<") || strstr(text, "SortedSet<")) && strstr(text, "class ") && (without = sets_as_lists(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "required ") || strstr(text, "..") || strstr(text, "when") || strstr(text, "throw;") || strstr(text, "finally") || strstr(text, ".ToList()") || strstr(text, ".ToArray()") || strstr(text, "StringWriter") || strstr(text, "new[]")) && (without = no_newer(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "struct ")) && (without = first_makers(&w))) return without;
  if (strstr(text, "Convert.To") && strstr(text, "class ") && (without = no_bases(&w))) return without;
  if ((strstr(text, "is ") || strstr(text, ".OfType<")) && strstr(text, "class ") && (without = no_shapes_asked(&w))) return without;
  if (strstr(text, "await ") && strstr(text, "class ") && (without = no_async(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "class ") && (without = no_loose_switch(&w))) return without;
  if (strstr(text, "record ") && (strstr(text, " with {") || strstr(text, " with{")) && (without = no_with(&w))) return without;
  if (strstr(text, "record ") && (strstr(text, "interface ") || strstr(text, "IDisposable")) && (without = faced_records(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, " is ") || strstr(text, ":") || strstr(text, " as ") || strstr(text, "switch")) && (without = no_kinds(&w))) return without;
  if (strstr(text, "class ")) {
    if (strstr(text, "Enum.") && (without = no_enum_words(&w))) return without;
    if (strstr(text, " this[") && (without = no_indexers(&w))) return without;
    if ((strstr(text, ":P") || strstr(text, ":p") || strstr(text, "\"P") || strstr(text, "\"p")) && (without = no_percent(&w))) return without;
    if ((strstr(text, ":0") || strstr(text, ":#") || strstr(text, "ToString(\"")) && (without = no_patterns_of_numbers(&w))) return without;
    if ((strstr(text, ".Aggregate(") || strstr(text, ".Zip(")) && (without = no_folds(&w))) return without;
    if (strstr(text, "event ") && strstr(text, "EventHandler") && (without = its_handlers(&w))) return without;
    if (strstr(text, "event ") && strstr(text, "-=") && (without = dropped_handlers(&w))) return without;
    if (strstr(text, "event ") && (without = no_events(&w))) return without;
    if (strstr(text, "goto ") && (without = no_goto_case(&w))) return without;
    if ((strstr(text, "Stream") || strstr(text, "StringReader") || strstr(text, "TextReader") || strstr(text, "File.OpenText") || strstr(text, "File.CreateText") || strstr(text, "File.AppendText")) && (without = no_streams(&w))) return without;
    if (strstr(text, "StringBuilder") && (without = plain_builder(&w))) return without;
    if ((without = no_bare_blocks(&w))) return without;
    if (((strstr(text, ".OrderBy") && strstr(text, ").First")) || strstr(text, ".Average(") || strstr(text, "xBy(") || strstr(text, "nBy(")) && (without = best_of_all(&w))) return without;
    if (strstr(text, "] ") && (without = lists_apart(&w))) return without;
    if (strstr(text, "SelectMany(") && strstr(text, "OrderBy") && (without = many_in_order(&w))) return without;
    if (strstr(text, ".Select(") && (without = no_nested(&w))) return without;
    if ((without = sums_first(&w))) return without;
  }
  if ((strstr(text, "Func<") || strstr(text, "Action") || strstr(text, "Predicate<") || strstr(text, "Comparison<") || strstr(text, "delegate ")) && strstr(text, "class ") && (without = no_funcs(&w))) return without;
  if (strstr(text, "throw ") && (without = thrown_later(&w))) return without;
  if (strstr(text, "from ") && strstr(text, " in ") && strstr(text, "class ") && (without = no_query(&w))) return without;
  if (strstr(text, "class ") && (strstr(text, "new {") || strstr(text, "new{") || strstr(text, "new\n")) && (without = no_nameless(&w))) return without;
  if (strstr(text, "GetHashCode") && strstr(text, "quals(") && (without = no_equals(&w))) return without;
  if (strstr(text, ".TryGetValue(") && strstr(text, "class ") && (strstr(text, ",(") || strstr(text, ", (")) && (without = got_pair(&w))) return without;
  if ((strstr(text, "(decimal") || strstr(text, ",decimal") || strstr(text, ", decimal")) && (strstr(text, "<(") || strstr(text, "new (") || strstr(text, "new(")) && strstr(text, "class ") && (without = no_tuples(&w))) return without;
  if ((strstr(text, "decimal") || strstr(text, "Decimal") || strstr(text, "5m") || strstr(text, "0m") || strstr(text, "1m") || strstr(text, "9m")) && strstr(text, "class ") && (without = no_decimal(&w))) return without;
  if (strstr(text, "BigInteger") && strstr(text, "class ") && (without = no_big(&w))) return without;
  if ((strstr(text, "DateTime") || strstr(text, "DateOnly") || strstr(text, "TimeSpan")) && strstr(text, "class ") && (without = no_dates(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "struct ")) && (without = each_field(&w))) return without;
  if (strstr(text, "implicit") && strstr(text, "operator") && (without = several_ways_in(&w))) return without;
  if (strstr(text, "implicit") && strstr(text, "operator") && (without = conversions(&w))) return without;
  if (strstr(text, "Regex.Escape(") && strstr(text, "class ") && (without = escaped_texts(&w))) return without;
  if (strstr(text, "Regex") && strstr(text, "static ") && (without = made_patterns(&w))) return without;
  if (strstr(text, "? ") && strstr(text, "class ") && (without = null_counts(&w))) return without;
  if (strstr(text, "Console.") && (without = shown_nulls(&w))) return without;
  if ((strstr(text, "?>") || strstr(text, "?,") || strstr(text, "?[") || strstr(text, "? ")) && strstr(text, "class ") && (without = no_questions(&w))) return without;
  if (strstr(text, "ref ") && strstr(text, "class ") && (without = no_refs(&w))) return without;
  if (strstr(text, "static ") && (without = set_in_if(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "get;") && (without = no_static_get(&w))) return without;
  if ((strstr(text, "static readonly") || strstr(text, "const ")) && (without = shared_ones(&w))) return without;
  if (strstr(text, "DateTime.") && strstr(text, "static ") && (without = no_calendar(&w))) return without;
  if (strstr(text, "operator") && strstr(text, "static ") && (without = no_operators(&w))) return without;
  if ((strstr(text, "File.") || strstr(text, "Path.") || strstr(text, "Directory.")) && strstr(text, "static ") && (without = with_files(&w))) return without;
  if ((strstr(text, "Encoding.UTF8") || strstr(text, "UTF8Encoding(")) && strstr(text, "class ") && (without = no_encoding(&w))) return without;
  if (strstr(text, "try") && strstr(text, "class ") && (without = bare_try(&w))) return without;
  if (strstr(text, "try") && strstr(text, "catch") && strstr(text, "class ") && (strchr(text, '/') || strchr(text, '%')) && (without = divides_throw(&w))) return without;
  if (strstr(text, "try") && strstr(text, "catch") && strstr(text, ".Parse(") && (without = parse_throws(&w))) return without;
  if (strstr(text, "try") && strstr(text, "catch") && strstr(text, "class ") && (without = reads_throw(&w))) return without;
  if (strstr(text, ".Add(") && strstr(text, "Dictionary<") && strstr(text, "class ") && (without = added_twice(&w))) return without;
  if (strstr(text, "record Made") && strstr(text, ".Item") && (without = item_names(&w))) return without;
  if (strstr(text, "enum ") && (without = kind_itself(&w))) return without;
  if (strstr(text, "enum ") && (without = fields_themselves(&w))) return without;
  if (strstr(text, ".GroupBy(") && (without = first_group(&w))) return without;
  if (strstr(text, "har.IsAscii") && strstr(text, "static ") && (without = ascii_letters(&w))) return without;
  if (strstr(text, "class ") && strstr(text, "=>") && (without = own_properties(&w))) return without;
  if (strstr(text, " is ") && strstr(text, " or ") && (without = kinds_apart(&w))) return without;
  if (strstr(text, "??") && strstr(text, "new") && strchr(text, ':') && (without = choices_apart(&w))) return without;
  if (strstr(text, "new Dictionary<") && strstr(text, "class ") && (without = no_empty_round(&w))) return without;
  if (strstr(text, "new Dictionary<") && (without = tables_apart(&w))) return without;
  if (strstr(text, "out ") && strstr(text, "class ") && strstr(text, "=>") && (without = outs_in_lambdas(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "out ") && strstr(text, "override ") && (without = outs_of_families(&w))) return without;
  if (strstr(text, "throw ") && ((strstr(text, " switch") && (without = switch_throws(&w))) || (without = throw_first(&w)) || (without = throw_apart(&w)) || (without = lambda_apart(&w)) || (without = table_apart(&w)) || (without = table_first(&w)) || (strstr(text, "catch") && ((without = said_apart(&w)) || (without = choices_apart(&w)))) || (strstr(text, "finally") && (without = finally_apart(&w))))) return without;
  if ((strstr(text, "=>{") || strstr(text, "=> {") || strstr(text, "=>\n") || strstr(text, "=>\r")) && strstr(text, "static ") && (without = lambda_apart(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "class ") && strstr(text, "Main") && (without = with_defaults(&w))) return without; /* as long as Add gives an Order, not a Result */
  if (strstr(text, "static ") && strstr(text, "throw ") && strstr(text, "Main") && strstr(text, "class ") && (without = kept_by_all(&w))) return without; /* and again below */
  if (strstr(text, "throw ") && strstr(text, "Exception") && (without = own_throws(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "Exception") && (without = no_throw(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "Exception") && (without = main_throws(&w))) return without;
  if (strstr(text, "StringComparer") && (without = no_comparer(&w))) return without;
  if ((strstr(text, "Console.") || strstr(text, "Invariant") || strstr(text, "Environment.NewLine") || strstr(text, "RegexOptions") || strstr(text, "Trim")) && (without = no_console(&w))) return without;
  if (strstr(text, "TryGetValue") && (without = got_value(&w))) return without;
  if (strstr(text, "new List") && (without = more_of(&w))) return without;
  if (strstr(text, "].AddRange") && (without = all_added(&w))) return without;
  if (strstr(text, "class ") && (without = loud_fields(&w))) return without;
  if (strstr(text, ".OrderBy") && (without = one_time_order(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "enum ") && (without = not_all(&w))) return without;
  if (strstr(text, "switch") && strstr(text, "=> (") && strstr(text, "class ") && (without = switch_parts(&w))) return without;
  if (strstr(text, ".Select((") && strstr(text, "class ") && (without = places_first(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "static ")) && (strstr(text, "<(") || strstr(text, ",(") || strstr(text, ", (") || strstr(text, " (")) && (without = no_tuples(&w))) return without;
  if (strstr(text, "class ") && (without = no_wraps(&w))) return without;
  if (strstr(text, "class ") && strchr(text, '\'') && (without = no_char_ints(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "static ")) && (without = other_ways(&w))) return without;
  if (strstr(text, "yield ") && strstr(text, "IEnumerable<") && (without = no_yield(&w))) return without;
  if (strstr(text, "record ") && (strstr(text, " with {") || strstr(text, " with{")) && (without = no_with(&w))) return without;
  if ((strstr(text, "static ") || strstr(text, "class ")) && strchr(text, ':') && (without = no_names(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "static ")) && (strstr(text, "Array.Fill(") || strstr(text, "default(") || strstr(text, "default;")) && (without = filled_all(&w))) return without;
  if (strstr(text, "PriorityQueue<") && (without = no_queue(&w))) return without;
  if (strstr(text, "static readonly") && strstr(text, "record ") && (without = records_kept(&w))) return without;
  if ((strstr(text, "class ") || strstr(text, "static ")) && strchr(text, '(') && (without = no_inner(&w))) return without;
  if (strstr(text, "static ") && (without = no_keyword(&w))) return without;
  if (strstr(text, "static ") && (strstr(text, " Err(") || strstr(text, " Ok(") || strstr(text, " Some(") || strstr(text, " Set(") || strstr(text, " Map(") || strstr(text, " Try(")) && (without = no_err(&w))) return without;
  if (strstr(text, "throw ") && strstr(text, "Exception") && strstr(text, "catch") && (without = as_results(&w))) return without;
  if (!strstr(text, "throw ") && !strstr(text, "catch") && strstr(text, "match(Attempt") && strstr(text, "class ") && (without = never_failed(&w))) return without;
  if (strstr(text, "new ") && strchr(text, '=') && (without = filled_field(&w))) return without;
  if (strstr(text, "new KeyValuePair") && (without = own_pairs(&w))) return without;
  if (strstr(text, "static ") && (without = no_overloads(&w))) return without;
  if (strstr(text, "out ") && strchr(text, '{') && (without = no_outs(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "Main") && strstr(text, "class ") && (without = statics_joined(&w))) return without;
  if (strstr(text, "class ") && strchr(text, ':') && !base_is_in_ && (without = bases_said(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "Main") && strstr(text, "class ") && (without = kept_by_all(&w))) return without;
  if (strstr(text, "static ") && strstr(text, "Main") && (without = in_state(&w))) return without;
  if (strchr(text, '=') && strchr(text, '(') && (without = with_defaults(&w))) return without;
  if (strchr(text, '[') && strchr(text, ',') && (without = whole_tables(&w))) return without;
  if (strstr(text, "Random") && (without = dice_of(&w))) return without;
  if (strstr(text, ".Sort(") && (without = ordered_by_one(&w))) return without;
  if (strstr(text, ".Sort(") && (without = sorted_by_two(&w))) return without;
  if (strstr(text, ".Last") && (without = last_one(w.s))) return without;
  if (strstr(text, "params ") && (without = many_given(&w))) return without;
  if ((strstr(text, "const ") || strstr(text, "static readonly ")) && (without = named_constants(&w))) return without;
  if ((text[0] == '[' || strstr(text, "\n[") || strstr(text, " [")) && (without = no_notes(&w))) return without;
  if ((strstr(text, "SortedDictionary<") || strstr(text, "SortedSet<")) && (without = kept_sorted(&w))) return without;
  if ((strstr(text, "SortedDictionary<") || strstr(text, "SortedSet<")) && strstr(text, "class ") && (without = sorted_tables(&w))) return without;
  if ((strstr(text, " is <") || strstr(text, " is >") || strstr(text, " or >") || strstr(text, " or <") || strstr(text, " is not <") || strstr(text, " is not >")) && (without = in_range(text))) return without;
  if ((strstr(text, "new()") || strstr(text, "new(")) && (without = new_of_a_type(&w))) return without;
  if (strstr(text, "StringBuilder ") && (without = shared_builders(&w))) return without;
  if ((strstr(text, "Stack<") || strstr(text, "Queue<")) && (without = from_the_top(&w)) && !eq(without, text)) return without;
  if ((strstr(text, "class ") || strstr(text, "struct ")) && (without = small_like_a_field(&w)) && !eq(without, text)) return without;
  if (strstr(text, "class ") && (without = named_like_a_field(&w)) && !eq(without, text)) return without;
  if ((strstr(text, "double") || strstr(text, "float") || strstr(text, "decimal") || strstr(text, "var ") || strstr(text, "<int>()") || strstr(text, "<long>()")) && (without = said_real(&w)) && !eq(without, text)) return without;
  if ((strstr(text, "MaxBy(") || strstr(text, "MinBy(") || strstr(text, "Math.Sign(") || strstr(text, "Range(") || strstr(text, ")]++") || strstr(text, ")]--") || strstr(text, "new List<") || strstr(text, "FromUtf32(") || strstr(text, ".Sort(") || strstr(text, "out ") || strstr(text, "(++") || strstr(text, "CompareOrdinal(") || strstr(text, "(--") || strstr(text, "foreach (var (") || strstr(text, "foreach(var (") || strstr(text, ")] ")) && (without = plain_ways(text)) && !eq(without, text)) return without;
  if (strstr(text, ")[^1]")) { /* s.Split(' ')[^1]: s.Split(' ').Last(), also in $"{...}" */
    nhabits = 0;
    for (int i = 0; i < w.n; i++) {
      if (sign(&w, i, ')') && i + 4 < w.n && sign(&w, i + 1, '[') && sign(&w, i + 2, '^') && same_word(&w, i + 3, "1") && sign(&w, i + 4, ']') && (!sign(&w, i + 5, '=') || pair(&w, i + 5, "=="))) cut_words(&w, i + 1, i + 5, ".Last()");
      if (sign(&w, i, '"') && text[w.w[i].from] == '$') for (int k = w.w[i].from; k + 5 < w.w[i].to; k++) if (!strncmp(text + k, ")[^1]", 5)) { Habit h = {k + 1, k + 5, ".Last()"}; ADD(habits_, nhabits, h); }
    }
    if (nhabits) return with_habits(text);
  }
  if (strstr(text, "new ")) { /* $"{new Dog(3).Say()}": $"{Dog(3).Say()}" */
    nhabits = 0;
    for (int i = 0; i < w.n; i++) if (sign(&w, i, '"') && text[w.w[i].from] == '$') {
      int inside = 0;
      for (int k = w.w[i].from + 2; k < w.w[i].to - 1; k++) {
        if (text[k] == '{' && !inside && text[k + 1] == '{') { k++; continue; }
        if (text[k] == '"' && inside) { k = text_end(text, k - (text[k - 1] == '$')) - 1; continue; }
        inside += text[k] == '{' ? 1 : text[k] == '}' && inside ? -1 : 0;
        if (!inside || strncmp(text + k, "new ", 4) || name_sign(text[k - 1]) || !isupper((unsigned char)text[k + 4])) continue;
        int e = k + 4;
        while (name_sign(text[e])) e++;
        char *name = slice(text, k + 4, e);
        if (text[e] != '(' || eq(name, "StringBuilder") || eq(name, "String")) continue;
        Habit h = {k, k + 4, ""};
        if (text[e + 1] == ')' && made_empty(&w, name)) h = (Habit){k, e, fmt("make_%s", small_name(name))};
        ADD(habits_, nhabits, h);
      }
    }
    if (nhabits) return with_habits(text);
  }
  if (strstr(text, "class ") && (without = kept_words(&w))) return without;
  if (strstr(text, "static") && (without = fixed_values(&w)) && !eq(without, text)) return without;
  if (strstr(text, "char ") && (without = letters(&w)) && !eq(without, text)) return without;
  nhabits = 0;
  for (int i = 1; i + 3 < w.n; i++) if (sign(&w, i, '{') && sign(&w, i - 1, 'a') && same_word(&w, i + 1, "get") && sign(&w, i + 2, ';')) { /* string Owner{get;set;} */
    int c = closing(&w, i, w.n);
    bool plain_ = c < w.n;
    for (int k = i + 1; k < c; k++) plain_ &= sign(&w, k, ';') || same_word(&w, k, "get") || same_word(&w, k, "set") || same_word(&w, k, "init") || in_words(&w, k, (const char *const[]){"private", "protected", "internal", 0});
    if (plain_ && sign(&w, c + 1, '=') && isupper((unsigned char)*word_at(&w, i - 1)) && !word_at(&w, i - 1)[1]) { cut_words(&w, i - 1, c + 1, small_name(word_at(&w, i - 1))); i = c; } /* int N{get;}=3; is no constant */
    else if (plain_) { Habit k = {w.w[i - 1].to, w.w[c].to, sign(&w, c + 1, '=') ? "" : ";"}; ADD(habits_, nhabits, k); i = c; }
  }
  for (int i = 1; i + 5 < w.n; i++) if (sign(&w, i, '{') && sign(&w, i - 1, 'a') && same_word(&w, i + 1, "get") && (sign(&w, i + 2, '{') || pair(&w, i + 2, "=>"))) { /* int Count{get{return this.items.length();}}: int Count=>this.items.length(); */
    int c = closing(&w, i, w.n), a = sign(&w, i + 2, '{') ? i + 4 : i + 4, s = find_sign(&w, a, c, ';'), e = sign(&w, i + 2, '{') ? s + 2 : s + 1;
    if (c >= w.n || s >= c || (sign(&w, i + 2, '{') && (!same_word(&w, i + 3, "return") || !sign(&w, s + 1, '}')))) continue;
    if (same_word(&w, e, "private")) e++;
    if (same_word(&w, e, "set") && sign(&w, e + 1, ';')) e += 2;
    if (e != c) continue;
    cut_words(&w, i, c + 1, fmt("=>%s;", part(&w, a, s)));
    i = c;
  }
  for (int i = 3; i + 4 < w.n; i++) if ((same_word(&w, i, "IComparable") || same_word(&w, i, "IEquatable")) && sign(&w, i + 1, '<') && sign(&w, i + 2, 'a') && sign(&w, i + 3, '>') && strchr(":,", w.w[i - 1].k)) { /* class V:IComparable<V>{: its CompareTo is a function as any other */
    bool more = sign(&w, i + 4, ',');
    if (more) cut_words(&w, i, i + 5, "");
    else { Habit k = {w.w[i - 1].from, w.w[i + 3].to, ""}; ADD(habits_, nhabits, k); }
    break;
  }
  for (int i = 0; i + 3 < w.n; i++) if ((same_word(&w, i, "class") || same_word(&w, i, "struct")) && sign(&w, i + 1, 'a')) { /* struct P{int x,y;}: struct P{int x;int y;} */
    int o = i + 2;
    while (o < w.n && !strchr("{;(", w.w[o].k)) o++;
    int c = sign(&w, o, '{') ? closing(&w, o, w.n) : w.n;
    if (c >= w.n) continue;
    for (int k = o + 1; k < c; k++) {
      if (sign(&w, k, '{') || sign(&w, k, '(')) { int z = closing(&w, k, c); if (z >= c) break; k = z; continue; }
      if (!sign(&w, k, 'a') || !strchr("{};", w.w[k - 1].k)) continue;
      int e = find_sign(&w, k, c, ';'), z = find_sign(&w, k, e, ','), name = z - 1;
      bool names_ = e < c && z < e && name > k && strchr("a>]?", w.w[name - 1].k) && sign(&w, name, 'a');
      for (int m = k; m < name && names_; m++) names_ = strchr("a.<>,[]?", w.w[m].k) != 0;
      for (int m = z; m < e && names_; m += 2) names_ = sign(&w, m, ',') && sign(&w, m + 1, 'a');
      if (!names_ || (e - z) % 2) continue;
      char *type = part(&w, k, name);
      Buf b = {0};
      put(&b, fmt("%s %s;", type, word_at(&w, name)));
      for (int m = z; m < e; m += 2) put(&b, fmt("%s %s;", type, word_at(&w, m + 1)));
      cut_words(&w, k, e + 1, b.p);
      k = e;
    }
  }
  for (int i = 0; i + 3 < w.n; i++) if (same_word(&w, i, "record") && (!i || strchr("a;}", w.w[i - 1].k))) { /* record Point(int X,int Y); */
    int at = i + 1 + (same_word(&w, i + 1, "struct") || same_word(&w, i + 1, "class")), c = sign(&w, at, 'a') && sign(&w, at + 1, '(') ? closing(&w, at + 1, w.n) : w.n, from = i;
    static const char *const before_[] = {"public", "internal", "private", "sealed", "readonly", 0};
    if (c >= w.n || !(sign(&w, c + 1, ';') || sign(&w, c + 1, '{'))) continue;
    while (from > 0 && in_words(&w, from - 1, before_)) from--;
    Buf b = {0};
    put(&b, fmt("struct %s{", word_at(&w, at)));
    for (int k = at + 2, z; k < c; k = z + 1) { z = comma_between(&w, k, c); put(&b, fmt("%s;", part(&w, k, z))); }
    cut_words(&w, from, c + 2, sign(&w, c + 1, ';') ? fmt("%s}", b.p) : b.p);
    i = c + 1;
  }
  if (nhabits || chained(&w)) return with_habits(text);
  for (int i = 0; i < w.n;) {
    int k = i;
    if ((same_word(&w, i, "using") || same_word(&w, i, "import") || same_word(&w, i, "namespace")) && sign(&w, i + 1, 'a')) {
      k = path_end(&w, i + 1) + 1;
      if (sign(&w, k, '.') && sign(&w, k + 1, '*')) k += 2;
      if (sign(&w, k, ';')) { cut_words(&w, i, k + 1, ""); i = k + 1; continue; }
      if (sign(&w, k, '{') && closing(&w, k, w.n) < w.n) { int e = closing(&w, k, w.n); cut_words(&w, i, k + 1, ""); cut_words(&w, e, e + 1, ""); return with_habits(text); }
      k = i;
    }
    if (sign(&w, i, '[') && sign(&w, i + 1, 'a')) { /* [Flags]enum ... */
      static const char *const plain[] = {"Flags", "Serializable", "Obsolete", "MethodImpl", "DebuggerDisplay", 0};
      int c = closing(&w, i, w.n);
      if (c + 1 < w.n && in_words(&w, i + 1, plain)) { cut_words(&w, i, c + 1, ""); i = c + 1; continue; }
    }
    while (in_words(&w, k, extra)) k++;
    if (same_word(&w, k, "class") && sign(&w, k + 1, 'a') && sign(&w, k + 2, '{') && n < 16) {
      int e = closing(&w, k + 2, w.n);
      if (e < w.n && stands_alone_(&w, k + 3, e)) { names[n++] = word_at(&w, k + 1); cut_words(&w, i, k + 3, ""); cut_words(&w, e, e + 1, ""); i = e + 1; continue; }
    }
    Piece p = piece_at(&w, i, w.n, true);
    i = p.b > i ? p.b : i + 1;
  }
  if (n) for (int i = 0; i + 2 < w.n; i++) if (sign(&w, i + 1, '.') && sign(&w, i, 'a') && !of_it(&w, i)) for (int k = 0; k < n; k++) if (same_word(&w, i, names[k])) cut_words(&w, i, i + 2, ""); /* Program.twice(2) */
  if (n) for (int i = 0; i < w.n; i++) if (sign(&w, i, '"') && w.s[w.w[i].from] == '$') for (int c = w.w[i].from + 2, in = 0; c < w.w[i].to; c++) { /* and in $"{Program.twice(2)}" */
    in += w.s[c] == '{' ? 1 : w.s[c] == '}' ? -1 : 0;
    for (int k = 0; k < n && in > 0; k++) { int m = (int)strlen(names[k]); if (!strncmp(w.s + c, names[k], (size_t)m) && w.s[c + m] == '.' && !name_sign(w.s[c - 1]) && w.s[c - 1] != '.') { Habit h = {c, c + m + 1, ""}; ADD(habits_, nhabits, h); } }
  }
  if (!nhabits) static_ones(&w); /* first what is around everything */
  return with_habits(text);
}
static char *tidy_once(char *text);
/* struct Parser{int index_of(int v){...}}: this name belongs to the program. s.index_of(x) is s.find(x) only where nobody wrote an own one. own names are covered while the habits are put right */
static const char *const taken_[] = {"any", "equals", "indexOf", "index_of", "lastIndexOf", "last_index_of", "ljust", "rjust", "order_by", "padEnd", "padStart", "pad_left", "pad_right", "rfind", "slice", "sorted", "substr", "substring", "toSorted", "Any", "Equals", "GetLength", "IndexOf", "LastIndexOf", "Order", "OrderBy", "OrderByDescending", "PadLeft", "PadRight", "Remove", "Sorted", "Substring", 0};
static char *called(const char *text, const char *name, const char *new_, bool bare) { /* wherever name( stands, bare: not x.name(. 0: nowhere */
  Buf b = {0};
  size_t n = strlen(name);
  bool any = false;
  for (int i = 0; text[i];) {
    if (!strncmp(text + i, name, n) && (text[i + n] == '(' || (text[i + n] == ' ' && text[i + n + 1] == '(')) && (!i || (!name_sign(text[i - 1]) && !(bare && text[i - 1] == '.')))) { put(&b, new_); i += (int)n; any = true; }
    else put_n(&b, text + i++, 1);
  }
  return any ? b.p : 0;
}
static int wrote_own(const char *text, const char *name) { /* 2: struct A{int name(){...}} or int A.name(){...}. 1: int name(){...} */
  if (!strstr(text, name)) return 0;
  int own = 0;
  Words w = words_of(fmt("%s", text));
  for (int i = 0; i < w.n;) {
    Piece p = piece_at(&w, i, w.n, true), hit;
    i = p.b > i ? p.b : i + 1;
    if (p.k == 'f' && p.name > p.path && same_word(&w, p.name, name)) return 2;
    if (is_holder(&p) && inside_named(&w, &p, name, &hit) && hit.k == 'f') return 2;
    if (p.open >= 0 && p.name == p.path && p.name >= 0 && !is_holder(&p) && same_word(&w, p.name, name) && sign(&w, p.name + 1, '(')) own = 1;
  }
  return own;
}
static char *tidy(char *text) { /* 0: there was nothing to do */
  char *better = 0;
  bool covered[sizeof taken_ / sizeof *taken_] = {0}, any = false;
  for (int t = 0; taken_[t]; t++) {
    const char *name = taken_[t];
    char *now = better ? better : text, *more;
    if (!strstr(now, name) || strstr(now, fmt("%s<", name))) continue; /* int IndexOf<T>(...) gets another name first */
    if (eq(name, "Order") && (strstr(now, "class Order") || strstr(now, "record Order") || strstr(now, "struct Order") || strstr(now, "enum Order"))) continue;
    int own = wrote_own(now, name);
    bool big = isupper((unsigned char)*name);
    const char *name_ = big ? small_name(name) : name; /* a file that is there already has it as index_of */
    for (int i = 0; i < nfiles && own < 2; i++) { int there = wrote_own(files[i]->text, name_); if (there > own) own = there; }
    if (own && (more = called(now, name, fmt("own__%s", name_), own == 1))) { better = more; covered[t] = true; any |= big; }
  }
  unsigned long long seen[1000];
  base_is_in_ = false;
  for (int i = 0; i < 1000; i++) { /* one habit can stand in another */
    char *more = tidy_once(better ? better : text);
    if (!more) break;
    better = more;
    any = true;
    seen[i] = 1469598103934665603ull; /* two functions that change places again and again: enough */
    for (const char *c = more; *c; c++) if (!isspace((unsigned char)*c)) seen[i] = (seen[i] ^ (unsigned char)*c) * 1099511628211ull;
    int same = 0;
    for (int k = 0; k < i; k++) same += seen[k] == seen[i];
    if (same > 3) break;
  }
  if (!any) return 0;
  for (int t = 0; taken_[t]; t++) if (covered[t]) {
    const char *name = isupper((unsigned char)*taken_[t]) ? small_name(taken_[t]) : taken_[t];
    char *more = called(better, fmt("own__%s", name), name, false);
    if (more) better = more;
  }
  return better;
}
static char *tidy_once(char *text) {
  char *quotes = unwrapped(text);
  if (quotes || (quotes = plain_quotes(text))) return quotes;
  if ((quotes = joined_text(text)) || (quotes = pattern_text(text)) || (quotes = maybe_lists(text)) || (quotes = other_escapes(text))) return quotes;
  Words w = words_of(fmt("%s", text));
  nhabits = 0;
  for (int i = 0; i < w.n;) { Piece p = piece_at(&w, i, w.n, true); top_piece = &p; tidy_piece(&w, &p); i = p.b > i ? p.b : i + 1; }
  return with_habits(text);
}
static bool same_file(const char *a, const char *b) { for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++) {} return !*a && !*b; } /* for Windows and Mac */
static char *told_apart(char *text) { /* struct Bill and a function bill would be one file on Windows and Mac: the function gets another name, wherever it is called. 0: there is nothing to do */
  Words w = words_of(text);
  char **types = 0, **functions = 0, **constants = 0;
  bool *makes = 0;
  int ntypes = 0, nfunctions = 0, nmakes = 0, nconstants = 0;
  for (int i = 0; i < w.n;) {
    Piece p = piece_at(&w, i, w.n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.name < 0 || p.name != p.path || !strchr("sefc", p.k)) continue;
    char *name = word_at(&w, p.name);
    if (p.k == 'c') ADD(constants, nconstants, name);
    if (p.k != 'f') { ADD(types, ntypes, name); continue; }
    bool old = false;
    for (int k = 0; k < nfiles; k++) old |= eq(files[k]->base, name);
    if (old) continue;
    ADD(functions, nfunctions, name);
    ADD(makes, nmakes, (p.name > 0 && same_file(word_at(&w, p.name - 1), name)));
  }
  for (int i = 0; i < nfiles; i++) if (isupper((unsigned char)*files[i]->base)) ADD(types, ntypes, files[i]->base);
  nhabits = 0;
  for (int f = 0; f < nfunctions; f++) for (int t = 0; t < ntypes; t++) {
    char *name = functions[f], *new_ = fmt(makes[f] ? "make_%s" : "%s_of", name);
    if (!same_file(name, types[t]) || eq(name, types[t]) || isupper((unsigned char)*name)) continue;
    if (strstr(text, new_)) new_ = fmt("%s_it", name);
    if (strstr(text, new_)) break;
    size_t n = strlen(name);
    for (int i = 0; i < w.n; i++) {
      if (same_word(&w, i, name) && sign(&w, i + 1, '(') && !of_it(&w, i)) cut_words(&w, i, i + 1, new_);
      if (sign(&w, i, '"') && w.s[w.w[i].from] == '$') for (int c = w.w[i].from + 2, in = 0; c < w.w[i].to; c++) { /* $"{bill(order)}" */
        in += w.s[c] == '{' ? 1 : w.s[c] == '}' ? -1 : 0;
        if (in > 0 && !strncmp(w.s + c, name, n) && w.s[c + n] == '(' && !name_sign(w.s[c - 1]) && w.s[c - 1] != '.') { Habit h = {c, c + (int)n, new_}; ADD(habits_, nhabits, h); }
      }
    }
    put(&notes, fmt("%s is %s now: %s and %s would be one file on Windows and Mac\n", name, new_, types[t], name));
    break;
  }
  for (int c = 0; c < nconstants; c++) for (int t = 0; t < ntypes; t++) { /* struct Stop and STOP=Pattern("..."); */
    char *name = constants[c], *new_ = fmt("%s_VALUE", name);
    if (!same_file(name, types[t]) || eq(name, types[t]) || !isupper((unsigned char)name[1])) continue;
    if (strstr(text, new_)) break;
    size_t n = strlen(name);
    for (int i = 0; i < w.n; i++) {
      if (same_word(&w, i, name) && !of_it(&w, i)) cut_words(&w, i, i + 1, new_);
      if (sign(&w, i, '"') && w.s[w.w[i].from] == '$') for (int k = w.w[i].from + 2, in = 0; k < w.w[i].to; k++) {
        in += w.s[k] == '{' ? 1 : w.s[k] == '}' ? -1 : 0;
        if (in > 0 && !strncmp(w.s + k, name, n) && !name_sign(w.s[k + n]) && !name_sign(w.s[k - 1]) && w.s[k - 1] != '.') { Habit h = {k, k + (int)n, new_}; ADD(habits_, nhabits, h); }
      }
    }
    put(&notes, fmt("%s is %s now: %s and %s would be one file on Windows and Mac\n", name, new_, types[t], name));
    break;
  }
  return nhabits ? with_habits(text) : 0;
}
static void take_apart(const char *root) { /* a file with several definitions, as in other languages: each gets its own. whatever is unclear stays as it is, and the parser says so */
  for (int i = 0; i < nfiles; i++) {
    File *f = files[i];
    char *better = tidy(f->text);
    if (better) {
      f->text = packed_text(better);
      keep_before(root, f->path, 0);
      FILE *out = fopen(fmt("%s/%s", root, f->path), "wb");
      if (out) { fputs(f->text, out); fclose(out); }
    }
    if ((better = told_apart(f->text))) f->text = better;
    char *text = fmt("%s", f->text), **names = 0;
    Words w = words_of(text);
    int n = 0;
    bool clear = true, stays = false, parts = false, near_ = false; /* parts: int Point.sum(){...} behind struct Point{...}. near_: calc.fractal holds a Calc. on Windows and Mac that is the same file */
    Buf again_ = {0}; /* those that had a file: what was written last counts */
    for (int j = 0; j < w.n && clear;) {
      Piece p = piece_at(&w, j, w.n, true);
      j = p.b > j ? p.b : j + 1;
      if (p.k == 't' && n) continue;
      if (p.k == 'f' && p.path >= 0 && p.name == p.path + 2) {
        bool there = false;
        for (int k = 0; k < n; k++) there |= eq(names[k], word_at(&w, p.path));
        for (int k = 0; k < nfiles; k++) there |= k != i && eq(files[k]->dir, f->dir) && eq(files[k]->base, word_at(&w, p.path));
        if (!there && n) report(f, w.w[p.path].from, fmt("there is no struct %s, so nothing can be added to it", word_at(&w, p.path)));
        clear = parts = there;
        continue;
      }
      if (!strchr("sefc", p.k) || p.name != p.path || p.name < 0) { clear = false; break; }
      char *name = word_at(&w, p.name);
      for (int k = 0; k < n; k++) if (clear && same_file(names[k], name)) { report(f, w.w[p.name].from, fmt(eq(names[k], name) ? "%s is defined twice: there is no overloading, give the second one another name" : "%s and %s would be the same file on Windows and Mac: give one of them another name", names[k], name)); clear = false; }
      for (int k = 0; k < nfiles; k++) if (k != i && eq(files[k]->dir, f->dir) && same_file(files[k]->base, name)) { clear &= eq(files[k]->base, name); put(&again_, fmt(" %s", name)); }
      if (eq(name, f->base)) stays = true;
      else near_ |= same_file(name, f->base);
      ADD(names, n, name);
    }
    if (!clear || !n || (n == 1 && !parts && (stays || again_.n))) continue; /* one that is named like something else: the file gets the name of what it holds */
    char *back = need(4096);
    if (!getcwd(back, 4096) || chdir(root)) { free(back); continue; }
    files[i--] = files[--nfiles];
    keep_before(".", f->path, 0);
    Buf was = {0}, is = {0};
    bool inner_main = false;
    read_whole(f->path, &was);
    if (near_) remove(f->path);
    its_folder = f->dir;
    written_in = f->path;
    change(fmt("%s", f->text));
    its_folder = written_in = 0;
    if ((near_ || parts) && problems.p) { FILE *out = fopen(f->path, "wb"); if (out) { fputs(f->text, out); fclose(out); } }
    else if (!stays && !near_ && !problems.p) { /* main can have stood inside of what the file is named for now: then it was written there a moment ago */
      read_whole(f->path, &is);
      if (is.n == was.n && !memcmp(is.p ? is.p : "", was.p ? was.p : "", is.n)) remove(f->path); else inner_main = true;
    }
    if (chdir(back)) {}
    free(back);
    if (n == 1 && stays) put(&notes, fmt("%s: a function stands inside of its struct, so it is there now\n", f->path));
    else if (n == 1 && !inner_main) put(&notes, fmt("%s: a file is named like its definition, so it is %s%s%s.fractal now\n", f->path, f->dir, *f->dir ? "/" : "", names[0]));
    else put(&notes, fmt("%s: one file holds one definition, so each of the %d has its own now%s%s\n", f->path, n + inner_main, again_.n ? ". these took the place of the old ones:" : "", again_.n ? again_.p : ""));
  }
}

/* ---------- another name ---------- */
typedef struct { File *f; char *to; } Move;
static Move *moves_;
static int nmoves;
static Spot *spots; /* every word that gets a new name */
static int nspots;
static int by_spot(const void *a, const void *b) { const Spot *x = a, *y = b; return x->f != y->f ? strcmp(x->f->path, y->f->path) : y->from - x->from; }
static int word_near(Words *w, int at, const char *name, bool given) { /* the word `name` in the a.b.c at this place. given: in front of it, hp:value */
  int i = 0;
  while (i < w->n && w->w[i].to <= at) i++;
  if (given) { for (; i > 1 && !sign(w, i - 1, ';'); i--) if (sign(w, i - 1, ':') && same_word(w, i - 2, name)) return i - 2; return -1; }
  if (sign(w, i, '.')) i++;
  for (int k = i; k < w->n; k += 2) { if (same_word(w, k, name)) return k; if (!sign(w, k + 1, '.')) break; }
  for (int k = i; k > 1 && sign(w, k - 1, '.'); k -= 2) if (same_word(w, k - 2, name)) return k - 2;
  return -1;
}
static void spot(File *f, int at, bool given, const char *name, const char *space, char *new_name, char *full) { /* space: the codespace that may stand in front of the name, then full is written instead */
  static File *was;
  static Words w;
  if (was != f) { was = f; w = words_of(f->text); }
  Words in = w;
  for (int i = 0; i < w.n; i++) if (w.w[i].k == '"' && w.w[i].from < at && w.w[i].to > at) { /* in $"...": the words in it, at their places in the file */
    char *s = need(strlen(f->text) + 1);
    memset(s, ' ', strlen(f->text));
    memcpy(s + w.w[i].from + 2, f->text + w.w[i].from + 2, (size_t)(w.w[i].to - w.w[i].from - 3));
    in = words_of(s);
  }
  int k = word_near(&in, at, name, given);
  if (k < 0) return;
  Spot s = {f, in.w[k].from, in.w[k].to, new_name};
  for (int j = k; *space && sign(&in, j - 1, '.') && sign(&in, j - 2, 'a');) {
    j -= 2;
    if (eq(slice(in.s, in.w[j].from, in.w[k].from - 1), space)) { s.from = in.w[j].from; s.text = full; break; }
  }
  for (int i = 0; i < nspots; i++) if (spots[i].f == f && spots[i].to == s.to) return;
  ADD(spots, nspots, s);
}
static bool own_member(Def *d, const char *name, int *at) { /* written in d itself. at: where its name stands */
  for (int i = 0; i < d->nmembers; i++) if (eq(d->members[i]->name, name)) { *at = d->members[i]->at; return true; }
  for (int i = 0; i < d->nfields; i++) if (eq(d->fields[i].name, name) && d->fields[i].by == d) { *at = d->fields[i].at; return true; }
  return false;
}
static void rename_inside(Def *d, char *rest, char *to, char *path) { /* a function, field, type, constant or case: also in all copies and originals, they mean the same */
  char *old = last_part(rest);
  for (char *s = rest, *dot; d && (dot = strchr(s, '.')); s = dot + 1) {
    Def *in = 0;
    for (int i = 0; i < d->nmembers; i++) if (is_type(d->members[i]) && eq(d->members[i]->name, slice(s, 0, (int)(dot - s)))) in = d->members[i];
    d = in;
  }
  if (!d || !is_type(d) || !(member_of(d, old) || field_of(d, old))) { problem("%s is not defined", path); return; }
  Def **family = 0;
  int n = 0, at;
  ADD(family, n, d);
  for (int i = 0; i < n; i++) for (int j = 0; j < ndefs; j++) {
    bool in = false;
    for (int k = 0; k < n; k++) in |= family[k] == defs[j];
    if (!in && !defs[j]->f->lib && defs[j]->k == d->k && (copy_of(defs[j], family[i]) || copy_of(family[i], defs[j])) && (member_of(defs[j], old) || field_of(defs[j], old))) ADD(family, n, defs[j]);
  }
  for (int i = 0; i < n; i++) if (field_of(family[i], to) || member_of(family[i], to)) { problem("%s has a %s already", family[i]->name, to); return; }
  for (int i = 0; i < n; i++) if (own_member(family[i], old, &at)) {
    spot(family[i]->f, at, false, old, "", to, 0);
    for (int k = 0; k < nmentions; k++) if (mentions[k].to == family[i]->f && mentions[k].to_at == at) spot(mentions[k].f, mentions[k].at, mentions[k].given, old, "", to, 0);
  }
}
static void rename_file(File *f, Def *d, char *to) {
  char *space = slice(dotted(f), 0, (int)strlen(f->dir)), *full = strchr(to, '.') || !*space ? to : fmt("%s.%s", space, to), *name = last_part(to);
  for (int i = 0; i < nfiles; i++) if (files[i] != f && !files[i]->lib && eq(files[i]->base, name)) { problem("%s is there already", dotted(files[i])); return; }
  spot(f, d->at, false, f->base, "", name, 0);
  for (int k = 0; k < nmentions; k++) if (mentions[k].to == f) spot(mentions[k].f, mentions[k].at, mentions[k].given, f->base, space, name, full);
  for (int i = 0; i < ndefs; i++) for (int j = 0; j < defs[i]->nfrom; j++) if (!defs[i]->f->lib && defs[i]->origin[j]->f == f) { /* struct Boss from Enemy */
    Words w = words_of(defs[i]->f->text);
    for (int k = 0; k < w.n; k++) if (w.w[k].from == defs[i]->at) for (k++; k < w.n && !sign(&w, k, '{'); k++) if (same_word(&w, k, f->base)) spot(defs[i]->f, w.w[k].from, false, f->base, space, name, full);
  }
  ADD(moves_, nmoves, ((Move){f, full}));
}
static int answer_rename(char *text) { /* shop.total=shop.sum; Enemy.hit=strike; */
  Words w = words_of(text);
  for (int i = 0; i < w.n;) {
    Piece p = piece_at(&w, i, w.n, true);
    i = p.b > i ? p.b : i + 1;
    if (p.k != '=') continue;
    Buf from = {0}, to = {0};
    char *rest = "", *why = 0;
    put_words(&from, &w, p.path, p.name + 1);
    put_words(&to, &w, p.second, path_end(&w, p.second) + 1);
    if (!listening && find_mentions() < 2) { puts("no new names while there are mistakes"); return 1; } /* the check says which */
    File *f = locate(from.p, 0, &rest, &why);
    for (int k = 0; k < nmoves && !f; k++) { rest = begins_with(from.p, last_part(moves_[k].to)); f = rest ? moves_[k].f : 0; } /* Item=Thing; Thing.hit=strike; */
    Def *d = 0;
    for (int k = 0; k < ndefs && f; k++) if (defs[k]->f == f && !defs[k]->outer) d = defs[k];
    if (!d) problem("%s", why ? why : fmt("%s is not defined", from.p));
    else if (*rest) rename_inside(d, rest, last_part(to.p), from.p);
    else rename_file(f, d, to.p);
  }
  in_order(spots, (size_t)nspots, sizeof *spots, by_spot);
  for (int i = 0; i < nspots; i++) spots[i].f->text = splice(spots[i].f->text, spots[i].from, spots[i].to, spots[i].text);
  for (int i = 0; i < nmoves; i++) {
    File *f = moves_[i].f;
    char *name = last_part(moves_[i].to), *dir = name > moves_[i].to ? slice(moves_[i].to, 0, (int)(name - moves_[i].to) - 1) : "", *path = f->path;
    for (char *c = dir; *c; c++) if (*c == '.') *c = '/';
    delete_file(f);
    File *now = new_file(dir, name);
    f->path = now ? now->path : path; /* the spots know f */
  }
  for (int i = 0; i < nspots; i++) if (!i || spots[i].f != spots[i - 1].f) save_file(spots[i].f);
  if (problems.p) fputs(problems.p, stdout);
  return problems.p != 0;
}
static bool renames(char *text) {
  Words w = words_of(text);
  bool any = false;
  for (int i = 0; i < w.n && !any;) { Piece p = piece_at(&w, i, w.n, true); any = p.k == '='; i = p.b > i ? p.b : i + 1; }
  free(w.w);
  return any;
}
static char *all_input(void) {
  Buf b = {0};
  put(&b, "");
  char t[4096];
  for (size_t n; (n = fread(t, 1, sizeof t - 1, stdin)) > 0;) { t[n] = 0; put(&b, t); }
  return b.p;
}

/* ---------- JSON ---------- */
/* From here on it is the server, which runs for days: what it takes it gives back. */
typedef struct Value { char k; char *s; size_t n; int from, to; struct Value *in, *next; char *name; } Value; /* k: s 0 t f n [ {. in: what is in a list or an object, one after the other. from..to: its place in the text */
typedef struct { char *s; int i, n; Value *all; } Reader;
static void blank(Reader *r) { while (r->s[r->i] && strchr(" \t\r\n", r->s[r->i])) r->i++; }
static int hex4(const char *s) {
  int v = 0;
  for (int i = 0; i < 4; i++) { if (!isxdigit((unsigned char)s[i])) return -1; v = v * 16 + (isdigit((unsigned char)s[i]) ? s[i] - '0' : (s[i] | 32) - 'a' + 10); }
  return v;
}
static bool json_text(Reader *r, char **out, size_t *n) { /* written over itself: it never gets longer */
  char *s = r->s, *w = s + r->i + 1;
  *out = w;
  for (r->i++; s[r->i] != '"'; r->i++) {
    if ((unsigned char)s[r->i] < 32) return false;
    if (s[r->i] != '\\') { *w++ = s[r->i]; continue; }
    char c = s[++r->i];
    const char *at = c ? strchr("\"\\/bfnrt", c) : 0;
    if (at) { *w++ = "\"\\/\b\f\n\r\t"[at - strchr("\"\\/bfnrt", '"')]; continue; }
    int v = c == 'u' ? hex4(s + r->i + 1) : -1;
    if (v < 0) return false;
    r->i += 4;
    if (v >= 0xD800 && v < 0xDC00 && s[r->i + 1] == '\\' && s[r->i + 2] == 'u') {
      int low = hex4(s + r->i + 3);
      if (low >= 0xDC00 && low < 0xE000) { v = 0x10000 + ((v - 0xD800) << 10) + (low - 0xDC00); r->i += 6; }
    }
    if (!v || (v >= 0xD800 && v < 0xE000)) v = 0xFFFD;
    if (v < 0x80) *w++ = (char)v;
    else if (v < 0x800) { *w++ = (char)(0xC0 | v >> 6); *w++ = (char)(0x80 | (v & 63)); }
    else if (v < 0x10000) { *w++ = (char)(0xE0 | v >> 12); *w++ = (char)(0x80 | (v >> 6 & 63)); *w++ = (char)(0x80 | (v & 63)); }
    else { *w++ = (char)(0xF0 | v >> 18); *w++ = (char)(0x80 | (v >> 12 & 63)); *w++ = (char)(0x80 | (v >> 6 & 63)); *w++ = (char)(0x80 | (v & 63)); }
  }
  *n = (size_t)(w - *out);
  *w = 0;
  r->i++;
  return true;
}
static Value *json_value(Reader *r, int depth) { /* 0: this is not JSON */
  blank(r);
  Value *v = &r->all[r->n++];
  *v = (Value){.k = r->s[r->i], .from = r->i};
  const char *word_ = v->k == 't' ? "true" : v->k == 'f' ? "false" : v->k == 'n' ? "null" : 0;
  if (depth > 60) return 0;
  if (v->k == '"') { v->k = 's'; if (!json_text(r, &v->s, &v->n)) return 0; }
  else if (v->k == '{' || v->k == '[') {
    char end = v->k == '{' ? '}' : ']', c = ',';
    Value **last = &v->in;
    r->i++;
    blank(r);
    if (r->s[r->i] == end) c = r->s[r->i++];
    while (c == ',') {
      char *name = 0;
      size_t n;
      blank(r);
      if (v->k == '{') { if (r->s[r->i] != '"' || !json_text(r, &name, &n)) return 0; blank(r); if (r->s[r->i++] != ':') return 0; }
      Value *x = json_value(r, depth + 1);
      if (!x) return 0;
      x->name = name;
      *last = x;
      last = &x->next;
      blank(r);
      c = r->s[r->i];
      if (c != ',' && c != end) return 0;
      r->i++;
    }
  } else if (word_ && !strncmp(r->s + r->i, word_, strlen(word_))) r->i += (int)strlen(word_);
  else if (v->k == '-' || isdigit((unsigned char)v->k)) { v->k = '0'; r->i++; while (r->s[r->i] && strchr("0123456789.eE+-", r->s[r->i])) r->i++; }
  else return 0;
  v->to = r->i;
  return v;
}
static Value *get(Value *v, const char *name) { if (v && v->k == '{') for (Value *x = v->in; x; x = x->next) if (eq(x->name, name)) return x; return 0; }
static void put_n(Buf *b, const char *s, size_t n) {
  if (b->n + n + 1 > b->cap) { b->cap = (b->n + n + 1) * 2; b->p = realloc(b->p, b->cap); if (!b->p) exit(2); }
  memcpy(b->p + b->n, s, n);
  b->p[b->n += n] = 0;
}
static void put_quoted(Buf *b, const char *s, size_t n) { /* what is no UTF-8 becomes U+FFFD */
  put(b, "\"");
  for (size_t i = 0; i < n;) {
    unsigned char c = (unsigned char)s[i], d = i + 1 < n ? (unsigned char)s[i + 1] : 0;
    if (c < 128) {
      char t[8] = {(char)c, 0};
      if (c == '"' || c == '\\') snprintf(t, sizeof t, "\\%c", c);
      else if (c == '\n' || c == '\t' || c == '\r') snprintf(t, sizeof t, "\\%c", c == '\n' ? 'n' : c == '\t' ? 't' : 'r');
      else if (c < 32 || c == 127) snprintf(t, sizeof t, "\\u%04x", c);
      put(b, t);
      i++;
      continue;
    }
    size_t k = c >= 0xC2 && c < 0xE0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
    bool ok = k && i + k <= n && !(c == 0xE0 && d < 0xA0) && !(c == 0xED && d > 0x9F) && !(c == 0xF0 && d < 0x90) && !(c == 0xF4 && d > 0x8F);
    for (size_t j = 1; ok && j < k; j++) ok = ((unsigned char)s[i + j] & 0xC0) == 0x80;
    if (ok) put_n(b, s + i, k); else { put(b, "\xEF\xBF\xBD"); k = 1; }
    i += k;
  }
  put(b, "\"");
}

/* ---------- the operating system ---------- */
/* One process at a time, with all that it starts. Its output, and what the AI tool sends, come in while we wait. */
#define FIRST 2000 /* bytes of the output of a program: its beginning and its end say most */
#define LAST 2000
typedef struct { Buf first; char last[LAST]; size_t all, room; } Said;
static struct { Said compiler, program; bool runs; uint64_t since; } heard; /* runs: the byte 1 came, from then on it is the program that speaks */
static void hear(Said *s, const char *p, size_t n) {
  size_t k = s->first.n < s->room ? s->room - s->first.n : 0;
  if (k > n) k = n;
  put_n(&s->first, p, k);
  s->all += n;
  for (size_t i = n - k > LAST ? n - LAST : k; i < n; i++) s->last[(s->all - n + i) % LAST] = p[i];
}
static uint64_t now_ms(void) {
#if defined(_WIN32)
  return GetTickCount64();
#else
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
#endif
}
static void hear_all(const char *p, size_t n) {
  const char *mark = heard.runs ? 0 : memchr(p, 1, n);
  if (!heard.runs) hear(&heard.compiler, p, mark ? (size_t)(mark - p) : n);
  if (mark) { heard.runs = true; heard.since = now_ms(); n -= (size_t)(mark + 1 - p); p = mark + 1; }
  if (heard.runs) hear(&heard.program, p, n);
}
static Buf input; /* what came from the AI tool and was not looked at yet */
static bool input_ended;
#if defined(_WIN32)
static CRITICAL_SECTION pump_lock;
static HANDLE something, job, process_, out_pump, out_pipe;
static Buf pumped;
static bool pump_ended;
static DWORD WINAPI pump_input(void *x) {
  char t[65536];
  DWORD n;
  (void)x;
  for (bool more = true; more;) {
    more = ReadFile(GetStdHandle(STD_INPUT_HANDLE), t, sizeof t, &n, 0) && n;
    EnterCriticalSection(&pump_lock);
    if (more) put_n(&pumped, t, n); else pump_ended = true;
    LeaveCriticalSection(&pump_lock);
    SetEvent(something);
  }
  return 0;
}
static DWORD WINAPI pump_output(void *from) {
  char t[65536];
  DWORD n;
  while (ReadFile(from, t, sizeof t, &n, 0)) { EnterCriticalSection(&pump_lock); hear_all(t, n); LeaveCriticalSection(&pump_lock); }
  return 0;
}
static void os_begin(void) {
  _setmode(1, _O_BINARY);
  SetHandleInformation(GetStdHandle(STD_INPUT_HANDLE), HANDLE_FLAG_INHERIT, 0); /* nothing that we start may hold these */
  SetHandleInformation(GetStdHandle(STD_OUTPUT_HANDLE), HANDLE_FLAG_INHERIT, 0);
  InitializeCriticalSection(&pump_lock);
  something = CreateEventW(0, FALSE, FALSE, 0);
  CreateThread(0, 0, pump_input, 0, 0, 0);
}
static void put_argument(Buf *b, const char *a) { /* as programs take their line apart: \ counts only in front of " */
  if (b->n) put(b, " ");
  if (*a && !strpbrk(a, " \t\"\n\v")) { put(b, a); return; }
  int back = 0;
  put(b, "\"");
  for (; *a; a++) {
    if (*a == '\\') { back++; continue; }
    for (int i = *a == '"' ? back * 2 + 1 : back; i; i--) put(b, "\\");
    back = 0;
    put_n(b, a, 1);
  }
  for (int i = back * 2; i; i--) put(b, "\\");
  put(b, "\"");
}
static bool os_start(char **a, const char *in, size_t n) {
  SECURITY_ATTRIBUTES given = {sizeof given, 0, TRUE};
  HANDLE in_read, in_write, out_write;
  if (!CreatePipe(&in_read, &in_write, &given, (DWORD)n + 4096) || !CreatePipe(&out_pipe, &out_write, &given, 1 << 16)) return false;
  SetHandleInformation(in_write, HANDLE_FLAG_INHERIT, 0);
  SetHandleInformation(out_pipe, HANDLE_FLAG_INHERIT, 0);
  wchar_t self[4096];
  GetModuleFileNameW(0, self, 4096);
  Buf b = {0};
  put_argument(&b, "fractal");
  for (int i = 0; a[i]; i++) put_argument(&b, a[i]);
  int wide = MultiByteToWideChar(CP_UTF8, 0, b.p, -1, 0, 0);
  wchar_t *line_ = calloc((size_t)wide + 1, sizeof *line_);
  if (!line_) exit(2);
  MultiByteToWideChar(CP_UTF8, 0, b.p, -1, line_, wide);
  free(b.p);
  STARTUPINFOW start = {.cb = sizeof start, .dwFlags = STARTF_USESTDHANDLES, .hStdInput = in_read, .hStdOutput = out_write, .hStdError = out_write};
  PROCESS_INFORMATION made;
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit = {.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE};
  job = CreateJobObjectW(0, 0);
  SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof limit); /* when the server ends, for whatever reason, all this ends too */
  bool ok = CreateProcessW(self, line_, 0, 0, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW, 0, 0, &start, &made);
  free(line_);
  CloseHandle(in_read);
  CloseHandle(out_write);
  if (!ok) { CloseHandle(in_write); CloseHandle(out_pipe); CloseHandle(job); return false; }
  AssignProcessToJobObject(job, made.hProcess);
  DWORD written;
  if (n) WriteFile(in_write, in, (DWORD)n, &written, 0); /* the pipe has room for all of it */
  CloseHandle(in_write);
  process_ = made.hProcess;
  out_pump = CreateThread(0, 0, pump_output, out_pipe, 0, 0);
  ResumeThread(made.hThread);
  CloseHandle(made.hThread);
  return true;
}
static bool os_wait(int ms) { /* until something came, the time is over, or the process ended: true */
  HANDLE both[2] = {something, process_};
  bool ended = WaitForMultipleObjects(process_ ? 2 : 1, both, FALSE, ms < 0 ? INFINITE : (DWORD)ms) == WAIT_OBJECT_0 + 1;
  EnterCriticalSection(&pump_lock);
  if (pumped.n) put_n(&input, pumped.p, pumped.n);
  pumped.n = 0;
  input_ended = pump_ended;
  LeaveCriticalSection(&pump_lock);
  return ended;
}
static bool program_runs(uint64_t *since) { EnterCriticalSection(&pump_lock); bool r = heard.runs; *since = heard.since; LeaveCriticalSection(&pump_lock); return r; }
static int os_finish(void) { /* ends the process and everything it started. its exit code */
  DWORD code = 0;
  GetExitCodeProcess(process_, &code);
  TerminateJobObject(job, 1);
  WaitForSingleObject(process_, INFINITE);
  WaitForSingleObject(out_pump, INFINITE);
  CloseHandle(out_pump);
  CloseHandle(out_pipe);
  CloseHandle(process_);
  CloseHandle(job);
  process_ = 0;
  return (int)code;
}
#else
static pid_t process_;
static int out_pipe = -1, exit_code;
static bool exited;
static void on_signal(int s) { if (process_ > 0) kill(-process_, SIGKILL); _exit(128 + s); }
static void os_begin(void) { signal(SIGPIPE, SIG_IGN); signal(SIGTERM, on_signal); signal(SIGINT, on_signal); signal(SIGHUP, on_signal); }
static bool os_start(char **a, const char *in, size_t n) {
  char self[4096] = "/proc/self/exe";
#if defined(__APPLE__)
  uint32_t size = sizeof self;
  _NSGetExecutablePath(self, &size);
#endif
  int out[2], count = 0;
  while (a[count]) count++;
  char **all = calloc((size_t)count + 2, sizeof *all);
  FILE *from = tmpfile();
  if (!all || !from || pipe(out)) return false;
  all[0] = "fractal";
  memcpy(all + 1, a, sizeof *a * (size_t)count);
  fwrite(in, 1, n, from);
  fflush(from);
  lseek(fileno(from), 0, SEEK_SET);
  exited = false;
  process_ = fork();
  if (!process_) {
    setpgid(0, 0);
    signal(SIGPIPE, SIG_DFL);
    dup2(fileno(from), 0);
    dup2(out[1], 1);
    dup2(out[1], 2);
    close(fileno(from));
    close(out[0]);
    close(out[1]);
    execv(self, all);
    _exit(127);
  }
  free(all);
  fclose(from);
  close(out[1]);
  out_pipe = out[0];
  if (process_ < 0) { process_ = 0; close(out_pipe); out_pipe = -1; return false; }
  setpgid(process_, process_);
  return true;
}
static bool take_output(void) { /* false: nobody has the other end any more */
  char t[65536];
  ssize_t n = read(out_pipe, t, sizeof t);
  if (n > 0) hear_all(t, (size_t)n);
  if (n > 0 || (n < 0 && errno == EINTR)) return true;
  close(out_pipe);
  out_pipe = -1;
  return false;
}
static bool os_wait(int ms) {
  struct pollfd p[2] = {{.fd = input_ended ? -1 : 0, .events = POLLIN}, {.fd = out_pipe, .events = POLLIN}};
  if (process_ > 0 && (ms < 0 || ms > 20)) ms = out_pipe < 0 ? 2 : 20;
  if (poll(p, 2, ms) > 0) {
    if (p[1].revents) take_output();
    if (p[0].revents) { char t[65536]; ssize_t n = read(0, t, sizeof t); if (n > 0) put_n(&input, t, (size_t)n); else if (n == 0 || errno != EINTR) input_ended = true; }
  }
  int s;
  if (process_ > 0 && !exited && waitpid(process_, &s, WNOHANG) == process_) { exited = true; exit_code = WIFEXITED(s) ? WEXITSTATUS(s) : 128 + WTERMSIG(s); }
  return process_ > 0 && exited;
}
static bool program_runs(uint64_t *since) { *since = heard.since; return heard.runs; }
static int os_finish(void) {
  kill(-process_, SIGKILL);
  int s;
  if (!exited) waitpid(process_, &s, 0);
  process_ = 0;
  for (struct pollfd p = {.fd = out_pipe, .events = POLLIN}; out_pipe >= 0 && poll(&p, 1, 200) > 0 && take_output();) {}
  if (out_pipe >= 0) close(out_pipe);
  out_pipe = -1;
  return exited ? exit_code : 1;
}
#endif

/* ---------- the tools ---------- */
/* Every word here is paid for in every request of every session. */
static const char keyword_table[] = {
#embed "../spec/keyword-table.md"
    , 0};
static const char library_table[] = {
#embed "../spec/std.md"
    , 0};
static const char start_page[] = {
#embed "../spec/start.md"
    , 0};
static bool as_word(const char *a, const char *b, int n) { for (int i = 0; i < n; i++) if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false; return true; }
static bool put_part(Buf *b, const char *table, const char *name) { /* the parts of a table that have this word in their heading */
  int n = (int)strlen(name);
  bool any = false;
  for (const char *p = strstr(table, "\n## "); p; ) {
    const char *head = p + 4, *end = head + strcspn(head, "\n"), *next = strstr(end, "\n## ");
    bool here_ = false;
    for (const char *w = head; n && w + n <= end; w++) if (as_word(w, name, n) && !isalnum((unsigned char)w[n]) && (w == head || !isalnum((unsigned char)w[-1]))) here_ = true;
    if (here_) { any = true; put_n(b, p + 1, next ? (size_t)(next - p) : strlen(p + 1)); }
    p = next;
  }
  return any;
}
static int put_lines(Buf *b, const char *table, const char *name, int most) { /* the lines of a table that have this word in them, not the list of all keywords */
  int n = (int)strlen(name), found = 0;
  bool goes_on = false; /* the lines below that belong to it begin with spaces */
  for (const char *p = table; *p && found < most;) {
    const char *end = p + strcspn(p, "\n");
    bool here_ = false;
    for (const char *w = p; n && w + n <= end; w++) if (as_word(w, name, n) && !name_sign(w[n]) && (w == p || !name_sign(w[-1]))) here_ = true;
    goes_on = table == keyword_table && (*p == ' ' ? goes_on : here_ && isupper((unsigned char)*p) && isdigit((unsigned char)p[1]));
    here_ |= goes_on;
    if (here_ && *p != '#' && strncmp(p, "void struct ", 12)) { while (*p == ' ') p++; put_n(b, p, (size_t)(end - p)); put(b, "\n"); found++; }
    p = *end ? end + 1 : end;
  }
  return found;
}
static bool put_language(Buf *b, const char *name) { /* all about one thing */
  static const char *also[][2] = {{"task", "Concurrency"}, {"channel", "Concurrency"}, {"spawn", "Concurrency"}, {"foreign", "System code"}, {"raw", "System code"}, {"destroy", "Lifetime"}, {"list", "T[]"}, {"array", "T[]"}, {"args", "io"}, {"stdout", "io"}, {"stderr", "io"}, {"stdin", "io"}, {"dict", "Map"}, {"dictionary", "Map"}, {"strings", "string"}, {0}};
  bool any = false;
  if (eq(name, "all")) { put(b, keyword_table); put(b, "\n"); put(b, library_table); return true; }
  for (int j = 0; also[j][0]; j++) if (strlen(name) == strlen(also[j][0]) && as_word(name, also[j][0], (int)strlen(name))) {
    any |= put_part(b, keyword_table, also[j][1]);
    any |= put_part(b, library_table, also[j][1]);
  }
  any |= put_part(b, keyword_table, name);
  any |= put_part(b, library_table, name);
  if (any) return true;
  Buf lines = {0};
  if (eq(name, "bytes") || eq(name, "byte")) name = "u8";
  int most = 11 - put_lines(&lines, keyword_table, name, 7);
  put_lines(&lines, library_table, name, most);
  if (lines.n) { put(b, fmt("## where %s stands\n", name)); put_n(b, lines.p, lines.n); put(b, "\n"); return true; }
  put(b, fmt("there is nothing about %s. there is: all", name));
  for (const char *p = library_table; (p = strstr(p, "\n## ")); p += 4) if (strncmp(p + 4, "every", 5)) { put(b, " "); put_n(b, p + 4, strcspn(p + 4, " <,\n")); }
  put(b, "\n");
  return false;
}
static int show_language(int n, char **names) { /* fractal language: what one must know. fractal language http: all about that */
  Buf b = {0};
  bool good = true;
  if (!n) put(&b, start_page);
  for (int i = 0; i < n; i++) good &= put_language(&b, names[i]);
  fwrite(b.p, 1, b.n, good ? stdout : stderr);
  return !good;
}
#define TOOLS(LOADED) "{\"tools\":[" \
  "{\"name\":\"language\",\"description\":\"How Fractal is written. Call it once, before the first Fractal code.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{\"about\":{\"type\":\"string\",\"description\":\"later, all about parts of the library: http json\"}}},\"annotations\":{\"readOnlyHint\":true,\"openWorldHint\":false}" LOADED "}," \
  "{\"name\":\"read\",\"description\":\"Definitions by name, with who uses them and the signatures of what they use. Of a folder, or without names of the whole project: all signatures.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{" \
    "\"names\":{\"type\":\"string\",\"description\":\"total shop.Order Enemy.hit shop/\"}," \
    "\"users\":{\"type\":\"boolean\",\"description\":\"with the code that uses them\"}}},\"annotations\":{\"readOnlyHint\":true,\"openWorldHint\":false}" LOADED "}," \
  "{\"name\":\"write\",\"description\":\"Changes the code, checks everything, runs the tests, then the program if you ask for it. One answer: what is wrong, or what came out.\",\"inputSchema\":{\"type\":\"object\",\"properties\":{" \
    "\"code\":{\"type\":\"string\",\"description\":\"any of these, one after the other:\\n" \
      "a whole definition, new or in place of the old one. its tests stay unless new ones follow it\\n" \
      "shop/ in front of new definitions: their folder\\n" \
      "void Enemy.hit(int damage){...} int Enemy.hp; one part of a struct\\n" \
      "main{x=1;}={x=2;} replaces a piece of the code of main\\n" \
      "-total; -Enemy.hit; deletes\\n" \
      "total=sum; Enemy.hit=strike; new names, everywhere. done first: all else uses them\"}," \
    "\"run\":{\"type\":\"array\",\"items\":{\"type\":\"string\"},\"description\":\"run the program with these arguments\"}," \
    "\"input\":{\"type\":\"string\",\"description\":\"what it reads\"}," \
    "\"release\":{\"type\":\"boolean\",\"description\":\"make the fast program, in build/\"}}}" LOADED "}]"
#define INSTRUCTIONS "For everything in .fractal files. Begin with language and read together."
#define NEWEST "2026-07-28" /* no handshake any more: each request says its version */
static const char *const with_handshake[] = {"2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05", 0};
#define BUILD_TIME 600000 /* milliseconds */
#define RUN_TIME 20000

typedef struct Asked { struct Asked *next; char *id, tool, *text, *input, **arguments; size_t ninput; int narguments; bool newest, users, runs, release, builds; } Asked; /* a call that waits for its turn. tool: l r w */
static Asked *waiting, *working;
static bool cancelled;
static void take_lines(void);

static void send_line(Buf *b) { /* when nobody listens any more, this is over */
  put(b, "\n");
  if (fwrite(b->p, 1, b->n, stdout) != b->n || fflush(stdout)) exit(0);
  free(b->p);
}
static void send_result(const char *id, bool newest, const char *body) { /* body: an object without its last } */
  Buf b = {0};
  put(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
  put(&b, id);
  put(&b, ",\"result\":");
  put(&b, body);
  if (newest) put(&b, body[1] ? ",\"resultType\":\"complete\"" : "\"resultType\":\"complete\"");
  put(&b, "}}");
  send_line(&b);
}
static void send_error(const char *id, int code, const char *text, const char *data) {
  char t[32];
  Buf b = {0};
  snprintf(t, sizeof t, ",\"error\":{\"code\":%d", code);
  put(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
  put(&b, id);
  put(&b, t);
  put(&b, ",\"message\":");
  put_quoted(&b, text, strlen(text));
  if (data) { put(&b, ",\"data\":"); put(&b, data); }
  put(&b, "}}");
  send_line(&b);
}
static Buf said(Said *s) { /* without the \r that Windows puts in front of \n */
  char t[80];
  Buf b = {0};
  put(&b, "");
  if (s->first.n) put_n(&b, s->first.p, s->first.n);
  size_t more = s->all - s->first.n, kept = more > LAST ? LAST : more, w = 0;
  if (more > kept) { snprintf(t, sizeof t, "\n[%llu bytes left out]\n", (unsigned long long)(more - kept)); put(&b, t); }
  for (size_t i = s->all - kept; i < s->all; i++) put_n(&b, &s->last[i % LAST], 1);
  for (size_t i = 0; i < b.n; i++) if (b.p[i] != '\r' || b.p[i + 1] != '\n') b.p[w++] = b.p[i];
  b.p[b.n = w] = 0;
  return b;
}
static int ask(char **arguments, const char *in, size_t n, bool *late) { /* fractal once more, in the same folder: heard is what it said */
  free(heard.compiler.first.p);
  free(heard.program.first.p);
  memset(&heard, 0, sizeof heard);
  heard.compiler.room = 1 << 20;
  heard.program.room = FIRST;
  *late = false;
  if (!os_start(arguments, in, n)) { hear(&heard.compiler, "fractal cannot start itself again\n", 34); return 2; }
  uint64_t begin = now_ms(), since;
  for (bool ended = false; !ended && !cancelled;) {
    uint64_t end = program_runs(&since) ? since + RUN_TIME : begin + BUILD_TIME, now = now_ms();
    *late = now >= end;
    if (*late) break;
    ended = os_wait(end - now > 500 ? 500 : (int)(end - now)); /* now and then: the program may have begun */
    take_lines();
  }
  int code = os_finish();
  return *late ? 1 : code;
}
static void put_places(Buf *out, Buf *text, int most) { /* shop/total.fractal:3:5: error: message, with the line itself: then nobody has to look for it */
  int n = 0;
  char t[40], path[1000];
  for (char *s = text->p, *end; *s; s = *end ? end + 1 : end) {
    end = s + strcspn(s, "\n");
    if (++n > most) continue;
    char *p = !strncmp(s, "FAIL ", 5) ? s + 5 : s, *q = p, *rest;
    while (name_sign(*q) || (*q == '/' && q > p)) q++;
    if (strncmp(q, ".fractal:", 9) || !isdigit((unsigned char)q[9]) || q == p || q - p > 900) { put_n(out, s, (size_t)(end - s)); put(out, "\n"); continue; }
    int line_ = (int)strtol(q + 9, &rest, 10), c = 0;
    put_n(out, s, (size_t)(rest - s));
    if (*rest == ':' && isdigit((unsigned char)rest[1])) { rest++; while (isdigit((unsigned char)*rest)) rest++; }
    if (!strncmp(rest, ": error:", 8)) rest += 7;
    put_n(out, rest, (size_t)(end - rest));
    snprintf(path, sizeof path, "%.*s.fractal", (int)(q - p), p);
    FILE *f = is_link(path) ? 0 : fopen(path, "rb");
    while (f && line_ > 1 && (c = fgetc(f)) != EOF) line_ -= c == '\n';
    for (int i = 0; f && c != EOF && i < 120 && (c = fgetc(f)) != EOF && c != '\n'; i++) if (c != '\r') { if (!i) put(out, " | "); put_n(out, (char[]){(char)c}, 1); }
    if (f) fclose(f);
    put(out, "\n");
  }
  if (n > most) { snprintf(t, sizeof t, "and %d more\n", n - most); put(out, t); }
}
static int kept; /* what write was given is in its files, even if there are mistakes in it. 2: all of it. 3: all but what the answer names */
static bool step(Buf *out, char **arguments, const char *in, size_t n, bool with_code) { /* one part of an answer. false: it did not go well */
  bool late;
  char t[80] = "";
  int code = ask(arguments, in, n, &late);
  Buf compiler = said(&heard.compiler), program = said(&heard.program);
  for (size_t i = 0; i < compiler.n; i++) if (compiler.p[i] == 2 || compiler.p[i] == 3) { kept = compiler.p[i]; memmove(compiler.p + i, compiler.p + i + 1, compiler.n - i); compiler.n--; break; }
  put_places(out, &compiler, eq(arguments[0], "read") ? 1 << 30 : 20);
  put_places(out, &program, 1 << 30);
  if (out->n && out->p[out->n - 1] != '\n') put(out, "\n");
  if (late) snprintf(t, sizeof t, "stopped after %d seconds\n", (heard.runs ? RUN_TIME : BUILD_TIME) / 1000);
  else if (code && !heard.runs && !compiler.n) snprintf(t, sizeof t, "fractal itself ended with %d: this is a bug in it\n", code);
  else if (code && heard.runs && (with_code || !program.n)) snprintf(t, sizeof t, "exit code %d\n", code);
  put(out, t);
  free(compiler.p);
  free(program.p);
  return !code;
}
static bool answer(Asked *a, Buf *out) { /* false: it did not go well */
  bool good = true;
  put(out, "");
  if (a->tool == 'l') { /* the part about the command line is not needed here */
    if (!*a->text) put_n(out, start_page, (size_t)(strstr(start_page, "\n## Commands") - start_page));
    for (char *s = a->text; *(s += strspn(s, " ,\n")); ) { size_t n = strcspn(s, " ,\n"); good &= put_language(out, slice(s, 0, (int)n)); s += n; }
  } else if (a->tool == 'r') good = step(out, (char *[]){"read", ".", "--asked", a->users ? "--users" : 0, 0}, a->text, strlen(a->text), false);
  else {
    bool ok = !renames(a->text) || step(out, (char *[]){"rename", ".", "--asked", 0}, a->text, strlen(a->text), false); /* first of all: before a change the project has no mistakes, so it is known what each name means */
    kept = 0;
    if (!cancelled) ok &= step(out, (char *[]){"test", ".", "--asked", 0}, a->text, strlen(a->text), false);
    if (!ok && kept) put(out, kept == 2 ? "everything that you sent is in the project: send only what changes\n" : "everything else that you sent is in the project: send only what changes\n"); /* or else all of it comes once more */
    if (!cancelled && ok && (a->runs || a->release || (a->builds && there_is("main.fractal")))) {
      char **all = calloc((size_t)a->narguments + 6, sizeof *all);
      int n = 3;
      if (!all) exit(2);
      all[0] = a->runs ? "run" : "build";
      all[1] = ".";
      all[2] = "--asked";
      if (a->release) all[n++] = "--release";
      if (a->runs) all[n++] = "--";
      for (int i = 0; i < a->narguments; i++) all[n++] = a->arguments[i];
      ok = step(out, all, a->input ? a->input : "", a->ninput, true);
      free(all);
    }
    good = ok;
  }
  while (out->n && strchr(" \n", out->p[out->n - 1])) out->n--;
  return good;
}
static void work(Asked *a) {
  Buf out = {0}, b = {0};
  bool wrong = !answer(a, &out) && a->tool == 'r';
  put(&b, "{\"content\":[{\"type\":\"text\",\"text\":");
  put_quoted(&b, out.p, out.n);
  put(&b, wrong ? "}],\"isError\":true" : "}]");
  if (!cancelled) send_result(a->id, a->newest, b.p);
  free(b.p);
  free(out.p);
}

/* ---------- the protocol ---------- */
static char *copied(const char *s, size_t n) { char *r = malloc(n + 1); if (!r) exit(2); memcpy(r, s, n); r[n] = 0; return r; }
static void end_call(Asked *a) {
  for (int i = 0; i < a->narguments; i++) free(a->arguments[i]);
  free(a->arguments);
  free(a->input);
  free(a->text);
  free(a->id);
  free(a);
}
static bool yes(Value *v) { return v && (v->k == 't' || (v->k == 's' && eq(v->s, "true"))); }
static void call(const char *id, bool newest, Value *params) {
  Value *name = get(params, "name"), *given = get(params, "arguments"), *v;
  char tool = !name || name->k != 's' ? 0 : eq(name->s, "language") ? 'l' : eq(name->s, "read") ? 'r' : eq(name->s, "write") ? 'w' : 0;
  if (!tool) { send_error(id, -32602, "Unknown tool", 0); return; }
  Asked *a = calloc(1, sizeof *a), **last = &waiting;
  if (!a) exit(2);
  Buf text = {0};
  put(&text, "");
  v = get(given, tool == 'l' ? "about" : tool == 'r' ? "names" : "code");
  if (v && v->k == 's') put(&text, v->s);
  for (Value *x = v && v->k == '[' ? v->in : 0; x; x = x->next) if (x->k == 's') { put(&text, x->s); put(&text, "\n"); } /* a list says the same */
  *a = (Asked){.id = copied(id, strlen(id)), .tool = tool, .text = text.p, .newest = newest, .users = yes(get(given, "users")), .release = yes(get(given, "release"))};
  if ((v = get(given, "input")) && v->k == 's') { a->input = copied(v->s, v->n); a->ninput = v->n; a->runs = true; }
  if ((v = get(given, "run")) && v->k != 'n' && v->k != 'f') {
    int n = 0;
    a->runs = true;
    for (Value *x = v->in; x; x = x->next) n++;
    a->arguments = calloc((size_t)n + 2, sizeof *a->arguments);
    if (!a->arguments) exit(2);
    if (v->k == 's' && v->n) a->arguments[a->narguments++] = copied(v->s, v->n);
    for (Value *x = v->in; x; x = x->next) if (x->k == 's') a->arguments[a->narguments++] = copied(x->s, x->n);
  }
  while (*last) last = &(*last)->next;
  *last = a;
}
static void put_strings(Buf *b, const char *first, const char *const *more) { put(b, "[\""); put(b, first); for (; *more; more++) { put(b, "\",\""); put(b, *more); } put(b, "\"]"); }
static void put_about(Buf *b) { /* the version of the language is the one of the table */
  const char *v = strstr(keyword_table, "table ") + 6;
  put(b, ",\"capabilities\":{\"tools\":{}},\"serverInfo\":{\"name\":\"fractal\",\"version\":\"");
  put_n(b, v, strcspn(v, "\r\n"));
  put(b, "\"},\"instructions\":\"" INSTRUCTIONS "\"");
}
static void message(const char *text, Value *m) {
  Value *method = get(m, "method"), *id_ = get(m, "id"), *params = get(m, "params"), *version = get(get(params, "_meta"), "io.modelcontextprotocol/protocolVersion");
  if (m->k != '{' || (method && method->k != 's') || (id_ && !strchr("s0n", id_->k)) || (!method && !id_)) { send_error("null", -32600, "Invalid Request", 0); return; }
  if (!method) return; /* an answer, but nothing was asked */
  if (!id_) {
    Value *which = eq(method->s, "notifications/cancelled") ? get(params, "requestId") : 0;
    char *id = which ? copied(text + which->from, (size_t)(which->to - which->from)) : 0;
    if (id && working && eq(working->id, id)) cancelled = true;
    for (Asked **a = &waiting; id && *a; a = &(*a)->next) if (eq((*a)->id, id)) { Asked *gone = *a; *a = gone->next; end_call(gone); break; }
    free(id);
    return;
  }
  char *id = copied(text + id_->from, (size_t)(id_->to - id_->from));
  bool newest = version != 0;
  Buf b = {0};
  if (version && !eq(version->s, NEWEST)) {
    put(&b, "{\"supported\":[\"" NEWEST "\"],\"requested\":");
    put_quoted(&b, version->s ? version->s : "", version->n);
    put(&b, "}");
    send_error(id, -32022, "Unsupported protocol version", b.p);
  } else if (eq(method->s, "ping")) send_result(id, newest, "{");
  else if (eq(method->s, "initialize")) {
    Value *wanted = get(params, "protocolVersion");
    const char *v = with_handshake[0];
    for (int i = 0; with_handshake[i]; i++) if (wanted && eq(wanted->s, with_handshake[i])) v = with_handshake[i];
    put(&b, "{\"protocolVersion\":\"");
    put(&b, v);
    put(&b, "\"");
    put_about(&b);
    send_result(id, false, b.p);
  } else if (eq(method->s, "server/discover")) {
    put(&b, "{\"supportedVersions\":");
    put_strings(&b, NEWEST, with_handshake);
    put_about(&b);
    put(&b, ",\"ttlMs\":3600000,\"cacheScope\":\"public\"");
    send_result(id, true, b.p);
  } else if (eq(method->s, "tools/list")) {
    static int project; /* in a Fractal project they are needed for sure: with this, Claude Code does not make the AI look for them first */
    if (!project) { FILE *f = fopen("main.fractal", "rb"); project = f ? 2 : 1; if (f) fclose(f); }
    put(&b, project == 2 ? TOOLS(",\"_meta\":{\"anthropic/alwaysLoad\":true}") : TOOLS(""));
    if (newest) put(&b, ",\"ttlMs\":3600000,\"cacheScope\":\"private\"");
    send_result(id, newest, b.p);
  } else if (eq(method->s, "tools/call")) call(id, newest, params);
  else send_error(id, -32601, "Method not found", 0);
  free(b.p);
  free(id);
}
static void take_lines(void) { /* everything that is complete. calls wait for their turn, all else is answered at once */
  size_t from = 0;
  for (size_t i = 0; i <= input.n; i++) {
    if (i == input.n ? !input_ended || i == from : input.p[i] != '\n') continue;
    char *text = copied(input.p + from, i - from), *s = copied(text, i - from); /* s is changed by reading it */
    size_t n = 2;
    for (char *c = s; *c; c++) n += strchr(",[{:", *c) != 0;
    Reader r = {.s = s, .all = calloc(n, sizeof(Value))};
    if (!r.all) exit(2);
    blank(&r);
    if (s[r.i]) {
      Value *m = json_value(&r, 0);
      if (m) blank(&r);
      if (!m || s[r.i]) send_error("null", -32700, "Parse error", 0);
      else if (m->k == '[' && m->in) for (Value *x = m->in; x; x = x->next) message(text, x); /* several at once: 2025-03-26 had that */
      else message(text, m);
    }
    free(r.all);
    free(s);
    free(text);
    from = i < input.n ? i + 1 : i;
  }
  if (from) memmove(input.p, input.p + from, input.n -= from);
}
static int write_code(const char *folder, bool runs, bool release, char **given, int ngiven) { /* the tool write, without a server: the code is the input */
  Asked a = {.tool = 'w', .text = all_input(), .runs = runs, .release = release, .builds = true, .arguments = given, .narguments = ngiven};
  Buf out = {0};
#if defined(_WIN32)
  _mkdir(folder);
  if (_chdir(folder)) { fprintf(stderr, "fractal: there is no folder %s\n", folder); return 2; }
#else
  mkdir(folder, 0777);
  if (chdir(folder)) { fprintf(stderr, "fractal: there is no folder %s\n", folder); return 2; }
#endif
#if defined(_WIN32)
  _putenv(fmt("FRACTAL_FOLDER=%s", folder)); /* the answer names the program as it is called from where fractal was started */
#else
  setenv("FRACTAL_FOLDER", folder, 1);
#endif
  os_begin();
  bool good = answer(&a, &out);
  put(&out, "\n");
  fwrite(out.p, 1, out.n, stdout);
  return !good;
}
static int serve(const char *folder) {
#if defined(_WIN32)
  if (_chdir(folder)) { fprintf(stderr, "fractal: there is no folder %s\n", folder); return 2; }
#else
  if (chdir(folder)) { fprintf(stderr, "fractal: there is no folder %s\n", folder); return 2; }
#endif
  os_begin();
  for (;;) {
    take_lines();
    if (waiting) {
      working = waiting;
      waiting = waiting->next;
      cancelled = false;
      work(working);
      end_call(working);
      working = 0;
    } else if (input_ended) return 0; /* what was asked before the end got its answer */
    else os_wait(-1);
  }
}
