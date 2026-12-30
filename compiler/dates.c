/* DateTime, DateOnly and TimeSpan of C#: the program gets a small struct of its own, written in C# as well. every member stands with the name that asks for it; "" is always there
     %D the type, %A what a wrong day does, %B a wrong text, %S what ToString gives, %M %W the names of months and weekdays */
static const char *const date_parts_[][2] = {
  {"", "public long Ticks;"},
  {"", "public %D(long ticks){Ticks=ticks;}"},
  {"", "static long DaysTo(int year,int month,int day){int y=month<=2?year-1:year;int m=month>2?month-3:month+9;return 365*y+y/4-y/100+y/400+(153*m+2)/5+day-307;}"},
  {"", "static int DaysOf(int year,int month){if(month==2)return year%4==0&&(year%100!=0||year%400==0)?29:28;return month==4||month==6||month==9||month==11?30:31;}"},
  {"", "static bool Fits(int year,int month,int day){return year>=1&&year<=9999&&month>=1&&month<=12&&day>=1&&day<=DaysOf(year,month);}"},
  {"", "public static %D On(int year,int month,int day){if(!Fits(year,month,day))%A return new %D(DaysTo(year,month,day)*864000000000);}"},
  {"%At", "public static %D At(int year,int month,int day,int hour,int minute,int second){if(!Fits(year,month,day)||hour<0||hour>23||minute<0||minute>59||second<0||second>59)%A return new %D((DaysTo(year,month,day)*86400+hour*3600+minute*60+second)*10000000);}"},
  {"", "static int Of(long ticks,int which){long z=ticks/864000000000+306;long e=z%146097;long y=(e-e/1460+e/36524-e/146096)/365;long n=e-(365*y+y/4-y/100);long m=(5*n+2)/153;if(which==2)return (int)(n-(153*m+2)/5+1);if(which==1)return (int)(m<10?m+3:m-9);return (int)(y+z/146097*400+(m<10?0:1));}"},
  {"", "public int Year=>Of(Ticks,0);"},
  {"", "public int Month=>Of(Ticks,1);"},
  {"", "public int Day=>Of(Ticks,2);"},
  {"", "public int Hour=>(int)(Ticks/36000000000%24);"},
  {"", "public int Minute=>(int)(Ticks/600000000%60);"},
  {"", "public int Second=>(int)(Ticks/10000000%60);"},
  {"Millisecond", "public int Millisecond=>(int)(Ticks/10000%1000);"},
  {"DayNumber", "public int DayNumber=>(int)(Ticks/864000000000);"},
  {"DayOfYear", "public int DayOfYear=>(int)(Ticks/864000000000-DaysTo(Of(Ticks,0),1,1)+1);"},
  {"DayOfWeek", "public DayOfWeek DayOfWeek{get{long n=(Ticks/864000000000+1)%7;if(n==0)return DayOfWeek.Sunday;if(n==1)return DayOfWeek.Monday;if(n==2)return DayOfWeek.Tuesday;if(n==3)return DayOfWeek.Wednesday;if(n==4)return DayOfWeek.Thursday;if(n==5)return DayOfWeek.Friday;return DayOfWeek.Saturday;}}"},
  {"Date", "public %D Date=>new %D(Ticks-Ticks%864000000000);"},
  {"TimeOfDay", "public TimeSpan TimeOfDay=>new TimeSpan(Ticks%864000000000);"},
  {"", "static %D Moved(long ticks){if(ticks<0||ticks>3155378975999999999)%U return new %D(ticks);}"},
  {"AddTicks", "public %D AddTicks(long n){return Moved(Ticks+n);}"},
  {"AddDays", "public %D AddDays(double n){return Moved(Ticks+(long)n*864000000000+(long)((n-(long)n)*864000000000.0));}"},
  {"AddHours", "public %D AddHours(double n){return Moved(Ticks+(long)n*36000000000+(long)((n-(long)n)*36000000000.0));}"},
  {"AddMinutes", "public %D AddMinutes(double n){return Moved(Ticks+(long)n*600000000+(long)((n-(long)n)*600000000.0));}"},
  {"AddSeconds", "public %D AddSeconds(double n){return Moved(Ticks+(long)n*10000000+(long)((n-(long)n)*10000000.0));}"},
  {"AddMilliseconds", "public %D AddMilliseconds(double n){return Moved(Ticks+(long)n*10000+(long)((n-(long)n)*10000.0));}"},
  {"AddMonths", "public %D AddMonths(int n){int at=Of(Ticks,0)*12+Of(Ticks,1)-1+n;int year=at/12;int month=at%12+1;if(at<12||year>9999)%U return new %D(DaysTo(year,month,Math.Min(Of(Ticks,2),DaysOf(year,month)))*864000000000+Ticks%864000000000);}"},
  {"AddYears", "public %D AddYears(int n){int year=Of(Ticks,0)+n;int month=Of(Ticks,1);if(year<1||year>9999)%U return new %D(DaysTo(year,month,Math.Min(Of(Ticks,2),DaysOf(year,month)))*864000000000+Ticks%864000000000);}"},
  {"", "public int CompareTo(%D b){return Ticks<b.Ticks?-1:Ticks>b.Ticks?1:0;}"},
  {"%Compare", "public static int Compare(%D a,%D b){return a.CompareTo(b);}"},
  {"", "public static bool operator<(%D a,%D b){return a.Ticks<b.Ticks;}"},
  {"", "public static bool operator>(%D a,%D b){return a.Ticks>b.Ticks;}"},
  {"", "public static bool operator<=(%D a,%D b){return a.Ticks<=b.Ticks;}"},
  {"", "public static bool operator>=(%D a,%D b){return a.Ticks>=b.Ticks;}"},
  {"%Span", "public static TimeSpan operator-(%D a,%D b){return new TimeSpan(a.Ticks-b.Ticks);}"},
  {"%SpanMore", "public static %D operator+(%D a,TimeSpan b){return new %D(a.Ticks+b.Ticks);}public static %D operator-(%D a,TimeSpan b){return new %D(a.Ticks-b.Ticks);}"},
  {"DaysInMonth", "public static int DaysInMonth(int year,int month){if(!Fits(year,month,1))%A return DaysOf(year,month);}"},
  {"IsLeapYear", "public static bool IsLeapYear(int year){return DaysOf(year,2)==29;}"},
  {"%Now", "public static %D Now(int which){var now=which==1?date.now().utc():date.now();return new %D((DaysTo(now.year,now.month,now.day)*86400+(which==2?0:now.hour*3600+now.minute*60+now.second))*10000000+(which==2?0:now.nanosecond/100));}"},
  {"%Scan", "static bool Scan(string text,string format,out %D made){int[] got=new int[6];got[0]=1;got[1]=1;got[2]=1;int at=0;int i=0;made=new %D(0);while(i<format.Length){char c=format[i];int n=1;while(i+n<format.Length&&format[i+n]==c)n++;int which=\"yMdHms\".IndexOf(c);if(which<0){if(at>=text.Length||text[at]!=c)return false;at++;i++;continue;}int most=n==1?2:n;int start=at;int value=0;while(at<text.Length&&at-start<most&&text[at]>='0'&&text[at]<='9'){value=value*10+(text[at]-'0');at++;}if(at-start<n)return false;got[which]=value;i+=n;}if(at!=text.Length||!Fits(got[0],got[1],got[2])||got[3]>23||got[4]>59||got[5]>59)return false;made=new %D((DaysTo(got[0],got[1],got[2])*86400+got[3]*3600+got[4]*60+got[5])*10000000);return true;}"},
  {"TryParseExact", "public static bool TryParseExact(string text,string format,out %D made){if(text==null){made=new %D(0);return false;}return Scan(text,format,out made);}"},
  {"ParseExact", "public static %D ParseExact(string text,string format){if(!Scan(text,format,out %D made))%B return made;}"},
  {"%Guess", "static bool Guess(string text,out %D made){made=new %D(0);string s=text.Trim();foreach(string day in new[]{\"yyyy-M-d\",\"yyyy/M/d\",\"M/d/yyyy\",\"yyyy-M\"})foreach(string time in new[]{\"\",\" H:m\",\" H:m:s\",\"TH:m\",\"TH:m:s\"})if(Scan(s,day+time,out made))return true;return false;}"},
  {"TryParse", "public static bool TryParse(string text,out %D made){if(text==null){made=new %D(0);return false;}return Guess(text,out made);}"},
  {"Parse", "public static %D Parse(string text){if(!Guess(text,out %D made))%B return made;}"},
  {"%FromTime", "public static DateOnly FromDateTime(DateTime t){return new DateOnly(t.Ticks-t.Ticks%864000000000);}"},
  {"FromDayNumber", "public static %D FromDayNumber(int n){return Moved(n*864000000000);}"},
  {"%ToTime", "public DateTime ToDateTime(TimeOfClock t){return new DateTime(Ticks+t.Ticks);}"},
  {"%Written", "static string Padded(int n,int width){return n.ToString().PadLeft(width,'0');}"},
  {"%Names", "static string MonthName(int n){if(n==1)return \"January\";if(n==2)return \"February\";if(n==3)return \"March\";if(n==4)return \"April\";if(n==5)return \"May\";if(n==6)return \"June\";if(n==7)return \"July\";if(n==8)return \"August\";if(n==9)return \"September\";if(n==10)return \"October\";if(n==11)return \"November\";return \"December\";}"},
  {"%Names", "static string WeekdayName(long n){if(n==0)return \"Sunday\";if(n==1)return \"Monday\";if(n==2)return \"Tuesday\";if(n==3)return \"Wednesday\";if(n==4)return \"Thursday\";if(n==5)return \"Friday\";return \"Saturday\";}"},
  {"%Written", "public string Written(string format){var sb=new StringBuilder();int i=0;while(i<format.Length){char c=format[i];int n=1;if(c=='\\''){int e=format.IndexOf('\\'',i+1);if(e<0)e=format.Length;sb.Append(format.Substring(i+1,e-i-1));i=e+1;continue;}if(c=='\\\\'&&i+1<format.Length){sb.Append(format[i+1]);i+=2;continue;}while(i+n<format.Length&&format[i+n]==c)n++;if(c=='y')sb.Append(Padded(n<=2?this.Year%100:this.Year,n));else if(c=='M'&&n<=2)sb.Append(Padded(this.Month,n));%Melse if(c=='d'&&n<=2)sb.Append(Padded(this.Day,n));%Welse if(c=='H')sb.Append(Padded(this.Hour,Math.Min(n,2)));else if(c=='h')sb.Append(Padded((this.Hour+11)%12+1,Math.Min(n,2)));else if(c=='m')sb.Append(Padded(this.Minute,Math.Min(n,2)));else if(c=='s')sb.Append(Padded(this.Second,Math.Min(n,2)));else if(c=='f'){int part=(int)(Ticks%10000000);sb.Append(Padded(part,7).Substring(0,Math.Min(n,7)));}else if(c=='t'){string half=this.Hour<12?\"AM\":\"PM\";sb.Append(n==1?half.Substring(0,1):half);}else for(int k=0;k<n;k++)sb.Append(c);i+=n;}return sb.ToString();}"},
  {"", "public override string ToString(){return %S;}"},
  {0, 0}};
