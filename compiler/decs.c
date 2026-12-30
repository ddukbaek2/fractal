/* decimal of C#: the program gets a struct of its own, whole units and how many of their digits stand behind the point. 12.50m is new Decimal(1250,2). what is asked for by name stands with that name; "" is always there */
static const char *const dec_parts_[][2] = {
  {"", "public i128 Units;public int Scale;"},
  {"", "public Decimal(i128 units,int scale){Units=units;Scale=scale;}"},
  {"", "public static i128 Ten(int n){i128 x=1;while(n>0){x=x*10;n--;}return x;}"},
  {"", "static i128 Size(i128 x){if(x<0)return -x;return x;}"},
  {"", "static Decimal TooBig(){Console.Error.WriteLine(\"Unhandled exception. System.OverflowException: Value was either too large or too small for a Decimal.\");Environment.Exit(134);return new Decimal(0,0);}"},
  {"", "static i128 Less(i128 units,int n){if(n<=0)return units;i128 by=Ten(n);i128 x=Size(units);i128 q=x/by;i128 rest=x-q*by;i128 half=by/2;if(rest>half||(rest==half&&q%2==1))q=q+1;if(units<0)return -q;return q;}"}, /* halves to the even one */
  {"", "static Decimal Fit(i128 units,int scale){i128 most=79228162514264337593543950335;i128 x=Size(units);int n=0;if(scale>28)n=scale-28;i128 y=x/Ten(n);while(y>most){y=y/10;n++;}if(n>scale)return TooBig();if(n==0)return new Decimal(units,scale);return new Decimal(Less(units,n),scale-n);}"},
  {"", "static Decimal Plus(Decimal a,Decimal b,int sign){i128 x=a.Units;i128 y=b.Units;int s=a.Scale;int t=b.Scale;i128 room=10000000000000000000000000000000000000;while(s<t&&Size(x)<room){x=x*10;s++;}while(t<s&&Size(y)<room){y=y*10;t++;}if(s<t){y=Less(y,t-s);t=s;}if(t<s){x=Less(x,s-t);s=t;}if(sign<0)return Fit(x-y,s);return Fit(x+y,s);}"},
  {"", "static Decimal Times(Decimal a,Decimal b){i128 x=Size(a.Units);i128 y=Size(b.Units);int scale=a.Scale+b.Scale;bool below=(a.Units<0)!=(b.Units<0);i128 cut=1000000000000000;i128 small=10000000000000000000;if(x<small&&y<small){i128 plain=x*y;if(below)plain=-plain;return Fit(plain,scale);}"
    "i128 x1=x/cut;i128 x0=x-x1*cut;i128 y1=y/cut;i128 y0=y-y1*cut;i128 low=x0*y0;i128 mid=x1*y0+x0*y1;i128 top=x1*y1;mid=mid+low/cut;low=low%cut;top=top+mid/cut;low=low+(mid%cut)*cut;"
    "if(top==0){if(below)low=-low;return Fit(low,scale);}"
    "i128 most=79228162514264337593543950335;int n=1;if(scale>29)n=scale-28;while(n<30&&top>most/Ten(30-n))n++;if(n>scale)return TooBig();i128 q=top*Ten(30-n)+low/Ten(n);i128 rest=low%Ten(n);i128 half=Ten(n)/2;if(q>most){if(n+1>scale)return TooBig();rest=rest+(q%10)*Ten(n);q=q/10;n++;half=Ten(n)/2;}if(rest>half||(rest==half&&q%2==1))q=q+1;if(below)q=-q;return new Decimal(q,scale-n);}"},
  {"", "static Decimal Over(Decimal a,Decimal b){if(b.Units==0){Console.Error.WriteLine(\"Unhandled exception. System.DivideByZeroException: Attempted to divide by zero.\");Environment.Exit(134);}i128 x=Size(a.Units);i128 y=Size(b.Units);bool below=(a.Units<0)!=(b.Units<0);int scale=a.Scale-b.Scale;i128 most=79228162514264337593543950335;i128 q=x/y;i128 rest=x-q*y;bool more=false;"
    "while((rest!=0&&scale<28)||scale<0){i128 r=rest*10;i128 d=r/y;if(q>(most-d)/10)break;q=q*10+d;rest=r-d*y;scale++;more=true;}if(scale<0)return TooBig();if(rest!=0){more=true;i128 twice=rest*2;if(twice>y||(twice==y&&q%2==1))q=q+1;}if(more)while(scale>0&&q%10==0){q=q/10;scale--;}if(below)q=-q;return Fit(q,scale);}"},
  {"", "public static Decimal operator+(Decimal a,Decimal b){return Plus(a,b,1);}"},
  {"", "public static Decimal operator-(Decimal a,Decimal b){return Plus(a,b,-1);}"},
  {"", "public static Decimal operator-(Decimal a){return new Decimal(-a.Units,a.Scale);}"},
  {"", "public static Decimal operator*(Decimal a,Decimal b){return Times(a,b);}"},
  {"", "public static Decimal operator/(Decimal a,Decimal b){return Over(a,b);}"},
  {"", "public static Decimal operator%(Decimal a,Decimal b){if(b.Units==0)return Over(a,b);int s=a.Scale;if(b.Scale>s)s=b.Scale;i128 x=a.Units*Ten(s-a.Scale);i128 y=b.Units*Ten(s-b.Scale);return new Decimal(x%y,s);}"},
  {"", "public int CompareTo(Decimal b){i128 x=Units;i128 y=b.Units;if(Scale!=b.Scale){i128 s=Ten(Scale);i128 t=Ten(b.Scale);i128 p=x/s;i128 q=y/t;if(p==q){int most=Scale;if(b.Scale>most)most=b.Scale;x=(x-p*s)*Ten(most-Scale);y=(y-q*t)*Ten(most-b.Scale);}else{x=p;y=q;}}if(x<y)return -1;if(x>y)return 1;return 0;}"},
  {"", "public static bool operator<(Decimal a,Decimal b){return a.CompareTo(b)<0;}"},
  {"", "public static bool operator>(Decimal a,Decimal b){return a.CompareTo(b)>0;}"},
  {"", "public static bool operator<=(Decimal a,Decimal b){return a.CompareTo(b)<=0;}"},
  {"", "public static bool operator>=(Decimal a,Decimal b){return a.CompareTo(b)>=0;}"},
  {"", "public static bool operator==(Decimal a,Decimal b){return a.CompareTo(b)==0;}"},
  {"", "public static bool operator!=(Decimal a,Decimal b){return a.CompareTo(b)!=0;}"},
  {"", "public static implicit operator Decimal(long n){return new Decimal(n,0);}"},
  {"FromReal", "public static Decimal FromReal(double x){double size=Math.Abs(x);if(size==0)return new Decimal(0,0);if(size>=79228162514264337593543950335.0)return TooBig();int s=0;double v=size;while(v<100000000000000&&s<28){s++;v=size*Math.Pow(10,s);}int cut=0;while(v>=1000000000000000){cut++;v=size/Math.Pow(10,cut);}i128 units=(long)Math.Round(v);units=units*Ten(cut);while(s>0&&units%10==0){units=units/10;s--;}if(x<0)units=-units;return new Decimal(units,s);}"},
  {"ToReal", "public double ToReal(){double x=Units;return x/Math.Pow(10,Scale);}"},
  {"ToLong", "public long ToLong(){return (long)(Units/Ten(Scale));}"},
  {"RoundTo", "public static Decimal RoundTo(Decimal a,int digits,bool away){if(a.Scale<=digits)return a;int n=a.Scale-digits;if(!away)return new Decimal(Less(a.Units,n),digits);i128 by=Ten(n);i128 q=(Size(a.Units)+by/2)/by;if(a.Units<0)q=-q;return new Decimal(q,digits);}"},
  {"Truncate", "public static Decimal Truncate(Decimal a){return new Decimal(a.Units/Ten(a.Scale),0);}"},
  {"Floor", "public static Decimal Floor(Decimal a){i128 by=Ten(a.Scale);i128 q=a.Units/by;if(a.Units<0&&q*by!=a.Units)q=q-1;return new Decimal(q,0);}"},
  {"Ceiling", "public static Decimal Ceiling(Decimal a){i128 by=Ten(a.Scale);i128 q=a.Units/by;if(a.Units>0&&q*by!=a.Units)q=q+1;return new Decimal(q,0);}"},
  {"Abs", "public static Decimal Abs(Decimal a){return new Decimal(Size(a.Units),a.Scale);}"},
  {"Max", "public static Decimal Max(Decimal a,Decimal b){return a.CompareTo(b)>=0?a:b;}"},
  {"Min", "public static Decimal Min(Decimal a,Decimal b){return a.CompareTo(b)<=0?a:b;}"},
  {"SignOf", "public static int SignOf(Decimal a){if(a.Units<0)return -1;if(a.Units>0)return 1;return 0;}"},
  {"SumOf", "public static Decimal SumOf(List<Decimal> all){var sum=new Decimal(0,0);foreach(var x in all)sum=sum+x;return sum;}"},
  {"AverageOf", "public static Decimal AverageOf(List<Decimal> all){var sum=new Decimal(0,0);foreach(var x in all)sum=sum+x;if(all.Count==0){Console.Error.WriteLine(\"Unhandled exception. System.InvalidOperationException: Sequence contains no elements\");Environment.Exit(134);}return Over(sum,new Decimal(all.Count,0));}"},
  {"MaxOf", "public static Decimal MaxOf(List<Decimal> all){if(all.Count==0){Console.Error.WriteLine(\"Unhandled exception. System.InvalidOperationException: Sequence contains no elements\");Environment.Exit(134);}var most=all[0];foreach(var x in all)if(x.CompareTo(most)>0)most=x;return most;}"},
  {"MinOf", "public static Decimal MinOf(List<Decimal> all){if(all.Count==0){Console.Error.WriteLine(\"Unhandled exception. System.InvalidOperationException: Sequence contains no elements\");Environment.Exit(134);}var least=all[0];foreach(var x in all)if(x.CompareTo(least)<0)least=x;return least;}"},
  {"Read", "public static bool Read(string text,bool commas,bool power,out Decimal number){number=new Decimal(0,0);string s=text.Trim();bool below=false;if(s.StartsWith(\"-\")||s.StartsWith(\"+\")){below=s.StartsWith(\"-\");s=s.Substring(1);}int raise=0;int e=-1;if(power)e=s.ToLower().IndexOf('e');if(e>=0){if(!int.TryParse(s.Substring(e+1),out raise))return false;s=s.Substring(0,e);}"
    "i128 units=0;int scale=0;int digits=0;int kept=0;bool point=false;i128 last=0;bool later=false;foreach(var c in s){if(c=='.'){if(point)return false;point=true;continue;}if(c==','){if(!commas||point||digits==0)return false;continue;}if(c<'0'||c>'9')return false;digits++;int d=c-'0';if(point&&(scale>=28||kept>=29)){if(!later)last=d;else if(d>0&&last==5)last=6;later=true;continue;}if(kept>=29)return false;units=units*10+d;if(units>0)kept++;if(point)scale++;}if(digits==0)return false;if(last>5||(last==5&&units%2==1))units=units+1;"
    "scale=scale-raise;while(scale<0){units=units*10;scale++;}if(below)units=-units;number=Fit(units,scale);return true;}"},
  {"ReadAll", "public static Decimal ReadAll(string text,bool commas,bool power){if(!Read(text,commas,power,out Decimal number)){Console.Error.WriteLine($\"Unhandled exception. System.FormatException: The input string '{text}' was not in a correct format.\");Environment.Exit(134);}return number;}"},
  {"", "public override string ToString(){string s=$\"{Size(Units)}\";if(Scale>0){while(s.Length<=Scale)s=\"0\"+s;s=s.Substring(0,s.Length-Scale)+\".\"+s.Substring(s.Length-Scale);}if(Units<0)s=\"-\"+s;return s;}"},
  {"Shown", "public string Shown(int least,int most,int whole,bool commas,string behind){var x=new Decimal(Units,Scale);if(Scale>most){i128 by=Ten(Scale-most);i128 q=(Size(Units)+by/2)/by;x=new Decimal(q,most);}else x=new Decimal(Size(Units)*Ten(most-Scale),most);int scale=most;i128 units=x.Units;while(scale>least&&units%10==0){units=units/10;scale--;}string s=$\"{units}\";while(s.Length<scale+whole)s=\"0\"+s;string back=s.Substring(s.Length-scale);s=s.Substring(0,s.Length-scale);"
    "if(commas){string t=\"\";int n=0;for(int i=s.Length-1;i>=0;i--){if(n>0&&n%3==0)t=\",\"+t;t=s.Substring(i,1)+t;n++;}s=t;}if(scale>0)s=s+\".\"+back;if(Units<0&&units!=0)s=\"-\"+s;return s+behind;}"},
  {0, 0}};
