/* throw new InvalidOperationException("no") of C#: the exceptions of its library get a class of the program, class InvalidOperationException:Exception{...},
   and no_throw and as_results do the rest. A throw that nobody catches: Main says it and ends, as there */
static const char *const its_own_[] = {"Exception", "DecoderFallbackException", "ApplicationException", "SystemException", "ArgumentException", "InvalidOperationException", "FormatException", "NotSupportedException", "NotImplementedException", "KeyNotFoundException", "InvalidDataException", "DivideByZeroException", "OverflowException", "ArithmeticException", "InvalidCastException", "TimeoutException", "IOException", "FileNotFoundException", "DirectoryNotFoundException", "UnauthorizedAccessException", "ArgumentNullException", "ArgumentOutOfRangeException", "IndexOutOfRangeException", "EndOfStreamException", "ObjectDisposedException", 0};
static bool own_exception(Words *w, const char *name) { for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, name) && (sign(w, i + 2, ':') || sign(w, i + 2, '('))) return true; return false; }
static const char *caught_; /* the one class of exceptions, where there is only one */
static const char *only_kind_; /* 0: every throw counts */
static char *out_name[400], *out_call[400]; /* of the functions: name and name( */
static bool out_seen[400];
static bool may_be_called(Words *w, Thrower *f, int n, int i, int k) { /* Book(..) of this function, and h.Book(..) of another class: not the same */
  int own = -1;
  if (!of_it(w, i)) for (int q = 0; q < n; q++) if (same_word(w, i, word_at(w, f[q].name)) && f[q].name != i) for (int g = 0; g < n; g++) if (g != q && f[q].name > f[g].open && f[q].name < f[g].end && i > f[g].open && i < f[g].end) own = q;
  if (own >= 0) return own == k;
  char *C = class_around(w, f[k].name), *O = 0;
  if (!C) return true;
  if (!of_it(w, i)) { int same = 0; for (int q = 0; q < n; q++) same += same_word(w, f[q].name, word_at(w, f[k].name)); if (same == 1) return true; } /* a function that a step wrote, called by its bare name */
  if (!of_it(w, i)) O = class_around(w, i);
  else {
    int a = value_start(w, i - 1);
    if (a < 0) return true;
    O = same_word(w, a, "this") && a == i - 2 ? class_around(w, i) : a == i - 2 && same_word(w, a, C) ? C : guess(w, a, i - 1);
    if (O) O = no_ask(O);
  }
  if (!O || eq(O, C) || class_named(w, O) < 0) return true;
  for (int c = 0; c + 2 < w->n; c++) if (in_words(w, c, (const char *const[]){"class", "interface", "record", "struct", 0}) && (same_word(w, c + 1, O) || same_word(w, c + 1, C))) { int o = c + 2; while (o < w->n && !strchr("{;:", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1; if (sign(w, o, ':')) return true; } /* one may stand for the other */
  return false;
}
static bool comes_out(Words *w, Thrower *f, int n, int from, int to, int deep, bool risky) { /* does something throw in there? risky: could something of the library? */
  if (!deep) for (int k = 0; k < n; k++) { out_name[k] = word_at(w, f[k].name); out_call[k] = fmt("%s(", out_name[k]); out_seen[k] = false; }
  for (int i = from; i < to; i++) {
    if (!only_kind_ && same_word(w, i, "try") && sign(w, i + 1, '{') && i != from - 2) { /* what a catch gets there does not come out */
      int c = closing(w, i + 1, w->n), k = c + 1;
      bool all = false;
      while (same_word(w, k, "catch")) { int o = k + 1; bool any = !sign(w, o, '(') || same_word(w, o + 1, "Exception") || (caught_ && same_word(w, o + 1, caught_)); if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) { any = false; o = closing(w, o + 1, w->n) + 1; } all |= any; k = closing(w, o, w->n) + 1; }
      if (all) { i = c; continue; }
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '(')) { /* a function in it: only what calls it gets what it throws */
      int in = -1;
      for (int k = 0; k < n && in < 0; k++) if (f[k].name == i && f[k].end <= to) in = k;
      if (in >= 0) { i = f[in].end - 1; continue; }
    }
    if (!risky && same_word(w, i, "throw") && (!only_kind_ || !same_word(w, i + 1, "new") || same_word(w, i + 2, only_kind_))) return true;
    if (risky && sign(w, i, '.') && same_word(w, i + 1, "Parse") && sign(w, i + 2, '(') && sign(w, i + 3, ')')) continue; /* new Parser(s).Parse() is its own */
    if (risky && sign(w, i, '.') && same_word(w, i + 1, "Parse") && sign(w, i - 1, 'a') && !of_it(w, i - 1) && class_named(w, word_at(w, i - 1)) >= 0) continue; /* and so is Parser.Parse(s) */
    if (risky && ((sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Parse", "ToInt32", "ToInt64", "ToDouble", "Single", "ParseExact", 0}) && sign(w, i + 2, '(')) || in_words(w, i, (const char *const[]){"File", "Directory", "JsonDocument", "StreamReader", "FileStream", 0}))) return true;
    if (!sign(w, i, 'a') && !(sign(w, i, '"') && w->s[w->w[i].from] == '$')) continue;
    bool name = sign(w, i, 'a');
    if (name && !(sign(w, i + 1, '(') || sign(w, i + 1, ')') || sign(w, i + 1, ','))) continue;
    char *text = name ? 0 : word_at(w, i);
    if (name && i > 1 && !sign(w, i + 1, '(') && of_it(w, i) && sign(w, i - 2, 'a')) { bool value = false; for (int k = 0; k + 1 < w->n && !value; k++) value = same_word(w, k, "enum") && same_word(w, k + 1, word_at(w, i - 2)); if (value) continue; } /* Kind.B, and a function B */
    char *P = 0; /* C(string o):base(o): what the maker of its parent throws */
    if (name && in_words(w, i, (const char *const[]){"base", "this", 0}) && sign(w, i + 1, '(') && sign(w, i - 1, ':')) { char *C = class_around(w, i); int c = C ? class_named(w, C) : -1, p = c < 0 ? -1 : same_word(w, i, "this") ? c : base_of(w, c); if (p >= 0) P = word_at(w, p); }
    for (int k = 0; k < n; k++) if (!out_seen[k] && (name ? (P ? eq(P, out_name[k]) && f[k].type == f[k].name : same_word(w, i, out_name[k])) && i != f[k].name && (P || (!library_call(w, i) && may_be_called(w, f, n, i, k))) : strstr(text, out_call[k]) != 0) && !(from >= f[k].open && to <= f[k].end)) { out_seen[k] = true; if (comes_out(w, f, n, f[k].type == f[k].name && sign(w, closing(w, f[k].name + 1, w->n) + 1, ':') ? closing(w, f[k].name + 1, w->n) + 1 : f[k].open, f[k].end, deep + 1, risky)) return true; }
  }
  return false;
}
static bool leaves_with(Words *w, Thrower *f, int n, int a, int b, bool risky) { /* comes_out, and a..b may call the function that it is in: try{return n*F(n-1);}finally{...} */
  if (comes_out(w, f, n, a, b, 0, risky)) return true;
  int g = around_it(f, n, a);
  for (int i = a; i < b && g >= 0; i++) if (sign(w, i, 'a') && sign(w, i + 1, '(') && same_word(w, i, word_at(w, f[g].name))) return comes_out(w, f, n, f[g].open, f[g].end, 0, risky);
  return false;
}
static char *throw_first(Words *w) { /* a throw in a value: a statement in front of it */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "throw")) continue;
    int e = i;
    if ((sign(w, i - 1, ':') || (sign(w, i - 1, '?') && sign(w, i - 2, '?'))) && its_statement(w, i - 1) < 0) { /* static string Name(string s)=>s!=""?s:throw new E("x");: {return ...;} */
      static Thrower f[400];
      int n = functions_of(w, f, 400), g = around_it(f, n, i), z = g < 0 ? 0 : f[g].end - 1;
      bool lambda = g < 0 || !sign(w, f[g].open, '=') || !sign(w, z, ';') || same_word(w, f[g].type, "void");
      if (!lambda) for (int k = f[g].open + 2; k < i; k++) lambda |= pair(w, k, "=>");
      if (lambda) continue;
      nhabits = 0;
      cut_words(w, f[g].open, z + 1, fmt("{return %s;}", part(w, f[g].open + 2, z)));
      return with_habits(w->s);
    }
    if (sign(w, i - 1, '?') && sign(w, i - 2, '?')) { /* T t=s??throw new E("x"); */
      int s = its_statement(w, i), z = find_sign(w, i, w->n, ';'), a = i - 3;
      if (s < 0) continue;
      while (a > s && strchr("a.", w->w[a - 1].k) && !same_word(w, a - 1, "return")) a--;
      if (z >= w->n || bare_place(w, s) || !(sign(w, a - 1, '=') || same_word(w, a - 1, "return")) || path_end(w, a) != i - 3) continue;
      nhabits = 0;
      cut_words(w, s, s, fmt("if(%s==null){%s;}", part(w, a, i - 2), part(w, i, z)));
      cut_words(w, i - 2, z, "");
      return with_habits(w->s);
    }
    if (sign(w, i - 1, ':')) { /* return c?v:throw new E("x"); */
      int s = its_statement(w, i - 1), z = find_sign(w, i, w->n, ';'), q = -1;
      if (s < 0) continue;
      if (z >= w->n || !same_word(w, s, "return")) continue;
      for (int k = s; k < i; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, i); continue; } if (sign(w, k, '?')) { if (q >= 0) { q = -2; break; } q = k; } }
      if (q < 0) continue;
      bool bare = bare_place(w, s);
      nhabits = 0;
      cut_words(w, s, z + 1, fmt(sign(w, q - 1, ')') && path_start(w, q) == s + 1 ? "%sif(!%s){%s;}return %s;%s" : "%sif(!(%s)){%s;}return %s;%s", bare ? "{" : "", part(w, s + 1, q), part(w, i, z), part(w, q + 1, i - 1), bare ? "}" : ""));
      return with_habits(w->s);
    }
    if (!pair(w, i - 2, "=>")) continue; /* _=>throw new E("x") of return x switch{...}; and =>x switch{...}; */
    int o = i;
    for (int d = 0; o > 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
    if (o < 3 || !same_word(w, o - 1, "switch")) continue;
    int c = closing(w, o, w->n), s = header_start(w, o - 1), a = s + 1;
    bool arrow = false;
    if (!sign(w, c + 1, ';')) continue;
    if (!same_word(w, s, "return")) { for (a = s; a < o && !(pair(w, a, "=>") && sign(w, a - 1, ')')); a++) {} if (a >= o) continue; arrow = true; }
    Buf b = {0};
    put(&b, fmt("%sswitch(%s){", arrow ? "{" : "", part(w, a + (arrow ? 2 : 0), o - 1)));
    bool ok = true;
    for (int k = o + 1; k < c && ok;) {
      int z = next_comma(w, k, c), m = k;
      while (m < z && !pair(w, m, "=>")) m++;
      if (m >= z || word_in(w, k, m, "when") || word_in(w, k, m, "or") || word_in(w, k, m, "and") || (sign(w, k, 'a') && sign(w, k + 1, 'a')) || sign(w, k, '<') || sign(w, k, '>') || sign(w, k, '(')) { ok = false; break; }
      put(&b, same_word(w, k, "_") ? "default:" : fmt("case %s:", part(w, k, m)));
      put(&b, same_word(w, m + 2, "throw") ? fmt("%s;", part(w, m + 2, z)) : fmt("return %s;", part(w, m + 2, z)));
      k = z + 1;
    }
    if (!ok) continue;
    put(&b, arrow ? "}}" : "}");
    nhabits = 0;
    cut_words(w, arrow ? a : s, c + 2, b.p);
    (void)e;
    return with_habits(w->s);
  }
  return 0;
}
static bool is_kind_of(Words *w, const char *T, const char *base) { /* DivideByZeroException is an ArithmeticException */
  static const char *const under[][2] = {{"DecoderFallbackException", "ArgumentException"}, {"DivideByZeroException", "ArithmeticException"}, {"OverflowException", "ArithmeticException"}, {"FileNotFoundException", "IOException"}, {"DirectoryNotFoundException", "IOException"}, {"ArgumentNullException", "ArgumentException"}, {"ArgumentOutOfRangeException", "ArgumentException"}, {"EndOfStreamException", "IOException"}, {"ObjectDisposedException", "InvalidOperationException"}, {0, 0}};
  for (int q = 0; q < 12; q++) {
    if (eq(T, base) || eq(base, "Exception") || (eq(base, "SystemException") && !own_exception(w, T))) return true;
    const char *up = 0;
    for (int k = 0; under[k][0]; k++) if (eq(under[k][0], T)) up = under[k][1];
    for (int i = 0; !up && i + 3 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, T) && sign(w, i + 2, ':')) up = word_at(w, i + 3);
    if (!up || eq(up, "Exception")) return false;
    T = up;
  }
  return false;
}
static char *own_parent(Words *w, const char *T) { /* class Deep:Oops, class Oops:Exception: Oops of Deep. 0: it is made of Exception, or it is none */
  char *up = 0, *first = 0;
  for (int q = 0; q < 12; q++) {
    int c = -1;
    for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, T) && sign(w, i + 2, ':')) c = i;
    if (c < 0) { size_t m = strlen(T); return m > 8 && !strcmp(T + m - 9, "Exception") && q > 1 ? first : 0; }
    up = word_at(w, c + 3);
    if (!q) first = up;
    T = up;
  }
  return 0;
}
static int maker_of(Words *w, const char *T, int args, bool *plain, bool *based) { /* where T(string m):base(m){} with so many values is. -1: there is none. plain: the message is what it is given and nothing else happens */
  int c = -1, found = -1;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, T)) c = i;
  if (c < 0) return -1;
  int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : o;
  for (int k = o + 1; k < z; k++) {
    if (!same_word(w, k, T) || !sign(w, k + 1, '(') || same_word(w, k - 1, "new")) continue;
    int p = closing(w, k + 1, w->n), many = 0;
    for (int x = k + 2; x < p; x = comma_between(w, x, p) + 1) many++;
    if (many != args) continue;
    if (found >= 0) return -1;
    found = k;
    *based = sign(w, p + 1, ':') && same_word(w, p + 2, "base") && sign(w, p + 3, '(');
    int e = *based ? closing(w, p + 3, w->n) : p;
    *plain = *based && many == 1 && e == p + 5 && same_word(w, p + 4, word_at(w, p - 1)) && sign(w, e + 1, '{') && sign(w, e + 2, '}');
  }
  return found;
}
/* several exceptions with a catch for each: one class that knows its kind, and one catch that looks at it */
static char *by_kind(Words *w, Thrower *f, int n, char **types, int nt) {
  static const char *const quiet[] = {"IndexOutOfRangeException", "ArgumentOutOfRangeException", "ArgumentNullException", "NullReferenceException", 0};
  char *K = free_name(w, "Kind"), *C = free_name(w, "Failure"), *S = free_name(w, "Failures"); /* names of ours that the program does not have */
  nhabits = 0;
  Buf makers = {0}, more = {0}; /* more: what the program's own ones have besides a message, public int Code; */
  put(&makers, "");
  put(&more, "");
  static char *all_[12]; /* and the ones that they are made of */
  for (int q = 0; q < nt; q++) all_[q] = types[q];
  types = all_;
  for (int i = 0; i + 3 < w->n; i++) {
    char *two[2] = {0};
    if (same_word(w, i, "class") && sign(w, i + 1, 'a') && (two[1] = own_parent(w, word_at(w, i + 1)))) two[0] = word_at(w, i + 1);
    for (int t = 0; t < 2 && two[0]; t++) {
      bool known = false;
      for (int q = 0; q < nt; q++) known |= eq(types[q], two[t]);
      if (known) continue;
      if (nt == 12) return 0;
      types[nt++] = two[t];
    }
  }
  for (int q = 0; q < nt; q++) {
    int c = -1;
    for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, types[q])) c = i;
    if (c < 0) continue;
    int o = c + 2;
    while (o < w->n && !strchr("{;(", w->w[o].k)) o++;
    if (!sign(w, o, '{')) return 0;
    int z = closing(w, o, w->n), k = o + 1;
    while (k < z) { /* constructors that hand on the message and set fields, and the fields */
      if (same_word(w, k, "public")) k++;
      if (!same_word(w, k, types[q]) || !sign(w, k + 1, '(')) {
        int t = k + same_word(w, k, "readonly"), m = type_end(w, t, z), y;
        m += sign(w, m, '?') != 0; /* string? Inner */
        y = m + 1;
        if (m <= t || !sign(w, m, 'a')) return 0;
        if (sign(w, y, '{')) { int g = closing(w, y, z); for (int x = y + 1; x < g; x++) if (!in_words(w, x, (const char *const[]){"get", "set", "init", "private", 0}) && !sign(w, x, ';')) return 0; y = g + 1; }
        else if (!sign(w, y, ';') && !sign(w, y, '=')) return 0;
        char *starts = "";
        if (sign(w, y, '=')) { int g = find_sign(w, y, z, ';'); starts = part(w, y, g); y = g; } /* =new Decimal(0,0) */
        y += sign(w, y, ';');
        char *one = fmt("public %s %s%s;", part(w, t, m), word_at(w, m), starts);
        if (!strstr(more.p, one)) { if (strstr(more.p, fmt(" %s;", word_at(w, m))) || strstr(more.p, fmt(" %s=", word_at(w, m)))) return 0; put(&more, one); }
        k = y;
        continue;
      }
      int p = closing(w, k + 1, w->n), b = p + 3; /* X(int code){Code=code;} without :base(...) too */
      bool based = sign(w, p + 1, ':');
      if (based && (!same_word(w, p + 2, "base") || !sign(w, b, '('))) return 0;
      int e = based ? closing(w, b, w->n) : p;
      if (!sign(w, e + 1, '{')) return 0;
      char *P = own_parent(w, types[q]), *by = 0; /* class Deep:Oops{Deep(int n):base("deep "+n,7){}}: it is made by NewOops, and then it is a Deep */
      if (P) {
        int args = 0;
        bool plain = false, hands = false;
        for (int x = b + 1; based && x < e; x = next_comma(w, x, e) + 1) args++;
        int at = maker_of(w, P, args, &plain, &hands);
        if (at < 0 ? args > 0 : !plain) { if (at < 0 || !hands) return 0; by = P; }
      }
      if (!by && based && next_comma(w, b + 1, e) < e) return 0;
      int stop = closing(w, e + 1, z);
      Buf sets = {0};
      put(&sets, "");
      for (int x = e + 2; x < stop; x = find_sign(w, x, stop, ';') + 1) { int m = x + 2 * (same_word(w, x, "this") && sign(w, x + 1, '.')); if (!sign(w, m, 'a') || !sign(w, m + 1, '=')) return 0; put(&sets, fmt("made_.%s;", part(w, m, find_sign(w, x, stop, ';')))); }
      char *says = !based || e == b + 1 ? fmt("\"Exception of type '%s' was thrown.\"", types[q]) : part(w, b + 1, e);
      if (by) put(&makers, fmt("public static %s New%s(%s){var made_=%s.New%s(%s);made_.%s=\"%s\";%sreturn made_;}", C, types[q], part(w, k + 2, p), S, by, based ? part(w, b + 1, e) : "", K, types[q], sets.p));
      else put(&makers, *sets.p ? fmt("public static %s New%s(%s){var made_=new %s(\"%s\",%s);%sreturn made_;}", C, types[q], part(w, k + 2, p), C, types[q], says, sets.p) : fmt("public static %s New%s(%s){return new %s(\"%s\",%s);}", C, types[q], part(w, k + 2, p), C, types[q], says));
      k = stop + 1;
    }
    int from = c;
    while (from > 0 && in_words(w, from - 1, (const char *const[]){"public", "internal", "private", "sealed", "static", 0})) from--;
    cut_words(w, from, z + 1, "");
  }
  for (int i = 0; i + 1 < w->n; i++) {
    if (same_word(w, i, "throw") && sign(w, i + 1, 'a') && sign(w, i + 2, ';')) continue; /* throw e; */
    if (same_word(w, i, "throw")) {
      if (sign(w, i + 1, 'a') && sign(w, i + 2, '(') && sign(w, closing(w, i + 2, w->n) + 1, ';')) { /* throw Unexpected(t); its CalcError is a Failure below */
        bool its = false;
        for (int m = 0; m < n; m++) if (same_word(w, f[m].name, word_at(w, i + 1)) && f[m].type + 1 == f[m].name) { its = false; for (int q = 0; q < nt; q++) its |= same_word(w, f[m].type, types[q]) && own_exception(w, types[q]); if (!its) break; }
        if (its) continue;
      }
      if (!same_word(w, i + 1, "new") || !sign(w, i + 3, '(')) return 0;
      int q = 0, c = closing(w, i + 3, w->n);
      while (q < nt && !same_word(w, i + 2, types[q])) q++;
      if (q == nt) return 0;
      if (own_exception(w, types[q])) cut_words(w, i + 1, i + 3, fmt("%s.New%s", S, types[q]));
      else { cut_words(w, i + 2, i + 3, C); cut_words(w, i + 4, i + 4, c == i + 4 ? fmt("\"%s\",\"%s\"", types[q], eq(types[q], "Exception") ? "Exception of type 'System.Exception' was thrown." : "The method or operation is not implemented.") : fmt("\"%s\",", types[q])); }
    }
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), k = z + 1, first = k;
    if (!same_word(w, k, "catch")) return 0;
    bool left[12], open_ = true, risky = leaves_with(w, f, n, i + 2, z, true);
    int nleft = 0;
    for (int q = 0; q < nt; q++) { only_kind_ = types[q]; nleft += left[q] = leaves_with(w, f, n, i + 2, z, false); only_kind_ = 0; }
    if (!nleft) { while (same_word(w, k, "catch")) { int o = k + 1; if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) return 0; k = closing(w, o, w->n) + 1; } continue; } /* nothing of the program: other steps know it */
    char *e_ = free_name(w, "e");
    Buf b = {0};
    put(&b, fmt("catch(%s %s){", C, e_));
    int some = 0;
    while (same_word(w, k, "catch")) {
      int o = k + 1, vz = 0;
      char *T = "Exception", *name = 0, *only = 0;
      if (sign(w, o, '(')) { vz = closing(w, o, w->n); T = word_at(w, o + 1); if (vz == o + 3) name = word_at(w, o + 2); else if (vz != o + 2) return 0; o = vz + 1; }
      int wo = 0, wz = 0;
      char *guard = 0; /* when(e.Code!=7): the kind stays for the ones behind it */
      if (same_word(w, o, "when")) {
        wo = o + 1; wz = closing(w, wo, w->n); o = wz + 1; only = "";
        for (int x = wo + 1; x < wz && only; x += 3) { if (!name || !same_word(w, x, name) || !same_word(w, x + 1, "is") || !sign(w, x + 2, 'a')) only = 0; else if (x + 3 < wz) { if (!pair(w, x + 3, "||")) only = 0; x += 2; } }
        if (!only) {
          for (int x = wo + 1; x < wz; x++) if (in_words(w, x, (const char *const[]){"InnerException", "is", "out", "await", 0}) || pair(w, x, "=>") || (sign(w, x, '(') && sign(w, x - 1, 'a') && anywhere(w, 0, w->n, "finally"))) return 0;
          guard = part(w, wo + 1, wz);
        }
      }
      int c = closing(w, o, w->n);
      if (c >= w->n) return 0;
      bool known = eq(T, "Exception") || in_words(w, k + 2, its_own_) || in_words(w, k + 2, quiet) || own_exception(w, T);
      if (!known && risky) return 0;
      if (risky && in_words(w, k + 2, (const char *const[]){"FormatException", "OverflowException", 0})) return 0;
      if (risky && eq(T, "Exception")) return 0;
      Buf cond = {0};
      put(&cond, "");
      int hits = 0, before = nleft;
      for (int q = 0; q < nt; q++) {
        bool it = left[q] && is_kind_of(w, types[q], T);
        if (it && only) { it = false; for (int x = wo + 1; x < wz; x += 5) it |= is_kind_of(w, types[q], word_at(w, x + 2)); }
        if (!it) continue;
        if (!guard) { left[q] = false; nleft--; }
        put(&cond, fmt("%s%s.%s==\"%s\"", hits++ ? "||" : "", e_, K, types[q]));
      }
      if (hits && open_) {
        for (int x = o; x < c; x++) if ((same_word(w, x, "throw") && !(name && same_word(w, x + 1, name) && sign(w, x + 2, ';')) && !same_word(w, x + 1, "new")) || same_word(w, x, "try") || (name && same_word(w, x, name) && same_word(w, x + 2, "InnerException"))) return 0;
        char *body = part(w, o + 1, c);
        if (word_in(w, o + 1, c, "throw")) { /* catch(A e){throw new B("..."+e.Message);} */
          Words in = words_of(body);
          Buf now_ = {0};
          int upto = 0;
          put(&now_, "");
          for (int x = 0; x + 3 < in.n; x++) if (same_word(&in, x, "throw") && same_word(&in, x + 1, "new")) {
            int q = 0;
            while (q < nt && !same_word(&in, x + 2, types[q])) q++;
            if (q == nt || !sign(&in, x + 3, '(') || !own_exception(w, types[q])) return 0;
            put(&now_, fmt("%s throw %s.New%s", part(&in, upto, x), S, types[q]));
            upto = x + 3;
          }
          put(&now_, part(&in, upto, in.n));
          body = now_.p;
        }
        if (name) body = named_anew(body, name, e_);
        if (guard) cond.p = fmt("(%s)&&(%s)", cond.p, name ? named_anew(guard, name, e_) : guard);
        if (hits == before && !guard) { put(&b, some ? fmt("else{%s}", body) : body); open_ = false; }
        else put(&b, fmt("%sif(%s){%s}", some ? "else " : "", cond.p, body));
        some++;
      }
      k = c + 1;
    }
    if (nleft && some) { put(&b, fmt("else{throw %s;}", e_)); open_ = false; nleft = 0; } /* goes on */
    if (nleft || open_) return 0;
    put(&b, "}");
    cut_words(w, first, k, b.p);
  }
  for (int q = 0; q < nt; q++) if (own_exception(w, types[q])) for (int k = 1; k + 1 < w->n; k++) { /* E Bad(int n)=>new E("no");  E last=null; */
    if (!same_word(w, k, types[q]) || same_word(w, k - 1, "throw") || (sign(w, k - 1, '(') && same_word(w, k - 2, "catch"))) continue;
    int o = k;
    bool in = false;
    for (int m = 0; m + 1 < w->n && !in; m++) if (same_word(w, m, "class") && sign(w, m + 1, 'a')) { o = m + 2; while (o < w->n && !strchr("{;", w->w[o].k)) o++; if (own_exception(w, word_at(w, m + 1)) && k > m && (k < o || k < closing(w, o, w->n))) in = true; }
    for (int m = 0; m < w->n && !in; m++) if (same_word(w, m, "catch") && m < k) { int b = m + 1; if (sign(w, b, '(')) b = closing(w, b, w->n) + 1; if (sign(w, b, '{') && k < closing(w, b, w->n)) in = true; } /* that is written anew above */
    if (in || same_word(w, k - 2, "throw")) continue;
    if (same_word(w, k - 1, "new") && sign(w, k + 1, '(')) cut_words(w, k - 1, k + 1, fmt("%s.New%s", S, types[q]));
    else if (sign(w, k + 1, 'a') || strchr("?>[", w->w[k + 1].k)) cut_words(w, k, k + 1, C);
  }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, fmt("class %s:Exception{public string %s;%spublic %s(string kind,string message):base(message){%s=kind;}}static class %s{%s}\n", C, K, more.p, C, K, S, makers.p));
  char *now = with_habits(w->s);
  if (!*makers.p) { char *it = fmt("static class %s{}", S), *at = strstr(now, it); if (at) memset(at, ' ', strlen(it)); }
  return now;
}
static char *kind_field(Words *w, const char *X) { /* what by_kind has made: class Failure:Exception{public string Kind;...public Failure(string kind, */
  for (int i = 0; i + 8 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, X) && sign(w, i + 4, '{') && same_word(w, i + 5, "public") && same_word(w, i + 6, "string") && sign(w, i + 8, ';') && strstr(w->s, fmt("public %s(string kind,string message)", X))) return word_at(w, i + 7);
  return 0;
}
static char *main_throws(Words *w) { /* a throw that comes out of Main ends the program: a catch around all of it says so */
  static Thrower f[400];
  int n = functions_of(w, f, 400), m = -1;
  char *X = 0;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "class") && sign(w, i + 2, ':') && same_word(w, i + 3, "Exception")) { if (X) return 0; X = word_at(w, i + 1); }
  for (int k = 0; k < n; k++) if (same_word(w, f[k].name, "Main")) m = k;
  if (!X || m < 0 || !sign(w, f[m].open, '{')) return 0;
  bool caught = false;
  for (int i = 0; i + 2 < w->n; i++) caught |= same_word(w, i, "catch") && same_word(w, i + 2, X);
  if (!caught) return 0;
  caught_ = X;
  bool out = comes_out(w, f, n, f[m].open + 1, f[m].end - 1, 0, false);
  caught_ = 0;
  bool void_ = same_word(w, f[m].type, "void");
  if (!out) return 0;
  char *e = free_name(w, "e");
  nhabits = 0;
  cut_words(w, f[m].open + 1, f[m].open + 1, "try{");
  cut_words(w, f[m].end - 1, f[m].end - 1, fmt("}catch(%s %s){Console.Error.WriteLine(\"Unhandled exception. \"+%s+\": \"+%s.Message);%s}", X, e, kind_field(w, X) ? fmt("%s.%s", e, kind_field(w, X)) : fmt("\"%s\"", X), e, void_ ? "Environment.Exit(134);" : "return 134;"));
  return with_habits(w->s);
}
static char *parse_throws(Words *w) { /* int.Parse in a try, or in a function that is called in one: Numbers.ParseInt says it with throw */
  static Thrower f[400];
  static bool in[400];
  int n = functions_of(w, f, 400), sites = 0;
  if (!n || anywhere(w, 0, w->n, "Numbers") || own_exception(w, "FormatException")) return 0;
  memset(in, 0, sizeof in);
  bool *tried = calloc((size_t)w->n + 1, 1);
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{')) {
    int z = closing(w, i + 1, w->n), k = z + 1;
    bool gets = false;
    while (same_word(w, k, "catch")) { int o = k + 1; gets |= !sign(w, o, '(') || in_words(w, o + 1, (const char *const[]){"Exception", "SystemException", "FormatException", 0}); if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1; k = closing(w, o, w->n) + 1; }
    if (gets) for (int x = i; x < z; x++) tried[x] = true;
  }
  for (bool more = true; more;) {
    more = false;
    for (int i = 0; i < w->n; i++) if (tried[i] && sign(w, i, 'a')) for (int k = 0; k < n; k++) if (!in[k] && f[k].name != i && same_word(w, i, word_at(w, f[k].name))) { in[k] = more = true; for (int x = f[k].open; x < f[k].end; x++) tried[x] = true; }
  }
  nhabits = 0;
  bool whole = false, real = false;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!tried[i] || !sign(w, i, 'a') || !sign(w, i + 1, '.') || !sign(w, i + 3, '(')) continue;
    bool int_ = in_words(w, i, (const char *const[]){"int", "long", "Int32", "Int64", 0}), dbl = in_words(w, i, (const char *const[]){"double", "Double", 0});
    if (!(int_ || dbl) || !same_word(w, i + 2, "Parse")) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c);
    if (m < c) { if (!same_word(w, m + 1, "CultureInfo") || m + 4 != c) { free(tried); return 0; } cut_words(w, m, c, ""); }
    cut_words(w, i, i + 3, int_ ? "Numbers.ParseInt" : "Numbers.ParseReal");
    whole |= int_;
    real |= dbl;
    sites++;
  }
  free(tried);
  if (!sites) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