static const char *const span_parts_[][2] = {
  {"", "public long Ticks;"},
  {"", "public TimeSpan(long ticks){Ticks=ticks;}"},
  {"%Of", "public static TimeSpan Of(long days,long hours,long minutes,long seconds){return new TimeSpan((days*86400+hours*3600+minutes*60+seconds)*10000000);}"},
  {"Days", "public int Days=>(int)(Ticks/864000000000);"},
  {"Hours", "public int Hours=>(int)(Ticks/36000000000%24);"},
  {"Minutes", "public int Minutes=>(int)(Ticks/600000000%60);"},
  {"Seconds", "public int Seconds=>(int)(Ticks/10000000%60);"},
  {"Milliseconds", "public int Milliseconds=>(int)(Ticks/10000%1000);"},
  {"TotalDays", "public double TotalDays=>Ticks/864000000000.0;"},
  {"TotalHours", "public double TotalHours=>Ticks/36000000000.0;"},
  {"TotalMinutes", "public double TotalMinutes=>Ticks/600000000.0;"},
  {"TotalSeconds", "public double TotalSeconds=>Ticks/10000000.0;"},
  {"TotalMilliseconds", "public double TotalMilliseconds=>Ticks/10000.0;"},
  {"FromDays", "public static TimeSpan FromDays(double n){return new TimeSpan((long)(n*864000000000.0));}"},
  {"FromTicks", "public static TimeSpan FromTicks(long n){return new TimeSpan(n);}"},
  {"FromHours", "public static TimeSpan FromHours(double n){return new TimeSpan((long)(n*36000000000.0));}"},
  {"FromMinutes", "public static TimeSpan FromMinutes(double n){return new TimeSpan((long)(n*600000000.0));}"},
  {"FromSeconds", "public static TimeSpan FromSeconds(double n){return new TimeSpan((long)(n*10000000.0));}"},
  {"FromMilliseconds", "public static TimeSpan FromMilliseconds(double n){return new TimeSpan((long)(n*10000.0));}"},
  {"Duration", "public TimeSpan Duration(){return new TimeSpan(Math.Abs(Ticks));}"},
  {"", "public int CompareTo(TimeSpan b){return Ticks<b.Ticks?-1:Ticks>b.Ticks?1:0;}"},
  {"", "public static bool operator<(TimeSpan a,TimeSpan b){return a.Ticks<b.Ticks;}"},
  {"", "public static bool operator>(TimeSpan a,TimeSpan b){return a.Ticks>b.Ticks;}"},
  {"", "public static bool operator<=(TimeSpan a,TimeSpan b){return a.Ticks<=b.Ticks;}"},
  {"", "public static bool operator>=(TimeSpan a,TimeSpan b){return a.Ticks>=b.Ticks;}"},
  {"", "public static TimeSpan operator+(TimeSpan a,TimeSpan b){return new TimeSpan(a.Ticks+b.Ticks);}"},
  {"", "public static TimeSpan operator-(TimeSpan a,TimeSpan b){return new TimeSpan(a.Ticks-b.Ticks);}"},
  {"%SpanTimes", "public static TimeSpan operator*(TimeSpan a,double b){return new TimeSpan((long)Math.Round(a.Ticks*b));}public static TimeSpan operator*(double b,TimeSpan a){return new TimeSpan((long)Math.Round(a.Ticks*b));}public static TimeSpan operator/(TimeSpan a,double b){return new TimeSpan((long)Math.Round(a.Ticks/b));}public static double operator/(TimeSpan a,TimeSpan b){return (double)a.Ticks/b.Ticks;}"},
  {"", "static string Two(long n){return n.ToString().PadLeft(2,'0');}"},
  {"", "public override string ToString(){long t=Math.Abs(Ticks);string s=Two(t/36000000000%24)+\":\"+Two(t/600000000%60)+\":\"+Two(t/10000000%60);if(t>=864000000000)s=(t/864000000000)+\".\"+s;if(t%10000000!=0)s+=\".\"+(t%10000000).ToString().PadLeft(7,'0');return Ticks<0?\"-\"+s:s;}"},
  {"%SpanWritten", "public string Written(string format){long t=Math.Abs(Ticks);var sb=new StringBuilder();int i=0;while(i<format.Length){char c=format[i];if(c=='\\\\'&&i+1<format.Length){sb.Append(format[i+1]);i+=2;continue;}int n=1;while(i+n<format.Length&&format[i+n]==c)n++;long value=c=='d'?t/864000000000:c=='h'?t/36000000000%24:c=='m'?t/600000000%60:c=='s'?t/10000000%60:-1;if(value>=0)sb.Append(value.ToString().PadLeft(n,'0'));else if(c=='f')sb.Append((t%10000000).ToString().PadLeft(7,'0').Substring(0,Math.Min(n,7)));else for(int k=0;k<n;k++)sb.Append(c);i+=n;}return sb.ToString();}"},
  {0, 0}};
