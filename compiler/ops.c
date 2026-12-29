/* public static Vec operator +(Vec a,Vec b)=>... of C#: a function, op_plus_vec_vec. where a+b is checked its types are known, and then it is written */
static const char *const op_names_[][2] = {{"+", "plus"}, {"-", "minus"}, {"*", "times"}, {"/", "over"}, {"%", "rest"}, {"==", "same"}, {"!=", "other"}, {"<=", "atmost"}, {">=", "atleast"}, {"<", "less"}, {">", "more"}, {0, 0}};
static char *op_type(const char *name) { /* the word for it in the name: int, float, vec */
  static const char *const as[][2] = {{"int", "int"}, {"long", "int"}, {"uint", "int"}, {"short", "int"}, {"byte", "int"}, {"double", "float"}, {"float", "float"}, {"decimal", "float"}, {"string", "string"}, {"char", "char"}, {"bool", "bool"}, {0, 0}};
  for (int k = 0; as[k][0]; k++) if (eq(as[k][0], name)) return (char *)as[k][1];
  char *s = fmt("%s", name), *to = s;
  for (char *p = s; *p; p++) if (isalnum((unsigned char)*p)) *to++ = (char)tolower((unsigned char)*p);
  *to = 0;
  return s;
}
static char *no_equals(Words *w) { /* public override bool Equals(object o)=>o is Rat r&&N==r.N&&D==r.D; and GetHashCode: here == looks at every field by itself. one that leaves a field out stays */
  static Class_ c[200];
  int n = 0;
  for (int i = 0; i + 2 < w->n && n < 200; i++) if (in_words(w, i, (const char *const[]){"class", "struct", "record", 0}) && sign(w, i + 1, 'a') && !same_word(w, i + 1, "struct")) { int o = i + 2; while (o < w->n && !strchr("{;", w->w[o].k)) o++; if (sign(w, o, '{')) c[n++] = (Class_){.at = i, .name = i + 1, .open = o, .end = closing(w, o, w->n)}; }
  nhabits = 0;
  for (int k = 0; k < n; k++) {
    int cuts[12][2], ncuts = 0;
    Buf says = {0};
    put(&says, "");
    bool asked = false, sure = true;
    for (int i = c[k].open + 1; i < c[k].end; i++) {
      if (strchr("([{", w->w[i].k)) { i = closing(w, i, c[k].end); continue; }
      bool eq_ = (same_word(w, i, "Equals") || same_word(w, i, "own__equals")) && sign(w, i + 1, '('), hash = same_word(w, i, "GetHashCode") && sign(w, i + 1, '('), op = same_word(w, i, "operator") && pair(w, i + 1, "==");
      if (!eq_ && !hash && !op) continue;
      int p = i + (op ? 3 : 1), z = closing(w, p, c[k].end), s = z + 1, e = sign(w, s, '{') ? closing(w, s, c[k].end) + 1 : find_sign(w, s, c[k].end, ';') + 1;
      if (e > c[k].end) { sure = false; break; }
      if (!hash) put(&says, fmt(" %s ", part(w, s, e)));
      if (eq_) asked = true;
      if (!op) { if (ncuts == 12) { sure = false; break; } cuts[ncuts][0] = header_start(w, i); cuts[ncuts++][1] = e; }
      i = e - 1;
    }
    if (!asked || !sure) continue;
    Words said = words_of(says.p);
    for (int i = c[k].open + 1; i < c[k].end && sure; i++) { /* its fields */
      if (strchr("([{", w->w[i].k)) { i = closing(w, i, c[k].end); continue; }
      if (pair(w, i, "=>") || (sign(w, i, '=') && !sign(w, i - 1, '='))) { i = find_sign(w, i, c[k].end, ';'); continue; }
      if (!sign(w, i, 'a') || !strchr(";=,{", w->w[i + 1].k) || pair(w, i + 1, "=>") || sign(w, i - 1, ':')) continue;
      int h = header_start(w, i);
      if (anywhere(w, h, i, "static") || anywhere(w, h, i, "const")) continue;
      sure = anywhere(&said, 0, said.n, word_at(w, i));
    }
    if (!sure) continue;
    bool called = false; /* a.Equals(b) somewhere */
    for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, "Equals") && sign(w, i - 1, '.') && !same_word(w, i - 2, "string") && !(i > c[k].open && i < c[k].end)) called = true;
    if (called) continue;
    for (int q = 0; q < ncuts; q++) cut_words(w, cuts[q][0], cuts[q][1], "");
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_operators(Words *w) {
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "operator")) continue;
    int o = i + 1;
    while (o < w->n && !sign(w, o, '(')) o++;
    int c = closing(w, o, w->n), n = 0;
    if (c >= w->n || o > i + 3) return 0;
    char *types[3] = {0};
    for (int a = o + 1; a < c; n++) { int e = comma_between(w, a, c), t = type_end(w, a, e); if (n == 2 || t + 1 != e) return 0; types[n] = op_type(part(w, a, t)); if (strchr(part(w, a, t), '?')) return 0; a = e + 1; }
    if (same_word(w, i - 1, "implicit") || same_word(w, i - 1, "explicit")) { /* public static implicit operator Rat(int n) */
      if (n != 1) return 0;
      cut_words(w, i - 1, o, fmt("%s op_from_%s_%s", part(w, i + 1, o), types[0], op_type(part(w, i + 1, o))));
      continue;
    }
    char *op = part(w, i + 1, o), *called = 0;
    for (int k = 0; op_names_[k][0]; k++) if (eq(op_names_[k][0], op)) called = (char *)op_names_[k][1];
    if (!called || !n) return 0;
    cut_words(w, i, o, n == 1 ? fmt("op_%s_%s", eq(called, "minus") ? "negative" : called, types[0]) : fmt("op_%s_%s_%s", called, types[0], types[1]));
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *op_of(Type *t, bool wide_) { /* wide_: an int where a float is asked for */
  t = core(t);
  return t->k == T_STRUCT ? op_type(t->def->name) : t->k == T_INT ? (wide_ ? "float" : "int") : t->k == T_FLOAT ? "float" : t->k == T_TEXT ? "string" : t->k == T_CHAR ? "char" : t->k == T_ENUM ? op_type(t->def->name) : 0;
}
static Def *op_up(Type *t, int k) { /* 0: what t is. 1: what it is made of, and so on. 0: there is no more */
  Def *d = t && core(t)->k == T_STRUCT ? core(t)->def : 0;
  while (d && k-- > 0) d = d->nfrom == 1 && d->origin ? d->origin[0] : 0;
  return d;
}
static char *op_named(Type *t, int k, bool wide_) { Def *d = op_up(t, k); return !k ? op_of(t, wide_) : d ? op_type(d->name) : 0; }
static char *op_called(const char *name, Type *a, Type *b) { /* a static function that got out of its class can have the class behind its name. 0: there is none */
  if (find_def(F, 0, name, D_FUNCTION, D_FUNCTION)) return (char *)name;
  for (int q = 0; q < 2; q++) { Def *d; for (int k = 0; k < 8 && (d = op_up(q ? b : a, k)); k++) { char *full = fmt("%s_%s", name, small_name(d->name)); if (find_def(F, 0, full, D_FUNCTION, D_FUNCTION)) return full; } }
  return 0;
}
static int op_strength(Words *w, int i) { /* 3: * / %  2: + -  1: < > == !=  0: it is no operator of two values */
  if (i <= 0 || i >= w->n || !strchr("a0\"')]", w->w[i - 1].k) || same_word(w, i - 1, "return") || same_word(w, i - 1, "in")) return 0;
  if (strchr("*/%", w->w[i].k)) return 3;
  if (strchr("+-", w->w[i].k)) return 2;
  return 0;
}
static void mend_operator(Node *n, Type *a, Type *b) { /* a+b: op_plus_vec_vec(a,b) */
  if (F->lib || (a->k != T_STRUCT && b->k != T_STRUCT)) return;
  char *called = 0, *fn = 0, *left = "%s", *right = "%s";
  bool not_ = false;
  for (int k = 0; op_names_[k][0]; k++) if (eq(op_names_[k][0], n->s)) called = (char *)op_names_[k][1];
  if (!called) return;
  for (int q = 0; q < 4 && !fn; q++) { char *x = op_of(a, q & 1), *y = op_of(b, q & 2), *f = x && y ? fmt("op_%s_%s_%s", called, x, y) : 0; if (f) fn = op_called(f, a, b); }
  for (int up = 1; up < 64 && !fn; up++) { char *x = op_named(a, up & 7, 0), *y = op_named(b, up >> 3, 0), *f = x && y ? fmt("op_%s_%s_%s", called, x, y) : 0; if (f) fn = op_called(f, a, b); } /* new X("x")+new N(1), and the class behind them has the + */
  for (int up = 0; up < 8 && !fn; up++) { /* a+1 where an int becomes a Rat by itself */
    Type *s = a->k == T_STRUCT ? a : b;
    char *S = op_named(s, up, 0);
    if (!S) break;
    char *f = fmt("op_%s_%s_%s", called, S, S);
    for (int q = 0; q < 6 && !fn; q++) {
      char *x = op_of(s == a ? b : a, q & 1), *from;
      if (q > 3) x = x && eq(x, "float") ? "double" : 0; /* implicit operator E(double v) keeps that name */
      from = x ? fmt(q > 1 ? "from_%s_%s" : "op_from_%s_%s", x, S) : 0;
      if (from && op_called(f, s, 0) && (from = op_called(from, s, 0))) { fn = op_called(f, s, 0); *(s == a ? &right : &left) = fmt("%s(%%s)", from); }
    }
  }
  if (!fn && eq(n->s, "!=") && a->k == T_STRUCT && b->k == T_STRUCT) { char *f = fmt("op_same_%s_%s", op_of(a, 0), op_of(b, 0)); if ((fn = op_called(f, a, b))) not_ = true; }
  if (!fn) return;
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), k = i + (int)strlen(n->s), mine = strchr("*/%", *n->s) ? 3 : strchr("+-", *n->s) ? 2 : 1;
  if (!sign(&w, i, *n->s)) return;
  bool set = mine > 1 && sign(&w, i + 1, '=') && !sign(&w, i + 2, '=');
  int s = value_start(&w, i), e;
  if (s < 0) return;
  if (set) { /* a+=b; */
    e = find_sign(&w, i, w.n, ';');
    if (e >= w.n) return;
    put_right(F, w.w[s].from, w.w[e].from, fmt("%s=%s(%s,%s)", part(&w, s, i), fn, part(&w, s, i), fmt(right, part(&w, i + 2, e))));
    return;
  }
  while (op_strength(&w, s - 1) >= mine) { int p = value_start(&w, s - 1); if (p < 0) return; s = p; }
  if (s > 0 && sign(&w, s - 1, '-') && !op_strength(&w, s - 1)) s--;
  int v = k + sign(&w, k, '-');
  e = value_end(&w, v, w.n);
  if (e <= v) return;
  while (op_strength(&w, e) > mine) { int v_ = e + 1 + sign(&w, e + 1, '-'), q = value_end(&w, v_, w.n); if (q <= v_) return; e = q; }
  put_right(F, w.w[s].from, w.w[e - 1].to, fmt("%s%s(%s,%s)", not_ ? "!" : "", fn, fmt(left, bare_(&w, s, i)), fmt(right, bare_(&w, k, e))));
  fail(F, n->at, "%s has no %s: call a function", tname(a->k == T_STRUCT ? a : b), n->s);
}
static void mend_minus(Node *n, Type *t) { /* -v */
  char *fn = F->lib || t->k != T_STRUCT ? 0 : fmt("op_negative_%s", op_of(t, 0));
  if (!fn || !(fn = op_called(fn, t, 0))) return;
  Words w = words_at(F, n->at);
  int i = word_index(&w, n->at), e = value_end(&w, i + 1, w.n);
  if (!sign(&w, i, '-') || e <= i + 1) return;
  put_right(F, w.w[i].from, w.w[e - 1].to, fmt("%s(%s)", fn, bare_(&w, i + 1, e)));
  fail(F, n->at, "%s has no -: call a function", tname(t));
}
