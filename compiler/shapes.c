/* shapes of C# that become what the other steps know. they ask guess() for the types */
static int opens_at(Words *w, int i) { for (int d = 0; i > 0; i--) { if (strchr(")]}", w->w[i].k)) d++; if (strchr("([{", w->w[i].k) && d-- == 0) return i; } return 0; } /* the ( [ { that i stands in. i is behind it */
static char *guess_text(Words *w, int i, const char *expr) { /* the type of a text that stands in the $"{}" at i */
  size_t long_ = strlen(w->s); /* the words of expr stand in front of i, and their letters behind all others: to read the whole program again for each { } took most of the time */
  Words z = {.s = fmt("%s(%s)", w->s, expr)}, in = words_within(z.s, (int)long_, (int)strlen(z.s));
  z.n = w->n + in.n;
  z.w = need(sizeof *z.w * (size_t)(z.n + 1));
  memcpy(z.w, w->w, sizeof *z.w * (size_t)i);
  memcpy(z.w + i, in.w, sizeof *z.w * (size_t)in.n);
  memcpy(z.w + i + in.n, w->w + i, sizeof *z.w * (size_t)(w->n - i));
  free(in.w);
  char *T = guess(&z, i + 1, closing(&z, i, z.n)); /* a type of its own, no place in z */
  free(z.s);
  free(z.w);
  return T;
}
static char *no_enum_words(Words *w) { /* Enum.TryParse<Level>(s,true,out var l)  Enum.Parse<Level>(s) */
  for (int i = 0; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Enum") || !sign(w, i + 1, '.') || of_it(w, i) || !in_words(w, i + 2, (const char *const[]){"TryParse", "Parse", 0})) continue;
    bool try_ = same_word(w, i + 2, "TryParse"), typed = sign(w, i + 3, '<');
    int o = typed ? type_end(w, i + 2, w->n) : i + 3, c = closing(w, o, w->n), s = i, from = o + 1;
    if (!sign(w, o, '(') || c >= w->n) continue;
    char *E = typed ? word_at(w, i + 4) : 0;
    if (!E && same_word(w, from, "typeof") && sign(w, from + 2, 'a')) { E = word_at(w, from + 2); from = next_comma(w, from, c) + 1; if (sign(w, s - 1, ')') && same_word(w, s - 2, E) && sign(w, s - 3, '(')) s -= 3; }
    int m = next_comma(w, from, c), last = m, any = 0;
    if (try_) {
      if (m >= c) continue;
      int q = next_comma(w, m + 1, c);
      if (q < c) { any = m + 1; last = q; }
      if (!same_word(w, last + 1, "out")) continue;
      if (!E && sign(w, last + 3, 'a')) E = word_at(w, last + 2);
      if (!E) E = guess(w, last + 2, c);
    } else if (m < c) any = m + 1;
    int k = E ? class_named(w, E) : -1;
    if (k < 0 || !same_word(w, k - 1, "enum")) continue;
    char *by = fmt("%sWords", E), *first = 0;
    Buf b = {0};
    put(&b, "");
    int e = find_sign(w, k, w->n, '{'), end = closing(w, e, w->n);
    long n = 0;
    bool known = true;
    for (int p = e + 1; p < end; p++) { /* Low,Mid=5,High */
      int z = next_comma(w, p, end);
      if (sign(w, p + 1, '=')) { known = z == p + 3 && sign(w, p + 2, '0'); n = known ? strtol(word_at(w, p + 2), 0, 0) : 0; }
      char *it = word_at(w, p), low[128];
      if (!first) first = it;
      size_t l = 0;
      for (; it[l] && l < 127; l++) low[l] = (char)tolower((unsigned char)it[l]);
      low[l] = 0;
      put(&b, fmt("if(s==\"%s\"||(any&&s==\"%s\")%s){made=%s.%s;return true;}", it, low, known ? fmt("||s==\"%ld\"", n) : "", E, it));
      n++;
      p = z;
    }
    if (!first) continue;
    nhabits = 0;
    char *text = part(w, from, m), *flag = any ? part(w, any, try_ ? last : c) : "false";
    if (try_) cut_words(w, s, c, fmt("%s.TryRead(%s,%s,out %s", by, text, flag, same_word(w, last + 2, "var") ? fmt("%s %s", E, word_at(w, last + 3)) : part(w, last + 2, c)));
    else cut_words(w, s, c, fmt("%s.Read(%s,%s", by, text, flag));
    char *now = with_habits(w->s);
    if (class_named(w, by) < 0) now = fmt("%s\nstatic class %s{public static bool TryRead(string text,bool any,out %s made){made=%s.%s;if(text==null)return false;string s=text.Trim();if(any)s=s.ToLowerInvariant();%sreturn false;}}\n", now, by, E, E, first, b.p);
    if (!try_ && !member_type(w, by, "Read", true)) {
      Words z = words_of(now);
      int at = class_named(&z, by) + 1;
      now = fmt("%spublic static %s Read(string text,bool any){%s made;if(!TryRead(text,any,out made))throw new ArgumentException($\"Requested value '{text}' was not found.\");return made;}%s", slice(now, 0, z.w[at].to), E, E, now + z.w[at].to);
    }
    return now;
  }
  return 0;
}
static char *index_T, *index_get, *index_set; /* the class with this[..], and the names of its two functions */
static char *index_key[8]; /* the types of its keys */
static char *index_root; /* the class above it that has it first, where it is virtual or that of an interface. 0: a class alone */
static char *cell_root(Words *w, const char *C, int deep);
static bool cell_said(Words *w, int m) { /* this[..] with its type in front, and no =>this[0] */
  return same_word(w, m, "this") && sign(w, m + 1, '[') && m > 1 && (sign(w, m - 1, 'a') ? !in_words(w, m - 1, (const char *const[]){"return", "in", "is", "else", "case", "and", "or", "not", "yield", 0}) : strchr(">]?", w->w[m - 1].k) && !pair(w, m - 2, "=>"));
}
static char *around_cell(Words *w, int i) { /* the class of the this at i, or its interface */
  char *C = class_around(w, i);
  int o = opens_at(w, i - 1);
  return C && *C ? C : o > 1 && sign(w, o, '{') && sign(w, o - 1, 'a') && same_word(w, o - 2, "interface") ? word_at(w, o - 1) : 0;
}
static bool own_cell(Words *w, const char *C) { /* a this[..] in the class itself */
  int p = class_named(w, C), o = p < 0 ? w->n : find_sign(w, p, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
  for (int m = o + 1; m < z; m++) { if (strchr("({", w->w[m].k)) { m = closing(w, m, z); continue; } if (cell_said(w, m)) return true; }
  return false;
}
static bool of_index(Words *w, char *T) { /* is a T asked by this one */
  if (!T || eq(T = no_ask(T), index_T)) return T != 0;
  for (int k = class_named(w, T), n = 0; !index_root && k >= 0 && n < 20; n++) { k = base_of(w, k); if (k >= 0 && same_word(w, k, index_T)) return !member_type(w, T, "this", false) || !own_cell(w, T); } /* class D:B{}, and B has it */
  char *R = index_root ? cell_root(w, T, 0) : 0;
  return index_root && (eq(T, index_root) || (R && eq(R, index_root)));
}
static int index_many; /* how many there are, where the class has a second this[..]. 0: it is the only one */
static int same_key(Words *w, int a, int c, Words *at, int i) { /* does [key,key] mean this one: 1 yes, 0 the other, -1 not clear. at: the keys stand in a text at i of it */
  int n = 0;
  bool clear = true;
  if (!index_many) return 1;
  for (int p = a; p < c; n++) {
    int e = next_comma(w, p, c);
    char *T = n < index_many ? at ? guess_text(at, i, part(w, p, e)) : guess(w, p, e) : 0;
    if (n >= index_many) return 0;
    if (!T) clear = false;
    else {
      bool x = number_rank(no_ask(T)) > 0, y = number_rank(no_ask(index_key[n])) > 0;
      if (x || y ? x != y : !eq(no_ask(T), no_ask(index_key[n]))) return 0;
    }
    p = e + 1;
  }
  return n != index_many ? 0 : clear ? 1 : -1;
}
static char *items_by(Words *w, bool *bad) { /* g[1,2]=5 of a Grid that has this[..]: g.SetItem(1,2,5) */
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{g[r,c]}" */
      char *t = word_at(w, i);
      for (int k = 2; t[k]; k++) {
        if (t[k] != '[' || !(name_sign(t[k - 1]) || strchr(")]", t[k - 1]))) continue;
        int a = k, z = k, d = 0;
        while (a > 0 && (name_sign(t[a - 1]) || strchr(".)]", t[a - 1]))) { if (strchr(")]", t[a - 1])) { int up = 0; for (a--; a > 0; a--) { up += strchr(")]", t[a]) ? 1 : strchr("([", t[a]) ? -1 : 0; if (!up) break; } } else a--; } /* {j.At("tags")[1]} */
        char *T = a < k ? guess_text(w, i, slice(t, a, k)) : 0;
        if (!of_index(w, T)) continue;
        for (; t[z]; z++) { if (t[z] == '[') d++; if (t[z] == ']' && --d == 0) break; }
        if (!t[z]) { *bad = true; return 0; }
        Words in_ = words_of(slice(t, k + 1, z));
        int means = same_key(&in_, 0, in_.n, w, i);
        if (means < 0) { *bad = true; return 0; }
        if (!means) continue;
        cut_words(w, i, i + 1, fmt("%s.%s(%s)%s", slice(t, 0, k), index_get, slice(t, k + 1, z), t + z + 1));
        break;
      }
      continue;
    }
    if (sign(w, i, '[') && i > 2 && sign(w, i - 1, '?') && w->w[i - 1].to == w->w[i].from && w->w[i - 2].to == w->w[i - 1].from && strchr("a)]", w->w[i - 2].k)) { /* parent?[key]: parent?.ItemAt(key) */
      int s = value_start(w, i - 1), c = closing(w, i, w->n);
      if (s < 0 || c >= w->n || !of_index(w, guess(w, s, i - 1)) || same_key(w, i + 1, c, 0, 0) != 1) continue;
      cut_words(w, i, i + 1, fmt(".%s(", index_get));
      cut_words(w, c, c + 1, ")");
      i = c;
      continue;
    }
    if (!sign(w, i, '[') || sign(w, i + 1, ']') || !(strchr(")]", w->w[i - 1].k) || (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"new", "return", "in", "is", "case", 0})))) continue;
    int s = value_start(w, i), c = closing(w, i, w->n);
    if (s > 0 && same_word(w, s - 1, "new") && sign(w, i - 1, ')')) s--; /* new Grid(cells)[0,1] */
    if (s < 0 || c >= w->n || same_word(w, s - 1, "new")) continue;
    if (same_word(w, i - 1, "this") && !of_it(w, i - 1) && ((strchr(">]?", w->w[i - 2].k) && !pair(w, i - 3, "=>")) || (sign(w, i - 2, 'a') && !in_words(w, i - 2, (const char *const[]){"return", "in", "is", "else", "case", 0})))) continue; /* where it is written */
    char *T = guess(w, s, i);
    if (!of_index(w, T)) continue;
    int means = same_key(w, i + 1, c, 0, 0);
    if (means < 0) { *bad = true; return 0; }
    if (!means) continue;
    char *R = part(w, s, i), *in = part(w, i + 1, c), op = strchr("+-*/%|&^", w->w[c + 1].k) && sign(w, c + 2, '=') ? w->w[c + 1].k : 0;
    bool step = (sign(w, c + 1, '+') && sign(w, c + 2, '+')) || (sign(w, c + 1, '-') && sign(w, c + 2, '-')), alone = strchr("{};)", w->w[s - 1].k) || same_word(w, s - 1, "else") || pair(w, s - 2, "=>");
    if (step || op || (sign(w, c + 1, '=') && !pair(w, c + 1, "==") && !pair(w, c + 1, "=>"))) {
      int e = find_sign(w, c, w->n, ';'), v = step ? 0 : c + 2 + (op != 0);
      if (!alone || e >= w->n || !index_set || (step && e != c + 3)) { *bad = true; return 0; }
      cut_words(w, s, e, step ? fmt("%s.%s(%s,%s.%s(%s)%c1)", R, index_set, in, R, index_get, in, w->w[c + 1].k) : op ? fmt("%s.%s(%s,%s.%s(%s)%c(%s))", R, index_set, in, R, index_get, in, op, part(w, v, e)) : fmt("%s.%s(%s,%s)", R, index_set, in, part(w, v, e)));
      i = e;
    } else { cut_words(w, i, i + 1, fmt(".%s(", index_get)); cut_words(w, c, c + 1, ")"); i = c; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *cell_root(Words *w, const char *C, int deep) { /* the class above C that first has a this[..], or 0: a virtual one, that of an interface */
  int k = deep > 20 ? -1 : class_named(w, C);
  if (k < 0) return 0;
  int c = k + 1;
  while (c < w->n && !strchr(":{;", w->w[c].k)) c = sign(w, c, '(') ? closing(w, c, w->n) + 1 : c + 1;
  if (!sign(w, c, ':')) return 0;
  for (c++; c < w->n && !strchr("{;", w->w[c].k); c = sign(w, c, '(') ? closing(w, c, w->n) + 1 : c + 1) {
    if (!sign(w, c, 'a') || !strchr(":,", w->w[c - 1].k)) continue;
    char *P = word_at(w, c), *up = eq(P, C) ? 0 : cell_root(w, P, deep + 1);
    int p = class_named(w, P), o = p < 0 ? w->n : find_sign(w, p, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
    if (up) return up;
    for (int m = o + 1; m < z; m++) { if (strchr("({", w->w[m].k)) { m = closing(w, m, z); continue; } if (cell_said(w, m) || (sign(w, m, 'a') && sign(w, m + 1, '(') && (has_front(word_at(w, m), fmt("ItemOf%s", P)) || has_front(word_at(w, m), fmt("SetItemOf%s", P))))) return P; }
  }
  return 0;
}
static char *cell_ways(Words *w, int i, int *from, int *to, bool *gets, bool *sets) { /* the functions in place of the this at i */
  static const char *const marks[] = {"public", "private", "internal", "protected", "virtual", "override", "abstract", "sealed", 0};
  int s = i, c = closing(w, i + 1, w->n), t;
  while (s > 0 && !strchr("{};", w->w[s - 1].k)) s--;
  for (t = s; in_words(w, t, marks);) t++;
  int e = pair(w, c + 1, "=>") ? find_sign(w, c, w->n, ';') : sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : w->n;
  char *front = part(w, s, i), *kept = t > s ? part(w, s, t) : "", *T = part(w, t, i), *in = part(w, i + 2, c);
  if (e >= w->n) return 0;
  *from = s; *to = e + 1;
  Buf b = {0};
  put(&b, "");
  if (sign(w, c + 1, '=')) { put(&b, fmt("%s %s(%s)%s;", front, index_get, in, part(w, c + 1, e))); *gets = true; return b.p; }
  for (int k = c + 2; k < e; k++) {
    if (!in_words(w, k, (const char *const[]){"get", "set", 0})) { if (!in_words(w, k, marks)) return 0; continue; }
    int z = sign(w, k + 1, ';') ? k + 1 : sign(w, k + 1, '{') ? closing(w, k + 1, e) : pair(w, k + 1, "=>") ? find_sign(w, k, e, ';') : e;
    if (z >= e) return 0;
    if (same_word(w, k, "get")) { *gets = true; put(&b, fmt("%s %s(%s)%s", front, index_get, in, part(w, k + 1, z + 1))); }
    else { *sets = true; put(&b, fmt("%s void %s(%s,%s value)%s", index_root ? kept : "public", index_set, in, T, part(w, k + 1, z + 1))); }
    k = z;
  }
  return *gets || *sets ? b.p : 0;
}
static char *no_indexers(Words *w) { /* public int this[int r,int c]{get{..}set{..}}: ItemAt and SetItemAt */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "this") || !sign(w, i + 1, '[') || !(sign(w, i - 1, 'a') || strchr(">]?", w->w[i - 1].k)) || pair(w, i - 2, "=>") || in_words(w, i - 1, (const char *const[]){"return", "in", "is", "else", "case", 0})) continue;
    index_T = around_cell(w, i);
    if (!index_T || !*index_T) return 0;
    int s = i, c = closing(w, i + 1, w->n), cn = class_named(w, index_T);
    while (s > 0 && !strchr("{};", w->w[s - 1].k)) s--;
    index_root = cell_root(w, index_T, 0);
    if (!index_root && (word_in(w, s, i, "virtual") || word_in(w, s, i, "abstract") || word_in(w, s, i, "override") || (cn > 0 && same_word(w, cn - 1, "interface")))) index_root = index_T;
    Buf keys = {0};
    put(&keys, "");
    for (int p = i + 2; p < c; p = comma_between(w, p, c) + 1) for (char *q = close_up(part(w, p, whole_type(w, p, c))), up = 1; *q; q++) { if (isalnum((unsigned char)*q)) put(&keys, fmt("%c", up ? toupper((unsigned char)*q) : *q)); up = !isalnum((unsigned char)*q); }
    index_get = index_root ? fmt("ItemOf%s%s", index_root, keys.p) : free_name(w, "ItemAt"); /* a family has one name for it */
    index_set = index_root ? fmt("SetItemOf%s%s", index_root, keys.p) : free_name(w, "SetItemAt");
    int from, to;
    bool gets = false, sets = false;
    char *ways = cell_ways(w, i, &from, &to, &gets, &sets);
    if (!ways) return 0;
    if (!sets && !index_root) index_set = 0;
    index_many = 0;
    for (int k = 1; k + 1 < w->n; k++) { /* this[string key] and this[int i] */
      if (k == i || !same_word(w, k, "this") || !sign(w, k + 1, '[') || !(sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) || pair(w, k - 2, "=>") || in_words(w, k - 1, (const char *const[]){"return", "in", "is", "else", "case", "and", "or", "not", "yield", 0})) continue;
      char *C = around_cell(w, k), *R = C ? cell_root(w, C, 0) : 0;
      if (!C || !(eq(C, index_T) || (index_root && (eq(C, index_root) || (R && eq(R, index_root)))))) continue;
      if (index_root && !eq(C, index_T)) { /* the same one, in another class of the family */
        int z = closing(w, k + 1, w->n), p = i + 2, q = k + 2;
        bool same = true;
        while (p < c && q < z && same) { same = eq(close_up(part(w, p, whole_type(w, p, c))), close_up(part(w, q, whole_type(w, q, z)))); p = comma_between(w, p, c) + 1; q = comma_between(w, q, z) + 1; }
        if (same && p >= c && q >= z) continue;
      }
      index_many = 0;
      for (int p = i + 2; p < c && index_many < 8; p = comma_between(w, p, c) + 1) { int t = whole_type(w, p, c); index_key[index_many++] = close_up(part(w, p, t + sign(w, t, '?'))); }
    }
    /* first what uses it, as long as the class says what it is */
    char *text = w->s, *next;
    bool bad = false;
    Words z = *w;
    for (int turn = 0; turn < 40 && (next = items_by(&z, &bad)); turn++) z = words_of(text = next);
    if (bad) return 0;
    for (int k = 2; k + 3 < z.n; k++) if (same_word(&z, k, "this") && sign(&z, k + 1, '[') && around_cell(&z, k) && eq(around_cell(&z, k), index_T) && !strchr("{};(=,&|+-*/!<[:%", z.w[k - 1].k) && !pair(&z, k - 2, "=>") && !in_words(&z, k - 1, (const char *const[]){"return", "in", "is", "else", "case", "and", "or", "not", "yield", 0})) {
      if (text != w->s) ways = cell_ways(&z, k, &from, &to, &gets, &sets);
      if (!ways) return 0;
      nhabits = 0;
      cut_words(&z, from, to, ways);
      return with_habits(text);
    }
    return 0;
  }
  return 0;
}
static char *no_percent(Words *w) { /* $"{x:P1}": $"{100*(x):N1}%"  x.ToString("P1") */
  nhabits = 0;
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"')) continue;
    char *t = word_at(w, i);
    size_t n = strlen(t);
    if (*t == '"' && (t[1] == 'P' || t[1] == 'p') && (n == 3 || (n == 4 && isdigit((unsigned char)t[2]))) && sign(w, i - 1, '(') && same_word(w, i - 2, "ToString") && of_it(w, i - 2)) {
      int s = value_start(w, i - 3), c = closing(w, i - 1, w->n);
      if (s >= 0 && c < w->n) cut_words(w, s, c + 1, fmt("$\"{100*(%s):N%c} %%\"", part(w, s, i - 3), n == 4 ? t[2] : '2'));
      continue;
    }
    if (*t != '$') continue;
    Buf b = {0};
    int done = 0, open[32], d = 0;
    put(&b, "");
    for (int k = 2; t[k]; k++) {
      if (t[k] == '{' && !d && t[k + 1] == '{') { k++; continue; }
      if (t[k] == '"' && d) { k++; while (t[k] && t[k] != '"') k += 1 + (t[k] == '\\'); if (!t[k]) break; continue; }
      if (t[k] == '{' && d < 32) open[d++] = k;
      if (t[k] == '}' && d) d--;
      if (t[k] != ':' || d != 1 || (t[k + 1] != 'P' && t[k + 1] != 'p')) continue;
      int digit = isdigit((unsigned char)t[k + 2]) != 0;
      if (t[k + 2 + digit] != '}') continue;
      put(&b, fmt("%s100*(%s):N%c} %%", slice(t, done, open[0] + 1), slice(t, open[0] + 1, k), digit ? t[k + 2] : '2'));
      done = k + 3 + digit;
      k = done - 1;
      d = 0;
    }
    if (done) { put(&b, t + done); cut_words(w, i, i + 1, b.p); }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static int arrow_member(Words *w, int i);
static int arrow_property(Words *w, int i);
static bool before_plain(Words *w, int s, int a);
static char *chosen_first(Words *w, int s, int a, bool *asked) { /* return c?xs.Aggregate(..):0;  a is behind the ?: if(c){return xs.Aggregate(..);}return 0; 0: there is no ? in front of it, or it cannot be done: asked */
  for (int q = s; q < a; q++) {
    if (sign(w, q, '?') && sign(w, q + 1, '?')) { *asked = true; q++; continue; }
    if (!sign(w, q, '?') || sign(w, q + 1, '.') || sign(w, q + 1, '[') || sign(w, q + 1, '>') || sign(w, q + 1, ')') || sign(w, q + 1, ',') || (sign(w, q + 1, 'a') && (sign(w, q + 2, '=') || in_words(w, q + 2, (const char *const[]){"in", 0})))) continue;
    int b = q, e = q + 1, z, deep = 0;
    for (; b > s; b--) { if (strchr(")]}", w->w[b - 1].k)) deep++; else if (strchr("([{", w->w[b - 1].k)) { if (!deep--) break; } else if (!deep && (strchr(",;", w->w[b - 1].k) || same_word(w, b - 1, "return") || (sign(w, b - 1, '=') && !sign(w, b, '=') && !strchr("=!<>", w->w[b - 2].k)) || pair(w, b - 2, "=>"))) break; }
    for (deep = 0; e < w->n; e++) { if (strchr("([{", w->w[e].k)) { e = closing(w, e, w->n); continue; } if (sign(w, e, '?') && !strchr("?.[", w->w[e + 1].k) && !sign(w, e - 1, '?')) deep++; if (sign(w, e, ':') && !deep--) break; if (strchr(";)]}", w->w[e].k)) return 0; }
    for (z = e + 1; z < w->n && !strchr(",;)]}", w->w[z].k); z++) if (strchr("([{", w->w[z].k)) z = closing(w, z, w->n);
    if (z >= w->n) return 0;
    if (z < a) continue; /* it ends in front of a */
    *asked = true;
    if (pair(w, b - 2, "=>")) return 0;
    char *C = part(w, b, q), *A = part(w, q + 1, e), *B = part(w, e + 1, z);
    nhabits = 0;
    if (b == s + 1 && same_word(w, s, "return") && sign(w, z, ';')) { cut_words(w, s, z + 1, fmt("if(%s){return %s;}return %s;", C, A, B)); return with_habits(w->s); }
    if (sign(w, b - 1, '=') && sign(w, b - 2, 'a') && sign(w, z, ';') && b - 2 > s && whole_type(w, s, w->n) == b - 2) {
      char *T = same_word(w, s, "var") ? guess(w, b, z) : part(w, s, b - 2), *x = word_at(w, b - 2);
      if (!T || *T == '(') return 0;
      cut_words(w, s, z + 1, fmt("%s %s=default(%s);if(%s){%s=%s;}else{%s=%s;}", T, x, T, C, x, A, x, B));
      return with_habits(w->s);
    }
    if (!before_plain(w, s, b)) return 0;
    char *x = free_name(w, "chosen_");
    cut_words(w, s, s, fmt("var %s=%s;", x, part(w, b, z)));
    cut_words(w, b, z, x);
    return with_habits(w->s);
  }
  int last = 0, c = same_word(w, s, "if") && sign(w, s + 1, '(') ? closing(w, s + 1, w->n) : 0, z = c > a ? statement_end(w, c + 1, w->n) : 0;
  for (int k = s; k < a; k++) *asked |= pair(w, k, "&&") || pair(w, k, "||");
  for (int k = s + 2; k < c && c > a; k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, c); if (pair(w, k, "||") || (sign(w, k, '?') && !sign(w, k + 1, '.'))) return 0; if (pair(w, k, "&&") && k < a) last = k; }
  if (!last || z <= c || same_word(w, z, "else")) return 0;
  nhabits = 0; /* if(xs!=null&&xs.Aggregate(..)>0)F();: if(xs!=null){if(xs.Aggregate(..)>0)F();} */
  cut_words(w, last, last + 2, "){if(");
  cut_words(w, z, z, "}");
  return with_habits(w->s);
}
static char *no_folds(Words *w) { /* xs.Aggregate(0,(a,b)=>a+b): a loop in front of the statement  foreach(var (x,y) in xs.Zip(ys))  xs.Zip(ys,(x,y)=>x*y) */
  for (int i = 2; i + 4 < w->n; i++) {
    bool fold = same_word(w, i, "Aggregate");
    if (!(fold || same_word(w, i, "Zip")) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), s = its_statement(w, i), m = next_comma(w, i + 2, c), l = m < c ? m + 1 : i + 2;
    if (a < 0 || c >= w->n) continue;
    if (same_word(w, a - 1, "new")) a--;
    if (sign(w, a, '[') && same_word(w, a - 1, "new")) a--;
    if (!fold && m >= c) { /* foreach */
      if (!same_word(w, a - 1, "in") || !sign(w, a - 2, ')') || !sign(w, a - 6, '(') || !same_word(w, a - 7, "var") || !sign(w, a - 8, '(') || !same_word(w, a - 9, "foreach") || !sign(w, c + 1, ')')) continue;
      int e = statement_end(w, c + 2, w->n);
      char *x = free_name(w, "zipA"), *y = free_name(w, "zipB"), *at = free_name(w, "zipAt");
      if (e <= c + 2) continue;
      nhabits = 0;
      cut_words(w, a - 9, c + 2, fmt("{var %s=%s.ToList();var %s=%s.ToList();for(int %s=0;%s<Math.Min(%s.Count,%s.Count);%s++){var %s=%s[%s];var %s=%s[%s];", x, part(w, a, i - 1), y, part(w, i + 2, c), at, at, x, y, at, word_at(w, a - 5), x, at, word_at(w, a - 3), y, at));
      cut_words(w, e, e, "}}");
      return with_habits(w->s);
    }
    if (s < 0) { /* int Sum()=>xs.Zip(ys,(a,b)=>a*b).Sum(); gets its { } first */
      int v = arrow_member(w, i), z = find_sign(w, i, w->n, ';'), way = v > 0;
      if (v < 1) v = arrow_property(w, i);
      if (v < 1 || z >= w->n || word_in(w, v, z, "switch")) continue;
      nhabits = 0;
      char *kept = way ? 0 : free_name(w, "folded_all"); /* {get{return x;}} would be =>x again */
      cut_words(w, v, v + 2, way ? same_word(w, opens_at(w, v - 2) - 2, "void") ? "{" : "{return " : fmt("{get{var %s=", kept));
      cut_words(w, z, z + 1, way ? ";}" : fmt(";return %s;}}", kept));
      return with_habits(w->s);
    }
    if (bare_place(w, s) || same_word(w, s, "while") || same_word(w, s, "for") || same_word(w, s, "foreach")) continue;
    if (!sign(w, l, '(') || closing(w, l, c) != l + 4 || !pair(w, l + 5, "=>") || sign(w, l + 7, '{') || next_comma(w, l, c) < c) continue;
    bool asked = false, about = false; /* xs!=null&&xs.Aggregate(..)>0: the loop may not come first */
    char *first = chosen_first(w, s, a, &asked);
    if (first) return first;
    for (int k = a; k < i - 1; k++) about |= sign(w, k, 'a') && !of_it(w, k) && word_in(w, s, a, word_at(w, k));
    if (asked && (about || (fold && m >= c))) continue;
    char *x = free_name(w, fold ? "folded" : "zipX"), *y = free_name(w, fold ? "each" : "zipY"), *body = named_anew(named_anew(part(w, l + 7, c), word_at(w, l + 1), x), word_at(w, l + 3), y), *list = part(w, a, i - 1), *front;
    if (fold) front = m < c ? fmt("var %s=%s;foreach(var %s in %s)%s=%s;", x, part(w, i + 2, m), y, list, x, body) : fmt("var %s=%s.First();foreach(var %s in %s.Skip(1))%s=%s;", x, list, y, list, x, body);
    else {
      char *T = guess(w, l + 7, c), *all = free_name(w, "zipped"), *p = free_name(w, "zipA"), *q = free_name(w, "zipB"), *at = free_name(w, "zipAt");
      if (!T) continue;
      front = fmt("var %s=new List<%s>();var %s=%s.ToList();var %s=%s.ToList();for(int %s=0;%s<Math.Min(%s.Count,%s.Count);%s++){var %s=%s[%s];var %s=%s[%s];%s.Add(%s);}", all, T, p, list, q, part(w, i + 2, m), at, at, p, q, at, x, p, at, y, q, at, all, body);
      x = all;
    }
    nhabits = 0;
    cut_words(w, s, s, front);
    cut_words(w, a, c + 1, x);
    return with_habits(w->s);
  }
  return 0;
}
static char *no_events(Words *w) { /* public event Action<int> Changed;  x.Changed+=f;  Changed?.Invoke(5): a list of functions */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "event")) continue;
    int e = type_end(w, i + 1, w->n), n = e + sign(w, e, '?');
    if (e <= i + 1 || !sign(w, n, 'a') || !(sign(w, n + 1, ';') || sign(w, n + 1, '='))) return 0;
    char *T = part(w, i + 1, e), *N = word_at(w, n);
    int z = find_sign(w, n, w->n, ';');
    bool drops = anywhere(w, 0, w->n, fmt("Drop%s", N)); /* a handler may take itself away */
    int many = 0;
    char *C = class_around(w, i);
    for (int k = 0; k + 2 < w->n; k++) if (same_word(w, k, "event") || same_word(w, k, "List")) { int t = same_word(w, k, "event") ? k + 1 : k, z_ = type_end(w, t, w->n); z_ += sign(w, z_, '?'); many += z_ > t && same_word(w, z_, N) && class_around(w, k); }
    if (many > 1 && !C) return 0;
    nhabits = 0;
    cut_words(w, i, z, fmt("List<%s> %s=new List<%s>()", T, N, T));
    for (int k = 1; k + 2 < w->n; k++) {
      if (!same_word(w, k, N) || k == n) continue;
      if (many > 1) { /* another class has one with this name */
        int a = of_it(w, k) ? value_start(w, k - 1) : k;
        char *O = a == k || (a == k - 2 && same_word(w, a, "this")) ? class_around(w, k) : a < 0 ? 0 : guess(w, a, k - 1);
        if (!O) return 0;
        if (!eq(no_ask(O), C)) continue;
      }
      if (sign(w, k + 1, '-') && sign(w, k + 2, '=')) return 0;
      if (sign(w, k + 1, '.') && same_word(w, k + 2, "RemoveAt") && drops) continue;
      int s = first_of(w, k);
      char *list = part(w, s, k + 1);
      if (sign(w, k + 1, '+') && sign(w, k + 2, '=')) { int q = find_sign(w, k, w->n, ';'); if (sign(w, k + 3, 'a') && sign(w, k + 4, ';')) { } cut_words(w, k + 1, k + 3, ".Add("); cut_words(w, q, q, ")"); k = k + 2; continue; }
      bool ask = sign(w, k + 1, '?') && sign(w, k + 2, '.') && same_word(w, k + 3, "Invoke") && sign(w, k + 4, '('), dot = sign(w, k + 1, '.') && same_word(w, k + 2, "Invoke") && sign(w, k + 3, '(');
      int o = ask ? k + 4 : dot ? k + 3 : k + 1, c = sign(w, o, '(') ? closing(w, o, w->n) : w->n;
      if (c < w->n && sign(w, c + 1, ';') && pair(w, s - 2, "=>") && sign(w, s - 3, ')')) { /* void Press()=>Click?.Invoke(); */
        int p = opens_at(w, s - 4);
        if (p < 1 || !sign(w, p - 1, 'a')) return 0;
        char *each = free_name(w, "heard");
        cut_words(w, c + 2, c + 2, "}");
        cut_words(w, s - 2, o, fmt("{foreach(%s %s in %s%s)%s", drops ? T : "var", each, list, drops ? ".ToList()" : "", each));
        k = o; continue;
      }
      if (c < w->n && sign(w, c + 1, ';') && (strchr("{};)", w->w[s - 1].k) || same_word(w, s - 1, "else"))) { char *each = free_name(w, "heard"); cut_words(w, s, o, fmt("foreach(%s %s in %s%s)%s", drops ? T : "var", each, list, drops ? ".ToList()" : "", each)); k = o; continue; }
      if (pair(w, k + 1, "!=") && same_word(w, k + 3, "null")) { cut_words(w, k + 1, k + 4, ".Count>0"); k += 3; continue; }
      if (pair(w, k + 1, "==") && same_word(w, k + 3, "null")) { cut_words(w, k + 1, k + 4, ".Count==0"); k += 3; continue; }
      return 0;
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_goto_case(Words *w) { /* case 2:goto case 3;: what stands behind case 3: */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "goto") || !in_words(w, i + 1, (const char *const[]){"case", "default", 0})) continue;
    int z = find_sign(w, i, w->n, ';'), o = i;
    do o = opens_at(w, o - 1); while (o > 0 && !(sign(w, o - 1, ')')));
    char *label = close_up(part(w, i + 1, z));
    int end = closing(w, o, w->n);
    for (int k = o + 1; k < end; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, end); continue; }
      if (!in_words(w, k, (const char *const[]){"case", "default", 0}) || same_word(w, k - 1, "goto")) continue;
      int q = find_sign(w, k, end, ':');
      if (!eq(close_up(part(w, k, q)), label)) { k = q; continue; }
      int a = q + 1, b = a;
      while (in_words(w, a, (const char *const[]){"case", "default", 0})) a = find_sign(w, a, end, ':') + 1;
      for (b = a; b < end && !in_words(w, b, (const char *const[]){"case", "default", 0}); b++) { if (strchr("([{", w->w[b].k)) b = closing(w, b, end); }
      for (int g = a; g < b; g++) if (same_word(w, g, "goto")) return 0;
      if (i >= a && i < b) return 0;
      nhabits = 0;
      cut_words(w, i, z + 1, fmt("{%s}", part(w, a, b)));
      return with_habits(w->s);
    }
  }
  return 0;
}
static const char text_source[] = "\nclass TextSource{string text;int at=0;public TextSource(string all){text=all;}public bool EndOfStream{get{return at>=text.Length;}}"
  "public string ReadLine(){if(at>=text.Length)return null;int e=at;while(e<text.Length&&text[e]!='\\n'&&text[e]!='\\r')e++;string line=text.Substring(at,e-at);if(e+1<text.Length&&text[e]=='\\r'&&text[e+1]=='\\n')e++;at=e+1;return line;}"
  "public string ReadToEnd(){if(at>=text.Length)return \"\";string rest=text.Substring(at);at=text.Length;return rest;}"
  "public int Peek(){if(at>=text.Length)return -1;return (int)text[at];}public int Read(){if(at>=text.Length)return -1;int c=(int)text[at];at++;return c;}}\n";
