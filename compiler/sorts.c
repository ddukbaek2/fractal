static char *guess(Words *w, int a, int b);
static char *each_of(char *t);
/* xs.Sort((a,b)=>Compare(a[by],b[by])): what decides is no list of keys and no order of a struct: a function that sorts, and the lambda goes to it */
static char *listed_with(Words *w, const char *name, bool *array) { /* the T of the List<T> or T[] with that name, 0: there are several, or none */
  char *T = 0;
  for (int k = 0; k + 3 < w->n; k++) {
    if (same_word(w, k, name) && !of_it(w, k) && sign(w, k + 1, '=') && same_word(w, k + 2, "new") && sign(w, k + 3, 'a') && sign(w, k + 4, '[')) { char *now = word_at(w, k + 3); if (T && !eq(T, now)) return 0; T = now; *array = true; continue; }
    if (!in_words(w, k, (const char *const[]){"List", "IList", 0}) || !sign(w, k + 1, '<')) {
      if (sign(w, k, 'a') && sign(w, k + 1, '[') && sign(w, k + 2, ']') && same_word(w, k + 3, name)) { char *now = word_at(w, k); if (T && !eq(T, now)) return 0; T = now; *array = true; }
      continue;
    }
    int e = type_end(w, k, w->n), z = angle_end(w, k);
    if (e <= k || z <= k) continue;
    bool it = z == e && same_word(w, e, name) && !sign(w, e + 1, '(');
    if (!it && same_word(w, k - 1, "new") && sign(w, k - 2, '=') && same_word(w, k - 3, name) && !of_it(w, k - 3)) it = true;
    if (!it) continue;
    char *now = part(w, k + 2, z - 1);
    if (T && (!eq(T, now) || *array)) return 0;
    T = now;
  }
  return T;
}
static char *sorted_by_two(Words *w) {
  if (!strstr(w->s, "class ")) return 0;
  for (int i = 1; i + 4 < w->n; i++) {
    bool all = same_word(w, i, "Array") && sign(w, i + 1, '.') && same_word(w, i + 2, "Sort") && sign(w, i + 3, '(') && !of_it(w, i), array = false;
    if (!all && !(same_word(w, i, "Sort") && of_it(w, i) && sign(w, i + 1, '(') && !sign(w, i + 2, ')') && !same_word(w, i - 2, "Array"))) continue;
    int o = all ? i + 3 : i + 1, c = closing(w, o, w->n), s = all ? i : path_start(w, i - 1), from = all ? next_comma(w, o + 1, c) + 1 : o + 1;
    if (c >= w->n || from >= c || next_comma(w, from, c) != c || !sign(w, c + 1, ';') || !(strchr("{};)", w->w[s - 1].k) || same_word(w, s - 1, "else"))) continue;
    char *list = all ? part(w, o + 1, from - 1) : part(w, s, i - 1), *a = 0, *b = 0, *T;
    int last = all ? from - 2 : i - 2;
    if (!sign(w, last, 'a')) continue;
    char *said = all ? guess(w, o + 1, from - 1) : guess(w, s, i - 1);
    if (said && each_of(said)) { T = each_of(said); array = said[strlen(said) - 1] == ']'; }
    else if (!(T = listed_with(w, word_at(w, last), &array))) continue;
    if (sign(w, from, '(') && closing(w, from, c) == from + 4 && pair(w, from + 5, "=>")) { a = word_at(w, from + 1); b = word_at(w, from + 3); char *keys[6]; if (!array && keys_of_two(w, a, b, from + 7, c, keys, 0) > 0) continue; }
    else if (sign(w, from, '(') || !sign(w, from, 'a') || path_end(w, from) != c - 1 || !anywhere(w, 0, w->n, fmt("%s", word_at(w, c - 1)))) continue;
    if (!a && (in_words(w, from, (const char *const[]){"StringComparer", "Comparer", 0}) || anywhere(w, 0, w->n, "IComparer"))) continue;
    char *name = free_name(w, "Orders"), *kind = array ? fmt("%s[]", T) : fmt("List<%s>", T), *n = array ? "Length" : "Count";
    nhabits = 0;
    cut_words(w, s, c + 1, fmt("%s.In%s(%s,%s)", name, name, list, part(w, from, c)));
    return fmt("%s\nstatic class %s{public static void In%s(%s xs,Comparison<%s> by){%s other=%s;for(int w=1;w<xs.%s;w*=2){for(int lo=0;lo<xs.%s;lo+=2*w){int i=lo;int m=Math.Min(lo+w,xs.%s);int j=m;int e=Math.Min(lo+2*w,xs.%s);for(int k=lo;k<e;k++){bool left=j>=e;if(!left&&i<m){left=by(xs[i],xs[j])<=0;}if(left){other[k]=xs[i];i++;}else{other[k]=xs[j];j++;}}}for(int k=0;k<xs.%s;k++){xs[k]=other[k];}}}}\n",
      with_habits(w->s), name, name, kind, T, kind, array ? fmt("new %s[xs.Length]", T) : fmt("new List<%s>(xs)", T), n, n, n, n, n);
  }
  return 0;
}
