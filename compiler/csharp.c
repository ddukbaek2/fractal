/* more of C#, a whole program at a time */
static char *no_comparer(Words *w) { /* new HashSet<string>(StringComparer.Ordinal): it is so anyway */
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) if ((sign(w, i, '(') || sign(w, i, ',')) && same_word(w, i + 1, "StringComparer") && sign(w, i + 2, '.') && same_word(w, i + 3, "Ordinal") && sign(w, i + 4, ')')) cut_words(w, i + sign(w, i, '('), i + 4, "");
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_console(Words *w) { /* Console.Out.WriteLine(x)  Console.OutputEncoding=...;  s.ToUpperInvariant()  Environment.NewLine  new Regex(p,RegexOptions.Compiled) */
  nhabits = 0;
  for (int i = 0; i + 2 < w->n; i++) {
    bool begins = i == 0 || strchr(";{}", w->w[i - 1].k);
    if (same_word(w, i, "Console") && same_word(w, i + 2, "Out") && sign(w, i + 3, '.') && !same_word(w, i + 4, "Flush")) { if (same_word(w, i + 4, "Write") || same_word(w, i + 4, "WriteLine")) cut_words(w, i + 1, i + 3, ""); continue; }
    if (begins && sign(w, i, 'a') && sign(w, i + 1, '.')) {
      int e = path_end(w, i), s = find_sign(w, i, w->n, ';');
      bool flush = same_word(w, i, "Console") && same_word(w, e, "Flush") && s == e + 3;
      if (s < w->n && (flush || (sign(w, e + 1, '=') && ((same_word(w, i, "Console") && (same_word(w, e, "OutputEncoding") || same_word(w, e, "InputEncoding") || same_word(w, e, "NewLine"))) || (in_words(w, e, (const char *const[]){"CurrentCulture", "CurrentUICulture", "DefaultThreadCurrentCulture", "DefaultThreadCurrentUICulture", 0}) && anywhere(w, e, s, "InvariantCulture")))))) {
        cut_words(w, i, s + 1, "");
        i = s;
        continue;
      }
    }
    if (sign(w, i, '.') && sign(w, i + 2, '(')) {
      if (same_word(w, i + 1, "ToUpperInvariant")) cut_words(w, i + 1, i + 2, "ToUpper");
      if (same_word(w, i + 1, "ToLowerInvariant")) cut_words(w, i + 1, i + 2, "ToLower");
    }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Trim", "TrimStart", "TrimEnd", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, '\'') && sign(w, i + 4, ',')) { /* s.Trim(' ','\t'): s.Trim(" \t") */
      int c = closing(w, i + 2, w->n);
      Buf b = {0};
      put(&b, "\"");
      bool all = c < w->n;
      for (int k = i + 3; k < c && all; k += 2) { char *one = word_at(w, k); all = sign(w, k, '\'') && (k + 1 == c || sign(w, k + 1, ',')); if (all) put(&b, eq(one, "'\"'") ? "\\\"" : eq(one, "'\\''") ? "'" : slice(one, 1, (int)strlen(one) - 1)); }
      if (all) { cut_words(w, i + 3, c, fmt("%s\"", b.p)); i = c; continue; }
    }
    if (same_word(w, i, "Environment") && sign(w, i + 1, '.') && same_word(w, i + 2, "NewLine")) { cut_words(w, i, i + 3, "\"\\n\""); i += 2; continue; }
    if (same_word(w, i, "new") && same_word(w, i + 1, "Regex") && sign(w, i + 2, '(')) { /* those options change nothing here */
      int c = closing(w, i + 2, w->n), k = next_comma(w, i + 3, c);
      bool nothing = k < c;
      for (int m = k + 1; m < c; m++) nothing &= strchr("|.", w->w[m].k) || in_words(w, m, (const char *const[]){"RegexOptions", "CultureInvariant", "Compiled", "None", 0});
      if (nothing) { cut_words(w, k, c, ""); i = c; }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static const char *zero_of(Words *w, int a, int b) { /* default(T). 0: a type that says no more */
  static const char *const whole[] = {"int", "long", "short", "byte", "uint", "ulong", 0}, *const real_[] = {"double", "float", 0}, *const none[] = {"char", "decimal", "var", 0};
  if (b != a + 1) return "null";
  for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i - 1, "enum") && same_word(w, i, word_at(w, a))) return default_of(w, word_at(w, a));
  return in_words(w, a, whole) ? "0" : in_words(w, a, real_) ? "0.0" : same_word(w, a, "bool") ? "false" : in_words(w, a, none) ? 0 : "null";
}
static bool a_map(const char *t);
static char *type_arg(const char *t, int n);
static char *tuple_default(Words *w, const char *T);
static bool only_pairs_ = false; /* what a table of pairs gives, and nothing else */
static char *got_value(Words *w) { /* int c; m.TryGetValue(k,out c);: if(m.ContainsKey(k))c=m[k];else c=0; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, 'a') || !strchr(";{}", w->w[i - 1].k)) continue;
    int e = path_end(w, i), c = sign(w, e + 1, '(') ? closing(w, e + 1, w->n) : w->n;
    if (!same_word(w, e, "TryGetValue") || c + 1 >= w->n || !sign(w, c + 1, ';') || !sign(w, c - 1, 'a')) continue;
    char *name = word_at(w, c - 1);
    int out = next_comma(w, e + 2, c) + 1;
    if (same_word(w, out, "out") && out < c - 2 && plain_path(w, i, e - 1) && strchr("{};", w->w[i - 1].k)) { /* m.TryGetValue(k,out var v); */
      char *M = no_ask(guess(w, i, e - 1)), *V = M && a_map(M) ? type_arg(M, 1) : 0, *of = part(w, i, e - 1), *key = part(w, e + 2, out - 1), *zero = V ? eq(V, "string") ? "null" : *V == '(' ? tuple_default(w, V) : default_of(w, V) : 0;
      if (only_pairs_ && !(V && *V == '(')) continue;
      if (zero && out - 1 > e + 3) { char *k_ = free_name(w, "key_"); nhabits = 0; cut_words(w, i, c + 2, fmt("var %s=%s;%s %s=%s;if(%s.ContainsKey(%s)){%s=%s[%s];}", k_, key, V, name, zero, of, k_, name, of, k_)); return with_habits(w->s); }
      if (zero && out - 1 == e + 3) { nhabits = 0; cut_words(w, i, c + 2, fmt("%s %s=%s;if(%s.ContainsKey(%s)){%s=%s[%s];}", V, name, zero, of, key, name, of, key)); return with_habits(w->s); }
    }
    if (only_pairs_ || !same_word(w, c - 2, "out")) continue;
    const char *zero = 0;
    for (int k = i - 1, d = 0; k > 0; k--) { /* where it is declared: in a block around this one */
      if (sign(w, k, '}')) d++;
      if (sign(w, k, '{')) { if (d) d--; continue; }
      if (d || !same_word(w, k, name) || !(sign(w, k + 1, ';') || sign(w, k + 1, '='))) continue;
      int a = header_start(w, k);
      if (type_end(w, a, k + 1) == k && a < k) { zero = zero_of(w, a, k); break; }
    }
    if (!zero && guess(w, c - 1, c)) zero = default_of(w, close_up(guess(w, c - 1, c)));
    if (!zero) continue;
    nhabits = 0;
    char *of = part(w, i, e - 1), *key = part(w, e + 2, c - 3);
    cut_words(w, i, c + 2, fmt("if(%s.ContainsKey(%s)){%s=%s[%s];}else{%s=%s;}", of, key, name, of, key, name, zero));
    return with_habits(w->s);
  }
  return 0;
}
static char *got_pair(Words *w) { only_pairs_ = true; char *r = got_value(w); only_pairs_ = false; return r; }
static char *all_added(Words *w) { /* line.Items[0].AddRange(Words(s)); */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, 'a') || !strchr(";{}", w->w[i - 1].k)) continue;
    int k = i, c;
    bool places = false;
    for (; sign(w, k, 'a') || sign(w, k, '.') || (sign(w, k, '[') && !calls_in(w, k, closing(w, k, w->n))); k++) if (sign(w, k, '[')) { places = true; k = closing(w, k, w->n); }
    if (!places || !same_word(w, k - 1, "AddRange") || !sign(w, k - 2, '.') || !sign(w, k, '(') || (c = closing(w, k, w->n)) + 1 >= w->n || !sign(w, c + 1, ';')) continue;
    nhabits = 0;
    char *to = part(w, i, k - 2);
    if (strstr(part(w, k + 1, c), to)) return 0;
    cut_words(w, i, c + 2, fmt("foreach(var added in %s){%s.Add(added);}", part(w, k + 1, c), to));
    return with_habits(w->s);
  }
  return 0;
}
static char *class_around(Words *w, int i);
static char *no_keyword(Words *w) { /* static bool And(bool a,bool b): and is a word of the language. DoAnd */
  for (int i = 1; i + 1 < w->n; i++) {
    Named f;
    if (!sign(w, i, 'a') || !isupper((unsigned char)*word_at(w, i)) || !sign(w, i + 1, '(') || !(word(small_name(word_at(w, i))) || in_words(w, i, (const char *const[]){"And", "Or", "Not", "Is", 0})) || !static_function(w, i, &f)) continue;
    char *old = fmt("%s", word_at(w, i)), *new_ = free_name(w, fmt("Do%s", old));
    nhabits = 0;
    for (int k = 0; k < w->n; k++) {
      if (same_word(w, k, old) && (!of_it(w, k) || (sign(w, k - 2, 'a') && f.in >= 0 && same_word(w, k - 2, class_around(w, i))))) cut_words(w, k, k + 1, new_);
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') {
        char *t = anywhere(w, k, k + 1, old) ? named_anew(word_at(w, k), old, new_) : word_at(w, k), *was = fmt("%s.%s(", class_around(w, i), old);
        for (char *at = t; f.in >= 0 && (at = strstr(at, was)); at++) if (at > t && !name_sign(at[-1])) { int o = (int)(at - t); t = fmt("%s%s.%s(%s", slice(t, 0, o), class_around(w, i), new_, at + strlen(was)); at = t + o; } /* $"{B.Null().V}" */
        if (!eq(t, word_at(w, k))) cut_words(w, k, k + 1, t);
      }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_err(Words *w) { /* static void Err(string s): that word is taken by Result */
  static const char *const names[][2] = {{"Err", "Mistake"}, {"Ok", "Fine"}, {"Some", "Something"}, {"Set", "Put"}, {"Map", "Mapped"}, {"Try", "Tried"}};
  for (int i = 1; i + 1 < w->n; i++) for (int q = 0; q < 6; q++) {
    Named f;
    if (!same_word(w, i, names[q][0]) || !static_function(w, i, &f)) continue;
    if (anywhere(w, 0, w->n, names[q][1]) || anywhere(w, 0, w->n, "match")) return 0;
    nhabits = 0;
    for (int k = 0; k < w->n; k++) {
      if (same_word(w, k, names[q][0]) && (!sign(w, k - 1, '.') || f.in >= 0)) cut_words(w, k, k + 1, fmt("%s", names[q][1]));
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, names[q][0])) cut_words(w, k, k + 1, named_anew(word_at(w, k), names[q][0], names[q][1]));
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *loud_fields(Words *w) { /* class A{public string S1,S2;}: names all in capitals are constants here. s1,s2 */
  char *names[64];
  int n = 0;
  int kind = 0; /* c: right in a class. e: right in an enum */
  char kinds_[256] = {0};
  int deep = 0;
  for (int i = 0; i < w->n; i++) {
    if (sign(w, i, '{')) {
      int a = header_start(w, i);
      kind = anywhere(w, a, i, "enum") ? 'e' : (anywhere(w, a, i, "class") || anywhere(w, a, i, "struct")) && !sign(w, i - 1, '=') ? 'c' : 'f';
      if (deep < 255) kinds_[++deep] = (char)kind;
      continue;
    }
    if (sign(w, i, '}')) { if (deep > 0) deep--; continue; }
    if (deep < 1 || kinds_[deep] != 'c' || !sign(w, i, 'a') || !(i > 0 && strchr("{};", w->w[i - 1].k))) continue;
    int t = i;
    bool fixed = false;
    while (in_words(w, t, (const char *const[]){"public", "private", "internal", "protected", "readonly", "static", "const", 0})) { fixed |= same_word(w, t, "static") || same_word(w, t, "const"); t++; }
    int e = type_end(w, t, w->n);
    if (e <= t || !sign(w, e, 'a') || !strchr(";=,{", w->w[e + 1].k) || fixed) continue;
    int s = find_sign(w, e, w->n, ';');
    if (sign(w, e + 1, '{')) s = e + 1;
    for (int k = e; k < s; k = next_comma(w, k, s) + 1) {
      char *name = word_at(w, k);
      if (!sign(w, k, 'a') || !isupper((unsigned char)*name) || !name[1] || !is_upper(name) || n == 64) continue;
      bool there = false;
      if (sign(w, k + 1, '=')) { bool given = false; for (int q = 0; q < w->n && !given; q++) given = q != k && same_word(w, q, name) && (given_there(w, q) || (sign(w, q - 1, '.') && sign(w, q + 1, '=') && !pair(w, q + 1, "=="))); if (!given) continue; } /* int LIMIT=5; is a constant that lost its const */
      for (int q = 0; q < n; q++) there |= eq(names[q], name);
      if (!there) names[n++] = name;
    }
  }
  if (!n) return 0;
  nhabits = 0;
  for (int q = 0; q < n; q++) {
    char *low = fmt("%s", names[q]);
    for (char *p = low; *p; p++) *p = (char)tolower((unsigned char)*p);
    if (anywhere(w, 0, w->n, low)) low = fmt("%s_", low);
    bool clear = !anywhere(w, 0, w->n, low);
    deep = 0;
    for (int i = 0; i < w->n && clear; i++) { /* a constant, an enum, a type or a variable with that name */
      if (sign(w, i, '{')) { int a = header_start(w, i); if (deep < 255) kinds_[++deep] = anywhere(w, a, i, "enum") ? 'e' : (anywhere(w, a, i, "class") || anywhere(w, a, i, "struct")) ? 'c' : 'f'; }
      if (sign(w, i, '}') && deep > 0) deep--;
      if (!same_word(w, i, names[q])) continue;
      if (deep && kinds_[deep] == 'e') clear = false;
      if (sign(w, i + 1, '(') || in_words(w, i - 1, (const char *const[]){"class", "struct", "enum", "new", 0})) clear = false;
      int a = header_start(w, i);
      if (type_end(w, a, w->n) == i && a < i && kinds_[deep] != 'c' && !same_word(w, a, "return")) clear = false;
      if (kinds_[deep] == 'c' && (anywhere(w, a, i, "static") || anywhere(w, a, i, "const")) && !of_it(w, i) && !sign(w, i - 1, '=')) clear = false;
    }
    if (!clear) continue;
    for (int i = 0; i < w->n; i++) {
      if (same_word(w, i, names[q])) cut_words(w, i, i + 1, low);
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && anywhere(w, i, i + 1, names[q])) cut_words(w, i, i + 1, named_anew(word_at(w, i), names[q], low));
    }
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *one_time_order(Words *w) { /* var top=m.OrderByDescending(kv=>kv.Value).Take(5);foreach(var kv in top): foreach(var kv in m.OrderByDescending(kv=>kv.Value).Take(5)) */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "var") || !strchr("{};", w->w[i - 1].k) || !sign(w, i + 1, 'a') || !sign(w, i + 2, '=') || !sign(w, i + 3, 'a') || !sign(w, i + 4, '.')) continue;
    int s = find_sign(w, i, w->n, ';'), used = -1, times = 0;
    char *name = word_at(w, i + 1), *map = word_at(w, i + 3);
    if (s >= w->n || !(same_word(w, i + 5, "OrderBy") || same_word(w, i + 5, "OrderByDescending"))) continue;
    if (sign(w, s - 1, ')') && sign(w, s - 2, '(') && !in_words(w, s - 3, (const char *const[]){"ToList", "ToArray", 0})) continue;
    for (int k = 0; k < w->n; k++) {
      if (k == i + 1) continue;
      if (same_word(w, k, name)) { times++; used = k; }
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, name)) times = 99;
    }
    if (times != 1 || used < s || !same_word(w, used - 1, "in") || !sign(w, used + 1, ')') || anywhere(w, s, used, map)) continue;
    nhabits = 0;
    int end = s - (sign(w, s - 1, ')') && sign(w, s - 2, '(') ? 4 : 0);
    char *what = part(w, i + 3, end), *each = sign(w, used - 2, 'a') ? word_at(w, used - 2) : 0;
    for (int k = i; each && k < end; k++) if (same_word(w, k, each) && pair(w, k + 1, "=>")) { what = named_anew(what, each, free_name(w, each)); break; } /* r=xs.OrderBy(x=>x.A);foreach(var x in r) */
    cut_words(w, i, s + 1, "");
    cut_words(w, used, used + 1, what);
    return with_habits(w->s);
  }
  return 0;
}
static char *more_of(Words *w) { /* var ys=new List<int>(xs){1,2};: var ys=new List<int>(xs);ys.Add(1);ys.Add(2); */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !in_words(w, i + 1, (const char *const[]){"List", "HashSet", "Dictionary", 0}) || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a')) continue;
    int o = type_end(w, i + 1, w->n), c = sign(w, o, '(') ? closing(w, o, w->n) : w->n;
    if (c >= w->n || c == o + 1 || !sign(w, c + 1, '{')) continue;
    if (!same_word(w, i + 1, "List") && (word_in(w, o, c, "StringComparer") || sign(w, o + 1, '0'))) continue;
    int z = closing(w, c + 1, w->n);
    if (z >= w->n || !sign(w, z + 1, ';') || z == c + 2) continue;
    Buf b = {0};
    put(&b, "");
    for (int k = c + 2; k < z; k = next_comma(w, k, z) + 1) {
      int e = next_comma(w, k, z);
      bool keyed = sign(w, k, '[') && sign(w, closing(w, k, z) + 1, '=') && same_word(w, i + 1, "Dictionary"), two = sign(w, k, '{');
      put(&b, fmt(keyed ? "%s%s;" : "%s.Add(%s);", word_at(w, i - 2), two ? part(w, k + 1, e - 1) : part(w, k, e)));
    }
    nhabits = 0;
    cut_words(w, c + 1, z + 2, fmt(";%s", b.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *filled_field(Words *w) { /* new Block{Kind="title",Items={"a","b"}}: Items=[a,b]. what the class puts in there itself is lost, so it has to be nothing */
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a')) continue;
    int o = type_end(w, i + 1, w->n);
    if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
    if (o <= i + 1 || !sign(w, o, '{')) continue;
    int c = closing(w, o, w->n);
    for (int k = o + 1; k + 3 < c; k = next_comma(w, k, c) + 1) {
      if (!sign(w, k, 'a') || !sign(w, k + 1, '=') || !sign(w, k + 2, '{') || strchr("{[}", w->w[k + 3].k)) continue;
      bool empty = true;
      for (int m = 1; m + 3 < w->n && empty; m++) if (same_word(w, m, word_at(w, k)) && sign(w, m - 1, '>') && !sign(w, m + 1, '(')) { int s = find_sign(w, m, w->n, ';'); empty = !(s < w->n && sign(w, s - 1, '}') && sign(w, m + 1, '=')); }
      if (!empty) continue;
      int z = closing(w, k + 2, c);
      cut_words(w, k + 2, k + 3, "[");
      cut_words(w, z, z + 1, "]");
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *own_pairs(Words *w) { /* new KeyValuePair<string,int>(a,b): a record of its own. the ones that a Dictionary gives stay */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "KeyValuePair") || !sign(w, i + 2, '<')) continue;
    int e = type_end(w, i + 1, w->n), comma = i + 3;
    if (!sign(w, e, '(')) return 0;
    comma = type_end(w, i + 3, e);
    if (!sign(w, comma, ',')) return 0;
    char *type = part(w, i + 1, e), *name = 0, *key = part(w, i + 3, comma), *value = part(w, comma + 1, e - 1);
    for (int q = 1; !name; q++) { char *it = q > 1 ? fmt("Pair%d", q) : "Pair"; if (!anywhere(w, 0, w->n, it)) name = it; }
    nhabits = 0;
    for (int k = 0; k + 2 < w->n; k++) {
      if (!same_word(w, k, "KeyValuePair") || !sign(w, k + 1, '<')) continue;
      int z = type_end(w, k, w->n);
      if (z <= k) return 0;
      if (strcmp(close_up(part(w, k, z)), close_up(type))) continue; /* <string, J> is <string,J> */
      if (sign(w, k - 1, '(') && same_word(w, k - 2, "foreach")) {
        int in = z + 2, p = in;
        while (p < w->n && !sign(w, p, ')') && !sign(w, p, '.')) p++;
        bool list = false; /* foreach(KeyValuePair<string,int> kv in m) goes over a Dictionary: is it a list of these? */
        for (int m = 0; m + 2 < w->n; m++) list |= same_word(w, m, word_at(w, in)) && sign(w, m - 1, '>') && sign(w, m - 2, '>');
        if (!list) return 0;
      }
      cut_words(w, k, z, fmt("%s%s", name, sign(w, z, 'a') ? " " : ""));
      k = z - 1;
    }
    int at = -1;
    for (int k = 0; k < i; k++) if (sign(w, k, '{')) { at = header_start(w, k); break; }
    if (at < 0) return 0;
    cut_words(w, at, at, fmt("record %s(%s Key,%s Value);\n", name, key, value));
    return with_habits(w->s);
  }
  return 0;
}
/* static int next=1; that changes: there are no variables outside of functions. All of them are the fields of one object, and the functions that need it get it:
     class State{public int next=1;}   static int Take(State state){state.next++;return state.next;}   static void Main(){var state=new State();Take(state);} */
typedef struct { int name, a, end; bool uses; } Stat; /* a static function, from a to end */
static bool changes_after(Words *w, int i);
static bool changes_there(Words *w, int i) { return !(sign(w, i - 1, '.') && !same_word(w, i - 2, "this")) && changes_after(w, i); }
static bool changes_after(Words *w, int i) { /* n=1; n++; n.Add(1); n[0]=1; */
  if (sign(w, i + 1, '=') && !pair(w, i + 1, "==") && !pair(w, i + 1, "=>")) return true;
  if (pair(w, i + 1, "++") || pair(w, i + 1, "--") || pair(w, i - 2, "++") || pair(w, i - 2, "--")) return true;
  if (sign(w, i + 2, '=') && strchr("+-*/%|&^", w->w[i + 1].k)) return true;
  if (same_word(w, i - 1, "out") || same_word(w, i - 1, "ref")) return true;
  static const char *const does[] = {"Add", "Remove", "Clear", "Push", "Pop", "Enqueue", "Dequeue", "Insert", "RemoveAt", "Sort", "Reverse", "AddRange", "Append", "AppendLine", "UnionWith", "TryAdd", "RemoveAll", "RemoveRange", "RemoveWhere", "Next", 0};
  if (sign(w, i + 1, '.') && in_words(w, i + 2, does)) return true;
  if (sign(w, i + 1, '[')) { int z = closing(w, i + 1, w->n); return (sign(w, z + 1, '=') && !pair(w, z + 1, "==")) || pair(w, z + 1, "++") || pair(w, z + 1, "--") || (sign(w, z + 2, '=') && strchr("+-*/%|&^", w->w[z + 1].k)) || (sign(w, z + 1, '.') && in_words(w, z + 2, does)); }
  return false;
}
static char *thrown_later(Words *w) { /* Fatal bad=At(file,n,"bad line"); ... throw bad;: throw At(file,n,"bad line"); */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "throw") || !sign(w, i + 1, 'a') || !sign(w, i + 2, ';')) continue;
    char *name = word_at(w, i + 1);
    int at = -1;
    for (int k = i - 1, d = 0; k > 1 && at < 0; k--) {
      if (sign(w, k, '}')) d++;
      if (sign(w, k, '{')) { if (d) d--; continue; }
      if (!d && same_word(w, k, name) && sign(w, k + 1, '=') && sign(w, k - 1, 'a') && strchr("{};", w->w[k - 2].k)) at = k;
    }
    if (at < 0) continue;
    int s = find_sign(w, at, w->n, ';'), end = w->n;
    for (int k = at, d = 0; k < w->n; k++) { if (sign(w, k, '{')) d++; if (sign(w, k, '}') && d-- == 0) { end = k; break; } }
    bool clear = true;
    for (int k = s; k < end && clear; k++) {
      if (same_word(w, k, name) && !same_word(w, k - 1, "throw")) clear = false;
      if (sign(w, k, 'a')) for (int m = at + 2; m < s; m++) if (sign(w, m, 'a') && !sign(w, m - 1, '.') && same_word(w, k, word_at(w, m)) && changes_there(w, k)) clear = false;
    }
    if (!clear) continue;
    char *what = part(w, at + 2, s);
    nhabits = 0;
    cut_words(w, at - 1, s + 1, "");
    for (int k = s; k < end; k++) if (same_word(w, k, name)) cut_words(w, k, k + 1, what);
    return with_habits(w->s);
  }
  return 0;
}
static char *not_all(Words *w) { /* switch(kind){case Kind.A:...} without the others: they do nothing. a match has to say so */
  for (int i = 0; i + 1 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), z = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : w->n, n = 0, first = -1;
    if (z >= w->n) continue;
    bool other = false;
    for (int k = c + 2; k < z; k++) {
      if (sign(w, k, '{') || sign(w, k, '(')) { k = closing(w, k, z); continue; }
      if (same_word(w, k, "default") && sign(w, k + 1, ':')) other = true;
      if (same_word(w, k, "case")) { if (first < 0) first = k + 1; n++; other |= !(sign(w, k + 1, 'a') && sign(w, k + 2, '.') && sign(w, k + 3, 'a') && sign(w, k + 4, ':')); }
    }
    if (other || first < 0) continue;
    for (int k = 0; k + 2 < w->n; k++) {
      if (!same_word(w, k, "enum") || !same_word(w, k + 1, word_at(w, first)) || !sign(w, k + 2, '{')) continue;
      int e = closing(w, k + 2, w->n), of = 0;
      for (int m = k + 3; m < e; m = next_comma(w, m, e) + 1) of++;
      if (n >= of) break;
      nhabits = 0;
      cut_words(w, z, z, "default:break;");
      return with_habits(w->s);
    }
  }
  return 0;
}
static bool stays_as_made(Words *w, int c) { /* struct P{double X;}, a record before, and nobody sets an X or changes what is in it */
  static const char *const plain[] = {"int", "long", "double", "float", "string", "bool", "char", "decimal", 0};
  if (same_word(w, c - 1, "record") && sign(w, c + 1, '(') && sign(w, closing(w, c + 1, w->n) + 1, ';')) {
    for (int k = c + 2, z = closing(w, c + 1, w->n), e; k < z; k = e + 1) {
      e = comma_between(w, k, z);
      int t = class_named(w, word_at(w, k));
      if (e != k + 2 || !(in_words(w, k, plain) || (t >= 0 && t != c && stays_as_made(w, t)))) return false;
      for (int q = 0; q < w->n; q++) if (q != k + 1 && same_word(w, q, word_at(w, k + 1)) && changes_after(w, q)) return false;
    }
    return true;
  }
  if (!in_words(w, c - 1, (const char *const[]){"struct", "record", 0}) || !sign(w, c + 1, '{')) return false;
  int z = closing(w, c + 1, w->n), seen = 0;
  for (int k = c + 2; k < z; k = find_sign(w, k, z, ';') + 1) { /* T name; */
    int t = class_named(w, word_at(w, k)), n = k + 1;
    if (!sign(w, n, 'a') || !strchr(";=", w->w[n + 1].k) || pair(w, n + 1, "=>") || !(in_words(w, k, plain) || (t >= 0 && t != c && stays_as_made(w, t)))) return false;
    for (int q = 0; q < w->n; q++) if (q != n && same_word(w, q, word_at(w, n)) && changes_after(w, q)) return false;
    seen++;
  }
  return seen > 0;
}
static char *in_state(Words *w) {
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", "volatile", 0};
  int from[64], name[64], to[64], n = 0, nf = 0, in = -1;
  Stat f[256];
  bool any = false;
  for (int i = 0; i + 3 < w->n; i++) { /* the fields */
    if (!same_word(w, i, "static")) continue;
    int a = header_start(w, i), t = i;
    while (in_words(w, t, marks)) t++;
    int e = type_end(w, t, w->n), s = e;
    if (same_word(w, i + 1, "class") || same_word(w, i + 1, "void") || e <= t || !sign(w, e, 'a')) continue;
    if (sign(w, e + 1, '(') || (sign(w, e + 1, '{')) || pair(w, e + 1, "=>")) continue;
    if (!sign(w, e + 1, '=') && !sign(w, e + 1, ';') && !sign(w, e + 1, ',')) return 0;
    s = find_sign(w, e, w->n, ';');
    if (n == 64 || s >= w->n) return 0;
    int block = -1;
    for (int k = i, d = 0; k >= 0; k--) { if (sign(w, k, '}')) d++; if (sign(w, k, '{') && d-- == 0) { block = k; break; } }
    if (block < 0) return 0;
    bool changed = false, ro = anywhere(w, a, t, "readonly");
    char *it = word_at(w, e);
    for (int k = 0; k < w->n && !changed; k++) if (same_word(w, k, it) && k != e) changed = changes_there(w, k) && !(ro && sign(w, k + 1, '=') && !pair(w, k + 1, "=="));
    if (sign(w, e + 1, '=')) for (int k = e + 2; k < s && !changed; k++) changed = same_word(w, k, "new") && sign(w, k + 1, 'a') && class_named(w, word_at(w, k + 1)) >= 0 && !(ro && e == t + 1 && class_named(w, word_at(w, t)) >= 0 && stays_as_made(w, class_named(w, word_at(w, t)))); /* its objects are made once, and they may change */
    if (!changed && sign(w, e + 1, ';')) { /* static int Seen; that nobody changes: it is 0, or not there at all */
      bool read = false;
      for (int k = 0; k < w->n && !read; k++) read = k != e && anywhere(w, k, k + 1, it);
      if (!read) { nhabits = 0; cut_words(w, a, s + 1, ""); return with_habits(w->s); }
      changed = true;
    }
    if (!changed) continue;
    if (in >= 0 && in != block) return 0;
    in = block;
    if (sign(w, e + 1, ',')) return 0;
    from[n] = a;
    to[n] = s + 1;
    name[n++] = e;
    any = true;
    i = s;
  }
  if (!any) return 0;
  int over = closing(w, in, w->n), main_ = -1;
  for (int i = 0; i + 3 < w->n; i++) { /* the static functions of the same class */
    Named one;
    if (sign(w, i, 'a') && sign(w, i + 1, '(') && !in_words(w, i, calls_no_) && i > in && i < over && static_function(w, i, &one) && one.in == in) {
      int c = closing(w, i + 1, w->n);
      if (nf == 256) return 0;
      f[nf] = (Stat){i, header_start(w, i), sign(w, c + 1, '{') ? closing(w, c + 1, w->n) + 1 : find_sign(w, c + 1, w->n, ';') + 1, false};
      if (same_word(w, i, "Main")) main_ = nf;
      nf++;
      i = c;
    }
  }
  if (main_ < 0) return 0;
  /* no other thing has one of the names: a parameter, a variable, a field of another class */
  for (int q = 0; q < n; q++) {
    char *it = word_at(w, name[q]);
    for (int k = in; k < over; k++) {
      if (k == name[q] || !same_word(w, k, it)) continue;
      if ((sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "out", "ref", "else", "case", "new", "await", "when", 0})) || (sign(w, k - 1, '>') && !pair(w, k - 2, "=>")) || (sign(w, k - 1, ']') && sign(w, k - 2, '['))) { if (sign(w, k + 1, '=') || strchr(",;)", w->w[k + 1].k)) return 0; }
      if (sign(w, k, 'a') && pair(w, k + 1, "=>")) return 0;
    }
  }
  /* who needs them */
  for (bool more = true; more;) {
    more = false;
    for (int j = 0; j < nf; j++) {
      if (f[j].uses) continue;
      bool need_ = false;
      for (int q = 0; q < n && !need_; q++) need_ = anywhere(w, f[j].name + 1, f[j].end, word_at(w, name[q]));
      for (int m = 0; m < nf && !need_; m++) if (f[m].uses && m != j) need_ = anywhere(w, f[j].name + 1, f[j].end, word_at(w, f[m].name));
      if (need_) { f[j].uses = more = true; }
    }
  }
  for (int m = 0; m < nf; m++) if (f[m].uses && !strncmp(word_at(w, f[m].name), "Call", 4)) /* one that was made for all, and another class calls it: it would have no state */
    for (int k = 0; k < w->n; k++) if ((k < in || k > over) && same_word(w, k, word_at(w, f[m].name)) && sign(w, k + 1, '(') && !of_it(w, k)) return 0;
  char *state = free_name(w, "state"), *class_ = 0, *home = 0;
  for (int k = in - 1; k > 0 && !strchr("{};", w->w[k].k); k--) if (same_word(w, k - 1, "class")) home = word_at(w, k);
  for (int q = 1; !class_; q++) { char *it = q > 1 ? fmt("State%d", q) : "State"; if (!anywhere(w, 0, w->n, it)) class_ = it; }
  nhabits = 0;
  Buf fields = {0};
  put(&fields, "");
  char *called[64]; /* TO: to. a field that changes is no constant */
  for (int q = 0; q < n; q++) {
    called[q] = fmt("%s", word_at(w, name[q]));
    if (is_upper(called[q])) for (char *p = called[q]; *p; p++) *p = (char)tolower((unsigned char)*p);
  }
  for (int q = 0; q < n; q++) {
    int t = from[q];
    while (in_words(w, t, marks)) t++;
    put(&fields, fmt("public %s %s%s ", part(w, t, name[q]), called[q], part(w, name[q] + 1, to[q])));
    for (int k = name[q] + 1; k < to[q]; k++) for (int m = 0; m < nf; m++) if (f[m].uses && same_word(w, k, word_at(w, f[m].name))) return 0;
    for (int k = name[q] + 1; k < to[q]; k++) for (int m = 0; m < n; m++) if (same_word(w, k, word_at(w, name[m]))) return 0;
    cut_words(w, from[q], to[q], "");
  }
  for (int i = 0; i < w->n; i++) {
    int at = -1, inside = -1;
    for (int q = 0; q < n; q++) if (i >= from[q] && i < to[q]) at = q;
    if (at >= 0) { i = to[at] - 1; continue; }
    for (int m = 0; m < nf; m++) if (i > f[m].name && i < f[m].end) inside = m;
    bool text = sign(w, i, '"') && w->s[w->w[i].from] == '$';
    if (text && (i < in || i > over) && !(home && anywhere(w, i, i + 1, home))) continue;
    if (text) { /* $"{next} {Take()}" */
      char *was = word_at(w, i), *now = was;
      for (int q = 0; q < n; q++) { char *it = word_at(w, name[q]); if (home) now = named_anew(now, fmt("%s.%s", home, it), fmt("%s.%s", state, called[q])); now = named_anew(now, it, fmt("%s.%s", state, called[q])); }
      for (int m = 0; m < nf; m++) if (f[m].uses && anywhere(w, i, i + 1, word_at(w, f[m].name))) {
        char *it = word_at(w, f[m].name);
        Buf b = {0};
        put(&b, "");
        for (char *p = now; *p;) {
          size_t l = strlen(it);
          if (!strncmp(p, it, l) && p[l] == '(' && p > now && !name_sign(p[-1])) { char *x = p + l + 1; while (*x == ' ') x++; put(&b, fmt("%s(%s%s", it, state, *x == ')' ? "" : ",")); p += l + 1; }
          else { char one[2] = {*p++, 0}; put(&b, one); }
        }
        now = b.p;
      }
      if (strcmp(was, now)) { if (inside < 0) return 0; cut_words(w, i, i + 1, now); }
      continue;
    }
    if (!sign(w, i, 'a')) continue;
    int dot = sign(w, i - 1, '.') ? (home && same_word(w, i - 2, home) ? 2 : -1) : 0;
    if (dot < 0 || (!dot && (i < in || i > over))) continue; /* in another class it is something else */
    for (int q = 0; q < n; q++) if (same_word(w, i, word_at(w, name[q]))) {
      if (sign(w, i + 1, '=') && !pair(w, i + 1, "==") && (sign(w, i - 1, '{') || sign(w, i - 1, ',')) && inside >= 0) { int o = i - 1; while (o > 0 && !sign(w, o, '{')) o--; if (strchr(")a>", w->w[o - 1].k) && !sign(w, o - 1, ')') && !same_word(w, o - 1, "else")) break; } /* new Thing{next=1} */
      if (inside < 0) return 0;
      cut_words(w, i - dot, i + 1, fmt("%s.%s", state, called[q]));
    }
    for (int m = 0; m < nf; m++) if (f[m].uses && same_word(w, i, word_at(w, f[m].name))) {
      if (i == f[m].name) { if (m != main_) cut_words(w, i + 2, i + 2, sign(w, i + 2, ')') ? fmt("%s %s", class_, state) : fmt("%s %s,", class_, state)); break; }
      if ((sign(w, i + 1, '<') && type_end(w, i, w->n) > i + 1) || sign(w, i + 1, 'a')) break; /* static int List(List<Task> tasks): the other one is a type */
      if (m == main_ || !sign(w, i + 1, '(')) { if (sign(w, i + 1, '(') || inside >= 0) { if (sign(w, i - 1, 'a') || sign(w, i + 1, '=')) break; return 0; } break; }
      if (inside < 0) return 0;
      cut_words(w, i + 2, i + 2, sign(w, i + 2, ')') ? state : fmt("%s,", state));
      break;
    }
  }
  if (!f[main_].uses) return 0;
  int body = closing(w, f[main_].name + 1, w->n) + 1;
  if (!sign(w, body, '{')) return 0;
  cut_words(w, body + 1, body + 1, fmt("var %s=new %s();", state, class_));
  int head = 0;
  for (int k = 0; k < w->n; k++) if (sign(w, k, '{')) { head = header_start(w, k); break; }
  cut_words(w, head, head, fmt("class %s{%s}\n", class_, fields.p));
  return with_habits(w->s);
}
