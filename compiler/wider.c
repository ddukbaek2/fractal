/* More of what C# programs are made of: static void Main()=>F();  return memo[n]=x;  using on classes of the program, [Flags], Deconstruct, an IEnumerable of one's own, a yield that never ends. Each becomes C# that the other steps know. */
static char *arrow_main(Words *w) { /* static void Main()=>F();: static void Main(){F();} */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Main") || !sign(w, i + 1, '(') || !(same_word(w, i - 1, "void") || same_word(w, i - 1, "Task"))) continue;
    int c = closing(w, i + 1, w->n), e = find_sign(w, c, w->n, ';');
    if (c >= w->n || e >= w->n || !pair(w, c + 1, "=>")) return 0;
    nhabits = 0;
    cut_words(w, c + 1, c + 3, "{");
    cut_words(w, e + 1, e + 1, "}");
    return with_habits(w->s);
  }
  return 0;
}
static int plain_set(Words *w, int a, int e) { /* a..e is x=value: where the = stands, or -1 */
  int k = a;
  if (!sign(w, k, 'a')) return -1;
  for (k++; k < e; k++) {
    if (sign(w, k, '[') ) { k = closing(w, k, e); continue; }
    if (sign(w, k, '.') && sign(w, k + 1, 'a')) { k++; continue; }
    break;
  }
  return k < e && sign(w, k, '=') && !pair(w, k, "==") && !pair(w, k, "=>") ? k : -1;
}
static char *given_and_kept(Words *w) { /* return memo[n]=F(n-1);: var kept=F(n-1);memo[n]=kept;return kept;   return a?b:memo[n]=c;: if(a)return b;return memo[n]=c; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "return")) continue;
    int e = find_sign(w, i, w->n, ';'), at = plain_set(w, i + 1, e);
    if (e >= w->n) continue;
    bool bare = bare_place(w, i) || !strchr("{};", w->w[i - 1].k);
    if (at > 0) {
      char *x = free_name(w, "kept_"), *X = part(w, i + 1, at);
      nhabits = 0;
      cut_words(w, i, e + 1, fmt("%svar %s=%s;%s=%s;return %s;%s", bare ? "{" : "", x, part(w, at + 1, e), X, x, x, bare ? "}" : ""));
      return with_habits(w->s);
    }
    bool sets = false;
    int q = -1, m = -1, d = 0;
    for (int k = i + 1; k < e; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, e); continue; }
      if (sign(w, k, '?') && !sign(w, k + 1, '?') && !sign(w, k - 1, '?') && !sign(w, k + 1, '.') && !sign(w, k + 1, '[')) { if (q < 0) q = k; d++; }
      if (sign(w, k, ':') && d > 0 && --d == 0 && m < 0) m = k;
      if (m > 0 && sign(w, k, '=') && strchr("a]", w->w[k - 1].k) && !strchr("=>", w->w[k + 1].k)) sets = true;
    }
    if (!sets || q < 0 || m < 0) continue;
    nhabits = 0;
    cut_words(w, i, e + 1, fmt("%sif(%s)return %s;return %s;%s", bare ? "{" : "", part(w, i + 1, q), part(w, q + 1, m), part(w, m + 1, e), bare ? "}" : ""));
    return with_habits(w->s);
  }
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) { /* static long F(int n)=>n<2?n:memo[n]=F(n-1); */
    if (sign(w, f[g].open, '{') || same_word(w, f[g].name - 1, "void")) continue;
    int a = f[g].open + 2, e = f[g].end - 1;
    bool sets = plain_set(w, a, e) > 0;
    for (int k = a, m = 0; k < e && !sets; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, e); continue; }
      if (sign(w, k, ':')) m = 1;
      if (m && sign(w, k, '=') && strchr("a]", w->w[k - 1].k) && !strchr("=>", w->w[k + 1].k)) sets = true;
    }
    if (!sets || class_named(w, word_at(w, f[g].name)) >= 0) continue;
    nhabits = 0;
    cut_words(w, f[g].open, a, "{return ");
    cut_words(w, e + 1, e + 1, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *own_using(Words *w) { /* using(var a=new Res()){...}  using var a=new Res();: {var a=new Res();try{...}finally{a.Dispose();}}. where nothing is thrown, the Dispose goes where the block is left */
  for (int i = w->n - 5; i > 0; i--) { /* what is in it first */
    if (!same_word(w, i, "using")) continue;
    bool in = sign(w, i + 1, '(');
    if (!in && !(sign(w, i + 1, 'a') && (sign(w, i + 2, 'a') || shuts_type(w, find_sign(w, i, w->n, '=') - 2)))) continue;
    int a = i + 1 + in, e = in ? closing(w, i + 1, w->n) : find_sign(w, i, w->n, ';'), v = find_sign(w, a, e, '=');
    if (e >= w->n || v >= e || !sign(w, v - 1, 'a') || !strchr("{};)", w->w[i - 1].k)) continue;
    char *X = word_at(w, v - 1), *T = same_word(w, a, "var") ? guess(w, v + 1, e) : close_up(part(w, a, v - 1));
    int cn = T ? class_named(w, no_ask(T)) : -1;
    if (cn < 1 || !same_word(w, cn - 1, "class") || !member_type(w, no_ask(T), "Dispose", true)) continue;
    int from, to;
    if (in) { from = e + 1; to = sign(w, from, '{') ? closing(w, from, w->n) : statement_end(w, from, w->n); if (sign(w, from, '{')) from++; else if (same_word(w, from, "using")) continue; }
    else { from = e + 1; to = closing(w, opens_at(w, i - 1), w->n); }
    if (to >= w->n) continue;
    bool body = in && sign(w, e + 1, '{'), throws_ = anywhere(w, 0, w->n, "throw");
    char *leave = fmt("%s.Dispose();", X);
    nhabits = 0;
    if (throws_) {
      cut_words(w, i, from, fmt("{%s;try{", part(w, a, e)));
      cut_words(w, to, to + body, fmt("}finally{%s}}", leave));
      return with_habits(w->s);
    }
    bool ended = false, well = true;
    for (int k = from; k < to && well; k++) {
      if (in_words(w, k, (const char *const[]){"break", "continue", "goto", 0})) { /* out of a loop that began before */
        bool own = false;
        for (int q = from; q < k; q++) if (in_words(w, q, (const char *const[]){"for", "foreach", "while", "switch", 0}) && sign(w, q + 1, '(') && statement_end(w, closing(w, q + 1, w->n) + 1, w->n) > k) own = true;
        well &= own && !same_word(w, k, "goto");
      }
      if (same_word(w, k, "yield")) well = false;
      if (!same_word(w, k, "return")) continue;
      int z = find_sign(w, k, to, ';');
      bool bare = bare_place(w, k);
      if (z == k + 1) cut_words(w, k, z + 1, fmt("{%sreturn;}", leave));
      else { char *r = free_name(w, "result_"); cut_words(w, k, z + 1, fmt("%svar %s=%s;%sreturn %s;%s", "{", r, part(w, k + 1, z), leave, r, "}")); }
      if (z + 1 == to && !bare) ended = true;
      k = z;
    }
    if (!well) continue;
    cut_words(w, i, from, fmt("%s%s;", in ? "{" : "", part(w, a, e)));
    if (!ended) cut_words(w, to, to, leave);
    if (in && !body) cut_words(w, to, to, "}");
    return with_habits(w->s);
  }
  for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, "IDisposable") && (sign(w, i - 1, ':') || sign(w, i - 1, ',')) && !anywhere(w, 0, w->n, "using")) { /* nobody else asks for it */
    int o = i;
    for (int k = 0; k < w->n; k++) if (k != i && same_word(w, k, "IDisposable") && !sign(w, k - 1, ':') && !sign(w, k - 1, ',')) return 0;
    nhabits = 0;
    if (sign(w, i + 1, ',')) cut_words(w, i, i + 2, ""); else cut_words(w, o - 1, i + 1, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *flags(Words *w) { /* [Flags]enum Perm{None=0,R=1,W=2}: numbers with names, static class Perm{public const int None=0;...}, and Perm.Shown(p) where one is written */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Flags") || !sign(w, i - 1, '[') || !sign(w, i + 1, ']')) continue;
    int k = i + 2;
    while (in_words(w, k, (const char *const[]){"public", "internal", "private", "protected", 0})) k++;
    if (!same_word(w, k, "enum")) continue;
    char *E = word_at(w, k + 1);
    int o = find_sign(w, k, w->n, '{'), c = closing(w, o, w->n), n = 0;
    if (c >= w->n) continue;
    bool joined = false; /* only one that is put together of several needs all this */
    for (int q = 1; q + 3 < w->n && !joined; q++) joined = (q > o && q < c && strchr("|~", w->w[q].k)) || (same_word(w, q, E) && sign(w, q + 1, '.') && (strchr("|&~^", w->w[q - 1].k) || strchr("|&^", w->w[q + 3].k))) || same_word(w, q, "HasFlag");
    if (!joined) continue;
    char *names[64], *values[64];
    bool well = true;
    for (int a = o + 1; a < c && well; n++) {
      int z = next_comma(w, a, c);
      if (z == a) break;
      well = n < 64 && sign(w, a, 'a') && (z == a + 1 || sign(w, a + 1, '='));
      if (!well) break;
      names[n] = word_at(w, a);
      values[n] = z > a + 1 ? part(w, a + 2, z) : n ? fmt("%s+1", names[n - 1]) : "0";
      a = z + 1;
    }
    if (!well || !n) return 0;
    char *said[200];
    int ns = 0;
    for (int q = 0; q < w->n; q++) { /* what has this type */
      if (!same_word(w, q, E) || (q >= k && q < c)) continue;
      if (sign(w, q - 1, '<') || (sign(w, q - 1, ',') && sign(w, q + 1, '>')) || same_word(w, q - 1, "is") || sign(w, q + 1, '[') || sign(w, q + 1, '?') || (sign(w, q - 1, '(') && same_word(w, q - 2, "typeof"))) return 0;
      if (sign(w, q + 1, 'a')) { if (ns == 200) return 0; said[ns++] = word_at(w, q + 1); }
    }
    for (int q = 1; q + 3 < w->n; q++) if (same_word(w, q, "var") && sign(w, q + 2, '=')) { /* var p=Perm.R|Perm.W; */
      int z = find_sign(w, q, w->n, ';');
      char *T = guess(w, q + 3, z);
      if ((T && eq(T, E)) || (same_word(w, q + 3, E) && sign(w, q + 4, '.')) || (sign(w, q + 3, '(') && same_word(w, q + 4, E))) { if (ns == 200) return 0; said[ns++] = word_at(w, q + 1); }
    }
    nhabits = 0;
    bool shown = false;
#define ONE_OF(X) ({ bool is_ = false; for (int v_ = 0; v_ < ns; v_++) is_ |= eq(said[v_], X); is_; })
    for (int q = 1; q + 1 < w->n; q++) {
      if (q == i - 1) { q = c; continue; }
      if (sign(w, q, '"') && w->s[w->w[q].from] == '$') {
        char *t = word_at(w, q);
        Buf b = {0};
        put(&b, "");
        for (char *p = t; *p;) {
          if (*p != '{' || p[1] == '{') { int two = (*p == '{' || *p == '}') && p[1] == *p; put_n(&b, p, 1 + (size_t)two); p += 1 + two; continue; }
          char *z = p + 1;
          for (int d = 0; *z && !(d == 0 && *z == '}'); z++) d += strchr("([{", *z) ? 1 : strchr(")]}", *z) ? -1 : 0;
          if (!*z) return 0;
          char *in = slice(t, (int)(p - t) + 1, (int)(z - t)), *last = strrchr(in, '.');
          Words h = words_of(fmt("%s", in));
          bool path = true, has = false;
          for (int m = 0; m < h.n; m++) { path &= strchr("a.", h.w[m].k) != 0; has |= sign(&h, m, 'a') && (ONE_OF(word_at(&h, m)) || same_word(&h, m, E)); }
          last = last ? last + 1 : in;
          if (has && path && (ONE_OF(last) || (h.n == 3 && same_word(&h, 0, E)))) { in = fmt("%s.Shown(%s)", E, in); shown = true; }
          else if (has) {
            int at = -1;
            for (int m = 1; m + 2 < h.n; m++) if (same_word(&h, m, "HasFlag") && sign(&h, m - 1, '.') && sign(&h, m + 1, '(') && closing(&h, m + 1, h.n) == h.n - 1) at = m;
            if (at > 1) in = fmt("((%s&(%s))==(%s))", part(&h, 0, at - 1), part(&h, at + 2, h.n - 1), part(&h, at + 2, h.n - 1));
            else if (!(sign(&h, 0, '(') && same_word(&h, 1, "int") && sign(&h, 2, ')')) && !strstr(in, "==") && !strstr(in, "!=")) return 0;
          }
          put(&b, fmt("{%s}", in));
          p = z + 1;
        }
        if (!eq(b.p, t)) cut_words(w, q, q + 1, b.p);
        continue;
      }
      if (same_word(w, q, "HasFlag") && of_it(w, q) && sign(w, q + 1, '(')) {
        int s = value_start(w, q - 1), z = closing(w, q + 1, w->n);
        if (s < 0) return 0;
        char *F = part(w, q + 2, z);
        cut_words(w, s, s, "((");
        cut_words(w, q - 1, z + 1, fmt("&(%s))==(%s))", F, F));
        q = z;
        continue;
      }
      if (sign(w, q, '(') && !sign(w, q - 1, 'a') && closing(w, q, w->n) < w->n) { /* (p&Perm.X) in a text */
        int z = closing(w, q, w->n);
        bool only = z > q + 2, bits_ = false, has = false;
        for (int m = q + 1; m < z; m++) { only &= strchr("a.|&^~()", w->w[m].k) != 0 && !same_word(w, m, "HasFlag"); bits_ |= strchr("|&^~", w->w[m].k) != 0; has |= sign(w, m, 'a') && (ONE_OF(word_at(w, m)) || same_word(w, m, E)); }
        if (only && bits_ && has && ((sign(w, q - 1, '+') && !sign(w, z + 1, '=')) || (sign(w, z + 1, '+') && sign(w, z + 2, '"')))) { cut_words(w, q, q, fmt("%s.Shown", E)); shown = true; q = z; continue; }
      }
      if (same_word(w, q, "Enum") && sign(w, q + 1, '.')) return 0;
      if (sign(w, q, 'a') && !of_it(w, q) && (ONE_OF(word_at(w, q)) || same_word(w, q, E)) && !sign(w, q + 1, 'a')) {
        int s = q, z = value_end(w, q, w->n);
        while (z < w->n && strchr("|&^", w->w[z].k) && !sign(w, z + 1, w->w[z].k)) z = value_end(w, z + 1 + (sign(w, z + 1, '~')), w->n);
        char *T = z > s ? word_at(w, z - 1) : 0;
        bool its = T && (z == s + 1 || (sign(w, z - 1, 'a') && (ONE_OF(T) || same_word(w, z - 3, E))));
        bool calls = sign(w, s - 1, '(') && sign(w, z, ')') && in_words(w, s - 2, (const char *const[]){"WriteLine", "Write", 0}), adds = its && ((sign(w, s - 1, '+') && !sign(w, s - 2, '+')) || (sign(w, z, '+') && sign(w, z + 1, '"')));
        if (its && (calls || adds)) { cut_words(w, s, s, fmt("%s.Shown(", E)); cut_words(w, z, z, ")"); shown = true; for (int m = s; m < z; m++) if (same_word(w, m, "HasFlag")) return 0; q = z - 1; continue; }
        if (sign(w, z, '.') && same_word(w, z + 1, "ToString")) return 0;
        if (same_word(w, z - 1, "ToString") ) return 0;
      }
      if (same_word(w, q, E) && !sign(w, q + 1, '.')) cut_words(w, q, q + 1, "int");
    }
#undef ONE_OF
    Buf b = {0};
    put(&b, fmt("static class %s{", E));
    for (int q = 0; q < n; q++) put(&b, fmt("public const int %s=%s;", names[q], values[q]));
    if (shown) { /* the names of its parts, the biggest first as .NET looks for them */
      put(&b, "public static string Shown(int all){");
      for (int q = 0; q < n; q++) put(&b, fmt("if(all==%s)return \"%s\";", names[q], names[q]));
      put(&b, "var said=new List<string>();int rest=all;");
      for (int q = n - 1; q >= 0; q--) put(&b, fmt("if(%s!=0&&(rest&%s)==%s){said.Insert(0,\"%s\");rest-=%s;}", names[q], names[q], names[q], names[q], names[q]));
      put(&b, "return rest!=0||all==0?all.ToString():string.Join(\", \",said);}");
    }
    put(&b, "}");
    cut_words(w, i - 1, c + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *deconstructed(Words *w) { /* var(a,b)=v;, and the class of v has Deconstruct(out..,out..): v.Deconstruct(out var a,out var b); */
  if (!anywhere(w, 0, w->n, "Deconstruct")) return 0;
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "var") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), e = find_sign(w, c, w->n, ';');
    if (c >= w->n || e >= w->n || !sign(w, c + 1, '=') || its_statement(w, i) != i) continue;
    char *T = guess(w, c + 2, e);
    if (!T || class_named(w, no_ask(T)) < 0 || !member_type(w, no_ask(T), "Deconstruct", true)) continue;
    bool path = plain_path(w, c + 2, e);
    char *x = path ? part(w, c + 2, e) : free_name(w, "whole_");
    Buf b = {0};
    put(&b, path ? "" : fmt("var %s=%s;", x, part(w, c + 2, e)));
    put(&b, fmt("%s.Deconstruct(", x));
    for (int k = i + 2; k < c; k += 2) put(&b, fmt("%sout var %s", k > i + 2 ? "," : "", same_word(w, k, "_") ? free_name(w, fmt("left%d_", k)) : word_at(w, k)));
    put(&b, ");");
    nhabits = 0;
    cut_words(w, i, e + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static bool its_kind(char *T, const char *C) { char *t = no_ask(T); size_t n = strlen(C); return !strncmp(t, C, n) && (!t[n] || t[n] == '<'); } /* Bag  Bag<int> */
static char *own_lists(Words *w) { /* class Bag:IEnumerable<int>{...public IEnumerator<int> GetEnumerator(){...yield...}}: public IEnumerable<int> EachOne(){...}, and foreach(var x in bag.EachOne()) */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "GetEnumerator") || of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, ')') || !sign(w, i - 1, '>')) continue;
    char *C = class_around(w, i);
    int t = i - 1, cn = C ? class_named(w, C) : -1;
    while (t > 0 && !sign(w, t, '<')) t--;
    t--;
    if (cn < 1 || !same_word(w, t, "IEnumerator") || !same_word(w, cn - 1, "class")) continue;
    int o = find_sign(w, cn, w->n, '{'), c = closing(w, o, w->n), e = sign(w, i + 3, '{') ? closing(w, i + 3, w->n) + 1 : find_sign(w, i, w->n, ';') + 1;
    char *E = close_up(part(w, t + 2, i - 1));
    nhabits = 0;
    int gives = sign(w, i + 3, '{') ? (same_word(w, i + 4, "return") ? i + 5 : -1) : i + 5; /* =>items.GetEnumerator() */
    bool hands = gives > 0 && same_word(w, e - (sign(w, i + 3, '{') ? 5 : 4), "GetEnumerator");
    if (hands) {
      int g = e - (sign(w, i + 3, '{') ? 5 : 4);
      char *items = part(w, gives, g - 1);
      if (sign(w, gives, '(')) { int z = closing(w, gives, g); if (z == g - 2 && !sign(w, gives + 1, '(')) items = part(w, gives + 1, z); }
      cut_words(w, i, e, fmt("EachOne(){return %s;}", items));
    } else cut_words(w, i, i + 1, "EachOne");
    cut_words(w, t, t + 1, "IEnumerable");
    for (int k = o + 1; k < c; k++) { /* IEnumerator IEnumerable.GetEnumerator()=>GetEnumerator(); */
      if (k == i || !same_word(w, k, "GetEnumerator") || !of_it(w, k) || !same_word(w, k - 2, "IEnumerable") || !sign(w, k + 1, '(') || (k > i && k < e)) continue;
      int a = header_start(w, k), z = sign(w, k + 3, '{') ? closing(w, k + 3, w->n) + 1 : find_sign(w, k, w->n, ';') + 1;
      cut_words(w, a, z, "");
      k = z;
    }
    for (int k = cn + 1; k < o; k++) if (same_word(w, k, "IEnumerable") && sign(w, k + 1, '<')) {
      int z = whole_type(w, k, o);
      if (sign(w, z, ',')) cut_words(w, k, z + 1, ""); else cut_words(w, k - 1, z, "");
    }
    for (int k = 1; k + 3 < w->n; k++) {
      if (same_word(w, k, "foreach") && sign(w, k + 1, '(')) {
        int z = closing(w, k + 1, w->n), in = k + 2;
        while (in < z && !same_word(w, in, "in")) in++;
        char *T = in < z ? guess(w, in + 1, z) : 0;
        if (T && its_kind(T, C)) cut_words(w, z, z, same_word(w, in + 1, "this") && 0 ? "" : ".EachOne()");
        continue;
      }
      if (sign(w, k, '.') && sign(w, k + 1, 'a') && sign(w, k + 2, '(') && strchr("a)]", w->w[k - 1].k)) {
        int s = value_start(w, k);
        char *T = s < 0 ? 0 : guess(w, s, k);
        if (!T || !its_kind(T, C) || member_type(w, C, word_at(w, k + 1), true) || in_words(w, k + 1, (const char *const[]){"ToString", "Equals", "GetHashCode", "GetType", 0})) continue;
        if (same_word(w, k + 1, "GetEnumerator")) return 0;
        cut_words(w, k, k, ".EachOne()");
      }
      if (same_word(w, k, "string") && same_word(w, k + 2, "Join")) { int z = closing(w, k + 3, w->n), m = next_comma(w, k + 4, z); char *T = m < z ? guess(w, m + 1, z) : 0; if (T && its_kind(T, C)) cut_words(w, z, z, ".EachOne()"); }
    }
    (void)E;
    return with_habits(w->s);
  }
  return 0;
}
static bool quiet_part(Words *w, Thrower *f, int n, int a, int b, int deep);
static char *as_many(Words *w) { /* Primes().Take(6), and Primes yields without an end: Primes(6), which stops there */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) {
    if (!sign(w, f[g].open, '{') || !word_in(w, f[g].open, f[g].end, "yield") || word_in(w, f[g].open, f[g].end, "try") || sign(w, f[g].c - 1, ']')) continue;
    bool endless = false;
    for (int i = f[g].open; i < f[g].end; i++) if ((same_word(w, i, "while") && same_word(w, i + 2, "true") && sign(w, i + 3, ')')) || (same_word(w, i, "for") && sign(w, i + 1, '(') && sign(w, find_sign(w, i + 2, f[g].end, ';') + 1, ';'))) {
      int b = closing(w, i + 1, w->n) + 1, e = sign(w, b, '{') ? closing(w, b, w->n) : find_sign(w, b, w->n, ';');
      bool out = false;
      for (int k = b; k < e; k++) if (same_word(w, k, "yield") && same_word(w, k + 1, "break")) out = true;
      endless |= !out;
    }
    char *F = word_at(w, f[g].name);
    if (!endless || word_in(w, f[g].o, f[g].c, "most_") || word_in(w, f[g].o, f[g].c, "this")) continue;
    int calls = 0;
    for (int k = 4; k + 2 < w->n; k++) { /* foreach(var p in Primes().TakeWhile(x=>x<20))F(p);: if(!(p<20))break; */
      if (!same_word(w, k, F) || k == f[g].name || !sign(w, k + 1, '(')) continue;
      int c = closing(w, k + 1, w->n), z = same_word(w, c + 2, "TakeWhile") ? closing(w, c + 3, w->n) : 0;
      if (!z || !same_word(w, k - 1, "in") || !same_word(w, k - 5, "foreach") || !sign(w, z + 1, ')') || !sign(w, c + 4, 'a') || !pair(w, c + 5, "=>")) continue;
      int b = z + 2, e = statement_end(w, b, w->n);
      nhabits = 0;
      cut_words(w, c + 1, z + 1, "");
      cut_words(w, b, b, fmt("{if(!(%s))break;", named_anew(part(w, c + 7, z), word_at(w, c + 4), word_at(w, k - 2))));
      cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
    int through = -1;
    for (int k = 1; k + 2 < w->n; k++) {
      if (!same_word(w, k, F) || k == f[g].name) continue;
      int c = closing(w, k + 1, w->n);
      calls++;
      if (sign(w, k + 1, '(') && same_word(w, k - 1, "in") && same_word(w, k - 5, "foreach") && sign(w, c + 1, ')')) { through = k; continue; } /* until somebody has seen enough */
      if (!sign(w, k + 1, '(') || !sign(w, c + 1, '.') || !same_word(w, c + 2, "Take") || !sign(w, c + 3, '(')) return 0;
    }
    if (!calls) return 0;
    if (through >= 0) {
      if (!quiet_part(w, f, n, f[g].open, f[g].end, 0)) return 0;
      int k = through, c = closing(w, k + 1, w->n), b = c + 2, e = statement_end(w, b, w->n);
      for (int m = k + 2; m < c; m++) if (sign(w, m, '(')) return 0;
      char *more = free_name(w, "more_"), *most = free_name(w, "enough_"), *at = free_name(w, "at_"), *got = free_name(w, "got_"), *A = part(w, k + 2, c);
      nhabits = 0;
      cut_words(w, k - 5, b, fmt("{int %s=64;int %s=0;bool %s=true;while(%s){var %s=%s(%s).Take(%s).ToList();while(%s&&%s<%s.Count){var %s=%s[%s];%s++;", most, at, more, more, got, F, A, most, more, at, got, word_at(w, k - 2), got, at, at));
      for (int m = b; m < e; m++) {
        if (in_words(w, m, (const char *const[]){"for", "foreach", "while", "switch", 0}) && sign(w, m + 1, '(')) { m = statement_end(w, closing(w, m + 1, w->n) + 1, w->n) - 1; continue; }
        if (same_word(w, m, "do")) return 0;
        if (same_word(w, m, "break")) cut_words(w, m, m + 2, fmt("{%s=false;break;}", more));
      }
      cut_words(w, e, e, fmt("}if(%s.Count<%s)%s=false;%s=%s*2;}}", got, most, more, most, most));
      return with_habits(w->s);
    }
    nhabits = 0;
    cut_words(w, f[g].c, f[g].c, f[g].c == f[g].o + 1 ? "int most_" : ",int most_");
    cut_words(w, f[g].open + 1, f[g].open + 1, "if(most_<1)yield break;int given_=0;");
    for (int k = f[g].open; k < f[g].end; k++) if (same_word(w, k, "yield") && same_word(w, k + 1, "return")) {
      int e = find_sign(w, k, w->n, ';');
      cut_words(w, k, k, "{");
      cut_words(w, e + 1, e + 1, "given_++;if(given_>=most_)yield break;}");
      k = e;
    }
    for (int k = 1; k + 2 < w->n; k++) if (same_word(w, k, F) && k != f[g].name) {
      int c = closing(w, k + 1, w->n), z = closing(w, c + 3, w->n);
      cut_words(w, c, c + 1, fmt("%s%s)", c == k + 2 ? "" : ",", part(w, c + 4, z)));
      cut_words(w, c + 1, z + 1, "");
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *counted_first(Words *w) { /* if(i++%3==0)F();: {int was=i;i++;if(was%3==0)F();} */
  for (int i = 3; i + 4 < w->n; i++) {
    bool up = pair(w, i + 1, "++");
    if (!sign(w, i, 'a') || of_it(w, i) || !(up || pair(w, i + 1, "--")) || (strchr("+-", w->w[i + 3].k) && sign(w, i + 3, w->w[i + 1].k))) continue;
    int s = its_statement(w, i);
    if (s < 0 || !(same_word(w, s, "if") || same_word(w, s, "return") || (same_word(w, s, "Console") && 0)) || i == s) continue;
    int z = same_word(w, s, "if") ? closing(w, s + 1, w->n) : find_sign(w, s, w->n, ';'), times = 0;
    if (i > z) continue;
    for (int k = s; k < z; k++) times += anywhere(w, k, k + 1, word_at(w, i)) && !of_it(w, k);
    char *T = guess(w, i, i + 1);
    if (times != 1 || !T || !eq(T, "int") || same_word(w, s - 1, "else")) continue;
    bool always = true; /* it is worked out in any case */
    for (int k = s; k < i; k++) always &= !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !pair(w, k, "=>");
    if (!always) continue;
    int e = same_word(w, s, "if") ? statement_end(w, s, w->n) : z + 1;
    bool bare = bare_place(w, s);
    char *was = free_name(w, "was_"), *x = word_at(w, i);
    nhabits = 0;
    cut_words(w, s, s, fmt("%sint %s=%s;%s%s;", bare ? "{" : "", was, x, x, up ? "++" : "--"));
    cut_words(w, i, i + 3, was);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static bool quiet_part(Words *w, Thrower *f, int n, int a, int b, int deep) { /* nothing is written and nothing changes that somebody else sees: then it makes no difference when it runs */
  if (deep > 8) return false;
  for (int k = a; k < b; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { for (int g = 0; g < n; g++) if (strstr(word_at(w, k), fmt("%s(", word_at(w, f[g].name)))) return false; continue; }
    if (!sign(w, k, 'a')) continue;
    if (in_words(w, k, (const char *const[]){"Console", "File", "Directory", "DateTime", "Stopwatch", "Random", "lock", "Interlocked", "out", "ref", 0})) return false;
    if (sign(w, k + 1, '(') && !same_word(w, k - 1, "new")) for (int g = 0; g < n; g++) if (same_word(w, k, word_at(w, f[g].name)) && !(a > f[g].open && a < f[g].end) && !quiet_part(w, f, n, f[g].open, f[g].end, deep + 1)) return false;
    if (!changes_after(w, k) || same_word(w, k - 1, "var") || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "await", "else", "in", 0})) || shuts_type(w, k - 1)) continue; /* declared there */
    int s = k;
    while (sign(w, s - 1, '.') && sign(w, s - 2, 'a')) s -= 2;
    bool own = false;
    for (int q = a; q < k && !own; q++) own = same_word(w, q, word_at(w, s)) && !of_it(w, q) && (same_word(w, q - 1, "var") || shuts_type(w, q - 1) || (sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"return", "await", "else", "in", "new", 0}))) && (strchr("=;", w->w[q + 1].k) || same_word(w, q + 1, "in"));
    if (!own) return false;
  }
  return true;
}
static char *tasks_at_once(Words *w) { /* var r=await Task.WhenAll(Work(1),Work(2)); where Work changes nothing that others see: var r=new[]{await Work(1),await Work(2)}; */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  bool all = false;
  for (int i = 0; i + 1 < w->n; i++) {
    if (in_words(w, i, (const char *const[]){"Thread", "Parallel", "IAsyncEnumerable", "SemaphoreSlim", "Channel", "CancellationToken", "CancellationTokenSource", "HttpClient", "WhenAny", "ContinueWith", "TaskCompletionSource", "WaitAny", "Progress", 0})) return 0;
    if (same_word(w, i, "Task") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"WhenAll", "Run", "WaitAll", 0})) all = true;
    if (same_word(w, i, "Task") && sign(w, i + 1, '<') && (sign(w, i - 1, '<') || (sign(w, whole_type(w, i, w->n), 'a') && !sign(w, whole_type(w, i, w->n) + 1, '(')))) all = true;
  }
  if (!all) return 0;
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "async") && !(sign(w, i + 1, 'a') && !pair(w, i + 2, "=>")) ) { cut_words(w, i, i + 1, ""); continue; } /* async x=>  async()=> */
    if (same_word(w, i, "Task") && sign(w, i + 1, '.')) {
      int c = sign(w, i + 3, '(') ? closing(w, i + 3, w->n) : w->n;
      if (same_word(w, i + 2, "Run")) { /* Task.Run(()=>F(3)) */
        int a = i + 4 + same_word(w, i + 4, "async");
        if (c >= w->n || next_comma(w, i + 4, c) < c || !sign(w, a, '(') || !sign(w, a + 1, ')') || !pair(w, a + 2, "=>") || sign(w, a + 4, '{') || !quiet_part(w, f, n, a + 4, c, 0)) return 0;
        cut_words(w, i, a + 4, "(");
        i = a + 3;
        continue;
      }
      if (same_word(w, i + 2, "WhenAll") || same_word(w, i + 2, "WaitAll")) {
        if (c >= w->n) return 0;
        bool line = sign(w, c + 1, ';') && its_statement(w, i) >= i - 1;
        int m = next_comma(w, i + 4, c);
        if (line) {
          if (m >= c && plain_path(w, i + 4, c)) { int s = its_statement(w, i); cut_words(w, s, c + 2, bare_place(w, s) ? ";" : ""); i = c + 1; continue; }
          return 0;
        }
        if (m < c) { cut_words(w, i, i + 4, "new[]{"); cut_words(w, c, c + 1, "}"); }
        else { cut_words(w, i, i + 4, "("); cut_words(w, c, c + 1, ").ToArray()"); }
        i += 3;
        continue;
      }
      continue;
    }
    if (same_word(w, i, "Task") || same_word(w, i, "ValueTask")) {
      int e = whole_type(w, i, w->n);
      if (sign(w, e, 'a') && sign(w, e + 1, '(')) { i = e; continue; } /* what a function gives: the next step */
      if (e == i + 1) return 0;
      cut_words(w, i, i + 2, "");
      cut_words(w, e - 1, e, " ");
      continue;
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "Result") && !sign(w, i + 2, '(')) { int s = value_start(w, i); char *T = s < 0 ? 0 : guess(w, s, i); bool own = false; for (int q = 1; q < w->n && !T; q++) own |= same_word(w, q, "Result") && !of_it(w, q); if (T ? has_front(T, "Task<") : !own) cut_words(w, i, i + 2, ""); else if (!T) return 0; continue; }
    if (sign(w, i, '.') && same_word(w, i + 1, "GetAwaiter") && same_word(w, i + 5, "GetResult")) { cut_words(w, i, i + 8, ""); i += 7; continue; }
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && (strstr(word_at(w, i), ".Result") || strstr(word_at(w, i), "await "))) return 0;
    if (!sign(w, i, 'a')) continue;
    for (int g = 0; g < n; g++) {
      if (!in_words(w, f[g].type, (const char *const[]){"Task", "ValueTask", 0}) || !same_word(w, i, word_at(w, f[g].name)) || i == f[g].name) continue;
      int s = of_it(w, i) ? value_start(w, i - 1) : i;
      if (s < 1) return 0;
      if (sign(w, i + 1, ')') || sign(w, i + 1, ',')) { /* ns.Select(Work) */
        if (!quiet_part(w, f, n, f[g].open, f[g].end, 0) || !sign(w, s - 1, '(') || !same_word(w, s - 2, "Select")) return 0;
        char *x = free_name(w, "each_");
        cut_words(w, s, i + 1, fmt("%s=>await %s(%s)", x, part(w, s, i + 1), x));
        break;
      }
      if (!sign(w, i + 1, '(') || same_word(w, s - 1, "await") || same_word(w, s - 1, "return")) break;
      if (!quiet_part(w, f, n, f[g].open, f[g].end, 0)) return 0;
      cut_words(w, s, s, "await ");
      break;
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool declared_here(Words *w, int k) { /* the x of int x=5;  var x  foreach(var x in..)  F(int x) */
  static const char *const no[] = {"return", "new", "await", "throw", "else", "in", "is", "and", "or", "not", "case", "when", "yield", "do", "out", "ref", "goto", 0};
  return sign(w, k, 'a') && !of_it(w, k) && ((sign(w, k - 1, 'a') && !in_words(w, k - 1, no)) || shuts_type(w, k - 1) || (sign(w, k - 1, '?') && strchr("a>]", w->w[k - 2].k) && strchr("=;,)", w->w[k + 1].k) && !pair(w, k + 1, "==") && its_statement(w, k) != k)) && !pair(w, k + 1, "=>");
}
static bool counted_in_text(Words *w, const char *x) { /* $"{x++}" */
  for (int k = 0; k < w->n; k++) if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = word_at(w, k); if (strstr(t, fmt("%s++", x)) || strstr(t, fmt("%s--", x)) || strstr(t, fmt("++%s", x)) || strstr(t, fmt("--%s", x))) return true; }
  return false;
}
static char *big_names(Words *w) { /* static readonly int[] primes={2,3};  static int[] dx={1,0}; that nobody changes: Primes, Dx, as constants are called */
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", "const", 0}, *const taken[] = {"Map", "Set", "List", "Dictionary", "Result", "Random", "Time", "File", "Text", "Math", "Console", "Array", "Program", "Main", "Task", "Regex", "Match", "Queue", "Stack", "Char", "String", "Enum", "Date", "Json", "Range", "Index", "Ok", "Err", "Some", "None", 0};
  static Thrower f[400];
  int n = -1;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "static") && !same_word(w, i, "const")) continue;
    if (in_words(w, i - 1, marks) || same_word(w, i + 1, "class")) continue;
    int a = header_start(w, i), t = a;
    bool still = false;
    while (in_words(w, t, marks)) { still |= same_word(w, t, "readonly") || same_word(w, t, "const"); t++; }
    int e = whole_type(w, t, w->n);
    e += sign(w, e, '?');
    char *C = class_around(w, i);
    if (e <= t || t <= i || !sign(w, e, 'a') || !sign(w, e + 1, '=') || pair(w, e + 1, "=>") || !C || !*C || same_word(w, t, "Random")) continue;
    char *x = word_at(w, e), *y = x;
    int s = find_sign(w, e, w->n, ';'), cn = class_named(w, no_ask(close_up(part(w, t, e))));
    if (!(islower((unsigned char)*x) || *x == '_') || s >= w->n || find_sign(w, e, s, ',') < s) continue;
    if (cn > 0 && same_word(w, cn - 1, "class")) continue;
    bool changed = counted_in_text(w, x);
    for (int k = 0; k < w->n && !changed; k++) {
      if (k == e || !same_word(w, k, x)) continue;
      if (of_it(w, k) ? !same_word(w, k - 2, C) : !(class_around(w, k) && eq(class_around(w, k), C))) continue;
      changed = !declared_here(w, k) && changes_after(w, k);
    }
    if (changed) continue;
    while (*y == '_') y++;
    if (!*y || !isalpha((unsigned char)*y)) continue;
    char *X = fmt("%c%s", toupper((unsigned char)*y), y + 1);
    Words one = words_of(fmt("%s", X));
    if (!y[1]) X = fmt("%sKept", X);
    else if (in_words(&one, 0, taken) || anywhere(w, 0, w->n, X)) X = free_name(w, fmt("%sKept", X));
    if (n < 0) n = functions_of(w, f, 400);
    nhabits = 0;
    if (!still) cut_words(w, t, t, "readonly ");
    for (int k = 0; k < w->n; k++) {
      bool text = sign(w, k, '"') && w->s[w->w[k].from] == '$';
      if (!text && !same_word(w, k, x)) continue;
      bool in = class_around(w, k) && eq(class_around(w, k), C);
      if (text && !anywhere(w, k, k + 1, x)) continue;
      if (!text && of_it(w, k)) { if (same_word(w, k - 2, C) && !of_it(w, k - 2)) cut_words(w, k, k + 1, X); continue; }
      bool hidden = false;
      int g = -1;
      for (int m = 0; m < n; m++) if (k > f[m].name && k < f[m].end) g = m;
      for (int q = g < 0 ? 0 : f[g].o; g >= 0 && q < f[g].end && !hidden; q++) hidden = same_word(w, q, x) && (declared_here(w, q) || pair(w, q + 1, "=>") || ((sign(w, q - 1, ',') || sign(w, q - 1, '(')) && word_in(w, its_statement(w, q) < 0 ? q : its_statement(w, q), q, "var")));
      if (text) { char *t_ = path_said(word_at(w, k), C, x, fmt("%s.%s", C, X)); if (in && !hidden) t_ = named_anew(t_, x, X); if (!eq(t_, word_at(w, k))) cut_words(w, k, k + 1, t_); continue; }
      if (!in || hidden) continue;
      if (k != e && declared_here(w, k)) return 0;
      if (sign(w, k + 1, ':') && (sign(w, k - 1, '(') || sign(w, k - 1, ','))) continue; /* F(size:3) */
      cut_words(w, k, k + 1, X);
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *called_anew(Words *w, const char *name, const char *other) { /* a function of the program gets another name, and all who call it: h.Undo() too, but not xs.Add(1) of a list */
  nhabits = 0;
  for (int k = 0; k < w->n; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, name)) {
      char *now = named_anew(word_at(w, k), name, other), *from = fmt(".%s(", name), *at;
      while ((at = strstr(now, from))) now = fmt("%s.%s(%s", slice(now, 0, (int)(at - now)), other, at + strlen(from));
      if (!eq(now, word_at(w, k))) cut_words(w, k, k + 1, now);
      continue;
    }
    if (!same_word(w, k, name)) continue;
    if (of_it(w, k) && !same_word(w, k - 2, "this") && !same_word(w, k - 2, "base")) {
      int s = value_start(w, k - 1);
      char *T = s < 0 ? 0 : guess(w, s, k - 1);
      if (sign(w, k - 2, 'a') && class_named(w, word_at(w, k - 2)) >= 0) T = word_at(w, k - 2);
      if (T && strchr(T, '<')) { char *front = no_ask(T); T = slice(front, 0, (int)(strchr(front, '<') - front)); } /* Repo<Book> */
      if (T && class_named(w, no_ask(T)) < 0) continue;
      if (!T && in_words(w, k, (const char *const[]){"Add", "Remove", "Contains", "Clear", "Insert", "Push", "Pop", "Peek", "Enqueue", "Dequeue", "Count", "First", "Last", "Find", "Sort", "Reverse", "Join", "Split", "Trim", "Replace", "Write", "WriteLine", "Min", "Max", "Sum", "Next", "Append", "Take", "Skip", "Where", "Select", "Any", "All", "OrderBy", "GroupBy", "Single", "Distinct", "Concat", 0})) continue;
    }
    cut_words(w, k, k + 1, (char *)other);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *member_letters(Words *w) { /* char.IsDigit(Cur), where Cur is a property: char.IsDigit(this.Cur) */
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "char") || !sign(w, i + 1, '.') || !sign(w, i + 3, '(') || !sign(w, i + 4, 'a') || !sign(w, i + 5, ')') || !isupper((unsigned char)*word_at(w, i + 4))) continue;
    char *C = class_around(w, i), *T = C && *C ? member_type(w, C, word_at(w, i + 4), false) : 0;
    if (!T) continue;
    int d = -1;
    for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, word_at(w, i + 4)) && (sign(w, k - 1, 'a') || shuts_type(w, k - 1)) && !of_it(w, k) && class_around(w, k) && eq(class_around(w, k), C)) d = k;
    if (d < 0 || word_in(w, header_start(w, d), d, "static") || word_in(w, header_start(w, d), d, "const")) continue;
    cut_words(w, i + 4, i + 4, "this.");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *asked_call(Words *w) { /* " "+F(2)?.T: var found_=F(2); in front of it, and found_?.T */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '?') || !sign(w, i + 1, '.') || !sign(w, i - 1, ')')) continue;
    int a = value_start(w, i), s = its_statement(w, i);
    if (a < 1 || s < 0 || a <= s || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", 0}) || !before_plain(w, s, a)) continue;
    char *T = guess(w, a, i);
    int e = statement_end(w, s, w->n);
    if (!T || class_named(w, no_ask(T)) < 0 || (sign(w, s, 'a') && sign(w, s + 1, '=') && a == s + 2) || (same_word(w, s, "var") && a == s + 3)) continue;
    bool bare = bare_place(w, s);
    char *x = free_name(w, "found_"), *V = part(w, a, i);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, V));
    cut_words(w, a, i, x);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  for (int i = 1; i < w->n; i++) { /* $"{F(2)?.T}": the same */
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), ")?.")) continue;
    char *t = word_at(w, i), *at = strstr(t, ")?.");
    int s = its_statement(w, i), c = (int)(at - t), o = c, d = 0, deep = 0;
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", 0}) || !before_plain(w, s, i)) continue;
    for (; o > 0; o--) { if (t[o] == ')') d++; if (t[o] == '(' && --d == 0) break; }
    while (o > 0 && (name_sign(t[o - 1]) || t[o - 1] == '.')) o--;
    for (int k = 0; k < o; k++) deep += t[k] == '{' ? 1 : t[k] == '}' ? -1 : 0;
    if (deep != 1 || t[o] == '.' || !(t[o - 1] == '{' || t[o - 1] == '(' || t[o - 1] == ' ')) continue;
    int e = statement_end(w, s, w->n);
    bool bare = bare_place(w, s);
    char *x = free_name(w, "found_"), *V = slice(t, o, c + 1);
    if (strstr(V, "=>")) continue;
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, V));
    cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, o), x, t + c + 1));
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *wide_holes(Words *w) { /* $"{g.Average(r=>r.T),6:F2}": var shown_=g.Average(r=>r.T); in front of it */
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), "=>")) continue;
    char *t = word_at(w, i);
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", 0}) || !before_plain(w, s, i)) continue;
    for (int o = 0; t[o]; o++) {
      if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
      if (t[o] != '{') continue;
      int z = o + 1, comma = -1;
      for (int d = 0; t[z] && !(d == 0 && t[z] == '}'); z++) { d += strchr("([{", t[z]) ? 1 : strchr(")]}", t[z]) ? -1 : 0; if (d == 0 && t[z] == ',' && comma < 0) comma = z; }
      if (!t[z]) break;
      if (comma < 0 || !strstr(slice(t, o, comma), "=>")) { o = z; continue; }
      int e = statement_end(w, s, w->n);
      bool bare = bare_place(w, s);
      char *x = free_name(w, "shown_");
      nhabits = 0;
      cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, slice(t, o + 1, comma)));
      cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, o + 1), x, t + comma));
      if (bare) cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *keys_asked(Words *w) { /* while(prev.TryGetValue(path[0],out var p))F(p);: while(prev.ContainsKey(path[0])){var p=prev[path[0]];F(p);} */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = value_start(w, i - 1), s = its_statement(w, i);
    if (s < 0 || !same_word(w, s, "while") || a != s + 2 || !sign(w, c + 1, ')') || !same_word(w, m + 1, "out") || !same_word(w, m + 2, "var") || !sign(w, m + 3, 'a') || !plain_path(w, a, i - 1)) continue;
    bool calls = false;
    for (int k = i + 2; k < m; k++) calls |= sign(w, k, '(') || pair(w, k, "++") || pair(w, k, "--");
    if (calls) continue;
    int b = c + 2, e = statement_end(w, b, w->n);
    bool block = sign(w, b, '{');
    char *line = fmt("%svar %s=%s[%s];", block ? "" : "{", word_at(w, m + 3), part(w, a, i - 1), part(w, i + 2, m));
    nhabits = 0;
    cut_words(w, i, i + 1, "ContainsKey");
    cut_words(w, m, c, "");
    cut_words(w, b + block, b + block, line);
    if (!block) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static const char text_maker[] = "\nclass TextMaker{List<string> parts=new List<string>();int length=0;public TextMaker(string s){if(s!=\"\"){parts.Add(s);length=s.Length;}}"
  "public string Whole(){if(parts.Count==1)return parts[0];string all=string.Concat(parts);parts.Clear();parts.Add(all);return all;}void Now(string s){parts.Clear();parts.Add(s);length=s.Length;}"
  "public void Append(string s){if(s==null||s==\"\")return;parts.Add(s);length+=s.Length;}public void PutIn(int at,string s){string all=Whole();Now(all.Substring(0,at)+s+all.Substring(at));}public void CutOut(int at,int n){string all=Whole();Now(all.Substring(0,at)+all.Substring(at+n));}"
  "public void Swap(string a,string b){string all=Whole();Now(all.Replace(a,b));}public void Clear(){parts.Clear();length=0;}public int Length=>length;public char At(int i){string all=Whole();return all[i];}"
  "public void Put(int i,char c){string all=Whole();Now(all.Substring(0,i)+c+all.Substring(i+1));}public override string ToString(){return Whole();}}\n";
static char *builder_class(Words *w) { /* class Doc{public StringBuilder Text;} and d.Text.Insert(0,"a");: several have it, and more is done with it than adding: a class of the program, TextMaker */
  static const char *const plain[] = {"Append", "AppendLine", "ToString", "Clear", "Length", 0}, *const does[] = {"Append", "AppendLine", "AppendFormat", "Insert", "Remove", "Replace", "Clear", 0};
  if (anywhere(w, 0, w->n, "TextMaker") || class_named(w, "StringBuilder") >= 0) return 0;
  bool shared = false, odd = false;
  for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, "StringBuilder") && !same_word(w, i - 1, "new")) {
    int s = its_statement(w, i);
    shared |= s < 0 || !(s == i);
  }
  if (!shared) return 0;
