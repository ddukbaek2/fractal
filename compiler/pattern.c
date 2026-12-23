/* is a pattern that is written in the program a right one? it says the same as std/inner/PatternReader.fractal. included by check.c */

typedef struct { const char *s; int64_t n, at; char *names[1000]; int groups, inside; char *wrong; } Pat;
typedef struct { double steps; bool empty, first; } Size; /* how large it gets, whether it can be nothing, whether it begins with the beginning of the text */
static Size pat_either(Pat *p);
static Size pat_wrong(Pat *p, const char *what, int64_t at) {
  if (!p->wrong) p->wrong = p->n > 200 ? fmt("%s, at %d of the pattern", what, (int)at) : fmt("%s, at %d in %.*s", what, (int)at, (int)p->n, p->s);
  return (Size){0};
}
static int pat_next(Pat *p) { return p->at < p->n ? (unsigned char)p->s[p->at] : -1; }
static bool pat_take(Pat *p, const char *part) {
  int64_t k = (int64_t)strlen(part);
  if (p->n - p->at < k || memcmp(p->s + p->at, part, (size_t)k)) return false;
  p->at += k;
  return true;
}
static int pat_code(Pat *p) { /* the next character. it goes on behind it */
  int c = pat_next(p), more = c < 0xC0 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
  p->at++;
  if (more) c &= 63 >> more;
  while (more-- && p->at < p->n) c = c << 6 | ((unsigned char)p->s[p->at++] & 63);
  return c;
}
static int pat_digits(Pat *p) {
  int v = -1;
  while (pat_next(p) >= '0' && pat_next(p) <= '9') { v = (v < 0 ? 0 : v) * 10 + pat_next(p) - '0'; if (v > 1000000) v = 1000000; p->at++; }
  return v;
}
static bool pat_counts(Pat *p, int *least, int *most) {
  int64_t from = p->at;
  if (!pat_take(p, "{")) return false;
  int a = pat_digits(p), b = a;
  if (pat_take(p, ",")) {
    b = pat_digits(p);
    if (a < 0 && b >= 0 && pat_take(p, "}")) { pat_wrong(p, fmt("write {0,%d}", b), from); return false; }
  }
  if (a < 0 || !pat_take(p, "}")) { p->at = from; return false; }
  if (a > 1000 || b > 1000) pat_wrong(p, "a repeat goes up to 1000", from);
  if (b >= 0 && b < a) pat_wrong(p, "the smaller number comes first", from);
  *least = a;
  *most = b;
  return true;
}
static Size pat_repeats(Pat *p, Size x) {
  int64_t place = p->at;
  int least = 0, most = -1, a, b;
  if (p->wrong) return x;
  if (pat_take(p, "*")) ;
  else if (pat_take(p, "+")) least = 1;
  else if (pat_take(p, "?")) most = 1;
  else if (!pat_counts(p, &least, &most)) return x;
  pat_take(p, "?");
  if (pat_next(p) == '+') return pat_wrong(p, "a repeat with + behind it is not needed here, no pattern takes long", p->at);
  if (pat_next(p) == '*' || pat_next(p) == '?' || pat_counts(p, &a, &b)) return pat_wrong(p, "two repeats in a row: put the first into (?:...)", place);
  double steps = most < 0 ? x.steps + 1 + (least ? (least - 1) * x.steps : x.empty) : most * x.steps + most - least;
  return (Size){steps, x.empty || !least, false};
}
static int pat_number(Pat *p, int64_t from, int size) {
  int64_t end = p->at + size, value = 0;
  bool braces = pat_take(p, "{");
  for (;;) {
    if (braces ? p->at > from + 3 && pat_take(p, "}") : p->at == end) return (int)value;
    int c = pat_next(p), x = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1;
    if (x < 0 || value * 16 + x > 0x10FFFF) { pat_wrong(p, "a character by its number is \\x41 or \\x{1F600}", from); return 0; }
    value = value * 16 + x;
    p->at++;
  }
}
static int pat_letter(Pat *p, int64_t from) { /* behind a \ */
  if (p->at == p->n) { pat_wrong(p, "behind a \\ something has to follow", from); return 0; }
  int c = pat_code(p);
  bool digits = pat_next(p) >= '0' && pat_next(p) <= '9';
  if (c == 'x') return pat_number(p, from, 2);
  if (c == 'u') return pat_number(p, from, 4);
  const char *known = "n\nr\rt\tf\fv\va\ae\033", *k = known;
  while (*k && *k != c) k += 2;
  if (*k) return k[1];
  if (c == '0' && !digits) return 0;
  if ((c > '0' && c <= '9') || c == 'k' || c == 'g') pat_wrong(p, "there are no backreferences: compare the groups after the match", from);
  else if (c == 'Z') pat_wrong(p, "write \\z", from);
  else if (c == '0' || (c < 128 && isalpha(c))) pat_wrong(p, fmt("%.*s is not known here", (int)(p->at - from), p->s + from), from);
  return c;
}
static bool pat_kind(Pat *p, int64_t from) { /* \d and the like */
  int c = pat_next(p);
  if (c > 0 && strchr("dDwWsS", c)) { p->at++; return true; }
  if (c != 'p' && c != 'P') return false;
  p->at++;
  if (!pat_take(p, "{L}") && !pat_take(p, "L") && !pat_take(p, "{Nd}")) pat_wrong(p, "only \\p{L} (letters) and \\p{Nd} (digits) are known here. write others as ranges, [\xEA\xB0\x80-\xED\x9E\xA3]", from);
  return true;
}
static int pat_class_part(Pat *p) { /* -1: more than one character */
  int64_t from = p->at;
  if (!pat_take(p, "\\")) return pat_code(p);
  return pat_kind(p, from) ? -1 : pat_take(p, "b") ? 8 : pat_letter(p, from);
}
static Size pat_class(Pat *p, int64_t from) {
  pat_take(p, "^");
  for (bool first = true; !p->wrong && (first || !pat_take(p, "]")); first = false) {
    if (p->at == p->n) return pat_wrong(p, "this [ is never closed", from);
    if (pat_take(p, "[:")) return pat_wrong(p, "write \\p{L}, \\d, \\s or ranges", p->at - 2);
    int low = pat_class_part(p);
    int64_t place = p->at;
    if (low < 0 || p->wrong || !pat_take(p, "-")) continue;
    if (pat_next(p) == ']' || p->at == p->n) { p->at = place; continue; }
    if (pat_class_part(p) < low) return pat_wrong(p, "this range is not one", place);
  }
  return (Size){1};
}
static Size pat_group(Pat *p, int64_t from) {
  bool named = false, group = true;
  if (pat_take(p, "?")) {
    const char *rest = p->s + p->at;
    bool behind = p->n - p->at > 1 && rest[0] == '<' && (rest[1] == '=' || rest[1] == '!');
    if (pat_take(p, "P<") || (!behind && pat_take(p, "<"))) named = true;
    else {
      group = false;
      for (bool on = true; !pat_take(p, ":");) {
        int c = pat_next(p);
        p->at++;
        if (c > 0 && strchr("ims", c)) continue;
        if (c == '-' && on) { on = false; continue; }
        if (c == ')' && p->at > from + 3) return (Size){-1};
        p->at = from + 2;
        for (int i = 0; i < 4; i++) {
          const char *start = ((const char *[]){"=", "!", "<=", "<!"})[i];
          if (pat_take(p, start)) return pat_wrong(p, fmt("there is no (?%s...): match that too and put what you want into a group", start), from);
        }
        if (pat_take(p, ">")) return pat_wrong(p, "write (?:...): (?>...) is not needed here, no pattern takes long", from);
        if (pat_take(p, "P=")) return pat_wrong(p, "there are no backreferences: compare the groups after the match", from);
        return pat_wrong(p, "behind (? comes : or <name> or i, m, s", from);
      }
    }
  }
  if (named) {
    int64_t place = p->at;
    while (pat_next(p) == '_' || pat_next(p) >= 128 || (pat_next(p) > 0 && isalnum(pat_next(p)))) p->at++;
    char *name = fmt("%.*s", (int)(p->at - place), p->s + place);
    if (!*name || isdigit((unsigned char)*name) || !pat_take(p, ">")) return pat_wrong(p, "a group with a name is (?<name>...)", from);
    for (int i = 0; i < p->groups && i < 1000; i++) if (p->names[i] && eq(p->names[i], name)) return pat_wrong(p, fmt("there are two groups with the name %s", name), from);
    if (p->groups < 1000) p->names[p->groups] = name;
  }
  p->groups += group;
  if (p->inside == 200) return pat_wrong(p, "too many groups inside each other", from);
  p->inside++;
  Size x = pat_either(p);
  p->inside--;
  if (!pat_take(p, ")")) return pat_wrong(p, "this ( is never closed", from);
  x.steps += group * 2;
  return x;
}
static Size pat_atom(Pat *p) { /* steps -1: nothing that can be repeated, (?i) */
  int64_t from = p->at;
  int c = pat_next(p), a, b;
  if (c == '*' || c == '+' || c == '?' || (c == '{' && pat_counts(p, &a, &b))) return pat_wrong(p, "there is nothing to repeat", from);
  if (p->wrong) return (Size){0};
  pat_code(p);
  if (c == '(') return pat_group(p, from);
  if (c == '[') return pat_class(p, from);
  if (c == '^' || c == '$') return (Size){1, true, c == '^'};
  if (c != '\\' || pat_kind(p, from)) return (Size){1};
  if (pat_take(p, "E")) return (Size){-1};
  if (pat_next(p) > 0 && strchr("AzbB", pat_next(p))) { p->at++; return (Size){1, true, p->s[p->at - 1] == 'A'}; }
  pat_letter(p, from);
  return (Size){1};
}
static Size pat_join(Pat *p) {
  Size all = {0, true, false};
  bool begun = false;
#define ADD_PART(x) do { Size y = pat_repeats(p, x); if (!begun) all.first = y.first; begun = true; all.steps += y.steps; all.empty &= y.empty; } while (0)
  while (!p->wrong && p->at < p->n && pat_next(p) != '|' && pat_next(p) != ')') {
    if (pat_take(p, "\\Q")) {
      while (p->at < p->n && !p->wrong && !pat_take(p, "\\E")) {
        pat_code(p);
        Size one = {1};
        if (pat_take(p, "\\E")) { ADD_PART(one); break; }
        all.steps++;
        all.empty = false;
        begun = true;
      }
      continue;
    }
    Size x = pat_atom(p);
    if (x.steps >= 0 && !p->wrong) ADD_PART(x);
  }
  return all;
}
static Size pat_either(Pat *p) {
  Size all = pat_join(p);
  while (!p->wrong && pat_take(p, "|")) { Size x = pat_join(p); all = (Size){all.steps + x.steps + 1, all.empty || x.empty, all.first && x.first}; }
  return all;
}
static char *wrong_pattern(const char *s, int64_t n) { /* what is wrong with it, or 0 */
  Pat *p = need(sizeof *p);
  p->s = s;
  p->n = n;
  p->groups = 1;
  Size all = pat_either(p);
  if (!p->wrong && p->at < p->n) pat_wrong(p, "this ) has no (", p->at);
  return p->wrong ? p->wrong : all.steps + (all.first ? 1 : 3) > 10000 ? "the pattern is too large" : 0;
}
