/* names, types, and what every expression gives. included by fractal.c */

/* ---------- types ---------- */
static File *F;            /* the file being compiled */
static Type **env;         /* inside a library function: what T, K, V stand for */
static bool dirty;         /* a field or a result turned out to hold null: compile everything once more */
static bool again;         /* a variable or an empty list turned out different: check this function once more */
static bool in_raw;        /* in raw{...} */
static int epoch;          /* counts functions, so that hints of another function are not used */
static Def *written, *home; /* the struct or enum the code stands in, and the copy of it that is being compiled */

static Type *new_type(TKind k) { Type *t = need(sizeof *t); t->k = k; return t; }
static bool in_place(Type *t) { return (t->k == T_STRUCT || t->k == T_ENUM) && t->def->flat; }
static bool object_type(Type *t) { return !in_place(t) && (t->k == T_LIST || t->k == T_STRUCT || t->k == T_MAP || t->k == T_SET || t->k == T_RESULT || t->k == T_TASK || t->k == T_CHANNEL || (t->k == T_ENUM && t->def->data)); }
static Type *real(Type *t) {
  while (t->k == T_OPEN && t->of) t = t->of;
  if (t->k != T_MAYBE) return t;
  Type *of = real(t->of);
  return object_type(of) || of->k == T_MAYBE ? of : t; /* an object can be null by itself */
}
static Type *core(Type *t) { t = real(t); return t->k == T_MAYBE ? real(t->of) : t; } /* without "or null" */
static bool is_ref(Type *t) { return object_type(real(t)); } /* an object: held by a ref, can be null by itself */
static bool heavy(Type *t) { t = core(t); return is_ref(t) || t->k == T_TEXT || t->k == T_NULL; }
static bool huge(Type *t) { return real(t)->k == T_INT && real(t)->w == 128; } /* i128 */
static bool numeric(Type *t) { TKind k = real(t)->k; return k == T_INT || k == T_FLOAT; }
static Type *maybe(Type *t) {
  Type *r = real(t);
  if (r->k == T_MAYBE || r->k == T_NULL || r->k == T_NONE || r->k == T_PTR || is_ref(r)) return t;
  Type *m = new_type(T_MAYBE);
  m->of = t;
  return m;
}
static Type *list_of(Type *of) { Type *t = new_type(T_LIST); t->of = of; return t; }
static Type *open_type(Node *from) { /* known after its first use. from: the [] or Map() it belongs to */
  Type *t = new_type(T_OPEN);
  t->from = from;
  if (from && from->hint && from->epoch == epoch) t->of = from->hint;
  return t;
}
/* stack=[]; for(w in words){if(w=="+"){b=stack.pop();...}else{stack.push(w.parse_int());}}: what stands in stack is known only behind the place that asks.
   see check_statement: a mistake that is met while some [] is open may come from that alone */
typedef struct { Node *n; Type *t, *key; bool known, known_key; } Open; /* known: from the start of this round */
static Open *opens; /* the [] and Map() of this function */
static int nopens;
static Node **asks_text; /* l=m.get(k);if(l==null){l=[];...}l.push(1);  m.get(k).join(","): what is in the list is known at the end of the round. nothing else says it: texts */
static int nasks_text;
static bool joined; /* some [] met a list of known type where two ways come together */
static Type *opened(Node *n, Type *t) { /* t is the list or Map that n makes */
  if (n->epoch == epoch && n->hint_key && t->k == T_MAP) t->key->of = n->hint_key;
  Type *of = t->of->k == T_MAYBE ? t->of->of : t->of; /* see made_by */
  Open o = {n, of, t->k == T_MAP ? t->key : 0, real(of)->k != T_OPEN, t->k == T_MAP && real(t->key)->k != T_OPEN};
  ADD(opens, nopens, o);
  return t;
}
static bool still_open(void) {
  for (int i = 0; i < nopens; i++) if (real(opens[i].t)->k == T_OPEN || (opens[i].key && real(opens[i].key)->k == T_OPEN)) return true;
  return false;
}
static void remember(Node *n, Type **hint, Type *t) {
  if (n->epoch != epoch) n->hint = n->hint_key = 0;
  n->epoch = epoch;
  *hint = t;
  again = true;
}
static void learn(void) { /* there was a mistake. what the whole function told about them is known from the start when it is checked again */
  for (int i = 0; (doubt || joined) && i < nopens; i++) {
    Open *o = &opens[i];
    if (!o->known && real(o->t)->k != T_OPEN) remember(o->n, &o->n->hint, o->t->of);
    if (o->key && !o->known_key && real(o->key)->k != T_OPEN) remember(o->n, &o->n->hint_key, o->key->of);
    for (int j = 0; joined && j < nopens; j++) { /* two that are the same, whatever it will be */
      if (j != i && real(o->t)->k == T_OPEN && real(o->t) == real(opens[j].t) && !(o->t->of && o->n->epoch == epoch && o->n->hint)) remember(o->n, &o->n->hint, real(o->t));
      if (j != i && o->key && opens[j].key && real(o->key)->k == T_OPEN && real(o->key) == real(opens[j].key) && !(o->key->of && o->n->epoch == epoch && o->n->hint_key)) remember(o->n, &o->n->hint_key, real(o->key));
    }
  }
}
static bool same(Type *a, Type *b);
static Type *sign_type(char c, bool null);
static void texts_after_all(void) { /* the last round is over */
  for (int i = 0; i < nasks_text; i++) if (!same(asks_text[i]->kids[0]->t, sign_type('S', false))) fail(F, asks_text[i]->at, "join puts texts together: write [$\"{x}\" for x in xs].join(\",\")");
}
static void made_by(Type *t, Node *n) { /* a list, Map or Result that this code makes */
  t->from = n;
  if (n->nulls == epoch) t->of = maybe(t->of);
}
static bool holds_null(Type *t) { /* the values in this list, Map or Result can be null from now on. false: it is made in the library */
  t = real(t);
  if (is_ref(t->of) || real(t->of)->k == T_MAYBE) return true;
  if (!t->from) {
    if (t->of->k != T_OPEN || !t->of->of) return false;
    t->of->of = maybe(t->of->of); /* T of a library function */
    return true;
  }
  if (t->written) { t->from->nulls = 1; dirty = true; }
  else if (t->from->nulls != epoch) { t->from->nulls = epoch; again = true; }
  t->of = maybe(t->of);
  return true;
}
static const struct { const char *name; Type type; } numbers[] = {
  {"int", {T_INT}}, {"i64", {T_INT}}, {"isize", {T_INT}}, {"u64", {T_INT, .w = -64}}, {"usize", {T_INT, .w = -64}}, {"i32", {T_INT, .w = 32}}, {"u32", {T_INT, .w = -32}},
  {"i16", {T_INT, .w = 16}}, {"u16", {T_INT, .w = -16}}, {"i8", {T_INT, .w = 8}}, {"u8", {T_INT, .w = -8}}, {"i128", {T_INT, .w = 128}}, {"float", {T_FLOAT}}, {"f32", {T_FLOAT, .w = 32}}};
#define NUMBERS (int)(sizeof numbers / sizeof *numbers)
static bool limited(Type *t) { t = real(t); return t->def && t->def->limit; } /* a struct with a condition: Health. T_INT and the like with a def */
static Type *bare(Type *t) { while (limited(t)) t = real(t)->def->base; return t; } /* what it is without the conditions */
static Type *wide(Type *t) { /* read into a variable, every number has 64 bits, but an i128, and it may get any value */
  t = bare(t);
  Type *r = real(t);
  if (r->k == T_MAYBE) return real(r->of)->w || limited(r->of) ? maybe(wide(r->of)) : t;
  return r->k == T_INT && r->w && r->w != -64 && r->w != 128 ? &t_int : r->k == T_FLOAT && r->w ? &t_float : t;
}
static char *tname(Type *t) {
  t = real(t);
  if (limited(t)) return t->def->name;
  switch (t->k) {
  case T_NONE: return "nothing";
  case T_INT: case T_FLOAT:
    for (int i = 0; i < NUMBERS; i++) if (numbers[i].type.k == t->k && numbers[i].type.w == t->w) return (char *)numbers[i].name;
    return "int";
  case T_BOOL: return "bool";
  case T_CHAR: return "char";
  case T_TEXT: return "string";
  case T_NULL: return "null";
  case T_OPEN: return "?";
  case T_PTR: return t->of ? fmt("Ptr<%s>", tname(t->of)) : "Ptr";
  case T_MAYBE: return fmt("%s or null", tname(t->of));
  case T_LIST: return fmt(real(t->of)->k == T_MAYBE ? "(%s)[]" : "%s[]", tname(t->of));
  case T_MAP: return fmt("Map<%s,%s>", tname(t->key), tname(t->of));
  case T_SET: return fmt("Set<%s>", tname(t->of));
  case T_RESULT: return fmt("Result<%s,%s>", tname(t->of), tname(t->key));
  case T_TASK: return fmt("Task<%s>", t->of->k == T_NONE ? "void" : tname(t->of));
  case T_CHANNEL: return fmt("Channel<%s>", tname(t->of));
  case T_FN: {
    if (t->def) return fmt("the function %s", t->def->name);
    if (t->lib) return "a library function";
    Buf b = {0};
    put(&b, real(t->of)->k == T_NONE ? "void(" : fmt("%s(", tname(t->of)));
    for (int i = 0; i < t->nin; i++) put(&b, fmt("%s%s", i ? "," : "", tname(t->in[i])));
    put(&b, ")");
    return b.p;
  }
  default: return t->def->outer ? fmt("%s.%s", t->def->outer->name, t->def->name) : t->def->name;
  }
}
static bool open_alike; /* see alike */
static bool equal_type(Type *a, Type *b) { /* asks only, binds nothing */
  a = real(a);
  b = real(b);
  if (a == b) return true;
  if (open_alike && a->k == T_OPEN && b->k == T_OPEN) return true;
  if (a->k != b->k || a->k == T_OPEN || a->w != b->w || a->def != b->def || a->lib != b->lib || a->nin != b->nin) return false;
  if (a->k == T_FN && (a->def || a->lib)) return true;
  if (a->k == T_PTR && !(a->of && b->of)) return !a->of && !b->of;
  for (int i = 0; i < a->nin; i++) if (!equal_type(a->in[i], b->in[i])) return false;
  return (!a->of || equal_type(a->of, b->of)) && (!a->key || equal_type(a->key, b->key));
}
static bool alike(Type *a, Type *b) { /* for what is kept from one pass to the next: what is in a [] that never gets anything is another open type in every pass */
  open_alike = true;
  bool yes = equal_type(a, b);
  open_alike = false;
  return yes;
}
static void mix(Def *place, Def *d);
static Def *common(Def *a, Def *b);
static bool cutting; /* i32[] xs=[math.wide(a)*b]; the list is made for this place, so what goes into it is cut */
static bool loosen(Type *t, Type *to) { /* a list that was only guessed to hold int learns that it holds float or u8, one of Boss that it holds Enemy */
  Type *last = 0;
  for (; t->k == T_OPEN && t->of; t = t->of) last = t;
  if (!last || !last->from) return false;
  if (t->k == T_STRUCT) mix(to->def, t->def);
  else if ((t->w && !(cutting && t->k == T_INT && real(to)->k == T_INT)) || t->def || (t->k == T_FLOAT && real(to)->k == T_INT)) return false;
  else if (!numeric(t) && !(limited(to) && real(to)->k == t->k)) return false;
  last->of = to;
  if (last->from->hint != to || last->from->epoch != epoch) { if (last->from->epoch != epoch) last->from->hint_key = 0; last->from->hint = to; last->from->epoch = epoch; again = true; }
  return true;
}
static Type *function_type(Def *d), *written_type(Def *d);
static bool same(Type *a, Type *b);
static bool same_error(Type *a, Type *b) { /* what two Results have for an Err. a Boss goes where an Enemy is asked */
  Type *x = real(a), *y = real(b);
  Def *c = x->k == T_STRUCT && y->k == T_STRUCT && x->def != y->def ? common(x->def, y->def) : 0;
  return c ? (c == x->def || loosen(a, &c->type)) && (c == y->def || loosen(b, &c->type)) : same(a, b);
}
static bool endless(Type *t, Type *open);
static bool same_held(Type *a, Type *b) { /* what two lists, Maps or Results hold. when one of them holds null, both do */
  Type *x = real(a->of), *y = real(b->of);
  if (x->k == T_MAYBE && y->k == T_MAYBE) return same(x->of, y->of);
  if (x->k == T_MAYBE && y->k != T_OPEN && !is_ref(y)) return same(x->of, b->of) && holds_null(b);
  if (y->k == T_MAYBE && x->k != T_OPEN && !is_ref(x)) return same(a->of, y->of) && holds_null(a);
  if (x->k == T_MAYBE && is_ref(y) && real(x->of)->k == T_OPEN) { if (endless(y, real(x->of))) return false; real(x->of)->of = b->of; return true; } /* Ok(null) and Ok([1]) */
  if (y->k == T_MAYBE && is_ref(x) && real(y->of)->k == T_OPEN) { if (endless(x, real(y->of))) return false; real(y->of)->of = a->of; return true; }
  if (x->k == T_STRUCT && y->k == T_STRUCT && x->def != y->def) {
    Def *c = common(x->def, y->def);
    return c && (c == x->def || loosen(a->of, &c->type)) && (c == y->def || loosen(b->of, &c->type));
  }
  return same(a->of, b->of);
}
static bool endless(Type *t, Type *open) { /* xs.push(xs): no type can be written for that */
  t = real(t);
  if (t == open) return true;
  if (t->k != T_LIST && t->k != T_MAP && t->k != T_SET && t->k != T_RESULT && t->k != T_MAYBE && t->k != T_CHANNEL && t->k != T_TASK && (t->k != T_FN || t->def || t->lib)) return false;
  for (int i = 0; i < t->nin; i++) if (endless(t->in[i], open)) return true;
  return (t->of && endless(t->of, open)) || (t->key && endless(t->key, open));
}
static bool same(Type *a, Type *b) { /* binds what is still open */
  Type *x = real(a), *y = real(b);
  if (x == y) return true;
  if ((x->k == T_OPEN && y->k == T_MAYBE && real(y->of) == x) || (y->k == T_OPEN && x->k == T_MAYBE && real(x->of) == y)) return true; /* V, and V or null: it would hold itself */
  if ((x->k == T_OPEN && endless(b, x)) || (y->k == T_OPEN && endless(a, y))) return false;
  if (x->k == T_OPEN) { x->of = y->k == T_FN && y->def && function_type(y->def) ? function_type(y->def) : b; return true; }
  if (y->k == T_OPEN) { y->of = x->k == T_FN && x->def && function_type(x->def) ? function_type(x->def) : a; return true; }
  if ((numeric(x) && numeric(y)) || (x->k == y->k && (limited(x) || limited(y)))) return (x->k == y->k && x->w == y->w && x->def == y->def) || loosen(a, y) || loosen(b, x);
  if (x->k != y->k || x->def != y->def || x->nin != y->nin || x->lib != y->lib) return false;
  if (x->k == T_FN && (x->def || x->lib)) return true;
  if (x->k == T_PTR) return !x->of || !y->of || same(x->of, y->of);
  for (int i = 0; i < x->nin; i++) if (!same(x->in[i], y->in[i])) return false;
  if (x->k == T_LIST || x->k == T_MAP || x->k == T_SET || x->k == T_RESULT || (x->k == T_TASK && x->of->k != T_NONE && y->of->k != T_NONE)) return same_held(x, y) && (!x->key || (x->k == T_RESULT ? same_error(x->key, y->key) : same(x->key, y->key)));
  return (!x->of || same(x->of, y->of)) && (!x->key || same(x->key, y->key));
}

/* who uses what, for server.c: the name at (or near) at in f means what is declared at to_at in to */
typedef struct { File *f, *to; int at, to_at; bool given; } Mention; /* given: the word stands in front of at: hp:value */
static Mention *mentions;
static int nmentions;
static bool listening;
static void mention(File *f, int at, File *to, int to_at, bool given) {
  if (!listening || f->lib || to->lib) return;
  Mention m = {f, to, at, to_at, given};
  ADD(mentions, nmentions, m);
}
static int first_at(Node *n, int at);
static void mention_field(File *f, int at, Field *x, bool given) { if (x && x->by) mention(f, at, x->by->f, x->at, given); }

/* ---------- names ---------- */
/* The path of a name says what it belongs to: folder.Enemy.State. What stands in a struct or enum is found from inside
   by its name alone, from outside through the type: Enemy.State. Everything else is found by name from anywhere;
   a name that exists twice needs its full path. The standard library is written with its codespace, except its types. */
static char *full_name(Def *d) {
  if (d->full) return d->full;
  char *s = d->full = d->outer ? fmt("%s.%s", full_name(d->outer), d->name) : *d->f->dir ? fmt("%s.%s", d->f->dir, d->name) : d->name;
  for (char *c = s; *c; c++) if (*c == '/') *c = '.';
  return s;
}
static char *last_part(char *path) { char *dot = strrchr(path, '.'); return dot ? dot + 1 : path; }
static Type *type_of(File *f, Node *n);
static void resolve_type(Def *d);
static bool hidden(File *from, const char *name) { return !from->lib && !strncmp(name, "inner.", 6) && !getenv("FRACTAL_LIBRARY"); } /* helpers of the library itself */
static bool is_type(Def *d) { return d->k == D_STRUCT || d->k == D_ENUM; }
static bool from_foreign(Def *d, const char *name) { /* a copy of foreign.Library or foreign.CStruct */
  for (int i = 0; d && d->origin && i < d->nfrom; i++) if (d->origin[i] && ((d->origin[i]->f->lib && eq(d->origin[i]->name, name)) || from_foreign(d->origin[i], name))) return true;
  return false;
}
static bool c_struct(Type *t) { t = real(t); return t->k == T_STRUCT && from_foreign(t->def, "CStruct"); }
static bool c_type(Type *t) { t = real(t); return (t->k == T_INT && !huge(t)) || t->k == T_FLOAT || t->k == T_BOOL || t->k == T_PTR; }
static Def *only_one(File *from, int at, const char *name, Def **hit, int n) {
  if (n < 2) return n ? hit[0] : 0;
  Buf b = {0};
  char *plain_ = 0; /* it lies in no folder, so its full path is this name again */
  for (int i = 0; i < n; i++) if (eq(full_name(hit[i]), name)) plain_ = hit[i]->f->path; else put(&b, fmt("%s%s", b.n ? " or " : "", full_name(hit[i])));
  if (plain_) fail(from, at, "%s is defined in %d places: write %s, or give the one in %s another name", name, n, b.p, plain_);
  fail(from, at, "%s is defined in %d places: write %s", name, n, b.p);
}
static char *library_name(File *from, const char *s), *names_in(const char *space), *names_of(Def *d, bool functions);
static File library_file = {"std", "", "", "", true};
static Def *member_of(Def *t, const char *name) { /* a function, type or constant of t, its own or from its originals */
  for (int i = 0; i < t->nmembers; i++) if (eq(t->members[i]->name, name)) return t->members[i];
  for (int i = 0; i < t->nfields; i++) if (t->state != 2 && t->fields[i].remove && eq(t->fields[i].name, name)) return 0;
  for (int i = 0; i < t->ngone; i++) if (eq(t->gone[i], name)) return 0;
  Def *hit = 0;
  for (int i = 0; i < t->nfrom; i++) {
    Def *m = t->origin && t->origin[i] ? member_of(t->origin[i], name) : 0;
    if (m && hit && m != hit) fail(t->f, t->at, "%s comes from two originals: write it here, or remove it with -%s;", name, name);
    if (m) hit = m;
  }
  return hit;
}
static Def *descend(Def *d, char *rest) { /* rest: .State.Idle or nothing */
  while (d && *rest) {
    char *end = strchr(rest + 1, '.');
    if (!end) end = rest + strlen(rest);
    d = is_type(d) ? member_of(d, slice(rest, 1, (int)(end - rest))) : 0;
    rest = end;
  }
  return d;
}
static Def **bucket_of(const char *name, size_t k) { /* where all definitions with this name are found */
  static Def **all;
  static int size, known;
  if (known != ndefs) {
    for (size = 64; size < ndefs * 2; size *= 2) {}
    all = need(sizeof *all * (size_t)size);
    known = ndefs;
    for (int i = ndefs - 1; i >= 0; i--) if (!defs[i]->outer) { Def **b = bucket_of(defs[i]->name, strlen(defs[i]->name)); defs[i]->next = *b; *b = defs[i]; }
  }
  unsigned h = 0;
  for (size_t i = 0; i < k; i++) h = h * 31 + (unsigned char)name[i];
  return &all[h & (unsigned)(size - 1)];
}
static Def *find_def(File *from, int at, const char *name, DKind k1, DKind k2) { /* 0 when there is none */
  Def **hit = 0;
  int n = 0;
  char *dot = strchr(name, '.'), *head = dot ? slice(name, 0, (int)(dot - name)) : (char *)name, *rest = dot ? dot : "";
  for (Def *s = written, *h = home; s; s = s->outer, h = s) { /* from inside */
    Def *d = eq(s->name, head) ? s : member_of(h ? h : s, head);
    d = d ? descend(d, rest) : 0;
    if (d && (d->k == k1 || d->k == k2)) { mention(from, at, d->f, d->at, false); return d; }
  }
  for (int pass = 0; pass < 2 && !n; pass++) for (const char *part = name, *end; part; part = *end ? end + 1 : 0) {
    end = part + strcspn(part, ".");
    for (Def *d = *bucket_of(part, (size_t)(end - part)); d; d = d->next) {
      if ((!pass && d->f->lib != from->lib) || (pass && d->f->lib == from->lib)) continue; /* a project's own first, the library's own first */
      char *full = full_name(d);
      size_t k = strlen(full), m = strlen(d->name);
      char *left = !strncmp(name, full, k) && (!name[k] || name[k] == '.') ? (char *)name + k : 0;
      if (!left && (!d->f->lib || (is_type(d) && !hidden(from, full))) && !strncmp(name, d->name, m) && (!name[m] || name[m] == '.')) left = (char *)name + m;
      Def *e = left ? descend(d, left) : 0;
      if (e && (e->k == k1 || e->k == k2) && !(n && hit[n - 1] == e)) ADD(hit, n, e);
    }
  }
  Def *d = only_one(from, at, name, hit, n);
  if (d) mention(from, at, d->f, d->at, false);
  return d;
}
static Field *field_of(Def *d, const char *name);
static Def *lookup(File *from, int at, const char *name, DKind k1, DKind k2) {
  Def *d = find_def(from, at, name, k1, k2);
  if (!d && library_name(from, name)) fail(from, at, "%s is in the standard library: write %s", name, library_name(from, name));
  if (!d && from == F && !F->lib && k1 == D_CONST) { /* a static function of the class stands on its own, and says BAD */
    Def *one = 0;
    int many = 0;
    for (int i = 0; i < ndefs; i++) if (defs[i]->outer && !defs[i]->f->lib && defs[i]->k == D_CONST && eq(defs[i]->name, name)) { one = defs[i]; many++; }
    if (many == 1) mend_name(at, name, fmt("%s.%s", one->outer->name, name));
  }
  if (!d) for (int i = 0; i < ndefs; i++) if (defs[i]->outer && (defs[i]->k == k1 || defs[i]->k == k2) && eq(defs[i]->name, name)) fail(from, at, "%s belongs to %s: write %s.%s", name, defs[i]->outer->name, defs[i]->outer->name, name);
  if (!d) for (int i = 0; i < ndefs; i++) if (defs[i]->outer && is_type(defs[i]) && !strncmp(name, defs[i]->name, strlen(defs[i]->name)) && name[strlen(defs[i]->name)] == '.') fail(from, at, "%s belongs to %s: write %s.%s", defs[i]->name, defs[i]->outer->name, defs[i]->outer->name, name);
  if (!d && from == F && isupper((unsigned char)*name) && find_def(from, at, small_name(name), D_FUNCTION, D_FUNCTION)) mend_name(at, name, small_name(name));
  if (!d && from == F && strchr(name, '.') && isupper((unsigned char)*name) && written && written->k == D_STRUCT) { /* Cells.length: the same for a value */
    char *first_ = slice(name, 0, (int)(strchr(name, '.') - name));
    if (field_of(written, small_name(first_))) mend_name(at, first_, fmt("this.%s", small_name(first_)));
  }
  if (!d && from == F && isupper((unsigned char)*name)) for (const char *dot = strchr(name, '.'); dot; dot = strchr(dot + 1, '.')) { /* Origin.X, where P Origin=P(4); is a constant */
    char *first_ = slice(name, 0, (int)(dot - name)), *second_ = slice(dot + 1, 0, (int)strcspn(dot + 1, "."));
    if (isupper((unsigned char)*second_) && find_def(from, at, first_, D_CONST, D_CONST)) { mend_second(at, last_part(first_), small_name(second_)); break; }
  }
  if (!d) habit(from, at, name);
  if (!d) fail(from, at, "%s is not defined", name);
  return d;
}
static Def *own_type(File *f, int at, const char *name) { /* the project's own struct or enum of this name: it goes before Task<R> and the others that belong to the language */
  Def *d = f->lib ? 0 : find_def(f, at, name, D_STRUCT, D_ENUM);
  return d && !d->f->lib ? d : 0;
}
static Field *field_of(Def *d, const char *name) { for (int i = 0; i < d->nfields; i++) if (eq(d->fields[i].name, name)) return &d->fields[i]; return 0; }
static bool copy_of(Def *a, Def *b) {
  if (a == b) return true;
  for (int i = 0; i < a->nfrom; i++) if (copy_of(a->origin[i], b)) return true;
  return false;
}
static bool needs_more(Def *t) { /* a function without a body is left to the copies */
  for (int i = 0; i < t->nmembers; i++) if (t->members[i]->k == D_FUNCTION && !t->members[i]->body) return true;
  for (int i = 0; i < t->nfrom; i++) {
    Def *o = t->origin[i];
    for (; o;) { for (int j = 0; j < o->nmembers; j++) { Def *m = member_of(t, o->members[j]->name); if (m && m->k == D_FUNCTION && !m->body) return true; } o = o->nfrom ? o->origin[0] : 0; }
  }
  return false;
}
static Def *common(Def *a, Def *b) { /* the nearest struct that both are, or are copies of */
  if (copy_of(b, a)) return a;
  Def *hit = 0;
  for (int i = 0; i < a->nfrom; i++) {
    Def *c = common(a->origin[i], b);
    if (!c || (hit && copy_of(hit, c))) continue;
    if (hit && !copy_of(c, hit)) return 0;
    hit = c;
  }
  return hit;
}
/* A place declared as Enemy holds its copies too. Which copies a program really keeps like that is written down here: only then
   a call on an Enemy has to look at what the object is (Inst.chooses), and a field may stand somewhere else in it. */
