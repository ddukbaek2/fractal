/* what newer C# is written with: n is >=11 and <=13, Array.IndexOf(names,s) is int m and >=0, [GeneratedRegex(...)], throw Bad(line), record Num(double Value,int Line):Expr(Line), args switch{["add",_]=>...} */
static bool only_asks(Words *w, int a, int b) { /* working it out twice changes nothing */
  static const char *const asks[] = {"IndexOf", "LastIndexOf", "Count", "Trim", "CompareTo", "Compare", "CompareOrdinal", "Abs", "Max", "Min", "Sum", "First", "Last", "StartsWith", "EndsWith", "Contains", "ContainsKey", 0};
  for (int k = a; k < b; k++) if (sign(w, k, '(') && sign(w, k - 1, 'a') && k > a && !in_words(w, k - 1, asks)) return false;
  return true;
}
static int pattern_end(Words *w, int a) { /* behind >=11 and <=13 or 0. a: there is none */
  int k = a;
  for (;;) {
    while (same_word(w, k, "not")) k++;
    if (strchr("<>", w->w[k].k) && w->w[k].k) k += 1 + sign(w, k + 1, '=');
    k += sign(w, k, '-');
    if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
    else if (sign(w, k, '{') || sign(w, k, '[')) k = closing(w, k, w->n) + 1;
    else if (sign(w, k, '0')) { k++; if (sign(w, k, '.') && sign(w, k + 1, '0') && w->w[k].from == w->w[k - 1].to) k += 2; }
    else if (sign(w, k, '"') || sign(w, k, '\'')) k++;
    else if (sign(w, k, 'a')) { k++; while (sign(w, k, '.') && sign(w, k + 1, 'a')) k += 2; }
    else return a;
    if (!in_words(w, k, (const char *const[]){"and", "or", 0})) return k < w->n ? k : a;
    k++;
  }
}
static char *twice_in(Words *w) {
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "if") && sign(w, i + 1, '(') && sign(w, i + 2, '(') && closing(w, i + 2, w->n) == closing(w, i + 1, w->n) - 1) { /* if((a&&b)) */
    int c = closing(w, i + 2, w->n);
    nhabits = 0;
    cut_words(w, i + 2, i + 3, "");
    cut_words(w, c, c + 1, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *no_ranges(Words *w) {
  for (int i = 1; i + 3 < w->n; i++) { /* x is int m and >=0: x is int m&&m is >=0 */
    if (!same_word(w, i, "is") || !sign(w, i + 1, 'a') || !sign(w, i + 2, 'a') || !same_word(w, i + 3, "and") || in_words(w, i + 1, (const char *const[]){"not", "null", "and", "or", 0}) || in_words(w, i + 2, (const char *const[]){"and", "or", 0})) continue;
    char *name = word_at(w, i + 2);
    nhabits = 0;
    cut_words(w, i + 3, i + 4, fmt("&&%s is", name));
    return with_habits(w->s);
  }
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "is")) continue;
    int o = i + 1, e = pattern_end(w, o);
    bool plain = !strchr("<>-(0\"'[", w->w[o + same_word(w, o, "not")].k); /* x is null, x is Num n, x is Color.Red: known already */
    for (int k = o; k < e; k++) if (in_words(w, k, (const char *const[]){"and", "or", 0})) plain = false;
    if (e <= o || plain || sign(w, e, 'a') || (sign(w, o, '(') && false)) continue;
    int a = value_start(w, i);
    if (a < 1) continue;
    while (a > 1 && op_strength(w, a - 1) >= 2) { int p = value_start(w, a - 1); if (p < 0) break; a = p; }
    if (sign(w, a - 1, '-') && !op_strength(w, a - 1)) a--;
    int parts_ = 1;
    for (int k = o; k < e; k++) parts_ += in_words(w, k, (const char *const[]){"and", "or", 0}) || sign(w, k, '[');
    if (parts_ > 1 && !only_asks(w, a, i)) continue;
    bool all = false, simple = path_end(w, a) == i - 1;
    char *of = simple ? part(w, a, i) : fmt("(%s)", part(w, a, i)), *x = asked_one(w, o, e, of, &all);
    if (!x || all) continue;
    nhabits = 0;
    cut_words(w, a, e, fmt("(%s)", x));
    return with_habits(w->s);
  }
  return 0;
}
static bool null_before(Words *w, int s, int a, const char *name) { /* xs!=null in front of it */
  for (int k = s; k + 2 < a; k++) if (same_word(w, k, name) && (sign(w, k + 1, '!') || same_word(w, k + 1, "is"))) return true;
  return false;
}
static char *no_int_named(Words *w) { /* if(s.IndexOf('-') is int d&&d>=0): d stands in front of the if. what is asked is an int and never null */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !in_words(w, i + 1, (const char *const[]){"int", "var", "long", "double", 0}) || !sign(w, i + 2, 'a') || in_words(w, i + 2, (const char *const[]){"and", "or", 0})) continue;
    int s = its_statement(w, i), a = value_start(w, i);
    if (s < 0 || a < 1 || !same_word(w, s, "if")) continue;
    while (a > 1 && op_strength(w, a - 1) >= 2) { int p = value_start(w, a - 1); if (p < 0) break; a = p; }
    char *T = guess(w, a, i), *name = word_at(w, i + 2);
    if (!T && sign(w, i - 1, ')')) { int o = i - 1; for (int d = 0; o > a; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; } if (o > a && in_words(w, o - 1, (const char *const[]){"IndexOf", "LastIndexOf", "CompareTo", "Count", "FindIndex", 0})) T = "int"; }
    if (!T || !number_rank(T) || T[strlen(T) - 1] == '?' || !only_asks(w, a, i)) continue;
    for (int k = a; k < i; k++) if (sign(w, k, '[') || (sign(w, k, '.') && sign(w, k - 1, 'a') && plain_before(w, s, a) == false && sign(w, a - 1, '&') && null_before(w, s, a, word_at(w, k - 1)))) T = 0; /* xs!=null&&xs.Count is int n */
    if (!T) continue;
    int e = statement_end(w, s, w->n);
    bool els = sign(w, s - 1, 'a') && same_word(w, s - 1, "else"), wrap = els || bare_place(w, s);
    while (same_word(w, e, "else")) { int x = statement_end(w, e + 1, w->n); if (x <= e) break; e = x; }
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", wrap ? "{" : "", name, part(w, a, i)));
    if (sign(w, i + 3, '&') && sign(w, i + 4, '&')) cut_words(w, a, i + 5, "");
    else cut_words(w, a, i + 3, "true");
    if (wrap) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *catch_kinds(Words *w) { /* catch(Exception e) when(e is IOException or FormatException){...}: catch(IOException e){...}catch(FormatException e){...} */
  for (int i = 0; i + 8 < w->n; i++) {
    if (!same_word(w, i, "catch") || !sign(w, i + 1, '(') || !sign(w, i + 3, 'a') || !sign(w, i + 4, ')') || !same_word(w, i + 5, "when") || !sign(w, i + 6, '(')) continue;
    int c = closing(w, i + 6, w->n), o = c + 1, z = closing(w, o, w->n), k = i + 7;
    if (z >= w->n || !sign(w, o, '{') || !same_word(w, k, word_at(w, i + 3)) || !same_word(w, k + 1, "is")) continue;
    Buf b = {0};
    put(&b, "");
    int many = 0;
    for (k += 2; k < c; k += 2, many++) {
      if (!sign(w, k, 'a') || in_words(w, k, (const char *const[]){"not", "null", 0}) || !(k + 1 == c || same_word(w, k + 1, "or"))) { many = -99; break; }
      put(&b, fmt("catch(%s %s)%s", word_at(w, k), word_at(w, i + 3), part(w, o, z + 1)));
    }
    if (many < 1) continue;
    nhabits = 0;
    cut_words(w, i, z + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static bool and_only(Words *w, int a, int b) { /* a&&b&&c: no || and no ?: outside of ( ) */
  for (int k = a; k < b; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; } if (pair(w, k, "||") || sign(w, k, '?') || pair(w, k, "=>") || (sign(w, k, '=') && !sign(w, k - 1, '=') && !sign(w, k + 1, '=') && !strchr("!<>", w->w[k - 1].k))) return false; }
  return true;
}
static int last_and(Words *w, int a, int b) { /* the && in front of the part of a&&b&&c that has an out in it. -1: it is the first one */
  int at = -1;
  for (int k = a; k < b; k++) {
    if (same_word(w, k, "out")) return at;
    if (pair(w, k, "&&")) at = k++;
    else if (strchr("([{", w->w[k].k)) { int c = closing(w, k, b); if (anywhere(w, k, c, "out")) return at; k = c; }
  }
  return -1;
}
static char *outs_apart(Words *w) { /* return a&&b&&int.TryParse(s,out n)&&n>0;: if(!(a&&b))return false;return int.TryParse(s,out n)&&n>0;   if(a&&(!int.TryParse(s,out n)||n>9))...: if(a){if(!...)...} */
  static Thrower f[400];
  int n = -1;
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "out") && sign(w, i + 1, 'a')) { /* out Row? row: a class can be null anyway */
    int k = i + 2;
    if (sign(w, k, '<')) k = type_end(w, i + 1, w->n), k -= sign(w, k - 1, '?');
    if (sign(w, k, '?') && sign(w, k + 1, 'a') && !number_rank(word_at(w, i + 1)) && !in_words(w, i + 1, (const char *const[]){"bool", "char", "DateTime", "DateOnly", "TimeSpan", "decimal", 0})) cut_words(w, k, k + 1, " ");
  }
  if (nhabits) return with_habits(w->s);
  for (int i = 0; i + 3 < w->n; i++) {
    if (same_word(w, i, "return") || (pair(w, i, "=>") && sign(w, i - 1, ')'))) {
      bool arrow = sign(w, i, '=');
      int a = i + 1 + arrow, z = find_sign(w, a, w->n, ';'), at;
      if (z >= w->n || !anywhere(w, a, z, "out") || !and_only(w, a, z) || (at = last_and(w, a, z)) < 0) continue;
      if (n < 0) n = functions_of(w, f, 400);
      int k = around_it(f, n, i);
      if (k < 0 || !same_word(w, f[k].type, "bool") || (arrow && f[k].open != i)) continue;
      bool inside = false; /* of a lambda */
      if (!arrow) for (int q = f[k].open + 2 * sign(w, f[k].open, '='); q < i; q++) inside |= pair(w, q, "=>") && sign(w, q + 2, '{') && closing(w, q + 2, w->n) > i;
      if (inside) continue;
      char *new_ = fmt("if(!(%s))return false;return %s;", part(w, a, at), part(w, at + 2, z));
      nhabits = 0;
      cut_words(w, i, z + 1, arrow || bare_place(w, i) ? fmt("{%s}", new_) : new_);
      return with_habits(w->s);
    }
    if (same_word(w, i, "if") && sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n), at, e;
      if (c >= w->n || !anywhere(w, i, c, "out") || !and_only(w, i + 2, c) || (at = last_and(w, i + 2, c)) < 0) continue;
      if (!sign(w, at + 2, '(') || closing(w, at + 2, c) != c - 1) continue; /* a plain part is known already */
      e = statement_end(w, i, w->n);
      if (e <= c || same_word(w, e, "else")) continue;
      int then = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) + 1 : statement_end(w, c + 1, w->n);
      if (then < e && same_word(w, then, "else")) { /* if(a&&(xs.TryGetValue(k,out n)))X else Y: Y is for both of them */
        bool block = sign(w, c + 1, '{');
        int from = c + 1 + block, stop = then - block, last = last_statement(w, from, stop), y = then + 1;
        char *A = part(w, i + 2, at), *B = part(w, at + 3, c - 1), *X = fmt(block ? "%s" : "{%s}", part(w, c + 1, then)), *Y = part(w, y, e);
        bool leaves = last >= from && in_words(w, last, (const char *const[]){"return", "throw", "continue", "break", 0});
        if (!leaves && strlen(Y) > 4000) continue;
        char *all = leaves ? fmt("if(%s){if(%s)%s}%s", A, B, X, sign(w, y, '{') && closing(w, y, w->n) == e - 1 ? part(w, y + 1, e - 1) : Y) : fmt("if(%s){if(%s)%s else %s}else %s", A, B, X, Y, Y);
        nhabits = 0;
        cut_words(w, i, e, bare_place(w, i) ? fmt("{%s}", all) : all);
        return with_habits(w->s);
      }
      nhabits = 0;
      cut_words(w, at, at + 3, "){if(");
      cut_words(w, c - 1, c, "");
      cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *none_of(Words *w, int e) { /* enum Color{Red=1,None=0}: the one that is 0. 0: there is none */
  int o = find_sign(w, e, w->n, '{'), c = closing(w, o, w->n);
  long at = 0;
  for (int a = o + 1; a < c; at++) {
    int z = next_comma(w, a, c);
    if (!sign(w, a, 'a')) return 0;
    if (sign(w, a + 1, '=')) { if (!sign(w, a + 2, '0') || z != a + 3) return 0; at = strtol(word_at(w, a + 2), 0, 0); }
    if (!at) return word_at(w, a);
    a = z + 1;
  }
  return 0;
}
static char *default_of(Words *w, char *T) { /* what default is of a type. 0: not known */
  if (!T || !*T) return 0;
  size_t m = strlen(T);
  if (T[m - 1] == '?' || T[m - 1] == ']' || eq(T, "string") || strchr(T, '<')) return "null";
  if (eq(T, "int") || eq(T, "long") || eq(T, "byte") || eq(T, "short") || eq(T, "uint") || eq(T, "ulong")) return "0";
  if (eq(T, "double") || eq(T, "float")) return "0.0";
  if (eq(T, "decimal")) return "0m";
  if (eq(T, "bool")) return "false";
  if (eq(T, "DateTime") || eq(T, "DateOnly")) return fmt("new %s(1,1,1)", T);
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i + 1, T)) {
    if (same_word(w, i, "enum")) { char *Z = none_of(w, i + 1); return Z ? fmt("%s.%s", T, Z) : 0; }
    if (in_words(w, i, (const char *const[]){"class", "interface", 0})) return "null";
    if (same_word(w, i, "record")) return "null";
    if (same_word(w, i, "struct")) {
      Buf b = {0};
      int o = i + 2, c;
      put(&b, fmt("new %s(", T));
      if (sign(w, o, '(')) for (c = closing(w, o, w->n), o++; o < c;) { /* record struct P(int X,int Y) */
        int e = comma_between(w, o, c);
        char *each = sign(w, e - 1, 'a') ? default_of(w, close_up(part(w, o, e - 1))) : 0;
        if (!each) return 0;
        put(&b, fmt("%s%s", each, e < c ? "," : ""));
        o = e + 1;
      }
      put(&b, ")");
      return b.p;
    }
  }
  return 0;
}
static char *no_static_get(Words *w) { /* static List<int> Ns{get;}=[1,2];: static readonly List<int> Ns=[1,2]; */
  nhabits = 0;
  for (int i = 3; i + 6 < w->n; i++) {
    if (!sign(w, i, '{') || !same_word(w, i + 1, "get") || !sign(w, i + 2, ';') || !sign(w, i + 3, '}') || !sign(w, i + 4, '=') || !sign(w, i - 1, 'a')) continue;
    int s = type_before(w, i - 1), h = s - 1;
    while (h > 0 && in_words(w, h, (const char *const[]){"public", "private", "internal", "protected", 0})) h--;
    if (s < 1 || !same_word(w, h, "static")) continue;
    cut_words(w, h, h + 1, "static readonly");
    cut_words(w, i, i + 4, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *text_called(char *t, const char *of, const char *X, const char *new_) { /* $"{K.Size}": $"{K.Size()}", and where X is given $"{Size}" too. 0: it is not there */
  Buf b = {0};
  bool any = false;
  int deep = 0;
  put(&b, "");
  for (int i = 0; t[i]; i++) {
    if (t[i] == '{') { if (!deep && t[i + 1] == '{') { put(&b, "{{"); i++; continue; } deep++; }
    if (t[i] == '}' && deep) deep--;
    const char *old = 0;
    if (deep && !(i && (name_sign(t[i - 1]) || t[i - 1] == '.'))) old = !strncmp(t + i, of, strlen(of)) && !name_sign(t[i + strlen(of)]) ? of : X && !strncmp(t + i, X, strlen(X)) && !name_sign(t[i + strlen(X)]) ? X : 0;
    if (old && t[i + strlen(old)] != '(') { put(&b, fmt("%s%s()", old == of ? slice(of, 0, (int)(strrchr(of, '.') + 1 - of)) : "", new_)); i += (int)strlen(old) - 1; any = true; }
    else put_n(&b, t + i, 1);
  }
  return any ? b.p : 0;
}
static bool chained_later(Words *w, int p, const char *V) { /* t.Max(e=>...) t.Select(...) behind p */
  static const char *const later[] = {"Select", "SelectMany", "Where", "Max", "Min", "Sum", "Average", "Any", "All", "First", "FirstOrDefault", "Last", "Count", "MaxBy", "MinBy", "Skip", "Take", "OrderBy", "OrderByDescending", "ToDictionary", "Find", "GroupBy", 0};
  for (int k = p; k + 3 < w->n; k++) if (same_word(w, k, V) && !of_it(w, k) && sign(w, k + 1, '.') && in_words(w, k + 2, later) && sign(w, k + 3, '(') && !sign(w, k + 4, ')')) return true;
  return false;
}
static char *pairs_kept(Words *w) { /* var tally=wins.OrderBy(e=>e.Key).ToList(); and tally.Max(e=>e.Key.Length) later on: a list of record Pair1(string Key,int Value) */
  static const char *const chain[] = {"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Where", "Take", "Skip", "ToList", "ToArray", "Reverse", 0};
  for (int i = 4; i + 3 < w->n; i++) {
    if (!sign(w, i, '.') || !in_words(w, i + 1, chain) || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i), p = i;
    if (a < 3 || !sign(w, a - 1, '=') || !sign(w, a - 2, 'a') || !same_word(w, a - 3, "var")) continue;
    while (sign(w, p, '.') && in_words(w, p + 1, chain) && sign(w, p + 2, '(')) p = closing(w, p + 2, w->n) + 1;
    if (!sign(w, p, ';') || !chained_later(w, p, word_at(w, a - 2))) continue;
    char *T = guess(w, a, i), *K, *V;
    if (!T || !(has_front(T, "Dictionary<") || has_front(T, "SortedDictionary<")) || !(K = type_arg(T, 0)) || !(V = type_arg(T, 1)) || *K == '(' || *V == '(') continue;
    int q = 1, top = 0;
    while (anywhere(w, 0, w->n, fmt("Pair%d", q))) q++;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    char *all = free_name(w, "all_pairs"), *each = free_name(w, "each_pair");
    nhabits = 0;
    cut_words(w, top, top, fmt("record Pair%d(%s Key,%s Value);\n", q, K, V));
    cut_words(w, a - 3, a - 3, fmt("var %s=new List<Pair%d>();foreach(var %s in %s){%s.Add(new Pair%d(%s.Key,%s.Value));}", all, q, each, part(w, a, i), all, q, each, each));
    cut_words(w, a, i, all);
    return with_habits(w->s);
  }
  return 0;
}
static char *listed_sets(Words *w) { /* HashSet<int> Used{get;}=[];  HashSet<int> s=[1,2]: new HashSet<int>{1,2} */
  nhabits = 0;
  for (int i = 0; i + 5 < w->n; i++) {
    if (same_word(w, i, "Dictionary") && sign(w, i + 1, '<')) { /* Dictionary<int,bool> Pages{get;}=[]; */
      int t = type_end(w, i, w->n), k = t + 1;
      if (sign(w, k, '{') && same_word(w, k + 1, "get")) k = closing(w, k, w->n) + 1;
      if (sign(w, t, 'a') && sign(w, k, '=') && sign(w, k + 1, '[') && sign(w, k + 2, ']') && sign(w, k + 3, ';')) cut_words(w, k + 1, k + 3, fmt("new %s()", close_up(part(w, i, t))));
      continue;
    }
    if (!same_word(w, i, "HashSet") || !sign(w, i + 1, '<')) continue;
    int t = type_end(w, i, w->n), k = t + 1;
    if (!sign(w, t, 'a')) continue;
    if (sign(w, k, '{') && same_word(w, k + 1, "get")) k = closing(w, k, w->n) + 1;
    if (!sign(w, k, '=') || !sign(w, k + 1, '[')) continue;
    int c = closing(w, k + 1, w->n);
    if (!sign(w, c + 1, ';')) continue;
    cut_words(w, k + 1, c + 1, fmt("new %s%s", close_up(part(w, i, t)), c == k + 2 ? "()" : fmt("{%s}", part(w, k + 2, c))));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *filled_fields(Words *w) { /* class R{HashSet<int> Ns=new(){1,2};}: Ns=MadeNs(); and a static function that gives it */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"HashSet", "Dictionary", 0}) || !sign(w, i + 1, '<')) continue;
    int t = type_end(w, i, w->n), k = t + 1, from = header_start(w, i), c = i;
    if (!sign(w, t, 'a')) continue;
    if (sign(w, k, '{') && same_word(w, k + 1, "get")) k = closing(w, k, w->n) + 1;
    if (!sign(w, k, '=') || !same_word(w, k + 1, "new")) continue;
    int z = find_sign(w, k, w->n, ';'), o = find_sign(w, k, z, '{'), q = find_sign(w, k, z, '(');
    if (z >= w->n || (o >= z && (q >= z || sign(w, q + 1, ')')))) continue;
    for (int d = 0; c > 0; c--) { if (sign(w, c, '}')) d++; if (sign(w, c, '{') && d-- == 0) break; }
    bool holds = false, still = false;
    for (int m = header_start(w, c); m < c; m++) holds |= in_words(w, m, (const char *const[]){"class", "struct", "record", 0});
    for (int m = from; m < i; m++) still |= same_word(w, m, "static");
    if (!holds || still) continue;
    char *T = close_up(part(w, i, t)), *made = free_name(w, fmt("Made%s", word_at(w, t))), *v = part(w, k + 1, z);
    if (q < z && !sign(w, q + 1, ')') && same_word(w, k + 2, "HashSet")) v = "0;"; /* new HashSet<int>(new[]{1,2}) */
    else if (sign(w, k + 2, '(')) v = sign(w, k + 3, ')') ? fmt("new %s%s", T, part(w, k + 4, z)) : fmt("new %s%s", T, part(w, k + 2, z));
    nhabits = 0;
    cut_words(w, k + 1, z, fmt("%s()", made));
    cut_words(w, z + 1, z + 1, eq(v, "0;") ? fmt("static %s %s(){var made=%s;return made;}", T, made, part(w, k + 1, z)) : fmt("static %s %s(){return %s;}", T, made, v));
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_or_false(Words *w) { /* a||seen.GetValueOrDefault(k), a map of bool: a||(seen.ContainsKey(k)&&seen[k]) */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, '.') || !same_word(w, i + 1, "GetValueOrDefault") || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i), c = closing(w, i + 2, w->n);
    if (a < 0 || c >= w->n || next_comma(w, i + 3, c) < c) continue;
    char *T = guess(w, a, i), *V = T && has_front(T, "Dictionary<") ? type_arg(T, 1) : 0, *D = part(w, a, i), *k = part(w, i + 3, c);
    if (!V || !eq(V, "bool") || strchr(D, '(') || strchr(k, '(')) continue;
    nhabits = 0;
    cut_words(w, a, c + 1, fmt("(%s.ContainsKey(%s)&&%s[%s])", D, k, D, k));
    return with_habits(w->s);
  }
  return 0;
}
static char *compared_apart(Words *w) { /* string.CompareOrdinal(Key(a,true),Key(b,true)): Compared(Key(a,true),Key(b,true)), and a function that compares them */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "string") || !sign(w, i + 1, '.') || !same_word(w, i + 2, "CompareOrdinal") || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c);
    if (c >= w->n || m >= c || next_comma(w, m + 1, c) < c || !(find_sign(w, i + 4, m, '(') < m || find_sign(w, m, c, '(') < c)) continue;
    char *K = class_around(w, i), *by = free_name(w, "Compared");
    int at = *K ? class_named(w, K) : -1, o = at < 0 ? w->n : find_sign(w, at, w->n, '{');
    if (o >= i) continue;
    nhabits = 0;
    for (int k = i; k + 3 < w->n; k++) { /* and all the others of this class */
      if (!same_word(w, k, "string") || !sign(w, k + 1, '.') || !same_word(w, k + 2, "CompareOrdinal") || !sign(w, k + 3, '(') || !eq(class_around(w, k), K)) continue;
      cut_words(w, k, k + 3, by);
    }
    cut_words(w, o + 1, o + 1, fmt("static int %s(string a,string b){return string.CompareOrdinal(a,b);}", by));
    return with_habits(w->s);
  }
  return 0;
}
static char *no_make_names(Words *w) { /* static void MakeIndex(...){...} next to class Index: make_index is what makes an Index. BuildIndex */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    char *F = word_at(w, f[k].name);
    if (strncmp(F, "Make", 4) || !isupper((unsigned char)F[4]) || class_named(w, F + 4) < 0) continue;
    return named_anew(w->s, F, free_name(w, fmt("Build%s", F + 4)));
  }
  return 0;
}
static char *no_ignored_case(Words *w) { /* s.StartsWith(t,StringComparison.OrdinalIgnoreCase): s.ToLowerInvariant().StartsWith(t.ToLowerInvariant()) */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"StartsWith", "EndsWith", "Contains", "IndexOf", "LastIndexOf", 0}) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c), a = value_start(w, i);
    if (c >= w->n || m >= c || a < 0 || !same_word(w, m + 1, "StringComparison") || !sign(w, m + 2, '.') || m + 4 != c || !strstr(word_at(w, m + 3), "IgnoreCase") || sign(w, i - 1, '?')) continue;
    char *x = part(w, i + 3, m);
    bool plain = sign(w, i + 3, 'a') && value_end(w, i + 3, m) == m;
    if (m == i + 4 && sign(w, i + 3, '"') && *x == '"' && !strchr(x, '\\')) for (char *t = x; *t; t++) { if ((unsigned char)*t > 127) goto other; *t = (char)tolower((unsigned char)*t); }
    else { other: x = fmt(plain || m == i + 4 ? "%s.ToLowerInvariant()" : "(%s).ToLowerInvariant()", part(w, i + 3, m)); }
    nhabits = 0;
    cut_words(w, i, c, fmt(".ToLowerInvariant().%s(%s", word_at(w, i + 1), x));
    return with_habits(w->s);
  }
  return 0;
}
static char *no_last_ones(Words *w) { /* xs.SkipLast(1): xs.Take(Math.Max(0,xs.Count()-1))   xs.TakeLast(2): xs.Skip(...) */
  for (int i = 1; i + 3 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{string.Join(", ",ws.SkipLast(1))}" */
      char *t = word_at(w, i), *at = strstr(t, ".SkipLast("), *other = strstr(t, ".TakeLast(");
      bool skip = at && (!other || at < other);
      if (!skip) at = other;
      if (!at) continue;
      int k = (int)(at - t), a = k, z = k + 10, d = 1;
      while (a > 0 && (name_sign(t[a - 1]) || t[a - 1] == '.')) a--;
      while (t[z] && d) { d += t[z] == '(' ? 1 : t[z] == ')' ? -1 : 0; z++; }
      if (a == k || d || !strchr("({, ", t[a - 1])) continue;
      char *xs = slice(t, a, k), *T = guess_text(w, i, xs);
      if (!T) continue;
      nhabits = 0;
      cut_words(w, i, i + 1, fmt("%s%s.%s(Math.Max(0,%s.%s-(%s)))%s", slice(t, 0, a), xs, skip ? "Take" : "Skip", xs, strchr(T, ']') && T[strlen(T) - 1] == ']' ? "Length" : has_front(T, "IEnumerable") ? "Count()" : "Count", slice(t, k + 10, z - 1), t + z));
      return with_habits(w->s);
    }
    bool skip = same_word(w, i + 1, "SkipLast");
    if (!sign(w, i, '.') || !(skip || same_word(w, i + 1, "TakeLast")) || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i), e = closing(w, i + 2, w->n);
    if (a < 0 || e >= w->n) continue;
    char *T = guess(w, a, i), *xs = part(w, a, i);
    if (!T) continue;
    nhabits = 0;
    bool plain = true; /* or what gives the list is asked for twice */
    for (int k = a; k < i; k++) plain &= sign(w, k, 'a') || sign(w, k, '.');
    if (!plain) {
      int s = its_statement(w, a);
      bool maybe_ = false; /* where it might not be asked for at all */
      for (int k = s; k >= 0 && k < a; k++) maybe_ |= sign(w, k, '?') || pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "=>") || pair(w, k, "++");
      if (s < 0 || bare_place(w, s) || maybe_ || in_words(w, s, (const char *const[]){"while", "for", 0})) continue;
      char *all = free_name(w, "listed");
      cut_words(w, s, s, fmt("var %s=%s;", all, xs));
      cut_words(w, a, i, all);
      return with_habits(w->s);
    }
    cut_words(w, i + 1, e, fmt("%s(Math.Max(0,%s.%s-(%s))", skip ? "Take" : "Skip", xs, T[strlen(T) - 1] == ']' ? "Length" : has_front(T, "IEnumerable") ? "Count()" : "Count", part(w, i + 3, e)));
    return with_habits(w->s);
  }
  return 0;
}
static char *no_static_props(Words *w) { /* static int Size=>3;  static bool Any{get{...}}: static int Size()=>3; and each K.Size is K.Size() */
  for (int i = 3; i + 3 < w->n; i++) {
    bool arrow = pair(w, i + 1, "=>"), gets = sign(w, i + 1, '{') && same_word(w, i + 2, "get") && (sign(w, i + 3, '{') || pair(w, i + 3, "=>"));
    if (!sign(w, i, 'a') || !(arrow || gets) || !(sign(w, i - 1, 'a') || type_ends(w, i - 1))) continue;
    int s = type_before(w, i), h = s - 1;
    while (h > 0 && in_words(w, h, (const char *const[]){"public", "private", "internal", "protected", "new", 0})) h--;
    if (s < 1 || !same_word(w, h, "static")) continue;
    char *X = word_at(w, i), *K = class_around(w, i), *of = fmt("%s.%s", K, X), *t, *Y = X;
    if (in_words(w, i, (const char *const[]){"Any", "All", "Count", "Length", "First", "Last", "Max", "Min", "Sum", "Average", "Keys", "Values", "Key", "Value", 0})) Y = free_name(w, fmt("%sOf", X)); /* xs.Any() is something else */
    int c = i, e = 0;
    for (int d = 0; c >= 0; c--) { if (sign(w, c, '}')) d++; if (sign(w, c, '{') && d-- == 0) break; }
    if (c < 0 || !*K || !isupper((unsigned char)*X)) continue;
    e = closing(w, c, w->n);
    nhabits = 0;
    if (gets) {
      int z = closing(w, i + 1, w->n), q = sign(w, i + 3, '{') ? closing(w, i + 3, w->n) : z - 1;
      if (q + 1 != z || (!sign(w, i + 3, '{') && !sign(w, q, ';'))) continue; /* a set too */
      cut_words(w, i, z + 1, fmt("%s()%s", Y, part(w, i + 3, q + 1)));
      for (int k = i + 3; k < q; k++) if (same_word(w, k, X)) c = -1;
      if (c < 0) continue;
      c = i; /* what stands before it was seen below */
      for (int d = 0; c >= 0; c--) { if (sign(w, c, '}')) d++; if (sign(w, c, '{') && d-- == 0) break; }
      h = z;
    } else { cut_words(w, i, i + 1, fmt("%s()", Y)); h = i; }
    bool bad = false;
    for (int k = 0; k < w->n && !bad; k++) {
      if (k == i) { k = h; continue; }
      bool in = k > c && k < e;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { if ((t = text_called(word_at(w, k), of, in ? X : 0, Y))) cut_words(w, k, k + 1, t); continue; }
      if (!same_word(w, k, X) || sign(w, k + 1, '(')) continue;
      if (of_it(w, k)) { if (same_word(w, k - 2, K) && !of_it(w, k - 2)) cut_words(w, k, k + 1, fmt("%s()", Y)); continue; }
      if (!in || (sign(w, k + 1, '=') && !pair(w, k + 1, "==")) || (sign(w, k + 1, ':') && strchr("{,(", w->w[k - 1].k))) continue;
      if (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "case", "is", "and", "or", "not", "else", "throw", "when", "await", 0})) { bad = true; break; } /* a type, or one of its own with this name */
      cut_words(w, k, k + 1, fmt("%s%s()", sign(w, k - 1, 'a') ? " " : "", Y));
    }
    if (!bad) return with_habits(w->s);
  }
  return 0;
}
static char *no_default(Words *w) { /* date=default;  return default;  int n=default; */
  static Thrower f[400];
  for (int i = 2; i + 3 < w->n; i++) {
    if (same_word(w, i, "default") && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && sign(w, i + 3, ')') && none_said_(w, i + 2)) { /* default(Color) */
      char *Z = default_of(w, word_at(w, i + 2));
      if (Z) { nhabits = 0; cut_words(w, i, i + 4, Z); return with_habits(w->s); }
    }
    if (!same_word(w, i, "default") || !sign(w, i + 1, ';')) continue;
    char *T = 0;
    if (same_word(w, i - 1, "return")) { int n = functions_of(w, f, 400), k = around_it(f, n, i); if (k >= 0) T = close_up(part(w, f[k].type, f[k].name)); }
    else if (sign(w, i - 1, '=') && sign(w, i - 2, 'a')) { int s = sign(w, i - 3, '.') ? -1 : type_before(w, i - 2); T = s >= 0 ? close_up(part(w, s, i - 2)) : guess(w, value_start(w, i - 1), i - 1); }
    char *new_ = default_of(w, T);
    if (!new_) continue;
    nhabits = 0;
    cut_words(w, i, i + 1, same_word(w, i - 1, "return") ? fmt(" %s", new_) : new_);
    return with_habits(w->s);
  }
  return 0;
}
static char *several_named(Words *w) { /* xs.Select(p=>(p.Name,Older:p.Age+1)): xs.Select(p=>new Made1(p.Name,p.Age+1)), and record Made1(string Name,int Older); */
  for (int i = 1; i + 8 < w->n; i++) {
    if (!sign(w, i, '.') || !same_word(w, i + 1, "Select") || !sign(w, i + 2, '(')) continue;
    int o = sign(w, i + 3, 'a') && pair(w, i + 4, "=>") ? i + 6 : sign(w, i + 3, '(') && sign(w, i + 7, ')') && pair(w, i + 8, "=>") ? i + 10 : -1; /* x=>(...)  (x,i)=>(...) */
    if (o < 0) continue;
    if (o == i + 10 && same_word(w, value_start(w, i) - 1, "in") && (sign(w, i - 1, ')') || (sign(w, o + 1, 'a') && sign(w, o + 2, ',') && sign(w, o + 3, 'a') && sign(w, o + 4, ')')))) continue; /* foreach(var (n,s) in xs.Where(...).Select((s,n)=>(n,s))): counted_each */
    if (o == i + 10 && sign(w, i - 1, ')')) { /* Load(p).Select((x,i)=>...): the list has a name first */
      int a = value_start(w, i), s = a < 0 ? -1 : its_statement(w, a);
      if (s >= 0 && !bare_place(w, s) && plain_before(w, s, a) && !in_words(w, s, (const char *const[]){"while", "for", 0})) {
        char *all = free_name(w, "listed");
        nhabits = 0;
        cut_words(w, s, s, fmt("var %s=%s;", all, part(w, a, i)));
        cut_words(w, a, i, all);
        return with_habits(w->s);
      }
    }
    if (!sign(w, o, '(')) continue;
    int c = closing(w, o, w->n), end = closing(w, i + 2, w->n), n = 0;
    if (c != end - 1 || next_comma(w, o + 1, c) >= c) continue;
    bool told = false; /* IEnumerable<(Item Item,Sup Sup)> Joined()=>...: these are the names */
    int tail = 0; /* =>xs.Select(g=>(g.Key,g.Count())).OrderBy(x=>x.Key);: the names of the function come behind it */
    for (int k = 1; k + 3 < i && !told; k++) {
      if (!sign(w, k, '<') || !sign(w, k + 1, '(')) continue;
      int t = closing(w, k + 1, w->n) + 1, s = its_statement(w, i);
      if (!sign(w, t, '>') || !sign(w, t + 1, 'a') || !sign(w, t + 2, '(')) continue;
      int b = closing(w, t + 2, w->n) + 1, z = sign(w, b, '{') ? closing(w, b, w->n) : pair(w, b, "=>") ? find_sign(w, b, w->n, ';') : 0;
      told = i > b && i < z && (sign(w, b, '{') ? s > 0 && same_word(w, s, "return") : value_start(w, i) == b + 2) && (sign(w, end + 1, ';') || (sign(w, end + 1, '.') && in_words(w, end + 2, (const char *const[]){"ToList", "ToArray", 0}) && sign(w, end + 5, ';')));
      if (!told && i > b && i < z && (sign(w, b, '{') ? s > 0 && same_word(w, s, "return") && value_start(w, i) == s + 1 : value_start(w, i) == b + 2)) {
        int m = end + 1;
        while (sign(w, m, '.') && in_words(w, m + 1, (const char *const[]){"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Where", "Take", "Skip", "Reverse", 0}) && sign(w, m + 2, '(')) m = closing(w, m + 2, w->n) + 1;
        if (m > end + 1 && (sign(w, m, ';') || (sign(w, m, '.') && in_words(w, m + 1, (const char *const[]){"ToList", "ToArray", 0}) && sign(w, m + 4, ';')))) tail = m;
      }
    }
    if (!told) { /* new Life(xs.Select(t=>(t.x,t.y))), where Life(IEnumerable<(int,int)> cells): that one has its names */
      int z = end + 1, a = value_start(w, i), k = 0;
      if (sign(w, z, '.') && in_words(w, z + 1, (const char *const[]){"ToList", "ToArray", 0}) && sign(w, z + 2, '(')) z += 4;
      int oc = a > 0 && strchr(",)", w->w[z].k) && strchr("(,", w->w[a - 1].k) ? opens_at(w, a - 1) : 0;
      if (a > 0 && sign(w, a - 1, '(')) oc = strchr(",)", w->w[z].k) ? a - 1 : 0;
      if (oc > 0 && sign(w, oc, '(')) {
        for (int q = oc + 1, e; (e = next_comma(w, q, closing(w, oc, w->n))) < a; q = e + 1) k++;
        char *P = asked_there(w, oc, k);
        told = P && strstr(P, "<(");
        int of = !told && sign(w, oc - 1, 'a') && same_word(w, oc - 2, "new") ? class_named(w, word_at(w, oc - 1)) : -1; /* record Both(int Sum,IEnumerable<(string,int)> Parts); new Both(n,xs.Select(p=>(p.Name,p.Off))) */
        if (of > 0 && same_word(w, of - 1, "record") && sign(w, of + 1, '(')) for (int q = of + 2, z = closing(w, of + 1, w->n), e, m = 0; q < z; q = e + 1, m++) { e = comma_between(w, q, z); if (m == k) told = strstr(close_up(part(w, q, e)), "<(") != 0; }
      }
    }
    if (!told && sign(w, o + 1, 'a') && sign(w, o + 2, ':')) { /* (string Sku,int Qty) Best()=>...Select(g=>(Sku:g.Key,Qty:g.Count())).First(): it is that one */
      static Thrower f[400];
      int g = around_it(f, functions_of(w, f, 400), i), at = g < 0 ? -1 : f[g].type;
      if (at >= 0 && sign(w, at, 'a') && sign(w, at + 1, '<') && sign(w, at + 2, '(')) at += 2; /* IEnumerable<(int R,int C)> */
      if (at >= 0 && sign(w, at, '(') && !f[g].maker) {
        int z = closing(w, at, w->n), a = at + 1, k = o + 1;
        told = true;
        for (; a < z && k < c; a = comma_between(w, a, z) + 1, k = next_comma(w, k, c) + 1) told &= sign(w, k + 1, ':') && eq(word_at(w, comma_between(w, a, z) - 1), word_at(w, k));
        told &= a >= z && k >= c;
      }
    }
    if (!told) { /* (int,int)[] all=...Select(j=>(i,j)).ToArray(): it has no names, and nobody asks for .i or .j */
      int many = 0, bare = 0;
      bool asked = false;
      for (int k = o + 1; k < c && !asked; k = next_comma(w, k, c) + 1, many++) {
        int e = next_comma(w, k, c);
        asked = sign(w, k, 'a') && sign(w, k + 1, ':');
        if (!asked && sign(w, e - 1, 'a') && (sign(w, e - 2, '.') || e == k + 1)) for (int q = 1; q < w->n && !asked; q++) asked = (same_word(w, q, word_at(w, e - 1)) && of_it(w, q) && !(q > o && q < c)) || (sign(w, q, '"') && w->s[w->w[q].from] == '$' && strstr(word_at(w, q), fmt(".%s", word_at(w, e - 1))));
      }
      for (int k = 1; k + 3 < w->n && !asked; k++) { /* where one is written without names */
        if (!sign(w, k, '(') || !strchr("a<({};,", w->w[k - 1].k) || in_words(w, k - 1, calls_no_)) continue;
        int z = closing(w, k, w->n), n_ = 0;
        if (!(sign(w, z + 1, '[') || sign(w, z + 1, '>') || (sign(w, z + 1, 'a') && !sign(w, k - 1, '(') && !same_word(w, k - 1, "var") && !same_word(w, z + 1, "in") && !in_words(w, z + 1, (const char *const[]){"is", "switch", "with", "when", 0})))) continue;
        bool types = true;
        for (int a = k + 1; a < z && types; a = comma_between(w, a, z) + 1, n_++) types = whole_type(w, a, w->n) == comma_between(w, a, z) && sign(w, a, 'a');
        if (types && n_ == many) bare++;
      }
      told = !asked && bare > 0;
    }
    if (told) continue;
    Buf has = {0}, given = {0};
    put(&has, "");
    put(&given, "");
    char *names[8];
    bool well = true;
    for (int a = o + 1; a < c && well; a = next_comma(w, a, c) + 1, n++) {
      int z = next_comma(w, a, c), v = a + 2 * (sign(w, a, 'a') && sign(w, a + 1, ':'));
      if (n == 8) { well = false; break; }
      char *N = v > a ? word_at(w, a) : sign(w, z - 1, 'a') && path_end(w, a) == z - 1 && z - 1 > a ? word_at(w, z - 1) : 0, *T = guess(w, v, z);
      if (!N && z - 1 == a && sign(w, a, 'a')) for (int k = 2; k < w->n && !N; k++) if (same_word(w, k, word_at(w, a)) && sign(w, k - 1, '.') && strchr("a])", w->w[k - 2].k) && !sign(w, k + 1, '(')) N = word_at(w, a); /* (x,i): p.x */
      bool same = false;
      for (int k = 0; k < n && N; k++) same |= same_letters(names[k], N);
      if (!N || same) N = fmt("Item%d", n + 1);
      names[n] = N;
      T = T ? close_up(T) : 0;
      if (!T || eq(T, "var") || *T == '(') { well = false; break; }
      put(&has, fmt("%s%s %s", n ? "," : "", T, N));
      put(&given, fmt("%s%s", n ? "," : "", part(w, v, z)));
    }
    if (!well || n < 2) continue;
    char *name = 0;
    for (int k = 0; k + 2 < w->n && !name; k++) if (same_word(w, k, "record") && has_front(word_at(w, k + 1), "Made") && sign(w, k + 2, '(') && eq(close_up(part(w, k + 3, closing(w, k + 2, w->n))), close_up(has.p))) name = word_at(w, k + 1);
    bool there = name != 0;
    for (int q = 1; !name; q++) if (!anywhere(w, 0, w->n, fmt("Made%d", q))) name = fmt("Made%d", q);
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{') || (same_word(w, m, "record") && m)) { top = sign(w, m, '{') ? header_start(w, m) : m; while (top > 0 && in_words(w, top - 1, (const char *const[]){"public", "sealed", "internal", "abstract", "readonly", 0})) top--; break; }
    nhabits = 0;
    if (tail) {
      Buf all = {0};
      char *each = free_name(w, "row_");
      put(&all, fmt(".Select(%s=>(", each));
      for (int k = 0; k < n; k++) put(&all, fmt("%s%s.%s", k ? "," : "", each, names[k]));
      put(&all, "))");
      cut_words(w, tail, tail, all.p);
    }
    if (!there) cut_words(w, top, top, fmt("record %s(%s);\n", name, has.p));
    cut_words(w, o, c + 1, fmt("new %s(%s)", name, given.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *own_try_parse(Words *w) { /* static bool TryParse(string s,out P p) of the program: TryReadIt */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    if (!same_word(w, f[k].name, "TryParse")) continue;
    char *C = class_around(w, f[k].name), *new_ = free_name(w, "TryReadIt");
    if (!C) continue;
    nhabits = 0;
    for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, "TryParse") && sign(w, i + 1, '(')) {
      char *at = class_around(w, i);
      if (sign(w, i - 1, '.') ? same_word(w, i - 2, C) : at && eq(at, C)) cut_words(w, i, i + 1, new_);
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_empty(Words *w) { /* string.Empty: "" */
  nhabits = 0;
  for (int i = 0; i + 2 < w->n; i++) if (in_words(w, i, (const char *const[]){"string", "String", 0}) && sign(w, i + 1, '.') && same_word(w, i + 2, "Empty") && !of_it(w, i)) cut_words(w, i, i + 3, "\"\"");
  return nhabits ? with_habits(w->s) : 0;
}
static bool second_there(Words *w, int i) { /* the size of int price=3,size=4; */
  if (!sign(w, i - 1, ',') || !strchr("=,;", w->w[i + 1].k)) return false;
  int s = its_statement(w, i), e = s < 0 ? -1 : type_end(w, s, w->n);
  return s >= 0 && e > s && e < i && sign(w, e, 'a') && strchr("=,", w->w[e + 1].k) && opens_at(w, i - 1) == opens_at(w, s) && !in_words(w, s, (const char *const[]){"return", "new", "case", "yield", 0});
}
static char *like_functions(Words *w) { /* var heading=...;Heading(heading.X);: both would be heading. the variable becomes headingIt */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) for (int k = 0; k < n; k++) {
    char *F = word_at(w, f[k].name);
    if (!isupper((unsigned char)*F) || !anywhere(w, f[g].open, f[g].end, F)) continue;
    char *x = fmt("%c%s", tolower((unsigned char)*F), F + 1);
    int at = -1;
    for (int i = f[g].o + 1; i < f[g].end && at < 0; i++) if (same_word(w, i, x) && (sign(w, i - 1, 'a') || strchr(">]?,(", w->w[i - 1].k)) && !in_words(w, i - 1, (const char *const[]){"return", "in", "is", "new", "case", 0}) && strchr("=;,)", w->w[i + 1].k) && !pair(w, i + 1, "==") && (declared(w, f[g].o, f[g].end, x) || second_there(w, i) || (sign(w, i - 1, '?') && strchr("=;", w->w[i + 1].k)))) at = i;
    int from = at < 0 ? -1 : find_sign(w, at, f[g].end, ';');
    bool taken = false;
    for (int i = f[g].o + 1; i < f[g].c; i++) if (same_word(w, i, x) && strchr(",)=", w->w[i + 1].k) && (sign(w, i - 1, 'a') || strchr(">]?)", w->w[i - 1].k)) && !same_word(w, i - 1, "in")) { taken = true; at = i; from = f[g].c; } /* int Price(int price,int size) */
    for (int i = f[g].open; i + 1 < f[g].end && !taken; i++) if (same_word(w, i, x) && !of_it(w, i) && ((same_word(w, i + 1, "in") && sign(w, i - 1, 'a')) || pair(w, i + 1, "=>")) && (at < 0 || i < from)) at = from = i; /* foreach(var name in ..)  name=>Name(name) */
    if (at < 0) continue;
    bool called = false;
    for (int i = at + 1; i < f[g].end; i++) called |= (same_word(w, i, F) && sign(w, i + 1, '(') && !sign(w, i - 1, '.') && i > from) || (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", F)));
    if (!called) continue;
    int c = class_around(w, f[g].name) ? class_named(w, class_around(w, f[g].name)) : -1;
    if (c >= 0 && !taken) { int o = find_sign(w, c, w->n, '{'), e = closing(w, o, w->n); bool field = false; for (int i = o + 1; i < e && !field; i++) { if (sign(w, i, '{') || sign(w, i, '(')) { i = closing(w, i, e); continue; } field = same_word(w, i, x) && !sign(w, i - 1, '.') && strchr("=;", w->w[i + 1].k); } if (field) continue; }
    nhabits = 0;
    char *new_ = free_name(w, fmt("%sIt", x));
    cut_words(w, f[g].o, f[g].end, named_anew(part(w, f[g].o, f[g].end), x, new_));
    if (taken) for (int i = 1; i + 2 < w->n; i++) if ((i < f[g].o || i >= f[g].end) && same_word(w, i, x) && sign(w, i + 1, ':') && strchr("(,", w->w[i - 1].k)) { int o = opens_at(w, i - 1); if (sign(w, o, '(') && same_word(w, o - 1, word_at(w, f[g].name))) cut_words(w, i, i + 1, new_); } /* Price(size:3) */
    return with_habits(w->s);
  }
  return 0;
}
static char *chain_type(Words *w, int a, int b) { /* cards.OrderBy(...).ToArray(): Card[] */
  static const char *const same[] = {"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Where", "Distinct", "Reverse", "Take", "Skip", "TakeWhile", "SkipWhile", "Concat", "DistinctBy", 0};
  bool array = same_word(w, b - 3, "ToArray"), list = same_word(w, b - 3, "ToList");
  int e = a;
  if ((!array && !list) || !sign(w, a, 'a')) return 0;
  while (sign(w, e, 'a') && sign(w, e + 1, '.') && !sign(w, e + 3, '(')) e += 2;
  char *T = guess(w, a, e + 1);
  T = T ? each_of(T) : 0;
  for (int k = e + 1; k < b - 4; k = closing(w, k + 2, b) + 1) if (!sign(w, k, '.') || !in_words(w, k + 1, same) || !sign(w, k + 2, '(')) return 0;
  return !T ? 0 : array ? fmt("%s[]", T) : fmt("List<%s>", T);
}
static char *either_way(Words *w) { /* var ys=many?xs.OrderBy(x=>x.A).ToList():xs.Where(x=>x.B>0).ToList();: List<X> ys;if(many)ys=...;else ys=...; */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '=') || pair(w, i, "==") || pair(w, i, "=>") || !sign(w, i - 1, 'a')) continue;
    int s = same_word(w, i - 2, "var") ? i - 2 : type_before(w, i - 1), z = find_sign(w, i, w->n, ';');
    if (s < 1 || z >= w->n || !strchr("{};", w->w[s - 1].k)) continue;
    int q = find_question(w, i + 1, z), d = 0, m = q + 1;
    if (q <= i || q >= z || sign(w, q + 1, '?') || sign(w, q + 1, '.') || sign(w, q - 1, '?')) continue;
    for (; m < z; m++) { if (strchr("([{", w->w[m].k)) { m = closing(w, m, z); continue; } if (sign(w, m, '?') && !sign(w, m + 1, '.') && !sign(w, m + 1, '?') && !sign(w, m - 1, '?')) d++; if (sign(w, m, ':') && d-- == 0) break; }
    bool lambda = false;
    for (int k = q; k < z; k++) lambda |= pair(w, k, "=>");
    for (int k = i; k < q; k++) if (pair(w, k, "=>")) lambda = false;
    if (m >= z || !lambda) continue;
    char *T = same_word(w, s, "var") ? guess(w, q + 1, m) : part(w, s, i - 1), *name = word_at(w, i - 1);
    if (!T) T = guess(w, m + 1, z);
    if (!T) T = chain_type(w, q + 1, m);
    if (!T) T = chain_type(w, m + 1, z);
    if (!T || !*T || *T == '(') continue;
    nhabits = 0;
    cut_words(w, s, z + 1, fmt("%s %s;if(%s){%s=%s;}else{%s=%s;}", T, name, part(w, i + 1, q), name, part(w, q + 1, m), name, part(w, m + 1, z)));
    return with_habits(w->s);
  }
  return 0;
}
static char *compared_places(Words *w) { /* int c=h[a].CompareTo(h[b]);: int c=h[a]<h[b]?-1:h[a]>h[b]?1:0; */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "CompareTo") || !sign(w, i - 1, '.') || !sign(w, i - 2, ']') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = its_statement(w, i);
    if (c >= w->n || a < 0 || s < 0 || !only_asks(w, a, i - 1) || !only_asks(w, i + 2, c)) continue;
    char *T = guess(w, a, i - 1), *x = part(w, a, i - 1), *y = path_end(w, i + 2) == c - 1 || value_end(w, i + 2, c) == c ? part(w, i + 2, c) : fmt("(%s)", part(w, i + 2, c));
    if (!T || !(number_rank(T) || eq(T, "char"))) continue;
    bool alone = (sign(w, a - 1, '=') || same_word(w, a - 1, "return")) && sign(w, c + 1, ';');
    nhabits = 0;
    cut_words(w, a, c + 1, fmt(alone ? "%s<%s?-1:%s>%s?1:0" : "(%s<%s?-1:%s>%s?1:0)", x, y, x, y));
    return with_habits(w->s);
  }
  return 0;
}
static char *group_items(Words *w) { /* g.Sum(x=>x.N) of a GroupOf1: g.Items.Sum(x=>x.N)   foreach(var x in g): in g.Items   g.Count(): g.Items.Count */
#define GROUP_(a, b) ((T_ = guess(w, a, b)) && has_front(no_ask(T_), "GroupOf"))
  char *T_;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(')) {
      int a = value_start(w, i);
      if (a < 0 || !GROUP_(a, i)) continue;
      if (same_word(w, i + 1, "Count") && sign(w, i + 3, ')')) cut_words(w, i, i + 4, ".Items.Count");
      else cut_words(w, i, i + 1, ".Items.");
      return with_habits(w->s);
    }
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{g.Key}: {g.Count()}" */
      char *t = word_at(w, i);
      bool in = false;
      for (int k = 2; t[k]; k++) {
        if (t[k] == '{') { if (t[k + 1] == '{') k++; else in = true; continue; }
        if (t[k] == '}') in = false;
        if (!in || !(islower((unsigned char)t[k]) || t[k] == '_') || name_sign(t[k - 1]) || t[k - 1] == '.') continue;
        int e = k, m;
        while (name_sign(t[e])) e++;
        for (m = e + 1; t[e] == '.' && name_sign(t[m]); m++) {}
        if (t[e] == '.' && m > e + 1 && t[m] == '(' && (T_ = guess_text(w, i, slice(t, k, e))) && has_front(no_ask(T_), "GroupOf")) {
          bool count = !strncmp(t + e, ".Count()", 8);
          cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, e), count ? ".Items.Count" : ".Items", t + e + (count ? 8 : 0)));
          return with_habits(w->s);
        }
        k = e - 1;
      }
      continue;
    }
    if (same_word(w, i, "in") && sign(w, i + 1, 'a')) { /* foreach(var x in g) */
      int e = path_end(w, i + 1) + 1;
      if (!sign(w, e, ')') || !GROUP_(i + 1, e)) continue;
      cut_words(w, e, e, ".Items");
      return with_habits(w->s);
    }
    if (sign(w, i, 'a') && strchr("(,", w->w[i - 1].k) && strchr("),", w->w[i + 1].k)) { /* string.Join(",",g)  new List<P>(g) */
      int o = i - 1;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && d-- == 0) break; }
      if (o < 1 || !(same_word(w, o - 1, "Join") || (sign(w, o - 1, '>') && type_ends(w, o - 1))) || !GROUP_(i, i + 1)) continue;
      cut_words(w, i + 1, i + 1, ".Items");
      return with_habits(w->s);
    }
  }
  return 0;
