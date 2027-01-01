/* writes C. included by fractal.c */

static Buf types, bodies, *O;
static int temps, level;
typedef struct { int objects, text; Node *loop; } Scope; /* open blocks that own things, innermost last. loop: its rounds are the block */
static Scope scopes[256];
static int nscopes, scope_ids;
static bool *owns; /* which blocks really own something: the others cost nothing */
static int nowns;
static bool careful; /* this function, or one it calls, can destroy something: variables are looked at again before use */
static bool anywhere_ends, anywhere_drops; /* some function of the program can. only a call through a variable needs to know */
static bool keeps_text; /* this function makes text: its place on the text stack is given back at return */
static bool has_tasks; /* the program uses spawn or a Channel */
static bool knows_tasks; /* a pass found that out: a job is waited for where its owner ends, so the owner is the function then and no branch of it */

static void line(const char *f, ...) {
  va_list a, b;
  va_start(a, f);
  va_copy(b, a);
  int n = vsnprintf(0, 0, f, a);
  char *s = need((size_t)n + 1);
  vsnprintf(s, (size_t)n + 1, f, b);
  va_end(a);
  va_end(b);
  for (int i = 0; i < level; i++) put(O, "  ");
  put(O, s);
  put(O, "\n");
  free(s);
}
static void own_line(int id, const char *text) { /* a line that is left out when the block owns nothing */
  put(O, fmt("\001%d\002", id));
  line("%s", text);
}

/* ---------- types in C ---------- */
/* maps: every Map in use. each is one C struct */
static int place_of(Type ***all, int *n, Type *t) {
  for (int i = 0; i < *n; i++) if (equal_type((*all)[i], t)) return i;
  ADD(*all, *n, t);
  return *n - 1;
}
static char *struct_name(Def *d) { return fmt("struct S%d_%s", d->id, d->name); }
static bool small(Type *t) { t = real(t); return (t->k == T_INT && t->w && t->w != -64 && t->w != 128) || (t->k == T_FLOAT && t->w); }
static char *flat_or_null(Def *d) { return fmt("struct N%d_%s", d->id, d->name); } /* one that stands in its place, or null */
static char *ctype(Type *t) { /* in a variable */
  t = real(t);
  switch (t->k) {
  case T_FLOAT: return "double";
  case T_BOOL: return "_Bool";
  case T_CHAR: return "u32";
  case T_TEXT: return "str";
  case T_NONE: return "void";
  case T_LIST: return "rt_list *";
  case T_MAP: case T_SET: return "rt_map *";
  case T_TASK: case T_CHANNEL: has_tasks = true; if (in_place(core(t->of)) && flat_size(t->of) > 16) not_flat(t->of); return "rt_handle *";
  case T_STRUCT: return fmt(in_place(t) ? "%s" : "%s *", struct_name(t->def));
  case T_ENUM: return in_place(t) ? struct_name(t->def) : t->def->data ? fmt("%s *", struct_name(t->def)) : "i64";
  case T_FN: case T_NULL: case T_PTR: return "void *";
  case T_MAYBE: {
    Type *c = core(t);
    return in_place(c) ? flat_or_null(c->def) : c->k == T_TEXT ? "str" : c->k == T_FN ? "void *" : c->k == T_FLOAT ? "mf" : c->k == T_BOOL ? "mb" : c->k == T_CHAR ? "mc" : huge(c) ? "mx" : c->k == T_INT && c->w == -64 ? "mu" : "mi";
  }
  default: return t->w == -64 ? "u64" : huge(t) ? "i128" : "i64";
  }
}
static char *stype(Type *t) { /* in a field or element */
  t = real(t);
  if (is_ref(t)) return "ref";
  if (t->k == T_FLOAT && t->w) return "float";
  if (t->k == T_INT) switch (t->w) {
    case 8: return "signed char";
    case -8: return "unsigned char";
    case 16: return "short";
    case -16: return "unsigned short";
    case 32: return "int";
    case -32: return "u32";
    default: break;
  }
  return ctype(t);
}
static char *where(Node *n) { return F->lib && !getenv("FRACTAL_LIBRARY") ? "at" : fmt("\"%s:%d\"", F->path, line_of(F, n->at)); } /* FRACTAL_LIBRARY: for work on the library itself, and for tests/inside */
static char *as_written(Node *n) { /* n as it is written, "" when it is long */
  if (n->k == N_SOME) return as_written(n->a);
  if (n->k == N_NAME) return n->s;
  if (n->k == N_INT) return fmt("%lld", (long long)n->v);
  if (n->k == N_TEXT && n->s && strlen(n->s) < 20 && strcspn(n->s, "\"\\\n\t%") == strlen(n->s)) return fmt("\\\"%s\\\"", n->s);
  if (n->k == N_FIELD && n->a) return *as_written(n->a) ? fmt("%s.%s", as_written(n->a), n->s) : "";
  if (n->k == N_INDEX) return *as_written(n->a) ? fmt("%s[%s]", as_written(n->a), *as_written(n->b) ? as_written(n->b) : "...") : "";
  if (n->k != N_CALL || !n->s) return "";
  if (n->keyed && n->n > 1) return *as_written(n->kids[0]) ? fmt("%s[%s]", as_written(n->kids[0]), *as_written(n->kids[1]) ? as_written(n->kids[1]) : "...") : "";
  const char *name = strrchr(n->s, '.') ? strrchr(n->s, '.') + 1 : n->s;
  if (!n->v || !n->n) return fmt("%s(%s)", name, n->n ? "..." : "");
  return *as_written(n->kids[0]) ? fmt("%s.%s(%s)", as_written(n->kids[0]), name, n->n == 1 ? "" : n->n == 2 && *as_written(n->kids[1]) ? as_written(n->kids[1]) : "...") : "";
}
static char *where_null(Node *n) { /* file.fractal:12, and what it is */
  char *w = where(n), *what = as_written(n);
  return *w != '"' || !*what || !strcmp(what, "each_") || strlen(what) > 60 ? w : fmt("%.*s\\t%s\"", (int)strlen(w) - 1, w, what);
}
static char *var(Slot *s) { return fmt("v%d_%s", s->id, s->name); }
static char *left_of(Slot *s) { return fmt("left%s", var(s)); } /* C: does the value of this variable belong to nothing? 2: and it was moved, so that it lasts for the next round */
static char *next_temp(void) { return fmt("t%d", temps++); }
static char *temp(Type *t, const char *v) { char *n = next_temp(); line("%s %s = %s;", ctype(t), n, v); return n; }
static char *literal(const char *s, int64_t n) {
  Buf b = {0};
  put(&b, "(str){\"");
  for (int64_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    put(&b, c < 32 || c > 126 || c == '"' || c == '\\' || c == '?' ? fmt("\\%03o", c) : fmt("%c", c));
  }
  put(&b, fmt("\", %lld}", (long long)n));
  return b.p;
}

/* ---------- values on their way ---------- */
static char *gen(Node *n);
static void dropping(void);
static char *pointer(Type *from, Type *to, Node *n, bool c);
static char *empty(Type *t) { /* null */
  t = real(t);
  if (t->k != T_MAYBE) return "0";
  return core(t)->k == T_FN ? "0" : fmt("(%s){0}", ctype(t));
}
static bool boxed(Type *t) { t = real(t); return t->k == T_MAYBE && core(t)->k != T_TEXT && core(t)->k != T_FN; }
static char *is_null(char *v, Type *t) { t = real(t); return boxed(t) ? fmt("!%s.some", v) : core(t)->k == T_TEXT ? fmt("!%s.p", v) : is_ref(t) || t->k == T_NULL || t->k == T_PTR || core(t)->k == T_FN ? fmt("!%s", v) : "0"; }
static Inst *registered(Inst *in);
static bool fits_in(Node *n, Type *to) { return !n->s || (to->w == -64 && !strncmp(n->s, "(i128)((u128)0x0ull", 19)); } /* a number that needs more than an int */
static char *convert(char *v, Type *from, Type *to, Node *n) { /* v, in the type of the place it goes to */
  from = real(from);
  to = real(to);
  if (from->k == T_NULL) return empty(to);
  if (limited(core(to)) && core(from)->def != core(to)->def) { /* struct Health from int where it>=0{}: does it fit? */
    Type *b = core(to), **pt = need(sizeof *pt);
    v = temp(from, v);
    char *some = from->k != T_MAYBE ? "" : fmt("if (!(%s)) ", is_null(v, from)), *of = boxed(from) ? fmt("%s.v", v) : v;
    if (from->k == T_MAYBE && to->k != T_MAYBE) { line("%srt_stop(%s, \"used null\");", fmt("if (__builtin_expect(%s, 0)) ", is_null(v, from)), where_null(n)); some = ""; }
    *pt = bare(b);
    Def **all = 0;
    int count = 0;
    for (Type *l = b; limited(l) && real(l)->def != core(from)->def; l = real(l)->def->base) ADD(all, count, real(l)->def);
    of = convert(of, core(from), *pt, n);
    if (*some) line("%s{", some);
    while (count--) {
      Inst *in = by_itself(instance(all[count]->limit, pt, 0, false));
      line("f%d_%s(%s, %s);", in->id, in->d->name, where(n), of);
    }
    if (*some) line("}");
    to = to->k == T_MAYBE ? maybe(*pt) : *pt;
  }
  if (from->k == T_MAYBE && to->k != T_MAYBE) {
    line("if (__builtin_expect(%s, 0)) rt_stop(%s, \"used null\");", is_null(v, from), where_null(n));
    return convert(boxed(from) ? fmt("%s.v", v) : v, core(from), to, n);
  }
  if (to->k == T_MAYBE) {
    Type *a = core(from), *b = core(to);
    if (!boxed(to)) return convert(v, a, b, n);
    if (from->k != T_MAYBE) return fmt("(%s){%s, 1}", ctype(to), convert(v, a, b, n));
    if (eq(ctype(from), ctype(to)) && !small(b)) return v;
    return fmt("(%s){%s, %s.some}", ctype(to), convert(fmt("%s.v", v), a, b, n), v);
  }
  if (from->k == T_FN && to->k == T_FN && (from->def || from->lib)) return to->def || to->lib ? "0" : pointer(from, to, n, false);
  if (from->k == T_STRUCT && to->k == T_STRUCT && from->def != to->def) return fmt("((%s)%s)", ctype(to), v);
  if (n && n->k == N_INT && to->k == T_INT && !huge(to) && !fits_in(n, to)) fail(F, n->at, "this number does not fit in %s", tname(to));
  if (n && n->k == N_INT && n->f != 0 && huge(to)) return fmt("(i128)0x%llxull", (unsigned long long)n->v);
  if (from->k == T_FLOAT && to->k == T_INT) v = fmt(huge(to) ? "rt_float_big(%s)" : "rt_f2i(%s)", v);
  if (from->k == T_INT && to->k == T_FLOAT) v = fmt(huge(from) ? "rt_big_float(%s)" : "(double)%s", v);
  if (from->k == T_INT && to->k == T_INT && huge(from) != huge(to) && !small(to)) return fmt("(%s)%s", ctype(to), v);
  if (small(to)) return fmt("(%s)%s", stype(to), v);
  return v;
}
static char *as(Node *n, Type *want) { if (null_or_flat(n->t) && real(want)->k != T_MAYBE) not_flat(n->t); char *v = gen(n); return convert(v, n->t, want, n); }
static bool sure(Node *n) { return n->k == N_BUILD || n->k == N_SPAWN || n->k == N_LIST || n->k == N_COMP || n->k == N_SLICE || new_one(n); } /* never null */

/* ---------- who owns what is made ---------- */
static char *object(Node *n);
static int depth_now; /* loops around the code that is written now */
static int loop_scopes[256]; /* for each of them: its place in scopes, or -1 */
typedef struct { uint32_t bits; char *keep[32]; } Holds; /* the blocks of rt_hold: a bit for each level of variables, + 1, and C: the block that such a variable is kept in */
static Holds *holds;
static int nholds;
static char *block_at(int level_) { /* C: the block of a level, or who owns what this function returns */
  if (level_ < 0) return "to";
  while (level_ && (level_ > depth_now || loop_scopes[level_] < 0)) level_--;
  int id = scopes[level_ ? loop_scopes[level_] : 0].objects;
  owns[id] = true;
  return fmt("own%d", id);
}
static char *hold_at(Slot *s, int level_) { /* C: the block for the new objects of a variable that a loop gives one in each round */
  int id = scopes[loop_scopes[s->loop]].objects, i = level_ + 1;
  owns[id] = s->mine = true;
  if (!(holds[id].bits >> i & 1)) { holds[id].bits |= 1u << i; holds[id].keep[i] = block_at(level_); }
  return fmt("hold%d_%d", id, i);
}
static char *hold_of(Slot *s) { return hold_at(s, s->need); }
static bool holding(Slot *s) { return s && s->again && s->loop <= depth_now && loop_scopes[s->loop] >= 0; }
static char *made_in(Node *n) { return n->into ? n->into : holding(n->carried) ? hold_of(n->carried) : block_at(n->level); }
static void hand_over(char *v, Type *t, int level_) { /* return v; in a loop */
  if (!holding(&giving) || level_ < giving.loop) return;
  line("rt_hand(to, %s, %s);", hold_of(&giving), v);
}
static void made_for(Node *v, char *h) { /* C: v is put into the object h, so it is made where that lives */
  Node *m = maker(v);
  int id = temps++;
  line("rt_obj *at%d = %s%s;", id, m->sole ? "(rt_obj *)" : "rt_home(", m->sole ? h : fmt("%s)", h));
  m->into = fmt("at%d", id);
}
static char *lifter(Type *t) { return helper(H_LIFT, t, 0); }
static char *gen_into(Node *n, Type *want, char *o) { /* a value of the new object o: what is made for it belongs to it */
  Node *m = maker(n);
  if (m && m->inside && its_own(m)) m->into = fmt("(rt_obj *)%s", o);
  else if (m && m->inside) { int id = temps++; line("rt_obj *at%d = rt_home(%s);", id, o); m->into = fmt("at%d", id); }
  return as(n, want);
}
static char *stored(char *v, Type *t, const char *owner, bool fits, Node *at) { /* C: what a field or an element of owner holds then */
  if (is_ref(t) && at && at->tells && at->tells->asks) line("%s = 0;", left_of(at->tells));
  if (is_ref(t) && at && at->copies && is_cell(t)) return fmt(word_bits(t) ? "RT_OWN(%s, %s, %s)" : "%s(%s, %s)", helper(H_OWN, t, 0), owner, v);
  if (is_ref(t) && at && at->take && (at->over || at->asks)) return replaces = true, fmt("rt_take_over(&%s, %s, %s, %s)", at->over ? at->over->left : left_of(at->asks), owner, v, lifter(t));
  if (is_ref(t)) return at && at->take ? fmt("rt_take%s(%s, %s, %s)", contains_itself(t) ? "_near" : "", owner, v, lifter(t)) : fits ? fmt("rt_ref(%s)", v) : fmt("rt_store(%s, %s, %s)", owner, v, lifter(t));
  if (core(t)->k == T_TEXT) return fmt("rt_store_text(%s, %s)", owner, v);
  return v;
}
/* what stands there gets another value. a variable may still hold the old text. alone: the owner, when nothing else refers to the old object */
static void replace(char *place, Type *t, char *owner, char *v, bool fits, Node *at, Node *alone) {
  if (is_ref(t) && alone) { replaces = true; dropping(); line("{ ref *p = &%s, old = *p; *p = %s; %s, old, %s); }", place, stored(v, t, owner, fits, at), drop_from(owner, alone), stays(t, 0)); return; }
  if (core(t)->k != T_TEXT) { line("%s = %s;", place, stored(v, t, owner, fits, at)); return; }
  line("{ str *p = &%s, old = *p; *p = %s; rt_drop_text(old); }", place, stored(v, t, owner, fits, at));
  dropping();
}
static char *place(Node *n);
/* this.items[i] in a loop: where that list is does not change when no line of the program gives this.items another one. it is read once, at the begin of the function */
static struct { Field *f; char *from; Type *t; } steady[32];
static int nsteady;
static char *steady_one(Node *n) {
  if (n->k != N_FIELD || !depth_now || !n->field || n->field->varies || !is_this(n->a) || !n->a->slot || n->a->value || in_place(core(n->a->t)) || core(n->a->t)->k != T_STRUCT || mortal(n->t)) return 0;
  int i = 0;
  while (i < nsteady && steady[i].f != n->field) i++;
  if (i == 32) return 0;
  if (i == nsteady) { steady[nsteady].f = n->field; steady[nsteady].from = var(n->a->slot); steady[nsteady++].t = n->t; }
  return fmt("is%d_%s", i, n->field->name);
}
static char *object(Node *n) {
  if (in_place(core(n->t))) return convert(gen(n), n->t, core(n->t), n);
  char *is = !n->value && !n->v && is_ref(n->t) ? steady_one(n) : 0;
  if (is) { object(n->a); line("rt_some(%s, %s);", is, where_null(n)); return is; }
  if ((n->k == N_FIELD || n->k == N_INDEX) && !n->value && !n->v && is_ref(n->t)) return temp(n->t, fmt("rt_%s_some(%s, %s)", mortal(n->t) ? "load" : "get", place(n), where_null(n)));
  if (careful && n->k == N_NAME && !n->value && is_ref(n->t) && mortal(n->t)) line("rt_alive(%s, %s);", var(n->slot), where(n));
  char *v = gen(n);
  if (!sure(n)) line("rt_some(%s, %s);", v, where_null(n));
  return v;
}
static char **constants;
static int nconstants;
static Node *readable(Node *n) { /* n is only read here: a constant list of numbers or texts stands in the program once, and is not made each time */
  Node *l = n->value ? n->value : n; /* or ["low", "high"].find(x) */
  Type *t = l->k == N_LIST ? real(n->t) : 0, *of = t && t->k == T_LIST ? real(t->of) : 0;
  if (!of || !l->n || (of->k != T_INT && of->k != T_FLOAT && of->k != T_CHAR && of->k != T_BOOL && of->k != T_TEXT) || limited(of)) return n;
  Buf b = {0};
  put(&b, fmt("%s [%d] = {", stype(of), l->n));
  for (int i = 0; i < l->n; i++) {
    Node *v = l->kids[i], *in = v->k == N_NEG ? v->a : v;
    if (in->k != N_INT && in->k != N_FLOAT && in->k != N_CHAR && in->k != N_BOOL && in->k != N_TEXT) return n;
    char *c = huge(of) && v == in ? as(in, of) : gen(in);
    put(&b, fmt("%s%s%s", i ? ", " : "", v->k == N_NEG ? "-" : "", of->k == T_TEXT ? strchr(c, '{') : c));
  }
  put(&b, "}");
  int id = 0;
  while (id < nconstants && !eq(constants[id], b.p)) id++;
  if (id == nconstants) {
    ADD(constants, nconstants, b.p);
    char *size = strchr(b.p, '[');
    put(&types, fmt("static const %.*s k%d_%s;\nstatic rt_list k%d = {.p = (char *)k%d_, .n = %d};\n", (int)(size - b.p), b.p, id, size, id, id, l->n));
  }
  Node *k = node(0, N_KNOWN, n->at);
  k->s = fmt("(&k%d)", id);
  k->t = n->t;
  return k;
}
static bool simple(Node *n) { return n->k == N_NAME || n->k == N_INT || n->k == N_FLOAT || n->k == N_BOOL || n->k == N_CHAR || n->k == N_KNOWN; }
static bool calls(Node *n) {
  if (!n) return false;
  if (n->k == N_CALL) return true;
  for (int i = 0; i < n->n; i++) if (calls(n->kids[i])) return true;
  return calls(n->a) || calls(n->b) || calls(n->c);
}
static char *index_of(Node *n) { char *i = gen(n); return calls(n) ? temp(&t_int, i) : i; }
static char *offset_one(Def *d, void *name) { return fmt("__builtin_offsetof(%s, f_%s)", struct_name(d), (char *)name); }
static char *field_in(char *o, Node *a, Field *f) { /* a field of o, the value of a. in a copy it may stand somewhere else */
  Type *t = core(a->t);
  if (in_place(t)) return fmt("(%s).f_%s", o, f->name);
  if (!t->def->nkept || is_this(a)) return fmt("%s->f_%s", o, f->name);
  return fmt("(*(%s *)((char *)%s + (%s)))", stype(f->t), o, choose(o, t->def, offset_one, f->name));
}
/* steps=[-this.width,-1,1,this.width]; for(step in steps){...}: when nothing changes the list or gets hold of it, its numbers stand in an array of C too, and clang writes the loop out */
static void find_unfixed(Node *n) {
  if (!n) return;
  if (n->slot) n->slot->not_fixed = true;
  for (int i = 0; i < n->n; i++) find_unfixed(n->kids[i]);
  find_unfixed(n->a);
  find_unfixed(n->b);
  find_unfixed(n->c);
}
static bool few_numbers(Node *n) {
  Type *of = !n->value && n->k == N_LIST && n->n > 0 && n->n <= 8 ? real(real(n->t)->of) : 0;
  return of && (of->k == T_INT || of->k == T_FLOAT || of->k == T_CHAR || of->k == T_BOOL);
}
static void find_fixed(Node *n) {
  if (!n) return;
  if (n->k == N_FN || n->k == N_SPAWN) { find_unfixed(n); return; }
  if (n->k == N_NAME && n->slot) { n->slot->not_fixed = true; return; }
  if (n->slot) n->slot->not_fixed = true; /* the variable of a loop, or of a case */
  if (of_library(n) && which(n) == B_LENGTH && n->kids[0]->k == N_NAME) return;
  if (n->k == N_SET && n->a->k == N_NAME && n->a->slot) {
    Slot *s = n->a->slot;
    if (s->param || (s->fixed && s->fixed != n) || !few_numbers(n->b) || !equal_type(real(s->type), real(n->b->t))) s->not_fixed = true;
    s->fixed = n;
    find_fixed(n->b);
    return;
  }
  bool reads = !(n->k == N_SET && n->a->k == N_INDEX);
  if (!reads) { find_unfixed(n->a); find_fixed(n->b); return; }
  Node *l = n->k == N_FOR || n->k == N_INDEX ? n->a : n->k == N_COMP ? n->b : 0;
  bool plain = l && l->k == N_NAME && l->slot && !l->value;
  for (int i = 0; i < n->n; i++) find_fixed(n->kids[i]);
  if (!plain || l != n->a) find_fixed(n->a);
  if (!plain || l != n->b) find_fixed(n->b);
  find_fixed(n->c);
}
static Node *fixed_list(Node *n) { return n->k == N_NAME && !n->value && n->slot && n->slot->fixed && !n->slot->not_fixed ? n->slot->fixed->b : 0; }
/* word=[]; in a loop, for(n in neighbours(s)){...}: when nothing but one variable, or one place of the code, can refer to a list of numbers, there is only one such
   list for as long as the function runs. it becomes empty instead of being made again. a function that gives a new list of numbers gets the list from its caller: rv */
