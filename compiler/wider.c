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
static char *disposed_by_face(Words *w) { /* static IDisposable On(string s){...}: interface IDisposable{void Dispose();} is written. using(On("a")): using(var held_=On("a")) */
  bool asked = false;
  for (int i = 1; i + 3 < w->n; i++) {
    if (same_word(w, i, "IDisposable") && !sign(w, i - 1, ':') && !of_it(w, i) && (sign(w, i + 1, 'a') || sign(w, i + 1, '?') || sign(w, i + 1, '>'))) asked = true;
    if (!same_word(w, i, "using") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n);
    if (c >= w->n || find_sign(w, i + 2, c, '=') < c || same_word(w, i + 2, "var") || (sign(w, i + 2, 'a') && sign(w, i + 3, 'a') && !same_word(w, i + 2, "new"))) continue;
    nhabits = 0;
    cut_words(w, i + 2, i + 2, fmt("var %s=", free_name(w, "held_")));
    return with_habits(w->s);
  }
  return asked && class_named(w, "IDisposable") < 0 ? fmt("%s\ninterface IDisposable{void Dispose();}\n", w->s) : 0;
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
    if (cn < 1 || !(same_word(w, cn - 1, "interface") || (same_word(w, cn - 1, "class") && member_type(w, no_ask(T), "Dispose", true)))) continue;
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
static bool as_number(Words *w, int i) { return sign(w, i - 1, ')') && sign(w, i - 3, '(') && in_words(w, i - 2, (const char *const[]){"int", "uint", "long", "ulong", "byte", "short", "ushort", "sbyte", 0}); } /* (int)Perm.All */
static bool keys_unseen(Words *w, int n) { /* the map named at n: nobody goes over its keys */
  if (!sign(w, n, 'a')) return false;
  for (int k = 0; k < w->n; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, word_at(w, n))) return false;
    if (k == n || !same_word(w, k, word_at(w, n)) || sign(w, k + 1, '[') || sign(w, k + 1, '=')) continue;
    if (!sign(w, k + 1, '.') || !in_words(w, k + 2, (const char *const[]){"TryGetValue", "ContainsKey", "Count", "Add", "Remove", "Values", 0})) return false;
  }
  return true;
}
static bool told_plain_name(Words *w, int q, char *x) { /* x at q is string way, where another function has Exits way */
  int t = told_before(w, q, x);
  if (t < 1 || !in_words(w, t - 1, (const char *const[]){"string", "int", "double", "bool", "char", "long", "decimal", 0})) return false;
  static Thrower f[400];
  int n = functions_of(w, f, 400), g = around_it(f, n, q);
  return g >= 0 && t > f[g].name;
}
static bool told_plain(Words *w, int q) { return told_plain_name(w, q, word_at(w, q)); }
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
    for (int q = 1; q + 3 < w->n && !joined; q++) if (sign(w, q - 1, 'a') && pair(w, q, "|=")) { char *T = guess(w, path_start(w, q - 1) < 0 ? q - 1 : path_start(w, q - 1), q); joined = T && eq(no_ask(T), E); } /* Exits|=way; */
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
      if (sign(w, q - 1, '<') && sign(w, q + 1, ',') && same_word(w, q - 2, "Dictionary") && keys_unseen(w, whole_type(w, q - 2, w->n))) continue; /* Dictionary<Exits,Place> To */
      if (sign(w, q - 1, '<') && sign(w, q + 1, ',') && same_word(w, q - 2, "Dictionary") && same_word(w, q - 3, "new")) continue;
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
          if (h.n && sign(&h, 0, 'a') && !sign(&h, 1, '.') && told_plain_name(w, q, word_at(&h, 0))) { put(&b, slice(t, (int)(p - t), (int)(z - t) + 1)); p = z + 1; continue; }
          for (int m = 0; m < h.n; m++) { path &= strchr("a.", h.w[m].k) != 0; has |= sign(&h, m, 'a') && (ONE_OF(word_at(&h, m)) || same_word(&h, m, E)); }
          last = last ? last + 1 : in;
          if (!path && h.n > 2 && sign(&h, h.n - 2, '.') && ONE_OF(last)) { path = true; for (int m = 0; m < h.n; m++) path &= strchr("a.()[]0", h.w[m].k) != 0; } /* {new Place().Exits} */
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
        if (only && bits_ && has && !as_number(w, q) && ((sign(w, q - 1, '+') && !sign(w, z + 1, '=')) || (sign(w, z + 1, '+') && sign(w, z + 2, '"')))) { cut_words(w, q, q, fmt("%s.Shown", E)); shown = true; q = z; continue; }
      }
      if (same_word(w, q, "Enum") && sign(w, q + 1, '.')) return 0;
      if (sign(w, q, 'a') && !of_it(w, q) && (ONE_OF(word_at(w, q)) || same_word(w, q, E)) && !sign(w, q + 1, 'a') && !told_plain(w, q)) {
        int s = q, z = value_end(w, q, w->n);
        while (z < w->n && strchr("|&^", w->w[z].k) && !sign(w, z + 1, w->w[z].k)) z = value_end(w, z + 1 + (sign(w, z + 1, '~')), w->n);
        char *T = z > s ? word_at(w, z - 1) : 0;
        bool its = T && (z == s + 1 || (sign(w, z - 1, 'a') && (ONE_OF(T) || same_word(w, z - 3, E))));
        bool calls = sign(w, s - 1, '(') && sign(w, z, ')') && in_words(w, s - 2, (const char *const[]){"WriteLine", "Write", 0}), adds = its && ((sign(w, s - 1, '+') && !sign(w, s - 2, '+')) || (sign(w, z, '+') && sign(w, z + 1, '"')));
        if (its && !as_number(w, s) && (calls || adds)) { cut_words(w, s, s, fmt("%s.Shown(", E)); cut_words(w, z, z, ")"); shown = true; for (int m = s; m < z; m++) if (same_word(w, m, "HasFlag")) return 0; q = z - 1; continue; }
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
    if (n < 0) n = functions_of(w, f, 400);
    if (same_word(w, i, "const") && around_it(f, n, i) >= 0) continue; /* const int n=5; in a function: a variable of it */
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
    else {
      int z = a;
      while (z < e && sign(w, z, 'a') && sign(w, z + 1, '.')) z += 2; /* {Items.Count:0} */
      if (!sign(w, z, 'a') || !sign(w, z + 1, ':')) return false;
      for (int q = a + 1; q < z; q += 2) put(when, fmt("%s%s.%s!=null", when->n ? "&&" : "", x, part(w, a, q)));
      F = part(w, a, z + 1);
      a = z + 2;
    }
    if (!F || !pattern_part(w, a, e, fmt("%s.%s", x, F), when, names, n)) return false;
    a = e + 1;
  }
  return true;
}
static bool pattern_part(Words *w, int a, int e, char *x, Buf *when, Named2 *names, int *n) {
  if (e == a + 1 && same_word(w, a, "_")) return true;
  if (e == a + 2 && same_word(w, a, "var") && sign(w, a + 1, 'a')) { if (*n > 30) return false; if (!same_word(w, a + 1, "_")) names[(*n)++] = (Named2){word_at(w, a + 1), x}; return true; }
  int cut_ = -1;
  bool or_ = false;
  for (int k = a; k < e; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, w->n); continue; } or_ |= same_word(w, k, "or"); if (same_word(w, k, "and")) cut_ = k; }
  if (cut_ > a && !or_) return pattern_part(w, a, cut_, x, when, names, n) && pattern_part(w, cut_ + 1, e, x, when, names, n); /* >0 and var y */
  char *and_ = when->n ? "&&" : "";
  if (same_word(w, a, "null") && e == a + 1) { put(when, fmt("%s%s==null", and_, x)); return true; }
  if (same_word(w, a, "not") && same_word(w, a + 1, "null") && e == a + 2) { put(when, fmt("%s%s!=null", and_, x)); return true; }
  if (strchr("<>", w->w[a].k)) { put(when, fmt("%s%s%s", and_, x, part(w, a, e))); return true; }
  if ((e == a + 1 && strchr("0'\"", w->w[a].k)) || (e == a + 2 && sign(w, a, '-') && sign(w, a + 1, '0')) || (e == a + 1 && in_words(w, a, (const char *const[]){"true", "false", 0})) || (e == a + 3 && sign(w, a + 1, '.') && class_named(w, word_at(w, a)) >= 0)) { put(when, fmt("%s%s==%s", and_, x, part(w, a, e))); return true; }
  if (e == a + 2 && plain_kind(w, a) && sign(w, a + 1, 'a') && *n < 31) { names[(*n)++] = (Named2){word_at(w, a + 1), x}; put(when, fmt("%s%s!=null", and_, x)); return true; }
  if (sign(w, a, '{') && e > a + 2 && closing(w, a, w->n) == e - 2 && sign(w, e - 1, 'a') && *n < 31) { names[(*n)++] = (Named2){word_at(w, e - 1), x}; e--; } /* {Text:{} s} */
  if (sign(w, a, '{') && closing(w, a, w->n) == e - 1) { put(when, fmt("%s%s!=null", and_, x)); return pattern_parts(w, a, e - 1, -1, x, when, names, n); }
  int cn = sign(w, a, 'a') ? class_named(w, word_at(w, a)) : -1;
  if (cn > 0 && !same_word(w, cn - 1, "enum")) { /* Bin('+',Num(0),var r): x.L is Num num_&&num_.V==0 */
    int o = a + 1, z = strchr("({", w->w[o].k) && o < e ? closing(w, o, w->n) : a, wh = z + 1;
    char *own = wh < e && sign(w, wh, 'a') ? word_at(w, wh++) : z > a ? free_name(w, fmt("%s_%d", small_name(word_at(w, a)), a)) : 0;
    if (wh != e) return false;
    put(when, fmt("%s%s is %s%s%s", and_, x, word_at(w, a), own ? " " : "", own ? own : ""));
    return z == a || pattern_parts(w, o, z, record_at(w, word_at(w, a)), own, when, names, n);
  }
  bool any = false;
  char *asks = or_ || same_word(w, a, "not") ? asked_one(w, a, e, x, &any) : 0; /* "a" or "b", not "c" */
  if (asks && !any) { put(when, fmt("%s(%s)", and_, asks)); return true; }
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
    bool maker = C && eq(N, C), still = o > 0 && word_in(w, header_start(w, o - 1), o, "static"), left = false;
    char *kept[9] = {0};
    for (int a = o + 1, q = 0; o > 0 && a < i && q < 9; q++) { int e = comma_between(w, a, c), m = find_sign(w, a, e, '='); if (m < e) { kept[q] = part(w, m + 1, e); left = true; } a = e + 1; }
    if (!C || (!maker && !left && (!in_words(w, o - 1, (const char *const[]){"Sum", "Max", "Min", "Contains", "Concat", "Add", "Any", "All", "Count", "Union", "Remove", "Join", 0}) || still)) || t <= i + 1 || c >= w->n || !sign(w, t - 1, ']')) continue;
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
      if (!maker && still && of_it(w, k)) { if (!same_word(w, k - 2, C)) continue; }
      else if (!maker && of_it(w, k) && !same_word(w, k - 2, "this")) { int v = value_start(w, k - 1); char *G = v < 0 ? 0 : guess(w, v, k - 1); if (!G) { clear = false; break; } if (!eq(no_ask(G), C)) continue; }
      int z = closing(w, k + 1, w->n), at = k + 2, n = 0;
      while (n < before && at < z) { at = next_comma(w, at, z) + 1; n++; }
      if (n < before || (n == before && at > z + 1)) {
        Buf rest = {0};
        int have = k + 2 >= z ? 0 : 1;
        for (int q = k + 2; q < z; q = next_comma(w, q, z) + 1) if (next_comma(w, q, z) < z) have++;
        put(&rest, "");
        for (int q = have; q < before && clear; q++) { if (q > 8 || !kept[q]) clear = false; else put(&rest, fmt("%s%s", q ? "," : "", kept[q])); }
        if (!clear) break;
        cut_words(w, z, z, fmt("%s,new %s[0]", rest.p, T));
        continue;
      }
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
    if (c == a && sign(w, a + 1, '{')) c = closing(w, a + 1, w->n); /* new SortedSet<string>(StringComparer.OrdinalIgnoreCase){"a"} */
    if (c >= w->n || c == t + 1 || s < 0) continue;
    int list_ = strchr(",{", w->w[i - 1].k) ? opens_at(w, i - 1) : 0; /* {new HashSet<int>{1},new HashSet<int>{2}}: what is in front of the comma is no statement */
    if (sign(w, i - 1, ',') && list_ > 0 && sign(w, list_, '{') && s > list_ && strchr("=]>)", w->w[list_ - 1].k)) continue;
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
static char *way_of_each(Words *w) { /* foreach(var f in all.ToArray())f(m); of a List<Action<string>>: foreach(Action<string> f in ...) */
  for (int i = 4; i + 4 < w->n; i++) {
    if (!same_word(w, i, "in") || !same_word(w, i - 2, "var") || !sign(w, i - 3, '(') || !same_word(w, i - 4, "foreach")) continue;
    int c = closing(w, i - 3, w->n), e = statement_end(w, i - 4, w->n);
    if (c >= w->n || c < i + 4 || !sign(w, c - 1, ')')) continue; /* the name of a list alone is known already */
    bool called = false;
    for (int k = c + 1; k + 1 < e && !called; k++) called = same_word(w, k, word_at(w, i - 1)) && !of_it(w, k) && (sign(w, k + 1, '(') || (sign(w, k + 1, '.') && same_word(w, k + 2, "Invoke")));
    if (!called) continue;
    char *T = guess(w, i + 1, c);
    T = T ? each_of(T) : 0;
    if (!T || !(has_front(T, "Action") || has_front(T, "Func<") || has_front(T, "Predicate<"))) continue;
    nhabits = 0;
    cut_words(w, i - 2, i - 1, T);
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_of_a_table(Words *w) { /* Moves.TryGetValue((a,b),out var x), where Moves is a table of the class whose keys are pairs: var moves_=Moves; */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !sign(w, i - 1, '.') || !sign(w, i - 2, 'a') || sign(w, i - 3, '.') || !sign(w, i + 1, '(')) continue;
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
    char *I = word_at(w, o + 1); /* IDisposable of the library */
    if (b < 1 && !(b < 0 && *I == 'I' && isupper((unsigned char)I[1]))) return -1;
    if (b > 0 && (same_word(w, b - 1, "record") || same_word(w, b - 2, "record"))) { n = record_shows(w, b, all, n, deep + 1); if (n < 0) return -1; }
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
    if (sign(w, o, ':')) { int b = class_named(w, word_at(w, o + 1)); family = b > 0 && (same_word(w, b - 1, "record") || same_word(w, b - 2, "record") || same_word(w, b - 1, "interface")); if (b < 0) { char *I = word_at(w, o + 1); family = *I == 'I' && isupper((unsigned char)I[1]); } while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1; }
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
  if (a > 0 && same_word(w, a - 1, "new")) a--; /* new Order(1).Add("a").Add("b") */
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
    for (int k = t; k < i; k++) if (pair(w, k, "=>")) still = false; /* static int Same(int y)=>y; is a function */
    if (!still) continue;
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
/* a uint of C# has 32 bits and goes round: ~a, a-b, a*b of them. here what is worked out has 64, and only what is put into a uint is cut */
static bool uint_name(Words *w, const char *x) { /* every variable with this name is a uint */
  bool some = false;
  for (int k = 1; k < w->n; k++) if (same_word(w, k, x) && !of_it(w, k)) { if (same_word(w, k - 1, "uint")) some = true; else if (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "is", "and", "or", "not", "when", "case", "await", 0})) return false; }
  return some;
}
static int atom_end(Words *w, int i, int b) { /* behind f(1).x[2] */
  int e = i + 1;
  while (e < b) { if (sign(w, e, '.') && sign(w, e + 1, 'a')) e += 2; else if (sign(w, e, '(') || sign(w, e, '[')) e = closing(w, e, w->n) + 1; else break; }
  return e;
}
static bool all_uint(Words *w, int a, int b) { /* a..b counts with a uint and with nothing that is wider or has a sign */
  bool some = false, value = true; /* a value is to come */
  for (int i = a; i < b;) {
    if (value && sign(w, i, '~')) { i++; continue; }
    if (value) {
      if (sign(w, i, '0')) { if (strpbrk(word_at(w, i), "Ll.") || (strncmp(word_at(w, i), "0x", 2) && strpbrk(word_at(w, i), "eEfFdDmM"))) return false; some |= strpbrk(word_at(w, i), "uU") != 0; i++; }
      else if (sign(w, i, '(')) {
        int c = closing(w, i, b);
        if (c >= b) return false;
        if (c == i + 2 && in_words(w, i + 1, (const char *const[]){"uint", "byte", "ushort", 0})) { some |= same_word(w, i + 1, "uint"); i = c + 1; i = sign(w, i, '(') ? closing(w, i, b) + 1 : atom_end(w, i, b); }
        else { if (sign(w, c + 1, 'a') || sign(w, c + 1, '(')) return false; bool n = true; for (int q = i + 1; q < c; q++) n &= sign(w, q, '0'); if (!n) { if (!all_uint(w, i + 1, c)) return false; some = true; } i = c + 1; }
      } else if (sign(w, i, 'a')) {
        int e = atom_end(w, i, b);
        char *T = guess(w, i, e);
        if (!T || !(eq(T, "uint") || eq(T, "byte") || eq(T, "ushort") || eq(T, "char"))) return false;
        some |= eq(T, "uint");
        i = e;
      } else return false;
      value = false;
      continue;
    }
    if (pair(w, i, "<<") || pair(w, i, ">>")) { i += 2; if (sign(w, i, '(')) i = closing(w, i, b) + 1; else i = sign(w, i, 'a') ? atom_end(w, i, b) : i + 1; continue; } /* how far may be any int */
    if (!strchr("+-*/%&|^", w->w[i].k)) return false;
    i++;
    value = true;
  }
  return some && !value;
}
static bool goes_round(Words *w, int a, int b) { for (int i = a; i < b; i++) { if (sign(w, i, '(') || sign(w, i, '[')) { i = closing(w, i, b); continue; } if (strchr("+-*~", w->w[i].k) || pair(w, i, "<<")) return true; } return false; }
static char *uint_round(Words *w) {
  static Thrower f[400];
  int nf = functions_of(w, f, 400);
  nhabits = 0;
  for (int i = 1; i < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && word_at(w, i)[1] == '"') { /* $"{~a:X8}" */
      char *t = word_at(w, i);
      for (int o = 2; t[o]; o++) {
        if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
        if (t[o] != '{') continue;
        int z = o + 1, deep = 0;
        while (t[z] && !(deep == 0 && strchr(":,}", t[z]))) { if (t[z] == '(') deep++; if (t[z] == ')') deep--; z++; }
        char *E = slice(t, o + 1, z);
        if (strpbrk(E, "+-*~<") && !strpbrk(E, "\"'?=[.{") && !strstr(E, "(uint)")) {
          Words in = words_of(fmt("%s", E));
          bool all = goes_round(&in, 0, in.n), some = false;
          for (int q = 0; q < in.n && all; q++) if (sign(&in, q, 'a')) { all = !sign(&in, q + 1, '(') && uint_name(w, word_at(&in, q)); some = true; } else if (strchr("/%>", in.w[q].k)) all = false;
          if (all && some) { cut_words(w, i, i + 1, fmt("%s(uint)(%s)%s", slice(t, 0, o + 1), E, t + z)); return with_habits(w->s); }
        }
        o = z;
      }
      continue;
    }
    if (!(strchr("(,;=[?:{}<>!", w->w[i - 1].k) || same_word(w, i - 1, "return") || pair(w, i - 2, "=>") || pair(w, i - 2, "&&") || pair(w, i - 2, "||")) || !(strchr("a0(~", w->w[i].k))) continue;
    if (strchr("<>", w->w[i - 1].k) && (w->w[i - 2].k == w->w[i - 1].k)) continue;
    int b = i;
    while (b < w->n && !(strchr(",;?:)]}=\"'!{", w->w[b].k) || pair(w, b, "&&") || pair(w, b, "||") || (strchr("<>", w->w[b].k) && !pair(w, b, "<<") && !pair(w, b, ">>")))) { if (pair(w, b, "<<") || pair(w, b, ">>")) b += 2; else b = strchr("([", w->w[b].k) ? closing(w, b, w->n) + 1 : b + 1; }
    if (b <= i + 1 || b >= w->n || sign(w, b, '{') || (strchr("+-*/%&|^", w->w[b - 1].k) && w->w[b - 1].k) || !goes_round(w, i, b) || !all_uint(w, i, b)) continue;
    /* what is divided or shifted to the right goes round first */
    int low = i, mid = i;
    for (int q = i; q < b; q++) {
      if (sign(w, q, '(') || sign(w, q, '[')) { q = closing(w, q, b); continue; }
      if (pair(w, q, ">>")) { if (goes_round(w, low, q)) { cut_words(w, low, q, fmt("(uint)(%s)", part(w, low, q))); return with_habits(w->s); } q++; mid = q + 1; continue; }
      if (strchr("/%", w->w[q].k) && goes_round(w, mid, q)) { cut_words(w, mid, q, fmt("(uint)(%s)", part(w, mid, q))); return with_habits(w->s); }
      if (pair(w, q, "<<")) { q++; mid = q + 1; continue; }
      if (strchr("|&^", w->w[q].k)) low = mid = q + 1;
      if (strchr("+-", w->w[q].k) && q > mid) mid = q + 1;
    }
    if (sign(w, i - 1, '(') && sign(w, b, ')')) {
      if (sign(w, i - 2, ')') && same_word(w, i - 3, "uint") && sign(w, i - 4, '(')) continue; /* it is cut already */
      if (!sign(w, i - 2, 'a') || same_word(w, i - 2, "return")) { /* a group: what stands around it may cut it */
        char l = w->w[i - 2].k, r = w->w[b + 1].k;
        if ((l && strchr("+-*&|^~", l)) || (r && strchr("+-*&|^", r) && !pair(w, b + 1, "&&") && !pair(w, b + 1, "||")) || pair(w, b + 1, "<<")) {
          int s = i - 1, e = b + 1;
          while (s > 0 && !(strchr("(,;?:[{}=\"'!", w->w[s - 1].k) || same_word(w, s - 1, "return") || strchr("<>", w->w[s - 1].k))) s = strchr(")]", w->w[s - 1].k) ? opens_at(w, s - 2) : s - 1;
          while (e < w->n && !strchr(",;?:)]}=\"'!{<>", w->w[e].k) && !pair(w, e, "&&") && !pair(w, e, "||")) e = strchr("([", w->w[e].k) ? closing(w, e, w->n) + 1 : e + 1;
          if (all_uint(w, s, e)) continue;
        }
      }
    }
    if (sign(w, i - 1, '=') && !pair(w, i - 2, "==") && !pair(w, i - 2, "!=") && !pair(w, i - 2, "<=") && !pair(w, i - 2, ">=")) { /* put into a uint */
      int t = i - 2;
      if (strchr("+-*/%&|^<>", w->w[t].k)) t--;
      if (strchr("<>", w->w[t].k)) t--;
      int s = value_start(w, t + 1);
      if (sign(w, t, 'a') && same_word(w, t - 1, "uint")) continue;
      char *T = s < 0 || same_word(w, t - 1, "var") ? 0 : guess(w, s, t + 1);
      if (T && eq(T, "uint")) continue;
    }
    if (same_word(w, i - 1, "return") || (pair(w, i - 2, "=>") && sign(w, i - 3, ')'))) {
      int g = around_it(f, nf, i);
      if (same_word(w, i - 1, "return") ? g >= 0 && same_word(w, f[g].type, "uint") && its_statement(w, i) == i - 1 : arrow_member(w, i) == i - 2 && same_word(w, opens_at(w, i - 4) - 2, "uint")) continue;
    }
    cut_words(w, i, b, fmt("(uint)(%s)", part(w, i, b)));
    return with_habits(w->s);
  }
  return 0;
}
static char *caught_kinds(Words *w) { /* e.GetType().Name of a Failure that knows its kind: e.Kind */
  nhabits = 0;
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "GetType") || !sign(w, i - 1, '.') || !sign(w, i + 3, '.') || !same_word(w, i + 4, "Name")) continue;
    int a = value_start(w, i - 1);
    char *T = a < 0 ? 0 : guess(w, a, i - 1), *K = T ? kind_field(w, no_ask(T)) : 0;
    if (K) cut_words(w, i, i + 5, K);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool in_words_(char *T) { return eq(T, "bool") || eq(T, "char") || eq(T, "DateTime") || eq(T, "decimal"); } /* never null */
static char *or_if_empty(Words *w) { /* xs.DefaultIfEmpty(0).Max(): (xs.Any()?xs.Max():0)   x??=v;: if(x==null)x=v; */
  nhabits = 0;
  for (int i = 2; i + 4 < w->n; i++) {
    if (pair(w, i, "??") && sign(w, i + 2, '=') && sign(w, i - 1, 'a')) {
      int s = its_statement(w, i), a = value_start(w, i), e = find_sign(w, i, w->n, ';');
      if (s < 0 || a != s || !plain_path(w, s, i) || e >= w->n) continue;
      char *x = part(w, s, i);
      cut_words(w, s, i + 3, fmt("%sif(%s==null)%s=", bare_place(w, s) ? "{" : "", x, x));
      if (bare_place(w, s)) cut_words(w, e + 1, e + 1, "}");
      return with_habits(w->s);
    }
    if (!same_word(w, i, "DefaultIfEmpty") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (a > 0 && plain_path(w, a, i - 1) && (!sign(w, c + 1, '.') || in_words(w, c + 2, (const char *const[]){"Select", 0}))) { /* from e in g.DefaultIfEmpty() */
      char *T = guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0, *X = part(w, a, i - 1);
      if (!E) continue;
      char *V = c > i + 2 ? part(w, i + 2, c) : number_rank(E) || in_words_(E) ? default_of(w, E) : "null";
      if (!V) continue;
      cut_words(w, a, c + 1, fmt("(%s.Any()?%s.ToList():%s.Append(%s).ToList())", X, X, X, V));
      return with_habits(w->s);
    }
    if (a > 0 && !in_words(w, c + 2, (const char *const[]){"Max", "Min", "Average", "Sum", "First", "Last", "Single", 0})) { /* string.Join(",",xs.Where(...).DefaultIfEmpty("-")) */
      char *T = guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0, *V = c > i + 2 ? part(w, i + 2, c) : E && (number_rank(E) || in_words_(E)) ? default_of(w, E) : E ? "null" : 0;
      if (!V || strchr(E, '(')) continue;
      while (same_word(w, a - 1, "new")) a--;
      char *C = fmt("OrOne%s", type_name_of(E));
      cut_words(w, a, c + 1, fmt("%s.%sOr(%s,%s)", C, C, part(w, a, i - 1), V));
      char *now = with_habits(w->s);
      return class_named(w, C) >= 0 ? now : fmt("%s\nstatic class %s{public static List<%s> %sOr(IEnumerable<%s> all,%s one){var some=all.ToList();if(some.Count==0)some.Add(one);return some;}}\n", now, C, E, C, E, E);
    }
    if (a < 0 || !sign(w, c + 1, '.') || !in_words(w, c + 2, (const char *const[]){"Max", "Min", "Average", "Sum", "First", "Last", "Single", 0}) || !sign(w, c + 3, '(') || !sign(w, c + 4, ')')) continue;
    char *T = guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0, *V = c > i + 2 ? part(w, i + 2, c) : E ? default_of(w, E) : 0, *X = part(w, a, i - 1), *Y = X;
    if (!V) continue;
    if (same_word(w, a, "new")) Y = X = fmt("(%s)", X);
    cut_words(w, a, c + 5, fmt("(%s.Any()?%s.%s():%s)", Y, X, word_at(w, c + 2), V));
    return with_habits(w->s);
  }
  return 0;
}
static char *by_several(Words *w) { /* js.MinBy(j=>(j.P,j.Id)): js.OrderBy(j=>j.P).ThenBy(j=>j.Id).FirstOrDefault() */
  for (int i = 2; i + 6 < w->n; i++) {
    bool most = same_word(w, i, "MaxBy");
    if (!(most || same_word(w, i, "MinBy")) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || !sign(w, i + 5, '(')) continue;
    int c = closing(w, i + 1, w->n), z = closing(w, i + 5, w->n), a = i + 6, n = 0;
    if (z != c - 1 || next_comma(w, a, z) >= z) continue;
    Buf b = {0};
    char *x = word_at(w, i + 2);
    put(&b, "");
    for (; a < z; n++) { int e = next_comma(w, a, z); if (sign(w, a, 'a') && sign(w, a + 1, ':')) a += 2; put(&b, fmt("%s%s%s(%s=>%s)", n ? "." : "", n ? "ThenBy" : "OrderBy", most ? "Descending" : "", x, part(w, a, e))); a = e + 1; }
    nhabits = 0;
    cut_words(w, i, c + 1, fmt("%s.FirstOrDefault()", b.p));
    return with_habits(w->s);
  }
  return 0;
}
static bool listed(Words *w, int o, char *x, char *many, Buf *when, Named2 *names, int *n) { /* ["set",var k,..,var z] of x */
  int c = closing(w, o, w->n), count = 0, rest = -1, k = 0;
  for (int a = o + 1; a < c; a = next_comma(w, a, c) + 1) { if (pair(w, a, "..")) rest = count; else count++; }
  put(when, rest < 0 ? fmt("%s.%s==%d", x, many, count) : count ? fmt("%s.%s>=%d", x, many, count) : "true");
  for (int a = o + 1; a < c; k++) {
    int e = next_comma(w, a, c);
    if (k == rest) {
      if (e > a + 2) { if (!same_word(w, a + 2, "var") || e != a + 4 || *n > 30) return false; names[(*n)++] = (Named2){word_at(w, a + 3), count == k ? fmt("%s[%d..]", x, k) : fmt("%s[%d..^%d]", x, k, count - k)}; }
    } else {
      char *at = rest >= 0 && k > rest ? fmt("%s[^%d]", x, count + 1 - k) : fmt("%s[%d]", x, k);
      bool or_ = false;
      for (int q = a; q < e; q++) or_ |= same_word(w, q, "or");
      if (or_) { /* "a" or "b" */
        put(when, "&&(");
        for (int q = a, m = 0; q < e; m++) { int z = q; while (z < e && !same_word(w, z, "or")) z++; if (z != q + 1 || !strchr("0'\"", w->w[q].k)) return false; put(when, fmt("%s%s==%s", m ? "||" : "", at, part(w, q, z))); q = z + 1; }
        put(when, ")");
      } else if (!pattern_part(w, a, e, at, when, names, n)) return false;
    }
    a = e + 1;
  }
  return true;
}
static bool gives_names(Words *w, int o) { /* {Name:var n} */
  int c = closing(w, o, w->n);
  for (int k = o + 1; k + 1 < c && c < w->n; k++) if (((same_word(w, k, "var") || plain_kind(w, k)) && sign(w, k + 1, 'a') && strchr(",}", w->w[k + 2].k)) || (sign(w, k, '}') && sign(w, k + 1, 'a') && !in_words(w, k + 1, (const char *const[]){"and", "or", 0}))) return true;
  return false;
}
static char *list_patterns(Words *w) { /* if(p is [var x,var y])F(x,y);: if(p.Length==2){var x=p[0];var y=p[1];F(x,y);}   s switch{["add",var a]=>a,...} */
  for (int i = 2; i + 3 < w->n; i++) {
    int at_ = i + 1 + same_word(w, i + 1, "not");
    bool behind_ = sign(w, at_, '{') && !sign(w, at_ + 1, '}') && at_ == i + 1 && its_statement(w, i) < 0 && closing(w, at_, w->n) + 1 < w->n && sign(w, closing(w, at_, w->n) + 1, 'a') && !in_words(w, closing(w, at_, w->n) + 1, (const char *const[]){"and", "or", "when", 0}); /* =>A is {Count:>0} a?a.Max():0 */
    if (same_word(w, i, "is") && (sign(w, at_, '[') || behind_ || (sign(w, at_, '{') && gives_names(w, at_)))) {
      bool not_ = at_ > i + 1, shape = sign(w, at_, '{');
      int o = i + 1 + not_, c = closing(w, o, w->n), a = value_start(w, i), s = its_statement(w, i), n = 0;
      char *T = a < 0 ? 0 : guess(w, a, i);
      if (!T || c >= w->n || (s < 0 && !shape)) continue;
      char *many = has_front(no_ask(T), "List<") || has_front(no_ask(T), "IList<") || has_front(no_ask(T), "IReadOnlyList<") ? "Count" : "Length", *x = part(w, a, i);
      if (!plain_path(w, a, i)) { /* line.Split(' ') is [var a] */
        if (s < 0 || !same_word(w, s, "if") || same_word(w, s - 1, "else") || !before_plain(w, s, a)) continue;
        char *v = free_name(w, "list_");
        bool bare = bare_place(w, s);
        int z = statement_end(w, s, w->n);
        nhabits = 0;
        cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", v, x));
        cut_words(w, a, i, v);
        if (bare) cut_words(w, z, z, "}");
        return with_habits(w->s);
      }
      Buf when = {0};
      Named2 names[32];
      if (shape) {
        int k_ = class_named(w, no_ask(T));
        bool never = k_ > 0 && T[strlen(T) - 1] != '?' && in_words(w, k_ - 1, (const char *const[]){"struct", 0});
        put(&when, never ? "true" : fmt("%s!=null", x));
        if (!pattern_parts(w, o, c, -1, x, &when, names, &n)) continue;
        if (sign(w, c + 1, 'a') && !in_words(w, c + 1, (const char *const[]){"and", "or", "when", 0})) { if (not_ || n > 30) continue; names[n++] = (Named2){word_at(w, c + 1), x}; c++; }
        if (in_words(w, c + 1, (const char *const[]){"and", "or", 0})) continue;
      } else if (!listed(w, o, x, many, &when, names, &n)) continue;
      nhabits = 0;
      char *C = fmt("%s(%s)", not_ ? "!" : "", when.p);
      if (!n) { cut_words(w, a, c + 1, C); return with_habits(w->s); }
      if (shape && !not_ && (s < 0 || !same_word(w, s, "if") || c >= closing(w, s + 1, w->n))) { /* =>p is {Name:var n}?n:"none": the names are what they stand for */
        int z = c + 1, end = s < 0 ? 0 : closing(w, opens_at(w, s), w->n);
        for (;;) {
          while (z < w->n && !strchr(",;)]}", w->w[z].k)) z = strchr("([{", w->w[z].k) ? closing(w, z, w->n) + 1 : z + 1;
          if (!sign(w, z, ')') || s > 0 || !strchr("(=>?:&|", w->w[opens_at(w, z - 1) - 1].k)) break;
          z++;
        }
        bool late = z >= w->n || (s >= 0 && in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "switch", 0}));
        for (int k = 0; k < n && s >= 0 && !late; k++) late = anywhere(w, z, end, names[k].name);
        if (late) continue;
        char *more = part(w, c + 1, z);
        for (int k = 0; k < n; k++) more = named_anew(more, names[k].name, names[k].is);
        cut_words(w, a, z, fmt("%s%s", C, more));
        return with_habits(w->s);
      }
      if (!same_word(w, s, "if")) continue;
      int p = closing(w, s + 1, w->n), b = p + 1, z = statement_end(w, b, w->n);
      if (c >= p) continue;
      Buf set = {0};
      put(&set, "");
      for (int k = 0; k < n; k++) put(&set, fmt("var %s=%s;", names[k].name, names[k].is));
      char *more = part(w, c + 1, p);
      for (int k = 0; k < n; k++) more = named_anew(more, names[k].name, names[k].is);
      cut_words(w, a, p, fmt("%s%s", C, more));
      if (not_) { /* what follows is only reached when it is one */
        if (a != s + 2 || c + 1 != p || same_word(w, z, "else") || bare_place(w, s)) continue;
        int l = sign(w, b, '{') ? b + 1 : b;
        bool leaves = false;
        for (int q = l; q < z; q++) leaves |= in_words(w, q, (const char *const[]){"return", "throw", "continue", "break", 0}) && opens_at(w, q) == (sign(w, b, '{') ? b : opens_at(w, s));
        if (!leaves) continue;
        cut_words(w, z, z, set.p);
      } else if (sign(w, b, '{')) cut_words(w, b + 1, b + 1, set.p);
      else { cut_words(w, b, b, fmt("{%s", set.p)); cut_words(w, z, z, "}"); }
      return with_habits(w->s);
    }
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || of_it(w, i)) continue;
    int c = closing(w, i + 1, w->n), s = value_start(w, i);
    for (int a = i + 2; a < c;) {
      int e = next_comma(w, a, c), o = a, z;
      bool shape = sign(w, o, '{') && gives_names(w, o);
      if ((shape || sign(w, o, '[')) && (z = closing(w, o, w->n)) < e && (pair(w, z + 1, "=>") || same_word(w, z + 1, "when"))) {
        char *T = s < 0 ? 0 : guess(w, s, i), *own = free_name(w, "all_");
        Buf when = {0};
        Named2 names[32];
        int n = 0, arrow = z + 1;
        while (arrow < e && !pair(w, arrow, "=>")) arrow = strchr("([{", w->w[arrow].k) ? closing(w, arrow, e) + 1 : arrow + 1;
        char *many = T && (has_front(no_ask(T), "List<") || has_front(no_ask(T), "IList<") || has_front(no_ask(T), "IReadOnlyList<")) ? "Count" : "Length";
        if (shape) put(&when, fmt("%s!=null", own));
        if (shape ? pattern_parts(w, o, z, -1, own, &when, names, &n) : listed(w, o, own, many, &when, names, &n)) {
          char *E = part(w, arrow + 2, e), *cond = same_word(w, z + 1, "when") ? part(w, z + 2, arrow) : 0;
          for (int k = 0; k < n; k++) { E = named_anew(E, names[k].name, names[k].is); if (cond) cond = named_anew(cond, names[k].name, names[k].is); }
          nhabits = 0;
          cut_words(w, a, e, fmt("var %s when %s%s=>%s", own, when.p, cond ? fmt("&&(%s)", cond) : "", E));
          return with_habits(w->s);
        }
      }
      a = e + 1;
    }
  }
  return 0;
}
static char *param_names(Words *w) { /* e.ParamName of what is caught: it stands at the end of its message */
  nhabits = 0;
  for (int i = 2; i < w->n; i++) if (same_word(w, i, "ParamName") && of_it(w, i) && sign(w, i - 2, 'a')) {
    if (class_named(w, "NamedIn") >= 0 && !strstr(w->s, "string Named(string m)")) return 0;
    char *e = word_at(w, i - 2);
    bool caught = false;
    for (int k = 3; k < i; k++) caught |= same_word(w, k, e) && in_words(w, k - 1, (const char *const[]){"ArgumentException", "ArgumentNullException", "ArgumentOutOfRangeException", 0}) && sign(w, k - 2, '(') && same_word(w, k - 3, "catch");
    if (!caught) return 0;
    cut_words(w, i - 2, i + 1, fmt("NamedIn.Named(%s.Message)", e));
  }
  for (int i = 1; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".ParamName")) return 0;
  if (!nhabits) return 0;
  char *t = with_habits(w->s);
  return strstr(t, "string Named(string m)") ? t : fmt("%s\nstatic class NamedIn{public static string Named(string m){int at=m.LastIndexOf(\"(Parameter '\");if(at<0)return \"\";var name=m.Substring(at+12);return name.Substring(0,name.IndexOf(\"')\"));}}\n", t);
}
static char *enum_fields(Words *w) { /* class Job{public Status Now{get;set;}}: ...=Status.Waiting;, the one that is 0. new Status[3]: three of them */
  nhabits = 0;
  bool clock = false;
  for (int e = 1; e + 1 < w->n; e++) {
    bool time_ = same_word(w, e, "TimeOnly") && !clock;
    if (!time_ && (!same_word(w, e - 1, "enum") || !sign(w, e, 'a'))) continue;
    clock |= time_;
    char *E = word_at(w, e), *Z = time_ ? "MinValue" : none_of(w, e);
    if (!Z) continue;
    for (int k = 1; k + 2 < w->n; k++) {
      if (!same_word(w, k, E) || (k == e && !time_)) continue;
      if (same_word(w, k - 1, "new") && sign(w, k + 1, '[')) {
        int c = closing(w, k + 1, w->n);
        if (c == k + 2 || sign(w, c + 1, '{') || sign(w, c + 1, '[') || find_sign(w, k + 2, c, ',') < c) continue;
        cut_words(w, k - 1, c + 1, fmt("Enumerable.Repeat(%s.%s,%s).ToArray()", E, Z, part(w, k + 2, c)));
        k = c;
        continue;
      }
      if (!sign(w, k + 1, 'a')) continue;
      int a = k;
      while (sign(w, a - 1, '.') && sign(w, a - 2, 'a')) a -= 2;
      int o = opens_at(w, a - 1), h = o;
      if (!sign(w, o, '{')) continue;
      while (h > 0 && !strchr("{};", w->w[h - 1].k)) h--; /* class Job : Base { */
      bool body = false;
      for (int q = h; q < o; q++) body |= in_words(w, q, (const char *const[]){"class", "record", 0});
      int from = header_start(w, a);
      if (!body || word_in(w, from, a, "abstract") || word_in(w, from, a, "required") || word_in(w, from, a, "const") || !strchr("{};a]", w->w[a - 1].k) || in_words(w, a - 1, (const char *const[]){"enum", "class", "struct", "record", "new", 0})) continue;
      bool fixed = word_in(w, from, a, "readonly");
      char *V = fmt("%s.%s", part(w, a, k + 1), Z);
      int n = k + 1, z = closing(w, o, w->n);
      if (sign(w, n + 1, '{') && in_words(w, n + 2, (const char *const[]){"get", "private", "protected", "internal", "init", 0})) {
        int c = closing(w, n + 1, w->n);
        bool own = false, sets = false;
        for (int q = n + 2; q < c; q++) { own |= sign(w, q, '{') || pair(w, q, "=>"); sets |= in_words(w, q, (const char *const[]){"set", "init", 0}); }
        for (int q = o; q < z && !sets; q++) fixed |= same_word(w, q, word_at(w, n)) && sign(w, q + 1, '=') && !pair(w, q + 1, "==") && !pair(w, q + 1, "=>");
        if (own || fixed || sign(w, c + 1, '=')) continue;
        cut_words(w, c + 1, c + 1, fmt("=%s;", V));
        continue;
      }
      if (fixed) continue;
      for (; sign(w, n, 'a') && n < z;) {
        if (!strchr("=,;", w->w[n + 1].k)) break;
        if (!sign(w, n + 1, '=')) cut_words(w, n + 1, n + 1, fmt("=%s", V));
        int t = comma_between(w, n + 1, find_sign(w, n, z, ';'));
        if (!sign(w, t, ',')) break;
        n = t + 1;
      }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *named_map(Words *w) { /* a field that is called map or run: here these are something else */
  static Thrower f[400];
  int nf = functions_of(w, f, 400);
  for (int i = 2; i + 1 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"map", "run", 0}) || !(sign(w, i + 1, ';') || sign(w, i + 1, '=')) || !(sign(w, i - 1, '>') || sign(w, i - 1, 'a')) || same_word(w, i - 1, "return") || !class_around(w, i)) continue;
    int o = opens_at(w, i - 1), cn = class_named(w, class_around(w, i));
    if (cn < 0 || o != find_sign(w, cn, w->n, '{')) continue;
    char *x = word_at(w, i), *now = free_name(w, eq(x, "map") ? "kept" : "runner");
    if (anywhere(w, 0, w->n, eq(x, "map") ? "Map" : "Run")) continue; /* it was called Run, and not every place has its small letter yet */
    int c = closing(w, o, w->n);
    bool clear = true;
    nhabits = 0;
    for (int k = 0; k < w->n && clear; k++) {
      if (k > o && k < c) {
        if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, x)) { char *t = named_anew(word_at(w, k), x, now); if (!eq(t, word_at(w, k))) cut_words(w, k, k + 1, t); continue; }
        if (!same_word(w, k, x)) continue;
        if (of_it(w, k) && !same_word(w, k - 2, "this")) { char *T = guess(w, value_start(w, k - 1), k - 1); if (!T || !eq(no_ask(T), class_around(w, i))) continue; }
        int g = around_it(f, nf, k);
        if (g >= 0 && !of_it(w, k)) { /* a parameter or a variable with the same name */
          bool own = declared_near(w, &f[g], k, x) > 0;
          for (int q = f[g].o; q <= f[g].c && !own; q++) own = same_word(w, q, x);
          if (own) continue;
        }
if (!of_it(w, k) && k != i && sign(w, opens_at(w, k - 1), '(') && strchr("a>]?", w->w[k - 1].k) && strchr(",)=", w->w[k + 1].k) && !in_words(w, k - 1, (const char *const[]){"in", "and", "or", "not", "is", "await", 0})) continue; /* where the parameter is written */
        cut_words(w, k, k + 1, now);
      } else if (same_word(w, k, x) && (of_it(w, k) || (strchr("=:", w->w[k + 1].k) && strchr("({,", w->w[k - 1].k)))) clear = false;
    }
    if (clear) return with_habits(w->s);
  }
  return 0;
}
static char *of_kind(Words *w) { /* all.OfType<Account>(), where Account has kinds of its own: a function that asks each */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "OfType") || !of_it(w, i) || !sign(w, i + 1, '<') || !sign(w, i + 3, '>') || !sign(w, i + 4, '(') || !sign(w, i + 5, ')')) continue;
    int k = class_named(w, word_at(w, i + 2)), a = value_start(w, i - 1);
    char *T = word_at(w, i + 2), *G = a < 0 ? 0 : guess(w, a, i - 1), *E = G ? each_of(no_ask(G)) : 0;
    bool more = false;
    for (int q = 1; q + 2 < w->n; q++) more |= in_words(w, q - 1, (const char *const[]){"class", "record", 0}) && sign(w, q, 'a') && base_of(w, q) == k;
    if (k < 0 || !more || !E || same_word(w, k - 1, "interface")) continue;
    char *F = fmt("Only%s", T), *t;
    bool there = class_named(w, F) >= 0;
    nhabits = 0;
    cut_words(w, a, i + 6, fmt("%s.Picked%s(%s)", F, T, part(w, a, i - 1)));
    t = with_habits(w->s);
    return there ? t : fmt("%s\nstatic class %s{public static List<%s> Picked%s(IEnumerable<%s> all){var some=new List<%s>();foreach(var one in all){if(one is %s it)some.Add(it);}return some;}}\n", t, F, T, T, E, T, T);
  }
  return 0;
}
static char *regex_options(Words *w) { /* Regex.IsMatch(s,"^a",RegexOptions.IgnoreCase): Regex.IsMatch(s,"(?i)^a"). new Regex(p,RegexOptions.IgnoreCase): new Regex("(?i)"+p) */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "RegexOptions") || !strchr(",", w->w[i - 1].k)) continue;
    int o = opens_at(w, i - 1), c = closing(w, o, w->n), p = o + 1;
    if (!sign(w, o, '(') || c >= w->n || o < 1) continue;
    char on[8] = "";
    bool known = true, some = false;
    int k = i;
    for (; k + 2 < w->n && same_word(w, k, "RegexOptions"); k += 4) {
      const char *add = same_word(w, k + 2, "IgnoreCase") ? "i" : same_word(w, k + 2, "Multiline") ? "m" : same_word(w, k + 2, "Singleline") ? "s" : in_words(w, k + 2, (const char *const[]){"Compiled", "CultureInvariant", "None", "ExplicitCapture", 0}) ? "" : 0;
      if (!add || same_word(w, k + 2, "ExplicitCapture")) { known = false; break; }
      if (*add && !strstr(on, add)) strcat(on, add);
      some |= *add != 0;
      if (!sign(w, k + 3, '|')) { k += 3; break; }
    }
    if (!known || !some || k != c) continue;
    if (sign(w, o - 1, 'a') && sign(w, o - 2, '.') && same_word(w, o - 3, "Regex")) p = next_comma(w, o + 1, c) + 1;
    else if (!(same_word(w, o - 1, "Regex") || same_word(w, o - 1, "new"))) continue;
    int e = next_comma(w, p, c);
    bool at = sign(w, p, '@') && sign(w, p + 1, '"') && e == p + 2, plain = sign(w, p, '"') && e == p + 1;
    if (e >= i) continue;
    if (at) cut_words(w, p, e, fmt("@\"(?%s)%s", on, word_at(w, p + 1) + 1));
    else if (plain && w->s[w->w[p].from] == '"') cut_words(w, p, e, fmt("\"(?%s)%s", on, word_at(w, p) + 1));
    else if (plain && has_front(word_at(w, p), "@\"")) cut_words(w, p, e, fmt("@\"(?%s)%s", on, word_at(w, p) + 2));
    else cut_words(w, p, e, value_end(w, p, e) == e ? fmt("\"(?%s)\"+%s", on, part(w, p, e)) : fmt("\"(?%s)\"+(%s)", on, part(w, p, e)));
    cut_words(w, i - 1, c, "");
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *all_arms(Words *w) { /* x switch{[]=>1,[_]=>2}: one more, _=>throw..., where only shapes are asked */
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i + 2, '[')) continue;
    int c = closing(w, i + 1, w->n), last = i + 2;
    if (c >= w->n) continue;
    for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1) last = a;
    if (last >= c || same_word(w, last, "_") || same_word(w, last, "var")) continue;
    nhabits = 0;
    cut_words(w, c - sign(w, c - 1, ','), c, ",_=>throw new InvalidOperationException(\"Non-exhaustive switch expression failed to match its input.\")");
    return with_habits(w->s);
  }
  return 0;
}
static char *counted_and_read(Words *w) { /* l.Add(new T(id++,id*2));: var was_=id;id++;l.Add(new T(was_,id*2)); */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i - 1, 'a') || !(pair(w, i, "++") || pair(w, i, "--")) || !strchr(",)", w->w[i + 2].k) || of_it(w, i - 1) || !strchr("(,", w->w[i - 2].k)) continue;
    int s = its_statement(w, i), at = i - 1;
    if (s < 0 || s >= at || in_words(w, s, (const char *const[]){"for", "foreach", "while", "else", "do", "case", "using", "lock", "switch", 0})) continue;
    if (same_word(w, s, "if") && i > closing(w, s + 1, w->n)) continue;
    int z = statement_end(w, s, w->n), over = same_word(w, s, "if") ? closing(w, s + 1, w->n) : z;
    char *x = word_at(w, at);
    bool again = false;
    for (int k = i + 2; k < over; k++) again |= (same_word(w, k, x) && !of_it(w, k)) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, x));
    if (!again || !before_plain(w, s, at)) continue;
    for (int k = s; k < at; k++) if (same_word(w, k, x) && sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "await", 0})) again = false;
    if (!again) continue;
    bool bare = bare_place(w, s);
    char *was = free_name(w, "was_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;%s%s;", bare ? "{" : "", was, x, x, slice(w->s, w->w[i].from, w->w[i + 1].to)));
    cut_words(w, at, i + 2, was);
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static const char clock_1[] = "\nstruct TimeOfClock:IComparable<TimeOfClock>{public long Ticks{get;}public TimeOfClock(long ticks){Ticks=ticks;}"
  "public static TimeOfClock At(int h,int m,int s,int ms){if(h<0||h>23||m<0||m>59||s<0||s>59||ms<0||ms>999)throw new ArgumentOutOfRangeException(\"Hour, Minute, and Second parameters describe an un-representable DateTime.\");return new TimeOfClock(((h*60L+m)*60+s)*10000000+ms*10000L);}"
  "public int Hour=>(int)(Ticks/36000000000L);public int Minute=>(int)(Ticks/600000000L%60);public int Second=>(int)(Ticks/10000000L%60);public int Millisecond=>(int)(Ticks/10000L%1000);"
  "public int CompareTo(TimeOfClock o)=>Ticks.CompareTo(o.Ticks);public static bool operator<(TimeOfClock a,TimeOfClock b)=>a.Ticks<b.Ticks;public static bool operator>(TimeOfClock a,TimeOfClock b)=>a.Ticks>b.Ticks;"
  "public static bool operator<=(TimeOfClock a,TimeOfClock b)=>a.Ticks<=b.Ticks;public static bool operator>=(TimeOfClock a,TimeOfClock b)=>a.Ticks>=b.Ticks;"
  "public static TimeOfClock Turned(long t){t=t%864000000000L;return new TimeOfClock(t<0?t+864000000000L:t);}"
  "public TimeOfClock AddMinutes(double m){return Turned(Ticks+(long)(m*600000000.0));}public TimeOfClock AddHours(double h){return Turned(Ticks+(long)(h*36000000000.0));}"
  "public bool IsBetween(TimeOfClock a,TimeOfClock b){return a.Ticks<=b.Ticks?Ticks>=a.Ticks&&Ticks<b.Ticks:Ticks>=a.Ticks||Ticks<b.Ticks;}"
  "public string Written(string how){string s=\"\";int i=0;while(i<how.Length){char c=how[i];if(c=='\\\\'&&i+1<how.Length){s+=how[i+1];i+=2;continue;}if(c=='\\''){i++;while(i<how.Length&&how[i]!='\\''){s+=how[i];i++;}i++;continue;}int n=1;while(i+n<how.Length&&how[i+n]==c)n++;int h=c=='h'?(Hour+11)%12+1:Hour;"
  "if(c=='H'||c=='h')s+=n>1?h.ToString(\"D2\"):h.ToString();else if(c=='m')s+=n>1?Minute.ToString(\"D2\"):Minute.ToString();else if(c=='s')s+=n>1?Second.ToString(\"D2\"):Second.ToString();"
  "else if(c=='f')s+=(Ticks%10000000L).ToString(\"D7\").Substring(0,n);else if(c=='t')s+=(Hour<12?\"AM\":\"PM\").Substring(0,n>1?2:1);else for(int k=0;k<n;k++)s+=c;i+=n;}return s;}"
  "public override string ToString()=>$\"{Hour:D2}:{Minute:D2}\";"
  "static long Taken(string s){var p=s.Trim().Split(':');if(p.Length<2||p.Length>3)return -1;int[] n=new int[3];for(int i=0;i<p.Length;i++){if(p[i].Length<1||p[i].Length>2)return -1;foreach(char c in p[i]){if(c<'0'||c>'9')return -1;n[i]=n[i]*10+(c-'0');}}"
  "return n[0]>23||n[1]>59||n[2]>59?-1:((n[0]*60L+n[1])*60+n[2])*10000000;}"
  "public static TimeOfClock Parse(string s){long t=Taken(s);if(t<0)throw new FormatException($\"String '{s}' was not recognized as a valid TimeOnly.\");return new TimeOfClock(t);}",
  clock_2[] = "public static bool TryParse(string s,out TimeOfClock t){long n=s==null?-1:Taken(s);t=new TimeOfClock(n<0?0:n);return n>=0;}",
  clock_3[] = "public static TimeSpan operator-(TimeOfClock a,TimeOfClock b)=>new TimeSpan((a.Ticks-b.Ticks+864000000000L)%864000000000L);public TimeSpan ToTimeSpan(){return new TimeSpan(Ticks);}public TimeOfClock Add(TimeSpan t){return Turned(Ticks+t.Ticks);}";
static char *no_clock(Words *w) { /* TimeOnly: a class that says what it does */
  if (class_named(w, "TimeOnly") >= 0 || class_named(w, "TimeOfClock") >= 0) return 0;
  bool there = false, days = false, span = false;
  for (int i = 0; i < w->n; i++) {
    there |= same_word(w, i, "TimeOnly");
    if (same_word(w, i, "new") && sign(w, i + 1, '(')) return 0; /* another step says of what first */
    days |= in_words(w, i, (const char *const[]){"DateTime", "DateOnly", 0});
    span |= in_words(w, i, (const char *const[]){"TimeSpan", "TotalMinutes", "TotalHours", "TotalSeconds", "ToTimeSpan", 0});
    span |= sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".Total");
  }
  if (!there) return 0;
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && !days) { /* the other step does it where there are dates too */
      char *x = dated(word_at(w, i));
      if (x) cut_words(w, i, i + 1, *x == '$' ? x : fmt("$%s", x));
      continue;
    }
    if (same_word(w, i, "ToString") && of_it(w, i) && sign(w, i + 1, '(') && !days) {
      int c = closing(w, i + 1, w->n), e = next_comma(w, i + 2, c);
      if (e <= i + 2 || !date_format(w, i + 2, e)) continue;
      cut_words(w, i, i + 1, "Written");
      if (e < c) cut_words(w, e, c, "");
      continue;
    }
    if (!same_word(w, i, "TimeOnly")) continue;
    if (same_word(w, i - 1, "new") && sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n), many = 0;
      for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1) many++;
      if (many > 4) return 0;
      if (many < 2) { cut_words(w, i, i + 1, "TimeOfClock"); if (!many) cut_words(w, c, c, "0"); continue; }
      cut_words(w, i - 1, i + 1, "TimeOfClock.At");
      if (many < 4) cut_words(w, c, c, many == 2 ? ",0,0" : ",0");
      continue;
    }
    if (sign(w, i + 1, '.')) {
      if (same_word(w, i + 2, "MinValue") || same_word(w, i + 2, "MaxValue")) { cut_words(w, i, i + 3, same_word(w, i + 2, "MinValue") ? "new TimeOfClock(0)" : "new TimeOfClock(863999999999)"); i += 2; continue; }
      if (same_word(w, i + 2, "FromDateTime") && sign(w, i + 3, '(')) { cut_words(w, i, i + 4, "new TimeOfClock(("); cut_words(w, closing(w, i + 3, w->n), closing(w, i + 3, w->n), ").TimeOfDay.Ticks"); i += 3; continue; }
      if (same_word(w, i + 2, "FromTimeSpan") && sign(w, i + 3, '(')) { cut_words(w, i, i + 4, "new TimeOfClock(("); cut_words(w, closing(w, i + 3, w->n), closing(w, i + 3, w->n), ").Ticks"); i += 3; continue; }
      if (!in_words(w, i + 2, (const char *const[]){"Parse", "TryParse", 0})) return 0;
    }
    cut_words(w, i, i + 1, "TimeOfClock");
  }
  bool tries = anywhere(w, 0, w->n, "TryParse");
  return fmt("%s%s%s%s}\n", with_habits(w->s), clock_1, tries ? clock_2 : "", span ? clock_3 : "");
}
static char *new_of_path(Words *w) { /* s.To=new(22,0): s.To=new TimeOnly(22,0) */
  nhabits = 0;
  for (int i = 3; i + 1 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !sign(w, i - 1, '=') || strchr("=!<>+-*/%&|^", w->w[i - 2].k)) continue;
    int a = value_start(w, i - 1);
    if (a < 1 || !strchr(";{})", w->w[a - 1].k) || !(sign(w, i - 2, ']') || of_it(w, i - 2) || a == i - 2)) continue;
    char *T = guess(w, a, i - 1);
    if (T && !eq(T, "var") && isupper((unsigned char)*T)) cut_words(w, i, i + 1, fmt("new %s", no_ask(T)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *as_face(Words *w, char *G, const char *front) { /* class Show:IVisitor<string>: what is in the < > there */
  if (!G) return 0;
  G = no_ask(G);
  size_t n = strlen(front);
  if (!strncmp(G, front, n) && G[strlen(G) - 1] == '>') return slice(G, (int)n, (int)strlen(G) - 1);
  for (int deep = 0, k = class_named(w, G); k >= 0 && deep < 6; deep++) {
    int o = find_sign(w, k, w->n, '{');
    char *h = close_up(part(w, k, o < w->n ? o : k + 1)), *at = strstr(h, front);
    if (at && at > h && strchr(":,", at[-1])) { int d = 1, e = 0; char *x = at + n; for (; x[e] && d; e++) d += (x[e] == '<') - (x[e] == '>'); return d ? 0 : slice(x, 0, e - 1); }
    k = base_of(w, k);
  }
  return 0;
}
static char *general_ways(Words *w) { /* abstract T Accept<T>(IVisitor<T> v);: AcceptString and AcceptDouble, one for each T that somebody asks for */
  typedef struct { int from, end, name, param; } Way_;
  for (int i = 2; i + 5 < w->n; i++) {
    if (!sign(w, i, 'a') || !sign(w, i + 1, '<') || !sign(w, i + 2, 'a') || !sign(w, i + 3, '>') || !sign(w, i + 4, '(') || of_it(w, i) || !(sign(w, i - 1, 'a') || shuts_type(w, i - 1)) || same_word(w, i - 1, "new")) continue;
    char *M = word_at(w, i), *front = 0, *types[12];
    Way_ d[80];
    int n = 0, nt = 0, nth = 0;
    bool many = false, well = true;
    for (int k = i; k + 5 < w->n && well; k++) {
      if (!same_word(w, k, M) || of_it(w, k) || !sign(w, k + 1, '<') || !sign(w, k + 3, '>') || !sign(w, k + 4, '(') || !(sign(w, k - 1, 'a') || shuts_type(w, k - 1))) continue;
      int c = closing(w, k + 4, w->n), h = header_start(w, k);
      if (n == 80 || c >= w->n) { well = false; break; }
      many |= word_in(w, h, k, "abstract") || word_in(w, h, k, "virtual") || word_in(w, h, k, "override") || sign(w, c + 1, ';');
      int e = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) + 1 : find_sign(w, c, w->n, ';') + 1, p = 0, at = 0;
      for (int a = k + 5; a < c; a = comma_between(w, a, c) + 1, at++) {
        int z = comma_between(w, a, c);
        if (!anywhere(w, a, z, word_at(w, k + 2)) || !sign(w, z - 1, 'a') || !sign(w, a + 1, '<') || !same_word(w, a + 2, word_at(w, k + 2)) || !sign(w, a + 3, '>') || a + 5 != z) continue;
        if (!front) { front = fmt("%s<", word_at(w, a)); nth = at; }
        if (nth == at) p = z - 1;
      }
      if (!p) well = false;
      d[n++] = (Way_){h, e, k, p};
    }
    if (!many || !well || n < 2 || !front) continue;
    nhabits = 0;
    char **now = calloc((size_t)w->n, sizeof *now); /* what a word is instead */
    for (int k = 1; k + 1 < w->n && well; k++) {
      int in = -1;
      for (int q = 0; q < n; q++) if (k >= d[q].from && k < d[q].end) in = q;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt(".%s(", M))) { /* $"-{e.Accept(this)}" */
        char *x = word_at(w, k), *at, *key = fmt(".%s(", M);
        Buf b = {0};
        put(&b, "");
        while ((at = strstr(x, key)) && well) {
          int z = (int)strlen(key), deep = 1, a = z;
          for (; at[z] && deep; z++) deep += (at[z] == '(') - (at[z] == ')');
          char *arg = slice(at, a, z - 1), *T = strchr(arg, ',') ? 0 : as_face(w, eq(arg, "this") ? class_around(w, k) : guess_text(w, k, arg), front);
          if (in >= 0 || !T) { well = false; break; }
          int q = 0;
          while (q < nt && !eq(types[q], T)) q++;
          if (q == nt) { if (nt == 12) { well = false; break; } types[nt++] = T; }
          Words t = words_of(fmt("%s", T));
          put(&b, fmt("%s.%s%s(", slice(x, 0, (int)(at - x)), M, type_as_name(&t, 0, t.n)));
          x = at + a;
        }
        put(&b, x);
        now[k] = b.p;
        continue;
      }
      if (!same_word(w, k, M) || !of_it(w, k)) continue;
      int o = k + 1;
      char *T = 0;
      if (sign(w, o, '<')) { o = whole_type(w, k, w->n); T = close_up(part(w, k + 2, o - 1)); }
      if (!sign(w, o, '(')) { well = false; break; }
      int c = closing(w, o, w->n), a = nth_argument(w, o, c, nth), z = next_comma(w, a, c);
      if (in >= 0 && z == a + 1 && same_word(w, a, word_at(w, d[in].param))) { now[k] = "\1"; if (o > k + 1) for (int q = k + 1; q < o; q++) now[q] = ""; continue; }
      if (!T) T = as_face(w, z == a + 1 && same_word(w, a, "this") ? class_around(w, k) : guess(w, a, z), front);
      if (!T) { well = false; break; }
      int q = 0;
      while (q < nt && !eq(types[q], T)) q++;
      if (q == nt) { if (nt == 12) { well = false; break; } types[nt++] = T; }
      Words t = words_of(fmt("%s", T));
      now[k] = fmt("%s%s", M, type_as_name(&t, 0, t.n));
      for (int x = k + 1; x < o; x++) now[x] = "";
    }
    if (!well || !nt) continue;
    for (int q = 0; q < n; q++) {
      Buf all = {0};
      put(&all, "");
      char *T = word_at(w, d[q].name + 2);
      for (int t = 0; t < nt; t++) {
        Words tw = words_of(fmt("%s", types[t]));
        char *N = fmt("%s%s", M, type_as_name(&tw, 0, tw.n));
        for (int k = d[q].from; k < d[q].end; k++) {
          if (k > d[q].from) put(&all, slice(w->s, w->w[k - 1].to, w->w[k].from));
          if (k == d[q].name) { put(&all, N); k += 3; continue; }
          put(&all, now[k] ? *now[k] == '\1' ? N : now[k] : same_word(w, k, T) && !of_it(w, k) ? types[t] : word_at(w, k));
        }
        put(&all, "\n");
      }
      cut_words(w, d[q].from, d[q].end, all.p);
    }
    for (int k = 0; k < w->n; k++) {
      bool in = false;
      for (int q = 0; q < n; q++) in |= k >= d[q].from && k < d[q].end;
      if (!in && now[k]) cut_words(w, k, k + 1, now[k]);
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *faced_records(Words *w) { /* record Circle(double R):IShape{...}: a class, that has its ToString already */
  static Class_ c[200];
  int n = classes_of(w, c, 200);
  for (int k = 0; k < n; k++) if (c[k].record && faced(w, c[k].base)) return no_records(w, c, n);
  return 0;
}
static char *with_of_new(Words *w) { /* var c=Load(p) with{N=1}: var made_=Load(p);var c=made_ with{N=1} */
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "with") || !sign(w, i + 1, '{') || !strchr(")", w->w[i - 1].k)) continue;
    int a = value_start(w, i), s = a < 1 ? -1 : its_statement(w, a);
    if (same_word(w, a - 1, "new")) a--;
    if (s < 0 || a <= s || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "do", "case", "using", "lock", 0}) || !before_plain(w, s, a)) continue;
    int z = statement_end(w, s, w->n);
    bool bare = bare_place(w, s);
    char *x = free_name(w, "made_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, a, i)));
    cut_words(w, a, i, fmt("%s ", x));
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static bool hard_of(Words *w, int a, int b, const char *g) { /* g.Average(x=>x.N), g.MaxBy(...): what a loop over the groups can do and a list of them cannot */
  static const char *const hard[] = {"Average", "MinBy", "MaxBy", "OrderBy", "OrderByDescending", "Distinct", "DistinctBy", 0};
  for (int k = a; k < b; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') for (int q = 0; hard[q]; q++) if (strstr(word_at(w, k), fmt("%s.%s(", g, hard[q])) || (q == 0 && strstr(word_at(w, k), fmt("%s.Select(", g)) && strstr(word_at(w, k), ".Average("))) return true;
    if (same_word(w, k, g) && !of_it(w, k) && sign(w, k + 1, '.') && (in_words(w, k + 2, hard) || (same_word(w, k + 2, "Select") && anywhere(w, k, b, "Average"))) && sign(w, k + 3, '(')) return true;
  }
  return false;
}
static char *rows_of_groups(Words *w) { /* var r=xs.GroupBy(x=>x.D).Select(g=>$"{g.Key} {g.Average(x=>x.S)}");: var rows=new List<string>();foreach(var g in xs.GroupBy(x=>x.D))rows.Add(...);var r=rows; */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), b = i + 5;
    if (c >= w->n || a < 1 || !anywhere(w, a, i, "GroupBy") || sign(w, b, '{') || !hard_of(w, b, c, word_at(w, i + 2))) continue;
    int s = its_statement(w, a);
    if (s < 0 || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "else", "do", "case", "using", "lock", 0}) || !before_plain(w, s, a)) continue;
    char *T = sign(w, b, '"') && c == b + 1 ? "string" : same_word(w, b, "new") && sign(w, b + 1, 'a') && sign(w, b + 2, '(') && closing(w, b + 2, w->n) == c - 1 ? word_at(w, b + 1) : guess(w, b, c);
    if (!T) continue;
    char *rows = free_name(w, "rows");
    nhabits = 0;
    char *G = word_at(w, i + 2), *B = part(w, b, c), *before = ""; /* g.MaxBy(e=>e.S)!.N: a line of its own */
    if (!(sign(w, b, '"') && c == b + 1)) {
      Buf now = {0}, lines = {0};
      put(&now, ""); put(&lines, "");
      int at = b;
      for (int k = b; k < c; k++) {
        if (!same_word(w, k, G) || of_it(w, k) || !sign(w, k + 1, '.') || !in_words(w, k + 2, (const char *const[]){"MinBy", "MaxBy", "OrderBy", "OrderByDescending", 0}) || !sign(w, k + 3, '(')) continue;
        int e = closing(w, k + 3, w->n) + 1;
        while (sign(w, e, '.') && in_words(w, e + 1, (const char *const[]){"ThenBy", "ThenByDescending", "First", "Last", 0}) && sign(w, e + 2, '(')) e = closing(w, e + 2, w->n) + 1;
        if (!in_words(w, k + 2, (const char *const[]){"MinBy", "MaxBy", 0}) && !(sign(w, e - 1, ')') && in_words(w, e - 3, (const char *const[]){"First", "Last", 0}))) continue;
        char *x = free_name(w, fmt("top%d_", k - b));
        put(&lines, fmt("var %s=%s;", x, part(w, k, e)));
        put(&now, slice(w->s, at > b ? w->w[at - 1].to : w->w[at].from, w->w[k].from));
        put(&now, x);
        at = e;
        k = e - 1;
      }
      if (at > b) { put(&now, slice(w->s, w->w[at - 1].to, w->w[c - 1].to)); B = now.p; before = lines.p; if (at < c) {} }
    }
    cut_words(w, s, s, fmt("var %s=new List<%s>();foreach(var %s in %s){%s%s.Add(%s);}", rows, T, word_at(w, i + 2), part(w, a, i - 1), before, rows, B));
    cut_words(w, a, c + 1, rows);
    return with_habits(w->s);
  }
  return 0;
}
static char *each_said(Words *w) { /* xs.ForEach(Console.WriteLine): xs.ForEach(each_=>Console.WriteLine(each_)) */
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "ForEach") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a')) continue;
    int c = closing(w, i + 1, w->n);
    if (c >= w->n || path_end(w, i + 2) != c - 1 || !isupper((unsigned char)*word_at(w, c - 1))) continue;
    char *x = free_name(w, "each_");
    cut_words(w, i + 2, i + 2, fmt("%s=>", x));
    cut_words(w, c, c, fmt("(%s)", x));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *asked_or(Words *w) { /* (p.N,p.D?.Count??7): (p.N,(p.D!=null?p.D.Count:7)), where it is a number: that is never null */
  for (int i = 2; i + 4 < w->n; i++) { /* new P("z").D?.Count??3: a name for it first */
    if (!sign(w, i, '?') || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a')) continue;
    int a = value_start(w, i), z = i + 3, s = a < 2 ? -1 : its_statement(w, i);
    if (s >= 0 && same_word(w, a - 1, "new")) a--;
    if (s < 0 || a <= s + 2 || plain_path(w, a, i) || !strchr("(,:", w->w[a - 1].k) || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", "if", 0}) || !before_plain(w, s, a)) continue;
    if (sign(w, z, '(')) z = closing(w, z, w->n) + 1;
    if (z + 2 >= w->n || !pair(w, z, "??") || !guess(w, a, i)) continue;
    char *x = free_name(w, "asked_");
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s;", x, part(w, a, i)));
    cut_words(w, a, i, x);
    return with_habits(w->s);
  }
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!sign(w, i, '?') || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a') || !strchr("a]", w->w[i - 1].k)) continue;
    int a = path_start(w, i), z = i + 3;
    if (a >= i || a < 1 || !strchr("(,:=", w->w[a - 1].k) || !plain_path(w, a, i)) continue;
    if (sign(w, a - 1, '=') && !pair(w, a - 2, "=>")) continue;
    if (sign(w, z, '(')) z = closing(w, z, w->n) + 1;
    if (z + 2 >= w->n || !pair(w, z, "??") || sign(w, z + 2, '=')) continue;
    int e = value_end(w, z + 2, w->n);
    while (e + 1 < w->n && strchr("*/%+-", w->w[e].k) && w->w[e].k) { int n = value_end(w, e + 1, w->n); if (n <= e + 1) break; e = n; }
    if (e <= z + 2 || !strchr("),;}", w->w[e].k)) continue;
    char *P = part(w, a, i), *V = fmt("%s.%s", P, part(w, i + 2, z)), *T = guess_text(w, i, V);
    if (!T || !(number_rank(T) || eq(T, "bool") || eq(T, "decimal") || eq(T, "Decimal") || eq(T, "char"))) continue;
    cut_words(w, a, e, fmt("(%s!=null?%s:%s)", P, V, part(w, z + 2, e)));
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *kinds_named(Words *w) { /* class Ok{...}  record Err(string Message): these two are of Result here */
  static const char *const names[][2] = {{"Err", "ErrOf"}, {"Ok", "OkOf"}};
  for (int i = 1; i + 1 < w->n; i++) for (int q = 0; q < 2; q++) if (same_word(w, i, names[q][0]) && in_words(w, i - 1, (const char *const[]){"class", "record", "struct", 0})) {
    char *to = free_name(w, (char *)names[q][1]), *t = 0;
    if (strstr(w->s, fmt("ToString()=>$\"%s {{", names[q][0])) == 0 && same_word(w, i - 1, "record")) { /* it is shown with its own name */
      Shown_ all[100];
      int o = sign(w, i + 1, '(') ? closing(w, i + 1, w->n) + 1 : i + 1, n;
      while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1;
      if (o >= w->n || (sign(w, o, '{') && anywhere(w, o, closing(w, o, w->n), "ToString"))) { t = w->s; goto named; }
      if ((n = record_shows(w, i, all, 0, 0)) < 0) return 0;
      Buf b = {0};
      put(&b, "");
      for (int k = 0; k < n; k++) { char *as_ = type_shown(w, all[k].type); put(&b, as_ ? fmt("%s%s = %s", k ? ", " : "", all[k].name, as_) : fmt("%s%s = {%s}", k ? ", " : "", all[k].name, all[k].name)); }
      char *say = n ? fmt("public override string ToString()=>$\"%s {{ %s }}\";", names[q][0], b.p) : fmt("public override string ToString()=>\"%s { }\";", names[q][0]);
      nhabits = 0;
      if (sign(w, o, ';')) cut_words(w, o, o + 1, fmt("{%s}", say)); else cut_words(w, o + 1, o + 1, say);
      return with_habits(w->s);
    }
  named:
    (void)t;
    nhabits = 0;
    for (int k = 0; k < w->n; k++) if (same_word(w, k, names[q][0]) && (!of_it(w, k) || class_named(w, word_at(w, k - 2)) >= 0) && !sign(w, k + 1, '=')) cut_words(w, k, k + 1, to);
    return with_habits(w->s);
  }
  return 0;
}
static bool has_key(Words *w, const char *g) { /* g.Key somewhere: it is a group */
  char *key = fmt("%s.Key", g);
  for (int k = 0; k + 5 < w->n; k++) if (same_word(w, k, "foreach") && sign(w, k + 1, '(') && same_word(w, k + 3, g) && same_word(w, k + 4, "in") && anywhere(w, k + 5, closing(w, k + 1, w->n), "GroupBy") && !anywhere(w, k + 5, closing(w, k + 1, w->n), "Select")) return true;
  for (int k = 0; k + 2 < w->n; k++) if ((same_word(w, k, g) && sign(w, k + 1, '.') && same_word(w, k + 2, "Key")) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), key))) return true;
  return false;
}
static char *average_of_group(Words *w) { /* g.Average(e=>e.S): g.Select(e=>e.S).Average(), in a $"" too */
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".Average(")) {
      char *x = word_at(w, i), *at;
      Buf b = {0};
      bool any = false;
      put(&b, "");
      while ((at = strstr(x, ".Average("))) {
        int from = (int)(at - x), z = 9, d = 1;
        while (from > 0 && name_sign(x[from - 1])) from--;
        char *g = slice(x, from, (int)(at - x));
        for (; at[z] && d; z++) d += (at[z] == '(') - (at[z] == ')');
        char *in = slice(at, 9, z - 1);
        bool group = *g && !(from > 0 && x[from - 1] == '.') && strstr(in, "=>") && has_key(w, g);
        put(&b, slice(x, 0, (int)(at - x)));
        put(&b, group ? fmt(".Select(%s).Average()", in) : slice(at, 0, z));
        any |= group;
        x = at + z;
      }
      put(&b, x);
      if (any) cut_words(w, i, i + 1, b.p);
      continue;
    }
    if (sign(w, i, 'a') && !of_it(w, i) && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"MinBy", "MaxBy", 0}) && sign(w, i + 3, '(') && pair(w, i + 5, "=>") && has_key(w, word_at(w, i))) { /* g.MaxBy(e=>e.S) of a group, that has one always */
      int c = closing(w, i + 3, w->n);
      cut_words(w, i + 2, i + 3, same_word(w, i + 2, "MinBy") ? "OrderBy" : "OrderByDescending");
      cut_words(w, c + 1, c + 1 + sign(w, c + 1, '!'), ".First()");
      continue;
    }
    if (!sign(w, i, 'a') || of_it(w, i) || !sign(w, i + 1, '.') || !same_word(w, i + 2, "Average") || !sign(w, i + 3, '(') || !pair(w, i + 5, "=>") || !has_key(w, word_at(w, i))) continue;
    int c = closing(w, i + 3, w->n);
    cut_words(w, i + 2, i + 3, "Select");
    cut_words(w, c + 1, c + 1, ".Average()");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *renamed_in(Words *w, const char *C, const char *N, const char *to) { /* only the N of class C. 0: it is not clear who is called */
  nhabits = 0;
  for (int k = 1; k + 1 < w->n; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), N)) return 0;
    if (!same_word(w, k, N) || !sign(w, k + 1, '(')) continue;
    if (of_it(w, k) && !same_word(w, k - 2, "this") && !same_word(w, k - 2, "base")) {
      char *T = value_start(w, k - 1) < 0 ? 0 : guess(w, value_start(w, k - 1), k - 1);
      if (!T) return 0;
      if (eq(no_ask(T), C)) cut_words(w, k, k + 1, fmt("%s", to));
    } else if (class_around(w, k) && eq(class_around(w, k), C)) cut_words(w, k, k + 1, fmt("%s", to));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *outs_of_two(Words *w) { /* two classes with a TryTake(out T x), and each T is another: TryTake and TryTake2 */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) {
    if (f[i].maker || f[j].maker || !same_word(w, f[i].name, word_at(w, f[j].name)) || !anywhere(w, f[i].o, f[i].c, "out") || !anywhere(w, f[j].o, f[j].c, "out")) continue;
    char *A = class_around(w, f[i].name), *B = class_around(w, f[j].name), *N = word_at(w, f[i].name);
    if (!A || !B || eq(A, B) || eq(part(w, f[i].o, f[i].c), part(w, f[j].o, f[j].c))) continue;
    if (eq(N, "TryParse")) continue; /* own_try_parse */
    int a = class_named(w, A), b = class_named(w, B);
    if (a < 0 || b < 0 || !sign(w, a + 1, '{') || !sign(w, b + 1, '{')) continue; /* one can stand for the other */
    char *t = renamed_in(w, A, N, free_name(w, fmt("%sOf%s", N, A)));
    if (t) return t;
  }
  return 0;
}
static char *own_remove(Words *w) { /* class Repo{public bool Remove(int id)...}: Remove means something else of a list */
  static const char *const both[] = {"Pop", "Peek", "Dequeue", 0};
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "Remove") && !of_it(w, i) && sign(w, i + 1, '(') && same_word(w, i - 1, "bool") && class_around(w, i)) return called_anew(w, "Remove", free_name(w, "RemoveOf"));
    if (!in_words(w, i, both) || of_it(w, i) || !sign(w, i + 1, '(') || !declared_here(w, i) || !class_around(w, i)) continue;
    bool list = false; /* double Pop()=>stack.Count>0?stack.Pop():throw...; */
    for (int k = 2; k + 1 < w->n && !list; k++) if (same_word(w, k, word_at(w, i)) && of_it(w, k) && sign(w, k + 1, '(') && value_start(w, k - 1) >= 0) { char *T = guess(w, value_start(w, k - 1), k - 1); list = T && (has_front(T, "Stack<") || has_front(T, "Queue<")); }
    if (list) return called_anew(w, word_at(w, i), free_name(w, fmt("%sOf", word_at(w, i))));
  }
  return 0;
}
static char *pair_in_pair(Words *w) { /* foreach(var (k,(a,b)) in m){...}: foreach(var (k,both_) in m){var (a,b)=both_;...} */
  for (int i = 0; i + 8 < w->n; i++) { /* foreach(var (k,v) in m.OrderBy(x=>x.Key)){var (a,b)=v;...} of a table */
    if (!same_word(w, i, "foreach") || !same_word(w, i + 2, "var") || !sign(w, i + 3, '(') || !sign(w, i + 5, ',') || !sign(w, i + 7, ')') || !same_word(w, i + 8, "in")) continue;
    int z = closing(w, i + 1, w->n), end = statement_end(w, z + 1, w->n);
    char *K = word_at(w, i + 4), *V = word_at(w, i + 6), *T = 0;
    bool apart = false;
    for (int k = z; k + 2 < end; k++) apart |= sign(w, k, ')') && sign(w, k + 1, '=') && same_word(w, k + 2, V) && sign(w, k + 3, ';');
    if (!apart || plain_path(w, i + 9, z) || !sign(w, z + 1, '{')) continue;
    T = guess(w, i + 9, z);
    if (!T || !strstr(T, "KeyValuePair<")) continue;
    char *one = free_name(w, "pair_");
    nhabits = 0;
    cut_words(w, i + 3, i + 8, one);
    cut_words(w, z + 2, z + 2, fmt("%s%s", eq(K, "_") ? "" : fmt("var %s=%s.Key;", K, one), eq(V, "_") ? "" : fmt("var %s=%s.Value;", V, one)));
    return with_habits(w->s);
  }
  for (int i = 0; i + 5 < w->n; i++) {
    if (!same_word(w, i, "var") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), o = -1;
    for (int k = i + 2; k < c && o < 0; k++) if (sign(w, k, '(')) o = k;
    if (o < 0 || c + 1 >= w->n || (sign(w, o - 1, 'a'))) continue;
    int e = closing(w, o, w->n);
    if (sign(w, c + 1, '=') && sign(w, c + 2, '(') && sign(w, closing(w, c + 2, w->n) + 1, ';')) { /* var (p,(q,r))=(1,(2,3)): var (p,q,r)=(1,2,3) */
      int r = closing(w, c + 2, w->n), from = c + 3, m = 0, m2 = 0;
      for (int z = i + 2; (z = next_comma(w, z, o)) < o; z++) from = next_comma(w, from, r) + 1;
      if (from < r && sign(w, from, '(') && closing(w, from, w->n) + 1 == next_comma(w, from, r)) {
        int r2 = closing(w, from, w->n);
        for (int z = o + 1; (z = next_comma(w, z, e)) < e; z++) m++;
        for (int z = from + 1; (z = next_comma(w, z, r2)) < r2; z++) m2++;
        if (m == m2 && m) { nhabits = 0; cut_words(w, o, o + 1, ""); cut_words(w, e, e + 1, ""); cut_words(w, from, from + 1, ""); cut_words(w, r2, r2 + 1, ""); return with_habits(w->s); }
      }
    }
    char *both = free_name(w, "both_"), *more = fmt("var %s=%s;", part(w, o, e + 1), both);
    nhabits = 0;
    cut_words(w, o, e + 1, both);
    if (same_word(w, c + 1, "in") && sign(w, i - 1, '(') && same_word(w, i - 2, "foreach")) {
      int z = closing(w, i - 1, w->n), end = statement_end(w, z + 1, w->n);
      if (sign(w, z + 1, '{')) cut_words(w, z + 2, z + 2, more);
      else { cut_words(w, z + 1, z + 1, fmt("{%s", more)); cut_words(w, end, end, "}"); }
    } else if (sign(w, c + 1, '=')) {
      int end = statement_end(w, i, w->n);
      if (bare_place(w, i)) continue;
      cut_words(w, end, end, more);
    } else continue;
    return with_habits(w->s);
  }
  return 0;
}
static char *groups_named(Words *w) { /* var by=ws.GroupBy(x=>x.D);foreach(var g in by.OrderBy(g=>g.Key))...: the groups stand where they are used */
  static const char *const calls[] = {"GroupBy", "ToLookup", "Where", "Select", "Distinct", "OrderBy", "ToList", "ToArray", "Split", "Trim", "ToLower", "ToUpper", "ToLowerInvariant", "ToUpperInvariant", "AsEnumerable", 0};
  for (int i = 3; i + 4 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"GroupBy", "ToLookup", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = a - 3;
    if (c + 1 >= w->n || !sign(w, c + 1, ';') || s < 1 || !same_word(w, s, "var") || !sign(w, s + 1, 'a') || !sign(w, s + 2, '=') || !strchr("{};", w->w[s - 1].k)) continue;
    char *X = word_at(w, s + 1), *V = part(w, a, c + 1);
    bool well = true, look = same_word(w, i, "ToLookup");
    for (int k = a; k < c && well; k++) if (sign(w, k + 1, '(') && sign(w, k, 'a')) well = in_words(w, k, calls);
    int end = s, d = 0, uses = 0;
    for (; end < w->n; end++) { if (sign(w, end, '{')) d++; if (sign(w, end, '}') && d-- == 0) break; }
    nhabits = 0;
    for (int k = c + 1; k < end && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, X)) { if (strpbrk(V, "\"'") || (look && (strstr(word_at(w, k), fmt("%s[", X)) || strstr(word_at(w, k), fmt("%s.Con", X)) || strstr(word_at(w, k), fmt("%s.Count", X))))) well = false; else { char *t = named_anew(word_at(w, k), X, look ? fmt("%s.GroupBy%s", part(w, a, i - 1), part(w, i + 1, c + 1)) : V); if (!eq(t, word_at(w, k))) { if (strstr(t, fmt("%s[", V))) well = false; cut_words(w, k, k + 1, t); uses++; } } continue; }
      if (sign(w, a, 'a') && same_word(w, k, word_at(w, a)) && !of_it(w, k)) { if (sign(w, k + 1, '=') || (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Add", "Remove", "Clear", "RemoveAt", "RemoveAll", "Insert", "AddRange", "Sort", "Reverse", 0}))) well = false; }
      if (!same_word(w, k, X) || of_it(w, k)) continue;
      if (!(sign(w, k + 1, '.') || (sign(w, k + 1, ')') && same_word(w, k - 1, "in"))) || (look && same_word(w, k + 2, "Contains"))) { well = false; break; }
      if (same_word(w, k + 2, "Select") && look) {}
      cut_words(w, k, k + 1, look ? fmt("%s.GroupBy%s", part(w, a, i - 1), part(w, i + 1, c + 1)) : V);
      uses++;
    }
    if (!well || !uses) continue;
    cut_words(w, s, c + 2, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *ignoring_case(Words *w) { /* new Dictionary<string,int>(StringComparer.OrdinalIgnoreCase), where only one key at a time is asked for: each of them gets small letters */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "StringComparer") || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"OrdinalIgnoreCase", "InvariantCultureIgnoreCase", 0}) || !sign(w, i - 1, '(') || !sign(w, i + 3, ')')) continue;
    int n = i - 2; /* new Dictionary<..>( or new( */
    while (n > 0 && !same_word(w, n, "new") && !strchr(";{}=", w->w[n].k)) n--;
    if (!same_word(w, n, "new")) continue;
    int set = n - 1, x;
    if (!sign(w, set, '=')) continue;
    x = set - 1;
    if (sign(w, x, '}')) { x = opens_at(w, x - 1) - 1; } /* {get;}=new(...) */
    if (!sign(w, x, 'a')) continue;
    char *X = word_at(w, x);
    int told = 0;
    bool well = true, table = false;
    nhabits = 0;
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, X)) { if (strstr(word_at(w, k), fmt("%s.Count", X)) == 0) well = false; continue; }
      if (!same_word(w, k, X)) continue;
      if (k == x) { char *D = part(w, header_start(w, x), i); if (strstr(D, "Dictionary")) table = true; if (!sign(w, x + 1, '=') && !sign(w, x + 1, '{')) well = false; continue; }
      if (sign(w, k + 1, ';') && shuts_type(w, k - 1)) { told++; if (strstr(part(w, header_start(w, k), k), "Dictionary")) table = true; continue; } /* readonly Dictionary<string,int> x; */
      int o = k + 1, first, z;
      if (sign(w, o, '.') && same_word(w, o + 1, "Count")) continue;
      if (sign(w, o, '[')) { first = o + 1; z = closing(w, o, w->n); }
      else if (sign(w, o, '.') && in_words(w, o + 1, (const char *const[]){"ContainsKey", "TryGetValue", "Add", "Remove", "Contains", "TryAdd", "GetValueOrDefault", 0}) && sign(w, o + 2, '(')) { first = o + 3; z = next_comma(w, first, closing(w, o + 2, w->n)); }
      else { well = false; break; }
      cut_words(w, first, first, "(");
      cut_words(w, z, z, ").ToLowerInvariant()");
    }
    (void)told; (void)table;
    if (!well) continue;
    cut_words(w, i, i + 3, "");
    if (sign(w, i + 4, '{')) { /* {["a"]=1}  {{"a",1}}  {"a","b"} */
      int o = i + 4, c = closing(w, o, w->n);
      for (int a = o + 1; a < c; a = next_comma(w, a, c) + 1) {
        int e = next_comma(w, a, c), from = a, to = e;
        if (sign(w, a, '[')) { from = a + 1; to = closing(w, a, c); }
        else if (sign(w, a, '{')) { from = a + 1; to = next_comma(w, a + 1, closing(w, a, c)); }
        cut_words(w, from, from, "(");
        cut_words(w, to, to, ").ToLowerInvariant()");
      }
    }
    return with_habits(w->s);
  }
  return 0;
}
static bool a_stack(char *T) { return T && has_front(no_ask(T), "Stack<") && T[strlen(no_ask(T)) - 1] == '>'; }
static char *stack_change(Words *w, int from, int to, bool all_) { /* string.Join(",",all["x"]), where that is a Stack: the last one comes first */
  static const char *const ways[] = {"ToArray", "ToList", "Select", "Where", "First", "FirstOrDefault", "Last", "LastOrDefault", "Take", "Skip", "TakeWhile", "SkipWhile", "ElementAt", "ElementAtOrDefault", "Reverse", "Aggregate", "Zip", "SelectMany",
    "OrderBy", "OrderByDescending", "GroupBy", "Distinct", "DistinctBy", "Append", "Prepend", "Concat", "Chunk", "SequenceEqual", "MinBy", "MaxBy", "TakeLast", "SkipLast", "Union", "Except", "Intersect", "Cast", "OfType", "ToDictionary", "ToLookup", "ToImmutableList", "ToImmutableArray", 0};
  for (int i = from; i < to && i + 1 < w->n; i++) {
    nhabits = 0;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') {
      char *t = word_at(w, i);
      if (!strchr(t, '(')) continue;
      for (int a = 2; t[a]; a++) {
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        int e = a + 1;
        for (int d = 0; t[e]; e++) {
          if (t[e] == '"') { for (e++; t[e] && t[e] != '"'; e++) if (t[e] == '\\') e++; if (!t[e]) break; continue; }
          if (t[e] == '\'') { for (e++; t[e] && t[e] != '\''; e++) if (t[e] == '\\') e++; if (!t[e]) break; continue; }
          if (strchr("([{", t[e])) d++;
          else if (t[e] == '}' && !d) break;
          else if (strchr(")]}", t[e])) d--;
          else if (!d && (t[e] == ',' || t[e] == ':')) break;
        }
        if (!t[e]) break;
        char *x = slice(t, a + 1, e);
        if (strchr(x, '(')) {
          Words y = hole_words(w, i, x);
          char *now = i < y.n && sign(&y, i, '(') ? stack_change(&y, i + 1, closing(&y, i, y.n), all_) : 0;
          if (now) { nhabits = 0; Habit h = {w->w[i].from + a + 1, w->w[i].from + e, hole_after(w, i, now)}; ADD(habits_, nhabits, h); return with_habits(w->s); }
        }
        while (t[e] && t[e] != '}') e++;
        a = e;
      }
      continue;
    }
    int a = -1, e = -1; /* what may be a stack */
    if (of_it(w, i) && in_words(w, i, ways) && sign(w, i + 1, '(')) { e = i - 1; a = value_start(w, e); if (e > 0 && sign(w, e - 1, '?')) continue; }
    else if (in_words(w, i, (const char *const[]){"Join", "Concat", "AddRange", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { e = closing(w, i + 1, w->n); a = i + 2; for (int z; (z = next_comma(w, a, e)) < e;) a = z + 1; }
    else if (same_word(w, i, "in") && i > 2) { int o = opens_at(w, i - 1); if (o > 0 && sign(w, o, '(') && same_word(w, o - 1, "foreach")) { a = i + 1; e = closing(w, o, w->n); } }
    else if (same_word(w, i, "new") && in_words(w, i + 1, (const char *const[]){"List", "Queue", "Stack", "LinkedList", 0}) && sign(w, i + 2, '<')) { int o = whole_type(w, i + 1, w->n); if (sign(w, o, '(')) { a = o + 1; e = closing(w, o, w->n); if (a < e && next_comma(w, a, e) < e) a = -1; } }
    if (a < 0 || e <= a || e > w->n) continue;
    if (!all_ && e == a + 1) continue; /* a plain name: the other step has it */
    if (!a_stack(guess(w, a, e))) continue;
    cut_words(w, e, e, ".toReversed()");
    return with_habits(w->s);
  }
  return 0;
}
static char *stacks_from_top(Words *w) { return stack_change(w, 0, w->n, true); }
static char *numbered_apart(Words *w) { /* foreach(var x in s.Split(' ').Select((l,i)=>i+l)): var parts=s.Split(' ');foreach(var x in parts.Select((l,i)=>i+l)) */
  for (int i = 2; i + 9 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Select", "Where", "SelectMany", 0}) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, '(') || !sign(w, i + 3, 'a') || !sign(w, i + 4, ',') || !sign(w, i + 5, 'a') || !sign(w, i + 6, ')') || !pair(w, i + 7, "=>")) continue;
    int a = value_start(w, i - 1), s = a < 1 ? -1 : its_statement(w, a);
    if (s < 0 || plain_path(w, a, i - 1) || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "else", "do", "case", "using", "lock", 0}) || !before_plain(w, s, a)) continue;
    char *T = guess(w, a, i - 1);
    if (!T || a_map(no_ask(T)) || !each_of(no_ask(T)) || eq(T, "string")) continue;
    char *x = free_name(w, "parts");
    bool list = T[strlen(T) - 1] == ']' || has_front(T, "List<");
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s%s;", x, part(w, a, i - 1), list ? "" : ".ToList()"));
    cut_words(w, a, i - 1, x);
    return with_habits(w->s);
  }
  return 0;
}
static int hole_end(const char *t, int o, int *cut) { /* the } of the { at o in $"...", and where its , or : is. -1: there is none */
  *cut = -1;
  for (int k = o + 1, d = 0; t[k]; k++) {
    if (t[k] == '"' || t[k] == '\'') { char q = t[k]; for (k++; t[k] && t[k] != q; k++) if (t[k] == '\\' && t[k + 1]) k++; if (!t[k]) return -1; continue; }
    if (*cut >= 0 && t[*cut] == ':') { if (t[k] == '}') return k; continue; }
    if (strchr("([{", t[k])) d++;
    else if (t[k] == '}' && !d) { if (*cut < 0) *cut = k; return k; }
    else if (strchr(")]}", t[k])) d--;
    else if (!d && t[k] == ',') { /* {x,-6} {x,6:F2}, and not the one of new Dictionary<string,int> */
      int e = k + 1;
      while (t[e] == ' ') e++;
      if (t[e] == '-') e++;
      if (!isdigit((unsigned char)t[e])) continue;
      while (isdigit((unsigned char)t[e]) || t[e] == ' ') e++;
      if (t[e] != ':' && t[e] != '}') continue;
      if (*cut < 0) *cut = k;
    }
    else if (!d && t[k] == ':') { if (*cut < 0 || t[k] == ':') { if (*cut >= 0) { while (t[k] && t[k] != '}') k++; return t[k] ? k : -1; } *cut = k; } }
  }
  return -1;
}
static char *holes_first(Words *w) { /* $"{int.TryParse(s,out var q)} {q}"  $"{new List<int>{1,2}.Count}": var shown_=int.TryParse(s,out var q); in front of it */
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i);
    if (!strstr(t, "out var ") && !strstr(t, "out int ") && !strstr(t, "out double ") && !strstr(t, "new ")) continue;
    int s = its_statement(w, i), cut, first = -1, z1 = 0, c1 = 0;
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "else", "case", "using", 0}) || !before_plain(w, s, i)) continue;
    bool hard = false;
    for (int o = 0; t[o]; o++) {
      if (t[o] == '\\' && t[o + 1]) { o++; continue; }
      if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
      if (t[o] != '{') continue;
      int z = hole_end(t, o, &cut);
      if (z < 0) break;
      char *x = slice(t, o + 1, cut);
      if (first < 0 && !has_front(x, "shown_") && *x != '"') { first = o; z1 = z; c1 = cut; }
      Words y = words_of(x);
      for (int k = 0; k < y.n; k++) hard |= (same_word(&y, k, "out") && sign(&y, k + 1, 'a') && sign(&y, k + 2, 'a')) || (sign(&y, k, '{') && same_word(&y, 0, "new"));
      o = z;
    }
    if (!hard || first < 0) continue;
    (void)z1;
    int e = statement_end(w, s, w->n);
    bool bare = bare_place(w, s);
    char *x = free_name(w, "shown_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, slice(t, first + 1, c1)));
    cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, first + 1), x, t + c1));
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *has_value(Words *w) { /* d.ContainsValue(2): d.Values.Contains(2) */
  nhabits = 0;
  for (int i = 0; i + 1 < w->n; i++) {
    if (same_word(w, i, "ContainsValue") && of_it(w, i) && sign(w, i + 1, '(')) cut_words(w, i, i + 1, "Values.Contains");
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), ".ContainsValue(")) continue;
    char *t = word_at(w, i);
    for (char *at; (at = strstr(t, ".ContainsValue("));) t = fmt("%s.Values.Contains(%s", slice(t, 0, (int)(at - t)), at + 15);
    cut_words(w, i, i + 1, t);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool section_of(const char *s, char **front, char **core, char **behind) { /* +0.0 of "+0.0;-0.0": what stands around the digits */
  int a = 0, b = (int)strlen(s);
  if (strpbrk(s, "%'\"\\,{}")) return false;
  for (int k = 0; s[k]; k++) if ((s[k] == 'e' || s[k] == 'E') && strchr("+-0", s[k + 1]) && s[k + 1]) return false;
  while (s[a] && !strchr("0#", s[a])) a++;
  while (b > a && !strchr("0#", s[b - 1])) b--;
  for (int k = a; k < b; k++) if (!strchr("0#.", s[k])) return false;
  *front = slice(s, 0, a), *core = slice(s, a, b), *behind = s[a] ? slice(s, b, (int)strlen(s)) : "";
  return true;
}
static char *signed_way(Words *w, int at, char *T, char *format, char **name) { /* the function for "+0;-0;0", in the class that at is in. it is put into habits_ */
  char *parts[3] = {0}, *f[3], *c[3], *b[3], *rest = fmt("%s", format), *C = class_around(w, at);
  int n = 0, o;
  for (char *z; n < 3; rest = z + 1) { z = strchr(rest, ';'); parts[n++] = z ? slice(rest, 0, (int)(z - rest)) : rest; if (!z) break; if (n == 3) return 0; }
  if (n < 2 || !C || !*C || !T || !(number_rank(T)) || eq(T, "byte") || eq(T, "uint") || eq(T, "ulong")) return 0;
  bool two = n < 3; /* then what is shown as 0 is shown as the first says, -0.04 with a - in front */
  if (two) parts[2] = parts[0];
  for (int k = 0; k < 3; k++) if (!section_of(parts[k], &f[k], &c[k], &b[k])) return 0;
  if (!*c[0] || !*c[1] || (o = class_named(w, C)) < 0 || (o = find_sign(w, o, w->n, '{')) >= w->n) return 0;
  *name = free_name(w, "Signed");
  char *none = *c[2] ? fmt("\"%s\"+(v-v).ToString(\"%s\")+\"%s\"", f[2], c[2], b[2]) : fmt("\"%s\"", f[2]);
  return cut_words(w, o + 1, o + 1, fmt("static string %s(%s v){string s=\"\";bool none=true;if(v<0){%s a=-v;s=a.ToString(\"%s\");}else{s=v.ToString(\"%s\");}foreach(char c in s){if(c>='1'&&c<='9'){none=false;}}%sif(none){return %s;}"
    "if(v<0){return \"%s\"+s+\"%s\";}return \"%s\"+s+\"%s\";}", *name, T, T, c[1], c[0], two ? fmt("if(none&&v<0){return \"-\"+%s;}", none) : "", none, f[1], b[1], f[0], b[0])), *name;
}
static char *signed_shown(Words *w) { /* n.ToString("+0;-0;0")  $"{n:+0;-0}" */
  for (int i = 2; i + 3 < w->n; i++) {
    char *name = 0;
    nhabits = 0;
    if (same_word(w, i, "ToString") && of_it(w, i) && sign(w, i + 1, '(') && sign(w, i + 2, '"') && sign(w, i + 3, ')') && strchr(word_at(w, i + 2), ';')) {
      int a = value_start(w, i - 1);
      char *f = word_at(w, i + 2), *V;
      if (a < 0 || *f == '$') continue;
      V = part(w, a, i - 1);
      if (!signed_way(w, i, guess(w, a, i - 1), slice(f, 1, (int)strlen(f) - 1), &name)) continue;
      cut_words(w, a, i + 4, fmt("%s(%s)", name, V));
      return with_habits(w->s);
    }
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strchr(word_at(w, i), ';')) continue;
    char *t = word_at(w, i);
    for (int o = 0, cut, z; t[o]; o++) {
      if (t[o] == '\\' && t[o + 1]) { o++; continue; }
      if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
      if (t[o] != '{') continue;
      if ((z = hole_end(t, o, &cut)) < 0) break;
      int m = cut;
      char *all = slice(t, o + 1, cut), *say = strstr(all, ".ToString(\"");
      if (t[m] != ':' && say && strchr(say, ';') && strlen(say) > 13 && eq(say + strlen(say) - 2, "\")") && !strpbrk(slice(say, 11, (int)strlen(say) - 2), "\"{}\\")) { /* {n.ToString("+0;-0")}: {n:+0;-0} */
        Words y = words_of(slice(all, 0, (int)(say - all)));
        if (value_start(&y, y.n) == 0) { cut_words(w, i, i + 1, fmt("%s%s%s:%s%s", slice(t, 0, o + 1), slice(all, 0, (int)(say - all)), slice(t, cut, z), slice(say, 11, (int)strlen(say) - 2), t + z)); return with_habits(w->s); }
      }
      if (t[m] == ',') while (m < z && t[m] != ':') m++;
      if (m >= z || !strchr(slice(t, m, z), ';')) { o = z; continue; }
      char *x = slice(t, o + 1, cut);
      if (!signed_way(w, i, guess_text(w, i, x), slice(t, m + 1, z), &name)) break;
      cut_words(w, i, i + 1, fmt("%s%s(%s)%s%s", slice(t, 0, o + 1), name, x, slice(t, cut, m), t + z));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *first_of_pairs(Words *w) { /* var hit=rules.FirstOrDefault(r=>...); of pairs: nothing there is (null,0), not null */
  for (int i = 4; i + 1 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"FirstOrDefault", "LastOrDefault", "SingleOrDefault", "Find", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (a < 3 || next_comma(w, i + 2, c) < c) continue;
    char *T = each_of(guess(w, a, i - 1)), *X = word_at(w, a - 2);
    int kind = T ? class_named(w, T) : -1;
    if (!T || (*T != '(' && !(kind > 0 && same_word(w, kind - 1, "struct") && !is_object_record(T)))) continue; /* a record by itself is an object: null */
    if (!sign(w, c + 1, ';') || !sign(w, a - 1, '=') || !sign(w, a - 2, 'a') || !same_word(w, a - 3, "var")) { /* return xs.FirstOrDefault(..);  var (n,a)=xs.FirstOrDefault(..);: it gets a name first */
      if (pair(w, c + 1, "??") || pair(w, c + 1, "?.") || pair(w, c + 1, "==") || pair(w, c + 1, "!=") || same_word(w, c + 1, "is")) continue;
      if (pair(w, a - 2, "=>") && sign(w, a - 3, ')') && sign(w, c + 1, ';')) {
        int o = opens_at(w, a - 4);
        if (o < 1 || !sign(w, o - 1, 'a')) continue;
        nhabits = 0;
        cut_words(w, a - 2, c + 2, fmt("{return %s;}", part(w, a, c + 1)));
        return with_habits(w->s);
      }
      int s = its_statement(w, i);
      if (s < 0 || !before_plain(w, s, a) || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "do", "else", 0}) || (sign(w, a - 1, '=') && sign(w, a - 2, 'a') && sign(w, c + 1, ';'))) continue;
      char *found = free_name(w, "found_"), *V = part(w, a, c + 1);
      nhabits = 0;
      cut_words(w, a, c + 1, found);
      cut_words(w, s, s, fmt("var %s=%s;", found, V));
      return with_habits(w->s);
    }
    if (*T != '(') {
      char *d = default_of(w, T);
      bool looked = false;
      for (int k = c; k + 3 < w->n; k++) looked |= same_word(w, k, X) && !of_it(w, k) && (pair(w, k + 1, "==") || pair(w, k + 1, "!=") || same_word(w, k + 1, "is"));
      if (!d || eq(d, "null") || looked || (same_word(w, c + 2, "if") && same_word(w, c + 4, X) && pair(w, c + 5, "==") && same_word(w, c + 7, "null"))) continue;
      nhabits = 0;
      cut_words(w, c + 1, c + 2, fmt(";if(%s==null){%s=%s;}", X, X, d));
      return with_habits(w->s);
    }
    bool asked = false, missing = false; /* hit.Name==null  hit.Name??"-": then a text that is not there is null */
    for (int k = c; k + 4 < w->n; k++) missing |= same_word(w, k, X) && !of_it(w, k) && sign(w, k + 1, '.') && (pair(w, k + 3, "==") || pair(w, k + 3, "!=") || pair(w, k + 3, "??") || pair(w, k + 3, "?.") || same_word(w, k + 3, "is"));
    for (int k = c; k < w->n; k++) missing |= sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s.", X)) && (strstr(word_at(w, k), "??") || strstr(word_at(w, k), "null"));
    for (int k = c; k < w->n; k++) asked |= same_word(w, k, X) && !of_it(w, k) && (pair(w, k + 1, "==") || pair(w, k + 1, "!=") || same_word(w, k + 1, "is"));
    char *none = 0; /* bool none_=hit==null;  hit==default: none_ */
    if (asked) {
      bool plain = true;
      for (int k = c; k + 3 < w->n; k++) if (same_word(w, k, X) && !of_it(w, k)) plain &= (pair(w, k + 1, "==") || pair(w, k + 1, "!=")) ? same_word(w, k + 3, "default") && !sign(w, k + 4, '(') && !sign(w, k - 1, '!') : !sign(w, k + 1, '=') && !same_word(w, k + 1, "is");
      if (plain) { none = free_name(w, "none_"); missing = true; }
    }
    if (asked && !none) { /* hit==default: hit==null */
      nhabits = 0;
      for (int k = c; k + 3 < w->n; k++) if (same_word(w, k, X) && !of_it(w, k) && (pair(w, k + 1, "==") || pair(w, k + 1, "!=")) && same_word(w, k + 3, "default") && !sign(w, k + 4, '(')) cut_words(w, k + 3, k + 4, "null");
      if (nhabits) return with_habits(w->s);
      continue;
    }
    Words x = words_of(fmt("%s", T));
    Buf b = {0};
    put(&b, "(");
    bool well = true;
    for (int p = 1, z; p < x.n - 1; p = z + 1) {
      z = next_comma(&x, p, x.n - 1);
      int e = whole_type(&x, p, z);
      e += sign(&x, e, '?');
      char *t = e > p ? close_up(part(&x, p, e)) : 0, *d = t ? t[strlen(t) - 1] == '?' ? "null" : eq(t, "string") ? missing ? "null" : "\"\"" : default_of(w, t) : 0;
      if (!d && t && (has_front(t, "Func<") || has_front(t, "Action") || class_named(w, t) >= 0)) d = "null";
      if (!d) { well = false; break; }
      put(&b, fmt("%s%s", p > 1 ? "," : "", d));
    }
    if (!well) continue;
    nhabits = 0;
    if (none) for (int k = c; k + 3 < w->n; k++) if (same_word(w, k, X) && !of_it(w, k) && (pair(w, k + 1, "==") || pair(w, k + 1, "!=")) && same_word(w, k + 3, "default")) cut_words(w, k, k + 4, pair(w, k + 1, "==") ? none : fmt("!%s", none));
    cut_words(w, c + 1, c + 2, none ? fmt(";bool %s=%s==null;if(%s){%s=%s);}", none, X, none, X, b.p) : fmt(";if(%s==null){%s=%s);}", X, X, b.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *by_its_name(Words *w) { /* a.Sum(int.Parse): a.Sum(one=>int.Parse(one)) */
  nhabits = 0;
  for (int i = 2; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Sum", "Max", "Min", "Average", "OrderBy", "OrderByDescending", "MaxBy", "MinBy", "GroupBy", "All", "Any", "Count", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    if (!in_words(w, i + 2, (const char *const[]){"int", "long", "double", "decimal", "string", "Math", 0}) || !sign(w, i + 3, '.') || !sign(w, i + 4, 'a') || !sign(w, i + 5, ')')) continue;
    char *one = free_name(w, "one");
    cut_words(w, i + 2, i + 2, fmt("%s=>", one));
    cut_words(w, i + 5, i + 5, fmt("(%s)", one));
  }
  return nhabits ? with_habits(w->s) : 0;
}
/* Equals of a class. two kinds: it looks at every field as it is, then == does that here. or it looks at less, or in another way: then it is a function, EqualTo, that is called where C# calls Equals */
typedef struct { int at, end; bool any; char *with, *body; } Equal_; /* any: Equals(object o). with: the name of the other one. body: {...} or =>...; 0: it only calls the other Equals */
static char *and_rest(Words *w, int a, int b, const char *E, const char *C, char **with) { /* E is C p&&rest: rest. 0: something else */
  if (!same_word(w, a, E) || !same_word(w, a + 1, "is") || !same_word(w, a + 2, C) || !sign(w, a + 3, 'a') || !pair(w, a + 4, "&&") || a + 6 >= b) return 0;
  for (int k = a; k < b; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; } if (pair(w, k, "||") || (sign(w, k, '?') && !sign(w, k + 1, '.'))) return 0; }
  *with = word_at(w, a + 3);
  return part(w, a + 6, b);
}
static bool only_calls(const char *x, const char *p) { return eq(x, fmt("Equals(%s)", p)) || eq(x, fmt("this.Equals(%s)", p)) || eq(x, fmt("(Equals(%s))", p)); }
static bool equal_read(Words *w, int i, const char *C, Equal_ *e) { /* the Equals( at i. false: it is written in a way that is not known */
  int c = closing(w, i + 1, w->n), s = c + 1;
  bool block = sign(w, s, '{'), arrow = pair(w, s, "=>");
  if (!(block || arrow) || !sign(w, c - 1, 'a') || next_comma(w, i + 2, c) < c) return false;
  char *E = word_at(w, c - 1), *T = no_ask(close_up(part(w, i + 2, c - 1)));
  e->at = header_start(w, i);
  e->end = block ? closing(w, s, w->n) + 1 : find_sign(w, s, w->n, ';') + 1;
  e->any = eq(T, "object");
  if (!e->any) { if (!eq(T, C)) return false; e->with = E; e->body = part(w, s, e->end); return true; }
  int a = arrow ? s + 2 : s + 1, b = e->end - 1;
  if (block && same_word(w, a, "return") && find_sign(w, a, w->n, ';') + 1 == b) { a++; b--; arrow = true; block = false; }
  if (arrow) {
    char *all = close_up(part(w, a, b)), *rest;
    if (eq(all, fmt("Equals(%s as %s)", E, C)) || eq(all, fmt("this.Equals(%s as %s)", E, C)) || eq(all, fmt("Equals((%s)%s)", C, E))) { e->body = 0; return true; }
    if (!(rest = and_rest(w, a, b, E, C, &e->with))) return false;
    if (only_calls(close_up(rest), e->with)) { e->body = 0; return true; }
    e->body = fmt("=>%s;", rest);
    return true;
  }
  int z;
  if (same_word(w, a, "if") && sign(w, a + 1, '(')) { /* if(o is not C p)return false; */
    int q = closing(w, a + 1, w->n), n = q + 1;
    bool braces = sign(w, n, '{');
    n += braces;
    if (!same_word(w, n, "return") || !same_word(w, n + 1, "false") || !sign(w, n + 2, ';')) return false;
    n += 3 + braces;
    char *asks = close_up(part(w, a + 2, q));
    if (same_word(w, a + 2, E) && same_word(w, a + 3, "is") && same_word(w, a + 4, "not") && same_word(w, a + 5, C) && a + 7 == q) e->with = word_at(w, a + 6);
    else if (sign(w, a + 2, '!') && sign(w, a + 3, '(') && same_word(w, a + 4, E) && same_word(w, a + 5, "is") && same_word(w, a + 6, C) && sign(w, a + 7, 'a') && a + 9 == q) e->with = word_at(w, a + 7);
    else if (strstr(asks, "GetType()") && strstr(asks, E) && sign(w, n, 'a') && sign(w, n + 1, 'a') && sign(w, n + 2, '=') && sign(w, n + 3, '(') && same_word(w, n + 4, C) && sign(w, n + 5, ')') && same_word(w, n + 6, E) && sign(w, n + 7, ';')) { e->with = word_at(w, n + 1); n += 8; }
    else return false;
    a = n;
  } else if (sign(w, a, 'a') && sign(w, a + 1, 'a') && sign(w, a + 2, '=') && same_word(w, a + 3, E) && same_word(w, a + 4, "as") && same_word(w, a + 5, C) && sign(w, a + 6, ';')) { e->with = word_at(w, a + 1); a += 7; } /* var p=o as C; */
  else return false;
  for (z = a; z < b; z++) if (same_word(w, z, E)) return false;
  if (a >= b) return false;
  e->body = fmt("{%s}", part(w, a, b));
  if (same_word(w, a, "return") && find_sign(w, a, w->n, ';') + 1 == b && only_calls(close_up(part(w, a + 1, b - 1)), e->with)) e->body = 0;
  return true;
}
static bool looks_at_all(Words *w, int open, int end, const char *body) { /* every field, each of them as it is */
  static const char *const other[] = {"Abs", "ToLower", "ToUpper", "ToLowerInvariant", "ToUpperInvariant", "Round", "Floor", "Trim", "Length", "Count", "OrdinalIgnoreCase", "InvariantCultureIgnoreCase", "CurrentCultureIgnoreCase", "GetHashCode", "Compare", "CompareTo", 0};
  Words said = words_of(fmt("%s", body));
  for (int k = 0; k < said.n; k++) {
    if (in_words(&said, k, other) || strchr("%/*+-", said.w[k].k)) return false;
    if (same_word(&said, k, "EqualityComparer")) { while (k < said.n && !sign(&said, k, '>')) k++; continue; }
    if (sign(&said, k, '<') || (sign(&said, k, '>') && !sign(&said, k - 1, '='))) return false;
  }
  for (int i = open + 1; i < end; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, end); continue; }
    if (pair(w, i, "=>") || (sign(w, i, '=') && !sign(w, i - 1, '='))) { i = find_sign(w, i, end, ';'); continue; }
    if (!sign(w, i, 'a') || !strchr(";=,{", w->w[i + 1].k) || pair(w, i + 1, "=>") || sign(w, i - 1, ':')) continue;
    int h = header_start(w, i);
    if (anywhere(w, h, i, "static") || anywhere(w, h, i, "const")) continue;
    if (sign(w, i + 1, '{') && !anywhere(w, i + 2, i + 3, "get") && !anywhere(w, i + 2, i + 3, "set") && !anywhere(w, i + 2, i + 3, "init")) continue;
    if (sign(w, i + 1, '{') && pair(w, i + 3, "=>")) continue;
    if (!anywhere(&said, 0, said.n, word_at(w, i))) return false;
  }
  return true;
}
static char *own_equality(Words *of) {
  Words again = {0}, *w = of;
  if (strstr(of->s, "own__equals")) { /* it was named so because the library has one */
    Buf b = {0};
    put(&b, "");
    const char *t = of->s;
    for (const char *at; (at = strstr(t, "own__equals")); t = at + 11) { put_n(&b, t, (size_t)(at - t)); put(&b, "Equals"); }
    put(&b, t);
    again = words_of(b.p);
    w = &again;
  }
  static const char *const by_hash[] = {"Distinct", "Union", "Except", "Intersect", "SequenceEqual", "ToHashSet", "Remove", "LastIndexOf", 0};
  for (int c = 1; c + 2 < w->n; c++) {
    if (!in_words(w, c - 1, (const char *const[]){"class", "struct", 0}) || of_it(w, c - 1) || !sign(w, c, 'a') || sign(w, c + 1, '<') || sign(w, c + 1, '(')) continue;
    char *C = word_at(w, c);
    if (same_word(w, c - 2, "record")) continue;
    int o = find_sign(w, c, w->n, '{'), end = closing(w, o, w->n), nc = 0, cuts[8][2];
    bool object = same_word(w, c - 1, "class"), known = true, ops = false, ops_equal = false;
    Equal_ typed = {0}, any = {0};
    if (end >= w->n) continue;
    for (int k = o + 1; k < end && known; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, end); continue; }
      bool e_ = same_word(w, k, "Equals") && sign(w, k + 1, '(') && same_word(w, k - 1, "bool"), h = same_word(w, k, "GetHashCode") && sign(w, k + 1, '('), op = same_word(w, k, "operator") && (pair(w, k + 1, "==") || pair(w, k + 1, "!="));
      if (!e_ && !h && !op) continue;
      Equal_ one = {0};
      if (e_) { known = equal_read(w, k, C, &one); if (known) { if (one.any) any = one; else typed = one; k = one.end - 1; } }
      else {
        int z = closing(w, k + (op ? 3 : 1), w->n) + 1, till = sign(w, z, '{') ? closing(w, z, w->n) + 1 : find_sign(w, z, w->n, ';') + 1;
        if (nc == 8) { known = false; break; }
        if (op) { ops = true; ops_equal |= anywhere(w, z, till, "Equals"); }
        else { cuts[nc][0] = header_start(w, k); cuts[nc++][1] = till; }
        k = till - 1;
      }
    }
    if (!known || !(typed.end || any.end) || (!typed.end && !any.body)) continue;
    Equal_ *it = typed.end ? &typed : &any;
    char *body = close_up(it->body);
    bool as_op = ops && !ops_equal && (strstr(body, fmt("this==%s", it->with)) || strstr(body, fmt("%s==this", it->with))), plain = as_op || looks_at_all(w, o, end, it->body), stop = false;
    if (typed.end && any.end && any.body) continue; /* the two say different things, maybe */
    char *N = plain ? 0 : free_name(w, "EqualTo");
    nhabits = 0;
    for (int k = 1; k + 1 < w->n && !stop; k++) { /* where it is used */
      if (k >= (typed.end ? typed.at : any.at) && k < (typed.end ? typed.end : any.end) && plain) continue;
      if (any.end && k >= any.at && k < any.end) continue;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), "Equals(")) { /* {a.Equals(b)}: only of plain names */
        char *t = word_at(w, k), *at = t;
        Buf b = {0};
        put(&b, "");
        int done = 0;
        while ((at = strstr(at, ".Equals("))) {
          int f = (int)(at - t), z = f + 8, d = 1;
          while (f > 0 && (name_sign(t[f - 1]) || t[f - 1] == '.')) f--;
          for (; t[z] && d; z++) d += (t[z] == '(') - (t[z] == ')');
          char *A = slice(t, f, (int)(at - t)), *T = *A ? guess_text(w, k, A) : 0;
          if (!T) { stop |= !plain && !eq(A, "string"); at += 8; continue; }
          if (eq(no_ask(T), C)) { put(&b, slice(t, done, f)); put(&b, plain ? fmt("(%s==%s)", A, slice(t, (int)(at - t) + 8, z - 1)) : fmt("%s.%s(%s)", A, N, slice(t, (int)(at - t) + 8, z - 1))); done = z; }
          at += 8;
        }
        if (done) { put(&b, t + done); cut_words(w, k, k + 1, b.p); }
        continue;
      }
      if (same_word(w, k, "Equals") && sign(w, k + 1, '(')) {
        int z = closing(w, k + 1, w->n);
        if (same_word(w, k - 1, "bool")) continue;
        if (!of_it(w, k) || same_word(w, k - 2, "object") || same_word(w, k - 2, "Object")) { if (plain) continue; stop = true; break; }
        if (same_word(w, k - 2, "string") || sign(w, k - 2, '"')) continue;
        int a = value_start(w, k - 1);
        char *T = a < 0 ? 0 : guess(w, a, k - 1);
        if (!T) { if (plain) continue; stop = true; break; }
        if (!eq(no_ask(T), C)) continue;
        if (ops_equal && plain && class_around(w, k) && eq(class_around(w, k), C)) continue; /* in the == that goes away */
        if (plain) { cut_words(w, a, a, "("); cut_words(w, k - 1, k + 2, "=="); cut_words(w, z, z + 1, ")"); }
        else cut_words(w, k, k + 1, N);
        continue;
      }
      if (plain) {
        if (object && !ops && (pair(w, k, "==") || pair(w, k, "!=")) && !same_word(w, k + 2, "null") && !same_word(w, k - 1, "null")) { int a = value_start(w, k); char *T = a < 0 ? 0 : guess(w, a, k); if (T && eq(no_ask(T), C)) stop = true; } /* is it one object */
        continue;
      }
      if (same_word(w, k, C) && sign(w, k - 1, '<') && (sign(w, k + 1, '>') || sign(w, k + 1, ',')) && in_words(w, k - 2, (const char *const[]){"HashSet", "Dictionary", "SortedDictionary", "ISet", "IDictionary", "IReadOnlyDictionary", "ImmutableHashSet", 0})) { stop = true; break; }
      if (!of_it(w, k) || !sign(w, k + 1, '(')) continue;
      bool has = same_word(w, k, "Contains"), place = same_word(w, k, "IndexOf");
      if (!has && !place && !in_words(w, k, by_hash) && !in_words(w, k, (const char *const[]){"GroupBy", "ToDictionary", "ToLookup", "CountBy", "DistinctBy", 0})) continue;
      int a = value_start(w, k - 1), z = closing(w, k + 1, w->n);
      char *T = a < 0 ? 0 : each_of(guess(w, a, k - 1));
      if (!has && !place && !in_words(w, k, by_hash)) { char *K = lambda_gives(w, k + 2, next_comma(w, k + 2, z)); if (K && eq(no_ask(K), C)) stop = true; continue; }
      if (!T || !eq(no_ask(T), C)) continue;
      if ((!has && !place) || next_comma(w, k + 2, z) < z || !(plain_path(w, k + 2, z) || (same_word(w, k + 2, "new") && sign(w, k + 4, '(') && closing(w, k + 4, w->n) == z - 1 && find_sign(w, k + 5, z - 1, '(') >= z - 1))) { stop = true; break; }
      char *one = free_name(w, "one");
      cut_words(w, k, k + 2, fmt("%s(%s=>%s.%s(", has ? "Any" : "FindIndex", one, one, N));
      cut_words(w, z, z, ")");
    }
    if (stop) {
      nhabits = 0; /* a set of them would look at the fields: nobody takes this */
      cut_words(w, it->at, it->end, "public bool Equals(object Unequal){return Unequal is Unequal;}");
      if (typed.end && any.end) cut_words(w, any.at, any.end, "");
      return with_habits(w->s);
    }
    if (any.end) cut_words(w, any.at, any.end, "");
    if (typed.end) cut_words(w, typed.at, typed.end, "");
    for (int k = 0; k < nc; k++) cut_words(w, cuts[k][0], cuts[k][1], "");
    if (plain && ops_equal) for (int k = o + 1; k < end; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, end); continue; }
      if (!same_word(w, k, "operator") || !(pair(w, k + 1, "==") || pair(w, k + 1, "!="))) continue;
      int z = closing(w, k + 3, w->n) + 1, till = sign(w, z, '{') ? closing(w, z, w->n) + 1 : find_sign(w, z, w->n, ';') + 1;
      cut_words(w, header_start(w, k), till, "");
      k = till - 1;
    }
    if (!plain) cut_words(w, end, end, has_front(it->body, "=>") ? fmt("public bool %s(%s %s)%s%s", N, C, it->with, object ? fmt("=>%s is not null&&(", it->with) : "=>", object ? fmt("%s);", slice(it->body, 2, (int)strlen(it->body) - 1)) : it->body + 2)
      : fmt("public bool %s(%s %s){%s%s", N, C, it->with, object ? fmt("if(%s is null)return false;", it->with) : "", it->body + 1));
    return with_habits(w->s);
  }
  for (int k = 2; k + 1 < w->n; k++) { /* a.Equals(b) of a class that does not say what that is: is it one object */
    if (!same_word(w, k, "Equals") || !of_it(w, k) || !sign(w, k + 1, '(')) continue;
    int a = value_start(w, k - 1), z = closing(w, k + 1, w->n);
    char *T = a < 0 ? 0 : guess(w, a, k - 1), *K = T ? class_of_it(w, T) : 0;
    if (!K || next_comma(w, k + 2, z) < z || same_word(w, k + 2, "null")) continue;
    nhabits = 0;
    cut_words(w, a, z + 1, fmt("ReferenceEquals(%s,%s)", part(w, a, k - 1), part(w, k + 2, z)));
    return with_habits(w->s);
  }
  return 0;
}
static char *default_given(Words *w) { /* new Node(default!,default!): new Node(null,0) */
  static Thrower f[400];
  int n = -1;
  for (int i = 3; i + 1 < w->n; i++) {
    if (!same_word(w, i, "default") || !(sign(w, i - 1, '(') || sign(w, i - 1, ','))) continue;
    int e = i + 1 + sign(w, i + 1, '!'), o = opens_at(w, i - 1), at = 0;
    if (!(sign(w, e, ',') || sign(w, e, ')')) || o < 1 || !sign(w, o, '(') || !sign(w, o - 1, 'a')) continue;
    int c = closing(w, o, w->n);
    for (int a = o + 1; a < i; a = next_comma(w, a, c) + 1) at++;
    if (at < 0) continue;
    if (n < 0) n = functions_of(w, f, 400);
    char *T = 0;
    bool two = false;
    for (int q = 0; q < n; q++) {
      if (!same_word(w, f[q].name, word_at(w, o - 1)) || f[q].name == o - 1) continue;
      int p = f[q].o + 1;
      for (int k = 0; k < at && p < f[q].c; k++) p = comma_between(w, p, f[q].c) + 1;
      if (p >= f[q].c) continue;
      int z = whole_type(w, p, f[q].c);
      if (z <= p) { two = true; continue; }
      char *t = close_up(part(w, p, z + sign(w, z, '?')));
      if (T && !eq(T, t)) two = true;
      T = t;
    }
    int r = class_named(w, word_at(w, o - 1));
    if (!T && r > 0 && sign(w, r + 1, '(')) {
      int z = closing(w, r + 1, w->n), p = r + 2;
      for (int k = 0; k < at && p < z; k++) p = comma_between(w, p, z) + 1;
      int t = p < z ? whole_type(w, p, z) : p;
      if (t > p) T = close_up(part(w, p, t + sign(w, t, '?')));
    }
    char *D = !T || two ? 0 : T[strlen(T) - 1] == '?' ? "null" : eq(T, "string") ? "null" : default_of(w, T);
    if (!D) continue;
    nhabits = 0;
    cut_words(w, i, e, D);
    return with_habits(w->s);
  }
  return 0;
}
static char *found_counted(Words *w) { /* users.Find(2)!.Age++;: var found_=users.Find(2);found_.Age++; */
  for (int i = 5; i + 2 < w->n; i++) {
    bool twice = pair(w, i, "++") || pair(w, i, "--"), more = strchr("+-*/%", w->w[i].k) && sign(w, i + 1, '=');
    if (!(twice && sign(w, i + 2, ';')) && !more) continue;
    if (!strchr("a]", w->w[i - 1].k)) continue;
    int s = value_start(w, i), z = i - 1;
    if (s < 1 || !strchr(";{})", w->w[s - 1].k) || s != its_statement(w, i)) continue;
    for (; z > s && !(sign(w, z, ')') && (sign(w, z + 1, '.') || (sign(w, z + 1, '!') && sign(w, z + 2, '.')))); z--) if (sign(w, z, ']')) z = opens_at(w, z - 1);
    if (z <= s || !guess(w, s, z + 1) || class_named(w, no_ask(guess(w, s, z + 1))) < 0 || !same_word(w, class_named(w, no_ask(guess(w, s, z + 1))) - 1, "class")) continue;
    bool bare = bare_place(w, s);
    char *x = free_name(w, "found_");
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, z + 1 + sign(w, z + 1, '!'), fmt("%svar %s=%s;%s", bare ? "{" : "", x, part(w, s, z + 1), x));
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
/* static bool IsAdult(this User u): u.IsAdult() is Ext.IsAdult(u) */
typedef struct { char *name, *own, *T; bool any; } Ext_; /* any: Second<T>(this IList<T> xs) */
static Ext_ exts_[200];
static int nexts_;
static bool ext_left_; /* a call of which nobody knows whether it is one */
static bool comes_from(Words *w, const char *T, const char *B) { /* class T:B, or by several steps */
  for (int turn = 0; turn < 12; turn++) {
    if (eq(T, B)) return true;
    int k = class_named(w, T);
    if (k < 1 || same_word(w, k - 1, "enum")) return false;
    k++;
    if (sign(w, k, '<')) k = closing(w, k, w->n) + 1;
    if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
    if (!sign(w, k, ':')) return false;
    char *up = 0;
    for (k++; k < w->n && !strchr("{;", w->w[k].k); k++) {
      if (sign(w, k, '(')) { k = closing(w, k, w->n); continue; }
      if (!sign(w, k, 'a')) continue;
      if (same_word(w, k, "where")) break;
      if (same_word(w, k, B)) return true;
      int c = class_named(w, word_at(w, k));
      if (c > 0 && !same_word(w, c - 1, "interface")) up = word_at(w, k);
      else if (c > 0 && comes_from(w, word_at(w, k), B)) return true;
    }
    if (!up) return false;
    T = up;
  }
  return false;
}
static bool ext_fits(Words *w, Ext_ *e, char *R) { /* is it for an R */
  char *T = no_ask(e->T), *of = each_of(T), *has;
  R = no_ask(R);
  if (eq(T, R)) return true;
  if (of && !eq(T, "string") && !a_map(T)) {
    if (!(has = each_of(R))) return false;
    if (has_front(T, "List<") && !has_front(R, "List<")) return false;
    if (strlen(T) > 2 && T[strlen(T) - 1] == ']' && R[strlen(R) - 1] != ']') return false;
    return e->any || eq(no_ask(of), no_ask(has)) || comes_from(w, no_ask(has), no_ask(of));
  }
  if (e->any) return a_map(T) ? a_map(R) : isupper((unsigned char)*T) && !T[1] ? true : strchr(T, '<') && !strncmp(T, R, (size_t)(strchr(T, '<') - T) + 1);
  if (number_rank(T) && number_rank(R)) return eq(T, "double") && number_rank(R) < number_rank(T) && 0;
  return class_named(w, T) >= 0 && comes_from(w, R, T);
}
static bool library_word(const char *N) {
  static const char *const its[] = {"Sum", "Min", "Max", "Average", "Count", "First", "Last", "Single", "Any", "All", "Where", "Select", "SelectMany", "OrderBy", "Reverse", "Skip", "Take", "Distinct", "Contains", "IndexOf", "Add", "Remove", "Insert", "Clear", "Join", "Split", "Trim", "Replace", "Substring", "StartsWith",
    "EndsWith", "ToUpper", "ToLower", "ToString", "ToList", "ToArray", "ToDictionary", "ToHashSet", "Append", "Prepend", "Concat", "Zip", "Chunk", "Aggregate", "GroupBy", "ForEach", "Find", "FindIndex", "Exists", "Push", "Pop", "Peek", "Enqueue", "Dequeue", "Equals", "CompareTo", "PadLeft", "PadRight", "Union", "Except", "Intersect", 0};
  for (int i = 0; its[i]; i++) if (eq(its[i], N)) return true;
  return false;
}
static char *ext_change(Words *w, int from, int to) { /* as many as do not stand in each other. 0: there is none */
  Habit h[200];
  int n = 0, busy = -1;
  for (int i = from; i < to && i + 1 < w->n && n < 190; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && i > busy) {
      char *t = word_at(w, i), *whole = t;
      if (!strchr(t, '(')) continue;
      bool any = false;
      for (int a = 2, cut, z; t[a]; a++) {
        if (t[a] == '\\' && t[a + 1]) { a++; continue; }
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        if ((z = hole_end(t, a, &cut)) < 0) break;
        char *x = slice(t, a + 1, cut), *front = fmt("%s(", slice(w->s, 0, w->w[i].from)), *behind = fmt(")%s", w->s + w->w[i].to);
        if (strchr(x, '(')) {
          Words y = words_of(fmt("%s%s%s", front, x, behind));
          char *now = i < y.n && sign(&y, i, '(') ? ext_change(&y, i + 1, closing(&y, i, y.n)) : 0;
          if (now) { char *x2 = slice(now, (int)strlen(front), (int)(strlen(now) - strlen(behind))); whole = t = fmt("%s%s%s", slice(t, 0, a + 1), x2, t + cut); any = true; if ((z = hole_end(t, a, &cut)) < 0) break; }
        }
        a = z;
      }
      if (any) h[n++] = (Habit){w->w[i].from, w->w[i].to, whole};
      continue;
    }
    if (!sign(w, i, 'a') || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int only = -1, many = 0;
    for (int k = 0; k < nexts_; k++) if (same_word(w, i, exts_[k].name)) { only = k; many++; }
    if (!many) continue;
    int a = value_start(w, i - 1);
    if (a > 0 && same_word(w, a - 1, "new")) a--;
    if (a < 0 || sign(w, i - 2, '?')) { ext_left_ = true; continue; }
    if (a == i - 2) { bool own = false; for (int k = 0; k < nexts_; k++) own |= same_word(w, a, exts_[k].own); if (own) continue; }
    char *R = guess(w, a, i - 1), *N = word_at(w, i);
    if (R) {
      char *C = no_ask(R), *lt = strchr(C, '<');
      int fit = -1, fits = 0;
      if (class_named(w, lt ? slice(C, 0, (int)(lt - C)) : C) >= 0 && member_type(w, lt ? slice(C, 0, (int)(lt - C)) : C, N, true)) continue;
      for (int k = 0; k < nexts_; k++) if (same_word(w, i, exts_[k].name) && ext_fits(w, &exts_[k], R)) { if (!fits || eq(no_ask(exts_[k].T), C)) fit = k; fits++; }
      if (!fits) { if (!library_word(N)) ext_left_ = true; continue; }
      if (fits > 1 && !eq(no_ask(exts_[fit].T), C)) { ext_left_ = true; continue; }
      only = fit;
    } else {
      bool member = false;
      for (int k = 0; k + 1 < w->n && !member; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "record", "interface", 0}) && sign(w, k + 1, 'a')) member = member_type(w, word_at(w, k + 1), N, true) && !same_word(w, k + 1, exts_[only].own);
      if (many > 1 || member || library_word(N)) { ext_left_ = true; continue; }
    }
    if (a <= busy) continue; /* stands in one that is changed now: the next time */
    int c = closing(w, i + 1, w->n);
    char *here = class_around(w, i);
    h[n++] = (Habit){w->w[a].from, w->w[a].from, fmt("%s%s(", here && eq(here, exts_[only].own) ? "" : fmt("%s.", exts_[only].own), N)};
    h[n++] = (Habit){w->w[i - 1].from, sign(w, i + 2, ')') ? w->w[i + 1].to : w->w[i + 1].to, sign(w, i + 2, ')') ? "" : ","};
    busy = i + 1;
    (void)c;
  }
  if (!n) return 0;
  nhabits = 0;
  for (int k = 0; k < n; k++) ADD(habits_, nhabits, h[k]);
  return with_habits(w->s);
}
static char *extensions(Words *w) {
  nexts_ = 0;
  ext_left_ = false;
  for (int o = 2; o + 2 < w->n && nexts_ < 200; o++) {
    if (!sign(w, o, '(') || !same_word(w, o + 1, "this") || !sign(w, o + 2, 'a')) continue;
    int m = o - 1, e = whole_type(w, o + 2, closing(w, o, w->n));
    bool any = sign(w, m, '>');
    if (any) { while (m > 0 && !sign(w, m, '<')) m--; m--; }
    char *own = class_around(w, o);
    if (m < 1 || !sign(w, m, 'a') || e <= o + 2 || !own || !*own) return 0;
    exts_[nexts_++] = (Ext_){word_at(w, m), own, close_up(part(w, o + 2, e)), any};
  }
  if (!nexts_) return 0;
  char *now = ext_change(w, 0, w->n);
  if (now) return now;
  if (ext_left_) return 0;
  nhabits = 0;
  for (int o = 2; o + 2 < w->n; o++) if (sign(w, o, '(') && same_word(w, o + 1, "this") && sign(w, o + 2, 'a')) cut_words(w, o + 1, o + 2, "");
  return with_habits(w->s);
}
static char *array_fields(Words *w) { /* class A{public int[] N={1,2};}: public int[] N=new int[]{1,2}; */
  static Thrower f[400];
  int n = -1;
  nhabits = 0;
  for (int i = 5; i + 1 < w->n; i++) {
    if (!sign(w, i, '{') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a') || !sign(w, i - 3, ']') || !sign(w, i - 4, '[')) continue;
    int s = type_before(w, i - 2);
    char *C = class_around(w, i);
    if (s < 0 || !C || !*C) continue;
    if (n < 0) n = functions_of(w, f, 400);
    if (around_it(f, n, i) >= 0) continue;
    cut_words(w, i, i, fmt("new %s", part(w, s, i - 2)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *the_single(Words *w) { /* xs.Single(x=>x.Id==2): OnlyOne.OfP(xs.Where(x=>x.Id==2).ToList(),true), that stops when there is none or more than one */
  for (int i = 2; i + 2 < w->n; i++) {
    bool or_not = same_word(w, i, "SingleOrDefault");
    if (!(or_not || same_word(w, i, "Single")) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n);
    if (a > 0 && same_word(w, a - 1, "new")) a--;
    char *L = a < 0 ? 0 : guess(w, a, i - 1), *T = each_of(L);
    if (!T || has_front(T, "KeyValuePair<") || next_comma(w, i + 2, c) < c) continue;
    char *D = !or_not ? "" : T[strlen(T) - 1] == '?' || eq(T, "string") ? "null" : *T == '(' ? 0 : default_of(w, T), *N = fmt("%s", or_not ? "OneOrNone" : "One");
    if (!D) continue;
    for (const char *t = T; *t; t++) if (isalnum((unsigned char)*t)) N = fmt("%s%c", N, t == T || !isalnum((unsigned char)t[-1]) ? toupper((unsigned char)*t) : *t);
    bool some = c > i + 2;
    nhabits = 0;
    cut_words(w, a, a, fmt("OnlyOne.%s(", N));
    cut_words(w, i, c + 1, some ? fmt("Where(%s).ToList(),true)", part(w, i + 2, c)) : "ToList(),false)");
    int k = class_named(w, "OnlyOne");
    if (k < 0 || !member_type(w, "OnlyOne", N, true)) {
      char *f = fmt("public static %s %s(List<%s> all,bool matching){if(all.Count==0){%s}if(all.Count>1){throw new InvalidOperationException(matching?\"Sequence contains more than one matching element\":\"Sequence contains more than one element\");}return all[0];}", T, N, T,
        or_not ? fmt("return %s;", D) : "throw new InvalidOperationException(matching?\"Sequence contains no matching element\":\"Sequence contains no elements\");");
      if (k >= 0) cut_words(w, k + 2, k + 2, f);
      else { int top = 0; for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; } cut_words(w, top, top, fmt("static class OnlyOne{%s}\n", f)); }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *decimal_given(Words *w) { /* Account(string owner,decimal opening=0), and everybody gives it: without the =0, that a function of Fractal cannot have */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "decimal") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '=') || !(sign(w, i - 1, ',') || sign(w, i - 1, '('))) continue;
    int o = opens_at(w, i - 1), at = 0, many = 0, calls = 0;
    bool maker = false, well = o > 0 && defined_at(w, o - 1, &maker);
    if (!well) continue;
    int c = closing(w, o, w->n), e = comma_between(w, i, c);
    for (int a = o + 1; a < i; a = comma_between(w, a, c) + 1) at++;
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", word_at(w, o - 1)))) well = false;
      if (maker && sign(w, k, ':') && in_words(w, k + 1, (const char *const[]){"this", "base", 0})) {
        char *own = class_around(w, k);
        int cn = own ? class_named(w, own) : -1;
        if (!own || (same_word(w, k + 1, "this") ? same_word(w, o - 1, own) : cn > 0 && sign(w, cn + 1, ':') && same_word(w, cn + 2, word_at(w, o - 1)))) well = false;
      }
      if (!same_word(w, k, word_at(w, o - 1)) || !sign(w, k + 1, '(')) continue;
      bool m2 = false;
      if (defined_at(w, k, &m2)) { many++; continue; }
      int z = closing(w, k + 1, w->n), n = z > k + 2;
      for (int a = k + 2; (a = next_comma(w, a, z)) < z; a++) n++;
      if (n <= at) well = false;
      for (int a = k + 2; a < z; a++) if (sign(w, a, ':') && (sign(w, a - 2, '(') || sign(w, a - 2, ','))) well = false;
      calls++;
    }
    if (!well || many != 1) continue;
    (void)calls;
    nhabits = 0;
    cut_words(w, i + 2, e, "");
    return with_habits(w->s);
  }
  return 0;
}
static bool endless_of(Words *w, int a, int b) { /* a call in a..b of a function that yields for ever */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = a; k + 1 < b; k++) for (int g = 0; g < n; g++) {
    if (k == f[g].name || !sign(w, k + 1, '(') || !same_word(w, k, word_at(w, f[g].name)) || !word_in(w, f[g].open, f[g].end, "yield")) continue;
    for (int i = f[g].open; i < f[g].end; i++) if ((same_word(w, i, "while") && same_word(w, i + 2, "true")) || (same_word(w, i, "for") && pair(w, i + 2, ";;"))) return true;
  }
  return false;
}
static char *taken_while(Words *w) { /* xs.TakeWhile(x=>x<6): int while_=0;foreach(var x in xs){if(!(x<6))break;while_++;}, and then xs.Take(while_) */
  for (int i = 2; i + 5 < w->n; i++) {
    bool skip = same_word(w, i, "SkipWhile");
    if (!(skip || same_word(w, i, "TakeWhile")) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (a < 0 || c >= w->n || next_comma(w, i + 2, c) < c) continue;
    bool arrow = pair(w, i + 3, "=>");
    if (arrow ? sign(w, i + 5, '{') : !plain_path(w, i + 2, c)) continue;
    if (!arrow && !of_the_program(w, c - 1) && !same_word(w, i + 2, "char")) continue;
    if (same_word(w, a - 1, "new")) a--;
    char *T = guess(w, a, i - 1);
    if (!T || endless_of(w, a, i)) continue;
    T = no_ask(T);
    if (!(strstr(T, "[]") || has_front(T, "List<") || has_front(T, "IEnumerable<") || has_front(T, "IReadOnlyList<") || has_front(T, "IList<") || has_front(T, "IOrderedEnumerable<"))) continue;
    int s = its_statement(w, i);
    if (s < 0) { /* int F()=>xs.TakeWhile(..).Count(); */
      static Thrower f[400];
      int n = functions_of(w, f, 400);
      for (int g = 0; g < n; g++) if (i > f[g].c && i < f[g].end && pair(w, f[g].c + 1, "=>") && !f[g].maker && !same_word(w, f[g].type, "void")) {
        int z = find_sign(w, f[g].c + 1, w->n, ';');
        if (z < i) continue;
        nhabits = 0;
        cut_words(w, f[g].c + 1, z + 1, fmt("{return %s;}", part(w, f[g].c + 3, z)));
        return with_habits(w->s);
      }
      continue;
    }
    if (in_words(w, s, (const char *const[]){"while", "for", "do", "else", 0}) || !before_plain(w, s, a) || (same_word(w, s, "if") && same_word(w, s - 1, "else"))) continue;
    if (same_word(w, s, "foreach") && closing(w, s + 1, w->n) < i) continue;
    bool bare = bare_place(w, s), path = plain_path(w, a, i - 1);
    int z = statement_end(w, s, w->n);
    if (bare && sign(w, s, 'a') && !in_words(w, s, (const char *const[]){"return", "if", "foreach", 0}) && same_word(w, s, "var")) continue;
    char *X = path ? part(w, a, i - 1) : free_name(w, "all_"), *many = free_name(w, "while_"), *x = free_name(w, "each_");
    char *when = arrow ? named_anew(part(w, i + 5, c), word_at(w, i + 2), x) : fmt("%s(%s)", part(w, i + 2, c), x);
    nhabits = 0;
    if (bare) cut_words(w, z, z, "}");
    cut_words(w, i, c + 1, fmt("%s(%s)", skip ? "Skip" : "Take", many));
    if (!path) cut_words(w, a, i - 1, X);
    cut_words(w, s, s, fmt("%s%sint %s=0;foreach(var %s in %s){if(!(%s))break;%s++;}", bare ? "{" : "", path ? "" : fmt("var %s=%s.ToList();", X, part(w, a, i - 1)), many, x, X, when, many));
    return with_habits(w->s);
  }
  return 0;
}
static char *said_as(char *t, char *C, char *x) { /* ((C)x).Name in a text: x.Name */
  static const char *const forms[] = {"((%s)%s!)", "((%s)%s)", "((%s) %s)", "(%s as %s)!", "(%s as %s)", 0};
  for (int k = 0; forms[k]; k++) {
    char *from = k < 3 ? fmt(forms[k], C, x) : fmt(forms[k], x, C), *at;
    while ((at = strstr(t, from))) t = fmt("%s%s%s", slice(t, 0, (int)(at - t)), x, at + strlen(from));
  }
  return t;
}
static void as_sender(Words *w, int a, int b, char *C, char *x) { /* the sender is a C already: ((C)sender).Name */
  for (int k = a; k < b; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *was = word_at(w, k), *now = said_as(was, C, x); if (!eq(was, now)) cut_words(w, k, k + 1, now); continue; }
    if (sign(w, k, '(') && same_word(w, k + 1, C) && sign(w, k + 2, ')') && same_word(w, k + 3, x)) { cut_words(w, k, k + 4 + sign(w, k + 4, '!'), x); k += 3; continue; }
    if (sign(w, k, '(') && same_word(w, k + 1, C) && sign(w, k + 2, '?') && sign(w, k + 3, ')') && same_word(w, k + 4, x)) { cut_words(w, k, k + 5, x); k += 4; continue; }
    if (same_word(w, k, x) && same_word(w, k + 1, "as") && same_word(w, k + 2, C)) { cut_words(w, k, k + 3, x); k += 2; }
  }
}
static char *its_handlers(Words *w) { /* class M{event EventHandler<int> Hit;}  void Show(object sender,int e): event Action<M,int> Hit;  void Show(M sender,int e) */
  static struct { char *name, *C; } ev[40];
  int n = 0;
  if (class_named(w, "EventHandler") >= 0) return 0;
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, "event") && same_word(w, i + 1, "EventHandler")) {
    int e = whole_type(w, i + 1, w->n);
    e += sign(w, e, '?');
    char *C = class_around(w, i);
    if (!C || n == 40 || !sign(w, e, 'a')) return 0;
    int cn = class_named(w, C);
    if (cn < 1 || !same_word(w, cn - 1, "class") || sign(w, cn + 1, '<')) return 0;
    ev[n].name = word_at(w, e); ev[n++].C = C;
  }
  if (!n) return 0;
  bool one = true;
  bool bare_args = false;
  for (int k = 1; k < n; k++) { one &= eq(ev[k].C, ev[0].C); for (int m = 0; m < k; m++) if (eq(ev[k].name, ev[m].name) && !eq(ev[k].C, ev[m].C)) return 0; }
  nhabits = 0;
  static Thrower f[400];
  int nf = functions_of(w, f, 400);
  for (int g = 0; g < nf; g++) { /* the handlers that have a name */
    int o = f[g].o;
    if (!same_word(w, o + 1, "object") || !(sign(w, o + 2, 'a') || (sign(w, o + 2, '?') && sign(w, o + 3, 'a')))) continue;
    int x = o + 2 + sign(w, o + 2, '?');
    char *C = 0;
    for (int k = 2; k + 3 < w->n; k++) {
      if (!same_word(w, k, word_at(w, f[g].name)) || k == f[g].name) continue;
      int q = k;
      while (q > 1 && sign(w, q - 1, '.') && sign(w, q - 2, 'a')) q -= 2;
      if (!sign(w, q - 1, '=') || !(sign(w, q - 2, '+') || sign(w, q - 2, '-')) || !sign(w, q - 3, 'a')) continue;
      for (int m = 0; m < n; m++) if (same_word(w, q - 3, ev[m].name)) { if (C && !eq(C, ev[m].C)) return 0; C = ev[m].C; }
    }
    if (!C) continue;
    cut_words(w, o + 1, x, C);
    as_sender(w, f[g].open, f[g].end, C, word_at(w, x));
  }
  for (int i = 1; i + 6 < w->n; i++) { /* m.Hit+=(s,e)=>..; */
    if (!sign(w, i, '+') || !sign(w, i + 1, '=') || !sign(w, i + 2, '(') || !sign(w, i - 1, 'a')) continue;
    char *C = 0;
    for (int m = 0; m < n; m++) if (same_word(w, i - 1, ev[m].name)) C = ev[m].C;
    int c = closing(w, i + 2, w->n), z = pair(w, c + 1, "=>") ? sign(w, c + 3, '{') ? closing(w, c + 3, w->n) : find_sign(w, c + 3, w->n, ';') : 0;
    if (!C || !z) continue;
    int x = i + 3;
    if (same_word(w, x, "object")) { x += 1 + sign(w, x + 1, '?'); cut_words(w, i + 3, x, C); }
    if (sign(w, x, 'a')) as_sender(w, c, z, C, word_at(w, x));
  }
  for (int i = 0; i + 1 < w->n; i++) {
    if (!same_word(w, i, "EventHandler")) continue;
    char *C = class_around(w, i);
    bool its = false;
    for (int m = 0; m < n; m++) its |= C && eq(C, ev[m].C);
    if (!its) { if (!one) return 0; C = ev[0].C; }
    int e = whole_type(w, i, w->n);
    if (sign(w, i + 1, '<')) cut_words(w, i, i + 2, fmt("Action<%s,", C));
    else { cut_words(w, i, i + 1, fmt("Action<%s,EventArgs>", C)); bare_args = true; }
    (void)e;
  }
  for (int i = 0; i + 1 < w->n; i++) {
    if (!same_word(w, i, "EventArgs")) continue;
    if (sign(w, i - 1, ':') && sign(w, i - 2, 'a') && same_word(w, i - 3, "class")) { cut_words(w, i - 1, i + 1, sign(w, i + 1, ',') ? ":" : ""); if (sign(w, i + 1, ',')) cut_words(w, i + 1, i + 2, ""); continue; }
    bare_args = true;
    if (sign(w, i + 1, '.') && same_word(w, i + 2, "Empty")) cut_words(w, i, i + 3, "new EventArgs()");
  }
  if (bare_args && class_named(w, "EventArgs") < 0) { int m = 0, top = 0; for (; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; } cut_words(w, top, top, "class EventArgs{public override string ToString(){return \"System.EventArgs\";}}\n"); }
  return with_habits(w->s);
}
static int head_of(Words *w, int k) { while (k > 1 && sign(w, k - 1, '.') && sign(w, k - 2, 'a')) k -= 2; return k; } /* a.b.k: a */
static char *dropped_handlers(Words *w) { /* m.Hit-=Show;: the names of the handlers stand next to them, and the last Show goes */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "event")) continue;
    int e = whole_type(w, i + 1, w->n);
    e += sign(w, e, '?');
    char *C = class_around(w, i), *N = word_at(w, e), *S = 0;
    int cn = C ? class_named(w, C) : -1;
    if (cn < 1 || !sign(w, e, 'a') || !sign(w, e + 1, ';')) continue;
    int o = find_sign(w, cn, w->n, '{'), at[200], n = 0;
    bool drops = false;
    for (int k = 1; k + 3 < w->n; k++) if (same_word(w, k, N) && (sign(w, k + 1, '-') || sign(w, k + 1, '+')) && sign(w, k + 2, '=')) { if (n == 200) return 0; at[n++] = k; drops |= sign(w, k + 1, '-'); }
    if (!drops || o >= w->n) continue;
    static Thrower f[400];
    int nf = functions_of(w, f, 400);
    char *name[200], *by[200];
    for (int q = 0; q < n; q++) {
      int k = at[q], h = k + 3, z = find_sign(w, k, w->n, ';');
      name[q] = ""; by[q] = 0;
      bool minus = sign(w, k + 1, '-');
      if (!plain_path(w, h, z)) { if (minus) return 0; continue; } /* a lambda: nobody can take it away */
      char *F = word_at(w, z - 1);
      int g = -1, many = 0;
      for (int m = 0; m < nf; m++) if (same_word(w, f[m].name, F) && !f[m].maker) { g = m; many++; }
      bool wanted = minus;
      for (int m = 0; m < n && !wanted; m++) wanted = sign(w, at[m] + 1, '-') && same_word(w, find_sign(w, at[m], w->n, ';') - 1, F);
      if (!wanted) continue;
      if (!many) { /* Action<int> h=x=>..;  in Main, which runs once */
        int in = around_it(f, nf, k), defs = 0;
        if (in < 0 || !same_word(w, f[in].name, "Main") || z != h + 1) return 0;
        for (int m = f[in].open; m < f[in].end; m++) if (same_word(w, m, F) && sign(w, m + 1, '=') && !pair(w, m + 1, "==")) defs++;
        if (defs != 1) return 0;
        name[q] = F;
        continue;
      }
      if (many != 1) return 0;
      name[q] = F;
      if (word_in(w, header_start(w, f[g].name), f[g].name, "static")) continue;
      int in = around_it(f, nf, f[g].name);
      if (in >= 0) { if (!same_word(w, f[in].name, "Main")) return 0; continue; } /* a function in Main */
      char *own = class_around(w, f[g].name);
      if (!own || (S && !eq(S, own))) return 0;
      S = own;
      by[q] = z == h + 1 ? "this" : part(w, h, z - 2);
    }
    if (S && !same_word(w, class_named(w, S) - 1, "class")) return 0;
    char *st = word_in(w, header_start(w, i), i + 1, "static") ? "static " : "";
    nhabits = 0;
    for (int q = 0; q < n; q++) {
      int k = at[q], s = head_of(w, k), z = find_sign(w, k, w->n, ';');
      char *X = s < k ? part(w, s, k) : "";
      bool lambda = pair(w, s - 2, "=>"), bare = bare_place(w, s) || lambda, its = false; /* void Off()=>s.Changed-=F; */
      for (int m = 0; m < nf; m++) its |= lambda && f[m].c == s - 3;
      char *B = S ? by[q] ? by[q] : "null" : 0, *more = S ? fmt("%s%sBy.Add(%s);", X, N, B) : "";
      if (sign(w, k + 1, '-')) cut_words(w, s, z + 1, fmt("%sDrop%s(\"%s\"%s%s);", X, N, name[q], S ? "," : "", S ? B : ""));
      else { if (bare) cut_words(w, s, s, "{"); cut_words(w, z + 1, z + 1, fmt("%s%sNames.Add(\"%s\");%s%s", X, N, name[q], more, bare ? "}" : "")); }
      if (its && sign(w, k + 1, '+')) cut_words(w, s - 2, s, "");
    }
    cut_words(w, o + 1, o + 1, fmt("public %sList<string> %sNames=new List<string>();%spublic %svoid Drop%s(string name%s){for(int i=%sNames.Count-1;i>=0;i--)if(%sNames[i]==name%s){%s.RemoveAt(i);%sNames.RemoveAt(i);%sreturn;}}", st, N,
      S ? fmt("public %sList<%s> %sBy=new List<%s>();", st, S, N, S) : "", st, N, S ? fmt(",%s by", S) : "", N, N, S ? fmt("&&ReferenceEquals(%sBy[i],by)", N) : "", N, N, S ? fmt("%sBy.RemoveAt(i);", N) : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *rows_in_brackets(Words *w) { /* new[,]{{1.5,2},{0,3}}: new double[,]{...} */
  nhabits = 0;
  for (int i = 0; i + 5 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '[') || !sign(w, i + 2, ',') || !sign(w, i + 3, ']') || !sign(w, i + 4, '{') || !sign(w, i + 5, '{')) continue;
    int c = closing(w, i + 4, w->n);
    char *T = 0;
    bool well = true;
    for (int o = i + 5; o < c && well; o = closing(w, o, c) + 2) {
      if (!sign(w, o, '{')) { well = false; break; }
      int z = closing(w, o, c);
      for (int a = o + 1; a < z && well; ) {
        int e = next_comma(w, a, z);
        char *t = guess(w, a, e);
        if (!t) well = false;
        else if (!T || eq(T, t)) T = t;
        else if (number_rank(T) && number_rank(t)) T = number_rank(t) > number_rank(T) ? t : T;
        else well = false;
        a = e + 1;
      }
    }
    if (well && T) cut_words(w, i + 1, i + 1, fmt(" %s", T));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *removed_in_between(Words *w) { /* case 1 when xs.Remove(s):  a&&xs.Remove(s): a function that says whether it was there */
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "Remove") || !of_it(w, i) || !sign(w, i + 1, '(') || of_the_program(w, i)) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (a < 1 || c == i + 2 || next_comma(w, i + 2, c) < c) continue;
    if (!same_word(w, a - 1, "when") && !pair(w, a - 2, "&&") && !pair(w, a - 2, "||") && !pair(w, c + 1, "&&") && !pair(w, c + 1, "||") && !sign(w, c + 1, '?')) continue;
    char *T = guess(w, a, i - 1);
    if (!T || !(has_front(no_ask(T), "List<") || has_front(no_ask(T), "IList<"))) continue;
    char *E = each_of(no_ask(T)), *H = 0;
    for (int k = 2; k + 3 < w->n && !H; k++) if (same_word(w, k, "static") && same_word(w, k + 1, "bool") && has_front(word_at(w, k + 2), "TakenOut") && sign(w, k + 3, '(')) { int m = comma_between(w, k + 4, closing(w, k + 3, w->n)); if (eq(close_up(part(w, k + 4, m - 1)), close_up(fmt("List<%s>", E)))) H = fmt("%s.%s", class_around(w, k), word_at(w, k + 2)); }
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    nhabits = 0;
    if (!H) {
      char *C = free_name(w, "Taking"), *F = free_name(w, "TakenOut");
      H = fmt("%s.%s", C, F);
      cut_words(w, top, top, fmt("static class %s{public static bool %s(List<%s> all,%s one){int at=all.IndexOf(one);if(at<0)return false;all.RemoveAt(at);return true;}}\n", C, F, E, E));
    }
    cut_words(w, a, c + 1, fmt("%s(%s,%s)", H, part(w, a, i - 1), part(w, i + 2, c)));
    return with_habits(w->s);
  }
  return 0;
}
static bool no_case(char *T, bool *set) { T = T ? no_ask(T) : 0; *set = T && has_front(T, "NoCaseSet"); return T && (*set || has_front(T, "NoCaseMap")); }
static char *no_case_use(Words *w, int from, int to) { /* one use of a table whose keys are the same in capitals: d[k] is d.All[d.Named(k)] */
  bool set;
  for (int i = from; i < to && i < w->n; i++) {
    nhabits = 0;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') {
      char *t = word_at(w, i);
      for (int a = 2; t[a]; a++) {
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        int cut = -1, e = hole_end(t, a, &cut);
        if (e < 0) break;
        char *x = slice(t, a + 1, cut);
        if (strpbrk(x, ".[")) {
          Words y = hole_words(w, i, x);
          char *now = i < y.n && sign(&y, i, '(') ? no_case_use(&y, i + 1, closing(&y, i, y.n)) : 0;
          if (now) { nhabits = 0; Habit h = {w->w[i].from + a + 1, w->w[i].from + cut, hole_after(w, i, now)}; ADD(habits_, nhabits, h); return with_habits(w->s); }
        }
        a = e;
      }
      continue;
    }
    if (sign(w, i, '[') && i > 0 && strchr("a])", w->w[i - 1].k)) { /* d[k] */
      int a = value_start(w, i), c = closing(w, i, w->n);
      if (a < 0 || a >= i || c >= w->n || !no_case(guess(w, a, i), &set) || set) continue;
      char *X = part(w, a, i);
      bool put_ = sign(w, c + 1, '=') && !sign(w, c + 2, '=') && !pair(w, c + 1, "=>");
      if (put_ && sign(w, c + 2, 'a') && sign(w, c + 3, '=') && !sign(w, c + 4, '=') && !pair(w, c + 3, "=>") && strchr(";{})", w->w[a - 1].k) && !word_in(w, i, c, word_at(w, c + 2))) { /* d[k]=l=new List<int>(); */
        int z = find_sign(w, c, w->n, ';');
        bool bare = bare_place(w, a);
        if (z < w->n) {
          cut_words(w, a, i + 1, fmt("%s%s;%s.All[%s.Kept(", bare ? "{" : "", part(w, c + 2, z), X, X));
          cut_words(w, c, c, ")");
          cut_words(w, c + 3, z + 1, bare ? ";}" : ";");
          return with_habits(w->s);
        }
      }
      cut_words(w, i, i + 1, fmt(".All[%s.%s(", X, put_ ? "Kept" : "Named"));
      cut_words(w, c, c, ")");
      return with_habits(w->s);
    }
    int a = -1, e = -1;
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && i > 0 && strchr("a])", w->w[i - 1].k)) {
      if (in_words(w, i + 1, (const char *const[]){"All", "Named", "Kept", "Drop", "Empty", "Put", "Has", "Of", "PutAll", 0})) continue;
      a = value_start(w, i);
      if (a < 0 || a >= i || !no_case(guess(w, a, i), &set)) continue;
      char *X = part(w, a, i);
      bool call = sign(w, i + 2, '(');
      int c = call ? closing(w, i + 2, w->n) : 0, m = call ? next_comma(w, i + 3, c) : 0;
      if (set) {
        const char *N = !call ? 0 : same_word(w, i + 1, "Add") ? "Put" : same_word(w, i + 1, "Contains") ? "Has" : same_word(w, i + 1, "Remove") ? "Drop" : same_word(w, i + 1, "Clear") ? "Empty" : 0;
        if (N && m == c) cut_words(w, i + 1, i + 2, N);
        else if (call && same_word(w, i + 1, "UnionWith")) { cut_words(w, i + 1, i + 2, "PutAll"); cut_words(w, c, c, ".ToList()"); }
        else cut_words(w, i, i, same_word(w, i + 1, "Count") && !call ? ".All" : ".All.Values");
      } else if (call && same_word(w, i + 1, "Remove") && m == c) cut_words(w, i + 1, i + 2, "Drop");
      else if (call && same_word(w, i + 1, "Clear")) cut_words(w, i + 1, i + 2, "Empty");
      else {
        bool puts_ = call && in_words(w, i + 1, (const char *const[]){"Add", "TryAdd", 0});
        if (puts_ || (call && in_words(w, i + 1, (const char *const[]){"ContainsKey", "TryGetValue", "GetValueOrDefault", 0}))) { cut_words(w, i + 3, i + 3, fmt("%s.%s(", X, puts_ ? "Kept" : "Named")); cut_words(w, m, m, ")"); }
        cut_words(w, i, i, ".All");
      }
      return with_habits(w->s);
    }
    if (in_words(w, i, (const char *const[]){"Join", "Concat", "AddRange", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { e = closing(w, i + 1, w->n); a = i + 2; for (int z; (z = next_comma(w, a, e)) < e;) a = z + 1; }
    else if (same_word(w, i, "in") && i > 2) { int o = opens_at(w, i - 1); if (o > 0 && sign(w, o, '(') && same_word(w, o - 1, "foreach")) { a = i + 1; e = closing(w, o, w->n); } }
    else if (same_word(w, i, "new") && in_words(w, i + 1, (const char *const[]){"List", "HashSet", "SortedSet", "Dictionary", "SortedDictionary", 0}) && sign(w, i + 2, '<')) { int o = whole_type(w, i + 1, w->n); if (sign(w, o, '(')) { a = o + 1; e = closing(w, o, w->n); } }
    if (a < 0 || e <= a || !no_case(guess(w, a, e), &set)) continue;
    cut_words(w, e, e, set ? ".All.Values" : ".All");
    return with_habits(w->s);
  }
  return 0;
}
static bool comparer_at(Words *w, int i) { return same_word(w, i, "StringComparer") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"OrdinalIgnoreCase", "InvariantCultureIgnoreCase", "CurrentCultureIgnoreCase", 0}) && sign(w, i + 3, ')') && (sign(w, i - 1, '(') || sign(w, i - 1, ',')); }
static char *table_plain(char *T) { /* IDictionary<string,int>?: Dictionary<string,int> */
  if (!T) return 0;
  T = no_ask(close_up(T));
  if (has_front(T, "IDictionary<")) T++;
  else if (has_front(T, "IReadOnlyDictionary<")) T += 9;
  return has_front(T, "Dictionary<string,") || eq(T, "HashSet<string>") ? T : 0;
}
static char *table_wanted(Words *w, int n) { /* the type of what new(...) at n is for: Dictionary<string,int> d=new(), d=new(), D P{get;}=new() */
  int set = n - 1;
  if (!sign(w, set, '=')) return 0;
  int x = set - 1;
  while (sign(w, x, '?')) x--;
  if (sign(w, x, '}')) { x = opens_at(w, x - 1) - 1; return x > 0 ? guess(w, x, x + 1) : 0; }
  int s = x;
  while (s > 0 && !strchr(";{}", w->w[s - 1].k)) s--;
  while (in_words(w, s, (const char *const[]){"public", "private", "internal", "protected", "static", "readonly", "using", 0})) s++;
  int t = s < x ? whole_type(w, s, w->n) : s; /* Job j=new(..) */
  if (t > s && t + sign(w, t, '?') == x && !same_word(w, s, "var")) return part(w, s, t);
  int a = value_start(w, x + 1);
  return a < 0 || a > x ? 0 : guess(w, a, x + 1);
}
static char *no_case_types(char *text, char **T, int n) { /* each Dictionary<string,int> of T is NoCaseMap1 now, the outer ones first */
  Words y = words_of(text), *w = &y;
  nhabits = 0;
  for (int i = 0; i + 1 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Dictionary", "IDictionary", "IReadOnlyDictionary", "HashSet", 0}) || !sign(w, i + 1, '<')) continue;
    int e = whole_type(w, i, w->n);
    if (sign(w, e - 1, '?')) e--;
    char *it = e > i ? table_plain(part(w, i, e)) : 0;
    for (int k = 0; k < n && it; k++) if (eq(it, T[k])) { cut_words(w, i, e, has_front(it, "HashSet") ? "NoCaseSet" : fmt("NoCaseMap%d", k + 1)); i = e - 1; break; }
  }
  return nhabits ? with_habits(w->s) : text;
}
static char *no_case_tables(Words *all) { /* what ignoring_case leaves: tables whose keys are asked for all at once too. a class of its own holds the keys as they were written first */
  Words two = *all, *w = &two;
  char *T[8];
  int n = 0, sites = 0;
  if (word_in(w, 0, w->n, "NoCaseSet") || word_in(w, 0, w->n, "NoCaseMap1")) return 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!comparer_at(w, i)) continue;
    int o = opens_at(w, i - 1), m = o - 1, from = -1;
    if (sign(w, i - 1, '(')) o = i - 1, m = o - 1;
    char *it = 0;
    if (same_word(w, m, "new")) it = table_wanted(w, m);
    else if (sign(w, m, '>')) { from = m; while (from > 0 && !same_word(w, from, "new") && !strchr(";{}=", w->w[from].k)) from--; if (same_word(w, from, "new")) it = part(w, from + 1, o); }
    else if (in_words(w, m, (const char *const[]){"ToHashSet", "ToDictionary", 0}) && of_it(w, m)) { int a = value_start(w, m - 1); it = a < 0 ? 0 : guess(w, a, i + 4); if (!it && same_word(w, m, "ToHashSet")) it = "HashSet<string>"; }
    else continue; /* Distinct, OrderBy: not a table */
    if (!(it = table_plain(it))) return 0;
    int k = 0;
    while (k < n && !eq(T[k], it)) k++;
    if (k == n) { if (n == 8) return 0; T[n++] = it; }
    sites++;
  }
  if (!sites) return 0;
  for (int i = 0; i + 2 < w->n; i++) { /* another one of this type that tells capitals apart: nothing is done */
    char *it = 0;
    int o = 0;
    if (same_word(w, i, "new") && sign(w, i + 1, '(')) { o = i + 1; it = table_wanted(w, i); if (!it && !sign(w, i - 1, '=') && closing(w, o, w->n) == o + 1) return 0; }
    else if (same_word(w, i, "new") && in_words(w, i + 1, (const char *const[]){"Dictionary", "HashSet", 0})) { o = whole_type(w, i + 1, w->n); it = part(w, i + 1, o); }
    else if (in_words(w, i, (const char *const[]){"ToHashSet", "ToDictionary", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { o = i + 1; int a = value_start(w, i - 1); it = a < 0 ? 0 : guess(w, a, closing(w, o, w->n) + 1); }
    if (!(it = table_plain(it))) continue;
    if (sign(w, o, '(') && comparer_at(w, closing(w, o, w->n) - 3)) continue;
    for (int k = 0; k < n; k++) if (eq(T[k], it)) return 0;
  }
  for (bool more = true; more;) {
    more = false;
    for (int i = 1; i + 3 < w->n && !more; i++) {
      if (!comparer_at(w, i)) continue;
      int o = sign(w, i - 1, '(') ? i - 1 : opens_at(w, i - 1), m = o - 1, c = i + 3, from = m, z = c;
      char *it = 0;
      if (same_word(w, m, "new")) it = table_wanted(w, m);
      else if (sign(w, m, '>')) { while (!same_word(w, from, "new")) from--; it = part(w, from + 1, o); }
      else if (in_words(w, m, (const char *const[]){"ToHashSet", "ToDictionary", 0})) { from = value_start(w, m - 1); it = guess(w, from, c + 1); if (!it) it = "HashSet<string>"; }
      else continue;
      if (!(it = table_plain(it)) || from < 0) return 0;
      int k = 0;
      while (k < n && !eq(T[k], it)) k++;
      if (k == n) return 0;
      bool set = has_front(it, "HashSet");
      char *C = set ? "NoCaseSet" : fmt("NoCaseMap%d", k + 1), *rest = o + 1 < i - 1 ? part(w, o + 1, i - 1) : 0, *as;
      if (sign(w, m, 'a') && !same_word(w, m, "new")) as = set && !rest ? fmt("%s.Of(%s.ToList())", C, part(w, from, m - 1)) : fmt("%s.Of(%s(%s)%s)", C, part(w, from, o), rest ? rest : "", set ? ".ToList()" : "");
      else if (rest) { if (sign(w, z + 1, '{')) return 0; as = fmt("%s.Of(%s%s)", C, rest, set ? ".ToList()" : ""); }
      else if (sign(w, z + 1, '{')) { z = closing(w, z + 1, w->n); as = set ? fmt("%s.Of(new List<string>%s)", C, part(w, c + 1, z + 1)) : fmt("%s.Of(new PlainTable%s()%s)", C, it + 10, part(w, c + 1, z + 1)); }
      else as = fmt("new %s()", C);
      nhabits = 0;
      cut_words(w, from, z + 1, as);
      two = words_of(with_habits(w->s));
      more = true;
    }
  }
  Buf b = {0};
  for (int k = 0; k < n; k++) {
    bool set = has_front(T[k], "HashSet");
    char *C = set ? "NoCaseSet" : fmt("NoCaseMap%d", k + 1), *V = set ? 0 : slice(T[k], 18, (int)strlen(T[k]) - 1);
    put(&b, fmt("class %s{public PlainTable<string,%s> All=new PlainTable<string,%s>();", C, set ? "string" : V, set ? "string" : V));
    if (set) put(&b, "public bool Put(string key){string low=key.ToLowerInvariant();if(All.ContainsKey(low))return false;All[low]=key;return true;}public bool Has(string key){return All.ContainsKey(key.ToLowerInvariant());}public bool Drop(string key){return All.Remove(key.ToLowerInvariant());}public void Empty(){All.Clear();}public void PutAll(List<string> from){foreach(string key in from)Put(key);}");
    else put(&b, "public PlainTable<string,string> Firsts=new PlainTable<string,string>();public string Named(string key){string low=key.ToLowerInvariant();if(Firsts.ContainsKey(low))return Firsts[low];return key;}public string Kept(string key){string low=key.ToLowerInvariant();if(!Firsts.ContainsKey(low))Firsts[low]=key;return Firsts[low];}public bool Drop(string key){string low=key.ToLowerInvariant();if(!Firsts.ContainsKey(low))return false;All.Remove(Firsts[low]);Firsts.Remove(low);return true;}public void Empty(){All.Clear();Firsts.Clear();}");
    if (set) put(&b, "public static NoCaseSet Of(List<string> from){var made=new NoCaseSet();foreach(string key in from)made.Put(key);return made;}}\n");
    else put(&b, fmt("public static %s Of(PlainTable<string,%s> from){var made=new %s();foreach(var kv in from)made.All[made.Kept(kv.Key)]=kv.Value;return made;}}\n", C, V, C));
  }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  nhabits = 0;
  cut_words(w, top, top, b.p);
  char *text = no_case_types(with_habits(w->s), T, n);
  Words y = words_of(text);
  nhabits = 0;
  for (int i = 0; i < y.n; i++) if (same_word(&y, i, "PlainTable")) cut_words(&y, i, i + 1, "Dictionary");
  text = with_habits(text);
  for (int turn = 0; turn < 400; turn++) {
    Words z = words_of(text);
    char *now = no_case_use(&z, 0, z.n);
    if (!now) break;
    text = now;
  }
  return text;
}
static char *swapped(char *t, const char *old, const char *now) { /* each old in the text t, where it is a whole name */
  Buf b = {0};
  size_t n = strlen(old);
  put(&b, "");
  for (int i = 0; t[i];) {
    if (!strncmp(t + i, old, n) && !name_sign(t[i + n]) && (!i || (!name_sign(t[i - 1]) && t[i - 1] != '.'))) { put(&b, now); i += (int)n; continue; }
    put(&b, slice(t, i, i + 1));
    i++;
  }
  return b.p;
}
static char *hole_form_; /* what stands behind the value in the { } that a step looks at: :0.00} */
static char *empty_shown_in(Words *w, int from, int to);
static char *like_its_type_in(Words *w, int from, int to);
/* what stands in a { } of $"..." with the whole text around it, as (x): a hundred steps ask for the same ones, one after the other, and each time all of it was read again */
static struct Holes_ { char *text; int n, used; struct Hole_ { int i; char *x; Words y; } *all; } holes_[4];
static Words hole_words(Words *w, int i, const char *x) {
  static int now;
  int k = 0, old = 0, at = w->w[i].from;
  for (; k < 4 && !eq(holes_[k].text, w->s); k++) if (holes_[k].used < holes_[old].used) old = k;
  if (k == 4) { /* another text: the oldest one goes. what is nested has one of its own */
    for (int q = 0; q < 4; q++) if (holes_[q].used < holes_[old].used) old = q;
    struct Holes_ *h = &holes_[k = old];
    for (int q = 0; q < h->n; q++) { free(h->all[q].x); free(h->all[q].y.w); free(h->all[q].y.s); }
    free(h->text);
    free(h->all);
    *h = (struct Holes_){fmt("%s", w->s), 0, 0, 0};
  }
  struct Holes_ *h = &holes_[k];
  h->used = ++now;
  for (int q = 0; q < h->n; q++) if (h->all[q].i == i && eq(h->all[q].x, x)) return h->all[q].y;
  size_t n = strlen(w->s), m = strlen(x);
  char *s = need(n + m + 3);
  memcpy(s, w->s, (size_t)at);
  s[at] = '(';
  memcpy(s + at + 1, x, m);
  s[(size_t)at + 1 + m] = ')';
  memcpy(s + at + 2 + m, w->s + at, n - (size_t)at);
  struct Hole_ one = {i, fmt("%s", x), words_of(s)};
  ADD(h->all, h->n, one);
  return one.y;
}
static char *hole_after(Words *w, int i, const char *now) { int at = w->w[i].from; return slice(now, at + 1, (int)(strlen(now) - strlen(w->s + at)) - 1); } /* what a step made of the x of hole_words */
static char *in_holes(Words *w, int i, char *(*step)(Words *, int, int)) { /* a step for what stands in the { } of $"..." too. 0: nothing changed */
  char *t = word_at(w, i);
  for (int a = 2; t[a]; a++) {
    if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
    if (t[a] != '{') continue;
    int cut = -1, e = hole_end(t, a, &cut);
    if (e < 0) return 0;
    char *x = slice(t, a + 1, cut);
    if (strpbrk(x, "(.[*/%+-<>") || (step == empty_shown_in && t[cut] == ':') || step == like_its_type_in) {
      Words y = hole_words(w, i, x);
      hole_form_ = slice(t, cut, e);
      char *now = i < y.n && sign(&y, i, '(') ? step(&y, i + 1, closing(&y, i, y.n)) : 0;
      if (now) { nhabits = 0; Habit h = {w->w[i].from + a + 1, w->w[i].from + cut, hole_after(w, i, now)}; ADD(habits_, nhabits, h); return with_habits(w->s); }
    }
    a = e;
  }
  return 0;
}
static char *no_case_list(Words *w, int from, int to) { /* xs.Distinct(StringComparer.OrdinalIgnoreCase), xs.OrderBy(x=>x,StringComparer.OrdinalIgnoreCase), xs.Contains(x,StringComparer.OrdinalIgnoreCase) */
  for (int i = from; i + 3 < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = strstr(word_at(w, i), "IgnoreCase)") ? in_holes(w, i, no_case_list) : 0; if (now) return now; continue; }
    if (!comparer_at(w, i)) continue;
    int o = sign(w, i - 1, '(') ? i - 1 : opens_at(w, i - 1), m = o - 1, c = i + 3;
    if (!of_it(w, m)) continue;
    char *x = free_name(w, "text_");
    nhabits = 0;
    if (same_word(w, m, "Distinct") && o == i - 1) cut_words(w, m, c + 1, fmt("DistinctBy(%s=>%s.ToLowerInvariant())", x, x));
    else if (same_word(w, m, "Contains") && o < i - 1) cut_words(w, m, c + 1, fmt("Any(%s=>%s.ToLowerInvariant()==(%s).ToLowerInvariant())", x, x, part(w, o + 1, i - 1)));
    else if (in_words(w, m, (const char *const[]){"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", 0}) && sign(w, o + 1, 'a') && pair(w, o + 2, "=>") && !sign(w, o + 4, '{') && o + 4 < i - 1) {
      bool path = plain_path(w, o + 4, i - 1);
      if (!path) cut_words(w, o + 4, o + 4, "(");
      cut_words(w, i - 1, i - 1, path ? ".ToUpper()" : ").ToUpper()");
      cut_words(w, i + 2, i + 3, "Ordinal");
    } else if (same_word(w, m, "GroupBy") && sign(w, o + 1, 'a') && pair(w, o + 2, "=>") && !sign(w, o + 4, '{') && next_comma(w, o + 1, c) == i - 1) { /* g.Key is the one that came first */
      char *p = word_at(w, o + 1), *K = part(w, o + 4, i - 1);
      bool loop = sign(w, c + 1, ')') && opens_at(w, c) > 4 && same_word(w, opens_at(w, c) - 1, "foreach") && same_word(w, value_start(w, m - 1) - 1, "in") && sign(w, value_start(w, m - 1) - 2, 'a'), well = loop;
      if (loop) {
        char *g = word_at(w, value_start(w, m - 1) - 2), *first = named_anew(K, p, fmt("%s.First()", g));
        int z = statement_end(w, c + 2, w->n);
        for (int k = c + 2; k < z; k++) {
          if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = word_at(w, k), *now = swapped(t, fmt("%s.Key", g), first); if (!eq(t, now)) cut_words(w, k, k + 1, now); }
          else if (same_word(w, k, g) && sign(w, k + 1, '.') && same_word(w, k + 2, "Key")) cut_words(w, k, k + 3, first);
        }
      } else for (int d = c + 1; sign(w, d, '.') && sign(w, d + 1, 'a') && sign(w, d + 2, '(');) {
        int z = closing(w, d + 2, w->n);
        for (int k = d + 3; k < z; k++) {
          int v = next_comma(w, k, z);
          if (sign(w, k, 'a') && pair(w, k + 1, "=>")) {
            char *g = word_at(w, k), *first = named_anew(K, p, fmt("%s.First()", g));
            for (int q = k + 3; q < v; q++) {
              if (sign(w, q, '"') && w->s[w->w[q].from] == '$') { char *t = word_at(w, q), *now = swapped(t, fmt("%s.Key", g), first); if (!eq(t, now)) cut_words(w, q, q + 1, now); }
              else if (same_word(w, q, g) && sign(w, q + 1, '.') && same_word(w, q + 2, "Key")) cut_words(w, q, q + 3, strchr("{,", w->w[q - 1].k) && strchr(",}", w->w[q + 3].k) ? fmt("Key=%s", first) : first);
            }
          }
          k = v;
        }
        well = in_words(w, d + 1, (const char *const[]){"Select", "ToDictionary", "SelectMany", 0});
        if (well || !in_words(w, d + 1, (const char *const[]){"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", 0})) break;
        d = z + 1;
      }
      if (!well) continue;
      if (!plain_path(w, o + 4, i - 1)) cut_words(w, o + 4, o + 4, "(");
      cut_words(w, i - 1, c, plain_path(w, o + 4, i - 1) ? ".ToLowerInvariant()" : ").ToLowerInvariant()");
    } else continue;
    return with_habits(w->s);
  }
  return 0;
}
static char *no_case_lists(Words *w) { return no_case_list(w, 1, w->n); }
static char *no_case_all(Words *w) { /* the small way where it is enough for all of them, or the classes for all of them */
  char *t = 0, *now;
  Words z = *w;
  while ((now = ignoring_case(&z))) { t = now; z = words_of(t); }
  bool left = false;
  for (int i = 1; i + 3 < z.n; i++) left |= comparer_at(&z, i);
  if (t && !left) return t;
  now = no_case_tables(w);
  return now ? now : t;
}
static char *set_made(Words *w) { /* xs.Where(...).ToHashSet(): new HashSet<string>(xs.Where(...)) */
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "ToHashSet") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, ')')) continue;
    int a = value_start(w, i - 1);
    if (a < 0 || a >= i - 1) continue;
    char *T = guess(w, a, i - 1), *E = T ? eq(no_ask(T), "string") ? "char" : each_of(no_ask(T)) : 0;
    if ((!E || eq(E, "var")) && sign(w, a - 1, '=')) { T = table_wanted(w, a); T = T ? no_ask(close_up(T)) : 0; E = T && has_front(T, "HashSet<") ? type_arg(T, 0) : 0; }
    if (!E || eq(E, "var")) continue;
    nhabits = 0;
    cut_words(w, a, a, fmt("new HashSet<%s>(", close_up(E)));
    cut_words(w, i - 1, i + 3, ")");
    return with_habits(w->s);
  }
  return 0;
}
static char *group_first_shown(Words *w) { /* g.First()+g.Count() of a group of strings: $"{g.First()}"+g.Count(). later on nobody knows that it is a text */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"First", "Last", "Min", "Max", 0}) || !sign(w, i - 1, '.') || !sign(w, i - 2, 'a') || of_it(w, i - 2) || !sign(w, i + 1, '(') || !sign(w, i + 2, ')')) continue;
    bool named = i > 5 && sign(w, i - 3, '=') && sign(w, i - 4, 'a') && same_word(w, i - 5, "var") && sign(w, i + 3, ';');
    if (!named && !(sign(w, i + 3, '+') && !sign(w, i + 4, '+') && !sign(w, i + 4, '=')) && !(sign(w, i - 3, '+') && !sign(w, i - 4, '+'))) continue;
    char *G = guess(w, i - 2, i - 1), *T = G && has_front(G, "IGrouping<") ? guess(w, i - 2, i + 3) : 0;
    if (!T || !eq(T, "string")) continue;
    nhabits = 0;
    if (named) cut_words(w, i - 5, i - 4, "string");
    cut_words(w, i - 2, i + 3, fmt("$\"{%s}\"", part(w, i - 2, i + 3)));
    return with_habits(w->s);
  }
  return 0;
}
static char *sets_met(Words *w) { /* both.IntersectWith(new[]{"b","c"}): var other=new HashSet<string>(new[]{"b","c"});both.IntersectWith(other); */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"IntersectWith", "ExceptWith", "SymmetricExceptWith", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), s = its_statement(w, i);
    char *S = a < 0 ? 0 : guess(w, a, i - 1), *T = S ? guess(w, i + 2, c) : 0;
    if (s < 0 || !S || !has_front(no_ask(S), "HashSet<") || !sign(w, c + 1, ';')) continue;
    char *E = type_arg(no_ask(S), 0), *mine = part(w, a, i - 1);
    bool there = sign(w, i + 2, 'a') && c == i + 3 && T && has_front(no_ask(T), "HashSet<"), even = same_word(w, i, "SymmetricExceptWith");
    if (there && !even) continue;
    if (!there && same_word(w, i, "ExceptWith")) continue;
    char *o = there ? word_at(w, i + 2) : free_name(w, "met"), *x = free_name(w, "each_");
    nhabits = 0;
    cut_words(w, s, c + 2, fmt("{%s%s}", there ? "" : fmt("var %s=new HashSet<%s>(%s);", o, E, part(w, i + 2, c)),
      even ? fmt("foreach(var %s in %s){if(!%s.Remove(%s)){%s.Add(%s);}}", x, o, mine, x, mine, x) : fmt("%s.IntersectWith(%s);", mine, o)));
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_there(Words *w, int o, int k) { /* the type of parameter k of what is called at the ( o: F(..), new C(..), and new(..) that a function gives back */
  static Thrower f[400];
  int n = functions_of(w, f, 400), at = o - 1;
  char *N = sign(w, at, 'a') ? word_at(w, at) : 0, *found = 0;
  if (!N) return 0;
  bool maker = same_word(w, at, "new") || same_word(w, at - 1, "new");
  if (same_word(w, at, "new")) { /* =>new(xs)  return new(xs); */
    int in = around_it(f, n, at);
    if (in < 0 || !(same_word(w, at - 1, "return") || pair(w, at - 2, "=>")) || f[in].type == f[in].name) return 0;
    N = no_ask(close_up(part(w, f[in].type, f[in].name)));
  }
  int c = closing(w, o, w->n), many = 0;
  for (int a = o + 1; a < c; a = next_comma(w, a, c) + 1) many++;
  for (int q = 1; q + 2 < w->n; q++) { /* functions_of does not see one that gives a tuple */
    if (!same_word(w, q, N) || !sign(w, q + 1, '(') || of_it(w, q)) continue;
    int fc = closing(w, q + 1, w->n), b = fc + 1;
    if (!(sign(w, b, '{') || pair(w, b, "=>") || (maker && sign(w, b, ':')))) continue;
    char *C = class_around(w, q);
    if ((C && eq(C, N)) != maker) continue;
    if (!maker && !(strchr(">]?)", w->w[q - 1].k) || (sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"new", "return", "in", "else", "await", "throw", 0})))) continue;
    int a = q + 2, had = 0;
    char *T = 0;
    while (a < fc) {
      int z = comma_between(w, a, fc), v = a;
      while (in_words(w, v, (const char *const[]){"params", "this", "in", 0})) v++;
      int e = whole_type(w, v, z);
      if (had == k && e > v) T = close_up(part(w, v, e));
      had++;
      a = z + 1;
    }
    if (had != many) continue;
    if (found) return 0;
    found = T;
  }
  return found;
}
static char *deeper_call(Words *w) { /* foreach(var (a,b) in F(new(){("b",1)})): var given=F(new(){("b",1)});foreach(var (a,b) in given) */
  for (int i = 0; i + 8 < w->n; i++) {
    if (!same_word(w, i, "foreach") || !sign(w, i + 1, '(') || !same_word(w, i + 2, "var") || !sign(w, i + 3, '(')) continue;
    int in = closing(w, i + 3, w->n) + 1, c = closing(w, i + 1, w->n), s = its_statement(w, i);
    if (!same_word(w, in, "in") || s != i || !sign(w, c - 1, ')')) continue;
    bool has = false;
    for (int k = in + 1; k + 1 < c; k++) has |= same_word(w, k, "new") && sign(w, k + 1, '(');
    if (!has) continue;
    bool bare = bare_place(w, s);
    char *x = free_name(w, "given");
    nhabits = 0;
    cut_words(w, i, i, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, in + 1, c)));
    cut_words(w, in + 1, c, x);
    if (bare) { int e = statement_end(w, i, w->n); cut_words(w, e, e, "}"); }
    return with_habits(w->s);
  }
  return 0;
}
static char *set_of_itself(Words *w) { /* s=new HashSet<int>(xs.Where(x=>s.Contains(x))): var kept=...;s=kept; */
  for (int i = 2; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "HashSet") || !sign(w, i - 1, '=')) continue;
    int o = whole_type(w, i + 1, w->n), s = its_statement(w, i);
    if (s < 0 || !sign(w, o, '(') || !plain_path(w, s, i - 1)) continue;
    int c = closing(w, o, w->n);
    if (!sign(w, c + 1, ';') || !word_in(w, o, c, word_at(w, i - 2))) continue;
    bool bare = bare_place(w, s);
    char *x = free_name(w, "kept");
    nhabits = 0;
    cut_words(w, s, c + 2, fmt("%svar %s=%s;%s=%s;%s", bare ? "{" : "", x, part(w, i, c + 1), part(w, s, i - 1), x, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *new_asked(Words *w) { /* F(new(){("b",1)}), where F(List<(string K,int V)> xs): F(new List<(string K,int V)>(){("b",1)}) */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !sign(w, i + 2, ')') || !sign(w, i + 3, '{') || !strchr("([{", w->w[i + 4].k) || !strchr("(,", w->w[i - 1].k)) continue;
    int o = sign(w, i - 1, '(') ? i - 1 : opens_at(w, i - 1), k = 0;
    if (o < 1 || !sign(w, o, '(')) continue;
    for (int q = o + 1, e; (e = next_comma(w, q, closing(w, o, w->n))) < i; q = e + 1) k++;
    char *P = asked_there(w, o, k);
    if (P && has_front(no_ask(P), "IDictionary<")) P++;
    if (!P || !(sign(w, i + 4, '(') ? has_front(P, "List<(") : has_front(P, "Dictionary<"))) continue;
    nhabits = 0;
    cut_words(w, i, i + 1, fmt("new %s", no_ask(P)));
    return with_habits(w->s);
  }
  return 0;
}
static char *delegates_plain(Words *w) { /* delegate string Handler(string a);: Func<string,string>, wherever Handler stands */
  for (int i = 0; i + 4 < w->n; i++) {
    if (!same_word(w, i, "delegate") || !sign(w, i + 1, 'a')) continue;
    int t = whole_type(w, i + 1, w->n);
    if (!sign(w, t, 'a') || !sign(w, t + 1, '(')) continue;
    int c = closing(w, t + 1, w->n);
    if (!sign(w, c + 1, ';')) continue;
    char *N = word_at(w, t), *R = part(w, i + 1, t);
    Buf b = {0};
    int n = 0;
    bool well = true;
    put(&b, "");
    for (int a = t + 2; a < c && well; n++) {
      int z = comma_between(w, a, c), e = whole_type(w, a, z);
      if (in_words(w, a, (const char *const[]){"ref", "out", "in", "params", 0}) || e + 1 != z) well = false;
      put(&b, fmt("%s%s", n ? "," : "", part(w, a, e)));
      a = z + 1;
    }
    for (int k = 0; k + 1 < w->n && well; k++) if (k != t && same_word(w, k, N) && !(same_word(w, k - 1, N) || (of_it(w, k) && !sign(w, k + 1, 'a'))) && (of_it(w, k) || !(sign(w, k + 1, 'a') || strchr(">[],?)", w->w[k + 1].k)))) well = false;
    if (!well) continue;
    bool none = eq(R, "void");
    char *F = none ? n ? fmt("Action<%s>", b.p) : "Action" : fmt("Func<%s%s%s>", b.p, n ? "," : "", R);
    nhabits = 0;
    cut_words(w, header_start(w, i), c + 2, "");
    for (int k = 0; k < w->n; k++) if ((k < i || k > c) && same_word(w, k, N) && !same_word(w, k - 1, N) && !of_it(w, k)) cut_words(w, k, k + 1, F); /* (string M,Handler Handler): the second one is a name */
    return with_habits(w->s);
  }
  return 0;
}
static int sign_strength(Words *w, int i) { return strchr("*/%", w->w[i].k) ? 3 : strchr("+-", w->w[i].k) ? 2 : strchr("<>", w->w[i].k) ? 1 : 0; }
static bool maker_throws(Words *w, Thrower *f, int n, int a, int b, const char *C) { /* new(1,2) or new F(1,2) in there, and that constructor can throw */
  bool made = false;
  for (int k = a; k < b; k++) made |= same_word(w, k, "new") && (sign(w, k + 1, '(') || same_word(w, k + 1, C));
  for (int k = 0; k < n && made; k++) if (same_word(w, f[k].name, C) && f[k].type == f[k].name && word_in(w, f[k].open, f[k].end, "throw")) return true;
  return false;
}
static struct { char *op, *name, *from, *A, *B, *C; bool sure, well; } turned_; /* the operator that thrown_operators is at */
static char *turned_operator(Words *y, int lo, int hi) { /* the first a+b of it that is found: F.Plus(a,b) */
  for (int k = lo > 2 ? lo : 2; k + 1 < y->n && k < hi; k++) {
    if (sign(y, k, '"') && y->s[y->w[k].from] == '$' && strstr(word_at(y, k), turned_.op)) { char *now = in_holes(y, k, turned_operator); if (now) return now; continue; }
    if (!same_word(y, k, turned_.op) && !sign(y, k, *turned_.op)) continue;
    if (same_word(y, k - 1, "operator") || pair(y, k - 1, "=>") || pair(y, k, "->") || !strchr("a)]0\"}", y->w[k - 1].k)) continue;
    bool set = sign(y, k + 1, '=') && !strchr("<>", *turned_.op);
    int v = k + 1 + set, a = value_start(y, k), e = v;
    if (!set) { e = value_end(y, v, y->n); while (e > v && e < y->n && strchr("*/%+-", y->w[e].k) && !sign(y, e + 1, '=') && sign_strength(y, e) > sign_strength(y, k)) { int more_ = value_end(y, e + 1, y->n); if (more_ <= e + 1) break; e = more_; } } /* t+p*q */
    else while (e < y->n && !strchr(";,)", y->w[e].k)) e = strchr("([{", y->w[e].k) ? closing(y, e, y->n) + 1 : e + 1; /* for(;n>0;n/=2,b*=b) */
    if (a < 0 || a >= k || e <= v) continue;
    while (same_word(y, a - 1, "new")) a--;
    bool cast = a > 3 && sign(y, a - 1, ')') && sign(y, a - 3, '(') && same_word(y, a - 2, turned_.C) && !sign(y, a - 4, 'a'); /* (F)3/6 */
    if (cast) a -= 3;
    while (!cast && !set && a > 2 && sign_strength(y, a - 1) > 1 && sign_strength(y, a - 1) >= sign_strength(y, k) && strchr("a)]0", y->w[a - 2].k)) { int more_ = value_start(y, a - 1); if (more_ < 0 || more_ >= a) break; a = more_; while (same_word(y, a - 1, "new")) a--; } /* x*2+x */
    if (!set && a > 0 && sign_strength(y, a - 1) >= sign_strength(y, k) && !pair(y, a - 2, "=>")) continue;
    if (!set && e < y->n && sign_strength(y, e) > sign_strength(y, k)) continue;
    char *L = cast ? turned_.C : guess(y, a, k), *R = guess(y, v, e);
    if (!turned_.sure && (!L || !R)) { char *K = L ? L : R; if (!K || eq(no_ask(close_up(K)), turned_.A) || eq(no_ask(close_up(K)), turned_.B) || (turned_.from && eq(close_up(K), turned_.from))) turned_.well = false; }
    if (!L || !R) continue;
    bool turnL = turned_.from && eq(turned_.A, turned_.C) && eq(close_up(L), turned_.from), turnR = turned_.from && eq(turned_.B, turned_.C) && eq(close_up(R), turned_.from);
    if (turnL && turnR) continue;
    if (!(turnL || eq(no_ask(close_up(L)), turned_.A)) || !(turnR || eq(no_ask(close_up(R)), turned_.B))) continue;
    nhabits = 0;
    if ((turnL && !set) || turnR || (cast && turned_.from && !set)) { /* 1+half: Plus(F.op_from_int_F(1),half) */
      char *turn_ = fmt("%s.op_from_%s_%s", turned_.C, op_type(turned_.from), op_type(turned_.C)), *l = part(y, a, k), *r_ = part(y, v, e);
      if (cast) l = fmt("%s(%s)", turn_, part(y, a + 3, k));
      if (turnL) l = fmt("%s(%s)", turn_, l);
      if (turnR) r_ = fmt("%s(%s)", turn_, r_);
      cut_words(y, a, e, set ? fmt("%s=%s.%s(%s,%s)", part(y, a, k), turned_.C, turned_.name, l, r_) : fmt("%s.%s(%s,%s)", turned_.C, turned_.name, l, r_));
      return with_habits(y->s);
    }
    if (turnL) continue;
    cut_words(y, a, e, set ? fmt("%s=%s.%s(%s,%s)", part(y, a, k), turned_.C, turned_.name, part(y, a, k), part(y, v, e)) : fmt("%s.%s(%s,%s)", turned_.C, turned_.name, part(y, a, k), part(y, v, e)));
    return with_habits(y->s);
  }
  return 0;
}
static char *thrown_operators(Words *w) { /* an operator that can throw: a*b is Matrix.Times(a,b), a function like the others */
  static const char *const names[][2] = {{"*", "Times"}, {"/", "DividedBy"}, {"%", "RestOf"}, {"+", "Plus"}, {"-", "Minus"}, {"<", "Under"}, {">", "Above"}, {0, 0}};
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "operator") || !strchr("*/%+-<>", w->w[i + 1].k) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = comma_between(w, i + 3, c), body = c + 1, z;
    if (m >= c) continue;
    if (sign(w, body, '{')) z = closing(w, body, w->n);
    else if (pair(w, body, "=>")) z = find_sign(w, body, w->n, ';');
    else continue;
    Thrower f[256];
    int n = functions_of(w, f, 256);
    char *A = close_up(part(w, i + 3, m - 1)), *B = close_up(part(w, m + 1, c - 1)), *C = class_around(w, i), *op = part(w, i + 1, i + 2), *name = 0, *from = 0;
    if (!C) continue;
    bool sure = leaves_with(w, f, n, body + 1, z, false);
    for (int k = 0; k + 4 < w->n; k++) if (same_word(w, k, "implicit") && same_word(w, k + 2, C) && sign(w, k + 3, '(')) from = from ? "" : close_up(part(w, k + 4, closing(w, k + 3, w->n) - 1));
    if (from && !*from) from = 0; /* several */
    if (!sure && !(from && maker_throws(w, f, n, body, z, C))) continue;
    for (int k = 0; names[k][0]; k++) if (eq(names[k][0], op)) name = free_name(w, strstr(w->s, "ecimal") ? fmt("%sOf%s", names[k][1], C) : names[k][1]); /* Decimal gets a Plus too */
    nhabits = 0;
    cut_words(w, i, i + 2, name);
    char *text = with_habits(w->s);
    turned_.op = op; turned_.name = name; turned_.from = from; turned_.A = A; turned_.B = B; turned_.C = C; turned_.sure = sure; turned_.well = true;
    for (int turn = 0; turn < 200; turn++) {
      Words two = words_of(text), *y = &two;
      bool more = false;
      char *now = turned_operator(y, 0, y->n);
      if (now) { text = now; more = true; }
      if (!more) break;
    }
    if (!turned_.well) continue;
    return text;
  }
  return 0;
}
static char *clone_typed(Words *w) { /* var a=(double[,])m.Clone();: double[,] a=(double[,])m.Clone(); */
  nhabits = 0;
  for (int i = 0; i + 8 < w->n; i++) {
    if (!same_word(w, i, "var") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '=') || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), z = find_sign(w, c, w->n, ';');
    if (c < i + 7 || !sign(w, c - 1, ']') || !sign(w, z - 1, ')') || !same_word(w, z - 3, "Clone")) continue;
    cut_words(w, i, i + 1, fmt("%s ", part(w, i + 4, c)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *none_given(Words *w) { /* F(int[] xs,Func<int,bool>? only=null) where only is asked as only?.Invoke(x)??true, only==null||only(x): F(xs,x=>true) is what F(xs) says */
  Thrower f[256];
  int n = functions_of(w, f, 256);
  for (int q = 0; q < n; q++) {
    int c = f[q].c, a = f[q].o + 1, at = 0;
    for (int z; a < c; a = z + 1, at++) {
      z = comma_between(w, a, c);
      int e = whole_type(w, a, z);
      e += sign(w, e, '?') != 0;
      if (e <= a || e + 3 != z || !sign(w, e, 'a') || !sign(w, e + 1, '=') || !same_word(w, e + 2, "null") || !in_words(w, a, (const char *const[]){"Func", "Action", "Predicate", 0})) continue;
      if (z != c) break; /* only the last one */
      char *x = word_at(w, e), *V = 0, *T = no_ask(close_up(part(w, a, e)));
      bool act = same_word(w, a, "Action"), well = true;
      int uses = 0, many = 0, same = 0;
      for (int k = 0; k < n; k++) same += same_word(w, f[k].name, word_at(w, f[q].name));
      if (same != 1) break;
      if (sign(w, a + 1, '<')) { int g = e - 1 - sign(w, e - 1, '?'); for (int k = a + 2, y; k < g; k = y + 1) { y = comma_between(w, k, g); many++; } }
      if (!act && !same_word(w, a, "Predicate")) many--;
      nhabits = 0;
      for (int k = f[q].open; k < f[q].end && well; k++) {
        if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, x)) { well = false; break; }
        if (!same_word(w, k, x) || of_it(w, k)) continue;
        uses++;
        char *said = 0;
        if (sign(w, k + 1, '?') && sign(w, k + 2, '.') && same_word(w, k + 3, "Invoke") && sign(w, k + 4, '(')) { /* only?.Invoke(x)??true  seen?.Invoke(x); */
          int y = closing(w, k + 4, w->n);
          cut_words(w, k + 1, k + 4, "");
          if (act) { if (!sign(w, y + 1, ';')) well = false; continue; }
          if (sign(w, y + 1, '?') && sign(w, y + 2, '?') && y + 4 < w->n) {
            int ve = value_end(w, y + 3, w->n);
            said = part(w, y + 3, ve);
            if (eq(said, x) || strchr(said, '(')) well = false;
            cut_words(w, y + 1, ve, "");
          } else if ((sign(w, y + 1, '=') || sign(w, y + 1, '!')) && sign(w, y + 2, '=') && in_words(w, y + 3, (const char *const[]){"true", "false", 0})) { /* only?.Invoke(x)!=false */
            said = (sign(w, y + 1, '!') ? same_word(w, y + 3, "false") : same_word(w, y + 3, "true")) ? sign(w, y + 1, '!') ? "true" : "false" : 0;
            if (!said) well = false;
          } else well = false;
        } else {
          int o = k + 1, two = 0; /* only==null||only(x)  only is null||only(x)  only!=null&&only(x) */
          bool is = false;
          if ((sign(w, o, '=') || sign(w, o, '!')) && sign(w, o + 1, '=') && same_word(w, o + 2, "null")) { is = sign(w, o, '='); two = o + 3; }
          else if (same_word(w, o, "is") && same_word(w, o + 1, "null")) { is = true; two = o + 2; }
          else if (same_word(w, o, "is") && same_word(w, o + 1, "not") && same_word(w, o + 2, "null")) two = o + 3;
          int g = two + 2 + 2 * (sign(w, two + 3, '.') && same_word(w, two + 4, "Invoke"));
          if (two && pair(w, two, is ? "||" : "&&") && same_word(w, two + 2, x) && sign(w, g + 1, '(')) { said = is ? "true" : "false"; cut_words(w, k, two + 2, ""); k = two + 2; }
          else well = false;
        }
        if (!well) break;
        if (V && said && !eq(V, said)) well = false;
        if (said) V = said;
      }
      if (!well || !uses || (!act && !V)) break;
      if (V && !eq(V, "true") && !eq(V, "false") && !isdigit((unsigned char)*V) && *V != '"' && !(many == 1 && name_sign(*V))) break;
      Buf lam = {0};
      put(&lam, many == 1 ? "any_=>" : "(");
      if (many != 1) { for (int k = 0; k < many; k++) put(&lam, fmt("%sany%d_", k ? "," : "", k + 1)); put(&lam, ")=>"); }
      if (act) put(&lam, "{}");
      else if (V && many == 1 && name_sign(*V) && !isdigit((unsigned char)*V) && !eq(V, "true") && !eq(V, "false")) { /* f?.Invoke(x)??x */
        bool same_ = false;
        for (int k = f[q].open; k < f[q].end; k++) if (same_word(w, k, x) && sign(w, k + 1, '?') && same_word(w, k + 5, V) && sign(w, k + 6, ')')) same_ = true;
        if (!same_) break;
        put(&lam, "any_");
      } else put(&lam, V);
      cut_words(w, a, z, fmt("%s %s", T, x));
      for (int k = 0; k + 1 < w->n && well; k++) { /* who calls it */
        if (!same_word(w, k, word_at(w, f[q].name)) || k == f[q].name) continue;
        if (!sign(w, k + 1, '(')) { well = !sign(w, k - 1, '.') && sign(w, k + 1, 'a'); continue; }
        int y = closing(w, k + 1, w->n), had = 0;
        for (int g = k + 2, h; g < y; g = h + 1) { h = next_comma(w, g, y); had++; if (had == at + 1 && h == g + 1 && same_word(w, g, "null")) cut_words(w, g, h, lam.p); if (sign(w, g, 'a') && sign(w, g + 1, ':')) well = false; }
        if (had < at) well = false;
        if (had == at) cut_words(w, y, y, fmt("%s%s", at ? "," : "", lam.p));
      }
      for (int k = 0; k < w->n && well; k++) if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", word_at(w, f[q].name)))) well = false;
      if (!well) break;
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *list_given(Words *w) { /* IEnumerable<Job> Order(){var done=new List<Job>();...throw...;return done;}: List<Job> Order() */
  Thrower f[256];
  int n = functions_of(w, f, 256);
  for (int k = 0; k < n; k++) {
    int t = f[k].type;
    if (!in_words(w, t, (const char *const[]){"IEnumerable", "IReadOnlyList", "IList", "ICollection", "IReadOnlyCollection", 0}) || !sign(w, t + 1, '<') || !sign(w, f[k].open, '{') || word_in(w, f[k].open, f[k].end, "yield") || !leaves_with(w, f, n, f[k].open + 1, f[k].end - 1, false)) continue;
    if (in_words(w, header_start(w, t), (const char *const[]){"override", "abstract", "virtual", 0}) || word_in(w, header_start(w, t), t, "override") || word_in(w, header_start(w, t), t, "virtual")) continue;
    char *E = close_up(part(w, t + 1, f[k].name)), *L = fmt("List%s", no_ask(E));
    bool well = true;
    int gives = 0, twice = 0;
    for (int i = 0; i + 2 < w->n; i++) twice += same_word(w, i, word_at(w, f[k].name)) && sign(w, i + 1, '(') && sign(w, closing(w, i + 1, w->n) + 1, ';') && !sign(w, i - 1, '.') && shuts_type(w, i - 1); /* one of an interface */
    for (int i = f[k].open; i < f[k].end && well; i++) {
      if (!same_word(w, i, "return") || around_it(f, n, i) != k) continue;
      int z = find_sign(w, i, f[k].end, ';');
      char *T = z > i + 1 ? guess(w, i + 1, z) : 0;
      gives++;
      well = T && eq(close_up(T), L);
    }
    if (!well || !gives || twice) continue;
    nhabits = 0;
    cut_words(w, t, t + 1, "List");
    return with_habits(w->s);
  }
  return 0;
}
static char *list_of_what(Words *w, int i) { /* new List<Job>{new(..)}  Job[] a={new(..)}  List<Job> l=new(){new(..)}: Job, for the new at i */
  int o = opens_at(w, i - 1);
  if (!sign(w, o, '{') && !sign(w, o, '[')) return 0;
  if (sign(w, o - 1, '=')) { char *T = table_wanted(w, o); return T ? each_of(no_ask(close_up(T))) : 0; }
  int n = o - 1;
  if (sign(w, n, ')')) n = opens_at(w, n - 1) - 1;
  if (same_word(w, n, "new")) { char *T = table_wanted(w, n); return T ? each_of(no_ask(close_up(T))) : 0; }
  int k = n;
  while (k > 0 && !same_word(w, k, "new") && !strchr(";{}=()", w->w[k].k)) k--;
  return same_word(w, k, "new") && k < n ? each_of(close_up(part(w, k + 1, n + 1))) : 0;
}
static char *many_packed(Words *w) { /* record Job(string Name,params string[] Needs); new Job("a","b","c"): record Job(string Name,string[] Needs); new Job("a",new string[]{"b","c"}) */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "params") || !(sign(w, i - 1, ',') || sign(w, i - 1, '('))) continue;
    int o = opens_at(w, i - 1), c = closing(w, o, w->n), e = whole_type(w, i + 1, w->n), fixed = 0;
    if (!sign(w, o, '(') || !sign(w, o - 1, 'a') || e + 1 != c || !sign(w, e - 1, ']')) continue;
    char *N = word_at(w, o - 1), *C = class_around(w, i), *T_ = part(w, i + 1, e), *E_ = part(w, i + 1, e - 2);
    bool rec = in_words(w, o - 2, (const char *const[]){"record", "class", "struct", 0});
    if (!rec && !(C && eq(C, N))) continue;
    int makers = 0;
    for (int k = 1; k + 1 < w->n; k++) makers += !rec && same_word(w, k, N) && sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && class_around(w, k) && eq(class_around(w, k), N) && (strchr("{:", w->w[closing(w, k + 1, w->n) + 1].k) || pair(w, closing(w, k + 1, w->n) + 1, "=>"));
    if (makers > 1) continue;
    for (int k = o + 1; k < i; k = comma_between(w, k, c) + 1) fixed++;
    nhabits = 0;
    for (int k = 1; k + 1 < w->n; k++) { /* new(..) says its name first */
      if (!same_word(w, k, "new") || !sign(w, k + 1, '(')) continue;
      char *A = strchr("{,[", w->w[k - 1].k) ? list_of_what(w, k) : sign(w, k - 1, '=') ? table_wanted(w, k) : 0;
      if (A && eq(no_ask(close_up(A)), N)) cut_words(w, k + 1, k + 1, fmt(" %s", N));
    }
    if (nhabits) return with_habits(w->s);
    for (int k = 1; k + 2 < w->n; k++) {
      if (!same_word(w, k, "new") || !same_word(w, k + 1, N)) continue;
      int at = sign(w, k + 2, '<') ? whole_type(w, k + 1, w->n) : k + 2; /* new All<int>(a,b), and there it is new I<int>[]{a,b} */
      if (!sign(w, at, '(')) continue;
      int z = closing(w, at, w->n), a = at + 1, own_ = class_named(w, N);
      char *T = T_, *E = E_;
      if (at > k + 2 && own_ >= 0 && sign(w, own_ + 1, '<')) {
        char *names[8] = {0}, *are[8] = {0}, *has = close_up(part(w, k + 1, at));
        int m = 0;
        for (int x = own_ + 2; x < whole_type(w, own_, w->n) - 1 && m < 8; x += 2) { names[m] = word_at(w, x); are[m] = type_arg(has, m); m++; }
        T = with_types(T_, names, are, m); E = with_types(E_, names, are, m);
        if (!T || !E) return 0;
      }
      for (int q = 0; q < fixed && a < z; q++) a = next_comma(w, a, z) + 1;
      if (a >= z) { cut_words(w, z, z, fmt("%snew %s[0]", fixed ? "," : "", E)); continue; }
      if (next_comma(w, a, z) >= z) { char *G = guess(w, a, z); if (same_word(w, a, "null") || (G && eq(close_up(G), close_up(T))) || (same_word(w, a, "new") && sign(w, a + 1, '['))) continue; }
      cut_words(w, a, a, fmt("new %s{", T));
      cut_words(w, z, z, "}");
    }
    cut_words(w, i, i + 1, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *pair_of_pairs(Words *w) { /* (int Total,List<(string Name,int At)> Rows) Run(..){...return (1,rows);}: record Both(int Total,List<(string Name,int At)> Rows); Both Run(..){...return new Both(1,rows);} */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, '(') || !(sign(w, i - 1, 'a') || strchr("{};", w->w[i - 1].k))) continue;
    int c = closing(w, i, w->n), parts = 0;
    if (c + 3 >= w->n || !sign(w, c + 1, 'a') || !sign(w, c + 2, '(')) continue;
    bool in = false, well = true;
    Buf has = {0};
    put(&has, "");
    for (int k = i + 1; k < c; k++) in |= sign(w, k, '(');
    if (!in) continue;
    for (int a = i + 1; a < c && well; parts++) {
      int z = comma_between(w, a, c), e = sign(w, a, '(') ? closing(w, a, z) + 1 : whole_type(w, a, z);
      e += sign(w, e, '?') != 0;
      if (e <= a || e > z || e + 1 < z) well = false;
      else put(&has, fmt("%s%s %s", parts ? "," : "", part(w, a, e), e + 1 == z ? word_at(w, e) : fmt("Item%d", parts + 1)));
      a = z + 1;
    }
    int ac = closing(w, c + 2, w->n), b = ac + 1, end;
    if (!well || parts < 2 || !(sign(w, b, '{') || pair(w, b, "=>"))) continue;
    end = sign(w, b, '{') ? closing(w, b, w->n) : find_sign(w, b, w->n, ';');
    char *N = free_name(w, "Both");
    nhabits = 0;
    if (sign(w, b, '{')) for (int k = b; k < end && well; k++) {
      if (pair(w, k, "=>") && sign(w, k + 2, '{')) { k = closing(w, k + 2, w->n); continue; }
      if (!same_word(w, k, "return")) continue;
      int z = closing(w, k + 1, w->n), many = 0;
      if (!sign(w, k + 1, '(') || !sign(w, z + 1, ';')) { well = false; break; }
      for (int a = k + 2; a < z; a = next_comma(w, a, z) + 1) many++;
      if (many != parts) well = false;
      cut_words(w, k + 1, k + 1, fmt(" new %s", N));
    }
    else if (sign(w, b + 2, '(') && closing(w, b + 2, w->n) + 1 == end) cut_words(w, b + 2, b + 2, fmt("new %s", N));
    else well = false;
    if (!well) continue;
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{') || (same_word(w, m, "record") && m)) { top = sign(w, m, '{') ? header_start(w, m) : m; while (top > 0 && in_words(w, top - 1, (const char *const[]){"public", "sealed", "internal", "abstract", "readonly", 0})) top--; break; }
    if (top > i) continue;
    cut_words(w, i, c + 1, fmt("%s ", N));
    cut_words(w, top, top, fmt("record %s(%s);\n", N, has.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *chosen_in_lambda(Words *w) { /* a=>F(a.TryGetValue("n",out var l)?int.Parse(l):10): a=>{var chosen_=a.TryGetValue("n",out var l)?int.Parse(l):10;return F(chosen_);} */
  static const char *const over[] = {"Select", "Where", "Any", "All", "First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "SingleOrDefault", "Count", "Sum", "Min", "Max", "Average", "SelectMany", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "GroupBy", "ToDictionary",
    "ToLookup", "TakeWhile", "SkipWhile", "Aggregate", "Zip", "MinBy", "MaxBy", "DistinctBy", "Find", "FindIndex", "FindAll", "FindLast", "Exists", "TrueForAll", "RemoveAll", "ForEach", "ConvertAll", "Join", "GroupJoin", "RemoveWhere", "Sort", 0};
  for (int i = 2; i + 4 < w->n; i++) {
    if (!pair(w, i, "=>") || sign(w, i + 2, '{')) continue;
    int s = sign(w, i - 1, ')') ? opens_at(w, i - 2) : i - 1, b = i + 2, e = value_end(w, b, w->n);
    if (s < 2 || e <= b || !(sign(w, s, 'a') || sign(w, s, '('))) continue;
    if (sign(w, i - 1, ')') && (sign(w, s - 1, 'a') || strchr(">]", w->w[s - 1].k))) continue; /* int F(int a)=>... */
    int o = opens_at(w, s - 1);
    if (sign(w, o, '(') && in_words(w, o - 1, over)) continue;
    if (!sign(w, o, '(') && !sign(w, s - 1, '=')) continue;
    while (e < w->n && !strchr(";,)}", w->w[e].k)) { int z = strchr("([{", w->w[e].k) ? closing(w, e, w->n) + 1 : e + 1; e = z; }
    for (int k = b; k < e; k++) {
      if (!same_word(w, k, "out") || !same_word(w, k + 1, "var")) continue;
      int g = opens_at(w, k - 1), q = closing(w, g, w->n) + 1, a = value_start(w, g - 1 - (sign(w, g - 1, 'a') && sign(w, g - 2, '.')) );
      if (!sign(w, g, '(') || !sign(w, q, '?') || sign(w, q + 1, '?') || sign(w, q + 1, '.') || a <= b || !strchr("(,", w->w[a - 1].k)) continue;
      int z = next_comma(w, q, closing(w, opens_at(w, a - 1), w->n));
      if (z >= e) continue;
      bool calls_ = false;
      for (int m = b; m < a - 1; m++) calls_ |= sign(w, m, ')'); /* something is called before it */
      if (calls_) continue;
      char *x = free_name(w, "chosen_");
      nhabits = 0;
      cut_words(w, b, b, fmt("{var %s=%s;return ", x, part(w, a, z)));
      cut_words(w, a, z, x);
      cut_words(w, e, e, ";}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *general_names(Words *w) { /* public T Add<T>(T item) of a class of the program: AddIt<T>, for Add is what a list has too */
  static const char *const theirs[] = {"Add", "Remove", "Contains", "Find", "First", "Last", "Any", "All", "Count", "Insert", "Push", "Pop", "Peek", "Get", "Sort", "Max", "Min", "Sum", "Where", "Select", "Reverse", "Join", "Concat", "Clear", 0};
  for (int i = 1; i + 3 < w->n; i++) {
    General g;
    if (!in_words(w, i, theirs) || !general_at(w, i, &g) || g.type) continue;
    char *F = word_at(w, i), *C = class_around(w, i), *N = free_name(w, fmt("%sIt", F));
    if (!C || word_in(w, g.from, i, "this")) continue;
    int many = 0;
    for (int k = 1; k + 3 < w->n; k++) { General h; many += same_word(w, k, F) && general_at(w, k, &h) && !h.type; }
    if (many != 1) continue;
    nhabits = 0;
    cut_words(w, i, i + 1, N);
    for (int k = 1; k + 1 < w->n; k++) {
      if (k == i || !same_word(w, k, F) || !(sign(w, k + 1, '(') || sign(w, k + 1, '<'))) continue;
      if (of_it(w, k)) {
        int a = value_start(w, k - 1);
        char *T = a < 0 ? 0 : guess(w, a, k - 1);
        if (!(same_word(w, k - 2, "this") || (T && eq(no_ask(T), C)) || (same_word(w, k - 2, C) && a == k - 2))) continue;
      } else if (!class_around(w, k) || !eq(class_around(w, k), C) || sign(w, k - 1, 'a') * !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "await", 0})) continue;
      cut_words(w, k, k + 1, N);
    }
    return with_habits(w->s);
  }
  return 0;
}
static bool declared_way(Words *w, char *F) { /* int F(...){...} */
  static Thrower f[400];
  for (int k = 0, n = functions_of(w, f, 400); k < n; k++) if (!f[k].maker && same_word(w, f[k].name, F)) return true;
  return false;
}
static char *named_ways(Words *w) { /* xs.GroupBy(char.ToLower): xs.GroupBy(each_=>char.ToLower(each_)) */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"GroupBy", "ToDictionary", "ToLookup", "DistinctBy", "MinBy", "MaxBy", "CountBy", "ThenBy", "ThenByDescending", "Max", "Min", "Sum", "Average", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    if (in_words(w, i, (const char *const[]){"Max", "Min", "Sum", "Average", 0}) && (sign(w, i + 2, ')') || same_word(w, i - 2, "Math") || !declared_way(w, word_at(w, closing(w, i + 1, w->n) - 1)))) continue; /* d[s].Max(DepthOf) */
    int c = closing(w, i + 1, w->n), z = next_comma(w, i + 2, c);
    if (!plain_path(w, i + 2, z) || !isupper((unsigned char)*word_at(w, z - 1))) continue;
    char *x = free_name(w, "each_");
    nhabits = 0;
    cut_words(w, i + 2, z, fmt("%s=>%s(%s)", x, part(w, i + 2, z), x));
    return with_habits(w->s);
  }
  return 0;
}
static char *how_many_went(Words *w) { /* int outs=xs.RemoveAll(c=>c.To==n);: int had_=xs.Count;xs.RemoveAll(c=>c.To==n);int outs=(had_-xs.Count); */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"RemoveAll", "RemoveWhere", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), s = its_statement(w, i);
    if (s < 0 && a > 0 && place_path(w, a, i - 1)) { /* bool Cancel(int id)=>xs.RemoveAll(b=>b.Id==id)>0; */
      int m = arrow_member(w, a), e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (m < 0 || e >= w->n || e < c) continue;
      nhabits = 0;
      cut_words(w, m, m + 2, arrow_opens(w, m));
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (a < 1 || s < 0 || s == a || (strchr("{};", w->w[a - 1].k) && sign(w, c + 1, ';')) || !place_path(w, a, i - 1)) continue;
    char *T = guess(w, a, i - 1);
    if (!T || !(has_front(no_ask(T), "List<") || has_front(no_ask(T), "HashSet<")) || !before_plain(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", "do", "else", 0})) continue;
    bool bare = bare_place(w, s);
    if (bare && !same_word(w, s, "return")) continue;
    char *had = free_name(w, "had_"), *X = part(w, a, i - 1);
    int e = find_sign(w, c, w->n, ';');
    nhabits = 0;
    cut_words(w, s, s, fmt("%sint %s=%s.Count;%s;", bare ? "{" : "", had, X, part(w, a, c + 1)));
    cut_words(w, a, c + 1, fmt("(%s-%s.Count)", had, X));
    if (bare) cut_words(w, e + 1, e + 1, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *filled_by_place(Words *w) { /* var s=new Sheet{["A1"]="2"}; of a class with this[string]: var s=new Sheet();s["A1"]="2"; */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a')) continue;
    int at = class_named(w, word_at(w, i + 1)), o = sign(w, i + 2, '(') ? closing(w, i + 2, w->n) + 1 : i + 2;
    if (at < 0 || !sign(w, o, '{') || !sign(w, o + 1, '[')) continue;
    int c = closing(w, o, w->n), s = its_statement(w, i), b = find_sign(w, at, w->n, '{');
    if (s < 0 || !sign(w, c + 1, ';') || bare_place(w, s) || !word_in(w, b, closing(w, b, w->n), "this")) continue;
    char *x = word_at(w, i - 2);
    Buf sets = {0};
    bool well = true;
    put(&sets, "");
    for (int a = o + 1; a < c && well;) {
      int z = next_comma(w, a, c), q = closing(w, a, w->n);
      if (!sign(w, a, '[') || !sign(w, q + 1, '=')) well = false;
      else put(&sets, fmt("%s%s;", x, part(w, a, z)));
      a = z + 1;
    }
    if (!well) continue;
    nhabits = 0;
    cut_words(w, i + 2, c + 2, fmt("%s;%s", o > i + 2 ? part(w, i + 2, o) : "()", sets.p));
    return with_habits(w->s);
  }
  return 0;
}
static bool a_group(char *T) { return T && has_front(no_ask(T), "GroupOf"); }
static char *group_use(Words *w, int from, int to) { /* g.Count() and foreach(var x in g) of a class GroupOf..: g.Its.Count() */
  for (int i = from; i < to && i < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = in_holes(w, i, group_use); if (now) return now; continue; }
    int a = -1, e = -1;
    nhabits = 0;
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && i > 0 && strchr("a])", w->w[i - 1].k)) {
      if (in_words(w, i + 1, (const char *const[]){"Items", "Key", 0})) continue;
      a = value_start(w, i);
      if (a < 0 || a >= i || !a_group(guess(w, a, i))) continue;
      cut_words(w, i, i, ".Items");
      return with_habits(w->s);
    }
    if (in_words(w, i, (const char *const[]){"Join", "Concat", "AddRange", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { e = closing(w, i + 1, w->n); a = i + 2; for (int z; (z = next_comma(w, a, e)) < e;) a = z + 1; }
    else if (same_word(w, i, "in") && i > 2) { int o = opens_at(w, i - 1); if (o > 0 && sign(w, o, '(') && same_word(w, o - 1, "foreach")) { a = i + 1; e = closing(w, o, w->n); } }
    if (a < 0 || e <= a || !a_group(guess(w, a, e))) continue;
    cut_words(w, e, e, ".Items");
    return with_habits(w->s);
  }
  return 0;
}
static char *groups_given(Words *w) { /* IEnumerable<IGrouping<string,Loan>> ByPerson()=>loans.GroupBy(l=>l.Who);: class GroupOfstringLoan{public string Key;public List<Loan> Its;} */
  int at = -1;
  for (int i = 1; i + 5 < w->n && at < 0; i++) if (same_word(w, i, "IGrouping") && sign(w, i + 1, '<')) at = i;
  if (at < 0) return 0;
  int e = whole_type(w, at, w->n), m = comma_between(w, at + 2, e - 1);
  if (m >= e - 1) return 0;
  char *K = part(w, at + 2, m), *E = part(w, m + 1, e - 1), *all = close_up(part(w, at, e)), *C = fmt("GroupOf%s", type_as_name(w, at + 2, e - 1));
  if (class_named(w, C) >= 0) C = free_name(w, C);
  Thrower f[256];
  int n = functions_of(w, f, 256), made = 0;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) { /* where a function that says this type groups */
    if (!same_word(w, i, "GroupBy") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int in = around_it(f, n, i);
    if (in < 0 || !strstr(close_up(part(w, f[in].type, f[in].name)), all)) continue;
    int c = closing(w, i + 1, w->n);
    char *x = free_name(w, "group_");
    cut_words(w, c + 1, c + 1, fmt(".Select(%s=>new %s{Key=%s.Key,Items=%s.ToList()})", x, C, x, x));
    made++;
  }
  if (!made) return 0;
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "IGrouping") || !sign(w, i + 1, '<')) continue;
    int z = whole_type(w, i, w->n);
    if (eq(close_up(part(w, i, z)), all)) cut_words(w, i, z, C);
  }
  int top = 0;
  for (int k = 0; k < w->n; k++) if (sign(w, k, '{')) { top = header_start(w, k); break; }
  cut_words(w, top, top, fmt("class %s{public %s Key;public List<%s> Items=new List<%s>();}\n", C, K, E, E));
  char *text = with_habits(w->s);
  for (int turn = 0; turn < 400; turn++) {
    Words y = words_of(text);
    char *now = group_use(&y, 0, y.n);
    if (!now) break;
    text = now;
  }
  return text;
}
static char *web_texts(Words *w, int from, int to) { /* Uri.EscapeDataString(s): http.encode(s) */
  for (int i = from; i + 3 < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = strstr(word_at(w, i), "scapeDataString(") ? in_holes(w, i, web_texts) : 0; if (now) return now; continue; }
    if (!same_word(w, i, "Uri") || of_it(w, i) || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"EscapeDataString", "UnescapeDataString", 0}) || !sign(w, i + 3, '(')) continue;
    nhabits = 0;
    cut_words(w, i, i + 3, same_word(w, i + 2, "EscapeDataString") ? "http.encode" : "http.decode");
    return with_habits(w->s);
  }
  return 0;
}
static char *types_named(Words *w, int from, int to) { /* typeof(User).Name: "User" */
  static const char *const theirs[][2] = {{"int", "Int32"}, {"long", "Int64"}, {"string", "String"}, {"double", "Double"}, {"bool", "Boolean"}, {"char", "Char"}, {"decimal", "Decimal"}, {"byte", "Byte"}, {"float", "Single"}, {"DateTime", "DateTime"}, {"DateOnly", "DateOnly"}, {"TimeSpan", "TimeSpan"}, {0, 0}};
  for (int i = from; i + 4 < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = strstr(word_at(w, i), "typeof(") ? in_holes(w, i, types_named) : 0; if (now) return now; continue; }
    if (!same_word(w, i, "typeof") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), many = 0;
    if (c >= w->n || !sign(w, c + 1, '.') || !same_word(w, c + 2, "Name") || !sign(w, i + 2, 'a')) continue;
    char *N = 0;
    if (sign(w, i + 3, '<') && whole_type(w, i + 2, w->n) == c) { many = 1; for (int k = comma_between(w, i + 4, c - 1); k < c - 1; k = comma_between(w, k + 1, c - 1)) many++; N = fmt("%s`%d", word_at(w, i + 2), many); }
    else if (c == i + 3) {
      for (int k = 0; theirs[k][0]; k++) if (same_word(w, i + 2, theirs[k][0])) N = (char *)theirs[k][1];
      if (!N) for (int k = 0; k + 1 < w->n && !N; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "enum", "interface", "record", 0}) && same_word(w, k + 1, word_at(w, i + 2)) && !sign(w, k + 2, '<')) N = word_at(w, i + 2);
    }
    if (!N) continue;
    nhabits = 0;
    cut_words(w, i, c + 3, fmt("\"%s\"", N));
    return with_habits(w->s);
  }
  return 0;
}
static char *chosen_by_step(Words *w) { /* var op=t[_p++] switch{...}: var step_=t[_p++];var op=step_ switch{...} */
  for (int i = 3; i + 1 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i - 1, ']')) continue;
    int a = value_start(w, i), s = its_statement(w, i);
    if (a < 1 || s < 0 || bare_place(w, s) || !sign(w, a - 1, '=') || !before_plain(w, s, a)) continue;
    bool steps = false;
    for (int k = a; k < i; k++) steps |= pair(w, k, "++") || pair(w, k, "--");
    if (!steps) continue;
    char *x = free_name(w, "step_");
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s;", x, part(w, a, i)));
    cut_words(w, a, i, x);
    return with_habits(w->s);
  }
  return 0;
}
static char *added_first(Words *w) { /* if(!all.TryAdd(x.Id,x))...: bool new_=!all.ContainsKey(x.Id);if(new_){all[x.Id]=x;}if(!new_)... */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "TryAdd") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), z = next_comma(w, i + 2, c), a = value_start(w, i - 1), s = a < 0 ? -1 : its_statement(w, a);
    int m = s < 0 && a > 2 && sign(w, c + 1, ';') && z < c ? arrow_member(w, a) : -1;
    if (m > 0 && m + 2 == a) { /* bool Put(string t)=>all.TryAdd(t,x); */
      nhabits = 0;
      cut_words(w, m, m + 2, arrow_opens(w, m));
      cut_words(w, c + 1, c + 2, ";}");
      return with_habits(w->s);
    }
    if (z >= c || s < 0 || s == a || !place_path(w, a, i - 1) || !before_plain(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "case", 0})) continue;
    bool bare = bare_place(w, s);
    char *T = guess(w, a, i - 1);
    if (!T || !a_map(no_ask(T)) || own_function(w, "TryAdd")) continue;
    if (same_word(w, s, "if") && a > closing(w, s + 1, w->n)) continue;
    if ((sign(w, z + 1, '{') || same_word(w, z + 1, "new")) && sign(w, z + 2, '(')) continue; /* another step says of what first */
    char *put_ = free_name(w, "new_"), *K = part(w, i + 2, z), *V = part(w, z + 1, c), *D = part(w, a, i - 1);
    Buf front = {0};
    put(&front, "");
    if (!plain_path(w, i + 2, z) && !(z == i + 3 && strchr("0\"'", w->w[i + 2].k) && *K != '$')) { char *k_ = free_name(w, "key_"); put(&front, fmt("var %s=%s;", k_, K)); K = k_; }
    if (word_in(w, z + 1, c, "new") || find_sign(w, z + 1, c, '(') < c) { char *v_ = free_name(w, "value_"); put(&front, fmt("var %s=%s;", v_, V)); V = v_; }
    nhabits = 0;
    int over = statement_end(w, s, w->n);
    if (bare && over >= w->n) continue;
    cut_words(w, s, s, fmt("%s%sbool %s=!%s.ContainsKey(%s);if(%s){%s[%s]=%s;}", bare ? "{" : "", front.p, put_, D, K, put_, D, K, V));
    cut_words(w, a, c + 1, put_);
    if (bare) cut_words(w, over, over, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *linked_given(Words *w) { /* IEnumerable<K> Keys=>_order; of a LinkedList<K>: =>_order.ToList(); */
  for (int i = 1; i + 1 < w->n; i++) {
    int a = same_word(w, i, "return") ? i + 1 : pair(w, i, "=>") ? i + 2 : -1;
    if (a < 0 || !sign(w, a, 'a')) continue;
    int e = path_end(w, a) + 1;
    if (!sign(w, e, ';')) continue;
    char *T = guess(w, a, e);
    if (!T || !has_front(no_ask(T), "LinkedList<")) continue;
    int h = same_word(w, i, "return") ? opens_at(w, i - 1) : i;
    while (h > 0 && same_word(w, i, "return") && !(sign(w, h - 1, ')') || same_word(w, h - 1, "get"))) h = opens_at(w, h - 1);
    if (h < 1) continue;
    int f = header_start(w, h);
    if (!anywhere(w, f, h, "IEnumerable") && !anywhere(w, f, h, "IReadOnlyCollection")) continue;
    nhabits = 0;
    cut_words(w, e, e, ".ToList()");
    return with_habits(w->s);
  }
  return 0;
}
static char *shown_ways(Words *w) { /* $"{u}: {string.Join("/",posts.Where(p=>p.By==u))}" where Where is of the program: var shown_=string.Join(...); in front, and {shown_} */
  for (int i = 1; i + 1 < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), "=>")) continue;
    char *t = word_at(w, i);
    int s = its_statement(w, i), at = -1;
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "if", "do", "else", "case", "switch", 0}) || !before_plain(w, s, i)) continue;
    int all[24], cuts[24], n = 0;
    bool well = true;
    for (int a = 2; t[a] && well; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0 || n == 24) { well = false; break; }
      all[n] = a + 1, cuts[n] = cut;
      Words x = words_of(slice(t, a + 1, cut));
      for (int k = 2; k + 3 < x.n && at < 0; k++) if (sign(&x, k, '(') && sign(&x, k - 1, 'a') && sign(&x, k - 2, '.') && sign(&x, k + 1, 'a') && pair(&x, k + 2, "=>") && own_function(w, word_at(&x, k - 1))) at = n;
      n++;
      a = e;
    }
    if (!well || at < 0) continue;
    bool bare = bare_place(w, s);
    if (bare && !sign(w, statement_end(w, s, w->n) - 1, ';')) continue;
    Buf front = {0}, now = {0};
    put(&front, bare ? "{" : "");
    put(&now, "");
    int upto = 0, q = 1;
    for (int k = 0; k <= at; k++) {
      char *x = slice(t, all[k], cuts[k]);
      bool plain = true;
      for (char *c = x; *c; c++) plain &= name_sign(*c);
      if (plain) continue;
      char *N;
      do N = free_name(w, fmt("shown_%d", q++)); while (strstr(front.p, N));
      put(&front, fmt("var %s=%s;", N, x));
      put(&now, fmt("%s%s", slice(t, upto, all[k]), N));
      upto = cuts[k];
    }
    put(&now, t + upto);
    nhabits = 0;
    cut_words(w, s, s, front.p);
    cut_words(w, i, i + 1, now.p);
    if (bare) { int z = statement_end(w, s, w->n); cut_words(w, z, z, "}"); }
    return with_habits(w->s);
  }
  return 0;
}
static bool made_there(Words *w, int o) { /* is the { at o that of new Row{...}? */
  int k = sign(w, o - 1, ')') ? opens_at(w, o - 2) - 1 : o - 1;
  while (k > 0 && !same_word(w, k, "new") && (sign(w, k, 'a') || strchr("<>,.?[]", w->w[k].k))) k--;
  return same_word(w, k, "new");
}
static char *tried_value(Words *w) { /* new Row{T=1.5,R=int.TryParse(s,out var m)?m:null}: int? tried_=null;if(int.TryParse(s,out var m)){tried_=m;} in front, and R=tried_ */
  static const char *const plain_calls[] = {"Parse", "Trim", "ToString", "ToLower", "ToUpper", "Substring", "Replace", "Split", "IndexOf", "StartsWith", "EndsWith", "Contains", "ToInt32", "ToDouble", "Abs", "Max", "Min", "Round", 0};
  for (int i = 3; i + 4 < w->n; i++) {
    if (!same_word(w, i, "TryParse") || !of_it(w, i) || !sign(w, i + 1, '(') || !in_words(w, i - 2, (const char *const[]){"int", "long", "double", "decimal", "bool", "DateTime", "DateOnly", "TimeSpan", 0}) || of_it(w, i - 2)) continue;
    int c = closing(w, i + 1, w->n), a = i - 2, s = its_statement(w, a), o = -1;
    for (int k = i + 2; k < c; k++) if (same_word(w, k, "out")) o = k;
    for (int k = s; k > 2 && s > 0 && sign(w, k - 1, '{') && (made_there(w, k - 1)); k = s) s = its_statement(w, k - 2);
    if (o < 0 || !sign(w, c + 1, '?') || sign(w, c + 2, '.') || sign(w, c + 2, '?') || o + 3 != c || !(same_word(w, o + 1, "var") || same_word(w, o + 1, word_at(w, a)))) continue;
    if (s < 0 || a <= s || !(strchr("{,(", w->w[a - 1].k) || (sign(w, a - 1, '=') && strchr("{,", w->w[a - 3].k))) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "if", "case", "switch", 0}) || bare_place(w, s)) continue;
    int around = opens_at(w, a - 1), end = around < 0 ? -1 : closing(w, around, w->n), e = end < 0 ? -1 : next_comma(w, a, end), m = c + 2;
    if (e > 0 && find_sign(w, m, e, ';') < e) e = find_sign(w, m, e, ';'); /* else{r=double.TryParse(c,out var n)?n:0;} */
    if (e < 0 || !sign(w, m, 'a') || !same_word(w, m, word_at(w, o + 2)) || !sign(w, m + 1, ':') || e < m + 3) continue;
    bool well = true;
    for (int k = s; k < a && well; k++) { if (pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "=>") || (sign(w, k, '?') && !sign(w, k + 1, 'a')) || pair(w, k, "??") || pair(w, k, "++") || pair(w, k, "--")) well = false; if (sign(w, k, '(') && sign(w, k - 1, 'a') && k > s && closing(w, k, w->n) < a && !in_words(w, k - 1, plain_calls)) well = false; }
    for (int k = m + 2; k < e && well; k++) well = !sign(w, k, '(') && !same_word(w, k, "throw");
    if (!well) continue;
    bool none = same_word(w, m + 2, "null") && m + 3 == e;
    char *x = free_name(w, "tried_"), *T = word_at(w, a);
    nhabits = 0;
    cut_words(w, s, s, fmt("%s%s %s=%s;if(%s){%s=%s;}", T, none ? "?" : "", x, part(w, m + 2, e), part(w, a, c + 1), x, word_at(w, m)));
    cut_words(w, a, e, x);
    return with_habits(w->s);
  }
  return 0;
}
static char *formats_shown(Words *w) { /* $"{x.ToString("0.0#",CultureInfo.InvariantCulture),8}": $"{x,8:0.0#}" */
  nhabits = 0;
  for (int i = 0; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), ".ToString(\"")) continue;
    char *t = word_at(w, i);
    Buf b = {0};
    int upto = 0;
    put(&b, "");
    for (int a = 2; t[a]; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0) break;
      Words x = words_of(slice(t, a + 1, cut));
      int k = x.n - 1, o = k > 3 && sign(&x, k, ')') ? opens_at(&x, k - 1) : -1;
      if (o > 2 && t[cut] != ':' && same_word(&x, o - 1, "ToString") && of_it(&x, o - 1) && sign(&x, o + 1, '"') && value_start(&x, o - 2) == 0) {
        char *f = word_at(&x, o + 1);
        size_t n = strlen(f);
        bool plain = *f == '"' && n > 3 && strspn(f + 1, "0#.,") == n - 2 && strchr("0#", f[1]) && strpbrk(f, ".#");
        bool culture = k == o + 2 || (k == o + 6 && sign(&x, o + 2, ',') && same_word(&x, o + 3, "CultureInfo") && same_word(&x, o + 5, "InvariantCulture"));
        char *T = !plain && culture && *f == '"' && n > 3 && !strpbrk(f, "{}") ? guess_text(w, i, part(&x, 0, o - 2)) : 0;
        if (T && (eq(no_ask(T), "TimeOnly") || eq(no_ask(T), "TimeOfClock"))) plain = true; /* {t.ToString("HH:mm")}: {t:HH:mm} */
        if (plain && culture) { put(&b, fmt("%s%s%s:%s", slice(t, upto, a + 1), part(&x, 0, o - 2), t[cut] == ',' ? slice(t, cut, e) : "", slice(f, 1, (int)n - 1))); upto = e; }
      }
      a = e;
    }
    if (upto) { put(&b, t + upto); cut_words(w, i, i + 1, b.p); }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *thrown_in_select(Words *w) { /* Cards=t.Split(' ').Select(Card.Parse).ToArray(); where Parse throws: var given_=new List<Card>();foreach(var one_ in t.Split(' ')){given_.Add(Card.Parse(one_));} in front */
  static Thrower f[400];
  int n = -1;
  if (!anywhere(w, 0, w->n, "catch")) return 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = a < 0 ? -1 : its_statement(w, a);
    if (s < 0 || c >= w->n || in_words(w, s, (const char *const[]){"while", "for", "foreach", "if", "do", "else", "case", "switch", "using", "lock", 0}) || !before_plain(w, s, a)) continue;
    bool eager = false;
    for (int k = c + 1; sign(w, k, '.') && sign(w, k + 1, 'a') && sign(w, k + 2, '('); k = closing(w, k + 2, w->n) + 1) eager |= in_words(w, k + 1, (const char *const[]){"ToArray", "ToList", "Sum", "Max", "Min", "ToHashSet", "ToDictionary", "Average", "Count", "Aggregate", 0});
    if (!eager) continue;
    char *x = 0, *body;
    int at;
    if (sign(w, i + 2, 'a') && pair(w, i + 3, "=>") && !sign(w, i + 5, '{')) { x = word_at(w, i + 2); body = part(w, i + 5, c); at = i + 5; if (next_comma(w, i + 5, c) < c) continue; }
    else if (sign(w, i + 2, 'a') && plain_path(w, i + 2, c)) { x = free_name(w, "one_"); body = fmt("%s(%s)", part(w, i + 2, c), x); at = i + 2; }
    else continue;
    if (n < 0) n = functions_of(w, f, 400);
    int g = around_it(f, n, i), used = 0;
    bool out = false;
    for (int k = at; k < c && !out; k++) if (sign(w, k, 'a') && (sign(w, k + 1, '(') || k == c - 1)) for (int q = 0; q < n && !out; q++) if (same_word(w, k, word_at(w, f[q].name)) && f[q].name != k && q != g && may_be_called(w, f, n, k, q)) out = comes_out(w, f, n, f[q].open, f[q].end, 0, false);
    if (!out) continue;
    char *S = guess(w, a, i - 1), *E = S ? each_of(no_ask(S)) : 0, *T = 0;
    if (sign(w, i + 3, '(') || at == i + 2) { int e = path_end(w, i + 2); for (int q = 0; q < n; q++) if (same_word(w, e, word_at(w, f[q].name)) && f[q].type < f[q].name && may_be_called(w, f, n, e, q)) { T = close_up(part(w, f[q].type, f[q].name)); used++; } }
    else T = lambda_gives(w, i + 2, c);
    if (!T || used > 1 || *T == '(' || !E) continue;
    for (int k = 0; k < w->n && x; k++) if (at != i + 2 && g >= 0 && k > f[g].open && k < f[g].end && !(k >= i && k < c) && same_word(w, k, x) && !of_it(w, k)) x = 0; /* the name is taken there */
    if (!x) continue;
    char *all = free_name(w, "given_");
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=new List<%s>();foreach(var %s in %s){%s.Add(%s);}", bare ? "{" : "", all, T, x, part(w, a, i - 1), all, body));
    cut_words(w, a, c + 1, all);
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *named_as_kind(Words *w) { /* class Hand{public Rank Rank{get;}...Rank.CompareTo(o.Rank)}: ((int)this.Rank<(int)o.Rank?-1:(int)this.Rank>(int)o.Rank?1:0) */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"CompareTo", "ToString", "Equals", "HasFlag", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), e = -1;
    if (a < 0 || !plain_path(w, a, i - 1)) continue;
    char *T = 0, *C = class_around(w, a);
    bool own = false;
    if (a == i - 2 && C) { /* the member that has the name of its type */
      for (int k = 0; k + 1 < w->n && e < 0; k++) if (same_word(w, k, "enum") && same_word(w, k + 1, word_at(w, a))) e = k;
      T = e < 0 ? 0 : member_type(w, C, word_at(w, a), false);
      own = T && eq(T, word_at(w, a));
    }
    if (own && !same_word(w, i, "CompareTo")) { cut_words(w, a, a, "this."); continue; }
    if (!same_word(w, i, "CompareTo") || !(plain_path(w, i + 2, c) || (sign(w, i + 2, '0') && (c == i + 3 || (sign(w, i + 3, '.') && c == i + 5))))) continue;
    if (!own) {
      T = guess(w, a, i - 1);
      if (T && number_rank(T) && strchr(part(w, a, i - 1), '.')) { char *x = part(w, a, i - 1), *y = part(w, i + 2, c); cut_words(w, a, c + 1, fmt("(%s<%s?-1:%s>%s?1:0)", x, y, x, y)); i = c; continue; } /* e.To.Y.CompareTo(1.0) */
      for (int k = 0; k + 1 < w->n && e < 0 && T; k++) if (same_word(w, k, "enum") && same_word(w, k + 1, no_ask(T)) && eq(T, no_ask(T))) e = k;
      if (e < 0) continue;
    }
    char *x = fmt("(int)%s%s", own ? "this." : "", part(w, a, i - 1)), *y = fmt("(int)%s%s", c == i + 3 && C && eq(T, word_at(w, i + 2)) && member_type(w, C, word_at(w, i + 2), false) ? "this." : "", part(w, i + 2, c));
    cut_words(w, a, c + 1, fmt("(%s<%s?-1:%s>%s?1:0)", x, y, x, y));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *throwing_pick_first(Words *w) { /* static Card Parse(string s)=>new Card(R.IndexOf(s[0])+2,s[1] switch{'C'=>Suit.Clubs,_=>throw new E(s)});: {var picked_=s[1] switch{...};return new Card(R.IndexOf(s[0])+2,picked_);} */
  static const char *const plain_calls[] = {"IndexOf", "Trim", "ToString", "ToLower", "ToUpper", "Substring", "StartsWith", "EndsWith", "Contains", "Abs", "Max", "Min", "Replace", "Split", 0};
  for (int i = 3; i + 3 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !strchr("a])", w->w[i - 1].k)) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i);
    if (c >= w->n || a < 3 || !strchr("(,", w->w[a - 1].k) || !strchr("),", w->w[c + 1].k)) continue;
    bool throws_ = false;
    for (int k = i + 2; k < c; k++) throws_ |= same_word(w, k, "throw");
    if (!throws_) continue;
    int o = a - 1, s = -1; /* the whole statement, or what stands behind the => of a member */
    bool arrow = false;
    while (o > 0) {
      o = opens_at(w, a - 1);
      for (int up; o > 0 && sign(w, o, '(') && (up = opens_at(w, o - 1)) > 0 && sign(w, up, '('); o = up) {}
      break;
    }
    if (o < 1 || !sign(w, o, '(')) continue;
    int k = o - 1;
    while (k > 0 && !strchr("{};", w->w[k].k) && !pair(w, k - 1, "=>")) { if (strchr(")]", w->w[k].k)) k = opens_at(w, k - 1); k--; }
    if (pair(w, k - 1, "=>") && sign(w, k - 2, ')')) {
      int p = opens_at(w, k - 3);
      if (p < 2 || !sign(w, p - 1, 'a') || !(sign(w, p - 2, 'a') || shuts_type(w, p - 2)) || in_words(w, p - 2, (const char *const[]){"return", "new", 0})) continue;
      arrow = true;
      s = k + 1;
    } else if (strchr("{};", w->w[k].k)) s = k + 1;
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "if", "do", "else", "case", "switch", "using", "lock", "yield", 0})) continue;
    bool well = true;
    for (int q = s; q < a && well; q++) {
      if (pair(w, q, "&&") || pair(w, q, "||") || pair(w, q, "=>") || pair(w, q, "??") || pair(w, q, "++") || pair(w, q, "--") || sign(w, q, '?')) well = false;
      if (sign(w, q, '(') && q > s && sign(w, q - 1, 'a') && closing(w, q, w->n) < a && !in_words(w, q - 1, plain_calls)) well = false;
      if (sign(w, q, '{')) well = false;
    }
    int e = find_sign(w, s, w->n, ';');
    if (!well || e >= w->n || e < c) continue;
    char *x = free_name(w, "picked_"), *T = "var";
    for (int q = i + 2; q < c && eq(T, "var"); q++) if (pair(w, q, "=>") && sign(w, q + 2, 'a') && sign(w, q + 3, '.')) for (int m = 0; m + 1 < w->n; m++) if (same_word(w, m, "enum") && same_word(w, m + 1, word_at(w, q + 2))) T = word_at(w, q + 2);
    nhabits = 0;
    cut_words(w, arrow ? s - 2 : s, s, fmt("%s%s %s=%s;%s", arrow ? "{" : "", T, x, part(w, a, c + 1), arrow ? "return " : ""));
    cut_words(w, a, c + 1, x);
    if (arrow) cut_words(w, e + 1, e + 1, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *made_then_asked(Words *w) { /* new P{N=1}.With(2): var made_=new P{N=1}; in front, and made_.With(2) */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a')) continue;
    int e = whole_type(w, i + 1, w->n), o = sign(w, e, '(') ? closing(w, e, w->n) + 1 : e;
    if (e <= i + 1 || !sign(w, o, '{') || class_named(w, word_at(w, i + 1)) < 0) continue;
    int c = closing(w, o, w->n), s = its_statement(w, i);
    if (c + 1 >= w->n || !sign(w, c + 1, '.') || s < 0 || !before_plain(w, s, i) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "case", 0})) continue;
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    char *x = free_name(w, "made_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, i, c + 1)));
    cut_words(w, i, c + 1, x);
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *fixed_objects(Words *w) { /* class Maze{static readonly Pos[] Ways={new Pos(0,-1),...};...}: static Pos[] WaysMade(){return new Pos[]{...};}, and var ways=WaysMade(); in each function that reads them */
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", 0}, *const reads[] = {"Length", "Count", "Select", "Where", "Any", "All", "First", "FirstOrDefault", "Last", "Sum", "Max", "Min", "OrderBy", "OrderByDescending", "ToList", "ToArray", "Contains", "MinBy", "MaxBy", "SelectMany", "Skip", "Take", "Single", "ToDictionary", "GroupBy", "Average", 0};
  static Thrower f[400];
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "static") || !(same_word(w, i + 1, "readonly") || same_word(w, i - 1, "readonly"))) continue;
    int a = i, from = header_start(w, i);
    while (in_words(w, a, marks)) a++;
    int name = whole_type(w, a, w->n), s = find_sign(w, name, w->n, ';');
    if (name <= a || !sign(w, name, 'a') || !sign(w, name + 1, '=') || s >= w->n) continue;
    bool worked = false; /* =Enumerable.Range(0,256).Select(n=>{uint c=...;return c;}).ToArray(); a constant has no lambda like that */
    for (int k = name + 2; k + 2 < s; k++) worked |= pair(w, k, "=>") && sign(w, k + 2, '{');
    if (!worked && !sign(w, s - 1, '}')) continue;
    char *T = close_up(part(w, a, name)), *E = each_of(T), *C = class_around(w, i), *X = word_at(w, name);
    int at = E ? class_named(w, E) : -1, home = C ? class_named(w, C) : -1, v = name + 2;
    if (!worked && (at < 0 || home < 0 || eq(E, C) || a_map(T) || !(sign(w, name - 1, ']') || same_word(w, a, "List") || same_word(w, a, "IReadOnlyList")) || !(same_word(w, at - 1, "struct") || same_word(w, at - 1, "record")) || anywhere(w, header_start(w, at), at, "static") || anywhere(w, header_start(w, home), home, "static"))) continue;
    if (home < 0 || !E) continue;
    int o = find_sign(w, home, w->n, '{'), over = closing(w, o, w->n), n = functions_of(w, f, 400);
    if (!worked && !anywhere(w, v, s, "new")) continue;
    bool well = true, main_ = false;
    for (int k = 0; k < n; k++) main_ |= f[k].name > o && f[k].name < over && same_word(w, f[k].name, "Main");
    if (main_ && !worked) continue;
    for (int k = v; k < s && well && !worked; k++) if (same_word(w, k, "new") && sign(w, k + 1, 'a')) well = same_word(w, k + 1, E) || same_word(w, k + 1, "List"); else if (sign(w, k, 'a') && !same_word(w, k, "new") && !of_it(w, k)) well = in_words(w, k, (const char *const[]){E, "List", "true", "false", "null", 0}) || sign(w, k + 1, '.') || sign(w, k + 1, ':');
    for (int k = 0; k < w->n && well; k++) {
      if (k == name) continue;
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, X)) well = false;
      if (!same_word(w, k, X)) continue;
      bool ours = k > o && k < over && !of_it(w, k), named_ = of_it(w, k) && same_word(w, k - 2, C) && !of_it(w, k - 2);
      if (!ours && !named_) { if (of_it(w, k) || (k > o && k < over)) well = false; continue; }
      if (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", 0})) { well = false; continue; }
      if (sign(w, k + 1, '[')) { int c = closing(w, k + 1, w->n); well = !(sign(w, c + 1, '=') && !pair(w, c + 1, "==")) && !pair(w, c + 1, "++") && !pair(w, c + 1, "--") && !sign(w, c + 2, '='); }
      else if (sign(w, k + 1, '.')) well = in_words(w, k + 2, reads);
      else well = same_word(w, k - 1, "in") && sign(w, k + 1, ')');
    }
    if (!well) continue;
    char *F = free_name(w, fmt("%sMade", X)), *small = free_name(w, fmt("%s_", small_name(X)));
    nhabits = 0;
    bool written = sign(w, v, '{');
    cut_words(w, from, s + 1, fmt("public static %s %s(){return %s%s;}", T, F, written ? fmt("new %s", T) : "", same_word(w, v, "new") && sign(w, v + 1, '(') ? fmt("new %s%s", T, part(w, v + 1, s)) : part(w, v, s)));
    bool *has = calloc((size_t)n + 1, 1);
    for (int k = 0; k < w->n; k++) {
      if (k >= from && k <= s) continue;
      if (!same_word(w, k, X) || (!of_it(w, k) && !(k > o && k < over))) continue;
      int b = of_it(w, k) ? k - 2 : k, in = around_it(f, n, k);
      if (in < 0 || !sign(w, f[in].open, '{')) { cut_words(w, k, k + 1, fmt("%s()", F)); continue; }
      if (!has[in]) { has[in] = true; cut_words(w, f[in].open + 1, f[in].open + 1, fmt("var %s=%s%s();", small, b < k ? fmt("%s.", C) : "", F)); }
      cut_words(w, b, k + 1, small);
    }
    free(has);
    return with_habits(w->s);
  }
  return 0;
}
/* what is null and shown: C# shows nothing, "[" + s + "]" is [], and here it would be [null]. (s??"") is written there.
   first: which names can hold null. then: where one of them stands in a text */
typedef struct { char *name, kind; int in; } Empty; /* kind v: a variable or field, e: what is in this list, f: a function gives it. in: the name of the function that it is a variable of, -1: a field */
static Empty empty_[600];
static int nempty_, empty_n_;
static Thrower empty_f_[400];
static Words *empty_w_;
static bool may_be_empty(char kind, const char *name, int in) { for (int i = 0; i < nempty_; i++) if (empty_[i].kind == kind && empty_[i].in == in && eq(empty_[i].name, name)) return true; return false; }
static bool now_empty(char kind, const char *name, int in) { if (nempty_ == 600 || may_be_empty(kind, name, in)) return false; empty_[nempty_++] = (Empty){fmt("%s", name), kind, in}; return true; }
static bool said_in(Words *w, int a, int b, const char *name) { /* string? s  var s  f(string s) */
  static const char *const no[] = {"return", "in", "else", "new", "await", "case", "is", "as", "not", "and", "or", "throw", 0};
  for (int i = a + 1; i < b; i++) if (same_word(w, i, name) && !of_it(w, i) && ((sign(w, i - 1, 'a') && !in_words(w, i - 1, no)) || (strchr(">]?", w->w[i - 1].k) && strchr("=;,)", w->w[i + 1].k) && !pair(w, i - 2, "??")))) return true;
  return false;
}
static int empty_scope(int i, const char *name, bool of) {
  int in = -1, best = -1;
  if (of) return -1;
  for (int k = 0; k < empty_n_; k++) if (i > empty_f_[k].o && i < empty_f_[k].end && empty_f_[k].name > best && said_in(empty_w_, empty_f_[k].o, empty_f_[k].end, name)) { best = empty_f_[k].name; in = best; }
  return in;
}
static int behind_choice(Words *w, int i, int b) { /* the : of the ? at i */
  for (int d = 0, k = i + 1; k < b; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; }
    if (sign(w, k, '?')) { if (sign(w, k + 1, '?')) k++; else if (!strchr(".[", w->w[k + 1].k)) d++; }
    else if (sign(w, k, ':') && d-- == 0) return k;
  }
  return -1;
}
static bool gives_null(Words *w, int a, int b, int at) { /* at: where that is in empty_w_. -1: the same place */
  static const char *const none[] = {"FirstOrDefault", "LastOrDefault", "SingleOrDefault", "ElementAtOrDefault", "Find", "FindLast", "GetEnvironmentVariable", 0};
  while (b - a > 2 && sign(w, a, '(') && closing(w, a, b) == b - 1) { a++; b--; }
  if (b <= a) return false;
  if (b - a > 1 && sign(w, b - 1, '!')) return gives_null(w, a, b - 1, at);
  if (b - a == 1 && in_words(w, a, (const char *const[]){"null", "default", 0})) return true;
  if (sign(w, a, '(')) { int c = closing(w, a, b); if (c < b - 1 && c - a < 4 && strchr("a(\"", w->w[c + 1].k) && sign(w, a + 1, 'a') && !in_words(w, c + 1, (const char *const[]){"is", "as", "switch", 0})) return gives_null(w, c + 1, b, at); }
  bool ask = false, worked = false;
  for (int k = a; k < b; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; }
    if (pair(w, k, "=>")) return false;
    if (sign(w, k, '?')) {
      if (sign(w, k + 1, '?')) return gives_null(w, k + 2, b, at);
      if (strchr(".[", w->w[k + 1].k)) { ask = true; continue; }
      int m = behind_choice(w, k, b);
      return m > 0 && (gives_null(w, k + 1, m, at) || gives_null(w, m + 1, b, at));
    }
    if (same_word(w, k, "as")) return true;
    if (same_word(w, k, "is")) return false;
    if (same_word(w, k, "switch") && sign(w, k + 1, '{')) {
      int c = closing(w, k + 1, b);
      for (int q = k + 2; q < c; q++) {
        int e = next_comma(w, q, c), g = q;
        while (g < e && !pair(w, g, "=>")) g++;
        if (g < e && gives_null(w, g + 2, e, at)) return true;
        q = e;
      }
      return false;
    }
    if (k > a && (strchr("+-*/%&|=", w->w[k].k) || (sign(w, k, '<') && !strchr("a", w->w[k + 1].k)) || (sign(w, k, '!') && sign(w, k + 1, '=')))) worked = true; /* n%2==0?null:"a": the ? comes behind it */
  }
  if (worked) return false;
  if (ask) return true;
  int here = at < 0 ? b - 1 : at;
  if (sign(w, b - 1, ')')) {
    int o = opens_at(w, b - 2), f = o - 1;
    if (sign(w, f, '>')) { while (f > a && !sign(w, f, '<')) f--; f--; }
    if (f < a || !sign(w, f, 'a') || same_word(w, f - 1, "new")) return false;
    if (of_it(w, f) && in_words(w, f, none)) return next_comma(w, o + 1, b - 1) >= b - 1;
    if (of_it(w, f) && same_word(w, f, "GetValueOrDefault")) return o + 1 < b - 1 && next_comma(w, o + 1, b - 1) >= b - 1;
    return may_be_empty('f', word_at(w, f), -1);
  }
  if (sign(w, b - 1, ']')) { int o = opens_at(w, b - 2), x = o - 1; return x >= a && sign(w, x, 'a') && may_be_empty('e', word_at(w, x), empty_scope(at < 0 ? x : here, word_at(w, x), of_it(w, x))); }
  if (!sign(w, b - 1, 'a') || !(b - 1 == a || of_it(w, b - 1))) return false;
  return may_be_empty('v', word_at(w, b - 1), empty_scope(here, word_at(w, b - 1), of_it(w, b - 1)));
}
static int value_over(Words *w, int a, int most) { /* behind what is given or set at a */
  for (int k = a, d = 0; k < most; k++) { if (strchr("([{", w->w[k].k)) d++; else if (strchr(")]}", w->w[k].k)) { if (d-- == 0) return k; } else if (!d && strchr(",;", w->w[k].k)) return k; }
  return most;
}
static bool in_a_class(Words *w, int i) { int o = opens_at(w, i - 1), h = o > 0 && sign(w, o, '{') ? header_start(w, o) : o; for (; o > 0 && h < o; h++) if (in_words(w, h, (const char *const[]){"class", "struct", "record", 0})) return true; return false; }
static bool can_be_null(Words *w, char *T) { /* a string, or an object of a class */
  if (!T) return false;
  if (T[strlen(T) - 1] == '?' || eq(T, "string")) return true;
  int k = class_named(w, T);
  return k > 0 && !same_word(w, k - 1, "enum") && !same_word(w, k - 1, "struct") && !same_word(w, k - 2, "record");
}
static bool holds_nulls(Words *w, int a, int b) { /* new[]{"a",null}  names  table.Values  xs.Select(x=>Get(x)).ToList()  Names(): can one of them be null? */
  while (b - a > 2 && sign(w, a, '(') && closing(w, a, b) == b - 1) { a++; b--; }
  if (b <= a) return false;
  if (sign(w, b - 1, '}') || (sign(w, b - 1, ']') && opens_at(w, b - 2) == a)) {
    int o = opens_at(w, b - 2);
    if (o < a) return false;
    for (int q = o + 1; q < b - 1;) {
      int e = next_comma(w, q, b - 1), v = q, z = e;
      if (sign(w, q, '[') && sign(w, closing(w, q, e) + 1, '=')) v = closing(w, q, e) + 2; /* ["a"]=null */
      else if (sign(w, q, '{') && closing(w, q, e) == e - 1) { v = next_comma(w, q + 1, e - 1) + 1; z = e - 1; if (v > z) v = z; } /* {"a",null} */
      if (v < z && gives_null(w, v, z, -1)) return true;
      q = e + 1;
    }
    return false;
  }
  if (sign(w, b - 1, ')')) {
    int o = opens_at(w, b - 2), f = o - 1;
    if (f < a || !sign(w, f, 'a')) return false;
    if (!of_it(w, f)) return may_be_empty('l', word_at(w, f), -1);
    if (in_words(w, f, (const char *const[]){"Select", 0}) && sign(w, o + 1, 'a') && pair(w, o + 2, "=>") && !sign(w, o + 4, '{')) return gives_null(w, o + 4, b - 1, -1);
    if (same_word(w, f, "Where") && anywhere(w, o, b, "null")) return false;
    if (in_words(w, f, (const char *const[]){"Append", "Prepend", 0})) return gives_null(w, o + 1, b - 1, -1) || holds_nulls(w, a, f - 1);
    if (in_words(w, f, (const char *const[]){"ToList", "ToArray", "Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Skip", "Take", "Reverse", "Distinct", "Concat", "SkipWhile", "TakeWhile", 0})) return holds_nulls(w, a, f - 1);
    return may_be_empty('l', word_at(w, f), -1);
  }
  if (b - a > 2 && same_word(w, b - 1, "Values") && of_it(w, b - 1)) return holds_nulls(w, a, b - 2);
  return sign(w, b - 1, 'a') && plain_path(w, a, b) && may_be_empty('e', word_at(w, b - 1), empty_scope(b - 1, word_at(w, b - 1), of_it(w, b - 1)));
}
static void find_empties(Words *w) {
  int n = empty_n_ = functions_of(w, empty_f_, 400);
  Thrower *f = empty_f_;
  nempty_ = 0;
  empty_w_ = w;
  for (int i = 1; i + 2 < w->n; i++) { /* string? s */
    if (!sign(w, i, '?') || !sign(w, i + 1, 'a') || !strchr("a>]", w->w[i - 1].k) || !(strchr("=;,){", w->w[i + 2].k) || sign(w, i + 2, '('))) continue;
    int s = i - 1;
    if (sign(w, s, ']')) while (s > 0 && !sign(w, s, 'a')) s--;
    if (sign(w, s, '>')) { for (int d = 0; s > 0; s--) { if (sign(w, s, '>')) d++; if (sign(w, s, '<') && --d == 0) break; } s--; }
    while (of_it(w, s)) s -= 2;
    if (!(strchr("{};(,", w->w[s - 1].k) || in_words(w, s - 1, (const char *const[]){"public", "private", "protected", "internal", "static", "readonly", "override", "virtual", "abstract", "sealed", "out", "ref", "params", "in", "required", "this", 0}))) continue;
    if (sign(w, i + 2, '(')) { int c = closing(w, i + 2, w->n); if (!sign(w, c + 1, '{') && !pair(w, c + 1, "=>") && !sign(w, c + 1, ';')) continue; now_empty('f', word_at(w, i + 1), -1); }
    else if (behind_choice(w, i, value_over(w, i, w->n)) < 0) now_empty('v', word_at(w, i + 1), in_a_class(w, i + 1) ? -1 : empty_scope(i + 1, word_at(w, i + 1), false));
  }
  for (int i = 2; i + 2 < w->n; i++) { /* public string Name{get;set;}: not when each new P{...} sets it, or a constructor does */
    if (!sign(w, i, 'a') || !(same_word(w, i - 1, "string") || (sign(w, i - 1, 'a') && class_named(w, word_at(w, i - 1)) >= 0 && can_be_null(w, word_at(w, i - 1)))) || !(sign(w, i + 1, ';') || (sign(w, i + 1, '{') && same_word(w, i + 2, "get") && sign(w, i + 3, ';'))) || !in_a_class(w, i) || same_word(w, i - 2, "required") || same_word(w, i - 3, "required")) continue;
    if (sign(w, i + 1, '{') && sign(w, closing(w, i + 1, w->n) + 1, '=')) continue;
    char *C = class_around(w, i), *X = word_at(w, i);
    if (!C) continue;
    bool set = false, bare = false;
    for (int k = 0; k < n && !set; k++) if (same_word(w, f[k].name, C) && class_around(w, f[k].name) && eq(class_around(w, f[k].name), C)) for (int q = f[k].c; q < f[k].end; q++) set |= same_word(w, q, X) && (sign(w, q + 1, '=') || pair(w, q + 1, "??")) && !pair(w, q + 1, "==");
    for (int k = 0; k + 2 < w->n && !set && !bare; k++) if (same_word(w, k, "new") && same_word(w, k + 1, C)) {
      int o = k + 2;
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      bool has = false;
      if (sign(w, o, '{')) for (int q = o + 1, c = closing(w, o, w->n); q < c; q = next_comma(w, q, c) + 1) has |= same_word(w, q, X) && sign(w, q + 1, '=');
      bare = !has;
    }
    if (bare && !set) now_empty('v', X, -1);
  }
  for (bool more = true; more;) {
    more = false;
    for (int i = 1; i + 1 < w->n; i++) {
      if (sign(w, i, '=') && !strchr("=!<>+-*/%&|^?", w->w[i - 1].k) && !strchr("=>", w->w[i + 1].k)) { /* s=null;  xs[k]=null;  new P{N=null}  string s=null in ( ) */
        int e = value_over(w, i + 1, w->n), x = sign(w, i - 1, ']') ? opens_at(w, i - 2) - 1 : i - 1;
        if (sign(w, i - 1, '}')) x = opens_at(w, i - 2) - 1; /* string N{get;set;}=null; */
        if (x < 0 || !sign(w, x, 'a')) continue;
        int o = strchr("{,", w->w[x - 1].k) ? opens_at(w, x - 1) : 0;
        bool made = o > 1 && sign(w, o, '{') && (sign(w, o - 1, ')') || (sign(w, o - 1, 'a') && same_word(w, o - 2, "new")) || same_word(w, o - 1, "with"));
        int in = made || in_a_class(w, x) ? -1 : empty_scope(x, word_at(w, x), of_it(w, x));
        if (gives_null(w, i + 1, e, -1)) more |= now_empty(sign(w, i - 1, ']') ? 'e' : 'v', word_at(w, x), in);
        if (sign(w, i - 1, ']')) continue;
        if (same_word(w, i + 1, "new") && same_word(w, i + 2, "string") && sign(w, i + 3, '[') && sign(w, e - 1, ']') && !sign(w, i + 4, ']')) more |= now_empty('e', word_at(w, x), in);
        int l = sign(w, e - 1, '}') ? opens_at(w, e - 2) : sign(w, i + 1, '[') && sign(w, e - 1, ']') ? i + 1 : -1; /* {"a",null} */
        if (l > i) for (int q = l + 1; q < e - 1; q = next_comma(w, q, e - 1) + 1) if (same_word(w, q, "null") && next_comma(w, q, e - 1) == q + 1) more |= now_empty('e', word_at(w, x), in);
        if (same_word(w, i + 1, "new") && sign(w, i + 2, 'a')) { /* new Dictionary<string,string>{...}: a , in the < > ends nothing */
          int t = whole_type(w, i + 2, w->n);
          if (sign(w, t, '(')) t = closing(w, t, w->n) + 1;
          if (sign(w, t, '{')) t = closing(w, t, w->n) + 1;
          if (t > e && t <= w->n) e = t;
        }
        if (e > i + 2 && holds_nulls(w, i + 1, e)) more |= now_empty('e', word_at(w, x), in);
        if (e == i + 2 || (of_it(w, e - 1) && plain_path(w, i + 1, e))) if (sign(w, e - 1, 'a') && may_be_empty('e', word_at(w, e - 1), empty_scope(e - 1, word_at(w, e - 1), of_it(w, e - 1)))) more |= now_empty('e', word_at(w, x), in);
      }
      if (same_word(w, i, "return") && !sign(w, i + 1, ';')) {
        int g = around_it(f, n, i);
        if (g >= 0 && holds_nulls(w, i + 1, value_over(w, i + 1, w->n))) more |= now_empty('l', word_at(w, f[g].name), -1);
        if (gives_null(w, i + 1, value_over(w, i + 1, w->n), -1)) {
          if (g >= 0) more |= now_empty('f', word_at(w, f[g].name), -1);
          else for (int o = opens_at(w, i - 1); o > 1; o = opens_at(w, o - 1)) if (same_word(w, o - 1, "get")) { int p = opens_at(w, o - 1); if (p > 0 && sign(w, p - 1, 'a')) more |= now_empty('v', word_at(w, p - 1), -1); break; }
        }
      }
      if (pair(w, i, "=>") && (sign(w, i - 1, 'a') || sign(w, i - 1, ')'))) {
        int e = value_over(w, i + 2, w->n), x = sign(w, i - 1, ')') ? opens_at(w, i - 2) - 1 : i - 1;
        bool g = same_word(w, x, "get");
        if (x < 1 || !sign(w, x, 'a') || !sign(w, e, ';') || !(g || in_a_class(w, x))) continue;
        if (g) { x = opens_at(w, x - 1) - 1; if (x < 1) continue; }
        if (gives_null(w, i + 2, e, -1)) more |= now_empty(sign(w, i - 1, ')') ? 'f' : 'v', word_at(w, x), -1);
        if (holds_nulls(w, i + 2, e)) more |= now_empty(sign(w, i - 1, ')') ? 'l' : 'e', word_at(w, x), -1);
      }
      if (sign(w, i, '(') && sign(w, i - 1, 'a') && of_it(w, i - 1) && in_words(w, i - 1, (const char *const[]){"Add", "Enqueue", "Push", "Insert", 0}) && sign(w, i - 3, 'a')) { /* xs.Add(null) */
        int c = closing(w, i, w->n), last = i + 1, x = i - 3;
        for (int q = i + 1; q < c; q = next_comma(w, q, c) + 1) last = q;
        if (gives_null(w, last, c, -1)) more |= now_empty('e', word_at(w, x), empty_scope(x, word_at(w, x), of_it(w, x)));
      }
      if (same_word(w, i, "foreach") && sign(w, i + 1, '(')) { /* foreach(var x in xs) */
        int c = closing(w, i + 1, w->n), m = i + 2;
        while (m < c && !same_word(w, m, "in")) m++;
        if (m < c && sign(w, m - 1, ')') && sign(w, m - 2, 'a') && sign(w, m - 3, ',') && holds_nulls(w, m + 1, c)) more |= now_empty('v', word_at(w, m - 2), empty_scope(m - 2, word_at(w, m - 2), false)); /* foreach(var (k,v) in table) */
        if (m >= c || !sign(w, m - 1, 'a') || sign(w, m - 2, '(')) continue;
        bool some = sign(w, c - 1, 'a') && plain_path(w, m + 1, c) && may_be_empty('e', word_at(w, c - 1), empty_scope(c - 1, word_at(w, c - 1), of_it(w, c - 1)));
        some = some || holds_nulls(w, m + 1, c);
        if (some) { char *T = guess(w, m + 1, c); if (T && (has_front(no_ask(T), "Dictionary<") || has_front(no_ask(T), "SortedDictionary<"))) { more |= now_empty('v', "Value", -1); continue; } }
        if (!some) { char *T = guess(w, m + 1, c), *E = T ? each_of(T) : 0; some = E && E[strlen(E) - 1] == '?'; }
        if (some) more |= now_empty('v', word_at(w, m - 1), empty_scope(m - 1, word_at(w, m - 1), false));
      }
      if (sign(w, i, 'a') && of_it(w, i) && sign(w, i + 1, '(') && sign(w, i + 2, 'a') && pair(w, i + 3, "=>") && in_words(w, i, (const char *const[]){"Select", "ForEach", "Sum", "OrderBy", "OrderByDescending", "GroupBy", 0})) { /* names.Select(s=>$"<{s}>") */
        int v = value_start(w, i - 1);
        if (v >= 0 && holds_nulls(w, v, i - 1)) {
          char *T = guess(w, v, i - 1);
          bool table = T && (has_front(no_ask(T), "Dictionary<") || has_front(no_ask(T), "SortedDictionary<"));
          more |= now_empty('v', table ? "Value" : word_at(w, i + 2), table ? -1 : empty_scope(i + 2, word_at(w, i + 2), false));
        }
      }
      if (sign(w, i, 'a') && sign(w, i + 1, '(')) { /* f(null), new P(null,1), f(out var x) */
        int c = closing(w, i + 1, w->n), given = i + 2 < c ? arguments_of(w, i + 1, c) : 0;
        if (!given) continue;
        if (same_word(w, i, "TryGetValue") && of_it(w, i)) { if (sign(w, c - 1, 'a') && !same_word(w, c - 1, "_")) more |= now_empty('v', word_at(w, c - 1), empty_scope(c - 1, word_at(w, c - 1), false)); continue; }
        int r = same_word(w, i - 1, "new") ? class_named(w, word_at(w, i)) : -1;
        for (int k = -1; k < n; k++) {
          int o = k < 0 ? (r > 0 && sign(w, r + 1, '(') ? r + 1 : -1) : same_word(w, f[k].name, word_at(w, i)) && f[k].name != i ? f[k].o : -1, z = o < 0 ? 0 : closing(w, o, w->n);
          if (o < 0) continue;
          int takes = o + 1 < z ? arguments_of(w, o, z) : 0;
          if (given > takes) continue;
          for (int q = i + 2, p = o + 1; q < c && p < z; q = next_comma(w, q, c) + 1, p = comma_between(w, p, z) + 1) {
            int e = next_comma(w, q, c), pe = comma_between(w, p, z), v = q, to = pe - 1;
            for (int m = p; m < pe; m++) if (sign(w, m, '=') ) { to = m - 1; break; }
            if (sign(w, q, 'a') && sign(w, q + 1, ':')) { v = q + 2; to = -1; for (int m = o + 1; m < z; m++) if (same_word(w, m, word_at(w, q)) && strchr(",)=", w->w[m + 1].k)) to = m; }
            if (to < 0) continue;
            int in = k < 0 ? -1 : f[k].name;
            if (same_word(w, v, "out") || same_word(w, v, "ref")) { if (sign(w, e - 1, 'a') && !same_word(w, e - 1, "_") && may_be_empty('v', word_at(w, to), in)) more |= now_empty('v', word_at(w, e - 1), empty_scope(e - 1, word_at(w, e - 1), of_it(w, e - 1))); }
            else if (gives_null(w, v, e, -1)) more |= now_empty('v', word_at(w, to), in);
          }
        }
      }
    }
  }
}
static char *empty_shown_, *empty_name_, *empty_at_; /* static string Shown(int? value_){...}: for f(1) that gives an int?. it is asked once */
static char *shown_or_not(Words *w, int a, int b, const char *shape) { /* s: (s??"")   n of int?: (n==null?"":$"{n}")   0: it is not known how */
  char *T = guess(w, a, b), *x = part(w, a, b);
  bool ask = false, path = true;
  int o = sign(w, b - 1, ')') ? opens_at(w, b - 2) : 0;
  if (T && eq(no_ask(T), "string") && o > a + 2 && same_word(w, o - 1, "GetValueOrDefault") && plain_path(w, a, o - 2) && b - o == 3) return fmt("(%s.ContainsKey(%s)?%s[%s]:\"\")", part(w, a, o - 2), part(w, o + 1, b - 1), part(w, a, o - 2), part(w, o + 1, b - 1));
  for (int k = a; k < b; k++) { if (sign(w, k, '?') && strchr(".[", w->w[k + 1].k)) ask = true; if (!strchr("a.?", w->w[k].k)) path = false; }
  if (T && eq(no_ask(T), "string") && !*shape) return value_over(w, a, b) >= b && b - a > 1 && !path && !sign(w, b - 1, ')') ? fmt("((%s)??\"\")", x) : fmt("(%s??\"\")", x);
  if (T && !can_be_null(w, T) && !(ask && !each_of(T))) return 0;
  if (T && *T == '(') return 0;
  if (!T && path && b - a > 2 && !*shape) { /* row.Product.Name, and what the row is nobody knows here: every Name of the program is a string */
    bool texts = false, others = false;
    for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, word_at(w, b - 1)) && !of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && strchr(",);={", w->w[k + 1].k) && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "case", "throw", "await", "not", 0})) { if (same_word(w, k - 1 - sign(w, k - 1, '?'), "string") && !of_it(w, k - 1 - sign(w, k - 1, '?'))) texts = true; else others = true; }
    if (texts && !others) return fmt("(%s??\"\")", x);
  }
  if (path) return fmt("(%s==null?\"\":$\"{%s%s}\")", x, x, shape);
  char *A = class_around(w, a), *it = fmt("(%s value_){return value_==null?\"\":$\"{value_%s}\";}", T, shape), *at;
  int in = T && A && ((T[strlen(T) - 1] == '?' && class_named(w, no_ask(T)) < 0) || (class_named(w, no_ask(T)) >= 0 && !strchr(T, '<') && !*shape)) ? class_named(w, A) : -1; /* an int?, or an object: pets.Get(9) */
  if (in >= 0 && class_named(w, no_ask(T)) >= 0) it = fmt("(%s value_){return value_==null?\"\":$\"{value_}\";}", no_ask(T));
  if (in < 0 || same_word(w, in - 1, "interface")) return 0;
  if (empty_shown_ && strstr(empty_shown_, it)) return fmt("%s(%s)", empty_name_, x); /* the same one twice */
  if ((at = strstr(w->s, it))) { char *s = at; while (s > w->s && name_sign(s[-1])) s--; return fmt("%s(%s)", slice(s, 0, (int)(at - s)), x); }
  if (empty_shown_) return 0; /* one at a time */
  empty_name_ = free_name(w, "Shown");
  for (int k = 1; anywhere(w, 0, w->n, empty_name_); k++) empty_name_ = fmt("Shown%d", k);
  empty_shown_ = fmt("static string %s%s ", empty_name_, it);
  empty_at_ = A;
  return fmt("%s(%s)", empty_name_, x);
}
static bool named_empty(const char *t) { /* one of the names stands in there */
  if (strstr(t, "?.") || strstr(t, "null") || strstr(t, "OrDefault") || strstr(t, ".Find")) return true;
  for (int i = 0; i < nempty_; i++) for (const char *p = t; (p = strstr(p, empty_[i].name)); p++) if ((p == t || !name_sign(p[-1])) && !name_sign(p[strlen(empty_[i].name)])) return true;
  return false;
}
static char *empties_in_text(Words *w, int i) { /* $"[{s}]": $"[{(s??"")}]" */
  char *t = word_at(w, i), *front = fmt("%s(", slice(w->s, 0, w->w[i].from)), *behind = fmt(")%s", w->s + w->w[i].from);
  Buf b = {0};
  int done = 0;
  if (t[1] != '"') return 0;
  for (int a = 2; t[a]; a++) {
    if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
    if (t[a] != '{') continue;
    int cut = -1, e = hole_end(t, a, &cut);
    if (e < 0) return 0;
    char *x = slice(t, a + 1, cut);
    if (named_empty(x)) {
      Words y = words_of(fmt("%s%s%s", front, x, behind));
      int c = i < y.n && sign(&y, i, '(') ? closing(&y, i, y.n) : 0, colon = cut;
      if (c > i + 1 && gives_null(&y, i + 1, c, i)) {
        while (colon < e && t[colon] != ':') colon++;
        char *now = shown_or_not(&y, i + 1, c, slice(t, colon, e));
        if (now) { put(&b, slice(t, done, a + 1)); put(&b, now); put(&b, slice(t, cut, strstr(now, "??\"\")") && colon < e ? e : colon)); done = e; }
      }
    }
    a = e;
  }
  if (!b.n) return 0;
  put(&b, t + done);
  return b.p;
}
static int postfix_end(Words *w, int i) { /* behind a?.b(1)[2].c */
  int e = i + 1;
  if (sign(w, i, '(')) e = closing(w, i, w->n) + 1;
  for (;;) {
    if (sign(w, e, '(') || sign(w, e, '[')) { e = closing(w, e, w->n) + 1; continue; }
    if (sign(w, e, '.') && sign(w, e + 1, 'a')) { e += 2; continue; }
    if (sign(w, e, '?') && sign(w, e + 1, '.') && sign(w, e + 2, 'a')) { e += 3; continue; }
    if (sign(w, e, '!') && !sign(w, e + 1, '=')) { e++; continue; }
    return e;
  }
}
static bool text_around(Words *w, int a, int e) { /* "a"+n+"b" is a text */
  if (sign(w, a - 1, '+')) {
    int s = a - 1;
    while (s > 1 && !strchr("([{,;:?=", w->w[s - 1].k) && !in_words(w, s - 1, (const char *const[]){"return", "throw", "in", 0}) && !pair(w, s - 2, "=>")) s = strchr(")]}", w->w[s - 1].k) ? opens_at(w, s - 2) : s - 1;
    char *T = s < a - 1 ? guess(w, s, a - 1) : 0;
    if (T && eq(no_ask(T), "string")) return true;
  }
  if (!sign(w, e, '+') || sign(w, e + 1, '+') || sign(w, e + 1, '=')) return false;
  if (sign(w, e + 1, '"')) return true;
  char *T = guess(w, e + 1, postfix_end(w, e + 1));
  return T && eq(no_ask(T), "string") && !(sign(w, a - 1, '+') && a > 2 && !strchr("(,=", w->w[a - 2].k));
}
static char *shown_nulls(Words *w) {
  find_empties(w);
  nhabits = 0;
  empty_shown_ = empty_name_ = empty_at_ = 0;
  for (int i = 2; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && sign(w, i - 1, ':') && sign(w, i - 2, '"') && w->w[i - 2].to - w->w[i - 2].from == 2 && sign(w, i - 3, '?') && same_word(w, i - 4, "null")) continue; /* it is asked there */
    if (sign(w, i, '"')) { char *now = w->s[w->w[i].from] == '$' ? empties_in_text(w, i) : 0; if (now) cut_words(w, i, i + 1, now); continue; }
    if (sign(w, i, '+') && sign(w, i + 1, '=') && sign(w, i - 1, 'a')) { /* s+="a"; and s is null: s=(s??"")+("a"); */
      int s = i - 1, z = value_over(w, i + 2, w->n);
      while (of_it(w, s)) s -= 2;
      if (strchr("{};", w->w[s - 1].k) && sign(w, z, ';') && plain_path(w, s, i) && gives_null(w, s, i, -1)) {
        char *T = guess(w, s, i), *x = part(w, s, i);
        if (T && eq(no_ask(T), "string")) { cut_words(w, i, i + 2, fmt("=(%s??\"\")+(", x)); cut_words(w, z, z, ")"); i = z; }
      }
      continue;
    }
    if (same_word(w, i, "Join") && of_it(w, i) && (same_word(w, i - 2, "string") || same_word(w, i - 2, "String")) && sign(w, i + 1, '(')) { /* string.Join(",",xs.Select(p=>p.Name)) */
      int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), z = c;
      if (m >= c || next_comma(w, m + 1, c) < c) continue;
      if (sign(w, z - 1, ')') && sign(w, z - 2, '(') && in_words(w, z - 3, (const char *const[]){"ToList", "ToArray", 0})) z -= 4;
      int o = sign(w, z - 1, ')') ? opens_at(w, z - 2) : 0;
      if (o > m && same_word(w, o - 1, "Select") && sign(w, o + 1, 'a') && pair(w, o + 2, "=>")) {
        char *now = gives_null(w, o + 4, z - 1, -1) ? shown_or_not(w, o + 4, z - 1, "") : 0;
        if (now) { cut_words(w, o + 4, z - 1, now); i = c; }
        continue;
      }
      char *T = guess(w, m + 1, c), *E = T ? each_of(T) : 0, *x = free_name(w, "each_");
      bool some = (E && E[strlen(E) - 1] == '?') || (sign(w, c - 1, 'a') && plain_path(w, m + 1, c) && E && can_be_null(w, E) && may_be_empty('e', word_at(w, c - 1), empty_scope(c - 1, word_at(w, c - 1), of_it(w, c - 1))));
      some = some || (E && holds_nulls(w, m + 1, c));
      if (some) { cut_words(w, c, c, eq(no_ask(E), "string") ? fmt(".Select(%s=>(%s??\"\"))", x, x) : fmt(".Select(%s=>(%s==null?\"\":$\"{%s}\"))", x, x, x)); i = c; }
      continue;
    }
    if (same_word(w, i, "Concat") && of_it(w, i) && in_words(w, i - 2, (const char *const[]){"string", "String", 0}) && sign(w, i + 1, '(')) { /* string.Concat("a",s): (""+("a")+(s)) */
      int c = closing(w, i + 1, w->n);
      bool some = false;
      Buf b = {0};
      if (next_comma(w, i + 2, c) >= c) { /* string.Concat(names) */
        char *T = holds_nulls(w, i + 2, c) ? guess(w, i + 2, c) : 0, *E = T ? each_of(T) : 0, *x = free_name(w, "each_");
        if (E && eq(no_ask(E), "string")) { cut_words(w, c, c, fmt(".Select(%s=>(%s??\"\"))", x, x)); i = c; }
        continue;
      }
      for (int q = i + 2, e; q < c; q = e + 1) { e = next_comma(w, q, c); some |= gives_null(w, q, e, -1); put(&b, fmt(sign(w, q, '"') && e == q + 1 ? "+%s" : plain_path(w, q, e) ? "+%s" : "+(%s)", part(w, q, e))); }
      if (some) { cut_words(w, i - 2, c + 1, fmt("(\"\"%s)", b.p)); i = c; }
      continue;
    }
    if (!(sign(w, i, 'a') || sign(w, i, '(')) || of_it(w, i) || (sign(w, i, '(') && (strchr("a>)]", w->w[i - 1].k)))) continue;
    if (in_words(w, i, (const char *const[]){"new", "return", "null", "var", "if", "while", "for", "foreach", "throw", "else", "case", 0})) continue;
    int e = postfix_end(w, i);
    if (sign(w, i, '(') && e == closing(w, i, w->n) + 1 && !(sign(w, i - 1, '+') || sign(w, e, '+'))) continue;
    bool call = sign(w, i - 1, '(') && sign(w, e, ')') && of_it(w, i - 2) && ((same_word(w, i - 4, "Console") && in_words(w, i - 2, (const char *const[]){"Write", "WriteLine", 0})) || (same_word(w, i - 2, "Append") && !same_word(w, i - 4, "Enumerable") && guess(w, value_start(w, i - 3), i - 3) && eq(guess(w, value_start(w, i - 3), i - 3), "StringBuilder")));
    bool plus = (sign(w, i - 1, '+') && !sign(w, i - 2, '+')) || (sign(w, e, '+') && !sign(w, e + 1, '+') && !sign(w, e + 1, '='));
    bool said = e > i + 4 && sign(w, e - 1, ')') && sign(w, e - 2, '(') && same_word(w, e - 3, "ToString") && of_it(w, e - 3) && !sign(w, e - 5, '?');
    for (int k = i; k < e && said; k++) if (sign(w, k, '?') && sign(w, k + 1, '.')) said = false; /* a?.N.ToString() is null where a is */
    if (said) { /* n.ToString() of an int? */
      char *T = gives_null(w, i, e - 4, -1) ? guess(w, i, e - 4) : 0;
      if (T && T[strlen(T) - 1] == '?' && !eq(T, "string?") && class_named(w, no_ask(T)) < 0) { char *now = shown_or_not(w, i, e - 4, ""); if (now) { cut_words(w, i, e, now); i = e - 1; } }
      continue;
    }
    if (!call && !plus) continue;
    if (!gives_null(w, i, e, -1)) continue;
    if (!call && !text_around(w, i, e)) { char *T = guess(w, i, e); if (!T || !eq(no_ask(T), "string")) continue; }
    char *now = shown_or_not(w, i, e, "");
    if (now) { cut_words(w, i, e, now); i = e - 1; }
  }
  if (empty_shown_) { int o = find_sign(w, class_named(w, empty_at_), w->n, '{'); cut_words(w, o + 1, o + 1, empty_shown_); }
  return nhabits ? with_habits(w->s) : 0;
}
static char *null_in_count(Words *w, int a, int e) { /* n*1.5 where n is an int?: n==null. 0: nothing in there can be null, or it is more than numbers */
  bool counts = false;
  char *names[8];
  int n = 0;
  for (int k = a; k < e; k++) {
    if (strchr("+-*/%", w->w[k].k)) { counts = true; continue; }
    if (strchr("0()", w->w[k].k)) continue;
    if (sign(w, k, '.') && sign(w, k - 1, '0')) { k++; continue; } /* 1.5 */
    if (!sign(w, k, 'a')) return 0;
    int z = path_end(w, k) + 1;
    if (z > e || sign(w, z, '(') || sign(w, z, '[') || sign(w, z, '?') || same_word(w, k, "null") || same_word(w, k, "new")) return 0;
    char *T = 0;
    for (int q = k - 1; q > 2 && !T && z == k + 1; q--) if (same_word(w, q, word_at(w, k)) && !of_it(w, q)) { /* int? n */
      if (sign(w, q - 1, '?') && sign(w, q - 2, 'a') && number_rank(word_at(w, q - 2))) T = fmt("%s?", word_at(w, q - 2));
      else if (sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"return", "in", "else", "is", "and", "or", "not", "case", 0})) break;
    }
    if (!T) T = guess(w, k, z);
    if (!T || !number_rank(no_ask(T))) return 0;
    if (T[strlen(T) - 1] == '?') { bool had = false; for (int q = 0; q < n; q++) had |= eq(names[q], part(w, k, z)); if (n == 8) return 0; if (!had) names[n++] = part(w, k, z); }
    k = z - 1;
  }
  if (!counts || !n) return 0;
  Buf b = {0};
  put(&b, "");
  for (int q = 0; q < n; q++) put(&b, fmt("%s%s==null", q ? "||" : "", names[q]));
  return b.p;
}
static char *null_counts(Words *w) { /* double? d=n*1.5; where n is an int?: d=n==null?null:n*1.5;   n+=2; too   $"{n+1}": nothing is shown */
  char *when;
  nhabits = 0;
  for (int i = 2; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && word_at(w, i)[1] == '"' && !(sign(w, i - 1, ':') && sign(w, i - 2, '"'))) {
      char *t = word_at(w, i), *front = fmt("%s(", slice(w->s, 0, w->w[i].from)), *behind = fmt(")%s", w->s + w->w[i].from);
      for (int a = 2; t[a]; a++) {
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        int cut = -1, e = hole_end(t, a, &cut), colon = cut;
        if (e < 0) break;
        char *x = slice(t, a + 1, cut);
        if (strpbrk(x, "+-*/%") && !strpbrk(x, "\"'?=[")) {
          Words y = words_of(fmt("%s%s%s", front, x, behind));
          int c = i < y.n && sign(&y, i, '(') ? closing(&y, i, y.n) : 0;
          while (colon < e && t[colon] != ':') colon++;
          if (c > i && (when = null_in_count(&y, i + 1, c))) { nhabits = 0; cut_words(w, i, i + 1, fmt("%s(%s?\"\":$\"{%s%s}\")%s", slice(t, 0, a + 1), when, x, slice(t, colon, e), fmt("%s%s", slice(t, cut, colon), t + e))); return with_habits(w->s); }
        }
        a = e;
      }
      continue;
    }
    if (same_word(w, i, "Console") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"Write", "WriteLine", 0}) && sign(w, i + 3, '(')) {
      int c = closing(w, i + 3, w->n);
      if ((when = null_in_count(w, i + 4, c))) cut_words(w, i + 4, c, fmt("(%s?\"\":$\"{%s}\")", when, part(w, i + 4, c)));
      continue;
    }
    bool gives = same_word(w, i, "return"), sets = sign(w, i, '=') && sign(w, i - 1, 'a') && !strchr("=>", w->w[i + 1].k), more = strchr("+-*/%", w->w[i].k) && sign(w, i + 1, '=') && sign(w, i - 1, 'a'), one = (pair(w, i, "++") || pair(w, i, "--")) && sign(w, i - 1, 'a') && sign(w, i + 2, ';');
    if (!gives && !sets && !more && !one) continue;
    int a = i + 1 + more, e = value_over(w, a, w->n);
    if (!sign(w, e, ';')) continue;
    if (more || one) {
      int s = i - 1;
      while (of_it(w, s)) s -= 2;
      if (!strchr("{};", w->w[s - 1].k)) continue;
      char *x = part(w, s, i), *sum = fmt("%s%s%s", x, slice(w->s, w->w[i].from, w->w[i].to), one ? "1" : e == a + 1 ? part(w, a, e) : fmt("(%s)", part(w, a, e)));
      Words y = words_of(fmt("%s%s%s", slice(w->s, 0, w->w[s].from), sum, w->s + w->w[e].from));
      int z = value_over(&y, s, y.n);
      if ((when = null_in_count(&y, s, z))) { cut_words(w, i, e, fmt("=%s?null:%s", when, sum)); i = e; }
      continue;
    }
    if ((when = null_in_count(w, a, e))) { cut_words(w, a, a, fmt("%s%s?null:", gives ? " " : "", when)); i = e; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *outs_of_families(Words *w) { /* override bool TryWithdraw(int n,out string why){...Take(n);...} and something is thrown: the result gets its struct before the exceptions get theirs */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"override", "virtual", "abstract", 0})) continue;
    int o = find_sign(w, i, w->n, '('), z = find_sign(w, i, w->n, ';'), b = find_sign(w, i, w->n, '{');
    if (o < z && o < b && anywhere(w, o, closing(w, o, w->n), "out")) return no_outs(w);
  }
  return 0;
}
static int one_sign(const char *p) { /* how long is [.?!] or , or \d at p, if it is one letter of ASCII. 0: something else */
  int n = 0;
  if (*p == '[') { for (n = 1 + (p[1] == '^'); p[n] && p[n] != ']'; n++) if (p[n] == '\\' && p[n + 1]) n++; if (!p[n] || p[1] == '^') return 0; n++; }
  else if (*p == '\\') n = p[1] && !strchr("bBpPkAzZG0123456789", p[1]) ? 2 : 0;
  else n = *p && !strchr("(){}.*+?^$|\"", *p);
  for (int i = 0; i < n; i++) if ((unsigned char)p[i] > 126) return 0;
  return n;
}
static bool in_sign(const char *p, int n, int c) { /* is c one of [a-z_] or \d */
#define WORD_(k, c) ((k) == 'd' ? isdigit(c) != 0 : (k) == 'w' ? isalnum(c) || (c) == '_' : (k) == 's' ? isspace(c) != 0 : (k) == 'n' ? (c) == '\n' : (k) == 't' ? (c) == '\t' : (k) == (c))
  if (*p == '\\') return WORD_(p[1], c);
  if (*p != '[') return *p == c;
  for (int i = 1; i < n - 1; i++) {
    if (p[i] == '\\') { i++; if (WORD_(p[i], c)) return true; continue; }
    if (p[i + 1] == '-' && i + 2 < n - 1) { if (c >= p[i] && c <= p[i + 2]) return true; i += 2; continue; }
    if (p[i] == c) return true;
  }
  return false;
}
static char *looks_around(Words *w) { /* Regex.Split(s,@"(?<=[.?!])\s+")  Regex.Split(s,"(?=[A-Z])")  Regex.Replace(s,"(?<!^)([A-Z])","_$1"): a function of the program does it with a pattern that looks at nothing around it */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Regex") || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"Split", "Replace", 0}) || !sign(w, i + 3, '(') || of_it(w, i)) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), e = m < c ? next_comma(w, m + 1, c) : c;
    bool split = same_word(w, i + 2, "Split");
    int v = m + 1; /* the pattern. @"..." may be two words */
    if (m >= c || (split ? e != c : e >= c || next_comma(w, e + 1, c) < c)) continue;
    if (sign(w, v, '@')) v++;
    if (!sign(w, v, '"') || v + 1 != e) continue;
    char *t = word_at(w, v), *p = strchr(t, '"'), *in = class_around(w, i);
    if (!p || *t == '$' || !in) continue;
    bool verbatim = *t == '@' || v > m + 1;
    p = slice(p, 1, (int)strlen(p) - 1);
    if (!verbatim) { Buf b = {0}; put(&b, ""); bool odd = false; for (int k = 0; p[k]; k++) { if (p[k] == '\\') { if (p[k + 1] != '\\') odd = true; k++; } put_n(&b, p + k, 1); } if (odd) continue; p = b.p; }
    bool inside = has_front(p, "(?<!^)");
    if (inside) p += 6;
    const char *name = 0, *does = 0;
    char *pattern = 0;
    if (split && !inside && has_front(p, "(?<=")) {
      int n = one_sign(p + 4);
      const char *rest = p + 4 + n + 1;
      if (!n || p[4 + n] != ')' || !(eq(rest, "") || eq(rest, "\\s+") || eq(rest, "\\s*") || eq(rest, " ") || eq(rest, " +") || eq(rest, " *")) || memchr(p + 4, ' ', (size_t)n) || strstr(slice(p, 4, 4 + n), "\\s") || strstr(slice(p, 4, 4 + n), "\\W") || strstr(slice(p, 4, 4 + n), "\\D") || strstr(slice(p, 4, 4 + n), "\\S")) continue;
      pattern = fmt("%s%s", slice(p, 4, 4 + n), rest);
      name = "SplitBehind";
      does = "static string[] SplitBehind(string text,string pattern){var parts=new List<string>();int from=0;foreach(Match m in Regex.Matches(text,pattern)){parts.Add(text.Substring(from,m.Index+1-from));from=m.Index+m.Value.Length;}parts.Add(text.Substring(from));return parts.ToArray();} ";
    } else if (split && has_front(p, "(?=")) {
      int n = one_sign(p + 3);
      if (!n || p[3 + n] != ')' || p[4 + n]) continue;
      pattern = slice(p, 3, 3 + n);
      name = inside ? "SplitInside" : "SplitBefore";
      does = inside ? "static string[] SplitInside(string text,string pattern){var parts=new List<string>();int from=0;foreach(Match m in Regex.Matches(text,pattern)){if(m.Index>0){parts.Add(text.Substring(from,m.Index-from));from=m.Index;}}parts.Add(text.Substring(from));return parts.ToArray();} "
                    : "static string[] SplitBefore(string text,string pattern){var parts=new List<string>();int from=0;foreach(Match m in Regex.Matches(text,pattern)){parts.Add(text.Substring(from,m.Index-from));from=m.Index;}parts.Add(text.Substring(from));return parts.ToArray();} ";
    } else if (!split && !inside && has_front(p, "(?<=")) { /* Regex.Replace(s,"(?<=[a-z])([A-Z])","_$1"): Regex.Replace(s,"([a-z])([A-Z])","$1_$2") */
      int n = one_sign(p + 4), g = n && p[4 + n] == ')' && p[5 + n] == '(', q = 5 + n + g, l = n && p[4 + n] == ')' ? one_sign(p + q) : 0;
      if (!l || (g && p[q + l] != ')') || p[q + l + g] || !sign(w, e + 1, '"') || e + 2 != c || word_at(w, e + 1)[0] != '"') continue;
      bool both = strstr(p, "\\W") || strstr(p, "\\D") || strstr(p, "\\S");
      for (int k = 1; k < 127 && !both; k++) both = in_sign(p + 4, n, k) && in_sign(p + q, l, k);
      char *by = word_at(w, e + 1);
      if (both || strstr(by, "${") || strstr(by, "$0") || strstr(by, "$&") || strstr(by, "$2")) continue;
      Buf b = {0};
      put(&b, "\"$1");
      for (int k = 1; by[k]; k++) { if (by[k] == '$' && by[k + 1] == '1') { put(&b, "$2"); k++; } else put_n(&b, by + k, 1); }
      nhabits = 0;
      cut_words(w, m + 1, e, fmt("@\"(%s)(%s)\"", slice(p, 4, 4 + n), slice(p, q, q + l)));
      cut_words(w, e + 1, e + 2, b.p);
      return with_habits(w->s);
    } else if (!split && inside && !strstr(p, "(?") && !strchr(p, '^') && !strstr(p, "\\b") && !strstr(p, "\\B")) {
      pattern = p;
      name = "ReplaceInside";
      does = "static string ReplaceInside(string text,string pattern,string by){if(text.Length<2)return text;return text.Substring(0,1)+Regex.Replace(text.Substring(1),pattern,by);} ";
    } else continue;
    if (strchr(pattern, '"')) continue;
    int at = -1; /* it stands in a class of the program already */
    char *home = 0;
    for (int k = 1; k + 1 < w->n && at < 0; k++) if (same_word(w, k, name) && sign(w, k + 1, '(') && sign(w, k - 1, 'a') == !sign(w, k - 1, ']') && same_word(w, k + 2, "string") && same_word(w, k + 3, "text")) { at = k; home = class_around(w, k); }
    if (at < 0 && anywhere(w, 0, w->n, name)) continue;
    int o = find_sign(w, class_named(w, in), w->n, '{');
    nhabits = 0;
    if (at < 0) cut_words(w, o + 1, o + 1, does);
    cut_words(w, i, i + 3, at >= 0 && home && !eq(home, in) ? fmt("%s.%s", home, name) : fmt("%s", name));
    cut_words(w, m + 1, e, fmt("@\"%s\"", pattern));
    char *made = with_habits(w->s);
    if (made && at >= 0 && home && !eq(home, in) && !same_word(w, header_start(w, at), "public")) { Words y = words_of(made); nhabits = 0; for (int k = 1; k + 3 < y.n; k++) if (same_word(&y, k, name) && same_word(&y, k + 2, "string") && same_word(&y, k + 3, "text")) { int h = header_start(&y, k); cut_words(&y, h, h, "public "); break; } char *now = with_habits(y.s); if (now) made = now; }
    return made;
  }
  return 0;
}
static char *match_length(Words *w) { /* m.Length of a Match: m.Value.Length */
  nhabits = 0;
  for (int i = 2; i < w->n; i++) {
    if (!same_word(w, i, "Length") || !of_it(w, i)) continue;
    int s = value_start(w, i - 1);
    char *T = s < 0 || same_word(w, i - 2, "Value") ? 0 : guess(w, s, i - 1);
    if (T && (eq(T, "Match") || eq(T, "Group"))) cut_words(w, i, i, "Value.");
  }
  return nhabits ? with_habits(w->s) : 0;
}
/* interface IVisitor{int Visit(Circle c);int Visit(Rect r);}: VisitCircle and VisitRect, in every class that is of its family and at every call */
typedef struct { int name, class_; char *new_; Over is; } Kin;
static Kin kin_[96];
static int nkin_, family_[64], nfamily_;
static bool kin_of(Words *w, int c, int p) { /* class c:p */
  int k = c + 1;
  if (sign(w, k, '<')) k = angle_end(w, k);
  if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
  if (!sign(w, k, ':')) return false;
  for (int q = k + 1, d = 0; q < w->n && !strchr("{;", w->w[q].k) && !same_word(w, q, "where"); q++) { if (sign(w, q, '<')) d++; else if (sign(w, q, '>')) d--; else if (!d && same_word(w, q, word_at(w, p))) return true; }
  return false;
}
static bool kin_above(Words *w, int c, int p, int deep) { /* p is c, or stands above it */
  if (c == p) return true;
  for (int q = 0; q < nfamily_ && deep < 12; q++) if (family_[q] != c && kin_of(w, c, family_[q]) && kin_above(w, family_[q], p, deep + 1)) return true;
  return false;
}
static char *kin_call(Words *w, Words *y, int i, bool *clear) { /* the name that the call at i of y gets. 0: it is no call of these */
  char *T = 0, *N = word_at(y, i);
  if (!sign(y, i + 1, '(')) return 0;
  if (of_it(y, i)) {
    int s = value_start(y, i - 1), z = i - 1 - sign(y, i - 2, '?');
    if (s > 0 && same_word(y, s - 1, "new")) s--;
    T = s < 0 ? 0 : z == s + 1 && in_words(y, s, (const char *const[]){"this", "base", 0}) ? class_around(y, i) : guess(y, s, z);
    if (!T && z == s + 1 && sign(y, s, 'a') && isupper((unsigned char)*word_at(y, s))) T = word_at(y, s);
    if (!T) { *clear = false; return 0; }
    T = no_ask(T);
  } else T = class_around(y, i);
  if (T && strchr(T, '<')) T = slice(T, 0, (int)(strchr(T, '<') - T)); /* IVisitor<int> */
  int at = T ? class_named(w, T) : -1, n = 0;
  bool ours = false;
  for (int q = 0; q < nfamily_; q++) ours |= family_[q] == at;
  if (!ours) return 0;
  Over of[8];
  char *to[8];
  for (int down = 0; down < 2 && !n; down++) for (int k = 0; k < nkin_; k++) {
    if (!same_word(w, kin_[k].name, N) || !(down ? kin_above(w, kin_[k].class_, at, 0) : kin_above(w, at, kin_[k].class_, 0))) continue;
    bool had = false;
    for (int q = 0; q < n; q++) had |= eq(to[q], kin_[k].new_);
    if (had) continue;
    if (n == 8) { *clear = false; return 0; }
    of[n] = kin_[k].is;
    to[n++] = kin_[k].new_;
  }
  if (!n) { *clear = false; return 0; }
  int meant = n == 1 ? 0 : over_meant(y, of, n, i + 1, clear);
  return *clear && meant >= 0 ? to[meant] : 0;
}
static char *names_of_families(Words *w) {
  static const char *const keep[] = {"Equals", "ToString", "CompareTo", "Compare", "GetHashCode", "Dispose", "Main", "GetEnumerator", 0}, *const kinds[] = {"class", "interface", "struct", "record", 0};
  int classes[256], nc = 0;
  for (int k = 0; k + 2 < w->n && nc < 256; k++) if (in_words(w, k, kinds) && sign(w, k + 1, 'a') && !in_words(w, k + 1, kinds)) classes[nc++] = k + 1;
  for (int first = 0; first < nc; first++) {
    nfamily_ = 0;
    family_[nfamily_++] = classes[first];
    for (int q = 0; q < nfamily_; q++) for (int k = 0; k < nc; k++) {
      bool in = false;
      for (int m = 0; m < nfamily_; m++) in |= family_[m] == classes[k];
      if (!in && nfamily_ < 64 && (kin_of(w, classes[k], family_[q]) || kin_of(w, family_[q], classes[k]))) family_[nfamily_++] = classes[k];
    }
    bool earlier = false;
    for (int q = 0; q < nfamily_; q++) earlier |= family_[q] < classes[first];
    if (earlier || nfamily_ < 2) continue;
    nkin_ = 0;
    bool full = false;
    for (int q = 0; q < nfamily_; q++) {
      int o = family_[q] + 1;
      while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1;
      if (!sign(w, o, '{')) continue;
      for (int i = o + 1, c = closing(w, o, w->n); i < c; i++) {
        if (strchr("{([", w->w[i].k)) { i = closing(w, i, c); continue; }
        if (pair(w, i, "=>") || sign(w, i, '=')) { i = find_sign(w, i, c, ';'); continue; }
        if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || !(sign(w, i - 1, 'a') || strchr(">]?", w->w[i - 1].k)) || same_word(w, i, word_at(w, family_[q])) || in_words(w, i, keep) || in_words(w, i - 1, (const char *const[]){"operator", "public", "private", "new", 0})) continue;
        if (nkin_ == 96) { full = true; break; }
        Kin *k = &kin_[nkin_];
        *k = (Kin){.name = i, .class_ = family_[q]};
        bool well = true;
        Buf b = {0};
        put(&b, word_at(w, i));
        for (int p = i + 2, z = closing(w, i + 1, w->n); p < z && well; p = comma_between(w, p, z) + 1) {
          int t = p;
          while (in_words(w, t, (const char *const[]){"out", "ref", "in", 0})) t++;
          int e = whole_type(w, t, z);
          e += sign(w, e, '?');
          if (e == t || !sign(w, e, 'a') || k->is.n == 16 || in_words(w, p, (const char *const[]){"this", "params", 0})) { well = false; break; }
          char *T = close_up(part(w, t, e));
          k->is.types[k->is.n++] = T;
          k->is.most++;
          if (!sign(w, e + 1, '=')) k->is.least++;
          for (bool up = true; *T; T++) { if (!name_sign(*T)) { up = true; continue; } char one[2] = {up ? (char)toupper((unsigned char)*T) : *T, 0}; put(&b, one); up = false; }
        }
        k->new_ = b.p;
        if (well) nkin_++; else full = true;
      }
    }
    for (int a = 0; a < nkin_ && !full; a++) {
      char *N = word_at(w, kin_[a].name);
      bool two = false, clear = true, seen = false;
      for (int b = 0; b < nkin_; b++) if (same_word(w, kin_[b].name, N)) { two |= !eq(kin_[b].new_, kin_[a].new_); seen |= b < a; }
      if (!two || seen) continue;
      for (int x = 1; x < 9; x++) { /* another family may have taken VisitCircle */
        bool used = false;
        for (int b = 0; b < nkin_; b++) if (same_word(w, kin_[b].name, N) && !eq(kin_[b].new_, N)) used |= anywhere(w, 0, w->n, x > 1 ? fmt("%s%d", kin_[b].new_, x) : kin_[b].new_);
        if (used) continue;
        for (int b = 0; b < nkin_ && x > 1; b++) if (same_word(w, kin_[b].name, N) && !eq(kin_[b].new_, N)) kin_[b].new_ = fmt("%s%d", kin_[b].new_, x);
        break;
      }
      nhabits = 0;
      for (int i = 1; i + 1 < w->n && clear; i++) {
        if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", N))) {
          char *t = word_at(w, i), *front = fmt("%s(", slice(w->s, 0, w->w[i].from)), *behind = fmt(")%s", w->s + w->w[i].from);
          Buf b = {0};
          int done = 0;
          for (int o = 2; t[o] && clear; o++) {
            if (t[o] == '{' && t[o + 1] == '{') { o++; continue; }
            if (t[o] != '{') continue;
            int cut = -1, e = hole_end(t, o, &cut);
            if (e < 0) { clear = false; break; }
            char *x = slice(t, o + 1, cut);
            if (strstr(x, fmt("%s(", N))) {
              Words y = words_of(fmt("%s%s%s", front, x, behind));
              int c = closing(&y, i, y.n);
              put(&b, slice(t, done, o + 1));
              int from = y.w[i].to;
              for (int k = i + 1; k < c && clear; k++) {
                if (sign(&y, k, '"') && strstr(word_at(&y, k), fmt("%s(", N))) clear = false;
                char *new_ = same_word(&y, k, N) ? kin_call(w, &y, k, &clear) : 0;
                if (new_) { put(&b, slice(y.s, from, y.w[k].from)); put(&b, new_); from = y.w[k].to; }
              }
              put(&b, slice(y.s, from, y.w[c].from));
              done = cut;
            }
            o = e;
          }
          if (clear && done) { put(&b, t + done); if (strcmp(b.p, t)) cut_words(w, i, i + 1, b.p); }
          continue;
        }
        if (!same_word(w, i, N)) continue;
        bool defines = false;
        for (int b = 0; b < nkin_; b++) if (kin_[b].name == i) { defines = true; if (!eq(kin_[b].new_, N)) cut_words(w, i, i + 1, kin_[b].new_); }
        if (defines || (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "in", "else", "await", "throw", "not", "and", "or", "is", "case", "do", 0}))) continue;
        if (!sign(w, i + 1, '(')) { if (strchr("(,=", w->w[i - 1].k) && strchr("),;", w->w[i + 1].k)) clear = false; continue; }
        char *new_ = kin_call(w, w, i, &clear);
        if (new_ && !eq(new_, N)) cut_words(w, i, i + 1, new_);
      }
      if (clear && nhabits) return with_habits(w->s);
    }
  }
  return 0;
}
static char *many_of_object(Words *w) { /* class Group{public Group Add(params Shape[] s){...}} new Group().Add(a,b).Add(c): .Add(new Shape[]{a,b}).Add(new Shape[]{c}) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int q = 0; q < n; q++) {
    int at = -1, before = 0;
    for (int k = f[q].o + 1; k < f[q].c; k = comma_between(w, k, f[q].c) + 1) { if (same_word(w, k, "params")) { at = k; break; } before++; }
    char *N = word_at(w, f[q].name), *C = class_around(w, f[q].name);
    if (at < 0 || !C || eq(N, C) || anywhere(w, header_start(w, f[q].name), f[q].name, "static")) continue;
    int e = whole_type(w, at + 1, f[q].c), mine = class_named(w, C);
    if (!sign(w, e - 1, ']') || mine < 0) continue;
    char *T = close_up(part(w, at + 1, e)), *E = part(w, at + 1, e - 2);
    bool well = true, over = false;
    for (int k = 0; k < n; k++) over |= k != q && same_word(w, f[k].name, N) && class_around(w, f[k].name) && eq(class_around(w, f[k].name), C);
    if (over || anywhere(w, header_start(w, f[q].name), f[q].name, "override") || anywhere(w, header_start(w, f[q].name), f[q].name, "virtual")) continue;
    char *given[12] = {0}; /* int priority=5,params Job[] needs: a call that leaves it out says 5 */
    if (before > 12) continue;
    nhabits = 0;
    for (int k = f[q].o + 1, m = 0; m < before; m++) {
      int z = comma_between(w, k, f[q].c), is = find_sign(w, k, z, '=');
      if (is < z) { given[m] = part(w, is + 1, z); cut_words(w, is, z, ""); }
      k = z + 1;
    }
    cut_words(w, at, at + 1, "");
    for (int i = 1; i + 1 < w->n && well; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", N))) { well = false; break; }
      if (!same_word(w, i, N) || !sign(w, i + 1, '(') || i == f[q].name) continue;
      char *of = 0;
      if (of_it(w, i)) {
        int s = value_start(w, i - 1), z = i - 1 - sign(w, i - 2, '?');
        if (s > 0 && same_word(w, s - 1, "new")) s--;
        of = s < 0 ? 0 : z == s + 1 && same_word(w, s, "this") ? class_around(w, i) : guess(w, s, z);
        if (!of && z == s + 1 && s >= 0 && isupper((unsigned char)*word_at(w, s)) && class_named(w, word_at(w, s)) < 0 && !of_name(w, s)) continue;
        if (!of) { well = false; break; }
        of = no_ask(of);
      } else { if (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "in", "else", "await", "throw", "not", "and", "or", "is", "case", "do", 0})) continue; of = class_around(w, i); }
      int c_ = of ? class_named(w, of) : -1;
      for (int deep = 0; deep < 8 && c_ >= 0 && c_ != mine; deep++) c_ = sign(w, c_ + 1, ':') ? class_named(w, word_at(w, c_ + 2)) : -1; /* a class made of it */
      if (c_ != mine) continue;
      int c = closing(w, i + 1, w->n), a = i + 2;
      int have = 0;
      for (int k = a; k < c; k = next_comma(w, k, c) + 1) { have++; if (sign(w, k, 'a') && sign(w, k + 1, ':')) well = false; }
      if (!well) break;
      for (int k = 0; k < before && a < c; k++) a = next_comma(w, a, c) + 1;
      if (have <= before) {
        Buf more = {0};
        put(&more, "");
        for (int m = have; m < before; m++) { if (!given[m]) { well = false; break; } put(&more, fmt("%s%s", m ? "," : "", given[m])); }
        put(&more, fmt("%snew %s[0]", before ? "," : "", E));
        cut_words(w, c, c, more.p);
        continue;
      }
      if (next_comma(w, a, c) >= c) {
        char *G = guess(w, a, c);
        if (same_word(w, a, "null") || (same_word(w, a, "new") && sign(w, a + 1, '[')) || (G && eq(close_up(G), T))) continue;
        if (!G) { well = false; break; }
      }
      cut_words(w, a, a, fmt("new %s{", T));
      cut_words(w, c, c, "}");
    }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static char *ascii_bytes(Words *w) { /* Encoding.ASCII.GetBytes(s): what is no ASCII is a ? */
  bool of = false, text = false;
  if (anywhere(w, 0, w->n, "Ascii")) return 0;
  nhabits = 0;
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Encoding") || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"ASCII", 0}) || !sign(w, i + 3, '.') || !sign(w, i + 5, '(')) continue;
    int c = closing(w, i + 5, w->n), a = i;
    if (next_comma(w, i + 6, c) < c) continue;
    if (sign(w, a - 1, '.') && same_word(w, a - 2, "Text") && same_word(w, a - 4, "System")) a -= 4;
    if (same_word(w, i + 4, "GetBytes")) { cut_words(w, a, i + 5, "Ascii.Of"); of = true; }
    else if (same_word(w, i + 4, "GetByteCount")) { cut_words(w, a, i + 5, "Ascii.Of"); cut_words(w, c + 1, c + 1, ".Length"); of = true; }
    else if (same_word(w, i + 4, "GetString")) { cut_words(w, a, i + 5, "Ascii.Text"); text = true; }
  }
  if (!nhabits) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, fmt("static class Ascii{%s%s}\n", of ? "public static byte[] Of(string s){var b=new List<byte>();foreach(char c in s){int n=c;if(n<128)b.Add((byte)n);else{b.Add(63);if(n>65535)b.Add(63);}}return b.ToArray();}" : "", text ? "public static string Text(byte[] b){var s=new StringBuilder();foreach(byte n in b){if(n<128)s.Append((char)n);else s.Append('?');}return s.ToString();}" : ""));
  return with_habits(w->s);
}
static char *coded_in(Words *w, int from, int to) { /* Convert.ToHexString(b): b.hex().ToUpperInvariant()   Convert.FromBase64String(s): Coded.FromBase64(s), which throws   BitConverter.ToString(b): 31-32 */
  nhabits = 0;
  for (int i = from; i + 4 < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && !nhabits && strstr(word_at(w, i), "onvert")) { char *now = in_holes(w, i, coded_in); if (now) return now; nhabits = 0; continue; }
    bool bits = same_word(w, i, "BitConverter") && same_word(w, i + 2, "ToString");
    if (!(same_word(w, i, "Convert") || bits) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(') || of_it(w, i)) continue;
    int c = closing(w, i + 3, w->n);
    if (next_comma(w, i + 4, c) < c || c == i + 4) continue;
    bool bare = plain_path(w, i + 4, c);
    const char *l = bare ? "" : "(", *r = bare ? "" : ")";
    if (bits) { char *x = free_name(w, "byte_"); cut_words(w, i, i + 4, "string.Join(\"-\",("); cut_words(w, c, c + 1, fmt(").Select(%s=>%s.ToString(\"X2\")))", x, x)); }
    else if (in_words(w, i + 2, (const char *const[]){"ToHexString", "ToHexStringLower", "ToBase64String", 0})) {
      cut_words(w, i, i + 4, l);
      cut_words(w, c, c + 1, fmt("%s%s", r, same_word(w, i + 2, "ToBase64String") ? ".base64()" : same_word(w, i + 2, "ToHexString") ? ".hex().ToUpperInvariant()" : ".hex()"));
    } else if (same_word(w, i + 2, "FromHexString")) cut_words(w, i, i + 3, "Coded.FromHex");
    else if (same_word(w, i + 2, "FromBase64String")) cut_words(w, i, i + 3, "Coded.FromBase64");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *coded_bytes(Words *w) {
  char *now = coded_in(w, 1, w->n);
  if (now) return now;
  nhabits = 0;
  bool hex = strstr(w->s, "Coded.FromHex(") != 0, base = strstr(w->s, "Coded.FromBase64(") != 0;
  if ((hex || base) && !strstr(w->s, "class Coded{")) {
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    cut_words(w, top, top, fmt("static class Coded{%s%s}\n",
      hex ? "public static byte[] FromHex(string s){if(s.Length%2!=0)throw new FormatException(\"The input is not a valid hex string as its length is not a multiple of 2.\");byte[] b=s.from_hex();if(b==null)throw new FormatException(\"The input is not a valid hex string as it contains a non-hex character.\");return b;}" : "",
      base ? "public static byte[] FromBase64(string s){byte[] b=s.from_base64();if(b==null||s.Contains(\"-\")||s.Contains(\"_\")||s.Length%4!=0)throw new FormatException(\"The input is not a valid Base-64 string as it contains a non-base 64 character, more than two padding characters, or an illegal character among the padding characters. \");return b;}" : ""));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *orders_apart(Words *w) { /* Print(xs.OrderBy(A).First()+ys.OrderBy(B).Last()): var sorted_=ys.OrderBy(B).ToList();Print(xs.OrderBy(A).First()+sorted_.Last()) */
  static const char *const by[] = {"OrderBy", "OrderByDescending", 0}, *const then[] = {"ThenBy", "ThenByDescending", 0};
  static Thrower f[400];
  int n = -1;
  for (int i = 4; i + 3 < w->n; i++) {
    if (!in_words(w, i, by) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), s = a < 0 ? -1 : its_statement(w, a);
    if (s < 0 || s >= a || (!anywhere(w, s, a, "OrderBy") && !anywhere(w, s, a, "OrderByDescending"))) continue;
    if (in_words(w, s, (const char *const[]){"while", "for", "else", "case", "using", "do", "lock", 0}) || same_word(w, s - 1, "else")) continue;
    if (same_word(w, s, "foreach") && closing(w, s + 1, w->n) < i) continue;
    bool well = true;
    for (int k = s; k < a && well; k++) {
      if (pair(w, k, "&&") || pair(w, k, "||") || (sign(w, k, '?') && !sign(w, k + 1, '.'))) well = false;
      if (!pair(w, k, "=>")) continue;
      int o = opens_at(w, k - 1);
      if (o < 0 || next_comma(w, k + 2, closing(w, o, w->n)) > a) well = false; /* it is in a lambda */
    }
    if (!well) continue;
    if (n < 0) n = functions_of(w, f, 400);
    if (!quiet_part(w, f, n, same_word(w, s, "Console") && sign(w, s + 3, '(') ? s + 4 : s, a, 0)) continue;
    int e = closing(w, i + 1, w->n) + 1;
    while (sign(w, e, '.') && in_words(w, e + 1, then) && sign(w, e + 2, '(')) e = closing(w, e + 2, w->n) + 1;
    if (e >= w->n || !quiet_part(w, f, n, a, e, 0)) continue;
    char *x = free_name(w, "sorted_");
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s.ToList();", bare ? "{" : "", x, part(w, a, e)));
    cut_words(w, a, e, x);
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static bool an_error(Words *w, int a, int b) { /* e, new FormatException("bad"), null: what stands where the inner exception is given */
  if (same_word(w, a, "null") && b == a + 1) return true;
  char *T = same_word(w, a, "new") && sign(w, a + 1, 'a') ? word_at(w, a + 1) : guess(w, a, b);
  if (!T) return false;
  T = no_ask(T);
  for (int deep = 0; deep < 8; deep++) {
    size_t l = strlen(T);
    if (l >= 9 && !strcmp(T + l - 9, "Exception")) return true;
    int at = class_named(w, T);
    if (at < 0) return false;
    int k = at + 1;
    if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
    if (!sign(w, k, ':')) return false;
    T = word_at(w, k + 1);
  }
  return false;
}
static char *no_inner_error(Words *w) { /* class Oops:Exception{public Oops(string m,Exception inner):base(m,inner){}}  throw new Oops("bad",e): what it came from is never asked for, or only its Message, and then that is what is kept */
  static const char *const asks[] = {"?.Message", "!.Message", ".Message", "==null", "!=null", " is null", " is not null", 0};
  bool kept = strstr(w->s, "InnerSaid") != 0;
  for (const char *p = w->s; (p = strstr(p, "InnerException")); ) {
    kept = true;
    p += 14;
    char *next = close_up(slice((char *)p, 0, strlen(p) > 24 ? 24 : (int)strlen(p)));
    bool fine = false;
    if (isspace((unsigned char)*p) && isalpha((unsigned char)next[0])) next = fmt(" %s", next);
    for (int k = 0; asks[k]; k++) fine |= has_front(next, asks[k]);
    if (!fine) return 0;
  }
  for (int i = 3; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Exception") || !(sign(w, i - 1, '(') || sign(w, i - 1, ','))) continue;
    int x = i + 1 + sign(w, i + 1, '?'), o = opens_at(w, i - 1);
    if (o < 1 || !sign(w, x, 'a') || !sign(w, o - 1, 'a') || !strchr(",)=", w->w[x + 1].k)) continue;
    int c = closing(w, o, w->n), e = comma_between(w, x, c), at = 0;
    char *N = word_at(w, o - 1), *in = word_at(w, x);
    bool primary = same_word(w, o - 2, "class");
    if (!primary && !(class_around(w, i) && eq(class_around(w, i), N) && !same_word(w, o - 2, "new"))) continue;
    if (!sign(w, c + 1, ':') || !sign(w, c + 2, 'a') || !sign(w, c + 3, '(')) continue;
    if (!primary && !same_word(w, c + 2, "base")) continue;
    int home = class_named(w, N), z = closing(w, c + 3, w->n), g = -1, ge = 0, most = 0, least = 0, others = 0;
    if (home < 0 || z >= w->n) continue;
    char *B = primary ? word_at(w, c + 2) : sign(w, home + 1, ':') ? word_at(w, home + 2) : 0;
    if (!B) continue;
    bool own = class_named(w, B) >= 0;
    for (int k = o + 1; k < i; k = comma_between(w, k, c) + 1) at++;
    for (int k = o + 1; k < c; k = comma_between(w, k, c) + 1) { most++; if (find_sign(w, k, comma_between(w, k, c), '=') >= comma_between(w, k, c)) least++; }
    for (int k = c + 4; k < z; k = next_comma(w, k, z) + 1) if (same_word(w, k, in) && next_comma(w, k, z) == k + 1) g = k, ge = k + 1;
    int body = z + 1, shut = sign(w, body, '{') ? closing(w, body, w->n) : body;
    if (g < 0 && (kept || !own || primary)) continue;
    if ((!sign(w, body, '{') && !(primary && sign(w, body, ';'))) || (!primary && word_in(w, body, shut, in))) continue;
    if (primary && sign(w, body, '{') && word_in(w, body, shut, in)) continue;
    /* another maker with the same number of values, or the same one without it */
    int cls = find_sign(w, home, w->n, '{'), cls_end = cls < w->n ? closing(w, cls, w->n) : cls;
    char *left = fmt("%s%s", part(w, o + 1, i), e < c ? part(w, e + 1, c) : "");
    bool twin = false, well = true;
    for (int k = cls; k < cls_end; k++) if (same_word(w, k, N) && sign(w, k + 1, '(') && k != o - 1 && !same_word(w, k - 1, "new") && !of_it(w, k)) {
      int kc = closing(w, k + 1, w->n), m = 0;
      for (int q = k + 2; q < kc; q = comma_between(w, q, kc) + 1) m++;
      if (m == most) others++;
      if (m == most - 1) { char *l = close_up(left), *mine; size_t len = strlen(l); if (len && l[len - 1] == ',') l = slice(l, 0, (int)len - 1); mine = close_up(part(w, k + 2, kc)); if (eq(mine, l)) twin = true; else if (!kept) well = false; }
    }
    if (others || !well || (primary && twin)) continue;
    nhabits = 0;
    if (!kept) {
      if (twin && shut == body + 1) { int h = header_start(w, o - 1); cut_words(w, h, shut + 1, ""); }
      else if (twin) continue;
      else {
        if (e < c) cut_words(w, i, e + 1, ""); else cut_words(w, at ? i - 1 : i, c, "");
        if (g > 0) cut_words(w, g > c + 4 ? g - 1 : g, ge + (g == c + 4 && ge < z), "");
      }
    } else {
      cut_words(w, i, x, "string? ");
      if (!own) {
        cut_words(w, g > c + 4 ? g - 1 : g, ge + (g == c + 4 && ge < z), "");
        if (primary) { if (sign(w, body, ';')) cut_words(w, body, body + 1, fmt("{public string? InnerSaid=%s;}", in)); else cut_words(w, body + 1, body + 1, fmt("public string? InnerSaid=%s;", in)); }
        else {
          if (!word_in(w, cls, cls_end, "InnerSaid")) cut_words(w, cls + 1, cls + 1, "public string? InnerSaid;");
          cut_words(w, body + 1, body + 1, fmt("InnerSaid=%s;", in));
        }
      }
    }
    for (int k = 2; k + 2 < w->n && well; k++) { /* who makes one */
      int p = same_word(w, k, "new") && same_word(w, k + 1, N) && sign(w, k + 2, '(') ? k + 2 : -1;
      if (p < 0 && same_word(w, k, "base") && sign(w, k + 1, '(') && sign(w, k - 1, ':')) { char *D = class_around(w, k); int d = D ? class_named(w, D) : -1; if (d >= 0 && sign(w, d + 1, ':') && same_word(w, d + 2, N)) p = k + 1; }
      if (p < 0) continue;
      int pc = closing(w, p, w->n), q = p + 1;
      for (int m = 0; m < at && q < pc; m++) q = next_comma(w, q, pc) + 1;
      if (q >= pc) continue;
      int qe = next_comma(w, q, pc);
      if (same_word(w, q, in) && sign(w, q + 1, ':')) { well = false; break; }
      if (!an_error(w, q, qe)) { char *G = guess(w, q, qe); if (kept && G && eq(no_ask(G), "string")) continue; well = false; break; }
      if (!kept) { if (qe < pc) cut_words(w, q, qe + 1, ""); else cut_words(w, q > p + 1 ? q - 1 : q, qe, ""); }
      else if (!same_word(w, q, "null") && !(same_word(w, p - 1, "base") && qe == q + 1)) cut_words(w, qe, qe, ".Message"); /* base(m,inner): there it is a text soon */
    }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static char *inner_said_in(Words *w, int from, int to) { /* e.InnerException?.Message of a class that keeps it: e.InnerSaid */
  nhabits = 0;
  for (int i = from; i < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && !nhabits && strstr(word_at(w, i), "InnerException")) { char *now = in_holes(w, i, inner_said_in); if (now) return now; nhabits = 0; continue; }
    if (!same_word(w, i, "InnerException") || !of_it(w, i)) continue;
    int s = value_start(w, i - 1), z = i - 1 - sign(w, i - 2, '?');
    char *T = s < 0 ? 0 : guess(w, s, z);
    bool keeps = false;
    for (int deep = 0, at = T ? class_named(w, no_ask(T)) : -1; deep < 8 && at >= 0 && !keeps; deep++) {
      int k = at + 1;
      if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
      int o = find_sign(w, k, w->n, '{');
      keeps = o < w->n && word_in(w, o, closing(w, o, w->n), "InnerSaid");
      at = sign(w, k, ':') ? class_named(w, word_at(w, k + 1)) : -1;
    }
    if (!keeps) continue;
    int e = i + 1;
    if (strchr("?!", w->w[e].k) && sign(w, e + 1, '.')) e++;
    if (sign(w, e, '.') && same_word(w, e + 1, "Message")) e += 2; else e = i + 1;
    cut_words(w, i, e, "InnerSaid");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *inner_said(Words *w) { return inner_said_in(w, 1, w->n); }
static char *a_type_[40];
static int na_type_;
static bool a_type_name(Words *w, int i) { if (sign(w, i, 'a') && !of_it(w, i)) for (int k = 0; k < na_type_; k++) if (same_word(w, i, a_type_[k])) return true; return false; }
static char *types_named_in(Words *w, int from, int to) {
  for (int i = from; i < w->n && i < to; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = in_holes(w, i, types_named_in); if (now) return now; } /* these first: Type is still there */
  nhabits = 0;
  for (int i = from; i < w->n && i < to; i++) {
    if (same_word(w, i, "typeof") && sign(w, i + 1, '(')) { int c = closing(w, i + 1, w->n); if (!sign(w, c + 1, '.')) cut_words(w, c + 1, c + 1, ".Name"); i = c; continue; }
    if (same_word(w, i, "GetType") && sign(w, i + 1, '(') && sign(w, i + 2, ')') && !sign(w, i + 3, '.')) { cut_words(w, i + 3, i + 3, ".Name"); continue; }
    if (sign(w, i, 'a') && sign(w, i + 1, '.') && same_word(w, i + 2, "Name") && !sign(w, i + 3, '(')) {
      int s = value_start(w, i + 1);
      char *T = a_type_name(w, i) ? "Type" : s >= 0 && s <= i ? guess(w, s, i + 1) : 0;
      if (T && eq(no_ask(T), "Type")) { cut_words(w, s, i + 3, fmt("(%s)", part(w, s, i + 1))); i += 2; } /* ( ): {t} alone would be its whole name */
      continue;
    }
    if (same_word(w, i, "Type") && !of_it(w, i)) cut_words(w, i, i + 1, "string");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *types_by_name(Words *w) { /* Dictionary<Type,int> seen; seen[m.GetType()]: Dictionary<string,int> seen; seen[m.GetType().Name] */
  na_type_ = 0;
  bool any = false;
  for (int i = 1; i + 2 < w->n; i++) {
    if (sign(w, i, 'a') && in_words(w, i - 1, (const char *const[]){"class", "record", "struct", "enum", "interface", 0})) for (int k = i + 2; k < w->n; k++) if (same_word(w, k, word_at(w, i)) && in_words(w, k - 1, (const char *const[]){"class", "record", "struct", "enum", "interface", 0})) return 0; /* A.Node and B.Node */
    if ((same_word(w, i, "typeof") && sign(w, i + 1, '(')) || (same_word(w, i, "GetType") && sign(w, i + 2, ')'))) {
      int c = closing(w, i + 1, w->n);
      if (sign(w, c + 1, '.') && !same_word(w, c + 2, "Name")) return 0;
      if (same_word(w, i, "typeof") && c != i + 3) return 0;
      if (same_word(w, i, "typeof") && !sign(w, c + 1, '.') && class_named(w, word_at(w, i + 2)) < 0) { char *of = word_at(w, i + 2); if (*of != 'T' || (of[1] && !isupper((unsigned char)of[1]))) return 0; } /* typeof(int) is System.Int32 where it is shown */
    }
    if (!same_word(w, i, "Type")) continue;
    if (of_it(w, i) || in_words(w, i - 1, (const char *const[]){"class", "enum", "record", "struct", "interface", 0}) || (strchr("a>]?", w->w[i - 1].k) && !in_words(w, i - 1, (const char *const[]){"public", "private", "static", "readonly", "internal", "protected", "required", "in", "return", 0}))) return 0; /* Kind Type{get;} */
    int k = i + 1 + sign(w, i + 1, '?');
    if (sign(w, k, 'a')) { if (na_type_ == 40) return 0; a_type_[na_type_++] = word_at(w, k); any = true; continue; }
    if (!(sign(w, k, ',') || sign(w, k, '>') || sign(w, k, '['))) return 0;
    any = true;
  }
  if (!any) return 0;
  for (int i = 1; i + 5 < w->n; i++) if (same_word(w, i, "var") && sign(w, i + 1, 'a') && sign(w, i + 2, '=')) { /* var t=m.GetType(); */
    int z = find_sign(w, i, w->n, ';');
    if (z >= w->n || na_type_ == 40) continue;
    if ((same_word(w, i + 3, "typeof") && z == i + 7) || (same_word(w, z - 3, "GetType") && path_end(w, i + 3) == z - 3)) a_type_[na_type_++] = word_at(w, i + 1);
  }
  for (int i = 0; i + 1 < w->n; i++) { /* what a Type is as a text is its whole name, with what it is in */
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') for (int k = 0; k < na_type_; k++) if (strstr(word_at(w, i), fmt("{%s}", a_type_[k])) || strstr(word_at(w, i), fmt("{%s:", a_type_[k])) || strstr(word_at(w, i), fmt("{%s,", a_type_[k]))) return 0;
    if (!a_type_name(w, i)) continue;
    if (sign(w, i + 1, '.') && !same_word(w, i + 2, "Name")) return 0;
    if (sign(w, i + 1, '.')) continue;
    if ((sign(w, i - 1, '+') || sign(w, i + 1, '+')) || (sign(w, i - 1, '(') && in_words(w, i - 2, (const char *const[]){"Write", "WriteLine", 0}))) return 0;
  }
  return types_named_in(w, 1, w->n);
}
static bool made_of(Words *w, int c, const char *T, bool *by_class, int deep) { /* the class at c has T behind its : , or one of those has. by_class: a class is between them, which has the function already */
  int k = c + 1;
  if (sign(w, k, '<')) k = type_end(w, c, w->n);
  if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
  if (deep > 8 || !sign(w, k, ':')) return false;
  for (k++; k < w->n && !strchr("{;", w->w[k].k) && !same_word(w, k, "where"); k++) {
    if (sign(w, k, '(')) { k = closing(w, k, w->n); continue; }
    if (sign(w, k, '<')) { k = angle_end(w, k - 1) - 1; continue; }
    if (!sign(w, k, 'a')) continue;
    if (same_word(w, k, T)) return true;
    int up = class_named(w, word_at(w, k));
    bool more = false;
    if (up < 0 || up == c || !made_of(w, up, T, &more, deep + 1)) continue;
    if (!same_word(w, up - 1, "interface")) *by_class = true;
    return true;
  }
  return false;
}
static char *no_face_names(Words *w) { /* void See(IMessage m){...m.GetType().Name...}: m.KindName(), which every class that is an IMessage gives */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "GetType") || !of_it(w, i) || !sign(w, i + 2, ')') || !sign(w, i + 3, '.') || !same_word(w, i + 4, "Name")) continue;
    int s = value_start(w, i - 1);
    if (s > 0 && same_word(w, s - 1, "new")) s--;
    char *T = s < 0 ? 0 : guess(w, s, i - 1);
    int face = T ? class_named(w, no_ask(T)) : -1;
    if (face < 1 || !same_word(w, face - 1, "interface") || !sign(w, face + 1, '{')) continue;
    T = no_ask(T);
    char *name = free_name(w, "KindName");
    int n = 0;
    bool well = true;
    nhabits = 0;
    cut_words(w, face + 2, face + 2, fmt("string %s();", name));
    for (int k = 1; k + 2 < w->n && well; k++) {
      if (!in_words(w, k - 1, (const char *const[]){"class", "record", "struct", 0}) || !sign(w, k, 'a') || same_word(w, k, "struct") || same_word(w, k, "class")) continue;
      bool has = false, child = false;
      if (!made_of(w, k, T, &has, 0)) continue;
      for (int m = 1; m + 2 < w->n && !child; m++) { bool x = false; child = m != k && in_words(w, m - 1, (const char *const[]){"class", "record", 0}) && made_of(w, m, word_at(w, k), &x, 0); }
      int o = k + 1;
      if (sign(w, o, '<')) { well = false; break; }
      while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1;
      char *gives = fmt("public %sstring %s(){return \"%s\";}", has ? "override " : child ? "virtual " : "", name, word_at(w, k));
      if (sign(w, o, '{')) cut_words(w, o + 1, o + 1, gives); else cut_words(w, o, o + 1, fmt("{%s}", gives));
      n++;
    }
    if (!well || !n) continue;
    for (int k = i; k + 4 < w->n; k++) {
      if (!same_word(w, k, "GetType") || !of_it(w, k) || !sign(w, k + 2, ')') || !sign(w, k + 3, '.') || !same_word(w, k + 4, "Name")) continue;
      int a = value_start(w, k - 1), at;
      if (a > 0 && same_word(w, a - 1, "new")) a--;
      char *G = a < 0 ? 0 : guess(w, a, k - 1);
      bool x = false;
      if (!G || (at = class_named(w, no_ask(G))) < 0 || !(eq(no_ask(G), T) || made_of(w, at, T, &x, 0))) continue;
      cut_words(w, k, k + 5, fmt("%s()", name));
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *casts_down(Words *w) { /* void Run(IMessage m,Action<Placed> f){f((Placed)m);}: {if(m is Placed one_)f(one_);else what C# says and stops */
  if (anywhere(w, 0, w->n, "InvalidCastException")) return 0;
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "catch") && (!sign(w, i + 1, '(') || same_word(w, i + 2, "Exception"))) return 0; /* it could be caught */
  for (int i = 3; i + 4 < w->n; i++) {
    if (!sign(w, i, '(') || !sign(w, i + 1, 'a') || !sign(w, i + 2, ')') || !sign(w, i + 3, 'a') || !strchr("(,", w->w[i - 1].k) || !strchr("),", w->w[i + 4].k)) continue;
    int to = class_named(w, word_at(w, i + 1)), s = its_statement(w, i), many = 0;
    if (to < 1 || s < 0 || !sign(w, s, 'a') || in_words(w, s, (const char *const[]){"return", "var", "if", "for", "foreach", "while", "do", "else", "switch", "case", "using", "lock", "throw", "await", 0}) || (sign(w, s + 1, 'a') && !sign(w, s + 1, '.')) || same_word(w, s - 1, "else")) continue;
    char *T = guess(w, i + 3, i + 4), *Q = word_at(w, i + 1), *m = word_at(w, i + 3);
    bool x = false, well = true;
    if (!T || eq(no_ask(T), Q) || class_named(w, T = no_ask(T)) < 0 || !made_of(w, to, T, &x, 0)) continue;
    for (int k = 1; k + 1 < w->n; k++) if (in_words(w, k - 1, (const char *const[]){"class", "record", "struct", 0}) && sign(w, k, 'a') && !in_words(w, k, (const char *const[]){"class", "struct", 0})) many += made_of(w, k, T, &x, 0);
    for (int k = s; k < i; k++) well &= !pair(w, k, "=>") && !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !sign(w, k, '=');
    if (!well || many < 2) continue;
    int e = statement_end(w, s, w->n);
    if (e >= w->n || !sign(w, e - 1, ';')) continue;
    char *one = free_name(w, "one_");
    bool bare = bare_place(w, s);
    nhabits = 0;
    cut_words(w, s, s, fmt("%sif(%s is %s %s){", bare ? "{" : "", m, Q, one));
    cut_words(w, i, i + 4, one);
    cut_words(w, e, e, fmt("}else{Console.Error.WriteLine(\"Unhandled exception. System.InvalidCastException: Unable to cast object of type '\"+%s.GetType().Name+\"' to type '%s'.\");Environment.Exit(134);}%s", m, Q, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static bool a_sorted_class(const char *T, bool *map) { /* SortedMap3, SortedBag1: what sorted_tables wrote */
  if (!T || !(has_front(T, "SortedMap") || has_front(T, "SortedBag")) || !isdigit((unsigned char)T[9])) return false;
  *map = T[6] == 'M';
  return true;
}
static char *sorted_table_uses(Words *w, int from, int to) { /* other.First() of a SortedMap1: other.FirstOne()   foreach(var x in other): in other.There() */
  static const char *const maps[][2] = {{"Add", "PutNew"}, {"TryAdd", "PutFirst"}, {"ContainsKey", "HasKey"}, {"Remove", "TakeOut"}, {"Clear", "MakeEmpty"}, {"GetValueOrDefault", "AtOr"}, {0, 0}};
  static const char *const bags[][2] = {{"Add", "PutIn"}, {"Contains", "Holds"}, {"Remove", "TakeOut"}, {"Clear", "MakeEmpty"}, {0, 0}};
  static const char *const lists[] = {"Select", "Where", "Any", "All", "Sum", "Min", "Max", "Average", "First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "SingleOrDefault", "Take", "Skip", "TakeWhile", "SkipWhile", "TakeLast", "SkipLast", "ToList", "ToArray", "ToDictionary", "ToHashSet", "ToLookup", "GroupBy", "OrderBy", "OrderByDescending", "Reverse", "Concat", "Append", "Prepend", "Aggregate", "SelectMany", "Zip", "ElementAt", "ElementAtOrDefault", "MinBy", "MaxBy", "Distinct", "DistinctBy", "Except", "Intersect", "Union", "Count", "Chunk", "SequenceEqual", "Index", 0};
  for (int i = from; i < w->n && i < to; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '{')) { char *now = in_holes(w, i, sorted_table_uses); if (now) return now; }
  nhabits = 0;
  for (int i = from; i < w->n && i < to; i++) {
    bool map = false;
    int a = -1, e = -1;
    if (sign(w, i, '[') && i > 1 && strchr("a])", w->w[i - 1].k)) { /* mine[price]=line=new Queue<Order>(); */
      int c = closing(w, i, w->n), s = value_start(w, i);
      if (!sign(w, c + 1, '=') || !sign(w, c + 2, 'a') || !sign(w, c + 3, '=') || sign(w, c + 4, '=') || sign(w, c + 4, '>') || s < 1 || its_statement(w, i) != s) continue;
      char *T = guess(w, s, i);
      int z = find_sign(w, c, w->n, ';');
      if (!T || !a_sorted_class(no_ask(T), &map) || z >= w->n || word_in(w, i, c, word_at(w, c + 2))) continue;
      bool bare = bare_place(w, s);
      cut_words(w, s, s, fmt("%s%s;", bare ? "{" : "", part(w, c + 2, z)));
      cut_words(w, c + 3, z + 1, bare ? ";}" : ";");
      i = z;
      continue;
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && !sign(w, i - 1, '.') && !sign(w, i + 1, '.')) {
      if (!isupper((unsigned char)*word_at(w, i + 1)) && !has_front(word_at(w, i + 1), "own__")) continue;
      int s = value_start(w, i), z = i - sign(w, i - 1, '?');
      char *T = s < 0 ? 0 : guess(w, s, z);
      if (!T || !a_sorted_class(T = no_ask(T), &map)) continue;
      const char *now = 0, *N = word_at(w, i + 1);
      bool call = sign(w, i + 2, '('), bare = call && sign(w, i + 3, ')');
      if (has_front(N, "own__")) { /* the program has a Remove of its own too: this one is that of the table */
        const char *is = 0;
        for (int q = 0; (map ? maps : bags)[q][0]; q++) if (eq(small_name((char *)(map ? maps : bags)[q][0]), N + 5)) is = (map ? maps : bags)[q][0];
        for (int q = 0; !is && lists[q]; q++) if (eq(small_name((char *)lists[q]), N + 5)) is = lists[q];
        if (!is) continue;
        N = is;
      }
      for (int q = 0; call && (map ? maps : bags)[q][0]; q++) if (eq(N, (map ? maps : bags)[q][0])) now = (map ? maps : bags)[q][1];
      if (map && call && eq(N, "TryGetValue")) now = fmt("TryAt%s", T + 9);
      if (now) { cut_words(w, i + 1, i + 2, (char *)now); continue; }
      if (eq(N, "Count") && (!call || bare)) now = "HowMany()";
      else if (bare && eq(N, "First")) now = "FirstOne()";
      else if (bare && eq(N, "Last")) now = "LastOne()";
      else if (!map && eq(N, "Min") && (!call || bare)) now = "Lowest()";
      else if (!map && eq(N, "Max") && (!call || bare)) now = "Highest()";
      else if (map && !call && eq(N, "Keys")) now = "TheKeys()";
      else if (map && !call && eq(N, "Values")) now = "TheValues()";
      if (now) cut_words(w, i + 1, i + 2 + 2 * bare, (char *)now);
      else if (N != word_at(w, i + 1) && has_front(word_at(w, i + 1), "own__")) cut_words(w, i, i + 2, fmt(".There().%s", N));
      else if (call && in_words(w, i + 1, lists)) cut_words(w, i, i, ".There()");
      continue;
    }
    if (same_word(w, i, "in") && i > 2) { int o = opens_at(w, i - 1); if (o > 0 && sign(w, o, '(') && same_word(w, o - 1, "foreach")) { a = i + 1; e = closing(w, o, w->n); } }
    else if (in_words(w, i, (const char *const[]){"Join", "Concat", "AddRange", "Union", "Except", "Intersect", "SequenceEqual", "Zip", 0}) && of_it(w, i) && sign(w, i + 1, '(')) { e = closing(w, i + 1, w->n); a = i + 2; for (int z; (z = next_comma(w, a, e)) < e;) a = z + 1; }
    else if (same_word(w, i, "new") && in_words(w, i + 1, (const char *const[]){"List", "HashSet", "Queue", "Stack", 0}) && sign(w, i + 2, '<')) { int o = whole_type(w, i + 1, w->n); if (sign(w, o, '(')) { a = o + 1; e = closing(w, o, w->n); } }
    if (a < 0 || e <= a) continue;
    char *T = guess(w, a, e);
    if (T && a_sorted_class(no_ask(T), &map)) cut_words(w, e, e, ".There()");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *sorted_tables(Words *w) { /* SortedDictionary<int,Queue<Order>> bids=new(Comparer<int>.Create((a,b)=>b.CompareTo(a))): a class of ours that keeps its keys in order */
  static const char *const never[] = {"UnionWith", "ExceptWith", "IntersectWith", "SymmetricExceptWith", "RemoveWhere", "GetViewBetween", "SetEquals", "Overlaps", "IsSubsetOf", "IsSupersetOf", "CopyTo", "KeyValuePair", "IDictionary", "ISet", "SortedList", 0};
  for (int i = 0; i < w->n; i++) if (in_words(w, i, never)) return 0;
  int at = -1, t = 0;
  for (int i = 1; i + 3 < w->n && at < 0; i++) {
    if (!in_words(w, i, (const char *const[]){"SortedDictionary", "SortedSet", 0}) || !sign(w, i + 1, '<') || of_it(w, i)) continue;
    t = whole_type(w, i, w->n);
    if (sign(w, t - 1, ']')) t = angle_end(w, i);
    if (t > i + 1 && !word_in(w, i + 1, t, "SortedDictionary") && !word_in(w, i + 1, t, "SortedSet")) at = i;
  }
  if (at < 0) return 0;
  if (!anywhere(w, 0, w->n, "Comparer")) for (int i = 1; i + 3 < w->n; i++) if (in_words(w, i, (const char *const[]){"SortedDictionary", "SortedSet", 0}) && sign(w, i + 1, '<')) { /* {get;} becomes a field first, and then kept_sorted knows it */
    int e = whole_type(w, i, w->n);
    if (sign(w, e, 'a') && sign(w, e + 1, '{')) return 0;
  }
  bool map = same_word(w, at, "SortedDictionary");
  char *T = fmt("%s", close_up(part(w, at, t))), *K = type_arg(T, 0), *V = map ? type_arg(T, 1) : "";
  if (!K || !V || *K == '(' || *V == '(' || (*K == 'T' && (!K[1] || isupper((unsigned char)K[1]))) || (map && *V == 'T' && (!V[1] || isupper((unsigned char)V[1])))) return 0;
  K = fmt("%s", K);
  V = fmt("%s", V);
  int q = 1, ways = 0;
  while (anywhere(w, 0, w->n, fmt("SortedMap%d", q)) || anywhere(w, 0, w->n, fmt("SortedBag%d", q))) q++;
  char *N = fmt("%s%d", map ? "SortedMap" : "SortedBag", q), *E = map ? fmt("SortedOne%d", q) : K;
  Buf orders = {0}, picks = {0};
  put(&orders, "");
  put(&picks, "");
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    int e = i, o = -1;
    if (same_word(w, i, "new") && sign(w, i + 1, '(')) { char *X = table_wanted(w, i); if (!X || !eq(close_up(no_ask(X)), T)) continue; o = i + 1; }
    else if (in_words(w, i, (const char *const[]){"SortedDictionary", "SortedSet", 0}) && sign(w, i + 1, '<') && !of_it(w, i)) {
      e = whole_type(w, i, w->n);
      if (sign(w, e - 1, ']')) e = angle_end(w, i);
      if (!eq(close_up(part(w, i, e)), T)) continue;
      if (!same_word(w, i - 1, "new") || sign(w, e, '[')) { cut_words(w, i, e, N); i = e - 1; continue; }
      o = e;
    } else continue;
    int start = same_word(w, i, "new") ? i : i - 1, c = sign(w, o, '(') ? closing(w, o, w->n) : o - 1, z = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : c;
    char *made = fmt("new %s()", N);
    if (c > o + 1) {
      int a = o + 1;
      if (next_comma(w, a, c) < c) return 0;
      char *body = 0;
      if (same_word(w, a, "Comparer") && sign(w, a + 1, '<')) { /* Comparer<int>.Create((a,b)=>b.CompareTo(a)) */
        int d = angle_end(w, a), p = d + 3, x, y, b, pc = closing(w, d + 2, c);
        if (!sign(w, d, '.') || !same_word(w, d + 1, "Create") || !sign(w, d + 2, '(') || pc != c - 1 || !one_value(w, d + 2, pc, &x, &y, &b) || !y) return 0;
        (void)p;
        body = sign(w, b, '{') ? fmt("%s %s,%s %s)%s", K, word_at(w, x), K, word_at(w, y), part(w, b, pc)) : fmt("%s %s,%s %s){return %s;}", K, word_at(w, x), K, word_at(w, y), part(w, b, pc));
      } else if (same_word(w, a, "StringComparer") && c == a + 3 && eq(K, "string")) {
        if (same_word(w, a + 2, "Ordinal")) body = "string a,string b){return string.CompareOrdinal(a,b);}";
        else if (same_word(w, a + 2, "OrdinalIgnoreCase")) body = "string a,string b){return string.CompareOrdinal(a.ToUpperInvariant(),b.ToUpperInvariant());}";
        else return 0;
      }
      if (body) {
        ways++;
        put(&orders, fmt("static int Way%d(%s", ways, body));
        put(&picks, fmt("if(Way==%d)return Way%d(a,b);", ways, ways));
        made = fmt("%s.By(%d)", N, ways);
      } else {
        char *G = guess(w, a, c);
        if (!G) return 0;
        G = no_ask(G);
        if (map ? !(has_front(G, "Dictionary<")) : !each_of(G)) return 0;
        made = fmt("%s.Of(%s)", N, map ? part(w, a, c) : has_front(G, "List<") ? part(w, a, c) : fmt("(%s).ToList()", part(w, a, c)));
      }
    }
    Buf b = {0};
    put(&b, made);
    for (int a = c + 2; a < z; a = next_comma(w, a, z) + 1) { /* {[1]="a"}  {{1,"a"}}  {1,2} */
      int y = next_comma(w, a, z), g = strchr("[{", w->w[a].k) ? closing(w, a, z) : 0, m = g ? next_comma(w, a + 1, g) : 0;
      if (y <= a) break;
      if (!map) put(&b, fmt(".With(%s)", part(w, a, y)));
      else if (sign(w, a, '[') && sign(w, g + 1, '=')) put(&b, fmt(".With(%s,%s)", part(w, a + 1, g), part(w, g + 2, y)));
      else if (sign(w, a, '{') && m < g) put(&b, fmt(".With(%s,%s)", part(w, a + 1, m), part(w, m + 1, g)));
      else return 0;
    }
    cut_words(w, start, z + 1, b.p);
    i = z;
  }
  char *zero = map ? default_of(w, V) : default_of(w, K), *none = zero ? zero : "null";
  bool whole = class_named(w, K) >= 0 && same_word(w, class_named(w, K) - 1, "enum");
  Buf b = {0};
  put(&b, map ? fmt("record %s(%s Key,%s Value);\n", E, K, V) : "");
  put(&b, fmt("class %s{public List<%s> All=new List<%s>();%spublic int Way=0;%s", N, K, K, map ? fmt("public List<%s> Held=new List<%s>();", V, V) : "", orders.p));
  put(&b, fmt("int Order(%s a,%s b){%sreturn %s;}", K, K, picks.p, whole ? "((int)a).CompareTo((int)b)" : "a.CompareTo(b)"));
  put(&b, fmt("public int Place(%s k){int lo=0;int hi=All.Count-1;while(lo<=hi){int mid=(lo+hi)/2;int c=Order(All[mid],k);if(c==0)return mid;if(c<0){lo=mid+1;}else{hi=mid-1;}}return -lo-1;}", K));
  put(&b, fmt("public static %s By(int way){var made=new %s();made.Way=way;return made;}public int HowMany(){return All.Count;}", N, N));
  put(&b, "void NotThere(){Console.Error.WriteLine(\"Unhandled exception. System.InvalidOperationException: Sequence contains no elements\");Environment.Exit(134);}");
  if (map) {
    put(&b, fmt("public static %s Of(Dictionary<%s,%s> from){var made=new %s();foreach(var kv in from){made.Store(kv.Key,kv.Value);}return made;}", N, K, V, N));
    put(&b, fmt("public %s this[%s k]{get{int at=Place(k);if(at<0){Console.Error.WriteLine($\"Unhandled exception. System.Collections.Generic.KeyNotFoundException: The given key '{k}' was not present in the dictionary.\");Environment.Exit(134);}return Held[at];}set{Store(k,value);}}", V, K));
    put(&b, fmt("public void Store(%s k,%s v){int at=Place(k);if(at>=0){Held[at]=v;return;}All.Insert(-at-1,k);Held.Insert(-at-1,v);}public %s With(%s k,%s v){Store(k,v);return this;}", K, V, N, K, V));
    put(&b, fmt("public void PutNew(%s k,%s v){if(Place(k)>=0){Console.Error.WriteLine($\"Unhandled exception. System.ArgumentException: An item with the same key has already been added. Key: {k}\");Environment.Exit(134);}Store(k,v);}", K, V));
    put(&b, fmt("public bool PutFirst(%s k,%s v){if(Place(k)>=0)return false;Store(k,v);return true;}public bool HasKey(%s k){return Place(k)>=0;}", K, V, K));
    put(&b, fmt("public bool TakeOut(%s k){int at=Place(k);if(at<0)return false;All.RemoveAt(at);Held.RemoveAt(at);return true;}public void MakeEmpty(){All.Clear();Held.Clear();}", K));
    put(&b, fmt("public bool TryAt%d(%s k,out %s v){int at=Place(k);if(at<0){v=%s;return false;}v=Held[at];return true;}public %s AtOr(%s k,%s other=%s){int at=Place(k);return at<0?other:Held[at];}", q, K, V, none, V, K, V, none));
    put(&b, fmt("public List<%s> TheKeys(){return All.ToList();}public List<%s> TheValues(){return Held.ToList();}", K, V));
    put(&b, fmt("public List<%s> There(){var made=new List<%s>();for(int i=0;i<All.Count;i++){made.Add(new %s(All[i],Held[i]));}return made;}", E, E, E));
    put(&b, fmt("public %s FirstOne(){if(All.Count==0)NotThere();return new %s(All[0],Held[0]);}public %s LastOne(){if(All.Count==0)NotThere();return new %s(All[All.Count-1],Held[All.Count-1]);}}\n", E, E, E, E));
  } else {
    put(&b, fmt("public static %s Of(List<%s> from){var made=new %s();foreach(var k in from){made.PutIn(k);}return made;}public %s With(%s k){PutIn(k);return this;}", N, K, N, N, K));
    put(&b, fmt("public bool PutIn(%s k){int at=Place(k);if(at>=0)return false;All.Insert(-at-1,k);return true;}public bool Holds(%s k){return Place(k)>=0;}", K, K));
    put(&b, fmt("public bool TakeOut(%s k){int at=Place(k);if(at<0)return false;All.RemoveAt(at);return true;}public void MakeEmpty(){All.Clear();}public List<%s> There(){return All.ToList();}", K, K));
    put(&b, fmt("public %s FirstOne(){if(All.Count==0)NotThere();return All[0];}public %s LastOne(){if(All.Count==0)NotThere();return All[All.Count-1];}", K, K));
    put(&b, fmt("public %s Lowest(){if(All.Count==0)return %s;return All[0];}public %s Highest(){if(All.Count==0)return %s;return All[All.Count-1];}}\n", K, none, K, none));
  }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, b.p);
  return with_habits(w->s);
}
static char *sorted_table_step(Words *w) { return sorted_table_uses(w, 1, w->n); }
static char *asked_first(Words *w) { /* Print(m.TryGetValue(k,out var n)?n.Name:"none"): bool got_=m.ContainsKey(k);m.TryGetValue(k,out var n);Print(got_?n.Name:"none") */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), s = a < 0 ? -1 : its_statement(w, a);
    if (!sign(w, c + 1, '?') || strchr(".[?", w->w[c + 2].k) || s < 0 || s >= a || !strchr("(,+", w->w[a - 1].k) || same_word(w, a - 2, "if") || same_word(w, a - 2, "while")) continue;
    if (!sign(w, c - 1, 'a') || !same_word(w, c - 2, "var") || !same_word(w, c - 3, "out")) continue;
    if (in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "case", "if", "using", "lock", 0}) || same_word(w, s - 1, "else") || !before_plain(w, s, a)) continue;
    bool well = true;
    for (int k = s; k < a; k++) well &= !pair(w, k, "=>") && !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?');
    if (!well) continue;
    if (word_in(w, 0, w->n, "Comparer") || word_in(w, 0, w->n, "StringComparer")) continue; /* that table is a class of its own */
    char *T = guess(w, a, i - 1), *K = part(w, i + 2, c - 4), *key = "";
    if (!T || !a_map(no_ask(T))) continue;
    char *x = free_name(w, "got_");
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    if (!plain_path(w, i + 2, c - 4) && c - 4 != i + 3) { char *k_ = free_name(w, "key_"); key = fmt("var %s=%s;", k_, K); K = k_; }
    nhabits = 0;
    cut_words(w, s, s, fmt("%s%sbool %s=%s.ContainsKey(%s);%s.TryGetValue(%s,out var %s);", bare ? "{" : "", key, x, part(w, a, i - 1), K, part(w, a, i - 1), K, word_at(w, c - 1)));
    cut_words(w, a, c + 1, x);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *is_with_parts(Words *w) { /* if(e is Bin('+',Num(0),var r))return r;: if(e is Bin bin_&&bin_.Op=='+'&&bin_.L is Num num_&&num_.V==0){var r=bin_.R;return r;} */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "is") || !sign(w, i + 1, 'a') || !(sign(w, i + 2, '(') || sign(w, i + 2, '{')) || class_named(w, word_at(w, i + 1)) < 1) continue;
    int z = closing(w, i + 2, w->n), o = opens_at(w, i - 1), s = o - 1;
    if (o < 1 || !sign(w, o, '(') || !same_word(w, s, "if") || same_word(w, s - 1, "else")) continue;
    int c = closing(w, o, w->n), after = z + 1, n = 0, e = statement_end(w, s, w->n), body = c + 1;
    bool well = true;
    for (int k = o + 1; k < c; k++) well &= !pair(w, k, "||") && !(sign(w, k, '?') && !sign(w, k + 1, '.'));
    if (!well || e >= w->n || (!sign(w, after, 'a') && after != c && !pair(w, after, "&&"))) continue;
    char *own = sign(w, after, 'a') ? word_at(w, after++) : free_name(w, fmt("%s_%d", small_name(word_at(w, i + 1)), i));
    if (after != c && !pair(w, after, "&&")) continue;
    Buf when = {0};
    Named2 names[32];
    if (!pattern_parts(w, i + 2, z, record_at(w, word_at(w, i + 1)), own, &when, names, &n)) continue;
    int stop = sign(w, body, '{') ? closing(w, body, w->n) : statement_end(w, body, w->n);
    if (stop > w->n || in_words(w, body, (const char *const[]){"if", "for", "foreach", "while", 0})) continue;
    Buf vars = {0};
    put(&vars, "");
    char *rest = part(w, after, c);
    for (int k = 0; k < n; k++) { rest = named_anew(rest, names[k].name, names[k].is); put(&vars, fmt("var %s=%s;", names[k].name, names[k].is)); }
    nhabits = 0;
    cut_words(w, i + 2, c, fmt(" %s%s%s%s", own, when.n ? "&&" : "", when.n ? when.p : "", rest));
    if (n) {
      if (sign(w, body, '{')) cut_words(w, body + 1, body + 1, vars.p);
      else { cut_words(w, body, body, fmt("{%s", vars.p)); cut_words(w, stop, stop, "}"); }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *month_names_in(Words *w, int from, int to) { /* CultureInfo.InvariantCulture.DateTimeFormat.GetMonthName(n): NamesOfMonths.Full(n) */
  nhabits = 0;
  for (int i = from; i + 3 < w->n && i < to; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && !nhabits && strstr(word_at(w, i), "DateTimeFormat")) { char *now = in_holes(w, i, month_names_in); if (now) return now; nhabits = 0; continue; }
    if (!in_words(w, i, (const char *const[]){"DateTimeFormat", "DateTimeFormatInfo", 0}) || !sign(w, i + 1, '.')) continue;
    int m = i + 2, a = i;
    if (same_word(w, i, "DateTimeFormatInfo")) { if (!in_words(w, m, (const char *const[]){"InvariantInfo", "CurrentInfo", 0}) || !sign(w, m + 1, '.')) continue; m += 2; }
    else { if (!of_it(w, i)) continue; a = value_start(w, i - 1); char *T = a < 0 ? 0 : guess(w, a, i - 1); if (a < 0 || !(same_word(w, a, "CultureInfo") || (T && eq(no_ask(T), "CultureInfo")) || i - a == 2)) continue; }
    if (!sign(w, m + 1, '(')) continue;
    int c = closing(w, m + 1, w->n);
    char *X = part(w, m + 2, c);
    if (in_words(w, m, (const char *const[]){"GetMonthName", "GetAbbreviatedMonthName", 0})) cut_words(w, a, c + 1, fmt("NamesOfMonths.%s(%s)", same_word(w, m, "GetMonthName") ? "Full" : "Short", X));
    else if (c == m + 5 && same_word(w, m + 2, "DayOfWeek")) cut_words(w, a, c + 1, fmt("\"%s\"", same_word(w, m, "GetDayName") ? word_at(w, m + 4) : slice(word_at(w, m + 4), 0, 3)));
    else if (same_word(w, m, "GetDayName")) cut_words(w, a, c + 1, fmt("(%s).ToString()", X));
    else if (same_word(w, m, "GetAbbreviatedDayName")) cut_words(w, a, c + 1, fmt("(%s).ToString().Substring(0,3)", X));
    else continue;
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *month_names(Words *w) {
  char *now = month_names_in(w, 1, w->n);
  if (now) return now;
  if (!strstr(w->s, "NamesOfMonths.") || strstr(w->s, "class NamesOfMonths")) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  nhabits = 0;
  cut_words(w, top, top, "static class NamesOfMonths{public static string Full(int n){string[] all=new string[]{\"January\",\"February\",\"March\",\"April\",\"May\",\"June\",\"July\",\"August\",\"September\",\"October\",\"November\",\"December\",\"\"};return all[n-1];}public static string Short(int n){string name=Full(n);return name.Length<3?name:name.Substring(0,3);}}\n");
  return with_habits(w->s);
}
static char *handed_ways(Words *w) { /* lines.Select(Row.Parse): lines.Select(one_=>Row.Parse(one_)) */
  static const char *const takes[] = {"Select", "Where", "Any", "All", "Count", "OrderBy", "OrderByDescending", "ThenBy", "Sum", "Max", "Min", "ToList", "ForEach", "SelectMany", "GroupBy", "First", "FirstOrDefault", "ConvertAll", 0};
  static Thrower f[400];
  int n = -1;
  for (int i = 3; i + 5 < w->n; i++) {
    if (!in_words(w, i, takes) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !sign(w, i + 3, '.') || !sign(w, i + 4, 'a') || !sign(w, i + 5, ')')) continue;
    char *C = word_at(w, i + 2);
    if (class_named(w, C) < 0) { C = guess(w, i + 2, i + 3); if (!C || class_named(w, C = no_ask(C)) < 0) continue; } /* urls.Select(fetcher.Get) */
    if (n < 0) n = functions_of(w, f, 400);
    int g = 0;
    while (g < n && !(same_word(w, f[g].name, word_at(w, i + 4)) && f[g].c > f[g].o + 1 && comma_between(w, f[g].o + 1, f[g].c) >= f[g].c && class_around(w, f[g].name) && eq(class_around(w, f[g].name), C))) g++;
    if (g == n) continue;
    char *x = free_name(w, "one_");
    nhabits = 0;
    cut_words(w, i + 2, i + 5, fmt("%s=>%s.%s(%s)", x, word_at(w, i + 2), word_at(w, i + 4), x));
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_in_turn(Words *w) { /* return p.Length==2&&DateTime.TryParse(p[0],out var d)&&d.Year>9?A(d):null;: {if(p.Length==2){if(DateTime.TryParse(p[0],out var d)){if(d.Year>9)return A(d);}}return null;} */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "return") || !strchr("{};)", w->w[i - 1].k)) continue;
    int z = find_sign(w, i, w->n, ';'), q = -1, colon = -1, outs = 0, deep = 0;
    if (z >= w->n) continue;
    for (int k = i + 1; k < z && q < 0; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, z); continue; } if (sign(w, k, '?') && !strchr(".[?", w->w[k + 1].k)) q = k; else if (sign(w, k, '?')) k++; }
    if (q < 0) continue;
    for (int k = q + 1; k < z && colon < 0; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, z); continue; } if (sign(w, k, '?') && !strchr(".[?", w->w[k + 1].k)) deep++; else if (sign(w, k, '?')) k++; else if (sign(w, k, ':') && !deep--) colon = k; }
    if (colon < 0) continue;
    bool well = true;
    int first = 0;
    for (int k = i + 1; k < q && well; k++) {
      if (same_word(w, k, "out")) outs++;
      if (strchr("([{", w->w[k].k)) { for (int m = k; m < closing(w, k, q); m++) outs += same_word(w, m, "out"); k = closing(w, k, q); continue; }
      if (pair(w, k, "||") || pair(w, k, "=>")) well = false;
      if (pair(w, k, "&&")) first++;
    }
    if (!well || !first || !outs) continue;
    Buf b = {0};
    int n = 0;
    put(&b, "{");
    for (int a = i + 1, k = a; k <= q; k++) {
      if (k < q && strchr("([{", w->w[k].k)) { k = closing(w, k, q); continue; }
      if (k < q && !pair(w, k, "&&")) continue;
      put(&b, fmt("if(%s)%s", part(w, a, k), k < q ? "{" : ""));
      if (k < q) n++;
      a = k + 2;
      k++;
    }
    put(&b, fmt("return %s;", part(w, q + 1, colon)));
    while (n--) put(&b, "}");
    put(&b, fmt("return %s;}", part(w, colon + 1, z)));
    nhabits = 0;
    cut_words(w, i, z + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
/* an iterator that prints, throws or changes something is no list: what it does stands between what the foreach does */
static bool throws_too_; /* all of it is made at once: what it throws comes out either way */
static bool among(int *all, int n, int x) { for (int k = 0; k < n; k++) if (all[k] == x) return true; return false; }
static bool the_library_s(Words *w, int k) { return of_it(w, k) && in_words(w, k - 2, (const char *const[]){"int", "long", "double", "float", "decimal", "bool", "char", "byte", "short", "uint", "ulong", "DateTime", "DateOnly", "TimeSpan", "Enum", "Guid", "string", "Math", "Regex", "Version", 0}) && !of_it(w, k - 2); } /* int.Parse(s), where the program has a Parse too */
static bool loud_in(Words *w, Thrower *f, int n, int a, int b, int deep) {
  static int asked[10]; /* the functions that are gone through now: one that calls itself is asked once */
  if (deep > 8) return true;
  asked[deep] = a;
  bool catches = anywhere(w, 0, w->n, "catch");
  for (int k = a; k < b; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { for (int g = 0; g < n; g++) if (strstr(word_at(w, k), fmt("%s(", word_at(w, f[g].name))) && deep < 8 && !(a > f[g].open && a < f[g].end) && !among(asked, deep + 1, f[g].open) && loud_in(w, f, n, f[g].open, f[g].end, deep + 1)) return true; continue; }
    if (!sign(w, k, 'a')) continue;
    if (throws_too_ && same_word(w, k, "throw")) continue;
    if (in_words(w, k, (const char *const[]){"Console", "File", "Directory", "throw", 0}) && !of_it(w, k)) return true;
    if (catches && same_word(w, k, "Parse") && of_it(w, k)) return true;
    if (sign(w, k + 1, '(') && !same_word(w, k - 1, "new")) for (int g = 0; g < n; g++) if (!the_library_s(w, k) && same_word(w, k, word_at(w, f[g].name)) && !(a > f[g].open && a < f[g].end) && k != f[g].name && !among(asked, deep + 1, f[g].open) && loud_in(w, f, n, f[g].open, f[g].end, deep + 1)) return true;
    if (!changes_after(w, k) || same_word(w, k - 1, "var") || (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "await", "else", "in", 0})) || shuts_type(w, k - 1)) continue;
    if (one_of_several(w, k, a - 1)) continue; /* int x=r+1,y=c+1; */
    int s = k;
    while (sign(w, s - 1, '.') && sign(w, s - 2, 'a')) s -= 2;
    bool own = false;
    for (int q = a; q < k && !own; q++) own = sign(w, q - 1, ',') && same_word(w, q, word_at(w, s)) && one_of_several(w, q, a - 1);
    for (int q = a; q < k && !own; q++) own = same_word(w, q, word_at(w, s)) && !of_it(w, q) && (same_word(w, q - 1, "var") || (sign(w, q - 1, '?') && sign(w, q - 2, 'a') && strchr("{};(", w->w[q - 3].k)) || shuts_type(w, q - 1) || (sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"return", "await", "else", "in", "new", 0})));
    for (int g = 0; g < n && !own; g++) if (k > f[g].open && k < f[g].end) for (int q = f[g].o + 1; q < f[g].c; q++) own |= same_word(w, q, word_at(w, s)) && s == k && strchr(",)=", w->w[q + 1].k); /* a value that it was given: its own */
    if (!own) return true;
  }
  return false;
}
static bool loud_yield(Words *w, Thrower *f, int n, int g) { return sign(w, f[g].open, '{') && same_word(w, f[g].type, "IEnumerable") && word_in(w, f[g].open, f[g].end, "yield") && loud_in(w, f, n, f[g].open + 1, f[g].end - 1, 0); }
static bool used_whole(Words *w, Thrower *f, int n, int a, int c) { /* Gen(3).Where(x=>x>1).ToList(), string.Join(",",Gen(3)): all of it is made before anything else happens */
  static const char *const whole[] = {"ToList", "ToArray", "ToHashSet", "ToDictionary", "Sum", "Count", "Max", "Min", "Average", "Last", "LastOrDefault", "Aggregate", "MaxBy", "MinBy", "SequenceEqual", 0};
  static const char *const by_one[] = {"Where", "Select", "Distinct", "Append", "Prepend", "SelectMany", "Index", "Skip", 0}, *const waits[] = {"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Reverse", "GroupBy", 0};
  bool waited = false;
  int p = c + 1;
  while (sign(w, p, '.') && sign(w, p + 1, 'a') && sign(w, p + 2, '(')) {
    int z = closing(w, p + 2, w->n);
    throws_too_ = true;
    bool loud = loud_in(w, f, n, p + 3, z, 0);
    throws_too_ = false;
    if (loud) return false;
    if (in_words(w, p + 1, whole)) return true;
    if (in_words(w, p + 1, waits)) waited = true;
    else if (!in_words(w, p + 1, by_one)) return false;
    p = z + 1;
  }
  int o = opens_at(w, a - 1);
  if (!sign(w, p, ')') || !sign(w, o, '(')) return false;
  if (same_word(w, o - 1, "SelectMany") && of_it(w, o - 1) && pair(w, a - 2, "=>") && o + 1 == a - 3) return used_whole(w, f, n, value_start(w, o - 2), closing(w, o, w->n)); /* es.SelectMany(e=>e.All().Select(...)).ToList() */
  if (same_word(w, o - 1, "foreach")) return waited;
  if (o + 1 == a && (same_word(w, o - 1, "AddRange") || sign(w, o - 1, '>'))) return true;
  return same_word(w, o - 1, "Join") && same_word(w, o - 3, "string");
}
static bool names_it(Words *w, Thrower *f, int n, int g, int k) { /* Read at k is f[g], and not the Read of another class */
  if (!same_word(w, k, word_at(w, f[g].name)) || k == f[g].name || the_library_s(w, k)) return false;
  int same = 0;
  char *C = class_around(w, f[g].name);
  for (int q = 0; q < n; q++) { same += same_word(w, k, word_at(w, f[q].name)); if (k == f[q].name) return false; }
  if (same < 2 || !C) return true;
  if (of_it(w, k)) return same_word(w, k - 2, C) || (same_word(w, k - 2, "this") && eq(class_around(w, k), C));
  return class_around(w, k) && eq(class_around(w, k), C);
}
static bool loud_uses(Words *w, Thrower *f, int n, int g) { /* somebody takes what it gives one by one */
  char *F = word_at(w, f[g].name);
  for (int k = 1; k + 1 < w->n; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) return true;
    if (!names_it(w, f, n, g, k)) continue;
    if (!sign(w, k + 1, '(')) return true;
    int a = of_it(w, k) ? value_start(w, k - 1) : k;
    if (a > 0 && same_word(w, a - 1, "new")) a--;
    if (a < 0 || !used_whole(w, f, n, a, closing(w, k + 1, w->n))) return true;
  }
  return false;
}
static int leaves_of(Words *y, int a, int b, int *at, int most, bool *goes_on) { /* the break and continue in a..b that mean the loop around it. -1: too many */
  int n = 0, shut = -1;
  for (int k = a; k < b; k++) {
    if (in_words(y, k, (const char *const[]){"for", "foreach", "while", 0}) && sign(y, k + 1, '(')) { k = statement_end(y, k, y->n) - 1; continue; }
    if (same_word(y, k, "do") && sign(y, k + 1, '{')) { k = closing(y, k + 1, y->n); continue; }
    if (same_word(y, k, "switch") && sign(y, k + 1, '(')) { int o = closing(y, k + 1, y->n) + 1; if (sign(y, o, '{') && closing(y, o, y->n) > shut) shut = closing(y, o, y->n); }
    if (same_word(y, k, "break") && sign(y, k + 1, ';') && k > shut && !same_word(y, k - 1, "yield")) { if (n == most) return -1; at[n++] = k; }
    if (same_word(y, k, "continue") && sign(y, k + 1, ';')) *goes_on = true;
  }
  return n;
}
static char *member_named(Words *w, char *code, const char *X, char *to) { /* Dir=Dir.Up;, where Dir is a member and an enum: l.Dir=Dir.Up; */
  int e = -1;
  for (int k = 0; k + 2 < w->n; k++) if (same_word(w, k, "enum") && same_word(w, k + 1, X) && sign(w, k + 2, '{')) e = k + 2;
  if (e < 0) return named_anew(code, X, to);
  char *held = free_name(w, "EnumOfIt_");
  Words y = words_of(fmt("%s", code));
  nhabits = 0;
  for (int q = 0; q + 2 < y.n; q++) if (same_word(&y, q, X) && !of_it(&y, q) && sign(&y, q + 1, '.') && anywhere(w, e, closing(w, e, w->n), word_at(&y, q + 2))) cut_words(&y, q, q + 1, held);
  char *t = named_anew(nhabits ? with_habits(y.s) : code, X, to);
  return named_anew(t, held, X);
}
static char *yield_in_place(Words *w) { /* foreach(var x in Gen(3))Print(x);, and Gen prints too: the body of Gen, and Print(x) where it says yield return */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) {
    if (!loud_yield(w, f, n, g) || !sign(w, f[g].type + 1, '<')) continue;
    char *F = word_at(w, f[g].name), *T = part(w, f[g].type + 2, f[g].name - 1), *C = class_around(w, f[g].name);
    int same = 0;
    for (int q = 0; q < n; q++) same += same_word(w, f[q].name, F) && class_around(w, f[q].name) && C && eq(class_around(w, f[q].name), C);
    bool again = false;
    for (int k = f[g].open; k < f[g].end; k++) again |= same_word(w, k, F);
    if (same != 1 || again || !C) continue;
    for (int k = 1; k + 1 < w->n; k++) {
      if (!sign(w, k + 1, '(') || !names_it(w, f, n, g, k)) continue;
      int c = closing(w, k + 1, w->n), a = of_it(w, k) ? value_start(w, k - 1) : k;
      if (a > 0 && same_word(w, a - 1, "new")) a--;
      if (a < 0 || used_whole(w, f, n, a, c)) continue;
      char *call = part(w, a, c + 1);
      int from = sign(w, a - 1, '=') && sign(w, a - 2, 'a') ? a - 3 : 0, till = from ? find_sign(w, a, w->n, ';') : 0;
      if (from && sign(w, from, '>')) { while (from > 0 && !strchr("{};", w->w[from - 1].k)) from--; if (!same_word(w, from, "IEnumerable")) from = 0; }
      else if (from && !same_word(w, from, "var")) from = 0;
      int each_ = till + 1;
      while (from && each_ < w->n && !same_word(w, each_, "foreach")) { int e = find_sign(w, each_, w->n, ';') + 1; if (e >= w->n || !throws_none(w, each_, e) || anywhere(w, each_, e, word_at(w, a - 2)) || sign(w, each_, '}')) from = 0; each_ = e; }
      if (from && each_ < w->n) { /* var q=Gen().Where(..);foreach(var x in q)...: the same, one behind the other */
        char *v = word_at(w, a - 2);
        int o = each_ + 1, oc = closing(w, o, w->n), uses = 0, at = -1;
        for (int q = till; q < w->n; q++) if (same_word(w, q, v) && !of_it(w, q)) { if (q > o && q < oc && same_word(w, q - 1, "in")) at = q; if (q < statement_end(w, each_, w->n)) uses++; }
        int g_ = around_it(f, n, k);
        for (int q = statement_end(w, each_, w->n); g_ >= 0 && q < f[g_].end; q++) uses += same_word(w, q, v) && !of_it(w, q);
        if (at > 0 && uses == 1 && !anywhere(w, a, till, v)) {
          char *all = part(w, a, till);
          nhabits = 0;
          cut_words(w, from, till + 1, "");
          cut_words(w, at, at + 1, all);
          return with_habits(w->s);
        }
      }
      if (sign(w, a - 1, '=') && sign(w, a - 2, 'a') && same_word(w, a - 3, "var") && sign(w, c + 1, ';') && (c == k + 2 || c == k + 3)) { /* var g=Gen(); foreach(var x in g)...: it does nothing until then */
        int uses = 0, at = 0;
        for (int q = c; q < w->n; q++) if (same_word(w, q, word_at(w, a - 2)) && !of_it(w, q)) uses++, at = q;
        if (uses != 1 || !same_word(w, at - 1, "in") || !sign(w, at + 1, ')')) continue;
        nhabits = 0;
        cut_words(w, a - 3, c + 2, "");
        cut_words(w, at, at + 1, call);
        return with_habits(w->s);
      }
      bool each = same_word(w, a - 1, "in") && sign(w, opens_at(w, a - 1), '(') && same_word(w, opens_at(w, a - 1) - 1, "foreach");
      if (sign(w, c + 1, '.') && sign(w, c + 3, '(')) {
        int last = c + 2;
        bool plain = true; /* foreach(var y in Gen().Where(..).Select(..)): the last one first */
        if (each) for (int m = closing(w, last + 1, w->n) + 1; sign(w, m, '.') && sign(w, m + 2, '('); m = closing(w, m + 2, w->n) + 1) { plain &= in_words(w, last, (const char *const[]){"Where", "Select", "Take", "Skip", 0}); last = m + 1; }
        if (!plain) continue;
        int o = last + 1, z = closing(w, o, w->n), x, y, b;
        bool one = z > o + 1 && one_value(w, o, z, &x, &y, &b) && !y && !sign(w, b, '{');
        if (each && sign(w, z + 1, ')') && (one || in_words(w, last, (const char *const[]){"Take", "Skip", 0}))) { /* foreach(var y in Gen().Where(x=>x>1).Select(...)) */
          int h = opens_at(w, a - 1), s = h - 1, body = z + 2, e = statement_end(w, s, w->n), at[8];
          char *head = part(w, h + 1, a - 1), *v;
          bool goes_on = false;
          if (same_word(w, last, "Where") && one) {
            v = free_name(w, fmt("%s_", word_at(w, x)));
            nhabits = 0;
            cut_words(w, h + 1, a - 1, fmt("var %s", v));
            cut_words(w, last - 1, z + 1, "");
            cut_words(w, body, body, fmt("{if(%s){%s=%s;", named_anew(part(w, b, z), word_at(w, x), v), head, v));
            cut_words(w, e, e, "}}");
            return with_habits(w->s);
          }
          if (same_word(w, last, "Select") && one) {
            v = free_name(w, fmt("%s_", word_at(w, x)));
            nhabits = 0;
            cut_words(w, h + 1, a - 1, fmt("var %s", v));
            cut_words(w, last - 1, z + 1, "");
            cut_words(w, body, body, fmt("{%s=%s;", head, named_anew(part(w, b, z), word_at(w, x), v)));
            cut_words(w, e, e, "}");
            return with_habits(w->s);
          }
          if (same_word(w, last, "Skip")) {
            v = free_name(w, "left_");
            nhabits = 0;
            cut_words(w, s, s, fmt("{int %s=%s;", v, part(w, o + 1, z)));
            cut_words(w, last - 1, z + 1, "");
            cut_words(w, body, body, fmt("{if(%s>0){%s--;continue;}", v, v));
            cut_words(w, e, e, "}}");
            return with_habits(w->s);
          }
          if (same_word(w, last, "Take") && leaves_of(w, body, e, at, 8, &goes_on) == 0 && !goes_on) {
            v = free_name(w, "left_");
            nhabits = 0;
            cut_words(w, s, s, fmt("{int %s=%s;if(%s>0)", v, part(w, o + 1, z), v));
            cut_words(w, last - 1, z + 1, "");
            cut_words(w, body, body, "{");
            cut_words(w, e, e, fmt("%s--;if(%s==0)break;}}", v, v));
            return with_habits(w->s);
          }
          continue;
        }
        int s = its_statement(w, a);
        bool take = same_word(w, c + 2, "Take"), first = in_words(w, c + 2, (const char *const[]){"First", "FirstOrDefault", "Any", 0});
        if (each || !(take || first) || s < 0 || !before_plain(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "case", "using", "lock", 0}) || same_word(w, s - 1, "else") || (first && z > o + 1 && !one)) continue;
        bool well = true, bare = bare_place(w, s);
        for (int q = s; q < a; q++) well &= !pair(w, q, "=>") && !pair(w, q, "&&") && !pair(w, q, "||") && !sign(w, q, '?');
        if (!well) continue;
        char *some = free_name(w, "some_"), *v = free_name(w, "one_"), *left = free_name(w, "left_");
        int e = statement_end(w, s, w->n);
        nhabits = 0;
        if (take) cut_words(w, s, s, fmt("%svar %s=new List<%s>();foreach(var %s in %s.Take(%s)){%s.Add(%s);}", bare ? "{" : "", some, T, v, call, part(w, o + 1, z), some, v));
        else cut_words(w, s, s, fmt("%svar %s=new List<%s>();foreach(var %s in %s){%s%s.Add(%s);break;%s}", bare ? "{" : "", some, T, v, call, one ? fmt("if(%s){", named_anew(part(w, b, z), word_at(w, x), v)) : "", some, v, one ? "}" : ""));
        (void)left;
        cut_words(w, a, z + 1, take ? some : fmt("%s.%s()", some, word_at(w, c + 2)));
        if (bare) cut_words(w, e, e, "}");
        return with_habits(w->s);
      }
      if (!each || !sign(w, c + 1, ')')) continue;
      int h = opens_at(w, a - 1), s = h - 1, e = statement_end(w, s, w->n), here = -1, at[20], leaves;
      for (int q = 0; q < n; q++) if (s > f[q].open && s < f[q].end) here = q;
      if (here < 0 || e > w->n) continue;
      Buf in = {0}; /* what it is given */
      put(&in, "{");
      char *IB = part(w, f[g].open + 1, f[g].end - 1), *names[60];
      int nn = 0, given = k + 2, first_ = f[g].o + 1;
      bool well = true, ext = same_word(w, first_, "this");
      char *of = of_it(w, k) ? part(w, a, k - 1) : 0;
      bool here_too = class_around(w, s) && eq(class_around(w, s), C);
      Words y = words_of(fmt("%s", IB));
      for (int q = 0; q + 1 < y.n && nn < 40; q++) { /* its own names */
        if (!sign(&y, q, 'a') || of_it(&y, q) || q < 1) continue;
        bool named = same_word(&y, q - 1, "var") || ((sign(&y, q - 1, 'a') && !in_words(&y, q - 1, (const char *const[]){"return", "in", "new", "else", "case", "is", "not", "and", "or", "await", "throw", "out", "ref", "when", "yield", "do", "goto", 0})) || shuts_type(&y, q - 1) || (sign(&y, q - 1, '?') && sign(&y, q - 2, 'a')));
        if (named && (strchr("=;,):", y.w[q + 1].k) || same_word(&y, q + 1, "in"))) names[nn++] = word_at(&y, q);
        if (same_word(&y, q, "var") && sign(&y, q + 1, '(')) for (int m = q + 2; m < closing(&y, q + 1, y.n) && nn < 40; m++) if (sign(&y, m, 'a')) names[nn++] = word_at(&y, m);
      }
      int own = nn;
      for (int p = first_, m = 0; p < f[g].c && well; m++) {
        int pe = comma_between(w, p, f[g].c), is = find_sign(w, p, pe, '=');
        if (in_words(w, p, (const char *const[]){"out", "ref", "in", "params", 0}) || nn == 60 || !sign(w, is - 1, 'a')) { well = false; break; }
        char *P = word_at(w, is - 1), *type = part(w, p + (ext && !m), is - 1), *A;
        if (ext && !m && of) A = of;
        else {
          int ge = next_comma(w, given, c);
          if (given < c) { if (sign(w, given, 'a') && sign(w, given + 1, ':')) { well = false; break; } A = part(w, given, ge); given = ge + 1; }
          else if (is < pe) A = part(w, is + 1, pe);
          else { well = false; break; }
        }
        names[nn++] = P;
        char *now = P;
        for (int q = f[here].o; q < f[here].end; q++) if (same_word(w, q, P)) now = free_name(w, fmt("%s_", P));
        for (int q = 2; eq(now, P) ? false : strstr(in.p, fmt(" %s=", now)) != 0; q++) now = free_name(w, fmt("%s_%d", P, q));
        put(&in, fmt("%s %s=%s;", type, now, A));
        if (!eq(now, P)) IB = named_anew(IB, P, now);
        p = pe + 1;
      }
      if (!well) continue;
      if (!ext && (of ? !same_word(w, a, "this") || k - a > 2 : !here_too)) { /* b.Each(): what is of the class is of b here */
        int cls = class_named(w, C), o = cls < 0 ? w->n : find_sign(w, cls, w->n, '{'), oc = o < w->n ? closing(w, o, w->n) : o;
        if (o >= w->n || !of) continue;
        if (!plain_path(w, a, k - 1)) { char *it = free_name(w, "it_"); put(&in, fmt("var %s=%s;", it, of)); of = it; }
        for (int q = o + 1; q < oc && nn < 60; q++) {
          if (sign(w, q, '{') || sign(w, q, '(') || sign(w, q, '[')) { q = closing(w, q, oc); continue; }
          if (sign(w, q, '=') && !sign(w, q + 1, '>')) { int z = find_sign(w, q, oc, ';'), m = find_sign(w, q, oc, ','); q = m < z && sign(w, m + 1, 'a') && strchr("=;,", w->w[m + 2].k) ? m : z; continue; } /* int _pos=0,_line=1; */
          if (!sign(w, q, 'a') || !strchr("=;{(,", w->w[q + 1].k) || !(sign(w, q - 1, 'a') || shuts_type(w, q - 1) || sign(w, q - 1, '?') || sign(w, q - 1, ',')) || same_word(w, q, C)) continue;
          bool hidden = false;
          for (int m = 0; m < nn; m++) hidden |= same_word(w, q, names[m]);
          bool still = word_in(w, header_start(w, q), q, "static") || word_in(w, header_start(w, q), q, "const"); /* static readonly HashSet<string> Two: it is of the class */
          if (!hidden) IB = member_named(w, IB, word_at(w, q), fmt("%s.%s", still ? C : of, word_at(w, q)));
        }
        if (strstr(IB, "this")) IB = named_anew(IB, "this", of);
      }
      for (int m = 0; m < own; m++) {
        bool taken = false;
        for (int q = f[here].o; q < f[here].end; q++) taken |= same_word(w, q, names[m]);
        for (int q = 0; q < m; q++) if (eq(names[q], names[m])) taken = false;
        if (taken) IB = named_anew(IB, names[m], free_name(w, fmt("%s_", names[m])));
      }
      bool goes_on = false, stops = false;
      Words body = words_of(fmt("%s", part(w, c + 2, e)));
      leaves = leaves_of(&body, 0, body.n, at, 20, &goes_on);
      y = words_of(IB);
      for (int q = 0; q < y.n; q++) stops |= same_word(&y, q, "yield") && same_word(&y, q + 1, "break");
      if (leaves < 0) continue;
      char *on = free_name(w, "on_"), *B = body.s, *once = free_name(w, "once_"), *x = part(w, h + 1, a - 1);
      if (leaves) {
        nhabits = 0;
        for (int m = 0; m < leaves; m++) cut_words(&body, at[m], at[m] + 2, fmt("{%s=false;break;}", on));
        B = with_habits(body.s);
      }
      if (leaves || goes_on) B = fmt("for(int %s=0;%s<1;%s++){%s}%s", once, once, once, B, leaves ? fmt("if(!%s)break;", on) : "");
      char *tail = "";
      nhabits = 0;
      if (has_front(x, "var ") && x[4] != '(') x = fmt("%s %s", T, x + 4);
      for (int q = 0; q < y.n && well; q++) {
        if (in_words(&y, q, (const char *const[]){"for", "foreach", "while", "switch", "do", 0}) && (leaves || stops) && (sign(&y, q + 1, '(') || same_word(&y, q, "do"))) {
          int qe = same_word(&y, q, "do") ? find_sign(&y, closing(&y, q + 1, y.n), y.n, ';') + 1 : same_word(&y, q, "switch") ? closing(&y, closing(&y, q + 1, y.n) + 1, y.n) + 1 : statement_end(&y, q, y.n);
          if (qe > y.n) { well = false; break; }
          if (!word_in(&y, q, qe, "yield")) continue;
          if (same_word(&y, q, "while") && sign(&y, closing(&y, q + 1, y.n) + 1, ';')) continue; /* do{}while(c); */
          bool bare = bare_place(&y, q);
          if (bare) cut_words(&y, q, q, "{");
          char *shut = fmt("if(!%s)break;%s", on, bare ? "}" : "");
          int same_end = -1;
          for (int m = 0; m < nhabits; m++) if (habits_[m].from == habits_[m].to && qe < y.n && habits_[m].from == y.w[qe].from) same_end = m;
          if (qe >= y.n) tail = fmt("%s%s", shut, tail);
          else if (same_end >= 0) habits_[same_end].text = fmt("%s%s", shut, habits_[same_end].text); /* the inner one ends first */
          else cut_words(&y, qe, qe, shut);
        }
        if (!same_word(&y, q, "yield")) continue;
        int z = find_sign(&y, q, y.n, ';');
        if (same_word(&y, q + 1, "break")) { cut_words(&y, q, q + 3, fmt("{%s=false;break;}", on)); continue; }
        if (!same_word(&y, q + 1, "return") || z >= y.n) { well = false; break; }
        if (nhabits > 40) well = false;
        cut_words(&y, q, z + 1, fmt("{%s=%s;%s}", x, part(&y, q + 2, z), B));
        q = z;
      }
      if (!well) continue;
      IB = with_habits(y.s);
      if (!IB) continue;
      IB = fmt("%s%s", IB, tail);
      put(&in, leaves || stops ? fmt("bool %s=true;for(int %s1=0;%s1<1;%s1++){%s}}", on, once, once, once, IB) : fmt("%s}", IB));
      nhabits = 0;
      cut_words(w, s, e, in.p);
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *divides_throw(Words *w) { /* try{...12/n...}catch(DivideByZeroException): Divided.Over(12,n) says it with throw */
  static Thrower f[400];
  static bool in[400];
  int n = functions_of(w, f, 400), sites = 0;
  if (!n || anywhere(w, 0, w->n, "Divided") || own_exception(w, "DivideByZeroException") || strstr(w->s, "(int a,int b){if(b==0)throw new DivideByZeroException(")) return 0; /* the last one: it was here before */
  memset(in, 0, sizeof in);
  bool *tried = calloc((size_t)w->n + 1, 1), rest = false, over = false;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{')) {
    int z = closing(w, i + 1, w->n), k = z + 1;
    bool gets = false;
    while (same_word(w, k, "catch")) { int o = k + 1; gets |= !sign(w, o, '(') || in_words(w, o + 1, (const char *const[]){"Exception", "SystemException", "ArithmeticException", "DivideByZeroException", 0}); if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1; k = closing(w, o, w->n) + 1; }
    if (gets) for (int x = i; x < z; x++) tried[x] = true;
  }
  for (bool more = true; more;) {
    more = false;
    for (int i = 0; i < w->n; i++) if (tried[i] && sign(w, i, 'a')) for (int k = 0; k < n; k++) if (!in[k] && f[k].name != i && same_word(w, i, word_at(w, f[k].name))) { in[k] = more = true; for (int x = f[k].open; x < f[k].end; x++) tried[x] = true; }
  }
  nhabits = 0;
  for (int i = 2, done = 0; i + 1 < w->n; i++) {
    if (!tried[i] || !(sign(w, i, '/') || sign(w, i, '%')) || sign(w, i + 1, '=') || i <= done) continue;
    int b = i + 1, e, a;
    if (sign(w, b, '0')) { bool zero = true; for (char *x = word_at(w, b); *x; x++) zero &= *x == '0'; if (!zero) continue; }
    if (!(sign(w, b, 'a') || sign(w, b, '(') || sign(w, b, '0'))) continue;
    e = sign(w, b, '(') ? closing(w, b, w->n) + 1 : sign(w, b, '0') ? b + 1 : postfix_end(w, b);
    a = sign(w, i - 1, '0') ? i - 1 : value_start(w, i);
    if (sign(w, i - 1, '0') && sign(w, i - 2, '.')) continue;
    while (a > 1 && strchr("*/%", w->w[a - 1].k) && a > done) a = sign(w, a - 2, '0') ? a - 2 : value_start(w, a - 1); /* a*b/c: (a*b)/c */
    if (a <= done || a < 1 || e <= b || (strchr("+-", w->w[a - 1].k) && strchr("(,=;{", w->w[a - 2].k))) continue;
    char *L = guess(w, a, i), *R = guess(w, b, e);
    if (!L || !R || !(eq(L, "int") || eq(L, "long")) || !(eq(R, "int") || eq(R, "long"))) continue;
    bool more = false;
    for (int k = a; k < i; k++) more |= sign(w, k, '/') || sign(w, k, '%');
    if (more) continue;
    bool way = sign(w, i, '%');
    cut_words(w, a, e, fmt("Divided.%s(%s,%s)", way ? "Rest" : "Over", part(w, a, i), part(w, b, e)));
    (way ? (rest = true) : (over = true));
    done = e;
    sites++;
  }
  free(tried);
  if (!sites) return 0;
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  if (!anywhere(w, 0, w->n, "OverflowException")) for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "catch") && sign(w, i + 1, '(') && same_word(w, i + 2, "ArithmeticException")) cut_words(w, i + 2, i + 3, "DivideByZeroException");
  cut_words(w, top, top, fmt("static class Divided{%s%s}\n", over ? "public static int Over(int a,int b){if(b==0)throw new DivideByZeroException(\"Attempted to divide by zero.\");return a/b;}" : "", rest ? "public static int Rest(int a,int b){if(b==0)throw new DivideByZeroException(\"Attempted to divide by zero.\");return a%b;}" : ""));
  return with_habits(w->s);
}
static char *bare_try(Words *w) { /* foreach(var s in all) try{F(s);}catch(E e){G(e);}: {try{...}catch...{...}} */
  for (int i = 2; i + 1 < w->n; i++) {
    if (!same_word(w, i, "try") || !sign(w, i + 1, '{') || !(sign(w, i - 1, ')') || same_word(w, i - 1, "else") || same_word(w, i - 1, "do"))) continue;
    int k = closing(w, i + 1, w->n) + 1;
    while (same_word(w, k, "catch") || same_word(w, k, "finally")) {
      int o = k + 1;
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1;
      if (!sign(w, o, '{')) return 0;
      k = closing(w, o, w->n) + 1;
    }
    if (k > w->n) return 0;
    nhabits = 0;
    cut_words(w, i, k, fmt("{%s}", part(w, i, k)));
    return with_habits(w->s);
  }
  return 0;
}
static char *pair_first(Words *w) { /* (a[i],N(i)) switch{(true,2)=>...}: var with_=N(i);(a[i],with_) switch{...} */
  for (int i = 3; i + 1 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i - 1, ')')) continue;
    int o = opens_at(w, i - 2), c = i - 1;
    if (sign(w, i - 2, ')') || sign(w, i - 2, ']')) { o = i - 2; for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; } }
    if (!sign(w, o, '(') || next_comma(w, o + 1, c) >= c || sign(w, o - 1, 'a') == !in_words(w, o - 1, (const char *const[]){"return", "await", 0})) continue;
    bool calls = false;
    for (int k = o + 1; k < c; k++) { calls |= sign(w, k, '(') && sign(w, k - 1, 'a'); if (pair(w, k, "=>")) calls = false, k = c; }
    if (!calls) continue;
    int s = its_statement(w, o), v = s < 0 ? arrow_member(w, o) : 0;
    if (s >= 0 ? !before_plain(w, s, o) || in_words(w, s, (const char *const[]){"while", "for", "do", "else", "case", 0}) : v < 1 || v + 2 != o) continue;
    Buf b = {0}, t = {0};
    put(&b, "");
    put(&t, "(");
    for (int a = o + 1, q = 0; a < c; q++) {
      int e = next_comma(w, a, c);
      char *E = part(w, a, e);
      if (e > a + 1) { char *x = free_name(w, fmt("with%d_", q)); put(&b, fmt("var %s=%s;", x, E)); E = x; }
      put(&t, fmt("%s%s", q ? "," : "", E));
      a = e + 1;
    }
    put(&t, ")");
    nhabits = 0;
    if (s >= 0) {
      bool bare = bare_place(w, s);
      int e = statement_end(w, s, w->n);
      cut_words(w, s, s, fmt("%s%s", bare ? "{" : "", b.p));
      cut_words(w, o, c + 1, t.p);
      if (bare) cut_words(w, e, e, "}");
    } else {
      int e = find_sign(w, o, w->n, ';');
      if (e >= w->n) continue;
      cut_words(w, v, v + 2, fmt("{%sreturn ", b.p));
      cut_words(w, o, c + 1, t.p);
      cut_words(w, e, e + 1, ";}");
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *is_pair(Words *w) { /* if(Find(k) is (var a,var b))F(a,b); of a (int,string)?: {var pair_=Find(k);if(pair_!=null){var a=pair_.Value.Item1;...F(a,b);}} */
  for (int i = 3; i + 4 < w->n; i++) {
    bool all = same_word(w, i + 1, "var"), not_ = same_word(w, i + 1, "not");
    if (!same_word(w, i, "is") || !(sign(w, i + 1, '(') || ((all || not_) && sign(w, i + 2, '(')))) continue;
    int o = i + 1 + (all || not_), c = closing(w, o, w->n), s = its_statement(w, i), h = s + 1;
    if (s < 0 || c >= w->n || next_comma(w, o + 1, c) >= c || !sign(w, h, '(') || !same_word(w, s, "if") || !sign(w, c + 1, ')') || closing(w, h, w->n) != c + 1 || same_word(w, s - 1, "else")) continue;
    char *T = guess(w, h + 1, i), *t = free_name(w, "pair_");
    if (!T && sign(w, i - 1, ')')) { /* what the function says that is called */
      int q = i - 1;
      for (int d = 0; q > h; q--) { if (sign(w, q, ')')) d++; if (sign(w, q, '(') && --d == 0) break; }
      for (int k = 3; k + 1 < w->n && !T; k++) if (same_word(w, k, word_at(w, q - 1)) && sign(w, k + 1, '(') && sign(w, k - 1, '?') && sign(w, k - 2, ')')) { int p = k - 2; for (int d = 0; p > 0; p--) { if (sign(w, p, ')')) d++; if (sign(w, p, '(') && --d == 0) break; } T = close_up(part(w, p, k)); }
    }
    if (!T || *T != '(' || T[strlen(T) - 1] != '?') continue;
    Words x = words_of(fmt("%s", no_ask(T)));
    Buf b = {0};
    put(&b, "");
    bool well = true;
    int p = 1, q = 1;
    for (int a = o + 1; a < c && well; q++) {
      int e = next_comma(w, a, c), pe = comma_between(&x, p, x.n - 1);
      char *name = e == a + 1 ? word_at(w, a) : e == a + 2 && !all ? word_at(w, a + 1) : 0;
      if (p >= x.n - 1 || !name || !sign(w, e - 1, 'a') || (!all && e == a + 1 && !eq(name, "_"))) { well = false; break; }
      char *N = sign(&x, pe - 1, 'a') && pe - 1 > p && !sign(&x, pe - 2, '.') ? word_at(&x, pe - 1) : fmt("Item%d", q);
      if (!eq(name, "_")) put(&b, fmt("var %s=%s.Value.%s;", name, t, N));
      p = pe + 1;
      a = e + 1;
    }
    if (!well || p < x.n - 1) continue;
    int e = statement_end(w, s, w->n), z = c + 2, ze = sign(w, z, '{') ? closing(w, z, w->n) + 1 : statement_end(w, z, w->n);
    if (not_) { /* if(Find(k) is not (int a,int b))return;: a and b are there from here on */
      if (e != ze || bare_place(w, s)) continue;
      nhabits = 0;
      cut_words(w, s, z, fmt("var %s=%s;if(%s==null)", t, part(w, h + 1, i), t));
      cut_words(w, e, e, b.p);
      return with_habits(w->s);
    }
    nhabits = 0;
    cut_words(w, s, z, fmt("{var %s=%s;if(%s!=null){%s", t, part(w, h + 1, i), t, b.p));
    if (e == ze) cut_words(w, e, e, "}}");
    else { cut_words(w, ze, ze, "}"); cut_words(w, e, e, "}"); }
    return with_habits(w->s);
  }
  return 0;
}
static int nways_in_;
static char *way_in_[12]; /* implicit operator Json(string s): string */
static char *arg_wanted(Words *w, Thrower *f, int n, int a) { /* the type of the argument that begins at a: F(..,x,..) of a function, a constructor or a record that is there once */
  int o = opens_at(w, a - 1), at = 0, many = 0;
  char *got = 0;
  if (!sign(w, o, '(') || !sign(w, o - 1, 'a')) return 0;
  for (int k = o + 1; k < a; k = next_comma(w, k, a) + 1) at++;
  char *F = word_at(w, o - 1);
  bool made = same_word(w, o - 2, "new");
  for (int k = 0; k < w->n; k++) {
    int po = 0;
    if (made && sign(w, k, 'a') && sign(w, k + 1, '(') && same_word(w, k, F) && in_words(w, k - 1, (const char *const[]){"record", "class", "struct", 0})) po = k + 1;
    for (int q = 0; q < n && !po; q++) if (f[q].name == k && same_word(w, k, F) && (f[q].type == f[q].name) == made) po = f[q].o;
    if (!po) continue;
    int c = closing(w, po, w->n), p = po + 1;
    for (int q = 0; q < at && p < c && !same_word(w, p, "params"); q++) p = comma_between(w, p, c) + 1;
    if (p >= c) continue;
    if (same_word(w, p, "params")) { int t = type_end(w, p + 1, c); if (!sign(w, t - 1, ']') || !sign(w, t - 2, '[')) return 0; many++; got = close_up(part(w, p + 1, t - 2)); continue; } /* params Json[] xs: each of them */
    if (in_words(w, p, (const char *const[]){"out", "ref", "params", "this", "in", 0})) return 0;
    int t = type_end(w, p, c);
    if (sign(w, t, '?')) t++;
    many++;
    got = close_up(part(w, p, t));
  }
  return many == 1 ? got : 0;
}
static char *way_into(Words *w, const char *T, int a, int b) { /* a..b, where a T is wanted: T.FromString(a..b), or 0 */
  if (b <= a || same_word(w, a, "null") || same_word(w, a, "default") || same_word(w, a, T)) return 0;
  for (int k = a; k < b; k++) if (pair(w, k, "=>") || same_word(w, k, "switch") || same_word(w, k, "throw")) return 0;
  char *G = guess(w, a, b);
  if (!G) return 0;
  G = no_ask(G);
  for (int k = 0; k < nways_in_; k++) if (eq(G, way_in_[k])) return fmt("%s.From%c%s(%s)", T, toupper((unsigned char)*G), type_name_of(G) + 1, part(w, a, b));
  if (eq(G, "int")) for (int k = 0; k < nways_in_; k++) if (eq(way_in_[k], "double") || eq(way_in_[k], "long")) return fmt("%s.From%c%s(%s)", T, toupper((unsigned char)*way_in_[k]), type_name_of(way_in_[k]) + 1, part(w, a, b));
  return 0;
}
static bool kind_of(Words *w, char *G, const char *T) { /* X, where record X:E and T is E */
  if (!G || !*G) return false;
  G = no_ask(G);
  for (int k = class_named(w, G), deep = 0; deep < 9; deep++) { if (eq(G, T)) return true; if (k < 0 || (k = base_of(w, k)) < 0) return false; G = word_at(w, k); }
  return false;
}
static bool came_in(Words *w, int a, int b, const char *T) { /* E.FromInt(4)  (x+E.FromInt(2)) */
  if (sign(w, a, '(') && closing(w, a, w->n) == b - 1) { for (int k = a + 1; k + 2 < b; k++) if (same_word(w, k, T) && sign(w, k + 1, '.') && has_front(word_at(w, k + 2), "From")) return true; return false; }
  return same_word(w, a, T) && sign(w, a + 1, '.') && has_front(word_at(w, a + 2), "From") && sign(w, a + 3, '(') && closing(w, a + 3, w->n) == b - 1;
}
static char *several_ways_in(Words *all) { /* implicit operator Json(string s), implicit operator Json(int n): Json j=5; is Json j=Json.FromInt(5); */
  char *T = 0;
  for (int i = 1; i + 4 < all->n && !T; i++) if (same_word(all, i, "implicit") && same_word(all, i + 1, "operator") && class_named(all, word_at(all, i + 2)) >= 0) {
    int many = 0, at = class_named(all, word_at(all, i + 2));
    for (int k = 0; k + 2 < all->n; k++) many += same_word(all, k, "implicit") && same_word(all, k + 2, word_at(all, i + 2));
    if (many > 1 || same_word(all, at - 2, "abstract") || same_word(all, at - 3, "abstract")) T = word_at(all, i + 2);
  }
  if (!T || eq(T, "Decimal") || eq(T, "BigInteger") || eq(T, "WholeNumber")) return 0;
  char *typed = strstr(all->s, "new()") ? new_of_a_type(all) : 0; /* new Json{Of=new(){["a"]=1}} */
  if (typed) return typed;
  nways_in_ = 0;
  for (int i = 1; i + 4 < all->n; i++) if (same_word(all, i, "implicit") && same_word(all, i + 2, T) && sign(all, i + 3, '(')) { int c = closing(all, i + 3, all->n), t = type_end(all, i + 4, c); if (nways_in_ == 12 || t + 1 != c) return 0; way_in_[nways_in_++] = close_up(part(all, i + 4, t)); }
  Words two = *all, *w = &two;
  char *now = 0;
  static Thrower f[400];
  for (int round = 0; round < 60; round++) {
    int n = functions_of(w, f, 400), done = 0;
    nhabits = 0;
#define INTO(a, b) do { int a_ = a, b_ = b; char *x_ = way_into(w, T, a_, b_); if (x_) { cut_words(w, a_, b_, x_); done = b_; } } while (0)
    for (int i = 1; i + 2 < w->n; i++) {
      if (i < done) continue;
      if (same_word(w, i, "operator")) { i = find_sign(w, i, w->n, '('); continue; }
      if (sign(w, i, '(') && same_word(w, i + 1, T) && sign(w, i + 2, ')') && !sign(w, i - 1, 'a')) { /* (E)4 */
        int e = value_end(w, i + 3, w->n);
        char *x = e > i + 3 ? way_into(w, T, i + 3, e) : 0;
        if (x) { cut_words(w, i, e, x); done = e; }
        continue;
      }
      if (strchr("*/%+-", w->w[i].k) && strchr("a0)]\"", w->w[i - 1].k) && !sign(w, i + 1, '=') && !pair(w, i, "++") && !pair(w, i, "--") && !in_words(w, i - 1, (const char *const[]){"return", "in", "case", 0})) { /* x+0  2*x, where E has the operator */
        int a = sign(w, i - 1, '0') || sign(w, i - 1, '"') ? i - 1 : value_start(w, i), v = i + 1 + sign(w, i + 1, '-'), e = v < w->n && strchr("0\"", w->w[v].k) ? v + 1 : value_end(w, v, w->n);
        if (a < done || a < 1 || e <= v || (sign(w, i - 1, '0') && sign(w, i - 2, '.')) || sign(w, e, '.')) continue;
        bool l = came_in(w, a, i, T) || kind_of(w, guess(w, a, i), T), r = came_in(w, i + 1, e, T) || kind_of(w, guess(w, i + 1, e), T), tight = strchr("*/%", w->w[i].k) != 0;
        if (l && !r && (tight || !strchr("*/%", w->w[e].k))) INTO(i + 1, e);
        else if (r && !l && !strchr(tight ? "*/%" : "*/%+-", w->w[a - 1].k)) INTO(a, i);
        continue;
      }
      if (sign(w, i, '=') && !strchr("=>", w->w[i + 1].k) && (strchr("a]?", w->w[i - 1].k))) {
        int z = find_sign(w, i, w->n, ';'), c = i + 1;
        while (c < z && !strchr(",)}", w->w[c].k)) { if (strchr("([{", w->w[c].k)) c = closing(w, c, w->n); c++; }
        char *G = 0;
        if (sign(w, i + 1, '{') && sign(w, i - 2, ']') && sign(w, i - 3, '[') && same_word(w, i - 4, T)) { /* Json[] all={1,"two"} */
          int y = closing(w, i + 1, w->n);
          for (int a = i + 2; a < y; a = next_comma(w, a, y) + 1) INTO(a, next_comma(w, a, y));
          continue;
        }
        if (same_word(w, i - 2, T) || (sign(w, i - 2, '?') && same_word(w, i - 3, T))) G = T;
        else if (sign(w, i - 1, ']') && strchr("{,", w->w[opens_at(w, i - 2) - 1].k)) { /* new Dictionary<string,Json>{["n"]=3} */
          int o = opens_at(w, i - 1);
          while (o > 0 && !sign(w, o, '{')) o = opens_at(w, o - 1);
          int e = o - 1;
          if (sign(w, e, ')')) e = opens_at(w, e - 1) - 1;
          if (sign(w, e, '>')) { int d = e; while (d > 0 && !same_word(w, d, "new")) d--; G = type_arg(close_up(part(w, d + 1, e + 1)), 1); }
        } else { int s = value_start(w, i); G = s < 0 ? 0 : guess(w, s, i); }
        if (G && eq(no_ask(G), T)) INTO(i + 1, c);
        continue;
      }
      if (same_word(w, i, "return") || (pair(w, i, "=>") && sign(w, i - 1, ')'))) {
        int g = around_it(f, n, i), arrow = !same_word(w, i, "return");
        for (int q = 0; q < n && arrow; q++) if (f[q].open == i) g = q;
        if (g < 0 || (arrow && f[g].open != i) || !same_word(w, f[g].type, T) || f[g].type == f[g].name) continue;
        bool lambda = false;
        for (int q = f[g].open + 1; q < i; q++) lambda |= pair(w, q, "=>") && sign(w, q + 2, '{') && closing(w, q + 2, w->n) > i;
        if (!lambda) INTO(i + 1 + arrow, find_sign(w, i, w->n, ';'));
        continue;
      }
      if (same_word(w, i, "new") && sign(w, i + 1, '(')) { /* new JObj(new(){...}) */
        char *A = strchr("(,", w->w[i - 1].k) ? arg_wanted(w, f, n, i) : 0;
        if (A && strstr(A, T)) { cut_words(w, i, i + 1, fmt("new %s", no_ask(A))); done = i + 2; }
        continue;
      }
      if (same_word(w, i, "new") && same_word(w, i + 1, T) && sign(w, i + 2, '[') && sign(w, i + 3, ']') && sign(w, i + 4, '{')) { /* new Json[]{1,"two"} */
        int z = closing(w, i + 4, w->n);
        for (int a = i + 5; a < z; a = next_comma(w, a, z) + 1) INTO(a, next_comma(w, a, z));
        continue;
      }
      if (same_word(w, i, "new") && sign(w, i + 2, '<')) { /* new List<Json>{1,"two"} */
        int e = whole_type(w, i + 1, w->n);
        char *E = each_of(close_up(part(w, i + 1, e)));
        if (sign(w, e, '(')) e = closing(w, e, w->n) + 1;
        if (!E || !eq(no_ask(E), T) || !sign(w, e, '{')) continue;
        int z = closing(w, e, w->n);
        for (int a = e + 1; a < z; a = next_comma(w, a, z) + 1) INTO(a, next_comma(w, a, z));
        continue;
      }
      if (sign(w, i, '(') && sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"if", "while", "for", "foreach", "switch", "return", "catch", "lock", "using", 0})) {
        int c = closing(w, i, w->n);
        bool head = same_word(w, i - 2, "class") || same_word(w, i - 2, "record") || same_word(w, i - 2, "struct");
        for (int q = 0; q < n; q++) head |= f[q].o == i;
        if (head || c <= i + 1) continue;
        bool adds = of_it(w, i - 1) && in_words(w, i - 1, (const char *const[]){"Add", "Enqueue", "Push", "Insert", 0});
        int s = adds ? value_start(w, i - 2) : -1;
        char *C = s < 0 ? 0 : guess(w, s, i - 2);
        for (int a = i + 1, q = 0; a < c; q++) {
          int e = next_comma(w, a, c);
          char *A = C ? (a_map(no_ask(C)) ? type_arg(no_ask(C), q) : each_of(no_ask(C))) : arg_wanted(w, f, n, a);
          if (A && eq(no_ask(A), T)) INTO(a, e);
          a = e + 1;
        }
      }
    }
#undef INTO
    char *t = nhabits ? with_habits(w->s) : 0;
    if (!t) break;
    now = t;
    two = words_of(t);
  }
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) if (same_word(w, i, "implicit") && same_word(w, i + 2, T)) {
    char *S = close_up(part(w, i + 4, type_end(w, i + 4, w->n)));
    cut_words(w, i, i + 3, fmt("%s From%c%s", T, toupper((unsigned char)*S), type_name_of(S) + 1));
  }
  (void)now;
  return with_habits(w->s);
}
static int arrow_property(Words *w, int i) { /* public int Alive=>...i...; where its => is, or -1 */
  int s = i, d = 0;
  for (; s > 1; s--) { if (!d && s < i && sign(w, s - 1, '}')) break; if (strchr(")]}", w->w[s - 1].k)) d++; if (strchr("([{", w->w[s - 1].k) && d-- == 0) break; if (!d && sign(w, s - 1, ';')) break; }
  int o = opens_at(w, s - 1), v = s;
  while (v < i && !pair(w, v, "=>")) v++;
  for (int k = s; k < v; k++) if (strchr("(={", w->w[k].k)) return -1;
  return v < i && v - 1 > s && sign(w, v - 1, 'a') && sign(w, o, '{') && (word_in(w, header_start(w, o), o, "class") || word_in(w, header_start(w, o), o, "struct") || word_in(w, header_start(w, o), o, "record")) ? v : -1;
}
static char *cells_cast(Words *w) { /* cells.Cast<bool>().Count(c=>c) of a bool[,]: var each_=new List<bool>();foreach(var one_ in cells)each_.Add(one_); and then each_.Count(..) */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Cast") || !of_it(w, i) || !sign(w, i + 1, '<')) continue;
    int e = angle_end(w, i), a = value_start(w, i - 1);
    if (a < 0 || !sign(w, e, '(') || !sign(w, e + 1, ')')) continue;
    char *E = part(w, i + 2, e - 1);
    bool cells = false; /* bool[,] cells   var cells=new bool[3,3] */
    for (int k = 3; k + 1 < w->n; k++) if (same_word(w, k, word_at(w, i - 2)) && ((sign(w, k - 1, ']') && sign(w, k - 2, ',')) || (sign(w, k + 1, '=') && same_word(w, k + 2, "new") && sign(w, k + 4, '[') && next_comma(w, k + 5, closing(w, k + 4, w->n)) < closing(w, k + 4, w->n)))) cells = true;
    if (!cells || !plain_path(w, a, i - 1) || (i - 1 != a + 1 && !same_word(w, a, "this"))) continue; /* o.cells: cells_all */
    int s = its_statement(w, i), v = s < 0 ? arrow_member(w, i) : 0;
    char *x = free_name(w, "each_"), *y = free_name(w, "one_"), *fill = fmt("var %s=new List<%s>();foreach(var %s in %s)%s.Add(%s);", x, E, y, part(w, a, i - 1), x, y);
    if (s >= 0) {
      if (!before_plain(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", "do", "else", "case", 0})) continue;
      bool bare = bare_place(w, s);
      int z = statement_end(w, s, w->n);
      nhabits = 0;
      cut_words(w, s, s, fmt("%s%s", bare ? "{" : "", fill));
      cut_words(w, a, e + 2, x);
      if (bare) cut_words(w, z, z, "}");
      return with_habits(w->s);
    }
    int z = find_sign(w, i, w->n, ';');
    if (v < 1 && s < 0) v = arrow_property(w, i);
    if (v < 1 || z >= w->n) continue;
    bool way = sign(w, v - 1, ')');
    nhabits = 0;
    cut_words(w, v, v + 2, fmt("%s%sreturn ", way ? "{" : "{get{", fill));
    cut_words(w, a, e + 2, x);
    cut_words(w, z, z + 1, way ? ";}" : ";}}");
    return with_habits(w->s);
  }
  return 0;
}
static char *cases_when(Words *w) { /* switch(x){case "go" when n==2:F();break;default:G();break;}: {var case_=x;if(case_=="go"&&(n==2)){F();}else{G();}} */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), o = c + 1, z = sign(w, o, '{') ? closing(w, o, w->n) : w->n;
    if (z >= w->n) continue;
    bool whens = false, well = true, rest = false, first = true;
    for (int k = o + 1; k < z; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, z); continue; } whens |= same_word(w, k, "when"); }
    if (!whens) continue;
    char *x = free_name(w, "case_");
    Buf b = {0};
    put(&b, fmt("{var %s=%s;", x, part(w, i + 2, c)));
    for (int k = o + 1; k < z && well;) { /* its labels, and what stands behind them */
      Buf when = {0};
      put(&when, "");
      int labels = 0;
      bool all = false;
      while (k < z && (same_word(w, k, "case") || same_word(w, k, "default"))) {
        if (same_word(w, k, "default")) { all = true; if (!sign(w, k + 1, ':')) well = false; k += 2; continue; }
        int e = k + 1, g = 0;
        for (int d = 0; e < z; e++) { if (strchr("([{", w->w[e].k)) { e = closing(w, e, z); continue; } if (same_word(w, e, "when") && !g) g = e; if (sign(w, e, '?') && !sign(w, e + 1, '.')) d++; if (sign(w, e, ':') && d-- <= 0) break; }
        int v = g ? g : e;
        bool plain = v == k + 2 ? strchr("\"'0", w->w[k + 1].k) != 0 : (v == k + 4 && sign(w, k + 2, '.') && class_named(w, word_at(w, k + 1)) < 0) || (v == k + 3 && sign(w, k + 1, '-') && sign(w, k + 2, '0'));
        if (sign(w, k + 1, '"') && w->s[w->w[k + 1].from] == '$') plain = false;
        if (e >= z || !plain) { well = false; break; }
        bool ored = false;
        for (int q = g; g && q < e; q++) ored |= pair(w, q, "||") || sign(w, q, '?') || sign(w, q, '=');
        put(&when, fmt("%s%s==%s%s", labels++ ? "||" : "", x, part(w, k + 1, v), g ? fmt(ored ? "&&(%s)" : "&&%s", part(w, g + 1, e)) : ""));
        k = e + 1;
      }
      if (!well || (!labels && !all) || rest) { well = false; break; }
      if (labels > 1 && strstr(when.p, "out ")) well = false;
      int from = k, end = k;
      while (end < z && !same_word(w, end, "case") && !(same_word(w, end, "default") && sign(w, end + 1, ':'))) end = strchr("([{", w->w[end].k) ? closing(w, end, z) + 1 : end + 1;
      if (end <= from) { well = false; break; }
      int f1 = from, e1 = end;
      if (sign(w, from, '{') && closing(w, from, z) == end - 1) f1++, e1--;
      int last = last_statement(w, f1, e1), stop = e1;
      if (last < 0 || !(same_word(w, last, "break") || always_leaves(w, f1, e1) || never_through(w, f1, e1))) well = false;
      if (last >= 0 && same_word(w, last, "break")) stop = last;
      for (int m = f1; m < stop && well; m++) if (same_word(w, m, "break") && leaves_try(w, m, f1, stop)) well = false; /* it is a break of the switch */
      for (int m = f1; m < stop && well; m++) if (same_word(w, m, "goto")) well = false;
      char *body = stop > f1 ? part(w, f1, stop) : "";
      if (all) { rest = true; put(&b, fmt(first ? "{%s}" : "else{%s}", body)); }
      else put(&b, fmt("%sif(%s){%s}", first ? "" : "else ", when.p, body));
      first = false;
      k = end;
    }
    if (!well) continue;
    put(&b, "}");
    nhabits = 0;
    cut_words(w, i, z + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *with_of_call(Words *w) { /* Save(Find(2)! with{N="b"}): var from_=Find(2);Save(from_ with{N="b"}) */
  for (int i = 3; i + 2 < w->n; i++) {
    if (!same_word(w, i, "with") || !sign(w, i + 1, '{')) continue;
    int e = i;
    if (sign(w, e - 1, '!')) e--;
    if (!sign(w, e - 1, ')')) { if (e < i) { nhabits = 0; cut_words(w, e, i, " "); return with_habits(w->s); } continue; }
    int a = value_start(w, e), s = its_statement(w, i);
    if (a < 1 || s < 0 || same_word(w, a - 1, "new") || !before_plain(w, s, a) || in_words(w, s, (const char *const[]){"while", "for", "do", "else", "case", 0})) continue;
    char *x = free_name(w, "from_");
    bool bare = bare_place(w, s);
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, a, e)));
    cut_words(w, a, i, fmt("%s ", x));
    if (bare) cut_words(w, z, z, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *small_ones(Words *w) { /* string.Join(",",F(1),F(2)): of new string[]{F(1),F(2)}   flags.Any(q=>q): flags.Contains(true)   stack.toReversed().Reverse(): what is turned gets a name first */
  nhabits = 0;
  for (int i = 2, done = 0; i + 4 < w->n; i++) {
    if (i < done || !sign(w, i, 'a') || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n);
    if (same_word(w, i, "Join") && in_words(w, i - 2, (const char *const[]){"string", "String", 0})) {
      int m = next_comma(w, i + 2, c);
      if (m >= c || next_comma(w, m + 1, c) >= c) continue;
      char *T = 0;
      bool well = true;
      for (int a = m + 1; a < c && well; a = next_comma(w, a, c) + 1) { char *G = guess(w, a, next_comma(w, a, c)); if (!G || (T && !eq(no_ask(G), T)) || !(eq(no_ask(G), "string") || eq(no_ask(G), "int") || eq(no_ask(G), "double") || eq(no_ask(G), "bool") || eq(no_ask(G), "char"))) well = false; else T = fmt("%s", no_ask(G)); }
      if (!well || !T) continue;
      cut_words(w, m + 1, c, fmt("new %s[]{%s}", T, part(w, m + 1, c)));
      done = c;
      continue;
    }
    if (in_words(w, i, (const char *const[]){"Any", "All", 0}) && c == i + 6 && sign(w, i + 2, 'a') && pair(w, i + 3, "=>") && same_word(w, i + 5, word_at(w, i + 2))) {
      int a = value_start(w, i - 1);
      if (a < 1 || !plain_path(w, a, i - 1)) continue;
      if (same_word(w, i, "Any")) cut_words(w, i, c, "Contains(true");
      else cut_words(w, a, c + 1, fmt("(!%s.Contains(false))", part(w, a, i - 1)));
      done = c;
      continue;
    }
    if (same_word(w, i, "toReversed") && c == i + 2 && sign(w, c + 1, '.') && same_word(w, c + 2, "Reverse") && sign(w, c + 3, '(') && sign(w, c + 4, ')') && !nhabits) { /* var turned_=stack.toReversed();turned_.Reverse() */
      int a = value_start(w, i - 1), t = its_statement(w, i), v = t < 0 ? arrow_member(w, i) : 0;
      char *x = free_name(w, "turned_"), *had = a < 1 ? 0 : fmt("var %s=%s;", x, part(w, a, c + 1));
      if (t < 0 && v < 1) v = arrow_property(w, i);
      if (!had || !plain_path(w, a, i - 1)) continue;
      if (t >= 0) {
        if (!before_plain(w, t, a) || bare_place(w, t) || in_words(w, t, (const char *const[]){"while", "for", "do", "else", "case", 0})) continue;
        cut_words(w, t, t, had);
        cut_words(w, a, c + 1, x);
        return with_habits(w->s);
      }
      int z = find_sign(w, i, w->n, ';');
      if (v < 1 || z >= w->n) continue;
      bool way = sign(w, v - 1, ')');
      cut_words(w, v, v + 2, fmt("%s%sreturn ", way ? "{" : "{get{", had));
      cut_words(w, a, c + 1, x);
      cut_words(w, z, z + 1, way ? ";}" : ";}}");
      return with_habits(w->s);
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *flags_of_flags(Words *w) { /* enum Perm{Read=1,Write=2,All=Read|Write}: All=3 */
  for (int i = 0; i + 2 < w->n; i++) {
    if (!same_word(w, i, "enum") || !sign(w, i + 1, 'a')) continue;
    int o = i + 2;
    while (o < w->n && !sign(w, o, '{')) o++;
    int z = o < w->n ? closing(w, o, w->n) : w->n, n = 0;
    char *names[100];
    long long vals[100], next = 0;
    if (z >= w->n) continue;
    nhabits = 0;
    bool well = true;
    for (int a = o + 1; a < z && well && n < 100;) {
      int e = next_comma(w, a, z), k = a;
      while (sign(w, k, '[')) k = closing(w, k, z) + 1;
      if (!sign(w, k, 'a')) { well = false; break; }
      long long v = next;
      if (sign(w, k + 1, '=')) {
        bool named = false, minus = sign(w, k + 2, '-');
        v = 0;
        for (int q = k + 2 + minus; q < e && well; q++) { /* A|B|1<<3 */
          long long one = 0;
          if (sign(w, q, '0')) one = strtoll(word_at(w, q), 0, 0);
          else if (sign(w, q, 'a')) { int f = 0; if (same_word(w, q, word_at(w, i + 1)) && sign(w, q + 1, '.')) q += 2; while (f < n && !same_word(w, q, names[f])) f++; if (f == n) { well = false; break; } one = vals[f]; named = true; }
          else { well = false; break; }
          if (pair(w, q + 1, "<<") && sign(w, q + 3, '0')) { one <<= atoi(word_at(w, q + 3)); q += 3; }
          v |= one;
          if (q + 1 < e && !sign(w, q + 1, '|')) well = false;
          q++;
        }
        if (minus) v = -v;
        if (well && named) cut_words(w, k + 2, e, fmt("%lld", v));
      }
      names[n] = word_at(w, k);
      vals[n++] = v;
      next = v + 1;
      a = e + 1;
    }
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *bits_counted(Words *w) { /* BitOperations.PopCount(x): BitsOf.Count(x) */
  static const char *const has[] = {"PopCount", "TrailingZeroCount", "LeadingZeroCount", "Log2", "IsPow2", 0};
  bool some = false;
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "BitOperations") || of_it(w, i) || !sign(w, i + 1, '.') || !in_words(w, i + 2, has) || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n);
    char *G = guess(w, i + 4, c);
    bool small = G && (eq(no_ask(G), "uint") || eq(no_ask(G), "int"));
    if (!G && same_word(w, i + 2, "LeadingZeroCount")) continue;
    cut_words(w, i, i + 3, small && same_word(w, i + 2, "LeadingZeroCount") ? "BitsOf.LeadingZeroCountSmall" : small && same_word(w, i + 2, "TrailingZeroCount") ? "BitsOf.TrailingZeroCountSmall" : fmt("BitsOf.%s", word_at(w, i + 2)));
    some = true;
  }
  if (!some || word_in(w, 0, w->n, "BitsOf")) { return some ? with_habits(w->s) : 0; }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, "static class BitsOf{public static int PopCount(ulong x){int n=0;for(int i=0;i<64;i++){if(((x>>i)&1)==1)n++;}return n;}"
    "public static int TrailingZeroCount(ulong x){for(int i=0;i<64;i++){if(((x>>i)&1)==1)return i;}return 64;}public static int TrailingZeroCountSmall(ulong x){int n=TrailingZeroCount(x);return n>32?32:n;}"
    "public static int LeadingZeroCount(ulong x){for(int i=0;i<64;i++){if(((x>>(63-i))&1)==1)return i;}return 64;}public static int LeadingZeroCountSmall(ulong x){return LeadingZeroCount(x)-32;}"
    "public static int Log2(ulong x){return x==0?0:63-LeadingZeroCount(x);}public static bool IsPow2(ulong x){return PopCount(x)==1;}}\n");
  return with_habits(w->s);
}
static char *many_pairs(Words *w) { /* Desk(params (string,int)[] r), new Desk(("a",1),("b",2)): new Desk(new (string,int)[]{("a",1),("b",2)}) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) {
    int p = f[g].o + 1, at = 0, same = 0;
    while (p < f[g].c && !same_word(w, p, "params")) { p = comma_between(w, p, f[g].c) + 1; at++; }
    if (p >= f[g].c || !sign(w, p + 1, '(')) continue;
    for (int q = 0; q < n; q++) same += same_word(w, f[q].name, word_at(w, f[g].name)) && (f[q].type == f[q].name) == (f[g].type == f[g].name);
    int e = closing(w, p + 1, f[g].c);
    if (same != 1 || !sign(w, e + 1, '[') || !sign(w, e + 2, ']') || !sign(w, e + 3, 'a')) continue;
    char *T = part(w, p + 1, e + 3);
    bool maker = f[g].type == f[g].name, well = true;
    nhabits = 0;
    cut_words(w, p, p + 1, "");
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (maker && same_word(w, k, "base") && sign(w, k + 1, '(')) well = false;
      if (!same_word(w, k, word_at(w, f[g].name)) || k == f[g].name || !sign(w, k + 1, '(') || same_word(w, k - 1, "new") != maker) continue;
      int c = closing(w, k + 1, w->n), a = k + 2, q = 0;
      while (a < c && q < at) { a = next_comma(w, a, c) + 1; q++; }
      if (a >= c) { if (q < at && c > k + 2 && at > q + 1) { well = false; break; } cut_words(w, c, c, fmt("%snew %s{}", c > k + 2 ? "," : "", T)); continue; }
      if (!sign(w, a, '(') && next_comma(w, a, c) >= c) { char *G = guess(w, a, c); if (sign(w, a, 'a') && (!G || G[strlen(G) - 1] == ']')) continue; }
      cut_words(w, a, c, fmt("new %s{%s}", T, part(w, a, c)));
    }
    if (!well) continue;
    return with_habits(w->s);
  }
  return 0;
}
static char *set_without(Words *w) { /* seen.RemoveWhere(c=>c.Y==y); of a HashSet: foreach(var gone_ in seen.Where(c=>c.Y==y).ToList())seen.Remove(gone_); */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "RemoveWhere") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n);
    if (a < 1 || !sign(w, c + 1, ';') || !place_path(w, a, i - 1) || !(strchr("{};)", w->w[a - 1].k) || same_word(w, a - 1, "else"))) continue;
    char *T = guess(w, a, i - 1), *x = free_name(w, "gone_"), *X = part(w, a, i - 1);
    if (!T || !(has_front(no_ask(T), "HashSet<") || has_front(no_ask(T), "SortedSet<"))) continue;
    nhabits = 0;
    cut_words(w, a, c + 2, fmt("foreach(var %s in %s.Where(%s).ToList()){%s.Remove(%s);}", x, X, part(w, i + 2, c), X, x));
    return with_habits(w->s);
  }
  return 0;
}
static char *no_locks(Words *w) { /* lock(gate){n++;} in a program that does one thing at a time: {n++;}, and nobody needs readonly object gate=new(); */
  static const char *const several[] = {"Thread", "ThreadPool", "Parallel", "Task", "ValueTask", "Timer", "async", "await", "AsParallel", "BackgroundWorker", "SemaphoreSlim", "Monitor", "Mutex", "Channel", "HttpClient", "FileSystemWatcher", "ConcurrentQueue", "CancelKeyPress", "ProcessExit", 0};
  bool any = false;
  for (int i = 0; i + 1 < w->n; i++) { if (in_words(w, i, several)) return 0; any |= same_word(w, i, "lock") && sign(w, i + 1, '(') && !of_it(w, i) && !sign(w, i - 1, 'a'); }
  if (!any) return 0;
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "lock") || !sign(w, i + 1, '(') || of_it(w, i) || !strchr("{};):", w->w[i - 1].k)) continue;
    int c = closing(w, i + 1, w->n);
    if (c >= w->n || !plain_path(w, i + 2, c)) return 0;
    char *G = word_at(w, c - 1);
    cut_words(w, i, c + 1, "");
    for (int k = 1; k + 2 < w->n; k++) { /* what is only there to be locked goes */
      if (!same_word(w, k, G) || !(in_words(w, k - 1, (const char *const[]){"object", "Lock", 0}) || (same_word(w, k - 1, "var") && same_word(w, k + 2, "new") && in_words(w, k + 3, (const char *const[]){"object", "Lock", 0}))) || !(sign(w, k + 1, '=') || sign(w, k + 1, ';'))) continue;
      bool other = false;
      for (int q = 1; q < w->n && !other; q++) if (same_word(w, q, G) && q != k) { int o = q; while (o > 1 && (sign(w, o - 1, '.') || (sign(w, o, '.') && sign(w, o - 1, 'a')))) o--; other = !(sign(w, o - 1, '(') && same_word(w, o - 2, "lock") && sign(w, q + 1, ')')); }
      int e = find_sign(w, k, w->n, ';'), h = header_start(w, k);
      if (other || e >= w->n) continue;
      bool cut = false;
      for (int q = 0; q < nhabits; q++) cut |= habits_[q].from == w->w[h].from;
      if (!cut) cut_words(w, h, e + 1, "");
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *maybe_number(Words *w, int a, int b) { /* double? is double, what is no such number is 0 */
  char *T = b > a ? guess(w, a, b) : 0;
  size_t n = T ? strlen(T) : 0;
  if (n < 2 || T[n - 1] != '?') return 0;
  T = no_ask(T);
  return number_rank(T) ? T : 0;
}
static bool asked_before(Words *w, int from, int to, int a, int b) { /* did the program look already whether the path at a is there? */
  for (int k = from; k + (b - a) + 1 < to; k++) {
    int m = 0;
    while (m < b - a && same_word(w, k + m, word_at(w, a + m))) m++;
    if (m < b - a || (sign(w, k - 1, '.') && k > 0)) continue;
    int z = k + m;
    if (!(((pair(w, z, "!=") || pair(w, z, "==")) && same_word(w, z + 2, "null")) || same_word(w, z, "is") || (sign(w, z, '.') && same_word(w, z + 1, "HasValue")))) continue;
    int o = opens_at(w, k), s = its_statement(w, k);
    if (closing(w, o, w->n) > to) { if (!sign(w, o, '{') || s < 0 || statement_end(w, s, w->n) > to) return true; continue; } /* in what stands around it */
    if (s < 0 || !in_words(w, s, (const char *const[]){"if", "while", 0})) continue;
    if (statement_end(w, s, w->n) > to) return true;
    for (int q = closing(w, s + 1, w->n), e = statement_end(w, s, w->n); q < e; q++) if (in_words(w, q, (const char *const[]){"return", "throw", "continue", "break", 0})) return true;
  }
  return false;
}
static char *form_of_, *form_none_; /* {d/2:0.0} where d may be null: {(d==null?"":$"{d/2:0.0}")} */
static char *empty_numbers_in(Words *w, int from, int to) { /* double?[] xs: xs.Max() is the greatest of those that are there. best*2 of a double? best: (best==null?null:best*2) */
  for (int i = from > 2 ? from : 2; i + 1 < to; i++) {
    if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"Max", "Min", "Sum", "Average", 0}) || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i), c = closing(w, i + 2, w->n);
    if (a < 0 || c >= w->n || next_comma(w, i + 3, c) < c) continue;
    char *T = guess(w, a, i), *E = T ? each_of(no_ask(T)) : 0;
    if (c > i + 3) { if (!sign(w, i + 3, 'a') || !pair(w, i + 4, "=>") || sign(w, i + 6, '{')) continue; E = lambda_gives(w, i + 3, c); }
    size_t n = E ? strlen(E) : 0;
    if (n < 2 || E[n - 1] != '?' || !number_rank(E = no_ask(E)) || eq(E, "decimal") || eq(E, "BigInteger")) continue;
    nhabits = 0;
    cut_words(w, a, c + 1, fmt("EmptyNumbers.%sOf%c%s(%s%s.ToList())", word_at(w, i + 1), toupper((unsigned char)*E), E + 1, part(w, a, i), c > i + 3 ? fmt(".Select(%s)", part(w, i + 3, c)) : ""));
    return with_habits(w->s);
  }
  for (int i = from > 1 ? from : 1; i < to; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || in_words(w, i, (const char *const[]){"return", "in", "new", "case", "is", "null", 0})) continue;
    int e = value_end(w, i, w->n), s = i, z = e;
    if (e <= i || !plain_path(w, i, e)) continue;
#define TIES(at_, set_) (strchr(set_, w->w[at_].k) && !sign(w, (at_) + 1, '=') && !sign(w, (at_) + 1, w->w[at_].k) && !sign(w, (at_) - 1, w->w[at_].k))
    bool less = strchr("<>", w->w[e].k) && !sign(w, e + 1, w->w[e].k), more = strchr("<>", w->w[i - 1].k) && !sign(w, i - 2, w->w[i - 1].k) && !sign(w, i - 2, '='), more_ = sign(w, i - 1, '=') && strchr("<>", w->w[i - 2].k);
    if (!(TIES(e, "*/%+-") || TIES(i - 1, "*/%+-") || less || more || more_)) { i = e - 1; continue; }
    if (!maybe_number(w, i, e)) { i = e - 1; continue; }
    bool well = true;
  more_ties:
    for (int turn = 0; turn < 2 && well; turn++) { /* (x+y)*2 is one of them: all of it is null with x */
      const char *set = turn ? "*/%+-" : "*/%";
      int s_ = s;
      while (s > 1 && TIES(s - 1, set) && (strchr("a0)]", w->w[s - 2].k))) { int y = value_start(w, s - 1); if (y < 1) { well = false; break; } char *T = guess(w, y, s - 1); if (!T || !number_rank(no_ask(T))) { if (!turn) well = false; break; } s = y; }
      if (turn && s > 1 && strchr("+-", w->w[s - 1].k) && strchr("a0)]\"'", w->w[s - 2].k)) { s = s_; break; } /* "n"+a+1: it is a text from the left on */
      while (well && z < w->n && TIES(z, set)) { int y = sign(w, z + 1, '(') ? closing(w, z + 1, w->n) + 1 : value_end(w, z + 1, w->n); if (y <= z + 1) { well = false; break; } char *T = guess(w, z + 1, y); if (!T || !number_rank(no_ask(T))) { if (!turn) well = false; break; } z = y; }
    }
    if (well && s > 2 && (s < i || z > e) && sign(w, s - 1, '(') && sign(w, z, ')') && !sign(w, s - 2, 'a') && !strchr(")>", w->w[s - 2].k) && (TIES(z + 1, "*/%+-") || TIES(s - 2, "*/%+-"))) { s--; z++; goto more_ties; }
    bool ties = s < i || z > e;
#undef TIES
    if (!ties && well && (less || more || more_)) { /* a>b where a is not there: false */
      int o = less ? e : i - 1 - more_, l = less ? i : value_start(w, o), y = less ? value_end(w, e + 1 + sign(w, e + 1, '='), w->n) : e, g_ = in_function(w, i);
      char *A = l > 0 ? guess(w, l, o) : 0, *B = guess(w, o + 1 + sign(w, o + 1, '='), y), *x = part(w, i, e);
      if (l < 1 || !A || !B || !number_rank(no_ask(A)) || !number_rank(no_ask(B)) || asked_before(w, g_ > 0 ? g_ : header_start(w, i), i, i, e) || strchr("*/%+-", w->w[l - 1].k) || strchr("*/%+-", w->w[y].k)) { i = e - 1; continue; }
      nhabits = 0;
      cut_words(w, l, y, fmt("(%s!=null&&%s)", x, part(w, l, y)));
      return with_habits(w->s);
    }
    int g = in_function(w, i);
    if (g < 0) g = header_start(w, i);
    if (!well || (s == i && z == e) || g < 0 || (sign(w, s - 1, ':') && same_word(w, s - 2, "null"))) { i = e - 1; continue; }
    Buf none = {0};
    int many = 0;
    put(&none, "");
    for (int k = s; k < z; k++) {
      if (!sign(w, k, 'a') || of_it(w, k)) continue;
      int y = value_end(w, k, z);
      if (y <= k || !plain_path(w, k, y)) continue;
      if (maybe_number(w, k, y)) { if (asked_before(w, g, i, k, y)) well = false; char *one = fmt("%s==null", part(w, k, y)); if (!strstr(none.p, one)) put(&none, fmt("%s%s", many++ ? "||" : "", one)); }
      k = y - 1;
    }
    if (!well || !many) { i = e - 1; continue; }
    nhabits = 0;
    int l = s, r = z; /* what is shown is a text, and nothing where there is none: $"{y+1}"  Console.WriteLine(y+1)  "["+(y+1) */
    while (l > 1 && sign(w, l - 1, '(') && sign(w, r, ')') && !sign(w, l - 2, 'a')) l--, r++;
    bool shown = (l < from || (l == from && r == to) || (l > 2 && sign(w, l - 1, '(') && sign(w, r, ')') && in_words(w, l - 2, (const char *const[]){"WriteLine", "Write", 0})));
    if ((l < from || (l == from && r == to)) && strchr(hole_form_, ':')) { form_of_ = fmt("{%s%s}", part(w, from, to), hole_form_); form_none_ = none.p; nhabits = 0; return 0; }
    if (l < s && sign(w, r, '.') && same_word(w, r + 1, "ToString") && sign(w, r + 2, '(')) { int y = closing(w, r + 2, w->n); cut_words(w, l, y + 1, fmt("(%s?\"\":(%s)%s)", none.p, part(w, s, z), part(w, r, y + 1))); return with_habits(w->s); }
    bool held = l < s || (sign(w, s, '(') && closing(w, s, w->n) == z - 1);
    if (!shown && (held || strchr(",;", w->w[r].k))) shown = (sign(w, l - 1, '+') && sign(w, l - 2, '"')) || (held && sign(w, r, '+') && sign(w, r + 1, '"'));
    cut_words(w, s, z, fmt(shown ? "(%s?\"\":(%s).ToString())" : "(%s?null:%s)", none.p, part(w, s, z)));
    return with_habits(w->s);
  }
  return 0;
}
static char *empty_shown_in(Words *w, int from, int to) { /* {d:0.00} of a double? d */
  if (!strchr(hole_form_, ':') || !plain_path(w, from, to) || !maybe_number(w, from, to)) return 0;
  int g = in_function(w, from);
  if (asked_before(w, g > 0 ? g : header_start(w, from), from, from, to)) return 0;
  form_of_ = fmt("{%s%s}", part(w, from, to), hole_form_);
  form_none_ = fmt("%s==null", part(w, from, to));
  return 0;
}
static char *empty_numbers(Words *w) {
  for (int i = 1; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$') {
    form_of_ = 0;
    char *now = in_holes(w, i, empty_numbers_in);
    if (!now && !form_of_) in_holes(w, i, empty_shown_in);
    char *t = word_at(w, i), *hit;
    if (now) return now;
    if (!form_of_ || !(hit = strstr(t, form_of_)) || strpbrk(form_of_, "\"\\")) continue;
    int cut = -1, at = (int)(hit - t), e = hole_end(t, at, &cut);
    if (e < 0 || t[cut] != ':') continue;
    nhabits = 0;
    cut_words(w, i, i + 1, fmt("%s{(%s?\"\":$\"%s\")}%s", slice(t, 0, at), form_none_, form_of_, t + e + 1));
    return with_habits(w->s);
  }
  char *now = empty_numbers_in(w, 1, w->n);
  if (now) return now;
  for (char *at = w->s; (at = strstr(at, "EmptyNumbers.")); ) { /* what is asked for is written once */
    at += 13;
    int n = 0;
    while (name_sign(at[n])) n++;
    char *F = slice(at, 0, n), *of = strstr(F, "Of"), *E, *does;
    if (!of || strstr(w->s, fmt(" %s(List<", F))) continue;
    E = fmt("%c%s", tolower((unsigned char)of[2]), of + 3);
    if (has_front(F, "Sum")) does = fmt("static %s %s(List<%s?> xs){%s all=0;foreach(%s? x in xs){if(x!=null)all+=x.Value;}return all;}", E, F, E, E, E);
    else if (has_front(F, "Average")) does = fmt("static double? %s(List<%s?> xs){double all=0;int n=0;foreach(%s? x in xs){if(x!=null){all+=(double)x.Value;n++;}}if(n==0)return null;return all/n;}", F, E, E);
    else does = fmt("static %s? %s(List<%s?> xs){%s? best=null;foreach(%s? x in xs){if(x!=null&&(best==null||x.Value%cbest.Value))best=x;}return best;}", E, F, E, E, E, has_front(F, "Max") ? '>' : '<');
    int k = class_named(w, "EmptyNumbers");
    if (k < 0) return fmt("%s\nstatic class EmptyNumbers{public %s}\n", w->s, does);
    nhabits = 0;
    cut_words(w, k + 2, k + 2, fmt("public %s", does));
    return with_habits(w->s);
  }
  return 0;
}
static char *no_empty_round(Words *w) { /* new Row(){Of=new Dictionary<string,int>()}: new Row{...} */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(') || !sign(w, i + 3, ')') || !sign(w, i + 4, '{') || !sign(w, i + 5, 'a') || !sign(w, i + 6, '=') || class_named(w, word_at(w, i + 1)) < 0) continue;
    int c = closing(w, i + 4, w->n);
    bool table = false;
    for (int k = i + 5; k + 1 < c && c < w->n; k++) table |= same_word(w, k, "new") && same_word(w, k + 1, "Dictionary");
    if (table) cut_words(w, i + 2, i + 4, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *throws_in_way(Words *w) { /* F(_=>throw new X("no")): F(_=>{throw new X("no");}). what a function of the class is stays as it is, and so does an arm of a switch */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "throw") || !pair(w, i - 2, "=>")) continue;
    int b = i - 3, o = opens_at(w, i - 1), z = i;
    if (sign(w, b, ')')) b = opens_at(w, b - 1);
    if (b < 1 || !(sign(w, b, '(') || sign(w, b, 'a')) || !strchr("(,=", w->w[b - 1].k)) continue;
    if (sign(w, b - 1, '=') ? sign(w, b, 'a') && !sign(w, b - 2, 'a') : !sign(w, o, '(')) continue; /* {A=>1,_=>throw ..} is a switch */
    while (z < w->n && !strchr(",;)}", w->w[z].k)) z = strchr("([{", w->w[z].k) ? closing(w, z, w->n) + 1 : z + 1;
    if (z >= w->n) continue;
    cut_words(w, i, z, fmt("{%s;}", part(w, i, z)));
    i = z;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *told_first(Words *w) { /* v=f.Trim() switch{"a"=>1,var o=>throw new X(o)}: var asked_=f.Trim();v=asked_ switch{...,_=>throw new X(asked_)} */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || of_it(w, i)) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i), arm = -1;
    if (c >= w->n || a < 1) continue;
    for (int k = i + 2; k + 5 < c; k = next_comma(w, k, c) + 1) if (same_word(w, k, "var") && sign(w, k + 1, 'a') && pair(w, k + 2, "=>") && same_word(w, k + 4, "throw")) arm = k;
    if (arm < 0) continue;
    if (plain_path(w, a, i)) {
      nhabits = 0;
      cut_words(w, arm, next_comma(w, arm, c), fmt("_=>%s", named_anew(part(w, arm + 4, next_comma(w, arm, c)), word_at(w, arm + 1), part(w, a, i))));
      return with_habits(w->s);
    }
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "case", "using", "lock", "if", 0}) || same_word(w, s - 1, "else") || !before_plain(w, s, a)) continue;
    char *v = free_name(w, "asked_");
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", v, part(w, a, i)));
    cut_words(w, a, i, fmt("%s ", v));
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *writes_out(Words *w) { /* void Print(TextWriter o){o.WriteLine(1);}  Print(Console.Out): void Print(){Console.WriteLine(1);}  Print() */
  static Thrower f[400];
  if (anywhere(w, 0, w->n, "StringWriter") || anywhere(w, 0, w->n, "StreamWriter")) return 0;
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) for (int p = f[g].o + 1, at = 0; p < f[g].c; p = comma_between(w, p, f[g].c) + 1, at++) {
    int pe = comma_between(w, p, f[g].c);
    if (!same_word(w, p, "TextWriter") || pe != p + 2 || f[g].type == f[g].name) continue;
    char *F = word_at(w, f[g].name), *o = word_at(w, p + 1), *to = 0;
    bool well = true;
    int same = 0;
    for (int q = 0; q < n; q++) same += same_word(w, f[q].name, F);
    if (same != 1) continue;
    nhabits = 0;
    for (int k = 1; k + 1 < w->n && well; k++) { /* what everybody gives */
      if (!same_word(w, k, F) || k == f[g].name) continue;
      if (!sign(w, k + 1, '(')) { well = false; break; }
      int c = closing(w, k + 1, w->n), a = k + 2;
      for (int q = 0; q < at && a < c; q++) a = next_comma(w, a, c) + 1;
      int e = next_comma(w, a, c);
      if (k > f[g].open && k < f[g].end && e == a + 1 && same_word(w, a, o)) {}
      else if (e != a + 3 || !same_word(w, a, "Console") || !(same_word(w, a + 2, "Out") || same_word(w, a + 2, "Error")) || (to && !eq(to, word_at(w, a + 2)))) { well = false; break; }
      else to = word_at(w, a + 2);
      if (at) cut_words(w, a - 1, e, ""); else cut_words(w, a, e + sign(w, e, ','), "");
    }
    if (!well || !to) continue;
    for (int k = f[g].open; k < f[g].end; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("{%s", o))) well = false;
      if (!same_word(w, k, o) || of_it(w, k)) continue;
      bool cut = false;
      for (int q = 0; q < nhabits; q++) cut |= habits_[q].from <= w->w[k].from && habits_[q].to >= w->w[k].to;
      if (cut) continue;
      if (!sign(w, k + 1, '.') || !in_words(w, k + 2, (const char *const[]){"Write", "WriteLine", 0})) { well = false; break; }
      cut_words(w, k, k + 1, eq(to, "Out") ? "Console" : "Console.Error");
    }
    if (!well) continue;
    if (at) cut_words(w, p - 1, pe, ""); else cut_words(w, p, pe + sign(w, pe, ','), "");
    return with_habits(w->s);
  }
  return 0;
}
static char *append_part(Words *w) { /* sb.Append(text,2,5): sb.Append(text.Substring(2,5)) */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) {
    if (same_word(w, i, "new") && same_word(w, i + 1, "string") && sign(w, i + 2, '(')) { /* new string(cs,1,2) */
      int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c), k = m < c ? next_comma(w, m + 1, c) : c;
      if (k < c && plain_path(w, i + 3, m)) { cut_words(w, i + 3, c, fmt("%s.Skip(%s).Take(%s).ToArray()", part(w, i + 3, m), part(w, m + 1, k), part(w, k + 1, c))); i = c; }
      continue;
    }
    if (!same_word(w, i, "Append") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), k = m < c ? next_comma(w, m + 1, c) : c;
    if (c >= w->n || k >= c || next_comma(w, k + 1, c) < c) continue;
    char *T = guess(w, i + 2, m), *x = part(w, i + 2, m);
    if (!T) continue;
    if (eq(no_ask(T), "string")) cut_words(w, i + 2, c, fmt(plain_path(w, i + 2, m) ? "%s.Substring(%s,%s)" : "(%s).Substring(%s,%s)", x, part(w, m + 1, k), part(w, k + 1, c)));
    else if (eq(no_ask(T), "char[]")) cut_words(w, i + 2, c, fmt("new string(%s.Skip(%s).Take(%s).ToArray())", x, part(w, m + 1, k), part(w, k + 1, c)));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
/* what the library of C# throws where a catch gets it: users[id] without that key, xs[9], xs.First() of nothing, stack.Pop(). a function says it with throw: Reached.AtDictionaryStringInt(users,id) */
enum { R_KEY = 1, R_ARRAY = 2, R_LIST = 4, R_NONE = 8, R_SURE = 16, R_TWICE = 32 };
static char *added_in(Words *w, int from, int to);
static int reads_mask_;
static char *reached_[64], *reached_does_[64];
static int nreached_;
static char *reached(char *name, char *does) {
  for (int k = 0; k < nreached_; k++) if (eq(reached_[k], name)) return name;
  if (nreached_ == 64) return 0;
  reached_[nreached_] = name;
  reached_does_[nreached_++] = does;
  return name;
}
static bool same_run(Words *w, int a, int n, int k) { for (int m = 0; m < n; m++) if (!same_word(w, k + m, word_at(w, a + m))) return false; return !of_it(w, k); }
static bool sure_there(Words *w, int a, int o, int c, int kind) { /* was it looked at before? for(int i=0;i<xs.Length;i++)xs[i]  if(m.ContainsKey(k))m[k]  while(q.Count>0)q.Pop() */
  int g = in_function(w, a), n = o - a;
  if (g < 0) g = header_start(w, a);
  for (int k = a - 1; k > g; k--) {
    if (!same_run(w, a, n, k) || !sign(w, k + n, '.') && !(kind == R_KEY && sign(w, k + n, '['))) continue;
    int at = k + n, p = opens_at(w, k);
    bool around = sign(w, p, '(') && (closing(w, p, w->n) > a || (in_words(w, p - 1, (const char *const[]){"if", "while", "for", "foreach", 0}) && statement_end(w, p - 1, w->n) > a));
    if (kind == R_KEY) {
      if (sign(w, at, '[')) { int z = closing(w, at, w->n); if (z - at == c - o && same_run(w, o + 1, c - o - 1, at + 1) && sign(w, z + 1, '=') && !sign(w, z + 2, '=')) return true; continue; }
      if (in_words(w, at + 1, (const char *const[]){"ContainsKey", "TryAdd", "Add", 0}) && sign(w, at + 2, '(') && same_run(w, o + 1, c - o - 1, at + 3)) return true;
      if (same_word(w, at + 1, "Keys") && around && c == o + 2 && anywhere(w, p, k, word_at(w, o + 1))) return true;
      continue;
    }
    if (!in_words(w, at + 1, (const char *const[]){"Length", "Count", "Any", 0})) continue;
    if (around && in_words(w, p - 1, (const char *const[]){"for", 0})) { if (sign(w, k - 1, '=')) continue; return true; } /* i<=xs.Length goes one too far */
    if (around && kind == R_NONE) return true;
    if (!(reads_mask_ & R_SURE)) return true;
  }
  return false;
}
static char *read_in(Words *w, int from, int to) {
  for (int i = from > 1 ? from : 1; i < to; i++) {
    if (sign(w, i, '[')) {
      int c = closing(w, i, w->n), a, e;
      if (c >= w->n || c == i + 1 || !strchr("a)]\"", w->w[i - 1].k) || in_words(w, i - 1, (const char *const[]){"return", "in", "is", "case", "new", "when", "and", "or", 0}) || next_comma(w, i + 1, c) < c || sign(w, i + 1, '^') || (a = value_start(w, i)) < 1 || same_word(w, a - 1, "new")) continue;
      bool cut = false;
      for (int k = i + 1; k < c; k++) cut |= pair(w, k, "..");
      if (cut || in_words(w, a - 1, (const char *const[]){"ref", "out", 0}) || pair(w, a - 2, "++") || pair(w, a - 2, "--")) continue;
      e = value_end(w, a, w->n);
      if (e < c + 1) e = c + 1;
      if (e < w->n && ((sign(w, e, '=') && !strchr("=>", w->w[e + 1].k)) || pair(w, e, "++") || pair(w, e, "--") || (strchr("+-*/%|&^", w->w[e].k) && sign(w, e + 1, '=')) || (pair(w, e, "??") && sign(w, e + 2, '=')) || (pair(w, e, "<<") && sign(w, e + 2, '=')) || (pair(w, e, ">>") && sign(w, e + 2, '=')))) continue;
      char *T = guess(w, a, i), *K, *V;
      if (!T) continue;
      T = no_ask(T);
      size_t n = strlen(T);
      if (a_map(T)) {
        if (!(reads_mask_ & R_KEY) || sure_there(w, a, i, c, R_KEY)) continue;
        K = type_arg(T, 0), V = type_arg(T, 1);
        char *name = reached(fmt("At%s", type_name_of(T)), fmt("public static %s At%s(%s m,%s k){if(!m.ContainsKey(k))throw new KeyNotFoundException($\"The given key '{k}' was not present in the dictionary.\");return m[k];}", V, type_name_of(T), T, K));
        if (!name || !K || !V) continue;
        nhabits = 0;
        cut_words(w, a, c + 1, fmt("Reached.%s(%s,%s)", name, part(w, a, i), part(w, i + 1, c)));
        return with_habits(w->s);
      }
      bool list = has_front(T, "List<") || has_front(T, "IList<") || has_front(T, "IReadOnlyList<"), array = eq(T, "string") || (n > 2 && eq(T + n - 2, "[]"));
      if (!(list || array) || !(reads_mask_ & (list ? R_LIST : R_ARRAY)) || sure_there(w, a, i, c, R_ARRAY)) continue;
      char *I = guess(w, i + 1, c), *E = eq(T, "string") ? "char" : each_of(T), *name;
      if (!I || !E || !(eq(I, "int") || eq(I, "long") || eq(I, "char") || eq(I, "byte"))) continue;
      name = reached(fmt("At%s", type_name_of(T)), fmt("public static %s At%s(%s a,int i){if(i<0||i>=a.%s)throw new %s;return a[i];}", E, type_name_of(T), T, list ? "Count" : "Length", list ? "ArgumentOutOfRangeException(\"Index was out of range. Must be non-negative and less than the size of the collection. (Parameter 'index')\")" : "IndexOutOfRangeException(\"Index was outside the bounds of the array.\")"));
      if (!name) continue;
      nhabits = 0;
      cut_words(w, a, c + 1, fmt("Reached.%s(%s,%s)", name, part(w, a, i), part(w, i + 1, c)));
      return with_habits(w->s);
    }
    if (!(reads_mask_ & R_NONE) || !sign(w, i, '.') || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    bool takes = in_words(w, i + 1, (const char *const[]){"Pop", "Dequeue", "Peek", 0}), asks = in_words(w, i + 1, (const char *const[]){"First", "Last", "Max", "Min", "Average", 0});
    if (!takes && !asks) continue;
    int c = closing(w, i + 2, w->n), a = value_start(w, i);
    if (c >= w->n || a < 1 || (takes && c > i + 3) || next_comma(w, i + 3, c) < c) continue;
    if (same_word(w, a - 1, "new")) a--;
    char *T = guess(w, a, i), *E = T ? each_of(T = no_ask(T)) : 0, *W = word_at(w, i + 1), *name, *X = part(w, a, i);
    if (!T || !E || eq(T, "string") || sure_there(w, a, i, i, R_NONE)) continue;
    nhabits = 0;
    if (takes) {
      bool stack = has_front(T, "Stack<");
      if (!stack && !has_front(T, "Queue<")) continue;
      name = reached(fmt("%s%s", W, type_name_of(T)), fmt("public static %s %s%s(%s a){if(a.Count==0)throw new InvalidOperationException(\"%s empty.\");return a.%s();}", E, W, type_name_of(T), T, stack ? "Stack" : "Queue", W));
      if (!name) continue;
      cut_words(w, a, c + 1, fmt("Reached.%s(%s)", name, X));
      return with_habits(w->s);
    }
    bool way = c > i + 3, end = in_words(w, i + 1, (const char *const[]){"First", "Last", 0});
    if (way && (!sign(w, i + 3, 'a') || !pair(w, i + 4, "=>") || sign(w, i + 6, '{'))) continue;
    if (way && !end) E = lambda_gives(w, i + 3, c);
    if (!E || E[strlen(E) - 1] == '?' || strchr(E, '(') || (!end && !number_rank(E))) continue;
    name = reached(fmt("%s%s%s", W, way && end ? "That" : "Of", type_name_of(E)), fmt("public static %s %s%s%s(List<%s> a){if(a.Count==0)throw new InvalidOperationException(\"Sequence contains no %s\");return a%s;}", eq(W, "Average") && !eq(E, "decimal") ? "double" : E, W, way && end ? "That" : "Of", type_name_of(E), E, way && end ? "matching element" : "elements", eq(W, "First") ? "[0]" : eq(W, "Last") ? "[a.Count-1]" : fmt(".%s()", W)));
    if (!name) continue;
    cut_words(w, a, c + 1, fmt("Reached.%s(%s%s.ToList())", name, X, way ? fmt(".%s(%s)", end ? "Where" : "Select", part(w, i + 3, c)) : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *read_once(Words *w) {
  static Thrower f[400];
  static int in[400];
  int n = functions_of(w, f, 400);
  int *tried = calloc((size_t)w->n + 1, sizeof(int));
  if (!n || !tried) return 0;
  memset(in, 0, sizeof in);
  static const struct { char *name; int gets; } kinds[] = {{"Exception", 15 | R_TWICE}, {"SystemException", 15 | R_TWICE}, {"KeyNotFoundException", R_KEY | R_SURE}, {"IndexOutOfRangeException", R_ARRAY | R_SURE}, {"ArgumentOutOfRangeException", R_LIST | R_SURE}, {"ArgumentException", R_LIST | R_TWICE}, {"InvalidOperationException", R_NONE}};
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{')) {
    int z = closing(w, i + 1, w->n), k = z + 1, gets = 0;
    while (same_word(w, k, "catch")) {
      int o = k + 1;
      if (!sign(w, o, '(')) gets |= 15 | R_TWICE;
      else for (int q = 0; q < 7; q++) if (same_word(w, o + 1, kinds[q].name)) gets |= kinds[q].gets;
      if (sign(w, o + 2, 'a') && has_front(word_at(w, o + 2), "passing")) gets = 0; /* a finally that is written out: nothing stops there */
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1;
      k = closing(w, o, w->n) + 1;
    }
    for (int x = i; x < z; x++) tried[x] |= gets;
  }
  for (int k = 0; k < n; k++) { char *C = class_around(w, f[k].name); if (C && eq(C, "Reached")) in[k] = -1; }
  for (bool more = true; more;) {
    more = false;
    for (int i = 0; i < w->n; i++) {
      if (!tried[i] || !(sign(w, i, 'a') || (sign(w, i, '"') && w->s[w->w[i].from] == '$'))) continue;
      for (int k = 0; k < n; k++) {
        if (in[k] < 0 || (in[k] | tried[i]) == in[k] || f[k].name == i || !(sign(w, i, 'a') ? same_word(w, i, word_at(w, f[k].name)) : strstr(word_at(w, i), fmt("%s(", word_at(w, f[k].name))) != 0)) continue;
        in[k] |= tried[i];
        more = true;
        for (int x = f[k].open; x < f[k].end; x++) tried[x] |= in[k];
      }
    }
  }
  char *now = 0;
  for (int i = 1; i < w->n && !now; i++) {
    if (!tried[i]) continue;
    reads_mask_ = tried[i];
    if (sign(w, i, '"')) { if (w->s[w->w[i].from] == '$') now = in_holes(w, i, read_in); }
    else if (sign(w, i, '.') && same_word(w, i + 1, "Add")) { if (reads_mask_ & R_TWICE) now = added_in(w, i, i + 1); }
    else if (sign(w, i, '[') || sign(w, i, '.')) now = read_in(w, i, i + 1);
  }
  free(tried);
  return now;
}
static char *reads_throw(Words *all) {
  if (own_exception(all, "KeyNotFoundException") || own_exception(all, "IndexOutOfRangeException")) return 0;
  Words two = *all;
  char *now, *t = 0;
  for (int round = 0; round < 200 && (now = read_once(&two)); round++) { t = now; two = words_of(now); }
  if (!t) return 0;
  int at = class_named(&two, "Reached");
  Buf b = {0};
  put(&b, "");
  for (int k = 0; k < nreached_; k++) if (strstr(t, fmt("Reached.%s(", reached_[k])) && !strstr(t, fmt(" %s(", reached_[k]))) put(&b, reached_does_[k]);
  if (!*b.p) return t;
  if (at < 0) return fmt("%s\nstatic class Reached{%s}\n", t, b.p);
  nhabits = 0;
  cut_words(&two, at + 2, at + 2, b.p);
  return with_habits(two.s);
}
/* (l,r) switch{(N a,N b)=>F(a,b),(N{V:0},var x) or (var x,N{V:0})=>x,_=>...}: a function of its own, that asks for one after the other */
static char *whole_gives(Words *w, Thrower *f, int n, int a, int c) { /* the type of the value from a to c. it is what a function gives, also in the arms of a switch it gives, or a variable that says its type */
  for (int deep = 0; deep < 8 && a > 1; deep++) {
    int g = around_it(f, n, a);
    if (g < 0) return 0;
    for (int p = opens_at(w, a); p > f[g].open; p = opens_at(w, p - 1)) if (sign(w, p, '{') && pair(w, p - 2, "=>")) return 0;
    if (same_word(w, a - 1, "return") && sign(w, c + 1, ';')) return part(w, f[g].type, f[g].name);
    if (a - 2 == f[g].open && pair(w, a - 2, "=>")) return part(w, f[g].type, f[g].name);
    if (sign(w, a - 1, '=') && sign(w, a - 2, 'a') && sign(w, c + 1, ';')) { int t = type_before(w, a - 3); return t > 0 && !same_word(w, t, "var") ? part(w, t, a - 2) : 0; }
    int o = opens_at(w, a - 1);
    if (!pair(w, a - 2, "=>") || !strchr(",}", w->w[c + 1].k) || o < 2 || !sign(w, o, '{') || !same_word(w, o - 1, "switch")) return 0;
    a = value_start(w, o - 1);
    c = closing(w, o, w->n);
  }
  return 0;
}
static char *pair_kinds(Words *w) {
  static Thrower f[400];
  int nf = functions_of(w, f, 400);
  for (int i = 3; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i - 1, ')')) continue;
    int o = i + 1, c = closing(w, o, w->n), a = opens_at(w, i - 2), n = 0, g = around_it(f, nf, i), at[7];
    if (c >= w->n || a < 2 || g < 0 || (sign(w, a - 1, 'a') && !same_word(w, a - 1, "return")) || sign(w, f[g].name + 1, '<')) continue;
    char *T[6] = {0};
    for (int k = a + 1; k < i - 1 && n < 7; k = next_comma(w, k, i - 1) + 1) at[n++] = k;
    if (n < 2 || n > 6) continue;
    bool kinds = false, well = true, last = false;
    for (int k = o + 1; k < c; k = next_comma(w, k, c) + 1) { /* what is asked for in each place */
      int e = k;
      while (e < c && !pair(w, e, "=>")) e = strchr("([{", w->w[e].k) ? closing(w, e, c) + 1 : e + 1;
      for (int p = k; p < e; p++) {
        if (!sign(w, p, '(') || (p > k && !same_word(w, p - 1, "or"))) { if (strchr("([{", w->w[p].k)) p = closing(w, p, e); if (same_word(w, p, "when")) break; continue; }
        int z = closing(w, p, e), m = 0;
        for (int q = p + 1; q < z && m < n; q = next_comma(w, q, z) + 1, m++) {
          int cn = sign(w, q, 'a') && !sign(w, q + 1, '.') ? class_named(w, word_at(w, q)) : -1;
          if (cn < 1 || same_word(w, cn - 1, "enum")) continue;
          kinds = true;
          for (int up = cn, deep = 0; !T[m] && deep < 9; deep++) { int b = base_of(w, up); if (b < 0) T[m] = word_at(w, up); else up = b; }
        }
        p = z;
      }
    }
    if (!kinds) continue;
    char *R = whole_gives(w, f, nf, a, c), *own[6];
    if (!R) R = guess(w, a, c + 1);
    if (!R || !*R || *R == '(') continue;
    Buf takes = {0}, args = {0}, does = {0};
    put(&takes, "");
    put(&args, "");
    put(&does, "");
    for (int m = 0; m < n; m++) {
      int z = next_comma(w, at[m], i - 1);
      char *G = guess(w, at[m], z);
      if (G && !eq(G, "null") && *G != '(') T[m] = G;
      if (!T[m]) { well = false; break; }
      own[m] = free_name(w, fmt("asked%d_", m));
      put(&takes, fmt("%s%s %s", m ? "," : "", T[m], own[m]));
      put(&args, fmt("%s%s", m ? "," : "", part(w, at[m], z)));
    }
    char *given[24];
    int ng = 0;
    for (int k = f[g].o + 1; k < a && well; k++) { /* what the arms use of the function around them */
      if (!sign(w, k, 'a') || !declared_here(w, k) || !anywhere(w, o, c, word_at(w, k))) continue;
      bool there = false;
      for (int m = 0; m < ng; m++) there |= eq(given[m], word_at(w, k));
      if (there) continue;
      char *G = guess_text(w, a, word_at(w, k));
      if (!G || eq(G, "null") || ng == 24) { well = false; break; }
      for (int q = o; q < c; q++) if (same_word(w, q, word_at(w, k)) && given_there(w, q)) well = false;
      given[ng++] = word_at(w, k);
      put(&takes, fmt(",%s %s", G, word_at(w, k)));
      put(&args, fmt(",%s", word_at(w, k)));
    }
    for (int k = o + 1; k < c && well && !last; k = next_comma(w, k, c) + 1) {
      int e = k, wh = 0, z = next_comma(w, k, c);
      while (e < c && !pair(w, e, "=>")) { if (same_word(w, e, "when")) wh = e; e = strchr("([{", w->w[e].k) ? closing(w, e, c) + 1 : e + 1; }
      int end = wh ? wh : e;
      if (e >= c) { well = false; break; }
      for (int p = k; p < end && well;) {
        Buf when = {0};
        Named2 names[32];
        int nn = 0, y = p + 1;
        if (same_word(w, p, "_") && end == p + 1) {}
        else if (!sign(w, p, '(')) { well = false; break; }
        else {
          int x = closing(w, p, end), m = 0;
          for (int q = p + 1; q < x && well; q = next_comma(w, q, x) + 1, m++) well = m < n && pattern_part(w, q, next_comma(w, q, x), own[m], &when, names, &nn);
          well &= m == n;
          y = x + 1;
        }
        if (!well || (y < end && !same_word(w, y, "or"))) { well = false; break; }
        char *E = part(w, e + 2, z), *cond = wh ? part(w, wh + 1, e) : 0;
        for (int m = 0; m < nn; m++) { E = named_anew(E, names[m].name, names[m].is); if (cond) cond = named_anew(cond, names[m].name, names[m].is); }
        if (!when.n && !cond) last = true;
        else put(&does, fmt("if(%s%s%s)", when.n ? when.p : "", when.n && cond ? "&&" : "", cond ? fmt("(%s)", cond) : ""));
        put(&does, fmt(has_front(E, "throw") ? "%s;" : "return %s;", E));
        p = y + 1;
      }
    }
    if (!well) continue;
    if (!last) put(&does, "throw new InvalidOperationException(\"Non-exhaustive switch expression failed to match its input.\");");
    char *name = free_name(w, fmt("%sOfAll", word_at(w, f[g].name)));
    int head = header_start(w, f[g].name);
    nhabits = 0;
    cut_words(w, head, head, fmt("%s%s %s(%s){%s}\n", word_in(w, head, f[g].name, "static") ? "static " : "", R, name, takes.p, does.p));
    cut_words(w, a, c + 1, fmt("%s%s(%s)", sign(w, a - 1, 'a') ? " " : "", name, args.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *makers_apart(Words *w) { /* class P(IEnumerable<int> ps){readonly int[] ps=ps.ToArray();}: what is given is psGiven, and ps is the field */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!in_words(w, i - 1, (const char *const[]){"class", "struct", 0}) || same_word(w, i - 2, "record") || !sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), o = c + 1;
    while (o < w->n && !strchr("{;", w->w[o].k)) o++;
    if (!sign(w, o, '{')) continue;
    int end = closing(w, o, w->n);
    for (int p = i + 2; p < c; p = comma_between(w, p, c) + 1) {
      int z = comma_between(w, p, c), m = z;
      for (int q = p; q < z; q++) if (sign(w, q, '=')) { m = q; break; }
      char *N = word_at(w, m - 1);
      bool own = false;
      for (int k = o + 1; k < end; k++) {
        if (strchr("([{", w->w[k].k)) { k = closing(w, k, end); continue; }
        own |= same_word(w, k, N) && !of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && (sign(w, k + 1, ';') || (sign(w, k + 1, '=') && !pair(w, k + 1, "=>")));
        if (sign(w, k, '=') || pair(w, k, "=>")) k = find_sign(w, k, end, ';');
      }
      for (int k = 0; k < w->n && own; k++) if (same_word(w, k, N) && sign(w, k + 1, ':') && strchr("(,", w->w[k - 1].k)) own = false; /* new P(ps:x) */
      if (!own) continue;
      char *now = free_name(w, fmt("%sGiven", N));
      nhabits = 0;
      cut_words(w, m - 1, m, now);
      for (int k = c + 1; k < o; k++) if (same_word(w, k, N) && !of_it(w, k)) cut_words(w, k, k + 1, now);
      for (int k = o + 1; k < end; k++) { /* what the fields begin with */
        if (pair(w, k, "=>")) { k = find_sign(w, k, end, ';'); continue; }
        if (strchr("([{", w->w[k].k)) { k = closing(w, k, end); continue; }
        if (!sign(w, k, '=')) continue;
        int y = find_sign(w, k, end, ';');
        for (int q = k + 1; q < y; q++) {
          if (same_word(w, q, N) && !of_it(w, q)) cut_words(w, q, q + 1, now);
          else if (sign(w, q, '"') && w->s[w->w[q].from] == '$') { char *t = named_anew(word_at(w, q), N, now); if (!eq(t, word_at(w, q))) cut_words(w, q, q + 1, t); }
        }
        k = y;
      }
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *looked_up(Words *w) { /* jobs.BinarySearch(j) of a List<Job>, and Job says CompareTo: SearchedJob.At(jobs,j) */
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "BinarySearch") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), m = next_comma(w, i + 2, c);
    bool array = same_word(w, i - 2, "Array") && m < c;
    char *T = array ? guess(w, i + 2, m) : a < 0 ? 0 : guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0;
    if (!E || class_named(w, E) < 0 || (array ? next_comma(w, m + 1, c) : m) < c) continue;
    bool says = false;
    for (int k = 1; k + 2 < w->n; k++) says |= same_word(w, k, "CompareTo") && sign(w, k + 1, '(') && same_word(w, k + 2, E);
    if (!says) continue;
    char *S = fmt("Searched%s", type_name_of(E)), *now;
    nhabits = 0;
    if (array) cut_words(w, i - 2, c + 1, fmt("%s.At(%s.ToList(),%s)", S, part(w, i + 2, m), part(w, m + 1, c)));
    else cut_words(w, a, c + 1, fmt("%s.At(%s,%s)", S, part(w, a, i - 1), part(w, i + 2, c)));
    now = with_habits(w->s);
    return class_named(w, S) >= 0 ? now : fmt("%s\nstatic class %s{public static int At(List<%s> xs,%s x){int from=0;int to=xs.Count-1;while(from<=to){int at=from+(to-from)/2;int c=xs[at].CompareTo(x);if(c==0)return at;if(c<0)from=at+1;else to=at-1;}return -from-1;}}\n", now, S, E, E);
  }
  return 0;
}
static char *bases_said(Words *w) { /* class A{public A(){Id=++n;}} class B:A{public B(int k){}}: public B(int k):base(){}, for C# does that by itself */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i - 1, "class") || !sign(w, i, 'a') || (i > 1 && same_word(w, i - 2, "static"))) continue;
    char *A = word_at(w, i);
    int o = find_sign(w, i, w->n, '{'), c = o < w->n ? closing(w, o, w->n) : w->n, own = -1, none = -1;
    if (c >= w->n || sign(w, i + 1, '<') || sign(w, i + 1, '(')) continue;
    bool behind = false;
    for (int k = 1; k + 2 < w->n; k++) behind |= sign(w, k, ':') && same_word(w, k + 1, A) && !sign(w, k + 2, '<') && sign(w, k - 1, 'a') && same_word(w, k - 2, "class");
    if (!behind) continue;
    for (int g = 0; g < n; g++) if (f[g].name > o && f[g].name < c && same_word(w, f[g].name, A) && !word_in(w, header_start(w, f[g].name), f[g].name, "static")) {
      own = g;
      bool all = true;
      for (int a = f[g].o + 1; a < f[g].c; a = comma_between(w, a, f[g].c) + 1) all &= find_sign(w, a, comma_between(w, a, f[g].c), '=') < comma_between(w, a, f[g].c);
      if (all && !(sign(w, f[g].open, '{') && f[g].end <= f[g].open + 2 && !sign(w, f[g].c + 1, ':'))) none = g;
    }
    if (own >= 0 && none < 0) { /* Node(){} alone: C# gives that one by itself */
      int many = 0;
      for (int g = 0; g < n; g++) many += f[g].name > o && f[g].name < c && same_word(w, f[g].name, A) && !word_in(w, header_start(w, f[g].name), f[g].name, "static");
      if (many == 1 && f[own].c == f[own].o + 1 && f[own].open == f[own].c + 1 && sign(w, f[own].open, '{') && f[own].end <= f[own].open + 2) { nhabits = 0; cut_words(w, header_start(w, f[own].name), f[own].end, ""); return with_habits(w->s); }
    }
    for (int k = o + 1; k < c; k++) { /* what counts where an object is made: it is done in a constructor */
      if (sign(w, k, '(') || sign(w, k, '{')) { k = closing(w, k, c); continue; }
      if (pair(w, k, "=>")) { k = find_sign(w, k, c, ';'); continue; }
      if (!sign(w, k, '=')) continue;
      int s = find_sign(w, k, c, ';'), z = sign(w, k - 1, '}') ? opens_at(w, k - 2) : k, a = header_start(w, z - 1);
      bool counts = false;
      for (int q = k; q < s; q++) counts |= pair(w, q, "++") || pair(w, q, "--") || (own >= 0 && (same_word(w, q, "new") || sign(w, q, '(')));
      int made = same_word(w, k + 1, "new") && sign(w, k + 2, 'a') ? class_named(w, word_at(w, k + 2)) : -1;
      if (made > 0 && same_word(w, made - 1, "struct")) counts = false; /* a struct is there from the beginning */
      if (counts && !word_in(w, a, z, "static") && !word_in(w, a, z, "const")) return into_makers(w, i, o, c, z, k, s);
      k = s;
    }
    if (own >= 0) for (int g = own, only = 0; g == own; g = -1) { /* Shape(string name="s") and :base(): :base("s") */
      for (int h = 0; h < n; h++) only += f[h].name > o && f[h].name < c && same_word(w, f[h].name, A) && !word_in(w, header_start(w, f[h].name), f[h].name, "static");
      if (only != 1) break;
      for (int k = 2; k + 3 < w->n; k++) {
        if (!sign(w, k, ':') || !same_word(w, k + 1, "base") || !sign(w, k + 2, '(')) continue;
        char *B = class_around(w, k);
        int b = B ? class_named(w, B) : -1, z = closing(w, k + 2, w->n), given = 0, at = 0;
        if (b < 0 || !sign(w, b + 1, ':') || !same_word(w, b + 2, A) || z >= w->n) continue;
        for (int a = k + 3; a < z; a = next_comma(w, a, z) + 1) given++;
        Buf more = {0};
        for (int a = f[g].o + 1; a < f[g].c; a = comma_between(w, a, f[g].c) + 1, at++) { int e = comma_between(w, a, f[g].c), q = find_sign(w, a, e, '='); if (at >= given && q < e) put(&more, fmt("%s%s", at ? "," : "", part(w, q + 1, e))); }
        if (!more.n) continue;
        nhabits = 0;
        cut_words(w, z, z, more.p);
        return with_habits(w->s);
      }
    }
    if (none < 0) continue;
    for (int k = 2; k + 2 < w->n; k++) {
      if (!sign(w, k, ':') || !same_word(w, k + 1, A) || !sign(w, k - 1, 'a') || !same_word(w, k - 2, "class")) continue;
      char *B = word_at(w, k - 1);
      int bo = find_sign(w, k, w->n, '{'), bc = bo < w->n ? closing(w, bo, w->n) : w->n;
      if (bc >= w->n) continue;
      bool has = false;
      for (int g = 0; g < n; g++) if (f[g].name > bo && f[g].name < bc && same_word(w, f[g].name, B) && !word_in(w, header_start(w, f[g].name), f[g].name, "static")) {
        has = true;
        if (sign(w, f[g].c + 1, ':')) continue;
        nhabits = 0;
        cut_words(w, f[g].c + 1, f[g].c + 1, ":base()");
        return with_habits(w->s);
      }
      if (has) continue;
      nhabits = 0;
      cut_words(w, bo + 1, bo + 1, fmt("public %s():base(){}", B));
      return with_habits(w->s);
    }
  }
  return 0;
}
static bool auto_property(Words *w, int k, int *e) { /* Name{get;}  Name{get;private set;}: where its } is */
  if (!sign(w, k + 1, '{') || !same_word(w, k + 2, "get") || !sign(w, k + 3, ';')) return false;
  *e = closing(w, k + 1, w->n);
  for (int q = k + 4; q < *e; q++) if (!sign(w, q, ';') && !in_words(w, q, (const char *const[]){"set", "init", "private", "protected", "internal", 0})) return false;
  return *e < w->n;
}
static char *two_kinds_of_get(Words *w) { /* interface ICommand{string Name{get;}}, one class says Name=>"x"; and another one Name{get;}: that one gets public string Name=>nameKept; */
  for (int i = 1; i + 3 < w->n; i++) {
    bool face = same_word(w, i - 1, "interface"), abs_ = same_word(w, i - 1, "class") && (i > 1 && same_word(w, i - 2, "abstract"));
    if (!(face || abs_) || !sign(w, i, 'a')) continue;
    int o = find_sign(w, i, w->n, '{'), c = o < w->n ? closing(w, o, w->n) : w->n;
    if (c >= w->n) continue;
    for (int k = o + 1; k < c; k++) {
      int e = 0, h;
      if (sign(w, k, '(')) { k = closing(w, k, c); continue; }
      if (!sign(w, k, 'a') || !auto_property(w, k, &e)) { if (sign(w, k, '{')) k = closing(w, k, c); continue; }
      h = header_start(w, k);
      char *N = word_at(w, k);
      if (abs_ && !word_in(w, h, k, "abstract")) { k = e; continue; }
      bool says = false;
      int at = -1, end = 0, cls = -1;
      for (int m = 1; m + 1 < w->n; m++) { /* who gives it */
        bool by = false;
        if (!same_word(w, m - 1, "class") || !sign(w, m, 'a') || m == i || !made_of(w, m, word_at(w, i), &by, 0)) continue;
        int mo = find_sign(w, m, w->n, '{'), mc = mo < w->n ? closing(w, mo, w->n) : w->n, z = 0;
        for (int q = mo + 1; q < mc; q++) {
          if (same_word(w, q, N) && (sign(w, q - 1, 'a') || strchr(">]?", w->w[q - 1].k)) && !of_it(w, q)) {
            if (auto_property(w, q, &z)) { if (at < 0 && !word_in(w, header_start(w, q), q, "abstract")) at = q, end = z, cls = m; }
            else if (pair(w, q + 1, "=>") || (sign(w, q + 1, '{') && same_word(w, q + 2, "get"))) says = true;
          }
          if (strchr("([{", w->w[q].k)) q = closing(w, q, mc);
        }
      }
      if (!says || at < 0) { k = e; continue; }
      char *C = word_at(w, cls), *own = free_name(w, fmt("%c%sKept", tolower((unsigned char)*N), N + 1));
      int hs = header_start(w, at), t = hs, co = find_sign(w, cls, w->n, '{'), cc = closing(w, co, w->n), s = sign(w, end + 1, '=') ? find_sign(w, end, w->n, ';') : end;
      while (in_words(w, t, (const char *const[]){"public", "protected", "internal", "private", "override", "virtual", "sealed", "new", "required", 0})) t++;
      nhabits = 0;
      cut_words(w, hs, s + 1, fmt("public %s %s%s;%s%s=>%s;", part(w, t, at), own, s > end ? part(w, end + 1, s) : "", part(w, hs, at), fmt(" %s", N), own));
      for (int q = 1; q + 1 < w->n; q++) { /* where it is set */
        if (!same_word(w, q, N) || (q >= hs && q <= s)) continue;
        bool sets = (sign(w, q + 1, '=') && !strchr("=>", w->w[q + 2].k)) || pair(w, q + 1, "++") || pair(w, q + 1, "--") || (strchr("+-*/%|&^", w->w[q + 1].k) && sign(w, q + 2, '=')) || (pair(w, q + 1, "??") && sign(w, q + 3, '='));
        if (!sets) continue;
        if (of_it(w, q)) {
          int a = value_start(w, q - 1);
          char *T = same_word(w, q - 2, "this") && !of_it(w, q - 2) ? class_around(w, q) : a > 0 ? guess(w, a, q - 1) : 0;
          if (T && eq(no_ask(T), C)) cut_words(w, q, q + 1, own);
          continue;
        }
        int b = opens_at(w, q - 1);
        if (strchr("{,", w->w[q - 1].k) && sign(w, b, '{')) { /* new Group{Name="g"} */
          int v = sign(w, b - 1, ')') ? opens_at(w, b - 2) - 1 : b - 1;
          if (same_word(w, v, C) && same_word(w, v - 1, "new")) { cut_words(w, q, q + 1, own); continue; }
          if (sign(w, q - 1, ',')) continue;
        }
        if (q > co && q < cc) cut_words(w, q, q + 1, own);
      }
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *parts_in_cases(Words *w) { /* switch(at){case Fork(var l,var r) when c:F(l,r);break;}: case Fork fork_1 when c:F(fork_1.L,fork_1.R);break; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "case") || !sign(w, i + 1, 'a')) continue;
    int o = i + 2, cn = class_named(w, word_at(w, i + 1)), box = opens_at(w, i - 1);
    if (cn < 1 || same_word(w, cn - 1, "enum") || !(sign(w, o, '(') || sign(w, o, '{')) || !sign(w, box, '{')) continue;
    int z = closing(w, o, w->n), wh = z + 1, end = closing(w, box, w->n), n = 0;
    char *own = sign(w, wh, 'a') && !same_word(w, wh, "when") ? word_at(w, wh++) : free_name(w, fmt("%s_%d", small_name(word_at(w, i + 1)), i));
    int e = wh;
    while (e < end && !sign(w, e, ':')) { if (sign(w, e, '?')) break; e = strchr("([{", w->w[e].k) ? closing(w, e, end) + 1 : e + 1; }
    if (e >= end || !sign(w, e, ':') || (wh < e && !same_word(w, wh, "when"))) continue;
    Buf when = {0};
    Named2 names[32];
    if (!pattern_parts(w, o, z, record_at(w, word_at(w, i + 1)), own, &when, names, &n)) continue;
    int to = e + 1;
    while (to < end && !same_word(w, to, "case") && !(same_word(w, to, "default") && sign(w, to + 1, ':'))) to = strchr("([{", w->w[to].k) ? closing(w, to, end) + 1 : to + 1;
    char *cond = wh < e ? part(w, wh + 1, e) : 0;
    if (cond) for (int k = 0; k < n; k++) cond = named_anew(cond, names[k].name, names[k].is);
    nhabits = 0;
    cut_words(w, o, e, fmt(" %s%s%s%s%s", own, when.n || cond ? " when " : "", when.n ? when.p : "", when.n && cond ? "&&" : "", cond ? fmt("(%s)", cond) : ""));
    Buf first = {0};
    put(&first, "");
    for (int k = 0; k < n; k++) {
      bool set = false;
      for (int q = e + 1; q < to; q++) set |= same_word(w, q, names[k].name) && !of_it(w, q) && given_there(w, q);
      if (set) { put(&first, fmt("var %s=%s;", names[k].name, names[k].is)); continue; }
      for (int q = e + 1; q < to; q++) {
        if (sign(w, q, 'a') && same_word(w, q, names[k].name) && !of_it(w, q) && !(sign(w, q + 1, ':') && strchr("(,", w->w[q - 1].k))) cut_words(w, q, q + 1, names[k].is);
        else if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && n == 1) { char *t = named_anew(word_at(w, q), names[k].name, names[k].is); if (!eq(t, word_at(w, q))) cut_words(w, q, q + 1, t); }
      }
    }
    if (n > 1) for (int q = e + 1; q < to; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$') {
      char *t = word_at(w, q);
      for (int k = 0; k < n; k++) t = named_anew(t, names[k].name, names[k].is);
      if (!eq(t, word_at(w, q))) cut_words(w, q, q + 1, t);
    }
    if (first.n) cut_words(w, e + 1, e + 1, first.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *said_or_in(Words *w, int from, int to) { /* a?.ToString("0.0")??"-" of a double? a: (a==null?"-":a.ToString("0.0")) */
  for (int i = from > 1 ? from : 1; i + 6 < to; i++) {
    if (!pair(w, i, "?.") || !same_word(w, i + 2, "ToString") || !sign(w, i + 3, '(')) continue;
    int a = value_start(w, i), c = closing(w, i + 3, w->n), e;
    if (a < 1 || c + 2 >= to || !pair(w, c + 1, "??") || sign(w, c + 3, '=') || !plain_path(w, a, i)) continue;
    e = strchr("\"0", w->w[c + 3].k) ? c + 4 : value_end(w, c + 3, w->n);
    if (e <= c + 3 || e > to || pair(w, e, "??") || !maybe_number(w, a, i)) continue;
    nhabits = 0;
    cut_words(w, a, e, fmt("(%s==null?%s:%s.%s)", part(w, a, i), part(w, c + 3, e), part(w, a, i), part(w, i + 2, c + 1)));
    return with_habits(w->s);
  }
  return 0;
}
static char *said_or(Words *w) {
  for (int i = 1; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "?.ToString(")) { char *now = in_holes(w, i, said_or_in); if (now) return now; }
  return said_or_in(w, 1, w->n);
}
/* ILookup<K,T> that a function gives or is given: Dictionary<K,List<T>>. l[k] is empty for a k that nothing has, and in foreach(var g in l) g is g.Value, but for g.Key */
static char *looks_up(Words *w, int a, int e) { /* l   l.OrderBy(g=>g.Key)   F().Where(..): ILookup<K,T>, when what goes round are its groups. 0: something else */
  static const char *const same[] = {"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", "Reverse", "ToList", "ToArray", "TakeWhile", "SkipWhile", 0};
  while (e > a + 3 && sign(w, e - 1, ')')) {
    int o = opens_at(w, e - 2);
    if (o <= a + 2 || !in_words(w, o - 1, same) || !of_it(w, o - 1)) break;
    e = o - 2;
  }
  char *T = e > a ? guess(w, a, e) : 0;
  return T && has_front(no_ask(T), "ILookup<") ? no_ask(T) : 0;
}
static bool group_values(Words *w, int from, int to, char *g) { /* g.Count(): g.Value.Count(), and g.Key stays */
  int was = nhabits;
  for (int k = from; k < to; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') {
      char *t = word_at(w, k), *now = swapped(swapped(swapped(t, fmt("%s.Key", g), "\1"), g, fmt("%s.Value", g)), "\1", fmt("%s.Key", g));
      if (strstr(t, fmt("%s.Value", g))) continue;
      Words y = words_of(now);
      (void)y;
      if (!eq(now, t)) cut_words(w, k, k + 1, now);
      continue;
    }
    if (same_word(w, k, g) && !of_it(w, k) && !(sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Key", "Value", 0}))) cut_words(w, k, k + 1, fmt("%s.Value", g));
  }
  return nhabits > was;
}
static char *lookups(Words *w) {
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) { /* how it is used */
    if (sign(w, i, '[') && strchr("a)]", w->w[i - 1].k) && !in_words(w, i - 1, (const char *const[]){"return", "in", "new", 0})) {
      int a = value_start(w, i), c = closing(w, i, w->n);
      char *T = a > 0 && c < w->n && c > i + 1 ? guess(w, a, i) : 0;
      if (!T || !has_front(T = no_ask(T), "ILookup<")) continue;
      char *K = type_arg(T, 0), *E = type_arg(T, 1), *F = fmt("AllIn%s", type_name_of(T));
      cut_words(w, a, c + 1, fmt("LookedUp.%s(%s,%s)", F, part(w, a, i), part(w, i + 1, c)));
      char *now = with_habits(w->s);
      if (strstr(now, fmt(" %s(", F))) return now;
      char *does = fmt("public static List<%s> %s(Dictionary<%s,List<%s>> all,%s key){return all.ContainsKey(key)?all[key]:new List<%s>();}", E, F, K, E, K, E);
      int at = class_named(w, "LookedUp");
      if (at < 0) return fmt("%s\nstatic class LookedUp{%s}\n", now, does);
      Words y = words_of(now);
      at = class_named(&y, "LookedUp");
      nhabits = 0;
      cut_words(&y, at + 2, at + 2, does);
      return with_habits(y.s);
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(')) {
      int a = value_start(w, i), c = closing(w, i + 2, w->n);
      if (a < 1 || c >= w->n) continue;
      if (same_word(w, i + 1, "Contains")) { char *T = guess(w, a, i); if (T && has_front(no_ask(T), "ILookup<")) { cut_words(w, i + 1, i + 2, "ContainsKey"); return with_habits(w->s); } continue; }
      if (!sign(w, i + 3, 'a') || !pair(w, i + 4, "=>") || !looks_up(w, a, i)) continue;
      if (group_values(w, i + 6, next_comma(w, i + 3, c), word_at(w, i + 3))) return with_habits(w->s);
      continue;
    }
    if (same_word(w, i, "foreach") && sign(w, i + 1, '(') && sign(w, i + 3, 'a') && same_word(w, i + 4, "in")) {
      int c = closing(w, i + 1, w->n);
      if (c >= w->n || !looks_up(w, i + 5, c)) continue;
      if (group_values(w, c + 1, statement_end(w, c + 1, w->n), word_at(w, i + 3))) return with_habits(w->s);
    }
  }
  for (int i = 2; i + 3 < w->n; i++) { /* how it is made */
    if (!same_word(w, i, "ToLookup") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c);
    if (same_word(w, a - 1, "new")) a--;
    if (a > 0 && sign(w, a, '[') && same_word(w, a - 1, "new")) a--;
    char *T = a > 0 ? guess(w, a, i - 1) : 0, *S = T ? each_of(no_ask(T)) : 0, *K = lambda_gives(w, i + 2, m), *E = m < c ? lambda_gives(w, m + 1, c) : S;
    if (!S || !K || !E || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || sign(w, i + 5, '{') || (m < c && (!sign(w, m + 1, 'a') || !pair(w, m + 2, "=>") || sign(w, m + 4, '{')))) return 0;
    char *F = free_name(w, "GroupsOf"), *L = fmt("Dictionary<%s,List<%s>>", K, E), *x = word_at(w, i + 2), *y = m < c ? word_at(w, m + 1) : x;
    cut_words(w, a, c + 1, fmt("Lookup%s.Made(%s)", F, part(w, a, i - 1)));
    return fmt("%s\nstatic class Lookup%s{public static %s Made(IEnumerable<%s> all_){var by_=new %s();foreach(var %s in all_){var key_=%s;%sif(!by_.ContainsKey(key_))by_[key_]=new List<%s>();by_[key_].Add(%s);}return by_;}}\n", with_habits(w->s), F, L, S, L, x, part(w, i + 5, m), eq(x, y) ? "" : fmt("var %s=%s;", y, x), E, m < c ? part(w, m + 4, c) : x);
  }
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "ILookup") && sign(w, i + 1, '<')) {
    int e = angle_end(w, i);
    char *T = close_up(part(w, i, e));
    cut_words(w, i, e, fmt("Dictionary<%s,List<%s>>", type_arg(T, 0), type_arg(T, 1)));
    i = e - 1;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *named_as_given(Words *w) { /* (string Sku,int Qty) Best()=>ls.GroupBy(..).Select(g=>(g.Key,g.Sum(..))).OrderBy(x=>x.Item2).First(): (Sku:g.Key,Qty:g.Sum(..)), and x.Qty */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  static const char *const same[] = {"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", "Reverse", "ToList", "ToArray", "TakeWhile", "SkipWhile", "First", "Last", "FirstOrDefault", "LastOrDefault", "Single", "MaxBy", "MinBy", "ElementAt", 0};
  for (int g = 0; g < n; g++) {
    int t = header_start(w, f[g].name), o = -1;
    for (int k = t; k < f[g].name; k++) if (sign(w, k, '(')) { o = k; break; }
    if (o < 0) continue;
    int z = closing(w, o, f[g].name), count = 0;
    char *names[12];
    bool named = z < f[g].name;
    for (int a = o + 1; a < z && named; a = comma_between(w, a, z) + 1) { int e = comma_between(w, a, z); if (count == 12 || !sign(w, e - 1, 'a') || e < a + 2 || sign(w, e - 2, '.') || sign(w, e - 2, '<') || sign(w, e - 2, ',')) named = false; else names[count++] = word_at(w, e - 1); }
    if (!named || count < 2) continue;
    for (int i = f[g].open + 1; i + 8 < f[g].end; i++) {
      if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>") || !sign(w, i + 5, '(')) continue;
      int c = closing(w, i + 1, w->n), y = closing(w, i + 5, w->n), e = c + 1, m = 0, a = value_start(w, i - 1);
      if (y != c - 1 || a < 1) continue;
      while (sign(w, e, '.') && in_words(w, e + 1, same) && sign(w, e + 2, '(')) e = closing(w, e + 2, w->n) + 1;
      if (sign(w, e, ')') && pair(w, a - 2, "=>") && sign(w, a - 3, 'a') && sign(w, a - 4, '(') && same_word(w, a - 5, "SelectMany") && closing(w, a - 4, w->n) == e) { /* SelectMany(r=>...Select(c=>(r,c))) */
        a = value_start(w, a - 6);
        for (e++; sign(w, e, '.') && in_words(w, e + 1, same) && sign(w, e + 2, '(');) e = closing(w, e + 2, w->n) + 1;
      }
      bool whole = sign(w, e, ';') && (same_word(w, a - 1, "return") || (pair(w, a - 2, "=>") && a - 2 == f[g].open));
      if (!whole) continue;
      char *had[12];
      bool diff = false;
      for (int k = i + 6; k < y && m < 12; m++) {
        int q = next_comma(w, k, y);
        bool told = sign(w, k, 'a') && sign(w, k + 1, ':');
        had[m] = told ? word_at(w, k) : sign(w, q - 1, 'a') && path_end(w, k) == q - 1 ? word_at(w, q - 1) : 0;
        diff |= !had[m] || (m < count && !eq(had[m], names[m]));
        k = q + 1;
      }
      if (m != count || !diff) continue;
      nhabits = 0;
      m = 0;
      for (int k = i + 6; k < y; m++) { int q = next_comma(w, k, y); if (sign(w, k, 'a') && sign(w, k + 1, ':')) cut_words(w, k, k + 1, names[m]); else cut_words(w, k, k, fmt("%s:", names[m])); k = q + 1; }
      for (int k = c + 1; k < e; k++) if (sign(w, k, 'a') && of_it(w, k) && !of_it(w, k - 2) && !sign(w, k + 1, '(')) for (int q = 0; q < count; q++) if ((had[q] && same_word(w, k, had[q])) || same_word(w, k, fmt("Item%d", q + 1))) { cut_words(w, k, k + 1, names[q]); break; }
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *bare_parts(Words *w) { /* if(a&&(int.TryParse(s,out var n))): if(a&&int.TryParse(s,out var n)) */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '(') || !(pair(w, i - 2, "&&") || (sign(w, i - 1, '(') && in_words(w, i - 2, (const char *const[]){"if", "while", 0})))) continue;
    int c = closing(w, i, w->n);
    if (c + 1 >= w->n || !(sign(w, c + 1, ')') || pair(w, c + 1, "&&") || pair(w, c + 1, "=>")) || !word_in(w, i, c, "out")) continue;
    bool plain = true;
    for (int k = i + 1; k < c; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } plain &= !pair(w, k, "||") && !sign(w, k, '?') && !sign(w, k, '='); }
    if (!plain) continue;
    cut_words(w, i, i + 1, "");
    cut_words(w, c, c + 1, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *counts_in_texts(Words *w) { /* s=>Console.WriteLine($"{++n}. {s}"): s=>{n++;Console.WriteLine($"{n}. {s}");}. what a text changes, the function around it has to know */
  for (int i = 2; i + 1 < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i);
    if (!strstr(t, "++") && !strstr(t, "--") && !strchr(t, '=')) continue;
    for (int a = 2; t[a]; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0) break;
      Words h = words_of(slice(t, a + 1, cut));
      int at = a;
      a = e;
      char *X = 0, *line = 0, *shows = 0;
      if (h.n == 3 && sign(&h, 2, 'a') && (pair(&h, 0, "++") || pair(&h, 0, "--"))) { X = word_at(&h, 2); line = fmt("%s%s;", X, part(&h, 0, 2)); shows = X; }
      else if (h.n == 3 && sign(&h, 0, 'a') && (pair(&h, 1, "++") || pair(&h, 1, "--"))) { X = word_at(&h, 0); shows = free_name(w, "was_"); line = fmt("var %s=%s;%s%s;", shows, X, X, part(&h, 1, 3)); }
      else if (h.n > 3 && sign(&h, 0, 'a') && strchr("+-*", h.w[1].k) && sign(&h, 2, '=')) { X = word_at(&h, 0); line = fmt("%s;", part(&h, 0, h.n)); shows = X; }
      if (!X) continue;
      int g = in_function(w, i), decl = -1;
      if (g < 0) g = header_start(w, i);
      for (int k = g; k < i && decl < 0; k++) if (same_word(w, k, X) && !of_it(w, k) && (declared_here(w, k) || second_there(w, k))) decl = k;
      if (decl < 0) continue;
      int s = its_statement(w, i), z = -1, arrow = -1;
      if (s < 0) { /* the body behind a => */
        for (int k = i, d = 0; k > decl; k--) { if (strchr(")]}", w->w[k].k)) d++; if (strchr("([{", w->w[k].k) && d) d--; if (!d && pair(w, k - 1, "=>")) { arrow = k - 1; break; } if (strchr(";{", w->w[k].k) && !d) { s = k + 1; break; } }
        if (arrow < 0 && s < 0) continue;
        if (arrow >= 0) s = arrow + 2;
        z = arrow < 0 ? statement_end(w, s, w->n) : s;
        if (arrow < 0 && (z <= i || in_words(w, s, (const char *const[]){"for", "foreach", "while", "do", "if", "else", "switch", "case", "using", "lock", "try", 0}))) continue;
        if (arrow >= 0) while (z < w->n && !strchr(",;)]}", w->w[z].k)) z = strchr("([{", w->w[z].k) ? closing(w, z, w->n) + 1 : z + 1;
      } else { z = statement_end(w, s, w->n); if (bare_place(w, s) || in_words(w, s, (const char *const[]){"for", "foreach", "while", "do", "if", "else", "switch", "case", "using", "lock", "try", 0})) continue; }
      int seen = 0;
      bool well = z > i;
      for (int k = s; k < z && well; k++) {
        if (k != i && anywhere(w, k, k + 1, X)) seen++;
        if (k < i && sign(w, k, '(') && closing(w, k, w->n) < i) well = false;
      }
      char *rest = fmt("%s%s", slice(t, 0, at), t + e + 1);
      for (char *y = strstr(rest, X); y; y = strstr(y + 1, X)) if ((y == rest || !name_sign(y[-1])) && !name_sign(y[strlen(X)])) seen++;
      if (strchr(slice(t, 0, at), '(')) well = false;
      if (!well || seen) continue;
      char *now = fmt("%s{%s%s", slice(t, 0, at), shows, t + cut);
      nhabits = 0;
      if (arrow < 0) { cut_words(w, s, s, line); cut_words(w, i, i + 1, now); return with_habits(w->s); }
      bool head = sign(w, arrow - 1, ')') && sign(w, opens_at(w, arrow - 2) - 1, 'a') && !in_words(w, opens_at(w, arrow - 2) - 1, (const char *const[]){"return", "in", "async", 0}) && (sign(w, opens_at(w, arrow - 2) - 2, 'a') || strchr(">]?", w->w[opens_at(w, arrow - 2) - 2].k));
      bool gives = head ? !same_word(w, opens_at(w, arrow - 2) - 2, "void") : !same_word(w, s, "Console") && guess(w, s, z) != 0;
      if (head) cut_words(w, arrow, arrow + 2, "");
      cut_words(w, s, s, fmt("{%s%s", line, gives ? "return " : ""));
      cut_words(w, i, i + 1, now);
      cut_words(w, z, z + head, ";}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *arms_that_read(Words *w) { /* return w switch{var a when a.Length==2&&Enum.TryParse(a[1],out Dir d)=>Walk(d),_=>"?"};: if(w.Length==2&&Enum.TryParse(w[1],out Dir d))return Walk(d);return "?"; */
  for (int i = 2; i + 4 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i - 1, 'a')) continue;
    int c = closing(w, i + 1, w->n), s = path_start(w, i), g = -1;
    if (same_word(w, s - 1, "return") && sign(w, c + 1, ';') && !bare_place(w, s - 1)) g = s - 1;
    else if (pair(w, s - 2, "=>") && sign(w, s - 3, ')') && sign(w, c + 1, ';') && arrow_member(w, i) == s - 2) g = s - 2;
    if (g < 0 || !word_in(w, i, c, "out")) continue;
    Buf all = {0};
    put(&all, "");
    bool well = true, last = false;
    char *E = part(w, s, i);
    for (int a = i + 2; a < c && well;) {
      int e = next_comma(w, a, c), m = a;
      while (m < e && !pair(w, m, "=>")) m = strchr("([{", w->w[m].k) ? closing(w, m, e) + 1 : m + 1;
      if (last || m >= e) { well = false; break; }
      char *V = part(w, m + 2, e);
      if (m == a + 1 && same_word(w, a, "_")) { put(&all, fmt("return %s;", V)); last = true; }
      else if (same_word(w, a, "var") && sign(w, a + 1, 'a') && same_word(w, a + 2, "when") && !sign(w, m + 2, '"')) put(&all, fmt("if(%s)return %s;", swapped(part(w, a + 3, m), word_at(w, a + 1), E), swapped(V, word_at(w, a + 1), E)));
      else if (same_word(w, a, "var") && sign(w, a + 1, 'a') && same_word(w, a + 2, "when")) put(&all, fmt("if(%s)return %s;", swapped(part(w, a + 3, m), word_at(w, a + 1), E), V));
      else well = false;
      a = e + 1;
    }
    if (!well || !last || strstr(all.p, "return throw")) continue;
    nhabits = 0;
    if (same_word(w, g, "return")) cut_words(w, g, c + 2, all.p);
    else cut_words(w, g, c + 2, fmt("{%s}", all.p));
    return with_habits(w->s);
  }
  return 0;
}
static bool of_the_object(Words *w, int c, char *N) { /* a field or a property that is not static, also of the class behind */
  for (int turn = 0; c >= 0 && turn < 9; c = base_of(w, c), turn++) {
    if (!in_words(w, c - 1, (const char *const[]){"class", "struct", "record", 0})) return false;
    if (same_word(w, c - 1, "record") || (same_word(w, c - 1, "struct") && same_word(w, c - 2, "record"))) if (sign(w, c + 1, '(')) for (int a = c + 2, z = closing(w, c + 1, w->n); a < z; a = comma_between(w, a, z) + 1) { int e = comma_between(w, a, z), q = find_sign(w, a, e, '='); if (same_word(w, q - 1, N)) return true; }
    int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
    if (find_sign(w, c, w->n, ';') < o) continue;
    for (int q = o + 1; q < z; q++) {
      if (same_word(w, q, N) && !of_it(w, q) && (strchr("=;,", w->w[q + 1].k) || (sign(w, q + 1, '{') && in_words(w, q + 2, (const char *const[]){"get", "init", "set", 0}))) && !pair(w, q + 1, "==") && (sign(w, q - 1, 'a') || strchr(">]?", w->w[q - 1].k)) && !in_words(w, q - 1, (const char *const[]){"return", "in", "else", 0})) return !anywhere(w, header_start(w, q), q, "static") && !anywhere(w, header_start(w, q), q, "const");
      if (strchr("({", w->w[q].k)) q = closing(w, q, z);
    }
  }
  return false;
}
static char *of_this_one(Words *w, int from, int to) { /* class P{public Room Here;void Take(It i){Here.Items.Remove(i);}}: this.Here.Items.Remove(i). Here is no type */
  nhabits = 0;
  for (int i = from; i + 4 < to; i++) {
    if (!sign(w, i, 'a') || (i && sign(w, i - 1, '.')) || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a') || !((sign(w, i + 3, '.') && sign(w, i + 4, 'a')) || (sign(w, i + 3, ')') && same_word(w, i - 1, "in"))) || !isupper((unsigned char)w->s[w->w[i].from]) || class_named(w, word_at(w, i)) >= 0) continue;
    if (i && in_words(w, i - 1, (const char *const[]){"using", "namespace", "new", "is", "as", 0})) continue;
    char *C = class_around(w, i);
    int c = C ? class_named(w, C) : -1;
    if (c >= 0 && of_the_object(w, c, word_at(w, i))) cut_words(w, i, i, "this.");
  }
  if (nhabits) return with_habits(w->s);
  if (from == 3) for (int i = 3; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '{')) {
    char *now = in_holes(w, i, of_this_one);
    if (now) return now;
  }
  return 0;
}
static bool a_field_at(Words *w, int q) { /* the N of T N; T N=...; T N{get;}, and not the one of return N; */
  if (!sign(w, q, 'a') || of_it(w, q) || !(sign(w, q - 1, 'a') || strchr(">]?", w->w[q - 1].k)) || in_words(w, q - 1, (const char *const[]){"return", "in", "else", "new", "is", "case", "class", "struct", "record", "enum", "interface", "namespace", "static", 0}) || pair(w, q - 2, "=>")) return false;
  if (sign(w, q + 1, '{')) return in_words(w, q + 2, (const char *const[]){"get", "init", "set", 0});
  return strchr("=;,", w->w[q + 1].k) && !pair(w, q + 1, "==");
}
static int own_place(Words *w, int c, char *N) { /* where the class whose name stands at c has its field N. -1: it has none */
  int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
  if (find_sign(w, c, w->n, ';') < o) return -1;
  for (int q = o + 1; q < z; q++) {
    if (same_word(w, q, N) && a_field_at(w, q)) return q;
    if (strchr("({", w->w[q].k)) q = closing(w, q, z);
  }
  return -1;
}
static char *never_set(Words *w) { /* static int Base=3; that nobody sets: static readonly int Base=3; */
  nhabits = 0;
  for (int i = 3; i + 3 < w->n; i++) {
    if (!same_word(w, i, "static") || in_words(w, i + 1, (const char *const[]){"readonly", "class", "void", "async", 0})) continue;
    int q = whole_type(w, i + 1, w->n);
    q += sign(w, q, '?');
    if (q <= i + 1 || !sign(w, q, 'a') || !sign(w, q + 1, '=') || pair(w, q + 1, "=>") || anywhere(w, header_start(w, q), q, "readonly") || anywhere(w, header_start(w, q), q, "volatile")) continue;
    char *C = class_around(w, i), *N = word_at(w, q);
    if (!C || next_comma(w, q + 1, find_sign(w, q, w->n, ';')) < find_sign(w, q, w->n, ';') || in_words(w, i + 1, (const char *const[]){"List", "Dictionary", "HashSet", "Queue", "Stack", "StringBuilder", "Random", "SortedDictionary", "SortedSet", "LinkedList", "PriorityQueue", "Action", "Func", "event", 0}) || sign(w, q - 1, ']')) continue;
    bool set = false;
    for (int k = 1; k + 1 < w->n && !set; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *t = word_at(w, k); if (anywhere(w, k, k + 1, N) && (strstr(t, "++") || strstr(t, "--") || strchr(t, '='))) set = true; continue; }
      if (k == q || !same_word(w, k, N)) continue;
      if (!of_it(w, k) && !eq(class_around(w, k) ? class_around(w, k) : "", C) && class_around(w, k) && own_place(w, class_named(w, class_around(w, k)), N) >= 0) continue; /* the one of another class */
      if (of_it(w, k)) { char *O = sign(w, k - 2, 'a') && class_named(w, word_at(w, k - 2)) >= 0 ? word_at(w, k - 2) : guess(w, value_start(w, k - 1), k - 1); if (O && !eq(no_ask(O), C) && class_named(w, no_ask(O)) >= 0) continue; }
      set = (sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>")) || (strchr("+-*/%|&^?<>", w->w[k + 1].k) && (sign(w, k + 2, '=') || (w->w[k + 1].k == w->w[k + 2].k && strchr("+-?<>&|", w->w[k + 1].k) && !strchr("&|", w->w[k + 1].k)))) || (pair(w, k - 2, "++") || pair(w, k - 2, "--")) || in_words(w, k - 1, (const char *const[]){"ref", "out", 0});
    }
    char *T = close_up(part(w, i + 1, q));
    int k = class_named(w, no_ask(T));
    if (!plain_kind(w, i + 1) && !(k >= 0 && in_words(w, k - 1, (const char *const[]){"record", "enum", 0}))) continue; /* what is in the object may change */
    if (!set) cut_words(w, i + 1, i + 1, "readonly ");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *statics_behind(Words *w, int from, int to) { /* class A{static int Made;} class B:A{int W()=>Made;}: A.Made */
  nhabits = 0;
  for (int i = from; i < to; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || sign(w, i - 1, 'a') * !in_words(w, i - 1, (const char *const[]){"return", "in", "else", "is", "case", "when", "and", "or", "not", "await", "throw", 0}) || (strchr(">]", w->w[i - 1].k) && !pair(w, i - 2, "=>") && !sign(w, i + 1, ')')) || (sign(w, i + 1, ':') && !sign(w, i - 1, '?'))) continue;
    char *C = class_around(w, i), *N = word_at(w, i);
    int c = C ? class_named(w, C) : -1, b = c < 0 ? -1 : base_of(w, c);
    if (b < 0 || class_named(w, N) >= 0 || own_place(w, c, N) >= 0) continue;
    for (int turn = 0; b >= 0 && turn < 9; b = base_of(w, b), turn++) {
      int q = own_place(w, b, N);
      if (q < 0 && sign(w, i + 1, '(')) for (int k = find_sign(w, b, w->n, '{') + 1, z = closing(w, k - 1, w->n); k < z && q < 0; k++) { /* protected static string Pad(int n) */
        if (same_word(w, k, N) && sign(w, k + 1, '(') && !of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && !in_words(w, k - 1, (const char *const[]){"return", "new", "in", "else", 0})) q = k;
        else if (sign(w, k, '{')) k = closing(w, k, z);
      }
      if (q < 0) continue;
      if (anywhere(w, header_start(w, q), q, "static") && type_before(w, i) < 0) cut_words(w, i, i, fmt("%s.", word_at(w, b)));
      break;
    }
  }
  if (nhabits) return with_habits(w->s);
  if (from == 3) for (int i = 3; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '{')) {
    char *now = in_holes(w, i, statics_behind);
    if (now) return now;
  }
  return 0;
}
static char *kinds_said(Words *w) { /* Kind.A.ToString(): "A" */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a') || !sign(w, i + 3, '.') || !same_word(w, i + 4, "ToString") || !sign(w, i + 5, '(') || !sign(w, i + 6, ')')) continue;
    int c = class_named(w, word_at(w, i)), o = c < 0 || !same_word(w, c - 1, "enum") ? -1 : find_sign(w, c, w->n, '{'), z = o < 0 ? 0 : closing(w, o, w->n), there = 0, given = 0;
    for (int k = o + 1; k < z; k++) { if (same_word(w, k, word_at(w, i + 2)) && strchr("{,", w->w[k - 1].k)) there = k; given |= sign(w, k, '='); }
    if (there && !given) cut_words(w, i, i + 7, fmt("\"%s\"", word_at(w, i + 2)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *called_like_, *called_now_;
static char *like_its_type_in(Words *w, int from, int to) {
  nhabits = 0;
  for (int i = from; i < to; i++) {
    if (!same_word(w, i, called_like_)) continue;
    if (of_it(w, i)) { if (!sign(w, i + 1, '(') || in_words(w, i - 2, (const char *const[]){"nameof", 0})) cut_words(w, i, i + 1, called_now_); continue; }
    bool type = sign(w, i + 1, 'a') * !in_words(w, i + 1, (const char *const[]){"is", "as", "switch", "with", "and", "or", "when", "in", 0}) || (sign(w, i + 1, '?') && sign(w, i + 2, 'a') && strchr("(,;{}=)", w->w[i + 3 < w->n ? i + 3 : i].k)) || (sign(w, i + 1, '[') && sign(w, i + 2, ']')) || sign(w, i + 1, '(') || (sign(w, i + 1, '>') && strchr("<,", w->w[i - 1].k)) || (sign(w, i + 1, ',') && sign(w, i - 1, '<')) || in_words(w, i - 1, (const char *const[]){"new", "is", "as", "class", "struct", "record", "not", "case", 0}) || (sign(w, i - 1, ':') && sign(w, i - 2, 'a') && in_words(w, i - 3, (const char *const[]){"class", "record", "interface", 0})) || (sign(w, i - 1, '(') && sign(w, i + 1, ')') && (same_word(w, i - 2, "typeof") || (!sign(w, i - 2, 'a') && strchr("a(", w->w[i + 2 < w->n ? i + 2 : i].k))));
    if (type) continue;
    bool set = sign(w, i + 1, '=') && !pair(w, i + 1, "==") && strchr("{,", w->w[i - 1].k); /* new P{Room=r} */
    char *C = class_around(w, i);
    int c = C ? class_named(w, C) : -1;
    bool its = false;
    for (int turn = 0; c >= 0 && turn < 9 && !its; c = base_of(w, c), turn++) its = own_place(w, c, called_like_) >= 0;
    if (!its && !set) continue;
    if (sign(w, i + 1, '.') && sign(w, i + 2, 'a')) { int t = own_place(w, class_named(w, called_like_), word_at(w, i + 2)); if ((t >= 0 && anywhere(w, header_start(w, t), t, "static")) || (t < 0 && class_named(w, word_at(w, i + 2)) >= 0)) continue; }
    cut_words(w, i, i + 1, called_now_);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *like_its_type(Words *w) { /* class P{public Room Room{get;set;}=new();}: Room RoomOfIt, and p.RoomOfIt */
  for (int i = 3; i + 2 < w->n; i++) {
    if (!sign(w, i, 'a') || !a_field_at(w, i)) continue;
    char *N = word_at(w, i), *C = class_around(w, i);
    int c = class_named(w, N), k = C ? class_named(w, C) : -1, t = type_before(w, i);
    if (c < 0 || k < 0 || same_word(w, c - 1, "enum") || same_word(w, k - 1, "record") || own_place(w, k, N) != i || t < 0) continue;
    bool well = !strstr(w->s, fmt("nameof(%s)", N));
    for (int q = 1; q + 1 < w->n && well; q++) { /* a record shows its names, and a function Room() is something else */
      if (!same_word(w, q, N)) continue;
      if (sign(w, q + 1, '(') && !of_it(w, q) && (sign(w, q - 1, 'a') || strchr(">]?", w->w[q - 1].k)) && !in_words(w, q - 1, (const char *const[]){"new", "return", "class", "record", "struct", "public", "private", "internal", "protected", "static", "else", "is", "not", "case", "or", "and", 0})) well = false;
      if (sign(w, q + 1, '(') && of_it(w, q)) for (int f = 1; f < w->n && well; f++) well = !(same_word(w, f, N) && of_it(w, f) && !in_words(w, value_start(w, f - 1) - 1, (const char *const[]){"new", 0}));
      if (sign(w, q - 1, 'a') && strchr(",)", w->w[q + 1].k) && !in_words(w, q - 1, (const char *const[]){"new", "is", "as", "return", "in", "not", "or", "and", 0})) well = false; /* record A(Room Room) */
      char *D = class_around(w, q);
      int d = D ? class_named(w, D) : -1;
      if (d >= 0 && in_words(w, d - 1, (const char *const[]){"record", "enum", "interface", 0}) && !eq(D, N) && (same_word(w, d - 1, "enum") || a_field_at(w, q))) well = false;
    }
    if (!well) continue;
    called_like_ = N;
    called_now_ = fmt("%sOfIt", N); /* the same for the next hole of a text */
    for (int q = 3; q < w->n; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && anywhere(w, q, q + 1, N)) { char *now = in_holes(w, q, like_its_type_in); if (now) return now; }
    return like_its_type_in(w, 3, w->n);
  }
  return 0;
}
static char *asked_twice(Words *w) { /* f()+(m.TryGetValue("x",out var t)?t.Count:0): (m.ContainsKey("x")?m["x"].Count:0). what stands in front of it is worked out first, so nothing goes in front of the statement */
  for (int i = 3; i + 8 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = value_start(w, i - 1), q = c + 1;
    if (a < 1 || !plain_path(w, a, i - 1) || !same_word(w, m + 1, "out") || !same_word(w, m + 2, "var") || c != m + 4 || !sign(w, q, '?') || sign(w, q + 1, '?') || !(sign(w, a - 1, '(') || strchr("=,", w->w[a - 1].k) || same_word(w, a - 1, "return"))) continue;
    bool still = true;
    for (int k = i + 2; k < m; k++) still &= strchr("a.\"0", w->w[k].k) && !(sign(w, k, '"') && w->s[w->w[k].from] == '$');
    if (!still) continue;
    int e = q + 1, d = 0;
    for (; e < w->n && !(sign(w, e, ':') && d == 0); e++) { if (strchr("([{", w->w[e].k)) { e = closing(w, e, w->n); continue; } if (strchr(")]};", w->w[e].k)) break; d += sign(w, e, '?') && !strchr(".[?", w->w[e + 1].k) && !sign(w, e - 1, '?'); d -= sign(w, e, ':'); }
    if (!sign(w, e, ':')) continue;
    char *t = word_at(w, m + 3), *M = part(w, a, i - 1), *K = part(w, i + 2, m), *T = guess(w, a, i - 1);
    int s = its_statement(w, i), end = s < 0 ? -1 : statement_end(w, s, w->n);
    if (end < 0 || word_in(w, e, end, t) || !T || !(has_front(no_ask(T), "Dictionary<") || has_front(no_ask(T), "SortedDictionary<") || has_front(no_ask(T), "IDictionary<") || has_front(no_ask(T), "IReadOnlyDictionary<"))) continue;
    nhabits = 0;
    cut_words(w, i, c + 1, fmt("ContainsKey(%s)", K));
    for (int k = q + 1; k < e; k++) {
      if (same_word(w, k, t) && !of_it(w, k)) cut_words(w, k, k + 1, fmt("%s[%s]", M, K));
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && word_in(w, k, k + 1, t)) cut_words(w, k, k + 1, swapped(word_at(w, k), t, fmt("%s[%s]", M, K)));
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *new_in_constants(Words *w) { /* static readonly Line Base=new Line(new P(0),new P(1));: new Line(P(0),P(1)) */
  nhabits = 0;
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "static") || !same_word(w, i + 1, "readonly")) continue;
    int q = whole_type(w, i + 2, w->n), z = find_sign(w, i, w->n, ';');
    if (q <= i + 2 || !sign(w, q, 'a') || !sign(w, q + 1, '=') || !same_word(w, q + 2, "new") || !sign(w, q + 3, 'a') || !sign(w, q + 4, '(') || closing(w, q + 4, w->n) != z - 1) continue;
    bool plain = true;
    for (int k = q + 5; k < z; k++) plain &= !strchr("{[", w->w[k].k) && !pair(w, k, "=>");
    if (!plain) continue;
    for (int k = q + 5; k < z; k++) if (same_word(w, k, "new") && sign(w, k + 1, 'a') && sign(w, k + 2, '(') && class_named(w, word_at(w, k + 1)) >= 0) cut_words(w, k, k + 1, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *name_was_, *name_is_;
static char *other_name_in(Words *w, int from, int to) {
  nhabits = 0;
  for (int i = from; i < to; i++) if (same_word(w, i, name_was_)) cut_words(w, i, i + 1, name_is_);
  return nhabits ? with_habits(w->s) : 0;
}
static char *worked_out_small(Words *w) { /* double DX=>To.X-From.X;: Dx. a name with only big letters is one of a constant */
  for (int i = 3; i + 3 < w->n; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !(pair(w, i + 1, "=>") || sign(w, i + 1, '{')) || !(sign(w, i - 1, 'a') || strchr(">]?", w->w[i - 1].k))) continue;
    char *N = word_at(w, i), *C = class_around(w, i);
    if (!N[1] || !is_upper(N) || !C || (sign(w, i + 1, '{') && !in_words(w, i + 2, (const char *const[]){"get", "set", "init", 0})) || in_words(w, i - 1, (const char *const[]){"class", "struct", "record", "enum", "interface", "namespace", "return", "in", "is", "case", "switch", "new", 0}) || type_before(w, i) < 0) continue;
    char *to = fmt("%s", N);
    for (char *p = to + 1; *p; p++) *p = (char)tolower((unsigned char)*p);
    if (anywhere(w, 0, w->n, to) || class_named(w, N) >= 0) continue;
    bool well = true;
    for (int q = 1; q < w->n && well; q++) if (same_word(w, q, N)) { char *D = class_around(w, q); int d = D ? class_named(w, D) : -1; well = !(d >= 0 && same_word(w, d - 1, "enum")) && !(sign(w, q + 1, ':') && strchr("(,", w->w[q - 1].k)); }
    if (!well) continue;
    name_was_ = N;
    name_is_ = to;
    for (int q = 1; q < w->n; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && anywhere(w, q, q + 1, N)) { char *now = in_holes(w, q, other_name_in); if (now) return now; }
    return other_name_in(w, 1, w->n);
  }
  return 0;
}
static bool holds_decimal(Words *w, int c, int deep) { /* record Item(string Name,decimal Price): 1.0m and 1m are the same, and are written as 10 with one digit and 1 with none */
  if (c < 1 || deep > 5 || !same_word(w, c - 1 - same_word(w, c - 1, "struct"), "record") || !sign(w, c + 1, '(')) return false;
  for (int a = c + 2, z = closing(w, c + 1, w->n), e; a < z; a = e + 1) {
    e = comma_between(w, a, z);
    if (same_word(w, a, "decimal") && (e == a + 2 || sign(w, a + 1, '?') || sign(w, a + 2, '='))) return true;
    int t = sign(w, a, 'a') ? class_named(w, word_at(w, a)) : -1;
    if (t >= 0 && t != c && !sign(w, a + 1, '[') && holds_decimal(w, t, deep + 1)) return true;
  }
  return false;
}
static char *same_said(Words *w, char *T) { /* Same_Item.Of, which is made when it is first asked for */
  int c = class_named(w, T);
  if (!holds_decimal(w, c, 0) || same_word(w, c - 2, "abstract")) return 0;
  for (int k = 1; k + 2 < w->n; k++) if ((same_word(w, k, "class") || same_word(w, k, "record")) && base_of(w, k + 1) == c) return 0; /* what it is has to be the same too */
  for (int q = 1; q < w->n; q++) if ((same_word(w, q, "operator") || same_word(w, q, "Equals")) && !of_it(w, q) && class_around(w, q) && eq(class_around(w, q), T)) return 0;
  return fmt("Same%sAs", T);
}
static char *same_made(Words *w, char *T, char *text) { /* and what it does */
  char *S = same_said(w, T);
  if (class_named(w, S) >= 0) return text;
  int c = class_named(w, T);
  Buf b = {0};
  put(&b, fmt("%s\nstatic class %s{public static bool Both%s(%s? a,%s? b){if(a==null||b==null)return a==null&&b==null;return ", text, S, T, T, T));
  for (int a = c + 2, z = closing(w, c + 1, w->n), e; a < z; a = e + 1) {
    e = comma_between(w, a, z);
    int q = find_sign(w, a, e, '=');
    put(&b, fmt("%sa.%s==b.%s", a > c + 2 ? "&&" : "", word_at(w, q - 1), word_at(w, q - 1)));
  }
  put(&b, ";}}\n");
  return b.p;
}
static char *same_items(Words *w, int from, int to) { /* a==b, a.Equals(b), xs.Contains(b) */
  for (int i = from + 1; i + 2 < to; i++) {
    bool eq_ = pair(w, i, "==") && !sign(w, i - 1, '=') && !sign(w, i - 1, '!'), ne = pair(w, i, "!=");
    if (eq_ || ne) {
      int a = value_start(w, i), e = value_end(w, i + 2 + same_word(w, i + 2, "new"), w->n);
      if (a < 1 || e <= i + 2 || same_word(w, i - 1, "null") || same_word(w, i + 2, "null") || same_word(w, i - 1, "operator")) continue;
      if (same_word(w, a - 1, "new")) a--;
      char *T = guess(w, a, i);
      if (!T || class_named(w, no_ask(T)) < 0 || !same_said(w, T = no_ask(T)) || strchr(".", w->w[a - 1].k)) continue;
      char *U = guess(w, i + 2, e);
      if (!U || !eq(no_ask(U), T)) continue;
      nhabits = 0;
      cut_words(w, a, e, fmt("%s%s.Both%s(%s,%s)", ne ? "!" : "", same_said(w, T), T, part(w, a, i), part(w, i + 2, e)));
      return same_made(w, T, with_habits(w->s));
    }
    if (!sign(w, i, '.') || !in_words(w, i + 1, (const char *const[]){"Equals", "Contains", "IndexOf", 0}) || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i), c = closing(w, i + 2, w->n);
    if (a < 1 || c >= w->n || c == i + 3 || next_comma(w, i + 3, c) < c) continue;
    if (same_word(w, a - 1, "new")) a--;
    char *T = guess(w, a, i), *E;
    if (!T) continue;
    T = no_ask(T);
    nhabits = 0;
    if (same_word(w, i + 1, "Equals")) {
      if (class_named(w, T) < 0 || !same_said(w, T)) continue;
      cut_words(w, a, c + 1, fmt("%s.Both%s(%s,%s)", same_said(w, T), T, part(w, a, i), part(w, i + 3, c)));
      return same_made(w, T, with_habits(w->s));
    }
    if (!(E = each_of(T)) || class_named(w, E = no_ask(E)) < 0 || !same_said(w, E) || !plain_path(w, i + 3, c) * !same_word(w, i + 3, "new")) continue;
    char *it = free_name(w, "each_");
    cut_words(w, i + 1, c + 1, fmt("%s(%s=>%s.Both%s(%s,%s))", same_word(w, i + 1, "Contains") ? "Any" : has_front(T, "List<") ? "FindIndex" : "ToList().FindIndex", it, same_said(w, E), E, it, same_word(w, i + 3, "new") && sign(w, i + 4, '(') ? fmt("new %s%s", E, part(w, i + 4, c)) : part(w, i + 3, c)));
    return same_made(w, E, with_habits(w->s));
  }
  if (from == 1) for (int i = 3; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '{')) {
    char *now = in_holes(w, i, same_items);
    if (now) return now;
  }
  return 0;
}
static char *field_class_;
static bool stands_behind(Words *w, char *D, char *C) { /* D is C, or has it behind it */
  int d = D ? class_named(w, D) : -1;
  for (int turn = 0; d >= 0 && turn < 9; d = base_of(w, d), turn++) if (same_word(w, d, C)) return true;
  return false;
}
static char *other_field_in(Words *w, int from, int to) { /* count of this class, and not the variable count of one of its functions */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int i = from; i < to; i++) {
    if (!same_word(w, i, name_was_) || (sign(w, i + 1, ':') && strchr("(,", w->w[i - 1].k))) continue;
    char *D = class_around(w, i);
    if (!stands_behind(w, D, field_class_) || (!eq(D, field_class_) && own_place(w, class_named(w, D), name_was_) >= 0)) continue;
    if (of_it(w, i)) {
      char *T = same_word(w, i - 2, "this") ? field_class_ : guess(w, value_start(w, i - 1), i - 1);
      if (T && (same_word(w, i - 2, "base") || stands_behind(w, no_ask(T), field_class_))) cut_words(w, i, i + 1, name_is_);
      continue;
    }
    int g = around_it(f, n, i);
    for (int q = 0; q < n && g < 0; q++) if (i > f[q].o && i < f[q].open) g = q;
    bool own = false;
    if (g >= 0) for (int q = f[g].o; q < f[g].end && !own; q++) own = same_word(w, q, name_was_) && !of_it(w, q) && !(q >= from && q < to && from > 1) && ((sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"return", "in", "is", "not", "and", "or", "else", "case", "when", "ref", "await", "throw", 0})) || (strchr(">]?", w->w[q - 1].k) && !pair(w, q - 2, "=>") && strchr(",)=;", w->w[q + 1].k) && !pair(w, q + 1, "==")) || pair(w, q + 1, "=>"));
    if (!own) cut_words(w, i, i + 1, name_is_);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *field_behind(Words *w) { /* class Bag:ICounter{int count;public int Count=>count;}: int countIn;public int Count=>countIn;. small letters would make one of the two */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !(sign(w, i - 1, 'a') || strchr(">]?", w->w[i - 1].k)) || !isupper((unsigned char)w->s[w->w[i].from])) continue;
    int at = pair(w, i + 1, "=>") && sign(w, i + 4, ';') ? i + 3 : sign(w, i + 1, '{') && same_word(w, i + 2, "get") && pair(w, i + 3, "=>") && sign(w, i + 6, ';') ? i + 5 : sign(w, i + 1, '{') && same_word(w, i + 2, "get") && sign(w, i + 3, '{') && same_word(w, i + 4, "return") && sign(w, i + 6, ';') ? i + 5 : -1;
    if (at < 0 || !sign(w, at, 'a') || !eq(small_name(word_at(w, i)), small_name(word_at(w, at))) || same_word(w, at, word_at(w, i))) continue;
    char *C = class_around(w, i);
    int k = C ? class_named(w, C) : -1, d = k < 0 ? -1 : own_place(w, k, word_at(w, at)), h = k + 1;
    if (d < 0 || !same_word(w, k - 1, "class")) continue;
    if (sign(w, h, '(')) h = closing(w, h, w->n) + 1;
    bool asked = sign(w, h, ':') || anywhere(w, header_start(w, k), k, "abstract");
    for (int q = 1; q + 1 < w->n && !asked; q++) asked = same_word(w, q, "class") && base_of(w, q + 1) == k;
    if (!asked || anywhere(w, header_start(w, d), d, "public")) continue;
    field_class_ = C;
    name_was_ = word_at(w, at);
    name_is_ = fmt("%sIn", name_was_);
    if (own_place(w, k, name_is_) >= 0) name_is_ = fmt("%sHeld", name_was_);
    for (int q = 3; q < w->n; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && anywhere(w, q, q + 1, name_was_)) { char *now = in_holes(w, q, other_field_in); if (now) return now; }
    return other_field_in(w, 1, w->n);
  }
  return 0;
}
static char *last_of_call(Words *w) { /* f()+All(2).Last(): f()+Ends.LastOfInt(All(2)), where nothing can stand in front of the statement */
  for (int i = 3; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Last", "First", "ElementAt", 0}) || !of_it(w, i) || !sign(w, i - 2, ')') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    bool at = same_word(w, i, "ElementAt");
    if (a < 2 || c >= w->n || at != (c > i + 2) || !sign(w, a, 'a') || same_word(w, a - 1, "new") || of_it(w, a)) continue;
    int o = opens_at(w, i - 3), s = its_statement(w, i); /* F(...) of the program and nothing behind it */
    bool own = false, before = false;
    for (int q = 1; q < w->n && !own; q++) own = same_word(w, q, word_at(w, o - 1)) && sign(w, q + 1, '(') && !of_it(w, q) && (sign(w, q - 1, '>') || sign(w, q - 1, ']'));
    if (!own || !plain_path(w, a, o) || s < 0) continue;
    for (int k = s; k < a; k++) before |= sign(w, k, '(') && !(same_word(w, k - 1, "WriteLine") || same_word(w, k - 1, "Write"));
    char *T = guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0;
    if (!before || !E || strchr(E, '(') || eq(no_ask(T), "string")) continue;
    if (isupper((unsigned char)*E) && (!E[1] || (*E == 'T' && isupper((unsigned char)E[1]))) && class_named(w, E) < 0) continue; /* the T of a class that has no kind yet */
    char *F = fmt("%sOf%s", word_at(w, i), type_name_of(no_ask(T)));
    nhabits = 0;
    cut_words(w, a, c + 1, fmt("EndsOf.%s(%s%s)", F, part(w, a, i - 1), at ? fmt(",%s", part(w, i + 2, c)) : ""));
    char *now = with_habits(w->s), *does = fmt("public static %s %s(%s all%s){return all.%s(%s);}", E, F, no_ask(T), at ? ",int at" : "", word_at(w, i), at ? "at" : "");
    if (strstr(w->s, fmt(" %s(", F))) return now;
    Words y = words_of(now);
    int k = class_named(&y, "EndsOf");
    if (k < 0) return fmt("%s\nstatic class EndsOf{%s}\n", now, does);
    nhabits = 0;
    cut_words(&y, k + 2, k + 2, does);
    return with_habits(y.s);
  }
  return 0;
}
static char *counted_while(Words *w) { /* while(go&&n++<5){...}: while(true){if(!(go))break;var was_=n;n++;if(!(was_<5))break;...} */
  for (int i = 2; i + 6 < w->n; i++) {
    if (!same_word(w, i, "while") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), at = -1, many = 0;
    if (c + 1 >= w->n || sign(w, c + 1, ';')) continue; /* do{...}while(...); */
    bool plain = true, several = false;
    for (int k = i + 2, d = 0; k < c; k++) {
      if (strchr("([{", w->w[k].k)) d++;
      if (strchr(")]}", w->w[k].k)) d--;
      if (pair(w, k, "++") || pair(w, k, "--")) { many++; at = k; plain &= d == 0; k++; }
      if (d) continue;
      several |= pair(w, k, "&&");
      plain &= !pair(w, k, "||") && !sign(w, k, '?') && !pair(w, k, "=>");
    }
    if (many != 1 || !plain || !several) continue;
    int a = at, b = at + 2;
    while (a > i + 2 && !pair(w, a - 2, "&&")) a--;
    while (b < c && !pair(w, b, "&&")) b++;
    bool front = a == at;
    int x = front ? at + 2 : at - 1, e = statement_end(w, c + 1, w->n);
    if (!sign(w, x, 'a') || (!front && x != a) || (front ? x + 1 : at + 2) >= b || word_in(w, front ? x + 1 : at + 2, b, word_at(w, x))) continue;
    char *X = word_at(w, x), *was = free_name(w, "was_");
    Buf t = {0};
    put(&t, "while(true){");
    if (a > i + 2) put(&t, fmt("if(!(%s))break;", part(w, i + 2, a - 2)));
    put(&t, front ? fmt("%s%s;if(!(%s))break;", X, part(w, at, at + 2), part(w, x, b)) : fmt("var %s=%s;%s%s;if(!(%s%s))break;", was, X, X, part(w, at, at + 2), was, part(w, at + 2, b)));
    if (b < c) put(&t, fmt("if(!(%s))break;", part(w, b + 2, c)));
    nhabits = 0;
    cut_words(w, i, c + 1, t.p);
    cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *place_first(Words *w) { /* f(new Bag{["a"]=1}): var filled_=new Bag{["a"]=1};f(filled_) */
  for (int i = 3; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a')) continue;
    int at = class_named(w, word_at(w, i + 1)), o = sign(w, i + 2, '(') ? closing(w, i + 2, w->n) + 1 : i + 2;
    if (at < 0 || !sign(w, o, '{') || !sign(w, o + 1, '[')) continue;
    int c = closing(w, o, w->n), s = its_statement(w, i), b = find_sign(w, at, w->n, '{');
    if (s < 0 || c >= w->n || bare_place(w, s) || !word_in(w, b, closing(w, b, w->n), "this") || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", "if", 0})) continue;
    if (sign(w, i - 1, '=') && sign(w, i - 2, 'a') && sign(w, c + 1, ';') && (i - 3 < s || (sign(w, i - 3, 'a') && i - 3 == s))) continue; /* filled_by_place takes it */
    bool plain = true;
    for (int k = s; k < i; k++) plain &= !pair(w, k, "=>") && !sign(w, k, '?') && !pair(w, k, "&&") && !pair(w, k, "||") && !(sign(w, k, ')') && !in_words(w, opens_at(w, k - 1) - 1, (const char *const[]){"Add", "Append", "Write", "WriteLine", 0}));
    if (!plain) continue;
    char *x = free_name(w, "filled_");
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s;", x, part(w, i, c + 1)));
    cut_words(w, i, c + 1, x);
    return with_habits(w->s);
  }
  return 0;
}
static char *way_fields(Words *w) { /* public Func<int,bool> Work{get;init;}=x=>x>0;: a field */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Func", "Action", "Predicate", "Comparison", 0}) || of_it(w, i)) continue;
    int t = whole_type(w, i, w->n);
    t += sign(w, t, '?');
    if (t <= i || !sign(w, t, 'a') || !sign(w, t + 1, '{') || !same_word(w, t + 2, "get") || !sign(w, t + 3, ';')) continue;
    int c = closing(w, t + 1, w->n);
    if (sign(w, c + 1, '=') && !pair(w, c + 1, "=>")) cut_words(w, t + 1, c + 1, "");
    i = t;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *other_words(Words *w) { /* xs.Chunk(3): xs.chunks(3)   Enum.Parse<Level>(s,ignoreCase:true)   s.PadLeft(9,fill): Filled.FillLeft(s,9,fill) */
  bool fills = false;
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (same_word(w, i, "ignoreCase") && sign(w, i + 1, ':') && sign(w, i - 1, ',')) { cut_words(w, i, i + 2, ""); continue; }
    if (!of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n);
    if (a < 0 || c >= w->n) continue;
    if (in_words(w, i, (const char *const[]){"MaxBy", "MinBy", 0}) && sign(w, i + 2, 'a') && pair(w, i + 3, "=>") && !sign(w, i + 5, '{')) { /* l=>l.Level: l=>(int)(l.Level) */
      char *T = lambda_gives(w, i + 2, c);
      int e = T ? class_named(w, T) : -1;
      if (e > 0 && same_word(w, e - 1, "enum") && next_comma(w, i + 2, c) == c) cut_words(w, i + 5, c, fmt("(int)(%s)", part(w, i + 5, c)));
      continue;
    }
    if (same_word(w, i, "Chunk") && c > i + 2) {
      char *T = guess(w, a, i - 1);
      if (T && class_named(w, no_ask(T)) >= 0) continue;
      cut_words(w, i, i + 1, T && eq(no_ask(T), "string") ? "ToCharArray().chunks" : "chunks");
      continue;
    }
    if (!same_word(w, i, "PadLeft") && !same_word(w, i, "PadRight")) continue;
    int m = next_comma(w, i + 2, c);
    if (m >= c || sign(w, m + 1, '\'')) continue;
    bool within = false; /* one at a time: a.PadLeft(n,x).PadRight(n,x) */
    for (int k = a; k < c && !within; k++) within = k != i && (same_word(w, k, "PadLeft") || same_word(w, k, "PadRight")) && !(sign(w, k + 1, '(') && sign(w, next_comma(w, k + 2, closing(w, k + 1, w->n)) + 1, '\''));
    if (within) continue;
    cut_words(w, a, c + 1, fmt("Filled.%s(%s,%s)", same_word(w, i, "PadLeft") ? "FillLeft" : "FillRight", part(w, a, i - 1), part(w, i + 2, c)));
    fills = true;
    i = c;
  }
  if (!nhabits) return 0;
  char *t = with_habits(w->s);
  return !fills || !t || strstr(t, "static class Filled{") ? t : fmt("%s\nstatic class Filled{public static string FillLeft(string s,int width,char fill){if(s.Length>=width)return s;return new string(fill,width-s.Length)+s;}public static string FillRight(string s,int width,char fill){if(s.Length>=width)return s;return s+new string(fill,width-s.Length);}}\n", t);
}
static char *pair_bodies(Words *w) { /* Spot(int n,Size z)=>(N,Z)=(n,z);: {(N,Z)=(n,z);} */
  nhabits = 0;
  for (int i = 1; i + 5 < w->n; i++) {
    if (!sign(w, i, ')') || !pair(w, i + 1, "=>") || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n), o = opens_at(w, i - 1), z = find_sign(w, i, w->n, ';');
    if (!sign(w, c + 1, '=') || strchr("=>", w->w[c + 2].k) || !sign(w, o - 1, 'a') || !strchr("a>]?", w->w[o - 2].k) || z >= w->n || !class_around(w, i) || !*class_around(w, i)) continue;
    cut_words(w, i + 1, z + 1, fmt("{%s;}", part(w, i + 3, z)));
    i = z;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *tables_said(Words *w) { /* int[,] cost={{1,5},{2,3}};: new int[,]{{1,5},{2,3}} */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) if (sign(w, i, 'a') && sign(w, i + 1, '[') && sign(w, i + 2, ',') && sign(w, i + 3, ']') && sign(w, i + 4, 'a') && sign(w, i + 5, '=') && sign(w, i + 6, '{') && class_around(w, i) && *class_around(w, i)) cut_words(w, i + 6, i + 6, fmt("new %s[,]", word_at(w, i)));
  return nhabits ? with_habits(w->s) : 0;
}
static char *pairs_of_lists(Words *w) { /* (groups,flush) switch{(_,true)=>1,([4,..],_)=>2,_=>3}: (flush)?1:(groups is [4,..])?2:3 */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !sign(w, i - 1, ')')) continue;
    int o = opens_at(w, i - 2), c = closing(w, i + 1, w->n), many = 0, of[8][2];
    if (o < 1 || c >= w->n || (sign(w, o - 1, 'a') && !in_words(w, o - 1, (const char *const[]){"return", "in", 0}))) continue;
    bool plain = true, lists = false;
    for (int a = o + 1; a < i - 1 && plain; many++) {
      int e = next_comma(w, a, i - 1);
      if (many == 8 || !plain_path(w, a, e)) { plain = false; break; }
      of[many][0] = a; of[many][1] = e;
      a = e + 1;
    }
    if (!plain || many < 2) continue;
    for (int k = i + 2; k < c; k++) lists |= sign(w, k, '[') && strchr("(,", w->w[k - 1].k);
    if (!lists) continue;
    Buf b = {0};
    put(&b, "(");
    bool ended = false;
    for (int a = i + 2; a < c && plain; ) {
      int e = next_comma(w, a, c), m = a;
      while (m < e && !pair(w, m, "=>")) m = strchr("([{", w->w[m].k) ? closing(w, m, e) + 1 : m + 1;
      if (m >= e || ended || same_word(w, m + 2, "throw")) { plain = false; break; }
      char *gives = part(w, m + 2, e);
      if (same_word(w, a, "_") && a + 1 == m) { put(&b, gives); ended = true; a = e + 1; continue; }
      int z = sign(w, a, '(') ? closing(w, a, m) : m, n = 0;
      if (z >= m || (z + 1 < m && !same_word(w, z + 1, "when"))) { plain = false; break; }
      Buf t = {0};
      put(&t, "");
      for (int p = a + 1; p < z && plain; n++) {
        int pe = next_comma(w, p, z);
        if (n >= many) { plain = false; break; }
        char *x = part(w, of[n][0], of[n][1]), *and_ = t.n ? "&&" : "";
        for (int k = p; k < pe; k++) plain &= !same_word(w, k, "var") && !(sign(w, k, 'a') && sign(w, k + 1, 'a') && !in_words(w, k, (const char *const[]){"not", "or", "and", 0}) && !in_words(w, k + 1, (const char *const[]){"or", "and", 0}));
        if (same_word(w, p, "_") && pe == p + 1) ;
        else if (same_word(w, p, "true") && pe == p + 1) put(&t, fmt("%s%s", and_, x));
        else if (same_word(w, p, "false") && pe == p + 1) put(&t, fmt("%s!%s", and_, x));
        else put(&t, fmt("%s%s is %s", and_, x, part(w, p, pe)));
        p = pe + 1;
      }
      if (n != many) plain = false;
      if (z + 1 < m) put(&t, fmt("%s(%s)", t.n ? "&&" : "", part(w, z + 2, m)));
      if (!t.n) { put(&b, gives); ended = true; if (e < c - 1) plain = false; }
      else put(&b, fmt("(%s)?%s:", t.p, gives));
      a = e + 1;
    }
    if (!plain || !ended) continue;
    put(&b, ")");
    nhabits = 0;
    cut_words(w, o, c + 1, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static bool case_of(Words *w, const char *T, const char *x) { /* is x a case of the enum T? */
  int k = class_named(w, T);
  if (k < 1 || !same_word(w, k - 1, "enum")) return false;
  int o = find_sign(w, k, w->n, '{');
  for (int a = o + 1, c = closing(w, o, w->n); a < c; a = next_comma(w, a, c) + 1) if (same_word(w, a, x)) return true;
  return false;
}
static char *kind_in(Words *w, int from, int to) { /* {(Rank<=Rank.Ten?1:2)} where Rank Rank{get;}: this.Rank<=Rank.Ten */
  nhabits = 0;
  char *C = class_around(w, from);
  int c = C ? class_named(w, C) : -1;
  for (int i = from; i < to && c >= 0; i++) {
    if (!sign(w, i, 'a') || of_it(w, i) || !isupper((unsigned char)*word_at(w, i)) || sign(w, i + 1, '(')) continue;
    char *T = word_at(w, i);
    int k = class_named(w, T);
    if (k < 1 || !same_word(w, k - 1, "enum") || own_place(w, c, T) < 0) continue;
    if (sign(w, i + 1, '.') && sign(w, i + 2, 'a') && case_of(w, T, word_at(w, i + 2))) continue;
    if (sign(w, i - 1, '(') && sign(w, i + 1, ')') && strchr("a(0", w->w[i + 2 < w->n ? i + 2 : i].k) && !in_words(w, i + 2, (const char *const[]){"is", "switch", "and", "or", 0})) continue; /* (Rank)3 */
    if (sign(w, i - 1, '<')) continue;
    cut_words(w, i, i, "this.");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *kinds_in_texts(Words *w) {
  for (int i = 1; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *now = in_holes(w, i, kind_in); if (now) return now; }
  return 0;
}
static char *sets_and_gives(Words *w) { /* Func<int> f=()=>n+=by;  return x=>sum+=x; xs.Select(x=>sum+=x): ()=>{n+=by;return n;} */
  nhabits = 0;
  for (int i = 2; i + 4 < w->n; i++) {
    if (!pair(w, i, "=>") || !sign(w, i + 2, 'a')) continue;
    int p = path_end(w, i + 2) + 1, e = lambda_end(w, i + 2, w->n), b = sign(w, i - 1, ')') ? opens_at(w, i - 2) : i - 1;
    if (e >= w->n || p >= e || !((strchr("+-*/%", w->w[p].k) && sign(w, p + 1, '=')) || (sign(w, p, '=') && !strchr("=>", w->w[p + 1].k)))) continue;
    bool gives = false;
    if (same_word(w, b - 1, "return")) { /* of a function that gives a Func */
      int h = b - 1;
      for (int d = 0; h > 0; h--) { if (sign(w, h, '}')) d++; if (sign(w, h, '{') && d-- == 0 && sign(w, h - 1, ')') && !in_words(w, opens_at(w, h - 2) - 1, (const char *const[]){"if", "for", "foreach", "while", "switch", "using", "lock", "catch", 0})) break; }
      int name = h > 0 ? opens_at(w, h - 2) - 1 : -1;
      if (name > 0) for (int k = header_start(w, name); k < name; k++) gives |= same_word(w, k, "Func");
    } else if (sign(w, b - 1, '=') && sign(w, b - 2, 'a')) for (int k = header_start(w, b - 2); k < b - 2; k++) gives |= same_word(w, k, "Func");
    else gives = sign(w, b - 1, '(') && of_it(w, b - 2) && in_words(w, b - 2, (const char *const[]){"Select", "Sum", "Max", "Min", 0});
    if (!gives) continue;
    char *x = part(w, i + 2, p);
    cut_words(w, i + 2, e, fmt("{%s;return %s;}", part(w, i + 2, e), x));
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *base_values(Words *w) { /* class B:A{override string Sound=>base.Sound+"!";}: SoundOfA(), a function that A has now with what its Sound is */
  for (int i = 2; i + 1 < w->n; i++) {
    if (!sign(w, i, 'a') || !of_it(w, i) || !same_word(w, i - 2, "base") || sign(w, i + 1, '(')) continue;
    char *C = class_around(w, i), *P = word_at(w, i);
    int c = C ? class_named(w, C) : -1, at = -1;
    for (int deep = 0; c >= 0 && deep < 9 && at < 0; deep++) { c = base_of(w, c); if (c >= 0) at = own_place(w, c, P); }
    if (at < 0) continue;
    int t = header_start(w, at), e;
    while (in_words(w, t, (const char *const[]){"public", "protected", "internal", "virtual", "override", "sealed", "abstract", 0})) t++;
    if (t >= at) continue;
    char *body;
    if (pair(w, at + 1, "=>")) { e = find_sign(w, at, w->n, ';') + 1; body = fmt("{return %s;}", part(w, at + 3, e - 1)); }
    else if (sign(w, at + 1, '{') && same_word(w, at + 2, "get") && (sign(w, at + 3, '{') || pair(w, at + 3, "=>"))) {
      int z = sign(w, at + 3, '{') ? closing(w, at + 3, w->n) + 1 : find_sign(w, at + 3, w->n, ';') + 1;
      body = sign(w, at + 3, '{') ? part(w, at + 3, z) : fmt("{return %s;}", part(w, at + 5, z - 1));
      e = closing(w, at + 1, w->n) + 1;
    } else continue;
    char *F = fmt("%sOf%s", P, word_at(w, c));
    bool there = anywhere(w, 0, w->n, F);
    nhabits = 0;
    if (!there) cut_words(w, e, e, fmt("public %s %s()%s", part(w, t, at), F, body));
    cut_words(w, i - 2, i + 1, fmt("%s()", F));
    return with_habits(w->s);
  }
  return 0;
}
static char *pairs_handed_out(Words *w) { /* IEnumerable<KeyValuePair<string,int>> Low()=>stock.Where(p=>p.Value<5);: stock.Select(p_=>new KeyValuePair<string,int>(p_.Key,p_.Value)).Where(...) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    int t = -1;
    for (int q = f[k].type; q < f[k].name && t < 0; q++) if (same_word(w, q, "KeyValuePair") && sign(w, q + 1, '<')) t = q;
    if (t < 0) continue;
    char *T = part(w, t, whole_type(w, t, w->n));
    for (int i = f[k].open; i < f[k].end; i++) {
      bool arrow = i == f[k].open && pair(w, i, "=>");
      if (!arrow && !(same_word(w, i, "return") && around_it(f, n, i) == k)) continue;
      int a = i + (arrow ? 2 : 1), e = a;
      while (e + 2 < f[k].end && sign(w, e, 'a') && sign(w, e + 1, '.') && sign(w, e + 2, 'a') && !sign(w, e + 3, '(')) e += 2;
      if (!sign(w, a, 'a') || !sign(w, e + 1, '.') || !sign(w, e + 2, 'a') || !sign(w, e + 3, '(')) continue;
      char *M = guess(w, a, e + 1);
      if (!M || !a_map(no_ask(M)) || same_word(w, e + 4, "p_")) continue;
      nhabits = 0;
      cut_words(w, e + 1, e + 1, fmt(".Select(p_=>new %s(p_.Key,p_.Value))", T));
      return with_habits(w->s);
    }
  }
  return 0;
}
static bool a_way_of(Words *w, int c, char *F) { /* has the class whose name stands at c a function F? */
  int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
  for (int k = o + 1; k < z; k++) {
    if (same_word(w, k, F) && sign(w, k + 1, '(') && !of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && !in_words(w, k - 1, (const char *const[]){"return", "new", "in", "else", 0})) return true;
    if (strchr("({", w->w[k].k)) k = closing(w, k, z);
  }
  return false;
}
static char *constants_with_fields(Words *w) { /* class J{public static readonly J One=new J(){K=1};}: One=J.OneMade(), a function that gives it. Std=Made(): Std=J.Made() */
  int m = -1;
  for (int i = 1; i + 1 < w->n && m < 0; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(')) m = i;
  char *home = m < 0 ? 0 : class_around(w, m);
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "static") || !same_word(w, i + 1, "readonly")) continue;
    int q = whole_type(w, i + 2, w->n), z = find_sign(w, i, w->n, ';');
    char *C = class_around(w, i);
    int c = C ? class_named(w, C) : -1;
    if (q <= i + 2 || !sign(w, q, 'a') || !sign(w, q + 1, '=') || c < 1 || z >= w->n || (home && eq(C, home))) continue;
    int v = q + 2, n = same_word(w, v, "new") && sign(w, v + 1, 'a') ? class_named(w, word_at(w, v + 1)) : -1;
    if (n > 0 && same_word(w, n - 1, "class")) {
      int o = sign(w, v + 2, '(') ? closing(w, v + 2, w->n) + 1 : v + 2;
      if (!sign(w, o, '{') || !sign(w, o + 1, 'a') || !sign(w, o + 2, '=') || closing(w, o, w->n) != z - 1) continue;
      char *F = free_name(w, fmt("%sMade", word_at(w, q)));
      nhabits = 0;
      cut_words(w, v, z + 1, fmt("%s.%s();public static %s %s(){return %s;}", C, F, part(w, i + 2, q), F, part(w, v, z)));
      return with_habits(w->s);
    }
    if (sign(w, v, 'a') && !same_word(w, v, "new") && sign(w, v + 1, '(') && closing(w, v + 1, w->n) == z - 1 && class_named(w, no_ask(part(w, i + 2, q))) > 0 && a_way_of(w, c, word_at(w, v))) {
      nhabits = 0;
      cut_words(w, v, v, fmt("%s.", C));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *added_by_one(Words *w) { /* new Bag{3,5} of the program: var b=new Bag();b.Add(3);b.Add(5); */
  for (int i = 3; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a')) continue;
    int at = class_named(w, word_at(w, i + 1)), o = sign(w, i + 2, '(') ? closing(w, i + 2, w->n) + 1 : i + 2;
    if (at < 0 || !sign(w, o, '{') || sign(w, o + 1, '[') || sign(w, o + 1, '}') || (sign(w, o + 1, 'a') && sign(w, o + 2, '=')) || !a_way_of(w, at, "Add")) continue;
    int c = closing(w, o, w->n), s = its_statement(w, i);
    if (s < 0 || c >= w->n || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", 0})) continue;
    bool its = sign(w, i - 1, '=') && sign(w, i - 2, 'a') && sign(w, i - 3, 'a') && i - 3 == s && sign(w, c + 1, ';'), plain = true;
    for (int k = s; k < i && !its; k++) plain &= !pair(w, k, "=>") && !sign(w, k, '?') && !pair(w, k, "&&") && !pair(w, k, "||") && !(sign(w, k, ')') && !in_words(w, opens_at(w, k - 1) - 1, (const char *const[]){"Add", "Append", "Write", "WriteLine", 0}));
    if (!plain) continue;
    char *x = its ? word_at(w, i - 2) : free_name(w, "added_");
    Buf b = {0};
    put(&b, fmt("%s;", sign(w, i + 2, '(') ? part(w, i, o) : fmt("new %s()", word_at(w, i + 1))));
    for (int k = o + 1; k < c;) {
      int e = next_comma(w, k, c);
      if (e > k) put(&b, sign(w, k, '{') && closing(w, k, c) == e - 1 ? fmt("%s.Add(%s);", x, part(w, k + 1, e - 1)) : fmt("%s.Add(%s);", x, part(w, k, e)));
      k = e + 1;
    }
    nhabits = 0;
    if (its) cut_words(w, i, c + 2, b.p);
    else { cut_words(w, s, s, fmt("var %s=%s", x, b.p)); cut_words(w, i, c + 1, x); }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_in(Words *w) { /* double Dot(in Vec o)  Show(in a): what stands there is only read */
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) if (same_word(w, i, "in") && strchr("(,", w->w[i - 1].k) && sign(w, i + 1, 'a')) {
    if (sign(w, i - 1, '(') ? same_word(w, i - 2, "foreach") : !sign(w, opens_at(w, i - 2), '(')) continue;
    cut_words(w, i, i + 1, "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *asked_in_texts(Words *w) { /* $"{(t is Dog{Age:4} d?d.Name:"")}": var asked_=t is Dog{Age:4} d?d.Name:""; before it */
  for (int i = 3; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), " is ")) continue;
    char *t = word_at(w, i);
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", "if", 0})) continue;
    bool plain = true;
    for (int k = s; k < i; k++) plain &= !pair(w, k, "=>") && !sign(w, k, '?') && !pair(w, k, "&&") && !pair(w, k, "||") && !(sign(w, k, ')') && !in_words(w, opens_at(w, k - 1) - 1, (const char *const[]){"Add", "Append", "Write", "WriteLine", 0}));
    if (!plain) continue;
    for (int a = 2; t[a]; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0) break;
      char *x = slice(t, a + 1, cut);
      Words y = words_of(fmt("%s", x));
      int at = -1;
      for (int k = 1; k + 2 < y.n && at < 0; k++) if (same_word(&y, k, "is") && sign(&y, k + 1, 'a') && class_named(w, word_at(&y, k + 1)) > 0 && (sign(&y, k + 2, '{') || (sign(&y, k + 2, 'a') && !in_words(&y, k + 2, (const char *const[]){"and", "or", 0})))) at = k;
      bool calls = false;
      for (int k = 1; k < y.n; k++) calls |= sign(&y, k, '(') && sign(&y, k - 1, 'a') && !in_words(&y, k - 1, (const char *const[]){"is", "and", "or", "not", 0});
      if (at < 0) { if (calls) break; a = e; continue; }
      if (sign(&y, 0, '(') && closing(&y, 0, y.n) == y.n - 1) x = part(&y, 1, y.n - 1);
      if (find_sign(&y, sign(&y, 0, '('), y.n, '?') >= y.n) break;
      char *v = free_name(w, "asked_");
      nhabits = 0;
      cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, a + 1), v, t + cut));
      if (bare_place(w, s)) { int z = statement_end(w, s, w->n); cut_words(w, s, s, fmt("{var %s=%s;", v, x)); cut_words(w, z, z, "}"); }
      else cut_words(w, s, s, fmt("var %s=%s;", v, x));
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *ways_beside_cases(Words *w) { /* enum Kind{Text} and string Text(){...}: TextRead() */
  if (!anywhere(w, 0, w->n, "Main")) return 0; /* somebody in another file may call it */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 0; k < n; k++) {
    char *N = word_at(w, f[k].name);
    if (f[k].maker || !isupper((unsigned char)*N) || same_word(w, f[k].name, "Main")) continue;
    bool there = false, plain = true;
    for (int e = 1; e + 1 < w->n && !there; e++) if (same_word(w, e, "enum") && sign(w, e + 2, '{')) for (int q = e + 3, z = closing(w, e + 2, w->n); q < z; q++) there |= same_word(w, q, N) && strchr("{,", w->w[q - 1].k);
    if (!there) continue;
    char *C = class_around(w, f[k].name);
    for (int q = 1; q + 1 < w->n && plain; q++) {
      if (q != f[k].name && same_word(w, q, N) && sign(w, q + 1, '(')) plain = of_it(w, q) ? same_word(w, q - 2, "this") : class_around(w, q) && C && eq(class_around(w, q), C);
      if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && strstr(word_at(w, q), fmt("%s(", N))) plain = false;
      if (q > header_start(w, f[k].name) && q < f[k].name) plain &= !in_words(w, q, (const char *const[]){"override", "virtual", "abstract", "protected", 0});
    }
    for (int m = 0; m < n && plain; m++) plain = m == k || !same_word(w, f[m].name, N);
    if (!plain || !C || class_named(w, N) >= 0) continue; /* class Motorcycle beside VehicleSize.Motorcycle: its constructor */
    char *F = free_name(w, fmt("%sRead", N));
    nhabits = 0;
    for (int q = 1; q + 1 < w->n; q++) if (same_word(w, q, N) && class_around(w, q) && eq(class_around(w, q), C) && !(of_it(w, q) && !same_word(w, q - 2, "this")) && (sign(w, q + 1, '(') || strchr("),", w->w[q + 1].k)) && !same_word(w, q - 1, "new")) cut_words(w, q, q + 1, F);
    return with_habits(w->s);
  }
  return 0;
}
static char *lists_handed_on(Words *w) { /* _history.AsReadOnly(): _history   new Alarm(when,said.Add): new Alarm(when,one_=>said.Add(one_)) */
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!of_it(w, i)) continue;
    if (same_word(w, i, "AsReadOnly") && sign(w, i + 1, '(') && sign(w, i + 2, ')')) {
      int a = value_start(w, i - 1);
      char *T = a < 0 ? 0 : guess(w, a, i - 1);
      if (T && class_named(w, no_ask(T)) >= 0) continue;
      cut_words(w, i - 1, i + 3, "");
    } else if (in_words(w, i, (const char *const[]){"Add", "Push", "Enqueue", 0}) && strchr("),", w->w[i + 1].k)) {
      int a = value_start(w, i - 1), o = opens_at(w, i - 1);
      char *T = a < 0 ? 0 : guess(w, a, i - 1);
      if (!T || !sign(w, o, '(') || !strchr("(,", w->w[a - 1].k) || !each_of(no_ask(T)) || a_map(no_ask(T)) || has_front(no_ask(T), "IEnumerable<")) continue;
      cut_words(w, a, i + 1, fmt("one_=>%s(one_)", part(w, a, i + 1)));
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool locals_read(Words *w, int from, int to, int at, int start, const char *own, Buf *say, Buf *give, char **had, int *nhad) { /* the variables of the function that a..b reads, at the place at: ",int n" and ",n" */
  for (int k = from; k < to; k++) {
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$') {
      char *t = word_at(w, k);
      for (int a = 2; t[a]; a++) {
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        int cut = -1, e = hole_end(t, a, &cut);
        if (e < 0) return false;
        Words y = words_of(slice(t, a + 1, cut));
        for (int q = 0; q < y.n; q++) {
          char *N = word_at(&y, q);
          bool known = eq(N, own) || of_it(&y, q) || !sign(&y, q, 'a');
          for (int h = 0; h < *nhad && !known; h++) known = eq(had[h], N);
          if (known || told_before(w, at, N) <= start) continue;
          char *T = guess_text(w, at, N);
          if (!T || *nhad == 12) return false;
          had[(*nhad)++] = N; put(say, fmt(",%s %s", T, N)); put(give, fmt(",%s", N));
        }
        a = e;
      }
      continue;
    }
    if (!sign(w, k, 'a') || of_it(w, k) || same_word(w, k, own)) continue;
    char *N = word_at(w, k);
    bool known = false;
    for (int h = 0; h < *nhad && !known; h++) known = eq(had[h], N);
    int d = told_before(w, k, N);
    if (d >= from) continue; /* of the lambda itself */
    if (d > start && (changes_after(w, k))) return false;
    if (known || d <= start) continue;
    char *T = guess_text(w, at, N);
    if (!T || *nhad == 12) return false;
    had[(*nhad)++] = N; put(say, fmt(",%s %s", T, N)); put(give, fmt(",%s", N));
  }
  return true;
}
static char *put_by_way(Words *w) { /* Regex.Replace(s,@"\d+",m=>F(m.Value)): Changed(s,new Regex(@"\d+")), a function that goes over the matches */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Replace") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = value_start(w, i - 1), l = m + 1;
    bool lib = same_word(w, i - 2, "Regex") && !of_it(w, i - 2);
    if (a < 0 || c >= w->n || m >= c) continue;
    char *T = lib ? 0 : guess(w, a, i - 1), *R = lib ? 0 : part(w, a, i - 1);
    if (!lib && (!T || !eq(no_ask(T), "Regex"))) continue;
    if (lib) { int m2 = next_comma(w, m + 1, c); if (m2 >= c) continue; R = fmt("new Regex(%s)", part(w, m + 1, m2)); l = m2 + 1; }
    if (next_comma(w, l, c) < c || !sign(w, l, 'a')) continue;
    int in = around_it(f, n, i);
    if (in < 0) continue;
    bool arrow = pair(w, l + 1, "=>"), way = l + 1 == c && own_function(w, word_at(w, l)), still = word_in(w, header_start(w, f[in].name), f[in].name, "static");
    if (!arrow && !way) continue;
    char *M = arrow ? word_at(w, l) : "m_", *C = free_name(w, "Changed"), *P = free_name(w, "PieceOf"), *had[12];
    Buf say = {0}, give = {0};
    int nhad = 0;
    put(&say, ""); put(&give, "");
    if (arrow && !locals_read(w, l + 3, c, l, header_start(w, f[in].name), M, &say, &give, had, &nhad)) continue;
    char *piece = way ? fmt("%s(m_)", word_at(w, l)) : sign(w, l + 3, '{') ? fmt("%s(%s%s)", P, M, give.p) : part(w, l + 3, c);
    char *more = arrow && sign(w, l + 3, '{') ? fmt("%sstring %s(Match %s%s)%s", still ? "static " : "", P, M, say.p, part(w, l + 3, c)) : "";
    char *made = fmt("%s%sstring %s(string text_,Regex form_%s){var made_=new StringBuilder();int at_=0;foreach(Match %s in form_.Matches(text_)){made_.Append(text_.Substring(at_,%s.Index-at_));string piece_=%s;made_.Append(piece_);at_=%s.Index+%s.Value.Length;}made_.Append(text_.Substring(at_));return made_.ToString();}", more, still ? "static " : "", C, say.p, M, M, piece, M, M);
    int top = header_start(w, f[in].name);
    nhabits = 0;
    cut_words(w, top, top, made);
    cut_words(w, a, c + 1, fmt("%s(%s,%s%s)", C, part(w, i + 2, m), R, give.p));
    char *now = with_habits(w->s);
    return strstr(now, "using System.Text;") ? now : fmt("using System.Text;%s", now);
  }
  return 0;
}
static bool named_and_not(const char *t) { /* @"(?<k>\w)=(\w)": the real one counts the named ones last */
  bool named = false, other = false;
  for (int i = 0; t[i]; i++) {
    if (t[i] == '\\') { if (!t[++i]) break; continue; }
    if (t[i] == '[') { while (t[i + 1] && t[i + 1] != ']') i++; continue; }
    if (t[i] == '(' && t[i + 1] == '?' && t[i + 2] == '<' && t[i + 3] != '=' && t[i + 3] != '!') named = true;
    else if (t[i] == '(' && t[i + 1] != '?') other = true;
  }
  return named && other;
}
static char *groups_said(Words *w) { /* m.Groups[2]+"=": m.Groups[2].Value+"="   m.Groups["k"].Value: m.named("k") */
  bool mixed = false;
  for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, "Groups") && !of_it(w, k)) return 0;
  for (int k = 1; k < w->n; k++) if (sign(w, k, '"') && strstr(word_at(w, k), "(?<")) mixed |= named_and_not(word_at(w, k));
  nhabits = 0;
  for (int i = 2; i + 2 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".Groups[")) {
      char *t = word_at(w, i), *at = t, *now = "";
      bool any = false;
      while ((at = strstr(at, ".Groups["))) {
        char *e = strchr(at, ']');
        if (!e) break;
        if (at[8] == '"') { now = fmt("%s%s.named(%s)", now, slice(t, 0, (int)(at - t)), slice(at, 8, (int)(e - at))); t = e + 1 + (strncmp(e + 1, ".Value", 6) ? 0 : 6); any = true; }
        else if (mixed && at[8] != '0') { now = fmt("%s%s.GroupsAsNamed[", now, slice(t, 0, (int)(at - t))); t = at + 8; any = true; }
        else if (e[1] != '.') { now = fmt("%s%s.Value", now, slice(t, 0, (int)(e + 1 - t))); t = e + 1; any = true; }
        at = e + 1;
      }
      if (any) cut_words(w, i, i + 1, fmt("%s%s", now, t));
      continue;
    }
    if (!same_word(w, i, "Groups") || !of_it(w, i) || !sign(w, i + 1, '[')) continue;
    int e = closing(w, i + 1, w->n);
    if (e + 1 >= w->n) continue;
    bool value = sign(w, e + 1, '.') && same_word(w, e + 2, "Value");
    if (sign(w, i + 2, '"') && e == i + 3 && (value || !sign(w, e + 1, '.'))) cut_words(w, i, value ? e + 3 : e + 1, fmt("named(%s)", word_at(w, i + 2)));
    else if (mixed && !same_word(w, i + 2, "0")) cut_words(w, i, i + 1, "GroupsAsNamed"); /* not known here: it is refused */
    else if (!sign(w, e + 1, '.')) cut_words(w, e + 1, e + 1, ".Value");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *tables_in_tables(Words *w) { /* new Dictionary<string,Dictionary<string,int>>{["a"]=new Dictionary<string,int>{["x"]=1}}: var table_=new Dictionary<string,int>{["x"]=1}; before it */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 4; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !in_words(w, i + 1, (const char *const[]){"Dictionary", "SortedDictionary", 0}) || !sign(w, i + 2, '<')) continue;
    int e = whole_type(w, i + 1, w->n), b = sign(w, e, '(') && sign(w, e + 1, ')') ? e + 2 : e;
    if (e <= i + 1 || !sign(w, b, '{') || sign(w, b + 1, '}')) continue;
    if (b > e) { nhabits = 0; cut_words(w, e, b, ""); return with_habits(w->s); } /* new Dictionary<string,int>(){...}: the () says nothing */
    bool in = sign(w, i - 1, '=') && sign(w, i - 2, ']');
    int o = opens_at(w, i - 1), s = its_statement(w, o), c = closing(w, b, w->n);
    while (s > 1 && sign(w, s - 1, '{') && strchr(">=", w->w[s - 2].k)) s = its_statement(w, s - 1); /* ["a"]= is no statement here */
    while (s > 1 && sign(w, s - 1, '{') && sign(w, s - 2, ')') && same_word(w, opens_at(w, s - 3) - 1, "new") == false && sign(w, opens_at(w, s - 3) - 1, '>')) s = its_statement(w, s - 1);
    int k_ = around_it(f, n, i);
    if (k_ < 0 || !sign(w, f[k_].open, '{') || s <= f[k_].open) continue;
    if (!in || !sign(w, o, '{') || c >= w->n || s < 0 || s >= o || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", 0})) continue;
    bool plain = true; /* nothing before it does anything */
    for (int k = s; k < i; k++) plain &= !pair(w, k, "=>") && !sign(w, k, '?') && !pair(w, k, "&&") && !pair(w, k, "||") && !pair(w, k, "++") && !pair(w, k, "--") && !(sign(w, k, ')') && !in_words(w, opens_at(w, k - 1) - 1, (const char *const[]){"Add", "Append", "Write", "WriteLine", 0}) && !sign(w, opens_at(w, k - 1) - 1, '>'));
    if (!plain) continue;
    char *x = free_name(w, "table_");
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s;", x, part(w, i, c + 1)));
    cut_words(w, i, c + 1, x);
    return with_habits(w->s);
  }
  return 0;
}
static char *inner_table_ways(Words *w) { /* d.Select(s=>s.Value.OrderBy(p=>p.Key).Select(p=>p.Value)) of tables in a table: d.Select(s=>InnerOf(s.Value)) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 5; i + 6 < w->n; i++) {
    if (!same_word(w, i, "Value") || !of_it(w, i) || !sign(w, i - 2, 'a') || of_it(w, i - 2) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(') || !sign(w, i + 4, 'a') || !pair(w, i + 5, "=>")) continue;
    int a = i - 2, in = around_it(f, n, i), l = -1;
    char *X = word_at(w, a);
    if (in < 0) continue;
    for (int k = a - 1; k > f[in].open && l < 0; k--) if (same_word(w, k, X) && !of_it(w, k) && pair(w, k + 1, "=>")) l = k;
    if (l < 0 || lambda_end(w, l + 3, w->n) < i) continue;
    char *M = guess(w, a, i + 1);
    if (!M || !a_map(no_ask(M))) continue;
    int e = i + 1;
    while (sign(w, e, '.') && sign(w, e + 1, 'a')) e = sign(w, e + 2, '(') ? closing(w, e + 2, w->n) + 1 : e + 2;
    char *T = guess(w, a, e), *had[12];
    if (!T || strchr(T, '(') || e >= w->n) continue;
    bool other = false;
    for (int k = i + 1; k < e; k++) other |= anywhere(w, k, k + 1, X) && !of_it(w, k);
    Buf say = {0}, give = {0};
    int nhad = 0;
    put(&say, ""); put(&give, "");
    if (other || !locals_read(w, i + 1, e, l, header_start(w, f[in].name), X, &say, &give, had, &nhad)) continue;
    bool many = has_front(T, "IEnumerable<") || has_front(T, "IOrderedEnumerable<"), still = word_in(w, header_start(w, f[in].name), f[in].name, "static");
    if (many) T = fmt("List<%s>", each_of(T));
    char *F = free_name(w, "InnerOf");
    int top = header_start(w, f[in].name);
    nhabits = 0;
    cut_words(w, top, top, fmt("%s%s %s(%s of_%s){return of_%s%s;}", still ? "static " : "", T, F, no_ask(M), say.p, part(w, i + 1, e), many ? ".ToList()" : ""));
    cut_words(w, a, e, fmt("%s(%s%s)", F, part(w, a, i + 1), give.p));
    return with_habits(w->s);
  }
  return 0;
}
static bool nothing_back(Words *w, Thrower *f, int n, int a, int b) { /* a function of the program that can give null is asked between a and b */
  for (int k = a; k < b; k++) if (sign(w, k, 'a') && sign(w, k + 1, '(')) for (int q = 0; q < n; q++) {
    if (f[q].maker || !same_word(w, f[q].name, word_at(w, k))) continue;
    for (int m = f[q].open; m < f[q].end; m++) if (same_word(w, m, "null") || (sign(w, m, '?') && strchr(".[", w->w[m + 1].k)) || same_word(w, m, "FirstOrDefault") || same_word(w, m, "GetValueOrDefault") || same_word(w, m, "ReadLine")) return true;
  }
  return false;
}
static char *asked_by_place(Words *w) { /* own["k"].TryGetValue(k,out var n)?n:-1: var inner_=own["k"]; before it   int.TryParse(Get(k),out n) of a string?: Get(k)??"" */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 3; i + 5 < w->n; i++) {
    if (same_word(w, i, "TryParse") && of_it(w, i) && sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c);
      if (m >= c || !in_words(w, i - 2, (const char *const[]){"int", "long", "double", "decimal", "bool", 0}) || sign(w, m - 1, '"')) continue;
      bool safe = false;
      for (int k = i + 2; k < m; k++) safe |= pair(w, k, "??");
      char *T = safe ? 0 : guess(w, i + 2, m);
      if (!T || !(eq(T, "string?") || (eq(T, "string") && nothing_back(w, f, n, i + 2, m)))) continue;
      nhabits = 0;
      cut_words(w, i + 2, m, fmt("(%s??\"\")", part(w, i + 2, m)));
      return with_habits(w->s);
    }
    if (!same_word(w, i, "TryGetValue") || !sign(w, i - 1, '.') || !sign(w, i - 2, ']') || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), in = around_it(f, n, i);
    if (a < 0 || in < 0 || same_word(w, a - 1, "new")) continue;
    char *M = guess(w, a, i - 1);
    if (!M || !a_map(no_ask(M))) continue;
    if (pair(w, f[in].open, "=>")) { /* int Get(string k)=>...;: {return ...;} */
      int o = f[in].open, e = find_sign(w, o, w->n, ';');
      if (e >= w->n || same_word(w, f[in].type, "void")) continue;
      nhabits = 0;
      cut_words(w, o, o + 2, "{return ");
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", 0})) continue;
    bool plain = true;
    for (int k = s; k < a; k++) plain &= sign(w, k, 'a') || strchr("=(!", w->w[k].k);
    for (int k = s; k < a; k++) plain &= !(sign(w, k, 'a') && sign(w, k + 1, '(') && !in_words(w, k, (const char *const[]){"if", "return", "WriteLine", "Write", 0}));
    if (!plain) continue;
    char *x = free_name(w, "inner_");
    int z = statement_end(w, s, w->n);
    nhabits = 0;
    if (bare_place(w, s)) cut_words(w, z, z, "}");
    if (a == s) cut_words(w, a, i - 1, fmt("%svar %s=%s;%s", bare_place(w, s) ? "{" : "", x, part(w, a, i - 1), x));
    else { cut_words(w, s, s, fmt("%svar %s=%s;", bare_place(w, s) ? "{" : "", x, part(w, a, i - 1))); cut_words(w, a, i - 1, x); }
    return with_habits(w->s);
  }
  return 0;
}
static int chain_start(Words *w, int i) { /* value_start, over ?. too: the a of a.Next?.F(1)?.K. -1: not clear */
  int k = i;
  for (;;) {
    while (k > 1 && strchr(")]", w->w[k - 1].k)) { k = opens_at(w, k - 2); if (k < 1) return -1; if (sign(w, k, '(') && !sign(w, k - 1, 'a')) return -1; }
    if (!sign(w, k - 1, 'a')) return -1;
    k--;
    if (!sign(w, k - 1, '.')) return in_words(w, k, (const char *const[]){"return", "in", "is", "new", 0}) || same_word(w, k - 1, "new") ? -1 : k;
    k -= 1 + sign(w, k - 2, '?');
  }
}
static char *patterns_of_calls(Words *w) { /* if(Get(k)?.Length is >1 and <5): var got_=Get(k)?.Length;if(got_!=null&&got_ is >1 and <5) */
  for (int i = 3; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !strchr("a)]", w->w[i - 1].k) || of_it(w, i)) continue;
    int z = i + 1, parts_ = 0;
    bool none = false, sized = false;
    for (; z < w->n; parts_++) {
      if (same_word(w, z, "not")) { z++; none = true; }
      if (none && sign(w, z, '(') && z == i + 2) { z = closing(w, z, w->n) + 1; parts_ = 2; break; }
      if (strchr("<>", w->w[z].k)) { z += 1 + sign(w, z + 1, '='); sized = true; }
      if (sign(w, z, '-')) z++;
      if (!strchr("0'\"a", w->w[z].k)) { parts_ = -99; break; }
      none |= same_word(w, z, "null");
      z = sign(w, z, 'a') ? path_end(w, z) + 1 : z + 1;
      if (sign(w, z, '.') && sign(w, z + 1, '0')) z += 2;
      if (!in_words(w, z, (const char *const[]){"and", "or", 0})) { parts_++; break; }
      z++;
    }
    int a = chain_start(w, i), s = its_statement(w, i);
    if (parts_ < 1 || (parts_ < 2 && !sized) || a < 1 || !strchr(");?&|,", w->w[z].k)) continue;
    bool asks = false, calls = false, plain = true;
    for (int k = a; k < i; k++) { asks |= pair(w, k, "?."); calls |= sign(w, k, '('); }
    if (!asks && !calls) continue;
    if (s < 0) { /* bool Yes(int k)=>Get(k)?.Trim() is "a" or "b"; */
      static Thrower f[400];
      int n = functions_of(w, f, 400), in = around_it(f, n, i), e;
      if (in < 0 || !pair(w, f[in].open, "=>") || f[in].open + 2 != a || same_word(w, f[in].type, "void")) continue;
      e = find_sign(w, z, w->n, ';');
      if (e >= w->n) continue;
      nhabits = 0;
      cut_words(w, f[in].open, f[in].open + 2, "{return ");
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "else", "using", "lock", "case", "switch", 0})) continue;
    for (int k = s; k < a; k++) plain &= (sign(w, k, 'a') || strchr("=(!", w->w[k].k) || (sign(w, k, '.') && same_word(w, k - 1, "Console"))) && !(sign(w, k, 'a') && sign(w, k + 1, '(') && !in_words(w, k, (const char *const[]){"if", "return", "WriteLine", "Write", 0}));
    if (!plain) continue;
    char *T = guess(w, a, i), *x = free_name(w, "got_");
    if (!T) continue;
    bool number = asks && sized && !none, bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, part(w, a, i)));
    cut_words(w, a, i, number ? fmt("(%s!=null&&%s ", x, x) : fmt("%s ", x));
    if (number) cut_words(w, z, z, ")");
    int nul = z - 1; /* is "x" or null: (got_==null||got_ is "x") */
    if (same_word(w, nul, "null") && same_word(w, nul - 1, "or") && !anywhere(w, i, nul - 1, "null")) {
      nhabits--;
      cut_words(w, a, i, fmt("(%s==null||%s ", x, x));
      cut_words(w, nul - 1, z, ")");
    }
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *no_tokens(Words *w) { /* async Task<string> Get(string url,CancellationToken ct=default){await Task.Delay(1,ct);...} where nothing cancels: without it. await Task.Yield();: nothing */
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) if (same_word(w, i, "await") && same_word(w, i + 1, "Task") && sign(w, i + 2, '.') && same_word(w, i + 3, "Yield") && sign(w, i + 4, '(') && sign(w, i + 5, ')') && sign(w, i + 6, ';') && its_statement(w, i) == i && !bare_place(w, i)) cut_words(w, i, i + 7, "");
  if (nhabits) return with_habits(w->s);
  if (!strstr(w->s, "CancellationToken") || strstr(w->s, "CancellationTokenSource")) return 0;
  char *names[40];
  int n = 0;
  for (int i = 1; i + 1 < w->n; i++) { /* it only stands as a parameter, and None */
    if (!same_word(w, i, "CancellationToken")) continue;
    if (sign(w, i + 1, '.') && same_word(w, i + 2, "None")) continue;
    int d = i + 1 + sign(w, i + 1, '?');
    if (!strchr("(,", w->w[i - 1].k) || !sign(w, d, 'a') || !strchr("=,)", w->w[d + 1].k) || n == 40) return 0;
    names[n++] = word_at(w, d);
  }
  for (int i = 1; i + 1 < w->n; i++) for (int k = 0; k < n; k++) if (same_word(w, i, names[k]) && !of_it(w, i) && sign(w, i + 1, '.') && !in_words(w, i + 2, (const char *const[]){"ThrowIfCancellationRequested", "IsCancellationRequested", 0})) return 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "CancellationToken") && !sign(w, i + 1, '.')) {
      int e = comma_between(w, i, closing(w, opens_at(w, i - 1), w->n));
      if (sign(w, i - 1, ',')) cut_words(w, i - 1, e, ""); else cut_words(w, i, e + sign(w, e, ','), "");
      i = e;
      continue;
    }
    bool none = same_word(w, i, "CancellationToken"), it = none && !of_it(w, i);
    for (int k = 0; k < n && !it; k++) it = same_word(w, i, names[k]) && !of_it(w, i);
    if (!it) continue;
    int e = none ? i + 3 : i + 1, a = i;
    if (sign(w, e, '.')) {
      if (same_word(w, e + 1, "IsCancellationRequested")) { cut_words(w, i, e + 2, "false"); continue; }
      if (sign(w, e + 4, ';') && its_statement(w, i) == i && !bare_place(w, i)) { cut_words(w, i, e + 5, ""); continue; }
      return 0;
    }
    if (sign(w, e, ':')) { e = next_comma(w, i, closing(w, opens_at(w, i - 1), w->n)); } /* ct:token */
    else if (sign(w, a - 1, ':') && sign(w, a - 2, 'a')) a -= 2;
    if (!strchr("(,", w->w[a - 1].k) || !strchr(",)", w->w[e].k)) return 0;
    if (sign(w, a - 1, ',')) cut_words(w, a - 1, e, ""); else cut_words(w, a, e + sign(w, e, ','), "");
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *set_by_arrow(Words *w) { /* void Do()=>gone=d.Remove(n);: {gone=d.Remove(n);}, the field gone */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int k = 0; k < n; k++) {
    int o = f[k].open, e = o + 3;
    if (f[k].maker || !pair(w, o, "=>") || !same_word(w, f[k].type, "void") || !sign(w, o + 2, 'a') || !sign(w, e, '=') || pair(w, e, "==")) continue;
    int z = find_sign(w, o, w->n, ';');
    char *N = word_at(w, o + 2), *C = class_around(w, o);
    bool param = false;
    for (int q = f[k].o; q < f[k].c; q++) param |= same_word(w, q, N);
    if (z >= w->n || param || !C || class_named(w, C) < 0 || own_place(w, class_named(w, C), N) < 0) continue;
    cut_words(w, o, o + 3, fmt("{%s%s", word_in(w, header_start(w, f[k].name), f[k].name, "static") ? "" : "this.", N));
    cut_words(w, z, z + 1, ";}");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *builders_own(Words *w) { /* class Doc{StringBuilder text;string Remove(int at,int n){text.Remove(at,n);...}}: the second one is of the StringBuilder */
  nhabits = 0;
  for (int i = 2; i + 1 < w->n; i++) {
    if (!sign(w, i, 'a') || !of_it(w, i) || strncmp(word_at(w, i), "own__", 5) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1);
    char *T = a < 0 ? 0 : guess(w, a, i - 1);
    if (!T || !eq(no_ask(T), "StringBuilder")) continue;
    char *t = fmt("%s", word_at(w, i) + 5), *to = t;
    bool up = true;
    for (char *c = t; *c; c++) { if (*c == '_') { up = true; continue; } *to++ = up ? (char)toupper((unsigned char)*c) : *c; up = false; }
    *to = 0;
    cut_words(w, i, i + 1, t);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *made_for_nothing(Words *w) { /* new Lexer(s).Tokens().ToList();: _=new Lexer(s).Tokens().ToList(); */
  nhabits = 0;
  for (int i = 3; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"ToList", "ToArray", "Count", "Sum", "Max", "Min", "First", "Last", "Single", "ToDictionary", "ToHashSet", "Average", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i);
    if (s < 0 || !sign(w, c + 1, ';') || chain_start(w, i - 1) - same_word(w, chain_start(w, i - 1) - 1, "new") != s) { if (s < 0 || !same_word(w, s, "new") || !sign(w, c + 1, ';')) continue; }
    cut_words(w, s, s, "_=");
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *lookup_both_ways(Words *w) { /* var by=xs.ToLookup(x=>x.K);...by[1]...by.OrderBy(g=>g.Key)...: var items=xs.ToList();var by=items.ToLookup(x=>x.K); and items.GroupBy(x=>x.K).OrderBy(g=>g.Key) */
  for (int i = 4; i + 4 < w->n; i++) {
    if (!same_word(w, i, "ToLookup") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), a = value_start(w, i - 1);
    if (s < 0 || a != s + 3 || !same_word(w, s, "var") || !sign(w, s + 2, '=') || !sign(w, c + 1, ';') || next_comma(w, i + 2, c) < c || bare_place(w, s)) continue;
    char *N = word_at(w, s + 1);
    static Thrower f[400];
    int n = functions_of(w, f, 400), g = around_it(f, n, i);
    if (g < 0) continue;
    bool by_key = false, by_all = false;
    for (int k = c + 1; k + 2 < f[g].end; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, N)) by_key = true;
      if (!same_word(w, k, N) || of_it(w, k)) continue;
      by_key |= sign(w, k + 1, '[');
      by_all |= sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Select", "Where", "OrderBy", "OrderByDescending", "SelectMany", "Max", "Min", "Sum", "MaxBy", "MinBy", "ToDictionary", "First", "Any", "All", 0}) && sign(w, k + 3, '(');
    }
    if (!by_key || !by_all) continue;
    char *items = free_name(w, fmt("%sItems", N));
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=%s.ToList();", items, part(w, a, i - 1)));
    cut_words(w, a, i - 1, items);
    for (int k = c + 1; k + 2 < f[g].end; k++) if (same_word(w, k, N) && !of_it(w, k) && sign(w, k + 1, '.') && sign(w, k + 3, '(') && !in_words(w, k + 2, (const char *const[]){"Contains", "Count", 0})) cut_words(w, k, k + 1, fmt("%s.GroupBy(%s)", items, part(w, i + 2, c)));
    return with_habits(w->s);
  }
  return 0;
}
static bool same_file(const char *a, const char *b);
static char *one_of_both(Words *w) { /* record Made2(int X,int Y); and record Pair(int X,int Y);, both made here: they are one */
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "record") || strncmp(word_at(w, i + 1), "Made", 4) || !isdigit((unsigned char)word_at(w, i + 1)[4]) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n);
    if (!sign(w, c + 1, ';')) continue;
    char *has = close_up(part(w, i + 2, c + 1));
    for (int k = 0; k + 3 < w->n; k++) {
      if (k == i || !same_word(w, k, "record") || !in_words(w, k + 1, (const char *const[]){"Pair", "Pair2", "Pair3", "Triple", "Triple2", "Triple3", "Four", "Four2", 0}) || !sign(w, k + 2, '(')) continue;
      int z = closing(w, k + 2, w->n);
      if (!sign(w, z + 1, ';') || !same_file(close_up(part(w, k + 2, z + 1)), has)) continue; /* X and x: small letters come next */
      char *to = word_at(w, k + 1), *was = word_at(w, i + 1), *left = fmt("%s%s", slice(w->s, 0, w->w[i].from), w->s + w->w[c + 1].to);
      Words y = words_of(left);
      return all_anew(&y, was, to);
    }
  }
  return 0;
}
static bool way_of_its(Words *w, int i) { /* graph.Order(): of the class of the program, and none of LINQ. i: the dot */
  char *F = word_at(w, i + 1); /* the class may have it with a small letter already */
  int a = value_start(w, i);
  char *T = a < 0 ? 0 : guess(w, a, i);
  if (!T) return declared_way(w, F) || declared_way(w, small_name(F)); /* it is known later */
  T = no_ask(T);
  int c = class_named(w, strchr(T, '<') ? slice(T, 0, (int)(strchr(T, '<') - T)) : T);
  if (c < 0 && !strpbrk(T, "<[")) return declared_way(w, F) || declared_way(w, small_name(F)); /* a bool has no Order: that was a guess at Add */
  return c >= 0 && (a_way_of(w, c, F) || a_way_of(w, c, small_name(F)));
}
static char *stepped_in_text(Words *w) { /* sb.Add($"{s[i++]}");: sb.Add($"{s[i]}");i++; */
  for (int i = 3; i + 2 < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i), *at = strstr(t, "++]");
    if (!at || at == t || !name_sign(at[-1])) continue;
    int v = (int)(at - t), s = its_statement(w, i), e = s < 0 ? -1 : statement_end(w, s, w->n);
    while (v > 0 && name_sign(t[v - 1])) v--;
    if (e < 0 || t[v - 1] != '[' || in_words(w, s, (const char *const[]){"return", "if", "while", "for", "foreach", "switch", "var", "throw", "do", "else", "case", "yield", "using", "try", 0}) || find_sign(w, s, e, ';') != e - 1) continue;
    char *N = slice(t, v, (int)(at - t));
    bool well = true;
    for (int k = s; k < e; k++) if (k != i && (same_word(w, k, N) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, N)) || pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "=>") || sign(w, k, '?'))) well = false;
    char *now = fmt("%s%s", slice(t, 0, (int)(at - t)), at + 2);
    for (const char *q = now + 2; (q = strstr(q, N)); q++) if (q != now + v && !name_sign(q[-1]) && !name_sign(q[strlen(N)])) well = false;
    if (!well) continue;
    bool bare = bare_place(w, s);
    nhabits = 0;
    if (bare) cut_words(w, s, s, "{");
    cut_words(w, i, i + 1, now);
    cut_words(w, e, e, fmt("%s++;%s", N, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *kinds_of_calls(Words *w) { /* if(a&&o.Get(k) is N n&&b)...else...: N? n=null;if(a)n=o.Get(k) as N;if(n!=null&&b)...else... */
  for (int i = 4; i + 2 < w->n; i++) {
    if (!same_word(w, i, "is") || !sign(w, i + 1, 'a') || in_words(w, i + 1, (const char *const[]){"not", "null", "var", 0})) continue;
    int s = its_statement(w, i), k = class_named(w, word_at(w, i + 1)), a = chain_start(w, i);
    if (s < 0 || k < 0 || a < s + 4 || !same_word(w, s, "if") || !pair(w, a - 2, "&&") || plain_path(w, a, i) || a_value(w, word_at(w, i + 1))) continue;
    int c = closing(w, s + 1, w->n), e = statement_end(w, s, w->n), p = i + 2;
    if (i > c || e <= c) continue;
    char *T = word_at(w, i + 1), *N = 0;
    if (sign(w, p, 'a') && !in_words(w, p, (const char *const[]){"and", "or", "when", 0})) N = word_at(w, p++);
    if (p != c && !pair(w, p, "&&")) continue;
    bool well = true;
    for (int q = s + 2; q < c && well; q++) { if (strchr("([{", w->w[q].k)) { q = closing(w, q, c); continue; } well = !pair(w, q, "||") && !sign(w, q, '?'); }
    for (int q = s + 2; q < a && well; q++) if (sign(w, q, 'a') && sign(w, q + 1, 'a') && same_word(w, q - 1, "is")) for (int m = p; m < e; m++) well &= !anywhere(w, m, m + 1, word_at(w, q + 1)); /* what the front names is not there behind it */
    if (!well) continue;
    while (same_word(w, e, "else")) { int x = statement_end(w, e + 1, w->n); if (x <= e) break; e = x; }
    char *rest = part(w, p, e), *to = N ? N : free_name(w, "asked");
    if (N && (anywhere(w, 0, i, N) || anywhere(w, e, w->n, N))) { to = free_name(w, fmt("%sOne", N)); rest = named_anew(rest, N, to); }
    bool bare = bare_place(w, s);
    nhabits = 0;
    cut_words(w, s, e, fmt("%s%s %s=null;if(%s)%s=%s as %s;if(%s!=null%s%s", bare ? "{" : "", T, to, part(w, s + 2, a - 2), to, part(w, a, i), T, to, rest, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *compared_parts(Words *w) { /* string.CompareOrdinal(s,i,"null",0,4)==0: string.CompareOrdinal(s.Substring(i,Math.Min(4,s.Length-i)),...)==0 */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Compare", "CompareOrdinal", 0}) || !of_it(w, i) || !in_words(w, i - 2, (const char *const[]){"string", "String", 0}) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), at[8], n = 0;
    for (int a = i + 2; a < c && n < 8; a = next_comma(w, a, c) + 1) at[n++] = a;
    if (n < 5) continue;
    bool zero = (pair(w, c + 1, "==") || pair(w, c + 1, "!=")) && same_word(w, c + 3, "0"), ord = same_word(w, i, "CompareOrdinal"), small = false, well = n < 7;
    char *p[8];
    for (int k = 0; k < n; k++) p[k] = part(w, at[k], next_comma(w, at[k], c));
    if (n == 6) {
      if (strstr(p[5], "IgnoreCase") || eq(p[5], "true")) small = true;
      ord |= strstr(p[5], "Ordinal") != 0;
      well &= strstr(p[5], "StringComparison.") || eq(p[5], "true") || eq(p[5], "false");
    }
    for (int k = 0; k < 5; k++) for (int q = at[k]; q < next_comma(w, at[k], c); q++) well &= !strchr("({=", w->w[q].k) && !pair(w, q, "++") && !pair(w, q, "--");
    nhabits = 0;
    if (!well || !(zero || ord)) { cut_words(w, i, i + 1, "CompareOfParts"); return with_habits(w->s); } /* refused, and not taken for two texts */
    const char *up = small ? ".ToUpperInvariant()" : "";
    char *l = fmt("%s.Substring(%s,Math.Min(%s,%s.Length-(%s)))%s", p[0], p[1], p[4], p[0], p[1], up), *r = fmt("%s.Substring(%s,Math.Min(%s,%s.Length-(%s)))%s", p[2], p[3], p[4], p[2], p[3], up);
    if (sign(w, at[2], '"') && at[3] == at[2] + 2 && eq(p[3], "0") && atoi(p[4]) == (int)strlen(p[2]) - 2 && !strchr(p[2], '\\')) r = fmt("%s%s", p[2], up);
    if (zero) cut_words(w, i - 2, c + 4, fmt("(%s%s%s)", l, pair(w, c + 1, "==") ? "==" : "!=", r));
    else cut_words(w, i, c + 1, fmt("CompareOrdinal(%s,%s)", l, r));
    return with_habits(w->s);
  }
  return 0;
}
static char *marked_parameters(Words *w) { /* bool TryGet(K key,[MaybeNullWhen(false)] out V value): what stands in [ ] says nothing to the program */
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '[') || !strchr("(,", w->w[i - 1].k) || !sign(w, i + 1, 'a') || !isupper((unsigned char)*word_at(w, i + 1))) continue;
    int c = closing(w, i, w->n);
    if (c + 2 >= w->n || !sign(w, c + 1, 'a') || !(sign(w, c + 2, 'a') || strchr("<[?", w->w[c + 2].k)) || in_words(w, c + 1, (const char *const[]){"is", "as", "switch", "with", "in", 0})) continue;
    cut_words(w, i, c + 1, "");
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *lambda_calls_first(Words *w) { /* Write($"{n}: {c.Get(n,k=>"x"+k)}");: var got_=c.Get(n,k=>"x"+k);Write($"{n}: {got_}"); */
  for (int i = 2; i + 2 < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strstr(word_at(w, i), "=>")) continue;
    int s = its_statement(w, i);
    if (s < 0 || in_words(w, s, (const char *const[]){"if", "while", "for", "foreach", "switch", "do", "else", "case", "using", "try", 0})) continue;
    bool plain_ = true;
    for (int k = s; k < i && plain_; k++) plain_ = !pair(w, k, "=>") && !pair(w, k, "&&") && !pair(w, k, "||") && !sign(w, k, '?') && !(sign(w, k, '(') && k + 1 < i && !same_word(w, k - 1, "WriteLine") && !same_word(w, k - 1, "Write") && !same_word(w, k - 1, "Add") && !same_word(w, k - 1, "AppendLine") && !same_word(w, k - 1, "Append"));
    if (!plain_) continue;
    char *t = word_at(w, i);
    for (int a = 2; t[a]; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0) break;
      char *x = slice(t, a + 1, cut);
      Words y = words_of(fmt("%s", x));
      int c = y.n - 1, o = sign(&y, c, ')') ? opens_at(&y, c) : -1;
      if (o < 1 && c > 0 && sign(&y, c, ')')) o = opens_at(&y, c - 1);
      bool arrow = false;
      for (int k = o + 1; o > 0 && k < c; k++) arrow |= pair(&y, k, "=>");
      if (arrow && closing(&y, o, y.n) == c && sign(&y, o - 1, 'a') && plain_path(&y, 0, o) && declared_way(w, word_at(&y, o - 1))) {
        char *got = free_name(w, "got_");
        bool bare = bare_place(w, s);
        nhabits = 0;
        cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", got, x));
        cut_words(w, i, i + 1, fmt("%s%s%s", slice(t, 0, a + 1), got, t + cut));
        if (bare) { int z = statement_end(w, s, w->n); cut_words(w, z, z, "}"); }
        return with_habits(w->s);
      }
      if (y.n != 1 || (sign(&y, 0, 'a') && !told_before(w, i, x))) break; /* what stands in front of it is asked first */
      a = e;
    }
  }
  return 0;
}
static bool never_changed(Words *w, int c, int deep) { /* nobody changes what an object of the class at c holds */
  if (c < 1 || deep > 6 || !(same_word(w, c - 1, "class") || same_word(w, c - 1, "record"))) return false;
  static Thrower f[400];
  int n = functions_of(w, f, 400), o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
  char *C = word_at(w, c);
  for (int k = o + 1; k < z; k++) {
    if (sign(w, k, '(') || sign(w, k, '{') || sign(w, k, '[')) { k = closing(w, k, z); continue; }
    if (sign(w, k, '=')) { k = find_sign(w, k, z, ';'); continue; } /* =1; =>x+1; */
    if (!sign(w, k, 'a') || !(strchr("=;,", w->w[k + 1].k) || (sign(w, k + 1, '{') && in_words(w, k + 2, (const char *const[]){"get", "init", "set", "private", 0}))) || pair(w, k + 1, "=>")) continue;
    int h = header_start(w, k);
    if (word_in(w, h, k, "static") || word_in(w, h, k, "const") || word_in(w, h, k, "event")) continue;
    for (int m = h; m < k; m++) if (strchr("<[", w->w[m].k)) return false; /* a list in it can grow */
    char *F = word_at(w, k);
    for (int q = 1; q + 1 < w->n; q++) {
      if (q == k || !same_word(w, q, F) || !(changes_after(w, q) || pair(w, q - 2, "++") || pair(w, q - 2, "--"))) continue;
      if (!of_it(w, q) && strchr("{,", w->w[q - 1].k) && sign(w, q + 1, '=')) continue; /* new K{V=1} */
      bool maker = false;
      for (int g = 0; g < n; g++) maker |= f[g].maker && q > f[g].open && q < f[g].end && same_word(w, f[g].name, C);
      if (!maker) return false;
    }
  }
  int b = base_of(w, c);
  return b < 1 || same_word(w, b - 1, "interface") || never_changed(w, b, deep + 1);
}
static char *class_values(Words *w) { /* class K{public static readonly K One=new(1);} and another class asks for K.One: a function gives it, K.One() */
  int m = -1;
  for (int i = 1; i + 1 < w->n && m < 0; i++) if (same_word(w, i, "Main") && sign(w, i + 1, '(')) m = i;
  char *home = m < 0 ? 0 : class_around(w, m);
  if (!home) return 0;
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "static") || !same_word(w, i + 1, "readonly") || !sign(w, i + 2, 'a') || !sign(w, i + 3, 'a') || !sign(w, i + 4, '=') || !same_word(w, i + 5, "new")) continue;
    char *C = class_around(w, i), *X = word_at(w, i + 3), *T = sign(w, i + 6, 'a') ? word_at(w, i + 6) : word_at(w, i + 2);
    int at = C ? class_named(w, C) : -1, t = class_named(w, T), z = find_sign(w, i, w->n, ';');
    if (at < 1 || t < 1 || z >= w->n || eq(C, home) || same_word(w, at - 1, "struct") || class_named(w, X) >= 0) continue;
    int o = find_sign(w, at, w->n, '{'), c = closing(w, o, w->n);
    bool elsewhere = false, well = true;
    for (int k = 2; k < w->n; k++) if (sign(w, k, 'a') && same_word(w, k - 1, "class") && base_of(w, k) == at && z + 1 == c && i <= o + 2) well = false; /* nothing else is in it, and the ones that are made of it still need it */
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (!same_word(w, k, X) || k == i + 3) continue;
      bool its = of_it(w, k) && same_word(w, k - 2, C) && !of_it(w, k - 2);
      if (!its && !(k > o && k < c && !of_it(w, k))) continue;
      elsewhere |= !eq(class_around(w, k) ? class_around(w, k) : "", home);
      int a = its ? k - 2 : k;
      if (sign(w, k + 1, '(') || changes_after(w, k) || pair(w, a - 2, "==") || pair(w, a - 2, "!=") || pair(w, k + 1, "==") || pair(w, k + 1, "!=")) well = false; /* which object it is matters */
      if (sign(w, a - 1, '(') && in_words(w, a - 2, (const char *const[]){"Contains", "IndexOf", "Equals", "Remove", "ContainsKey", "ReferenceEquals", "TryGetValue", 0})) well = false;
      if (same_word(w, a - 1, "case") || same_word(w, a - 1, "is")) well = false;
      if (!its && (sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "await", "else", 0}))) well = false; /* another one with this name */
    }
    if (!elsewhere || !well || !never_changed(w, t, 0)) continue;
    char *made = sign(w, i + 6, 'a') ? part(w, i + 5, z) : fmt("new %s%s", T, part(w, i + 6, z));
    nhabits = 0;
    for (int k = 1; k < w->n; k++) {
      if (k == i) { k = z; continue; }
      if (same_word(w, k, X) && ((of_it(w, k) && same_word(w, k - 2, C) && !of_it(w, k - 2)) || (k > o && k < c && !of_it(w, k)))) cut_words(w, k, k + 1, fmt("%s()", X));
      else if (sign(w, k, '"') && w->s[w->w[k].from] == '$') { char *x = path_anew(word_at(w, k), fmt("%s.%s", C, X), fmt("%s.%s()", C, X)); if (x) cut_words(w, k, k + 1, x); }
    }
    cut_words(w, i, z + 1, fmt("static %s %s(){return %s;}", word_at(w, i + 2), X, made));
    return with_habits(w->s);
  }
  return 0;
}
static bool one_of_pair(Words *w, int a, int e) { /* (p.Key,p.Value): each has its name from there */
  if (!strchr("(,", w->w[a - 1].k) || !strchr(",)", w->w[e].k)) return false;
  int o = opens_at(w, a - 1);
  return sign(w, o, '(') && !sign(w, o - 1, 'a') && !sign(w, o - 1, '>') + (o > 1 && pair(w, o - 2, "=>")) > 0 && next_comma(w, o + 1, closing(w, o, w->n)) < closing(w, o, w->n);
}
static char *tables_by_keys(Words *w) { /* seen.SelectMany(a=>e[a].Where(p=>p.Key!=x).Select(p=>p.Value)): e[a].Keys.Where(p=>p!=x).Select(p=>e[a][p]) */
  static const char *const goes[] = {"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", "TakeWhile", "SkipWhile", 0}, *const ends[] = {"Select", "Sum", "Max", "Min", "Average", "Any", "All", "Count", 0};
  for (int i = 3; i + 5 < w->n; i++) {
    if (!in_words(w, i, goes) && !in_words(w, i, ends)) continue;
    if (!of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1);
    if (a < 3 || !sign(w, i - 2, ']') || same_word(w, a - 1, "new")) continue;
    char *T = guess(w, a, i - 1);
    if (!T || !(has_front(no_ask(T), "Dictionary<") || has_front(no_ask(T), "SortedDictionary<"))) continue;
    char *D = part(w, a, i - 1);
    bool well = true, done = false;
    nhabits = 0;
    cut_words(w, i, i, "Keys.");
    for (int c = i; well && !done;) {
      int o = c + 1, z = closing(w, o, w->n);
      if (z >= w->n) { well = false; break; }
      done = in_words(w, c, ends);
      if (in_words(w, c, (const char *const[]){"Take", "Skip", 0}) || (done && z == o + 1)) { /* no lambda */ }
      else if (sign(w, o + 1, 'a') && pair(w, o + 2, "=>") && next_comma(w, o + 1, z) == z) {
        char *P = word_at(w, o + 1);
        for (int k = o + 4; k < z && well; k++) {
          if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, P)) { well = false; break; }
          if (!same_word(w, k, P) || of_it(w, k)) continue;
          if (sign(w, k + 1, '.') && same_word(w, k + 2, "Key")) cut_words(w, k, k + 3, one_of_pair(w, k, k + 3) ? fmt("Key:%s", P) : P);
          else if (sign(w, k + 1, '.') && same_word(w, k + 2, "Value")) cut_words(w, k, k + 3, fmt("%s%s[%s]", one_of_pair(w, k, k + 3) ? "Value:" : "", D, P));
          else well = false;
        }
      } else well = false;
      if (done) break;
      if (!sign(w, z + 1, '.') || !(in_words(w, z + 2, goes) || in_words(w, z + 2, ends)) || !sign(w, z + 3, '(')) { well = false; break; }
      c = z + 2;
    }
    if (well && done) return with_habits(w->s);
  }
  return 0;
}
static char *asked_for_default(Words *w) { /* best==default, where best is a (char Key,int Value): best==('\0',0) */
  for (int i = 3; i + 1 < w->n; i++) {
    if (!same_word(w, i, "default") || !strchr(");,&|?", w->w[i + 1].k) || !(pair(w, i - 2, "==") || pair(w, i - 2, "!="))) continue;
    int a = value_start(w, i - 2);
    char *T = a < 0 ? 0 : guess(w, a, i - 2), *D = T ? default_of(w, T) : 0;
    if (!D || eq(D, "default")) continue;
    if (!eq(D, "null") && class_named(w, no_ask(T)) >= 0 && !a_value(w, no_ask(T)) && strncmp(no_ask(T), "Made", 4)) D = "null";
    nhabits = 0;
    cut_words(w, i, i + 1, D);
    return with_habits(w->s);
  }
  return 0;
}
static char *named_in_pairs(Words *w) { /* ["^"]=(3,true,Math.Pow): (3,true,(a_,b_)=>Math.Pow(a_,b_)) */
  nhabits = 0;
  for (int i = 3; i + 3 < w->n; i++) {
    if (!same_word(w, i, "Math") || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a') || !strchr(",)", w->w[i + 3].k) || !strchr(",(", w->w[i - 1].k)) continue;
    int o = opens_at(w, i - 1);
    if (o < 1 || !sign(w, o, '(') || !strchr("=,({", w->w[o - 1].k) || next_comma(w, o + 1, closing(w, o, w->n)) >= closing(w, o, w->n)) continue;
    bool two = in_words(w, i + 2, (const char *const[]){"Pow", "Max", "Min", "Atan2", 0});
    cut_words(w, i, i + 3, fmt(two ? "(a_,b_)=>Math.%s(a_,b_)" : "a_=>Math.%s(a_)", word_at(w, i + 2)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *asked_in_while(Words *w) { /* while(a&&F(x) is var op&&op.N>1){...}: while(true){if(!(a))break;var op=F(x);if(!(op.N>1))break;...} */
  for (int i = 5; i + 3 < w->n; i++) {
    if (!same_word(w, i, "is") || !same_word(w, i + 1, "var") || !sign(w, i + 2, 'a')) continue;
    int s = its_statement(w, i), a = chain_start(w, i);
    if (s < 0 || !same_word(w, s, "while") || a <= s + 1) continue;
    int c = closing(w, s + 1, w->n), e = statement_end(w, c + 1, w->n);
    if (i > c || e <= c || (a != s + 2 && !pair(w, a - 2, "&&")) || (i + 3 != c && !pair(w, i + 3, "&&"))) continue;
    bool well = true;
    for (int k = s + 2; k < c && well; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } well = !pair(w, k, "||") && !sign(w, k, '?'); }
    if (!well) continue;
    nhabits = 0;
    char *front = a == s + 2 ? "" : fmt("if(!(%s))break;", part(w, s + 2, a - 2)), *behind = i + 3 == c ? "" : fmt("if(!(%s))break;", part(w, i + 5, c));
    cut_words(w, s, e, fmt("while(true){%svar %s=%s;%s%s}", front, word_at(w, i + 2), part(w, a, i), behind, part(w, c + 1, e)));
    return with_habits(w->s);
  }
  return 0;
}
static bool any_row(char *T) { return T && (has_front(no_ask(T), "IEnumerable<") || has_front(no_ask(T), "IReadOnlyCollection<") || has_front(no_ask(T), "ICollection<")); }
static char *stacks_given(Words *w) { /* F(stack), return stack; and IEnumerable<int> e=stack;, where what takes it knows of no Stack: stack.ToArray(), the last one first */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int k = 2; k + 1 < w->n; k++) {
    if (!sign(w, k, 'a') || !strchr(";,)]", w->w[k + 1].k)) continue;
    bool spread = pair(w, k - 2, "..");
    int a = spread ? k : of_it(w, k) ? path_start(w, k - 1) : k;
    if (a < 2) continue;
    if (!spread && pair(w, a - 2, "..")) spread = true;
    bool back = same_word(w, a - 1, "return"), arrow = pair(w, a - 2, "=>"), put_ = sign(w, a - 1, '=') && sign(w, a - 2, 'a'), given = sign(w, a - 1, '(') || sign(w, a - 1, ',');
    if (!(spread || back || arrow || put_ || given)) continue;
    char *T = guess(w, a, k + 1);
    if (!T || !a_stack(T)) continue;
    bool other = spread;
    if (back || arrow) {
      int g = around_it(f, n, k);
      if (g >= 0 && (back || pair(w, f[g].c + 1, "=>"))) other = any_row(part(w, f[g].type, f[g].name));
      else if (arrow && sign(w, a - 3, 'a') && !sign(w, a - 4, '(')) { int h = header_start(w, a - 3); while (in_words(w, h, (const char *const[]){"public", "private", "internal", "protected", "static", "readonly", "override", "virtual", 0})) h++; other = any_row(part(w, h, a - 3)); }
    }
    if (put_ && sign(w, k + 1, ';')) {
      int st = its_statement(w, k);
      other = any_row(guess(w, a - 2, a - 1)) || (st >= 0 && st < a - 2 && whole_type(w, st, w->n) == a - 2 && any_row(part(w, st, a - 2)));
    }
    if (given && strchr(",)", w->w[k + 1].k)) {
      int o = opens_at(w, a - 1), at = 0;
      if (o < 1 || !sign(w, o - 1, 'a') || !sign(w, o, '(')) continue;
      for (int q = o + 1; (q = next_comma(w, q, a)) < a; q++) at++;
      for (int g = 0; g < n && !other; g++) if (same_word(w, f[g].name, word_at(w, o - 1))) {
        int q = f[g].o + 1;
        for (int left = at; left > 0 && q < f[g].c; left--) q = comma_between(w, q, f[g].c) + 1;
        if (same_word(w, q, "this")) continue;
        other = q < f[g].c && any_row(part(w, q, whole_type(w, q, f[g].c)));
      }
    }
    if (!other) continue;
    nhabits = 0;
    cut_words(w, k + 1, k + 1, ".ToArray()");
    return with_habits(w->s);
  }
  return 0;
}
static char *var_pairs(Words *w) { /* p switch{...,var (a,b)=>a+b}: (var a,var b)=>a+b */
  nhabits = 0;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "var") || !sign(w, i + 1, '(') || !(strchr("{,", w->w[i - 1].k) || same_word(w, i - 1, "case") || same_word(w, i - 1, "or"))) continue;
    int c = closing(w, i + 1, w->n);
    if (!(pair(w, c + 1, "=>") || same_word(w, c + 1, "when") || (sign(w, c + 1, ':') && same_word(w, i - 1, "case")))) continue;
    bool well = true;
    for (int k = i + 2; k < c; k += 2) well &= sign(w, k, 'a') && strchr(",)", w->w[k + 1].k);
    if (!well) continue;
    cut_words(w, i, i + 1, "");
    for (int k = i + 2; k < c; k += 2) if (!same_word(w, k, "_")) cut_words(w, k, k, "var ");
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *found_in_case(Words *w) { /* case K.M when d.TryGetValue(k,out var f):return f(1);: case K.M when d.ContainsKey(k):{var f=d[k];return f(1);} */
  for (int i = 3; i + 6 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = value_start(w, i - 1), s = a - 1;
    if (a < 3 || m >= c || !same_word(w, m + 1, "out") || !sign(w, c - 1, 'a') || c - 1 <= m + 2 || !plain_path(w, a, i - 1) || !plain_path(w, i + 2, m) || !sign(w, c + 1, ':')) continue;
    if (!same_word(w, s, "when") && !pair(w, s - 1, "&&")) continue;
    while (s > 0 && !strchr(";{}", w->w[s].k) && !same_word(w, s, "case")) s--;
    if (!same_word(w, s, "case")) continue;
    char *T = guess(w, a, i - 1);
    if (!T || !strstr(T, "Func<")) continue; /* another step has the plain ones */
    int e = c + 2;
    while (e < w->n && !same_word(w, e, "case") && !same_word(w, e, "default") && !sign(w, e, '}')) { if (strchr("([{", w->w[e].k)) e = closing(w, e, w->n); e++; }
    char *D = part(w, a, i - 1), *K = part(w, i + 2, m);
    nhabits = 0;
    cut_words(w, i, c + 1, fmt("ContainsKey(%s)", K));
    cut_words(w, c + 1, e, fmt(":{var %s=%s[%s];%s}", word_at(w, c - 1), D, K, part(w, c + 2, e)));
    return with_habits(w->s);
  }
  return 0;
}
static char *operator_gives(Words *w, char *T, int at) { /* new Const(2)+3, where the class behind Const has the +: what that one gives */
  int e = sign(w, at + 1, 'a') && !same_word(w, at + 1, "new") ? path_end(w, at + 1) + 1 : 0; /* b.When-a.When: with a DateTime behind it, it is a TimeSpan */
  while (e && (sign(w, e, '(') || sign(w, e, '[')) && closing(w, e, w->n) < w->n) e = closing(w, e, w->n) + 1;
  char *R = e ? guess(w, at + 1, e) : 0;
  for (int c = R ? class_named(w, T) : -1, deep = 0; c >= 0 && deep < 6; c = base_of(w, c), deep++) {
    int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
    for (int k = o + 2; k + 1 < z; k++) {
      if (same_word(w, k, "operator") && sign(w, k + 1, *word_at(w, at)) && sign(w, k + 2, '(') && sign(w, k - 1, 'a')) { int m = comma_between(w, k + 3, closing(w, k + 2, z)); if (m < closing(w, k + 2, z) && same_word(w, m + 1, no_ask(R)) && sign(w, m + 2, 'a') && class_named(w, word_at(w, k - 1)) >= 0) return word_at(w, k - 1); }
      if (sign(w, k, '{')) k = closing(w, k, z);
    }
  }
  for (int c = class_named(w, T), deep = 0; c >= 0 && deep < 6; c = base_of(w, c), deep++) {
    int o = find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
    for (int k = o + 2; k + 1 < z; k++) {
      if (same_word(w, k, "operator") && sign(w, k + 1, *word_at(w, at)) && sign(w, k - 1, 'a')) return class_named(w, word_at(w, k - 1)) >= 0 ? word_at(w, k - 1) : T;
      if (sign(w, k, '{')) k = closing(w, k, z);
    }
  }
  return T;
}
static bool order_within(Words *w, int a, int b) { /* ...g.OrderBy(w=>w)..., also in a text */
  for (int k = a; k < b; k++) {
    if (in_words(w, k, (const char *const[]){"OrderBy", "OrderByDescending", 0}) && of_it(w, k) && sign(w, k + 1, '(')) return true;
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && (strstr(word_at(w, k), ".OrderBy(") || strstr(word_at(w, k), ".OrderByDescending("))) return true;
  }
  return false;
}
static char *rows_sorted(Words *w) { /* var r=xs.Select(g=>string.Join(",",g.OrderBy(x=>x)));: var rows=new List<string>();foreach(var g in xs)rows.Add(...);var r=rows; */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Select") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1), b = i + 5;
    if (c >= w->n || a < 1 || anywhere(w, a, i, "GroupBy") || sign(w, b, '{') || !order_within(w, b, c)) continue;
    int s = its_statement(w, a);
    if (s < 0 || a <= s || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "else", "do", "case", "using", "lock", 0}) || !before_plain(w, s, a)) continue;
    char *T = sign(w, b, '"') && c == b + 1 ? "string" : guess(w, b, c);
    if (!T || *T == '(') continue;
    char *rows = free_name(w, "rows"), *g = word_at(w, i + 2);
    char *B = part(w, b, c);
    if (told_before(w, s, g)) { char *x = free_name(w, "row_"); B = named_anew(B, g, x); g = x; } /* its name is another one's there */
    nhabits = 0;
    cut_words(w, s, s, fmt("var %s=new List<%s>();foreach(var %s in %s){%s.Add(%s);}", rows, T, g, part(w, a, i - 1), rows, B));
    cut_words(w, a, c + 1, rows);
    return with_habits(w->s);
  }
  return 0;
}
static char *groups_walked(Words *w) { /* foreach(var g in xs.GroupBy(...).ToList()): the groups are all there before the first round anyway */
  for (int i = 4; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"ToList", "ToArray", 0}) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, ')') || !sign(w, i + 3, ')') || !sign(w, i - 2, ')')) continue;
    int o = opens_at(w, i - 3), h = opens_at(w, i + 2);
    if (o < 1 || h < 1 || !same_word(w, o - 1, "GroupBy") || !same_word(w, h - 1, "foreach")) continue;
    nhabits = 0;
    cut_words(w, i - 1, i + 3, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *cells_all(Words *w) { /* a.SequenceEqual(o.m.Cast<double>()) of a double[,]: a function gives them */
  for (int i = 2; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Cast") || !of_it(w, i) || !sign(w, i + 1, '<')) continue;
    int e = angle_end(w, i), a = value_start(w, i - 1);
    if (a < 0 || !sign(w, e, '(') || !sign(w, e + 1, ')') || !sign(w, i + 2, 'a') || e != i + 4) continue;
    char *E = word_at(w, i + 2), *F = fmt("%c%sCells", toupper((unsigned char)*E), E + 1), *t;
    bool cells = false; /* double[,] m   var m=new double[3,3] */
    for (int k = 3; k + 1 < w->n; k++) if (same_word(w, k, word_at(w, i - 2)) && ((sign(w, k - 1, ']') && sign(w, k - 2, ',')) || (sign(w, k + 1, '=') && same_word(w, k + 2, "new") && sign(w, k + 4, '[') && next_comma(w, k + 5, closing(w, k + 4, w->n)) < closing(w, k + 4, w->n)))) cells = true;
    if (!cells) continue;
    bool there = class_named(w, F) >= 0;
    nhabits = 0;
    cut_words(w, a, e + 2, fmt("%s.All%s(%s)", F, F, part(w, a, i - 1)));
    t = with_habits(w->s);
    return there ? t : fmt("%s\nstatic class %s{public static List<%s> All%s(%s[,] all){var some=new List<%s>();foreach(var one in all){some.Add(one);}return some;}}\n", t, F, E, F, E, E);
  }
  return 0;
}
static char *pairs_compared(Words *w) { /* (Y,X).CompareTo((o.Y,o.X)): (Y.CompareTo(o.Y)!=0?Y.CompareTo(o.Y):X.CompareTo(o.X)) */
  for (int i = 4; i + 5 < w->n; i++) {
    if (!same_word(w, i, "CompareTo") || !of_it(w, i) || !sign(w, i - 2, ')') || !sign(w, i + 1, '(') || !sign(w, i + 2, '(')) continue;
    int o = opens_at(w, i - 3), c = closing(w, i + 2, w->n), n = 0, m = 0, p[8], q[8];
    if (o < 1 || sign(w, o - 1, 'a') * !in_words(w, o - 1, (const char *const[]){"return", "case", "in", 0}) || c >= w->n || !sign(w, c + 1, ')')) continue;
    bool well = true;
    for (int k = o + 1; k < i - 2 && n < 8; k = next_comma(w, k, i - 2) + 1) p[n++] = k;
    for (int k = i + 3; k < c && m < 8; k = next_comma(w, k, c) + 1) q[m++] = k;
    if (n != m || n < 2 || n > 7) continue;
    for (int k = o + 1; k < c; k++) well &= k == i - 2 || k == i + 1 || k == i + 2 || !strchr("({", w->w[k].k); /* what is called twice may do something twice */
    if (!well) continue;
    char *all = 0;
    for (int k = n - 1; k >= 0; k--) {
      int pe = next_comma(w, p[k], i - 2), qe = next_comma(w, q[k], c);
      bool down = sign(w, p[k], '-') && sign(w, q[k], '-') && plain_path(w, p[k] + 1, pe) && plain_path(w, q[k] + 1, qe); /* (-S).CompareTo(-o.S): o.S.CompareTo(S) */
      char *one = down ? fmt("%s.CompareTo(%s)", part(w, q[k] + 1, qe), part(w, p[k] + 1, pe)) : fmt(plain_path(w, p[k], pe) ? "%s.CompareTo(%s)" : "(%s).CompareTo(%s)", part(w, p[k], pe), part(w, q[k], qe));
      all = all ? fmt("(%s!=0?%s:%s)", one, one, all) : one;
    }
    nhabits = 0;
    cut_words(w, o, c + 2, fmt("%s%s", sign(w, o - 1, 'a') ? " " : "", all));
    return with_habits(w->s);
  }
  return 0;
}
static char *never_thrown(Words *w) { /* class LowException:Exception{...} that nothing throws and nothing catches: away with it */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "class") || !sign(w, i + 1, 'a') || !sign(w, i + 2, ':') || !sign(w, i + 3, 'a') || !sign(w, i + 4, '{')) continue;
    size_t n = strlen(word_at(w, i + 3));
    if (n < 9 || strcmp(word_at(w, i + 3) + n - 9, "Exception")) continue;
    int c = closing(w, i + 4, w->n), a = i;
    if (c >= w->n) continue;
    bool used = false;
    for (int k = 0; k < w->n && !used; k++) {
      if (k == i) { k = c; continue; }
      used = same_word(w, k, word_at(w, i + 1)) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), word_at(w, i + 1)));
    }
    if (used) continue;
    while (a > 0 && in_words(w, a - 1, (const char *const[]){"public", "internal", "private", "protected", "sealed", 0})) a--;
    nhabits = 0;
    cut_words(w, a, c + 1, "");
    return with_habits(w->s);
  }
  return 0;
}
static char *tuples_alike(Words *w) { /* (int dx,int dy)[] ways, List<(int X,int Y)> path and Dictionary<(int,int),int> seen: one type in C#, whatever its parts are called. all of them get the names that are asked for */
  static Several k_[24];
  static Place at[200];
  int nk = 0, np = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    Several s;
    if (!sign(w, i, '(') || !several_type(w, i, &s)) continue;
    int r = 0, c = closing(w, i, w->n);
    for (int q = i + 1; q < c; q++) if (sign(w, q, '(')) return 0;
    while (r < nk && !same_several(&k_[r], &s, true)) r++;
    if (np == 200 || (r == nk && nk == 24)) return 0;
    if (r == nk) k_[nk++] = s;
    at[np++] = (Place){i, c, r};
  }
  for (int r = 0; r < nk; r++) {
    bool bare = true, well = true;
    int like[24], n = 0, best = -1, most = -1, asked[24] = {0};
    for (int k = 0; k < k_[r].n; k++) bare &= !k_[r].names[k];
    for (int q = 0; q < nk && bare; q++) if (q != r && same_several(&k_[q], &k_[r], false)) like[n++] = q;
    if (!bare || n < 2) continue; /* with one of them no_tuples knows by itself */
    for (int a = 0; a < n; a++) for (int b = 0; b < n; b++) for (int x = 0; x < k_[r].n; x++) for (int y = 0; y < k_[r].n; y++) {
      if (!k_[like[a]].names[x] || !k_[like[b]].names[y]) well = false;
      else if (x != y && eq(k_[like[a]].names[x], k_[like[b]].names[y])) well = false; /* (A,B) and (B,A) */
    }
    if (!well) continue;
    for (int a = 0; a < n; a++) {
      for (int i = 1; i < w->n; i++) for (int x = 0; x < k_[r].n; x++) {
        char *N = k_[like[a]].names[x];
        asked[a] += same_word(w, i, N) && sign(w, i - 1, '.');
        if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt(".%s", N))) asked[a]++;
        if (same_word(w, i, N) && sign(w, i + 1, ':') && strchr("(,", w->w[i - 1].k)) asked[a]++;
      }
      if (asked[a] > most) { most = asked[a]; best = a; }
    }
    for (int a = 0; a < n; a++) if (a != best && asked[a]) { /* nobody may ask for the names that go */
      for (int x = 0; x < k_[r].n; x++) well &= eq(k_[like[a]].names[x], k_[like[best]].names[x]);
    }
    if (!well) continue;
    Several *to = &k_[like[best]];
    Buf type = {0};
    put(&type, "(");
    for (int x = 0; x < to->n; x++) put(&type, fmt("%s%s %s", x ? "," : "", to->types[x], to->names[x]));
    put(&type, ")");
    nhabits = 0;
    for (int p = 0; p < np; p++) if (at[p].rec != like[best] && same_several(&k_[at[p].rec], to, false)) cut_words(w, at[p].o, at[p].c + 1, fmt("%s%s", type.p, sign(w, at[p].c + 1, 'a') ? " " : ""));
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *outs_asked(Words *w) { /* if(Find(s,out var m) is int at): var found_=Find(s,out var m);if(found_ is int at) */
  for (int i = 5; i + 2 < w->n; i++) {
    if (!same_word(w, i, "is") || !sign(w, i - 1, ')')) continue;
    int o = opens_at(w, i - 2), a = value_start(w, i);
    if (o < 1 || a < 3 || !word_in(w, o, i, "out") || !sign(w, a - 1, '(') || !same_word(w, a - 2, "if") || its_statement(w, a) != a - 2 || bare_place(w, a - 2)) continue;
    char *x = free_name(w, "found_");
    nhabits = 0;
    cut_words(w, a - 2, a - 2, fmt("var %s=%s;", x, part(w, a, i)));
    cut_words(w, a, i, fmt("%s ", x));
    return with_habits(w->s);
  }
  return 0;
}
static char *new_in_choice(Words *w) { /* List<int>? xs=c?new():null;  return c?new():F();: new List<int>() */
  static Thrower f[400];
  int n = -1;
  for (int i = 3; i + 2 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '(') || !strchr("?:", w->w[i - 1].k)) continue;
    int s = its_statement(w, i), e = s < 0 ? -1 : whole_type(w, s, w->n), deep = 0;
    if (s < 0) continue;
    e += sign(w, e, '?');
    char *T = 0;
    bool choice = false;
    for (int k = i - 1; k > s; k--) { if (strchr(")]}", w->w[k].k)) deep++; if (strchr("([{", w->w[k].k) && --deep < 0) break; choice |= !deep && sign(w, k, '?'); }
    if (deep < 0 || !choice) continue;
    if (sign(w, e, 'a') && sign(w, e + 1, '=') && !same_word(w, s, "var") && !same_word(w, s, "return")) T = part(w, s, e);
    else if (same_word(w, s, "return")) {
      if (n < 0) n = functions_of(w, f, 400);
      int g = around_it(f, n, i);
      bool lambda = false;
      for (int k = g < 0 ? s : f[g].open; k < s; k++) lambda |= pair(w, k, "=>") && sign(w, k + 2, '{') && closing(w, k + 2, w->n) > i;
      if (g >= 0 && !lambda) T = part(w, f[g].type, f[g].name);
    }
    if (!T || !*T || strchr(T, '(') || eq(T, "var")) continue;
    nhabits = 0;
    cut_words(w, i, i + 1, fmt("new %s", no_ask(T)));
    return with_habits(w->s);
  }
  return 0;
}
static char *defaults_by_class(Words *w) { /* string Show(int v,int n=1) of T, and N has a Show of three values: t.Show(3) says all of them, t.Show(3,1). with_defaults cannot tell the two apart */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int g = 0; g < n; g++) {
    char *F = word_at(w, f[g].name), *C = class_around(w, f[g].name);
    int asks = 0, others = 0, first = -1;
    if (f[g].maker || !C || in_words(w, f[g].o + 1, (const char *const[]){"this", 0})) continue;
    char *values[12] = {0};
    int cuts[12][2];
    bool well = true;
    for (int a = f[g].o + 1; a < f[g].c && asks < 12; asks++) {
      int e = comma_between(w, a, f[g].c), q = find_sign(w, a, e, '=');
      if (q < e) { if (first < 0) first = asks; values[asks] = part(w, q + 1, e); cuts[asks][0] = q; cuts[asks][1] = e; well &= e == q + 2 || (e == q + 3 && sign(w, q + 1, '-')); }
      well &= !in_words(w, a, (const char *const[]){"params", "out", "ref", 0});
      a = e + 1;
    }
    if (first < 0 || asks >= 12 || !well || in_words(w, f[g].type - 1, (const char *const[]){"override", "virtual", "abstract", 0})) continue;
    for (int k = 1; k + 1 < w->n; k++) { /* also the ones without a body */
      if (!same_word(w, k, F) || k == f[g].name || !sign(w, k + 1, '(') || of_it(w, k) || !(sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) || in_words(w, k - 1, (const char *const[]){"return", "new", "await", "in", "else", 0})) continue;
      int c = closing(w, k + 1, w->n), many = 0;
      if (!strchr("{;=", w->w[c + 1].k)) continue;
      for (int a = k + 2; a < c; a = comma_between(w, a, c) + 1) many++;
      if (class_around(w, k) && eq(class_around(w, k), C)) well = false;
      others += many != asks;
    }
    if (!others || !well) continue;
    nhabits = 0;
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) well = false;
      if (!same_word(w, k, F) || !sign(w, k + 1, '(') || k == f[g].name) continue;
      int c = closing(w, k + 1, w->n), given = 0;
      if (!of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && strchr("{;=", w->w[c + 1].k) && !in_words(w, k - 1, (const char *const[]){"return", "new", "await", "in", "else", 0})) continue; /* another one is defined there */
      for (int a = k + 2; a < c; a = next_comma(w, a, c) + 1) { given++; well &= !(sign(w, a, 'a') && sign(w, a + 1, ':')); }
      char *O = class_around(w, k);
      if (of_it(w, k)) { int s = value_start(w, k - 1); if (s > 0 && same_word(w, s - 1, "new")) s--; O = s < 0 ? 0 : s == k - 2 && same_word(w, s, "this") ? O : s == k - 2 && class_named(w, word_at(w, s)) >= 0 ? word_at(w, s) : guess(w, s, k - 1); }
      if (!O) well = false;
      else if (eq(no_ask(O), C) && given < asks) {
        Buf b = {0};
        put(&b, "");
        for (int a = given; a < asks; a++) { well &= values[a] != 0; put(&b, fmt("%s%s", a ? "," : "", values[a] ? values[a] : "")); }
        cut_words(w, c, c, b.p);
      }
    }
    if (!well) continue;
    for (int a = first; a < asks; a++) if (values[a]) cut_words(w, cuts[a][0], cuts[a][1], "");
    return with_habits(w->s);
  }
  return 0;
}
static char *plain_pattern(char *t) { /* what stands between the quotes, as the pattern is */
  Buf b = {0};
  bool raw = t[0] == '@';
  put(&b, "");
  for (int i = raw ? 2 : 1; t[i] && t[i + 1]; i++) {
    if (raw && t[i] == '"' && t[i + 1] == '"') i++;
    else if (!raw && t[i] == '\\' && (t[i + 1] == '\\' || t[i + 1] == '"')) i++;
    put_n(&b, t + i, 1);
  }
  return b.p;
}
static int group_end(const char *p, int o) { /* the ) of the ( at o. -1: there is none */
  for (int i = o, d = 0; p[i]; i++) {
    if (p[i] == '\\' && p[i + 1]) { i++; continue; }
    if (p[i] == '[') { i++; if (p[i] == '^') i++; if (p[i] == ']') i++; while (p[i] && p[i] != ']') i += 1 + (p[i] == '\\' && p[i + 1]); if (!p[i]) return -1; continue; }
    if (p[i] == '(') d++;
    if (p[i] == ')' && --d == 0) return i;
  }
  return -1;
}
static bool takes_some(const char *p, int a, int b) { /* p[a..b) cannot match nothing: each of its ways has something in it that has to be there */
  bool some = false;
  for (int i = a; i < b; i++) {
    if (p[i] == '|') { if (!some) return false; some = false; continue; }
    bool one = !strchr("^$", p[i]);
    int e = i + 1;
    if (p[i] == '\\') { one = !strchr("bBAzZG", p[i + 1]); e = i + 2; }
    else if (p[i] == '[') { e = i + 1; if (p[e] == '^') e++; if (p[e] == ']') e++; while (e < b && p[e] != ']') e += 1 + (p[e] == '\\'); e++; }
    else if (p[i] == '(') {
      int z = group_end(p, i), in = i + 1;
      if (z < 0 || z >= b) return false;
      if (p[in] == '?') { if (p[in + 1] == ':') in += 2; else if (p[in + 1] == '<' && p[in + 2] != '=' && p[in + 2] != '!') { while (p[in] != '>') in++; in++; } else in = z; }
      one = in < z && takes_some(p, in, z);
      e = z + 1;
    }
    if (e < b && (strchr("*?", p[e]) || (p[e] == '{' && p[e + 1] == '0'))) one = false;
    if (e < b && strchr("*?+", p[e])) { e++; if (e < b && strchr("?+", p[e])) e++; }
    else if (e < b && p[e] == '{' && isdigit((unsigned char)p[e + 1])) { while (e < b && p[e] != '}') e++; e++; if (e < b && p[e] == '?') e++; }
    some |= one;
    i = e - 1;
  }
  return some;
}
static bool group_told(Words *w, char *which) { /* "" says that the group took no part: in every pattern of the program that has it, it cannot match nothing. which: 2, or "key" */
  bool found = false;
  for (int k = 1; k < w->n; k++) {
    char *t = word_at(w, k);
    if (!sign(w, k, '"') || *t == '$' || !strchr(t, '(')) continue;
    char *p = plain_pattern(t);
    int n = 0;
    for (int i = 0; p[i]; i++) {
      if (p[i] == '\\' && p[i + 1]) { i++; continue; }
      if (p[i] == '[') { i++; if (p[i] == '^') i++; if (p[i] == ']') i++; while (p[i] && p[i] != ']') i += 1 + (p[i] == '\\' && p[i + 1]); if (!p[i]) break; continue; }
      if (p[i] != '(') continue;
      bool named = p[i + 1] == '?' && p[i + 2] == '<' && p[i + 3] != '=' && p[i + 3] != '!';
      if (p[i + 1] == '?' && !named) continue;
      n++;
      int in = i + 1, z = group_end(p, i);
      if (z < 0) break;
      if (named) while (p[in - 1] != '>') in++;
      if (*which == '"' ? !(named && eq(slice((char *)p, i + 3, in - 1), slice(which, 1, (int)strlen(which) - 1))) : atoi(which) != n) continue;
      if (!takes_some(p, in, z)) return false;
      found = true;
    }
  }
  return found;
}
static char *groups_taken(Words *w) { /* m.Groups[1].Success: m.Groups[1].Value!="", where the group cannot match nothing. what is not known is refused */
  nhabits = 0;
  for (int i = 2; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".Groups[")) {
      char *t = word_at(w, i), *at = strstr(t, ".Groups["), *e = strchr(at, ']');
      if (e && !strncmp(e + 1, ".Success", 8)) { Habit h = {w->w[i].from + (int)(e - t) + 2, w->w[i].from + (int)(e - t) + 9, "GroupTookPart"}; ADD(habits_, nhabits, h); }
      continue;
    }
    if (!same_word(w, i, "Groups") || !of_it(w, i) || !sign(w, i + 1, '[')) continue;
    int e = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    if (e + 2 >= w->n || a < 1 || !sign(w, e + 1, '.') || !same_word(w, e + 2, "Success")) continue;
    if (same_word(w, i + 2, "0")) { cut_words(w, i - 1, e + 1, ""); continue; }
    if (e != i + 3 || !strchr("0\"", w->w[i + 2].k) || !group_told(w, word_at(w, i + 2))) { cut_words(w, e + 2, e + 3, "GroupTookPart"); continue; }
    bool not_ = sign(w, a - 1, '!');
    cut_words(w, a - not_, e + 3, fmt("(%s.Value%s\"\")", part(w, a, e + 1), not_ ? "==" : "!="));
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *put_in_call(Words *w) { /* all.Add(c,next=new Node());: next=new Node();all.Add(c,next); */
  for (int i = 3; i + 3 < w->n; i++) {
    if (!sign(w, i, 'a') || !sign(w, i + 1, '=') || strchr("=>", w->w[i + 2].k) || !strchr("(,", w->w[i - 1].k)) continue;
    int o = opens_at(w, i - 1), s = o < 2 ? -1 : its_statement(w, i), c = o < 2 ? 0 : closing(w, o, w->n), e = c ? next_comma(w, i, c) : 0;
    if (s < 0 || !sign(w, o, '(') || !sign(w, o - 1, 'a') || in_words(w, o - 1, (const char *const[]){"if", "while", "for", "foreach", "switch", "using", "lock", "return", 0}) || !sign(w, c + 1, ';') || !told_before(w, s, word_at(w, i)) || !before_plain(w, s, i)) continue;
    bool bare = bare_place(w, s);
    nhabits = 0;
    cut_words(w, s, s, fmt("%s%s;", bare ? "{" : "", part(w, i, e)));
    cut_words(w, i, e, word_at(w, i));
    if (bare) cut_words(w, c + 2, c + 2, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *zipped_asked(Words *w) { /* a.Zip(b).Count(p=>p.First!=p.Second): Enumerable.Range(0,Math.Min(a.Length,b.Length)).Count(at_=>a[at_]!=b[at_]) */
  for (int i = 2; i + 8 < w->n; i++) {
    if (!same_word(w, i, "Zip") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), z = closing(w, i + 1, w->n), m = z + 2;
    if (a < 1 || z + 8 >= w->n || next_comma(w, i + 2, z) < z || !sign(w, z + 1, '.') || !in_words(w, m, (const char *const[]){"Count", "All", "Any", "Sum", "Select", "Max", "Min", 0}) || !sign(w, m + 1, '(') || !sign(w, m + 2, 'a') || !pair(w, m + 3, "=>") || sign(w, m + 5, '{')) continue;
    int e = z, skip = 0; /* xs.Zip(xs.Skip(1)): each with the next one */
    if (z - 5 > i + 1 && sign(w, z - 1, ')') && sign(w, z - 2, '0') && sign(w, z - 3, '(') && same_word(w, z - 4, "Skip") && sign(w, z - 5, '.')) { e = z - 5; skip = atoi(word_at(w, z - 2)); }
    if (!plain_path(w, a, i - 1) || !(plain_path(w, i + 2, e) || (e == i + 3 && sign(w, i + 2, '"') && w->s[w->w[i + 2].from] != '$'))) continue;
    char *S = guess(w, a, i - 1), *T = guess(w, i + 2, e), *x[2] = {part(w, a, i - 1), part(w, i + 2, e)}, *many[2], *p = word_at(w, m + 2), *at;
    bool well = S && T;
    for (int q = 0; q < 2 && well; q++) {
      char *K = no_ask(q ? T : S);
      size_t n = strlen(K);
      many[q] = fmt(has_front(K, "List<") || has_front(K, "IReadOnlyList<") || has_front(K, "IList<") ? "%s.Count" : "%s.Length", x[q]);
      if (eq(K, "string")) { x[q] = fmt("%s.ToCharArray()", x[q]); many[q] = fmt("%s.Length", x[q]); } /* s[i] is a byte here */
      else if (!has_front(K, "List<") && !has_front(K, "IReadOnlyList<") && !has_front(K, "IList<") && !(n > 2 && K[n - 1] == ']' && K[n - 2] == '[')) well = false;
    }
    if (!well) continue;
    int c = closing(w, m + 1, w->n);
    at = free_name(w, "at_");
    if (skip) many[1] = fmt("Math.Max(0,%s-%d)", many[1], skip);
    for (int k = m + 5; k < c; k++) well &= !(sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), p)) && (!same_word(w, k, p) || of_it(w, k) || (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"First", "Second", 0})));
    if (!well) continue;
    nhabits = 0;
    cut_words(w, a, z + 1, fmt("Enumerable.Range(0,Math.Min(%s,%s))", many[0], many[1]));
    cut_words(w, m + 2, m + 3, at);
    for (int k = m + 5; k < c; k++) if (same_word(w, k, p) && !of_it(w, k)) { cut_words(w, k, k + 3, same_word(w, k + 2, "Second") ? skip ? fmt("%s[%s+%d]", x[1], at, skip) : fmt("%s[%s]", x[1], at) : fmt("%s[%s]", x[0], at)); k += 2; }
    return with_habits(w->s);
  }
  return 0;
}
static char *no_culture(Words *w) { /* string.Format(CultureInfo.InvariantCulture,"{0:F2}",x): as without it */
  nhabits = 0;
  for (int i = 2; i + 6 < w->n; i++)
    if (same_word(w, i, "Format") && of_it(w, i) && in_words(w, i - 2, (const char *const[]){"string", "String", 0}) && sign(w, i + 1, '(') && same_word(w, i + 2, "CultureInfo") && sign(w, i + 3, '.') && same_word(w, i + 4, "InvariantCulture") && sign(w, i + 5, ',')) cut_words(w, i + 2, i + 6, "");
  return with_habits(w->s);
}
static char *dates_by_number(Words *w) { /* string.Format("{0:MMM dd} {1}",when,n): $"{when:MMM dd} {n}" */
  nhabits = 0;
  bool decimals = anywhere(w, 0, w->n, "decimal") || anywhere(w, 0, w->n, "Decimal"); /* "{0:N2}" of a decimal */
  for (int i = 2; i + 4 < w->n; i++) {
    bool shown = in_words(w, i, (const char *const[]){"WriteLine", "Write", 0});
    if (!(shown || same_word(w, i, "Format")) || !of_it(w, i) || !in_words(w, i - 2, (const char *const[]){"string", "String", "Console", 0}) || !sign(w, i + 1, '(') || !sign(w, i + 2, '"')) continue;
    char *s = word_at(w, i + 2);
    bool dated = false;
    for (int k = 0; s[k] && !dated; k++) if (s[k] == '{' && isdigit((unsigned char)s[k + 1])) { k += 2; while (s[k] && !strchr(":}", s[k])) k++; if (s[k] == ':') dated = strchr("yMdHhmst", s[k + 1]) != 0 || (decimals && strchr("NFn0#P", s[k + 1])); if (!s[k]) break; }
    char *t = dated ? numbered(w, i + 1, w->n) : 0;
    int c = closing(w, i + 1, w->n);
    if (t) { if (shown) cut_words(w, i + 2, c, t); else cut_words(w, i - 2, c + 1, t); i = c; }
  }
  return with_habits(w->s);
}
static char *items_swapped(Words *w) { /* (m[0,k],m[1,k])=(m[1,k],m[0,k]); of a class that has this[..]: one after the other */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!sign(w, i, '(') || sign(w, i - 1, 'a') || !strchr("{};)", w->w[i - 1].k)) continue;
    int c = closing(w, i, w->n), o = c + 2, z = sign(w, c + 1, '=') && sign(w, o, '(') ? closing(w, o, w->n) : 0;
    if (!z || !sign(w, z + 1, ';') || next_comma(w, i + 1, c) >= c) continue;
    bool ours = false, plain = true;
    Buf b = {0}, t = {0};
    put(&b, "");
    put(&t, "");
    char *name = free_name(w, "held_");
    int q = 1, x = i + 1, y = o + 1;
    for (; x < c && y < z && plain; q++) {
      int xe = next_comma(w, x, c), ye = next_comma(w, y, z);
      if (sign(w, xe - 1, ']')) { int s = opens_at(w, xe - 2); char *T = s > x ? guess(w, x, s) : 0; if (T && class_named(w, no_ask(T)) >= 0) ours = true; if (s == x + 1 && same_word(w, x, "this")) ours = true; }
      for (int k = x; k < xe; k++) if (strchr("({", w->w[k].k) || pair(w, k, "++") || pair(w, k, "--")) plain = false;
      put(&b, fmt("var %s%d=%s;", name, q, part(w, y, ye)));
      put(&t, fmt("%s=%s%d;", part(w, x, xe), name, q));
      x = xe + 1; y = ye + 1;
    }
    if (!ours || !plain || x < c || y < z) continue;
    nhabits = 0;
    cut_words(w, i, z + 2, fmt("{%s%s}", b.p, t.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *params_shown(Words *w) { /* Add(params object[] cells), and all it does with them is to show them: params string[], and what is given is shown where it is given */
  for (int i = 3; i + 6 < w->n; i++) {
    if (!same_word(w, i, "params") || !same_word(w, i + 1, "object")) continue;
    int t = i + 2 + sign(w, i + 2, '?'), a = t + 2, c = a + 1, o = opens_at(w, a);
    if (!sign(w, t, '[') || !sign(w, t + 1, ']') || !sign(w, a, 'a') || !sign(w, c, ')') || o < 2 || !sign(w, o - 1, 'a')) continue;
    char *A = word_at(w, a), *F = word_at(w, o - 1), *C = class_around(w, o - 1), *each = 0;
    int from = c + 1, to = sign(w, from, '{') ? closing(w, from, w->n) : pair(w, from, "=>") ? find_sign(w, from, w->n, ';') : 0, before = 0;
    bool well = to > from && C;
    for (int k = o + 1; k < i; k++) { if (strchr("([{<", w->w[k].k)) well = false; before += sign(w, k, ','); }
    for (int k = from; k < to && well; k++) {
      if (in_words(w, k, (const char *const[]){"is", "as", "switch", "GetType", "Equals", "object", "typeof", "Format", "OfType", "Cast", 0}) || pair(w, k, "==") || pair(w, k, "!=")) { well = false; break; }
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("{%s", A))) well = false;
      if (!same_word(w, k, A) || of_it(w, k)) continue;
      if (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Length", "Select", 0})) continue;
      if (sign(w, k + 1, ')') && same_word(w, k - 1, "in")) { each = word_at(w, k - 2); continue; }
      int j = opens_at(w, k);
      if (sign(w, k + 1, ')') && sign(w, k - 1, ',') && j > 2 && in_words(w, j - 1, (const char *const[]){"Join", 0}) && in_words(w, j - 3, (const char *const[]){"string", "String", 0})) continue;
      well = false;
    }
    for (int k = from; k < to && well && each; k++) if (same_word(w, k, each) && !of_it(w, k) && sign(w, k + 1, ':')) well = false;
    if (!well) continue;
    int same = 0;
    for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, F) && sign(w, k + 1, '(') && !of_it(w, k) && (sign(w, k - 1, 'a') || shuts_type(w, k - 1)) && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "await", "new", "throw", 0}) && eq(class_around(w, k), C)) same++;
    if (same != 1) continue;
    nhabits = 0;
    cut_words(w, i + 1, t, "string");
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) well = false;
      if (k == o - 1 || !same_word(w, k, F)) continue;
      if (!sign(w, k + 1, '(')) { if (!sign(w, k + 1, '=') && !of_it(w, k)) well = false; continue; }
      if (of_it(w, k)) {
        int v = value_start(w, k - 1);
        if (v > 0 && same_word(w, v - 1, "new")) v--;
        char *T = v < 0 ? 0 : same_word(w, k - 2, C) || (same_word(w, k - 2, "this") && !of_it(w, k - 2)) ? C : guess(w, v, k - 1);
        if (!T) { well = false; break; }
        if (!eq(no_ask(T), C)) continue;
      } else { char *I = class_around(w, k); if (!I || !eq(I, C)) continue; }
      int z = closing(w, k + 1, w->n), nth = 0;
      for (int x = k + 2; x < z && well; nth++) {
        int e = next_comma(w, x, z);
        if (nth >= before && !(e == x + 1 && same_word(w, x, "null"))) {
          char *T = guess(w, x, e);
          if (!T || strchr(T, '[') || strchr(T, '<') || eq(T, "object") || strchr(T, '?') || pair(w, x + 1, "=>")) { well = T && eq(T, "string?"); if (!well) break; }
          if (sign(w, x + 1, ':')) well = false; /* cells:xs */
          int g = class_named(w, no_ask(T));
          if (has_front(T, "string")) ;
          else if (g >= 0 && in_words(w, g - 1, (const char *const[]){"class", "interface", "record", 0})) cut_words(w, x, e, same_word(w, x, "new") ? fmt("(%s).ToString()", part(w, x, e)) : plain_path(w, x, e) ? fmt("(%s==null?null:%s.ToString())", part(w, x, e), part(w, x, e)) : fmt("(%s)?.ToString()", part(w, x, e)));
          else cut_words(w, x, e, fmt("(%s).ToString()", part(w, x, e)));
        }
        x = e + 1;
      }
    }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static bool calls_nothing(Words *w, int a, int b) { for (int k = a; k < b; k++) if (strchr("{}\"?", w->w[k].k) || pair(w, k, "++") || pair(w, k, "--") || pair(w, k, "=>") || (sign(w, k, '(') && k > a && (sign(w, k - 1, 'a') || sign(w, k - 1, ')')))) return false; return true; }
static char *group_compared(Words *w) { /* (a*2).CompareTo(b+1): ((a*2)<(b+1)?-1:(a*2)>(b+1)?1:0) */
  nhabits = 0;
  for (int i = 3; i + 2 < w->n; i++) {
    if (same_word(w, i, "CompareTo") && sign(w, i - 1, '.') && sign(w, i - 2, 'a') && !of_it(w, i - 2) && sign(w, i + 1, '(')) { /* Small.CompareTo(o.Small), where it is abstract */
      char *X = word_at(w, i - 2), *I = class_around(w, i);
      int z = closing(w, i + 1, w->n), k = I ? class_named(w, I) : -1;
      char *K = k < 0 || told_before(w, i, X) > k || !plain_path(w, i + 2, z) ? 0 : member_type(w, I, X, false);
      bool open = false;
      for (int q = 1; q < w->n && K && !open; q++) open = same_word(w, q, X) && sign(w, q + 1, '{') && word_in(w, its_statement(w, q) < 0 ? q : its_statement(w, q), q, "abstract");
      if (!open || !(number_rank(K) || eq(K, "char"))) continue;
      char *y = part(w, i + 2, z);
      cut_words(w, i - 2, z + 1, eq(K, "char") ? fmt("((int)%s-(int)%s)", X, y) : fmt("(%s<%s?-1:%s>%s?1:0)", X, y, X, y));
      i = z;
      continue;
    }
    if (!same_word(w, i, "CompareTo") || !of_it(w, i) || !sign(w, i - 2, ')') || !sign(w, i + 1, '(')) continue;
    int o = opens_at(w, i - 3), c = closing(w, i + 1, w->n);
    if (!sign(w, o, '(') || (o > 0 && ((sign(w, o - 1, 'a') && !in_words(w, o - 1, (const char *const[]){"return", "in", "case", 0})) || strchr(")]", w->w[o - 1].k) || (sign(w, o - 1, '>') && !pair(w, o - 2, "=>")))) || !calls_nothing(w, o + 1, i - 2) || !calls_nothing(w, i + 2, c) || c == i + 2) continue;
    char *T = guess(w, o + 1, i - 2), *x = part(w, o, i - 1), *y = part(w, i + 2, c);
    if (!T || !number_rank(T)) continue;
    if (c > i + 3) y = fmt("(%s)", y);
    cut_words(w, o, c + 1, fmt("(%s<%s?-1:%s>%s?1:0)", x, y, x, y));
    i = c;
  }
  return with_habits(w->s);
}
static char *kept_behind(Words *w) { /* while(line.Count>0&&(free=F())>=0){..}: while(line.Count>0){free=F();if(!(free>=0))break;..}. if(a&&(k=F())>2)S; too, without an else */
  for (int i = 1; i + 6 < w->n; i++) {
    bool loop = same_word(w, i, "while");
    if (!(loop || same_word(w, i, "if")) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), m = i + 2;
    if (loop && (sign(w, c + 1, ';') || (sign(w, i - 1, '}') && same_word(w, header_word(w, opens_at(w, i - 2)), "do")))) continue;
    bool either = false;
    for (int k = i + 2; k < c; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } either |= pair(w, k, "||") || (sign(w, k, '?') && !sign(w, k + 1, '.')) || pair(w, k, "=>"); }
    if (either) continue;
    for (; m < c; m++) {
      if (strchr("([{", w->w[m].k)) { m = closing(w, m, c); continue; }
      if (pair(w, m, "&&") && sign(w, m + 2, '(') && sign(w, m + 3, 'a') && sign(w, m + 4, '=') && !strchr("=>", w->w[m + 5].k)) break;
    }
    if (m >= c) continue;
    int z = closing(w, m + 2, c), e = statement_end(w, c + 1, w->n), first = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) + 1 : e;
    if (z >= c || !strchr("<>=!", w->w[z + 1].k) || e <= c || !told_before(w, i, word_at(w, m + 3)) || (!loop && (first != e || same_word(w, e, "else") || same_word(w, i - 1, "else") || (!sign(w, c + 1, '{') && word_in(w, c + 1, e, "else"))))) continue;
    char *x = word_at(w, m + 3), *cond = fmt("%s%s", x, part(w, z + 1, c));
    nhabits = 0;
    cut_words(w, m, c + 1, fmt("){%s;if(%s%s%s)%s", part(w, m + 3, z), loop ? "!(" : "", cond, loop ? ")" : "", loop ? "break;" : ""));
    cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *added_and_told(Words *w) { /* return sb.Append(x).ToString();: sb.Append(x);return sb.ToString(); */
  for (int i = 1; i + 9 < w->n; i++) {
    if (!same_word(w, i, "return") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '.') || !in_words(w, i + 3, (const char *const[]){"Append", "AppendLine", "Insert", 0})) continue;
    int e = find_sign(w, i, w->n, ';');
    char *T = e < w->n && sign(w, e - 1, ')') && sign(w, e - 2, '(') && same_word(w, e - 3, "ToString") && sign(w, e - 4, '.') && sign(w, e - 5, ')') ? guess(w, i + 1, i + 2) : 0;
    if (!T || !eq(no_ask(T), "StringBuilder")) continue;
    bool bare = bare_place(w, i), chain = true;
    for (int k = i + 3; k < e - 4;) { if (!in_words(w, k, (const char *const[]){"Append", "AppendLine", "Insert", 0}) || !sign(w, k + 1, '(')) { chain = false; break; } k = closing(w, k + 1, e) + 2; }
    if (!chain) continue;
    nhabits = 0;
    cut_words(w, i, e, fmt("%s%s;return %s.ToString()", bare ? "{" : "", part(w, i + 1, e - 4), word_at(w, i + 1)));
    if (bare) cut_words(w, e + 1, e + 1, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *plain_matches(Words *w) { /* Regex.Matches(s,"x").Cast<Match>().Select(m=>m.Value): what comes out are matches as it is */
  nhabits = 0;
  for (int i = 3; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Cast", "OfType", 0}) || !of_it(w, i) || !sign(w, i + 1, '<') || !same_word(w, i + 2, "Match") || !sign(w, i + 3, '>') || !sign(w, i + 4, '(') || !sign(w, i + 5, ')')) continue;
    int o = sign(w, i - 2, ')') ? opens_at(w, i - 3) : 0, s = o ? 0 : value_start(w, i - 1);
    char *T = s > 0 ? guess(w, s, i - 1) : 0;
    if ((o > 1 && same_word(w, o - 1, "Matches")) || (T && eq(no_ask(T), "MatchCollection"))) cut_words(w, i - 1, i + 6, "");
  }
  return with_habits(w->s);
}
static char *split_by_several(Words *w) { /* text.Split(new[]{"\r\n","\n"},StringSplitOptions.None): what comes first of them cuts, and at one place the one that is named first */
  char *P = class_named(w, "PartsBetween") >= 0 ? "PartsBetween" : anywhere(w, 0, w->n, "PartsBetween") ? 0 : "PartsBetween";
  nhabits = 0;
  for (int i = 2; i + 8 < w->n && P; i++) {
    if (!same_word(w, i, "Split") || !of_it(w, i) || !sign(w, i + 1, '(') || !same_word(w, i + 2, "new")) continue;
    int o = i + 3 + same_word(w, i + 3, "string"), c = closing(w, i + 1, w->n), s = value_start(w, i - 1);
    if (!sign(w, o, '[') || !sign(w, o + 1, ']') || !sign(w, o + 2, '{') || s < 0) continue;
    int z = closing(w, o + 2, w->n), many = 0, all = -1;
    bool texts = true;
    for (int k = o + 3; k < z; k = next_comma(w, k, z) + 1) { many++; texts &= sign(w, k, '"') && w->s[w->w[k].from] == '"' && w->w[k].to > w->w[k].from + 2 && next_comma(w, k, z) == k + 1; }
    if (!texts || many < 2 || !sign(w, z + 1, ',') || !same_word(w, z + 2, "StringSplitOptions") || z + 5 != c) continue;
    if (same_word(w, z + 4, "None")) all = 1;
    if (same_word(w, z + 4, "RemoveEmptyEntries")) all = 0;
    if (all < 0) continue;
    cut_words(w, s, c + 1, fmt("%s.Of(%s,%s,%s)", P, part(w, s, i - 1), fmt("new string[]{%s}", part(w, o + 3, z)), all ? "true" : "false"));
    i = c;
  }
  if (!nhabits) return 0;
  char *now = with_habits(w->s);
  return class_named(w, "PartsBetween") >= 0 ? now : fmt("%s\nstatic class PartsBetween{public static string[] Of(string text,string[] by,bool all){var made=new List<string>();var next=new int[by.Length];for(int q=0;q<by.Length;q++)next[q]=text.IndexOf(by[q]);int from=0;while(true){int best=-1;for(int q=0;q<by.Length;q++){if(next[q]>=0&&next[q]<from)next[q]=text.IndexOf(by[q],from);if(next[q]>=0&&(best<0||next[q]<next[best]))best=q;}if(best<0)break;if(all||next[best]>from)made.Add(text.Substring(from,next[best]-from));from=next[best]+by[best].Length;}if(all||from<text.Length)made.Add(text.Substring(from));return made.ToArray();}}\n", now);
}
static char *value_with_places(Words *w) { /* kv.Value.Select((n,i)=>..): var places_=kv.Value; in front, and places_.Select(..) */
  for (int i = 4; i + 6 < w->n; i++) {
    if (!same_word(w, i, "Select") || !sign(w, i - 1, '.') || !same_word(w, i - 2, "Value") || !sign(w, i - 3, '.') || !sign(w, i - 4, 'a') || of_it(w, i - 4) || !sign(w, i + 1, '(') || !sign(w, i + 2, '(') || !sign(w, i + 3, 'a') || !sign(w, i + 4, ',')) continue;
    int s = its_statement(w, i), d = told_before(w, i, word_at(w, i - 4));
    if (s < 1 || d <= 0 || d > s) continue; /* reading it changes nothing */
    bool bare = bare_place(w, s);
    int e = bare ? statement_end(w, s, w->n) : 0;
    char *name = free_name(w, "places_");
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", name, part(w, i - 4, i - 1)));
    cut_words(w, i - 4, i - 1, name);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *counted_when_made(Words *w) { /* m[k]=new E{V=v,Tick=++clock};: ++clock;m[k]=new E{V=v,Tick=clock}; */
  static Thrower f[400];
  int n = -1;
  for (int i = 3; i + 3 < w->n; i++) {
    if (!sign(w, i, '=') || !sign(w, i - 1, 'a') || !strchr("{,", w->w[i - 2].k) || strchr("=>", w->w[i + 1].k)) continue;
    bool front = pair(w, i + 1, "++") || pair(w, i + 1, "--");
    int o = opens_at(w, i - 2), a = front ? i + 3 : i + 1, e = sign(w, a, 'a') ? path_end(w, a) + 1 : w->n;
    if (!sign(w, o, '{') || e + 2 >= w->n || (!front && !pair(w, e, "++") && !pair(w, e, "--"))) continue;
    int z = front ? e : e + 2, m = o - 1;
    if (!strchr(",}", w->w[z].k)) continue;
    if (sign(w, m, ')')) m = opens_at(w, m - 1) - 1;
    while (m > 1 && strchr("a.<>,", w->w[m].k) && !same_word(w, m, "new")) m--;
    int s = same_word(w, m, "new") ? its_statement(w, m) : -1, end = s < 1 ? 0 : statement_end(w, s, w->n), seen = 0;
    if (n < 0) n = functions_of(w, f, 400);
    if (s < 1 || around_it(f, n, i) < 0) continue;
    char *x = part(w, a, e), *last = word_at(w, e - 1);
    bool well = true;
    for (int k = s; k < end && well; k++) {
      if (pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "=>") || (sign(w, k, '?') && !sign(w, k + 1, '>')) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), last))) well = false;
      if (same_word(w, k, last) && !(sign(w, k + 1, '=') && k < i && k > o)) seen++;
      if (sign(w, k, 'a') && sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && own_way(w, word_at(w, k))) well = false;
      if (in_words(w, k, (const char *const[]){"if", "while", "for", "foreach", "switch", "yield", 0})) well = false;
    }
    if (!well || seen != 1) continue;
    bool bare = bare_place(w, s);
    char *was = front ? 0 : free_name(w, "was_");
    nhabits = 0;
    cut_words(w, s, s, front ? fmt("%s%s%s;", bare ? "{" : "", x, part(w, i + 1, i + 3)) : fmt("%svar %s=%s;%s%s;", bare ? "{" : "", was, x, x, part(w, e, e + 2)));
    cut_words(w, i + 1, z, front ? x : was);
    if (bare) cut_words(w, end, end, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *spans_parsed(Words *w) { /* TimeSpan.Parse("09:15"), TimeSpan.TryParse(s,out var t) */
  if (anywhere(w, 0, w->n, "SpanReader") || class_named(w, "TimeSpan") >= 0) return 0;
  bool parse = false, tries = false;
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (!of_it(w, i) || !same_word(w, i - 2, "TimeSpan") || of_it(w, i - 2) || !sign(w, i + 1, '(') || !in_words(w, i, (const char *const[]){"Parse", "TryParse", 0})) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c);
    if (same_word(w, i, "Parse") ? m < c : m >= c || !same_word(w, m + 1, "out") || next_comma(w, m + 1, c) < c) continue;
    if (same_word(w, i, "Parse")) parse = true; else tries = true;
    cut_words(w, i - 2, i + 1, same_word(w, i, "Parse") ? "SpanReader.SpanOf" : "SpanReader.TrySpan");
  }
  if (!nhabits) return 0;
  return fmt("%s\n%s%s%s}\n", with_habits(w->s), "static class SpanReader{static int SpanPart(string s,int most){if(s.Length<1||s.Length>9)return -1;int n=0;foreach(char c in s){if(c<'0'||c>'9')return -1;n=n*10+(c-'0');}return n>most?-2:n;}static long SpanTicks(string text){if(text==null)return -1;string s=text.Trim();var p=s.Split(':');int days=0;string hours=p[0];int seconds=0;long rest=0;if(p.Length>4)return -1;if(p.Length==1){int d=SpanPart(p[0],10675199);return d<0?d:d*864000000000;}int first=1;if(p.Length==4){days=SpanPart(p[0],10675199);if(days<0)return days;hours=p[1];first=2;}else{int dot=hours.IndexOf(\".\");if(dot>=0){days=SpanPart(hours.Substring(0,dot),10675199);if(days<0)return days;hours=hours.Substring(dot+1);}}if(p.Length==3&&p[0].IndexOf(\".\")<0&&p[2].IndexOf(\".\")<0&&SpanPart(p[0],23)==-2){days=SpanPart(p[0],10675199);if(days<0)return days;hours=p[1];first=2;}int h=SpanPart(hours,23);if(h<0)return h;int m=SpanPart(p[first],59);if(m<0)return m;if(p.Length>first+1){string last=p[first+1];int dot=last.IndexOf(\".\");if(dot>=0){string f=last.Substring(dot+1);last=last.Substring(0,dot);if(f.Length<1)return -1;if(f.Length>7)return -2;int g=SpanPart(f.PadRight(7,'0'),9999999);if(g<0)return g;rest=g;}seconds=SpanPart(last,59);if(seconds<0)return seconds;}return ((days*24L+h)*3600+m*60+seconds)*10000000+rest;}", tries ? "public static bool TrySpan(string text,out TimeSpan made){bool below=text!=null&&text.Trim().StartsWith(\"-\");long t=SpanTicks(below?text.Trim().Substring(1):text);made=TimeSpan.FromTicks(t<0?0:below?-t:t);return t>=0;}" : "", parse ? "public static TimeSpan SpanOf(string text){bool below=text.Trim().StartsWith(\"-\");long t=SpanTicks(below?text.Trim().Substring(1):text);if(t==-1)throw new FormatException($\"String '{text}' was not recognized as a valid TimeSpan.\");if(t==-2)throw new OverflowException($\"The TimeSpan string '{text}' could not be parsed because at least one of the numeric components is out of range or contains too many digits.\");return TimeSpan.FromTicks(below?-t:t);}" : "");
}
static char *maps_joined(Words *w) { /* foreach(var t in a.Concat(b)) of two dictionaries: a list of their pairs in front of it */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "Concat") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int a = value_start(w, i - 1), c = closing(w, i + 1, w->n), s = its_statement(w, i);
    if (a < 1 || c >= w->n || s < 1 || !plain_path(w, a, i - 1) || !plain_path(w, i + 2, c)) continue;
    char *S = guess(w, a, i - 1), *T = guess(w, i + 2, c);
    if (!S || !T || !a_map(no_ask(S)) || !a_map(no_ask(T)) || !before_plain(w, s, a)) continue;
    char *K = type_arg(no_ask(S), 0), *V = type_arg(no_ask(S), 1), *both = free_name(w, "both_"), *one = free_name(w, "one_");
    if (!K || !V) continue;
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    Buf b = {0};
    put(&b, fmt("%svar %s=new List<KeyValuePair<%s,%s>>();", bare ? "{" : "", both, K, V));
    for (int q = 0; q < 2; q++) put(&b, fmt("foreach(var %s in %s)%s.Add(new KeyValuePair<%s,%s>(%s.Key,%s.Value));", one, q ? part(w, i + 2, c) : part(w, a, i - 1), both, K, V, one, one));
    nhabits = 0;
    cut_words(w, s, s, b.p);
    cut_words(w, a, c + 1, both);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static int functions_type(Words *w, int v) { /* static void F(int a)=>: where void stands, for the => at v */
  int o = sign(w, v - 1, ')') ? opens_at(w, v - 2) : v;
  return o - 2;
}
static char *cast_upwards(Words *w) { /* var nodes=xs.Select(g=>(Node)new Leaf(g)).ToList();: a List<Node>, and each is put into it. (Node)new Leaf(3) where a Node is wanted is new Leaf(3) */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!sign(w, i, '(') || !sign(w, i + 1, 'a') || !sign(w, i + 2, ')') || !same_word(w, i + 3, "new") || !sign(w, i + 4, 'a') || class_named(w, word_at(w, i + 1)) < 0) continue;
    char *N = word_at(w, i + 1);
    if (!kind_of(w, word_at(w, i + 4), N) || same_word(w, i + 4, N)) continue;
    int e = value_end(w, i + 3, w->n);
    nhabits = 0;
    if (sign(w, i - 1, '=') && sign(w, i - 2, 'a') && same_word(w, i - 3, "var") && sign(w, e, ';')) { cut_words(w, i - 3, i - 2, N); cut_words(w, i, i + 3, ""); return with_habits(w->s); }
    if ((sign(w, i - 1, '=') && sign(w, i - 2, 'a')) || same_word(w, i - 1, "return")) { cut_words(w, i, i + 3, ""); return with_habits(w->s); }
    int o = i - 5, c = e; /* .Select(g=>(N)new L(..)).ToList() */
    if (o < 4 || !pair(w, i - 2, "=>") || !sign(w, i - 3, 'a') || !sign(w, i - 4, '(') || !same_word(w, o, "Select") || !of_it(w, o) || !sign(w, c, ')') || !sign(w, c + 1, '.') || !in_words(w, c + 2, (const char *const[]){"ToList", "ToArray", 0}) || !sign(w, c + 3, '(') || !sign(w, c + 4, ')')) continue;
    int a = value_start(w, o - 1), s = its_statement(w, o);
    if (sign(w, c + 5, ')') || sign(w, c + 5, ',')) { /* return new E(tag,xs.Select(t=>(N)new T(t)).ToArray()); */
      int v = s < 0 ? arrow_member(w, i - 3) : -1, z = v < 0 ? w->n : find_sign(w, v, w->n, ';');
      if (v > 0 && z < w->n) { nhabits = 0; cut_words(w, v, v + 2, same_word(w, functions_type(w, v), "void") ? "{" : "{return "); cut_words(w, z, z + 1, ";}"); return with_habits(w->s); }
      if (s < 0 || a < 1 || bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", 0}) || !before_plain(w, s, a)) continue;
      char *made = free_name(w, "made_");
      nhabits = 0;
      cut_words(w, s, s, fmt("var %s=new List<%s>();foreach(var %s in %s)%s.Add(%s);", made, N, word_at(w, i - 3), part(w, a, o - 1), made, part(w, i + 3, e)));
      cut_words(w, a, c + 5, same_word(w, c + 2, "ToList") ? made : fmt("%s.ToArray()", made));
      return with_habits(w->s);
    }
    if (!sign(w, c + 5, ';')) continue;
    if (a < 5 || s < 1 || !sign(w, a - 1, '=') || !sign(w, a - 2, 'a') || a - 3 != s || !same_word(w, s, "var") || bare_place(w, s)) continue;
    char *made = word_at(w, a - 2), *list = same_word(w, c + 2, "ToList") ? made : free_name(w, "made_");
    cut_words(w, s, c + 6, fmt("var %s=new List<%s>();foreach(var %s in %s)%s.Add(%s);%s", list, N, word_at(w, i - 3), part(w, a, o - 1), list, part(w, i + 3, e), list == made ? "" : fmt("var %s=%s.ToArray();", made, list)));
    return with_habits(w->s);
  }
  return 0;
}
static char *asked_by_name(Words *w) { /* names.Where(seen.Contains), where a StringComparer is about: names.Where(it_=>seen.Contains(it_)), so that the set is asked in its own way */
  nhabits = 0;
  char *it = 0;
  for (int i = 4; i + 1 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Contains", "ContainsKey", 0}) || !of_it(w, i) || !sign(w, i + 1, ')')) continue;
    int a = value_start(w, i - 1);
    if (a < 3 || !sign(w, a - 1, '(') || !in_words(w, a - 2, (const char *const[]){"Where", "Any", "All", "Count", "First", "FirstOrDefault", "Last", "LastOrDefault", "RemoveAll", "RemoveWhere", "Exists", "FindAll", "Find", "TakeWhile", "SkipWhile", 0}) || !plain_path(w, a, i + 1)) continue;
    if (!it) it = free_name(w, "asked_");
    cut_words(w, a, i + 1, fmt("%s=>%s(%s)", it, part(w, a, i + 1), it));
  }
  return with_habits(w->s);
}
static char *sorted_in_kind(Words *w) { /* nodes.Sort(); of an abstract class with a CompareTo: each is put where it belongs, by halves */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!same_word(w, i, "Sort") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), a = value_start(w, i - 1);
    bool own = c == i + 2 || (sign(w, i + 2, '(') && sign(w, i + 3, 'a') && sign(w, i + 4, ',') && sign(w, i + 5, 'a') && sign(w, i + 6, ')') && pair(w, i + 7, "=>") && same_word(w, i + 9, word_at(w, i + 3)) && sign(w, i + 10, '.') && same_word(w, i + 11, "CompareTo") && sign(w, i + 12, '(') && same_word(w, i + 13, word_at(w, i + 5)) && sign(w, i + 14, ')') && c == i + 15);
    if (!own || a < 1 || !sign(w, c + 1, ';')) continue;
    char *L = guess(w, a, i - 1), *E = L && has_front(L, "List<") ? each_of(L) : 0;
    int k = E ? class_named(w, no_ask(E)) : -1;
    if (k < 1 || !same_word(w, k - 1, "class") || !member_type(w, E, "CompareTo", true)) continue;
    bool several = word_in(w, header_start(w, k), k, "abstract");
    for (int q = 1; q + 1 < w->n && !several; q++) several = same_word(w, q - 1, "class") && base_of(w, q) == k;
    if (!several) continue;
    char *S = fmt("%sOrder", no_ask(E));
    bool there = class_named(w, S) >= 0;
    if (!there && anywhere(w, 0, w->n, S)) continue;
    nhabits = 0;
    cut_words(w, a, c + 1, fmt("%s.PutInOrder(%s)", S, part(w, a, i - 1)));
    char *now = with_habits(w->s);
    return there ? now : fmt("%s\nstatic class %s{public static void PutInOrder(List<%s> xs){for(int size=1;size<xs.Count;size*=2){var made=new List<%s>();for(int from=0;from<xs.Count;from+=size*2){int mid=Math.Min(from+size,xs.Count),end=Math.Min(from+size*2,xs.Count),l=from,r=mid;while(l<mid||r<end){if(r>=end||(l<mid&&xs[l].CompareTo(xs[r])<=0)){made.Add(xs[l]);l++;}else{made.Add(xs[r]);r++;}}}for(int k=0;k<made.Count;k++)xs[k]=made[k];}}}\n", now, S, E, E);
  }
  return 0;
}
static char *made_and_set(Words *w) { /* class Order{public Order(){Id=7;}}, new Order{Name="a"}: Order.MadeOrderName("a"), which makes one by its constructor and then sets the name */
  static Thrower f[400];
  int n = -1;
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !strchr("({", w->w[i + 2].k) || same_word(w, i - 1, "throw") || same_word(w, i - 1, "with")) continue;
    char *C = word_at(w, i + 1);
    int k = class_named(w, C), o = i + 2, a = 0, z;
    if (k < 1 || !in_words(w, k - 1, (const char *const[]){"class", "struct", 0}) || (k > 1 && same_word(w, k - 2, "record")) || sign(w, k + 1, '(') || sign(w, k + 1, '<')) continue;
    if (sign(w, o, '(')) { a = o; o = closing(w, o, w->n) + 1; }
    if (!sign(w, o, '{') || (z = closing(w, o, w->n)) >= w->n || z == o + 1) continue;
    if (n < 0) n = functions_of(w, f, 400);
    int own = 0, which = -1, given = 0;
    for (int q = 0; q < n; q++) if (f[q].type == f[q].name && same_word(w, f[q].name, C) && !same_word(w, f[q].name - 1, "static")) own++;
    if (a) for (int x = a + 1; x < o - 1; x = next_comma(w, x, o - 1) + 1) { given++; if (sign(w, x + 1, ':')) given = 99; }
    if (!own) { /* that of its parent */
      bool up = false;
      for (int b = k, deep = 0; deep < 9 && !up && (b = base_of(w, b)) >= 0; deep++) for (int q = 0; q < n; q++) up |= f[q].type == f[q].name && same_word(w, f[q].name, word_at(w, b));
      if (!up || given) continue;
    } else {
      int fits = 0;
      for (int q = 0; q < n; q++) {
        if (f[q].type != f[q].name || !same_word(w, f[q].name, C) || same_word(w, f[q].name - 1, "static")) continue;
        int least = 0, most = 0;
        for (int p = f[q].o + 1; p < f[q].c; p = comma_between(w, p, f[q].c) + 1) { most++; int e = comma_between(w, p, f[q].c); if (find_sign(w, p, e, '=') >= e) least++; if (in_words(w, p, (const char *const[]){"out", "ref", "params", "in", 0})) most = -99; }
        if (given >= least && given <= most) { fits++; which = q; }
      }
      if (fits != 1) continue;
    }
    Buf name = {0}, takes = {0}, sets = {0}, args = {0}, hands = {0};
    put(&name, fmt("Made%s", C)); put(&takes, ""); put(&sets, ""); put(&args, ""); put(&hands, "");
    if (given) put(&name, fmt("%d", given));
    for (int p = which < 0 ? 0 : f[which].o + 1, q = 0; q < given; q++) {
      int e = comma_between(w, p, f[which].c), d = find_sign(w, p, e, '=');
      put(&takes, fmt("%s%s", takes.n ? "," : "", part(w, p, d)));
      put(&hands, fmt("%s%s", hands.n ? "," : "", word_at(w, d - 1)));
      p = e + 1;
    }
    if (given) put(&args, part(w, a + 1, o - 1));
    bool well = true;
    for (int x = o + 1; x < z && well; ) {
      int e = next_comma(w, x, z);
      char *X = word_at(w, x), *T = sign(w, x, 'a') && sign(w, x + 1, '=') && !strchr("{=>", w->w[x + 2].k) ? member_type(w, C, X, false) : 0;
      if (!T) { well = false; break; }
      put(&name, X);
      put(&takes, fmt("%s%s %s_", takes.n ? "," : "", T, X));
      put(&sets, fmt("made_.%s=%s_;", X, X));
      put(&args, fmt("%s%s", args.n ? "," : "", part(w, x + 2, e)));
      x = e + 1;
    }
    if (!well) continue;
    int at = find_sign(w, k, w->n, '{'), over = closing(w, at, w->n);
    if (at >= w->n) continue;
    bool busy = false, asks = false; /* the constructor counts something of the class, and what is set is worked out by calls: first the one, then the other */
    for (int x = o + 1; x < z; x++) asks |= sign(w, x, '(') && sign(w, x - 1, 'a');
    for (int x = at + 1; x < over && asks && !busy; x++) {
      if (!same_word(w, x, "static") || in_words(w, x + 1, (const char *const[]){"readonly", "class", 0})) continue;
      int t = whole_type(w, x + 1, over);
      if (t <= x + 1 || !sign(w, t, 'a') || sign(w, t + 1, '(')) continue;
      for (int q = 0; q < n; q++) if (f[q].type == f[q].name && same_word(w, f[q].name, C)) busy |= word_in(w, f[q].open, f[q].end, word_at(w, t));
      for (int x2 = at + 1; x2 < over; x2++) busy |= x2 != t && same_word(w, x2, word_at(w, t)) && (pair(w, x2 + 1, "++") || pair(w, x2 - 2, "++")) && around_it(f, n, x2) < 0;
    }
    if (busy) {
      int s = its_statement(w, i);
      if (s < 1 || around_it(f, n, i) < 0 || !before_plain(w, s, i)) continue;
      bool bare = bare_place(w, s);
      int e = bare ? statement_end(w, s, w->n) : 0;
      char *made = free_name(w, "made_");
      Buf b = {0};
      put(&b, fmt("%svar %s=new %s%s;", bare ? "{" : "", made, C, a ? part(w, a, o) : "()"));
      for (int x = o + 1; x < z;) { int m = next_comma(w, x, z); put(&b, fmt("%s.%s;", made, part(w, x, m))); x = m + 1; }
      nhabits = 0;
      cut_words(w, s, s, b.p);
      cut_words(w, i, z + 1, made);
      if (bare) cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
    nhabits = 0;
    cut_words(w, i, z + 1, fmt("%s.%s(%s)", C, name.p, args.p));
    if (!anywhere(w, 0, w->n, name.p)) cut_words(w, at + 1, at + 1, fmt("public static %s %s(%s){var made_=new %s(%s);%sreturn made_;}", C, name.p, takes.p, C, hands.p, sets.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *map_copies(Words *w) { /* new P(new Dictionary<string,int>(H)), return new Dictionary<string,int>(H);: a function gives the copy */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "Dictionary") || !sign(w, i + 2, '<') || !(strchr("(,:?", w->w[i - 1].k) || same_word(w, i - 1, "return") || pair(w, i - 2, "=>"))) continue;
    int o = whole_type(w, i + 1, w->n), c = sign(w, o, '(') ? closing(w, o, w->n) : 0;
    if (c <= o + 1 || sign(w, c + 1, '{') || !plain_path(w, o + 1, c)) continue;
    char *T = close_up(part(w, i + 1, o)), *G = guess(w, o + 1, c);
    if (!G || !eq(no_ask(G), T)) continue;
    char *K = type_arg(T, 0), *V = type_arg(T, 1);
    if (!K || !V) continue;
    char *F = fmt("CopyOf%s%s", type_name_of(K), type_name_of(V));
    bool there = class_named(w, F) >= 0;
    if (!there && anywhere(w, 0, w->n, F)) continue;
    nhabits = 0;
    cut_words(w, i, o, fmt("%s.Made", F));
    char *now = with_habits(w->s);
    return there ? now : fmt("%s\nstatic class %s{public static %s Made(%s from){var made=new %s();foreach(var one in from)made[one.Key]=one.Value;return made;}}\n", now, F, T, T, T);
  }
  return 0;
}
static bool may_be_null(Words *w, int a, int b, bool nulls) { /* v?.Kind, k where int? k, name where the program says null somewhere */
  for (int k = a; k + 1 < b; k++) if (pair(w, k, "?.")) return true;
  char *T = guess(w, a, b);
  if (!T) return false;
  int k = class_named(w, no_ask(T));
  if (eq(no_ask(T), "string")) return (nulls || T[strlen(T) - 1] == '?') && plain_path(w, a, b);
  return T[strlen(T) - 1] == '?' && (number_rank(no_ask(T)) || eq(no_ask(T), "char") || eq(no_ask(T), "bool") || (k > 0 && same_word(w, k - 1, "enum")));
}
static char *null_in_switch(Words *w) { /* k switch{1=>"one",_=>"none"} where int? k: null=>"none" is said too. v?.Kind switch{..}: v==null?..:v.Kind switch{..} */
  bool nulls = anywhere(w, 0, w->n, "null");
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || of_it(w, i)) continue;
    if (sign(w, i + 1, '{')) {
      int s = chain_start(w, i), c = closing(w, i + 1, w->n), own = -1, at = -1, own_ = 0, at_ = 0;
      if (s < 1 || c >= w->n || !may_be_null(w, s, i, nulls)) continue;
      bool clear = true;
      for (int a = i + 2; a < c && clear;) {
        int e = next_comma(w, a, c), m = a;
        while (m < e && !pair(w, m, "=>")) m = strchr("([{", w->w[m].k) ? closing(w, m, e) + 1 : m + 1;
        if (m >= e) { if (a < e) clear = false; break; }
        if (same_word(w, a, "null") && m == a + 1) own = m + 2, own_ = e;
        else if (word_in(w, a, m, "null") || same_word(w, a, "var") || (same_word(w, a, "_") && m > a + 1) || sign(w, a, '{')) clear = false;
        else if (same_word(w, a, "_")) at = m + 2, at_ = e;
        a = e + 1;
      }
      if (!clear || (own < 0 && at < 0)) continue;
      int dot = s;
      while (dot < i && !pair(w, dot, "?.")) dot++;
      char *D = own < 0 ? part(w, at, at_) : part(w, own, own_);
      if (dot < i && plain_path(w, s, dot) && (same_word(w, s - 1, "return") || strchr("=(,:?>{+", w->w[s - 1].k))) {
        nhabits = 0;
        cut_words(w, s, dot + 1, fmt("(%s==null?%s:%s", part(w, s, dot), has_front(D, "throw ") ? D : fmt("(%s)", D), part(w, s, dot)));
        cut_words(w, c + 1, c + 1, ")");
        return with_habits(w->s);
      }
      if (own >= 0) continue;
      nhabits = 0;
      cut_words(w, i + 2, i + 2, fmt("null=>%s,", D));
      return with_habits(w->s);
    }
    if (!sign(w, i + 1, '(')) continue;
    int z = closing(w, i + 1, w->n), o = z + 1, c = sign(w, o, '{') ? closing(w, o, w->n) : w->n, from = -1, to = 0, null_ = -1;
    if (c >= w->n || !may_be_null(w, i + 2, z, nulls)) continue;
    bool clear = true;
    for (int k = o + 1; k < c && clear; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; }
      if (same_word(w, k, "default") && sign(w, k + 1, ':')) from = k + 2;
      else if (same_word(w, k, "case")) {
        if (from >= 0 && !to) to = k;
        if (same_word(w, k + 1, "null") && sign(w, k + 2, ':')) null_ = k;
        else if (same_word(w, k + 1, "var") || same_word(w, k + 1, "not") || same_word(w, k + 1, "_")) clear = false;
      } else if (same_word(w, k, "goto")) clear = false;
    }
    if (from >= 0 && !to) to = c;
    if (!clear || (null_ >= 0 && !same_word(w, null_ + 3, "default"))) continue; /* case null: ..., or case null: case 1: ... */
    if (from == to && from >= 0) continue; /* default: case 3: */
    nhabits = 0;
    if (null_ >= 0) cut_words(w, null_, null_ + 3, "");
    cut_words(w, o + 1, o + 1, fmt("case null:%s ", from < 0 ? "break;" : part(w, from, to)));
    if (from < 0) cut_words(w, c, c, " default:break;"); /* with a null in it nobody else says what the others do */
    return with_habits(w->s);
  }
  return 0;
}
static char *made_then_given(Words *w) { /* return new J{N=s[i++]-'0'};: var made_=new J{...};return made_; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !(same_word(w, i - 1, "return") || pair(w, i - 2, "=>"))) continue;
    int q = whole_type(w, i + 1, w->n), o = sign(w, q, '(') ? closing(w, q, w->n) + 1 : q, c = sign(w, o, '{') ? closing(w, o, w->n) : w->n;
    if (c >= w->n || !sign(w, c + 1, ';')) continue;
    bool step = false;
    for (int k = o; k < c; k++) { if (pair(w, k, "=>")) { step = false; break; } step |= pair(w, k, "++") || pair(w, k, "--"); }
    if (!step) continue;
    if (!same_word(w, i - 1, "return")) {
      int m = arrow_member(w, i);
      if (m != i - 2) continue;
      nhabits = 0;
      cut_words(w, m, c + 2, fmt("{return %s;}", part(w, i, c + 1)));
      return with_habits(w->s);
    }
    if (its_statement(w, i) != i - 1) continue;
    char *made = free_name(w, "made_");
    bool bare = bare_place(w, i - 1);
    nhabits = 0;
    cut_words(w, i - 1, c + 2, fmt("%svar %s=%s;return %s;%s", bare ? "{" : "", made, part(w, i, c + 1), made, bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *counted_do(Words *w) { /* do{...}while(s[i++]==',');: while(true){...var on_=s[i++]==',';if(!on_)break;} */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "do") || !sign(w, i + 1, '{')) continue;
    int e = closing(w, i + 1, w->n), c = same_word(w, e + 1, "while") && sign(w, e + 2, '(') ? closing(w, e + 2, w->n) : w->n;
    if (c >= w->n || !sign(w, c + 1, ';')) continue;
    bool step = false;
    for (int k = e + 3; k < c; k++) step |= pair(w, k, "++") || pair(w, k, "--") || (sign(w, k, '=') && !strchr("=!<>", w->w[k - 1].k) && !strchr("=>", w->w[k + 1].k));
    if (!step || word_in(w, i, e, "continue")) continue;
    int first = (pair(w, e + 3, "++") || pair(w, e + 3, "--")) ? path_end(w, e + 5) + 1 : sign(w, e + 3, 'a') ? path_end(w, e + 3) + 1 : 0, rest = first && (pair(w, first, "++") || pair(w, first, "--")) ? first + 2 : first; /* while(--k>0&&..): the loop itself knows it */
    if (first && strchr("<>=!", w->w[rest].k) && (rest > first || !sign(w, e + 3, 'a'))) continue;
    char *on = free_name(w, "on_");
    int v = sign(w, e + 3, '(') && sign(w, e + 4, 'a') && sign(w, e + 5, '=') && !pair(w, e + 5, "==") ? closing(w, e + 3, c) : 0; /* while((got=Next())>0) */
    nhabits = 0;
    cut_words(w, i, i + 1, "while(true)");
    if (v && v < c) cut_words(w, e, c + 2, fmt("%s;if(!(%s%s))break;}", part(w, e + 4, v), word_at(w, e + 4), part(w, v + 1, c)));
    else cut_words(w, e, c + 2, fmt("var %s=%s;if(!%s)break;}", on, part(w, e + 3, c), on));
    return with_habits(w->s);
  }
  return 0;
}
static char *given_in_loop(Words *w) { /* int got;while(true){got=Next();if(got<1)break;} and got after it: int got=0; */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"while", "for", "do", 0}) || of_it(w, i)) continue;
    int o = same_word(w, i, "do") ? i + 1 : sign(w, i + 1, '(') ? closing(w, i + 1, w->n) + 1 : w->n, c = sign(w, o, '{') ? closing(w, o, w->n) : w->n;
    if (c >= w->n) continue;
    for (int s = i; s > 2 && sign(w, s - 1, ';');) { /* the declarations in front of it */
      int a = s - 1;
      while (a > 0 && !strchr("{};", w->w[a - 1].k)) a--;
      int q = whole_type(w, a, s - 1);
      q += sign(w, q, '?');
      if (q > a && sign(w, q, 'a') && !in_words(w, a, (const char *const[]){"return", "goto", "var", "throw", "break", "using", "await", "const", 0}) && in_function(w, a) >= 0) {
        char *d = default_of(w, close_up(part(w, a, q)));
        int over = w->n;
        for (int k = c + 1, d_ = 0; k < w->n && over == w->n; k++) { d_ += sign(w, k, '{') - sign(w, k, '}'); if (d_ < 0) over = k; }
        nhabits = 0;
        for (int v = q; v < s - 1 && d; v++) { /* int a,b; */
          if (!sign(w, v, 'a') || !strchr(",;", w->w[v + 1].k) || (v > q && !sign(w, v - 1, ','))) continue;
          bool in = false;
          for (int k = o; k < c; k++) in |= same_word(w, k, word_at(w, v)) && !of_it(w, k) && sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>");
          if (in && anywhere(w, c + 1, over, word_at(w, v))) cut_words(w, v + 1, v + 1, fmt("=%s", d));
        }
        if (nhabits) return with_habits(w->s);
      }
      s = a;
    }
  }
  return 0;
}
static char *nothing_said(Words *w) { /* x=1;;  {;x=2;}: a ; that ends nothing. for(;;) is another thing */
  nhabits = 0;
  for (int i = 1, deep = 0; i < w->n; i++) {
    if (sign(w, i, '(')) deep++;
    if (sign(w, i, ')')) deep--;
    if (sign(w, i, '{') || sign(w, i, '}')) deep = 0;
    if (sign(w, i, ';') && !deep && (sign(w, i - 1, ';') || sign(w, i - 1, '{'))) cut_words(w, i, i + 1, "");
  }
  for (int i = 2; i < w->n && !nhabits; i++) { /* if(c);else F();  while(i-->1);  the one of do{...}while(c); is not one */
    if (!sign(w, i, ';')) continue;
    int o = sign(w, i - 1, ')') ? opens_at(w, i - 2) : 0, h = o - 1;
    if (same_word(w, i - 1, "else")) { cut_words(w, i, i + 1, "{}"); continue; }
    if (o < 1 || !in_words(w, h, (const char *const[]){"if", "while", "for", "foreach", 0})) continue;
    if (same_word(w, h, "while") && h > 0 && !strchr("{", w->w[h - 1].k)) {
      bool does = false;
      for (int k = 0; k < h; k++) if (same_word(w, k, "do")) does = true;
      if (does) continue;
    }
    cut_words(w, i, i + 1, "{}");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *tables_copied(Words *w) { /* Array.Copy(v,a,v.Length) of two double[,]: one cell after the other */
  for (int i = 0; i + 4 < w->n; i++) {
    if (!same_word(w, i, "Array") || !sign(w, i + 1, '.') || !same_word(w, i + 2, "Copy") || !sign(w, i + 3, '(') || its_statement(w, i) != i) continue;
    int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), n = m < c ? next_comma(w, m + 1, c) : c;
    if (n >= c || next_comma(w, n + 1, c) < c || !sign(w, c + 1, ';') || !plain_path(w, i + 4, m) || !plain_path(w, m + 1, n)) continue;
    char *A = guess(w, i + 4, m), *B = guess(w, m + 1, n), *k = free_name(w, "cell_"), *x = part(w, i + 4, m), *y = part(w, m + 1, n);
    if (!A || !B || !strstr(A, "[,]") || !strstr(B, "[,]")) continue;
    nhabits = 0;
    cut_words(w, i, c + 2, fmt("for(int %s=0;%s<%s;%s++){%s[%s/%s.GetLength(1),%s%%%s.GetLength(1)]=%s[%s/%s.GetLength(1),%s%%%s.GetLength(1)];}", k, k, part(w, n + 1, c), k, y, k, y, k, y, x, k, x, k, x));
    return with_habits(w->s);
  }
  return 0;
}
static char *throw_in_choice(Words *w) { /* Put(o,a?x:b?y:throw new E());: if(a){Put(o,x);}else{Put(o,b?y:throw new E());} */
  for (int i = 2; i + 3 < w->n; i++) {
    if (!sign(w, i, '?') || strchr("?.[", w->w[i + 1].k) || sign(w, i - 1, '?') || !strchr("a0)]\"'", w->w[i - 1].k)) continue;
    int a = i, m = -1, e = i + 1, deep = 0;
    bool more = false, throws = false;
    for (; a > 0; a--) {
      if (strchr(")]}", w->w[a - 1].k)) { a = opens_at(w, a - 2) + 1; if (a < 1) break; continue; }
      if (strchr("([{;,:?", w->w[a - 1].k) || same_word(w, a - 1, "return") || pair(w, a - 2, "=>") || (sign(w, a - 1, '=') && !strchr("=!<>", w->w[a - 2].k) && !sign(w, a, '='))) break;
    }
    if (a < 1) continue;
    for (; e < w->n && !strchr(")]},;", w->w[e].k); e++) {
      if (strchr("([{", w->w[e].k)) { e = closing(w, e, w->n); continue; }
      throws |= same_word(w, e, "throw");
      if (sign(w, e, '?')) { if (sign(w, e + 1, '?')) e++; else if (!strchr(".[", w->w[e + 1].k)) { deep++; more = true; } }
      if (sign(w, e, ':') && deep-- == 0 && m < 0) m = e;
    }
    more |= sign(w, a - 1, '=') && strchr("+-*/", w->w[a - 2].k); /* r+=a?x:throw new E(); */
    for (int k = a; k < i; k++) more |= pair(w, k, "++") || pair(w, k, "--");
    if (m < 0 || !throws || !more || !strchr(";),", w->w[e].k)) continue;
    int s = its_statement(w, a);
    if (s < 0) {
      int v = arrow_member(w, a), z = v < 0 ? w->n : find_sign(w, v, w->n, ';');
      if (z >= w->n || word_in(w, v, z, "switch")) continue;
      nhabits = 0;
      cut_words(w, v, v + 2, arrow_opens(w, v));
      cut_words(w, z, z + 1, ";}");
      return with_habits(w->s);
    }
    int z = statement_end(w, s, w->n);
    if (in_function(w, s) < 0 || z <= e || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", "if", 0}) || !before_plain(w, s, a)) continue;
    bool bare = bare_place(w, s);
    char *c = part(w, a, i), *front = part(w, s, a), *back = part(w, e, z), *said = "";
    int t = whole_type(w, s, a);
    t += sign(w, t, '?');
    if (t > s && t == a - 2 && sign(w, t, 'a') && sign(w, a - 1, '=') && !same_word(w, s, "return")) { /* var v=a?x:b?y:throw ..; */
      char *T = close_up(part(w, s, t));
      if (bare) continue;
      if (eq(T, "var")) T = guess(w, i + 1, m);
      char *d = T && !eq(T, "null") ? default_of(w, T) : 0;
      if (!d) continue;
      said = fmt("%s %s=%s;", T, word_at(w, t), d);
      front = fmt("%s=", word_at(w, t));
    }
    nhabits = 0;
    char *arm[2] = {part(w, i + 1, m), part(w, m + 1, e)};
    for (int k = 0; k < 2; k++) arm[k] = has_front(arm[k], "throw ") || (*arm[k] == ' ' && has_front(arm[k] + 1, "throw ")) ? fmt("{%s;}", arm[k]) : fmt("{%s%s%s%s}", front, same_word(w, a - 1, "return") ? " " : "", arm[k], back);
    cut_words(w, s, z, fmt("%s%sif(%s)%selse%s%s", bare ? "{" : "", said, c, arm[0], arm[1], bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *tuple_default(Words *w, const char *T) { /* (int Quantity,decimal Cost): (0,0m) */
  Words t = words_of(fmt("%s", T));
  if (t.n < 3 || !sign(&t, 0, '(') || closing(&t, 0, t.n) != t.n - 1) return default_of(w, fmt("%s", T));
  Buf b = {0};
  for (int k = 1; k < t.n - 1;) {
    int e = comma_between(&t, k, t.n - 1), z = whole_type(&t, k, e);
    if (sign(&t, z, '?')) z++;
    if (z <= k) return 0;
    char *E = close_up(part(&t, k, z)), *d = strchr(E, '?') || eq(E, "string") ? "null" : *E == '(' ? tuple_default(w, E) : default_of(w, E);
    if (!d) return 0;
    put(&b, fmt("%s%s", k > 1 ? "," : "(", d));
    k = e + 1;
  }
  put(&b, ")");
  return b.p;
}
static bool shown_hole(const char *text, const char *x) { /* $"{x}", {x,8}, {x?.ToString()??""}: all it does with x is to show it */
  char *t = named_anew(text, x, "\1");
  for (char *p = t; (p = strchr(p, '\1')); p++) if (p[-1] != '{' || !(p[1] == '}' || p[1] == ',' || has_front(p + 1, "?.ToString()") || has_front(p + 1, ".ToString()") || has_front(p + 1, "??") || has_front(p + 1, " ??"))) return false;
  return true;
}
static bool shown_at(Words *w, int k) { /* value.ToString()  value??"-"  value==null  "a"+value  sb.Append(value) */
  int j = opens_at(w, k - 1);
  if (sign(w, k + 1, '.') && same_word(w, k + 2, "ToString") && sign(w, k + 4, ')')) return true;
  if (pair(w, k + 1, "?.") && same_word(w, k + 3, "ToString") && sign(w, k + 5, ')')) return true;
  if (pair(w, k + 1, "??") && sign(w, k + 3, '"')) return true;
  if ((pair(w, k + 1, "==") || pair(w, k + 1, "!=")) && same_word(w, k + 3, "null")) return true;
  if (same_word(w, k + 1, "is") && (same_word(w, k + 2, "null") || (same_word(w, k + 2, "not") && same_word(w, k + 3, "null")))) return true;
  if ((sign(w, k - 1, '+') && !sign(w, k - 2, '+') && !pair(w, k + 1, "++")) || (sign(w, k + 1, '+') && !pair(w, k + 1, "++") && !pair(w, k + 1, "+="))) return true;
  if (sign(w, k + 1, ')') && sign(w, k - 1, '(') && j > 1 && in_words(w, j - 1, (const char *const[]){"Append", "AppendLine", "Write", "WriteLine", 0})) return true;
  return false;
}
static char *object_shown(Words *w) { /* Attr(string name,object value), which only shows it: string value, and what is given is shown where it is given */
  for (int i = 3; i + 3 < w->n; i++) {
    if (!same_word(w, i, "object") || !strchr("(,", w->w[i - 1].k)) continue;
    int t = i + 1 + sign(w, i + 1, '?'), o = opens_at(w, i - 1), c;
    if (!sign(w, t, 'a') || !strchr("),=", w->w[t + 1].k) || o < 2 || !sign(w, o, '(') || !sign(w, o - 1, 'a') || same_word(w, o - 1, "Equals")) continue;
    c = closing(w, o, w->n);
    char *A = word_at(w, t), *F = word_at(w, o - 1), *C = class_around(w, o - 1);
    int from = c + 1, to = sign(w, from, '{') ? closing(w, from, w->n) : pair(w, from, "=>") ? find_sign(w, from, w->n, ';') : 0, nth = 0;
    bool well = to > from && C && !(sign(w, t + 1, '=') && !same_word(w, t + 2, "null"));
    for (int k = o + 1; k < i;) { int e = comma_between(w, k, c); if (e >= i) break; nth++; k = e + 1; }
    for (int k = from; k < to && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && !shown_hole(word_at(w, k), A)) well = false;
      if (!same_word(w, k, A) || of_it(w, k)) continue;
      if (shown_at(w, k)) continue;
      well = false;
    }
    for (int k = 1; k + 1 < w->n && well; k++) { /* another one of this name, that of a parent, or that of an interface */
      if (k == o - 1 || !same_word(w, k, F) || !sign(w, k + 1, '(') || of_it(w, k) || !(sign(w, k - 1, 'a') || shuts_type(w, k - 1)) || in_words(w, k - 1, (const char *const[]){"return", "in", "else", "await", "new", "throw", 0})) continue;
      if (eq(class_around(w, k), C) || word_in(w, k + 1, closing(w, k + 1, w->n), "object")) well = false;
    }
    if (!well) continue;
    nhabits = 0;
    cut_words(w, i, t, "string");
    bool maker = eq(F, C);
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) well = false;
      if (k == o - 1 || !same_word(w, k, F)) continue;
      if (!sign(w, k + 1, '(')) { if (!maker && !sign(w, k + 1, '=') && !of_it(w, k)) well = false; continue; }
      if (maker) { if (!same_word(w, k - 1, "new")) { well = false; break; } }
      else if (of_it(w, k)) {
        int v = value_start(w, k - 1);
        if (v > 0 && same_word(w, v - 1, "new")) v--;
        char *T = v < 0 ? 0 : same_word(w, k - 2, C) || (same_word(w, k - 2, "this") && !of_it(w, k - 2)) ? C : guess(w, v, k - 1);
        if (!T) { well = false; break; }
        if (!eq(no_ask(T), C)) continue;
      } else { char *I = class_around(w, k); if (!I || !eq(I, C)) continue; }
      int z = closing(w, k + 1, w->n), at = 0;
      for (int x = k + 2; x < z && well; at++) {
        int e = next_comma(w, x, z);
        if (sign(w, x, 'a') && sign(w, x + 1, ':')) well = false; /* value:5 */
        if (at == nth && !(e == x + 1 && same_word(w, x, "null"))) {
          char *T = guess(w, x, e);
          if (!T || strchr(T, '[') || strchr(T, '<') || *T == '(' || eq(no_ask(T), "object") || eq(T, "null")) { well = false; break; }
          int g = class_named(w, no_ask(T));
          if (has_front(T, "string")) ;
          else if (strchr(T, '?') || (g >= 0 && in_words(w, g - 1, (const char *const[]){"class", "interface", "record", 0}))) cut_words(w, x, e, same_word(w, x, "new") ? fmt("(%s).ToString()", part(w, x, e)) : plain_path(w, x, e) ? fmt("(%s==null?null:%s.ToString())", part(w, x, e), part(w, x, e)) : fmt("(%s)?.ToString()", part(w, x, e)));
          else cut_words(w, x, e, fmt("(%s).ToString()", part(w, x, e)));
        }
        x = e + 1;
      }
    }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static char *pairs_given(Words *w) { /* Each(IEnumerable<KeyValuePair<string,int>> items) and Each(stock): Each(stock.Select(p_=>new KeyValuePair<string,int>(p_.Key,p_.Value)).ToList()) */
  for (int i = 2; i + 6 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"IEnumerable", "ICollection", "IReadOnlyCollection", 0}) || !sign(w, i + 1, '<') || !same_word(w, i + 2, "KeyValuePair") || !strchr("(,", w->w[i - 1].k)) continue;
    int o = opens_at(w, i - 1), nth = 0, z = whole_type(w, i, w->n), y = whole_type(w, i + 2, z);
    if (o < 2 || !sign(w, o, '(') || !sign(w, o - 1, 'a') || !sign(w, z, 'a') || same_word(w, o - 2, "new") || of_it(w, o - 1)) continue;
    char *F = word_at(w, o - 1), *P = close_up(part(w, i + 2, y));
    for (int k = o + 1; k < i;) { int e = comma_between(w, k, i); nth++; k = e + 1; }
    nhabits = 0;
    for (int k = 1; k + 1 < w->n; k++) {
      if (k == o - 1 || !same_word(w, k, F) || !sign(w, k + 1, '(') || !own_way(w, F) || (of_it(w, k) && !of_the_program(w, k))) continue;
      int c = closing(w, k + 1, w->n), x = k + 2;
      for (int q = 0; q < nth && x < c; q++) x = next_comma(w, x, c) + 1;
      int e = x < c ? next_comma(w, x, c) : c;
      if (e <= x || !plain_path(w, x, e)) continue;
      char *T = guess(w, x, e);
      if (!T || !a_map(no_ask(T))) continue;
      cut_words(w, x, e, fmt("%s.Select(p_=>new %s(p_.Key,p_.Value)).ToList()", part(w, x, e), P));
      break;
    }
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *asked_or_none(Words *w) { /* if(!m.TryGetValue(k,out var it)||it.Q<q)throw new E($"{it.Q}");, a struct: P it=new P();if(m.ContainsKey(k)){it=m[k];}if(!m.ContainsKey(k)||it.Q<q).. */
  for (int i = 4; i + 6 < w->n; i++) {
    if (!same_word(w, i, "TryGetValue") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int s = its_statement(w, i), c = closing(w, i + 1, w->n), m = next_comma(w, i + 2, c), a = s + 2;
    if (s < 0 || !same_word(w, s, "if") || bare_place(w, s) || m >= c || !same_word(w, m + 1, "out") || c != m + 4 || !sign(w, m + 3, 'a')) continue;
    bool no = sign(w, a, '!');
    if (path_start(w, i - 1) != a + no || !calls_nothing(w, i + 2, m)) continue;
    char *M = guess(w, a + no, i - 1), *V = M && a_map(no_ask(M)) ? type_arg(no_ask(M), 1) : 0, *x = word_at(w, m + 3);
    int g = V ? class_named(w, V) : -1, shut = closing(w, s + 1, w->n);
    if (!V || !(*V == '(' || (g >= 0 && in_words(w, g - 1, (const char *const[]){"struct", 0})))) continue;
    int then = statement_end(w, shut + 1, w->n), from = no ? shut + 1 : then, to = then;
    if (!no) for (int d = 0; to < w->n; to++) { if (sign(w, to, '{')) d++; if (sign(w, to, '}') && d-- == 0) break; }
    if (same_word(w, shut + 1, "{") || from >= to || !anywhere(w, from, to, x)) continue;
    char *none = *V == '(' ? tuple_default(w, V) : fmt("new %s()", V), *of = part(w, a + no, i - 1), *key = part(w, i + 2, m);
    if (!none) continue;
    nhabits = 0;
    cut_words(w, s, s, fmt("%s %s=%s;if(%s.ContainsKey(%s)){%s=%s[%s];}", V, x, none, of, key, x, of, key));
    cut_words(w, a + no, c + 1, fmt("%s.ContainsKey(%s)", of, key));
    return with_habits(w->s);
  }
  return 0;
}
static char *ordinal_at(Words *w) { /* string.CompareOrdinal(s,i,w,0,w.Length)!=0: string.CompareOrdinal(s,i,..) of a piece is !(i+n<=s.Length&&s.Substring(i,n)==w) */
  for (int i = 3; i + 8 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"CompareOrdinal", "Compare", 0}) || !of_it(w, i) || !in_words(w, i - 2, (const char *const[]){"string", "String", 0}) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), at[5], n = 0, x = i + 2;
    while (x < c && n < 5) { at[n++] = x; x = next_comma(w, x, c) + 1; }
    if (n != 5 || x < c || !(pair(w, c + 1, "==") || pair(w, c + 1, "!=")) || !sign(w, c + 3, '0') || (c + 4 < w->n && !strchr(");&|?,", w->w[c + 4].k))) continue;
    char *A = part(w, at[0], at[1] - 1), *p = part(w, at[1], at[2] - 1), *B = part(w, at[2], at[3] - 1), *N = part(w, at[4], c);
    if (!plain_path(w, at[0], at[1] - 1) || !plain_path(w, at[2], at[3] - 1) || !calls_nothing(w, at[1], c) || !eq(close_up(part(w, at[3], at[4] - 1)), "0") || !eq(close_up(fmt("%s", N)), close_up(fmt("%s.Length", B)))) continue;
    nhabits = 0;
    cut_words(w, i - 2, c + 4, fmt("%s(%s+%s<=%s.Length&&%s.Substring(%s,%s)==%s)", pair(w, c + 1, "!=") ? "!" : "", p, N, A, A, p, N, B));
    return with_habits(w->s);
  }
  return 0;
}
static char *flags_and_field(Words *w) { /* [Flags]enum Exits{..} and public Exits Exits;: the field is ExitsNow, and only the type is Exits */
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Flags") || !sign(w, i - 1, '[') || !sign(w, i + 1, ']')) continue;
    int k = i + 2;
    while (in_words(w, k, (const char *const[]){"public", "internal", "private", "protected", 0})) k++;
    if (!same_word(w, k, "enum")) continue;
    char *E = word_at(w, k + 1), *N = free_name(w, fmt("%sNow", E));
    int o = find_sign(w, k, w->n, '{'), c = closing(w, o, w->n);
    bool both = false;
    for (int q = 0; q + 1 < w->n; q++) both |= same_word(w, q, E) && same_word(w, q + 1, E);
    if (c >= w->n || !both) continue;
    nhabits = 0;
    for (int q = 1; q + 1 < w->n; q++) {
      if (sign(w, q, '"') && w->s[w->w[q].from] == '$') {
        char *t = word_at(w, q);
        size_t len = strlen(E);
        Buf b = {0};
        int in = 0;
        bool any = false;
        put(&b, "");
        for (int p = 0; t[p]; p++) {
          if (!in && (t[p] == '{' || t[p] == '}') && t[p + 1] == t[p]) { put_n(&b, t + p++, 2); continue; }
          in += t[p] == '{' ? 1 : t[p] == '}' ? -1 : 0;
          if (in > 0 && p && !strncmp(t + p, E, len) && !name_sign(t[p + len]) && (t[p - 1] == '.' || (t[p - 1] == '{' && strchr("}:,", t[p + len])))) { put(&b, N); p += (int)len - 1; any = true; continue; }
          put_n(&b, t + p, 1);
        }
        if (any) cut_words(w, q, q + 1, b.p);
        continue;
      }
      if (!same_word(w, q, E) || (q >= k && q < c)) continue;
      if (!of_it(w, q)) {
        bool type = sign(w, q - 1, '<') || (sign(w, q - 1, ',') && sign(w, q + 1, '>')) || in_words(w, q - 1, (const char *const[]){"is", "as", "new", "enum", 0}) || (sign(w, q - 1, '(') && sign(w, q + 1, ')') && (same_word(w, q - 2, "typeof") || strchr("a(0", w->w[q + 2].k)));
        if (sign(w, q + 1, 'a') && !in_words(w, q + 1, (const char *const[]){"is", "as", "switch", "and", "or", 0})) type = true;
        for (int m = o + 1; m < c && !type; m++) type = sign(w, q + 1, '.') && sign(w, m, 'a') && same_word(w, q + 2, word_at(w, m)) && strchr("{,", w->w[m - 1].k);
        if (type) continue;
      }
      cut_words(w, q, q + 1, N);
    }
    if (nhabits) return with_habits(w->s);
  }
  return 0;
}
static char *asked_cell(Words *w) { /* switch(s[i]){case >='0' and <='9':..}: char cell_=s[i];switch(cell_){..} */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '(') || its_statement(w, i) != i || bare_place(w, i)) continue;
    int c = closing(w, i + 1, w->n), z = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : w->n, d = 0;
    if (z >= w->n || c == i + 3) continue;
    bool ranged = false;
    for (int k = c + 2; k < z; k++) {
      d += strchr("({[", w->w[k].k) ? 1 : strchr(")}]", w->w[k].k) ? -1 : 0;
      if (d || !same_word(w, k, "case")) continue;
      int e = find_sign(w, k, z, ':');
      for (int m = k + 1; m < e; m++) ranged |= strchr("<>", w->w[m].k) && (m == k + 1 || sign(w, m - 1, '(') || in_words(w, m - 1, (const char *const[]){"or", "and", 0}));
    }
    char *T = ranged ? guess(w, i + 2, c) : 0;
    if (!T || !(number_rank(T) || eq(T, "char"))) continue;
    char *x = free_name(w, "cell_");
    nhabits = 0;
    cut_words(w, i, c, fmt("%s %s=%s;switch(%s", T, x, part(w, i + 2, c), x));
    return with_habits(w->s);
  }
  return 0;
}
static char *plain_struct(Words *w) { /* public ref struct Reader: a struct */
  nhabits = 0;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "ref") && same_word(w, i + 1, "struct")) cut_words(w, i, i + 1, "");
  return nhabits ? with_habits(w->s) : 0;
}
static char *arrow_throws(Words *w) { /* public virtual int At(int k)=>throw new E();: {throw new E();} */
  nhabits = 0;
  for (int i = 4; i + 4 < w->n; i++) {
    if (!pair(w, i, "=>") || !same_word(w, i + 2, "throw") || !strchr(")]", w->w[i - 1].k)) continue;
    int o = opens_at(w, i - 2), n = o - 1, z = find_sign(w, i, w->n, ';');
    bool cell = sign(w, i - 1, ']');
    if (o < 2 || z >= w->n || !sign(w, n, 'a') || in_function(w, n) >= 0) continue;
    if (cell ? !same_word(w, n, "this") : (!in_words(w, header_start(w, n), (const char *const[]){"public", "protected", "internal", "private", 0}) || !(sign(w, n - 1, 'a') || shuts_type(w, n - 1)))) continue;
    cut_words(w, i, i + 2, cell ? "{get{" : "{");
    cut_words(w, z, z + 1, cell ? ";}}" : ";}");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *general_in_text(Words *w) { /* $"{s.Say()}: {xs.Matching(s).Count()}", where Matching<T> is one of the program: var said_1=s.Say();var said_2=xs.Matching(s).Count(); in front of it */
  General all[40];
  int n = 0;
  for (int i = 1; i + 3 < w->n && n < 40; i++) if (general_at(w, i, &all[n])) n++;
  for (int i = 1; i < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$') continue;
    char *t = word_at(w, i);
    int s = its_statement(w, i), last = -1;
    for (int q = 0; q < n; q++) if (!all[q].type) for (char *at = t, *N = fmt("%s(", word_at(w, all[q].name)); (at = strstr(at, N)); at++) if (at > t && !name_sign(at[-1]) && (int)(at - t) > last) last = (int)(at - t);
    if (last < 0 || s < 0 || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", 0}) || !before_plain(w, s, i)) continue;
    bool first = true;
    for (int k = s; k < i; k++) first &= !sign(w, k, ')');
    if (!first) continue;
    Buf front = {0}, b = {0};
    put(&front, ""); put(&b, "");
    bool well = true;
    int nth = 0;
    char *N = free_name(w, "said_");
    for (int p = 0; t[p] && well;) {
      if (t[p] != '{' || t[p + 1] == '{' || p > last) { int two = (t[p] == '{' || t[p] == '}') && t[p + 1] == t[p] && p <= last; put_n(&b, t + p, 1 + (size_t)two); p += 1 + two; continue; }
      int z = p + 1, d = 0, cut = -1;
      for (; t[z] && !(d == 0 && t[z] == '}'); z++) {
        if (t[z] == '"' || (t[z] == '$' && t[z + 1] == '"')) { z = text_end(t, z) - 1; continue; }
        if (t[z] == '\'') { z++; while (t[z] && t[z] != '\'') z += t[z] == '\\' ? 2 : 1; continue; }
        if (d == 0 && cut < 0 && (t[z] == ',' || t[z] == ':')) cut = z;
        d += strchr("([{", t[z]) ? 1 : strchr(")]}", t[z]) ? -1 : 0;
      }
      if (!t[z]) { well = false; break; }
      if (cut < 0) cut = z;
      char *in = slice(t, p + 1, cut);
      if (!strchr(in, '(')) { put(&b, slice(t, p, z + 1)); p = z + 1; continue; }
      put(&front, fmt("var %s%d=%s;", N, ++nth, in));
      put(&b, fmt("{%s%d%s", N, nth, slice(t, cut, z + 1)));
      p = z + 1;
    }
    if (!well || !nth) continue;
    nhabits = 0;
    bool bare = bare_place(w, s); /* foreach(..)Print($"..");: { } around it */
    int z_ = statement_end(w, s, w->n);
    cut_words(w, s, s, fmt("%s%s", bare ? "{" : "", front.p));
    cut_words(w, i, i + 1, b.p);
    if (bare) cut_words(w, z_ - 1, z_, fmt("%s}", part(w, z_ - 1, z_)));
    return with_habits(w->s);
  }
  return 0;
}
static char *tried_argument(Words *w) { /* l.Add(new Ins(Read(p[0]),p.Length<2?0:labels.TryGetValue(p[1],out var at)?at:-1)): var arg_1=Read(p[0]);var arg_2=p.Length<2?0:..; in front of it */
  for (int i = 4; i + 4 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"TryGetValue", "TryParse", 0}) || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), s = its_statement(w, i), o = opens_at(w, i - 1);
    if (!word_in(w, i + 1, c, "out") || !sign(w, c + 1, '?') || s < 0 || o < s || !sign(w, o, '(') || !sign(w, o - 1, 'a') || in_words(w, o - 1, (const char *const[]){"if", "while", "for", "foreach", "switch", "return", "using", "lock", "in", 0})) continue;
    if (bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", "if", 0}) || !before_plain(w, s, o)) continue;
    bool first = true, asked = false;
    for (int k = s; k < o; k++) first &= !sign(w, k, ')');
    int z = closing(w, o, w->n), a = o + 1, nth = 0;
    if (!first) continue;
    while (a < z && next_comma(w, a, z) < i) a = next_comma(w, a, z) + 1;
    for (int k = a; k < i; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, i); continue; } asked |= sign(w, k, '?') && !strchr(".[?", w->w[k + 1].k) && !sign(w, k - 1, '?'); }
    if (!asked) continue;
    int e = next_comma(w, a, z);
    char *N = free_name(w, "arg_"), *T = guess(w, a, e);
    Buf b = {0};
    put(&b, "");
    nhabits = 0;
    for (int p = o + 1; p <= a; p = next_comma(w, p, z) + 1) {
      int q = next_comma(w, p, z), v = p;
      if (sign(w, p, 'a') && sign(w, p + 1, ':')) v = p + 2;
      if (p < a && calls_nothing(w, v, q)) continue;
      put(&b, fmt("%s %s%d=%s;", p == a && T && !eq(T, "null") && *T != '(' ? T : "var", N, ++nth, part(w, v, q)));
      cut_words(w, v, q, fmt("%s%d", N, nth));
    }
    cut_words(w, s, s, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *plain_enum(Words *w) { /* enum Op:byte{..}: how wide it is changes nothing */
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) if (same_word(w, i, "enum") && sign(w, i + 2, ':') && in_words(w, i + 3, (const char *const[]){"byte", "sbyte", "short", "ushort", "int", "uint", "long", 0}) && sign(w, i + 4, '{')) cut_words(w, i + 2, i + 4, "");
  return nhabits ? with_habits(w->s) : 0;
}
static char *general_like_class(Words *w) { /* static I<T> Not<T>(this I<T> a)=>new Not<T>(a);: the function is NotWay */
  General all[40];
  int n = 0;
  for (int i = 1; i + 3 < w->n && n < 40; i++) if (general_at(w, i, &all[n])) n++;
  for (int q = 0; q < n; q++) {
    char *N = word_at(w, all[q].name);
    if (all[q].type || class_named(w, N) < 0) continue;
    bool other = false;
    for (int k = 1; k + 1 < w->n && !other; k++) other = same_word(w, k, N) && k != all[q].name && sign(w, k + 1, '(') && !of_it(w, k) && !same_word(w, k - 1, "new") && !eq(class_around(w, k), N);
    if (other) continue;
    char *new_ = free_name(w, fmt("%sWay", N)), *was = fmt(".%s", N);
    nhabits = 0;
    cut_words(w, all[q].name, all[q].name + 1, new_);
    for (int k = 1; k + 1 < w->n; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), was)) {
        char *t = word_at(w, k);
        for (char *at = t; (at = strstr(at, was)); at++) if (strchr("(<", at[strlen(was)])) { int o = (int)(at - t); t = fmt("%s.%s%s", slice(t, 0, o), new_, at + strlen(was)); at = t + o; }
        if (t != word_at(w, k)) cut_words(w, k, k + 1, t);
      }
      if (same_word(w, k, N) && of_it(w, k) && (sign(w, k + 1, '(') || sign(w, whole_type(w, k, w->n), '('))) cut_words(w, k, k + 1, new_);
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *line_first(Words *w) { /* for(string line;(line=r.ReadLine())!=null;){..}: {string line=null;while((line=r.ReadLine())!=null){..}} */
  for (int i = 1; i + 8 < w->n; i++) {
    if (!same_word(w, i, "for") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), t = whole_type(w, i + 2, c);
    t += sign(w, t, '?');
    if (t <= i + 2 || !sign(w, t, 'a') || !sign(w, t + 1, ';') || same_word(w, i + 2, "var")) continue;
    int m = find_sign(w, t + 2, c, ';'), z = statement_end(w, i, w->n);
    char *T = close_up(part(w, i + 2, t)), *d = strchr(T, '?') || eq(T, "string") ? "null" : default_of(w, T);
    if (m >= c || m == t + 2 || !d || z <= c) continue;
    bool leap = false; /* continue; would leave out the step */
    for (int k = c; k < z; k++) leap |= same_word(w, k, "continue");
    if (m + 1 < c && leap) continue;
    nhabits = 0;
    char *step = m + 1 < c ? part(w, m + 1, c) : 0, *ask = part(w, t + 2, m), *body = part(w, c + 1, z);
    cut_words(w, i, z, step ? fmt("{%s %s=%s;while(%s){%s%s;}}", T, word_at(w, t), d, ask, body, step) : fmt("{%s %s=%s;while(%s)%s}", T, word_at(w, t), d, ask, body));
    return with_habits(w->s);
  }
  return 0;
}
static char *inner_given(Words *w) { /* int Make(string k){made++;return k.Length;} in a function, and c.Get("one",Make): Func<string,int> Make=(k)=>{made++;return k.Length;}; */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int q = 0; q < n; q++) {
    int g = -1, h = f[q].name;
    if (f[q].maker) continue;
    for (int k = 0; k < n; k++) if (k != q && f[k].open < f[q].type && f[q].end <= f[k].end && !f[k].maker) g = k;
    if (g < 0 || header_start(w, h) != f[q].type || !strchr("{};", w->w[f[q].type - 1].k)) continue;
    char *N = word_at(w, h);
    int first = -1;
    bool value = false, again = false, takes = false;
    for (int k = f[g].open; k < f[g].end; k++) {
      if (k == h || !same_word(w, k, N) || of_it(w, k)) continue;
      if (first < 0) first = k;
      if (k > f[q].open && k < f[q].end) again = true;
      else if (sign(w, k + 1, ')') || sign(w, k + 1, ',')) value = true;
    }
    if (!value || again || first < f[q].end) continue;
    for (int k = f[q].open; k < f[q].end && !takes; k++) if (sign(w, k, 'a') && !of_it(w, k)) { int d = declared_near(w, &f[g], f[q].type, word_at(w, k)); takes = d >= 0 && (d < f[q].type || d >= f[q].end); }
    if (!takes) continue;
    Buf types = {0}, names = {0};
    put(&types, ""); put(&names, "");
    bool well = true;
    for (int p = f[q].o + 1; p < f[q].c && well;) {
      int e = comma_between(w, p, f[q].c), t = whole_type(w, p, e);
      t += sign(w, t, '?');
      well = t > p && t + 1 == e && sign(w, t, 'a');
      if (well) { put(&types, fmt("%s,", close_up(part(w, p, t)))); put(&names, fmt("%s%s", names.n ? "," : "", word_at(w, t))); }
      p = e + 1;
    }
    if (!well) continue;
    char *R = close_up(part(w, f[q].type, h)), *T = eq(R, "void") ? types.n ? fmt("Action<%s>", slice(types.p, 0, (int)strlen(types.p) - 1)) : "Action" : fmt("Func<%s%s>", types.p, R);
    bool arrow = pair(w, f[q].open, "=>");
    nhabits = 0;
    cut_words(w, f[q].type, f[q].open + 2 * arrow, fmt("%s %s=(%s)=>", T, N, names.p));
    if (!arrow) cut_words(w, f[q].end - 1, f[q].end, "};");
    return with_habits(w->s);
  }
  return 0;
}
static char *tables_in_list(Words *w) { /* new List<Dictionary<string,int>>{new Dictionary<string,int>{["a"]=1},..}: var row_1=new Dictionary<string,int>{["a"]=1}; in front of it */
  for (int i = 3; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !in_words(w, i + 1, (const char *const[]){"Dictionary", "HashSet", "SortedDictionary", 0}) || !sign(w, i + 2, '<') || !strchr("{,[", w->w[i - 1].k)) continue;
    int o = strchr("{[", w->w[i - 1].k) ? i - 1 : opens_at(w, i - 1), s, h = o - 1;
    if (o < 3 || !strchr("{[", w->w[o].k) || (s = its_statement(w, o - 1)) < 0) continue;
    if (sign(w, o, '{') && sign(w, h, '=') && sign(w, h - 1, 'a') && sign(w, h - 2, ']') && !of_it(w, h - 1)) ; /* HashSet<int>[] sets={new HashSet<int>{1},..}; */
    else if (sign(w, o, '{')) {
      if (sign(w, h, ')')) h = opens_at(w, h - 1) - 1;
      while (h > s && !same_word(w, h, "new") && (sign(w, h, 'a') || strchr("<>,[]?", w->w[h].k))) h--;
      if (!same_word(w, h, "new") || !(same_word(w, h + 1, "List") || sign(w, h + 1, '[') || sign(w, whole_type(w, h + 1, o) - 1, ']'))) continue;
    } else if (!(strchr("=(,", w->w[o - 1].k) || same_word(w, o - 1, "return"))) continue;
    if (bare_place(w, s) || in_words(w, s, (const char *const[]){"while", "for", "foreach", "do", "using", "case", "else", "lock", "switch", "if", 0}) || !before_plain(w, s, o)) continue;
    int c = closing(w, o, w->n), nth = 0;
    char *N = free_name(w, "row_");
    bool plain = true;
    Buf b = {0};
    put(&b, "");
    nhabits = 0;
    for (int a = o + 1; a < c && plain;) {
      int e = next_comma(w, a, c), z = same_word(w, a, "new") ? whole_type(w, a + 1, e) : e;
      if (z < e && sign(w, z, '(')) z = closing(w, z, e) + 1;
      if (z < e && sign(w, z, '{') && !sign(w, z + 1, '}') && in_words(w, a + 1, (const char *const[]){"Dictionary", "HashSet", "SortedDictionary", 0})) { put(&b, fmt("var %s%d=%s;", N, ++nth, part(w, a, e))); cut_words(w, a, e, fmt("%s%d", N, nth)); }
      else if (e > a) plain = calls_nothing(w, a, e) || (same_word(w, a, "new") && in_words(w, a + 1, (const char *const[]){"Dictionary", "HashSet", "SortedDictionary", 0}));
      a = e + 1;
    }
    if (!plain || !nth) continue;
    cut_words(w, s, s, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *field_as_lambda(Words *w) { /* rows.Where(q.Where), a Func<Row,bool> that can throw: rows.Where(x_=>q.Where(x_)) */
  nhabits = 0;
  for (int i = 2; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Where", "Any", "All", "Count", "Select", "First", "FirstOrDefault", "Sum", "Max", "Min", 0}) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a')) continue;
    int c = closing(w, i + 1, w->n);
    if (c < i + 5 || !plain_path(w, i + 2, c) || !sign(w, c - 2, '.')) continue;
    char *T = guess(w, i + 2, c);
    if (!T || !has_front(T, "Func<") || !type_arg(T, 1) || type_arg(T, 2)) continue;
    cut_words(w, i + 2, c, fmt("x_=>%s(x_)", part(w, i + 2, c)));
    i = c;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *mean_as_key(Words *w) { /* OrderBy(m=>m.Value.Average()): m=>1.0*m.Value.Sum()/m.Value.Length */
  nhabits = 0;
  for (int i = 4; i + 3 < w->n; i++) {
    if (!same_word(w, i, "Average") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, ')')) continue;
    int a = path_start(w, i - 1), o = a < 5 ? 0 : a - 4;
    if (o < 1 || !pair(w, a - 2, "=>") || !sign(w, a - 3, 'a') || !sign(w, o, '(') || !in_words(w, o - 1, (const char *const[]){"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "MaxBy", "MinBy", 0}) || !sign(w, i + 3, ')')) continue;
    char *T = guess(w, a, i - 1), *E = T ? each_of(no_ask(T)) : 0, *x = part(w, a, i - 1);
    if (!E || !in_words(w, a, (const char *const[]){word_at(w, a - 3), 0}) || !(eq(E, "int") || eq(E, "long") || eq(E, "double"))) continue;
    bool row = strchr(T, '[') != 0;
    if (!row && !has_front(no_ask(T), "List<")) continue;
    cut_words(w, a, i + 3, fmt("1.0*%s.Sum()/%s.%s", x, x, row ? "Length" : "Count"));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *null_arm_first(Words *w) { /* v switch{null=>'.',Car=>'C',_=>'?'}: (v==null?'.':v switch{Car=>'C',_=>'?'}) */
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{') || !strchr("a])", w->w[i - 1].k)) continue;
    int c = closing(w, i + 1, w->n), v = value_start(w, i), na = -1, nz = 0, arms = 0;
    bool types = false;
    if (c >= w->n || v < 1 || !plain_path(w, v, i)) continue;
    for (int a = i + 2; a < c;) {
      int e = next_comma(w, a, c);
      if (e > a) arms++;
      if (same_word(w, a, "null") && pair(w, a + 1, "=>")) { na = a; nz = e; }
      else if (sign(w, a, 'a') && class_named(w, word_at(w, a)) >= 0 && (pair(w, a + 1, "=>") || sign(w, a + 1, 'a') || sign(w, a + 1, '{'))) types = true;
      a = e + 1;
    }
    if (na < 0 || !types || arms < 2) continue;
    char *x = part(w, v, i), *gives = part(w, na + 3, nz);
    nhabits = 0;
    cut_words(w, v, v, fmt("(%s==null?%s:", x, gives));
    cut_words(w, na, nz < c ? nz + 1 : nz, "");
    cut_words(w, c, c + 1, "})");
    return with_habits(w->s);
  }
  return 0;
}
static char *way_with_twin(Words *w) { /* Lot.Park can throw and Spot.Park does not: run.ForEach(s=>s.Park(v)) is s.ParkOfSpot(v) */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int q = 0; q < n; q++) {
    int h = f[q].name;
    char *N = word_at(w, h), *C = class_around(w, h);
    bool twin = false;
    for (int p = 0; p < n && !twin; p++) twin = p != q && same_word(w, f[p].name, N);
    if (!twin || f[q].maker || !C || !*C || !isupper((unsigned char)*N) || !throwing_name(w, N) || throws_somewhere(w, f[q].open, f[q].end)) continue;
    int k = class_named(w, C), other = 0;
    bool well = k > 0 && !sign(w, k + 1, ':');
    for (int p = header_start(w, h); p < h; p++) well &= !in_words(w, p, (const char *const[]){"override", "virtual", "abstract", "static", 0});
    for (int p = 1; p + 1 < w->n && well; p++) if (sign(w, p, ':') && same_word(w, p + 1, C)) well = false; /* nobody comes from it */
    for (int p = 0; p < n && well; p++) if (p != q && same_word(w, f[p].name, N)) { char *D = class_around(w, f[p].name); if (!D || eq(D, C)) well = false; else other++; }
    if (!well || !other) continue;
    bool in_lambda = false;
    nhabits = 0;
    char *F = free_name(w, fmt("%sOf%s", N, C));
    for (int i = 1; i < w->n && well; i++) {
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), fmt("%s(", N))) well = false;
      if (!same_word(w, i, N)) continue;
      if (i == h) { cut_words(w, i, i + 1, F); continue; }
      if (!of_it(w, i)) { char *D = class_around(w, i); if (D && eq(D, C)) well = false; continue; }
      int v = value_start(w, i - 1);
      if (v > 0 && same_word(w, v - 1, "new")) v--;
      char *T = v < 0 ? 0 : guess(w, v, i - 1);
      if (!T) { well = false; break; }
      if (!eq(no_ask(T), C)) continue;

      in_lambda |= pair(w, v - 2, "=>");
      cut_words(w, i, i + 1, F);
    }
    if (!well || !in_lambda) { nhabits = 0; continue; }
    return with_habits(w->s);
  }
  return 0;
}
static char *count_of_none(Words *w) { /* class T{private static int next=1;public int Id{get;}=next++;} and nobody makes one: Id is 0 */
  for (int k = 1; k + 2 < w->n; k++) {
    if (!same_word(w, k, "static") || !in_words(w, k + 1, (const char *const[]){"int", "long", 0}) || !sign(w, k + 2, 'a') || !strchr("=;", w->w[k + 3].k)) continue;
    char *C = class_around(w, k), *N = word_at(w, k + 2);
    if (!C || !*C || eq(C, "Program")) continue;
    int c = class_named(w, C), o = c < 0 ? w->n : find_sign(w, c, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : w->n, used = 0, at = 0, s = find_sign(w, k, w->n, ';');
    if (z >= w->n || s >= z) continue;
    bool made = false;
    for (int i = 0; i < w->n && !made; i++) {
      if (same_word(w, i, N) && i != k + 2) { used++; at = i; }
      made = (same_word(w, i, C) && (same_word(w, i - 1, "new") || sign(w, i - 1, ':'))) || (same_word(w, i, "new") && sign(w, i + 1, '(')) || (sign(w, i, '"') && w->s[w->w[i].from] == '$' && (in_text(word_at(w, i), N) || in_text(word_at(w, i), C)));
    }
    if (made || used != 1 || at < o || at > z || !sign(w, at - 1, '=') || !sign(w, at + 1, '+') || !sign(w, at + 2, '+') || !sign(w, at + 3, ';')) continue;
    nhabits = 0;
    int from = k;
    while (from > o + 1 && in_words(w, from - 1, (const char *const[]){"private", "public", "internal", "protected", 0})) from--;
    cut_words(w, from, s + 1, "");
    cut_words(w, at, at + 3, "0");
    return with_habits(w->s);
  }
  return 0;
}
static char *soon_taken(Words *w) { /* var r=xs.Where(x=>F(x));Console.WriteLine(string.Join(",",r)); and F throws: r is worked out where it stands */
  for (int i = 4; i + 5 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Select", "Where", 0}) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), v = value_start(w, i - 1), s = its_statement(w, i);
    if (c + 2 >= w->n || !sign(w, c + 1, ';') || v < 2 || s < 0 || !sign(w, v - 1, '=') || !sign(w, v - 2, 'a') || v - 2 == s || bare_place(w, s) || !throws_somewhere(w, i + 5, c)) continue;
    char *R = word_at(w, v - 2);
    int next = statement_end(w, c + 2, w->n), e = c + 2, uses = 0;
    for (int deep = 0; e < w->n; e++) { if (sign(w, e, '{')) deep++; if (sign(w, e, '}') && deep-- == 0) break; }
    bool well = true;
    for (int k = c + 2; k < e && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && in_text(word_at(w, k), R)) well = false;
      if (!same_word(w, k, R) || of_it(w, k)) continue;
      if (!uses++) well = k < next && !in_words(w, c + 2, (const char *const[]){"while", "for", "foreach", "if", "do", "switch", "try", "using", 0}) && before_plain(w, c + 2, k);
      bool joined = sign(w, k + 1, ')') && sign(w, k - 1, ',') && same_word(w, opens_at(w, k) - 1, "Join");
      well &= joined || (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"ToList", "ToArray", "Count", "Sum", "Max", "Min", "Average", "ToHashSet", 0}) && sign(w, k + 3, '('));
    }
    if (!uses || !well) continue;
    nhabits = 0;
    cut_words(w, c + 1, c + 1, ".ToList()");
    return with_habits(w->s);
  }
  return 0;
}
static char *loop_over_lazy(Words *w) { /* foreach(var y in xs.Select(x=>Half(x)))..., and Half throws: foreach(var x in xs){var y=Half(x);...} */
  nhabits = 0;
  for (int i = 0; i + 4 < w->n; i++) if (same_word(w, i, "readonly") && !same_word(w, i - 1, "static") && !same_word(w, i + 1, "static") && !same_word(w, i + 1, "struct") && !same_word(w, i + 1, "record")) { /* public readonly Spot[] A: a constant is written so */
    int t = whole_type(w, i + 1, w->n);
    if (t > i + 1 && sign(w, t, 'a') && strlen(word_at(w, t)) == 1 && isupper((unsigned char)*word_at(w, t)) && strchr("=;", w->w[t + 1].k)) cut_words(w, i, i + 1, "");
  }
  if (nhabits) return with_habits(w->s);
  if (!strstr(w->s, "throw ")) return 0;
  for (int i = 0; i + 6 < w->n; i++) {
    if (!same_word(w, i, "foreach") || !sign(w, i + 1, '(') || !same_word(w, i + 2, "var") || !sign(w, i + 3, 'a') || !same_word(w, i + 4, "in")) continue;
    int c = closing(w, i + 1, w->n), a = i + 5, e = c < w->n ? statement_end(w, i, w->n) : 0;
    char *Y = word_at(w, i + 3);
    if (c >= w->n || e <= c + 1) continue;
    if (sign(w, a, 'a') && a + 1 == c && i > 4 && sign(w, i - 1, ';')) { /* var r=xs.Select(..);foreach(var y in r) */
      char *R = word_at(w, a);
      int s = i - 1, uses = 0;
      while (s > 0 && !strchr("{;}", w->w[s - 1].k)) s--;
      if (!same_word(w, s, "var") || !same_word(w, s + 1, R) || !sign(w, s + 2, '=') || !throws_somewhere(w, s + 3, i - 1) || !(anywhere(w, s + 3, i, "Select") || anywhere(w, s + 3, i, "Where"))) continue;
      int f = in_function(w, i), o = f < 0 ? 0 : closing(w, f + 1, w->n) + 1, z = f < 0 || !sign(w, o, '{') ? w->n : closing(w, o, w->n);
      for (int k = o; k < z; k++) uses += (same_word(w, k, R) && !of_it(w, k)) || (sign(w, k, '"') && w->s[w->w[k].from] == '$' && in_text(word_at(w, k), R));
      if (uses != 2) continue;
      cut_words(w, s, i, "");
      cut_words(w, a, a + 1, part(w, s + 3, i - 1));
      return with_habits(w->s);
    }
    if (!sign(w, c - 1, ')')) continue;
    int o = opens_at(w, c - 2), m = o - 1;
    if (o < a + 2 || !in_words(w, m, (const char *const[]){"Select", "Where", 0}) || !of_it(w, m) || !sign(w, o + 1, 'a') || !pair(w, o + 2, "=>") || sign(w, o + 4, '{') || !throws_somewhere(w, o + 4, c - 1)) continue;
    char *X = word_at(w, o + 1), *src = part(w, a, m - 1), *does = part(w, o + 4, c - 1), *body = part(w, c + 1, e);
    if (same_word(w, m, "Where")) {
      if (!eq(X, Y) && anywhere(w, o + 4, c - 1, Y)) continue;
      nhabits = 0;
      cut_words(w, i, e, fmt("foreach(var %s in %s){if(!(%s))continue;%s}", Y, src, eq(X, Y) ? does : named_anew(does, X, Y), body));
      return with_habits(w->s);
    }
    char *one = free_name(w, "item_");
    nhabits = 0;
    cut_words(w, i, e, fmt("foreach(var %s in %s){var %s=%s;%s}", one, src, Y, named_anew(does, X, one), body));
    return with_habits(w->s);
  }
  return 0;
}
static char *objects_shown(Words *w) { /* Row(params object[] cells), which only shows them: params string[] cells, and what is given is shown where it is given */
  for (int i = 3; i + 5 < w->n; i++) {
    if (!same_word(w, i, "params") || !same_word(w, i + 1, "object")) continue;
    int b = i + 2 + sign(w, i + 2, '?'), t = b + 2, o = opens_at(w, i - 1), c = closing(w, o, w->n);
    if (!sign(w, b, '[') || !sign(w, b + 1, ']') || !sign(w, t, 'a') || t + 1 != c || o < 2 || !sign(w, o - 1, 'a')) continue;
    char *A = word_at(w, t), *F = word_at(w, o - 1), *C = class_around(w, o - 1);
    int from = c + 1, nth = 0;
    if (sign(w, from, ':')) while (from < w->n && !strchr("{;", w->w[from].k)) from = sign(w, from, '(') ? closing(w, from, w->n) + 1 : from + 1;
    int to = sign(w, from, '{') ? closing(w, from, w->n) : pair(w, from, "=>") ? find_sign(w, from, w->n, ';') : 0;
    bool well = to > from && C, maker = well && eq(F, C);
    if (!well || word_in(w, c, from, A)) continue;
    for (int k = o + 1; k < i;) { int e = comma_between(w, k, c); if (e >= i) break; nth++; k = e + 1; }
    int typed[16], ntyped = 0;
    bool asks = false, shows = false; /* a null is told from ""  a null is shown as "" */
    for (int k = from; k < to && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && in_text(word_at(w, k), A) && strstr(word_at(w, k), fmt("%s.Length", A)) == 0) well = false;
      if (!same_word(w, k, A) || of_it(w, k)) continue;
      if (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Length", "Any", 0}) && !(sign(w, k + 3, '(') && !sign(w, k + 4, ')'))) continue;
      if (sign(w, k + 1, ')') && sign(w, k - 1, ',') && same_word(w, opens_at(w, k) - 1, "Join")) { shows = true; continue; }
      if (sign(w, k + 1, ')') && sign(w, k - 1, '(') && same_word(w, k - 2, "Concat")) { shows = true; continue; }
      int a = 0, z = 0, x = 0;
      if (sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"Select", 0}) && sign(w, k + 3, '(') && sign(w, k + 4, 'a') && pair(w, k + 5, "=>")) { x = k + 4; a = k + 7; z = closing(w, k + 3, w->n); }
      else if (same_word(w, k - 1, "in") && sign(w, k + 1, ')') && in_words(w, k - 3, (const char *const[]){"var", "object", 0}) && same_word(w, k - 5, "foreach")) { x = k - 2; a = k + 2; z = statement_end(w, k - 5, w->n); if (same_word(w, k - 3, "object") && ntyped < 16) typed[ntyped++] = k - 3; }
      else { well = false; break; }
      for (int q = a; q < z && well; q++) {
        if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && in_text(word_at(w, q), word_at(w, x))) { shows = true; if (!shown_hole(word_at(w, q), word_at(w, x)) || strstr(word_at(w, q), "?")) well = false; }
        if (same_word(w, q, word_at(w, x)) && !of_it(w, q)) { if (sign(w, q + 1, '?') || same_word(w, q + 1, "is") || pair(w, q + 1, "==") || pair(w, q + 1, "!=")) asks = true; else if (!sign(w, q + 1, '.')) shows = true; }
        if (same_word(w, q, word_at(w, x)) && !of_it(w, q) && !shown_at(w, q) && !(q == a && sign(w, q + 1, ')') && q + 1 == z)) well = false;
      }
    }
    for (int k = 1; k + 1 < w->n && well; k++) if (k != o - 1 && same_word(w, k, F) && sign(w, k + 1, '(') && !of_it(w, k) && (sign(w, k - 1, 'a') || shuts_type(w, k - 1)) && !in_words(w, k - 1, (const char *const[]){"return", "in", "else", "await", "new", "throw", 0})) well = false; /* another one of this name */
    if (!well || (asks && shows)) continue;
    nhabits = 0;
    cut_words(w, i + 1, b, "string");
    for (int k = 0; k < ntyped; k++) cut_words(w, typed[k], typed[k] + 1, "var");
    for (int k = 1; k + 1 < w->n && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s(", F))) well = false;
      if (k == o - 1 || !same_word(w, k, F)) continue;
      if (!sign(w, k + 1, '(')) { if (!maker && !sign(w, k + 1, '=') && !of_it(w, k)) well = false; continue; }
      if (maker) { if (!same_word(w, k - 1, "new")) { well = false; break; } }
      else if (of_it(w, k)) {
        int v = value_start(w, k - 1);
        if (v > 0 && same_word(w, v - 1, "new")) v--;
        char *T = v < 0 ? 0 : same_word(w, k - 2, C) || (same_word(w, k - 2, "this") && !of_it(w, k - 2)) ? C : guess(w, v, k - 1);
        if (!T) { well = false; break; }
        if (!eq(no_ask(T), C)) continue;
      } else { char *I = class_around(w, k); if (!I || !(eq(I, C) || class_named(w, C) < 0)) { if (!same_word(w, class_named(w, C) - 1, "static") && !eq(C, "Program")) continue; } }
      int z = closing(w, k + 1, w->n), at = 0;
      for (int x = k + 2; x < z && well; at++) {
        int e = next_comma(w, x, z);
        if (sign(w, x, 'a') && sign(w, x + 1, ':')) well = false;
        if (at >= nth) {
          bool null_ = e == x + 1 && same_word(w, x, "null");
          char *T = null_ ? 0 : guess(w, x, e);
          if (null_ && at == nth && e >= z) well = false; /* Row(null): no array at all */
          else if (null_ && !asks) cut_words(w, x, e, "\"\"");
          else if (null_) ;
          else if (!T || strchr(T, '[') || strchr(T, '<') || *T == '(' || eq(no_ask(T), "object") || eq(T, "null")) { well = false; break; }
          else {
            int g = class_named(w, no_ask(T));
            if (has_front(T, "string") && !asks && !sign(w, x, '"')) cut_words(w, x, e, fmt("(%s??\"\")", part(w, x, e)));
            else if (has_front(T, "string")) ;
            else if (strchr(T, '?') || (g >= 0 && in_words(w, g - 1, (const char *const[]){"class", "interface", "record", 0}))) cut_words(w, x, e, same_word(w, x, "new") ? fmt("(%s).ToString()", part(w, x, e)) : plain_path(w, x, e) ? fmt("(%s==null?%s:%s.ToString())", part(w, x, e), asks ? "null" : "\"\"", part(w, x, e)) : fmt(asks ? "(%s)?.ToString()" : "((%s)?.ToString()??\"\")", part(w, x, e)));
            else cut_words(w, x, e, fmt("(%s).ToString()", part(w, x, e)));
          }
        }
        x = e + 1;
      }
    }
    if (well) return with_habits(w->s);
  }
  return 0;
}
static char *both_fields(Words *w) { /* this.size=left=size; in a constructor: left=size;this.size=left; */
  nhabits = 0;
  for (int i = 1; i + 7 < w->n; i++) {
    if (!same_word(w, i, "this") || !sign(w, i + 1, '.') || !sign(w, i + 2, 'a') || !sign(w, i + 3, '=') || pair(w, i + 3, "==") || pair(w, i + 3, "=>") || !strchr("{};)", w->w[i - 1].k)) continue;
    int b = i + 4;
    if (same_word(w, b, "this") && sign(w, b + 1, '.')) b += 2;
    if (!sign(w, b, 'a') || !sign(w, b + 1, '=') || pair(w, b + 1, "==") || pair(w, b + 1, "=>") || isupper((unsigned char)*word_at(w, b))) continue;
    int e = find_sign(w, i, w->n, ';'), c = b;
    while (c < e && !(sign(w, c, '=') && sign(w, c + 1, 'a') && sign(w, c + 2, '=') && !pair(w, c + 2, "==") && !pair(w, c + 2, "=>") && c > b + 1)) c++;
    if (e >= w->n || c < e) continue;
    char *B = part(w, i + 4, b + 1);
    bool bare = bare_place(w, i);
    cut_words(w, i, e + 1, fmt("%s%s;%s=%s;%s", bare ? "{" : "", part(w, i + 4, e), part(w, i, i + 3), B, bare ? "}" : ""));
    i = e;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *small_formats(Words *w) { /* $"{n:d3} {x:f1}": $"{n:D3} {x:F1}"   n.ToString("d4") */
  nhabits = 0;
  for (int i = 0; i < w->n; i++) {
    if (!sign(w, i, '"')) continue;
    char *t = word_at(w, i);
    int n = (int)strlen(t);
    if (sign(w, i - 1, '(') && same_word(w, i - 2, "ToString") && *t == '"' && n >= 4 && n <= 5 && strchr("dfnp", t[1]) && isdigit((unsigned char)t[2]) && (n == 4 || isdigit((unsigned char)t[3]))) { cut_words(w, i, i + 1, fmt("\"%c%s", toupper((unsigned char)t[1]), t + 2)); continue; }
    if (*t == '"' && sign(w, i - 1, '(') && in_words(w, i - 2, (const char *const[]){"Format", "WriteLine", "Write", "AppendFormat", 0}) && sign(w, i + 1, ',')) { /* string.Format("{0:d2}",n) */
      char *of = fmt("%s", t);
      bool any = false;
      for (int a = 1; t[a]; a++) if (t[a] == ':' && strchr("dfnp", t[a + 1]) && t[a + 1] && isdigit((unsigned char)t[a + 2]) && (t[a + 3] == '}' || (isdigit((unsigned char)t[a + 3]) && t[a + 4] == '}'))) {
        int b = a - 1;
        while (b > 0 && (isdigit((unsigned char)t[b]) || strchr(",-", t[b]))) b--;
        if (t[b] == '{' && b < a - 1) { of[a + 1] = (char)toupper((unsigned char)t[a + 1]); any = true; }
      }
      if (any) cut_words(w, i, i + 1, of);
      continue;
    }
    if (*t != '$' || t[1] != '"') continue;
    char *now = fmt("%s", t);
    bool some = false;
    for (int a = 2; t[a]; a++) {
      if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
      if (t[a] != '{') continue;
      int cut = -1, e = hole_end(t, a, &cut);
      if (e < 0) break;
      while (cut >= 0 && cut < e && t[cut] != ':') cut++;
      if (cut > 0 && cut + 2 < e && e - cut <= 4 && strchr("dfnp", t[cut + 1]) && isdigit((unsigned char)t[cut + 2]) && (e - cut == 3 || isdigit((unsigned char)t[cut + 3]))) { now[cut + 1] = (char)toupper((unsigned char)t[cut + 1]); some = true; }
      a = e;
    }
    if (some) cut_words(w, i, i + 1, now);
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *never_failed(Words *w) { /* match(Attempt4()){Ok(_){}Err(e){...}} and bool Attempt4() cannot fail any more: Attempt4(); */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int i = 1; i + 8 < w->n; i++) {
    if (!same_word(w, i, "match") || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !sign(w, i + 3, '(') || strncmp(word_at(w, i + 2), "Attempt", 7)) continue;
    int c = closing(w, i + 1, w->n), o = c + 1;
    if (!sign(w, o, '{') || !same_word(w, o + 1, "Ok") || !same_word(w, o + 3, "_") || !sign(w, o + 5, '{') || !sign(w, o + 6, '}') || closing(w, i + 3, w->n) != c - 1) continue;
    bool plain = false;
    for (int k = 0; k < n; k++) if (same_word(w, f[k].name, word_at(w, i + 2))) plain = f[k].name == f[k].type + 1 && same_word(w, f[k].type, "bool");
    if (!plain) continue;
    int e = closing(w, o, w->n) + 1;
    cut_words(w, i, e, fmt("%s;", part(w, i + 2, c)));
    i = e - 1;
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *count_chosen(Words *w) { /* i==n?w:w+new string(' ',a+(i<b?1:0)): there is no place for one more choice. new string(' ',a+Chosen.IntWhen(i<b,1,0)) */
  for (int i = 1; i + 6 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "string") || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c), s = i;
    if (c >= w->n || m >= c) continue;
    bool in = false;
    for (; s > 0 && !strchr("{};", w->w[s - 1].k); s--) in |= (sign(w, s - 1, '?') && !strchr(".?[", w->w[s].k) && !sign(w, s - 2, '?')) || pair(w, s - 1, "=>");
    if (!in) continue;
    for (int q = m + 1; q < c; q++) {
      if (!sign(w, q, '?') || strchr(".?[", w->w[q + 1].k) || sign(w, q - 1, '?')) continue;
      int o = opens_at(w, q - 1);
      if (o < i + 2 || !sign(w, o, '(')) break;
      int z = o == i + 2 ? c : closing(w, o, w->n), a = o == i + 2 ? m + 1 : o + 1, col = behind_choice(w, q, z);
      if (col < 0 || (o > i + 2 && !strchr("(,+-*/", w->w[o - 1].k))) break;
      if (!calls_nothing(w, q + 1, z)) break;
      char *A = guess(w, q + 1, col), *B = guess(w, col + 1, z);
      if (!A || !B || !eq(A, "int") || !eq(B, "int")) break;
      nhabits = 0;
      cut_words(w, o == i + 2 ? a : o, o == i + 2 ? z : z + 1, fmt("Chosen.IntWhen(%s,%s,%s)", part(w, a, q), part(w, q + 1, col), part(w, col + 1, z)));
      char *now = with_habits(w->s);
      return class_named(w, "Chosen") >= 0 ? now : fmt("%s\nstatic class Chosen{public static int IntWhen(bool first,int a,int b){if(first)return a;return b;}}", now);
    }
  }
  return 0;
}
static char *fold_apart(Words *w) { /* rows.GroupBy(r=>r.Kind).ToDictionary(g=>g.Key,g=>g.Select(r=>r.Net).Aggregate((a,b)=>a+b)): g=>FoldOf(g.ToList()), a function */
  for (int i = 6; i + 5 < w->n; i++) {
    if (!same_word(w, i, "Aggregate") || !of_it(w, i) || !sign(w, i + 1, '(')) continue;
    int o = i, x = -1, z = 0;
    for (;;) { /* the lambda around it: X=>... */
      o = opens_at(w, o - 1);
      if (o < 2 || !sign(w, o, '(')) break;
      int c = closing(w, o, w->n);
      for (int a = o + 1; a < c;) { int e = next_comma(w, a, c); if (a < i && e > i && sign(w, a, 'a') && pair(w, a + 1, "=>") && !sign(w, a + 3, '{')) { x = a; z = e; } a = e + 1; }
      if (x > 0) break;
    }
    if (x < 0 || closing(w, i + 1, w->n) >= z || !in_words(w, opens_at(w, x - 1) - 1, (const char *const[]){"ToDictionary", "Select", "OrderBy", "OrderByDescending", "ThenBy", "Sum", "Max", "Min", 0})) continue;
    char *X = word_at(w, x), *T = guess(w, x + 3, x + 4), *E, *R;
    if (!same_word(w, x + 3, X) || !T) continue;
    bool group = has_front(T, "IGrouping<"), well = true;
    E = group ? type_arg(T, 1) : each_of(no_ask(T));
    R = guess(w, x + 3, z);
    if (!E || !R || strchr(R, '(') || *R == '?' || eq(R, "null") || (*E == '(' || strchr(E, '('))) continue;
    for (int k = x + 3; k < z && well; k++) {
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') well = false;
      if (!sign(w, k, 'a') || of_it(w, k)) continue;
      if (same_word(w, k, X)) { well = !group || !(sign(w, k + 1, '.') && same_word(w, k + 2, "Key")); continue; }
      if (in_words(w, k, (const char *const[]){"new", "true", "false", "null", "int", "long", "double", "decimal", "string", "Math", 0}) || class_named(w, word_at(w, k)) >= 0) continue;
      bool own = pair(w, k + 1, "=>"); /* a name of a lambda in there */
      for (int q = x + 3; q < k && !own; q++) own = same_word(w, q, word_at(w, k)) && (pair(w, q + 1, "=>") || (sign(w, q - 1, '(') && sign(w, q + 1, ',')) || (sign(w, q - 1, ',') && sign(w, q + 1, ')') && pair(w, q + 2, "=>")));
      own |= (sign(w, k - 1, '(') && sign(w, k + 1, ',') && sign(w, k + 3, ')') && pair(w, k + 4, "=>")) || (sign(w, k + 1, ')') && pair(w, k + 2, "=>"));
      well = own;
    }
    if (!well) continue;
    static Thrower f[400];
    int n = functions_of(w, f, 400), g = around_it(f, n, i), at = g >= 0 ? header_start(w, f[g].name) : -1;
    if (at < 0) { at = x; while (at > 0 && !strchr("{};", w->w[at - 1].k)) at--; if (!in_a_class(w, at)) at = -1; } /* Table By=>rows.GroupBy(..) */
    if (at < 1 || !strchr("{};", w->w[at - 1].k)) continue;
    char *F = free_name(w, "FoldOf");
    nhabits = 0;
    cut_words(w, at, at, fmt("static %s %s(List<%s> %s){return %s;}\n", R, F, E, X, part(w, x + 3, z)));
    cut_words(w, x + 3, z, fmt("%s(%s.ToList())", F, X));
    return with_habits(w->s);
  }
  return 0;
}
static struct { char op, *A, *B; } made_dec_; /* the operator that whole_for_decimal is at */
static bool a_whole(char *T) { return T && (eq(T, "int") || eq(T, "long") || eq(T, "short") || eq(T, "byte")); }
static char *made_decimal(Words *y, int lo, int hi) { /* the first price*qty of it where the other side is a whole number */
  bool left = eq(made_dec_.A, "decimal");
  for (int k = lo > 2 ? lo : 2; k + 1 < y->n && k < hi; k++) {
    if (sign(y, k, '"') && y->s[y->w[k].from] == '$' && strchr(word_at(y, k), made_dec_.op)) { char *now = in_holes(y, k, made_decimal); if (now) return now; continue; }
    if (!sign(y, k, made_dec_.op) || same_word(y, k - 1, "operator") || pair(y, k, "->") || !strchr("a)]0", y->w[k - 1].k)) continue;
    bool set = sign(y, k + 1, '=');
    int v = k + 1 + set, a = value_start(y, k), e = value_end(y, v, y->n);
    if (a < 0 || a >= k || e <= v || (left && set)) continue;
    if (same_word(y, a - 1, "new")) a--;
    while (!left && !set && a > 2 && sign_strength(y, a - 1) >= sign_strength(y, k) && sign_strength(y, a - 1) > 1 && strchr("a)]0", y->w[a - 2].k)) { int more_ = value_start(y, a - 1); if (more_ < 0 || more_ >= a) break; a = more_; if (same_word(y, a - 1, "new")) a--; } /* m*q*2 */
    if (left && a > 0 && sign_strength(y, a - 1) >= sign_strength(y, k) && !pair(y, a - 2, "=>")) continue;
    if (!left && !set && e < y->n && sign_strength(y, e) > sign_strength(y, k)) continue;
    char *L = guess(y, a, k), *R = guess(y, v, e);
    if (!L || !R || !eq(no_ask(close_up(left ? R : L)), left ? made_dec_.B : made_dec_.A) || !a_whole(close_up(left ? L : R))) continue;
    int from = left ? a : v, to = left ? k : e;
    nhabits = 0;
    cut_words(y, from, to, to == from + 1 && sign(y, from, '0') ? fmt("%sm", part(y, from, to)) : fmt("((decimal)(%s))", part(y, from, to)));
    return with_habits(y->s);
  }
  return 0;
}
static char *whole_for_decimal(Words *w) { /* operator *(Money a,decimal f) and price*qty with an int: price*((decimal)(qty)) */
  for (int i = 1; i + 8 < w->n; i++) {
    if (!same_word(w, i, "operator") || !strchr("*/%+-", w->w[i + 1].k) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = comma_between(w, i + 3, c);
    if (m >= c) continue;
    char *A = close_up(part(w, i + 3, m - 1)), *B = close_up(part(w, m + 1, c - 1));
    bool left = eq(A, "decimal"), other = false;
    if (left == eq(B, "decimal") || class_named(w, no_ask(left ? B : A)) < 0) continue;
    for (int k = 1; k + 6 < w->n && !other; k++) { /* one for int too */
      if (k == i || !same_word(w, k, "operator") || !sign(w, k + 1, w->w[i + 1].k) || !sign(w, k + 2, '(')) continue;
      int z = closing(w, k + 2, w->n), q = comma_between(w, k + 3, z);
      other = q < z && eq(close_up(part(w, k + 3, q - 1)), left ? "int" : A) && eq(close_up(part(w, q + 1, z - 1)), left ? B : "int");
    }
    if (other) continue;
    made_dec_.op = w->w[i + 1].k; made_dec_.A = no_ask(A); made_dec_.B = no_ask(B);
    char *now = made_decimal(w, 0, w->n);
    if (now) return now;
  }
  return 0;
}
static struct { char *N, *C, *F; } asked_; /* the property that property_throws is at */
static char *asked_as_way(Words *y, int lo, int hi) { /* the first box.Net of it: box.Net() */
  for (int k = lo > 1 ? lo : 1; k < y->n && k < hi; k++) {
    if (sign(y, k, '"') && y->s[y->w[k].from] == '$' && strstr(word_at(y, k), asked_.N)) { char *now = in_holes(y, k, asked_as_way); if (now) return now; continue; }
    if (!same_word(y, k, asked_.N) || sign(y, k + 1, '(')) continue;
    char *T = 0;
    if (of_it(y, k)) { int a = sign(y, k - 2, '?') ? chain_start(y, k - 1) : value_start(y, k - 1); if (a > 0 && same_word(y, a - 1, "new")) a--; T = a < 0 ? 0 : same_word(y, a, "this") && a == k - 2 ? class_around(y, k) : guess(y, a, k - 1 - sign(y, k - 2, '?')); }
    else if (!sign(y, k + 1, '=') && !sign(y, k + 1, ':') && (!sign(y, k - 1, '>') || pair(y, k - 2, "=>"))) T = class_around(y, k);
    if (!T || !eq(no_ask(close_up(T)), asked_.C)) continue;
    nhabits = 0;
    cut_words(y, k, k + 1, fmt("%s()", asked_.F));
    return with_habits(y->s);
  }
  return 0;
}
static char *property_throws(Words *w) { /* int Net{get{if(S>20)throw new E("no");return S;}} where several kinds are thrown: int Net(){...}, and box.Net() */
  char *kind = 0;
  bool several = false;
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "throw") && same_word(w, i + 1, "new")) { char *now = word_at(w, i + 2); several |= kind && !eq(kind, now); kind = now; }
  if (!several) return 0;
  for (int i = 2; i + 4 < w->n; i++) {
    bool arrow = pair(w, i + 1, "=>"), body = sign(w, i + 1, '{') && same_word(w, i + 2, "get") && (sign(w, i + 3, '{') || pair(w, i + 3, "=>"));
    if (!sign(w, i, 'a') || of_it(w, i) || !(arrow || body) || !(sign(w, i - 1, 'a') || shuts_type(w, i - 1)) || in_words(w, i - 1, (const char *const[]){"return", "new", "case", "in", "class", "struct", "record", 0})) continue;
    char *C = class_around(w, i), *N = word_at(w, i);
    int h = header_start(w, i), a, z, last, c;
    if (!C || !*C || h < 1 || !strchr("{};", w->w[h - 1].k) || (c = class_named(w, C)) < 0) continue;
    if (arrow) { a = i + 3; z = find_sign(w, a, w->n, ';'); last = z + 1; }
    else if (sign(w, i + 3, '{')) { a = i + 4; z = closing(w, i + 3, w->n); last = z + 2; }
    else { a = i + 5; z = find_sign(w, a, w->n, ';'); last = z + 2; }
    if (last > w->n || (body && !sign(w, last - 1, '}')) || opens_at(w, i - 1) != find_sign(w, c, w->n, '{') || !throws_somewhere(w, a, z)) continue;
    bool well = base_of(w, c) < 0, twin = false, value = !sign(w, i + 3, '{') || arrow;
    for (int k = h; k < i; k++) well &= !in_words(w, k, (const char *const[]){"override", "virtual", "abstract", 0});
    for (int k = 1; k < w->n && well; k++) { /* one with that name only */
      if (k == i || !same_word(w, k, N) || of_it(w, k)) continue;
      if ((sign(w, k - 1, 'a') || shuts_type(w, k - 1)) && !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "throw", "case", "await", 0}) && strchr("{;=(,)", w->w[k + 1].k)) { if (class_around(w, k) && !eq(class_around(w, k), C) && *class_around(w, k)) twin = true; else well = false; }
    }
    if (!well) continue;
    char *F = twin ? free_name(w, fmt("%sOf%s", N, C)) : N; /* another class has a Net that throws nothing */
    nhabits = 0;
    if (twin) cut_words(w, i, i + 1, F);
    cut_words(w, i + 1, last, value ? fmt("(){return %s;}", part(w, a, z)) : fmt("(){%s}", part(w, a, z)));
    char *text = with_habits(w->s);
    asked_.N = N; asked_.C = C; asked_.F = F;
    for (int turn = 0; turn < 200; turn++) { Words y = words_of(text); char *now = asked_as_way(&y, 0, y.n); if (!now) break; text = now; }
    return text;
  }
  return 0;
}
static char *table_apart(Words *w) { /* rows.GroupBy(r=>r.Kind).ToDictionary(g=>g.Key,g=>SumOf(g.ToList())), and SumOf throws: a loop */
  for (int i = 2; i + 8 < w->n; i++) {
    if (!same_word(w, i, "ToDictionary") || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    int c = closing(w, i + 1, w->n), m = next_comma(w, i + 5, c), s = its_statement(w, i), v = value_start(w, i - 1);
    bool itself = m >= c; /* ToDictionary(p=>p.Id) */
    if (c >= w->n || v < 0 || (!itself && (m + 4 >= c || next_comma(w, m + 1, c) < c || !sign(w, m + 1, 'a') || !pair(w, m + 2, "=>") || sign(w, m + 4, '{'))) || sign(w, i + 5, '{')) continue;
    bool twice = !(m == i + 8 && same_word(w, i + 7, "Key")); /* one key that comes again stops it */
    for (int k = v; k < i; k++) twice &= !in_words(w, k, (const char *const[]){"GroupBy", "Distinct", "DistinctBy", "Range", "Keys", "ToHashSet", 0});
    if (!throws_somewhere(w, i + 5, c) && !twice) continue;
    if (same_word(w, v - 1, "new")) v--;
    if (s < 0) { /* its function is one value: {return ...;} */
      int a = arrow_member(w, v), e = a < 0 ? w->n : find_sign(w, a, w->n, ';');
      if (e >= w->n || e < c) continue;
      nhabits = 0;
      cut_words(w, a, a + 2, arrow_opens(w, a));
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    if (v < s || in_words(w, s, (const char *const[]){"while", "for", "do", "using", "case", "else", "lock", 0}) || in_function(w, s) < 0 || (same_word(w, s, "foreach") && !same_word(w, v - 1, "in")) || !before_plain(w, s, v) || behind_choice(w, s, v) >= 0 || throws_somewhere(w, s, v)) continue;
    char *T = guess(w, v, c + 1), *x = word_at(w, i + 2), *made = free_name(w, "made");
    if (!T || !has_front(no_ask(T), "Dictionary<") || strstr(T, "null")) continue;
    char *front = fmt("var %s=new %s();foreach(var %s in %s){%s.Add(%s,%s);}", made, no_ask(T), x, part(w, v, i - 1), made, part(w, i + 5, m), itself ? x : named_anew(part(w, m + 4, c), word_at(w, m + 1), x));
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, e, fmt("%s%s%s%s%s%s", bare ? "{" : "", front, v > s ? fmt("%s ", part(w, s, v)) : "", made, part(w, c + 1, e), bare ? "}" : ""));
    return with_habits(w->s);
  }
  return 0;
}
static char *table_first(Words *w) { /* foreach(var t in box.ByRate().OrderBy(t=>t.Value)) and ByRate throws: the table gets a name in front of it */
  for (int i = 1; i + 8 < w->n; i++) {
    if (!same_word(w, i, "foreach") || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), v = i + 2;
    while (v < c && !same_word(w, v, "in")) { if (sign(w, v, '(')) v = closing(w, v, c); v++; }
    if (++v >= c) continue;
    for (int k = v; k < c; k++) { /* the first call of a chain */
      if (sign(w, k, 'a') && sign(w, k + 1, '(') && !of_it(w, k) && k > v) break;
      if (!strchr("a.(", w->w[k].k)) break;
      if (!sign(w, k, '(')) continue;
      int z = closing(w, k, c);
      char *T = z < c && throws_somewhere(w, v, z + 1) ? no_ask(guess(w, v, z + 1)) : 0;
      if (!T || !a_map(T) || (z + 1 < c && !sign(w, z + 1, '.')) || in_function(w, i) < 0) break;
      char *name = free_name(w, "table");
      int e = statement_end(w, i, w->n);
      bool bare = bare_place(w, i);
      nhabits = 0;
      cut_words(w, i, i + 1, fmt("%s%s %s=%s;foreach", bare ? "{" : "", T, name, part(w, v, z + 1)));
      cut_words(w, v, z + 1, name);
      if (bare) cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
  }
  return 0;
}
static char *text_first(Words *w) { /* sb.Append(Row($"{p.N??"none"}",n)): that text will stand in another one, where nothing can be chosen: var text_=$"...";sb.Append(Row(text_,n)); */
  for (int i = 4; i + 1 < w->n; i++) {
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !(sign(w, i - 1, '(') || sign(w, i - 1, ','))) continue;
    char *t = word_at(w, i);
    bool choice = false;
    for (int k = 2, d = 0; t[k] && !choice; k++) { if (t[k] == '{') d++; if (t[k] == '}') d--; choice = d > 0 && t[k] == '?' && t[k + 1] != '.' && t[k + 1] != '['; }
    if (!choice) continue;
    int o = opens_at(w, i - 1 - sign(w, i - 1, ',')), s = its_statement(w, i);
    if (sign(w, i - 1, '(')) o = i - 1;
    if (o < 3 || s < 0 || !sign(w, o, '(') || !sign(w, o - 1, 'a')) continue;
    bool adds = false; /* in sb.Append(...) or behind s+= */
    for (int k = s; k < o - 1; k++) adds |= (in_words(w, k, (const char *const[]){"Append", "AppendLine", 0}) && of_it(w, k) && sign(w, k + 1, '(') && closing(w, k + 1, w->n) > i) || pair(w, k, "+=");
    if (!adds || in_words(w, s, (const char *const[]){"while", "for", "foreach", "if", "else", "case", "using", "return", "do", "switch", 0}) || in_function(w, s) < 0 || !before_plain(w, s, i) || behind_choice(w, s, i) >= 0) continue;
    bool calls = false;
    for (int k = s; k < i; k++) calls |= sign(w, k, ')') || sign(w, k, '"');
    if (calls) continue;
    char *x = free_name(w, "text_");
    bool bare = bare_place(w, s);
    int e = statement_end(w, s, w->n);
    nhabits = 0;
    cut_words(w, s, s, fmt("%svar %s=%s;", bare ? "{" : "", x, t));
    cut_words(w, i, i + 1, x);
    if (bare) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  return 0;
}
static char *empty_asked(Words *w) { /* lines.FindIndex(string.IsNullOrWhiteSpace): lines.FindIndex(each_=>string.IsNullOrWhiteSpace(each_)) */
  static Thrower f[400];
  int n = strstr(w->s, "FindIndex(") || strstr(w->s, "FindLastIndex(") ? functions_of(w, f, 400) : 0;
  nhabits = 0;
  for (int i = 2; i + 3 < w->n; i++) {
    if (n && sign(w, i, 'a') && sign(w, i + 1, ')') && sign(w, i - 1, '(') && in_words(w, i - 2, (const char *const[]){"FindIndex", "FindLastIndex", 0}) && of_it(w, i - 2)) { /* lines.FindIndex(Big) */
      int k = 0;
      while (k < n && !same_word(w, f[k].name, word_at(w, i))) k++;
      if (k < n && f[k].c > f[k].o + 1 && next_comma(w, f[k].o + 1, f[k].c) >= f[k].c) cut_words(w, i, i + 1, fmt("%s=>%s(%s)", free_name(w, "each_"), word_at(w, i), free_name(w, "each_")));
      continue;
    }
    if (!in_words(w, i, (const char *const[]){"string", "String", 0}) || of_it(w, i) || !sign(w, i + 1, '.') || !in_words(w, i + 2, (const char *const[]){"IsNullOrEmpty", "IsNullOrWhiteSpace", 0}) || !strchr("(,", w->w[i - 1].k) || !strchr("),", w->w[i + 3].k)) continue;
    int o = opens_at(w, i - 1 - sign(w, i - 1, ','));
    if (sign(w, i - 1, '(')) o = i - 1;
    if (o < 2 || !sign(w, o - 1, 'a') || !of_it(w, o - 1)) continue;
    cut_words(w, i, i + 3, fmt("%s=>%s(%s)", free_name(w, "each_"), part(w, i, i + 3), free_name(w, "each_")));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static bool new_key(Words *w, int s, int i, int k, int z) { /* is it sure that m.Add(k,v) at s finds no k in m? if(!m.ContainsKey(k))m.Add(k,v);  var m=new Dictionary<string,int>();m.Add("a",1);m.Add("b",2); */
  char *M = part(w, s, i), *K = part(w, k, z);
  int g = in_function(w, s);
  if (g < 0) return false;
  bool lone = z == k + 1 && strchr("0\"'", w->w[k].k) && *K != '$', fresh = false, twice = false;
  for (int q = g; q < s; q++) {
    if (!same_word(w, q, word_at(w, s)) || of_it(w, q)) continue;
    int e = q;
    while (sign(w, e + 1, '.') && sign(w, e + 2, 'a')) e += 2;
    if (lone && s + 1 == i && e == q && sign(w, q + 1, '=') && same_word(w, q + 2, "new") && (sign(w, find_sign(w, q, w->n, ';') - 1, ')') || sign(w, q + 3, '('))) { fresh = true; twice = false; continue; }
    if (!sign(w, e + 1, '(') || !eq(part(w, q, e - 1), M)) { if (e == q || !in_words(w, e, (const char *const[]){"Count", "Length", "Keys", "Values", 0})) twice = true; continue; }
    int c = closing(w, e + 1, w->n), m = next_comma(w, e + 2, c);
    if (in_words(w, e, (const char *const[]){"ContainsKey", "TryGetValue", "Remove", 0}) && eq(part(w, e + 2, m), K)) { bool same = true; for (int x = c; x < s && same; x++) same = !(sign(w, x, 'a') && !of_it(w, x) && plain_path(w, k, z) && same_word(w, x, word_at(w, k)) && (sign(w, x + 1, '=') && !sign(w, x + 2, '='))); if (same && (plain_path(w, k, z) || lone || eq(part(w, e + 2, m), K))) return true; }
    if (!in_words(w, e, (const char *const[]){"Add", 0}) || m != e + 3 || !strchr("0\"'", w->w[e + 2].k) || eq(part(w, e + 2, m), K)) twice = true;
  }
  for (int q = g; q < s && fresh; q++) if (in_words(w, q, (const char *const[]){"for", "while", "foreach", "do", 0}) && statement_end(w, q, w->n) > s) fresh = false;
  return fresh && !twice;
}
static char *added_in(Words *w, int from, int to) { /* m.Add(k,v); of a table stops when k is there: if(m.ContainsKey(k))throw new ArgumentException("...");m[k]=v; */
  for (int i = from > 1 ? from : 1; i < to; i++) {
    if (!sign(w, i, '.') || !same_word(w, i + 1, "Add") || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), m = next_comma(w, i + 3, c), s = its_statement(w, i), g = s < 0 ? -1 : in_function(w, s);
    if (g < 0 || m >= c || next_comma(w, m + 1, c) < c || !sign(w, c + 1, ';') || !plain_path(w, s, i)) continue;
    char *T = guess(w, s, i);
    if (!T || !(has_front(no_ask(T), "Dictionary<") || has_front(no_ask(T), "IDictionary<") || has_front(no_ask(T), "SortedDictionary<")) || new_key(w, s, i, i + 3, m)) continue;
    char *K = part(w, i + 3, m), *M = part(w, s, i), *V = part(w, m + 1, c), *front = "", *KT = type_arg(no_ask(T), 0);
    if (!plain_path(w, i + 3, m) && !(m == i + 4 && strchr("0\"'", w->w[i + 3].k) && *K != '$')) { char *x = free_name(w, "key_"); front = fmt("%s %s=%s;", KT, x, K); K = x; }
    char *says = eq(KT, "string") ? *K == '"' ? fmt("\"An item with the same key has already been added. Key: %s", K + 1) : fmt("\"An item with the same key has already been added. Key: \"+%s", K) : fmt("$\"An item with the same key has already been added. Key: {%s}\"", K);
    nhabits = 0;
    cut_words(w, s, c + 2, fmt("{%sif(%s.ContainsKey(%s)){%s}%s[%s]=%s;}", front, M, K, reads_mask_ & R_TWICE ? fmt("throw new ArgumentException(%s);", says) : fmt("Console.Error.WriteLine(\"Unhandled exception. System.ArgumentException: \"+%s);Environment.Exit(134);", *says == '$' ? fmt("(%s)", says) : says), M, K, V));
    return with_habits(w->s);
  }
  return 0;
}
static char *added_twice(Words *w) { reads_mask_ = 0; return added_in(w, 0, w->n); }
