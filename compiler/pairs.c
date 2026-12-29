/* what other languages do with the pairs of a map: counts.OrderByDescending(kv=>kv.Value).Take(3), sorted(m.items(),key=lambda kv:kv[1]), xs.GroupBy(x=>x.kind).
   A Map gives its keys here, so kv.Key is the key itself and kv.Value is m.get(key). Whatever is not completely clear stays as it is, and the check says what to write */
static const char *const chain_[] = {"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", "ToList", "ToArray", "Reverse", "filter", "toSorted", "sort", 0}; /* these give pairs again */
static const char *const one_of_[] = {"First", "FirstOrDefault", "Last", "MaxBy", "MinBy", "Single", 0}; /* these give one pair */
static const char *const ends_chain_[] = {"Select", "Sum", "Count", "Any", "All", "Max", "Min", "Average", "map", "some", "every", "SelectMany", "forEach", "ForEach", 0};
static const char *const changes_map_[] = {"Add", "Remove", "Clear", "TryAdd", "put", "remove", "delete", "clear", "set", "pop", 0};
static char *as_key(const char *code, const char *x, const char *of) { /* kv.Key: kv. kv.Value: of.get(kv). 0: kv is used for something else too */
  char *new_ = named_anew(named_anew(code, fmt("%s.Key", x), "\1"), fmt("%s.Value", x), "\2");
  if (strcmp(named_anew(new_, x, "\3"), new_)) return 0;
  Buf b = {0};
  put(&b, "");
  for (char *p = new_; *p; p++) { if (*p == 1) put(&b, x); else if (*p == 2) put(&b, fmt("%s.get(%s)", of, x)); else put_n(&b, p, 1); }
  return b.p;
}
static char *as_group(const char *code, const char *x) { /* g.Count(): g.Value.Count(). g.Key stays */
  Words w = words_of(fmt("%s", code)); /* g is null, g!=null: there is no key */
  Buf now = {0};
  int upto = 0;
  put(&now, "");
  for (int i = 0; i + 2 < w.n; i++) if (same_word(&w, i, x) && !of_it(&w, i)) {
    bool is = same_word(&w, i + 1, "is"), not_ = (is && same_word(&w, i + 2, "not")) || pair(&w, i + 1, "!=");
    int e = i + 2 + (is ? not_ : 1);
    if (!(is || not_ || pair(&w, i + 1, "==")) || e >= w.n || !same_word(&w, e, "null")) continue;
    put(&now, slice(w.s, upto, w.w[i].from));
    put(&now, fmt("%s.Key%s=null", x, not_ ? "!" : "="));
    upto = w.w[e].to;
  }
  put(&now, w.s + upto);
  code = now.p;
  char *new_ = named_anew(named_anew(code, fmt("%s.Key", x), "\1"), x, fmt("%s.Value", x));
  Buf b = {0};
  put(&b, "");
  for (char *p = new_; *p; p++) if (*p == 1) put(&b, fmt("%s.Key", x)); else put_n(&b, p, 1);
  return b.p;
}
static char *with_places(const char *code, const char *x) { return named_anew(named_anew(code, fmt("%s[0]", x), fmt("%s.Key", x)), fmt("%s[1]", x), fmt("%s.Value", x)); } /* kv[1] */
static bool map_changes(const char *code, const char *of) { /* is something put into the map or taken out of it? */
  Words w = words_of(fmt("%s", code));
  Words o = words_of(fmt("%s", of));
  for (int i = 0; i + o.n < w.n; i++) {
    bool here = !of_it(&w, i);
    for (int k = 0; k < o.n && here; k++) here = same_word(&w, i + k, word_at(&o, k));
    if (!here) continue;
    int e = i + o.n;
    if (sign(&w, e, '=') && !pair(&w, e, "==")) return true;
    if (sign(&w, e, '.') && in_words(&w, e + 1, changes_map_)) return true;
    if (sign(&w, e, '[')) { int c = closing(&w, e, w.n) + 1; if (c < w.n && ((sign(&w, c, '=') && !pair(&w, c, "==")) || pair(&w, c, "++") || pair(&w, c, "--") || (strchr("+-*/", w.w[c].k) && sign(&w, c + 1, '=')))) return true; }
  }
  return false;
}
/* the rest of the function, where name holds pairs of the map now. group: as_group. 0: it does something else with them */
static char *uses_of_pairs(const char *code, const char *name, const char *of, bool one, bool group) {
  if (one) return group ? as_group(code, name) : map_changes(code, of) ? 0 : as_key(code, name, of);
  Words w = words_of(fmt("%s", code));
  Buf b = {0};
  put(&b, "");
  int done = 0;
  for (int i = 0; i < w.n; i++) {
    if (sign(&w, i, '"') && w.s[w.w[i].from] == '$' && word_in(&w, i, i + 1, name)) { if (strstr(word_at(&w, i), "Key") || strstr(word_at(&w, i), "Value")) return 0; continue; }
    if (!same_word(&w, i, name) || sign(&w, i - 1, '.')) continue;
    int o = i, v, c, stop;
    while (o > 0 && !sign(&w, o, '(')) o--;
    if (same_word(&w, i - 1, "in") && sign(&w, i - 2, 'a') && sign(&w, i + 1, ')') && (same_word(&w, o - 1, "for") || same_word(&w, o - 1, "foreach"))) { /* for(kv in name){...} */
      v = i - 2, c = i + 2;
      stop = sign(&w, c, '{') ? closing(&w, c, w.n) + 1 : find_sign(&w, c, w.n, ';') + 1;
      if (stop > w.n) return 0;
      char *body = part(&w, c, stop), *x = word_at(&w, v), *new_ = group ? as_group(body, x) : map_changes(body, of) ? 0 : as_key(body, x, of);
      if (!new_) return 0;
      put(&b, slice(w.s, done, w.w[c].from));
      put(&b, new_);
      done = w.w[stop - 1].to;
      i = stop - 1;
      continue;
    }
    if (sign(&w, i + 1, '.') && in_words(&w, i + 2, (const char *const[]){"Count", "Length", "length", "Any", 0})) continue;
    if (sign(&w, i + 1, '.') && in_words(&w, i + 2, one_of_) && sign(&w, i + 3, '(') && sign(&w, i + 4, ')') && sign(&w, i + 5, '.') && (same_word(&w, i + 6, "Key") || same_word(&w, i + 6, "Value"))) { /* name.First().Key */
      if (group) { if (same_word(&w, i + 6, "Key")) { i += 6; continue; } return 0; }
      put(&b, slice(w.s, done, w.w[i].from));
      put(&b, same_word(&w, i + 6, "Key") ? part(&w, i, i + 5) : fmt("%s.get(%s)", of, part(&w, i, i + 5)));
      done = w.w[i + 6].to;
      i += 6;
      continue;
    }
    if (sign(&w, i + 1, '[')) { /* name[0].Key */
      int e = closing(&w, i + 1, w.n);
      if (e + 2 >= w.n || !sign(&w, e + 1, '.')) return 0;
      if (group) { if (same_word(&w, e + 2, "Key")) continue; put(&b, slice(w.s, done, w.w[e].to)); put(&b, ".Value"); done = w.w[e].to; continue; }
      if (!same_word(&w, e + 2, "Key") && !same_word(&w, e + 2, "Value")) return 0;
      put(&b, slice(w.s, done, w.w[i].from));
      put(&b, same_word(&w, e + 2, "Key") ? part(&w, i, e + 1) : fmt("%s.get(%s)", of, part(&w, i, e + 1)));
      done = w.w[e + 2].to;
      i = e + 2;
      continue;
    }
    return 0;
  }
  put(&b, w.s + done);
  return b.p;
}
static bool says_map(Words *w, char *call) { /* book.ByCustomer or book.ByCustomer(): the function of that name says that it gives a map */
  char *o = strchr(call, '('), *name = o ? slice(call, 0, (int)(o - call)) : call;
  if (strrchr(name, '.')) name = strrchr(name, '.') + 1;
  static const char *const maps[] = {"Map", "Dictionary", "SortedDictionary", "IDictionary", "IReadOnlyDictionary", "ILookup", 0};
  int yes = 0;
  for (int f = text_in && text_in != w ? -2 : -1; f < nfiles; f++) {
    Words x = f < -1 ? *text_in : f < 0 ? *w : words_of(fmt("%s", files[f]->text));
    for (int q = 1; q + 1 < x.n; q++) {
      if (!sign(&x, q, 'a') || !sign(&x, q + 1, '(') || !strchr("a>]?", x.w[q - 1].k) || pair(&x, q - 2, "=>") || in_words(&x, q - 1, (const char *const[]){"return", "in", "else", "new", 0}) || !eq(small_name(word_at(&x, q)), small_name(name))) continue;
      int o = q - 1, d = 0;
      if (!sign(&x, o, '>')) return false; /* another one of that name gives something else */
      for (; o > 0; o--) { if (sign(&x, o, '>')) d++; if (sign(&x, o, '<') && --d == 0) break; }
      if (!in_words(&x, o - 1, maps)) return false;
      yes++;
    }
  }
  return yes > 0;
}
static bool given_map(Words *w, const char *of) { /* map=book.ByCustomer(); */
  for (Words *x = w; x; x = x == w && text_in != w ? text_in : 0) for (int i = 1; i + 3 < x->n; i++) {
    if (!same_word(x, i, of) || of_it(x, i) || !sign(x, i + 1, '=') || !sign(x, i + 2, 'a')) continue;
    int o = i + 2;
    while (sign(x, o, 'a') && sign(x, o + 1, '.')) o += 2;
    if (sign(x, o, 'a') && sign(x, o + 1, '(') && sign(x, closing(x, o + 1, x->n) + 1, ';')) return says_map(w, part(x, i + 2, o + 1));
  }
  return false;
}
static bool made_first(Words *w, int from, int a, int dot) { /* graph.Distances(1).OrderBy(kv=>kv.Key): map=graph.Distances(1); comes before it */
  int c = dot + 2 < w->n ? closing(w, dot + 2, w->n) : w->n, x, y, body, o = a;
  if (c >= w->n || !one_value(w, dot + 2, c, &x, &y, &body) || y) return false;
  char *uses = part(w, body, c), *v = word_at(w, x);
  if (!strstr(uses, fmt("%s.Key", v)) && !strstr(uses, fmt("%s.Value", v))) return false;
  while (o < dot && !sign(w, o, '(')) o++;
  if (o == a || closing(w, o, dot + 1) != dot - 1 || !plain_path(w, a, o) || !own_function(w, word_at(w, o - 1))) return false;
  if (!says_map(w, part(w, a, o)) && (own_field(w, "Key") || own_field(w, "Value"))) return false;
  if (statement_before(w, from, a) < 0) return false;
  char *name = free_name(w, "map");
  Habit before = {before_at, before_at, fmt("%s=%s;", name, part(w, a, dot))};
  ADD(habits_, nhabits, before);
  cut_words(w, a, dot, name);
  return true;
}
static bool map_pairs(Words *w, int from, int end) {
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, map_pairs)) return true;
    int a, dot, seen = 0;
    char *of = 0;
    bool python = false, places = false, group = false;
    if (same_word(w, i, "Object") && sign(w, i + 1, '.') && same_word(w, i + 2, "entries") && sign(w, i + 3, '(')) { int c = closing(w, i + 3, end); if (c >= end || !plain_path(w, i + 4, c)) continue; a = i; dot = c + 1; of = part(w, i + 4, c); places = true; }
    else if (sign(w, i, '[') && sign(w, i + 1, '.') && pair(w, i + 2, "..") && closing(w, i, end) < end && sign(w, i + 4, 'a')) { int c = closing(w, i, end), e = path_end(w, i + 4); if (same_word(w, e, "entries") && sign(w, e + 1, '(') && e + 3 == c) e -= 2; else if (e + 1 != c) continue; a = i; dot = c + 1; of = part(w, i + 4, e + 1); places = true; }
    else if (same_word(w, i, "sorted") && sign(w, i + 1, '(') && !of_it(w, i) && sign(w, i + 2, 'a') && same_word(w, path_end(w, i + 2), "items") && !own_file("sorted")) { int e = path_end(w, i + 2); if (!sign(w, e + 1, '(') || !sign(w, e + 2, ')')) continue; a = i; dot = e + 3; of = part(w, i + 2, e - 1); python = places = true; }
    else if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(') && i > from && (in_words(w, i + 1, chain_) || in_words(w, i + 1, one_of_) || in_words(w, i + 1, ends_chain_)) && isupper((unsigned char)*word_at(w, i + 1)) && value_start(w, i) >= from) { a = value_start(w, i); dot = i; if (!plain_path(w, a, i)) { if (made_first(w, from, a, i)) return true; continue; } of = part(w, a, i); }
    else continue;
    if (!places && !a_map_here(w, of) && !(strchr(of, '(') && of[strlen(of) - 1] == ')' && says_map(w, of)) && ((strstr(part(w, i, end), ".Value") && own_field(w, "Value")) || (strstr(part(w, i, end), ".Key") && own_field(w, "Key")))) continue;
    Buf b = {0};
    put(&b, of);
    int p = dot, kind = 0; /* 0: pairs. 1: one pair. 2: something else */
    bool good = true;
    if (python) {
      int c = closing(w, i + 1, end), x, y, body, r;
      if (c >= end) continue;
      b.n = 0;
      put(&b, fmt("sorted(%s", of));
      if (sign(w, dot, ',')) {
        r = find_sign(w, dot + 1, c, ',');
        if (same_word(w, dot + 1, "key") && one_value(w, dot, r, &x, &y, &body) && !y) {
          char *v = word_at(w, x), *new_ = as_key(with_places(part(w, body, r), v), v, of);
          if (!new_) continue;
          if (sign(w, body, '(') || strchr(part(w, body, r), ',')) continue;
          put(&b, fmt(",key=lambda %s:%s", v, new_));
          put(&b, part(w, r, c));
        } else if (same_word(w, dot + 1, "reverse")) put(&b, part(w, dot, c));
        else continue;
      } else if (dot != c) continue;
      put(&b, ")");
      p = c + 1;
      seen = 1;
    } else while (good && !kind && sign(w, p, '.') && sign(w, p + 1, 'a') && sign(w, p + 2, '(')) {
      int o = p + 2, c = closing(w, o, end), x, y, body;
      bool more = in_words(w, p + 1, chain_), one = in_words(w, p + 1, one_of_), last = in_words(w, p + 1, ends_chain_);
      if (c >= end || !(more || one || last)) { good = !seen; break; }
      if (c > o + 1 && one_value(w, o, c, &x, &y, &body)) {
        char *v = word_at(w, x), *code = places ? with_places(part(w, body, c), v) : part(w, body, c), *new_;
        if (y) { /* (a,b)=>b[1]-a[1] */
          char *z = word_at(w, y);
          if (places) code = with_places(code, z);
          new_ = as_key(code, v, of);
          new_ = new_ ? as_key(new_, z, of) : 0;
          if (new_ && strcmp(new_, code)) seen++;
          if (!new_) { good = false; break; }
          put(&b, fmt(".%s((%s,%s)=>%s)", places && same_word(w, p + 1, "sort") ? "toSorted" : word_at(w, p + 1), v, z, new_));
        } else {
          new_ = as_key(code, v, of);
          if (!new_) { good = false; break; }
          if (strcmp(new_, code)) seen++;
          put(&b, fmt(".%s(%s=>%s)", word_at(w, p + 1), v, new_));
        }
      } else if (c > o + 1 && find_sign(w, o, c, '>') < c) { good = false; break; }
      else put(&b, part(w, p, c + 1));
      kind = one ? 1 : last ? 2 : 0;
      p = c + 1;
    }
    if (!good || (!seen && !places)) continue;
    char *chain = b.p;
    (void)group;
    if (kind == 2) { cut_words(w, a, p, chain); return true; }
    if (sign(w, p, '.') && (same_word(w, p + 1, "Key") || same_word(w, p + 1, "Value")) && kind == 1) { cut_words(w, a, p + 2, same_word(w, p + 1, "Key") ? chain : fmt("%s.get(%s)", of, chain)); return true; }
    if (!kind && sign(w, p, ')') && (same_word(w, a - 1, "in") || same_word(w, a - 1, "of"))) { /* for(kv in counts.OrderBy(...)){...}  for(k,v in sorted(m.items())){...} */
      int o = a;
      while (o > from && !(sign(w, o, '(') && closing(w, o, end) == p)) o--;
      if (!(same_word(w, o - 1, "for") || same_word(w, o - 1, "foreach"))) continue;
      int stop = sign(w, p + 1, '{') ? closing(w, p + 1, end) + 1 : find_sign(w, p + 1, end, ';') + 1, v = a - 2;
      if (stop > end) continue;
      char *body = part(w, p + 1, stop);
      if (map_changes(body, of)) continue;
      int first = o + 1 + in_words(w, o + 1, (const char *const[]){"var", "let", "const", 0});
      if (sign(w, first, '(') || sign(w, first, '[')) first++;
      if (sign(w, first, 'a') && sign(w, first + 1, ',') && sign(w, first + 2, 'a') && a - 1 <= first + 4) { /* k,v */
        if (!sign(w, p + 1, '{')) continue;
        cut_words(w, o, p + 2, fmt("(%s in %s){%s=%s.get(%s);", word_at(w, first), chain, word_at(w, first + 2), of, word_at(w, first)));
        return true;
      }
      if (!sign(w, v, 'a')) continue;
      char *x = word_at(w, v);
      if (places) body = with_places(body, x);
      char *new_ = as_key(body, x, of);
      if (!new_) continue;
      cut_words(w, o, stop, fmt("(%s in %s)%s", x, chain, new_));
      return true;
    }
    int start = a, n;
    while (start > from && !strchr(";{}", w->w[start - 1].k)) start--;
    n = its_name(w, start);
    if (sign(w, n, 'a') && sign(w, n + 1, '=') && a == n + 2 && sign(w, p, ';')) { /* var top=counts.OrderBy(...).ToList(); */
      char *rest = part(w, p + 1, end), *new_ = p + 1 < end ? uses_of_pairs(rest, word_at(w, n), of, kind == 1, false) : 0;
      if (!new_ || map_changes(rest, of)) continue;
      cut_words(w, a, p, chain);
      cut_words(w, p + 1, end, new_);
      return true;
    }
  }
  return false;
}
static bool groups(Words *w, int from, int end) { /* words.GroupBy(x=>x.Length)...: a Map with a list for each key */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, groups)) return true;
    bool map = same_word(w, i + 1, "ToDictionary") || (same_word(w, i + 1, "to_dictionary") && sign(w, i - 1, ')') && same_word(w, i - 3, "values"));
    if (!sign(w, i, '.') || !(map || same_word(w, i + 1, "GroupBy") || same_word(w, i + 1, "group_by")) || !sign(w, i + 2, '(')) continue;
    int c = closing(w, i + 2, end), a = value_start(w, i), x, y, body, z = c < end ? find_sign(w, i + 3, c, ',') : end;
    if (c >= end || a < from || !one_value(w, i + 2, z, &x, &y, &body) || y || sign(w, body, '{')) continue;
    char *v = word_at(w, x), *key = part(w, body, z), *value = v, *of = part(w, a, i);
    if (z < c) { if (!one_value(w, z, c, &x, &y, &body) || y || sign(w, body, '{')) continue; value = named_anew(part(w, body, c), word_at(w, x), v); }
    int start = statement_before(w, from, a);
    if (start < 0) continue;
    int n = its_name(w, start);
    bool own = map && sign(w, n, 'a') && sign(w, n + 1, '=') && a == n + 2 && sign(w, c + 1, ';');
    char *name = own ? word_at(w, n) : free_name(w, map ? "map" : "groups");
    if (map) {
      char *made = fmt("%s=Map();for(%s in %s){%s.put(%s,%s);}", name, v, of, name, key, value);
      if (own) { cut_words(w, start, c + 2, made); return true; }
      Habit before = {before_at, before_at, made};
      ADD(habits_, nhabits, before);
      cut_words(w, a, c + 1, name);
      return true;
    }
    /* what is done with the groups: g.Key stays, any other g is g.Value */
    Buf b = {0};
    put(&b, name);
    int p = c + 1, kind = 0;
    bool good = true;
    while (good && !kind && sign(w, p, '.') && sign(w, p + 1, 'a') && sign(w, p + 2, '(')) {
      int o = p + 2, e = closing(w, o, end);
      bool more = in_words(w, p + 1, chain_), one = in_words(w, p + 1, one_of_), last = in_words(w, p + 1, ends_chain_);
      if (e >= end || !(more || one || last || same_word(w, p + 1, "ToDictionary"))) { good = false; break; }
      put(&b, fmt(".%s(", word_at(w, p + 1)));
      for (int k = o + 1; k < e;) {
        int s = find_sign(w, k, e, ',');
        if (one_value(w, k - 1, s, &x, &y, &body) && !y) put(&b, fmt("%s=>%s", word_at(w, x), as_group(part(w, body, s), word_at(w, x)))); else put(&b, part(w, k, s));
        if (s < e) put(&b, ",");
        k = s + 1;
      }
      put(&b, ")");
      kind = one ? 1 : more ? 0 : 2;
      p = e + 1;
    }
    if (!good) continue;
    char *made = fmt("%s=Map();for(%s in %s){group=%s.get(%s);if(group==null){group=[];%s.put(%s,group);}group.push(%s);}", name, v, of, name, key, name, key, value);
    made = named_anew(made, "group", free_name(w, "group"));
    Habit before = {before_at, before_at, made};
    if (!kind && sign(w, p, ')') && same_word(w, a - 1, "in")) { /* for(g in words.GroupBy(...)){...} */
      int stop = sign(w, p + 1, '{') ? closing(w, p + 1, end) + 1 : find_sign(w, p + 1, end, ';') + 1;
      if (stop > end || !sign(w, a - 2, 'a')) continue;
      ADD(habits_, nhabits, before);
      cut_words(w, a, p, b.p);
      cut_words(w, p + 1, stop, as_group(part(w, p + 1, stop), word_at(w, a - 2)));
      return true;
    }
    own = !kind && sign(w, n, 'a') && sign(w, n + 1, '=') && a == n + 2 && sign(w, p, ';');
    if (own && p == c + 1) { /* var groups=words.GroupBy(...); */
      char *mine = word_at(w, n), *new_ = p + 1 < end ? uses_of_pairs(part(w, p + 1, end), mine, mine, false, true) : 0;
      if (!new_) continue;
      cut_words(w, start, p + 1, named_anew(made, name, mine));
      cut_words(w, p + 1, end, new_);
      return true;
    }
    if (own || kind == 1) { /* var top=words.GroupBy(...).OrderBy(...).ToList(); */
      if (sign(w, p, '.')) { if (kind != 1 || !same_word(w, p + 1, "Key")) continue; }
      else {
        char *new_ = sign(w, n, 'a') && sign(w, n + 1, '=') && a == n + 2 && sign(w, p, ';') && p + 1 < end ? uses_of_pairs(part(w, p + 1, end), word_at(w, n), name, kind == 1, true) : 0;
        if (!new_) continue;
        cut_words(w, p + 1, end, new_);
      }
    } else if (kind != 2) continue;
    ADD(habits_, nhabits, before);
    cut_words(w, a, p, b.p);
    return true;
  }
  return false;
}
static bool time_since(Words *w, int from, int end) { /* time.now().since(t) time.now()-t: t.elapsed() */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, time_since)) return true;
    if (!same_word(w, i, "time") || sign(w, i - 1, '.') || !same_word(w, i + 2, "now") || !sign(w, i + 1, '.') || !sign(w, i + 3, '(') || !sign(w, i + 4, ')')) continue;
    bool minus = sign(w, i + 5, '-') && sign(w, i + 6, 'a');
    int a = minus ? i + 6 : i + 8, stop = minus ? path_end(w, a) + 1 : closing(w, i + 7, end);
    if (!minus && !(sign(w, i + 5, '.') && same_word(w, i + 6, "since") && sign(w, i + 7, '('))) continue;
    if (stop >= end || !sign(w, a, 'a') || !plain_path(w, a, stop) || (minus && strchr("([", w->w[stop].k))) continue;
    cut_words(w, i, stop + !minus, fmt("%s.elapsed()", part(w, a, stop)));
    return true;
  }
  return false;
}
static bool called_asks(Words *w, int from, int end) { /* q=find(9)?.name;: found=find(9);q=found?.name; */
  for (int i = from + 1; i < end; i++) {
    if (in_texts(w, i, from, called_asks)) return true;
    if (!pair(w, i, "?.") || !strchr(")]", w->w[i - 1].k)) continue;
    int a = value_start(w, i), start = a < from ? -1 : statement_before(w, from, a);
    if (start < 0) continue;
    char *found = free_name(w, "found");
    Habit first = {before_at, before_at, fmt("%s=%s;", found, part(w, a, i))};
    ADD(habits_, nhabits, first);
    cut_words(w, a, i, found);
    return true;
  }
  return false;
}
static bool asks_whole(Words *w, int a, int b) { /* a??b or c?a:b, all of it, between a and b. on?0..2:0..3 is not */
  int open = 0, seen = 0;
  for (int i = a; i < b; i++) {
    if (strchr("([{", w->w[i].k)) { i = closing(w, i, b); continue; }
    if (pair(w, i, "..") || pair(w, i, "?.")) return false;
    if (pair(w, i, "??")) { seen = 1; i++; continue; }
    if (sign(w, i, '?')) { seen = 1; open++; }
    if (sign(w, i, ':') && --open < 0) return false;
  }
  return seen && !open;
}
static bool range_ends(Words *w, int from, int end) { /* 0..n??5 is 0..(n??5): what a range goes from and to is never null, so it can be read in no other way */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, range_ends)) return true;
    if (!pair(w, i, "..") || i <= from) continue;
    int a = i, b = i + 2, deep = 0;
    for (; b < end && !strchr(",;)]}", w->w[b].k) && !same_word(w, b, "if") && !same_word(w, b, "for") && !pair(w, b, ".."); b++) if (strchr("([{", w->w[b].k)) { if (sign(w, b, '{')) break; b = closing(w, b, end); }
    for (; a > from; a--) {
      char k = w->w[a - 1].k;
      if (strchr(")]}", k)) deep++;
      else if (strchr("([{", k) && --deep < 0) break;
      if (!deep && (strchr(",;=", k) || same_word(w, a - 1, "in") || same_word(w, a - 1, "return") || (a > from + 1 && pair(w, a - 2, "..")))) break;
    }
    if (sign(w, i + 2, '=') && b > i + 3) { cut_words(w, i + 2, b, one_more(part(w, i + 3, b))); return true; } /* xs[0..=n] [x for x in 0..=n] */
    if (asks_whole(w, i + 2, b)) { cut_words(w, i + 2, b, fmt("(%s)", part(w, i + 2, b))); return true; }
    if (a < i && asks_whole(w, a, i)) { cut_words(w, a, i, fmt("(%s)", part(w, a, i))); return true; }
  }
  return false;
}
static bool inner_match(Words *w, int from, int end) { /* io.print(match(x){...});: chosen=match(x){...};io.print(chosen); */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, inner_match)) return true;
    int o = same_word(w, i, "match") && sign(w, i + 1, '(') ? closing(w, i + 1, end) + 1 : end;
    if (o >= end || !sign(w, o, '{') || closing(w, o, end) >= end || (i && strchr("{};=.", w->w[i - 1].k)) || same_word(w, i - 1, "return") || same_word(w, i - 1, "else")) continue;
    int start = statement_before(w, from, i), c = closing(w, o, end);
    if (start < 0) continue;
    char *name = free_name(w, "chosen");
    Habit first = {before_at, before_at, fmt("%s=%s;", name, part(w, i, c + 1))};
    ADD(habits_, nhabits, first);
    cut_words(w, i, c + 1, name);
    return true;
  }
  return false;
}
static bool inner_map(Words *w, int from, int end) { /* f({"a":1});: filled={"a":1};f(filled); */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, inner_map)) return true;
    if (!i) continue;
    int c = sign(w, i, '{') && (strchr("(,:[", w->w[i - 1].k) || same_word(w, i - 1, "return")) ? closing(w, i, end) : end;
    if (c >= end || !(c == i + 1 || (strchr("\"0'", w->w[i + 1].k) && sign(w, i + 2, ':')))) continue;
    if (c == i + 1) { cut_words(w, i, c + 1, "Map()"); return true; }
    int start = statement_before(w, from, i);
    if (start < 0) continue;
    char *name = free_name(w, "filled");
    Habit first = {before_at, before_at, fmt("%s=%s;", name, part(w, i, c + 1))};
    ADD(habits_, nhabits, first);
    cut_words(w, i, c + 1, name);
    return true;
  }
  return false;
}
static bool nested_lists(Words *w, int from, int end) { /* zs=[y for r in rows for y in r if y>1];: zs=[];for(r in rows){for(y in r){if(y>1){zs.push(y);}}} */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, nested_lists)) return true;
    int c = sign(w, i, '[') ? closing(w, i, end) : end, fors = 0, n = 0, at[8];
    if (c >= end) continue;
    for (int k = i + 1; k < c; k++) {
      if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; }
      if (!same_word(w, k, "for") && !(n && same_word(w, k, "if"))) continue;
      if (n == 8) { fors = 0; break; }
      fors += same_word(w, k, "for");
      at[n++] = k;
    }
    if (!fors || at[0] == i + 1 || (fors < 2 && !sign(w, at[0] + 2, ',') && !sign(w, at[0] + 1, '('))) continue; /* two for, or for k,v in m */
    Buf head = {0};
    put(&head, "");
    for (int m = 0; m < n && fors; m++) {
      int k = at[m], stop = m + 1 < n ? at[m + 1] : c, round_ = sign(w, k + 1, '('), in = k + 2 + 2 * sign(w, k + 2, ',');
      if (round_) in = closing(w, k + 1, stop) + 1;
      if (same_word(w, k, "if")) { put(&head, fmt("if(%s){", bare_(w, k + 1, stop))); continue; }
      if (!sign(w, k + 1 + round_, 'a') || !same_word(w, in, "in") || in + 1 >= stop) { fors = 0; break; }
      put(&head, fmt("for(%s in %s){", part(w, k + 1 + round_, in - round_), part(w, in + 1, stop)));
    }
    int start = fors ? statement_before(w, from, i) : -1;
    if (start < 0) continue;
    int v = its_name(w, start);
    bool own = sign(w, v, 'a') && sign(w, v + 1, '=') && i == v + 2 && sign(w, c + 1, ';') && !word_in(w, i, c, word_at(w, v));
    char *name = own ? word_at(w, v) : free_name(w, "list");
    char *made = fmt("%s=[];%s%s.push(%s);%.*s", name, head.p, name, bare_(w, i + 1, at[0]), n, "}}}}}}}}");
    if (own) { cut_words(w, start, c + 2, made); return true; }
    Habit before = {before_at, before_at, made};
    ADD(habits_, nhabits, before);
    cut_words(w, i, c + 1, name);
    return true;
  }
  return false;
}
static bool called_lambdas(Words *w, int from, int end) { /* twice=x=>x*2;y=twice(3);: y=3*2; */
  static const char *const how_[] = {"var", "let", "const", "final", "auto", 0}, *const kinds_[] = {"Func", "Action", "Predicate", "Comparison", 0};
  for (int i = from; i < end; i++) {
    if (i > from && !strchr(";{}", w->w[i - 1].k)) continue;
    int n = i, np = 0, p, s;
    char *params[6];
    if (in_words(w, i, how_)) n++;
    else if (in_words(w, i, kinds_)) n = type_end(w, i, end);
    if (!sign(w, n, 'a') || !sign(w, n + 1, '=') || pair(w, n + 1, "==") || pair(w, n + 1, "=>")) continue;
    char *name = word_at(w, n);
    p = n + 2;
    if (same_word(w, p, "lambda")) {
      for (p++; sign(w, p, 'a') && np < 6; p++) { params[np++] = word_at(w, p); if (!sign(w, p + 1, ',')) { p++; break; } p++; }
      if (!sign(w, p, ':')) continue;
      p++;
    } else {
      if (sign(w, p, '(')) {
        int c = closing(w, p, end);
        for (int k = p + 1; k < c && np < 6;) { int z = find_sign(w, k, c, ','); if (!sign(w, z - 1, 'a')) { c = end; break; } params[np++] = word_at(w, z - 1); k = z + 1; }
        if (c >= end) continue;
        p = c + 1;
      } else if (sign(w, p, 'a')) params[np++] = word_at(w, p++);
      if (!pair(w, p, "=>") && !pair(w, p, "->")) continue;
      p += 2;
    }
    s = find_sign(w, p, end, ';');
    if (s >= end || p >= s || sign(w, p, '{') || word_in(w, p, s, name) || word_in(w, from, i, name)) continue;
    char *body = part(w, p, s), *whole = part(w, n + 2, s);
    bool alone = !has_signs(w, p, s) && find_question(w, p, s) >= s, waits = find_question(w, p, s) < s || strstr(body, "&&") || strstr(body, "||");
    int times[6] = {0};
    for (int k = 0; k < np; k++) {
      char *t = body = named_anew(body, params[k], fmt("\x02%c", '0' + k));
      while ((t = strchr(t, 2))) if (t[1] == '0' + k) times[k]++, t += 2; else t++;
    }
    const char *rest = named_anew(slice(w->s, w->w[s].to, end < w->n ? w->w[end].from : w->w[end - 1].to), name, "\x01");
    Buf b = {0};
    put(&b, "");
    bool clear = true;
    for (int k = 0; rest[k] && clear; k++) {
      if (rest[k] != 1) { put_n(&b, rest + k, 1); continue; }
      int before = k - 1, at[7], na = 0, z = k + 1, deep = 0;
      while (before >= 0 && isspace((unsigned char)rest[before])) before--;
      if (rest[k + 1] == ')' || rest[k + 1] == ',') { clear = before >= 0 && strchr("(,", rest[before]); put(&b, whole); continue; } /* xs.map(twice) */
      if (rest[k + 1] != '(') { clear = false; break; }
      at[na++] = k + 2;
      for (z = k + 2; rest[z] && !(rest[z] == ')' && !deep); z++) {
        if (rest[z] == '"') { z = text_end(rest, z - (z && rest[z - 1] == '$')) - 1; continue; }
        if (quoted_end(rest, z) > z) { z = quoted_end(rest, z); continue; }
        deep += strchr("([{", rest[z]) ? 1 : strchr(")]}", rest[z]) ? -1 : 0;
        if (rest[z] == ',' && !deep && na < 7) at[na++] = z + 1;
      }
      if (!rest[z] || (z == k + 2 ? np != 0 : na != np)) { clear = false; break; }
      at[na] = z + 1;
      char *new_ = body;
      for (int m = 0; m < np && clear; m++) {
        char *value = slice(rest, at[m], m + 1 < np ? at[m + 1] - 1 : z);
        bool simple = true;
        for (int q = 0; value[q]; q++) simple &= name_sign(value[q]) || value[q] == '.';
        simple |= value[0] == '"' && text_end(value, 0) == (int)strlen(value);
        if (strchr(value, 1) || (strchr(value, '(') && (times[m] != 1 || waits))) clear = false;
        Buf in = {0};
        put(&in, "");
        for (char *t = new_; *t; t++) if (*t == 2 && t[1] == '0' + m) { put(&in, simple ? value : fmt("(%s)", value)); t++; } else put_n(&in, t, 1);
        new_ = in.p;
      }
      bool stands = (before < 0 || strchr(";{}", rest[before])) && rest[z + 1] == ';';
      put(&b, alone || stands ? new_ : fmt("(%s)", new_));
      k = z;
    }
    if (!clear || strchr(b.p, 1)) continue;
    cut_words(w, i, end, b.p);
    return true;
  }
  return false;
}
static bool chosen_lists(Words *w, int from, int end) { /* [x>0?"a":"b" for x in xs]: a loop that pushes the one or the other */
  for (int i = from; i < end; i++) {
    if (in_texts(w, i, from, chosen_lists)) return true;
    if (!sign(w, i, '[') || closing(w, i, end) >= end) continue;
    int c = closing(w, i, end), f = i + 1, s = c;
    for (; f < c && !same_word(w, f, "for"); f++) if (strchr("([{", w->w[f].k)) f = closing(w, f, c);
    bool asks = false; /* at any depth: [-(m.get(x)??0) for x in xs] */
    for (int k = i + 1; k < f; k++) {
      asks |= sign(w, k, '?');
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$') for (int m = w->w[k].from + 2, in = 0; m < w->w[k].to; m++) { in += w->s[m] == '{' ? 1 : w->s[m] == '}' ? -1 : 0; asks |= in > 0 && w->s[m] == '?'; } /* [$"{x}: {m.get(x)??0}" for x in xs] */
    }
    bool value_asks = asks; /* [x for x in xs if (m.get(x)??0)>1] */
    for (int k = f; k < c; k++) { asks |= sign(w, k, '?'); if (sign(w, k, '"') && w->s[w->w[k].from] == '$') for (int m = w->w[k].from + 2, in = 0; m < w->w[k].to; m++) { in += w->s[m] == '{' ? 1 : w->s[m] == '}' ? -1 : 0; asks |= in > 0 && w->s[m] == '?'; } }
    if (f >= c || !asks || !sign(w, f + 1, 'a') || !same_word(w, f + 2, "in")) continue;
    for (int k = f + 3; k < c; k++) { if (strchr("([{", w->w[k].k)) { k = closing(w, k, c); continue; } if (same_word(w, k, "if")) { s = k; break; } if (same_word(w, k, "for")) s = -1; }
    if (s < 0) continue;
    int start = statement_before(w, from, i);
    if (start < 0) continue;
    int n = its_name(w, start);
    bool own = sign(w, n, 'a') && sign(w, n + 1, '=') && i == n + 2 && sign(w, c + 1, ';') && !word_in(w, i, c, word_at(w, n));
    char *name = own ? word_at(w, n) : free_name(w, "list"), *item = free_name(w, "chosen");
    char *made = fmt("%s=[];for(%s in %s){%s%s=%s;%s.push(%s);%s}", name, word_at(w, f + 1), part(w, f + 3, s), s < c ? fmt("if(%s){", bare_(w, s + 1, c)) : "", item, bare_(w, i + 1, f), name, item, s < c ? "}" : "");
    if (!value_asks) made = fmt("%s=[];for(%s in %s){%s%s.push(%s);%s}", name, word_at(w, f + 1), part(w, f + 3, s), s < c ? fmt("if(%s){", bare_(w, s + 1, c)) : "", name, bare_(w, i + 1, f), s < c ? "}" : "");
    if (own) { cut_words(w, start, c + 2, made); return true; }
    Habit before = {before_at, before_at, made};
    ADD(habits_, nhabits, before);
    cut_words(w, i, c + 1, name);
    return true;
  }
  return false;
}