static Slot *giver; /* return result; the variable that holds what this function gives */
static int nkept; /* C: kept0, kept1, ...: the lists of such places */
static bool fills(Inst *in);
static bool plain_list(Type *t) {
  t = real(t);
  if (t->k != T_LIST || mortal(t)) return false;
  t = core(t->of);
  return t->k == T_INT || t->k == T_FLOAT || t->k == T_BOOL || t->k == T_CHAR || (t->k == T_ENUM && !t->def->data);
}
static bool of_chars(Node *n) { return of_library(n) && eq(library[n->v - 1].name, "string.chars"); }
static bool refills(Node *n, Type *t) { /* does it make a list that could be an old one? */
  return !n->value && plain_list(t) && plain_list(n->t) && equal_type(real(real(n->t)->of), real(real(t)->of)) && (n->k == N_LIST || n->k == N_COMP || of_chars(n) || (n->k == N_CALL && n->inst && !n->te && !n->foreign && fills(n->inst)));
}
static bool only_looks(Node *n, int i) { /* a call: when it is over, nothing refers to its value i because of it */
  if (n->te || n->foreign || n->value) return false;
  if (of_library(n)) { Built b = which(n); return !i && (b == B_LENGTH || b == B_TEXT || b == B_PUSH || b == B_POP || b == B_REMOVE || b == B_INSERT || b == B_REVERSE || b == B_SORT || b == B_SUM); }
  if (!n->inst || n->kids[i]->lent) return false;
  Inst *in = registered(n->inst);
  Def *d = in->d;
  uint64_t b = bit_of(i);
  if (in->chooses || !d->body || d->valued || (every(d->gives) | d->takes | d->stands_in | d->leaks[0] | d->leaks[1] | d->leaks[2]) & b) return false;
  return !d->keeps || !(d->keeps[PLACE(i)] | d->keeps[IT + PLACE(i)]);
}
static bool speaks(Node *n, Slot *s);
static bool holding_later(Slot *s) { return s && s->again; }
static bool alone_there(Node *n) { return n && n->k == N_NAME && n->slot && !n->value; }
static void find_unlone(Node *n) {
  if (!n) return;
  if (n->slot) n->slot->not_lone = true;
  for (int i = 0; i < n->n; i++) find_unlone(n->kids[i]);
  find_unlone(n->a);
  find_unlone(n->b);
  find_unlone(n->c);
}
static void find_lone(Node *n) {
  if (!n) return;
  if (n->k == N_FN || n->k == N_SPAWN) { find_unlone(n); return; }
  if (n->k == N_RETURN && alone_there(n->a) && n->a->slot == giver) return;
  if (n->slot) n->slot->not_lone = true; /* a name that stands anywhere else, or the variable of a loop or a case */
  if (n->k == N_SET && alone_there(n->a)) {
    Slot *s = n->a->slot;
    if (s->param || n->copies || n->filters || !refills(n->b, s->type) || (!of_chars(n->b) && speaks(n->b, s))) s->not_lone = true;
    s->lone = true;
    s->renewed |= n->level > 0;
    find_lone(n->b);
    return;
  }
  bool list = n->k == N_FOR || n->k == N_INDEX || n->k == N_SLICE;
  if (n->k == N_FOR && alone_there(n->a) && gives_it(n->b, n->a->slot)) list = false; /* the loop goes on with the old one */
  if (!list || !alone_there(n->a)) find_lone(n->a);
  if (n->k != N_COMP || !alone_there(n->b)) find_lone(n->b);
  find_lone(n->c);
  for (int i = 0; i < n->n; i++) if (n->k != N_CALL || !alone_there(n->kids[i]) || !only_looks(n, i)) find_lone(n->kids[i]);
}
static bool gives_new(Node *n) { /* does each return below n give the variable `giver`, or a list made there? */
  if (!n) return true;
  if (n->k == N_RETURN) {
    if (!alone_there(n->a)) return n->a && refills(n->a, I->rt);
    if (n->a->slot->param || (giver && giver != n->a->slot) || !plain_list(n->a->t)) return false;
    giver = n->a->slot;
    return true;
  }
  for (int i = 0; i < n->n; i++) if (!gives_new(n->kids[i])) return false;
  return gives_new(n->a) && (n->k == N_CALL || (gives_new(n->b) && gives_new(n->c)));
}
static bool returns_with(Node *n, Slot *s) { /* return [x for x in result]; what is read there would be empty already */
  if (!n) return false;
  if (n->k == N_RETURN) return !alone_there(n->a) && speaks(n->a, s);
  for (int i = 0; i < n->n; i++) if (returns_with(n->kids[i], s)) return true;
  return returns_with(n->a, s) || (n->k != N_CALL && (returns_with(n->b, s) || returns_with(n->c, s)));
}
static bool fills(Inst *in) { /* it gives a new list of numbers: the caller has a list for it */
  in = registered(in);
  return !late && !in->chooses && in->d->body && !in->d->valued && !in->d->no_fill && plain_list(in->rt);
}
static Node *fixed_list(Node *n);
static void find_lists(Node *code) {
  giver = 0;
  nkept = 0;
  if (late || !code) return;
  for (int i = 0; i < nslots; i++) slots[i]->lone = slots[i]->not_lone = slots[i]->renewed = false;
  bool gives = I->d->body == code && fills(I), good = gives && gives_new(code);
  if (!good) giver = 0;
  find_lone(code);
  if (good && giver && (giver->not_lone || !giver->lone || returns_with(code, giver))) { good = false; giver->not_lone = true; }
  if (gives && !good) { I->d->no_fill = dirty = true; giver = 0; }
  for (int i = 0; i < nslots; i++) {
    Slot *s = slots[i];
    if (s == giver) s->not_fixed = true;
    s->lone = s->lone && !s->not_lone && (s == giver || (s->renewed && !(s->fixed && !s->not_fixed)));
    if (s->lone) s->asks = false;
  }
}
/* got=parse(s);if(got.wrong!=null){...}: when each return of a function makes the struct that it gives, and every caller has a variable for it of which it only reads fields,
   there is no object. the caller has a place for one, and the function writes the fields there: rv. what they refer to is made where the object would be, and texts stand on the stack of texts.
   the first passes only find out which functions can do that */
static Def *answer_of(Inst *in) { /* the struct that it could give in this way */
  Type *t = real(in->rt);
  Def *d = in->d, *s = t->k == T_STRUCT ? t->def : 0;
  return !s || late || in->chooses || !d->body || d->f->lib || d->valued || d->boxed || s->flat || s->nkept || s->family || s->limit || s->f->lib || mortal(t) ? 0 : s;
}
static void goes_with(Def *d, Def *other) { for (int i = 0; i < d->nwith; i++) if (d->with[i] == other) return; ADD(d->with, d->nwith, other); }
static bool direct(Inst *in) { return in->d->direct && answer_of(in); }
static int nplaces; /* C: spot0, spot1, ...: for what no variable gets */
static char **places;
static char *spot_for(Node *call) {
  char *v = fmt("spot%d", nplaces);
  ADD(places, nplaces, fmt("%s %s", struct_name(answer_of(registered(call->inst))), v));
  return fmt("(&%s)", v);
}
static Node *call_of(Node *n) { n = without_some(n); return n->k == N_CALL && !n->value && !n->te && !n->foreign && n->inst && answer_of(registered(n->inst)) ? n : 0; }
static void needs_object(Def *d) { if (!d->boxed) { if (getenv("FRACTAL_WHY2") && !d->f->lib) fprintf(stderr, "  object %s in %s\n", d->name, I ? I->d->name : ""); d->boxed = true; if (d->direct) d->direct = false, dirty = true; } }
static void part_goes_on(Node *n) { /* v=got.items; and v keeps that when got ends with its round. that nothing else has it is seen by the object that it is in */
  n = without_some(n);
  while ((n->k == N_FIELD || n->k == N_INDEX) && !n->value) n = without_some(n->a);
  if (alone_there(n)) n->slot->not_beside = true;
  n->whole_one = true;
}
static void find_beside(Node *n) {
  if (!n) return;
  if (n->k == N_SET && n->parts) part_goes_on(n->b);
  if (n->k == N_FN || n->k == N_SPAWN) { for (int i = 0; i < nslots; i++) if (speaks(n, slots[i])) slots[i]->not_beside = true; return; }
  if (n->k == N_BLOCK) {
    Slot **mine = 0;
    int nmine = 0;
    for (int i = 0; i < n->n; i++) {
      Node *s = n->kids[i];
      Slot *v = s->k == N_SET && alone_there(s->a) ? s->a->slot : 0;
      if (v && s->parts) part_goes_on(s->b);
      if (!v) { find_beside(s); continue; }
      find_beside(s->b);
      Node *c = is_ref(v->type) ? call_of(s->b) : 0;
      if (!c || c->goes || c->into || holding_later(c->carried) || real(v->type)->def != answer_of(registered(c->inst)) || v->param || v->again || s->parts || s->copies || s->filters || (v->open && v->block != n)) { v->not_beside = true; continue; }
      v->beside = true;
      v->block = n;
      if (!v->open) { v->open = true; ADD(mine, nmine, v); }
    }
    for (int i = 0; i < nmine; i++) mine[i]->open = false;
    return;
  }
  Node *o = n->k == N_FIELD && !n->value ? without_some(n->a) : n->k == N_RETURN && n->a && answer_of(I) ? without_some(n->a) : 0;
  if (n->k == N_BIN && (n->a->k == N_NULL || n->b->k == N_NULL)) o = without_some(n->a->k == N_NULL ? n->b : n->a);
  if (o && alone_there(o) && o->slot->open) { if (n->k == N_RETURN) o->slot->onward = true; return; }
  if ((n->k == N_SET || n->k == N_DESTROY) && n->a->k == N_FIELD && alone_there(without_some(n->a->a))) without_some(n->a->a)->slot->not_beside = true;
  if (n->slot) n->slot->not_beside = true;
  find_beside(n->a);
  find_beside(n->b);
  find_beside(n->c);
  find_beside(n->d);
  for (int i = 0; i < n->n; i++) find_beside(n->kids[i]);
}
static void find_direct(void) { /* a pass changed nothing: which functions are known to do it? */
  bool *can = need((size_t)ndefs + 1);
  for (int i = 0; i < ndefs; i++) { defs[i]->nth = i; can[i] = defs[i]->wanted && !defs[i]->boxed && !defs[i]->valued; }
  for (bool more = true; more; ) {
    more = false;
    for (int i = 0; i < ndefs; i++) for (int j = 0; can[i] && j < defs[i]->nwith; j++) if (!can[defs[i]->with[j]->nth]) { can[i] = false; more = true; }
  }
  for (bool more = true; more; ) {
    more = false;
    for (int i = 0; i < ndefs; i++) for (int j = 0; defs[i]->nulls && j < defs[i]->nwith; j++) if (!defs[i]->with[j]->nulls) defs[i]->with[j]->nulls = more = true;
  }
  for (int i = 0; i < ndefs; i++) if (defs[i]->direct != can[i]) { defs[i]->direct = can[i]; dirty = true; }
}
static bool stands_beside(Slot *s) { return s->beside && !s->not_beside; }
static char *kept_list(char *v) { line("if (!%s) %s = rt_list_new(%s);", v, v, block_at(0)); return v; }
static char *lone_of(Slot *s) { return fmt("lone%s", var(s)); }
static void borrows(Node *n) { /* what n gives is only looked at, here and now: in a loop there is one list for it */
  if (late || !depth_now || !I || I->d->valued || !refills(n, n->t)) return;
  n->lone = kept_list(fmt("kept%d", nkept++));
}
static char *place(Node *n) { /* a field or element, checked, ready to read or write */
  if (n->k == N_FIELD) return field_in(object(n->a), n->a, n->field);
  char *e = stype(real(n->a->t)->of);
  if (n->safe) { char *v = gen(n->a); return fixed_list(n->a) ? fmt("few%s[%s]", v, gen(n->b)) : fmt("((%s *)%s->p)[%s]", e, v, gen(n->b)); }
  char *i = calls(n->b) ? index_of(n->b) : 0, *l = object(readable(n->a));
  if (!i) i = gen(n->b);
  if (fixed_list(n->a)) { line("if ((u64)%s >= %d) rt_at(%s, %s, %s);", i, fixed_list(n->a)->n, l, i, where(n)); return fmt("few%s[%s]", var(n->a->slot), i); }
  line("rt_at(%s, %s, %s);", l, i, where(n));
  return fmt("((%s *)%s->p)[%s]", e, l, i);
}

/* ---------- what functions may do ---------- */
static void dropping(void) { if (!I->d->drops) I->d->drops = dirty = true; if (!anywhere_drops) anywhere_drops = dirty = true; }
static void ending(void) { dropping(); if (!I->d->ends) I->d->ends = dirty = true; if (!anywhere_ends) anywhere_ends = dirty = true; }
static void meanwhile(void) { if (anywhere_ends) ending(); if (anywhere_drops) dropping(); } /* this waits: other coroutines go on */
static void may(Def *d) { if (d->ends) ending(); if (d->drops) dropping(); }
/* v was computed, then something that may destroy it runs, then v is used: an object that was destroyed is null */
static void held(char *v, Type *t, bool more) { if (careful && more && is_ref(t) && mortal(t)) line("RT_HERE(%s);", v); }

/* ---------- loops ---------- */
/* What a round of a loop makes ends with it, so the rounds have a block. Variables outside of the loop that it gives a value go on:
   at the end of each round their texts leave the block. for their objects, lifetime.c looked further. */
