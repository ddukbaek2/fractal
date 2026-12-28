/* File, Directory and Path of C#, where they stand outside of the one try that arms.c knows. A small class of the program does it:
     string text=File.ReadAllText(p);   string text=Files.MustRead(p);   it says what is wrong and ends the program, as an exception that nobody catches
   in a try: Files.Read(p), and it throws. throws.c and results.c do the rest */
typedef struct { const char *of, *called, *name, *type, *takes, *does, *what; } FileCall; /* %F: it did not work */
static const FileCall file_calls_[] = {
  {"File", "ReadAllText", "Read", "string", "string path", "match(file.read(path)){Ok(text){return text;}Err(problem){%F}}", "file"},
  {"File", "ReadAllLines", "ReadLines", "List<string>", "string path", "match(file.read(path)){Ok(text){return text.lines();}Err(problem){%F}}", "file"},
  {"File", "ReadLines", "ReadLines", "List<string>", "string path", "match(file.read(path)){Ok(text){return text.lines();}Err(problem){%F}}", "file"},
  {"File", "WriteAllText", "Write", "void", "string path,string text", "match(file.write(path,text)){Ok(_){}Err(problem){%F}}", "path"},
  {"File", "AppendAllText", "Append", "void", "string path,string text", "match(file.append(path,text)){Ok(_){}Err(problem){%F}}", "path"},
  {"File", "WriteAllLines", "WriteLines", "void", "string path,List<string> lines", "string text=\"\";foreach(string line in lines)text+=line+\"\\n\";match(file.write(path,text)){Ok(_){}Err(problem){%F}}", "path"},
  {"File", "AppendAllLines", "AppendLines", "void", "string path,List<string> lines", "string text=\"\";foreach(string line in lines)text+=line+\"\\n\";match(file.append(path,text)){Ok(_){}Err(problem){%F}}", "path"},
  {"File", "Delete", "Delete", "void", "string path", "if(!file.is_file(path))return;match(file.delete(path)){Ok(_){}Err(problem){%F}}", "path"},
  {"File", "Copy", "Copy", "void", "string path,string to,bool over=false", "if(!over&&file.exists(to))%X;match(file.copy(path,to)){Ok(_){}Err(problem){%F}}", "file"},
  {"File", "Move", "Move", "void", "string path,string to,bool over=false", "if(!over&&file.exists(to))%X;match(file.move(path,to)){Ok(_){}Err(problem){%F}}", "file"},
  {"Directory", "CreateDirectory", "MakeFolder", "void", "string path", "if(file.exists(path))return;string inside=path+\"/new_folder\";match(file.write(inside,\"\")){Ok(_){}Err(problem){%F}}match(file.delete(inside)){Ok(_){}Err(problem){%F}}", "path"},
  {"Directory", "GetFiles", "FilesIn", "List<string>", "string path,string pattern=\"*\",bool deep=false", "var found=new List<string>();match(deep?file.list_all(path):file.list(path)){Ok(all){foreach(string one in all)if(file.is_file(one)&&Files.Fits(one,pattern))found.Add(one);}Err(problem){%F}}return found;", "path"},
  {"Directory", "EnumerateFiles", "FilesIn", "List<string>", "string path,string pattern=\"*\",bool deep=false", "var found=new List<string>();match(deep?file.list_all(path):file.list(path)){Ok(all){foreach(string one in all)if(file.is_file(one)&&Files.Fits(one,pattern))found.Add(one);}Err(problem){%F}}return found;", "path"},
  {"Directory", "GetDirectories", "FoldersIn", "List<string>", "string path", "var found=new List<string>();match(file.list(path)){Ok(all){foreach(string one in all)if(!file.is_file(one))found.Add(one);}Err(problem){%F}}return found;", "path"},
  {"Directory", "EnumerateDirectories", "FoldersIn", "List<string>", "string path", "var found=new List<string>();match(file.list(path)){Ok(all){foreach(string one in all)if(!file.is_file(one))found.Add(one);}Err(problem){%F}}return found;", "path"},
  {"Directory", "Delete", "DeleteFolder", "void", "string path,bool all=false", "if(path.Trim().Length<2)%X;match(all?file.delete_all(path):file.delete(path)){Ok(_){}Err(problem){%F}}", "path"},
  {0}};
