/* the int of C# has 32 bits and goes round. here it has 64: where a program counts on going round (unchecked, a hash) Bits32.Wrap32(n) does it */
static const char *const wide_[] = {"long", "ulong", "uint", "double", "float", "decimal", "BigInteger", 0};
static bool int_there(Words *w, int a, int b) { /* an int, and nothing in it is wider */
  for (int q = 0; wide_[q]; q++) if (anywhere(w, a, b, wide_[q]) || has_type(w, a, b, wide_[q])) return false;
  for (int i = a; i < b; i++) if (sign(w, i, '"') || (sign(w, i, '0') && (strpbrk(word_at(w, i), "LlUu.") || (!strncmp(word_at(w, i), "0x", 2) && strlen(word_at(w, i)) > 9 && word_at(w, i)[2] > '7')))) return false;
  return has_type(w, a, b, "int");
}
static bool counts(Words *w, int i, int a) { return strchr("+-*", w->w[i].k) && i > a && strchr("a0)]'", w->w[i - 1].k) && !same_word(w, i - 1, "return"); }
static bool counts_in(Words *w, int a, int b) { for (int i = a; i < b; i++) if (counts(w, i, a) || pair(w, i, "<<") || (sign(w, i, '-') && !sign(w, i + 1, '0'))) return true; return false; }
static char *going_round(Words *w, int a, int b, bool *clear) { /* the text of a..b. what is divided, shifted to the right or compared in it goes round first */
  Buf t = {0};
  int from = a, last = a;
  bool times = false, sum = false, right = false;
  put(&t, "");
  for (int i = a; i < b; i++) {
    if (counts(w, i, a)) { if (sign(w, i, '*')) times = true; else { sum = true; times = false; } }
    if (sign(w, i, '?') || sign(w, i, ',') || pair(w, i, "&&") || pair(w, i, "||") || pair(w, i, "==") || pair(w, i, "!=") || pair(w, i, "=>")) *clear = false;
    if ((sign(w, i, '/') || sign(w, i, '%')) && times) *clear = false;
    if (pair(w, i, ">>")) { right = true; i++; continue; }
    if (pair(w, i, "<<")) { sum = true; i++; continue; }
    if (strchr("<>", w->w[i].k)) *clear = false;
    if (sign(w, i, '[')) i = closing(w, i, b);
    if (!sign(w, i, '(')) continue;
    int c = closing(w, i, b);
    if (c >= b) { *clear = false; break; }
    if (i > a && strchr("a>]", w->w[i - 1].k)) { i = c; continue; }
    if (counts_in(w, i + 1, c)) {
      bool own = strchr("/%>", w->w[c + 1 < b ? c + 1 : i].k) || (i > a && strchr("/%>", w->w[i - 1].k));
      if (i > last) put(&t, part(w, from, i));
      put(&t, fmt("%s(%s)", own ? "Bits32.Wrap32" : "", going_round(w, i + 1, c, clear)));
      from = c + 1;
      last = c;
    }
    i = c;
  }
  if (right && (sum || times)) *clear = false;
  if (from < b) put(&t, part(w, from, b));
  return t.p;
}
static bool hashes(Words *w, int s, int is, int e) { /* h=h*31+c  h=((h<<5)+h)^c */
  char *it = part(w, s, is);
  for (int i = is + 1; i < e; i++) if (sign(w, i, 'a') && !of_it(w, i) && path_end(w, i) + 1 < e && eq(part(w, i, path_end(w, i) + 1), it)) {
    int z = path_end(w, i) + 1;
    if (pair(w, z, "<<") && (sign(w, z + 2, '0') && atoi(word_at(w, z + 2)) >= 3)) return true;
    if (!sign(w, z, '*') || !sign(w, z + 1, '0')) continue;
    long k = strtol(word_at(w, z + 1), 0, 0);
    if (k >= 17 && k % 2) return true;
  }
  return false;
}
static char *no_wraps(Words *w) {
  char deep[64] = {0}; /* the { that belong to unchecked */
  int n = 0, nf;
  Thrower f[400];
  bool done = false, any = false;
  nhabits = 0;
  nf = functions_of(w, f, 400);
  for (int i = 1; i < w->n; i++) {
    if (sign(w, i, '{')) { if (n < 63) n++; deep[n] = deep[n - 1] || same_word(w, i - 1, "unchecked"); continue; }
    if (sign(w, i, '}')) { if (n) n--; continue; }
    if (same_word(w, i, "unchecked") && sign(w, i + 1, '(')) { /* unchecked(a+b)  unchecked((int)big) */
      int c = closing(w, i + 1, w->n), a = i + 2, b = c;
      bool clear = c < w->n, cast = sign(w, a, '(') && same_word(w, a + 1, "int") && sign(w, a + 2, ')');
      if (cast && sign(w, a + 3, '(')) clear &= closing(w, a + 3, w->n) == c - 1;
      else if (cast) clear &= path_end(w, a + 3) == c - 1;
      if (c < w->n && !cast && has_type(w, a, c, "long")) { cut_words(w, i, i + 1, ""); any = true; continue; } /* a long goes round here as well */
      if (!clear || (!cast && !int_there(w, a, b))) continue;
      char *now = cast ? part(w, a + 3, b) : going_round(w, a, b, &clear);
      if (!clear) continue;
      cut_words(w, i, c + 1, fmt("Bits32.Wrap32(%s)", now));
      done = true;
      i = c;
      continue;
    }
    bool begins = strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else");
    if (!begins || !sign(w, i, 'a')) continue;
    int e = find_sign(w, i, w->n, ';'), is = i;
    if (e >= w->n || in_words(w, i, (const char *const[]){"if", "while", "for", "foreach", "switch", "case", "using", "public", "private", "static", "class", 0})) continue;
    if (same_word(w, i, "return")) {
      int g = deep[n] ? around_it(f, nf, i) : -1;
      bool clear = true;
      if (g < 0 || !same_word(w, f[g].type, "int") || f[g].type + 1 != f[g].name || !counts_in(w, i + 1, e) || !int_there(w, i + 1, e)) continue;
      char *now = going_round(w, i + 1, e, &clear);
      if (clear) { cut_words(w, i, e, fmt("return Bits32.Wrap32(%s)", now)); done = true; i = e; }
      continue;
    }
    bool made = same_word(w, i, "int") && sign(w, i + 1, 'a') && sign(w, i + 2, '=');
    if (made) is = i + 2;
    else { is = path_end(w, i) + 1; while (sign(w, is, '[')) is = closing(w, is, w->n) + 1; }
    char op = is < e && strchr("+-*", w->w[is].k) && sign(w, is + 1, '=') ? w->w[is].k : 0;
    int eq_ = is + (op != 0);
    if (is >= e || !sign(w, eq_, '=') || sign(w, eq_ + 1, '=') || sign(w, eq_ + 1, '>')) continue;
    if (!made && !int_there(w, i, is)) continue;
    if (in_words(w, eq_ + 1, (const char *const[]){"Bits32", "Wrap32", 0}) || (!op && !counts_in(w, eq_ + 1, e))) continue;
    for (int q = 0; q < 1; q++) {
      long k = op == '*' && sign(w, eq_ + 1, '0') && eq_ + 2 == e ? strtol(word_at(w, eq_ + 1), 0, 0) : 0;
      if (!deep[n] && !(k >= 17 && k % 2) && !(!op && !made && hashes(w, i, is, e))) break;
      bool clear = true;
      for (int t = 0; wide_[t]; t++) if (anywhere(w, eq_ + 1, e, wide_[t]) || has_type(w, eq_ + 1, e, wide_[t])) clear = false;
      for (int m = eq_ + 1; m < e; m++) if (sign(w, m, '"') || (sign(w, m, '0') && strpbrk(word_at(w, m), "LlUu."))) clear = false;
      if (op && !(plain_path(w, i, is) || sign(w, is - 1, ']'))) clear = false;
      char *now = going_round(w, eq_ + 1, e, &clear);
      if (!clear) break;
      cut_words(w, is, e, op ? eq_ + 2 == e ? fmt("=Bits32.Wrap32(%s%c%s)", part(w, i, is), op, now) : fmt("=Bits32.Wrap32(%s%c(%s))", part(w, i, is), op, now) : fmt("=Bits32.Wrap32(%s)", now));
      done = true;
      i = e;
    }
  }
  if (!done) return any ? with_habits(w->s) : 0;
  char *text = with_habits(w->s);
  return strstr(w->s, "rap32(int") ? text : fmt("%s\nstatic class Bits32{public static int Wrap32(int n){int low=n%%4294967296;if(low<0)low+=4294967296;return low>2147483647?low-4294967296:low;}}\n", text);
}
static int first_of(Words *w, int i) { while (sign(w, i - 1, '.') && sign(w, i - 2, 'a')) i -= 2; return i; } /* the a of a.b.c */
static char *no_char_ints(Words *w) { /* int code;code='\'';  k=z>5?'q':3; */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (sign(w, i, '=') && sign(w, i - 1, 'a') && sign(w, i + 1, 'a') && !sign(w, i + 2, 'a')) { /* int code;code=t[1];  code=c; */
      int z = path_end(w, i + 1), a = first_of(w, i - 1);
      bool at = sign(w, z + 1, '['), it = (!sign(w, a - 1, 'a') || same_word(w, a - 1, "else")) && !sign(w, a - 1, '.') && sign(w, at ? closing(w, z + 1, w->n) + 1 : z + 1, ';');
      if (it && !in_words(w, i + 1, (const char *const[]){"null", "true", "false", "this", 0}) && has_type(w, a, i, "int") && !has_type(w, a, i, "char") && !has_type(w, a, i, "string") && has_type(w, i + 1, z + 1, at ? "string" : "char") && !(at && guess(w, i + 1, z + 1) && strncmp(guess(w, i + 1, z + 1), "string", 6)) && !(at && guess(w, i + 1, z + 1) && strchr(guess(w, i + 1, z + 1), 91))) cut_words(w, i + 1, i + 1, "(int)");
      continue;
    }
    if (!sign(w, i, '\'')) continue;
    bool alone = sign(w, i - 1, '=') && sign(w, i + 1, ';') && strchr("a]", w->w[i - 2].k);
    bool one = sign(w, i - 1, '?') && sign(w, i + 1, ':') && sign(w, i + 2, '0') && strchr(";),", w->w[i + 3].k), other = sign(w, i - 1, ':') && sign(w, i - 2, '0') && sign(w, i - 3, '?') && strchr(";),", w->w[i + 1].k);
    if (alone) { int a = i - 2; if (sign(w, a, ']')) a = value_start(w, i - 1); else a = first_of(w, a); alone = (!sign(w, a - 1, 'a') || same_word(w, a - 1, "else")) && has_type(w, a, i - 1, "int") && !has_type(w, a, i - 1, "char"); }
    if (alone || one || other) cut_words(w, i, i + 1, fmt("(int)%s", word_at(w, i)));
  }
  return nhabits ? with_habits(w->s) : 0;
}