typedef struct { Slot *slot; bool fresh; } Carried; /* fresh: holds nothing yet when the loop begins */
static bool heavy_slot(Slot *s) { return is_ref(s->type) || core(s->type)->k == T_TEXT; }
static bool grows(Node *n) { /* s=$"{s}..." */
  Node *f = n->a->k == N_NAME && n->b->k == N_INTERP && n->b->n > 1 ? n->b->kids[0] : 0;
  return f && f->k == N_EXPR && !f->fmt && !f->v && !f->b && f->a->k == N_NAME && f->a->slot == n->a->slot && real(n->a->slot->type)->k == T_TEXT;
}
static void find_carried(Node *n, Node *loop, Carried **all, int *count) {
  if (!n) return;
  if (n->k == N_SET && n->a->k == N_NAME && n->outside < loop->outside && heavy_slot(n->a->slot)) {
    Var *was = &loop->before[n->outside];
    int i = 0;
    while (i < *count && (*all)[i].slot != n->a->slot) i++;
    if (i == *count) { Carried c = {n->a->slot, was->mixed || was->slot != n->a->slot}; ADD(*all, *count, c); }
    if (grows(n)) n->a->slot->grows = true;
  }
  for (int i = 0; i < n->n; i++) find_carried(n->kids[i], loop, all, count);
  find_carried(n->a, loop, all, count);
  find_carried(n->b, loop, all, count);
  find_carried(n->c, loop, all, count);
}
static bool makes(Node *n), drops(Node *n);
typedef struct { int id, n; Carried *all; } Rounds;
static Rounds *open_rounds(Node *loop, Node *cond, Node *body) { /* written in front of the C loop. leave() closes them */
  loop_scopes[++depth_now] = -1;
  if (!makes(body) && !makes(cond) && !drops(body) && !drops(cond)) return 0;
  Rounds *r = need(sizeof *r);
  int id = r->id = ++scope_ids;
  if (nscopes == 255) fail(F, loop->at, "too many loops inside each other");
  ADD(owns, nowns, drops(body) || drops(cond));
  ADD(holds, nholds, (Holds){0});
  find_carried(body, loop, &r->all, &r->n);
  own_line(id, fmt("rt_obj *own%d = rt_loop();", id));
  put(O, fmt("\003%d\n", id)); /* here come the blocks of rt_hold */
  line("char *mark%d = rt_top;", id);
  for (int i = 0; i < r->n; i++) {
    Slot *s = r->all[i].slot;
    if (r->all[i].fresh) line("%s = (%s){0};", var(s), ctype(s->type));
    if (s->grows) line("grow%s = 0;", var(s));
  }
  loop_scopes[depth_now] = nscopes;
  scopes[nscopes++] = (Scope){id, id, loop};
  return r;
}
static void end_block(int id, bool last) { /* last: it is not needed any more, else another round begins */
  put(O, fmt("%c%d\n", last ? 4 : 5, id)); /* the blocks of rt_hold */
  own_line(id, fmt("rt_%s(own%d);", last ? "block_end" : "next_round", id));
}
static void end_round(Rounds *r, bool last) { /* last: behind the C loop */
  Buf t = {0}, g = {0};
  int texts = 0, id = r->id;
  Slot *one = 0;
  for (int i = 0; i < r->n; i++) {
    Slot *s = r->all[i].slot;
    if (core(s->type)->k != T_TEXT) continue;
    one = s;
    put(&t, fmt("%s&%s", texts ? ", " : "", var(s)));
    put(&g, fmt("%s%s%s", texts ? ", " : "", s->grows ? "&grow" : "0", s->grows ? var(s) : ""));
    if (++texts > 64) fail(F, 0, "this function has a loop that changes more than 64 texts from outside of it");
  }
  if (texts == 1 && !one->grows) line("%s = rt_keep(mark%d, rt_text_out(%s));", var(one), id, var(one));
  else if (texts) line("rt_keep_texts(mark%d, (str *[]){%s}, (rt_growing **[]){%s}, %d);", id, t.p, g.p, texts);
  else line("rt_top = mark%d;", id);
  if (careful) for (int i = 0; i < r->n; i++) if (is_ref(r->all[i].slot->type) && mortal(r->all[i].slot->type)) line("RT_HERE(%s);", var(r->all[i].slot));
  end_block(id, last);
}
static void leave(Rounds *r) { /* behind the C loop */
  if (r) { end_round(r, true); nscopes--; }
  depth_now--;
}
/* row=[];for(x in a..b){..row.push(v);..}: when each round pushes just one and nothing else speaks of row, there is room for all of them before the loop */
typedef struct { Slot *slot; Node *push[8]; int npush, id; } Room;
static Room rooms[4];
static int nrooms;
static bool speaks(Node *n, Slot *s) {
  if (!n) return false;
  if (n->k == N_NAME && n->slot == s) return true;
  for (int i = 0; i < n->n; i++) if (speaks(n->kids[i], s)) return true;
  return speaks(n->a, s) || speaks(n->b, s) || speaks(n->c, s);
}
static Slot *pushed(Node *n) { return n->k == N_EXPR && n->a->k == N_CALL && !n->a->inst && !n->a->foreign && n->a->v && library[n->a->v - 1].b == B_PUSH && n->a->kids[0]->k == N_NAME && !n->a->kids[0]->value ? n->a->kids[0]->slot : 0; }
static int pushes(Node *n, Room *r) { /* how often on each way through n. -1: nobody knows */
  if (!n) return 0;
  if (n->k == N_BLOCK) { int all = 0; for (int i = 0; i < n->n; i++) { int one = pushes(n->kids[i], r); if (one < 0) return -1; all += one; } return all; }
  if (n->k == N_IF) { int a = pushes(n->b, r), b = pushes(n->c, r); return speaks(n->a, r->slot) || a != b ? -1 : a; }
  if (n->k == N_MATCH) {
    int one = n->n ? pushes(n->kids[0]->b, r) : -1;
    for (int i = 1; i < n->n; i++) if (pushes(n->kids[i]->b, r) != one) return -1;
    return speaks(n->a, r->slot) ? -1 : one;
  }
  if (pushed(n) == r->slot && !speaks(n->a->kids[1], r->slot)) { if (r->npush == 8) return -1; r->push[r->npush++] = n->a; return 1; }
  return speaks(n, r->slot) ? -1 : 0;
}
static bool stops_early(Node *n, bool own) { /* own: a break of this loop */
  if (!n) return false;
  if (n->k == N_RETURN || n->k == N_DESTROY || (own && (n->k == N_BREAK || n->k == N_CONTINUE))) return true;
  bool in = own && n->k != N_FOR && n->k != N_WHILE;
  for (int i = 0; i < n->n; i++) if (stops_early(n->kids[i], in)) return true;
  return stops_early(n->a, in) || stops_early(n->b, in) || stops_early(n->c, in);
}
static void find_rooms(Node *block, int at) { /* for the loop block->kids[at] */
  Node *loop = block->kids[at];
  nrooms = 0;
  if (loop->k != N_FOR || loop->a->k != N_RANGE || stops_early(loop->b, true)) return;
  for (int i = at - 1; i >= 0 && nrooms < 4; i--) {
    Node *set = block->kids[i];
    if (set->k != N_SET && set->k != N_EXPR) break;
    if (set->k != N_SET || set->a->k != N_NAME || set->b->k != N_LIST || set->b->value) continue;
    Room r = {set->a->slot};
    bool other = speaks(loop->a, r.slot);
    for (int j = i + 1; j < at; j++) other |= speaks(block->kids[j], r.slot);
    if (!other && pushes(loop->b, &r) == 1) rooms[nrooms++] = r;
  }
}
static void open_rooms(Room *r, int n, char *a, char *b, Node *at) { /* in front of the loop */
  for (int i = 0; i < n; i++) {
    char *l = var(r[i].slot), *E = stype(real(r[i].slot->type)->of);
    r[i].id = temps++;
    line("if (%s < %s) rt_room(%s, sizeof(%s), (i64)%s->n + (i64)((u64)%s - (u64)%s), %s);", a, b, l, E, l, b, a, where(at));
    line("%s *put%d = (%s *)%s->p + (i64)%s->n;", E, r[i].id, E, l, l);
    for (int j = 0; j < r[i].npush; j++) r[i].push[j]->put = fmt("put%d", r[i].id);
  }
}
static void close_rooms(Room *r, int n) {
  for (int i = 0; i < n; i++) {
    char *l = var(r[i].slot);
    line("%s->n = (rt_len)(put%d - (%s *)%s->p);", l, r[i].id, stype(real(r[i].slot->type)->of), l);
    for (int j = 0; j < r[i].npush; j++) r[i].push[j]->put = 0;
  }
}
static void each_is(Slot *s, char *v, Type *t) { if (s->asks) line("%s = 0;", left_of(s)); if (s->again) { s->mine = true; line("mine%d = 0;", s->id); } line("%s = %s;", var(s), boxed(s->type) && !boxed(t) ? fmt("(%s){%s, 1}", ctype(s->type), v) : v); } /* the variable of a loop or a match. for(i in 0..9){if(...){i=null;}}: it also holds null */
static char *before_for; /* a line for right before the loop, behind all that is worked out for it */
static char *open_for(Slot *s, Node *src, Node *at, Node *body, Rounds **rounds) { /* opens a C loop that gives the variable each element */
  int id = temps++;
  char *first_ = before_for;
  before_for = 0;
  if (src->k == N_RANGE) {
    char *a = temp(&t_int, gen(src->a)), *b = temp(&t_int, gen(src->b));
    if (at->k == N_FOR) open_rooms(rooms, nrooms, a, b, at);
    if (rounds) *rounds = open_rounds(at, 0, body);
    if (first_) line("%s", first_);
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, a, id, b, id);
    level++;
    each_is(s, fmt("at%d", id), &t_int);
    return 0;
  }
  while (src->k == N_CALL && src->v && !src->inst && eq(library[src->v - 1].name, "string.chars")) src = src->kids[0];
  bool split = src->k == N_CALL && src->inst && src->inst->d->f->lib && eq(src->inst->d->f->path, "std/string/split.fractal");
  if (split || (src->k == N_CALL && src->inst && src->inst->d->f->lib && eq(src->inst->d->f->path, "std/string/lines.fractal"))) { /* the parts are looked for one after the other: no list of them is made */
    char *v = temp(&t_text, as(src->kids[0], &t_text)), *b = split ? temp(&t_text, as(src->kids[1], &t_text)) : "((str){\"\\n\", 1})";
    if (split) line("if (%s.n <= 0) rt_stop(%s, \"a where of split is false\");", b, where(src));
    line("%s = rt_store_text(%s, %s);", v, made_in(src), v); /* the parts last as long as the list would */
    if (rounds) *rounds = open_rounds(at, 0, body);
    if (first_) line("%s", first_);
    line("for (i64 at%d = 0, next%d; at%d %s; at%d = next%d) {", id, id, id, split ? ">= 0" : fmt("< %s.n", v), id, id);
    level++;
    line("mi end%d = rt_find(%s, %s, at%d);", id, v, b, id);
    if (split) line("next%d = end%d.some ? end%d.v + %s.n : -1;", id, id, id, b);
    else line("next%d = (end%d.some ? end%d.v : %s.n) + 1;", id, id, id, v);
    line("%s = (str){%s.p + at%d, (end%d.some ? end%d.v : %s.n) - at%d};", var(s), v, id, id, id, v, id);
    if (!split) line("if (end%d.some && %s.n && %s.p[%s.n - 1] == '\\r') %s.n--;", id, var(s), var(s), var(s), var(s));
    return v;
  }
  Type *t = real(src->t);
  if (t->k == T_CHANNEL && coroutines) meanwhile();
  if (t->k == T_CHANNEL) { /* until it is closed and empty. what comes out of it belongs to the round */
    char *c = temp(src->t, object(src));
    Node receive = {.k = N_CALL, .t = wide(t->of)};
    if (rounds) *rounds = open_rounds(at, &receive, body);
    if (first_) line("%s", first_);
    line("for (;;) {");
    level++;
    if (careful && mortal(t)) line("rt_alive(%s, %s);", c, where(at));
    Type *of = maybe(wide(t->of));
    char *v = temp(of, fmt("%s(%s%s, -1, %s)", helper(H_RECEIVE, t, 0), is_ref(of) ? fmt("%s, ", rounds && holding(s->feeds) ? hold_of(s->feeds) : block_at(least(rounds ? at->level + 1 : at->level, s->need))) : "", c, where(src)));
    line("if (%s) break;", is_null(v, of));
    each_is(s, boxed(of) ? fmt("%s.v", v) : v, wide(t->of));
    return c;
  }
  if (t->k == T_TEXT) {
    char *v = temp(t, gen(src));
    if (rounds) *rounds = open_rounds(at, 0, body);
    if (first_) line("%s", first_);
    line("for (i64 at%d = 0; at%d < %s.n;) {", id, id, v);
    level++;
    each_is(s, fmt("rt_next(%s, &at%d)", v, id), &t_char);
    return v;
  }
  if (few_numbers(src)) { /* for(d in [-1,1]){...} */
    char *of = stype(real(t->of)), *v[8];
    for (int i = 0; i < src->n; i++) v[i] = temp(real(t->of), as(src->kids[i], real(t->of)));
    line("%s few%d[%d];", of, id, src->n);
    for (int i = 0; i < src->n; i++) line("few%d[%d] = %s;", id, i, v[i]);
    if (rounds) *rounds = open_rounds(at, 0, body);
    if (first_) line("%s", first_);
    line("for (i64 at%d = 0; at%d < %d; at%d++) {", id, id, src->n, id);
    level++;
    each_is(s, fmt("few%d[at%d]", id, id), real(t->of));
    return 0;
  }
  if (readable(src) == src) borrows(src);
  char *l = temp(src->t, object(readable(src)));
  if (rounds) *rounds = open_rounds(at, 0, body);
  bool list = t->k == T_LIST;
  Type *of = t->k == T_MAP ? t->key : t->of;
  Node *few = fixed_list(src);
  if (first_) line("%s", first_);
  if (few) line("for (i64 at%d = 0; at%d < %d; at%d++) {", id, id, few->n, id);
  else line("for (i64 at%d = 0; at%d < (i64)%s->%s; at%d++) {", id, id, l, list ? "n" : "e->n", id);
  level++;
  if (careful && mortal(t)) line("rt_alive(%s, %s);", l, where(at));
  char *e = few ? fmt("few%s[at%d]", var(src->slot), id) : list ? fmt("((%s *)%s->p)[at%d]", stype(of), l, id) : fmt("((struct M%d *)%s->e->p)[at%d]", place_of(&maps, &nmaps, t), l, id);
  if (!list) line("if (!%s.h) continue;", e);
  each_is(s, load_in(list ? e : fmt("%s.k", e), of), of);
  return l;
}

/* ---------- functions kept in variables ---------- */
typedef struct { Type *from, *to; File *f; int at, id; bool c; } Thunk; /* c: C code calls it */
static Thunk *thunks;
static int nthunks;
static char *pointer(Type *from, Type *to, Node *n, bool c) { /* a C function that gives and takes just what `to` says */
  int i = 0;
  if (from->def && !from->def->valued) {
    from->def->valued = dirty = true;
    from->def->shared = ~0ull;
    for (int j = 0; j < from->def->nlends; j++) marked(from->def->lends[j].f, from->def->lends[j].how);
  }
  while (i < nthunks && !(thunks[i].c == c && equal_type(thunks[i].from, from) && equal_type(thunks[i].to, to))) i++;
  if (i == nthunks) {
    Thunk t = {from, to, F, n->at, i, c};
    ADD(thunks, nthunks, t);
    Buf b = {0};
    bool gives = !c && is_ref(to->of);
    put(&b, fmt("static %s fn%d(%s", c ? stype(to->of) : ctype(to->of), i, gives ? to->nin ? "rt_obj *, " : "rt_obj *" : ""));
    for (int j = 0; j < to->nin; j++) put(&b, fmt("%s%s", j ? ", " : "", c ? stype(to->in[j]) : ctype(to->in[j])));
    put(&protos, fmt("%s%s);\n", b.p, to->nin || gives ? "" : "void"));
  }
  return fmt("((void *)fn%d)", i);
}