static const FileCall path_calls_[] = { /* these cannot fail */
  {"File", "Exists", "IsFile", "bool", "string path", "return path!=null&&file.is_file(path);", 0},
  {"Directory", "Exists", "IsFolder", "bool", "string path", "return path!=null&&file.exists(path)&&!file.is_file(path);", 0},
  {"Path", "Combine", "Join", "string", "string path,string name", "if(path==\"\"||name.StartsWith(\"/\")||(name.Length>1&&name[1]==':'))return name;if(name==\"\")return path;if(path.EndsWith(\"/\")||path.EndsWith(\"\\\\\"))return path+name;return path+\"/\"+name;", 0},
  {"Path", "GetFileName", "NameOf", "string", "string path", "return path.Substring(Math.Max(path.LastIndexOf('/'),path.LastIndexOf('\\\\'))+1);", 0},
  {"Path", "GetExtension", "EndOf", "string", "string path", "string name=path.Substring(Math.Max(path.LastIndexOf('/'),path.LastIndexOf('\\\\'))+1);int dot=name.LastIndexOf('.');if(dot<0||dot==name.Length-1)return \"\";return name.Substring(dot);", 0},
  {"Path", "GetFileNameWithoutExtension", "StemOf", "string", "string path", "string name=path.Substring(Math.Max(path.LastIndexOf('/'),path.LastIndexOf('\\\\'))+1);int dot=name.LastIndexOf('.');if(dot<0)return name;return name.Substring(0,dot);", 0},
  {"Path", "GetDirectoryName", "FolderOf", "string", "string path", "int at=Math.Max(path.LastIndexOf('/'),path.LastIndexOf('\\\\'));if(at<0)return \"\";if(at==0)return \"/\";return path.Substring(0,at);", 0},
  {0}};
static bool simple_read(Words *w, int t, int z) { /* try{text=File.ReadAllText(p);}catch(Exception){...return 1;}: arms.c does it */
  int s = find_sign(w, t + 2, z, ';'), e = same_word(w, t + 2, "return") ? t + 2 : find_sign(w, t + 2, s, '='), k = z + 1;
  if (s != z - 1 || e >= s || !same_word(w, e + 1, "File") || !sign(w, e + 4, '(') || closing(w, e + 4, w->n) != s - 1 || !same_word(w, k, "catch")) return false;
  if (!in_words(w, e + 3, (const char *const[]){"ReadAllText", "ReadAllLines", "ReadLines", 0})) return false;
  int o = k + 1;
  if (sign(w, o, '(')) { if (in_words(w, o + 1, (const char *const[]){"FormatException", "ArgumentException", "FileNotFoundException", "DirectoryNotFoundException", 0})) return false; o = closing(w, o, w->n) + 1; }
  if (!sign(w, o, '{')) return false;
  int c = closing(w, o, w->n), last = last_statement(w, o + 1, c);
  return c < w->n && !same_word(w, c + 1, "catch") && !same_word(w, c + 1, "finally") && last > 0 && (in_words(w, last, (const char *const[]){"return", "continue", "break", "throw", "Environment", 0}) || ends_all(w, last));
}
static char *with_files(Words *w) {
  static Thrower f[400];
  static bool in[400];
  int n = functions_of(w, f, 400), nused = 0, line = -1;
  if (!n || anywhere(w, 0, w->n, "Files")) return 0;
  bool named = false; /* string file: the module has this name here */
  for (int i = 1; i < w->n; i++) named |= same_word(w, i, "file") && sign(w, i - 1, 'a') && !in_words(w, i - 1, (const char *const[]){"return", "in", "is", "not", "and", "or", "case", "throw", "new", 0});
  if (named) {
    char *new_ = free_name(w, "path");
    nhabits = 0;
    for (int i = 0; i < w->n; i++) {
      if (same_word(w, i, "file") && !(sign(w, i - 1, '.') && !same_word(w, i - 2, "this"))) cut_words(w, i, i + 1, new_);
      else if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && anywhere(w, i, i + 1, "file")) { char *x = word_at(w, i); Buf b = {0}; put(&b, ""); int in = 0, done = 0; for (int p = 1; x[p]; p++) { if (x[p] == '{') in++; if (x[p] == '}') in--; if (in > 0 && !strncmp(x + p, "file", 4) && !name_sign(x[p + 4]) && !name_sign(x[p - 1]) && x[p - 1] != '.') { put(&b, slice(x, done, p)); put(&b, new_); done = p + 4; } } put(&b, x + done); if (done) cut_words(w, i, i + 1, b.p); }
    }
    if (nhabits) return with_habits(w->s);
  }
  for (int i = 0; i + 2 < w->n; i++) if (same_word(w, i, "class") && in_words(w, i + 1, (const char *const[]){"File", "Path", "Directory", 0})) return 0;
  bool *tried = calloc((size_t)w->n + 1, 1), *simple = calloc((size_t)w->n + 1, 1), missing = false;
  memset(in, 0, sizeof in);
  for (int i = 0; i + 1 < w->n; i++) if (same_word(w, i, "try") && sign(w, i + 1, '{')) {
    int z = closing(w, i + 1, w->n), k = z + 1;
    bool gets = false;
    while (same_word(w, k, "catch")) {
      int o = k + 1;
      gets |= !sign(w, o, '(') || in_words(w, o + 1, (const char *const[]){"Exception", "SystemException", "IOException", "FileNotFoundException", "DirectoryNotFoundException", "UnauthorizedAccessException", 0});
      missing |= sign(w, o, '(') && in_words(w, o + 1, (const char *const[]){"FileNotFoundException", "DirectoryNotFoundException", 0});
      if (sign(w, o, '(')) o = closing(w, o, w->n) + 1;
      if (same_word(w, o, "when")) o = closing(w, o + 1, w->n) + 1;
      k = closing(w, o, w->n) + 1;
    }
    if (simple_read(w, i, z)) { for (int x = i; x < z; x++) simple[x] = true; continue; }
    if (gets) for (int x = i; x < z; x++) tried[x] = true;
  }
  for (bool more = true; more;) {
    more = false;
    for (int i = 0; i < w->n; i++) if (tried[i] && sign(w, i, 'a')) for (int k = 0; k < n; k++) if (!in[k] && f[k].name != i && same_word(w, i, word_at(w, f[k].name))) { in[k] = more = true; for (int x = f[k].open; x < f[k].end; x++) tried[x] = true; }
  }
  char *used[60];
  Buf made = {0};
  put(&made, "");
  nhabits = 0;
