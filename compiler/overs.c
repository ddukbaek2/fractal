/* void Add(int v){...} and N Add(N n,int v){...} in one class of C#: the second is Add2. Which one a call means is told by how many values it hands over, and by their types */
static int over_fits(Words *w, const char *want, char *has) { /* 3: the same. 2, 1: it can be handed over. 0: it cannot */
  if (!has) return 1;
  char *p = no_ask((char *)want), *a = no_ask(has);
  if (eq(p, a)) return 3;
  if (number_rank(p) || number_rank(a)) return number_rank(p) && number_rank(a) ? number_rank(p) > number_rank(a) || (eq(a, "char") && eq(p, "int")) ? 2 : 0 : eq(p, "object") ? 1 : 0;
  if (eq(p, "string") || eq(a, "string") || eq(p, "bool") || eq(a, "bool")) return eq(p, "object") || (eq(a, "string") && eq(p, "IEnumerable<char>")) ? 1 : 0;
  char *x = each_of(p), *y = each_of(a);
  if (x && y) return eq(x, y) ? 2 : 0;
  if ((x == 0) != (y == 0)) return 0;
  int c = class_named(w, a);
  if (c >= 0 && class_named(w, p) >= 0) { /* Circle for a Shape */
    for (int deep = 0; deep < 8 && c >= 0; deep++) {
      int k = c + 1;
      if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
      if (!sign(w, k, ':')) return 0;
      for (int q = k + 1; q < w->n && !strchr("{;", w->w[q].k); q++) if (same_word(w, q, p)) return 2;
      c = class_named(w, word_at(w, k + 1));
    }
    return 0;
  }
  return 1;
}
typedef struct { int f, least, most, n; char *types[16]; } Over;
static int over_meant(Words *w, Over *of, int n, int o, bool *clear) { /* the call with its ( at o means which of them? */
  int c = closing(w, o, w->n), count = arguments_of(w, o, c), best = -1, most = -1;
  bool twice = false;
  for (int q = 0; q < n; q++) {
    if (count < of[q].least || count > of[q].most) continue;
    int all = 0, k = o + 1;
    for (int m = 0; m < count; m++) {
      int z = next_comma(w, k, c), from = k;
      char *T = 0;
      if (sign(w, k, 'a') && sign(w, k + 1, ':') && !sign(w, k + 2, ':')) { *clear = false; return -1; }
      bool out = in_words(w, k, (const char *const[]){"out", "ref", 0});
      if (out) from++;
      bool lambda = pair(w, from + 1, "=>") || (sign(w, from, '(') && pair(w, closing(w, from, z) + 1, "=>")), func = strstr(of[q].types[m], "Func<") || strstr(of[q].types[m], "Action") || strstr(of[q].types[m], "Predicate<");
      if (out && same_word(w, from, "var")) T = 0;
      else if (out && type_end(w, from, z) > from && sign(w, type_end(w, from, z), 'a')) T = close_up(part(w, from, type_end(w, from, z)));
      else T = guess(w, from, z);
      int fit = lambda != func && lambda ? 0 : same_word(w, from, "null") && z == from + 1 ? (number_rank(of[q].types[m]) || eq(of[q].types[m], "bool") ? 0 : 1) : over_fits(w, of[q].types[m], T);
      if (!fit) { all = -1; break; }
      all += fit;
      k = z + 1;
    }
    if (all < 0) continue;
    if (all == most) twice = true;
    if (all > most) { most = all; best = q; twice = false; }
  }
  if (twice || best < 0) *clear = false;
  return best;
}
static char *no_same_names(Words *w) {
  Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    char *name = word_at(w, f[k].name);
    int in = -1, m = 0;
    if (f[k].maker || !sign(w, f[k].name - 1, 'a') * !strchr(">]?)", w->w[f[k].name - 1].k)) continue;
    for (int i = f[k].name, d = 0; i >= 0; i--) { if (sign(w, i, '}')) d++; if (sign(w, i, '{') && d-- == 0) { in = i; break; } }
    if (in < 0 || (class_around(w, f[k].name) && eq(class_around(w, f[k].name), name))) continue;
    Over of[8];
    bool clear = true;
    for (int j = k; j < n && clear; j++) {
      if (f[j].maker || !same_word(w, f[j].name, name) || f[j].name > closing(w, in, w->n)) continue;
      int at = -1;
      for (int i = f[j].name, d = 0; i >= 0; i--) { if (sign(w, i, '}')) d++; if (sign(w, i, '{') && d-- == 0) { at = i; break; } }
      if (at != in) continue;
      if (m == 8) { clear = false; break; }
      of[m] = (Over){.f = j};
      for (int i = header_start(w, f[j].name); i < f[j].name; i++) if (in_words(w, i, (const char *const[]){"override", "virtual", "abstract", 0})) clear = false;
      for (int p = f[j].o + 1; p < f[j].c && clear; p = comma_between(w, p, f[j].c) + 1) {
        int t = p;
        while (in_words(w, t, (const char *const[]){"out", "ref", "in", "this", 0})) t++;
        if (same_word(w, p, "this") || same_word(w, p, "params")) { clear = false; break; }
        int e = whole_type(w, t, f[j].c);
        e += sign(w, e, '?');
        if (e == t || !sign(w, e, 'a') || of[m].n == 16) { clear = false; break; }
        of[m].types[of[m].n++] = close_up(part(w, t, e));
        of[m].most++;
        if (!sign(w, e + 1, '=')) of[m].least++;
      }
      m++;
    }
    if (m < 2 || !clear) continue;
    int c = class_around(w, f[k].name) ? class_named(w, class_around(w, f[k].name)) : -1, end = closing(w, in, w->n);
    if (c < 0) continue;
    char *own = word_at(w, c), *to[8];
    for (int q = 1, x = 2; q < m; x++) { char *it = fmt(is_upper(name) ? "%sWay%d" : "%s%d", name, x); if (!anywhere(w, 0, w->n, it)) to[q++] = it; }
    to[0] = name;
    bool derived = false;
    for (int i = 0; i + 1 < w->n; i++) if (sign(w, i, ':') && same_word(w, i + 1, own) && !sign(w, i + 2, '.')) derived = true;
    nhabits = 0;
    for (int i = 0; i < w->n && clear; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", name))) { /* $"{Add(1,2)}" */
        char *s = w->s;
        for (int x = w->w[i].from + 2; x < w->w[i].to && clear; x++) {
          if (strncmp(s + x, name, strlen(name)) || name_sign(s[x - 1]) || s[x + (int)strlen(name)] != '(') continue;
          Words y = words_within(s, x, w->w[i].to - 1);
          int z = closing(&y, 1, y.n), count = z < y.n ? arguments_of(&y, 1, z) : -1, meant = -1, many = 0;
          for (int q = 0; q < m; q++) if (count >= of[q].least && count <= of[q].most) { meant = q; many++; }
          if (many > 1 && z < y.n) { /* $"{Escape(src)}": by the type of src */
            int fits = 0, which = -1;
            for (int q = 0; q < m; q++) {
              if (count < of[q].least || count > of[q].most) continue;
              bool all = true;
              for (int a = 2, k_ = 0; a < z && all; a = next_comma(&y, a, z) + 1, k_++) {
                int e = next_comma(&y, a, z);
                char *T = sign(&y, a, '"') && e == a + 1 ? "string" : sign(&y, a, '\'') && e == a + 1 ? "char" : sign(&y, a, '0') && e == a + 1 ? (strchr(word_at(&y, a), '.') ? "double" : "int") : sign(&y, a, 'a') && e == a + 1 ? of_named(w, i, word_at(&y, a)) : 0;
                all = T && k_ < of[q].n && over_fits(w, of[q].types[k_], T);
              }
              if (all) { fits++; which = q; }
            }
            if (fits == 1) { many = 1; meant = which; }
          }
          if (s[x - 1] == '.') { int v = x - 1; while (v > w->w[i].from && name_sign(s[v - 1])) v--; char *T = eq(slice(s, v, x - 1), "this") || eq(slice(s, v, x - 1), own) ? own : of_named(w, i, slice(s, v, x - 1)); if (T && !eq(no_ask(T), own)) continue; if (!T) clear = false; }
          else if (i < in || i > end) continue;
          if (many != 1) clear = false;
          else if (meant) { Habit h = {x, x + (int)strlen(name), to[meant]}; ADD(habits_, nhabits, h); }
        }
        continue;
      }
      if (!same_word(w, i, name)) continue;
      bool defines = false;
      for (int q = 0; q < m; q++) if (f[of[q].f].name == i) { defines = true; if (q) cut_words(w, i, i + 1, to[q]); }
      if (defines) continue;
      if (of_it(w, i)) {
        int s = value_start(w, i - 1), z = i - 1 - sign(w, i - 2, '?');
        char *T = s < 0 ? 0 : z == s + 1 && (same_word(w, s, "this") || same_word(w, s, own)) ? own : guess(w, s, z);
        if (!T && z == s + 1 && sign(w, s, 'a') && isupper((unsigned char)*word_at(w, s)) && !of_name(w, s)) continue; /* Math.Max */
        if (!T) { clear = false; break; }
        if (!eq(no_ask(T), own)) { if (derived && class_named(w, no_ask(T)) >= 0) clear = false; continue; }
      } else if (i < in || i > end) { if (derived) { char *here = class_around(w, i); if (here && !eq(here, own) && sign(w, i + 1, '(')) clear = false; } continue; }
      if (!sign(w, i + 1, '(')) { if (strchr("(,=", w->w[i - 1].k) && strchr("),;", w->w[i + 1].k) && !of_name(w, i)) clear = false; continue; } /* xs.Select(Add) */
      if (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "in", "else", "await", "throw", "not", "and", "or", "is", "case", "do", 0})) continue; /* defined in a function, or in a class in there */
      int meant = over_meant(w, of, m, i + 1, &clear);
      if (clear && meant > 0) cut_words(w, i, i + 1, to[meant]);
    }
    if (clear && nhabits) return with_habits(w->s);
  }
  return 0;
}
/* class P{public P(){...} public P(int x):this(x,5){...}}: each is a function that gives the thing back, P Made1(){...return this;}. new P(3) is new P().Made2(3) */
static bool begun_under(Words *w, int cn, Over *of, int m, int *at, int *ps, int *open, int o) { /* class P{P():this("a"){} P(string s){..}} class Q:P{Q(string s):base(s){..}}: void StartP1(){StartP2("a");} void StartP2(string s){..}, P(){StartP1();} P(string s){StartP2(s);} and Q(string s){StartP2(s);..} */
  char *T = word_at(w, cn), *to[8];
  bool clear = true;
  for (int q = 0; q < m; q++) { to[q] = fmt("Start%s%d", T, q + 1); if (anywhere(w, 0, w->n, to[q])) return false; }
  nhabits = 0;
  int bare = -1; /* the one that takes nothing */
  for (int q = 0; q < m; q++) if (!of[q].least && (bare < 0 || !of[q].n)) bare = q;
  Buf ways = {0};
  put(&ways, "");
  int over = closing(w, o, w->n);
  for (int q = 0; q < m && clear; q++) {
    char *first = "";
    if (sign(w, ps[q] + 1, ':')) { int meant = over_meant(w, of, m, ps[q] + 3, &clear); if (clear) first = fmt("%s%s;", to[meant], part(w, ps[q] + 3, open[q])); }
    put(&ways, fmt("protected void %s%s{%s%s", to[q], part(w, at[q] + 1, ps[q] + 1), first, part(w, open[q] + 1, closing(w, open[q], over) + 1)));
    Buf hands = {0};
    put(&hands, "");
    for (int p = at[q] + 2; p < ps[q];) { int e = comma_between(w, p, ps[q]), d = find_sign(w, p, e, '='); put(&hands, fmt("%s%s", hands.n ? "," : "", word_at(w, d - 1))); p = e + 1; }
    cut_words(w, ps[q] + 1, closing(w, open[q], over) + 1, fmt("{%s(%s);}", to[q], hands.p));
  }
  if (!clear) { nhabits = 0; return false; }
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 1; k + 2 < w->n && clear; k++) {
    if (!same_word(w, k, "class") || !sign(w, k + 1, 'a') || !sign(w, k + 2, ':') || !same_word(w, k + 3, T)) continue;
    int own = 0, in = find_sign(w, k, w->n, '{');
    for (int g = 0; g < n && clear; g++) {
      if (f[g].type != f[g].name || !same_word(w, f[g].name, word_at(w, k + 1)) || same_word(w, f[g].name - 1, "static")) continue;
      own++;
      int b = f[g].c + 1;
      if (sign(w, b, ':') && same_word(w, b + 1, "this")) continue;
      if (!sign(w, f[g].open, '{')) { clear = false; break; }
      if (sign(w, b, ':')) { int meant = over_meant(w, of, m, b + 2, &clear); if (clear) cut_words(w, b, f[g].open + 1, fmt("{%s%s;", to[meant], part(w, b + 2, f[g].open))); }
      else if (bare < 0) clear = false;
      else cut_words(w, f[g].open + 1, f[g].open + 1, fmt("%s();", to[bare]));
    }
    if (!own && clear) { if (bare < 0 || in >= w->n) clear = false; else cut_words(w, in + 1, in + 1, fmt("public %s(){%s();}", word_at(w, k + 1), to[bare])); }
  }
  if (!clear) { nhabits = 0; return false; }
  cut_words(w, o + 1, o + 1, ways.p);
  return true;
}
static char *no_many_makers(Words *w) {
  for (int c = 0; c + 2 < w->n; c++) {
    if (!in_words(w, c, (const char *const[]){"class", "struct", 0}) || !sign(w, c + 1, 'a') || sign(w, c + 2, '(') || sign(w, c + 2, '<')) continue;
    char *T = word_at(w, c + 1);
    int o = c + 2, m = 0, at[8], ps[8], open[8];
    while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    if (!sign(w, o, '{')) continue;
    int z = closing(w, o, w->n);
    Over of[8];
    bool clear = z < w->n;
    for (int i = o + 1; i < z && clear; i++) {
      if (sign(w, i, '{')) { i = closing(w, i, z); continue; }
      if (!same_word(w, i, T) || !sign(w, i + 1, '(') || same_word(w, i - 1, "new") || sign(w, i - 1, '=') || anywhere(w, header_start(w, i), i, "static")) continue;
      int e = closing(w, i + 1, z), b = e + 1;
      if (sign(w, b, ':')) { if (!same_word(w, b + 1, "this")) { clear = false; break; } b = closing(w, b + 2, z) + 1; }
      if (!sign(w, b, '{') || m == 8) { clear = false; break; }
      for (int k = b; k < closing(w, b, z); k++) if (same_word(w, k, "return") && sign(w, k + 1, ';')) clear = false;
      at[m] = i;
      ps[m] = e;
      open[m] = b;
      of[m] = (Over){0};
      for (int p = i + 2; p < e && clear; p = next_comma(w, p, e) + 1) {
        int t = whole_type(w, p, e);
        t += sign(w, t, '?');
        if (t == p || !sign(w, t, 'a') || of[m].n == 16) { clear = false; break; }
        of[m].types[of[m].n++] = close_up(part(w, p, t));
        of[m].most++;
        if (!sign(w, t + 1, '=')) of[m].least++;
      }
      m++;
    }
    if (m < 2 || !clear) continue;
    bool under = false; /* class Q:P has its own, and each of them begins with one of these */
    for (int i = 2; i + 1 < w->n; i++) if (sign(w, i, ':') && same_word(w, i + 1, T) && !sign(w, i + 2, '.') && same_word(w, i - 2, "class")) under = true;
      else if (sign(w, i, ':') && same_word(w, i + 1, T) && !sign(w, i + 2, '.')) clear = false;
    if (under && anywhere(w, o, z, fmt("Start%s1", T))) under = false; /* they do already */
    if (!clear || (under && !begun_under(w, c + 1, of, m, at, ps, open, o))) continue;
    if (under) return with_habits(w->s);
    char *to[8];
    for (int q = 0, x = 1; q < m; x++) { char *it = fmt("Made%d", x); if (!anywhere(w, 0, w->n, it)) to[q++] = it; }
    nhabits = 0;
    for (int q = 0; q < m && clear; q++) {
      char *first = "";
      if (sign(w, ps[q] + 1, ':')) { int meant = over_meant(w, of, m, ps[q] + 3, &clear); if (clear) first = fmt("%s%s;", to[meant], part(w, ps[q] + 3, open[q])); }
      cut_words(w, header_start(w, at[q]), at[q] + 1, fmt("public %s %s", T, to[q]));
      cut_words(w, ps[q] + 1, open[q] + 1, fmt("{%s", first));
      cut_words(w, closing(w, open[q], z), closing(w, open[q], z), "return this;");
    }
    for (int i = 1; i + 2 < w->n && clear; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("new %s(", T))) clear = false;
      if (same_word(w, i, "new") && sign(w, i + 1, '(')) { /* P p=new(3); */
        if (!sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || !sign(w, i - 3, 'a') || same_word(w, i - 3, "var")) { clear = false; break; }
        if (!same_word(w, i - 3, T)) continue;
        int meant = over_meant(w, of, m, i + 1, &clear);
        if (clear) cut_words(w, i + 1, i + 1, fmt(" %s().%s", T, to[meant]));
        continue;
      }
      if (!same_word(w, i, "new") || !same_word(w, i + 1, T)) continue;
      if (sign(w, i + 2, '{')) { clear = false; break; }
      if (!sign(w, i + 2, '(')) continue;
      if (sign(w, closing(w, i + 2, w->n) + 1, '{')) { clear = false; break; }
      int meant = over_meant(w, of, m, i + 2, &clear);
      if (clear) cut_words(w, i + 2, i + 2, fmt("().%s", to[meant]));
    }
    if (clear) return with_habits(w->s);
  }
  return 0;
}
static char *no_this_way(Words *w) { /* xs.Map(x=>x*2) where static List<int> Map(this List<int> xs,Func<int,int> f): Map(xs,x=>x*2) */
  Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    int p = f[k].o + 1;
    if (!same_word(w, p, "this") || !(anywhere(w, p, f[k].c, "Func") || anywhere(w, p, f[k].c, "Action") || anywhere(w, p, f[k].c, "Predicate"))) continue;
    char *name = word_at(w, f[k].name), *own = class_around(w, f[k].name);
    int others = 0;
    for (int j = 0; j < n; j++) others += j != k && same_word(w, f[j].name, name);
    if (others || !own) continue;
    nhabits = 0;
    for (int i = w->n - 1; i > 0; i--) if (same_word(w, i, name) && sign(w, i - 1, '.') && sign(w, i + 1, '(') && !same_word(w, i - 2, own)) {
      int s = value_start(w, i - 1);
      if (s < 0 || sign(w, i - 2, '?')) return 0;
      char *here = class_around(w, i);
      cut_words(w, s, s, fmt("%s%s(", here && eq(here, own) ? "" : fmt("%s.", own), name));
      cut_words(w, i - 1, i + 2, sign(w, i + 2, ')') ? "" : ",");
      return with_habits(w->s);
    }
    for (int i = 0; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt(".%s(", name))) return 0;
    cut_words(w, p, p + 1, "");
    return with_habits(w->s);
  }
  return 0;
}
