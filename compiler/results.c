/* throw of C# that is caught in the middle of the program. What throws gives a Result, and who calls it hands the Err on, as the exception would have gone:
     static int Half(int n){if(n%2!=0)throw new Odd(n);return n/2;}   static Result<int,Odd> Half(int n){if(n%2!=0)return Err(new Odd(n));return Ok(n/2);}
     static int Sum(int a,int b){return Half(a)+Half(b);}             static Result<int,Odd> Sum(int a,int b){return Ok((try Half(a))+(try Half(b)));}
     try{x=Sum(1,2);}catch(Odd e){...}                                match(Attempt()){Ok(done){x=done;}Err(e){...}}
   where Attempt is what stood in the try, a function of its own that gets the variables it needs.
   Whatever is not clear stays, and the check says what to write */
typedef struct { int name, o, c, type, open, end; bool maker, gives; } Thrower;
static bool any_function(Words *w, int i, Thrower *f) { /* also a method, and a constructor: type is name then */
  static const char *const with[] = {"public", "private", "internal", "protected", "static", "override", "virtual", "sealed", 0};
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || in_words(w, i, calls_no_) || sign(w, i - 1, '.') || same_word(w, i - 1, "new")) return false;
  *f = (Thrower){.name = i, .o = i + 1, .c = closing(w, i + 1, w->n)};
  if (f->c + 1 >= w->n) return false;
  f->open = f->c + 1;
  if (sign(w, f->open, ':') && (same_word(w, f->open + 1, "base") || same_word(w, f->open + 1, "this")) && sign(w, f->open + 2, '(')) f->open = closing(w, f->open + 2, w->n) + 1;
  if (!(sign(w, f->open, '{') || pair(w, f->open, "=>"))) return false;
  f->type = header_start(w, i);
  for (int k = f->type; k < i; k++) if (in_words(w, k, (const char *const[]){"record", "class", "struct", "interface", 0})) return false; /* record Pair(int A,int B){...} */
  bool said = false;
  while (in_words(w, f->type, with)) { f->type++; said = true; }
  int t = type_end(w, f->type, w->n);
  if (sign(w, f->type, '(') && said) { t = closing(w, f->type, w->n) + 1; if (next_comma(w, f->type + 1, t - 1) >= t - 1) return false; } /* static (int A,int B) F() */
  if (t == f->type && sign(w, t, 'a') && sign(w, t + 1, '<')) t = whole_type(w, t, w->n); /* IEnumerable<(int R,int C)> All() */
  if (t > f->type) t += sign(w, t, '?');
  if (t != i && !(f->type == i && said)) return false;
  f->end = sign(w, f->open, '{') ? closing(w, f->open, w->n) + 1 : find_sign(w, f->open, w->n, ';') + 1;
  return f->end <= w->n;
}
static int functions_of(Words *w, Thrower *f, int most) { int n = 0; for (int i = 1; i + 2 < w->n && n < most; i++) if (any_function(w, i, &f[n])) n++; return n < most ? n : 0; }
static int around_it(Thrower *f, int n, int at) { int in = -1; for (int k = 0; k < n; k++) if (at > f[k].open && at < f[k].end && (in < 0 || f[k].open > f[in].open)) in = k; return in; }
static bool behind_type(Words *w, int k) { /* List<int> xs, and not a>b */
  int a = k - 1;
  for (int d = 0; a > 0; a--) { if (sign(w, a, '>')) d++; else if (sign(w, a, '<')) { if (--d == 0) break; } else if (strchr("(){};=", w->w[a].k)) return false; }
  while (a > 1 && sign(w, a - 2, '.')) a -= 2;
  return a > 0 && sign(w, a - 1, 'a') && type_end(w, a - 1, w->n) == k;
}
static bool one_of_several(Words *w, int k, int g) { /* the b of int a=1,b; and of var (a,b)=... */
  int b = k, d = 0;
  if (!sign(w, k - 1, ',') && !sign(w, k - 1, '(')) return false;
  for (; b > g + 1 && !strchr("{};", w->w[b - 1].k); b--) {
    if (sign(w, b - 1, ')')) d++;
    if (sign(w, b - 1, '(') && --d < 0) return same_word(w, b - 2, "var");
  }
  int e = type_end(w, b, w->n);
  if (!sign(w, k - 1, ',') || e <= b || e >= k || !sign(w, e, 'a') || !strchr("=,", w->w[e + 1].k)) return false;
  while (e < k) e = next_comma(w, e, k + 1) + 1;
  return e == k;
}
static char *type_known(Words *w, int name, int g) { /* the type of the variable that is declared at name */
  int a = name - 1;
  while (a > g && !strchr("(,;{}:", w->w[a].k)) { if (sign(w, a, '>')) { int d = 0; for (; a > g; a--) { if (sign(w, a, '>')) d++; if (sign(w, a, '<') && --d == 0) break; } } a--; }
  a++;
  if (same_word(w, a, "out")) a++;
  if (sign(w, name - 1, ',') && name > g + 1) { /* int max=0,cur=0; */
    int b = name;
    if (!one_of_several(w, name, g)) goto other;
    while (b > g + 1 && !strchr("{};", w->w[b - 1].k)) b--;
    int e = type_end(w, b, w->n);
    return e > b && e < name && sign(w, e, 'a') && strchr("=,", w->w[e + 1].k) ? part(w, b, e) : 0;
  }
  other:
  if (a >= name || type_end(w, a, w->n) != name) return 0;
  if (!same_word(w, a, "var")) return part(w, a, name);
  if (sign(w, name + 1, '=')) {
    int v = name + 2;
    if (same_word(w, v, "new") && sign(w, v + 1, '[') && sign(w, v + 2, ']') && sign(w, v + 3, '{') && sign(w, v + 5, ',')) return sign(w, v + 4, '"') ? "string[]" : sign(w, v + 4, '0') && !strpbrk(word_at(w, v + 4), ".eEfFdDmMlLuUxX") ? "int[]" : 0;
    if (same_word(w, v, "new") && sign(w, v + 1, 'a') && sign(w, v + 2, '[')) { /* new char[h,w]: char[,] */
      Buf t = {0};
      int c = closing(w, v + 2, w->n);
      put(&t, fmt("%s[", word_at(w, v + 1)));
      for (int k = next_comma(w, v + 3, c); k < c; k = next_comma(w, k + 1, c)) put(&t, ",");
      put(&t, "]");
      for (; sign(w, c + 1, '[') && sign(w, c + 2, ']'); c += 2) put(&t, "[]");
      return strchr("{;", w->w[c + 1].k) ? t.p : 0;
    }
    if (same_word(w, v, "new")) { /* and not new R("abc").ReadAll() */
      int e = type_end(w, v + 1, w->n);
      if (e <= v + 1 || !strchr("({", w->w[e].k)) return 0;
      int z = closing(w, e, w->n) + 1;
      return sign(w, z, '.') || pair(w, z, "?.") || sign(w, z, '[') ? 0 : part(w, v + 1, e);
    }
    if (sign(w, v + 1, ';')) return sign(w, v, '"') ? "string" : sign(w, v, '0') && !strpbrk(word_at(w, v), ".eEfFdDmMlLuUxX") ? "int" : same_word(w, v, "true") || same_word(w, v, "false") ? "bool" : 0;
  }
  return 0;
}
static int declared_near(Words *w, Thrower *g, int before, const char *name) { /* where the variable is declared that is seen at before. -1: it is none of the function */
  int at = -1;
  for (int k = g->o + 1; k < before; k++) {
    if (k > g->c && k < g->open) { k = g->open; continue; }
    if (sign(w, k, '{') && closing(w, k, w->n) < before) { k = closing(w, k, w->n); continue; }
    if (in_words(w, k, (const char *const[]){"for", "foreach", "catch", "using", 0}) && sign(w, k + 1, '(')) { int c = closing(w, k + 1, w->n), e = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : find_sign(w, c, w->n, ';'); if (e < before) { k = e; continue; } }
    if (!same_word(w, k, name) || !strchr("=;,)", w->w[k + 1].k) == !same_word(w, k + 1, "in")) continue;
    if (sign(w, k - 1, 'a') ? !in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "out", "ref", "else", "case", "new", "throw", 0}) : (sign(w, k - 1, '>') && behind_type(w, k)) || (sign(w, k - 1, ']') && sign(w, k - 2, '[')) || one_of_several(w, k, g->o)) at = k;
  }
  return at;
}
static int header_word(Words *w, int open) { /* the for of for(...){ */
  int d = 0;
  for (int k = open - 1; k > 0; k--) { if (sign(w, k, ')')) d++; if (sign(w, k, '(') && --d == 0) return k - 1; }
  return 0;
}
static int last_statement(Words *w, int from, int end) { /* in {...}: from is behind the {, end is the } */
  int last = -1;
  for (int k = from; k < end;) { last = k; int e = same_word(w, k, "switch") || same_word(w, k, "do") || same_word(w, k, "try") ? 0 : statement_end(w, k, end); if (e == 0) { while (k < end && !sign(w, k, '{')) k++; e = closing(w, k, end) + 1; while (same_word(w, e, "catch") || same_word(w, e, "while") || same_word(w, e, "finally")) { while (e < end && !strchr("{;", w->w[e].k)) e++; e = sign(w, e, '{') ? closing(w, e, end) + 1 : e + 1; } } if (e <= k) return -1; k = e; }
  return last;
}
static char *type_said(Words *w, Thrower *f, int n, int d, int g);
static bool throws_none(Words *w, int from, int to) { /* nothing in it can throw */
  for (int i = from; i < to; i++) {
    if (sign(w, i, '(') && ((sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"if", "return", "while", "switch", "for", "and", "or", "not", 0})) || strchr(">)]", w->w[i - 1].k))) return false;
    if (strchr("[/%", w->w[i].k) || in_words(w, i, (const char *const[]){"throw", "foreach", "new", 0})) return false;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') return false;
  }
  return true;
}
static bool leaves_try(Words *w, int i, int from, int z) { /* the break or continue at i goes out of from..z */
  for (int m = from; m < i; m++) if (in_words(w, m, (const char *const[]){"while", "for", "foreach", "switch", "do", 0}) && (sign(w, m + 1, '(') || same_word(w, m, "do"))) {
    int e = same_word(w, m, "do") ? closing(w, m + 1, z) : statement_end(w, m, z);
    if (e > i && !(same_word(w, i, "continue") && same_word(w, m, "switch"))) return false;
  }
  return true;
}
static char *kept_through(Words *w, int t, int z, int h, const char *name, const char *type, bool bare, bool out) { /* int n=0;try{n++;F();}catch(X e){Print(n);}: what n was when F has thrown is in an object */
  int q = 1;
  while (anywhere(w, 0, w->n, fmt("AttemptKept%d", q))) q++;
  char *K = fmt("AttemptKept%d", q), *v = free_name(w, "kept_"), *N = fmt("%c%s", toupper((unsigned char)*name), name + 1), *back = fmt("%s=%s.%s;", name, v, N), *body = part(w, t + 2, z);
  if (!isalpha((unsigned char)*name)) return 0;
  Words y = words_of(fmt("%s", body));
  bool gone = false;
  nhabits = 0;
  for (int k = 0; k < y.n; k++) {
    if (same_word(&y, k, name) && (sign(&y, k + 1, ':') || (sign(&y, k - 1, 'a') && !in_words(&y, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "case", "await", "throw", "else", "when", "out", "ref", "do", 0}))) && !sign(&y, k - 1, '?')) return 0;
    if (pair(&y, k, "=>") && word_in(&y, k, y.n, "return") && sign(&y, k + 2, '{')) return 0;
    bool goes = in_words(&y, k, (const char *const[]){"break", "continue", 0}) && leaves_try(&y, k, 0, y.n);
    if (!goes && !(out && same_word(&y, k, "return"))) continue;
    int e = find_sign(&y, k, y.n, ';');
    if (e >= y.n) return 0;
    cut_words(&y, k, e + 1, fmt("{%s%s}", back, part(&y, k, e + 1)));
    gone = true;
    k = e;
  }
  if (gone) body = with_habits(y.s);
  /* the old name stays in what puts it back */
  char *mark = "Kept_Back_Here_", *now = fmt("%s", body);
  if (gone) { Buf b = {0}; put(&b, ""); for (char *at = now, *it; ; at = it + strlen(back)) { it = strstr(at, back); put(&b, it ? slice(at, 0, (int)(it - at)) : at); if (!it) break; put(&b, mark); } now = b.p; }
  now = named_anew(now, name, fmt("%s.%s", v, N));
  if (gone) { Buf b = {0}; put(&b, ""); for (char *at = now, *it; ; at = it + strlen(mark)) { it = strstr(at, mark); put(&b, it ? slice(at, 0, (int)(it - at)) : at); if (!it) break; put(&b, back); } now = b.p; }
  int last = last_statement(w, t + 2, z), top = 0;
  bool ends = last >= 0 && (in_words(w, last, (const char *const[]){"return", "throw", "break", "continue", 0}) || always_leaves(w, t + 2, z));
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  nhabits = 0;
  cut_words(w, top, top, fmt("class %s{public %s %s;}\n", K, type, N));
  cut_words(w, t, t, fmt("%svar %s=new %s();%s", bare_place(w, t) ? "{" : "", v, K, bare ? "" : fmt("%s.%s=%s;", v, N, name)));
  cut_words(w, t + 2, z, fmt("%s%s", now, ends ? "" : back));
  cut_words(w, h + 1, h + 1, back);
  if (bare_place(w, t)) { int e = closing(w, h, w->n) + 1; cut_words(w, e, e, "}"); }
  return with_habits(w->s);
}
static bool safe_there(Words *w, int i, int from, int z) { /* x=F(); at i: nothing is thrown behind it, so nobody sees an x that is only half of the work */
  int s = i;
  while (s > from && !strchr("{};", w->w[s - 1].k)) s--;
  int e = find_sign(w, i, z, ';') + 1;
  if (!throws_none(w, s, i) || e > z) return false;
  for (int k = from; k < s; k++) if (in_words(w, k, (const char *const[]){"for", "foreach", "while", "do", 0})) { int b = same_word(w, k, "do") ? find_sign(w, closing(w, k + 1, z), z, ';') : statement_end(w, k, z); if (b > i && !throws_none(w, k + 1, b)) return false; } /* it goes round once more, and then it throws */
  if (throws_none(w, e, z)) return !anywhere(w, e, z, "while") && !anywhere(w, e, z, "for");
  while (e < z && !same_word(w, e, "return") && sign(w, e, 'a') && sign(w, e + 1, '=')) { int q = find_sign(w, e, z, ';') + 1; if (!throws_none(w, e, q)) return false; e = q; }
  if ((same_word(w, e, "break") || same_word(w, e, "continue")) && leaves_try(w, e, from, z)) return true;
  return same_word(w, e, "return") && throws_none(w, e, find_sign(w, e, z, ';'));
}
static bool first_is_set(Words *w, int h, int he, const char *name) { /* catch{x=0;...}: what x had before does not count */
  for (int i = h + 1, d = 0; i < he; i++) {
    if (sign(w, i, '{')) d++;
    if (sign(w, i, '}')) d--;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && anywhere(w, i, i + 1, name)) return false;
    if (!same_word(w, i, name) || of_it(w, i)) continue;
    return !d && sign(w, i + 1, '=') && !pair(w, i + 1, "==") && strchr("{};", w->w[i - 1].k) && !anywhere(w, i + 1, find_sign(w, i, he, ';'), name);
  }
  return false;
}
static bool handed_back(Words *w, Thrower *g, int d) { /* out int n, ref int n: who called sees it */
  if (d <= g->o || d >= g->c) return false;
  for (int k = d - 1; k > g->o; k--) { if (in_words(w, k, (const char *const[]){"out", "ref", 0})) return true; if (sign(w, k, ',') && !sign(w, k + 1, '<') && k + 1 < d && find_sign(w, k, d, '>') >= d) break; }
  return false;
}
static bool thrown_again(Words *w, int i, const char *X) { /* throw e; of a catch(X e) or, by now, an Err(e) */
  if (!sign(w, i + 1, 'a') || !sign(w, i + 2, ';')) return false;
  for (int k = i - 1; k > 1; k--) if (same_word(w, k, word_at(w, i + 1)) && (same_word(w, k - 1, X) || (sign(w, k - 1, '(') && same_word(w, k - 2, "Err")))) return true;
  return false;
}
static char *attempts(Words *w, const char *X, bool *bad) { /* one try{...}catch(X e){...}: its own function. 0: there is none */
  Thrower f[256];
  int n = functions_of(w, f, 256);
  *bad = true;
  for (int t = 0; t + 1 < w->n; t++) {
    if (!same_word(w, t, "try") || !sign(w, t + 1, '{')) continue;
    int z = closing(w, t + 1, w->n), k = z + 1, h = 0, he = 0, count = 0;
    bool mine = false;
    char *e_ = 0;
    while (same_word(w, k, "catch")) {
      int o = k + 1;
      count++;
      if (sign(w, o, '(')) {
        if (same_word(w, o + 1, X)) { mine = true; if (sign(w, o + 2, 'a')) e_ = word_at(w, o + 2); }
        o = closing(w, o, w->n) + 1;
      }
      if (!sign(w, o, '{')) return 0;
      h = o;
      he = closing(w, o, w->n);
      k = he + 1;
    }
    if (!mine) continue;
    bool inner = false; /* the one in it first */
    for (int m = t + 2; m < z && !inner; m++) if (same_word(w, m, "try") && sign(w, m + 1, '{')) { int c = closing(w, m + 1, z); inner = same_word(w, c + 1, "catch") && sign(w, c + 2, '(') && same_word(w, c + 3, X); }
    if (inner) continue;
    if (count != 1 || he >= w->n) return 0;
    if (same_word(w, k, "finally")) { /* nothing goes past it: the statements behind it */
      if (!sign(w, k + 1, '{')) return 0;
      for (int m = t; m < he; m++) if (in_words(w, m, (const char *const[]){"return", "break", "continue", "goto", 0}) || (m > z && same_word(w, m, "throw")) || (m > h && ends_all(w, m))) return 0;
      int f1 = closing(w, k + 1, w->n);
      if (f1 >= w->n || bare_place(w, t)) return 0;
      nhabits = 0;
      cut_words(w, k, k + 2, "");
      cut_words(w, f1, f1 + 1, "");
      *bad = false;
      return with_habits(w->s);
    }
    int g = around_it(f, n, t);
    if (g < 0 || f[g].type == f[g].name || !sign(w, f[g].open, '{')) return 0;
    if (word_in(w, h, he, "throw") && same_word(w, last_statement(w, h + 1, he), "throw") && sign(w, last_statement(w, h + 1, he) + 1, ';')) return 0;
    /* what is in it */
    char *params[24], *types[24], *sets[8], *settypes[8];
    int np = 0, ns = 0, from = t + 2, last = last_statement(w, from, z), hl = last_statement(w, h + 1, he);
    bool returns = false, leaves_ = hl > 0 && (in_words(w, hl, (const char *const[]){"return", "continue", "break", "throw", 0}) || ends_all(w, hl));
    if (last < 0) return 0;
    Buf body = {0};
    put(&body, "");
    char *name = 0;
    for (int q = 1; !name; q++) { char *it = q > 1 ? fmt("Attempt%d", q) : "Attempt"; if (!anywhere(w, 0, w->n, it)) name = it; }
    int copied = from, loop_ = 0; /* where the loop begins that catch{continue;} goes on with */
    if (leaves_ && in_words(w, hl, (const char *const[]){"continue", "break", 0})) for (int m = t - 1, deep = 0; m > f[g].open; m--) {
      if (sign(w, m, '}')) deep++;
      if (!sign(w, m, '{') || deep-- > 0) continue;
      deep = 0;
      if (in_words(w, header_word(w, m), (const char *const[]){"for", "foreach", "while", "do", 0}) || (same_word(w, header_word(w, m), "switch") && same_word(w, hl, "break"))) { loop_ = m; break; }
    }
    bool ways = false, way_[4] = {0}; /* try{if(a)return 1;b=2;}catch...: what comes back says which way it went: 0 to the end, 1 return, 2 break, 3 continue */
    int np0 = np;
  by_ways:
    np = np0;
    if (ways) { body = (Buf){0}; put(&body, ""); ns = 0; returns = false; copied = from; }
    char *outs_[8], *outtypes[8]; /* try{n=5;return true;} of out int n: both go back */
    int nouts = 0;
    bool gone = false, sent = false;
    for (int i = from; i < z; i++) {
      if (same_word(w, i, "return")) sent = true;
      if (!sign(w, i, 'a') || of_it(w, i) || !given_there(w, i)) continue;
      int d = declared_near(w, &f[g], t, word_at(w, i));
      if (d < 0 || !handed_back(w, &f[g], d)) continue;
      bool known = false;
      for (int k = 0; k < nouts; k++) known |= eq(outs_[k], word_at(w, i));
      if (known) continue;
      if (nouts == 8 || !(outtypes[nouts] = type_said(w, f, n, d, f[g].o))) return 0;
      outs_[nouts++] = word_at(w, i);
    }
    if (!sent) nouts = 0;
    for (int i = from; i < z; i++) {
      if (same_word(w, i, "return")) {
        returns = true;
        if (ways) {
          int e = find_sign(w, i, z, ';');
          bool void_ = same_word(w, f[g].type, "void");
          if (e >= z || (e == i + 1) != void_) return 0;
          put(&body, part(w, copied, i));
          put(&body, void_ ? fmt(" return new %sResult(1@SETS@);", name) : fmt(" return new %sResult(1,%s@SETS@);", name, part(w, i + 1, e)));
          way_[1] = true;
          copied = e + 1;
        } else if (nouts) {
          int e = find_sign(w, i, z, ';');
          if (e >= z || e == i + 1) return 0;
          put(&body, part(w, copied, i));
          put(&body, fmt(" return new %sResult(%s", name, part(w, i + 1, e)));
          for (int k = 0; k < nouts; k++) put(&body, fmt(",%s", outs_[k]));
          put(&body, ");");
          copied = e + 1;
        }
      }
      if (same_word(w, i, "break") || same_word(w, i, "continue")) { /* out of the try, or only out of a loop in it? */
        bool inside = false;
        for (int m = from; m < i; m++) if (in_words(w, m, (const char *const[]){"while", "for", "foreach", "switch", 0}) && sign(w, m + 1, '(')) { int b = closing(w, m + 1, z) + 1; if (b <= i && statement_end(w, m, z) > i && !(same_word(w, i, "continue") && same_word(w, m, "switch"))) inside = true; if (same_word(w, m, "switch") && same_word(w, i, "break") && closing(w, b, z) > i) inside = true; }
        if (!inside && ways) {
          int way = same_word(w, i, "break") ? 2 : 3;
          char *none = same_word(w, f[g].type, "void") ? "" : default_of(w, part(w, f[g].type, f[g].name));
          if (!none) return 0;
          put(&body, part(w, copied, i));
          put(&body, fmt(" return new %sResult(%d%s%s@SETS@)", name, way, *none ? "," : "", none));
          way_[way] = true;
          copied = i + 1;
        } else if (!inside) {
          int b = he + 1, loop = t - 1; /* continue; where the try is the last thing in the loop: the end of the try */
          if (!same_word(w, i, "continue") || !sign(w, b, '}') || !sign(w, loop = opening(w, b), '{') || !sign(w, loop - 1, ')') || !in_words(w, header_word(w, loop), (const char *const[]){"for", "foreach", "while", 0})) { ways = true; goto by_ways; }
          put(&body, part(w, copied, i));
          put(&body, " return true");
          gone = true;
          copied = i + 1;
        }
      }
      if (pair(w, i, "=>") && sign(w, i + 2, '{')) return 0;
      if (same_word(w, i, "this") && anywhere(w, f[g].type - 2 < 0 ? 0 : header_start(w, f[g].name), f[g].name, "static")) return 0;
      char *names[16];
      int nn = 0;
      if (sign(w, i, 'a') && !of_it(w, i)) names[nn++] = word_at(w, i);
      if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* the names between its { } */
        char *x = word_at(w, i);
        for (int in = 0, p = 2; x[p]; p++) {
          if (x[p] == '{') in++;
          if (x[p] == '}') in--;
          if (in > 0 && name_sign(x[p]) && !isdigit((unsigned char)x[p]) && !name_sign(x[p - 1]) && x[p - 1] != '.') { int q = p; while (name_sign(x[q])) q++; if (nn < 16) names[nn++] = slice(x, p, q); p = q - 1; }
        }
      }
      for (int q = 0; q < nn; q++) {
        int d = declared_near(w, &f[g], t, names[q]);
        if (d < 0) continue;
        bool set = sign(w, i, 'a') && given_there(w, i), known = false;
        char *type = type_said(w, f, n, d, f[g].o);
        if (!type && (!(type = guess_text(w, t, names[q])) || *type == 40)) return 0; /* var line=lines[i]; */
        if (set) {
          bool seen = !leaves_ || handed_back(w, &f[g], d) || d < loop_;
          if ((seen || anywhere(w, h, he, names[q])) && !safe_there(w, i, from, z) && !first_is_set(w, h, he, names[q]) && !(i >= last && same_word(w, last, names[q]) && !handed_back(w, &f[g], d) && !sent)) { /* what it had when it was thrown is seen behind it */
            bool bare = sign(w, d + 1, ';');
            for (int m = d + 2; m < t && bare; m++) bare = !anywhere(w, m, m + 1, names[q]);
            char *now = kept_through(w, t, z, h, names[q], type, bare, handed_back(w, &f[g], d));
            if (now) *bad = false;
            return now;
          }
          for (int s = 0; s < ns; s++) known |= eq(sets[s], names[q]);
          if (!known) {
            if (ns == 8) return 0;
            sets[ns] = names[q];
            settypes[ns++] = type;
            if (sign(w, d + 1, ';')) { bool first = false; for (int m = from; m <= i && !first; m++) if (anywhere(w, m, m + 1, names[q])) { if (m != i || !sign(w, i + 1, '=')) return 0; first = true; } }
          }
        }
        known = false;
        for (int s = 0; s < np; s++) known |= eq(params[s], names[q]);
        if (known) continue;
        if (np == 24) return 0;
        params[np] = names[q];
        types[np++] = type;
      }
    }
    if (!ways && ((gone && (returns || ns)) || (returns && !in_words(w, last, (const char *const[]){"return", "throw", 0})) || (returns && (same_word(w, f[g].type, "void") || (ns && !leaves_))))) { ways = true; gone = false; goto by_ways; }
    if (ways && nouts) return 0;
    put(&body, part(w, copied, z));
    char *done = free_name(w, "done"), *type = "bool", *gives = "return true;", *ok = "";
    Buf before = {0};
    put(&before, "");
    if (ways) {
      bool void_ = same_word(w, f[g].type, "void");
      char *T = part(w, f[g].type, f[g].name), *none = void_ ? "" : default_of(w, T);
      Buf rec = {0}, back = {0}, sets_ = {0}, all = {0};
      if (!none) return 0;
      put(&rec, void_ ? "int Way" : fmt("int Way,%s Gave", T)); put(&back, ""); put(&sets_, ""); put(&all, "");
      for (int s = 0; s < ns; s++) {
        char *up = fmt("%c%s", toupper((unsigned char)*sets[s]), sets[s] + 1);
        put(&rec, fmt(",%s %s", settypes[s], up));
        put(&sets_, fmt(",%s", sets[s]));
        put(&back, fmt("%s=%s.%s;", sets[s], done, up));
      }
      bool ends_ = always_leaves(w, from, z) || (!void_ && he + 1 == f[g].end - 1); /* nothing comes behind it */
      if (ends_ && way_[1] && !way_[2] && !way_[3] && !void_) put(&back, fmt("return %s.Gave;", done));
      else if (way_[1]) put(&back, void_ ? fmt("if(%s.Way==1){return;}", done) : fmt("if(%s.Way==1){return %s.Gave;}", done, done));
      if (way_[2]) put(&back, fmt("if(%s.Way==2){break;}", done));
      if (way_[3]) put(&back, fmt("if(%s.Way==3){continue;}", done));
      for (char *at = body.p, *it; ; at = it + 6) { it = strstr(at, "@SETS@"); put(&all, it ? slice(at, 0, (int)(it - at)) : at); if (!it) break; put(&all, sets_.p); }
      body = all;
      type = fmt("%sResult", name);
      put(&before, fmt("record %s(%s);\n", type, rec.p));
      gives = ends_ ? "" : fmt("return new %s(0%s%s%s);", type, *none ? "," : "", none, sets_.p);
      ok = back.p;
    }
    else if (returns && nouts) {
      Buf rec = {0}, back = {0};
      put(&rec, fmt("%s Gave", part(w, f[g].type, f[g].name)));
      put(&back, "");
      for (int k = 0; k < nouts; k++) {
        char *up = fmt("%c%s", toupper((unsigned char)*outs_[k]), outs_[k] + 1);
        put(&rec, fmt(",%s %s", outtypes[k], up));
        put(&back, fmt("%s=%s.%s;", outs_[k], done, up));
      }
      type = fmt("%sResult", name);
      put(&before, fmt("record %s(%s);\n", type, rec.p));
      gives = "";
      ok = fmt("%sreturn %s.Gave;", back.p, done);
    }
    else if (returns) { type = part(w, f[g].type, f[g].name); gives = ""; ok = fmt("return %s;", done); }
    else if (same_word(w, last, "throw")) { gives = ""; if (ns) return 0; }
    else if (ns == 1) { type = settypes[0]; gives = fmt("return %s;", sets[0]); ok = fmt("%s=%s;", sets[0], done); }
    else if (ns > 1) {
      Buf rec = {0}, made = {0}, back = {0};
      put(&rec, ""); put(&made, ""); put(&back, "");
      for (int s = 0; s < ns; s++) {
        char *up = fmt("%c%s", toupper((unsigned char)*sets[s]), sets[s] + 1);
        put(&rec, fmt("%s%s %s", s ? "," : "", settypes[s], up));
        put(&made, fmt("%s%s", s ? "," : "", sets[s]));
        put(&back, fmt("%s=%s.%s;", sets[s], done, up));
      }
      type = fmt("%sResult", name);
      put(&before, fmt("record %s(%s);\n", type, rec.p));
      gives = fmt("return new %s(%s);", type, made.p);
      ok = back.p;
    }
    Buf takes = {0}, args = {0}, vars_ = {0};
    put(&takes, ""); put(&args, ""); put(&vars_, "");
    for (int s = 0; s < np; s++) {
      bool fresh = false; /* int x; that only gets its value in there */
      for (int m = 0; m < ns; m++) if (eq(sets[m], params[s])) { int d = declared_near(w, &f[g], t, params[s]); fresh = sign(w, d + 1, ';'); }
      for (int m = 0; m < nouts; m++) if (eq(outs_[m], params[s]) && !anywhere(w, f[g].open, t, params[s])) { int d = declared_near(w, &f[g], t, params[s]); for (int k = d - 1; k > f[g].o && !sign(w, k, ',') && !fresh; k--) fresh = same_word(w, k, "out"); }
      if (fresh) { put(&vars_, fmt("%s %s;", types[s], params[s])); continue; }
      put(&takes, fmt("%s%s %s", takes.n ? "," : "", types[s], params[s]));
      put(&args, fmt("%s%s", args.n ? "," : "", params[s]));
    }
    int head = header_start(w, f[g].name), first = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { first = header_start(w, m); break; }
    nhabits = 0;
    bool wrap = bare_place(w, t);
    cut_words(w, head, head, fmt("%s%s %s(%s){%s%s%s}\n", anywhere(w, head, f[g].name, "static") ? "static " : "", type, name, takes.p, vars_.p, body.p, gives));
    cut_words(w, t, he + 1, fmt("%smatch(%s(%s)){Ok(%s){%s}Err(%s){%s}}%s", wrap ? "{" : "", name, args.p, *ok ? done : "_", ok, e_ && anywhere(w, h, he, e_) ? e_ : "_", part(w, h + 1, he), wrap ? "}" : ""));
    if (before.n) cut_words(w, first, first, before.p);
    *bad = false;
    return with_habits(w->s);
  }
  *bad = false;
  return 0;
}
static char *begun_all(Words *w, Thrower *g) { /* class S:A{S(int b,int r):base(b){this.r=r;}}, where the constructor of A throws: S.BeginS(b,r), and void PrepareS(int b,int r){PrepareA(b);this.r=r;} */
  static Thrower f[400];
  char *all[24];
  int n = functions_of(w, f, 400), nall = 1;
  all[0] = word_at(w, g->name);
  for (int k = 0; k < nall; k++) for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, "class") && sign(w, i + 2, ':') && same_word(w, i + 3, all[k])) { if (nall == 24) return 0; all[nall++] = word_at(w, i + 1); }
  if (nall < 2) return 0;
  nhabits = 0;
  for (int k = 0; k < nall; k++) {
    int at = -1;
    for (int q = 0; q < n; q++) if (f[q].type == f[q].name && same_word(w, f[q].name, all[k]) && !same_word(w, f[q].name - 1, "static")) { if (at >= 0) return 0; at = q; }
    char *B = fmt("Begin%s", all[k]), *P = fmt("Prepare%s", all[k]), *up = "", *takes = "", *made = free_name(w, "made");
    if (anywhere(w, 0, w->n, B) || anywhere(w, 0, w->n, P)) return 0;
    Buf args = {0};
    put(&args, "");
    bool news = false;
    for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "new") && same_word(w, i + 1, all[k])) {
      news = true;
      if (!sign(w, i + 2, '(') || sign(w, closing(w, i + 2, w->n) + 1, '{')) return 0;
      cut_words(w, i, i + 2, fmt("%s.%s", all[k], B));
    }
    int b = class_named(w, all[k]) + 1;
    char *base_ = k ? word_at(w, b + 1) : 0;
    if (at < 0) { /* it says no constructor */
      int o = find_sign(w, b, w->n, '{');
      cut_words(w, o + 1, o + 1, fmt("%svoid %s(){Prepare%s();}", news ? fmt("public static %s %s(){var %s=new %s();%s.%s();return %s;}", all[k], B, made, all[k], made, P, made) : "", P, base_));
      continue;
    }
    Thrower *c = &f[at];
    int open = c->open;
    if (!sign(w, open, '{')) return 0;
    for (int a = c->o + 1; a < c->c;) { int e = comma_between(w, a, c->c), q = a; while (q < e && !sign(w, q, '=')) q++; if (q < e) return 0; put(&args, fmt("%s%s", args.n ? "," : "", word_at(w, e - 1))); a = e + 1; }
    takes = part(w, c->o + 1, c->c);
    if (k) {
      if (sign(w, c->c + 1, ':') && !same_word(w, c->c + 2, "base")) return 0;
      up = sign(w, c->c + 1, ':') ? fmt("Prepare%s(%s);", base_, part(w, c->c + 4, open - 1)) : fmt("Prepare%s();", base_);
    } else if (open != c->c + 1) return 0;
    cut_words(w, header_start(w, c->name), open + 1, fmt("%svoid %s(%s){%s", news ? fmt("public static %s %s(%s){var %s=new %s();%s.%s(%s);return %s;}\n    ", all[k], B, takes, made, all[k], made, P, args.p, made) : "", P, takes, up));
  }
  return with_habits(w->s);
}
static char *nobody_begins(Words *w, Thrower *g) { /* abstract class V{protected V(string p){...throw...}} whose children do all of it themselves by now: it goes */
  char *name = word_at(w, g->name);
  int k = class_named(w, name);
  if (k < 2 || !same_word(w, k - 2, "abstract") || !sign(w, g->open, '{') || g->c == g->o + 1) return 0;
  for (int p = g->o + 1; p < g->c;) { int e = comma_between(w, p, g->c); if (find_sign(w, p, e, '=') < e || same_word(w, p, "params")) return 0; p = e + 1; }
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "class") || !sign(w, i + 2, ':') || !same_word(w, i + 3, name)) continue;
    bool own = false;
    int o = find_sign(w, i, w->n, '{'), z = o < w->n ? closing(w, o, w->n) : 0;
    for (int q = o; q < z; q++) if ((same_word(w, q, "base") || same_word(w, q, "this")) && sign(w, q + 1, '(') && sign(w, q - 1, ':')) return 0;
    for (int q = 0; q < n; q++) own |= f[q].type == f[q].name && same_word(w, f[q].name, word_at(w, i + 1));
    if (!own) return 0;
  }
  nhabits = 0;
  cut_words(w, header_start(w, g->name), closing(w, g->open, w->n) + 1, "");
  return with_habits(w->s);
}
static char *begun(Words *w, Thrower *g) { /* a constructor that throws: Parser(string s){...} is void Prepare(string s){...}, and new Parser(s) is Parser.Begin(s) */
  char *name = word_at(w, g->name);
  if (g->open != g->c + 1 || !sign(w, g->open, '{') ) return 0;
  bool more_ = anywhere(w, 0, w->n, "Begin") || anywhere(w, 0, w->n, "Prepare"); /* a second class with such a constructor: BeginOrder */
  char *B = more_ ? fmt("Begin%s", name) : "Begin", *P = more_ ? fmt("Prepare%s", name) : "Prepare";
  if (more_ && (anywhere(w, 0, w->n, B) || anywhere(w, 0, w->n, P))) return 0;
  Thrower f[256];
  int n = functions_of(w, f, 256), same = 0;
  for (int k = 0; k < n; k++) same += f[k].type == f[k].name && same_word(w, f[k].name, name);
  if (same != 1 || same_word(w, g->name - 1, "static")) return 0;
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, "class") && sign(w, i + 2, ':') && same_word(w, i + 3, name)) return 0; /* begun_all */
  nhabits = 0;
  Buf args = {0};
  put(&args, "");
  for (int a = g->o + 1; a < g->c;) { int e = comma_between(w, a, g->c), q = a; while (q < e && !sign(w, q, '=')) q++; if (q < e) return 0; put(&args, fmt("%s%s", args.n ? "," : "", word_at(w, e - 1))); a = e + 1; }
  char *made = free_name(w, "made"), *takes = part(w, g->o + 1, g->c);
  cut_words(w, header_start(w, g->name), g->open, fmt("public static %s %s(%s){var %s=new %s();%s.%s(%s);return %s;}\n    void %s(%s)", name, B, takes, made, name, made, P, args.p, made, P, takes));
  for (int i = 0; i + 2 < w->n; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, name) || !sign(w, i + 2, '(')) continue;
    if (sign(w, closing(w, i + 2, w->n) + 1, '{')) return 0;
    cut_words(w, i, i + 2, fmt("%s.%s", name, B));
  }
  return with_habits(w->s);
}
static bool library_call(Words *w, int i) { /* the Sqrt of Math.Sqrt(x), where the program has a Sqrt of its own */
  static const char *const known[] = {"Math", "MathF", "Console", "Convert", "File", "Path", "Array", "Enumerable", "Char", "String", "Int32", "Int64", "Double", "char", "string", "int", "long", "double", "float", "bool", "BigInteger", "Environment", "Regex", "DateTime", "DateOnly", "TimeOnly", "TimeSpan", "Enum", 0};
  static const char *const lists_[] = {"Sum", "Max", "Min", "Average", "First", "Last", "Count", "Any", "All", "Add", "Remove", "Contains", "Insert", "Push", "Pop", "Peek", "Find", "Reverse", "Sort", "Append", "Clear", "Select", "Where", "Take", "Skip", "Enqueue", "Dequeue", "Split", "Trim", "Replace", 0};
  if (of_it(w, i) && in_words(w, i, lists_) && sign(w, i + 1, '(')) { /* xs.Sum(), where the program has a Sum too */
    static const char *of_;
    static int at_;
    static size_t long_;
    static bool was_;
    if (of_ == w->s && at_ == i && long_ == strlen(w->s)) return was_;
    int a = value_start(w, i - 1);
    char *T = a < 0 ? 0 : guess(w, a, i - 1);
    T = T ? no_ask(T) : 0;
    of_ = w->s, at_ = i, long_ = strlen(w->s);
    was_ = T && (strchr(T, '<') || strchr(T, '[') || eq(T, "string") || eq(T, "StringBuilder")) && class_named(w, T) < 0;
    if (was_) return true;
  }
  if (!of_it(w, i) || !in_words(w, i - 2, known) || of_it(w, i - 2)) return false;
  for (int k = 0; k + 1 < w->n; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "enum", 0}) && same_word(w, k + 1, word_at(w, i - 2))) return false;
  return true;
}
static bool case_or_field(Words *w, int i) { /* TokKind.Number, Number in enum TokKind{...}, program.Main: not the function with that name */
  char *N = word_at(w, i);
  if (of_it(w, i) && sign(w, i - 2, 'a') && !sign(w, i + 1, '(')) { /* m.Value of a Match */
    char *T = guess(w, i - 2, i - 1);
    if (T ? class_named(w, no_ask(T)) < 0 && class_named(w, word_at(w, i - 2)) < 0 : in_words(w, i, (const char *const[]){"Value", "Key", "Length", 0}) && pair(w, i - 4, "=>")) return true;
  }
  for (int k = 0; k + 2 < w->n; k++) {
    if (same_word(w, k, "enum") && sign(w, k + 1, 'a')) { int o = k + 2; while (o < w->n && !strchr("{;", w->w[o].k)) o++; if (sign(w, o, '{') && word_in(w, o, closing(w, o, w->n), N) && ((i > o && i < closing(w, o, w->n)) || (of_it(w, i) && same_word(w, i - 2, word_at(w, k + 1))))) return true; }
    if (of_it(w, i) && same_word(w, k + 1, N) && (sign(w, k, 'a') || shuts_type(w, k)) && strchr(";={", w->w[k + 2].k) && !in_words(w, k, (const char *const[]){"return", "case", "in", "new", "class", "struct", "record", "enum", 0})) return true;
  }
  return false;
}
static bool bodiless(Words *w, Thrower *f, int n, int i) { /* double Eval(string s); in an interface, public abstract int Run(int n); */
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || of_it(w, i) || !sign(w, closing(w, i + 1, w->n) + 1, ';') || around_it(f, n, i) >= 0) return false;
  return (sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "new", "throw", "await", "else", 0})) || strchr(">]?", w->w[i - 1].k);
}
static char *as_results(Words *all) {
  Words two = *all, *w = &two;
  char *X = 0;
  for (int c = 0; c + 4 < w->n; c++) {
    if (!same_word(w, c, "class") || !sign(w, c + 1, 'a') || !sign(w, c + 2, ':') || !(same_word(w, c + 3, "Exception") || same_word(w, c + 3, "ApplicationException")) || !sign(w, c + 4, '{')) continue;
    X = word_at(w, c + 1);
    int sites = 0;
    for (int i = 0; i + 2 < w->n; i++) sites += same_word(w, i, "catch") && sign(w, i + 1, '(') && same_word(w, i + 2, X);
    if (!sites) continue;
    static Thrower g[400];
    bool tries = false; /* one with an out that has the try itself is as it was */
    for (int m = strstr(all->s, "out ") ? functions_of(all, g, 400) - 1 : -1; m >= 0; m--) tries |= word_in(all, g[m].o, g[m].c, "out") && word_in(all, g[m].open, g[m].end, "try");
    if (strstr(all->s, "out ") && !tries) { char *first = no_outs(all); if (first) return first; nhabits = 0; } /* what gives several things and throws, too: the several are one thing first */
    bool bad = false;
    char *now;
    Words was = *w;
    while ((now = attempts(w, X, &bad))) two = words_of(now);
    if (bad) { two = was; continue; }
  again:;
    Thrower f[256];
    int n = functions_of(w, f, 256), at = -1;
    if (!n) return 0;
    for (int i = 0; i + 4 < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, X)) at = i;
    int over = closing(w, at + 4, w->n);
    for (int k = 0; k < n; k++) f[k].maker = same_word(w, f[k].type, X) && f[k].type + 1 == f[k].name;
    /* who throws it, or calls one that does */
    bool clear = true;
    for (bool more = true; more && clear;) {
      more = false;
      for (int i = 0; i < w->n && clear; i++) {
        if (i > at && i < over) continue;
        bool it = false;
        if (same_word(w, i, "throw")) {
          int v = i + 1;
          if (same_word(w, v, "new")) it = same_word(w, v + 1, X);
          else { int e = path_end(w, v); it = thrown_again(w, i, X); for (int k = 0; k < n; k++) it |= f[k].maker && same_word(w, e, word_at(w, f[k].name)); }
          if (it && !(strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else") || (sign(w, i - 1, ':') && ends_label(w, i - 1)))) clear = false; /* x??throw new X() */
        } else if (sign(w, i, 'a') && sign(w, i + 1, '(')) {
          for (int k = 0; k < n && !library_call(w, i); k++) if (f[k].gives && f[k].name != i && same_word(w, i, word_at(w, f[k].name))) it = true;
          for (int k = 0; k < n; k++) if (f[k].name == i) it = false;
          if (it && bodiless(w, f, n, i)) it = false;
          if (it && sign(w, i - 1, '(') && same_word(w, i - 2, "match")) it = false;
        } else if (sign(w, i, '"') && w->s[w->w[i].from] == '$') {
          for (int k = 0; k < n; k++) if (f[k].gives && strstr(word_at(w, i), fmt("%s(", word_at(w, f[k].name)))) clear = false;
        } else if (sign(w, i, 'a')) for (int k = 0; k < n; k++) if (f[k].gives && f[k].name != i && same_word(w, i, word_at(w, f[k].name)) && !sign(w, i - 1, 'a') && !sign(w, i + 1, '=') && !(sign(w, i + 1, 'a') || sign(w, i + 1, '.')) && !case_or_field(w, i)) clear = false; /* xs.Select(Half) */
        if (!it) continue;
        int in = around_it(f, n, i);
        if (in >= 0 && f[in].type == f[in].name) { char *now_ = nobody_begins(w, &f[in]); if (!now_) now_ = begun_all(w, &f[in]); if (!now_) now_ = begun(w, &f[in]); if (now_) { two = words_of(now_); goto again; } }
        if (in < 0 || f[in].type == f[in].name || same_word(w, f[in].name, "Main") || same_word(w, f[in].name, "ToString") || same_word(w, f[in].type, "IEnumerable")) { clear = false; continue; }
        int s = i;
        while (s > f[in].open + 2 && !strchr(";{}", w->w[s - 1].k)) { if (sign(w, s - 1, ')')) { int o = opens_at(w, s - 2); if (o > f[in].open) { s = o; continue; } } if (pair(w, s - 2, "=>")) clear = false; s--; } /* foreach(var n in xs.OrderBy(k=>k))Visit(n); */
        if (!f[in].gives) f[in].gives = more = true;
      }
      for (int k = 0; k < n; k++) for (int m = 0; m < n; m++) if (f[k].gives && !f[m].gives && same_word(w, f[m].name, word_at(w, f[k].name))) { if (f[m].type == f[m].name) clear = false; f[m].gives = more = true; } /* one name of several classes */
    }
    for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{')) { /* catch(Exception) would get it */
      int z = closing(w, i + 1, w->n);
      for (int m = i; m < z; m++) { if (sign(w, m, 'a') && sign(w, m + 1, '(') && !library_call(w, m)) for (int k = 0; k < n; k++) if (f[k].gives && same_word(w, m, word_at(w, f[k].name))) clear = false; if (same_word(w, m, "throw") && same_word(w, m + 1, "new") && same_word(w, m + 2, X)) clear = false; }
    }
    if (!clear) { two = was; continue; }
    nhabits = 0;
    for (int k = 0; k < n; k++) {
      Thrower *g = &f[k];
      if (!g->gives) continue;
      bool void_ = same_word(w, g->type, "void"), arrow = !sign(w, g->open, '{');
      cut_words(w, g->type, g->name, fmt("Result<%s,%s> ", void_ ? "bool" : part(w, g->type, g->name), X));
      if (arrow) { cut_words(w, g->open, g->open + 2, void_ ? "{" : "{return Ok("); cut_words(w, g->end - 1, g->end, void_ ? ";return Ok(true);}" : ");}"); continue; }
      for (int i = g->open + 1; i < g->end - 1; i++) {
        if (!same_word(w, i, "return") || around_it(f, n, i) != k) continue;
        int e = find_sign(w, i, g->end, ';');
        if (e == i + 1) cut_words(w, i, e, "return Ok(true)");
        else { cut_words(w, i, i + 1, "return Ok("); cut_words(w, e, e, ")"); }
      }
      int last = last_statement(w, g->open + 1, g->end - 1);
      if (void_ && !(last > 0 && in_words(w, last, (const char *const[]){"return", "throw", 0}))) cut_words(w, g->end - 1, g->end - 1, "return Ok(true);");
    }
    for (int i = w->n - 1; i >= 0; i--) { /* from behind: of two at one place the outer one is written first */
      if (i > at && i < over) continue;
      if (same_word(w, i, "throw")) {
        bool it = (same_word(w, i + 1, "new") && same_word(w, i + 2, X)) || thrown_again(w, i, X);
        int e = path_end(w, i + 1), s = find_sign(w, i, w->n, ';');
        for (int k = 0; k < n; k++) it |= f[k].maker && same_word(w, e, word_at(w, f[k].name)) && !same_word(w, i + 1, "new");
        if (it) { cut_words(w, i, i + 1, "return Err("); cut_words(w, s, s, ")"); }
        continue;
      }
      if (!sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
      bool it = false;
      for (int k = 0; k < n && !library_call(w, i); k++) it |= f[k].gives && same_word(w, i, word_at(w, f[k].name));
      for (int k = 0; k < n; k++) if (f[k].name == i) it = false;
      if (it && bodiless(w, f, n, i)) { /* what stands for all of them gives the same */
        int t = header_start(w, i);
        while (in_words(w, t, (const char *const[]){"public", "protected", "internal", "abstract", "virtual", "new", 0})) t++;
        cut_words(w, t, i, fmt("Result<%s,%s> ", same_word(w, t, "void") ? "bool" : part(w, t, i), X));
        continue;
      }
      if (!it || (sign(w, i - 1, '(') && same_word(w, i - 2, "match"))) continue;
      int a = call_start(w, i), z = closing(w, i + 1, w->n);
      if (sign(w, a - 1, '.')) { a = value_start(w, i - 1); a -= same_word(w, a - 1, "new"); } /* new Reader(s).Read() */
      bool alone = strchr(";{}", w->w[a - 1].k) && sign(w, z + 1, ';'), whole = sign(w, a - 1, '=') && sign(w, z + 1, ';');
      cut_words(w, a, a, alone || whole ? "try " : "(try ");
      if (!alone && !whole) cut_words(w, z + 1, z + 1, ")");
    }
    /* the class itself: what base(...) got is its Message */
    cut_words(w, at + 2, at + 4, "");
    cut_words(w, at + 5, at + 5, "public string Message;");
    for (int k = 0; k < n; k++) if (f[k].name > at && f[k].name < over && same_word(w, f[k].name, X)) {
      int b = f[k].c + 1;
      if (!sign(w, b, ':') || !same_word(w, b + 1, "base") || !sign(w, f[k].open, '{')) return 0;
      char *said = part(w, b + 3, closing(w, b + 2, w->n));
      cut_words(w, b, f[k].open + 1, fmt("{Message=%s;", *said ? said : "\"\""));
    }
    return with_habits(w->s);
  }
  return 0;
}
