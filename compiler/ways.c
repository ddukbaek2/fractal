/* single calls of the library of C# that have no counterpart here, said with others that have one */
static int path_start(Words *w, int dot) { /* where a.b[0].c(1) in front of the . at dot begins */
  int b = dot;
  while (b > 0) {
    if (strchr(")]", w->w[b - 1].k)) { int d = 0; for (b--; b > 0; b--) { if (strchr(")]", w->w[b].k)) d++; if (strchr("([", w->w[b].k) && --d == 0) break; } continue; }
    if (!strchr("a.\"", w->w[b - 1].k) || in_words(w, b - 1, (const char *const[]){"return", "in", "if", "while", "else", "new", "case", "await", "throw", "is", "and", "or", "not", 0})) break;
    if (b < dot && !sign(w, b, '.') && !sign(w, b - 1, '.') && !strchr("([", w->w[b].k)) break;
    b--;
  }
  return b;
}
static char *one_separator(Words *w, int o, int *behind) { /* Split(',',';')  Split(new[]{' ','\t'},...)  Split((char[])null,...): .Replace(";",",") and so on. 0: it is one already, or not clear */
  int c = closing(w, o, w->n), a = o + 1, z = c, n = 0;
  char *one[12];
  if (c >= w->n) return 0;
  if (same_word(w, a, "null") || (sign(w, a, '(') && same_word(w, closing(w, a, c) + 1, "null")) || (same_word(w, a, "new") && same_word(w, a + 1, "char") && sign(w, a + 2, '[') && same_word(w, a + 3, "0"))) {
    z = next_comma(w, a, c);
    for (n = 0; n < 4; n++) one[n] = (char *[]){"' '", "'\\t'", "'\\n'", "'\\r'"}[n];
  } else {
    if (same_word(w, a, "new")) { int b = a; while (b < c && !sign(w, b, '{')) b++; if (b >= c) return 0; a = b + 1; z = closing(w, b, c); }
    for (int k = a; k < z; k += 2) { if (!sign(w, k, '\'') || n == 12) { if (z == c && n && same_word(w, k, "StringSplitOptions")) { z = k - 1; break; } return 0; } one[n++] = word_at(w, k); if (k + 1 < z && !sign(w, k + 1, ',')) return 0; }
    if (sign(w, z, '}')) z++;
  }
  if (n < 2) return 0;
  Buf b = {0};
  put(&b, "");
  for (int k = 1; k < n; k++) put(&b, fmt("Replace(%s,%s).", one[k], one[0]));
  put(&b, fmt("Split(%s", one[0]));
  *behind = z;
  return b.p;
}
static bool only_ways(Words *w, const char *name, const char *const *ways) { /* is it used only in these ways? */
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, name) && !sign(w, i - 1, '.') && sign(w, i + 1, '.') && !in_words(w, i + 2, ways)) return false;
  return true;
}
static char *other_ways(Words *w) {
  nhabits = 0;
  static const char *const listed[] = {"AddLast", "AddFirst", "RemoveFirst", "RemoveLast", "First", "Last", "Count", "Contains", "Clear", "Select", "Where", "ToList", "ToArray", "Any", "Sum", "Max", "Min", 0};
  if (anywhere(w, 0, w->n, "LinkedList") && !anywhere(w, 0, w->n, "LinkedListNode")) { /* LinkedList<int> that is only used at its ends: a List */
    bool all = true;
    char *names[16];
    int n = 0;
    for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "LinkedList") && sign(w, i + 1, '<')) {
      int e = type_end(w, i, w->n), s = header_start(w, i);
      char *it = sign(w, e, 'a') ? word_at(w, e) : 0;
      for (int k = s; !it && k < i; k++) if (sign(w, k, 'a') && sign(w, k + 1, '=')) it = word_at(w, k);
      if (!it || n == 16) { all = false; break; }
      names[n++] = it;
      all &= only_ways(w, it, listed);
    }
    for (int i = 0; i + 4 < w->n && all; i++) {
      if (same_word(w, i, "LinkedList")) { cut_words(w, i, i + 1, "List"); continue; }
      bool mine = false;
      for (int q = 0; q < n; q++) mine |= same_word(w, i, names[q]) && sign(w, i + 1, '.');
      if (!mine) continue;
      if (same_word(w, i + 2, "AddLast")) cut_words(w, i + 2, i + 3, "Add");
      if (same_word(w, i + 2, "AddFirst")) cut_words(w, i + 2, i + 4, "Insert(0,");
      if (same_word(w, i + 2, "RemoveFirst")) cut_words(w, i + 2, i + 5, "RemoveAt(0)");
      if (same_word(w, i + 2, "RemoveLast")) cut_words(w, i + 2, i + 5, fmt("RemoveAt(%s.Count-1)", word_at(w, i)));
      if ((same_word(w, i + 2, "First") || same_word(w, i + 2, "Last")) && sign(w, i + 3, '.') && same_word(w, i + 4, "Value")) cut_words(w, i + 1, i + 5, same_word(w, i + 2, "First") ? "[0]" : "[^1]");
    }
    if (nhabits) return with_habits(w->s);
  }
  for (int i = 1; i + 2 < w->n; i++) {
    bool begins = strchr("{};)", w->w[i - 1].k) || same_word(w, i - 1, "else");
    if (same_word(w, i, "using") && same_word(w, i + 1, "var") && sign(w, i + 2, 'a') && sign(w, i + 3, '=') && 0) continue;
    if (same_word(w, i, "is") && (same_word(w, i + 1, "true") || same_word(w, i + 1, "false"))) { cut_words(w, i, i + 1, "=="); continue; }
    if (sign(w, i, '(') && same_word(w, i + 1, "char") && sign(w, i + 2, ')') && sign(w, i + 3, '0') && !sign(w, i - 1, 'a')) { int n = atoi(word_at(w, i + 3)); if (n > 31 && n < 127 && n != '\'' && n != '\\') cut_words(w, i, i + 4, fmt("'%c'", n)); continue; }
    if (same_word(w, i, "Encoding") && sign(w, i + 1, '.') && (same_word(w, i + 2, "UTF8") || same_word(w, i + 2, "ASCII")) && sign(w, i + 3, '.') && same_word(w, i + 4, "GetByteCount") && sign(w, i + 5, '(')) { int c = closing(w, i + 5, w->n), b = i; if (sign(w, i - 1, '.')) b = path_start(w, i); cut_words(w, b, c + 1, fmt("(%s).Length", part(w, i + 6, c))); i = c; continue; }
    if (same_word(w, i, "Array") && sign(w, i + 1, '.') && same_word(w, i + 2, "Copy") && sign(w, i + 3, '(') && begins) { /* Array.Copy(a,b,n)  Array.Copy(a,i,b,j,n) */
      int c = closing(w, i + 3, w->n), n = 0, at[7];
      for (int k = i + 4; k < c && n < 6; k = next_comma(w, k, c) + 1) at[n++] = k;
      at[n] = c + 1;
      if ((n != 3 && n != 5) || !sign(w, c + 1, ';')) continue;
      char *a[5], *k = free_name(w, "copied");
      for (int q = 0; q < n; q++) a[q] = part(w, at[q], at[q + 1] - 1);
      if (n == 3 ? eq(a[0], a[1]) : eq(a[0], a[2])) continue;
      cut_words(w, i, c + 2, n == 3 ? fmt("for(int %s=0;%s<%s;%s++){%s[%s]=%s[%s];}", k, k, a[2], k, a[1], k, a[0], k) : fmt("for(int %s=0;%s<%s;%s++){%s[(%s)+%s]=%s[(%s)+%s];}", k, k, a[4], k, a[2], a[3], k, a[0], a[1], k));
      i = c;
      continue;
    }
    if (same_word(w, i, "int") && sign(w, i + 1, '.') && same_word(w, i + 2, "TryParse") && sign(w, i + 3, '(')) { /* x=int.TryParse(s,out int n)?n:-1; */
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), s = header_start(w, i);
      if (!sign(w, c + 1, '?') || !same_word(w, m + 1, "out") || !(same_word(w, m + 2, "int") || same_word(w, m + 2, "var")) || !sign(w, m + 3, 'a') || m + 4 != c || !same_word(w, c + 2, word_at(w, m + 3)) || !sign(w, c + 3, ':')) continue;
      int e = c + 4;
      if (sign(w, e, '-')) e++;
      if (!(sign(w, e, '0') || sign(w, e, 'a')) || !strchr(";),", w->w[e + 1].k) || !plain_before(w, s, i) || bare_place(w, s) || ends_label(w, s - 1)) continue;
      char *it = word_at(w, m + 3);
      cut_words(w, s, s, fmt("if(!int.TryParse(%s,out int %s)){%s=%s;}", part(w, i + 4, m), it, it, part(w, c + 4, e + 1)));
      cut_words(w, i, e + 1, it);
      return with_habits(w->s);
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, w->n), z = 0;
    if (c >= w->n) continue;
    if (same_word(w, i + 1, "Split")) { char *now = one_separator(w, i + 2, &z); if (now) { cut_words(w, i + 1, z, now); i = z; } continue; }
    if (same_word(w, i + 1, "Union") && next_comma(w, i + 3, c) == c) { cut_words(w, i + 1, i + 2, "Concat"); cut_words(w, c + 1, c + 1, ".Distinct()"); continue; }
    if ((same_word(w, i + 1, "Except") || same_word(w, i + 1, "Intersect")) && sign(w, i + 3, 'a') && path_end(w, i + 3) == c - 1) { char *x = free_name(w, "other"); cut_words(w, i + 1, c + 1, fmt("Where(%s=>%s%s.Contains(%s)).Distinct()", x, same_word(w, i + 1, "Except") ? "!" : "", part(w, i + 3, c), x)); i = c; continue; }
    int b = path_start(w, i);
    if (!sign(w, c + 1, ';') || !(b > 0 && (strchr("{};)", w->w[b - 1].k) || same_word(w, b - 1, "else")))) continue;
    if (same_word(w, i + 1, "TryAdd") && (z = next_comma(w, i + 3, c)) < c) { char *m = part(w, b, i), *k = part(w, i + 3, z); cut_words(w, b, c + 2, fmt(bare_place(w, b) ? "{if(!%s.ContainsKey(%s)){%s[%s]=%s;}}" : "if(!%s.ContainsKey(%s)){%s[%s]=%s;}", m, k, m, k, part(w, z + 1, c))); i = c; continue; }
    if ((same_word(w, i + 1, "UnionWith") || same_word(w, i + 1, "ExceptWith")) && !eq(part(w, b, i), part(w, i + 3, c))) { char *x = free_name(w, "one"); cut_words(w, b, c + 2, fmt("foreach(var %s in %s){%s.%s(%s);}", x, part(w, i + 3, c), part(w, b, i), same_word(w, i + 1, "UnionWith") ? "Add" : "Remove", x)); i = c; continue; }
  }
  return nhabits ? with_habits(w->s) : 0;
}
