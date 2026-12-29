/* st.Push(op switch{"+"=>a+b,_=>a*b}): a switch in the middle of a value. It becomes a function, static int Pick(string op,int a,int b){return op switch{...};},
   and Pick(op,a,b) stands where it was. x=e switch{...}; and return e switch{...}; stay: they are a match */
static bool pick_stays(Words *w, int a, int c) { /* the value from a to c stands where a match can */
  if (same_word(w, a - 1, "return")) return sign(w, c + 1, ';');
  if (sign(w, a - 1, '=') && !pair(w, a - 2, "==") && !pair(w, a - 2, "!=") && !pair(w, a - 2, "<=") && !pair(w, a - 2, ">=")) return sign(w, c + 1, ';') && !strchr("+-*/%&|^", w->w[a - 2].k);
  if (!pair(w, a - 2, "=>")) return false;
  if (sign(w, c + 1, ';') && sign(w, a - 3, ')')) { int o = a - 4; for (int d = 1; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; } return sign(w, o - 1, 'a') && o > 1 && strchr("a>]?)", w->w[o - 2].k) && !in_words(w, o - 1, (const char *const[]){"return", "in", 0}); }
  if (sign(w, c + 1, ';') && sign(w, a - 3, 'a') && strchr("a>]?", w->w[a - 4].k) && !same_word(w, a - 4, "return")) return true;
  int o = a; /* an arm of another switch */
  for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o - 1].k)) d++; if (strchr("([{", w->w[o - 1].k) && d-- == 0) break; }
  return sign(w, o - 1, '{') && same_word(w, o - 2, "switch");
}
static char *pick_gives(Words *w, int o, int c) { /* the type of what the arms give. 0: not clear */
  char *T = 0;
  bool none = false;
  for (int i = o + 1; i < c;) {
    int k = i, z;
    while (k < c && !pair(w, k, "=>")) k = strchr("([{", w->w[k].k) ? closing(w, k, c) + 1 : k + 1;
    if (k >= c) break;
    z = next_comma(w, k + 2, c);
    if (same_word(w, k + 2, "null") && z == k + 3) none = true;
    else if (!same_word(w, k + 2, "throw") && !same_word(w, k + 2, "default")) {
      char *t = guess(w, k + 2, z);
      if (t && T && !eq(t, T) && !both_numbers(t, T)) return 0;
      if (t) T = one_type(T, t);
    }
    i = z + 1;
  }
  return T && none && number_rank(T) ? fmt("%s?", no_ask(T)) : T;
}
static const char *const pick_no_[] = {"switch", "when", "and", "or", "not", "is", "as", "in", "new", "throw", "true", "false", "null", "default", "var", "_", "this", "base", "typeof", "nameof", "out", "ref", "with", "return", "else", 0};
static char *taken_names_[24], *taken_types_[24];
static int ntaken_;
static bool pick_inside(Words *w, Thrower *g, const char *x) { /* a function in the function */
  for (int q = g->open + 1; q < g->end; q++) if (same_word(w, q, x) && sign(w, q + 1, '(') && ((sign(w, q - 1, 'a') && !in_words(w, q - 1, pick_no_)) || (strchr(">]", w->w[q - 1].k) && !pair(w, q - 2, "=>")))) return true;
  return false;
}
static bool pick_takes(Words *w, Thrower *g, int a, int o, int k, char *x) { /* what is named x at k, in the switch from a on: does it have to be handed over? false: its type is not clear */
  for (int q = 0; q < ntaken_; q++) if (eq(taken_names_[q], x)) return true;
  for (int q = o; q <= k; q++) { /* case Circle c, List<int> c and x=>x+1: it is made in there */
    if (!same_word(w, q, x) || sign(w, q - 1, '.')) continue;
    if (sign(w, q - 1, 'a') && !in_words(w, q - 1, (const char *const[]){"switch", "when", "and", "or", "not", "is", "as", "in", "new", "throw", 0})) return true;
    if (strchr(">]", w->w[q - 1].k) && !pair(w, q - 2, "=>") && (pair(w, q + 1, "=>") || same_word(w, q + 1, "when"))) return true;
    if (pair(w, q + 1, "=>") && sign(w, q - 1, '(')) return true;
  }
  if (class_named(w, x) >= 0) return true;
  int d = told_before(w, a, x);
  if (d <= g->o) {
    d = 0;
    for (int q = g->open; q < a; q++) if (same_word(w, q, x) && !sign(w, q - 1, '.') && (pair(w, q + 1, "=>") || (strchr("(,", w->w[q - 1].k) && strchr(",)", w->w[q + 1].k) && (pair(w, closing(w, sign(w, q - 1, '(') ? q - 1 : q - 3 > 0 ? q - 3 : 0, w->n) + 1, "=>") || same_word(w, closing(w, sign(w, q - 1, '(') ? q - 1 : q - 3 > 0 ? q - 3 : 0, w->n) + 1, "in"))))) d = q;
    if (!d) { /* a field, a constant, a type: it is seen from there too. what stands elsewhere in the function is not clear */
      for (int q = g->open; q < a; q++) if (same_word(w, q, x) && !sign(w, q - 1, '.') && !sign(w, q + 1, '.') && !sign(w, q + 1, ':') && !member_type(w, class_around(w, a), x, false)) return false;
      return true;
    }
  }
  if (d > 2 && same_word(w, d - 2, "const")) return false;
  char *t = of_named(w, a, x);
  if (!t || *t == '(' || ntaken_ == 24) return false;
  taken_names_[ntaken_] = x;
  taken_types_[ntaken_++] = t;
  return true;
}
static bool binding_; /* a pattern may give names: ["add",var x]  {Name:var n} */
static char *bound_[12], *bound_to_[12];
static int nbound_;
static bool plain_kind(Words *w, int a) { return in_words(w, a, (const char *const[]){"string", "int", "double", "long", "bool", "char", "decimal", "float", 0}); }
static bool binds(Words *w, int a, int b, const char *of) {
  if (!binding_ || b != a + 2 || !same_word(w, a, "var") || !sign(w, a + 1, 'a') || nbound_ == 12) return false;
  bound_[nbound_] = word_at(w, a + 1);
  bound_to_[nbound_++] = fmt("%s", of);
  return true;
}
static char *with_bound(char *code, int from) { for (int k = from; k < nbound_; k++) code = named_anew(code, bound_[k], bound_to_[k]); return code; }
static char *asked_one(Words *w, int a, int b, const char *of, bool *any);
static char *asked_list(Words *w, int a, int b, const char *of) { /* args is ["add",_,..]: (args.Length>=2&&args[0]=="add") */
  char *T = guess_text(w, a, (char *)of), *size;
  if (!T) return 0;
  T = no_ask(T);
  size = fmt("%s.%s", of, T[strlen(T) - 1] == ']' || eq(T, "string") ? "Length" : "Count");
  int n = 0, rest = -1;
  for (int k = a + 1; k < b - 1; k = next_comma(w, k, b - 1) + 1) { if (pair(w, k, "..")) { if (rest >= 0 || (next_comma(w, k, b - 1) != k + 2 && !(binding_ && nbound_ < 12 && next_comma(w, k, b - 1) == k + 4 && same_word(w, k + 2, "var")))) return 0; rest = n; } else n++; }
  Buf q = {0};
  put(&q, n || rest < 0 ? fmt("%s%s%d", size, rest < 0 ? "==" : ">=", n) : "true");
  int m = 0;
  bool behind = false;
  for (int k = a + 1; k < b - 1; k = next_comma(w, k, b - 1) + 1) {
    int z = next_comma(w, k, b - 1);
    if (pair(w, k, "..")) { behind = true; if (z == k + 4) binds(w, k + 2, z, n > m ? fmt("%s[%d..^%d]", of, m, n - m) : fmt("%s[%d..]", of, m)); continue; }
    char *one = behind ? fmt("%s[%s-%d]", of, size, n - m) : fmt("%s[%d]", of, m);
    bool all = false;
    m++;
    if (binds(w, k, z, one)) continue;
    char *x = asked_one(w, k, z, one, &all);
    if (!x) return 0;
    if (!all) put(&q, fmt("&&%s", x));
  }
  return fmt("(%s)", q.p);
}
static char *asked_one(Words *w, int a, int b, const char *of, bool *any) { /* what a pattern asks of of: 0, > 3, "a" or "b", not null. 0: it is something else */
  for (int k = a, or_ = 0, and_ = 0; k <= b; k++) {
    if (k < b) { if (strchr("([{", w->w[k].k)) k = closing(w, k, b); else if (same_word(w, k, "or")) or_ = k; else if (same_word(w, k, "and")) and_ = k; continue; }
    if (!(k = or_ ? or_ : and_)) break;
    bool l = false, r = false;
    char *x = asked_one(w, a, k, of, &l), *y = asked_one(w, k + 1, b, of, &r);
    if (!x || !y || l || r) return 0;
    return fmt(same_word(w, k, "or") ? "(%s||%s)" : "(%s&&%s)", x, y);
  }
  *any = b == a + 1 && same_word(w, a, "_");
  if (*any) return "";
  if (same_word(w, a, "not")) { bool n = false; char *x = asked_one(w, a + 1, b, of, &n); return x && !n ? fmt("!(%s)", x) : 0; }
  if (sign(w, a, '(') && closing(w, a, b) == b - 1) return asked_one(w, a + 1, b - 1, of, any);
  if (sign(w, a, '[') && closing(w, a, b) == b - 1) return asked_list(w, a, b, of);
  if (strchr("<>", w->w[a].k)) return calls_in(w, a, b) ? 0 : fmt("%s%s", of, part(w, a, b));
  if (binding_ && nbound_ < 12 && b == a + 2 && plain_kind(w, a) && sign(w, a + 1, 'a')) { bound_[nbound_] = word_at(w, a + 1); bound_to_[nbound_++] = fmt("%s", of); return fmt("%s!=null", of); } /* {Text:string s} */
  if (binding_ && nbound_ < 12 && sign(w, a, '{') && b > a + 2 && closing(w, a, b) == b - 2 && sign(w, b - 1, 'a')) { bound_[nbound_] = word_at(w, b - 1); bound_to_[nbound_++] = fmt("%s", of); b--; } /* {Text:{} s} */
  if (sign(w, a, '{') && closing(w, a, b) == b - 1) { /* {Kind:1,Next:not null} */
    Buf q = {0};
    put(&q, fmt("%s!=null", of));
    for (int k = a + 1; k < b - 1; k = next_comma(w, k, b - 1) + 1) {
      int z = next_comma(w, k, b - 1), m = k;
      while (sign(w, m, 'a') && sign(w, m + 1, '.')) { m += 2; put(&q, fmt("&&%s.%s!=null", of, part(w, k, m - 1))); } /* {Name.Length:>2} */
      bool all = false;
      if (sign(w, m, 'a') && sign(w, m + 1, ':') && binds(w, m + 2, z, fmt("%s.%s", of, part(w, k, m + 1)))) continue;
      char *x = sign(w, m, 'a') && sign(w, m + 1, ':') ? asked_one(w, m + 2, z, fmt("%s.%s", of, part(w, k, m + 1)), &all) : 0;
      if (!x) return 0;
      if (!all) put(&q, fmt("&&%s", x));
    }
    return fmt("(%s)", q.p);
  }
  for (int k = a; k < b; k++) if (!strchr("a.0\"'-", w->w[k].k) || (sign(w, k, 'a') && sign(w, k + 1, 'a') && k + 1 < b)) return 0;
  if (sign(w, a, 'a') && b == a + 1 && !in_words(w, a, (const char *const[]){"true", "false", "null", 0}) && class_named(w, word_at(w, a)) >= 0) return 0; /* a type */
  return same_word(w, a, "true") ? fmt("%s", of) : same_word(w, a, "false") ? fmt("!%s", of) : fmt("%s==%s", of, part(w, a, b));
}
static char *no_shapes_asked(Words *w) { /* if(n is {V:1,Next:null}): if((n!=null&&n.V==1&&n.Next==null)) */
  for (int i = 1; i + 6 < w->n; i++) if (sign(w, i, '.') && same_word(w, i + 1, "OfType") && sign(w, i + 2, '<') && sign(w, i + 4, '>') && sign(w, i + 5, '(') && sign(w, i + 6, ')') && class_named(w, word_at(w, i + 3)) >= 0) { /* all.OfType<Adult>() */
    nhabits = 0;
    cut_words(w, i, i + 7, fmt("%s.Select(it_=>it_ as %s).Where(it_=>it_!=null)", anywhere(w, 0, w->n, "null") ? ".Where(it_=>it_!=null)" : "", word_at(w, i + 3)));
    return with_habits(w->s);
  }
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, "is") && sign(w, i + 1, 'a') && sign(w, i + 2, '{') && class_named(w, word_at(w, i + 1)) >= 0) { /* p is Child {Age:>6} kid: p is Child kid&&kid is {Age:>6} */
    int c = closing(w, i + 2, w->n), e = c + 1 + sign(w, c + 1, 'a') * !in_words(w, c + 1, (const char *const[]){"and", "or", 0});
    if (c >= w->n || in_words(w, c + 1, (const char *const[]){"and", "or", 0})) continue;
    char *T = word_at(w, i + 1), *name = e > c + 1 ? word_at(w, c + 1) : free_name(w, fmt("%c%s_", tolower((unsigned char)*T), T + 1));
    nhabits = 0;
    cut_words(w, i + 2, e, sign(w, i + 3, '}') ? fmt(" %s", name) : fmt(" %s&&%s is %s", name, name, part(w, i + 2, c + 1)));
    return with_habits(w->s);
  }
  for (int i = 1; i + 2 < w->n; i++) {
    if (!same_word(w, i, "is")) continue;
    int o = i + 1 + same_word(w, i + 1, "not"), a = value_start(w, i), c;
    if (!sign(w, o, '{') || sign(w, o + 1, '}') || a < 1 || path_end(w, a) != i - 1) continue;
    c = closing(w, o, w->n);
    if (c >= w->n || sign(w, c + 1, 'a')) continue;
    bool all = false;
    char *x = asked_one(w, o, c + 1, part(w, a, i), &all);
    if (!x) continue;
    nhabits = 0;
    cut_words(w, a, c + 1, o > i + 1 ? fmt("!%s", x) : x);
    return with_habits(w->s);
  }
  return 0;
}
static char *no_pair_switch(Words *w) { /* (i%3,i%5) switch{(0,0)=>"both",(0,_)=>"three",_=>"none"}: ((i%3)==0&&(i%5)==0?"both":(i%3)==0?"three":"none") */
  for (int i = 3; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{')) continue;
    int o = i + 1, c = closing(w, o, w->n), a = i - 1, n = 0, arms = 0;
    bool one = false; /* p switch{{X:0}=>...,_=>...} */
    for (int k = o + 1; k < c && !one; k = next_comma(w, k, c) + 1) one = sign(w, k, '{') || sign(w, k, '[');
    if (one) a = value_start(w, i);
    else if (!sign(w, i - 1, ')')) continue;
    else for (int d = 0; a > 0; a--) { if (sign(w, a, ')')) d++; if (sign(w, a, '(') && --d == 0) break; }
    if (c >= w->n || a < 1 || (!one && sign(w, a - 1, 'a') && !in_words(w, a - 1, (const char *const[]){"return", "in", 0}))) continue;
    char *of[6];
    bool well = true, last = false, bools = true;
    if (one && path_end(w, a) == i - 1) of[n++] = part(w, a, i);
    else if (one) continue;
    else for (int k = a + 1; k < i - 1; k = next_comma(w, k, i - 1) + 1) {
      if (n == 6 || calls_in(w, k, next_comma(w, k, i - 1))) { well = false; break; }
      int z = next_comma(w, k, i - 1);
      of[n++] = z == k + 1 || path_end(w, k) == z - 1 ? part(w, k, z) : fmt("(%s)", part(w, k, z));
    }
    if (!well || (!one && n < 2)) continue;
    int s = its_statement(w, a);
    if (!one && s >= 0 && !bare_place(w, s) && plain_before(w, s, a)) for (int k = a + 1; k < i - 1; k = next_comma(w, k, i - 1) + 1) { /* (flush,n>1?counts[1]:0) switch{...}: worked out in front, once */
      int z = next_comma(w, k, i - 1);
      if (find_question(w, k, z) >= z || find_question(w, k, z) < 0) continue;
      char *name = free_name(w, "second_");
      nhabits = 0;
      cut_words(w, s, s, fmt("var %s=%s;", name, part(w, k, z)));
      cut_words(w, k, z, name);
      return with_habits(w->s);
    }
    Buf b = {0};
    put(&b, "(");
    for (int k = o + 1; k < c && well && !last; arms++) {
      int e = k, when = 0;
      while (e < c && !pair(w, e, "=>")) { if (same_word(w, e, "when")) when = e; e = strchr("([{", w->w[e].k) ? closing(w, e, c) + 1 : e + 1; }
      int z = next_comma(w, e + 2, c), end = when ? when : e;
      if (e >= c) { well = false; break; }
      Buf q = {0};
      put(&q, "");
      char *more = when ? part(w, when + 1, e) : 0, *gives = part(w, e + 2, z);
      if (!(end == k + 1 && same_word(w, k, "_"))) {
        if (!one && (!sign(w, k, '(') || closing(w, k, c) != end - 1)) { well = false; break; }
        int m = 0;
        for (int p = k + !one; p < end - !one && well; m++) {
          int t = one ? end : next_comma(w, p, end - 1);
          if (m >= n) { well = false; break; }
          if (same_word(w, p, "var") && t == p + 2 && sign(w, p + 1, 'a')) { if (more) more = named_anew(more, word_at(w, p + 1), of[m]); gives = named_anew(gives, word_at(w, p + 1), of[m]); p = t + 1; bools = false; continue; }
          bool any = false;
          nbound_ = 0;
          binding_ = true;
          char *x = asked_one(w, p, t, of[m], &any);
          binding_ = false;
          gives = with_bound(gives, 0);
          if (more) more = with_bound(more, 0);
          well = x != 0;
          bools &= !any && t == p + 1 && (same_word(w, p, "true") || same_word(w, p, "false"));
          if (x && !any) put(&q, fmt("%s%s", q.p && *q.p ? "&&" : "", x));
          p = t + 1;
        }
        well &= m == n;
      } else bools = false;
      if (more) { put(&q, fmt("%s(%s)", *q.p ? "&&" : "", more)); bools = false; }
      last = !*q.p || (bools && arms == (1 << n) - 1);
      put(&b, last ? gives : fmt("%s?%s:", q.p, has_front(gives, "throw") ? "" : gives));
      well &= last || !has_front(gives, "throw");
      k = z + 1;
    }
    if (!well || !last) continue;
    put(&b, ")");
    bool bare = (same_word(w, a - 1, "return") || (sign(w, a - 1, '=') && !pair(w, a - 2, "==")) || pair(w, a - 2, "=>")) && sign(w, c + 1, ';');
    nhabits = 0;
    cut_words(w, a, c + 1, bare ? fmt(same_word(w, a - 1, "return") ? " %s" : "%s", slice(b.p, 1, (int)strlen(b.p) - 1)) : b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *switch_in_text(Words *w) { /* $"{k switch{1=>"one",_=>"many"}} left": ($""+(k switch{...})+$" left") */
  for (int i = 0; i < w->n; i++) {
    if (!sign(w, i, '"')) continue;
    char *x = word_at(w, i);
    if (x[0] != '$' || x[1] != '"' || !strstr(x, " switch")) continue;
    int size = (int)strlen(x);
    for (int k = 2; k < size; k++) {
      if (x[k] == '{' && x[k + 1] == '{') { k++; continue; }
      if (x[k] != '{') continue;
      Words in = words_of(fmt("%s", x + k));
      int c = closing(&in, 0, in.n);
      if (c >= in.n) return 0;
      int s = 1, e = c;
      while (sign(&in, s, '(') && closing(&in, s, e) == e - 1) { s++; e--; }
      if (sign(&in, e - 1, '}') && e > s + 2) {
        int o = e - 1;
        for (int d = 0; o > 0; o--) { if (sign(&in, o, '}')) d++; if (sign(&in, o, '{') && --d == 0) break; }
        if (o > 1 && same_word(&in, o - 1, "switch") && value_start(&in, o - 1) == s) {
          nhabits = 0;
          cut_words(w, i, i + 1, fmt("(%s\"+(%s)+$\"%s)", slice(x, 0, k), part(&in, s, e), x + k + in.w[c].to));
          return with_habits(w->s);
        }
      }
      k += in.w[c].from;
    }
  }
  return 0;
}
static char *no_loose_switch(Words *w) {
  char *apart = no_pair_switch(w);
  if (!apart) apart = switch_in_text(w);
  if (apart) return apart;
  Thrower f[400];
  int n = -1;
  for (int i = 2; i + 2 < w->n; i++) {
    if (!same_word(w, i, "switch") || !sign(w, i + 1, '{')) continue;
    int o = i + 1, c = closing(w, o, w->n), a = value_start(w, i);
    if (c >= w->n || a < 1 || pick_stays(w, a, c)) continue;
    if (n < 0) n = functions_of(w, f, 400);
    int g = around_it(f, n, a), np;
    if (g < 0) continue;
    char *T = pick_gives(w, o, c), **names = taken_names_, **types = taken_types_;
    if (!T) continue;
    bool well = true;
    ntaken_ = 0;
    for (int k = a; k < c && well; k++) {
      if ((sign(w, k, '+') || sign(w, k, '-')) && w->w[k + 1].k == w->w[k].k && w->w[k].to == w->w[k + 1].from) well = false;
      if (same_word(w, k, "out") || same_word(w, k, "ref")) well = false;
      char *x = word_at(w, k);
      if (sign(w, k, '"') && *x == '$') { /* $"{a}-{b}" */
        int in = 0;
        bool quoted = false, shape = false;
        for (char *s = x + 2; *s && well; s++) {
          if (*s == '"' && in) quoted = !quoted;
          if (quoted) continue;
          if (*s == '{') { in = s[1] == '{' ? (s++, in) : in + 1; shape = false; }
          if (*s == '}') in -= in > 0;
          if (*s == ':' && in == 1 && !strchr(x, '?')) shape = true;
          if (!in || shape) continue;
          if (!name_sign(*s) || isdigit((unsigned char)*s) || (s > x && (name_sign(s[-1]) || s[-1] == '.' || s[-1] == ':'))) continue;
          int len = 0;
          while (name_sign(s[len])) len++;
          well = s[len] == '(' ? !pick_inside(w, &f[g], slice(s, 0, len)) : pick_takes(w, &f[g], a, o, k, slice(s, 0, len));
          s += len - 1;
        }
        continue;
      }
      if (!sign(w, k, 'a') || (sign(w, k - 1, '.') && !sign(w, k - 2, '.')) || in_words(w, k, pick_no_)) continue;
      if (in_words(w, k, (const char *const[]){"int", "long", "double", "float", "string", "bool", "char", "byte", "object", "short", "uint", "ulong", 0}) || (sign(w, k + 1, 'a') && !in_words(w, k + 1, pick_no_))) continue; /* a type */
      if (sign(w, k + 1, '(')) { well = !pick_inside(w, &f[g], x); continue; }
      if (sign(w, k + 1, ':') || (sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>"))) continue; /* {Length:3}  new P{A=1} */
      well = pick_takes(w, &f[g], a, o, k, x);
    }
    if (!well) continue;
    np = ntaken_;
    int head = header_start(w, f[g].name);
    bool still = false;
    for (int k = head; k < f[g].name; k++) still |= same_word(w, k, "static");
    char *name = free_name(w, "Pick");
    Buf takes = {0}, gives = {0};
    put(&takes, "");
    put(&gives, "");
    for (int q = 0; q < np; q++) { put(&takes, fmt("%s%s %s", q ? "," : "", types[q], names[q])); put(&gives, fmt("%s%s", q ? "," : "", names[q])); }
    nhabits = 0;
    int end = f[g].end;
    cut_words(w, a, c + 1, fmt("%s(%s)", name, gives.p));
    cut_words(w, end, end, fmt("\n%s%s %s(%s){return %s;}\n", still ? "static " : "", T, name, takes.p, part(w, a, c + 1)));
    return with_habits(w->s);
  }
  return 0;
}