/* ---------- expressions ---------- */
static bool null_inside(Type *t) { t = real(t); return t->k == T_LIST && real(t->of)->k == T_MAYBE; }
typedef struct { Inst *from, *to; } Edge;
static int in_comp;
static Edge *edges; /* calls outside of loops, for `once` */
static int nedges;
static Inst *by_itself(Inst *in) { in = registered(in); in->often = true; needs_object(in->d); if (~in->d->shared) { in->d->shared = ~0ull; dirty = true; } return in; } /* called, but not by a line of the program */
static Inst *registered(Inst *in) { /* the one copy of a function for these types */
  for (int i = 0; i < ninsts; i++) {
    bool ok = insts[i]->d == in->d && insts[i]->chooses == in->chooses && null_inside(insts[i]->rt) == null_inside(in->rt);
    for (int j = 0; ok && j < in->d->nfields; j++) ok = equal_type(insts[i]->pt[j], in->pt[j]);
    if (ok) return insts[i];
  }
  in->id = ninsts;
  ADD(insts, ninsts, in);
  return in;
}
static char *finish_call(Node *n, char *call, Type *gives) {
  if (real(gives)->k == T_NONE) { line("%s;", call); return "0"; }
  char *v = temp(n->t, convert(call, wide(gives), n->t, n));
  if (n->lets) { n->left = fmt("left%d", temps++); ADD(lefts, nlefts, n->left); line("%s = %s;", n->left, n->inst && n->inst->d->hands ? "rt_left" : "0"); }
  return v;
}
static char *gen_inst_(Node *n, char *rv);
static char *gen_inst(Node *n) { return gen_inst_(n, n->spot); }
static char *gen_inst_(Node *n, char *rv) { /* rv: a place for the struct that it gives */
  Inst *in = n->inst = registered(n->inst);
  if (depth_now || in_comp) in->often = true;
  else { Edge call = {I, in}; ADD(edges, nedges, call); }
  Buf b = {0};
  char **v = need(sizeof *v * (size_t)(n->n + 1));
  bool *more = need((size_t)n->n + 1);
  may(in->d);
  for (int i = n->n - 1; i > 0; i--) more[i - 1] = more[i] || calls(n->kids[i]);
  for (int i = 0; i < n->n; i++) {
    if (only_looks(n, i)) borrows(n->kids[i]);
    v[i] = as(!i && n->i && in->d->f->lib && !eq(in->d->name, "sort_by") ? readable(n->kids[i]) : n->kids[i], in->pt[i]);
    if (n->n > 1 && !simple(n->kids[i])) v[i] = temp(in->pt[i], v[i]);
  }
  for (int i = 0; i < n->n; i++) if (n->kids[i]->lent) {
    Node *k = without_some(n->kids[i]);
    v[i] = temp(in->pt[i], v[i]);
    line("if (%s) %s->h.known = !%s;", v[i], v[i], k->k == N_NAME ? left_of(k->slot) : k->left);
    if (k->k == N_NAME) line("%s = 0;", left_of(k->slot));
  }
  for (int i = 0; i < n->n; i++) held(v[i], in->pt[i], more[i]);
  put(&b, fmt("f%d_%s(", in->id, in->d->name));
  bool fill = fills(in), here = direct(in);
  if (rv || n->onward) in->d->wanted = true; else if (is_ref(in->rt)) { needs_object(in->d); rv = "0"; }
  if (is_ref(in->rt)) put(&b, fmt("%s%s", made_in(n), n->n || told(in) || fill || here ? ", " : ""));
  if (here) put(&b, fmt("%s%s", rv, n->n || told(in) ? ", " : ""));
  if (fill) put(&b, fmt("%s%s", n->lone ? n->lone : fmt("rt_list_new(%s)", made_in(n)), n->n || told(in) ? ", " : ""));
  if (told(in)) put(&b, fmt("%s%s", where(n), n->n ? ", " : ""));
  for (int i = 0; i < n->n; i++) { put(&b, i ? ", " : ""); put(&b, v[i]); }
  put(&b, ")");
  if (here && !in->d->nulls) { line("%s;", b.p); return rv; }
  return finish_call(n, b.p, in->rt);
}
static bool foreign_code; /* the program calls C */
static char *gen_foreign(Node *n) { /* found by name when it is called for the first time */
  Def *d = n->foreign, *file = member_of(d->outer, "FILE");
  if (!file || file->k != D_CONST || file->body->k != N_TEXT) fail(d->outer->f, d->outer->at, "a foreign library says where it is: string FILE=\"user32\";");
  Type *of = d->ret ? type_in(d->f, d->outer, d->outer, d->ret) : &t_none;
  Buf in = {0}, v = {0};
  if (!d->f->lib) foreign_code = true; /* the library asks for the system first */
  if (anywhere_ends) ending();
  if (anywhere_drops) dropping();
  for (int i = 0; i < n->n; i++) {
    Type *w = type_in(d->f, d->outer, d->outer, d->fields[i + 1].te);
    put(&in, fmt("%s%s", i ? ", " : "", stype(w)));
    put(&v, fmt("%s%s", i ? ", " : "", temp(w, as(n->kids[i], w))));
  }
  char *c = fmt("c%d_%s", d->id, d->name), *head = fmt("static void *%s;\n", c), *what = file->body->s;
  if (!protos.n || !strstr(protos.p, head)) put(&protos, head);
  line("rt_bind();");
  line("if (RARE(!%s)) %s = rt_foreign(%s, \"%s\", %s, \"%s has no function %s\", \"cannot open %s\");", c, c, literal(what, file->body->v), d->name, where(n), what, d->name, what);
  return finish_call(n, fmt("((%s (*)(%s))%s)(%s)", stype(of), n->n ? in.p : "void", c, n->n ? v.p : ""), of);
}
static Inst **spawned; /* the functions that tasks run */
static int nspawned;
static Inst **shared_by; /* the functions that coroutines run */
static int nshared_by;
static char *gen_spawn(Node *n, bool alone) { /* alone: nobody keeps the job */
  Node *c = n->a;
  Inst *in = c->inst = by_itself(c->inst);
  char **v = need(sizeof *v * (size_t)(c->n + 1));
  bool *more = need((size_t)c->n + 1);
  Buf b = {0};
  has_tasks = true;
  if (n->shares) { if (!in->shares) { in->shares = true; ADD(shared_by, nshared_by, in); } }
  else if (!in->spawned) { in->spawned = true; ADD(spawned, nspawned, in); }
  for (int i = c->n - 1; i > 0; i--) more[i - 1] = more[i] || calls(c->kids[i]);
  for (int i = 0; i < c->n; i++) v[i] = temp(in->pt[i], as(c->kids[i], in->pt[i]));
  for (int i = 0; i < c->n; i++) held(v[i], in->pt[i], more[i]);
  if (n->shares) {
    put(&b, fmt("coroutine%d(%s, %s, %d", in->id, alone ? "0" : made_in(n), where(n), alone));
    for (int i = 0; i < c->n; i++) put(&b, fmt(", %s", v[i]));
    put(&b, ")");
    meanwhile(); /* where the job ends, this function waits */
    if (alone) { line("%s;", b.p); return ""; }
    return temp(n->t, b.p);
  }
  put(&b, alone ? "rt_go_(" : fmt("rt_go(%s, ", made_in(n)));
  put(&b, fmt("spawn%d(%s", in->id, where(n)));
  for (int i = 0; i < c->n; i++) put(&b, fmt(", %s", v[i]));
  put(&b, alone ? "), 1)" : "))");
  if (alone) { line("%s;", b.p); return ""; }
  return temp(n->t, b.p);
}
static void compile_spawn(Inst *in) { /* taskN runs f in another heap, spawnN gives it copies of the values */
  Def *d = in->d;
  Buf head = {0}, b = {0};
  int id = in->id;
  bool packs = false;
  put(&types, fmt("struct T%d { int none;", id));
  for (int i = 0; i < d->nfields; i++) put(&types, fmt(" %s a%d;", ctype(in->pt[i]), i));
  put(&types, " };\n");
  put(&b, fmt("static void task%d(rt_task *t) {\n  struct T%d *g = (struct T%d *)t->given;\n  rt_obj *own = rt_block();\n", id, id, id));
  Type *r = real(in->rt);
  bool gives = is_ref(r);
  put(&b, r->k == T_NONE ? "  " : fmt("  %s v = ", ctype(r)));
  put(&b, fmt("f%d_%s(%s%s", id, d->name, fills(in) ? "own, rt_list_new(own)" : gives ? "own" : "", told(in) ? gives ? ", t->where" : "t->where" : ""));
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("%sg->a%d", i || told(in) || gives ? ", " : "", i));
  put(&b, ");\n");
  if (heavy(r)) put(&b, fmt("  rt_pack p;\n  rt_pack_begin(&p);\n  *(%s *)t->result = %s;\n  t->out = rt_kept_of(rt_pack_end(&p));\n", is_ref(r) ? "void *" : ctype(r), packed(r, "v")));
  else if (r->k != T_NONE) put(&b, fmt("  *(%s *)t->result = v;\n", ctype(r)));
  put(&b, "}\n");
  put(&head, fmt("static rt_task *spawn%d(const char *at", id));
  for (int i = 0; i < d->nfields; i++) { put(&head, fmt(", %s a%d", ctype(in->pt[i]), i)); packs |= heavy(in->pt[i]); }
  put(&head, ")");
  put(&protos, fmt("%s;\n", head.p));
  put(&b, fmt("%s {\n  rt_task *t = rt_task_new(sizeof(struct T%d), task%d, at);\n  struct T%d *g = (struct T%d *)t->given;\n", head.p, id, id, id, id));
  if (packs) put(&b, "  rt_pack p;\n  rt_pack_begin(&p);\n");
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("  g->a%d = %s;\n", i, packed(in->pt[i], fmt("a%d", i))));
  if (packs) put(&b, "  t->heap = rt_pack_end(&p);\n");
  put(&b, "  return t;\n}\n");
  put(&bodies, b.p);
}
static char *kept_value(Type *t, char *v) { return is_ref(t) ? fmt("rt_load(%s)", v) : v; }
static void compile_shared(Inst *in) { /* coroutineN puts what f gets into the job, corunN runs f with that, coriseN: the job lasts longer */
  Def *d = in->d;
  Buf head = {0}, b = {0};
  int id = in->id;
  Type *r = real(in->rt);
  bool gives = is_ref(r), rises = gives;
  put(&types, fmt("struct CT%d { int none;", id));
  for (int i = 0; i < d->nfields; i++) { put(&types, fmt(" %s a%d;", stype(in->pt[i]), i)); rises |= is_ref(in->pt[i]); }
  put(&types, " };\n");
  put(&b, fmt("static void corun%d(rt_task *t) {\n  struct CT%d *g = (struct CT%d *)t->given;\n  rt_obj *own = rt_block();\n", id, id, id));
  put(&b, r->k == T_NONE ? "  " : fmt("  %s v = ", ctype(r)));
  put(&b, fmt("f%d_%s(%s%s", id, d->name, fills(in) ? "own, rt_list_new(own)" : gives ? "own" : "", told(in) ? gives ? ", t->where" : "t->where" : ""));
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("%s%s", i || told(in) || gives ? ", " : "", kept_value(in->pt[i], fmt("g->a%d", i))));
  put(&b, ");\n");
  if (r->k != T_NONE) put(&b, fmt("  *(%s *)t->result = %s;\n", stype(r), stored("v", r, "(rt_obj *)t->handle", false, 0)));
  put(&b, "  rt_block_end(own);\n}\n");
  if (rises) {
    put(&b, fmt("static void corise%d(rt_task *t) {\n  struct CT%d *g = (struct CT%d *)t->given;\n  (void)g;\n", id, id, id));
    for (int i = 0; i < d->nfields; i++) if (is_ref(in->pt[i])) put(&b, fmt("  rt_rises(g->a%d, %s);\n", i, lifter(in->pt[i])));
    if (gives) put(&b, fmt("  if (t->done) rt_rises(*(ref *)t->result, %s);\n", lifter(r)));
    put(&b, "}\n");
  }
  put(&head, fmt("static rt_handle *coroutine%d(rt_obj *to, const char *at, int alone", id));
  for (int i = 0; i < d->nfields; i++) put(&head, fmt(", %s a%d", ctype(in->pt[i]), i));
  put(&head, ")");
  put(&protos, fmt("%s;\n", head.p));
  put(&b, fmt("%s {\n  rt_task *t = rt_task_new(sizeof(struct CT%d), corun%d, at);\n  struct CT%d *g = (struct CT%d *)t->given;\n  (void)g;\n  rt_handle *h = rt_coroutine_new(to, t, alone);\n", head.p, id, id, id, id));
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("  g->a%d = %s;\n", i, stored(fmt("a%d", i), in->pt[i], "(rt_obj *)h", false, 0)));
  if (rises) put(&b, fmt("  t->rise = corise%d;\n", id));
  put(&b, "  rt_coroutine_go(t);\n  return h;\n}\n");
  put(&bodies, b.p);
}
static char *gen_call(Node *n) {
  if (waits(n)) meanwhile();
  if (n->te) { char *text = temp(&t_text, as(n->kids[0], &t_text)); return temp(n->t, is_ref(n->t) ? fmt("%s(%s, %s)", helper(H_FROM, n->t, 0), made_in(n), text) : fmt("%s(%s)", helper(H_FROM, n->t, 0), text)); }
  if (n->foreign) return gen_foreign(n);
  if (n->inst) return gen_inst(n);
  if (n->v) return gen_built(n);
  Type *t = core(n->slot ? n->slot->type : n->a->t);
  Buf b = {0}, c = {0};
  if (anywhere_ends) ending();
  if (anywhere_drops) dropping();
  bool gives = is_ref(t->of);
  put(&b, fmt("((%s (*)(%s", ctype(t->of), gives ? n->n ? "rt_obj *, " : "rt_obj *" : ""));
  if (gives) put(&c, fmt("%s%s", made_in(n), n->n ? ", " : ""));
  for (int i = 0; i < n->n; i++) {
    put(&b, fmt("%s%s", i ? ", " : "", ctype(t->in[i])));
    put(&c, fmt("%s%s", i ? ", " : "", temp(t->in[i], as(n->kids[i], t->in[i]))));
  }
  char *f = n->slot ? var(n->slot) : temp(n->a->t, gen(n->a));
  line("rt_some(%s, %s);", f, where(n));
  return finish_call(n, fmt("%s%s))%s)(%s)", b.p, n->n || gives ? "" : "void", f, c.n ? c.p : ""), t->of);
}
static void put_text(char *v, Type *t, const char *fmt_) { /* the text of a value goes to the end of the text being built */
  t = real(t);
  char c = fmt_ ? fmt_[0] : 0;
  int d = fmt_ && fmt_[1] ? atoi(fmt_ + 1) : c == 'F' || c == 'N' ? 2 : c == 'E' ? 6 : 0;
  bool u = t->k == T_INT && t->w == -64, big = huge(t);
  if (t->k == T_INT && (c == 'F' || c == 'N')) { line("sb_%s(%s, 0, %d);", big ? "big" : u ? "uint" : "int", v, c == 'N'); if (d) line("sb_c('.'); sb_fill('0', %d);", d); }
  else if (c == 'F' || c == 'N') line("sb_fixed(%s, %d, %d);", v, d, c == 'N');
  else if (c == 'E') line("sb_exponent(%s(%s), %d);", big ? "rt_big_float" : t->k == T_INT ? "(double)" : "", v, d);
  else if (c == 'X' || c == 'x') line(big ? "sb_big_hex(%s, %d, %d);" : "sb_hex((i64)%s, %d, %d);", v, d, c == 'X');
  else if (t->k == T_INT) line("sb_%s(%s, %d, 0);", big ? "big" : u ? "uint" : "int", v, d);
  else if (t->k == T_FLOAT) line("sb_float(%s);", v);
  else if (t->k == T_BOOL) line("sb_bool(%s);", v);
  else if (t->k == T_CHAR) line("sb_char(%s);", v);
  else if (t->k == T_TEXT) line("sb_put(%s.p, %s.n);", v, v);
  else { line("%s;", show(t, v)); if (is_ref(t)) line("rt_forget_pairs();"); }
}
static void put_value(char *v, Node *p) { /* the same for what may be null */
  Type *t = real(p->a->t);
  if (t->k == T_MAYBE && !null_or_flat(t)) {
    line("if (%s) sb_put(\"null\", 4); else {", is_null(v, t));
    put_text(boxed(t) ? fmt("%s.v", v) : v, core(t), p->fmt);
    line("}");
  }
  else put_text(v, p->a->t, p->fmt);
}
static bool plain_value(int k) { return k == T_INT || k == T_FLOAT || k == T_BOOL || k == T_CHAR || k == T_TEXT; }
static char *gen_text(Node *n, Slot *onto) { /* onto: s=$"{s}..." makes the text of s longer without copying it each time */
  char **v = need(sizeof *v * (size_t)(n->n + 1)), **wide = need(sizeof *wide * (size_t)(n->n + 1)), *s = next_temp();
  bool *now = need(sizeof *now * (size_t)(n->n + 1));
  for (int i = onto ? 1 : 0; i < n->n; i++) if (n->kids[i]->k == N_EXPR) {
    Node *p = n->kids[i];
    v[i] = temp(p->a->t, gen(p->a));
    for (int j = i + 1; j < n->n && !now[i]; j++) if (!plain_value(core(p->a->t)->k) && n->kids[j]->k == N_EXPR && calls(n->kids[j])) { /* $"{xs} {xs.pop()}": its text is made before what follows can change it */
      char *from = next_temp();
      now[i] = true;
      line("char *%s = rt_top;", from);
      put_value(v[i], p);
      v[i] = temp(&t_text, fmt("sb_end(%s)", from));
    }
    if (p->b) wide[i] = temp(&t_int, as(p->b, &t_int));
    else if (p->v) wide[i] = fmt("%lld", (long long)p->v);
  }
  line("char *%s = rt_top;", s);
  for (int i = onto ? 1 : 0; i < n->n; i++) {
    Node *p = n->kids[i];
    if (p->k == N_TEXT) { char *t = literal(p->s, p->v); line("sb_put(%s, %lld);", fmt("(%s).p", t), (long long)p->v); continue; }
    char *from = s;
    if (wide[i]) { from = next_temp(); line("char *%s = rt_top;", from); }
    if (now[i]) line("sb_put(%s.p, %s.n);", v[i], v[i]); else put_value(v[i], p);
    if (wide[i]) line("sb_align(%s, %s);", from, wide[i]);
  }
  if (!onto) return temp(&t_text, fmt("sb_end(%s)", s));
  int out = nscopes - 1; /* where a long one lives: outside of every loop that makes it longer */
  for (int i = nscopes - 1; i > 0; i--) if (scopes[i].loop) {
    Carried *all = 0;
    int count = 0;
    find_carried(scopes[i].loop->b, scopes[i].loop, &all, &count);
    for (int j = 0; j < count; j++) if (all[j].slot == onto) out = i - 1;
  }
  onto->grows = true;
  owns[scopes[out].objects] = true;
  return temp(&t_text, fmt("rt_append(own%d, &grow%s, %s, %s)", scopes[out].objects, var(onto), var(onto), s));
}
static char *gen_equal(Node *n) {
  bool not = n->s[0] == '!';
  Type *a = real(n->a->t), *b = real(n->b->t);
  if (a->k == T_NULL || b->k == T_NULL) {
    char *x = n->a->k == N_NULL ? "0" : gen(n->a);
    if (a->k != T_NULL && calls(n->b)) x = temp(a, x);
    char *y = n->b->k == N_NULL ? "0" : gen(n->b); /* if(say()==null): it is called, also if that is always null */
    return temp(&t_bool, a->k == b->k ? (not ? "0" : "1") : fmt("%s(%s)", not ? "!" : "", a->k == T_NULL ? is_null(y, b) : is_null(x, a)));
  }
  Type *w = core(a)->k == T_FLOAT || core(b)->k == T_FLOAT ? &t_float : core(a)->k == T_STRUCT ? &common(core(a)->def, core(b)->def)->type : core(a);
  if (a->k == T_MAYBE || b->k == T_MAYBE) w = maybe(w);
  bool more = calls(n->b);
  char *x = as(n->a, w);
  if (!simple(n->a)) x = temp(w, x);
  char *y = as(n->b, w);
  if (!simple(n->b)) y = temp(w, y);
  held(x, w, more);
  return temp(&t_bool, fmt("%s(%s)", not ? "!" : "", equal(w, x, y, where(n))));
}
static bool multiplies(Node *n) { return n->k == N_BIN && (strchr("*/%", n->s[0]) || multiplies(n->a) || multiplies(n->b)); }
static bool around_an_edge(Node *n) { /* (x+dx+size)%size, (i+1)%size: mostly it is that number, or once more than size. nothing has to be divided */
  Node *a = n->a, *b = n->b;
  return n->s[0] == '%' && a->k == N_BIN && !a->value && strchr("+-", a->s[0]) && !multiplies(a) && (b->k == N_NAME || b->k == N_FIELD || b->k == N_CALL);
}
/* (x+dx+size)%size where x goes from 0 to size and dx from -1 to 2: it is x+dx, or once size more or less than that. how much the sum can be is known here, so nothing is asked when the program runs */
static Node *ranges[64]; /* the loops over a..b around this line */
static int nranges;
static bool during(Node *loop) { if (loop->k == N_COMP ? loop->b->k != N_RANGE : loop->a->k != N_RANGE) return false; if (nranges < 64) ranges[nranges] = loop; nranges++; return true; }
static bool gives_to(Node *n, Slot *s) { /* could running n give this variable another value? */
  if (!n) return false;
  if (n->k == N_FN || n->k == N_SPAWN || ((n->k == N_FOR || n->k == N_COMP) && n->slot == s) || (n->k == N_SET && n->a->k == N_NAME && n->a->slot == s)) return true;
  for (int i = 0; i < n->n; i++) if (gives_to(n->kids[i], s)) return true;
  return gives_to(n->a, s) || gives_to(n->b, s) || gives_to(n->c, s);
}
static bool gives_field(Node *n, Field *f) {
  if (!n) return false;
  if (n->k == N_FN || n->k == N_SPAWN || n->k == N_DESTROY || (n->k == N_CALL && (n->inst || !n->v)) || (n->k == N_SET && n->a->k == N_FIELD && eq(n->a->field->name, f->name))) return true;
  for (int i = 0; i < n->n; i++) if (gives_field(n->kids[i], f)) return true;
  return gives_field(n->a, f) || gives_field(n->b, f) || gives_field(n->c, f);
}
static bool same_number(Node *a, Node *b) {
  if (a->value || b->value || a->k != b->k || real(a->t)->k != T_INT) return false;
  if (a->k == N_NAME) return a->slot && a->slot == b->slot;
  return a->k == N_FIELD && a->field == b->field && is_this(a->a) && is_this(b->a) && !in_place(core(a->a->t));
}
static bool stays_so(Node *n, Node *loop) { Node *in[] = {loop->k == N_COMP ? loop->a : loop->b, loop->c}; for (int i = 0; i < 2; i++) if (n->k == N_NAME ? gives_to(in[i], n->slot) : gives_field(in[i], n->field)) return false; return true; }
typedef struct { bool known; int64_t lo, hi; int times; } Reach; /* from lo to hi, and that many times the divisor more. in a loop variable, `times` counts only for hi */
static bool plain_number(Node *n, int64_t *v) {
  if (n->value) return plain_number(n->value, v);
  if (n->k == N_NEG) { if (!plain_number(n->a, v)) return false; *v = -*v; return true; }
  if (n->k != N_INT || n->s || n->v > 1 << 30 || n->v < -(1 << 30)) return false;
  *v = n->v;
  return true;
}
static Reach reach(Node *n, Node *by, bool *moves_) { /* moves_: a variable goes up to the divisor */
  int64_t v;
  if (plain_number(n, &v)) return (Reach){true, v, v, 0};
  if (same_number(n, by)) return (Reach){true, 0, 0, 1};
  if (n->value || real(n->t)->k != T_INT || huge(real(n->t)) || real(n->t)->w == -64) return (Reach){0};
  if (n->k == N_NAME && n->slot) for (int i = least(nranges, 64) - 1; i >= 0; i--) if (ranges[i]->slot == n->slot) {
    Node *l = ranges[i], *r = l->k == N_COMP ? l->b : l->a;
    bool no = false;
    if (!stays_so(n, l)) return (Reach){0};
    Reach a = reach(r->a, by, &no), b = reach(r->b, by, &no);
    if (no || !a.known || !b.known || a.times || b.times < 0 || b.times > 1 || (b.times && !stays_so(by, l)) || (b.times && *moves_)) return (Reach){0};
    if (b.times) *moves_ = true;
    return (Reach){true, a.lo, b.hi - 1, 0};
  }
  if (n->k != N_BIN || (!eq(n->s, "+") && !eq(n->s, "-"))) return (Reach){0};
  bool other = false, plus = *n->s == '+';
  Reach a = reach(n->a, by, moves_), b = reach(n->b, by, plus ? moves_ : &other);
  if (other || !a.known || !b.known || (!plus && b.times)) return (Reach){0};
  Reach c = {true, plus ? a.lo + b.lo : a.lo - b.hi, plus ? a.hi + b.hi : a.hi - b.lo, a.times + b.times};
  if (c.lo < -(1 << 30) || c.hi > 1 << 30 || c.times > 1) c.known = false;
  return c;
}
static int64_t wraps(Node *n) { /* the divisor has to be at least that. 0: it is not such a sum */
  if (n->s[0] != '%' || n->a->k != N_BIN || n->a->value || (n->b->k != N_NAME && n->b->k != N_FIELD)) return 0;
  bool to_the_edge = false;
  Reach r = reach(n->a, n->b, &to_the_edge);
  if (!r.known || !to_the_edge || (!r.times && r.lo < 0)) return 0;
  return (r.times ? 1 : -1) * (-r.lo > r.hi + 1 ? -r.lo > 1 ? -r.lo : 1 : r.hi + 1 > 1 ? r.hi + 1 : 1);
}
static char *gen_binary(Node *n) {
  char *op = n->s;
  if (eq(op, "&&") || eq(op, "||")) {
    char *r = temp(&t_bool, gen(n->a));
    line("if (%s%s) {", eq(op, "||") ? "!" : "", r);
    level++;
    line("%s = %s;", r, gen(n->b));
    level--;
    line("}");
    return r;
  }
  if (eq(op, "==") || eq(op, "!=")) {
    TKind a = real(n->a->t)->k, b = real(n->b->t)->k;
    if ((a != T_INT && a != T_FLOAT) || (b != T_INT && b != T_FLOAT)) return gen_equal(n);
  }
  Type *a = real(n->a->t), *b = real(n->b->t);
  if (a->k == T_TEXT) {
    char *x = temp(&t_text, gen(n->a)), *y = temp(&t_text, gen(n->b));
    return temp(&t_bool, fmt("rt_cmp(%s, %s) %s 0", x, y, op));
  }
  bool real_ = a->k == T_FLOAT || b->k == T_FLOAT, big = huge(a) || huge(b), u = !big && (a->w == -64 || b->w == -64);
  Type *w = real_ ? &t_float : a->k == T_CHAR ? &t_char : big ? &t_i128 : u ? &t_u64 : &t_int;
  char *x = as(n->a, w);
  if (calls(n->a) || calls(n->b)) x = temp(w, x);
  char *y = as(n->b, w);
  if (strchr("=!<>", op[0])) return temp(&t_bool, fmt("%s %s %s", x, op, y));
  if (real_) return temp(n->t, op[0] == '%' ? fmt("rt_fmod(%s, %s)", x, y) : fmt("%s %s %s", x, op, y));
  if (op[0] == '/' || op[0] == '%') {
    if (n->b->k == N_INT && n->b->v == 0) fail(F, n->at, "divided by zero");
    int64_t wrap = big || u ? 0 : wraps(n);
    if (wrap) return temp(n->t, fmt("rt_wrap%s(%s, %s, %d, %s)", wrap > 0 ? "" : "_up", x, y, (int)(wrap > 0 ? wrap : -wrap), where(n)));
    return temp(n->t, fmt("rt_%s%s(%s, %s, %s)", big ? "big_" : u ? "u" : around_an_edge(n) ? "edge_" : "", op[0] == '/' ? "div" : "mod", x, y, where(n)));
  }
  if (big) return temp(n->t, fmt("(i128)((u128)%s %s (u128)%s)", x, op, y));
  return temp(n->t, fmt("(%s)((u64)%s %s (u64)%s)", u ? "u64" : "i64", x, op, y));
}
static Def **empty_of; /* the cases without values that the program uses, of enums that also have others */
static int *empty_tags, nempty;
static char *gen_build(Node *n) {
  Type *t = real(n->t);
  if (in_place(t)) {
    if (n->a) { char *from = temp(n->a->t, object(n->a)); if (n->d) n->d->s = from; } /* no d: every field is given, or x has none of the others */
    char *o = temp(t, "{0}"), *at = n->field ? fmt("u.c%d.", (int)(n->field - t->def->fields)) : "";
    if (n->field) line("%s.tag = %d;", o, (int)(n->field - t->def->fields));
    Field *all = n->field ? n->field->sub : t->def->fields;
    int count = n->field ? n->field->nsub : t->def->nfields;
    for (int i = 0; i < n->n; i++) for (int j = 0; j < count; j++) if (eq(all[j].name, n->names[i])) { char *v = as(n->kids[i], all[j].t); line("%s.%sf_%s = %s;", o, at, n->names[i], v); }
    return o;
  }
  char *to = made_in(n);
  if (t->k == T_ENUM && n->field && word_bits(t) && word_case(n->field)) {
    char *v = n->field->nsub ? temp(n->field->sub[0].t, as(n->kids[0], n->field->sub[0].t)) : 0;
    return temp(t, word_of(t, (int)(n->field - t->def->fields), v, to));
  }
  if (t->k == T_MAP || t->k == T_SET) return temp(t, fmt("rt_map_new(%s)", to));
  if (t->k == T_CHANNEL) { has_tasks = true; return temp(t, fmt("rt_channel_new(%s)", to)); }
  Def *d = t->def;
  Field *all = n->field ? n->field->sub : d->fields;
  int count = n->field ? n->field->nsub : d->nfields;
  if (n->a) { char *from = temp(n->a->t, object(n->a)); if (n->d) n->d->s = from; } /* no d: every field is given, or x has none of the others */
  char *o = temp(t, fmt("rt_new(%s, sizeof(%s), W%d)", to, struct_name(d), walked(t))), *at = n->field ? fmt("u.c%d.", (int)(n->field - d->fields)) : "";
  if (n->field) line("%s->tag = %d;", o, (int)(n->field - d->fields));
  for (int i = 0; i < n->n; i++) {
    Type *ft = 0;
    for (int j = 0; j < count; j++) if (eq(all[j].name, n->names[i])) ft = all[j].t;
    char *v = temp(ft, gen_into(n->kids[i], ft, o));
    line("%s->%sf_%s = %s;", o, at, n->names[i], stored(v, ft, o, n->kids[i]->fits, n->kids[i]));
  }
  return o;
}
static char *gen(Node *n) {
  if (n->value) { if (is_ref(n->t)) n->value->into = made_in(n); return real(n->t)->k == T_ENUM && n->k == N_FIELD && n->v ? gen(n->value) : as(n->value, n->t); }
  switch (n->k) {
  case N_INT: return n->s ? n->s : n->v == INT64_MIN ? "(-0x7FFFFFFFFFFFFFFFll - 1)" : fmt("%lldll", (long long)n->v);
  case N_FLOAT: return fmt("%.17g%s", n->f, strpbrk(fmt("%.17g", n->f), ".en") ? "" : ".0");
  case N_BOOL: return n->v ? "1" : "0";
  case N_CHAR: return fmt("%lldu", (long long)n->v);
  case N_TEXT: return literal(n->s, n->v);
  case N_NULL: return "0";
  case N_KNOWN: return n->s;
  case N_SOME: {
    char *v = gen(n->a);
    Type *t = real(n->a->t);
    return t->k == T_MAYBE ? convert(v, t, n->t, n) : v;
  }
  case N_NAME:
    if (real(n->t)->k == T_FN && !n->slot) return "0";
    if (careful && is_ref(n->t) && mortal(n->t)) line("RT_HERE(%s);", var(n->slot));
    return n->some && boxed(n->slot->type) ? fmt("%s.v", var(n->slot)) : var(n->slot);
  case N_CALL: return gen_call(n);
  case N_SPAWN: return gen_spawn(n, false);
  case N_NEG: return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("-%s", gen(n->a)) : fmt(huge(n->t) ? "(%s)(0 - (u128)%s)" : "(%s)(0 - (u64)%s)", ctype(n->t), gen(n->a)));
  case N_NOT: return temp(n->t, fmt("!%s", gen(n->a)));
  case N_FIELD:
    if (real(n->t)->k == T_FN && !n->field) return "0";
    if (n->v) {
      Def *d = real(n->t)->def;
      int i = 0, tag = (int)(n->field - d->fields);
      if (d->flat) return fmt("((%s){.tag = %d})", struct_name(d), tag);
      if (word_bits(real(n->t))) return word_of(n->t, tag, 0, 0);
      while (i < nempty && (empty_of[i] != d || empty_tags[i] != tag)) i++;
      if (i == nempty) { int m = nempty; ADD(empty_of, nempty, d); ADD(empty_tags, m, tag); }
      return fmt("((%s *)CASE(C%d))", struct_name(d), i);
    }
    if (call_of(n->a) && !call_of(n->a)->whole_one) call_of(n->a)->spot = spot_for(call_of(n->a));
    return temp(n->t, load_in(place(n), n->t));
  case N_INDEX:
    if (core(n->a->t)->k == T_TEXT) { char *s = temp(core(n->a->t), gen(n->a)); return temp(n->t, fmt("rt_char_at(%s, %s, %s)", s, gen(n->b), where(n))); }
    return temp(n->t, load_in(place(n), n->t));
  case N_SLICE: {
    Type *t = real(n->t);
    char *a = temp(&t_int, gen(n->b)), *b = n->c ? temp(&t_int, gen(n->c)) : 0;
    if (t->k == T_TEXT) { char *s = temp(t, gen(n->a)); return temp(t, fmt("rt_part(%s, %s, %s, %s)", s, a, b ? b : fmt("%s.n", s), where(n))); }
    char *l = object(readable(n->a));
    if (!b) b = fmt("(i64)%s->n", l);
    line("rt_to = %s;", made_in(n));
    if (n->copies) return temp(t, fmt("rt_slice_own(%s, %s, %s, %s, %s)", l, a, b, where(n), helper(H_OWN, t->of, 0)));
    if (is_ref(t->of) && !n->sound) return temp(t, fmt("rt_slice_refs(%s, %s, %s, %s, %s)", l, a, b, where(n), lifter(t->of)));
    if (core(t->of)->k != T_TEXT) return temp(t, fmt("rt_slice(%s, sizeof(%s), %s, %s, %s)", l, stype(t->of), a, b, where(n)));
    line("rt_check_part(%s, %s, (i64)%s->n, %s);", a, b, l, where(n));
    char *r = temp(t, "rt_list_new(rt_to)");
    int id = temps++;
    line("for (i64 at%d = %s; at%d < %s; at%d++) { str e = rt_store_text(%s, ((str *)%s->p)[at%d]); RT_ADD(str, %s, e); }", id, a, id, b, id, r, l, id, r);
    return r;
  }
  case N_INTERP: return gen_text(n, 0);
  case N_LIST: {
    char *l = temp(n->t, n->lone ? fmt("rt_clear(%s)", n->lone) : fmt("rt_list_new(%s)", made_in(n)));
    Type *of = real(real(n->t)->of);
    if (n->n) line(n->lone ? "rt_room(%s, sizeof(%s), %d, \"\");" : "rt_grow(%s, sizeof(%s), %d);", l, stype(of), n->n);
    for (int i = 0; i < n->n; i++) {
      char *v = temp(of, gen_into(n->kids[i], of, l)), *k = next_temp();
      line("%s %s = %s;", stype(of), k, stored(v, of, l, n->kids[i]->fits, n->kids[i]));
      line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    }
    return l;
  }
  case N_COMP: {
    char *l = temp(n->t, n->lone ? fmt("rt_clear(%s)", n->lone) : fmt("rt_list_new(%s)", made_in(n)));
    Type *of = real(real(n->t)->of);
    bool known = n->b->k == N_RANGE && !n->c;
    char *va = 0, *vb = 0, *nth = 0;
    if (known) {
      va = temp(&t_int, gen(n->b->a));
      vb = temp(&t_int, gen(n->b->b));
      line("rt_room(%s, sizeof(%s), %s < %s ? (i64)((u64)%s - (u64)%s) : 0, %s);", l, stype(of), va, vb, vb, va, where(n));
      int id = temps++;
      line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
      level++;
      each_is(n->slot, fmt("at%d", id), &t_int);
      nth = fmt("(at%d - %s)", id, va);
    } else open_for(n->slot, n->b, n, 0, 0);
    in_comp++;
    bool in = during(n);
    if (n->c) { line("if (%s) {", gen(n->c)); level++; }
    char *v = temp(of, gen_into(n->a, of, l)), *k = next_temp();
    line("%s %s = %s;", stype(of), k, stored(v, of, l, n->a->fits, n->a));
    if (known) line("((%s *)%s->p)[%s] = %s;", stype(of), l, nth, k);
    else line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    in_comp--;
    nranges -= in;
    if (n->c) { level--; line("}"); }
    level--;
    line("}");
    if (known) line("%s->n = (rt_len)(%s < %s ? (u64)%s - (u64)%s : 0);", l, va, vb, vb, va);
    return l;
  }
  case N_BUILD: return gen_build(n);
  case N_BIN: return gen_binary(n);
  default: fail(F, n->at, "not a value");
  }
}
static char *gen_joined(Node *n) {
  Node *c = n->kids[0];
  bool chars = n->n == 1;
  Type *of = real(real(c->t)->of);
  char *between = chars || (n->kids[1]->k == N_TEXT && !n->kids[1]->v) ? 0 : temp(&t_text, as(n->kids[1], &t_text));
  int id = temps++;
  if (between) line("_Bool more%d = 0;", id);
  before_for = fmt("char *from%d = rt_top;", id); /* what the loop goes through can be a text that was just made: it stands in front */
  open_for(c->slot, c->b, c, 0, 0);
  in_comp++;
  bool in = during(c);
  line("char *end%d = rt_top;", id);
  if (c->c) {
    char *yes = temp(&t_bool, gen(c->c));
    line("rt_top = end%d;", id);
    line("if (%s) {", yes);
    level++;
  }
  if (between) line("if (more%d) { sb_put(%s.p, %s.n); end%d = rt_top; }", id, between, between, id);
  if (between) line("more%d = 1;", id);
  char *v = temp(of, as(c->a, of));
  if (chars) line("rt_top = end%d; sb_char(%s);", id, v);
  else line("sb_part(end%d, %s, %s);", id, v, where(n));
  in_comp--;
  nranges -= in;
  if (c->c) { level--; line("}"); }
  level--;
  line("}");
  return temp(&t_text, fmt("sb_end(from%d)", id));
}
static char *gen_counted(Node *n, bool sum) { /* [x for x in xs if ...].length() and [f(x) for x in xs].sum() */
  Node *c = n->kids[0];
  Type *of = real(real(c->t)->of);
  char *r = temp(sum ? n->t : &t_int, "0");
  bool whole = real(n->t)->k == T_INT, big = huge(n->t);
  open_for(c->slot, c->b, c, 0, 0);
  in_comp++;
  bool in = during(c);
  if (c->c) { line("if (%s) {", gen(c->c)); level++; }
  char *v = !sum && c->a->k == N_NAME ? 0 : temp(of, as(c->a, of));
  if (!sum) line("%s++;", r);
  else line("%s = %s(%s%s + %s%s);", r, whole ? fmt("(%s)", ctype(n->t)) : "", !whole ? "" : big ? "(u128)" : "(u64)", r, !whole ? "" : big ? "(u128)" : "(u64)", v);
  in_comp--;
  nranges -= in;
  if (c->c) { level--; line("}"); }
  level--;
  line("}");
  return r;
}