static void mix(Def *place, Def *d) {
  for (int i = 0; i < place->nkept; i++) if (place->kept[i] == d) return;
  if (place == d) return;
  ADD(place->kept, place->nkept, d);
  place->family = d->family = dirty = true;
}
static void all_kept(Def *d, Def ***all, int *n) { /* everything that can stand where d is declared */
  for (int i = 0; i < *n; i++) if ((*all)[i] == d) return;
  if (!needs_more(d)) ADD(*all, *n, d);
  for (int i = 0; i < d->nkept; i++) all_kept(d->kept[i], all, n);
}
static bool is_this(Node *n) { return n->k == N_NAME && eq(n->s, "this"); } /* always just what its function was compiled for */
/* is t what w asks for, or made of copies of it? Boss[] fits a function on Enemy[]. a list that holds null fits too */
static bool adapts(Type *t, Type *w);
static bool adapts_held(Type *t, Type *w) { t = real(t); return adapts(t->k == T_MAYBE ? t->of : t, core(w)) && (t->k == T_MAYBE || real(w)->k != T_MAYBE); }
static bool adapts(Type *t, Type *w) {
  t = real(t);
  w = real(w);
  if (t->k != w->k || t->k == T_OPEN) return false;
  if (t->k == T_STRUCT || t->k == T_ENUM) return copy_of(t->def, w->def);
  if (t->k == T_LIST || t->k == T_SET) return adapts_held(t->of, w->of);
  if (t->k == T_MAP) return adapts_held(t->of, w->of) && adapts(t->key, w->key);
  return equal_type(t, w) || (limited(t) && equal_type(bare(t), w));
}
static bool of_field; /* the types of fields are read: also those of the library may get lists that hold null */
static Type *written_as(Type *t, File *f, Node *n) {
  if (f->lib && !of_field) return t;
  t->from = n;
  t->written = true;
  if (n->nulls) t->of = maybe(t->of);
  return t;
}
static Type *type_of(File *f, Node *n) {
  if (n->k == N_LIST) return written_as(list_of(type_of(f, n->a)), f, n);
  if (n->k == N_FN) {
    Type *t = new_type(T_FN);
    t->of = type_of(f, n->a);
    for (int i = 0; i < n->n; i++) { Type *k = type_of(f, n->kids[i]); ADD(t->in, t->nin, k); }
    return t;
  }
  if (eq(n->s, "Ptr") && n->n < 2) {
    Type *t = new_type(T_PTR);
    if (n->n) t->of = type_of(f, n->kids[0]);
    if (n->n && !c_type(t->of) && !c_struct(t->of) && t->of->k != T_OPEN) fail(f, n->at, real(t->of)->k == T_CHAR ? "C's char is u8, a wide one is u16: Ptr<u8>" : "C knows numbers, bool, Ptr and structs from foreign.CStruct, not %s", tname(t->of));
    if (n->n && eq(n->kids[0]->s ? n->kids[0]->s : "", "int")) fail(f, n->at, "C has an int of 32 bits: write i32, or i64");
    return t;
  }
  int takes = eq(n->s, "Map") || eq(n->s, "Result") ? 2 : eq(n->s, "Set") || eq(n->s, "Task") || eq(n->s, "Channel") ? 1 : 0;
  if (takes && !n->n) { Def *d = own_type(f, n->at, n->s); if (d) return &d->type; }
  if (n->n != takes) fail(f, n->at, takes ? "write %s<%s>" : "%s takes no <%s>", n->s, takes == 2 ? (eq(n->s, "Map") ? "K,V" : "T,E") : takes ? "T" : "...");
  if (takes) {
    Type *t = new_type(eq(n->s, "Map") ? T_MAP : eq(n->s, "Set") ? T_SET : eq(n->s, "Task") ? T_TASK : eq(n->s, "Channel") ? T_CHANNEL : T_RESULT), *a = type_of(f, n->kids[0]);
    if (t->k == T_MAP) { t->key = a; t->of = type_of(f, n->kids[1]); }
    else { t->of = a; if (takes == 2) t->key = type_of(f, n->kids[1]); }
    return t->k == T_SET || t->k == T_CHANNEL || a->k == T_NONE ? t : written_as(t, f, n);
  }
  if (f->lib && isupper((unsigned char)n->s[0]) && !n->s[1]) {
    Type **e = &env[n->s[0] - 'A'];
    if (!*e) *e = new_type(T_OPEN);
    return *e;
  }
  for (int i = 0; i < NUMBERS; i++) if (eq(n->s, numbers[i].name)) return numbers[i].type.w == -64 ? &t_u64 : numbers[i].type.w == 128 ? &t_i128 : numbers[i].type.w ? (Type *)&numbers[i].type : numbers[i].type.k == T_INT ? &t_int : &t_float;
  if (eq(n->s, "void")) return &t_none;
  if (eq(n->s, "bool")) return &t_bool;
  if (eq(n->s, "char")) return &t_char;
  if (eq(n->s, "string")) return &t_text;

  return &lookup(f, n->at, n->s, D_STRUCT, D_ENUM)->type;
}
static Type *type_in(File *f, Def *w, Def *h, Node *te) { /* a type written in w, seen from its copy h */
  Def *keep_w = written, *keep_h = home;
  written = w;
  home = h;
  Type *t = type_of(f, te);
  written = keep_w;
  home = keep_h;
  return t;
}
static void find_origins(Def *d) { /* before anything else: names inside a type may come from its originals */
  if (d->origin || !is_type(d)) return;
  d->origin = need(sizeof(Def *) * (size_t)(d->nfrom + 1));
  written = home = d->outer;
  if (d->limit) {
    Type *b = d->base = type_of(d->f, d->limit->ret);
    if (b->def && b->def->limit && !b->def->base) { find_origins(b->def); written = home = d->outer; }
    if (b == &d->type || b->k == T_LIST || object_type(b) || b->k == T_ENUM || b->k == T_NONE) fail(d->f, d->limit->at, "a condition is for numbers, string, char and bool%s", b->k == T_STRUCT ? fmt(": the fields of %s can have types with conditions", d->limit->ret->s) : "");
    d->type.k = b->k;
    d->type.w = b->w;
    if (limited(b)) d->limit->ret->s = b->def->limit->ret->s; /* Percent from Health: one after the other, see convert */
  }
  for (int i = 0; i < d->nfrom; i++) {
    d->origin[i] = lookup(d->f, d->at, d->from[i], d->k, d->k);
    if (d->origin[i]->limit) fail(d->f, d->at, "%s is a value with a condition: struct %s from %s where ...{}", d->from[i], d->name, d->from[i]);
  }
  written = home = 0;
}
static void resolve_type(Def *d) { /* the fields or cases of d, with those of its originals */
  if (d->state == 2) return;
  if (d->state == 1) fail(d->f, d->at, "%s is a copy of itself", d->name);
  d->state = 1;
  Field *own = d->fields, *all = 0;
  int nown = d->nfields, n = 0;
  int64_t next = 0;
  for (int i = 0; i < d->nfrom; i++) {
    Def *o = d->origin[i];
    resolve_type(o);
    d->data |= o->data;
    for (int j = 0; j < o->nfields; j++) {
      bool twice = false, mine = false;
      for (int m = 0; m < n; m++) twice |= eq(all[m].name, o->fields[j].name);
      for (int m = 0; m < nown; m++) mine |= eq(own[m].name, o->fields[j].name);
      if (twice && !mine) fail(d->f, d->at, "%s comes from two originals: name it here to choose its type, or remove it", o->fields[j].name);
      if (!twice) ADD(all, n, o->fields[j]);
      if (o->fields[j].where && o->fields[j].where->v >= next) next = o->fields[j].where->v + 1;
    }
  }
  for (int i = 0; i < nown; i++) {
    int j = 0;
    while (j < n && !eq(all[j].name, own[i].name)) j++;
    if (own[i].remove) {
      Def *m = 0;
      for (int k = 0; k < d->nfrom && !m; k++) m = member_of(d->origin[k], own[i].name);
      if (j == n && !m) fail(d->f, own[i].at, "%s is not in the original", own[i].name);
      if (j == n) { ADD(d->gone, d->ngone, own[i].name); continue; }
      memmove(all + j, all + j + 1, sizeof *all * (size_t)(n - j - 1));
      n--;
      continue;
    }
    if (d->nfrom && own[i].where) { if (!own[i].numbered) own[i].where->v = j < n ? all[j].where->v : next; if (own[i].where->v >= next) next = own[i].where->v + 1; }
    if (j < n) all[j] = own[i]; else ADD(all, n, own[i]);
  }
  d->fields = all;
  d->nfields = n;
  for (int i = 0; i < d->nmembers; i++) for (int j = 0; j < n; j++) if (eq(d->members[i]->name, all[j].name)) fail(d->f, d->members[i]->at, "%s is already in %s", all[j].name, d->name);
  d->state = 2;
}
static void for_c(File *f, int at, Node *te, Type *t) { /* a type in foreign code */
  if (te && te->s && eq(te->s, "int")) fail(f, at, "C has an int of 32 bits: write i32, or i64");
  if (!c_type(t)) fail(f, at, "C knows numbers, bool and Ptr, not %s%s", tname(t), c_struct(t) ? ": write its fields here one by one" : real(t)->k == T_TEXT ? ": make it a Ptr and give foreign.pointer(foreign.c_string(s)) or wide_string(s)" : "");
}
static void field_types(Def *d) { /* after every type is resolved */
  of_field = true;
  for (int i = 0; i < d->nfields; i++) {
    Field *f = &d->fields[i];
    if (f->te) f->t = type_in(f->by->f, f->by, d, f->te);
    if (f->nsub) { Field *own = need(sizeof *own * (size_t)f->nsub); memcpy(own, f->sub, sizeof *own * (size_t)f->nsub); f->sub = own; }
    for (int j = 0; j < f->nsub; j++) f->sub[j].t = type_in(f->by->f, f->by, d, f->sub[j].te);
  }
  if (d->k == D_ENUM && d->ret) d->type.w = real(type_in(d->f, d->outer, d->outer, d->ret))->w;
  if (from_foreign(d, "CStruct")) for (int i = 0; i < d->nfields; i++) for_c(d->fields[i].by->f, d->fields[i].at, d->fields[i].te, d->fields[i].t);
  of_field = false;
}
static Type *parameter(Def *d, Def *copy, int i) { /* as written. a member function of a copy sees the names of the copy */
  return d->outer && !i ? &d->outer->type : type_in(d->f, d->outer, copy, d->fields[i].te);
}

/* ---------- variables ---------- */
typedef struct { char *name; Type *t; } Known;
static Inst *I;
static Var *vars;
static int nvars;
static Slot **slots;
static int nslots;
static Inst **insts;
static int ninsts;
static int loops;
static Known *soft, *first, *wider; /* of this function: variables that also hold null, what a variable that starts as null becomes, and Enemy for one that is a Boss on some path */
static int nsoft, nfirst, nwider;
/* match(f(x)){Ok(text){all=text;}Err(e){return 1;}} use(all);  all belongs to the block around the match, because every way that goes on gave it a value */
typedef struct { char *name; Node *block; } Lifted; /* a variable that is used in block, behind a statement that gives it its first value further inside */
static Lifted *lifted; /* of this function */
static int nlifted;
typedef struct Here { Node *block; int i; struct Here *up; } Here;
static Here *here; /* the statement that is checked, and those around it */

static bool plain(Type *t) { t = real(t); return t->k != T_NULL && t->k != T_PTR && t->k != T_NONE && t->k != T_OPEN && t->k != T_MAYBE && !is_ref(t); }
static Type *held_function(char *name, Type *t) { /* a variable that is half, and nothing else, needs no place. one that may also be null does */
  if (real(t)->k != T_FN) return t;
  if (real(t)->lib) fail(F, 0, "%s may be null or a function of the library: write a function of your own that calls it", name);
  return real(t)->def && function_type(real(t)->def) ? function_type(real(t)->def) : t;
}
static Slot *slot_for(char *name, Type *t, Node *by) {
  if (real(t)->k == T_NULL) for (int i = 0; i < nfirst; i++) if (eq(first[i].name, name)) { t = first[i].t; break; }
  if (real(t)->k == T_NULL) unsure = true;
  if (real(t)->k == T_STRUCT) for (int i = 0; i < nwider; i++) if (eq(wider[i].name, name) && wider[i].t->k == T_STRUCT && copy_of(real(t)->def, wider[i].t->def)) { mix(wider[i].t->def, real(t)->def); t = wider[i].t; }
  if (real(t)->k == T_FN && real(t)->def) for (int i = 0; i < nwider; i++) if (eq(wider[i].name, name) && wider[i].t->k == T_FN && equal_type(function_type(real(t)->def), wider[i].t)) { t = wider[i].t; break; }
  if (real(t)->k == T_FN && (real(t)->def || real(t)->lib)) for (int i = 0; i < nsoft; i++) if (eq(soft[i].name, name) && equal_type(soft[i].t, held_function(name, t))) { t = held_function(name, t); break; }
  if (plain(t)) for (int i = 0; i < nsoft; i++) if (eq(soft[i].name, name) && equal_type(soft[i].t, t)) { t = maybe(t); break; }
  for (int i = 0; i < nslots; i++) if (slots[i]->by == by && eq(slots[i]->name, name) && equal_type(slots[i]->type, t)) return slots[i];
  Slot *s = need(sizeof *s);
  s->id = nslots;
  s->name = name;
  s->type = t;
  s->by = by;
  ADD(slots, nslots, s);
  return s;
}
static void also_null(char *name, Type *t) { /* this variable holds t or null */
  t = held_function(name, core(t));
  if (!plain(t)) return;
  for (int i = 0; i < nsoft; i++) if (eq(soft[i].name, name) && equal_type(soft[i].t, t)) return;
  Known k = {name, t};
  ADD(soft, nsoft, k);
  again = true;
}
static void becomes(char *name, Type *t) { /* a variable that starts as null turns out to be for t */
  for (int i = 0; i < nfirst; i++) if (eq(first[i].name, name)) return;
  t = held_function(name, t);
  Known k = {name, maybe(t)};
  ADD(first, nfirst, k);
  again = true;
  also_null(name, t);
}
static bool declares(Node *n, const char *name) { /* the variable of a for, a pattern or a [..for..] */
  if (!n) return false;
  if ((n->k == N_FOR || n->k == N_COMP) && eq(n->s, name)) return true;
  if (n->k == N_CASE) for (int i = 0; n->names && i < n->n; i++) if (eq(n->names[i], name)) return true;
  for (int i = 0; n->kids && i < n->n; i++) if (declares(n->kids[i], name)) return true; /* a case has names, no kids */
  return declares(n->a, name) || declares(n->b, name) || declares(n->c, name);
}
static bool gives_first(Node *n, const char *name) { /* does this if or match give the variable a value? */
  if (!n) return false;
  if (n->k == N_SET) return n->a->k == N_NAME && eq(n->a->s, name);
  if (n->k == N_IF) return gives_first(n->b, name) || gives_first(n->c, name);
  if (n->k == N_WHILE || n->k == N_FOR) return gives_first(n->b, name);
  if (n->k == N_ARM) return gives_first(n->b, name);
  if (n->k == N_BLOCK || n->k == N_MATCH) for (int i = 0; i < n->n; i++) if (gives_first(n->kids[i], name)) return true;
  return false;
}
static bool ends(Node *n);
static bool gives_always(Node *n, const char *name) { /* has the variable a value after n, whichever way was taken? */
  if (!n) return false;
  if (ends(n)) return true;
  if (n->k == N_SET) return n->a->k == N_NAME && eq(n->a->s, name);
  if (n->k == N_IF) return gives_always(n->b, name) && gives_always(n->c, name);
  if (n->k == N_MATCH) { for (int i = 0; i < n->n; i++) if (!gives_always(n->kids[i]->b, name)) return false; return n->n > 0; }
  if (n->k == N_BLOCK) for (int i = 0; i < n->n; i++) if (gives_always(n->kids[i], name)) return true;
  return false;
}
static Var *find_var(const char *name) { for (int i = nvars - 1; i >= 0; i--) if (eq(vars[i].name, name)) return &vars[i]; return 0; }
static void add_var(char *name, Slot *s) { Var v = {.name = name, .slot = s}; ADD(vars, nvars, v); }
static Var *snap(void) { Var *s = need(sizeof *s * (size_t)(nvars + 1)); memcpy(s, vars, sizeof *s * (size_t)nvars); return s; }
/* lists that hold something at this place of the code, by the names that lead there: this.items. l.length()>0 was asked, l[i] was read, or something was pushed.
   pop() gives no null then. every call that could take something out of any list makes all of it uncertain again */
static char **filled;
static int nfilled, spills;
static char *way_to(Node *n) {
  if (n->k == N_SOME) n = n->a;
  if (n->value || n->v) return 0;
  if (n->k == N_NAME) return n->slot ? n->s : 0;
  char *to = n->k == N_FIELD && n->field ? way_to(n->a) : 0;
  return to ? fmt("%s.%s", to, n->s) : 0;
}
static bool is_filled(Node *n) { char *w = way_to(n); for (int i = 0; w && i < nfilled; i++) if (eq(filled[i], w)) return true; return false; }
static void fill(Node *n) { char *w = way_to(n); if (w && !is_filled(n)) ADD(filled, nfilled, w); }
static void spill(void) { nfilled = 0; spills++; }
static void spill_way(char *word, bool first) { /* this variable or field gets another value */
  int kept = 0;
  for (int i = 0; i < nfilled; i++) {
    bool on = false;
    for (char *c = filled[i]; c && !on; c = first ? 0 : strchr(c, '.')) { if (*c == '.') c++; size_t n = strlen(word); on = !strncmp(c, word, n) && (!c[n] || c[n] == '.'); }
    if (!on) filled[kept++] = filled[i];
  }
  if (kept < nfilled) spills++;
  nfilled = kept;
}
typedef struct { char **all; int n, spills; } Filled;
static Filled filled_now(void) { Filled f = {need(sizeof(char *) * (size_t)(nfilled + 1)), nfilled, spills}; memcpy(f.all, filled, sizeof(char *) * (size_t)nfilled); return f; }
static void filled_again(Filled f) { nfilled = 0; for (int i = 0; i < f.n; i++) ADD(filled, nfilled, f.all[i]); }
static void filled_after(Filled f) { if (spills == f.spills) filled_again(f); else nfilled = 0; } /* what stood between may have run or not, or often */
static void filled_both(Filled f) { /* two ways lead here */
  int kept = 0;
  for (int i = 0; i < nfilled; i++) for (int j = 0; j < f.n; j++) if (eq(filled[i], f.all[j])) { filled[kept++] = filled[i]; break; }
  nfilled = kept;
}
static Node *length_of(Node *n);
static bool can_spill(Node *n);
static void not_known(Type *t, int at) { if (real(t)->k == T_OPEN) fail(F, at, "nobody knows what this is: nothing is ever put into the [] or Map() that it comes from"); }
static void known_length(Node *c, bool yes) { /* l.length()>0 */
  static const char *ops[] = {"<", "<=", ">", ">=", "==", "!="}, *others[] = {">=", ">", "<=", "<", "!=", "=="}, *turned[] = {">", ">=", "<", "<=", "==", "!="};
  Node *l = length_of(c->a), *k = c->b;
  int op = -1;
  for (int i = 0; i < 6; i++) if (eq(c->s, ops[i])) op = i;
  if (op < 0) return;
  const char *is = yes ? ops[op] : others[op];
  if (!l) { l = length_of(c->b); k = c->a; for (int i = 0; i < 6; i++) if (eq(is, ops[i])) { is = turned[i]; break; } }
  if (!l || k->k != N_INT) return;
  if (eq(is, ">") ? k->v >= 0 : eq(is, ">=") || eq(is, "==") ? k->v >= 1 : eq(is, "!=") && !k->v) fill(l);
}
static void known_(Node *c, bool yes, bool lengths) { /* the condition c turned out to be yes: which variables cannot be null then? */
  if (c->k == N_NOT) { known_(c->a, !yes, lengths); return; }
  if (c->k != N_BIN) return;
  if (eq(c->s, yes ? "&&" : "||")) { known_(c->a, yes, lengths); known_(c->b, yes, lengths); return; }
  if (lengths) known_length(c, yes);
  if (!eq(c->s, yes ? "!=" : "==")) return;
  Node *x = c->a->k == N_NULL ? c->b : c->b->k == N_NULL ? c->a : 0;
  Var *v = x && x->k == N_NAME && !x->value ? find_var(x->s) : 0;
  if (v && v->slot == x->slot) v->some = true;
}
static void known(Node *c, bool yes) { known_(c, yes, !can_spill(c)); }
static bool many(Type *t) { return t->k == T_LIST || t->k == T_MAP || t->k == T_SET; }
static bool single(Type *t) { return t->k == T_INT || t->k == T_FLOAT || t->k == T_BOOL || t->k == T_CHAR || t->k == T_TEXT; }
static void new_var(char *name, Slot *s, int at) { /* a parameter may have the name of a field, a variable may not: forgetting this. would go unnoticed */
  if (find_var(name) || (written && written->k == D_STRUCT && field_of(written, name))) unsure = false; /* whatever it holds */
  if (find_var(name)) fail(F, at, "%s is already a variable here: give this one another name", name);
  if (written && written->k == D_STRUCT && field_of(written, name)) {
    Type *is = core(real(s->type)), *was = core(real(field_of(written, name)->t));
    if (many(is) ? single(was) : single(is) && many(was)) { /* what comes behind it means the variable */
      mend_other_kind(at, name);
      complain(F, at, fmt("%s is a field: write this.%s, or give the variable another name", name, name));
      add_var(name, s);
      return;
    }
    mend_own_copy(at, name);
  }
  if (written && written->k == D_STRUCT && field_of(written, name)) fail(F, at, "%s is a field: write this.%s, or give the variable another name", name, name);
  add_var(name, s);
}

