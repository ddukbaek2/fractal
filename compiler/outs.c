/* out of C#, in a function of the program:
     static bool Find(string s,char c,out int at){...at=i;return true;...}   if(!Find(s,'=',out int k))return;
   A function gives its result back, and several values are a struct:
     record FindResult(bool Value,int At);   static FindResult Find(string s,char c){int at;...return new FindResult(true,at);}
     var got=Find(s,'=');int k=got.At;if(!got.Value)return;
   a void one with one out gives just that. First every call comes to a place where it is worked out before anything else in its statement, then all of it goes at once.
   Whatever is not clear stays, and the check says what to write */
static bool given_there(Words *w, int i) { /* n=1  n+=1  n++  F(out n) */
  if (sign(w, i - 1, '.')) return false;
  return (sign(w, i + 1, '=') && !pair(w, i + 1, "==") && !pair(w, i + 1, "=>")) || pair(w, i + 1, "++") || pair(w, i + 1, "--") || pair(w, i - 2, "++") || pair(w, i - 2, "--") || (sign(w, i + 2, '=') && strchr("+-*/%|&^", w->w[i + 1].k)) || same_word(w, i - 1, "out") || same_word(w, i - 1, "ref");
}
static bool anywhere(Words *w, int a, int b, const char *name) { /* word_in, and behind a . too */
  size_t n = strlen(name);
  for (int i = a; i < b; i++) {
    if (same_word(w, i, name)) return true;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') for (int k = w->w[i].from + 1; k + (int)n < w->w[i].to; k++) if (!strncmp(w->s + k, name, n) && !name_sign(w->s[k - 1]) && !name_sign(w->s[k + (int)n])) return true;
  }
  return false;
}
typedef struct { int name, o, c, type, open, end, nin, nout, count, first; char *outs[6], *types[6], *is; int twin; } Outs; /* open: its {, or its => */
static bool only_said(Words *w, int i) { /* bool TryNext(out int v); of an interface, or an abstract one: it has no body */
  int h = header_start(w, i);
  if (h >= i) return false;
  if (word_in(w, h, i, "abstract")) return true;
  int o = i - 1;
  for (int d = 0; o > 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
  return o > 0 && word_in(w, header_start(w, o), o, "interface");
}
static bool same_outs(Words *w, Outs *a, Outs *b) { /* both give the same */
  bool same = a->nout == b->nout && a->nin == b->nin && eq(part(w, a->type, a->name), part(w, b->type, b->name));
  for (int k = 0; k < a->nout && same; k++) same = eq(close_up(a->types[k]), close_up(b->types[k]));
  return same;
}
static bool outs_of(Words *w, int i, Outs *f) { /* is i the name of such a function? */
  static const char *const with[] = {"public", "private", "internal", "protected", "static", "abstract", "virtual", "override", 0};
  *f = (Outs){.name = i, .o = i + 1, .twin = -1};
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || in_words(w, i, calls_no_)) return false;
  f->c = closing(w, f->o, w->n);
  if (f->c + 1 >= w->n || !(sign(w, f->c + 1, '{') || pair(w, f->c + 1, "=>") || (sign(w, f->c + 1, ';') && only_said(w, i)))) return false;
  f->open = f->c + 1;
  f->type = header_start(w, i);
  while (in_words(w, f->type, with)) f->type++;
  int te = type_end(w, f->type, w->n);
  if (te + (te > f->type && sign(w, te, '?')) != i) return false; /* int? Find(string s,out int at) */
  for (int k = f->o + 1; k < f->c; k++) {
    bool out = same_word(w, k, "out");
    if (same_word(w, k, "ref") || same_word(w, k, "params") || same_word(w, k, "this")) return false;
    int t = type_end(w, k + out, f->c);
    if (t > k + out) t += sign(w, t, '?');
    if (t <= k + out || !sign(w, t, 'a')) return false;
    if (out) { if (f->nout == 6) return false; if (!f->nout) f->first = k; f->types[f->nout] = part(w, k + 1, t); f->outs[f->nout++] = word_at(w, t); }
    else { if (f->nout) return false; f->nin++; }
    f->count++;
    k = find_sign(w, t, f->c, ',');
  }
  f->end = sign(w, f->open, '{') ? closing(w, f->open, w->n) + 1 : sign(w, f->open, ';') ? f->open + 1 : find_sign(w, f->open, w->n, ';') + 1;
  return f->nout > 0 && f->end <= w->n;
}
static int next_comma(Words *w, int k, int c) { /* also behind new Dictionary<string,int>() */
  for (; k < c && !sign(w, k, ','); k++) {
    if (strchr("([{", w->w[k].k)) k = closing(w, k, c);
    else if (same_word(w, k, "new") || same_word(w, k, "out")) { int t = type_end(w, k + 1, c); if (t > k + 1) k = t - 1; }
  }
  return k < c ? k : c;
}
static int nth_argument(Words *w, int o, int c, int n) { int k = o + 1; while (n-- > 0 && k < c) k = next_comma(w, k, c) + 1; return k; }
static int arguments_of(Words *w, int o, int c) { int n = 0; for (int k = o + 1; k < c; k = next_comma(w, k, c) + 1) n++; return n; }
static bool capital_of(char *s) { if (islower((unsigned char)*s)) *s = (char)toupper((unsigned char)*s); return isupper((unsigned char)*s) != 0; }
static int call_start(Words *w, int i) { while (sign(w, i - 1, '.') && sign(w, i - 2, 'a')) i -= 2; return i; }
static int its_statement(Words *w, int i) { /* where the statement begins that i is in. -1: in the head of a for, in a lambda, in a list */
  int k = i;
  for (; k > 0; k--) {
    if (sign(w, k - 1, '}') && k <= i) { int n = made_start(w, k - 1); if (n >= 0) { k = n + 1; continue; } } /* new[]{1,2}.Select(...) */
    if (strchr(";{}", w->w[k - 1].k)) break;
    if (sign(w, k - 1, ':') && ends_label(w, k - 1)) break;
    if (same_word(w, k - 1, "else")) break;
    if (pair(w, k - 2, "=>")) return -1;
    if (sign(w, k - 1, ')')) { /* if(...)F(out x); */
      int o = k - 1;
      for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && --d == 0) break; }
      if (o > 0 && in_words(w, o - 1, (const char *const[]){"if", "while", "for", "foreach", 0})) break;
      k = o + 1;
    }
  }
  if (k > 0 && sign(w, k - 1, ';')) for (int m = k - 2, d = 0; m > 0; m--) { /* for(...;F(out x);...) */
    if (strchr(")]}", w->w[m].k)) d++;
    if (strchr("([{", w->w[m].k) && d-- == 0) { if (sign(w, m, '(')) return -1; break; }
  }
  return k;
}
static bool bare_place(Words *w, int s) { return s > 0 && (sign(w, s - 1, ')') || same_word(w, s - 1, "else")); }
static bool plain_before(Words *w, int s, int i) { /* nothing is worked out in the statement before the call at i */
  static const char *const no[] = {"while", "for", "foreach", "switch", "using", "lock", "new", 0};
  int e = type_end(w, s, i);
  if (e > s && sign(w, e, '?') && sign(w, e + 1, 'a') && sign(w, e + 2, '=')) s = e + 1; /* int? b=Find(s,out var n); */
  for (int k = s; k < i; k++) if (strchr(")?&|", w->w[k].k) || (sign(w, k, '"') && w->s[w->w[k].from] == '$') || in_words(w, k, no)) return false;
  return true;
}
static bool leaves_it(Words *w, int a, int b) { /* {...return;} is the end of what is going on */
  int last = b - 1;
  if (sign(w, a, '{')) { if (closing(w, a, b) != b - 1) return false; last--; }
  if (last <= a || !sign(w, last, ';')) return false;
  int k = last;
  while (k > a && !strchr(";{}", w->w[k - 1].k)) k--;
  return in_words(w, k, (const char *const[]){"return", "continue", "break", "throw", 0}) || same_word(w, k, "Fail") || (same_word(w, k, "Environment") && same_word(w, k + 2, "Exit"));
}
static char *no_refs(Words *w) { /* static int Term(string s,ref int at){...}  Term(s,ref k): static int Term(string s,int givenAt,out int at){at=givenAt;...}  Term(s,k,out k), and no_outs does the rest */
  static const char *const with[] = {"public", "private", "internal", "protected", "static", "override", "virtual", 0};
  char *names[40];
  int many[40], n = 0;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || in_words(w, i, calls_no_)) continue;
    int c = closing(w, i + 1, w->n), type = header_start(w, i);
    while (in_words(w, type, with)) type++;
    if (c + 1 >= w->n || type >= i || type_end(w, type, w->n) != i || in_words(w, type, (const char *const[]){"return", "new", "await", "throw", "else", 0}) || !anywhere(w, i + 2, c, "ref")) continue;
    bool arrow = pair(w, c + 1, "=>");
    if ((!sign(w, c + 1, '{') && !arrow) || n == 40) return 0;
    int count = 0;
    Buf in = {0}, out = {0}, first = {0};
    put(&in, ""); put(&out, ""); put(&first, "");
    for (int k = i + 2; k < c; count++) {
      bool ref = same_word(w, k, "ref"), o = same_word(w, k, "out");
      if (in_words(w, k, (const char *const[]){"params", "this", "in", 0}) || (ref && same_word(w, k + 1, "readonly"))) return 0;
      int t = type_end(w, k + (ref || o), c);
      if (t <= k + (ref || o) || !sign(w, t, 'a') || !(t + 1 == c || sign(w, t + 1, ','))) return 0;
      if (ref) {
        char *x = word_at(w, t), *given = free_name(w, fmt("given%c%s", toupper((unsigned char)*x), x + 1)), *T = part(w, k + 1, t);
        put(&in, fmt("%s%s %s", in.n ? "," : "", T, given));
        put(&out, fmt("%sout %s %s", out.n ? "," : "", T, x));
        put(&first, fmt("%s=%s;", x, given));
      }
      else put(o ? &out : &in, fmt("%s%s", (o ? out.n : in.n) ? "," : "", part(w, k, t + 1)));
      k = t + 2;
    }
    for (int k = 0; k < n; k++) if (eq(names[k], word_at(w, i))) return 0; /* two of one name */
    names[n] = word_at(w, i);
    many[n++] = count;
    cut_words(w, i + 2, c, fmt("%s%s%s", in.p, in.n && out.n ? "," : "", out.p));
    if (arrow) {
      int z = find_sign(w, c, w->n, ';');
      cut_words(w, c + 1, c + 3, fmt("{%s%s", first.p, same_word(w, type, "void") ? "" : "return "));
      cut_words(w, z + 1, z + 1, "}");
    }
    else cut_words(w, c + 2, c + 2, first.p);
  }
  if (!n) return 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && anywhere(w, i, i + 1, "ref")) for (int q = 0; q < n; q++) if (anywhere(w, i, i + 1, names[q])) return 0;
    if (!sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    int q = 0, c = closing(w, i + 1, w->n), type = header_start(w, i);
    while (q < n && !same_word(w, i, names[q])) q++;
    while (in_words(w, type, with)) type++;
    if (q == n || (type < i && type_end(w, type, w->n) == i && !in_words(w, type, (const char *const[]){"return", "new", "await", "throw", "else", 0}) && (sign(w, c + 1, '{') || pair(w, c + 1, "=>")))) continue;
    if (c >= w->n || arguments_of(w, i + 1, c) != many[q]) return 0;
    bool any = false;
    Buf in = {0}, out = {0};
    put(&in, ""); put(&out, "");
    for (int k = i + 2; k < c;) {
      int e = next_comma(w, k, c);
      bool ref = same_word(w, k, "ref"), o = same_word(w, k, "out");
      any |= ref;
      if (ref) for (int m = k; m < e; m++) if (strchr("(+-", w->w[m].k)) return 0; /* ref xs[F()]: twice would be too much */
      if (!ref && !o) for (int m = k; m < e; m++) if (sign(w, m, 'a') && same_word(w, m + 1 < e && sign(w, m + 1, '(') ? m : -1, names[q])) return 0; /* one in the other */
      if (ref) { put(&in, fmt("%s%s", in.n ? "," : "", part(w, k + 1, e))); put(&out, fmt("%sout %s", out.n ? "," : "", part(w, k + 1, e))); }
      else put(o ? &out : &in, fmt("%s%s", (o ? out.n : in.n) ? "," : "", part(w, k, e)));
      k = e + 1;
    }
    if (!any) return 0;
    cut_words(w, i + 2, c, fmt("%s%s%s", in.p, in.n && out.n ? "," : "", out.p));
    i = c;
  }
  return with_habits(w->s);
}
static char *no_outs(Words *w) {
  Outs f[48];
  int nf = 0;
  nhabits = 0;
  for (int i = 0; i + 1 < w->n && nf < 48; i++) if (outs_of(w, i, &f[nf])) nf++;
  if (!nf) return 0;
  for (int i = 0; i < nf; i++) for (int j = 0; j < i; j++) if (f[i].count == f[j].count && same_word(w, f[i].name, word_at(w, f[j].name))) { if (!same_outs(w, &f[i], &f[j])) return 0; if (f[i].twin < 0) f[i].twin = j; }
  /* an own name for the result of each */
  for (int i = 0; i < nf; i++) {
    if (same_word(w, f[i].type, "void") && f[i].nout == 1) continue;
    if (f[i].twin >= 0) { f[i].is = f[f[i].twin].is; continue; }
    char *own = fmt("%s", word_at(w, f[i].name));
    if (!capital_of(own)) return 0;
    for (int q = 0;; q++) {
      f[i].is = q ? fmt("%sResult%d", own, q + 1) : fmt("%sResult", own);
      bool used = anywhere(w, 0, w->n, f[i].is);
      for (int j = 0; j < i; j++) used |= f[j].is && eq(f[j].is, f[i].is);
      if (!used) break;
    }
  }
  /* every call of them */
  int calls[128], whose[128], n = 0;
  for (int i = 0; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { for (int q = 0; q < nf; q++) if (anywhere(w, i, i + 1, word_at(w, f[q].name)) && strstr(word_at(w, i), "out ")) return 0; continue; }
    if (!sign(w, i, 'a') || !sign(w, i + 1, '(')) continue;
    int c = closing(w, i + 1, w->n), count = 0;
    bool told = false; /* the same function of an interface or a base is no call of it */
    for (int q = 0; q < nf; q++) told |= i == f[q].name;
    if (told) continue;
    for (int q = 0; q < nf; q++) {
      if (i == f[q].name || f[q].twin >= 0 || !same_word(w, i, word_at(w, f[q].name))) continue;
      count = count ? count : arguments_of(w, i + 1, c);
      if (count != f[q].count || !same_word(w, nth_argument(w, i + 1, c, f[q].nin), "out")) continue;
      if (n == 128) return 0;
      calls[n] = i;
      whose[n++] = q;
    }
  }
  for (int q = 0; q < nf; q++) { /* =>m.TryGetValue(k,out row); */
    if (sign(w, f[q].open, '{') || sign(w, f[q].open, ';')) continue;
    if (same_word(w, f[q].type, "void")) return 0;
    cut_words(w, f[q].open, f[q].open + 2, "{return ");
    cut_words(w, f[q].end, f[q].end, "}");
    return with_habits(w->s);
  }
  for (int q = 0; q < nf; q++) for (int k = f[q].open + 1; k < f[q].end; k++) { /* return m.TryGetValue(k,out row);  return int.TryParse(s,out n)&&n>0; */
    bool map = same_word(w, k, "TryGetValue"), parse = same_word(w, k, "TryParse");
    if ((!map && !parse) || !sign(w, k + 1, '(') || !sign(w, k - 1, '.')) continue;
    int i = call_start(w, k), s = its_statement(w, i), c = closing(w, k + 1, f[q].end), o = nth_argument(w, k + 1, c, arguments_of(w, k + 1, c) - 1);
    if (s < 0 || in_words(w, s, (const char *const[]){"if", "while", "for", "foreach", 0}) || !plain_before(w, s, i) || i == s || !same_word(w, o, "out") || c >= f[q].end) continue;
    if (parse && same_word(w, s, "bool") && i == s + 3 && sign(w, c + 1, ';')) continue; /* bool ok=int.TryParse(s,out n); */
    char *into = part(w, o + 1, c), *type = 0, *there = free_name(w, "there");
    for (int x = 0; x < f[q].nout; x++) if (eq(into, f[q].outs[x])) type = f[q].types[x];
    bool made = c > o + 2 && !same_word(w, o + 1, "var");
    if (made) { type = part(w, o + 1, c - 1); into = word_at(w, c - 1); }
    if (map && !type) continue;
    bool brace = bare_place(w, s);
    static const char *const whole[] = {"int", "long", "short", "byte", "uint", "ulong", 0};
    Words t = words_of(fmt("%s", type ? type : ""));
    const char *zero = t.n != 1 ? "null" : in_words(&t, 0, whole) ? "0" : in_words(&t, 0, (const char *const[]){"double", "float", 0}) ? "0.0" : in_words(&t, 0, (const char *const[]){"bool", 0}) ? "false" : "null";
    if (t.n == 1 && in_words(&t, 0, (const char *const[]){"char", "decimal", 0})) continue;
    char *key = part(w, k + 2, o - 1), *of = part(w, i, k - 1);
    cut_words(w, s, s, map ? fmt("%s%sbool %s=%s.ContainsKey(%s);if(%s)%s=%s[%s];else %s=%s;", brace ? "{" : "", made ? fmt("%s %s;", type, into) : "", there, of, key, there, into, of, key, into, zero)
      : fmt("%sbool %s=%s;", brace ? "{" : "", there, part(w, i, c + 1)));
    cut_words(w, i, c + 1, there);
    if (brace) { int e = statement_end(w, s, w->n); cut_words(w, e, e, "}"); }
    return with_habits(w->s);
  }
  /* 1. the ones that stand behind something else */
  for (int j = 0; j < n; j++) {
    int i = call_start(w, calls[j]), s = its_statement(w, i);
    if (s < 0) return 0;
    if (plain_before(w, s, i)) { if (s > 0 && same_word(w, s, "if") && same_word(w, s - 1, "else")) { int e = statement_end(w, s, w->n); cut_words(w, s, s, "{"); cut_words(w, e, e, "}"); return with_habits(w->s); } continue; }
    if (same_word(w, s, "while") && sign(w, s + 1, '(')) {
      int c = closing(w, s + 1, w->n), e = statement_end(w, s, w->n);
      if (i > c || sign(w, c + 1, ';')) return 0;
      bool block = sign(w, c + 1, '{');
      cut_words(w, s, c + 1 + block, fmt("while(true){if(!(%s))break;", part(w, s + 2, c)));
      if (!block) cut_words(w, e, e, "}");
      return with_habits(w->s);
    }
    if (!same_word(w, s, "if") || !sign(w, s + 1, '(')) return 0;
    int c = closing(w, s + 1, w->n), e = statement_end(w, s, w->n), split = -1;
    if (i > c || e > w->n) return 0;
    if (s > 0 && same_word(w, s - 1, "else")) { cut_words(w, s, s, "{"); cut_words(w, e, e, "}"); return with_habits(w->s); }
    bool both = false, one = false;
    for (int k = s + 2, d = 0; k + 1 < c; k++) { /* the last && or || in front of it that is not in ( ) */
      if (strchr("([{", w->w[k].k)) { int z = closing(w, k, c); if (i > k && i < z) { if (sign(w, k - 1, 'a') || d) return 0; return 0; } k = z; continue; }
      if (sign(w, k, '?')) return 0;
      if (pair(w, k, "&&")) { both = true; if (k < i) split = k; k++; }
      else if (pair(w, k, "||")) { one = true; if (k < i) split = k; k++; }
    }
    if (split < 0 || both == one) return 0;
    int body = c + 1, over = statement_end(w, body, e);
    char *S = part(w, body, over), *A = part(w, s + 2, split), *B = part(w, split + 2, c);
    if (one && over == e && leaves_it(w, body, over) && over - body < 60) { cut_words(w, s, e, fmt("%sif(%s)%s if(%s)%s%s", bare_place(w, s) ? "{" : "", A, S, B, S, bare_place(w, s) ? "}" : "")); return with_habits(w->s); }
    if (both && over == e) { cut_words(w, s, e, fmt("if(%s){if(%s)%s}", A, B, S)); return with_habits(w->s); }
    char *yes = free_name(w, "passed");
    cut_words(w, s, body, fmt("%sbool %s=%s;if(%s%s){%s=%s;}if(%s)", bare_place(w, s) ? "{" : "", yes, A, both ? "" : "!", yes, yes, B, yes));
    if (bare_place(w, s)) cut_words(w, e, e, "}");
    return with_habits(w->s);
  }
  for (int j = 0; j < n; j++) for (int q = 0; q < n; q++) if (q != j && calls[q] > calls[j] && calls[q] < closing(w, calls[j] + 1, w->n)) return 0;
  /* 2. all of them */
  for (int q = 0; q < nf; q++) {
    Outs *g = &f[q];
    bool void_ = same_word(w, g->type, "void");
    char *type = part(w, g->type, g->name);
    Buf made = {0}, fields = {0}, vars_ = {0};
    put(&vars_, ""); put(&made, ""); put(&fields, "");
    for (int k = 0; k < g->nout; k++) {
      if (eq(g->outs[k], "value")) return 0;
      put(&made, fmt("%s%s", k ? "," : "", g->outs[k]));
      put(&fields, fmt("%s%s %c%s", k ? "," : "", g->types[k], toupper((unsigned char)*g->outs[k]), g->outs[k] + 1));
      char *none = !strncmp(type, "Result<", 7) ? default_of(w, g->types[k]) : 0; /* it goes with an error too, before it has a value */
      put(&vars_, none && !strchr(none, '(') ? fmt("%s %s=%s;", g->types[k], g->outs[k], none) : fmt("%s %s;", g->types[k], g->outs[k]));
    }
    cut_words(w, g->type, g->name, g->is ? fmt("%s ", g->is) : fmt("%s ", g->types[0]));
    cut_words(w, g->nin ? g->first - 1 : g->first, g->c, "");
#define MADE(V) (!g->is ? made.p : void_ ? fmt("new %s(%s)", g->is, made.p) : fmt("new %s(%s,%s)", g->is, V, made.p))
    if (!sign(w, g->open, ';')) {
      cut_words(w, g->open + 1, g->open + 1, vars_.p);
      for (int k = g->open + 1; k < g->end - 1; k++) {
        if (pair(w, k, "=>") && sign(w, k + 2, '{')) { k = closing(w, k + 2, g->end); continue; }
        if (!same_word(w, k, "return")) continue;
        int e = find_sign(w, k, g->end, ';');
        bool wide = false;
        for (int m = k + 1; m < e; m++) { wide |= sign(w, m, '('); for (int x = 0; x < n; x++) if (calls[x] == m) wide = true; }
        if (void_) cut_words(w, k, e, fmt("return %s", MADE("")));
        else if (!wide) cut_words(w, k + 1, e, fmt(" %s", MADE(part(w, k + 1, e))));
        else { /* return Digits(s,out n); gives n first */
          int its = its_statement(w, k);
          bool in = its >= 0 && bare_place(w, its);
          cut_words(w, k, k + 1, fmt("%s%s done=", in ? "{" : "", type));
          cut_words(w, e, e + 1, fmt(";return %s;%s", MADE("done"), in ? "}" : ""));
        }
        k = e;
      }
      int last = g->end - 2;
      while (last > g->open + 1 && !strchr(";{}", w->w[last - 1].k)) last--;
      if (void_ && !same_word(w, last, "return")) cut_words(w, g->end - 1, g->end - 1, fmt("return %s;", MADE("")));
    }
    if (g->is && g->twin < 0) {
      int at = -1; /* in front of the class that it is in */
      for (int k = 0, d = 0; k < g->name; k++) { if (sign(w, k, '{')) { if (!d++) at = header_start(w, k); } if (sign(w, k, '}')) d--; }
      if (at < 0) return 0;
      cut_words(w, at, at, fmt("record %s(%s%s%s);\n", g->is, void_ ? "" : type, void_ ? "" : " Value,", fields.p));
    }
  }
  int got_ = 0;
  for (int j = 0; j < n; j++) {
    Outs *g = &f[whose[j]];
    int o = calls[j] + 1, c = closing(w, o, w->n), i = call_start(w, calls[j]), s = its_statement(w, i), first = nth_argument(w, o, c, g->nin);
    bool void_ = same_word(w, g->type, "void"), alone = i == s && sign(w, c + 1, ';'), wrap = bare_place(w, s);
    if (void_ && !alone) return 0;
    for (int k = s; k < i && !alone; k++) if (sign(w, k, 'a') && !in_words(w, k, (const char *const[]){"var", "return", "if", "await", 0}) && !(sign(w, k + 1, '=') && !pair(w, k + 1, "==")) && anywhere(w, first, c, word_at(w, k))) return 0; /* n+f(out n) reads the old one */
    char *got, *call = fmt("%s(%s)", part(w, i, o), g->nin ? part(w, o + 1, first - 1) : "");
    do got = fmt(got_ ? "got%d" : "got", got_ + 1); while (++got_ && anywhere(w, 0, w->n, got));
    Buf b = {0};
    put(&b, wrap ? "{" : "");
    if (g->is) put(&b, fmt("var %s=%s;", got, call));
    for (int q = 0, k = first; q < g->nout; q++) {
      int e = next_comma(w, k, c);
      char *from = g->is ? fmt("%s.%c%s", got, toupper((unsigned char)*g->outs[q]), g->outs[q] + 1) : call;
      if (!same_word(w, k, "out")) return 0;
      if (e == k + 2 && same_word(w, k + 1, "_")) { if (!g->is) put(&b, fmt("%s;", call)); }
      else if (same_word(w, k + 1, "var") && e == k + 3) put(&b, fmt("%s %s=%s;", g->types[q], word_at(w, k + 2), from));
      else put(&b, fmt("%s=%s;", part(w, k + 1, e), from));
      k = e + 1;
    }
    if (alone) { cut_words(w, i, c + 2, fmt("%s%s", b.p, wrap ? "}" : "")); continue; }
    cut_words(w, s, s, b.p);
    cut_words(w, i, c + 1, fmt("%s.Value", got));
    if (wrap) { int e = statement_end(w, s, w->n); cut_words(w, e, e, "}"); }
  }
  return with_habits(w->s);
}
/* static void Fill(int a){...} and static void Fill(int a,int b){...} of one class: the second is fill2. There is no overloading in Fractal */
typedef struct { int name, least, most, in; } Named;
static bool static_function(Words *w, int i, Named *f) {
  if (!sign(w, i, 'a') || !sign(w, i + 1, '(') || in_words(w, i, calls_no_)) return false;
  int c = closing(w, i + 1, w->n), a = header_start(w, i);
  if (c + 1 >= w->n || !(sign(w, c + 1, '{') || pair(w, c + 1, "=>")) || a >= i || !anywhere(w, a, i, "static")) return false;
  *f = (Named){.name = i, .in = -1};
  for (int k = i + 2; k < c; k++) {
    if (same_word(w, k, "this") || same_word(w, k, "params")) return false;
    while (in_words(w, k, (const char *const[]){"out", "ref", "in", 0})) k++;
    int t = type_end(w, k, c);
    if (t > k) t += sign(w, t, '?');
    if (t <= k || !sign(w, t, 'a')) return false;
    f->most++;
    if (!sign(w, t + 1, '=')) f->least++;
    k = find_sign(w, t, c, ',');
  }
  for (int k = i, d = 0; k >= 0; k--) { if (sign(w, k, '}')) d++; if (sign(w, k, '{') && d-- == 0) { f->in = k; break; } }
  return true;
}
static char *no_overloads(Words *w) {
  Named f[128];
  int n = 0;
  for (int i = 0; i + 1 < w->n && n < 128; i++) if (static_function(w, i, &f[n])) n++;
  for (int j = 1; j < n; j++) for (int k = 0; k < j; k++) {
    char *name = word_at(w, f[j].name);
    if (f[j].in != f[k].in || !same_word(w, f[k].name, name)) continue;
    if (f[j].least <= f[k].most && f[k].least <= f[j].most) continue; /* which one is meant is told by the types */
    int others = 0;
    for (int m = 0; m < n; m++) others += m != j && f[m].in == f[j].in && same_word(w, f[m].name, name) && f[j].least <= f[m].most && f[m].least <= f[j].most;
    if (others) continue;
    char *to = 0;
    for (int q = 2; !to; q++) { char *it = fmt("%s%d", name, q); if (!anywhere(w, 0, w->n, it)) to = it; }
    int from = f[j].in, end = from >= 0 ? closing(w, from, w->n) : w->n;
    char *class_ = 0;
    for (int m = from - 1; m > 0 && !strchr("{};", w->w[m].k); m--) if (same_word(w, m - 1, "class")) class_ = word_at(w, m);
    nhabits = 0;
    bool clear = true;
    for (int i = 0; i < w->n && clear; i++) {
      if (sign(w, i, '"')) { if (w->s[w->w[i].from] == '$' && anywhere(w, i, i + 1, name)) { /* $"{Fill(1,2)}" */
          char *s = w->s;
          for (int x = w->w[i].from; x < w->w[i].to; x++) {
            if (strncmp(s + x, name, strlen(name)) || name_sign(s[x - 1]) || s[x + (int)strlen(name)] != '(') continue;
            if (s[x - 1] == '.' ) { clear = false; break; }
            Words y = words_within(s, x, w->w[i].to - 1);
            int c = closing(&y, 1, y.n), count = arguments_of(&y, 1, c);
            if (c >= y.n) { clear = false; break; }
            if (count >= f[j].least && count <= f[j].most) { Habit h = {x, x + (int)strlen(name), to}; ADD(habits_, nhabits, h); }
          }
        } continue; }
      if (!same_word(w, i, name)) continue;
      if (i == f[j].name) { cut_words(w, i, i + 1, to); continue; }
      bool own = i > from && i < end, dot = sign(w, i - 1, '.');
      if (!own && !dot) continue;
      if (dot && !(class_ && same_word(w, i - 2, class_))) continue; /* xs.Add(1) */
      if (!sign(w, i + 1, '(')) { if (same_word(w, i - 1, "class") || sign(w, i + 1, 'a') || sign(w, i + 1, '=') || sign(w, i + 1, '.')) continue; clear = false; break; } /* xs.Select(Fill) */
      int c = closing(w, i + 1, w->n), count = arguments_of(w, i + 1, c);
      bool defines = false;
      for (int m = 0; m < n; m++) defines |= f[m].name == i;
      if (!defines && count >= f[j].least && count <= f[j].most) cut_words(w, i, i + 1, to);
    }
    if (clear && nhabits) return with_habits(w->s);
  }
  return 0;
}
