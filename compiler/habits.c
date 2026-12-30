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
    if (pair(w, i, "??") || pair(w, i, "?.")) { i++; continue; } /* c?a??b:d */
    if (sign(w, i, '?')) deep++;
    if (sign(w, i, ':') && !deep--) return i;
  }
  return b;
}
static char *one_more(char *last) { /* i<=last and 0..=last end in front of last+1. (a&b)+1: + is stronger than & and ? */
  int deep = 0;
  bool weak_ = false;
  if (strspn(last, "0123456789") == strlen(last) && strlen(last) < 18) return fmt("%lld", strtoll(last, 0, 10) + 1);
  for (char *s = last; *s; s++) { deep += strchr("([{", *s) ? 1 : strchr(")]}", *s) ? -1 : 0; weak_ |= !deep && strchr("?&|^<>=!~", *s); }
  return fmt(weak_ ? "(%s)+1" : "%s+1", last);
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
static bool place_path(Words *w, int a, int b) { /* a.b[y].c[0]: nothing is done to get it */
  if (a >= b || !sign(w, a, 'a')) return false;
  for (int i = a + 1; i < b;) {
    if (sign(w, i, '.') && i + 1 < b && sign(w, i + 1, 'a')) i += 2;
    else if (sign(w, i, '[') && i + 2 < b && (sign(w, i + 1, 'a') || sign(w, i + 1, '0')) && sign(w, i + 2, ']')) i += 3;
    else return false;
  }
  return true;
}
static char *type_of_words(Words *w, int *at, int end);
static bool type_stays(Words *w, int a, int t) { for (; a < t; a++) if (small_word(w, a)) return true; return false; } /* u8[] data=...; */
static char *with_type(Words *w, int a, int t) { int at = a; char *new_ = type_of_words(w, &at, t); return new_ && at == t ? new_ : part(w, a, t); }
static int value_end(Words *w, int i, int end);
static char *free_name(Words *w, const char *want);
static char *taken_apart(Words *w, int a, int s);
static char *filled_by(Words *w, int o, int s, const char *name);
static bool word_in(Words *w, int a, int b, const char *name);
static char *tried(Words *w, int *at, int end, const char *step);
static char *block_of(Words *w, int *at, int end, const char *step);
static const char *const index_[] = {"IndexOf", "indexOf", "index_of", 0};
static bool calls_in(Words *w, int a, int b);
static const char *const leaves_[], *step_here;
static char *leaving(Words *w, int a, int b);
static char *both_at_once(Words *w, int a, int s);
static char *simple_statement(Words *w, int a, int s) { /* a..s, ended by ; */
  char *both = both_at_once(w, a, s);
  if (!both) both = taken_apart(w, a, s);
  if (both) return both;
  if (same_word(w, a, "return")) {
    bool new_ = same_word(w, a + 1, "new") && (same_word(w, a + 2, "Dictionary") || same_word(w, a + 2, "HashSet")) && sign(w, s - 1, '}'); /* return new Dictionary<string,int>{["a"]=1}; */
    if (new_) { char *made = free_name(w, "made"); return fmt("%s=%s;return %s;", made, part(w, a + 1, s), made); }
    char *made = sign(w, a + 1, '{') ? free_name(w, "made") : 0, *fill = made ? filled_by(w, a + 1, s, made) : 0;
    if (fill) return fmt("%sreturn %s;", fill, made);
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
  bool small_ = name > a && type_stays(w, a, t);
  char *type = small_ ? with_type(w, a, t) : "";
  if (small_ && find_question(w, e + 1, s) < s) return strpbrk(type, "[<") ? 0 : fmt("%s %s=0;%s", type, word_at(w, name), if_else(w, e + 1, s, part(w, name, e + 1)));
  if (pair(w, e - 2, "??") && plain_path(w, name, e - 2)) return fmt("if(%s==null){%s=%s;}", part(w, name, e - 2), part(w, name, e - 2), part(w, e + 1, s));
  if (find_question(w, e + 1, s) < s) return if_else(w, e + 1, s, part(w, name, e + 1));
  if (same_word(w, e + 1, "new") && same_word(w, e + 2, "Dictionary") && sign(w, s - 1, '}') && name + 1 < e) { char *made = free_name(w, "made"); return fmt("%s=%s;%s%s;", made, part(w, e + 1, s), part(w, name, e + 1), made); } /* m[k]=new Dictionary<string,int>{["a"]=1}; */
  if (sign(w, e + 1, '{')) { /* d={k:v for x in xs}; */
    bool plain_ = plain_path(w, name, e) && e == name + 1 && !word_in(w, e + 1, s, word_at(w, name));
    char *made = plain_ ? word_at(w, name) : free_name(w, "made"), *fill = filled_by(w, e + 1, s, made);
    if (fill) return plain_ ? fill : fmt("%s%s%s;", fill, part(w, name, e + 1), made);
  }
  int two = find_sign(w, e + 1, s, '=');
  if (two < s && sign(w, e + 1, 'a') && !strchr("=!<>+-*/%&|^", w->w[two - 1].k) && !sign(w, two + 1, '=') && !sign(w, two + 1, '>')) { /* a=b=0;: b=0;a=0; */
    int from_[8], to_[8], n = 0, k = name, z = e;
    for (; n < 8 && z < s; k = z + 1, z = find_sign(w, k, s, '=')) {
      if (strchr("=!<>+-*/%&|^", w->w[z - 1].k) || sign(w, z + 1, '=') || sign(w, z + 1, '>') || calls_in(w, k, z) || z == k) return 0;
      from_[n] = k, to_[n++] = z;
    }
    if (n == 8 || k >= s) return 0;
    bool again = k + 1 == s && !sign(w, k, '"');
    char *value = part(w, k, s);
    Buf b = {0};
    for (int m = n - 1; m >= 0; m--) put(&b, fmt("%s=%s;", part(w, from_[m], to_[m]), m == n - 1 || again ? value : part(w, from_[n - 1], to_[n - 1])));
    return b.p;
  }
  if (sign(w, s - 1, ')') && plain_path(w, name, e) && value_end(w, e + 1, s) == s) { /* i=s.IndexOf("x"); it is -1 when there is nothing */
    int o = s - 2;
    for (int deep = 0; o > e && !(sign(w, o, '(') && !deep); o--) deep += strchr(")]}", w->w[o].k) ? 1 : strchr("([{", w->w[o].k) ? -1 : 0;
    if (in_words(w, o - 1, index_) && sign(w, o - 2, '.') && o - 2 > e + 1) return fmt("%s=%s.find%s;if(%s==null){%s=-1;}", part(w, name, e), part(w, e + 1, o - 2), part(w, o, s), part(w, name, e), part(w, name, e));
  }
  for (int i = e + 1; i < s; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, s); continue; }
    if (pair(w, i, "??") && sign(w, i + 2, '{') && closing(w, i + 2, s) == s - 1 && find_sign(w, i + 3, s - 1, ';') < s - 1) { /* x=f()??{io.print("no");return 1;}; */
      char *x = plain_path(w, name, e) ? part(w, name, e) : free_name(w, "found");
      int k = i + 2;
      return fmt("%s=%s;if(%s==null)%s%s", x, part(w, e + 1, i), x, block_of(w, &k, s, step_here), plain_path(w, name, e) ? "" : fmt("%s=%s;", part(w, name, e), x));
    }
    if (pair(w, i, "??") && in_words(w, i + 2, leaves_) && !plain_path(w, name, e) && value_end(w, name, e) == e && !calls_in(w, name, e)) { /* m[k]=s.parse_int()??return 1; */
      char *x = free_name(w, "found");
      return fmt("%s=%s;if(%s==null)%s%s=%s;", x, part(w, e + 1, i), x, leaving(w, i + 2, s), part(w, name, e), x);
    }
    if (pair(w, i, "??") && plain_path(w, name, e)) {
      char *x = part(w, name, e);
      if (in_words(w, i + 2, leaves_)) return fmt("%s%s%s=%s;if(%s==null)%s", type, small_ ? " " : "", x, part(w, e + 1, i), x, leaving(w, i + 2, s)); /* n=s.parse_int()??return 1; */
      return fmt("%s%s%s=%s;if(%s==null){%s=%s;}", type, small_ ? " " : "", x, part(w, e + 1, i), x, x, part(w, i + 2, s));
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
  static const char *const reads[] = {"length", "contains", "find", "get", "print", "print_error", "write", "trim", "upper", "lower", "starts", "ends", "is_digit", "is_letter", "is_space", "code", "compare", "chars", "maximum", "minimum", "absolute", "floor", 0};
  bool length = false;
  for (int i = a; i < b; i++) {
    if (sign(w, i, '(') && !(in_words(w, i - 1, quiet) && sign(w, i + 1, ')'))) return false;
    length |= in_words(w, i, quiet);
    if (sign(w, i, '?')) return false;
  }
  for (int i = a; i < b; i++) if (sign(w, i, 'a') && !of_it(w, i)) {
    if (same_word(w, i, "this")) length = true;
    for (int k = from; k < to; k++) if (same_word(w, k, word_at(w, i)) && !sign(w, k - 1, '.') && changes(w, k)) return false;
  }
  if (length) for (int k = from; k < to; k++) if (sign(w, k, 'a') && sign(w, k + 1, '(') && !in_words(w, k, reads) && !same_word(w, k, "if") && !same_word(w, k, "for") && !same_word(w, k, "while") && !same_word(w, k, "match") && !same_word(w, k, "switch") && !same_word(w, k, "foreach")) {
    /* another list may get longer: ys.push(x) */
    bool other = sign(w, k - 1, '.') && (same_word(w, k, "push") || same_word(w, k, "add") || same_word(w, k, "Add") || same_word(w, k, "append") || same_word(w, k, "put"));
    int r = k;
    while (sign(w, r - 1, '.') && sign(w, r - 2, 'a')) r -= 2;
    for (int i = a; other && i < b; i++) if (sign(w, i, 'a') && !of_it(w, i) && (same_word(w, r, word_at(w, i)) || same_word(w, i, "this"))) other = false;
    if (!other) return false;
  }
  return true;
}
static char *one_each(Words *w, int a, int b) { /* i=0,j=9: one statement for each */
  Buf out = {0};
  put(&out, "");
  while (a < b) {
    int c = find_sign(w, a, b, ','), t = type_end(w, a, c);
    bool whole = sign(w, c - 1, '0') && !strpbrk(word_at(w, c - 1), ".xeE") && (c == t + 3 || (c == t + 4 && sign(w, t + 2, '-')));
    put(&out, fmt((same_word(w, a, "double") || same_word(w, a, "float")) && t == a + 1 && whole ? "%s.0;" : "%s;", part(w, t > a && sign(w, t, 'a') && t < c ? t : a, c)));
    a = c + 1;
  }
  return out.p;
}
static int shape_from, shape_end; /* the function that is being put right */
static int opens_at(Words *w, int i);
static const char *arrow_opens(Words *w, int m) { /* static void F(int a)=>G(a); with its => at m: what stands there when it gets a { } */
  int o = sign(w, m - 1, ')') ? opens_at(w, m - 2) : -1;
  char *C = o > 1 ? class_around(w, o) : 0; /* Plan(int n)=>N=n; makes one */
  return o > 1 && (same_word(w, o - 2, "void") || (C && same_word(w, o - 1, C))) ? "{" : "{return ";
}
static char *named_anew(const char *code, const char *old, const char *new_) { /* a variable, also in $"{i}" */
  Buf b = {0};
  size_t len = strlen(old);
  int in = 0, deep = 0; /* in: between the { } of a text. deep: the ( ) there */
  bool text = false, filled = false, asked = false; /* asked: {a?b:c}, and not {when:MMM d} */
  put(&b, "");
  for (int i = 0; code[i]; i++) {
    char c = code[i];
    if (text && !in) {
      if (c == '\\' && code[i + 1]) { int e = escape_end(code, i); put_n(&b, code + i, (size_t)(e - i)); i = e - 1; continue; }
      if (c == '"') text = false;
      if (filled && (c == '{' || c == '}') && code[i + 1] == c) { put_n(&b, code + i++, 2); continue; }
      if (filled && c == '{') { in = 1; deep = 0; asked = false; }
      put_n(&b, code + i, 1);
      continue;
    }
    if (c == '\'') { int e = i + 1; while (code[e] && code[e] != '\'') e += code[e] == '\\' && code[e + 1] ? 2 : 1; put_n(&b, code + i, (size_t)(e + (code[e] != 0) - i)); if (!code[e]) break; i = e; continue; }
    if (c == '"') {
      if (in && code[i - 1] == '$') { int e = text_end(code, i - 1); put(&b, named_anew(slice(code, i - 1, e), old, new_) + 1); i = e - 1; continue; }
      if (in) { int e = text_end(code, i); put_n(&b, code + i, (size_t)(e - i)); i = e - 1; continue; }
      text = true;
      filled = i && code[i - 1] == '$';
    }
    if (in == 1 && !deep) {
      asked |= c == '?' && !strchr("?.[", code[i + 1]) && !(i && code[i - 1] == '?');
      if (c == ':' && !asked) { int e = i; while (code[e] && code[e] != '}') e += code[e] == '\\' && code[e + 1] ? 2 : 1; put_n(&b, code + i, (size_t)(e - i)); if (!code[e]) break; i = e - 1; continue; }
    }
    if (in) { in += c == '{' ? 1 : c == '}' ? -1 : 0; deep += c == '(' || c == '[' ? 1 : c == ')' || c == ']' ? -1 : 0; }
    if (!strncmp(code + i, old, len) && !name_sign(code[i + len]) && !(i && name_sign(code[i - 1])) && !(i && code[i - 1] == '.' && !(i > 1 && code[i - 2] == '.')) && !(code[i + len] == ':' && (!in || deep))) { put(&b, new_); i += (int)len - 1; continue; }
    put_n(&b, code + i, 1);
  }
  return b.p;
}
static bool word_in(Words *w, int a, int b, const char *name) { /* also in $"{i}" */
  for (int i = a; i < b; i++) {
    if (same_word(w, i, name) && !of_it(w, i)) return true;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strcmp(named_anew(word_at(w, i), name, "?"), word_at(w, i))) return true;
  }
  return false;
}
static int statement_end(Words *w, int i, int end);
static bool never_through(Words *w, int a, int b);
static char *counting(Words *w, int c, int *at, int end) { /* for(int i=0;i<n;i++) from *at, its ) at c */
  int start = *at, a = *at + 2, s1 = find_sign(w, a, c, ';'), s2 = find_sign(w, s1 + 1, c, ';'), body = c + 1, i = body;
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
  if (t == a && once) { char *T = guess(w, n, n + 1); if (T && (eq(T, "double") || eq(T, "float"))) once = false; }
  if (t > a && (same_word(w, a, "double") || same_word(w, a, "float"))) once = false; /* 0..3 are ints, and y/2 is another number */
  shaped = true;
  (void)was;
  *at = i;
  if (once) {
    char *last = part(w, b, s2);
    if (to) last = one_more(last);
    return fmt("for(%s in %s..%s)%s", name, part(w, n + 2, s1), last, inside);
  }
  char *step = one_each(w, up, c), *inner;
  i = body;
  bool ends_ = false; /* for(..){if(x)continue;...break;}: nothing comes behind the break */
  if (sign(w, i, '{')) {
    int e = closing(w, i, end), last = -1;
    for (int k = i + 1, z; k < e; k = z) { last = k; z = same_word(w, k, "do") || same_word(w, k, "switch") || same_word(w, k, "try") ? 0 : statement_end(w, k, e); if (z <= k) { last = -1; break; } }
    ends_ = last > 0 && (same_word(w, last, "break") || never_through(w, i + 1, e));
  }
  if (sign(w, i, '{')) { int e = closing(w, i, end); inner = statements(w, i + 1, e, step); }
  else inner = one_statement(w, &i, end, step);
  char *new_ = fmt("%swhile(%s){%s%s}", one_each(w, a, s1), s1 + 1 < s2 ? part(w, s1 + 1, s2) : "true", inner, ends_ ? "" : step);
  if (n > a && sign(w, n, 'a') && (word_in(w, shape_from, start, name) || word_in(w, i, shape_end, name))) { /* for(int i=...): only this loop has it */
    char *own = fmt("%s2", name);
    for (int k = 3; strstr(w->s, own); k++) own = fmt("%s%d", name, k);
    new_ = named_anew(new_, name, own);
  }
  return new_;
}
static bool ends_all(Words *w, int i);
static int statement_end(Words *w, int i, int end);
static bool never_through(Words *w, int a, int b) { /* {n++;while(true){...return n;}}  if(x)return 1;else return 2;: nothing comes behind it */
  int last = -1;
  for (int i = a, e; i < b; i = e) {
    last = i;
    if (same_word(w, i, "switch") && sign(w, i + 1, '(') && sign(w, closing(w, i + 1, b) + 1, '{')) e = closing(w, closing(w, i + 1, b) + 1, b) + 1;
    else if (same_word(w, i, "try") || same_word(w, i, "do") || same_word(w, i, "lock") || same_word(w, i, "using")) return false;
    else e = statement_end(w, i, b);
    if (e <= i || e > b) return false;
  }
  if (last < 0) return false;
  if (in_words(w, last, (const char *const[]){"return", "continue", "throw", 0}) || ends_all(w, last)) return true;
  if (sign(w, last, '{')) return never_through(w, last + 1, closing(w, last, b));
  if (same_word(w, last, "if") && sign(w, last + 1, '(')) {
    int t = closing(w, last + 1, b) + 1, z = statement_end(w, t, b);
    return z < b && same_word(w, z, "else") && never_through(w, t, z) && never_through(w, z + 1, b);
  }
  bool endless = (same_word(w, last, "while") && sign(w, last + 1, '(') && same_word(w, last + 2, "true") && sign(w, last + 3, ')')) || (same_word(w, last, "for") && sign(w, last + 1, '(') && sign(w, last + 2, ';') && sign(w, last + 3, ';') && sign(w, last + 4, ')'));
  for (int j = last + 2; endless && j < b; j++) {
    if (same_word(w, j, "break")) return false;
    if (sign(w, j + 1, '(') && in_words(w, j, (const char *const[]){"while", "for", "foreach", "switch", 0})) { int z = closing(w, j + 1, b); if (sign(w, z + 1, '{')) j = closing(w, z + 1, b); }
  }
  return endless;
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
      for (int j = i + 1; j < k; j++) { if (!strchr("a.0\"'-", w->w[j].k) || (sign(w, j, 'a') && sign(w, j + 1, 'a'))) return 0; values &= !sign(w, j, 'a') || sign(w, j + 1, '.') || !strpbrk(word_at(w, j), "abcdefghijklmnopqrstuvwxyz"); } /* case Cmd.TURN: a constant */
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
      else if (!ended) { /* case 1: {...return x;} */
        last = k - 1;
        while (last > a && !strchr(";{}", w->w[last - 1].k)) last--;
        if (next < e && !same_word(w, last, "return") && !same_word(w, last, "continue") && !ends_all(w, last) && !never_through(w, a, k)) return 0;
      }
    }
    if (!ended && next < e && !same_word(w, last, "return") && !same_word(w, last, "continue") && !ends_all(w, last) && !never_through(w, a, k)) return 0; /* it goes on into the next one */
    for (int j = a; j < k; j++) {
      if (same_word(w, j, "break")) return 0;
      if (sign(w, j + 1, '(') && in_words(w, j, (const char *const[]){"while", "for", "foreach", "switch", 0})) { /* the break in there is its own */
        int z = closing(w, j + 1, k), body = z + 1;
        if (z < k && sign(w, body, '{')) j = closing(w, body, k);
      }
    }
    char *does = statements(w, a, k, step);
    if (all) rest = does;
    else put(&out, fmt("%s{%s}", when.p, does));
    i = next;
  }
  if (rest || values) put(&out, fmt("_{%s}", rest ? rest : ""));
  shaped = true;
  return out.p;
}
#include "arms.c"
static char *one_or_block(char *does) { return strncmp(does, "if", 2) && strncmp(does, "match", 5) ? fmt("{%s}", does) : does; } /* else n=f();if(n!=null){...} */
static char *last_test(Words *w, int o, int c) { /* do{...}while(++i<n);: at the end of each round i++;if(!(i<n)){break;} */
  if ((pair(w, o + 1, "++") || pair(w, o + 1, "--")) && sign(w, o + 3, 'a')) {
    int e = path_end(w, o + 3);
    if (e < c && strchr("<>=!", w->w[e + 1].k)) return fmt("%s%s;if(!(%s)){break;}", part(w, o + 3, e + 1), sign(w, o + 1, '+') ? "++" : "--", part(w, o + 3, c));
  }
  if (sign(w, o + 1, 'a')) {
    int e = path_end(w, o + 1);
    if (e + 3 < c && (pair(w, e + 1, "++") || pair(w, e + 1, "--")) && strchr("<>=!", w->w[e + 3].k)) return fmt("%s%s;if(!(%s%s%s)){break;}", part(w, o + 1, e + 1), sign(w, e + 1, '+') ? "++" : "--", part(w, o + 1, e + 1), sign(w, e + 1, '+') ? "-1" : "+1", part(w, e + 3, c));
  }
  return fmt("if(!%s){break;}", part(w, o, c + 1));
}
static char *one_statement(Words *w, int *at, int end, const char *step) {
  static const char *const other_if[] = {"elif", "elseif", "elsif", 0};
  int a = *at, i = a, c = sign(w, a + 1, '(') ? closing(w, a + 1, end) : end;
  if (sign(w, a, '{')) return block_of(w, at, end, step);
  char *before = "", *when_ = 0, *left = or_leave(w, at, end, step);
  if (!left) left = tried(w, at, end, step);
  if (left) { shaped = true; return left; }
  if ((same_word(w, a, "if") || same_word(w, a, "while")) && same_word(w, a + 1, "let") && same_word(w, a + 2, "Some") && sign(w, a + 3, '(') && sign(w, a + 4, 'a') && sign(w, a + 5, ')') && sign(w, a + 6, '=') && find_sign(w, a, end, '{') < end) { /* if let Some(x)=f(){...} */
    c = find_sign(w, a, end, '{') - 1;
    before = fmt("%s=%s;", word_at(w, a + 4), part(w, a + 7, c + 1));
    when_ = fmt("%s!=null", word_at(w, a + 4));
  } else if (c < end && (same_word(w, a, "if") || same_word(w, a, "while"))) known_as(w, 0, a + 2, c, &before, &when_);
  if (when_ && same_word(w, a, "while")) {
    *at = c + 1;
    char *body = block_of(w, at, end, 0);
    shaped = true;
    return fmt("while(true){%sif(!(%s)){break;}%s", before, when_, body + 1);
  }
  if (!when_ && same_word(w, a, "if")) { /* if(load(p) is Err(e)){...}else{...}  if let Err(e)=load(p){...}: match(load(p)){Err(e){...}_{...}} */
    int let_ = same_word(w, a + 1, "let") ? a + 2 : 0, is_ = a + 2, open = c + 1;
    if (let_) { is_ = find_sign(w, let_, end, '='); open = find_sign(w, is_, end, '{'); }
    else for (; is_ < c && !same_word(w, is_, "is"); is_++) if (strchr("([{", w->w[is_].k)) is_ = closing(w, is_, c);
    int p = let_ ? let_ : is_ + 1, stop = let_ ? is_ : c;
    if ((let_ || c < end) && open < end && sign(w, open, '{') && is_ > a + 2 && p < stop && sign(w, p, 'a') && isupper((unsigned char)*word_at(w, p)) && sign(w, path_end(w, p) + 1, '(') && closing(w, path_end(w, p) + 1, stop) == stop - 1) {
      char *of = let_ ? part(w, is_ + 1, open) : part(w, a + 2, is_), *when = part(w, p, stop), *other = "{}";
      *at = open;
      char *then = block_of(w, at, end, step);
      if (same_word(w, *at, "else")) { ++*at; other = same_word(w, *at, "if") ? fmt("{%s}", one_statement(w, at, end, step)) : block_of(w, at, end, step); }
      shaped = true;
      return fmt("match(%s){%s%s _%s}", of, when, then, other);
    }
  }
  if (c < end && (same_word(w, a, "if") || in_words(w, a, other_if))) {
    i = c + 1;
    char *then = block_of(w, &i, end, step);
    Buf b = {0};
    shaped |= when_ != 0;
    put(&b, when_ ? fmt("%sif(%s)%s", before, when_, then) : fmt("if%s%s", part(w, a + 1, c + 1), then));
    if (in_words(w, i, other_if)) { shaped = true; put(&b, fmt("%selse ", gap(w, i))); put(&b, one_or_block(one_statement(w, &i, end, step))); }
    else if (same_word(w, i, "else")) {
      put(&b, fmt("%selse", gap(w, i)));
      i++;
      if (same_word(w, i, "if")) { put(&b, " "); put(&b, one_or_block(one_statement(w, &i, end, step))); }
      else put(&b, block_of(w, &i, end, step));
    }
    *at = i;
    return b.p;
  }
  if (c < end && same_word(w, a, "while") && !sign(w, c + 1, ';')) { /* while((line=f())!=null){...}: while(true){line=f();if(line==null){break;}...}. while(n-->0) */
    static const char *const signs_[][2] = {{"==", "!="}, {"!=", "=="}, {"<=", ">"}, {">=", "<"}, {"<", ">="}, {">", "<="}};
    int o = a + 2, z = sign(w, o, '(') ? closing(w, o, c) : c, k = 0, v = 0;
    char *first_ = 0, *name = 0;
    if (z < c && sign(w, o + 1, 'a') && sign(w, o + 2, '=') && !pair(w, o + 2, "==") && !pair(w, o + 2, "=>")) { name = word_at(w, o + 1); first_ = fmt("%s=%s;", name, part(w, o + 3, z)); k = z + 1; }
    else {
      bool front = pair(w, o, "++") || pair(w, o, "--"), behind = sign(w, o, 'a') && (pair(w, path_end(w, o) + 1, "++") || pair(w, path_end(w, o) + 1, "--"));
      if (front || behind) {
        int x = front ? o + 2 : o, e = path_end(w, x), s = front ? o : e + 1;
        name = part(w, x, e + 1), k = front ? e + 1 : e + 3, v = behind ? sign(w, s, '+') ? -1 : 1 : 0;
        first_ = fmt("%s=%s%c1;", name, name, *word_at(w, s));
      }
    }
    int from_ = k;
    if (first_) for (int m = 0; m < 6; m++) {
      const char *s = signs_[m][0];
      int n = (int)strlen(s);
      if (!(n == 2 ? pair(w, k, s) : sign(w, k, *s) && !sign(w, k + 1, '='))) continue;
      k += n;
      if (k < c && sign(w, k, '=') && n == 2) k++; /* !== */
      bool whole = sign(w, k, '0') && k + 1 == c;
      if (k >= c || (v && !whole)) break;
      for (int q = k; q < c; q++) if (pair(w, q, "&&") || pair(w, q, "||") || sign(w, q, '?') || same_word(w, q, name)) k = c;
      if (k >= c) break;
      char *stop = v ? fmt("%lld", strtoll(word_at(w, k), 0, 0) - v) : part(w, k, c);
      i = c + 1;
      char *body = block_of(w, &i, end, 0);
      *at = i;
      shaped = true;
      return fmt("while(true){%sif(%s%s%s){break;}%s", first_, name, signs_[m][1], stop, body + 1);
    }
    if (first_ && from_ < c && strchr("<>=!", w->w[from_].k)) { /* while(++i<5&&n<9), while(i++<n), while((line=f())!=null&&line!="") */
      i = c + 1;
      char *body = block_of(w, &i, end, 0);
      *at = i;
      shaped = true;
      return fmt("while(true){%sif(!(%s%s%s)){break;}%s", first_, name, v < 0 ? "-1" : v ? "+1" : "", part(w, from_, c), body + 1);
    }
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
        char *steps_ = steps_of(w, n, x, c, at, end);
        if (steps_) { shaped = true; return steps_; }
        if (same_word(w, x, "range") && sign(w, x + 1, '(') && closing(w, x + 1, c) == c - 1) { /* range(n) range(1,n) */
          int m = find_sign(w, x + 2, c - 1, ',');
          if (m == c - 1 && x + 2 < m) { shaped = true; head = fmt("%s in 0..%s", word_at(w, n), part(w, x + 2, m)); }
          else if (m < c - 1 && find_sign(w, m + 1, c - 1, ',') == c - 1) { shaped = true; head = fmt("%s in %s..%s", word_at(w, n), part(w, x + 2, m), part(w, m + 1, c - 1)); }
        }
        for (int k = x; k < c; k = strchr("([{", w->w[k].k) ? closing(w, k, c) + 1 : k + 1) if (pair(w, k, "..") && sign(w, k + 2, '=')) { shaped = true; head = fmt("%s in %s..%s", word_at(w, n), part(w, x, k), one_more(part(w, k + 3, c))); break; }
      }
      if (same_word(w, a, "foreach")) shaped = true;
      i = c + 1;
      char *body = block_of(w, &i, end, 0);
      *at = i;
      return fmt("for(%s)%s", head, body);
    }
  }
  if (same_word(w, a, "do") && !sign(w, a + 1, '{')) { /* do x++; while(x<5); */
    int k = a + 1;
    char *one = one_statement(w, &k, end, 0);
    if (same_word(w, k, "while") && sign(w, k + 1, '(') && closing(w, k + 1, end) < end) {
      int z = closing(w, k + 1, end);
      shaped = true;
      *at = sign(w, z + 1, ';') ? z + 2 : z + 1;
      return fmt("while(true){%s%s}", one, last_test(w, k + 1, z));
    }
  }
  if ((same_word(w, a, "unchecked") || same_word(w, a, "checked")) && sign(w, a + 1, '{')) { int z = closing(w, a + 1, end); shaped = true; *at = z < end ? z + 1 : end; return statements(w, a + 2, z, step); }
  if (same_word(w, a, "do") && sign(w, a + 1, '{')) {
    int e = closing(w, a + 1, end), close_ = e + 2 < end ? closing(w, e + 2, end) : end;
    if (close_ < end && same_word(w, e + 1, "while") && sign(w, e + 2, '(')) {
      shaped = true;
      *at = sign(w, close_ + 1, ';') ? close_ + 2 : close_ + 1;
      char *ends = last_test(w, e + 2, close_);
      return fmt("while(true){%s%s}", statements(w, a + 2, e, ends), ends);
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
    char *arms = e < end && other_arms(w, c + 1, e) ? arms_of(w, c + 1, e, 0, step, plain_subject(w, part(w, a + 1, c + 1))) : 0;
    if (arms) { shaped = true; *at = e + 1; return fmt("match%s{%s%s}", part(w, a + 1, c + 1), arms, gap(w, e)); }
    put(&b, fmt("match%s{", part(w, a + 1, c + 1)));
    for (i = c + 2; i < e;) {
      int o = find_sign(w, i, e, '{');
      if (o >= e) { put(&b, fmt("%s%s", gap(w, i), part(w, i, e))); break; }
      bool arrow = pair(w, o - 2, "=>"), other = (same_word(w, i, "default") || same_word(w, i, "else")) && o - (arrow ? 2 : 0) == i + 1;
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
  char *given = given_match(w, at, end, step);
  if (given) { shaped = true; return given; }
  int s = find_sign(w, a, end, ';');
  *at = s < end ? s + 1 : end;
  step_here = step;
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
  shape_from = from;
  shape_end = end;
  char *new_ = statements(w, from, end, 0);
  if (shaped) { Habit k = {w->w[from - 1].to, end < w->n ? w->w[end].from : w->w[end - 1].to, new_}; ADD(habits_, nhabits, k); }
}
/* "a"+b+"c" is $"a{b}c". i: where a value begins. gives where it ends when it was put right, else i */
static int added_up(Words *w, int i, int end) {
  int from[64], to[64], n = 0, p = i;
  for (;; p++) {
    if (n == 64) return i;
    from[n] = p;
    if (same_word(w, p, "return") || same_word(w, p, "if") || same_word(w, p, "else") || same_word(w, p, "while") || same_word(w, p, "for")) return i;
    for (; p < end; p++) {
      char k = w->w[p].k;
      if (k == '{') return i;
      if (strchr("([", k)) { p = closing(w, p, end); if (p >= end) return i; continue; }
      if (strchr(";,)]}?:=<>!|&+", k) || (p > from[n] && (same_word(w, p, "for") || same_word(w, p, "if")))) break; /* ["-"+x for x in xs if ...] */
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
    if (to[k] == from[k] + 1 && x[0] == '$' && x[1] == '"') put_n(&b, x + 2, len - 3);
    else if (to[k] == from[k] + 1 && (x[0] == '"' || (x[0] == '\'' && len > 2))) {
      if (!strcmp(x, "'\"'")) x = "'\\\"'", len = 4;
      if (!strcmp(x, "'\\''")) x = "'''", len = 3;
      for (size_t j = 1; j + 1 < len; j++) { if (x[j] == '\\' && x[j + 1] == 'u' && x[j + 2] == '{') { while (j + 1 < len && x[j] != '}') put_n(&b, x + j++, 1); } else if (x[j] == '\\') put_n(&b, x + j++, 1); else if (filled && (x[j] == '{' || x[j] == '}')) put_n(&b, x + j, 1); put_n(&b, x + j, 1); }
    } else put(&b, fmt("{%s}", bare_(w, from[k], to[k])));
  }
  put(&b, "\"");
  cut_words(w, i, p, b.p);
  return p;
}
static int hex_at(const char *s, int n) { /* -1: there are not n digits */
  int v = 0;
  for (int i = 0; i < n; i++) { if (!isxdigit((unsigned char)s[i])) return -1; v = v * 16 + (s[i] <= '9' ? s[i] - '0' : (s[i] | 32) - 'a' + 10); }
  return v;
}
static char *other_escapes(char *text) { /* "\x1b[1m" "\u00e9" "\b": \u{...}. 0: there was none */
  Buf b = {0};
  bool in = false; /* in "..." */
  int done = 0;
  for (int i = 0; text[i];) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) break; i = (int)(e - text) + 2; continue; }
    if (text[i] == '\n') in = false;
    if (text[i] == '"' && !(i && text[i - 1] == '\'' && text[i + 1] == '\'')) in = !in;
    if (text[i] == '`' && !in && !(i && text[i - 1] == '\'' && text[i + 1] == '\'')) return 0; /* first that */
    if (text[i] != '\\') { i++; continue; }
    int c = -1, n = 2;
    switch (text[i + 1]) {
    case 'b': c = 8; break;
    case 'f': c = 12; break;
    case 'v': c = 11; break;
    case 'e': c = 27; break;
    case 'x': c = hex_at(text + i + 2, 2); n = 4; break;
    case '0': if (text[i + 2] == '3' && text[i + 3] == '3') c = 27, n = 4; break;
    case 'u':
      c = hex_at(text + i + 2, 4);
      n = 6;
      if (c >= 0xD800 && c < 0xDC00) { int low = text[i + 6] == '\\' && text[i + 7] == 'u' ? hex_at(text + i + 8, 4) : -1; c = low >= 0xDC00 && low < 0xE000 ? 0x10000 + (c - 0xD800) * 0x400 + low - 0xDC00 : -1; n = 12; }
      break;
    default: break;
    }
    if (c < 0 || (c >= 0xD800 && c < 0xE000)) { i += text[i + 1] ? 2 : 1; continue; }
    put_n(&b, text + done, (size_t)(i - done));
    put(&b, c == '\n' ? "\\n" : c == '\r' ? "\\r" : c == '\t' ? "\\t" : !c ? "\\0" : fmt("\\u{%x}", c));
    done = i += n;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static int inner_anew(char *text, int i, Buf *b, int *done, char *(*f)(char *)) { /* the same between the { } of the $"..." at i. where it ends */
  int e = text_end(text, i);
  for (int k = i + 2; k < e - 1; k++) {
    if (text[k] == '\\' || (text[k] == '{' && text[k + 1] == '{')) { k++; continue; }
    if (text[k] != '{') continue;
    int z = k + 1;
    for (int deep = 1; z < e - 1; z++) { if (text[z] == '"' || (text[z] == '$' && text[z + 1] == '"')) { z = text_end(text, z) - 1; continue; } deep += text[z] == '{' ? 1 : text[z] == '}' ? -1 : 0; if (!deep) break; }
    if (z >= e - 1) break;
    char *inner = f(slice(text, k + 1, z));
    if (inner) { put_n(b, text + *done, (size_t)(k + 1 - *done)); put(b, inner); *done = z; }
    k = z;
  }
  return e;
}
static char *joined_text(char *text) { /* `a ${b}`: $"a {b}". 0: there was none */
  Buf b = {0};
  int done = 0;
  for (int i = 0; text[i];) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) break; i = (int)(e - text) + 2; continue; }
    bool r_ = text[i] == 'r' && text[i + 1] == '"' && !(i && (name_sign(text[i - 1]) || text[i - 1] == '"')); /* r"\d+" of Python */
    if (r_ || (text[i] == '@' && text[i + 1] == '"') || ((text[i] == '@' || text[i] == '$') && (text[i + 1] == '@' || text[i + 1] == '$') && text[i] != text[i + 1] && text[i + 2] == '"')) { /* @"C:\new" $@"{x}\y" */
      bool filled = text[i] == '$' || text[i + 1] == '$';
      int e = i + 2 + filled, in = 0;
      put_n(&b, text + done, (size_t)(i - done));
      put(&b, filled ? "$\"" : "\"");
      for (; text[e]; e++) {
        if (text[e] == '"' && text[e + 1] == '"' && !in && !r_) { put(&b, "\\\""); e++; continue; }
        if (r_ && text[e] == '\\' && text[e + 1] == '"') { put(&b, "\\\\\\\""); e++; continue; }
        if (text[e] == '"' && !in) break;
        if (filled && text[e] == '{' && text[e + 1] != '{') in++;
        if (in && text[e] == '}') in--;
        if (!in && text[e] == '\\') put(&b, "\\\\"); else if (text[e] == '\n') put(&b, "\\n"); else if (text[e] != '\r') put_n(&b, text + e, 1);
      }
      if (!text[e]) return 0;
      put(&b, "\"");
      done = i = e + 1;
      continue;
    }
    if (text[i] == '$' && text[i + 1] == '"') { i = inner_anew(text, i, &b, &done, joined_text); continue; }
    if (text[i] == '"') { i = text_end(text, i - (i && text[i - 1] == '$')); continue; }
    if (text[i] == '\'') { int k = i + 1; if (text[k] == '\\') k++; if (text[k]) k++; while ((text[k] & 0xC0) == 0x80) k++; if (text[k] != '\'') for (k = i + 1; text[k] && text[k] != '\n' && text[k] != '\''; k++) {} i = text[k] ? k + 1 : k; continue; }
    if (text[i] != '`') { i++; continue; }
    int e = i + 1;
    bool filled = false;
    for (; text[e] && text[e] != '`'; e++) {
      if (text[e] == '\\' && text[e + 1]) { e++; continue; }
      if (text[e] == '$' && text[e + 1] == '{') {
        int deep = 0;
        filled = true;
        for (e++; text[e]; e++) { if (text[e] == '`') return 0; if (text[e] == '"') { e = text_end(text, e - (e && text[e - 1] == '$')) - 1; continue; } deep += text[e] == '{' ? 1 : text[e] == '}' ? -1 : 0; if (!deep) break; }
        if (!text[e]) return 0;
      }
    }
    if (!text[e]) return 0;
    put_n(&b, text + done, (size_t)(i - done));
    put(&b, filled ? "$\"" : "\"");
    for (int k = i + 1; k < e; k++) {
      if (text[k] == '\\' && (text[k + 1] == '`' || text[k + 1] == '$')) { put_n(&b, text + ++k, 1); continue; }
      if (text[k] == '\\') { put_n(&b, text + k++, 2); continue; }
      if (text[k] == '$' && text[k + 1] == '{') { int from = ++k, deep = 0; for (;; k++) { if (text[k] == '"') { k = text_end(text, k - (k && text[k - 1] == '$')) - 1; continue; } deep += text[k] == '{' ? 1 : text[k] == '}' ? -1 : 0; if (!deep) break; } put_n(&b, text + from, (size_t)(k + 1 - from)); continue; }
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
static bool own_file(const char *base);
static char *maybe_lists(char *text) { /* Way?[] row=[];: Way[] row=[];  a list can hold null. 0: there was none */
  Words w = words_of(fmt("%s", text));
  Buf b = {0};
  int done = 0;
  for (int i = 1; i + 3 < w.n; i++) {
    int e = i + 1;
    while (sign(&w, e, '[') && sign(&w, e + 1, ']')) e += 2 + sign(&w, e + 2, '?');
    if (!sign(&w, i, '?') || !strchr("a>]", w.w[i - 1].k) || e == i + 1 || !sign(&w, e, 'a') || w.w[i].from != w.w[i - 1].to) continue;
    put_n(&b, text + done, (size_t)(w.w[i].from - done));
    done = w.w[i].to;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static char *pattern_text(char *text) { /* new Regex("\d+"): Pattern("\\d+"). 0: there was none */
  Buf b = {0};
  int done = 0, in = 0; /* how many ( are open in a call of Pattern */
  bool regex = !own_file("Regex"), own = own_file("Pattern");
  for (int i = 0; text[i];) {
    if (text[i] == '/' && text[i + 1] == '/') { while (text[i] && text[i] != '\n') i++; continue; }
    if (text[i] == '/' && text[i + 1] == '*') { char *e = strstr(text + i + 2, "*/"); if (!e) break; i = (int)(e - text) + 2; continue; }
    if (text[i] == '\'') { int k = i + 1; if (text[k] == '\\') k++; if (text[k]) k++; while ((text[k] & 0xC0) == 0x80) k++; if (text[k] != '\'') { i++; continue; } i = k + 1; continue; }
    if (text[i] == '$' && text[i + 1] == '"') { /* $"{Regex.IsMatch(s,"\d")}" */
      i = inner_anew(text, i, &b, &done, pattern_text);
      continue;
    }
    if (text[i] == '"') {
      int e = text_end(text, i);
      if (in) for (int k = i + 1; k < e - 1; k++) {
        if (text[k] != '\\') continue;
        if (strchr("dDwWsSbBAzpP.()[]{}*+?|^$/-", text[k + 1])) { put_n(&b, text + done, (size_t)(k - done)); put(&b, "\\\\"); done = k + 1; }
        k++;
      }
      i = e;
      continue;
    }
    if (isalpha((unsigned char)text[i]) || text[i] == '_') {
      int e = i;
      while (isalnum((unsigned char)text[e]) || text[e] == '_') e++;
      bool is = e - i == 5 && !strncmp(text + i, "Regex", 5) && regex && !(i && text[i - 1] == '.');
      if (is) { put_n(&b, text + done, (size_t)(i - done)); put(&b, "Pattern"); done = e; }
      if ((is || (e - i == 7 && !strncmp(text + i, "Pattern", 7))) && !own && !in) { int k = e; if (text[k] == '.') for (k++; isalpha((unsigned char)text[k]); k++) {} if (text[k] == '(') { i = k + 1; in = 1; continue; } }
      i = e;
      continue;
    }
    if (in && text[i] == '(') in++;
    if (in && text[i] == ')') in--;
    i++;
  }
  if (!done) return 0;
  put(&b, text + done);
  return b.p;
}
static int value_end(Words *w, int i, int end) { /* behind the value that begins at i: a text, a number, a.b(c)[d] */
  if (i >= end || !strchr("a0\"'([", w->w[i].k)) return i;
  if (strchr("([", w->w[i].k)) i = closing(w, i, end);
  if (same_word(w, i, "new") && i + 1 < end && sign(w, i + 1, 'a')) { /* new List<int>()  new Card(1){Price=2} */
    int k = i + 2;
    while (k + 1 < end && sign(w, k, '.') && sign(w, k + 1, 'a')) k += 2;
    if (k < end && sign(w, k, '<')) { int m = k; for (int deep = 0; m < end; m++) { if (sign(w, m, '<')) deep++; else if (sign(w, m, '>')) { if (!--deep) break; } else if (!strchr("a,.[]?", w->w[m].k)) { m = end; break; } } if (m < end) k = m + 1; }
    if (k < end && sign(w, k, '(') && closing(w, k, end) < end) k = closing(w, k, end) + 1;
    if (k < end && sign(w, k, '{') && closing(w, k, end) < end) k = closing(w, k, end) + 1;
    i = k - 1;
  }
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
static bool is_type_file(const char *base) { /* a struct or enum of the project */
  for (int i = 0; i < nfiles; i++) if (eq(files[i]->base, base)) { char *t = files[i]->text; return !strncmp(t, "struct ", 7) || !strncmp(t, "enum ", 5); }
  return false;
}
static int choice_in(Words *x, int a, int b, int *from, int *other, int *to) { /* the first c?a:b between a and b, at any depth. gives its ?, or b */
  for (int q = a + 1; q < b; q++) {
    if (!sign(x, q, '?') || pair(x, q, "??") || pair(x, q, "?.") || pair(x, q - 1, "??")) continue;
    int k = q - 1, o = find_other(x, q, b), e;
    for (; k >= a; k--) {
      if (strchr(")]}", x->w[k].k)) { int deep = 0; for (; k >= a; k--) { if (strchr(")]}", x->w[k].k)) deep++; if (strchr("([{", x->w[k].k) && !--deep) break; } if (k < a) return b; continue; }
      if (strchr("([{,;?:", x->w[k].k) || same_word(x, k, "return") || same_word(x, k, "in")) break;
      if (sign(x, k, '=') && !pair(x, k, "==") && !pair(x, k - 1, "==") && !pair(x, k - 1, "!=") && !pair(x, k - 1, "<=") && !pair(x, k - 1, ">=")) break;
    }
    if (o >= b || k + 1 == q || o == q + 1) return b;
    int more = 0;
    for (e = o + 1; e < b && !strchr(")],;}", x->w[e].k) && !(sign(x, e, ':') && !more); e++) { if (strchr("([{", x->w[e].k)) e = closing(x, e, b); else if (pair(x, e, "??") || pair(x, e, "?.")) e++; else more += sign(x, e, '?') ? 1 : sign(x, e, ':') ? -1 : 0; }
    if (e > b || e == o + 1) return b;
    *from = k + 1, *other = o, *to = e;
    return q;
  }
  return b;
}
static const char *const pure_[] = {"length", "parse_int", "parse_float", "contains", "Contains", "ContainsKey", "contains_key", "includes", "has", "get", "find", "starts", "ends", "StartsWith", "EndsWith", "startsWith", "endsWith", "trim", "Trim", "upper", "lower", "ToUpper", "ToLower", "ToString", "is_digit", "is_letter", "is_space", "Abs", "Max", "Min", "absolute", "maximum", "minimum", "join", "repeat", "chars", "split", "sorted", "reversed", "sum", 0};
static bool calls_in(Words *w, int a, int b) { for (int i = a; i + 1 < b; i++) if (sign(w, i, 'a') && sign(w, i + 1, '(') && !(in_words(w, i, pure_) && (sign(w, i - 1, '.') || same_word(w, i, "ContainsKey"))) && !(sign(w, i - 1, '.') && (same_word(w, i - 2, "math") || same_word(w, i - 2, "Math") || same_word(w, i - 2, "bits"))) && !same_word(w, i, "if") && !same_word(w, i, "return") && closing(w, i + 1, b) < b) return true; return false; } /* that are over before b */
static bool reads_in(Words *w, int a, int b) { for (int i = a; i < b; i++) if (sign(w, i, '.') || sign(w, i, '[') || (sign(w, i, 'a') && sign(w, i + 1, '('))) return true; return false; }
static int value_end(Words *w, int i, int end);
static bool or_else_at(Words *x, int q, int from, int end, int *a, int *e) { /* f().g[1]??b with the ?? at q: where it begins and ends. Only where nothing else can be meant */
  int k = q - 1;
  for (; k >= from;) {
    if (strchr(")]", x->w[k].k)) { int deep = 0; for (; k >= from; k--) { if (strchr(")]}", x->w[k].k)) deep++; if (strchr("([{", x->w[k].k) && !--deep) break; } if (k < from) return false; if (k > from && (sign(x, k - 1, 'a') || strchr(")]", x->w[k - 1].k)) && !same_word(x, k - 1, "return") && !same_word(x, k - 1, "in")) { k--; continue; } break; }
    if (k > from + 2 && sign(x, k, 'a') && pair(x, k - 2, "?.")) { k -= 3; continue; } /* find(9)?.name??"none" */
    if (k > from + 1 && sign(x, k, 'a') && sign(x, k - 1, '.') && !pair(x, k - 2, "..")) { k -= 2; continue; }
    break;
  }
  if (k < from || k >= q || !strchr(k == q - 1 ? "a([" : "a([\"", x->w[k].k)) return false; /* "a,b".find(",")??0 too */
  if (k > from && !strchr("([,;{}=:<>", x->w[k - 1].k) && !same_word(x, k - 1, "return") && !same_word(x, k - 1, "in")) return false;
  int v = q + 2, stop = value_end(x, sign(x, v, '-') ? v + 1 : v, end);
  if (stop <= v || same_word(x, v, "throw") || (stop < end && !strchr(")],;}:", x->w[stop].k) && !pair(x, stop, "??"))) return false;
  *a = k, *e = stop;
  return true;
}
static bool alive(Words *w, int a, int b) { for (int i = a; i < b; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$') return true; return reads_in(w, a, b); }
static bool shown_first(Words *w, int start, int a, int b) { /* shown=...; in front of the statement */
  char *shown = free_name(w, "shown");
  Habit first = {w->w[start].from, w->w[start].from, fmt("%s=%s;", shown, part(w, a, b))};
  ADD(habits_, nhabits, first);
  cut_words(w, a, b, shown);
  return true;
}
static bool values_first(Words *w, int start, int from, int i) { /* x=g(a)+f(h(x),c?1:2); with the c at i: what stands in front is worked out first, from the left and from the outside: shown=g(a);shown2=h(x); */
  int name = path_end(w, start);
  if (sign(w, start, 'a') && !isupper((unsigned char)*word_at(w, start)) && name >= start + 4 && sign(w, name + 1, '(') && closing(w, name + 1, w->n) >= i && name + 1 < i) return shown_first(w, start, start, name - 1); /* this.out.push(xs.pop()??1): shown=this.out; */
  int s = from;
  if (same_word(w, s, "return") || same_word(w, s, "if")) s++;
  for (;;) {
    int low = -1, rank = 9, k = s; /* the last of the operators that bind least */
    bool odd = false;
    for (; k < i; k++) {
      if (strchr("([{", w->w[k].k)) { if (closing(w, k, w->n) >= i) break; k = closing(w, k, w->n); continue; }
      if (sign(w, k, ',')) {
        int v = sign(w, s, 'a') && sign(w, s + 1, ':') ? s + 2 : s;
        if (v < k && !pair(w, v, "..") && alive(w, v, k)) return shown_first(w, start, v, k);
      }
      if (strchr(",:", w->w[k].k) || same_word(w, k, "in") || (sign(w, k, '=') && k > s && strchr("+-*/%", w->w[k - 1].k))) { s = k + 1; low = -1; rank = 9; odd = false; continue; }
      if (pair(w, k, "..")) { if (k > s) { low = k; rank = 0; } k++; continue; }
      if (pair(w, k, "!=") || pair(w, k, "==") || pair(w, k, "<=") || pair(w, k, ">=")) { low = k++; rank = 0; continue; }
      if (strchr("?!=&|", w->w[k].k)) { odd = true; continue; }
      if (k == s || strchr("+-*/%<>=(,:", w->w[k - 1].k)) continue; /* -x */
      int now = strchr("<>", w->w[k].k) ? 0 : strchr("+-", w->w[k].k) ? 1 : strchr("*/%", w->w[k].k) ? 2 : 9;
      if (now <= rank && now < 9) { low = k; rank = now; }
    }
    if (low >= 0) {
      if (alive(w, s, low)) return !odd && shown_first(w, start, s, low);
      s = low + 1 + (pair(w, low, "==") || pair(w, low, "!=") || pair(w, low, "<=") || pair(w, low, ">=") || pair(w, low, ".."));
      continue;
    }
    if (k >= i) return false;
    while (s < k && strchr("-!", w->w[s].k)) s++;
    if (sign(w, k, '(') && k - 2 > s && sign(w, k - 1, 'a') && sign(w, k - 2, '.') && (calls_in(w, s, k - 1) || same_word(w, s, "this"))) return shown_first(w, start, s, k - 2); /* g(a).f(c?1:2) */
    if (calls_in(w, s, k)) return false;
    s = k + 1;
  }
}
static bool in_steps(Words *w, int start, int i, int end) { /* return a&&(b??c)==1;: both=a;if(both){both=(b??c)==1;}return both; */
  int p = start, z = 0;
  if (same_word(w, start, "if") && sign(w, start + 1, '(')) { p = start + 2; z = closing(w, start + 1, end); }
  else if (same_word(w, start, "return")) p++;
  else {
    while (p < i && strchr("a.", w->w[p].k)) p++;
    if (p == start || (!sign(w, p, '=') && !sign(w, p, '(')) || pair(w, p, "==")) return false;
    if (sign(w, p, '(') && !sign(w, z = closing(w, p, end), ';' ) && !sign(w, z + 1, ';')) return false; /* f(a&&(b??c)==1); */
    p++;
  }
  if (!z) for (z = i; z < end && !sign(w, z, ';'); z++) if (strchr("([{", w->w[z].k)) z = closing(w, z, end);
  if (z >= end) return false;
  int a = p, b = z, at = 0;
  bool not_ = false;
  while (sign(w, a, '(') || (sign(w, a, '!') && sign(w, a + 1, '('))) {
    int o = a + sign(w, a, '!');
    if (closing(w, o, b) != b - 1) break;
    not_ ^= o > a;
    a = o + 1;
    b--;
  }
  bool or_ = false;
  for (int k = a; k < b; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; }
    if (sign(w, k, '?') && !pair(w, k, "??") && !pair(w, k, "?.") && !pair(w, k - 1, "??")) return false; /* a&&b?c:d */
    if (pair(w, k, "=>") || sign(w, k, ',')) return false;
    if (pair(w, k, "||") && (!or_ || k < i)) { at = k; or_ = true; }
    if (pair(w, k, "&&") && !or_ && k < i) at = k;
  }
  if (!at) return false;
  char *both = free_name(w, or_ ? "either" : "both");
  cut_words(w, start, z, fmt("%s=%s;if(%s%s){%s=%s;}%s%s%s%s", both, part(w, a, at), or_ ? "!" : "", both, both, part(w, at + 2, b), part(w, start, p), p == start + 1 ? " " : "", not_ ? "!" : "", both));
  return true;
}
static bool indexed(Words *w, int a, int b) { for (; a < b; a++) if (sign(w, a, '[') && !sign(w, a + 1, ']')) return true; return false; } /* rows[t].rank, not int[] x */
static bool choices(Words *w, int from, int end) { /* f(c?a:b);: if(c){chosen=a;}else{chosen=b;}f(chosen); where nothing can come out differently */
  static const char *const loops[] = {"while", "for", "foreach", "else", "do", "match", "switch", 0};
  for (int i = from, start = from, deep = 0; i < end; i++) {
    if (strchr("([", w->w[i].k)) deep++;
    if (strchr(")]", w->w[i].k)) deep--;
    if (strchr("{};", w->w[i].k) && deep <= 0) { start = i + 1; deep = 0; continue; }
    int a = -1, o = 0, e = 0, q = 0;
    Words x = *w;
    bool null_ = false; /* a??b */
    if (pair(w, i, "??")) { null_ = or_else_at(w, i, start, end, &a, &e) && !(sign(w, a - 1, '=') && !pair(w, a - 2, "==") && sign(w, e, ';') && !indexed(w, start, a - 1)); if (!null_) { a = -1; i++; continue; } q = i; o = i + 1; }
    else if (sign(w, i, '?')) { int stop = i; while (stop < end && !(strchr(";{}", w->w[stop].k))) { if (strchr("([", w->w[stop].k)) stop = closing(w, stop, end); stop++; } q = choice_in(w, start - 1 < from ? from : start - 1, stop, &a, &o, &e); if (q != i) a = -1; }
    else if (sign(w, i, '"') && w->s[w->w[i].from] == '$') {
      char *s = w->s;
      for (int k = w->w[i].from + 2, in = 0, lo = 0; k < w->w[i].to - 1 && a < 0; k++) {
        if (!in && (s[k] == '{' || s[k] == '}') && s[k + 1] == s[k]) { k++; continue; }
        if (!in && s[k] == '\\') { k = escape_end(s, k) - 1; continue; }
        if (in && quoted_end(s, k) > k) { k = quoted_end(s, k); continue; }
        if (in && s[k] == '"') { k = text_end(s, k - (s[k - 1] == '$')) - 1; continue; }
        if (s[k] == '{' && !in++) lo = k + 1;
        if (s[k] == '}' && in && !--in) {
          x = words_within(s, lo, k);
          q = choice_in(&x, 0, x.n, &a, &o, &e);
          if (q >= x.n) a = -1;
          for (int m = 0; m < x.n && a < 0; m++) if (pair(&x, m, "??")) { null_ = or_else_at(&x, m, 0, x.n, &a, &e); if (!null_) { a = -1; break; } q = m; o = m + 1; }
          x.s = w->s;
        }
      }
    }
    if (a < 0) continue;
    bool once = false; /* for(x in c?a:b): what a loop goes through is asked for once, before it */
    if ((same_word(w, start, "for") || same_word(w, start, "foreach")) && sign(w, start + 1, '(') && x.w == w->w) for (int k = start + 2; k < a; k++) once |= same_word(w, k, "in") && sign(w, k - 1, 'a') && i < closing(w, start + 1, end);
    if ((same_word(w, start, "match") || same_word(w, start, "switch")) && sign(w, start + 1, '(') && i < closing(w, start + 1, end)) once = true; /* match(f(a??b)){...} */
    if (same_word(w, start, "while") && sign(w, start + 1, '(') && i < closing(w, start + 1, end) && sign(w, closing(w, start + 1, end) + 1, '{')) { /* asked for in each round */
      int c = closing(w, start + 1, end);
      cut_words(w, start, c + 2, fmt("while(true){if(!(%s)){break;}", part(w, start + 2, c)));
      return true;
    }
    if (same_word(w, start, "else") && same_word(w, start + 1, "if") && sign(w, start + 2, '(') && i < closing(w, start + 2, end)) { /* else if((a??b)==1){c}else{d}: else{if((a??b)==1){c}else{d}} */
      int z = closing(w, start + 2, end) + 1;
      while (z < end && sign(w, z, '{')) {
        z = closing(w, z, end);
        if (z >= end || !same_word(w, z + 1, "else")) break;
        z += same_word(w, z + 2, "if") && sign(w, z + 3, '(') ? closing(w, z + 3, end) - z + 1 : 2;
      }
      if (z < end && sign(w, z, '}')) { cut_words(w, start, start + 1, "else{"); cut_words(w, z, z + 1, "}}"); return true; }
    }
    if ((in_words(w, start, loops) && !once) || (start > from && same_word(w, start - 1, "else"))) continue;
    bool inside = x.w != w->w, before = false, reads = false, makes = calls_in(&x, a, e), looks = reads_in(&x, a, e), either = false, list = false;
    int upto = inside ? i : a, lead = start; /* xs[xs.length()-1]=f(x)??0; the value is worked out before its place, so only what stands behind the = comes first */
    for (int k = start; k < upto; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, upto); continue; } if (sign(w, k, '=') && k > start && !strchr("=<>!+-*/%?", w->w[k - 1].k) && !sign(w, k + 1, '=') && !sign(w, k + 1, '>')) { lead = k + 1; break; } }
    before = calls_in(w, lead, upto);
    for (int k = lead; k < upto; k++) before |= sign(w, k, '"') && w->s[w->w[k].from] == '$' && strchr(word_at(w, k), '('); /* f($"{g()}",x??1) */
    reads = reads_in(w, lead, upto) && makes;
    for (int k = lead; k < upto; k++) { either |= pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "??"); if (sign(w, k, '[') && closing(w, k, end) > i) for (int m = k; m < closing(w, k, end); m++) list |= same_word(w, m, "for"); if (pair(w, k, "=>")) list = true; }
    if (reads) { reads = false; for (int k = lead; k < upto; k++) reads |= (sign(w, k, '[') && k > lead && strchr("a)]", w->w[k - 1].k) && !same_word(w, k - 1, "return")) || (sign(w, k, '.') && !pair(w, k, "..") && !sign(w, k + 2, '=') && (!sign(w, k + 2, '(') || closing(w, k + 2, end) < upto)); /* xs.length()*(xs.pop()??0): the length comes first */ }
    bool ahead = false; /* what stands in the same text, in front of it */
    if (inside) {
      char *front = fmt("%s", w->s);
      for (int k = 0, in = 0; front[k]; k++) {
        if (k < w->w[i].from + 2 || k >= x.w[0].from) { front[k] = ' '; continue; }
        if (front[k] == '{') { in++; front[k] = ';'; continue; }
        if (front[k] == '}') { in--; front[k] = ';'; continue; }
        if (!in) front[k] = ' ';
      }
      Words y = words_of(front);
      ahead = (calls_in(&y, 0, y.n) && (looks || makes)) || (makes && reads_in(&y, 0, y.n));
      bool own = (calls_in(&x, 0, a) && looks) || (reads_in(&x, 0, a) && makes); /* {f(x)+(y??1)}: all of it is worked out in front of the text */
      for (int k = 0; k < a; k++) { either |= pair(&x, k, "&&") || pair(&x, k, "||") || pair(&x, k, "??"); list |= pair(&x, k, "=>") || (sign(&x, k, '[') && closing(&x, k, x.n) > a && word_in(&x, k, closing(&x, k, x.n), "for")); }
      if (own && (either || list)) continue;
      if ((ahead || own) && !(before && looks) && !reads) { /* $"{f(x)} {c?a:b}": what stands in front is worked out first, one after the other */
        char *s_ = w->s;
        for (int k = w->w[i].from + 2, in = 0, lo = 0; k < w->w[i].to - 1; k++) {
          if (!in && (s_[k] == '{' || s_[k] == '}') && s_[k + 1] == s_[k]) { k++; continue; }
          if (!in && s_[k] == '\\') { k = escape_end(s_, k) - 1; continue; }
          if (in && quoted_end(s_, k) > k) { k = quoted_end(s_, k); continue; }
          if (in && s_[k] == '"') { for (k++; k < w->w[i].to && s_[k] != '"'; k++) if (s_[k] == '\\') k++; continue; }
          if (s_[k] == '{' && !in++) lo = k + 1;
          if (s_[k] != '}' || !in || --in) continue;
          char *only_ = fmt("%s", s_);
          memset(only_, ' ', (size_t)lo);
          memset(only_ + k, ' ', strlen(only_ + k));
          Words z = words_of(only_);
          bool mine = lo <= x.w[0].from && x.w[0].from < k;
          if (mine && !own) break;
          int stop = 0;
          while (stop < z.n && !sign(&z, stop, ',') && !(sign(&z, stop, ':') && (!mine || stop >= e))) { if (strchr("([{", z.w[stop].k)) stop = closing(&z, stop, z.n); stop++; }
          if (!stop || stop > z.n || !reads_in(&z, 0, stop)) continue;
          char *shown = free_name(w, "shown");
          Habit first = {w->w[start].from, w->w[start].from, fmt("%s=%s;", shown, slice(s_, z.w[0].from, z.w[stop - 1].to))}, second = {z.w[0].from, z.w[stop - 1].to, shown};
          ADD(habits_, nhabits, first);
          ADD(habits_, nhabits, second);
          return true;
        }
      }
      if (own) continue;
    }
    if (either && same_word(w, start, "if") && sign(w, start + 1, '(')) { /* if(a&&(b??c)==1){d}: if(a){if((b??c)==1){d}} */
      int c = closing(w, start + 1, end), z = c < end && sign(w, c + 1, '{') ? closing(w, c + 1, end) : end, and_ = 0;
      bool or_ = false;
      for (int k = start + 2; k < c; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } or_ |= pair(w, k, "||"); if (pair(w, k, "&&") && k < i) and_ = k; }
      if (z < end && and_ && !or_ && !same_word(w, z + 1, "else")) { cut_words(w, and_, and_ + 2, "){if("); cut_words(w, z, z + 1, "}}"); return true; }
    }
    if (either && in_steps(w, start, i, end)) return true;
    if (!either && !list && ((before && looks) || reads) && values_first(w, start, lead, upto)) return true;
    if (either || list || (before && looks) || reads || ahead) continue;
    char *name = "chosen";
    for (int n = 2;; n++) { bool there = false; for (int k = 0; k < w->n; k++) there |= same_word(w, k, name) || (sign(w, k, '"') && strstr(word_at(w, k), name)); if (!there) break; name = fmt("chosen%d", n); }
    char *asked_ = bare_(&x, a, q), *value = null_ ? asked_ : bare_(&x, q + 1, o), *or_ = bare_(&x, o + 1, e);
    if (null_) asked_ = fmt("%s!=null", value);
    char *new_ = eq(asked_, fmt("%s!=null", value)) && !eq(or_, "null") ? fmt("%s=%s;if(%s==null){%s=%s;}", name, value, name, name, or_) : fmt("if(%s){%s=%s;}else{%s=%s;}", asked_, name, value, name, or_);
    if (sign(&x, a - 1, '(') && sign(&x, e, ')') && !(a > 1 && strchr("a)]", x.w[a - 2].k) && !same_word(&x, a - 2, "return"))) a--, e++;
    Habit first = {w->w[start].from, w->w[start].from, new_}, second = {x.w[a].from, x.w[e - 1].to, name};
    ADD(habits_, nhabits, first);
    ADD(habits_, nhabits, second);
    return true;
  }
  return false;
}
static int value_end(Words *w, int i, int end);
static bool generic(Words *w, int i, int from) { /* the > of List<List<int>> */
  int deep = 0;
  for (int k = i; k > from && strchr("a,.[]<>", w->w[k].k); k--) {
    if (sign(w, k, '>')) deep++;
    if (sign(w, k, '<') && --deep <= 0) return sign(w, k - 1, 'a') && isupper((unsigned char)*word_at(w, k - 1)) && !is_upper(word_at(w, k - 1));
  }
  return false;
}
static bool bit_signs(Words *w, int from, int end) { /* a&b: bits.and(a,b). x|=y;: x=bits.or(x,y); */
  static const char *const order[][2] = {{"~", "not"}, {"<<", "shift_left"}, {">>>", "shift_right"}, {">>", "shift_right_signed"}, {"&", "and"}, {"^", "xor"}, {"|", "or"}};
  for (int k = 0; k < 7; k++) {
    const char *s = order[k][0];
    bool shift = k > 0 && k < 4, done = false;
    int two = (int)strlen(s) - 1;
    for (int i = from; i < end; i++) {
      if (shift && k > 1 && generic(w, i, from)) continue;
      if (!(two ? pair(w, i, s) && (two == 1 || pair(w, i + 1, s + 1)) : sign(w, i, *s)) || in_words(w, from, (const char *const[]){"cout", "std", 0})) continue;
      if (!k) { int e = value_end(w, i + 1, end); if (e > i + 1) { cut_words(w, i, e, fmt("bits.not(%s)", bare_(w, i + 1, e))); done = true; i = e - 1; } continue; }
      if (i == from || !strchr("a0)]'", w->w[i - 1].k) || (!two && (pair(w, i, (char[]){*s, *s, 0}) || pair(w, i - 1, (char[]){*s, *s, 0})))) continue;
      if (same_word(w, i - 1, "return") || same_word(w, i - 1, "in")) continue;
      if (k == 6) { /* 1|2|3{ is a pattern */
        int p = i, q = i;
        while (p > from && strchr("a0.\"'|-", w->w[p - 1].k)) p--;
        while (q < end && strchr("a0.\"'|-", w->w[q].k)) q++;
        if (sign(w, q, '{') && (p == from || strchr(";{}", w->w[p - 1].k))) { i = q; continue; }
      }
      int a = i, b = i + 1 + two;
      bool sets = sign(w, b, '=') && w->w[b - 1].to == w->w[b].from && !pair(w, b, "==");
      b += sets;
      while (a > from) {
        if (strchr(")]", w->w[a - 1].k)) { int deep = 0, o = a - 1; for (; o >= from; o--) { if (strchr(")]}", w->w[o].k)) deep++; if (strchr("([{", w->w[o].k) && !--deep) break; } if (o < from) break; a = o; continue; }
        if (!strchr("a0.\"'+-*/%", w->w[a - 1].k) || same_word(w, a - 1, "return") || same_word(w, a - 1, "in") || same_word(w, a - 1, "else")) break;
        a--;
      }
      if (shift && a > from + 1 && strchr("<>", w->w[a - 1].k) && w->w[a - 2].k == w->w[a - 1].k) continue; /* a>>1<<2: the left one first */
      int right = b;
      if (sets) b = find_sign(w, b, end, ';');
      else for (b += k > 3 && sign(w, b, '!') && !sign(w, b + 1, '='); b < end && (strchr("a0.\"'([", w->w[b].k) || (strchr("+-*/%", w->w[b].k))) && !same_word(w, b, "for") && !same_word(w, b, "if"); b++) if (strchr("([", w->w[b].k)) b = closing(w, b, end);
      if (b > end || (b == end && sets) || b == right || a == i || (sets && a > from && !strchr(";{}", w->w[a - 1].k)) || (sign(w, b, '{') && (a == from || strchr(";{}", w->w[a - 1].k)))) continue;
      cut_words(w, a, b, fmt(sets ? "%s=bits.%s(%s,%s)" : "%.0sbits.%s(%s,%s)", part(w, a, i), order[k][1], bare_(w, a, i), bare_(w, right, b)));
      done = true;
      i = b - 1;
    }
    if (done) return true;
  }
  return false;
}
static bool built_text(Words *w, int from, int end) { /* sb=new StringBuilder();sb.Append(x);: sb="";sb=$"{sb}{x}"; where nothing else is done with it */
  for (int i = from; i < end; i++) {
    if (!same_word(w, i, "new") || !same_word(w, i + 1, "StringBuilder") || !sign(w, i + 2, '(') || !sign(w, i - 1, '=') || !sign(w, i - 2, 'a')) continue;
    int c = closing(w, i + 2, end), begin = i - 2;
    char *name = word_at(w, i - 2);
    if (c >= end || !sign(w, c + 1, ';') || (c > i + 3 && !(sign(w, i + 3, '"') && c == i + 4))) continue;
    if (begin > from && (same_word(w, begin - 1, "StringBuilder") || same_word(w, begin - 1, "var"))) begin--;
    if (begin > from && !strchr(";{}", w->w[begin - 1].k)) continue;
    int was = nhabits;
    bool clear = true;
    cut_words(w, begin, c + 1, fmt("%s=%s", name, c > i + 3 ? word_at(w, i + 3) : "\"\""));
    for (int k = from; k < end && clear; k++) {
      if (!same_word(w, k, name) || sign(w, k - 1, '.') || k == i - 2) continue;
      static const char *const adds[] = {"Append", "append", 0}, *const lines_[] = {"AppendLine", "append_line", 0}, *const reads[] = {"ToString", "toString", "to_string", "Length", "length", 0}, *const ends_[] = {"Clear", "clear", 0};
      if (sign(w, k + 1, ')') && sign(w, k - 1, '(') && (same_word(w, k - 2, "Write") || same_word(w, k - 2, "WriteLine"))) continue; /* Console.Write(sb) */
      if (!sign(w, k + 1, '.')) { clear = false; break; }
      if (in_words(w, k + 2, reads)) { int e = k + 3; clear = !(sign(w, e, '=') && !pair(w, e, "==")) && !pair(w, e, "--") && !pair(w, e, "-="); continue; }
      if (k > from && !strchr(";{}", w->w[k - 1].k)) { clear = false; break; }
      Buf b = {0};
      put(&b, "");
      int e = k + 1;
      while (clear && sign(w, e, '.')) {
        int o = e + 2, z = sign(w, o, '(') ? closing(w, o, end) : end, times = z < end ? find_sign(w, o + 1, z, ',') : z;
        if (z < end && times < z && in_words(w, e + 1, adds) && value_end(w, o + 1, times) == times && find_sign(w, times + 1, z, ',') >= z) { put(&b, fmt(value_end(w, times + 1, z) == z ? "%s=$\"{%s}{new string(%s,%s)}\";" : "%s=$\"{%s}{new string(%s,(%s))}\";", name, name, part(w, o + 1, times), part(w, times + 1, z))); e = z + 1; continue; } /* sb.Append(c,3) */
        bool line = in_words(w, e + 1, lines_);
        if (same_word(w, e + 1, "Insert") && z < end && sign(w, o + 1, '0') && same_word(w, o + 1, "0") && sign(w, o + 2, ',') && find_sign(w, o + 3, z, ',') >= z && value_end(w, o + 3, z) == z) { put(&b, fmt("%s=$\"{%s}{%s}\";", name, part(w, o + 3, z), name)); e = z + 1; continue; }
        if (z >= end || !(line || in_words(w, e + 1, adds) || (in_words(w, e + 1, ends_) && z == o + 1)) || find_sign(w, o + 1, z, ',') < z || (z == o + 1 && !line && !in_words(w, e + 1, ends_))) { clear = false; break; }
        if (in_words(w, e + 1, ends_)) put(&b, fmt("%s=\"\";", name));
        else if (z > o + 1) put(&b, z == o + 2 && sign(w, o + 1, '"') ? fmt("%s+=%s;", name, word_at(w, o + 1)) : fmt("%s=$\"{%s}{%s}\";", name, name, find_question(w, o + 1, z) < z && !sign(w, o + 1, '(') ? fmt("(%s)", part(w, o + 1, z)) : part(w, o + 1, z)));
        if (line) put(&b, fmt("%s+=\"\\n\";", name));
        e = z + 1;
      }
      if (!clear || !sign(w, e, ';')) { clear = false; break; }
      cut_words(w, k, e + 1, b.p);
      k = e;
    }
    if (clear) return true;
    nhabits = was;
  }
  return false;
}
static bool is_field(Words *w, Piece *p, const char *name) { /* of the struct p, or of what it is a copy of */
  static int deep;
  for (int i = first_inside(w, p); i < p->b - 1;) { Piece in = piece_at(w, i, p->b - 1, false); if ((in.k == 'v' || in.k == 'c') && in.name >= 0 && (same_word(w, in.name, name) || eq(small_name(word_at(w, in.name)), small_name(name)))) return true; i = in.b > i ? in.b : i + 1; }
  int k = p->name + 1;
  bool hit = false;
  if (deep > 20 || p->k != 's' || !(sign(w, k, ':') || same_word(w, k, "from") || same_word(w, k, "extends"))) return false;
  deep++;
  for (k++; k < p->open && !hit; k++) if (sign(w, k, 'a')) { /* class Dog:Animal: the fields of Animal */
    for (int i = 0; i + 2 < w->n && !hit; i++) if ((same_word(w, i, "class") || same_word(w, i, "struct")) && same_word(w, i + 1, word_at(w, k)) && i + 1 != p->name) { Piece of = piece_at(w, i, w->n, true); hit = of.k == 's' && is_field(w, &of, name); }
    for (int f = 0; f < nfiles && !hit; f++) if (!files[f]->lib && eq(files[f]->base, word_at(w, k))) { Words x = words_of(fmt("%s", files[f]->text)); Piece of = piece_at(&x, 0, x.n, true); hit = of.k == 's' && is_field(&x, &of, name); }
  }
  deep--;
  return hit;
}
static bool declared(Words *w, int a, int b, const char *name);
static char *field_anew(Words *w, char *body, char *x);
static Words *around_w, *text_in;
static bool made_empty(Words *w, const char *name) { /* class Bag{Bag(){...}} is here, or make_bag() is there already: new Bag() has to call it */
  static const char *const before[] = {"public", "private", "protected", "internal", 0};
  if (around_w || text_in) w = around_w ? around_w : text_in; /* $"{new Bag().Size}" */
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, name) && sign(w, i + 1, '(') && sign(w, i + 2, ')') && sign(w, i + 3, '{') && (strchr("{};", w->w[i - 1].k) || in_words(w, i - 1, before))) return true;
  char *made = fmt("make_%s", small_name(name));
  for (int i = 0; i < nfiles; i++) if (eq(files[i]->base, made) && strstr(files[i]->text, fmt("%s()", made))) return true;
  for (int i = 1; i + 3 < w->n; i++) if (same_word(w, i, made) && sign(w, i + 1, '(') && sign(w, i + 2, ')') && sign(w, i + 3, '{')) return true;
  return false;
}
static bool sets_up(Words *w, Piece *p, int a, int found, int c, int o) { /* a constructor that does more than to set fields: Bag make_bag(int n){made=Bag();made.set_up(n);return made;} */
  Buf given = {0};
  put(&given, "");
  if (!sign(w, o, '{')) return false;
  for (int i = p->open + 1; i < p->b; i++) if (same_word(w, i, "set_up")) return false;
  for (int i = found + 2; i < c; i++) {
    if (sign(w, i, '=')) return false;
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, c); continue; }
    if (sign(w, i, 'a') && strchr(",)", w->w[i + 1].k)) put(&given, fmt("%s%s", given.n ? "," : "", word_at(w, i)));
  }
  char *name = word_at(w, p->name);
  int e = closing(w, o, p->b);
  char *body = part(w, o, e + 1);
  for (int i = o + 1; i < e; i++) { /* items=new List<int>();items.Add(n);: a field, unless a variable or a value given has its name */
    bool known = false;
    if (!sign(w, i, 'a') || !strchr("{};", w->w[i - 1].k) || !strchr("=+-*/[.", w->w[i + 1].k) || !is_field(w, p, word_at(w, i)) || declared(w, found + 1, e, word_at(w, i))) continue;
    for (int k = found + 2; k < c; k++) known |= same_word(w, k, word_at(w, i)) && strchr(",)", w->w[k + 1].k);
    for (int k = o + 1; k < i; k++) known |= same_word(w, k, word_at(w, i)) && strchr("{};", w->w[k - 1].k);
    if (!known) body = field_anew(w, body, word_at(w, i));
  }
  cut_words(w, a, found + 1, "void set_up");
  cut_words(w, o, e + 1, body);
  Habit made = {w->w[p->b - 1].to, w->w[p->b - 1].to, fmt("\n%s make_%s(%s){made=%s();made.set_up(%s);return made;}\n", name, small_name(name), part(w, found + 2, c), name, given.p)};
  ADD(habits_, nhabits, made);
  return true;
}
static char *field_name(const char *s) { return isupper((unsigned char)*s) ? small_name(s) : fmt("%s", s); } /* Name is name, and firstName stays */
static bool constructor(Words *w, Piece *p) { /* struct Item{string name;Item(string name){this.name=name;}}: Item make_item(string name){return Item(name:name);} */
  static const char *const extra[] = {"public", "private", "protected", "internal", 0};
  if (p->k != 's' || p->open < 0 || p->name != p->path) return false;
  char *name = word_at(w, p->name);
  int found = -1;
  for (int i = p->open + 1; i < p->b - 1; i++) {
    if (same_word(w, i, name) && sign(w, i + 1, '(') && (strchr("{};", w->w[i - 1].k) || in_words(w, i - 1, extra))) { if (found >= 0) return false; found = i; }
    if (strchr("([{", w->w[i].k)) i = closing(w, i, p->b - 1);
  }
  if (found < 0) return false;
  int c = closing(w, found + 1, p->b), o = c + 1, e = sign(w, o, '{') ? closing(w, o, p->b) : p->b, a = found;
  if (e >= p->b - 1) return false;
  while (in_words(w, a - 1, extra)) a--;
  Buf b = {0};
  put(&b, "");
  for (int i = o + 1; i < e;) {
    int s = find_sign(w, i, e, ';'), k = i + 2 * (same_word(w, i, "this") && sign(w, i + 1, '.'));
    if (s >= e || !sign(w, k, 'a') || !sign(w, k + 1, '=') || pair(w, k + 1, "==") || !is_field(w, p, word_at(w, k))) return sets_up(w, p, a, found, c, o);
    for (int j = k + 2; j < s; j++) {
      if (same_word(w, j, "this") || pair(w, j, "=>")) return sets_up(w, p, a, found, c, o);
      if (!sign(w, j, 'a') || sign(w, j - 1, '.') || !is_field(w, p, word_at(w, j))) continue;
      bool given = false;
      for (int m = found + 2; m < c; m++) given |= same_word(w, m, word_at(w, j)) && strchr(",)=", w->w[m + 1].k);
      if (!given) return sets_up(w, p, a, found, c, o); /* what another field has by now */
    }
    put(&b, fmt("%s%s:%s", b.n ? "," : "", field_name(word_at(w, k)), part(w, k + 2, s)));
    i = s + 1;
  }
  for (int i = first_inside(w, p); i < p->b - 1;) { /* int stock=0; */
    Piece in = piece_at(w, i, p->b - 1, false);
    i = in.b > i ? in.b : i + 1;
    if (in.k != 'c' || in.name < 0 || !sign(w, in.name + 1, '=') || pair(w, in.name + 1, "=>")) continue;
    for (int k = in.a; k < in.name; k++) if (same_word(w, k, "const") || same_word(w, k, "static")) in.k = '?';
    if (in.k != 'c' || is_upper(word_at(w, in.name))) continue;
    char *field = field_name(word_at(w, in.name));
    if (!strstr(fmt(",%s", b.p), fmt(",%s:", field))) put(&b, fmt("%s%s:%s", b.n ? "," : "", field, part(w, in.name + 2, in.b - 1)));
    cut_words(w, in.name + 1, in.b - 1, "");
  }
  cut_words(w, a, e + 1, "");
  Habit made = {w->w[p->b - 1].to, w->w[p->b - 1].to, fmt("\n%s make_%s(%s){return %s(%s);}\n", name, small_name(name), part(w, found + 2, c), name, b.p)};
  ADD(habits_, nhabits, made);
  return true;
}
static char *type_of_words(Words *w, int *at, int end) { /* List<double>: float[] */
  static const char *const lists[] = {"List", "IList", "IEnumerable", "ICollection", "IReadOnlyList", "IReadOnlyCollection", "ArrayList", "Queue", "Stack", "LinkedList", "Vec", "Array", 0}, *const maps[] = {"Dictionary", "IDictionary", "HashMap", "IReadOnlyDictionary", 0}, *const sets_[] = {"HashSet", "ISet", 0};
  int i = *at;
  if (!sign(w, i, 'a')) return 0;
  bool list = in_words(w, i, lists) && sign(w, i + 1, '<'), more = sign(w, i + 1, '<');
  char *name = in_words(w, i, maps) ? "Map" : in_words(w, i, sets_) ? "Set" : same_word(w, i, "String") ? "string" : same_word(w, i, "Boolean") || same_word(w, i, "boolean") ? "bool" : same_word(w, i, "double") ? "float" : same_word(w, i, "long") ? "int" : small_word(w, i) ? small_word(w, i) : word_at(w, i);
  Buf b = {0};
  if (!more) { int e = path_end(w, i); put(&b, e > i ? part(w, i, e + 1) : name); i = e + 1; }
  else {
    i += 2;
    if (!list) put(&b, fmt("%s<", name));
    for (;;) {
      char *in = type_of_words(w, &i, end);
      if (!in) return 0;
      put(&b, in);
      if (!sign(w, i, ',')) break;
      if (list) return 0;
      put(&b, ",");
      i++;
    }
    if (!sign(w, i++, '>')) return 0;
    put(&b, list ? "[]" : ">");
  }
  for (; i + 1 < end && sign(w, i, '['); i += 2) { if (sign(w, i + 1, ',') && sign(w, i + 2, ']')) { put(&b, "[][]"); i++; } else if (sign(w, i + 1, ']')) put(&b, "[]"); else break; }
  *at = i;
  return b.p;
}
static bool with_null(Words *w, int from, int end) { /* a??b: (a!=null?a:b). a?.b: (a!=null?a.b:null). a?.b==c: (a!=null&&a.b==c) */
  for (int i = from; i < end; i++) {
    if (!sign(w, i, 'a') || sign(w, i - 1, '.') || (i > from && sign(w, i - 1, '?'))) continue;
    Buf asks = {0}, path = {0};
    int e = i;
    put(&asks, "");
    put(&path, word_at(w, i));
    for (;;) {
      if (sign(w, e + 1, '.') && !pair(w, e + 1, "..") && sign(w, e + 2, 'a')) { put(&path, fmt(".%s", word_at(w, e + 2))); e += 2; }
      else if (pair(w, e + 1, "?.") && sign(w, e + 3, 'a')) { put(&asks, fmt("%s%s!=null", asks.n ? "&&" : "", path.p)); put(&path, fmt(".%s", word_at(w, e + 3))); e += 3; }
      else break;
    }
    if (!asks.n && same_word(w, e, "get") && sign(w, e + 1, '(')) { /* counts[k]=(counts.get(k)??0)+1; to ask a Map twice changes nothing */
      int c = closing(w, e + 1, end);
      if (c < end && pair(w, c + 1, "??") && (plain_path(w, e + 2, c) || (c == e + 3 && !sign(w, e + 2, '$')))) { path = (Buf){0}; put(&path, part(w, i, c + 1)); e = c; }
    }
    bool other = pair(w, e + 1, "??") && !sign(w, e + 3, '=');
    if (e + 1 >= end && !asks.n) return false;
    if (sign(w, e + 1, '(') && asks.n) { /* a?.go(); */
      int c = closing(w, e + 1, end);
      if (c < end && sign(w, c + 1, ';') && (i == from || strchr(";{}", w->w[i - 1].k))) { cut_words(w, i, c + 2, fmt("if(%s){%s%s;}", asks.p, path.p, part(w, e + 1, c + 1))); return true; }
      if (c < end && !(sign(w, c + 1, '.') && !pair(w, c + 1, "..")) && !sign(w, c + 1, '[') && !pair(w, c + 1, "?.")) { cut_words(w, i, c + 1, fmt("(%s?%s%s:null)", asks.p, path.p, part(w, e + 1, c + 1))); return true; } /* a?.text() */
      continue;
    }
    if (sign(w, e + 1, '(') || sign(w, e + 1, '[') || (!asks.n && !other)) { i = e; continue; }
    if (other) {
      int v = e + 3, z = v;
      if (sign(w, i - 1, '=') && !pair(w, i - 2, "==")) continue; /* x=a??b; is put right elsewhere */
      if (sign(w, z, '-')) z++;
      int stop = value_end(w, z, end);
      if (stop == z || pair(w, stop, "??") || pair(w, stop, "?.") || same_word(w, v, "throw") || (stop < end && strchr("+-*/%", w->w[stop].k))) continue;
      cut_words(w, i, stop, fmt("(%s%s%s!=null?%s:%s)", asks.p, asks.n ? "&&" : "", path.p, path.p, part(w, v, stop)));
      return true;
    }
    if (pair(w, e + 1, "==") || pair(w, e + 1, "!=")) {
      bool is_null = same_word(w, e + 3, "null"), equal = sign(w, e + 1, '=');
      int stop = value_end(w, e + 3, end);
      if (is_null) { cut_words(w, i, e + 4, equal ? fmt("!(%s&&%s!=null)", asks.p, path.p) : fmt("(%s&&%s!=null)", asks.p, path.p)); return true; }
      bool never_null = w->w[e + 3 < end ? e + 3 : e].k != 'a' || same_word(w, e + 3, "true") || same_word(w, e + 3, "false") || (isupper((unsigned char)*word_at(w, e + 3)) && stop == e + 6); /* "x"  3  true  Kind.Last */
      if (stop > e + 3 && never_null) { cut_words(w, i, stop, fmt(equal ? "(%s&&%s==%s)" : "!(%s&&%s==%s)", asks.p, path.p, part(w, e + 3, stop))); return true; }
      continue;
    }
    if (sign(w, e + 1, '>') || sign(w, e + 1, '<')) { /* a?.n>3 is false where there is no a */
      int r = e + 2 + sign(w, e + 2, '='), stop = value_end(w, r + sign(w, r, '-'), end);
      if (stop <= r || pair(w, stop, "??") || pair(w, stop, "?.") || (stop < end && strchr("+-*/%<>", w->w[stop].k))) continue;
      cut_words(w, i, stop, fmt("(%s&&%s%s)", asks.p, path.p, part(w, e + 1, stop)));
      return true;
    }
    cut_words(w, i, e + 1, fmt("(%s?%s:null)", asks.p, path.p));
    return true;
  }
  return false;
}
static int statement_end(Words *w, int i, int end) { /* behind the statement that begins at i, with its else */
  if (sign(w, i, '{')) return closing(w, i, end) + 1;
  bool if_ = same_word(w, i, "if");
  if ((if_ || same_word(w, i, "for") || same_word(w, i, "foreach") || same_word(w, i, "while")) && sign(w, i + 1, '(')) {
    int e = statement_end(w, closing(w, i + 1, end) + 1, end);
    return if_ && e < end && same_word(w, e, "else") ? statement_end(w, e + 1, end) : e;
  }
  return i < end ? find_sign(w, i, end, ';') + 1 : end + 1;
}
static char *tried_out(Words *w, int a, int end, int *close, char **name) { /* m.TryGetValue(k,out var v)  int.TryParse(s,out int n), at a: m.get(k)  s.trim().parse_int(). 0: something else */
  if (!sign(w, a, 'a')) return 0;
  int e = path_end(w, a), c = sign(w, e + 1, '(') ? closing(w, e + 1, end) : end;
  bool map = same_word(w, e, "TryGetValue"), parse = same_word(w, e, "TryParse") && e == a + 2, whole = parse && (same_word(w, a, "int") || same_word(w, a, "long")), real_ = parse && same_word(w, a, "double");
  int k = c < end ? find_sign(w, e + 2, c, ',') : end, o = k;
  if (c >= end || !(map || whole || real_) || k >= c || !sign(w, c - 1, 'a')) return 0;
  while (parse && o < c && (same_word(w, o + 1, "NumberStyles") || same_word(w, o + 1, "CultureInfo") || same_word(w, o + 1, "null"))) o = find_sign(w, o + 1, c, ',');
  if (o >= c || !same_word(w, o + 1, "out")) return 0;
  char *key = part(w, e + 2, k);
  *close = c;
  *name = word_at(w, c - 1);
  return map ? fmt("%s.get(%s)", part(w, a, e - 1), key) : fmt("%s.trim().parse_%s()", value_end(w, e + 2, k) == k ? key : fmt("(%s)", key), whole ? "int" : "float");
}
static bool gives_out(Words *w, int from, int end) { /* if(m.TryGetValue(k,out int v)){...}: v=m.get(k);if(v!=null){...} */
  for (int i = from; i < end; i++) {
    if (sign(w, i, 'a') && (i == from || strchr(";{}", w->w[i - 1].k)) && same_word(w, path_end(w, i), "TryGetValue") && sign(w, path_end(w, i) + 1, '(')) { /* m.TryGetValue(k,out int v); */
      int e = path_end(w, i), c = closing(w, e + 1, end), k = c < end ? find_sign(w, e + 2, c, ',') : end, at = k + 2;
      if (k < c && same_word(w, k + 1, "out") && sign(w, c - 1, 'a') && sign(w, c + 1, ';') && !same_word(w, k + 2, "var") && k + 2 < c - 1) {
        char *type = type_of_words(w, &at, c), *name = word_at(w, c - 1);
        const char *zero = !type ? 0 : eq(type, "int") ? "0" : eq(type, "float") ? "0.0" : eq(type, "bool") ? "false" : "";
        if (type && at == c - 1) { cut_words(w, i, c + 2, fmt(*zero ? "%s=%s.get(%s);if(%s==null){%s=%s;}" : "%s=%s.get(%s);", name, part(w, i, e - 1), part(w, e + 2, k), name, name, zero)); return true; }
      }
    }
    bool begins = i == from || strchr(";{}", w->w[i - 1].k);
    if (begins && sign(w, i, 'a')) { /* int.TryParse(s,out n);  bool ok=int.TryParse(s,out int n); */
      int t = i + (sign(w, i + 1, 'a') && (same_word(w, i, "bool") || same_word(w, i, "var"))), at = sign(w, t + 1, '=') && !pair(w, t + 1, "==") ? t + 2 : i, c;
      char *name, *value = tried_out(w, at, end, &c, &name);
      if (value && sign(w, c + 1, ';') && strstr(value, ".trim().parse_")) {
        const char *zero = strstr(value, "parse_int()") ? "0" : "0.0";
        cut_words(w, i, c + 2, at == i ? fmt("%s=%s??%s;", name, value, zero) : fmt("%s=%s;%s=%s!=null;%s=%s??%s;", name, value, word_at(w, t), name, name, name, zero));
        return true;
      }
    }
    bool other = same_word(w, i, "if") && same_word(w, i - 1, "else") && i > from;
    if (!same_word(w, i, "if") || !sign(w, i + 1, '(') || !(begins || other)) continue;
    int c = closing(w, i + 1, end), first = i + 2, z;
    if (c >= end) continue;
    for (int k = first; k < c; k++) { /* if(a||!int.TryParse(s,out int n)||n>5): n=a?null:s.parse_int();if(n==null||n>5) */
      if (k == first || pair(w, k - 2, "||") || pair(w, k - 2, "&&")) {
        bool not_ = sign(w, k, '!'), either = false, both = false, asks = false;
        char *name, *value = tried_out(w, k + not_, c, &z, &name);
        if (value) {
          for (int m = first; m < c; m++) {
            if (strchr("([{", w->w[m].k)) { m = closing(w, m, c); continue; }
            either |= pair(w, m, "||");
            both |= pair(w, m, "&&") && m > first && (m == z + 1 || m + 2 == k);
            asks |= sign(w, m, '?');
          }
          if (asks || (not_ ? both : either)) break;
          if (other) { /* else if(int.TryParse(s,out int n))...: else{if(...)...} */
            int stop = statement_end(w, i, end);
            if (stop > end) break;
            cut_words(w, i, stop, fmt("{%s}", part(w, i, stop)));
            return true;
          }
          const char *zero = !strstr(value, ".trim().parse_") ? 0 : strstr(value, "parse_int()") ? "0" : "0.0";
          int body = c + 1, stop = statement_end(w, body, end); /* what failed is 0 there, when somebody reads it */
          if (!not_ && stop < end && same_word(w, stop, "else")) { body = stop + 1; stop = statement_end(w, body, end); } else if (!not_) zero = 0;
          if (zero && stop <= end && word_in(w, body, stop, name)) { bool block_ = sign(w, body, '{'); cut_words(w, body, stop, fmt(block_ ? "{%s=%s??%s;%s" : "{%s=%s??%s;%s}", name, name, zero, part(w, body + block_, stop))); }
          char *before = k > first ? bare_(w, first, k - 2) : "";
          cut_words(w, i, z + 1, k == first ? fmt("%s=%s;if(%s%s=null", name, value, name, not_ ? "=" : "!") : not_ ? fmt("if(%s){%s=null;}else{%s=%s;}if(%s==null", before, name, name, value, name) : fmt("if(%s){%s=%s;}else{%s=null;}if(%s!=null", before, name, value, name, name));
          return true;
        }
      }
      if (strchr("([{", w->w[k].k)) k = closing(w, k, c);
    }
  }
  return false;
}
static bool filled_map(Words *w, int from, int end) { /* m=new Dictionary<string,int>{["a"]=1,{"b",2}}; string kind; */
  for (int i = from; i < end; i++) {
    if (i > from && !strchr(";{}", w->w[i - 1].k)) continue;
    static const char *const no_type[] = {"return", "destroy", "else", "spawn", "try", "case", "in", "new", "throw", "yield", "await", "delete", "goto", "import", "using", 0};
    int t = in_words(w, i, no_type) ? i : type_end(w, i, end), several = t > i && sign(w, t, 'a') ? find_sign(w, t, end, ';') : end, comma = several < end ? find_sign(w, t, several, ',') : end;
    if (several < end && comma < several && (comma == t + 1 || (sign(w, t + 1, '=') && !pair(w, t + 1, "==")))) { /* int a=1,b,c=2; */
      Buf b = {0};
      put(&b, "");
      bool clear = true;
      for (int k = t; k < several;) {
        int e = find_sign(w, k, several, ',');
        if (sign(w, k, 'a') && sign(w, k + 1, '=') && k + 2 < e) put(&b, fmt("%s %s;", part(w, i, t), part(w, k, e)));
        else clear &= sign(w, k, 'a') && e == k + 1;
        k = e + 1;
      }
      if (clear) { cut_words(w, i, several + 1, b.p); return true; }
    }
    int n = t > i && sign(w, t, 'a') ? t : (same_word(w, i, "var") || same_word(w, i, "let") || same_word(w, i, "const")) ? i + 1 : i;
    if (t > i && n == t && sign(w, n + 1, ';') && !same_word(w, i, "return") && !same_word(w, i, "destroy")) { cut_words(w, i, n + 2, ""); return true; } /* every way gives it a value before it is read, or the check says so */
    if (sign(w, n, 'a') && sign(w, n + 1, '=') && sign(w, n + 2, '{') && (sign(w, n + 3, '}') || ((sign(w, n + 3, '"') || sign(w, n + 3, '0') || sign(w, n + 3, '\'') || (t > i && same_word(w, i, "Map") && sign(w, n + 3, 'a'))) && sign(w, n + 4, ':'))) && closing(w, n + 2, end) < end) { /* m={"a":1,"b":2}; m={}; */
      int c = closing(w, n + 2, end);
      Buf b = {0};
      put(&b, fmt("%s=Map();", word_at(w, n)));
      bool clear = true;
      for (int k = n + 3; k < c;) {
        int e = find_sign(w, k, c, ','), m = find_sign(w, k, e, ':');
        clear &= m < e - 1 || e == k;
        if (m < e - 1) put(&b, fmt("%s.put(%s,%s);", word_at(w, n), part(w, k, m), part(w, m + 1, e)));
        k = e + 1;
      }
      if (clear) { cut_words(w, i, c + 1 + sign(w, c + 1, ';'), b.p); return true; }
    }
    if (!sign(w, n, 'a') || !sign(w, n + 1, '=') || pair(w, n + 1, "==") || !same_word(w, n + 2, "new")) continue;
    bool map = same_word(w, n + 3, "Dictionary") || same_word(w, n + 3, "Map") || same_word(w, n + 3, "SortedDictionary"), set = same_word(w, n + 3, "HashSet") || same_word(w, n + 3, "Set");
    int o = n + 4;
    if ((!map && !set) || same_word(w, n + 3, "SortedDictionary")) continue;
    while (o < end && !strchr("({;", w->w[o].k)) o++;
    char *name = word_at(w, n);
    if (set && sign(w, o, '(') && closing(w, o, end) > o + 1 && sign(w, closing(w, o, end) + 1, ';')) { int c = closing(w, o, end); cut_words(w, i, c + 2, fmt("%s=Set();for(it in %s){%s.add(it);}", name, part(w, o + 1, c), name)); return true; }
    if (sign(w, o, '(') && sign(w, o + 1, ')')) o += 2;
    int c = closing(w, o, end);
    if (!sign(w, o, '{') || c >= end || !sign(w, c + 1, ';')) continue;
    Buf b = {0};
    put(&b, fmt("%s=%s();", name, map ? "Map" : "Set"));
    bool clear = true;
    for (int k = o + 1; k < c;) {
      int e = find_sign(w, k, c, ',');
      if (set) put(&b, fmt("%s.add(%s);", name, part(w, k, e)));
      else if (sign(w, k, '{') && closing(w, k, c) == e - 1) { int m = find_sign(w, k + 1, e - 1, ','); clear &= m < e - 1; put(&b, fmt("%s.put(%s,%s);", name, part(w, k + 1, m), part(w, m + 1, e - 1))); }
      else if (sign(w, k, '[') && sign(w, closing(w, k, c) + 1, '=')) { int m = closing(w, k, c); put(&b, fmt("%s.put(%s,%s);", name, part(w, k + 1, m), part(w, m + 2, e))); }
      else clear = false;
      k = e + 1;
    }
    if (!clear) continue;
    cut_words(w, i, c + 2, b.p);
    return true;
  }
  return false;
}
static bool is_variable(Words *w, int i) { char *x = word_at(w, i); for (int k = 0; k < w->n; k++) if (same_word(w, k, x) && !sign(w, k + 1, '(')) return true; return false; } /* sum=0; */
static Words *text_in; /* what stands around the { } of a text that is looked at now */
static bool own_function(Words *w, const char *name) { /* does this program have a function Match? then x.Match(y) is that */
  Words *around = text_in;
  text_in = 0;
  bool there = around && own_function(around, name);
  text_in = around;
  if (there) return true;
  for (int f = -1; f < nfiles; f++) {
    if (f >= 0 && !strstr(files[f]->text, name)) continue;
    Words x = f < 0 ? *w : words_of(fmt("%s", files[f]->text));
    for (int i = 1; i < x.n; i++) if (same_word(&x, i, name) && sign(&x, i + 1, '(')) {
      int a = i, c = closing(&x, i + 1, x.n) + 1;
      while (a > 1 && sign(&x, a - 1, '.') && sign(&x, a - 2, 'a')) a -= 2;
      if (a > 0 && strchr("a>]?", x.w[a - 1].k) && !pair(&x, a - 2, "=>") && !same_word(&x, a - 1, "return") && !same_word(&x, a - 1, "in") && !same_word(&x, a - 1, "else") && !same_word(&x, a - 1, "new") && (sign(&x, c, '{') || sign(&x, c, ';') || pair(&x, c, "=>"))) return true;
    }
  }
  return false;
}
static bool made_as(Words *w, const char *of, const char *const *maps);
static Words *around_w;
static bool given_map(Words *w, const char *of);
static bool a_map_here(Words *w, const char *of) {
  static const char *const maps[] = {"Map", "Dictionary", "SortedDictionary", "IDictionary", "HashMap", 0};
  size_t n = strlen(of);
  if (n > 4 && !strcmp(of + n - 4, ".All") && (strstr(w->s, "NoCaseMap") || (around_w && strstr(around_w->s, "NoCaseMap")))) return true; /* what no_case_tables made */
  return made_as(w, of, maps) || (around_w && made_as(around_w, of, maps)) || given_map(w, of);
}
static bool made_as(Words *w, const char *of, const char *const *maps) { /* groups=Map(); var counts=new Dictionary<string,int>(); Dictionary<string,int> counts: what goes over it is a pair for sure */
  const char *name = strrchr(of, '.');
  name = name ? name + 1 : of;
  for (Words *x = w; x; x = x == w && text_in != w ? text_in : 0) for (int i = 1; i + 2 < x->n; i++) if (same_word(x, i, name)) {
    int k = i + 2 + same_word(x, i + 2, "new"), deep = 1, o = i - 2;
    if (sign(x, i + 1, '=') && in_words(x, k, maps)) return true;
    if (!sign(x, i - 1, '>')) continue;
    for (; o > 0 && deep; o--) deep += sign(x, o, '>') ? 1 : sign(x, o, '<') ? -1 : 0;
    if (!deep && in_words(x, o, maps)) return true;
  }
  return false;
}
static Words *around_w;
static bool own_field(Words *w, const char *name) { /* does a struct of this program have a field Value? then x.Value is that, and x is no pair */
  static const char *const holds[] = {"class", "struct", "record", "interface", 0};
  char *small_ = small_name(name);
  Words *outer = around_w ? around_w : text_in;
  for (int f = outer && outer != w ? -2 : -1; f < nfiles; f++) {
    if (f >= 0 && !strstr(files[f]->text, name) && !strstr(files[f]->text, small_)) continue;
    Words x = f < -1 ? *outer : f < 0 ? *w : words_of(fmt("%s", files[f]->text));
    bool in[64] = {0};
    int deep = 0;
    for (int i = 0; i < x.n; i++) {
      if (sign(&x, i, '{')) { bool is = false; for (int k = i - 1; k >= 0 && !strchr(";{}", x.w[k].k); k--) is |= in_words(&x, k, holds); if (deep < 63) in[++deep] = is; continue; }
      if (sign(&x, i, '}')) { deep -= deep > 0; continue; }
      if (in_words(&x, i, holds) && sign(&x, i + 2, '(')) { int c = closing(&x, i + 2, x.n); for (int k = i + 3; k < c; k++) if ((same_word(&x, k, name) || same_word(&x, k, small_)) && strchr(",)", k + 1 < x.n ? x.w[k + 1].k : ';')) return true; i = c; continue; }
      if (deep && in[deep] && (same_word(&x, i, name) || same_word(&x, i, small_)) && strchr("a>]?", i ? x.w[i - 1].k : ';') && strchr(";={", i + 1 < x.n ? x.w[i + 1].k : ' ')) return true;
    }
  }
  return false;
}
static bool a_list_here(Words *w, const char *of, int before) { /* foreach(var x in xs){x.Value} where List<int> xs is what stands nearest in front of it: x is a number that can be null, and no pair */
  static const char *const lists[] = {"List", "IList", "HashSet", "ISet", "Queue", "Stack", "LinkedList", "IEnumerable", "ICollection", "IReadOnlyList", "IReadOnlyCollection", 0}, *const maps[] = {"Map", "Dictionary", "SortedDictionary", "IDictionary", "IReadOnlyDictionary", "HashMap", 0};
  const char *name = strrchr(of, '.');
  name = name ? name + 1 : of;
  for (Words *x = w; x; x = x == w && text_in != w ? text_in : 0) for (int i = x == w ? before - 1 : x->n - 3; i > 0; i--) if (same_word(x, i, name) && i + 2 < x->n) {
    int k = i + 2 + same_word(x, i + 2, "new"), deep = 1, o = i - 2;
    if (sign(x, i + 1, '=') && !sign(x, i + 2, '=')) {
      if (sign(x, k, '[') || in_words(x, k, lists) || (k > i + 2 && sign(x, k + 1, '['))) return true;
      if (in_words(x, k, maps)) return false;
    }
    if (sign(x, i - 1, ']') && sign(x, i - 2, '[') && sign(x, i - 3, 'a')) return true;
    if (!sign(x, i - 1, '>')) continue;
    for (; o > 0 && deep; o--) deep += sign(x, o, '>') ? 1 : sign(x, o, '<') ? -1 : 0;
    if (!deep && in_words(x, o, lists)) return true;
    if (!deep && in_words(x, o, maps)) return false;
  }
  return false;
}
static bool pairs_of(Words *w, int from, int end) { /* for(k,v in ages){...}: for(k in ages){v=ages.get(k);...}. for(var e in ages){e.Key e.Value} */
  static const char *const all[] = {"items", "entries", "iter", "Entries", 0};
  for (int i = from; i < end; i++) {
    if (!(same_word(w, i, "for") || same_word(w, i, "foreach")) || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, end), a = i + 2, in = a, open = c + 1;
    if (c >= end || !sign(w, open, '{')) continue;
    if (same_word(w, a, "var") || same_word(w, a, "let") || same_word(w, a, "const")) a++;
    else if (same_word(w, a, "KeyValuePair") && sign(w, type_end(w, a, c), 'a')) a = type_end(w, a, c);
    bool two = (sign(w, a, '(') || sign(w, a, '[')) && sign(w, a + 1, 'a') && sign(w, a + 2, ',') && sign(w, a + 3, 'a') && closing(w, a, c) == a + 4;
    int k = two ? a + 1 : a, v = k + 2;
    if (!two && !(sign(w, k, 'a') && sign(w, k + 1, ',') && sign(w, v, 'a'))) v = 0;
    in = two ? a + 5 : v ? v + 1 : a + 1;
    if (!sign(w, k, 'a') || !(same_word(w, in, "in") || same_word(w, in, "of"))) continue;
    int x = in + 1, e = c;
    char *zipped = v ? side_by_side(w, word_at(w, k), word_at(w, v), x, e) : 0, *plus = 0;
    if (zipped) { cut_words(w, i, open + 1, zipped); return true; }
    bool counted = same_word(w, x, "enumerate") && sign(w, x + 1, '(') && closing(w, x + 1, c) == c - 1;
    if (counted) {
      x += 2; e--;
      int m = find_sign(w, x, e, ',');
      if (m < e) { plus = part(w, same_word(w, m + 1, "start") && strchr(":=", w->w[m + 2].k) ? m + 3 : m + 1, e); e = m; } /* enumerate(xs,1) */
    } else if (v && sign(w, e - 1, ')')) { /* xs.enumerate()  xs.iter().enumerate()  xs.enumerate(1) */
      int o = x;
      while (o < e && !(sign(w, o, '(') && closing(w, o, e) == e - 1)) o = strchr("([", w->w[o].k) ? closing(w, o, e) + 1 : o + 1;
      if (o < e && o > x + 2 && same_word(w, o - 1, "enumerate") && sign(w, o - 2, '.')) {
        counted = true;
        if (o + 1 < e - 1) plus = part(w, o + 1, e - 1);
        e = o - 2;
        if (e - 4 > x && sign(w, e - 1, ')') && sign(w, e - 2, '(') && (same_word(w, e - 3, "iter") || same_word(w, e - 3, "into_iter"))) e -= 4;
      }
    }
    if (counted) {}
    else if (sign(w, x, 'a') && same_word(w, x, "Object") && same_word(w, x + 2, "entries") && sign(w, x + 3, '(')) { x += 4; e--; }
    else if (e - 3 > x && sign(w, e - 1, ')') && sign(w, e - 2, '(') && in_words(w, e - 3, all) && sign(w, e - 4, '.')) e -= 4;
    char *from_ = part(w, x, e), *key = word_at(w, k), *first = "";
    bool no_pair = !v && ((strstr(part(w, open, end), ".Value") && own_field(w, "Value")) || (strstr(part(w, open, end), ".Key") && own_field(w, "Key")));
    if (no_pair && !(plain_path(w, x, e) && a_map_here(w, from_))) continue;
    if (!v && plain_path(w, x, e) && a_list_here(w, from_, i)) continue;
    if (!plain_path(w, x, e)) {
      int call_ = x;
      while (call_ < e && !(sign(w, call_, '(') && closing(w, call_, e) == e - 1)) call_++;
      bool mine = false;
      for (int q = 1; q + 1 < w->n && call_ < e && call_ > x && plain_path(w, x, call_) && !mine; q++) mine = sign(w, q, 'a') && sign(w, q + 1, '(') && sign(w, q - 1, '>') && eq(small_name(word_at(w, q)), small_name(word_at(w, call_ - 1))) && a_map_here(w, word_at(w, q)); /* for(kv in shop.totals()) where Dictionary<string,int> totals() is here */
      if (!v && x < e && sign(w, x, 'a') && (mine || !calls_in(w, x, e)) && closing(w, open, end) < end && (strstr(part(w, open, closing(w, open, end)), fmt("%s.Key", word_at(w, k))) || strstr(part(w, open, closing(w, open, end)), fmt("%s.Value", word_at(w, k))))) { /* for(kv in sales[region]) */
        char *name = free_name(w, "map");
        cut_words(w, x, e, name);
        Habit before = {w->w[i].from, w->w[i].from, fmt("%s=%s;", name, from_)};
        ADD(habits_, nhabits, before);
        return true;
      }
      if (!v || x >= e) continue;
      first = fmt("%s_%s=%s;", word_at(w, v), counted ? "list" : "map", from_);
      from_ = fmt("%s_%s", word_at(w, v), counted ? "list" : "map");
    }
    if (v) {
      char *at = plus ? free_name(w, "place") : key;
      char *loop = counted ? fmt("for(%s in 0..%s.length()){%s%s=%s[%s];", at, from_, plus ? fmt("%s=%s+%s;", key, at, plus) : "", word_at(w, v), from_, at) : fmt("for(%s in %s){%s=%s.get(%s);", key, from_, word_at(w, v), from_, key);
      cut_words(w, i, open + 1, fmt("%s%s", first, loop));
      return true;
    }
    int stop = closing(w, open, end);
    if (stop >= end) continue;
    char *body = part(w, open, stop + 1), *new_ = named_anew(named_anew(body, fmt("%s.Key", key), key), fmt("%s.Value", key), fmt("%s.get(%s)", from_, key));
    if (strcmp(body, new_)) { cut_words(w, i, stop + 1, fmt("for(%s in %s)%s", key, from_, new_)); return true; }
  }
  return false;
}
static void small_habits(Words *w, int from, int end);
static int value_start(Words *w, int dot);
static bool has_signs(Words *w, int a, int b);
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
  for (int i = from; i < to; i++) put(&b, same_word(w, i, old) && !of_it(w, i) ? new_ : word_at(w, i));
  return b.p;
}
static char *key_of_two(Words *w, char *a, char *b, int from, int to) { /* (a,b)=>a.price-b.price: a.price. b.price-a.price: -b.price. 0: something else */
  static const char *const asks[] = {"CompareTo", "compareTo", "localeCompare", "cmp", "compare", "compare_to", "locale_compare", 0};
  if ((same_word(w, from, "string") || same_word(w, from, "String")) && (same_word(w, from + 2, "Compare") || same_word(w, from + 2, "CompareOrdinal")) && sign(w, from + 3, '(') && closing(w, from + 3, to) == to - 1) { /* string.Compare(a.name,b.name) */
    int z = find_sign(w, from + 4, to - 1, ','), y = z < to - 1 ? find_sign(w, z + 1, to - 1, ',') : to - 1;
    const char *lower = y < to - 1 && (strstr(part(w, y, to - 1), "IgnoreCase") || same_word(w, y + 1, "true")) ? ".lower()" : "";
    if (z >= y) return 0;
    if (!strcmp(with_name(w, from + 4, z, a, b), with_name(w, z + 1, y, "", ""))) return fmt("%s%s", part(w, from + 4, z), lower);
    if (!strcmp(with_name(w, from + 4, z, b, a), with_name(w, z + 1, y, "", ""))) return fmt("~%s%s", part(w, z + 1, y), lower);
    return 0;
  }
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
  if (two && !minus) return fmt("~%s", right); /* the other way round, and maybe no number */
  return two && minus ? fmt("-%s", plain_path(w, r, e) || (path_end(w, r) + 1 < e && closing(w, path_end(w, r) + 1, e) == e - 1) ? right : fmt("(%s)", right)) : 0;
}
static char *key_of_less(Words *w, char *a, char *b, int from, int q, int o, int to) { /* (a,b)=>a.x<b.x?-1:1  a.x>b.x?-1:a.x<b.x?1:0. a.x, or ~a.x for the other way round. 0: something else */
  int m = from, r;
  for (; m < q && !sign(w, m, '<') && !sign(w, m, '>'); m++) if (strchr("([{", w->w[m].k)) m = closing(w, m, q);
  r = m + 1 + sign(w, m + 1, '=');
  if (m == from || r >= q) return 0;
  for (int i = from; i < q; i++) if (pair(w, i, "&&") || pair(w, i, "||")) return 0;
  char *left = part(w, from, m), *right = part(w, r, q), *first_ = part(w, q + 1, o), *rest = part(w, o + 1, to);
  bool one = !strcmp(with_name(w, from, m, a, b), with_name(w, r, q, "", "")), two = !strcmp(with_name(w, from, m, b, a), with_name(w, r, q, "", ""));
  if (one == two || (strcmp(first_, "-1") && strcmp(first_, "1"))) return 0;
  bool up = (*first_ == '-') == (sign(w, m, '<') == one);
  const char *other = *first_ == '-' ? "1" : "-1";
  if (strcmp(rest, other)) {
    int q2 = find_question(w, o + 1, to), o2 = q2 < to ? find_other(w, q2, to) : to, m2 = o + 1;
    if (o2 >= to) return 0;
    for (; m2 < q2 && !sign(w, m2, '<') && !sign(w, m2, '>') && !pair(w, m2, "=="); m2++) if (strchr("([{", w->w[m2].k)) m2 = closing(w, m2, q2);
    if (m2 >= q2) return 0;
    char *left2 = part(w, o + 1, m2), *right2 = part(w, m2 + (sign(w, m2, '=') ? 2 : 1), q2);
    bool same_ = !strcmp(left, left2) && !strcmp(right, right2), turned = !strcmp(left, right2) && !strcmp(right, left2);
    if (!same_ && !turned) return 0;
    if (sign(w, m2, '=')) { if (strcmp(part(w, q2 + 1, o2), "0") || strcmp(part(w, o2 + 1, to), other)) return 0; }
    else if ((sign(w, m2, '<') == sign(w, m, '<')) == same_ || strcmp(part(w, q2 + 1, o2), other) || strcmp(part(w, o2 + 1, to), "0")) return 0;
  }
  char *key = one ? left : right;
  return up ? key : fmt("~%s", key);
}
static int keys_of_two(Words *w, char *a, char *b, int from, int to, char **keys, int n);
static int kept_key(Words *w, char *a, char *b, int from, int to, char **keys, int n) { /* int c=a.x.CompareTo(b.x);return c!=0?c:...;  or if(c!=0)return c; ... */
  int name = from + (sign(w, from, 'a') && sign(w, from + 1, 'a')), s = find_sign(w, from, to, ';'), k = s + 1;
  if (!sign(w, name, 'a') || !sign(w, name + 1, '=') || pair(w, name + 1, "==") || s >= to) return -1;
  char *c = word_at(w, name);
  n = keys_of_two(w, a, b, name + 2, s, keys, n);
  if (n < 0) return -1;
  if (same_word(w, k, "if") && sign(w, k + 1, '(') && same_word(w, k + 2, c) && pair(w, k + 3, "!=") && same_word(w, k + 5, "0") && sign(w, k + 6, ')')) {
    bool block_ = sign(w, k + 7, '{');
    int r = k + 7 + block_;
    if (!same_word(w, r, "return") || !same_word(w, r + 1, c) || !sign(w, r + 2, ';')) return -1;
    return keys_of_two(w, a, b, r + 3 + block_, to, keys, n);
  }
  if (!same_word(w, k, "return") || find_sign(w, k, to, ';') != to - 1) return -1;
  int q = k + 1;
  bool round = sign(w, q, '(');
  q += round;
  if (!same_word(w, q, c) || !(pair(w, q + 1, "!=") || pair(w, q + 1, "==")) || !same_word(w, q + 3, "0") || !sign(w, q + 4 + round, '?')) return -1;
  int first = q + 5 + round, o = find_other(w, first - 1, to);
  if (sign(w, q + 1, '!')) return o == first + 1 && same_word(w, first, c) ? keys_of_two(w, a, b, o + 1, to - 1, keys, n) : -1;
  return o + 2 == to - 1 && same_word(w, o + 1, c) ? keys_of_two(w, a, b, first, o, keys, n) : -1;
}
static int keys_of_two(Words *w, char *a, char *b, int from, int to, char **keys, int n) { /* what decides first, then the next. how many, or -1 */
  if (n >= 6) return -1;
  if (sign(w, from, '{') && closing(w, from, to) == to - 1) return keys_of_two(w, a, b, from + 1, to - 1, keys, n);
  if (n && same_word(w, from, "return") && same_word(w, from + 1, "0") && from + 3 == to) return n; /* return 0; when all is the same */
  if (same_word(w, from, "return") && find_sign(w, from, to, ';') == to - 1) return keys_of_two(w, a, b, from + 1, to - 1, keys, n);
  if (find_sign(w, from, to, ';') < to - 1 && !same_word(w, from, "if")) return kept_key(w, a, b, from, to, keys, n);
  if (same_word(w, from, "if") && sign(w, from + 1, '(')) { /* if(a.x!=b.x)return a.x-b.x; ... */
    int c = closing(w, from + 1, to), m = from + 2, was = n, s = c + 1;
    bool block_ = sign(w, s, '{');
    int e = block_ ? closing(w, s, to) + 1 : find_sign(w, s, to, ';') + 1;
    while (m < c && !pair(w, m, "!=")) m++;
    if (e >= to || m >= c || (strcmp(with_name(w, from + 2, m, a, b), with_name(w, m + 2, c, "", "")) && strcmp(with_name(w, from + 2, m, b, a), with_name(w, m + 2, c, "", "")))) return -1;
    n = keys_of_two(w, a, b, s, e, keys, n);
    if (n != was + 1) return -1;
    char *key = keys[was][0] == '-' || keys[was][0] == '~' ? keys[was] + 1 : keys[was];
    if (strcmp(key, part(w, from + 2, m)) && strcmp(key, part(w, m + 2, c))) return -1;
    return keys_of_two(w, a, b, e, to, keys, n);
  }
  for (int i = from; i < to; i++) { /* a.x-b.x||a.y-b.y */
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, to); continue; }
    if (pair(w, i, "||")) { n = keys_of_two(w, a, b, from, i, keys, n); return n < 0 ? -1 : keys_of_two(w, a, b, i + 2, to, keys, n); }
  }
  int q = find_question(w, from, to), o = q < to ? find_other(w, q, to) : to;
  char *less = o < to ? key_of_less(w, a, b, from, q, o, to) : 0;
  if (less) { keys[n] = less; return n + 1; }
  if (o < to) { /* a.x!=b.x?a.x.CompareTo(b.x):a.y.CompareTo(b.y) */
    int m = from;
    while (m < q && !pair(w, m, "!=") && !pair(w, m, "==")) m++;
    if (m >= q || strcmp(with_name(w, from, m, a, b), with_name(w, m + 2, q, "", "")) ) { if (m >= q || strcmp(with_name(w, from, m, b, a), with_name(w, m + 2, q, "", ""))) return -1; }
    bool same_ = sign(w, m, '=');
    int was = n, x = same_ ? o + 1 : q + 1, ex = same_ ? to : o, y = same_ ? q + 1 : o + 1, ey = same_ ? o : to;
    n = keys_of_two(w, a, b, x, ex, keys, n);
    if (n != was + 1) return -1;
    char *key = keys[was][0] == '-' || keys[was][0] == '~' ? keys[was] + 1 : keys[was];
    if (strcmp(key, part(w, from, m)) && strcmp(key, part(w, m + 2, q))) return -1; /* what is compared is what is asked for */
    return keys_of_two(w, a, b, y, ey, keys, n);
  }
  char *key = key_of_two(w, a, b, from, to);
  if (!key) return -1;
  keys[n] = key;
  return n + 1;
}
static int lambdas(Words *w, int dot, int end) { /* cards.map(c=>c.price): [c.price for c in cards]. the end of it, or 0 */
  static const char *const maps[] = {"map", "Select", "select", 0}, *const filters[] = {"filter", "Where", "where", 0}, *const sums[] = {"sum", "Sum", 0}, *const highest[] = {"max", "Max", "maximum", 0}, *const lowest[] = {"min", "Min", "minimum", 0}, *const any[] = {"any", "Any", "some", "Exists", 0}, *const every[] = {"all", "All", "every", 0}, *const counts[] = {"count", "Count", 0}, *const sorts[] = {"sort", "Sort", "sort_by", "sort_by_key", 0}, *const each[] = {"forEach", "ForEach", "for_each", 0}, *const firsts[] = {"First", "first", "Single", 0}, *const lasts[] = {"Last", "last", 0}, *const means[] = {"Average", "average", 0}, *const lists[] = {"ToList", "ToArray", "toList", "to_list", "toArray", "collect", "to_array", 0};
  int name = dot + 1, o = dot + 2, c = closing(w, o, end), a, b, body, start;
  if (c >= end) return 0;
  if (c == o + 1 && in_words(w, name, lists) && sign(w, dot - 1, ']') && (start = value_start(w, dot)) >= 0 && sign(w, start, '[')) {
    bool made = false;
    for (int i = start; i < dot; i++) made |= same_word(w, i, "for");
    if (made) { cut_words(w, dot, c + 1, ""); return c; }
  }
  bool by_name = !same_word(w, name, "Exists") && (in_words(w, name, maps) || in_words(w, name, filters) || in_words(w, name, any) || in_words(w, name, every)) && sign(w, o + 1, 'a') && path_end(w, o + 1) == c - 1 && !in_words(w, o + 1, plain_); /* names.map(clean) */
  if ((!by_name && !one_value(w, o, c, &a, &b, &body)) || (start = value_start(w, dot)) < 0) return 0;
  int stop = c;
  if (by_name) a = b = 0, body = o + 1;
  if (sign(w, body, '{')) {
    if (closing(w, body, c) != c - 1) return 0;
    if (same_word(w, body + 1, "return") && find_sign(w, body, c - 1, ';') == c - 2) { body += 2; stop = c - 2; }
    else if (!in_words(w, name, each) && !(b && in_words(w, name, sorts))) return 0;
  }
  char *x = by_name ? free_name(w, "each") : word_at(w, a), *of = part(w, start, dot), *e = by_name ? (same_word(w, body, "char") || same_word(w, body, "string")) && islower((unsigned char)*word_at(w, body + 2)) ? fmt("%s.%s()", x, word_at(w, body + 2)) : fmt("%s(%s)", part(w, body, stop), x) : part(w, body, stop), *new_ = 0;
  if (in_words(w, name, sorts)) {
    if (!plain_path(w, start, dot)) return 0;
    if (!b && !by_name && sign(w, body, '(') && closing(w, body, stop) == stop - 1 && find_sign(w, body + 1, stop - 1, ',') < stop - 1) { /* xs.sort_by_key(x=>(-x.count,x.name)) */
      if (!sign(w, c + 1, ';') || (start > 0 && !strchr(";{}", w->w[start - 1].k))) return 0;
      char *all = "";
      for (int m = body + 1, to; m < stop - 1; m = to + 1) {
        to = find_sign(w, m, stop - 1, ',');
        if (to > m) all = fmt("%s.sort_by([%s for %s in %s]);%s", of, part(w, m, to), x, of, all);
      }
      cut_words(w, start, c + 2, all);
      return c + 1;
    }
    if (b) {
      char *keys[8];
      int n = keys_of_two(w, x, word_at(w, b), body, stop, keys, 0);
      if (n < 1 || ((n > 1 || keys[0][0] == '~') && (!sign(w, c + 1, ';') || (start > 0 && !strchr(";{}", w->w[start - 1].k))))) return 0;
      if (n > 1 || keys[0][0] == '~') { /* sort_by leaves what is the same where it is, so the last key comes first */
        Buf all = {0};
        for (int k = n - 1; k >= 0; k--) put(&all, keys[k][0] == '~' ? fmt("%s.reverse();%s.sort_by([%s for %s in %s]);%s.reverse();", of, of, keys[k] + 1, x, of, of) : fmt("%s.sort_by([%s for %s in %s]);", of, keys[k], x, of));
        cut_words(w, start, c + 2, all.p);
        return c + 1;
      }
      e = keys[0];
    }
    cut_words(w, dot, c + 1, fmt(".sort_by([%s for %s in %s])", e, x, of));
    return c;
  }
  if (b && place_path(w, start, dot) && !eq(x, word_at(w, b)) && !word_in(w, start, dot, x) && !word_in(w, start, dot, word_at(w, b))) { /* xs.Select((x,i)=>...): [... for i in 0..xs.length()] with xs[i] for x */
    char *at = word_at(w, b), *one = fmt("%s[%s]", of, at);
    bool block = sign(w, body, '{');
    if (in_words(w, name, each) && (start == 0 || strchr(";{}", w->w[start - 1].k)) && sign(w, c + 1, ';')) {
      for (int i = body; i < stop; i++) if (same_word(w, i, "return")) return 0;
      cut_words(w, start, c + 2, fmt("for(%s in 0..%s.length()){%s=%s;%s%s}", at, of, x, one, block ? part(w, body + 1, stop - 1) : e, block ? "" : ";"));
      return c + 1;
    }
    if (block || !(in_words(w, name, maps) || in_words(w, name, filters))) return 0;
    char *with = named_anew(e, x, one);
    cut_words(w, start, c + 1, in_words(w, name, maps) ? fmt("[%s for %s in 0..%s.length()]", with, at, of) : fmt("[%s for %s in 0..%s.length() if %s]", one, at, of, with));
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
  else if (same_word(w, name, "SelectMany") || same_word(w, name, "selectMany") || same_word(w, name, "flatMap") || same_word(w, name, "flat_map")) new_ = eq(e, x) && plain_path(w, start, dot) ? fmt("%s.flatten()", of) : fmt("%s.flatten()", these);
  else if (in_words(w, name, filters)) new_ = those;
  else if (in_words(w, name, sums)) new_ = fmt("%s.sum()", these);
  else if (in_words(w, name, highest)) new_ = fmt("%s.maximum()", these);
  else if (in_words(w, name, lowest)) new_ = fmt("%s.minimum()", these);
  else if (in_words(w, name, counts)) new_ = fmt("%s.length()", those);
  else if (in_words(w, name, any)) new_ = fmt("%s.length()>0", those);
  else if (in_words(w, name, every)) new_ = fmt("[%s for %s in %s if !(%s)].length()==0", x, x, of, e);
  else if (in_words(w, name, firsts)) new_ = fmt("%s[0]", those);
  else if (in_words(w, name, lasts)) new_ = fmt("%s.pop()", those);
  else if (in_words(w, name, means) && place_path(w, start, dot)) { new_ = fmt("1.0*%s.sum()/%s.length()", these, of); if (!stands_alone(w, start, c + 1)) new_ = fmt("(%s)", new_); }
  if (!new_) return 0;
  cut_words(w, start, c + 1, (in_words(w, name, any) || in_words(w, name, every)) && !stands_alone(w, start, c + 1) ? fmt("(%s)", new_) : new_);
  return c;
}
static Words *around_w; /* w is what stands between { } of a text in there */
static int around_from, around_at, before_at; /* before_at: where the statement begins, for what has to be worked out first */
static char *free_name(Words *w, const char *want) { /* nobody uses it here */
  if (around_w) w = around_w;
  char *name = fmt("%s", want);
  for (int n = 2;; n++) {
    bool there = false;
    for (int k = 0; k < w->n; k++) there |= same_word(w, k, name) || (sign(w, k, '"') && strstr(word_at(w, k), name));
    if (!there) return name;
    name = fmt("%s%d", want, n);
  }
}
static bool quiet_; /* what is asked for calls only what changes nothing: ORDER.IndexOf(c) */
static bool makes_now(Words *w, int i) { /* does what begins at i call something? */
  if (quiet_) return false;
  int e = sign(w, i, '{') ? closing(w, i, w->n) + 1 : in_words(w, i, matches_) ? closing(w, closing(w, i + 1, w->n) + 1, w->n) + 1 : value_end(w, i, w->n);
  return calls_in(w, i, e < w->n ? e + 1 : w->n);
}
static int ahead_ = -1; /* the statement of a text with something in it that has to be worked out before what was asked for */
static bool makes_; /* what is worked out first calls something, which may change what is read in front of it */
static bool read_before(Words *w, int from, int i) { /* k=p.n+f(p).sorted()[0]: p.n is read before f changes it. not the xs.push of xs.push(f(x)...) */
  for (int k = from; k < i; k++) { /* x=... and xs[0]=...: the place comes after the value */
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, w->n); continue; }
    if (sign(w, k, '=') && k > from && !strchr("=<>!+-*/%?", w->w[k - 1].k) && !sign(w, k + 1, '=') && !sign(w, k + 1, '>')) { from = k + 1; break; }
  }
  for (int k = from; k < i; k++) {
    if (sign(w, k, 'a') && !sign(w, k - 1, '.')) { int e = path_end(w, k); if (sign(w, e + 1, '(') && closing(w, e + 1, w->n) >= i) { k = e; continue; } }
    if (sign(w, k, '.') && !pair(w, k, "..") && !sign(w, k - 1, '.')) return true;
    if (sign(w, k, '[') && k > from && strchr("a)]", w->w[k - 1].k) && !same_word(w, k - 1, "return") && !same_word(w, k - 1, "in")) return true;
    if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strpbrk(word_at(w, k), ".[")) return true;
  }
  return false;
}
static int statement_before(Words *w, int from, int i) { /* where the statement begins that i is in, when what is at i may be worked out before it. or -1 */
  static const char *const loops[] = {"while", "else", "do", "match", "switch", 0};
  if (around_w) {
    Words *o = around_w;
    if (calls_in(w, from, i) || (from < i && in_words(w, from, loops))) return -1;
    for (int k = from; k < i; k++) if (pair(w, k, "&&") || pair(w, k, "||") || sign(w, k, '?') || same_word(w, k, "for")) return -1;
    for (int k = from; k < i; k++) if (sign(w, k, '[') && closing(w, k, w->n) > i) for (int m = k; m < closing(w, k, w->n); m++) if (same_word(w, m, "for")) return -1; /* $"{[f(x)??0 for x in xs]}" */
    makes_ = makes_now(w, i);
    if (makes_ && read_before(w, from, i)) return -1;
    char *front = fmt("%s", o->s); /* what stands in the same text, in front of it */
    for (int k = 0, in = 0; front[k]; k++) {
      if (k < o->w[around_at].from + 2 || k >= w->w[0].from) { front[k] = ' '; continue; }
      if (front[k] == '{' || front[k] == '}') { in += front[k] == '{' ? 1 : -1; front[k] = ';'; continue; }
      if (!in) front[k] = ' ';
    }
    Words y = words_of(front);
    bool ahead = calls_in(&y, 0, y.n) || (makes_ && reads_in(&y, 0, y.n)), makes = makes_ || calls_in(&y, 0, y.n);
    around_w = 0;
    int out = statement_before(o, around_from, around_at);
    if (out >= 0 && makes && read_before(o, out, around_at)) out = -1;
    around_w = o;
    if (ahead) { ahead_ = out; return -1; } /* in_texts takes that out first */
    return out < 0 ? -1 : w->n;
  }
  int start = i, deep = 0;
  for (; start > from; start--) {
    char k = w->w[start - 1].k;
    if (strchr(")]", k)) deep++;
    if (strchr("([", k)) deep--;
    if (strchr("{};", k) && deep <= 0) break;
  }
  if (in_words(w, start, loops) || same_word(w, start - 1, "else")) return -1;
  bool each = same_word(w, start, "for") || same_word(w, start, "foreach");
  if (each) { int k = start; while (k < i && !same_word(w, k, "in") && !same_word(w, k, "of")) k++; before_at = w->w[start].from; return k == i - 1 ? start : -1; }
  if (start && sign(w, start - 1, ')')) return -1; /* if(c)x=...; without { } */
  if (calls_in(w, start, i)) return -1;
  for (int k = start; k < i; k++) {
    if (pair(w, k, "&&") || pair(w, k, "||") || sign(w, k, '?') || pair(w, k, "=>")) return -1;
    if (sign(w, k, '[') && closing(w, k, w->n) > i) { /* only what the first for goes through is asked for once: [x for x in f()] */
      int m = k + 1, z = closing(w, k, w->n);
      while (m < z && !same_word(w, m, "for")) m = strchr("([{", w->w[m].k) ? closing(w, m, z) + 1 : m + 1;
      if (m < z && !(same_word(w, i - 1, "in") && i - 1 > m && i - 1 < m + 5)) return -1;
    }
  }
  if (makes_now(w, i) && read_before(w, start, i)) return -1;
  before_at = w->w[start].from;
  return start;
}
static bool ahead_first(Words *w, int i, int start, int upto) { /* $"{f(x)} {g(y).sorted()}": shown=f(x); is worked out first */
  char *s = w->s;
  for (int k = w->w[i].from + 2, in = 0, lo = 0; k < upto; k++) {
    if (!in && (s[k] == '{' || s[k] == '}') && s[k + 1] == s[k]) { k++; continue; }
    if (!in && s[k] == '\\') { k = escape_end(s, k) - 1; continue; }
    if (in && quoted_end(s, k) > k) { k = quoted_end(s, k); continue; }
    if (in && s[k] == '"') { k = text_end(s, k - (s[k - 1] == '$')) - 1; continue; }
    if (s[k] == '{' && !in++) lo = k + 1;
    if (s[k] != '}' || !in || --in) continue;
    Words z = words_within(s, lo, k);
    int stop = 0;
    while (stop < z.n && !sign(&z, stop, ',') && !sign(&z, stop, ':')) { if (strchr("([{", z.w[stop].k)) stop = closing(&z, stop, z.n); stop++; }
    if (!stop || stop > z.n || !reads_in(&z, 0, stop) || find_question(&z, 0, stop) < stop) continue;
    char *shown = free_name(w, "shown");
    Habit first = {w->w[start].from, w->w[start].from, fmt("%s=%s;", shown, slice(s, z.w[0].from, z.w[stop - 1].to))}, second = {z.w[0].from, z.w[stop - 1].to, shown};
    ADD(habits_, nhabits, first);
    ADD(habits_, nhabits, second);
    return true;
  }
  return false;
}
static bool in_texts(Words *w, int i, int from, bool (*f)(Words *, int, int)) { /* the same between the { } of the text at i */
  char *s = w->s;
  bool done = false;
  if (around_w || !sign(w, i, '"') || s[w->w[i].from] != '$') return false;
  for (int k = w->w[i].from + 2, in = 0, lo = 0; k < w->w[i].to - 1 && !done; k++) {
    if (!in && (s[k] == '{' || s[k] == '}') && s[k + 1] == s[k]) { k++; continue; }
    if (!in && s[k] == '\\') { k = escape_end(s, k) - 1; continue; }
    if (in && quoted_end(s, k) > k) { k = quoted_end(s, k); continue; }
    if (in && s[k] == '"') { k = text_end(s, k - (s[k - 1] == '$')) - 1; continue; }
    if (s[k] == '{' && !in++) lo = k + 1;
    if (s[k] != '}' || !in || --in) continue;
    Words x = words_within(s, lo, k);
    if (!x.n) continue;
    around_w = w;
    around_from = from;
    around_at = i;
    ahead_ = -1;
    done = f(&x, 0, x.n);
    around_w = 0;
    if (!done && ahead_ >= 0) return ahead_first(w, i, ahead_, lo);
  }
  return done;
}
static int its_name(Words *w, int i) { /* var x=...;  List<int> x=...; */
  static const char *const any_[] = {"var", "let", "const", "auto", 0};
  if (in_words(w, i, any_) && sign(w, i + 1, 'a')) return i + 1;
  int t = i < w->n ? type_end(w, i, w->n) : i;
  return t > i && sign(w, t, 'a') && sign(w, t + 1, '=') && !same_word(w, i, "return") ? t : i;
}
static char *key_by(Words *w, int o, int c, char *list) { /* (c=>c.price): [c.price for c in list] */
  int a, b, body;
  if (!one_value(w, o, c, &a, &b, &body) || b || sign(w, body, '{')) return 0;
  return fmt("[%s for %s in %s]", part(w, body, c), word_at(w, a), list);
}
static bool orders(Words *w, int from, int end) { /* ys=xs.OrderBy(x=>x.a).ThenByDescending(x=>x.b).ToList();: ys=[x for x in xs];ys.reverse();ys.sort_by(b);ys.reverse();ys.sort_by(a); the last key comes first */
  static const char *const first_[] = {"OrderBy", "OrderByDescending", "order_by", "order_by_descending", "toSorted", "sorted", "sorted_by", "sorted_by_key", "sortedBy", 0}, *const then_[] = {"ThenBy", "ThenByDescending", "then_by", "then_by_descending", 0}, *const down_[] = {"OrderByDescending", "ThenByDescending", "order_by_descending", "then_by_descending", 0}, *const lists_[] = {"ToList", "ToArray", "to_list", "to_array", 0};
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, orders)) return true;
    bool python = same_word(w, i, "sorted") && sign(w, i + 1, '(') && !of_it(w, i) && !own_file("sorted");
    if (!python && !(sign(w, i, '.') && in_words(w, i + 1, first_) && sign(w, i + 2, '('))) continue;
    if (!python && own_function(w, word_at(w, i + 1))) continue; /* store.Sorted() of a class that has it */
    int o = python ? i + 1 : i + 2, c = closing(w, o, end), a = python ? i : value_start(w, i), e = c + 1, n = 0, stop = c;
    char *of = 0, *name, *keys[6];
    bool down[6] = {0};
    if (c >= end || a < from) continue;
    if (python) { /* sorted(xs,key=lambda x:x.a,reverse=True) */
      int z = find_sign(w, o + 1, c, ',');
      of = part(w, o + 1, z);
      if (z > o + 1 && z + 1 < c) {
        int r = find_sign(w, z + 1, c, ','), last = r < c ? r + 1 : z + 1;
        if (same_word(w, last, "reverse") && sign(w, last + 1, '=')) { if (!same_word(w, last + 2, "True") && !same_word(w, last + 2, "true")) continue; down[0] = true; stop = last - 1; }
        else if (r < c) continue;
        if (stop > z) { int x, y, body; if (!same_word(w, z + 1, "key") || !one_value(w, z, stop, &x, &y, &body) || y) continue; o = z; n = 1; }
      }
    } else { of = part(w, a, i); n = c > o + 1; down[0] = in_words(w, i + 1, down_); }
    int over = c;
    while (!python && sign(w, over + 1, '.') && in_words(w, over + 2, then_) && sign(w, over + 3, '(') && closing(w, over + 3, end) < end) over = closing(w, over + 3, end);
    quiet_ = !python && plain_path(w, a, i);
    for (int k = o; k < over && quiet_; k++) if (sign(w, k, 'a') && sign(w, k + 1, '(') && !in_words(w, k, then_) && calls_in(w, k, closing(w, k + 1, end) + 2)) quiet_ = false; /* a.S.sorted()...+b.T.sorted()...: to sort changes nothing */
    int start = statement_before(w, from, a);
    quiet_ = false;
    if (start < 0 || !*of) continue;
    int dot = e;
    while (!python && n && n < 6 && sign(w, dot, '.') && in_words(w, dot + 1, then_) && sign(w, dot + 2, '(') && closing(w, dot + 2, end) < end) { down[n++] = in_words(w, dot + 1, down_); e = dot = closing(w, dot + 2, end) + 1; }
    while (sign(w, e, '.') && in_words(w, e + 1, lists_) && sign(w, e + 2, '(') && sign(w, e + 3, ')')) e += 4;
    int y = its_name(w, start);
    bool own = sign(w, y, 'a') && sign(w, y + 1, '=') && a == y + 2 && sign(w, e, ';'); /* ys=...; */
    name = own ? word_at(w, y) : free_name(w, "ordered");
    char *it = "it";
    if (n) {
      int x = o, z = python ? stop : c;
      bool good = true;
      for (int k = 0; k < n && good; k++) {
        if (k) { x = z + 3; z = closing(w, x, end); }
        int p, q, body, two;
        good = one_value(w, x, z, &p, &q, &body);
        if (good && q) { /* (a,b)=>a.x-b.x */
          good = n == 1 && !sign(w, body, '{') && (two = keys_of_two(w, word_at(w, p), word_at(w, q), body, z, keys, 0)) > 0;
          if (!good) break;
          n = two;
          for (int m = 0; m < n; m++) { down[m] = keys[m][0] == '~'; keys[m] = fmt("[%s for %s in %s]", keys[m] + down[m], word_at(w, p), name); }
          it = word_at(w, p);
          break;
        }
        if (good && n == 1 && sign(w, body, '(') && closing(w, body, z) == z - 1 && find_sign(w, body + 1, z - 1, ',') < z - 1) { /* x=>(-x.count,x.name) */
          int many = 0;
          for (int m = body + 1, to; m < z - 1; m = to + 1) {
            to = find_sign(w, m, z - 1, ',');
            if (many == 6 || to == m) { good = false; break; }
            down[many] = down[0];
            keys[many++] = fmt("[%s for %s in %s]", part(w, m, to), word_at(w, p), name);
          }
          n = many;
          it = word_at(w, p);
          break;
        }
        keys[k] = good ? key_by(w, x, z, name) : 0;
        good = keys[k] != 0;
        if (!k && good) it = word_at(w, p);
      }
      if (!good) continue;
    }
    Buf b = {0};
    put(&b, fmt("%s=[%s for %s in %s];", name, it, it, of));
    if (!n) put(&b, down[0] ? fmt("%s.sort();%s.reverse();", name, name) : fmt("%s.sort();", name));
    for (int k = n - 1; k >= 0; k--) put(&b, fmt(down[k] ? "%s.reverse();%s.sort_by(%s);%s.reverse();" : "%.0s%s.sort_by(%s);%.0s", name, name, keys[k], name));
    if (own) { cut_words(w, start, e + 1, b.p); return true; }
    Habit before = {before_at, before_at, b.p};
    ADD(habits_, nhabits, before);
    cut_words(w, a, e, name);
    return true;
  }
  return false;
}
static bool counted(Words *w, int from, int end) { /* items[n++]=x;: items[n]=x;n=n+1;  x=items[--n];: n=n-1;x=items[n];  return this.next++;: result=this.next;this.next=this.next+1;return result; */
  static const char *const bad[] = {"while", "for", "foreach", "if", "else", "do", "match", "switch", 0};
  for (int i = from; i < end; i++) {
    bool up = pair(w, i, "++"), down = pair(w, i, "--");
    if (!up && !down) continue;
    bool behind = sign(w, i - 1, 'a') && w->w[i - 1].to == w->w[i].from && !same_word(w, i - 1, "return"), front = !behind && sign(w, i + 2, 'a') && w->w[i + 2].from == w->w[i + 1].to;
    if (!behind && !front) continue;
    int a = behind ? i - 1 : i + 2, b = behind ? i : path_end(w, a) + 1;
    while (behind && a - 2 >= from && sign(w, a - 1, '.') && sign(w, a - 2, 'a')) a -= 2;
    int from_ = behind ? a : i, to_ = behind ? i + 2 : b, start = from_, deep = 0;
    if (sign(w, a - 1, '.') || sign(w, b, '(') || sign(w, b, '[')) continue;
    for (; start > from; start--) { char k = w->w[start - 1].k; if (strchr(")]", k)) deep++; if (strchr("([", k)) deep--; if (strchr("{};", k) && deep <= 0) break; }
    int s = find_sign(w, start, end, ';');
    if (s >= end || s < to_ || in_words(w, start, bad) || (start > from && (sign(w, start - 1, ')') || same_word(w, start - 1, "else"))) || (from_ == start && to_ == s)) continue;
    char *x = part(w, a, b), *change = fmt("%s=%s%c1;", x, x, up ? '+' : '-');
    int times = 0;
    bool no = false, field = strchr(x, '.') != 0;
    for (int k = start; k < s && !no; k++) {
      if (pair(w, k, "&&") || pair(w, k, "||") || pair(w, k, "=>") || sign(w, k, '?') || same_word(w, k, "for") || sign(w, k, '{')) no = true;
      if (field && sign(w, k, 'a') && sign(w, k + 1, '(') && !isupper((unsigned char)*word_at(w, k)) && !(in_words(w, k, pure_) && sign(w, k - 1, '.')) && !in_words(w, k, (const char *const[]){"push", "add", "Add", 0})) no = true;
      if (same_word(w, k, word_at(w, b - 1)) && !(sign(w, k - 1, '.') && !field)) times++;
      else if (sign(w, k, '"') && strstr(word_at(w, k), word_at(w, b - 1))) times++;
    }
    if (no || times != 1) continue;
    char *before = part(w, start, from_), *behind_ = part(w, to_, s);
    bool back = same_word(w, start, "return");
    if (front) cut_words(w, start, s + 1, fmt("%s%s%s%s;", change, before, x, behind_));
    else if (back) { char *name = free_name(w, "result"); cut_words(w, start, s + 1, fmt("%s=%s%s%s;%sreturn %s;", name, start + 1 < from_ ? part(w, start + 1, from_) : "", x, behind_, change, name)); }
    else cut_words(w, start, s + 1, fmt("%s%s%s;%s", before, x, behind_, change));
    return true;
  }
  return false;
}
static bool type_ends(Words *w, int i) { /* the > of List<int>, not the one of x>n */
  if (!sign(w, i, '>')) return true;
  int k = i;
  for (int d = 0; k > 0; k--) { if (strchr("{};", w->w[k].k)) return false; if (sign(w, k, '>')) d++; if (sign(w, k, '<') && --d == 0) break; }
  return k > 0 && sign(w, k - 1, 'a') && type_end(w, k - 1, w->n) == i + 1;
}
static bool shuts_type(Words *w, int i) { return sign(w, i, '>') ? type_ends(w, i) : sign(w, i, ']') && (sign(w, i - 1, '[') || (sign(w, i - 1, ',') && sign(w, i - 2, '['))); } /* the > or the ] of a type in front of a name. type_ends is true for every other sign */
static bool declared(Words *w, int a, int b, const char *name) { /* int n=..., var n=..., f(int n) between a and b */
  static const char *const no_type[] = {"return", "in", "else", "new", "await", 0};
  for (int i = a + 1; i < b; i++) if (same_word(w, i, name) && ((sign(w, i - 1, 'a') && !in_words(w, i - 1, no_type)) || (strchr(">]", w->w[i - 1].k) && type_ends(w, i - 1) && strchr("=;,)", i + 1 < b ? w->w[i + 1].k : ';')))) return true;
  return false;
}
static bool given_value(Words *w, int a, int b, const char *name) { /* n=...; or for(n in ...) between a and b */
  for (int i = a; i < b; i++) if (same_word(w, i, name) && !of_it(w, i) && ((sign(w, i + 1, '=') && !pair(w, i + 1, "==") && !pair(w, i + 1, "=>")) || same_word(w, i + 1, "in"))) return true;
  return false;
}
static bool inner_functions(Words *w, Piece *p) { /* int main(){int twice(int x){return x*2;}...}: a definition of its own, when it uses nothing of the function around it */
  static const char *const no_type[] = {"return", "else", "new", "await", "throw", "case", "yield", "in", "spawn", "try", 0};
  for (int i = p->open + 1; i < p->b - 1; i++) {
    if (!strchr("{};", w->w[i - 1].k)) continue;
    int a = i + same_word(w, i, "static"), t = type_end(w, a, p->b - 1), c = 0, e = 0;
    if (t <= a || in_words(w, a, no_type) || !sign(w, t, 'a')) continue;
    if (sign(w, t + 1, '(')) {
      c = closing(w, t + 1, p->b - 1);
      if (c + 1 >= p->b - 1 || !(sign(w, c + 1, '{') || pair(w, c + 1, "=>"))) continue;
      if (c > t + 2 && !(sign(w, t + 2, 'a') && type_end(w, t + 2, c) > t + 2 && sign(w, type_end(w, t + 2, c), 'a'))) continue; /* its parameters have types */
      e = sign(w, c + 1, '{') ? closing(w, c + 1, p->b - 1) + 1 : find_sign(w, c, p->b - 1, ';') + 1;
    } else continue;
    if (e >= p->b) continue;
    char *name = word_at(w, t);
    bool uses = own_file(name) || own_file(small_name(name));
    for (int k = c + 1; k < e && !uses; k++) {
      if (same_word(w, k, "this") || same_word(w, k, "base")) uses = true;
      if (!sign(w, k, 'a') || sign(w, k - 1, '.') || sign(w, k + 1, '(') || sign(w, k + 1, ':')) continue;
      char *x = word_at(w, k);
      if (declared(w, t + 1, e, x)) continue;
      if (held_in && is_field(w, held_in, x)) uses = true;
      if (declared(w, p->name, i, x) || declared(w, e, p->b - 1, x) || given_value(w, p->open, i, x) || given_value(w, e, p->b - 1, x)) uses = true;
    }
    Buf texts = {0}; /* the $"{...}" in it */
    for (int k = c + 1; k < e && !uses; k++) if (sign(w, k, '"') && w->s[w->w[k].from] == '$') put(&texts, word_at(w, k));
    for (int m = p->name; texts.p && m < p->b - 1 && !uses; m++) if (sign(w, m, 'a') && (m < i || m >= e)) {
      char *x = word_at(w, m);
      bool there = false;
      if (strstr(texts.p, x)) for (int k = c + 1; k < e && !there; k++) there = sign(w, k, '"') && word_in(w, k, k + 1, x);
      if (there && !declared(w, t + 1, e, x) && (declared(w, p->name, i, x) || given_value(w, p->open, p->b - 1, x))) uses = true;
    }
    if (uses) continue;
    Habit made = {w->w[top_piece->b - 1].to, w->w[top_piece->b - 1].to, fmt("\n%s\n", part(w, a, e))};
    ADD(habits_, nhabits, made);
    cut_words(w, i, e, "");
    return true;
  }
  return false;
}
static bool is_field_only(Words *t, const char *x) { /* no type of the program is called x */
  for (int i = 0; i + 1 < t->n; i++) if ((same_word(t, i, "enum") || same_word(t, i, "class") || same_word(t, i, "struct")) && same_word(t, i + 1, x)) return false;
  return !own_file(x);
}
static char *field_anew(Words *w, char *body, char *x) { /* total: this.total. in Status=Status.Done; the second one is the enum */
  char *with = fmt("this.%s", can_be_small(x) ? small_name(x) : x), *kept = fmt("%s__type", x);
  Buf b = {0};
  bool any = false;
  size_t n = strlen(x);
  put(&b, "");
  for (int i = 0; body[i];) {
    bool type = isupper((unsigned char)*x) && !strncmp(body + i, x, n) && body[i + n] == '.' && isupper((unsigned char)body[i + n + 1]) && (!i || (!name_sign(body[i - 1]) && body[i - 1] != '.')) && !is_field_only(w, x);
    if (type) { put(&b, kept); i += (int)n; any = true; } else put_n(&b, body + i++, 1);
  }
  char *new_ = named_anew(b.p, x, with), *at;
  if (!any) return new_;
  Buf c = {0};
  put(&c, "");
  for (; (at = strstr(new_, kept)); new_ = at + strlen(kept)) { put_n(&c, new_, (size_t)(at - new_)); put(&c, x); }
  put(&c, new_);
  return c.p;
}
static bool behind_case(Words *w, int i) { /* case 1: x=2;  default: x=3; */
  int k = i - 2;
  if (!sign(w, i - 1, ':')) return false;
  while (k > 0 && k > i - 12 && strchr("a.0\"'-", w->w[k].k) && !same_word(w, k, "case") && !same_word(w, k, "default")) k--;
  return same_word(w, k, "case") || same_word(w, k, "default");
}
static bool own_fields(Words *w, Piece *p) { /* balance-=amount; in a function of a struct that has balance: this.balance-=amount; */
  if (!held_in || held_in->k != 's') return false;
  bool done = false;
  for (int i = p->open + 1; i + 3 < p->b - 1; i++) { /* new Q{N=N+1} in a function of Q: Q(n:N+1). the first N is that of the new one */
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !isupper((unsigned char)w->s[w->w[i + 1].from])) continue;
    int o = path_end(w, i + 1) + 1;
    if (sign(w, o, '(') && sign(w, o + 1, ')')) o += 2;
    int c = sign(w, o, '{') ? closing(w, o, p->b - 1) : p->b;
    bool fields = c < p->b - 1 && c > o + 1, own = false;
    for (int k = o + 1; k < c && fields; k = find_sign(w, k, c, ',') + 1) { fields = sign(w, k, 'a') && sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>") && !sign(w, k + 2, '{') && !(same_word(w, k + 2, "new") && sign(w, k + 3, '(')); own |= fields && is_field(w, held_in, word_at(w, k)); }
    if (!fields || !own) continue;
    Buf b = {0};
    put(&b, fmt("%s(", part(w, i + 1, path_end(w, i + 1) + 1)));
    for (int k = o + 1; k < c;) { int e = find_sign(w, k, c, ','); put(&b, fmt("%s%s:%s", k > o + 1 ? "," : "", field_name(word_at(w, k)), part(w, k + 2, e))); k = e + 1; }
    put(&b, ")");
    cut_words(w, i, c + 1, b.p);
    return true;
  }
  if (held_in->path > 0 && same_word(w, held_in->path - 1, "class")) { /* class Bag{int total;void Clear(){total=0;}}: in C# that is the field, unless a variable has its name */
    char *body = part(w, p->open, p->b);
    for (int i = p->open + 1; i < p->b - 1; i++) {
      char *x = word_at(w, i);
      bool before = false;
      if (!sign(w, i, 'a') || !(strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else") || behind_case(w, i)) || !sign(w, i + 1, '=') || pair(w, i + 1, "==") || !is_field(w, held_in, x) || declared(w, p->name, p->b - 1, x)) continue;
      for (int k = p->open + 1; k < i; k++) before |= same_word(w, k, x) && (strchr("{};)", w->w[k - 1].k) || same_word(w, k - 1, "else")) && sign(w, k + 1, '=');
      if (!before) { body = field_anew(w, body, x); done = true; }
    }
    if (done) { cut_words(w, p->open, p->b, body); return true; }
  }
  for (int i = p->open + 1; i < p->b - 1; i++) { /* the first thing that is done with it reads it, or its name is one of a field: it is the field everywhere */
    if (!sign(w, i, 'a') || !strchr("{};", w->w[i - 1].k) || !sign(w, i + 1, '=') || pair(w, i + 1, "==")) continue;
    char *x = word_at(w, i);
    int s = find_sign(w, i, p->b - 1, ';');
    bool again = false;
    for (int k = i + 2; k < s; k++) again |= same_word(w, k, x) && !sign(w, k - 1, '.');
    if ((!again && !can_be_small(x)) || !is_field(w, held_in, x) || declared(w, p->name, p->b - 1, x) || given_value(w, p->open, i, x)) continue;
    char *body = part(w, p->open, p->b), *new_ = field_anew(w, body, x);
    cut_words(w, p->open, p->b, new_);
    return true;
  }
  for (int i = p->open + 1; i < p->b - 1; i++) {
    if (!sign(w, i, 'a') || sign(w, i - 1, '.') || (sign(w, i - 1, 'a') && !same_word(w, i - 1, "return")) || !(((strchr("+-*/%", w->w[i + 1].k) && sign(w, i + 2, '=') && strchr("{};", w->w[i - 1].k)) || pair(w, i + 1, "++") || pair(w, i + 1, "--")) || (!sign(w, i + 1, '(') && (pair(w, i - 2, "++") || pair(w, i - 2, "--"))))) continue;
    char *x = word_at(w, i);
    if (!is_field(w, held_in, x) || declared(w, p->name, p->b - 1, x) || given_value(w, p->open, p->b - 1, x)) continue;
    cut_words(w, i, i + 1, fmt("this.%s", can_be_small(x) ? small_name(x) : x));
    done = true;
  }
  return done;
}
static bool each_turn(Words *w, int start, int i) { /* is what is at i worked out again in every turn of the loop that begins at start? in for(x in xs.f()) it is not */
  if (!same_word(w, start, "for") && !same_word(w, start, "foreach")) return false;
  if (!sign(w, start + 1, '(') || find_sign(w, start + 2, closing(w, start + 1, w->n), ';') < closing(w, start + 1, w->n)) return true;
  for (int k = start + 2; k < i; k++) if (same_word(w, k, "in") || same_word(w, k, "of")) return i > closing(w, start + 1, w->n);
  return true;
}
static bool searches(Words *w, int from, int end) { /* y=xs.find(x=>x.id==3);: y=null;for(x in xs){if(x.id==3){y=x;break;}} */
  static const char *const finds_[] = {"find", "Find", "FirstOrDefault", "first_or_default", "SingleOrDefault", "find_first", "firstWhere", 0}, *const places_[] = {"findIndex", "FindIndex", "find_index", "position", 0}, *const sums_[] = {"reduce", "Aggregate", "aggregate", "fold", 0}, *const last_[] = {"LastIndexOf", "lastIndexOf", "last_index_of", "rfind", 0};
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, searches)) return true;
    static const char *const parts_[] = {"Take", "take", "Skip", "skip", "drop", "Last", "last", "average", "mean", "reversed", "toReversed", 0};
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"average", "mean", "Average", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, ')') && sign(w, i - 1, ']')) { /* [x.t for x in groups.get(g)].average(), where no statement can stand in front */
      int o = opens_at(w, i - 2), m = o + 1;
      if (o >= from && sign(w, o, '[') && !(o && (strchr("a)]", w->w[o - 1].k) && !in_words(w, o - 1, (const char *const[]){"return", "in", "if", "else", 0})))) {
        while (m < i && !same_word(w, m, "for")) m = strchr("([{", w->w[m].k) ? closing(w, m, i) + 1 : m + 1;
        bool only = m < i && same_word(w, m + 2, "in");
        for (int k = m + 3; k < i - 1 && only; k++) only = !same_word(w, k, "if") && !same_word(w, k, "for") && !(sign(w, k, '(') && !same_word(w, k - 1, "get"));
        for (int k = o + 1; k < m && only; k++) only = !sign(w, k, '(');
        if (only) { cut_words(w, o, i + 4, fmt("(1.0*%s.sum()/%s.length())", part(w, o, i), part(w, m + 3, i - 1))); return true; }
      }
    }
    static const char *const pads_[] = {"PadLeft", "PadRight", "padStart", "padEnd", "ljust", "rjust", 0};
    if (sign(w, i, '.') && (in_words(w, i + 1, parts_) || (in_words(w, i + 1, pads_) && find_sign(w, i + 3, end, ',') < closing(w, i + 2, end))) && sign(w, i + 2, '(') && closing(w, i + 2, end) < end && !one_value(w, i + 2, closing(w, i + 2, end), &(int){0}, &(int){0}, &(int){0})) { /* what comes in front is used twice: it gets a name */
      int a = value_start(w, i), start;
      if (a > from && same_word(w, a - 1, "new")) a--;
      if (a >= from && !plain_path(w, a, i) && strchr("])", w->w[i - 1].k) && !own_file(small_name(word_at(w, i + 1))) && (start = statement_before(w, from, a)) >= 0 && (!each_turn(w, start, a) || same_word(w, i + 1, "reversed"))) {
        char *name = free_name(w, in_words(w, i + 1, pads_) ? "text" : "list");
        int dots = a + 1;
        while (dots < i && !pair(w, dots, "..")) { if (strchr("([{", w->w[dots].k)) dots = closing(w, dots, i); dots++; }
        bool range_ = sign(w, a, '(') && closing(w, a, i) == i - 1 && dots < i; /* (0..n).reversed() */
        char *each = free_name(w, "n");
        Habit before = {before_at, before_at, range_ ? fmt("%s=[%s for %s in %s];", name, each, each, part(w, a + 1, i - 1)) : fmt("%s=%s;", name, part(w, a, i))};
        ADD(habits_, nhabits, before);
        cut_words(w, a, i, name);
        return true;
      }
    }
    if (sign(w, i, '.') && (in_words(w, i + 1, index_) || in_words(w, i + 1, last_)) && sign(w, i + 2, '(')) { /* n=s.IndexOf("x")+1;: place=s.find("x");if(place==null){place=-1;}n=place+1; */
      int c = closing(w, i + 2, end), a = value_start(w, i), k = c + 1, x, y, z;
      while (k < end && strchr("=!<>-", w->w[k].k)) k++;
      if (c >= end || a < from || same_word(w, i - 1, "Array") || (!in_words(w, i + 1, last_) && k > c + 1 && (same_word(w, k, "0") || same_word(w, k, "1"))) || one_value(w, i + 2, c, &x, &y, &z)) continue;
      quiet_ = plain_path(w, a, i) && !calls_in(w, i + 3, c);
      int start = statement_before(w, from, a);
      quiet_ = false;
      if (start < 0 || each_turn(w, start, a)) continue;
      char *name = free_name(w, "place");
      Habit before = {before_at, before_at, fmt("%s=%s.%s%s;if(%s==null){%s=-1;}", name, part(w, a, i), in_words(w, i + 1, last_) ? "find_last" : "find", part(w, i + 2, c + 1), name, name)};
      ADD(habits_, nhabits, before);
      cut_words(w, a, c + 1, name);
      return true;
    }
    static const char *const most_[] = {"max_by", "MaxBy", "maxBy", "max_by_key", 0}, *const least_[] = {"min_by", "MinBy", "minBy", "min_by_key", 0};
    bool best_ = in_words(w, i + 1, most_) || in_words(w, i + 1, least_);
    bool found_ = in_words(w, i + 1, finds_) || same_word(w, i + 1, "LastOrDefault") || same_word(w, i + 1, "last_or_default") || best_, place_ = in_words(w, i + 1, places_), sum_ = in_words(w, i + 1, sums_);
    if (!sign(w, i, '.') || !(found_ || place_ || sum_) || !sign(w, i + 2, '(')) continue;
    static const char *const zero_[] = {"FirstOrDefault", "SingleOrDefault", "Find", "first_or_default", 0}, *const ends_[] = {"LastOrDefault", "last_or_default", 0}, *const none_[] = {"FirstOrDefault", "SingleOrDefault", "LastOrDefault", "first_or_default", "single_or_default", "last_or_default", 0}; /* C#: 0 where a list of numbers has none */
    int o = i + 2, c = closing(w, o, end), a = value_start(w, i), p, q, body, stop = c, lo = o;
    char *begin = 0;
    if (c >= end || a < from) continue;
    if (c != o + 1 && in_words(w, i + 1, ends_)) continue;
    if (c == o + 1 && in_words(w, i + 1, none_)) { /* xs.FirstOrDefault() */
      int start = statement_before(w, from, a);
      if (start < 0 || each_turn(w, start, a)) continue;
      bool path = plain_path(w, a, i);
      char *of = part(w, a, i), *list = path ? of : free_name(w, "list"), *name = free_name(w, "found");
      bool asked_null = false; /* var top=keys.FirstOrDefault();if(top==null): the key of a group, and no number of a list */
      for (int k = start; k < i; k++) if (sign(w, k, 'a') && sign(w, k + 1, '=') && !sign(w, k + 2, '=')) for (int m = i; m + 3 < end && !asked_null; m++) asked_null = same_word(w, m, word_at(w, k)) && !of_it(w, m) && (pair(w, m + 1, "==") || pair(w, m + 1, "!=")) && same_word(w, m + 3, "null");
      Habit before = {before_at, before_at, fmt("%s%s=null;if(%s.length()>0){%s=%s[%s];}%s", path ? "" : fmt("%s=%s;", list, of), name, list, name, list, in_words(w, i + 1, ends_) ? fmt("%s.length()-1", list) : "0", asked_null ? "" : fmt("%s=%s.GetValueOrDefault();", name, name))};
      ADD(habits_, nhabits, before);
      cut_words(w, a, c + 1, name);
      return true;
    }
    if (sum_) { /* reduce((sum,x)=>sum+x,0)  Aggregate(0,(sum,x)=>sum+x) */
      int z = c;
      for (int k = o + 1; k < c; k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, c); else if (sign(w, k, ',')) z = k; }
      if (z >= c) continue;
      if (sign(w, z + 1, '(') || find_sign(w, z + 1, c, '=') < c) begin = part(w, o + 1, z), lo = z;
      else begin = part(w, z + 1, c), stop = z;
    }
    if (!one_value(w, lo, stop, &p, &q, &body) || (sum_ ? !q : q)) continue;
    if (sign(w, body, '{')) {
      if (closing(w, body, stop) != stop - 1 || !same_word(w, body + 1, "return") || find_sign(w, body, stop - 1, ';') != stop - 2) continue;
      body += 2;
      stop -= 2;
    }
    int start = statement_before(w, from, a);
    if (start < 0 || each_turn(w, start, a) || (place_ && !plain_path(w, a, i))) continue;
    char *x = word_at(w, sum_ ? q : p), *of = part(w, a, i), *when = part(w, body, stop);
    int y = its_name(w, start);
    bool own = sign(w, y, 'a') && sign(w, y + 1, '=') && a == y + 2 && sign(w, c + 1, ';') && !word_in(w, a, i, word_at(w, y)) && !word_in(w, o, c, word_at(w, y));
    char *name = own ? word_at(w, y) : free_name(w, place_ ? "place" : sum_ ? "result" : "found"), *made;
    if (sum_) made = fmt("%s=%s;for(%s in %s){%s=%s;}", name, begin, x, of, name, named_anew(when, word_at(w, p), name));
    else if (place_) { char *at = free_name(w, "i"); made = fmt("%s=-1;for(%s in 0..%s.length()){%s=%s[%s];if(%s){%s=%s;break;}}", name, at, of, x, of, at, when, name, at); }
    else if (best_) { /* the first of those with the highest one */
      char *key = free_name(w, "best"), *list = plain_path(w, a, i) ? of : free_name(w, "list"), *new_key = free_name(w, "key");
      if (word_in(w, body, stop, name)) continue;
      made = fmt("%s%s=%s[0];%s=%s;for(%s in %s){%s=%s;if(%s%c%s){%s=%s;%s=%s;}}", list == of ? "" : fmt("%s=%s;", list, of), name, list, key, named_anew(when, x, name), x, list, new_key, when, new_key, in_words(w, i + 1, most_) ? '>' : '<', key, key, new_key, name, x);
    }
    else made = fmt("%s=null;for(%s in %s){if(%s){%s=%s;break;}}%s", name, x, of, when, name, x, in_words(w, i + 1, zero_) ? fmt("%s=%s.GetValueOrDefault();", name, name) : "");
    if (own) { cut_words(w, start, c + 2, made); return true; }
    Habit before = {before_at, before_at, made};
    ADD(habits_, nhabits, before);
    cut_words(w, a, c + 1, name);
    return true;
  }
  return false;
}
static char *zero_format(const char *f, int n) { /* C#: 000 is D3, 0.00 is F2, #,##0 is N0. of a float only nearly: 0.00 rounds a half away from 0, F2 to the even digit. 0: something else */
  int thousands = !strncmp(f, "#,##0", 5) ? 5 : 0, whole = 0, parts_ = 0, at = thousands;
  while (!thousands && at < n && f[at] == '0') at++, whole++;
  if (at < n && f[at] == '.') for (at++; at < n && f[at] == '0'; at++) parts_++;
  if (at != n || !(thousands || whole) || (parts_ && whole > 1) || f[n - 1] == '.') return 0;
  return whole > 1 ? fmt("D%d", whole) : fmt("%c%d", thousands ? 'N' : 'F', parts_);
}
static char *own_format(const char *f, int n) { /* .2f: F2. 05d: D5. >8: ,8. <8.1f: ,-8:F1. 0: it is one of ours, or unknown */
  int i = 0, wide_ = 0, exact = -1, start;
  bool left = false, zeros = false;
  char x[64];
  if (n < 1 || n > 40) return 0;
  char *zeros_ = zero_format(f, n);
  if (zeros_ && zeros_[0] == 'D') return fmt(":%s", zeros_);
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
  else if (wide_ && !kind && start == 0) return 0; /* {x:5}: a number to the right, a text to the left. mend_width knows which it is */
  else if (wide_) snprintf(x, sizeof x, ",%s%d", left || (kind == 's' && start == 0) ? "-" : "", wide_);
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
    if (!in && s[k] == '\\') { k = escape_end(s, k) - 1; continue; }
    if (in && quoted_end(s, k) > k) { k = quoted_end(s, k); continue; }
    if (in && s[k] == '"') { k = text_end(s, k - (s[k - 1] == '$')) - 1; continue; }
    if (s[k] == '{' && !in++) lo = k + 1;
    if (s[k] == '}' && in && !--in) {
      Words part_ = words_within(s, lo, k);
      int colon = find_sign(&part_, 0, part_.n, ':');
      char *whole = part_.n == 1 && sign(&part_, 0, '"') && s[part_.w[0].from] == '$' ? inner_value(s + part_.w[0].from, part_.w[0].to - part_.w[0].from) : 0;
      if (whole) { Habit h = {lo, k, whole}; ADD(habits_, nhabits, h); continue; }
      if (part_.n == 1 && sign(&part_, 0, '"') && part_.w[0].to > part_.w[0].from + 2) { /* {$"{a}-"} and {"-"} in a text: only what is in them */
        int from_ = part_.w[0].from, to_ = part_.w[0].to;
        Buf b = {0};
        put(&b, "");
        if (s[from_] == '$') put_n(&b, s + from_ + 2, (size_t)(to_ - from_ - 3));
        else for (int m = from_ + 1; m < to_ - 1; m++) { if (strchr("{}", s[m])) put_n(&b, s + m, 1); put_n(&b, s + m, 1); }
        Habit h = {lo - 1, k + 1, b.p};
        if (s[from_] == '$' || !strstr(slice(s, from_, to_), "\\u")) { ADD(habits_, nhabits, h); continue; }
      }
      if (k - lo >= 3 && s[lo] == '\'' && s[k - 1] == '\'' && (k - lo == 3 || s[lo + 1] == '\\')) { /* {','} in a text: the sign itself */
        char *sign_ = slice(s, lo + 1, k - 1);
        Habit h = {lo - 1, k + 1, eq(sign_, "\"") ? "\\\"" : eq(sign_, "\\'") ? "'" : eq(sign_, "{") ? "{{" : eq(sign_, "}") ? "}}" : sign_};
        ADD(habits_, nhabits, h);
        continue;
      }
      char *format = colon < part_.n && find_sign(&part_, 0, colon, '?') >= colon ? own_format(s + part_.w[colon].to, k - part_.w[colon].to) : 0;
      if (format) { Habit h = {part_.w[colon].from, k, format}; ADD(habits_, nhabits, h); part_.n = colon; }
      Words *was_in = text_in;
      text_in = w;
      if (part_.n && !bit_signs(&part_, 0, part_.n) && !with_null(&part_, 0, part_.n)) small_habits(&part_, 0, part_.n);
      text_in = was_in;
    }
  }
}
static bool in_list(Words *w, int i, int from) { /* is the innermost bracket around it a [ ? */
  for (int depth = 0; --i >= from;) {
    if (strchr(")]}", w->w[i].k)) depth++;
    else if (strchr("([{", w->w[i].k) && !depth--) return sign(w, i, '[');
    else if (sign(w, i, ';') && !depth) return false;
  }
  return false;
}
static char *numbered(Words *w, int o, int end) { /* ("{0} {1:F2}",a,b), its ( at o: $"{a} {b:F2}". 0: it is something else */
  int c = closing(w, o, end), from_[10], to_[10], n = 0;
  if (c >= end || !sign(w, o + 1, '"') || w->s[w->w[o + 1].from] != '"' || !sign(w, o + 2, ',')) return 0;
  for (int k = o + 3; k < c && n < 10;) { from_[n] = k; k = find_sign(w, k, c, ','); to_[n++] = k++; }
  char *s = word_at(w, o + 1);
  Buf b = {0};
  put(&b, "$");
  for (int k = 0; s[k]; k++) {
    if (s[k] == '{' && isdigit((unsigned char)s[k + 1]) && s[k + 1] - '0' < n && strchr(",:}", s[k + 2])) { int m = s[++k] - '0'; char *x = part(w, from_[m], to_[m]); put(&b, fmt("{%s", has_signs(w, from_[m], to_[m]) ? fmt("(%s)", x) : x)); continue; }
    if (s[k] == '{' && s[k + 1] != '{' && !(k && s[k - 1] == '{')) return 0;
    put_n(&b, s + k, 1);
  }
  return n ? b.p : 0;
}
static bool is_asked(Words *w, int i, int from) { /* bool gone=m.Remove(k); and if(m.Remove(k)): the answer of the call whose . is at i is used */
  int c = closing(w, i + 2, w->n), a = i;
  while (a > from && !strchr("{};", w->w[a - 1].k)) { a--; if (strchr(")]}", w->w[a].k)) { int deep = 1; while (a > from && deep) { a--; deep += strchr(")]}", w->w[a].k) ? 1 : strchr("([{", w->w[a].k) ? -1 : 0; } } }
  if (!sign(w, c + 1, ';')) return true;
  for (int k = a; k < i; k++) if (same_word(w, k, "void")) return false;
  if (same_word(w, a, "if") || same_word(w, a, "for") || same_word(w, a, "foreach") || same_word(w, a, "while")) a = closing(w, a + 1, w->n) + 1;
  if (same_word(w, a, "else")) a++;
  for (int k = a; k < i; k++) if (sign(w, k, '=') || same_word(w, k, "return")) return true;
  return false;
}
static bool alike_(Words *w, int i, const char *name) { return sign(w, i, 'a') && (same_word(w, i, name) || eq(small_name(word_at(w, i)), small_name(name))); }
static bool asked_null(Words *w, int k) { /* ==null  !=null  =null  ??x  ?.f() */
  return (sign(w, k, '=') || (sign(w, k, '!') && sign(w, k + 1, '=')) ? same_word(w, k + 1 + sign(w, k + 1, '='), "null") : same_word(w, k, "is") ? same_word(w, k + 1, "null") || same_word(w, k + 2, "null") : pair(w, k, "??") || pair(w, k, "?."));
}
static bool null_places_of(Words *w, const char *name, int deep) { /* does the program ask whether a place of it is null? */
  for (int k = 0; k < w->n; k++) {
    if (!alike_(w, k, name)) continue;
    if (sign(w, k + 1, '[')) {
      int z = closing(w, k + 1, w->n) + 1;
      if (asked_null(w, z) || (same_word(w, k - 2 - 2 * sign(w, k - 1, '.'), "null") && sign(w, k - 1 - 2 * sign(w, k - 1, '.'), '='))) return true;
      int a = k;
      while (sign(w, a - 1, '.') && sign(w, a - 2, 'a')) a -= 2;
      if (sign(w, z, ';') && sign(w, a - 1, '=') && sign(w, a - 2, 'a')) for (int m = 0; m < w->n; m++) if (alike_(w, m, word_at(w, a - 2)) && asked_null(w, m + 1)) return true; /* var x=owner[i];if(x==null) */
    }
    if (sign(w, k + 1, '.') && sign(w, k + 3, '(') && word_in(w, k + 3, closing(w, k + 3, w->n), "null")) return true; /* owner.Any(x=>x==null) */
    if (sign(w, k + 1, ')') && same_word(w, k - 1, "in") && sign(w, k - 2, 'a')) for (int m = k; m < w->n; m++) if (alike_(w, m, word_at(w, k - 2)) && asked_null(w, m + 1)) return true;
    if (deep < 2 && strchr("(,", k ? w->w[k - 1].k : ';') && strchr(",)", k + 1 < w->n ? w->w[k + 1].k : ';')) for (int m = 1; m + 4 < w->n; m++) /* fill(owner): static void Fill(string[] cells) */
      if (same_word(w, m, "string") && strchr("(,", w->w[m - 1].k) && sign(w, m + 1, '[') && sign(w, m + 2, ']') && sign(w, m + 3, 'a') && !alike_(w, m + 3, name) && null_places_of(w, word_at(w, m + 3), deep + 1)) return true;
  }
  return false;
}
static bool null_places(Words *w, int i) { /* Owner=new string[n]: the places of C# are null. "" does the same, as long as nobody asks */
  if (around_w) w = around_w;
  else if (sign(w, i - 1, '=') || sign(w, i - 1, ':')) return sign(w, i - 2, 'a') && null_places_of(w, word_at(w, i - 2), 0);
  return false;
}
static void small_habits(Words *w, int from, int end) { /* words and signs that mean the same everywhere */
  static const char *const nothing[] = {"None", "nil", "nullptr", "NULL", "undefined", "Null", 0}, *const yes[] = {"True", "TRUE", 0}, *const no[] = {"False", "FALSE", 0}, *const fixed[] = {"const", "final", "readonly", 0};
  for (int i = from; i < end; i++) {
    if (sign(w, i, ',') && (sign(w, i + 1, ']') || sign(w, i + 1, ')')) && i > from && !strchr("([,", w->w[i - 1].k)) { cut_words(w, i, i + 1, ""); continue; } /* [1,2,] */
    if (sign(w, i, '!') && i > from && strchr("a)]", w->w[i - 1].k) && w->w[i - 1].to == w->w[i].from && i + 1 < end && strchr(".;),]+-*/", w->w[i + 1].k)) { cut_words(w, i, i + 1, ""); continue; } /* find(3)!.name: what may be null is still said */
    if (same_word(w, i, "Map") && sign(w, i + 1, '<') && i > from && strchr("=(,:", w->w[i - 1].k) && type_end(w, i, end) > i + 1 && sign(w, type_end(w, i, end), '{')) { cut_words(w, i, type_end(w, i, end), ""); continue; } /* m=Map<string,int>{"a":1}; */
    if (sign(w, i, ',') && ((same_word(w, i + 1, "Encoding") && sign(w, i + 2, '.') && same_word(w, i + 3, "UTF8") && sign(w, i + 4, ')')) || (same_word(w, i + 1, "new") && same_word(w, i + 2, "UTF8Encoding") && sign(w, i + 3, '(') && sign(w, closing(w, i + 3, w->n) + 1, ')')))) { int z = sign(w, i + 4, ')') && sign(w, i + 2, '.') ? i + 4 : closing(w, i + 3, w->n) + 1; cut_words(w, i, z, ""); i = z - 1; continue; } /* File.ReadAllText(p,Encoding.UTF8): there is no other */
    if (same_word(w, i, "Console") && same_word(w, i + 2, "Error") && same_word(w, i + 4, "Write") && sign(w, i + 5, '(')) { /* Console.Error.Write("cannot read "+p+"\n") */
      int c = closing(w, i + 5, end), t = c - 1;
      char *text = c < end && sign(w, t, '"') ? word_at(w, t) : "";
      size_t n = strlen(text);
      if (n >= 4 && !strcmp(text + n - 3, "\\n\"") && text[n - 4] != '\\' && !strstr(text, "{0")) {
        bool only = n == 4 && *text == '"' && sign(w, t - 1, '+');
        cut_words(w, i, c + 1, fmt("Console.Error.WriteLine(%s%s)", part(w, i + 6, only ? t - 1 : t), only ? "" : fmt("%.*s\"", (int)n - 3, text))); /* in one piece: half of it would be wrong */
        i = c;
        continue;
      }
    }
    if (same_word(w, i, "Console") && sign(w, i + 1, '.')) { /* Console.WriteLine("{0}: {1}",a,b) */
      int o = path_end(w, i) + 1, c = sign(w, o, '(') ? closing(w, o, end) : end;
      char *text = c < end && (same_word(w, o - 1, "WriteLine") || same_word(w, o - 1, "Write")) ? numbered(w, o, end) : 0;
      if (text) { cut_words(w, o + 1, c, text); i = c; continue; }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "Reverse") || same_word(w, i + 1, "reverse")) && sign(w, i + 2, '(') && sign(w, i + 3, ')') && i > from) { /* xs.Distinct().Reverse() as a value */
      int a = value_start(w, i);
      if ((a > from ? !strchr(";{}", w->w[a - 1].k) : a == from && !sign(w, i + 4, ';')) && !own_function(w, word_at(w, i + 1))) { cut_words(w, i + 1, i + 2, "reversed"); i += 3; continue; }
    }
    if ((same_word(w, i, "sorted") || same_word(w, i, "reversed")) && sign(w, i + 1, '(') && !of_it(w, i) && !own_function(w, word_at(w, i))) { /* sorted(xs): xs.sorted() */
      int c = closing(w, i + 1, end), r = same_word(w, i + 2, "range") && sign(w, i + 3, '(') ? find_sign(w, i + 4, c - 1, ',') : 0;
      if (c < end && value_end(w, i + 2, c) == c && !sign(w, i + 2, '0')) {
        char *of = part(w, i + 2, c), *each = free_name(w, "n");
        if (r) of = r == c - 1 ? fmt("[%s for %s in 0..%s]", each, each, part(w, i + 4, r)) : find_sign(w, r + 1, c - 1, ',') == c - 1 ? fmt("[%s for %s in %s..%s]", each, each, part(w, i + 4, r), part(w, r + 1, c - 1)) : 0;
        if (of) { cut_words(w, i, c + 1, fmt("%s.%s()", of, word_at(w, i))); i = c; continue; }
      }
    }
    bool begins = i == from || strchr("(,[={;}:?|&<>!", w->w[i - 1].k) || same_word(w, i - 1, "return") || same_word(w, i - 1, "in"), ends = i + 1 >= end || strchr(";,)]}|&=!?", w->w[i + 1].k);
    if ((same_word(w, i, "for") || same_word(w, i, "foreach")) && sign(w, i + 1, '(') && i > from && in_list(w, i, from)) { /* [x*2 for(x in xs)] */
      int c = closing(w, i + 1, end), in = i + 2;
      while (in < c && !same_word(w, in, "in") && !same_word(w, in, "of")) in++;
      if (c < end && in < c && in > i + 2 && sign(w, in - 1, 'a')) { cut_words(w, i, in + 1, fmt("for %s in ", word_at(w, in - 1))); cut_words(w, c, c + 1, " "); i = in; continue; }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "match") || same_word(w, i + 1, "Match") || same_word(w, i + 1, "IsMatch") || same_word(w, i + 1, "Matches")) && sign(w, i + 2, '(') && !own_function(w, word_at(w, i + 1))) { /* pattern.match(s) */
      cut_words(w, i + 1, i + 2, same_word(w, i + 1, "IsMatch") ? "is_in" : same_word(w, i + 1, "Matches") ? "find_all" : "find");
      i += 2;
      continue;
    }
    if ((sign(w, i, ',') || sign(w, i, '(')) && (same_word(w, i + 1, "StringComparer") || same_word(w, i + 1, "StringComparison") || same_word(w, i + 1, "CultureInfo")) && sign(w, i + 2, '.') && (same_word(w, i + 3, "Ordinal") || same_word(w, i + 3, "InvariantCulture")) && sign(w, i + 4, ')')) { /* xs.OrderBy(x=>x.name,StringComparer.Ordinal): it is so anyway */
      bool all_ = sign(w, i, '(');
      cut_words(w, i + all_, i + 4, "");
      i += 4;
      continue;
    }
    if (same_word(w, i, "range") && sign(w, i + 1, '(') && i > from && strchr("(,=[", w->w[i - 1].k) && !own_function(w, "range")) { /* list(range(4)): [n for n in 0..4] */
      int c = closing(w, i + 1, end), z = find_sign(w, i + 2, c, ',');
      if (c < end && c > i + 2 && (z >= c || find_sign(w, z + 1, c, ',') >= c)) {
        bool list = same_word(w, i - 2, "list") && sign(w, i - 1, '(') && sign(w, c + 1, ')');
        char *each = free_name(w, "n");
        cut_words(w, i - 2 * list, c + 1 + list, fmt("[%s for %s in %s..%s]", each, each, z < c ? part(w, i + 2, z) : "0", part(w, z < c ? z + 1 : i + 2, c)));
        i = c + list;
        continue;
      }
    }
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { int was = nhabits; inside_text(w, i); if (nhabits > was) continue; }
    if ((begins || sign(w, i - 1, '+')) && sign(w, i, '"') && sign(w, i + 1, '*') && value_end(w, i + 2, end) > i + 2) { int e = value_end(w, i + 2, end); cut_words(w, i, e, fmt("[%s for it in 0..%s].join(\"\")", word_at(w, i), bare_(w, i + 2, e))); i = e - 1; continue; } /* "-"*9 */
    if (begins && !sign(w, i, '}') && !sign(w, i, ';')) { int p = added_up(w, i, end); if (p > i) { i = p - 1; continue; } }
    if (begins && ends && (in_words(w, i, nothing) || in_words(w, i, yes) || in_words(w, i, no)) && !(sign(w, i + 1, '=') && !pair(w, i + 1, "=="))) { cut_words(w, i, i + 1, in_words(w, i, nothing) ? "null" : in_words(w, i, yes) ? "true" : "false"); continue; }
    if ((pair(w, i, "==") || pair(w, i, "!=")) && sign(w, i + 2, '=') && w->w[i + 1].to == w->w[i + 2].from) { cut_words(w, i, i + 3, sign(w, i, '!') ? "!=" : "=="); i += 2; continue; }
    if ((same_word(w, i, "char") || same_word(w, i, "Char")) && sign(w, i + 1, '.') && sign(w, i + 3, '(') && !of_it(w, i)) { /* char.IsDigit(c) */
      static const char *const known[][2] = {{"IsDigit", "%s.is_digit()"}, {"IsLetter", "%s.is_letter()"}, {"IsWhiteSpace", "%s.is_space()"}, {"ToUpper", "%s.upper()"}, {"ToLower", "%s.lower()"}, {"ToUpperInvariant", "%s.upper()"}, {"ToLowerInvariant", "%s.lower()"}, {"IsUpper", "(%s!=%s.lower())"}, {"IsLower", "(%s!=%s.upper())"}, {"IsLetterOrDigit", "(%s.is_letter()||%s.is_digit())"}};
      int c = closing(w, i + 3, end);
      char *x = part(w, i + 4, c), *new_ = 0;
      if (c < end && value_end(w, i + 4, c) == c) for (size_t k = 0; k < sizeof known / sizeof *known; k++) if (same_word(w, i + 2, known[k][0])) new_ = fmt(known[k][1], x, x);
      if (new_) { cut_words(w, i, c + 1, new_); i = c; continue; }
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '.') && !of_it(w, i)) { /* Console.WriteLine(x) */
      static const char *const known[][2] = {{"Double.Parse", "float.parse"}, {"double.Parse", "float.parse"}, {"float.Parse", "float.parse"}, {"long.Parse", "int.parse"}, {"int.Parse", "int.parse"}, {"Integer.parseInt", "int.parse"}, {"Number.parseFloat", "float.parse"}, {"Number.parseInt", "int.parse"}, {"Convert.ToInt32", "int.parse"}, {"Convert.ToDouble", "float.parse"}, {"Console.WriteLine", "io.print"}, {"Console.Error.WriteLine", "io.print_error"}, {"console.log", "io.print"}, {"console.error", "io.print_error"}, {"System.out.println", "io.print"}, {"System.err.println", "io.print_error"}, {"Console.ReadLine", "io.read_line"}, {"Console.Write", "io.write"}, {"System.out.print", "io.write"}, {"process.stdout.write", "io.write"}, {"sys.stdout.write", "io.write"}, {"Console.In.ReadToEnd", "io.read_all"}, {"sys.stdin.read", "io.read_all"}, {"Directory.GetCurrentDirectory", "file.current"}, {"os.getcwd", "file.current"}, {"process.cwd", "file.current"}, {"Environment.Exit", "process.exit"}, {"System.exit", "process.exit"}, {"sys.exit", "process.exit"}, {"os.Exit", "process.exit"}, {"os._exit", "process.exit"}};
      int e = path_end(w, i);
      char *path = part(w, i, e + 1), *new_ = 0;
      for (size_t k = 0; k < sizeof known / sizeof *known; k++) if (eq(path, known[k][0])) new_ = fmt("%s", known[k][1]);
      if (same_word(w, i, "Math") && (same_word(w, e, "Pow") || same_word(w, e, "pow")) && sign(w, e + 1, '(') && value_end(w, e + 2, end) > e + 2) { /* there it is always a float */
        int v = value_end(w, e + 2, end);
        bool whole = v == e + 3 && sign(w, e + 2, '0') && !strpbrk(word_at(w, e + 2), ".xeE");
        cut_words(w, i, e + 2, whole ? "math.power(" : "math.power(1.0*");
        if (whole) cut_words(w, e + 2, v, fmt("%s.0", word_at(w, e + 2)));
        i = v - 1;
        continue;
      }
      if (same_word(w, i, "Enumerable") && e == i + 2 && sign(w, e + 1, '(') && closing(w, e + 1, end) < end) { /* Enumerable.Range(1,5) */
        int c = closing(w, e + 1, end), z = find_sign(w, e + 2, c, ',');
        char *lo = part(w, e + 2, z), *n = z < c ? part(w, z + 1, c) : "";
        if (z < c && same_word(w, e, "Range")) { cut_words(w, i, c + 1, eq(lo, "0") ? fmt("[it for it in 0..%s]", n) : fmt("[it for it in %s..%s+%s]", lo, lo, n)); i = c; continue; }
        if (z < c && same_word(w, e, "Repeat")) { cut_words(w, i, c + 1, fmt("[%s for it in 0..%s]", lo, n)); i = c; continue; }
      }
      if (same_word(w, i, "Pattern") && e == i + 2 && sign(w, e + 1, '(') && closing(w, e + 1, end) < end && !own_file("Pattern")) { /* Regex.IsMatch(s,"[0-9]+") */
        static const char *const all[][2] = {{"IsMatch", "is_in"}, {"Match", "find"}, {"Matches", "find_all"}, {"Split", "split"}, {"Replace", "replace"}};
        int c = closing(w, e + 1, end), z = find_sign(w, e + 2, c, ','), y = z < c ? find_sign(w, z + 1, c, ',') : c, u = y < c ? find_sign(w, y + 1, c, ',') : c;
        char *new_ = 0;
        for (size_t k = 0; k < sizeof all / sizeof *all; k++) if (same_word(w, e, all[k][0]) && z < c && z + 1 < y && !same_word(w, z + 1, "new") && u >= c && (k == 4) == (y < c)) new_ = fmt("Pattern(text:%s).%s(%s%s)", part(w, z + 1, y), all[k][1], part(w, e + 2, z), k == 4 ? part(w, y, c) : "");
        if (new_) { cut_words(w, i, c + 1, new_); i = c; continue; }
      }
      if (same_word(w, i, "Array") && e == i + 2 && sign(w, e + 1, '(') && closing(w, e + 1, end) < end && !own_file("Array")) { /* Array.IndexOf(xs,x): xs.IndexOf(x) */
        static const char *const all[] = {"IndexOf", "LastIndexOf", "Find", "FindAll", "FindIndex", "Exists", "ForEach", "Sort", "Reverse", "TrueForAll", 0};
        int c = closing(w, e + 1, end), z = find_sign(w, e + 2, c, ',');
        if (in_words(w, e, all) && value_end(w, e + 2, c) == z) { cut_words(w, i, c + 1, fmt("%s.%s(%s)", part(w, e + 2, z), same_word(w, e, "FindAll") ? "Where" : same_word(w, e, "Exists") ? "Any" : same_word(w, e, "TrueForAll") ? "All" : word_at(w, e), z < c ? part(w, z + 1, c) : "")); i = c; continue; }
      }
      if ((same_word(w, i, "string") || same_word(w, i, "String")) && e == i + 2 && sign(w, e + 1, '(') && closing(w, e + 1, end) < end && (same_word(w, e, "Equals") || same_word(w, e, "Compare") || same_word(w, e, "CompareOrdinal"))) { /* string.Compare(a,b,StringComparison.OrdinalIgnoreCase)<0 */
        int c = closing(w, e + 1, end), z = find_sign(w, e + 2, c, ','), y = z < c ? find_sign(w, z + 1, c, ',') : c, k = c + 1;
        bool equal = same_word(w, e, "Equals"), any_ = y < c && (strstr(part(w, y, c), "IgnoreCase") || same_word(w, y + 1, "true"));
        while (k < end && strchr("=!<>", w->w[k].k)) k++;
        bool asks = !equal && k > c + 1 && same_word(w, k, "0"), not_ = equal && sign(w, i - 1, '!');
        if (z < c && !equal && !asks && k == c + 1 && plain_path(w, e + 2, z) && plain_path(w, z + 1, y)) { /* return string.CompareOrdinal(a,b); */
          char *l = fmt("%s%s", part(w, e + 2, z), any_ ? ".lower()" : ""), *r = fmt("%s%s", part(w, z + 1, y), any_ ? ".lower()" : "");
          cut_words(w, i, c + 1, fmt("(%s<%s?-1:%s>%s?1:0)", l, r, l, r));
          i = c;
          continue;
        }
        if (z < c && (equal || asks)) {
          const char *lower = any_ ? ".lower()" : "";
          int stop = asks ? k + 1 : c + 1;
          char *new_ = fmt("%s%s%s%s%s", part(w, e + 2, z), lower, asks ? part(w, c + 1, k) : not_ ? "!=" : "==", part(w, z + 1, y), lower);
          cut_words(w, i - not_, stop, stands_alone(w, i - not_, stop) ? new_ : fmt("(%s)", new_));
          i = stop - 1;
          continue;
        }
      }
      if ((same_word(w, i, "string") || same_word(w, i, "String")) && e == i + 2 && sign(w, e + 1, '(') && closing(w, e + 1, end) < end && (same_word(w, e, "IsNullOrEmpty") || same_word(w, e, "IsNullOrWhiteSpace"))) {
        int c = closing(w, e + 1, end);
        char *x = part(w, e + 2, c);
        if (plain_path(w, e + 2, c)) { bool not_ = sign(w, i - 1, '!'); cut_words(w, i - not_, c + 1, fmt(not_ ? "(%s!=null&&%s%s!=\"\")" : "(%s==null||%s%s==\"\")", x, x, same_word(w, e, "IsNullOrEmpty") ? "" : ".trim()")); i = c; continue; }
        if (value_end(w, e + 2, c) == c) { /* one of a call: it is computed once */
          static const char *const texts_[] = {"Trim", "TrimStart", "TrimEnd", "Replace", "ToUpper", "ToLower", "ToUpperInvariant", "ToLowerInvariant", "Substring", "ToString", "PadLeft", "PadRight", "trim", "trim_start", "trim_end", "replace", "upper", "lower", "join", "text", "repeat", 0};
          int o = c - 1;
          bool not_ = sign(w, i - 1, '!'), sure = c == e + 3 && sign(w, e + 2, '"');
          while (sign(w, c - 1, ')') && o > e + 2 && !(sign(w, o, '(') && closing(w, o, end) == c - 1)) o--;
          if (o > e + 3 && o < c - 1 && sign(w, o - 2, '.') && in_words(w, o - 1, texts_)) sure = true;
          cut_words(w, i - not_, c + 1, fmt("(%s%s%s%s%s\"\")", sure ? "" : "(", x, sure ? "" : "??\"\")", same_word(w, e, "IsNullOrEmpty") ? "" : ".trim()", not_ ? "!=" : "=="));
          i = c;
          continue;
        }
      }
      if (same_word(w, i, "Math") && e == i + 2 && (same_word(w, e, "Round") || same_word(w, e, "round")) && sign(w, e + 1, '(') && closing(w, e + 1, end) < end) { /* in C# 2.5 becomes 2, in JavaScript 3 and -2.5 becomes -2 */
        int c = closing(w, e + 1, end), z = find_sign(w, e + 2, c, ','), y = z < c ? find_sign(w, z + 1, c, ',') : c;
        bool away = z < c && same_word(w, y < c ? y + 1 : z + 1, "MidpointRounding"), places = z < c && !same_word(w, z + 1, "MidpointRounding"), script = same_word(w, e, "round");
        bool cast_ = sign(w, i - 1, ')') && same_word(w, i - 2, "int") && sign(w, i - 3, '(');
        char *x = part(w, e + 2, z), *f = away ? "math.round" : "math.round_even", *ten = "";
        if (away && !same_word(w, y < c ? y + 3 : z + 3, "AwayFromZero")) f = 0;
        bool bare = value_end(w, e + 2, z) == z;
        if (places) for (int n = z + 2 == (y < c ? y : c) && sign(w, z + 1, '0') ? atoi(word_at(w, z + 1)) : 99; f && n; n--) { if (n > 15) f = 0; else ten = fmt("%s0", ten); }
        if (f && z > e + 2) {
          char *r = script ? fmt(bare ? "math.floor(%s+0.5)" : "math.floor((%s)+0.5)", x) : !*ten ? fmt(cast_ ? "%s(%s)" : "1.0*%s(%s)", f, x) : fmt(bare ? "%s(%s*1%s.0)/1%s.0" : "%s((%s)*1%s.0)/1%s.0", f, x, ten, ten);
          if (cast_ && *ten) { cut_words(w, i, c + 1, fmt("(%s)", r)); i = c; continue; } /* (int)Math.Round(x,1) */
          bool alone_ = stands_alone(w, i, c + 1) || script || cast_ || (!*ten && !strchr("/%", c + 1 < end ? w->w[c + 1].k : ';'));
          if (cast_ && !*ten) cut_words(w, i - 3, c + 1, r); else cut_words(w, i, c + 1, alone_ ? r : fmt("(%s)", r));
          i = c;
          continue;
        }
      }
      if (same_word(w, i, "Enum") && e == i + 2 && (same_word(w, e, "GetValues") || same_word(w, e, "GetNames"))) { /* Enum.GetValues(typeof(Level)) Enum.GetValues<Level>() */
        int o = e + 1, c = 0;
        char *type = 0;
        if (sign(w, o, '(') && same_word(w, o + 1, "typeof") && sign(w, o + 2, '(')) { c = closing(w, o, end); type = part(w, o + 3, closing(w, o + 2, end)); }
        else if (sign(w, o, '<')) { c = find_sign(w, o, end, '('); type = c + 1 < end && sign(w, c - 1, '>') ? part(w, o + 1, c - 1) : 0; c++; }
        if (type && c < end) {
          int a = i;
          if (sign(w, a - 1, ')')) { int k = a - 1; while (k > from && !sign(w, k, '(')) k--; if (sign(w, k, '(') && (sign(w, k + 1, 'a') || sign(w, k + 1, '['))) a = k; } /* (Level[]) */
          cut_words(w, a, c + 1, same_word(w, e, "GetNames") ? fmt("[$\"{it}\" for it in %s.values()]", type) : fmt("%s.values()", type));
          i = c;
          continue;
        }
      }
      if (same_word(w, i, "Math") && e == i + 2 && !same_word(w, e, "Round") && !same_word(w, e, "round")) new_ = fmt("math.%s", small_name(word_at(w, e)));
      if (new_ && sign(w, e + 1, '(') && !own_file(word_at(w, i))) { if (sign(w, e + 2, ')') && !strncmp(new_, "io.print", 8)) cut_words(w, i, e + 3, fmt("%s(\"\")", new_)); else cut_words(w, i, e + 1, new_); i = e; continue; }
      if ((eq(path, "io.print") || eq(path, "io.print_error")) && sign(w, e + 1, '(') && sign(w, e + 2, ')')) { cut_words(w, e + 1, e + 3, "(\"\")"); i = e + 2; continue; }
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from && closing(w, i + 2, end) < end) { /* s.PadLeft(5)  x.ToString("F2") */
      static const char *const left_[] = {"PadLeft", "pad_left", "padStart", "rjust", 0}, *const right_[] = {"PadRight", "pad_right", "padEnd", "ljust", 0};
      int c = closing(w, i + 2, end), a = value_start(w, i);
      bool l = in_words(w, i + 1, left_), r = in_words(w, i + 1, right_), number_ = c > i + 3 && find_sign(w, i + 3, c, ',') >= c && !strpbrk(part(w, i + 3, c), "\"'?");
      char *f = c == i + 4 && sign(w, i + 3, '"') ? word_at(w, i + 3) : "";
      bool format = (same_word(w, i + 1, "ToString") || same_word(w, i + 1, "to_string")) && strlen(f) > 2 && strchr("FDXxN", f[1]) && strspn(f + 2, "0123456789") == strlen(f) - 3;
      if (!format && (same_word(w, i + 1, "ToString") || same_word(w, i + 1, "to_string")) && strlen(f) > 2 && strchr("0#", f[1])) format = zero_format(f + 1, (int)strlen(f) - 2) != 0; /* x.ToString("0.00") */
      if (a >= from && ((l || r) ? number_ : format)) { cut_words(w, a, c + 1, format ? fmt("$\"{%s:%s}\"", part(w, a, i), slice(f, 1, (int)strlen(f) - 1)) : fmt(c == i + 4 ? "$\"{%s,%s%s}\"" : "$\"{%s,%s(%s)}\"", part(w, a, i), r ? "-" : "", part(w, i + 3, c))); i = c; continue; }
    }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"AddRange", "add_range", "extend", "addAll", "add_all", "extend_from_slice", 0}) && sign(w, i + 2, '(') && closing(w, i + 2, end) + 1 < end && sign(w, closing(w, i + 2, end) + 1, ';') && value_start(w, i) >= from) { /* xs.AddRange(ys); */
      int a = value_start(w, i), c = closing(w, i + 2, end);
      if ((a == from || strchr(";{}", w->w[a - 1].k)) && plain_path(w, a, i) && strcmp(part(w, a, i), part(w, i + 3, c)) && value_end(w, i + 3, c) == c) { char *it = free_name(w, "item"); cut_words(w, a, c + 2, fmt("for(%s in %s){%s.push(%s);}", it, part(w, i + 3, c), part(w, a, i), it)); i = c + 1; continue; }
    }
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"UnionWith", "IntersectWith", "ExceptWith", "intersection_update", "difference_update", 0}) && sign(w, i + 2, '(') && closing(w, i + 2, end) + 1 < end && sign(w, closing(w, i + 2, end) + 1, ';') && value_start(w, i) >= from) { /* seen.UnionWith(other); */
      int a = value_start(w, i), c = closing(w, i + 2, end);
      if ((a == from || strchr(";{}", w->w[a - 1].k)) && plain_path(w, a, i) && plain_path(w, i + 3, c) && strcmp(part(w, a, i), part(w, i + 3, c))) {
        char *it = free_name(w, "item"), *mine = part(w, a, i), *other = part(w, i + 3, c);
        cut_words(w, a, c + 2, same_word(w, i + 1, "UnionWith") ? fmt("for(%s in %s){%s.add(%s);}", it, other, mine, it) : same_word(w, i + 1, "ExceptWith") || same_word(w, i + 1, "difference_update") ? fmt("for(%s in %s){%s.remove(%s);}", it, other, mine, it) : fmt("for(%s in %s.clone()){if(!%s.contains(%s)){%s.remove(%s);}}", it, mine, other, it, mine, it));
        i = c + 1;
        continue;
      }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "Equals") || same_word(w, i + 1, "equals")) && sign(w, i + 2, '(') && closing(w, i + 2, end) < end && value_start(w, i) >= from && !same_word(w, i - 1, "string") && !same_word(w, i - 1, "String")) { /* a.Equals(b,StringComparison.OrdinalIgnoreCase) */
      int a = value_start(w, i), c = closing(w, i + 2, end), z = find_sign(w, i + 3, c, ',');
      bool any_ = z < c && same_word(w, z + 1, "StringComparison"), not_ = a > from && sign(w, a - 1, '!');
      if ((z >= c || any_) && !(z >= c && same_word(w, a, "this"))) {
        const char *lower = any_ && strstr(part(w, z, c), "IgnoreCase") ? ".lower()" : "";
        char *new_ = fmt("%s%s%s%s%s", part(w, a, i), lower, not_ ? "!=" : "==", part(w, i + 3, z), lower);
        cut_words(w, a - not_, c + 1, stands_alone(w, a - not_, c + 1) ? new_ : fmt("(%s)", new_));
        i = c;
        continue;
      }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "Any") || same_word(w, i + 1, "any")) && sign(w, i + 2, '(') && sign(w, i + 3, ')') && i > from && value_start(w, i) >= from) { /* xs.Any() */
      int a = value_start(w, i);
      bool not_ = a > from && sign(w, a - 1, '!');
      cut_words(w, a - not_, i + 4, fmt(stands_alone(w, a - not_, i + 4) ? "%s.length()%s0" : "(%s.length()%s0)", part(w, a, i), not_ ? "==" : ">"));
      i += 3;
      continue;
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "HasValue") || (same_word(w, i + 1, "Success") && !own_field(w, "Success"))) && !sign(w, i + 2, '(') && i > from && value_start(w, i) >= from) {
      int a = value_start(w, i);
      bool not_ = a > from && sign(w, a - 1, '!');
      char *new_ = fmt("%s%s=null", part(w, a, i), not_ ? "=" : "!");
      cut_words(w, a - not_, i + 2, stands_alone(w, a - not_, i + 2) ? new_ : fmt("(%s)", new_));
      i++;
      continue;
    }
    if (same_word(w, i, "new") && sign(w, i + 1, '(') && i > from + 2 && sign(w, i - 1, '=') && sign(w, i - 2, 'a')) { /* List<int> xs=new(); */
      int s = i - 3, t;
      while (s > from && !strchr(";{}", w->w[s - 1].k)) s--;
      t = type_end(w, s, end);
      if (t == i - 2 && !same_word(w, s, "var")) { cut_words(w, i, i + 1, fmt("new %s", part(w, s, t))); continue; }
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "RemoveAll") && sign(w, i + 2, '(') && i > from && !own_function(w, "RemoveAll")) { /* xs.RemoveAll(x=>x.dead);: the same list keeps the others */
      int a = value_start(w, i), c = closing(w, i + 2, end), x, y, body;
      if (a >= from && c < end && sign(w, c + 1, ';') && plain_path(w, a, i) && (a == from || strchr(";{}", w->w[a - 1].k)) && one_value(w, i + 2, c, &x, &y, &body) && !y && !sign(w, body, '{')) {
        char *kept = free_name(w, "kept"), *of = part(w, a, i), *v = word_at(w, x);
        cut_words(w, a, c + 2, fmt("%s=[%s for %s in %s if !(%s)];while(%s.length()>0){%s.pop();}for(%s in %s){%s.push(%s);}", kept, v, v, of, part(w, body, c), of, of, v, kept, of, v));
        i = c + 1;
        continue;
      }
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "Concat") && sign(w, i + 2, '(') && i > from && !same_word(w, i - 1, "string") && !same_word(w, i - 1, "String") && !own_function(w, "Concat")) { cut_words(w, i + 1, i + 2, "concatenate"); i++; continue; }
    if (sign(w, i, '.') && same_word(w, i + 1, "Split") && sign(w, i + 2, '(') && same_word(w, i + 3, "new") && i > from) { /* s.Split(new[]{' '},...): s.Split(' ',...) */
      int o = i + 4 + (same_word(w, i + 4, "char") || same_word(w, i + 4, "string"));
      if (sign(w, o, '[') && sign(w, o + 1, ']') && sign(w, o + 2, '{') && strchr("\"'", w->w[o + 3].k) && sign(w, o + 4, '}')) { cut_words(w, i + 3, o + 5, word_at(w, o + 3)); i = o + 4; continue; }
    }
    if (sign(w, i, '.') && same_word(w, i + 1, "TryGetValue") && sign(w, i + 2, '(') && i > from) { /* m.TryGetValue(k,out var v)?v:0: (m.get(k)??0) */
      int c = closing(w, i + 2, end), z = find_sign(w, i + 3, c, ','), a = value_start(w, i), e = c + 4;
      if (c + 4 < end && z < c && same_word(w, z + 1, "out") && sign(w, c - 1, 'a') && sign(w, c + 1, '?') && same_word(w, c + 2, word_at(w, c - 1)) && sign(w, c + 3, ':') && a >= from && !sign(w, a - 1, '!')) {
        e = value_end(w, c + 4 + (sign(w, c + 4, '-') != 0), end);
        if (e > c + 4 && e < end && strchr(";),}]", w->w[e].k)) { cut_words(w, a, e, fmt("(%s.get(%s)??%s)", part(w, a, i), part(w, i + 3, z), part(w, c + 4, e))); i = e - 1; continue; }
      }
    }
    if ((same_word(w, i, "string") || same_word(w, i, "String")) && sign(w, i + 1, '.') && same_word(w, i + 2, "Concat") && sign(w, i + 3, '(') && closing(w, i + 3, end) < end) { /* string.Concat(words): string.Join("",words)  string.Concat(a,b): $"{a}{b}" */
      int c = closing(w, i + 3, end);
      if (find_sign(w, i + 4, c, ',') >= c) { cut_words(w, i + 2, i + 4, "Join(\"\","); i = c; continue; }
      Buf t = {0};
      bool plain_ = true;
      for (int k = i + 4, z; k < c; k = z + 1) { z = find_sign(w, k, c, ','); plain_ &= !strchr(part(w, k, z), '"') || (z == k + 1 && w->s[w->w[k].from] == '"' && !strpbrk(word_at(w, k), "{}")); char *x = part(w, k, z); put(&t, x[0] == '"' ? slice(x, 1, (int)strlen(x) - 1) : fmt("{%s}", x)); }
      if (plain_) { cut_words(w, i, c + 1, fmt("$\"%s\"", t.p)); i = c; continue; }
    }
    if ((same_word(w, i, "double") || same_word(w, i, "float") || same_word(w, i, "Double")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "PositiveInfinity") || same_word(w, i + 2, "NegativeInfinity") || same_word(w, i + 2, "NaN"))) { cut_words(w, i, i + 3, same_word(w, i + 2, "NaN") ? "(0.0/0.0)" : same_word(w, i + 2, "NegativeInfinity") ? "(-1.0/0.0)" : "(1.0/0.0)"); i += 2; continue; }
    if ((same_word(w, i, "double") || same_word(w, i, "float") || same_word(w, i, "Double")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "IsNaN") || same_word(w, i + 2, "IsFinite"))) { cut_words(w, i, i + 3, same_word(w, i + 2, "IsNaN") ? "math.is_nan" : "math.is_finite"); i += 2; continue; }
    if (sign(w, i, '.') && same_word(w, i + 1, "DefaultIfEmpty") && sign(w, i + 2, '(') && i > from) { /* xs.DefaultIfEmpty(0).Max(): (xs.Max()??0) */
      int a = value_start(w, i), c = closing(w, i + 2, end), o = c + 3, z = sign(w, o, '(') ? closing(w, o, end) : end;
      if (a >= from && z < end && sign(w, c + 1, '.') && (same_word(w, c + 2, "Max") || same_word(w, c + 2, "Min"))) {
        char *new_ = fmt("%s%s??%s", part(w, a, i), part(w, c + 1, z + 1), c > i + 3 ? part(w, i + 3, c) : "0");
        cut_words(w, a, z + 1, stands_alone(w, a, z + 1) ? new_ : fmt("(%s)", new_));
        i = z;
        continue;
      }
    }
    if (sign(w, i, '=') && i > from + 2 && sign(w, i - 1, 'a') && !pair(w, i, "==") && !pair(w, i, "=>") && strchr("(,", w->w[i - 2].k)) { /* Card(name="a",price=2): Card(name:"a",price:2) */
      int k = i - 2;
      for (; k > from && !strchr("({};", w->w[k].k); k--) if (strchr(")]}", w->w[k].k)) { int deep = 0; for (; k > from; k--) { if (strchr(")]}", w->w[k].k)) deep++; if (strchr("([{", w->w[k].k) && !--deep) break; } }
      if (k > from && sign(w, k, '(') && sign(w, k - 1, 'a') && isupper((unsigned char)*word_at(w, k - 1)) && is_type_file(word_at(w, k - 1))) { cut_words(w, i, i + 1, ":"); continue; }
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from) { int e = lambdas(w, i, end); if (e) { i = e; continue; } }
    if (sign(w, i, '0') && !strchr("+-", i + 1 < end ? w->w[i + 1].k : ';') + 1) { /* 5L 1.5f 0xFFL 10UL */
      char *x = word_at(w, i);
      int n = (int)strlen(x), k = n;
      bool hex = n > 2 && x[0] == '0' && (x[1] == 'x' || x[1] == 'X'), part_ = false;
      while (k > 1 && strchr(hex ? "lLuU" : "lLuUfFdD", x[k - 1])) part_ |= strchr("fFdD", x[--k]) != 0;
      if (k < n && isxdigit((unsigned char)x[k - 1])) { char *y = slice(x, 0, k); cut_words(w, i, i + 1, part_ && !strpbrk(y, ".eE") && !(sign(w, i - 1, '.') && sign(w, i - 2, '0')) ? fmt("%s.0", y) : y); continue; }
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from && closing(w, i + 2, end) < end) {
      static const char *const from_n[] = {"Substring", "substr", "GetRange", 0}, *const from_to[] = {"substring", "slice", 0};
      int c = closing(w, i + 2, end), a = value_start(w, i), z = find_sign(w, i + 3, c, ',');
      bool n_ = in_words(w, i + 1, from_n), to_ = in_words(w, i + 1, from_to);
      if (a >= from && (n_ || to_) && c > i + 3 && !sign(w, i + 3, '-') && (z >= c || (z + 1 < c && find_sign(w, z + 1, c, ',') >= c))) { /* s.Substring(2,3): s[2..2+3]. s.slice(1,-1): s[1..s.length()-1] */
        char *lo = part(w, i + 3, z < c ? z : c), *hi = z < c ? part(w, z + 1, c) : "", *tail = fmt("-%s", lo), *new_ = 0;
        size_t nh = strlen(hi), nt = strlen(tail);
        if (z >= c) new_ = fmt("[%s..]", lo);
        else if (to_ && sign(w, z + 1, '-')) new_ = plain_path(w, a, i) ? fmt("[%s..%s.length()%s]", lo, part(w, a, i), hi) : 0;
        else if (to_ || eq(lo, "0")) new_ = fmt("[%s..%s]", lo, hi);
        else if (plain_path(w, i + 3, z) && nh > nt && !strcmp(hi + nh - nt, tail) && !strpbrk(slice(hi, 0, (int)(nh - nt)), "?&|<>=")) new_ = fmt("[%s..%s]", lo, slice(hi, 0, (int)(nh - nt)));
        else if (!calls_in(w, i + 3, z)) new_ = fmt(strpbrk(hi, "?&|<>=") ? "[%s..%s+(%s)]" : "[%s..%s+%s]", lo, lo, hi);
        if (new_) { cut_words(w, i, c + 1, new_); i = c; continue; }
      }
      if (a >= from && to_ && sign(w, i + 3, '-') && z >= c && plain_path(w, a, i)) { cut_words(w, i, c + 1, fmt("[%s.length()%s..]", part(w, a, i), part(w, i + 3, c))); i = c; continue; } /* s.slice(-3) */
      if (a >= from && (same_word(w, i + 1, "Split") || same_word(w, i + 1, "split")) && z < c && same_word(w, z + 1, "StringSplitOptions") && same_word(w, z + 3, "RemoveEmptyEntries") && z + 4 == c) { cut_words(w, a, c + 1, fmt("[it for it in %s.split(%s) if it!=\"\"]", part(w, a, i), part(w, i + 3, z))); i = c; continue; }
      if (a >= from && c == i + 3 && (same_word(w, i + 1, "GetLength") || same_word(w, i + 1, "GetUpperBound"))) {}
      if (a >= from && c == i + 4 && same_word(w, i + 1, "GetLength")) { cut_words(w, i, c + 1, same_word(w, i + 3, "0") ? ".length()" : "[0].length()"); i = c; continue; }
      if (a >= from && z + 2 == c && sign(w, z + 1, '\'') + sign(w, z + 1, '"') && find_sign(w, i + 3, z, '(') >= z) { /* s.PadLeft(5,'0') */
        static const char *const left_[] = {"PadLeft", "pad_left", "padStart", "rjust", 0}, *const right_[] = {"PadRight", "pad_right", "padEnd", "ljust", 0};
        bool l = in_words(w, i + 1, left_), r = in_words(w, i + 1, right_);
        char *fill = word_at(w, z + 1), *x = part(w, a, i), *n = part(w, i + 3, z);
        if (l && sign(w, i + 3, '0') && z == i + 4 && strlen(fill) == 3 && fill[1] == '0' && a == i - 1 && x[0] == '$') { char *in = inner_value(x, (int)strlen(x)); if (in && !strpbrk(in, ":,\"")) { cut_words(w, a, c + 1, fmt("$\"{%s:D%s}\"", in, n)); i = c; continue; } } /* $"{n}".padStart(2,"0") */
        if ((l || r) && (plain_path(w, a, i) || (a == i - 1 && x[0] == '"') || (sign(w, a, 'a') && !strpbrk(x, "(?")))) { char *more = fmt("{[%s for it in %s.length()..%s].join(\"\")}", sign(w, z + 1, '"') ? fill : strlen(fill) == 3 && fill[1] == '"' ? "\"\\\"\"" : fmt("\"%s\"", slice(fill, 1, (int)strlen(fill) - 1)), x, n); cut_words(w, a, c + 1, l ? fmt("$\"%s{%s}\"", more, x) : fmt("$\"{%s}%s\"", x, more)); i = c; continue; }
      }
    }
    if (sign(w, i, '.') && in_words(w, i + 1, index_) && sign(w, i + 2, '(') && i > from && closing(w, i + 2, end) + 2 < end) { /* s.IndexOf("x")>=0: s.find("x")!=null */
      int c = closing(w, i + 2, end), k = c + 1;
      bool minus = false;
      Buf op = {0};
      put(&op, "");
      for (; k < end && strchr("=!<>-", w->w[k].k); k++) if (sign(w, k, '-')) minus = true; else put(&op, (char[]){w->w[k].k, 0});
      char *n = sign(w, k, '0') ? word_at(w, k) : "";
      int there = eq(n, "1") && minus ? eq(op.p, "==") ? 0 : eq(op.p, "!=") || eq(op.p, ">") ? 1 : -1 : eq(n, "0") && !minus ? eq(op.p, ">=") ? 1 : eq(op.p, "<") ? 0 : -1 : -1;
      if (there >= 0 && !strchr("+-*/%.", k + 1 < end ? w->w[k + 1].k : ';')) { cut_words(w, i + 1, i + 2, "find"); cut_words(w, c + 1, k + 1, there ? "!=null" : "==null"); i += 2; continue; }
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from) { /* names.Contains(x), not State.Walk(x) */
      char *name = word_at(w, i + 1), *left = word_at(w, i - 1);
      if (eq(name, "own__remove") && sign(w, i - 1, 'a')) { /* a class of the program has a Remove too: this is not its */
        static const char *const lists[] = {"List", "IList", 0};
        if (made_as(w, left, lists) || (a_map_here(w, left) && is_asked(w, i, 0))) { cut_words(w, i + 1, i + 2, is_asked(w, i, 0) ? "removes_value" : "remove_value"); continue; }
      }
      if (eq(name, "delete") && !eq(left, "file") && sign(w, i - 1, 'a') && a_map_here(w, left) && is_asked(w, i, 0)) { cut_words(w, i + 1, i + 2, "removes_value"); continue; } /* m.delete(k) of JavaScript */
      if (can_be_small(name) && !own_file(name) && !(sign(w, i + 3, 'a') && sign(w, i + 4, ':')) && (strchr(")]\"", w->w[i - 1].k) || (sign(w, i - 1, 'a') && !isupper((unsigned char)*left)))) { cut_words(w, i + 1, i + 2, eq(name, "Remove") ? is_asked(w, i, 0) ? "removes_value" : "remove_value" : small_name(name)); continue; } /* of a list it takes a value, remove(i) a place */
    }
    if (same_word(w, i, "print") && sign(w, i + 1, '(') && !own_file("print")) { /* print(x,end="") */
      int c = closing(w, i + 1, end), k = c - 4;
      if (c < end && k > i + 1 && sign(w, k, ',') && same_word(w, k + 1, "end") && strchr("=:", w->w[k + 2].k) && w->w[k + 3].to - w->w[k + 3].from == 2 && find_sign(w, i + 2, c, ',') == k) {
        cut_words(w, k, c, "");
        cut_words(w, i, i + 1, sign(w, i - 1, '.') ? "write" : "io.write");
        i = c;
        continue;
      }
    }
    if ((same_word(w, i, "math") || same_word(w, i, "Math")) && sign(w, i + 1, '.') && sign(w, i + 2, 'a') && !of_it(w, i)) { /* Math.PI  math.pi  math.E */
      char *x = small_name(word_at(w, i + 2));
      if (eq(x, "pi") || eq(x, "e")) { cut_words(w, i, i + 3, eq(x, "e") ? "math.E" : "math.PI"); i += 2; continue; }
    }
    if (sign(w, i, 'a') && !sign(w, i + 1, '(') && can_be_small(word_at(w, i)) && !own_file(word_at(w, i))) { /* card.Name  Card(Name:x) */
      bool of = sign(w, i - 1, '.') && i > from + 1 && !pair(w, i - 2, "..") && (strchr(")]", w->w[i - 2].k) || (sign(w, i - 2, 'a') && !isupper((unsigned char)w->s[w->w[i - 2].from])));
      if (of || (i > from && strchr("(,", w->w[i - 1].k) && sign(w, i + 1, ':'))) { cut_words(w, i, i + 1, small_name(word_at(w, i))); continue; }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "is_some") || same_word(w, i + 1, "is_none")) && sign(w, i + 2, '(') && sign(w, i + 3, ')') && !own_function(w, word_at(w, i + 1))) { /* x.is_some(): x!=null */
      int a = value_start(w, i);
      if (a >= from) { cut_words(w, a, i + 4, fmt(stands_alone(w, a, i + 4) ? "%s%s" : "(%s%s)", part(w, a, i), same_word(w, i + 1, "is_some") ? "!=null" : "==null")); i += 3; continue; }
    }
    if (sign(w, i, '[') && closing(w, i, end) < end) { /* s[1:]: s[1..]  [x,...xs]: [x].concatenate(xs) */
      int c = closing(w, i, end), colon = find_sign(w, i + 1, c, ':'), a;
      bool behind = i > from && strchr("a)]\"", w->w[i - 1].k) && !same_word(w, i - 1, "in") && !same_word(w, i - 1, "return");
      if (behind && colon < c && find_sign(w, colon + 1, c, ':') == c && find_sign(w, i + 1, c, '?') == c && find_sign(w, i + 1, c, ',') == c && (a = value_start(w, i)) >= from) {
        bool path = plain_path(w, a, i), minus = sign(w, colon + 1, '-') && sign(w, colon + 2, '0') && colon + 3 == c && path;
        bool low = path && colon == i + 2 && sign(w, i + 1, '0') && !same_word(w, i + 1, "0"), high = path && c == colon + 2 && sign(w, colon + 1, '0');
        if (low || high) { /* s[:5] of a shorter one is all of it */
          char *x = part(w, a, i);
          cut_words(w, i, c + 1, fmt("[%s..%s]", low ? fmt("math.minimum(%s,%s.length())", word_at(w, i + 1), x) : colon == i + 1 ? "0" : part(w, i + 1, colon), high ? fmt("math.minimum(%s,%s.length())", word_at(w, colon + 1), x) : minus ? fmt("%s.length()%s", x, part(w, colon + 1, c)) : part(w, colon + 1, c)));
          i = c;
          continue;
        }
        cut_words(w, i, c + 1, fmt("[%s..%s]", colon == i + 1 ? "0" : part(w, i + 1, colon), minus ? fmt("%s.length()%s", part(w, a, i), part(w, colon + 1, c)) : part(w, colon + 1, c)));
        i = c;
        continue;
      }
      bool spread = false;
      if (!behind) for (int k = i + 1; k < c; k = find_sign(w, k, c, ',') + 1) spread |= pair(w, k, "..") && sign(w, k + 2, '.') && k + 3 < c;
      if (spread) {
        char *all = 0, *some = 0;
        for (int k = i + 1, z; k < c; k = z + 1) {
          z = find_sign(w, k, c, ',');
          if (z == k) continue;
          if (pair(w, k, "..") && sign(w, k + 2, '.')) {
            char *more = part(w, k + 3, z);
            if (some) all = all ? fmt("%s.concatenate([%s])", all, some) : fmt("[%s]", some), some = 0;
            all = all ? fmt("%s.concatenate(%s)", all, more) : z >= c ? fmt("[it for it in %s]", more) : value_end(w, k + 3, z) == z ? more : fmt("(%s)", more);
          } else some = some ? fmt("%s,%s", some, part(w, k, z)) : part(w, k, z);
        }
        if (some) all = all ? fmt("%s.concatenate([%s])", all, some) : fmt("[%s]", some);
        cut_words(w, i, c + 1, all);
        i = c;
        continue;
      }
    }
    if (same_word(w, i, "File") && sign(w, i + 1, '.') && sign(w, i + 3, '(') && !own_file("File") && !own_function(w, "File")) { /* File.Exists(p): file.exists(p) */
      static const char *const files_[][2] = {{"Exists", "exists"}, {"ReadAllText", "read"}, {"ReadAllBytes", "read_bytes"}, {"WriteAllText", "write"}, {"WriteAllBytes", "write_bytes"}, {"AppendAllText", "append"}, {"Delete", "delete"}};
      bool done = false;
      for (int k = 0; k < 7 && !done; k++) if (same_word(w, i + 2, files_[k][0])) { cut_words(w, i, i + 3, fmt("file.%s", files_[k][1])); done = true; }
      if (done) { i += 2; continue; }
      if ((same_word(w, i + 2, "ReadAllLines") || same_word(w, i + 2, "ReadLines")) && sign(w, i + 3, '(') && closing(w, i + 3, end) < end) { int c = closing(w, i + 3, end); cut_words(w, i, c + 1, fmt("file.read%s.lines()", part(w, i + 3, c + 1))); i = c; continue; }
    }
    if (same_word(w, i, "is") && i > from && strchr("a)]", w->w[i - 1].k) && sign(w, i + 1 + same_word(w, i + 1, "not"), '"') + sign(w, i + 1 + same_word(w, i + 1, "not"), '\'') + sign(w, i + 1 + same_word(w, i + 1, "not"), '0')) { /* s is "a" or "b": ["a","b"].contains(s) */
      bool not_ = same_word(w, i + 1, "not");
      int p = i + 1 + not_, a = value_start(w, i), z = p + 1;
      char *list = part(w, p, z), kind = w->w[p].k;
      while (!not_ && same_word(w, z, "or") && sign(w, z + 1, kind) && !(z + 2 < end && strchr("=<>!.+-*/%", w->w[z + 2].k))) { list = fmt("%s,%s", list, part(w, z + 1, z + 2)); z += 2; }
      if (a >= from && !(z < end && strchr("=<>.+-*/%", w->w[z].k) && !pair(w, z, "=>"))) { cut_words(w, a, z, z == p + 1 ? fmt("%s%s%s", part(w, a, i), not_ ? "!=" : "==", list) : fmt("[%s].contains(%s)", list, part(w, a, i))); i = z - 1; continue; }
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
    if ((same_word(w, i, "string") || same_word(w, i, "String")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "Join") || same_word(w, i + 2, "join") || same_word(w, i + 2, "IsNullOrEmpty")) && sign(w, i + 3, '(')) { /* string.Join(",",xs) */
      int c = closing(w, i + 3, end), k = find_sign(w, i + 4, c, ',');
      if (c < end && k < c && !same_word(w, i + 2, "IsNullOrEmpty") && value_end(w, k + 1, c) == c) { cut_words(w, i, c + 1, fmt("%s.join(%s)", part(w, k + 1, c), part(w, i + 4, k))); i = c; continue; }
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
    if (sign(w, i, '0') && i < end) { /* 70000L */
      char *n = word_at(w, i);
      size_t len = strlen(n);
      if (len > 1 && (n[len - 1] | 32) == 'l' && strspn(n, "0123456789_") == len - 1) { cut_words(w, i, i + 1, slice(n, 0, (int)len - 1)); continue; }
    }
    if (sign(w, i, '(') && sign(w, i + 1, 'a') && !sign(w, i - 1, 'a') && type_end(w, i + 1, end) > i + 2 && sign(w, type_end(w, i + 1, end) - 1, ']') && sign(w, type_end(w, i + 1, end), ')') && sign(w, type_end(w, i + 1, end) + 1, 'a')) { cut_words(w, i, type_end(w, i + 1, end) + 1, ""); continue; } /* (int[])xs.Clone() */
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && i > from && !sign(w, i - 2, '.') && !sign(w, i + 2, '(')) { /* int.MaxValue */
      static const char *const known[][2] = {{"int.MaxValue", "2147483647"}, {"int.MinValue", "-2147483648"}, {"long.MaxValue", "9223372036854775807"}, {"long.MinValue", "(-9223372036854775807-1)"}, {"double.MaxValue", "1.7976931348623157e308"}, {"double.MinValue", "-1.7976931348623157e308"}, {"Integer.MAX_VALUE", "2147483647"}, {"Integer.MIN_VALUE", "-2147483648"}, {"Long.MAX_VALUE", "9223372036854775807"}, {"Number.MAX_SAFE_INTEGER", "9007199254740991"}, {"Number.MAX_VALUE", "1.7976931348623157e308"}};
      char *path = part(w, i - 1, i + 2), *new_ = 0;
      for (size_t k = 0; k < sizeof known / sizeof *known; k++) if (eq(path, known[k][0])) new_ = fmt("%s", known[k][1]);
      if (new_) { cut_words(w, i - 1, i + 2, new_); i++; continue; }
    }
    if (same_word(w, i, "Array") && sign(w, i + 1, '.') && (same_word(w, i + 2, "Sort") || same_word(w, i + 2, "Reverse")) && sign(w, i + 3, '(') && !of_it(w, i)) { /* Array.Sort(xs) */
      int c = closing(w, i + 3, end);
      if (c < end && value_end(w, i + 4, c) == c) { cut_words(w, i, c + 1, fmt("%s.%s()", part(w, i + 4, c), same_word(w, i + 2, "Sort") ? "sort" : "reverse")); i = c; continue; }
    }
    if (sign(w, i, '(') && (same_word(w, i + 1, "double") || same_word(w, i + 1, "float")) && sign(w, i + 2, ')') && value_end(w, i + 3, end) > i + 3 && !sign(w, i - 1, 'a')) { /* (double)n */
      int e = value_end(w, i + 3, end);
      bool inner = i > from && (strchr("/%", w->w[i - 1].k) || (sign(w, i - 1, ')') && sign(w, i - 2, 'a') && sign(w, i - 3, '('))); /* (int)(double)n: not (int)1.0*n */
      cut_words(w, i, e, fmt(inner ? "(1.0*%s)" : "1.0*%s", part(w, i + 3, e)));
      i = e - 1;
      continue;
    }
    if (begins && sign(w, i, '[')) { /* [0]*n */
      int c = closing(w, i, end), e = c + 2;
      if (c < end && c > i + 1 && find_sign(w, i + 1, c, ',') >= c && sign(w, c + 1, '*') && !same_word(w, i + 2, "for") && e < end && strchr("a0(", w->w[e].k)) {
        if (sign(w, e, '(')) e = closing(w, e, end); else { if (sign(w, e, 'a')) e = path_end(w, e); if (sign(w, e + 1, '(')) e = closing(w, e + 1, end); }
        if (e < end && (e + 1 >= end || strchr(";,)]", w->w[e + 1].k))) { cut_words(w, i, e + 1, fmt("[%s for it in 0..%s]", part(w, i + 1, c), bare_(w, c + 2, e + 1))); i = e; continue; }
      }
    }
    if (sign(w, i, '(') && sign(w, i + 1, 'a') && sign(w, i + 2, '?') && sign(w, i + 3, ')') && same_word(w, i + 4, "null")) { cut_words(w, i, i + 4, ""); i += 3; continue; } /* (int?)null */
    if ((same_word(w, i, "string") || same_word(w, i, "String")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "Format") || same_word(w, i + 2, "format")) && sign(w, i + 3, '(')) {
      char *text = numbered(w, i + 3, end);
      if (text) { int c = closing(w, i + 3, end); cut_words(w, i, c + 1, text); i = c; continue; }
    }
    int made_ = same_word(w, i, "new") ? i + 1 : sign(w, i, 'a') && sign(w, i + 1, '<') && !(i && sign(w, i - 1, '.')) ? i : -1, after = made_ < 0 ? -1 : type_end(w, made_, end);
    if (after > made_ + 1 && ((sign(w, after, '(') && sign(w, after + 1, ')') && !sign(w, after + 2, '{')) || (sign(w, after, '{') && sign(w, after + 1, '}')))) { /* new List<int[]>()  Map<string,int>()  Set<string>{} */
      static const char *const lists[] = {"List", "Queue", "Stack", "LinkedList", "ArrayList", 0}, *const maps[] = {"Dictionary", "Map", "HashMap", 0}, *const sets_[] = {"HashSet", "Set", 0};
      char *made = in_words(w, made_, lists) ? "[]" : in_words(w, made_, maps) ? "Map()" : in_words(w, made_, sets_) ? "Set()" : 0;
      if (made) { cut_words(w, i, after + 2, made); i = after + 1; continue; }
    }
    if (sign(w, i, 'a') && !(i && sign(w, i - 1, '.')) && sign(w, path_end(w, i) + 1, '[')) { /* Node[]() string[]{} */
      int t = path_end(w, i) + 1;
      while (sign(w, t, '[') && sign(w, t + 1, ']')) t += 2;
      if (sign(w, t - 1, ']') && ((sign(w, t, '(') && sign(w, t + 1, ')')) || (sign(w, t, '{') && sign(w, t + 1, '}')))) { cut_words(w, i, t + 2, "[]"); i = t + 1; continue; }
    }
    if (begins && i > from && sign(w, i, 'a') && sign(w, i + 1, '[') && !sign(w, i + 2, ']') && (strchr("=(:,[", w->w[i - 1].k) || same_word(w, i - 1, "return"))) { /* xs=string[0]; as after new */
      static const char *const plain_[] = {"int", "long", "byte", "short", "uint", "u8", "u32", "float", "double", "bool", "string", 0};
      int c = closing(w, i + 1, end);
      if (in_words(w, i, plain_) && c < end) { cut_words(w, i, i + 1, fmt("new %s", word_at(w, i))); i = c; continue; }
      if (c == i + 3 && same_word(w, i + 2, "0") && isupper((unsigned char)w->s[w->w[i].from]) && is_type_file(word_at(w, i))) { cut_words(w, i, c + 1, "[]"); i = c; continue; }
    }
    if (same_word(w, i, "new") && sign(w, i + 1, 'a') && isupper((unsigned char)w->s[w->w[i + 1].from])) { /* new Node{Name="a",Rank=2} */
      int o = path_end(w, i + 1) + 1;
      if (sign(w, o, '(') && sign(w, o + 1, ')')) o += 2;
      int c = sign(w, o, '{') ? closing(w, o, end) : end;
      bool fields = c < end && c > o + 1;
      for (int k = o + 1; k < c && fields; k = find_sign(w, k, c, ',') + 1) fields = sign(w, k, 'a') && sign(w, k + 1, '=') && !pair(w, k + 1, "==");
      if (fields) {
        Buf b = {0};
        put(&b, fmt("%s(", part(w, i + 1, path_end(w, i + 1) + 1)));
        for (int k = o + 1; k < c;) { int e = find_sign(w, k, c, ','); put(&b, fmt("%s%s:%s", k > o + 1 ? "," : "", field_name(word_at(w, k)), part(w, k + 2, e))); k = e + 1; }
        put(&b, ")");
        cut_words(w, i, c + 1, b.p);
        i = c;
        continue;
      }
    }
    if (same_word(w, i, "new") && sign(w, i + 1, '[') && sign(w, i + 2, ']') && sign(w, i + 3, '{') && closing(w, i + 3, end) < end) { int c = closing(w, i + 3, end); cut_words(w, i, c + 1, fmt("[%s]", part(w, i + 4, c))); i = c; continue; } /* new[]{1,2} */
    if (sign(w, i, '[') && i > from && strchr("a])", w->w[i - 1].k) && !same_word(w, i - 1, "return") && !same_word(w, i - 1, "in")) { /* grid[y,x]: grid[y][x] */
      int c = closing(w, i, end), z = find_sign(w, i + 1, c, ','), n = i - 1;
      bool made = false;
      while (n > from && strchr("a.", w->w[n].k) && !same_word(w, n, "new")) n--;
      if (!same_word(w, n, "new")) for (; z < c && c < end && z > i + 1; z = find_sign(w, z + 1, c, ',')) { cut_words(w, z, z + 1, "]["); made = true; }
      if (made) continue;
    }
    if (((begins && same_word(w, i, "new") && sign(w, i + 1, 'a') && sign(w, i + 2, '[') && sign(w, i + 3, ',') && sign(w, i + 4, ']') && sign(w, i + 5, '{')) || (sign(w, i, '=') && sign(w, i + 1, '{') && sign(w, i + 2, '{')))) { /* new int[,]{{1,2},{3,4}} */
      int o = sign(w, i, '=') ? i + 1 : i + 5, c = closing(w, o, end);
      if (c < end) {
        Buf b = {0};
        for (int k = o; k <= c; k++) { if (sign(w, k, '{')) put(&b, "["); else if (sign(w, k, '}')) put(&b, "]"); else put(&b, word_at(w, k)); }
        cut_words(w, o == i + 1 ? o : i, c + 1, b.p);
        i = c;
        continue;
      }
    }
    if (begins && same_word(w, i, "new") && sign(w, i + 1, 'a') && sign(w, i + 2, '[') && !sign(w, i + 3, ']') && closing(w, i + 2, end) + 2 < end && sign(w, closing(w, i + 2, end) + 1, '[') && sign(w, closing(w, i + 2, end) + 2, ']')) { int c = closing(w, i + 2, end); cut_words(w, i, c + 3, fmt("[[]for %s in 0..%s]", free_name(w, "row"), part(w, i + 3, c))); i = c + 2; continue; } /* new char[n][] */
    if (begins && same_word(w, i, "new") && sign(w, i + 1, 'a') && sign(w, i + 2, '[') && closing(w, i + 2, end) < end && find_sign(w, i + 3, closing(w, i + 2, end), ',') < closing(w, i + 2, end) - 1 && find_sign(w, i + 3, closing(w, i + 2, end), ',') > i + 3) { /* new int[3,4] */
      int c = closing(w, i + 2, end), z = find_sign(w, i + 3, c, ',');
      if (find_sign(w, z + 1, c, ',') >= c) { cut_words(w, i, c + 1, fmt("[new %s[%s] for %s in 0..%s]", word_at(w, i + 1), part(w, z + 1, c), free_name(w, "row"), part(w, i + 3, z))); i = c; continue; }
    }
    if (begins && same_word(w, i, "new") && sign(w, i + 1, 'a') && sign(w, i + 2, '[') && sign(w, i + 3, ']') && sign(w, i + 4, '[')) { /* new int[][]{...} */
      int b = i + 4;
      while (sign(w, b, '[') && sign(w, b + 1, ']')) b += 2;
      if (sign(w, b, '{') && closing(w, b, end) < end) { int c = closing(w, b, end); cut_words(w, i, c + 1, fmt("[%s]", part(w, b + 1, c))); i = c; continue; }
    }
    if (!begins && same_word(w, i, "new") && (same_word(w, i + 1, "string") || same_word(w, i + 1, "String")) && sign(w, i + 2, '(') && closing(w, i + 2, end) < end) { /* a+new string('0',n) */
      int z = closing(w, i + 2, end), k = find_sign(w, i + 3, z, ',');
      if (k < z && k > i + 3) { cut_words(w, i, z + 1, fmt("[%s for it in 0..%s].text()", part(w, i + 3, k), bare_(w, k + 1, z))); i = z; continue; }
      if (k >= z && value_end(w, i + 3, z) == z) { cut_words(w, i, z + 1, fmt("%s.text()", part(w, i + 3, z))); i = z; continue; }
    }
    if (begins && same_word(w, i, "new") && sign(w, i + 1, 'a')) { /* new int[n]  new int[]{1,2}  new List<int>{1,2} */
      static const char *const numbers[] = {"int", "long", "byte", "short", "uint", "ulong", "i32", "u8", "u32", "i64", "u64", "i128", "Int128", 0}, *const parts_[] = {"float", "double", "decimal", "f64", "f32", 0};
      int o = i + 2, c = sign(w, o, '[') ? closing(w, o, end) : end;
      if ((same_word(w, i + 1, "string") || same_word(w, i + 1, "String")) && sign(w, o, '(') && closing(w, o, end) < end) { /* new string('*',n)  new string(chars) */
        int z = closing(w, o, end), k = find_sign(w, o + 1, z, ',');
        if (k < z && k > o + 1) { cut_words(w, i, z + 1, fmt("[%s for it in 0..%s].text()", part(w, o + 1, k), bare_(w, k + 1, z))); i = z; continue; }
        if (k >= z && value_end(w, o + 1, z) == z) { cut_words(w, i, z + 1, fmt("%s.text()", part(w, o + 1, z))); i = z; continue; }
      }
      if ((same_word(w, i + 1, "List") || same_word(w, i + 1, "Queue") || same_word(w, i + 1, "Stack") || same_word(w, i + 1, "LinkedList")) && sign(w, o, '<')) { /* new List<int>(xs) */
        int t = type_end(w, i + 1, end), z = sign(w, t, '(') ? closing(w, t, end) : end;
        if (z < end && z > t + 1 && value_end(w, t + 1, z) == z && !sign(w, t + 1, '0') && !sign(w, z + 1, '{')) { cut_words(w, i, z + 1, fmt("[it for it in %s]", part(w, t + 1, z))); i = z; continue; }
      }
      if (c < end && c > o + 1 && find_sign(w, o + 1, c, ',') >= c && !strchr("[{", c + 1 < end ? w->w[c + 1].k : ';')) {
        const char *zero = in_words(w, i + 1, numbers) ? "0" : in_words(w, i + 1, parts_) ? "0.0" : same_word(w, i + 1, "bool") ? "false" : same_word(w, i + 1, "string") ? (null_places(w, i) ? "null" : "\"\"") : same_word(w, i + 1, "char") ? "'\\0'" : isupper((unsigned char)w->s[w->w[i + 1].from]) ? "null" : 0;
        if (zero) { cut_words(w, i, c + 1, fmt("[%s for it in 0..%s]", zero, part(w, o + 1, c))); i = c; continue; }
      }
      if (same_word(w, i + 1, "List") && sign(w, o, '<')) { for (c = o; c < end && !strchr("({;", w->w[c].k); c++) {} if (sign(w, c, '(') && sign(w, c + 1, ')')) c += 2; c--; }
      else if (!(c == o + 1)) c = end;
      if (c < end && sign(w, c + 1, '{') && closing(w, c + 1, end) < end) { int e = closing(w, c + 1, end); cut_words(w, i, e + 1, fmt("[%s]", part(w, c + 2, e))); i = e; continue; }
    }
    if ((begins || (i > from && (strchr("+-*/%", w->w[i - 1].k) || same_word(w, i - 1, "if") || same_word(w, i - 1, "else"))) || (i > from + 1 && pair(w, i - 2, ".."))) && sign(w, i, 'a') && sign(w, i + 1, '(') && in_words(w, i, (const char *const[]){"sum", "max", "min", "list", "len", "any", "all", "str", "String", 0}) && !own_file(word_at(w, i)) && !is_variable(w, i) && !own_function(w, word_at(w, i))) { /* sum(x.price for x in cards) */
      static const char *const all[][2] = {{"sum", "sum"}, {"max", "maximum"}, {"min", "minimum"}, {"list", 0}, {"len", "length"}, {"any", ""}, {"all", ""}};
      int c = closing(w, i + 1, end), f = i + 2, cond = 0;
      for (; f < c && !same_word(w, f, "for"); f++) if (strchr("([{", w->w[f].k)) f = closing(w, f, c);
      bool made = false;
      for (size_t k = 0; k < sizeof all / sizeof *all && c < end && f < c && f > i + 2; k++) if (same_word(w, i, all[k][0])) {
        made = true;
        if (!*(all[k][1] ? all[k][1] : "-")) {
          bool every = same_word(w, i, "all");
          for (cond = f; cond < c && !same_word(w, cond, "if"); cond++) if (strchr("([{", w->w[cond].k)) cond = closing(w, cond, c);
          if (!sign(w, f + 1, 'a') || !same_word(w, f + 2, "in")) { made = false; break; }
          char *asked = part(w, i + 2, f);
          if (every) asked = fmt("!(%s)", asked);
          if (cond < c) asked = every || find_sign(w, i + 2, f, '|') >= f ? fmt("%s&&%s", find_sign(w, cond + 1, c, '|') < c || find_sign(w, cond + 1, c, '?') < c ? fmt("(%s)", part(w, cond + 1, c)) : part(w, cond + 1, c), asked) : fmt("(%s)&&(%s)", part(w, cond + 1, c), asked);
          cut_words(w, i, c + 1, fmt(stands_alone(w, i, c + 1) ? "[%s %s if %s].length()%s" : "([%s %s if %s].length()%s)", word_at(w, f + 1), part(w, f, cond), asked, every ? "==0" : ">0"));
        } else cut_words(w, i, c + 1, all[k][1] ? fmt("[%s].%s()", part(w, i + 2, c), all[k][1]) : fmt("[%s]", part(w, i + 2, c)));
        break;
      }
      if (!made && c < end && c > i + 2 && f >= c && find_sign(w, i + 2, c, ',') >= c && (same_word(w, i, "len") || same_word(w, i, "str") || same_word(w, i, "String"))) { /* len(x) str(x) */
        made = !same_word(w, i, "len") || value_start(w, c) == i + 2;
        if (made) cut_words(w, i, c + 1, fmt(!same_word(w, i, "len") ? "$\"{%s}\"" : "%s.length()", part(w, i + 2, c)));
      }
      if (made) { i = c; continue; }
    }
    if (same_word(w, i, "if") && !begins && strchr("a0\")]'", w->w[i - 1].k) && !same_word(w, i - 1, "else")) { /* a if c else b: c?a:b */
      int o = i - 1, e = i + 1, z;
      for (; o >= from && !strchr(",;=:([{", w->w[o].k) && !same_word(w, o, "return") && !same_word(w, o, "in"); o--) if (strchr(")]}", w->w[o].k)) { int deep = 0; for (; o >= from; o--) { deep += strchr(")]}", w->w[o].k) ? 1 : strchr("([{", w->w[o].k) ? -1 : 0; if (!deep) break; } }
      while (o > from && sign(w, o, '=') && strchr("=!<>", w->w[o - 1].k)) for (o--; o >= from && !strchr(",;=:([{", w->w[o].k) && !same_word(w, o, "return"); o--) {}
      for (; e < end && !same_word(w, e, "else") && !strchr(",;)]}", w->w[e].k); e++) if (strchr("([{", w->w[e].k)) e = closing(w, e, end);
      for (z = e + 1; z < end && !strchr(",;)]}", w->w[z].k) && !same_word(w, z, "for"); z++) if (strchr("([{", w->w[z].k)) z = closing(w, z, end);
      bool arm = pair(w, e + 1, "=>") || find_sign(w, i, e, '=') + 1 < e ? pair(w, find_sign(w, i, e, '='), "=>") : false, more = false;
      for (int k = e + 1; k < z; k++) more |= same_word(w, k, "if");
      if (o + 1 < i && e < end && same_word(w, e, "else") && z > e + 1 && !sign(w, e + 1, '{') && !arm && !(o >= from && sign(w, o, '{') && !text_in)) {
        cut_words(w, o + 1, z, fmt(text_in || (o >= from && sign(w, o, '(') && sign(w, z, ')')) ? "(%s?%s:%s)" : "%s?%s:%s", part(w, i + 1, e), part(w, o + 1, i), more ? fmt("(%s)", part(w, e + 1, z)) : part(w, e + 1, z)));
        i = z - 1;
        continue;
      }
    }
    if ((sign(w, i, '<') || sign(w, i, '>')) && i > from && strchr("a0)]", w->w[i - 1].k)) { /* 0<n<10: 0<n&&n<10 */
      int m = i + 1 + sign(w, i + 1, '='), z = m;
      while (z < end && strchr("a0.+-*/%([", w->w[z].k) && !same_word(w, z, "and") && !same_word(w, z, "or")) z = strchr("([", w->w[z].k) ? closing(w, z, end) + 1 : z + 1;
      int to = z + 1 + sign(w, z + 1, '=');
      if (z > m && z < end && w->w[z].k == w->w[i].k && to < end && strchr("a0(-", w->w[to].k) && !calls_in(w, m, z)) {
        int e = to;
        while (e < end && strchr("a0.+-*/%([", w->w[e].k)) e = strchr("([", w->w[e].k) ? closing(w, e, end) + 1 : e + 1;
        if (!(e < end && strchr("<>", w->w[e].k)) && !sign(w, i + 1, w->w[i].k)) { Habit h = {w->w[z].from, w->w[z].from, fmt("&&%s", part(w, m, z))}; ADD(habits_, nhabits, h); i = to - 1; continue; }
      }
    }
    if (sign(w, i, '.') && (same_word(w, i + 1, "split_whitespace") || same_word(w, i + 1, "split") || same_word(w, i + 1, "split_ascii_whitespace")) && sign(w, i + 2, '(') && sign(w, i + 3, ')') && !own_function(w, word_at(w, i + 1))) { /* s.split(): the words of it */
      int a = value_start(w, i);
      if (a >= from) { cut_words(w, a, i + 4, fmt("[it for it in %s.replace(\"\\t\",\" \").replace(\"\\r\",\" \").replace(\"\\n\",\" \").split(\" \") if it!=\"\"]", part(w, a, i))); i += 3; continue; }
    }
    if (sign(w, i, '[') && pair(w, i + 1, "..") && i > from && strchr("a])\"", w->w[i - 1].k)) { cut_words(w, i, i + 1, "[0"); continue; } /* s[..5] */
    if (sign(w, i, '^') && i > from && (sign(w, i - 1, '[') || (i > from + 1 && pair(w, i - 2, ".."))) && (sign(w, i + 1, '0') || sign(w, i + 1, 'a'))) { /* xs[^1], s[..^2] */
      int o = i - 1, deep = 0;
      for (; o > from; o--) { if (strchr(")]}", w->w[o].k)) deep++; if (strchr("([{", w->w[o].k) && !deep--) break; }
      int a = sign(w, o, '[') ? value_start(w, o) : -1;
      bool same = a >= from && a < o && (sign(w, a, 'a') || sign(w, a, '"')); /* twice the same: nothing in it may do anything */
      for (int k = a; same && k < o; k++) same = !sign(w, k, '^') && (!sign(w, k, '(') || (same_word(w, k - 1, "length") && sign(w, k + 1, ')')));
      if (same) { cut_words(w, i, i + 1, fmt("%s.length()-", part(w, a, o))); continue; }
    }
    if (!begins && !ends && same_word(w, i, "or") && i > from + 2 && strchr("\"'0", w->w[i - 1].k)) { /* s?.Trim() is "a" or "b": after is, both are of one question, and it waits until its left side is clear */
      int q = i - 2;
      while (q > from + 1 && same_word(w, q, "or") && strchr("\"'0", w->w[q - 1].k)) q -= 2;
      if (same_word(w, q, "is") || (same_word(w, q, "not") && same_word(w, q - 1, "is"))) continue;
    }
    if (!begins && !ends && (same_word(w, i, "and") || same_word(w, i, "or")) && !strchr(".(", w->w[i - 1].k) && !strchr(".=[", w->w[i + 1].k)) { cut_words(w, i, i + 1, same_word(w, i, "and") ? "&&" : "||"); continue; }
    if ((begins || same_word(w, i - 1, "and") || same_word(w, i - 1, "or") || same_word(w, i - 1, "if") || same_word(w, i - 1, "else")) && same_word(w, i, "not") && i + 1 < end && strchr("a(\"", w->w[i + 1].k)) {
      int k = i + 1;
      bool compares = false;
      for (; k < end && !strchr(";,)]}?:&|", w->w[k].k) && !same_word(w, k, "and") && !same_word(w, k, "or") && !same_word(w, k, "for") && !same_word(w, k, "if") && !same_word(w, k, "else"); k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, end); else compares |= strchr("=<>+-*/%", w->w[k].k) != 0 || same_word(w, k, "in"); }
      if (!compares) cut_words(w, i, i + 1, "!");
      else if (k <= end) { cut_words(w, i, k, fmt("!(%s)%s", part(w, i + 1, k), k < end && sign(w, k, 'a') ? " " : "")); i = k - 1; }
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
static bool in_holder; /* what stands in a struct */
static bool in_interface; /* there functions have no body, and their names are not those of C */
static void tidy_value(Words *w, Piece *p) { /* int[] DAYS=new int[]{1,2};  List<string> names=new();  in a struct too: mend_left_out */
  int v = p->name + 2;
  if (same_word(w, v, "new") && sign(w, v + 1, '(') && sign(w, v + 2, ')')) {
    int a = p->a;
    while (a < p->name && !(type_end(w, a, p->name) == p->name)) a++;
    char *type = a < p->name ? with_type(w, a, p->name) : "";
    size_t n = strlen(type);
    cut_words(w, v, v + 3, n > 2 && !strcmp(type + n - 2, "[]") ? "[]" : !strncmp(type, "Map<", 4) ? "Map()" : !strncmp(type, "Set<", 4) ? "Set()" : fmt("%s()", type));
    return;
  }
  if (same_word(w, v, "new") && sign(w, v + 1, 'a') && sign(w, path_end(w, v + 1) + 1, '(')) cut_words(w, v, v + 1, ""); /* Pattern DATE=new Pattern(...); */
  if (sign(w, v, '[') || same_word(w, v, "new")) for (int k = v + 1; k + 2 < p->b; k++) if (same_word(w, k, "new") && (strchr("[,(", w->w[k - 1].k) || (sign(w, k - 1, ':') && sign(w, k - 2, 'a') && strchr("(,", w->w[k - 3].k))) && sign(w, k + 1, 'a') && isupper((unsigned char)*word_at(w, k + 1)) && sign(w, k + 2, '(') && (own_file(word_at(w, k + 1)) || class_named(w, word_at(w, k + 1)) >= 0)) cut_words(w, k, k + 1, ""); /* P[] All=[new P(1),new P(2)]; */
  small_habits(w, v, p->b - 1);
}
static void tidy_head(Words *w, Piece *p) { /* what stands in front of the { */
  static const char *const extra[] = {"public", "static", "private", "internal", "protected", "sealed", "virtual", "override", "abstract", "readonly", "final", "export", "partial", "const", 0};
  int stop = p->open >= 0 ? p->open : p->b, a = p->a;
  bool fixed_ = false, shared = false;
  for (int i = a; in_words(w, i, extra) && sign(w, i + 1, 'a'); i++) { fixed_ |= same_word(w, i, "const") || same_word(w, i, "readonly") || same_word(w, i, "final"); shared |= same_word(w, i, "static"); }
  for (; in_words(w, a, extra) && sign(w, a + 1, 'a'); a++) if (!(in_holder && shared && !fixed_ && (p->k == 'c' || p->k == 'v') && same_word(w, a, "static"))) cut_words(w, a, a + 1, "");
  if (p->k == 's' && (same_word(w, a, "class") || same_word(w, a, "interface"))) cut_words(w, a, a + 1, "struct ");
  if (p->k == 's' && (sign(w, p->name + 1, ':') || same_word(w, p->name + 1, "extends") || same_word(w, p->name + 1, "implements"))) { /* class Circle:Shape,Named{ */
    cut_words(w, p->name + 1, p->name + 2, " from ");
    for (int i = p->name + 2; i < stop; i++) if (same_word(w, i, "implements")) cut_words(w, i, i + 1, ",");
  }
  if (is_holder(p)) return;
  if (p->k == 'f' && p->open < 0) for (int i = p->name + 1; i > 0 && i < p->b; i++) { /* int twice(int x)=>x*2; */
    if (strchr("([", w->w[i].k)) { i = closing(w, i, p->b); continue; }
    if (!pair(w, i, "=>")) continue;
    int s = find_sign(w, i, w->n, ';');
    bool gives = p->name > a && !(p->name == a + 1 && same_word(w, a, "void"));
    if (s >= w->n || sign(w, i + 2, '{')) break;
    cut_words(w, i, s + 1, fmt(gives ? "{return %s;}" : "{%s;}", part(w, i + 2, s)));
    return;
  }
  if (p->k == 'c' && sign(w, p->name, 'a') && p->name > a && pair(w, p->name + 1, "=>")) { /* int Count=>this.items.length();: a function. of the field with the same name there is no need */
    int s = find_sign(w, p->name, w->n, ';');
    if (s < w->n && s == p->name + 4 && eq(small_name(word_at(w, p->name)), word_at(w, s - 1))) cut_words(w, p->a, s + 1, "");
    else if (s < w->n && !sign(w, p->name + 3, '{')) cut_words(w, p->name + 1, s + 1, fmt("(){return %s;}", part(w, p->name + 3, s)));
    return;
  }
  if ((p->k == 'v' || (p->k == 'c' && in_holder && !fixed_ && !shared)) && sign(w, p->name, 'a') && p->name > p->a && !same_word(w, p->name - 1, "record") && can_be_small(word_at(w, p->name)) && !(is_upper(word_at(w, p->name)) && sign(w, p->name + 1, '=') && !in_words(w, p->a, (const char *const[]){"public", "private", "protected", "internal", 0}))) cut_words(w, p->name, p->name + 1, small_name(word_at(w, p->name)));
  if (p->k == 'f' && (p->open >= 0 || in_interface || same_word(w, p->a, "abstract") || same_word(w, p->a + 1, "abstract")) && sign(w, p->name, 'a') && isupper((unsigned char)w->s[w->w[p->name].from]) && !same_word(w, p->name, "Main")) cut_words(w, p->name, p->name + 1, small_name(word_at(w, p->name)));
  if (p->k == 'v' && in_holder && held_in && same_word(w, held_in->path - 1, "class") && p->name == a + 1 && sign(w, p->name + 1, ';')) { /* there a number begins as 0 */
    static const char *const whole[] = {"int", "long", "short", "byte", "uint", "ulong", 0}, *const real_[] = {"double", "float", 0}, *const yes_no[] = {"bool", "boolean", 0};
    char *zero = in_words(w, a, whole) ? "=0" : in_words(w, a, real_) ? "=0.0" : in_words(w, a, yes_no) ? "=false" : 0;
    if (zero) { Habit k = {w->w[p->name + 1].from, w->w[p->name + 1].from, zero}; ADD(habits_, nhabits, k); }
  }
  for (int i = a; i < stop && !sign(w, i, '='); i++) if (sign(w, i, '?')) cut_words(w, i, i + 1, " "); /* every variable can be null */
  if (p->k == 'f' || p->k == 'v' || p->k == 'c') for (int i = a; i < stop && !sign(w, i, '='); i++) { /* List<double> in front of a name */
    if (i == p->name || !sign(w, i, 'a') || (i > a && !strchr("(,", w->w[i - 1].k))) continue;
    int e = i;
    char *type = type_of_words(w, &e, stop);
    if (type && e > i && sign(w, e, 'a') && strcmp(type, part(w, i, e))) { cut_words(w, i, e, type); i = e; }
  }
  if (p->k != 'f' || p->open < 0 || !sign(w, p->name, 'a') || p->path != p->name || !(same_word(w, p->name, "main") || same_word(w, p->name, "Main")) || p->name != a + 1) return;
  int close_ = closing(w, p->open, p->b), last = p->open + 1;
  if (same_word(w, p->name, "Main")) cut_words(w, p->name, p->name + 1, "main");
  if (same_word(w, a, "void") || same_word(w, a, "int")) for (int i = p->open + 1; i < close_; i++) if (same_word(w, i, "return") && sign(w, i + 1, ';')) cut_words(w, i, i + 1, "return 0"); /* where something else changes at the same place, it is left for the next time, and then it says int */
  if (same_word(w, a, "void")) {
    cut_words(w, a, a + 1, "int ");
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
  if ((int)strlen(text) == to - from && !strncmp(f->text + from, text, strlen(text))) return; /* it is there already: nothing would change, for ever */
  if (from && from < to && *text && (isalnum((unsigned char)f->text[from - 1]) || f->text[from - 1] == '_') && !(isalnum((unsigned char)f->text[from]) || f->text[from] == '_') && (isalnum((unsigned char)*text) || *text == '_')) text = fmt(" %s", text); /* return(char)n: return char.from_code(n) */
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
      if (!in && s[k] == '\\') { k = escape_end(s, k) - 1; continue; }
      if (in && quoted_end(s, k) > k) { k = quoted_end(s, k); continue; }
      if (in && s[k] == '"') { k = text_end(s, k - (s[k - 1] == '$')) - 1; continue; }
      if (s[k] == '{' && !in++) lo = k + 1;
      if (s[k] == '}' && in && !--in) { hi = k; if (lo <= at && at < hi) break; lo = hi = -1; }
    }
    if (lo < 0 || hi < 0) return w;
    memset(s, ' ', (size_t)lo);
    memset(s + hi, ' ', strlen(s + hi));
  }
}
static int word_index(Words *w, int at) { int i = 0; while (i < w->n && w->w[i].to <= at) i++; return i; }
static int made_start(Words *w, int p) { /* new List<int>{1,2}  new List<int>(xs)  new List<int>(){1}: the new of what ends at p. -1: none */
  int e = p;
  for (int round = 0; round < 2; round++) {
    if (!sign(w, e, round ? ')' : '}') && !(round == 0 && sign(w, e, ')'))) continue;
    int deep = 0;
    for (; e >= 0; e--) { if (strchr(")]}", w->w[e].k)) deep++; if (strchr("([{", w->w[e].k) && !--deep) break; }
    if (e-- <= 0) return -1;
  }
  for (int k = e; k > 0 && k > e - 40; k--) {
    if (same_word(w, k, "new")) return k < e && (type_end(w, k + 1, w->n) == e + 1 || (sign(w, k + 1, '[') && e == k + 2)) ? k : -1;
    if (!strchr("a.,<>[]?", w->w[k].k)) return -1;
  }
  return -1;
}
static int value_start(Words *w, int dot) { /* where the value in front of this . begins */
  if (dot > 0 && (sign(w, dot - 1, '}') || sign(w, dot - 1, ')'))) { int n = made_start(w, dot - 1); if (n >= 0 && (sign(w, dot - 1, '}') || strchr(part(w, n, dot), '<'))) return n; }
  for (int p = dot - 1;; p -= 2) {
    while (p >= 0 && strchr(")]", w->w[p].k)) {
      int deep = 0;
      for (; p >= 0; p--) { if (strchr(")]}", w->w[p].k)) deep++; if (strchr("([{", w->w[p].k) && !--deep) break; }
      if (p < 0) return -1;
      if (p > 0 && ((sign(w, p - 1, 'a') && !in_words(w, p - 1, (const char *const[]){"return", "in", "if", "else", "when", "case", "and", "or", "not", 0})) || strchr(")]", w->w[p - 1].k) || (sign(w, p - 1, '"') && sign(w, p, '[')))) p--;
      else return p;
    }
    if (p > 0 && sign(w, p, '}')) return made_start(w, p); /* new[]{1,2}.Concat(xs) */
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
static bool elsewhere(const char *path, const char *hint) { /* what stands in front of a function that other languages have: os.unlink, JSON.stringify, not shelf.unlink. who has another name there means something of their own */
  static const char *const first_[] = {"os", "sys", "fs", "fsp", "path", "shutil", "pathlib", "tempfile", "subprocess", "child_process", "json", "re", "random", "rand", "rng", "crypto", "secrets", "zlib", "gzip", "zipfile", "urllib", "url", "requests", "httpx", "axios", "fetch", "socket", "datetime", "time", "date", "dt", "string", "text", "str", "list", "array", "map", "set", "dict", "int", "float", "bool", "char", "bits", "math", "cmath", "io", "file", "files", "http", "net", "process", "console", "std", "fmt", "strings", "strconv", "util", "functools", "itertools", "operator", "collections", "heapq", "bisect", "copy", "base64", "hashlib", "struct", "statistics", "np", "numpy", "log", "logging", "threading", "asyncio", 0}, *const before_[] = {"return", "try", "in", "else", "spawn", 0};
  /* what reaches outside of the program is only put right behind a name that does just that: list.unlink(x) is no file */
  static const char *const web[] = {"requests", "httpx", "axios", "http", "client", "session", "urllib", "Http", "HttpClient", "WebClient", "Axios", 0};
  static const char *const disk[] = {"os", "fs", "fsp", "path", "shutil", "pathlib", "tempfile", "file", "glob", "std", "File", "Files", "FileInfo", "Directory", "DirectoryInfo", "Path", "FileUtils", 0};
  const char *const *only = strstr(hint, "Request(") || strstr(hint, "http.get") ? web : strstr(hint, "file.") ? disk : 0;
  int k = 0;
  while (name_sign(path[k])) k++;
  char *name = slice(path, 0, k);
  if (only || !isupper((unsigned char)*name)) {
    const char *const *all = only ? only : first_;
    while (*all && !eq(*all, name)) all++;
    if (!*all) return false;
  }
  for (int i = 0; i < nslots; i++) if (eq(slots[i]->name, name)) return false;
  Words w = words_of(fmt("%s", F->text));
  for (int i = 0; i + 1 < w.n; i++) if (same_word(&w, i, name) && !of_it(&w, i) && ((sign(&w, i + 1, '=') && !sign(&w, i + 2, '=')) || same_word(&w, i + 1, "in") || (sign(&w, i - 1, 'a') && !in_words(&w, i - 1, before_)))) return false; /* a variable whose value was wrong */
  return true;
}
static void mend_call(Node *n, bool value, const char *hint) { /* the function has another name here, or another form: hint, "write s.starts(part)". only when it means exactly the same */
  static const char *const spaces[] = {"math", "io", "file", "time", "random", "http", "char", "date", "net", "process", "bits", "image", "sound", "window", 0}, *const loop[] = {"for", "it", "in", 0};
  if (F->lib || strstr(hint, "\"git\"") || strstr(hint, "[0-9]") || strstr(hint, "1..3")) return; /* these are only examples */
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
  } else {
    for (start = name; sign(&w, start - 1, '.') && sign(&w, start - 2, 'a');) start -= 2;
    if (start < name && !elsewhere(word_at(&w, start), h)) return; /* it would be left out */
  }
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
static void mend_alone(Node *n) { /* text.first_word(2): first_word(text,2), a function of the project that belongs to nobody */
  static const char *const names[] = {"a", "a,b", "a,b,c", "a,b,c,d", "a,b,c,d,e"};
  if (n->n >= 1 && n->n <= 5) mend_call(n, true, fmt("%s(%s)", n->s, names[n->n - 1]));
}
static bool of_another(Words *w, int i) { return sign(w, i - 1, '.') && !sign(w, i - 2, '.'); } /* the name at i stands behind a point, and not behind the .. of 0..n */
static void mend_name(int at, const char *old, const char *new_) { /* print(x): io.print(x) */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (sign(&w, i, '.')) { if (same_word(&w, i - 1, old) && !of_another(&w, i - 1) && !strchr(old, '.')) i--; else i++; }
  if (same_word(&w, i, old)) put_right(F, w.w[i].from, w.w[i].to, fmt("%s", new_));
}
static void mend_second(int at, const char *first, const char *new_) { /* Origin.X: Origin.x */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  while (i > 0 && strchr("a.", w.w[i - 1].k)) i--;
  while (i < w.n && !same_word(&w, i, first) && strchr("a.", w.w[i].k)) i++;
  if (same_word(&w, i, first) && sign(&w, i + 1, '.') && sign(&w, i + 2, 'a')) put_right(F, w.w[i + 2].from, w.w[i + 2].to, fmt("%s", new_));
}
static void mend_place(Node *n, bool last) { /* 3-s.IndexOf(x) where it cannot stand in a line of its own before it: 3-place_of(s,x), a function that gives -1 */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1), c = sign(&w, name + 1, '(') ? closing(&w, name + 1, w.n) : w.n;
  if (n->n != 2 || c >= w.n || a < 0 || !n->kids[1]->t) return;
  Type *t = core(n->kids[1]->t);
  char *own = last ? "last_place_of" : "place_of", *part_ = part(&w, name + 2, c);
  Def *there = find_def(F, n->at, own, D_FUNCTION, D_FUNCTION);
  if ((t->k != T_CHAR && t->k != T_TEXT) || (there && (there->outer || there->nfields != 2))) return;
  if (!there) put_right(F, (int)strlen(F->text), (int)strlen(F->text), fmt("\nint %s(string text,string part){place=text.%s(part);if(place==null){return -1;}return place;}\n", own, last ? "find_last" : "find"));
  put_right(F, w.w[a].from, w.w[c].to, fmt(t->k == T_CHAR ? "%s(%s,$\"{%s}\")" : "%s(%s,%s)", own, part(&w, a, name - 1), part_));
}
static void mend_small_call(Node *n) { /* ORDER.IndexOf(c): ORDER.index_of(c) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  for (int k = 0; k < 6 && i < w.n && !(same_word(&w, i, n->s) && sign(&w, i + 1, '(')); k++) i++;
  if (same_word(&w, i, n->s) && sign(&w, i - 1, '.')) put_right(F, w.w[i].from, w.w[i].to, small_name(n->s));
}
static void mend_static(Node *n, const char *new_) { /* World.load(text): load_world(text) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  for (int k = 0; k < 6 && i < w.n && !(same_word(&w, i, n->s) && sign(&w, i + 1, '(')); k++) i++;
  if (same_word(&w, i, n->s) && sign(&w, i - 1, '.') && sign(&w, i - 2, 'a') && !sign(&w, i - 3, '.')) put_right(F, w.w[i - 2].from, w.w[i].to, (char *)new_);
}
static void mend_made(Node *n, Def *d) { /* Item("a",5): make_item("a",5), or Item(name:"a",price:5) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), e = path_end(&w, i), c = sign(&w, e + 1, '(') ? closing(&w, e + 1, w.n) : w.n, k = e + 2;
  char *made = fmt("make_%s", small_name(d->name));
  if (c >= w.n || !same_word(&w, e, d->name)) return;
  if (own_file(made)) { put_right(F, w.w[e].from, w.w[e].to, made); return; }
  Buf b = {0};
  put(&b, "");
  for (int f = 0; f < d->nfields; f++) {
    int z = find_sign(&w, k, c, ',');
    if (k >= c) return;
    put(&b, fmt("%s%s:%s", f ? "," : "", d->fields[f].name, part(&w, k, z)));
    k = z + 1;
  }
  if (k > c) put_right(F, w.w[e + 2].from, w.w[c].from, b.p);
}
static void mend_left_out(int at, const char *values) { /* struct Item{int stock=2;}: Item(name:"a") becomes Item(name:"a",stock:2), and stock=2 in the struct goes at the end */
  Words w = words_at(F, at);
  int i = word_index(&w, at), e = path_end(&w, i), c = sign(&w, e + 1, '(') ? closing(&w, e + 1, w.n) : w.n;
  if (c < w.n) put_right(F, w.w[c].from, w.w[c].from, fmt("%s%s", c == e + 2 ? "" : ",", values));
}
static bool from_json_there(void) { for (int i = 0; i < nfiles; i++) if (!files[i]->lib && strstr(files[i]->text, ".from_json(")) return true; return false; }
static bool presets_go(void) { /* everybody who makes such an object gives the value now */
  bool some = false;
  for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_STRUCT && !defs[i]->f->lib) {
    Def *d = defs[i];
    Buf b = {0};
    bool plain_ = true; /* 0, "" and so on: they came from a class whose constructor gives the values. nothing to tell */
    for (int k = 0; k < d->nfields; k++) if (d->fields[k].preset && d->fields[k].by == d) {
      plain_ &= strstr(" 0 0.0 \"\" false null [] Map() Set() ", fmt(" %s ", d->fields[k].preset)) != 0;
      put_right(d->f, d->fields[k].preset_from, d->fields[k].preset_to, "");
      put(&b, fmt("%s%s:%s", b.n ? "," : "", d->fields[k].name, d->fields[k].preset));
      some = true;
    }
    if (b.n && !plain_) put(&notes, fmt("%s: a field has no value in its struct, so every %s(...) gives it now: %s(%s)%s\n", d->f->path, d->name, d->name, b.p, from_json_there() ? ". what a JSON text does not have is null: x.count=x.count??1;" : ""));
  }
  return some;
}
static void mend_pieces(Node *n, bool puts) { /* s.Remove(2,3): $"{s[0..2]}{s[2+3..]}". s.Insert(2,"x"): $"{s[0..2]}x{s[2..]}" */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1), c = sign(&w, name + 1, '(') ? closing(&w, name + 1, w.n) : w.n;
  if (c >= w.n || a < 0 || !plain_path(&w, a, name - 1)) return;
  int z = find_sign(&w, name + 2, c, ',');
  char *s = part(&w, a, name - 1), *lo = part(&w, name + 2, z), *more = z < c ? part(&w, z + 1, c) : "";
  if (z >= c) { put_right(F, w.w[a].from, w.w[c].to, fmt("%s[0..%s]", s, lo)); return; }
  bool first_ = eq(lo, "0");
  char *head = first_ ? "" : fmt("{%s[0..%s]}", s, lo);
  put_right(F, w.w[a].from, w.w[c].to, puts ? fmt("$\"%s{%s}{%s}\"", head, more, first_ ? s : fmt("%s[%s..]", s, lo)) : first_ ? fmt("%s[%s..]", s, more) : fmt("$\"%s{%s[%s+%s..]}\"", head, s, lo, more));
}
static bool plain_or_long(Words *w, int from, int to) { /* a.b.c, and a.parts.length() */
  if (to > from + 4 && same_word(w, to - 3, "length") && sign(w, to - 4, '.') && sign(w, to - 2, '(') && sign(w, to - 1, ')')) to -= 4;
  if (from >= to || !sign(w, from, 'a')) return false;
  for (int i = from + 1; i < to;) { /* a.keys[i].n */
    if (sign(w, i, '.') && sign(w, i + 1, 'a')) i += 2;
    else if (sign(w, i, '[') && (sign(w, i + 1, 'a') || sign(w, i + 1, '0')) && sign(w, i + 2, ']') && i + 2 < to) i += 3;
    else return false;
  }
  return true;
}
static void mend_compare(Node *n) { /* a.CompareTo(b)>0: a>b */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1), c = sign(&w, name + 1, '(') ? closing(&w, name + 1, w.n) : w.n, k = c + 1;
  if (c >= w.n || a < 0) return;
  while (k < w.n && strchr("=!<>", w.w[k].k)) k++;
  if (k > c + 1 && k < c + 4 && same_word(&w, k, "0")) put_right(F, w.w[a].from, w.w[k].to, fmt("%s%s%s", part(&w, a, name - 1), part(&w, c + 1, k), part(&w, name + 2, c)));
  else if (k == c + 1 && plain_or_long(&w, a, name - 1) && (plain_or_long(&w, name + 2, c) || (c == name + 3 && strchr("0\"'", w.w[name + 2].k)))) { /* return this.n.CompareTo(other.n); */
    char *x = part(&w, a, name - 1), *y = part(&w, name + 2, c);
    put_right(F, w.w[a].from, w.w[c].to, fmt("(%s<%s?-1:%s>%s?1:0)", x, y, x, y));
  }
}
static char *comparison_of(const char *op, int than) { /* <0 is ==Comparison.Less, >=0 is !=Comparison.Less */
  bool with = eq(op, "==") || eq(op, "!="), other = eq(op, "!=") || eq(op, "<=") || eq(op, ">=");
  if (!with && than) return 0;
  return fmt("%sComparison.%s", other ? "!=" : "==", with ? (than < 0 ? "Less" : than ? "Greater" : "Equal") : (*op == '<') != other ? "Less" : "Greater");
}
static void mend_zero(Node *n) { /* a.compare(b)<0 */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), k = i;
  while (k < w.n && k < i + 2 && strchr("=!<>", w.w[k].k)) k++;
  int minus = sign(&w, k, '-');
  if (k == i || !(same_word(&w, k + minus, "0") || same_word(&w, k + minus, "1"))) return;
  char *new_ = comparison_of(n->s, same_word(&w, k + minus, "0") ? 0 : minus ? -1 : 1);
  if (new_) put_right(F, w.w[i].from, w.w[k + minus].to, new_);
}
static void mend_order(Node *n) { /* a<b of two dates: a.compare(b)==Comparison.Less */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), k = i, a = value_start(&w, i);
  while (k < w.n && k < i + 2 && strchr("=!<>", w.w[k].k)) k++;
  int e = value_end(&w, k, w.n);
  if (k == i || a < 0 || e == k) return;
  if (core(n->a->t)->k == T_ENUM) { /* two cases of an enum: the numbers of them */
    char *x = part(&w, a, i), *y = part(&w, k, e);
    put_right(F, w.w[a].from, w.w[e - 1].to, fmt("%s.code()%s%s.code()", value_end(&w, a, i) == i && path_end(&w, a) == i - 1 ? x : fmt("(%s)", x), n->s, path_end(&w, k) == e - 1 ? y : fmt("(%s)", y)));
    return;
  }
  put_right(F, w.w[a].from, w.w[e - 1].to, fmt("%s.compare(%s)%s", part(&w, a, i), part(&w, k, e), comparison_of(n->s, 0)));
}
static void mend_or(Node *n) { /* counts.get(word,0), counts.GetValueOrDefault(word,0): (counts.get(word)??0) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1), c = sign(&w, name + 1, '(') ? closing(&w, name + 1, w.n) : w.n;
  if (c >= w.n || a < 0) return;
  int z = find_sign(&w, name + 2, c, ',');
  if (z < c - 1) put_right(F, w.w[a].from, w.w[c].to, fmt("(%s.get(%s)??%s)", part(&w, a, name - 1), part(&w, name + 2, z), part(&w, z + 1, c)));
}
static void mend_this(Node *n) { /* area() in a function of a struct that has it, or its original: this.area() */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  if (same_word(&w, i, n->s) && !of_another(&w, i)) put_right(F, w.w[i].from, w.w[i].from, "this.");
}
static void mend_front(int at, const char *field) { /* m.keys.first() in a function of the struct that has m: this.m.keys.first() */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (sign(&w, i, '.')) i--;
  while (i > 1 && sign(&w, i - 1, '.') && sign(&w, i - 2, 'a')) i -= 2;
  if (same_word(&w, i, field) && !of_another(&w, i)) put_right(F, w.w[i].from, w.w[i].from, "this.");
}
static void mend_setter(Node *n) { /* t.size=5; where T has void set_size(int value): t.set_size(5); */
  Words w = words_at(F, n->a->at);
  int first = word_index(&w, first_at(n->a, n->a->at)), i = word_index(&w, n->a->at);
  while (i < w.n && !(same_word(&w, i, n->a->s) && sign(&w, i - 1, '.')) && !sign(&w, i, ';')) i++;
  int op = i + 1 < w.n && strchr("+-*/%", w.w[i + 1].k) ? i + 2 : i + 1, s = find_sign(&w, i, w.n, ';');
  if (!same_word(&w, i, n->a->s) || !sign(&w, op, '=') || s >= w.n || first >= i) return;
  char *value = part(&w, op + 1, s), *name = small_name(n->a->s);
  put_right(F, w.w[i].from, w.w[s].from, op == i + 1 ? fmt("set_%s(%s)", name, value) : fmt("set_%s(%s.%s()%s(%s))", name, part(&w, first, i - 1), name, word_at(&w, i + 1), value));
}
static void mend_or_zero(Node *n) { /* found=found.GetValueOrDefault(); of a list: if(found==null){found=0;}, and nothing where the values are objects */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  while (i < w.n && !same_word(&w, i, "GetValueOrDefault") && !same_word(&w, i, "get_value_or_default")) i++;
  if (!sign(&w, i - 2, 'a') || !sign(&w, i - 3, '=') || !sign(&w, i + 1, '(') || !sign(&w, i + 2, ')') || !sign(&w, i + 3, ';')) return;
  Type *t = real(n->kids[0]->t);
  if (t->k == T_MAYBE) t = real(t->of);
  char *x = word_at(&w, i - 2), *zero = t->k == T_INT ? "0" : t->k == T_FLOAT ? "0.0" : t->k == T_BOOL ? "false" : t->k == T_ENUM && !t->def->data && t->def->nfields ? fmt("%s.%s", t->def->name, t->def->fields[0].name) : 0;
  if (same_word(&w, i - 4, x)) put_right(F, w.w[i - 4].from, w.w[i + 3].to, zero ? fmt("if(%s==null){%s=%s;}", x, x, zero) : "");
}
static void mend_or_none(Node *n, Type *of) { /* counts.GetValueOrDefault(word): (counts.get(word)??0). names.GetValueOrDefault(id), a text or an object: names.get(id) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1), c = sign(&w, name + 1, '(') ? closing(&w, name + 1, w.n) : w.n;
  if (c >= w.n || a < 0) return;
  bool counts_ = of->k == T_OPEN && c + 1 < w.n && strchr("+-*/<>", w.w[c + 1].k) != 0;
  if (of->k == T_OPEN && !counts_) return;
  const char *none = counts_ || of->k == T_INT ? "0" : of->k == T_FLOAT ? "0.0" : of->k == T_BOOL ? "false" : 0;
  char *get = fmt("%s.get(%s)", part(&w, a, name - 1), part(&w, name + 2, c));
  put_right(F, w.w[a].from, w.w[c].to, none ? fmt("(%s??%s)", get, none) : get);
}
static void mend_its_name(Node *n) { /* a=1;ys=[a*2 for a in xs]: its variable gets another name */
  Words w = words_at(F, n->at);
  int o = word_index(&w, first_at(n->a, n->at)), deep = 0;
  for (; o >= 0; o--) { if (strchr(")]}", w.w[o].k)) deep++; if (strchr("([{", w.w[o].k) && deep-- == 0) break; }
  if (o < 0 || !sign(&w, o, '[')) return;
  int c = closing(&w, o, w.n), f = o + 1, s = c;
  for (; f < c && !same_word(&w, f, "for"); f++) if (strchr("([{", w.w[f].k)) f = closing(&w, f, c);
  if (c >= w.n || !same_word(&w, f + 1, n->s) || !same_word(&w, f + 2, "in")) return;
  for (int k = f + 3; k < c; k++) { if (strchr("([{", w.w[k].k)) { k = closing(&w, k, c); continue; } if (same_word(&w, k, "if")) { s = k; break; } }
  char *new_ = free_name(&w, n->s);
  put_right(F, w.w[o + 1].from, w.w[f + 1].to, fmt("%s for %s", named_anew(part(&w, o + 1, f), n->s, new_), new_));
  if (s < c) put_right(F, w.w[s].from, w.w[c].from, named_anew(part(&w, s, c), n->s, new_));
}
static void mend_no_value(int at, const char *name) { /* maybe.Value: maybe */
  Words w = words_at(F, at);
  int i = word_index(&w, at) + 1;
  if (sign(&w, i - 1, '.') && same_word(&w, i, name) && !sign(&w, i + 1, '(')) put_right(F, w.w[i - 1].from, w.w[i].to, "");
}
static void mend_field(int at, const char *name, const char *new_) { /* names.length: names.length(). date.year(): date.year */
  Words w = words_at(F, at);
  int i = word_index(&w, at) + 1;
  if (!of_it(&w, i) || !same_word(&w, i, name)) return;
  bool called = sign(&w, i + 1, '('), gives = new_[strlen(new_) - 1] != ')';
  if (called && (!gives || !sign(&w, i + 2, ')'))) return;
  put_right(F, w.w[i].from, called ? w.w[i + 2].to : w.w[i].to, fmt("%s", new_));
}
static void mend_group(int at) { /* m[1]: m.groups[1] */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  if (sign(&w, i, '[')) put_right(F, w.w[i].from, w.w[i].from, ".groups");
}
static void mend_plus(int at) { /* a+b with a text: $"{a}{b}" */
  Words w = words_at(F, at);
  int i = word_index(&w, at), a = strchr("+*", i < w.n ? w.w[i].k : '-') ? value_start(&w, i) : -1, b = i + 1;
  if (a < 0 || (a > 0 && strchr("+-*/%", w.w[a - 1].k))) return;
  for (; b < w.n && !strchr(";,)]}?:=<>!|&+", w.w[b].k) && !same_word(&w, b, "for") && !same_word(&w, b, "if"); b++) if (strchr("([{", w.w[b].k)) b = closing(&w, b, w.n); /* ["-"+x for x in xs if ...] */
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
static void mend_found(int at, bool there) { /* s.find("x")>=0: s.find("x")!=null */
  Words w = words_at(F, at);
  int i = word_index(&w, at), e = i + 1;
  if (!strchr("=!<>", i < w.n ? w.w[i].k : ';')) return;
  while (e < w.n && strchr("=-", w.w[e].k)) e++;
  if (sign(&w, e, '0')) put_right(F, w.w[i].from, w.w[e].to, there ? "!=null" : "==null");
}
static void mend_last(int at) { /* xs[-1]: xs[xs.length()-1]. xs[-2..] too */
  Words w = words_at(F, at);
  int i = word_index(&w, at), a;
  while (i > 0 && !sign(&w, i, '[')) i--;
  a = sign(&w, i, '[') ? value_start(&w, i) : -1;
  if (a < 0 || !plain_path(&w, a, i) || !sign(&w, i + 1, '-') || !sign(&w, i + 2, '0') || !(sign(&w, i + 3, ']') || pair(&w, i + 3, ".."))) return;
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
static void mend_reversed(Node *n, bool text) { /* xs.reversed(): [xs[xs.length()-1-i] for i in 0..xs.length()] */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1);
  if (a < 0 || !sign(&w, name - 1, '.') || !same_word(&w, name, n->s) || !sign(&w, name + 1, '(') || !sign(&w, name + 2, ')')) return;
  char *of = part(&w, a, name - 1), *each = "i";
  for (int k = 2; word_in(&w, 0, w.n, each); k++) each = fmt("i%d", k);
  if (text) put_right(F, w.w[name].from, w.w[name + 2].to, "chars().reversed().text()");
  else if (plain_path(&w, a, name - 1)) put_right(F, w.w[a].from, w.w[name + 2].to, fmt("[%s[%s.length()-1-%s] for %s in 0..%s.length()]", of, of, each, each, of));
}
static void mend_same_things(Node *n) { /* xs.ToList() where things that change are in it: the same things in a new list, [x for x in xs]. xs.clone() copies them too */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1);
  if (a < 0 || !sign(&w, name - 1, '.') || !same_word(&w, name, n->s) || !sign(&w, name + 1, '(') || !sign(&w, name + 2, ')')) return;
  char *of = part(&w, a, name - 1), *each = "each";
  for (int k = 2; word_in(&w, 0, w.n, each); k++) each = fmt("each%d", k);
  put_right(F, w.w[a].from, w.w[name + 2].to, sign(&w, a, '[') && closing(&w, a, w.n) == name - 2 ? of : fmt("[%s for %s in %s]", each, each, of));
}
static void mend_two_lists(int at) { /* xs+[y]: xs.concatenate([y]) */
  Words w = words_at(F, at);
  int i = word_index(&w, at);
  while (i < w.n && !sign(&w, i, '+')) i++;
  int a = value_start(&w, i), e = value_end(&w, i + 1, w.n);
  if (i < w.n && a >= 0 && e > i + 1 && !sign(&w, i + 1, '=')) put_right(F, w.w[a].from, w.w[e - 1].to, fmt("%s.concatenate(%s)", part(&w, a, i), bare_(&w, i + 1, e)));
}
static void mend_no_null(int at) { /* t=file.read(p);if(t==null){t="";}: t=match(file.read(p)){Ok(value)=>value,Err(_)=>""};. at: the == */
  Words w = words_at(F, at);
  int i = word_index(&w, at), n = i - 1, o = i - 2;
  while (i < w.n && !same_word(&w, i, "null") && i < n + 5) i++;
  if (!same_word(&w, i, "null") || !sign(&w, n, 'a') || !sign(&w, o, '(') || !same_word(&w, o - 1, "if") || !sign(&w, i + 1, ')') || !sign(&w, i + 2, '{') || !sign(&w, o - 2, ';')) return;
  char *name = word_at(&w, n);
  int c = closing(&w, i + 2, w.n), e = o - 3, a;
  while (e > 0 && !strchr(";{}", w.w[e].k)) e--;
  a = e + 1;
  int eq_ = find_sign(&w, a, o - 2, '=');
  if (c >= w.n || eq_ >= o - 2 || !same_word(&w, eq_ - 1, name) || same_word(&w, c + 1, "else")) return;
  char *value = free_name(&w, "value"), *other = 0;
  bool out = false;
  if (same_word(&w, i + 3, name) && sign(&w, i + 4, '=') && find_sign(&w, i + 5, c, ';') == c - 1) other = part(&w, i + 5, c - 1);
  int last = c - 1;
  while (last > i + 2 && !(strchr(";{}", w.w[last - 1].k))) last--;
  out = in_words(&w, last, leaves_);
  if (!other && !out) return;
  put_right(F, w.w[a].from, w.w[c].to, fmt("%s=match(%s){Ok(%s)=>%s,Err(_)=>%s};", part(&w, a, eq_), part(&w, eq_ + 1, o - 2), value, value, other ? other : part(&w, i + 2, c + 1)));
}
static void mend_else(Node *n) { /* t=file.read(p).unwrap_or("");: t=match(file.read(p)){Ok(value)=>value,Err(_)=>""}; */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), c = closing(&w, name + 1, w.n), a = value_start(&w, name - 1);
  if (a < 2 || c >= w.n || !sign(&w, c + 1, ';') || !(sign(&w, a - 1, '=') || same_word(&w, a - 1, "return")) || !(eq(n->s, "unwrap_or") || eq(n->s, "or_else") || eq(n->s, "unwrap_or_default")) || n->n != 2) return;
  char *value = free_name(&w, "value");
  put_right(F, w.w[a].from, w.w[c].to, fmt("match(%s){Ok(%s)=>%s,Err(_)=>%s}", part(&w, a, name - 1), value, value, part(&w, name + 2, c)));
}
static void mend_since(Node *n) { /* b-a of two dates: b.since(a) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), a = sign(&w, i, '-') ? value_start(&w, i) : -1, e = value_end(&w, i + 1, w.n);
  if (a >= 0 && e > i + 1) put_right(F, w.w[a].from, w.w[e - 1].to, fmt("%s.since(%s)", part(&w, a, i), bare_(&w, i + 1, e)));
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
static void mend_other_name(int at, const char *old) { /* bits=0;...bits.and(bits,1): the variable gets another name, because bits.and is in the library */
  Words w = words_at(F, at);
  Def *in = 0;
  for (int i = 0; i < ndefs; i++) if (defs[i]->f == F && !defs[i]->outer) in = defs[i];
  if (!in || in->k != D_FUNCTION) return;
  for (int i = 0; i < in->nfields; i++) if (eq(in->fields[i].name, old)) return; /* others may say this name */
  char *new_ = free_name(&w, old);
  Buf b = {0};
  put(&b, "");
  for (char *p = w.s; *p;) { /* what belongs to the library is another word for a moment */
    size_t len = strlen(old), m = len + 1;
    if (!strncmp(p, old, len) && p[len] == '.' && !(p > w.s && (name_sign(p[-1]) || p[-1] == '.'))) {
      while (name_sign(p[m])) m++;
      Def *lib = p[m] == '(' ? find_def(&library_file, at, slice(p, 0, (int)m), D_FUNCTION, D_FUNCTION) : 0;
      if (p[m] == '(' && (built(F, slice(p, 0, (int)m)) >= 0 || (lib && lib->f->lib))) { put(&b, "\1"); p += len; continue; }
    }
    put_n(&b, p++, 1);
  }
  char *all = named_anew(b.p, old, new_);
  Buf out = {0};
  put(&out, "");
  for (char *p = all; *p; p++) if (*p == 1) put(&out, old); else put_n(&out, p, 1);
  put_right(F, 0, (int)strlen(w.s), out.p);
}
static void mend_own_copy(int at, const char *name) { /* tags=[quote(x) for x in this.tags];...tags.join(","): who writes this.tags for the field means a variable by tags. it gets another name in this function */
  Words w = words_at(F, at);
  int i = word_index(&w, at), e = find_sign(&w, i, w.n, ';'), from = -1, to = 0, times = 0;
  if (!same_word(&w, i, name) || !sign(&w, i + 1, '=') || pair(&w, i + 1, "==") || e >= w.n) return;
  Piece top = piece_at(&w, 0, w.n, true);
  if (!is_holder(&top)) return;
  for (int k = first_inside(&w, &top); k < top.b - 1;) { Piece in = piece_at(&w, k, top.b - 1, false); if (in.k == 'f' && in.open >= 0 && in.open < i && i < in.b) { from = in.open; to = in.b; } k = in.b > k ? in.b : k + 1; }
  if (from < 0) return;
  bool same = sign(&w, i + 3, '.') && same_word(&w, i + 2, "this") && same_word(&w, i + 4, name) && e == i + 5, made = sign(&w, i + 2, '[') && closing(&w, i + 2, w.n) == e - 1, field = same;
  for (int k = i + 2; k + 2 < e; k++) field |= same_word(&w, k, "this") && sign(&w, k + 1, '.') && same_word(&w, k + 2, name);
  for (int k = from; k < to; k++) times += same_word(&w, k, name) && !sign(&w, k - 1, '.') && sign(&w, k + 1, '=') && !pair(&w, k + 1, "==");
  bool copy = false; /* lo=this.lo+o.lo;...return Wide(lo:lo); */
  for (int k = e; k + 2 < to; k++) copy |= same_word(&w, k, name) && sign(&w, k + 1, ':') && same_word(&w, k + 2, name) && strchr("(,", w.w[k - 1].k);
  if (!field || !(same || copy || (made && times == 1)) || !word_in(&w, e, to, name)) return;
  put_right(F, w.w[from].from, w.w[to - 1].to, named_anew(part(&w, from, to), name, free_name(&w, fmt("own_%s", name))));
}
static bool function_at(Words *w, int i, int *from, int *to) { /* the function in which word i stands */
  Piece top = piece_at(w, 0, w->n, true);
  *from = -1;
  if (top.k == 'f') { *from = 0; *to = top.b; }
  if (is_holder(&top)) for (int k = first_inside(w, &top); k < top.b - 1;) { Piece in = piece_at(w, k, top.b - 1, false); if (in.k == 'f' && in.a <= i && i < in.b) { *from = in.a; *to = in.b; } k = in.b > k ? in.b : k + 1; }
  return *from >= 0;
}
static void mend_capital(int at, const char *name) { /* E=1000;...x/E in a function: e=1000;...x/e */
  Words w = words_at(F, at);
  int i = word_index(&w, at), from, to;
  if (!same_word(&w, i, name) || !function_at(&w, i, &from, &to)) return;
  char *small_ = small_name(name);
  static const char *const words_[] = {"in", "is", "or", "if", "do", "as", "try", "for", "match", "enum", "test", "null", "true", "false", "return", "this", "int", "bool", "char", "string", "float", 0};
  for (int k = 0; words_[k]; k++) if (eq(small_, words_[k])) small_ = fmt("%s_", small_);
  put_right(F, w.w[from].from, w.w[to - 1].to, named_anew(part(&w, from, to), name, free_name(&w, small_)));
}
static void mend_bytes(int at, const char *name) { /* word=[];word.push(bytes[i]);...word.text(): u8[] word=[]; */
  Words w = words_at(F, at);
  int i = word_index(&w, at), from, to;
  if (!function_at(&w, i, &from, &to)) return;
  for (int k = from + 1; k < i; k++) {
    if (!same_word(&w, k, name) || !strchr(";{}", w.w[k - 1].k) || !sign(&w, k + 1, '=') || !sign(&w, k + 2, '[') || !sign(&w, k + 3, ']') || !sign(&w, k + 4, ';')) continue;
    int o = k - 1, deep = 0;
    for (; o > from; o--) { if (sign(&w, o, '}')) deep++; if (sign(&w, o, '{') && !deep--) break; }
    if (closing(&w, o, to) < i) continue; /* another variable, which has ended */
    put_right(F, w.w[k].from, w.w[k].from, "u8[] ");
    return;
  }
}
static bool read_behind(int at, const char *name) { /* for(x in xs){...} with an x that is there already: in some languages it is the same one afterwards */
  Words w = words_at(F, at);
  int i = word_index(&w, at), open = find_sign(&w, i, w.n, '{'), e = closing(&w, open, w.n), deep = 0;
  for (int k = 0; k < i; k++) deep += sign(&w, k, '{') ? 1 : sign(&w, k, '}') ? -1 : 0;
  for (int k = e + 1; k < w.n && deep > 0; k++) {
    deep += sign(&w, k, '{') ? 1 : sign(&w, k, '}') ? -1 : 0;
    if (!word_in(&w, k, k + 1, name)) continue;
    if (!same_word(&w, k, name)) return true;
    int in = k, up = 0; /* xs.map(x=>x+1)  [x+1 for x in xs]  for(x in xs){...}: these are other ones */
    if (same_word(&w, k + 1, "in") && sign(&w, k - 1, '(') && same_word(&w, k - 2, "for") && closing(&w, k - 1, w.n) + 1 < w.n) { int b = closing(&w, k - 1, w.n) + 1; k = sign(&w, b, '{') ? closing(&w, b, w.n) : b; continue; }
    while (in > e && !(strchr("([{", w.w[in].k) && !up)) { up += strchr(")]}", w.w[in].k) ? 1 : strchr("([{", w.w[in].k) ? -1 : 0; in--; }
    bool other = sign(&w, in, '(') && in + 1 == k && pair(&w, k + 1, "=>");
    for (int j = in; sign(&w, in, '[') && j < closing(&w, in, w.n); j++) other |= same_word(&w, j, "for") && same_word(&w, j + 1, name) && same_word(&w, j + 2, "in");
    if (!other) return true;
    k = closing(&w, in, w.n);
  }
  return e >= w.n;
}
static void mend_bound(int at, const char *name, bool list) { /* match(e){Turn(code){...code...}}, for(x in xs){...x...}, where the struct has code and x: what the pattern or the loop gives is meant, and it gets another name there */
  Words w = words_at(F, at);
  int i = word_index(&w, at), e, deep = 0;
  if (list) { while (i > 0 && !(sign(&w, i, '[') && !deep)) { deep += strchr(")]}", w.w[i].k) ? 1 : strchr("([{", w.w[i].k) ? -1 : 0; i--; } e = closing(&w, i, w.n); }
  else e = closing(&w, find_sign(&w, i, w.n, '{'), w.n);
  if (e >= w.n || i >= e || !word_in(&w, i, e, name)) return;
  put_right(F, w.w[i].from, w.w[e].to, named_anew(part(&w, i, e + 1), name, free_name(&w, fmt("this_%s", name))));
}
static void mend_other_kind(int at, const char *name) { /* renamed=Map(); where the struct has int renamed: a variable of its own. it gets another name in this function, this.renamed stays what it is */
  Words w = words_at(F, at);
  int i = word_index(&w, at), from = -1, to = 0;
  if (!same_word(&w, i, name) || !sign(&w, i + 1, '=') || pair(&w, i + 1, "==")) return;
  Piece top = piece_at(&w, 0, w.n, true);
  if (!is_holder(&top)) return;
  for (int k = first_inside(&w, &top); k < top.b - 1;) { Piece in = piece_at(&w, k, top.b - 1, false); if (in.k == 'f' && in.open >= 0 && in.open < i && i < in.b) { from = in.open; to = in.b; } k = in.b > k ? in.b : k + 1; }
  if (from < 0) return;
  for (int k = from; k < i; k++) if (same_word(&w, k, name) && !sign(&w, k - 1, '.')) return; /* before that it was the field */
  put_right(F, w.w[from].from, w.w[to - 1].to, named_anew(part(&w, from, to), name, free_name(&w, fmt("own_%s", name))));
}
static void mend_clear(Node *n, const char *space) { /* xs.clear();: everybody who has the list sees it, so xs=[]; would not be the same */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), a = value_start(&w, name - 1);
  if (a < 0 || !sign(&w, name + 1, '(') || !sign(&w, name + 2, ')') || !sign(&w, name + 3, ';') || !plain_path(&w, a, name - 1) || (a && !strchr("{};", w.w[a - 1].k))) return;
  char *x = part(&w, a, name - 1), *it = free_name(&w, "it");
  char *made = eq(space, "list") ? fmt("while(%s.length()>0){%s.pop();}", x, x) : eq(space, "map") ? fmt("for(%s in %s.keys()){%s.remove(%s);}", it, x, x, it) : eq(space, "set") ? fmt("for(%s in %s.clone()){%s.remove(%s);}", it, x, x, it) : 0;
  if (made) put_right(F, w.w[a].from, w.w[name + 3].to, made);
}
static void mend_compared(Def *d, Def *by) { /* class Card has int CompareTo(Card other): compare, which sort() asks for, gives the same as a Comparison */
  if (!by || by->k != D_FUNCTION || by->nfields != 2 || !by->ret || d->f->lib || d->nfrom) return;
  Words w = words_at(d->f, d->at);
  int i = word_index(&w, d->at);
  while (i < w.n && !same_word(&w, i, d->name)) i++;
  while (i < w.n && !sign(&w, i, '{')) i++;
  int c = i < w.n ? closing(&w, i, w.n) : w.n;
  if (c < w.n) put_right(d->f, w.w[c].from, w.w[c].from, fmt("Comparison compare(%s other){by=this.compare_to(other);if(by<0){return Comparison.Less;}if(by>0){return Comparison.Greater;}return Comparison.Equal;}", d->name));
}
static void mend_truth_bits(Node *n, bool asks) { /* ok&=x>1; any=any|seen; with bool: (ok&&x>1). both sides are always asked: if the right one calls something, it stands first */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  while (i > 0 && !same_word(&w, i, "bits")) i--;
  if (!same_word(&w, i, "bits") || !sign(&w, i + 3, '(')) return;
  int c = closing(&w, i + 3, w.n), z = c < w.n ? find_sign(&w, i + 4, c, ',') : c;
  bool or_ = same_word(&w, i + 2, "or"), xor_ = same_word(&w, i + 2, "xor");
  if (z >= c || find_sign(&w, z + 1, c, ',') < c || !(or_ || xor_ || same_word(&w, i + 2, "and")) || (asks && !xor_ && z != i + 5)) return;
  char *a = part(&w, i + 4, z), *b = part(&w, z + 1, c), *how = xor_ ? "!=" : or_ ? "||" : "&&";
  if (z > i + 5 && strpbrk(a, "=<>&|?!")) a = fmt("(%s)", a);
  if (c > z + 2 && strpbrk(b, "=<>&|?!")) b = fmt("(%s)", b);
  put_right(F, w.w[i].from, w.w[c].to, asks && !xor_ ? fmt("(%s%s%s)", b, how, a) : fmt("(%s%s%s)", a, how, b));
}
static void mend_letter_code(Node *n) { /* bits.xor(h,c): bits.xor(h,c.code()) */
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e = value_end(&w, i, w.n);
  if (e > i && i > 0 && strchr("(,", w.w[i - 1].k) && strchr("),", w.w[e].k)) put_right(F, w.w[e - 1].to, w.w[e - 1].to, ".code()");
}
static void mend_own_text(Node *n, bool maybe) { /* $"{pet}" where Pet has string to_string(): $"{pet.to_string()}"   {owner.pet} that may be null: {(owner.pet==null?"null":owner.pet.to_string())} */
  Words w = words_at(F, first_at(n, n->at));
  (void)w;
  char *s = F->text;
  int i = first_at(n, n->at), deep = 0;
  bool shut = false; /* {(a-b).Amount}: it began inside of the ( ) */
  for (; s[i]; i++) { if (strchr("([{", s[i])) deep++; if (strchr(")]}", s[i])) { if (deep) deep--; else if (s[i] == ')') { shut = true; continue; } else break; } if (strchr(",:", s[i]) && !deep) break; if (strchr("+-*/%\"?", s[i]) && !deep) return; }
  if (maybe) {
    int from = first_at(n, n->at), k = from, had = nmends;
    while (name_sign(s[k]) || s[k] == '.') k++;
    char *x = slice(s, from, i);
    if (k == i && s[i]) put_right(F, from, i, fmt("(%s==null?\"null\":%s.to_string())", x, x));
    own_text |= nmends > had;
    return;
  }
  if (n->k == N_TRY && s[i] && !shut) { int had = nmends, from = first_at(n, n->at); put_right(F, from, i, fmt("(%s).to_string()", slice(s, from, i))); own_text |= nmends > had; return; }
  if (s[i]) { int had = nmends; put_right(F, i, i, ".to_string()"); own_text |= nmends > had; }
}
static void mend_shown(Node *n, const char *type) { /* $"{pets.get(k)}" where Pet has string to_string(), and there can be none: $"{shown_pet(pets.get(k))}", a function of its own */
  char *s = F->text, *name, low[80];
  int i = first_at(n, n->at), from = i, deep = 0, had = nmends, m = 0;
  for (; s[i]; i++) { if (strchr("([{", s[i])) deep++; if (strchr(")]}", s[i]) && !deep--) break; if (strchr(",:", s[i]) && !deep) break; if (strchr("+-*/%\"?", s[i]) && !deep) return; }
  if (!s[i] || strlen(type) > 60 || F->lib) return;
  for (const char *t = type; *t; t++) { if (!name_sign(*t)) return; if (t > type && isupper((unsigned char)*t) && !isupper((unsigned char)t[-1])) low[m++] = '_'; low[m++] = (char)tolower((unsigned char)*t); }
  low[m] = 0;
  name = fmt("shown_%s", low);
  Def *there = find_def(F, n->at, name, D_FUNCTION, D_FUNCTION);
  bool told = there != 0;
  for (int k = 0; k < nmends && !told; k++) told = strstr(mends[k].text, fmt("string %s(", name)) != 0;
  put_right(F, from, i, fmt("%s(%s)", name, slice(s, from, i)));
  if (!told) { int e = (int)strlen(s); put_right(F, e, e, fmt("\nstring %s(%s value){\n  if(value==null){\n    return \"null\";\n  }\n  return value.to_string();\n}\n", name, type)); }
  own_text |= nmends > had;
}
static void mend_letter(Node *n) { /* vowels.contains(c) with a char: vowels.contains($"{c}") */
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e = value_end(&w, i, w.n);
  if (e > i && i > 0 && strchr("(,", w.w[i - 1].k) && strchr("),", w.w[e].k)) put_right(F, w.w[i].from, w.w[e - 1].to, fmt("$\"{%s}\"", part(&w, i, e)));
}
static bool only_asked(Words *w, int i, int e) { /* if(a||b), !(a||b), a||b?x:y. in print(a||b) and x=a||b another language gives a or b itself */
  for (int o = i - 1, deep = 0; o >= 0; o--) {
    if (strchr(")]}", w->w[o].k)) deep++;
    if (!deep && same_word(w, o, "if")) return true;
    if (!strchr("([{", w->w[o].k) || deep-- > 0) { if (deep || !strchr(";,=", w->w[o].k) || (sign(w, o, '=') && (strchr("=!<>", w->w[o - 1].k) || sign(w, o + 1, '=')))) continue; }
    else if (sign(w, o, '(')) {
      int c = closing(w, o, w->n);
      if (same_word(w, o - 1, "if") || same_word(w, o - 1, "while") || sign(w, o - 1, '!')) return true;
      if (strchr("(&|", w->w[o - 1].k)) { e = c + 1; deep = 0; continue; }
      if (sign(w, c + 1, '?')) return true;
    }
    break;
  }
  while (e < w->n && !strchr(";,)]}?", w->w[e].k)) e = strchr("([{", w->w[e].k) ? closing(w, e, w->n) + 1 : e + 1;
  return sign(w, e, '?');
}
static void mend_out(Node *n) { /* xs.Remove(x); of C#: at=xs.find(x);if(at!=null){xs.remove(at);}  if(xs.Remove(x)){...}: the same, and if(at!=null){...} */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  if (same_word(&w, i, n->s)) i--;
  if (!sign(&w, i, '.') || !same_word(&w, i + 1, n->s) || !sign(&w, i + 2, '(')) return;
  int c = closing(&w, i + 2, w.n), first = i, a;
  while (first > 1 && (sign(&w, first, '.') || sign(&w, first - 1, '.'))) { first--; if (strchr(")]", w.w[first].k)) return; }
  for (a = first; a > 0 && !strchr("{};", w.w[a - 1].k); a--) { /* it has to be worked out once, and always, and first */
    if (strchr("&|?", w.w[a - 1].k) || pair(&w, a - 2, "=>")) return;
    if (sign(&w, a - 1, ')')) return;
  }
  if (a < 1 || c >= w.n || same_word(&w, a, "while") || same_word(&w, a, "for") || same_word(&w, a, "else") || same_word(&w, a, "match")) return;
  char *at = free_name(&w, "at"), *xs = part(&w, first, i), *x = part(&w, i + 3, c);
  char *does = fmt("%s=%s.find(%s);if(%s!=null){%s.remove(%s);}", at, xs, x, at, xs, at);
  if (a == first && sign(&w, c + 1, ';')) { put_right(F, w.w[a].from, w.w[c + 1].to, does); return; }
  put_right(F, w.w[a].from, w.w[a].from, does);
  put_right(F, w.w[first].from, w.w[c].to, sign(&w, first - 1, '!') ? fmt("(%s!=null)", at) : fmt("%s!=null", at));
}
static int next_comma(Words *w, int k, int c);
static int opening(Words *w, int c);
static void mend_added(Node *n) { /* ages.Add(k,v); of C# stops when the key is there: if(ages.contains(k)){...process.exit(134);}ages.put(k,v); */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  if (same_word(&w, i, n->s)) i--;
  if (F->lib || !sign(&w, i, '.') || !same_word(&w, i + 1, n->s) || !sign(&w, i + 2, '(')) return;
  int c = closing(&w, i + 2, w.n), m = next_comma(&w, i + 3, c), a = i - 1, o = 0;
  while (a > 1 && sign(&w, a, 'a') && sign(&w, a - 1, '.') && sign(&w, a - 2, 'a')) a -= 2;
  if (a < 1 || !sign(&w, a, 'a') || !strchr("{};", w.w[a - 1].k) || c >= w.n || !sign(&w, c + 1, ';') || m >= c || next_comma(&w, m + 1, c) < c) return;
  char *map = part(&w, a, i), *key = part(&w, i + 3, m), *front = "", *asks;
  bool plain = plain_path(&w, i + 3, m), lone = m == i + 4 && strchr("0\"'", w.w[i + 3].k) && *key != '$', known = false;
  for (o = a - 1; o > 0 && !(sign(&w, o, '{') && sign(&w, o - 1, ')') && opens_at(&w, o - 2) > 1 && !in_words(&w, opens_at(&w, o - 2) - 1, (const char *const[]){"if", "for", "while", "match", "foreach", "switch", 0})); o--) if (sign(&w, o, '}')) { o = opening(&w, o); if (o < 1) break; } /* the function around it */
  asks = fmt("%s.contains(%s)", map, key);
  for (int k = o > 0 ? o : 0; k + 3 < a && (plain || lone) && !known; k++) { /* it was asked before, or taken as found: if(!ages.contains(k)){ */
    if (!same_word(&w, k, word_at(&w, a))) continue;
    int q = k;
    while (sign(&w, q + 1, '.') && sign(&w, q + 2, 'a')) q += 2;
    if (!sign(&w, q + 1, '(') || !in_words(&w, q, (const char *const[]){"contains", "ContainsKey", "get", "has", "contains_key", "TryGetValue", 0}) || !eq(part(&w, k, q - 1), map)) continue;
    int z = closing(&w, q + 1, w.n);
    known = z < a && eq(part(&w, q + 2, next_comma(&w, q + 2, z)), key);
  }
  if (known) return;
  if (lone) { /* ages.Add("a",1);ages.Add("b",2);: all of them are said here, and no two are the same */
    bool first = false, twice = false;
    for (int k = o > 0 ? o : 0; k < a; k++) {
      if (!same_word(&w, k, word_at(&w, a)) || of_it(&w, k)) continue;
      if (a == i - 1 && sign(&w, k + 1, '=') && (sign(&w, k + 2, 'a')) && sign(&w, k + 3, '(') && sign(&w, k + 4, ')')) { first = true; twice = false; continue; } /* ages=Map(); */
      int q = k;
      while (sign(&w, q + 1, '.') && sign(&w, q + 2, 'a')) q += 2;
      if (!sign(&w, q + 1, '(') || !in_words(&w, q, (const char *const[]){"put", "Add", 0})) { twice = true; continue; }
      int y = next_comma(&w, q + 2, closing(&w, q + 1, w.n));
      twice |= y != q + 3 || !strchr("0\"'", w.w[q + 2].k) || eq(part(&w, q + 2, y), key);
    }
    for (int k = o > 0 ? o : 0; k < a; k++) if (in_words(&w, k, (const char *const[]){"for", "while", "foreach", 0}) && sign(&w, k + 1, '(') && statement_end(&w, k, w.n) > a) twice = true;
    if (first && !twice) return;
  }
  if (!plain && !lone) { char *name = free_name(&w, "key_"); front = fmt("%s=%s;", name, key); asks = fmt("%s.contains(%s)", map, name); key = name; }
  put_right(F, w.w[a].from, w.w[c + 1].to, fmt("%sif(%s){io.print_error($\"Unhandled exception. System.ArgumentException: An item with the same key has already been added. Key: {%s}\");process.exit(134);}%s.put(%s,%s);", front, asks, *key == '"' ? "\"\"" : key, map, key, part(&w, m + 1, c)));
}
static bool call_is_asked(Node *n) {
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at);
  if (same_word(&w, i, n->s)) i--;
  return sign(&w, i, '.') && sign(&w, i + 2, '(') && is_asked(&w, i, 0);
}
static bool takes_out(Node *n) { /* m.remove(k) of a Map: it gives what was there, or null */
  if (n->k == N_SOME && n->a) n = n->a;
  return n->k == N_CALL && eq(n->s, "remove") && ((n->a && n->a->t && core(n->a->t)->k == T_MAP) || (n->n && n->kids[0]->t && core(n->kids[0]->t)->k == T_MAP));
}
static void mend_as_code(Node *n) { /* int code(string s){return s[0];}: return s[0].code(); */
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e = value_end(&w, i, w.n);
  if (e > i && (e == w.n || strchr(";),]}", w.w[e].k)) && !strchr("+-*/%<>=&|?", i ? w.w[i - 1].k == '=' && !sign(&w, i - 2, '=') && !sign(&w, i - 2, '!') ? ';' : w.w[i - 1].k : ';')) put_right(F, w.w[e - 1].to, w.w[e - 1].to, ".code()");
}
static void mend_listed(Node *n) { /* string.Join(",",seen) of a Set: [x for x in seen].join(",") */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), dot = sign(&w, i, '.') ? i : i - 1, a = dot > 0 ? value_start(&w, dot) : -1;
  if (a < 0 || !sign(&w, dot, '.')) return;
  char *x = free_name(&w, "each");
  put_right(F, w.w[a].from, w.w[dot - 1].to, fmt("[%s for %s in %s]", x, x, part(&w, a, dot)));
}
static void mend_taken(Node *n) { /* bool drop(string k){return this.all.remove(k);}: return this.all.remove(k)!=null; */
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e = value_end(&w, i, w.n);
  if (e > i && strchr(";),", w.w[e].k)) put_right(F, w.w[e - 1].to, w.w[e - 1].to, "!=null");
}
static void mend_truth(Node *n) { /* if(!s): if(s=="")  if(xs): if(xs.length()>0)  if(found): if(found!=null) */
  Type *t = real(n->t);
  bool null = t->k == T_MAYBE || n->k == N_SOME; /* N_SOME: it may be null, and it is used here */
  if (t->k == T_MAYBE) t = real(t->of);
  if (t->k == T_BOOL) return; /* a bool that may be null: whether it is there is not what is asked */
  bool text = t->k == T_TEXT, number = t->k == T_INT || t->k == T_FLOAT, many = t->k == T_LIST || t->k == T_MAP || t->k == T_SET;
  if (!text && !number && !many && !null && t->k != T_STRUCT) return;
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e = value_end(&w, i, w.n);
  if (number && !null) while (e < w.n && strchr("+-*/%", w.w[e].k)) e = value_end(&w, e + 1, w.n);
  if (e <= i || i < 1 || !(strchr("(!&|", w.w[i - 1].k) || same_word(&w, i - 1, "if")) || !strchr(")&|;?],", w.w[e].k)) return;
  if (!sign(&w, i - 1, '!') && !only_asked(&w, i, e)) return;
  if (e == i + 1 && strchr("\"'0", w.w[i].k) && (strchr("&|", w.w[i - 1].k) || strchr("&|", w.w[e].k))) return; /* s=="a"||"b": it is not that "b" is not empty */
  bool not_ = sign(&w, i - 1, '!'), path = plain_path(&w, i, e), empty = text || number || many;
  char *x = part(&w, i, e), *is = text ? fmt("%s%s\"\"", x, not_ ? "==" : "!=") : many ? fmt("%s.length()%s0", x, not_ ? "==" : ">") : fmt("%s%s0", x, not_ ? "==" : "!="), *there = fmt("%s%snull", x, not_ ? "==" : "!=");
  if (many && path) null = !(n->k == N_NAME && n->slot && n->slot->by && n->slot->by->k == N_SET && n->slot->by->b && (n->slot->by->b->k == N_LIST || n->slot->by->b->k == N_COMP)); /* the type of an object does not say whether it may be null */
  if (takes_out(n)) empty = false;
  if (null && empty && !path) { /* it is worked out once */
    if (!many) put_right(F, w.w[i - not_].from, w.w[e - 1].to, fmt("(%s??%s)%s%s", x, text ? "\"\"" : "0", not_ ? "==" : "!=", text ? "\"\"" : "0"));
    return;
  }
  if (many && !path && strstr(x, ".get(")) return;
  char *new_ = null && empty ? fmt(sign(&w, i - not_ - 1, '(') && sign(&w, e, ')') ? "%s%s%s" : "(%s%s%s)", there, not_ ? "||" : "&&", is) : empty ? is : there;
  int a = i - not_;
  put_right(F, w.w[a].from, w.w[e - 1].to, sign(&w, a - 1, 'a') && w.w[a - 1].to == w.w[a].from ? fmt(" %s", new_) : new_);
}
static void mend_zeros(Node *p) { /* {n:0.00} with an int: {n:F2} */
  char *said = fmt(":%s}", p->fmt), *at = strstr(F->text + first_at(p->a, p->a->at), said);
  if (at) put_right(F, (int)(at - F->text) + 1, (int)(at - F->text) + (int)strlen(said) - 1, zero_format(p->fmt, (int)strlen(p->fmt)));
}
static void mend_width(Node *p, bool left) { /* {name:5}: {name,-5}  {n:5}: {n,5} */
  char *said = fmt(":%s}", p->fmt), *at = strstr(F->text + first_at(p->a, p->a->at), said);
  if (at) put_right(F, (int)(at - F->text), (int)(at - F->text) + 1, left ? ",-" : ",");
}
static void mend_float(Node *n, bool whole) { /* float half=n/2;: half=1.0*(n/2); */
  Words w = words_at(F, (int)n->v);
  int i = word_index(&w, (int)n->v), e = find_sign(&w, i, w.n, ';');
  if (!sign(&w, i + 2, '=') || e >= w.n) return;
  if (!whole) put_right(F, w.w[i].from, w.w[i + 1].from, "");
  else put_right(F, w.w[i].from, w.w[e].from, fmt(value_end(&w, i + 3, e) == e || !has_signs(&w, i + 3, e) ? "%s=1.0*%s" : "%s=1.0*(%s)", word_at(&w, i + 1), part(&w, i + 3, e)));
}
static void mend_no_type(Node *n) { /* float[] xs=...; xs=...; */
  Words w = words_at(F, (int)n->v);
  int i = word_index(&w, (int)n->v), e = i;
  while (e < w.n && !sign(&w, e + 1, '=')) e++;
  if (e > i && e < w.n) put_right(F, w.w[i].from, w.w[e].from, "");
}
static bool mend_int_list(File *f, Node *n, Type *t) { /* int[] xs=[math.wide(a)*b]; i64[] xs=...; it cuts what does not fit. any other: xs=...; */
  int from = (int)n->v, to = from;
  while (f->text[to] && f->text[to] != '=') to++;
  char *said = slice(f->text, from, to), *at = strstr(said, "float") ? 0 : strstr(said, "int");
  for (char *next = at; next && (next = strstr(next + 1, "int"));) at = next; /* Map<int,int[]>: the last one */
  if (!at) return false;
  F = f;
  if (t->k == T_INT && (t->w == 128 || t->w == -64)) put_right(f, from + (int)(at - said), from + (int)(at - said) + 3, "i64");
  else mend_no_type(n);
  complain(f, from, fmt("a variable is written without a type: %s=...;", n->a->s));
  return true;
}
static void mend_in_float(Node *n) { /* 5: 5.0. a+b: 1.0*(a+b) */
  Words w = words_at(F, first_at(n, n->at));
  int i = word_index(&w, first_at(n, n->at)), e;
  while (i > 1 && ((sign(&w, i - 1, '(') && !strchr("a)]", w.w[i - 2].k)) || (sign(&w, i - 1, '-') && strchr("(,[=:", w.w[i - 2].k)))) i--;
  for (e = i; e < w.n && !strchr("),];:}", w.w[e].k) && !same_word(&w, e, "for"); e++) if (strchr("([{", w.w[e].k)) e = closing(&w, e, w.n);
  if (e >= w.n || e == i || (sign(&w, e - 1, ')') && same_word(&w, e - 3, "parse_float"))) return; /* it can be null, and is a float already */
  char *last = word_at(&w, e - 1);
  if (e - i <= 2 && sign(&w, e - 1, '0') && !strpbrk(last, ".xXeE") && (e - i == 1 || sign(&w, i, '-'))) put_right(F, w.w[e - 1].to, w.w[e - 1].to, ".0");
  else put_right(F, w.w[i].from, w.w[e - 1].to, fmt(value_end(&w, i, e) == e || !has_signs(&w, i, e) ? "1.0*%s" : "1.0*(%s)", part(&w, i, e)));
}
static void mend_whole(Node *n) { /* int r=math.wide(a)*b%m;: i64 r=...; it cuts what does not fit. any other: r=...; */
  Words w = words_at(F, (int)n->v);
  int i = word_index(&w, (int)n->v);
  Type *t = core(n->b->t);
  if (sign(&w, i + 2, '=')) put_right(F, w.w[i].from, w.w[i + 1].from, t->w == 128 || t->w == -64 ? "i64 " : "");
}
static void mend_case(Node *n, Field *sub, int count) { /* Wrong.Bad(text:s,at:0): Wrong.Bad(s,0) */
  if (n->n != count) return;
  for (int i = 0; i < count; i++) if (!n->names[i] || !eq(n->names[i], sub[i].name)) return;
  for (int i = 0; i < count; i++) {
    int at = first_at(n->kids[i], n->kids[i]->at);
    Words w = words_at(F, at);
    int k = word_index(&w, at);
    if (sign(&w, k - 1, ':') && same_word(&w, k - 2, n->names[i])) put_right(F, w.w[k - 2].from, w.w[k].from, "");
  }
}
static void mend_call_cast(Node *n) { /* int(x): (int)(x), which is put right after that */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), c = closing(&w, i + 1, w.n);
  if (!sign(&w, i, 'a') || !sign(&w, i + 1, '(') || c >= w.n) return;
  if (plain_path(&w, i + 2, c)) put_right(F, w.w[i].from, w.w[c].to, fmt("(%s)%s", word_at(&w, i), part(&w, i + 2, c)));
  else put_right(F, w.w[i].from, w.w[i].to, fmt("(%s)", word_at(&w, i)));
}
static void mend_cast(Node *n, Type *t) { /* (int)x */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), minus = sign(&w, i + 3, '-'), e = value_end(&w, i + 3 + minus, w.n);
  if (!sign(&w, i, '(') || e == i + 3 + minus) return;
  char *x = part(&w, i + 3, e), *bare = bare_(&w, i + 3, e);
  bool real_ = eq(n->s, "float") || eq(n->s, "double"), whole = eq(n->s, "int") || eq(n->s, "long"), letter = eq(n->s, "char");
  char *new_ = whole && t->k == T_ENUM && !t->def->data ? fmt("%s.code()", x) : whole && t->k == T_FLOAT ? fmt("math.truncate(%s)", bare) : whole && t->k == T_INT ? x : whole && t->k == T_CHAR ? fmt("%s.code()", minus ? fmt("(%s)", x) : x) : letter && t->k == T_INT ? fmt("char.from_code(%s)", bare) : letter && t->k == T_CHAR ? x : real_ && (t->k == T_INT || t->k == T_FLOAT) ? fmt("(1.0*%s)", x) : 0;
  const char *mask = 0, *small_ = small_word(&w, i + 1);
  if (small_ && *small_ == 'u') mask = eq((char *)small_, "u8") ? "0xff" : eq((char *)small_, "u16") ? "0xffff" : eq((char *)small_, "u32") ? "0xffffffff" : 0;
  if (mask) new_ = t->k == T_INT ? fmt("bits.and(%s,%s)", bare, mask) : t->k == T_FLOAT ? fmt("bits.and(math.truncate(%s),%s)", bare, mask) : t->k == T_CHAR ? eq((char *)small_, "u32") ? fmt("%s.code()", x) : fmt("bits.and(%s.code(),%s)", x, mask) : 0;
  if (small_ && eq((char *)small_, "i128") && t->k == T_INT) new_ = fmt("math.wide(%s)", bare);
  if (new_) put_right(F, w.w[i].from, w.w[e - 1].to, new_);
}
static void mend_to_enum(Node *n, Def *d) { /* (Level)n: Level.values()[n] */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), e = value_end(&w, i + 3, w.n);
  bool numbered = false;
  if (!sign(&w, i, '(') || e == i + 3) return;
  for (int k = 0; k < d->nfields; k++) numbered |= d->fields[k].numbered;
  char *it = free_name(&w, "each");
  put_right(F, w.w[i].from, w.w[e - 1].to, numbered ? fmt("[%s for %s in %s.values() if %s.code()==%s][0]", it, it, n->s, it, part(&w, i + 3, e)) : fmt("%s.values()[%s]", n->s, bare_(&w, i + 3, e)));
}
static void mend_no_cast(Node *n) { /* (Card)c where c is a Card */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), e = value_end(&w, i + 3, w.n);
  if (sign(&w, i, '(') && e > i + 3) put_right(F, w.w[i].from, w.w[e - 1].to, part(&w, i + 3, e));
}
static void mend_code(int at, bool left, bool right) { /* c-'a': c.code()-'a'.code()  c==97: c.code()==97 */
  Words w = words_at(F, at);
  int i = word_index(&w, at), r = i + 1 + (i + 1 < w.n && strchr("=!<>", w.w[i].k) && sign(&w, i + 1, '=')), a = value_start(&w, i), b = value_end(&w, r, w.n);
  if (!strchr("+-*/%=!<>", i < w.n ? w.w[i].k : ';') || a < 0 || b == r) return;
  if (left) put_right(F, w.w[i - 1].to, w.w[i - 1].to, ".code()");
  if (right) put_right(F, w.w[b - 1].to, w.w[b - 1].to, ".code()");
}
static void mend_sorted(Node *n) { /* cards.sort_by(Card.cost): cards.sort_by([x.cost() for x in cards]) */
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), name = sign(&w, i, '.') ? i + 1 : path_end(&w, i), c = closing(&w, name + 1, w.n), a = name + 2, start;
  if (!sign(&w, name + 1, '(') || c >= w.n || !plain_path(&w, a, c) || (start = value_start(&w, name - 1)) < 0 || !plain_path(&w, start, name - 1)) return;
  char *of = part(&w, start, name - 1), *key = word_at(&w, c - 1);
  put_right(F, w.w[a].from, w.w[c - 1].to, sign(&w, c - 2, '.') ? fmt("[it.%s() for it in %s]", key, of) : fmt("[%s(it) for it in %s]", key, of));
}
static bool mended(const char *root) { /* writes the new texts. false: there was nothing to do */
  if (!nmends) { mends = weak; nmends = nweak; }
  if (!nmends) return false;
  in_order(mends, (size_t)nmends, sizeof *mends, by_spot); /* the last place of a file first */
  bool done = false;
  for (int i = 0; i < nmends;) {
    File *f = mends[i].f;
    char *text = f->text;
    int begins = (int)strlen(text) + 1;
    for (; i < nmends && mends[i].f == f; i++) if (mends[i].to <= begins && !(i && mends[i - 1].f == f && mends[i - 1].from == mends[i].from && mends[i - 1].to == mends[i].to)) {
      text = fmt("%s%s%s", slice(text, 0, mends[i].from), mends[i].text, text + mends[i].to);
      begins = mends[i].from;
    }
    keep_before(root, f->path, 0);
    FILE *out = fopen(fmt("%s/%s", root, f->path), "wb");
    if (out) { done = true; fputs(packed_text(text), out); fclose(out); }
  }
  return done;
}
