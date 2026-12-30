/* BigInteger, and every class with implicit operator T(int n): BigInteger x=5; total=0; return 1; Of(100): the conversion that C# does by itself is written */
static int said_before(Words *w, int i, const char *name) { /* where the variable is declared that this name is at i: string n; in this function, not the BigInteger n of another one. 0: not in front of it */
  static const char *const no[] = {"return", "in", "new", "else", "case", "await", "is", "out", "ref", "throw", "goto", "and", "or", "not", "when", "yield", 0};
  for (int d = i - 1; d > 0; d--) {
    if (sign(w, d, '}')) { int deep = 1; while (d > 0 && deep) { d--; deep += sign(w, d, '}') ? 1 : sign(w, d, '{') ? -1 : 0; } continue; }
    if (!same_word(w, d, name) || !(strchr("=;,)", w->w[d + 1].k) || same_word(w, d + 1, "in")) || pair(w, d + 1, "==") || pair(w, d + 1, "=>")) continue;
    if ((sign(w, d - 1, 'a') && !in_words(w, d - 1, no)) || (sign(w, d - 1, '?') && sign(w, d - 2, 'a') && strchr("(,;{}", w->w[d - 3 < 0 ? 0 : d - 3].k))) return d;
  }
  return 0;
}
static bool has_type(Words *w, int from, int to, const char *T) { /* is what stands there a T? by the names in it: a variable, a field or a function that is declared with T */
  static const char *const its_own[] = {"IsZero", "IsOne", "IsEven", "Sign", "CompareTo", "Compare", "TryParse", "ToString", "Length", "Count", "Equals", 0};
  if (same_word(w, from, "new") && same_word(w, from + 1, T)) return closing(w, from + 2, w->n) >= to - 1;
  for (int i = from; i < to; i++) { /* a<b is a bool */
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, to); continue; }
    if (sign(w, i, '?') && !sign(w, i + 1, '.') && !sign(w, i + 1, '?')) { from = i + 1; break; }
    if ((sign(w, i, '=') && (sign(w, i + 1, '=') || sign(w, i - 1, '!'))) || pair(w, i, "&&") || pair(w, i, "||") || (strchr("<>", w->w[i].k) && !sign(w, i - 1, '=') && !(sign(w, i - 1, 'a') && isupper((unsigned char)*word_at(w, i - 1))))) return false;
  }
  for (int i = from; i < to; i++) {
    if (!sign(w, i, 'a')) { if (sign(w, i, '(') && i > from && !strchr("a>)", w->w[i - 1].k)) { int c = closing(w, i, to); if (!sign(w, c + 1, '.') && has_type(w, i + 1, c, T)) return true; i = c; } continue; }
    int e = i; /* a.b(c).d: the last name says it */
    while (e < to) {
      int n = e + 1;
      if (sign(w, n, '<')) { int q = type_end(w, e, to); if (sign(w, q, '(')) n = q; }
      while (n < to && strchr("([", w->w[n].k)) n = closing(w, n, to) + 1;
      if (n + 1 < to && sign(w, n, '.') && sign(w, n + 1, 'a')) { e = n + 1; continue; }
      if (n + 2 < to && sign(w, n, '?') && sign(w, n + 1, '.')) { e = n + 2; continue; }
      break;
    }
    if (!in_words(w, e, its_own)) {
      if (e > i && same_word(w, i, T)) return true; /* BigInteger.Pow(..) */
      if (e > i && in_words(w, i, (const char *const[]){"int", "long", "double", "decimal", "Numbers", "Math", "Convert", 0})) { i = e; while (i + 1 < to && strchr("([", w->w[i + 1].k)) i = closing(w, i + 1, to); continue; } /* int.Parse(s), beside its own Parse */
      char *name = word_at(w, e);
      int near_ = e == i ? said_before(w, i, name) : 0;
      bool other = near_ && !same_word(w, near_ - 1 - sign(w, near_ - 1, '?'), T) && !same_word(w, near_ - 1, "var");
      for (int d = other ? w->n : 1; d < w->n; d++) if (same_word(w, d, name) && (same_word(w, d - 1, T) || (sign(w, d - 1, ']') && sign(w, d - 2, '[') && same_word(w, d - 3, T) && sign(w, e + 1, '[')) || (sign(w, d - 1, '>') && same_word(w, d - 2, T) && sign(w, e + 1, '[')))) return true;
      if (e == i && !other) for (int d = 1; d < i; d++) if (same_word(w, d, name) && same_word(w, d - 1, "var")) { int z = find_sign(w, d, w->n, ';'); if (sign(w, d + 1, '=') && z < i && has_type(w, d + 2, z, T)) return true; if (same_word(w, d + 1, "in") && sign(w, d + 2, 'a')) for (int q = 1; q < w->n; q++) if (same_word(w, q, word_at(w, d + 2)) && ((sign(w, q - 1, '>') && same_word(w, q - 2, T)) || (sign(w, q - 1, ']') && same_word(w, q - 3, T)))) return true; }
    }
    while (e + 1 < to && strchr("([", w->w[e + 1].k)) e = closing(w, e + 1, to) - (closing(w, e + 1, to) == e + 1);
    i = e;
  }
  return false;
}
static char *as_type(Words *w, int from, int to, const char *T, const char *by) { /* 0: it is one already */
  for (int q = from; q + 1 < to; q++) { /* k switch{1=>5,_=>Zero}: each arm by itself */
    if (strchr("([{", w->w[q].k)) { q = closing(w, q, to); continue; }
    if (!same_word(w, q, "switch") || !sign(w, q + 1, '{') || closing(w, q + 1, to) != to - 1) continue;
    Buf b = {0};
    bool any = false;
    int done = from;
    for (int x = q + 2; x < to - 1;) {
      int e = next_comma(w, x, to - 1), g = x;
      while (g < e && !pair(w, g, "=>")) g = strchr("([{", w->w[g].k) ? closing(w, g, e) + 1 : g + 1;
      char *now = g + 2 < e ? as_type(w, g + 2, e, T, by) : 0;
      if (now) { put(&b, part(w, done, g + 2)); put(&b, now); done = e; any = true; }
      x = e + 1;
    }
    if (!any) return 0;
    put(&b, part(w, done, to));
    return b.p;
  }
  for (int q = from, colon = -1; q < to; q++) { /* n<2?1:n*Fact(n-1): each side by itself */
    if (strchr("([{", w->w[q].k)) { q = closing(w, q, to); continue; }
    if (pair(w, q, "??")) { q++; continue; }
    if (pair(w, q, "=>")) break;
    if (!sign(w, q, '?') || sign(w, q + 1, '.') || sign(w, q + 1, '[')) continue;
    int deep = 0;
    for (int k = q + 1; k < to && colon < 0; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, to); continue; } if (sign(w, k, '?') && !sign(w, k + 1, '.') && !sign(w, k + 1, '?') && !sign(w, k - 1, '?')) deep++; if (sign(w, k, ':') && deep-- == 0) colon = k; }
    if (colon < 0) break;
    char *one = as_type(w, q + 1, colon, T, by), *two = as_type(w, colon + 1, to, T, by);
    return one || two ? fmt("%s?%s:%s", part(w, from, q), one ? one : part(w, q + 1, colon), two ? two : part(w, colon + 1, to)) : 0;
  }
  if (from >= to || (same_word(w, from, "null") && to == from + 1) || same_word(w, from, "default") || sign(w, from, '{') || has_type(w, from, to, T)) return 0;
  if (same_word(w, from, "new") && !sign(w, from + 1, '(')) return 0;
  for (int i = from; i < to; i++) if (pair(w, i, "=>") || same_word(w, i, "out") || same_word(w, i, "switch") || same_word(w, i, "throw")) return 0;
  char *G = guess(w, from, to); /* cells[r,c] of a Rat[,] */
  if (G && eq(no_ask(G), T)) return 0;
  return fmt(by, part(w, from, to));
}
static char *class_around(Words *w, int i) { /* the name of the class that i stands in */
  for (int d = 0; i > 0; i--) {
    if (sign(w, i, '}')) d++;
    if (!sign(w, i, '{') || d-- > 0) continue;
    d = 0;
    for (int k = header_start(w, i); k < i; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "record", 0}) && sign(w, k + 1, 'a')) return word_at(w, k + 1 + same_word(w, k + 1, "struct"));
  }
  return "";
}
static char *its_conversions(Words *w, const char *T, const char *by) {
  static Thrower f[400];
  int n = functions_of(w, f, 400), lo = -1, hi = -1;
  for (int i = 0; i + 2 < w->n; i++) if (in_words(w, i, (const char *const[]){"class", "struct", 0}) && same_word(w, i + 1, T)) { lo = i; while (lo < w->n && !sign(w, lo, '{')) lo++; hi = closing(w, lo, w->n); }
  nhabits = 0;
#define TURN(a, b) do { int a_ = a, b_ = b; char *x_ = as_type(w, a_, b_, T, by); if (x_) { cut_words(w, a_, b_, x_); } } while (0)
  for (int i = 1; i + 2 < w->n; i++) {
    if (i > lo && i < hi) { /* in the type itself: only what its functions give, static F Parse(string s){return 1;} */
      bool gives = false;
      for (int k = 0; k < n && !gives; k++) gives = f[k].name == i + 1 && same_word(w, i, T) && !same_word(w, i + 1, "operator") && !strstr(word_at(w, i + 1), "op_") && !eq(T, "WholeNumber") && !eq(T, "Decimal");
      if (!gives) continue;
    }
    if (same_word(w, i, T) && sign(w, i + 1, 'a') && !same_word(w, i + 1, "operator")) { /* BigInteger x=5,y=0; */
      if (sign(w, i + 2, '=') && !pair(w, i + 2, "==") && !pair(w, i + 2, "=>")) {
        int z = find_sign(w, i, w->n, ';');
        for (int a = i + 3; a < z;) { int e = next_comma(w, a, z); TURN(a, e); a = e + 1; if (a < z && sign(w, a, 'a') && sign(w, a + 1, '=')) a += 2; else if (a < z) break; }
      }
      for (int k = 0; k < n; k++) if (f[k].name == i + 1) { /* what the function gives */
        if (!sign(w, f[k].open, '{')) { TURN(f[k].open + 2, f[k].end - 1); }
        else for (int r = f[k].open; r < f[k].end; r++) if (same_word(w, r, "return") && !sign(w, r + 1, ';') && around_it(f, n, r) == k) TURN(r + 1, find_sign(w, r, w->n, ';'));
      }
      continue;
    }
    if (sign(w, i, '=') && sign(w, i - 1, 'a') && !strchr("=>", w->w[i + 1].k) && !same_word(w, i - 2, T) && !same_word(w, i - 2, "var")) { /* total=0; */
      int a = i - 1, z = find_sign(w, i, w->n, ';');
      while (a > 1 && sign(w, a - 1, '.') && sign(w, a - 2, 'a')) a -= 2;
      if (!strchr(";{})", w->w[a - 1].k) && !same_word(w, a - 1, "else")) continue;
      if (z < w->n && has_type(w, a, i, T)) TURN(i + 1, z);
      continue;
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '(')) { /* Of(100), new Rat(1,2) */
      int k = -1, many = 0, c = closing(w, i + 1, w->n), given = 0;
      for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1) given++;
      bool head = false, of = sign(w, i - 1, '.') && sign(w, i - 2, 'a') && isupper((unsigned char)*word_at(w, i - 2)) && !sign(w, i - 3, '.');
      for (int q = 0; q < n; q++) head |= f[q].name == i;
      if (head) continue;
      for (int q = 0; q < n; q++) if (same_word(w, f[q].name, word_at(w, i)) && (!of || eq(class_around(w, f[q].name), word_at(w, i - 2)))) { int z = closing(w, f[q].o, w->n), takes = 0; for (int a = f[q].o + 1; a < z; a = comma_between(w, a, z) + 1) takes++; if (takes == given) { k = q; many++; } }
      if (!many && same_word(w, i - 1, "new")) for (int q = 1; q < w->n; q++) if (same_word(w, q, word_at(w, i)) && same_word(w, q - 1, "record") && sign(w, q + 1, '(')) { /* record Item(string Name,Rat Amount): new Item("a",3) */
        int z = closing(w, q + 1, w->n);
        for (int a = i + 2, p = q + 2; a < c && p < z;) { int e = next_comma(w, a, c), pe = comma_between(w, p, z); if (same_word(w, p, T) && sign(w, p + 1, 'a')) { char *x = as_type(w, a, e, T, by); if (x) cut_words(w, a, e, x); } a = e + 1; p = pe + 1; }
        break;
      }
      if (many != 1) continue;
      bool its = f[k].name > lo && f[k].name < hi, dot = sign(w, i - 1, '.');
      if (its && (!dot || !(same_word(w, i - 2, T) || same_word(w, i, "CompareTo")))) continue; /* Math.Pow(2,3) */
      if (!its && dot && sign(w, i - 2, 'a') && isupper((unsigned char)*word_at(w, i - 2)) && !sign(w, i - 3, '.')) { bool there = false; for (int q = 1; q < w->n; q++) there |= same_word(w, q, word_at(w, i - 2)) && in_words(w, q - 1, (const char *const[]){"class", "struct", "record", 0}); if (!there) continue; }
      int z = closing(w, f[k].o, w->n);
      for (int a = i + 2, p = f[k].o + 1; a < c && p < z;) { int e = next_comma(w, a, c), pe = comma_between(w, p, z); if (same_word(w, p, T) && sign(w, p + 1, 'a')) { char *x = as_type(w, a, e, T, by); if (x) cut_words(w, a, e, x); } a = e + 1; p = pe + 1; }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_big(Words *w) {
  bool used = false;
  for (int i = 0; i + 1 < w->n; i++) { if (same_word(w, i, "BigInteger")) used = true; if (same_word(w, i, "struct") && same_word(w, i + 1, "BigInteger")) return 0; }
  if (!used) return 0;
  nhabits = 0;
  for (int i = 1; i + 2 < w->n; i++) {
    if (same_word(w, i, "BigInteger") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"One", "Zero", "MinusOne", 0}) && !of_it(w, i)) { cut_words(w, i, i + 3, fmt("new BigInteger(%s)", same_word(w, i + 2, "One") ? "1" : same_word(w, i + 2, "Zero") ? "0" : "-1")); i += 2; continue; }
    if (same_word(w, i, "new") && same_word(w, i + 1, "BigInteger") && sign(w, i + 2, '[')) { /* an array of zeros */
      int c = closing(w, i + 2, w->n);
      if (sign(w, c + 1, '{') || sign(w, c + 1, '[') || next_comma(w, i + 3, c) < c || c == i + 3) { if (c != i + 3 && !sign(w, c + 1, '{')) return 0; continue; }
      cut_words(w, i, c + 1, fmt("Enumerable.Repeat(new BigInteger(0),%s).ToArray()", part(w, i + 3, c)));
      i = c;
      continue;
    }
    if (sign(w, i, '(') && in_words(w, i + 1, (const char *const[]){"long", "int", "double", "BigInteger", 0}) && sign(w, i + 2, ')') && !sign(w, i - 1, 'a')) { /* (long)x, (int)(x%100) */
      int v = i + 3, e = value_end(w, v, w->n);
      if (e <= v) continue;
      bool big = has_type(w, v, e, "BigInteger");
      if (same_word(w, i + 1, "BigInteger")) { cut_words(w, i, e, big ? bare_(w, v, e) : fmt("new BigInteger(%s)", bare_(w, v, e))); i = e - 1; continue; }
      if (!big) continue;
      cut_words(w, i, v, "");
      cut_words(w, e, e, same_word(w, i + 1, "double") ? ".ToReal()" : ".ToLong()");
      i = v - 1;
      continue;
    }
    if (same_word(w, i, "BigInteger") && sign(w, i + 1, 'a')) { /* a field starts as 0 */
      int h = header_start(w, i), o = h - 1;
      if (sign(w, o, ';') || sign(w, o, '}') || sign(w, o, '{')) for (int d = 0; o >= 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
      bool type = false;
      for (int k = o > 0 ? header_start(w, o) : o; k < o; k++) type |= in_words(w, k, (const char *const[]){"class", "struct", 0});
      if (o < 1 || !type || anywhere(w, h, i, "readonly") || anywhere(w, h, i, "static")) continue;
      if (sign(w, i + 2, ';')) cut_words(w, i + 2, i + 2, "=new BigInteger(0)");
      else if (sign(w, i + 2, ',')) { int z = find_sign(w, i, w->n, ';'); bool plain = true; for (int k = i + 1; k < z; k++) plain &= sign(w, k, 'a') || sign(w, k, ','); if (plain) for (int k = i + 1; k < z; k += 2) cut_words(w, k + 1, k + 1, "=new BigInteger(0)"); }
      else if (sign(w, i + 2, '{') && same_word(w, i + 3, "get")) { int z = closing(w, i + 2, w->n); if (!sign(w, z + 1, '=')) cut_words(w, z + 1, z + 1, "=new BigInteger(0);"); }
    }
  }
  Buf own = {0};
  put(&own, "struct BigInteger{");
  for (int q = 0; big_parts_[q][1]; q++) {
    const char *name = big_parts_[q][0];
    bool it = !*name || anywhere(w, 0, w->n, name);
    static const char *const also[][2] = {{"TryParse", "Parse"}, {"IsZero", "GreatestCommonDivisor"}, {"Abs", "GreatestCommonDivisor"}, {"IsZero", "ModPow"}, {"IsEven", "ModPow"}, {0, 0}};
    for (int k = 0; !it && also[k][0]; k++) it = eq(name, also[k][0]) && anywhere(w, 0, w->n, also[k][1]);
    if (!it && (eq(name, "ToLong") || eq(name, "ToReal"))) for (int k = 0; k < nhabits; k++) it |= habits_[k].text && strstr(habits_[k].text, name) != 0;
    if (it) put(&own, big_parts_[q][1]);
  }
  put(&own, "}\n");
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, own.p);
  char *now = with_habits(w->s);
  Words again = words_of(now);
  /* the word BigInteger itself means here that there is none */
  nhabits = 0;
  for (int i = 0; i < again.n; i++) {
    if (same_word(&again, i, "BigInteger")) cut_words(&again, i, i + 1, "WholeNumber");
    else if (sign(&again, i, '"') && again.s[again.w[i].from] == '$' && strstr(word_at(&again, i), "BigInteger")) cut_words(&again, i, i + 1, named_anew(word_at(&again, i), "BigInteger", "WholeNumber"));
  }
  now = with_habits(again.s);
  again = words_of(now);
  char *more = its_conversions(&again, "WholeNumber", "new WholeNumber(%s)");
  return more ? more : now;
}
static char *conversions(Words *w) { /* implicit operator Rat(int n) of the program: once, before the operators get names */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "implicit") || !same_word(w, i + 1, "operator") || !sign(w, i + 3, '(')) continue;
    char *T = word_at(w, i + 2);
    int c = closing(w, i + 3, w->n), many = 0;
    if (eq(T, "WholeNumber") || eq(T, "Decimal")) continue;
    for (int k = 0; k + 2 < w->n; k++) many += same_word(w, k, "implicit") && same_word(w, k + 2, T);
    if (many != 1) return 0;
    char *from = op_type(part(w, i + 4, type_end(w, i + 4, c)));
    char *now = its_conversions(w, T, fmt(eq(from, "wholenumber") ? "%s.op_from_%s_%s(new WholeNumber(%%s))" : "%s.op_from_%s_%s(%%s)", T, from, op_type(T)));
    if (now) return now;
  }
  return 0;
}
