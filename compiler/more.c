/* yield return, records with{...}, names of arguments, and operators of C# */
static bool loud_yield(Words *w, Thrower *f, int n, int g);
static bool loud_uses(Words *w, Thrower *f, int n, int g);
static char *no_yield(Words *w) { /* IEnumerable<int> Evens(int n){...yield return i;...}: a list that is filled and given back */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    Thrower *g = &f[k];
    if (!sign(w, g->open, '{') || !anywhere(w, g->open, g->end, "yield")) continue;
    if (!(same_word(w, g->type, "IEnumerable") || same_word(w, g->type, "IEnumerator") || same_word(w, g->type, "IReadOnlyList") || same_word(w, g->type, "IList")) || !sign(w, g->type + 1, '<')) return 0;
    if (same_word(w, g->type, "IEnumerator") || anywhere(w, g->open, g->end, "try")) return 0;
    if (loud_yield(w, f, n, k) && loud_uses(w, f, n, k)) return 0;
    for (int i = g->open; i < g->end; i++) { /* one that has no end is taken from as long as somebody asks: that is no list */
      if (((same_word(w, i, "while") && same_word(w, i + 2, "true")) || (same_word(w, i, "for") && sign(w, find_sign(w, i + 2, g->end, ';') + 1, ';')))) {
        int b = closing(w, i + 1, w->n) + 1, e = sign(w, b, '{') ? closing(w, b, w->n) : find_sign(w, b, w->n, ';');
        bool none = true;
        for (int m = b; m < e; m++) { /* the break of a loop in it is not its own */
          if (in_words(w, m, (const char *const[]){"for", "foreach", "while", "switch", 0}) && sign(w, m + 1, '(')) { m = statement_end(w, closing(w, m + 1, w->n) + 1, w->n) - 1; continue; }
          if (same_word(w, m, "break")) none = false;
        }
        bool stops = false;
        for (int m = b; m < e; m++) stops |= same_word(w, m, "yield") && same_word(w, m + 1, "break");
        if (none && !stops) return 0;
      }
    }
    char *T = part(w, g->type + 2, g->name - 1), *made = free_name(w, "made");
    nhabits = 0;
    cut_words(w, g->type, g->name, fmt("List<%s> ", T));
    cut_words(w, g->open + 1, g->open + 1, fmt("var %s=new List<%s>();", made, T));
    cut_words(w, g->end - 1, g->end - 1, fmt("return %s;", made));
    for (int i = g->open + 1; i < g->end - 1; i++) {
      if (!same_word(w, i, "yield")) continue;
      int e = find_sign(w, i, w->n, ';');
      if (same_word(w, i + 1, "break")) { cut_words(w, i, i + 2, fmt("return %s", made)); continue; }
      if (!same_word(w, i + 1, "return")) return 0;
      cut_words(w, i, i + 2, fmt("%s.Add(", made));
      cut_words(w, e, e, ")");
    }
    int last = last_statement(w, g->open + 1, g->end - 1);
    if (same_word(w, last, "yield") && same_word(w, last + 1, "break")) { nhabits--; return 0; }
    return with_habits(w->s);
  }
  return 0;
}
static int record_at(Words *w, const char *name) { for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "record")) { int k = i + 1; if (same_word(w, k, "struct") || same_word(w, k, "class")) k++; if (same_word(w, k, name) && sign(w, k + 1, '(')) return k; } return -1; }
static char *no_with(Words *w) { /* d=c with{C=5}: d=new Cell(c.R,5) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "with") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), b = path_start(w, i), g = around_it(f, n, i), r = -1, only = -1, records = 0;
    if (g < 0 || b >= i || word_in(w, b, i, "new")) return 0;
    for (int k = b; k < i; k++) if (sign(w, k, '(')) return 0;
    if (i - b == 1) { int d = declared_near(w, &f[g], b, word_at(w, b)); char *type = d > 0 ? type_said(w, f, n, d, f[g].o) : 0; if (!type) type = guess(w, b, i); if (type) { Words t = words_of(type); r = t.n ? record_at(w, word_at(&t, 0)) : -1; } }
    for (int k = 0; k < w->n; k++) if (same_word(w, k, "record")) { int q = k + 1; if (same_word(w, q, "struct") || same_word(w, q, "class")) q++; if (sign(w, q + 1, '(')) { only = q; records++; } }
    if (r < 0 && records == 1) r = only;
    if (r < 0) { /* the one that has all the names */
      for (int k = 0, found = 0; k < w->n; k++) if (same_word(w, k, "record")) {
        int q = k + 1;
        if (same_word(w, q, "struct") || same_word(w, q, "class")) q++;
        if (!sign(w, q + 1, '(')) continue;
        bool all = true;
        for (int a = i + 2; a < z; a = next_comma(w, a, z) + 1) all &= anywhere(w, q + 2, closing(w, q + 1, w->n), word_at(w, a));
        if (all) { if (found++) return 0; r = q; }
      }
    }
    if (r < 0) return 0;
    for (int k = 2; k + 1 < w->n; k++) if (same_word(w, k, word_at(w, r)) && sign(w, k - 1, ':') && strchr(")a>", w->w[k - 2].k) && word_in(w, its_statement(w, k) < 0 ? k : its_statement(w, k), k, "record")) return 0; /* it could be one of another record below it */
    Buf now = {0};
    int c = closing(w, r + 1, w->n), used = 0, given = 0;
    char *of = part(w, b, i);
    put(&now, fmt("new %s(", word_at(w, r)));
    for (int a = i + 2; a < z; a = next_comma(w, a, z) + 1) given++;
    for (int a = r + 2, k = 0; a < c; k++) {
      int e = comma_between(w, a, c), t = type_end(w, a, e);
      t += sign(w, t, '?');
      if (!sign(w, t, 'a')) return 0;
      char *field = word_at(w, t), *value = fmt("%s.%s", of, field);
      for (int q = i + 2; q < z; q = next_comma(w, q, z) + 1) if (same_word(w, q, field) && sign(w, q + 1, '=')) { value = part(w, q + 2, next_comma(w, q, z)); used++; }
      put(&now, fmt("%s%s", k ? "," : "", value));
      a = e + 1;
    }
    if (used != given) return 0;
    put(&now, ")");
    nhabits = 0;
    cut_words(w, b, z + 1, now.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *no_names(Words *w) { /* Add(b:1,a:2): Add(2,1). Pad(s,width:5): what is left out in front gets its default */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 1; i + 3 < w->n; i++) {
    if (!sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), k = -1, same = 0, count = 0;
    bool named = false;
    if (c >= w->n) continue;
    for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1, count++) named |= sign(w, a, 'a') && sign(w, a + 1, ':');
    if (!named || count > 12) continue;
    for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, i)) && f[q].name != i) { k = q; same++; }
    int o = same == 1 ? f[k].o : -1;
    if (o < 0 && (o = record_at(w, word_at(w, i))) >= 0) o++;
    if (o < 0) continue;
    char *names[12], *values[12] = {0}, *defaults[12] = {0};
    int np = 0, z = closing(w, o, w->n), last = -1, at = 0;
    for (int a = o + 1; a < z && np < 12; np++) { int e = comma_between(w, a, z), q = find_sign(w, a, e, '='); names[np] = word_at(w, (q < e ? q : e) - 1); if (q < e) defaults[np] = part(w, q + 1, e); a = e + 1; }
    bool ok = true;
    for (int a = i + 2; a < c && ok;) {
      int e = next_comma(w, a, c), to = at;
      if (sign(w, a, 'a') && sign(w, a + 1, ':')) { for (to = 0; to < np && !same_word(w, a, names[to]); to++) {} a += 2; at = 99; }
      if (to >= np || values[to]) { ok = false; break; }
      values[to] = part(w, a, e);
      if (to > last) last = to;
      if (at < 99) at++;
      a = e + 1;
    }
    if (!ok) continue;
    Buf b = {0};
    put(&b, "");
    for (int q = 0; q <= last && ok; q++) { if (!values[q] && !(values[q] = defaults[q])) ok = false; else put(&b, fmt("%s%s", q ? "," : "", values[q])); }
    if (!ok) continue;
    nhabits = 0;
    cut_words(w, i + 2, c, b.p);
    return with_habits(w->s);
  }
  return 0;
}
