/* habits.c: what the hand writes out of habit from other languages, and what can only mean one thing, is put into the one form before anything else reads it.
   here are whole statements: if without { }, for(int i=0;i<n;i++), foreach, do, switch, c?a:b, a??b. server.c has what is smaller.
   whatever is unclear stays as it is, and the parser says what to write */
static bool shaped; /* something was changed */
static char *statements(Words *w, int a, int end, const char *step);
static char *part(Words *w, int a, int b) { return a < b ? slice(w->s, w->w[a].from, w->w[b - 1].to) : ""; }
static char *gap(Words *w, int i) { return i > 0 && i < w->n ? slice(w->s, w->w[i - 1].to, w->w[i].from) : ""; } /* line ends and spaces stay: a message says the line */
static bool pair(Words *w, int i, const char *two) { return sign(w, i, two[0]) && sign(w, i + 1, two[1]) && w->w[i].to == w->w[i + 1].from; }
static bool in_words(Words *w, int i, const char *const *all) { for (; *all; all++) if (same_word(w, i, *all)) return true; return false; }
static int find_question(Words *w, int a, int b) { /* the ? of c?a:b */
  for (int i = a; i < b; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, b); continue; }
    if (sign(w, i, '?') && !pair(w, i, "??") && !pair(w, i, "?.") && i > a) return i;
    if (pair(w, i, "??")) return b;
  }
  return b;
}
static int find_other(Words *w, int q, int b) { /* its : */
  int deep = 0;
  for (int i = q + 1; i < b; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, b); continue; }
    if (sign(w, i, '?')) deep++;
    if (sign(w, i, ':') && !deep--) return i;
  }
  return b;
}
static char *bare_(Words *w, int a, int b) { return sign(w, a, '(') && closing(w, a, b) == b - 1 ? part(w, a + 1, b - 1) : part(w, a, b); }
static char *if_else(Words *w, int a, int b, const char *head) { /* head c?x:y; */
  int q = find_question(w, a, b);
  if (q >= b) return fmt("%s%s;", head, part(w, a, b));
  int o = find_other(w, q, b);
  if (o >= b || o == q + 1 || o + 1 == b) return 0;
  char *x = if_else(w, q + 1, o, head), *y = if_else(w, o + 1, b, head);
  if (!x || !y) return 0;
  bool gives = eq(head, "return ");
  return fmt("if(%s){%s}%s", bare_(w, a, q), x, gives ? y : !strncmp(y, "if(", 3) ? fmt("else %s", y) : fmt("else{%s}", y));
}
static bool plain_path(Words *w, int a, int b) { for (int i = a; i < b; i++) if (!sign(w, i, (i - a) % 2 ? '.' : 'a')) return false; return (b - a) % 2 == 1; } /* a.b.c */
static char *simple_statement(Words *w, int a, int s) { /* a..s, ended by ; */
  if (same_word(w, a, "return")) {
    if (find_question(w, a + 1, s) < s) return if_else(w, a + 1, s, "return ");
    for (int i = a + 1; i < s; i++) {
      if (strchr("([{", w->w[i].k)) { i = closing(w, i, s); continue; }
      if (pair(w, i, "??") && plain_path(w, a + 1, i)) return fmt("if(%s==null){return %s;}return %s;", part(w, a + 1, i), part(w, i + 2, s), part(w, a + 1, i));
    }
    return 0;
  }
  int e = a, t = type_end(w, a, s);
  for (; e < s && !(sign(w, e, '=') && !pair(w, e, "==") && !pair(w, e, "=>")); e++) if (strchr("([{", w->w[e].k)) e = closing(w, e, s);
  if (e >= s || e == a || strchr("=!<>", w->w[e - 1].k)) return 0;
  int name = t > a && t + 1 == e && sign(w, t, 'a') ? t : a; /* int x=... */
  if (pair(w, e - 2, "??") && plain_path(w, name, e - 2)) return fmt("if(%s==null){%s=%s;}", part(w, name, e - 2), part(w, name, e - 2), part(w, e + 1, s));
  if (find_question(w, e + 1, s) < s) return if_else(w, e + 1, s, part(w, name, e + 1));
  for (int i = e + 1; i < s; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, s); continue; }
    if (pair(w, i, "??") && plain_path(w, name, e)) {
      char *x = part(w, name, e);
      return fmt("%s=%s;if(%s==null){%s=%s;}", x, part(w, e + 1, i), x, x, part(w, i + 2, s));
    }
  }
  return 0;
}
static char *one_statement(Words *w, int *at, int end, const char *step);
static char *block_of(Words *w, int *at, int end, const char *step) {
  if (*at >= end) return "";
  if (sign(w, *at, '{')) {
    int c = closing(w, *at, end);
    char *in = statements(w, *at + 1, c, step);
    bool closed = c < end;
    *at = closed ? c + 1 : end;
    return fmt("{%s%s", in, closed ? fmt("%s}", gap(w, c)) : "");
  }
  shaped = true;
  return fmt("{%s}", one_statement(w, at, end, step));
}
static bool changes(Words *w, int i) { /* is the variable at i given another value here? */
  if (i > 1 && (pair(w, i - 2, "++") || pair(w, i - 2, "--"))) return true;
  int b = path_end(w, i) + 1;
  while (sign(w, b, '[')) b = closing(w, b, w->n) + 1;
  if (sign(w, b, '=')) return !pair(w, b, "==");
  return pair(w, b, "++") || pair(w, b, "--") || (b < w->n && strchr("+-*/%", w->w[b].k) && sign(w, b + 1, '=') && w->w[b].to == w->w[b + 1].from);
}
static bool stays_same(Words *w, int a, int b, int from, int to) { /* is a..b the same in every round of from..to? */
  static const char *const quiet[] = {"length", "Length", "Count", "size", "len", 0};
  static const char *const reads[] = {"length", "contains", "find", "get", "print", "trim", "upper", "lower", "starts", "ends", "is_digit", "is_letter", "is_space", "code", "compare", "chars", "maximum", "minimum", "absolute", "floor", 0};
  bool length = false;
  for (int i = a; i < b; i++) {
    if (sign(w, i, '(') && !(in_words(w, i - 1, quiet) && sign(w, i + 1, ')'))) return false;
    length |= in_words(w, i, quiet);
    if (sign(w, i, '?')) return false;
  }
  for (int i = a; i < b; i++) if (sign(w, i, 'a') && !sign(w, i - 1, '.')) {
    if (same_word(w, i, "this")) length = true;
    for (int k = from; k < to; k++) if (same_word(w, k, word_at(w, i)) && !sign(w, k - 1, '.') && changes(w, k)) return false;
  }
  if (length) for (int k = from; k < to; k++) if (sign(w, k, 'a') && sign(w, k + 1, '(') && !in_words(w, k, reads) && !same_word(w, k, "if") && !same_word(w, k, "for") && !same_word(w, k, "while") && !same_word(w, k, "match") && !same_word(w, k, "switch") && !same_word(w, k, "foreach")) {
    /* another list may get longer: ys.push(x) */
    bool other = sign(w, k - 1, '.') && (same_word(w, k, "push") || same_word(w, k, "add") || same_word(w, k, "Add") || same_word(w, k, "append") || same_word(w, k, "put"));
    int r = k;
    while (sign(w, r - 1, '.') && sign(w, r - 2, 'a')) r -= 2;
    for (int i = a; other && i < b; i++) if (sign(w, i, 'a') && !sign(w, i - 1, '.') && (same_word(w, r, word_at(w, i)) || same_word(w, i, "this"))) other = false;
    if (!other) return false;
  }
  return true;
}
static char *one_each(Words *w, int a, int b) { /* i=0,j=9: one statement for each */
  Buf out = {0};
  put(&out, "");
  while (a < b) {
    int c = find_sign(w, a, b, ','), t = type_end(w, a, c);
    put(&out, fmt("%s;", part(w, t > a && sign(w, t, 'a') && t < c ? t : a, c)));
    a = c + 1;
  }
  return out.p;
}
static char *counting(Words *w, int c, int *at, int end) { /* for(int i=0;i<n;i++) from *at, its ) at c */
  int a = *at + 2, s1 = find_sign(w, a, c, ';'), s2 = find_sign(w, s1 + 1, c, ';'), body = c + 1, i = body;
  if (s2 >= c) return 0;
  bool was = shaped;
  char *inside = block_of(w, &i, end, 0);
  int t = type_end(w, a, s1), n = t > a && sign(w, t, 'a') ? t : a, up = s2 + 1;
  bool to = sign(w, s1 + 2, '<') && w->w[s1 + 2].to == w->w[s1 + 3].from && sign(w, s1 + 3, '=');
  int b = s1 + 3 + to;
  char *name = word_at(w, n);
  bool once = sign(w, n, 'a') && sign(w, n + 1, '=') && n + 2 < s1 && find_sign(w, n, s1, ',') == s1 && same_word(w, s1 + 1, name) && sign(w, s1 + 2, '<') && b < s2
    && ((c == up + 3 && same_word(w, up, name) && pair(w, up + 1, "++")) || (c == up + 3 && pair(w, up, "++") && same_word(w, up + 2, name)) || (c == up + 4 && same_word(w, up, name) && pair(w, up + 1, "+=") && same_word(w, up + 3, "1")))
    && find_sign(w, b, s2, '&') == s2 && find_sign(w, b, s2, '|') == s2 && stays_same(w, b, s2, body, i);
  for (int k = body; once && k < i; k++) once = !(same_word(w, k, name) && !sign(w, k - 1, '.') && changes(w, k));
  shaped = true;
  (void)was;
  *at = i;
  if (once) {
    char *last = part(w, b, s2);
    if (to) last = b + 1 == s2 && sign(w, b, '0') && strspn(last, "0123456789") == strlen(last) && strlen(last) < 18 ? fmt("%lld", strtoll(last, 0, 10) + 1) : fmt("%s+1", last);
    return fmt("for(%s in %s..%s)%s", name, part(w, n + 2, s1), last, inside);
  }
  char *step = one_each(w, up, c), *inner;
  i = body;
  if (sign(w, i, '{')) { int e = closing(w, i, end); inner = statements(w, i + 1, e, step); }
  else inner = one_statement(w, &i, end, step);
  return fmt("%swhile(%s){%s%s}", one_each(w, a, s1), s1 + 1 < s2 ? part(w, s1 + 1, s2) : "true", inner, step);
}
static char *switched(Words *w, int c, int e, const char *step) { /* switch(x){case 1:...break;default:...}. its ) at c, its } at e */
  Buf out = {0};
  char *rest = 0;
  bool values = true;
  put(&out, "");
  for (int i = c + 2; i < e;) {
    Buf when = {0};
    bool all = false;
    int from = i;
    while (i < e && (same_word(w, i, "case") || (same_word(w, i, "default") && sign(w, i + 1, ':')))) {
      if (same_word(w, i, "default")) { all = true; i += 2; continue; }
      int k = find_sign(w, i + 1, e, ':');
      if (k >= e || k == i + 1) return 0;
      for (int j = i + 1; j < k; j++) { if (!strchr("a.0\"'-", w->w[j].k) || (sign(w, j, 'a') && sign(w, j + 1, 'a'))) return 0; values &= !sign(w, j, 'a'); }
      put(&when, fmt("%s%s", when.n ? "|" : "", part(w, i + 1, k)));
      i = k + 1;
    }
    if (i == from) return 0;
    int k = i, last = i; /* last: where the last statement begins */
    for (bool begins = true; k < e && !(begins && (same_word(w, k, "case") || (same_word(w, k, "default") && sign(w, k + 1, ':')))); k++) {
      if (begins && !sign(w, k, '}')) last = k;
      begins = false;
      if (strchr("([{", w->w[k].k)) { begins = sign(w, k, '{'); k = closing(w, k, e); }
      else if (sign(w, k, ';')) begins = true;
    }
    int next = k, a = i;
    bool ended = same_word(w, k - 2, "break") && sign(w, k - 1, ';');
    if (ended) k -= 2;
    if (sign(w, a, '{') && closing(w, a, k) == k - 1) {
      a++;
      k--;
      if (!ended && same_word(w, k - 2, "break") && sign(w, k - 1, ';')) { ended = true; k -= 2; }
      else if (!ended) return 0;
    }
    if (!ended && next < e && !same_word(w, last, "return") && !same_word(w, last, "continue")) return 0; /* it goes on into the next one */
    for (int j = a; j < k; j++) if (same_word(w, j, "break")) return 0;
    char *does = statements(w, a, k, step);
    if (all) rest = does;
    else put(&out, fmt("%s{%s}", when.p, does));
    i = next;
  }
  if (rest || values) put(&out, fmt("_{%s}", rest ? rest : ""));
  shaped = true;
  return out.p;
}
static char *one_statement(Words *w, int *at, int end, const char *step) {
  static const char *const other_if[] = {"elif", "elseif", "elsif", 0};
  int a = *at, i = a, c = sign(w, a + 1, '(') ? closing(w, a + 1, end) : end;
  if (sign(w, a, '{')) return block_of(w, at, end, step);
  if (c < end && (same_word(w, a, "if") || in_words(w, a, other_if))) {
    i = c + 1;
    char *then = block_of(w, &i, end, step);
    Buf b = {0};
    put(&b, fmt("if%s%s", part(w, a + 1, c + 1), then));
    if (in_words(w, i, other_if)) { shaped = true; put(&b, fmt("%selse ", gap(w, i))); put(&b, one_statement(w, &i, end, step)); }
    else if (same_word(w, i, "else")) {
      put(&b, fmt("%selse", gap(w, i)));
      i++;
      if (same_word(w, i, "if")) { put(&b, " "); put(&b, one_statement(w, &i, end, step)); }
      else put(&b, block_of(w, &i, end, step));
    }
    *at = i;
    return b.p;
  }
  if (c < end && same_word(w, a, "while")) {
    i = c + 1;
    if (!sign(w, i, ';')) { char *body = block_of(w, &i, end, 0); *at = i; return fmt("while%s%s", part(w, a + 1, c + 1), body); }
  }
  if (c < end && (same_word(w, a, "for") || same_word(w, a, "foreach"))) {
    if (find_sign(w, a + 2, c, ';') < c) { char *new_ = counting(w, c, at, end); if (new_) return new_; }
    else {
      int t = type_end(w, a + 2, c), n = t > a + 2 && sign(w, t, 'a') && !same_word(w, t, "in") && !same_word(w, t, "of") ? t : a + 2;
      char *head = part(w, a + 2, c);
      if (sign(w, n, 'a') && (sign(w, n + 1, ':') || same_word(w, n + 1, "of") || same_word(w, n + 1, "in"))) {
        int x = n + 2;
        if (!same_word(w, n + 1, "in") || n > a + 2) { shaped = true; head = fmt("%s in %s", word_at(w, n), part(w, x, c)); }
        if (same_word(w, x, "range") && sign(w, x + 1, '(') && closing(w, x + 1, c) == c - 1) { /* range(n) range(1,n) */
          int m = find_sign(w, x + 2, c - 1, ',');
          if (m == c - 1 && x + 2 < m) { shaped = true; head = fmt("%s in 0..%s", word_at(w, n), part(w, x + 2, m)); }
          else if (m < c - 1 && find_sign(w, m + 1, c - 1, ',') == c - 1) { shaped = true; head = fmt("%s in %s..%s", word_at(w, n), part(w, x + 2, m), part(w, m + 1, c - 1)); }
        }
        for (int k = x + 1; k < c; k++) if (pair(w, k, "..") && sign(w, k + 2, '=')) { shaped = true; head = fmt("%s in %s..%s+1", word_at(w, n), part(w, x, k), part(w, k + 3, c)); break; }
      }
      if (same_word(w, a, "foreach")) shaped = true;
      i = c + 1;
      char *body = block_of(w, &i, end, 0);
      *at = i;
      return fmt("for(%s)%s", head, body);
    }
  }
  if (same_word(w, a, "do") && sign(w, a + 1, '{')) {
    int e = closing(w, a + 1, end), close_ = e + 2 < end ? closing(w, e + 2, end) : end;
    bool goes_on_ = false;
    for (int k = a; k < e; k++) goes_on_ |= same_word(w, k, "continue");
    if (!goes_on_ && close_ < end && same_word(w, e + 1, "while") && sign(w, e + 2, '(')) {
      shaped = true;
      *at = sign(w, close_ + 1, ';') ? close_ + 2 : close_ + 1;
      return fmt("while(true){%sif(!%s){break;}}", statements(w, a + 2, e, 0), part(w, e + 2, close_ + 1));
    }
  }
  if (c < end && same_word(w, a, "switch") && sign(w, c + 1, '{')) {
    int e = closing(w, c + 1, end);
    char *arms = e < end ? switched(w, c, e, step) : 0;
    if (arms) { *at = e + 1; return fmt("match%s{%s}", part(w, a + 1, c + 1), arms); }
    *at = e < end ? e + 1 : end;
    return part(w, a, *at);
  }
  if (c < end && same_word(w, a, "match") && sign(w, c + 1, '{')) {
    int e = closing(w, c + 1, end);
    Buf b = {0};
    put(&b, fmt("match%s{", part(w, a + 1, c + 1)));
    for (i = c + 2; i < e;) {
      int o = find_sign(w, i, e, '{');
      if (o >= e) { put(&b, fmt("%s%s", gap(w, i), part(w, i, e))); break; }
      bool arrow = pair(w, o - 2, "=>"), other = same_word(w, i, "default") && o - (arrow ? 2 : 0) == i + 1;
      shaped |= arrow || other;
      put(&b, fmt("%s%s", gap(w, i), other ? "_" : part(w, i, arrow ? o - 2 : o)));
      i = o;
      put(&b, block_of(w, &i, e, step));
      if (arrow && sign(w, i, ',')) i++;
    }
    *at = e < end ? e + 1 : end;
    return fmt("%s%s%s", b.p, e < end ? gap(w, e) : "", e < end ? "}" : "");
  }
  if (step && same_word(w, a, "continue") && sign(w, a + 1, ';')) { *at = a + 2; return fmt("%scontinue;", step); }
  int s = find_sign(w, a, end, ';');
  *at = s < end ? s + 1 : end;
  char *new_ = s < end && s > a ? simple_statement(w, a, s) : 0;
  if (new_) shaped = true;
  return new_ ? new_ : part(w, a, *at);
}
static char *statements(Words *w, int a, int end, const char *step) {
  Buf b = {0};
  put(&b, "");
  for (int i = a; i < end;) {
    int was = i;
    put(&b, gap(w, i));
    put(&b, one_statement(w, &i, end, step));
    if (i <= was) i = was + 1;
  }
  return b.p;
}
static void shape(Words *w, int from, int end) { /* the inside of a function */
  shaped = false;
  char *new_ = statements(w, from, end, 0);
  if (shaped) { Habit k = {w->w[from - 1].to, end < w->n ? w->w[end].from : w->w[end - 1].to, new_}; ADD(habits_, nhabits, k); }
}
/* "a"+b+"c" is $"a{b}c". i: where a value begins. gives where it ends when it was put right, else i */
static int added_up(Words *w, int i, int end) {
  int from[64], to[64], n = 0, p = i;
  for (;; p++) {
    if (n == 64) return i;
    from[n] = p;
    for (; p < end; p++) {
      char k = w->w[p].k;
      if (strchr("([{", k)) { p = closing(w, p, end); if (p >= end) return i; continue; }
      if (strchr(";,)]}?:=<>!|&+", k)) break;
      if (k == '-' && p > from[n]) return i;
    }
    if (p == from[n]) return i;
    to[n++] = p;
    if (!sign(w, p, '+')) break;
    if (sign(w, p + 1, '+') || sign(w, p + 1, '=')) return i;
  }
  if (n < 2 || !((sign(w, from[0], '"') && to[0] == from[0] + 1) || (sign(w, from[1], '"') && to[1] == from[1] + 1))) return i;
  for (int k = 0; k < n; k++) for (int j = from[k]; j < to[k]; j++) if (sign(w, j, '"') && (sign(w, j + 1, '+') || sign(w, j - 1, '+')) && to[k] != from[k] + 1) return i; /* the inner one first */
  Buf b = {0};
  bool filled = false;
  for (int k = 0; k < n; k++) filled |= to[k] != from[k] + 1 || !sign(w, from[k], '"') || w->s[w->w[from[k]].from] == '$';
  put(&b, filled ? "$\"" : "\"");
  for (int k = 0; k < n; k++) {
    char *x = part(w, from[k], to[k]);
    size_t len = strlen(x);
    if (to[k] == from[k] + 1 && x[0] == '$') put_n(&b, x + 2, len - 3);
    else if (to[k] == from[k] + 1 && (x[0] == '"' || (x[0] == '\'' && len > 2))) {
      if (!strcmp(x, "'\"'")) x = "'\\\"'", len = 4;
      if (!strcmp(x, "'\\''")) x = "'''", len = 3;
      for (size_t j = 1; j + 1 < len; j++) { if (x[j] == '\\' && x[j + 1] == 'u') { while (j + 1 < len && x[j] != '}') put_n(&b, x + j++, 1); } else if (x[j] == '\\') put_n(&b, x + j++, 1); else if (filled && (x[j] == '{' || x[j] == '}')) put_n(&b, x + j, 1); put_n(&b, x + j, 1); }
    } else put(&b, fmt("{%s}", bare_(w, from[k], to[k])));
  }
  put(&b, "\"");
  cut_words(w, i, p, b.p);
  return p;
}
static char *joined_text(char *text) { /* `a ${b}`: $"a {b}". 0: there was none */
  Buf b = {0};
  int done = 0;
  for (int i = 0; text[i];) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) break; i = (int)(e - text) + 2; continue; }
    if (text[i] == '"') { i = text_end(text, i); continue; }
    if (text[i] == '\'') { int k = i + 1; if (text[k] == '\\') k++; if (text[k]) k++; while ((text[k] & 0xC0) == 0x80) k++; if (text[k] != '\'') for (k = i + 1; text[k] && text[k] != '\n' && text[k] != '\''; k++) {} i = text[k] ? k + 1 : k; continue; }
    if (text[i] != '`') { i++; continue; }
    int e = i + 1;
    bool filled = false;
    for (; text[e] && text[e] != '`'; e++) {
      if (text[e] == '\\' && text[e + 1]) { e++; continue; }
      if (text[e] == '$' && text[e + 1] == '{') {
        int deep = 0;
        filled = true;
        for (e++; text[e]; e++) { if (text[e] == '`') return 0; if (text[e] == '"') { e = text_end(text, e) - 1; continue; } deep += text[e] == '{' ? 1 : text[e] == '}' ? -1 : 0; if (!deep) break; }
        if (!text[e]) return 0;
      }
    }
    if (!text[e]) return 0;
    put_n(&b, text + done, (size_t)(i - done));
    put(&b, filled ? "$\"" : "\"");
    for (int k = i + 1; k < e; k++) {
      if (text[k] == '\\' && (text[k + 1] == '`' || text[k + 1] == '$')) { put_n(&b, text + ++k, 1); continue; }
      if (text[k] == '\\') { put_n(&b, text + k++, 2); continue; }
      if (text[k] == '$' && text[k + 1] == '{') { int from = ++k, deep = 0; for (;; k++) { if (text[k] == '"') { k = text_end(text, k) - 1; continue; } deep += text[k] == '{' ? 1 : text[k] == '}' ? -1 : 0; if (!deep) break; } put_n(&b, text + from, (size_t)(k + 1 - from)); continue; }
      if (text[k] == '\n') put(&b, "\\n");
      else if (text[k] == '\r') continue;
      else if (text[k] == '"') put(&b, "\\\"");
      else if (filled && (text[k] == '{' || text[k] == '}')) { put_n(&b, text + k, 1); put_n(&b, text + k, 1); }
      else put_n(&b, text + k, 1);
    }
    put(&b, "\"");
    done = i = e + 1;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static int value_end(Words *w, int i, int end) { /* behind the value that begins at i: a text, a number, a.b(c)[d] */
  if (i >= end || !strchr("a0\"'([", w->w[i].k)) return i;
  if (strchr("([", w->w[i].k)) i = closing(w, i, end);
  for (i++; i < end;) {
    if (sign(w, i, '.') && !pair(w, i, "..") && i + 1 < end && strchr("a0", w->w[i + 1].k)) { i += 2; continue; }
    if (strchr("([", w->w[i].k) && closing(w, i, end) < end) { i = closing(w, i, end) + 1; continue; }
    break;
  }
  return i;
}
static bool can_be_small(const char *s) { return isupper((unsigned char)*s) && (!is_upper(s) || !s[1]); } /* Name, X. not LIMIT */
static char *small_name(const char *s) { /* ToUpper: to_upper */
  Buf b = {0};
  put(&b, "");
  for (int i = 0; s[i]; i++) {
    bool up = isupper((unsigned char)s[i]);
    if (up && i && (!isupper((unsigned char)s[i - 1]) || (s[i + 1] && islower((unsigned char)s[i + 1])))) put(&b, "_");
    put(&b, (char[]){(char)tolower((unsigned char)s[i]), 0});
  }
  return b.p;
}
static bool own_file(const char *base) { for (int i = 0; i < nfiles; i++) if (eq(files[i]->base, base)) return true; return false; }
static bool is_variable(Words *w, int i) { for (int k = 0; k < w->n; k++) if (same_word(w, k, word_at(w, i)) && !sign(w, k + 1, '(')) return true; return false; } /* sum=0; */
static bool pairs_of(Words *w, int from, int end) { /* for(k,v in ages){...}: for(k in ages){v=ages.get(k);...}. for(var e in ages){e.Key e.Value} */
  static const char *const all[] = {"items", "entries", "iter", "Entries", 0};
  for (int i = from; i < end; i++) {
    if (!(same_word(w, i, "for") || same_word(w, i, "foreach")) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, end), a = i + 2, in = a, open = c + 1;
    if (c >= end || !sign(w, open, '{')) continue;
    if (same_word(w, a, "var") || same_word(w, a, "let") || same_word(w, a, "const")) a++;
    bool two = (sign(w, a, '(') || sign(w, a, '[')) && sign(w, a + 1, 'a') && sign(w, a + 2, ',') && sign(w, a + 3, 'a') && closing(w, a, c) == a + 4;
    int k = two ? a + 1 : a, v = k + 2;
    if (!two && !(sign(w, k, 'a') && sign(w, k + 1, ',') && sign(w, v, 'a'))) v = 0;
    in = two ? a + 5 : v ? v + 1 : a + 1;
    if (!sign(w, k, 'a') || !(same_word(w, in, "in") || same_word(w, in, "of"))) continue;
    int x = in + 1, e = c;
    bool counted = same_word(w, x, "enumerate") && sign(w, x + 1, '(') && closing(w, x + 1, c) == c - 1;
    if (counted) { x += 2; e--; }
    else if (sign(w, x, 'a') && same_word(w, x, "Object") && same_word(w, x + 2, "entries") && sign(w, x + 3, '(')) { x += 4; e--; }
    else if (e - 3 > x && sign(w, e - 1, ')') && sign(w, e - 2, '(') && in_words(w, e - 3, all) && sign(w, e - 4, '.')) e -= 4;
    char *from_ = part(w, x, e), *key = word_at(w, k), *first = "";
    if (!plain_path(w, x, e)) {
      if (!v || x >= e) continue;
      first = fmt("%s_%s=%s;", word_at(w, v), counted ? "list" : "map", from_);
      from_ = fmt("%s_%s", word_at(w, v), counted ? "list" : "map");
    }
    if (v) {
      char *loop = counted ? fmt("for(%s in 0..%s.length()){%s=%s[%s];", key, from_, word_at(w, v), from_, key) : fmt("for(%s in %s){%s=%s.get(%s);", key, from_, word_at(w, v), from_, key);
      cut_words(w, i, open + 1, fmt("%s%s", first, loop));
      return true;
    }
    bool any = false;
    for (int j = open, stop = closing(w, open, end); j < stop; j++) if (same_word(w, j, key) && !sign(w, j - 1, '.') && sign(w, j + 1, '.') && !sign(w, j + 3, '(')) {
      if (same_word(w, j + 2, "Key")) { any = true; cut_words(w, j, j + 3, key); }
      else if (same_word(w, j + 2, "Value")) { any = true; cut_words(w, j, j + 3, fmt("%s.get(%s)", from_, key)); }
    }
    if (any) return true;
  }
  return false;
}
static void small_habits(Words *w, int from, int end);
static int value_start(Words *w, int dot);
static bool stands_alone(Words *w, int a, int b) { /* the value from a to b needs no ( ) where it is */
  bool left = a == 0 || (strchr("(,;{}=&|:?[", w->w[a - 1].k) && !pair(w, a - 2, "==") && !pair(w, a - 2, "!=")) || same_word(w, a - 1, "return") || same_word(w, a - 1, "in");
  return left && (b >= w->n || strchr("),;&|?:]}", w->w[b].k));
}
static bool one_value(Words *w, int o, int c, int *a, int *b, int *body) { /* (x=>...) (x)=>... (a,b)=>... lambda x:... |x|... between the ( ) at o and c */
  int i = o + 1;
  *b = 0;
  if (same_word(w, i, "key") && sign(w, i + 1, '=')) i += 2;
  if (same_word(w, i, "lambda") || sign(w, i, '|')) {
    char stop = sign(w, i, '|') ? '|' : ':';
    *a = i + 1;
    if (!sign(w, *a, 'a')) return false;
    if (sign(w, *a + 1, ',') && sign(w, *a + 2, 'a')) *b = *a + 2;
    i = (*b ? *b : *a) + 1;
    if (!sign(w, i, stop)) return false;
    *body = i + 1;
  } else {
    bool round = sign(w, i, '(');
    *a = i + round;
    if (!sign(w, *a, 'a')) return false;
    if (round && sign(w, *a + 1, ',') && sign(w, *a + 2, 'a')) *b = *a + 2;
    i = (*b ? *b : *a) + 1 + round;
    if ((round && !sign(w, i - 1, ')')) || !(pair(w, i, "=>") || pair(w, i, "->"))) return false;
    *body = i + 2;
  }
  return *body < c && find_sign(w, *body, c, ',') >= c;
}
static char *with_name(Words *w, int from, int to, char *old, char *new_) { /* a.price as b.price */
  Buf b = {0};
  put(&b, "");
  for (int i = from; i < to; i++) put(&b, same_word(w, i, old) && !sign(w, i - 1, '.') ? new_ : word_at(w, i));
  return b.p;
}
static char *key_of_two(Words *w, char *a, char *b, int from, int to) { /* (a,b)=>a.price-b.price: a.price. b.price-a.price: -b.price. 0: something else */
  static const char *const asks[] = {"CompareTo", "compareTo", "localeCompare", "cmp", "compare", "compare_to", "locale_compare", 0};
  int m = from;
  for (; m < to; m++) { if (strchr("([{", w->w[m].k)) { m = closing(w, m, to); continue; } if (sign(w, m, '-') || (sign(w, m, '.') && in_words(w, m + 1, asks) && sign(w, m + 2, '('))) break; }
  if (m >= to || m == from) return 0;
  bool minus = sign(w, m, '-');
  int r = minus ? m + 1 : m + 3, e = minus ? to : to - 1;
  if (r >= e || (!minus && closing(w, m + 2, to) != to - 1)) return 0;
  char *left = part(w, from, m), *right = part(w, r, e);
  bool one = !strcmp(with_name(w, from, m, a, b), with_name(w, r, e, "", "")) && strcmp(left, right);
  bool two = !one && !strcmp(with_name(w, from, m, b, a), with_name(w, r, e, "", "")) && strcmp(left, right);
  if (one) return left;
  return two && minus ? fmt("-%s", plain_path(w, r, e) || (path_end(w, r) + 1 < e && closing(w, path_end(w, r) + 1, e) == e - 1) ? right : fmt("(%s)", right)) : 0;
}
static int lambdas(Words *w, int dot, int end) { /* cards.map(c=>c.price): [c.price for c in cards]. the end of it, or 0 */
  static const char *const maps[] = {"map", "Select", "select", 0}, *const filters[] = {"filter", "Where", "where", 0}, *const sums[] = {"sum", "Sum", 0}, *const highest[] = {"max", "Max", "maximum", 0}, *const lowest[] = {"min", "Min", "minimum", 0}, *const any[] = {"any", "Any", "some", 0}, *const every[] = {"all", "All", "every", 0}, *const counts[] = {"count", "Count", 0}, *const sorts[] = {"sort", "Sort", "sort_by", "sort_by_key", 0}, *const each[] = {"forEach", "ForEach", "for_each", 0}, *const lists[] = {"ToList", "ToArray", "toList", "to_list", "toArray", "collect", "to_array", 0};
  int name = dot + 1, o = dot + 2, c = closing(w, o, end), a, b, body, start;
  if (c >= end) return 0;
  if (c == o + 1 && in_words(w, name, lists) && sign(w, dot - 1, ']') && (start = value_start(w, dot)) >= 0 && sign(w, start, '[')) {
    bool made = false;
    for (int i = start; i < dot; i++) made |= same_word(w, i, "for");
    if (made) { cut_words(w, dot, c + 1, ""); return c; }
  }
  if (!one_value(w, o, c, &a, &b, &body) || (start = value_start(w, dot)) < 0) return 0;
  int stop = c;
  if (sign(w, body, '{')) {
    if (closing(w, body, c) != c - 1) return 0;
    if (same_word(w, body + 1, "return") && find_sign(w, body, c - 1, ';') == c - 2) { body += 2; stop = c - 2; }
    else if (!in_words(w, name, each)) return 0;
  }
  char *x = word_at(w, a), *of = part(w, start, dot), *e = part(w, body, stop), *new_ = 0;
  if (in_words(w, name, sorts)) {
    if (!plain_path(w, start, dot)) return 0;
    if (b) { char *key = key_of_two(w, x, word_at(w, b), body, stop); if (!key) return 0; e = key; }
    cut_words(w, dot, c + 1, fmt(".sort_by([%s for %s in %s])", e, x, of));
    return c;
  }
  if (b) return 0;
  if (in_words(w, name, each)) {
    if (!(start == 0 || strchr(";{}", w->w[start - 1].k)) || !sign(w, c + 1, ';')) return 0;
    for (int i = body; i < stop; i++) if (same_word(w, i, "return")) return 0;
    cut_words(w, start, c + 2, sign(w, body, '{') ? fmt("for(%s in %s)%s", x, of, e) : fmt("for(%s in %s){%s;}", x, of, e));
    return c + 1;
  }
  char *these = fmt("[%s for %s in %s]", e, x, of), *those = fmt("[%s for %s in %s if %s]", x, x, of, e);
  if (in_words(w, name, maps)) new_ = these;
  else if (in_words(w, name, filters)) new_ = those;
  else if (in_words(w, name, sums)) new_ = fmt("%s.sum()", these);
  else if (in_words(w, name, highest)) new_ = fmt("%s.maximum()", these);
  else if (in_words(w, name, lowest)) new_ = fmt("%s.minimum()", these);
  else if (in_words(w, name, counts)) new_ = fmt("%s.length()", those);
  else if (in_words(w, name, any)) new_ = fmt("%s.length()>0", those);
  else if (in_words(w, name, every)) new_ = fmt("[%s for %s in %s if !(%s)].length()==0", x, x, of, e);
  if (!new_) return 0;
  cut_words(w, start, c + 1, (in_words(w, name, any) || in_words(w, name, every)) && !stands_alone(w, start, c + 1) ? fmt("(%s)", new_) : new_);
  return c;
}
static char *own_format(const char *f, int n) { /* .2f: F2. 05d: D5. >8: ,8. <8.1f: ,-8:F1. 0: it is one of ours, or unknown */
  int i = 0, wide_ = 0, exact = -1, start;
  bool left = false, zeros = false;
  char x[64];
  if (n < 1 || n > 40) return 0;
  if (f[i] == '>' || f[i] == '<') left = f[i++] == '<';
  zeros = f[i] == '0' && i + 1 < n;
  for (start = i; i < n && isdigit((unsigned char)f[i]); i++) wide_ = wide_ * 10 + f[i] - '0';
  if (i == start && f[0] != '.' && i) return 0;
  if (f[i] == '.' && i + 1 < n && isdigit((unsigned char)f[i + 1])) for (exact = 0, i++; i < n && isdigit((unsigned char)f[i]); i++) exact = exact * 10 + f[i] - '0';
  char kind = i < n ? f[i++] : 0;
  if (i != n || (kind && !strchr("fds", kind)) || (kind == 'f' && exact < 0) || (exact >= 0 && kind != 'f') || (zeros && exact >= 0)) return 0;
  if (zeros) snprintf(x, sizeof x, ":D%d", wide_);
  else if (exact >= 0 && wide_) snprintf(x, sizeof x, ",%s%d:F%d", left ? "-" : "", wide_, exact);
  else if (exact >= 0) snprintf(x, sizeof x, ":F%d", exact);
  else if (wide_) snprintf(x, sizeof x, ",%s%d", left ? "-" : "", wide_);
  else return 0;
  return fmt("%s", x);
}
static char *inner_value(const char *x, int n) { /* $"{a}": a. 0: it is more than that */
  int deep = 0;
  if (n < 6 || x[2] != '{' || x[3] == '{' || x[n - 2] != '}') return 0;
  for (int i = 2; i < n - 1; i++) {
    if (x[i] == '"' || x[i] == '\'') return 0;
    deep += x[i] == '{' ? 1 : x[i] == '}' ? -1 : 0;
    if (!deep && i != n - 2) return 0;
  }
  return slice(x, 3, n - 2);
}
static bool longer_than_one(const char *x) { /* behind the ' : not 'a' '\\n' '\\u{e9}' */
  int i = 1;
  if (*x == '\'') return true;
  if (*x == '\\' && x[1] == 'u') while (x[i] && x[i] != '}') i++;
  if (*x == '\\') i++;
  while ((x[i] & 0xC0) == 0x80) i++;
  return x[i] != '\'';
}
static void inside_text(Words *w, int i) { /* the same between the { } of a $"..." */
  char *s = w->s;
  for (int k = w->w[i].from + 2, in = 0, lo = 0; k < w->w[i].to - 1; k++) {
    if (!in && (s[k] == '{' || s[k] == '}') && s[k + 1] == s[k]) { k++; continue; }
    if (!in && s[k] == '\\') { k++; continue; }
    if (in && s[k] == '"') { for (k++; k < w->w[i].to && s[k] != '"'; k++) if (s[k] == '\\') k++; continue; }
    if (s[k] == '{' && !in++) lo = k + 1;
    if (s[k] == '}' && in && !--in) {
      char *only_ = fmt("%s", s);
      memset(only_, ' ', (size_t)lo);
      memset(only_ + k, ' ', strlen(only_ + k));
      Words part_ = words_of(only_);
      int colon = find_sign(&part_, 0, part_.n, ':');
      char *whole = part_.n == 1 && sign(&part_, 0, '"') && s[part_.w[0].from] == '$' ? inner_value(s + part_.w[0].from, part_.w[0].to - part_.w[0].from) : 0;
      if (whole) { Habit h = {lo, k, whole}; ADD(habits_, nhabits, h); continue; }
      char *format = colon < part_.n && find_sign(&part_, 0, colon, '?') >= colon ? own_format(s + part_.w[colon].to, k - part_.w[colon].to) : 0;
      if (format) { Habit h = {part_.w[colon].from, k, format}; ADD(habits_, nhabits, h); part_.n = colon; }
      if (part_.n) small_habits(&part_, 0, part_.n);
    }
  }
}
static void small_habits(Words *w, int from, int end) { /* words and signs that mean the same everywhere */
  static const char *const nothing[] = {"None", "nil", "nullptr", "NULL", "undefined", "Null", 0}, *const yes[] = {"True", "TRUE", 0}, *const no[] = {"False", "FALSE", 0}, *const fixed[] = {"const", "final", "readonly", 0};
  for (int i = from; i < end; i++) {
    bool begins = i == from || strchr("(,[={;}:?|&<>!", w->w[i - 1].k) || same_word(w, i - 1, "return") || same_word(w, i - 1, "in"), ends = i + 1 >= end || strchr(";,)]}|&=!?", w->w[i + 1].k);
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { int was = nhabits; inside_text(w, i); if (nhabits > was) continue; }
    if ((begins || sign(w, i - 1, '+')) && sign(w, i, '"') && sign(w, i + 1, '*') && value_end(w, i + 2, end) > i + 2) { int e = value_end(w, i + 2, end); cut_words(w, i, e, fmt("[%s for it in 0..%s].join(\"\")", word_at(w, i), bare_(w, i + 2, e))); i = e - 1; continue; } /* "-"*9 */
    if (begins && !sign(w, i, '}') && !sign(w, i, ';')) { int p = added_up(w, i, end); if (p > i) { i = p - 1; continue; } }
    if (begins && ends && (in_words(w, i, nothing) || in_words(w, i, yes) || in_words(w, i, no)) && !(sign(w, i + 1, '=') && !pair(w, i + 1, "=="))) { cut_words(w, i, i + 1, in_words(w, i, nothing) ? "null" : in_words(w, i, yes) ? "true" : "false"); continue; }
    if ((pair(w, i, "==") || pair(w, i, "!=")) && sign(w, i + 2, '=') && w->w[i + 1].to == w->w[i + 2].from) { cut_words(w, i, i + 3, sign(w, i, '!') ? "!=" : "=="); i += 2; continue; }
    if (begins && sign(w, i, 'a') && sign(w, i + 1, '.')) { /* Console.WriteLine(x) */
      static const char *const known[][2] = {{"Console.WriteLine", "io.print"}, {"Console.Error.WriteLine", "io.print_error"}, {"console.log", "io.print"}, {"console.error", "io.print_error"}, {"System.out.println", "io.print"}, {"System.err.println", "io.print_error"}, {"Console.ReadLine", "io.read_line"}};
      int e = path_end(w, i);
      char *path = part(w, i, e + 1), *new_ = 0;
      for (size_t k = 0; k < sizeof known / sizeof *known; k++) if (eq(path, known[k][0])) new_ = fmt("%s", known[k][1]);
      if (same_word(w, i, "Math") && e == i + 2) new_ = fmt("math.%s", small_name(word_at(w, e)));
      if (new_ && sign(w, e + 1, '(') && !own_file(word_at(w, i))) { cut_words(w, i, e + 1, new_); i = e; continue; }
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from) { int e = lambdas(w, i, end); if (e) { i = e; continue; } }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from) { /* names.Contains(x), not State.Walk(x) */
      char *name = word_at(w, i + 1), *left = word_at(w, i - 1);
      if (isupper((unsigned char)*name) && !is_upper(name) && !own_file(name) && !(sign(w, i + 3, 'a') && sign(w, i + 4, ':')) && (strchr(")]\"", w->w[i - 1].k) || (sign(w, i - 1, 'a') && !isupper((unsigned char)*left)))) { cut_words(w, i + 1, i + 2, small_name(name)); continue; }
    }
    if (sign(w, i, 'a') && !sign(w, i + 1, '(') && can_be_small(word_at(w, i)) && !own_file(word_at(w, i))) { /* card.Name  Card(Name:x) */
      bool of = sign(w, i - 1, '.') && i > from + 1 && !pair(w, i - 2, "..") && (strchr(")]", w->w[i - 2].k) || (sign(w, i - 2, 'a') && !isupper((unsigned char)w->s[w->w[i - 2].from])));
      if (of || (i > from && strchr("(,", w->w[i - 1].k) && sign(w, i + 1, ':'))) { cut_words(w, i, i + 1, small_name(word_at(w, i))); continue; }
    }
    if (same_word(w, i, "is") && i > from && strchr("a)]", w->w[i - 1].k)) { /* x is None  x is not None */
      bool not_ = same_word(w, i + 1, "not");
      if (in_words(w, i + 1 + not_, nothing) || same_word(w, i + 1 + not_, "null")) { cut_words(w, i, i + 2 + not_, not_ ? "!=null" : "==null"); i += 1 + not_; continue; }
    }
    if ((same_word(w, i, "in") || (same_word(w, i, "not") && same_word(w, i + 1, "in"))) && i > from && !same_word(w, i - 2, "for") && !(sign(w, i - 2, '(') && same_word(w, i - 3, "for")) && strchr("a0\"')]", w->w[i - 1].k)) { /* x in xs */
      int r = i + 1 + same_word(w, i, "not"), e = value_end(w, r, end), a = value_start(w, i);
      bool loop = false;
      for (int k = a; k > from && k > a - 7 && !strchr(";{}", w->w[k].k) && !same_word(w, k, "if"); k--) loop |= same_word(w, k - 1, "for") || same_word(w, k - 1, "foreach");
      if (e > r && a >= from && !loop && !pair(w, e, "..")) { cut_words(w, a, e, fmt("%s%s.contains(%s)", same_word(w, i, "not") ? "!" : "", part(w, r, e), part(w, a, i))); i = e - 1; continue; }
    }
    if (sign(w, i, '"') && sign(w, i + 1, '.') && same_word(w, i + 2, "join") && sign(w, i + 3, '(')) { /* ",".join(xs) */
      int c = closing(w, i + 3, end), f = i + 4;
      for (; f < c && !same_word(w, f, "for"); f++) if (strchr("([{", w->w[f].k)) f = closing(w, f, c);
      if (c < end && (f < c || value_end(w, i + 4, c) == c)) { cut_words(w, i, c + 1, fmt(f < c ? "[%s].join(%s)" : "%s.join(%s)", part(w, i + 4, c), word_at(w, i))); i = c; continue; }
    }
    if ((same_word(w, i, "string") || same_word(w, i, "String")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "Join") || same_word(w, i + 2, "IsNullOrEmpty")) && sign(w, i + 3, '(')) { /* string.Join(",",xs) */
      int c = closing(w, i + 3, end), k = find_sign(w, i + 4, c, ',');
      if (c < end && k < c && same_word(w, i + 2, "Join") && value_end(w, k + 1, c) == c) { cut_words(w, i, c + 1, fmt("%s.join(%s)", part(w, k + 1, c), part(w, i + 4, k))); i = c; continue; }
      if (c < end && k >= c && same_word(w, i + 2, "IsNullOrEmpty") && plain_path(w, i + 4, c)) { char *x = part(w, i + 4, c); cut_words(w, i, c + 1, fmt("(%s==null||%s.length()==0)", x, x)); i = c; continue; }
    }
    if (sign(w, i, '\'') && longer_than_one(w->s + w->w[i].from + 1)) { /* 'abc' */
      Buf t = {0};
      put(&t, "\"");
      for (int k = w->w[i].from + 1; k < w->w[i].to - 1; k++) put(&t, w->s[k] == '"' ? "\\\"" : (char[]){w->s[k], 0});
      put(&t, "\"");
      cut_words(w, i, i + 1, t.p);
      continue;
    }
    if (begins && sign(w, i, '[')) { /* [0]*n */
      int c = closing(w, i, end), e = c + 2;
      if (c < end && c > i + 1 && find_sign(w, i + 1, c, ',') >= c && sign(w, c + 1, '*') && !same_word(w, i + 2, "for") && e < end && strchr("a0(", w->w[e].k)) {
        if (sign(w, e, '(')) e = closing(w, e, end); else { if (sign(w, e, 'a')) e = path_end(w, e); if (sign(w, e + 1, '(')) e = closing(w, e + 1, end); }
        if (e < end && (e + 1 >= end || strchr(";,)]", w->w[e + 1].k))) { cut_words(w, i, e + 1, fmt("[%s for it in 0..%s]", part(w, i + 1, c), bare_(w, c + 2, e + 1))); i = e; continue; }
      }
    }
    if (begins && same_word(w, i, "new") && sign(w, i + 1, 'a')) { /* new int[n]  new int[]{1,2}  new List<int>{1,2} */
      static const char *const numbers[] = {"int", "long", "byte", "short", "uint", "ulong", "i32", "u8", "u32", "i64", "u64", 0}, *const parts_[] = {"float", "double", "decimal", "f64", "f32", 0};
      int o = i + 2, c = sign(w, o, '[') ? closing(w, o, end) : end;
      if (c < end && c > o + 1 && find_sign(w, o + 1, c, ',') >= c && !strchr("[{", c + 1 < end ? w->w[c + 1].k : ';')) {
        const char *zero = in_words(w, i + 1, numbers) ? "0" : in_words(w, i + 1, parts_) ? "0.0" : same_word(w, i + 1, "bool") ? "false" : same_word(w, i + 1, "string") ? "\"\"" : 0;
        if (zero) { cut_words(w, i, c + 1, fmt("[%s for it in 0..%s]", zero, part(w, o + 1, c))); i = c; continue; }
      }
      if (same_word(w, i + 1, "List") && sign(w, o, '<')) { for (c = o; c < end && !strchr("({;", w->w[c].k); c++) {} if (sign(w, c, '(') && sign(w, c + 1, ')')) c += 2; c--; }
      else if (!(c == o + 1)) c = end;
      if (c < end && sign(w, c + 1, '{') && closing(w, c + 1, end) < end) { int e = closing(w, c + 1, end); cut_words(w, i, e + 1, fmt("[%s]", part(w, c + 2, e))); i = e; continue; }
    }
    if (begins && sign(w, i, 'a') && sign(w, i + 1, '(') && !own_file(word_at(w, i)) && !is_variable(w, i)) { /* sum(x.price for x in cards) */
      static const char *const all[][2] = {{"sum", "sum"}, {"max", "maximum"}, {"min", "minimum"}, {"list", 0}, {"len", "length"}, {"any", ""}};
      int c = closing(w, i + 1, end), f = i + 2, cond = 0;
      for (; f < c && !same_word(w, f, "for"); f++) if (strchr("([{", w->w[f].k)) f = closing(w, f, c);
      bool made = false;
      for (size_t k = 0; k < sizeof all / sizeof *all && c < end && f < c && f > i + 2; k++) if (same_word(w, i, all[k][0])) {
        made = true;
        if (eq(all[k][0], "any")) {
          for (cond = f; cond < c && !same_word(w, cond, "if"); cond++) if (strchr("([{", w->w[cond].k)) cond = closing(w, cond, c);
          if (cond < c || !sign(w, f + 1, 'a') || !same_word(w, f + 2, "in")) { made = false; break; }
          cut_words(w, i, c + 1, fmt(stands_alone(w, i, c + 1) ? "[%s %s if %s].length()>0" : "([%s %s if %s].length()>0)", word_at(w, f + 1), part(w, f, c), part(w, i + 2, f)));
        } else cut_words(w, i, c + 1, all[k][1] ? fmt("[%s].%s()", part(w, i + 2, c), all[k][1]) : fmt("[%s]", part(w, i + 2, c)));
        break;
      }
      if (!made && c < end && c > i + 2 && f >= c && find_sign(w, i + 2, c, ',') >= c && (same_word(w, i, "len") || same_word(w, i, "str"))) { /* len(x) str(x) */
        made = same_word(w, i, "str") || value_start(w, c) == i + 2;
        if (made) cut_words(w, i, c + 1, fmt(same_word(w, i, "str") ? "$\"{%s}\"" : "%s.length()", part(w, i + 2, c)));
      }
      if (made) { i = c; continue; }
    }
    if (sign(w, i, '[') && pair(w, i + 1, "..") && i > from && strchr("a])\"", w->w[i - 1].k)) { cut_words(w, i, i + 1, "[0"); continue; } /* s[..5] */
    if (!begins && !ends && (same_word(w, i, "and") || same_word(w, i, "or")) && !strchr(".(", w->w[i - 1].k) && !strchr(".=[", w->w[i + 1].k)) { cut_words(w, i, i + 1, same_word(w, i, "and") ? "&&" : "||"); continue; }
    if ((begins || same_word(w, i - 1, "and") || same_word(w, i - 1, "or")) && same_word(w, i, "not") && i + 1 < end && strchr("a(", w->w[i + 1].k)) {
      int k = i + 1;
      bool compares = false;
      for (; k < end && !strchr(";,)]}?:&|", w->w[k].k) && !same_word(w, k, "and") && !same_word(w, k, "or"); k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, end); else compares |= strchr("=<>+-*/%", w->w[k].k) != 0 || same_word(w, k, "in"); }
      if (!compares) cut_words(w, i, i + 1, "!");
      continue;
    }
    if (sign(w, i + 1, '"') && w->w[i].to == w->w[i + 1].from && (same_word(w, i, "f") || same_word(w, i, "F")) && w->s[w->w[i + 1].from] == '"') { cut_words(w, i, i + 1, "$"); continue; } /* f"{x}" */
    if ((i == from || strchr(";{}", w->w[i - 1].k)) && in_words(w, i, fixed) && sign(w, i + 1, 'a')) { cut_words(w, i, i + 1, ""); continue; }
    if ((i == from || strchr(";{}", w->w[i - 1].k)) && sign(w, i, 'a')) { /* string? s=... */
      int t = type_end(w, i, end);
      if (t > i && sign(w, t, '?') && sign(w, t + 1, 'a') && (sign(w, t + 2, '=') || sign(w, t + 2, ';'))) cut_words(w, i, t + 1, sign(w, t + 2, '=') ? "" : part(w, i, t));
    }
  }
}
static void tidy_head(Words *w, Piece *p) { /* what stands in front of the { */
  static const char *const extra[] = {"public", "static", "private", "internal", "protected", "sealed", "virtual", "override", "abstract", "readonly", "final", "export", "partial", "const", 0};
  int stop = p->open >= 0 ? p->open : p->b, a = p->a;
  for (; in_words(w, a, extra) && sign(w, a + 1, 'a'); a++) cut_words(w, a, a + 1, "");
  if (p->k == 's' && same_word(w, a, "class")) cut_words(w, a, a + 1, "struct ");
  if (is_holder(p)) return;
  if (p->k == 'v' && sign(w, p->name, 'a') && p->name > p->a && can_be_small(word_at(w, p->name)) && !(is_upper(word_at(w, p->name)) && sign(w, p->name + 1, '='))) cut_words(w, p->name, p->name + 1, small_name(word_at(w, p->name)));
  if (p->k == 'f' && p->open >= 0 && sign(w, p->name, 'a') && isupper((unsigned char)w->s[w->w[p->name].from]) && !same_word(w, p->name, "Main")) cut_words(w, p->name, p->name + 1, small_name(word_at(w, p->name)));
  for (int i = a; i < stop && !sign(w, i, '='); i++) if (sign(w, i, '?')) cut_words(w, i, i + 1, " "); /* every variable can be null */
  if (p->k != 'f' || p->open < 0 || !sign(w, p->name, 'a') || p->path != p->name || !(same_word(w, p->name, "main") || same_word(w, p->name, "Main")) || p->name != a + 1) return;
  int close_ = closing(w, p->open, p->b), last = p->open + 1;
  if (same_word(w, p->name, "Main")) cut_words(w, p->name, p->name + 1, "main");
  if (same_word(w, a, "void")) {
    cut_words(w, a, a + 1, "int ");
    for (int i = p->open + 1; i < close_; i++) if (same_word(w, i, "return") && sign(w, i + 1, ';')) cut_words(w, i, i + 1, "return 0");
    for (int i = p->open + 1; i < close_; i++) { if (sign(w, i - 1, ';') || sign(w, i - 1, '}') || i == p->open + 1) last = i; if (strchr("([{", w->w[i].k)) i = closing(w, i, close_); }
    if (!same_word(w, last, "return") && close_ < p->b) { Habit k = {w->w[close_].from, w->w[close_].from, "return 0;"}; ADD(habits_, nhabits, k); }
  }
  int o = p->name + 1, c = closing(w, o, p->open);
  if (sign(w, o, '(') && c == o + 5 && same_word(w, o + 1, "string") && sign(w, o + 2, '[') && sign(w, o + 3, ']') && sign(w, o + 4, 'a')) { /* main(string[] args) */
    Habit k = {w->w[p->open].to, w->w[p->open].to, fmt("%s=io.arguments();", word_at(w, o + 4))};
    ADD(habits_, nhabits, k);
    cut_words(w, o + 1, c, "");
  }
}
/* ---------- what only the checker can know ---------- */
/* it changes the text and says so, and everything begins again with the new text (main) */
static void put_right(File *f, int from, int to, char *text) {
  if (f->lib || from < 0 || to < from) return;
  Spot s = {f, from, to, text};
  ADD(mends, nmends, s);
}
static Words words_at(File *f, int at) { /* the words around at. inside of $"{...}" only those between its { } */
  char *s = fmt("%s", f->text);
  for (;;) {
    Words w = words_of(s);
    int i = 0, lo = -1, hi = -1;
    while (i < w.n && w.w[i].to <= at) i++;
    if (!sign(&w, i, '"') || w.w[i].from >= at || s[w.w[i].from] != '$') return w;
    for (int k = w.w[i].from + 2, in = 0; k < w.w[i].to - 1; k++) {
      if (!in && (s[k] == '{' || s[k] == '}') && s[k + 1] == s[k]) { k++; continue; }
      if (!in && s[k] == '\\') { k++; continue; }
      if (in && s[k] == '"') { for (k++; k < w.w[i].to && s[k] != '"'; k++) if (s[k] == '\\') k++; continue; }
      if (s[k] == '{' && !in++) lo = k + 1;
      if (s[k] == '}' && in && !--in) { hi = k; if (lo <= at && at < hi) break; lo = hi = -1; }
    }
    if (lo < 0 || hi < 0) return w;
    memset(s, ' ', (size_t)lo);
    memset(s + hi, ' ', strlen(s + hi));
  }
}
static int word_index(Words *w, int at) { int i = 0; while (i < w->n && w->w[i].to <= at) i++; return i; }
static int value_start(Words *w, int dot) { /* where the value in front of this . begins */
  for (int p = dot - 1;; p -= 2) {
    while (p >= 0 && strchr(")]", w->w[p].k)) {
      int deep = 0;
      for (; p >= 0; p--) { if (strchr(")]}", w->w[p].k)) deep++; if (strchr("([{", w->w[p].k) && !--deep) break; }
      if (p < 0) return -1;
      if (p > 0 && ((sign(w, p - 1, 'a') && !same_word(w, p - 1, "return") && !same_word(w, p - 1, "in")) || strchr(")]", w->w[p - 1].k) || (sign(w, p - 1, '"') && sign(w, p, '[')))) p--;
      else return p;
    }
    if (p < 0 || !strchr("a0\"'", w->w[p].k)) return -1;
    if (!sign(w, p - 1, '.') || pair(w, p - 2, "..")) return p;
  }
}
static bool has_signs(Words *w, int a, int b) { /* a+b, not a.b(c+d) */
  for (int i = a; i < b; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, b); continue; }
    if (strchr("+-*/%<>=!&|?", w->w[i].k)) return true;
  }
  return false;
}
static void mend_call(Node *n, bool value, const char *hint) { /* the function has another name here, or another form: hint, "write s.starts(part)". only when it means exactly the same */
  static const char *const spaces[] = {"math", "io", "file", "time", "random", "http", "char", "date", "net", "process", "bits", "image", "sound", "window", 0}, *const loop[] = {"for", "it", "in", 0};
  if (F->lib) return;
  char *h = fmt("%s", !strncmp(hint, "write ", 6) ? hint + 6 : hint), *all = strstr(h, " replaces all");
  if (all) *all = 0;
  Words t = words_of(fmt("%s", h)), w = words_at(F, n->at);
  bool text = eq(h, "$\"{x}\"");
  for (int i = 0; i < t.n; i++) if (sign(&t, i, ';') || (sign(&t, i, ':') && !sign(&t, i - 1, 'a')) || (i && t.w[i].from > t.w[i - 1].to && !in_words(&t, i, loop) && !in_words(&t, i - 1, loop))) return;
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), start;
  if (!same_word(&w, name, n->s) || !sign(&w, name + 1, '(')) return;
  int c = closing(&w, name + 1, w.n), from[8], to[8], count = 0;
  if (c >= w.n) return;
  if (value) {
    start = sign(&w, name - 1, '.') ? value_start(&w, name - 1) : -1;
    if (start < 0) return;
    from[0] = start;
    to[count++] = name - 1;
  } else for (start = name; sign(&w, start - 1, '.') && sign(&w, start - 2, 'a');) start -= 2;
  for (int k = name + 2; k < c && count < 8;) { from[count] = k; k = find_sign(&w, k, c, ','); to[count++] = k; k++; }
  if (text) { /* n.to_string(). inside of $"{...}" it is n */
    if (count == 1) put_right(F, w.w[start].from, w.w[c].to, start == 0 && c == w.n - 1 ? part(&w, from[0], to[0]) : fmt("$\"{%s}\"", part(&w, from[0], to[0])));
    return;
  }
  if (count == 1 && !value && (eq(h, "math.maximum(a,b)") || eq(h, "math.minimum(a,b)"))) { put_right(F, w.w[start].from, w.w[c].to, fmt("%s.%s()", part(&w, from[0], to[0]), h[6] == 'i' ? "minimum" : "maximum")); return; }
  char *known[8];
  int nknown = 0;
  Buf b = {0};
  put(&b, "");
  bool signs = has_signs(&t, 0, t.n), wrap = signs && !((start == 0 || (strchr("(,;{}=&|", w.w[start - 1].k) && !pair(&w, start - 2, "==") && !pair(&w, start - 2, "!=")) || same_word(&w, start - 1, "return")) && (c + 1 >= w.n || strchr("),;&|", w.w[c + 1].k)));
  for (int k = 0; k < t.n; k++) {
    char *x = word_at(&t, k);
    bool given = sign(&t, k, 'a') && !sign(&t, k + 1, '(') && (!sign(&t, k - 1, '.') || pair(&t, k - 2, "..")) && !sign(&t, k + 1, ':') && !isupper((unsigned char)*x) && strcmp(x, "null") && strcmp(x, "true") && strcmp(x, "false") && !in_words(&t, k, loop) && !(in_words(&t, k, spaces) && sign(&t, k + 1, '.'));
    if (in_words(&t, k, loop)) { put(&b, fmt(" %s ", x)); continue; }
    if (!given) { put(&b, x); continue; }
    int m = 0;
    while (m < nknown && strcmp(known[m], x)) m++;
    if (m < nknown && !plain_path(&w, from[m], to[m])) return; /* it would be asked for twice */
    if (m == nknown) { if (m >= count) return; known[nknown++] = x; }
    char *v = part(&w, from[m], to[m]);
    put(&b, has_signs(&w, from[m], to[m]) && (sign(&t, k + 1, '.') || signs) ? fmt("(%s)", v) : v);
  }
  if (nknown != count) return;
  if (eq(h, "xs[i]") && sign(&w, start - 1, '=') && sign(&w, start - 3, '{') && sign(&w, start - 4, ')')) { /* for(i,v in xs) was thought to be a Map: pairs_of */
    int o = start - 5;
    while (o > 0 && !(sign(&w, o, '(') && closing(&w, o, w.n) == start - 4)) o--;
    if (o > 0 && same_word(&w, o - 1, "for") && same_word(&w, o + 2, "in") && eq(part(&w, o + 3, start - 4), part(&w, from[0], to[0])) && eq(part(&w, from[1], to[1]), word_at(&w, o + 1))) {
      put_right(F, w.w[o - 1].from, w.w[c].to, fmt("for(%s in 0..%s.length()){%s=%s", word_at(&w, o + 1), part(&w, from[0], to[0]), word_at(&w, start - 2), b.p));
      return;
    }
  }
  put_right(F, w.w[start].from, w.w[c].to, wrap ? fmt("(%s)", b.p) : b.p);
}
static void mend_name(int at, const char *old, const char *new_) { /* print(x): io.print(x) */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (sign(&w, i, '.')) i++;
  if (same_word(&w, i, old)) put_right(F, w.w[i].from, w.w[i].to, fmt("%s", new_));
}
static void mend_field(int at, const char *name, const char *new_) { /* names.length: names.length(). date.year(): date.year */
  Words w = words_at(F, at);
  int i = word_index(&w, at) + 1;
  if (!sign(&w, i - 1, '.') || !same_word(&w, i, name)) return;
  bool called = sign(&w, i + 1, '('), gives = new_[strlen(new_) - 1] != ')';
  if (called && (!gives || !sign(&w, i + 2, ')'))) return;
  put_right(F, w.w[i].from, called ? w.w[i + 2].to : w.w[i].to, fmt("%s", new_));
}
static void mend_plus(int at) { /* a+b with a text: $"{a}{b}" */
  Words w = words_at(F, at);
  int i = word_index(&w, at), a = strchr("+*", i < w.n ? w.w[i].k : '-') ? value_start(&w, i) : -1, b = i + 1;
  if (a < 0 || (a > 0 && strchr("+-*/%", w.w[a - 1].k))) return;
  for (; b < w.n && !strchr(";,)]}?:=<>!|&+", w.w[b].k); b++) if (strchr("([{", w.w[b].k)) b = closing(&w, b, w.n);
  if (b <= i + 1 || b > w.n) return;
  if (sign(&w, i, '*')) { put_right(F, w.w[a].from, w.w[b - 1].to, fmt("[%s for it in 0..%s].join(\"\")", bare_(&w, a, i), bare_(&w, i + 1, b))); return; }
  put_right(F, w.w[a].from, w.w[b - 1].to, fmt("$\"{%s}{%s}\"", bare_(&w, a, i), bare_(&w, i + 1, b)));
}
static void mend_key(int at) { /* m[k]: m.get(k). m[k]=v;: m.put(k,v); */
  Words w = words_at(F, at);
  int i = word_index(&w, at), c = closing(&w, i, w.n);
  if (!sign(&w, i, '[') || c >= w.n || c == i + 1) return;
  char *key = part(&w, i + 1, c);
  if (sign(&w, c + 1, '=') && !pair(&w, c + 1, "==")) {
    int s = find_sign(&w, c + 2, w.n, ';');
    if (s < w.n) put_right(F, w.w[i].from, w.w[s].from, fmt(".put(%s,%s)", key, part(&w, c + 2, s)));
  } else put_right(F, w.w[i].from, w.w[c].to, fmt(".get(%s)", key));
}
static void mend_text(Node *n) { /* io.print(5): io.print($"{5}") */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), c;
  if (!sign(&w, name + 1, '(') || (c = closing(&w, name + 1, w.n)) >= w.n || c == name + 2 || find_sign(&w, name + 2, c, ',') < c) return;
  put_right(F, w.w[name + 2].from, w.w[c - 1].to, fmt("$\"{%s}\"", part(&w, name + 2, c)));
}
static int by_spot(const void *a, const void *b);
static void mend_last(int at) { /* xs[-1]: xs[xs.length()-1] */
  Words w = words_at(F, at);
  int i = word_index(&w, at), a;
  while (i > 0 && !sign(&w, i, '[')) i--;
  a = sign(&w, i, '[') ? value_start(&w, i) : -1;
  if (a < 0 || !plain_path(&w, a, i) || !sign(&w, i + 1, '-') || !sign(&w, i + 2, '0') || !sign(&w, i + 3, ']')) return;
  put_right(F, w.w[i].to, w.w[i + 1].from, fmt("%s.length()", part(&w, a, i)));
}
static void mend_text_char(int at) { /* c=="a": c=='a' */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (sign(&w, i, '$')) i++;
  if (!sign(&w, i, '"') || w.s[w.w[i].from] != '"') return;
  char *x = slice(w.s, w.w[i].from + 1, w.w[i].to - 1);
  int n = 1;
  if (*x == '\\') n = 2; else while (((unsigned char)x[n] & 0xC0) == 0x80) n++;
  if (!*x || x[n] || (*x == '\\' && x[1] == 'u')) return;
  put_right(F, w.w[i].from, w.w[i].to, eq(x, "'") ? "'\\''" : eq(x, "\\\"") ? "'\"'" : fmt("'%s'", x));
}
static void mend_join(Node *n) { /* [1,2].join(","): [$"{it}" for it in [1,2]].join(",") */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), start = value_start(&w, name - 1);
  if (start < 0 || !same_word(&w, name, "join")) return;
  put_right(F, w.w[start].from, w.w[name - 2].to, fmt("[$\"{it}\" for it in %s]", part(&w, start, name - 1)));
}
static void mend_char(int at) { /* s.split(','): s.split(",") */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (!sign(&w, i, '\'')) return;
  char *x = slice(w.s, w.w[i].from + 1, w.w[i].to - 1);
  put_right(F, w.w[i].from, w.w[i].to, eq(x, "\"") ? "\"\\\"\"" : eq(x, "\\'") ? "\"'\"" : fmt("\"%s\"", x));
}
static void mend_sorted(Node *n) { /* cards.sort_by(Card.cost): cards.sort_by([x.cost() for x in cards]) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), c = closing(&w, name + 1, w.n), a = name + 2, start;
  if (!sign(&w, name + 1, '(') || c >= w.n || !plain_path(&w, a, c) || (start = value_start(&w, name - 1)) < 0 || !plain_path(&w, start, name - 1)) return;
  char *of = part(&w, start, name - 1), *key = word_at(&w, c - 1);
  put_right(F, w.w[a].from, w.w[c - 1].to, sign(&w, c - 2, '.') ? fmt("[it.%s() for it in %s]", key, of) : fmt("[%s(it) for it in %s]", key, of));
}
static bool mended(const char *root) { /* writes the new texts. false: there was nothing to do */
  if (!nmends) return false;
  qsort(mends, (size_t)nmends, sizeof *mends, by_spot); /* the last place of a file first */
  bool done = false;
  for (int i = 0; i < nmends;) {
    File *f = mends[i].f;
    char *text = f->text;
    int begins = (int)strlen(text) + 1;
    for (; i < nmends && mends[i].f == f; i++) if (mends[i].to <= begins && !(i && mends[i - 1].f == f && mends[i - 1].from == mends[i].from && mends[i - 1].to == mends[i].to)) {
      text = fmt("%s%s%s", slice(text, 0, mends[i].from), mends[i].text, text + mends[i].to);
      begins = mends[i].from;
    }
    FILE *out = fopen(fmt("%s/%s", root, f->path), "wb");
    if (out) { done = true; fputs(packed_text(text), out); fclose(out); }
  }
  return done;
}
