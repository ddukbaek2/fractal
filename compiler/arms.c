/* arms.c: a match that gives a value, a list out of two loops, two variables at once. included by habits.c */
static const char *const leaves_[] = {"return", "continue", "break", 0};
static const char *const matches_[] = {"match", "switch", 0};
static char *free_name(Words *w, const char *want);
static const char *step_here; /* what a continue of for(;;) has to do first */
static char *leaving(Words *w, int a, int b) { return fmt("{%s%s;}", step_here && same_word(w, a, "continue") ? step_here : "", part(w, a, b)); }
static const char *const plain_[] = {"true", "false", "null", "else", "default", "_", 0};
static char *plain_subject(Words *w, char *of) { /* (text[i]): text[i]. 0: it calls something, and is not to be asked for twice */
  Words x = words_of(fmt("%s", of));
  (void)w;
  return x.n > 2 && !calls_in(&x, 0, x.n) ? part(&x, 1, x.n - 1) : 0;
}
static int arm_end(Words *w, int i, int e) { /* the { or => behind the pattern that begins at i */
  for (; i < e && !sign(w, i, '{') && !pair(w, i, "=>") && !pair(w, i, "->"); i++) if (strchr("([", w->w[i].k)) i = closing(w, i, e);
  return i;
}
static bool other_arms(Words *w, int o, int e) { /* match(x){1,2{...}}  match(x){1=>f(),2=>g()}: does it have to be written anew? */
  for (int i = o + 1; i < e;) {
    if (sign(w, i, ',')) { i++; continue; }
    int k = arm_end(w, i, e);
    if (k >= e || find_sign(w, i, k, ',') < k) return k < e;
    if (!sign(w, k, '{') && !sign(w, k + 2, '{')) return true;
    i = closing(w, sign(w, k, '{') ? k : k + 2, e) + 1;
  }
  return false;
}
static char *arms_of(Words *w, int o, int e, const char *head, const char *step, char *of) { /* what stands between the { at o and the } at e. head: x= or return, for a match that gives a value. 0: something else is meant */
  Buf b = {0};
  put(&b, "");
  for (int i = o + 1; i < e;) {
    if (sign(w, i, ',')) { i++; continue; }
    put(&b, gap(w, i));
    if (same_word(w, i, "case")) i++;
    int k = arm_end(w, i, e), from = i, deep = 0;
    char *bound = "";
    if (k >= e || k == i) return 0;
    if (of && k == i + 1 && sign(w, i, 'a') && islower((unsigned char)*word_at(w, i)) && !in_words(w, i, plain_)) { bound = fmt("%s=%s;", word_at(w, i), of); put(&b, "_"); } /* c=>c.upper(): any other one, and its name */
    else
    if (k == i + 1 && (same_word(w, i, "default") || same_word(w, i, "else") || same_word(w, i, "_"))) put(&b, "_");
    else {
      for (int j = i; j < k; j++) {
        deep += strchr("([", w->w[j].k) ? 1 : strchr(")]", w->w[j].k) ? -1 : 0;
        bool or_ = !deep && (sign(w, j, ',') || (same_word(w, j, "or") && j > i));
        if (!strchr("a.0\"'-(),|:[]", w->w[j].k) || (!or_ && !deep && sign(w, j, 'a') && sign(w, j + 1, 'a') && !same_word(w, j + 1, "or"))) return 0; /* A when x>1 */
        if (or_) { put(&b, fmt("%s|", part(w, from, j))); from = j + 1; }
      }
      put(&b, part(w, from, k));
    }
    i = sign(w, k, '{') ? k : k + 2;
    step_here = step;
    if (sign(w, i, '{')) {
      int c = closing(w, i, e), last = i + 1;
      if (c >= e) return 0;
      for (int j = i + 1; head && j < c; j++) {
        if (strchr("([{", w->w[j].k)) { bool block_ = sign(w, j, '{'); j = closing(w, j, c); if (block_ && j + 1 < c && !sign(w, j + 1, ';') && !sign(w, j + 1, '.')) last = j + 1; }
        else if (sign(w, j, ';')) last = j + 1;
      }
      if (!head || last >= c) { { char *does = block_of(w, &i, e, step); put(&b, *bound ? fmt("{%s%s", bound, does + 1) : does); } continue; }
      if (same_word(w, last, "if") || same_word(w, last, "else") || in_words(w, last, leaves_)) return 0;
      put(&b, fmt("{%s%s%s%s;%s}", bound, statements(w, i + 1, last, step), head, part(w, last, c), gap(w, c)));
      i = c + 1;
      continue;
    }
    int z = i;
    for (; z < e && !sign(w, z, ',') && !sign(w, z, ';'); z++) if (strchr("([{", w->w[z].k)) z = closing(w, z, e);
    if (z == i || z > e) return 0;
    put(&b, in_words(w, i, leaves_) ? fmt("{%s%s", bound, leaving(w, i, z) + 1) : fmt("{%s%s%s;}", bound, head && !same_word(w, i, "throw") ? head : "", part(w, i, z)));
    i = z + (z < e);
  }
  return b.p;
}
static char *arm_asks(Words *w, int a, int b, const char *of, char **bound) { /* >10  >=1 and <5  1 or 2  not null  Kind.Name  var x, from a to b: of>10. "": every value. 0: something else */
  static const char *const any_[] = {"var", "int", "string", "double", "char", "long", 0};
  Buf all = {0};
  if (a >= b) return 0;
  if (b == a + 1 && (same_word(w, a, "_") || same_word(w, a, "default"))) return "";
  if ((b == a + 1 && sign(w, a, 'a') && islower((unsigned char)*word_at(w, a)) && !in_words(w, a, plain_)) || (b == a + 2 && in_words(w, a, any_) && sign(w, a + 1, 'a'))) { *bound = word_at(w, b - 1); return ""; }
  for (int i = a; i < b;) {
    int e = i, r = i;
    bool not_ = same_word(w, i, "not");
    if (not_) e = r = ++i;
    while (e < b && !same_word(w, e, "or") && !same_word(w, e, "and")) e = strchr("([", w->w[e].k) ? closing(w, e, b) + 1 : e + 1;
    while (r < e && strchr("<>=", w->w[r].k)) r++;
    if (r >= e || e > b || e == b - 1 || r - i > 2 || (not_ && r > i)) return 0;
    for (int j = r; j < e; j++) if (!strchr("a.0\"'-", w->w[j].k) || (sign(w, j, 'a') && sign(w, j + 1, 'a') && j + 1 < e)) return 0;
    put(&all, fmt("%s%s%s", of, r > i ? part(w, i, r) : not_ ? "!=" : "==", part(w, r, e)));
    if (e < b) put(&all, same_word(w, e, "or") ? "||" : "&&");
    i = e + 1;
  }
  return all.p;
}
static char *asked_arms(Words *w, int o, int e, const char *head, const char *step, char *of) { /* n switch{>10=>"big",_=>"small"}: if(n>10){...}else{...} */
  Buf b = {0};
  char *name = "", *subject = plain_subject(w, of);
  bool every = false;
  if (!subject) { subject = free_name(w, "chosen"); name = fmt("%s=%s;", subject, of); }
  put(&b, name);
  for (int i = o + 1, n = 0; i < e; n++) {
    if (sign(w, i, ',')) { i++; n--; continue; }
    int k = arm_end(w, i, e), when = i, z = k + 2;
    char *bound = 0, *cond, *more = "";
    if (every || k >= e || sign(w, k, '{') || sign(w, z, '{') || same_word(w, z, "throw")) return 0;
    while (when < k && !same_word(w, when, "when")) when++;
    cond = arm_asks(w, i, when, subject, &bound);
    if (!cond) return 0;
    if (when < k) more = part(w, when + 1, k);
    for (; z < e && !sign(w, z, ','); z++) if (strchr("([{", w->w[z].k)) z = closing(w, z, e);
    if (z > e) return 0;
    char *does = part(w, k + 2, z);
    if (bound) does = named_anew(does, bound, subject), more = named_anew(more, bound, subject);
    if (*more) cond = *cond ? fmt("(%s)&&(%s)", cond, more) : more;
    every = !*cond;
    if (every && !n) return 0;
    put(&b, fmt("%s{%s%s;}", every ? "else" : fmt("%sif(%s)", n ? "else " : "", cond), head, does));
    i = z + 1;
  }
  (void)step;
  return every ? b.p : 0;
}
static char *given_match(Words *w, int *at, int end, const char *step) { /* s=match(x){1=>"a",_=>"b"};  return match(x){...};  s=x switch{...}; */
  int a = *at, s = find_sign(w, a, end, ';'), m = a + 1;
  const char *head = "return ";
  if (!same_word(w, a, "return")) {
    int e = a, t = type_end(w, a, s);
    bool two = sign(w, a, '(') && sign(w, a + 1, 'a') && sign(w, a + 2, ',') && sign(w, closing(w, a, s) + 1, '='); /* (x,y)=match(d){Up=>(0,1),...}; */
    if (two) e = closing(w, a, s) + 1;
    for (; e < s && !sign(w, e, '='); e++) if (strchr("([", w->w[e].k)) e = closing(w, e, s); else if (!strchr("a.<>,[]", w->w[e].k)) return 0;
    if (e >= s || e == a || pair(w, e, "==") || pair(w, e, "=>") || !strchr(two ? ")" : "a]", w->w[e - 1].k)) return 0;
    int name = t > a && t + 1 == e && sign(w, t, 'a') ? t : a;
    if (name > a && type_stays(w, a, t)) return 0;
    if (name == a && !two && sign(w, a + 1, 'a')) return 0;
    head = part(w, name, e + 1);
    m = e + 1;
  }
  int o = 0;
  char *of = 0;
  if (in_words(w, m, matches_) && sign(w, m + 1, '(')) { o = closing(w, m + 1, end) + 1; of = part(w, m + 1, o); }
  else {
    int from = m + same_word(w, m, "match"), z = value_end(w, from, end);
    if (z == from) return 0;
    of = fmt("(%s)", bare_(w, from, z));
    o = z + (from == m && in_words(w, z, matches_));
    if (from == m && o == z) return 0;
  }
  if (o >= end || !sign(w, o, '{')) return 0;
  int e = closing(w, o, end);
  if (e >= end || !(sign(w, e + 1, ';') || e + 1 == end)) return 0;
  char *arms = arms_of(w, o, e, head, step, plain_subject(w, of));
  if (!arms && (arms = asked_arms(w, o, e, head, step, of))) { *at = e + 1 + sign(w, e + 1, ';'); return arms; }
  if (!arms) return 0;
  *at = e + 1 + sign(w, e + 1, ';');
  return fmt("match%s{%s%s}", of, arms, gap(w, e));
}
static bool known_as(Words *w, int from, int a, int b, char **before, char **when) { /* x is int n&&n>2  x is not int n  x is {} n  x is Some(n), from a to b: n=x; and n!=null&&n>2 */
  int is_ = a;
  for (; is_ < b && !same_word(w, is_, "is"); is_++) {
    if (strchr("([{", w->w[is_].k)) is_ = closing(w, is_, b);
    else if (pair(w, is_, "&&") || pair(w, is_, "||") || same_word(w, is_, "and") || same_word(w, is_, "or")) return false;
  }
  if (is_ >= b || is_ == a) return false;
  bool not_ = same_word(w, is_ + 1, "not"), type_ = false;
  int p = is_ + 1 + not_, t = p, next;
  if (same_word(w, p, "Some") && sign(w, p + 1, '(') && sign(w, p + 2, 'a') && sign(w, p + 3, ')')) t = p + 2, next = p + 4;
  else {
    if (sign(w, p, '{') && sign(w, p + 1, '}')) t = p + 2;
    else type_ = (t = type_end(w, p, b)) > p && !same_word(w, p, "var");
    if (t == p || !sign(w, t, 'a') || same_word(w, t, "and") || same_word(w, t, "or")) return false;
    next = t + 1;
  }
  if (next < b && !pair(w, next, "&&") && !pair(w, next, "||") && !same_word(w, next, "and") && !same_word(w, next, "or")) return false;
  char *name = word_at(w, t);
  for (int i = from; i < a; i++) if (same_word(w, i, name) && sign(w, i + 1, '=')) type_ = false; /* it is there already */
  *before = type_ ? fmt("%s%s %s=%s;", part(w, p, t), sign(w, t - 1, '?') ? "" : "?", name, bare_(w, a, is_)) : fmt("%s=%s;", name, bare_(w, a, is_));
  *when = fmt("%s%s%s", name, not_ ? "==null" : "!=null", part(w, next, b));
  return true;
}
static char *taken_apart(Words *w, int a, int s) { /* [first,...rest]=args;  [a,b]=[b,a]; */
  int i = a + in_words(w, a, (const char *const[]){"var", "let", "const", 0}), c = closing(w, i, s);
  if (!sign(w, i, '[') || !sign(w, c + 1, '=') || pair(w, c + 1, "==") || c + 2 >= s) return 0;
  if (sign(w, c + 2, '[') && closing(w, c + 2, s) == s - 1) return fmt("(%s)=(%s);", part(w, i + 1, c), part(w, c + 3, s - 1));
  bool once = !plain_path(w, c + 2, s);
  char *of = once ? free_name(w, "parts") : part(w, c + 2, s);
  Buf b = {0};
  put(&b, once ? fmt("%s=%s;", of, part(w, c + 2, s)) : "");
  int n = 0;
  for (int k = i + 1; k < c; n++) {
    if (sign(w, k, ',')) { k++; continue; }
    bool rest = pair(w, k, "..") && sign(w, k + 2, '.');
    k += rest ? 3 : 0;
    if (!sign(w, k, 'a') || !(sign(w, k + 1, ',') || (k + 1 == c)) || (rest && k + 1 != c)) return 0;
    if (!same_word(w, k, "_")) put(&b, rest ? fmt("%s=%s[%d..];", word_at(w, k), of, n) : fmt("%s=%s[%d];", word_at(w, k), of, n));
    k += 2;
  }
  return n ? b.p : 0;
}
static bool ends_all(Words *w, int i) { /* Fail("...",2); where static void Fail(...){...Environment.Exit(code);} */
  if (sign(w, i + 1, '.') && sign(w, i + 3, '(') && ((same_word(w, i, "Environment") && same_word(w, i + 2, "Exit")) || (same_word(w, i, "process") && same_word(w, i + 2, "exit")))) return true;
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(')) return false;
  char *name = word_at(w, i), *small = small_name(name); /* its definition may have its small name already */
  for (int k = 1; k + 1 < w->n; k++) {
    if (!(same_word(w, k, name) || same_word(w, k, small)) || !sign(w, k + 1, '(') || !same_word(w, k - 1, "void")) continue;
    int c = closing(w, k + 1, w->n), z = sign(w, c + 1, '{') ? closing(w, c + 1, w->n) : w->n, last = z - 1;
    if (z >= w->n || word_in(w, c + 1, z, "return")) return false;
    while (last > c + 2 && !strchr(";{}", w->w[last - 1].k)) last--;
    if ((same_word(w, last, "Environment") && same_word(w, last + 2, "Exit")) || (same_word(w, last, "process") && same_word(w, last + 2, "exit"))) return true;
    static int deep; /* static void At(int line,string text){Fail($"{line}: {text}",2);} */
    if (deep > 3) return false;
    deep++;
    bool all = ends_all(w, last);
    deep--;
    return all;
  }
  return false;
}
static char *tried(Words *w, int *at, int end, const char *step) { /* try{t=File.ReadAllText(p);}catch(Exception e){...return 1;}: t=match(...){Ok(value)=>value,Err(e)=>{...}}; */
  static const char *const ends_[] = {"return", "continue", "break", "Environment", "process", 0};
  int a = *at, c = sign(w, a + 1, '{') ? closing(w, a + 1, end) : end, k = c + 1, s, e;
  if (!same_word(w, a, "try") || c >= end || !same_word(w, k, "catch") || (s = find_sign(w, a + 2, c, ';')) != c - 1) return 0;
  e = same_word(w, a + 2, "return") ? a + 2 : find_sign(w, a + 2, s, '=');
  if (sign(w, s - 1, ')') && sign(w, s - 2, '(') && (same_word(w, s - 3, "ToList") || same_word(w, s - 3, "ToArray")) && sign(w, s - 4, '.') && same_word(w, e + 1, "File") && same_word(w, e + 3, "ReadAllLines")) s -= 4; /* a list is a list */
  if (e >= s || !sign(w, s - 1, ')') || !sign(w, e + 1, 'a') || path_end(w, e + 1) + 1 >= s || closing(w, path_end(w, e + 1) + 1, s) != s - 1) return 0;
  char *name = "_";
  if (sign(w, ++k, '(')) {
    int z = closing(w, k, end);
    if (z < end && z == k + 3 && sign(w, k + 2, 'a')) name = word_at(w, k + 2);
    k = z + 1;
  }
  if (!sign(w, k, '{') || closing(w, k, end) >= end || same_word(w, closing(w, k, end) + 1, "finally") || same_word(w, closing(w, k, end) + 1, "catch")) return 0;
  int z = closing(w, k, end), last = z - 1;
  while (last > k && !strchr(";{}", w->w[last - 1].k)) last--;
  if (!in_words(w, last, ends_) && !ends_all(w, last)) return 0;
  if (!word_in(w, k, z, name)) name = "_";
  char *head = part(w, a + 2, e + 1), *call = part(w, e + 1, s), *x = free_name(w, "value");
  bool lines_ = same_word(w, e + 1, "File") && (same_word(w, e + 3, "ReadAllLines") || same_word(w, e + 3, "ReadLines"));
  if (lines_) call = fmt("File.ReadAllText%s", part(w, e + 4, s));
  *at = k;
  char *does = block_of(w, at, end, step);
  if (*name != '_') does = named_anew(does, fmt("%s.Message", name), name);
  if (same_word(w, a + 2, "return")) return fmt("match(%s){Ok(%s){return %s%s;}Err(%s)%s}", call, x, x, lines_ ? ".lines()" : "", name, does);
  return fmt("%smatch(%s){Ok(%s)=>%s%s,Err(%s)=>%s};", head, call, x, x, lines_ ? ".lines()" : "", name, does);
}
static char *steps_of(Words *w, int n, int x, int c, int *at, int end) { /* for(i in range(0,9,2))  (0..9).step_by(2)  (0..n).rev(), its ) at c: for(int i=0;i<9;i+=2) */
  int lo, m = x, hi, to, by = 0, z = closing(w, x + 1, c), body = c + 1, i = body;
  bool back = false;
  char *step = "1", *name = word_at(w, n);
  if (same_word(w, x, "range") && sign(w, x + 1, '(') && z == c - 1) { /* range(a,b,step) */
    lo = x + 2;
    m = find_sign(w, lo, z, ',');
    hi = m + 1;
    to = find_sign(w, hi, z, ',');
    by = to + 1;
    if (to >= z) return 0;
    if (sign(w, by, '-')) { back = true; by++; }
    if (by + 1 != z || !sign(w, by, '0') || strpbrk(word_at(w, by), ".xeE") || same_word(w, by, "0")) return 0;
    step = word_at(w, by);
    if (lo >= m || hi >= to) return 0;
    char *lo_ = part(w, lo, m), *hi_ = part(w, hi, to);
    if (!stays_same(w, hi, to, body, (block_of(w, &i, end, 0), i))) return 0;
    for (int k = body; k < i; k++) if (same_word(w, k, name) && !sign(w, k - 1, '.') && changes(w, k)) return 0;
    *at = body;
    return fmt("for(int %s=%s;%s%c%s;%s%c=%s)", name, lo_, name, back ? '>' : '<', hi_, name, back ? '-' : '+', step);
  }
  z = closing(w, x, c);
  if (!sign(w, x, '(') || z >= c || !sign(w, z + 1, '.') || !sign(w, z + 3, '(')) return 0;
  for (m = x + 1; m < z && !pair(w, m, ".."); m++) if (strchr("([{", w->w[m].k)) m = closing(w, m, z);
  lo = x + 1, hi = m + 2, to = z;
  bool whole = sign(w, hi, '=');
  hi += whole;
  if (m >= z || lo >= m || hi >= to) return 0;
  if (same_word(w, z + 2, "rev") && sign(w, z + 4, ')') && z + 4 == c - 1) back = true;
  else if (same_word(w, z + 2, "step_by") && z + 5 == c - 1 && sign(w, z + 4, '0') && !same_word(w, z + 4, "0")) step = word_at(w, z + 4);
  else return 0;
  block_of(w, &i, end, 0);
  if (back ? !stays_same(w, lo, m, body, i) : !stays_same(w, hi, to, body, i)) return 0;
  for (int k = body; k < i; k++) if (same_word(w, k, name) && !sign(w, k - 1, '.') && changes(w, k)) return 0;
  *at = body;
  char *lo_ = part(w, lo, m), *hi_ = part(w, hi, to);
  return back ? fmt(whole ? "for(int %s=%s;%s>=%s;%s--)" : "for(int %s=%s-1;%s>=%s;%s--)", name, hi_, name, lo_, name) : fmt("for(int %s=%s;%s<%s%s;%s+=%s)", name, lo_, name, whole ? "=" : "", hi_, name, step);
}
static char *filled_by(Words *w, int o, int s, const char *name) { /* {k:v for x in xs if c}  {x for x in xs}, with its { at o and its } in front of s: a loop that fills a Map or a Set called name. 0: it is something else */
  int c = closing(w, o, s), f = o + 1, k = o + 1, q;
  if (!sign(w, o, '{') || c != s - 1) return 0;
  for (; f < c && !same_word(w, f, "for"); f++) if (strchr("([{", w->w[f].k)) f = closing(w, f, c);
  for (; k < f && !sign(w, k, ':'); k++) if (strchr("([{", w->w[k].k)) k = closing(w, k, f); else if (sign(w, k, '?')) return 0;
  int in = f + 1;
  while (in < c && !same_word(w, in, "in")) in++;
  if (f >= c || in + 1 >= c || f == o + 1 || k == o + 1 || k + 1 == f || in == f + 1) return 0;
  for (q = in + 1; q < c && !same_word(w, q, "if"); q++) { if (strchr("([{", w->w[q].k)) q = closing(w, q, c); if (same_word(w, q, "for")) return 0; }
  if (q == in + 1 || q + 1 == c) return 0;
  char *put_ = k < f ? fmt("%s.put(%s,%s);", name, part(w, o + 1, k), part(w, k + 1, f)) : fmt("%s.add(%s);", name, part(w, o + 1, f));
  return fmt("%s=%s();for(%s in %s){%s}", name, k < f ? "Map" : "Set", part(w, f + 1, in), part(w, in + 1, q), q < c ? fmt("if(%s){%s}", bare_(w, q + 1, c), put_) : put_);
}
static char *side_by_side(Words *w, char *one, char *two, int x, int e) { /* for((a,b) in xs.zip(ys))  for((a,b) in zip(xs,ys)): for(i in 0..the shorter one){a=xs[i];b=ys[i]; and what stands from x to e. 0: no zip */
  static const char *const zips_[] = {"zip", "Zip", 0}, *const iters_[] = {"iter", "into_iter", "iter_mut", 0};
  int o = x + 1, cut = 0, a, b, m;
  if (!sign(w, e - 1, ')')) return 0;
  if (in_words(w, x, zips_) && sign(w, o, '(') && closing(w, o, e) == e - 1) { a = o + 1; m = find_sign(w, a, e - 1, ','); b = m + 1; if (m >= e - 1) return 0; }
  else {
    for (o = x; o < e && !(sign(w, o, '(') && closing(w, o, e) == e - 1); o = strchr("([", w->w[o].k) ? closing(w, o, e) + 1 : o + 1) {}
    if (o >= e || o < x + 3 || !in_words(w, o - 1, zips_) || !sign(w, o - 2, '.')) return 0;
    a = x; m = o - 2; b = o + 1;
  }
  int stop = e - 1;
  if (find_sign(w, b, stop, ',') < stop || b >= stop) return 0;
  if (m - 4 > a && sign(w, m - 1, ')') && sign(w, m - 2, '(') && in_words(w, m - 3, iters_)) m -= 4;
  if (stop - 4 > b && sign(w, stop - 1, ')') && sign(w, stop - 2, '(') && in_words(w, stop - 3, iters_)) stop -= 4;
  if (sign(w, b, '&')) b++;
  (void)cut;
  char *first = part(w, a, m), *second = part(w, b, stop), *i = free_name(w, "i");
  Buf r = {0};
  put(&r, "");
  if (!plain_path(w, a, m)) { char *name = free_name(w, "firsts"); put(&r, fmt("%s=%s;", name, first)); first = name; }
  if (!plain_path(w, b, stop)) { char *name = free_name(w, "seconds"); put(&r, fmt("%s=%s;", name, second)); second = name; }
  put(&r, fmt("for(%s in 0..math.minimum(%s.length(),%s.length())){%s=%s[%s];%s=%s[%s];", i, first, second, one, first, i, two, second, i));
  return r.p;
}
static char *or_leave(Words *w, int *at, int end, const char *step) { /* let Some(x)=f() else {return;}  let Ok(t)=f() else {...} */
  int a = *at, e = a + 6, s = find_sign(w, a, end, '{');
  if (!same_word(w, a, "let") || !sign(w, a + 2, '(') || !sign(w, a + 3, 'a') || !sign(w, a + 4, ')') || !sign(w, a + 5, '=') || s >= end || !same_word(w, s - 1, "else") || find_sign(w, a, s, ';') < s) return 0;
  bool some = same_word(w, a + 1, "Some"), ok = same_word(w, a + 1, "Ok");
  if (!some && !ok) return 0;
  char *name = word_at(w, a + 3), *of = part(w, e, s - 1), *x = free_name(w, "value");
  *at = s;
  char *does = block_of(w, at, end, step);
  *at += sign(w, *at, ';');
  return some ? fmt("%s=%s;if(%s==null)%s", name, of, name, does) : fmt("%s=match(%s){Ok(%s)=>%s,Err(_)=>%s};", name, of, x, x, does);
}
static char *both_at_once(Words *w, int a, int s) { /* (a,b)=(b,a);  a,b=b,a; */
  static const char *const names_[] = {"first", "second", "third", "fourth", 0};
  int from[4], to[4], v[4], z[4], n = 0, k = 0, i = a + in_words(w, a, (const char *const[]){"var", "let", "const", 0});
  int e = find_sign(w, i, s, '=');
  if (e >= s || find_sign(w, i, e, '{') < e || !strchr("a])", w->w[e - 1].k) || pair(w, e, "==") || pair(w, e, "=>")) return 0;
  int left = e, right = s, x = e + 1;
  if (sign(w, i, '(') && closing(w, i, e) == e - 1) i++, left--;
  if (sign(w, x, '(') && closing(w, x, s) == s - 1) x++, right--;
  if (find_sign(w, i, left, ',') >= left) return 0;
  for (; i < left; i = to[n++] + 1) {
    if (n == 4) return 0;
    from[n] = i;
    to[n] = find_sign(w, i, left, ',');
    if (value_end(w, i, left) != to[n] || !sign(w, i, 'a') || calls_in(w, i, to[n])) return 0;
  }
  for (; x < right; x = z[k++] + 1) { if (k == 4) return 0; v[k] = x; z[k] = find_sign(w, x, right, ','); if (z[k] == x) return 0; }
  if (n != k || n < 2) return 0;
  bool apart = true;
  for (int p = 0; p < n; p++) {
    char *name = word_at(w, from[p]);
    for (int q = 0; q < n; q++) { apart &= !word_in(w, v[q], z[q], name); if (q != p && to[q] > from[q] + 1 && to[p] == from[p] + 1 && word_in(w, from[q], to[q], name)) return 0; } /* (i,xs[i])=... */
  }
  Buf b = {0};
  put(&b, "");
  if (apart) { for (int p = 0; p < n; p++) put(&b, fmt("%s=%s;", part(w, from[p], to[p]), part(w, v[p], z[p]))); return b.p; }
  for (int p = 0; p + 1 < n; p++) put(&b, fmt("%s=%s;", free_name(w, names_[p]), part(w, v[p], z[p])));
  put(&b, fmt("%s=%s;", part(w, from[n - 1], to[n - 1]), part(w, v[n - 1], z[n - 1])));
  for (int p = 0; p + 1 < n; p++) put(&b, fmt("%s=%s;", part(w, from[p], to[p]), free_name(w, names_[p])));
  return b.p;
}