#define BUILDER(a, b) ({ char *T_ = (a) < 0 ? 0 : guess(w, a, b); T_ && eq(no_ask(T_), "StringBuilder"); })
  for (int i = 1; i + 1 < w->n && !odd; i++) {
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && !in_words(w, i + 1, plain) && (in_words(w, i + 1, does) || same_word(w, i + 1, "Length")) && BUILDER(value_start(w, i), i)) odd = true;
    if (sign(w, i, '[') && strchr("a)", w->w[i - 1].k) && !same_word(w, i - 1, "return") && !same_word(w, i - 1, "new") && BUILDER(value_start(w, i), i)) odd = true;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{d.Text}" */
      char *t = word_at(w, i);
      for (int k = 0; t[k] && !odd; k++) if (t[k] == '{' && t[k + 1] != '{') {
        int z = k + 1;
        while (name_sign(t[z]) || t[z] == '.') z++;
        if (t[z] != '}' || z == k + 1) continue;
        char *last = slice(t, k + 1, z), *dot = strrchr(last, '.');
        if (dot) last = dot + 1;
        for (int q = 1; q < w->n; q++) odd |= same_word(w, q, last) && same_word(w, q - 1, "StringBuilder");
      }
    }
    if ((same_word(w, i, "WriteLine") || same_word(w, i, "Write")) && sign(w, i + 1, '(')) { int c = closing(w, i + 1, w->n); if (c > i + 2 && next_comma(w, i + 2, c) >= c && plain_path(w, i + 2, c) && BUILDER(i + 2, c)) odd = true; }
  }
  if (!odd) return 0;
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "StringBuilder")) {
      cut_words(w, i, i + 1, "TextMaker");
      if (same_word(w, i - 1, "new") && sign(w, i + 1, '(')) {
        int c = closing(w, i + 1, w->n);
        if (next_comma(w, i + 2, c) < c) return 0;
        if (c == i + 2) cut_words(w, c, c, "\"\"");
        else { char *T = guess(w, i + 2, c); if (!T) return 0; if (!eq(no_ask(T), "string")) { cut_words(w, i + 2, c, "\"\""); i = c; } }
      } else if (same_word(w, i - 1, "new") && sign(w, i + 1, '[')) return 0;
      else if (sign(w, i + 1, 'a') && sign(w, i + 2, '=') && same_word(w, i + 3, "new") && sign(w, i + 4, '(') && sign(w, i + 5, ')')) { cut_words(w, i + 4, i + 6, " TextMaker(\"\")"); i += 5; }
      else if (sign(w, i + 1, 'a') && sign(w, i + 2, '{')) { int z = closing(w, i + 2, w->n); if (sign(w, z + 1, '=') && same_word(w, z + 2, "new") && sign(w, z + 3, '(') && sign(w, z + 4, ')')) { cut_words(w, z + 3, z + 5, " TextMaker(\"\")"); i = z + 4; } }
      continue;
    }
    if (sign(w, i, '.') && in_words(w, i + 1, does) && sign(w, i + 2, '(')) {
      int a = value_start(w, i), s = its_statement(w, i), c = closing(w, i + 2, w->n);
      char *T = a < 0 ? 0 : guess(w, a, i);
      if (!T) { if (has_front(word_at(w, i + 1), "Append")) return 0; continue; }
      if (!eq(no_ask(T), "StringBuilder")) continue;
      bool arrow = pair(w, a - 2, "=>");
      if ((s != a && !arrow) || !plain_path(w, a, i)) return 0;
      char *X = part(w, a, i);
      Buf b = {0};
      put(&b, "");
      int k = i;
      for (; sign(w, k, '.') && sign(w, k + 2, '('); k = c + 1) { /* one after the other */
        c = closing(w, k + 2, w->n);
        int o = k + 3, m = next_comma(w, o, c);
        char *T1 = o < c ? guess(w, o, m) : 0, *one = o < c ? T1 && eq(T1, "string") ? part(w, o, m) : fmt("\"\"+(%s)", part(w, o, m)) : "\"\"";
        if (same_word(w, k + 1, "Append")) {
          if (m < c && !(T1 && eq(T1, "char"))) return 0;
          if (o == c) return 0;
          put(&b, m < c ? fmt("%s.Append(new string(%s));", X, part(w, o, c)) : fmt("%s.Append(%s);", X, one));
        } else if (same_word(w, k + 1, "AppendLine")) put(&b, fmt("%s%s.Append(\"\\n\");", o < c ? fmt("%s.Append(%s);", X, one) : "", X));
        else if (same_word(w, k + 1, "AppendFormat")) put(&b, fmt("%s.Append(string.Format(%s));", X, part(w, o, c)));
        else if (same_word(w, k + 1, "Clear")) put(&b, fmt("%s.Clear();", X));
        else if (same_word(w, k + 1, "Insert")) { if (m >= c || next_comma(w, m + 1, c) < c) return 0; char *T2 = guess(w, m + 1, c); put(&b, fmt("%s.PutIn(%s,%s);", X, part(w, o, m), T2 && eq(T2, "string") ? part(w, m + 1, c) : fmt("\"\"+(%s)", part(w, m + 1, c)))); }
        else if (same_word(w, k + 1, "Remove")) { if (m >= c) return 0; put(&b, fmt("%s.CutOut(%s);", X, part(w, o, c))); }
        else if (same_word(w, k + 1, "Replace")) { if (m >= c || next_comma(w, m + 1, c) < c) return 0; bool ch = T1 && eq(T1, "char"); put(&b, fmt(ch ? "%s.Swap(\"\"+(%s),\"\"+(%s));" : "%s.Swap(%s,%s);", X, part(w, o, m), part(w, m + 1, c))); }
        else return 0;
      }
      if (!sign(w, k, ';')) return 0;
      if (arrow) { /* void Do()=>d.Text.Insert(0,s); */
        if (!sign(w, a - 3, ')')) return 0;
        cut_words(w, a - 2, k + 1, fmt("{%s}", b.p));
      } else cut_words(w, a, k + 1, bare_place(w, s) ? fmt("{%s}", b.p) : b.p);
      i = k;
      continue;
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "Length") && sign(w, i + 2, '=') && !pair(w, i + 2, "==") && BUILDER(value_start(w, i), i)) { if (!sign(w, i + 3, '0') || !eq(word_at(w, i + 3), "0")) return 0; cut_words(w, i + 1, i + 4, "Clear()"); i += 3; continue; }
    if (sign(w, i, '.') && same_word(w, i + 1, "ToString") && sign(w, i + 2, '(') && !sign(w, i + 3, ')') && BUILDER(value_start(w, i), i)) { cut_words(w, i + 2, i + 3, "().Substring("); continue; }
    if (sign(w, i, '[') && strchr("a)", w->w[i - 1].k) && !same_word(w, i - 1, "return") && !same_word(w, i - 1, "new") && BUILDER(value_start(w, i), i)) {
      int c = closing(w, i, w->n);
      if (sign(w, i + 1, '^') || (sign(w, c + 1, '=') && !pair(w, c + 1, "==") && find_sign(w, c, w->n, ';') >= w->n)) return 0;
      if (sign(w, c + 1, '=') && !pair(w, c + 1, "==")) { int e = find_sign(w, c, w->n, ';'); cut_words(w, i, i + 1, ".Put("); cut_words(w, c, c + 2, ","); cut_words(w, e, e, ")"); }
      else { cut_words(w, i, i + 1, ".At("); cut_words(w, c, c + 1, ")"); }
    }
  }
