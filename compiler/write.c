/* writes C. included by fractal.c */

static Buf types, bodies, *O;
static int temps, level;
typedef struct { int objects, text; Node *loop; } Scope; /* open blocks that own things, innermost last. loop: its rounds are the block */
static Scope scopes[256];
static int nscopes, scope_ids;
static bool *owns; /* which blocks really own something: the others cost nothing */
static int nowns;
static bool careful; /* this function, or one it calls, can destroy something: variables are looked at again before use */
static bool anywhere_ends, anywhere_drops, anywhere_stores; /* some function of the program can. only a call through a variable needs to know */
static bool keeps_text; /* this function makes text: its place on the text stack is given back at return */
static bool has_tasks; /* the program uses spawn or a Channel */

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
/* results, maps: every Result and Map in use. each is one C struct */
static int place_of(Type ***all, int *n, Type *t) {
  for (int i = 0; i < *n; i++) if (equal_type((*all)[i], t)) return i;
  ADD(*all, *n, t);
  return *n - 1;
}
static char *struct_name(Def *d) { return fmt("struct S%d_%s", d->id, d->name); }
static bool small(Type *t) { t = real(t); return (t->k == T_INT && t->w && t->w != -64) || (t->k == T_FLOAT && t->w); }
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
  case T_RESULT: return fmt("struct R%d *", place_of(&results, &nresults, t));
  case T_TASK: case T_CHANNEL: has_tasks = true; return "rt_handle *";
  case T_STRUCT: return fmt("%s *", struct_name(t->def));
  case T_ENUM: return t->def->data ? fmt("%s *", struct_name(t->def)) : "i64";
  case T_FN: case T_NULL: case T_PTR: return "void *";
  case T_MAYBE: {
    Type *c = core(t);
    return c->k == T_TEXT ? "str" : c->k == T_FN ? "void *" : c->k == T_FLOAT ? "mf" : c->k == T_BOOL ? "mb" : c->k == T_CHAR ? "mc" : c->k == T_INT && c->w == -64 ? "mu" : "mi";
  }
  default: return t->w == -64 ? "u64" : "i64";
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
static char *var(Slot *s) { return fmt("v%d_%s", s->id, s->name); }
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
static char *gen_new(Node *n);
static char *owner_block(void);
static void dropping(void), storing(void);
static bool relocates(Node *n);
static char *gen_try(Node *n);
static char *pointer(Type *from, Type *to, Node *n, bool c);
static char *empty(Type *t) { /* null */
  t = real(t);
  if (t->k != T_MAYBE) return "0";
  return core(t)->k == T_FN ? "0" : fmt("(%s){0}", ctype(t));
}
static bool boxed(Type *t) { t = real(t); return t->k == T_MAYBE && core(t)->k != T_TEXT && core(t)->k != T_FN; }
static char *is_null(char *v, Type *t) { t = real(t); return boxed(t) ? fmt("!%s.some", v) : core(t)->k == T_TEXT ? fmt("!%s.p", v) : is_ref(t) || t->k == T_NULL || t->k == T_PTR || core(t)->k == T_FN ? fmt("!%s", v) : "0"; }
static Inst *registered(Inst *in);
static char *convert(char *v, Type *from, Type *to, Node *n) { /* v, in the type of the place it goes to */
  from = real(from);
  to = real(to);
  if (from->k == T_NULL) return empty(to);
  if (limited(core(to)) && core(from)->def != core(to)->def) { /* struct Health from int where it>=0{}: does it fit? */
    Type *b = core(to), **pt = need(sizeof *pt);
    v = temp(from, v);
    char *some = from->k != T_MAYBE ? "" : fmt("if (!(%s)) ", is_null(v, from)), *of = boxed(from) ? fmt("%s.v", v) : v;
    if (from->k == T_MAYBE && to->k != T_MAYBE) { line("%srt_stop(%s, \"used null\");", fmt("if (__builtin_expect(%s, 0)) ", is_null(v, from)), where(n)); some = ""; }
    *pt = bare(b);
    Def **all = 0;
    int count = 0;
    for (Type *l = b; limited(l) && real(l)->def != core(from)->def; l = real(l)->def->base) ADD(all, count, real(l)->def);
    of = convert(of, core(from), *pt, n);
    if (*some) line("%s{", some);
    while (count--) {
      Inst *in = registered(instance(all[count]->limit, pt, 0, false));
      line("f%d_%s(%s, %s);", in->id, in->d->name, where(n), of);
    }
    if (*some) line("}");
    to = to->k == T_MAYBE ? maybe(*pt) : *pt;
  }
  if (from->k == T_MAYBE && to->k != T_MAYBE) {
    line("if (__builtin_expect(%s, 0)) rt_stop(%s, \"used null\");", is_null(v, from), where(n));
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
  if (from->k == T_FLOAT && to->k == T_INT) v = fmt("rt_f2i(%s)", v);
  if (from->k == T_INT && to->k == T_FLOAT) v = fmt("(double)%s", v);
  if (small(to)) return fmt("(%s)%s", stype(to), v);
  return v;
}
static char *as(Node *n, Type *want) { char *v = gen(n); return convert(v, n->t, want, n); }
static bool new_case(Node *n) { return n->k == N_FIELD && n->v && !n->value; } /* State.Empty of an enum whose cases hold values */
static bool sure(Node *n) { return n->k == N_BUILD || n->k == N_SPAWN || n->k == N_LIST || n->k == N_COMP || n->k == N_SLICE || new_case(n); } /* never null */
static bool fresh(Node *n) { return !n->value && is_ref(n->t) && (sure(n) || n->k == N_CALL); }
/* the value on its way to a field, an element or the result: a new object goes there directly */
static char *as_new(Node *n, Type *want) { return fresh(n) ? convert(gen_new(n), n->t, want, n) : as(n, want); }
/* something comes before that place gets it. later: that can move what is in the new object, so the object needs an owner until then */
static char *kept(Node *n, Type *want, bool later) {
  char *v = temp(want, as_new(n, want));
  if (later && fresh(n)) line("rt_own(%s, %s);", owner_block(), v);
  return v;
}
static bool kept_list(Node *n) { /* the same for a list, while its elements are made */
  if ((n->k != N_LIST && n->k != N_COMP) || n->value || !is_ref(real(n->t)->of)) return false;
  for (int i = 0; i < n->n; i++) if (relocates(n->kids[i])) return true;
  return relocates(n->a) || relocates(n->c);
}
static bool clean(Node *n) { /* built here from nothing that already exists, so it cannot contain the place it goes to */
  if (!is_ref(n->t) || n->k == N_NULL || new_case(n)) return true;
  if (n->k != N_BUILD && n->k != N_LIST && n->k != N_COMP) return false;
  if (n->a && n->k == N_BUILD) return false;
  for (int i = 0; i < n->n; i++) if (!clean(n->kids[i])) return false;
  return n->k != N_COMP || clean(n->a);
}
static char *stored(char *v, Type *t, const char *owner, bool building) {
  if (is_ref(t)) return fmt("rt_store%s((rt_obj *)%s, %s)", building ? "_new" : "", owner, v);
  if (core(t)->k == T_TEXT) return fmt("rt_store_text((rt_obj *)%s, %s)", owner, v);
  return v;
}
static char *loaded(char *place, Type *t) { return is_ref(t) ? fmt("rt_load(%s)", place) : place; }
/* what stands there gets another value. the old one lets go of its place, after the new one has it */
static void replace(char *place, Type *t, char *owner, char *v, bool building) {
  if (is_ref(t)) line("{ ref *p = &%s, old = *p; *p = %s; rt_drop((rt_obj *)%s, old); }", place, stored(v, t, owner, building), owner);
  else if (core(t)->k == T_TEXT) line("{ str *p = &%s, old = *p; *p = %s; rt_drop_text(old); }", place, stored(v, t, owner, building));
  else { line("%s = %s;", place, v); return; }
  dropping();
}
static char *place(Node *n);
static char *object(Node *n) {
  if ((n->k == N_FIELD || n->k == N_INDEX) && !n->value && !n->v && is_ref(n->t)) return temp(n->t, fmt("rt_load_some(%s, %s)", place(n), where(n)));
  if (careful && n->k == N_NAME && !n->value && is_ref(n->t)) line("rt_alive(%s, %s);", var(n->slot), where(n));
  char *v = gen(n);
  if (!sure(n)) line("rt_some(%s, %s);", v, where(n));
  return v;
}
static char **constants;
static int nconstants;
static Node *readable(Node *n) { /* n is only read here: a constant list of numbers or texts stands in the program once, and is not made each time */
  Type *t = n->value ? real(n->t) : 0, *of = t && t->k == T_LIST ? real(t->of) : 0;
  if (!of || n->value->k != N_LIST || !n->value->n || (of->k != T_INT && of->k != T_FLOAT && of->k != T_CHAR && of->k != T_BOOL && of->k != T_TEXT) || limited(of)) return n;
  Buf b = {0};
  put(&b, fmt("%s [%d] = {", stype(of), n->value->n));
  for (int i = 0; i < n->value->n; i++) {
    Node *v = n->value->kids[i], *in = v->k == N_NEG ? v->a : v;
    if (in->k != N_INT && in->k != N_FLOAT && in->k != N_CHAR && in->k != N_BOOL && in->k != N_TEXT) return n;
    char *c = gen(in);
    put(&b, fmt("%s%s%s", i ? ", " : "", v->k == N_NEG ? "-" : "", of->k == T_TEXT ? strchr(c, '{') : c));
  }
  put(&b, "}");
  int id = 0;
  while (id < nconstants && !eq(constants[id], b.p)) id++;
  if (id == nconstants) {
    ADD(constants, nconstants, b.p);
    char *size = strchr(b.p, '[');
    put(&types, fmt("static const %.*s k%d_%s;\nstatic rt_list k%d = {.p = (char *)k%d_, .n = (char *)%dull};\n", (int)(size - b.p), b.p, id, size, id, id, n->value->n));
  }
  Node *k = node(0, N_KNOWN, n->at);
  k->s = fmt("(&k%d)", id);
  k->t = n->t;
  return k;
}
static bool simple(Node *n) { return n->k == N_NAME || n->k == N_INT || n->k == N_FLOAT || n->k == N_BOOL || n->k == N_CHAR || n->k == N_KNOWN; }
static bool calls(Node *n) {
  if (!n) return false;
  if (n->k == N_CALL || n->k == N_TRY) return true;
  for (int i = 0; i < n->n; i++) if (calls(n->kids[i])) return true;
  return calls(n->a) || calls(n->b) || calls(n->c);
}
static char *index_of(Node *n) { char *i = gen(n); return calls(n) ? temp(&t_int, i) : i; }
static char *offset_one(Def *d, void *name) { return fmt("__builtin_offsetof(%s, f_%s)", struct_name(d), (char *)name); }
static char *field_in(char *o, Node *a, Field *f) { /* a field of o, the value of a. in a copy it may stand somewhere else */
  Type *t = core(a->t);
  if (!t->def->nkept || is_this(a)) return fmt("%s->f_%s", o, f->name);
  return fmt("(*(%s *)((char *)%s + (%s)))", stype(f->t), o, choose(o, t->def, offset_one, f->name));
}
static char *place(Node *n) { /* a field or element, checked, ready to read or write */
  if (n->k == N_FIELD) return field_in(object(n->a), n->a, n->field);
  char *e = stype(real(n->a->t)->of);
  if (n->safe) { char *v = gen(n->a); return fmt("((%s *)%s->p)[%s]", e, v, gen(n->b)); }
  char *i = calls(n->b) ? index_of(n->b) : 0, *l = object(readable(n->a));
  if (!i) i = gen(n->b);
  line("rt_at(%s, %s, %s);", l, i, where(n));
  return fmt("((%s *)%s->p)[%s]", e, l, i);
}
static char *owner_block(void) { /* newest block that owns objects */
  for (int i = nscopes - 1; i >= 0; i--) if (scopes[i].objects) { owns[scopes[i].objects] = true; return fmt("own%d", scopes[i].objects); }
  return "0";
}

/* ---------- what functions may do ---------- */
static void ending(void) { if (!I->d->ends) I->d->ends = dirty = true; if (!anywhere_ends) anywhere_ends = dirty = true; }
static void storing(void) { if (!I->d->stores) I->d->stores = dirty = true; if (!anywhere_stores) anywhere_stores = dirty = true; }
static void dropping(void) { storing(); if (!I->d->drops) I->d->drops = dirty = true; if (!anywhere_drops) anywhere_drops = dirty = true; }
static void may(Def *d) { if (d->ends) ending(); if (d->drops) dropping(); if (d->stores) storing(); }
static bool relocates(Node *n) { /* could this code give an object another place, or take it out of one? */
  if (!n) return false;
  if (n->k == N_CALL) {
    if (n->inst ? n->inst->d->stores : !n->v ? anywhere_stores : 0) return true;
    if (!n->inst && n->v && library[n->v - 1].changes && n->n) { Type *t = core(n->kids[0]->t); if ((t->of && heavy(t->of)) || (t->key && heavy(t->key))) return true; }
  }
  for (int i = 0; i < n->n; i++) if (relocates(n->kids[i])) return true;
  return relocates(n->a) || relocates(n->b) || relocates(n->c);
}
/* v was computed, then something that may destroy it runs, then v is used: an object that was destroyed is null */
static void held(char *v, Type *t, bool more) { if (careful && more && is_ref(t)) line("RT_HERE(%s);", v); }

/* ---------- loops ---------- */
/* What a round of a loop makes ends with it, so the rounds have a block. Variables outside of the loop that it gives a value to go on:
   at the end of each round their objects and texts leave the block. */
typedef struct { Slot *slot; bool fresh; } Carried; /* fresh: holds nothing yet when the loop begins */
static bool heavy_slot(Slot *s) { return is_ref(s->type) || core(s->type)->k == T_TEXT; }
static bool grows(Node *n) { /* s=$"{s}..." */
  Node *f = n->a->k == N_NAME && n->b->k == N_INTERP && n->b->n > 1 ? n->b->kids[0] : 0;
  return f && f->k == N_EXPR && !f->fmt && !f->v && f->a->k == N_NAME && f->a->slot == n->a->slot && real(n->a->slot->type)->k == T_TEXT;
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
static Rounds *open_rounds(Node *loop, Node *cond, Node *body) { /* written in front of the C loop */
  if (!makes(body) && !makes(cond) && !drops(body) && !drops(cond)) return 0;
  Rounds *r = need(sizeof *r);
  int id = r->id = ++scope_ids;
  if (nscopes == 255) fail(F, loop->at, "too many loops inside each other");
  ADD(owns, nowns, drops(body) || drops(cond));
  find_carried(body, loop, &r->all, &r->n);
  own_line(id, fmt("rt_obj *own%d = rt_loop();", id));
  line("char *mark%d = rt_top;", id);
  for (int i = 0; i < r->n; i++) {
    Slot *s = r->all[i].slot;
    if (r->all[i].fresh) line("%s = (%s){0};", var(s), ctype(s->type));
    if (s->grows) line("grow%s = 0;", var(s));
  }
  return r;
}
static void end_round(Rounds *r, bool last) { /* last: behind the C loop */
  Buf t = {0}, g = {0};
  int texts = 0, id = r->id;
  for (int i = 0; i < r->n; i++) {
    Slot *s = r->all[i].slot;
    if (core(s->type)->k != T_TEXT) continue;
    put(&t, fmt("%s&%s", texts ? ", " : "", var(s)));
    put(&g, fmt("%s%s%s", texts ? ", " : "", s->grows ? "&grow" : "0", s->grows ? var(s) : ""));
    if (++texts > 64) fail(F, 0, "this function has a loop that changes more than 64 texts from outside of it");
  }
  if (texts) line("rt_keep_texts(mark%d, (str *[]){%s}, (rt_growing **[]){%s}, %d);", id, t.p, g.p, texts);
  else line("rt_top = mark%d;", id);
#define OBJECTS(s) for (int i = 0; i < r->n; i++) for (Slot *s = r->all[i].slot; s; s = 0) if (is_ref(s->type))
  bool any = false;
  OBJECTS(s) { any = true; own_line(id, fmt("_Bool keep%d_%d = rt_carry(own%d, %s);", id, i, id, var(s))); }
  OBJECTS(s) own_line(id, fmt("rt_out_with(own%d, %s);", id, var(s)));
  own_line(id, fmt("rt_%s(own%d);", last ? "block_end" : "next_round", id));
  if (any) {
    char *to = last ? owner_block() : fmt("own%d", id);
    OBJECTS(s) own_line(id, fmt("rt_carried(%s, %s, keep%d_%d);", to, var(s), id, i));
  }
  own_line(id, "rt_tidy();");
}
static char *open_for(Slot *s, Node *src, Node *at, Node *body, Rounds **rounds) { /* opens a C loop that gives the variable each element */
  int id = temps++;
  if (src->k == N_RANGE) {
    char *a = temp(&t_int, gen(src->a)), *b = temp(&t_int, gen(src->b));
    if (rounds) *rounds = open_rounds(at, 0, body);
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, a, id, b, id);
    level++;
    line("%s = at%d;", var(s), id);
    return 0;
  }
  Type *t = real(src->t);
  if (t->k == T_CHANNEL) { /* until it is closed and empty. what comes out of it belongs to the round */
    char *c = temp(src->t, object(src));
    Node receive = {.k = N_CALL, .t = wide(t->of)};
    if (rounds) *rounds = open_rounds(at, &receive, body);
    line("for (;;) {");
    level++;
    if (careful) line("rt_alive(%s, %s);", c, where(at));
    Type *of = maybe(wide(t->of));
    char *v = temp(of, fmt("%s(%s, %s)", helper(H_RECEIVE, t, 0), c, where(src)));
    line("if (%s) break;", is_null(v, of));
    line("%s = %s;", var(s), boxed(of) ? fmt("%s.v", v) : v);
    if (is_ref(of) && rounds && *rounds) { owns[(*rounds)->id] = true; line("rt_own(own%d, %s);", (*rounds)->id, var(s)); }
    else if (is_ref(of)) line("rt_own(%s, %s);", owner_block(), var(s));
    return c;
  }
  if (t->k == T_TEXT) {
    char *v = temp(t, gen(src));
    if (rounds) *rounds = open_rounds(at, 0, body);
    line("for (i64 at%d = 0; at%d < %s.n;) {", id, id, v);
    level++;
    line("%s = rt_next(%s, &at%d);", var(s), v, id);
    return v;
  }
  char *l = temp(src->t, object(readable(src)));
  if (rounds) *rounds = open_rounds(at, 0, body);
  bool list = t->k == T_LIST;
  Type *of = t->k == T_MAP ? t->key : t->of;
  line("for (i64 at%d = 0; at%d < (i64)%s->%s; at%d++) {", id, id, l, list ? "n" : "e->n", id);
  level++;
  if (careful) line("rt_alive(%s, %s);", l, where(at));
  char *e = list ? fmt("((%s *)%s->p)[at%d]", stype(of), l, id) : fmt("((struct M%d *)%s->e->p)[at%d]", place_of(&maps, &nmaps, t), l, id);
  if (!list) line("if (!%s.h) continue;", e);
  line("%s = %s;", var(s), loaded(list ? e : fmt("%s.k", e), of));
  return l;
}

/* ---------- functions kept in variables ---------- */
typedef struct { Type *from, *to; File *f; int at, id; bool c; } Thunk; /* c: C code calls it */
static Thunk *thunks;
static int nthunks;
static char *pointer(Type *from, Type *to, Node *n, bool c) { /* a C function that gives and takes just what `to` says */
  int i = 0;
  while (i < nthunks && !(thunks[i].c == c && equal_type(thunks[i].from, from) && equal_type(thunks[i].to, to))) i++;
  if (i == nthunks) {
    Thunk t = {from, to, F, n->at, i, c};
    ADD(thunks, nthunks, t);
    Buf b = {0};
    put(&b, fmt("static %s p%d(", c ? stype(to->of) : ctype(to->of), i));
    for (int j = 0; j < to->nin; j++) put(&b, fmt("%s%s", j ? ", " : "", c ? stype(to->in[j]) : ctype(to->in[j])));
    put(&protos, fmt("%s%s);\n", b.p, to->nin ? "" : "void"));
  }
  return fmt("((void *)p%d)", i);
}

/* ---------- expressions ---------- */
static bool null_inside(Type *t) { t = real(t); return t->k == T_LIST && real(t->of)->k == T_MAYBE; }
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
  if (real(gives)->k == T_NONE) { line("%s;", call); return ""; }
  return temp(n->t, convert(call, wide(gives), n->t, n));
}
static char *gen_inst(Node *n) {
  Inst *in = n->inst = registered(n->inst);
  Buf b = {0};
  char **v = need(sizeof *v * (size_t)(n->n + 1));
  bool *more = need((size_t)n->n + 1);
  may(in->d);
  for (int i = n->n - 1; i > 0; i--) more[i - 1] = more[i] || calls(n->kids[i]);
  for (int i = 0; i < n->n; i++) {
    v[i] = as(!i && n->i && in->d->f->lib && !eq(in->d->name, "sort_by") ? readable(n->kids[i]) : n->kids[i], in->pt[i]);
    if (n->n > 1 && !simple(n->kids[i])) v[i] = temp(in->pt[i], v[i]);
  }
  for (int i = 0; i < n->n; i++) held(v[i], in->pt[i], more[i]);
  put(&b, fmt("f%d_%s(", in->id, in->d->name));
  if (told(in)) put(&b, fmt("%s%s", where(n), n->n ? ", " : ""));
  for (int i = 0; i < n->n; i++) { put(&b, i ? ", " : ""); put(&b, v[i]); }
  put(&b, ")");
  return finish_call(n, b.p, in->rt);
}
static bool foreign_code; /* the program calls C */
static char *gen_foreign(Node *n) { /* found by name when it is called for the first time */
  Def *d = n->foreign, *file = member_of(d->outer, "FILE");
  if (!file || file->k != D_CONST || file->body->k != N_TEXT) fail(d->outer->f, d->outer->at, "a foreign library says where it is: string FILE=\"user32\";");
  Type *of = d->ret ? type_in(d->f, d->outer, d->outer, d->ret) : &t_none;
  Buf in = {0}, v = {0};
  foreign_code = true;
  if (anywhere_ends) ending();
  if (anywhere_drops) dropping();
  if (anywhere_stores) storing();
  for (int i = 0; i < n->n; i++) {
    Type *w = type_in(d->f, d->outer, d->outer, d->fields[i + 1].te);
    put(&in, fmt("%s%s", i ? ", " : "", stype(w)));
    put(&v, fmt("%s%s", i ? ", " : "", temp(w, as(n->kids[i], w))));
  }
  char *c = fmt("c%d_%s", d->id, d->name), *head = fmt("static void *%s;\n", c), *what = file->body->s;
  if (!protos.n || !strstr(protos.p, head)) put(&protos, head);
  line("if (RARE(!%s)) %s = rt_foreign(%s, \"%s\", %s, \"%s has no function %s\", \"cannot open %s\");", c, c, literal(what, file->body->v), d->name, where(n), what, d->name, what);
  return finish_call(n, fmt("((%s (*)(%s))%s)(%s)", stype(of), n->n ? in.p : "void", c, n->n ? v.p : ""), of);
}
static Inst **spawned; /* the functions that tasks run */
static int nspawned;
static char *gen_spawn(Node *n, bool alone) { /* alone: nobody keeps the Task */
  Node *c = n->a;
  Inst *in = c->inst = registered(c->inst);
  char **v = need(sizeof *v * (size_t)(c->n + 1));
  bool *more = need((size_t)c->n + 1);
  Buf b = {0};
  has_tasks = true;
  if (!in->spawned) { in->spawned = true; ADD(spawned, nspawned, in); }
  for (int i = c->n - 1; i > 0; i--) more[i - 1] = more[i] || calls(c->kids[i]);
  for (int i = 0; i < c->n; i++) v[i] = temp(in->pt[i], as(c->kids[i], in->pt[i]));
  for (int i = 0; i < c->n; i++) held(v[i], in->pt[i], more[i]);
  put(&b, fmt("%s(spawn%d(%s", alone ? "rt_go_" : "rt_go", in->id, where(n)));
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
  for (int i = 0; i < d->nfields; i++) if (is_ref(in->pt[i])) put(&b, fmt("  rt_own(own, rt_given(g->a%d));\n", i));
  Type *r = real(in->rt);
  put(&b, r->k == T_NONE ? "  " : fmt("  %s v = ", ctype(r)));
  put(&b, fmt("f%d_%s(%s", id, d->name, told(in) ? "t->where" : ""));
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("%sg->a%d", i || told(in) ? ", " : "", i));
  put(&b, ");\n");
  if (heavy(r)) put(&b, fmt("  rt_heap mine = rt_pack();\n  rt_copies c = {0};\n  *(%s *)t->result = %s;\n  t->out = rt_kept_of(rt_packed(mine, &c));\n", is_ref(r) ? "void *" : ctype(r), packed(r, "v")));
  else if (r->k != T_NONE) put(&b, fmt("  *(%s *)t->result = v;\n", ctype(r)));
  put(&b, "}\n");
  put(&head, fmt("static rt_task *spawn%d(const char *at", id));
  for (int i = 0; i < d->nfields; i++) { put(&head, fmt(", %s a%d", ctype(in->pt[i]), i)); packs |= heavy(in->pt[i]); }
  put(&head, ")");
  put(&protos, fmt("%s;\n", head.p));
  put(&b, fmt("%s {\n  rt_task *t = rt_task_new(sizeof(struct T%d), task%d, at);\n  struct T%d *g = (struct T%d *)t->given;\n", head.p, id, id, id, id));
  if (packs) put(&b, "  rt_heap mine = rt_pack();\n  rt_copies c = {0};\n");
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("  g->a%d = %s;\n", i, packed(in->pt[i], fmt("a%d", i))));
  if (packs) put(&b, "  t->heap = rt_packed(mine, &c);\n");
  put(&b, "  return t;\n}\n");
  put(&bodies, b.p);
}
static char *gen_call(Node *n) {
  if (n->te) { char *text = temp(&t_text, as(n->kids[0], &t_text)); return temp(n->t, fmt("%s(%s)", helper(H_FROM, n->t, 0), text)); }
  if (n->foreign) return gen_foreign(n);
  if (n->inst) return gen_inst(n);
  if (n->v) return gen_built(n);
  Type *t = core(n->slot ? n->slot->type : n->a->t);
  Buf b = {0}, c = {0};
  if (anywhere_ends) ending();
  if (anywhere_drops) dropping();
  if (anywhere_stores) storing();
  put(&b, fmt("((%s (*)(", ctype(t->of)));
  for (int i = 0; i < n->n; i++) {
    put(&b, fmt("%s%s", i ? ", " : "", ctype(t->in[i])));
    put(&c, fmt("%s%s", i ? ", " : "", temp(t->in[i], as(n->kids[i], t->in[i]))));
  }
  char *f = n->slot ? var(n->slot) : temp(n->a->t, gen(n->a));
  line("rt_some(%s, %s);", f, where(n));
  return finish_call(n, fmt("%s%s))%s)(%s)", b.p, n->n ? "" : "void", f, n->n ? c.p : ""), t->of);
}
static char *gen(Node *n) {
  char *v = gen_new(n);
  if (fresh(n)) line("rt_own(%s, %s);", owner_block(), v);
  return v;
}
static void put_text(char *v, Type *t, const char *fmt_) { /* the text of a value goes to the end of the text being built */
  t = real(t);
  char c = fmt_ ? fmt_[0] : 0;
  int d = fmt_ && fmt_[1] ? atoi(fmt_ + 1) : c == 'F' || c == 'N' ? 2 : c == 'E' ? 6 : 0;
  bool u = t->k == T_INT && t->w == -64;
  if (t->k == T_INT && (c == 'F' || c == 'N')) { line("sb_%s(%s, 0, %d);", u ? "uint" : "int", v, c == 'N'); if (d) line("sb_c('.'); sb_fill('0', %d);", d); }
  else if (c == 'F' || c == 'N') line("sb_fixed(%s, %d, %d);", v, d, c == 'N');
  else if (c == 'E') line("sb_exponent(%s%s, %d);", t->k == T_INT ? "(double)" : "", v, d);
  else if (c == 'X' || c == 'x') line("sb_hex((i64)%s, %d, %d);", v, d, c == 'X');
  else if (t->k == T_INT) line("sb_%s(%s, %d, 0);", u ? "uint" : "int", v, d);
  else if (t->k == T_FLOAT) line("sb_float(%s);", v);
  else if (t->k == T_BOOL) line("sb_bool(%s);", v);
  else if (t->k == T_CHAR) line("sb_char(%s);", v);
  else if (t->k == T_TEXT) line("sb_put(%s.p, %s.n);", v, v);
  else { line("%s;", show(t, v)); if (is_ref(t)) line("rt_forget_pairs();"); }
}
static char *gen_text(Node *n, Slot *onto) { /* onto: s=$"{s}..." makes the text of s longer without copying it each time */
  char **v = need(sizeof *v * (size_t)(n->n + 1)), *s = next_temp();
  for (int i = onto ? 1 : 0; i < n->n; i++) if (n->kids[i]->k == N_EXPR) v[i] = temp(n->kids[i]->a->t, gen(n->kids[i]->a));
  line("char *%s = rt_top;", s);
  for (int i = onto ? 1 : 0; i < n->n; i++) {
    Node *p = n->kids[i];
    if (p->k == N_TEXT) { char *t = literal(p->s, p->v); line("sb_put(%s, %lld);", fmt("(%s).p", t), (long long)p->v); continue; }
    char *from = s;
    if (p->v) { from = next_temp(); line("char *%s = rt_top;", from); }
    put_text(v[i], p->a->t, p->fmt);
    if (p->v) line("sb_align(%s, %lld);", from, (long long)p->v);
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
    Node *o = a->k == T_NULL ? n->b : n->a;
    char *v = o->k == N_NULL ? "0" : gen(o);
    return temp(&t_bool, o->k == N_NULL ? (not ? "0" : "1") : fmt("%s(%s)", not ? "!" : "", is_null(v, o->t)));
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
  bool real_ = a->k == T_FLOAT || b->k == T_FLOAT, u = a->w == -64 || b->w == -64;
  Type *w = real_ ? &t_float : a->k == T_CHAR ? &t_char : u ? &t_u64 : &t_int;
  char *x = as(n->a, w);
  if (calls(n->a) || calls(n->b)) x = temp(w, x);
  char *y = as(n->b, w);
  if (strchr("=!<>", op[0])) return temp(&t_bool, fmt("%s %s %s", x, op, y));
  if (real_) return temp(n->t, op[0] == '%' ? fmt("rt_fmod(%s, %s)", x, y) : fmt("%s %s %s", x, op, y));
  if (op[0] == '/' || op[0] == '%') {
    if (n->b->k == N_INT && n->b->v == 0) fail(F, n->at, "divided by zero");
    return temp(n->t, fmt("rt_%s%s(%s, %s, %s)", u ? "u" : "", op[0] == '/' ? "div" : "mod", x, y, where(n)));
  }
  return temp(n->t, fmt("(%s)((u64)%s %s (u64)%s)", u ? "u64" : "i64", x, op, y));
}
static char *gen_build(Node *n) {
  Type *t = real(n->t);
  char *name = last_part(n->s);
  if (t->k == T_MAP || t->k == T_SET) return temp(t, fmt("rt_map_new(%d)", walked(t)));
  if (t->k == T_CHANNEL) return temp(t, "rt_channel_new()");
  if (t->k == T_RESULT) {
    bool ok = eq(name, "Ok");
    Type *held_ = ok ? t->of : t->key;

    char *v = temp(held_, as_new(n->kids[0], held_)), *o = temp(t, fmt("rt_new(sizeof(struct R%d), %d)", place_of(&results, &nresults, t), walked(t)));
    line("%s->ok = %d;", o, ok);
    line("%s->%s = %s;", o, ok ? "v" : "e", stored(v, held_, o, true));
    return o;
  }
  Def *d = t->def;
  Field *all = n->field ? n->field->sub : d->fields;
  int count = n->field ? n->field->nsub : d->nfields;
  char **v = need(sizeof *v * (size_t)(n->n + 1));
  bool more = false, moving = false, *later = need((size_t)n->n + 1), *moved = need((size_t)n->n + 1);
  for (int i = n->n - 1; i >= 0; i--) { later[i] = more; more |= calls(n->kids[i]); moved[i] = moving; moving |= relocates(n->kids[i]); }
  if (n->a) n->d->s = temp(n->a->t, object(n->a));
#define FIELD_TYPE(i) ({ Type *ft_ = 0; for (int j_ = 0; j_ < count; j_++) if (eq(all[j_].name, n->names[i])) ft_ = all[j_].t; ft_; })
  for (int i = 0; i < n->n; i++) { Type *ft = FIELD_TYPE(i); v[i] = kept(n->kids[i], ft, moved[i]); }
  char *o = temp(t, fmt("rt_new(sizeof(%s), %d)", struct_name(d), walked(t))), *at = n->field ? fmt("u.c%d.", (int)(n->field - d->fields)) : "";
  if (n->field) line("%s->tag = %d;", o, (int)(n->field - d->fields));
  for (int i = 0; i < n->n; i++) {
    Type *ft = FIELD_TYPE(i);
    held(v[i], ft, later[i]);
    line("%s->%sf_%s = %s;", o, at, n->names[i], stored(v[i], ft, o, true));
  }
  return o;
}
static char *gen_new(Node *n) {
  if (n->value) { char *v = real(n->t)->k == T_ENUM && n->k == N_FIELD && n->v ? gen(n->value) : as(n->value, n->t); return v; }
  switch (n->k) {
  case N_INT: return n->v == INT64_MIN ? "(-0x7FFFFFFFFFFFFFFFll - 1)" : fmt("%lldll", (long long)n->v);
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
    if (careful && is_ref(n->t)) line("RT_HERE(%s);", var(n->slot));
    return n->some && boxed(n->slot->type) ? fmt("%s.v", var(n->slot)) : var(n->slot);
  case N_CALL: return gen_call(n);
  case N_SPAWN: return gen_spawn(n, false);
  case N_NEG: return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("-%s", gen(n->a)) : fmt("(%s)(0 - (u64)%s)", ctype(n->t), gen(n->a)));
  case N_NOT: return temp(n->t, fmt("!%s", gen(n->a)));
  case N_FIELD:
    if (real(n->t)->k == T_FN && !n->field) return "0";
    if (n->v) {
      Def *d = real(n->t)->def;
      char *o = temp(n->t, fmt("rt_new(sizeof(%s), %d)", struct_name(d), walked(n->t)));
      line("%s->tag = %d;", o, (int)(n->field - d->fields));
      return o;
    }
    return temp(n->t, loaded(place(n), n->t));
  case N_INDEX: return temp(n->t, loaded(place(n), n->t));
  case N_SLICE: {
    Type *t = real(n->t);
    char *a = temp(&t_int, gen(n->b)), *b = n->c ? temp(&t_int, gen(n->c)) : 0;
    if (t->k == T_TEXT) { char *s = temp(t, gen(n->a)); return temp(t, fmt("rt_part(%s, %s, %s, %s)", s, a, b ? b : fmt("%s.n", s), where(n))); }
    char *l = object(readable(n->a));
    if (!b) b = fmt("(i64)%s->n", l);
    if (is_ref(t->of)) return temp(t, fmt("rt_slice_refs(%s, %s, %s, %s)", l, a, b, where(n)));
    if (core(t->of)->k != T_TEXT) return temp(t, fmt("rt_slice(%s, sizeof(%s), %s, %s, %s)", l, stype(t->of), a, b, where(n)));
    line("rt_check_part(%s, %s, (i64)%s->n, %s);", a, b, l, where(n));
    char *r = temp(t, "rt_list_new()");
    int id = temps++;
    line("for (i64 at%d = %s; at%d < %s; at%d++) { str e = rt_store_text((rt_obj *)%s, ((str *)%s->p)[at%d]); RT_ADD(str, %s, e); }", id, a, id, b, id, r, l, id, r);
    return r;
  }
  case N_INTERP: return gen_text(n, 0);
  case N_LIST: {
    char *l = temp(n->t, new_list(n->t));
    Type *of = real(real(n->t)->of);
    if (kept_list(n)) line("rt_own(%s, %s);", owner_block(), l);
    if (n->n) line("rt_grow(%s, sizeof(%s), %d);", l, stype(of), n->n);
    for (int i = 0; i < n->n; i++) {
      char *v = temp(of, as_new(n->kids[i], of)), *k = next_temp();
      line("%s %s = %s;", stype(of), k, stored(v, of, l, true));
      line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    }
    return l;
  }
  case N_COMP: {
    char *l = temp(n->t, new_list(n->t));
    Type *of = real(real(n->t)->of);
    if (kept_list(n)) line("rt_own(%s, %s);", owner_block(), l);
    bool known = n->b->k == N_RANGE && !n->c;
    char *va = 0, *vb = 0, *nth = 0;
    if (known) {
      va = temp(&t_int, gen(n->b->a));
      vb = temp(&t_int, gen(n->b->b));
      line("rt_room(%s, sizeof(%s), %s < %s ? (i64)((u64)%s - (u64)%s) : 0, %s);", l, stype(of), va, vb, vb, va, where(n));
      int id = temps++;
      line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
      level++;
      line("%s = at%d;", var(n->slot), id);
      nth = fmt("(at%d - %s)", id, va);
    } else open_for(n->slot, n->b, n, 0, 0);
    if (n->c) { line("if (%s) {", gen(n->c)); level++; }
    char *v = temp(of, as_new(n->a, of)), *k = next_temp();
    line("%s %s = %s;", stype(of), k, stored(v, of, l, clean(n->a)));
    if (known) line("((%s *)%s->p)[%s] = %s;", stype(of), l, nth, k);
    else line("RT_ADD(%s, %s, %s);", stype(of), l, k);
    if (n->c) { level--; line("}"); }
    level--;
    line("}");
    if (known) line("%s->n = (char *)(%s < %s ? (u64)%s - (u64)%s : 0);", l, va, vb, vb, va);
    return l;
  }
  case N_BUILD: return gen_build(n);
  case N_BIN: return gen_binary(n);
  case N_TRY: return gen_try(n);
  default: fail(F, n->at, "not a value");
  }
}

