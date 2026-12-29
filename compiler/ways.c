/* single calls of the library of C# that have no counterpart here, said with others that have one */
static int path_start(Words *w, int dot) { /* where a.b[0].c(1) in front of the . at dot begins */
  int b = dot;
  while (b > 0) {
    if (strchr(")]", w->w[b - 1].k)) { int d = 0; for (b--; b > 0; b--) { if (strchr(")]", w->w[b].k)) d++; if (strchr("([", w->w[b].k) && --d == 0) break; } continue; }
    if (!strchr("a.\"", w->w[b - 1].k) || in_words(w, b - 1, (const char *const[]){"return", "in", "if", "while", "else", "new", "case", "await", "throw", "is", "and", "or", "not", 0})) break;
    if (b < dot && !sign(w, b, '.') && !sign(w, b - 1, '.') && !strchr("([", w->w[b].k)) break;
    b--;
  }
  return b;
}
static char *one_separator(Words *w, int o, int *behind) { /* Split(',',';')  Split(new[]{' ','\t'},...)  Split((char[])null,...): .Replace(";",",") and so on. 0: it is one already, or not clear */
  int c = closing(w, o, w->n), a = o + 1, z = c, n = 0;
  char *one[12];
  if (c >= w->n) return 0;
  if (same_word(w, a, "null") || (sign(w, a, '(') && same_word(w, closing(w, a, c) + 1, "null")) || (same_word(w, a, "new") && same_word(w, a + 1, "char") && sign(w, a + 2, '[') && same_word(w, a + 3, "0"))) {
    z = next_comma(w, a, c);
    for (n = 0; n < 4; n++) one[n] = (char *[]){"' '", "'\\t'", "'\\n'", "'\\r'"}[n];
  } else {
    char *t = sign(w, a, '"') && sign(w, a + 1, '.') && same_word(w, a + 2, "ToCharArray") && sign(w, a + 3, '(') && sign(w, a + 4, ')') && strchr(",)", w->w[a + 5].k) ? word_at(w, a) : 0;
    if (t && *t == '"') { /* " .,\n".ToCharArray() */
      for (int k = 1; t[k] && t[k + 1]; k++) { if (n == 12 || (signed char)t[k] < 0 || (t[k] == '\\' && strchr("xu", t[k + 1]))) return 0; one[n++] = t[k] == '\\' ? fmt("'%s'", t[k + 1] == '"' ? "\"" : slice(t, k, k + 2)) : t[k] == '\'' ? "'\\''" : fmt("'%c'", t[k]); k += t[k] == '\\'; }
      z = a + 5;
      a = z;
    }
    if (same_word(w, a, "new")) { int b = a; while (b < c && !sign(w, b, '{')) b++; if (b >= c) return 0; a = b + 1; z = closing(w, b, c); }
    for (int k = a; k < z && !t; k += 2) { if (!sign(w, k, '\'') || n == 12) { if (z == c && n && same_word(w, k, "StringSplitOptions")) { z = k - 1; break; } return 0; } one[n++] = word_at(w, k); if (k + 1 < z && !sign(w, k + 1, ',')) return 0; }
    if (sign(w, z, '}')) z++;
  }
  if (n < 2 && !(n && sign(w, o + 1, '"'))) return 0;
  Buf b = {0};
  put(&b, "");
  for (int k = 1; k < n; k++) put(&b, fmt("Replace(%s,%s).", one[k], one[0]));
  put(&b, fmt("Split(%s", one[0]));
  *behind = z;
  return b.p;
}
static bool only_ways(Words *w, const char *name, const char *const *ways) { /* is it used only in these ways? */
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, name) && !of_it(w, i) && sign(w, i + 1, '.') && !in_words(w, i + 2, ways)) return false;
  return true;
}
static int told_before(Words *w, int i, const char *N);
static bool made_text(Words *w, int i) { /* is the name at i a variable of this function whose text is put together while the program runs? */
  int d = told_before(w, i, word_at(w, i));
  if (d < 1 || same_word(w, d - 2, "const")) return false;
  if (!sign(w, d + 1, '=')) return same_word(w, d - 1, "string") && (sign(w, d + 1, ',') || sign(w, d + 1, ')'));
  int e = find_sign(w, d, w->n, ';'), a = d + 2 + sign(w, d + 2, '@');
  return e > a + 1 || !sign(w, a, '"');
}
static char *made_patterns(Words *w) { /* Regex.IsMatch(s,"^"+name): the pattern is made while the program runs: Patterns.MadePattern("^"+name).IsMatch(s) */
  static const char *const its[] = {"IsMatch", "Match", "Matches", "Replace", "Split", 0};
  bool there = anywhere(w, 0, w->n, "made_pattern");
  const char *of = there ? "made_pattern" : "Patterns.MadePattern";
  if (anywhere(w, 0, w->n, "Patterns")) return 0;
  nhabits = 0;
#define WRITTEN(a, b) ((b) == (a) + 1 && sign(w, a, '"') && !(w->s[w->w[a].from] == '$' && strchr(word_at(w, a), '{')))
  for (int i = 0; i + 4 < w->n; i++) {
    if (same_word(w, i, "new") && same_word(w, i + 1, "Regex") && sign(w, i + 2, '(')) {
      int c = closing(w, i + 2, w->n), y = next_comma(w, i + 3, c);
      if (c >= w->n || WRITTEN(i + 3, y) || (sign(w, i + 3, '@') && y == i + 5) || y < c) continue;
      cut_words(w, i, i + 2, of);
      continue;
    }
    if (!same_word(w, i, "Regex") || !sign(w, i + 1, '.') || !in_words(w, i + 2, its) || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), z = next_comma(w, i + 4, c), y = z < c ? next_comma(w, z + 1, c) : c, u = y < c ? next_comma(w, y + 1, c) : c;
    bool new_ = same_word(w, i + 2, "Replace");
    if (z >= c || WRITTEN(z + 1, y) || (sign(w, z + 1, '@') && y == z + 3) || (sign(w, z + 1, 'a') && y == z + 2 && !made_text(w, z + 1)) || u < c || (new_ ? y >= c : y < c)) continue; /* a constant with the text of it is known */
    cut_words(w, i, c + 1, fmt("%s(%s).%s(%s%s)", of, part(w, z + 1, y), word_at(w, i + 2), part(w, i + 4, z), new_ ? part(w, y, c) : ""));
    i = c;
  }
  if (!nhabits) return 0;
  if (there) return with_habits(w->s);
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, "static class Patterns{public static Regex MadePattern(string text){match(pattern.parse(text)){Ok(made){return made;}Err(problem){Console.Error.WriteLine($\"Unhandled exception. System.Text.RegularExpressions.RegexParseException: {problem}\");Environment.Exit(134);}}}}\n");
  return with_habits(w->s);
}
static bool has_type(Words *w, int from, int to, const char *T);
static char *class_around(Words *w, int i);
static int depth_of(Words *w, int a, int k) { int d = 0; for (; a < k; a++) d += sign(w, a, '<') ? 1 : sign(w, a, '>') ? -1 : 0; return d; }
static char *no_questions(Words *w) { /* List<int?>: List<int>   new int?[n]: [null for it in 0..n]. anything can be null here */
  static const char *const plain[] = {"int", "long", "double", "float", "bool", "char", "byte", "short", "uint", "ulong", "decimal", "DateTime", "TimeSpan", "string", 0};
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '<') && sign(w, i - 1, 'a') && isupper((unsigned char)w->s[w->w[i - 1].from])) { /* a<b?c>d has more than names in it, or no ? in front of the > or the , */
      int e = i, depth = 0;
      for (; e < w->n && strchr("a.,[]<>?", w->w[e].k); e++) { if (sign(w, e, '<')) depth++; if (sign(w, e, '>') && !--depth) break; }
      if (e >= w->n || depth || !sign(w, e, '>')) continue;
      for (int k = i + 1; k < e; k++) if (sign(w, k, '?') && strchr(">,[", w->w[k + 1].k) && strchr("a>]", w->w[k - 1].k) && true) { /* Action<double?>: what it is given may be null, and who takes it is told */
        bool may = in_words(w, i - 1, (const char *const[]){"Action", "Func", 0}) && !sign(w, k + 1, '[') && in_words(w, k - 1, (const char *const[]){"int", "long", "double", "decimal", 0}) && strchr("<,", w->w[k - 2].k) && depth_of(w, i, k) == 1;
        if (may) cut_words(w, k - 1, k + 1, fmt("%sOrNone", word_at(w, k - 1))); else cut_words(w, k, k + 1, "");
      }
      i = e;
    } else if (sign(w, i, '?') && sign(w, i + 1, '[') && in_words(w, i - 1, plain) && !sign(w, i - 2, '.')) {
      int c = closing(w, i + 1, w->n);
      if (same_word(w, i - 2, "new") && c < w->n && c > i + 2 && !sign(w, c + 1, '[') && next_comma(w, i + 2, c) >= c) { cut_words(w, i - 2, c + 1, fmt("[null for it in 0..%s]", value_end(w, i + 2, c) == c && c == i + 3 ? part(w, i + 2, c) : fmt("(%s)", part(w, i + 2, c)))); i = c; }
      else if (c == i + 2 || sign(w, i + 2, ',')) cut_words(w, i, i + 1, "");
    } else if (sign(w, i, '?') && sign(w, i + 1, '[') && sign(w, i - 1, 'a')) { /* xs?[i]: (xs!=null?xs[i]:null) */
      int c = closing(w, i + 1, w->n), s = path_start(w, i);
      if (c >= w->n || c == i + 2 || sign(w, c + 1, ':') || strchr(".[?", w->w[c + 1].k) || s == i || find_sign(w, s, i, '(') < i || find_sign(w, i + 2, c, '(') < c) continue;
      cut_words(w, s, c + 1, fmt("(%s!=null?%s%s:null)", part(w, s, i), part(w, s, i), part(w, i + 1, c + 1)));
      i = c;
    } else if (sign(w, i, '?') && i > 2 && in_words(w, i - 1, plain) && sign(w, i - 2, '(') && same_word(w, i - 3, "foreach") && sign(w, i + 1, 'a') && same_word(w, i + 2, "in")) cut_words(w, i - 1, i + 1, "var");
  }
  for (int i = 1; i + 1 < w->n; i++) if (in_words(w, i, (const char *const[]){"intOrNone", "longOrNone", "doubleOrNone", "decimalOrNone", 0}) && !strchr(">,", w->w[i + 1].k)) { char *T = word_at(w, i); cut_words(w, i, i + 1, fmt("%s? ", slice(T, 0, (int)strlen(T) - 6))); } /* the function has its type now */
  return nhabits ? with_habits(w->s) : 0;
}
static char *set_in_if(Words *w) { /* else if((m=R.Match(s)).Success){...}: else{m=R.Match(s);if(m.Success){...}}   c?(int?)null:f(x): c?null:f(x) */
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) if (sign(w, i, '(') && sign(w, i + 1, 'a') && sign(w, i + 2, '?') && sign(w, i + 3, ')') && same_word(w, i + 4, "null")) cut_words(w, i, i + 4, "");
  if (nhabits) return with_habits(w->s);
  for (int i = 1; i + 3 < w->n; i++) { /* ns.Add(c?null:f(x)); */
    if (!sign(w, i, '(') || !sign(w, i - 1, 'a') || !sign(w, i - 2, '.')) continue;
    int c = closing(w, i, w->n), s = its_statement(w, i), q = -1, m = -1;
    if (c >= w->n || !sign(w, c + 1, ';') || s < 1 || next_comma(w, i + 1, c) < c) continue;
    if (s != path_start(w, i - 2)) { /* foreach(var q in p)ns.Add(...): the path begins behind the ) */
      int k = s;
      while (k < i && (sign(w, k, 'a') || sign(w, k, '.') || sign(w, k, '['))) k = sign(w, k, '[') ? closing(w, k, i) + 1 : k + 1;
      if (k != i) continue;
    }
    for (int k = i + 1; k < c; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; }
      if (sign(w, k, '?') && !sign(w, k + 1, '.') && !sign(w, k + 1, '?') && !sign(w, k - 1, '?')) { if (q >= 0) { q = -2; break; } q = k; }
      else if (sign(w, k, ':') && q >= 0 && m < 0) m = k;
      if (pair(w, k, "=>")) { q = -2; break; }
    }
    if (q < 0 || m < 0 || !((m == q + 2 && same_word(w, q + 1, "null")) || (c == m + 2 && same_word(w, m + 1, "null")))) continue;
    char *call = part(w, s, i + 1);
    bool wrap = same_word(w, s - 1, "else") || bare_place(w, s);
    cut_words(w, s, c + 2, fmt("%sif(%s){%s%s);}else{%s%s);}%s", wrap ? "{" : "", part(w, i + 1, q), call, part(w, q + 1, m), call, part(w, m + 1, c), wrap ? "}" : ""));
    return with_habits(w->s);
  }
  for (int i = 2; i + 3 < w->n; i++) { /* m[a].TryGetValue(k,out x): var inner=m[a];inner.TryGetValue(k,out x) */
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i - 2, ']') || !sign(w, i + 1, '(')) continue;
    int a = path_start(w, i - 1), s = its_statement(w, i);
    if (a >= i - 1 || s < 0 || !plain_before(w, s, a) || bare_place(w, s) || same_word(w, s, "while") || same_word(w, s, "for")) continue;
    char *name = free_name(w, "inner");
    cut_words(w, s, s, fmt("var %s=%s;", name, part(w, a, i - 1)));
    cut_words(w, a, i - 1, name);
    return with_habits(w->s);
  }
  for (int i = 0; i + 5 < w->n; i++) {
    if (!same_word(w, i, "if") || !sign(w, i + 1, '(')) continue;
    int a = i + 2 + sign(w, i + 2, '!');
    if (!sign(w, a, '(') || !sign(w, a + 1, 'a') || !sign(w, a + 2, '=') || strchr("=>", w->w[a + 3].k)) continue;
    int c = closing(w, a, w->n), e = statement_end(w, i, w->n);
    if (c >= w->n || e <= i) continue;
    while (same_word(w, e, "else")) { int q = statement_end(w, e + 1, w->n); if (q <= e) return 0; e = q; }
    bool wrap = same_word(w, i - 1, "else") || bare_place(w, i);
    cut_words(w, i, i, fmt("%s%s;", wrap ? "{" : "", part(w, a + 1, c)));
    cut_words(w, a, c + 1, word_at(w, a + 1));
    if (wrap) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static bool stays_whole(Words *w, const char *name) { /* a static readonly list that nobody puts anything into */
  static const char *const change[] = {"Add", "Remove", "Clear", "Insert", "Push", "Pop", "Enqueue", "Dequeue", "Sort", "Reverse", "AddRange", "RemoveAt", "RemoveAll", "UnionWith", "ExceptWith", "TryAdd", 0};
  for (int i = 0; i + 2 < w->n; i++) {
    if (!same_word(w, i, name)) continue;
    if (sign(w, i + 1, '.') && in_words(w, i + 2, change)) return false;
    if (!sign(w, i + 1, '[')) continue;
    int c = closing(w, i + 1, w->n);
    while (sign(w, c + 1, '[')) c = closing(w, c + 1, w->n);
    if ((sign(w, c + 1, '=') && !sign(w, c + 2, '=')) || (strchr("+-*/", w->w[c + 1].k) && (sign(w, c + 2, '=') || w->w[c + 2].k == w->w[c + 1].k))) return false;
  }
  return true;
}
static char *path_anew(const char *t, const char *old, const char *new_) { /* K.Names in a text or not: Names. 0: it is not there */
  Buf b = {0};
  bool any = false;
  size_t n = strlen(old);
  put(&b, "");
  for (int i = 0; t[i];) {
    if (!strncmp(t + i, old, n) && !name_sign(t[i + n]) && !(i && (name_sign(t[i - 1]) || t[i - 1] == '.'))) { put(&b, new_); i += (int)n; any = true; }
    else put_n(&b, t + i++, 1);
  }
  return any ? b.p : 0;
}
static char *asked_by_others(char *text, const char *K, const char *X) { /* K.Prices[x] in a function of another class, and Prices is a function now: var prices=K.Prices(); once */
  static Thrower f[400];
  char *of = fmt("%s.%s", K, X), *call = fmt("%s.%s()", K, X);
  Words all = words_of(fmt("%s", text)), *w = &all;
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int q = 0; q < n; q++) {
    if (f[q].open < 0 || eq(class_around(w, f[q].name), K)) continue;
    int e = closing(w, f[q].open, w->n);
    char *body = part(w, f[q].open + 1, e), *own = free_name(w, small_name(X)), *now = path_anew(body, of, own);
    if (!now || e >= w->n) continue;
    cut_words(w, f[q].open + 1, e, fmt("var %s=%s;%s", own, call, now));
  }
  return nhabits ? with_habits(w->s) : text;
}
static char *shared_ones(Words *w) { /* class Sheet{static readonly Regex Num=...; and fields of its own}: a constant of the program, with those next to Main */
  int main_ = -1;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(')) main_ = i;
  if (main_ < 0) return 0;
  int o = main_;
  for (int d = 0; o >= 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
  if (o < 1 || !eq(class_around(w, main_), word_at(w, o - 1))) return 0;
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    bool const_ = same_word(w, i, "const") && !of_it(w, i);
    if (!const_ && (!same_word(w, i, "static") || !same_word(w, i + 1, "readonly"))) continue;
    if (const_) { /* const string Suits="shdc"; of a class with fields of its own: or each of them would carry it */
      int o_ = i, t_ = type_end(w, i + 1, w->n);
      for (int d = 0; o_ > 0; o_--) { if (sign(w, o_, '}')) d++; if (sign(w, o_, '{') && d-- == 0) break; }
      bool holds = false, still = false;
      for (int k = header_start(w, o_); k < o_; k++) { holds |= in_words(w, k, (const char *const[]){"class", "struct", "record", 0}); still |= same_word(w, k, "static"); }
      int e_ = find_sign(w, t_, w->n, ';');
      if (!holds || still || find_sign(w, t_, e_, ',') < e_) continue;
    }
    int y = i + 1 + !const_; /* the type */
    int t = type_end(w, y, w->n), z = find_sign(w, t, w->n, ';'), from = header_start(w, i), many = 0;
    char *X = word_at(w, t), *in = class_around(w, i);
    if (t <= y || !sign(w, t, 'a') || !sign(w, t + 1, '=') || z >= w->n || eq(in, word_at(w, o - 1)) || !*in) continue;
    if ((same_word(w, y, "Dictionary") || same_word(w, y, "HashSet")) && sign(w, z - 1, '}')) continue; /* a function gives it: fixed_values */
    if (same_word(w, y, "Random")) continue; /* it changes */
    bool rows = (same_word(w, y, in) && sign(w, y + 1, '[') && t == y + 3) || (in_words(w, y, (const char *const[]){"List", "IReadOnlyList", "IEnumerable", "IReadOnlyCollection", 0}) && same_word(w, y + 2, in) && t == y + 4);
    for (int k = t + 2; k < z && rows; k++) if (sign(w, k, 'a') && !in_words(w, k, (const char *const[]){"new", "List", "true", "false", "null", 0}) && !same_word(w, k, in) && !of_it(w, k) && class_named(w, word_at(w, k)) < 0 && !sign(w, k + 1, ':')) rows = false; /* static readonly P[] All={new P(0),new P(1)}; */
    if (!rows && (same_word(w, y, in) || anywhere(w, t + 2, z, in))) continue; /* one of its own kind */
    for (int k = 1; k + 1 < w->n; k++) many += same_word(w, k, X) && (sign(w, k - 1, 'a') || sign(w, k - 1, '>') || sign(w, k - 1, ']')) && !same_word(w, k - 1, "return") && !same_word(w, k - 1, "in") && strchr("=;,){", w->w[k + 1].k);
    if (!stays_whole(w, X)) continue;
    bool case_ = false; /* case Cmd.Forward: a switch over such numbers is seen by its names */
    for (int k = 1; k < w->n && const_; k++) if (same_word(w, k, X)) { int b = k; while (sign(w, b - 1, '.')) b -= 2; case_ |= same_word(w, b - 1, "case"); }
    if (case_) continue;
    int c = i;
    for (int d = 0; c >= 0; c--) { if (sign(w, c, '}')) d++; if (sign(w, c, '{') && d-- == 0) break; }
    int e_ = closing(w, c, w->n);
    bool asked_ = false; /* K.X from another class */
    char *of = fmt("%s.%s", in, X), *now = X, *t_;
    for (int k = 0; k < w->n && !asked_; k++) {
      if (k == c) k = e_;
      asked_ = (same_word(w, k, in) && sign(w, k + 1, '.') && same_word(w, k + 2, X) && !sign(w, k - 1, '.')) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && path_anew(word_at(w, k), of, X));
    }
    if (many != 1) { /* another one has this name too: KNames */
      int in_ = 0;
      for (int k = c; k < e_; k++) in_ += same_word(w, k, X) && (sign(w, k - 1, 'a') || sign(w, k - 1, '>') || sign(w, k - 1, ']')) && !same_word(w, k - 1, "return") && !same_word(w, k - 1, "in") && strchr("=;,){", w->w[k + 1].k);
      if (!asked_ || in_ != 1) continue;
      now = free_name(w, fmt("%s%s", in, X));
    }
    cut_words(w, o + 1, o + 1, fmt("%s %s%s", part(w, from, t), now, part(w, t + 1, z + 1)));
    for (int k = 0; k < w->n; k++) {
      if (k == from) { cut_words(w, from, z + 1, ""); k = z; continue; }
      if (same_word(w, k, X) && sign(w, k - 1, '.') && same_word(w, k - 2, in) && !sign(w, k - 3, '.')) cut_words(w, k - 2, k + 1, now);
      else if (same_word(w, k, X) && k > c && k < e_ && !of_it(w, k) && !eq(now, X)) cut_words(w, k, k + 1, now);
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') {
        char *was_ = word_at(w, k);
        t_ = path_anew(was_, of, now);
        if (k > c && k < e_ && !eq(now, X)) t_ = named_anew(t_ ? t_ : was_, X, now);
        if (t_ && !eq(t_, was_)) cut_words(w, k, k + 1, t_);
      }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_calendar(Words *w) { /* DateTime.DaysInMonth(y,m), DateTime.IsLeapYear(y) */
  bool days = false, leap = false;
  if (anywhere(w, 0, w->n, "Calendar")) return 0;
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "DateTime") && sign(w, i + 1, '.') && sign(w, i + 3, '(')) {
    if (same_word(w, i + 2, "DaysInMonth")) days = true; else if (same_word(w, i + 2, "IsLeapYear")) leap = true; else continue;
    cut_words(w, i, i + 1, "Calendar");
  }
  if (!nhabits) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, fmt("static class Calendar{public static bool IsLeapYear(int year){return year%%4==0&&(year%%100!=0||year%%400==0);}%s}\n", days ? "public static int DaysInMonth(int year,int month){if(month<1||month>12||year<1||year>9999){Console.Error.WriteLine(\"Unhandled exception. System.ArgumentOutOfRangeException: Month must be between one and twelve.\");Environment.Exit(134);}if(month==2)return IsLeapYear(year)?29:28;return month==4||month==6||month==9||month==11?30:31;}" : ""));
  (void)leap;
  return with_habits(w->s);
}
static char *each_field(Words *w) { /* public string Text="",Account=""; of a class: each of them stands on its own */
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", "volatile", "const", 0};
  nhabits = 0;
  for (int i = 0; i + 2 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"class", "struct", 0}) || !sign(w, i + 1, 'a')) continue;
    int o = find_sign(w, i, w->n, '{'), c = o < w->n ? closing(w, o, w->n) : w->n;
    if (c >= w->n) continue;
    for (int k = o + 1; k < c;) {
      int t = k, e = k;
      while (in_words(w, t, marks)) t++;
      for (; e < c && !sign(w, e, ';'); e++) if (strchr("([{", w->w[e].k)) { bool body = sign(w, e, '{') && !anywhere(w, k, e, "new") && !sign(w, e - 1, '='); e = closing(w, e, c); if (body && !sign(w, e + 1, '=')) break; }
      int n = type_end(w, t, w->n);
      if (e < c && sign(w, e, ';') && n > t && sign(w, n, 'a') && strchr("=,", w->w[n + 1].k) && !pair(w, n + 1, "=>") && next_comma(w, n, e) < e && find_sign(w, n, e, '=') < e) {
        Buf b = {0};
        put(&b, "");
        bool well = true;
        for (int a = n; a < e; a = next_comma(w, a, e) + 1) { well &= sign(w, a, 'a') && (sign(w, a + 1, '=') || sign(w, a + 1, ',') || a + 1 == e); put(&b, fmt("%s %s;", part(w, k, n), part(w, a, next_comma(w, a, e)))); }
        if (well) cut_words(w, k, e + 1, b.p);
      }
      k = e + 1;
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool at_its_ends(Words *w, char **names, int *many) { /* LinkedList<int> that is only used at its ends: a List */
  static const char *const listed[] = {"AddLast", "AddFirst", "RemoveFirst", "RemoveLast", "First", "Last", "Count", "Contains", "Clear", "Select", "Where", "ToList", "ToArray", "Any", "Sum", "Max", "Min", 0};
  bool all = !anywhere(w, 0, w->n, "LinkedListNode");
  int n = 0;
  for (int i = 0; i + 1 < w->n && all; i++) if (same_word(w, i, "LinkedList") && sign(w, i + 1, '<')) {
    int e = type_end(w, i, w->n), s = header_start(w, i);
    char *it = sign(w, e, 'a') ? word_at(w, e) : 0;
    for (int k = s; !it && k < i; k++) if (sign(w, k, 'a') && sign(w, k + 1, '=')) it = word_at(w, k);
    if (!it || n == 16) return false;
    names[n++] = it;
    all &= only_ways(w, it, listed);
    for (int k = 0; k + 3 < w->n; k++) if (same_word(w, k, it) && sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"First", "Last", 0})) all &= sign(w, k + 3, '(') || (sign(w, k + 3, '.') && same_word(w, k + 4, "Value")) || (sign(w, k + 3, '!') && sign(w, k + 4, '.') && same_word(w, k + 5, "Value")) || (sign(w, k + 3, '?') && sign(w, k + 4, '.') && same_word(w, k + 5, "Value")); /* var last=list.Last; is a node */
  }
  *many = n;
  return all;
}
static char *other_ways(Words *w) {
  nhabits = 0;
  if (anywhere(w, 0, w->n, "LinkedList") && !anywhere(w, 0, w->n, "LinkedListNode")) {
    char *names[16];
    int n = 0;
    bool all = at_its_ends(w, names, &n);
    for (int i = 0; i + 4 < w->n && all; i++) {
      if (same_word(w, i, "LinkedList")) { cut_words(w, i, i + 1, "List"); continue; }
      bool mine = false;
      for (int q = 0; q < n; q++) mine |= same_word(w, i, names[q]) && sign(w, i + 1, '.');
      if (!mine) continue;
      if (same_word(w, i + 2, "AddLast")) cut_words(w, i + 2, i + 3, "Add");
      if (same_word(w, i + 2, "AddFirst")) cut_words(w, i + 2, i + 4, "Insert(0,");
      if (same_word(w, i + 2, "RemoveFirst")) cut_words(w, i + 2, i + 5, "RemoveAt(0)");
      if (same_word(w, i + 2, "RemoveLast")) cut_words(w, i + 2, i + 5, fmt("RemoveAt(%s.Count-1)", word_at(w, i)));
      if ((same_word(w, i + 2, "First") || same_word(w, i + 2, "Last")) && sign(w, i + 3, '.') && same_word(w, i + 4, "Value")) cut_words(w, i + 1, i + 5, same_word(w, i + 2, "First") ? "[0]" : "[^1]");
    }
    if (nhabits) return with_habits(w->s);
  }
  for (int i = 1; i + 2 < w->n; i++) {
    bool begins = strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else");
    if (same_word(w, i, "new") && same_word(w, i + 1, "StringBuilder") && sign(w, i + 2, '(') && !sign(w, i + 3, ')')) { /* new StringBuilder(s.Length), new StringBuilder("a",16): how long it may get says nothing */
      int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c);
      bool size = m == c;
      for (int k = i + 3; k < c; k++) size &= sign(w, k, '0') || strchr("+*.()", w->w[k].k) != 0 || (sign(w, k, 'a') && (sign(w, k + 1, '.') || in_words(w, k, (const char *const[]){"Length", "Count", 0}) || (!of_it(w, k) && has_type(w, k, k + 1, "int"))));
      if (size && !(c == i + 4 && sign(w, i + 3, '0'))) { cut_words(w, i + 3, c, ""); i = c; continue; }
      if (m < c) { cut_words(w, m, c, ""); i = c; continue; }
      int s = i;
      while (s > 0 && !strchr(";{}", w->w[s - 1].k)) s--;
      if (!size && !(c == i + 4 && sign(w, i + 3, '"')) && sign(w, c + 1, ';') && sign(w, i - 1, '=') && sign(w, i - 2, 'a') && !sign(w, i - 3, '.') && in_words(w, s, (const char *const[]){"var", "StringBuilder", 0}) && s == i - 3) { cut_words(w, i + 3, c, ""); cut_words(w, c + 2, c + 2, fmt("%s.Append(%s);", word_at(w, i - 2), part(w, i + 3, c))); i = c; continue; }
    }
    if (same_word(w, i, "double") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"IsInfinity", "IsPositiveInfinity", "IsNegativeInfinity", 0}) && sign(w, i + 3, '(')) {
      int c = closing(w, i + 3, w->n);
      char *x = part(w, i + 4, c);
      if (same_word(w, i + 2, "IsInfinity") && !plain_path(w, i + 4, c)) continue;
      cut_words(w, i, c + 1, same_word(w, i + 2, "IsInfinity") ? fmt("(%s>double.MaxValue||%s<double.MinValue)", x, x) : same_word(w, i + 2, "IsPositiveInfinity") ? fmt("((%s)>double.MaxValue)", x) : fmt("((%s)<double.MinValue)", x));
      i = c;
      continue;
    }
    if (same_word(w, i, "using") && same_word(w, i + 1, "var") && sign(w, i + 2, 'a') && sign(w, i + 3, '=') && 0) continue;
    if (same_word(w, i, "is") && (same_word(w, i + 1, "true") || same_word(w, i + 1, "false"))) { cut_words(w, i, i + 1, "=="); continue; }
    if (sign(w, i, '(') && same_word(w, i + 1, "char") && sign(w, i + 2, ')') && sign(w, i + 3, '0') && !sign(w, i - 1, 'a')) { int n = atoi(word_at(w, i + 3)); if (n > 31 && n < 127 && n != '\'' && n != '\\') cut_words(w, i, i + 4, fmt("'%c'", n)); continue; }
    if (same_word(w, i, "Encoding") && sign(w, i + 1, '.') && (same_word(w, i + 2, "UTF8") || same_word(w, i + 2, "ASCII")) && sign(w, i + 3, '.') && same_word(w, i + 4, "GetByteCount") && sign(w, i + 5, '(')) { int c = closing(w, i + 5, w->n), b = i; if (sign(w, i - 1, '.')) b = path_start(w, i); cut_words(w, b, c + 1, fmt("(%s).Length", part(w, i + 6, c))); i = c; continue; }
    if (same_word(w, i, "Array") && sign(w, i + 1, '.') && same_word(w, i + 2, "Copy") && sign(w, i + 3, '(') && begins) { /* Array.Copy(a,b,n)  Array.Copy(a,i,b,j,n) */
      int c = closing(w, i + 3, w->n), n = 0, at[7];
      for (int k = i + 4; k < c && n < 6; k = next_comma(w, k, c) + 1) at[n++] = k;
      at[n] = c + 1;
      if ((n != 3 && n != 5) || !sign(w, c + 1, ';')) continue;
      char *a[5], *k = free_name(w, "copied");
      for (int q = 0; q < n; q++) a[q] = part(w, at[q], at[q + 1] - 1);
      if (n == 3 ? eq(a[0], a[1]) : eq(a[0], a[2])) continue;
      cut_words(w, i, c + 2, n == 3 ? fmt("for(int %s=0;%s<%s;%s++){%s[%s]=%s[%s];}", k, k, a[2], k, a[1], k, a[0], k) : fmt("for(int %s=0;%s<%s;%s++){%s[(%s)+%s]=%s[(%s)+%s];}", k, k, a[4], k, a[2], a[3], k, a[0], a[1], k));
      i = c;
      continue;
    }
    if (same_word(w, i, "int") && sign(w, i + 1, '.') && same_word(w, i + 2, "TryParse") && sign(w, i + 3, '(')) { /* x=int.TryParse(s,out int n)?n:-1; */
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), s = its_statement(w, i);
      if (!sign(w, c + 1, '?') || !same_word(w, m + 1, "out") || !(same_word(w, m + 2, "int") || same_word(w, m + 2, "var")) || !sign(w, m + 3, 'a') || m + 4 != c || !same_word(w, c + 2, word_at(w, m + 3)) || !sign(w, c + 3, ':')) continue;
      int e = c + 4;
      if (sign(w, e, '-')) e++;
      if (!(sign(w, e, '0') || sign(w, e, 'a')) || !strchr(";),", w->w[e + 1].k) || s < 0 || !plain_before(w, s, i) || bare_place(w, s)) continue;
      char *it = word_at(w, m + 3);
      cut_words(w, s, s, fmt("if(!int.TryParse(%s,out int %s)){%s=%s;}", part(w, i + 4, m), it, it, part(w, c + 4, e + 1)));
      cut_words(w, i, e + 1, it);
      return with_habits(w->s);
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), z = 0;
    if (c >= w->n) continue;
    if (same_word(w, i + 1, "Split")) { char *now = one_separator(w, i + 2, &z); if (now) { cut_words(w, i + 1, z, now); i = z; } continue; }
    if (same_word(w, i + 1, "Union") && next_comma(w, i + 3, c) == c) { cut_words(w, i + 1, i + 2, "Concat"); cut_words(w, c + 1, c + 1, ".Distinct()"); continue; }
    if ((same_word(w, i + 1, "Except") || same_word(w, i + 1, "Intersect")) && sign(w, i + 3, 'a') && path_end(w, i + 3) == c - 1) { char *x = free_name(w, "other"); cut_words(w, i + 1, c + 1, fmt("Where(%s=>%s%s.Contains(%s)).Distinct()", x, same_word(w, i + 1, "Except") ? "!" : "", part(w, i + 3, c), x)); i = c; continue; }
    int b = path_start(w, i);
    if (!sign(w, c + 1, ';') || !(b > 0 && (strchr("{};)", w->w[b - 1].k) || same_word(w, b - 1, "else")))) continue;
    if (same_word(w, i + 1, "TryAdd") && (z = next_comma(w, i + 3, c)) < c) { char *m = part(w, b, i), *k = part(w, i + 3, z); cut_words(w, b, c + 2, fmt(bare_place(w, b) ? "{if(!%s.ContainsKey(%s)){%s[%s]=%s;}}" : "if(!%s.ContainsKey(%s)){%s[%s]=%s;}", m, k, m, k, part(w, z + 1, c))); i = c; continue; }
    if ((same_word(w, i + 1, "UnionWith") || same_word(w, i + 1, "ExceptWith")) && !eq(part(w, b, i), part(w, i + 3, c))) { char *x = free_name(w, "one"); cut_words(w, b, c + 2, fmt("foreach(var %s in %s){%s.%s(%s);}", x, part(w, i + 3, c), part(w, b, i), same_word(w, i + 1, "UnionWith") ? "Add" : "Remove", x)); i = c; continue; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
