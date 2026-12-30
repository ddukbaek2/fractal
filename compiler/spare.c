/* What C# leaves out, or names in a way that Fractal keeps for itself: new FormatException() with the words that .NET says then, a culture with a name of its own, a property that is called Else. */
static char *silent_ones(Words *w) { /* throw new FormatException(); */
  static const char *const says[][2] = {
    {"FormatException", "One of the identified items was in an invalid format."}, {"TimeoutException", "The operation has timed out."}, {"InvalidOperationException", "Operation is not valid due to the current state of the object."},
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
static bool way_of_its(Words *w, int i);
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
  static bool gives[400];
  static int n, of_text;
  if (word_in(w, a, b, "throw")) return true;
  bool known = w->id && of_text == w->id; /* the same text as the last time: only once who throws in it */
  if (!known) { of_text = w->id; memset(gives, 0, sizeof gives); n = functions_of(w, f, 400); }
  for (bool more = !known; more;) {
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
    return o > 1 && sign(w, o - 1, 'a') && ((sign(w, o - 2, 'a') && !in_words(w, o - 2, (const char *const[]){"return", "new", "await", 0})) || shuts_type(w, o - 2) || (sign(w, o - 2, '?') && strchr("a>]", w->w[o - 3].k))) ? k - 2 : -1;
  }
  return -1;
}
static char *block_gives(Words *w, int o, int c) { /* {...return 1;...return 2.5;}: double. (A:x,B:y) has its types written */
  char *T = 0;
  bool none = false;
  for (int i = o + 1; i < c; i++) {
    if (!same_word(w, i, "return")) continue;
    int z = find_sign(w, i, c, ';');
    if (same_word(w, i + 1, "null") && z == i + 2) { none = true; continue; }
    char *t = guess(w, i + 1, z);
    if (sign(w, i + 1, '(') && closing(w, i + 1, z + 1) == z - 1 && next_comma(w, i + 2, z - 1) < z - 1) {
      Buf b = {0};
      for (int a = i + 2, n = 1; a < z - 1; n++) {
        int e = next_comma(w, a, z - 1), v = sign(w, a, 'a') && sign(w, a + 1, ':') ? a + 2 : a;
        char *each = guess(w, v, e), *N = v > a ? word_at(w, a) : e - 1 > a && sign(w, e - 1, 'a') && sign(w, e - 2, '.') && path_end(w, a) == e - 1 ? word_at(w, e - 1) : 0;
        if (!each) return 0;
        put(&b, fmt("%s%s%s%s", n > 1 ? "," : "(", close_up(each), N ? " " : "", N ? N : ""));
        a = e + 1;
      }
      put(&b, ")");
      t = b.p;
    }
    if (!t || eq(t, "null")) return 0;
    if (!T || (number_rank(T) && number_rank(t) > number_rank(T))) T = close_up(t);
    else if (!eq(T, close_up(t)) && !(number_rank(T) && number_rank(t))) return 0;
  }
  return T && none && T[strlen(T) - 1] != '?' ? fmt("%s?", T) : T;
}
static bool arms_to_cases(Words *w, int v) { /* return s switch{"MAX"=>xs.Max(x=>Half(x)),_=>0}; and v in an arm of it: switch(s){case "MAX":return ...;default:return 0;} */
  int o = v;
  for (; o > 0 && !sign(w, o, '{'); o--) if (strchr(")]}", w->w[o].k)) { o = opens_at(w, o); if (o < 1) return false; } else if (sign(w, o, ';')) return false;
  if (o < 3 || !same_word(w, o - 1, "switch")) return false;
  int z = closing(w, o, w->n), s = o - 1;
  while (s > 0 && !strchr("{};", w->w[s - 1].k) && !same_word(w, s, "return") && !pair(w, s - 1, "=>")) s--;
  if (!sign(w, z + 1, ';')) return false;
  if (pair(w, s - 1, "=>")) {
    int m = arrow_member(w, s + 1);
    if (m != s - 1) return false;
    nhabits = 0;
    cut_words(w, m, m + 2, arrow_opens(w, m));
    cut_words(w, z + 1, z + 2, ";}");
    return true;
  }
  if (!same_word(w, s, "return") || s + 2 > o - 1) return false;
  Buf b = {0};
  put(&b, fmt("switch(%s){", part(w, s + 1, o - 1)));
  bool rest = false;
  for (int a = o + 1; a < z;) {
    int e = next_comma(w, a, z), m = a;
    while (m < e && !pair(w, m, "=>")) m = strchr("([{", w->w[m].k) ? closing(w, m, e) + 1 : m + 1;
    if (m >= e) { if (a < e) return false; break; }
    rest = same_word(w, a, "_") && m == a + 1;
    char *E = part(w, m + 2, e);
    put(&b, fmt("%s%s:%s%s;", rest ? "default" : "case ", rest ? "" : part(w, a, m), has_front(E, "throw ") ? "" : "return ", E));
    a = e + 1;
  }
  if (!rest) return false;
  put(&b, "}");
  bool bare = bare_place(w, s);
  nhabits = 0;
  cut_words(w, s, z + 2, fmt("%s%s%s", bare ? "{" : "", b.p, bare ? "}" : ""));
  return true;
}
static char *asked_apart(Words *w) { /* if(xs.All(x=>Half(x)>0)) and Half throws: a loop that stops where the answer is known */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"All", "Any", "Count", 0}) || !sign(w, i - 1, '.') || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || sign(w, i + 5, '{')) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), v = value_start(w, i - 1);
    if (c >= w->n || v < 0 || !throws_somewhere(w, i + 5, c) || throws_somewhere(w, v, i - 1)) continue;
    if (s < 0) {
      if (arms_to_cases(w, v)) return with_habits(w->s);
      int m = arrow_member(w, v), e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (e >= w->n || e < c) continue;
      nhabits = 0;
      cut_words(w, m, m + 2, arrow_opens(w, m));
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (v < s || in_words(w, s, (const char *const[]){"while", "for", "do", "using", "case", "else", "lock", "foreach", 0}) || in_function(w, s) < 0 || !before_plain(w, s, v) || throws_somewhere(w, s, v)) continue;
    bool sure = true, bare = bare_place(w, s), all = same_word(w, i, "All"), count = same_word(w, i, "Count");
    for (int k = s; k < v; k++) sure &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?');
    if (!sure) continue;
    char *is = free_name(w, all ? "all_" : count ? "count_" : "any_"), *x = word_at(w, i + 2), *B = part(w, i + 5, c);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, e, fmt("%s%s %s=%s;foreach(var %s in %s){if(%s(%s)){%s}}%s%s%s%s", bare ? "{" : "", count ? "int" : "bool", is, count ? "0" : all ? "true" : "false", x, part(w, v, i - 1), all ? "!" : "", B, count ? fmt("%s++;", is) : fmt("%s=%s;break;", is, all ? "false" : "true"), v > s ? fmt("%s ", part(w, s, v)) : "", is, part(w, c + 1, e), bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static bool taken_at_once(Words *w, int v, int l) { /* new Recipe(4,lines.Select(x=>Half(x))), and Recipe(int n,IEnumerable<int> xs){Items=xs.ToList();}: nothing is lost with a list. l: its last ) */
  if (!strchr(",)", w->w[l + 1].k)) return false;
  int o = v - 1, at = 0;
  while (o > 0 && !sign(w, o, '(')) { if (strchr(")]}", w->w[o].k)) o = opens_at(w, o); else if (strchr("{;", w->w[o].k)) return false; else at += sign(w, o, ','); o--; if (o < 1) return false; }
  if (!sign(w, o - 1, 'a')) return false;
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  bool any = false;
  for (int g = 0; g < n; g++) {
    if (!same_word(w, f[g].name, word_at(w, o - 1)) || (f[g].type == f[g].name) != same_word(w, o - 2, "new")) continue;
    int p = f[g].o + 1;
    for (int k = 0; k < at && p < f[g].c; k++) p = comma_between(w, p, f[g].c) + 1;
    if (p >= f[g].c) return false;
    int e = comma_between(w, p, f[g].c);
    char *P = word_at(w, e - 1);
    bool used = same_word(w, p, "List") || sign(w, e - 2, ']');
    for (int k = f[g].c; k < f[g].end && !used; k++) used = same_word(w, k, P) && !of_it(w, k) && ((sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"ToList", "ToArray", "Sum", "Max", "Min", "Count", "ToDictionary", "ToHashSet", 0})) || (same_word(w, k - 1, "in") && sign(w, k + 1, ')')) || (sign(w, k - 1, '(') && in_words(w, k - 2, (const char *const[]){"AddRange", "List", "HashSet", "Queue", "Stack", 0})) || (sign(w, k - 1, '(') && sign(w, k - 2, '>')));
    if (!used) return false;
    any = true;
  }
  return any;
}
static char *lambda_apart(Words *w) { /* var ys=xs.Select(x=>Half(x)).ToList(); and Half throws: a loop */
  for (int i = 2; i + 5 < w->n; i++) if (in_words(w, i, (const char *const[]){"Sum", "Max", "Min", "Average", 0}) && sign(w, i - 1, '.') && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && pair(w, i + 3, "=>") && !of_the_program(w, i)) { /* xs.Max(x=>Half(x)): xs.Select(x=>Half(x)).Max() */
    int c = closing(w, i + 1, w->n);
    if (c >= w->n || !throws_somewhere(w, i + 5, c)) continue;
    nhabits = 0;
    cut_words(w, i, i + 1, "Select");
    cut_words(w, c + 1, c + 1, fmt(".%s()", word_at(w, i)));
    return with_habits(w->s);
  }
  for (int i = 2; i + 3 < w->n; i++) if (in_words(w, i, (const char *const[]){"Select", "Where", "Sum", "Max", "Min", "Average", "All", "Any", "Count", 0}) && sign(w, i - 1, '.') && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && sign(w, i + 3, ')') && throwing_name(w, word_at(w, i + 2))) { /* xs.Select(Eval) */
    char *x = free_name(w, "one");
    nhabits = 0;
    cut_words(w, i + 2, i + 3, fmt("%s=>%s(%s)", x, word_at(w, i + 2), x));
    return with_habits(w->s);
  }
  for (int i = 2; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Select", "Where", 0}) || !sign(w, i - 1, '.') || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), v = value_start(w, i - 1);
    bool many = sign(w, i + 5, '{') && !same_word(w, i + 6, "return"), throws = c < w->n && throws_somewhere(w, i + 5, c), prints = false; /* x=>{var y=x*2;return y;} */
    if (c >= w->n || v < 0 || !(throws || many)) continue;
    for (int k = i + 5; k < c; k++) prints |= same_word(w, k, "Console");
    int l = c; /* .Where(...).Select(...).ToList(): the ones between do it one at a time, and are not seen to */
    while (sign(w, l + 1, '.') && in_words(w, l + 2, (const char *const[]){"Select", "Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Distinct", "Reverse", "Append", "Prepend", "Concat", 0}) && sign(w, l + 3, '(') && !throws_somewhere(w, l + 3, closing(w, l + 3, w->n)) && !word_in(w, l + 3, closing(w, l + 3, w->n), "Console")) l = closing(w, l + 3, w->n);
    if (sign(w, l + 1, ')') && sign(w, v - 1, '(') && !sign(w, v - 2, 'a') && !sign(w, v - 2, '>') && sign(w, l + 2, '.') && in_words(w, l + 3, (const char *const[]){"ToList", "ToArray", 0})) { /* (xs.Select(Half)).ToArray() */
      nhabits = 0;
      cut_words(w, v - 1, v, "");
      cut_words(w, l + 1, l + 2, "");
      return with_habits(w->s);
    }
    int joined = v - 2; /* string.Join(f.Arg,xs.Select(...)) */
    while (joined > 0 && strchr("a.\"'", w->w[joined].k)) joined--;
    joined = sign(w, joined, '(') && same_word(w, joined - 1, "Join") ? joined - 3 : 0;
    bool all = sign(w, l + 1, '.') && in_words(w, l + 2, (const char *const[]){"ToList", "ToArray", "Sum", "Min", "Max", "Count", "Average", "ToHashSet", "ToDictionary", 0});
    all |= sign(w, l + 1, ')') && sign(w, v - 1, ',') && joined > 0;
    all |= throws && !all && taken_at_once(w, v, l);
    if (!throws && !prints) all |= (sign(w, l + 1, ';') && sign(w, v - 1, '=')) || (sign(w, l + 1, ')') && same_word(w, v - 1, "in"));
    if (!all) continue;
    if (s < 0) { /* its function is one value: {return ...;} */
      if (arms_to_cases(w, v)) return with_habits(w->s);
      int m = arrow_member(w, v);
      int e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (e >= w->n || e < c) continue;
      nhabits = 0;
      cut_words(w, m, m + 2, arrow_opens(w, m));
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (v < s || in_words(w, s, (const char *const[]){"while", "for", "do", "using", "case", "else", "lock", 0}) || in_function(w, s) < 0 || (same_word(w, s, "foreach") && !same_word(w, v - 1, "in"))) continue;
    if (!before_plain(w, s, v)) continue;
    if (throws_somewhere(w, s, v)) continue;
    bool sure = true; /* not behind && || ?: */
    for (int k = s; k < v; k++) sure &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?');
    if (!sure) continue;
    bool where = same_word(w, i, "Where"), block = sign(w, i + 5, '{');
    char *T = where ? each_of(guess(w, v, i - 1)) : block ? block_gives(w, i + 5, c - 1) : lambda_gives(w, i + 2, c);
    if (!T || eq(T, "null")) continue;
    T = close_up(T);
    char *made = free_name(w, "made"), *x = word_at(w, i + 2), *src = part(w, v, i - 1);
    Buf in = {0};
    if (!block) put(&in, where ? fmt("if(%s)%s.Add(%s);", part(w, i + 5, c), made, x) : fmt("%s.Add(%s);", made, part(w, i + 5, c)));
    else for (int k = i + 6; k < c - 1; ) { /* return y; in it: made.Add(y);continue; */
      if (in_words(w, k, (const char *const[]){"for", "foreach", "while", "do", "switch", 0}) && word_in(w, k, statement_end(w, k, c), "return")) { sure = false; break; }
      if (pair(w, k, "=>") && sign(w, k + 2, '{')) { sure = false; break; }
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
  return asked_apart(w);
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
        if (leaves_try(w, m, from[q], to[q])) { leaves = true; well &= sign(w, m + 1, ';') && !pair(w, m - 2, "=>"); }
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
    char *does = part(w, k + 2, c), *given = free_name(w, "given"), *T = part(w, f[g].type, f[g].name), *error = free_name(w, "passing");
    bool stays = false;
    nhabits = 0;
    for (int q = 0; q < nc; q++) {
      stays |= !always_leaves(w, from[q], to[q]);
      for (int m = from[q]; m < to[q]; m++) {
        bool jumps = in_words(w, m, (const char *const[]){"break", "continue", 0}) && leaves_try(w, m, from[q], to[q]);
        int s = jumps || same_word(w, m, "return") || (q && same_word(w, m, "throw")) ? find_sign(w, m, to[q], ';') : 0;
        if (!s) continue;
        if (jumps) cut_words(w, m, s + 1, fmt("{{%s}%s;}", does, word_at(w, m)));
        else if (same_word(w, m, "return")) cut_words(w, m, s + 1, s == m + 1 ? fmt("{{%s}return;}", does) : fmt("{%s %s=%s;{%s}return %s;}", T, given, part(w, m + 1, s), does, given));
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
      cut_words(w, m, m + 2, arrow_opens(w, m));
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
    if (arrow == a - 2 && arrow > 0) { nhabits = 0; cut_words(w, arrow, a, arrow_opens(w, arrow)); cut_words(w, e, e + 1, ";}"); return with_habits(w->s); }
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
    bool part_ = i > 4 && sign(w, i - 1, '=') && sign(w, i - 2, 'a') && strchr("{,", w->w[i - 3].k); /* new Row{Of=new Dictionary<string,int>{["a"]=1}} */
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "Dictionary") || !(part_ || strchr("(,", w->w[i - 1].k))) continue;
    int e = type_end(w, i + 1, w->n), o = e, s = its_statement(w, i);
    if (part_) { /* out of new List<Row>{new Row{Of=...}} */
      int q = opens_at(w, i - 1), top = -1;
      while (q > 1 && sign(w, q, '{')) { int m = sign(w, q - 1, ')') ? opens_at(w, q - 2) - 1 : q - 1; while (m > 0 && !same_word(w, m, "new") && (strchr("a<>[],.?", w->w[m].k))) m--; if (!same_word(w, m, "new")) break; top = q; q = opens_at(w, m); }
      s = top < 0 ? -1 : its_statement(w, top - 1);
      if (s > 0 && same_word(w, s, "new")) continue;
    }
    if (sign(w, o, '(') && sign(w, o + 1, ')')) o += 2;
    if (!sign(w, o, '{') || sign(w, o + 1, '}') || s < 0 || in_function(w, s) < 0) continue;
    if (in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", 0})) continue;
    int c = closing(w, o, w->n), out = i - 1;
    for (int d = 0; out > s; out--) { if (strchr(")]}", w->w[out].k)) d++; if (strchr("([{", w->w[out].k) && d-- == 0) break; }
    if (part_) {
      int n_ = sign(w, out - 1, ')') ? opens_at(w, out - 2) - 1 : out - 1;
      bool first_ = true; /* nothing is worked out before it */
      for (int k = s; k < i; k++) first_ &= !(sign(w, k, '(') && !sign(w, k + 1, ')')) && !(sign(w, k, '(') && !same_word(w, k - 2, "new")) && !pair(w, k, "=>") && !sign(w, k, '?');
      if (c >= w->n || out <= s || !sign(w, out, '{') || !same_word(w, n_ - 1, "new") || class_named(w, word_at(w, n_)) < 0 || !(first_ || before_plain(w, s, i) || (only_asks(w, o + 1, c) && only_asks(w, out + 1, i)))) continue;
    } else if (c >= w->n || !sign(w, out, '(') || !sign(w, out - 1, 'a') || same_word(w, out - 1, "Add")) continue;
    bool sure = true, bare_ = true; /* new Dictionary<string,int>{["a"]=1}: it asks nothing, so it does not matter when it is made */
    for (int k = o + 1; k < c; k++) if ((sign(w, k, 'a') && !in_words(w, k, (const char *const[]){"new", "List", "Dictionary", "HashSet", "int", "string", "double", "bool", "char", "long", "decimal", "true", "false", "null", 0})) || (sign(w, k, '"') && w->s[w->w[k].from] == '$')) bare_ = false;
    for (int k = s; k < i; k++) sure &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !(sign(w, k, '(') && k < out && !in_words(w, k - 1, (const char *const[]){"if", "return", "WriteLine", "Write", 0}));
    if (!part_ && !(bare_ && !anywhere(w, s, i, "=>")) && (!sure || (out + 1 < i && !only_asks(w, out + 1, i))) && !before_plain(w, s, i)) continue;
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
static bool given_here(Words *w, int k, const char *name) { /* Order(int Id,Side Side){this.Side=Side;}: the function around k is given a value of this name */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) if (k > f[g].open && k < f[g].end) for (int q = f[g].o + 1; q < f[g].c; q++) if (same_word(w, q, name) && strchr(",)=", w->w[q + 1].k) && !strchr("(,", w->w[q - 1].k)) return true;
  return false;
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
    for (int k = o + 1; k < c; k++) if (same_word(w, k, T) && !sign(w, k - 1, '.') && k != i && k != i + 1 && !sign(w, k + 1, '.') && !sign(w, k + 1, 'a') && !strchr("?[>", w->w[k + 1].k) && !same_word(w, k - 1, T) && !sign(w, k - 1, '<') && !(sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "case", "when", "is", "and", "or", "in", "not", 0})) && !(opens_at(w, k - 1) > 1 && sign(w, opens_at(w, k - 1), '(') && sign(w, opens_at(w, k - 1) - 1, '<')) && !given_here(w, k, T)) cut_words(w, k, k, "this.");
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
static char *one_more_item(Words *w) { /* foreach(var x in xs.Append(9)): xs.Concat(new List<int>{9})  xs.Prepend(9): new List<int>{9}.Concat(xs) */
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Append", "Prepend", 0}) || !sign(w, i - 1, '.') || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n);
    if (a < 0 || c >= w->n || next_comma(w, i + 2, c) < c || sign(w, c + 1, ';')) { if (a < 0 || !sign(w, c + 1, ';') || !(sign(w, a - 1, '=') || same_word(w, a - 1, "return"))) continue; }
    char *L = guess(w, a, i - 1), *T = L && !has_front(L, "StringBuilder") && !eq(no_ask(L), "string") ? each_of(L) : 0;
    if (!T) continue;
    char *one = fmt("new List<%s>{%s}", T, part(w, i + 2, c));
    if (same_word(w, i, "Append")) cut_words(w, i, c + 1, fmt("Concat(%s)", one));
    else { cut_words(w, a, c + 1, fmt("%s.Concat(%s)", one, part(w, a, i - 1))); }
    return with_habits(w->s);
  }
  return 0;
}
static bool a_value(Words *w, const char *T) { /* int, DateOnly, a struct or an enum: T? has a .Value */
  static const char *const all[] = {"int", "long", "short", "byte", "uint", "ulong", "double", "float", "decimal", "bool", "char", "DateTime", "DateOnly", "TimeOnly", "TimeSpan", "DateTimeOffset", "Guid", 0};
  for (int i = 0; all[i]; i++) if (eq(T, all[i])) return true;
  for (int i = 1; i < w->n; i++) if (same_word(w, i, T) && in_words(w, i - 1, (const char *const[]){"struct", "enum", 0})) return true;
  return false;
}
static char *asked_and_named(Words *w) { /* ts.Count(t=>t.Due is DateOnly d&&d<today), where Due is DateOnly?: t.Due!=null&&t.Due.Value<today */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !sign(w, i + 1, 'a') || !sign(w, i + 2, 'a') || in_words(w, i + 1, (const char *const[]){"not", "null", "var", 0}) || in_words(w, i + 2, (const char *const[]){"and", "or", "when", 0})) continue;
    int a = value_start(w, i), o = -1, d = 0;
    char *T = a < 0 || !plain_path(w, a, i) ? 0 : guess(w, a, i), *N = word_at(w, i + 2), *P = part(w, a < 0 ? i : a, i);
    if (!T || !eq(no_ask(T), word_at(w, i + 1))) continue;
    for (int k = a - 1; k > 1 && !strchr(";{}", w->w[k].k); k--) { if (strchr(")]", w->w[k].k)) d++; if (strchr("([", w->w[k].k) && d-- == 0) { if (pair(w, k + 2, "=>") || (sign(w, k + 1, '(') && pair(w, closing(w, k + 1, w->n) + 1, "=>"))) o = k; else d = 0; if (o >= 0) break; } }
    if (o < 0) continue; /* in a lambda: elsewhere the name gets a line of its own */
    int c = closing(w, o, w->n);
    bool ask = !eq(T, no_ask(T)), value = a_value(w, no_ask(T));
    if (value && !ask) continue;
    cut_words(w, i, i + 3, "!=null");
    for (int k = i + 3; k < c; k++) {
      char *V = value ? fmt("%s.Value", P) : P;
      if (same_word(w, k, N) && !of_it(w, k)) cut_words(w, k, k + 1, V);
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = named_anew(word_at(w, k), N, V); if (!eq(t, word_at(w, k))) cut_words(w, k, k + 1, t); }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *maps_named(Words *w) { /* foreach(var pair in root.Get("a").Fields), where that is a Dictionary: it has a name first */
  for (int i = 0; i + 5 < w->n; i++) {
    if (!same_word(w, i, "foreach") || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !sign(w, i + 3, 'a') || !same_word(w, i + 4, "in")) continue;
    int c = closing(w, i + 1, w->n), e = c < w->n ? statement_end(w, c + 1, w->n) : c;
    if (e >= w->n || e <= c + 1) continue;
    if (plain_path(w, i + 5, c) && !anywhere(w, i + 5, c, "Value")) continue;
    char *T = value_start(w, c) == i + 5 ? guess(w, i + 5, c) : 0;
    if (!T || !a_map(T)) continue;
    char *name = free_name(w, "table");
    nhabits = 0;
    cut_words(w, i, i, fmt("{%s %s=%s;", T, name, part(w, i + 5, c)));
    cut_words(w, i + 5, c, name);
    cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static bool out_types(Words *w, int o, char *open, Buf *before, Buf *call, bool *own) { /* F(x,out var a,out int b): the call without var and int, and int a=0;int b=0; for in front of it */
  static Thrower f[400];
  int c = closing(w, o, w->n), n = functions_of(w, f, 400), k = -1, many = 0, at = 0;
  for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, o - 1)) && anywhere(w, f[q].o, f[q].c, "out")) { k = q; many++; }
  *own = many == 1;
  put(call, open);
  for (int a = o + 1; a < c; a = next_comma(w, a, c) + 1, at++) {
    int z = next_comma(w, a, c);
    if (at) put(call, ",");
    if (!same_word(w, a, "out") || same_word(w, a + 1, "_") || z == a + 2) { if (same_word(w, a, "out") && same_word(w, z - 1, "_")) put(call, "out _"); else put(call, part(w, a, z)); continue; }
    char *N = word_at(w, z - 1), *T = same_word(w, a + 1, "var") ? 0 : close_up(part(w, a + 1, z - 1));
    if (!sign(w, z - 1, 'a')) return false;
    if (same_word(w, z - 1, "_")) { put(call, "out _"); continue; }
    if (!T && many == 1) {
      int p = f[k].o + 1;
      for (int q = 0; q < at && p < f[k].c; q++) p = comma_between(w, p, f[k].c) + 1;
      if (same_word(w, p, "out")) { int e = type_end(w, p + 1, f[k].c); e += sign(w, e, '?'); T = close_up(part(w, p + 1, e)); }
    }
    if (!T && sign(w, o - 2, '.') && same_word(w, o - 1, "TryGetValue")) { int s = value_start(w, o - 2); char *M = s < 0 ? 0 : guess(w, s, o - 2); T = M && a_map(no_ask(M)) ? type_arg(no_ask(M), 1) : 0; }
    if (!T && sign(w, o - 2, '.') && same_word(w, o - 1, "TryParse") && in_words(w, o - 3, (const char *const[]){"int", "long", "double", "decimal", "bool", "DateTime", "DateOnly", 0})) T = word_at(w, o - 3);
    if (!T || strchr(T, '(')) return false;
    char *none = default_of(w, T);
    put(before, fmt("%s %s=%s;", T, N, none ? none : "null"));
    put(call, fmt("out %s", N));
  }
  put(call, ")");
  return true;
}
static char *out_behind(Words *w) { /* if(a&&F(x,out var n)&&n>0){...}: bool ok=a;int n=0;if(ok)ok=F(x,out n);if(ok)ok=n>0;if(ok){...}   while, return, ok=... too */
  for (int i = 1; i + 4 < w->n; i++) {
    if (pair(w, i, "=>") && sign(w, i - 1, ')') && arrow_member(w, i + 2) == i) { /* bool Has(string a)=>a!=""&&all.TryGetValue(a,out var t)&&t.N==1; */
      int z = find_sign(w, i, w->n, ';');
      if (z >= w->n || !anywhere(w, i, z, "out") || !and_only(w, i + 2, z)) continue;
      bool top = false;
      for (int k = i + 2; k < z; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, z); continue; } top |= pair(w, k, "&&"); }
      if (!top) continue;
      nhabits = 0;
      cut_words(w, i, i + 2, "{return ");
      cut_words(w, z, z + 1, ";}");
      return with_habits(w->s);
    }
    bool if_ = same_word(w, i, "if") && sign(w, i + 1, '('), while_ = same_word(w, i, "while") && sign(w, i + 1, '('), return_ = same_word(w, i, "return"), set = sign(w, i, '=') && sign(w, i - 1, 'a') && !pair(w, i, "==") && !pair(w, i - 1, "==") && !pair(w, i, "=>");
    if (!(if_ || while_ || return_ || set) || (while_ && sign(w, i - 1, '}') && false)) continue;
    int a = if_ || while_ ? i + 2 : i + 1, z = if_ || while_ ? closing(w, i + 1, w->n) : find_sign(w, i, w->n, ';'), s = set ? its_statement(w, i) : i;
    if (z >= w->n || s < 0 || !anywhere(w, a, z, "out") || !and_only(w, a, z) || in_function(w, i) < 0) continue;
    if (set && !(s == i - 1 || (s == i - 2 && (same_word(w, s, "bool") || same_word(w, s, "var"))))) continue;
    if (while_ && sign(w, z + 1, ';')) continue; /* do ... while(...); */
    Buf before = {0}, steps = {0};
    char *ok = free_name(w, "ok");
    bool well = true, any = false, asked = if_ || while_;
    int parts = 0;
    put(&before, "");
    put(&steps, "");
    for (int k = a; k < z && well; parts++) {
      int e = k;
      while (e < z && !pair(w, e, "&&")) e = strchr("([{", w->w[e].k) ? closing(w, e, z) + 1 : e + 1;
      char *said = part(w, k, e);
      if (anywhere(w, k, e, "out")) {
        int o = k;
        while (o < e && !(sign(w, o, '(') && anywhere(w, o, closing(w, o, e), "out"))) o = strchr("([{", w->w[o].k) ? closing(w, o, e) + 1 : o + 1;
        Buf call = {0};
        bool own = false;
        put(&call, "");
        if (o >= e || closing(w, o, e) != e - 1 || !out_types(w, o, fmt("%s(", part(w, k, o)), &before, &call, &own)) { well = false; break; }
        any |= own;
        said = call.p;
        if (same_word(w, o - 1, "TryGetValue") && sign(w, o - 2, '.') && !while_) { /* there is no ok=map.TryGetValue(k,out v) */
          int m = next_comma(w, o + 1, e - 1);
          char *V = word_at(w, e - 2), *M = part(w, k, o - 2), *K = part(w, o + 1, m);
          if (sign(w, k, '!') || !only_asks(w, o + 1, m) || eq(V, "_")) { well = false; break; }
          put(&steps, fmt(parts ? "if(%s){%s=%s.ContainsKey(%s);if(%s)%s=%s[%s];}" : "%.0s%s=%s.ContainsKey(%s);if(%s)%s=%s[%s];", ok, ok, M, K, ok, V, M, K));
          k = e + 2;
          continue;
        }
      }
      if (while_) put(&steps, anywhere(w, k, e, "out") ? fmt("%s=%s;if(!%s)break;", ok, said, ok) : fmt("if(!(%s))break;", said));
      else put(&steps, parts ? fmt("if(%s)%s=%s;", ok, ok, said) : fmt("%s=%s;", ok, said));
      k = e + 2;
    }
    if (!well || parts < 2 || (asked && !any)) continue;
    int end = statement_end(w, s, w->n);
    if (end >= w->n) continue;
    nhabits = 0;
    if (while_) {
      bool block = sign(w, z + 1, '{');
      cut_words(w, i, z + 1, fmt("while(true){bool %s=true;%s%s", ok, before.p, steps.p));
      if (block) { cut_words(w, z + 1, z + 2, ""); } else cut_words(w, end, end, "}");
      return with_habits(w->s);
    }
    char *head = fmt("bool %s=false;%s%s", ok, before.p, steps.p);
    bool bare = bare_place(w, s);
    if (if_) { cut_words(w, i, z + 1, fmt("%s%sif(%s)", bare ? "{" : "", head, ok)); if (bare) cut_words(w, end, end, "}"); return with_habits(w->s); }
    if (bare && set && s < i - 1) continue;
    cut_words(w, s, z, fmt("%s%s%s%s", bare ? "{" : "", head, return_ ? "return " : part(w, s, i + 1), ok));
    if (bare) cut_words(w, end, end, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *own_and_library(Words *w) { /* static void Add(Store s,string t) of the program, and item.Tags.Add(tag) of a list: the own one is AddOwn, wherever it is called */
  static Thrower f[400];
  static const char *const known[] = {"Add", "AddRange", "Remove", "RemoveAt", "Insert", "Contains", "Clear", "Sort", "Reverse", "Find", "FindIndex", "IndexOf", "Count", "Any", "All", "First", "Last", "Max", "Min", "Sum", "Average", "Select", "Where", "Take", "Skip", "Distinct", "Concat", "Append", "Push", "Pop", "Peek", "Enqueue", "Dequeue", "Split", "Trim", "Replace", "Join", "ToUpper", "ToLower", "ContainsKey", "Get", "Put", "Zip", "GroupBy", "OrderBy", "ToList", 0};
  int n = functions_of(w, f, 400);
  for (int q = 0; q < n; q++) {
    char *N = word_at(w, f[q].name);
    int a = header_start(w, f[q].name);
    if (!anywhere(w, a, f[q].name, "static") || same_word(w, f[q].o + 1, "this")) continue;
    char *C = class_around(w, f[q].name);
    if (!C) continue;
    bool lists = false, other = false, clash = false;
    for (int k = 0; k < n && !clash; k++) { /* Evaluator.Compare(a,b) in a class that has a Compare too */
      char *D = same_word(w, f[k].name, N) && !anywhere(w, header_start(w, f[k].name), f[k].name, "static") ? class_around(w, f[k].name) : 0;
      if (!D || eq(D, C)) continue;
      for (int i = 2; i + 1 < w->n && !clash; i++) clash = same_word(w, i, N) && sign(w, i + 1, '(') && sign(w, i - 1, '.') && same_word(w, i - 2, C) && class_around(w, i) && eq(class_around(w, i), D);
    }
    if (!clash && !in_words(w, f[q].name, known)) continue;
    for (int i = 2; i + 1 < w->n && !other; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && !eq(named_anew(word_at(w, i), N, "?"), word_at(w, i))) other = true;
      if (!same_word(w, i, N) || (sign(w, i + 1, '<') && !of_it(w, i))) continue; /* List<int> is a type */
      if (sign(w, i - 1, '.') && !same_word(w, i - 2, C)) {
        int v = value_start(w, i - 1);
        char *T = v < 0 ? 0 : guess(w, v, i - 1);
        T = no_ask(T);
        if (T && class_named(w, T) >= 0) continue; /* of another class */
        if (T && (each_of(T) || eq(T, "string"))) lists = true;
        else if (!T) lists |= sign(w, i + 1, '('); /* nobody knows: a list, or another class, and both stay */
      } else if (!sign(w, i - 1, '.')) {
        for (int k = 0; k < n; k++) if (k != q && f[k].name == i && !eq(class_around(w, i), C)) goto next;
        char *D = class_around(w, i);
        bool has = false;
        for (int k = 0; k < n && D && !eq(D, C); k++) has |= same_word(w, f[k].name, N) && class_around(w, f[k].name) && eq(class_around(w, f[k].name), D);
        if (!has && (!D || !eq(D, C))) other |= !in_words(w, i - 1, (const char *const[]){"enum", "class", 0}); /* a case, a field of another one */
      }
    next:;
    }
    if (!(lists || clash) || other) continue;
    char *to = free_name(w, fmt("%sOwn", N));
    nhabits = 0;
    char *said;
    for (int i = 1; i + 1 < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && (said = path_anew(word_at(w, i), fmt("%s.%s", C, N), fmt("%s.%s", C, to)))) cut_words(w, i, i + 1, said); /* $"{E.Sum(t)}" */
    for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, N) && !(sign(w, i + 1, '<') && !of_it(w, i))) {
      if (sign(w, i - 1, '.') ? same_word(w, i - 2, C) && !sign(w, i - 3, '.') : class_around(w, i) && eq(class_around(w, i), C) && !sign(w, i + 1, ':') && !sign(w, i + 1, '=')) cut_words(w, i, i + 1, to);
      else if (sign(w, i + 1, '=') && pair(w, i + 1, "=>") && f[q].name == i) cut_words(w, i, i + 1, to);
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *path_said(char *t, const char *C, const char *N, const char *to) { /* {Log.Count} in $"...": {to} */
  char *from = fmt("%s.%s", C, N), *at;
  size_t n = strlen(from);
  for (int k = 0; (at = strstr(t + k, from));) {
    int i = (int)(at - t);
    if ((i && (name_sign(t[i - 1]) || t[i - 1] == '.')) || name_sign(t[i + (int)n])) { k = i + 1; continue; }
    t = fmt("%s%s%s", slice(t, 0, i), to, t + i + n);
    k = i + (int)strlen(to);
  }
  return t;
}
static char *statics_joined(Words *w) { /* static class Log{static readonly List<string> Lines=new();public static void Add(string s){Lines.Add(s);}}: Lines changes, and stands with what else changes next to Main: LogLines, LogAdd */
  int home = -1;
  for (int i = 1; i + 2 < w->n && home < 0; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(') && class_around(w, i)) home = class_named(w, class_around(w, i));
  if (home < 0) return 0;
  int ho = find_sign(w, home, w->n, '{'), hc = closing(w, ho, w->n);
  if (hc >= w->n) return 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "class") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '{')) continue;
    bool all_static = same_word(w, i - 1, "static"), other_ = false; /* or everything in it is */
    if (!all_static) for (int k = 0; k + 1 < w->n && !other_; k++) other_ = (same_word(w, k, "new") || sign(w, k, ':')) && same_word(w, k + 1, word_at(w, i + 1));
    if (other_) continue;
    int o = i + 2, c = closing(w, o, w->n), n = 0;
    char *C = word_at(w, i + 1), *names[100], *to[100];
    if (c >= w->n || (o < ho && c > ho) || i + 1 == home || (i > ho && i < hc)) continue;
    bool changed = false, well = true;
    for (int k = o + 1; k < c && well; k++) {
      if (in_words(w, k, (const char *const[]){"class", "enum", "struct", "record", "interface", "delegate", "this", 0})) well = false;
      if (sign(w, k, '{') || sign(w, k, '(') || sign(w, k, '[')) { if (sign(w, k, '(')) { for (int q = k; q < closing(w, k, c); q++) if (same_word(w, q, "this")) well = false; } k = closing(w, k, c); continue; }
      if (sign(w, k, '=')) { k = find_sign(w, k, c, ';'); continue; }
      if (!sign(w, k, 'a') || !strchr("(=;{", w->w[k + 1].k) || !(sign(w, k - 1, 'a') || shuts_type(w, k - 1) || sign(w, k - 1, '?'))) continue;
      if (!all_static) { int s = its_statement(w, k); if (s < 0 || s > k || !(word_in(w, s, k, "static") || word_in(w, s, k, "const"))) { well = false; break; } }
      if (same_word(w, k - 1, "static")) { well = false; break; } /* static Log(){...} */
      bool there = false;
      for (int q = 0; q < n; q++) there |= eq(names[q], word_at(w, k));
      if (there) continue;
      if (n == 100) { well = false; break; }
      names[n] = word_at(w, k);
      to[n] = free_name(w, fmt("%s%c%s", C, toupper((unsigned char)*names[n]), names[n] + 1));
      n++;
      if (!sign(w, k + 1, '(') && !anywhere(w, its_statement(w, k) < 0 ? k : its_statement(w, k), k, "const")) for (int q = 0; q < w->n && !changed; q++) if (q != k && same_word(w, q, word_at(w, k)) && ((q > o && q < c && !of_it(w, q)) || (sign(w, q - 1, '.') && same_word(w, q - 2, C)))) changed = changes_after(w, q);
    }
    if (!well || !changed || !n) continue;
    char *P = word_at(w, home);
    nhabits = 0;
    Buf in = {0};
    put(&in, "\n");
    for (int k = o + 1; k < c; k++) { /* its members with their new names */
      int next = k + 1 < c ? w->w[k + 1].from : w->w[k].to;
      char *x = word_at(w, k);
      if (sign(w, k, '"') && *x == '$') { for (int q = 0; q < n; q++) x = named_anew(path_said(x, C, names[q], to[q]), names[q], to[q]); }
      else if (sign(w, k, 'a') && same_word(w, k, C) && sign(w, k + 1, '.') && !of_it(w, k)) { k++; continue; }
      else if (sign(w, k, 'a') && (!of_it(w, k) || (same_word(w, k - 2, C) && !of_it(w, k - 2))) && !sign(w, k + 1, ':')) for (int q = 0; q < n; q++) if (eq(x, names[q])) { x = to[q]; break; }
      put(&in, x);
      put(&in, slice(w->s, w->w[k].to, next));
    }
    put(&in, "\n");
    for (int k = 0; k < w->n; k++) {
      if (k == i) k = c;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *x = word_at(w, k); for (int q = 0; q < n; q++) x = path_said(x, C, names[q], k > ho && k < hc ? to[q] : fmt("%s.%s", P, to[q])); if (!eq(x, word_at(w, k))) cut_words(w, k, k + 1, x); continue; }
      if (same_word(w, k, C) && sign(w, k + 1, '.') && !of_it(w, k)) for (int q = 0; q < n; q++) if (same_word(w, k + 2, names[q])) { cut_words(w, k, k + 3, k > ho && k < hc ? to[q] : fmt("%s.%s", P, to[q])); break; }
    }
    int a = header_start(w, o);
    cut_words(w, a, c + 1, "");
    cut_words(w, hc, hc, in.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *builders_added(Words *w) { /* open+code+"</pre>", where code is a StringBuilder: code.ToString() */
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !((sign(w, i - 1, '+') && !sign(w, i - 2, '+')) || (sign(w, i + 1, '+') && !sign(w, i + 2, '+') && !sign(w, i + 2, '=')))) continue;
    if (strchr(".([=", w->w[i + 1].k) || (sign(w, i - 1, '+') && strchr("+=", w->w[i - 2].k))) continue;
    char *T = guess(w, i, i + 1);
    if (T && eq(T, "StringBuilder")) cut_words(w, i + 1, i + 1, ".ToString()");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *static_props(Words *w) { /* public static int Total{get;private set;}=1;: a field */
  nhabits = 0;
  for (int i = 3; i + 5 < w->n; i++) {
    if (!sign(w, i, '{') || !same_word(w, i + 1, "get") || !sign(w, i + 2, ';') || !sign(w, i - 1, 'a')) continue;
    int c = closing(w, i, w->n), k = i + 3, s = its_statement(w, i - 1);
    while (in_words(w, k, (const char *const[]){"private", "internal", "protected", 0})) k++;
    if (!same_word(w, k, "set") || k + 2 != c || s < 0 || !word_in(w, s, i - 1, "static")) continue;
    cut_words(w, i, c + 1, sign(w, c + 1, '=') ? "" : ";");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool struct_changes(Words *w, const char *S, int k, int o, int c);
static int things_shared(Words *w, int k, char **shared) { /* the lists and objects of the class or struct at k: a copy of C# has the same ones. at most 15 */
  char *S = word_at(w, k);
  int ns = 0, o = find_sign(w, k, w->n, '{'), e = find_sign(w, k, w->n, ';');
  if (e < o) o = e;
  int c = sign(w, o, '{') ? closing(w, o, w->n) : o;
  for (int q = k + 1; q < c && ns < 15; q++) {
    if (sign(w, q, '{') && q > o) { q = closing(w, q, c); continue; }
    if (sign(w, q, '(') && q != k + 1) { q = closing(w, q, c); continue; }
    if (!sign(w, q, 'a') || !strchr("=;{,)", w->w[q + 1].k) || pair(w, q + 1, "=>") || !(sign(w, q - 1, 'a') || shuts_type(w, q - 1) || sign(w, q - 1, '?'))) continue;
    int s = its_statement(w, q);
    if (s >= 0 && s < q && (word_in(w, s, q, "static") || word_in(w, s, q, "const"))) continue;
    if (sign(w, q + 1, '{') && !anywhere(w, q + 1, closing(w, q + 1, c), "set") && !anywhere(w, q + 1, closing(w, q + 1, c), "init") && !same_word(w, closing(w, q + 1, c) - 2, "get")) continue;
    char *T = member_type(w, S, word_at(w, q), false);
    int at = T ? class_named(w, no_ask(T)) : -1;
    if (T && (strchr(T, '<') || strchr(T, '[') || eq(T, "StringBuilder") || (at > 0 && !same_word(w, at - 1, "struct") && !same_word(w, at - 1, "enum")))) shared[ns++] = word_at(w, q);
  }
  return ns;
}
static char *flat_clone(const char *of, char **shared, int ns) { /* .clone(Xs:p.Xs) */
  Buf b = {0};
  put(&b, ".clone(");
  for (int q = 0; q < ns; q++) put(&b, fmt("%s%s:%s.%s", q ? "," : "", shared[q], of, shared[q]));
  return fmt("%s)", b.p);
}
static char *flat_copies(Words *w) { /* a copy of C# holds the same things: new Dictionary<string,List<int>>(d)  (int[][])m.Clone()  Enumerable.Reverse(xs)  (V)MemberwiseClone() */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (same_word(w, i, "MemberwiseClone") && sign(w, i + 1, '(') && sign(w, i + 2, ')')) { /* every field and property of the class */
      int a = sign(w, i - 1, '.') && same_word(w, i - 2, "this") ? i - 2 : i;
      if (!sign(w, a - 1, ')') || !sign(w, a - 2, 'a') || !sign(w, a - 3, '(')) continue;
      char *N = word_at(w, a - 2);
      int k = class_named(w, N);
      if (k < 0 || !same_word(w, k - 1, "class")) continue;
      for (int j = 0; j + 1 < w->n; j++) if (sign(w, j, ':') && same_word(w, j + 1, N)) k = -1; /* it could be one of a class below it */
      if (k < 0) continue;
      char *shared[16];
      cut_words(w, a - 3, i + 3, fmt("this%s", flat_clone("this", shared, things_shared(w, k, shared))));
      continue;
    }
    if (same_word(w, i, "Enumerable") && sign(w, i + 1, '.') && same_word(w, i + 2, "Reverse") && sign(w, i + 3, '(') && !of_it(w, i)) {
      int c = closing(w, i + 3, w->n);
      if (c >= w->n || next_comma(w, i + 4, c) < c || !plain_path(w, i + 4, c)) continue;
      cut_words(w, i, c + 1, fmt("%s.Select(%s=>%s).Reverse()", part(w, i + 4, c), "same_", "same_"));
      i = c;
      continue;
    }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Clone", "ToArray", "ToList", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, ')')) {
      int a = value_start(w, i);
      if (a < 0 || !plain_path(w, a, i)) continue;
      char *T = guess(w, a, i), *E = T ? each_of(T) : 0;
      bool array = same_word(w, i + 1, "Clone");
      if (!E || (array && !(sign(w, a - 1, ')') && sign(w, a - 2, ']')))) continue;
      E = no_ask(E);
      int k = class_named(w, E);
      bool copied = false, changes = strchr(E, '<') || strchr(E, '[') || (k > 0 && same_word(w, k - 1, "class"));
      if (!array && k > 0 && same_word(w, k - 1, "struct")) { int o = find_sign(w, k, w->n, '{'); copied = struct_changes(w, E, k, o, closing(w, o, w->n)); }
      char *shared[16];
      if (copied && things_shared(w, k, shared)) { char *x = free_name(w, "each_"); cut_words(w, i, i, fmt(".Select(%s=>%s%s)", x, x, flat_clone(x, shared, things_shared(w, k, shared)))); i += 3; continue; }
      if (array && changes) cut_words(w, i + 1, i + 2, "ToArray");
      if (!array && copied) cut_words(w, i + 1, i + 2, "clone");
      continue;
    }
    if (!same_word(w, i, "new") || !in_words(w, i + 1, (const char *const[]){"Dictionary", "SortedDictionary", 0}) || !sign(w, i + 2, '<')) continue;
    int o = type_end(w, i + 1, w->n), c = closing(w, o, w->n), s = its_statement(w, i);
    if (!sign(w, o, '(') || c >= w->n || c == o + 1 || next_comma(w, o + 1, c) < c || s < 0 || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", 0})) continue;
    char *D = guess(w, o + 1, c), *made = part(w, i, o), *of = part(w, o + 1, c), *p = free_name(w, "copied");
    if (!D || !a_map(no_ask(D))) continue;
    if (!plain_path(w, o + 1, c)) continue;
    char *fill = fmt("foreach(var %s in %s){%%s[%s.Key]=%s.Value;}", p, of, p, p);
    if (same_word(w, s, "var") && sign(w, s + 1, 'a') && i == s + 3 && sign(w, c + 1, ';')) { cut_words(w, o + 1, c, ""); cut_words(w, c + 2, c + 2, fmt(fill, word_at(w, s + 1))); return with_habits(w->s); }
    if (!plain_before(w, s, i)) continue;
    char *all = free_name(w, "table");
    cut_words(w, s, s, fmt("var %s=%s();%s", all, made, fmt(fill, all)));
    cut_words(w, i, c + 1, all);
    return with_habits(w->s);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool struct_changes(Words *w, const char *S, int k, int o, int c) { /* p.X=9; q.X++; and in a function of the struct X=9; */
  for (int i = 2; i + 1 < w->n; i++) {
    if (!sign(w, i, 'a') || !changes_after(w, i) || same_word(w, i - 1, "ref") || same_word(w, i - 1, "out")) continue;
    bool in = i > o && i < c, dot = sign(w, i - 1, '.');
    if (in && (!dot || same_word(w, i - 2, "this")) && member_type(w, S, word_at(w, i), false)) {
      int s = its_statement(w, i), b = i, h; /* not public int X=1; and not in the constructor */
      if (s >= 0 && s < i && !dot && sign(w, i - 1, 'a')) continue;
      for (h = i; h > o; h--) if (sign(w, h, '{') && closing(w, h, w->n) > b && sign(w, h - 1, ')')) break;
      bool made = false;
      for (int q = h - 1; q > o && q > h - 60; q--) if (sign(w, q, '(') && closing(w, q, w->n) == h - 1) { made = same_word(w, q - 1, S); break; }
      if (!made) return true;
      continue;
    }
    if (!dot || !member_type(w, S, word_at(w, i), false)) continue;
    int a = value_start(w, i - 1);
    char *T = a < 0 ? 0 : guess(w, a, i - 1);
    if (T && eq(no_ask(T), S)) return true;
  }
  (void)k;
  return false;
}
static char *struct_copies(Words *w) { /* struct Q{public int X;} of C#: var p=a[0];p.X=9; leaves a[0] as it is, so var p=a[0].clone();. only where the program changes one */
  static const char *const no_[] = {"if", "while", "switch", "foreach", "for", "nameof", "typeof", "sizeof", "lock", "using", "catch", "when", "WriteLine", "Write", 0};
  nhabits = 0;
  for (int k = 1; k + 2 < w->n; k++) {
    if (!same_word(w, k - 1, "struct") || !sign(w, k, 'a')) continue;
    bool record = same_word(w, k - 2, "record"), fixed = false, sharp = record;
    for (int q = k - 2; q > 0 && sign(w, q, 'a'); q--) fixed |= same_word(w, q, "readonly");
    int o = find_sign(w, k, w->n, '{'), e = find_sign(w, k, w->n, ';');
    if (record && e < o) o = e; /* record struct Q(int X); */
    int c = sign(w, o, '{') ? closing(w, o, w->n) : o;
    if (fixed || c >= w->n) continue;
    for (int q = o; q < c && !sharp; q++) sharp = same_word(w, q, "public");
    char *S = word_at(w, k);
    if (!sharp || !struct_changes(w, S, k, o, c)) continue;
    char *shared[16];
    int ns = things_shared(w, k, shared);
    for (int i = 1; i + 6 < w->n; i++) if (in_words(w, i, (const char *const[]){"TryGetValue", "TryPeek", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { /* if(d.TryGetValue(k,out var z)){z.X=90;} */
      int z = closing(w, i + 1, w->n), v = z - 1, s = its_statement(w, i);
      if (z >= w->n || !sign(w, v, 'a') || !word_in(w, i + 2, v, "out")) continue;
      char *T = guess(w, v, v + 1), *V = word_at(w, v);
      if (!T) { char *D = guess(w, value_start(w, i - 1), i - 1); T = !D ? 0 : a_map(no_ask(D)) ? type_arg(no_ask(D), 1) : each_of(D); }
      if (!T || !eq(no_ask(T), S)) continue;
      int end = s < 0 ? w->n : closing(w, opens_at(w, s), w->n);
      bool changed = false;
      for (int q = z; q + 2 < end && !changed; q++) changed = same_word(w, q, V) && !of_it(w, q) && sign(w, q + 1, '.') && changes_after(w, q + 2);
      if (!changed) continue;
      if (s < 0 || !same_word(w, s, "if") || s + 2 != value_start(w, i - 1) || !sign(w, z + 1, ')') || !sign(w, z + 2, '{')) return 0;
      if (same_word(w, z + 3, V) && sign(w, z + 4, '=') && same_word(w, z + 5, V)) continue;
      cut_words(w, z + 3, z + 3, fmt("%s=%s%s;", V, V, flat_clone(V, shared, ns)));
    }
    for (int i = 1; i + 1 < w->n; i++) {
      bool found = false; /* xs.OrderBy(q=>q.X).First(): one that is in xs */
      if (sign(w, i, ')')) { int q = opens_at(w, i - 1); if (closing(w, q, w->n) != i) q = i - 1; found = sign(w, q, '(') && of_it(w, q - 1) && in_words(w, q - 1, (const char *const[]){"First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "SingleOrDefault", "ElementAt", "Peek", "Find", "FindLast", "MaxBy", "MinBy", "GetValueOrDefault", 0}); }
      if (!(sign(w, i, 'a') || sign(w, i, ']') || found) || !strchr(";,)}]:", w->w[i + 1].k)) continue;
      int a = sign(w, i, 'a') && !sign(w, i - 1, '.') ? i : value_start(w, i + 1), p = a - 1;
      if (a < 1 || !sign(w, a, 'a') || same_word(w, a, "new") || (a > k - 2 && a <= o && !record)) continue;
      bool stored = (sign(w, p, '=') && !(p && strchr("=!<>+-*/", w->w[p - 1].k))) || pair(w, p - 1, "=>") || strchr("{[?:,", w->w[p].k) || in_words(w, p, (const char *const[]){"return", 0}) || (sign(w, p, '(') && ((sign(w, p - 1, 'a') && !in_words(w, p - 1, no_)) || sign(w, p - 1, '>')));
      if (!stored || (sign(w, p, '[') && (sign(w, p - 1, 'a') || sign(w, p - 1, ']') || sign(w, p - 1, ')')))) continue;
      if (strchr("(,", w->w[p].k)) { /* (a,b)=>..  (a,b)=(b,a): these are names that get a value */
        int z = i + 1;
        while (sign(w, z, ',')) z = next_comma(w, z + 1, w->n);
        if (sign(w, z, ')') && sign(w, z + 1, '=')) continue;
      }
      if (sign(w, i + 1, ':') && a == i && strchr("(,", w->w[p].k)) continue; /* f(a:left) */
      if (sign(w, p, ',') && a == i && !sign(w, opens_at(w, i), '(')) { int s = its_statement(w, i), n = s < 0 ? -1 : type_end(w, s, w->n); if (n > s && sign(w, n, 'a') && n < i && strchr(",=;", w->w[n + 1].k)) continue; } /* S a,b; */
      char *T = same_word(w, i, "this") && a == i ? (i > o && i < c ? S : 0) : guess(w, a, i + 1);
      if (!T || !eq(T, S)) continue;
      cut_words(w, i + 1, i + 1, flat_clone(part(w, a, i + 1), shared, ns));
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool struct_of_c(Words *w, int k) { /* struct Q{public int X;}, and not one of Fractal */
  int o = find_sign(w, k, w->n, '{'), c = closing(w, o, w->n);
  if (k < 1 || !same_word(w, k - 1, "struct") || c >= w->n || sign(w, k + 1, '(') || find_sign(w, k, w->n, ';') < o) return false; /* record struct Q(int X); */
  bool sharp = false, made = false, given = false;
  char *S = word_at(w, k);
  for (int q = 0; q + 1 < w->n; q++) {
    if (sign(w, q, '"') && w->s[w->w[q].from] == '$') for (const char *t = word_at(w, q), *is = fmt("%s(", S); (t = strstr(t, is)); t += strlen(is)) if (!name_sign(t[-1]) && t[-1] != '.' && t[strlen(is)] != ')') given = true;
    if (q > o && q < c && same_word(w, q, "public")) sharp = true;
    if (same_word(w, q, S) && sign(w, q + 1, '(') && !of_it(w, q)) { int z = closing(w, q + 1, w->n) + 1; if (q > o && q < c && !same_word(w, q - 1, "new") && (sign(w, z, '{') || sign(w, z, ':') || pair(w, z, "=>"))) made = true; else if (!sign(w, q + 2, ')')) given = true; }
  }
  return sharp && (made || !given); /* P(1,"a") without a constructor: it was a record */
}
static char *struct_zeros(Words *w) { /* struct Q{public int X;} has X=0 of itself, and class Body{public Q At;} has a Q of itself */
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) if (sign(w, i, 'a') && sign(w, i + 1, 'a') && sign(w, i + 2, ';') && strchr("{};", w->w[i - 1].k)) { /* Q q;q.X=1; */
    int in = opens_at(w, i), at = sign(w, in - 1, ')') || same_word(w, in - 1, "else") ? class_named(w, word_at(w, i)) : -1;
    if (at > 0 && struct_of_c(w, at)) cut_words(w, i + 2, i + 2, fmt("=new %s()", word_at(w, i)));
  }
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "new") && sign(w, i + 1, 'a') && sign(w, i + 2, '[')) { /* new Q[3]: no null in it */
    int z = closing(w, i + 2, w->n), at = z < w->n && z > i + 3 ? class_named(w, word_at(w, i + 1)) : -1;
    if (at < 0 || !struct_of_c(w, at) || sign(w, z + 1, '{') || sign(w, z + 1, '[')) continue;
    int m = next_comma(w, i + 3, z);
    if (m < z) { /* new Cell[2,3]: the loop behind it fills it */
      int s = its_statement(w, i), e = z + 1;
      if (next_comma(w, m + 1, z) < z || !sign(w, e, ';') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || s < 0 || bare_place(w, s) || (e + 2 < w->n && same_word(w, e + 1, "for") && anywhere(w, e + 1, statement_end(w, e + 1, w->n), "new"))) continue;
      int in = opens_at(w, s);
      if (!sign(w, in - 1, ')')) { /* a field: F[,] cells=new F[2,3]; */
        int h = header_start(w, in);
        char *Q = word_at(w, i + 1), *by = fmt("%sTable", Q);
        if (!(word_in(w, h, in, "class") || word_in(w, h, in, "struct"))) continue;
        int there = 0;
        for (int k = 1; k + 1 < w->n && !there; k++) if (same_word(w, k, by) && sign(w, k - 1, ']') && sign(w, k + 1, '(')) there = k;
        cut_words(w, i, z + 1, fmt("%s.%s(%s)", class_around(w, there ? there : i), by, part(w, i + 3, z)));
        if (!there) cut_words(w, in + 1, in + 1, fmt("public static %s[,] %s(int rows,int columns){var made=new %s[rows,columns];for(int row=0;row<rows;row++)for(int column=0;column<columns;column++)made[row,column]=new %s();return made;}", Q, by, Q, Q));
        return with_habits(w->s);
      }
      char *r = free_name(w, "row"), *c = free_name(w, "column");
      cut_words(w, e + 1, e + 1, fmt("for(int %s=0;%s<%s;%s++)for(int %s=0;%s<%s;%s++)%s[%s,%s]=new %s();", r, r, part(w, i + 3, m), r, c, c, part(w, m + 1, z), c, word_at(w, i - 2), r, c, word_at(w, i + 1)));
      continue;
    }
    cut_words(w, i, z + 1, fmt("Enumerable.Range(0,%s).Select(each=>new %s()).ToArray()", part(w, i + 3, z), word_at(w, i + 1)));
    i = z;
  }
  for (int k = 1; k + 2 < w->n; k++) {
    bool is = struct_of_c(w, k);
    if (!is && !(same_word(w, k - 1, "class") && sign(w, k, 'a'))) continue;
    int o = find_sign(w, k, w->n, '{'), c = closing(w, o, w->n);
    if (c >= w->n || find_sign(w, k, w->n, ';') < o) continue;
    for (int q = o + 1; q < c; q++) {
      if (strchr("({[", w->w[q].k)) { q = closing(w, q, c); continue; }
      if (sign(w, q, '=')) { q = find_sign(w, q, c, ';'); continue; }
      if (!sign(w, q, 'a') || !(sign(w, q + 1, ';') || sign(w, q + 1, '{')) || !sign(w, q - 1, 'a')) continue;
      int s = its_statement(w, q), z = sign(w, q + 1, '{') ? closing(w, q + 1, c) : q;
      if (s < 0 || s >= q || word_in(w, s, q, "readonly") || word_in(w, s, q, "static") || word_in(w, s, q, "event") || word_in(w, s, q, "required") || in_words(w, q - 1, (const char *const[]){"class", "struct", "interface", "enum", "get", 0})) continue;
      if (z > q && (sign(w, z + 1, '=') || !anywhere(w, q + 1, z, "get") || sign(w, z - 1, '}') || !(anywhere(w, q + 1, z, "set") || anywhere(w, q + 1, z, "init")))) { q = z; continue; }
      char *T = word_at(w, q - 1), *zero = 0;
      int at = class_named(w, T);
      if (at > 0 && struct_of_c(w, at) && at != k) zero = fmt("new %s()", T);
      else if (is && !(at > 0 && !same_word(w, at - 1, "enum")) && !eq(T, "string") && !eq(T, "object")) zero = default_of(w, T);
      if (zero && !eq(zero, "null")) cut_words(w, z + 1, z + 1, fmt("=%s%s", zero, z > q ? ";" : ""));
      q = z;
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *comparers(Words *w) { /* class ByAge:IComparer<P>{public int Compare(P a,P b)...} with xs.Sort(new ByAge()) or xs.OrderBy(x=>x,new ByAge()): the function is called with the two */
  for (int k = 0; k + 6 < w->n; k++) if (same_word(w, k, "class") && sign(w, k + 1, 'a')) {
    int o = find_sign(w, k, w->n, '{'), h = k;
    while (h < o && !same_word(w, h, "IComparer")) h++;
    if (h >= o || !sign(w, h + 1, '<') || !anywhere(w, o, closing(w, o, w->n), "Compare")) continue;
    char *K = word_at(w, k + 1);
    int t = type_end(w, h, w->n);
    char *T = part(w, h + 2, t - 1);
    bool left = false;
    for (int i = 1; i + 2 < w->n; i++) {
      if (!in_words(w, i, (const char *const[]){"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Sort", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
      int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = m < c ? m + 1 : i + 2, s = its_statement(w, i);
      bool sort = same_word(w, i, "Sort");
      if (a >= c || (m >= c && !sort)) continue;
      bool made = same_word(w, a, "new") && same_word(w, a + 1, K);
      if (!made) { char *G = plain_path(w, a, c) ? guess(w, a, c) : 0; if (!G || !(eq(no_ask(G), K) || eq(no_ask(G), fmt("IComparer<%s>", T)))) continue; }
      if (s < 0 || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", 0})) { left = true; continue; }
      char *by = made ? free_name(w, "order") : part(w, a, c), *x = free_name(w, "one"), *y = free_name(w, "two");
      nhabits = 0;
      if (made) cut_words(w, s, s, fmt("var %s=%s;", by, part(w, a, c)));
      cut_words(w, a, c, fmt(sort ? "(%s,%s)=>%s.Compare(%s,%s)" : fmt("Comparer<%s>.Create((%%s,%%s)=>%%s.Compare(%%s,%%s))", T), x, y, by, x, y));
      return with_habits(w->s);
    }
    if (left) continue;
    bool more = sign(w, t, ',');
    nhabits = 0;
    cut_words(w, more ? h : h - 1, more ? t + 1 : t, "");
    for (int i = 1; i + 4 < w->n; i++) if (i != h && same_word(w, i, "IComparer") && sign(w, i + 1, '<') && eq(part(w, i + 2, type_end(w, i, w->n) - 1), T)) cut_words(w, i, type_end(w, i, w->n), K); /* the only one for T */
    for (int i = 1; i + 1 < w->n; i++) if (i != k && same_word(w, i, "class") && i > h && word_in(w, i, find_sign(w, i, w->n, '{'), "IComparer")) return 0;
    return with_habits(w->s);
  }
  return 0;
}
static char *plain_forms(Words *w) { /* int[] Keys={}; x.ToString("R",CultureInfo.InvariantCulture)  {x:R} */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (sign(w, i, '=') && sign(w, i + 1, '{') && sign(w, i + 2, '}') && sign(w, i - 1, 'a') && sign(w, i - 2, ']') && sign(w, i - 3, '[') && sign(w, i - 4, 'a')) cut_words(w, i + 1, i + 3, fmt("new %s[0]", word_at(w, i - 4)));
    if (in_words(w, i, (const char *const[]){"null", "default", 0}) && sign(w, i + 1, '!') && !sign(w, i + 2, '=')) cut_words(w, i + 1, i + 2, ""); /* null!; */
    if (same_word(w, i, "ToString") && of_it(w, i) && sign(w, i + 1, '(') && same_word(w, i + 2, "\"R\"")) {
      int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
      char *T = a < 0 ? 0 : guess(w, a, i - 1);
      if (c < w->n && T && (eq(T, "double") || eq(T, "float"))) cut_words(w, i + 2, c, "");
    }
  }
  char *signs = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    if (same_word(w, i, "class") && sign(w, i + 1, 'a') && sign(w, i + 2, ';')) cut_words(w, i + 2, i + 3, "{}"); /* abstract class Expr; */
    if (!same_word(w, i, "Math") || !sign(w, i + 1, '.') || !same_word(w, i + 2, "Sign") || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n);
    bool plain = c < w->n;
    for (int k = i + 4; k < c; k++) plain &= strchr("a.0,-+*[]", w->w[k].k) != 0;
    if (plain || c >= w->n) continue; /* Math.Sign(a.CompareTo(b)): it is asked for only once */
    char *T = guess(w, i + 4, c);
    if (T && (eq(T, "decimal") || eq(T, "BigInteger") || eq(T, "TimeSpan"))) continue;
    if (!signs) signs = free_name(w, "Signs");
    cut_words(w, i, i + 3, fmt("%s.Of", signs));
  }
  if (signs) return fmt("%s\nstatic class %s{public static int Of(double x){return x<0?-1:x>0?1:0;}}", with_habits(w->s), signs);
  return nhabits ? with_habits(w->s) : 0;
}
static char *switch_parts(Words *w) { /* var (dr,dc)=dir switch{'n'=>(-1,0),_=>(0,1)};: var dr=dir switch{'n'=>-1,_=>0};var dc=dir switch{'n'=>0,_=>1}; */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || of_it(w, i)) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), o = s, n = 0;
    if (c >= w->n || !sign(w, c + 1, ';') || s < 0 || bare_place(w, s)) continue;
    bool var_ = same_word(w, s, "var");
    if (var_) o++;
    if (!sign(w, o, '(')) continue;
    int z = closing(w, o, w->n), v = z + 2, from[32], arrow[32], to[32], na = 0;
    if (!sign(w, z + 1, '=') || pair(w, z + 1, "==") || v >= i) continue;
    for (int a = o + 1; a < z; a = comma_between(w, a, z) + 1) n++;
    bool well = n > 1 && n < 9, one = plain_path(w, v, i);
    for (int a = i + 2; a < c && well; na++) {
      int k = a, e;
      while (k < c && !pair(w, k, "=>")) { if (strchr("([{", w->w[k].k)) k = closing(w, k, c); k++; }
      e = next_comma(w, k + 2, c);
      if (na == 32 || k >= c) { well = false; break; }
      for (int q = a; q < k; q++) if (pair(w, q, "++") || pair(w, q, "--") || (same_word(w, q, "when") && find_sign(w, q, k, '(') < k)) well = false;
      from[na] = a, arrow[na] = k, to[na] = e;
      if (!same_word(w, k + 2, "throw")) {
        int parts = 0;
        if (!sign(w, k + 2, '(') || closing(w, k + 2, e) != e - 1) well = false;
        else for (int q = k + 3; q < e - 1; q = next_comma(w, q, e - 1) + 1) parts++;
        if (parts != n) well = false;
      }
      a = e + 1;
    }
    if (!well || !na) continue;
    Buf b = {0}, after = {0};
    put(&b, ""); put(&after, "");
    char *of = one ? part(w, v, i) : free_name(w, "asked");
    if (!one) put(&b, fmt("var %s=%s;", of, part(w, v, i)));
    for (int m = 0, a = o + 1; m < n; m++) {
      int e = comma_between(w, a, z);
      bool named = !var_ && e - a > 1 && type_end(w, a, e) == e - 1 && sign(w, e - 1, 'a') && !sign(w, e - 2, '.');
      char *it = var_ ? fmt("var %s", word_at(w, a)) : part(w, a, e);
      if (e == a + 1 && same_word(w, a, "_")) { a = e + 1; continue; } /* nobody wants it. what it works out has no part in the rest */
      if (!var_ && !named) { char *mid = free_name(w, fmt("part%d", m + 1)); put(&after, fmt("%s=%s;", it, mid)); it = fmt("var %s", mid); }
      put(&b, fmt("%s=%s switch{", it, of));
      for (int q = 0; q < na; q++) {
        put(&b, fmt("%s%s=>", q ? "," : "", part(w, from[q], arrow[q])));
        if (same_word(w, arrow[q] + 2, "throw")) { put(&b, part(w, arrow[q] + 2, to[q])); continue; }
        int x = arrow[q] + 3;
        for (int k = 0; k < m; k++) x = next_comma(w, x, to[q] - 1) + 1;
        put(&b, part(w, x, next_comma(w, x, to[q] - 1)));
      }
      put(&b, "};");
      a = e + 1;
    }
    nhabits = 0;
    cut_words(w, s, c + 2, fmt("%s%s", b.p, after.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *places_first(Words *w) { /* xs.Select((x,i)=>(x,i)).Where(p=>p.x.N==n).Select(p=>p.i): Enumerable.Range(0,xs.Count).Where(p=>xs[p].N==n).Select(p=>p). no tuple is needed */
  for (int i = 2; i + 12 < w->n; i++) {
    if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, '(') || !sign(w, i + 3, 'a') || !sign(w, i + 4, ',') || !sign(w, i + 5, 'a') || !sign(w, i + 6, ')') || !pair(w, i + 7, "=>") || !sign(w, i + 9, '(') || !same_word(w, i + 10, word_at(w, i + 3)) || !sign(w, i + 11, ',') || !same_word(w, i + 12, word_at(w, i + 5)) || !sign(w, i + 13, ')') || !sign(w, i + 14, ')')) continue;
    int a = value_start(w, i - 1), k = i + 15;
    char *X = word_at(w, i + 3), *I = word_at(w, i + 5), *T;
    if (a < 0 || !plain_path(w, a, i - 1) || !(T = guess(w, a, i - 1)) || !(has_front(no_ask(T), "List<") || strchr(T, '['))) continue;
    char *xs = part(w, a, i - 1);
    bool done = false, well = true;
    nhabits = 0;
    while (well && !done && sign(w, k, '.') && sign(w, k + 1, 'a') && sign(w, k + 2, '(')) {
      int c = closing(w, k + 2, w->n), f = k + 3;
      char *m = word_at(w, k + 1), *p = word_at(w, f);
      if (c >= w->n) { well = false; break; }
      if (f == c) { done = eq(m, "Any") || eq(m, "Count"); if (!done) well = false; break; }
      if (!sign(w, f, 'a') || !pair(w, f + 1, "=>")) { well = eq(m, "Take") || eq(m, "Skip"); k = c + 1; continue; }
      for (int q = f + 3; q < c && well; q++) {
        if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && strstr(word_at(w, q), p)) well = false;
        if (!same_word(w, q, p) || of_it(w, q)) continue;
        if (sign(w, q + 1, '.') && same_word(w, q + 2, X)) cut_words(w, q, q + 3, fmt("%s[%s]", xs, p));
        else if (sign(w, q + 1, '.') && same_word(w, q + 2, I)) cut_words(w, q, q + 3, p);
        else well = false;
      }
      done = in_words(w, k + 1, (const char *const[]){"Select", "Any", "All", "Count", "Sum", "Min", "Max", "SelectMany", 0});
      if (!done) well &= in_words(w, k + 1, (const char *const[]){"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "TakeWhile", "SkipWhile", 0});
      k = c + 1;
    }
    if (!well || !done) continue;
    cut_words(w, a, i + 15, fmt("Enumerable.Range(0,%s.%s)", xs, strchr(T, '[') && !has_front(no_ask(T), "List<") ? "Length" : "Count"));
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_behind(Words *w) { /* if(a&&x is int n&&n>1){...}, where x is int?: int? n=x;if(a&&n!=null&&n.Value>1){...} */
  for (int i = 4; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !sign(w, i + 1, 'a') || !sign(w, i + 2, 'a') || in_words(w, i + 1, (const char *const[]){"not", "null", "var", 0}) || in_words(w, i + 2, (const char *const[]){"and", "or", "when", 0})) continue;
    int a = value_start(w, i), s = its_statement(w, i);
    if (a < 1 || s < 0 || !same_word(w, s, "if") || !plain_path(w, a, i) || !pair(w, a - 2, "&&")) continue;
    char *T = guess(w, a, i), *V = word_at(w, i + 1), *N = word_at(w, i + 2), *P = part(w, a, i);
    if (!T || eq(T, no_ask(T)) || !eq(no_ask(T), V) || !a_value(w, V)) continue;
    int c = closing(w, s + 1, w->n), e = statement_end(w, s, w->n), z = statement_end(w, c + 1, w->n);
    if (i > c || e <= s || z <= c) continue;
    bool one = a + 1 == i, wrap = bare_place(w, s), changed = false;
    while (same_word(w, e, "else")) { int x = statement_end(w, e + 1, w->n); if (x <= e) break; e = x; }
    for (int k = i; k < z; k++) changed |= sign(w, k, 'a') && changes_after(w, k) && (same_word(w, k, word_at(w, i - 1)) || same_word(w, k, word_at(w, a)));
    if (!one && changed) continue;
    char *use = fmt("%s.Value", one ? N : P);
    nhabits = 0;
    if (one) cut_words(w, s, s, fmt("%s%s %s=%s;", wrap ? "{" : "", T, N, P));
    cut_words(w, a, i + 3, fmt("%s!=null", one ? N : P));
    for (int k = i + 3; k < z; k++) {
      if (same_word(w, k, N) && !of_it(w, k) && !(sign(w, k + 1, ':') && strchr("(,{", w->w[k - 1].k))) cut_words(w, k, k + 1, use);
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = named_anew(word_at(w, k), N, use); if (!eq(t, word_at(w, k))) cut_words(w, k, k + 1, t); }
    }
    if (one && wrap) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *like_a_class(Words *w) { /* TableRef Table(){...} of a parser, where there is a class Table: t=TableOf(); */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int q = 0; q < n; q++) {
    char *N = word_at(w, f[q].name), *C = f[q].maker ? 0 : class_around(w, f[q].name);
    int k = C && isupper((unsigned char)*N) ? class_named(w, N) : -1;
    if (k < 0 || eq(C, N)) continue;
    char *to = free_name(w, fmt("%sOf", N));
    bool well = true;
    nhabits = 0;
    int others = 0;
    for (int j = 0; j < n; j++) others += !f[j].maker && same_word(w, f[j].name, N) && class_around(w, f[j].name) && !eq(class_around(w, f[j].name), C) && !eq(class_around(w, f[j].name), N);
    for (int i = 1; i + 1 < w->n && !others; i++) others += same_word(w, i, N) && sign(w, i + 1, '(') && class_around(w, i) && !eq(class_around(w, i), N) && !eq(class_around(w, i), C) && (shuts_type(w, i - 1) || (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"new", "return", "await", "in", "is", "case", "not", "and", "or", "else", "when", "throw", "record", "struct", "class", 0})));
    if (others) { /* Circle(Circle c) of an interface and of every visitor: all of them get the same name */
      for (int i = 1; i + 1 < w->n && well; i++) {
        if (!same_word(w, i, N)) continue;
        if (!sign(w, i + 1, '(')) { char *T = of_it(w, i) && value_start(w, i - 1) >= 0 ? guess(w, value_start(w, i - 1), i - 1) : 0; for (int j = 0; j < n && T; j++) if (same_word(w, f[j].name, N) && class_around(w, f[j].name) && eq(no_ask(T), class_around(w, f[j].name))) well = false; continue; }
        if (in_words(w, i - 1, (const char *const[]){"new", "is", "case", "not", "or", "record", "struct", "class", 0}) || i == k) continue;
        char *in = class_around(w, i);
        bool defines = false, there = false;
        for (int j = 0; j < n; j++) {
          defines |= f[j].name == i;
          there |= in && !f[j].maker && same_word(w, f[j].name, N) && class_around(w, f[j].name) && eq(class_around(w, f[j].name), in);
        }
        if (in && eq(in, N) && !of_it(w, i)) continue; /* its constructor */
        bool told = shuts_type(w, i - 1) || (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "await", "in", "and", "else", "when", "throw", "public", "private", "internal", "protected", "static", 0})); /* of an interface */
        if (defines || of_it(w, i) || there || told) cut_words(w, i, i + 1, to);
      }
      if (well && nhabits) return with_habits(w->s);
      well = true;
      nhabits = 0;
    }
    for (int i = 1; i + 1 < w->n && well; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$') for (const char *at = word_at(w, i), *of = fmt(".%s", N); (at = strstr(at, of)); at++) { /* $"{when.DayOfWeek,-9}": its () come later */
        const char *z = at + strlen(of);
        int v = (int)(at - word_at(w, i));
        if (name_sign(*z) || *z == '(') continue;
        while (v > 0 && (name_sign(word_at(w, i)[v - 1]) || word_at(w, i)[v - 1] == '.')) v--;
        char *R = slice(word_at(w, i), v, (int)(at - word_at(w, i))), *T = *R ? guess_text(w, i, R) : 0;
        if (!T || eq(no_ask(T), C)) well = false;
      }
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", N))) { /* $"{a.Shown(2)}" */
        char *t = word_at(w, i), *from = fmt("%s(", N), *at = t, *was = t;
        while (well && (at = strstr(at, from))) {
          int p = (int)(at - t), v = p - 1;
          if (p && name_sign(t[p - 1])) { at++; continue; }
          bool of = p && t[p - 1] == '.';
          while (of && v > 0 && (name_sign(t[v - 1]) || t[v - 1] == '.')) v--;
          char *R = of ? slice(t, v, p - 1) : 0, *T = !of ? class_around(w, i) : *R ? eq(R, C) ? C : guess_text(w, i, R) : 0;
          if (!T) well = false;
          else if (eq(no_ask(T), C)) { t = fmt("%s%s%s", slice(t, 0, p), to, at + strlen(N)); at = t + p + strlen(to); }
          else at++;
        }
        if (well && t != was) cut_words(w, i, i + 1, t);
        continue;
      }
      if (same_word(w, i, N) && of_it(w, i) && !sign(w, i + 1, '(')) { /* a property that is a function already where it is defined: its uses come later */
        int v = value_start(w, i - 1);
        char *T = v < 0 ? 0 : guess(w, v, i - 1);
        if (!T || eq(no_ask(T), C)) well = false;
      }
      if (!same_word(w, i, N) || !sign(w, i + 1, '(') || same_word(w, i - 1, "new") || i == k) continue;
      if (i == f[q].name) { cut_words(w, i, i + 1, to); continue; }
      bool defines = false;
      for (int j = 0; j < n; j++) defines |= f[j].name == i;
      if (defines) continue; /* Table(string name){...}: its constructor, or one of another class */
      if (!of_it(w, i) || same_word(w, i - 2, "this")) { if (class_around(w, i) && eq(class_around(w, i), C)) cut_words(w, i, i + 1, to); continue; }
      int v = value_start(w, i - 1);
      char *T = v < 0 ? 0 : v + 2 == i && same_word(w, v, C) ? C : guess(w, v, i - 1);
      if (!T) well = false;
      else if (eq(no_ask(T), C)) cut_words(w, i, i + 1, to);
    }
    if (well && nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *by_a_function(Words *w) { /* vs.GroupBy(KeyOf): vs.GroupBy(each=>KeyOf(each)) */
  static Thrower f[400];
  int n = -1;
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"GroupBy", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "DistinctBy", "MaxBy", "MinBy", "SelectMany", "ToLookup", "ToDictionary", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n);
    for (int a = i + 2; a < c;) {
      int e = next_comma(w, a, c), many = 0;
      if (plain_path(w, a, e)) {
        if (n < 0) n = functions_of(w, f, 400);
        for (int q = 0; q < n; q++) many += same_word(w, f[q].name, word_at(w, e - 1)) && comma_between(w, f[q].o + 1, f[q].c) == f[q].c && f[q].c > f[q].o + 1;
        if (many) { char *x = free_name(w, "each_"); cut_words(w, a, e, fmt("%s=>%s(%s)", x, part(w, a, e), x)); }
      }
      a = e + 1;
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *null_keys(Words *w) { /* ts.OrderBy(t=>t.Due), where Due is DateOnly?: null comes first. ts.OrderBy(t=>t.Due!=null).ThenBy(t=>t.Due??new DateOnly(1,1,1)) */
  nhabits = 0;
  for (int i = 2; i + 6 < w->n; i++) {
    static const char *const by[] = {"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", 0};
    if (!in_words(w, i, by) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n);
    if (c >= w->n || !plain_path(w, i + 5, c) || c == i + 6) continue;
    char *T = guess(w, i + 5, c), *x = word_at(w, i + 2), *key = part(w, i + 5, c), *zero;
    if (!T || eq(T, no_ask(T))) continue;
    zero = eq(T, "string?") ? "\"\"" : default_of(w, no_ask(T));
    if (!zero || eq(zero, "null")) continue;
    bool down = strstr(word_at(w, i), "Descending") != 0;
    cut_words(w, i, c + 1, fmt("%s(%s=>%s!=null).ThenBy%s(%s=>%s??%s)", word_at(w, i), x, key, down ? "Descending" : "", x, key, zero));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *escaped_texts(Words *w) { /* Regex.Escape(word): a function of its own */
  nhabits = 0;
  if (class_named(w, "Escapes") >= 0 || class_named(w, "Regex") >= 0) return 0;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "Regex") && !of_it(w, i) && sign(w, i + 1, '.') && same_word(w, i + 2, "Escape") && sign(w, i + 3, '(')) cut_words(w, i, i + 3, "Escapes.SafePattern");
  if (!nhabits) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, "static class Escapes{public static string SafePattern(string text){string made=\"\";foreach(char c in text){if(c=='\\n'){made+=\"\\\\n\";}else if(c=='\\t'){made+=\"\\\\t\";}else if(c=='\\r'){made+=\"\\\\r\";}else{if(\"\\\\*+?|{[()^$.# \".Contains(c)){made+=\"\\\\\";}made+=c;}}return made;}}\n");
  return with_habits(w->s);
}
static char *by_value[600]; /* the records and structs of the program, by their names: a record can be a class later on */
static int nby_value;
static bool is_by_value(const char *N) { for (int i = 0; i < nby_value; i++) if (eq(by_value[i], N)) return true; return false; }
static char *object_records[300]; /* record P(int X), and not record struct: where there is none, it is null */
static int nobject_records;
static bool is_object_record(const char *N) { for (int i = 0; i < nobject_records; i++) if (eq(object_records[i], N)) return true; return false; }
static bool a_tuple(const char *N) { if (!strncmp(N, "Made", 4) && isdigit((unsigned char)N[4])) return true; for (int k = 0; k < ntuples; k++) if (eq(tuples_[k].name, N)) return true; return false; }
static void note_values(Words *w) {
  for (int i = 0; i + 1 < w->n; i++) {
    if (same_word(w, i, "record") && !of_it(w, i) && !same_word(w, i + 1, "struct")) { int k = i + 1 + same_word(w, i + 1, "class"); if (sign(w, k, 'a') && strchr("(;:{", w->w[k + 1].k) && nobject_records < 300 && !is_object_record(word_at(w, k)) && !a_tuple(word_at(w, k))) object_records[nobject_records++] = fmt("%s", word_at(w, k)); }
    if (same_word(w, i, "class") && sign(w, i + 1, 'a') && !of_it(w, i) && nby_value < 600 && !is_by_value(word_at(w, i + 1))) { /* a class that says itself when two are the same */
      int o = find_sign(w, i, w->n, '{'), c = closing(w, o, w->n);
      if (anywhere(w, o, c, "Equals") || anywhere(w, o, c, "own__equals")) for (int m = o; m < c; m++) if ((same_word(w, m, "Equals") || same_word(w, m, "own__equals")) && same_word(w, m - 1, "bool") && sign(w, m + 1, '(')) { by_value[nby_value++] = fmt("%s", word_at(w, i + 1)); break; }
    }
    if (!in_words(w, i, (const char *const[]){"record", "struct", "enum", "interface", 0}) || of_it(w, i)) continue;
    int k = i + 1 + in_words(w, i + 1, (const char *const[]){"class", "struct", 0});
    if (sign(w, k, 'a') && nby_value < 600 && !is_by_value(word_at(w, k))) by_value[nby_value++] = fmt("%s", word_at(w, k));
  }
}
static char *class_of_it(Words *w, char *T) { /* the class of T whose objects are the same only when they are one: not a record, none with an == or an Equals of its own. of a class that comes from another it is the first one */
  if (!T || !*(T = no_ask(T))) return 0;
  for (int turn = 0; turn < 20; turn++) {
    int k = class_named(w, T);
    if (k < 1 || !same_word(w, k - 1, "class") || is_by_value(T)) return 0;
    int o = find_sign(w, k, w->n, '{'), c = closing(w, o, w->n), up = -1;
    for (int m = header_start(w, o); m < k; m++) if (same_word(w, m, "static")) return 0;
    for (int m = o; m < c; m++) if (same_word(w, m, "operator") || same_word(w, m, "Equals") || same_word(w, m, "own__equals")) return 0;
    for (int m = k + 1; m < o && up < 0; m++) if ((sign(w, m, ':') || sign(w, m, ',')) && sign(w, m + 1, 'a')) { int q = class_named(w, word_at(w, m + 1)); if (q > 0 && same_word(w, q - 1, "class")) up = q; }
    if (sign(w, k + 1, '<')) return 0;
    if (up < 0) return word_at(w, k);
    T = word_at(w, up);
  }
  return 0;
}
static char *same_objects(Words *w) { /* a==b of two objects of a class: is it one object? == of Fractal looks at what is in them. a mark in a that can be seen in b says it */
  char *of[60];
  int n = 0;
  nhabits = 0;
#define MEANS(C) do { bool in_ = false; for (int q_ = 0; q_ < n; q_++) in_ |= eq(of[q_], C); if (!in_ && n < 60) of[n++] = (C); } while (0)
  for (int i = 1; i + 2 < w->n; i++) {
    bool not = pair(w, i, "!=");
    if (not || pair(w, i, "==")) {
      if (same_word(w, i + 2, "null") || same_word(w, i - 1, "null") || same_word(w, i + 2, "default") || strchr("0\"'", w->w[i + 2].k) || strchr("0\"'", w->w[i - 1].k) || same_word(w, i - 1, "operator")) continue;
      int a = value_start(w, i), b = value_end(w, i + 2, w->n);
      if (a < 0 || b <= i + 2) continue;
      char *l = same_word(w, a, "this") && a + 1 == i ? class_around(w, i) : guess(w, a, i), *r = same_word(w, i + 2, "this") && b == i + 3 ? class_around(w, i) : guess(w, i + 2, b), *C = class_of_it(w, l);
      if (!C) C = class_of_it(w, r);
      if (!C || (l && r && !class_of_it(w, l) != !class_of_it(w, r))) continue;
      MEANS(C);
      cut_words(w, a, b, fmt("%s%s.IsSame(%s,%s)", not ? "!" : "", C, part(w, a, i), part(w, i + 2, b)));
      i = b - 1;
      continue;
    }
    if (same_word(w, i, "ReferenceEquals") && sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n), m = comma_between(w, i + 2, c), a = sign(w, i - 1, '.') && in_words(w, i - 2, (const char *const[]){"object", "Object", 0}) ? i - 2 : i;
      char *C = m < c ? class_of_it(w, guess(w, i + 2, m)) : 0;
      if (!C && m < c) C = class_of_it(w, guess(w, m + 1, c));
      if (!C) continue;
      MEANS(C);
      cut_words(w, a, i + 1, fmt("%s.IsSame", C));
      continue;
    }
    static const char *const its[] = {"Contains", "IndexOf", "Remove", 0};
    if (!in_words(w, i, its) || !sign(w, i - 1, '.') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), s = value_start(w, i - 1);
    if (s < 0 || c == i + 2 || comma_between(w, i + 2, c) < c) continue;
    char *T = guess(w, s, i - 1);
    if (!T || !(has_front(no_ask(T), "List<") || strstr(T, "[]"))) continue;
    char *C = class_of_it(w, each_of(no_ask(T))), *x = free_name(w, "one_");
    if (!C) continue;
    MEANS(C);
    bool path = sign(w, i + 3, ')') || plain_path(w, i + 2, c), list = has_front(no_ask(T), "List<");
    if (same_word(w, i, "Remove")) cut_words(w, s, c + 1, fmt("%s.IsTaken(%s,%s)", C, part(w, s, i - 1), part(w, i + 2, c)));
    else if (!path && list) cut_words(w, s, c + 1, fmt(same_word(w, i, "Contains") ? "(%s.WhereIs(%s,%s)>=0)" : "%s.WhereIs(%s,%s)", C, part(w, s, i - 1), part(w, i + 2, c)));
    else if (path) cut_words(w, i, c, fmt("%s(%s=>%s.IsSame(%s,%s)", same_word(w, i, "Contains") ? "Any" : "FindIndex", x, C, x, part(w, i + 2, c)));
    else continue;
    i = c;
  }
  if (!nhabits) return 0;
  for (int q = 0; q < n; q++) {
    int k = class_named(w, of[q]), o = find_sign(w, k, w->n, '{');
    bool takes = false, looks = false;
    int c = closing(w, o, w->n);
    for (int h = 0; h < nhabits; h++) if (habits_[h].text) { takes |= strstr(habits_[h].text, fmt("%s.IsTaken(", of[q])) != 0; looks |= strstr(habits_[h].text, fmt("%s.WhereIs(", of[q])) != 0; }
    takes &= !anywhere(w, o, c, "IsTaken");
    looks &= !anywhere(w, o, c, "WhereIs");
    char *more = fmt("%s%s", takes ? fmt("public static bool IsTaken(List<%s> all,%s? it){for(int i=0;i<all.Count;i++){if(IsSame(all[i],it)){all.RemoveAt(i);return true;}}return false;}", of[q], of[q]) : "",
      looks ? fmt("public static int WhereIs(List<%s> all,%s? it){for(int i=0;i<all.Count;i++){if(IsSame(all[i],it))return i;}return -1;}", of[q], of[q]) : "");
    if (anywhere(w, o, c, "IsMarked")) { if (*more) cut_words(w, o + 1, o + 1, more); continue; }
    cut_words(w, o + 1, o + 1, fmt("public bool IsMarked=false;public static bool IsSame(%s? a,%s? b){if(a is null||b is null)return a is null&&b is null;a.IsMarked=true;bool same=b.IsMarked;a.IsMarked=false;return same;}%s", of[q], of[q], more));
  }
  return with_habits(w->s);
}
typedef struct { int at, type, name, end; bool state, shown, given; } Part_; /* one member of a record: public int Z{get;set;}=5; */
static int body_parts(Words *w, int o, int c, Part_ *p, int most) { /* -1: not clear */
  int n = 0;
  for (int i = o + 1; i < c;) {
    if (sign(w, i, ';')) { i++; continue; }
    Part_ it = {.at = i};
    bool open = false, fixed = false;
    while (in_words(w, i, (const char *const[]){"public", "private", "protected", "internal", "static", "const", "readonly", "required", "override", "virtual", "abstract", "sealed", "new", 0})) { open |= same_word(w, i, "public"); fixed |= same_word(w, i, "static") || same_word(w, i, "const"); i++; }
    if (!sign(w, i, 'a') && !sign(w, i, '(')) return -1;
    it.type = i;
    int t = type_end(w, i, c);
    if (t <= i && sign(w, i, '(')) t = closing(w, i, c) + 1;
    if (t <= i) return -1;
    t += sign(w, t, '?');
    if (sign(w, t, '[') && sign(w, t + 1, ']')) t += 2;
    it.name = t;
    int k = t + 1;
    if (sign(w, t, '(')) { it.name = i; k = t; } /* a constructor */
    else if (!sign(w, t, 'a')) return -1;
    if (sign(w, k, '(') || sign(w, k, '<') || same_word(w, i, "operator") || same_word(w, t, "operator")) { /* a function */
      while (k < c && !sign(w, k, '{') && !sign(w, k, ';') && !pair(w, k, "=>")) k = sign(w, k, '(') ? closing(w, k, c) + 1 : k + 1;
      it.end = sign(w, k, '{') ? closing(w, k, c) + 1 : find_sign(w, k, c, ';') + 1;
    } else if (sign(w, k, '{')) {
      int z = closing(w, k, c), g = k + 1;
      while (in_words(w, g, (const char *const[]){"private", "protected", "internal", 0})) g++;
      it.state = !fixed && same_word(w, g, "get") && sign(w, g + 1, ';');
      it.shown = open && !fixed;
      it.end = sign(w, z + 1, '=') ? find_sign(w, z, c, ';') + 1 : z + 1;
    } else if (pair(w, k, "=>")) { it.shown = open && !fixed; it.end = find_sign(w, k, c, ';') + 1; }
    else if (sign(w, k, ';') || sign(w, k, '=')) { it.state = !fixed; it.shown = open && !fixed; it.end = find_sign(w, k, c, ';') + 1; }
    else return -1;
    if (it.end <= it.at || it.end > c || n == most) return -1;
    p[n++] = it;
    i = it.end;
  }
  return n;
}
static char *type_shown(Words *w, char *T) { /* what C# writes for a value of T: 0, the value itself. the name of the type, for a list and for an object without a ToString */
  static const char *const its[][2] = {{"string", "System.String"}, {"int", "System.Int32"}, {"long", "System.Int64"}, {"double", "System.Double"}, {"bool", "System.Boolean"}, {"char", "System.Char"}, {"decimal", "System.Decimal"}, {"List", "System.Collections.Generic.List`1"}, {"HashSet", "System.Collections.Generic.HashSet`1"}, {"Queue", "System.Collections.Generic.Queue`1"}, {"Stack", "System.Collections.Generic.Stack`1"}, {"Dictionary", "System.Collections.Generic.Dictionary`2"}};
  T = close_up(no_ask(T));
  bool of = strchr(T, '<') || strstr(T, "[]");
  int k = of ? -1 : class_named(w, T);
  if (!of) {
    if (k < 1 || !same_word(w, k - 1, "class") || is_by_value(T)) return 0;
    int o = find_sign(w, k, w->n, '{');
    return anywhere(w, o, closing(w, o, w->n), "ToString") ? 0 : T;
  }
  Buf b = {0};
  put(&b, "");
  for (char *c = T; *c;) {
    if (!name_sign(*c)) { put(&b, fmt("%c", *c == '<' ? '[' : *c == '>' ? ']' : *c)); c++; continue; }
    char *e = c;
    while (name_sign(*e)) e++;
    char *one = slice(c, 0, (int)(e - c));
    for (size_t q = 0; q < sizeof its / sizeof *its; q++) if (eq(one, its[q][0])) { one = (char *)its[q][1]; break; }
    put(&b, one);
    c = e;
  }
  return b.p;
}
static char *grown_records(Words *w) { /* record City(string Name){public List<double> Amounts{get;}=new();}  record P{public int X{get;init;}}: a class with a constructor, a ToString and what with{...} needs */
  static Part_ p[200];
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record") || of_it(w, i) || same_word(w, i + 1, "struct")) continue;
    int k = i + 1 + same_word(w, i + 1, "class"), z = sign(w, k + 1, '(') ? closing(w, k + 1, w->n) : k, o = z + 1;
    char *R = word_at(w, k);
    if (!sign(w, k, 'a') || sign(w, k + 1, '<')) continue;
    bool family = false;
    if (sign(w, o, ':')) for (; o < w->n && !strchr("{;", w->w[o].k); o++) if (sign(w, o + 1, 'a') && strchr(":,", w->w[o].k)) { int q = class_named(w, word_at(w, o + 1)); family |= q < 1 || !same_word(w, q - 1, "interface"); }
    if (!sign(w, o, '{') || family) continue;
    for (int q = 0; q + 4 < w->n && !family; q++) {
      family |= in_words(w, q, (const char *const[]){"class", "record", 0}) && (sign(w, q + 2, ':') || (sign(w, q + 2, '(') && sign(w, closing(w, q + 2, w->n) + 1, ':'))) && same_word(w, (sign(w, q + 2, ':') ? q + 2 : closing(w, q + 2, w->n) + 1) + 1, R);
      family |= same_word(w, q, R) && sign(w, q + 1, '(') && in_words(w, q - 1, (const char *const[]){"is", "case", "not", "or", 0});
    }
    if (family) continue;
    int c = closing(w, o, w->n), n = body_parts(w, o, c, p, 200);
    bool more = z == k, own = false, told = false;
    if (n < 0) continue;
    for (int q = 0; q < n; q++) { more |= p[q].state; own |= p[q].name == p[q].type && same_word(w, p[q].name, R); told |= same_word(w, p[q].name, "ToString"); }
    if (!more || (own && z > k)) continue;
    nhabits = 0;
    Buf fields = {0}, sets = {0}, shown = {0}, all = {0}, copies = {0}, ways = {0};
    put(&fields, ""); put(&sets, ""); put(&shown, ""); put(&all, ""); put(&copies, ""); put(&ways, "");
    char *names[200], *types[200];
    int many = 0;
#define SHOW(N, T) do { char *as_ = type_shown(w, T); put(&shown, as_ ? fmt("%s%s = %s", shown.n ? ", " : "", N, as_) : fmt("%s%s = {%s}", shown.n ? ", " : "", N, N)); } while (0)
    bool well = true;
    if (z > k) for (int a = k + 2; a < z && well;) {
      int e = comma_between(w, a, z), t = type_end(w, a, e);
      t += sign(w, t, '?');
      if (t <= a || !sign(w, t, 'a')) { well = false; break; }
      char *N = word_at(w, t), *T = part(w, a, t);
      bool there = false;
      for (int q = 0; q < n; q++) there |= p[q].state && same_word(w, p[q].name, N);
      put(&all, fmt("%s%s", all.n ? "," : "", N));
      if (!there) { put(&fields, fmt("public %s %s;", T, N)); put(&sets, fmt("this.%s=%s;", N, N)); SHOW(N, T); if (many < 200) { names[many] = N; types[many++] = T; } }
      a = e + 1;
    }
    for (int q = 0; q < n && well; q++) {
      char *N = word_at(w, p[q].name), *T = part(w, p[q].type, p[q].name);
      if (p[q].shown) SHOW(N, T);
      if (!p[q].state) continue;
      if (many < 200) { names[many] = N; types[many++] = T; }
      put(&copies, fmt("made.%s=this.%s;", N, N));
      int at = p[q].name + 1, y = sign(w, at, '{') ? closing(w, at, c) + 1 : at;
      char *first = sign(w, y, '=') ? part(w, y + 1, p[q].end - 1) : 0;
      if (first && z > k) { /* it may use what the record is made of */
        bool uses = false;
        for (int a = k + 2; a < z; a = comma_between(w, a, z) + 1) { int e = comma_between(w, a, z), t = type_end(w, a, e); t += sign(w, t, '?'); for (int m = y + 1; m < p[q].end; m++) uses |= same_word(w, m, word_at(w, t)) || (sign(w, m, '"') && strstr(word_at(w, m), fmt("{%s", word_at(w, t)))); }
        if (uses) { put(&sets, fmt("this.%s=%s;", N, first)); first = 0; }
      }
      if (sign(w, at, '{') || sign(w, y, '=')) cut_words(w, at, p[q].end, first ? fmt("=%s;", first) : ";");
    }
    if (!well) continue;
    char *seen[60];
    int nseen = 0;
    for (int q = 1; q + 2 < w->n && well; q++) if (same_word(w, q, "with") && sign(w, q + 1, '{')) {
      int b = value_start(w, q), e = closing(w, q + 1, w->n);
      char *T = b < 0 ? 0 : same_word(w, b, "this") ? class_around(w, q) : guess(w, b, q);
      if (!T) { well = false; break; }
      if (!eq(no_ask(T), R)) continue;
      Buf N = {0}, ps = {0}, vs = {0}, st = {0};
      put(&N, "With"); put(&ps, ""); put(&vs, ""); put(&st, "");
      for (int a = q + 2; a < e && well; a = next_comma(w, a, e) + 1) {
        int y = -1;
        for (int m = 0; m < many; m++) if (same_word(w, a, names[m])) y = m;
        if (y < 0 || !sign(w, a + 1, '=')) { well = false; break; }
        put(&N, names[y]);
        put(&ps, fmt("%s%s %s_", ps.n ? "," : "", types[y], names[y]));
        put(&vs, fmt("%s%s", vs.n ? "," : "", part(w, a + 2, next_comma(w, a, e))));
        put(&st, fmt("made.%s=%s_;", names[y], names[y]));
      }
      bool there = false;
      for (int m = 0; m < nseen; m++) there |= eq(seen[m], N.p);
      if (!there && nseen < 60) { seen[nseen++] = N.p; put(&ways, fmt("public %s %s(%s){var made=new %s(%s);%s%sreturn made;}", R, N.p, ps.p, R, all.p, copies.p, st.p)); }
      cut_words(w, b, e + 1, fmt("%s.%s(%s)", part(w, b, q), N.p, vs.p));
      q = e;
    }
    if (!well || (own && nseen)) continue;
    cut_words(w, i, z + 1, fmt("class %s", R));
    cut_words(w, o + 1, o + 1, fmt("%s%s%s%s", fields.p, z > k ? fmt("public %s(%s){%s}", R, part(w, k + 2, z), sets.p) : "", told ? "" : fmt("public override string ToString()=>$\"%s {{ %s }}\";", R, shown.p), ways.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *type_name_of(const char *T) { /* List<Person>?: ListPersonOr, a part of a name */
  Buf b = {0};
  put(&b, "");
  bool big = true;
  for (const char *c = T; *c; c++) {
    if (*c == '?') put(&b, "Or");
    else if (*c == '[') put(&b, "All");
    if (!name_sign(*c)) { big = true; continue; }
    put(&b, fmt("%c", big ? toupper((unsigned char)*c) : *c));
    big = false;
  }
  return b.p;
}
static bool keyed_by(Words *w, char *T, bool *map, char **K, char **V) { /* HashSet<Node>  Dictionary<Node,int>, where Node is a class without an Equals */
  if (!T) return false;
  T = no_ask(T);
  *map = has_front(T, "Dictionary<") || has_front(T, "IDictionary<") || has_front(T, "IReadOnlyDictionary<");
  if (!*map && !has_front(T, "HashSet<") && !has_front(T, "ISet<") && !has_front(T, "IReadOnlySet<")) return false;
  *K = no_ask(type_arg(T, 0));
  *V = *map ? type_arg(T, 1) : "";
  if (!*K || !*V || !class_of_it(w, *K)) return false;
  bool m;
  char *k, *v;
  Words x = words_of(fmt("%s", *V)); /* one in it comes first */
  for (int i = 0; i + 1 < x.n; i++) if (sign(&x, i, 'a') && sign(&x, i + 1, '<')) { int e = whole_type(&x, i, x.n); if (e > i + 1 && keyed_by(w, close_up(part(&x, i, e)), &m, &k, &v)) return false; }
  return true;
}
static char *objects_as_keys(Words *w) { /* a Dictionary and a HashSet look at which object the key is, not at what is in it. every object knows its places in them */
  static char *made[200]; /* the types that are written already */
  static int nmade;
  char *T = 0, *K = 0, *V = 0, *N = 0;
  bool map = false;
  for (int i = 0; i + 3 < w->n && !T; i++) {
    if (sign(w, i, 'a') && sign(w, i + 1, '<') && !of_it(w, i)) { int e = whole_type(w, i, w->n); if (e > i + 1 && keyed_by(w, close_up(part(w, i, e)), &map, &K, &V)) T = fmt("%s", map ? "Dictionary" : "HashSet"); }
    else if (in_words(w, i, (const char *const[]){"Distinct", "ToHashSet", 0}) && sign(w, i - 1, '.') && sign(w, i + 1, '(') && sign(w, i + 2, ')')) { int s = value_start(w, i - 1); char *E = s < 0 ? 0 : each_of(no_ask(guess(w, s, i - 1))); if (E && class_of_it(w, E)) { K = no_ask(E); V = ""; T = "HashSet"; } }
  }
  for (int q = 0; q < nmade && !T; q++) { /* uses whose type came out later */
    int k = class_named(w, made[q]);
    if (k < 0) continue;
    T = "";
    break;
  }
  if (!T) return 0;
  nhabits = 0;
  if (*T) {
    N = fmt("%s%s%s", map ? "MapOf" : "SetOf", K, map ? type_name_of(V) : "");
    K = fmt("%s", K);
    V = fmt("%s", V);
    bool there = false;
    for (int q = 0; q < nmade; q++) there |= eq(made[q], N);
    if (!there && nmade < 200) made[nmade++] = N;
  }
  static const char *const set_ways[][2] = {{"Add", "PutIn"}, {"Contains", "Holds"}, {"Remove", "TakeOut"}, {"Clear", "MakeEmpty"}, {0, 0}};
  static const char *const map_ways[][2] = {{"Add", "PutNew"}, {"TryAdd", "PutFirst"}, {"ContainsKey", "HasKey"}, {"Remove", "TakeOut"}, {"Clear", "MakeEmpty"}, {"TryGetValue", "TryAt"}, {"GetValueOrDefault", "AtOr"}, {0, 0}};
  for (int i = 0; i + 1 < w->n; i++) {
    bool m;
    char *k, *v;
    if (*T && sign(w, i, 'a') && sign(w, i + 1, '<') && !of_it(w, i)) { /* the type, and what is made of it */
      int e = whole_type(w, i, w->n);
      if (e <= i + 1 || !keyed_by(w, close_up(part(w, i, e)), &m, &k, &v) || m != map || !eq(k, K) || !eq(close_up(v), close_up(V))) continue;
      if (!same_word(w, i - 1, "new")) { cut_words(w, i, e, N); i = e - 1; continue; }
      int c = sign(w, e, '(') ? closing(w, e, w->n) : e - 1, z = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : c;
      if (sign(w, e, '[')) continue;
      char *from = c > e + 1 && !same_word(w, e + 1, "ReferenceEqualityComparer") && !sign(w, e + 1, '0') ? part(w, e + 1, c) : 0;
      if (z == c) { cut_words(w, i - 1, c + 1, from ? map ? fmt("%s.Again(%s)", N, from) : fmt("%s.From((%s).ToList())", N, from) : fmt("new %s()", N)); i = c; continue; }
      if (from) return 0;
      if (!map) { cut_words(w, i - 1, z + 1, fmt("%s.From(new List<%s>%s)", N, K, part(w, c + 1, z + 1))); i = z; continue; }
      Buf b = {0};
      put(&b, fmt("new %s()", N));
      for (int a = c + 2; a < z; a = next_comma(w, a, z) + 1) {
        int y = next_comma(w, a, z), q = closing(w, a, z), t = sign(w, a, '{') ? next_comma(w, a + 1, q) : 0;
        if (sign(w, a, '[') && sign(w, q + 1, '=')) put(&b, fmt(".With(%s,%s)", part(w, a + 1, q), part(w, q + 2, y)));
        else if (t && t < q) put(&b, fmt(".With(%s,%s)", part(w, a + 1, t), part(w, t + 1, q)));
        else return 0;
      }
      cut_words(w, i - 1, z + 1, b.p);
      i = z;
      continue;
    }
    if (same_word(w, i, "in") && i > 2) { /* foreach(var n in seen) */
      int o = i - 1;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && d-- == 0) break; }
      if (!same_word(w, o - 1, "foreach")) continue;
      int c = closing(w, o, w->n);
      char *E = guess(w, i + 1, c);
      bool ours = false;
      if (E) { E = no_ask(E); for (int q = 0; q < nmade; q++) ours |= eq(E, made[q]); if (*T && !ours && keyed_by(w, E, &m, &k, &v)) ours = m == map && eq(k, K) && eq(close_up(v), close_up(V)); }
      if (ours) cut_words(w, c, c, ".There()");
      continue;
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a')) continue;
    int s = value_start(w, i);
    if (s < 0) continue;
    if (!map && *T && in_words(w, i + 1, (const char *const[]){"Distinct", "ToHashSet", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, ')')) {
      char *E = guess(w, s, i);
      E = E ? each_of(no_ask(E)) : 0;
      if (E && eq(no_ask(E), K)) { cut_words(w, s, i + 4, fmt("%s.From((%s).ToList())%s", N, part(w, s, i), same_word(w, i + 1, "Distinct") ? ".There()" : "")); i += 3; }
      continue;
    }
    char *E = guess(w, s, i);
    if (!E) continue;
    E = no_ask(E);
    bool ours = false, its_map = map;
    for (int q = 0; q < nmade; q++) if (eq(E, made[q])) { ours = true; its_map = has_front(E, "MapOf"); }
    if (*T && !ours && keyed_by(w, E, &m, &k, &v)) ours = m == map && eq(k, K) && eq(close_up(v), close_up(V));
    if (!ours || in_words(w, i + 1, (const char *const[]){"There", "With", "PutIn", "Holds", "TakeOut", "MakeEmpty", "PutNew", "PutFirst", "HasKey", "TryAt", "AtOr", "TheKeys", "TheValues", "HowMany", "From", "Again", 0}) || has_front(word_at(w, i + 1), "TryAt") || strstr(word_at(w, i + 1), "item_at") || strstr(word_at(w, i + 1), "ItemAt")) continue;
    int its_class = class_named(w, E), its_body = its_class < 0 ? 0 : find_sign(w, its_class, w->n, '{');
    if (its_class >= 0 && anywhere(w, its_body, closing(w, its_body, w->n), word_at(w, i + 1)) && !in_words(w, i + 1, (const char *const[]){"Add", "Remove", "Count", "Contains", 0})) continue;
    const char *to = 0;
    if (!isupper((unsigned char)*word_at(w, i + 1))) continue; /* a name of ours, written small already */
    if (!in_words(w, i + 1, (const char *const[]){"Count", "Keys", "Values", 0})) { for (int q = 0; (its_map ? map_ways : set_ways)[q][0]; q++) if (same_word(w, i + 1, (its_map ? map_ways : set_ways)[q][0])) to = (its_map ? map_ways : set_ways)[q][1]; }
    else to = same_word(w, i + 1, "Count") ? "HowMany()" : its_map && same_word(w, i + 1, "Keys") ? "TheKeys()" : its_map && same_word(w, i + 1, "Values") ? "TheValues()" : 0;
    if (to && eq(to, "TryAt")) to = fmt("TryAt%s", *T && !has_front(E, "MapOf") ? N + 5 : E + 5); /* two functions of one name with an out are not taken */
    if (to) cut_words(w, i + 1, i + 2, (char *)to);
    else cut_words(w, i, i, ".There()");
  }
  if (!nhabits) return 0;
  if (!*T || class_named(w, N) >= 0) return with_habits(w->s);
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  Buf b = {0};
  put(&b, "");
  if (class_named(w, fmt("KeysOf%s", K)) < 0) {
    int k = class_named(w, K), o = find_sign(w, k, w->n, '{');
    cut_words(w, o + 1, o + 1, fmt("public List<PlaceOf%s>? InKeys;", K));
    put(&b, fmt("class PlaceOf%s{public KeysOf%s? Keys;public int At;}\n", K, K));
    put(&b, fmt("class KeysOf%s{public List<%s?> All=new List<%s?>();public List<int> Free=new List<int>();", K, K, K));
    put(&b, fmt("public int Find(%s? it){if(it is null||it.InKeys is null)return -1;for(int i=it.InKeys.Count-1;i>=0;i--){PlaceOf%s p=it.InKeys[i];if(p.Keys==this&&All[p.At]==it)return p.At;}return -1;}", K, K));
    put(&b, fmt("public int Put(%s it){int at=All.Count;if(Free.Count>0){at=Free[Free.Count-1];Free.RemoveAt(Free.Count-1);All[at]=it;}else{All.Add(it);}if(it.InKeys is null)it.InKeys=new List<PlaceOf%s>();it.InKeys.Add(new PlaceOf%s{Keys=this,At=at});return at;}", K, K, K));
    put(&b, fmt("public int Take(%s it){int at=Find(it);if(at<0)return -1;for(int i=0;i<it.InKeys.Count;i++){PlaceOf%s p=it.InKeys[i];if(p.Keys==this&&p.At==at){it.InKeys.RemoveAt(i);break;}}All[at]=null;Free.Add(at);return at;}", K, K));
    put(&b, fmt("public int Many(){return All.Count-Free.Count;}public List<%s> There(){List<%s> made=new List<%s>();foreach(var k in All){if(k!=null)made.Add(k);}return made;}}\n", K, K, K));
  }
  if (!map) {
    put(&b, fmt("class %s{public KeysOf%s Its=new KeysOf%s();public static %s From(List<%s> all){%s made=new %s();foreach(%s k in all){made.PutIn(k);}return made;}", N, K, K, N, K, N, N, K));
    put(&b, fmt("public bool PutIn(%s it){if(Its.Find(it)>=0)return false;Its.Put(it);return true;}public bool Holds(%s? it){return Its.Find(it)>=0;}public bool TakeOut(%s it){return Its.Take(it)>=0;}", K, K, K));
    put(&b, fmt("public int HowMany(){return Its.Many();}public void MakeEmpty(){Its=new KeysOf%s();}public List<%s> There(){return Its.There();}}\n", K, K));
  } else {
    char *zero = default_of(w, V);
    if (!zero) zero = "null";
    put(&b, fmt("record EachOf%s(%s Key,%s Value);\n", N + 5, K, V));
    put(&b, fmt("class %s{public KeysOf%s Its=new KeysOf%s();public List<%s> Held=new List<%s>();", N, K, K, V, V));
    put(&b, fmt("public static %s Again(%s all){%s made=new %s();foreach(%s k in all.TheKeys()){made[k]=all[k];}return made;}", N, N, N, N, K));
    put(&b, fmt("public %s this[%s k]{get{int at=Its.Find(k);if(at<0){Console.Error.WriteLine(\"Unhandled exception. System.Collections.Generic.KeyNotFoundException: The given key '%s' was not present in the dictionary.\");Environment.Exit(134);}return Held[at];}set{Store(k,value);}}", V, K, K));
    put(&b, fmt("public void Store(%s k,%s v){int at=Its.Find(k);if(at>=0){Held[at]=v;return;}at=Its.Put(k);if(at<Held.Count){Held[at]=v;}else{Held.Add(v);}}public %s With(%s k,%s v){Store(k,v);return this;}", K, V, N, K, V));
    put(&b, fmt("public void PutNew(%s k,%s v){if(Its.Find(k)>=0){Console.Error.WriteLine(\"Unhandled exception. System.ArgumentException: An item with the same key has already been added. Key: %s\");Environment.Exit(134);}Store(k,v);}", K, V, K));
    put(&b, fmt("public bool PutFirst(%s k,%s v){if(Its.Find(k)>=0)return false;Store(k,v);return true;}public bool HasKey(%s? k){return Its.Find(k)>=0;}public bool TakeOut(%s k){return Its.Take(k)>=0;}", K, V, K, K));
    put(&b, fmt("public bool TryAt%s(%s? k,out %s v){int at=Its.Find(k);if(at<0){v=%s;return false;}v=Held[at];return true;}public %s AtOr(%s? k,%s other=%s){int at=Its.Find(k);return at<0?other:Held[at];}", N + 5, K, V, zero, V, K, V, zero));
    put(&b, fmt("public int HowMany(){return Its.Many();}public void MakeEmpty(){Its=new KeysOf%s();}public List<%s> TheKeys(){return Its.There();}", K, K));
    put(&b, fmt("public List<%s> TheValues(){List<%s> made=new List<%s>();List<%s?> all=Its.All;for(int i=0;i<all.Count;i++){if(all[i]!=null)made.Add(Held[i]);}return made;}", V, V, V, K));
    put(&b, fmt("public List<EachOf%s> There(){List<EachOf%s> made=new List<EachOf%s>();List<%s?> all=Its.All;for(int i=0;i<all.Count;i++){var k=all[i];if(k!=null)made.Add(new EachOf%s(k,Held[i]));}return made;}}\n", N + 5, N + 5, N + 5, K, N + 5));
  }
  cut_words(w, top, top, b.p);
  return with_habits(w->s);
}
static char *more_shown(Words *w, int o, int c) { /* what the ToString of a record says behind its parentheses: , Area = {Area} */
  Part_ p[60];
  int n = body_parts(w, o, c, p, 60);
  Buf b = {0};
  put(&b, "");
  for (int q = 0; q < n; q++) if (p[q].shown) {
    char *N = word_at(w, p[q].name), *as_ = type_shown(w, part(w, p[q].type, p[q].name));
    put(&b, as_ ? fmt(", %s = %s", N, as_) : fmt(", %s = {%s}", N, N));
  }
  return b.p;
}
static char *outs_in_lambdas(Words *w) { /* xs.Any(x=>Known(x,out var m)&&m>1), where Known is a function of the program: x=>{return ...;}, and lambda_apart does the rest */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!pair(w, i, "=>") || sign(w, i + 2, '{')) continue;
    int o = i - 1;
    for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; }
    if (!sign(w, o, '(') || !sign(w, o - 1, 'a') || !of_it(w, o - 1)) continue; /* xs.Any(...) */
    int e = next_comma(w, i + 2, closing(w, o, w->n));
    bool own = false;
    for (int k = i + 2; k + 1 < e && !own; k++) {
      if (!sign(w, k, 'a') || !sign(w, k + 1, '(') || !word_in(w, k + 2, closing(w, k + 1, e), "out")) continue;
      for (int q = 1; q + 1 < w->n && !own; q++) if (same_word(w, q, word_at(w, k)) && same_word(w, q - 1, "bool") && sign(w, q + 1, '(')) own = true;
    }
    if (!own) continue;
    int c = closing(w, o, w->n);
    if (e != c) continue;
    char *behind = "";
    if (in_words(w, o - 1, (const char *const[]){"First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "SingleOrDefault", 0})) { char *way = fmt(".ToList().%s(", word_at(w, o - 1)); cut_words(w, o - 1, o, "Where"); behind = fmt(")%s", way); }
    else if (in_words(w, o - 1, (const char *const[]){"Any", "Count", 0})) { char *way = same_word(w, o - 1, "Any") ? ".ToList().Count>0" : ".ToList().Count"; if (sign(w, c + 1, '.')) continue; cut_words(w, o - 1, o, "Where"); cut_words(w, c + 1, c + 1, way); }
    else if (!in_words(w, o - 1, (const char *const[]){"Select", "Where", 0})) continue;
    cut_words(w, i + 2, i + 2, "{bool found=");
    cut_words(w, e, e, fmt(";return found;}%s", behind));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *things_in(Words *w, int a, int b) { /* the class, struct or record of what is in the list from a to b. 0: not known */
  char *T = guess(w, a, b), *E = T ? each_of(no_ask(T)) : 0;
  if (E && class_named(w, no_ask(E)) >= 0) return no_ask(E);
  if (b != a + 1 || !sign(w, a, 'a')) return 0;
  int d = told_before(w, a, word_at(w, a)), made = 0; /* var ys=somewhere.Select(x=>new Made(x,2)).ToList(); */
  if (d < 1 || !sign(w, d + 1, '=')) return 0;
  for (int k = d + 2, e = find_sign(w, d, w->n, ';'); k + 6 < e; k++) if (same_word(w, k, "Select") && sign(w, k + 1, '(') && pair(w, k + 3, "=>") && same_word(w, k + 5, "new") && sign(w, k + 6, 'a')) made = k + 6;
  return made && class_named(w, word_at(w, made)) >= 0 ? word_at(w, made) : 0;
}
static char *with_words(char *text, const char *more) { /* "bad" and more: "bad more"   Why(x): (Why(x))+" more" */
  size_t n = strlen(text);
  bool plain = (text[0] == '"' || (text[0] == '$' && text[1] == '"')) && n > 1 && text[n - 1] == '"' && strncmp(text, "\"\"\"", 3) && strncmp(text, "$\"\"\"", 4);
  if (plain) { Words x = words_of(fmt("%s", text)); plain = x.n == 1; }
  return plain ? fmt("%s%s\"", slice(text, 0, (int)n - 1), more) : fmt("(%s)+\"%s\"", text, more);
}
static char *exception_words(Words *w) { /* new ArgumentException("bad",nameof(n)): new ArgumentException("bad (Parameter 'n')"), which is the Message that C# gives it */
  if (anywhere(w, 0, w->n, "ParamName") || anywhere(w, 0, w->n, "ActualValue")) return 0;
  bool inner = anywhere(w, 0, w->n, "InnerException");
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i - 1, "new") || !sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    char *X = word_at(w, i);
    size_t l = strlen(X);
    if (l < 9 || strcmp(X + l - 9, "Exception") || class_named(w, X) >= 0) continue;
    int c = closing(w, i + 1, w->n), a = i + 2, m = next_comma(w, a, c), m2 = m < c ? next_comma(w, m + 1, c) : c;
    if (c >= w->n || a >= c) continue;
    bool null_ = eq(X, "ArgumentNullException"), range = eq(X, "ArgumentOutOfRangeException"), any = eq(X, "ArgumentException");
    if (null_ || range || any) {
      int p = any ? m + 1 : a, pe = any ? c : m; /* where the name of the parameter stands */
      if (any && (m >= c || m2 < c)) continue;
      char *name = pe == p + 1 && sign(w, p, '"') && word_at(w, p)[0] == '"' ? slice(word_at(w, p), 1, (int)strlen(word_at(w, p)) - 1) : same_word(w, p, "nameof") && sign(w, p + 1, '(') && closing(w, p + 1, pe) == pe - 1 ? word_at(w, pe - 2) : 0;
      if (!name || strstr(name, " (Parameter")) continue;
      if (!any && m >= c && !same_word(w, p, "nameof") && (strchr(name, ' ') || strchr(name, '.'))) continue; /* a message that is taken for a name: C# does it too, but then it says so */
      char *more = fmt(" (Parameter '%s')", name), *text;
      if (any) text = with_words(part(w, a, m), more);
      else if (m >= c) text = fmt("\"%s%s\"", null_ ? "Value cannot be null." : "Specified argument was out of the range of valid values.", more);
      else if (m2 >= c) text = with_words(part(w, m + 1, c), more);
      else text = fmt("%s+Environment.NewLine+$\"Actual value was {%s}.\"", with_words(part(w, m2 + 1, c), more), part(w, m + 1, m2));
      cut_words(w, a, c, text);
      i = c;
      continue;
    }
    if (!inner && m < c && m2 >= c && ((sign(w, m + 1, 'a') && m + 2 == c) || same_word(w, m + 1, "new"))) { cut_words(w, m, c, ""); i = c; } /* what it came from is never asked for */
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *text_ways(Words *w) { /* what C# does with a text as if it were a list of char, and Split with a number */
  static const char *const as_list[] = {"Distinct", "First", "Last", "FirstOrDefault", "LastOrDefault", "Skip", "Take", "SkipWhile", "TakeWhile", "Max", "Min", "Zip", "Reverse", "Append", "Prepend", "Chunk", "Single", "SequenceEqual", "SkipLast", "TakeLast", "ToHashSet", 0};
  bool split = false, any = false, full = false;
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (sign(w, i, '(') && same_word(w, i + 1, "char") && sign(w, i + 2, '.') && sign(w, i + 3, 'a') && has_front(word_at(w, i + 3), "Is") && sign(w, i + 4, ')') && in_words(w, i - 1, (const char *const[]){"Count", "Any", "All", "First", "FirstOrDefault", "Last", "SkipWhile", "TakeWhile", 0}) && of_it(w, i - 1)) {
      char *x = free_name(w, "letter_"); /* s.Count(char.IsUpper) */
      cut_words(w, i + 1, i + 4, fmt("%s=>char.%s(%s)", x, word_at(w, i + 3), x));
      i += 4;
      continue;
    }
    if (same_word(w, i, "string") && sign(w, i + 1, '.') && same_word(w, i + 2, "Compare") && sign(w, i + 3, '(')) { /* string.Compare(a,b,StringComparison.OrdinalIgnoreCase)  string.Compare(a,b,true) */
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), m2 = m < c ? next_comma(w, m + 1, c) : c;
      if (m2 >= c || next_comma(w, m2 + 1, c) < c) continue;
      bool ignore = same_word(w, c - 1, "OrdinalIgnoreCase") || same_word(w, c - 1, "InvariantCultureIgnoreCase") || (c == m2 + 2 && same_word(w, m2 + 1, "true")), same = same_word(w, c - 1, "Ordinal");
      if (ignore) cut_words(w, i, c + 1, fmt("string.CompareOrdinal((%s).ToUpperInvariant(),(%s).ToUpperInvariant())", part(w, i + 4, m), part(w, m + 1, m2)));
      else if (same) cut_words(w, i, c + 1, fmt("string.CompareOrdinal(%s,%s)", part(w, i + 4, m), part(w, m + 1, m2)));
      i = c;
      continue;
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    bool list = in_words(w, i + 1, as_list), cut = same_word(w, i + 1, "Split"), first = same_word(w, i + 1, "IndexOfAny"), order = same_word(w, i + 1, "CompareTo") && sign(w, i - 1, '"');
    if (!list && !cut && !first && !order) continue;
    int s = value_start(w, i), c = closing(w, i + 2, w->n);
    if (s < 0 || c >= w->n) continue;
    int m = next_comma(w, i + 3, c), m2 = m < c ? next_comma(w, m + 1, c) : c;
    if (cut && m < c && m2 >= c && c == m + 4 && same_word(w, m + 1, "StringSplitOptions") && same_word(w, m + 3, "TrimEntries")) { /* s.Split(';',StringSplitOptions.TrimEntries) */
      char *T = guess(w, s, i), *x = free_name(w, "part_");
      if (T && eq(no_ask(T), "string")) { cut_words(w, m, c + 1, fmt(").Select(%s=>%s.Trim()).ToArray()", x, x)); i = c; }
      continue;
    }
    if (cut && m < c && m2 >= c && sign(w, m2 - 1, 'a') && (sign(w, m + 4, '|') && ((same_word(w, m + 3, "RemoveEmptyEntries") && same_word(w, m + 7, "TrimEntries")) || (same_word(w, m + 3, "TrimEntries") && same_word(w, m + 7, "RemoveEmptyEntries"))))) { /* StringSplitOptions.RemoveEmptyEntries|StringSplitOptions.TrimEntries */
      char *T = guess(w, s, i), *x = free_name(w, "part_");
      if (T && eq(no_ask(T), "string") && m2 == m + 8) { cut_words(w, m, c + 1, fmt(").Select(%s=>%s.Trim()).Where(%s=>%s!=\"\").ToArray()", x, x, x, x)); i = c; }
      continue;
    }
    if (cut && (m >= c || sign(w, m + 1, '\'') || sign(w, m + 1, '"') || same_word(w, m + 1, "StringSplitOptions") || same_word(w, i + 3, "new") || sign(w, i + 3, '['))) continue;
    char *T = guess(w, s, i);
    if (!T || !eq(no_ask(T), "string")) continue;
    if (list) { cut_words(w, i, i, ".ToCharArray()"); continue; }
    if (order) { cut_words(w, s, c + 1, fmt("string.CompareOrdinal(%s,%s)", part(w, s, i), part(w, i + 3, c))); i = c; continue; }
    if (first) { if (m < c) continue; any = true; cut_words(w, s, c + 1, fmt("TextWaysAny.PlaceOfAny(%s,%s)", part(w, s, i), part(w, i + 3, c))); i = c; continue; }
    char *N = guess(w, m + 1, m2);
    bool trim = m2 < c && c == m2 + 4 && same_word(w, c - 1, "TrimEntries");
    if (N && eq(N, "int") && m2 < c && c == m2 + 4 && same_word(w, c - 1, "RemoveEmptyEntries")) {
      cut_words(w, s, c + 1, fmt("SplitFull.Into(%s,%s%s,%s)", part(w, s, i), sign(w, i + 3, '\'') ? "\"\"+" : "", part(w, i + 3, m), part(w, m + 1, m2)));
      full = true;
      i = c;
      continue;
    }
    if (!N || !eq(N, "int") || (m2 < c && !trim && !(c == m2 + 4 && same_word(w, c - 1, "None")))) continue;
    split = true;
    cut_words(w, s, c + 1, fmt("TextWaysSplit.SplitInto(%s,%s%s,%s,%s)", part(w, s, i), sign(w, i + 3, '\'') ? "\"\"+" : "", part(w, i + 3, m), part(w, m + 1, m2), trim ? "true" : "false"));
    i = c;
  }
  if (!nhabits) return 0;
  split &= !anywhere(w, 0, w->n, "SplitInto") && !anywhere(w, 0, w->n, "split_into");
  any &= !anywhere(w, 0, w->n, "PlaceOfAny") && !anywhere(w, 0, w->n, "place_of_any");
  full &= class_named(w, "SplitFull") < 0;
  if (split || any || full) {
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    cut_words(w, top, top, fmt("%s%s%s",
      full ? "static class SplitFull{public static string[] Into(string text,string at,int most){var made=new List<string>();string rest=text;while(made.Count+1<most){int k=rest.IndexOf(at);if(k<0)break;if(k>0)made.Add(rest.Substring(0,k));rest=rest.Substring(k+at.Length);}while(most>1&&rest.StartsWith(at))rest=rest.Substring(at.Length);if(rest!=\"\")made.Add(rest);return made.ToArray();}}\n" : "",
      split ? "static class TextWaysSplit{public static string[] SplitInto(string text,string at,int most,bool trim){var made=new List<string>();string rest=text;while(made.Count+1<most){int k=rest.IndexOf(at);if(k<0)break;made.Add(rest.Substring(0,k));rest=rest.Substring(k+at.Length);}made.Add(rest);if(trim){for(int i=0;i<made.Count;i++)made[i]=made[i].Trim();}return made.ToArray();}}\n" : "",
      any ? "static class TextWaysAny{public static int PlaceOfAny(string text,char[] any){for(int i=0;i<text.Length;i++){foreach(char c in any){if(text[i]==c)return i;}}return -1;}}\n" : ""));
  }
  return with_habits(w->s);
}
static char *no_bangs(Words *w) { /* n.Next!.V  f(x!)  $"{n.Next!.V}": the ! says nothing here */
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '!') && strchr("a)]", w->w[i - 1].k) && w->w[i - 1].to == w->w[i].from && strchr(".;),]}[?:", w->w[i + 1].k) && !in_words(w, i - 1, (const char *const[]){"return", "is", "not", "and", "or", "in", "case", 0})) { cut_words(w, i, i + 1, ""); continue; }
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strchr(word_at(w, i), '!') || strstr(word_at(w, i), "\"\"\"")) continue;
    char *t = word_at(w, i);
    Buf b = {0};
    put(&b, "");
    int deep = 0;
    bool any = false;
    for (char *c = t; *c; c++) {
      if (!deep && (c[0] == '{' || c[0] == '}') && c[1] == c[0]) { put_n(&b, c, 2); c++; continue; }
      if (*c == '{') deep++;
      if (*c == '}' && deep) deep--;
      if (deep && *c == '!' && c > t && (name_sign(c[-1]) || c[-1] == ')' || c[-1] == ']') && strchr(".[}),", c[1]) && c[1]) { any = true; continue; }
      put_n(&b, c, 1);
    }
    if (any) cut_words(w, i, i + 1, b.p);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool a_list(char *T) { return T && (has_front(no_ask(T), "List<") || has_front(no_ask(T), "IEnumerable<") || has_front(no_ask(T), "IList<") || has_front(no_ask(T), "IReadOnlyList<") || strstr(T, "[]")); }
static char *lambda_of(Words *w, int a, int b, const char *to) { /* x=>x.N*2 with another name for x: only what stands behind the =>. 0: it is not that plain */
  return sign(w, a, 'a') && pair(w, a + 1, "=>") && !sign(w, a + 3, '{') ? named_anew(part(w, a + 3, b), word_at(w, a), (char *)to) : 0;
}
static bool before_plain(Words *w, int s, int a);
static char *library_ways(Words *w) { /* ways of the library of C# that can be said with others of it: ns.Order() is ns.OrderBy(n=>n) */
  static const char *const plain[][2] = {{"Exists", "Any"}, {"TrueForAll", "All"}, {"Find", "FirstOrDefault"}, {"FindLast", "LastOrDefault"}, {0, 0}};
  static const char *const late[] = {"MaxBy", "MinBy", "TakeWhile", "SkipWhile", 0};
  static const char *const most[][2] = {{"byte.MaxValue", "255"}, {"byte.MinValue", "0"}, {"short.MaxValue", "32767"}, {"short.MinValue", "(-32768)"}, {"ushort.MaxValue", "65535"}, {"uint.MaxValue", "4294967295"}, {"double.Epsilon", "5E-324"}, {0, 0}};
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (same_word(w, i - 1, "new") && (in_words(w, i, (const char *const[]){"List", "Dictionary", "HashSet", "Queue", "Stack", 0}) ? sign(w, i + 1, '<') : same_word(w, i, "StringBuilder")) && class_named(w, word_at(w, i)) < 0) { /* new List<int>(10): how much room it takes at first */
      int o = same_word(w, i, "StringBuilder") ? i + 1 : whole_type(w, i, w->n), c = sign(w, o, '(') ? closing(w, o, w->n) : 0;
      if (c > o + 1 && next_comma(w, o + 1, c) >= c && !strchr(part(w, o + 1, c), '"')) { char *T = c == o + 2 && sign(w, o + 1, '0') ? "int" : guess(w, o + 1, c); if (T && eq(T, "int")) { cut_words(w, o + 1, c, ""); i = c; continue; } }
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a')) continue;
    if (sign(w, i - 1, '0') && sign(w, i + 2, '(')) { /* 4.IsEven(), a function of the program */
      bool own = false;
      for (int k = 1; k + 3 < w->n && !own; k++) own = same_word(w, k, word_at(w, i + 1)) && sign(w, k + 1, '(') && same_word(w, k + 2, "this");
      if (own) { cut_words(w, i - 1, i - 1, "("); cut_words(w, i, i, ")"); continue; }
    }
    if (sign(w, i - 1, 'a') && !sign(w, i - 2, '.')) {
      bool done = false;
      for (int k = 0; most[k][0] && !done; k++) if (eq(fmt("%s.%s", word_at(w, i - 1), word_at(w, i + 1)), most[k][0])) { cut_words(w, i - 1, i + 2, (char *)most[k][1]); done = true; }
      if (done) { i++; continue; }
      if (same_word(w, i - 1, "Enumerable") && same_word(w, i + 1, "Empty") && sign(w, i + 2, '<')) { int e = whole_type(w, i + 1, w->n); if (e > i + 2 && sign(w, e, '(')) { cut_words(w, i - 1, e, fmt("new List%s", part(w, i + 2, e))); i = e; continue; } }
      if (same_word(w, i - 1, "Array") && same_word(w, i + 1, "Empty") && sign(w, i + 2, '<')) { int e = whole_type(w, i + 1, w->n); if (e > i + 2 && sign(w, e, '(') && sign(w, e + 1, ')')) { cut_words(w, i - 1, e + 2, fmt("new %s[0]", part(w, i + 3, e - 1))); i = e + 1; continue; } }
      if (same_word(w, i - 1, "Math") && same_word(w, i + 1, "DivRem") && sign(w, i + 2, '(')) {
        int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c);
        if (m < c && next_comma(w, m + 1, c) >= c && !strchr(part(w, i + 3, c), '(')) { char *a = part(w, i + 3, m), *b = part(w, m + 1, c); cut_words(w, i - 1, c + 1, fmt("((%s)/(%s),(%s)%%(%s))", a, b, a, b)); i = c; continue; }
      }
      if (same_word(w, i - 1, "Math") && sign(w, i + 2, '(') && in_words(w, i + 1, (const char *const[]){"Sin", "Cos", "Tan", "Exp", 0})) { cut_words(w, i + 1, i + 2, same_word(w, i + 1, "Sin") ? "Sine" : same_word(w, i + 1, "Cos") ? "Cosine" : same_word(w, i + 1, "Tan") ? "Tangent" : "Exponential"); i++; continue; }
      if (same_word(w, i - 1, "Math") && same_word(w, i + 1, "Log") && sign(w, i + 2, '(')) { /* Math.Log(a,b) is Math.Log(a)/Math.Log(b) there as well */
        int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c);
        if (m < c) cut_words(w, i - 1, c + 1, fmt("(Math.Logarithm(%s)/Math.Logarithm(%s))", part(w, i + 3, m), part(w, m + 1, c)));
        else cut_words(w, i + 1, i + 2, "Logarithm");
        i = m < c ? c : i + 1;
        continue;
      }
      if (same_word(w, i - 1, "Interlocked") && (same_word(w, i + 1, "Increment") || same_word(w, i + 1, "Decrement")) && sign(w, i + 2, '(') && same_word(w, i + 3, "ref")) { int c = closing(w, i + 2, w->n); cut_words(w, i - 1, c + 1, fmt("%s%s", same_word(w, i + 1, "Increment") ? "++" : "--", part(w, i + 4, c))); i = c; continue; }
      if (same_word(w, i - 1, "Math") && same_word(w, i + 1, "Atan2")) { cut_words(w, i + 1, i + 2, "ArcTangent"); i++; continue; }
      if (same_word(w, i - 1, "Math") && same_word(w, i + 1, "Atan") && sign(w, i + 2, '(')) { int c = closing(w, i + 2, w->n); cut_words(w, i + 1, i + 2, "ArcTangent"); cut_words(w, c, c, ",1"); i++; continue; }
      if (same_word(w, i - 1, "Convert") && (same_word(w, i + 1, "ToString") || same_word(w, i + 1, "ToChar")) && sign(w, i + 2, '(')) {
        int c = closing(w, i + 2, w->n);
        char *T = next_comma(w, i + 3, c) >= c ? guess(w, i + 3, c) : 0;
        if (T && in_words(w, i + 1, (const char *const[]){"ToString", 0}) && (number_rank(T) || eq(T, "char") || eq(T, "string") || eq(T, "bool"))) { cut_words(w, i - 1, i + 2, ""); cut_words(w, c + 1, c + 1, ".ToString()"); i += 2; continue; }
        if (T && same_word(w, i + 1, "ToChar") && eq(T, "int")) { cut_words(w, i - 1, i + 2, "(char)"); i += 2; continue; }
      }
      if (same_word(w, i - 1, "Convert") && same_word(w, i + 1, "ToByte") && sign(w, i + 2, '(') && next_comma(w, i + 3, closing(w, i + 2, w->n)) < closing(w, i + 2, w->n)) { cut_words(w, i - 1, i + 2, "(byte)Convert.ToInt32"); i += 2; continue; }
      if (same_word(w, i - 1, "Convert") && same_word(w, i + 1, "ToInt32") && sign(w, i + 2, '(')) {
        int c = closing(w, i + 2, w->n);
        char *T = next_comma(w, i + 3, c) >= c ? guess(w, i + 3, c) : 0;
        if (T && (eq(T, "double") || eq(T, "float"))) { cut_words(w, i - 1, i + 2, "(int)Math.Round"); i += 2; continue; }
      }
    }
    if (!sign(w, i + 2, '(') || of_the_program(w, i + 1)) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c);
    if (c >= w->n) continue;
    if (c == i + 3 && (same_word(w, i + 1, "Order") || same_word(w, i + 1, "OrderDescending")) && !way_of_its(w, i)) { char *x = free_name(w, "it_"); cut_words(w, i + 1, c + 1, fmt("OrderBy%s(%s=>%s)", same_word(w, i + 1, "Order") ? "" : "Descending", x, x)); i = c; continue; }
    if (same_word(w, i + 1, "Average") && m >= c && c > i + 3 && sign(w, c + 1, ';') && value_start(w, i) == its_statement(w, i) + 3 && pair(w, i + 4, "=>")) { cut_words(w, i + 1, i + 2, "Select"); cut_words(w, c + 1, c + 1, ".Average()"); continue; }
    if (same_word(w, i + 1, "DistinctBy") && m >= c) { char *g = free_name(w, "first_"); cut_words(w, i + 1, c + 1, fmt("GroupBy(%s).Select(%s=>%s.First())", part(w, i + 3, c), g, g)); i = c; continue; }
    if (in_words(w, i + 1, late) && m >= c && pair(w, i + 4, "=>")) { /* two of them in one statement: var most_=xs.MaxBy(x=>x.A); in front of it */
      int at = its_statement(w, i), e = at < 0 ? 0 : statement_end(w, at, w->n), many = 0, a = value_start(w, i), z = a < 0 ? 0 : value_end(w, a, e);
      for (int k = at; at >= 0 && k < e; k++) many += in_words(w, k, late) && of_it(w, k);
      if (many < 2 || a <= at || z <= c || bare_place(w, at) || in_words(w, at, (const char *const[]){"while", "for", "foreach", "else", 0}) || !before_plain(w, at, a)) continue;
      char *x = free_name(w, "best_"), *V = part(w, a, z);
      nhabits = 0;
      cut_words(w, a, z, x);
      cut_words(w, at, at, fmt("var %s=%s;", x, V));
      return with_habits(w->s);
    }
    if (same_word(w, i + 1, "CountBy") && m >= c) { char *g = free_name(w, "same_"); cut_words(w, i + 1, c + 1, fmt("GroupBy(%s).ToDictionary(%s=>%s.Key,%s=>%s.Count())", part(w, i + 3, c), g, g, g, g)); i = c; continue; }
    if (same_word(w, i + 1, "Join") && m < c && !same_word(w, i - 1, "string") && !same_word(w, i - 1, "String")) { /* xs.Join(ys,x=>x.A,y=>y.B,(x,y)=>...) */
      int m2 = next_comma(w, m + 1, c), m3 = m2 < c ? next_comma(w, m2 + 1, c) : c;
      if (m3 >= c || !sign(w, m3 + 1, '(') || !sign(w, m3 + 3, ',') || !sign(w, m3 + 5, ')') || !pair(w, m3 + 6, "=>") || sign(w, m3 + 8, '{') || !plain_path(w, i + 3, m)) continue;
      char *x = word_at(w, m3 + 2), *y = word_at(w, m3 + 4), *kx = lambda_of(w, m + 1, m2, x), *ky = lambda_of(w, m2 + 1, m3, y);
      if (!kx || !ky) continue;
      cut_words(w, i + 1, c + 1, fmt("SelectMany(%s=>%s.Where(%s=>%s==%s).Select(%s=>%s))", x, part(w, i + 3, m), y, ky, kx, y, part(w, m3 + 8, c)));
      i = c;
      continue;
    }
    if (same_word(w, i + 1, "SelectMany") && m >= c && sign(w, i + 3, '(') && sign(w, i + 4, 'a') && sign(w, i + 5, ',') && sign(w, i + 6, 'a') && sign(w, i + 7, ')') && pair(w, i + 8, "=>") && !sign(w, i + 10, '{')) { /* rows.SelectMany((r,y)=>E): Enumerable.Range(0,rows.Length).SelectMany(y=>E of rows[y]) */
      int a = value_start(w, i);
      char *T = a < 0 ? 0 : guess(w, a, i);
      bool list = T && has_front(no_ask(T), "List<"), row = T && strstr(T, "[]");
      if (a < 0 || !plain_path(w, a, i) || !(list || row)) continue;
      char *X = part(w, a, i), *y = word_at(w, i + 6);
      cut_words(w, a, c + 1, fmt("Enumerable.Range(0,%s.%s).SelectMany(%s=>%s)", X, list ? "Count" : "Length", y, named_anew(part(w, i + 10, c), word_at(w, i + 4), fmt("%s[%s]", X, y))));
      i = c;
      continue;
    }
    if (same_word(w, i + 1, "SelectMany") && m < c && next_comma(w, m + 1, c) >= c && sign(w, i + 3, 'a') && pair(w, i + 4, "=>") && !sign(w, i + 6, '{') && sign(w, m + 1, '(') && sign(w, m + 3, ',') && sign(w, m + 5, ')') && pair(w, m + 6, "=>") && !sign(w, m + 8, '{')) { /* xs.SelectMany(x=>x.Ys,(x,y)=>E): xs.SelectMany(x=>x.Ys.Select(y=>E)) */
      char *B = named_anew(part(w, i + 6, m), word_at(w, i + 3), word_at(w, m + 2));
      cut_words(w, i + 3, c, fmt(value_end(w, i + 6, m) == m ? "%s=>%s.Select(%s=>%s)" : "%s=>(%s).Select(%s=>%s)", word_at(w, m + 2), B, word_at(w, m + 4), part(w, m + 8, c)));
      i = c;
      continue;
    }
    bool set = in_words(w, i + 1, (const char *const[]){"SetEquals", "Overlaps", "IsSubsetOf", "IsSupersetOf", 0});
    int way = -1;
    for (int k = 0; plain[k][0]; k++) if (same_word(w, i + 1, plain[k][0])) way = k;
    bool all = same_word(w, i + 1, "FindAll"), at = same_word(w, i + 1, "ElementAt"), or_ = same_word(w, i + 1, "ElementAtOrDefault");
    if ((!set && way < 0 && !all && !at && !or_) || m < c || c == i + 3) continue;
    int s = value_start(w, i);
    char *T = s < 0 ? 0 : guess(w, s, i);
    if (!T) continue;
    if (set) {
      if (!has_front(no_ask(T), "HashSet<") && !has_front(no_ask(T), "SortedSet<")) continue;
      bool made = same_word(w, i + 3, "new") && !strchr(part(w, i + 4, c), '(');
      if (!plain_path(w, i + 3, c) && !made) continue;
      char *A = part(w, s, i), *B = part(w, i + 3, c), *v = free_name(w, "one_");
      if (made) B = fmt("(%s)", B);
      cut_words(w, s, c + 1, same_word(w, i + 1, "Overlaps") ? fmt("%s.Any(%s=>%s.Contains(%s))", A, v, B, v) : same_word(w, i + 1, "IsSubsetOf") ? fmt("%s.All(%s=>%s.Contains(%s))", A, v, B, v)
        : same_word(w, i + 1, "IsSupersetOf") ? fmt("%s.All(%s=>%s.Contains(%s))", B, v, A, v) : fmt("(%s.All(%s=>%s.Contains(%s))&&%s.All(%s=>%s.Contains(%s)))", A, v, B, v, B, v, A, v));
      i = c;
      continue;
    }
    if (!a_list(T)) continue;
    if (way >= 0) { cut_words(w, i + 1, i + 2, (char *)plain[way][1]); continue; }
    if (all) { cut_words(w, i + 1, i + 2, "Where"); if (!(sign(w, c + 1, '.') && in_words(w, c + 2, (const char *const[]){"Select", "Where", "OrderBy", "OrderByDescending", "ToArray", "ToList", 0}))) cut_words(w, c + 1, c + 1, ".ToList()"); continue; }
    if (at) { bool list = !has_front(no_ask(T), "IEnumerable<"); cut_words(w, i, i + 3, list ? "[" : ".ToList()["); cut_words(w, c, c + 1, "]"); continue; }
    cut_words(w, i + 1, i + 2, "Skip");
    cut_words(w, c + 1, c + 1, ".FirstOrDefault()");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool first_asked(Words *w, int s, int a) { /* if(  if(!: nothing is worked out before a */
  return same_word(w, s, "if") && sign(w, s + 1, '(') && (a == s + 2 || (a == s + 3 && sign(w, s + 2, '!')));
}
static char *taking_out(Words *w) { /* while(q.TryDequeue(out var p)){...}: while(q.Count>0){var p=q.Dequeue();...}   if(d.Remove(k,out var v)): bool got_=d.TryGetValue(k,out var v);if(got_)d.Remove(k);if(got_) */
  static const char *const tries[][2] = {{"TryDequeue", "Dequeue"}, {"TryPop", "Pop"}, {"TryPeek", "Peek"}, {0, 0}};
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), a = value_start(w, i), way = -1, m = next_comma(w, i + 3, c);
    for (int k = 0; tries[k][0]; k++) if (same_word(w, i + 1, tries[k][0])) way = k;
    bool gone = same_word(w, i + 1, "Remove") && m < c && same_word(w, m + 1, "out");
    if ((way < 0 && !gone) || c >= w->n || a < 1 || !plain_path(w, a, i) || (way >= 0 && m < c)) continue;
    int o = gone ? m + 1 : i + 3, s = its_statement(w, i);
    if (!same_word(w, o, "out") || !sign(w, c - 1, 'a') || s < 0) continue;
    char *X = part(w, a, i), *p = word_at(w, c - 1), *T = guess(w, a, i), *K = gone ? part(w, i + 3, m) : 0;
    bool none = eq(p, "_") && c == o + 2, told = c > o + 2;
    if (!T || (gone ? !a_map(T) || (m != i + 4 && !plain_path(w, i + 3, m)) : !has_front(no_ask(T), "Queue<") && !has_front(no_ask(T), "Stack<") && !has_front(no_ask(T), "ConcurrentQueue<") && !has_front(no_ask(T), "ConcurrentStack<"))) continue;
    char *E = type_arg(no_ask(T), gone ? 1 : 0), *take = gone ? 0 : fmt("%s.%s()", X, tries[way][1]);
    if (!E) continue;
    if (none) p = free_name(w, "left_");
    bool alone = a == s && sign(w, c + 1, ';');
    if (way >= 0 && same_word(w, s, "while") && a == s + 2 && closing(w, s + 1, w->n) > c) { /* the condition may go on: while(q.TryDequeue(out var p)&&p>0) */
      int z = closing(w, s + 1, w->n);
      bool more = pair(w, c + 1, "&&");
      if ((!more && z != c + 1) || !told) continue;
      for (int k = c + 1; k < z; k++) if (pair(w, k, "||") || sign(w, k, '?')) more = false;
      if (!more && z != c + 1) continue;
      char *in = fmt("var %s=%s;%s", p, take, more ? fmt("if(!(%s))break;", part(w, c + 3, z)) : "");
      nhabits = 0;
      if (sign(w, z + 1, '{')) cut_words(w, z + 2, z + 2, in);
      else { int e = statement_end(w, z + 1, w->n); if (e >= w->n) continue; cut_words(w, z + 1, z + 1, fmt("{%s", in)); cut_words(w, e, e, "}"); }
      cut_words(w, a, z, fmt("%s.Count>0", X));
      return with_habits(w->s);
    }
    bool first = (same_word(w, s, "return") && a == s + 1) || (a == s + 3 && sign(w, s, 'a') && sign(w, s + 1, 'a') && sign(w, s + 2, '=')); /* bool eats=q.TryPeek(out var x)&&x==h; */
    if (bare_place(w, s) || !(alone || first || first_asked(w, s, a))) continue;
    char *got = free_name(w, "got_"), *before;
    if (gone) before = fmt("%sbool %s=%s.ContainsKey(%s);if(%s){%s=%s[%s];%s.Remove(%s);}", told || none ? fmt("%s %s=default(%s);", E, p, E) : fmt("%s=default(%s);", p, E), got, X, K, got, p, X, K, X, K);
    else before = fmt("%sbool %s=%s.Count>0;if(%s)%s=%s;", told || none ? fmt("%s %s=default(%s);", E, p, E) : "", got, X, got, p, take);
    nhabits = 0;
    if (alone) { cut_words(w, s, c + 2, before); return with_habits(w->s); }
    cut_words(w, a, c + 1, got);
    cut_words(w, s, s, before);
    return with_habits(w->s);
  }
  return 0;
}
static char *array_ways(Words *w) { /* Array.Clear(a,0,2);  Array.Resize(ref a,5);  b.AppendJoin(",",xs)  b.Length--; */
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    if (sign(w, i, '.') && same_word(w, i + 1, "AppendJoin") && sign(w, i + 2, '(')) { int c = closing(w, i + 2, w->n); cut_words(w, i + 1, i + 2, "Append"); cut_words(w, i + 3, i + 3, "string.Join("); cut_words(w, c, c, ")"); i += 2; continue; }
    if (sign(w, i, 'a') && !of_it(w, i) && sign(w, i + 1, '.') && same_word(w, i + 2, "Length") && ((pair(w, i + 3, "--") && sign(w, i + 5, ';')) || (pair(w, i + 3, "-=") && sign(w, i + 6, ';')))) {
      char *T = guess(w, i, i + 1), *x = word_at(w, i), *n = pair(w, i + 3, "--") ? "1" : word_at(w, i + 5);
      if (T && eq(no_ask(T), "StringBuilder")) { cut_words(w, i, i + (pair(w, i + 3, "--") ? 5 : 6), fmt("%s.Remove(%s.Length-%s,%s)", x, x, n, n)); i += 4; continue; }
    }
    if (!same_word(w, i, "Array") || of_it(w, i) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(')) continue;
    bool clear = same_word(w, i + 2, "Clear"), size = same_word(w, i + 2, "Resize") && same_word(w, i + 4, "ref");
    int c = closing(w, i + 3, w->n), a = i + 4 + size, m = next_comma(w, a, c), m2 = m < c ? next_comma(w, m + 1, c) : c;
    if ((!clear && !size) || c >= w->n || !sign(w, c + 1, ';') || its_statement(w, i) != i || !plain_path(w, a, m)) continue;
    char *A = part(w, a, m), *T = guess(w, a, m), *x = free_name(w, "at_");
    size_t l = T ? strlen(no_ask(T)) : 0;
    if (l < 3 || strcmp(no_ask(T) + l - 2, "[]")) continue;
    char *E = slice(no_ask(T), 0, (int)l - 2);
    if (strchr(E, '[')) continue;
    if (clear) {
      if (m < c && (m2 >= c || !plain_path(w, m + 1, m2)) && !(m2 == m + 2)) continue;
      char *from = m < c ? part(w, m + 1, m2) : "0", *to = m < c ? fmt("%s+%s", from, part(w, m2 + 1, c)) : fmt("%s.Length", A);
      cut_words(w, i, c + 2, fmt("{for(int %s=%s;%s<%s;%s++){%s[%s]=default(%s);}}", x, from, x, to, x, A, x, E));
    } else {
      if (m >= c || m2 < c) continue;
      char *was = free_name(w, "was_"), *n = free_name(w, "size_");
      cut_words(w, i, c + 2, fmt("{var %s=%s;int %s=%s;%s=new %s[%s];for(int %s=0;%s<%s.Length&&%s<%s;%s++){%s[%s]=%s[%s];}}", was, A, n, part(w, m + 1, c), A, E, n, x, x, was, x, n, x, A, x, was, x));
    }
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *angles_in_texts(Words *w) { /* $"{Math.Sin(a):F4}": the names of the angles where a text asks for them */
  static const char *const all[][2] = {{"Math.Sin(", "Math.Sine("}, {"Math.Cos(", "Math.Cosine("}, {"Math.Tan(", "Math.Tangent("}, {"Math.Exp(", "Math.Exponential("}, {"Math.Atan2(", "Math.ArcTangent("}, {"Math.Atan(", "Math.ArcTangent("}, {"Math.Log(", "Math.Logarithm("}, {0, 0}};
  for (int i = 0; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i);
    for (int k = 0; all[k][0]; k++) {
      char *at = strstr(t, all[k][0]);
      if (!at || (at > t && name_sign(at[-1]))) continue;
      int deep = 0, d = 0, comma = -1, o = (int)(at - t) + (int)strlen(all[k][0]), c = o;
      for (char *x = t; x < at; x++) deep += *x == '{' ? 1 : *x == '}' ? -1 : 0;
      for (; t[c] && !(d == 0 && t[c] == ')'); c++) { if (strchr("([", t[c])) d++; if (strchr(")]", t[c])) d--; if (d == 0 && t[c] == ',') comma = c; }
      if (deep < 1 || !t[c]) continue;
      char *front = slice(t, 0, (int)(at - t)), *in = slice(t, o, c), *made;
      if (eq(all[k][0], "Math.Log(") && comma >= 0) made = fmt("(Math.Logarithm(%s)/Math.Logarithm(%s))", slice(t, o, comma), slice(t, comma + 1, c));
      else made = fmt("%s%s%s)", all[k][1], in, eq(all[k][0], "Math.Atan(") ? ",1" : "");
      nhabits = 0;
      cut_words(w, i, i + 1, fmt("%s%s%s", front, made, t + c + 1));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *into_makers(Words *w, int cn, int o, int c, int z, int k, int s) { /* class C{...}, from o to c, has X=value; in it: X ends at z, the = is at k and the ; at s. it goes to the constructors, and there is one after that */
  char *C = word_at(w, cn), *line = 0, *X = word_at(w, z - 1);
  bool bare = same_word(w, k + 1, "new") && sign(w, k + 2, '(') && sign(w, k + 3, ')') && sign(w, k + 4, '{');
  if (sign(w, s - 1, '}') && (bare || (same_word(w, k + 1, "new") && in_words(w, k + 2, (const char *const[]){"Dictionary", "SortedDictionary", 0})))) { /* {["a"]=new T(1),...}: one after the other */
    int b = bare ? k + 2 : whole_type(w, k + 2, s), e = b;
    if (sign(w, e, '(')) e = closing(w, e, s) + 1;
    if (e > b && !sign(w, b + 1, ')')) b = 0; /* it has a comparer */
    if (b && sign(w, e, '{') && closing(w, e, w->n) == s - 1) {
      Buf all = {0};
      put(&all, fmt("%s=new %s();", X, bare ? "" : part(w, k + 2, b)));
      bool well = true;
      for (int a = e + 1; a < s - 1 && well;) {
        int n = next_comma(w, a, s - 1), q = sign(w, a, '[') || sign(w, a, '{') ? closing(w, a, n) : n;
        if (sign(w, a, '[') && sign(w, q + 1, '=')) put(&all, fmt("%s[%s]=%s;", X, part(w, a + 1, q), part(w, q + 2, n)));
        else if (sign(w, a, '{') && q == n - 1) put(&all, fmt("%s.Add(%s);", X, part(w, a + 1, q)));
        else well = false;
        a = n + 1;
      }
      if (well) line = all.p;
    }
  }
  if (!line) line = fmt("%s=%s;", X, part(w, k + 1, s));
  int makers = 0;
  nhabits = 0;
  for (int m = o + 1; m < c; m++) {
    if (sign(w, m, '{')) { m = closing(w, m, c); continue; }
    if (!same_word(w, m, C) || !sign(w, m + 1, '(') || same_word(w, m - 1, "new") || word_in(w, header_start(w, m), m, "static")) continue;
    int b = closing(w, m + 1, c) + 1;
    if (sign(w, b, ':') && same_word(w, b + 1, "this")) { m = b; continue; }
    if (sign(w, b, ':')) b = closing(w, b + 2, c) + 1;
    if (sign(w, b, '{')) cut_words(w, b + 1, b + 1, line);
    else if (pair(w, b, "=>")) { int e = find_sign(w, b, c, ';'); cut_words(w, b, b + 2, fmt("{%s", line)); cut_words(w, e + 1, e + 1, "}"); m = e; }
    else return 0;
    makers++;
  }
  cut_words(w, k, s + (z == k ? 0 : 1), "");
  if (!makers) {
    int bn = sign(w, cn + 1, ':') ? class_named(w, word_at(w, cn + 2)) : -1;
    cut_words(w, s + 1, s + 1, fmt("\npublic %s()%s{%s}", C, bn > 0 && same_word(w, bn - 1, "class") ? ":base()" : "", line));
  }
  return with_habits(w->s);
}
static char *made_fields(Words *w) { /* class Shop{public Log Said=new Log();}, and Log has a constructor or values of its own: public Shop(){Said=new Log();} */
  for (int cn = 1; cn + 2 < w->n; cn++) {
    if (!same_word(w, cn - 1, "class") || !(sign(w, cn + 1, '{') || sign(w, cn + 1, ':'))) continue;
    int o = find_sign(w, cn, w->n, '{'), c = closing(w, o, w->n);
    for (int k = o + 1; k < c && c < w->n; k++) {
      if (sign(w, k, '(') || sign(w, k, '{')) { k = closing(w, k, c); continue; }
      if (pair(w, k, "=>")) { k = find_sign(w, k, c, ';'); continue; }
      if (!sign(w, k, '=') || pair(w, k, "==")) continue;
      int s = find_sign(w, k, c, ';'), z = sign(w, k - 1, '}') ? opens_at(w, k - 2) : k, a = header_start(w, z - 1), cl = same_word(w, k + 1, "new") && sign(w, k + 2, 'a') ? class_named(w, word_at(w, k + 2)) : -1;
      bool own = cl > 0 && same_word(w, cl - 1, "class") && sign(w, k + 3, '(') && closing(w, k + 3, s) == s - 1 && !eq(word_at(w, cl), word_at(w, cn)) && !word_in(w, a, z, "static") && !word_in(w, a, z, "const");
      if (own) {
        bool more = !sign(w, k + 4, ')');
        int lo = find_sign(w, cl, w->n, '{'), lc = closing(w, lo, w->n);
        for (int m = lo + 1; m < lc && !more; m++) {
          if (same_word(w, m, word_at(w, cl)) && sign(w, m + 1, '(') && !same_word(w, m - 1, "new")) more = true;
          if (sign(w, m, '(') || sign(w, m, '{')) { m = closing(w, m, lc); continue; }
          if (pair(w, m, "=>")) { m = find_sign(w, m, lc, ';'); continue; }
          if (sign(w, m, '=')) { int e = find_sign(w, m, lc, ';'); more |= word_in(w, m, e, "new") || sign(w, m + 1, '['); m = e; }
        }
        if (more) { char *made = into_makers(w, cn, o, c, z, k, s); if (made) return made; }
      }
      else if (cl < 0 && same_word(w, k + 1, "new") && sign(w, s - 1, '}') && !word_in(w, a, z, "static") && !word_in(w, a, z, "const")) { /* List<Node> L=new List<Node>{new Node()}; */
        bool one = false, fun = false;
        for (int m = k + 2; m < s; m++) { int q = same_word(w, m, "new") && sign(w, m + 1, 'a') ? class_named(w, word_at(w, m + 1)) : -1; one |= q > 0 && in_words(w, q - 1, (const char *const[]){"class", "record", "struct", 0}); fun |= pair(w, m, "=>"); }
        if (one && !fun) { char *made = into_makers(w, cn, o, c, z, k, s); if (made) return made; }
      }
      k = s;
    }
  }
  return 0;
}
typedef struct { char *C, *name, *to, *type, *value; int a, end, at; } ByAll; /* a static field of a class of which there are objects */
static bool told_call(Words *w, int i) { /* int F(...): F is told there, not called */
  static const char *const no[] = {"return", "new", "await", "throw", "else", "in", "is", "and", "or", "not", "case", "when", "yield", "do", "try", 0};
  return !of_it(w, i) && ((sign(w, i - 1, 'a') && !in_words(w, i - 1, no)) || shuts_type(w, i - 1) || (sign(w, i - 1, '?') && strchr("a>]", w->w[i - 2].k) && strchr("{};a", w->w[header_start(w, i) ? header_start(w, i) - 1 : 0].k) && (its_statement(w, i) < 0 || (sign(w, i + 1, '(') && (sign(w, closing(w, i + 1, w->n) + 1, '{') || pair(w, closing(w, i + 1, w->n) + 1, "=>"))))));
}
static char *calls_with(char *t, const char *F, const char *x) { /* {F(1)} in a text: {F(x,1)} */
  Buf b = {0};
  put(&b, "");
  size_t l = strlen(F);
  int deep = 0;
  for (char *p = t; *p;) {
    if (*p == '{') deep++;
    if (*p == '}') deep--;
    if (deep > 0 && !strncmp(p, F, l) && p[l] == '(' && p > t && !name_sign(p[-1])) { char *in = p + l + 1; while (*in == ' ') in++; put(&b, fmt("%s(%s%s", F, x, *in == ')' ? "" : ",")); p += l + 1; continue; }
    put_n(&b, p++, 1);
  }
  return b.p;
}
static char *new_of_a_type(Words *w);
static bool counted_in_text(Words *w, const char *x);
static bool a_field_at(Words *w, int q);
static bool other_thing(Words *w, int k) { /* Kind.List, Text.Length, List<int>, beside functions List() and Text() of the program */
  if (sign(w, k + 1, '(')) return false;
  if (sign(w, k + 1, '<') && !of_it(w, k)) return in_words(w, k, (const char *const[]){"List", "Stack", "Queue", 0});
  int e = of_it(w, k) && sign(w, k - 2, 'a') && !of_it(w, k - 2) ? class_named(w, word_at(w, k - 2)) : -1;
  if (e > 0 && same_word(w, e - 1, "enum")) return true;
  if (in_words(w, k - 1, (const char *const[]){"enum", 0})) return true;
  if (strchr("{,", w->w[k - 1].k) && strchr("},=", w->w[k + 1].k)) { int o = opens_at(w, k - 1); if (sign(w, o, '{') && sign(w, o - 1, 'a') && same_word(w, o - 2, "enum")) return true; } /* a case, where they are said */
  for (int q = 1; q + 1 < w->n; q++) if (same_word(w, q, word_at(w, k)) && a_field_at(w, q)) return true;
  return false;
}
static bool called_outside(Words *w, const char *home) { /* CallActionJob(f,x), that was made for all, stands in the class of Main and another class calls it */
  for (int k = 1; k + 1 < w->n; k++) if (sign(w, k + 1, '(') && sign(w, k, 'a') && !of_it(w, k) && !strncmp(word_at(w, k), "Call", 4) && class_around(w, k) && !eq(class_around(w, k), home)) {
    char *N = word_at(w, k);
    for (int q = 1; q < w->n; q++) if (q != k && same_word(w, q, N) && sign(w, q + 1, '(') && class_around(w, q) && eq(class_around(w, q), home) && sign(w, closing(w, q + 1, w->n) + 1, '{')) return true;
  }
  return false;
}
static char *kept_by_all(Words *w) { /* class Bank{static int next=1;public int Id{get;}=next++;}: what everybody changes stands in one object, Shared, and who needs it gets it: public Bank(Shared shared){Id=shared.BankNext++;} */
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", "volatile", 0};
  static const char *const never[] = {"ToString", "Equals", "GetHashCode", "CompareTo", "Compare", "Dispose", "GetEnumerator", "operator", 0};
  static ByAll k_[40];
  int n = 0, main_ = -1;
  if (anywhere(w, 0, w->n, "Shared")) return 0;
  for (int i = 1; i + 2 < w->n && main_ < 0; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(') && class_around(w, i)) main_ = i;
  if (main_ < 0) return 0;
  char *home = class_around(w, main_);
  bool all_ = called_outside(w, home);
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "static") || same_word(w, i + 1, "class") || same_word(w, i + 1, "void")) continue;
    char *C = class_around(w, i);
    int a = header_start(w, i), t = a, cn = C ? class_named(w, C) : -1;
    if (!C || (eq(C, home) && !all_) || cn < 1 || !same_word(w, cn - 1, "class") || (same_word(w, cn - 2, "static") && !eq(C, home))) continue;
    while (in_words(w, t, marks)) t++;
    int e = whole_type(w, t, w->n);
    e += sign(w, e, '?');
    if (e <= t || !sign(w, e, 'a') || e < i || in_words(w, t, (const char *const[]){"event", "const", 0})) continue;
    ByAll x = {.C = C, .name = word_at(w, e), .type = part(w, t, e), .value = "", .a = a, .at = e};
    if (sign(w, e + 1, '=') && !pair(w, e + 1, "=>")) { int s = find_sign(w, e, w->n, ';'); x.value = part(w, e + 1, s); x.end = s + 1; }
    else if (sign(w, e + 1, ';')) x.end = e + 2;
    else if (sign(w, e + 1, '{') && same_word(w, e + 2, "get") && sign(w, e + 3, ';')) { /* {get;private set;}=1; */
      int z = closing(w, e + 1, w->n);
      if (find_sign(w, e + 2, z, '{') < z || word_in(w, e + 2, z, "return")) continue;
      x.end = z + 1;
      if (sign(w, z + 1, '=')) { int s = find_sign(w, z, w->n, ';'); x.value = part(w, z + 1, s); x.end = s + 1; }
    } else continue;
    bool changed = false;
    char *T = no_ask(close_up(x.type));
    int tn = class_named(w, T);
    changed = counted_in_text(w, x.name);
    if (tn > 0 && same_word(w, tn - 1, "class") && !eq(x.value, "")) changed = true; /* an object may change where nobody sees it from here */
    for (int q = 0; q < n && !changed; q++) if (eq(k_[q].C, C)) changed = word_in(w, e + 1, x.end, k_[q].name); /* All=new(){Red,Blue} */
    for (int k = 0; k < w->n && !changed; k++) {
      if (k == e || !same_word(w, k, x.name)) continue;
      bool in = class_around(w, k) && eq(class_around(w, k), C);
      if (of_it(w, k) ? !same_word(w, k - 2, C) || of_it(w, k - 2) : !in) continue;
      changed = changes_after(w, k);
    }
    if (!changed) continue;
    if (n == 40 || x.end > w->n || strstr(x.type, "Func<") || strstr(x.type, "Action")) return 0;
    x.to = fmt("%s%c%s", C, toupper((unsigned char)*x.name), x.name + 1);
    k_[n++] = x;
    i = x.end - 1;
  }
  if (!n) return 0;
  for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, "new") && sign(w, k + 1, '(') && !sign(w, closing(w, k + 1, w->n) + 1, '[')) return new_of_a_type(w); /* new(...): of which class? */
  /* static int Made=>made;  static int Count(){get{return made;}}: a function, for a property gets nothing */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !(pair(w, i + 1, "=>") || (sign(w, i + 1, '{') && same_word(w, i + 2, "get") && !sign(w, i + 3, ';'))) || !told_call(w, i)) continue;
    char *C = class_around(w, i), *P = word_at(w, i);
    int a = header_start(w, i), e = sign(w, i + 1, '{') ? closing(w, i + 1, w->n) : find_sign(w, i, w->n, ';');
    bool mine = false;
    for (int q = 0; q < n && C; q++) for (int k = i + 2; k < e; k++) if (same_word(w, k, k_[q].name) && (of_it(w, k) ? same_word(w, k - 2, k_[q].C) : eq(C, k_[q].C))) mine = true;
    if (!mine && C) { /* public bool Odd=>!GetIsNil(); where GetIsNil needs it */
      static Thrower g[400];
      int ng = functions_of(w, g, 400);
      for (int k = i + 2; k < e && !mine; k++) for (int h = 0; h < ng && !mine; h++) if (sign(w, k + 1, '(') && !of_it(w, k) && same_word(w, k, word_at(w, g[h].name)) && class_around(w, g[h].name) && eq(class_around(w, g[h].name), C)) for (int x = g[h].open; x < g[h].end; x++) for (int q = 0; q < n; q++) if (same_word(w, x, k_[q].name) && (of_it(w, x) ? same_word(w, x - 2, k_[q].C) : eq(C, k_[q].C))) mine = true;
    }
    if (!mine) continue;
    bool one_ = word_in(w, a, i, "static");
    if (e >= w->n) return 0;
    if (!one_) { /* public bool IsNull=>this==Null; of an object: one property has this name, and each .IsNull means it */
      if (word_in(w, a, i, "override") || word_in(w, a, i, "virtual") || word_in(w, a, i, "abstract") || (sign(w, i + 1, '{') && !same_word(w, i + 2, "get")) || word_in(w, i + 1, e, "set")) return 0;
      int cn = class_named(w, C);
      if (cn < 1 || sign(w, cn + 1, ':')) return 0;
      for (int k = 1; k + 1 < w->n; k++) if (k != i && same_word(w, k, P) && !(of_it(w, k) ? true : class_around(w, k) && eq(class_around(w, k), C) && !sign(w, k - 1, 'a') && !sign(w, k + 1, ':') && !(sign(w, k + 1, '=') && !pair(w, k + 1, "==")))) { if (!in_words(w, k - 1, (const char *const[]){"return", "and", "or", "not", "in", "is", 0})) return 0; }
    }
    char *F = free_name(w, fmt("Get%s", P));
    nhabits = 0;
    if (sign(w, i + 1, '{')) {
      if (sign(w, i + 3, '{') && closing(w, i + 3, e) == e - 1) cut_words(w, i + 1, e + 1, part(w, i + 3, e));
      else if (pair(w, i + 3, "=>")) cut_words(w, i + 1, e + 1, part(w, i + 3, e));
      else return 0;
    }
    cut_words(w, i, i + 1, fmt("%s()", F));
    for (int k = 0; k < w->n; k++) {
      if (k == i || !anywhere(w, k, k + 1, P)) continue;
      if (!one_) { if (!sign(w, k, '"')) cut_words(w, k, k + 1, fmt("%s()", F)); else if (w->s[w->w[k].from] == '$') { char *t = word_at(w, k); Buf b = {0}; put(&b, ""); int deep = 0; size_t l = strlen(P); for (char *p = t; *p;) { if (*p == '{') deep++; if (*p == '}') deep--; if (deep > 0 && p > t && !strncmp(p, P, l) && !name_sign(p[l]) && !name_sign(p[-1]) && p[l] != '(') { put(&b, fmt("%s()", F)); p += l; continue; } put_n(&b, p++, 1); } if (!eq(b.p, t)) cut_words(w, k, k + 1, b.p); } continue; }
      if (sign(w, k, '"')) { char *x = path_said(word_at(w, k), C, P, fmt("%s.%s()", C, F)); if (!eq(x, word_at(w, k))) cut_words(w, k, k + 1, x); else if (class_around(w, k) && eq(class_around(w, k), C)) return 0; continue; }
      bool in = class_around(w, k) && eq(class_around(w, k), C);
      if (of_it(w, k) ? same_word(w, k - 2, C) && !of_it(w, k - 2) : in) cut_words(w, k, k + 1, fmt("%s()", F));
    }
    return with_habits(w->s);
  }
  /* public int Id{get;}=next++;  int id=next++;: in the constructor */
  for (int q = 0; q < n; q++) {
    int cn = class_named(w, k_[q].C), o = cn < 0 ? w->n : find_sign(w, cn, w->n, '{'), c = o < w->n ? closing(w, o, w->n) : 0;
    if (!sign(w, cn + 1, '{') && !sign(w, cn + 1, ':')) return 0;
    for (int k = o + 1; k < c; k++) {
      if (sign(w, k, '(')) { k = closing(w, k, c); continue; }
      if (sign(w, k, '{')) { k = closing(w, k, c); continue; }
      if (!sign(w, k, '=') || pair(w, k, "=>") || pair(w, k, "==")) { if (pair(w, k, "=>")) k = find_sign(w, k, c, ';'); continue; }
      int s = find_sign(w, k, c, ';'), z = sign(w, k - 1, '}') ? opens_at(w, k - 2) : k, a = header_start(w, z - 1);
      bool uses = false;
      for (int m = 0; m < n; m++) uses |= word_in(w, k, s, k_[m].name);
      bool its = false;
      for (int m = 0; m < n; m++) its |= k_[m].a == a;
      if (word_in(w, a, z, "static") || word_in(w, a, z, "const")) { if (uses && !its) return 0; k = s; continue; }
      if (!uses) { k = s; continue; }
      return into_makers(w, cn, o, c, z, k, s);
    }
  }
  /* who needs it */
  static Thrower f[400];
  static bool need[400];
  int nf = functions_of(w, f, 400);
  if (!nf || nf > 399) return 0;
  for (int k = 0; k < nf; k++) { char *in = class_around(w, f[k].name); need[k] = false; f[k].maker = in && same_word(w, f[k].name, in); }
#define ITS(K, Q) (of_it(w, K) ? same_word(w, (K) - 2, k_[Q].C) && !of_it(w, (K) - 2) : class_around(w, K) && eq(class_around(w, K), k_[Q].C))
  for (bool more = true; more;) {
    more = false;
    for (int g = 0; g < nf; g++) {
      if (need[g]) continue;
      bool yes = false;
      char *own = class_around(w, f[g].name);
      for (int k = f[g].c; k < f[g].end && !yes; k++) {
        bool text = sign(w, k, '"') && w->s[w->w[k].from] == '$';
        if (!text && !sign(w, k, 'a')) continue;
        for (int q = 0; q < n && !yes; q++) yes = text ? anywhere(w, k, k + 1, k_[q].name) && ((own && eq(own, k_[q].C)) || strstr(word_at(w, k), fmt("%s.%s", k_[q].C, k_[q].name))) : same_word(w, k, k_[q].name) && ITS(k, q);
        for (int h = 0; h < nf && !yes; h++) {
          if (!need[h]) continue;
          char *N = word_at(w, f[h].name);
          if (text) { yes = strstr(word_at(w, k), fmt("%s(", N)) != 0; continue; }
          if (!same_word(w, k, N) || (!f[h].maker && other_thing(w, k))) continue;
          yes = f[h].maker ? same_word(w, k - 1, "new") : sign(w, k + 1, '(') || of_it(w, k);
        }
        if (same_word(w, k, "base") && f[g].maker && sign(w, k - 1, ':')) yes = false;
      }
      if (f[g].maker && sign(w, f[g].c + 1, ':')) for (int h = 0; h < nf && !yes; h++) if (need[h] && f[h].maker) { /* :base(name)  :this(1) */
        char *B = class_around(w, f[h].name);
        int cn = own ? class_named(w, own) : -1;
        yes = same_word(w, f[g].c + 2, "this") ? own && eq(B, own) && h != g : cn > 0 && sign(w, cn + 1, ':') && same_word(w, cn + 2, B);
      }
      if (!yes) for (int h = 0; h < nf && !yes; h++) yes = need[h] && f[h].maker == f[g].maker && same_word(w, f[h].name, word_at(w, f[g].name)) && !same_word(w, f[g].name, "Main"); /* the others with this name too */
      if (yes) need[g] = more = true;
    }
  }
  bool any = false;
  for (int g = 0; g < nf; g++) {
    if (!need[g]) continue;
    any = true;
    if ((in_words(w, f[g].name, never) && !(same_word(w, f[g].name, "Dispose") && !anywhere(w, 0, w->n, "using"))) || (f[g].maker && word_in(w, header_start(w, f[g].name), f[g].name, "static")) || same_word(w, f[g].o + 1, "this")) return 0;
  }
  if (!any) return 0;
  for (int h = 0; h < nf; h++) if (need[h] && f[h].maker) { /* a class under it that says no constructor */
    for (int k = 1; k + 2 < w->n; k++) if (sign(w, k, ':') && same_word(w, k + 1, word_at(w, f[h].name)) && sign(w, k - 1, 'a') && same_word(w, k - 2, "class")) {
      bool has = false;
      for (int g = 0; g < nf; g++) has |= f[g].maker && same_word(w, f[g].name, word_at(w, k - 1)) && sign(w, f[g].c + 1, ':');
      if (!has) return 0;
    }
  }
  nhabits = 0;
  Buf fields = {0}, one = {0};
  bool chained = false; /* one of them is made of others */
  put(&fields, ""); put(&one, "");
  for (int q = 0; q < n; q++) for (int m = 0; m < n; m++) if (*k_[q].value && !strchr(k_[q].value, '"')) {
    Words v = words_of(k_[q].value);
    Buf b = {0};
    put(&b, "");
    int done = 0;
    for (int k = 0; k < v.n; k++) if (same_word(&v, k, k_[m].name) && eq(k_[m].C, k_[q].C) && (!of_it(&v, k) || (same_word(&v, k - 2, k_[m].C) && !of_it(&v, k - 2)))) { int a = of_it(&v, k) ? k - 2 : k; if (m >= q) return 0; put(&b, slice(v.s, done, v.w[a].from)); put(&b, k_[m].to); done = v.w[k].to; chained = true; }
    if (done) { put(&b, v.s + done); k_[q].value = b.p; }
  }
  for (int q = 0; q < n; q++) {
    Words v = words_of(k_[q].value);
    for (int k = 0; k < v.n; k++) {
      if (!sign(&v, k, 'a') || of_it(&v, k)) continue;
      for (int m = 0; m < n; m++) if (same_word(&v, k, k_[m].name)) return 0;
      for (int h = 0; h < nf; h++) if (need[h] && same_word(&v, k, word_at(w, f[h].name))) return 0;
      if (class_named(w, word_at(&v, k)) < 0 && !same_word(&v, k, "new") && member_type(w, k_[q].C, word_at(&v, k), sign(&v, k + 1, '('))) return 0; /* a constant of its class */
    }
    put(&fields, fmt("public %s %s%s;", k_[q].type, k_[q].to, chained ? "" : k_[q].value));
    if (chained && *k_[q].value) put(&one, fmt("%s%s;", k_[q].to, k_[q].value));
    cut_words(w, k_[q].a, k_[q].end, "");
  }
  for (int k = 0; k < w->n; k++) {
    bool skip = false;
    for (int q = 0; q < n; q++) if (k >= k_[q].a && k < k_[q].end) { k = k_[q].end - 1; skip = true; break; }
    if (skip) continue;
    bool text = sign(w, k, '"') && w->s[w->w[k].from] == '$';
    if (!text && !sign(w, k, 'a')) continue;
    int g = around_it(f, nf, k), at = -1;
    for (int h = 0; h < nf && g < 0; h++) if (k > f[h].c && k < f[h].open) g = h;
    for (int h = 0; h < nf; h++) if (k > f[h].name && k < f[h].end && need[h]) at = h;
    char *own = class_around(w, k);
    if (text) {
      char *was = word_at(w, k), *now = was;
      for (int q = 0; q < n; q++) {
        now = path_said(now, k_[q].C, k_[q].name, fmt("shared.%s", k_[q].to));
        if (own && eq(own, k_[q].C)) now = named_anew(now, k_[q].name, fmt("shared.%s", k_[q].to));
      }
      for (int h = 0; h < nf; h++) {
        bool before = false;
        for (int m = 0; m < h; m++) before |= need[m] && same_word(w, f[m].name, word_at(w, f[h].name));
        if (need[h] && !before && !same_word(w, f[h].name, "Main")) now = calls_with(now, word_at(w, f[h].name), "shared");
      }
      if (strcmp(was, now)) { if (at < 0) return 0; cut_words(w, k, k + 1, now); }
      continue;
    }
    bool done = false;
    for (int q = 0; q < n && !done; q++) if (same_word(w, k, k_[q].name) && ITS(k, q)) {
      if (told_call(w, k) || (at >= 0 && sign(w, k + 1, ':') && !sign(w, k - 1, '?')) || at < 0) return 0; /* another thing with its name */
      cut_words(w, of_it(w, k) ? k - 2 : k, k + 1, fmt("shared.%s", k_[q].to));
      done = true;
    }
    if (done) continue;
    int h = 0;
    for (; h < nf; h++) if (need[h] && same_word(w, k, word_at(w, f[h].name))) break;
    if (h == nf || same_word(w, k, "Main")) continue;
    if (f[h].maker) {
      if (k == f[h].name || (sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && class_around(w, k) && same_word(w, k, class_around(w, k)))) { cut_words(w, k + 2, k + 2, sign(w, k + 2, ')') ? "Shared shared" : "Shared shared,"); continue; }
      if (!same_word(w, k - 1, "new")) continue;
      if (at < 0) return 0;
      if (sign(w, k + 1, '(')) cut_words(w, k + 2, k + 2, sign(w, k + 2, ')') ? "shared" : "shared,");
      else if (sign(w, k + 1, '{')) cut_words(w, k + 1, k + 1, "(shared)");
      else if (!sign(w, k + 1, '[')) return 0;
      continue;
    }
    if (other_thing(w, k)) continue;
    if (sign(w, k + 1, '=') || sign(w, k - 1, '<') || (sign(w, k + 1, 'a') && !in_words(w, k + 1, (const char *const[]){"is", "and", "or", 0}))) return 0; /* a variable, a type */
    if (!sign(w, k + 1, '(')) return 0;
    if (told_call(w, k)) { cut_words(w, k + 2, k + 2, sign(w, k + 2, ')') ? "Shared shared" : "Shared shared,"); continue; }
    if (of_it(w, k) && !same_word(w, k - 2, "this") && !same_word(w, k - 2, "base")) {
      int a = value_start(w, k - 1);
      if (a > 0 && same_word(w, a - 1, "new")) a--; /* new Order().Made2("a") */
      char *T = sign(w, k - 2, 'a') && !of_it(w, k - 2) && class_named(w, word_at(w, k - 2)) >= 0 ? word_at(w, k - 2) : a < 0 ? 0 : guess(w, a, k - 1);
      for (int q = 1; q < w->n && !T && sign(w, k - 2, 'a') && !of_it(w, k - 2); q++) if (same_word(w, q, word_at(w, k - 2)) && same_word(w, q - 1, "Random")) T = "Random";
      for (int q = 0; q < n && !T; q++) if (sign(w, k - 2, 'a') && same_word(w, k - 2, k_[q].name) && !of_it(w, k - 2)) T = k_[q].type;
      if (!T) return 0;
      if (class_named(w, no_ask(T)) < 0) continue; /* the Add of a list */
    }
    if (at < 0) return 0;
    cut_words(w, k + 2, k + 2, sign(w, k + 2, ')') ? "shared" : "shared,");
  }
#undef ITS
  for (int g = 0; g < nf; g++) if (need[g] && f[g].maker && sign(w, f[g].c + 1, ':')) { /* :base(shared,name) */
    char *own = class_around(w, f[g].name);
    int cn = class_named(w, own), k = f[g].c + 2;
    bool gets = false;
    for (int h = 0; h < nf; h++) gets |= need[h] && f[h].maker && (same_word(w, k, "this") ? same_word(w, f[h].name, own) : sign(w, cn + 1, ':') && same_word(w, f[h].name, word_at(w, cn + 2)));
    if (gets) cut_words(w, k + 2, k + 2, sign(w, k + 2, ')') ? "shared" : "shared,");
  }
  for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, "new") && sign(w, k + 1, '(') && !sign(w, closing(w, k + 1, w->n) + 1, '[')) return 0; /* new(...): of which class? */
  int m = -1, head = 0;
  for (int g = 0; g < nf; g++) if (f[g].name == main_) m = g;
  if (m < 0 || !need[m] || !sign(w, f[m].open, '{')) return 0;
  cut_words(w, f[m].open + 1, f[m].open + 1, "var shared=new Shared();");
  for (int k = 0; k < w->n; k++) if (sign(w, k, '{')) { head = header_start(w, k); break; }
  cut_words(w, head, head, fmt(chained ? "class Shared{%spublic Shared(){%s}}\n" : "class Shared{%s}\n", fields.p, one.p));
  return with_habits(w->s);
}
static char *numbers_first(Words *w) { /* a+b+" ms", where both are numbers: (a+b)+" ms" */
  nhabits = 0;
  for (int i = 3; i + 1 < w->n; i++) {
    if (!sign(w, i, '+') || sign(w, i + 1, '+') || sign(w, i + 1, '=') || sign(w, i - 1, '+')) continue;
    if (!sign(w, i + 1, '"')) { /* a+b+(c?"x":"y")  a+b+name */
      if (!strchr("a(", w->w[i + 1].k) || !strchr("a0)]", w->w[i - 1].k)) continue;
      int z = value_end(w, i + 1, w->n);
      char *S = z > i + 1 ? guess(w, i + 1, z) : 0;
      if (!S || !eq(no_ask(S), "string")) continue;
    }
    int s = i - 1, signs = 0;
    bool text = false;
    for (; s >= 0; s--) {
      if (strchr(")]}", w->w[s].k)) { int o = opens_at(w, s - 1); if (o < 0 || closing(w, o, w->n) != s) { o = s - 1; if (o < 0 || closing(w, o, w->n) != s) break; } s = o; continue; }
      if (strchr("([{,;=?:&|<>!", w->w[s].k) || in_words(w, s, (const char *const[]){"return", "in", "is", "and", "or", "not", "case", "await", "throw", "else", "yield", "when", "out", "ref", 0})) break;
      if (sign(w, s, '"')) text = true;
      if (strchr("+-", w->w[s].k) && strchr("a0)]'", w->w[s - 1].k)) signs++;
    }
    s++;
    if (text || !signs || s >= i) continue;
    char *T = guess(w, s, i);
    if (!T) { /* a+b+c: when each of them is a number, so is the sum */
      bool all = true;
      for (int k = s, a = s, d = 0; k <= i && all; k++) {
        if (strchr("([", w->w[k].k)) d++;
        if (strchr(")]", w->w[k].k)) d--;
        if (d || !strchr("+-", w->w[k].k) || k == a) continue;
        char *one = guess(w, a, k);
        all = one && (number_rank(one) || eq(one, "decimal"));
        a = k + 1;
      }
      T = all ? "int" : 0;
    }
    if (!T || !(number_rank(T) || eq(T, "decimal"))) continue;
    cut_words(w, s, s, "(");
    cut_words(w, i, i, ")");
  }
  return nhabits ? with_habits(w->s) : 0;
}