#define PARSE_(T, N) fmt("public static %s %s(string text){%s number=0;if(!%s.TryParse(text,out number))throw new FormatException($\"The input string '{text}' was not in a correct format.\");return number;}", T, N, T, T)
  cut_words(w, top, top, fmt("static class Numbers{%s%s}\n", whole ? PARSE_("int", "ParseInt") : "", real ? PARSE_("double", "ParseReal") : ""));
  return with_habits(w->s);
}
static char *idle_catches(Words *w) { /* a catch(IOException) where nothing reads a file: it goes */
  static const char *const kinds[] = {"IOException", "UnauthorizedAccessException", "FileNotFoundException", "DirectoryNotFoundException", "FormatException", "OverflowException", 0};
  Thrower f[400];
  int n = -1;
  if (anywhere(w, 0, w->n, "checked")) return 0;
  for (int i = 0; i + 1 < w->n; i++) {
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), k = z + 1, all = 0;
    for (int q = k; same_word(w, q, "catch"); all++) { int o = q + 1; if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1; q = closing(w, o, w->n) + 1; }
    if (all < 2) continue;
    while (same_word(w, k, "catch")) {
      int o = k + 1;
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1;
      int c = closing(w, o, w->n);
      if (sign(w, k + 1, '(') && in_words(w, k + 2, kinds) && !own_exception(w, word_at(w, k + 2))) {
        if (n < 0) n = functions_of(w, f, 400);
        bool can = comes_out(w, f, n, i + 2, z, 0, true);
        for (int t = 0; t + 2 < w->n && !can; t++) if (same_word(w, t, "throw") && same_word(w, t + 1, "new") && is_kind_of(w, word_at(w, t + 2), word_at(w, k + 2))) { only_kind_ = word_at(w, t + 2); can = comes_out(w, f, n, i + 2, z, 0, false); only_kind_ = 0; }
        if (!can) { nhabits = 0; cut_words(w, k, c + 1, ""); return with_habits(w->s); }
      }
      k = c + 1;
    }
  }
  return 0;
}
static char *never_caught(Words *w) { /* throw new FormatException("..."); in a program whose catches are all for others: it says so and ends */
  int catches = 0;
  if (anywhere(w, 0, w->n, "finally")) return 0;
  for (int i = 0; i < w->n; i++) if (same_word(w, i, "catch")) { catches++; if (!sign(w, i + 1, '(') || same_word(w, i + 2, "Exception")) return 0; }
  static const char *const more[] = {"ArgumentOutOfRangeException", "ArgumentNullException", "IndexOutOfRangeException", "IOException", 0};
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "throw") || !same_word(w, i + 1, "new") || !sign(w, i + 3, '(') || !(strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else") || (sign(w, i - 1, ':') && ends_label(w, i - 1)))) continue;
    char *T = word_at(w, i + 2);
    int c = closing(w, i + 3, w->n);
    bool some = false;
    if (c >= w->n || !sign(w, c + 1, ';') || next_comma(w, i + 4, c) < c || own_exception(w, T) || !(in_words(w, i + 2, more) || (catches && in_words(w, i + 2, its_own_)))) continue;
    for (int k = 0; k + 2 < w->n && !some; k++) if (same_word(w, k, "catch")) some = is_kind_of(w, T, word_at(w, k + 2));
    if (some) continue;
    cut_words(w, i, c + 2, fmt("{Console.Error.WriteLine($\"Unhandled exception. System.%s: \"+%s);Environment.Exit(134);}", T, c == i + 4 ? fmt("\"Exception of type 'System.%s' was thrown.\"", T) : c == i + 5 ? part(w, i + 4, c) : fmt("(%s)", bare_(w, i + 4, c))));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool throws_later(Words *w) { /* r.Map("f",_=>{throw new X("no");}): who calls it is not known until the lambda is a function */
  static Thrower f[400];
  int n = -1;
  if (!strstr(w->s, "Func<") && !strstr(w->s, "Action") && !strstr(w->s, "delegate ") && !strstr(w->s, "Predicate<")) return false;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!pair(w, i, "=>")) continue;
    int z = sign(w, i + 2, '{') ? closing(w, i + 2, w->n) : i + 2, b = i - 1;
    if (z == i + 2) while (z < w->n && !strchr(",;)]}", w->w[z].k)) z = strchr("([{", w->w[z].k) ? closing(w, z, w->n) + 1 : z + 1;
    if (sign(w, b, ')')) b = opens_at(w, b - 1);
    if (z >= w->n || b < 2 || !(word_in(w, i + 2, z, "throw") || find_sign(w, i + 2, z, '[') < z || find_sign(w, i + 2, z, '(') < z) || !strchr("(,", w->w[b - 1].k)) continue;
    int o = opens_at(w, b - 1);
    if (!sign(w, o, '(') || !sign(w, o - 1, 'a')) continue;
    if (n < 0) n = functions_of(w, f, 400);
    for (int k = 0; k < n; k++) if (same_word(w, f[k].name, word_at(w, o - 1))) return true;
  }
  return false;
}
static char *own_throws(Words *w) {
  if (throws_later(w)) return 0;
  char *fewer = idle_catches(w);
  if (!fewer) fewer = never_caught(w);
  if (fewer) return fewer;
  char *types[12];
  int nt = 0, own = 0;
  for (int i = 0; i + 2 < w->n; i++) { /* throw new T("..."), and return new T("...") of a function that makes one */
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    char *T = word_at(w, i + 1);
    bool mine = own_exception(w, T), theirs = in_words(w, i + 1, its_own_) && !mine, known = false;
    size_t m = strlen(T);
    if (!theirs && !(mine && same_word(w, i - 1, "throw"))) { if (same_word(w, i - 1, "throw") && m > 9 && !strcmp(T + m - 9, "Exception")) return 0; continue; }
    int c = closing(w, i + 2, w->n);
    if (theirs && (c == i + 3 ? !eq(T, "NotImplementedException") && !eq(T, "Exception") : next_comma(w, i + 3, c) < c)) return 0; /* with an inner one, or the name of what was given */
    for (int k = 0; k < nt; k++) known |= eq(types[k], T);
    if (known) continue;
    if (nt == 12) return 0;
    types[nt++] = T;
    own += theirs;
  }
  if (!nt) return 0;
  static Thrower f[400];
  int n = functions_of(w, f, 400), ncatch = 0, all[32], sure = 0;
  bool kinds = false;
  if (!n) return 0;
  for (int i = 0; i + 1 < w->n; i++) { /* who catches one */
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), k = z + 1, several = 0;
    bool out = leaves_with(w, f, n, i + 2, z, false);
    for (; same_word(w, k, "catch"); several++) {
      int o = k + 1;
      bool any = !sign(w, o, '(') || same_word(w, o + 1, "Exception") || same_word(w, o + 1, "SystemException"), it = false;
      for (int q = 0; q < nt; q++) it |= sign(w, o, '(') && same_word(w, o + 1, types[q]);
      if (it) sure++;
      else if (!any && sign(w, o, '(')) for (int q = 0; q < nt; q++) if (is_kind_of(w, types[q], word_at(w, o + 1))) { if (nt == 1) any = true; else if (out) kinds = true; } /* catch(ArgumentException) of an ArgumentOutOfRangeException */
      if (out && any && !it) { if (several) kinds = true; if (ncatch == 32 || leaves_with(w, f, n, i + 2, z, true)) return 0; all[ncatch++] = k; }
      if (sign(w, o, '(')) { o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) { kinds = true; o = closing(w, o + 1, w->n) + 1; } }
      k = closing(w, o, w->n) + 1;
      kinds |= several && out;
    }
  }
  if (nt > 1) for (int i = 0; i + 4 < w->n; i++) kinds |= of_it(w, i) && same_word(w, i, "GetType") && same_word(w, i + 4, "Name"); /* e.GetType().Name */
  for (int q = 0; q < nt; q++) kinds |= own_parent(w, types[q]) != 0;
  if (kinds || (nt > 1 && (sure || own < nt))) return by_kind(w, f, n, types, nt);
  if (!own && !ncatch) return 0;
  char *name = nt == 1 ? types[0] : "Exception";
  if (eq(name, "Exception")) { name = 0; for (int q = 0; !name; q++) { char *it = (char *[]){"Failure", "Trouble", "Failure2", "Failure3"}[q & 3]; if (!anywhere(w, 0, w->n, it)) name = it; else if (q == 3) return 0; } }
  nhabits = 0;
  if (own) for (int i = 0; i + 2 < w->n; i++) {
    bool it = false;
    for (int q = 0; q < nt; q++) it |= same_word(w, i, types[q]);
    if (!it) continue;
    bool new_ = same_word(w, i - 1, "new") && sign(w, i + 1, '('), of = sign(w, i + 1, 'a') && sign(w, i + 2, '('), caught = sign(w, i - 1, '(') && same_word(w, i - 2, "catch");
    if (!new_ && !of && !caught) { if (sign(w, i, 'a')) return 0; continue; }
    if (caught) { bool its = false; for (int q = 0; q < ncatch; q++) its |= all[q] == i - 2; if (!its && same_word(w, i, "Exception")) continue; }
    if (!same_word(w, i, name)) cut_words(w, i, i + 1, name);
    if (new_ && sign(w, i + 2, ')')) cut_words(w, i + 2, i + 2, same_word(w, i, "Exception") ? "\"Exception of type 'System.Exception' was thrown.\"" : "\"The method or operation is not implemented.\"");
  }
  for (int q = 0; q < ncatch; q++) {
    int k = all[q];
    if (!sign(w, k + 1, '(')) cut_words(w, k, k + 1, fmt("catch(%s)", name));
    else if (!own || !same_word(w, k + 2, "Exception") || nt > 1 || !eq(types[0], "Exception")) cut_words(w, k + 2, k + 3, name);
  }
  if (!sure && !ncatch) { /* nobody */
    int m = -1;
    for (int k = 0; k < n; k++) if (same_word(w, f[k].name, "Main")) m = k;
    if (m < 0 || !sign(w, f[m].open, '{') || comes_out(w, f, n, 0, 0, 0, false)) return 0;
    bool void_ = same_word(w, f[m].type, "void");
    char *e = free_name(w, "e");
    cut_words(w, f[m].open + 1, f[m].open + 1, "try{");
    cut_words(w, f[m].end - 1, f[m].end - 1, fmt("}catch(%s %s){Console.Error.WriteLine(\"Unhandled exception. System.%s: \"+%s.Message);%s}", name, e, nt == 1 ? types[0] : "Exception", e, void_ ? "Environment.Exit(134);" : "return 134;"));
  }
  if (own) {
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    cut_words(w, top, top, fmt("class %s:Exception{public %s(string message):base(message){}}\n", name, name));
  }
  return nhabits ? with_habits(w->s) : 0;
}