/* ---------- statements ---------- */
static void gen_block(Node *n);
static void close_scopes(int down_to) { /* for return and break: end what the open blocks own */
  for (int i = nscopes - 1; i >= down_to; i--) {
    if (scopes[i].objects) own_line(scopes[i].objects, fmt("rt_block_end(own%d);", scopes[i].objects));
    if (scopes[i].text) line("rt_top = mark%d;", scopes[i].text);
  }
  if (!down_to && keeps_text) line("rt_top = mark0;");
}
static void enter(Rounds *r, Node *loop) { if (r) scopes[nscopes++] = (Scope){r->id, r->id, loop}; }
static void gen_body(Node *n, Rounds *r) { /* a loop body, in the block of its rounds */
  gen_block(n);
  if (r && !ends(n)) end_round(r, false);
}
static bool makes(Node *n) { /* could this code make text or objects? */
  if (!n) return false;
  if (n->k == N_INTERP || n->k == N_LIST || n->k == N_COMP || n->k == N_BUILD || n->k == N_TRY || n->k == N_SPAWN || n->k == N_SLICE || new_case(n)) return true;
  if (n->k == N_CALL && heavy(n->t)) return true;
  for (int i = 0; i < n->n; i++) if (makes(n->kids[i])) return true;
  return makes(n->a) || makes(n->b) || makes(n->c);
}
static bool drops(Node *n) { /* could it take an object or a text out of its place? */
  if (!n) return false;
  if (n->k == N_DESTROY || (n->k == N_SET && n->a->k != N_NAME && heavy(n->a->t))) return true;
  if (n->k == N_CALL) {
    if (n->inst ? n->inst->d->drops : !n->v ? anywhere_drops : 0) return true;
    if (!n->inst && n->v && library[n->v - 1].changes && n->n) { Type *t = core(n->kids[0]->t); if ((t->of && heavy(t->of)) || (t->key && heavy(t->key))) return true; }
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
  if (n->k == N_DESTROY || n->k == N_TRY || n->k == N_MATCH) return true;
  if (n->k == N_CALL && (n->inst || !n->v || library[n->v - 1].changes)) return true;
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
  if (n->k == N_INDEX && n->a->k == N_NAME && !n->a->value && !sets(loop->b, n->a->s) && !eq(n->a->s, loop->s) && moves(n->b, loop->b, loop->s)) ADD(*out, *count, n);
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
  if (!count) {
    open_for(n->slot, n->a, n, n->b, &r);
    enter(r, n);
    gen_body(n->b, r);
    level--;
    line("}");
    if (r) { nscopes--; end_round(r, true); }
    return;
  }
  char *va = temp(&t_int, gen(n->a->a)), *vb = temp(&t_int, gen(n->a->b));
  char *ok = temp(&t_bool, "1"), *name = var(n->slot);
  for (int i = 0; i < count; i++) {
    char *l = var(x[i]->a->slot);
    line("%s = %s;", name, va);
    char *lo = temp(&t_int, gen(x[i]->b));
    line("%s = (i64)((u64)%s - 1);", name, vb);
    char *hi = temp(&t_int, gen(x[i]->b));
    line("%s = %s && %s && %s >= 0 && %s >= %s && %s < (i64)%s->n;", ok, ok, l, lo, hi, lo, hi, l);
  }
  r = open_rounds(n, 0, n->b);
  enter(r, n);
  for (int pass = 0; pass < 2; pass++) {
    line(pass ? "} else {" : "if (%s && %s < %s) {", ok, va, vb);
    level++;
    for (int i = 0; i < count; i++) x[i]->safe = !pass;
    int id = temps++;
    line("for (i64 at%d = %s; at%d < %s; at%d++) {", id, va, id, vb, id);
    level++;
    line("%s = at%d;", name, id);
    gen_body(n->b, r);
    level--;
    line("}");
    level--;
  }
  line("}");
  if (r) { nscopes--; end_round(r, true); }
}
static void gen_return(char *v, Type *t, Node *built_here, Node *at) { /* v leaves the function: what stays behind ends */
  t = real(t);
  if (core(t)->k == T_TEXT) {
    line("%s = rt_keep_copy(mark0, %s);", v, v);
    for (int i = nscopes - 1; i >= 0; i--) if (scopes[i].objects) own_line(scopes[i].objects, fmt("rt_block_end(own%d);", scopes[i].objects));
  } else if (is_ref(t)) {
    if (nscopes > 1) owns[1] = true;
    if (!built_here || !clean(built_here) || kept_list(built_here)) {
      if (!built_here || !sure(built_here) || kept_list(built_here)) own_line(1, fmt("rt_out_of(own1, %s);", v));
      own_line(1, fmt("rt_out_with(own1, %s);", v));
    }
    close_scopes(0);
  } else close_scopes(0);
  line("return %s;", v);
  (void)at;
}
static char *gen_try(Node *n) {
  Type *t = real(n->a->t), *r = real(I->rt);
  char *v = object(n->a);
  line("if (!%s->ok) {", v);
  level++;
  char *e = temp(t->key, loaded(fmt("%s->e", v), t->key));
  if (n->s) { /* Case(e) */
    Def *d = real(r->key)->def;
    int c = (int)(n->field - d->fields);
    char *o = temp(r->key, fmt("rt_new(sizeof(%s), %d)", struct_name(d), walked(r->key)));
    line("%s->tag = %d;", o, c);
    line("%s->u.c%d.f_%s = %s;", o, c, n->field->sub[0].name, stored(convert(e, t->key, n->field->sub[0].t, n), n->field->sub[0].t, o, true));
    e = o;
  }
  char *o = temp(r, fmt("rt_new(sizeof(struct R%d), %d)", place_of(&results, &nresults, r), walked(r)));
  line("%s->e = %s;", o, stored(e, r->key, o, true));
  gen_return(o, r, 0, n);
  level--;
  line("}");
  return temp(n->t, convert(loaded(fmt("%s->v", v), t->of), wide(t->of), n->t, n));
}
static void gen_match(Node *n) {
  Type *t = real(n->a->t), *c = core(t);
  char *v = temp(t, gen(n->a)), *in = boxed(t) ? fmt("%s.v", v) : v;
  int open = 0;
  bool data = c->k == T_ENUM && c->def->data, nulls = false;
  for (int i = 0; i < n->n; i++) for (int j = 0; j < n->kids[i]->n; j++) nulls |= n->kids[i]->kids[j]->k == N_NULL;
  if (is_ref(t) && !nulls) line("rt_some(%s, %s);", v, where(n->a));
  char *there = !nulls ? "" : boxed(t) ? fmt("%s.some && ", v) : c->k == T_TEXT ? fmt("%s.p && ", v) : fmt("%s && ", v);
  for (int i = 0; i < n->n; i++) {
    Node *arm = n->kids[i];
    Buf b = {0};
    for (int j = 0; j < arm->n; j++) {
      Node *p = arm->kids[j];
      put(&b, j ? " || " : "");
      if (p->k == N_NULL) put(&b, is_null(v, t));
      else if (p->k == N_CASE && !p->value) {
        if (c->k == T_RESULT) put(&b, fmt("(%s%s->ok == %d)", there, v, p->i));
        else put(&b, data ? fmt("(%s%s->tag == %d)", there, v, (int)(p->field - c->def->fields)) : fmt("(%s%s == %s)", there, in, gen(p->field->where)));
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
      Type *of = c->k == T_RESULT ? (p->i ? c->of : c->key) : p->field->sub[j].t;
      char *from = c->k == T_RESULT ? fmt("%s->%s", v, p->i ? "v" : "e") : fmt("%s->u.c%d.f_%s", v, (int)(p->field - c->def->fields), p->field->sub[j].name);
      line("%s = %s;", var(p->kids[j]->slot), loaded(from, of));
    }
    gen_block(arm->b);
    level--;
    if (last) line("}"); else { line("} else {"); level++; open++; }
  }
  while (open--) { level--; line("}"); }
}
static void gen_set(Node *n) {
  Node *o = n->a;
  if (o->k == N_NAME) {
    line("%s = %s;", var(o->slot), grows(n) ? gen_text(n->b, o->slot) : as(n->b, o->slot->type));
    return;
  }
  Type *t = o->k == N_FIELD ? o->field->t : real(o->a->t)->of; /* as it is kept there */
  char *v = as_new(n->b, t);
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
  replace(to, t, owner, v, clean(n->b));
}
static void gen_destroy(Node *n) {
  Node *o = n->a;
  Type *t = real(o->t);
  if (o->k == N_NAME) {
    if (is_ref(t)) { ending(); dropping(); line("rt_destroy(%s);", var(o->slot)); line("%s = 0;", var(o->slot)); }
    return;
  }
  char *p = place(o);
  if (o->k == N_FIELD) t = real(o->field->t);
  if (is_ref(t)) { ending(); dropping(); line("rt_destroy_in(&%s);", p); }
  else if (core(t)->k == T_TEXT) { dropping(); line("{ str *p = &%s, s = *p; *p = (str){0}; rt_drop_text(s); }", p); }
  else line("%s = %s;", p, empty(t));
}
static void gen_statement(Node *n) {
  switch (n->k) {
  case N_BLOCK: gen_block(n); break;
  case N_EXPR: if (n->a->k == N_SPAWN) gen_spawn(n->a, true); else gen(n->a); break;
  case N_SET: gen_set(n); break;
  case N_DESTROY: gen_destroy(n); break;
  case N_IF:
    line("if (%s) {", gen(n->a));
    level++;
    gen_block(n->b);
    level--;
    if (n->c) { line("} else {"); level++; gen_statement(n->c); level--; }
    line("}");
    break;
  case N_MATCH: gen_match(n); break;
  case N_WHILE: {
    Rounds *r = open_rounds(n, n->a, n->b);
    enter(r, n);
    line("for (;;) {");
    level++;
    if (!(n->a->k == N_BOOL && n->a->v)) line("if (!%s) break;", gen(n->a));
    gen_body(n->b, r);
    level--;
    line("}");
    if (r) { nscopes--; end_round(r, true); }
    break;
  }
  case N_FOR: gen_loop(n); break;
  case N_BREAK: line("break;"); break;
  case N_RETURN: {
    Type *t = real(I->rt);
    if (!n->a) { close_scopes(0); line("return;"); break; }
    char *v = temp(t, as_new(n->a, t));
    gen_return(v, t, n->a, n);
    break;
  }
  default: fail(F, n->at, "not a statement");
  }
}
static void gen_block(Node *n) { for (int i = 0; i < n->n; i++) gen_statement(n->kids[i]); }

/* ---------- whole functions ---------- */
static void fields_in_c(Buf *b, Field *f, int n) { for (int i = 0; i < n; i++) put(b, fmt("  %s f_%s;\n", stype(f[i].t), f[i].name)); }
static void gen_types(void) { /* when everything else is known */
  for (int i = 0; i < ndefs; i++) {
    Def *d = defs[i];
    if (d->k == D_STRUCT) {
      put(&types, fmt("%s {\n  rt_obj h;\n", struct_name(d)));
      fields_in_c(&types, d->fields, d->nfields);
      put(&types, "};\n");
    } else if (d->k == D_ENUM && d->data) {
      put(&types, fmt("%s {\n  rt_obj h;\n  i64 tag;\n  union {\n", struct_name(d)));
      for (int j = 0; j < d->nfields; j++) if (d->fields[j].nsub) {
        put(&types, "  struct {\n");
        fields_in_c(&types, d->fields[j].sub, d->fields[j].nsub);
        put(&types, fmt("  } c%d;\n", j));
      }
      put(&types, "  } u;\n};\n");
    }
  }
  for (int i = 0; i < nresults; i++) {
    Type *t = results[i];
    put(&types, fmt("struct R%d { rt_obj h; _Bool ok; %s v; %s e; };\n", i, stype(t->of), stype(t->key)));
  }
  for (int i = 0; i < nmaps; i++) {
    Type *t = maps[i];
    if (t->k == T_MAP) put(&types, fmt("struct M%d { u32 h; %s k; %s v; };\n", i, stype(t->key), stype(t->of)));
    else put(&types, fmt("struct M%d { u32 h; %s k; };\n", i, stype(t->of)));
  }
}
static void begin(void) { /* one round of checking */
  vars = 0;
  slots = 0;
  nvars = nslots = loops = broken_n = 0;
  in_raw = false;
  broken = 0;
  unsure = false;
  doubt = 0;
}
static void begin_code(Buf *body, Node *code) {
  temps = nscopes = scope_ids = 0;
  owns = 0;
  nowns = 0;
  ADD(owns, nowns, false);
  ADD(owns, nowns, false);
  O = body;
  level = 1;
  scope_ids = 1;
  scopes[nscopes++] = (Scope){1, 0, 0};
  careful = I->d->ends;
  keeps_text = makes(code);
}
static void finish(const char *head, Buf *body) {
  put(&bodies, head);
  put(&bodies, " {\n");
  for (int i = 0; i < nslots; i++) {
    if (!slots[i]->param) put(&bodies, fmt("  %s %s = {0};\n", ctype(slots[i]->type), var(slots[i])));
    if (slots[i]->grows) put(&bodies, fmt("  rt_growing *grow%s = 0;\n", var(slots[i])));
  }
  if (owns[1]) put(&bodies, "  rt_obj *own1 = rt_block();\n");
  put(&bodies, "  char *mark0 = rt_top;\n  (void)mark0;\n");
  for (char *l = body->p, *e; l && *l; l = e) { /* drop the lines of blocks that own nothing */
    e = strchr(l, '\n');
    *e++ = 0;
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
  nsoft = nfirst = nwider = 0;
  bool done = false;
  for (int round = 0; round < 50; round++) {
    again = false;
    begin();
    for (int i = 0; i < d->nfields; i++) add_var(d->fields[i].name, slot_for(d->fields[i].name, wide(in->pt[i])));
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
    if (again) continue;
    no_doubt();
    if (!done && real(in->rt)->k != T_NONE) fail(F, d->at, "%s must return %s on every path", d->name, tname(in->rt));
    break;
  }
  begin_code(&body, d->body);
  put(&head, fmt("static %s f%d_%s(%s", ctype(in->rt), in->id, d->name, told(in) ? d->nfields ? "const char *at, " : "const char *at" : d->nfields ? "" : "void"));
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
    if ((t->k == T_NONE) != (r->k == T_NONE)) fail(F, in->at, "%s gives %s in %s but %s in %s", d->name, tname(t), all[i]->name, tname(r), tname(in->pt[0]));
    if (t->k == T_NONE) continue;
    if (keep(call[i], &in->rt, fmt("%s of %s", d->name, all[i]->name))) { d->null = true; dirty = true; }
  }
  begin_code(&body, 0);
  put(&head, fmt("static %s f%d_%s(const char *at", ctype(in->rt), in->id, d->name));
  for (int j = 0; j < d->nfields; j++) put(&head, fmt(", %s p%d", ctype(in->pt[j]), j));
  put(&head, ")");
  F = &library_file;
  line("rt_some(p0, at);");
  if (count > 1) line("switch (((rt_obj *)p0)->type) {");
  for (int i = count - 1; i >= 0; i--) {
    if (count > 1) line(i ? "case %d: {" : "default: {", walked(&all[i]->type));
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
  static Def test = {.name = "a test", .ends = true, .drops = true, .stores = true};
  static Inst none = {.d = &test, .rt = &t_none};
  Buf body = {0};
  F = d->f;
  I = &none;
  env = 0;
  written = home = d->outer;
  epoch++;
  soft = first = wider = 0;
  nsoft = nfirst = nwider = 0;
  Node **last = &t->a;
  if (t->b) {
    if (!t->b->n || t->b->kids[t->b->n - 1]->k != N_EXPR) fail(F, t->at, "the last line of a test is a bool");
    last = &t->b->kids[t->b->n - 1]->a;
  }
  for (int round = 0; round < 50; round++) {
    again = false;
    begin();
    if (t->b) for (int i = 0; i < t->b->n - 1; i++) check_statement(t->b->kids[i]);
    if (again) continue;
    no_doubt();
    value(last);
    only(*last, &t_bool);
    if (!again) break;
  }
  begin_code(&body, t);
  if (t->b) for (int i = 0; i < t->b->n - 1; i++) gen_statement(t->b->kids[i]);
  char *v = next_temp();
  line("_Bool %s;", v);
  gen_tested(*last, v, false);
  own_line(1, "rt_block_end(own1);");
  line("rt_top = mark0;");
  line("return %s;", v);
  char *head = fmt("static _Bool test%d(void)", id);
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
  put(&head, fmt("static %s p%d(", t.c ? stype(t.to->of) : ctype(t.to->of), t.id));
  for (int i = 0; i < t.to->nin; i++) { c->kids[i]->s = fmt("a%d", i); put(&head, fmt("%s%s a%d", i ? ", " : "", t.c ? stype(t.to->in[i]) : ctype(t.to->in[i]), i)); }
  put(&head, t.to->nin ? ")" : "void)");
  if (F->lib) line("const char *at = \"program\";");
  char *v = as_new(c, t.to->of);
  if (real(t.to->of)->k != T_NONE) line("return %s;", v);
  finish(head.p, &body);
}

/* ---------- the whole program ---------- */
/* Everything is compiled, and once more when a later function told something about an earlier one: that a field can be null,
   that a function gives a copy, or that calling it can end an object. Nothing is ever taken back, so this comes to an end. */
typedef struct { char *code; bool entry, foreign, tasks; int tests; } Program;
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
static Program write_program(bool test) {
  static volatile int passes, i, j, made_functions, made_thunks, made_spawned;
  static Program p;
  static Inst *entry;
  static Buf start;
  Type *was = 0;
  (void)was;
  do {
    dirty = false;
    nerrors = 0;
    errors = types = protos = helpers = bodies = start = (Buf){0};
    nconstants = 0;
    ninsts = nmade = nresults = nmaps = nthunks = nwalks = nspawned = 0;
    insts = spawned = 0; made = 0; results = maps = walks = 0; thunks = 0;
    entry = 0;
    p.tests = 0;
    lib_file = 0;
    unsure = false;
    doubt = 0;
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
    for (i = made_functions = made_thunks = made_spawned = 0; ; ) {
      if (made_functions < ninsts) { nmet = 0; if (!setjmp(give_up)) compile_function(insts[made_functions]); else compile_met(); made_functions++; continue; }
      if (made_thunks < nthunks) { nmet = 0; if (!setjmp(give_up)) compile_thunk(thunks[made_thunks]); else compile_met(); made_thunks++; continue; }
      if (made_spawned < nspawned) { if (!nerrors) compile_spawn(spawned[made_spawned]); made_spawned++; continue; }
      if (!test || i >= ndefs) break;
      if (defs[i]->f->lib) { i++; continue; }
      for (j = 0; j < defs[i]->ntests; j++) {
        nmet = 0;
        if (setjmp(give_up)) { compile_met(); continue; }
        Def *d = defs[i];
        compile_test(d, d->tests[j], p.tests);
        put(&start, fmt("  bad += !test%d();\n", p.tests));
        p.tests++;
      }
      i++;
    }
    if (test) put(&start, "  return bad ? 1 : 0;\n}\n");
    else if (entry) put(&start, fmt("static i64 fractal_main(void) { return f%d_main(); }\n", entry->id));
  } while (dirty && ++passes < 200);
  if (nerrors) return p;
  if (dirty) { fputs("fractal: the types of this program never settle (this is a bug in fractal)\n", stderr); exit(2); }
  Buf all = {0}, walk = {0};
  write_walk(&walk);
  gen_types();
  Buf *parts[] = {&types, &protos, &walk, &helpers, &bodies, &start};
  for (int k = 0; k < 6; k++) if (parts[k]->p) put(&all, parts[k]->p);
  p.code = all.p ? all.p : "";
  p.entry = entry != 0;
  p.foreign = foreign_code;
  p.tasks = has_tasks;
  return p;
}
