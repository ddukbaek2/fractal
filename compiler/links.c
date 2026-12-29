/* classes in classes come out; new P(1){B=2}; a HashSet for an IEnumerable; a LinkedList with its LinkedListNodes */
static char *no_taken_names(Words *w) { /* class Map{...}: Fractal has one. ThisMap */
  static const char *const taken[] = {"Map", "Set", "Result", "Comparison", "Json", "Platform", "Pattern", "Process", 0};
  for (int i = 0; i + 1 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"class", "struct", "record", "enum", "interface", 0}) || !in_words(w, i + 1, taken) || sign(w, i + 2, ',') || sign(w, i + 2, ')')) continue;
    char *name = word_at(w, i + 1), *new_ = free_name(w, fmt("Own%s", name));
    if (eq(name, "Result") && (sign(w, i + 2, '<') || anywhere(w, 0, w->n, "Ok"))) continue;
    for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, name) && k != i + 1 && (of_it(w, k) || sign(w, k + 1, '=') || sign(w, k + 1, ';') || (sign(w, k + 1, '(') && !same_word(w, k - 1, "new") && header_start(w, k) < k))) { /* a member of that name too */
      if (!of_it(w, k) && class_around(w, k) && eq(class_around(w, k), name) && !sign(w, k + 1, ';') && !sign(w, k + 1, '=')) continue;
      new_ = 0;
      break;
    }
    if (new_) return named_anew(w->s, name, new_);
  }
  return 0;
}
static char *no_classes_within(Words *w) { /* class Tree{class N{...} N root;}: class N{...} class Tree{N root;} */
  for (int i = 1; i + 2 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"class", "struct", "record", "enum", "interface", 0}) || !sign(w, i + 1, 'a') || same_word(w, i - 1, "record") || strchr(".(", w->w[i - 1].k)) continue;
    int o = i - 1;
    for (int d = 0; o >= 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
    if (o < 0) continue;
    int h = header_start(w, o), outer = -1;
    for (int k = h; k < o; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "record", "interface", 0}) && sign(w, k + 1, 'a')) outer = k + 1;
    if (outer < 0) continue;
    int a = header_start(w, i), e = i;
    while (sign(w, a, '[')) a = closing(w, a, w->n) + 1;
    while (e < w->n && !strchr("{;", w->w[e].k)) e = sign(w, e, '(') ? closing(w, e, w->n) + 1 : e + 1;
    e = sign(w, e, '{') ? closing(w, e, w->n) + 1 : e + 1;
    if (e > w->n || same_word(w, i, "record") * !sign(w, i + 2, '(') * !sign(w, i + 2, '{')) continue;
    char *name = word_at(w, i + 1), *own = word_at(w, outer);
    int z = closing(w, o, w->n), many = 0;
    bool well = true;
    for (int k = 0; k + 1 < w->n; k++) many += in_words(w, k, (const char *const[]){"class", "struct", "record", "enum", "interface", 0}) && same_word(w, k + 1, name);
    for (int k = o + 1; k < z && well; k++) { /* a member of the outer one with that name, or one that it reads without saying whose */
      if (k == a) { k = e; if (k >= z) break; }
      if (sign(w, k, '{')) { k = closing(w, k, z); continue; }
      if (!sign(w, k, 'a') || !strchr("=;({", w->w[k + 1].k) || !(sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k))) continue;
      if (same_word(w, k, name)) well = false;
      char *member = word_at(w, k);
      if (!same_word(w, i, "enum") && !eq(member, own)) for (int q = i + 2; q < e && well; q++) if (same_word(w, q, member) && !of_it(w, q)) { bool mine = false; for (int m = i + 2; m < e; m++) mine |= same_word(w, m, member) && (sign(w, m - 1, 'a') || strchr(">]?", w->w[m - 1].k)) && !in_words(w, m - 1, (const char *const[]){"return", "new", "in", "else", 0}); well = mine; }
    }
    if (!well) continue;
    char *new_ = many > 1 ? fmt("%s%s", own, name) : name;
    nhabits = 0;
    int from = a;
    while (in_words(w, from, (const char *const[]){"private", "protected", "public", "internal", "static", "new", 0})) from++;
    char *it = part(w, from, e);
    if (new_ != name) it = named_anew(it, name, new_);
    if (strstr(it, own)) { Words x = words_of(it); int had = nhabits; for (int k = 0; k + 2 < x.n; k++) if (same_word(&x, k, own) && sign(&x, k + 1, '.') && same_word(&x, k + 2, new_)) { nhabits = 0; cut_words(&x, k, k + 2, ""); it = with_habits(it); x = words_of(it); k = -1; } nhabits = had; }
    cut_words(w, h, h, fmt("%s\n", it));
    for (int k = 0; k < w->n; k++) {
      if (k == a) { cut_words(w, a, e, ""); k = e - 1; continue; }
      bool in = k > o && k < z;
      if (same_word(w, k, own) && sign(w, k + 1, '.') && same_word(w, k + 2, name)) { cut_words(w, k, k + 3, new_); k += 2; continue; }
      if (in && new_ != name && same_word(w, k, name) && !of_it(w, k)) cut_words(w, k, k + 1, new_);
      if (sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt("%s.%s", own, name))) { char *t = word_at(w, k), *was = fmt("%s.%s", own, name), *at = strstr(t, was); cut_words(w, k, k + 1, fmt("%s%s%s", slice(t, 0, (int)(at - t)), new_, at + strlen(was))); }
    }
    return with_habits(w->s);
  }
  return 0;
}
static char *made_and_filled(Words *w) { /* var p=new P(1){B=5}; and F(new P(1){B=5}): static P PWith(P it,int b){it.B=b;return it;} */
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, 'a') || !sign(w, i + 2, '(')) continue;
    int o = closing(w, i + 2, w->n) + 1, c = closing(w, o, w->n);
    if (sign(w, i + 3, ')') || !sign(w, o, '{') || c >= w->n || !sign(w, o + 1, 'a') || !sign(w, o + 2, '=') || class_named(w, word_at(w, i + 1)) < 0) continue;
    char *T = word_at(w, i + 1), *name = 0;
    Buf takes = {0}, sets = {0}, gives = {0};
    put(&takes, "");
    put(&sets, "");
    put(&gives, "");
    bool well = true;
    int n = 0;
    for (int k = o + 1; k < c && well; k = next_comma(w, k, c) + 1, n++) {
      int z = next_comma(w, k, c);
      char *t = sign(w, k, 'a') && sign(w, k + 1, '=') ? member_type(w, T, word_at(w, k), false) : 0;
      if (!t || sign(w, k + 2, '{')) { well = false; break; }
      put(&takes, fmt(",%s x%d", t, n));
      put(&sets, fmt("it.%s=x%d;", word_at(w, k), n));
      put(&gives, fmt(",%s", part(w, k + 2, z)));
    }
    if (!well) continue;
    Thrower f[400];
    int nf = functions_of(w, f, 400), g = around_it(f, nf, i);
    if (g < 0) continue;
    name = free_name(w, fmt("%sWith", T));
    nhabits = 0;
    cut_words(w, i, i, fmt("%s(", name));
    cut_words(w, o, c + 1, fmt("%s)", gives.p));
    cut_words(w, f[g].end, f[g].end, fmt("\nstatic %s %s(%s it%s){%sreturn it;}\n", T, name, T, takes.p, sets.p));
    return with_habits(w->s);
  }
  return 0;
}
static char *sets_as_lists(Words *w) { /* Print(seen) where it takes an IEnumerable<string>: Print(seen.ToList()) */
  Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
  for (int k = 0; k < n; k++) {
    int at = 0;
    for (int p = f[k].o + 1; p < f[k].c; p = comma_between(w, p, f[k].c) + 1, at++) {
      if (!in_words(w, p, (const char *const[]){"IEnumerable", "IReadOnlyCollection", "ICollection", 0})) continue;
      for (int i = 0; i + 2 < w->n; i++) {
        if (i == f[k].name || !same_word(w, i, word_at(w, f[k].name)) || !sign(w, i + 1, '(')) continue;
        int c = closing(w, i + 1, w->n), a = i + 2;
        for (int m = 0; m < at && a < c; m++) a = next_comma(w, a, c) + 1;
        if (a >= c) continue;
        int z = next_comma(w, a, c);
        char *T = guess(w, a, z);
        if (T && (has_front(T, "HashSet<") || has_front(T, "SortedSet<"))) cut_words(w, z, z, ".ToList()");
      }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static const char links_[] = "\nclass Link<T>{public T Value;public Link<T> Next;public Link<T> Previous;public Link(T value){Value=value;}}\n"
  "class Links<T>{public Link<T> First;public Link<T> Last;public int Count;"
  "public void PutFirst(Link<T> x){x.Previous=null;x.Next=First;if(First!=null)First.Previous=x;First=x;if(Last==null)Last=x;Count++;}"
  "public void PutLast(Link<T> x){x.Next=null;x.Previous=Last;if(Last!=null)Last.Next=x;Last=x;if(First==null)First=x;Count++;}"
  "public Link<T> AddFirst(T value){var x=new Link<T>(value);PutFirst(x);return x;}"
  "public Link<T> AddLast(T value){var x=new Link<T>(value);PutLast(x);return x;}"
  "public Link<T> AddBefore(Link<T> at,T value){if(at.Previous==null)return AddFirst(value);var x=new Link<T>(value);x.Next=at;x.Previous=at.Previous;at.Previous.Next=x;at.Previous=x;Count++;return x;}"
  "public Link<T> AddAfter(Link<T> at,T value){if(at.Next==null)return AddLast(value);return AddBefore(at.Next,value);}"
  "public void Cut(Link<T> x){if(x.Previous==null)First=x.Next;else x.Previous.Next=x.Next;if(x.Next==null)Last=x.Previous;else x.Next.Previous=x.Previous;x.Next=null;x.Previous=null;Count--;}"
  "public Link<T> Find(T value){var x=First;while(x!=null&&x.Value!=value)x=x.Next;return x;}"
  "public bool Contains(T value){return Find(value)!=null;}"
  "public bool Drop(T value){var x=Find(value);if(x==null)return false;Cut(x);return true;}"
  "public void RemoveFirst(){if(First==null)throw new InvalidOperationException(\"The LinkedList is empty.\");Cut(First);}"
  "public void RemoveLast(){if(Last==null)throw new InvalidOperationException(\"The LinkedList is empty.\");Cut(Last);}"
  "public void Clear(){First=null;Last=null;Count=0;}"
  "public List<T> All(){var all=new List<T>();var x=First;while(x!=null){all.Add(x.Value);x=x.Next;}return all;}}\n";
static char *no_links(Words *w) { /* LinkedList<string>: a class of the program, Links<string>, whose links are Link<string> */
  static const char *const known[] = {"First", "Last", "Count", "AddFirst", "AddLast", "AddBefore", "AddAfter", "Remove", "Find", "Contains", "RemoveFirst", "RemoveLast", "Clear", "All", 0};
  if (class_named(w, "LinkedList") >= 0 || class_named(w, "Links") >= 0 || class_named(w, "Link") >= 0) return 0;
  char *names[16];
  int n = 0;
  if (at_its_ends(w, names, &n)) return 0;
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (same_word(w, i, "LinkedList") && sign(w, i + 1, '<')) {
      int e = whole_type(w, i, w->n);
      if (same_word(w, i - 1, "new") && sign(w, e, '(') && !sign(w, e + 1, ')')) return 0;
      cut_words(w, i, i + 1, "Links");
      continue;
    }
    if (same_word(w, i, "LinkedListNode") && sign(w, i + 1, '<')) { cut_words(w, i, i + 1, "Link"); continue; }
    if (sign(w, i, '.') && sign(w, i + 1, 'a')) {
      int s = value_start(w, i), q = sign(w, i - 1, '?');
      char *T = s >= 0 ? guess(w, s, i - q) : 0;
      if (!T || !has_front(T, "LinkedList<")) continue;
      bool call = sign(w, i + 2, '(');
      if (!in_words(w, i + 1, known) || (call && in_words(w, i + 1, (const char *const[]){"First", "Last", "Count", 0}))) { cut_words(w, i, i, ".All()"); continue; }
      if (!call) continue;
      char *A = guess(w, i + 3, next_comma(w, i + 3, closing(w, i + 2, w->n)));
      bool node = (A && has_front(A, "LinkedListNode<")) || (sign(w, i + 3, '.') ? false : same_word(w, closing(w, i + 2, w->n) - 1, "First") || same_word(w, closing(w, i + 2, w->n) - 1, "Last"));
      if (same_word(w, i + 1, "Remove")) cut_words(w, i + 1, i + 2, node ? "Cut" : "Drop");
      else if (node && same_word(w, i + 1, "AddFirst")) cut_words(w, i + 1, i + 2, "PutFirst");
      else if (node && same_word(w, i + 1, "AddLast")) cut_words(w, i + 1, i + 2, "PutLast");
      continue;
    }
    if (sign(w, i, 'a') && !of_it(w, i) && ((same_word(w, i - 1, "in") && sign(w, i + 1, ')')) || (strchr("(,", w->w[i - 1].k) && strchr("),", w->w[i + 1].k)))) { /* foreach(var x in links)  string.Join(",",links) */
      char *T = of_name(w, i);
      if (!T || !has_front(T, "LinkedList<")) continue;
      int o = i - 1;
      if (!same_word(w, o, "in")) { for (int d = 0; o > 0; o--) { if (sign(w, o, ')')) d++; if (sign(w, o, '(') && d-- == 0) break; } if (written_here(w, word_at(w, o - 1))) continue; }
      cut_words(w, i + 1, i + 1, ".All()");
    }
  }
  return nhabits ? fmt("%s%s", with_habits(w->s), links_) : 0;
}
static bool several_thrown(Words *w, const char *T) { /* an exception of the program, and it throws others too: by_kind makes one class of them, and that knows the kind */
  int up = class_named(w, T);
  bool it = false, other = false;
  for (int deep = 0; up > 0 && deep < 9 && sign(w, up + 1, ':'); deep++) { it |= same_word(w, up + 2, "Exception"); up = class_named(w, word_at(w, up + 2)); }
  for (int i = 0; i + 2 < w->n; i++) other |= same_word(w, i, "throw") && same_word(w, i + 1, "new") && !same_word(w, i + 2, T);
  return it && other;
}
static char *no_type_names(Words *w) { /* shape.GetType().Name: shape.KindName(), which every class of that family gives */
  for (int i = 0; i < w->n; i++) if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "GetType().Name")) { /* $"{GetType().Name}" */
    int at = (int)(strstr(word_at(w, i), "GetType().Name") - word_at(w, i)) + w->w[i].from, a = at;
    while (a > w->w[i].from && (name_sign(w->s[a - 1]) || w->s[a - 1] == '.')) a--;
    if (w->s[a - 1] != '{') return 0;
    int s = its_statement(w, i), e = s >= 0 ? s : i;
    if (s >= 0 && !bare_place(w, s) && !eq(slice(w->s, a, at), "") && !same_word(w, s, "for") && !same_word(w, s, "while") && !same_word(w, s, "foreach")) { /* taken out: var kind_=x.GetType().Name; */
      char *name = free_name(w, "kind_");
      nhabits = 0;
      Habit h = {a, at + 14, name};
      cut_words(w, e, e, fmt("var %s=%sGetType().Name;", name, slice(w->s, a, at)));
      ADD(habits_, nhabits, h);
      return with_habits(w->s);
    }
    nhabits = 0;
    char *t = word_at(w, i);
    int from = a - w->w[i].from, to = at + 14 - w->w[i].from;
    if (strchr(":,", t[to]) || t[0] != '$' || t[1] != '"') return 0;
    cut_words(w, i, i + 1, fmt("(%s\"+%s+$\"%s)", slice(t, 0, from - 1), slice(t, from, to), t + to + 1)); /* $"{GetType().Name} {N}": $""+GetType().Name+$" {N}" */
    return with_habits(w->s);
  }
  for (int i = 1; i + 5 < w->n; i++) {
    if (!same_word(w, i, "GetType") || !sign(w, i + 1, '(') || !sign(w, i + 2, ')') || !sign(w, i + 3, '.') || !same_word(w, i + 4, "Name")) continue;
    bool it = sign(w, i - 1, '.');
    int s = it ? value_start(w, i - 1) : i;
    char *T = s < 0 ? 0 : it ? same_word(w, s, "this") && s == i - 2 ? class_around(w, i) : guess(w, s, i - 1) : class_around(w, i), *family[60];
    if (!T || class_named(w, T) < 0 || several_thrown(w, T)) continue;
    char *name = free_name(w, "KindName");
    int n = 0, top = class_named(w, T);
    bool well = true;
    for (int deep = 0; deep < 20; deep++) { int k = top + 1; if (sign(w, k, '(')) k = closing(w, k, w->n) + 1; if (!sign(w, k, ':') || class_named(w, word_at(w, k + 1)) < 0 || same_word(w, class_named(w, word_at(w, k + 1)) - 1, "interface")) break; top = class_named(w, word_at(w, k + 1)); }
    family[n++] = word_at(w, top);
    for (int f = 0; f < n; f++) for (int k = 1; k + 2 < w->n; k++) {
      if (!in_words(w, k - 1, (const char *const[]){"class", "record", 0}) || !sign(w, k, 'a')) continue;
      int q = k + 1;
      if (sign(w, q, '(')) q = closing(w, q, w->n) + 1;
      if (sign(w, q, ':') && same_word(w, q + 1, family[f])) { if (n == 60) well = false; else family[n++] = word_at(w, k); }
    }
    nhabits = 0;
    for (int f = 0; f < n && well; f++) {
      int c = class_named(w, family[f]), o = c + 1;
      while (o < w->n && !strchr("{;", w->w[o].k)) o = sign(w, o, '(') ? closing(w, o, w->n) + 1 : o + 1;
      char *gives = fmt("public %sstring %s(){return \"%s\";}", f ? "override " : n > 1 ? "virtual " : "", name, family[f]);
      if (same_word(w, c - 1, "interface") || (f && anywhere(w, header_start(w, c), c, "static"))) well = false;
      else if (sign(w, o, '{')) cut_words(w, o + 1, o + 1, gives);
      else cut_words(w, o, o + 1, fmt("{%s}", gives));
    }
    if (!well) continue;
    for (int k = i; k + 5 < w->n; k++) { /* all of the family at once */
      if (!same_word(w, k, "GetType") || !sign(w, k + 1, '(') || !sign(w, k + 2, ')') || !sign(w, k + 3, '.') || !same_word(w, k + 4, "Name")) continue;
      int a = sign(w, k - 1, '.') ? value_start(w, k - 1) : k;
      char *U = a < 0 ? 0 : a == k || (same_word(w, a, "this") && a == k - 2) ? class_around(w, k) : guess(w, a, k - 1);
      bool mine = false;
      for (int f = 0; f < n; f++) mine |= U && eq(U, family[f]);
      if (mine) cut_words(w, k, k + 5, fmt("%s()", name));
    }
    return with_habits(w->s);
  }
  return 0;
}