#undef BUILDER
  return fmt("%s%s", with_habits(w->s), text_maker);
}
static char *said_private(Words *w) { /* class L{L(int n)=>c=n;}: private L(int n){c=n;} */
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || of_it(w, i) || same_word(w, i - 1, "new") || same_word(w, i - 1, "operator") || !class_around(w, i) || !same_word(w, i, class_around(w, i))) continue;
    int c = closing(w, i + 1, w->n), cn = class_named(w, word_at(w, i)), b = c + 1;
    if (c + 2 >= w->n || cn < 0 || opens_at(w, i - 1) != find_sign(w, cn, w->n, '{')) continue;
    if (sign(w, b, ':') && sign(w, b + 2, '(')) b = closing(w, b + 2, w->n) + 1;
    if (!sign(w, b, '{') && !pair(w, b, "=>")) continue;
    if (strchr("{};", w->w[i - 1].k)) cut_words(w, i, i, "private ");
    if (pair(w, b, "=>") && !sign(w, b + 2, '(')) { int e = find_sign(w, b, w->n, ';'); cut_words(w, b, b + 2, "{"); cut_words(w, e + 1, e + 1, "}"); } /* =>(A,B)=(a,b); has its own step */
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool in_text(const char *t, const char *x) { /* the name x stands in it */
  int n = (int)strlen(x);
  for (const char *p = strstr(t, x); p; p = strstr(p + 1, x)) if ((p == t || !name_sign(p[-1])) && !name_sign(p[n])) return true;
  return false;
}
static char *counted_in_texts(Words *w) { /* $"AC{seq++}": var was_=seq;seq++;, and $"AC{was_}" */
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !(strstr(word_at(w, i), "++}") || strstr(word_at(w, i), "--}") || strstr(word_at(w, i), "++:") || strstr(word_at(w, i), "{++") || strstr(word_at(w, i), "{--"))) continue;
    char *t = word_at(w, i);
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", "if", 0}) || !before_plain(w, s, i)) continue;
    for (int o = 0; t[o]; o++) {
      if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
      if (t[o] != '{') continue;
      bool first = (t[o + 1] == '+' && t[o + 2] == '+') || (t[o + 1] == '-' && t[o + 2] == '-');
      int z = o + 1 + 2 * first, from = z;
      while (name_sign(t[z]) || t[z] == '.') z++;
      if (z == from || (first ? !strchr("}:,", t[z]) : !((t[z] == '+' && t[z + 1] == '+') || (t[z] == '-' && t[z + 1] == '-')) || !strchr("}:,", t[z + 2]))) continue;
      char *x = slice(t, from, z);
      bool more = in_text(first ? slice(t, 0, o) : fmt("%s %s", slice(t, 0, o), t + z + 2), x);
      for (int k = s, e = statement_end(w, s, w->n); k < e; k++) more |= k != i && anywhere(w, k, k + 1, x);
      if (more) return 0;
      bool bare = bare_place(w, s);
      int e = statement_end(w, s, w->n);
      char *was = free_name(w, "was_");
      nhabits = 0;
      if (first) {
        cut_words(w, s, s, fmt("%s%s%s;", bare ? "{" : "", x, slice(t, o + 1, o + 3)));
        cut_words(w, i, i + 1, fmt("%s%s", slice(t, 0, o + 1), t + from));
        if (bare) cut_words(w, e, e, "}");
        return with_habits(w->s);
      }
      cut_words(w, s, s, fmt("%svar %s=%s;%s%s;", bare ? "{" : "", was, x, x, slice(t, z, z + 2)));
      cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, o + 1), was, t + z + 2));
      if (bare) cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *chained_new(Words *w) { /* subs[k]=l=new();: l=new();subs[k]=l; */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) { /* l=new();, where l came out of a map */
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || !(strchr("{};)", w->w[i - 3].k) || same_word(w, i - 3, "else"))) continue;
    char *T = guess(w, i - 2, i - 1);
    if (T && (strchr(T, '<') || class_named(w, no_ask(T)) >= 0)) cut_words(w, i + 1, i + 1, fmt(" %s", no_ask(T)));
  }
  if (nhabits) return with_habits(w->s);
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !sign(w, i + 2, ')') || !sign(w, i + 3, ';') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || !sign(w, i - 3, '=')) continue;
    int s = its_statement(w, i);
    if (s < 0 || plain_set(w, s, i) != i - 3) continue;
    bool bare = bare_place(w, s);
    char *x = word_at(w, i - 2), *T = guess(w, i - 2, i - 1);
    if (!T) T = guess(w, s, i - 3);
    if (!T) continue;
    nhabits = 0;
    cut_words(w, s, i + 4, fmt("%s%s=new %s();%s=%s;%s", bare ? "{" : "", x, no_ask(T), part(w, s, i - 3), x, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
/* patterns in the arms of a switch: Bin('+',var l,var r)=>F(l,r)   Num{V:var v}=>v: one name for the whole, a condition, and the parts where their names stood */
typedef struct { char *name, *is; } Named2;
static bool pattern_part(Words *w, int a, int e, char *x, Buf *when, Named2 *names, int *n);
static char *record_field(Words *w, int r, int nth) { int c = closing(w, r + 1, w->n), a = r + 2; for (int k = 0; a < c; k++) { int e = comma_between(w, a, c), z = e; for (int q = a; q < e; q++) if (sign(w, q, '=')) { z = q; break; } if (k == nth) return word_at(w, z - 1); a = e + 1; } return 0; }
static bool pattern_parts(Words *w, int o, int c, int r, char *x, Buf *when, Named2 *names, int *n) { /* (..) or {..} behind the name of a type */
  bool round = sign(w, o, '(');
  for (int a = o + 1, k = 0; a < c; k++) {
    int e = next_comma(w, a, c);
    char *F;
    if (round) { F = r < 0 ? 0 : record_field(w, r, k); if (sign(w, a, 'a') && sign(w, a + 1, ':')) a += 2; }
    else { if (!sign(w, a, 'a') || !sign(w, a + 1, ':')) return false; F = word_at(w, a); a += 2; }
    if (!F || !pattern_part(w, a, e, fmt("%s.%s", x, F), when, names, n)) return false;
    a = e + 1;
  }
  return true;
}
static bool pattern_part(Words *w, int a, int e, char *x, Buf *when, Named2 *names, int *n) {
  if (e == a + 1 && same_word(w, a, "_")) return true;
  if (e == a + 2 && same_word(w, a, "var") && sign(w, a + 1, 'a')) { if (*n > 30) return false; if (!same_word(w, a + 1, "_")) names[(*n)++] = (Named2){word_at(w, a + 1), x}; return true; }
  char *and_ = when->n ? "&&" : "";
  if (same_word(w, a, "null") && e == a + 1) { put(when, fmt("%s%s==null", and_, x)); return true; }
  if (same_word(w, a, "not") && same_word(w, a + 1, "null") && e == a + 2) { put(when, fmt("%s%s!=null", and_, x)); return true; }
  if (strchr("<>", w->w[a].k)) { put(when, fmt("%s%s%s", and_, x, part(w, a, e))); return true; }
  if ((e == a + 1 && strchr("0'\"", w->w[a].k)) || (e == a + 2 && sign(w, a, '-') && sign(w, a + 1, '0')) || (e == a + 1 && in_words(w, a, (const char *const[]){"true", "false", 0})) || (e == a + 3 && sign(w, a + 1, '.') && class_named(w, word_at(w, a)) >= 0)) { put(when, fmt("%s%s==%s", and_, x, part(w, a, e))); return true; }
  return false;
}
static char *parts_in_arms(Words *w) {
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || of_it(w, i)) continue;
    int c = closing(w, i + 1, w->n);
    for (int a = i + 2; a < c;) {
      int e = next_comma(w, a, c), arrow = a;
      while (arrow < e && !pair(w, arrow, "=>")) { if (strchr("([{", w->w[arrow].k)) arrow = closing(w, arrow, e); arrow++; }
      int o = a + 1, z = o < e ? closing(w, o, w->n) : e, cn = sign(w, a, 'a') ? class_named(w, word_at(w, a)) : -1;
      if (arrow < e && cn > 0 && (sign(w, o, '(') || sign(w, o, '{')) && z < arrow) {
        Buf when = {0};
        Named2 names[32];
        int n = 0, wh = z + 1;
        char *own = sign(w, wh, 'a') && !same_word(w, wh, "when") ? word_at(w, wh++) : free_name(w, fmt("%s_%d", small_name(word_at(w, a)), a));
        int r = record_at(w, word_at(w, a));
        if (pattern_parts(w, o, z, r, own, &when, names, &n)) {
          char *E = part(w, arrow + 2, e), *cond = same_word(w, wh, "when") ? part(w, wh + 1, arrow) : 0;
          for (int k = 0; k < n; k++) { E = named_anew(E, names[k].name, names[k].is); if (cond) cond = named_anew(cond, names[k].name, names[k].is); }
          nhabits = 0;
          cut_words(w, a, e, fmt("%s %s%s%s%s%s=>%s", word_at(w, a), own, when.n || cond ? " when " : "", when.n ? when.p : "", when.n && cond ? "&&" : "", cond ? fmt("(%s)", cond) : "", E));
          return with_habits(w->s);
        }
      }
      a = e + 1;
    }
  }
  return 0;
}
static char *dec_defaults(Words *w) { /* void Put(decimal n=1){...} and Put();: Put(1m); */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) {
    char *F = word_at(w, f[g].name), *C = class_around(w, f[g].name);
    bool maker = C && eq(F, C);
    int same = 0, count = 0, first = -1, at[20], names_ = 0;
    char *kept[20];
    for (int a = f[g].o + 1; a < f[g].c && count < 20; count++) {
      int e = comma_between(w, a, f[g].c), q = a;
      while (q < e && !sign(w, q, '=')) q++;
      at[count] = q < e ? q : 0;
      kept[count] = q < e ? part(w, q + 1, e) : 0;
      if (q < e && same_word(w, a, "decimal") && first < 0) first = count;
      if (q < e && first >= 0 && !same_word(w, a, "decimal")) names_ = 1;
      a = e + 1;
    }
    if (first < 0 || names_ || count == 20) continue;
    for (int h = 0; h < n; h++) same += same_word(w, f[h].name, F);
    if (same > 1) continue;
    bool well = true;
    nhabits = 0;
    for (int k = 0; k < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) well = false;
      if (!same_word(w, k, F) || k == f[g].name || !(sign(w, k + 1, '(') || (maker && same_word(w, k - 1, "new") && sign(w, k + 1, '{'))) || (maker && !same_word(w, k - 1, "new"))) continue;
      if (sign(w, k + 1, '{')) { if (first) well = false; else { Buf b = {0}; for (int q = 0; q < count; q++) put(&b, fmt("%s%sm", q ? "," : "", kept[q])); cut_words(w, k + 1, k + 1, fmt("(%s)", b.p)); } continue; }
      int c = closing(w, k + 1, w->n), given = 0;
      for (int a = k + 2; a < c; given++) { int e = next_comma(w, a, c); if (sign(w, a, 'a') && sign(w, a + 1, ':')) well = false; a = e + 1; }
      if (given >= count) continue;
      if (given < first) { well = false; break; }
      Buf b = {0};
      put(&b, "");
      for (int q = given; q < count; q++) put(&b, fmt("%s%s%s", q ? "," : "", kept[q], isdigit((unsigned char)kept[q][strlen(kept[q]) - 1]) ? "m" : ""));
      cut_words(w, c, c, b.p);
    }
    if (maker) for (int k = 1; k + 2 < w->n; k++) if ((same_word(w, k, "base") || same_word(w, k, "this")) && sign(w, k - 1, ':') && sign(w, k + 1, '(')) well = false;
    if (!well) continue;
    for (int q = first; q < count; q++) { int e = at[q]; for (; e < f[g].c && !sign(w, e, ','); e++) {} cut_words(w, at[q], e, ""); }
    return with_habits(w->s);
  }
  return 0;
}
static char *own_where(Words *w) { /* class Repo{public IEnumerable<T> Where(Func<T,bool> p)...}: a function of the program that is called like one of LINQ */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Where", "Select", "Any", "All", "OrderBy", "GroupBy", "First", "Count", 0}) || of_it(w, i) || !sign(w, i + 1, '(') || !(same_word(w, i + 2, "Func") || same_word(w, i + 2, "Predicate")) || !declared_here(w, i)) continue;
    return called_anew(w, word_at(w, i), free_name(w, fmt("%sOf", word_at(w, i))));
  }
  return 0;
}
static char *one_letter(Words *w) { /* class Life{int H=>c.GetLength(0);...y<H...}: y<this.H, for a name of one big letter is a type or a key somewhere else */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    char *x = sign(w, i, 'a') ? word_at(w, i) : "";
    if (!isupper((unsigned char)*x) || x[1] || !(pair(w, i + 1, "=>") || (sign(w, i + 1, '{') && in_words(w, i + 2, (const char *const[]){"get", "private", "init", 0}))) || !declared_here(w, i)) {
      if (!isupper((unsigned char)*x) || x[1] || !pair(w, i + 1, "=>") || of_it(w, i) || !(sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "case", "in", "new", 0}))) continue;
    }
    char *C = class_around(w, i);
    if (!C || !*C || opens_at(w, i - 1) != find_sign(w, class_named(w, C), w->n, '{') || word_in(w, header_start(w, i), i, "static")) continue;
    int o = opens_at(w, i - 1), c = closing(w, o, w->n);
    for (int k = o + 1; k < c; k++) {
      if (k == i || !anywhere(w, k, k + 1, x)) continue;
      if (sign(w, k, '"')) { if (w->s[w->w[k].from] == '$') { char *now = named_anew(word_at(w, k), x, fmt("this.%s", x)); if (!eq(now, word_at(w, k))) cut_words(w, k, k + 1, now); } continue; }
      if (!same_word(w, k, x) || of_it(w, k) || declared_here(w, k) || sign(w, k + 1, ':') || sign(w, k + 1, '(') || (sign(w, k - 1, '<') && strchr(",>", w->w[k + 1].k)) || (sign(w, k + 1, '>') && !strchr("=0a(", w->w[k + 2].k)) || (sign(w, k + 1, 'a') && !in_words(w, k + 1, (const char *const[]){"is", "and", "or", "switch", 0})) || (sign(w, k + 1, '=') && (sign(w, k - 1, '{') || sign(w, k - 1, ',')))) continue;
      if (word_in(w, header_start(w, k), k, "static")) continue;
      cut_words(w, k, k, "this.");
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *many_made(Words *w) { /* class Arr{public Arr(params Node[] xs){...}} new Arr(a,b): new Arr(new Node[]{a,b}) */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "params")) continue;
    int o = opens_at(w, i), c = o < 0 ? w->n : closing(w, o, w->n), t = type_end(w, i + 1, c), before = 0, makers = 0;
    char *C = o < 1 ? 0 : class_around(w, o - 1);
    char *N = o < 1 ? 0 : word_at(w, o - 1); /* the name: of the class, or of a function that is called like one of the library: Add(params Book[] bs) */
    bool maker = C && eq(N, C);
    if (!C || (!maker && (!in_words(w, o - 1, (const char *const[]){"Sum", "Max", "Min", "Contains", "Concat", "Add", "Any", "All", "Count", "Union", "Remove", "Join", 0}) || word_in(w, header_start(w, o - 1), o, "static"))) || t <= i + 1 || c >= w->n || !sign(w, t - 1, ']')) continue;
    for (int a = o + 1; a < i; a = comma_between(w, a, c) + 1) before++;
    char *T = part(w, i + 1, t - 2);
    bool clear = true;
    nhabits = 0;
    cut_words(w, i, i + 1, "");
    for (int k = 1; k + 1 < w->n && clear; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt(maker ? "new %s(" : "%s(", N))) clear = false;
      if (maker && sign(w, k, ':') && same_word(w, k + 1, C)) clear = false;
      if (!same_word(w, k, N) || !sign(w, k + 1, '(')) continue;
      if (maker ? !same_word(w, k - 1, "new") : k == o - 1) { makers++; continue; }
      if (!maker && !of_it(w, k)) { char *C2 = class_around(w, k); if (C2 && eq(C2, C) && !(sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "else", "in", "await", 0})) && !strchr(">]?", w->w[k - 1].k)) {} else if (C2 && eq(C2, C)) { makers++; continue; } else continue; }
      if (!maker && of_it(w, k) && !same_word(w, k - 2, "this")) { int v = value_start(w, k - 1); char *G = v < 0 ? 0 : guess(w, v, k - 1); if (!G) { clear = false; break; } if (!eq(no_ask(G), C)) continue; }
      int z = closing(w, k + 1, w->n), at = k + 2, n = 0;
      while (n < before && at < z) { at = next_comma(w, at, z) + 1; n++; }
      if (n < before) { clear = false; break; }
      if (at >= z) { cut_words(w, z, z, fmt("%snew %s[0]", before ? "," : "", T)); continue; }
      if (next_comma(w, at, z) >= z) {
        char *G = guess(w, at, z);
        if (!G) { clear = false; break; }
        if (strstr(G, "[]") && !strstr(T, "[]")) continue;
      }
      cut_words(w, at, at, fmt("new %s[]{", T));
      cut_words(w, z, z, "}");
    }
    if (clear && makers == 1) return with_habits(w->s);
  }
  return 0;
}
static char *null_is_not_less(Words *w) { /* p.Age>=18 of an int?: p.Age!=null&&p.Age>=18. A null is not less and not more than anything */
  static const char *const stop[] = {"return", "in", "when", "and", "or", 0};
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!strchr("<>", w->w[i].k) || w->w[i].k == w->w[i + 1].k || w->w[i].k == w->w[i - 1].k || pair(w, i - 1, "=>") || !strchr("a)]0", w->w[i - 1].k)) continue;
    int b = i + 1 + sign(w, i + 1, '='), a = value_start(w, i), e = b;
    if (a < 1 || !(strchr("(;=,&|?:!{}", w->w[a - 1].k) || pair(w, a - 2, "=>") || in_words(w, a - 1, stop))) continue;
    if (sign(w, b, 'a') || sign(w, b, '0')) { e = b + 1; while (e < w->n) { if (sign(w, e, '.') && sign(w, e + 1, 'a')) e += 2; else if (sign(w, e, '(') || sign(w, e, '[')) e = closing(w, e, w->n) + 1; else break; } }
    if (e == b || same_word(w, b, "new")) { if (same_word(w, b, "new")) { e = b + 1; while (e < w->n && !sign(w, e, '(')) e++; e = closing(w, e, w->n) + 1; } else continue; }
    if (e >= w->n || !strchr(");&|,?:}", w->w[e].k)) continue;
    char *L = plain_path(w, a, i) ? guess(w, a, i) : 0, *R = plain_path(w, b, e) && sign(w, b, 'a') ? guess(w, b, e) : 0;
    bool l = L && L[strlen(L) - 1] == '?' && !eq(L, "string?"), r = R && R[strlen(R) - 1] == '?' && !eq(R, "string?");
    if (!l && !r) continue;
    char *l_ = part(w, a, i), *r_ = part(w, b, e);
    for (int k = a - 1; k > 1 && !strchr("{};", w->w[k].k); k--) { /* it is asked already */
      if (!pair(w, k, "!=") || !same_word(w, k + 2, "null")) continue;
      int q = value_start(w, k);
      if (q < 0) continue;
      if (eq(part(w, q, k), l_)) l = false;
      if (eq(part(w, q, k), r_)) r = false;
    }
    if (!l && !r) continue;
    bool not_ = sign(w, a - 1, '!');
    cut_words(w, a, a, fmt("%s%s%s%s%s", not_ ? "(" : "", l ? l_ : "", l ? "!=null&&" : "", r ? r_ : "", r ? "!=null&&" : ""));
    if (not_) cut_words(w, e, e, ")");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *many_or_null(Words *w) { /* int? a=null,b=4;: int? a=null;int? b=4; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, '?') || !sign(w, i + 1, 'a') || !(sign(w, i + 2, '=') || sign(w, i + 2, ',')) || pair(w, i + 2, "==")) continue;
    int s = i - 1;
    while (s > 0 && !strchr("{};", w->w[s - 1].k) && !sign(w, s - 1, '(')) s--;
    if (s < 1 || sign(w, s - 1, '(') || type_end(w, s, w->n) != i) continue;
    int e = find_sign(w, i, w->n, ';'), m = next_comma(w, i + 1, e);
    if (m >= e || !sign(w, m + 1, 'a') || !(strchr("=,", w->w[m + 2].k) || m + 2 == e)) continue;
    nhabits = 0;
    cut_words(w, m, m + 1, fmt(";%s ", part(w, s, i + 1)));
    return with_habits(w->s);
  }
  return 0;
}
static int around_makers(Words *w, int i) { /* the statement around i: not only the part of a new X{...} it stands in */
  int s = its_statement(w, i);
  for (int deep = 0; s > 0 && deep < 9; deep++) {
    int b = opens_at(w, s - 1);
    if (!sign(w, b, '{')) return s;
    bool made = false;
    for (int k = b - 1; k > 0 && !strchr("{};", w->w[k].k) && !made; k--) if (same_word(w, k, "new")) { int t = whole_type(w, k + 1, w->n); made = t == b || (sign(w, t, '(') && closing(w, t, w->n) + 1 == b); }
    if (!made) return s;
    s = its_statement(w, b);
  }
  return s;
}
static char *sets_in_place(Words *w) { /* F(new HashSet<string>{"a"}): var set_=new HashSet<string>{"a"};F(set_) */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !in_words(w, i + 1, (const char *const[]){"HashSet", "SortedSet", 0}) || !sign(w, i + 2, '<')) continue;
    int t = type_end(w, i + 1, w->n), o = t, a = t + 1;
    if (sign(w, o, '(')) { if (sign(w, o + 1, ')')) o += 2; else a = closing(w, o, w->n); }
    int c = sign(w, o, '{') ? closing(w, o, w->n) : a, s = around_makers(w, i);
    if (c >= w->n || c == t + 1 || s < 0) continue;
    if (sign(w, o, '{') && c == o + 1) { nhabits = 0; cut_words(w, t, c + 1, "()"); return with_habits(w->s); }
    if (sign(w, i - 1, '=') && sign(w, i - 2, 'a') && sign(w, c + 1, ';') && (s == i - 2 || s == i - 3 || (sign(w, i - 3, '>') && !pair(w, i - 4, "=>")))) continue; /* var s=new HashSet<string>{...}; */
    if (in_words(w, s, (const char *const[]){"while", "for", "else", "case", "using", "do", "lock", 0}) || same_word(w, s - 1, "else")) continue;
    bool plain = true;
    for (int k = s; k < i && plain; k++) plain = !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !pair(w, k, "=>");
    if (!plain) continue;
    for (int k = t; k < c && plain; k++) plain = strchr("a0\"',.(){}[]:=", w->w[k].k) && !pair(w, k, "=>"); /* it can be worked out first */
    for (int k = i - 1; k > s && plain; k--) plain = !pair(w, k, "=>") || opens_at(w, i) < k; /* not in a lambda */
    if (!plain) continue;
    char *x = free_name(w, "these_");
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, i, c + 1)));
    cut_words(w, i, c + 1, x);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *each_once(Words *w) { /* foreach(var f in new Action[]{a,b})f();: var all_=new Action[]{a,b};foreach(var f in all_)f(); */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "in") || !same_word(w, i + 1, "new") || !(in_words(w, i + 2, (const char *const[]){"Action", "Func", "Predicate", 0}) || (same_word(w, i + 2, "List") && in_words(w, i + 4, (const char *const[]){"Action", "Func", "Predicate", 0})))) continue;
    int o = opens_at(w, i), s = o - 1;
    if (s < 1 || !same_word(w, s, "foreach")) continue;
    int c = closing(w, o, w->n), e = statement_end(w, s, w->n);
    bool bare = bare_place(w, s);
    char *all = free_name(w, "all_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", all, part(w, i + 1, c)));
    cut_words(w, i + 1, c, all);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_of_a_table(Words *w) { /* Moves.TryGetValue((a,b),out var x), where Moves is a table of the class whose keys are pairs: var moves_=Moves; */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !sign(w, i - 1, '.') || !sign(w, i - 2, 'a') || sign(w, i - 3, '.') || !sign(w, i + 1, '(') || !sign(w, i + 2, '(')) continue;
    char *M = word_at(w, i - 2);
    bool table = false;
    for (int k = 2; k + 1 < w->n && !table; k++) table = same_word(w, k, M) && sign(w, k + 1, '=') && sign(w, k - 1, '>') && word_in(w, header_start(w, k), k, "static");
    int s = its_statement(w, i);
    if (!table || s < 0 || same_word(w, s, "while") || same_word(w, s - 1, "else")) continue;
    bool bare = bare_place(w, s);
    if (bare) continue;
    char *x = free_name(w, fmt("%s_", small_name(M)));
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s;", x, M));
    cut_words(w, i - 2, i - 1, x);
    return with_habits(w->s);
  }
  return 0;
}
typedef struct { char *name, *type; } Shown_;
static int record_shows(Words *w, int k, Shown_ *all, int n, int deep) { /* what C# writes for the record whose name stands at k: what its base has comes first. -1: not clear */
  static Part_ p[200];
  int z = sign(w, k + 1, '(') ? closing(w, k + 1, w->n) : k, o = z + 1;
  if (deep > 6 || sign(w, k + 1, '<')) return -1;
  if (sign(w, o, ':')) {
    int b = class_named(w, word_at(w, o + 1));
    if (b < 1) return -1;
    if (same_word(w, b - 1, "record") || same_word(w, b - 2, "record")) { n = record_shows(w, b, all, n, deep + 1); if (n < 0) return -1; }
    while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1;
  }
#define ALSO(N, T) do { bool there = false; for (int m_ = 0; m_ < n; m_++) there |= eq(all[m_].name, N); if (!there) { if (n == 100) return -1; all[n++] = (Shown_){N, T}; } } while (0)
  if (z > k) for (int a = k + 2; a < z;) {
    int e = comma_between(w, a, z), t = type_end(w, a, e);
    t += sign(w, t, '?');
    if (t <= a || !sign(w, t, 'a')) return -1;
    ALSO(word_at(w, t), part(w, a, t));
    a = e + 1;
  }
  if (sign(w, o, '{')) {
    int m = body_parts(w, o, closing(w, o, w->n), p, 200);
    if (m < 0) return -1;
    Shown_ own[200];
    int many = 0;
    for (int q = 0; q < m; q++) if (p[q].shown) own[many++] = (Shown_){word_at(w, p[q].name), part(w, p[q].type, p[q].name)};
    for (int q = 0; q < many; q++) ALSO(own[q].name, own[q].type);
  }
#undef ALSO
  return n;
}
static char *family_shown(Words *w) { /* record Rect(double W):Shape("rect");: with the ToString that C# makes for it */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record") || of_it(w, i) || same_word(w, i + 1, "struct")) continue;
    int k = i + 1 + same_word(w, i + 1, "class"), o = k + 1;
    if (!sign(w, k, 'a')) continue;
    char *R = word_at(w, k);
    bool family = false;
    if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
    if (sign(w, o, ':')) { int b = class_named(w, word_at(w, o + 1)); family = b > 0 && (same_word(w, b - 1, "record") || same_word(w, b - 2, "record")); while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1; }
    for (int q = 1; q + 1 < w->n && !family; q++) family = sign(w, q, ':') && same_word(w, q + 1, R) && (sign(w, q - 1, ')') || (sign(w, q - 1, 'a') && same_word(w, q - 2, "record")));
    if (!family || o >= w->n || (sign(w, o, '{') && anywhere(w, o, closing(w, o, w->n), "ToString"))) continue;
    if (anywhere(w, 0, w->n, "sealed") && anywhere(w, 0, w->n, "ToString") && strstr(w->s, "sealed override string ToString")) continue;
    Shown_ all[100];
    int n = record_shows(w, k, all, 0, 0);
    if (n < 0) continue;
    Buf b = {0};
    put(&b, "");
    for (int q = 0; q < n; q++) { char *as_ = type_shown(w, all[q].type); put(&b, as_ ? fmt("%s%s = %s", q ? ", " : "", all[q].name, as_) : fmt("%s%s = {%s}", q ? ", " : "", all[q].name, all[q].name)); }
    char *say = n ? fmt("public override string ToString()=>$\"%s {{ %s }}\";", R, b.p) : fmt("public override string ToString()=>\"%s { }\";", R);
    if (same_word(w, i - 1, "abstract")) say = "public override string ToString()=>\"\";"; /* there is none of it, and all of its kinds say their own */
    nhabits = 0;
    if (sign(w, o, ';')) cut_words(w, o, o + 1, fmt("{%s}", say)); else cut_words(w, o + 1, o + 1, say);
    return with_habits(w->s);
  }
  return 0;
}
static bool of_the_program(Words *w, int i) { /* g.Order(), where the class of g has an Order of its own. Csv.Parse(x) of a class Csv */
  bool own = false;
  for (int k = 1; k + 1 < w->n && !own; k++) own = k != i && same_word(w, k, word_at(w, i)) && sign(w, k + 1, '(') && !of_it(w, k) && (strchr(">]?", w->w[k - 1].k) || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "new", "await", 0})));
  if (!own || !of_it(w, i)) return false;
  int a = value_start(w, i - 1);
  if (a == i - 2 && class_named(w, word_at(w, a)) >= 0) return true;
  char *T = a < 0 ? 0 : guess(w, a, i - 1);
  if (!T) return false;
  T = no_ask(T);
  if (strchr(T, '<')) T = slice(T, 0, (int)(strchr(T, '<') - T));
  return class_named(w, T) >= 0;
}
static char *only_a_promise(Words *w) { /* interface ICache{bool TryGet(string k,out int v);} that nothing is called by: only class Cache:ICache says it. It is left out */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "interface") || !sign(w, i + 1, 'a')) continue;
    char *I = word_at(w, i + 1);
    int o = i + 2;
    while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    if (!sign(w, o, '{')) continue;
    int c = closing(w, o, w->n);
    bool plain = c < w->n && anywhere(w, o, c, "out");
    for (int k = o + 1; k < c && plain; k++) plain = !pair(w, k, "=>") && !(sign(w, k, '{') && sign(w, k - 1, ')'));
    nhabits = 0;
    int a = header_start(w, i);
    cut_words(w, a, c + 1, "");
    for (int k = 0; k < w->n && plain; k++) {
      if (k >= a && k <= c) { continue; }
      if (!anywhere(w, k, k + 1, I)) continue;
      if (!same_word(w, k, I) || !strchr(":,", w->w[k - 1].k)) { plain = false; break; }
      int h = k; /* class Cache<K,V>:ICache<K,V> */
      while (h > 0 && !strchr("{};()", w->w[h].k) && !sign(w, h, ':')) h--;
      if (!sign(w, h, ':') || !in_words(w, header_start(w, h) , (const char *const[]){"class", "public", "internal", "sealed", "abstract", "record", "struct", 0})) { plain = false; break; }
      int e = whole_type(w, k, w->n);
      if (sign(w, k - 1, ',')) cut_words(w, k - 1, e, "");
      else cut_words(w, k - !sign(w, e, ','), e + sign(w, e, ','), "");
    }
    if (plain) return with_habits(w->s);
  }
  return 0;
}
static char *counted_in_place(Words *w) { /* if(--d[k]==0)F();: d[k]--;if(d[k]==0)F();   return n[i]++;: var was=n[i];n[i]++;return was; */
  for (int i = 2; i + 3 < w->n; i++) {
    bool first = (pair(w, i, "++") || pair(w, i, "--")) && sign(w, i + 2, 'a') && !strchr("a)]0", w->w[i - 1].k), last = !first && sign(w, i - 1, ']') && (pair(w, i, "++") || pair(w, i, "--")) && !strchr("a(0", w->w[i + 2].k);
    if (same_word(w, i - 1, "return") || same_word(w, i - 1, "case")) first = (pair(w, i, "++") || pair(w, i, "--")) && sign(w, i + 2, 'a');
    if (!first && !last) continue;
    int a = first ? i + 2 : value_start(w, i), e = i;
    if (a < 1) continue;
    if (first) { e = a + 1; while (e < w->n) { if (sign(w, e, '.') && sign(w, e + 1, 'a') && !sign(w, e + 2, '(')) e += 2; else if (sign(w, e, '[')) e = closing(w, e, w->n) + 1; else break; } }
    int at = first ? i : a, to = first ? e : i + 2, s = its_statement(w, i);
    if (s < 0 || s == at || to >= w->n) continue;
    bool simple = e == a + 1, calls = false;
    for (int k = a; k < e; k++) calls |= sign(w, k, '(') || pair(w, k, "++") || pair(w, k, "--");
    if (calls || simple) continue;
    char *x = part(w, a, e), *way = slice(w->s, w->w[i].from, w->w[i + 1].to);
    if (same_word(w, s, "while")) { /* while(--d[k]>0)F();: while(true){d[k]--;if(!(d[k]>0))break;F();} */
      int c = closing(w, s + 1, w->n), z = statement_end(w, s, w->n);
      if (!first || to > c || !before_plain(w, s, at) || sign(w, c + 1, ';')) continue;
      nhabits = 0;
      cut_words(w, s + 1, c + 1, fmt("(true){%s%s;if(!(%s%s%s))break;", x, way, part(w, s + 2, at), x, to < c ? part(w, to, c) : ""));
      cut_words(w, z, z, "}");
      return with_habits(w->s);
    }
    if (in_words(w, s, (const char *const[]){"for", "foreach", "else", "do", "case", "using", "lock", "switch", 0})) continue;
    if (same_word(w, s, "if") && i > closing(w, s + 1, w->n)) continue;
    if (same_word(w, s, "if") && !before_plain(w, s, at)) { /* if(a&&--d[k]==0)F();: if(a){if(--d[k]==0)F();} */
      int c = closing(w, s + 1, w->n), b = c + 1, z = statement_end(w, b, w->n), cut = -1;
      bool other = same_word(w, z, "else");
      for (int k = s + 2; k < c && !other; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } other = pair(w, k, "||") || sign(w, k, '?'); if (pair(w, k, "&&") && k < at) cut = k; }
      if (other || cut < 0) continue;
      nhabits = 0;
      cut_words(w, cut, cut + 2, "){if(");
      cut_words(w, z, z, "}");
      return with_habits(w->s);
    }
    if (!before_plain(w, s, at)) continue;
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    char *was = first ? x : free_name(w, "was_");
    nhabits = 0;
    cut_words(w, s, s, first ? fmt("%s%s%s;", bare ? "{" : "", x, way) : fmt("%svar %s=%s;%s%s;", bare ? "{" : "", was, x, x, way));
    cut_words(w, at, to, was);
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static int base_of(Words *w, int k) { /* the class behind the : of the one whose name stands at k. -1: none of the program */
  int o = k + 1;
  if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
  if (!sign(w, o, ':')) return -1;
  int b = class_named(w, word_at(w, o + 1));
  return b > 0 && !same_word(w, b - 1, "interface") ? b : -1;
}
static int body_of(Words *w, int k) { int o = k + 1; while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1; return sign(w, o, '{') ? o : -1; }
static bool says_itself(Words *w, int k) { int o = body_of(w, k); if (o < 0) return false; for (int i = o + 1, c = closing(w, o, w->n); i < c; i++) if (same_word(w, i, "ToString") && sign(w, i + 1, '(') && sign(w, i + 2, ')') && same_word(w, i - 1, "string") && opens_at(w, i - 1) == o) return true; return false; }
static char *family_says(Words *w) { /* class A{} class B:A{public override string ToString()=>"b";} A x=new B();: A says its name, or what stands as an A would not be asked */
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (!same_word(w, i - 1, "class") || !sign(w, i, 'a') || sign(w, i + 1, '<') || base_of(w, i) >= 0 || says_itself(w, i)) continue; /* the first of a family */
    bool some = false;
    int all[60], n = 0;
    for (int k = 1; k + 1 < w->n && n < 60; k++) {
      if (!same_word(w, k - 1, "class") || !sign(w, k, 'a')) continue;
      int b = k, told = says_itself(w, k);
      for (int deep = 0; b >= 0 && b != i && deep < 9; deep++) { b = base_of(w, b); if (b >= 0) told |= says_itself(w, b); }
      if (b != i) continue;
      if (told) some = true; else all[n++] = k;
    }
    if (!some) continue;
    int o = i + 1;
    if (sign(w, o, ':') && class_named(w, word_at(w, o + 1)) < 0) continue; /* an Exception */
    for (int q = 0; q < n; q++) { int at = body_of(w, all[q]); if (at < 0) return 0; cut_words(w, at + 1, at + 1, fmt("public override string ToString()=>\"%s\";", word_at(w, all[q]))); }
    if (nhabits) return with_habits(w->s);
  }
  for (int i = 1; i + 1 < w->n; i++) { /* interface IA{} class B:IA{...ToString...} List<IA>: the same */
    if (!same_word(w, i - 1, "interface") || !sign(w, i, 'a') || sign(w, i + 1, '<') || body_of(w, i) < 0 || anywhere(w, i, closing(w, body_of(w, i), w->n), "ToString")) continue;
    bool some = false, used = false, more = false;
    int all[60], n = 0;
    for (int k = 1; k + 1 < w->n && n < 60; k++) {
      used |= same_word(w, k, word_at(w, i)) && k != i && !strchr(":,", w->w[k - 1].k) && !in_words(w, k - 1, (const char *const[]){"is", "as", 0});
      if (same_word(w, k - 1, "interface") && k != i) { int o = body_of(w, k); for (int q = k; q < o; q++) more |= same_word(w, q, word_at(w, i)); }
      if (!in_words(w, k - 1, (const char *const[]){"class", "record", "struct", 0}) || !sign(w, k, 'a')) continue;
      int o = body_of(w, k), q = k + 1;
      if (sign(w, q, '(')) q = closing(w, q, w->n) + 1;
      if (!sign(w, q, ':') || o < 0) { for (; sign(w, q, ':') && q < w->n && !sign(w, q, ';'); q++) more |= same_word(w, q, word_at(w, i)); continue; }
      bool of = false;
      for (; q < o; q++) of |= same_word(w, q, word_at(w, i));
      if (!of) continue;
      if (base_of(w, k) >= 0) { more = true; continue; } /* the base may say it */
      if (says_itself(w, k)) some = true; else if (same_word(w, k - 1, "class")) all[n++] = k; else more = true;
    }
    if (!some || !used || more) continue;
    int o = body_of(w, i);
    cut_words(w, o + 1, o + 1, "string ToString();");
    for (int q = 0; q < n; q++) { int at = body_of(w, all[q]); cut_words(w, at + 1, at + 1, fmt("public override string ToString()=>\"%s\";", word_at(w, all[q]))); }
    return with_habits(w->s);
  }
  return 0;
}
static char *out_value(Words *w) { /* bool Get(string k,out int value){value=0;...}: value is what the property of a result is called here */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) for (int k = f[g].o + 1; k < f[g].c; k++) {
    if (!same_word(w, k, "value") || !strchr(",)", w->w[k + 1].k)) continue;
    int a = k;
    while (a > f[g].o + 1 && !(sign(w, a - 1, ',') && comma_between(w, f[g].o + 1, a) >= a - 1)) a--;
    bool out = false;
    for (int q = f[g].o + 1; q < k; q++) out |= same_word(w, q, "out") && comma_between(w, q, f[g].c) == (sign(w, k + 1, ',') ? k + 1 : f[g].c);
    if (!out) continue;
    int e = sign(w, f[g].c + 1, '{') ? closing(w, f[g].c + 1, w->n) : find_sign(w, f[g].c, w->n, ';');
    char *x = free_name(w, "found_");
    nhabits = 0;
    for (int q = k; q < e && q < w->n; q++) {
      if (same_word(w, q, "value") && !of_it(w, q)) cut_words(w, q, q + 1, x);
      if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && anywhere(w, q, q + 1, "value")) cut_words(w, q, q + 1, named_anew(word_at(w, q), "value", x));
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *only_in_main(Words *w) { /* static int now=0; that only Main and the lambdas in it use: a variable of Main */
  int m = -1;
  for (int i = 1; i + 2 < w->n && m < 0; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(') && in_words(w, i - 1, (const char *const[]){"void", "int", "Task", 0})) m = i;
  if (m < 0) return 0;
  int o = closing(w, m + 1, w->n) + 1;
  if (!sign(w, o, '{')) return 0;
  int z = closing(w, o, w->n), C = opens_at(w, m - 1);
  for (int i = 1; i + 2 < w->n; i++) {
    if (!sign(w, i, 'a') || !(sign(w, i + 1, '=') || sign(w, i + 1, ';')) || (i > o && i < z) || opens_at(w, i - 1) != C) continue;
    int s = header_start(w, i), t = s;
    bool fixed = false, still = false;
    while (in_words(w, t, (const char *const[]){"static", "private", "public", "internal", "readonly", 0})) { still |= same_word(w, t, "static"); fixed |= same_word(w, t, "readonly"); t++; }
    if (!still || fixed || t >= i || same_word(w, t, "const")) continue;
    char *x = word_at(w, i), *T = part(w, t, i);
    int e = find_sign(w, i, w->n, ';');
    bool inside = false, only = true, changed = false;
    for (int k = 0; k < w->n && only; k++) {
      if ((k >= s && k <= e) || !anywhere(w, k, k + 1, x)) continue;
      if (k < o || k > z) { only = false; break; }
      if (sign(w, k, '"')) { inside |= its_statement(w, k) < 0; continue; }
      if (same_word(w, k, x) && of_it(w, k)) { only = false; break; }
      inside |= its_statement(w, k) < 0;
      changed |= sign(w, k + 1, '=') || pair(w, k + 1, "++") || pair(w, k + 1, "--") || pair(w, k + 1, "+=") || pair(w, k + 1, "-=");
    }
    if (!only || !inside || !changed) continue;
    nhabits = 0;
    cut_words(w, s, e + 1, "");
    cut_words(w, o + 1, o + 1, fmt("%s %s=%s;", T, x, sign(w, i + 1, '=') ? part(w, i + 2, e) : (default_of(w, T) ? default_of(w, T) : "null")));
    if (s > o) { Habit h = habits_[0]; habits_[0] = habits_[1]; habits_[1] = h; }
    return with_habits(w->s);
  }
  return 0;
}
