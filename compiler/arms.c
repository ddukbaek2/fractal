/* arms.c: a match that gives a value, a list out of two loops, two variables at once. included by habits.c */
static const char *const leaves_[] = {"return", "continue", "break", 0};
static const char *const matches_[] = {"match", "switch", 0};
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
  if (!arms) return 0;
  *at = e + 1 + sign(w, e + 1, ';');
  return fmt("match%s{%s%s}", of, arms, gap(w, e));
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