/* ---------- values ---------- */
static Type *check(Node *n);
static void check_block(Node *n);
static void check_statement(Node *n);
/* Vec2{float x;float y;}: when no line changes a field of one, and none destroys one, nobody can see whether two places hold the same one or each its own */
static int flat_def(Def *d);
static int flat_size(Type *t) { /* the bytes in a place that holds t. 0: it holds an object or a text */
  int more = real(t)->k == T_MAYBE ? 8 : 0;
  t = core(t);
  if (huge(t)) return 16 + more;
  if (t->k == T_INT || t->k == T_FLOAT || t->k == T_BOOL || t->k == T_CHAR || (t->k == T_ENUM && !t->def->data)) return 8 + more;
  return in_place(t) ? flat_def(t->def) + more : 0;
}
static int flat_def(Def *d) {
  int all = 0;
  for (int i = 0; i < d->nfields; i++) {
    Field *f = &d->fields[i];
    int one = d->k == D_STRUCT ? flat_size(f->t) : 8;
    for (int j = 0; j < f->nsub; j++) { int s = flat_size(f->sub[j].t); if (!s) return 0; one += s; }
    if (!one || f->remove) return 0;
    all = d->k == D_STRUCT ? all + one : one > all ? one : all;
  }
  return all;
}
static void find_flat(void) {
  for (int i = 0; i < ndefs; i++) for (int j = 0; defs[i]->origin && j < defs[i]->nfrom; j++) if (defs[i]->origin[j]) defs[i]->changed = defs[i]->origin[j]->changed = true; /* one of them can stand where the other is declared */
  for (bool more = true; more; ) {
    more = false;
    for (int i = 0; i < ndefs; i++) {
      Def *d = defs[i];
      if (d->flat || d->changed || d->f->lib || d->limit || d->nkept || !(d->k == D_STRUCT || (d->k == D_ENUM && d->data)) || needs_more(d)) continue;
      int size = flat_def(d);
      if (size && size <= 64) d->flat = more = true;
    }
  }
}
static void not_flat_(Type *t, int line) {
  t = core(t);
  if (t->k != T_STRUCT && t->k != T_ENUM) return;
  t->def->changed = true;
  if (!t->def->flat) return;
  if (getenv("FRACTAL_WHY")) fprintf(stderr, "%s is an object: compiler line %d, %s\n", t->def->name, line, F ? F->path : "");
  t->def->flat = false;
  dirty = true;
  for (int i = 0; i < ndefs; i++) if (defs[i]->flat && !flat_def(defs[i])) not_flat_(&defs[i]->type, line);
}
#define not_flat(t) not_flat_(t, __LINE__)
static Type *there(Node **p) { /* the program stops here if it is null */
  Node *s = node(0, N_SOME, (*p)->at);
  s->a = *p;
  s->t = real((*p)->t)->of;
  *p = s;
  return s->t;
}
static bool null_or_flat(Type *t) { return real(t)->k == T_MAYBE && in_place(core(t)); }
/* n is used, not only passed on: from here on it is not null. the program stops if it was */
static Type *used(Node **p) {
  Node *n = *p;
  Type *t = real(n->t);
  if (t->k == T_NONE) fail(F, n->at, "this gives no value");
  if (t->k == T_NULL) fail(F, n->at, "null is used here");
  if (t->k != T_MAYBE) return n->t;
  if (in_place(core(t))) { not_flat(t); return n->t; } /* an object may be null here: it has to be one */
  return there(p);
}
static Type *checked(Node **p) { check(*p); return real(null_or_flat((*p)->t) ? there(p) : (*p)->t); } /* a field of it is asked for */
static Type *value(Node **p) { check(*p); return used(p); }
static void number(Node *n) {
  if (real(n->t)->k == T_CHAR) fail(F, n->at, "a char is not a number: c.code()");
  if (real(n->t)->k == T_OPEN) fail(F, n->at, "nothing says yet what this is: up to here nothing was put into the list or Map it comes from");
  if (!numeric(n->t)) fail(F, n->at, "expected a number but this is %s", tname(n->t));
}
static void only(Node *n, Type *t) {
  if (real(n->t)->k == T_INT && real(t)->k == T_INT) return;
  if (n->k == N_CHAR && real(t)->k == T_TEXT) mend_char(n->at);
  if (n->k == N_TEXT && real(t)->k == T_CHAR) mend_text_char(n->at);
  if (n->k != N_CHAR && core(n->t)->k == T_CHAR && real(t)->k == T_TEXT) mend_letter(n);
  if (n->k != N_CHAR && core(n->t)->k == T_CHAR && real(t)->k == T_INT) mend_letter_code(n);
  if (real(t)->k == T_BOOL) mend_truth(n);
  if (!same(n->t, t)) fail(F, n->at, real(n->t)->k == T_FLOAT && real(t)->k == T_INT ? "expected %s but this is %s: math.floor(x) or math.round(x)" : "expected %s but this is %s", tname(t), tname(n->t));
}
static bool fits_function(Node *n, Type *w);
/* may this value be stored where want is declared? */
static bool error_fits(Type *place, Type *t) { /* the error of a try goes on as this one */
  Type *w = core(place), *e = core(t);
  if (w->k != T_STRUCT || e->k != T_STRUCT || w->def == e->def || !copy_of(e->def, w->def)) return same(place, t);
  mix(w->def, e->def);
  return true;
}
static bool made_here(Node *n) { /* [a,b], [[a],[b]], [x*y for x in xs]: nobody else has it */
  if (n->k == N_COMP) return core(n->a->t)->k == T_INT || made_here(n->a);
  if (n->k != N_LIST) return false;
  for (int i = 0; i < n->n; i++) if (core(n->kids[i]->t)->k != T_INT && !made_here(n->kids[i])) return false;
  return true;
}
static void fits(Node *n, Type *want, const char *where) {
  Type *t = real(n->t), *w = real(want), *t0 = n->t;
  if (n->k == N_CHAR && core(w)->k == T_TEXT) mend_char(n->at);
  else if (core(n->t)->k == T_CHAR && core(w)->k == T_TEXT) mend_letter(n);
  if (n->k == N_TEXT && core(w)->k == T_CHAR) mend_text_char(n->at);
  if (t->k == T_NONE) fail(F, n->at, "this gives no value");
  if (t->k == T_NULL && (is_ref(w) || w->k == T_PTR || w->k == T_MAYBE || w->k == T_NULL || w->k == T_OPEN)) return;
  if (t->k == T_NULL && in_place(w)) { not_flat(w); return; }
  if (t->k == T_NULL) fail(F, n->at, "%s cannot be null", where);
  if (w->k == T_MAYBE) { want = w->of; w = real(want); }
  if (t->k == T_MAYBE) t0 = t = real(t->of);
  if (limited(w)) w = real(want = bare(want)); /* the condition is looked at when the value goes there */
  if (limited(t)) t = real(t0 = bare(t0));
  if (numeric(t) && numeric(w)) { if (t->k == T_FLOAT && w->k == T_INT) loosen(want, &t_float); return; }
  if (t->k == T_STRUCT && w->k == T_STRUCT && t->def != w->def) {
    Def *c = common(t->def, w->def);
    if (c && (c == w->def || loosen(want, &c->type))) { mix(c, t->def); return; }
  }
  if (w->k == T_FN && t->k == T_FN) { if (!fits_function(n, w)) fail(F, n->at, "%s needs %s but this is %s", where, tname(w), tname(t)); return; }
  cutting = made_here(n);
  bool same_ = same(t0, want);
  cutting = false;
  if (same_) return;
  if (numeric(t) && w->k == T_STRUCT && w->def->f->lib && eq(w->def->name, "Duration")) fail(F, n->at, "%s needs a Duration: write time.seconds(5) or time.milliseconds(500)", where);
  if (adapts(t, w) && t->k != T_ENUM) fail(F, n->at, "%s needs %s but this is %s, and others may use it as that: give a new one, [x for x in xs]", where, tname(w), tname(t));
  if (w->k == T_BOOL && !F->lib && takes_out(n)) mend_taken(n);
  if (w->k == T_INT && !w->w && t->k == T_CHAR && !F->lib) mend_as_code(n);
  fail(F, n->at, "%s needs %s but this is %s", where, tname(w), tname(t));
}
/* a field, a parameter or a result that is given null holds null from now on */
static bool keep(Node *n, Type **place, const char *where) {
  Type *t = real(n->t);
  bool more = (t->k == T_NULL || t->k == T_MAYBE) && plain(*place);
  if (more) *place = maybe(*place);
  fits(n, *place, where);
  return more;
}
static bool keep_field(Node *n, Field *f) {
  if (!from_foreign(f->by, "CStruct")) return keep(n, &f->t, f->name);
  if (real(n->t)->k == T_NULL && real(f->t)->k != T_PTR) fail(F, n->at, "%s is a number of C and cannot be null", f->name);
  fits(n, f->t, f->name);
  return false;
}
/* a value goes into a list, a Map or a Result. null makes it one that holds null */
typedef struct { Slot *slot; Node *n; } Whole;
static Whole *wholes; /* x=0; the lines that give a variable a whole number */
static int nwholes;
static bool plain_whole(Type *t) { t = real(t); return t->k == T_INT && !t->w; }
static void mend_both_ways(Var *v) { /* sum=0;for(p in prices){sum+=p;} sum=0.0; a whole number that was read as one before, x/2, stays, and it is a mistake as before */
  Node *by = v->slot->by;
  if ((by && by->k != N_SET) || !v->was || (core(v->was)->k == T_FLOAT) == (core(v->slot->type)->k == T_FLOAT)) return;
  for (int i = 0; i < nslots; i++) {
    Slot *s = slots[i];
    if (s->by != by || !eq(s->name, v->name) || !plain_whole(s->type) || s->reads) continue;
    for (int k = 0; k < nwholes; k++) if (wholes[k].slot == s) mend_in_float(wholes[k].n->b);
  }
}
typedef struct { Type *list; Node *n; File *f; } Entry;
static Entry *entries, *floats_; /* entries: the first whole number that went into a list or a Map. floats_: float[] xs=...; */
static int nentries, nfloats;
static void keep_in(Node *n, Type *list, const char *where) {
  Type *t = real(n->t);
  if ((t->k == T_NULL || t->k == T_MAYBE) && !holds_null(list)) { if (in_place(core(real(list)->of))) { not_flat(real(list)->of); return; } fail(F, n->at, "%s was made by the library and cannot hold null: make a new one, [x for x in xs]", where); }
  fits(n, real(list)->of, where);
  Entry e = {real(list), n, F};
  for (int i = nentries; i-- > 0 && i > nentries - 64;) if (entries[i].list == e.list) return;
  if (!F->lib) ADD(entries, nentries, e);
}
static Node *whole_in(Node *n, File **f, int deep) { /* xs=[1,2]; the 1. xs=[];xs.push(n); this n. 0: nobody can say which one */
  if (!n || !n->t || deep > 8) return 0;
  Type *t = core(n->t);
  if (t->k == T_INT) return n;
  if (t->k != T_LIST && t->k != T_MAP) return 0;
  if (n->k == N_COMP) return whole_in(n->a, f, deep + 1);
  if (t->written) return 0;
  for (int i = 0; i < nentries; i++) if (real(entries[i].list) == t) { *f = entries[i].f; Node *in = whole_in(entries[i].n, f, deep + 1); if (in) return in; }
  return 0;
}
static bool still_whole(void) { /* float[] xs=[1,2]; the type goes, and 1.0 says it as well. all of the program is checked, and it has no other mistake */
  bool any = false;
  for (int i = 0; i < nfloats; i++) {
    Node *n = floats_[i].n;
    Type *t = core(n->b->t);
    for (int deep = 0; (t->k == T_LIST || t->k == T_MAP) && t->of && deep < 8; deep++) t = core(t->of);
    File *f = floats_[i].f;
    if (mend_int_list(floats_[i].f, n, t)) { any = true; continue; }
    Node *in = t->k == T_INT ? whole_in(n->b, &f, 0) : 0;
    any = true;
    if (t->k == T_INT && !in) { complain(floats_[i].f, n->b->at, fmt("%s is written with float but what it gets has the type %s: [1.0*x for x in xs]", n->a->s, tname(n->b->t))); continue; }
    if (in) { F = f; mend_in_float(in); }
    F = floats_[i].f;
    mend_no_type(n);
    complain(F, (int)n->v, fmt("a variable is written without a type: %s=...;", n->a->s));
  }
  return any;
}
static Type *element(Node *n) { /* what for gives */
  Type *t = real(n->t);
  if (n->k == N_RANGE) return &t_int;
  if (t->k == T_LIST || t->k == T_SET || t->k == T_CHANNEL) return wide(t->of);
  if (t->k == T_MAP) return wide(t->key);
  if (t->k == T_TEXT) return &t_char;
  not_known(t, n->at);
  fail(F, n->at, "cannot go through %s", tname(t));
}

static void field_in_all(Node *n, Def *d, Field *f) { /* x.hp of an Enemy that may be a Boss */
  Def **all = 0;
  int count = 0;
  all_kept(d, &all, &count);
  for (int i = 0; i < count; i++) {
    if (all[i] == d) continue;
    Field *g = field_of(all[i], f->name);
    if (!g) fail(F, n->at, "%s has no field %s, and a %s is kept as %s", all[i]->name, f->name, all[i]->name, d->name);
    if (real(f->t)->k == T_MAYBE && plain(g->t)) { g->t = maybe(g->t); dirty = true; }
    if (real(g->t)->k == T_MAYBE && plain(f->t)) { f->t = maybe(f->t); dirty = true; }
    Type *a = core(f->t), *b = core(g->t);
    if (!same(a, b)) fail(F, n->at, "%s is %s in %s but %s in %s, and a %s is kept as %s", f->name, a->def ? full_name(a->def) : tname(a), d->name, b->def ? full_name(b->def) : tname(b), all[i]->name, all[i]->name, d->name);
  }
}

/* ---------- calls ---------- */
/* a function whose result is Enemy but that always gives back a Boss, gives a Boss */
typedef struct { Def *d; Type **pt; Type *rt, *declared; } Gives;
static Gives *gives;
static int ngives;
static Inst **met; /* the calls of the function being checked */
static int nmet;
static bool same_values(Def *d, Type **a, Type **b) { for (int j = 0; j < d->nfields; j++) if (!alike(a[j], b[j])) return false; return true; }
static Inst *instance(Def *d, Type **pt, Type **e, bool chooses) { /* write.c gives it a number when it is really called */
  Inst *n = need(sizeof *n);
  n->d = d;
  n->chooses = chooses;
  n->pt = pt;
  n->env = e;
  n->f = F->lib && I ? I->f : F;
  Type **keep_env = env;
  env = e;
  n->rt = d->ret ? type_in(d->f, d->outer, d->outer ? core(pt[0])->def : 0, d->ret) : &t_none;
  for (int i = 0; i < ngives; i++) if (gives[i].d == d && !chooses && same_values(d, gives[i].pt, pt)) n->rt = gives[i].rt;
  if (d->null) n->rt = maybe(n->rt);
  env = keep_env;
  ADD(met, nmet, n);
  return n;
}
static bool asks_null(Node *n, const char *name) { /* somewhere in n there is name==null or name!=null */
  if (!n) return false;
  if (n->k == N_BIN && n->a && n->b && ((n->a->k == N_NAME && n->b->k == N_NULL && eq(n->a->s, name)) || (n->b->k == N_NAME && n->a->k == N_NULL && eq(n->b->s, name)))) return true;
  for (int i = 0; i < n->n && n->kids; i++) if (asks_null(n->kids[i], name)) return true;
  return asks_null(n->a, name) || asks_null(n->b, name) || asks_null(n->c, name) || asks_null(n->d, name);
}
static bool takes_null(Def *d, int i) { /* a function of the library takes null only where it looks for it */
  Field *f = &d->fields[i];
  if (!f->asks) f->asks = asks_null(d->body, f->name) ? 2 : 1;
  return f->asks == 2;
}
/* void fill(int[] xs){xs.push(3);} changes what it gets: fill(DAYS) of a constant would be lost. known when all is checked, see constants_stay() */
typedef struct { Def *d, *to; int i, j, at; File *f; char *name; bool one; } Given; /* the parameter i of d gets the parameter j of to, or (to is 0) the constant name. one: it is that itself */
static Given *givens;
static int ngivens;
typedef struct { Def *d; int i; } Altered;
static Altered *altereds;
static int naltereds;
enum { RENEWED = 1 << 20 }; /* xs=xs.clone(); in the function: what it changes then may be its own */
static bool alters(Def *d, int i) { if (i < RENEWED && alters(d, i | RENEWED)) return false; for (int k = 0; k < naltereds; k++) if (altereds[k].d == d && altereds[k].i == i) return true; return false; }
static void altered(Def *d, int i) { if (!alters(d, i)) { Altered a = {d, i}; ADD(altereds, naltereds, a); } }
static Node *begin_of(Node *n) { while ((n->k == N_FIELD || n->k == N_INDEX) && !n->value && n->a) n = n->a; return n; }
static int which_parameter(Node *n) { /* of the function that is checked. -1: it is none */
  if (!I || !(n->k == N_NAME || n->k == N_SOME) || !n->slot) return -1;
  for (int i = 0; i < I->d->nfields && i < nvars; i++) if (vars[i].slot == n->slot && eq(vars[i].name, I->d->fields[i].name)) return i;
  return -1;
}
static void given_to(Node *n, Def *d, int i) { /* n is the value of the parameter i of d */
  Node *b = begin_of(n);
  int j = b->value ? -1 : which_parameter(b);
  if (!n->t || !is_ref(n->t) || (!b->value && j < 0) || (b->value && F->lib)) return;
  Given g = {d, b->value ? 0 : I->d, i, j, b->at, F, b->s, b == n};
  for (int k = 0; k < ngivens; k++) if (givens[k].d == d && givens[k].i == i && givens[k].to == g.to && (g.to ? givens[k].j == j : givens[k].f == F && givens[k].at == g.at)) return;
  ADD(givens, ngivens, g);
}
static bool constants_stay(void) { /* true: one does not, and it is told */
  bool more = true, bad = false;
  while (more) {
    more = false;
    for (int k = 0; k < ngivens; k++) if (givens[k].to && alters(givens[k].d, givens[k].i) && !alters(givens[k].to, givens[k].j)) { altered(givens[k].to, givens[k].j); more = true; }
  }
  for (int k = 0; k < ngivens; k++) if (!givens[k].to && alters(givens[k].d, givens[k].i)) {
    bad = true;
    F = givens[k].f;
    complain(F, givens[k].at, fmt("%s is a constant and never changes, and %s changes it: x=%s; is one of your own", givens[k].name, givens[k].d->name, givens[k].name));
  }
  return bad;
}
static Type *call_this(Node *n, Def *d, bool chooses) { /* just this function */
  mention(F, n->at, d->f, d->at, false);
  int hidden_ = d->outer ? 1 : 0;
  Def *copy = hidden_ ? core(n->kids[0]->t)->def : 0;
  if (d->f->lib && eq(d->f->path, "std/string/split.fractal") && n->n == 3) fail(F, n->at, "split takes only what stands between, and gives all the parts: at=s.find(\"=\"); s[0..at] s[at+1..s.length()]");
  if (n->n != d->nfields) fail(F, n->at, "%s%s takes %d values but got %d", copy && copy->family ? fmt("%s.", copy->name) : "", d->name, d->nfields - (hidden_ | n->i), n->n - (hidden_ | n->i));
  if (!d->body && !chooses) fail(F, n->at, "%s has no body%s", d->name, d->outer ? fmt(": write it in %s", tname(core(n->kids[0]->t))) : "");
  Type **pt = need(sizeof *pt * (size_t)(n->n + 1)), **keep_env = env, **mine = 0;
  bool lib = d->f->lib;
  if (lib) mine = need(26 * sizeof *mine);
  for (int i = 0; i < n->n; i++) {
    if (lib) env = mine;
    Type *w = parameter(d, copy, i);
    env = keep_env;
    Type *t = real(n->kids[i]->t);
    if ((lib || (hidden_ && !i)) && t->k == T_MAYBE && w->k != T_OPEN && !((!hidden_ || i) && takes_null(d, i))) t = real(hidden_ && !i && in_place(core(t)) ? there(&n->kids[i]) : used(&n->kids[i]));
    pt[i] = w;
    if (real(w)->k != T_OPEN && !equal_type(t, w) && adapts(t, w)) pt[i] = t;
    else keep(n->kids[i], &pt[i], d->fields[i].name);
    if (real(w)->k == T_FN && (t->def || t->lib)) pt[i] = t;
  }
  if (lib) for (int i = 0; i < n->n; i++) if (object_type(real(pt[i])) && !equal_type(n->kids[i]->t, pt[i])) fits(n->kids[i], pt[i], d->fields[i].name); /* T turned out to hold null */
  n->inst = instance(d, pt, mine, chooses);
  for (int i = 0; i < n->n; i++) given_to(n->kids[i], d, i);
  n->inst->at = F->lib && I ? I->at : n->at;
  Type *rt = n->inst->rt;
  if (lib && rt->k == T_LIST) made_by(rt, n);
  return wide(rt);
}
static void not_constant(Node *n);
static Type *call_def(Node *n, Def *d) { /* x.f(...) is the function that x has */
  if (d->f->lib && n->i && eq(d->name, "sort_by")) {
    not_constant(n->kids[0]);
    if (n->n == 2 && n->kids[1]->t && real(n->kids[1]->t)->k == T_FN) mend_sorted(n), fail(F, n->at, "sort_by takes one key for each element: write cards.sort_by([card.price for card in cards])");
  }
  if (!d->outer || !n->n || (core(n->kids[0]->t)->k != T_STRUCT && core(n->kids[0]->t)->k != T_ENUM)) return call_this(n, d, false);
  Def *copy = core(n->kids[0]->t)->def, *own = member_of(copy, d->name);
  if (own && own->k == D_FUNCTION) d = own;
  return call_this(n, d, !is_this(n->kids[0]) && (copy->nkept || !d->body));
}
#include "library.c"
static bool can_spill(Node *n) {
  if (!n) return false;
  if (n->k == N_CALL && (n->inst || n->foreign || !n->v || library[n->v - 1].changes)) return true;
  for (int i = 0; i < n->n; i++) if (can_spill(n->kids[i])) return true;
  return can_spill(n->a) || can_spill(n->b) || can_spill(n->c);
}
#include "pattern.c"
/* a function by name, given where w is wanted: called with the values w gives, it must give what w gives */
static Node *imagined_call(Type *t, Type *w, int at) {
  Node *c = node(0, N_CALL, at);
  c->s = t->def ? t->def->name : (char *)library[t->lib - 1].name;
  for (int i = 0; i < w->nin; i++) { Node *k = node(0, N_KNOWN, at); k->t = w->in[i]; ADD(c->kids, c->n, k); }
  c->t = t->def ? call_def(c, t->def) : check_built(c, t->lib - 1);
  return c;
}
static bool fits_function(Node *n, Type *w) {
  Type *t = real(n->t);
  if (!t->def && !t->lib) return same(t, w);
  Type *r = imagined_call(t, w, n->at)->t;
  return same(w->of, r) || (numeric(w->of) && numeric(r));
}
static Type *written_type(Def *d) { /* of a function: void(Enemy,int) */
  Type *t = new_type(T_FN), *of = d->ret ? type_in(d->f, d->outer, d->outer, d->ret) : &t_none;
  t->of = d->null ? maybe(of) : of;
  for (int i = 0; i < d->nfields; i++) { Type *p = parameter(d, d->outer, i); ADD(t->in, t->nin, p); }
  return t;
}
static Type *function_type(Def *d) { return d->f->lib ? 0 : written_type(d); }
static Type *function_value(Node *n, char *name) {
  Type *t = new_type(T_FN);
  int b = built(F, name);
  if (b >= 0) { t->lib = b + 1; return t; }
  t->def = hidden(F, name) ? 0 : find_def(F, n->at, name, D_FUNCTION, D_FUNCTION);
  return t->def ? t : 0;
}