#define FAIL_ (must ? fmt("Console.Error.WriteLine($\"Unhandled exception. System.IO.IOException: {problem}\");Environment.Exit(134);%s", eq(c->type, "void") ? "" : "") \
                    : missing ? fmt("if(!file.exists(path))throw new %s($\"Could not find %s '{path}'.\");throw new IOException($\"{problem}\");", eq(c->what, "file") ? "FileNotFoundException" : "DirectoryNotFoundException", eq(c->what, "file") ? "file" : "a part of the path") \
                    : fmt("throw new IOException(file.exists(path)?$\"{problem}\":$\"Could not find %s '{path}'.\");", eq(c->what, "file") ? "file" : "a part of the path"))
  bool ok = true, fits = false;
  for (int i = 0; i + 3 < w->n && ok; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && (strstr(word_at(w, i), "File.") || strstr(word_at(w, i), "Path.") || strstr(word_at(w, i), "Directory."))) { /* $"{Path.GetFileName(p)}": into a variable first is for the program to do, but a name can change */
      char *x = word_at(w, i), *was = x;
      for (int t = 0; t < 2; t++) for (const FileCall *c = t ? file_calls_ : path_calls_; c->of; c++) {
        char *full = fmt("%s.%s", c->of, c->called), *now;
        if (!strstr(x, full) || eq(c->called, "Combine")) continue;
        bool must = t != 0;
        if (must && tried[i]) ok = false;
        now = fmt("Files.%s%s", must ? "Must" : "", c->name);
        x = named_anew(x, full, now);
        bool there = false;
        for (int q = 0; q < nused; q++) there |= eq(used[q], now);
        if (there) continue;
        used[nused++] = now;
        char *b = fmt("%s", c->does), *at;
        while ((at = strstr(b, "%F"))) { *at = 0; b = fmt("%s%s%s", b, FAIL_, at + 2); }
        while ((at = strstr(b, "%X"))) { *at = 0; b = fmt("%s{Console.Error.WriteLine($\"Unhandled exception. System.IO.IOException: '{path}'\");Environment.Exit(134);}%s", b, at + 3); }
        fits |= strstr(b, "Files.Fits") != 0;
        put(&made, fmt("public static %s %s%s(%s){%s}", c->type, must ? "Must" : "", c->name, c->takes, b));
      }
      if (x != was && !eq(x, was)) { cut_words(w, i, i + 1, x); }
      continue;
    }
    if (same_word(w, i, "Path") && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"DirectorySeparatorChar", "AltDirectorySeparatorChar", 0}) && !of_it(w, i)) { cut_words(w, i, i + 3, "'/'"); continue; }
    if (!in_words(w, i, (const char *const[]){"File", "Directory", "Path", 0}) || !sign(w, i + 1, '.') || !sign(w, i + 3, '(') || (i > 0 && sign(w, i - 1, '.')) || simple[i]) continue;
    const FileCall *c = 0;
    for (int t = 0; t < 2 && !c; t++) for (const FileCall *q = t ? file_calls_ : path_calls_; q->of; q++) if (same_word(w, i, q->of) && same_word(w, i + 2, q->called)) { c = q; break; }
    if (!c) { if (same_word(w, i, "File")) continue; ok = false; break; } /* ReadAllBytes has a step of its own */
    bool must = c->what && !tried[i];
    int z = closing(w, i + 3, w->n), args = 0;
    char *name = fmt("%s%s", must ? "Must" : "", c->name);
    for (int a = i + 4; a < z; a = next_comma(w, a, z) + 1) args++;
    if (eq(c->called, "Combine")) { /* Combine(a,b,c): Join(Join(a,b),c) */
      if (args < 2) { ok = false; break; }
      Buf front = {0};
      put(&front, "");
      for (int q = 1; q < args; q++) put(&front, "Files.Join(");
      cut_words(w, i, i + 4, front.p);
      for (int a = i + 4, q = 0; a < z; q++) { int e = next_comma(w, a, z); if (q > 0 && e < z) cut_words(w, e, e + 1, "),"); a = e + 1; }
    } else {
      cut_words(w, i, i + 3, fmt("Files.%s", name));
      for (int a = i + 4, q = 0; a < z; q++) {
        int e = next_comma(w, a, z);
        if (same_word(w, a, "Encoding") || (same_word(w, a, "new") && same_word(w, a + 1, "UTF8Encoding"))) { if (e < z || (same_word(w, a, "Encoding") && !same_word(w, a + 2, "UTF8") && !same_word(w, a + 2, "Default"))) { ok = false; break; } cut_words(w, a - 1, e, ""); }
        if (same_word(w, a, "SearchOption")) cut_words(w, a, a + 3, same_word(w, a + 2, "AllDirectories") ? "true" : "false");
        if (sign(w, a, 'a') && sign(w, a + 1, ':') && same_word(w, a, "overwrite")) cut_words(w, a, a + 2, "");
        if (q && !strcmp(c->what ? c->what : "", "path") && strstr(c->name, "Lines") && same_word(w, a, "new") && sign(w, a + 1, '[') && sign(w, a + 2, ']')) cut_words(w, a, a + 3, "new List<string>");
        a = e + 1;
      }
    }
    bool there = false;
    for (int q = 0; q < nused; q++) there |= eq(used[q], name);
    if (there) continue;
    if (nused == 60) { ok = false; break; }
    used[nused++] = name;
    char *b = fmt("%s", c->does), *at;
    while ((at = strstr(b, "%F"))) { *at = 0; b = fmt("%s%s%s", b, FAIL_, at + 2); }
    while ((at = strstr(b, "%X"))) { *at = 0; b = fmt("%s%s%s", b, must ? "{Console.Error.WriteLine($\"Unhandled exception. System.IO.IOException: '{path}'\");Environment.Exit(134);}" : "throw new IOException($\"The file '{to}' already exists.\");", at + 3); }
    if (!must && eq(c->called, "Delete") && eq(c->of, "Directory")) { while ((at = strstr(b, "The file '{to}' already exists."))) { *at = 0; b = fmt("%sThe path is empty. (Parameter 'path')%s", b, at + 31); } }
    fits |= strstr(b, "Files.Fits") != 0;
    put(&made, fmt("public static %s %s(%s){%s}", c->type, name, c->takes, b));
  }
  (void)line;
  free(tried);
  free(simple);
  if (!ok || !nused) return ok && nhabits ? with_habits(w->s) : 0;
  if (fits) put(&made, "public static bool Fits(string path,string pattern){string name=path.Substring(path.LastIndexOf('/')+1);if(pattern==\"*\"||pattern==\"*.*\")return true;int star=pattern.IndexOf('*');if(star<0)return name==pattern;string head=pattern.Substring(0,star);string tail=pattern.Substring(star+1);return name.Length>=head.Length+tail.Length&&name.StartsWith(head)&&name.EndsWith(tail);}");
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, fmt("static class Files{%s}\n", made.p));
  return with_habits(w->s);
}
static char *no_encoding(Words *w) { /* Encoding.UTF8.GetBytes(s): s.bytes(). Encoding.UTF8.GetString(b), new UTF8Encoding(false,true).GetString(b): Utf8.Decode(b), Utf8.DecodeAll(b), which throws */
  struct { char *name; bool strict; } own[8]; /* static readonly Encoding Utf=new UTF8Encoding(false,true); */
  int nown = 0;
  bool text = false, strict = false;
  if (anywhere(w, 0, w->n, "Utf8")) return 0;
  nhabits = 0;
  for (int i = 1; i + 6 < w->n; i++) {
    if (!in_words(w, i, (const char *const[]){"Encoding", "UTF8Encoding", "var", 0}) || !sign(w, i + 1, 'a') || !sign(w, i + 2, '=') || !same_word(w, i + 3, "new") || !same_word(w, i + 4, "UTF8Encoding") || nown == 8) continue;
    int c = closing(w, i + 5, w->n), h = header_start(w, i);
    if (!sign(w, c + 1, ';')) continue;
    bool plain = true; /* it is only asked for text and bytes */
    for (int k = 1; k + 2 < w->n; k++) if (k != i + 1 && same_word(w, k, word_at(w, i + 1)) && !of_it(w, k)) plain &= sign(w, k + 1, '.') && in_words(w, k + 2, (const char *const[]){"GetString", "GetBytes", "GetByteCount", 0});
    if (!plain) continue;
    own[nown].name = word_at(w, i + 1);
    own[nown++].strict = same_word(w, c - 1, "true") && next_comma(w, i + 6, c) < c;
    cut_words(w, h, c + 2, "");
  }
  for (int i = 1; i + 3 < w->n; i++) {
    int e = -1;
    bool hard = false;
    if (same_word(w, i, "Encoding") && sign(w, i + 1, '.') && same_word(w, i + 2, "UTF8")) e = i + 3;
    else if (same_word(w, i, "new") && same_word(w, i + 1, "UTF8Encoding") && sign(w, i + 2, '(')) { int c = closing(w, i + 2, w->n); hard = same_word(w, c - 1, "true") && next_comma(w, i + 3, c) < c; e = c + 1; }
    else if (sign(w, i, 'a') && !of_it(w, i)) for (int k = 0; k < nown; k++) if (same_word(w, i, own[k].name)) { e = i + 1; hard = own[k].strict; }
    if (e < 0 || !sign(w, e, '.') || !sign(w, e + 2, '(')) continue;
    int c = closing(w, e + 2, w->n), m = next_comma(w, e + 3, c);
    if (same_word(w, e + 1, "GetBytes") && m == c) { bool bare = c == e + 4 && !sign(w, e + 3, '\''); cut_words(w, i, e + 3, bare ? "" : "("); cut_words(w, c, c + 1, bare ? ".bytes()" : ").bytes()"); continue; }
    if (same_word(w, e + 1, "GetByteCount") && m == c) { cut_words(w, i, e + 3, "("); cut_words(w, c, c + 1, ").Length"); continue; }
    if (!same_word(w, e + 1, "GetString")) continue;
    if (m < c) { /* GetString(b,0,n) */
      int z = next_comma(w, m + 1, c);
      if (z >= c || next_comma(w, z + 1, c) < c || m != e + 4) return 0;
      char *from = part(w, m + 1, z);
      cut_words(w, m, c, eq(from, "0") ? fmt("[0..%s]", part(w, z + 1, c)) : fmt("[(%s)..(%s)+(%s)]", from, from, part(w, z + 1, c)));
    }
    cut_words(w, i, e + 2, hard ? "Utf8.DecodeAll" : "Utf8.Decode");
    if (hard) strict = true; else text = true;
  }
  if (!nhabits) return 0;
  if (text || strict) {
    bool named = anywhere(w, 0, w->n, "DecoderFallbackException");
    Buf b = {0};
    put(&b, "static class Utf8{");
    if (text) put(&b, "public static string Decode(byte[] b){string whole=b.text();if(whole!=null)return whole;List<byte> good=new List<byte>();int i=0;while(i<b.Length){int c=b[i];int n=c<128?1:c>=194&&c<=223?2:c>=224&&c<=239?3:c>=240&&c<=244?4:0;int k=1;while(k<n&&i+k<b.Length){int d=b[i+k];int low=k==1&&c==224?160:k==1&&c==240?144:128;int high=k==1&&c==237?159:k==1&&c==244?143:191;if(d<low||d>high)break;k++;}if(k==n){for(int j=0;j<n;j++)good.Add(b[i+j]);}else{good.Add(239);good.Add(191);good.Add(189);}i+=k;}return good.ToArray().text();}");
    if (strict) put(&b, fmt("public static string DecodeAll(byte[] b){string whole=b.text();if(whole==null)throw new %s(\"Unable to translate bytes to Unicode.\");return whole;}", named ? "DecoderFallbackException" : "ArgumentException"));
    put(&b, "}\n");
    int top = 0;
    for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
    cut_words(w, top, top, b.p);
  }
  return with_habits(w->s);
}
