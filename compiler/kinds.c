/* e is Num n,  e switch{Num n=>...},  case Num n: of C#. Nothing asks for a type here: every copy says for itself what it is.
     abstract class Ex{public virtual Num AsNum(){return null;}}   class Num:Ex{public override Num AsNum(){return this;}}
     if(e is Num n){...}      var n=e.AsNum();if(n!=null){...} */
typedef struct { int at, name, open, end; char *base; bool record; } Class_;
static int classes_of(Words *w, Class_ *c, int most) {
  int n = 0;
  for (int i = 0; i + 2 < w->n && n < most; i++) {
    if (!(same_word(w, i, "class") || same_word(w, i, "record")) || !sign(w, i + 1, 'a')) continue;
    int k = i + 1;
    if (same_word(w, k, "struct") || same_word(w, k, "class")) k++;
    Class_ it = {.at = i, .name = k, .open = -1, .record = same_word(w, i, "record")};
    k++;
    if (sign(w, k, '(')) k = closing(w, k, w->n) + 1;
    if (sign(w, k, ':') && sign(w, k + 1, 'a')) { it.base = word_at(w, k + 1); while (k < w->n && !strchr("{;", w->w[k].k)) k++; }
    if (sign(w, k, '{')) { it.open = k; it.end = closing(w, k, w->n) + 1; } else if (sign(w, k, ';')) it.end = k + 1; else continue;
    c[n++] = it;
  }
  return n < most ? n : 0;
}
static int class_called(Words *w, Class_ *c, int n, const char *name) { for (int k = 0; k < n; k++) if (same_word(w, c[k].name, name)) return k; return -1; }
static bool face(Words *w, const char *I) { if (I) for (int i = 1; i < w->n; i++) if (same_word(w, i, I) && same_word(w, i - 1, "interface")) return true; return false; } /* an interface of the program */
static bool faced(Words *w, const char *I) { return I && (face(w, I) || (eq(I, "IDisposable") && word_in(w, 0, w->n, "using"))); }
static int top_class(Words *w, Class_ *c, int n, int k) { for (int q = 0; q < 12; q++) { int b = c[k].base ? class_called(w, c, n, c[k].base) : -1; if (b < 0) return k; k = b; } return -1; }
static char *no_records(Words *w, Class_ *c, int n) { /* abstract record Ex;  record Num(int V):Ex;  as classes */
  bool from_one = false;
  for (int k = 0; k < n; k++) from_one |= c[k].record && c[k].base && (class_called(w, c, n, c[k].base) >= 0 || faced(w, c[k].base));
  if (!from_one) return 0;
  nhabits = 0;
  for (int k = 0; k < n; k++) {
    if (!c[k].record) continue;
    int o = c[k].name + 1;
    Buf b = {0};
    put(&b, "");
    if (sign(w, o, '(')) {
      int z = closing(w, o, w->n);
      Buf sets = {0};
      put(&sets, "");
      if (sign(w, z + 1, ':') && sign(w, z + 3, '(')) return 0; /* :Base(x) */
      for (int a = o + 1; a < z;) {
        int e = comma_between(w, a, z), t = type_end(w, a, e);
        t += sign(w, t, '?');
        if (t <= a || t + 1 != e) return 0;
        char *name = word_at(w, t), *type = part(w, a, t), *small = fmt("%c%s_", tolower((unsigned char)*name), name + 1);
        put(&b, fmt(faced(w, c[k].base) ? "public %s %s{get;set;}" : "public %s %s;", type, name));
        put(&sets, fmt("%s=%s;", name, small));
        cut_words(w, t, t + 1, small);
        a = e + 1;
      }
      put(&b, fmt("public %s(%s){%s}", word_at(w, c[k].name), "\1", sets.p));
      Buf ps = {0};
      put(&ps, "");
      for (int a = o + 1; a < z;) { int e = comma_between(w, a, z), t = type_end(w, a, e); t += sign(w, t, '?'); char *name = word_at(w, t); put(&ps, fmt("%s%s %c%s_", ps.n ? "," : "", part(w, a, t), tolower((unsigned char)*name), name + 1)); a = e + 1; }
      char *at = strchr(b.p, '\1');
      *at = 0;
      b.p = fmt("%s%s%s", b.p, ps.p, at + 1);
      while (nhabits && habits_[nhabits - 1].from >= w->w[o].from) nhabits--;
      cut_words(w, o, z + 1, "");
    }
    cut_words(w, c[k].at, c[k].name, "class ");
    if (c[k].open >= 0) cut_words(w, c[k].open, c[k].open + 1, fmt("{%s", b.p));
    else cut_words(w, c[k].end - 1, c[k].end, fmt("{%s}", b.p));
  }
  return with_habits(w->s);
}
static bool gives_none(char *T) { return T && *T && T[strlen(T) - 1] == '?'; }
static const char *asked_so(Words *w, int a, int e) { /* what w[a..e) gives may be missing: it is no Dog then, and that is no mistake. j?.AsDog() */
  if (a + 1 == e && (same_word(w, a, "this") || same_word(w, a, "it_"))) return "."; /* it_ of OfType: the missing ones are out already */
  char *T = guess(w, a, e);
  if (T && *T && T[strlen(T) - 1] == '?') return "?.";
  if (a + 1 == e && sign(w, a, 'a') && !anywhere(w, 0, w->n, "null")) return ".";
  for (int k = 1; a + 1 == e && k + 2 < a; k++) if (same_word(w, k, word_at(w, a)) && !of_it(w, k) && sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>")) { /* J x=o.Get("b"); where Get gives a J? */
    int z = find_sign(w, k, w->n, ';');
    if (z < w->n && gives_none(guess(w, k + 2, z))) return "?.";
  }
  bool told = false, missing = false; /* a program that writes J? where one may be missing means it where it writes J */
  for (int k = 1; k + 1 < w->n; k++) {
    told |= sign(w, k, '?') && (sign(w, k + 1, 'a') || sign(w, k + 1, '>')) && w->w[k].from == w->w[k - 1].to && sign(w, k - 1, 'a') && class_named(w, word_at(w, k - 1)) >= 0;
    missing |= in_words(w, k, (const char *const[]){"null", "default", "TryGetValue", "FirstOrDefault", "LastOrDefault", "SingleOrDefault", "GetValueOrDefault", 0});
  }
  return missing && !(told && T) ? "?." : ".";
}
static int arrow_member(Words *w, int i);
static char *no_kinds(Words *w) {
  static Class_ c[200];
  static Thrower f[400];
  int n = classes_of(w, c, 200), nf = functions_of(w, f, 400), nasked = 0;
  if (n < 2) return 0;
#define KIND_OF(k) (sign(w, k, 'a') ? class_called(w, c, n, word_at(w, k)) : -1)
  char *asked[60];
  bool any = false;
#define CAST_(i) (sign(w, i, '(') && sign(w, i + 1, 'a') && sign(w, i + 2, ')') && !(sign(w, i - 1, 'a') && !same_word(w, i - 1, "return")) && (sign(w, i + 3, 'a') || sign(w, i + 3, '(')) && KIND_OF(i + 1) >= 0 && c[KIND_OF(i + 1)].base && class_called(w, c, n, c[KIND_OF(i + 1)].base) >= 0)
  for (int i = 1; i + 3 < w->n && !any; i++) any = CAST_(i);
  for (int i = 1; i + 1 < w->n && !any; i++) if (same_word(w, i, "as") && KIND_OF(i + 1) >= 0 && c[KIND_OF(i + 1)].base) any = true;
  for (int i = 1; i + 1 < w->n && !any; i++) { /* is one of them asked for? */
    int k = same_word(w, i, "is") ? i + 1 + (same_word(w, i + 1, "not")) : same_word(w, i, "case") ? i + 1 : pair(w, i, "=>") ? -2 : -1;
    if (k == -2) { int a = i - 1; if (sign(w, a, 'a') && sign(w, a - 1, 'a')) a--; k = strchr("{,", w->w[a - 1].k) ? a : -1; }
    if (k > 0 && sign(w, k, 'a')) { int q = class_called(w, c, n, word_at(w, k)); any = q >= 0 && c[q].base && (class_called(w, c, n, c[q].base) >= 0 || face(w, c[q].base)); }
  }
  for (int k = 0; k < n && !any; k++) if (c[k].record && c[k].open >= 0 && sign(w, c[k].name + 1, '{') && same_word(w, c[k].at - 1, "abstract")) return no_records(w, c, n); /* abstract record Shape{...}: nobody asks, and yet it is no record of ours */
  if (!any) return 0;
  char *flat = no_records(w, c, n);
  if (flat) return flat;
  nhabits = 0;
#define ASKED(T) do { bool there = false; for (int q_ = 0; q_ < nasked; q_++) there |= eq(asked[q_], T); if (!there) { if (nasked == 60) return 0; asked[nasked++] = T; } } while (0)
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "switch")) { /* return e switch{Num n=>n.V,_=>0};   switch(e){case Num n:return n.V;default:...} */
      bool value = sign(w, i + 1, '{');
      int o = value ? i + 1 : closing(w, i + 1, w->n) + 1, z = closing(w, o, w->n), kinds = 0;
      if (z >= w->n) return 0;
      for (int k = o + 1; k < z; k++) { if (value && (k == o + 1 || sign(w, k - 1, ','))) kinds += KIND_OF(k) >= 0 && !sign(w, k + 1, '.'); if (!value && same_word(w, k, "case")) kinds += KIND_OF(k + 1) >= 0 && !sign(w, k + 2, '.'); if (strchr("([{", w->w[k].k)) k = closing(w, k, z); }
      if (!kinds) continue;
      Buf b = {0};
      put(&b, "");
      int s = value ? header_start(w, i) : i, a = s;
      bool arrow = false, back = false;
      char *to = 0;
      if (value) {
        if (!sign(w, z + 1, ';')) return 0;
        if (same_word(w, s, "return")) { a = s + 1; back = true; }
        else { for (a = s; a < i && !(pair(w, a, "=>") && sign(w, a - 1, ')')); a++) {} if (a < i) { arrow = back = true; s = a; a += 2; } else { int m = s; while (m < i && !sign(w, m, '=')) m++; if (m >= i) return 0; a = m + 1; to = part(w, s, m); int t = type_end(w, s, m); if (t > s && t + 1 == m) { if (same_word(w, s, "var")) return 0; put(&b, fmt("%s;", part(w, s, m))); to = word_at(w, t); } } }
      }
      char *of = value ? part(w, a, i) : part(w, i + 2, o - 1);
      Words of_ = words_of(fmt("%s", of));
      char *it = of;
      const char *dot = value ? asked_so(w, a, i) : asked_so(w, i + 2, o - 1);
      if (of_.n != 1) { it = free_name(w, "asked"); put(&b, fmt("var %s=%s;", it, of)); }
      bool ended = false;
      char *names[40];
      int nnames = 0, depth = 0;
      for (int k = o + 1; k < z;) {
        int m, e, q;
        char *name = 0, *when = 0;
        bool other = false;
        if (value) {
          e = next_comma(w, k, z);
          m = k;
          while (m < e && !pair(w, m, "=>")) m++;
          if (m >= e) return 0;
        } else {
          if (same_word(w, k, "default")) { m = k + 1; other = true; }
          else if (same_word(w, k, "case")) { k++; m = k; while (m < z && !sign(w, m, ':')) m++; }
          else return 0;
          if (same_word(w, m + 1, "case") || same_word(w, m + 1, "default")) return 0;
          e = m + 1;
          while (e < z && !same_word(w, e, "case") && !same_word(w, e, "default")) { if (strchr("([{", w->w[e].k)) e = closing(w, e, z); e++; }
        }
        if (ended) return 0;
        if (same_word(w, k, "_") && m == k + 1) other = true;
        q = other ? -1 : KIND_OF(k);
        if (!other && q < 0) return 0;
        if (!other && m > k + 1) { if (!sign(w, k + 1, 'a')) return 0; int after = k + 1; if (!same_word(w, k + 1, "when")) { name = word_at(w, k + 1); after++; } if (after < m) { if (!same_word(w, after, "when")) return 0; when = part(w, after + 1, m); } }
        char *does;
        if (value) { char *v = part(w, m + 2, e); does = !strncmp(v, "throw", 5) ? fmt("%s;", v) : back ? fmt("return %s;", v) : fmt("%s=%s;", to, v); }
        else {
          int stop = e;
          bool braces = sign(w, m + 1, '{') && closing(w, m + 1, w->n) == e - 1;
          int from = m + 1 + braces;
          stop -= braces;
          int last = last_statement(w, from, stop);
          if (same_word(w, last, "break") && sign(w, last + 1, ';')) stop = last; else if (last < 0 || !in_words(w, last, (const char *const[]){"return", "throw", "continue", 0})) { if (!ends_all(w, last) && !never_through(w, from, stop)) return 0; }
          for (int x = from; x < stop; x++) if (same_word(w, x, "break")) { bool in = false; for (int y = from; y < x; y++) if (in_words(w, y, (const char *const[]){"for", "foreach", "while", "switch", 0}) && sign(w, y + 1, '(') && statement_end(w, y, w->n) > x) in = true; if (!in) return 0; }
          does = part(w, from, stop);
        }
        if (other) { put(&b, does); ended = true; }
        else {
          char *T = word_at(w, c[q].name), *as = name && !eq(name, "_") ? name : free_name(w, fmt("%c%s", tolower((unsigned char)*T), T + 1));
          ASKED(T);
          bool used = !name; /* there are no blocks of their own here, so every one needs a name of its own */
          for (int u = 0; u < nnames; u++) used |= eq(names[u], as);
          int g = around_it(f, nf, i);
          if (g < 0) return 0;
          for (int x = f[g].o; x < f[g].end && !used; x++) { if (x == k) x = e; used = x < f[g].end && ((sign(w, x, 'a') && same_word(w, x, as) && !sign(w, x - 1, '.')) || (sign(w, x, '"') && w->s[w->w[x].from] == '$' && anywhere(w, x, x + 1, as))); }
          if (used) { char *old = as; for (int d = 2; ; d++) { as = fmt("%s%d", old, d); bool there = anywhere(w, 0, w->n, as); for (int u = 0; u < nnames; u++) there |= eq(names[u], as); if (!there) break; } if (name) { does = named_anew(does, old, as); if (when) when = named_anew(when, old, as); } }
            if (nnames == 40) return 0;
            names[nnames++] = as;
          put(&b, fmt("var %s=%s%sAs%s();if(%s!=null%s){%s}%s", as, it, dot, T, as, when ? fmt("&&(%s)", when) : "", does, back ? "" : "else{"));
          depth += !back;
        }
        k = value ? e + 1 : e;
      }
      if (!back && !ended) put(&b, value ? "throw new InvalidOperationException(\"no kind of it\");" : "");
      while (depth--) put(&b, "}");
      if (back && !ended) put(&b, "throw new InvalidOperationException(\"no kind of it\");");
      bool wrap = arrow || bare_place(w, s);
      cut_words(w, s, value ? z + 2 : z + 1, fmt("%s%s%s", wrap ? "{" : "", b.p, wrap ? "}" : ""));
      i = z;
      break; /* the others in the next round */
    }
    if (i + 3 < w->n && CAST_(i)) { /* ((Num)e).V: e.AsNum().V */
      int e = value_end(w, i + 3, w->n), q = KIND_OF(i + 1);
      if (e <= i + 3) return 0;
      ASKED(word_at(w, c[q].name));
      bool in = sign(w, i - 1, '(') && sign(w, e, ')') && !sign(w, i - 2, 'a');
      cut_words(w, i - in, e + in, fmt("%s.As%s()", part(w, i + 3, e), word_at(w, i + 1)));
      break;
    }
    if (same_word(w, i, "as") && KIND_OF(i + 1) >= 0) { /* a as Dog: a.AsDog() */
      int a = path_start(w, i), q = KIND_OF(i + 1);
      if (a >= i || (top_class(w, c, n, q) == q && !face(w, c[q].base))) return 0;
      ASKED(word_at(w, c[q].name));
      bool in = sign(w, a - 1, '(') && sign(w, i + 2, ')') && !sign(w, a - 2, 'a');
      cut_words(w, in ? a - 1 : a, i + 2 + in, fmt("%s%sAs%s()", part(w, a, i), asked_so(w, a, i), word_at(w, i + 1)));
      break;
    }
    if (!same_word(w, i, "is")) continue;
    bool not_ = same_word(w, i + 1, "not");
    int t = i + 1 + not_, q = KIND_OF(t);
    if (q < 0 || (top_class(w, c, n, q) == q && !face(w, c[q].base))) continue;
    int a = path_start(w, i), s = its_statement(w, i);
    char *T = word_at(w, c[q].name);
    if (a >= i) return 0;
    if (!sign(w, t + 1, 'a') || in_words(w, t + 1, (const char *const[]){"and", "or", 0})) { /* e is Num: e.AsNum()!=null */
      if (sign(w, t + 1, 'a')) return 0;
      ASKED(T);
      cut_words(w, i, t + 1, fmt("%sAs%s()%s=null", asked_so(w, a, i), T, not_ ? "=" : "!"));
      if (w->w[i - 1].to < w->w[i].from) { habits_[nhabits - 1].from = w->w[i - 1].to; }
      break;
    }
    /* if(e is Num n){...}: var n=e.AsNum();if(n!=null){...} */
    char *name = word_at(w, t + 1);
    if (s < 0) { /* string Said(Thing v)=>v is Num n?..:..; its one value is returned */
      int m = arrow_member(w, i), e = m < 0 ? w->n : find_sign(w, m, w->n, ';');
      if (e >= w->n || e < i) return 0;
      nhabits = 0;
      cut_words(w, m, m + 2, arrow_opens(w, m));
      cut_words(w, e, e + 1, ";}");
      return with_habits(w->s);
    }
    int g = around_it(f, nf, i);
    if (g < 0) return 0;
    int others = 0; /* the same name for another one in the function */
    for (int k = f[g].open; k < f[g].end; k++) if (k != t + 1 && same_word(w, k, name) && sign(w, k - 1, 'a') && !in_words(w, k - 1, (const char *const[]){"return", "in", "and", "or", "not", "case", "is", "throw", 0})) others++;
    char *now = name;
    if (others) { for (int d = 2; ; d++) { now = fmt("%s%d", name, d); if (!anywhere(w, f[g].o, f[g].end, now)) break; } }
    bool quiet = plain_path(w, a, i) && !in_words(w, s, (const char *const[]){"for", "foreach", "while", "do", "switch", "lock", "using", 0}); /* var h=x.Alias??(x.E is ColE c?c.Name:x.Text); */
    for (int k = s; k < a && quiet; k++) quiet = !(sign(w, k, '(') && (sign(w, k - 1, 'a') || sign(w, k - 1, '>'))) && !pair(w, k, "++") && !pair(w, k, "--") && !pair(w, k, "=>") && !sign(w, k, '{');
    if (!same_word(w, s, "if") && !same_word(w, s, "return") && !(others == 0 && (quiet || plain_before(w, s, a)))) return 0;
    if (same_word(w, s, "while")) return 0;
    char *of = part(w, a, i);
    int from = a;
    bool simple = true; /* what stands in front of it in the condition must not decide whether e is there */
    for (int k = s; k < a; k++) if (pair(w, k, "&&") || pair(w, k, "||") || sign(w, k, '?')) simple = false;
    for (int k = a; k < i; k++) if (sign(w, k, '(') && !simple) return 0;
    char *safe = simple ? fmt("var %s=%s%sAs%s();", now, of, asked_so(w, a, i), T) : 0;
    if (!simple) { /* a!=null&&a.L is Num n: the path in front of the last . can be null */
      Words p = words_of(fmt("%s", of));
      if (p.n == 1) safe = fmt("var %s=%s%sAs%s();", now, of, asked_so(w, a, i), T);
      else {
        Buf t_ = {0};
        put(&t_, fmt("%s %s=null;if(", T, now));
        for (int k = 1; k < p.n; k++) if (sign(&p, k, '.') || sign(&p, k, '[')) { if (sign(&p, k, '[')) return 0; put(&t_, fmt("%s!=null&&", part(&p, 0, k))); }
        put(&t_, fmt("%s!=null){%s=%s.As%s();}", of, now, of, T));
        safe = t_.p;
      }
    }
    bool els = s > 0 && same_word(w, s - 1, "else"), wrap = els || bare_place(w, s);
    int e = statement_end(w, s, w->n);
    if (e <= s) return 0;
    if (same_word(w, s, "if")) while (same_word(w, e, "else")) { int x = statement_end(w, e + 1, w->n); if (x <= e) return 0; e = x; }
    if (not_ && wrap) return 0;
    ASKED(T);
    cut_words(w, s, s, fmt("%s%s", wrap ? "{" : "", safe));
    cut_words(w, from, t + 2, fmt("%s%s=null", now, not_ ? "=" : "!"));
    if (wrap) cut_words(w, e, e, "}");
    if (now != name) { /* how far does it go? to the end of the statement, or of the block with is not */
      int stop = e;
      if (not_) { int d = 0; for (stop = s; stop < w->n; stop++) { if (sign(w, stop, '{')) d++; if (sign(w, stop, '}') && d-- == 0) break; } }
      for (int k = t + 2; k < stop; k++) {
        if (same_word(w, k, name) && !sign(w, k - 1, '.')) cut_words(w, k, k + 1, now);
        if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && anywhere(w, k, k + 1, name)) cut_words(w, k, k + 1, named_anew(word_at(w, k), name, now));
      }
    }
    break;
  }
  if (!nhabits) return 0;
  /* each of them says what it is */
  for (int q = 0; q < nasked; q++) {
    int k = class_called(w, c, n, asked[q]), r = k < 0 ? -1 : top_class(w, c, n, k);
    char *fn = fmt("As%s", asked[q]);
    bool there = false;
    for (int m = 0; m < nf; m++) there |= same_word(w, f[m].name, fn);
    if (r < 0 || (r == k && !face(w, c[r].base))) return 0;
    if (there) continue;
    if (c[r].open < 0 || c[k].open < 0) return 0;
    if (c[r].base) for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i - 1, "interface") && same_word(w, i, c[r].base)) { /* IA x=...; x is B, where B:A and A:IA */
      int o = find_sign(w, i, w->n, '{'), used = r == k;
      for (int m = 1; m + 1 < w->n; m++) used += m != i && same_word(w, m, c[r].base) && !strchr(":,", w->w[m - 1].k);
      if (!used || o >= w->n) break;
      cut_words(w, o + 1, o + 1, fmt("%s %s();", asked[q], fn));
      for (int m = 0; m < n; m++) if (m != r && c[m].base && eq(c[m].base, c[r].base)) { if (c[m].open < 0) return 0; cut_words(w, c[m].open + 1, c[m].open + 1, fmt("public %s %s(){return null;}", asked[q], fn)); }
      break;
    }
    if (r == k) { cut_words(w, c[k].open + 1, c[k].open + 1, fmt("public virtual %s %s(){return this;}", asked[q], fn)); continue; }
    cut_words(w, c[r].open + 1, c[r].open + 1, fmt("public virtual %s %s(){return null;}", asked[q], fn));
    cut_words(w, c[k].open + 1, c[k].open + 1, fmt("public override %s %s(){return this;}", asked[q], fn));
  }
  return with_habits(w->s);
}