/* ---------- expressions ---------- */
static Field *find_case(File *f, int at, char *path, Def **owner);
static char *outside(Node *n) { /* the text of a.b.C when it starts with a codespace or a type, not with a variable */
  Node *root = n;
  while (root->k == N_FIELD) root = root->a;
  return root->k == N_NAME && !find_var(root->s) ? path_text(n) : 0;
}
static bool a_literal(Node *n) { return n->k == N_INT || n->k == N_FLOAT || n->k == N_TEXT || n->k == N_CHAR; }
static Node *anew(Node *n) { /* the value of a constant for one place: what is in it has its own variables and lives as long as it does there. numbers and texts have nothing of the kind */
  if (!n || a_literal(n)) return n;
  Node *x = need(sizeof *x);
  *x = *n;
  bool plain = n->k == N_LIST;
  for (int i = 0; i < n->n && plain; i++) plain = n->kids && n->kids[i] && a_literal(n->kids[i]);
  if (plain) return x;
  x->a = anew(n->a);
  x->b = anew(n->b);
  x->c = anew(n->c);
  x->d = anew(n->d);
  if (n->n && n->kids) { x->kids = need(sizeof *x->kids * (size_t)n->n); for (int i = 0; i < n->n; i++) x->kids[i] = anew(n->kids[i]); }
  return x;
}
static Type *constant(Node *n, char *name) {
  Def *d = lookup(F, n->at, name, D_CONST, D_CONST), *keep_w = written, *keep_h = home;
  Type *t = type_in(d->f, d->outer, d->outer, d->ret);
  Node *value = anew(d->body);
  n->value = need(sizeof *n);
  *n->value = *value;
  File *keep_file = F;
  F = d->f;
  written = home = d->outer;
  if (limited(t)) fail(F, d->at, "a constant never changes, so it needs no condition: write %s %s=...;", tname(bare(t)), d->name);
  check(n->value);
  fits(n->value, t, d->name);
  F = keep_file;
  written = keep_w;
  home = keep_h;
  return wide(t);
}
static void not_constant(Node *n) { /* this is going to change n or something in it */
  while ((n->k == N_FIELD || n->k == N_INDEX) && !n->value && n->a) n = n->a;
  if (n->value && is_ref(n->t)) fail(F, n->at, "%s is a constant and never changes: x=%s; is one of your own", n->s, n->s);
  int i = n->value ? -1 : which_parameter(n);
  if (i >= 0) altered(I->d, i);
}
static Field *find_case(File *f, int at, char *path, Def **owner) { /* Circle or Shape.Circle */
  char *name = last_part(path);
  Field *hit = 0;
  if (name > path) {
    *owner = find_def(f, at, slice(path, 0, (int)(name - path) - 1), D_ENUM, D_ENUM);
    hit = *owner ? field_of(*owner, name) : 0;
    mention_field(f, at, hit, false);
    return hit;
  }
  Def **all = 0;
  int n = 0;
  for (Def *s = written, *h = home; s && !n; s = s->outer, h = s) { /* the enums of this struct first, then the project, then the library */
    Def *t = h ? h : s;
    if (t->k == D_ENUM && field_of(t, name)) ADD(all, n, t);
    for (int i = 0; i < ndefs && !n; i++) if (defs[i]->k == D_ENUM && defs[i]->outer && member_of(t, defs[i]->name) == defs[i] && field_of(defs[i], name)) ADD(all, n, defs[i]);
  }
  for (int pass = 0; pass < 2 && !n && !(pass && own_type(f, at, name)); pass++) for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_ENUM && defs[i]->f->lib == (f->lib ? !pass : pass) && field_of(defs[i], name)) ADD(all, n, defs[i]);
  if (n > 1) fail(f, at, "%s is a case of %s and of %s: write %s.%s", name, full_name(all[0]), full_name(all[1]), all[0]->outer ? fmt("%s.%s", all[0]->outer->name, all[0]->name) : all[0]->name, name);
  if (n) { *owner = all[0]; hit = field_of(all[0], name); }
  mention_field(f, at, hit, false);
  return hit;
}
static void give(Node *n, Field *all, int count, const char *what, Type *from, Def *says) { /* the values of a struct or a case. what is left out is null */
  if (n->v) n->n = n->i; else { n->v = 1; n->i = n->n; }
  int given = n->n;
  for (int i = 0; i < given; i++) check(n->kids[i]);
  if (from) for (int j = 0; j < count; j++) { /* ..x */
    bool mine = !field_of(from->def, all[j].name) || (says && !field_of(says, all[j].name));
    for (int i = 0; i < given; i++) mine |= eq(n->names[i], all[j].name);
    if (mine) continue;
    Node *f = node(0, N_FIELD, n->a->at);
    f->a = n->d = n->d ? n->d : node(0, N_KNOWN, n->a->at);
    n->d->t = from;
    f->s = all[j].name;
    check(f);
    int k = n->n;
    ADD(n->names, k, f->s);
    ADD(n->kids, n->n, f);
  }
  for (int i = 0; i < n->n; i++) {
    Field *f = 0;
    for (int j = 0; j < count; j++) if (eq(all[j].name, n->names[i])) f = &all[j];
    if (!f) {
      Buf has = {0};
      for (int j = 0; j < count; j++) put(&has, fmt("%s%s", j ? ", " : ": ", all[j].name));
      fail(F, n->kids[i]->at, "%s has no field %s%s", what, n->names[i], has.n ? has.p : "");
    }
    for (int j = 0; j < i; j++) if (eq(n->names[j], n->names[i])) fail(F, n->kids[i]->at, "%s is given twice", n->names[i]);
    if (listening && i < given) mention_field(F, first_at(n->kids[i], n->kids[i]->at), f, true);
    if (keep_field(n->kids[i], f)) dirty = true;
  }
  Buf left = {0};
  for (int i = 0; i < count; i++) {
    bool there = !plain(all[i].t);
    for (int j = 0; j < n->n; j++) there |= eq(n->names[j], all[i].name);
    bool named_ = false;
    for (int j = 0; j < n->n; j++) named_ |= eq(n->names[j], all[i].name);
    if (!named_ && all[i].preset) put(&left, fmt("%s%s:%s", left.n ? "," : "", all[i].name, all[i].preset));
    if (!there && !from_foreign(all[i].by, "CStruct")) { all[i].t = maybe(all[i].t); dirty = true; } /* in C: 0 */
  }
  if (left.n) { mend_left_out(n->at, left.p); fail(F, n->at, "a field has no value in the struct: give it here, %s(%s)", what, left.p); }
}
static Type *check_foreign(Node *n, Def *d) { /* a call of a C function */
  if (!in_raw) fail(F, n->at, "%s.%s is a C function: call it in raw{...}", d->outer->name, d->name);
  if (n->n != d->nfields - 1) fail(F, n->at, "%s takes %d values but got %d", d->name, d->nfields - 1, n->n);
  for (int i = 0; i < n->n; i++) {
    Field *f = &d->fields[i + 1];
    Type *t = check(n->kids[i]), *w = type_in(d->f, d->outer, d->outer, f->te);
    for_c(d->f, f->at, f->te, w);
    if (real(t)->k == T_MAYBE) used(&n->kids[i]);
    if (real(t)->k == T_NULL && real(w)->k != T_PTR) fail(F, n->kids[i]->at, "%s cannot be null", f->name);
    if (real(w)->k == T_PTR && core(t)->k != T_PTR && core(t)->k != T_NULL) fail(F, n->kids[i]->at, "%s needs %s: write foreign.pointer(%s)", f->name, tname(w), core(t)->k == T_TEXT ? (real(w)->of && real(real(w)->of)->w == -16 ? "foreign.wide_string(s)" : "foreign.c_string(s)") : "x");
    fits(n->kids[i], w, f->name);
  }
  n->foreign = d;
  if (!d->ret) return &t_none;
  Type *r = type_in(d->f, d->outer, d->outer, d->ret);
  if (real(r)->k != T_NONE) for_c(d->f, d->at, d->ret, r);
  return wide(r);
}
static Def *c_function(Node *n, char *name) {
  if (n->foreign) return n->foreign;
  Def *d = name && strchr(name, '.') ? find_def(F, n->at, name, D_FUNCTION, D_FUNCTION) : 0;
  return d && d->outer && from_foreign(d->outer, "Library") ? d : 0;
}
static Def unknown; /* what is written was not looked at yet */
static bool narrowed(void) { /* this body is checked for a call with a Boss where it says Enemy: what it says of an Enemy is right for every call, and is checked as written too */
  for (int i = I && I->d->outer; I && !I->d->f->lib && i < I->d->nfields; i++) if (!equal_type(real(I->pt[i]), real(parameter(I->d, I->d->outer ? core(I->pt[0])->def : 0, i)))) return true;
  return false;
}
static void was_static(Node *n, char *of);
static Type *check_build(Node *n) {
  Def *c_ = n->n ? 0 : c_function(n, n->s);
  if (c_) { n->k = N_CALL; return check_foreign(n, c_); } /* User32.GetMessagePos() */
  char *name = last_part(n->s);
  if (!n->n && !n->a && !F->lib && name > n->s + 1) { /* Point.Zero(), a static function without parameters */
    Node one = *n;
    one.s = name;
    was_static(&one, slice(n->s, 0, (int)(name - n->s) - 1));
  }
  if ((eq(name, "Map") || eq(name, "Set") || eq(name, "Channel")) && !own_type(F, n->at, name)) {
    if (n->n) fail(F, n->at, eq(name, "Set") ? "a Set starts empty: s=Set(); s.add(v);" : eq(name, "Map") ? "a Map starts empty: m=Map(); m.put(key,value);" : "a Channel starts empty: c=Channel(); c.send(value);");
    Type *t = new_type(eq(name, "Map") ? T_MAP : eq(name, "Set") ? T_SET : T_CHANNEL);
    if (t->k == T_MAP) t->key = open_type(0);
    t->of = open_type(n);
    if (t->k == T_MAP) made_by(t, n);
    return opened(n, t);
  }
  if (eq(name, "Ok") || eq(name, "Err")) {
    if (n->n != 1) fail(F, n->at, "%s(value) holds one value", name);
    check(n->kids[0]);
    bool ok = eq(name, "Ok");
    if (!ok && real(n->kids[0]->t)->k == T_NULL) fail(F, n->kids[0]->at, "an Err says what went wrong: null says nothing");
    if (!ok) used(&n->kids[0]);
    Type *t = new_type(T_RESULT), *held = open_type(n), *a = real(n->kids[0]->t);
    t->of = ok ? held : new_type(T_OPEN);
    t->key = ok ? new_type(T_OPEN) : held;
    made_by(t, n);
    if (ok && (a->k == T_NULL || a->k == T_MAYBE)) holds_null(t);
    if (held->of) fits(n->kids[0], held, name);
    else if (a->k != T_NULL) held->of = a->k == T_MAYBE ? a->of : n->kids[0]->t;
    return t;
  }
  Def *d = find_def(F, n->at, n->s, D_STRUCT, D_STRUCT), *owner = 0;
  if (d && d->f->lib && !F->lib && !n->a && written && written->k == D_STRUCT && find_var("this")) { /* class Animal{string Sound();string Say()=>Sound();}: its own function, and not the Sound of the library */
    Def *own = member_of(written, small_name(n->s));
    if (own && own->k == D_FUNCTION) mend_name(n->at, n->s, fmt("this.%s", small_name(n->s))), fail(F, n->at, "%s belongs to %s: write this.%s(...)", small_name(n->s), written->name, small_name(n->s));
  }
  if (!d && !F->lib && !n->a && !n->v && !strchr(n->s, '.') && find_def(F, n->at, small_name(n->s), D_FUNCTION, D_FUNCTION)) { /* End(3) of the project, where io.IoError and window.Key have an End */
    int many = 0;
    for (int i = 0; i < ndefs; i++) if (defs[i]->k == D_ENUM && field_of(defs[i], n->s)) many += defs[i]->f->lib ? 1 : -100;
    if (many > 1) { char *own = small_name(n->s); mend_name(n->at, n->s, own); fail(F, n->at, "%s is not there: write %s(...)", n->s, own); }
  }
  Field *c = find_case(F, n->at, n->s, &owner);
  if (d && c && !d->f->lib && owner->f->lib) c = 0; /* a struct Other of the project is not IoError.Other */
  Def *mine = !d && c && !F->lib && owner->f->lib && !n->a && !n->v && !strchr(n->s, '.') ? find_def(F, n->at, small_name(n->s), D_FUNCTION, D_FUNCTION) : 0;
  if (!mine && c && !F->lib && owner->f->lib) mine = find_def(F, n->at, n->s, D_FUNCTION, D_FUNCTION);
  if (mine && !mine->f->lib && (!mine->outer || find_var("this"))) { /* int Number(string s){...}: Number("7") is that, and not a case of Json */
    bool other = n->n != c->nsub || !c->nsub;
    for (int i = 0; i < n->n && !other; i++) { Type *a = core(check(n->kids[i])), *b = core(real(c->sub[i].t)); other = a->k != b->k && !(numeric(a) && numeric(b)) && a->k != T_NULL && a->k != T_MAYBE; }
    if (other) mend_name(n->at, n->s, small_name(n->s));
  }
  if (d && c && n->n) { /* Items(values:xs): only a struct is made with names */
    bool named = true;
    for (int i = 0; i < n->n; i++) { bool there = false; for (int k = 0; k < d->nfields; k++) there |= n->names[i] && eq(n->names[i], d->fields[k].name); named &= there; }
    if (named) c = 0;
  }
  if (d && c && !c->nsub) c = 0; /* Car("C2"), Bike(): a case that holds nothing is written without ( ) */
  if (d && c) fail(F, n->at, "%s is a struct and a case of %s: write %s.%s", name, owner->name, owner->name, name);
  if (!d && !c && (eq(name, "Regex") || eq(name, "RegExp") || eq(name, "Regexp"))) fail(F, n->at, "%s is not a struct here: write Pattern(text:\"[0-9]+\")", name);
  if (!d && !c) lookup(F, n->at, n->s, D_STRUCT, D_STRUCT);
  if (d && d->limit) fail(F, n->at, "a %s is just its value: write the value where a %s belongs", name, name);
  n->field = c;
  Def *says = 0;
  if (n->a) {
    Type *t = checked(&n->a);
    if (!d || t->k != T_STRUCT) fail(F, n->a->at, "..x takes fields from a struct but this is %s", tname(t));
    bool narrow = narrowed(), copied = home != written; /* a function that came along works on the Boss: ..this takes all that it has */
    if (t->def == d && !narrow && !copied) fail(F, n->a->at, "this is a %s already: write x.clone(name:value)", name);
    if (!narrow && !copied) { dirty |= n->says == &unknown; n->says = t->def; } /* Boss(..x) takes what an Enemy x has, also when it is called with a Boss: the same line means the same in every call */
    else if (!n->says) n->says = &unknown;
    if (narrow && !is_this(n->a) && n->says != &unknown) says = n->says;
  }
  if (c && !c->nsub && !F->lib && n->n && !strchr(name, '.')) { Def *own = find_def(F, n->at, small_name(name), D_FUNCTION, D_FUNCTION); if (own && !own->f->lib) mend_name(n->at, name, small_name(name)), fail(F, n->at, "functions start with a small letter: %s(...)", small_name(name)); } /* Low(c), and an enum has a case Low too */
  if (c && !c->nsub) fail(F, n->at, "%s holds no values: write %s.%s", name, owner->name, name);
  if (!n->v) { /* a struct is built with the names of its fields, a case with its values in order */
    Field *all = c ? c->sub : d->fields;
    int count = c ? c->nsub : d->nfields;
    Buf form = {0};
    for (int i = 0; i < count; i++) put(&form, fmt(c ? "%s%s" : "%s%s:value", i ? "," : "", all[i].name));
    if (!c && n->n && !n->names[0]) mend_made(n, d);
    if (c) mend_case(n, all, count);
    for (int i = 0; i < n->n; i++) if (c ? n->names[i] != 0 : !n->names[i]) fail(F, n->kids[i]->at, c ? "the values of a case stand in order, without names: %s(%s)" : "write the field names: %s(%s)", c ? name : n->s, count ? form.p : "");
    if (c && n->n != count) fail(F, n->at, "%s holds %d values but got %d: %s(%s)", name, count, n->n, name, form.p);
    for (int i = 0; c && i < count; i++) n->names[i] = all[i].name;
  }
  if (d && needs_more(d)) fail(F, n->at, "%s has functions without a body: make a copy that has them, struct Name from %s{...}", name, name);
  give(n, c ? c->sub : d->fields, c ? c->nsub : d->nfields, name, n->a ? real(n->a->t) : 0, says);
  if (d && d->f->lib && !F->lib && eq(name, "Pattern")) {
    Node *text = n->n ? n->kids[0] : 0;
    while (text && text->k != N_TEXT) text = text->k == N_SOME ? text->a : text->value;
    if (!text) fail(F, n->at, "Pattern(text:\"...\") takes a text that is written in the program. for any other: pattern.parse(text) gives a Result<Pattern,string>");
    char *wrong = wrong_pattern(text->s, text->v);
    if (wrong) fail(F, n->kids[0]->at, "%s", wrong);
  }
  return c ? &owner->type : &d->type;
}
static Type *call_value(Node *n, Type *t) { /* a function kept in a variable or a field */
  t = core(t);
  if (t->def) return call_def(n, t->def);
  if (t->lib) return check_built(n, t->lib - 1);
  if (n->n != t->nin) fail(F, n->at, "%s takes %d values but got %d", n->s, t->nin, n->n);
  for (int i = 0; i < n->n; i++) { if (real(n->kids[i]->t)->k == T_MAYBE) used(&n->kids[i]); fits(n->kids[i], t->in[i], n->s); }
  return wide(t->of);
}
static const char *space_of(Type *t) { /* where the library keeps the functions of a built-in type */
  switch (core(t)->k) {
  case T_LIST: return "list";
  case T_TEXT: return "string";
  case T_CHAR: return "char";
  case T_MAP: return "map";
  case T_SET: return "set";
  case T_TASK: return "task";
  case T_CHANNEL: return "channel";
  case T_INT: case T_FLOAT: return "math";
  case T_PTR: return "pointer";
  default: return 0;
  }
}
static Def *original(Node *n) { /* base.f(...): the f of what this struct was copied from. base.Enemy.f(...) when there are several */
  char *path = path_text(n->a), *which = strchr(path, '.') ? strchr(path, '.') + 1 : 0;
  if (!written || !written->nfrom) fail(F, n->at, "base.%s(...) is for a struct or enum made with from", n->s);
  Def *t = which ? lookup(F, n->at, which, written->k, written->k) : 0, *hit = 0;
  for (int i = 0; i < written->nfrom; i++) {
    Def *o = written->origin[i], *m = t && t != o ? 0 : member_of(o, n->s);
    if (m && hit && m != hit) fail(F, n->at, "%s is in %s and in %s: write base.%s.%s(...)", n->s, hit->outer->name, m->outer->name, m->outer->name, n->s);
    if (m) hit = m;
  }
  if (!hit || hit->k != D_FUNCTION) fail(F, n->at, "%s has no function %s%s", which ? which : "the original", n->s, names_of(t ? t : written->origin[0], true));
  return hit;
}
static void put_first(Node *n, Node *object) { /* x.f(a) is kept as f with the values x, a */
  Node **all = need(sizeof *all * (size_t)(n->n + 2) * 2);
  char **names = need(sizeof *names * (size_t)(n->n + 2) * 2);
  if (n->n) { memcpy(all + 1, n->kids, sizeof *all * (size_t)n->n); memcpy(names + 1, n->names, sizeof *names * (size_t)n->n); }
  all[0] = object;
  n->kids = all;
  n->names = names;
  n->n++;
  n->i = 1;
}
static bool on_objects(const char *name) { /* library functions that belong to a value: x.f(...) */
  static const char *spaces[] = {"list.", "string.", "char.", "map.", "set.", "task.", "channel.", "pointer.", 0};
  if (eq(name, "char.from_code")) return false;
  for (int i = 0; spaces[i]; i++) if (!strncmp(name, spaces[i], strlen(spaces[i]))) return true;
  return eq(name, "clone") || eq(name, "hash") || eq(name, "compare") || eq(name, "json") || eq(name, "pretty_json");
}
static bool one_of(const char *words, const char *w) { return strstr(words, fmt(" %s ", w)) != 0; }
static void ended(int at, const char *name) { /* a variable of a block that is over */
  for (Here *h = here; h; h = h->up) for (int i = h->i - 1; i >= 0; i--) {
    Node *s = h->block->kids[i];
    if ((s->k != N_IF && s->k != N_MATCH) || !gives_first(s, name) || declares(s, name)) continue;
    for (int j = 0; j < nlifted; j++) if (eq(lifted[j].name, name) && lifted[j].block == h->block) return;
    Lifted one = {fmt("%s", name), h->block};
    ADD(lifted, nlifted, one);
    unsure = again = true; /* the function is checked once more, with the variable in this block */
    fail(F, at, "%s has no value here", name);
  }
  for (int i = 0; i < nslots; i++) if (eq(slots[i]->name, name)) fail(F, at, "%s has no value here: it was first set inside a {...} and ends there. set it before that, %s=null; if there is nothing better", name, name);
}
static bool lives_on(const char *name) { /* every way through an if or match before this place gave the variable a value. it goes before a function with that name */
  for (Here *h = here; h; h = h->up) for (int i = h->i - 1; i >= 0; i--) {
    Node *s = h->block->kids[i];
    if ((s->k == N_IF || s->k == N_MATCH) && gives_first(s, name) && !declares(s, name) && gives_always(s, name)) return true;
  }
  return false;
}
static void peeks(Node *n) { /* q.Peek(): what comes next is the first one of a queue, but the last one of a stack */
  Node *of = n->n ? n->kids[0] : 0;
  static const char *const first_[] = {"remove(0)", "dequeue(", "Dequeue(", "popleft(", "shift(", "poll("}, *const last_[] = {"pop()", "Pop("};
  bool queue = false, stack = false;
  for (int i = 0; of && (of->k == N_NAME || of->k == N_FIELD) && i < nfiles; i++) if (files[i] == F || (of->k == N_FIELD && !files[i]->lib)) {
    for (size_t k = 0; k < sizeof first_ / sizeof *first_; k++) queue |= strstr(files[i]->text, fmt("%s.%s", of->s, first_[k])) != 0;
    for (size_t k = 0; k < sizeof last_ / sizeof *last_; k++) stack |= strstr(files[i]->text, fmt("%s.%s", of->s, last_[k])) != 0;
  }
  if (queue != stack) mend_call(n, n->i, queue ? "xs[0]" : "xs[xs.length()-1]");
  fail(F, n->at, "peek is not a function here: the first of a queue is xs[0], the last of a stack xs[xs.length()-1]");
}
static void other_form(Node *n, const char *space) { /* the same for the functions that belong to one type or codespace. "-": called without any */
  if (space && eq(space, "list") && eq(n->s, "peek")) peeks(n);
  if (n->i && n->n == 1 && n->kids[0]->t && (eq(n->s, "reversed") || eq(n->s, "toReversed"))) { int k = core(n->kids[0]->t)->k; if (k == T_LIST || k == T_TEXT) mend_reversed(n, k == T_TEXT); }
  if (space && eq(space, "list") && n->i && n->n == 1 && one_of(" copy to_list toList ToList to_array toArray ToArray ", n->s)) { /* these make a new list, and not new things in it */
    Type *of = core(n->kids[0]->t);
    TKind k = of->k == T_LIST ? core(of->of)->k : T_INT;
    if (k == T_LIST || k == T_MAP || k == T_SET || k == T_STRUCT || k == T_OPEN) mend_same_things(n);
  }
  if (space && (eq(n->s, "clear") || eq(n->s, "Clear")) && n->n == 1) mend_clear(n, space);
  if (space && eq(space, "string") && one_of(" index_of indexOf IndexOf ", n->s)) mend_place(n, false);
  if (space && eq(space, "string") && one_of(" last_index_of lastIndexOf LastIndexOf ", n->s)) mend_place(n, true);
  if (space && (eq(n->s, "compare_to") || eq(n->s, "CompareTo") || eq(n->s, "compareTo") || eq(n->s, "localeCompare")) && n->n == 2) mend_compare(n), fail(F, n->at, "%s is not a function here: a<b a==b a>b, or a.compare(b), which gives Comparison.Less, Equal or Greater", n->s);
  if (space && eq(space, "string") && n->n == 3 && (eq(n->s, "insert") || eq(n->s, "Insert"))) mend_pieces(n, true);
  if (space && eq(space, "string") && n->n > 1 && (eq(n->s, "remove_value") || eq(n->s, "removes_value") || eq(n->s, "Remove") || eq(n->s, "remove"))) { const char *cut_ = n->n == 3 ? "$\"{s[0..i]}{s[i+n..]}\"" : "s[0..i]"; mend_pieces(n, false); fail(F, n->at, "%s is not a function here: %s", n->s, cut_); }
  if (space && eq(space, "string") && n->n == 2) { /* s.strip(" "), and of Rust trim_matches(' ') */
    static const char *cut_[][3] = {{" strip Trim ", " trim_matches ", "s.trim(part)"}, {" lstrip trimStart TrimStart trimLeft ltrim ", " trim_start_matches trim_left_matches ", "s.trim_start(part)"}, {" rstrip trimEnd TrimEnd trimRight rtrim ", " trim_end_matches trim_right_matches ", "s.trim_end(part)"}};
    for (int i = 0; i < 3; i++) if (one_of(cut_[i][0], n->s) || (one_of(cut_[i][1], n->s) && core(n->kids[1]->t)->k == T_CHAR)) mend_call(n, n->i, cut_[i][2]), fail(F, n->at, "%s is not a function here: write %s", n->s, cut_[i][2]);
  }
  static const char *known_[][3] = {
    {"list", " append add push_back Add Push enqueue ", "xs.push(x)"},
    {"list", " size count len Count ", "xs.length()"},
    {"list", " get at elementAt ElementAt item ", "xs[i]"},
    {"list", " set put ", "xs[i]=x;"},
    {"list", " first front head ", "xs[0]"},
    {"list", " last back ", "xs[xs.length()-1]"},
    {"list", " tail ", "xs[xs.length()-1] for the last one, xs[1..] for all but the first"},
    {"list", " is_empty isEmpty empty ", "xs.length()==0"},
    {"list", " sorted toSorted ", "ys=xs.clone();ys.sort();"},
    {"list", " reversed toReversed ", "ys=xs.clone();ys.reverse();"},
    {"list", " index_of indexOf index position IndexOf ", "xs.find(x): its place, or null"},
    {"list", " last_index_of LastIndexOf lastIndexOf rfind ", "xs.find_last(x): its place, or null"},
    {"list", " has includes include Contains ", "xs.contains(x)"},
    {"list", " extend add_all addAll AddRange extend_from_slice concat ", "zs=xs.concatenate(ys); or for(y in ys){xs.push(y);}"},
    {"list", " any some all every find_index findIndex ", "a loop: for(x in xs){if(...){...break;}}"},
    {"list", " max Max ", "xs.maximum()"},
    {"list", " min Min ", "xs.minimum()"},
    {"list", " max_by min_by MaxBy MinBy ", "best=null;for(x in xs){if(best==null||x.price>best.price){best=x;}}"},
    {"list", " average Average mean ", "1.0*xs.sum()/xs.length()"},
    {"list", " skip Skip drop ", "xs[math.minimum(n,xs.length())..]"},
    {"list", " take Take ", "xs[0..math.minimum(n,xs.length())]"},
    {"list", " remove_all RemoveAll removeIf remove_if retain ", "xs=[x for x in xs if !(x.dead)];"},
    {"list", " unique Distinct uniq ", "xs.distinct()"},
    {"list", " dedup ", "xs=xs.distinct();"}, /* there it changes the list itself */
    {"list", " shift pop_front dequeue popleft ", "xs.remove(0)"},
    {"list", " unshift push_front prepend ", "xs.insert(0,x)"},
    {"list", " delete remove_at RemoveAt erase ", "xs.remove(i)"},
    {"list", " splice ", "xs.remove(i) for one, xs=xs[0..i]; for all from there on"},
    {"list", " SequenceEqual sequence_equal ", "xs==ys"},
    {"list", " Remove remove_value removes_value remove_item discard ", "at=xs.find(x);if(at!=null){xs.remove(at);}. remove(i) takes a place"},
    {"list", " clear Clear ", "xs=[];"},
    {"list", " enumerate ", "for(i in 0..xs.length()){...}"},
    {"list", " copy to_list toList to_array toArray to_vec collect ", "xs.clone()"},
    {"list", " hexdigest digest ", "text.bytes().sha256().hex()"},
    {"string", " insert Insert ", "$\"{s[0..i]}{part}{s[i..]}\""},
    {"string", " to_char_array ToCharArray to_array ToArray ", "s.chars()"},
    {"string", " repeat ", "[s for it in 0..n].join(\"\")"},
    {"string", " starts_with startsWith startswith StartsWith has_prefix HasPrefix ", "s.starts(part)"},
    {"string", " ends_with endsWith endswith EndsWith has_suffix HasSuffix ", "s.ends(part)"},
    {"string", " index_of indexOf index IndexOf position ", "s.find(part): its place, or null"},
    {"string", " last_index_of LastIndexOf lastIndexOf rfind ", "s.find_last(part): its place, or null"},
    {"string", " includes include has Contains ", "s.contains(part)"},
    {"string", " strip trimmed Trim ", "s.trim()"},
    {"string", " lstrip trimStart TrimStart trimLeft ltrim ", "s.trim_start()"},
    {"string", " rstrip trimEnd TrimEnd trimRight rtrim ", "s.trim_end()"},
    {"string", " to_upper toUpperCase to_uppercase toUpper ToUpper uppercase ", "s.upper()"},
    {"string", " to_lower toLowerCase to_lowercase toLower ToLower lowercase ", "s.lower()"},
    {"string", " to_int toInt parseInt to_integer ", "s.parse_int(): null when it is no number"},
    {"string", " to_float toFloat parseFloat to_double to_number ", "s.parse_float(): null when it is no number"},
    {"string", " isdigit is_digit is_numeric isnumeric is_number ", "s.parse_int()!=null. that is so for -5 too"},
    {"string", " get ", "xs[i]"},
    {"string", " char_at charAt at CharAt elementAt ElementAt ", "s[i]"}, {"string", " charCodeAt codePointAt char_code_at ", "s[i].code()"}, {"string", " nth ", "cs=s.chars(); and cs[i]. s[i] and s[2..5] count bytes"},
    {"string", " pad_left padStart PadLeft rjust pad_start zfill ", "$\"{s,10}\". a number with zeros: $\"{n:D5}\""},
    {"string", " pad_right padEnd PadRight ljust pad_end pad ", "$\"{s,-10}\""},
    {"string", " format Format ", "$\"{x} {y:F2}\""},
    {"string", " reverse reversed ", "s.chars().reversed().text()"},
    {"string", " is_empty isEmpty empty ", "s.length()==0"},
    {"string", " size len ", "s.length()"},
    {"string", " count ", "s.split(part).length()-1"},
    {"string", " sha256 hmac_sha256 hex base64 to_base64 md5 hash_code b64encode ", "s.bytes().sha256().hex()   s.bytes().base64()"},
    {"string", " encode to_bytes toBytes as_bytes getBytes GetBytes ", "s.bytes()"},
    {"string", " concat append concatenate push push_str Concat ", "$\"{a}{b}\". s=$\"{s}more\"; in a loop is fast"},
    {"string", " splitlines split_lines ", "s.lines()"},
    {"string", " search matches match_all matchAll find_all findall ", "Pattern(text:\"[0-9]+\").find(s)   find_all(s)   is_in(s)"},
    {"string", " replace_all replaceAll ReplaceAll ", "s.replace(old,new) replaces all"},
    {"string", " characters toCharArray ToCharArray to_chars ", "s.chars()"},
    {"map", " has has_key contains_key containsKey ContainsKey includes exists ", "m.contains(k)"},
    {"map", " get_or getOrDefault get_or_default getOrElse get_or_else GetValueOrDefault get_value_or_default setdefault entry unwrap_or ", "x=m.get(k);if(x==null){x=0;}"},
    {"map", " set insert add Add Set append update ", "m.put(k,v)"},
    {"map", " items entries iter iteritems each ", "for(k in m){v=m.get(k);...}"},
    {"map", " delete erase pop Remove remove_value ", "m.remove(k)"},
    {"map", " removes_value ", "m.remove(k)!=null"},
    {"map", " size count len Count ", "m.length()"},
    {"map", " is_empty isEmpty empty ", "m.length()==0"},
    {"map", " clear Clear ", "m=Map();"},
    {"set", " insert push append put Add ", "s.add(x)"},
    {"set", " has includes exists Contains ", "s.contains(x)"},
    {"set", " union_with UnionWith ", "a.union(b)"},
    {"set", " intersect intersect_with IntersectWith Intersect ", "a.intersection(b)"},
    {"set", " except except_with ExceptWith Except minus subtract ", "a.difference(b)"},
    {"set", " delete discard erase pop Remove remove_value removes_value ", "s.remove(x)"},
    {"set", " size count len Count ", "s.length()"},
    {"set", " Overlaps overlaps ", "a.intersection(b).length()>0"},
    {"set", " is_empty isEmpty empty ", "s.length()==0"},
    {"set", " clear Clear ", "s=Set();"},
    {"set", " union intersection difference union_with ", "a loop: for(x in b){a.add(x);}"},
    {"char", " isdigit isDigit is_numeric is_ascii_digit ", "c.is_digit()"},
    {"char", " isalpha isLetter is_alphabetic is_alpha is_ascii_alphabetic ", "c.is_letter()"},
    {"char", " isalnum is_alphanumeric is_alnum isLetterOrDigit ", "c.is_letter()||c.is_digit()"},
    {"char", " isspace is_whitespace isWhitespace isWhiteSpace ", "c.is_space()"},
    {"char", " to_int ord to_digit charCodeAt value ", "c.code(). a digit: c.code()-'0'.code()"},
    {"math", " abs ", "math.absolute(x)"},
    {"math", " sqrt ", "math.square_root(x)"},
    {"math", " pow ", "math.power(x,n)"},
    {"math", " ceil ", "math.ceiling(x)"},
    {"math", " toFixed to_fixed ", "$\"{x:F2}\""},
    {"task", " result get wait await Wait ", "task.join()"},
    {"task", " cancel Cancel abort kill terminate interrupt ", "task.stop()"},
    {"task", " is_done done is_alive isDone IsCompleted poll ", "task.join(0): null while it goes on"},
    {"task", " join_timeout wait_timeout wait_for WaitAsync ", "task.join(2.0): null when the time is over"},
    {"channel", " put write push enqueue ", "channel.send(v)"},
    {"channel", " get recv read take next ", "channel.receive()"},
    {"channel", " try_receive try_recv tryReceive TryRead poll ", "channel.receive(0): null when nothing is there"},
    {"channel", " recv_timeout receive_timeout select ", "channel.receive(2.0): null when the time is over. to wait for several things let them send into one Channel"},
    {"Console console", " WriteLine log ", "io.print(text)"},
    {"Console console", " error ", "io.print_error(text)"},
    {"Error", " WriteLine ", "io.print_error(text)"},
    {"Math", " Abs abs ", "math.absolute(x)"},
    {"Math", " Sqrt sqrt ", "math.square_root(x)"},
    {"Math", " Pow pow ", "math.power(x,n)"},
    {"Math", " Floor floor ", "math.floor(x)"},
    {"Math", " Ceiling ceil Ceil ", "math.ceiling(x)"},
    {"Math", " Round round ", "math.round(x): 2.5 becomes 3, -2.5 becomes -3"},
    {"Math", " Max max ", "math.maximum(a,b)"},
    {"Math", " Min min ", "math.minimum(a,b)"},
    {"math", " max ", "math.maximum(a,b)"},
    {"math", " min ", "math.minimum(a,b)"},
    {"-", " max ", "math.maximum(a,b)"},
    {"-", " min ", "math.minimum(a,b)"},
    {"-", " abs fabs ", "math.absolute(x)"},
    {"-", " floor ceil round ", "math.floor(x) math.ceiling(x) math.round(x)"},
    {"-", " sha256 createHash md5 hashlib ", "text.bytes().sha256().hex()"},
    {"-", " btoa b64encode ", "text.bytes().base64()"},
    {"-", " atob b64decode ", "text.from_base64(): u8[], or null"},
    {"-", " createHmac ", "text.bytes().hmac_sha256(key.bytes()).hex()"},
    {"-", " set ", "Set()"},
    {"-", " list ", "[]"},
    {"-", " sleep ", "time.sleep(time.milliseconds(500))"},
    {"-", " sorted ", "ys=xs.clone();ys.sort();"},
    {"-", " reversed ", "ys=xs.clone();ys.reverse();"},
    {"-", " sum ", "xs.sum()"},
    {"-", " any all zip map filter reduce ", "a loop, or [f(x) for x in xs if c]"},
    {"-", " enumerate ", "for(i in 0..xs.length()){...}"},
    {"-", " ord ", "c.code()"},
    {"-", " chr ", "char.from_code(n)"},
    {"- sys os Environment System", " exit Exit quit _exit ", "process.exit(n)"},
    {"-", " assert panic ", "if(...){...}: what can go wrong is given back as Err(...)"},
    {"hashlib crypto", " sha256 md5 new createHash digest ", "text.bytes().sha256().hex()"},
    {"hmac", " new digest compute ", "text.bytes().hmac_sha256(key.bytes()).hex()"},
    {"base64", " encode b64encode urlsafe_b64encode standard_b64encode ", "text.bytes().base64()"},
    {"base64", " decode b64decode urlsafe_b64decode ", "text.from_base64(): u8[], or null"},
    {"io", " println write puts printf writeline WriteLine write_line ", "io.print(s)"},
    {"io", " read input readline readLine ReadLine read_input ", "io.read_line()"},
    {"io", " eprint eprintln error ", "io.print_error(s)"},
  };
  if (eq(space, "map") && eq(n->s, "Add") && !F->lib) { int had = nmends; mend_added(n); if (nmends > had) fail(F, n->at, "%s is not a function here: write m.put(k,v)", n->s); }
  if (eq(space, "map") && eq(n->s, "Remove") && !F->lib && call_is_asked(n)) mend_call(n, n->i, "m.remove(k)!=null"), fail(F, n->at, "%s is not a function here: write m.remove(k)!=null", n->s);
  if (eq(space, "set") && !F->lib && one_of(" min max minimum maximum sum average mean sort_by order_by any all first last find to_list to_array ", small_name(n->s))) mend_listed(n), fail(F, n->at, "%s is a function of a list: [x for x in s].%s(...)", n->s, n->s);
  if (eq(space, "set") && (eq(n->s, "join") || eq(n->s, "Join")) && !F->lib) mend_listed(n), fail(F, n->at, "a Set has no order of its own to join: [x for x in s].join(\",\")");
  if (eq(space, "list") && (eq(n->s, "remove_value") || eq(n->s, "removes_value")) && !F->lib) mend_out(n);
  for (size_t i = 0; i < sizeof known_ / sizeof *known_; i++) if (one_of(fmt(" %s ", known_[i][0]), space) && one_of(known_[i][1], n->s)) mend_call(n, n->i, known_[i][2]), fail(F, n->at, "%s is not a function here: write %s", n->s, known_[i][2]);
}
static bool elsewhere(const char *path, const char *hint);
static void other_name(Node *n, char *space) { /* functions that other languages have under another name: how the same is written here */
  static const char *known_[][2] = {
    {"stringify", "write x.json()"}, {"dumps", "write x.json()"}, {"to_json", "write x.json()"}, {"toJson", "write x.json()"}, {"toJSON", "write x.json()"}, {"ToJson", "write x.json()"}, {"serialize", "write x.json()"}, {"Serialize", "write x.json()"},
    {"loads", "write Enemy.from_json(text) with the type in front, or Json.from_json(text) when it is not known"}, {"deserialize", "write Enemy.from_json(text) with the type in front, or Json.from_json(text) when it is not known"}, {"Deserialize", "write Enemy.from_json(text) with the type in front, or Json.from_json(text) when it is not known"}, {"fromJson", "write Enemy.from_json(text)"}, {"FromJson", "write Enemy.from_json(text)"}, {"parse_json", "write Enemy.from_json(text) with the type in front, or Json.from_json(text) when it is not known"},
    {"randint", "write dice=random.from_system(); and then 1+dice.below(6)"}, {"rand", "write dice=random.from_system(); and then dice.below(6) or dice.fraction()"}, {"randrange", "write dice=random.from_system(); and then dice.below(6)"}, {"nextInt", "write dice=random.from_system(); and then dice.below(6)"}, {"next_int", "write dice=random.from_system(); and then dice.below(6)"}, {"random", "write dice=random.from_system(); and then dice.below(6) or dice.fraction()"}, {"uniform", "write dice=random.from_system(); and then dice.fraction()"}, {"choice", "write dice=random.from_system(); and then dice.pick(xs)"}, {"seed", "write dice=random.from_seed(5);"},
    {"findall", "write Pattern(text:\"[0-9]+\").find_all(s)"}, {"finditer", "write Pattern(text:\"[0-9]+\").find_all(s)"}, {"fullmatch", "write Pattern(text:\"^[0-9]+$\").is_in(s)"}, {"compile", "write p=Pattern(text:\"[0-9]+\");"},
    {"compress", "write bytes.gzip() or bytes.zlib()"}, {"deflate", "write bytes.zlib()"}, {"decompress", "write bytes.from_gzip() or bytes.from_zlib()"}, {"inflate", "write bytes.from_zlib()"}, {"gunzip", "write bytes.from_gzip()"}, {"unzip", "write bytes.from_zip()"},
    {"shuffle", "write dice=random.from_system(); and then dice.shuffle(xs);"},
    {"popen", "write process.run(\"git\",[\"status\"])"}, {"Popen", "write process.run(\"git\",[\"status\"])"}, {"system", "write process.run(\"git\",[\"status\"])"}, {"exec", "write process.run(\"git\",[\"status\"])"}, {"execSync", "write process.run(\"git\",[\"status\"])"}, {"check_output", "write process.run(\"git\",[\"status\"])"},
    {"getenv", "write io.environment(name)"}, {"getEnv", "write io.environment(name)"}, {"listdir", "write file.list(folder)"}, {"readdir", "write file.list(folder)"}, {"open", "write file.read(path) or file.write(path,text)"}, {"readFile", "write file.read(path)"}, {"readFileSync", "write file.read(path)"}, {"read_text", "write file.read(path)"}, {"ReadAllText", "write file.read(path)"}, {"writeFile", "write file.write(path,text)"}, {"writeFileSync", "write file.write(path,text)"}, {"write_text", "write file.write(path,text)"}, {"WriteAllText", "write file.write(path,text)"},
    {"args", "write io.arguments()"}, {"argv", "write io.arguments()"}, {"rename", "write file.move(path,to)"}, {"is_dir", "write file.exists(path)&&!file.is_file(path)"}, {"isdir", "write file.exists(path)&&!file.is_file(path)"}, {"is_directory", "write file.exists(path)&&!file.is_file(path)"}, {"is_folder", "write file.exists(path)&&!file.is_file(path)"},
    {"rmtree", "write file.delete_all(path)"}, {"unlink", "write file.delete(path)"}, {"getsize", "write file.size(path)"}, {"getmtime", "write file.changed(path)"}, {"stat", "write file.size(path) file.changed(path)"}, {"walk", "write file.list_all(folder)"}, {"glob", "write file.list_all(folder), and in the loop if(path.ends(\".txt\")){...}"}, {"append_text", "write file.append(path,text)"}, {"appendFile", "write file.append(path,text)"}, {"appendFileSync", "write file.append(path,text)"},
    {"mkdtemp", "write file.temporary(): a path that is free"}, {"mkstemp", "write file.temporary(): a path that is free"}, {"tempdir", "write file.temporary(): a path that is free"}, {"gettempdir", "write file.temporary(): a path that is free"}, {"pow", "write math.power(x,n)"}, {"sqrt", "write math.square_root(x)"},
    {"mkdir", "file.write makes the folders it needs"}, {"makedirs", "file.write makes the folders it needs"},
    {"post", "write Request(method:\"POST\",url:url,type:\"application/json\",body:x.json()).send()"}, {"put", "write Request(method:\"PUT\",url:url,body:text).send()"}, {"patch", "write Request(method:\"PATCH\",url:url,body:text).send()"}, {"request", "write Request(method:\"POST\",url:url,body:text).send()"}, {"fetch", "write http.get(url), or Request(method:\"POST\",url:url,body:text).send()"}, {"urlopen", "write http.get(url)"}, {"createServer", "write server=try http.listen(8080); and then request=server.next();"}, {"ListenAndServe", "write server=try http.listen(8080); and then request=server.next();"}, {"serve", "write server=try http.listen(8080); and then request=server.next();"},
    {"urlencode", "write http.encode(text)"}, {"quote", "write http.encode(text)"}, {"encodeURIComponent", "write http.encode(text)"}, {"decodeURIComponent", "write http.decode(text)"}, {"unquote", "write http.decode(text)"}, {"socket", "write net.connect(host,port) or net.listen(port)"}, {"create_connection", "write net.connect(host,port)"},
    {"slice", "write xs[1..3] or xs[1..]"}, {"substring", "write s[1..3] or s[1..]"}, {"substr", "write s[1..3] or s[1..]"}, {"Substring", "write s[1..3] or s[1..]"}, {"subarray", "write xs[1..3]"}, {"to_float", "an int goes where a float is needed: write x*1.0 if it must be one"}, {"toFloat", "an int goes where a float is needed: write x*1.0 if it must be one"},
    {"today", "write date.now()"}, {"utcnow", "write date.now().utc()"}, {"strftime", "write date.text() or $\"{date.year}-{date.month:D2}\""}, {"strptime", "write date.parse(text)"}, {"isoformat", "write date.text()"}, {"toISOString", "write date.text()"}, {"timestamp", "write date.unix()"}, {"getTime", "write date.unix()"}, {"fromtimestamp", "write date.from_unix(seconds)"}};
  char *last = space ? strrchr(space, '.') ? strrchr(space, '.') + 1 : space : "";
  if (one_of(" put post patch request ", n->s) && !(space && elsewhere(space, "Request("))) { /* shelf.put(name,book) is nothing about http */
    if (space) fail(F, n->at, "%s is not defined", strchr(space, '.') ? slice(space, 0, (int)(strchr(space, '.') - space)) : space);
    return;
  }
  if (eq(last, "file") && eq(n->s, "remove")) fail(F, n->at, "write file.delete(path)");
  if (eq(last, "file") && eq(n->s, "join")) fail(F, n->at, "write $\"{folder}/{name}\"");
  if (eq(last, "process") && eq(n->s, "start")) fail(F, n->at, "write Command(program:\"git\",arguments:[\"log\"]).start()");
  if (eq(n->s, "delete") && eq(last, "http")) fail(F, n->at, "write Request(method:\"DELETE\",url:url).send()");
  if (eq(n->s, "parse") && space) {
    if (eq(last, "double") || eq(last, "Double") || eq(last, "Single")) last = "float";
    if (eq(last, "long") || eq(last, "Int32") || eq(last, "Int64")) last = "int";
    if (eq(last, "int") || eq(last, "float")) mend_call(n, false, fmt("text.parse_%s()", last)), fail(F, n->at, "write text.parse_%s()", last);
    if (!eq(last, "Date") && !eq(last, "date") && !eq(last, "datetime")) fail(F, n->at, "write Enemy.from_json(text) with the type in front, or Json.from_json(text) when it is not known");
  }
  for (size_t i = 0; i < sizeof known_ / sizeof *known_; i++) if (eq(n->s, known_[i][0])) mend_call(n, n->i, known_[i][1]), fail(F, n->at, "%s is not a function here: %s", n->s, known_[i][1]);
}
static bool is_json(Type *t) { t = real(t); return t->k == T_ENUM && t->def->f->lib && eq(t->def->name, "Json"); }
static bool is_date(Type *t) { t = core(t); return t->k == T_STRUCT && t->def->f->lib && eq(t->def->name, "Date"); }
static Inst *date_json(Type *t, int at, bool reads) { /* a Date is a text in JSON: Date.text writes it, inner.date_into reads it */
  Def *d = reads ? find_def(&library_file, at, "inner.date_into", D_FUNCTION, D_FUNCTION) : member_of(core(t)->def, "text");
  Type **pt = need(2 * sizeof *pt);
  pt[0] = core(t);
  pt[1] = &t_text;
  return instance(d, pt, 0, false);
}
static void has_json(Type *t, Node *n, bool reads, Def ***seen, int *count, char *what) { /* can values of this type be written as JSON, or be read from it? */
  t = core(bare(core(t)));
  char *no = t->k == T_FN ? "is a function" : t->k == T_PTR ? "is a Ptr" : t->k == T_TASK ? "is a Task" : t->k == T_CHANNEL ? "is a Channel" : t->k == T_RESULT ? "is a Result" : t->k == T_OPEN || t->k == T_NULL || t->k == T_NONE ? "is not known yet" : 0;
  if (no) fail(F, n->at, "%s %s: it has no JSON", what, no);
  if (is_json(t)) return;
  if (is_date(t)) { date_json(t, n->at, reads); return; }
  if (t->k == T_MAP) {
    Type *key = core(bare(core(t->key)));
    if (key->k != T_TEXT && key->k != T_INT && key->k != T_CHAR && key->k != T_BOOL && !(key->k == T_ENUM && !key->def->data)) fail(F, n->at, "%s has %s as keys: in JSON a key is a string, int, char, bool or a case without values", what, tname(key));
  }
  if (t->k == T_LIST || t->k == T_SET || t->k == T_MAP) { has_json(t->of, n, reads, seen, count, fmt("what stands in %s", what)); return; }
  if (t->k != T_STRUCT && t->k != T_ENUM) return;
  Def *d = t->def;
  for (int i = 0; i < *count; i++) if ((*seen)[i] == d) return;
  ADD(*seen, *count, d);
  if (from_foreign(d, "CStruct")) fail(F, n->at, "%s is a struct of C: it has no JSON", d->name);
  if (reads && t->k == T_STRUCT && needs_more(d)) fail(F, n->at, "%s cannot be built: a function in it has no body yet", d->name);
  for (int i = 0; i < d->nfields; i++) {
    Field *f = &d->fields[i];
    for (int j = 0; t->k == T_ENUM && j < f->nsub; j++) {
      if (reads && plain(f->sub[j].t)) { f->sub[j].t = maybe(f->sub[j].t); dirty = true; } /* it can be missing */
      has_json(f->sub[j].t, n, reads, seen, count, fmt("%s.%s", f->name, f->sub[j].name));
    }
    if (t->k != T_STRUCT) continue;
    if (reads && plain(f->t)) { f->t = maybe(f->t); dirty = true; }
    if (reads && d->nkept) field_in_all(n, d, f);
    has_json(f->t, n, reads, seen, count, fmt("%s.%s", d->name, f->name));
  }
  if (!reads && t->k == T_STRUCT) for (int i = 0; i < d->nkept; i++) has_json(&d->kept[i]->type, n, reads, seen, count, d->kept[i]->name);
}
static Type *check_from_json(Node *n) {
  Type *t = new_type(T_RESULT);
  Def **seen = 0;
  int count = 0;
  t->of = type_of(F, n->te);
  t->key = &t_text;
  value(&n->kids[0]);
  only(n->kids[0], &t_text);
  has_json(t->of, n, true, &seen, &count, tname(t->of));
  made_by(t, n);
  return t;
}
static Type *check_build(Node *n);
static void was_static(Node *n, char *of) { /* World.Load(x): static_ones made load_world of it */
  char *moved = isupper((unsigned char)*last_part(of)) ? static_name(n->s, last_part(of)) : 0;
  if (moved && written && written->k == D_STRUCT && field_of(written, small_name(of))) return; /* Log.Add(x) where Log is a list of this one */
  if (moved && !find_def(F, n->at, of, D_ENUM, D_ENUM) && find_def(F, n->at, moved, D_FUNCTION, D_FUNCTION)) mend_static(n, moved), fail(F, n->at, "%s.%s is not defined: write %s(...)", of, n->s, moved);
}
static Type *check_call(Node *n) {
  if (n->te) return check_from_json(n);
  char *out = 0, *from = n->a && !n->fmt ? path_text(n->a) : 0;
  if (n->foreign || (from && !n->i)) {
    Def *c_ = c_function(n, from ? fmt("%s.%s", from, n->s) : 0);
    if (c_) return check_foreign(n, c_);
    if (isupper((unsigned char)n->s[0])) { /* Shape.Circle(5) */
      if (from && !n->foreign) was_static(n, from);
      if (from && !n->foreign && !F->lib && isupper((unsigned char)*last_part(from)) && find_def(F, n->at, from, D_CONST, D_CONST)) mend_small_call(n), fail(F, n->at, "functions have small letters: write %s.%s(...)", from, small_name(n->s)); /* ORDER.IndexOf(c) */
      n->k = N_BUILD;
      n->s = fmt("%s.%s", from, n->s);
      n->a = 0;
      return check_build(n);
    }
  }
  if (from && !n->i && !n->n && (eq(n->s, "values") || eq(n->s, "cases")) && isupper((unsigned char)last_part(from)[0])) { /* Level.values(): [Level.Low,Level.High] */
    Def *d = find_def(F, n->at, from, D_ENUM, D_ENUM);
    if (d && !member_of(d, n->s)) {
      if (d->data) fail(F, n->at, "%s has cases that hold values, so there is no list of them all", d->name);
      if (!eq(n->s, "values")) mend_name(n->at, n->s, "values");
      Node *path = n->a;
      n->k = N_LIST;
      n->a = 0;
      n->n = 0;
      for (int i = 0; i < d->nfields; i++) {
        Node *one = node(0, N_FIELD, n->at);
        one->a = path;
        one->s = d->fields[i].name;
        ADD(n->kids, n->n, one);
      }
      return check(n);
    }
  }
  if (from && (eq(from, "base") || !strncmp(from, "base.", 5)) && !find_var("base")) {
    if (!n->i) {
      Node *me = node(0, N_NAME, n->at);
      me->s = "this";
      put_first(n, me);
    }
    for (int i = 0; i < n->n; i++) if (real(check(n->kids[i]))->k == T_NONE) fail(F, n->kids[i]->at, "this gives no value");
    return call_this(n, original(n), false);
  }
  if (n->a && !n->i && !n->fmt) { /* object.f(...) or codespace.f(...) */
    out = outside(n->a);
    Def *owner;
    if (out && isupper((unsigned char)last_part(out)[0]) && (find_def(F, n->at, out, D_CONST, D_CONST) || (strchr(out, '.') && !find_def(F, n->at, out, D_STRUCT, D_ENUM) && find_case(F, n->at, out, &owner)))) out = 0; /* State.Idle.f(...), LIMIT.f(...) */
    if (!out) {
      put_first(n, n->a);
      n->a = 0;
    }
  }
  if (n->i && core(check(n->kids[0]))->k != T_STRUCT && core(n->kids[0]->t)->k != T_ENUM) {
    static const char *lists[] = {"map", "select", "Select", "filter", "where", "Where", "for_each", "forEach", "ForEach", "reduce", "fold", 0};
    if (eq(n->s, "to_string") || eq(n->s, "toString") || eq(n->s, "ToString")) mend_call(n, true, "$\"{x}\""), fail(F, n->at, "write $\"{x}\"");
    for (int i = 0; lists[i]; i++) if (eq(n->s, lists[i])) fail(F, n->at, i < 6 ? "write [f(x) for x in xs if c]" : "write for(x in xs){...}");
  }
  for (int i = 0; i < n->n; i++) if (real(check(n->kids[i]))->k == T_NONE) fail(F, n->kids[i]->at, "this gives no value");
  n->inst = 0;
  n->slot = 0;
  n->d = 0;
  n->v = 0;
  if (n->i) {
    Type *t = core(n->kids[0]->t);
    if (t->k == T_STRUCT || t->k == T_ENUM) {
      Def *m = member_of(t->def, n->s);
      Field *f = t->k == T_STRUCT ? field_of(t->def, n->s) : 0;
      if (m && m->k == D_FUNCTION) return call_def(n, m);
      if (!f && built(F, n->s) >= 0) return check_built(n, built(F, n->s));
      if (t->k == T_ENUM && !t->def->data && n->n == 1 && one_of(" to_string ToString toString ", n->s)) mend_call(n, true, "$\"{x}\""), fail(F, n->at, "write $\"{x}\"");
      if (t->k == T_ENUM && !t->def->data && eq(n->s, "code") && n->n == 1) return check_built(n, built(F, "enum.code"));
      if (!f || core(f->t)->k != T_FN) {
        Def *alone = find_def(F, n->at, n->s, D_FUNCTION, D_FUNCTION);
        if (alone && !alone->outer) mend_alone(n);
        if (alone) fail(F, n->at, "%s does not belong to %s: write %s(...)", n->s, tname(t), n->s);
        if (t->k == T_STRUCT && t->def->f->lib && eq(t->def->name, "Date") && (eq(n->s, "format") || eq(n->s, "ToString"))) fail(F, n->at, "write x.text(), or the parts: $\"{x.year}-{x.month:D2}-{x.day:D2}\"");
        if (f && n->n == 1) mend_field(n->at, n->s, n->s);
        if (t->k == T_STRUCT && n->n == 2 && one_of(" compare_to CompareTo compareTo ", n->s)) mend_name(n->at, n->s, "compare");
        if (t->k == T_STRUCT && t->def->f->lib && eq(t->def->name, "Pattern")) {
          if (n->n == 2 && one_of(" is_match isMatch IsMatch test matches fits ", n->s)) mend_name(n->at, n->s, eq(n->s, "matches") ? "find_all" : "is_in");
          if (n->n == 2 && one_of(" exec search find_first ", n->s)) mend_name(n->at, n->s, "find");
          if (n->n == 2 && one_of(" Matches find_iter finditer findall match_all matchAll ", n->s)) mend_name(n->at, n->s, "find_all");
        }
        other_name(n, 0);
        if (n->n == 1 && one_of(" GetValueOrDefault get_value_or_default ", n->s)) mend_or_zero(n);
        fail(F, n->at, "%s has no function %s%s", tname(t), n->s, names_of(t->def, true));
      }
      Node *g = node(0, N_FIELD, n->at);
      g->a = n->kids[0];
      g->s = n->s;
      n->a = g;
      n->i = 0;
      n->fmt = "value"; /* from now on: a call through a field */
      memmove(n->kids, n->kids + 1, sizeof *n->kids * (size_t)--n->n);
      memmove(n->names, n->names + 1, sizeof *n->names * (size_t)n->n);
    } else {
      const char *space = space_of(t);
      char *name = eq(n->s, "clone") || eq(n->s, "hash") || eq(n->s, "compare") || eq(n->s, "json") || eq(n->s, "pretty_json") ? n->s : fmt("%s.%s", space ? space : "?", n->s);
      if (t->k == T_NULL) fail(F, n->at, "null is used here");
      not_known(t, n->at);
      int b = built(F, name);
      if (b >= 0 && space && eq(space, "math") && strchr(name, '.')) mend_call(n, true, fmt(n->n > 2 ? "%s(x,a,b)" : n->n > 1 ? "%s(x,a)" : "%s(x)", name)), fail(F, n->at, "write %s(x%s)", name, n->n > 1 ? ",..." : "");
      if (b >= 0) return check_built(n, b);
      Def *d = space ? find_def(&library_file, n->at, name, D_FUNCTION, D_FUNCTION) : 0;
      if (d && d->f->lib && !eq(space, "math")) return call_def(n, d);
      if (t->k == T_RESULT) mend_else(n);
      if (t->k == T_RESULT) fail(F, n->at, "this is a Result: match(r){Ok(x){...}Err(e){...}}, or x=try f(...);");
      char *other = space && *names_in(space) ? 0 : library_name(F, n->s);
      Def *mine = find_def(F, n->at, n->s, D_FUNCTION, D_FUNCTION);
      if (mine && (mine->outer || (mine->nfields != n->n && t->k != T_STRUCT))) mine = 0; /* log.Add(x) in a struct that has an Add of its own, and xs.Add(1) beside static void Add(List<int> xs) */
      char *full = n->kids[0]->k == N_NAME ? fmt("%s.%s", n->kids[0]->s, n->s) : 0;
      Def *meant = full ? find_def(&library_file, n->at, full, D_FUNCTION, D_FUNCTION) : 0;
      if (full && !hidden(F, full) && (built(F, full) >= 0 || (meant && meant->f->lib))) mend_other_name(n->at, n->kids[0]->s), fail(F, n->at, "%s is a variable here: with another name for it, %s(...) is the function of the library", n->kids[0]->s, full);
      if (!mine && space && eq(space, "map") && n->n == 3 && one_of(" get_or getOrDefault get_or_default getOrElse get_or_else GetValueOrDefault get_value_or_default ", n->s)) mend_or(n);
      int had_ = nmends;
      if (!mine && !F->lib && n->n == 1 && one_of(" GetValueOrDefault get_value_or_default ", n->s)) mend_or_zero(n);
      if (!mine && !F->lib && nmends == had_ && real(n->kids[0]->t)->k == T_MAYBE && one_of(" GetValueOrDefault get_value_or_default get_or_else unwrap_or ", n->s)) { /* int? n: n.GetValueOrDefault() is (n??0), and n.GetValueOrDefault(5) is (n??5) */
        Type *of = core(real(n->kids[0]->t)->of);
        const char *none = n->n == 2 ? "(x??a)" : of->k == T_INT ? "(x??0)" : of->k == T_FLOAT ? "(x??0.0)" : of->k == T_BOOL ? "(x??false)" : 0;
        if (none) mend_call(n, true, none);
      }
      if (!mine && space && eq(space, "map") && n->n == 2 && one_of(" GetValueOrDefault get_value_or_default ", n->s)) mend_or_none(n, core(real(t)->of));
      if (!mine && n->n == 1 && (t->k == T_CHAR || numeric(t) || t->k == T_BOOL) && one_of(" text string str as_string into_string ", n->s)) mend_call(n, true, "$\"{x}\""), fail(F, n->at, "write $\"{x}\""); /* char.from_code(65).text() */
      if (mine && !mine->outer) mend_alone(n);
      if (!mine && space) other_form(n, space);
      if (!mine) other_name(n, 0);
      fail(F, n->at, mine && !mine->outer ? "%s has no function %s: write %s(...)" : other ? "%s has no function %s, but there is %s" : space && eq(space, "math") ? "%s has no function %s. math has%s" : "%s has no function %s%s", tname(n->kids[0]->t), n->s, mine && !mine->outer ? n->s : other ? other : space ? names_in(space) : "");
    }
  }
  if (n->fmt) { check(n->a); used(&n->a); n->d = n->a; return call_value(n, n->a->t); }
  char *name = out ? fmt("%s.%s", out, n->s) : n->s;
  Var *v = out ? 0 : find_var(n->s);
  if (v) {
    if (v->mixed || core(v->slot->type)->k != T_FN) fail(F, n->at, "%s is a variable, not a function", n->s);
    n->slot = v->slot;
    return call_value(n, v->slot->type);
  }
  if (hidden(F, name)) ended(n->at, "inner"), fail(F, n->at, "%s is not defined", name);
  int b = built(F, name);
  Def *d = b >= 0 && !(on_objects(name) && !strchr(name, '.')) ? 0 : find_def(F, n->at, name, D_FUNCTION, D_FUNCTION);
  if (b >= 0 && d && !d->f->lib && !d->outer) b = -1; /* int hash(string s){...}: x.hash() is something else */
  if ((b >= 0 || (d && d->f->lib && !d->outer)) && on_objects(name)) fail(F, n->at, "write x.%s(%s)", n->s, n->n > 1 ? "..." : "");
  if (b >= 0) return check_built(n, b);
  if ((!d || d->outer) && out) was_static(n, out);
  if (d && d->outer && !out && I && d->outer == I->d->outer) mend_name(n->at, n->s, fmt("this.%s", n->s));
  else if (d && d->outer && !out && d->k == D_FUNCTION && find_var("this")) mend_this(n);
  if (d && d->outer && !out) fail(F, n->at, "%s belongs to %s: write this.%s(...)", n->s, d->outer->name, n->s);
  if (d && d->outer) fail(F, n->at, "%s works on a %s: write x.%s(...)", n->s, d->outer->name, n->s);
  if (!d && out && F && !F->lib && written && written->k == D_STRUCT) { /* found.add(x) in a function of the struct that has found */
    char *first_ = strchr(out, '.') ? slice(out, 0, (int)(strchr(out, '.') - out)) : out;
    if (!find_var(first_) && field_of(written, first_)) mend_front(n->at, first_), fail(F, n->at, "%s is a field: write this.%s", first_, first_);
  }
  if (!d && out) ended(n->at, strchr(out, '.') ? slice(out, 0, (int)(strchr(out, '.') - out)) : out);
  if (!d) other_form(n, out ? last_part(out) : "-");
  if (!d) other_name(n, out);
  if (!d && !out && !F->lib && eq(n->s, "Add") && n->n && n->kids[0]->t && core(n->kids[0]->t)->k == T_MAP) mend_added(n); /* and what it finds nothing to say of is put */
  if (!d && !out && isupper((unsigned char)*n->s) && find_def(F, n->at, small_name(n->s), D_FUNCTION, D_FUNCTION)) mend_name(n->at, n->s, small_name(n->s));
  if (!d && !out && library_name(F, n->s)) {
    char *there_ = library_name(F, n->s);
    bool two = strstr(there_, " or ") != 0, both = two && (eq(n->s, "minimum") || eq(n->s, "maximum")); /* minimum(a,b) is math.minimum(a,b), minimum(xs) is xs.minimum() */
    bool all_ = true; /* list.length or string.length or map.length: each of them belongs to a value */
    for (char *one = there_; one; one = strstr(one, " or ") ? strstr(one, " or ") + 4 : 0) all_ &= on_objects(one);
    if (both && n->n == 2) mend_name(n->at, n->s, fmt("math.%s", n->s));
    else if ((both && n->n == 1) || (all_ && n->n && n->n < 4)) mend_call(n, false, fmt("x.%s(%s)", n->s, n->n == 1 ? "" : n->n == 2 ? "y" : "y,z")); /* trim(s): s.trim() */
    else if (!two && !on_objects(there_)) mend_name(n->at, n->s, there_);
  }
  if (!d && strchr(name, '.') && isupper((unsigned char)*name) && written && written->k == D_STRUCT) { /* Cells.length() in a function of the struct that has cells */
    char *first_ = slice(name, 0, (int)(strchr(name, '.') - name));
    if (field_of(written, small_name(first_))) mend_name(n->at, first_, fmt("this.%s", small_name(first_)));
  }
  if (!d && out && islower((unsigned char)*out) && !strchr(out, '.') && !*names_in(out) && library_name(F, n->s) && on_objects(library_name(F, n->s))) habit(F, n->at, out), fail(F, first_at(n, n->at), "%s is not defined", out); /* names.length() where there are no names */
  if (!d && library_name(F, n->s) && !(out && *names_in(out) && on_objects(library_name(F, n->s)))) fail(F, n->at, on_objects(library_name(F, n->s)) ? "%s belongs to a value: write x.%s(...)" : "%s is in the standard library: write %s", name, on_objects(library_name(F, n->s)) ? n->s : library_name(F, n->s));
  if (!d) for (int i = 0; i < ndefs; i++) if (defs[i]->outer && defs[i]->k == D_FUNCTION && eq(defs[i]->name, n->s)) fail(F, n->at, "%s belongs to %s: write x.%s(...)", n->s, defs[i]->outer->name, n->s);
  if (!d) habit(F, n->at, out && strchr(out, '.') ? slice(out, 0, (int)(strchr(out, '.') - out)) : out ? out : name);
  if (!d && out && eq(out, "char") && (strstr(name, "urrogate") || strstr(name, "utf32") || strstr(name, "Utf32"))) fail(F, n->at, "a char is a whole character here, never a half of one: for(c in text){codes.push(c.code());}, and back char.from_code(code)");
  if (!d) fail(F, n->at, *names_in(out ? out : "?") ? "%s is not defined. %s has%s" : "%s is not defined", name, out, names_in(out ? out : "?"));
  return call_def(n, d);
}
/* i=s.find("x");if(i==-1){...}: in other languages it is -1 when there is nothing, here it is null. the comparison would be false without a word */
static int times_set(Node *n, const char *name) {
  if (!n) return 0;
  int all = (n->k == N_SET && n->a->k == N_NAME && eq(n->a->s, name)) + times_set(n->a, name) + times_set(n->b, name) + times_set(n->c, name);
  if (n->kids) for (int i = 0; i < n->n; i++) all += times_set(n->kids[i], name); /* the values of a case that was not checked yet are only names */
  return all;
}
static bool finds(Node *x) {
  while (x->k == N_SOME) x = x->a;
  if (x->k == N_NAME && x->slot && x->slot->by && x->slot->by->k == N_SET && I && times_set(I->d->body, x->s) == 1) x = x->slot->by->b;
  while (x->k == N_SOME) x = x->a;
  return x->k == N_CALL && !x->inst && !x->foreign && !x->te && x->v > 0 && (eq(library[x->v - 1].name, "string.find") || eq(library[x->v - 1].name, "list.find"));
}
static void not_minus_one(Node *n) {
  Node *r = n->b;
  while (r->k == N_SOME) r = r->a;
  bool minus = (r->k == N_NEG && r->a->k == N_INT && r->a->v == 1) || (r->k == N_INT && r->v == -1), zero = r->k == N_INT && !r->v && !r->value;
  int there = minus ? eq(n->s, "==") || eq(n->s, "<=") ? 0 : eq(n->s, "!=") || eq(n->s, ">") ? 1 : -1 : zero ? eq(n->s, "<") ? 0 : eq(n->s, ">=") ? 1 : -1 : -1;
  if (there < 0 || !finds(n->a)) return;
  mend_found(n->at, there);
  fail(F, n->at, "find gives null when there is nothing, not -1: write x%snull", there ? "!=" : "==");
}
static Type *cast_right(Node *n, int had) { /* the rest of the function is looked at as if the cast was right already: all of them are put right at once. 0: it was not */
  if (!in_body || nmends == had || unsure || still_open()) return 0;
  complain(F, n->at, "no casts");
  kept = nmends;
  put_off = true;
  return strstr(n->s, "128") ? &t_i128 : eq(n->s, "float") || eq(n->s, "double") ? &t_float : eq(n->s, "char") ? &t_char : &t_int;
}
static Type *check_(Node *n) {
  switch (n->k) {
  case N_INT: return n->s ? &t_i128 : &t_int;
  case N_FLOAT: return &t_float;
  case N_BOOL: return &t_bool;
  case N_CHAR: return &t_char;
  case N_CAST: {
    int inside = nmends;
    Type *t = core(check(n->a)), *as;
    if (n->a->k == N_CAST && !n->v && !n->a->v && nmends > inside) { if ((as = cast_right(n, inside))) return as; fail(F, n->at, "no casts"); } /* (char)(int)c: the inner one first */
    int had = nmends;
    if (isupper((unsigned char)*n->s) && !strstr(n->s, "128")) {
      Def *d = own_type(F, n->at, n->s);
      if (d && d->k == D_ENUM && !d->data && t->k == T_INT) mend_to_enum(n, d);
      else if (d && t->def == d) mend_no_cast(n);
      if (nmends > had && cast_right(n, had)) return d->k == D_ENUM ? &d->type : t;
      fail(F, n->at, d && d->k == D_ENUM ? "no casts: %s.values()[n] is the case number n" : "no casts: a value has one type, and a copy of a struct goes where its original is asked for", n->s);
    }
    if (n->v) { /* int(x). of a text or a character it is unclear: the number that is written there, or its code? */
      if (t->k == T_INT || t->k == T_FLOAT || (t->k == T_CHAR && *n->s == 'u')) mend_call_cast(n);
      if ((as = cast_right(n, had))) return as;
      if (eq(n->s, "i128")) fail(F, n->at, "no casts: math.wide(x) is the number x as an i128: math.wide(x)*y%%m");
      if (*n->s == 'u') fail(F, n->at, "no casts: a %s variable or list keeps only what fits. bits.and(x,0xff) is the last byte", n->s);
      fail(F, n->at, eq(n->s, "int") ? "int is not a word of Fractal: no casts: math.floor(x) math.round(x) text.parse_int() c.code()" : "float is not a word of Fractal: no casts: mixed numbers compute together, x*1.0 is a float. text.parse_float()");
    }
    mend_cast(n, t);
    if ((as = cast_right(n, had))) return as;
    if (strstr(n->s, "128")) fail(F, n->at, "no casts: math.wide(x) is the number x as an i128: math.wide(x)*y%%m");
    if (!eq(n->s, "int") && !eq(n->s, "long") && !eq(n->s, "char") && !eq(n->s, "double") && !eq(n->s, "float")) fail(F, n->at, "no casts: i16 s=x; is a variable that keeps 16 bits. bits.and(x,0xff) is the last byte");
    fail(F, n->at, "no casts: math.truncate(x) c.code() char.from_code(n) text.parse_int(). mixed numbers compute together, x*1.0 is a float");
  }
  case N_TEXT:
    for (char *s = strchr(n->s, '{'), *e; s; s = strchr(s + 1, '{')) { /* a forgotten $ would go unnoticed */
      for (e = s + 1; isalnum((unsigned char)*e) || *e == '_' || *e == '.'; e++) {}
      char *name = slice(s, 1, (int)(e - s));
      if (*e == '}' && *name && (find_var(name) || (!strncmp(name, "this.", 5) && find_var("this")))) fail(F, n->at, "write $\"...\" to put %s into the text. if it is meant as it stands: $\"{{%s}}\"", name, name);
    }
    return &t_text;
  case N_NULL: return &t_null;
  case N_KNOWN: return n->t;
  case N_SOME: { Type *t = check(n->a); return real(t)->k == T_MAYBE ? real(t)->of : t; }
  case N_NAME: {
    Var *v = find_var(n->s);
    n->value = 0;
    if (v) {
      if (v->gone) fail(F, n->at, "%s was destroyed", n->s);
      if (v->unset) fail(F, n->at, "%s has no value on every way that leads here: set it in every branch, or before them, %s=null; if there is nothing better", n->s, n->s);
      Def *both = v->mixed && v->was && real(v->was)->k == T_STRUCT && real(v->slot->type)->k == T_STRUCT && real(v->was)->def != real(v->slot->type)->def ? common(real(v->was)->def, real(v->slot->type)->def) : 0;
      if (both) {
        Known k = {n->s, &both->type};
        ADD(wider, nwider, k);
        again = true;
        v->slot = slot_for(n->s, v->slot->type, v->slot->by);
        v->mixed = false;
        v->was = 0;
      }
      if (v->mixed && v->was && again && equal_type(v->was, v->slot->type)) v->mixed = false; /* read in one branch, where it became the wider one: the next round has it everywhere */
      if (v->mixed) mend_both_ways(v);
      if (v->mixed) fail(F, n->at, numeric(v->was) && numeric(v->slot->type) && (huge(v->was) || huge(v->slot->type) || real(v->was)->w == -64 || real(v->slot->type)->w == -64) && core(v->was)->k == T_INT && core(v->slot->type)->k == T_INT ? "%s is %s on one path and %s on another: write its type where it begins, %s %s=...;" : "%s is %s on one path and %s on another: give it a new value first", n->s, tname(v->was), tname(v->slot->type), huge(v->was) || huge(v->slot->type) ? "i128" : "u64", n->s);
      n->slot = v->slot;
      if (plain_whole(v->slot->type)) v->slot->reads++;
      n->some = v->some && real(v->slot->type)->k == T_MAYBE;
      return n->some ? real(v->slot->type)->of : v->slot->type;
    }
    if (isupper((unsigned char)n->s[0])) {
      bool there = false;
      bool field_ = !F->lib && written && written->k == D_STRUCT && field_of(written, small_name(n->s)); /* and class Tree{int Key;}: not the Key of the library */
      for (int i = 0; i < ndefs; i++) there |= eq(defs[i]->name, n->s) && !(field_ && defs[i]->f->lib);
      Def *owner = 0;
      if (!there && !F->lib && written && written->k == D_STRUCT && !strchr(n->s, '.') && find_var("this") && field_of(written, small_name(n->s))) { /* return Text; where the struct has a field text: it is no case of an enum of the library */
        Field *theirs = 0;
        for (int k = 0; k < ndefs && !theirs; k++) if (defs[k]->k == D_ENUM && !defs[k]->f->lib) for (int j = 0; j < defs[k]->nfields; j++) if (eq(defs[k]->fields[j].name, n->s)) theirs = &defs[k]->fields[j];
        if (!theirs) mend_name(n->at, n->s, fmt("this.%s", small_name(n->s))), fail(F, n->at, "%s is a field: write this.%s", small_name(n->s), small_name(n->s));
      }
      if (!there && !F->lib && written && written->k == D_STRUCT && !strchr(n->s, '.') && find_var("this") && !field_of(written, small_name(n->s))) { /* return a.Start<End; where End is a function of the struct: not the End of a key */
        Def *own = member_of(written, small_name(n->s));
        bool theirs = false;
        for (int k = 0; k < ndefs && !theirs; k++) if (defs[k]->k == D_ENUM && !defs[k]->f->lib) for (int j = 0; j < defs[k]->nfields; j++) theirs |= eq(defs[k]->fields[j].name, n->s) != 0;
        if (own && own->k == D_FUNCTION && !theirs) mend_name(n->at, n->s, fmt("this.%s()", small_name(n->s))), fail(F, n->at, "%s belongs to %s: write this.%s()", small_name(n->s), written->name, small_name(n->s));
      }
      Field *one = there ? 0 : find_case(F, n->at, n->s, &owner);
      if ((!one || owner->f->lib) && !there && written && written->k == D_STRUCT && field_of(written, small_name(n->s))) mend_name(n->at, n->s, fmt("this.%s", small_name(n->s))), one = 0; /* class Point{int X;}: X is its field, not the key X */
      if (one && one->nsub) fail(F, n->at, "%s holds values: write %s(...)", n->s, n->s);
      if (one) {
        char *whole = fmt("%s.%s", owner->outer ? fmt("%s.%s", owner->outer->name, owner->name) : owner->name, n->s);
        mend_name(n->at, n->s, whole);
        fail(F, n->at, "write %s", whole);
      }
      return constant(n, n->s);
    }
    if (eq(n->s, "base")) fail(F, n->at, "a field exists once: write this. in front of it. base.f(...) calls a function");
    if (eq(n->s, "this")) fail(F, n->at, "this is only used inside a struct or enum");
    if (lives_on(n->s)) ended(n->at, n->s);
    Type *t = written && written->k == D_STRUCT && field_of(written, n->s) ? 0 : function_value(n, n->s);
    if (t && t->def && t->def->outer && t->def->k == D_FUNCTION && t->def->nfields == 1 && find_var("this") && !F->lib) mend_name(n->at, n->s, fmt("this.%s()", n->s));
    if (t && t->def && t->def->outer) fail(F, n->at, "write %s.%s", t->def->outer->name, n->s);
    if (t) return t;
    if (written && written->k == D_STRUCT && field_of(written, n->s)) mend_name(n->at, n->s, fmt("this.%s", n->s)), fail(F, n->at, "%s is a field: write this.%s", n->s, n->s);
    habit(F, n->at, n->s);
    ended(n->at, n->s);
    if (*names_in(n->s) && !hidden(F, fmt("%s.", n->s))) fail(F, n->at, "%s has%s", n->s, names_in(n->s));
    fail(F, n->at, "%s has no value yet", n->s);
  }
  case N_INTERP:
    for (int i = 0; i < n->n; i++) {
      Node *p = n->kids[i];
      if (p->k != N_EXPR) continue;
      Type *t = real(check(p->a));
      if (t->k != T_MAYBE) t = real(used(&p->a)); /* what is null has a text too: null */
      TKind k = core(t)->k;
      if (k == T_FN || k == T_PTR || k == T_CHANNEL) fail(F, p->at, "%s has no text", tname(t));
      if (k == T_TASK) fail(F, p->at, "a Task has no text: write {task.join()}");
      if (k == T_STRUCT && !p->fmt && !F->lib && member_of(core(t)->def, "to_string") && member_of(core(t)->def, "to_string")->k == D_FUNCTION && member_of(core(t)->def, "to_string")->nfields == 1 && (p->a->k == N_NAME ? !eq(p->a->s, "this") : (p->a->k == N_FIELD || p->a->k == N_INDEX || p->a->k == N_CALL || p->a->k == N_TRY) && (real(t)->k != T_MAYBE || p->a->k == N_FIELD))) mend_own_text(p->a, real(t)->k == T_MAYBE && p->a->k == N_FIELD);
      else if (k == T_STRUCT && real(t)->k == T_MAYBE && !p->fmt && !F->lib && (p->a->k == N_CALL || p->a->k == N_INDEX) && member_of(core(t)->def, "to_string") && member_of(core(t)->def, "to_string")->k == D_FUNCTION && member_of(core(t)->def, "to_string")->nfields == 1) mend_shown(p->a, tname(core(t)));
      if (p->b) { value(&p->b); only(p->b, &t_int); }
      if (p->fmt) {
        char c = p->fmt[0], *e;
        long d = p->fmt[1] ? strtol(p->fmt + 1, &e, 10) : -1;
        char *zeros_ = zero_format(p->fmt, (int)strlen(p->fmt));
        if (zeros_ && k == T_INT) mend_zeros(p);
        if (zeros_ && k == T_FLOAT) fail(F, p->at, "write the format %s and not %s. the last digit can be another one: here 0.125 with two digits is 0.12, not 0.13", zeros_, p->fmt);
        if (p->fmt[1] && (*e || d < 0 || d > 99)) fail(F, p->at, "unknown format %s", p->fmt);
        if (isdigit((unsigned char)c) && c != '0' && strlen(p->fmt) < 3 && !p->b) mend_width(p, core(t)->k == T_TEXT || core(t)->k == T_CHAR);
        if (c == 'P') fail(F, p->at, "there is no format P: write {%s:F1}%%", p->a->k == N_NAME ? fmt("100*%s", p->a->s) : "100*x");
        if (!c || !strchr("FNXxDE", c)) fail(F, p->at, "unknown format %s", p->fmt);
        if (strchr("XxD", c) && k != T_INT) fail(F, p->at, "format %c needs an int but this is %s", c, tname(p->a->t));
        if (strchr("FNE", c) && k != T_INT && k != T_FLOAT) fail(F, p->at, "format %c needs a number but this is %s", c, tname(p->a->t));
      }
    }
    return &t_text;
  case N_NEG: value(&n->a); mend_minus(n, core(n->a->t)); number(n->a); return n->a->t;
  case N_NOT: value(&n->a); only(n->a, &t_bool); return &t_bool;
  case N_BIN: {
    bool equal = eq(n->s, "==") || eq(n->s, "!=");
    check(n->a);
    if (eq(n->s, "&&") || eq(n->s, "||")) { /* the second is only looked at when the first says so */
      Var *before = snap();
      Filled was = filled_now();
      known(n->a, n->s[0] == '&');
      check(n->b);
      filled_after(was);
      memcpy(vars, before, sizeof *vars * (size_t)nvars);
    } else check(n->b);
    if (!equal) { used(&n->a); used(&n->b); }
    Type *a = core(n->a->t), *b = core(n->b->t);
    if (a->k == T_STRUCT || b->k == T_STRUCT) mend_operator(n, a, b);
    if (numeric(a) && numeric(b) && (strchr("<>=!", n->s[0]) || a->k == T_FLOAT || b->k == T_FLOAT)) for (int i = 0; i < 2; i++) { Node *x = i ? n->b : n->a; if (x->k == N_NAME && x->slot && plain_whole(x->t)) x->slot->reads--; }
    if (eq(n->s, "&&") || eq(n->s, "||")) { only(n->a, &t_bool); only(n->b, &t_bool); return &t_bool; }
    if (strchr("+-*/%", n->s[0])) {
      if ((a->k == T_TEXT || b->k == T_TEXT) && (*n->s != '*' || b->k == T_INT)) mend_plus(n->at);
      if (a->k == T_TEXT || b->k == T_TEXT) fail(F, n->at, "build text with $\"{a}{b}\"");
      if (a->k == T_LIST && b->k == T_LIST && *n->s == '+') mend_two_lists(n->at), fail(F, n->at, "write a.concatenate(b)");
      if (a->k == T_OPEN && numeric(b)) { a->of = b->k == T_FLOAT ? &t_float : &t_int; a = core(a); } /* the first thing known about the values of a Map */
      if (b->k == T_OPEN && numeric(a)) { b->of = a->k == T_FLOAT ? &t_float : &t_int; b = core(b); }
      if ((a->k == T_CHAR || b->k == T_CHAR) && (a->k == T_CHAR || numeric(a)) && (b->k == T_CHAR || numeric(b))) mend_code(n->at, a->k == T_CHAR, b->k == T_CHAR), fail(F, n->at, "a char is no number: c.code(), and char.from_code(n) back");
      if (*n->s == '-' && a->k == T_STRUCT && b->k == T_STRUCT && a->def == b->def && a->def->f->lib && eq(a->def->name, "Date")) mend_since(n), fail(F, n->at, "the time between two dates is b.since(a)");
      number(n->a);
      number(n->b);
      return a->k == T_FLOAT || b->k == T_FLOAT ? &t_float : huge(a) || huge(b) ? &t_i128 : a->w == -64 || b->w == -64 ? &t_u64 : &t_int;
    }
    if (a->k == T_NONE || b->k == T_NONE) fail(F, n->at, "this gives no value");
    if (numeric(a) && numeric(b)) { not_minus_one(n); return &t_bool; }
    if (equal && (a->k == T_NULL || b->k == T_NULL) && (n->a->t->k == T_RESULT || n->b->t->k == T_RESULT)) mend_no_null(n->at), fail(F, n->at, "a Result is never null: match(r){Ok(x){...}Err(e){...}}, or x=try f(...);");
    if (equal && (a->k == T_NULL || b->k == T_NULL)) return &t_bool;
    if (equal && a->k == T_STRUCT && b->k == T_STRUCT) {
      Def *c = common(a->def, b->def);
      if (c) { mix(c, a->def); mix(c, b->def); return &t_bool; }
    }
    for (int i = 0; i < 2; i++) { Node *x = i ? n->b : n->a, *y = i ? n->a : n->b; if (x->k == N_CHAR && core(y->t)->k == T_TEXT) mend_char(x->at); if (x->k == N_TEXT && core(y->t)->k == T_CHAR) mend_text_char(x->at); }
    if (core(a)->k == T_ENUM && eq(core(a)->def->name, "Comparison") && core(b)->k == T_INT) mend_zero(n);
    if (!F->lib && ((core(a)->k == T_CHAR && core(b)->k == T_INT) || (core(a)->k == T_INT && core(b)->k == T_CHAR))) mend_code(n->at, core(a)->k == T_CHAR, core(b)->k == T_CHAR); /* s[i]==97 */
    if (!same(a, b)) fail(F, n->at, "cannot compare %s with %s", tname(n->a->t), tname(n->b->t));
    if (!equal && ((a = core(a))->k == T_STRUCT || (a->k == T_ENUM && !a->def->data && !eq(a->def->name, "Comparison")))) mend_order(n);
    if (!equal && a->k != T_TEXT && a->k != T_CHAR && !numeric(a)) fail(F, n->at, "%s has no order: a.compare(b)", tname(n->a->t));
    return &t_bool;
  }
  case N_LIST: {
    Type *of = open_type(n), *t = list_of(of);
    made_by(t, n);
    for (int i = 0; i < n->n; i++) {
      check(n->kids[i]);
      if (i && real(of)->k == T_INT && core(n->kids[i]->t)->k == T_FLOAT) of->of = &t_float;
      keep_in(n->kids[i], t, "this list");
    }
    return n->n ? t : opened(n, t);
  }
  case N_COMP: {
    int keep_vars = nvars;
    Var *before = snap();
    if (n->b->k == N_RANGE) check(n->b); else value(&n->b);
    Filled was = filled_now();
    nfilled = 0;
    n->slot = slot_for(n->s, element(n->b), n);
    if (find_var(n->s)) mend_its_name(n);
    if (written && written->k == D_STRUCT && field_of(written, n->s)) mend_bound(n->at, n->s, true);
    new_var(n->s, n->slot, n->at);
    if (n->c) { value(&n->c); only(n->c, &t_bool); known(n->c, true); }
    if (real(check(n->a))->k == T_NONE) fail(F, n->a->at, "this gives no value");
    filled_after(was);
    nvars = keep_vars;
    memcpy(vars, before, sizeof *vars * (size_t)nvars);
    Type *of = open_type(n), *t = list_of(of), *a = real(n->a->t);
    made_by(t, n);
    if (a->k == T_NULL || a->k == T_MAYBE) holds_null(t);
    if (of->of) fits(n->a, t->of, "this list");
    else if (a->k != T_NULL) of->of = a->k == T_MAYBE ? a->of : n->a->t;
    return t;
  }
  case N_RANGE: value(&n->a); value(&n->b); only(n->a, &t_int); only(n->b, &t_int); return &t_int;
  case N_INDEX: case N_SLICE: {
    Type *t = real(value(&n->a));
    if (t->k == T_MAP) mend_key(n->at), fail(F, n->at, "write m.get(key), or m.put(key,value);");
    if (n->k == N_INDEX && (t->k == T_LIST || t->k == T_TEXT) && n->b->k == N_INT && n->b->v < 0) mend_last(n->b->at), fail(F, n->b->at, "elements are counted from the front: xs[xs.length()-%lld]", (long long)-n->b->v);
    if (n->k == N_SLICE && n->b && n->b->k == N_INT && n->b->v < 0) mend_last(n->b->at), fail(F, n->b->at, "elements are counted from the front: xs[xs.length()-%lld..]", (long long)-n->b->v);
    if (n->k == N_SLICE && n->c && n->c->k == N_INT && n->c->v < 0) fail(F, n->c->at, "elements are counted from the front: xs[0..xs.length()-%lld] is without the last %lld", (long long)-n->c->v, (long long)-n->c->v);
    value(&n->b);
    only(n->b, &t_int);
    if (n->c) { value(&n->c); only(n->c, &t_int); }
    if (n->k == N_INDEX && t->k == T_LIST) fill(n->a);
    if (n->k == N_SLICE) { if (t->k != T_LIST && t->k != T_TEXT) fail(F, n->at, "cannot take a part of %s", tname(t)); return t; }

    if (t->k == T_TEXT) return &t_char; /* the character that begins at byte i */
    if (t->k == T_STRUCT && t->def->f->lib && eq(t->def->name, "Match")) mend_group(n->at), fail(F, n->at, "write m.groups[1]");
    if (t->k != T_LIST) fail(F, n->at, "cannot index %s", tname(t));
    return wide(t->of);
  }
  case N_FIELD: {
    char *path = outside(n), *left = outside(n->a);
    n->value = 0;
    n->field = 0;
    n->v = 0;
    Def *d = path && left && isupper((unsigned char)last_part(left)[0]) && isupper((unsigned char)n->s[0]) ? find_def(F, n->at, left, D_ENUM, D_ENUM) : 0;
    if (d && !member_of(d, n->s)) { /* State.Idle */
      Field *c = field_of(d, n->s);
      if (!c) fail(F, n->at, "%s has no case %s%s", d->name, n->s, names_of(d, false));
      mention_field(F, n->at, c, false);
      if (c->nsub) fail(F, n->at, "%s holds values: write %s(%s)", n->s, n->s, c->sub[0].name);
      n->field = c;
      n->v = 1; /* not a field of an object */
      if (!d->data) { n->value = c->where; n->value->t = &t_int; }
      return &d->type;
    }
    if (path && isupper((unsigned char)n->s[0])) return constant(n, path);
    if (path) { Type *t = function_value(n, path); if (t) return t; }
    Type *t = checked(&n->a);
    if ((eq(n->s, "value") || eq(n->s, "Value")) && (core(t)->k == T_ENUM || core(t)->k == T_BOOL || one_of(" string char math ", space_of(t) ? space_of(t) : "-"))) mend_no_value(n->at, n->s); /* maybe.Value */
    char *space = (char *)space_of(t), *whole = space ? fmt("%s.%s", space, n->s) : 0;
    if (t->k != T_STRUCT && whole && !eq(space, "math") && (built(F, whole) >= 0 || find_def(&library_file, n->at, whole, D_FUNCTION, D_FUNCTION))) mend_field(n->at, n->s, fmt("%s()", n->s));
    if (one_of(" list string map set ", space ? space : "-") && one_of(" Length Count size Size len count ", n->s)) mend_field(n->at, n->s, "length()");
    if (t->k != T_STRUCT && whole && (built(F, whole) >= 0 || find_def(&library_file, n->at, whole, D_FUNCTION, D_FUNCTION))) fail(F, n->at, eq(space, "math") ? "write %s(x)" : "%s is a function: write .%s()", eq(space, "math") ? whole : n->s, n->s);
    not_known(t, n->at);
    if (t->k != T_STRUCT) fail(F, n->at, "%s has no fields", tname(t));
    Field *f = field_of(t->def, n->s);
    if (!f && member_of(t->def, n->s) && member_of(t->def, n->s)->k == D_FUNCTION && member_of(t->def, n->s)->nfields == 1) mend_field(n->at, n->s, fmt("%s()", n->s));
    if (!f && member_of(t->def, n->s)) fail(F, n->at, "%s is a function of %s: %s(...)", n->s, t->def->name, n->s);
    if (!f && t->def->f->lib && eq(t->def->name, "Match")) mend_field(n->at, n->s, one_of(" text value Value string ", n->s) ? "groups[0]" : one_of(" index Index ", n->s) ? "start" : one_of(" Groups captures Captures ", n->s) ? "groups" : n->s);
    if (!f && (eq(n->s, "value") || eq(n->s, "Value")) && !member_of(t->def, "value")) mend_no_value(n->at, n->s); /* DateTime? due: due.Value */
    if (!f && isupper((unsigned char)*n->s) && field_of(t->def, small_name(n->s))) mend_field(n->at, n->s, small_name(n->s)); /* match(this.q.Size), where Size is an enum too */
    if (!f) fail(F, n->at, "%s has no field %s%s", t->def->name, n->s, names_of(t->def, false));
    mention_field(F, n->at, f, false);
    n->field = f;
    if (t->def->nkept && !is_this(n->a)) field_in_all(n, t->def, f);
    return wide(f->t);
  }
  case N_BUILD: return check_build(n);
  case N_TRY: {
    Type *t = real(check(n->a)), *r = real(I->rt);
    if (t->k != T_RESULT) fail(F, n->at, "try needs a Result but this is %s", tname(t));
    if (r->k != T_RESULT) fail(F, n->at, "%s gives no Result, so try cannot pass the error on: match on it here", I->d->name);
    n->field = 0;
    n->i = !n->s && core(r->key)->k == T_TEXT && (core(t->key)->k == T_ENUM || core(t->key)->k == T_STRUCT); /* text=try file.read(path); where errors are texts: what $"{e}" gives */
    if (n->i) return wide(t->of);
    if (n->s) {
      Def *owner = 0;
      n->field = find_case(F, n->at, n->s, &owner);
      if (!n->field || n->field->nsub != 1) fail(F, n->at, "%s is not a case that holds one value", n->s);
      if (!error_fits(n->field->sub[0].t, t->key)) fail(F, n->at, "%s holds %s but the error is %s", n->s, tname(n->field->sub[0].t), tname(t->key));
      if (!same(r->key, &owner->type)) fail(F, n->at, "%s gives errors of %s, not %s", I->d->name, tname(r->key), owner->name);
    } else if (!error_fits(r->key, t->key)) fail(F, n->at, "%s gives errors of %s but this one is %s: write try f(x) as Case", I->d->name, tname(r->key), tname(t->key));
    return wide(t->of);
  }
  case N_CALL: {
    Type *t = check_call(n);
    if (n->inst || n->foreign || !n->v || (library[n->v - 1].changes && library[n->v - 1].b != B_PUSH && library[n->v - 1].b != B_INSERT)) spill();
    else if (library[n->v - 1].changes) fill(n->kids[0]);
    return t;
  }
  case N_SPAWN: {
    Type *t = new_type(T_TASK), *r = check(n->a);
    if (!n->a->inst || n->a->k != N_CALL) fail(F, n->at, n->a->foreign ? "%s is a C function: write a function that calls it, and spawn that" : n->a->v ? "%s belongs to the library: write a function that calls it, and spawn that" : "%s is a variable: spawn needs the name of a function", !n->a->foreign && n->a->v ? library[n->a->v - 1].name : n->a->s);
    t->of = real(r)->k == T_NONE ? &t_none : r;
    return t;
  }
  default: fail(F, n->at, "not a value");
  }
}
static Type *check(Node *n) { return n->t = check_(n); }

