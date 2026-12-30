/* throw of C#, where the one place that catches it is the end of the program:
     static int Main(string[] args){try{return Run(args);}catch(Fatal f){Console.Error.WriteLine(f.Message);return f.Code;}}
   There a throw is nothing else than what stands in that catch, and the end: throw new Fatal(text,2); becomes Fail(text,2);, a function that does it.
   There are no exceptions in Fractal. Whatever is not completely clear stays as it was written, and the check says what to write */
static const char *const calls_no_[] = {"if", "while", "for", "foreach", "switch", "catch", "return", "lock", "using", "nameof", "typeof", "sizeof", "default", "when", "in", "is", "and", "or", "not", "await", "checked", "unchecked", 0};
static bool written_here(Words *w, const char *name) { /* is there a function of this name in the program? */
  static const char *const no[] = {"new", "return", "else", "in", "is", "throw", "case", "await", "and", "or", "not", 0};
  for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, name) && sign(w, i + 1, '(') && ((sign(w, i - 1, 'a') && !in_words(w, i - 1, no)) || sign(w, i - 1, '>') || sign(w, i - 1, ']') || sign(w, i - 1, '?')) && !pair(w, i - 2, "=>")) return true;
  return false;
}
static bool may_throw(Words *w, int from, int to) { /* could an exception of the program come out of here? */
  for (int i = from; i < to; i++) {
    if (same_word(w, i, "throw")) return true;
    if (sign(w, i, 'a') && sign(w, i + 1, '(') && !in_words(w, i, calls_no_) && written_here(w, word_at(w, i))) return true;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strchr(word_at(w, i), '(')) return true;
  }
  return false;
}
static int opening(Words *w, int c) { /* the { of the } at c, or -1 */
  int deep = 0;
  for (int i = c; i >= 0; i--) { if (sign(w, i, '}')) deep++; if (sign(w, i, '{') && --deep == 0) return i; }
  return -1;
}
static int in_function(Words *w, int at) { /* the name of the function that at stands in, or -1 */
  for (int deep = 0, i = at; i > 1; i--) {
    if (sign(w, i, '}')) deep++;
    if (!sign(w, i, '{') || deep-- > 0) continue;
    deep = 0;
    if (!sign(w, i - 1, ')')) continue;
    int o = i - 1;
    for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
    if (o > 1 && sign(w, o - 1, 'a') && !in_words(w, o - 1, calls_no_)) return o - 1;
  }
  return -1;
}
static int header_start(Words *w, int name) { int i = name; while (i > 0 && !strchr("{};", w->w[i - 1].k)) i--; return i; }
static bool ends_label(Words *w, int i) { /* is the : at i the one of case 3: or default: ? */
  for (int k = i - 1; k >= 0 && !strchr("{};", w->w[k].k); k--) { if (same_word(w, k, "case") || same_word(w, k, "default")) return true; if (sign(w, k, '?')) return false; }
  return false;
}
static bool always_leaves(Words *w, int a, int b) { /* ...if(x){return 1;}else{return 2;} */
  int last = a;
  for (int k = a; k < b;) { int e = statement_end(w, k, b); if (e <= k) return false; last = k; k = e; }
  if (last >= b) return false;
  if (in_words(w, last, (const char *const[]){"return", "throw", 0})) return true;
  if (sign(w, last, '{')) return always_leaves(w, last + 1, closing(w, last, b));
  if (same_word(w, last, "match") && sign(w, last + 1, '(')) { /* match(r){Ok(x){return x;}Err(e){return 1;}} */
    int o = closing(w, last + 1, b) + 1, c = o < b && sign(w, o, '{') ? closing(w, o, b) : b, k = o + 1;
    if (c >= b) return false;
    while (k < c) { while (k < c && !sign(w, k, '{')) k = sign(w, k, '(') ? closing(w, k, c) + 1 : k + 1; if (k >= c || !always_leaves(w, k + 1, closing(w, k, c))) return false; k = closing(w, k, c) + 1; }
    return k > o + 1;
  }
  if (!same_word(w, last, "if") || !sign(w, last + 1, '(')) return false;
  int then = closing(w, last + 1, b) + 1, e = statement_end(w, then, b);
  return e < b && same_word(w, e, "else") && always_leaves(w, then, e) && always_leaves(w, e + 1, b);
}
static char *thrown_as(Words *w, int c) { /* c: the word class of class Fatal:Exception{...}. 0: it stays */
  static const char *const its_kind[] = {"Exception", "ApplicationException", 0};
  char *X = word_at(w, c + 1), *params = 0, *names[8], *types[8], *message = 0, *f = 0;
  int k = c + 2, primary = 0, end, nf = 0;
  if (sign(w, k, '(')) { primary = k; k = closing(w, k, w->n) + 1; } /* class Fatal(string message,int code):Exception(message) */
  if (!sign(w, k, ':') || !in_words(w, k + 1, its_kind)) return 0;
  k += 2;
  if (primary) { if (!sign(w, k, '(')) return 0; params = part(w, primary + 1, closing(w, primary, w->n)); message = part(w, k + 1, closing(w, k, w->n)); k = closing(w, k, w->n) + 1; }
  if (primary && sign(w, k, ';')) end = k + 1;
  else if (!sign(w, k, '{') || (end = closing(w, k, w->n) + 1) > w->n) return 0;
  char *values[8] = {0};
  for (int i = k + 1; i < end - 1;) { /* its fields, and the one constructor */
    while (in_words(w, i, (const char *const[]){"public", "private", "internal", "protected", "readonly", 0})) i++;
    if (same_word(w, i, X) && sign(w, i + 1, '(')) {
      int o = i + 1, z = closing(w, o, end);
      if (params || !sign(w, z + 1, ':') || !same_word(w, z + 2, "base") || !sign(w, z + 3, '(')) return 0;
      params = part(w, o + 1, z);
      int b = closing(w, z + 3, end);
      message = part(w, z + 4, b);
      int s = b + 1, stop;
      if (pair(w, s, "=>")) { s += 2; stop = find_sign(w, s, end, ';') + 1; i = stop; }
      else if (sign(w, s, '{')) { stop = closing(w, s, end); s++; i = stop + 1; }
      else return 0;
      while (s < stop) { /* Code=code; this.Code=code; */
        if (same_word(w, s, "this") && sign(w, s + 1, '.')) s += 2;
        int e = find_sign(w, s, stop, ';'), q = 0;
        if (!sign(w, s, 'a') || !sign(w, s + 1, '=') || e >= stop) return 0;
        while (q < nf && !same_word(w, s, names[q])) q++;
        if (q == nf) { if (nf == 8) return 0; names[nf] = word_at(w, s); types[nf] = ""; nf++; }
        values[q] = part(w, s + 2, e);
        s = e + 1;
      }
      continue;
    }
    int t = type_end(w, i, end), s = t; /* int Code; int Code{get;} int Code{get;}=code; */
    if (t <= i || !sign(w, t, 'a') || nf == 8) return 0;
    int q = 0;
    while (q < nf && !same_word(w, t, names[q])) q++;
    if (q == nf) { names[nf] = word_at(w, t); nf++; }
    types[q] = part(w, i, t);
    s = t + 1;
    if (sign(w, s, '{')) { s = closing(w, s, end) + 1; if (sign(w, s, '=') && !pair(w, s, "=>")) { int e = find_sign(w, s, end, ';'); values[q] = part(w, s + 1, e); s = e + 1; } }
    else if (sign(w, s, '=') && !pair(w, s, "=>")) { int e = find_sign(w, s, end, ';'); values[q] = part(w, s + 1, e); s = e + 1; }
    else if (sign(w, s, ';')) s++;
    else return 0;
    i = s;
  }
  if (!params || !message) return 0;
  /* the one catch */
  int at = 0, sites = 0;
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "catch") && sign(w, i + 1, '(') && same_word(w, i + 2, X)) { at = i; sites++; }
  if (sites != 1) return 0;
  int z = closing(w, at + 1, w->n), h = z + 1, he = sign(w, h, '{') ? closing(w, h, w->n) : w->n, tc = at - 1, to = sign(w, tc, '}') ? opening(w, tc) : -1;
  if (he >= w->n || to < 1 || !same_word(w, to - 1, "try") || same_word(w, he + 1, "catch") || same_word(w, he + 1, "finally")) return 0;
  if (z == at + 4) f = word_at(w, at + 3);
  else if (z != at + 3) return 0;
  int g = in_function(w, to - 1);
  if (g < 0) return 0;
  bool main_ = same_word(w, g, "Main");
  if (!main_) { /* return Run(args); of Main is the only call */
    int calls = 0, call = 0;
    for (int i = 0; i + 1 < w->n; i++) if (i != g && same_word(w, i, word_at(w, g)) && sign(w, i + 1, '(')) { calls++; call = i; }
    int in = calls == 1 ? in_function(w, call) : -1;
    if (in < 0 || !same_word(w, in, "Main") || !same_word(w, call - 1, "return") || !sign(w, closing(w, call + 1, w->n) + 1, ';')) return 0;
  }
  /* what it does: every return in it is the end of the program */
  int last = he - 1;
  while (last > h && !strchr(";{}", w->w[last - 1].k)) last--;
  bool falls = last <= h + 0 || !same_word(w, last, "return");
  if (falls && !(main_ && sign(w, he + 1, '}') && opening(w, he + 1) == closing(w, g + 1, w->n) + 1)) return 0;
  if (falls && bare_place(w, to - 1)) return 0; /* foreach(var x in xs)try{...}catch(E e){...}: the next round comes behind it */ /* behind it Main ends, and not a loop in it */
  static const char *const fine[] = {"return", "if", "else", "true", "false", "null", "int", "string", "var", "is", "not", "new", "foreach", "for", "in", 0};
  Buf does = {0};
  put(&does, "");
  char *mine[8];
  int nmine = 0;
  for (int i = h + 1; i < he; i++) { /* it knows nothing of the function that it stood in */
    if (sign(w, i, 'a') && !of_it(w, i) && !in_words(w, i, fine) && islower((unsigned char)*word_at(w, i)) && !(f && same_word(w, i, f))) {
      bool known = false;
      for (int q = 0; q < nmine; q++) known |= same_word(w, i, mine[q]);
      if (!known && (sign(w, i - 1, 'a') || sign(w, i - 1, '>') || sign(w, i - 1, ']')) && !same_word(w, i - 1, "return") && nmine < 8) { mine[nmine++] = word_at(w, i); known = true; }
      if (!known) return 0;
    }
    if (same_word(w, i, "throw") || same_word(w, i, "try")) return 0;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"cannot read {path}" */
      char *t = word_at(w, i);
      bool in = false;
      for (int k = 2; t[k]; k++) {
        if (t[k] == '{') { if (t[k + 1] == '{') k++; else in = true; continue; }
        if (t[k] == '}') in = false;
        if (!in || !islower((unsigned char)t[k]) || name_sign(t[k - 1]) || t[k - 1] == '.') continue;
        int e = k;
        while (name_sign(t[e])) e++;
        char *x = slice(t, k, e);
        bool known = (f && eq(x, f)) || eq(x, "true") || eq(x, "false") || eq(x, "null");
        for (int q = 0; q < nmine; q++) known |= eq(x, mine[q]);
        if (!known) return 0;
        k = e - 1;
      }
    }
  }
  for (int i = h + 1, done = h + 1; i <= he; i++) {
    if (i == he) { put(&does, part(w, done, he)); break; }
    if (!same_word(w, i, "return")) continue;
    int e = find_sign(w, i, he, ';');
    if (e >= he) return 0;
    put(&does, part(w, done, i));
    put(&does, fmt("Environment.Exit(%s);", e == i + 1 ? "0" : part(w, i + 1, e)));
    done = e + 1;
    i = e;
  }
  if (falls && !same_word(w, last, "Environment") && !always_leaves(w, h + 1, he)) put(&does, "Environment.Exit(0);");
  char *body = does.p, *before = "";
  if (f) {
    Words m = words_of(fmt("%s", message)), all = words_of(fmt("%s", params));
    char *said = "message";
    if (m.n == 1 && sign(&m, 0, 'a')) said = message;
    else if (word_in(&all, 0, all.n, "message")) said = "said";
    if (said != message && strstr(body, fmt("%s.Message", f))) before = fmt("string %s=%s;", said, message);
    body = named_anew(body, fmt("%s.Message", f), said);
    for (int q = 0; q < nf; q++) {
      char *path = fmt("%s.%s", f, names[q]);
      if (strcmp(named_anew(body, path, "\1"), body) == 0) continue;
      if (!values[q]) return 0;
      Words v = words_of(fmt("%s", values[q]));
      if (v.n != 1) return 0;
      body = named_anew(body, path, values[q]);
    }
    if (strcmp(named_anew(body, f, "\1"), body)) return 0; /* the object itself: Console.WriteLine(f) */
  }
  char *stop = 0, *const want[] = {"Fail", "Stop", "GiveUp", "Leave"};
  for (int q = 0; q < 4 && !stop; q++) if (!word_in(w, 0, w->n, want[q])) stop = want[q];
  if (!stop) return 0;
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "throw") && same_word(w, i + 1, "new") && same_word(w, i + 2, X)) { /* in the constructor of a class that others come from: those get their Begin */
    int in = in_function(w, i);
    for (int q = 1; in > 0 && q < w->n; q++) if (sign(w, q, ':') && same_word(w, q + 1, word_at(w, in)) && sign(w, q - 1, 'a') && same_word(w, q - 2, "class")) return 0;
  }
  /* no other try gets one of them */
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{') && i != to - 1) {
    int e = closing(w, i + 1, w->n), k_ = e + 1;
    bool all = false;
    while (same_word(w, k_, "catch")) {
      int o = k_ + 1;
      all |= !sign(w, o, '(') || in_words(w, o + 1, its_kind);
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) return 0;
      k_ = closing(w, o, w->n) + 1;
    }
    if (all && may_throw(w, i + 2, e)) return 0;
  }
  /* the functions that make one: static Fatal At(int line,string text){return new Fatal($"{line}: {text}",2);} */
  char *makers[8];
  int nmakers = 0;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) if (same_word(w, i, X) && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && !same_word(w, i - 1, "new") && !(i >= c && i < end)) {
    if (nmakers == 8) return 0;
    makers[nmakers++] = word_at(w, i + 1);
    cut_words(w, i, i + 1, "void");
  }
  for (int i = 0; i < w->n; i++) {
    if (i == c) { i = end - 1; continue; }
    if (i == at) { i = at + 3 + (f != 0); continue; }
    bool throw_ = same_word(w, i, "throw"), back = same_word(w, i, "return"), arrow = pair(w, i, "=>");
    if (throw_ || back || arrow) {
      int v = i + 1 + arrow, call = same_word(w, v, "new") ? v + 1 : v, name = call;
      bool new_ = call > v && same_word(w, call, X), made = false;
      if (call == v) { if (sign(w, v, 'a') && sign(w, v + 1, '.') && sign(w, v + 2, 'a')) name = v + 2; for (int q = 0; q < nmakers; q++) made |= same_word(w, name, makers[q]); made = made && sign(w, name + 1, '('); }
      if (!new_ && !made) { if (throw_) { if (sign(w, v, ';') || same_word(w, v, f ? f : "")) return 0; if (!same_word(w, v, "new")) return 0; } continue; } /* throw new OtherOne(...); has its own turn */
      int o = name + 1, zc = sign(w, o, '(') ? closing(w, o, w->n) : w->n;
      if (zc >= w->n || !sign(w, zc + 1, ';')) return 0;
      if (throw_) {
        bool label = sign(w, i - 1, ':');
        if (!(strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else") || (label && ends_label(w, i - 1)))) return 0; /* x??throw new Fatal("no x") */
        cut_words(w, i, zc + 2, fmt("%s(%s);%s", new_ ? stop : part(w, v, o), part(w, o + 1, zc), label && !same_word(w, zc + 2, "break") ? "break;" : ""));
      } else if (new_) {
        int in = in_function(w, i);
        bool maker = false;
        for (int q = 0; q < nmakers; q++) maker |= arrow ? sign(w, i - 1, ')') : in >= 0 && same_word(w, in, makers[q]);
        if (!maker) return 0;
        cut_words(w, i, zc + 2, fmt("%s%s(%s);", arrow ? "=>" : "", stop, part(w, o + 1, zc)));
      } else { if (back) cut_words(w, i, i + 1, ""); }
      i = v + (new_ ? 1 : 0);
      continue;
    }
    if (same_word(w, i, X) && !(sign(w, i + 1, 'a') && sign(w, i + 2, '('))) return 0; /* it is used for something else too */
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), X)) return 0;
  }
  int from = c;
  while (from > 0 && in_words(w, from - 1, (const char *const[]){"public", "internal", "private", "sealed", "static", 0})) from--;
  cut_words(w, from, end, "");
  int head = header_start(w, g);
  if (head >= from && head < end) return 0;
  cut_words(w, head, head, fmt("static void %s(%s){%s%s}\n", stop, params, before, body));
  cut_words(w, to - 1, to + 1, "");
  cut_words(w, tc, he + 1, "");
  return with_habits(w->s);
}
static char *no_throw(Words *w) {
  for (int i = 0; i + 4 < w->n; i++) if (same_word(w, i, "class") && sign(w, i + 1, 'a')) { char *now = thrown_as(w, i); if (now) return now; }
  return 0;
}