/* ---------- statements ---------- */
static void gen_block(Node *n);
/* match(op){Add{...}Call{args=[...];...}} return next; when nothing in front of it makes an object that ends with the function, and what a branch makes is not
   needed behind it, each branch has a block of its own: most calls need none. they stand in place of the block of the function, scopes[0] */
static int branches[64], nbranches; /* those that are open */
static struct { Node *block; int at; } running[128]; /* the statements that are written now, outside of loops */
static int nrunning;
static void end_function(void) { /* for return: also the blocks that the function opened around it */
  end_block(scopes[0].objects, true);
  for (int i = nbranches - 1; i >= 0; i--) end_block(branches[i], true);
}
static void set_there(Node *n, bool on) {
  if (!n) return;
  if (n->k == N_SET && n->a->k == N_NAME && n->a->slot && heavy_slot(n->a->slot)) n->a->slot->in_branch = on;
  for (int i = 0; i < n->n; i++) set_there(n->kids[i], on);
  set_there(n->a, on);
  set_there(n->b, on);
  set_there(n->c, on);
}
static bool needs_branch(Node *n) {
  if (!n) return false;
  if (n->k == N_NAME && n->slot && n->slot->in_branch) return true;
  for (int i = 0; i < n->n; i++) if (needs_branch(n->kids[i])) return true;
  return needs_branch(n->a) || needs_branch(n->b) || needs_branch(n->c);
}
static bool branches_own(Node *n) { /* n: an if or a match, whose condition is written already */
  if (late || knows_tasks || depth_now || nscopes != 1 || !I->pt || nbranches == 64 || !nrunning || nrunning == 128 || owns[scopes[0].objects]) return false;
  bool needed = false;
  set_there(n, true);
  for (int k = 0; k < nrunning && !needed; k++) for (int i = running[k].at + 1; i < running[k].block->n && !needed; i++) needed = needs_branch(running[k].block->kids[i]);
  set_there(n, false);
  return !needed;
}
static void open_branch(void) {
  int id = ++scope_ids;
  ADD(owns, nowns, false);
  ADD(holds, nholds, (Holds){0});
  branches[nbranches++] = scopes[0].objects;
  scopes[0].objects = id;
  own_line(id, fmt("rt_obj *own%d = rt_block();", id));
}
static void close_branch(Node *code) {
  if (!ends(code)) end_block(scopes[0].objects, true);
  scopes[0].objects = branches[--nbranches];
}
static void close_scopes(int down_to) { /* for return and break: end what the open blocks own */
  for (int i = nscopes - 1; i >= down_to; i--) {
    if (i) end_block(scopes[i].objects, true); else end_function();
    if (scopes[i].text) line("rt_top = mark%d;", scopes[i].text);
  }
  if (!down_to && keeps_text) line("rt_top = mark0;");
}
static bool goes_on(Node *n) { /* a continue of this loop */
  if (!n || n->k == N_FOR || n->k == N_WHILE) return false;
  if (n->k == N_CONTINUE) return true;
  for (int i = 0; i < n->n; i++) if (goes_on(n->kids[i])) return true;
  return goes_on(n->b) || goes_on(n->c);
}
static int round_end; /* the label behind the body of the innermost loop: a continue goes there */
static void gen_body(Node *n, Rounds *r) { /* a loop body, in the block of its rounds */
  int keep = round_end;
  bool on = goes_on(n);
  round_end = on ? temps++ : 0;
  gen_block(n);
  if (on) line("next%d:;", round_end);
  if (r && (on || !ends(n))) end_round(r, false);
  round_end = keep;
}
static bool makes(Node *n) { /* could this code make text or objects? */
  if (!n) return false;
  if (only_counts(n)) { n = n->kids[0]; return makes(n->a) || makes(n->b) || makes(n->c); }
  if (n->k == N_INTERP || n->k == N_LIST || n->k == N_COMP || (n->k == N_BUILD && is_ref(n->t)) || n->k == N_SPAWN || n->k == N_SLICE || new_one(n)) return true;
  if (n->k == N_CALL && heavy(n->t)) return true;
  for (int i = 0; i < n->n; i++) if (makes(n->kids[i])) return true;
  return makes(n->a) || makes(n->b) || makes(n->c);
}
static bool drops(Node *n) { /* could it take an object or a text out of its place? */
  if (!n) return false;
  if (waits(n) && anywhere_drops) return true;
  if (n->k == N_DESTROY || (n->k == N_SET && !n->swaps && (n->filters || (n->a->k != N_NAME && heavy(n->a->t))))) return true;
  if (n->k == N_CALL) {
    if (n->inst ? n->inst->d->drops : !n->v ? anywhere_drops : 0) return true;
    if (!n->inst && n->v && library[n->v - 1].changes && library[n->v - 1].b != B_PUSH && library[n->v - 1].b != B_INSERT && library[n->v - 1].b != B_REVERSE && n->n) { Type *t = core(n->kids[0]->t); if ((t->of && heavy(t->of)) || (t->key && heavy(t->key))) return true; }
  }
  for (int i = 0; i < n->n; i++) if (drops(n->kids[i])) return true;
  return drops(n->a) || drops(n->b) || drops(n->c);
}
/* Range checks leave inner loops: for j in a..b, every index of the form j, x + j, x - ... + j is checked once
   before the loop. If all of them stay in range the loop runs without checks, otherwise the checked loop runs. */