#undef GROUP_
}
static char *groups_kept(Words *w) { /* var gs=xs.GroupBy(x=>x.K).OrderByDescending(g=>g.Count()).ToList(); and gs.Select(...) later on: a list of a class with Key and Items */
  static const char *const chain[] = {"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Where", "Take", "Skip", "ToList", "ToArray", "Reverse", 0};
  if (strstr(w->s, "class GroupOf")) { char *more = group_items(w); if (more) return more; }
  for (int i = 4; i + 6 < w->n; i++) {
    if (!sign(w, i, '.') || !same_word(w, i + 1, "GroupBy") || !sign(w, i + 2, '(') || !sign(w, i + 3, 'a') || !pair(w, i + 4, "=>") || sign(w, i + 6, '{')) continue;
    int c = closing(w, i + 2, w->n), a = value_start(w, i), p = c + 1;
    if (c >= w->n || next_comma(w, i + 3, c) < c || a < 3 || !sign(w, a - 1, '=') || !sign(w, a - 2, 'a') || !same_word(w, a - 3, "var")) continue;
    while (sign(w, p, '.') && in_words(w, p + 1, chain) && sign(w, p + 2, '(')) p = closing(w, p + 2, w->n) + 1;
    if (!sign(w, p, ';')) continue;
    char *V = word_at(w, a - 2), *x = word_at(w, i + 3);
    bool chained_ = false;
    for (int k = p; k + 3 < w->n; k++) chained_ |= same_word(w, k, V) && !of_it(w, k) && sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Select", "SelectMany", "Where", "Max", "Min", "Sum", "Any", "All", "First", "FirstOrDefault", "Count", "MaxBy", "MinBy", "Skip", "Take", "OrderBy", "OrderByDescending", 0}) && sign(w, k + 3, '(') && !sign(w, k + 4, ')');
    for (int k = p; k + 1 < w->n; k++) chained_ |= same_word(w, k, V) && !of_it(w, k) && sign(w, k + 1, '['); /* gs[0].Count() */
    if (!chained_) continue;
    char *L = guess(w, a, i), *T = L ? each_of(L) : 0, *K = lambda_gives(w, i + 3, c);
    if (!T || !K || *T == '(' || *K == '(' || has_front(T, "GroupOf")) continue;
    int q = 1;
    while (anywhere(w, 0, w->n, fmt("GroupOf%d", q))) q++;
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    char *all = free_name(w, "all_groups"), *at = free_name(w, "group_at"), *g = free_name(w, "one_group"), *k_ = free_name(w, "group_key");
    nhabits = 0;
    cut_words(w, top, top, fmt("class GroupOf%d{public %s Key;public List<%s> Items=new List<%s>();public GroupOf%d(%s key){Key=key;}}\n", q, K, T, T, q, K));
    cut_words(w, a - 3, a - 3, fmt("var %s=new List<GroupOf%d>();var %s=new Dictionary<%s,GroupOf%d>();foreach(var %s in %s){%s %s=%s;if(!%s.ContainsKey(%s)){var %s=new GroupOf%d(%s);%s[%s]=%s;%s.Add(%s);}%s[%s].Items.Add(%s);}", all, q, at, K, q, x, part(w, a, i), K, k_, part(w, i + 6, c), at, k_, g, q, k_, at, k_, g, all, g, at, k_, x));
    cut_words(w, a, c + 1, p == c + 1 ? fmt("%s", all) : all);
    return with_habits(w->s);
  }
  return 0;
}
static char *arrays_asked(Words *w) { /* Array.IndexOf(xs,x): xs.IndexOf(x) */
  static const char *const all[][2] = {{"IndexOf", "IndexOf"}, {"LastIndexOf", "LastIndexOf"}, {"FindIndex", "FindIndex"}, {"FindLastIndex", "FindLastIndex"}, {"Find", "FirstOrDefault"}, {"FindLast", "LastOrDefault"}, {"Exists", "Any"}, {"TrueForAll", "All"}, {"FindAll", "Where"}};
  if (class_named(w, "Array") >= 0) return 0;
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Array") || of_it(w, i) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), z = next_comma(w, i + 4, c), q = 0;
    while (q < 9 && !same_word(w, i + 2, all[q][0])) q++;
    if (q == 9 || c >= w->n || z >= c || next_comma(w, z + 1, c) < c) continue;
    char *xs = part(w, i + 4, z);
    if (path_end(w, i + 4) != z - 1 && value_end(w, i + 4, c) != z) xs = fmt("(%s)", xs);
    cut_words(w, i, c + 1, fmt("%s.%s(%s)%s", xs, all[q][1], part(w, z + 1, c), q == 8 ? ".ToArray()" : ""));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *switch_to_ifs(Words *w) { /* switch(args){case ["add",var x]:...break;default:...}: if(args.Length==2&&args[0]=="add"){...}else{...} */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '(')) continue;
    int a = i + 2, b = closing(w, i + 1, w->n), o = b + 1, c = closing(w, o, w->n), n = 0;
    if (!sign(w, o, '{') || c >= w->n) continue;
    bool needs = false, well = true;
    for (int k = o + 1; k < c; k++) { if (same_word(w, k, "case") && (strchr("[{(<>", w->w[k + 1].k) || in_words(w, k + 1, (const char *const[]){"var", "not", 0}) || in_words(w, k + 2, (const char *const[]){"or", "and", 0}))) needs = true; if (same_word(w, k, "case") && strchr("0\"'", w->w[k + 1].k) && same_word(w, k + 2, "when")) needs = true; if (same_word(w, k, "case") && sign(w, k + 2, '.') && same_word(w, path_end(w, k + 1) + 1, "when")) needs = true; if (strchr("([{", w->w[k].k)) k = closing(w, k, c); }
    if (!needs) continue;
    char *of[6];
    if (path_end(w, a) == b - 1) of[n++] = part(w, a, b);
    else if (next_comma(w, a, b) < b) for (int k = a; k < b; k = next_comma(w, k, b) + 1) { int z = next_comma(w, k, b); if (n == 6 || !only_asks(w, k, z)) { well = false; break; } of[n++] = path_end(w, k) == z - 1 ? part(w, k, z) : fmt("(%s)", part(w, k, z)); }
    else continue;
    Buf out = {0};
    char *other = 0;
    int many = 0;
    put(&out, "");
    for (int k = o + 1; k < c && well;) {
      Buf q = {0};
      int labels = 0;
      bool plain = false;
      put(&q, "");
      nbound_ = 0;
      while (well && (same_word(w, k, "case") || same_word(w, k, "default"))) {
        if (same_word(w, k, "default")) { plain = true; k += 2; continue; }
        int e = k + 1, when = 0;
        while (e < c && !sign(w, e, ':')) { if (same_word(w, e, "when")) when = e; e = strchr("([{", w->w[e].k) ? closing(w, e, c) + 1 : e + 1; }
        int end = when ? when : e;
        Buf one = {0};
        put(&one, "");
        binding_ = true;
        if (end == k + 2 && same_word(w, k + 1, "_")) {}
        else if (n == 1 && end == k + 3 && same_word(w, k + 1, "var") && binds(w, k + 1, end, of[0])) {}
        else if (n == 1) { bool any = false; char *x = asked_one(w, k + 1, end, of[0], &any); well = x != 0; if (x) put(&one, x); }
        else if (sign(w, k + 1, '(') && closing(w, k + 1, c) == end - 1) {
          int m = 0;
          for (int p = k + 2; p < end - 1 && well; p = next_comma(w, p, end - 1) + 1, m++) {
            int t = next_comma(w, p, end - 1);
            bool any = false;
            if (m >= n) { well = false; break; }
            if (binds(w, p, t, of[m])) continue;
            char *x = asked_one(w, p, t, of[m], &any);
            well = x != 0;
            if (x && !any) put(&one, fmt("%s%s", *one.p ? "&&" : "", x));
          }
          well &= m == n;
        } else well = false;
        binding_ = false;
        if (when) put(&one, fmt("%s(%s)", *one.p ? "&&" : "", with_bound(part(w, when + 1, e), 0)));
        if (labels++ && nbound_) well = false;
        if (!*one.p) plain = true;
        else put(&q, fmt("%s%s", labels > 1 ? "||" : "", one.p));
        k = e + 1;
      }
      int from = k, last = k;
      while (k < c && !same_word(w, k, "case") && !(same_word(w, k, "default") && sign(w, k + 1, ':'))) { last = k; int z = statement_end(w, k, c); if (z <= k) { well = false; break; } k = z; }
      if (!well || k == from) { well = false; break; }
      bool ends = same_word(w, last, "break");
      if (!ends && !in_words(w, last, (const char *const[]){"return", "throw", "continue", 0}) && !(sign(w, last, '{'))) { well = false; break; }
      int to = ends ? last : k;
      if (sign(w, last, '{') && !ends) { /* case 1:{...break;} */
        int z = closing(w, last, c);
        if (same_word(w, z - 2, "break")) { if (last != from) { well = false; break; } from = last + 1; to = z - 2; }
      }
      for (int y = from; y < to; y++) { /* a break of the switch in the middle */
        if (in_words(w, y, (const char *const[]){"for", "foreach", "while", "do", "switch", 0})) { y = statement_end(w, y, c) - 1; continue; }
        if (same_word(w, y, "break")) well = false;
      }
      char *body = part(w, from, to);
      for (int y = 0; y < nbound_; y++) if (anywhere(w, from, to, bound_[y])) { /* [var a,..var rest]: what is left is cut out once. a value that the case can change is read before */
        int root = 0;
        while (name_sign(bound_to_[y][root])) root++;
        char *R = slice(bound_to_[y], 0, root);
        if (!strstr(bound_to_[y], "..") && root && !anywhere(w, from, to, R) && told_before(w, i, R) > 0) continue;
        bool again = false;
        for (int u = 0; u < w->n; u++) again |= (u < o || u >= c) && same_word(w, u, bound_[y]) && !of_it(w, u);
        char *own = again ? free_name(w, fmt("%s_", bound_[y])) : bound_[y];
        body = fmt("var %s=%s;%s", own, bound_to_[y], again ? named_anew(body, bound_[y], own) : body);
        for (int u = y; u + 1 < nbound_; u++) { bound_[u] = bound_[u + 1]; bound_to_[u] = bound_to_[u + 1]; }
        nbound_--;
        y--;
      }
      body = with_bound(body, 0);
      if (plain) other = body;
      else put(&out, fmt("%sif(%s){%s}", many++ ? "else " : "", q.p, body));
    }
    if (!well || !many) continue;
    if (other) put(&out, fmt("else{%s}", other));
    nhabits = 0;
    cut_words(w, i, c + 1, bare_place(w, i) ? fmt("{%s}", out.p) : out.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *first_or(Words *w) { /* xs.FirstOrDefault(x=>x>4,-1): xs.Where(x=>x>4).Concat(new int[]{-1}).First() */
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"FirstOrDefault", "LastOrDefault", "SingleOrDefault", 0}) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c);
    if (c >= w->n || m >= c) continue;
    int s = value_start(w, i);
    if (s < 0 || !strstr(part(w, i + 3, m), "=>")) continue; /* FirstOrDefault(-1) has one value */
    char *T = guess(w, s, i), *asks = part(w, i + 3, m), *else_ = part(w, m + 1, c);
    T = T ? each_of(T) : 0;
    if (eq(else_, "null") || eq(else_, "default")) cut_words(w, m, c, "");
    else if (!T) continue;
    else if (same_word(w, i + 1, "LastOrDefault")) cut_words(w, s, c + 1, fmt("new %s[]{%s}.Concat(%s.Where(%s)).Last()", T, else_, part(w, s, i), asks));
    else cut_words(w, i, c + 1, fmt(".Where(%s).Concat(new %s[]{%s}).First()", asks, T, else_));
    return with_habits(w->s);
  }
  return 0;
}
static char *compared_by(Words *w) { /* var ys=xs.OrderBy(x=>x.N,Comparer<string>.Create(By)).ToList(): var ys=xs.ToList();ys.Sort((a_,b_)=>By(a_.N,b_.N)); */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"OrderBy", "OrderByDescending", 0}) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c), k = m + 1, s = its_statement(w, i), a = value_start(w, i);
    if (m < c && same_word(w, k, "Comparer") && s < 0) { /* =>names.OrderBy(...);: {return names.OrderBy(...);} */
      static Thrower f[400];
      int n = functions_of(w, f, 400), g = around_it(f, n, i);
      if (g < 0 || !sign(w, f[g].open, '=') || same_word(w, f[g].type, "void")) continue;
      int e = f[g].end - 1;
      if (!sign(w, e, ';')) continue;
      nhabits = 0;
      cut_words(w, f[g].open, e + 1, fmt("{return %s;}", part(w, f[g].open + 2, e)));
      return with_habits(w->s);
    }
    if (m >= c || !same_word(w, k, "Comparer") || !sign(w, k + 1, '<') || s < 0 || a < 0 || !sign(w, i + 3, 'a') || !pair(w, i + 4, "=>")) continue;
    int t = type_end(w, k, c);
    if (!sign(w, t, '.') || !same_word(w, t + 1, "Create") || !sign(w, t + 2, '(') || closing(w, t + 2, c) != c - 1) continue;
    char *x = word_at(w, i + 3), *key = part(w, i + 6, m), *K = part(w, k + 2, t - 1), *list = free_name(w, "sorted_"), *by;
    int f = t + 3;
    char *A = free_name(w, "a_"), *B = free_name(w, "b_"), *ka = named_anew(key, x, A), *kb = named_anew(key, x, B);
    if (same_word(w, i + 1, "OrderByDescending")) { char *q = ka; ka = kb; kb = q; }
    if (sign(w, f, 'a') && path_end(w, f) == c - 2) by = fmt("%s(%s,%s)", part(w, f, c - 1), ka, kb);
    else if (sign(w, f, '(') && sign(w, f + 1, 'a') && sign(w, f + 2, ',') && sign(w, f + 3, 'a') && sign(w, f + 4, ')') && pair(w, f + 5, "=>") && !sign(w, f + 7, '{')) { /* (a,b)=>b.CompareTo(a) */
      char *p = word_at(w, f + 1), *q = word_at(w, f + 3), *P = fmt("(%s)", ka), *Q = fmt("(%s)", kb);
      by = named_anew(named_anew(part(w, f + 7, c - 1), p, "\1"), q, "\2");
      Buf b = {0};
      put(&b, "");
      for (char *z = by; *z; z++) { if (*z == 1) put(&b, eq(key, x) ? ka : P); else if (*z == 2) put(&b, eq(key, x) ? kb : Q); else put_n(&b, z, 1); }
      by = b.p;
    } else continue;
    (void)K;
    bool wrap = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    if (wrap && e <= s) continue;
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s.ToList();%s.Sort((%s,%s)=>%s);", wrap ? "{" : "", list, part(w, a, i), list, A, B, by));
    bool more = sign(w, c + 1, '.') && in_words(w, c + 2, (const char *const[]){"ToList", 0}) && sign(w, c + 3, '(') && sign(w, c + 4, ')');
    cut_words(w, a, more ? c + 5 : c + 1, list);
    if (wrap) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *made_regex(Words *w) { /* [GeneratedRegex(@"\d+")] private static partial Regex Digits();: private static readonly Regex DigitsRegex=new Regex(@"\d+"); */
  for (int i = 0; i + 8 < w->n; i++) {
    if (!sign(w, i, '[') || !same_word(w, i + 1, "GeneratedRegex") || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), r = c + 2;
    while (in_words(w, r, (const char *const[]){"private", "public", "internal", "protected", "static", "partial", 0})) r++;
    if (!sign(w, c + 1, ']') || !same_word(w, r, "Regex") || !sign(w, r + 1, 'a') || !(sign(w, r + 2, '(') || sign(w, r + 2, '{'))) return 0;
    int e = closing(w, r + 2, w->n) + 1;
    e += sign(w, e, ';');
    char *name = word_at(w, r + 1), *new_ = free_name(w, fmt("%sRegex", name));
    nhabits = 0;
    cut_words(w, i, e, fmt("private static readonly Regex %s=new Regex(%s);", new_, part(w, i + 3, c)));
    for (int k = 0; k < w->n; k++) if (same_word(w, k, name) && (k < i || k > e)) {
      if (sign(w, r + 2, '(')) { if (sign(w, k + 1, '(') && sign(w, k + 2, ')')) cut_words(w, k, k + 3, new_); }
      else cut_words(w, k, k + 1, new_);
    }
    return with_habits(w->s);
  }
  for (int i = 1; i + 4 < w->n; i++) if (same_word(w, i, "Regex") && sign(w, i + 1, 'a') && sign(w, i + 2, '=') && same_word(w, i - 1, "readonly")) { /* static class Patterns{public static readonly Regex Head=...;}: it goes to where Main is */
    char *C = class_around(w, i), *M = 0, *name = word_at(w, i + 1);
    int main_ = 0, e = find_sign(w, i, w->n, ';') + 1, from = i, many = 0;
    for (int k = 0; k + 1 < w->n; k++) { if (same_word(w, k, "Main") && sign(w, k + 1, '(')) main_ = k; many += sign(w, k, 'a') && same_word(w, k, name) && same_word(w, k - 1, "Regex"); }
    if (!C || !main_ || !(M = class_around(w, main_)) || eq(M, C)) continue;
    while (in_words(w, from - 1, (const char *const[]){"private", "public", "internal", "static", "readonly", 0})) from--;
    char *new_ = many > 1 || declared(w, class_named(w, M), w->n, name) ? free_name(w, fmt("%s%s", C, name)) : name;
    int o = find_sign(w, class_named(w, M), w->n, '{');
    nhabits = 0;
    cut_words(w, o + 1, o + 1, fmt("public static readonly Regex %s%s", new_, part(w, i + 2, e)));
    cut_words(w, from, e, "");
    for (int k = 1; k < w->n; k++) if (same_word(w, k, name) && !(k >= from && k < e)) {
      bool of = sign(w, k - 1, '.') && same_word(w, k - 2, C), in_c = !sign(w, k - 1, '.') && class_around(w, k) && eq(class_around(w, k), C);
      if (!of && !in_c) continue;
      cut_words(w, of ? k - 2 : k, k + 1, class_around(w, k) && eq(class_around(w, k), M) ? new_ : fmt("%s.%s", M, new_));
    }
    return with_habits(w->s);
  }
  nhabits = 0;
  for (int k = 0; k + 2 < w->n; k++) if (same_word(w, k, "EnumerateRunes") && sign(w, k - 1, '.') && sign(w, k + 1, '(') && sign(w, k + 3, '.') && same_word(w, k + 4, "Count") && sign(w, k + 5, '(')) { /* how many characters */
    int s = value_start(w, k - 1);
    if (s >= 0) cut_words(w, s, k + 7, fmt("Runes.Of(%s)", part(w, s, k - 1)));
  }
  if (nhabits) {
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { cut_words(w, header_start(w, m), header_start(w, m), "static class Runes{public static int Of(string text){int n=0;foreach(char c_ in text)n++;return n;}}\n"); break; }
    return with_habits(w->s);
  }
  for (int k = 0; k + 1 < w->n; k++) if (same_word(w, k, "partial") && in_words(w, k + 1, (const char *const[]){"class", "struct", "record", 0})) {
    int many = 0;
    for (int q = 0; q + 2 < w->n; q++) many += same_word(w, q, "partial") && same_word(w, q + 2, word_at(w, k + 2));
    if (many == 1) cut_words(w, k, k + 1, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *thrown_by_name(Words *w) { /* static Exception Bad(int at)=>new FormatException($"line {at}");  throw Bad(n);: throw new FormatException($"line {n}"); */
  static Thrower f[400];
  int n = -1;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "throw") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(') || same_word(w, i + 1, "new")) continue;
    if (n < 0) n = functions_of(w, f, 400);
    int k = -1, many = 0, c = closing(w, i + 2, w->n), a, b;
    for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, i + 1))) { k = q; many++; }
    if (many != 1) continue;
    if (sign(w, f[k].open, '{')) { a = f[k].open + 1; if (!same_word(w, a, "return")) continue; a++; b = find_sign(w, a, f[k].end, ';'); if (b != f[k].end - 2) continue; }
    else { a = f[k].open + 2; b = f[k].end - 1; }
    if (!same_word(w, a, "new") || !sign(w, a + 1, 'a')) continue;
    char *does = part(w, a, b), *given[12];
    int m = 0, p = f[k].o + 1;
    bool well = true;
    for (int q = i + 3; q < c && well; q = next_comma(w, q, c) + 1, m++) {
      int z = next_comma(w, q, c);
      if (m == 12 || p >= f[k].c || (sign(w, q, 'a') && sign(w, q + 1, ':'))) { well = false; break; }
      given[m] = part(w, q, z);
      if (z > q + 1 && (path_end(w, q) != z - 1 || !only_asks(w, q, z))) given[m] = fmt("(%s)", given[m]);
      int pe = comma_between(w, p, f[k].c), name = pe - 1;
      for (int y = p; y < pe; y++) if (sign(w, y, '=')) { name = y - 1; break; }
      does = named_anew(does, word_at(w, name), fmt("\1%d\2", m));
      p = pe + 1;
    }
    for (; p < f[k].c && well; p = comma_between(w, p, f[k].c) + 1, m++) { int pe = comma_between(w, p, f[k].c), y = find_sign(w, p, pe, '='); if (y >= pe || m == 12) { well = false; break; } does = named_anew(does, word_at(w, y - 1), fmt("\1%d\2", m)); given[m] = part(w, y + 1, pe); }
    if (!well) continue;
    for (int q = 0; q < m; q++) { char *mark = fmt("\1%d\2", q), *at; while ((at = strstr(does, mark))) does = fmt("%s%s%s", slice(does, 0, (int)(at - does)), given[q], at + strlen(mark)); }
    nhabits = 0;
    cut_words(w, i + 1, c + 1, does);
    return with_habits(w->s);
  }
  /* the functions that are not asked any more */
  if (n < 0) n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    char *T = word_at(w, f[k].type);
    if (f[k].type + 1 != f[k].name || strlen(T) < 9 || !eq(T + strlen(T) - 9, "Exception") || !anywhere(w, header_start(w, f[k].name), f[k].name, "static")) continue;
    int others = 0;
    for (int q = 0; q < w->n; q++) others += q != f[k].name && (same_word(w, q, word_at(w, f[k].name)) || (sign(w, q, '"') && w->s[w->w[q].from] == '$' && strstr(word_at(w, q), word_at(w, f[k].name))));
    if (others) continue;
    nhabits = 0;
    cut_words(w, header_start(w, f[k].name), f[k].end, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *styled_numbers(Words *w) { /* int.TryParse(s,NumberStyles.None,CultureInfo.InvariantCulture,out n): only digits */
  for (int i = 0; i + 4 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"int", "long", "double", 0}) || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"TryParse", "Parse", 0}) || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), m2 = m < c ? next_comma(w, m + 1, c) : c, last = i + 4;
    if (m >= c || !same_word(w, m + 1, "NumberStyles")) continue;
    for (int k = i + 4; k < c; k = next_comma(w, k, c) + 1) last = k;
    char *how = part(w, m + 1, m2), *x = part(w, i + 4, m), *T = word_at(w, i);
    bool try_ = same_word(w, i + 2, "TryParse"), real = eq(T, "double"), none = eq(how, "NumberStyles.None"), led = eq(how, "NumberStyles.AllowLeadingSign"), dot = strstr(how, "AllowDecimalPoint") != 0, usual = eq(how, "NumberStyles.Integer") || (real && (strstr(how, "Float") || strstr(how, "Any") || strstr(how, "Number")));
    if (strstr(how, "Hex") || (!usual && !none && !led && !(real && dot))) continue;
    char *plain = try_ ? fmt("%s.TryParse(%s,%s)", T, x, part(w, last, c)) : fmt("%s.Parse(%s)", T, x), *now = plain;
    char *signs = strstr(how, "LeadingSign") ? "-+" : "", *dots = dot ? "." : "";
    if (!usual) {
      if (!only_asks(w, i + 4, m)) continue;
      if (!try_) return 0;
      bool open = (sign(w, i - 1, '(') || (sign(w, i - 1, '&') && sign(w, i - 2, '&'))) && (sign(w, c + 1, ')') || sign(w, c + 1, '&'));
      now = fmt(open ? "%s!=null&&%s.All(c_=>c_>='0'&&c_<='9'%s%s)&&%s" : "(%s!=null&&%s.All(c_=>c_>='0'&&c_<='9'%s%s)&&%s)", x, x, *signs ? "||c_=='-'||c_=='+'" : "", *dots ? "||c_=='.'" : "", plain);
    }
    nhabits = 0;
    if (!usual && sign(w, i - 1, '!')) { /* a function of its own that says it */
      char *C = class_around(w, i), *F = fmt("Read%s%c%s", led ? "Signed" : dot ? "Decimal" : "Plain", toupper((unsigned char)*T), T + 1);
      int o = C ? class_named(w, C) : -1;
      if (o < 0) return 0;
      o = find_sign(w, o, w->n, '{');
      if (!anywhere(w, o, closing(w, o, w->n), F)) cut_words(w, o + 1, o + 1, fmt("public static bool %s(string text,out %s number){number=0;if(text==null)return false;foreach(char c_ in text)if(!(c_>='0'&&c_<='9'%s%s))return false;return %s.TryParse(text,out number);}", F, T, *signs ? "||c_=='-'||c_=='+'" : "", *dots ? "||c_=='.'" : "", T));
      now = fmt("%s(%s,%s)", F, x, part(w, last, c));
    }
    cut_words(w, i, c + 1, now);
    return with_habits(w->s);
  }
  return 0;
}
static bool record_has(Words *w, const char *B, const char *name) { /* record B(...,int name,...), or what B comes from */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record")) continue;
    int k = i + 1 + same_word(w, i + 1, "class");
    if (!same_word(w, k, B)) continue;
    int c = sign(w, k + 1, '(') ? closing(w, k + 1, w->n) : k;
    if (c > k) for (int p = k + 2; p < c; p = comma_between(w, p, c) + 1) { int z = comma_between(w, p, c), y = find_sign(w, p, z, '='); if (same_word(w, (y < z ? y : z) - 1, name)) return true; }
    return sign(w, c + 1, ':') && !eq(word_at(w, c + 2), B) && record_has(w, word_at(w, c + 2), name);
  }
  return false;
}
static char *record_bases(Words *w) { /* abstract record Expr(int Line);record Num(double Value,int Line):Expr(Line);: classes with constructors */
  bool any = false;
  char *names[60];
  int n = 0;
  for (int i = 0; i + 3 < w->n; i++) { /* record Num(...):Expr(Line) */
    if (!same_word(w, i, "record")) continue;
    int k = i + 1 + same_word(w, i + 1, "class");
    if (!sign(w, k, 'a') || !sign(w, k + 1, '(')) continue;
    int c = closing(w, k + 1, w->n);
    if (sign(w, c + 1, ':') && sign(w, c + 2, 'a') && sign(w, c + 3, '(')) any = true;
  }
  if (!any) return 0;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "record")) { /* the whole family */
    int k = i + 1 + same_word(w, i + 1, "class"), c = sign(w, k + 1, '(') ? closing(w, k + 1, w->n) : k;
    if (same_word(w, k, "struct") || !sign(w, k, 'a')) continue;
    if (sign(w, c + 1, ':')) for (int q = 0; q < 2; q++) { char *x = q ? word_at(w, c + 2) : word_at(w, k); bool there = false; for (int m = 0; m < n; m++) there |= eq(names[m], x); if (!there && n < 60) names[n++] = x; }
  }
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "with") && sign(w, i + 1, '{')) return 0;
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record")) continue;
    int k = i + 1 + same_word(w, i + 1, "class"), c = sign(w, k + 1, '(') ? closing(w, k + 1, w->n) : k, o = c + 1, base = 0;
    bool mine = false;
    for (int m = 0; m < n; m++) mine |= same_word(w, k, names[m]);
    if (!mine) continue;
    char *B = 0, *gives = "";
    if (sign(w, o, ':')) { base = o + 1; B = word_at(w, base); o = base + 1; if (sign(w, o, '(')) { gives = part(w, o, closing(w, o, w->n) + 1); o = closing(w, o, w->n) + 1; } }
    int more = o; /* and an interface */
    if (sign(w, o, ',') || sign(w, o, '<')) while (o < w->n && !strchr(";{(", w->w[o].k)) o++;
    if (!(sign(w, o, ';') || sign(w, o, '{'))) return 0;
    Buf fields = {0}, takes = {0}, sets = {0};
    put(&fields, "");
    put(&takes, "");
    put(&sets, "");
    if (c > k) for (int p = k + 2; p < c; p = comma_between(w, p, c) + 1) {
      int z = comma_between(w, p, c), y = find_sign(w, p, z, '='), name = (y < z ? y : z) - 1;
      char *N = word_at(w, name), *T = part(w, p, name), *own = fmt("%c%s_", tolower((unsigned char)*N), N + 1);
      bool from = B && record_has(w, B, N);
      put(&takes, fmt("%s%s %s%s", *takes.p ? "," : "", T, own, y < z ? part(w, y, z) : ""));
      if (!from) { put(&fields, fmt("public %s %s;", T, N)); put(&sets, fmt("%s=%s;", N, own)); }
      gives = named_anew(gives, N, own);
    }
    cut_words(w, i, o + 1, fmt("class %s%s{%s%s%s", word_at(w, k), B ? fmt(":%s%s", B, more < o ? part(w, more, o) : "") : "", fields.p, c > k && (*takes.p || *gives) ? fmt("public %s(%s)%s{%s}", word_at(w, k), takes.p, *gives ? fmt(":base%s", gives) : "", sets.p) : "", sign(w, o, ';') ? "}" : ""));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool holds_record(Words *w, char *T, const char *P) { /* a P, or a record with a P in it, that is shown */
  if (!T) return false;
  T = no_ask(T);
  if (eq(T, P)) return true;
  for (int i = 0; i + 3 < w->n; i++) if (same_word(w, i, "record")) {
    int k = i + 1 + in_words(w, i + 1, (const char *const[]){"class", "struct", 0});
    if (!same_word(w, k, T) || !sign(w, k + 1, '(')) continue;
    for (int p = k + 2, c = closing(w, k + 1, w->n); p < c; p = next_comma(w, p, c) + 1) if (same_word(w, p, P)) return true;
  }
  return false;
}
static int record_named(Words *w, const char *T) { /* the ( of record T(...). -1: there is none */
  for (int i = 0; T && i + 3 < w->n; i++) if (same_word(w, i, "record")) { int k = i + 1 + in_words(w, i + 1, (const char *const[]){"class", "struct", 0}); if (same_word(w, k, T) && sign(w, k + 1, '(')) return k + 1; }
  return -1;
}
static char *apart(Words *w, int o, int a, int c, const char *of) { /* var k=row.K;var t=row.Total; for (k,t) or (string k,_). 0: it has another number of them */
  Buf b = {0};
  put(&b, "");
  int p = o + 1, end = closing(w, o, w->n);
  for (int q = a + 1; q < c; q = comma_between(w, q, c) + 1) {
    int z = comma_between(w, q, c), pe = comma_between(w, p, end), y = find_sign(w, p, pe, '=');
    if (p >= end || !sign(w, z - 1, 'a')) return 0;
    if (!same_word(w, z - 1, "_")) put(&b, fmt("var %s=%s.%s;", word_at(w, z - 1), of, word_at(w, (y < pe ? y : pe) - 1)));
    p = pe + 1;
  }
  return p >= end ? b.p : 0;
}
static char *records_apart(Words *w) { /* foreach(var (k,t) in sums): foreach(var sum_ in sums){var k=sum_.K;var t=sum_.Total;...}  var (k,t)=sum; */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, '(') || !(same_word(w, i - 1, "var") || (sign(w, i + 1, 'a') && sign(w, i + 2, 'a')))) continue;
    int c = closing(w, i, w->n);
    bool var = same_word(w, i - 1, "var");
    if (comma_between(w, i + 1, c) >= c) continue;
    if (same_word(w, c + 1, "in")) {
      int o = i - 1 - var, z = closing(w, o, w->n);
      if (!sign(w, o, '(') || !same_word(w, o - 1, "foreach") || z >= w->n) continue;
      char *L = guess(w, c + 2, z), *T = L ? no_ask(each_of(L)) : 0;
      int at = record_named(w, T);
      if (at < 0) continue;
      char *one = free_name(w, fmt("%c%s_", tolower((unsigned char)*T), T + 1)), *sets = apart(w, at, i, c, one);
      if (!sets) continue;
      int e = statement_end(w, z + 1, w->n);
      if (e <= z + 1) continue;
      nhabits = 0;
      cut_words(w, i - var, c + 1, fmt("var %s", one));
      if (sign(w, z + 1, '{')) cut_words(w, z + 2, z + 2, sets);
      else { cut_words(w, z + 1, z + 1, fmt("{%s", sets)); cut_words(w, e, e, "}"); }
      return with_habits(w->s);
    }
    if (sign(w, c + 1, '=') && !pair(w, c + 1, "==") && !pair(w, c + 1, "=>") && strchr("{};", w->w[i - 1 - var].k)) {
      int z = find_sign(w, c, w->n, ';');
      char *T = no_ask(guess(w, c + 2, z));
      int at = record_named(w, T);
      if (at < 0) continue;
      char *one = free_name(w, fmt("%c%s_", tolower((unsigned char)*T), T + 1)), *sets = apart(w, at, i, c, one);
      if (!sets) continue;
      nhabits = 0;
      cut_words(w, i - var, z + 1, fmt("var %s=%s;%s", one, part(w, c + 2, z), sets));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *only_whether(Words *w) { /* return t.Length<10&&int.TryParse(t,out _); a function of its own says whether it can be read */
  static Thrower f[400];
  for (int i = 0; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"int", "long", "double", "DateOnly", "DateTime", "TimeOnly", 0}) || !sign(w, i + 1, '.') || !has_front(word_at(w, i + 2), "TryParse") || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), m = comma_between(w, i + 4, c), e = m;
    if (m >= c || !(same_word(w, c - 1, "_") && (same_word(w, c - 2, "out") || same_word(w, c - 3, "out")))) continue;
    for (int k = m; k < c; k = comma_between(w, k + 1, c)) e = k;
    char *T = word_at(w, i), *name = fmt("Reads%c%s", toupper((unsigned char)*T), T + 1), *more = part(w, m, e);
    int n = functions_of(w, f, 400), at = around_it(f, n, i);
    if (at < 0) continue;
    bool there = false, its = false;
    for (int q = 0; q < n; q++) if (same_word(w, f[q].name, name)) { there = true; its |= q == at; }
    if (its) continue;
    if (!there) for (int q = 0; q < n; q++) for (int k = f[q].o + 1; k < f[q].c; k++) if (sign(w, k, 'a') && strlen(more) && !strstr(more, "\"") && strstr(more, word_at(w, k)) && !in_words(w, k, (const char *const[]){"null", "string", "int", 0})) return 0; /* a format that is worked out */
    if (there) { bool same = false; for (int q = 0; q < n; q++) if (same_word(w, f[q].name, name)) same = strstr(part(w, f[q].open, f[q].end), fmt("(text%s,", more)) != 0; if (!same) continue; }
    char *C = class_around(w, i), *own = C;
    int o = C ? class_named(w, C) : -1;
    if (o < 0) continue;
    o = find_sign(w, o, w->n, '{');
    nhabits = 0;
    if (!there) cut_words(w, o + 1, o + 1, fmt(isupper((unsigned char)*T) ? "public static bool %s(string text){return %s.%s(text%s,out _);}" : "public static bool %s(string text){if(%s.%s(text%s,out var number))return true;return false;}", name, T, word_at(w, i + 2), more));
    for (int q = 0; q < n; q++) if (same_word(w, f[q].name, name)) own = class_around(w, f[q].name);
    cut_words(w, i, c + 1, fmt("%s%s(%s)", !there || !own || eq(own, C) ? "" : fmt("%s.", own), name, part(w, i + 4, m)));
    return with_habits(w->s);
  }
  return 0;
}
static bool has_words(Words *w, const char *T) { /* the class T, or a record, says its own text */
  int c = class_named(w, T), o = c < 0 ? w->n : find_sign(w, c, w->n, '{');
  return o < w->n && anywhere(w, o, closing(w, o, w->n), "ToString");
}
static bool is_text(Words *w, int a, int b) { if (a < 0 || b <= a) return false; if (sign(w, a, '"')) return true; char *T = guess(w, a, b); return T && eq(T, "string"); }
static char *new_ones_shown(Words *w) { /* Console.WriteLine(p with{X=2})  $"{new P(1,2)}": with .ToString() */
  for (int q = 0; q + 4 < w->n; q++) {
    if (same_word(w, q, "new") && sign(w, q + 1, 'a') && strchr("({", w->w[q + 2].k) && has_words(w, word_at(w, q + 1))) { /* new P{X=1} alone in Console.WriteLine( )   new P(1)+"" */
      int e = closing(w, q + 2, w->n);
      if (sign(w, q + 2, '(') && sign(w, e + 1, '{')) e = closing(w, e + 1, w->n);
      bool alone = sign(w, q - 1, '(') && sign(w, e + 1, ')') && in_words(w, q - 2, (const char *const[]){"WriteLine", "Write", 0});
      bool added = (sign(w, e + 1, '+') && !strchr("+=", w->w[e + 2].k) && is_text(w, e + 2, value_end(w, e + 2, w->n))) || (sign(w, q - 1, '+') && !sign(w, q - 2, '+') && !sign(w, e + 1, '.') && is_text(w, value_start(w, q - 1), q - 1)); /* a text on the other side: an operator+ of its own stays */
      if (e + 1 < w->n && (alone || added)) {
        nhabits = 0;
        cut_words(w, q, e + 1, fmt("(%s).ToString()", part(w, q, e + 1)));
        return with_habits(w->s);
      }
    }
    if (same_word(w, q, "Console") && in_words(w, q + 2, (const char *const[]){"WriteLine", "Write", 0}) && sign(w, q + 3, '(')) {
      int e = closing(w, q + 3, w->n), a = q + 4, y = a;
      if (e >= w->n || comma_between(w, a, e) < e) continue;
      while (y < e && !(same_word(w, y, "with") && sign(w, y + 1, '{'))) y++;
      char *T = y < e && closing(w, y + 1, e) == e - 1 ? no_ask(guess(w, a, y)) : same_word(w, a, "new") && sign(w, a + 1, 'a') && sign(w, a + 2, '(') && closing(w, a + 2, e) == e - 1 ? word_at(w, a + 1) : 0;
      if (!T || !has_words(w, T)) continue;
      nhabits = 0;
      cut_words(w, a, e, y < e ? fmt("(%s).ToString()", part(w, a, e)) : fmt("%s.ToString()", part(w, a, e)));
      return with_habits(w->s);
    }
    if (!sign(w, q, '"') || w->s[w->w[q].from] != '$') continue;
    char *t = word_at(w, q), *at = t;
    while ((at = strstr(at, "{new "))) {
      int m = 5, d = 0;
      while (name_sign(at[m])) m++;
      char *T = slice(at, 5, m);
      if (at[m] == '(') for (; at[m]; m++) { if (at[m] == '(') d++; if (at[m] == ')' && --d == 0) break; }
      if (at[m] == ')' && at[m + 1] == '}' && has_words(w, T)) {
        nhabits = 0;
        cut_words(w, q, q + 1, fmt("%s.ToString()%s", slice(t, 0, (int)(at - t) + m + 1), at + m + 1));
        return with_habits(w->s);
      }
      at++;
    }
  }
  return 0;
}
static char *known_type(Words *w, int at, int a, int b, char *text) { /* guess(w,a,b), or guess_text at a: asked once for each place, and not again for each record. at -1: it is another program now */
  static char **said;
  static size_t many;
  size_t n = strlen(w->s) + 1;
  if (at < 0) { if (n > many) { free(said); said = need(sizeof *said * n); many = n; } else memset(said, 0, sizeof *said * n); return 0; }
  if (!said[at]) { char *T = text ? guess_text(w, a, text) : guess(w, a, b); said[at] = T ? T : ""; }
  return *said[at] ? said[at] : 0;
}
static char *more_shown(Words *w, int o, int c);
static char *type_shown(Words *w, char *T);
static char *records_shown(Words *w) { /* Console.WriteLine(p) of a record: P { X = 1, Name = a } */
  known_type(w, -1, 0, 0, 0);
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record")) continue;
    int k = i + 1 + in_words(w, i + 1, (const char *const[]){"class", "struct", 0});
    if (!sign(w, k, 'a') || !sign(w, k + 1, '(')) continue;
    int c = closing(w, k + 1, w->n), o = c + 1;
    char *P = word_at(w, k);
    if (!(sign(w, o, ';') || sign(w, o, '{')) || c == k + 2) continue; /* one with a base: record_bases */
    if (sign(w, o, '{') && anywhere(w, o, closing(w, o, w->n), "ToString")) continue;
    bool shown = false;
    for (int q = 0; q + 4 < w->n && !shown; q++) {
      if (same_word(w, q, "Console") && in_words(w, q + 2, (const char *const[]){"WriteLine", "Write", 0}) && sign(w, q + 3, '(')) { int e = closing(w, q + 3, w->n); shown = holds_record(w, known_type(w, w->w[q].from, q + 4, comma_between(w, q + 4, e), 0), P); for (int y = q + 4; y < e && !shown; y++) if (same_word(w, y, "with") && sign(w, y + 1, '{')) shown = holds_record(w, guess(w, q + 4, y), P); }
      else if (same_word(w, q, "Join") && sign(w, q + 1, '(')) { int e = closing(w, q + 1, w->n), m = comma_between(w, q + 2, e); char *T = m < e ? known_type(w, w->w[q].from, m + 1, comma_between(w, m + 1, e), 0) : 0; shown = T && each_of(T) && holds_record(w, each_of(T), P); }
      else if (sign(w, q, '+') && !sign(w, q + 1, '+') && !sign(w, q - 1, '+')) { /* "x"+l.B  s+=p  p+"x" */
        int r = q + 1 + sign(w, q + 1, '='), e = value_end(w, r + same_word(w, r, "new"), w->n), l = sign(w, q + 1, '"') && strchr("a)]", w->w[q - 1].k) ? value_start(w, q) : -1;
        shown = strchr("a(", w->w[r].k) && e > r && holds_record(w, known_type(w, w->w[q].from, r, e, 0), P);
        if (!shown && l > 0) shown = holds_record(w, guess(w, l, q), P);
      }
      else if (in_words(w, q, (const char *const[]){"Append", "AppendLine", "Concat", 0}) && of_it(w, q) && sign(w, q + 1, '(') && !sign(w, q + 2, ')')) { int e = closing(w, q + 1, w->n); shown = holds_record(w, known_type(w, w->w[q].from, q + 2, comma_between(w, q + 2, e), 0), P); }
      else if (sign(w, q, '.') && same_word(w, q + 1, "ToString") && sign(w, q + 2, '(')) { int s = value_start(w, q); shown = s >= 0 && holds_record(w, known_type(w, w->w[q].from, s, q, 0), P); }
      else if (sign(w, q, '"') && w->s[w->w[q].from] == '$') { /* $"{p}" */
        char *t = word_at(w, q);
        for (int a = 2; t[a] && !shown; a++) if (t[a] == '{') { if (t[a + 1] == '{') { a++; continue; } int e = a + 1; while (t[e] && (name_sign(t[e]) || t[e] == '.')) e++; if (!strncmp(t + a + 1, "new ", 4) && !strncmp(t + a + 5, P, strlen(P)) && t[a + 5 + strlen(P)] == '(') shown = true; else if (e > a + 1 && strchr("},:", t[e])) shown = holds_record(w, known_type(w, w->w[q].from + a, q, 0, slice(t, a + 1, e)), P); }
      }
    }
    if (!shown) continue;
    Buf b = {0};
    put(&b, fmt("public override string ToString()=>$\"%s {{ ", P));
    for (int p = k + 2; p < c; p = comma_between(w, p, c) + 1) {
      int z = comma_between(w, p, c), y = find_sign(w, p, z, '='), name = (y < z ? y : z) - 1;
      char *as_ = type_shown(w, part(w, p, name));
      put(&b, as_ ? fmt("%s%s = %s", p > k + 2 ? ", " : "", word_at(w, name), as_) : fmt("%s%s = {%s}", p > k + 2 ? ", " : "", word_at(w, name), word_at(w, name)));
    }
    if (sign(w, o, '{')) put(&b, more_shown(w, o, closing(w, o, w->n)));
    put(&b, " }}\";");
    nhabits = 0;
    if (sign(w, o, ';')) cut_words(w, o, o + 1, fmt("{%s}", b.p));
    else cut_words(w, o + 1, o + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