static const char text_sink[] = "\nclass TextSink{string text=\"\";string path;public TextSink(string where,bool more){path=where;if(more&&File.Exists(where))text=File.ReadAllText(where);}public void Put(string s){text+=s;}public void Close(){File.WriteAllText(path,text);}}\n";
static char *no_streams(Words *w) { /* using var r=new StreamReader(p);  using(var w=new StreamWriter(p)){...} */
  static const char *const reads[] = {"StreamReader", "StringReader", 0}, *const both[] = {"StreamReader", "StringReader", "StreamWriter", 0};
  for (int i = 1; i + 4 < w->n; i++) { /* using goes first */
    if (!same_word(w, i, "using")) continue;
    bool in = sign(w, i + 1, '(');
    int a = i + 1 + in, e = in ? closing(w, i + 1, w->n) : find_sign(w, i, w->n, ';'), v = find_sign(w, a, e, '='), n = v - 1;
    if (e >= w->n || v >= e || !(same_word(w, v + 1, "new") ? in_words(w, v + 2, both) : same_word(w, v + 1, "File") && in_words(w, v + 3, (const char *const[]){"OpenText", "CreateText", "AppendText", 0}))) continue;
    bool out = in_words(w, v + 2, (const char *const[]){"StreamWriter", 0}) || in_words(w, v + 3, (const char *const[]){"CreateText", "AppendText", 0});
    int from = e + 1, to = in ? sign(w, e + 1, '{') ? closing(w, e + 1, w->n) : w->n : closing(w, opens_at(w, i - 1), w->n);
    if (in && !out && to >= w->n) { to = statement_end(w, from, w->n); if (to <= from) return 0; nhabits = 0; cut_words(w, i, e + 1, fmt("{%s;", part(w, a, e))); cut_words(w, to, to, "}"); return with_habits(w->s); }
    if (to >= w->n) return 0;
    if (out) for (int k = from; k < to; k++) if (same_word(w, k, "return")) return 0;
    nhabits = 0;
    if (in) cut_words(w, i, e + 2, fmt("{%s;", part(w, a, e)));
    else cut_words(w, i, i + 1, "");
    if (out) cut_words(w, to, to, fmt("%s.Close();", word_at(w, n)));
    return with_habits(w->s);
  }
  nhabits = 0;
  bool source = false, sink = false;
  for (int i = 1; i + 3 < w->n; i++) {
    int open = same_word(w, i, "new") ? i + 2 : i + 3, c = sign(w, open, '(') ? closing(w, open, w->n) : w->n, m = c < w->n ? next_comma(w, open + 1, c) : c;
    if (c < w->n && ((same_word(w, i, "new") && in_words(w, i + 1, reads)) || (same_word(w, i, "File") && same_word(w, i + 2, "OpenText")))) {
      if (same_word(w, open + 1, "Console")) return 0;
      cut_words(w, i, c + 1, fmt(same_word(w, i + 1, "StringReader") ? "new TextSource(%s)" : "new TextSource(File.ReadAllText(%s))", part(w, open + 1, m)));
      source = true;
      i = c;
      continue;
    }
    if (c < w->n && ((same_word(w, i, "new") && same_word(w, i + 1, "StreamWriter")) || (same_word(w, i, "File") && in_words(w, i + 2, (const char *const[]){"CreateText", "AppendText", 0})))) {
      if (same_word(w, open + 1, "Console")) return 0;
      char *more = same_word(w, i + 2, "AppendText") ? "true" : m < c && !anywhere(w, m, c, "Encoding") ? part(w, m + 1, next_comma(w, m + 1, c)) : "false";
      cut_words(w, i, c + 1, fmt("new TextSink(%s,%s)", part(w, open + 1, m), more));
      sink = true;
      i = c;
      continue;
    }
    if (in_words(w, i, reads) || same_word(w, i, "TextReader")) { cut_words(w, i, i + 1, "TextSource"); source = true; continue; }
    if (in_words(w, i, (const char *const[]){"StreamWriter", 0})) { cut_words(w, i, i + 1, "TextSink"); sink = true; continue; }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Write", "WriteLine", "Flush", 0}) && sign(w, i + 2, '(')) {
      int s = value_start(w, i), z = closing(w, i + 2, w->n);
      char *T = s >= 0 ? guess(w, s, i) : 0;
      if (!T || !(eq(T, "StreamWriter") || eq(T, "TextSink")) || !sign(w, z + 1, ';')) continue;
      bool line = same_word(w, i + 1, "WriteLine");
      char *x = part(w, i + 3, z), *X = z > i + 3 ? guess(w, i + 3, z) : 0;
      if (same_word(w, i + 1, "Flush")) { cut_words(w, s, z + 2, ""); continue; }
      if (next_comma(w, i + 3, z) < z) x = fmt("string.Format(%s)", x);
      else if (!X || !eq(X, "string")) x = fmt("\"\"+(%s)", x);
      cut_words(w, i + 1, z + 1, z == i + 3 ? "Put(\"\\n\")" : line ? fmt("Put(%s+\"\\n\")", X && eq(X, "string") && !sign(w, i + 4, '?') ? fmt("(%s)", x) : x) : fmt("Put(%s)", x));
      i = z;
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "Dispose") && sign(w, i + 2, '(') && sign(w, i + 3, ')')) { int s = value_start(w, i); char *T = s >= 0 ? guess(w, s, i) : 0; if (T && in_words(w, i + 1, (const char *const[]){"Dispose", 0}) && (eq(T, "StreamWriter") || eq(T, "TextSink"))) cut_words(w, i + 1, i + 2, "Close"); }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Close", "Dispose", 0}) && sign(w, i + 2, '(') && sign(w, i + 4, ';')) { int s = value_start(w, i); char *T = s >= 0 ? guess(w, s, i) : 0; if (T && (eq(T, "TextSource") || eq(T, "StreamReader") || eq(T, "StringReader"))) cut_words(w, s, i + 5, ""); }
  }
  if (!nhabits) return 0;
  return fmt("%s%s%s", with_habits(w->s), source && class_named(w, "TextSource") < 0 ? text_source : "", sink && class_named(w, "TextSink") < 0 ? text_sink : "");
}
static char *plain_builder(Words *w) { /* sb.Length--;  sb.Remove(2,1);  sb.Insert(3,x);: a StringBuilder of one function that does this is a text */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "StringBuilder") || !sign(w, i + 2, '(') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || !in_words(w, i - 3, (const char *const[]){"var", "StringBuilder", 0})) continue;
    int c = closing(w, i + 2, w->n), o = opens_at(w, i - 4), end = closing(w, o, w->n);
    char *x = word_at(w, i - 2);
    if (!sign(w, c + 1, ';') || !sign(w, o, '{') || end >= w->n || !(sign(w, o - 1, ')') || in_words(w, o - 1, (const char *const[]){"else", "try", "do", 0}) || strchr("{};", w->w[o - 1].k))) continue;
    if (next_comma(w, i + 3, c) < c) continue;
    char *first = c > i + 3 ? guess(w, i + 3, c) : "string";
    if (!first || !eq(first, "string")) continue;
    bool odd = false, clear = true;
    nhabits = 0;
    cut_words(w, i - 3, c + 1, fmt("string %s=%s", x, c > i + 3 ? part(w, i + 3, c) : "\"\""));
    for (int k = c + 2; k < end && clear; k++) {
      if (!same_word(w, k, x) || of_it(w, k)) continue;
      bool alone = strchr("{};)", w->w[k - 1].k) || same_word(w, k - 1, "else") || (sign(w, k - 1, ':') && !sign(w, k - 2, '"') ? true : false);
      if (sign(w, k + 1, '[')) {
        int z = closing(w, k + 1, end);
        if (!alone || !sign(w, z + 1, '=') || pair(w, z + 1, "==")) { k = k + 1; continue; }
        int e = find_sign(w, z, end, ';');
        char *at = part(w, k + 2, z);
        cut_words(w, k, e, fmt("%s=%s.Substring(0,%s)+(%s)+%s.Substring(%s+1)", x, x, at, part(w, z + 2, e), x, at));
        odd = true;
        k = e;
        continue;
      }
      if (sign(w, k + 1, ')') && sign(w, k - 1, '(') && in_words(w, k - 2, (const char *const[]){"Write", "WriteLine", 0})) continue;
      if (sign(w, k - 1, '+') || sign(w, k + 1, '+')) continue;
      if (!sign(w, k + 1, '.')) { clear = false; break; }
      if (same_word(w, k + 2, "Length")) {
        if (!alone || !(sign(w, k + 3, '-') || (sign(w, k + 3, '=') && !pair(w, k + 3, "==")))) { k += 2; continue; }
        int e = find_sign(w, k, end, ';');
        char *to = pair(w, k + 3, "--") ? fmt("%s.Length-1", x) : pair(w, k + 3, "-=") ? fmt("%s.Length-(%s)", x, part(w, k + 5, e)) : sign(w, k + 3, '=') ? part(w, k + 4, e) : 0;
        if (!to) { clear = false; break; }
        cut_words(w, k, e, eq(to, "0") ? fmt("%s=\"\"", x) : fmt("%s=%s.Substring(0,%s)", x, x, to));
        odd = true;
        k = e;
        continue;
      }
      if (same_word(w, k + 2, "ToString")) { int z = closing(w, k + 3, end); if (z == k + 4) cut_words(w, k + 1, z + 1, ""); else cut_words(w, k + 2, k + 3, "Substring"); k = z; continue; }
      if (!alone) { clear = false; break; }
      Buf b = {0};
      int e = k + 1;
      put(&b, "");
      while (clear && sign(w, e, '.')) {
        int p = e + 1, z = sign(w, p + 1, '(') ? closing(w, p + 1, end) : end, m = z < end ? next_comma(w, p + 2, z) : z;
        if (z >= end) { clear = false; break; }
        char *in = part(w, p + 2, z);
        bool two = m < z;
        if (same_word(w, p, "Append") && !two && z > p + 2) put(&b, z == p + 3 ? fmt("%s+=%s;", x, in) : fmt("%s+=(%s);", x, in));
        else if (same_word(w, p, "Append") && two && next_comma(w, m + 1, z) >= z) put(&b, fmt("%s+=new string(%s);", x, in));
        else if (same_word(w, p, "AppendLine") && !two) { if (z > p + 2) put(&b, fmt("%s+=(%s);", x, in)); put(&b, fmt("%s+=\"\\n\";", x)); }
        else if (same_word(w, p, "AppendFormat")) { put(&b, fmt("%s+=string.Format(%s);", x, in)); odd = true; }
        else if (same_word(w, p, "Clear")) put(&b, fmt("%s=\"\";", x));
        else if (same_word(w, p, "Insert") && two) { char *T = guess(w, m + 1, z); put(&b, fmt("%s=%s.Insert(%s,%s);", x, x, part(w, p + 2, m), T && eq(T, "string") ? part(w, m + 1, z) : fmt("$\"{%s}\"", part(w, m + 1, z)))); odd = true; }
        else if (same_word(w, p, "Remove") || (same_word(w, p, "Replace") && next_comma(w, m + 1, z) >= z)) { put(&b, fmt("%s=%s.%s(%s);", x, x, word_at(w, p), in)); odd = true; }
        else clear = false;
        e = z + 1;
      }
      if (!clear || !sign(w, e, ';')) { clear = false; break; }
      bool bare = !strchr("{};", w->w[k - 1].k) && !sign(w, k - 1, ':');
      cut_words(w, k, e + 1, bare ? fmt("{%s}", b.p) : b.p);
      k = e;
    }
    if (clear && odd) return with_habits(w->s);
  }
  return 0;
}
static char *no_bare_blocks(Words *w) { /* {int b=1;...} that belongs to nothing: what it declares gets a name of its own */
  static const char *const no[] = {"return", "in", "new", "else", "case", "await", "is", "throw", "goto", "and", "or", "not", "when", "yield", "out", "ref", "using", 0};
  for (int i = 2; i < w->n; i++) {
    if (!sign(w, i, '{') || !strchr("{};", w->w[i - 1].k)) continue;
    int c = closing(w, i, w->n), o = opens_at(w, i - 1);
    if (c >= w->n || !sign(w, o, '{') || !(sign(w, o - 1, ')') || in_words(w, o - 1, (const char *const[]){"else", "try", "do", "finally", "unchecked", 0}) || (strchr("{};", w->w[o - 1].k) && find_sign(w, o + 1, i, ';') < i)) || same_word(w, header_start(w, o), "switch")) continue;
    if (sign(w, i - 1, '{') ? c > i + 1 && find_sign(w, i + 1, c, ';') >= c && !sign(w, c - 1, '}') : false) continue; /* {{1,2},{3,4}} */
    if (sign(w, c + 1, ',') || sign(w, c + 1, ')')) continue;
    int from = o, to = closing(w, o, w->n);
    char *body = part(w, i + 1, c);
    for (int k = i + 1; k < c; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; }
      if (!sign(w, k, 'a') || !strchr("=;,", w->w[k + 1].k) || pair(w, k + 1, "==") || !(sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) || in_words(w, k - 1, no)) continue;
      char *x = word_at(w, k);
      if (anywhere(w, from, i, x) || anywhere(w, c, to, x)) body = named_anew(body, x, free_name(w, x));
    }
    nhabits = 0;
    cut_words(w, i, c + 1, body);
    return with_habits(w->s);
  }
  return 0;
}
static bool opens_with(Words *w, int k, int a) { return closing(w, k + 1, w->n) > a; } /* the call at k has a in its ( ) */
static char *best_of_all(Words *w) { /* xs.OrderByDescending(x=>x.A).First(): xs.MaxBy(x=>x.A) */
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (in_words(w, i, (const char *const[]){"MaxBy", "MinBy", "Average", 0}) && of_it(w, i) && sign(w, i + 1, '(') && (!sign(w, i + 2, ')') || (same_word(w, i, "Average") && value_start(w, i - 1) > 0 && anywhere(w, value_start(w, i - 1), i, "Select")))) { /* F(1,xs.MaxBy(x=>x.A).N): var most=xs.MaxBy(x=>x.A);F(1,most.N) */
      int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = its_statement(w, i);
      bool own = false;
      if (a < 1 || c >= w->n || !(sign(w, a - 1, ',') || (sign(w, a - 1, '(') && sign(w, c + 1, ',') && same_word(w, i, "Average"))) || s < 0 || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", 0})) continue;
      for (int k = s; k < a; k++) own |= (sign(w, k, 'a') && sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && type_of_call(w, k, word_at(w, k)) && !opens_with(w, k, a));
      if (own) continue;
      char *x = free_name(w, "most");
      nhabits = 0;
      cut_words(w, s, s, same_word(w, i, "Average") && !sign(w, i + 2, ')') ? fmt("var %s=%s.Select(%s).Average();", x, part(w, a, i - 1), part(w, i + 2, c)) : fmt("var %s=%s;", x, part(w, a, c + 1)));
      cut_words(w, a, c + 1, x);
      return with_habits(w->s);
    }
    bool down = same_word(w, i, "OrderByDescending");
    if (!(down || same_word(w, i, "OrderBy")) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (a == i - 2 && has_key(w, word_at(w, a))) continue; /* average_of_group */
    if (next_comma(w, i + 2, c) < c || !sign(w, c + 1, '.') || !in_words(w, c + 2, (const char *const[]){"First", "FirstOrDefault", 0}) || !sign(w, c + 3, '(') || !sign(w, c + 4, ')')) continue;
    char *T = a >= 0 ? each_of(guess(w, a, i - 1)) : 0, *K = lambda_gives(w, i + 2, c);
    if (!T || class_named(w, T) < 0 || !same_word(w, class_named(w, T) - 1, "class") || !K || !(number_rank(K) || eq(K, "string"))) continue;
    if (eq(K, "string")) continue; /* how texts are ordered is said elsewhere */
    cut_words(w, i, i + 1, down ? "MaxBy" : "MinBy");
    cut_words(w, c + 1, c + 5, "");
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *lists_apart(Words *w) { /* int[] a={1,2},b={3}: int[] a={1,2};int[] b={3}; */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!strchr("{};", w->w[i - 1].k) || !sign(w, i, 'a')) continue;
    int s = i;
    while (in_words(w, s, (const char *const[]){"private", "public", "static", "readonly", "internal", 0})) s++;
    int e = type_end(w, s, w->n), z = find_sign(w, i, w->n, ';');
    if (e < s + 3 || !sign(w, e - 1, ']') || !sign(w, e, 'a') || z >= w->n || next_comma(w, e, z) >= z) continue;
    bool well = true;
    nhabits = 0;
    for (int k = next_comma(w, e, z); k < z; k = next_comma(w, k + 1, z)) { well &= sign(w, k + 1, 'a') && (sign(w, k + 2, '=') || sign(w, k + 2, ',') || k + 2 == z); cut_words(w, k, k + 1, fmt(";%s ", part(w, i, e))); }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static char *many_in_order(Words *w) { /* ys=gs.SelectMany(g=>g.OrderBy(x=>x.A)).ToArray(); a loop in front of the statement */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "SelectMany") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = its_statement(w, i);
    if (c >= w->n || a < 0 || s < 0 || bare_place(w, s) || !plain_before(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", 0})) continue;
    bool order = false;
    for (int k = i + 5; k < c; k++) order |= same_word(w, k, "OrderBy") || same_word(w, k, "OrderByDescending");
    char *E = order ? guess(w, i + 5, c) : 0, *T = E ? each_of(E) : 0, *x = word_at(w, i + 2);
    if (order && !T && sign(w, s, 'a') && sign(w, s + 1, '=') && a == s + 2) { char *L = guess(w, s, s + 1); T = L ? each_of(L) : 0; }
    if (!T) continue;
    char *all = free_name(w, "every"), *y = anywhere(w, 0, i, x) || anywhere(w, c, w->n, x) ? free_name(w, x) : x;
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=new List<%s>();foreach(var %s in %s){%s.AddRange(%s.ToList());}", all, T, y, part(w, a, i - 1), all, eq(x, y) ? part(w, i + 5, c) : named_anew(part(w, i + 5, c), x, y)));
    cut_words(w, a, c + 1, all);
    return with_habits(w->s);
  }
  return 0;
}
static char *no_nested(Words *w) { /* gs.Select(g=>new Made1(g.Key,g.Sum(e=>e.Pay))).OrderBy(..): a loop in front of the statement fills a list */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || !same_word(w, i + 5, "new")) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = its_statement(w, i), nested = 0;
    for (int k = i + 5; k < c; k++) nested += pair(w, k, "=>");
    if (!nested || c >= w->n || a < 0 || s < 0 || bare_place(w, s) || !plain_before(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", 0})) continue;
    char *T = guess(w, i + 5, c), *all = free_name(w, "made"), *x = word_at(w, i + 2), *y = anywhere(w, 0, i, x) || anywhere(w, c, w->n, x) ? free_name(w, x) : x;
    if (!T) continue;
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=new List<%s>();foreach(var %s in %s){%s.Add(%s);}", all, T, y, part(w, a, i - 1), all, eq(x, y) ? part(w, i + 5, c) : named_anew(part(w, i + 5, c), x, y)));
    cut_words(w, a, c + 1, all);
    return with_habits(w->s);
  }
  return 0;
}
static char *sums_first(Words *w) { /* a.F(1)+b[2]+" "+c: the numbers in front of the text are added first */
  nhabits = 0;
  for (int i = 3; i < w->n; i++) {
    if (!sign(w, i, '"') || !sign(w, i - 1, '+')) continue;
    int a = i - 2, plus = 0;
    bool text = false, call = false;
    for (; a > 0; a--) {
      if (strchr(")]}", w->w[a].k)) { int d = 0; call = true; for (; a > 0; a--) { if (strchr(")]}", w->w[a].k)) d++; if (strchr("([{", w->w[a].k) && --d == 0) break; } continue; }
      if (strchr("([{,;=?:<>&|!", w->w[a].k) || in_words(w, a, (const char *const[]){"return", "in", "is", "case", 0})) break;
      if (sign(w, a, '"')) text = true;
      if (sign(w, a, '+')) plus++;
    }
    a++;
    if (!plus || text || !call || a >= i - 1 || anywhere(w, a, i, "new")) continue;
    char *T = guess(w, a, i - 1);
    if (!T || !number_rank(T) || eq(T, "decimal")) continue;
    for (int k = a; k < i; k++) text |= sign(w, k, '"');
    if (text) continue;
    cut_words(w, a, i - 1, fmt("$\"{%s}\"", part(w, a, i - 1)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static const char shown_number[] = "\nstatic class Shown{public static string ShownNumber(double x,int least,int most,int whole,bool comma){if(double.IsNaN(x)||x>double.MaxValue||x<double.MinValue)return $\"{x}\";"
  "string all=$\"{x:E14}\";bool below=all[0]=='-';if(below)all=all.Substring(1);int at=all.IndexOf('E');int power=0;for(int q=at+2;q<all.Length;q++)power=power*10+(all[q]-'0');if(all[at+1]=='-')power=0-power;"
  "string digits=all.Substring(0,1)+all.Substring(2,14);int keep=power+1+most;string kept=\"\";if(keep>=15)kept=digits+new string('0',keep-15);else if(keep>=0){kept=digits.Substring(0,keep);if(digits[keep]>='5'){int i=keep-1;while(i>=0&&kept[i]=='9')i--;"
  "if(i<0)kept=\"1\"+new string('0',keep);else{int up=kept[i]-'0'+1;kept=kept.Substring(0,i)+up.ToString()+new string('0',keep-1-i);}}}"
  "kept=kept.TrimStart('0');if(kept.Length<most)kept=new string('0',most-kept.Length)+kept;string front=kept.Substring(0,kept.Length-most);string back=kept.Substring(kept.Length-most);while(front.Length<whole)front=\"0\"+front;"
  "int last=back.Length;while(last>least&&back[last-1]=='0')last--;back=back.Substring(0,last);if(comma){for(int i=front.Length-3;i>0;i-=3)front=front.Substring(0,i)+\",\"+front.Substring(i);}"
  "string sign=below&&front.Length+back.Length>0?\"-\":\"\";string dot=back.Length>0?\".\":\"\";return sign+front+dot+back;}}\n";
static char *as_shown(const char *x, const char *f, int n, const char *T) { /* 0.##  #,##0.00: Shown.ShownNumber(x,0,2,1,false). 0: it is no such format */
  int least = 0, most = 0, whole = 0, k = 0;
  bool comma = false, some = false;
  for (; k < n && f[k] != '.'; k++) { if (f[k] == '0') whole++; else if (f[k] == ',') comma = true; else if (f[k] != '#' || whole) return 0; some |= f[k] != ','; }
  if (k < n) for (k++; k < n; k++) { if (f[k] == '0' && least == most) least++; else if (f[k] != '#') return 0; most++; some = true; }
  if (!some || (T && eq(T, "decimal")) || (T && number_rank(T) && number_rank(T) < 7 && !memchr(f, '.', (size_t)n))) return 0;
  return fmt("Shown.ShownNumber(%s%s%s,%d,%d,%d,%s)", T && number_rank(T) && number_rank(T) < 7 ? "(double)(" : "", x, T && number_rank(T) && number_rank(T) < 7 ? ")" : "", least, most, whole, comma ? "true" : "false");
}
static char *text_shown(Words *w, int i, char *t, bool wait) { /* $"{x:0.0}" at i, or one in a hole of it. 0: nothing to do */
  Buf b = {0};
  int done = 0, d = 0, open = 0, colon = 0, comma = 0;
  put(&b, "");
  for (int k = 2; t[k]; k++) {
    if (t[k] == '{' && !d && t[k + 1] == '{') { k++; continue; }
    if (t[k] == '"' && d && t[k - 1] == '$') { /* a text in a hole, with holes of its own */
      int e = k + 1;
      for (int in = 0; t[e] && (in || t[e] != '"'); e++) { if (t[e] == '\\') e++; else if (!in && t[e] == '{' && t[e + 1] == '{') e++; else if (t[e] == '{') in++; else if (t[e] == '}' && in) in--; else if (in && t[e] == '"') { e++; while (t[e] && t[e] != '"') e += 1 + (t[e] == '\\'); } if (!t[e]) return 0; }
      if (!t[e]) return 0;
      char *now = text_shown(w, i, slice(t, k - 1, e + 1), wait);
      if (now) { char *all = fmt("%s%s%s", slice(t, 0, k - 1), now, t + e + 1), *more = text_shown(w, i, all, wait); return more ? more : all; }
      k = e;
      continue;
    }
    if (d && t[k] == '.' && !strncmp(t + k, ".ToString(\"", 11)) { /* {(b>9?"-":b.ToString("0.0"))} */
      int a = k, e = k + 11;
      while (a > 3 && (name_sign(t[a - 1]) || t[a - 1] == '.')) a--;
      while (t[e] && t[e] != '"' && t[e] != '\\') e++;
      char *x = slice(t, a, k), *f = slice(t, k + 11, e), *T = a < k && !isdigit((unsigned char)*x) && t[e] == '"' && t[e + 1] == ')' && strpbrk(f, "0#") && !isalpha((unsigned char)*f) ? guess_text(w, i, x) : 0, *now = T ? as_shown(x, f, (int)strlen(f), T) : 0;
      if (now) { char *all = fmt("%s%s%s", slice(t, 0, a), now, t + e + 2), *more = text_shown(w, i, all, wait); return more ? more : all; }
    }
    if (t[k] == '"' && d) { k++; while (t[k] && t[k] != '"') k += 1 + (t[k] == '\\'); if (!t[k]) break; continue; }
    if (strchr("{([", t[k]) && (d || t[k] == '{')) { if (!d) { open = k; colon = comma = 0; } d++; }
    if (t[k] == ',' && d == 1 && !colon && !comma) comma = k;
    if (t[k] == ':' && d == 1 && !colon) colon = k;
    if (!strchr("})]", t[k]) || !d || --d) continue;
    if (!colon) continue;
    char *x = slice(t, open + 1, comma ? comma : colon), *T = guess_text(w, i, x), *now = strpbrk(slice(t, colon, k), "0#") && !isalpha((unsigned char)t[colon + 1]) && !(wait && !T) ? as_shown(x, t + colon + 1, k - colon - 1, T) : 0;
    if (!now) continue;
    put(&b, fmt("%s%s%s", slice(t, done, open + 1), now, comma ? slice(t, comma, colon) : ""));
    done = k;
  }
  if (!done) return 0;
  put(&b, t + done);
  return b.p;
}
static char *no_patterns_of_numbers(Words *w) { /* $"{x:0.##}"  x.ToString("#,##0.00") */
  nhabits = 0;
  bool done_ = false, wait = false; /* new{Total=g.Sum(x=>x.Price)}, a decimal: it gets its class first */
  if (anywhere(w, 0, w->n, "decimal")) for (int i = 0; i + 1 < w->n && !wait; i++) wait = (same_word(w, i, "new") && sign(w, i + 1, '{')) || (same_word(w, i, "var") && sign(w, i + 1, '(')); /* foreach(var (name,price) in ...) */
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"')) continue;
    char *t = word_at(w, i);
    int n = (int)strlen(t);
    if (*t == '"' && sign(w, i - 1, '(') && same_word(w, i - 2, "ToString") && of_it(w, i - 2)) {
      int s = value_start(w, i - 3), c = closing(w, i - 1, w->n);
      if (s < 0 || c >= w->n || strchr("DFNXPEG", t[1]) || (wait && !guess(w, s, i - 3))) continue;
      char *now = as_shown(part(w, s, i - 3), t + 1, n - 2, guess(w, s, i - 3));
      if (now) { cut_words(w, s, c + 1, now); done_ = true; }
      continue;
    }
    if (*t != '$') continue;
    char *now = text_shown(w, i, t, wait);
    if (now) { cut_words(w, i, i + 1, now); done_ = true; }
  }
  if (!done_) return 0;
  return fmt("%s%s", with_habits(w->s), strstr(w->s, "string ShownNumber(") || strstr(w->s, "string shown_number(") ? "" : shown_number);
}