static bool sets(Node *n, const char *name) { /* could running n change the variable, or the length of any list? */
  if (!n) return false;
  if (n->k == N_SET && n->a->k == N_NAME && eq(n->a->s, name)) return true;
  if ((n->k == N_FOR || n->k == N_COMP) && eq(n->s, name)) return true;
  if (n->k == N_DESTROY || n->k == N_MATCH) return true;
  if ((n->k == N_CALL && (n->inst || !n->v || library[n->v - 1].changes)) || waits(n)) return true;
  for (int i = 0; i < n->n; i++) if (sets(n->kids[i], name)) return true;
  return sets(n->a, name) || sets(n->b, name) || sets(n->c, name);
}
static bool inner(Node *n) { /* no loops inside */
  if (!n) return true;
  if (n->k == N_FOR || n->k == N_WHILE || n->k == N_COMP) return false;
  for (int i = 0; i < n->n; i++) if (!inner(n->kids[i])) return false;
  return inner(n->a) && inner(n->b) && inner(n->c);
}
static bool fixed(Node *n, Node *body, const char *name) { /* a whole number that stays the same during the loop */
  if (n->k == N_INT) return true;
  if (n->k == N_NAME) return !n->value && real(n->t)->k == T_INT && !eq(n->s, name) && !sets(body, n->s);
  return n->k == N_BIN && strchr("+-*", n->s[0]) && real(n->t)->k == T_INT && fixed(n->a, body, name) && fixed(n->b, body, name);
}
static bool moves(Node *n, Node *body, const char *name) { /* name, or name plus or minus something fixed */
  if (n->k == N_NAME) return eq(n->s, name);
  if (n->k != N_BIN) return false;
  if (eq(n->s, "+")) return (moves(n->a, body, name) && fixed(n->b, body, name)) || (fixed(n->a, body, name) && moves(n->b, body, name));
  return eq(n->s, "-") && moves(n->a, body, name) && fixed(n->b, body, name);
}
static void find_indexes(Node *n, Node *loop, Node ***out, int *count) {
  if (!n) return;
  if (n->k == N_INDEX && n->a->k == N_NAME && core(n->a->t)->k != T_TEXT && !n->a->value && !sets(loop->b, n->a->s) && !eq(n->a->s, loop->s) && moves(n->b, loop->b, loop->s)) ADD(*out, *count, n);
  for (int i = 0; i < n->n; i++) find_indexes(n->kids[i], loop, out, count);
  find_indexes(n->a, loop, out, count);
  find_indexes(n->b, loop, out, count);
  find_indexes(n->c, loop, out, count);
}
static void gen_loop(Node *n) {
  Node **x = 0;
  int count = 0;
  if (n->a->k == N_RANGE && inner(n->b) && !sets(n->b, n->s)) find_indexes(n->b, n, &x, &count);
  Rounds *r = 0;
  Room mine[4];
  int nmine = nrooms;
  memcpy(mine, rooms, sizeof mine);
  if (!count) {
    open_for(n->slot, n->a, n, n->b, &r);
    memcpy(mine, rooms, sizeof mine);
    nrooms = 0;
    bool in = during(n);
    gen_body(n->b, r);
    nranges -= in;
    level--;
    line("}");
    leave(r);
    close_rooms(mine, nmine);
    return;
  }
  char *va = temp(&t_int, gen(n->a->a)), *vb = temp(&t_int, gen(n->a->b));
  char *ok = temp(&t_bool, "1");
  for (int i = 0; i < count; i++) {
    char *l = var(x[i]->a->slot);
    each_is(n->slot, va, &t_int);
    char *lo = temp(&t_int, gen(x[i]->b));
    each_is(n->slot, fmt("(i64)((u64)%s - 1)", vb), &t_int);
    char *hi = temp(&t_int, gen(x[i]->b));
    line("%s = %s && %s && %s >= 0 && %s >= %s && %s < (i64)%s->n;", ok, ok, l, lo, hi, lo, hi, l);
  }
  open_rooms(mine, nmine, va, vb, n);
  nrooms = 0;
  r = open_rounds(n, 0, n->b);
  for (int pass = 0; pass < 2; pass++) {
    line(pass ? "} else {" : "if (%s && %s < %s) {", ok, va, vb);
    level++;
    for (int i = 0; i < count; i++) x[i]->safe = !pass;
    int id = temps++;
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
    level++;
    each_is(n->slot, fmt("at%d", id), &t_int);
    bool in = during(n);
    gen_body(n->b, r);
    nranges -= in;
    level--;
    line("}");
    level--;
  }
  line("}");
  leave(r);
  close_rooms(mine, nmine);
}
static void gen_return(char *v, Type *t, bool fits, Node *at) { /* v leaves the function: what stays behind ends */
  t = real(t);
  if (core(t)->k == T_TEXT) {
    line("%s = rt_keep_copy(mark0, %s);", v, v);
    for (int i = nscopes - 1; i > 0; i--) end_block(scopes[i].objects, true);
    end_function();
  } else {
    if (is_ref(t) && !fits) line("rt_stays(to, %s, %s, %s);", v, block_at(0), lifter(t));
    close_scopes(0);
  }
  line("return %s;", v);
}
static char *held_ref(const char *v) { char *n = next_temp(); line("ref %s = %s;", n, v); return n; }
static void leave_beside(char **texts, int n) { /* the fields are in rv, but the texts: they stand together, where the stack of texts was when this function began */
  Buf t = {0}, g = {0};
  for (int i = 0; i < n; i++) { put(&t, fmt("%s&%s", i ? ", " : "", texts[i])); put(&g, i ? ", 0" : "0"); }
  if (n) line("rt_keep_texts(mark0, (str *[]){%s}, (rt_growing **[]){%s}, %d);", t.p, g.p, n);
  if (!n) close_scopes(0);
  else { for (int i = nscopes - 1; i > 0; i--) end_block(scopes[i].objects, true); end_function(); }
  line(I->d->nulls ? "return rv;" : "return;");
}
static bool gives_null(Def *d) { if (!d->nulls) { d->nulls = true; if (d->direct) dirty = true; } return true; }
static bool passes(Node *n) { /* return n; can the struct go to the place of the caller? */
  Def *s = answer_of(I);
  Node *v = without_some(n), *c = call_of(n);
  if (!s) return false;
  if (v->k == N_NULL) return gives_null(I->d);
  if (v->value || core(v->t)->k != T_STRUCT || core(v->t)->def != s) return false;
  if (c) { if (c->goes || (c->carried != &giving && holding_later(c->carried))) return false; goes_with(c->inst->d, I->d); goes_with(I->d, c->inst->d); return true; }
  if (v->k == N_BUILD && !v->a && !v->field) return true;
  if (!alone_there(v) || !stands_beside(v->slot) || holding(&giving)) return false;
  return gives_null(I->d);
}
static bool gen_beside(Node *n) { /* return n; false: this function gives an object */
  if (!is_ref(I->rt) || !I->pt) return false;
  if (!passes(n)) { needs_object(I->d); return false; }
  if (!direct(I)) { if (call_of(n)) call_of(n)->onward = true; return false; }
  Def *s = answer_of(I);
  Node *v = without_some(n);
  char **texts = 0;
  int ntexts = 0;
  if (v->k == N_NULL) { close_scopes(0); line("return 0;"); return true; }
  if (call_of(v)) {
    if (holding(&giving)) v->into = "to"; /* the loop keeps nothing of it */
    char *got = gen_inst_(v, "rv");
    if (call_of(v)->inst->d->nulls) {
      line("if (!%s) {", got);
      level++;
      close_scopes(0);
      line("return 0;");
      level--;
      line("}");
    }
    for (int i = 0; i < s->nfields; i++) if (core(s->fields[i].t)->k == T_TEXT) ADD(texts, ntexts, fmt("rv->f_%s", s->fields[i].name));
    leave_beside(texts, ntexts);
    return true;
  }
  bool build = v->k == N_BUILD;
  char **held_ = need(sizeof *held_ * (size_t)(s->nfields + 1)), *from = build ? 0 : var(v->slot);
  if (!build) {
    line("if (!%s) {", from);
    level++;
    close_scopes(0);
    line("return 0;");
    level--;
    line("}");
  }
  for (int k = 0; k < (build ? v->n : s->nfields); k++) {
    int j = k;
    if (build) for (j = 0; !eq(s->fields[j].name, v->names[k]); ) j++;
    Type *t = s->fields[j].t;
    if (core(t)->k == T_TEXT) { held_[j] = temp(t, build ? as(v->kids[k], t) : fmt("%s->f_%s", from, s->fields[j].name)); continue; }
    if (!build && is_ref(t)) { held_[j] = held_ref(fmt("rt_store(to, rt_load(%s->f_%s), %s)", from, s->fields[j].name, lifter(t))); continue; }
    char *x = temp(t, build ? gen_into(v->kids[k], t, "to") : fmt("%s->f_%s", from, s->fields[j].name));
    held_[j] = is_ref(t) ? held_ref(stored(x, t, "to", v->kids[k]->fits, v->kids[k])) : x;
  }
  for (int j = 0; j < s->nfields; j++) {
    line(held_[j] ? "rv->f_%s = %s;" : "rv->f_%s = (__typeof__(rv->f_%s)){0};", s->fields[j].name, held_[j] ? held_[j] : s->fields[j].name);
    if (held_[j] && core(s->fields[j].t)->k == T_TEXT) ADD(texts, ntexts, fmt("rv->f_%s", s->fields[j].name));
  }
  leave_beside(texts, ntexts);
  return true;
}
static void gen_match(Node *n) {
  Type *t = real(n->a->t), *c = core(t);
  char *v = temp(t, gen(n->a)), *in = boxed(t) ? fmt("%s.v", v) : v;
  int open = 0;
  bool data = c->k == T_ENUM && c->def->data, nulls = false;
  char *of_it = in_place(c) ? fmt("%s.", in) : fmt("%s->", v);
  for (int i = 0; i < n->n; i++) for (int j = 0; j < n->kids[i]->n; j++) nulls |= n->kids[i]->kids[j]->k == N_NULL;
  if (is_ref(t) && !nulls) line("rt_some(%s, %s);", v, where_null(n->a));
  int bits = data && !in_place(c) ? word_bits(c) : 0;
  char *which = !bits ? 0 : temp(&t_int, fmt("%sIS_WORD(%s) ? WORD_CASE(%s, %d) : %s->tag", nulls ? fmt("!%s ? -1 : ", v) : "", v, v, bits, v));
  char *there = !nulls ? "" : boxed(t) ? fmt("%s.some && ", v) : c->k == T_TEXT ? fmt("%s.p && ", v) : fmt("%s && ", v);
  bool own = branches_own(n);
  for (int i = 0; i < n->n; i++) {
    Node *arm = n->kids[i];
    Buf b = {0};
    for (int j = 0; j < arm->n; j++) {
      Node *p = arm->kids[j];
      put(&b, j ? " || " : "");
      if (p->k == N_NULL) put(&b, is_null(v, t));
      else if (p->k == N_CASE && !p->value) {
        if (which) put(&b, fmt("(%s == %d)", which, (int)(p->field - c->def->fields)));
        else put(&b, data ? fmt("(%s%stag == %d)", there, of_it, (int)(p->field - c->def->fields)) : fmt("(%s%s == %s)", there, in, gen(p->field->where)));
      } else {
        char *k = p->value ? as(p->value, c) : gen(p);
        put(&b, c->k == T_TEXT ? fmt("(%srt_eq(%s, %s))", there, v, k) : fmt("(%s%s == %s)", there, in, k));
      }
    }
    bool last = i == n->n - 1; /* check proved that nothing else is left */
    if (last) line("{"); else line("if (%s) {", b.p);
    level++;
    Node *p = arm->n == 1 && arm->kids[0]->k == N_CASE ? arm->kids[0] : 0;
    if (p && p->v) for (int j = 0; j < p->n; j++) {
      if (eq(p->names[j], "_")) continue;
      Type *of = p->field->sub[j].t;
      char *from = fmt("%su.c%d.f_%s", of_it, (int)(p->field - c->def->fields), p->field->sub[j].name);
      if (which && word_case(p->field)) {
        char *w = from_word(c, (int)(p->field - c->def->fields), v);
        each_is(p->kids[j]->slot, always_fits(of) ? w : fmt("(IS_WORD(%s) ? %s : %s)", v, w, from), of);
        continue;
      }
      each_is(p->kids[j]->slot, load_in(from, of), of);
    }
    if (own) open_branch();
    gen_block(arm->b);
    if (own) close_branch(arm->b);
    level--;
    if (last) line("}"); else { line("} else {"); level++; open++; }
  }
  while (open--) { level--; line("}"); }
}
static void gen_set(Node *n) {
  Node *o = n->a;
  if (o->k == N_NAME) {
    Slot *s = o->slot;
    if (stands_beside(s) && call_of(n->b)) { /* what a function turned out to be may have changed in this pass */
      if (s->onward) goes_with(call_of(n->b)->inst->d, I->d);
      char *v = gen_inst_(call_of(n->b), fmt("&at%s", var(s)));
      bool here = direct(call_of(n->b)->inst), nulls = call_of(n->b)->inst->d->nulls;
      line(here && nulls ? "%s = %s ? &at%s : 0;" : "%s = %s;", var(s), v, var(s));
      return;
    }
    if (s->lone) {
      n->b->lone = s == giver ? lone_of(s) : kept_list(lone_of(s));
      line("%s = %s;", var(s), gen(n->b));
      return;
    }
    Node *m = is_ref(s->type) && is_ref(n->b->t) ? maker(n->b) : 0;
    if (m && m->goes) {
      int id = temps++;
      line("rt_obj *at%d = %s ? rt_home(%s) : %s;", id, var(m->goes->slot), var(m->goes->slot), block_at(n->level));
      m->into = fmt("at%d", id);
    }
    Node *cut = s->asks && let_out(n->b) ? without_some(n->b) : 0;
    if (cut) cut->lets = !s->changes && s->sure && s->sink == s->sure && n->level == s->home && sure_to_come(n, s->sure) ? 2 : 1;
    char *v = grows(n) ? gen_text(n->b, s) : n->t ? convert(as(n->b, n->t), n->t, s->type, n->b) : as(n->b, s->type);
    if (s->asks) {
      bool out = n->level > s->home;
      v = temp(s->type, v);
      if (out) { replaces = true; dropping(); line("if (%s == 2) rt_release(%s, %s);", left_of(s), var(s), stays(s->type, 0)); }
      if (cut && out) replaces = true, line("if (%s) rt_outlive(%s, %s);", cut->left, v, block_at(s->home));
      line("%s = %s;", left_of(s), cut ? fmt("%s%s", cut->left, out ? " * 2" : "") : new_there(n->b) ? "1" : "0");
    }
    if (n->copies) v = temp(s->type, fmt("rt_load(%s(%s, %s))", helper(H_OWN, s->type, 0), made_in(n->copy), v));
    if (n->parts) {
      v = temp(s->type, v);
      if (n->level >= s->loop && holding(s)) line("rt_renew_part(%s, %s, own%d, &mine%d, %s, %s, %s);", block_at(n->stands_at), hold_at(s, n->stands_at), scopes[loop_scopes[s->loop]].objects, s->id, var(s), v, lifter(s->type));
      else { if (s->again) { s->mine = true; line("mine%d = 0;", s->id); } line("rt_part_lasts(%s, %s, %s);", block_at(n->stands_at), v, lifter(s->type)); }
    } else if (n->level >= s->loop && holding(s)) {
      v = temp(s->type, v);
      line("rt_renew(%s, %s, &mine%d, %s, %s);", block_at(s->need), hold_of(s), s->id, var(s), v);
    } else if (s->again) { s->mine = true; line("mine%d = 0;", s->id); }
    if (n->filters) {
      v = temp(s->type, v);
      line("rt_moves(%s, %s);", v, var(s));
      if (!holding(s)) { replaces = true; dropping(); line("rt_leave(%s, %s);", var(s), stays(s->type, 0)); } /* what was not taken ends with the old list. something in it may be known elsewhere */
    }
    line("%s = %s;", var(s), v);
    if (fixed_list(o)) for (int i = 0; i < n->b->n; i++) line("few%s[%d] = ((%s *)%s->p)[%d];", var(s), i, stype(real(s->type)->of), var(s), i);
    return;
  }
  Type *t = o->k == N_FIELD ? o->field->t : real(o->a->t)->of; /* as it is kept there */
  if (n->swaps) { /* the line before has read what stands here */
    char *l = object(o->a), *i = gen(o->b), *v = as(n->b, t);
    line("((%s *)%s->p)[%s] = %s;", stype(t), l, i, is_ref(t) ? fmt("rt_ref(%s)", v) : v);
    return;
  }
  Node *m = is_ref(t) && is_ref(n->b->t) ? maker(n->b) : 0;
  if (m && m->goes) made_for(n->b, temp(o->a->t, object(o->a)));
  char *v = as(n->b, t);
  if (!simple(n->b)) v = temp(t, v);
  char *owner, *to;
  if (o->k == N_FIELD) { owner = object(o->a); to = field_in(owner, o->a, o->field); }
  else {
    char *i = calls(o->b) ? index_of(o->b) : 0;
    owner = o->safe ? gen(o->a) : object(o->a);
    if (!i) i = gen(o->b);
    if (!o->safe) line("rt_at(%s, %s, %s);", owner, i, where(o));
    to = fmt("((%s *)%s->p)[%s]", stype(t), owner, i);
  }
  Field *f = is_ref(t) && !late ? kept_in(o) : 0;
  if (n->filters) line("rt_moves(%s, rt_%s(%s));", v, mortal(t) ? "load" : "get", to);
  if (f ? !(f->leaks & 5) : is_ref(t) && o->k == N_INDEX && lets_go(o->a)) {
    v = stored(v, t, owner, n->fits, n);
    replaces = true;
    dropping();
    line("{ ref *p = &%s, old = *p; *p = %s; %s, old, %s); }", to, v, f ? fmt("rt_drop(%s", owner) : drop_from(owner, o->a), stays(t, f ? f->leaks & 2 : 0));
  } else replace(to, t, owner, v, n->fits, n, 0);
}
/* what is in a list or a Map stays when a variable may still have it: only a struct knows that of each of its fields */
static int parts_out(Node *o) { Type *t = core(o->t); return late || ((t->k == T_LIST || t->k == T_MAP || t->k == T_SET) && !lets_go(o)) ? 2 : 0; }
static void gen_destroy(Node *n) {
  Node *o = n->a;
  Type *t = real(o->t);
  int out = parts_out(o);
  if (o->k == N_NAME) {
    if (is_ref(t)) { ending(); ends_type(t); line("rt_destroy(%s, %s);", var(o->slot), stays(t, out)); line("%s = 0;", var(o->slot)); }
    return;
  }
  char *p = place(o);
  if (o->k == N_FIELD) t = real(o->field->t);
  if (is_ref(t)) { ending(); ends_type(t); line("rt_destroy_in(&%s, %s);", p, stays(t, out)); }
  else if (core(t)->k == T_TEXT) { dropping(); line("{ str *p = &%s, s = *p; *p = (str){0}; rt_drop_text(s); }", p); }
  else line("%s = %s;", p, empty(t));
}
/* if(items[a]<items[b]){least=a;}: which of two elements is smaller cannot be foreseen. the processor computes both and picks one */
static bool from_list(Node *n) {
  n = without_some(n);
  return n->k == N_FIELD ? from_list(n->a) : n->k == N_INDEX && real(n->a->t)->k == T_LIST && !calls(n);
}
static bool by_chance(Node *n) {
  if (n->k != N_BIN || n->value) return false;
  if (eq(n->s, "&&") || eq(n->s, "||")) return by_chance(n->a) || by_chance(n->b);
  int k = real(n->a->t)->k;
  return (n->s[0] == '<' || n->s[0] == '>') && (k == T_INT || k == T_FLOAT) && from_list(n->a) && from_list(n->b);
}
static bool of_numbers(Node *n) {
  if (n->value) return false;
  if (n->k == N_BIN) return strchr("+-", n->s[0]) && !n->s[1] && of_numbers(n->a) && of_numbers(n->b);
  return (n->k == N_NAME || n->k == N_INT) && real(n->t)->k == T_INT;
}
static bool picks(Node *n) { /* it only gives one or two variables another number */
  if (n->k != N_BLOCK || !n->n || n->n > 2) return false;
  for (int i = 0; i < n->n; i++) { Node *x = n->kids[i]; if (x->k != N_SET || x->a->k != N_NAME || !x->a->slot || real(x->a->t)->k != T_INT || !of_numbers(x->b)) return false; }
  return true;
}
static void gen_statement(Node *n) {
  switch (n->k) {
  case N_BLOCK: gen_block(n); break;
  case N_EXPR:
    if (n->a->k == N_SPAWN) gen_spawn(n->a, true);
    else if (call_of(n->a)) gen_inst_(call_of(n->a), spot_for(call_of(n->a)));
    else gen(n->a);
    break;
  case N_SET: gen_set(n); break;
  case N_DESTROY: gen_destroy(n); break;
  case N_IF: {
    line(by_chance(n->a) && picks(n->b) && (!n->c || picks(n->c)) ? "if (__builtin_unpredictable(%s)) {" : "if (%s) {", gen(n->a));
    bool own = branches_own(n);
    level++;
    if (own) open_branch();
    gen_block(n->b);
    if (own) close_branch(n->b);
    level--;
    if (n->c) {
      line("} else {");
      level++;
      if (own) open_branch();
      gen_statement(n->c);
      if (own) close_branch(n->c);
      level--;
    }
    line("}");
    break;
  }
  case N_MATCH: gen_match(n); break;
  case N_WHILE: {
    Rounds *r = open_rounds(n, n->a, n->b);
    line("for (;;) {");
    level++;
    if (!(n->a->k == N_BOOL && n->a->v)) line("if (!%s) break;", gen(n->a));
    gen_body(n->b, r);
    level--;
    line("}");
    leave(r);
    break;
  }
  case N_FOR: gen_loop(n); break;
  case N_BREAK: line("break;"); break;
  case N_CONTINUE: line("goto next%d;", round_end); break;
  case N_RETURN: {
    Type *t = real(I->rt);
    if (!n->a) { close_scopes(0); line("return;"); break; }
    if (n->a && I->pt && fills(I)) {
      if (!alone_there(n->a)) {
        n->a->lone = "rv";
        line("(void)%s;", gen(n->a));
      }
      if (I->d->hands && !I->d->others) line("rt_left = 1;");
      close_scopes(0);
      line("return rv;");
      break;
    }
    if (gen_beside(n->a)) break;
    char *v = temp(t, as(n->a, t));
    if (is_ref(t)) hand_over(v, t, n->level);
    if (I->d->hands && !I->d->others) line("rt_left = %s;", n->over ? n->over->left : n->asks ? left_of(n->asks) : "1");
    gen_return(v, t, n->fits, n->a);
    break;
  }
  default: fail(F, n->at, "not a statement");
  }
}
static void gen_block(Node *n) {
  bool on = !depth_now && nrunning < 128;
  if (on) running[nrunning++].block = n;
  for (int i = 0; i < n->n; i++) {
    if (on) running[nrunning - 1].at = i;
    find_rooms(n, i);
    gen_statement(n->kids[i]);
  }
  if (on) nrunning--;
}

