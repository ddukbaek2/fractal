/* (string,double) of C#: each such type gets a name, record Pair(string Item1,double Item2);
     List<(string Name,int Age)> rows     record Pair(string Name,int Age);  List<Pair> rows
     rows.Add(("bo",4));                  rows.Add(new Pair("bo",4));
     foreach(var (n,a) in rows){...}      foreach(var one in rows){var n=one.Name;var a=one.Age;...}
     var (q,r)=Div(17,5);                 var two=Div(17,5);var q=two.Item1;var r=two.Item2;
   All of them, or none: when one of them is not clear, the program stays as it is and the check says what to write */
typedef struct { int n; char *types[8], *names[8], *name; } Several; /* one record */
typedef struct { int o, c, rec; } Place; /* a type in the text */
static Several tuples_[24];
static int ntuples;
static Place places_[400];
static int nplaces;
static struct { char *name; int rec; bool map, maybe; } holding_[400]; /* which names hold such a thing, or a list of them. -2: two different ones */
static int nholding;
static int comma_between(Words *w, int k, int c) { /* next_comma, and < > count */
  for (int d = 0; k < c; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; }
    if (sign(w, k, '<')) d++;
    if (sign(w, k, '>') && d) d--;
    if (sign(w, k, ',') && !d) return k;
  }
  return c;
}
static int brackets_after(Words *w, int k) { if (sign(w, k, '?')) k++; while (sign(w, k, '[')) { int m = k + 1; while (sign(w, m, ',')) m++; if (!sign(w, m, ']')) break; k = m + 1; } return k; }
static bool several_type(Words *w, int i, Several *s) { /* is the ( at i the start of such a type? */
  int c = closing(w, i, w->n), q = brackets_after(w, c + 1), p = i - 1;
  static const char *const no[] = {"in", "is", "as", "when", "switch", "and", "or", "with", "where", 0}, *const before[] = {"static", "public", "private", "internal", "protected", "readonly", "override", "virtual", "out", "ref", "async", "sealed", "abstract", 0};
  if (c >= w->n || c == i + 1 || p < 0) return false;
  bool here = false;
  if (same_word(w, p, "new")) here = sign(w, c + 1, '[');
  else if (sign(w, p, '<')) here = sign(w, q, '>') || sign(w, q, ',');
  else if (sign(w, p, ',') && (sign(w, q, '>') || sign(w, q, ','))) {
    int d = 0;
    for (int k = p; k > 0 && !strchr("({};=", w->w[k].k); k--) { if (sign(w, k, ')')) { int d_ = 0; for (; k > 0; k--) { if (sign(w, k, ')')) d_++; if (sign(w, k, '(') && --d_ == 0) break; } continue; } if (sign(w, k, '>')) d++; if (sign(w, k, '<') && d-- == 0) { here = sign(w, k - 1, 'a'); break; } }
  } else if (sign(w, q, 'a') && !in_words(w, q, no)) here = strchr("{};(,", w->w[p].k) || in_words(w, p, before);
  if (!here) return false;
  s->n = 0;
  for (int a = i + 1; a < c;) {
    int z = comma_between(w, a, c), e = type_end(w, a, z);
    if (e > a && e < z) e += sign(w, e, '?');
    if (s->n == 8 || e <= a || (e != z && !(e + 1 == z && sign(w, e, 'a')))) return false;
    s->types[s->n] = part(w, a, e);
    s->names[s->n++] = e < z ? word_at(w, e) : 0;
    a = z + 1;
  }
  return s->n > 1;
}
static bool same_several(Several *a, Several *b, bool names) {
  if (a->n != b->n) return false;
  for (int k = 0; k < a->n; k++) if (!eq(a->types[k], b->types[k]) || (names && !(a->names[k] && b->names[k] ? eq(a->names[k], b->names[k]) : a->names[k] == b->names[k]))) return false;
  return true;
}
static char *tuple_field(Several *s, int k) { return s->names[k] ? s->names[k] : fmt("Item%d", k + 1); }
static void hold(const char *name, int rec) {
  for (int k = 0; k < nholding; k++) if (eq(holding_[k].name, name)) { if (holding_[k].rec != rec) holding_[k].rec = -2; return; }
  if (nholding < 400) { holding_[nholding].map = holding_[nholding].maybe = false; holding_[nholding].name = fmt("%s", name); holding_[nholding++].rec = rec; }
}
static int held_by(const char *name) { for (int k = 0; k < nholding; k++) if (eq(holding_[k].name, name)) return holding_[k].rec; return -1; }
static void said_of(const char *name, bool map, bool maybe) { for (int k = 0; k < nholding; k++) if (eq(holding_[k].name, name)) { holding_[k].map |= map; holding_[k].maybe |= maybe; } }
static bool is_said(const char *name, bool map) { for (int k = 0; k < nholding; k++) if (eq(holding_[k].name, name)) return map ? holding_[k].map : holding_[k].maybe; return false; }
static int only_of(int n) { int at = -1; for (int k = 0; k < ntuples; k++) if (tuples_[k].n == n) { if (at >= 0) return -2; at = k; } return at; }
static int rec_of_path(Words *w, int v, int s) { /* rows[0], q.Dequeue(), Div(1,2), i.Parts.Last(): the last name of it that holds one */
  int rec = -1;
  for (int k = v; k < s; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, s); continue; }
    if (same_word(w, k, "Select") || same_word(w, k, "Zip") || same_word(w, k, "Count") || same_word(w, k, "Sum") || same_word(w, k, "SelectMany") || same_word(w, k, "GroupBy")) return -1;
    if (!sign(w, k, 'a') && !sign(w, k, '.')) return -1;
    int r = sign(w, k, 'a') ? held_by(word_at(w, k)) : -1;
    if (r != -1) rec = r;
  }
  return rec;
}
static bool against(Words *w, int a, int z, const char *type) { /* 3 is no string */
  if (type && *type && type[strlen(type) - 1] == '?') type = slice(type, 0, (int)strlen(type) - 1);
  bool number = eq(type, "int") || eq(type, "long") || eq(type, "double"), dec = eq(type, "decimal");
  if (dec && sign(w, a + sign(w, a, '-'), '0') && a + 1 + sign(w, a, '-') == z) { char *t = word_at(w, z - 1); return !strpbrk(t, "mM") && strpbrk(t, ".eE"); }
  if (a + 1 == z) {
    if (sign(w, a, '"')) return !eq(type, "string") && !eq(type, "object");
    if (sign(w, a, '\'')) return !eq(type, "char");
    if (sign(w, a, '0')) return !number || (strchr(word_at(w, a), '.') && !eq(type, "double"));
    if (same_word(w, a, "true") || same_word(w, a, "false")) return !eq(type, "bool");
  }
  if (sign(w, a, '-') && a + 2 == z && sign(w, a + 1, '0')) return !number;
  if (sign(w, a, '"') && (sign(w, a + 1, '+'))) return !eq(type, "string");
  return false;
}
static char *guess(Words *w, int a, int b);
static int over_fits(Words *w, const char *want, char *has);
static int number_rank(const char *T);
static bool not_that(Words *w, const char *want, char *has) { return want && has && !(number_rank(want) && number_rank(has)) && !over_fits(w, want, has); }
static int rec_of_value(Words *w, int i) { /* (a,b): which one? */
  int c = closing(w, i, w->n), n = 0, at[9], fit = -1, fits = 0;
  for (int a = i + 1; a < c; n++) { int z = next_comma(w, a, c); if (n == 8) return -1; at[n] = a; a = z + 1; }
  int from_ = i - 1; /* return c?(1,2):null; */
  for (; from_ > 0 && !strchr(";{}", w->w[from_].k) && !same_word(w, from_, "return") && !pair(w, from_ - 1, "=>"); from_--) {
    if (strchr("([", w->w[from_].k)) { from_ = 0; break; }
    if (strchr(")]", w->w[from_].k)) { int d = 0; for (; from_ > 0; from_--) { if (strchr(")]", w->w[from_].k)) d++; if (strchr("([", w->w[from_].k) && --d == 0) break; } }
  }
  if (i > 5 && pair(w, i - 2, "=>")) { /* List<(string A,int B)> F(..)=>xs.Select(x=>(x.K,x.V)).ToList(); */
    int so = i - 3;
    if (sign(w, so, ')')) { while (so > 0 && !sign(w, so, '(')) so--; so--; } else so--;
    if (sign(w, so, '(') && same_word(w, so - 1, "Select") && of_it(w, so - 1)) {
      int e = closing(w, so, w->n) + 1, a = value_start(w, so - 2);
      if (sign(w, e, '.') && in_words(w, e + 1, (const char *const[]){"ToList", "ToArray", 0}) && sign(w, e + 2, '(')) e += 4;
      for (int k = 0; k < nplaces && sign(w, e, ';') && a > 1; k++) {
        int m = places_[k].c + 2;
        if (m + 1 >= i || !sign(w, m - 1, '>') || !sign(w, m, 'a') || !sign(w, m + 1, '(') || tuples_[places_[k].rec].n != n) continue;
        int o = closing(w, m + 1, w->n) + 1;
        if (pair(w, o, "=>") ? o + 2 == a : sign(w, o, '{') && o < i && closing(w, o, w->n) > i && same_word(w, a - 1, "return")) return places_[k].rec;
      }
    }
  }
  bool gives_ = same_word(w, from_, "return"), arrow_ = from_ > 1 && pair(w, from_ - 1, "=>") && sign(w, from_ - 2, ')');
  if (arrow_) for (int k = 0; k < nplaces; k++) { /* static (int A,int B)? F(int n)=>n>1?(n,n):null; */
    int m = places_[k].c + 1 + sign(w, places_[k].c + 1, '?');
    if (m + 1 < i && sign(w, m, 'a') && sign(w, m + 1, '(') && closing(w, m + 1, w->n) == from_ - 2 && tuples_[places_[k].rec].n == n) return places_[k].rec;
  }
  if (gives_) { /* what the function says it gives */
    for (int k = 0; k < nplaces; k++) {
      int m = places_[k].c + 1 + sign(w, places_[k].c + 1, '?');
      if (m + 1 >= i || !sign(w, m, 'a') || !sign(w, m + 1, '(') || tuples_[places_[k].rec].n != n) continue;
      int o = closing(w, m + 1, w->n) + 1;
      if (o >= i || !sign(w, o, '{') || closing(w, o, w->n) < i) continue;
      bool lambda = false;
      for (int q = o; q < i; q++) lambda |= pair(w, q, "=>") && sign(w, q + 2, '{') && closing(w, q + 2, w->n) > i;
      if (!lambda) return places_[k].rec;
    }
  }
  at[n] = c + 1;
  for (int r = 0; r < ntuples; r++) {
    if (tuples_[r].n != n) continue;
    bool bad = false;
    for (int k = 0; k < n && !bad; k++) { int a = at[k]; if (sign(w, a, 'a') && sign(w, a + 1, ':')) { if (tuples_[r].names[k] && !eq(tuples_[r].names[k], word_at(w, a))) bad = true; a += 2; } if (same_word(w, a, "null") && at[k + 1] - 1 == a + 1) { char *T = tuples_[r].types[k]; bad |= T && (number_rank(T) || eq(T, "bool")); continue; } bad |= against(w, a, at[k + 1] - 1, tuples_[r].types[k]) || not_that(w, tuples_[r].types[k], guess(w, a, at[k + 1] - 1)); }
    if (!bad) { fit = r; fits++; }
  }
  if (fits < 2) return fit;
  int s = header_start(w, i), r = -1;
  for (int k = 0; k < nplaces; k++) if (places_[k].o >= s && places_[k].c < i && tuples_[places_[k].rec].n == n) r = places_[k].rec; /* (int,int) p=(1,2);   new List<(int,int)>{(1,2)} */
  if (r >= 0) return r;
  if (sign(w, i - 1, '{') || sign(w, i - 1, ',')) { /* new List<(int,string)>{(1,null),(2,"b")} */
    int o = i - 1;
    for (int deep = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) deep++; if (strchr("([{", w->w[o].k) && deep-- == 0) break; }
    if (sign(w, o, '{')) for (int k = 0, h = header_start(w, o); k < nplaces; k++) if (places_[k].o >= h && places_[k].c < o && tuples_[places_[k].rec].n == n) r = places_[k].rec;
    if (r >= 0) return r;
  }
  int d = 0, k = i - 1;
  if (sign(w, k, '(') || sign(w, k, '[') || sign(w, k, ',')) { /* rows.Add((1,2))  seen[(1,2)] */
    for (; k > s; k--) { if (strchr(")]}", w->w[k].k)) d++; if (strchr("([{", w->w[k].k) && d-- == 0) break; }
    int e = sign(w, k, '[') ? k : k - 1, b = e;
    while (b > s && (strchr("a.", w->w[b - 1].k) && w->w[b - 1].k)) { if (in_words(w, b - 1, (const char *const[]){"return", "in", "if", "while", "else", 0})) break; b--; }
    r = rec_of_path(w, b, e + (sign(w, k, '[') ? 0 : 1));
    if (r >= 0 && tuples_[r].n == n) return r;
    if (sign(w, k, '(') && sign(w, e, 'a') && !of_it(w, e)) { /* new Cart(1,(0,0))  Far((0,0)): what stands there where it is written */
      int nth = 0, found = -1;
      bool one = true;
      for (int q = k + 1; q < i; nth++) { int m = next_comma(w, q, closing(w, k, w->n)); if (m >= i) break; q = m + 1; }
      for (int m = 0; m < nplaces; m++) {
        int o = opens_at(w, places_[m].o - 1), p = o + 1;
        if (o < 2 || o == k || !sign(w, o, '(') || !same_word(w, o - 1, word_at(w, e)) || in_words(w, o - 2, (const char *const[]){"new", "return", 0}) || tuples_[places_[m].rec].n != n) continue;
        for (int q = 0; q < nth && p < places_[m].o; q++) p = comma_between(w, p, closing(w, o, w->n)) + 1;
        if (p != places_[m].o) continue;
        if (found >= 0 && found != places_[m].rec) one = false;
        found = places_[m].rec;
      }
      if (found >= 0 && one) return found;
    }
    if (sign(w, k, '(') && sign(w, e, 'a') && of_it(w, e)) { /* order.AddFirst((key,value)), and order is of a class of the program: what its AddFirst takes */
      int v = value_start(w, e - 1), nth = 0;
      char *T = v < 0 ? 0 : guess(w, v, e - 1);
      for (int q = k + 1; q < i; nth++) { int m = next_comma(w, q, closing(w, k, w->n)); if (m >= i) break; q = m + 1; }
      int cn = T ? class_named(w, no_ask(T)) : -1, co = cn < 0 ? w->n : find_sign(w, cn, w->n, '{'), cz = co < w->n ? closing(w, co, w->n) : 0;
      for (int q = co + 1; q < cz; q++) {
        if (!same_word(w, q, word_at(w, e)) || !sign(w, q + 1, '(') || of_it(w, q) || !strchr("a>]?)", w->w[q - 1].k) || in_words(w, q - 1, (const char *const[]){"return", "new", "else", "in", "await", 0})) continue;
        int z = closing(w, q + 1, w->n), p = q + 2;
        for (int m = 0; m < nth && p < z; m++) p = comma_between(w, p, z) + 1;
        for (int m = 0; m < nplaces && p < z; m++) if (places_[m].o == p && tuples_[places_[m].rec].n == n) return places_[m].rec;
      }
    }
  }
  if (sign(w, i - 1, '=') && sign(w, i - 2, 'a') && (r = held_by(word_at(w, i - 2))) >= 0) return r;
  if (sign(w, i - 1, '=') && sign(w, i - 2, ']')) { int b = value_start(w, i - 1); if (b >= 0 && (r = rec_of_path(w, b, i - 1)) >= 0 && tuples_[r].n == n) return r; } /* sums[key]=(1,2); */
  if (sign(w, i - 1, ':') || pair(w, i - 2, "??")) { /* there?s:(0,0)  s??(0,0) */
    int b = sign(w, i - 1, ':') ? value_start(w, i - 1) : value_start(w, i - 2), e = sign(w, i - 1, ':') ? i - 1 : i - 2;
    if (b >= 0 && (r = rec_of_path(w, b, e)) >= 0 && tuples_[r].n == n) return r;
    if (b >= 0 && b + 1 == e) for (int k = b - 1; k > 4; k--) { /* all.TryGetValue(key,out var s)?s:(0,0) */
      if (strchr(";{}", w->w[k].k)) break;
      if (!same_word(w, k, "TryGetValue") || !sign(w, k - 1, '.') || !sign(w, k + 1, '(')) continue;
      int z = closing(w, k + 1, w->n), v = value_start(w, k - 1);
      if (z < w->n && same_word(w, z - 1, word_at(w, b)) && v >= 0 && (r = rec_of_path(w, v, k - 1)) >= 0 && tuples_[r].n == n) return r;
    }
  }
  Thrower f[256];
  int nf = functions_of(w, f, 256), in = around_it(f, nf, i);
  if ((same_word(w, i - 1, "return") || (in >= 0 && i == f[in].open + 2)) && in >= 0) return held_by(word_at(w, f[in].name));
  return -1;
}
static bool several_value(Words *w, int i) { /* is the ( at i the start of (a,b), a value? */
  int c = closing(w, i, w->n), p = i - 1;
  if (c >= w->n || p < 0 || next_comma(w, i + 1, c) >= c || pair(w, c + 1, "=>") || (sign(w, c + 1, '=') && !pair(w, c + 1, "==")) || same_word(w, c + 1, "in")) return false;
  if (pair(w, p - 1, "=>") || pair(w, p - 1, "==") || pair(w, p - 1, "!=")) return true;
  if (sign(w, p, 'a')) return in_words(w, p, (const char *const[]){"return", "in", "is", "and", "or", "else", "case", "when", "not", 0});
  return strchr("=(,{[:?", w->w[p].k) != 0;
}
static int path_start(Words *w, int dot);
static bool of_made(Words *w, int dot) { /* zs[0].Item1 where zs holds a Made1, a record that got its name before */
  int s = value_start(w, dot);
  char *T = s < 0 ? 0 : guess(w, s, dot);
  int at = T && *T != '(' ? class_named(w, T) : -1; /* record Both(int Item1,List<(string N,int O)> Item2); */
  return T && (!strncmp(T, "Made", 4) || (at > 0 && same_word(w, at - 1, "record") && sign(w, at + 1, '(') && anywhere(w, at + 2, closing(w, at + 1, w->n), word_at(w, dot + 1))));
}
static char *no_tuples(Words *w) {
  ntuples = nplaces = nholding = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    Several s;
    if (!sign(w, i, '(') || !several_type(w, i, &s)) continue;
    for (int k = i + 1; k < closing(w, i, w->n); k++) if (sign(w, k, '(')) return 0; /* one in another one */
    int r = 0;
    while (r < ntuples && !same_several(&tuples_[r], &s, true)) r++;
    if (r == ntuples) { if (r == 24 || nplaces == 400) return 0; tuples_[ntuples++] = s; }
    if (nplaces == 400) return 0;
    places_[nplaces++] = (Place){i, closing(w, i, w->n), r};
  }
  for (int i = 1; i + 3 < w->n; i++) { /* var p=(Name:"a",N:2); */
    if (!sign(w, i, '(') || !sign(w, i + 1, 'a') || !sign(w, i + 2, ':') || !several_value(w, i)) continue;
    Several s = {0};
    int c = closing(w, i, w->n), q = 0;
    for (int a = i + 1; a < c && s.n < 8; s.n++) {
      int z = next_comma(w, a, c), v = a + 2;
      if (!sign(w, a, 'a') || !sign(w, a + 1, ':')) { s.n = 0; break; }
      s.names[s.n] = word_at(w, a);
      s.types[s.n] = v + 1 < z ? 0 : sign(w, v, '"') ? "string" : sign(w, v, '\'') ? "char" : sign(w, v, '0') ? strpbrk(word_at(w, v), "fFdDmMlLuUxXeE") ? 0 : strchr(word_at(w, v), '.') ? "double" : "int" : same_word(w, v, "true") || same_word(w, v, "false") ? "bool" : 0;
      if (!s.types[s.n]) s.types[s.n] = guess(w, v, z);
      if (!s.types[s.n]) { s.n = 0; break; }
      a = z + 1;
    }
    if (s.n < 2) continue;
    while (q < ntuples && !same_several(&tuples_[q], &s, true)) q++;
    if (q == ntuples && ntuples < 24) tuples_[ntuples++] = s;
  }
  char *of_them[40];
  int which_[40], nof = 0;
  for (int i = 3; i + 4 < w->n && nof < 40; i++) { /* var v=(s,n);: v.s, or Item1 */
    if (!sign(w, i, '(') || !several_value(w, i) || (sign(w, i + 1, 'a') && sign(w, i + 2, ':'))) continue;
    int c = closing(w, i, w->n), q = 0;
    bool var_ = sign(w, i - 1, '=') && sign(w, i - 2, 'a') && same_word(w, i - 3, "var") && sign(w, c + 1, ';');
    if (!var_) continue;
    Several s = {0};
    for (int a = i + 1; a < c && s.n < 8; s.n++) {
      int z = next_comma(w, a, c), at = z - 1;
      if (sign(w, a, 'a') && sign(w, a + 1, ':')) { s.names[s.n] = word_at(w, a); a += 2; }
      if (!(s.types[s.n] = guess(w, a, z))) { s.n = 0; break; }
      if (!s.names[s.n] && sign(w, at, 'a') && (at == a || sign(w, at - 1, '.'))) for (int k = 1; k < w->n && !s.names[s.n]; k++) if ((k < i || k > c) && same_word(w, k, word_at(w, at)) && sign(w, k - 1, '.') && same_word(w, k - 2, word_at(w, i - 2))) s.names[s.n] = word_at(w, at);
      a = z + 1;
    }
    if (s.n < 2) continue;
    bool named = false;
    for (int k = 0; k < s.n; k++) named |= s.names[k] != 0;
    while (q < ntuples && !same_several(&tuples_[q], &s, named)) q++;
    if (q == ntuples && ntuples < 24) tuples_[ntuples++] = s;
    if (q < ntuples) { of_them[nof] = word_at(w, i - 2); which_[nof++] = q; }
  }
  /* (int,int) is the (int R,int C) that has the same types, when there is one of these */
  int now[24];
  for (int r = 0; r < ntuples; r++) {
    bool named = false;
    int like = -1, likes = 0;
    for (int k = 0; k < tuples_[r].n; k++) named |= tuples_[r].names[k] != 0;
    for (int q = 0; q < ntuples && !named; q++) if (q != r && same_several(&tuples_[q], &tuples_[r], false)) { like = q; likes++; }
    now[r] = likes == 1 ? like : r;
  }
  int left = 0, moved[24];
  for (int r = 0; r < ntuples; r++) { moved[r] = left; if (now[r] == r) tuples_[left++] = tuples_[r]; }
  for (int k = 0; k < nplaces; k++) places_[k].rec = moved[now[places_[k].rec]];
  ntuples = left;
  static const char *const called[] = {"Pair", "Triple", "Four", "Several"};
  for (int r = 0; r < ntuples; r++) for (int q = 1; !tuples_[r].name || q == 1; q++) {
    char *it = fmt(q > 1 ? "%s%d" : "%s", called[tuples_[r].n > 4 ? 3 : tuples_[r].n - 2], q);
    bool taken = anywhere(w, 0, w->n, it);
    for (int k = 0; k < r; k++) taken |= eq(tuples_[k].name, it);
    tuples_[r].name = taken ? 0 : it;
  }
  /* who holds them */
  for (int k = 0; k < nof; k++) hold(of_them[k], moved[now[which_[k]]]);
  for (int k = 0; k < nplaces; k++) {
    int q = brackets_after(w, places_[k].c + 1), d = 0, s = header_start(w, places_[k].o);
    if (same_word(w, places_[k].o - 2, "PriorityQueue")) for (int deep = 1; q < w->n && deep > 0; q++) deep += sign(w, q, '<') - sign(w, q, '>'); /* PriorityQueue<(int,int),int> q */
    for (; q < w->n && !(sign(w, q, 'a') && !d) && !strchr("(){};=", w->w[q].k); q++) { if (sign(w, q, '<')) d++; }
    for (; q < w->n && strchr(">[],?", w->w[q].k); q++);
    if (sign(w, q, 'a') && !in_words(w, q, (const char *const[]){"in", "is", "as", 0})) { hold(word_at(w, q), places_[k].rec); said_of(word_at(w, q), anywhere(w, s, places_[k].o, "Dictionary") || anywhere(w, s, places_[k].o, "SortedDictionary"), sign(w, places_[k].c + 1, '?')); }
    else for (int m = s; m < places_[k].o; m++) if (sign(w, m, 'a') && sign(w, m + 1, '=')) { hold(word_at(w, m), places_[k].rec); said_of(word_at(w, m), anywhere(w, s, places_[k].o, "Dictionary") || anywhere(w, s, places_[k].o, "SortedDictionary"), false); break; } /* var rows=new List<(int,int)>(); */
  }
  for (int round = 0; round < 3; round++) for (int i = 0; i + 4 < w->n; i++) {
    if (same_word(w, i, "var") && sign(w, i + 1, 'a') && (sign(w, i + 2, '=') || same_word(w, i + 2, "in"))) {
      int s = same_word(w, i + 2, "in") ? closing(w, i - 1, w->n) : find_sign(w, i, w->n, ';'), r = rec_of_path(w, i + 3, s);
      if (r < 0 && s < w->n && sign(w, s - 1, ')') && sign(w, i + 2, '=')) for (int k = i + 4; k < s; k++) if (sign(w, k, '(') && closing(w, k, w->n) == s - 1) { if (several_value(w, k) && (sign(w, k - 1, ':') || pair(w, k - 2, "??"))) r = rec_of_value(w, k); break; } /* var old=there?s:(0,0); */
      if (r >= 0) hold(word_at(w, i + 1), r);
    } else if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && !in_words(w, i + 1, (const char *const[]){"Zip", 0})) { /* rows.OrderBy(t=>t.K) */
      int b = i, z = sign(w, i + 3, '(') ? closing(w, i + 3, w->n) : i + 3;
      if (!pair(w, z + 1, "=>")) continue;
      for (; b > 0; b--) { if (strchr(")]", w->w[b - 1].k)) { int d = 0; for (b--; b > 0; b--) { if (strchr(")]", w->w[b].k)) d++; if (strchr("([", w->w[b].k) && --d == 0) break; } b++; continue; } if (!strchr("a.", w->w[b - 1].k) || in_words(w, b - 1, (const char *const[]){"return", "in", "if", "while", 0})) break; }
      int r = rec_of_path(w, b, i);
      if (r < 0) continue;
      if (z == i + 3) hold(word_at(w, z), r);
      else if (!same_word(w, i + 1, "Select") && !same_word(w, i + 1, "Aggregate")) for (int m = i + 4; m < z; m++) if (sign(w, m, 'a') && strchr(",)", w->w[m + 1].k)) hold(word_at(w, m), r);
    }
  }
  /* and now all of them */
  nhabits = 0;
  int got = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    bool type = false;
    for (int k = 0; k < nplaces; k++) if (places_[k].o == i) { cut_words(w, i, places_[k].c + 1, fmt("%s%s", tuples_[places_[k].rec].name, sign(w, places_[k].c + 1, 'a') ? " " : "")); i = places_[k].c; type = true; }
    if (type) continue;
    if (!ntuples && !sign(w, i, '(')) continue;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), ".Item")) {
      char *x = word_at(w, i), *p;
      for (int from = 0; (p = strstr(x + from, ".Item")); from = (int)(p - x) + 5) {
        int k = p[5] - '1', a = (int)(p - x), z = a, r;
        if (k < 0 || k > 7 || name_sign(p[6])) continue;
        while (a > 0 && (name_sign(x[a - 1]) || strchr(".[]", x[a - 1]))) a--;
        Words in = words_of(slice(x, a, z));
        r = rec_of_path(&in, 0, in.n);
        if (r < 0 && ntuples == 1) r = 0;
        if (r < 0) for (int q = 0; q < ntuples; q++) if (tuples_[q].names[0]) return 0;
        if (r >= 0 && k < tuples_[r].n) x = fmt("%s.%s%s", slice(x, 0, z), tuple_field(&tuples_[r], k), x + z + 6);
        p = x + z;
      }
      if (!eq(x, word_at(w, i))) cut_words(w, i, i + 1, x);
      continue;
    }
    if (sign(w, i, '.') && sign(w, i - 1, 'a') && is_said(word_at(w, i - 1), false) && same_word(w, i + 1, "Value")) { cut_words(w, i, i + 2, ""); i++; continue; } /* (int,int)? best: best.Value.Item1 */
    if (sign(w, i, '.') && sign(w, i - 1, 'a') && is_said(word_at(w, i - 1), false) && same_word(w, i + 1, "HasValue")) { cut_words(w, i, i + 2, "!=null"); i++; continue; }
    if (ntuples && sign(w, i, '.') && sign(w, i + 1, 'a')) { /* p.x++;  p.x=9; it is a value: p gets a new one, and a list that has the old one keeps it */
      int e = i + 2;
      bool step = pair(w, e, "++") || pair(w, e, "--"), sum = !step && sign(w, e + 1, '=') && strchr("+-*/%|&^", w->w[e].k), set = sign(w, e, '=') && !pair(w, e, "==") && !pair(w, e, "=>");
      bool ahead = false;
      if (!step && !sum && !set && !ahead) goto no_change;
      int b = path_start(w, i), rec = rec_of_path(w, b, i), at = -1;
      if (rec < 0) goto no_change;
      char *f = word_at(w, i + 1);
      for (int k = 0; k < tuples_[rec].n; k++) if (eq(tuple_field(&tuples_[rec], k), f) || eq(fmt("Item%d", k + 1), f)) at = k;
      if (at < 0) goto no_change;
      int z = step ? e + 2 : find_sign(w, e, w->n, ';');
      if (!sign(w, z, ';') || !(strchr("{};)", w->w[b - 1].k) || same_word(w, b - 1, "else"))) return 0;
      for (int k = b; k < i; k++) if (sign(w, k, '(') || pair(w, k, "++") || pair(w, k, "--")) return 0;
      for (int k = e; k < z; k++) if (several_value(w, k) && sign(w, k, '(')) return 0;
      char *p = part(w, b, i), *old = fmt("%s.%s", p, tuple_field(&tuples_[rec], at));
      Buf now_ = {0};
      put(&now_, fmt("%s=new %s(", p, tuples_[rec].name));
      for (int k = 0; k < tuples_[rec].n; k++) put(&now_, fmt("%s%s", k ? "," : "", k != at ? fmt("%s.%s", p, tuple_field(&tuples_[rec], k)) : step ? fmt("%s%c1", old, w->w[e].k) : sum ? fmt("%s%c(%s)", old, w->w[e].k, part(w, e + 2, z)) : part(w, e + 1, z)));
      put(&now_, ")");
      for (int k = b; k < z; k++) if (sign(w, k, '.') && k != i && sign(w, k + 1, 'a') && !strncmp(word_at(w, k + 1), "Item", 4)) return 0;
      cut_words(w, b, z, now_.p);
      i = z;
      continue;
    }
  no_change:
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && !strncmp(word_at(w, i + 1), "Item", 4) && isdigit((unsigned char)word_at(w, i + 1)[4]) && !word_at(w, i + 1)[5]) {
      int k = word_at(w, i + 1)[4] - '1', b = i, r;
      for (; b > 0; b--) { if (strchr(")]", w->w[b - 1].k)) { int d = 0; for (b--; b > 0; b--) { if (strchr(")]", w->w[b].k)) d++; if (strchr("([", w->w[b].k) && --d == 0) break; } b++; continue; } if (!strchr("a.", w->w[b - 1].k) || in_words(w, b - 1, (const char *const[]){"return", "in", "if", "while", 0})) break; }
      r = rec_of_path(w, b, i);
      if (r < 0 && of_made(w, i)) continue;
      if (r < 0 && ntuples == 1) r = 0;
      if (r < 0) { bool plain = true; for (int q = 0; q < ntuples; q++) if (tuples_[q].names[0]) plain = false; if (!plain) return 0; continue; }
      if (k < 0 || k >= tuples_[r].n) return 0;
      if (tuples_[r].names[k]) cut_words(w, i + 1, i + 2, tuples_[r].names[k]);
      continue;
    }
    if (!sign(w, i, '(')) continue;
    int c = closing(w, i, w->n);
    if (c >= w->n || next_comma(w, i + 1, c) >= c) continue;
    bool var_ = same_word(w, i - 1, "var");
    if (sign(w, i - 1, '(') && same_word(w, i - 2, "foreach")) continue;
    if (same_word(w, c + 1, "in") && ((var_ && sign(w, i - 2, '(') && same_word(w, i - 3, "foreach")) || (sign(w, i - 1, '(') && same_word(w, i - 2, "foreach")))) {
      int o = var_ ? i - 2 : i - 1, z = closing(w, o, w->n), r = rec_of_path(w, c + 2, z), n = 0, e = statement_end(w, z + 1, w->n);
      if (r < 0 || (c + 3 == z && is_said(word_at(w, c + 2), true))) continue; /* of a Map: that has its own turn */
      if (e <= z) return 0;
      char *it = free_name(w, got ? fmt("one%d", got + 1) : "one");
      got++;
      Buf b = {0};
      put(&b, "");
      for (int a = i + 1; a < c; n++) { int m = comma_between(w, a, c); if (n >= tuples_[r].n) return 0; if (!same_word(w, m - 1, "_")) put(&b, fmt("%s %s=%s.%s;", var_ || m - a == 1 ? "var" : part(w, a, m - 1), word_at(w, m - 1), it, tuple_field(&tuples_[r], n))); a = m + 1; }
      if (n != tuples_[r].n) return 0;
      cut_words(w, o + 1, c + 1, fmt("var %s", it));
      if (sign(w, z + 1, '{')) cut_words(w, z + 2, z + 2, b.p);
      else { cut_words(w, z + 1, z + 1, fmt("{%s", b.p)); cut_words(w, e, e, "}"); }
      i = c;
      continue;
    }
    if (sign(w, c + 1, '=') && !pair(w, c + 1, "==") && !pair(w, c + 1, "=>")) { /* var (a,b)=...;  (a,b)=(b,a);  (int a,int b)=...; */
      int s = var_ ? i - 1 : i, v = c + 2, e = find_sign(w, v, w->n, ';'), n = 0;
      if (e >= w->n || !(s == 0 || strchr("{};)", w->w[s - 1].k) || same_word(w, s - 1, "else"))) return 0;
      int r = rec_of_path(w, v, e);
      bool value = sign(w, v, '(') && closing(w, v, w->n) == e - 1;
      if (r < 0 && !value) for (int k = v; k < e; k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, e); else if (pair(w, k, "=>")) return 0; }
      int parts = 0;
      for (int a = i + 1; a < c; a = comma_between(w, a, c) + 1) parts++;
      if (r < 0 && !value) r = only_of(parts);
      if (r < 0 && !value && !ntuples) continue;
      if (r < 0 && !value) return 0;
      if (!value && tuples_[r].n != parts) return 0;
      char *it = free_name(w, got ? fmt("two%d", got + 1) : "two");
      got++;
      Buf b = {0}, after = {0}, last_ = {0}; /* (cur,cur.Next)=(...): cur.Next is that of the old cur */
      put(&b, ""); put(&after, ""); put(&last_, "");
      if (!value) put(&b, fmt("var %s=%s;", it, part(w, v, e)));
      for (int a = i + 1, x = v + 1; a < c; n++) {
        int m = comma_between(w, a, c), y = value ? next_comma(w, x, e - 1) : 0;
        bool named = m - a > 1 && type_end(w, a, m) == m - 1 && sign(w, m - 1, 'a') && !sign(w, m - 2, '.');
        for (int k = a; k < m; k++) if (pair(w, k, "++") || pair(w, k, "--")) return 0;
        char *to = m - a == 1 ? var_ ? fmt("var %s", word_at(w, a)) : word_at(w, a) : part(w, a, m), *from = value ? part(w, x, y) : fmt("%s.%s", it, tuple_field(&tuples_[r], n));
        if (value && y == x) return 0;
        for (int k = x; value && k < y; k++) if (several_value(w, k) && sign(w, k, '(')) return 0;
        if (!same_word(w, m - 1, "_")) { if (value && !var_ && !named) { put(&b, fmt("var %s_%d=%s;", it, n + 1, from)); put(m - a == 1 ? &last_ : &after, fmt("%s=%s_%d;", to, it, n + 1)); } else put(var_ || named || !value ? &b : &after, fmt("%s=%s;", to, from)); }
        a = m + 1;
        x = y + 1;
      }
      bool wrap = bare_place(w, s);
      cut_words(w, s, e + 1, fmt("%s%s%s%s", wrap ? "{" : "", b.p, fmt("%s%s", after.p, last_.p), wrap ? "}" : ""));
      i = e;
      continue;
    }
    if (!ntuples || !several_value(w, i)) continue;
    if (same_word(w, i - 1, "case") || same_word(w, c + 1, "switch") || same_word(w, i - 1, "is") || (sign(w, i - 1, '(') && same_word(w, i - 2, "switch"))) return 0;
    if ((sign(w, c + 1, '.') && same_word(w, c + 2, "CompareTo")) || (sign(w, i - 1, '(') && same_word(w, i - 2, "CompareTo"))) { i = c; continue; }
    if (pair(w, i - 2, "=>")) { /* OrderBy(x=>(x.A,x.B)): that is an order */
      int k = i - 3, d = 0;
      for (; k > 0 && !strchr(";{}", w->w[k].k); k--) { if (sign(w, k, ')')) d++; if (sign(w, k, '(') && d-- == 0) break; }
      if (in_words(w, k - 1, (const char *const[]){"OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "MinBy", "MaxBy", "Max", "Min", "GroupBy", "DistinctBy", 0})) { i = c; continue; }
    }
    int r = rec_of_value(w, i), n = 0;
    if (r < 0 || tuples_[r].n < 2) return 0;
    cut_words(w, i, i + 1, fmt("%s%s(", sign(w, i - 1, 'a') ? " new " : "new ", tuples_[r].name));
    for (int a = i + 1; a < c; n++) { if (sign(w, a, 'a') && sign(w, a + 1, ':')) cut_words(w, a, a + 2, ""); a = next_comma(w, a, c) + 1; }
    if (n != tuples_[r].n) return 0;
  }
  if (!nhabits) return 0;
  bool said = false, ordered = false; /* is one printed as a whole? is a list of them sorted without a key? */
  for (int i = 1; i + 2 < w->n; i++) {
    if (sign(w, i, '.') && in_words(w, i + 1, (const char *const[]){"Sort", "Max", "Min", "Order", "OrderDescending", 0}) && sign(w, i + 2, '(') && sign(w, i + 3, ')')) ordered |= rec_of_path(w, path_start(w, i), i) >= 0;
    if (same_word(w, i, "SortedSet") || same_word(w, i, "SortedDictionary") || (same_word(w, i, "OrderBy") && pair(w, i + 3, "=>") && same_word(w, i + 5, word_at(w, i + 2)) && sign(w, i + 6, ')'))) ordered = true;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* {q} */
      char *x = word_at(w, i);
      for (int k = 1; x[k]; k++) if (x[k] == '{' && x[k + 1] != '{') { int e = k + 1; while (name_sign(x[e]) || strchr(".[]", x[e])) { if (!x[e]) break; e++; } int b = e; while (b > k + 1 && name_sign(x[b - 1])) b--; if (strchr("},:", x[e])) { Words in = words_of(slice(x, k + 1, e)); said |= in.n && rec_of_path(&in, 0, in.n) >= 0 && (held_by(slice(x, b, e)) >= 0 || x[e - 1] == ']'); } k = e - 1; }
    }
    if (!sign(w, i, 'a') || held_by(word_at(w, i)) == -1 || (sign(w, i + 1, '.') && !same_word(w, i + 2, "ToString") && !same_word(w, i + 2, "Select") && !same_word(w, i + 2, "Where")) || sign(w, i + 1, 'a')) continue;
    int s = header_start(w, i);
    if (anywhere(w, s, i, "Console") || anywhere(w, s, i, "Join") || anywhere(w, s, i, "Append") || sign(w, i - 1, '+') || sign(w, i + 1, '+') || same_word(w, i + 2, "ToString")) said = true;
  }
  Buf recs = {0};
  put(&recs, "");
  for (int r = 0; r < ntuples; r++) { put(&recs, fmt("record %s(", tuples_[r].name)); for (int k = 0; k < tuples_[r].n; k++) put(&recs, fmt("%s%s %s", k ? "," : "", tuples_[r].types[k], tuple_field(&tuples_[r], k))); 
    Buf more = {0};
    put(&more, "");
    if (said) { put(&more, "public override string ToString(){return $\"("); for (int k = 0; k < tuples_[r].n; k++) put(&more, fmt("%s{this.%s}", k ? ", " : "", tuple_field(&tuples_[r], k))); put(&more, ")\";}"); }
    bool order = ordered;
    for (int k = 0; k < tuples_[r].n; k++) { const char *t = tuples_[r].types[k]; order &= eq(t, "int") || eq(t, "long") || eq(t, "double") || eq(t, "char"); }
    if (order) { put(&more, fmt("public int CompareTo(%s other){", tuples_[r].name)); for (int k = 0; k < tuples_[r].n; k++) { char *f = tuple_field(&tuples_[r], k); put(&more, fmt("if(%s!=other.%s){return %s<other.%s?-1:1;}", f, f, f, f)); } put(&more, "return 0;}"); }
    put(&recs, !*more.p ? ");\n" : order ? fmt("):IComparable<%s>{%s}\n", tuples_[r].name, more.p) : fmt("){%s}\n", more.p));
  }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  if (ntuples) cut_words(w, top, top, recs.p);
  return with_habits(w->s);
}
