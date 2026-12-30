/* what C# 11 and 12 brought: """...""", class Item(string name,int n){...}, [..xs,4], required. And StringWriter, async around nothing */
static bool hard_text(const char *text) { /* @"C:\dir\" and @"two lines", which read as "..." would end somewhere else */
  for (const char *p = text; (p = strstr(p, "@\"")) || false;) {
    if (p > text && (p[-1] == '\'' || p[-1] == '"')) { p += 2; continue; }
    const char *e = p + 2;
    for (; *e && !(*e == '"' && e[1] != '"'); e++) if (*e == '\n') return true; else if (*e == '"') return true;
    if (*e && e[-1] == '\\') return true;
    p = *e ? e + 1 : e;
  }
  return false;
}
static char *raw_texts(char *text) { /* """one line"""  $"""{x}"""  and many lines, which lose what stands in front of the closing one: "..." */
  for (int i = 0; text[i]; i++) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; if (!text[i]) break; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) return 0; i = (int)(e - text) + 1; continue; }
    if (text[i] == '\'') { if (text[i + 1] == '\\') i += 2; while (text[++i] && text[i] != '\'' && text[i] != '\n') {} if (!text[i]) break; continue; }
    if (text[i] != '"') continue;
    int n = 0;
    while (text[i + n] == '"') n++;
    if (n < 3) { /* "..." or @"..." */
      bool plain = i && (text[i - 1] == '@' || (text[i - 1] == '$' && i > 1 && text[i - 2] == '@'));
      if (n == 2 && !plain) { i++; continue; }
      if (plain) { for (i++; text[i] && (text[i] != '"' || text[i + 1] == '"'); i++) if (text[i] == '"') i++; if (!text[i]) break; }
      else { int e = i && text[i - 1] == '$' ? text_end(text, i - 1) : text_end(text, i); if (e <= i) return 0; i = e - 1; }
      continue;
    }
    bool filled = i && text[i - 1] == '$';
    if (filled && i > 1 && text[i - 2] == '$') return 0;
    int a = i + n, z = a;
    for (; text[z]; z++) if (text[z] == '"') { int m = 0; while (text[z + m] == '"') m++; if (m >= n) { z += m - n; break; } z += m - 1; }
    if (!text[z]) return 0;
    char *in = slice(text, a, z);
    size_t len = strlen(in);
    char *front = "";
    int k = 0;
    while (in[k] == ' ' || in[k] == '\t' || in[k] == '\r') k++;
    bool lines = in[k] == '\n';
    if (lines) {
      char *last = strrchr(in, '\n');
      front = fmt("%s", last + 1);
      if (strspn(front, " \t") != strlen(front)) return 0;
      if (last == in + k) return 0;
      if (last[-1] == '\r') last--;
      *last = 0;
      in += k + 1;
      len = strlen(in);
    }
    Buf b = {0};
    put(&b, "");
    int deep = 0;
    for (size_t q = 0; q < len; q++) {
      if (lines && (!q || in[q - 1] == '\n')) { size_t f = strlen(front); if (!strncmp(in + q, front, f)) q += f; else if (in[q] != '\n' && in[q] != '\r') return 0; if (q >= len) break; }
      if (filled && in[q] == '{' && !deep && in[q + 1] == '{') { put(&b, "{{"); q++; continue; }
      if (filled && in[q] == '{') deep++;
      if (!deep && in[q] == '\r') continue;
      if (deep) put_n(&b, in + q, 1);
      else put(&b, in[q] == '\n' ? "\\n" : in[q] == '\t' ? "\\t" : in[q] == '"' ? "\\\"" : in[q] == '\\' ? "\\\\" : slice(in, (int)q, (int)q + 1));
      if (filled && in[q] == '}' && deep) deep--;
    }
    return fmt("%s\"%s\"%s", slice(text, 0, i), b.p, text + z + n);
  }
  return 0;
}
static char *no_lookup(Words *w) { /* var by=xs.ToLookup(x=>x.Kind): a Dictionary of Lists. by[k] is empty for a k that nothing has */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "ToLookup") || !sign(w, i - 1, '.') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), s = its_statement(w, i), at = value_start(w, i - 1);
    if (c >= w->n || at < 3 || s < 0 || !sign(w, c + 1, ';') || !sign(w, at - 1, '=') || !sign(w, at - 2, 'a') || at - 2 < s + 1) continue;
    Thrower f[400];
    int nf = functions_of(w, f, 400), g = around_it(f, nf, i);
    char *name = word_at(w, at - 2), *xs = guess(w, at, i - 1), *T = xs ? each_of(xs) : 0, *K = lambda_gives(w, i + 2, m);
    if (T && m < c) T = lambda_gives(w, m + 1, c);
    if (g < 0 || !T || !K || strstr(T, "KeyValuePair") || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || sign(w, i + 5, '{') || (m < c && (!sign(w, m + 1, 'a') || !pair(w, m + 2, "=>"))) || bare_place(w, s)) continue;
    char *x = word_at(w, i + 2), *key = free_name(w, "key_"), *it = m < c ? word_at(w, m + 1) : x, *found = free_name(w, "AllOf"), *L = fmt("Dictionary<%s,List<%s>>", K, T);
    bool asked = false, well = true;
    nhabits = 0;
    cut_words(w, s, at - 2, fmt("%s ", L));
    cut_words(w, at, c + 2, fmt("new %s();foreach(var %s in %s){var %s=%s;%sif(!%s.ContainsKey(%s))%s[%s]=new List<%s>();%s[%s].Add(%s);}", L, x, part(w, at, i - 1), key, part(w, i + 5, m), eq(it, x) ? "" : fmt("var %s=%s;", it, x), name, key, name, key, T, name, key, m < c ? part(w, m + 4, c) : x));
    for (int k = c + 1; k < f[g].end && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, name)) {
        for (int x = w->w[k].from + 2; x < w->w[k].to; x++) {
          if (strncmp(w->s + x, name, strlen(name)) || name_sign(w->s[x - 1]) || w->s[x - 1] == '.' || name_sign(w->s[x + strlen(name)])) continue;
          Words y = words_within(w->s, x, w->w[k].to - 1);
          if (!sign(&y, 1, '[')) continue;
          int e = closing(&y, 1, y.n);
          if (e >= y.n) { well = false; break; }
          Habit h = {x, y.w[e].to, fmt("%s(%s,%s)", found, name, part(&y, 2, e))};
          ADD(habits_, nhabits, h);
          asked = true;
        }
        continue;
      }
      if (!same_word(w, k, name) || of_it(w, k)) continue;
      if (sign(w, k + 1, '[')) { int e = closing(w, k + 1, w->n); cut_words(w, k, k + 2, fmt("%s(%s,", found, name)); cut_words(w, e, e + 1, ")"); asked = true; continue; }
      if (sign(w, k + 1, '.') && same_word(w, k + 2, "Contains")) { cut_words(w, k + 2, k + 3, "ContainsKey"); continue; }
      if (sign(w, k + 1, '.') && same_word(w, k + 2, "Count") && !sign(w, k + 3, '(')) continue;
      if (same_word(w, k - 1, "in") && sign(w, k + 1, ')') && same_word(w, k - 3, "var")) { /* foreach(var g in by): g is g.Value, but for g.Key */
        char *e = word_at(w, k - 2);
        for (int q = k + 2; q < statement_end(w, k + 2, w->n); q++) {
          if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && anywhere(w, q, q + 1, e)) {
            for (int x = w->w[q].from + 2; x < w->w[q].to; x++) if (!strncmp(w->s + x, e, strlen(e)) && !name_sign(w->s[x - 1]) && w->s[x - 1] != '.' && !name_sign(w->s[x + strlen(e)]) && strncmp(w->s + x + strlen(e), ".Key", 4)) { Habit h = {x + (int)strlen(e), x + (int)strlen(e), ".Value"}; if (strchr("{(,. ", w->s[x - 1])) ADD(habits_, nhabits, h); }
            continue;
          }
          if (same_word(w, q, e) && !of_it(w, q) && !(sign(w, q + 1, '.') && same_word(w, q + 2, "Key"))) cut_words(w, q + 1, q + 1, ".Value");
        }
        continue;
      }
      well = false;
    }
    if (!well) continue;
    if (asked) cut_words(w, f[g].end, f[g].end, fmt("\nstatic List<%s> %s(%s all,%s key){return all.ContainsKey(key)?all[key]:new List<%s>();}\n", T, found, L, K, T));
    return with_habits(w->s);
  }
  return 0;
}
static char *counted_each(Words *w) { /* foreach(var (x,i) in xs.Select((x,i)=>(x,i)))...: for(int i=0;i<all_.Count;i++){var x=all_[i];...} */
  for (int s = 0; s + 12 < w->n; s++) {
    if (!same_word(w, s, "foreach") || !sign(w, s + 1, '(') || !same_word(w, s + 2, "var") || !sign(w, s + 3, '(') || !sign(w, s + 5, ',') || !sign(w, s + 7, ')') || !same_word(w, s + 8, "in")) continue;
    int c = closing(w, s + 1, w->n), v = c - 1, e = statement_end(w, s, w->n);
    if (c >= w->n || e <= c || !sign(w, v, ')')) continue;
    char *a = word_at(w, s + 4), *b = word_at(w, s + 6), *at, *it, *of, *first, *second;
    int o = v;
    for (int d = 0; o > s; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
    if (!sign(w, o - 2, '.')) continue;
    of = part(w, s + 9, o - 2);
    if (same_word(w, o - 1, "Index") && v == o + 1) { it = "it_"; at = "at_"; first = at; second = it; }
    else if (same_word(w, o - 1, "Select") && sign(w, o + 1, '(') && sign(w, o + 2, 'a') && sign(w, o + 3, ',') && sign(w, o + 4, 'a') && sign(w, o + 5, ')') && pair(w, o + 6, "=>") && sign(w, o + 8, '(') && closing(w, o + 8, v) == v - 1) {
      int m = next_comma(w, o + 9, v - 1), f = o + 9, g = m + 1;
      if (m >= v - 1 || next_comma(w, m + 1, v - 1) < v - 1) continue;
      if (sign(w, f + 1, ':')) f += 2;
      if (sign(w, g + 1, ':')) g += 2;
      it = word_at(w, o + 2);
      at = word_at(w, o + 4);
      first = part(w, f, m);
      second = part(w, g, v - 1);
    } else continue;
    char *T = guess(w, s + 9, o - 2), *all = free_name(w, "all_"), *n = eq(first, at) && !eq(a, "_") ? a : eq(second, at) && !eq(b, "_") ? b : free_name(w, "n_");
    if (!T || !each_of(T)) continue;
    bool list = has_front(T, "List<") || (strlen(T) > 2 && eq(T + strlen(T) - 2, "[]")) || eq(T, "string"), simple = eq(first, at) || eq(first, it), simple2 = eq(second, at) || eq(second, it);
    if (list && path_end(w, s + 9) == o - 3) all = of;
    Buf in = {0};
    put(&in, "");
    if (!simple || !simple2) put(&in, fmt("%s%s", eq(it, a) && !eq(first, it) ? "" : fmt("var %s=%s[%s];", it, all, n), eq(at, n) ? "" : fmt("var %s=%s;", at, n)));
    if ((!simple || !simple2) && (eq(it, a) || eq(it, b) || eq(at, a) || eq(at, b))) continue;
    if (!eq(a, "_") && !eq(a, n)) put(&in, fmt("var %s=%s;", a, eq(first, it) ? fmt("%s[%s]", all, n) : eq(first, at) ? n : first));
    if (!eq(b, "_") && !eq(b, n)) put(&in, fmt("var %s=%s;", b, eq(second, it) ? fmt("%s[%s]", all, n) : eq(second, at) ? n : second));
    bool wrap = bare_place(w, s), block = sign(w, c + 1, '{');
    nhabits = 0;
    cut_words(w, s, c + 1 + block, fmt("%s%sfor(int %s=0;%s<%s.%s;%s++){%s", wrap ? "{" : "", eq(all, of) ? "" : fmt("var %s=%s.ToList();", all, of), n, n, all, list && !has_front(T, "List<") && eq(all, of) ? "Length" : "Count", n, in.p));
    if (!block || wrap) cut_words(w, e, e, block ? "}" : wrap ? "}}" : "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *no_bare_new(Words *w) { /* new List<Line>{new("a",2)}  xs.Add(new("b",1));  return new(1,2);  ["k"]=new(3): the name of the type is written */
  static Thrower f[400];
  int n = -1;
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(')) continue;
    char *T = 0;
    if (same_word(w, i - 1, "return") || pair(w, i - 2, "=>")) {
      if (n < 0) n = functions_of(w, f, 400);
      int k = around_it(f, n, i);
      bool lambda = !same_word(w, i - 1, "return") && !(k >= 0 && i - 2 == f[k].open);
      if (same_word(w, i - 1, "return") && k >= 0) for (int q = f[k].open; q < i; q++) lambda |= pair(w, q, "=>") && sign(w, q + 2, '{') && closing(w, q + 2, w->n) > i;
      if (k >= 0 && !lambda) T = close_up(part(w, f[k].type, f[k].name));
      else if (k < 0 && pair(w, i - 2, "=>") && sign(w, i - 3, 'a')) { int s = type_before(w, i - 3); if (s >= 0) T = close_up(part(w, s, i - 3)); } /* public static P Zero=>new(0,0); */
    } else if (sign(w, i - 1, '=') && sign(w, i - 2, 'a') && !pair(w, i - 2, "==") && !sign(w, i - 3, '.') && type_before(w, i - 2) >= 0 && (sign(w, closing(w, i + 1, w->n) + 1, ';') || sign(w, closing(w, i + 1, w->n) + 1, '{'))) { /* static readonly DateTime Last=new(2099,12,31); */
      T = close_up(part(w, type_before(w, i - 2), i - 2));
    } else if (sign(w, i - 1, '=') && sign(w, i - 2, '}') && opens_at(w, i - 3) > 1 && same_word(w, opens_at(w, i - 3) + 1, "get")) { /* List<P> Items{get;}=new(); */
      int o = opens_at(w, i - 3) - 1, s = sign(w, o, 'a') ? type_before(w, o) : -1;
      if (s >= 0) T = close_up(part(w, s, o));
    } else {
      int o = i - 1;
      for (int d = 0; o > 0; o--) { if (strchr(")}]", w->w[o].k)) d++; if (strchr("({[", w->w[o].k) && d-- == 0) break; }
      if (sign(w, o, '{') && (strchr("{,", w->w[i - 1].k) || (sign(w, i - 1, '=') && sign(w, i - 2, ']')))) { /* new List<P>{...}  P[] all={...}  List<P> all=new(){...} */
        int k = o - 1;
        if (sign(w, k, ')')) for (int d = 0; k > 0; k--) { if (sign(w, k, ')')) d++; if (sign(w, k, '(') && --d == 0) { k--; break; } }
        if (same_word(w, k, "new") && sign(w, k - 1, '=') && sign(w, k - 2, 'a') && type_before(w, k - 2) >= 0) k--; /* List<List<int>> xs=new(){new()} */
        if (sign(w, k, '=') && sign(w, k - 1, 'a')) { int s = type_before(w, k - 1); if (s >= 0) T = close_up(part(w, s, k - 1)); }
        else { int s = k; while (s > 0 && !same_word(w, s, "new") && !strchr("({;}", w->w[s].k)) s--; if (same_word(w, s, "new") && s < k) T = close_up(part(w, s + 1, k + 1)); }
        T = !T ? 0 : a_map(T) ? type_arg(T, 1) : each_of(T);
      } else if (sign(w, o, '(') && strchr("(,", w->w[i - 1].k) && sign(w, o - 1, 'a')) {
        int at = 0;
        for (int a = o + 1; a < i; a = next_comma(w, a, closing(w, o, w->n)) + 1) at++;
        if (sign(w, o - 2, '.') && in_words(w, o - 1, (const char *const[]){"Add", "Push", "Enqueue", "Insert", "AddLast", "AddFirst", "Contains", "ContainsKey", "Remove", "IndexOf", "TryAdd", "GetValueOrDefault", 0})) {
          int s = value_start(w, o - 2);
          char *C = s < 0 ? 0 : guess(w, s, o - 2);
          T = !C ? 0 : a_map(C) ? type_arg(C, at) : strstr(C, "PriorityQueue<") ? type_arg(C, at) : each_of(C);
        }
        if (!T) { /* Draw(new(1,2)) */
          if (n < 0) n = functions_of(w, f, 400);
          int k = -1, many = 0;
          for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, o - 1))) { k = q; many++; }
          if (many > 1) { /* users.Add(new(1,"a")), and posts has an Add too: the one of its class, with as many arguments */
            int s = of_it(w, o - 1) ? value_start(w, o - 2) : -1, given = 0;
            char *O = of_it(w, o - 1) ? s < 0 ? 0 : same_word(w, s, "this") && s == o - 3 ? class_around(w, i) : guess(w, s, o - 2) : class_around(w, i);
            if (O && of_it(w, o - 1) && class_named(w, no_ask(O)) < 0 && s == o - 3 && class_named(w, word_at(w, s)) >= 0) O = word_at(w, s);
            for (int a = o + 1; a < closing(w, o, w->n); a = next_comma(w, a, closing(w, o, w->n)) + 1) given++;
            many = 0;
            for (int q = 0; q < n && O; q++) {
              if (!same_word(w, f[q].name, word_at(w, o - 1)) || !class_around(w, f[q].name) || !eq(class_around(w, f[q].name), no_ask(O))) continue;
              int asks = 0;
              for (int a = f[q].o + 1; a < f[q].c; a = comma_between(w, a, f[q].c) + 1) asks += asks < given || find_sign(w, a, comma_between(w, a, f[q].c), '=') >= comma_between(w, a, f[q].c); /* the last ones may have a value of their own */
              if (asks == given) { k = q; many++; }
            }
          }
          if (many == 1 && f[k].name != o - 1) { int p = f[k].o + 1; for (int q = 0; q < at && p < f[k].c; q++) p = comma_between(w, p, f[k].c) + 1; if (p < f[k].c) { int e = type_end(w, p, f[k].c); if (e > p) T = close_up(part(w, p, e)); } }
          int c = class_named(w, word_at(w, o - 1));
          if (!T && same_word(w, o - 2, "new") && c >= 0 && sign(w, c + 1, '(')) { int z = closing(w, c + 1, w->n), p = c + 2; for (int q = 0; q < at && p < z; q++) p = next_comma(w, p, z) + 1; if (p < z) { int e = type_end(w, p, z); if (e > p) T = close_up(part(w, p, e)); } }
        }
      }
    }
    if (!T && sign(w, i - 1, '=') && sign(w, i - 2, ']') && !pair(w, i - 2, "==")) { int s = value_start(w, i - 1); if (s > 0 && sign(w, s, 'a') && strchr("{};)", w->w[s - 1].k)) T = guess(w, s, i - 1); } /* all["k"]=new(3); */
    if (!T && i > 3 && pair(w, i - 2, "??")) { /* m.GetValueOrDefault(k)??new() */
      int s = value_start(w, i - 2);
      T = s < 0 ? 0 : no_ask(guess(w, s, i - 2));
      if (T && (has_front(T, "IEnumerable<") || has_front(T, "IReadOnlyList<") || has_front(T, "IList<") || has_front(T, "ICollection<"))) T = fmt("List%s", strchr(T, '<'));
    }
    T = no_ask(T);
    if (T && (isupper((unsigned char)*T) || eq(T, "string")) && !strchr(T, '[')) cut_words(w, i, i + 1, fmt("new %s", T));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_newer(Words *w) {
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "required") && sign(w, i + 1, 'a') && in_words(w, i - 1, (const char *const[]){"public", "internal", 0})) cut_words(w, i, i + 1, "");
    if (sign(w, i, '[') && (strchr("=(,{:?[", w->w[i - 1].k) || same_word(w, i - 1, "return") || pair(w, i - 2, "=>"))) { /* [..xs,4]: [...xs,4] */
      int c = closing(w, i, w->n);
      for (int k = i + 1; k < c; k = next_comma(w, k, c) + 1) if (pair(w, k, "..") && !sign(w, k + 2, '.')) cut_words(w, k, k + 2, "...");
    }
  }
  for (int i = 1; i + 5 < w->n; i++) if (same_word(w, i, "new") && sign(w, i + 1, '[') && sign(w, i + 2, ']') && sign(w, i + 3, '{') && sign(w, i + 4, '(')) { /* new[]{("A",1)}: new (string,int)[]{("A",1)} */
    int c = closing(w, i + 4, w->n);
    Buf b = {0};
    bool well = c < w->n && next_comma(w, i + 5, c) < c && strchr(",}", w->w[c + 1].k);
    for (int k = i + 5; k < c && well; k = next_comma(w, k, c) + 1) { char *T = guess(w, k, next_comma(w, k, c)); if (T) put(&b, fmt("%s%s", b.p ? "," : "", T)); else well = false; }
    if (!well) continue;
    int s = its_statement(w, i), z = closing(w, i + 3, w->n);
    if (same_word(w, i - 1, "in") && s >= 0 && same_word(w, s, "foreach") && sign(w, z + 1, ')') && !bare_place(w, s)) { /* foreach(var (a,b) in new[]{("A",1)}) */
      char *all = free_name(w, "all_");
      cut_words(w, s, s, fmt("(%s)[] %s=new (%s)[]%s;", b.p, all, b.p, part(w, i + 3, z + 1)));
      cut_words(w, i, z + 1, all);
      return with_habits(w->s);
    }
    cut_words(w, i + 1, i + 3, fmt(" (%s)[]", b.p));
  }
  for (int i = 1; i + 3 < w->n; i++) if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"ToList", "ToArray", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, ')')) { /* "abc".ToList() */
    int s = value_start(w, i);
    char *T = s >= 0 ? guess(w, s, i) : 0;
    if (T && eq(T, "string")) cut_words(w, i + 1, i + 2, "ToCharArray");
  }
  if (nhabits) return with_habits(w->s);
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "when") || !sign(w, i + 1, '(') || !sign(w, i - 1, ')')) continue;
    int c = closing(w, i + 1, w->n), o = i - 1, kinds_ = 0;
    for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
    if (!same_word(w, o - 1, "catch") || !sign(w, c + 1, '{')) continue;
    for (int k = i + 2; k < c; k++) { /* e is A or B: e is A||e is B */
      if (same_word(w, k, "is")) kinds_++;
      if (!same_word(w, k, "or")) continue;
      int q = k;
      while (q > i && !same_word(w, q, "is")) q--;
      if (q == i || !sign(w, q - 1, 'a')) return 0;
      cut_words(w, k, k + 1, fmt("||%s is ", word_at(w, q - 1)));
    }
    if (nhabits) return with_habits(w->s);
    if (kinds_ || same_word(w, closing(w, c + 1, w->n) + 1, "catch") || !sign(w, o + 2, 'a')) continue;
    cut_words(w, i, c + 1, ""); /* catch(E e) when(ok(e)){...}: catch(E e){if(!(ok(e)))throw;...} */
    cut_words(w, c + 2, c + 2, fmt("if(!(%s))throw;", part(w, i + 2, c)));
    return with_habits(w->s);
  }
  if (strstr(w->s, "finally")) for (int i = 1; i + 1 < w->n; i++) { /* try{...}finally{f();} that something is thrown out of: catch(Exception e){f();throw e;}f(); */
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{')) continue;
    int z = closing(w, i + 1, w->n), o = z + 2, c = closing(w, o, w->n);
    if (!same_word(w, z + 1, "finally") || !sign(w, o, '{') || c >= w->n || bare_place(w, i)) continue;
    bool leaves = false;
    for (int k = i; k < c; k++) leaves |= in_words(w, k, (const char *const[]){"return", "break", "continue", "goto", 0});
    char *does = part(w, o + 1, c);
    Thrower f[400];
    int n = functions_of(w, f, 400);
    if (!leaves_with(w, f, n, i + 2, z, false) && !leaves_with(w, f, n, i + 2, z, true)) { /* nothing is thrown: what stands in it, and then f(); */
      int g = around_it(f, n, i);
      bool well = g >= 0;
      for (int k = i + 2; k < z && well; k++) {
        if (in_words(w, k, (const char *const[]){"break", "continue", "goto", 0}) || pair(w, k, "=>")) well = false;
        if (!same_word(w, k, "return")) continue;
        int s = find_sign(w, k, z, ';');
        char *T = part(w, f[g].type, f[g].name), *it = free_name(w, "given");
        if (s >= z || bare_place(w, k)) { well = false; break; }
        cut_words(w, k, s + 1, s == k + 1 ? fmt("%s return;", does) : fmt("%s %s=%s;%s return %s;", T, it, part(w, k + 1, s), does, it));
      }
      for (int k = o; k < c; k++) well &= !in_words(w, k, (const char *const[]){"return", "break", "continue", "goto", 0});
      if (!well) { nhabits = 0; continue; }
      int last = last_statement(w, i + 2, z);
      bool ends = last > 0 && same_word(w, last, "return");
      cut_words(w, i, i + 2, "");
      cut_words(w, z, c + 1, ends ? "" : does);
      return with_habits(w->s);
    }
    if (leaves) continue;
    cut_words(w, z + 1, c + 1, fmt("catch(Exception %s){%s throw %s;}%s", free_name(w, "passing"), does, free_name(w, "passing"), does));
    return with_habits(w->s);
  }
  for (int i = 1; i + 1 < w->n; i++) { /* catch(E e){...throw;}: throw e; */
    if (!same_word(w, i, "throw") || !sign(w, i + 1, ';')) continue;
    int o = i - 1;
    for (int d = 0; o > 0; o--) {
      if (sign(w, o, '}')) d++;
      if (!sign(w, o, '{') || d-- > 0) continue;
      if (same_word(w, o - 1, "catch")) break;
      if (!sign(w, o - 1, ')')) { d = 0; continue; }
      int k = o - 1;
      for (int b = 0; k > 0; k--) { if (sign(w, k, ')')) b++; if (sign(w, k, '(') && --b == 0) break; }
      if (same_word(w, k - 1, "catch")) { o = k; break; }
      d = 0;
    }
    if (o <= 0) continue;
    char *e = sign(w, o, '(') && sign(w, o + 2, 'a') ? word_at(w, o + 2) : free_name(w, "error");
    cut_words(w, i, i + 1, fmt("throw %s", e));
    if (sign(w, o, '{')) cut_words(w, o, o, fmt("(Exception %s)", e));
    else if (!sign(w, o + 2, 'a')) cut_words(w, o + 2, o + 2, fmt(" %s", e));
    return with_habits(w->s);
  }
  if (strstr(w->s, "StringWriter") && !strstr(w->s, "TextWriter")) { /* a StringBuilder does the same */
    for (int i = 0; i + 1 < w->n; i++) {
      if (same_word(w, i, "using") && (sign(w, i + 1, 'a') || sign(w, i + 1, '('))) { /* there is nothing to close */
        int p = i + 1 + sign(w, i + 1, '('), z = p + 5, c = p > i + 1 ? closing(w, i + 1, w->n) : w->n;
        if (sign(w, p + 1, 'a') && sign(w, p + 2, '=') && same_word(w, p + 3, "new") && same_word(w, p + 4, "StringWriter") && sign(w, z, '(') && sign(w, z + 1, ')')) {
          if (p == i + 1) cut_words(w, i, i + 1, "");
          else if (sign(w, c + 1, '{')) { cut_words(w, i, i + 2, "{"); cut_words(w, c, c + 2, ";"); }
        }
      }
    }
    if (nhabits) return with_habits(w->s);
    for (int i = 0; i + 1 < w->n; i++) {
      if (same_word(w, i, "StringWriter")) { cut_words(w, i, i + 1, "StringBuilder"); continue; }
      if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"Write", "WriteLine", 0}) || !sign(w, i + 2, '(')) continue;
      int s = value_start(w, i);
      char *T = s >= 0 ? guess(w, s, i) : 0;
      if (T && eq(T, "StringWriter")) cut_words(w, i + 1, i + 2, next_comma(w, i + 3, closing(w, i + 2, w->n)) < closing(w, i + 2, w->n) ? "AppendFormat" : same_word(w, i + 1, "Write") ? "Append" : "AppendLine");
    }
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *no_async(Words *w) { /* async Task<int> F(){await Task.Delay(1);return 3;} where every call is waited for at once: int F(){return 3;} */
  for (int i = 0; i < w->n; i++) {
    if (same_word(w, i, "Task") && sign(w, i + 1, '.') && !in_words(w, i + 2, (const char *const[]){"Delay", "CompletedTask", "FromResult", 0})) return 0;
    if ((same_word(w, i, "Task") || same_word(w, i, "ValueTask")) && !sign(w, i + 1, '.')) { int e = type_end(w, i, w->n); if (!sign(w, e, 'a') || !sign(w, e + 1, '(')) return 0; }
    if (in_words(w, i, (const char *const[]){"Thread", "Parallel", "IAsyncEnumerable", "SemaphoreSlim", "Channel", "CancellationToken", "CancellationTokenSource", "HttpClient", 0})) return 0;
  }
  Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) { /* a call that nobody waits for */
    if (!in_words(w, f[k].type, (const char *const[]){"Task", "ValueTask", 0})) continue;
    for (int i = 0; i < w->n; i++) if (same_word(w, i, word_at(w, f[k].name)) && i != f[k].name) { int s = sign(w, i - 1, '.') ? value_start(w, i - 1) : i; if (!same_word(w, s - 1, "await") && !(same_word(w, s - 1, "return"))) return 0; }
  }
  nhabits = 0;
  for (int i = 0; i < w->n; i++) {
    if (same_word(w, i, "async")) { cut_words(w, i, i + 1, ""); continue; }
    if (same_word(w, i, "await") && same_word(w, i + 1, "Task") && same_word(w, i + 3, "Delay")) { int z = find_sign(w, i, w->n, ';'); if (sign(w, z, ';') && strchr("{};", w->w[i - 1].k)) { cut_words(w, i, z + 1, ""); i = z; continue; } return 0; }
    if (same_word(w, i, "await")) { cut_words(w, i, i + 1, ""); continue; }
    if (same_word(w, i, "Task") && sign(w, i + 1, '.')) { if (same_word(w, i + 2, "FromResult")) { int e = sign(w, i + 3, '<') ? type_end(w, i + 2, w->n) : i + 3; cut_words(w, i, e, ""); } else if (same_word(w, i - 1, "return")) cut_words(w, i, i + 3, ""); else return 0; continue; }
    if (same_word(w, i, "Task") || same_word(w, i, "ValueTask")) { int e = type_end(w, i, w->n); cut_words(w, i, e, e == i + 1 ? "void" : part(w, i + 2, e - 1)); i = e - 1; continue; }
    if (sign(w, i, 'a') && sign(w, i - 1, '.')) { char *x = word_at(w, i); size_t l = strlen(x); if (l > 5 && eq(x + l - 5, "Async") && !written_here(w, x)) cut_words(w, i, i + 1, slice(x, 0, (int)l - 5)); }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool same_letters(const char *x, const char *y) { /* Name, _name and name */
  while (*x == '_') x++;
  while (*y == '_') y++;
  return tolower((unsigned char)*x) == tolower((unsigned char)*y) && eq(x + (*x != 0), y + (*y != 0));
}
static char *first_makers(Words *w) { /* class Item(string name,int n):Base(n){public string Name{get;}=name;public int Two()=>n*2;}: fields, and public Item(string name,int n):base(n){...} */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i - 1, (const char *const[]){"class", "struct", 0}) || same_word(w, i - 2, "record") || !sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), o = c + 1, base = 0, base_c = 0;
    if (sign(w, o, ':')) while (o < w->n && !strchr("{;", w->w[o].k)) { if (sign(w, o, '(')) { base = o; o = base_c = closing(w, o, w->n); } o++; }
    if (o >= w->n) return 0;
    int end = sign(w, o, '{') ? closing(w, o, w->n) : o, n = 0;
    char *apart = each_field(w); /* public int X=x,Y=y; */
    if (apart) return apart;
    char *names[24], *types[24];
    for (int k = i + 2; k < c; k = next_comma(w, k, c) + 1) { int z = next_comma(w, k, c), m = z; for (int q = k; q < z; q++) if (sign(w, q, '=')) { m = q; break; } if (n == 24 || m < k + 2 || !sign(w, m - 1, 'a')) return 0; names[n] = word_at(w, m - 1); types[n++] = part(w, k, m - 1); }
    nhabits = 0;
    char *here[24]; /* what it is called in the members: string Name=>name; and int Start and start are one name in Fractal */
    for (int m = 0; m < n; m++) {
      here[m] = names[m];
      for (int k = o + 1; k < end; k++) if (sign(w, k, 'a') && !of_it(w, k) && !eq(word_at(w, k), names[m]) && same_letters(word_at(w, k), names[m]) && strchr(";={(,", w->w[k + 1].k) && (sign(w, k - 1, 'a') || strchr(">]?,", w->w[k - 1].k))) here[m] = fmt("%sGiven", names[m]);
    }
    Buf sets = {0}, fields = {0};
    put(&sets, "");
    put(&fields, "");
    bool kept[24] = {0}, own[24] = {0}; /* class A(string name){readonly string name=name.Trim();...}: in the members it is the field */
    for (int k = o + 1; k < end; k++) { if (strchr("{([", w->w[k].k)) { k = closing(w, k, end); continue; } for (int m = 0; m < n; m++) own[m] |= same_word(w, k, names[m]) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && (sign(w, k + 1, ';') || (sign(w, k + 1, '=') && !pair(w, k + 1, "=>"))); if (sign(w, k, '=')) k = find_sign(w, k, end, ';'); }
    for (int k = o + 1; k < end;) { /* what each member needs of them */
      int from = k, eq_ = 0, z = k;
      for (; z < end; z++) {
        if (strchr("([", w->w[z].k)) { z = closing(w, z, end); continue; }
        if (sign(w, z, '{')) { int e = closing(w, z, end); if (sign(w, e + 1, '=') && !pair(w, e + 1, "=>") && !eq_) { eq_ = e + 1; z = find_sign(w, e, end, ';'); break; } z = e; if (!eq_) break; continue; }
        if (pair(w, z, "=>")) { z = find_sign(w, z, end, ';'); break; } /* int Of(int n)=>n>=from?1:2; */
        if (sign(w, z, '=') && !eq_) eq_ = z;
        if (sign(w, z, ';')) break;
      }
      bool still = false, uses = false;
      for (int q = from; q < (eq_ ? eq_ : z); q++) still |= in_words(w, q, (const char *const[]){"static", "const", 0});
      if (eq_ && !still) {
        for (int q = eq_; q < z; q++) for (int m = 0; m < n; m++) uses |= same_word(w, q, names[m]) && !of_it(w, q);
        for (int q = eq_; q < z && !uses; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$') for (int m = 0; m < n; m++) uses |= strstr(word_at(w, q), names[m]) != 0;
        if (uses) {
          int name = sign(w, eq_ - 1, '}') ? 0 : eq_ - 1;
          if (!name) for (int q = eq_ - 1, d = 0; q > from; q--) { if (sign(w, q, '}')) d++; if (sign(w, q, '{') && --d == 0) { name = q - 1; break; } }
          put(&sets, fmt("this.%s%s;", word_at(w, name), part(w, eq_, z)));
          cut_words(w, eq_, z + 1, sign(w, eq_ - 1, '}') ? "" : ";");
          k = z + 1;
          continue;
        }
      }
      for (int q = from; q <= z && q < end; q++) for (int m = 0; m < n; m++) {
        if (own[m]) continue;
        if (same_word(w, q, names[m]) && !of_it(w, q) && !sign(w, q + 1, ':')) { kept[m] = true; if (here[m] != names[m]) cut_words(w, q, q + 1, here[m]); }
        if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && strstr(word_at(w, q), names[m])) { kept[m] = true; if (here[m] != names[m]) cut_words(w, q, q + 1, named_anew(word_at(w, q), names[m], here[m])); }
      }
      k = z + 1;
    }
    for (int m = 0; m < n; m++) if (kept[m]) { put(&fields, fmt("private %s %s;", types[m], here[m])); put(&sets, fmt("this.%s=%s;", here[m], names[m])); }
    char *maker = fmt("%spublic %s(%s)%s{%s}", fields.p, word_at(w, i), part(w, i + 2, c), base ? fmt(":base%s", part(w, base, base_c + 1)) : "", sets.p);
    if (base) cut_words(w, base, base_c + 1, "");
    cut_words(w, i + 1, c + 1, "");
    if (sign(w, o, '{')) cut_words(w, o + 1, o + 1, maker); else cut_words(w, o, o + 1, fmt("{%s}", maker));
    return with_habits(w->s);
  }
  return 0;
}
static const char in_base[] = "\nstatic class Based{public static string WrittenIn(long n,int b,int bits){if(n<0&&b!=10)n+=bits==32?4294967296L:0;if(n==0)return \"0\";if(n<0)return b==10?n.ToString():Below(n,b);string s=\"\";while(n>0){int d=(int)(n%b);s=(char)(d<10?'0'+d:'a'+d-10)+s;n/=b;}return s;}"
  "static string Below(long n,int b){int step=b==16?4:b==8?3:1;string s=\"\";for(int i=0;i<64;i+=step){int d=0;for(int k=0;k<step&&i+k<64;k++)if(((n>>(i+k))&1)!=0)d+=1<<k;s=(char)(d<10?'0'+d:'a'+d-10)+s;}return s;}"
  "public static long ReadIn(string s,int b,int bits){long n=0;if(b==16&&(s.StartsWith(\"0x\")||s.StartsWith(\"0X\")))s=s.Substring(2);if(s.Length==0)throw new FormatException(\"Could not find any recognizable digits.\");foreach(char c in s){int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;if(d>=b&&n==0)throw new FormatException(\"Could not find any recognizable digits.\");if(d>=b)throw new FormatException(\"Additional non-parsable characters are at the end of the string.\");n=n*b+d;"
  "if(bits==32&&n>4294967295L)throw new OverflowException(\"Value was either too large or too small for a UInt32.\");}return bits==32&&n>2147483647L?n-4294967296L:n;}}\n";