/* ---------- whole functions ---------- */
static void fields_in_c(Buf *b, Field *f, int n) { for (int i = 0; i < n; i++) put(b, fmt("  %s f_%s;\n", stype(f[i].t), f[i].name)); }
static void cases_in_c(Buf *b, Def *d) {
  put(b, "  i64 tag;\n  union {\n");
  for (int j = 0; j < d->nfields; j++) if (d->fields[j].nsub) {
    put(b, "  struct {\n");
    fields_in_c(b, d->fields[j].sub, d->fields[j].nsub);
    put(b, fmt("  } c%d;\n", j));
  }
  put(b, "  } u;\n");
}
static Buf flats; /* C: they stand in others, so they come first */
static void flat_type(Def *d, bool *there);
static void flat_fields(Field *f, int n, bool *there) { for (int i = 0; i < n; i++) if (in_place(core(f[i].t))) flat_type(core(f[i].t)->def, there); }
static void flat_type(Def *d, bool *there) {
  if (there[d->id]) return;
  there[d->id] = true;
  if (d->k == D_STRUCT) flat_fields(d->fields, d->nfields, there);
  for (int i = 0; i < d->nfields; i++) flat_fields(d->fields[i].sub, d->fields[i].nsub, there);
  put(&flats, fmt("%s {\n", struct_name(d)));
  if (d->k == D_STRUCT) fields_in_c(&flats, d->fields, d->nfields);
  else cases_in_c(&flats, d);
  put(&flats, fmt("};\n%s { %s v; _Bool some; };\n", flat_or_null(d), struct_name(d)));
}
static void gen_types(void) { /* when everything else is known */
  bool *there = need((size_t)ndefs + 1);
  flats = (Buf){0};
  for (int i = 0; i < ndefs; i++) if (defs[i]->flat) flat_type(defs[i], there);
  for (int i = 0; i < ndefs; i++) {
    Def *d = defs[i];
    if (d->flat) continue;
    if (d->k == D_STRUCT) {
      put(&types, fmt("%s {\n  rt_obj h;\n", struct_name(d)));
      fields_in_c(&types, d->fields, d->nfields);
      put(&types, "};\n");
    } else if (d->k == D_ENUM && d->data) {
      put(&types, fmt("%s {\n  rt_obj h;\n", struct_name(d)));
      cases_in_c(&types, d);
      put(&types, "};\n");
    }
  }
  for (int i = 0; i < nmaps; i++) {
    Type *t = maps[i];
    if (t->k == T_MAP) {
      char *k = stype(t->key);
      bool wide = !strcmp(k, "i64") || !strcmp(k, "str") || !strcmp(k, "double"); /* a small value next to the hash: 16 bytes and not 24 */
      put(&types, wide ? fmt("struct M%d { u32 h; %s v; %s k; };\n", i, stype(t->of), k) : fmt("struct M%d { u32 h; %s k; %s v; };\n", i, k, stype(t->of)));
    }
    else put(&types, fmt("struct M%d { u32 h; %s k; };\n", i, stype(t->of)));
  }
}
static void begin(void) { /* one round of checking */
  vars = 0;
  slots = 0;
  nvars = nslots = loops = broken_n = nfilled = 0;
  in_raw = false;
  broken = 0;
  unsure = false;
  doubt = 0;
  nopens = 0;
  joined = false;
  here = 0;
}
static void begin_code(Buf *body, Node *code) {
  temps = nscopes = scope_ids = depth_now = in_comp = nranges = 0;
  owns = 0;
  holds = 0;
  nowns = nholds = 0;
  for (int i = 0; i < 2; i++) { ADD(owns, nowns, false); ADD(holds, nholds, (Holds){0}); }
  O = body;
  level = 1;
  scope_ids = 1;
  scopes[nscopes++] = (Scope){1, 0, 0};
  careful = I->d->ends;
  nsteady = nbranches = nrunning = 0;
  keeps_text = makes(code);
  find_fixed(code);
  find_lists(code);
  for (int i = 0; i < nslots; i++) slots[i]->beside = slots[i]->not_beside = slots[i]->open = slots[i]->onward = false;
  find_beside(code);
}
static void finish(const char *head, Buf *body) {
  put(&bodies, head);
  put(&bodies, " {\n");
  for (int i = 0; i < nslots; i++) {
    if (!slots[i]->param) put(&bodies, fmt("  %s %s = {0};\n", ctype(slots[i]->type), var(slots[i])));
    if (slots[i]->lone) put(&bodies, fmt("  rt_list *%s = %s;\n", lone_of(slots[i]), slots[i] == giver ? "rv" : "0"));
    if (stands_beside(slots[i])) put(&bodies, fmt("  %s at%s;\n", struct_name(real(slots[i]->type)->def), var(slots[i])));
    if (slots[i]->grows) put(&bodies, fmt("  rt_growing *grow%s = 0;\n", var(slots[i])));
    if (slots[i]->mine) put(&bodies, fmt("  _Bool mine%d = 0;\n", slots[i]->id));
    if (slots[i]->fixed && !slots[i]->not_fixed) put(&bodies, fmt("  %s few%s[%d];\n", stype(real(slots[i]->type)->of), var(slots[i]), slots[i]->fixed->b->n));
  }
  for (int i = 0; i < nkept; i++) put(&bodies, fmt("  rt_list *kept%d = 0;\n", i));
  for (int i = 0; i < nplaces; i++) put(&bodies, fmt("  %s;\n", places[i]));
  nplaces = 0;
  for (int i = 0; i < nslots; i++) if (slots[i]->asks) put(&bodies, fmt("  char %s = 0;\n", left_of(slots[i])));
  for (int i = 0; i < nlefts; i++) put(&bodies, fmt("  char %s = 0;\n", lefts[i]));
  nlefts = 0;
  for (int i = 0; i < nsteady; i++) put(&bodies, fmt("  %s is%d_%s = %s ? rt_get(%s->f_%s) : 0;\n", ctype(steady[i].t), i, steady[i].f->name, steady[i].from, steady[i].from, steady[i].f->name));
  if (owns[1]) put(&bodies, "  rt_obj *own1 = rt_block();\n");
  put(&bodies, "  char *mark0 = rt_top;\n  (void)mark0;\n");
  for (char *l = body->p, *e; l && *l; l = e) { /* drop the lines of blocks that own nothing */
    e = strchr(l, '\n');
    *e++ = 0;
    if (*l >= 3 && *l <= 5) {
      int what = *l, id = (int)strtol(l + 1, 0, 10);
      for (int i = 0; i < 32; i++) if (holds[id].bits >> i & 1) put(&bodies, fmt(what == 3 ? "  rt_obj *hold%d_%d = rt_hold(%s);\n" : what == 4 ? "  rt_block_end(hold%d_%d);\n" : "  rt_next_round(hold%d_%d);\n", id, i, holds[id].keep[i]));
      continue;
    }
    if (*l == 1) { int id = (int)strtol(l + 1, &l, 10); l++; if (!owns[id]) continue; }
    put(&bodies, l);
    put(&bodies, "\n");
  }
  put(&bodies, "}\n");
}
static void compile_choice(Inst *in);
static void compile_function(Inst *in) {
  if (in->chooses) { compile_choice(in); return; }
  Def *d = in->d;
  Buf body = {0}, head = {0};
  F = d->f;
  I = in;
  env = in->env;
  written = d->outer;
  home = d->outer ? core(in->pt[0])->def : 0;
  lib_file = in->f;
  lib_at = in->at;
  epoch++;
  soft = first = wider = 0;
  lifted = 0;
  nlifted = 0;
  nsoft = nfirst = nwider = 0;
  bool done = false;
  for (int round = 0; round < 50; round++) {
    again = false;
    begin();
    for (int i = 0; i < d->nfields; i++) add_var(d->fields[i].name, slot_for(d->fields[i].name, wide(in->pt[i]), 0));
    for (int i = 0; i <= d->nfields; i++) {
      Node **w = i < d->nfields ? &d->fields[i].where : &d->where;
      if (!*w) continue;
      int keep_vars = nvars;
      if (i < d->nfields) add_var("it", vars[i].slot);
      value(w);
      only(*w, &t_bool);
      nvars = keep_vars;
    }
    check_block(d->body);
    done = ends(d->body);
    learn();
    if (again) continue;
    nopens = 0;
    no_doubt();
    if (!done && real(in->rt)->k != T_NONE) { /* its end can be reached: null goes along */
      Node *back = node(0, N_RETURN, d->at);
      back->a = null_along(d, d->at);
      ADD(d->body->kids, d->body->n, back);
      continue;
    }
    break;
  }
  Node **all = 0;
  int count = 0;
  for (int i = 0; i <= d->nfields; i++) { Node *w = i < d->nfields ? d->fields[i].where : d->where; if (w) ADD(all, count, w); }
  ADD(all, count, d->body);
  find_lifetimes(all, count);
  begin_code(&body, d->body);
  bool gives = is_ref(in->rt), says = told(in);
  char *rv = fills(in) ? ", rt_list *rv" : direct(in) ? fmt(", %s *restrict rv", struct_name(answer_of(in))) : "";
  put(&head, fmt("static %s f%d_%s(%s%s", direct(in) && !d->nulls ? "void" : ctype(in->rt), in->id, d->name, gives ? fmt(says || d->nfields ? "rt_obj *to%s, " : "rt_obj *to%s", rv) : "", says ? d->nfields ? "const char *at, " : "const char *at" : d->nfields || gives ? "" : "void"));
  for (int i = 0; i < d->nfields; i++) {
    Slot *s = 0;
    for (int j = 0; j < nslots && !s; j++) if (eq(slots[j]->name, d->fields[i].name)) s = slots[j];
    bool as_is = eq(ctype(s->type), ctype(in->pt[i]));
    s->param = as_is;
    put(&head, fmt("%s%s %s", i ? ", " : "", ctype(in->pt[i]), as_is ? var(s) : fmt("p%d", i)));
    if (!as_is) line("%s = %s;", var(s), convert(fmt("p%d", i), wide(in->pt[i]), s->type, d->body));
  }
  put(&head, ")");
  for (int i = 0; i <= d->nfields; i++) {
    Node *w = i < d->nfields ? d->fields[i].where : d->where;
    if (w && d->limits) line("if (!%s) { if (at != rt_asks) rt_stop(at, \"a where of %s is false\"); rt_refused = 1; }", gen(w), d->name);
    else if (w) line("if (!%s) rt_stop(at, \"a where of %s is false\");", gen(w), d->name);
  }
  gen_block(d->body);
  if (!done) { own_line(1, "rt_block_end(own1);"); if (keeps_text) line("rt_top = mark0;"); }
  put(&protos, head.p);
  put(&protos, ";\n");
  in->head = head.p;
  finish(head.p, &body);
}
static void compile_choice(Inst *in) { /* the function of the copy that the object is */
  Def *d = in->d, **all = 0;
  Buf body = {0}, head = {0};
  int count = 0;
  F = in->f;
  I = in;
  env = 0;
  written = home = 0;
  lib_file = 0;
  epoch++;
  soft = first = wider = 0;
  lifted = 0;
  nlifted = 0;
  nsoft = nfirst = nwider = 0;
  begin();
  all_kept(core(in->pt[0])->def, &all, &count);
  Node **call = need(sizeof *call * (size_t)(count + 1));
  for (int i = 0; i < count; i++) {
    Def *m = member_of(all[i], d->name);
    if (!m || m->k != D_FUNCTION) fail(F, in->at, "%s has no function %s, and a %s is kept as %s", all[i]->name, d->name, all[i]->name, tname(in->pt[0]));
    call[i] = node(0, N_CALL, in->at);
    call[i]->s = d->name;
    for (int j = 0; j < d->nfields; j++) {
      Node *k = node(0, N_KNOWN, in->at);
      k->t = j ? in->pt[j] : &all[i]->type;
      k->s = fmt(j ? "p%d" : "((%s *)p0)", j);
      if (!j) k->s = fmt("((%s *)p0)", struct_name(all[i]));
      ADD(call[i]->kids, call[i]->n, k);
    }
    Type *t = real(call[i]->t = call_this(call[i], m, false)), *r = real(in->rt);
    if (m != d) { same_lifetimes(d, m); for (int j = 0; j < d->nfields; j++) { Given g = {m, d, j, j, 0, F, 0, true}; ADD(givens, ngivens, g); } }
    if ((t->k == T_NONE) != (r->k == T_NONE)) fail(F, in->at, "%s gives %s in %s but %s in %s", d->name, tname(t), all[i]->name, tname(r), tname(in->pt[0]));
    if (t->k == T_NONE) continue;
    if (keep(call[i], &in->rt, fmt("%s of %s", d->name, all[i]->name))) { d->null = true; dirty = true; }
  }
  begin_code(&body, 0);
  put(&head, fmt("static %s f%d_%s(%sconst char *at", ctype(in->rt), in->id, d->name, is_ref(in->rt) ? "rt_obj *to, " : ""));
  for (int j = 0; j < d->nfields; j++) put(&head, fmt(", %s p%d", ctype(in->pt[j]), j));
  put(&head, ")");
  F = &library_file;
  line("rt_some(p0, at);");
  if (count > 1) line("switch (((rt_obj *)p0)->type) {");
  for (int i = count - 1; i >= 0; i--) {
    if (count > 1) line(i ? "case W%d: {" : "default: {", walked(&all[i]->type));
    call[i]->into = "to";
    char *v = gen_inst(call[i]);
    line(real(in->rt)->k == T_NONE ? "return;" : "return %s;", real(in->rt)->k == T_NONE ? "" : convert(v, call[i]->t, in->rt, call[i]));
    if (count > 1) line("}");
  }
  if (count > 1) line("}");
  if (!count) line("rt_stop(at, \"used null\");");
  put(&protos, head.p);
  put(&protos, ";\n");
  finish(head.p, &body);
}
static int first_at(Node *n, int at) {
  if (!n) return at;
  if (n->at < at) at = n->at;
  for (int i = 0; i < n->n; i++) at = first_at(n->kids[i], at);
  return first_at(n->c, first_at(n->b, first_at(n->a, at)));
}
static char *source_of(File *f, Node *n) { /* a part of a condition, as it is written: up to the next && */
  int from = first_at(n, n->at), to = from, level_ = 0;
  for (char q = 0; f->text[to]; to++) {
    char c = f->text[to];
    if (q) { if (c == '\\') to++; else if (c == q) q = 0; continue; }
    if (c == '"' || c == '\'') q = c;
    if (strchr("([{", c)) level_++;
    if (strchr(")]}", c) && level_-- == 0) break;
    if (!level_ && (c == ';' || (c == '&' && f->text[to + 1] == '&'))) break;
  }
  while (to > from && f->text[to - 1] == ' ') to--;
  return slice(f->text, from, to);
}
static void gen_tested(Node *n, char *ok, bool part) { /* when it is false, say what was found */
  if (n->k == N_BIN && eq(n->s, "&&")) {
    gen_tested(n->a, ok, true);
    line("if (%s) {", ok);
    level++;
    gen_tested(n->b, ok, true);
    level--;
    line("}");
    return;
  }
  bool two = n->k == N_BIN && strchr("=!<>", n->s[0]);
  Node was = *n, **side[2] = {&n->a, &n->b};
  for (int i = 0; two && i < 2; i++) if ((*side[i])->k != N_NULL) {
    Node *k = node(0, N_KNOWN, (*side[i])->at);
    k->t = (*side[i])->t;
    k->s = temp(k->t, gen(*side[i]));
    *side[i] = k;
  }
  line("%s = %s;", ok, gen(n));
  line("if (!%s) {", ok);
  level++;
  char *from = next_temp(), *place = fmt("FAIL %s:%d", F->path, line_of(F, n->at));
  line("char *%s = rt_top;", from);
  line("%s;", put_word(place));
  if (two) for (int i = 0; i < 2; i++) {
    char *one = next_temp();
    line("%s;", put_word(i ? fmt(" %s ", n->s) : ": "));
    line("char *%s = rt_top;", one);
    line("%s;", show((*side[i])->t, (*side[i])->s));
    line("sb_cut(%s, 300);", one);
    if (i) line("%s;", put_word(" is false"));
  } else if (part) {
    char *s = source_of(F, n);
    line("%s;", put_word(": "));
    line("sb_put((%s).p, %d);", literal(s, (int64_t)strlen(s)), (int)strlen(s));
    line("%s;", put_word(" is false"));
  }
  line("rt_forget_pairs();");
  line("rt_print(sb_end(%s));", from);
  line("rt_top = %s;", from);
  level--;
  line("}");
  *n = was;
}
static void compile_test(Def *d, Node *t, int id) {
  static Def test = {.name = "a test"};
  static Inst none = {.d = &test, .rt = &t_none};
  Buf body = {0};
  F = d->f;
  I = &none;
  env = 0;
  written = home = d->outer;
  epoch++;
  soft = first = wider = 0;
  lifted = 0;
  nlifted = 0;
  nsoft = nfirst = nwider = 0;
  Node **last = &t->a;
  if (t->b) {
    if (!t->b->n || t->b->kids[t->b->n - 1]->k != N_EXPR) fail(F, t->at, "the last line of a test is a bool");
    asked = t->b->kids[t->b->n - 1];
    last = &asked->a;
  }
  for (int round = 0; round < 50; round++) {
    again = false;
    begin();
    if (t->b) check_lines(t->b, t->b->n);
    learn();
    if (again) continue;
    nopens = 0;
    no_doubt();
    if (!t->b) { value(last); only(*last, &t_bool); }
    if (!again) break;
  }
  Node **all = 0;
  int count = 0;
  if (t->b) for (int i = 0; i < t->b->n - 1; i++) ADD(all, count, t->b->kids[i]);
  ADD(all, count, *last);
  find_lifetimes(all, count);
  begin_code(&body, t);
  if (t->b) for (int i = 0; i < t->b->n - 1; i++) gen_statement(t->b->kids[i]);
  char *v = next_temp();
  line("_Bool %s;", v);
  gen_tested(*last, v, false);
  own_line(1, "rt_block_end(own1);");
  line("rt_top = mark0;");
  line("return %s;", v);
  char *head = fmt("__attribute__((noinline)) static _Bool test%d(void)", id);
  put(&protos, fmt("%s;\n", head));
  finish(head, &body);
}
static void compile_thunk(Thunk t) {
  static Def dummy = {.name = "a function value"};
  static Inst none = {.d = &dummy};
  Buf body = {0}, head = {0};
  F = t.f;
  written = home = 0;
  none.rt = t.to->of;
  I = &none;
  env = 0;
  epoch++;
  begin();
  Node *c = imagined_call(t.from, t.to, t.at);
  begin_code(&body, c);
  bool gives = !t.c && is_ref(t.to->of);
  put(&head, fmt("static %s fn%d(%s", t.c ? stype(t.to->of) : ctype(t.to->of), t.id, gives ? t.to->nin ? "rt_obj *to, " : "rt_obj *to" : ""));
  for (int i = 0; i < t.to->nin; i++) { c->kids[i]->s = fmt("a%d", i); put(&head, fmt("%s%s a%d", i ? ", " : "", t.c ? stype(t.to->in[i]) : ctype(t.to->in[i]), i)); }
  put(&head, t.to->nin || gives ? ")" : "void)");
  if (F->lib) line("const char *at = \"program\";");
  c->into = gives ? "to" : 0;
  char *v = as(c, t.to->of);
  if (real(t.to->of)->k != T_NONE) line("return %s;", v);
  finish(head.p, &body);
}

