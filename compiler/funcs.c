/* Func<int,bool>, Action, Predicate<T>, Comparison<T> and delegates of C#, and the lambdas that are kept in one. A lambda becomes a function with a name, and what it used of
   the function around it is kept in a small object, which says with a number whose function it is:
     Func<int,bool> Above(int n){return x=>x>n;}  f(4)     class FuncIntBool{public int Kind;public int N;}   static bool FuncIntBool1(int x,int n){return x>n;}
                                                           static bool CallFuncIntBool(FuncIntBool f,int a0){return FuncIntBool1(a0,f.N);}
                                                           FuncIntBool Above(int n){return new FuncIntBool{Kind=1,N=n};}  CallFuncIntBool(f,4)
   Whatever is not clear stays (a variable that changes afterwards, a lambda that needs this), and the check says what to write */
typedef struct { char *name, *gives, *takes[8], *caps[24], *captypes[24]; int n, ncap, kinds; Buf calls, made; } Kept;
static Kept kept_[16];
static int nkept;
static bool kept_no; /* something is not clear */
static int kept_named(Words *w, int i) { for (int k = 0; k < nkept; k++) if (same_word(w, i, kept_[k].name)) return k; return -1; }
static int kept_among(Words *w, int a, int b) { int at = -1; for (int i = a; i < b; i++) { int k = kept_named(w, i); if (k >= 0) at = k; } return at; }
static char *type_as_name(Words *w, int a, int b) { /* Dictionary<string,int[]>: DictionaryStringInts */
  Buf n = {0};
  put(&n, "");
  for (int i = a; i < b; i++) { if (sign(w, i, 'a')) { char *x = word_at(w, i); put(&n, fmt("%c%s", toupper((unsigned char)*x), x + 1)); } if (sign(w, i, '[')) put(&n, "s"); }
  return n.p;
}
static int angle_end(Words *w, int i) { /* behind the > of Func<int,int>, and not behind the [] of Func<int,int>[] */
  int d = 0;
  if (type_end(w, i, w->n) <= i) return i;
  for (int k = i + 1; k < w->n; k++) { if (sign(w, k, '<')) d++; if (sign(w, k, '>') && --d == 0) return k + 1; }
  return i;
}
static char *kept_types(char *text) { /* one type gets its name, everywhere. 0: there is none left */
  Words w_ = words_of(text), *w = &w_;
  for (int i = 0; i + 1 < w->n; i++) {
    if (same_word(w, i, "delegate") && sign(w, i + 1, 'a')) { /* delegate bool Test(int x); */
      int t = type_end(w, i + 1, w->n), z = find_sign(w, i, w->n, ';');
      if (!sign(w, t, 'a') || !sign(w, t + 1, '(') || closing(w, t + 1, w->n) != z - 1 || nkept == 16 || kept_among(w, i, z) >= 0) { kept_no = true; return 0; }
      Kept *f = &kept_[nkept++];
      *f = (Kept){.name = word_at(w, t), .gives = part(w, i + 1, t)};
      for (int k = t + 2; k < z - 1;) { int e = comma_between(w, k, z - 1); if (f->n == 8 || in_words(w, k, (const char *const[]){"ref", "out", "params", 0})) { kept_no = true; return 0; } f->takes[f->n++] = part(w, k, e - 1); k = e + 1; }
      nhabits = 0;
      cut_words(w, header_start(w, i), z + 1, "");
      return with_habits(text);
    }
    static const char *const its[] = {"Func", "Action", "Predicate", "Comparison", "Converter", 0};
    if (!in_words(w, i, its) || of_it(w, i)) continue;
    bool bare = !sign(w, i + 1, '<');
    if (bare && (!same_word(w, i, "Action") || !(sign(w, i + 1, 'a') || strchr(">[?,", w->w[i + 1].k)) || sign(w, i - 1, 'a') * !in_words(w, i - 1, (const char *const[]){"public", "private", "static", "readonly", "internal", "protected", "new", 0}))) continue;
    int e = bare ? i + 1 : angle_end(w, i), args[10], n = 0;
    if (e <= i) continue;
    bool more = false;
    for (int k = i + 1; k < e; k++) more |= in_words(w, k, its);
    if (more) continue; /* the one in it first */
    if (!bare) { args[n++] = i + 2; for (int k = i + 2, d = 0; k < e - 1; k++) { if (strchr("<([", w->w[k].k)) d++; if (strchr(">)]", w->w[k].k)) d--; if (sign(w, k, ',') && !d) { if (n == 9) { kept_no = true; return 0; } args[n++] = k + 1; } } }
    args[n] = e;
    if (nkept == 16) { kept_no = true; return 0; }
    Kept *f = &kept_[nkept++];
    *f = (Kept){.name = free_name(w, fmt("%s%s", word_at(w, i), bare ? "Plain" : type_as_name(w, i + 2, e - 1)))};
    bool func = same_word(w, i, "Func") || same_word(w, i, "Converter");
    f->gives = func ? part(w, args[n - 1], e - 1) : same_word(w, i, "Action") ? "void" : same_word(w, i, "Predicate") ? "bool" : "int";
    for (int k = 0; k < n - func; k++) f->takes[f->n++] = part(w, args[k], args[k + 1] - 1);
    if (same_word(w, i, "Comparison")) f->takes[f->n++] = f->takes[0];
    char *all = close_up(part(w, i, e));
    nhabits = 0;
    for (int k = i; k < w->n; k++) {
      if (!same_word(w, k, word_at(w, i)) || of_it(w, k)) continue;
      int z = bare ? k + 1 : sign(w, k + 1, '<') ? angle_end(w, k) : k;
      if (z <= k || !eq(close_up(part(w, k, z)), all) || (bare && (sign(w, k + 1, '<') || !(sign(w, k + 1, 'a') || strchr(">[?,", w->w[k + 1].k))))) continue;
      cut_words(w, k, z + (sign(w, z, '?') && sign(w, z + 1, 'a')), f->name);
      k = z - 1;
    }
    return with_habits(text);
  }
  return 0;
}
static char *each_of(char *t);
static bool kept_deep(Words *w, int d) { if (same_word(w, d - 1, "var") && sign(w, d + 1, '=') && same_word(w, d + 2, "new")) { d += 3; while (d < w->n && !strchr("({;", w->w[d].k)) d++; } return sign(w, d - 1, '>') && (sign(w, d - 2, '>') || sign(w, d - 2, ']')); } /* Dictionary<string,List<F>> m: what comes out of it is a list */
static int kept_type_(Words *w, Thrower *f, int n, int d);
static int in_class_of(Words *w, int q, int i) { char *A = class_around(w, q), *B = class_around(w, i); return A && B ? eq(A, B) : !A && !B; } /* the fields of the own class come first: two classes may have a step */
static int kept_type(Words *w, Thrower *f, int n, int d) { static int deep; if (deep > 6) return -1; deep++; int k = kept_type_(w, f, n, d); deep--; return k; }
static int kept_type_(Words *w, Thrower *f, int n, int d) { /* the variable that is declared at d keeps a function. -1: no. 100+k: a list or a Map of them */
  int k = kept_named(w, d - 1);
  if (k >= 0) return k;
  if (sign(w, d - 1, '>') || (sign(w, d - 1, ']') && sign(w, d - 2, '['))) { int h = d - 1; while (h > 0 && !strchr("(){};=", w->w[h].k)) h--; k = kept_among(w, h + 1, d); return k < 0 ? -1 : 100 + k; }
  if (!same_word(w, d - 1, "var")) return -1;
  if (same_word(w, d - 2, "out")) { /* m.TryGetValue(key,out var f) */
    int o = d - 2;
    for (int deep = 0; o > 0; o--) { if (sign(w, o, ')')) deep++; if (sign(w, o, '(') && deep-- == 0) break; }
    if (!same_word(w, o - 1, "TryGetValue") || !sign(w, o - 3, 'a')) return -1;
    for (int q = 1; q < w->n; q++) if (q != d && same_word(w, q, word_at(w, o - 3))) { int t = kept_type(w, f, n, q); if (t >= 100) return kept_deep(w, q) ? t : t - 100; }
    return -1;
  }
  int a = d + 2, z = same_word(w, d + 1, "in") ? closing(w, d - 2, w->n) : find_sign(w, d, w->n, ';');
  if (!sign(w, a, 'a')) return -1;
  if (same_word(w, a, "new") && sign(w, z, ';')) { /* var f=new Parser(s).Parse(); */
    int t = whole_type(w, a + 1, z), c = sign(w, t, '(') ? closing(w, t, z) : z;
    if (c < z && sign(w, c + 1, '.')) { char *T = guess(w, a, z); for (int q = 0; q < nkept && T; q++) if (eq(no_ask(T), kept_[q].name)) return q; return -1; }
  }
  if (same_word(w, a, "new")) { k = kept_among(w, a, sign(w, z - 1, '}') ? find_sign(w, a, z, '{') : z); return k < 0 ? -1 : same_word(w, a + 1, kept_[k].name) && !sign(w, a + 2, '[') ? k : 100 + k; }
  int e = a;
  while (sign(w, e + 1, '.') && sign(w, e + 2, 'a')) e += 2;
  if (e > a && in_words(w, a, (const char *const[]){"int", "long", "double", "decimal", "bool", "string", "char", "Math", "Convert", "Enum", "DateTime", "Regex", "TimeSpan", 0}) && class_named(w, word_at(w, a)) < 0) return -1; /* int.Parse(s), beside a Parse of the program */
  if (sign(w, e + 1, '(') && closing(w, e + 1, w->n) == z - 1) { for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, e))) { k = kept_named(w, f[q].type); int m = kept_among(w, f[q].type, f[q].name); return k >= 0 || m < 0 ? k : 100 + m; } return -1; }
  bool one = sign(w, e + 1, '[') && closing(w, e + 1, w->n) == z - 1;
  if (!one && e + 1 != z) return -1;
  if (!one && e > a) { char *T = guess(w, a, e + 1); for (int q = 0; q < nkept && T; q++) if (eq(no_ask(T), kept_[q].name)) return q; } /* var step=one.Step; */
  for (int own = 1; own >= 0; own--) for (int q = 1; q < w->n; q++) if (q != d && same_word(w, q, word_at(w, e)) && !of_it(w, q) && in_class_of(w, q, d) >= own) { int t = kept_type(w, f, n, q); if (t >= 0) return one && kept_deep(w, q) && !same_word(w, d + 1, "in") ? t : one || same_word(w, d + 1, "in") ? (t >= 100 ? t - 100 : -1) : t; }
  return -1;
}
static int kept_name(Words *w, Thrower *f, int n, int i) { /* what the variable or field at i keeps */
  int g = around_it(f, n, i), d = of_it(w, i) ? -1 : -2;
  if (d == -2 && g >= 0) { d = declared_near(w, &f[g], i, word_at(w, i)); if (d > 0) return kept_type(w, f, n, d); }
  if (of_it(w, i)) { /* r.Added, where another class has an Added too */
    int a = value_start(w, i - 1);
    char *O = a < 0 ? 0 : guess(w, a, i - 1);
    int c = O ? class_named(w, no_ask(O)) : -1, o = c < 0 ? -1 : find_sign(w, c, w->n, '{');
    for (int q = o + 1; o > 0 && q < closing(w, o, w->n); q++) {
      if (sign(w, q, '{') && !(sign(w, q - 1, 'a') && same_word(w, q + 1, "get"))) { q = closing(w, q, w->n); continue; }
      if (sign(w, q, '(')) { q = closing(w, q, w->n); continue; }
      if (!same_word(w, q, word_at(w, i)) || of_it(w, q) || !(strchr("=;", w->w[q + 1].k) || (sign(w, q + 1, '{') && same_word(w, q + 2, "get"))) || pair(w, q + 1, "=>")) continue;
      int t = kept_type(w, f, n, q);
      if (t >= 0) return t;
    }
  }
  for (int own = !of_it(w, i); own >= 0; own--) for (int q = 1; q < w->n; q++) if (same_word(w, q, word_at(w, i)) && !of_it(w, q) && in_class_of(w, q, i) >= own && (strchr("=;,)", w->w[q + 1].k) || (sign(w, q + 1, '{') && same_word(w, q + 2, "get"))) && !pair(w, q + 1, "==") && !same_word(w, q - 1, "var")) { int t = kept_type(w, f, n, q); if (t >= 0) return t; }
  return -1;
}
static int kept_place(Words *w, Thrower *f, int n, int at) { /* which of them does the value have to be that begins at at? -1: none, the library takes it */
  int b = at - 1;
  bool asked = false;
  for (int d = 0; b > 0; b--) {
    if (strchr(")]}", w->w[b].k)) { d++; continue; }
    if (strchr("([{", w->w[b].k)) { if (d-- == 0) break; continue; }
    if (d) continue;
    if (sign(w, b, '=') && !pair(w, b, "=>") && !pair(w, b - 1, "==") && !pair(w, b - 1, "!=") && !pair(w, b - 1, "<=") && !pair(w, b - 1, ">=")) break;
    if (sign(w, b, '>') && pair(w, b - 1, "=>")) break;
    if (sign(w, b, ',') || sign(w, b, ';') || same_word(w, b, "return")) break;
    if (strchr("?:", w->w[b].k)) asked = true;
    else if (b == at - 1) return -1;
  }
  if (b != at - 1 && !asked) return -1;
  if (sign(w, b, '=')) {
    int e = b - 1;
    if (strchr("+-", w->w[e].k)) { kept_no |= kept_name(w, f, n, e - 1) >= 0; return -1; }
    if (sign(w, e, ']')) {
      int o = e;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ']')) d++; if (sign(w, o, '[') && --d == 0) break; }
      if (sign(w, o - 1, 'a')) { int t = kept_name(w, f, n, o - 1); return t >= 100 ? t - 100 : -1; }
      b = o - 1; /* ["+"]=x=>...: what is around it */
    }
    else { int t = sign(w, e, 'a') ? kept_named(w, e - 1) >= 0 ? kept_named(w, e - 1) : kept_name(w, f, n, e) : -1; return t >= 100 ? -1 : t; }
  }
  else if (same_word(w, b, "return")) { int g = around_it(f, n, b); return g < 0 ? -1 : kept_named(w, f[g].type); }
  else if (sign(w, b, '>')) { for (int q = 0; q < n; q++) if (f[q].open == b - 1) return kept_named(w, f[q].type); return -1; }
  int o = b, nth = 0;
  if (!strchr("({", w->w[o].k)) for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; }
  if (sign(w, o, '(')) {
    if (!sign(w, o - 1, 'a')) return -1;
    for (int a = o + 1, c = closing(w, o, w->n); a < c && a < at;) { int e = next_comma(w, a, c); if (e >= at) break; nth++; a = e + 1; }
    if (sign(w, o - 2, '.')) { /* two classes with a Get: the one of the object */
      int from = value_start(w, o - 2);
      from -= from > 0 && same_word(w, from - 1, "new"); /* new PipeInt().Use(...) */
      char *of = 0, *G = from < 0 ? 0 : guess(w, from, o - 2);
      int many = 0;
      for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, o - 1))) many++;
      for (int q = 0; q < n && G && many > 1; q++) if (same_word(w, f[q].name, word_at(w, o - 1)) && (of = class_around(w, f[q].name)) && eq(of, no_ask(G))) {
        int c = f[q].c, a = f[q].o + 1;
        for (int k = 0; k < nth && a < c; k++) a = comma_between(w, a, c) + 1;
        if (a < c && kept_named(w, a) >= 0) return kept_named(w, a);
      }
      for (int k = G ? class_named(w, no_ask(G)) : -1, turn = 0; k > 0 && turn < 9; k = base_of(w, k), turn++) { /* that of an interface has no body */
        int o_ = find_sign(w, k, w->n, '{'), z = o_ < w->n ? closing(w, o_, w->n) : 0;
        for (int q = o_ + 1; q < z; q++) {
          if (sign(w, q, '{')) { q = closing(w, q, z); continue; }
          if (!sign(w, q, '(')) continue;
          int c = closing(w, q, z), a = q + 1;
          if (same_word(w, q - 1, word_at(w, o - 1)) && (sign(w, q - 2, 'a') || strchr(">]?", w->w[q - 2].k)) && !same_word(w, q - 2, "new") && !same_word(w, q - 2, "return")) {
            for (int m = 0; m < nth && a < c; m++) a = comma_between(w, a, c) + 1;
            if (a < c && kept_named(w, a) >= 0) return kept_named(w, a);
          }
          q = c;
        }
      }
    }
    for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, o - 1))) { int c = f[q].c, a = f[q].o + 1; for (int k = 0; k < nth && a < c; k++) a = comma_between(w, a, c) + 1; if (a < c) { int k = kept_named(w, a); if (k >= 0) return k; } }
    if (same_word(w, o - 2, "new")) for (int q = 0; q + 2 < w->n; q++) if (same_word(w, q + 1, word_at(w, o - 1)) && sign(w, q + 2, '(') && in_words(w, q, (const char *const[]){"record", "class", "struct", 0})) { /* record Entry(Func<int,int> Run,string Help) */
      int c = closing(w, q + 2, w->n), a = q + 3;
      for (int k = 0; k < nth && a < c; k++) a = comma_between(w, a, c) + 1;
      return a < c ? kept_named(w, a) : -1;
    }
    if (sign(w, o - 2, '.') && in_words(w, o - 1, (const char *const[]){"Add", "TryAdd", "Push", "Enqueue", "Insert", 0}) && sign(w, o - 3, 'a')) { int t = kept_name(w, f, n, o - 3); return t >= 100 ? t - 100 : -1; }
    return -1;
  }
  if (!sign(w, o, '{')) return -1;
  if (strchr("{,", w->w[o - 1].k)) for (int d = 0; --o > 0;) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; } /* {"half",x=>x/2} */
  return kept_among(w, header_start(w, o), o);
}
static int lambda_end(Words *w, int a, int end) { /* behind the expression that begins at a */
  int asks = 0;
  for (int i = a; i < end; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, end); continue; }
    if (same_word(w, i, "new")) { int t = type_end(w, i + 1, end); if (t > i + 1) i = t - 1; continue; }
    if (strchr(")]};,", w->w[i].k)) return i;
    if (sign(w, i, '?') && !sign(w, i + 1, '.') && !sign(w, i + 1, '?') && !sign(w, i - 1, '?') && !sign(w, i + 1, '[')) asks++;
    if (sign(w, i, ':') && asks-- == 0) return i;
  }
  return end;
}
static char *of_named(Words *w, int i, char *N);
static bool kept_field(Words *w, const char *name) { /* a field of an object: not static, not const, no type */
  bool any = false;
  for (int q = 1; q + 1 < w->n; q++) {
    if (!same_word(w, q, name) || of_it(w, q)) continue;
    if (in_words(w, q - 1, (const char *const[]){"class", "struct", "enum", "record", "interface", 0})) return false;
    if (!strchr("=;,{", w->w[q + 1].k) || pair(w, q + 1, "==") || !(sign(w, q - 1, 'a') || strchr(">]?", w->w[q - 1].k))) continue;
    int h = header_start(w, q);
    if (anywhere(w, h, q, "static") || anywhere(w, h, q, "const")) return false;
    any |= anywhere(w, h, q, "public") || anywhere(w, h, q, "private") || anywhere(w, h, q, "readonly") || own_field(w, name);
  }
  return any;
}
static int lives_until(Words *w, Thrower *g, int d) { /* the } of the block that the variable at d is in */
  if (d > g->open) for (int k = d, deep = 0; k < g->end; k++) { if (sign(w, k, '{')) deep++; if (sign(w, k, '}') && deep-- == 0) return k; }
  return g->end;
}
static char *each_alone(Words *w, int a, int d, int z) { /* int n=0,sum=0;: int n=0;int sum=0; */
  char *T = part(w, a, d);
  nhabits = 0;
  for (int e = next_comma(w, d + 1, z); e < z; e = next_comma(w, e + 1, z)) cut_words(w, e, e + 1, fmt(";%s ", T));
  return with_habits(w->s);
}
static char *kept_box(Words *w, Thrower *g, int d, char *T) { /* int sum=0;Each(xs,x=>sum+=x);  the lambda and the function have the same sum: int[] sum=new int[]{0};Each(xs,x=>sum[0]+=x); */
  char *x = word_at(w, d);
  int a = header_start(w, d), z = find_sign(w, d, w->n, ';'), over = lives_until(w, g, d);
  int t = type_end(w, a, w->n);
  if (d > g->open && z < g->end && sign(w, a, 'a') && !in_words(w, a, (const char *const[]){"for", "return", 0}) && t > a && t <= d && sign(w, t, 'a') && next_comma(w, t, z) < z) return each_alone(w, a, t, z);
  if (d < g->open || z >= g->end || !sign(w, a, 'a') || (type_end(w, a, w->n) != d) || strchr(T, '[')) return 0;
  if (sign(w, d + 1, '=') ? next_comma(w, d + 2, z) < z : !sign(w, d + 1, ';')) return 0;
  nhabits = 0;
  cut_words(w, a, d, fmt("%s[] ", T));
  if (sign(w, d + 1, '=')) { cut_words(w, d + 2, d + 2, fmt("new %s[]{", T)); cut_words(w, z, z, "}"); }
  else cut_words(w, d + 1, d + 1, fmt("=new %s[1]", T));
  for (int k = z; k < over; k++) {
    if (same_word(w, k, x) && !of_it(w, k)) cut_words(w, k, k + 1, fmt("%s[0]", x));
    else if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, x)) cut_words(w, k, k + 1, named_anew(word_at(w, k), x, fmt("%s[0]", x)));
  }
  return with_habits(w->s);
}
static char *owner_named(Words *w, Thrower *f, int n, int g, int from, int at, int to, char **own, int nown) { /* xs.Sort((x,y)=>By(y,x)) in a function of an object: Shop owner=this; first, and owner.By(y,x) */
  char *C = g < 0 ? 0 : class_around(w, f[g].name);
  if (!C || !sign(w, f[g].open, '{')) return 0;
  char *owner = free_name(w, "owner");
  nhabits = 0;
  cut_words(w, f[g].open + 1, f[g].open + 1, fmt("%s %s=this;", C, owner));
  for (int m = at; m < to; m++) {
    bool text = sign(w, m, '"') && w->s[w->w[m].from] == '$';
    if (same_word(w, m, "this")) { cut_words(w, m, m + 1, owner); continue; }
    if (text) {
      char *x = word_at(w, m), *now = x;
      for (int in = 0, p = 2; x[p]; p++) {
        if (x[p] == '{') in++;
        if (x[p] == '}') in--;
        if (in <= 0 || !name_sign(x[p]) || isdigit((unsigned char)x[p]) || name_sign(x[p - 1]) || x[p - 1] == '.') continue;
        int e = p;
        while (name_sign(x[e])) e++;
        char *N = slice(x, p, e);
        bool known = false, fun = false;
        for (int q = 0; q < nown; q++) known |= eq(own[q], N);
        for (int q = 0; q < n; q++) fun |= same_word(w, f[q].name, N) && !anywhere(w, header_start(w, f[q].name), f[q].name, "static");
        if (eq(N, "this")) now = named_anew(now, N, owner);
        else if (!known && declared_near(w, &f[g], from, N) < 0 && ((fun && x[e] == '(') || kept_field(w, N)) && !strstr(now, fmt("%s.%s", owner, N))) now = named_anew(now, N, fmt("%s.%s", owner, N));
        p = e - 1;
      }
      if (now != x) cut_words(w, m, m + 1, now);
      continue;
    }
    if (!sign(w, m, 'a') || of_it(w, m)) continue;
    char *N = word_at(w, m);
    bool known = false, fun = false;
    for (int q = 0; q < nown; q++) known |= eq(own[q], N);
    for (int q = at; q < m; q++) known |= same_word(w, q, N) && (sign(w, q - 1, 'a') || shuts_type(w, q - 1)) && !in_words(w, q - 1, (const char *const[]){"return", "in", "is", "not", "and", "or", "else", 0});
    if (known || declared_near(w, &f[g], from, N) >= 0) continue;
    for (int q = 0; q < n; q++) fun |= same_word(w, f[q].name, N) && !anywhere(w, header_start(w, f[q].name), f[q].name, "static");
    if ((fun && sign(w, m + 1, '(') && !same_word(w, m - 1, "new")) || (kept_field(w, N) && !(sign(w, m + 1, '=') && strchr("{,", w->w[m - 1].k)))) cut_words(w, m, m, fmt("%s.", owner));
  }
  return nhabits > 1 ? with_habits(w->s) : 0;
}
static char *kept_lambda(char *text) { /* the first lambda that is kept, or the first name of a function that is: 0: none is left */
  Words w_ = words_of(text), *w = &w_;
  static Thrower f[400];
  int n = functions_of(w, f, 400), home = -1;
  if (!n) { kept_no = true; return 0; }
  for (int q = 0; q < n; q++) if (same_word(w, f[q].name, "Main")) for (int k = f[q].name, d = 0; k >= 0; k--) { if (sign(w, k, '}')) d++; if (sign(w, k, '{') && d-- == 0) { home = k; break; } }
  for (int k = 0; home < 0 && k + 2 < w->n; k++) if (same_word(w, k, "class") && (same_word(w, k - 1, "static") || same_word(w, k + 1, "Program")) && sign(w, k + 2, '{')) home = k + 2; /* the file begins with statements, or it is one of several */
  if (home < 0) { kept_no = true; return 0; }
  for (int i = 1; i + 2 < w->n; i++) {
    bool arrow = pair(w, i, "=>");
    int from = i, to = i + 1, k = -1, g = -1;
    char *own[8], *body = 0;
    int nown = 0;
    if (arrow) {
      from = i - 1;
      if (sign(w, from, ')')) for (int d = 0; from > 0; from--) { if (sign(w, from, ')')) d++; if (sign(w, from, '(') && --d == 0) break; }
      else if (!sign(w, from, 'a')) continue;
      bool head = false;
      for (int q = 0; q < n; q++) head |= f[q].open == i;
      if (head || (sign(w, from, '(') && sign(w, from - 1, 'a') && !same_word(w, from - 1, "return"))) continue;
      k = kept_place(w, f, n, from);
      if (kept_no) return 0;
      if (k < 0) continue;
      if (sign(w, from, '(')) for (int a = from + 1, c = closing(w, from, w->n); a < c;) { int e = next_comma(w, a, c); if (nown == 8) return 0; own[nown++] = word_at(w, e - 1); a = e + 1; }
      else own[nown++] = word_at(w, from);
      if (nown != kept_[k].n) { kept_no = true; return 0; }
      to = sign(w, i + 2, '{') ? closing(w, i + 2, w->n) + 1 : lambda_end(w, i + 2, w->n);
      body = sign(w, i + 2, '{') ? part(w, i + 2, to) : fmt(eq(kept_[k].gives, "void") || same_word(w, i + 2, "throw") ? "{%s;}" : "{return %s;}", part(w, i + 2, to));
    }
    else { /* =Half;  (Half,  ,Math.Abs) */
      if (!sign(w, i, 'a') || of_it(w, i) || (sign(w, i - 1, '=') && pair(w, i - 2, "==")) || !(strchr("=(,{?:", w->w[i - 1].k) || same_word(w, i - 1, "return") || pair(w, i - 2, "=>"))) continue;
      int e = path_end(w, i), q = 0;
      if (!strchr(";,)}:", w->w[e + 1].k)) continue;
      while (q < n && !same_word(w, f[q].name, word_at(w, e))) q++;
      bool math = e >= i + 2 && in_words(w, i, (const char *const[]){"Math", "Console", "int", "long", "double", "string", "char", 0});
      if ((q == n && !math) || (q < n && e == i && around_it(f, n, i) >= 0 && declared_near(w, &f[around_it(f, n, i)], i, word_at(w, i)) >= 0)) continue;
      for (int m = 0; m < nkept && q < n; m++) for (int p = 1; p <= kept_[m].kinds; p++) if (same_word(w, e, fmt("%s%d", kept_[m].name, p))) q = n;
      if (q == n && !math) continue;
      k = kept_place(w, f, n, i);
      if (kept_no) return 0;
      if (k < 0) continue;
      if (q < n && !anywhere(w, header_start(w, f[q].name), f[q].name, "static")) { /* xs.Sort(By), a function of the object: (a0,a1)=>By(a0,a1) */
        if (around_it(f, n, i) < 0 || e != i) { kept_no = true; return 0; }
        Buf l = {0};
        put(&l, "");
        for (int p = 0; p < kept_[k].n; p++) put(&l, fmt("%sa%d", p ? "," : "", p));
        nhabits = 0;
        cut_words(w, i, e + 1, fmt("(%s)=>%s(%s)", l.p, part(w, i, e + 1), l.p));
        return with_habits(w->s);
      }
      to = e + 1;
      Buf b = {0};
      put(&b, fmt(eq(kept_[k].gives, "void") ? "{%s(" : "{return %s(", part(w, i, e + 1)));
      for (; nown < kept_[k].n; nown++) { own[nown] = fmt("a%d", nown); put(&b, fmt("%s%s", nown ? "," : "", own[nown])); }
      put(&b, ");}");
      body = b.p;
    }
    /* what it uses of the function around it */
    Kept *t = &kept_[k];
    Buf takes = {0}, made = {0}, gives = {0};
    put(&takes, ""); put(&gives, "");
    int kind = ++t->kinds;
    put(&made, fmt("new %s{Kind=%d", t->name, kind));
    for (int q = 0; q < t->n; q++) { put(&takes, fmt("%s%s %s", q ? "," : "", t->takes[q], eq(own[q], "_") ? fmt("unused%d", q + 1) : own[q])); put(&gives, fmt("%sa%d", q ? "," : "", q)); }
    g = arrow ? around_it(f, n, i) : -1;
    if (arrow && g < 0) for (int q = 0; q < n; q++) if (pair(w, f[q].open, "=>") && i > f[q].open && i < f[q].end) g = q;
    char *seen[24];
    int nseen = 0;
    if (arrow) for (int m = i + 2; m < to; m++) {
      char *names[16];
      int nn = 0;
      if (same_word(w, m, "this")) { char *now = owner_named(w, f, n, g, from, i + 2, to, own, nown); if (now) { t->kinds--; return now; } kept_no = true; return 0; }
      if (sign(w, m, 'a') && !of_it(w, m)) names[nn++] = word_at(w, m);
      if (sign(w, m, '"') && w->s[w->w[m].from] == '$') { char *x = word_at(w, m); for (int in = 0, p = 2; x[p]; p++) { if (x[p] == '{') in++; if (x[p] == '}') in--; if (in > 0 && name_sign(x[p]) && !isdigit((unsigned char)x[p]) && !name_sign(x[p - 1]) && x[p - 1] != '.') { int q = p; while (name_sign(x[q])) q++; if (nn < 16) names[nn++] = slice(x, p, q); p = q - 1; } } }
      for (int q = 0; q < nn; q++) {
        bool known = false;
        for (int p = 0; p < nown; p++) known |= eq(own[p], names[q]);
        for (int p = 0; p < nseen; p++) known |= eq(seen[p], names[q]);
        if (known) continue;
        int d = g < 0 ? -1 : declared_near(w, &f[g], from, names[q]);
        char *outer = 0; /* cs.SelectMany(c=>acc.Find(a=>a.Owner==c.Id)): the c of the lambda around it */
        for (int p = from - 1; d < 0 && p > 0 && !strchr(";", w->w[p].k); p--) {
          if (!same_word(w, p, names[q]) || !pair(w, p + 1, "=>") || of_it(w, p)) continue;
          int e = sign(w, p + 3, '{') ? closing(w, p + 3, w->n) : lambda_end(w, p + 3, w->n);
          if (e >= to) { outer = sign(w, m, 'a') ? guess(w, m, m + 1) : guess_text(w, m, names[q]); if (!outer || *outer == '(' || strchr(outer, '<')) outer = 0; break; }
        }
        if (d < 0 && !outer) { /* something of the object that the lambda stands in */
          if (g >= 0 && !anywhere(w, header_start(w, f[g].name), f[g].name, "static")) {
            bool fun = false, still = false;
            for (int p = 0; p < n; p++) if (same_word(w, f[p].name, names[q])) { fun = true; still |= anywhere(w, header_start(w, f[p].name), f[p].name, "static"); }
            if ((fun && !still && sign(w, m + 1, '(') && !same_word(w, m - 1, "new")) || (kept_field(w, names[q]) && !(sign(w, m + 1, '=') && strchr("{,", w->w[m - 1].k)))) { char *now = owner_named(w, f, n, g, from, i + 2, to, own, nown); if (now) { t->kinds--; return now; } kept_no = true; return 0; }
          }
          continue;
        }
        int its = outer ? -1 : kept_type(w, f, n, d);
        char *T = outer ? outer : its >= 0 && its < 100 ? kept_[its].name : type_said(w, f, n, d, f[g].o);
        if (!T) T = of_named(w, m, names[q]);
        if (!T || nseen == 24) { kept_no = true; return 0; }
        int loop = from; /* does it change while somebody has the lambda? */
        if (!outer) for (int p = from - 1, deep = 0; p > d; p--) { if (sign(w, p, '}')) deep++; if (sign(w, p, '{') && deep-- == 0) { deep = 0; if (in_words(w, header_word(w, p), (const char *const[]){"for", "foreach", "while", "do", 0})) loop = p; } }
        for (int p = d + 1, over = outer ? 0 : lives_until(w, &f[g], d); p < over; p++) if (same_word(w, p, names[q]) && given_there(w, p) && !sign(w, p - 1, 'a') && (p >= from || p > loop || find_sign(w, p, w->n, ';') >= to)) { char *box = kept_box(w, &f[g], d, T); if (!box) kept_no = true; else t->kinds--; return box; }
        for (int p = d - 1; !outer && p > f[g].o && !strchr(";{}", w->w[p].k); p--) if (same_word(w, p, "for")) { kept_no = true; return 0; }
        seen[nseen++] = names[q];
        char *up = fmt("%c%s", toupper((unsigned char)*names[q]), names[q] + 1);
        int slot = 0;
        for (; slot < t->ncap; slot++) if (eq(t->caps[slot], up)) { if (eq(t->captypes[slot], T)) break; up = fmt("%s_", up); up[strlen(up) - 1] = '2'; slot = -1; }
        if (slot == t->ncap) { if (slot == 24) { kept_no = true; return 0; } t->caps[t->ncap] = up; t->captypes[t->ncap++] = T; }
        put(&takes, fmt("%s%s %s", takes.n ? "," : "", T, names[q]));
        put(&gives, fmt("%sf.%s", gives.n ? "," : "", up));
        put(&made, fmt(",%s=%s", up, names[q]));
      }
    }
    put(&made, "}");
    if (!t->made.n) { put(&t->made, ""); put(&t->calls, ""); }
    put(&t->calls, fmt(eq(t->gives, "void") ? "if(f.Kind==%d){%s%d(%s);return;}" : "if(f.Kind==%d)return %s%d(%s);", kind, t->name, kind, gives.p));
    nhabits = 0;
    cut_words(w, home + 1, home + 1, fmt("static %s %s%d(%s)%s\n", t->gives, t->name, kind, takes.p, body));
    cut_words(w, from - (same_word(w, from - 1, "static")), to, made.p);
    return with_habits(text);
  }
  return 0;
}
static const char *const taking_[] = {"Where", "Select", "Any", "All", "Count", "First", "FirstOrDefault", "Last", "OrderBy", "OrderByDescending", "Sum", "Max", "Min", "Find", "FindAll", "Exists", "RemoveAll", "Sort", "TakeWhile", "SkipWhile", "GroupBy", "ForEach", "FindIndex", "Single", 0};
static char *kept_calls(char *text) { /* f(4)  o.Do(3,4)  ops["+"](1,2)  f.Invoke(4)  xs.Where(f) */
  Words w_ = words_of(text), *w = &w_;
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int i = 0; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{f(4)}" */
      char *x = word_at(w, i);
      Buf b = {0};
      bool any = false;
      put(&b, "");
      for (int p = 0, in = 0; x[p];) {
        if (x[p] == '{') in++;
        if (x[p] == '}') in--;
        if (in > 0 && (isalpha((unsigned char)x[p]) || x[p] == '_') && p && !name_sign(x[p - 1])) {
          int q = p;
          while (name_sign(x[q])) q++;
          char *name = slice(x, p, q);
          int g = around_it(f, n, i), d = g < 0 ? -1 : declared_near(w, &f[g], i, name), k = d < 0 ? -1 : kept_type(w, f, n, d);
          if (k < 0 && d < 0) for (int m = 1; m + 1 < w->n && k < 0; m++) if (same_word(w, m, name) && kept_named(w, m - 1) >= 0 && strchr("=;{", w->w[m + 1].k) && around_it(f, n, m) < 0) k = kept_named(w, m - 1); /* a field */
          if (x[q] == '(' && x[p - 1] == '.') for (int m = 1; m < w->n; m++) if (same_word(w, m, name) && kept_named(w, m - 1) >= 0) { /* {e.Run(4)}: CallK(e.Run,4) */
            int o = p - 1, m2 = kept_named(w, m - 1), h = 0;
            while (o > 0 && (name_sign(x[o - 1]) || x[o - 1] == '.')) o--;
            for (int z = 0; z < n; z++) h |= same_word(w, f[z].name, name);
            if (h || o >= p - 1 || (o && (x[o - 1] == ')' || x[o - 1] == ']' || x[o - 1] == '?')) || strlen(b.p) < (size_t)(p - o) || !eq(b.p + strlen(b.p) - (p - o), slice(x, o, p))) { kept_no = true; return 0; }
            char *front = slice(b.p, 0, (int)strlen(b.p) - (p - o));
            b = (Buf){0};
            put(&b, fmt("%sCall%s(%s%s%s", front, kept_[m2].name, slice(x, o, p), name, x[q + 1] == ')' ? "" : ","));
            any = true;
            p = q + 1;
            goto next_letter;
          }
          if (x[q] == '(' && x[p - 1] != '.' && k >= 0 && k < 100) { put(&b, fmt("Call%s(%s%s", kept_[k].name, name, x[q + 1] == ')' ? "" : ",")); any = true; p = q + 1; continue; }
          put(&b, name);
          p = q;
          continue;
        }
        put(&b, slice(x, p, p + 1));
        p++;
      next_letter:;
      }
      if (any) cut_words(w, i, i + 1, b.p);
      continue;
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '(') && sign(w, i - 1, '(') && in_words(w, i - 2, taking_) && sign(w, i - 3, '.')) { /* bs.Where(And(f,g)) */
      int c = closing(w, i + 1, w->n), k = -1;
      for (int q = 0; q < n && k < 0; q++) if (same_word(w, f[q].name, word_at(w, i))) k = kept_named(w, f[q].type);
      if (k >= 0 && sign(w, c + 1, ')') && kept_[k].n == 1) { char *one = free_name(w, "one"); cut_words(w, i, i, fmt("%s=>Call%s(", one, kept_[k].name)); cut_words(w, c + 1, c + 1, fmt(",%s)", one)); }
    }
    if (sign(w, i, ')') && sign(w, i + 1, '(') && i > 0) { int o = i; for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; } for (int q = 0; q < n; q++) if (sign(w, o - 1, 'a') && same_word(w, f[q].name, word_at(w, o - 1)) && kept_named(w, f[q].type) >= 0) { kept_no = true; return 0; } } /* Above(3)(4) */
    int e = i, k = -1;
    if (sign(w, i, ']') && sign(w, i + 1, '(')) {
      int o = i;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ']')) d++; if (sign(w, o, '[') && --d == 0) break; }
      if (!sign(w, o - 1, 'a')) continue;
      k = kept_name(w, f, n, o - 1);
      if (k < 100) continue;
      k -= 100;
    }
    else if (sign(w, i, 'a') && !same_word(w, i - 1, "new") && kept_named(w, i - 1) < 0) {
      bool head = false, fun = false;
      for (int q = 0; q < n; q++) { head |= f[q].name == i; fun |= same_word(w, f[q].name, word_at(w, i)); }
      bool invoked = sign(w, i + 1, '.') && same_word(w, i + 2, "Invoke") && sign(w, i + 3, '('), maybe_ = sign(w, i + 1, '?') && sign(w, i + 2, '.') && same_word(w, i + 3, "Invoke") && sign(w, i + 4, '(');
      bool alone = !fun && (sign(w, i - 1, '(') || (sign(w, i - 1, '.') && !sign(w, i - 2, ')'))) && sign(w, i + 1, ')');
      if (head || !(sign(w, i + 1, '(') || invoked || maybe_ || alone)) continue;
      if (of_it(w, i) && in_words(w, i, taking_)) { /* xs.Where(..), beside a field Where */
        int v = value_start(w, i - 1);
        if (v > 0 && same_word(w, v - 1, "new")) v--;
        char *T = v < 0 ? 0 : guess(w, v, i - 1);
        if ((T && each_of(no_ask(T))) || sign(w, i - 2, '}')) continue;
      }
      k = kept_name(w, f, n, i);
      if (k < 0 && same_word(w, i, "Value") && of_it(w, i) && sign(w, i - 2, 'a')) for (int q = 1; q < w->n && k < 0; q++) if (same_word(w, q, word_at(w, i - 2)) && same_word(w, q - 1, "var") && same_word(w, q + 1, "in") && sign(w, q + 2, 'a')) { int t = kept_name(w, f, n, q + 2); if (t >= 100) k = t - 100; } /* foreach(var kv in ops)kv.Value(1,2) */
      if (k < 0 || k >= 100) continue;
      if (fun && sign(w, i + 1, '(') && !of_it(w, i)) { kept_no = true; return 0; }
      int s = of_it(w, i) ? path_start(w, i - 1) : i; if (s > 0 && of_it(w, i) && same_word(w, s - 1, "new")) s--; /* new Job().Work(3) */
      if (alone) {
        if (!sign(w, s - 1, '(') || !sign(w, s - 2, 'a') || !sign(w, s - 3, '.') || !in_words(w, s - 2, taking_) || kept_[k].n < 1 || kept_[k].n > 2) continue;
        for (int q = 0; q < n && !fun; q++) fun = same_word(w, f[q].name, word_at(w, s - 2));
        if (fun) continue;
        char *one = free_name(w, "one"), *two = free_name(w, "two");
        cut_words(w, s, s, kept_[k].n == 1 ? fmt("%s=>Call%s(", one, kept_[k].name) : fmt("(%s,%s)=>Call%s(", one, two, kept_[k].name));
        cut_words(w, i + 1, i + 1, kept_[k].n == 1 ? fmt(",%s)", one) : fmt(",%s,%s)", one, two));
        continue;
      }
      if (maybe_) { /* done?.Invoke(4); */
        int c = closing(w, i + 4, w->n);
        if (!strchr("{};)", w->w[s - 1].k) || !sign(w, c + 1, ';') || !eq(kept_[k].gives, "void")) { kept_no = true; return 0; }
        cut_words(w, s, s, fmt("if(%s!=null)Call%s(", part(w, s, i + 1), kept_[k].name));
        cut_words(w, i + 1, i + 5, sign(w, i + 5, ')') ? "" : ",");
        continue;
      }
      e = invoked ? i + 2 : i;
      cut_words(w, s, s, fmt("Call%s(", kept_[k].name));
      cut_words(w, i + 1, e + 2, sign(w, e + 2, ')') ? "" : ",");
      continue;
    }
    else continue;
    int s = sign(w, i, ']') ? path_start(w, i + 1) : i;
    if (s < 0) { kept_no = true; return 0; }
    cut_words(w, s, s, fmt("Call%s(", kept_[k].name));
    cut_words(w, i + 1, i + 2, sign(w, i + 2, ')') ? "" : ",");
  }
  return nhabits ? with_habits(text) : 0;
}
static bool in_a_pair(Words *w) { /* List<(string Name,Func<int,int> F)>: the pairs get their class first */
  for (int k = 2; k + 1 < w->n; k++) {
    if (!sign(w, k, 'a') || of_it(w, k)) continue;
    bool is = in_words(w, k, (const char *const[]){"Func", "Action", "Predicate", "Comparison", 0});
    for (int d = 1; d + 2 < w->n && !is; d++) if (same_word(w, d, "delegate")) { int e = type_end(w, d + 1, w->n); is = e > d + 1 && same_word(w, e, word_at(w, k)) && sign(w, e + 1, '(') && k != e; }
    if (!is) continue;
    int o = opens_at(w, k - 1);
    if (o < 1 || !sign(w, o, '(') || !(sign(w, k - 1, ',') || k - 1 == o)) continue;
    if (!(strchr("<,;{}(", w->w[o - 1].k) || in_words(w, o - 1, (const char *const[]){"new", "static", "public", "private", "readonly", "internal", 0}))) continue;
    int c = closing(w, o, w->n);
    if (next_comma(w, o + 1, c) >= c || pair(w, c + 1, "=>")) continue;
    if (sign(w, c + 1, '>') || sign(w, c + 1, '[') || sign(w, c + 1, 'a') || sign(w, c + 1, ',') || sign(w, c + 1, '?')) return true;
  }
  return false;
}
static char *no_funcs(Words *w) {
  nkept = 0;
  kept_no = false;
  if (in_a_pair(w)) return 0;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "class") && in_words(w, i + 1, (const char *const[]){"Action", "Predicate", "Comparison", 0})) return 0;
  char *text = fmt("%s", w->s), *next;
  while ((next = kept_types(text))) text = next;
  if (!nkept || kept_no) return 0;
  while ((next = kept_lambda(text))) text = next;
  if (kept_no) return 0;
  next = kept_calls(text);
  if (kept_no) return 0;
  if (next) text = next;
  Words z = words_of(text);
  Thrower f[400];
  int n = functions_of(&z, f, 400), home = -1, top = 0;
  for (int q = 0; q < n; q++) if (same_word(&z, f[q].name, "Main")) for (int k = f[q].name, d = 0; k >= 0; k--) { if (sign(&z, k, '}')) d++; if (sign(&z, k, '{') && d-- == 0) { home = k; break; } }
  if (home < 0) return 0;
  for (int m = 0; m < z.n; m++) if (sign(&z, m, '{')) { top = header_start(&z, m); break; }
  Buf classes = {0}, calls = {0};
  put(&classes, ""); put(&calls, "");
  for (int k = 0; k < nkept; k++) {
    Kept *t = &kept_[k];
    put(&classes, fmt("class %s{public int Kind;", t->name));
    for (int c = 0; c < t->ncap; c++) put(&classes, fmt("public %s %s;", t->captypes[c], t->caps[c]));
    put(&classes, "}\n");
    if (!t->kinds) { /* nobody makes one: a cache of two kinds, and only one is asked */
      if (!anywhere(&z, 0, z.n, fmt("Call%s", t->name))) continue;
      put(&calls, fmt("static %s Call%s(%s f", t->gives, t->name, t->name));
      for (int c = 0; c < t->n; c++) put(&calls, fmt(",%s a%d", t->takes[c], c));
      char *none = eq(t->gives, "void") ? 0 : default_of(&z, t->gives);
      put(&calls, eq(t->gives, "void") ? "){}\n" : fmt("){return %s;}\n", none ? none : "null"));
      continue;
    }
    put(&calls, fmt("static %s Call%s(%s f", t->gives, t->name, t->name));
    for (int c = 0; c < t->n; c++) put(&calls, fmt(",%s a%d", t->takes[c], c));
    put(&calls, "){");
    if (eq(t->gives, "void")) put(&calls, t->calls.p);
    else { char *last = strstr(t->calls.p, fmt("if(f.Kind==%d)", t->kinds)); put(&calls, slice(t->calls.p, 0, (int)(last - t->calls.p))); put(&calls, last + strlen(fmt("if(f.Kind==%d)", t->kinds))); }
    put(&calls, "}\n");
  }
  nhabits = 0;
  cut_words(&z, home + 1, home + 1, calls.p);
  cut_words(&z, top, top, classes.p);
  return with_habits(text);
}