static bool date_like(const char *x) { /* yyyy-MM-dd, HH:mm, hh\:mm: letters that no format of a number has */
  static const char *const its[] = {"yy", "MM", "dd", "HH", "hh", "mm", "ss", 0};
  if (strchr(x, '#') || strchr(x, '{')) return false;
  for (int k = 0; its[k]; k++) if (strstr(x, its[k])) return true;
  return false;
}
static bool date_format(Words *w, int i, int e) { /* "yyyy-MM-dd", or the name of a constant that is one */
  if (e == i + 2 && sign(w, i, '@') && sign(w, i + 1, '"')) i++;
  if (e != i + 1) return false;
  if (sign(w, i, '"')) return w->s[w->w[i].from] != '$' && date_like(word_at(w, i));
  if (sign(w, i, 'a')) for (int d = 1; d + 2 < w->n; d++) if (same_word(w, d, word_at(w, i)) && sign(w, d + 1, '=') && sign(w, d + 2, '"') && sign(w, d + 3, ';') && date_like(word_at(w, d + 2))) return true;
  return false;
}
static char *days_said_in(char *x) { /* $"{d.ToString("yyyy-MM-dd")}": Written, the same as outside of a text */
  Buf b = {0};
  bool any = false;
  put(&b, "");
  for (int i = 0; x[i];) {
    if (strncmp(x + i, ".ToString(\"", 11)) { put(&b, slice(x, i, i + 1)); i++; continue; }
    int q = i + 11, e = q;
    while (x[e] && x[e] != '"') e += x[e] == '\\' && x[e + 1] ? 2 : 1;
    if (!x[e] || !date_like(slice(x, q, e))) { put(&b, slice(x, i, q)); i = q; continue; }
    int z = e + 1, d = 0;
    for (; x[z] && (d || x[z] != ')'); z++) d += x[z] == '(' ? 1 : x[z] == ')' ? -1 : 0;
    if (!x[z]) return 0;
    put(&b, fmt(".Written(\"%s\")", slice(x, q, e)));
    any = true;
    i = z + 1;
  }
  return any ? b.p : 0;
}
static char *dated(char *x);
static char *dated_in(char *x) { /* a hole with a text in it: {(back is {} b?$"back {b:MM/dd}":"out")}. 0: there is none */
  Buf b = {0};
  bool any = false;
  put(&b, "");
  for (int i = 0; x[i];) {
    if (x[i] != '"') { put(&b, slice(x, i, i + 1)); i++; continue; }
    int e = i + 1, in = 0;
    bool holes = i && x[i - 1] == '$';
    for (; x[e]; e++) {
      if (x[e] == '\\' && x[e + 1]) { e++; continue; }
      if (holes && x[e] == '{') { if (!in && x[e + 1] == '{') e++; else in++; continue; }
      if (holes && x[e] == '}' && in) { in--; continue; }
      if (x[e] != '"') continue;
      if (!in) break;
      for (e++; x[e] && x[e] != '"'; e++) if (x[e] == '\\' && x[e + 1]) e++; /* a text in a hole of it */
      if (!x[e]) return 0;
    }
    if (!x[e]) return 0;
    char *own = slice(x, i, e + 1), *now = holes ? dated(own) : 0;
    any |= now != 0;
    put(&b, now ? now : own);
    i = e + 1;
  }
  return any ? b.p : 0;
}
static char *dated(char *x) { /* $"{d:yyyy-MM-dd} {d,12:HH:mm}": $"{d.Written("yyyy-MM-dd")} {d.Written("HH:mm"),12}". 0: there is none */
  Buf b = {0};
  bool any = false;
  put(&b, "");
  for (int i = 0; x[i];) {
    if (x[i] != '{' || x[i + 1] == '{') { int n = x[i] == '{' ? 2 : 1; put(&b, slice(x, i, i + n)); i += n; continue; }
    int d = 0, e = i + 1, comma = -1, colon = -1, ask = 0;
    for (; x[e]; e++) {
      if (x[e] == '"') { for (e++; x[e] && x[e] != '"'; e++) if (x[e] == '\\' && x[e + 1]) e++; if (!x[e]) return 0; continue; }
      if (strchr("([{", x[e])) d++;
      if (x[e] == '}' && !d) break;
      if (strchr(")]}", x[e])) d--;
      if (d) continue;
      if (x[e] == '?' && x[e + 1] != '.' && x[e + 1] != '?' && x[e - 1] != '?') ask++;
      if (x[e] == ',' && comma < 0) comma = e;
      if (x[e] == ':' && ask) { ask--; continue; }
      if (x[e] == ':') { colon = e; while (x[e] && x[e] != '}') e++; break; }
    }
    if (!x[e]) return 0;
    char *how = colon > 0 ? slice(x, colon + 1, e) : "";
    if (colon < 0 || !date_like(how)) { char *own = slice(x, i, e + 1), *now = strstr(own, "$\"") ? dated_in(own) : 0; any |= now != 0; put(&b, now ? now : own); i = e + 1; continue; }
    any = true;
    int end = comma > 0 && comma < colon ? comma : colon;
    char *V = slice(x, i + 1, end);
    bool whole = true; /* {end-TimeSpan.FromHours(3):HH:mm} */
    for (int k = 0, in = 0; V[k]; k++) { if (V[k] == '"') { for (k++; V[k] && V[k] != '"'; k++) if (V[k] == '\\' && V[k + 1]) k++; if (!V[k]) break; continue; } if (strchr("([{", V[k])) in++; if (strchr(")]}", V[k])) in--; if (!in && strchr("+-*/?", V[k]) && !(V[k] == '?' && V[k + 1] == '.')) whole = false; }
    put(&b, fmt("{%s%s%s.Written(\"%s\")%s}", whole ? "" : "(", V, whole ? "" : ")", how, slice(x, end, colon)));
    i = e + 1;
  }
  return any ? b.p : 0;
}
static char *no_dates(Words *w) {
  bool day = false, only = false, span = false, all = true, caught = false, written = false, asks = false;
  for (int i = 0; i + 1 < w->n; i++) {
    if (in_words(w, i, (const char *const[]){"struct", "class", "enum", 0}) && in_words(w, i + 1, (const char *const[]){"DateTime", "DateOnly", "TimeSpan", "DayOfWeek", 0})) return 0;
    if (in_words(w, i, (const char *const[]){"DateTimeOffset", "TimeOnly", "TimeZoneInfo", "Stopwatch", "DateTimeKind", 0})) return 0;
    if (same_word(w, i, "DateTime")) { day = true; all &= sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"DaysInMonth", "IsLeapYear", 0}); }
    only |= same_word(w, i, "DateOnly");
    span |= same_word(w, i, "TimeSpan") || (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strstr(word_at(w, i), "TimeSpan.From"));
    caught |= same_word(w, i, "catch");
  }
  if (!span && !only && (!day || all)) return 0;
  const char *D = only ? "DateOnly" : "DateTime";
  bool both = day && only;
  bool at = false, of = false, now = false, compare = false, loose = anywhere(w, 0, w->n, "DaysInMonth");
  nhabits = 0;
  for (int i = 1; i + 1 < w->n; i++) {
    if (sign(w, i, '"') && w->s[w->w[i].from] == '$') { char *y = days_said_in(word_at(w, i)), *x = dated(y ? y : word_at(w, i)); if (!x) x = y; if (x) { cut_words(w, i, i + 1, fmt("$%s", *x == '$' ? x + 1 : x)); written = true; } continue; }
    if (both) D = same_word(w, i, "DateOnly") ? "DateOnly" : "DateTime";
    bool its = same_word(w, i, D);
    if (its && sign(w, i + 1, '(') && same_word(w, i - 1, "new")) { /* new DateTime(2024,1,5) */
      int c = closing(w, i + 1, w->n), many = 0;
      for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1) many++;
      static const int top_[] = {9999, 12, 28, 23, 59, 59};
      for (int a = i + 2, k = 0; a < c && k < 6; a = next_comma(w, a, c) + 1, k++) if (next_comma(w, a, c) != a + 1 || !sign(w, a, '0') || atoi(word_at(w, a)) > top_[k] || (k < 3 && atoi(word_at(w, a)) < 1)) loose = true; /* a date that may be none */
      if (many == 3) cut_words(w, i - 1, i + 1, fmt("%s.On", D));
      else if (many == 6) { cut_words(w, i - 1, i + 1, fmt("%s.At", D)); at = true; }
      else if (!many) cut_words(w, i + 2, i + 2, "0");
      else if (many != 1) return 0;
      continue;
    }
    if (same_word(w, i, "TimeSpan") && sign(w, i + 1, '(') && same_word(w, i - 1, "new")) {
      int c = closing(w, i + 1, w->n), many = 0;
      for (int a = i + 2; a < c; a = next_comma(w, a, c) + 1) many++;
      if (many == 3 || many == 4) { cut_words(w, i - 1, i + 2, many == 3 ? "TimeSpan.Of(0," : "TimeSpan.Of("); of = true; }
      else if (many != 1) return 0;
      continue;
    }
    if ((its || same_word(w, i, "TimeSpan")) && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"MinValue", "MaxValue", "Zero", "UnixEpoch", 0})) {
      const char *n = same_word(w, i + 2, "MaxValue") ? its ? eq(D, "DateOnly") ? "3155378112000000000" : "3155378975999999999" : "9223372036854775807" : same_word(w, i + 2, "UnixEpoch") ? "621355968000000000" : its || same_word(w, i + 2, "Zero") ? "0" : 0;
      if (!n) return 0;
      cut_words(w, i, i + 3, fmt("new %s(%s)", its ? D : "TimeSpan", n));
      i += 2;
      continue;
    }
    if (its && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"Now", "UtcNow", "Today", 0}) && !sign(w, i + 3, '(')) {
      cut_words(w, i + 2, i + 3, same_word(w, i + 2, "Now") ? "Now(0)" : same_word(w, i + 2, "UtcNow") ? "Now(1)" : "Now(2)");
      now = true;
      i += 2;
      continue;
    }
    if (its && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"TryParseExact", "ParseExact", "TryParse", "Parse", 0}) && sign(w, i + 3, '(')) { /* without CultureInfo.InvariantCulture,DateTimeStyles.None */
      int c = closing(w, i + 3, w->n), n = 0, keep = strstr(word_at(w, i + 2), "Exact") ? 2 : 1;
      if (keep == 2) { int a = next_comma(w, i + 4, c) + 1, e = next_comma(w, a, c); if (!date_format(w, a, e)) return 0; }
      for (int a = i + 4; a < c; n++) {
        int e = next_comma(w, a, c);
        if (n >= keep && !same_word(w, a, "out")) {
          bool plain = (same_word(w, a, "null") && e == a + 1) || (same_word(w, a, "CultureInfo") && same_word(w, a + 2, "InvariantCulture") && e == a + 3) || (same_word(w, a, "DateTimeStyles") && same_word(w, a + 2, "None") && e == a + 3);
          if (!plain) return 0;
          cut_words(w, a - 1, e, "");
        }
        a = e + 1;
      }
      i += 3;
      continue;
    }
    if (its && sign(w, i + 1, '.') && same_word(w, i + 2, "Compare")) compare = true;
    if (its && sign(w, i + 1, '.') && eq(D, "DateOnly") && in_words(w, i + 2, (const char *const[]){both ? "FromDateTime" : "FromDayNumber", "FromDayNumber", 0})) { i += 2; continue; }
    if (its && sign(w, i + 1, '.') && in_words(w, i + 2, (const char *const[]){"FromDateTime", "FromDayNumber", "SpecifyKind", "FromFileTime", "FromOADate", 0})) return 0;
    if (same_word(w, i, "ToString") && sign(w, i - 1, '.') && sign(w, i + 1, '(')) { /* d.ToString("yyyy-MM-dd",CultureInfo.InvariantCulture) */
      int c = closing(w, i + 1, w->n), e = next_comma(w, i + 2, c);
      if (e <= i + 2 || !date_format(w, i + 2, e)) continue;
      cut_words(w, i, i + 1, "Written");
      if (e < c) cut_words(w, e, c, "");
      written = true;
      i = e;
      continue;
    }
    if ((its || same_word(w, i, "TimeSpan")) && sign(w, i + 1, 'a') && !sign(w, i - 1, '<')) { /* a field starts as 0 */
      int h = header_start(w, i), o = h - 1;
      if (sign(w, o, ';') || sign(w, o, '}') || sign(w, o, '{')) for (int d = 0; o >= 0; o--) { if (sign(w, o, '}')) d++; if (sign(w, o, '{') && d-- == 0) break; }
      bool type = false;
      for (int k = o > 0 ? header_start(w, o) : o; k < o; k++) type |= in_words(w, k, (const char *const[]){"class", "struct", 0});
      if (o < 1 || !type || anywhere(w, h, i, "readonly") || anywhere(w, h, i, "static")) continue;
      const char *T = its ? D : "TimeSpan";
      if (sign(w, i + 2, ';')) cut_words(w, i + 2, i + 2, fmt("=new %s(0)", T));
      else if (sign(w, i + 2, '{') && same_word(w, i + 3, "get")) { int z = closing(w, i + 2, w->n); if (!sign(w, z + 1, '=')) cut_words(w, z + 1, z + 1, fmt("=new %s(0);", T)); }
    }
  }
  bool subtracts = false; /* DateTime - DateTime is a TimeSpan */
  for (int i = 1; i < w->n; i++) subtracts |= sign(w, i, '-') && !sign(w, i + 1, '-') && !sign(w, i + 1, '=') && !sign(w, i - 1, '-') && strchr("a)]", w->w[i - 1].k);
  bool with_span = day && (span || anywhere(w, 0, w->n, "TimeOfDay") || (subtracts && (anywhere(w, 0, w->n, "Days") || anywhere(w, 0, w->n, "TotalDays") || anywhere(w, 0, w->n, "TotalHours") || anywhere(w, 0, w->n, "TotalMinutes") || anywhere(w, 0, w->n, "TotalSeconds"))));
  for (int i = 2; i + 1 < w->n && day && subtracts && !with_span; i++) { /* a.When-b.When, and nothing asks for its hours: it is shown as it is */
    if (!sign(w, i, '-') || !strchr("a)]", w->w[i - 1].k) || !sign(w, i + 1, 'a') || same_word(w, i + 1, "new")) continue;
    int s = value_start(w, i), e = path_end(w, i + 1) + 1;
    while ((sign(w, e, '(') || sign(w, e, '[')) && closing(w, e, w->n) < w->n) e = closing(w, e, w->n) + 1;
    char *L = s < 0 ? 0 : guess(w, s, i), *R = guess(w, i + 1, e);
    with_span = L && R && eq(no_ask(L), "DateTime") && eq(no_ask(R), "DateTime");
  }
  if (only && !day && anywhere(w, 0, w->n, "TimeOfDay")) return 0;
  asks = anywhere(w, 0, w->n, "TryParse") || anywhere(w, 0, w->n, "Parse");
  bool times = false; /* span*2 */
  for (int i = 1; i < w->n && !times; i++) times = (sign(w, i, '*') || sign(w, i, '/')) || (sign(w, i, '"') && w->s[w->w[i].from] == '$' && strpbrk(word_at(w, i), "*/"));
  bool names = false;
  for (int i = 0; i < w->n; i++) names |= sign(w, i, '"') && (strstr(word_at(w, i), "MMM") || strstr(word_at(w, i), "ddd"));
  Buf own = {0};
  put(&own, "");
  if (anywhere(w, 0, w->n, "DayOfWeek")) put(&own, "enum DayOfWeek{Sunday,Monday,Tuesday,Wednesday,Thursday,Friday,Saturday}\n");
