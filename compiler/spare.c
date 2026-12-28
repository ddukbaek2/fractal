/* What C# leaves out, or names in a way that Fractal keeps for itself: new FormatException() with the words that .NET says then, a culture with a name of its own, a property that is called Else. */
static char *silent_ones(Words *w) { /* throw new FormatException(); */
  static const char *const says[][2] = {
    {"FormatException", "One of the identified items was in an invalid format."}, {"InvalidOperationException", "Operation is not valid due to the current state of the object."},
    {"ArgumentException", "Value does not fall within the expected range."}, {"ArgumentNullException", "Value cannot be null."}, {"ArgumentOutOfRangeException", "Specified argument was out of the range of valid values."},
    {"KeyNotFoundException", "The given key was not present in the dictionary."}, {"IOException", "I/O error occurred."}, {"InvalidDataException", "Found invalid data while decoding."},
    {"NotSupportedException", "Specified method is not supported."}, {"DivideByZeroException", "Attempted to divide by zero."}, {"IndexOutOfRangeException", "Index was outside the bounds of the array."},
    {"OverflowException", "Arithmetic operation resulted in an overflow."}, {"UnauthorizedAccessException", "Attempted to perform an unauthorized operation."}, {"FileNotFoundException", "Unable to find the specified file."}, {0, 0}};
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 2, '(') || !sign(w, i + 3, ')') || class_named(w, word_at(w, i + 1)) >= 0) continue;
    for (int k = 0; says[k][0]; k++) if (same_word(w, i + 1, says[k][0])) { cut_words(w, i + 3, i + 3, fmt("\"%s\"", says[k][1])); break; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *named_culture(Words *w) { /* static readonly CultureInfo Inv=CultureInfo.InvariantCulture; and x.ToString(Inv) */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"CultureInfo", "IFormatProvider", "var", 0}) || !sign(w, i + 1, 'a')) continue;
    int v = pair(w, i + 2, "=>") ? i + 4 : i + 3;
    if (!sign(w, i + 2, '=') || !same_word(w, v, "CultureInfo") || !sign(w, v + 1, '.') || !same_word(w, v + 2, "InvariantCulture") || !sign(w, v + 3, ';')) continue;
    char *X = word_at(w, i + 1), *K = class_around(w, i), *t;
    int from = header_start(w, i), others = 0;
    for (int k = 1; k < w->n; k++) others += same_word(w, k, X) && k != i + 1 && sign(w, k + 1, '=') && !pair(w, k + 1, "==");
    if (others) continue;
    nhabits = 0;
    cut_words(w, from, v + 4, "");
    for (int k = 0; k < w->n; k++) {
      if (k == from) { k = v + 3; continue; }
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && (t = path_anew(word_at(w, k), X, "CultureInfo.InvariantCulture"))) cut_words(w, k, k + 1, t);
      if (!same_word(w, k, X)) continue;
      if (!of_it(w, k)) cut_words(w, k, k + 1, "CultureInfo.InvariantCulture");
      else if (same_word(w, k - 2, K) && !of_it(w, k - 2)) cut_words(w, k - 2, k + 1, "CultureInfo.InvariantCulture");
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *all_anew(Words *w, const char *X, const char *new_) { /* X, s.X and $"{s.X}" */
  nhabits = 0;
  for (int k = 0; k < w->n; k++) {
    if (same_word(w, k, X)) { cut_words(w, k, k + 1, new_); continue; }
    if (!sign(w, k, '"') || w->s[w->w[k].from] != '$') continue;
    char *t = word_at(w, k);
    Buf b = {0};
    int deep = 0;
    bool any = false;
    put(&b, "");
    for (int i = 0; t[i]; i++) {
      if (t[i] == '{') { if (!deep && t[i + 1] == '{') { put(&b, "{{"); i++; continue; } deep++; }
      if (t[i] == '}' && deep) deep--;
      if (deep && i && !name_sign(t[i - 1]) && !strncmp(t + i, X, strlen(X)) && !name_sign(t[i + strlen(X)])) { put(&b, new_); i += (int)strlen(X) - 1; any = true; }
      else put_n(&b, t + i, 1);
    }
    if (any) cut_words(w, k, k + 1, b.p);
  }
  return with_habits(w->s);
}
static char *kept_words(Words *w) { /* record IfStmt(Expr Test,Stmt[] Else): else is a word of Fractal. ElseOf */
  static const char *const kept[] = {"If", "Else", "Match", "For", "In", "While", "Break", "Continue", "Return", "Try", "This", "Spawn", "True", "False", "Null", "Struct", "Enum", "Void", "Public", 0};
  for (int i = 2; i + 1 < w->n; i++) {
    if (!in_words(w, i, kept) || of_it(w, i) || !(sign(w, i - 1, 'a') || strchr(">]?", w->w[i - 1].k)) || !strchr(";,)={(", w->w[i + 1].k)) continue;
    if (in_words(w, i - 1, (const char *const[]){"return", "new", "case", "is", "or", "and", "not", "in", "class", "struct", "record", "enum", "interface", 0}) || (!sign(w, i - 1, 'a') && !shuts_type(w, i - 1) && !sign(w, i - 1, '?'))) continue;
    char *X = word_at(w, i);
    if (eq(X, "Match") && (strstr(w->s, "Regex") || sign(w, i - 1, '.'))) continue;
    bool other = false; /* a member of an enum is shown with its name */
    for (int k = 0; k + 2 < w->n && !other; k++) if (same_word(w, k, "enum") && sign(w, k + 1, 'a')) { int o = find_sign(w, k, w->n, '{'), e = closing(w, o, w->n); for (int q = o; q < e; q++) other |= same_word(w, q, X); }
    for (int k = 0; k + 1 < w->n && !other; k++) other = in_words(w, k, (const char *const[]){"class", "struct", "record", "enum", "interface", 0}) && same_word(w, k + 1, X);
    if (other) continue;
    return all_anew(w, X, free_name(w, fmt("%sOf", X)));
  }
  return 0;
}
static char *throw_apart(Words *w) { /* x=>x<0?throw new E("no"):f(x)   return Find(n)??throw new E("no");   int F(int n)=>n<0?throw new E("no"):n; */
  for (int i = 3; i + 2 < w->n; i++) {
    if (!same_word(w, i, "throw") || !strchr("?:", w->w[i - 1].k)) continue;
    bool or_ = sign(w, i - 1, '?') && sign(w, i - 2, '?'), last = sign(w, i - 1, ':');
    int a = i - 1 - or_, e = i, q = -1, m = -1;
    for (; a > 0; a--) {
      if (strchr(")]}", w->w[a - 1].k)) { int d = 0; for (a--; a > 0; a--) { if (strchr(")]}", w->w[a].k)) d++; if (strchr("([{", w->w[a].k) && --d == 0) break; } a++; continue; }
      if (strchr("([{;,", w->w[a - 1].k) || same_word(w, a - 1, "return") || pair(w, a - 2, "=>") || (sign(w, a - 1, '=') && !strchr("=!<>", w->w[a - 2].k) && !sign(w, a, '='))) break;
    }
    for (; e < w->n && !strchr(")]},;", w->w[e].k); e++) if (strchr("([{", w->w[e].k)) e = closing(w, e, w->n);
    if (a <= 0 || e >= w->n) continue;
    if (!or_) {
      int marks = 0;
      for (int k = a; k < e; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, e); continue; } if (sign(w, k, '?') && !strchr("?.[", w->w[k + 1].k) && !sign(w, k - 1, '?')) { marks++; q = k; } if (sign(w, k, ':')) m = k; }
      if (marks != 1 || m < q || q <= a) continue;
    }
    char *found = free_name(w, "found"), *body = or_ ? fmt("var %s=%s;if(%s==null){%s;}return %s;", found, part(w, a, i - 2), found, part(w, i, e), found)
      : fmt(last ? "if(!(%s)){%s;}return %s;" : "if(%s){%s;}return %s;", part(w, a, q), last ? part(w, i, e) : part(w, i, m), last ? part(w, q + 1, m) : part(w, m + 1, e));
    nhabits = 0;
    if (pair(w, a - 2, "=>")) {
      bool member = sign(w, e, ';') && sign(w, a - 3, ')');
      if (member) { int o = a - 3; for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; } member = sign(w, o - 1, 'a') && (sign(w, o - 2, 'a') || shuts_type(w, o - 2)); }
      if (!member && sign(w, e, ';') && !sign(w, a - 3, 'a')) continue;
      cut_words(w, member ? a - 2 : a, member ? e + 1 : e, fmt("{%s}", body));
      return with_habits(w->s);
    }
    int s = its_statement(w, a);
    if (same_word(w, a - 1, "return") && s == a - 1 && sign(w, e, ';')) {
      bool bare = bare_place(w, s);
      cut_words(w, s, e + 1, fmt(bare ? "{%s}" : "%s", body));
      return with_habits(w->s);
    }
    if (sign(w, a - 1, '=') && s >= 0 && sign(w, e, ';') && !bare_place(w, s)) { /* var x=Find(n)??throw new E("no"); */
      char *before = slice(body, 0, (int)(strrchr(body, 'r') - body)), *at = strstr(body, "return ");
      while (at && strstr(at + 1, "return ")) at = strstr(at + 1, "return ");
      if (!at) continue;
      before = slice(body, 0, (int)(at - body));
      cut_words(w, s, s, before);
      cut_words(w, a, e, slice(at, 7, (int)strlen(at) - 1));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *switch_throws(Words *w) { /* var k=c switch{'('=>Tk.Open,_=>throw new E("no")};   return op switch{"/"=>y==0?throw new E("zero"):x/y,...}; with statements */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || strchr("{};", w->w[i - 1].k)) continue;
    int c = closing(w, i + 1, w->n), a = i, form = 0, from = 0;
    if (c >= w->n || !sign(w, c + 1, ';')) continue;
    bool throws_ = false;
    for (int k = i + 2; k < c; k++) { if (same_word(w, k, "throw")) throws_ = true; }
    if (!throws_) continue;
    for (; a > 0; a--) {
      if (strchr(")]}", w->w[a - 1].k)) { int d = 0; for (a--; a > 0; a--) { if (strchr(")]}", w->w[a].k)) d++; if (strchr("([{", w->w[a].k) && --d == 0) break; } a++; continue; }
      if (strchr("([{;,", w->w[a - 1].k) || same_word(w, a - 1, "return") || pair(w, a - 2, "=>") || (sign(w, a - 1, '=') && !strchr("=!<>", w->w[a - 2].k))) break;
    }
    char *x = 0, *T = 0;
    if (same_word(w, a - 1, "return") && its_statement(w, a - 1) == a - 1) { form = 1; from = a - 1; }
    else if (pair(w, a - 2, "=>")) { /* T F(...)=>c switch{...}; */
      int o = a - 3;
      if (!sign(w, o, ')')) continue;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
      if (o < 2 || !sign(w, o - 1, 'a') || !(sign(w, o - 2, 'a') || shuts_type(w, o - 2)) || same_word(w, o - 2, "return") || same_word(w, o - 2, "new")) continue;
      form = 2; from = a - 2;
    } else if (sign(w, a - 1, '=')) {
      int s = its_statement(w, a);
      if (s < 0 || !sign(w, a - 2, 'a')) continue;
      form = 3; from = s;
      if (type_end(w, s, w->n) == a - 2 && a - 2 > s) { x = word_at(w, a - 2); T = close_up(part(w, s, a - 2)); }
      else if (path_end(w, s) == a - 2) x = part(w, s, a - 1);
      else continue;
    } else continue;
    Buf b = {0};
    bool good = true;
    char *is = 0;
    put(&b, fmt("switch(%s){", part(w, a, i)));
    for (int k = i + 2; k < c && good;) {
      int z = next_comma(w, k, c), m = k;
      while (m < z) { if (pair(w, m, "=>")) break; m = strchr("([{", w->w[m].k) ? closing(w, m, z) + 1 : m + 1; }
      if (m >= z || (same_word(w, k, "_") && m > k + 1)) { good = false; break; }
      char *v = part(w, m + 2, z);
      if (!is && !same_word(w, m + 2, "throw")) { char *G = guess(w, m + 2, z); if (G && !eq(G, "null")) is = close_up(G); }
      bool plain = !word_in(w, k, m, "when"); /* '+' or '-': case '+':case '-': */
      for (int q = k; q < m; q++) plain &= strchr("0\"'.-", w->w[q].k) || (sign(w, q, 'a') && (same_word(w, q, "or") || of_it(w, q) || sign(w, q + 1, '.')));
      if (same_word(w, k, "_")) put(&b, "default:");
      else if (!plain) put(&b, fmt("case %s:", part(w, k, m)));
      else for (int q = k; q < m;) { int e = q; while (e < m && !same_word(w, e, "or")) e++; put(&b, fmt("case %s:", part(w, q, e))); q = e + 1; }
      put(&b, same_word(w, m + 2, "throw") ? fmt("%s;", v) : form < 3 ? fmt("return %s;", v) : fmt("%s=%s;break;", x, v));
      k = z + 1;
    }
    if (!good) continue;
    put(&b, "}");
    if (T && eq(T, "var")) { if (!is) continue; T = is; }
    bool bare = form != 2 && bare_place(w, from);
    if (bare && T) continue;
    nhabits = 0;
    cut_words(w, from, c + 2, fmt("%s%s%s%s", bare || form == 2 ? "{" : "", T ? fmt("%s %s=default;", T, x) : "", b.p, bare || form == 2 ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static bool throws_somewhere(Words *w, int a, int b) { /* a throw, or a function of the program that has one, or calls one */
  static Thrower f[400];
  bool gives[400] = {0};
  if (word_in(w, a, b, "throw")) return true;
  int n = functions_of(w, f, 400);
  for (bool more = true; more;) {
    more = false;
    for (int k = 0; k < n; k++) if (!gives[k] && f[k].open > 0) {
      bool now = word_in(w, f[k].open, f[k].end, "throw");
      for (int m = f[k].open; m < f[k].end && !now; m++) if (sign(w, m, 'a') && sign(w, m + 1, '(')) for (int q = 0; q < n; q++) if (gives[q] && same_word(w, m, word_at(w, f[q].name)) && !library_call(w, m)) { now = true; break; }
      if (now) gives[k] = more = true;
    }
  }
  for (int m = a; m < b; m++) if (sign(w, m, 'a') && sign(w, m + 1, '(') && !library_call(w, m)) for (int q = 0; q < n; q++) if (gives[q] && same_word(w, m, word_at(w, f[q].name))) return true;
  return false;
}
static bool throwing_name(Words *w, const char *N) { /* a function of the program with this name, and it throws */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) if (same_word(w, f[k].name, N) && f[k].open > 0 && throws_somewhere(w, f[k].open, f[k].end)) return true;
  return false;
}
static bool before_plain(Words *w, int s, int a);
static int arrow_member(Words *w, int i) { /* int F(int n)=>...i...; where its => is, or -1 */
  int k = i;
  for (; k > 1 && !strchr(";{}", w->w[k - 1].k); k--) {
    if (strchr(")]", w->w[k - 1].k)) { int d = 0; for (k--; k > 0; k--) { if (strchr(")]}", w->w[k].k)) d++; if (strchr("([{", w->w[k].k) && --d == 0) break; } k++; continue; }
    if (!pair(w, k - 2, "=>") || !sign(w, k - 3, ')')) continue;
    int o = k - 3;
    for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
    return o > 1 && sign(w, o - 1, 'a') && ((sign(w, o - 2, 'a') && !in_words(w, o - 2, (const char *const[]){"return", "new", "await", 0})) || shuts_type(w, o - 2)) ? k - 2 : -1;
  }
  return -1;
}
static char *lambda_apart(Words *w) { /* var ys=xs.Select(x=>Half(x)).ToList(); and Half throws: a loop */
  for (int i = 2; i + 3 < w->n; i++) if (in_words(w, i, (const char *const[]){"Select", "Where", 0}) && sign(w, i - 1, '.') && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && sign(w, i + 3, ')') && throwing_name(w, word_at(w, i + 2))) { /* xs.Select(Eval) */
    char *x = free_name(w, "one");
    nhabits = 0;
    cut_words(w, i + 2, i + 3, fmt("%s=>%s(%s)", x, word_at(w, i + 2), x));
    return with_habits(w->s);
  }
  for (int i = 2; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Select", "Where", 0}) || !sign(w, i - 1, '.') || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), v = value_start(w, i - 1);
    if (c >= w->n || v < 0 || !throws_somewhere(w, i + 5, c)) continue;
    int l = c; /* .Where(...).Select(...).ToList(): the ones between do it one at a time, and are not seen to */
    while (sign(w, l + 1, '.') && in_words(w, l + 2, (const char *const[]){"Select", "Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Distinct", "Reverse", "Append", "Prepend", "Concat", 0}) && sign(w, l + 3, '(') && !throws_somewhere(w, l + 3, closing(w, l + 3, w->n)) && !word_in(w, l + 3, closing(w, l + 3, w->n), "Console")) l = closing(w, l + 3, w->n);
    int joined = v - 2; /* string.Join(f.Arg,xs.Select(...)) */
    while (joined > 0 && strchr("a.\"'", w->w[joined].k)) joined--;
    joined = sign(w, joined, '(') && same_word(w, joined - 1, "Join") ? joined - 3 : 0;
    bool all = sign(w, l + 1, '.') && in_words(w, l + 2, (const char *const[]){"ToList", "ToArray", "Sum", "Min", "Max", "Count", "Average", "ToHashSet", "ToDictionary", 0});
    all |= sign(w, l + 1, ')') && sign(w, v - 1, ',') && joined > 0;
    if (!all) continue;
    if (s < 0) { /* its function is one value: {return ...;} */
      int m = arrow_member(w, v);
      int e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (e >= w->n || e < c) continue;
      nhabits = 0;
      cut_words(w, m, m + 2, "{return ");
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (v < s || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", 0}) || in_function(w, s) < 0) continue;
    if (!before_plain(w, s, v)) continue;
    if (throws_somewhere(w, s, v)) continue;
    bool sure = true; /* not behind && || ?: */
    for (int k = s; k < v; k++) sure &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?');
    if (!sure) continue;
    bool where = same_word(w, i, "Where"), block = sign(w, i + 5, '{');
    char *T = where ? each_of(guess(w, v, i - 1)) : lambda_gives(w, i + 2, c);
    if (!T || eq(T, "null")) continue;
    T = close_up(T);
    char *made = free_name(w, "made"), *x = word_at(w, i + 2), *src = part(w, v, i - 1);
    Buf in = {0};
    if (!block) put(&in, where ? fmt("if(%s)%s.Add(%s);", part(w, i + 5, c), made, x) : fmt("%s.Add(%s);", made, part(w, i + 5, c)));
    else for (int k = i + 6; k < c - 1; ) { /* return y; in it: made.Add(y);continue; */
      if (in_words(w, k, (const char *const[]){"for", "foreach", "while", "do", "switch", 0}) || pair(w, k, "=>")) { sure = false; break; }
      if (!same_word(w, k, "return")) { put(&in, fmt("%s%s", k > i + 6 && w->w[k].from > w->w[k - 1].to ? " " : "", part(w, k, k + 1))); k++; continue; }
      int z = find_sign(w, k, c, ';');
      put(&in, where ? fmt("{if(%s)%s.Add(%s);continue;}", part(w, k + 1, z), made, x) : fmt("{%s.Add(%s);continue;}", made, part(w, k + 1, z)));
      k = z + 1;
    }
    if (!sure) continue;
    char *loop = fmt("var %s=new List<%s>();foreach(var %s in %s){%s}", made, T, x, src, in.p);
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, e, fmt("%s%s%s%s%s%s", bare ? "{" : "", loop, v > s ? fmt("%s ", part(w, s, v)) : "", made, part(w, c + 1, e), bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *finally_apart(Words *w) { /* try{return Run(b);}catch(E e){return 1;}finally{f();}: f(); in front of every way out of it */
  for (int i = 1; i + 1 < w->n; i++) {
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), k = z + 1, from[9] = {i + 2}, to[9] = {z}, nc = 1;
    bool all = false, well = !bare_place(w, i), leaves = false;
    while (well && same_word(w, k, "catch") && nc < 9) {
      int o = k + 1;
      bool any = !sign(w, o, '(') || same_word(w, o + 1, "Exception");
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) well = false;
      if (!sign(w, o, '{')) { well = false; break; }
      all |= any;
      from[nc] = o + 1, to[nc++] = closing(w, o, w->n);
      k = to[nc - 1] + 1;
    }
    if (!well || !same_word(w, k, "finally") || !sign(w, k + 1, '{')) continue;
    int c = closing(w, k + 1, w->n);
    if (c >= w->n || word_in(w, i + 1, c, "finally") != word_in(w, k, k + 1, "finally")) continue;
    int many = 0;
    for (int m = i + 1; m < c; m++) many += same_word(w, m, "finally");
    if (many != 1) continue;
    static Thrower f[400];
    int n = functions_of(w, f, 400), g = around_it(f, n, i);
    if (g < 0 || f[g].type == f[g].name) continue;
    for (int m = i; m < k; m++) leaves |= same_word(w, m, "return");
    bool own = leaves_with(w, f, n, i + 2, z, false), risky = leaves_with(w, f, n, i + 2, z, true);
    if (nc == 1 && (!leaves || (!own && !risky))) continue; /* another step has it */
    if (comes_out(w, f, n, k + 2, c, 0, false)) continue;
    for (int m = k + 2; m < c; m++) well &= !in_words(w, m, (const char *const[]){"return", "break", "continue", "goto", "throw", 0});
    for (int q = 0; q < nc && well; q++) for (int m = from[q]; m < to[q]; m++) {
      if (pair(w, m, "=>") && sign(w, m + 2, '{')) well = false;
      if (in_words(w, m, (const char *const[]){"goto", "yield", 0})) well = false;
      if (in_words(w, m, (const char *const[]){"break", "continue", 0})) { /* of a loop in it */
        bool in = false;
        for (int s = from[q]; s < m && !in; s++) if (in_words(w, s, (const char *const[]){"for", "foreach", "while", "do", 0}) && statement_end(w, s, to[q]) > m) in = true;
        well &= in;
      }
      if (q && !same_word(w, m, "throw") && sign(w, m, 'a') && sign(w, m + 1, '(')) for (int s = 0; s < n; s++) if (same_word(w, m, word_at(w, f[s].name)) && comes_out(w, f, n, f[s].open, f[s].end, 0, false)) well = false;
      if (in_words(w, m, (const char *const[]){"return", "throw", 0}) && !strchr("{};)", w->w[m - 1].k) && !same_word(w, m - 1, "else") && !sign(w, m - 1, ':')) well = false;
    }
    if (!well) continue;
    bool more = !all && (nc == 1 || risky);
    for (int m = 0; m + 2 < w->n && !more && !all; m++) if (same_word(w, m, "throw") && same_word(w, m + 1, "new")) { /* a kind that no catch is for */
      char *T = word_at(w, m + 2);
      only_kind_ = T;
      bool out = leaves_with(w, f, n, i + 2, z, false);
      only_kind_ = 0;
      for (int q = 1; q < nc && out; q++) { int o = from[q] - 2, d = o; while (d > 0 && !same_word(w, d, "catch")) d--; if (is_kind_of(w, T, word_at(w, d + 2))) out = false; }
      more |= out;
    }
    char *does = part(w, k + 2, c), *given = free_name(w, "given"), *T = part(w, f[g].type, f[g].name), *error = free_name(w, "error");
    bool stays = false;
    nhabits = 0;
    for (int q = 0; q < nc; q++) {
      stays |= !always_leaves(w, from[q], to[q]);
      for (int m = from[q]; m < to[q]; m++) {
        int s = same_word(w, m, "return") || (q && same_word(w, m, "throw")) ? find_sign(w, m, to[q], ';') : 0;
        if (!s) continue;
        if (same_word(w, m, "return")) cut_words(w, m, s + 1, s == m + 1 ? fmt("{{%s}return;}", does) : fmt("{%s %s=%s;{%s}return %s;}", T, given, part(w, m + 1, s), does, given));
        else if (!same_word(w, m + 1, "new")) cut_words(w, m, s + 1, fmt("{{%s}%s;}", does, part(w, m, s)));
        else {
          Buf sets = {0}, args = {0};
          int o = m + 3, e = closing(w, o, s), count = 0;
          put(&sets, "{");
          put(&args, "");
          if (sign(w, o, '(')) for (int a = o + 1; a < e; count++) { int y = next_comma(w, a, e); char *said = free_name(w, fmt("said%d", count)); put(&sets, fmt("var %s=%s;", said, part(w, a, y))); put(&args, fmt("%s%s", count ? "," : "", said)); a = y + 1; }
          cut_words(w, m, s + 1, fmt("%s{%s}throw new %s(%s);}", sets.p, does, word_at(w, m + 2), args.p));
        }
        m = s;
      }
    }
    cut_words(w, k, c + 1, fmt("%s%s", more ? fmt("catch(Exception %s){{%s}throw %s;}", error, does, error) : "", stays ? fmt("{%s}", does) : ""));
    return with_habits(w->s);
  }
  return 0;
}
static bool before_plain(Words *w, int s, int a) { /* s..a of a statement: what stands around a may be worked out behind it */
  int in = a;
  for (int k = s; k < a; k++) if (pair(w, k, "&&") || pair(w, k, "||") || sign(w, k, '?') || pair(w, k, "=>") || pair(w, k, "++") || pair(w, k, "--")) return false;
  for (int k = a - 1, d = 0; k >= s; k--) {
    if (strchr(")]}", w->w[k].k)) d++;
    if (!strchr("([{", w->w[k].k) || d-- > 0) continue;
    d = 0;
    if (sign(w, k, '{') || !only_asks(w, k + 1, in)) return false;
    in = k - 1;
  }
  for (int k = s; k < in; k++) if (sign(w, k, '(') && closing(w, k, w->n) < a && !only_asks(w, k - 1, k + 1)) return false;
  return true;
}
static char *said_apart(Words *w) { /* return $"{F(x)}"; and F throws: var said=F(x);return $"{said}"; */
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i);
    if (t[1] != '"') continue;
    int n = (int)strlen(t);
    Buf now = {0}, sets = {0};
    put(&now, ""); put(&sets, "");
    int done = 0, count = 0;
    bool throws_ = false, well = true;
    for (int k = 2; k < n && well; k++) {
      if (t[k] == '\\') { k++; continue; }
      if (t[k] != '{') continue;
      if (t[k + 1] == '{') { k++; continue; }
      int z = k + 1, d = 0;
      for (; z < n; z++) {
        if (t[z] == '"' || t[z] == '\'') { char q = t[z]; for (z++; z < n && t[z] != q; z++) if (t[z] == '\\') z++; continue; }
        if (strchr("([{", t[z])) d++;
        if (t[z] == '}' && !d) break;
        if (strchr(")]}", t[z])) d--;
        if (!d && (t[z] == ',' || (t[z] == ':' && t[z + 1] != ':'))) break;
      }
      if (z >= n) { well = false; break; }
      char *v = slice(t, k + 1, z);
      Words in = words_of(fmt("%s", v));
      bool calls = false;
      for (int m = 0; m + 1 < in.n; m++) if (sign(&in, m, 'a') && sign(&in, m + 1, '(')) { calls = true; throws_ |= throwing_name(w, word_at(&in, m)); }
      if (calls) {
        char *N = free_name(w, fmt("said%d", ++count));
        put(&sets, fmt("var %s=%s;", N, v));
        put(&now, fmt("%s%s", slice(t, done, k + 1), N));
        done = z;
      }
      while (z < n && t[z] != '}') z++;
      k = z;
    }
    if (!well || !throws_) continue;
    put(&now, t + done);
    int s = its_statement(w, i), m = s < 0 ? arrow_member(w, i) : -1;
    if (s < 0) { /* string Say()=>$"{F(x)}"; */
      int e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (e >= w->n) continue;
      nhabits = 0;
      cut_words(w, m, m + 2, "{return ");
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (in_function(w, s) < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", 0}) || !before_plain(w, s, i)) continue;
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    if (bare) cut_words(w, z, z, "}");
    cut_words(w, i, i + 1, now.p);
    cut_words(w, s, s, fmt("%s%s", bare ? "{" : "", sets.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *said_into(const char *N, char *v) { /* N=v; or return v; and a throw is only that */
  return has_front(v, "throw ") ? fmt("%s;", v) : N ? fmt("%s=%s;", N, v) : fmt("return %s;", v);
}
static char *choices_apart(Words *w) { /* return n==0?1:n*F(n-1); and F throws: if(n==0){return 1;}return n*F(n-1); */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '?') || strchr("?.[", w->w[i + 1].k) || sign(w, i - 1, '?') || !strchr("a0)]\"'", w->w[i - 1].k)) continue;
    int a = i, m = -1, e = i + 1, deep = 0;
    for (; a > 0; a--) {
      if (strchr(")]}", w->w[a - 1].k)) { int d = 0; for (a--; a > 0; a--) { if (strchr(")]}", w->w[a].k)) d++; if (strchr("([{", w->w[a].k) && --d == 0) break; } a++; continue; }
      if (strchr("([{;,:?", w->w[a - 1].k) || same_word(w, a - 1, "return") || pair(w, a - 2, "=>") || (sign(w, a - 1, '=') && !strchr("=!<>", w->w[a - 2].k) && !sign(w, a, '='))) break;
    }
    for (; e < w->n && !strchr(")]},;", w->w[e].k); e++) {
      if (strchr("([{", w->w[e].k)) { e = closing(w, e, w->n); continue; }
      if (sign(w, e, '?')) { if (sign(w, e + 1, '?')) e++; else if (!strchr(".[", w->w[e + 1].k)) deep++; }
      if (sign(w, e, ':') && deep-- == 0 && m < 0) m = e;
    }
    if (m < 0 || a <= 0 || !strchr(";),", w->w[e].k)) continue;
    bool other = false; /* c?a:b??new List<int>() */
    for (int k = i + 1; k < e; k++) other |= pair(w, k, "??") && same_word(w, k + 2, "new");
    if (!other && !(anywhere(w, 0, w->n, "catch") && throws_somewhere(w, i + 1, e))) continue;
    int s = its_statement(w, a), arrow = pair(w, a - 2, "=>") ? arrow_member(w, a) : -1;
    if (!sign(w, e, ';')) { /* throw Back(c?1:F(n)): a variable in front of it */
      if (s < 0 || in_function(w, s) < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", 0}) || !before_plain(w, s, a)) continue;
      char *T = guess(w, i + 1, m), *U = guess(w, m + 1, e);
      if (!T || eq(T, "null")) T = U;
      if (!T || eq(T, "null") || (U && !eq(U, "null") && !eq(no_ask(close_up(T)), no_ask(close_up(U))))) continue;
      T = close_up(T);
      char *none = default_of(w, T), *N = free_name(w, "either");
      if (!none) continue;
      bool bare = bare_place(w, s);
      int z = statement_end(w, s, w->n);
      nhabits = 0;
      if (bare) cut_words(w, z, z, "}");
      cut_words(w, a, e, N);
      cut_words(w, s, s, fmt("%s%s %s%s%s;if(%s){%s}else{%s}", bare ? "{" : "", T, N, strchr(none, '(') ? "" : "=", strchr(none, '(') ? "" : none, part(w, a, i), said_into(N, part(w, i + 1, m)), said_into(N, part(w, m + 1, e))));
      return with_habits(w->s);
    }
    if (arrow == a - 2 && arrow > 0) { nhabits = 0; cut_words(w, arrow, a, "{return "); cut_words(w, e, e + 1, ";}"); return with_habits(w->s); }
    if (s < 0 || in_function(w, s) < 0) continue;
    char *c = part(w, a, i), *x = part(w, i + 1, m), *y = part(w, m + 1, e);
    bool bare = bare_place(w, s);
    if (same_word(w, a - 1, "return") && s == a - 1) {
      nhabits = 0;
      cut_words(w, s, e + 1, fmt("%sif(%s){%s}%s%s", bare ? "{" : "", c, said_into(0, x), said_into(0, y), bare ? "}" : ""));
      return with_habits(w->s);
    }
    if (!sign(w, a - 1, '=') || !sign(w, a - 2, 'a')) continue;
    if (path_end(w, s) == a - 2) {
      nhabits = 0;
      cut_words(w, s, e + 1, fmt("%sif(%s){%s}else{%s}%s", bare ? "{" : "", c, said_into(part(w, s, a - 1), x), said_into(part(w, s, a - 1), y), bare ? "}" : ""));
      return with_habits(w->s);
    }
    if (type_end(w, s, w->n) != a - 2 || bare) continue;
    char *T = close_up(part(w, s, a - 2)), *N = word_at(w, a - 2);
    if (eq(T, "var")) { T = guess(w, i + 1, m); if (!T || eq(T, "null")) T = guess(w, m + 1, e); char *U = guess(w, m + 1, e); if (!T || !U || (!eq(T, U) && !eq(U, "null") && number_rank(T))) continue; }
    char *none = default_of(w, T);
    if (!none) continue;
    nhabits = 0;
    cut_words(w, s, e + 1, fmt("%s %s%s%s;if(%s){%s}else{%s}", T, N, strchr(none, '(') ? "" : "=", strchr(none, '(') ? "" : none, c, said_into(N, x), said_into(N, y)));
    return with_habits(w->s);
  }
  return 0;
}
static char *own_properties(Words *w) { /* Token Peek=>tokens[pos]; and Peek.Kind in the same class: this.Peek.Kind */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, 'a') || !pair(w, i + 1, "=>") || !isupper((unsigned char)*word_at(w, i)) || !(sign(w, i - 1, 'a') || shuts_type(w, i - 1)) || in_words(w, i - 1, (const char *const[]){"return", "new", "await", "or", "and", "not", "is", "case", "when", "throw", "in", 0})) continue;
    int s = its_statement(w, i), o = i;
    if (s < 0 || word_in(w, s, i, "static")) continue;
    for (int d = 0; o > 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
    char *C = class_around(w, i), *N = word_at(w, i);
    int c = closing(w, o, w->n), at = C ? class_named(w, C) : -1;
    if (!C || c >= w->n || at < 0 || class_named(w, N) >= 0) continue;
    bool other = false; /* an enum of that name, a parameter, a variable */
    for (int k = 1; k < w->n; k++) if (k != i && same_word(w, k, N) && sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "case", "when", "and", "or", "not", "else", "throw", "await", 0}) && !(sign(w, k + 1, '=') && sign(w, k + 2, '>'))) other |= same_word(w, k - 1, "enum") || (k > o && k < c);
    if (other) continue;
    for (int k = o + 1; k < c; k++) if (k != i && same_word(w, k, N) && !sign(w, k - 1, '.') && strchr(".[", w->w[k + 1].k) && !same_word(w, k - 1, "new") && !(sign(w, k - 1, '<')) && !(strchr("{,", w->w[k - 1].k) && sign(w, k + 1, '='))) cut_words(w, k, k, "this.");
    for (int k = o + 1; k < c; k++) if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("{%s.", N))) {
      Buf b = {0};
      char *at = word_at(w, k), *it;
      for (; (it = strstr(at, fmt("{%s.", N))); at = it + 1) { put(&b, slice(at, 0, (int)(it - at))); put(&b, "{this."); }
      put(&b, at);
      cut_words(w, k, k + 1, b.p);
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *tables_apart(Words *w) { /* F(n,new Dictionary<string,int>{["a"]=1}); a variable in front of it */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "Dictionary") || !strchr("(,", w->w[i - 1].k)) continue;
    int e = type_end(w, i + 1, w->n), o = e, s = its_statement(w, i);
    if (sign(w, o, '(') && sign(w, o + 1, ')')) o += 2;
    if (!sign(w, o, '{') || sign(w, o + 1, '}') || s < 0 || in_function(w, s) < 0) continue;
    if (in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", 0})) continue;
    int c = closing(w, o, w->n), out = i - 1;
    for (int d = 0; out > s; out--) { if (strchr(")]}", w->w[out].k)) d++; if (strchr("([{", w->w[out].k) && d-- == 0) break; }
    if (c >= w->n || !sign(w, out, '(') || !sign(w, out - 1, 'a') || same_word(w, out - 1, "Add")) continue;
    bool sure = true;
    for (int k = s; k < i; k++) sure &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !(sign(w, k, '(') && k < out && !in_words(w, k - 1, (const char *const[]){"if", "return", "WriteLine", "Write", 0}));
    if (!sure || (out + 1 < i && !only_asks(w, out + 1, i))) continue;
    char *made = free_name(w, "table");
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    if (bare) cut_words(w, z, z, "}");
    cut_words(w, i, c + 1, made);
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", made, part(w, i, c + 1)));
    return with_habits(w->s);
  }
  return 0;
}
static char *kinds_apart(Words *w) { /* e is not (Var or Index): !(e is Var||e is Index) */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !strchr("a)]", w->w[i - 1].k)) continue;
    bool not_ = same_word(w, i + 1, "not"), round = sign(w, i + 1 + not_, '(');
    int k = i + 1 + not_ + round, e = k, n = 0, a = path_start(w, i);
    if (a < 0 || a >= i || path_end(w, a) != i - 1) continue;
    Buf b = {0};
    put(&b, "");
    for (; sign(w, e, 'a') && class_named(w, word_at(w, e)) >= 0; n++) {
      put(&b, fmt("%s%s is %s", n ? "||" : "", part(w, a, i), word_at(w, e)));
      e++;
      if (!same_word(w, e, "or")) { n++; break; }
      e++;
    }
    if (n < 2 || (round && !sign(w, e, ')')) || (not_ && !round) || sign(w, e, 'a')) continue;
    cut_words(w, a, e + round, fmt("%s(%s)", not_ ? "!" : "", b.p));
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *own_values(Words *w) { /* record struct Value(...){public static readonly Value Nil=new(Kind.Nil,0);}: a function gives it, Value.Nil() */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "static")) continue;
    int y = i + 1 + same_word(w, i + 1, "readonly"), N = y + 1, e = N + 1;
    if (!sign(w, y, 'a') || !sign(w, N, 'a')) continue;
    if (sign(w, e, '{') && same_word(w, e + 1, "get") && sign(w, e + 2, ';') && sign(w, e + 3, '}')) e += 4;
    else if (y == i + 1) continue;
    if (!sign(w, e, '=') || !same_word(w, e + 1, "new")) continue;
    char *C = class_around(w, i), *X = word_at(w, N);
    int at = C ? class_named(w, C) : -1, z = find_sign(w, e, w->n, ';');
    if (at < 1 || !same_word(w, y, C) || !same_word(w, at - 1, "struct") || z >= w->n) continue;
    int o = i;
    for (int d = 0; o > 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
    int c = closing(w, o, w->n);
    bool well = true; /* the name is only this one in the struct */
    for (int k = o + 1; k < c; k++) well &= !(same_word(w, k, X) && k != N && !of_it(w, k) && (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "is", "in", 0})));
    if (!well) continue;
    char *made = sign(w, e + 2, '(') ? fmt("new %s%s", C, part(w, e + 2, z)) : part(w, e + 1, z);
    nhabits = 0;
    for (int k = 1; k < w->n; k++) {
      if (k == i) { k = z; continue; }
      if (same_word(w, k, X) && ((sign(w, k - 1, '.') && same_word(w, k - 2, C) && !sign(w, k - 3, '.')) || (k > o && k < c && !of_it(w, k))) && !sign(w, k + 1, '(')) cut_words(w, k, k + 1, fmt("%s()", X));
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = path_anew(word_at(w, k), fmt("%s.%s", C, X), fmt("%s.%s()", C, X)); if (t) cut_words(w, k, k + 1, t); }
    }
    cut_words(w, i, z + 1, fmt("static %s %s(){return %s;}", C, X, made));
    return with_habits(w->s);
  }
  return 0;
}
static char *kind_itself(Words *w) { /* record struct Value(Kind Kind,...){bool Yes=>Kind!=Kind.Nil;}: this.Kind!=Kind.Nil */
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (!sign(w, i, 'a') || !same_word(w, i + 1, word_at(w, i)) || !strchr("(,;{}a", w->w[i - 1].k) || !strchr(",);{=", w->w[i + 2].k)) continue;
    char *T = word_at(w, i), *C = 0;
    int o = i, c;
    bool enum_ = false;
    for (int k = 0; k + 1 < w->n; k++) enum_ |= same_word(w, k, "enum") && same_word(w, k + 1, T);
    if (!enum_) continue;
    if (strchr("(,", w->w[i - 1].k)) { /* the values of a record */
      for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; }
      if (!sign(w, o, '(') || !sign(w, o - 1, 'a') || !(same_word(w, o - 2, "record") || same_word(w, o - 3, "record"))) continue;
      C = word_at(w, o - 1);
      o = closing(w, o, w->n) + 1;
      while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    } else { for (int d = 0; o > 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; } C = class_around(w, i); }
    if (!C || !*C || !sign(w, o, '{') || (c = closing(w, o, w->n)) >= w->n) continue;
    for (int k = o + 1; k < c; k++) if (same_word(w, k, T) && !sign(w, k - 1, '.') && k != i && k != i + 1 && !sign(w, k + 1, '.') && !sign(w, k + 1, 'a') && !strchr("?[>", w->w[k + 1].k) && !same_word(w, k - 1, T) && !sign(w, k - 1, '<') && !(sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "case", "when", "is", "and", "or", "in", "not", 0}))) cut_words(w, k, k, "this.");
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { /* {Kind} and not {Kind.Nil} */
        char *t = word_at(w, k), *at;
        Buf b = {0};
        bool any = false;
        put(&b, "");
        for (; (at = strstr(t, fmt("{%s", T))); t = at + 1 + strlen(T)) { put(&b, slice(t, 0, (int)(at - t))); bool it = strchr("}:, ?", at[1 + strlen(T)]) != 0; any |= it; put(&b, fmt("{%s%s", it ? "this." : "", T)); }
        put(&b, t);
        if (any) cut_words(w, k, k + 1, b.p);
      }
      else if (same_word(w, k, T) && !sign(w, k - 1, '.') && k != i + 1 && k != i && same_word(w, k + 1, "switch")) cut_words(w, k, k, "this.");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *first_group(Words *w) { /* xs.GroupBy(x=>x.K).First(): of a list of them, .ToList().First() */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "GroupBy") || !sign(w, i - 1, '.') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n);
    if (c + 3 >= w->n || !sign(w, c + 1, '.') || !in_words(w, c + 2, (const char *const[]){"First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "MaxBy", "MinBy", 0}) || !sign(w, c + 3, '(')) continue;
    nhabits = 0;
    char *g = free_name(w, "g");
    cut_words(w, c + 1, c + 1, fmt(".Where(%s=>%s.Key!=null)", g, g));
    return with_habits(w->s);
  }
  return 0;
}
static char *fields_themselves(Words *w) { /* enum Kind{Text}  class Value{string Text;string Said()=>Text;}: this.Text is the field, and not Kind.Text */
  char *cases[200];
  int n = 0;
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "enum") && sign(w, i + 1, 'a')) {
    int o = i + 2;
    while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    if (sign(w, o, '{')) for (int k = o + 1, c = closing(w, o, w->n); k < c && n < 200; k = next_comma(w, k, c) + 1) if (sign(w, k, 'a')) { bool there = false; for (int q = 0; q < n; q++) there |= eq(cases[q], word_at(w, k)); if (!there) cases[n++] = word_at(w, k); }
  }
  if (!n) return 0;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"class", "struct", "record", 0}) || !sign(w, i + 1, 'a') || of_it(w, i) || in_words(w, i + 1, (const char *const[]){"class", "struct", 0})) continue;
    int o = i + 2, r = 0;
    if (sign(w, o, '(')) { r = o; o = closing(w, o, w->n) + 1; }
    while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    int c = sign(w, o, '{') ? closing(w, o, w->n) : w->n;
    if (c >= w->n) continue;
    bool record_ = same_word(w, i, "record") || same_word(w, i - 1, "record");
    for (int q = 0; q < n; q++) {
      char *F = cases[q];
      bool has = false, other = false;
      if (r && record_) for (int k = r + 1; k < closing(w, r, w->n); k = comma_between(w, k, closing(w, r, w->n)) + 1) { int t = type_end(w, k, w->n); t += sign(w, t, '?'); has |= same_word(w, t, F); }
      for (int k = o + 1; k < c; k++) { /* in the braces of the class itself */
        if (sign(w, k, '{')) { k = closing(w, k, c); continue; }
        if (sign(w, k, '(')) { k = closing(w, k, c); continue; }
        if (same_word(w, k, F) && !of_it(w, k) && (sign(w, k - 1, 'a') || shuts_type(w, k - 1) || sign(w, k - 1, '?')) && strchr(";={", w->w[k + 1].k) && !same_word(w, k - 1, "return")) { int s = its_statement(w, k); if (s >= 0 && !word_in(w, s, k, "static") && !word_in(w, s, k, "const")) has = true; }
      }
      if (!has) continue;
      for (int k = o + 1; k < c; k++) if (same_word(w, k, F) && !of_it(w, k) && sign(w, k - 1, 'a') && strchr(",)", w->w[k + 1].k) && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "case", 0})) other = true; /* a parameter with this name */
      if (other) continue;
      for (int k = o + 1; k < c; k++) {
        if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = named_anew(word_at(w, k), F, fmt("this.%s", F)); if (!eq(t, word_at(w, k))) cut_words(w, k, k + 1, t); continue; }
        if (!same_word(w, k, F) || sign(w, k - 1, '.') || sign(w, k + 1, ':') || sign(w, k + 1, 'a') || sign(w, k + 1, '(')) continue;
        if ((sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "case", "when", "else", 0})) || shuts_type(w, k - 1) || (sign(w, k - 1, '?') && !pair(w, k - 2, "??") && strchr(";={", w->w[k + 1].k))) continue;
        if (strchr("{,", w->w[k - 1].k) && sign(w, k + 1, '=')) continue; /* new Value{Text=x} */
        cut_words(w, k, k, "this.");
      }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *float_steps(Words *w) { /* for(var n=x.Num;n<y;n++) of doubles: n=n+1.0, and no 0..9 of it */
  nhabits = 0;
  for (int i = 0; i + 6 < w->n; i++) {
    if (!same_word(w, i, "for") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = find_sign(w, i + 2, c, ';'), b = find_sign(w, a + 1, c, ';'), n = i + 3;
    if (sign(w, i + 2, 'a') && sign(w, i + 3, '=')) n = i + 2; /* for(y=0;...) */
    if (n == i + 2) { char *t = guess(w, n, n + 1); if (c >= w->n || b >= c || !t || !(eq(t, "double") || eq(t, "float"))) continue; }
    else if (c >= w->n || b >= c || !sign(w, n, 'a') || !sign(w, n + 1, '=') || !(same_word(w, i + 2, "var") || same_word(w, i + 2, "double") || same_word(w, i + 2, "float"))) continue;
    char *T = n == i + 2 ? "double" : same_word(w, i + 2, "var") ? guess(w, n + 2, a) : word_at(w, i + 2);
    if (!T || !(eq(T, "double") || eq(T, "float"))) continue;
    if (a == n + 3 && sign(w, n + 2, '0') && !strpbrk(word_at(w, n + 2), ".eExXdDfFmM")) cut_words(w, n + 2, n + 3, fmt("%s.0", word_at(w, n + 2))); /* for(double y=0;... */
    if (b + 4 == c && ((same_word(w, b + 1, word_at(w, n)) && (pair(w, b + 2, "++") || pair(w, b + 2, "--"))) || (same_word(w, b + 3, word_at(w, n)) && (pair(w, b + 1, "++") || pair(w, b + 1, "--"))))) {
      char *N = word_at(w, n);
      cut_words(w, b + 1, c, fmt("%s=%s%c1.0", N, N, sign(w, b + 2, '+') || sign(w, b + 1, '+') ? '+' : '-'));
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *with_ascii(char *t) { /* char.IsAsciiLetter(c): Ascii.AsciiOne(c,3) */
  static const char *const known[][2] = {{"IsAsciiLetterOrDigit", "7"}, {"IsAsciiLetterLower", "1"}, {"IsAsciiLetterUpper", "2"}, {"IsAsciiLetter", "3"}, {"IsAsciiHexDigit", "8"}, {0}};
  for (int from = 0;;) {
    char *at = strstr(t + from, "har.IsAscii");
    if (!at) return t;
    int i = (int)(at - t) - 1, k = 0, e;
    from = i + 5;
    if (i < 0 || !strchr("cC", t[i]) || (i && (name_sign(t[i - 1]) || t[i - 1] == '.'))) continue;
    while (known[k][0] && (strncmp(at + 4, known[k][0], strlen(known[k][0])) || name_sign(at[4 + strlen(known[k][0])]))) k++;
    if (!known[k][0]) continue;
    e = i + 5 + (int)strlen(known[k][0]);
    if (t[e] != '(') { t = fmt("%sletter_=>Ascii.AsciiOne(letter_,%s)%s", slice(t, 0, i), known[k][1], t + e); continue; }
    int d = 0, c = e;
    for (; t[c]; c++) { if (t[c] == '\'' && t[c + 1] && t[c + 2] == '\'') { c += 2; continue; } if (t[c] == '(') d++; if (t[c] == ')' && !--d) break; }
    if (!t[c]) return t;
    t = fmt("%sAscii.AsciiOne(%s,%s%s", slice(t, 0, i), slice(t, e + 1, c), known[k][1], t + c);
  }
}
static char *ascii_letters(Words *w) {
  char *now = with_ascii(w->s);
  if (eq(now, w->s)) return 0;
  return strstr(now, "bool AsciiOne(") || strstr(now, "bool ascii_one(") ? now : fmt("%s\nstatic class Ascii{public static bool AsciiOne(char c,int which){if(which==8)return c>='0'&&c<='9'||c>='a'&&c<='f'||c>='A'&&c<='F';if(c>='a'&&c<='z')return which!=2;if(c>='A'&&c<='Z')return which!=1;return which==7&&c>='0'&&c<='9';}}\n", now);
}
static char *zip_places(Words *w) { /* a.Zip(b).All(p=>p.First==p.Second), a.Zip(b,(x,y)=>x+y): Range(0,Min(a.Count,b.Count)) and a[i],b[i], where both are plain lists */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Zip") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c);
    if (a < 0 || c >= w->n || !plain_path(w, a, i - 1) || !plain_path(w, i + 2, m)) continue;
    char *A = part(w, a, i - 1), *B = part(w, i + 2, m), *S = guess(w, a, i - 1), *T = guess(w, i + 2, m), *at = free_name(w, "place");
    if (!S || !T || !each_of(S) || !each_of(T)) continue;
    bool s_ = has_front(S, "List<"), t_ = has_front(T, "List<");
    if (!(s_ || strchr(S, '[')) || !(t_ || strchr(T, '['))) continue;
    char *range = fmt("Enumerable.Range(0,Math.Min(%s.%s,%s.%s))", A, s_ ? "Count" : "Length", B, t_ ? "Count" : "Length");
    if (m < c) {
      if (!sign(w, m + 1, '(') || closing(w, m + 1, c) != m + 5 || !pair(w, m + 6, "=>") || sign(w, m + 8, '{')) continue;
      char *body = named_anew(named_anew(part(w, m + 8, c), word_at(w, m + 2), "zip_left_"), word_at(w, m + 4), fmt("%s[%s]", B, at));
      nhabits = 0;
      cut_words(w, a, c + 1, fmt("%s.Select(%s=>%s)", range, at, named_anew(body, "zip_left_", fmt("%s[%s]", A, at))));
      return with_habits(w->s);
    }
    if (!sign(w, c + 1, '.') || !in_words(w, c + 2, (const char *const[]){"All", "Any", "Count", "Sum", "Select", "Where", "Max", "Min", "Average", 0}) || !sign(w, c + 3, '(') || !sign(w, c + 4, 'a') || !pair(w, c + 5, "=>") || sign(w, c + 7, '{')) continue;
    int e = closing(w, c + 3, w->n);
    if (e >= w->n || (same_word(w, c + 2, "Where") && sign(w, e + 1, '.'))) continue;
    char *p = word_at(w, c + 4), *body = part(w, c + 7, e);
    Buf b = {0};
    bool good = !same_word(w, c + 2, "Where");
    put(&b, "");
    for (int k = c + 7; good && k < e; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && !eq(named_anew(word_at(w, k), p, "?"), word_at(w, k))) good = false;
      if (!same_word(w, k, p) || of_it(w, k)) continue;
      good = sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"First", "Second", 0});
    }
    if (!good) continue;
    (void)body;
    for (int k = c + 7; k < e; k++) {
      int to = k + 1 < e ? w->w[k + 1].from : w->w[k].to;
      if (same_word(w, k, p) && !of_it(w, k)) { put(&b, fmt("%s[%s]", same_word(w, k + 2, "First") ? A : B, at)); k += 2; to = k + 1 < e ? w->w[k + 1].from : w->w[k].to; put(&b, slice(w->s, w->w[k].to, to)); continue; }
      put(&b, slice(w->s, w->w[k].from, to));
    }
    nhabits = 0;
    cut_words(w, a, c + 1, range);
    cut_words(w, c + 4, e, fmt("%s=>%s", at, b.p));
    return with_habits(w->s);
  }
  return 0;
}
static bool of_ints(const char *t) { return t && (eq(t, "int") || eq(t, "long") || eq(t, "short") || eq(t, "byte") || eq(t, "uint") || eq(t, "char")); }
static char *made_double(Words *w, int a, int b) { /* 7: 7.0  n: (double)(n)  'a': (double)((int)('a')). 0: it is no int, or nobody knows */
  if (a >= b) return 0;
  if ((b == a + 1 && sign(w, a, '0')) || (b == a + 2 && sign(w, a, '-') && sign(w, a + 1, '0'))) { char *n = part(w, a, b); return strpbrk(n, ".eExXbBdDfFmMuUlL_") ? 0 : fmt("%s.0", n); }
  char *T = guess(w, a, b);
  if (!of_ints(T)) return 0;
  return fmt(eq(T, "char") ? "(double)((int)(%s))" : "(double)(%s)", part(w, a, b));
}
static char *true_doubles(Words *w) { /* double? q=7;  foreach(double x in ints)  double c='a';  double s=n switch{1=>2,_=>3};  var f=Math.Floor(x);: f/2 is no division of ints */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (sign(w, i, 'a') && sign(w, i + 1, '=') && !pair(w, i + 1, "==") && !pair(w, i + 1, "=>") && !of_it(w, i) && w->w[i + 1].to <= w->w[i + 2].from) {
      int e = find_sign(w, i + 2, w->n, ';'), comma = next_comma(w, i + 2, e);
      bool typed = in_words(w, i - 1, (const char *const[]){"double", "float", 0}), maybe = sign(w, i - 1, '?') && in_words(w, i - 2, (const char *const[]){"double", "float", 0}), plain = strchr("{};", w->w[i - 1].k) != 0;
      if (e >= w->n || comma < e) continue;
      if (plain) { char *T = guess(w, i, i + 1); maybe = T && (eq(T, "double?") || eq(T, "float?")); if (!maybe) { typed = T && (eq(T, "double") || eq(T, "float")); } }
      if (!typed && !maybe) continue;
      if (maybe || sign(w, i + 2, '\'')) { char *v = made_double(w, i + 2, e); if (v) { cut_words(w, i + 2, e, v); i = e; continue; } }
      if (typed) { char *T = guess(w, i + 2, e); if (T && eq(T, "char")) { cut_words(w, i + 2, e, made_double(w, i + 2, e)); i = e; continue; } }
      if (sign(w, e - 1, '}')) { /* n switch{1=>2,_=>3} */
        int o = i + 2;
        while (o < e && !(same_word(w, o, "switch") && sign(w, o + 1, '{'))) o = strchr("([{", w->w[o].k) ? closing(w, o, e) + 1 : o + 1;
        if (o + 1 < e && closing(w, o + 1, e) == e - 1) for (int k = o + 2; k < e - 1;) {
          int z = next_comma(w, k, e - 1), q = k;
          while (q < z && !pair(w, q, "=>")) q++;
          char *v = q + 2 < z ? made_double(w, q + 2, z) : 0;
          if (v) cut_words(w, q + 2, z, v);
          k = z + 1;
        }
      }
    }
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "Math.") && !strstr(w->s, "decimal")) { /* $"{Math.Floor(x)/2:0.0}" */
      static const char *const down[] = {"Math.Floor(", "Math.Ceiling(", "Math.Truncate(", 0};
      char *t = word_at(w, i);
      Buf b = {0};
      bool any = false;
      for (int k = 0; t[k]; k++) {
        for (int q = 0; down[q]; q++) if (has_front(t + k, down[q])) {
          int e = k + (int)strlen(down[q]), z = k - 1;
          for (int d = 1; t[e] && d; e++) d += t[e] == '(' ? 1 : t[e] == ')' ? -1 : 0;
          while (t[e] == ' ') e++;
          while (z > 0 && t[z] == ' ') z--;
          if (t[e] && !(z > 0 && t[z] == ')') && (strchr("+-*/%", t[e]) || (z > 0 && strchr("+-*/%", t[z])))) { put(&b, "(double)"); any = true; }
        }
        put_n(&b, t + k, 1);
      }
      if (any) cut_words(w, i, i + 1, b.p);
      continue;
    }
    if (same_word(w, i, "foreach") && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && sign(w, i + 3, 'a') && same_word(w, i + 4, "in")) { /* the type is a cast */
      static const char *const whole[] = {"int", "long", 0}, *const parts[] = {"double", "float", 0};
      int c = closing(w, i + 1, w->n), e = statement_end(w, c + 1, w->n);
      char *E = c < w->n ? each_of(guess(w, i + 5, c)) : 0;
      bool d = in_words(w, i + 2, parts), n = in_words(w, i + 2, whole);
      if (!E || !(d || n) || e <= c + 1 || e > w->n) continue;
      if (!(d ? of_ints(E) : eq(E, "double") || eq(E, "float") || eq(E, "char"))) continue;
      char *x = free_name(w, "each"), *T = word_at(w, i + 2);
      cut_words(w, i + 2, i + 4, fmt("var %s", x));
      cut_words(w, c + 1, c + 1, fmt("{%s %s=%s%s;", T, word_at(w, i + 3), d && eq(E, "char") ? "(double)(int)" : fmt("(%s)", T), x));
      if (e < w->n) cut_words(w, e, e, "}"); else { nhabits -= 2; continue; }
      i = c;
      continue;
    }
    if (same_word(w, i, "Math") && !of_it(w, i) && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"Floor", "Ceiling", "Truncate", 0}) && sign(w, i + 3, '(')) {
      int c = closing(w, i + 3, w->n);
      if (c + 1 >= w->n || sign(w, i - 1, ')')) continue; /* (int)Math.Floor(x) */
      char *T = guess(w, i + 4, c);
      if (!T || !(eq(T, "double") || eq(T, "float"))) continue;
      if ((sign(w, i - 1, '=') && sign(w, i - 2, 'a') && same_word(w, i - 3, "var") && sign(w, c + 1, ';')) || strchr("+-*/%", w->w[i - 1].k) || (strchr("+-*/%", w->w[c + 1].k) && !same_word(w, i - 1, "return")) || (same_word(w, i - 1, "return") && sign(w, c + 1, '/')) || (pair(w, i - 2, "=>") && strchr(",)}", w->w[c + 1].k))) { cut_words(w, i, i, "(double)"); i = i + 3; }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *item_names(Words *w) { /* record Made1(int X,int I): p.Item1 is p.X */
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a') || !has_front(word_at(w, i + 1), "Item") || strlen(word_at(w, i + 1)) != 5) continue;
    int k = word_at(w, i + 1)[4] - '1', a = value_start(w, i);
    char *T = a < 0 || k < 0 || k > 7 ? 0 : guess(w, a, i);
    if (!T || !has_front(T, "Made")) continue;
    for (int q = 0; q + 2 < w->n; q++) if (same_word(w, q, "record") && same_word(w, q + 1, T) && sign(w, q + 2, '(')) {
      int c = closing(w, q + 2, w->n), p = q + 3;
      for (int n = 0; n < k && p < c; n++) p = comma_between(w, p, c) + 1;
      if (p < c) { int z = comma_between(w, p, c) - 1; if (sign(w, z, 'a') && !same_word(w, z, word_at(w, i + 1))) cut_words(w, i + 1, i + 2, word_at(w, z)); }
      break;
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
