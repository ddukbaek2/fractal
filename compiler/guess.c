/* guess(w,a,b): the type of what stands in a..b of a C# text, "int", "List<string>", as C# writes it. 0: not known */
static char *guess(Words *w, int a, int b);
static char *of_named(Words *w, int i, char *N);
static bool own_way(Words *w, const char *F) { for (int k = 1; k + 1 < w->n; k++) if (same_word(w, k, F) && sign(w, k + 1, '(') && !of_it(w, k) && (sign(w, k - 1, 'a') || strchr(">]?", w->w[k - 1].k)) && !in_words(w, k - 1, (const char *const[]){"return", "new", "await", "in", "else", 0})) return true; return false; } /* the program has a function F */
static int guess_deep;
static char *close_up(const char *s) { char *t = fmt("%s", s), *o = t; for (; *s; s++) if (!isspace((unsigned char)*s)) *o++ = *s; else if (o > t && name_sign(o[-1]) && name_sign(s[1])) *o++ = ' '; *o = 0; return t; } /* List<int>, without spaces */
static char *no_ask(char *t) { size_t n = t ? strlen(t) : 0; return n && t[n - 1] == '?' ? slice(t, 0, (int)n - 1) : t; } /* int? is an int */
static char *type_arg(const char *t, int n) { /* the n. of Dictionary<K,V> */
  const char *s = t ? strchr(t, '<') : 0;
  if (!s || t[strlen(t) - 1] != '>') return 0;
  int from = (int)(s - t) + 1, d = 0;
  for (int i = from; t[i]; i++) {
    if (t[i] == '<' || t[i] == '(' || t[i] == '[') d++;
    if ((t[i] == ',' && !d) || (t[i] == '>' && !d)) { if (!n--) return slice((char *)t, from, i); from = i + 1; if (t[i] == '>') return 0; }
    if (t[i] == '>' || t[i] == ')' || t[i] == ']') d--;
  }
  return 0;
}
static bool has_front(const char *t, const char *with) { return !strncmp(t, with, strlen(with)); }
static bool a_map(const char *t) { return has_front(t, "Dictionary<") || has_front(t, "SortedDictionary<") || has_front(t, "IDictionary<") || has_front(t, "IReadOnlyDictionary<"); }
static char *each_of(char *t) { /* what foreach gives */
  static const char *const lists[] = {"List<", "IEnumerable<", "IList<", "ICollection<", "IReadOnlyList<", "IReadOnlyCollection<", "HashSet<", "SortedSet<", "ISet<", "Queue<", "Stack<", "LinkedList<", "IOrderedEnumerable<", 0};
  if (!(t = no_ask(t))) return 0;
  size_t n = strlen(t);
  if (n > 2 && eq(t + n - 2, "[]")) return slice(t, 0, (int)n - 2);
  if (eq(t, "string")) return "char";
  if (a_map(t)) return fmt("KeyValuePair<%s,%s>", type_arg(t, 0), type_arg(t, 1));
  if (has_front(t, "IGrouping<")) return type_arg(t, 1);
  for (int i = 0; lists[i]; i++) if (has_front(t, lists[i])) return type_arg(t, 0);
  return 0;
}
static int number_rank(const char *t) {
  static const char *const all[] = {"byte", "short", "char", "int", "uint", "long", "ulong", "float", "double", "decimal", 0};
  for (int i = 0; t && all[i]; i++) if (eq(t, all[i])) return i < 3 ? 3 : i;
  return 0;
}
static char *both_numbers(char *x, char *y) { /* int and double: double */
  static const char *const all[] = {0, 0, 0, "int", "uint", "long", "ulong", "float", "double", "decimal"};
  bool ask = (x && x[strlen(x) - 1] == '?') || (y && y[strlen(y) - 1] == '?');
  int p = number_rank(no_ask(x)), q = number_rank(no_ask(y));
  return !p || !q ? 0 : fmt("%s%s", all[p > q ? p : q], ask ? "?" : "");
}
static char *one_type(char *x, char *y) { return !x ? y : !y ? x : eq(x, y) ? x : both_numbers(x, y) ? both_numbers(x, y) : x; }
static int class_named(Words *w, const char *T) { /* where its class, struct, record or enum stands: the name. -1 */
  static struct { int id, n, most, *at; } kept_[4]; /* where class, struct and so on stand: it is asked for thousands of times */
  int q = w->id & 3;
  if (!w->id || kept_[q].id != w->id) {
    kept_[q].id = w->id;
    kept_[q].n = 0;
    for (int k = 0; k + 1 < w->n; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "record", "interface", "enum", 0})) {
      if (kept_[q].n == kept_[q].most) { kept_[q].most = kept_[q].most * 2 + 64; kept_[q].at = realloc(kept_[q].at, sizeof(int) * (size_t)kept_[q].most); if (!kept_[q].at) exit(2); }
      kept_[q].at[kept_[q].n++] = k + 1;
    }
  }
  for (int k = 0; k < kept_[q].n; k++) if (kept_[q].at[k] < w->n && same_word(w, kept_[q].at[k], T)) return kept_[q].at[k];
  return -1;
}
static char *member_type(Words *w, const char *T, const char *name, bool call) { /* of a field, a property or a function that a class of the program has */
  static const char *const marks[] = {"public", "private", "internal", "protected", "static", "readonly", "const", "virtual", "override", "abstract", "sealed", "required", "new", "volatile", "event", 0};
  int c = class_named(w, T), i = c + 1;
  if (c < 0 || same_word(w, c - 1, "enum")) return 0;
  if (sign(w, i, '(')) { /* record P(int X,int Y) */
    int z = closing(w, i, w->n);
    for (int k = i + 1; k < z && !call; k = next_comma(w, k, z) + 1) { int e = type_end(w, k, w->n); e += sign(w, e, '?'); if (e > k && same_word(w, e, name)) return close_up(part(w, k, e)); }
    i = z + 1;
  }
  char *base = sign(w, i, ':') ? word_at(w, i + 1) : 0;
  int o = i;
  while (o < w->n && !strchr("{;", w->w[o].k)) o++;
  int end = sign(w, o, '{') ? closing(w, o, w->n) : o;
  for (int k = o + 1; k < end;) {
    int s = k;
    while (in_words(w, s, marks)) s++;
    int e = whole_type(w, s, w->n);
    if (e <= s && sign(w, s, '(') && sign(w, closing(w, s, w->n) + 1, 'a')) e = closing(w, s, w->n) + 1; /* (string Name,int N) Best(){...} */
    if (e > s) e += sign(w, e, '?');
    if (e > s && same_word(w, e, "this") && eq(name, "this") && sign(w, e + 1, '[')) return close_up(part(w, s, e));
    if (e > s && sign(w, e, 'a')) for (int n = e; n < end && sign(w, n, 'a');) {
      if (same_word(w, n, name) && (sign(w, n + 1, '(') == call || (same_word(w, c - 1, "interface") && sign(w, n + 2, ')')))) return close_up(part(w, s, e)); /* string Name{get;} of an interface is Name() by now */
      if (sign(w, n + 1, '(') || sign(w, n + 1, '{') || pair(w, n + 1, "=>")) break;
      int z = find_sign(w, n, end, ';'), m = next_comma(w, n, z);
      if (m >= z) break;
      n = m + 1;
    }
    for (; k < end && !sign(w, k, ';'); k++) {
      if (strchr("([", w->w[k].k)) k = closing(w, k, end);
      if (sign(w, k, '{')) { k = closing(w, k, end); if (!sign(w, k + 1, '=') && !sign(w, k + 1, ';') && !sign(w, k + 1, ')')) break; }
    }
    k++;
  }
  return base && !eq(base, T) && class_named(w, base) != c ? member_type(w, base, name, call) : 0;
}
static char *type_of_call(Words *w, int i, const char *name) { /* the class that it is in first, then the others */
  char *own = member_type(w, class_around(w, i), name, true);
  for (int k = 0; !own && k + 1 < w->n; k++) if (in_words(w, k, (const char *const[]){"class", "struct", "record", 0}) && sign(w, k + 1, 'a')) own = member_type(w, word_at(w, k + 1), name, true);
  return own;
}
static char *lambda_gives(Words *w, int a, int b) { /* x=>x.Price: the type of what stands behind the =>. x=>{return ..;} too */
  int k = sign(w, a, '(') ? closing(w, a, b) + 1 : a + 1;
  if (k + 2 >= b || !pair(w, k, "=>")) return 0;
  if (!sign(w, k + 2, '{')) return guess(w, k + 2, b);
  for (int i = k + 2; i < b; i++) if (same_word(w, i, "return")) return guess(w, i + 1, find_sign(w, i, b, ';'));
  return 0;
}
static char *of_member(Words *w, char *t, int m, int a, int b, bool call) { /* t.m or t.m(a..b) */
  static const char *const texts[] = {"Substring", "Trim", "TrimStart", "TrimEnd", "Replace", "ToUpper", "ToLower", "ToUpperInvariant", "ToLowerInvariant", "PadLeft", "PadRight", "Insert", "Remove", "ToString", "Normalize", "hex", "base64", 0};
  static const char *const counts_[] = {"Length", "Count", "IndexOf", "LastIndexOf", "IndexOfAny", "CompareTo", "FindIndex", "FindLastIndex", "BinarySearch", "RemoveAll", "GetHashCode", "GetLength", "EnsureCapacity", 0};
  static const char *const asks[] = {"Contains", "StartsWith", "EndsWith", "Equals", "Any", "All", "Exists", "ContainsKey", "ContainsValue", "HasValue", "TryGetValue", "Remove", "Add", "TryAdd", "SequenceEqual", "IsSubsetOf", "IsSupersetOf", "Overlaps", "SetEquals", "TryPop", "TryDequeue", "TryPeek", "TrueForAll", 0};
  static const char *const same[] = {"Where", "OrderBy", "OrderByDescending", "ThenBy", "ThenByDescending", "Take", "Skip", "TakeWhile", "SkipWhile", "TakeLast", "SkipLast", "Distinct", "DistinctBy", "Reverse", "Concat", "Append", "Prepend", "Union", "Except", "Intersect", "DefaultIfEmpty", "AsEnumerable", "Order", "OrderDescending", 0};
  static const char *const one[] = {"First", "FirstOrDefault", "Last", "LastOrDefault", "Single", "SingleOrDefault", "ElementAt", "ElementAtOrDefault", "Pop", "Peek", "Dequeue", "Find", "FindLast", "MaxBy", "MinBy", 0};
  bool ask = t[strlen(t) - 1] == '?';
  t = no_ask(t);
  if (same_word(w, m, "clone")) return t;
  if (ask && !call && same_word(w, m, "Value")) return t;
  if (same_word(w, m, "ToString")) return "string";
  char *own = member_type(w, t, word_at(w, m), call), *e = each_of(t);
  if (own) return own;
  if (class_named(w, t) >= 0) return 0;
  if (has_front(t, "LinkedList<") && e && (in_words(w, m, (const char *const[]){"AddFirst", "AddLast", "AddBefore", "AddAfter", "Find", "FindLast", 0}) || (!call && in_words(w, m, (const char *const[]){"First", "Last", 0})))) return fmt("LinkedListNode<%s>", e);
  if (has_front(t, "LinkedListNode<") && !call) { char *T = fmt("%s", t + 15); T[strlen(T) - 1] = 0; if (same_word(w, m, "Value")) return T; if (in_words(w, m, (const char *const[]){"Next", "Previous", 0})) return t; }
  if (eq(t, "DateTime") || eq(t, "DateOnly")) {
    if (in_words(w, m, (const char *const[]){"Year", "Month", "Day", "Hour", "Minute", "Second", "DayOfYear", "DayNumber", 0})) return "int";
    if (in_words(w, m, (const char *const[]){"DayOfWeek", 0})) return "DayOfWeek";
    if (has_front(word_at(w, m), "Add") || (eq(t, "DateTime") && same_word(w, m, "Date"))) return t;
    return 0;
  }
  if (*t == '(' && !call) { /* (string Name,int N): .Name  .Item2 */
    Words x = words_of(fmt("%s", t));
    for (int p = 1, k = 1; p < x.n - 1; p = next_comma(&x, p, x.n - 1) + 1, k++) {
      int q = type_end(&x, p, x.n);
      q += sign(&x, q, '?');
      if (q > p && (eq(word_at(w, m), fmt("Item%d", k)) || (q < next_comma(&x, p, x.n - 1) && same_word(&x, q, word_at(w, m))))) return close_up(part(&x, p, q));
    }
    return 0;
  }
  if (eq(t, "string")) {
    if (in_words(w, m, texts)) return "string";
    if (same_word(w, m, "Split")) return "string[]";
    if (same_word(w, m, "ToCharArray")) return "char[]";
  }
  if (a_map(t)) {
    if (same_word(w, m, "Keys")) return fmt("IEnumerable<%s>", type_arg(t, 0));
    if (same_word(w, m, "Values")) return fmt("IEnumerable<%s>", type_arg(t, 1));
    if (same_word(w, m, "GetValueOrDefault") || same_word(w, m, "get")) return type_arg(t, 1);
  }
  if ((has_front(t, "KeyValuePair<") || has_front(t, "IGrouping<")) && same_word(w, m, "Key")) return type_arg(t, 0);
  if (has_front(t, "KeyValuePair<")) return same_word(w, m, "Value") ? type_arg(t, 1) : 0;
  if (in_words(w, m, counts_)) return "int";
  if (in_words(w, m, asks)) return "bool";
  if (eq(t, "StringBuilder")) return "StringBuilder";
  if (eq(t, "Match") || eq(t, "Group")) return same_word(w, m, "Value") || same_word(w, m, "named") ? "string" : same_word(w, m, "Success") ? "bool" : same_word(w, m, "Index") ? "int" : 0;
  if (!e || !call) return 0;
  if (in_words(w, m, same)) return fmt("IEnumerable<%s>", e);
  if (in_words(w, m, one)) return e;
  if (in_words(w, m, (const char *const[]){"ToList", "FindAll", "GetRange", 0})) return fmt("List<%s>", e);
  if (same_word(w, m, "ToArray")) return fmt("%s[]", e);
  if (same_word(w, m, "toReversed")) return fmt("List<%s>", e);
  if (same_word(w, m, "chunks")) return fmt("List<%s[]>", e);
  if (same_word(w, m, "ToHashSet")) return fmt("HashSet<%s>", e);
  if (same_word(w, m, "Average")) return "double";
  if (in_words(w, m, (const char *const[]){"Sum", "Max", "Min", 0})) return a >= b ? e : lambda_gives(w, a, b);
  if (same_word(w, m, "Aggregate")) return next_comma(w, a, b) < b ? guess(w, a, next_comma(w, a, b)) : e;
  char *g = in_words(w, m, (const char *const[]){"Select", "SelectMany", "GroupBy", "ToDictionary", "ToLookup", 0}) && a < b ? lambda_gives(w, a, next_comma(w, a, b)) : 0;
  if (!g) return 0;
  if (same_word(w, m, "Select")) return fmt("IEnumerable<%s>", g);
  if (same_word(w, m, "SelectMany")) return each_of(g) ? fmt("IEnumerable<%s>", each_of(g)) : 0;
  int second = next_comma(w, a, b);
  if (second < b && !(e = lambda_gives(w, second + 1, next_comma(w, second + 1, b)))) return 0;
  return same_word(w, m, "GroupBy") ? fmt("IEnumerable<IGrouping<%s,%s>>", g, e) : same_word(w, m, "ToDictionary") ? fmt("Dictionary<%s,%s>", g, e) : 0;
}
static char *of_library_type(Words *w, int t, int m, int a, int b) { /* int.Parse(s)  Math.Max(a,b) */
  bool call = sign(w, m + 1, '(');
  char *T = word_at(w, t);
  if (number_rank(T) || in_words(w, t, (const char *const[]){"Int32", "Int64", "Double", 0})) {
    if (eq(T, "char")) return has_front(word_at(w, m), "Is") ? "bool" : has_front(word_at(w, m), "To") ? same_word(w, m, "ToString") ? "string" : "char" : 0;
    return has_front(word_at(w, m), "Is") || same_word(w, m, "TryParse") ? "bool" : eq(T, "Int32") ? "int" : eq(T, "Int64") ? "long" : eq(T, "Double") ? "double" : T;
  }
  if (eq(T, "string") || eq(T, "String")) return has_front(word_at(w, m), "Is") || same_word(w, m, "Equals") ? "bool" : has_front(word_at(w, m), "Compare") ? "int" : "string";
  if (eq(T, "bool")) return same_word(w, m, "Parse") ? "bool" : 0;
  if (eq(T, "Math")) {
    if (in_words(w, m, (const char *const[]){"Max", "Min", "Clamp", 0}) && call) return both_numbers(guess(w, a, next_comma(w, a, b)), guess(w, next_comma(w, a, b) + 1, next_comma(w, next_comma(w, a, b) + 1, b)));
    if (same_word(w, m, "Abs")) return guess(w, a, b);
    char *in = in_words(w, m, (const char *const[]){"Round", "Floor", "Ceiling", "Truncate", 0}) ? guess(w, a, next_comma(w, a, b)) : 0;
    return same_word(w, m, "Sign") ? "int" : same_word(w, m, "DivRem") || same_word(w, m, "BigMul") ? 0 : in && eq(in, "decimal") ? in : "double";
  }
  if (eq(T, "Convert")) return same_word(w, m, "ToInt32") ? "int" : same_word(w, m, "ToInt64") ? "long" : same_word(w, m, "ToDouble") ? "double" : same_word(w, m, "ToString") ? "string" : same_word(w, m, "ToChar") ? "char" : same_word(w, m, "ToBoolean") ? "bool" : 0;
  if (eq(T, "File")) return same_word(w, m, "ReadAllText") ? "string" : same_word(w, m, "ReadAllLines") ? "string[]" : same_word(w, m, "ReadLines") ? "IEnumerable<string>" : same_word(w, m, "Exists") ? "bool" : 0;
  if (eq(T, "Path")) return "string";
  if (eq(T, "Regex")) return same_word(w, m, "Matches") ? "List<Match>" : same_word(w, m, "Match") ? "Match" : same_word(w, m, "IsMatch") ? "bool" : same_word(w, m, "Split") ? "string[]" : same_word(w, m, "Replace") || same_word(w, m, "Escape") ? "string" : 0;
  if (eq(T, "Enumerable")) { char *in = same_word(w, m, "Repeat") ? guess(w, a, next_comma(w, a, b)) : 0; return same_word(w, m, "Range") ? "IEnumerable<int>" : in ? fmt("IEnumerable<%s>", in) : 0; }
  if (eq(T, "Environment")) return same_word(w, m, "NewLine") ? "string" : 0;
  if (eq(T, "Console")) return same_word(w, m, "ReadLine") ? "string" : 0;
  return 0;
}
static int second_told(Words *w, int d) { /* int b=f(),a=g(); at the a: where the int stands. 0: something else */
  int s = d - 1;
  if (!sign(w, s, ',') || !strchr("=;,", w->w[d + 1].k)) return 0;
  for (int deep = 0; s > 0; s--) { if (strchr(")]}", w->w[s].k)) { if (sign(w, s, '}') && !deep && sign(w, s + 1, 'a')) break; deep++; } else if (strchr("([{", w->w[s].k)) { if (deep-- == 0) break; } else if (sign(w, s, ';') && !deep) break; }
  if (sign(w, s, '(') && !same_word(w, s - 1, "for")) return 0;
  s++;
  while (in_words(w, s, (const char *const[]){"private", "public", "static", "readonly", "internal", 0})) s++;
  int e = type_end(w, s, w->n);
  e += sign(w, e, '?');
  return e > s && e < d && sign(w, e, 'a') && (sign(w, e + 1, '=') || sign(w, e + 1, ',')) && !in_words(w, s, (const char *const[]){"return", "new", "case", 0}) ? s : 0;
}
static int whole_type(Words *w, int i, int end) { /* type_end, and List<(string,int)> too */
  int e = type_end(w, i, end);
  if (e > i || !sign(w, i, 'a') || !sign(w, i + 1, '<')) return e;
  int k = i + 1;
  for (int d = 0; k < end; k++) { if (sign(w, k, '<')) d++; else if (sign(w, k, '>')) { if (--d == 0) break; } else if (!strchr("a,.()[]?", w->w[k].k)) return i; }
  if (k++ >= end) return i;
  while (sign(w, k, '[') && sign(w, k + 1, ']')) k += 2;
  return k;
}
static int told_before(Words *w, int i, const char *name) { /* said_before, and int[] a, List<int> a, too */
  static const char *const no[] = {"return", "in", "new", "else", "case", "await", "is", "throw", "goto", "and", "or", "not", "when", "yield", "out", "ref", 0};
  for (int d = i - 1; d > 0; d--) {
    if (sign(w, d, '}')) { int deep = 1; while (d > 0 && deep) { d--; deep += sign(w, d, '}') ? 1 : sign(w, d, '{') ? -1 : 0; } continue; }
    if (d > 2 && same_word(w, d, name) && in_words(w, d - 2, (const char *const[]){"case", "is", 0}) && sign(w, d - 1, 'a') && !in_words(w, d - 1, no)) return d; /* case IfNode i:  x is IfNode i&&... */
    if (!same_word(w, d, name) || !(strchr("=;,)", w->w[d + 1].k) || same_word(w, d + 1, "in")) || pair(w, d + 1, "==") || pair(w, d + 1, "=>")) continue;
    if (sign(w, d - 1, ',') && second_told(w, d)) return d;
    int p = d - 1 - (sign(w, d - 1, '?') && strchr("a]>", w->w[d - 2].k) != 0);
    if (sign(w, p, 'a') && !in_words(w, p, no) && (p == d - 1 || strchr("(,;{}", w->w[p - 1].k) || in_words(w, p - 1, (const char *const[]){"out", "const", "readonly", "static", "private", "public", 0}))) return d;
    if (sign(w, p, ']') && (sign(w, p - 1, '[') || (sign(w, p - 1, ',') && sign(w, p - 2, '[')))) return d;
    if (sign(w, p, '>')) { int a = p, deep = 0; for (; a > 0 && strchr("a<>,.[]?()", w->w[a].k); a--) { if (sign(w, a, '>')) deep++; if (sign(w, a, '<') && --deep == 0) break; } if (sign(w, a, '<') && !deep && whole_type(w, a - 1, w->n) == p + 1) return d; }
  }
  return 0;
}
static char *of_name(Words *w, int i) { return of_named(w, i, word_at(w, i)); }
static char *of_named(Words *w, int i, char *N) { /* the variable, the parameter, the field that has this name at i */
  for (int k = i; k > 1; k--) { /* xs.Where(x=>x.A)  xs.Aggregate((a,b)=>a+b) */
    if (!same_word(w, k, N)) continue;
    int o = k - 1, second = 0;
    if (!pair(w, k + 1, "=>")) {
      if (sign(w, k + 1, ')') && pair(w, k + 2, "=>") && sign(w, k - 1, ',') && sign(w, k - 3, '(')) { o = k - 4; second = 2; }
      else if (sign(w, k + 1, ',') && sign(w, k + 3, ')') && pair(w, k + 4, "=>") && sign(w, k - 1, '(')) { o = k - 2; second = 1; }
      else if (sign(w, k + 1, ')') && pair(w, k + 2, "=>") && sign(w, k - 1, '(')) o = k - 2;
      else continue;
    }
    int first = o;
    for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{", w->w[o].k) && d-- == 0) break; }
    if (o < 2 || !sign(w, o, '(') || closing(w, o, w->n) <= i || !sign(w, o - 1, 'a') || !of_it(w, o - 1)) continue;
    int last = next_comma(w, second == 1 ? k + 4 : sign(w, k + 1, ')') ? k + 2 : k, closing(w, o, w->n));
    if (last < i) continue;
    int s = value_start(w, o - 2);
    if (s < 0) return 0;
    if (sign(w, s - 1, ']') || same_word(w, s - 1, "new")) return 0;
    char *e = each_of(guess(w, s, o - 2));
    if (second == 2 && in_words(w, o - 1, (const char *const[]){"Select", "Where", "SelectMany", "TakeWhile", "SkipWhile", 0})) return "int";
    if (second == 1 && same_word(w, o - 1, "Aggregate") && first > o) return guess(w, o + 1, next_comma(w, o + 1, closing(w, o, w->n)));
    if (second == 2 && same_word(w, o - 1, "Zip")) return each_of(guess(w, o + 1, next_comma(w, o + 1, closing(w, o, w->n))));
    return e;
  }
  int d = told_before(w, i, N);
  for (int k = i - 1; k > d && k > 2; k--) if (same_word(w, k, N) && ((sign(w, k - 1, '(') && sign(w, k + 1, ',') && sign(w, k + 3, ')') && same_word(w, k + 4, "in")) || (sign(w, k + 1, ')') && sign(w, k - 1, ',') && sign(w, k - 3, '(') && same_word(w, k + 2, "in")))) { /* foreach(var (k,v) in m) */
    bool key = sign(w, k - 1, '(');
    int in = key ? k + 4 : k + 2, o = in;
    for (int deep = 0; o > 0; o--) { if (sign(w, o, ')')) deep++; if (sign(w, o, '(') && deep-- == 0) break; }
    int z = closing(w, o, w->n), body = statement_end(w, z + 1, w->n);
    if (i >= body) continue;
    char *e = each_of(guess(w, in + 1, z));
    if (e && *e == '(') { /* (string,int)  (string Name,int N) */
      Words x = words_of(fmt("%s", e));
      int m = next_comma(&x, 1, x.n - 1), p = key ? 1 : m + 1, q = type_end(&x, p, x.n);
      return m < x.n - 1 && next_comma(&x, m + 1, x.n - 1) == x.n - 1 && q > p ? close_up(part(&x, p, q)) : 0;
    }
    return e && has_front(e, "KeyValuePair<") ? type_arg(e, !key) : 0;
  }
  for (int k = i - 1; k > d && k > 2; k--) { /* foreach(var (name,n,total) in list): three and more */
    if (!same_word(w, k, N) || !(sign(w, k - 1, '(') || sign(w, k - 1, ',')) || !(sign(w, k + 1, ')') || sign(w, k + 1, ','))) continue;
    int o = k - 1, at = 0, z = k + 1;
    while (o > 0 && (sign(w, o, ',') || sign(w, o, 'a'))) { at += sign(w, o, ','); o--; }
    while (z < w->n && (sign(w, z, ',') || sign(w, z, 'a'))) z++;
    if (!sign(w, o, '(') || !same_word(w, o - 1, "var") || !sign(w, o - 2, '(') || !same_word(w, o - 3, "foreach") || !sign(w, z, ')') || !same_word(w, z + 1, "in")) continue;
    int c = closing(w, o - 2, w->n);
    if (i >= statement_end(w, c + 1, w->n)) continue;
    char *e = each_of(guess(w, z + 2, c));
    if (!e || *e != '(') return 0;
    Words x = words_of(fmt("%s", e));
    int p = 1, end = x.n - 1, m;
    for (int q = 0; q < at; q++) { m = next_comma(&x, p, end); if (m >= end) return 0; p = m + 1; }
    int q = whole_type(&x, p, end);
    return q > p ? close_up(part(&x, p, q)) : 0;
  }
  if (d > 0 && sign(w, d - 1, ',')) { int s = second_told(w, d), e = type_end(w, s, w->n); if (s) return close_up(part(w, s, e + sign(w, e, '?'))); }
  if (d > 0) {
    int s = d - 1 - sign(w, d - 1, '?');
    if (!same_word(w, s, "var")) {
      int a = d - 1;
      for (; a > 0 && (!strchr("(,;{}:", w->w[a].k) || (sign(w, a, ',') && strchr("[,", w->w[a - 1].k) && strchr("],", w->w[a + 1].k))); a--) if (sign(w, a, '>')) for (int deep = 0; a > 0; a--) { if (sign(w, a, '>')) deep++; if (sign(w, a, '<') && --deep == 0) break; }
      a++;
      while (in_words(w, a, (const char *const[]){"out", "ref", "in", "this", "params", "const", "is", "case", "private", "public", "internal", "protected", "static", "readonly", "volatile", "required", 0})) a++;
      for (int k = a; k < d; k++) if (same_word(w, k, "is")) a = k + 1;
      int e = whole_type(w, a, w->n);
      return e > a && e + sign(w, e, '?') == d ? close_up(part(w, a, d)) : 0;
    }
    if (sign(w, d + 1, '=')) { int z = find_sign(w, d, w->n, ';'); return z < i ? guess(w, d + 2, z) : 0; }
    if (same_word(w, d + 1, "in")) { int o = s - 1; return sign(w, o, '(') ? each_of(guess(w, d + 2, closing(w, o, w->n))) : 0; }
    if (same_word(w, s - 1, "out")) {
      int o = s - 2;
      for (int deep = 0; o > 0; o--) { if (sign(w, o, ')')) deep++; if (sign(w, o, '(') && deep-- == 0) break; }
      if (sign(w, o - 1, 'a') && sign(w, o, '(') && (!of_it(w, o - 1) || !in_words(w, o - 1, (const char *const[]){"TryParse", "TryGetValue", "TryPop", "TryDequeue", "TryPeek", 0}))) { /* Known(s,out var n), where Known is a function of the program: what stands there in it */
        int nth = 0, c = closing(w, o, w->n);
        for (int k = o + 1; k < s; k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, c); else if (sign(w, k, ',')) nth++; }
        for (int k = 1; k + 2 < w->n; k++) {
          if (!same_word(w, k, word_at(w, o - 1)) || !sign(w, k + 1, '(') || of_it(w, k) || !(sign(w, k - 1, 'a') || shuts_type(w, k - 1)) || in_words(w, k - 1, (const char *const[]){"return", "in", "is", "and", "or", "not", "else", "await", 0})) continue;
          int z = closing(w, k + 1, w->n), p = k + 2;
          for (int m = 0; m < nth && p < z; m++) p = comma_between(w, p, z) + 1;
          if (p >= z || !same_word(w, p, "out")) continue;
          int e = whole_type(w, p + 1, z);
          return e > p + 1 ? close_up(part(w, p + 1, e + sign(w, e, '?'))) : 0;
        }
      }
      if (!sign(w, o - 1, 'a') || !of_it(w, o - 1)) return 0;
      if (same_word(w, o - 1, "TryParse")) return number_rank(word_at(w, o - 3)) ? word_at(w, o - 3) : 0;
      int v = value_start(w, o - 2);
      char *of = v >= 0 ? no_ask(guess(w, v, o - 2)) : 0;
      return !of ? 0 : same_word(w, o - 1, "TryGetValue") && a_map(of) ? type_arg(of, 1) : in_words(w, o - 1, (const char *const[]){"TryPop", "TryDequeue", "TryPeek", 0}) ? each_of(of) : 0;
    }
    return 0;
  }
  char *m = member_type(w, class_around(w, i), N, false);
  for (int k = i - 1; k > 3 && !m; k--) if (same_word(w, k, N) && sign(w, k - 1, '}') && sign(w, k - 2, '{') && same_word(w, k - 3, "is")) { /* reader.ReadLine() is { } raw */
    int s = value_start(w, k - 3);
    char *of = s < 0 ? 0 : guess(w, s, k - 3);
    return of ? no_ask(of) : 0;
  }
  return m;
}
static char *of_chain(Words *w, int a, int b) { /* a.b(c)[d]?.e */
  char *t = 0;
  int i = a + 1;
  bool ask = false;
  if (sign(w, a, '"')) t = "string";
  else if (sign(w, a, '\'')) t = "char";
  else if (sign(w, a, '0')) {
    char *n = word_at(w, a);
    bool hex = n[0] == '0' && (n[1] == 'x' || n[1] == 'b');
    size_t l = strlen(n);
    t = !hex && strpbrk(n, "mM") ? "decimal" : !hex && strpbrk(n, "fF") ? "float" : !hex && strpbrk(n, ".eEdD") ? "double" : strpbrk(n, "uU") ? strpbrk(n, "lL") ? "ulong" : "uint" : strpbrk(n, "lL") || strtoull(n, 0, 0) > 2147483647 || l > 12 ? "long" : "int";
    if (sign(w, a + 1, '.') && sign(w, a + 2, '0') && w->w[a + 1].to == w->w[a + 2].from) { t = strpbrk(word_at(w, a + 2), "mM") ? "decimal" : strpbrk(word_at(w, a + 2), "fF") ? "float" : "double"; i = a + 3; }
  } else if (sign(w, a, '(')) { int c = closing(w, a, b); if (c >= b) return 0; t = guess(w, a + 1, c); i = c + 1; }
  else if (same_word(w, a, "new")) {
    if (sign(w, a + 1, '[')) { int c = closing(w, a + 3, b); char *e = sign(w, a + 3, '{') ? guess(w, a + 4, next_comma(w, a + 4, c)) : 0; t = e ? fmt("%s[]", e) : 0; i = c + 1; }
    else {
      int e = whole_type(w, a + 1, b);
      if (e <= a + 1 && sign(w, a + 1, '(') && sign(w, closing(w, a + 1, b) + 1, '[')) e = closing(w, a + 1, b) + 1; /* new (int A,string B)[]{...} */
      if (e <= a + 1) return 0;
      e += sign(w, e, '?') && sign(w, e + 1, '['); /* new double?[]{1.5,null} */
      t = close_up(part(w, a + 1, e));
      if (sign(w, e, '[')) { int c = closing(w, e, b), n = 1; for (int k = next_comma(w, e + 1, c); k < c; k = next_comma(w, k + 1, c)) n++; t = fmt("%s[%s]", t, n == 1 ? "" : n == 2 ? "," : ",,"); e = c + 1; while (sign(w, e, '[') && sign(w, e + 1, ']')) { t = fmt("%s[]", t); e += 2; } }
      if (sign(w, e, '(')) e = closing(w, e, b) + 1;
      if (sign(w, e, '{')) e = closing(w, e, b) + 1;
      i = e;
    }
  } else if (same_word(w, a, "true") || same_word(w, a, "false")) t = "bool";
  else if (same_word(w, a, "this")) t = class_around(w, a);
  else if (same_word(w, a, "nameof")) { t = "string"; i = closing(w, a + 1, b) + 1; }
  else if (sign(w, a, 'a')) {
    if (sign(w, a + 1, '(')) { t = type_of_call(w, a, word_at(w, a)); i = closing(w, a + 1, b) + 1; }
    else if ((t = of_name(w, a))) i = a + 1;
    else if (sign(w, a + 1, '.') && sign(w, a + 2, 'a')) {
      bool call = sign(w, a + 3, '(');
      int c = call ? closing(w, a + 3, b) : a + 2, k = class_named(w, word_at(w, a));
      t = k >= 0 && same_word(w, k - 1, "enum") ? word_at(w, a) : k >= 0 ? member_type(w, word_at(w, a), word_at(w, a + 2), call) : of_library_type(w, a, a + 2, a + 4, c);
      i = c + 1;
    }
  }
  while (t && i < b) {
    if (sign(w, i, '!')) { i++; continue; }
    if (sign(w, i, '?') && strchr(".[", w->w[i + 1].k)) { ask = true; i++; continue; }
    if (sign(w, i, '[')) {
      int c = closing(w, i, b);
      char *of = no_ask(t);
      size_t n = strlen(of);
      bool range = false;
      for (int k = i + 1; k < c; k++) range |= pair(w, k, "..");
      t = range ? of : a_map(of) ? type_arg(of, 1) : n > 3 && eq(of + n - 3, "[,]") ? slice(of, 0, (int)n - 3) : each_of(of) ? each_of(of) : member_type(w, of, "this", false);
      i = c + 1;
      continue;
    }
    if (!sign(w, i, '.') || !sign(w, i + 1, 'a')) return 0;
    int m = i + 1, o = m + 1;
    if (sign(w, o, '<')) { int z = type_end(w, m, b); if (sign(w, z, '(')) o = z; }
    bool call = sign(w, o, '(');
    int c = call ? closing(w, o, b) : m;
    char *was = t;
    t = of_member(w, t, m, o + 1, c, call);
    if (!t && call && class_named(w, was) < 0 && written_here(w, word_at(w, m))) t = type_of_call(w, m, word_at(w, m)); /* static int Twice(this int n) */
    i = c + 1;
  }
  return t && ask && (number_rank(t) || eq(t, "bool")) ? fmt("%s?", t) : t;
}
static char *guess_in(Words *w, int a, int b) {
  if (a >= b) return 0;
  while (sign(w, a, '(') && closing(w, a, b) == b - 1) { if (next_comma(w, a + 1, b - 1) < b - 1) return 0; a++; b--; }
  if (same_word(w, a, "null") || same_word(w, a, "default") || same_word(w, a, "await") || same_word(w, a, "throw")) return 0;
  if (pair(w, a + 1, "=>") || (sign(w, a, '(') && pair(w, closing(w, a, b) + 1, "=>"))) return 0;
  int ask = 0, els = 0, null_ = 0, yes = 0, sum = 0, mul = 0, bits_ = 0, shift = 0, deep = 0;
  for (int i = a; i < b; i++) {
    char k = w->w[i].k;
    if (strchr("([{", k)) { i = closing(w, i, b); continue; }
    if (k == '<' && sign(w, i - 1, 'a')) { int z = whole_type(w, i - 1, b); if (z > i && (z >= b || strchr("({[.)", w->w[z].k))) { i = z - 1; continue; } }
    bool behind = i > a && (strchr("a0)]}\"'", w->w[i - 1].k)) && !in_words(w, i - 1, (const char *const[]){"is", "as", "and", "or", "not", 0});
    if (k == '?') {
      if (sign(w, i + 1, '?')) { if (!null_) null_ = i; i++; continue; }
      if (sign(w, i + 1, '.') || (sign(w, i + 1, '[') && i + 1 == w->w[i].to)) continue;
      if (sign(w, i + 1, '[') && same_word(w, i - 2, "new")) continue; /* new double?[]{1.5,null} */
      if (!deep++ && !ask) ask = i;
      continue;
    }
    if (k == ':' && deep) { if (!--deep && !els) els = i; continue; }
    if (deep) continue;
    if (pair(w, i, "&&") || pair(w, i, "||")) { yes = i; i++; continue; }
    if (pair(w, i, "<<") || pair(w, i, ">>")) { shift = i; i++; continue; }
    if (pair(w, i, "==") || pair(w, i, "!=") || pair(w, i, "<=") || pair(w, i, ">=")) { yes = i; i++; continue; }
    if ((k == '<' || k == '>') || same_word(w, i, "is")) { yes = i; continue; }
    if (same_word(w, i, "as")) return type_end(w, i + 1, b) > i + 1 ? close_up(part(w, i + 1, type_end(w, i + 1, b))) : 0;
    if (!behind) continue;
    if (k == '+' || k == '-') sum = i;
    if (k == '*' || k == '/' || k == '%') mul = i;
    if (k == '&' || k == '|' || k == '^') bits_ = i;
  }
  if (ask) return els ? one_type(guess(w, ask + 1, els), guess(w, els + 1, b)) : 0;
  if (null_) { char *l = guess(w, a, null_), *r = guess(w, null_ + 2, b); return l ? r && r[strlen(r) - 1] != '?' ? no_ask(l) : l : r; }
  if (yes) return "bool";
  if (bits_) { char *l = guess(w, a, bits_), *r = guess(w, bits_ + 1, b); return l && eq(l, "bool") ? l : l && class_named(w, l) >= 0 ? l : both_numbers(l, r); }
  if (shift) { char *l = guess(w, a, shift); return both_numbers(l, l); }
  if (sum) {
    char *l = guess(w, a, sum), *r = guess(w, sum + 1, b);
    if (sign(w, sum, '+') && ((l && eq(l, "string")) || (r && eq(r, "string")))) return "string";
    char *n = both_numbers(l, r), *op = l && class_named(w, no_ask(l)) >= 0 ? l : r;
    return n ? n : op && class_named(w, no_ask(op)) >= 0 && (strstr(w->s, "operator") || strstr(w->s, " op_")) ? operator_gives(w, no_ask(op), sum) : 0;
  }
  if (mul) { char *l = guess(w, a, mul), *r = guess(w, mul + 1, b), *n = both_numbers(l, r), *op = l && class_named(w, no_ask(l)) >= 0 ? l : r; if ((l && !r && eq(no_ask(l), "decimal")) || (r && !l && eq(no_ask(r), "decimal"))) return "decimal"; return n ? n : op && class_named(w, no_ask(op)) >= 0 && (strstr(w->s, "operator") || strstr(w->s, " op_")) ? operator_gives(w, no_ask(op), mul) : 0; }
  if (sign(w, a, '!')) return "bool";
  if (strchr("-+~", w->w[a].k)) { char *t = guess(w, a + 1, b); return t && class_named(w, t) >= 0 ? t : both_numbers(t, t); }
  if (sign(w, a, '(')) { /* (double)x */
    int c = closing(w, a, b), e = type_end(w, a + 1, w->n);
    if (c + 1 < b && e > a + 1 && e + sign(w, e, '?') == c && strchr("a0(\"'-", w->w[c + 1].k)) return close_up(part(w, a + 1, c));
  }
  return of_chain(w, a, b);
}
static char *guess(Words *w, int a, int b) {
  if (guess_deep > 24) return 0;
  if (same_word(w, a, "Decimal") && sign(w, a + 1, '.') && in_words(w, a + 2, (const char *const[]){"SumOf", "AverageOf", "MaxOf", "MinOf", 0}) && sign(w, a + 3, '(') && closing(w, a + 3, b + 1) == b - 1) return "decimal"; /* dec_change was here */
  if (b - 2 > a && of_it(w, b - 1) && !(sign(w, a, '(') && closing(w, a, b) == a + 2) && in_words(w, b - 1, (const char *const[]){"TotalDays", "TotalHours", "TotalMinutes", "TotalSeconds", "TotalMilliseconds", 0}) && !own_field(w, word_at(w, b - 1))) return "double"; /* (to-from).TotalHours */
  guess_deep++;
  if (b - 1 > a + 3 && sign(w, a, '(') && sign(w, b - 2, '}') && closing(w, a, b) == b - 1 && same_word(w, opens_at(w, b - 3) - 1, "with")) { a++; b--; }
  int with_ = b - 1 > a + 2 && sign(w, b - 1, '}') ? opens_at(w, b - 2) - 1 : -1; /* p with{X=1} is what p is */
  char *t = with_ > a && same_word(w, with_, "with") ? guess_in(w, a, with_) : guess_in(w, a, b);
  guess_deep--;
  if ((!t || !*t) && b - 1 > a + 2 && sign(w, b - 1, ')')) { /* m.Groups[2].Value.Split(' '): what is in front of it does not matter */
    int o = opens_at(w, b - 2);
    if (o > a + 2 && same_word(w, o - 1, "Split") && of_it(w, o - 1) && value_start(w, o - 2) == a && !word_in(w, a, o - 1, "Regex") && !own_way(w, "Split")) return "string[]";
  }
  if ((!t || !*t) && b - 5 >= a && sign(w, b - 1, ')') && sign(w, b - 2, '(') && in_words(w, b - 3, (const char *const[]){"ReadLine", "ReadToEnd", 0}) && of_it(w, b - 3) && value_start(w, b - 4) == a && !own_way(w, word_at(w, b - 3))) return "string"; /* of a StringReader, a StreamReader */
  if ((!t || !*t) && b - 6 > a && same_word(w, b - 1, "Value") && of_it(w, b - 1) && sign(w, b - 3, ']') && opens_at(w, b - 4) > a && same_word(w, opens_at(w, b - 4) - 1, "Groups")) return "string"; /* m.Groups[2].Value */
  return t && *t ? t : 0;
}
static char *no_nameless(Words *w) { /* new{Word=g.Key,N=g.Count()}: record Made1(string Word,int N) */
  for (int i = 0; i + 2 < w->n; i++) {
    if (!same_word(w, i, "new") || !sign(w, i + 1, '{')) continue;
    int c = closing(w, i + 1, w->n);
    Buf has = {0}, gives = {0};
    put(&has, "");
    put(&gives, "");
    bool well = c < w->n && c > i + 2;
    for (int k = i + 2; k < c && well;) {
      int e = next_comma(w, k, c), v = sign(w, k, 'a') && sign(w, k + 1, '=') && !pair(w, k + 1, "==") && !pair(w, k + 1, "=>") ? k + 2 : k;
      char *T = guess(w, v, e);
      if (!T || (v == k && !sign(w, e - 1, 'a'))) well = false;
      else { put(&has, fmt("%s%s %s", *has.p ? "," : "", T, word_at(w, v > k ? k : e - 1))); put(&gives, fmt("%s%s", *gives.p ? "," : "", part(w, v, e))); }
      k = e + 1;
    }
    if (!well) continue;
    char *name = 0;
    for (int k = 0; k + 2 < w->n && !name; k++) if (same_word(w, k, "record") && has_front(word_at(w, k + 1), "Made") && sign(w, k + 2, '(') && eq(close_up(part(w, k + 3, closing(w, k + 2, w->n))), close_up(has.p))) name = word_at(w, k + 1);
    bool new_ = !name;
    for (int q = 1; !name; q++) if (!anywhere(w, 0, w->n, fmt("Made%d", q))) name = fmt("Made%d", q);
    nhabits = 0;
    cut_words(w, i, c + 1, fmt("new %s(%s)", name, gives.p));
    char *text = with_habits(w->s);
    return new_ ? fmt("%s\nrecord %s(%s);\n", text, name, has.p) : text;
  }
  return 0;
}
typedef struct { char *row, *x, *names[16]; int n; } Rows; /* the variables of a query. more than one: they stand in a row, new{a,b} */
static char *in_row(Rows *q, char *code) { if (q->row) for (int k = 0; k < q->n; k++) code = named_anew(code, q->names[k], fmt("%s.%s", q->row, q->names[k])); return code; }
static char *row_with(Rows *q, char *more) { Buf b = {0}; put(&b, "new{"); for (int k = 0; k < q->n; k++) put(&b, q->row ? fmt("%s.%s,", q->row, q->names[k]) : fmt("%s,", q->names[k])); put(&b, more); put(&b, "}"); return b.p; }
static char *no_query(Words *w) { /* from i in xs where i.A>1 orderby i.B select i.C: xs.Where(i=>i.A>1).OrderBy(i=>i.B).Select(i=>i.C) */
  static const char *const parts_[] = {"where", "orderby", "select", "group", "from", "let", "join", "into", 0};
  for (int i = 1; i + 4 < w->n; i++) {
    if (!same_word(w, i, "from") || !sign(w, i + 1, 'a') || !same_word(w, i + 2, "in")) continue;
    int o = i - 1;
    char *x = word_at(w, i + 1);
    Rows q = {.x = x, .names = {x}, .n = 1};
    for (int d = 0; o > 0; o--) { if (strchr(")]}", w->w[o].k)) d++; if (strchr("([{;=,", w->w[o].k) && !d) break; if (strchr("([{", w->w[o].k)) d--; }
    int end = strchr("([{", w->w[o].k) ? closing(w, o, w->n) : w->n, k = i + 3;
    Buf t = {0};
    bool well = true, over = false;
    int from = k;
    #define NEXT_PART() for (; k < end && !sign(w, k, ';') && !in_words(w, k, parts_); k++) { if (strchr("([{", w->w[k].k)) k = closing(w, k, end); else if (sign(w, k, ',') && end < w->n && !order) break; }
    bool order = false;
    NEXT_PART();
    put(&t, k == from + 1 || path_end(w, from) == k - 1 ? part(w, from, k) : fmt("(%s)", part(w, from, k)));
    while (well && !over && in_words(w, k, parts_)) {
      int p = k++;
      from = k;
      order = same_word(w, p, "orderby");
      NEXT_PART();
      if (same_word(w, p, "where")) put(&t, fmt(".Where(%s=>%s)", x, in_row(&q, part(w, from, k))));
      else if (order) {
        for (int a = from; a < k;) { int e = next_comma(w, a, k), z = e; bool down = same_word(w, e - 1, "descending"); if (down || same_word(w, e - 1, "ascending")) z--; put(&t, fmt(".%s%s(%s=>%s)", a == from ? "OrderBy" : "ThenBy", down ? "Descending" : "", x, in_row(&q, part(w, a, z)))); a = e + 1; }
      } else if (same_word(w, p, "select")) { if (!(k == from + 1 && same_word(w, from, x))) put(&t, fmt(".Select(%s=>%s)", x, in_row(&q, part(w, from, k)))); over = true; }
      else if (same_word(w, p, "group")) {
        int by = from;
        while (by < k && !same_word(w, by, "by")) by++;
        if (by >= k) well = false;
        else { put(&t, by == from + 1 && same_word(w, from, x) ? fmt(".GroupBy(%s=>%s)", x, part(w, by + 1, k)) : fmt(".GroupBy(%s=>%s,%s=>%s)", x, in_row(&q, part(w, by + 1, k)), x, in_row(&q, part(w, from, by)))); over = true; }
      } else if (same_word(w, p, "let") && sign(w, from, 'a') && sign(w, from + 1, '=') && q.n < 16) { /* let n=i.A*2: a row of i and n */
        char *V = word_at(w, from);
        put(&t, fmt(".Select(%s=>%s)", x, row_with(&q, fmt("%s=%s", V, in_row(&q, part(w, from + 2, k))))));
        q.names[q.n++] = V;
        x = q.row = q.row ? q.row : free_name(w, "row_");
      } else if ((same_word(w, p, "from") || same_word(w, p, "join")) && sign(w, from, 'a') && same_word(w, from + 1, "in") && q.n < 16) {
        char *V = word_at(w, from), *how = 0, *also = V;
        bool joins = same_word(w, p, "join");
        int on = from + 2, is = 0;
        while (joins && on < k && !same_word(w, on, "on")) on++;
        for (is = on; joins && is < k && !same_word(w, is, "equals"); ) is++;
        if (joins && is >= k) { well = false; break; }
        if (!joins) how = fmt(value_end(w, from + 2, k) == k ? ".SelectMany(%s=>%s.Select(" : ".SelectMany(%s=>(%s).Select(", x, in_row(&q, part(w, from + 2, k)));
        else if (same_word(w, k, "into")) { /* all of them that fit */
          also = word_at(w, k + 1);
          k += 2;
          put(&t, fmt(".Select(%s=>%s)", x, row_with(&q, fmt("%s=%s.Where(%s=>%s==%s).ToList()", also, part(w, from + 2, on), V, part(w, is + 1, k - 2), in_row(&q, part(w, on + 1, is))))));
        } else how = fmt(".Join(%s,%s=>%s,%s=>%s", part(w, from + 2, on), x, in_row(&q, part(w, on + 1, is)), V, part(w, is + 1, k));
        if (how) {
          int e = k + 1;
          if (same_word(w, k, "select")) { p = k++; int f2 = k; order = false; NEXT_PART(); e = k; k = f2 - 1; if (!same_word(w, e, "into")) { put(&t, joins ? fmt("%s,(%s,%s)=>%s)", how, x, V, in_row(&q, part(w, f2, e))) : fmt("%s%s=>%s))", how, V, in_row(&q, part(w, f2, e)))); k = e; over = true; continue; } }
          put(&t, joins ? fmt("%s,(%s,%s)=>%s)", how, x, V, row_with(&q, V)) : fmt("%s%s=>%s))", how, V, row_with(&q, V)));
        }
        q.names[q.n++] = also;
        x = q.row = q.row ? q.row : free_name(w, "row_");
      } else well = false;
      if (over && same_word(w, k, "into")) { x = word_at(w, k + 1); k += 2; over = false; q = (Rows){.x = x, .names = {x}, .n = 1}; }
    }
    if (!well || !over) continue;
    nhabits = 0;
    cut_words(w, i, k, t.p);
    return with_habits(w->s);
  }
  return 0;
}