/* ---------- statements ---------- */
static bool part_open(Type *t) { t = real(t); return t->k == T_OPEN || (t->of && part_open(t->of)) || (t->key && part_open(t->key)); }
static Type *as_function(Type *t) { return t->def ? function_type(t->def) : t->lib ? 0 : t; } /* int(int), not the function itself */
static bool meet(Type *a, Type *b) { /* one of them was not known when its variable was made. n=counts.get(word);if(n==null){n=0;} tells what is in counts. the next round knows it from the start */
  Type *x = real(a), *y = real(b);
  if (equal_type(x, y)) return true;
  if (!part_open(x) && !part_open(y)) return false;
  if (x->k == T_OPEN || y->k == T_OPEN) return false;
  if (x->k == T_MAYBE && y->k != T_MAYBE) return real(x->of)->k == T_OPEN && y->k != T_NONE && same(x->of, b);
  if (y->k == T_MAYBE && x->k != T_MAYBE) return real(y->of)->k == T_OPEN && x->k != T_NONE && same(y->of, a);
  return x->k == y->k && same(a, b);
}
static void merge(Var *a, int na, Var *b) { /* into vars: a and b are two ways to get here */
  for (int i = 0; i < na; i++) {
    Var r = a[i];
    if (a[i].gone || b[i].gone) { r.gone = true; r.mixed = true; }
    else if (a[i].unset || b[i].unset) { r = a[i].unset ? b[i] : a[i]; r.unset = r.mixed = true; }
    else if (a[i].mixed || b[i].mixed) { r.mixed = true; if (!r.was) r.was = b[i].slot != r.slot || !b[i].was ? b[i].slot->type : b[i].was; }
    else if (a[i].slot != b[i].slot) {
      Type *x = real(a[i].slot->type), *y = real(b[i].slot->type);
      if (x->k == T_NULL) { becomes(r.name, y); r = b[i]; }
      else if (y->k == T_NULL) becomes(r.name, x);
      else if (x->k == T_MAYBE && plain(y) && equal_type(x->of, held_function(r.name, y))) also_null(r.name, y); /* the next round has one place for both */
      else if (y->k == T_MAYBE && plain(x) && equal_type(y->of, held_function(r.name, x))) { also_null(r.name, x); r = b[i]; }
      else if (x->k == T_FN && y->k == T_FN && as_function(x) && as_function(y) && equal_type(as_function(x), as_function(y))) { /* f=twice; on one, f=half; on the other */
        Known k = {r.name, as_function(x)};
        ADD(wider, nwider, k);
        again = true;
      } else if (meet(a[i].slot->type, b[i].slot->type)) { unsure = joined = r.mixed = true; r.was = b[i].slot->type; }
      else { r.mixed = true; r.was = b[i].slot->type; }
    }
    r.some = a[i].some && b[i].some;
    vars[i] = r;
  }
}
static bool returns_(Node *n) {
  if (!n || n->k == N_FN) return false;
  if (n->k == N_RETURN || n->k == N_TRY || returns_(n->a) || returns_(n->b) || returns_(n->c) || returns_(n->d)) return true;
  for (int i = 0; n->kids && i < n->n; i++) if (returns_(n->kids[i])) return true;
  return false;
}
static bool never_back(Node *n, int deep) { /* fail(text,2); where its last line is process.exit(code); and no return stands in it */
  if (!n || deep > 8) return false;
  if (n->k == N_BLOCK) return n->n && never_back(n->kids[n->n - 1], deep);
  if (n->k == N_IF) return n->c && never_back(n->b, deep) && never_back(n->c, deep);
  if (n->k == N_MATCH) { for (int i = 0; i < n->n; i++) if (!never_back(n->kids[i]->b, deep)) return false; return n->n > 0; }
  if (n->k != N_EXPR) return false;
  if (ends_program(n)) return true;
  if (n->a->k != N_CALL || !n->a->s) return false;
  if (deep && !n->a->v && !n->a->inst && eq(n->a->s, "exit") && n->a->a && n->a->a->k == N_NAME && eq(n->a->a->s, "process")) return true; /* that function was not looked at yet */
  Def *d = n->a->inst ? n->a->inst->d : deep && !n->a->a && !strchr(n->a->s, '.') ? find_def(F, n->a->at, n->a->s, D_FUNCTION, D_FUNCTION) : 0;
  return d && d->k == D_FUNCTION && !d->f->lib && !d->outer && d->body && !returns_(d->body) && never_back(d->body, deep + 1);
}
static bool plain_end; /* fail(text); return 0; is no mistake: that fail never comes back is not written there */
static bool ends(Node *n) { /* does control never pass the end of n? */
  switch (n->k) {
  case N_RETURN: case N_BREAK: case N_CONTINUE: return true;
  case N_EXPR: return plain_end ? ends_program(n) : never_back(n, 0);
  case N_BLOCK: return n->n && ends(n->kids[n->n - 1]);
  case N_IF: return n->c && ends(n->b) && ends(n->c);
  case N_MATCH: for (int i = 0; i < n->n; i++) if (!ends(n->kids[i]->b)) return false; return n->n > 0;
  case N_WHILE: return n->a->k == N_BOOL && n->a->v && !n->i;
  default: return false;
  }
}
static bool has_break(Node *n) {
  if (!n) return false;
  if (n->k == N_BREAK) return true;
  if (n->k == N_WHILE || n->k == N_FOR) return false;
  if (n->k == N_IF) return has_break(n->b) || has_break(n->c);
  if (n->k == N_ARM) return has_break(n->b);
  if (n->k == N_BLOCK || n->k == N_MATCH) for (int i = 0; i < n->n; i++) if (has_break(n->kids[i])) return true;
  return false;
}
static Var *broken, *continued; /* the variables where a break leaves the innermost loop, and where a continue goes to its next round, or 0 */
static int broken_n;
static void check_loop(Node *n, Node *body, char *name, Type *of) {
  int base = nvars, keep_n = broken_n;
  Var *keep = broken, *keep_continued = continued;
  Filled was = filled_now();
  broken_n = base;
  for (int round = 0;; round++) {
    Var *before = snap();
    broken = continued = 0;
    nfilled = 0;
    if (name) { n->slot = slot_for(name, of, n); if (written && written->k == D_STRUCT && field_of(written, name)) mend_bound(n->at, name, false); else if (find_var(name) && !read_behind(n->at, name)) mend_bound(n->at, name, false); new_var(name, n->slot, n->at); }
    if (n->k == N_WHILE) { value(&n->a); only(n->a, &t_bool); known(n->a, true); }
    loops++;
    check_block(body);
    loops--;
    nvars = base;
    n->outside = base;
    n->before = before;
    if (continued && ends(body)) memcpy(vars, continued, sizeof *vars * (size_t)base);
    else if (continued) { Var *end = snap(); merge(end, base, continued); }
    Var *after = snap();
    bool changed = false;
    for (int i = 0; i < base; i++) changed |= ((before[i].slot != after[i].slot || before[i].gone != after[i].gone) && !before[i].mixed) || (before[i].some && !after[i].some);
    merge(before, base, after);
    if (round > 2) for (int i = 0; i < base; i++) vars[i].some = false; /* one variable can tell the next, one round each: enough */
    if (!changed || round > 8) break;
  }
  filled_after(was);
  if (n->k == N_WHILE) known(n->a, false);
  if (broken) filled_after(was);
  if (broken && n->k == N_WHILE && n->a->k == N_BOOL && n->a->v) memcpy(vars, broken, sizeof *vars * (size_t)base);
  else if (broken) { Var *end = snap(); merge(end, base, broken); }
  broken = keep;
  continued = keep_continued;
  broken_n = keep_n;
}
static void check_set(Node *n) {
  Type *t = check(n->b);
  if (real(t)->k == T_NONE) fail(F, n->b->at, "this gives no value");
  if (n->a->k == N_FIELD) {
    if (!F->lib && strstr(F->text, n->a->s) && !eq(n->a->s, "this")) {
      Type *of = check(n->a->a);
      Def *sets = of && core(of)->k == T_STRUCT && !field_of(core(of)->def, small_name(n->a->s)) ? member_of(core(of)->def, fmt("set_%s", small_name(n->a->s))) : 0;
      if (sets && sets->k == D_FUNCTION && sets->nfields == 2) mend_setter(n), fail(F, n->a->at, "%s is a function: write .set_%s(...)", n->a->s, small_name(n->a->s));
    }
    check(n->a);
    not_constant(n->a);
    if (n->a->field && !n->a->v) not_flat(n->a->a->t);
    if (n->a->value || !n->a->field || n->a->v) fail(F, n->a->at, "cannot change this");
    spill_way(n->a->s, false);
    if (keep_field(n->b, n->a->field)) dirty = true;
    n->a->t = wide(n->a->field->t);
    return;
  }
  if (n->a->k == N_INDEX) {
    check(n->a);
    not_constant(n->a);
    if (core(n->a->a->t)->k == T_TEXT) fail(F, n->a->at, "a string does not change: cs=s.chars();cs[i]=c;s=cs.text();");
    keep_in(n->b, n->a->a->t, "this list");
    n->a->t = wide(real(n->a->a->t)->of);
    return;
  }
  char *name = n->a->s;
  n->t = 0;
  if (!n->te && n->b->k == N_INT && n->b->s && !find_var(name)) fail(F, n->b->at, "this number does not fit in the 64 bits of an int: write i128 %s=...; or u64 %s=...;", name, name);
  if (n->te) { /* u32 h=5;  u8[] d=[]; */
    Type *w = type_of(F, n->te), *is = core(t);
    if (n->v && find_var(name)) fail(F, n->a->at, "there is a variable %s already, and it has its type from where it begins: %s=...; or another name", name, name);
    if (w->k == T_INT && is->k == T_FLOAT) fail(F, n->b->at, "%s is %s but this is float: math.floor(x) or math.round(x)", name, tname(w));
    keep(n->b, &w, name);
    if (numeric(core(w))) n->t = w;
    t = real(t)->k == T_NULL ? t : wide(w);
  }
  for (int i = 0; I && i < I->d->nfields && i < nvars; i++) if (eq(vars[i].name, name) && eq(I->d->fields[i].name, name)) altered(I->d, i | RENEWED);
  spill_way(name, true);
  if (isupper((unsigned char)name[0]) && !find_def(F, n->a->at, name, D_CONST, D_CONST)) mend_capital(n->a->at, name);
  if (isupper((unsigned char)name[0])) fail(F, n->a->at, "%s is a constant", name);
  if (eq(name, "this")) fail(F, n->a->at, "%s is a word of the language", name);
  Var *v = find_var(name);
  Type *r = real(t);
  if (v && !v->mixed) {
    Type *o = real(v->slot->type);
    if (r->k == T_MAYBE && real(r->of)->k == T_OPEN && o->k != T_NULL && core(o)->k != T_OPEN && !endless(o, real(r->of))) { real(r->of)->of = core(o); r = real(t); } /* x=channel.receive(); before anything was sent: what comes is what x was */
    if (o->k == T_NULL && r->k != T_NULL) { becomes(name, t); v->slot = slot_for(name, t, v->slot->by); }
    else if (r->k == T_NULL) also_null(name, o);
    else if (r->k == T_MAYBE && plain(o) && equal_type(r->of, o)) also_null(name, o);
    else if (o->k == T_MAYBE && equal_type(core(o), core(r))) {}
    else if (o->k == T_FN && r->k == T_FN ? !equal_type(o, r) : (numeric(o) && numeric(r)) ? !equal_type(o, r) : !same(v->slot->type, t)) v->slot = slot_for(name, t, v->slot->by);
  } else if (v) { v->slot = slot_for(name, t, v->slot->by); v->mixed = v->gone = v->unset = false; v->was = 0; }
  else { new_var(name, slot_for(name, t, n), n->a->at); v = &vars[nvars - 1]; }
  n->outside = (int)(v - vars);
  if (plain_whole(v->slot->type) && core(t)->k == T_INT) { Whole w = {v->slot, n}; ADD(wholes, nwholes, w); }
  v->some = real(v->slot->type)->k == T_MAYBE && r->k != T_MAYBE && r->k != T_NULL;
  n->a->slot = v->slot;
  n->a->value = 0;
  n->a->t = v->slot->type;
}
static void check_pattern(Node *p, Type *t, bool alone) {
  if (p->k == N_NULL) { p->t = &t_null; return; }
  if (p->k != N_CASE) {
    check(p);
    if (p->k != N_INT && p->k != N_TEXT && p->k != N_BOOL && p->k != N_CHAR) fail(F, p->at, "a pattern is a case, a number, a character, a text or null");
    only(p, t);
    return;
  }
  p->t = t;
  p->value = 0;
  p->field = 0;
  Field *sub = 0;
  int nsub = 0;
  Type *held = 0;
  if (t->k == T_RESULT) {
    if (!eq(p->s, "Ok") && !eq(p->s, "Err")) fail(F, p->at, "a Result is Ok(value) or Err(error)");
    p->i = eq(p->s, "Ok");
    held = p->i ? t->of : t->key;
    nsub = 1;
  } else if (t->k == T_ENUM) {
    char *name = last_part(p->s), *left = name > p->s ? slice(p->s, 0, (int)(name - p->s) - 1) : 0;
    Def *said = left ? lookup(F, p->at, left, D_ENUM, D_ENUM) : 0;
    if (said && !copy_of(t->def, said)) fail(F, p->at, "this is %s, not %s", t->def->name, left);
    p->field = field_of(t->def, name);
    if (!p->field) fail(F, p->at, "%s has no case %s%s", t->def->name, name, names_of(t->def, false));
    mention_field(F, p->at, p->field, false);
    sub = p->field->sub;
    nsub = p->field->nsub;
  } else {
    if (p->v) fail(F, p->at, "%s has no cases", tname(t));
    p->t = constant(p, p->s);
    only(p, t);
    if (p->value->k != N_INT && p->value->k != N_TEXT && p->value->k != N_CHAR) fail(F, p->at, "a pattern is a case, a number, a character, a text or null");
    return;
  }
  if (!p->v) return;
  if (p->n != nsub) fail(F, p->at, "%s holds %d values", p->s, nsub);
  if (!alone && nsub) fail(F, p->at, "a pattern with names stands alone");
  if (!p->kids) for (int i = 0, k = 0; i < p->n; i++) { Node *name = node(0, N_NAME, p->at); name->s = p->names[i]; ADD(p->kids, k, name); }
  for (int i = 0; i < p->n; i++) {
    if (eq(p->names[i], "_")) continue;
    for (int j = 0; j < nsub && sub; j++) if (i != j && eq(p->names[i], sub[j].name)) fail(F, p->at, "%s is value %d of %s, not value %d", p->names[i], j + 1, p->s, i + 1);
    Slot *s = slot_for(p->names[i], wide(sub ? sub[i].t : held), p);
    p->kids[i]->slot = s;
    p->kids[i]->t = s->type;
    if (written && written->k == D_STRUCT && field_of(written, p->names[i])) mend_bound(p->at, p->names[i], false);
    else if (find_var(p->names[i])) mend_bound(p->at, p->names[i], false);
    new_var(p->names[i], s, p->at);
  }
}
static void check_match(Node *n) {
  check(n->a);
  bool nulls = false;
  for (int i = 0; i < n->n; i++) for (int j = 0; j < n->kids[i]->n; j++) nulls |= n->kids[i]->kids[j]->k == N_NULL;
  if (!nulls) { if (null_or_flat(n->a->t)) there(&n->a); else used(&n->a); }
  Type *t = core(n->a->t);
  if (t->k == T_FLOAT || t->k == T_FN || t->k == T_NONE || (is_ref(t) && t->k != T_ENUM && t->k != T_RESULT && !nulls)) fail(F, n->a->at, "cannot match on %s", tname(t));
  int base = nvars;
  Var *before = snap(), *sum = 0;
  Filled was = filled_now();
  bool rest = false, *covered = need((size_t)(t->k == T_ENUM ? t->def->nfields : 2) + 1);
  for (int i = 0; i < n->n; i++) {
    Node *arm = n->kids[i];
    if (rest) fail(F, arm->at, "nothing is left for this pattern");
    rest = !arm->n;
    memcpy(vars, before, sizeof *vars * (size_t)base);
    filled_again(was);
    for (int j = 0; j < arm->n; j++) {
      Node *p = arm->kids[j];
      check_pattern(p, t, arm->n == 1);
      int c = p->k == N_CASE && t->k == T_ENUM ? (int)(p->field - t->def->fields) : t->k == T_RESULT && p->k == N_CASE ? p->i : t->k == T_BOOL && p->k == N_BOOL ? (int)p->v : -1;
      if (c >= 0 && covered[c]) fail(F, p->at, "nothing is left for this pattern");
      if (c >= 0) covered[c] = true;
    }
    check_block(arm->b);
    nvars = base;
    if (ends(arm->b)) continue;
    if (sum) { Var *now = snap(); merge(sum, base, now); }
    sum = snap();
  }
  memcpy(vars, sum ? sum : before, sizeof *vars * (size_t)base);
  filled_after(was);
  if (rest) return;
  if (t->k == T_ENUM) { for (int c = 0; c < t->def->nfields; c++) if (!covered[c]) fail(F, n->at, "%s.%s is not covered", t->def->name, t->def->fields[c].name); }
  else if (t->k == T_RESULT) { if (!covered[0] || !covered[1]) fail(F, n->at, "%s is not covered", covered[0] ? "Ok(value)" : "Err(error)"); }
  else if (t->k != T_BOOL || !covered[0] || !covered[1]) fail(F, n->at, "add _ for everything else");
}
static Node *asked; /* the last line of a test */
static void check_statement_(Node *n) {
  switch (n->k) {
  case N_BLOCK: {
    bool keep = in_raw;
    in_raw |= n->v;
    check_block(n);
    in_raw = keep;
    break;
  }
  case N_EXPR:
    if (n == asked) { value(&n->a); only(n->a, &t_bool); break; }
    check(n->a);
    if (n->a->k == N_SPAWN) { /* it belongs to the program */
      if (real(real(n->a->t)->of)->k == T_RESULT) fail(F, n->a->at, "the Result of %s would be ignored: match on it in a function that gives nothing, and spawn that", n->a->a->s);
      break;
    }
    if (n->a->k != N_CALL && n->a->k != N_TRY) fail(F, n->a->at, "this value is not used");
    if (real(n->a->t)->k == T_RESULT) fail(F, n->a->at, "this Result is ignored: match on it, or write try");
    break;
  case N_SET:
    check_set(n);
    if (n->floats && n->b->t) { Entry e = {0, n, F}; ADD(floats_, nfloats, e); }
    if (n->fmt && eq(n->fmt, "int")) {
      if (n->b->t && core(n->b->t)->k == T_INT) mend_whole(n);
      if (n->b->t && core(n->b->t)->k == T_CHAR && !F->lib) mend_as_code(n->b), fail(F, n->b->at, "%s needs int but this is char", n->a->s);
      if (n->b->t && core(n->b->t)->k != T_OPEN) fail(F, (int)n->v, "a variable is written without a type: %s=...;", n->a->s);
    } else if (n->fmt && n->b->t) mend_float(n, core(n->b->t)->k == T_INT), fail(F, (int)n->v, "a variable is written without a type: %s=...;", n->a->s);
    break;
  case N_DESTROY:
    not_flat(check(n->a));
    spill();
    if (n->a->value || (n->a->k == N_FIELD && (!n->a->field || n->a->v))) fail(F, n->a->at, "cannot destroy this");
    if (n->a->t && core(bare(n->a->t))->k == T_ENUM) fail(F, n->a->at, "a value of an enum ends by itself, like a number. destroy takes an object: a struct, a list, a Map");
    if (n->a->k == N_FIELD) { if (plain(n->a->field->t)) { n->a->field->t = maybe(n->a->field->t); dirty = true; } }
    else if (n->a->k == N_INDEX && !is_ref(n->a->t)) fail(F, n->a->at, "xs.remove(i) takes an element out");
    if (n->a->k == N_NAME) { Var *v = find_var(n->a->s); v->gone = v->mixed = true; }
    break;
  case N_IF: {
    value(&n->a);
    only(n->a, &t_bool);
    int base = nvars;
    Var *before = snap();
    Filled was = filled_now();
    known(n->a, true);
    check_block(n->b);
    Filled then = filled_now();
    filled_again(was);
    nvars = base;
    Var *one = snap();
    memcpy(vars, before, sizeof *vars * (size_t)base);
    known(n->a, false);
    if (n->c) { if (n->c->k == N_IF) check_statement(n->c); else check_block(n->c); }
    if (n->c && ends(n->c)) filled_again(then);
    else if (!ends(n->b)) filled_both(then);
    nvars = base;
    Var *two = snap();
    if (ends(n->b)) memcpy(vars, two, sizeof *vars * (size_t)base);
    else if (n->c && ends(n->c)) memcpy(vars, one, sizeof *vars * (size_t)base);
    else merge(one, base, two);
    break;
  }
  case N_MATCH: check_match(n); break;
  case N_WHILE: n->i = has_break(n->b); check_loop(n, n->b, 0, 0); break;
  case N_FOR: if (n->a->k == N_RANGE) check(n->a); else value(&n->a); check_loop(n, n->b, n->s, element(n->a)); break;
  case N_BREAK:
    if (!loops) fail(F, n->at, "break outside a loop");
    if (broken) { Var *now = snap(); merge(broken, broken_n, now); broken = snap(); memcpy(vars, now, sizeof *vars * (size_t)nvars); }
    else broken = snap();
    break;
  case N_CONTINUE:
    if (!loops) fail(F, n->at, "continue outside a loop");
    if (continued) { Var *now = snap(); merge(continued, broken_n, now); continued = snap(); memcpy(vars, now, sizeof *vars * (size_t)nvars); }
    else continued = snap();
    break;
  case N_RETURN:
    if (n->a) check(n->a);
    if (!n->a && real(I->rt)->k != T_NONE) fail(F, n->at, "return needs %s", tname(I->rt));
    if (n->a && real(I->rt)->k == T_NONE) fail(F, n->at, "%s is void: leave out the value, or write the type of the result in front of the name", I->d->name);
    if (n->a && !equal_type(n->a->t, I->rt) && adapts(core(n->a->t), core(I->rt)) && core(I->rt)->k != T_ENUM) { /* always a copy of what is promised: say so to the callers */
      bool known = false;
      for (int i = 0; i < ngives; i++) known |= gives[i].d == I->d && same_values(I->d, gives[i].pt, I->pt);
      if (!known) { Gives g = {I->d, I->pt, core(n->a->t), I->rt}; ADD(gives, ngives, g); dirty = true; return; }
    } else if (n->a && !equal_type(n->a->t, I->rt)) for (int i = 0; i < ngives; i++) if (gives[i].d == I->d && same_values(I->d, gives[i].pt, I->pt) && !equal_type(gives[i].rt, gives[i].declared) && adapts(core(n->a->t), core(gives[i].declared))) {
      gives[i].rt = gives[i].declared; /* not always the same copy */
      dirty = true;
      return;
    }
    if (n->a && keep(n->a, &I->rt, "the result")) { I->d->null = true; dirty = true; }
    break;
  default: fail(F, n->at, "not a statement");
  }
}
/* best=null; for(x in xs){if(best==null||x<best){best=x;}}: while a variable has only been null, a mistake may come from that alone.
   go on, the code behind it may tell what the variable is for. if it does, everything is checked again, if not the mistake is real */