static char *dec_number(const char *t) { /* 12.50m: 1250,2. 0: more digits than a literal here can have */
  Buf b = {0};
  put(&b, "");
  int scale = 0, n = 0;
  bool point = false;
  for (; *t; t++) {
    if (*t == '.') point = true;
    else if (isdigit((unsigned char)*t)) { if (n || *t != '0') { put_n(&b, t, 1); n++; } scale += point; }
    else if (strchr("eExX", *t)) return 0;
  }
  return n > 28 ? 0 : fmt("%s,%d", n ? b.p : "0", scale);
}
static char *dec_shown(const char *f) { /* F2, N0, 0.00, #,##0.##, P1: least,most,whole,commas,behind. 0: another one */
  int n = (int)strlen(f);
  if (!n || (n <= 3 && strchr("Gg", *f) && n == 1)) return "";
  if (n <= 3 && strchr("FfNn", *f) && strspn(f + 1, "0123456789") == (size_t)n - 1) { int d = n > 1 ? atoi(f + 1) : 2; return fmt("%d,%d,1,%s,\"\"", d, d, strchr("Nn", *f) ? "true" : "false"); }
  int whole = 0, least = 0, most = 0, i = 0;
  bool commas = false;
  for (; f[i] && f[i] != '.'; i++) { if (f[i] == '0') whole++; else if (f[i] == ',') commas = i && f[i + 1] && f[i + 1] != '.'; else if (f[i] != '#') return 0; }
  if (f[i] == '.') for (i++; f[i]; i++) { if (f[i] == '0') least = ++most; else if (f[i] == '#') most++; else return 0; }
  return fmt("%d,%d,%d,%s,\"\"", least, most, whole, commas ? "true" : "false");
}
static bool dec_no_; /* something of decimal that is not there: all stays as it was written */
static bool is_dec(char *T) { return T && eq(no_ask(T), "decimal"); }
static bool in_words_of(char *T) { /* a whole number */
  T = no_ask(T);
  return eq(T, "int") || eq(T, "long") || eq(T, "short") || eq(T, "byte") || eq(T, "uint") || eq(T, "ulong") || eq(T, "sbyte") || eq(T, "ushort");
}
static bool anywhere_of(Words *w, const char *T) { /* where two that are equal would not be the same one: 1.0m and 1.00m */
  for (int i = 1; i + 1 < w->n; i++) if (same_word(w, i, T) && sign(w, i - 1, '<') && in_words(w, i - 2, (const char *const[]){"Dictionary", "HashSet", "SortedDictionary", "SortedSet", "ILookup", 0})) return true;
  return false;
}
static char *dec_whole(Words *w, int a, int b) { /* where a decimal is asked for: 5 is new Decimal(5,0), c?1.5m:0 is c?1.5m:new Decimal(0,0). 0: it is one, or nobody knows */
  if (a >= b) return 0;
  int q = -1, m = -1;
  for (int k = a, d = 0; k < b; k++) {
    if (strchr("([{", w->w[k].k)) { k = closing(w, k, b); continue; }
    if (pair(w, k, "=>")) return 0;
    if (sign(w, k, '?') && !sign(w, k + 1, '.') && !sign(w, k + 1, '[') && !sign(w, k + 1, '?') && !sign(w, k - 1, '?')) { if (q < 0) q = k; else d++; }
    else if (sign(w, k, ':') && q >= 0 && d-- == 0) { m = k; break; }
  }
  if (q > 0 && m > 0) {
    char *x = dec_whole(w, q + 1, m), *y = dec_whole(w, m + 1, b);
    return x || y ? fmt("%s%s:%s", part(w, a, q + 1), x ? x : part(w, q + 1, m), y ? y : part(w, m + 1, b)) : 0;
  }
  if (sign(w, a, '(') && closing(w, a, b) == b - 1) { char *x = dec_whole(w, a + 1, b - 1); return x ? fmt("(%s)", x) : 0; }
  char *T = guess(w, a, b);
  return T && in_words_of(T) ? fmt("new Decimal(%s,0)", part(w, a, b)) : 0;
}
static char *dec_wholes(Words *w) { /* what C# makes a decimal by itself: decimal x=5; total=0; return 1; F(3); new List<decimal>{1,2} */
  static Thrower f[400];
  int n = functions_of(w, f, 400);
  nhabits = 0;
#define WHOLE(a, b) do { int a_ = a, b_ = b; char *x_ = dec_whole(w, a_, b_); if (x_) cut_words(w, a_, b_, x_); } while (0)
  for (int i = 0; i < w->n; i++) { /* $"{s.Place(1).Id}": 1m */
    if (!sign(w, i, '"') || w->s[w->w[i].from] != '$' || !strchr(word_at(w, i), '(')) continue;
    char *t = word_at(w, i);
    for (int k = 0; k < n; k++) {
      char *F = fmt("%s(", word_at(w, f[k].name)), *at = strstr(t, F);
      if (!at || at == t || name_sign(at[-1])) continue;
      int nth = 0, deep = 0;
      for (char *x = t; x < at; x++) deep += *x == '{' ? 1 : *x == '}' ? -1 : 0;
      if (deep < 1) continue;
      for (int p = f[k].o + 1, x = (int)(at - t) + (int)strlen(F); p < f[k].c; p = comma_between(w, p, f[k].c) + 1, nth++) {
        int e = x;
        for (int d = 0; t[e] && !(d == 0 && strchr(",)", t[e])); e++) d += strchr("([", t[e]) ? 1 : strchr(")]", t[e]) ? -1 : 0;
        if (!t[e]) break;
        int b = x + (t[x] == '-');
        while (isdigit((unsigned char)t[b])) b++;
        if (same_word(w, p, "decimal") && b == e && isdigit((unsigned char)t[e - 1])) { t = fmt("%sm%s", slice(t, 0, e), t + e); e++; }
        if (t[e] == ')') break;
        x = e + 1;
        while (t[x] == ' ') x++;
      }
    }
    if (strcmp(t, word_at(w, i))) cut_words(w, i, i + 1, t);
  }
  for (int i = 1; i + 2 < w->n; i++) {
    if (sign(w, i, '?') && !strchr(".[?", w->w[i + 1].k) && !sign(w, i - 1, '?') && !strchr(",)=;>", w->w[i + 1].k)) { /* n.HasValue?n.Value:0 */
      int m = i + 1, e, d = 0;
      for (; m < w->n && !strchr(")],;}", w->w[m].k); m++) { if (strchr("([{", w->w[m].k)) { m = closing(w, m, w->n); continue; } if (sign(w, m, '?') && !strchr(".[?", w->w[m + 1].k) && !sign(w, m - 1, '?')) d++; if (sign(w, m, ':') && d-- == 0) break; }
      if (sign(w, m, ':') && d < 0 && !sign(w, i + 2, '=')) {
        for (e = m + 1; e < w->n && !strchr(")],;}:?", w->w[e].k); e++) if (strchr("([{", w->w[e].k)) e = closing(w, e, w->n);
        if (e < w->n && !sign(w, e, '?')) {
          if (is_dec(guess(w, i + 1, m))) WHOLE(m + 1, e); else if (is_dec(guess(w, m + 1, e))) WHOLE(i + 1, m);
          if (nhabits) return with_habits(w->s);
        }
      }
    }
    if (same_word(w, i, "decimal")) {
      int t = i + 1 + sign(w, i + 1, '?');
      if (sign(w, t, 'a') && sign(w, t + 1, '=') && !pair(w, t + 1, "=>")) { /* decimal x=5,y=0; */
        int z = find_sign(w, t, w->n, ';');
        for (int k = t; k < z;) {
          int e = next_comma(w, k, z);
          for (int d = 0, q = k; q < e; q++) { if (sign(w, q, '(')) d++; if (sign(w, q, ')') && d-- == 0) { e = z = q; break; } }
          if (sign(w, k + 1, '=')) WHOLE(k + 2, e);
          k = e + 1;
        }
      }
      if (sign(w, t, 'a') && sign(w, t + 1, '{')) { int z = closing(w, t + 1, w->n); if (sign(w, z + 1, '=')) WHOLE(z + 2, find_sign(w, z, w->n, ';')); }
      if (sign(w, t, 'a') && pair(w, t + 1, "=>")) WHOLE(t + 3, find_sign(w, t, w->n, ';'));
      if (sign(w, t, 'a') && sign(w, t + 1, '{')) { int z = closing(w, t + 1, w->n); for (int k = t + 2; k < z; k++) { if (same_word(w, k, "return")) WHOLE(k + 1, find_sign(w, k, z, ';')); if (same_word(w, k, "get") && pair(w, k + 1, "=>")) WHOLE(k + 3, find_sign(w, k, z, ';')); } }
      if (sign(w, i + 1, '[') && sign(w, i + 2, ']')) { int o = i + 3; if (sign(w, o, 'a') && sign(w, o + 1, '=')) o += 2; if (sign(w, o, '{')) for (int k = o + 1, c = closing(w, o, w->n); k < c; k = next_comma(w, k, c) + 1) WHOLE(k, next_comma(w, k, c)); }
      if (sign(w, i + 1, '>') && sign(w, i - 1, '<')) { int o = i + 2; if (sign(w, o, '(')) o = closing(w, o, w->n) + 1; if (sign(w, o, '{')) for (int k = o + 1, c = closing(w, o, w->n); k < c; k = next_comma(w, k, c) + 1) WHOLE(k, next_comma(w, k, c)); }
      for (int k = 0; k < n; k++) if (f[k].name == t) {
        if (!sign(w, f[k].open, '{')) WHOLE(f[k].open + 2, f[k].end - 1);
        else for (int q = f[k].open; q < f[k].end; q++) if (same_word(w, q, "return") && !sign(w, q + 1, ';') && around_it(f, n, q) == k) WHOLE(q + 1, find_sign(w, q, w->n, ';'));
      }
      continue;
    }
    if (sign(w, i, '=') && strchr("a]", w->w[i - 1].k) && !strchr("=>", w->w[i + 1].k)) { /* total=0;  d[k]=0;  new Item{Price=3} */
      int s = value_start(w, i);
      if (s < 1) continue;
      if ((sign(w, s - 1, 'a') && !same_word(w, s - 1, "else")) || strchr(">]?", w->w[s - 1].k)) continue; /* declared with its type */
      char *T = guess(w, s, i);
      int z = i + 1;
      while (z < w->n && !strchr(";,})", w->w[z].k)) z = strchr("([{", w->w[z].k) ? closing(w, z, w->n) + 1 : z + 1;
      if (!is_dec(T) && s == i - 1 && strchr("{,", w->w[s - 1].k)) {
        int o = s - 1;
        for (int d = 0; o > 0; o--) { if (strchr(")}]", w->w[o].k)) d++; if (strchr("({[", w->w[o].k) && d-- == 0) break; }
        int k = o - 1;
        if (sign(w, k, ')')) for (int d = 0; k > 0; k--) { if (sign(w, k, ')')) d++; if (sign(w, k, '(') && --d == 0) { k--; break; } }
        if (sign(w, o, '{') && sign(w, k, 'a') && same_word(w, k - 1, "new")) T = member_type(w, word_at(w, k), word_at(w, s), false);
      }
      if (is_dec(T)) WHOLE(i + 1, z);
      continue;
    }
    if ((same_word(w, i, "Math") || same_word(w, i, "Decimal") || same_word(w, i, "decimal")) && sign(w, i + 1, '.') && (same_word(w, i + 2, "Max") || same_word(w, i + 2, "Min")) && sign(w, i + 3, '(')) { /* Math.Max(0,p-Off) */
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c);
      if (m < c) { if (is_dec(guess(w, m + 1, c))) WHOLE(i + 4, m); else if (is_dec(guess(w, i + 4, m))) WHOLE(m + 1, c); }
      continue;
    }
    if (sign(w, i, 'a') && sign(w, i + 1, '(')) {
      int c = closing(w, i + 1, w->n), given = i + 2 < c ? arguments_of(w, i + 1, c) : 0, k = -1, many = 0;
      if (sign(w, i - 1, '.') && in_words(w, i, (const char *const[]){"Add", "Insert", "Contains", "Enqueue", "Push", "GetValueOrDefault", "TryAdd", 0})) { /* xs.Add(5) */
        int s = value_start(w, i - 1);
        char *T = s < 0 ? 0 : guess(w, s, i - 1), *E = T ? each_of(T) : 0, *V = T && strstr(T, "Dictionary<") ? type_arg(T, 1) : 0;
        if ((E && is_dec(E)) || (V && is_dec(V) && given == 2)) { int last = i + 2; for (int q = i + 2; q < c; q = next_comma(w, q, c) + 1) last = q; WHOLE(last, c); }
        if ((E && is_dec(E)) || (V && is_dec(V))) continue;
      }
      if (same_word(w, i - 1, "new") && class_named(w, word_at(w, i)) >= 0 && sign(w, class_named(w, word_at(w, i)) + 1, '(')) { /* new Line("a",2), record Line(string Name,decimal Price) */
        int o = class_named(w, word_at(w, i)) + 1, z = closing(w, o, w->n);
        for (int a = i + 2, p = o + 1; a < c && p < z;) { int e = next_comma(w, a, c), pe = next_comma(w, p, z); if (same_word(w, p, "decimal") && !(sign(w, a, 'a') && sign(w, a + 1, ':'))) WHOLE(a, e); a = e + 1; p = pe + 1; }
        continue;
      }
      char *called = word_at(w, i), *in_ = sign(w, i - 1, ':') ? class_around(w, i) : 0; /* :base(name,0) */
      if (in_ && eq(called, "this")) called = in_;
      if (in_ && eq(called, "base") && class_named(w, in_) > 0 && sign(w, class_named(w, in_) + 1, ':')) called = word_at(w, class_named(w, in_) + 2);
      bool head = false;
      for (int q = 0; q < n; q++) head |= f[q].name == i;
      if (head) continue;
      for (int q = 0; q < n; q++) if (same_word(w, f[q].name, called)) { int takes = 0, least = 0; for (int a = f[q].o + 1; a < f[q].c; a = comma_between(w, a, f[q].c) + 1) { takes++; least += find_sign(w, a, comma_between(w, a, f[q].c), '=') >= comma_between(w, a, f[q].c); } if (given <= takes && given >= least) { k = q; many++; } }
      for (int q = 0; q < n && many > 1; q++) if (q != k && same_word(w, f[q].name, called)) { /* the same function in other classes: override void Deposit(decimal amount) */
        int a = f[q].o + 1, p = f[k].o + 1;
        for (; a < f[q].c && p < f[k].c; a = comma_between(w, a, f[q].c) + 1, p = comma_between(w, p, f[k].c) + 1) if (same_word(w, a, "decimal") != same_word(w, p, "decimal")) break;
        if (a >= f[q].c && p >= f[k].c) many--;
      }
      if (many != 1 || same_word(w, f[k].o + 1, "this")) continue;
      for (int a = i + 2, p = f[k].o + 1; a < c && p < f[k].c;) { int e = next_comma(w, a, c), pe = comma_between(w, p, f[k].c); if (same_word(w, p, "decimal") && !(sign(w, a, 'a') && sign(w, a + 1, ':'))) WHOLE(a, e); a = e + 1; p = pe + 1; }
    }
  }
  return nhabits ? with_habits(w->s) : 0;
}
static char *dec_change(Words *w, int from, int to);
static bool holds_decimal(Words *w, int c, int deep);
static bool found_by_decimal(Words *w) { /* HashSet<Item>, where record Item(string Name,decimal Price): 1.0m and 1m would be two of them */
  static const char *const by[] = {"Distinct", "ToHashSet", "Union", "Except", "Intersect", "SequenceEqual", 0};
  for (int i = 1; i + 2 < w->n; i++) {
    if (in_words(w, i, (const char *const[]){"HashSet", "Dictionary", "SortedDictionary", 0}) && sign(w, i + 1, '<') && sign(w, i + 2, 'a') && holds_decimal(w, class_named(w, word_at(w, i + 2)), 0)) return true;
    if (!sign(w, i, '.') || !in_words(w, i + 1, by) || !sign(w, i + 2, '(')) continue;
    int a = value_start(w, i);
    char *T = a < 1 ? 0 : guess(w, a, i), *E = T ? each_of(no_ask(T)) : 0;
    if (E && holds_decimal(w, class_named(w, no_ask(E)), 0)) return true;
  }
  return false;
}
static bool pieces_wait(Words *w) { /* var (best,pay)=cart.Checkout();...{pay.ToString("F2")}: what pay is comes first */
  for (int i = 1; i + 3 < w->n; i++) {
    if (!same_word(w, i, "var") || !sign(w, i + 1, '(')) continue;
    for (int k = i + 2, c = closing(w, i + 1, w->n); k < c; k++) {
      if (!sign(w, k, 'a') || !strchr(",)", w->w[k + 1].k) || same_word(w, k, "_")) continue;
      char *N = word_at(w, k);
      for (int q = c; q < w->n; q++) if (sign(w, q, '"') && w->s[w->w[q].from] == '$' && (strstr(word_at(w, q), fmt("{%s:", N)) || strstr(word_at(w, q), fmt("%s.ToString(", N))) && !guess_text(w, q, N)) return true;
    }
  }
  return false;
}
static bool key_of_decimal(Words *w) { /* rows.GroupBy(r=>r.Rate), Dictionary<decimal,int>: 0.2m and 0.20m are one key, and would be two */
  static const char *const by[] = {"GroupBy", "ToDictionary", "ToLookup", "DistinctBy", "CountBy", "UnionBy", "ExceptBy", "IntersectBy", 0};
  for (int i = 1; i + 4 < w->n; i++) {
    if (in_words(w, i, (const char *const[]){"Dictionary", "IDictionary", "IReadOnlyDictionary", "IGrouping", 0}) && sign(w, i + 1, '<') && in_words(w, i + 2, (const char *const[]){"decimal", "Decimal", 0}) && sign(w, i + 3, ',')) return true;
    if (!in_words(w, i, by) || !of_it(w, i) || !sign(w, i + 1, '(') || !sign(w, i + 2, 'a') || !pair(w, i + 3, "=>")) continue;
    char *T = guess(w, i + 5, next_comma(w, i + 5, closing(w, i + 1, w->n)));
    if (T && (eq(no_ask(T), "decimal") || eq(no_ask(T), "Decimal"))) return true;
  }
  return false;
}
static char *dec_whole_in(Words *w, int lo, int hi) { /* Decimal.Whole(n): new Decimal(n,0) */
  for (int i = lo; i + 3 < w->n && i < hi; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "Decimal.Whole(")) { char *now = in_holes(w, i, dec_whole_in); if (now) return now; continue; }
    if (!same_word(w, i, "Decimal") || !sign(w, i + 1, '.') || !same_word(w, i + 2, "Whole") || !sign(w, i + 3, '(')) continue;
    int c = closing(w, i + 3, w->n);
    nhabits = 0;
    cut_words(w, i, i + 3, "new Decimal");
    cut_words(w, c, c, ",0");
    return with_habits(w->s);
  }
  return 0;
}
static char *dec_whole_made(char *text) { if (!strstr(text, "Decimal.Whole(")) return 0; Words w = words_of(text); return dec_whole_in(&w, 0, w.n); }
static char *no_decimal(Words *w) {
  if (strstr(w->s, "var (") && pieces_wait(w)) return 0;
  if (strstr(w->s, "record ") && found_by_decimal(w)) return 0;
  if (key_of_decimal(w)) return 0;
  bool used = false;
  dec_no_ = false;
  for (int i = 0; i + 1 < w->n; i++) {
    if (same_word(w, i, "struct") && same_word(w, i + 1, "Decimal")) return 0;
    used |= same_word(w, i, "decimal") || same_word(w, i, "Decimal") || same_word(w, i, "ToDecimal") || (sign(w, i, '0') && strpbrk(word_at(w, i), "mM") && !strpbrk(word_at(w, i), "xX"));
  }
  if (!used) return 0;
  if (anywhere_of(w, "decimal")) return 0;
  char *better = dec_change(w, 1, w->n);
  if (better) return better;
  if (dec_no_) return 0;
  better = dec_wholes(w);
  if (better) return better;
  /* now the numbers, what starts as 0, and the name */
  nhabits = 0;
  bool seen[sizeof dec_parts_ / sizeof *dec_parts_] = {0};
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '0') && strpbrk(word_at(w, i), "mM") && !strpbrk(word_at(w, i), "xX")) {
      int a = i; /* 12.50m is 12 . 50m here */
      if (sign(w, a - 1, '.') && w->w[a - 1].to == w->w[a].from) { a--; if (sign(w, a - 1, '0') && w->w[a - 1].to == w->w[a].from) a--; }
      char *x = dec_number(slice(w->s, w->w[a].from, w->w[i].to));
      if (!x) return 0;
      cut_words(w, a, i + 1, fmt("%snew Decimal(%s)", sign(w, a - 1, 'a') ? " " : "", x));
      continue;
    }
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{x*1.2m}" */
      char *t = word_at(w, i), *new_ = strstr(t, "decimal") ? named_anew(t, "decimal", "Decimal") : t;
      Buf b = {0};
      put(&b, "");
      int deep = 0;
      for (int a = 0; new_[a]; a++) {
        if (new_[a] == '{') deep++;
        if (new_[a] == '}') deep--;
        if (deep > 0 && isdigit((unsigned char)new_[a]) && (!a || !name_sign(new_[a - 1]))) {
          int e = a;
          while (isdigit((unsigned char)new_[e]) || new_[e] == '_' || (new_[e] == '.' && isdigit((unsigned char)new_[e + 1]))) e++;
          if (strchr("mM", new_[e]) && new_[e] && !name_sign(new_[e + 1])) { char *x = dec_number(slice(new_, a, e)); if (!x) return 0; put(&b, fmt("new Decimal(%s)", x)); a = e; continue; }
          put_n(&b, new_ + a, (size_t)(e - a));
          a = e - 1;
          continue;
        }
        put_n(&b, new_ + a, 1);
      }
      if (!eq(b.p, t)) cut_words(w, i, i + 1, b.p);
      continue;
    }
    if (!same_word(w, i, "decimal")) continue;
    if (same_word(w, i - 1, "new") && sign(w, i + 1, '[')) { /* new decimal[n] */
      int c = closing(w, i + 1, w->n);
      if (sign(w, c + 1, '[')) return 0;
      if (c > i + 2 && !sign(w, c + 1, '{')) { if (next_comma(w, i + 2, c) < c) return 0; cut_words(w, i - 1, c + 1, fmt("Enumerable.Repeat(new Decimal(0,0),%s).ToArray()", part(w, i + 2, c))); i = c; continue; }
    }
    if (same_word(w, i - 2, "default") && sign(w, i - 1, '(')) { cut_words(w, i - 2, i + 2, "new Decimal(0,0)"); continue; }
    cut_words(w, i, i + 1, "Decimal");
    if (!sign(w, i + 1, 'a')) continue;
    int h = header_start(w, i), o = h - 1; /* a field starts as 0 */
    if (o >= 0 && strchr(";{}", w->w[o].k)) for (int d = 0; o >= 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
    bool type = false;
    for (int k = o > 0 ? header_start(w, o) : o; k >= 0 && k < o; k++) type |= in_words(w, k, (const char *const[]){"class", "struct", "record", 0});
    if (o < 1 || !type) continue;
    if (sign(w, i + 2, ';')) cut_words(w, i + 2, i + 2, "=new Decimal(0,0)");
    else if (sign(w, i + 2, ',')) { int z = find_sign(w, i, w->n, ';'); bool plain = true; for (int k = i + 1; k < z; k++) plain &= sign(w, k, 'a') || sign(w, k, ','); if (plain) for (int k = i + 1; k < z; k += 2) cut_words(w, k + 1, k + 1, "=new Decimal(0,0)"); }
    else if (sign(w, i + 2, '{') && same_word(w, i + 3, "get") && !anywhere(w, h, i, "abstract")) { int z = closing(w, i + 2, w->n); bool own_ = false; for (int k = i + 3; k < z; k++) own_ |= sign(w, k, '{') || pair(w, k, "=>"); if (!sign(w, z + 1, '=') && !own_) cut_words(w, z + 1, z + 1, "=new Decimal(0,0);"); }
  }
  char *now = nhabits ? with_habits(w->s) : w->s;
  Buf own = {0};
  put(&own, "struct Decimal{");
  for (int round = 0; round < 2; round++) for (int q = 0; dec_parts_[q][1]; q++) {
    const char *name = dec_parts_[q][0];
    seen[q] |= !*name || strstr(now, fmt("%s(", name)) || (eq(name, "Read") && strstr(now, "Decimal.ReadAll("));
  }
  for (int q = 0; dec_parts_[q][1]; q++) if (seen[q]) put(&own, dec_parts_[q][1]);
  put(&own, "}\n");
  for (char *more; (more = dec_whole_made(now)) != 0;) now = more;
  Words again = words_of(now);
  int top = 0;
  for (int m = 0; m < again.n; m++) if (sign(&again, m, '{')) { top = header_start(&again, m); break; }
  nhabits = 0;
  cut_words(&again, top, top, own.p);
  now = with_habits(again.s);
  again = words_of(now);
  return now;
}
static bool anywhere_sign(Words *w, int a, int b, char k) { for (int i = a; i < b; i++) if (sign(w, i, k)) return true; return false; }
static char *dec_change(Words *w, int from, int to) { /* one thing at a time, while the types still say decimal */
  static const char *const numbers[] = {"decimal", "double", "float", "int", "long", 0};
  for (int i = from; i + 2 < w->n && i < to; i++) {
    nhabits = 0;
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { /* $"{x,10:F2}": {x.Shown(2,2,1,false,""),10} */
      char *t = word_at(w, i);
      for (int a = 2; t[a]; a++) {
        if (t[a] == '{' && t[a + 1] == '{') { a++; continue; }
        if (t[a] != '{') continue;
        int e = a + 1, comma = -1, colon = -1;
        for (int d = 0; t[e]; e++) {
          if (t[e] == '"') { for (e++; t[e] && t[e] != '"'; e++) if (t[e] == '\\') e++; continue; }
          if (t[e] == '\'') { for (e++; t[e] && t[e] != '\''; e++) if (t[e] == '\\') e++; continue; }
          if (strchr("([{", t[e])) d++;
          else if (t[e] == '}' && !d) break;
          else if (strchr(")]}", t[e])) d--;
          else if (!d && t[e] == ',' && comma < 0 && colon < 0) comma = e;
          else if (!d && t[e] == ':' && colon < 0) { colon = e; e += (int)strcspn(t + e, "}") - 1; }
        }
        if (!t[e]) break;
        { /* {Math.Round(x,2)} */
          int z = comma > 0 ? comma : colon > 0 ? colon : e;
          char *x = slice(t, a + 1, z);
          if (strpbrk(x, "(.")) {
            Words y = hole_words(w, i, x);
            char *now = dec_change(&y, i + 1, closing(&y, i, y.n));
            if (dec_no_) return dec_no_ = true, (char *)0;
            if (now) { nhabits = 0; Habit h = {w->w[i].from + a + 1, w->w[i].from + z, hole_after(w, i, now)}; ADD(habits_, nhabits, h); return with_habits(w->s); }
          }
        }
        if (colon > 0) {
          int z = comma > 0 ? comma : colon;
          char *x = slice(t, a + 1, z), *f = slice(t, colon + 1, e), *how = dec_shown(f);
          bool made = false, plain = true;
          for (const char *const *g = (const char *const[]){"SumOf", "AverageOf", "MaxOf", "MinOf", "Abs", "RoundTo", "Floor", "Ceiling", "Truncate", "Max", "Min", 0}; *g; g++) made |= has_front(x, fmt("Decimal.%s(", *g));
          if (made) { Words y = words_of(fmt("%s", x)); made = closing(&y, 3, y.n) == y.n - 1; }
          for (int q = 0; x[q]; q++) plain &= name_sign(x[q]) || x[q] == '.';
          if (made || is_dec(guess_text(w, i, x))) {
            if (!how) return dec_no_ = true, (char *)0;
            nhabits = 0;
            Habit h = {w->w[i].from + a + 1, w->w[i].from + e, fmt(plain ? "%s%s%s" : "(%s)%s%s", x, *how ? fmt(".Shown(%s)", how) : ".ToString()", comma > 0 ? slice(t, comma, colon) : "")};
            ADD(habits_, nhabits, h);
            return with_habits(w->s);
          }
        }
        a = e;
      }
      continue;
    }
    if (sign(w, i, '(') && in_words(w, i + 1, numbers) && sign(w, i + 2, ')') && (!sign(w, i - 1, 'a') || in_words(w, i - 1, (const char *const[]){"return", "in", "case", "else", 0}))) { /* (decimal)x (int)d */
      int v = i + 3, e = value_end(w, v, w->n);
      if (e <= v) continue;
      char *T = guess(w, v, e), *x = bare_(w, v, e);
      bool to = same_word(w, i + 1, "decimal");
      if (!to && !is_dec(T)) continue;
      if (to && !T) return dec_no_ = true, (char *)0;
      if (to) cut_words(w, i, e, is_dec(T) ? fmt("(%s)", x) : eq(T, "double") || eq(T, "float") ? fmt("Decimal.FromReal(%s)", x) : fmt("Decimal.Whole(%s)", x));
      else cut_words(w, i, e, fmt("(%s).%s()", x, same_word(w, i + 1, "double") || same_word(w, i + 1, "float") ? "ToReal" : "ToLong"));
      return with_habits(w->s);
    }
    if (same_word(w, i, "Convert") && sign(w, i + 1, '.') && sign(w, i + 3, '(')) {
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c);
      char *T = guess(w, i + 4, m), *x = part(w, i + 4, m);
      if (same_word(w, i + 2, "ToDecimal")) { if (!T) return dec_no_ = true, (char *)0; cut_words(w, i, c + 1, eq(T, "string") ? fmt("decimal.Parse(%s)", x) : fmt("((decimal)(%s))", x)); return with_habits(w->s); }
      if (!is_dec(T)) continue;
      if (in_words(w, i + 2, (const char *const[]){"ToDouble", "ToSingle", 0})) cut_words(w, i, c + 1, fmt("((double)(%s))", x));
      else if (in_words(w, i + 2, (const char *const[]){"ToInt32", "ToInt64", 0})) cut_words(w, i, c + 1, fmt("((long)Math.Round(%s))", x));
      else return dec_no_ = true, (char *)0;
      return with_habits(w->s);
    }
    if (same_word(w, i, "Console") && in_words(w, i + 2, (const char *const[]){"WriteLine", "Write", 0}) && sign(w, i + 3, '(')) { /* Console.WriteLine(totals[k]) */
      int c = closing(w, i + 3, w->n);
      if (next_comma(w, i + 4, c) == c && anywhere_sign(w, i + 4, c, '[') && !same_word(w, c - 2, "ToString") && is_dec(guess(w, i + 4, c))) { cut_words(w, i + 4, c, fmt("(%s).ToString()", part(w, i + 4, c))); return with_habits(w->s); }
    }
    if (in_words(w, i, (const char *const[]){"Math", "decimal", 0}) && sign(w, i + 1, '.') && sign(w, i + 2, 'a') && !of_it(w, i)) {
      bool math = same_word(w, i, "Math");
      if (!sign(w, i + 3, '(')) {
        if (math) continue;
        static const char *const fixed[][2] = {{"Zero", "0,0"}, {"One", "1,0"}, {"MinusOne", "-1,0"}, {"MaxValue", "79228162514264337593543950335,0"}, {"MinValue", "-79228162514264337593543950335,0"}, {0, 0}};
        for (int k = 0; fixed[k][0]; k++) if (same_word(w, i + 2, fixed[k][0])) { cut_words(w, i, i + 3, fmt("new Decimal(%s)", fixed[k][1])); return with_habits(w->s); }
        return dec_no_ = true, (char *)0;
      }
      int c = closing(w, i + 3, w->n), m = next_comma(w, i + 4, c), m2 = m < c ? next_comma(w, m + 1, c) : c;
      char *f = word_at(w, i + 2), *x = part(w, i + 4, m);
      if (!math && (eq(f, "Parse") || eq(f, "TryParse"))) {
        int last = m;
        for (int k = i + 4; k < c; k = next_comma(w, k, c) + 1) last = k;
        char *how = m < c ? part(w, m, c) : "";
        bool styled = strstr(how, "NumberStyles") != 0, commas = !styled || strstr(how, "Number)") || strstr(how, "NumberStyles.Number") || strstr(how, "Any") || strstr(how, "Thousands") || strstr(how, "Currency"), power = strstr(how, "Any") || strstr(how, "Float") || strstr(how, "Exponent");
        char *flags = fmt("%s,%s", commas ? "true" : "false", power ? "true" : "false");
        cut_words(w, i, c + 1, eq(f, "Parse") ? fmt("Decimal.ReadAll(%s,%s)", x, flags) : fmt("Decimal.Read(%s,%s,%s%s)", x, flags, same_word(w, last, "out") && same_word(w, last + 1, "var") ? "out decimal " : "", part(w, last + 2 * (same_word(w, last, "out") && same_word(w, last + 1, "var")), c)));
        return with_habits(w->s);
      }
      if (math) { char *T = guess(w, i + 4, m), *U = m < c && (eq(f, "Max") || eq(f, "Min")) ? guess(w, m + 1, m2) : 0; if (!is_dec(T) && !is_dec(U)) continue; }
      if (eq(f, "Round")) {
        char *a = m < c ? part(w, m + 1, m2) : 0, *b = m2 < c ? part(w, m2 + 1, c) : 0;
        if (a && strstr(a, "MidpointRounding")) { b = a; a = 0; }
        if (b && !strstr(b, "AwayFromZero") && !strstr(b, "ToEven")) return dec_no_ = true, (char *)0;
        cut_words(w, i, c + 1, fmt("Decimal.RoundTo(%s,%s,%s)", x, a ? a : "0", b && strstr(b, "AwayFromZero") ? "true" : "false"));
      } else if (eq(f, "Sign")) cut_words(w, i, c + 1, fmt("Decimal.SignOf(%s)", x));
      else if (in_words(w, i + 2, (const char *const[]){"Floor", "Ceiling", "Truncate", "Abs", "Max", "Min", 0})) cut_words(w, i, i + 1, "Decimal");
      else if (!math && in_words(w, i + 2, (const char *const[]){"ToInt32", "ToInt64", 0})) cut_words(w, i, c + 1, fmt("((long)(%s))", x));
      else if (!math && eq(f, "ToDouble")) cut_words(w, i, c + 1, fmt("((double)(%s))", x));
      else if (!math && in_words(w, i + 2, (const char *const[]){"Add", "Subtract", "Multiply", "Divide", "Remainder", 0})) cut_words(w, i, c + 1, fmt("((%s)%s(%s))", x, *f == 'A' ? "+" : *f == 'S' ? "-" : *f == 'M' ? "*" : *f == 'D' ? "/" : "%", part(w, m + 1, c)));
      else return dec_no_ = true, (char *)0;
      return with_habits(w->s);
    }
    if (sign(w, i, '.') && sign(w, i + 1, 'a') && sign(w, i + 2, '(')) {
      int c = closing(w, i + 2, w->n), s = value_start(w, i);
      if (s < 0 || c >= w->n) continue;
      if (in_words(w, i + 1, (const char *const[]){"Sum", "Average", "Max", "Min", 0})) {
        char *T = guess(w, s, i), *E = T ? each_of(T) : 0, *G = i + 3 < c ? lambda_gives(w, i + 3, c) : 0;
        if (!E || !(i + 3 < c ? is_dec(G) : is_dec(E))) continue;
        cut_words(w, s, s, fmt("Decimal.%sOf(", word_at(w, i + 1)));
        cut_words(w, i, c + 1, i + 3 < c ? fmt(".Select(%s).ToList())", part(w, i + 3, c)) : ".ToList())");
        return with_habits(w->s);
      }
      if (in_words(w, i + 1, (const char *const[]){"Contains", "IndexOf", "Distinct", "GroupBy", "ToHashSet", "SequenceEqual", 0})) {
        char *T = guess(w, s, i), *E = T ? each_of(T) : 0;
        if (same_word(w, i + 1, "GroupBy") ? is_dec(lambda_gives(w, i + 3, next_comma(w, i + 3, c))) : is_dec(E)) {
          if (!same_word(w, i + 1, "Contains")) return dec_no_ = true, (char *)0;
          cut_words(w, i, c + 1, fmt(".Any(it_=>it_==%s)", part(w, i + 3, c)));
          return with_habits(w->s);
        }
      }
      if (same_word(w, i + 1, "GetValueOrDefault") && next_comma(w, i + 3, c) == c && is_dec(guess(w, s, c + 1))) { cut_words(w, c, c, ",0m"); return with_habits(w->s); }
      if (same_word(w, i + 1, "ToString") && i + 3 < c && is_dec(guess(w, s, i))) { /* d.ToString("F2",CultureInfo.InvariantCulture) */
        int m = next_comma(w, i + 3, c);
        char *f = sign(w, i + 3, '"') && m == i + 4 && w->s[w->w[i + 3].from] == '"' ? word_at(w, i + 3) : 0, *how = f ? dec_shown(slice(f, 1, (int)strlen(f) - 1)) : m == c && !f ? "" : 0;
        if (!how) return dec_no_ = true, (char *)0;
        cut_words(w, i, c + 1, *how ? fmt(".Shown(%s)", how) : ".ToString()");
        return with_habits(w->s);
      }
    }
  }
  return 0;
}