/* ---------- the whole program ---------- */
/* Everything is compiled, and once more when a later function told something about an earlier one: that a field can be null,
   that a function gives a copy, or that calling it can end an object. Nothing is ever taken back, so this comes to an end. */
typedef struct { char *code, *numbers; bool entry, foreign, tasks, stops, shares, ends, drops, words; int tests; int *cases, ncases; } Program; /* cases: the tags for CASES in the runtime */
static bool settled(Type *t) {
  t = real(t);
  for (int i = 0; i < t->nin; i++) if (!settled(t->in[i])) return false;
  return t->k != T_OPEN && (!t->of || settled(t->of)) && (!t->key || settled(t->key));
}
static bool is_recipe(Type *t) { /* it asks its copies for functions: nothing can be done with it alone */
  t = core(t);
  return t->k == T_STRUCT ? needs_more(t->def) : (t->of && is_recipe(t->of)) || (t->key && is_recipe(t->key));
}
static void compile_met(void) { /* the function has a mistake. it may only be there because the functions it calls were not looked at yet */
  if (doubt) complain(doubt_f, doubt_at, doubt); /* it would be lost, and the program would be taken */
  unsure = false;
  doubt = 0;
  for (int i = 0; i < nmet; i++) {
    bool known = met[i]->d->body != 0 || met[i]->chooses;
    for (int j = 0; j < met[i]->d->nfields; j++) known &= settled(met[i]->pt[j]);
    if (known) registered(met[i]);
  }
  nmet = 0;
}
static Inst *root(Def *d, Def *of) { /* a function as it is written, or as the copy `of` has it */
  F = d->f;
  written = d->outer;
  home = of ? of : d->outer;
  Type **pt = need(sizeof *pt * (size_t)(d->nfields + 1));
  for (int i = 0; i < d->nfields; i++) pt[i] = d->outer && !i ? &(of ? of : d->outer)->type : parameter(d, of ? of : d->outer, i);
  for (int i = 0; i < d->nfields; i++) if (is_recipe(pt[i])) return 0;
  return registered(instance(d, pt, 0, false));
}
static void inherited(Def *t, Def *from) { /* functions of an original that was not complete are checked in its copies */
  for (int i = 0; i < from->nfrom; i++) {
    Def *o = from->origin[i];
    if (needs_more(o)) for (int j = 0; j < o->nmembers; j++) if (o->members[j]->k == D_FUNCTION && o->members[j]->body && member_of(t, o->members[j]->name) == o->members[j]) root(o->members[j], t);
    inherited(t, o);
  }
}
static char **test_keys;
/* what runs just once, called by main and not in a loop, is not put into main by the C compiler: that gains nothing, and one huge function takes it very long */
static void keep_apart(Inst *entry) {
  if (entry) entry->often = false;
  for (bool more = true; more;) {
    more = false;
    for (int i = 0; i < nedges; i++) if (edges[i].from && edges[i].from->often && !edges[i].to->often) edges[i].to->often = more = true;
  }
  /* those that call each other in a circle */
  int *left = need(sizeof *left * (size_t)(ninsts + 1)), n = 0;
  Inst **next = need(sizeof *next * (size_t)(ninsts + 1));
  for (int i = 0; i < nedges; i++) if (edges[i].from->pt && !edges[i].to->often) left[edges[i].to->id]++; /* a test has no pt */
  for (int i = 0; i < ninsts; i++) if (!left[i] && !insts[i]->often) next[n++] = insts[i];
  for (int k = 0; k < n; k++) for (int i = 0; i < nedges; i++) if (edges[i].from == next[k] && !edges[i].to->often && !--left[edges[i].to->id]) next[n++] = edges[i].to;
  Buf changed = {0};
  const char *rest = bodies.p, *old = "rt_block_end(own1);";
  for (int k = 0; k < n; k++) if (next[k]->head) {
    put(&protos, fmt("__attribute__((noinline)) %s;\n", next[k]->head));
    next[k]->once = true;
  }
  for (int i = 0; i < ninsts && rest; i++) if (insts[i]->once) { /* they stand in the order of their numbers. what they made is given back when memory is needed, see rt_block_ends */
    char *from = strstr(rest, fmt("%s {\n", insts[i]->head)), *end = from ? strstr(from, "\n}\n") : 0;
    if (!end) continue;
    for (char *p; (p = strstr(rest, old)) && p < end; rest = p + strlen(old)) {
      put(&changed, slice(rest, 0, (int)(p - rest)));
      put(&changed, p < from ? old : "rt_block_ends(own1);");
    }
  }
  if (changed.p) { put(&changed, rest); bodies = changed; }
}
static char *def_key(Def *d) { return d ? fmt("%s:%s/%s", d->f ? d->f->path : "", d->outer ? def_key(d->outer) : "", d->name) : ""; }
static Program write_program(bool test) {
  in_test = test;
  static volatile int passes, i, j, made_functions, made_thunks, made_spawned, made_shared;
  static Program p;
  static Inst *entry;
  static Buf start;
  Type *was = 0;
  (void)was;
  if (!getenv("FRACTAL_OBJECTS")) find_flat(); /* FRACTAL_OBJECTS: for tests, every struct is an object */
  do {
    dirty = false;
    nerrors = 0;
    errors = types = protos = helpers = bodies = start = (Buf){0};
    nconstants = 0;
    nempty = 0;
    nedges = in_comp = 0;
    edges = 0;
    replaces = false;
    ninsts = nmade = nmaps = nthunks = nfamily = nspawned = nshared_by = 0;
    insts = spawned = shared_by = 0; made = 0; maps = family = 0; thunks = 0;
    entry = 0;
    p.tests = 0;
    lib_file = 0;
    unsure = false;
    doubt = 0;
    nopens = 0;
    ngivens = naltereds = 0;
    I = 0;
    for (i = 0; i < ndefs; i++) {
      Def *d = defs[i];
      if (d->f->lib || setjmp(give_up)) continue;
      I = 0;
      if (is_type(d) && !needs_more(d)) inherited(d, d);
      if (d->k != D_FUNCTION || !d->body || (d->outer && needs_more(d->outer))) continue;
      Inst *in = root(d, 0);
      if (eq(d->name, "main") && !*d->f->dir && !d->outer) {
        if (d->nfields || real(in->rt)->k != T_INT) fail(d->f, d->at, "write int main()");
        entry = in;
      }
    }
    if (test) put(&start, "static i64 fractal_main(void) {\n  i64 bad = 0;\n");
    for (i = made_functions = made_thunks = made_spawned = made_shared = 0; ; ) {
      if (made_functions < ninsts) { nmet = 0; if (!setjmp(give_up)) compile_function(insts[made_functions]); else compile_met(); made_functions++; continue; }
      if (made_thunks < nthunks) { nmet = 0; if (!setjmp(give_up)) compile_thunk(thunks[made_thunks]); else compile_met(); made_thunks++; continue; }
      if (made_spawned < nspawned) { if (!nerrors) compile_spawn(spawned[made_spawned]); made_spawned++; continue; }
      if (made_shared < nshared_by) { if (!nerrors) compile_shared(shared_by[made_shared]); made_shared++; continue; }
      if (!test || i >= ndefs) break;
      if (defs[i]->f->lib) { i++; continue; }
      for (j = 0; j < defs[i]->ntests; j++) {
        nmet = 0;
        if (setjmp(give_up)) { compile_met(); continue; }
        Def *d = defs[i];
        compile_test(d, d->tests[j], p.tests);
        int m = p.tests;
        ADD(test_keys, m, fmt("%s %d", def_key(d), j));
        put(&start, fmt("  bad += !test%d();\n", p.tests));
        p.tests++;
      }
      i++;
    }
    if (test) put(&start, "  return bad ? 1 : 0;\n}\n");
    else if (entry) put(&start, fmt("static i64 fractal_main(void) { return f%d_main(); }\n", entry->id));
    if (has_tasks && !knows_tasks) knows_tasks = dirty = true;
    if (!dirty) find_direct();
  } while (dirty && ++passes < 200);
  if (nerrors || (!dirty && constants_stay())) return p;
  if (dirty) { fputs("fractal: the types of this program never settle (this is a bug in fractal)\n", stderr); exit(2); }
  Buf all = {0};
  keep_apart(entry);
  gen_types();
  Buf *parts[] = {&flats, &types, &protos, &helpers, &bodies, &start};
  for (int k = 0; k < 6; k++) if (parts[k]->p) put(&all, parts[k]->p);
  p.code = all.p ? all.p : "";
  Buf numbers = {0};
  put(&numbers, "enum { W0");
  for (int k = 0; k < nfamily; k++) put(&numbers, fmt(", W%d", k + 1));
  for (int k = 0; k < nempty; k++) put(&numbers, fmt(", C%d = %d", k, k));
  put(&numbers, " };\n");
  p.numbers = numbers.p;
  p.entry = entry != 0;
  p.foreign = foreign_code;
  p.tasks = has_tasks;
  p.stops = stops;
  p.shares = coroutines;
  p.ends = anywhere_ends;
  p.drops = replaces;
  p.words = words && !anywhere_ends;
  p.cases = empty_tags;
  p.ncases = nempty;
  return p;
}