static void check_statement(Node *n) {
  jmp_buf keep;
  memcpy(keep, give_up, sizeof keep);
  File *keep_f = F;
  Type **keep_env = env;
  Def *keep_w = written, *keep_h = home;
  Here *keep_here = here;
  int keep_vars = nvars, keep_loops = loops, keep_n = broken_n;
  bool keep_raw = in_raw;
  Var *keep_broken = broken;
  volatile bool inside = false; /* a mistake in the block itself comes back here too: not once more then */
  if (!setjmp(give_up)) {
    check_statement_(n);
    if (in_body && (skipped || doubt)) make_weak();
  }
  else {
    bool on = !unsure && (put_now || skipped) && in_body;
    if (!unsure && !on) { memcpy(give_up, keep, sizeof keep); longjmp(give_up, 1); }
    in_raw = keep_raw;
    F = keep_f;
    env = keep_env;
    written = keep_w;
    home = keep_h;
    here = keep_here;
    nvars = keep_vars;
    loops = keep_loops;
    broken = keep_broken;
    broken_n = keep_n;
    if (on) put_off = skipped = true;
    bool more = !inside;
    inside = true;
    if (more && n->k == N_IF) { check_block(n->b); if (n->c) check_statement(n->c); }
    if (more && n->k == N_WHILE) { loops++; check_block(n->b); loops--; }
  }
  memcpy(give_up, keep, sizeof keep);
}
static void check_lines(Node *n, int count) {
  static Slot nothing = {.type = &t_none};
  Here now = {n, 0, here};
  here = &now;
  for (int i = 0; i < count; i++) {
    now.i = i;
    for (int j = 0; j < nlifted; j++) if (lifted[j].block == n && !find_var(lifted[j].name) && (n->kids[i]->k == N_IF || n->kids[i]->k == N_MATCH) && gives_first(n->kids[i], lifted[j].name) && !declares(n->kids[i], lifted[j].name)) {
      add_var(lifted[j].name, &nothing);
      vars[nvars - 1].unset = vars[nvars - 1].mixed = true;
    }
    plain_end = true;
    bool over = i && ends(n->kids[i - 1]);
    plain_end = false;
    if (over && !(i == n->n - 1 && n->kids[i]->k == N_RETURN && n->kids[i - 1]->k != N_RETURN)) { /* whatever is not known yet changes nothing about it: no doubt */
      complain(F, n->kids[i]->at, "this can never run");
      unsure = false;
      doubt = 0;
      longjmp(give_up, 1);
    } /* a last return after a match or a loop that always returns does no harm */
    check_statement(n->kids[i]);
  }
  here = now.up;
}
static void check_block(Node *n) {
  int keep_vars = nvars;
  check_lines(n, n->n);
  nvars = keep_vars;
}