static char *in_holes(Words *w, int i, char *(*step)(Words *, int, int));
static Words hole_words(Words *w, int i, const char *x);
static char *hole_after(Words *w, int i, const char *now);
static char *bases_in(Words *w, int from, int to) {
  nhabits = 0;
  for (int i = from; i + 4 < to; i++) {
    if (!same_word(w, i, "Convert") || of_it(w, i) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), text = same_word(w, i + 2, "ToString"), wide = same_word(w, i + 2, "ToInt64");
    if (c >= w->n || m >= c || next_comma(w, m + 1, c) < c || !(text || wide || same_word(w, i + 2, "ToInt32"))) continue;
    if (!sign(w, m + 1, '0') || m + 2 != c || !in_words(w, m + 1, (const char *const[]){"2", "8", "10", "16", 0})) continue;
    char *T = text ? guess(w, i + 4, m) : 0;
    if (text && (!T || !(eq(T, "int") || eq(T, "long") || eq(T, "byte")))) continue;
    cut_words(w, i, i + 4, text ? "Based.WrittenIn(" : wide ? "Based.ReadIn(" : "(int)Based.ReadIn(");
    cut_words(w, c, c, wide || (text && eq(T, "long")) ? ",64" : ",32");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_bases(Words *w) { /* Convert.ToString(n,2)  Convert.ToInt32("ff",16), in the { } of a text too */
  char *now = bases_in(w, 0, w->n);
  for (int i = 1; i < w->n && !now; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "Convert.To")) now = in_holes(w, i, bases_in);
  return now ? fmt("%s%s", now, class_named(w, "Based") < 0 ? in_base : "") : 0;
}
