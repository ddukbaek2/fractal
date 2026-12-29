/* functions in functions of C#: they get out, and what they used of the function around them is given to them.
     void Add(string name){rows.Add(name+extra);}  Add("a");       static void Add(List<string> rows,int extra,string name){...}  Add(rows,extra,"a");
     Func<int,int> twice=x=>x*extra;               twice(7)        static int twice(int extra,int x)=>x*extra;                    twice(extra,7)
     void Count(int n){total+=n;}                  Count(2);       static int Count(int total,int n){total+=n;return total;}      total=Count(total,2);
   The names are taken as they are when it is called, as in C#. What sets two of them, or gives a value and sets one: these stand in an object then, class Kept{int i;}, and all of the function says kept.i */
typedef struct { int at, end, body, stop; char *name, *gives, *params; bool arrow; } Inner; /* from at to end. body to stop is what it does */
static int path_start(Words *w, int dot);
static char *numbers_in(Words *w, int o) { /* {1,-2.5}: double. 0: not only numbers, or 2.5f 2.5m 5L */
  int c = closing(w, o, w->n);
  bool part_ = false, any = false;
  for (int i = o + 1; i < c; i++) {
    if (sign(w, i, '0')) { if (strpbrk(word_at(w, i), "fFmMlLuUxX")) return 0; any = true; part_ |= strpbrk(word_at(w, i), ".eEdD") != 0; }
    else if (sign(w, i, '.') && sign(w, i + 1, '0')) part_ = true;
    else if (!strchr("-+,", w->w[i].k)) return 0;
  }
  return !any || c >= w->n ? 0 : part_ ? "double" : "int";
}
static char *guess(Words *w, int a, int b);
static char *guess_said(Words *w, int a, int b) { /* var day=DateTime.On(2024,7,1); */
  char *T = guess(w, a, b);
  return T && *T != '(' && !eq(T, "var") && !eq(T, "null") ? T : 0;
}
static char *type_said(Words *w, Thrower *f, int n, int d, int g) { /* type_known, and var parts=s.Split(',') */
  char *type = type_known(w, d, g);
  if (type || !same_word(w, d - 1, "var")) return type;
  if (same_word(w, d + 1, "in") && same_word(w, d + 2, "new") && sign(w, d + 3, '[') && sign(w, d + 5, '{')) return sign(w, d + 6, '"') ? "string" : numbers_in(w, d + 5) ? numbers_in(w, d + 5) : sign(w, d + 6, '\'') ? "char" : 0; /* foreach(var s in new[]{"a","b"}) */
  if (same_word(w, d + 1, "in") && same_word(w, d + 2, "new") && sign(w, d + 3, 'a') && sign(w, d + 4, '[') && sign(w, d + 5, ']')) return word_at(w, d + 3);
  if (same_word(w, d + 1, "in") && !sign(w, d + 3, ')')) {
    int o = d - 1;
    while (o > g && !sign(w, o, '(')) o--;
    int c = closing(w, o, w->n), k = c - 1;
    if (!sign(w, k, ')')) return 0;
    for (int q = 0; k > d; k--) { if (sign(w, k, ')')) q++; if (sign(w, k, '(') && --q == 0) break; }
    if (same_word(w, k - 1, "Split") && path_start(w, k - 2) == d + 2) return "string";
    if (same_word(w, k - 1, "Range") && same_word(w, k - 3, "Enumerable")) return "int";
    if (k - 1 == d + 2) for (int q = 0; q < n; q++) if (f[q].type < f[q].name && same_word(w, f[q].name, word_at(w, k - 1))) { char *of = part(w, f[q].type, f[q].name); size_t m = strlen(of); while (m && of[m - 1] == ' ') m--; if (m > 2 && !strncmp(of + m - 2, "[]", 2)) return slice(of, 0, (int)m - 2); if (!strncmp(of, "List<", 5)) return slice(of, 5, (int)m - 1); }
    return 0;
  }
  if (same_word(w, d + 1, "in") && sign(w, d + 2, 'a') && sign(w, d + 3, ')')) {
    for (int k = 0; k < n; k++) if (d > f[k].open && d < f[k].end) {
      int l = declared_near(w, &f[k], d - 3, word_at(w, d + 2));
      char *of = l > 0 ? type_said(w, f, n, l, f[k].o) : 0;
      size_t m = of ? strlen(of) : 0;
      if (m > 2 && !strcmp(of + m - 2, "[]")) return slice(of, 0, (int)m - 2);
      if (of && !strncmp(of, "List<", 5)) return slice(of, 5, (int)m - 1);
    }
    return 0;
  }
  if (!sign(w, d + 1, '=')) return 0;
  int v = d + 2, s = find_sign(w, v, w->n, ';');
  if (sign(w, v, 'a') && sign(w, v + 1, '(') && closing(w, v + 1, w->n) + 1 == s) for (int k = 0; k < n; k++) if (f[k].type < f[k].name && same_word(w, f[k].name, word_at(w, v))) return part(w, f[k].type, f[k].name);
  if (sign(w, s - 1, ')')) {
    int o = s - 1;
    for (int d_ = 0; o > v; o--) { if (sign(w, o, ')')) d_++; if (sign(w, o, '(') && --d_ == 0) break; }
    char *last = word_at(w, o - 1);
    bool plain = sign(w, o - 2, '.');
    for (int k = v; k < o && plain; k++) if (strchr("+-*/?&|<>", w->w[k].k)) plain = false;
    if (!plain) return guess_said(w, v, s);
    if (eq(last, "Split") || eq(last, "ReadAllLines")) return "string[]";
    if (eq(last, "ToCharArray")) return "char[]";
    if (eq(last, "Trim") || eq(last, "ToString") || eq(last, "Substring") || eq(last, "Replace") || eq(last, "ToLower") || eq(last, "ToUpper") || eq(last, "ReadAllText") || eq(last, "ReadToEnd") || eq(last, "Join")) return "string";
    if (same_word(w, o - 3, "int") && eq(last, "Parse")) return "int";
    if (same_word(w, o - 3, "double") && eq(last, "Parse")) return "double";
  }
  if ((same_word(w, s - 1, "Length") || same_word(w, s - 1, "Count")) && sign(w, s - 2, '.') && path_end(w, v) == s - 1) return "int";
  if (sign(w, v, '"')) { for (int k = v; k < s; k++) if (!sign(w, k, '"') && !sign(w, k, '+') && !sign(w, k, 'a')) return 0; return "string"; }
  if (sign(w, v, '-') && sign(w, v + 1, '0') && v + 2 == s) return strpbrk(word_at(w, v + 1), ".eEfFdDmMlLuUxX") ? 0 : "int";
  if (sign(w, v, '0') && v + 1 == s && strchr(word_at(w, v), '.') && !strpbrk(word_at(w, v), "fFmM")) return "double";
  return guess_said(w, v, s);
}
static bool inner_kept(Words *w, int i, Inner *in) { /* Func<int,int> twice=x=>x*2;   Action<string> say=s=>{...};   also Func<int,int> f=null;f=n=>f(n-1); */
  bool func = same_word(w, i, "Func"), action = same_word(w, i, "Action");
  if ((!func && !action) || !strchr("{};", w->w[i - 1].k)) return false;
  char *types[12];
  int n = 0, e = i + 1;
  if (sign(w, e, '<')) {
    int z = type_end(w, i, w->n) - 1;
    if (z <= e || !sign(w, z, '>')) return false;
    for (int a = e + 1, d = 0, k = a; k <= z && n < 12; k++) {
      if (k == z || (sign(w, k, ',') && !d)) { types[n++] = part(w, a, k); a = k + 1; }
      else if (strchr("<([", w->w[k].k)) d++;
      else if (strchr(">)]", w->w[k].k)) d--;
    }
    e = z + 1;
  }
  if (!sign(w, e, 'a') || !sign(w, e + 1, '=')) return false;
  int v = e + 2;
  in->name = word_at(w, e);
  if (same_word(w, v, "null") && sign(w, v + 1, ';') && same_word(w, v + 2, in->name) && sign(w, v + 3, '=')) v += 4;
  in->gives = func ? n ? types[--n] : 0 : "void";
  if (!in->gives) return false;
  Buf b = {0};
  put(&b, "");
  int a = v, z = v;
  if (sign(w, v, '(')) { a++; z = closing(w, v, w->n); v = z + 1; } else { z = v + 1; v++; }
  if (!pair(w, v, "=>")) return false;
  int k = 0;
  for (; a < z; k++) { int c = next_comma(w, a, z); if (k == n || !sign(w, c - 1, 'a')) return false; put(&b, fmt("%s%s %s", k ? "," : "", types[k], word_at(w, c - 1))); a = c + 1; }
  if (k != n) return false;
  in->params = b.p;
  in->at = i;
  in->body = v + 2;
  in->arrow = !sign(w, in->body, '{');
  in->stop = in->arrow ? find_sign(w, in->body, w->n, ';') : closing(w, in->body, w->n) + 1;
  in->end = in->arrow ? in->stop + 1 : in->stop + 1;
  return in->stop < w->n && (in->arrow || sign(w, in->stop, ';'));
}
static char *called_with(const char *text, const char *name, const char *new_, const char *more) { /* {twice(7)} in $"...": {twice(extra,7)} */
  Buf b = {0};
  size_t n = strlen(name);
  put(&b, "");
  int from = 0, k = 1;
  for (; text[k]; k++) {
    if (strncmp(text + k, name, n) || text[k + n] != '(' || name_sign(text[k - 1]) || text[k - 1] == '.') continue;
    put(&b, slice(text, from, k));
    put(&b, fmt("%s(%s%s", new_, more, *more && text[k + n + 1] != ')' ? "," : ""));
    from = k + (int)n + 1;
    k = from - 1;
  }
  put(&b, slice(text, from, k));
  return b.p;
}
static char *in_kept(Words *w, Thrower *g, char **sets, char **types, int n) { /* int i=0; ... i++  ->  var kept=new Kept();kept.i=0; ... kept.i++ */
  char *name = 0, *it = 0;
  for (int k = 1; !name; k++) { char *a = k > 1 ? fmt("Kept%d", k) : "Kept"; if (!anywhere(w, 0, w->n, a)) name = a; }
  it = free_name(w, fmt("kept%s", name + 4));
  Buf fields = {0}, first = {0};
  put(&fields, ""); put(&first, "");
  nhabits = 0;
  static bool done[1 << 16];
  if (g->end - g->o >= 1 << 16) return 0;
  memset(done, 0, (size_t)(g->end - g->o));
  for (int q = 0; q < n; q++) {
    put(&fields, fmt("public %s %s;", types[q], sets[q]));
    int d = -1;
    for (int k = g->o; k < g->end; k++) {
      if (!same_word(w, k, sets[q]) || sign(w, k - 1, '.')) continue;
      bool names_it = (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "out", "ref", "else", "case", "new", "throw", "when", 0})) || (sign(w, k - 1, '>') && behind_type(w, k)) || (sign(w, k - 1, ']') && sign(w, k - 2, '['));
      if (sign(w, k - 1, ',') && d < 0) names_it = true;
      if (!names_it) continue;
      if (d >= 0) return 0; /* two of that name */
      d = k;
    }
    if (d < 0) return 0;
    if (d < g->c) { put(&first, fmt("%s.%s=%s;", it, sets[q], sets[q])); continue; } /* a parameter */
    int a = d;
    while (a > g->open && !strchr("{};", w->w[a - 1].k)) { if (sign(w, a - 1, ')')) return 0; a--; }
    if (done[a - g->o]) continue;
    done[a - g->o] = true;
    int e = find_sign(w, a, g->end, ';'), t = type_end(w, a, w->n);
    if (e >= g->end || t <= a || !sign(w, t, 'a') || same_word(w, a, "foreach") || same_word(w, a, "for")) return 0;
    Buf b = {0};
    put(&b, "");
    for (int k = t; k < e;) {
      int c = next_comma(w, k, e), m = 0;
      while (m < n && !same_word(w, k, sets[m])) m++;
      if (m == n) put(&b, fmt("%s %s;", part(w, a, t), part(w, k, c)));
      else if (sign(w, k + 1, '=')) {
        for (int z = k + 2; z < c; z++) for (int o = 0; o < n; o++) if (anywhere(w, z, z + 1, sets[o])) return 0;
        if (sign(w, k + 2, '{')) return 0;
        put(&b, fmt("%s.%s=%s;", it, sets[m], part(w, k + 2, c)));
      }
      k = c + 1;
    }
    cut_words(w, a, e + 1, b.p);
    for (int k = a; k <= e; k++) done[k - g->o] = true;
  }
  for (int k = g->open + 1; k < g->end; k++) {
    if (done[k - g->o]) continue;
    for (int q = 0; q < n; q++) {
      if (same_word(w, k, sets[q]) && !sign(w, k - 1, '.')) { if (sign(w, k + 1, ':') || (sign(w, k + 1, '=') && strchr("{,", w->w[k - 1].k) && find_sign(w, k, g->end, ';') > find_sign(w, k, g->end, '}'))) return 0; cut_words(w, k, k + 1, fmt("%s.%s", it, sets[q])); }
    }
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *now = word_at(w, k); for (int q = 0; q < n; q++) now = named_anew(now, sets[q], fmt("%s.%s", it, sets[q])); if (!eq(now, word_at(w, k))) cut_words(w, k, k + 1, now); }
  }
  cut_words(w, g->open + 1, g->open + 1, fmt("var %s=new %s();%s", it, name, first.p));
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, fmt("class %s{%s}\n", name, fields.p));
  return with_habits(w->s);
}
static char *free_name(Words *w, const char *like);
static char *no_inner(Words *w) {
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  if (!n) return 0;
  for (int i = 1; i + 3 < w->n; i++) {
    Inner in = {0};
    int own = -1;
    for (int k = 0; k < n; k++) if (f[k].name == i) own = k;
    if (own >= 0 && around_it(f, n, i) >= 0 && f[own].open == f[own].c + 1 && f[own].type < i) {
      Thrower *o = &f[own];
      in = (Inner){.at = header_start(w, i), .name = word_at(w, i), .gives = part(w, o->type, i), .params = part(w, o->o + 1, o->c), .arrow = !sign(w, o->open, '{')};
      in.body = o->open + (in.arrow ? 2 : 0);
      in.stop = in.arrow ? o->end - 1 : o->end;
      in.end = o->end;
    } else if (own >= 0 || !inner_kept(w, i, &in)) continue;
    int g = around_it(f, n, i);
    if (g < 0 || around_it(f, n, f[g].name) >= 0 || !sign(w, f[g].open, '{')) continue; /* the outer one first */
    if (find_sign(w, 0, 1, '<') == 0) continue;
    Thrower self = {.name = in.at, .o = in.body - 1, .c = in.body - 1, .open = in.body, .end = in.stop};
    char *names[24], *types[24], *set = 0, *sets[8], *settypes[8];
    int nn = 0, nsets = 0;
    bool clear = true, recursive = false;
    Words ps = words_of(in.params);
    for (int k = in.body; k < in.stop && clear; k++) {
      char *seen[24];
      int ns = 0;
      if (sign(w, k, 'a') && !sign(w, k - 1, '.')) seen[ns++] = word_at(w, k);
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') {
        char *x = word_at(w, k);
        for (int d = 0, p = 2; x[p]; p++) {
          if (x[p] == '{') d++;
          if (x[p] == '}') d--;
          if (d > 0 && name_sign(x[p]) && !isdigit((unsigned char)x[p]) && !name_sign(x[p - 1]) && x[p - 1] != '.') { int q = p; while (name_sign(x[q])) q++; if (ns < 24) seen[ns++] = slice(x, p, q); p = q - 1; }
        }
      }
      for (int q = 0; q < ns && clear; q++) {
        if (eq(seen[q], in.name)) { recursive = true; continue; }
        for (int m = 0; m < n; m++) if (m != own && around_it(f, n, f[m].name) == g && same_word(w, f[m].name, seen[q]) && (sign(w, k + 1, '(') || sign(w, k, '"'))) clear = false; /* it calls another one, that gets out first */
        bool mine = false;
        for (int m = 0; m < ps.n; m++) mine |= same_word(&ps, m, seen[q]) && (m + 1 == ps.n || strchr(",=", ps.w[m + 1].k));
        if (mine || declared_near(w, &self, k + 1, seen[q]) > in.body || (sign(w, k + 1, 'a') && !in_words(w, k + 1, (const char *const[]){"is", "as", "in", 0}))) continue;
        int d = declared_near(w, &f[g], in.at, seen[q]);
        if (d < 0) { int later = declared_near(w, &f[g], f[g].end - 1, seen[q]); if (later > in.end) clear = false; continue; }
        if (sign(w, k + 1, '(') && sign(w, k, 'a')) { clear = false; continue; } /* a function in a variable */
        if (sign(w, k, 'a') && given_there(w, k)) {
          bool there = false;
          for (int m = 0; m < nsets; m++) there |= eq(sets[m], seen[q]);
          if (!there && nsets < 8) { settypes[nsets] = type_said(w, f, n, d, f[g].o); clear &= settypes[nsets] != 0; sets[nsets++] = seen[q]; }
          set = seen[q];
        }
        bool known = false;
        for (int m = 0; m < nn; m++) known |= eq(names[m], seen[q]);
        if (known) continue;
        char *type = nn < 24 ? type_said(w, f, n, d, f[g].o) : 0;
        if (!type) { clear = false; continue; }
        names[nn] = seen[q];
        types[nn++] = type;
      }
    }
    if (!clear) continue;
    bool together = nsets > 1 || (set && (!eq(in.gives, "void") || recursive));
    for (int k = f[g].o; k < f[g].end && clear; k++) {
      if (k >= in.at && k < in.body) continue;
      if (sign(w, k, '"') && set && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, in.name)) clear = false;
      if (!same_word(w, k, in.name) || sign(w, k - 1, '.')) continue;
      if (nn && own >= 0 && ps.n && sign(w, k + 1, ')') && sign(w, k - 1, '(') && of_it(w, k - 2)) { /* rows.Select(Line), and Line uses what is around it: rows.Select(it=>Line(it)) */
        int many = 1;
        for (int m = next_comma(&ps, 0, ps.n); m < ps.n; m = next_comma(&ps, m + 1, ps.n)) many++;
        char *x = free_name(w, "of_"), *all = many == 1 ? x : fmt("%s,%s2", x, x);
        if (many > 2) { clear = false; continue; }
        nhabits = 0;
        cut_words(w, k, k + 1, fmt(many == 1 ? "%s=>%s(%s)" : "(%s)=>%s(%s)", all, in.name, all));
        return with_habits(w->s);
      }
      if (!sign(w, k + 1, '(')) { if (nn || (own < 0 && sign(w, k + 1, '='))) clear = false; }
      else if (set && !together && !(strchr("{};)", w->w[k - 1].k) && sign(w, closing(w, k + 1, w->n) + 1, ';'))) clear = false;
    }
    if (!clear && !set) continue;
    if (nsets) { Thrower all[256]; together |= leaves_with(w, all, functions_of(w, all, 256), in.body, in.stop, false); } /* what it set before it threw stays set */
    if (!clear || together) { char *now = in_kept(w, &f[g], sets, settypes, nsets); if (now) return now; continue; }
    char *new_ = in.name;
    for (int m = 0; m < n; m++) if (m != own && same_word(w, f[m].name, in.name)) new_ = 0;
    for (int m = 2; !new_; m++) { char *it = m == 2 ? fmt("%s_%s", in.name, word_at(w, f[g].name)) : fmt("%s%d", in.name, m); if (!anywhere(w, 0, w->n, it)) new_ = it; }
    Buf takes = {0}, args = {0}, body = {0};
    put(&takes, ""); put(&args, ""); put(&body, "");
    for (int m = 0; m < nn; m++) { put(&takes, fmt("%s%s %s", m ? "," : "", types[m], names[m])); put(&args, fmt("%s%s", m ? "," : "", names[m])); }
    nhabits = 0;
    int copied = in.body;
    for (int k = f[g].o; k < f[g].end; k++) {
      if (k >= in.at && k < in.body) continue;
      bool there = k >= in.body && k < in.stop;
      char *now = 0;
      int e = k + 1;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, in.name)) now = called_with(word_at(w, k), in.name, new_, args.p);
      else if (same_word(w, k, in.name) && !sign(w, k - 1, '.')) { if (sign(w, k + 1, '(')) { e = k + 2; now = fmt("%s%s(%s%s", set ? fmt("%s=", set) : "", new_, args.p, nn && !sign(w, k + 2, ')') ? "," : ""); } else now = fmt("%s", new_); }
      else if (there && set && same_word(w, k, "return") && sign(w, k + 1, ';')) now = fmt("return %s", set);
      if (!now) continue;
      if (there) { put(&body, part(w, copied, k)); if (k > copied && name_sign(w->s[w->w[k].from - 1]) == 0 && w->w[k - 1].to < w->w[k].from) put(&body, " "); put(&body, now); if (e == k + 1 && w->w[k].to < w->w[k + 1].from) put(&body, " "); copied = e; }
      else cut_words(w, k, e, now);
    }
    put(&body, part(w, copied, in.stop));
    char *does = body.p;
    if (set && in.arrow) does = fmt("{%s;return %s;}", does, set);
    else if (set) { does[strlen(does) - 1] = 0; does = fmt("%sreturn %s;}", does, set); }
    else if (in.arrow) does = eq(in.gives, "void") ? fmt("{%s;}", does) : fmt("{return %s;}", does);
    char *gives = in.gives;
    if (set) for (int m = 0; m < nn; m++) if (eq(names[m], set)) gives = types[m];
    int head = header_start(w, f[g].name);
    cut_words(w, in.at, in.end, "");
    cut_words(w, head, head, fmt("%s%s %s(%s%s%s)%s\n    ", anywhere(w, head, f[g].name, "static") ? "static " : "", gives, new_, takes.p, nn && ps.n ? "," : "", in.params, does));
    return with_habits(w->s);
  }
  return 0;
}
