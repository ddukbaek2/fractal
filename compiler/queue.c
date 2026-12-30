/* PriorityQueue<Cell,int> of C#: a class of the program, that gives them back in the same order as there, also those that are equal (it is a heap with four below each) */
static char *earlier(Words *w, const char *type, const char *a, const char *b) { /* is a before b? 0: no such order */
  if (eq(type, "int") || eq(type, "long") || eq(type, "double") || eq(type, "char") || eq(type, "byte")) return fmt("%s<%s", a, b);
  for (int i = 0; i + 3 < w->n; i++) { /* record Pair(int A,int B); one after the other */
    if (!same_word(w, i, "record") || !same_word(w, i + 1, type) || !sign(w, i + 2, '(')) continue;
    char *all = 0;
    int c = closing(w, i + 2, w->n), n = 0, at[9];
    for (int k = i + 3; k < c; k = next_comma(w, k, c) + 1) { if (n == 8) return 0; at[n++] = k; }
    for (int q = n - 1; q >= 0; q--) {
      int e = type_end(w, at[q], c);
      if (e <= at[q] || e + 1 > c) return 0;
      char *f = word_at(w, e), *x = fmt("%s.%s", a, f), *y = fmt("%s.%s", b, f), *one = earlier(w, part(w, at[q], e), x, y);
      if (!one || eq(part(w, at[q], e), "string") || !strcmp(a, x)) return 0;
      all = all ? fmt("(%s||(%s==%s&&%s))", one, x, y, all) : one;
    }
    return all;
  }
  return 0;
}
static const char *zero_text(const char *type) { Words w = words_of(fmt("%s", type)); const char *z = zero_of(&w, 0, w.n); return z ? z : eq(type, "char") ? "'\\0'" : "null"; }
static bool none_said_(Words *w, int i) { for (int k = 1; k < w->n; k++) if (same_word(w, k - 1, "enum") && same_word(w, k, word_at(w, i))) return true; return false; } /* an enum of the program */
static char *filled_all(Words *w) { /* Array.Fill(d,9);  default(int)  long b=default; */
  nhabits = 0;
  for (int i = 1; i + 3 < w->n; i++) {
    if (same_word(w, i, "Array") && sign(w, i + 1, '.') && same_word(w, i + 2, "Fill") && sign(w, i + 3, '(') && !of_it(w, i)) {
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c);
      bool plain = m < c && next_comma(w, m + 1, c) == c && sign(w, c + 1, ';');
      int from_ = m < c ? next_comma(w, m + 1, c) : c, many = from_ < c ? next_comma(w, from_ + 1, c) : c;
      bool part_ = many < c && next_comma(w, many + 1, c) == c && sign(w, c + 1, ';'); /* Array.Fill(d,9,from,count); */
      for (int k = i + 4; k < c && (plain || part_); k++) if (sign(w, k, '(') || sign(w, k, '{') || same_word(w, k, "new")) plain = part_ = false;
      if (part_) {
        char *it = free_name(w, "fill"), *F = part(w, from_ + 1, many);
        cut_words(w, i, c + 2, fmt("for(int %s=%s;%s<%s+%s;%s++){%s[%s]=%s;}", it, F, it, F, part(w, many + 1, c), it, part(w, i + 4, m), it, part(w, m + 1, from_)));
        i = c;
        continue;
      }
      if (!plain) continue;
      char *it = free_name(w, "fill"), *of = part(w, i + 4, m);
      cut_words(w, i, c + 2, fmt("for(int %s=0;%s<%s.Length;%s++){%s[%s]=%s;}", it, it, of, it, of, it, part(w, m + 1, c)));
      i = c;
      continue;
    }
    if (!same_word(w, i, "default")) continue;
    if (sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n);
      if (none_said_(w, i + 2)) continue;
      if (type_end(w, i + 2, c) == c) cut_words(w, i, c + 1, fmt("%s", zero_text(part(w, i + 2, c))));
    } else if (sign(w, i + 1, ';') && sign(w, i - 1, '=') && sign(w, i - 2, 'a')) {
      int s = header_start(w, i), e = type_end(w, s, w->n);
      if (e == i - 2 && e > s) cut_words(w, i, i + 1, fmt("%s", zero_text(part(w, s, e))));
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *no_queue(Words *w) {
  for (int i = 0; i + 4 < w->n; i++) {
    if (!same_word(w, i, "PriorityQueue") || !sign(w, i + 1, '<')) continue;
    int z = whole_type(w, i, w->n) - 1, m = comma_between(w, i + 2, z);
    if (z <= i + 1 || !sign(w, z, '>') || m >= z) return 0;
    char *T = part(w, i + 2, m), *P = part(w, m + 1, z), *all = part(w, i, z + 1), *before = earlier(w, P, "key", "keys[up]"), *less = earlier(w, P, "keys[child]", "keys[least]"), *stop = earlier(w, P, "keys[least]", "key"), *name = 0;
    while (*P == ' ') P++;
    before = earlier(w, P, "key", "keys[up]"); less = earlier(w, P, "keys[child]", "keys[least]"); stop = earlier(w, P, "keys[least]", "key");
    if (!before || !less || !stop) return 0;
    for (int q = 1; !name; q++) { char *it = q > 1 ? fmt("LeastFirst%d", q) : "LeastFirst"; if (!anywhere(w, 0, w->n, it)) name = it; }
    nhabits = 0;
    for (int k = 0; k + 4 < w->n; k++) {
      if (!same_word(w, k, "PriorityQueue")) continue;
      int e = whole_type(w, k, w->n);
      if (e <= k + 1 || !eq(close_up(part(w, k, e)), close_up(fmt("%s", all)))) continue;
      if (sign(w, e, '(') && !sign(w, e + 1, ')')) return 0; /* with an order of its own, or filled */
      cut_words(w, k, e, fmt("%s%s", name, sign(w, e, 'a') ? " " : ""));
      if (same_word(w, k - 1, "new") && 0) return 0;
    }
    for (int k = 0; k + 3 < w->n; k++) if (sign(w, k, '.') && in_words(w, k + 1, (const char *const[]){"EnqueueDequeue", "EnqueueRange", "UnorderedItems", 0})) return 0;
    int top = 0;
    for (int k = 0; k < w->n; k++) if (sign(w, k, '{')) { top = header_start(w, k); break; }
    Buf b = {0};
    put(&b, fmt("class %s\n{\n    List<%s> items=new List<%s>();List<%s> keys=new List<%s>();\n    public int Count=>items.Count;\n", name, T, T, P, P));
    put(&b, fmt("    public void Enqueue(%s item,%s key)\n    {\n        int at=items.Count;items.Add(item);keys.Add(key);\n        while(at>0){int up=(at-1)/4;if(!(%s)){break;}items[at]=items[up];keys[at]=keys[up];at=up;}\n        items[at]=item;keys[at]=key;\n    }\n", T, P, before));
    put(&b, fmt("    public %s Dequeue()\n    {\n        %s first=items[0];int last=items.Count-1;%s item=items[last];%s key=keys[last];items.RemoveAt(last);keys.RemoveAt(last);int at=0;\n        if(last==0){return first;}\n", T, T, T, P));
    put(&b, fmt("        while(at*4+1<last)\n        {\n            int least=at*4+1;int child=least+1;int end=Math.Min(least+4,last);\n            while(child<end){if(%s){least=child;}child++;}\n            if(!(%s)){break;}\n            items[at]=items[least];keys[at]=keys[least];at=least;\n        }\n        items[at]=item;keys[at]=key;return first;\n    }\n", less, stop));
    put(&b, fmt("    public %s Peek(){return items[0];}\n    public void Clear(){items.Clear();keys.Clear();}\n", T));
    for (int q = 0; q < 2; q++) {
      bool used = false;
      for (int k = 0; k + 1 < w->n; k++) used |= sign(w, k, '.') && same_word(w, k + 1, q ? "TryPeek" : "TryDequeue");
      if (used) put(&b, fmt("    public bool %s(out %s item,out %s key){item=%s;key=%s;if(items.Count==0){return false;}key=keys[0];item=%s;return true;}\n", q ? "TryPeek" : "TryDequeue", T, P, zero_text(T), zero_text(P), q ? "items[0]" : "Dequeue()"));
    }
    put(&b, "}\n");
    cut_words(w, top, top, b.p);
    return with_habits(w->s);
  }
  return 0;
}
static char *records_kept(Words *w) { /* static readonly Cell[] Dirs={new Cell(0,1),...}; without the new */
  nhabits = 0;
  for (int i = 0; i + 3 < w->n; i++) {
    if (!same_word(w, i, "static") || !same_word(w, i + 1, "readonly")) continue;
    int s = i + 2;
    while (s < w->n && !strchr("=;({", w->w[s].k)) s++;
    if (!sign(w, s, '=')) continue;
    int e = find_sign(w, s, w->n, ';');
    bool all = !same_word(w, s + 1, "new") || sign(w, type_end(w, s + 2, e), '[') || sign(w, s + 2, '[') || sign(w, type_end(w, s + 2, e), '{');
    if (!all) continue;
    for (int k = s + 1; k < e; k++) {
      if (!same_word(w, k, "new") || !sign(w, k + 1, 'a') || !sign(w, k + 2, '(')) continue;
      for (int m = 0; m + 2 < w->n; m++) if (same_word(w, m, "record") && same_word(w, m + 1, word_at(w, k + 1)) && sign(w, m + 2, '(')) { cut_words(w, k, k + 1, ""); break; }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
