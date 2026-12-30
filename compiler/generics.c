/* class Box<T>{...} and static T Last<T>(List<T> xs){...} of C#: each type that they are used for gets one of its own, class BoxInt{...}, static string LastString(List<string> xs){...} */
typedef struct { int from, end, name, open, close; bool type; char *of[6]; int n; } General;
static int kind_end(Words *w, int k) { return sign(w, k, '(') ? closing(w, k, w->n) + 1 : whole_type(w, k, w->n); } /* LinkedList<(string Key,int N)> */
static bool general_at(Words *w, int i, General *g) { /* is what has its name at i defined there with type parameters? */
  if (!sign(w, i, 'a') || !sign(w, i + 1, '<') || i < 1) return false;
  *g = (General){.name = i, .open = i + 1};
  int k = i + 2;
  for (;; k++) {
    if (in_words(w, k, (const char *const[]){"in", "out", 0})) k++;
    if (!sign(w, k, 'a') || g->n == 6) return false;
    g->of[g->n++] = word_at(w, k++);
    if (!sign(w, k, ',')) break;
  }
  if (!sign(w, k, '>')) return false;
  g->close = k++;
  g->type = in_words(w, i - 1, (const char *const[]){"class", "struct", "interface", "record", 0});
  if (!g->type) {
    if (!sign(w, k, '(') || !(sign(w, i - 1, 'a') || strchr(">]?)", w->w[i - 1].k)) || in_words(w, i - 1, (const char *const[]){"return", "new", "in", "is", "as", "else", "await", "throw", "case", 0})) return false;
    k = closing(w, k, w->n) + 1;
    if (!sign(w, k, '{') && !sign(w, k, ';') && !pair(w, k, "=>") && !same_word(w, k, "where")) return false;
  } else if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
  while (k < w->n && !strchr("{;", w->w[k].k) && !pair(w, k, "=>")) k = sign(w, k, '(') ? closing(w, k, w->n) + 1 : k + 1;
  if (k >= w->n) return false;
  g->end = sign(w, k, '{') ? closing(w, k, w->n) + 1 : sign(w, k, ';') ? k + 1 : find_sign(w, k, w->n, ';') + 1;
  g->from = header_start(w, i);
  return true;
}
static bool itself_(Words *w, General *g, int i) { int k = i + 2; for (int q = 0; q < g->n; q++, k += 2) if (!same_word(w, k, g->of[q]) || !sign(w, k + 1, q + 1 < g->n ? ',' : '>')) return false; return true; } /* the T of its own */
static char *pairs_of_copy(char *copy, const char *name) { /* List<(string Name,Func<T,T> Step)> _steps, a private field of two copies: two kinds of pairs, so two names */
  for (int i = 1;; i++) {
    Words w = words_of(copy);
    int o = 0;
    while (o < w.n && !sign(&w, o, '{')) o++;
    if (o >= w.n || i >= w.n) return copy;
    if (i <= o) { i = o; continue; }
    if (sign(&w, i, '{') || sign(&w, i, '(')) { i = closing(&w, i, w.n); continue; }
    if (!sign(&w, i, 'a') || !sign(&w, i - 1, '>') || !(sign(&w, i + 1, '=') || sign(&w, i + 1, ';')) || opens_at(&w, i - 1) != o) continue;
    int h = header_start(&w, i);
    char *N = word_at(&w, i);
    if (word_in(&w, h, i, "public") || word_in(&w, h, i, "protected") || word_in(&w, h, i, "internal") || !strchr(part(&w, h, i), '(') || !strstr(part(&w, h, i), "Func<")) continue;
    bool plain = !strstr(N, name);
    for (int k = o; k < w.n && plain; k++) if (same_word(&w, k, N) && of_it(&w, k)) plain = false;
    for (int k = o; k < w.n && plain; k++) if (sign(&w, k, '"') && strstr(word_at(&w, k), fmt(".%s", N))) plain = false;
    if (plain) copy = named_anew(copy, N, fmt("%s_%s", N, name));
  }
}
static char *general_copy(Words *w, General *g, char **as, const char *name) { /* its text, with the types in it */
  Buf b = {0};
  put(&b, "");
  int at = w->w[g->from].from;
  for (int i = g->from; i < g->end; i++) {
    char *x = 0;
    int to = i + 1;
    if (i == g->name) { x = (char *)name; to = g->close + 1; }
    else if (same_word(w, i, "where") && sign(w, i + 1, 'a') && sign(w, i + 2, ':')) { x = ""; to = i + 3; while (to < g->end && !strchr("{;", w->w[to].k) && !pair(w, to, "=>") && !same_word(w, to, "where")) to = sign(w, to, '(') ? closing(w, to, w->n) + 1 : to + 1; }
    else if (g->type && same_word(w, i, word_at(w, g->name)) && sign(w, i + 1, '<') && !of_it(w, i) && itself_(w, g, i)) { x = (char *)name; to = whole_type(w, i, w->n); } /* record Ok(T V):Result<T> in Result<T> */
    else if (g->type && same_word(w, i, word_at(w, g->name)) && sign(w, i + 1, '(') && !same_word(w, i - 1, "new") && !of_it(w, i)) x = (char *)name; /* its constructor */
    else if (sign(w, i, 'a') && !of_it(w, i)) for (int q = 0; q < g->n; q++) if (same_word(w, i, g->of[q])) x = as[q];
    if (!x && sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *t = word_at(w, i); for (int q = 0; q < g->n; q++) if (strstr(t, g->of[q])) t = named_anew(t, g->of[q], as[q]); x = t; }
    if (!x) continue;
    put_n(&b, w->s + at, (size_t)(w->w[i].from - at));
    put(&b, x);
    at = w->w[to - 1].to;
    i = to - 1;
  }
  put_n(&b, w->s + at, (size_t)(w->w[g->end - 1].to - at));
  return g->type ? pairs_of_copy(b.p, name) : b.p;
}
static char *with_copy(Words *w, General *g, char *copy) { /* what has been cut, and the copy behind its original */
  if (g->end < w->n) { cut_words(w, g->end, g->end, fmt("\n%s\n", copy)); return with_habits(w->s); }
  return fmt("%s\n%s\n", with_habits(w->s), copy);
}
static bool still_general(Words *w, General *all, int n, int i, int a, int b) { /* do the types from a to b name a T of what i stands in? */
  for (int q = 0; q < n; q++) if (i > all[q].from && i < all[q].end) for (int k = a; k < b; k++) for (int m = 0; m < all[q].n; m++) if (same_word(w, k, all[q].of[m])) return true;
  return false;
}
static bool text_general(General *all, int n, int i, const char *t) {
  Words x = words_of(fmt("%s", t));
  for (int q = 0; q < n; q++) if (i > all[q].from && i < all[q].end) for (int k = 0; k < x.n; k++) for (int m = 0; m < all[q].n; m++) if (same_word(&x, k, all[q].of[m])) return true;
  return false;
}
static char *name_with(Words *w, General *g, char **as) {
  Buf b = {0};
  put(&b, word_at(w, g->name));
  for (int q = 0; q < g->n; q++) { Words x = words_of(fmt("%s", as[q])); put(&b, type_as_name(&x, 0, x.n)); }
  char *to = b.p;
  for (char *c = b.p; *c; c++) if (name_sign(*c)) *to++ = *c;
  *to = 0;
  return b.p;
}
static struct { char *made, *was; } copies_[400]; /* SInt and S<int> */
static int ncopies_;
static Words *classes_in; /* where the classes stand */
static char *with_types(const char *t, char **names, char **as, int n);
static bool fits_type(const char *want, char *has, char **names, char **as, int n);
static bool fits_above(const char *want, char *has, char **names, char **as, int n) { /* I<T> and an S<int>, where class S<T>:I<T>. SInt:IInt too */
  static int deep;
  Words *w = classes_in;
  if (!w || deep > 8) return false;
  bool well = false;
  deep++;
  for (int q = 0; q < ncopies_ && !well; q++) if (eq(copies_[q].made, has)) { char *now[8] = {0}; for (int m = 0; m < n; m++) now[m] = as[m]; if (fits_type(want, copies_[q].was, names, now, n)) { well = true; for (int m = 0; m < n; m++) as[m] = now[m]; } }
  const char *o = strchr(has, '<');
  int k = well ? -1 : class_named(w, o ? slice(has, 0, (int)(o - has)) : has), c = k + 1, m = 0;
  if (k >= 0) {
    char *own[8] = {0}, *are[8] = {0};
    if (sign(w, c, '<')) { int e = whole_type(w, k, w->n); for (int x = k + 2; x < e - 1 && m < 8; x += 2) { own[m] = word_at(w, x); are[m] = type_arg(has, m); if (!are[m]) { deep--; return false; } m++; } c = e; }
    if (sign(w, c, '(')) c = closing(w, c, w->n) + 1;
    if (sign(w, c, ':')) for (c++; c < w->n && !well && sign(w, c, 'a') && !same_word(w, c, "where");) {
      int e = whole_type(w, c, w->n);
      if (e <= c) break;
      char *B = with_types(part(w, c, e), own, are, m), *now[8] = {0};
      for (int q = 0; q < n; q++) now[q] = as[q];
      if (B && fits_type(want, close_up(B), names, now, n)) { well = true; for (int q = 0; q < n; q++) as[q] = now[q]; }
      if (sign(w, e, '(')) e = closing(w, e, w->n) + 1;
      if (!sign(w, e, ',')) break;
      c = e + 1;
    }
  }
  deep--;
  return well;
}
static bool fits_type(const char *want, char *has, char **names, char **as, int n) { /* List<T> and List<int>: T is int. IEnumerable<T> and int[] too */
  if (!has) return true;
  size_t l = strlen(want);
  if (l > 1 && want[l - 1] == '?') return fits_type(slice((char *)want, 0, (int)l - 1), no_ask(has), names, as, n);
  for (int q = 0; q < n; q++) if (eq(want, names[q])) { if (as[q] && !eq(as[q], has)) { char *both = both_numbers(as[q], has); if (!both) return false; as[q] = both; } else as[q] = has; return true; }
  bool named = false;
  for (int q = 0; q < n; q++) named |= strstr(want, names[q]) != 0;
  if (!named) return true;
  has = no_ask(has);
  if (l > 2 && eq(want + l - 2, "[]")) { char *e = each_of(has); return e && fits_type(slice((char *)want, 0, (int)l - 2), e, names, as, n); }
  const char *o = strchr(want, '<');
  if (!o) return true;
  const char *h = strchr(has, '<');
  if (h && h - has == o - want && !strncmp(has, want, (size_t)(o - want))) { for (int q = 0; type_arg(want, q); q++) if (!type_arg(has, q) || !fits_type(type_arg(want, q), type_arg(has, q), names, as, n)) return false; return true; }
  if (fits_above(want, has, names, as, n)) return true;
  if (a_map(want) && a_map(has)) return fits_type(type_arg(want, 0), type_arg(has, 0), names, as, n) && fits_type(type_arg(want, 1), type_arg(has, 1), names, as, n);
  char *e = each_of(has);
  return type_arg(want, 1) || !e ? false : fits_type(type_arg(want, 0), e, names, as, n);
}
static char *with_types(const char *t, char **names, char **as, int n) { /* Func<T,K>: Func<int,K>. 0: one is not known yet */
  Words x = words_of(fmt("%s", t));
  Buf b = {0};
  put(&b, "");
  for (int k = 0; k < x.n; k++) { char *y = word_at(&x, k); for (int q = 0; q < n; q++) if (same_word(&x, k, names[q])) { if (!as[q]) return 0; y = as[q]; } put(&b, y); }
  return b.p;
}
static bool types_of_call(Words *w, General *g, int i, char **as) { /* the call has its name at i: what T is. false: not clear */
  if (sign(w, i + 1, '<')) { int k = i + 2; for (int q = 0; q < g->n; q++) { int e = kind_end(w, k); if (e == k) return false; e += sign(w, e, '?'); as[q] = close_up(part(w, k, e)); k = e + 1; } return sign(w, k - 1, '>'); }
  classes_in = w;
  int o = i + 1, c = closing(w, o, w->n), po = g->close + 1, pc = closing(w, po, w->n), p = po + 1, a = o + 1;
  if (!sign(w, o, '(')) return false;
  typedef struct { char *want; int a, b; } Later;
  Later later[8];
  int nlater = 0;
  bool first = same_word(w, p, "this") && of_it(w, i);
  for (; p < pc; p = next_comma(w, p, pc) + 1) {
    int t = p + in_words(w, p, (const char *const[]){"this", "params", "in", "ref", 0}), e = whole_type(w, t, w->n);
    if (e == t) return false;
    e += sign(w, e, '?');
    char *want = close_up(part(w, t, e));
    int from = a, to = next_comma(w, a, c);
    if (first) { from = value_start(w, i - 1); to = i - 1; first = false; if (from < 0) return false; }
    else { if (a >= c) break; if (same_word(w, p, "params") && next_comma(w, to + 1, c) <= c && !each_of(guess(w, from, to))) want = slice(want, 0, (int)strlen(want) - 2); a = to + 1; }
    if (sign(w, from, 'a') && sign(w, from + 1, ':')) return false;
    if (same_word(w, from, "ref")) from++;
    if (same_word(w, from, "out")) { if (!same_word(w, from + 1, "var")) return false; continue; }
    if (has_front(want, "Func<") || has_front(want, "Predicate<") || has_front(want, "Action<") || has_front(want, "Comparison<")) { if (nlater == 8) return false; later[nlater++] = (Later){want, from, to}; continue; }
    if (!fits_type(want, guess(w, from, to), g->of, as, g->n)) return false;
  }
  for (int q = 0; q < nlater; q++) { /* s=>s.Length for a Func<T,K>: T is known by now */
    char *want = later[q].want;
    if (!has_front(want, "Func<")) continue;
    int n = 0, from = later[q].a, to = later[q].b, z = from;
    while (type_arg(want, n + 1)) n++;
    bool open_ = false;
    for (int m = 0; m < g->n; m++) if (!as[m] && strstr(type_arg(want, n), g->of[m])) open_ = true;
    if (!open_) continue;
    if (sign(w, from, 'a') && to == from + 1) { char *T = type_of_call(w, from, word_at(w, from)); if (!T || !fits_type(type_arg(want, n), T, g->of, as, g->n)) return false; continue; }
    char *names[6];
    int nn = 0;
    if (sign(w, from, '(')) { z = closing(w, from, to); for (int k = from + 1; k < z && nn < 6; k = next_comma(w, k, z) + 1) names[nn++] = word_at(w, next_comma(w, k, z) - 1); z++; }
    else if (sign(w, from, 'a')) { names[nn++] = word_at(w, from); z = from + 1; }
    if (!pair(w, z, "=>") || nn != n) return false;
    Buf b = {0};
    put(&b, fmt("%s\nclass Probing_{static void Probe_(", w->s));
    for (int m = 0; m < n; m++) { char *t = with_types(type_arg(want, m), g->of, as, g->n); if (!t) return false; put(&b, fmt("%s%s %s", m ? "," : "", t, names[m])); }
    put(&b, "){");
    int body = z + 2;
    if (sign(w, body, '{')) { int r = last_statement(w, body + 1, closing(w, body, to)); if (r < 0 || !same_word(w, r, "return")) return false; put(&b, part(w, body + 1, r)); put(&b, fmt("var probed_=%s", part(w, r + 1, closing(w, body, to)))); }
    else put(&b, fmt("var probed_=%s;", part(w, body, to)));
    put(&b, "}}");
    Words x = words_of(b.p);
    int at = -1;
    for (int k = 0; k < x.n; k++) if (same_word(&x, k, "probed_")) at = k;
    char *T = at < 0 ? 0 : guess(&x, at + 2, find_sign(&x, at, x.n, ';'));
    if (!T || !fits_type(type_arg(want, n), T, g->of, as, g->n)) return false;
  }
  for (int q = 0; q < g->n; q++) if (!as[q]) return false;
  return true;
}
static char *generals_in_text(Words *w, General *all, int n, int i) { /* $"{z.Of<Dog>().Count()}": z.OfDog(), and the copy for a Dog */
  char *t = word_at(w, i);
  for (int q = 0; q < n; q++) {
    if (all[q].type) continue;
    char *N = word_at(w, all[q].name), *at = t;
    size_t l = strlen(N);
    while ((at = strstr(at, N))) {
      if (at == t || name_sign(at[-1]) || at[l] != '<') { at += l; continue; }
      Words x = words_of(fmt("%s", at));
      char *as[6] = {0};
      int k = 2, m = 0;
      for (; m < all[q].n; m++) { int e = kind_end(&x, k); if (e == k) break; e += sign(&x, e, '?'); as[m] = close_up(part(&x, k, e)); k = e + 1; if (!sign(&x, e, ',')) { m++; break; } }
      if (m != all[q].n || !sign(&x, k - 1, '>') || !sign(&x, k, '(')) { at += l; continue; }
      bool open_ = false; /* the T of a function that is one itself */
      for (int y = 0; y < m; y++) for (int z = 0; z < n; z++) for (int v = 0; v < all[z].n; v++) open_ |= eq(as[y], all[z].of[v]) && class_named(w, as[y]) < 0;
      if (open_) { at += l; continue; }
      char *name = name_with(w, &all[q], as), *now = fmt("%s%s%s", slice(t, 0, (int)(at - t)), name, at + x.w[k].from);
      bool there = false;
      for (int y = 1; y + 1 < w->n; y++) there |= same_word(w, y, name) && sign(w, y + 1, '(') && !of_it(w, y) && (sign(w, y - 1, 'a') || strchr(">]?", w->w[y - 1].k)) && !in_words(w, y - 1, (const char *const[]){"return", "new", "in", "else", 0});
      char *copy = there ? 0 : general_copy(w, &all[q], as, name);
      nhabits = 0;
      cut_words(w, i, i + 1, now);
      return copy ? with_copy(w, &all[q], copy) : with_habits(w->s);
    }
  }
  return 0;
}
static char *no_generals(Words *w) {
  General all[40];
  int n = 0;
  for (int i = 1; i + 3 < w->n && n < 40; i++) if (general_at(w, i, &all[n])) n++;
  if (!n) return 0;
  for (int i = 1; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '<')) { char *now = generals_in_text(w, all, n, i); if (now) return now; }
  nhabits = 0;
  for (int i = 0; i + 8 < w->n; i++) { /* EqualityComparer<T>.Default.Equals(a,b): a==b */
    bool same = same_word(w, i, "EqualityComparer");
    if ((!same && !same_word(w, i, "Comparer")) || !sign(w, i + 1, '<')) continue;
    int e = type_end(w, i, w->n), o = e + 4;
    if (!sign(w, e, '.') || !same_word(w, e + 1, "Default") || !same_word(w, e + 3, same ? "Equals" : "Compare") || !sign(w, o, '(')) continue;
    int c = closing(w, o, w->n), m = next_comma(w, o + 1, c);
    if (m >= c) continue;
    cut_words(w, i, c + 1, fmt(same ? "(%s==%s)" : "%s.CompareTo(%s)", part(w, o + 1, m), part(w, m + 1, c)));
    i = c;
  }
  if (nhabits) return with_habits(w->s);
  for (int q = 0; q < n; q++) {
    General *g = &all[q];
    char *own = word_at(w, g->name);
    bool used = false;
    for (int i = 0; i < w->n; i++) {
      if (!same_word(w, i, own) || (i >= g->from && i < g->end)) continue;
      bool other = false;
      for (int m = 0; m < n; m++) other |= all[m].name == i;
      if (other) continue;
      char *as[6] = {0};
      if (g->type) {
        if (!sign(w, i + 1, '<')) continue; /* another one, class Box beside class Box<T> */
        int k = i + 2, m = 0;
        for (; m < g->n; m++) { int e = kind_end(w, k); if (e == k) break; e += sign(w, e, '?'); as[m] = close_up(part(w, k, e)); k = e + 1; if (!sign(w, e, ',')) { m++; break; } }
        if (m != g->n || !sign(w, k - 1, '>')) { bool parts_ = false; for (int x = i + 2; x < k; x++) for (int y = 0; y < n; y++) parts_ |= same_word(w, x, word_at(w, all[y].name)); if (parts_) used = true; continue; }
        used = true;
        if (still_general(w, all, n, i, i + 2, k - 1)) continue;
        bool inner = false; /* Box<Box<int>>: the one in it first */
        for (int x = i + 2; x < k; x++) for (int y = 0; y < n; y++) inner |= all[y].type && same_word(w, x, word_at(w, all[y].name));
        if (inner) continue;
        char *name = name_with(w, g, as), *copy = general_copy(w, g, as, name);
        nhabits = 0;
        for (int x = i; x < w->n; x++) { /* all that say the same */
          if (!same_word(w, x, own) || !sign(w, x + 1, '<') || (x >= g->from && x < g->end)) continue;
          int e = whole_type(w, x, w->n);
          while (e > x && sign(w, e - 1, ']')) e -= 2;
          if (eq(close_up(part(w, x, e)), close_up(part(w, i, k)))) cut_words(w, x, e, fmt("%s%s", name, sign(w, e, 'a') ? " " : ""));
        }
        bool noted = false;
        for (int x = 0; x < ncopies_; x++) noted |= eq(copies_[x].made, name);
        if (!noted && ncopies_ < 400) { copies_[ncopies_].made = fmt("%s", name); copies_[ncopies_++].was = close_up(part(w, i, k)); }
        return class_named(w, name) < 0 ? with_copy(w, g, copy) : with_habits(w->s);
      }
      if (!sign(w, i + 1, '(') && !(sign(w, i + 1, '<') && sign(w, whole_type(w, i, w->n), '('))) { if (sign(w, i + 1, ')') || sign(w, i + 1, ',') || sign(w, i + 1, ';')) used = true; continue; }
      used = true;
      if (!types_of_call(w, g, i, as)) continue;
      bool open_ = false;
      for (int m = 0; m < g->n; m++) { open_ |= text_general(all, n, i, as[m]); Words x = words_of(fmt("%s", as[m])); for (int y = 0; y < n; y++) for (int z = 0; z < all[y].n; z++) for (int k = 0; k < x.n; k++) open_ |= same_word(&x, k, all[y].of[z]) && class_named(w, all[y].of[z]) < 0; } /* xs.Map(f).Second(): Map first */
      if (open_) continue;
      char *name = name_with(w, g, as);
      bool there = false;
      for (int x = 0; x + 1 < w->n; x++) there |= same_word(w, x, name) && sign(w, x + 1, '(') && x > 0 && (sign(w, x - 1, 'a') || strchr(">]?", w->w[x - 1].k)) && !in_words(w, x - 1, (const char *const[]){"return", "new", "in", "else", 0});
      char *copy = there ? 0 : general_copy(w, g, as, name);
      nhabits = 0;
      cut_words(w, i, sign(w, i + 1, '<') ? whole_type(w, i, w->n) : i + 1, name);
      return copy ? with_copy(w, g, copy) : with_habits(w->s);
    }
    if (!used) { nhabits = 0; cut_words(w, g->from, g->end, ""); return with_habits(w->s); }
  }
  return 0;
}