#define OUT_(kind, said) (caught ? "throw new " kind "(\"" said "\");" : "{Console.Error.WriteLine(\"Unhandled exception. System." kind ": " said "\");Environment.Exit(134);}")
  const char *bad = OUT_("FormatException", "String was not recognized as a valid DateTime.");
  bool named_ = caught; /* d.AddDays(n) stands in properties and in texts: that it leaves the years 1 to 9999 is thrown only where somebody waits for that */
  caught = named_ && loose;
  const char *wrong = OUT_("ArgumentOutOfRangeException", "Year, Month, and Day parameters describe an un-representable DateTime.");
  caught = false;
  for (int i = 0; i + 2 < w->n; i++) caught |= named_ && same_word(w, i, "ArgumentOutOfRangeException");
  const char *far_off = OUT_("ArgumentOutOfRangeException", "The added or subtracted value results in an un-representable DateTime.");
  caught = named_;
  for (int turn = 0; turn < 3; turn++) { /* the DateOnly of a program that has a DateTime too is the last one */
    int t = turn == 1;
    if (t ? !(span || with_span) : turn ? !both : !(day || only)) continue;
    if (both) D = turn ? "DateOnly" : "DateTime";
    only = eq(D, "DateOnly");
    put(&own, t ? "struct TimeSpan{" : fmt("struct %s{", D));
    for (int q = 0; (t ? span_parts_ : date_parts_)[q][1]; q++) {
      const char *name = (t ? span_parts_ : date_parts_)[q][0], *p = (t ? span_parts_ : date_parts_)[q][1];
      bool it = !*name || (*name != '%' && anywhere(w, 0, w->n, name));
      if (eq(name, "%At")) it = at && !only;
      if (eq(name, "%FromTime")) it = both && only && anywhere(w, 0, w->n, "FromDateTime");
      if (eq(name, "%ToTime")) it = both && only && class_named(w, "TimeOfClock") >= 0 && anywhere(w, 0, w->n, "ToDateTime");
      if (eq(name, "%Of")) it = of;
      if (eq(name, "%Now")) it = now && !only;
      if (eq(name, "%Compare")) it = compare;
      if (eq(name, "%Span")) it = with_span && !only;
      if (eq(name, "%SpanTimes")) it = times;
      if (eq(name, "%SpanMore")) it = with_span && !only;
      if (eq(name, "%Scan")) it = asks || anywhere(w, 0, w->n, "TryParseExact") || anywhere(w, 0, w->n, "ParseExact");
      if (eq(name, "%Guess")) it = asks;
      if (eq(name, "%Written")) it = true;
      if (eq(name, "%SpanWritten")) it = written;
      if (eq(name, "%Names")) it = names;
      if (!it && *name != '%') for (int k = 0; k < w->n && !it; k++) it = sign(w, k, '"') && w->s[w->w[k].from] == '$' && strstr(word_at(w, k), fmt(".%s", name)) != 0;
      if (!it) continue;
      if (both && only && !t && eq(name, "TimeOfDay")) continue;
      for (const char *c = p; *c;) {
        const char *m = strchr(c, '%');
        if (!m) { put(&own, c); break; }
        put(&own, slice(c, 0, (int)(m - c)));
        if (m[1] == 'D') put(&own, D);
        else if (m[1] == 'A') put(&own, wrong);
        else if (m[1] == 'U') put(&own, far_off);
        else if (m[1] == 'B') put(&own, bad);
        else if (m[1] == 'S') put(&own, only ? "Written(\"MM/dd/yyyy\")" : "Written(\"MM/dd/yyyy HH:mm:ss\")");
        else if (m[1] == 'M') put(&own, names ? "else if(c=='M')sb.Append(n==3?MonthName(this.Month).Substring(0,3):MonthName(this.Month));" : "");
        else if (m[1] == 'W') put(&own, names ? "else if(c=='d'){string day=WeekdayName((Ticks/864000000000+1)%7);sb.Append(n==3?day.Substring(0,3):day);}" : "");
        else { put(&own, "%"); c = m + 1; continue; }
        c = m + 2;
      }
    }
    put(&own, "}\n");
  }
  int top = 0;
  for (int m = 0; m < w->n; m++) if (sign(w, m, '{')) { top = header_start(w, m); break; }
  cut_words(w, top, top, own.p);
  return with_habits(w->s);
}
