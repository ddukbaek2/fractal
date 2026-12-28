/* using System; Console.WriteLine(Add(1,2)); static int Add(int a,int b)=>a+b; class Shop{...}: a program of C# without a Main.
   What stands there becomes class Program{static void Main(string[] args){...} static int Add(...)...} */
static int top_type(Words *w, int i) { /* behind the type at i, also (int a,string b). i: none */
  if (sign(w, i, '(')) { int c = closing(w, i, w->n); return sign(w, c + 1, 'a') ? c + 1 : i; }
  if (in_words(w, i, (const char *const[]){"return", "new", "await", "throw", "else", "using", "goto", "yield", "if", "for", "foreach", "while", "do", "switch", "try", "lock", 0})) return i;
  int t = type_end(w, i, w->n);
  if (t > i && sign(w, t, '?') && sign(w, t + 1, 'a')) t++;
  return t;
}
static int top_function(Words *w, int i) { /* the end of the function that is defined at i. 0: none is */
  while (in_words(w, i, (const char *const[]){"static", "unsafe", "async", 0})) i++;
  int t = top_type(w, i);
  if (t == i || !sign(w, t, 'a')) return 0;
  int o = t + 1;
  if (sign(w, o, '<')) { while (o < w->n && !sign(w, o, '>')) o++; o++; }
  if (!sign(w, o, '(')) return 0;
  int c = closing(w, o, w->n) + 1;
  if (same_word(w, c, "where")) while (c < w->n && !sign(w, c, '{') && !pair(w, c, "=>")) c++;
  if (sign(w, c, '{')) return closing(w, c, w->n) + 1;
  return pair(w, c, "=>") ? find_sign(w, c, w->n, ';') + 1 : 0;
}
static bool top_definition(Words *w, int i) {
  while (sign(w, i, '[')) i = closing(w, i, w->n) + 1;
  while (in_words(w, i, (const char *const[]){"public", "internal", "sealed", "abstract", "static", "partial", "readonly", "file", "private", 0})) i++;
  if (same_word(w, i, "record") && in_words(w, i + 1, (const char *const[]){"struct", "class", 0})) i++;
  return in_words(w, i, (const char *const[]){"class", "struct", "interface", "enum", "delegate", "namespace", 0}) || (same_word(w, i, "record") && sign(w, i + 1, 'a') && strchr("({:;<", w->w[i + 2].k));
}
static char *top_lines(Words *w) {
  static const char *const starts[] = {"Console", "var", "if", "for", "foreach", "while", "try", "return", "string", "CultureInfo", "using", 0};
  int a = 0, stop;
  while (same_word(w, a, "global") || same_word(w, a, "using")) {
    int k = a + same_word(w, a, "global");
    if (!same_word(w, k, "using") || !sign(w, k + 1, 'a') || same_word(w, k + 1, "var")) break;
    int z = find_sign(w, k, w->n, ';');
    if (z >= w->n || (sign(w, k + 2, 'a') && !same_word(w, k + 1, "static"))) break; /* using StreamReader r=...; */
    a = z + 1;
  }
  if (a >= w->n || (!a && !in_words(w, a, starts)) || top_definition(w, a)) return 0;
  Buf fields = {0}, lines = {0}, functions = {0};
  bool does = false, gives = false;
  for (stop = a; stop < w->n && !top_definition(w, stop);) {
    int f = top_function(w, stop), z = f;
    if (f && same_word(w, stop, "static")) { put(&functions, part(w, stop, f)); put(&functions, "\n"); stop = f; continue; }
    if (same_word(w, stop, "const")) { z = find_sign(w, stop, w->n, ';') + 1; if (z > w->n) return 0; put(&fields, part(w, stop, z)); put(&fields, "\n"); stop = z; continue; }
    if (!f) {
      does = true;
      for (z = stop; z < w->n; z++) { /* a line, or a block with what stands in front */
        if (sign(w, z, ';')) { z++; break; }
        if (sign(w, z, '{')) {
          bool lambda = z > stop && pair(w, z - 2, "=>");
          int c = closing(w, z, w->n);
          if (!lambda) for (int k = z; k < c; k++) { if (pair(w, k, "=>") && sign(w, k + 2, '{')) k = closing(w, k + 2, c); else if (same_word(w, k, "return") && !sign(w, k + 1, ';') && !top_function(w, k)) gives = true; else if (k > z && strchr("{};", w->w[k - 1].k) && top_function(w, k)) k = top_function(w, k) - 1; }
          z = c;
          if (c + 1 >= w->n || !strchr(";,.)=?:", w->w[c + 1].k)) { z++; break; }
          continue;
        }
        if (strchr("([", w->w[z].k)) { z = closing(w, z, w->n); continue; }
        if (same_word(w, z, "return") && !sign(w, z + 1, ';')) gives = true;
      }
      if (z > w->n) return 0;
    }
    put(&lines, part(w, stop, z));
    put(&lines, "\n");
    stop = z;
  }
  if (!does) return 0;
  for (int i = stop; i < w->n; i++) if (same_word(w, i, "class") && same_word(w, i + 1, "Program")) return 0;
  Buf all = {0};
  put_n(&all, w->s, (size_t)w->w[a].from);
  put(&all, fmt("class Program{\n%sstatic %s Main(string[] args){\n%s}\n%s}\n", fields.p ? fields.p : "", gives ? "int" : "void", lines.p, functions.p ? functions.p : ""));
  if (stop < w->n) put(&all, w->s + w->w[stop].from);
  return all.p;
}
