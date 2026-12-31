/* how long does an object last? nobody writes it: this finds out. included by fractal.c, between check.c and write.c */

/* What a function makes is gone when it ends, or with the round of the loop that made it, unless something needs it longer. Every value has a level: how many
   loops are around the block that it lives in. 0 is the function itself, and what lives longer has a smaller one.
   Two things are found together, until nothing changes any more: demand() goes from the places that hold a value to where it was made, and says how long it is
   needed. visit() goes the other way, and says what a value can be and how long it lives.

   What goes into an object that was there before the function is made where that lives. Where this cannot be known, the line that puts it there makes it last as
   long, with all that it refers to: see rt_store. `up` says that this may happen to a value, so that nobody relies on its level. */
enum { OUTER = -2, CALLER = -1, NEVER = 99 }; /* more levels: older than this function, its caller, nobody needs it */
#define ANYTHING (1ull << 63) /* is, part and holds have a bit for each parameter, and these two */
#define RESULT 62
#define MINE (1ull << RESULT) /* what the function makes for its caller */
#define LEAVES (1ull << 61) /* only while a function is looked at: something in it is returned, without the rest */
#define GIVEN (LEAVES - 1)
#define PLACE(i) ((i) < 60 ? (i) : 60) /* the last one stands for all that come after it */
#define IT 64
static const Life nothing = {NEVER, -NEVER, NEVER, NEVER, 0, 0, 0};
static int around; /* loops around the statement that is looked at */
static Node *nest[256];
static bool moved; /* something new was found */
static bool telling; /* everything is known: write it down, and say what is wrong */
static bool pulling; /* the second time: who else needs the values of the variables that a loop gives new ones */
static Slot *spoiled;
static Slot giving; /* stands for what the function returns: a loop makes many, and one of them goes to the caller */

static int least(int a, int b) { return a < b ? a : b; }
static void lower(int *x, int level) { if (level < *x) { *x = level; moved = true; } }
static uint64_t every(Life a) { return a.is | a.part | a.holds; }
static uint64_t bit_of(int i) { return 1ull << PLACE(i); }
static Life either(Life a, Life b) { return (Life){least(a.lo, b.lo), a.hi > b.hi ? a.hi : b.hi, least(a.in, b.in), least(a.need, b.need), a.is | b.is, a.part | b.part, a.holds | b.holds}; }
static void join(Life *a, Life b) { /* a variable can be this too */
  Life c = either(*a, b);
  if (c.lo != a->lo || c.hi != a->hi || c.in != a->in || c.is != a->is || c.part != a->part || c.holds != a->holds) moved = true;
  *a = c;
}
static Life part_of(Life a) { return a.lo == NEVER ? a : (Life){least(a.lo, a.in), a.hi, least(a.lo, a.in), a.need, 0, every(a), a.holds}; }
static Life made_at(int level, uint64_t up) { return (Life){up ? OUTER : level, level, NEVER, NEVER, level == CALLER ? MINE : 0, up, 0}; }
static bool of_text(Node *n) { return n->t && core(n->t)->k == T_TEXT; }
static Built which(Node *n) { return library[n->v - 1].b; }
static bool of_library(Node *n) { return n->k == N_CALL && n->v && !n->inst && !n->foreign && !n->te; }
static bool kept_map(Node *n) { return of_library(n) && which(n) == B_KEPT; } /* it was there before */
static bool new_one(Node *n) { return n->k == N_FIELD && n->v && !n->value; } /* State.Idle of an enum with cases that hold values: there is one for the whole program */
static bool only_counts(Node *n) { /* [x for x in xs if ...].length(), [f(x) for x in xs].sum(): nobody needs the list, only how many there are or what they give together */
  if (!of_library(n) || n->n != 1 || (which(n) != B_LENGTH && which(n) != B_SUM)) return false;
  Node *c = n->kids[0];
  if (c->k != N_COMP || c->value || !c->slot) return false;
  TKind of = real(real(c->t)->of)->k;
  return of == T_INT || of == T_FLOAT || (which(n) == B_LENGTH && (of == T_BOOL || of == T_CHAR || c->a->k == N_NAME));
}
static bool only_joins(Node *n) { /* [f(x) for x in xs if ...].join(", ") and [c for c in s if ...].text(): the text grows, no list of its parts is made */
  if (!of_library(n) || !n->n || n->kids[0]->k != N_COMP || n->kids[0]->value || !n->kids[0]->slot) return false;
  TKind of = real(real(n->kids[0]->t)->of)->k;
  if (which(n) == B_TEXT) return n->n == 1 && of == T_CHAR && real(n->t)->k == T_TEXT;
  Node *between = n->n == 2 ? n->kids[1] : 0;
  return between && of == T_TEXT && eq(library[n->v - 1].name, "list.join") && (between->k == N_TEXT || between->k == N_NAME);
}
static bool gives_part(Node *n) { if (!of_library(n)) return false; Built b = which(n); return b == B_GET || b == B_POP || b == B_REMOVE || b == B_TAKE || (b == B_JOIN && coroutines); }
static Node *maker(Node *n) { /* what makes the object that n gives, or 0: it existed before */
  while (n->k == N_SOME) n = n->a;
  if (!is_ref(n->t)) return 0;
  if (n->value) return n;
  if (n->k == N_CALL) return gives_part(n) || kept_map(n) ? 0 : n;
  return n->k == N_BUILD || n->k == N_LIST || n->k == N_COMP || n->k == N_SPAWN || n->k == N_SLICE ? n : 0;
}
static bool only_new(Node *m) { /* nobody else can have what it gives */
  if (m->value) return false;
  if (m->k == N_CALL && m->inst && m->inst->d->known) return false;
  return m->k != N_CALL || m->te || m->foreign || of_library(m) || (m->inst && !(m->inst->d->gives.is & ~MINE || m->inst->d->gives.part));
}

static bool its_own(Node *m) { /* nothing that was there before refers to what m makes, or to something in it: it can belong to what takes it, and end with that */
  if (m->k != N_CALL || of_library(m) || m->te || m->foreign) return true;
  if (!m->inst) return false;
  Def *d = m->inst->d;
  return !d->known && !((d->gives.part | d->gives.holds) & MINE) && !(d->keeps && d->keeps[RESULT]);
}

/* ---------- how long is it needed? ---------- */
static bool late; /* FRACTAL_LATE, for tests: nothing ends before its function does */
static void rise(uint64_t *x, uint64_t up) { if ((*x | up) != *x) { *x |= up; moved = true; } }
static void stands(Node *n, int level, int in, uint64_t up) { if (!pulling) { lower(&n->level, level); lower(&n->inner, in); rise(&n->up, up); } }
static void demand_part(Node *n, int level, int in, uint64_t up);
static bool turned(Node *n) { /* for(...){state=step(state);} row=state.rows[0]; what is read behind the loop is of the last value, and before it of the first one: no round ends these */
  Slot *s = n->slot;
  Node *l = n->round;
  while (l && l->level > s->home) l = l->round;
  return s->again && s->turns && !s->turns_more && l != s->turns;
}
static void demand(Node *n, int level, int in, uint64_t up) { /* the value of n lasts to this level, what is in it to that one. up: it may go into what these parameters hold, or something that is not known */
  if (pulling && up) level = least(level, 0);
  if (!n || (level == NEVER && in == NEVER && !up) || (!is_ref(n->t) && !(pulling && of_text(n)))) return;
  if (n->value) { stands(n, level, in, up); return; }
  int below = least(level, in);
  switch (n->k) {
  case N_NAME:
    if (!n->slot) return;
    if (pulling) { if (!turned(n)) lower(&n->slot->pull, below); }
    else { if (level >= 0) lower(&n->slot->until, level); lower(&n->slot->need, level); lower(&n->slot->inner, in); rise(&n->slot->up, up); }
    return;
  case N_SOME: demand(n->a, level, in, up); return;
  case N_FIELD: if (!new_one(n)) demand_part(n->a, below, below, up); return;
  case N_INDEX: demand_part(n->a, below, below, up); return;
  case N_SLICE: if (of_text(n)) demand(n->a, level, in, up); else { stands(n, level, in, up); if (up) demand_part(n->a, NEVER, NEVER, up); } return;
  case N_BUILD: case N_LIST: case N_COMP: case N_SPAWN: stands(n, level, in, up); return;
  case N_CALL:
    if (of_text(n)) { /* it can be a part of what was given, except when a function gave it */
      if (of_library(n)) for (int i = 0; i < n->n; i++) demand_part(n->kids[i], below, below, up);
      return;
    }
    if (gives_part(n)) { demand_part(n->kids[0], below, below, up); return; }
    stands(n, level, in, up);
    if (n->te || n->foreign || of_library(n)) return;
    for (int i = 0; i < n->n; i++) {
      Life *g = n->inst ? &n->inst->d->gives : 0;
      if (!g || g->is & bit_of(i)) demand(n->kids[i], level, in, up);
      if (g && n->inst->d->stands_in & bit_of(i) && below == CALLER && !n->round) demand(n->kids[i], below, below, up); /* return make(3,[inner]); all of it leaves, so it is made there at once */
      else if (!g || (g->part | g->holds) & bit_of(i)) demand_part(n->kids[i], below, below, up);
    }
    return;
  default: return;
  }
}
static void demand_part(Node *n, int level, int in, uint64_t up) { /* something in n is needed. what leaves the function does so without the rest of n */
  if (level < 0 || in < 0) up |= LEAVES;
  demand(n, level < 0 ? NEVER : level, in < 0 ? NEVER : in, up);
}
static void demand_as(Node *n, Slot *s, bool part) { /* the variable can be n, or a part of it */
  int level = !pulling ? s->need : s->again ? s->home : s->pull; /* again: b=a; between two loops. b has it while the second one gives a and b new values */
  if (part) demand_part(n, level, s->inner, pulling ? 0 : s->up); else demand(n, level, s->inner, pulling ? 0 : s->up);
  if (!pulling && (s->need < 0 || s->inner < 0)) demand_part(n, least(s->home, s->until), least(s->home, s->until), 0); /* for(...){v=got.value;} return v; only that part leaves the function, but until then all of got has to be there */
}
/* for(...){got=step(v);v=got.value;} v has only a part of what step() made. so got ends with its round, and before that the part is taken out of it: see rt_renew_part.
   that is only so when nobody but got can refer to that part: step() made all of it, and got never is anything else */
static bool given(Slot *s);
static Node *without_some(Node *n);
static Field *kept_in(Node *n);
static bool all_new(Node *n) { /* what n gives was made there, with everything in it */
  n = without_some(n);
  if (n->k == N_NULL) return true;
  Node *m = maker(n);
  if (!m || m->k != N_CALL || m->value || !m->inst || m->te || m->foreign || of_library(m)) return false;
  Def *d = m->inst->d;
  return its_own(m) && !(every(d->gives) & (GIVEN | ANYTHING)) && !d->stands_in;
}
static Node *whole_of(Node *n) { /* got.value  got.lists[0] */
  n = without_some(n);
  while (!n->value && ((n->k == N_FIELD && !new_one(n)) || n->k == N_INDEX)) n = without_some(n->a);
  return n;
}
static Node **parted; /* of this function: the lines that take a part */
static int nparted;
static int path_of(Node *n, Node **path) { /* from the whole to the part */
  int k = 0;
  for (Node *r = whole_of(n); (n = without_some(n)) != r; n = n->a) { if (k == 16) return -1; path[k++] = n; }
  for (int i = 0; i < k / 2; i++) { Node *x = path[i]; path[i] = path[k - 1 - i]; path[k - 1 - i] = x; }
  return k;
}
static bool only_there(Node *n) { /* no line of the program puts what it reads from these fields anywhere else, so each part has one place in the whole */
  for (Node *r = whole_of(n); (n = without_some(n)) != r; n = n->a) if (n->k == N_FIELD && (!kept_in(n) || kept_in(n)->leaks & 7)) return false;
  return true;
}
static bool apart(Node *a, Node *b) { /* is neither of the two parts in the other one? */
  Node *x[16], *y[16];
  int n = path_of(a, x), m = path_of(b, y);
  if (n < 0 || m < 0) return false;
  for (int i = 0; i < n && i < m; i++) {
    if (x[i]->k != y[i]->k) return false;
    if (x[i]->k == N_FIELD && kept_in(x[i]) != kept_in(y[i])) return kept_in(x[i]) && kept_in(y[i]);
  }
  return n == m;
}
static bool by_part(Node *set, Slot *s) {
  Node *b = without_some(set->b), *r = whole_of(b);
  if (set->entire || late || r == b || r->value || !is_ref(s->type) || !is_ref(b->t) || is_cell(b->t) || !is_ref(r->t)) return false;
  Slot *u = r->k == N_NAME ? r->slot : 0;
  if (u) {
    if (u == s || !u->first || u->home <= s->home || u->mixed || u->in_case || given(u)) return false;
    bool there = false, more = set->level > u->home;
    for (int i = 0; i < nparted; i++) {
      if (parted[i] == set) { there = true; continue; }
      if (whole_of(parted[i]->b)->slot != u) continue;
      if (!apart(parted[i]->b, b)) return false;
      more = true;
    }
    if (!there) { ADD(parted, nparted, set); moved = true; }
    return !more || only_there(b);
  }
  return set->level > s->home && all_new(r);
}
static int part_level(Slot *s) { return s->need < 0 ? least(s->home, s->until) : s->need; } /* a part that leaves the function does so when that returns, and not before */
static void demand_set(Node *set, Slot *s) {
  if (pulling || !by_part(set, s)) { demand_as(set->b, s, false); return; }
  demand(whole_of(set->b), NEVER, least(part_level(s), s->inner < 0 ? NEVER : s->inner), s->up);
}
static void part_feeds(Node *n, Slot *v) { /* a part of what n gives goes to v */
  Node *r = whole_of(n);
  Slot *u = r->k == N_NAME ? r->slot : 0;
  if (!u) { if (!all_new(r)) spoiled = v; }
  else if (u->again) spoiled = u;
  else if (u->feeds) spoiled = u->feeds;
  else {
    for (int i = 0; i < u->nparts; i++) if (u->parts[i] == v) return;
    if (u->nparts == 4) spoiled = v; else { u->parts[u->nparts++] = v; moved = true; }
  }
}

/* ---------- does something else refer to it? ----------
   this.pos=Pos(x:1); in a loop: the old one would stay as long as this. but when nothing in the whole program puts what it reads from `pos` anywhere
   else, only variables can still refer to it. then it ends with the round, like a text that lost its place: see rt_drop. what leaves a list does so too.
   leaks() goes from the places that take a value to where that came from. 1: the value itself, 2: something in it. 4 and 8: the same, but it is only returned.
   16 and 32: something in it, but a field that was read on the way knows that. for a field, 4 says that something else refered already to what was put there */
static int inside_of(int how) { return (how & 3 ? 2 : 0) | (how & 12 ? 8 : 0) | (how & 48); }
static int behind(int how) { return (how & 19 ? 16 : 0) | (how & 44 ? 32 : 0); }
static Field *first_field(Def *d, const char *name) { /* as the struct has it that is not a copy */
  for (int i = 0; i < d->nfrom; i++) if (field_of(d->origin[i], name)) return first_field(d->origin[i], name);
  return field_of(d, name);
}
static Field *value_of_case(Field *c, const char *name) { for (int i = 0; c && i < c->nsub; i++) if (eq(c->sub[i].name, name)) return &c->sub[i]; return 0; }
static Field *kept_in(Node *n) { /* the field that n reads */ return n->k == N_FIELD && core(n->a->t)->k == T_STRUCT ? first_field(core(n->a->t)->def, n->field->name) : 0; }
static void marked(Field *f, int bits) {
  if (!f || (f->leaks | bits) == f->leaks) return;
  if (getenv("FRACTAL_WHY")) fprintf(stderr, "%s: something else knows %s%s, see %s\n", f->name, bits & 1 ? "it" : bits & 2 ? "something in it" : "what is put there", bits & 4 && bits & 3 ? " before" : "", I->d->f->path);
  f->leaks |= bits;
  dirty = true;
}
static void lend(Def *d, Field *f, int how) { /* what d returns stands in f, or in a list there: who calls d says whether something else gets it */
  if (d->valued) marked(f, how);
  int i = 0;
  while (i < d->nlends && d->lends[i].f != f) i++;
  if (i == d->nlends) ADD(d->lends, d->nlends, ((Lent){f, 0}));
  if ((d->lends[i].how | how) != d->lends[i].how) { d->lends[i].how |= how; dirty = true; }
}
static void known_in(Field *f, int how) { if (!f) return; marked(f, how & 3); if (how & 12) lend(I->d, f, how >> 2 & 3); }
static bool fresh(Node *n) { /* nothing else refers to it */
  while (n->k == N_SOME) n = n->a;
  if (n->k == N_NULL || n->value || !is_ref(n->t)) return true;
  Node *m = maker(n);
  if (!m) return new_one(n);
  if (m->k != N_CALL || m->te || m->foreign || of_library(m)) return true;
  return m->inst && !m->inst->d->known;
}
static bool is_cell(Type *t) { t = core(t); return t->k == T_ENUM && t->def->data; } /* an enum with values in it. it never changes, so nobody can tell whether two places have the same one or each its own */
static void parts_shared(Type *t, int how) { /* each has its own value, but what that refers to is the same */
  t = core(t);
  for (int i = 0; i < t->def->nfields; i++) for (int j = 0; j < t->def->fields[i].nsub; j++) if (is_ref(t->def->fields[i].sub[j].t)) known_in(&t->def->fields[i].sub[j], how);
}
static bool of_cells(Type *t) { /* a list or a Map of such values. each has its own in every place, so that nothing else can refer to one that is in here */
  t = core(t);
  return (t->k == T_LIST || t->k == T_MAP || t->k == T_SET) && ((t->of && is_cell(t->of)) || (t->key && is_cell(t->key))) && (!t->of || is_cell(t->of) || !is_ref(t->of)) && (!t->key || is_cell(t->key) || !is_ref(t->key));
}
static void leaks(Node *n, int how) {
  while (n->k == N_SOME) n = n->a;
  if (!how || n->value || !is_ref(n->t)) return;
  if (how & 10 && of_cells(n->t)) { /* more=a.concatenate(b): what the values refer to is the same in both */
    Type *t = core(n->t);
    if (t->of && is_cell(t->of)) parts_shared(t->of, how >> 1 & 5);
    if (t->key && is_cell(t->key)) parts_shared(t->key, how >> 1 & 5);
    how = (how & 53) | behind(how & 10);
  }
  if (how & 10 && is_cell(n->t)) { /* Value.Many(items): the list is known, not the value that names it */
    parts_shared(n->t, how >> 1 & 5);
    how = (how & 53) | behind(how & 10);
  }
  switch (n->k) {
  case N_NAME: if (n->slot && (n->slot->leaks | how) != n->slot->leaks) { if (getenv("FRACTAL_WHY2")) fprintf(stderr, "  %s %d in %s\n", n->slot->name, how, I->d->name); n->slot->leaks |= how; moved = true; } return;
  case N_FIELD:
    if (new_one(n) || !n->a) return;
    if (n->field) known_in(kept_in(n), how);
    leaks(n->a, behind(how));
    return;
  case N_SLICE:
    if (!is_ref(real(n->t)->of) || n->filters) return;
    if (n->copies) how = behind(how); /* fall through */
  case N_INDEX: leaks(n->a, inside_of(how)); return;
  case N_BUILD: return;
  case N_CALL:
    if (n->te || n->foreign) return;
    if (of_library(n)) { if (gives_part(n)) leaks(n->kids[0], inside_of(how)); return; }
    for (int i = 0; i < n->n; i++) {
      Life *g = n->inst ? &n->inst->d->gives : 0;
      if (!g || g->is & bit_of(i)) leaks(n->kids[i], how);
      if (!g || (g->part | g->holds) & bit_of(i)) leaks(n->kids[i], inside_of(how));
    }
    if (n->inst) for (int i = 0; i < n->inst->d->nlends; i++) {
      int b = n->inst->d->lends[i].how;
      if (getenv("FRACTAL_WHY2") && how & 15) fprintf(stderr, "  : %s of %s, %d by line %d of %s\n", n->inst->d->lends[i].f->name, n->inst->d->name, how, line_of(I->d->f, n->at), I->d->name);
      known_in(n->inst->d->lends[i].f, (b & 1 ? how & 15 : 0) | (b & 2 ? inside_of(how) & 15 : 0));
    }
    return;
  default: return;
  }
}
static bool of_words(Type *t) { /* there are only numbers and texts in it */
  t = core(t);
  for (int i = 0; i < t->def->nfields; i++) for (int j = 0; j < t->def->fields[i].nsub; j++) if (is_ref(t->def->fields[i].sub[j].t)) return false;
  return true;
}
static bool parts_known(Type *t) { /* could something else refer to what is in it? then an end that comes early is not for that */
  static Def *seen[64];
  static int depth;
  t = core(t);
  if ((t->k == T_LIST || t->k == T_SET || t->k == T_MAP) && ((t->of && parts_known(t->of)) || (t->key && parts_known(t->key)))) return true;
  if (t->k != T_STRUCT && (t->k != T_ENUM || !t->def->data)) return false;
  for (int i = 0; i < depth; i++) if (seen[i] == t->def) return false;
  if (depth == 64) return true;
  seen[depth++] = t->def;
  bool found = false;
  if (t->k == T_ENUM) for (int i = 0; i < t->def->nfields; i++) for (int j = 0; j < t->def->fields[i].nsub; j++) found = found || (is_ref(t->def->fields[i].sub[j].t) && (t->def->fields[i].sub[j].leaks & 3 || parts_known(t->def->fields[i].sub[j].t)));
  Def **all = 0;
  int n = 0;
  if (t->k == T_STRUCT) all_kept(t->def, &all, &n);
  for (int i = 0; i < n; i++) for (int j = 0; j < all[i]->nfields && !found; j++) if (is_ref(all[i]->fields[j].t)) found = first_field(all[i], all[i]->fields[j].name)->leaks & 3 || parts_known(all[i]->fields[j].t);
  depth--;
  return found;
}
static bool given(Slot *s) { for (int i = 0; i < I->d->nfields; i++) if (eq(I->d->fields[i].name, s->name)) return true; return false; } /* a parameter */
static Node *without_some(Node *n) { while (n->k == N_SOME) n = n->a; return n; }
static bool found_in(Type *t, Type *what, bool itself) { /* could a value of the type `what` be in one of the type t? itself: or be that */
  static Def *seen[64], *all[64];
  int n = 0, own = 0, done = 0;
  Def **kept = 0;
  Type *todo[256];
  int ntodo = 0;
  t = core(t);
  what = core(what);
  if (what->k == T_STRUCT) { all_kept(what->def, &kept, &own); if (own > 64) return true; for (int i = 0; i < own; i++) all[i] = kept[i]; }
  todo[ntodo++] = t;
  while (done < ntodo) {
    Type *x = core(todo[done++]);
    bool here = itself || done > 1;
    if (ntodo > 180) return true;
    if (x->k == T_LIST || x->k == T_SET || x->k == T_MAP) {
      if (here && equal_type(x, what)) return true;
      if (x->of && is_ref(x->of)) todo[ntodo++] = x->of;
      if (x->key && is_ref(x->key)) todo[ntodo++] = x->key;
      continue;
    }
    if (x->k == T_ENUM && x->def->data) {
      if (here && x->def == what->def) return true;
      bool old = false;
      for (int i = 0; i < n; i++) old |= seen[i] == x->def;
      if (old) continue;
      if (n == 64) return true;
      seen[n++] = x->def;
      for (int i = 0; i < x->def->nfields; i++) for (int j = 0; j < x->def->fields[i].nsub; j++) if (is_ref(x->def->fields[i].sub[j].t)) { if (ntodo > 180) return true; todo[ntodo++] = x->def->fields[i].sub[j].t; }
      continue;
    }
    if (x->k != T_STRUCT) { if (is_ref(x)) return true; continue; }
    Def **more = 0;
    int m = 0;
    all_kept(x->def, &more, &m);
    for (int k = 0; k < m; k++) {
      if (here) for (int i = 0; i < own; i++) if (all[i] == more[k]) return true;
      bool old = false;
      for (int i = 0; i < n; i++) old |= seen[i] == more[k];
      if (old) continue;
      if (n == 64) return true;
      seen[n++] = more[k];
      for (int j = 0; j < more[k]->nfields; j++) if (is_ref(more[k]->fields[j].t)) { if (ntodo > 180) return true; todo[ntodo++] = more[k]->fields[j].t; }
    }
  }
  return false;
}
static bool contains_itself(Type *t) { return found_in(t, t, false); }

/* best=null; for(e in this.enemies){if(...){best=e;}} the variable has it longer than for the round. that matters only when an enemy can lose its place while
   this loop runs: it would end with the round. so each function and each loop has a bit for every type of which something can lose its place in it */
static Type *lost_types[255];
static int nlost_types;
static void loses(Node *at, const uint64_t *what) {
  for (int w = 0; w < 4; w++) if (what[w]) {
    if (what[w] & ~I->d->lost[w]) { I->d->lost[w] |= what[w]; dirty = true; }
    for (Node *l = at->round; l; l = l->round) if (what[w] & ~l->lost[w]) { l->lost[w] |= what[w]; moved = true; }
  }
}
static void loses_one(Node *at, Type *t) { /* 0: nobody knows what */
  int i = t ? 0 : 255;
  if (t && !is_ref(t)) return;
  if (t) {
    t = core(t);
    while (i < nlost_types && lost_types[i] != t) i++;
    if (i == nlost_types) for (i = 0; i < nlost_types && !alike(lost_types[i], t); ) i++;
    if (i == nlost_types && i < 255) lost_types[nlost_types++] = t;
  }
  uint64_t bits[4] = {0};
  bits[i / 64] = 1ull << i % 64;
  loses(at, bits);
}
static bool can_end(Node *set, Slot *s) { /* what the variable gets here, before the loop that s is outside of has ended? */
  Node *l = set->round;
  while (l && l->round && l->level > s->home) l = l->round;
  if (!l || l->lost[3] >> 63) return true;
  for (int i = 0; i < nlost_types; i++) if (l->lost[i / 64] >> i % 64 & 1 && found_in(lost_types[i], core(s->type), true)) return true;
  return false;
}
static bool gives_it(Node *n, Slot *s) { /* does n give the variable another value? */
  if (!n) return false;
  if ((n->k == N_SET && n->a->k == N_NAME && n->a->slot == s) || (n->k == N_FOR && n->slot == s) || (n->k == N_CASE && s->first == 0)) return true;
  for (int i = 0; i < n->n; i++) if (gives_it(n->kids[i], s)) return true;
  return gives_it(n->a, s) || (n->k != N_CALL && (gives_it(n->b, s) || gives_it(n->c, s)));
}
static bool just_made(Slot *s, Node *mark) { /* e=m.get(k);if(e==null){e=Entry(key:k);m.put(k,e);}: there it is the new one */
  Node *in = mark->block;
  int i = 0;
  while (in && i < in->n && in->kids[i] != mark && !(in->kids[i]->k == N_EXPR && in->kids[i]->a == mark)) i++;
  if (!in || i == in->n) return false;
  while (--i >= 0) {
    Node *x = in->kids[i];
    if (x->k == N_SET && x->a->k == N_NAME && x->a->slot == s) return maker(x->b) && fresh(x->b);
    if (gives_it(x, s)) return false;
  }
  return false;
}
static bool one_place(Node *v, Life h, Node *mark) { /* p=Pos(x:1); this.pos=p; nothing but the line `mark` puts it anywhere. h: what it is put into. a parameter belongs only to something that stays when the function ends */
  v = without_some(v);
  Slot *s = v->k == N_NAME ? v->slot : 0;
  if (!s || (s->mixed && (given(s) || !just_made(s, mark))) || (given(s) && (s->first || h.lo == NEVER || h.hi >= 0)) || s->home != v->level || s->site != NEVER || (s->sink && s->sink != mark)) return false;
  s->sink = mark;
  bool stays = h.lo == OUTER && h.hi == OUTER && (mark->k == N_SET || mark->k == N_CALL); /* this.nodes.push(n);return n; what is returned is a part of `this` then, see gives_back() */
  return !(s->leaks & (stays ? ~12 : ~0));
}
static void gives_back(Node *v, Life hl, Node *h, Field *f) { /* v belongs to h now, and it is returned too: who calls this function says whether something else gets it */
  v = without_some(v);
  if (v->k != N_NAME || !(v->slot->leaks & 12)) return;
  if (f) known_in(f, v->slot->leaks & 12);
  leaks(h, f ? behind(v->slot->leaks) : inside_of(v->slot->leaks));
  join(&v->slot->life, part_of(hl));
}
static Node several; /* more than one place */
static int which_given(Slot *s) { for (int i = 0; i < I->d->nfields && i < 16; i++) if (eq(s->name, I->d->fields[i].name)) return i; return -1; }
static bool alone_(Node *h);
static bool alone(Node *h) { /* only this list or Map refers to what belongs to it, and variables */
  Slot *s = h && without_some(h)->k == N_NAME ? without_some(h)->slot : 0;
  if (!s) return alone_(h);
  if (s->looked) return false;
  s->looked = true;
  bool yes = alone_(h);
  s->looked = false;
  return yes;
}
static bool lets_go(Node *h) { return !late && h && (of_cells(h->t) || alone(h)); } /* may what leaves this list or Map end? */
static bool alone_(Node *h) {
  if (late || !h) return false;
  h = without_some(h);
  if (h->k == N_FIELD) { Field *f = kept_in(h); return f && !(f->leaks & 7); }
  if (h->k == N_INDEX || (h->k == N_CALL && of_library(h) && gives_part(h))) return alone(h->k == N_INDEX ? h->a : h->kids[0]); /* t.rows[i][k]=v; and that list belongs to t.rows itself, see deep() */
  if (h->k != N_NAME || !h->slot || h->value || h->slot->leaks & (given(h->slot) ? 7 : 11)) return false; /* a part of a parameter is returned: the callers know that. a list that is returned itself takes what belongs to it along */
  if (given(h->slot)) { /* void put(Value[] row,int i,Value v){row[i]=v;}: when it is so in every call */
    int i = which_given(h->slot);
    if (i < 0 || h->slot->first || I->d->valued) return false;
    if (!(I->d->asked & bit_of(i))) { I->d->asked |= bit_of(i); dirty = true; }
    if (I->d->common & bit_of(i)) return false;
  } else if (h->slot->in_case) return !(h->slot->in_case->leaks & 7);
  else if (h->slot->mixed) {
    if (!h->slot->stands || h->slot->stands == &several || !alone(h->slot->stands)) return false;
    if (!h->slot->made) return true; /* list=groups.get(k);if(list==null){list=[];groups.put(k,list);} */
  }
  Node *to = h->slot->sink;
  static int depth; /* rows.push(row); row.push(x): x belongs to row, and that to rows */
  if (to && to->k == N_NAME && to->whole) { Field *f = to->whole; return !(f->leaks & 7); } /* Row(values:vs) */
  if (!to || (to->k == N_SET && to->a->k == N_FIELD && alone(to->a))) return true;
  if (to->k != N_CALL || !of_library(to) || !(which(to) == B_PUSH || which(to) == B_INSERT || which(to) == B_PUT) || depth > 8) return false;
  depth++;
  bool yes = alone(to->kids[0]);
  depth--;
  return yes;
}
static int deep_(Node *h);
static int deep(Node *h) {
  if (of_cells(h->t)) return 0; /* it does not matter who refers to the list */
  Slot *s = without_some(h)->k == N_NAME ? without_some(h)->slot : 0;
  if (!s) return deep_(h);
  if (s->looked) return 99;
  s->looked = true;
  int n = deep_(h);
  s->looked = false;
  return n;
}
static int deep_(Node *h) { /* how many lists are around this one, up to the field or the variable that alone() knows about. each has to belong to the next, or something else may refer to it.
  less than 0: this one may also be in none yet */
  h = without_some(h);
  if (h->k == N_INDEX) return 1 + abs(deep(h->a));
  if (h->k == N_CALL && of_library(h) && gives_part(h)) return 1 + abs(deep(h->kids[0]));
  if (h->k != N_NAME || !h->slot) return 0;
  if (given(h->slot)) { int i = which_given(h->slot); return i < 0 ? 0 : I->d->deep[i]; }
  Node *to = h->slot->sink;
  int in = to && to->k == N_CALL && to->n && to->kids[0] != h && of_library(to) ? abs(deep(to->kids[0])) : 0;
  if (!h->slot->mixed || !h->slot->stands || h->slot->stands == &several) return in ? -1 - in : 0;
  int is = h->slot->within + abs(deep(h->slot->stands));
  return h->slot->made && in + 1 > is ? in + 1 : is;
}
static bool same_place(Node *a, Node *b) { /* a variable, or a field of one that never gets another value */
  if (a->k != b->k || a->value || b->value) return false;
  if (a->k == N_NAME) return a->slot && a->slot == b->slot;
  return a->k == N_FIELD && a->field && a->field == b->field && a->a->k == N_NAME && b->a->k == N_NAME && a->a->slot && a->a->slot == b->a->slot && !a->a->slot->changes && !(given(a->a->slot) && a->a->slot->first);
}
static bool taken_over(Node *v, Node *mark) { /* next=[]; for(s in this.shots){if(s.on){next.push(s);}} this.shots=next; the line that fills next: mark */
  Slot *to = mark->k == N_CALL && of_library(mark) && which(mark) == B_PUSH && mark->kids[0]->k == N_NAME ? mark->kids[0]->slot : 0;
  Node *loop = mark->round, *set = to ? to->goal : 0;
  v = without_some(v);
  if (!loop || loop->k != N_FOR || v->k != N_NAME || !v->slot || v->slot != loop->slot || v->slot->first || !set || set->k != N_SET || to->changes || to->home != loop->level) return false;
  if (set->a->k != N_FIELD || !same_place(set->a, loop->a)) return false;
  if (to->filled && to->filled != mark) { if (to->filled->k == N_CALL) { to->filled = set; moved = true; } return false; }
  to->filled = mark;
  if (!alone(mark->kids[0])) return false;
  set->filters = true;
  return true;
}
/* c=undo.pop();c.back();redo.push(c); when nothing but undo refered to it, only variables do after that line. so redo can have it, and undo does not have to
   keep it for others. whether it did belong to undo is found out when the program runs: something from another list may have been put into it */
static bool let_out(Node *n) { /* undo.pop()  queue.next() */
  n = without_some(n);
  if (late || !is_ref(n->t) || is_cell(n->t) || n->k != N_CALL || n->te || n->foreign || n->value) return false;
  if (n->inst) return !n->inst->d->others && !only_new(n);
  if (!of_library(n)) return false;
  Built b = which(n);
  return (b == B_POP || b == B_REMOVE || b == B_TAKE) && alone(n->kids[0]);
}
static bool new_there(Node *n) { Node *m = maker(n); return m && !m->value && only_new(m); }
static bool handy(Slot *s) { return s->outs && !late && !s->twice && !(s->leaks & 3) && !s->in_case && !given(s) && is_ref(s->type) && !is_cell(s->type); }
static bool gives_up(Node *v, Life h, Node *mark) { /* does what v is put into get it, when it belongs to nothing else? */
  if (late) return false;
  v = without_some(v);
  if (v->k != N_NAME) return let_out(v);
  return v->slot && !v->value && !one_place(v, h, mark) && handy(v->slot) && h.hi <= v->slot->home; /* r=...;for(...){r=[1];pair=[r,x];} r is there when that pair has ended */
}
static void given_up(Node *v, Node *h, Field *f, Node *mark) {
  v = without_some(v);
  if (v->k != N_NAME) return;
  Slot *s = v->slot;
  if (!s->stored) s->stored = moved = true;
  s->sink = !s->sink || s->sink == mark ? mark : &several;
  if (f) known_in(f, s->leaks); /* it is returned too */
  if (h && f) leaks(h, behind(s->leaks)); else if (h) leaks(h, inside_of(s->leaks));
}
static int most(int a, int b) { return a > b ? a : b; }
static bool is_slot(Node *n, Slot *s) { n = n ? without_some(n) : 0; return n && n->k == N_NAME && n->slot == s && !n->value; }
static bool put_twice; /* found by put_times(). or the variable is read behind the round of a loop that put its value somewhere: when it was let go there, it ended with that round */
static int put_broken; /* what it was at the break and continue of the innermost loop */
static int put_once_more(int had) { if (had > 0) put_twice = true; return 1; }
static int round_over(int had, int in) { return had <= 0 && in == 1 ? 2 : in; }
static int put_times(Node *n, Slot *s, int had) { /* was the value that s has put somewhere, at the end of n? 1: on some way. 2: and the round of the loop where that happened is over. -1: nothing comes after n */
  if (!n || n->value || had < 0) return had;
  switch (n->k) {
  case N_NAME: if (n->slot == s && had == 2) put_twice = true; return had;
  case N_SET:
    had = put_times(n->b, s, had);
    if (n->a->k == N_NAME) return n->a->slot == s ? 0 : had;
    had = put_times(n->a, s, had);
    return is_slot(n->b, s) ? put_once_more(had) : had;
  case N_CALL:
    for (int i = 0; i < n->n; i++) had = put_times(n->kids[i], s, had);
    if (!n->inst) had = put_times(n->a, s, had);
    if (n->inst) for (int i = 0; i < n->n; i++) if (n->inst->d->takes & bit_of(i) && is_slot(n->kids[i], s)) had = put_once_more(had);
    if (of_library(n) && (which(n) == B_PUSH || which(n) == B_INSERT || which(n) == B_PUT || which(n) == B_ADD)) for (int i = 1; i < n->n; i++) if (is_slot(n->kids[i], s)) had = put_once_more(had);
    return had;
  case N_BUILD: case N_LIST:
    had = put_times(n->a, s, had);
    for (int i = 0; i < n->n; i++) if (is_slot(n->kids[i], s)) had = put_once_more(had); else had = put_times(n->kids[i], s, had);
    return had;
  case N_COMP:
    had = put_times(n->b, s, had);
    had = put_times(n->c, s, had);
    return is_slot(n->a, s) ? put_once_more(1) : put_times(n->a, s, had);
  case N_RETURN:
    had = put_times(n->a, s, had);
    if (is_slot(n->a, s) && had > 0) n->had = true;
    return -1;
  case N_BREAK: case N_CONTINUE: put_broken = most(put_broken, had); return -1;
  case N_IF: had = put_times(n->a, s, had); return most(put_times(n->b, s, had), put_times(n->c, s, had));
  case N_WHILE: case N_FOR: {
    int outer = put_broken, in = had = put_times(n->a, s, had);
    put_broken = -1;
    for (int i = 0; i < 2; i++) in = most(most(in, round_over(had, put_times(n->b, s, n->k == N_WHILE && i ? put_times(n->a, s, in) : in))), round_over(had, put_broken));
    put_broken = outer;
    return in;
  }
  case N_MATCH: {
    had = put_times(n->a, s, had);
    int most_ = -1;
    for (int i = 0; i < n->n; i++) most_ = most(most_, put_times(n->kids[i], s, had));
    return n->n ? most_ : had;
  }
  default:
    for (int i = 0; i < n->n; i++) had = put_times(n->kids[i], s, had);
    had = put_times(n->a, s, had);
    had = put_times(n->b, s, had);
    return put_times(n->c, s, had);
  }
}
static bool put_there(Node *v, Life h, Field *f, Node *mark) { /* an object takes v, as its field f if that is known. true: it gets a copy */
  if (one_place(v, h, mark) || taken_over(v, mark)) return false;
  if (is_cell(v->t) && !late) {
    Node *m = maker(v);
    if (m && (m->value || (only_new(m) && its_own(m)))) return false;
    if (!of_words(v->t)) parts_shared(v->t, 1);
    return true;
  }
  leaks(v, 1);
  if (!fresh(v)) marked(f, 4);
  return false;
}

/* ---------- what is it, and how long does it live? ---------- */
static Life visit(Node *n);
static void gives_more(Life g) { /* what this function gives */
  Life *was = &I->d->gives;
  g.part &= ~LEAVES;
  g.holds &= ~LEAVES;
  if (was->is != g.is || was->part != g.part || was->holds != g.holds) dirty = true;
  *was = g;
}
static void absorb(Node *h, Life v) { /* v was put into h: it can be found in everything that h may be */
  if (!h || (v.lo == NEVER && v.in == NEVER)) return;
  switch (h->k) {
  case N_NAME: if (h->slot) { Life in = {NEVER, -NEVER, least(v.lo, v.in), NEVER, 0, 0, every(v)}; join(&h->slot->life, in); } return;
  case N_FIELD: case N_INDEX: case N_SLICE: case N_SOME: absorb(h->a, v); return;
  case N_CALL:
    if (h->te || h->foreign) return;
    if (of_library(h)) { if (gives_part(h)) absorb(h->kids[0], v); return; }
    for (int i = 0; i < h->n; i++) if (!h->inst || every(h->inst->d->gives) & bit_of(i)) absorb(h->kids[i], v);
    return;
  default: return;
  }
}
static void takes(Slot *s, Life v, Node *from, bool part) { /* the variable can be v from now on: the value of `from`, or a part of that. what is put into the one is in the other too */
  join(&s->life, v);
  leaks(from, part ? inside_of(s->leaks) | (s->stored ? 2 : 0) : s->leaks | (s->stored && !let_out(from) && !new_there(from) ? 1 : 0));
  if (without_some(from)->k == N_NULL) return;
  if (!s->mixed && (part || !fresh(from))) s->mixed = moved = true;
  if (s->life.in != NEVER) absorb(from, (Life){NEVER, -NEVER, s->life.in, NEVER, 0, 0, s->life.holds});
  if (!part && fresh(from)) { s->made = true; return; }
  if (s->stands != from) s->stands = s->stands ? &several : from;
  s->within = part;
}
static void takes_part(Slot *s, Life v, Node *from, Field *f) { /* the same for a value of a case */
  s->in_case = f;
  s->mixed = true;
  join(&s->life, v);
  known_in(f, s->leaks);
  leaks(from, behind(s->leaks));
  if (s->life.in != NEVER) absorb(from, (Life){NEVER, -NEVER, s->life.in, NEVER, 0, 0, s->life.holds});
}
static void keeps(Life h, uint64_t v, uint64_t it) { /* a function puts something of the parameters v into those of h, or `it`, the parameter itself */
  Def *d = I->d;
  uint64_t to = (h.is | h.part) & GIVEN;
  v &= ~LEAVES;
  if (!to || !(v & ~ANYTHING)) return;
  if (!d->keeps) d->keeps = need(2 * IT * sizeof *d->keeps);
  for (int i = 0; i < 63; i++) {
    if (v >> i & 1 && (d->keeps[i] | to) != d->keeps[i]) { d->keeps[i] |= to; dirty = true; }
    if (it >> i & 1 && (d->keeps[IT + i] | to) != d->keeps[IT + i]) { d->keeps[IT + i] |= to; dirty = true; }
  }
}
static void in_result(Life h, Life v) { /* v goes into h. is that something new which leaves, and v a parameter? */
  uint64_t which = (h.is | h.part) & MINE ? v.is & GIVEN & ~I->d->stands_in : 0;
  if (which) { I->d->stands_in |= which; dirty = true; }
}
static void same_lifetimes(Def *d, Def *m) { /* calling d can call m */
  Life was = d->gives, all = was;
  all.is |= m->gives.is;
  all.part |= m->gives.part;
  all.holds |= m->gives.holds;
  d->gives = all;
  if (was.is != all.is || was.part != all.part || was.holds != all.holds) dirty = true;
  if (m->known && !d->known) d->known = dirty = true;
  if (!d->others) d->others = dirty = true;
  for (int i = 0; i < 3; i++) if ((d->leaks[i] | m->leaks[i]) != d->leaks[i]) { d->leaks[i] |= m->leaks[i]; dirty = true; }
  for (int i = 0; i < m->nlends; i++) lend(d, m->lends[i].f, m->lends[i].how);
  if (m->stands_in & ~d->stands_in) { d->stands_in |= m->stands_in; dirty = true; }
  if (m->takes & ~d->takes) { d->takes |= m->takes; dirty = true; }
  for (int w = 0; w < 4; w++) if (m->lost[w] & ~d->lost[w]) { d->lost[w] |= m->lost[w]; dirty = true; }
  if (d->shared & ~m->shared) { m->shared |= d->shared; dirty = true; }
  if (!m->keeps) return;
  if (!d->keeps) d->keeps = need(2 * IT * sizeof *d->keeps);
  for (int i = 0; i < 2 * IT; i++) if ((d->keeps[i] | m->keeps[i]) != d->keeps[i]) { d->keeps[i] |= m->keeps[i]; dirty = true; }
}
static Node *root_of(Node *n) { while (n && ((n->k == N_FIELD && !new_one(n)) || n->k == N_INDEX)) n = n->a; return n && n->k == N_NAME && n->slot ? n : 0; }
static Slot *stem(Node *n) { /* the variable that n is a part of */
  while (n && (n->k == N_SOME || (n->k == N_FIELD && !new_one(n)) || n->k == N_INDEX || (n->k == N_CALL && gives_part(n)))) n = n->k == N_CALL ? n->kids[0] : n->a;
  return n && n->k == N_NAME ? n->slot : 0;
}
static bool belongs(Node *v, Life vl, Slot *s) { /* all that is in s belongs to s, and v does too: it lasts as long as s, and s is not needed longer because of it */
  if (!s || s->life.lo == NEVER || s->life.in != NEVER || s->life.holds) return false;
  if (stem(v) == s) return true;
  Node *m = maker(v);
  return m && m->goes && stem(m->goes) == s && vl.in == NEVER && !vl.holds;
}
static bool disturbs(Node *n) { /* could it give a field another value? */
  if (!n) return false;
  if (n->k == N_SPAWN || waits(n) || (n->k == N_CALL && (!of_library(n) || library[n->v - 1].changes || n->b))) return true;
  for (int i = 0; i < n->n; i++) if (disturbs(n->kids[i])) return true;
  return disturbs(n->a) || (n->k != N_CALL && (disturbs(n->b) || disturbs(n->c)));
}
static bool calls(Node *n);
static void aim(Node *h, Life hl, Node *v, Field *f, bool element) { /* before v is looked at: it goes into h, so it is made there. sole: it ends with h, or when h lets it go */
  Node *m = is_ref(v->t) ? maker(v) : 0;
  if (!m || m->value || (m->k == N_CALL && m->inst && m->inst->d->gives.is & ~MINE)) return;
  bool out = hl.lo != NEVER && hl.hi < 0 && hl.lo == OUTER && !calls(h);
  bool only = (element ? lets_go(h) : f && !(f->leaks & 5) && !late) && !calls(h) && its_own(m), quiet = h->k == N_NAME || !disturbs(v);
  m->sole = only && quiet;
  Node *goes = m->sole || (out && !(only && only_new(m))) ? h : 0; /* this.a=f(this); f could give this.b another value: it is made here, and then this.b takes it */
  if (m->goes != goes) { m->goes = goes; moved = true; }
}
static void put_once(Slot *s, Node *h, Node *mark) { /* the variable s is put into h */
  if (s->put == mark || s->put == &several) return;
  s->into = h;
  s->put = s->put ? &several : mark;
  moved = true;
}
static Node top; /* the block of the function */
static bool leaves(Node *n) { /* could it end the function or the round? */
  if (!n) return false;
  if (n->k == N_RETURN || n->k == N_BREAK || n->k == N_CONTINUE) return true;
  for (int i = 0; i < n->n; i++) if (leaves(n->kids[i])) return true;
  return leaves(n->a) || (n->k != N_CALL && (leaves(n->b) || leaves(n->c)));
}
static bool sure_to_come(Node *from, Node *to) { /* two statements of a block: does the second one always run after the first? */
  if (!from->block || from->block != to->block) return false;
  Node **all = from->block->kids;
  int i = 0, n = from->block->n;
  while (i < n && all[i] != from) i++;
  for (; i < n; i++) if (all[i] == to || (all[i]->k == N_EXPR && all[i]->a == to)) return !leaves(to); else if (leaves(all[i])) return false;
  return false;
}
static void aim_later(Node *set) { /* one=Tree();one.grow();this.left=one; it is made where it will be put, when nothing decides whether that happens */
  Slot *s = set->a->slot;
  Node *m = is_ref(set->b->t) ? maker(set->b) : 0, *h = s->put && s->put != &several && sure_to_come(set, s->put) ? root_of(s->into) : 0;
  if (!m || m->value || (m->k == N_CALL && m->inst && m->inst->d->gives.is & ~MINE)) return;
  if (pulling || late || s->changes || s->leaks & 44 || (h && (!given(h->slot) || h->slot->first))) h = 0;
  if (m->goes == h) return;
  m->goes = h;
  m->sole = false;
  moved = true;
}
static Life lives(Node *n) { /* what n makes */
  if (!n->goes) return made_at(n->level, n->up);
  Life h = visit(n->goes);
  return (Life){n->up ? OUTER : h.lo, h.hi, NEVER, NEVER, 0, h.is | h.part | n->up, 0};
}
static uint64_t holders(Life h) { return h.lo != OUTER ? 0 : (h.is | h.part) & ~MINE ? (h.is | h.part) & ~MINE : ANYTHING; } /* it was there before, or may have gone into something that was */
static int lasts(Life h) { return h.lo == OUTER ? h.hi == OUTER ? NEVER : h.hi : h.lo; } /* the level that is known, for what goes into it */
static bool longer(Life v, Life h) { return v.lo == NEVER || (h.lo == CALLER ? v.lo == CALLER && v.hi == CALLER : h.lo >= 0 && h.lo != NEVER && v.hi <= h.lo); } /* v is known to last as long as h */
static void taken_from(Node *at, Node *v, Node *mark) { /* what v gives belongs to the place `at` from now on, if it can */
  at->take = true;
  v = without_some(v);
  if (v->k != N_NAME) { at->over = v; v->lets = 2; return; }
  at->asks = v->slot;
  v->slot->asks = true;
  v->slot->sure = mark;
}
static void stays_there(Node *at, Node *v) { v = without_some(v); if (v->k == N_NAME) at->tells = v->slot; }
static void store(Node *h, Life hl, Node *v, Life vl, Node *mark) { /* v goes into the object h. mark->fits: it is known to live long enough */
  if (mark->k == N_SET) loses_one(mark, mark->a->t);
  if (!is_ref(v->t)) return;
  Field *f = mark->k == N_SET ? kept_in(mark->a) : 0;
  Node *at = mark->k == N_SET ? mark : v;
  bool over = gives_up(v, hl, mark), copies = !over && put_there(v, hl, f, mark);
  if (over) given_up(v, h, f, mark);
  at->copies = copies;
  if (copies) {
    if (of_words(v->t)) return;
    vl = part_of(vl);
    int d = hl.hi == OUTER ? NEVER : least(lasts(hl), hl.need);
    if (hl.lo != NEVER) demand_part(v, d, d, holders(hl));
    absorb(h, vl);
    keeps(hl, every(vl), 0);
    return;
  }
  if (v->k == N_NAME && v->slot) put_once(v->slot, h, mark);
  in_result(hl, vl);
  if (!over && one_place(v, hl, mark)) gives_back(v, hl, h, f);
  Node *m = maker(v);
  bool own = !late && (m ? !m->goes && only_new(m) && its_own(m) : one_place(v, hl, mark)) && (mark->k == N_SET && mark->a->k == N_FIELD ? f && !(f->leaks & 5) : lets_go(mark->k == N_SET ? mark->a->a : h));
  if (!belongs(v, vl, stem(h))) {
    int d = hl.hi == OUTER ? NEVER : least(lasts(hl), hl.need);
    /* row=[...];if(row[0]>5){rows.push(row);}: it is made for its round, and the line that puts it there makes it last longer. so nothing is kept for the times when that does not happen */
    Slot *s = m ? 0 : stem(v);
    bool may_be = s && !late && !given(s) && !(s->first && (v->k == N_NAME || v->k == N_SOME) && (s->changes || s->site != NEVER || sure_to_come(s->first, mark)));
    if (hl.lo == NEVER) {}
    else if (own) demand(v, may_be || hl.hi == OUTER ? NEVER : lasts(hl), d, holders(hl)); /* it goes along with h */
    else if (may_be && vl.lo == NEVER) {} /* not known yet */
    else if (may_be && vl.hi > d && !pulling) demand(v, NEVER, NEVER, holders(hl) ? holders(hl) : ANYTHING);
    else demand(v, d, d, holders(hl));
    if (!own || vl.in != NEVER || every(vl)) {
      absorb(h, own && (m || !given(without_some(v)->slot)) ? (Life){vl.in, -NEVER, vl.in, NEVER, 0, 0, vl.holds} : vl);
      keeps(hl, every(vl), vl.is);
    }
  }
  if (!telling) return;
  mark->fits = !over && longer(vl, hl); /* it does not end with undo any more */
  at->take = own;
  if (!over) return;
  if (!(mark->k == N_SET && mark->a->k == N_FIELD ? f && !(f->leaks & 5) : alone(mark->k == N_SET ? mark->a->a : h))) { stays_there(at, v); return; }
  taken_from(at, v, mark);
}
static void put_in(Node *whole, Life *w, Node *v, Field *f) { /* v is a value of the new object `whole`. what is made right there belongs to it */
  bool taken = whole->k == N_BUILD && whole->a && v->k == N_FIELD && v->a == whole->d; /* Boss(..enemy): a field of enemy */
  if (!is_ref(v->t)) { if (!taken) visit(v); return; }
  Node *m = taken ? 0 : maker(v);
  int d = w->hi == OUTER ? NEVER : least(lasts(*w), whole->inner);
  uint64_t up = holders(*w);
  bool over = !taken && !whole->filters && gives_up(v, *w, v) && (f || without_some(v)->k != N_NAME || !without_some(v)->slot->leaks);
  if (over) given_up(v, 0, f, v);
  v->copies = !over && !whole->filters && put_there(v, *w, f, v);
  if (taken) leaks(whole->a, 2);
  if (m) { m->inside = true; stands(m, d, d, up); }
  Life l = taken ? part_of(visit(whole->a)) : visit(v);
  if (v->copies) {
    if (of_words(v->t)) return;
    l = part_of(l);
    if (taken) demand_part(whole->a, d, d, up); else demand_part(v, d, d, up);
    w->in = least(w->in, least(l.lo, l.in));
    w->holds |= every(l);
    keeps(*w, every(l), 0);
    return;
  }
  if (v->k == N_NAME) v->whole = f;
  if (!taken) in_result(*w, l);
  bool own = !late && !m && !taken && !whole->filters && one_place(v, *w, v) && !(f && f->leaks & 5);
  if (taken) demand_part(whole->a, d, d, up); else demand(v, own && w->hi != OUTER ? lasts(*w) : d, d, up);
  bool new = m && only_new(m), as_new = new || (own && !given(without_some(v)->slot)); /* p=cut(s);return Row(parts:[p]); p belongs to the list as if it was made there */
  w->in = least(w->in, as_new ? l.in : least(l.lo, l.in));
  w->holds |= as_new ? l.holds : every(l);
  keeps(*w, new ? l.holds : every(l), m ? 0 : l.is);
  if (!telling) return;
  v->fits = l.lo == NEVER || new || (!over && longer(l, *w));
  v->take = own;
  if (!over) return;
  if (f && f->leaks & 5) { stays_there(v, v); return; }
  taken_from(v, v, v);
}
static Life visit_clone(Node *n) { /* everything in it is new too */
  Life r = lives(n);
  for (int i = 1; i < n->n; i++) put_in(n, &r, n->kids[i], core(n->t)->k == T_STRUCT ? first_field(core(n->t)->def, n->names[i]) : 0);
  return r;
}
static Life left_at(Node *n, Life l) { if (l.lo != NEVER && let_out(n)) l.hi = most(l.hi, n->level); return l; } /* it left its list here, and may end with this round */
static void may_wait(Node *n) { if (waits(n)) loses_one(n, 0); } /* what the coroutines do meanwhile */
static Life visit_call(Node *n) {
  may_wait(n);
  Life a[64], r = lives(n);
  uint64_t along = 0; /* a bit for each value that belongs to what the function gives, as if it was made in it */
  int count = n->n < 64 ? n->n : 64;
  Built b = of_library(n) ? which(n) : B_LENGTH;
  bool clones = of_library(n) && b == B_CLONE, puts = of_library(n) && (b == B_PUSH || b == B_INSERT || b == B_PUT || b == B_ADD), gives = is_ref(n->t);
  for (int i = 0; i < n->n; i++) if (!i || !clones) {
    if (puts && i) aim(n->kids[0], a[0], n->kids[i], kept_in(n->kids[0]), true);
    Life l = visit(n->kids[i]);
    if (i < 64) a[i] = l;
  }
  if (!n->v && !n->inst && !n->foreign && !n->te && n->a) visit(n->a);
  if (n->te) return gives ? r : nothing;
  if (n->foreign) {
    for (int i = 0; i < n->n; i++) if (core(n->kids[i]->t)->k == T_FN) loses_one(n, 0);
    return gives ? r : nothing;
  }
  if (!of_library(n)) { if (n->inst) loses(n, n->inst->d->lost); else loses_one(n, 0); }
  else {
    if (b == B_POP || b == B_REMOVE || b == B_TAKE || b == B_PUT) loses_one(n, real(n->kids[0]->t)->of);
    if (b == B_TAKE && real(n->kids[0]->t)->key) loses_one(n, real(n->kids[0]->t)->key);
  }
  if (of_library(n)) {
    int last = n->n - 1;
    if (b == B_PUSH || b == B_INSERT || b == B_PUT) store(n->kids[0], a[0], n->kids[last], a[last], n);
    if (b == B_PUT || b == B_ADD) store(n->kids[0], a[0], n->kids[1], a[1], n->kids[1]);
    if (kept_map(n)) return (Life){OUTER, OUTER, OUTER, NEVER, 0, ANYTHING, ANYTHING};
    return !gives ? nothing : clones ? visit_clone(n) : b == B_JOIN && gives_part(n) ? (Life){OUTER, a[0].hi, OUTER, NEVER, 0, every(a[0]) | ANYTHING, ANYTHING} : gives_part(n) ? left_at(n, part_of(a[0])) : r;
  }
  Life *g = n->inst ? &n->inst->d->gives : 0;
  uint64_t *k = n->inst ? n->inst->d->keeps : 0;
  for (int i = 0; i < n->n; i++) leaks(n->kids[i], !n->inst ? 3 : (n->inst->d->leaks[0] & bit_of(i) ? 1 : 0) | (n->inst->d->leaks[1] & bit_of(i) ? 2 : 0) | (n->inst->d->leaks[2] & bit_of(i) ? 16 : 0));
  if (n->inst) for (int i = 0; i < n->n; i++) if (n->inst->d->takes & ~n->inst->d->shared & bit_of(i) && is_ref(n->kids[i]->t) && without_some(n->kids[i])->k != N_NULL) {
    Node *m = maker(n->kids[i]);
    Life into = {OUTER, OUTER}; /* does it stay when this function ends? */
    for (int j = 0; j < count; j++) if (k && k[PLACE(i)] & bit_of(j) && a[j].hi >= 0) into.hi = a[j].hi;
    if (g && every(*g) & bit_of(i) && n->level >= 0) into.hi = n->level;
    if (m ? only_new(m) && its_own(m) : one_place(n->kids[i], into, n->kids[i])) {
      if (i < 60 && !late && n->inst->d->stands_in & bit_of(i) && (m || !given(without_some(n->kids[i])->slot))) along |= bit_of(i);
      continue;
    }
    if (gives_up(n->kids[i], into, n->kids[i])) { /* job=todo.remove(0);finish(job,done); whether it did belong to todo is found out when the program runs */
      given_up(n->kids[i], 0, 0, n->kids[i]);
      if (telling) n->kids[i]->lent = true;
      if (telling && without_some(n->kids[i])->k == N_NAME) without_some(n->kids[i])->slot->asks = true; else if (telling) without_some(n->kids[i])->lets = 1;
      continue;
    }
    n->inst->d->shared |= bit_of(i);
    dirty = true;
  }
  if (n->inst && n->inst->d->asked) for (int i = 0; i < n->n && i < 16; i++) if (n->inst->d->asked & ~n->inst->d->common & bit_of(i) && is_ref(n->kids[i]->t) && !(fresh(n->kids[i]) && maker(n->kids[i]))) {
    int to = alone(n->kids[i]) ? abs(deep(n->kids[i])) : 99;
    if (to > 8) { n->inst->d->common |= bit_of(i); dirty = true; }
    else if (to > n->inst->d->deep[i]) { n->inst->d->deep[i] = to; dirty = true; }
  }
  for (int i = 0; i < count; i++) if (is_ref(n->kids[i]->t)) for (int j = 0; j < count; j++) {
    if (i == j || !is_ref(n->kids[j]->t) || (n->inst && !(k && k[PLACE(i)] & bit_of(j)))) continue;
    if (a[j].lo != NEVER) { /* the function sees to it when it does so. a loop has to know */
      int d = pulling ? least(least(lasts(a[j]), a[j].in), a[j].need) : NEVER;
      uint64_t up = holders(a[j]);
      demand_part(n->kids[i], d, d, up || pulling ? up : ANYTHING);
    }
    absorb(n->kids[j], a[i]);
    bool itself = k && k[IT + PLACE(i)] & bit_of(j);
    keeps(part_of(a[j]), every(a[i]), itself ? a[i].is : 0);
  }
  if (n->inst) for (int i = 0; i < count; i++) if (n->inst->d->stands_in & bit_of(i)) in_result(r, a[i]);
  if (!gives) return nothing;
  if (g && !(g->is & MINE) && (g->is | g->part) & GIVEN) r = nothing; /* it never makes a new one: what it gives was there before */
  for (int i = 0; i < count; i++) {
    if (!is_ref(n->kids[i]->t) || a[i].lo == NEVER) continue;
    if (!g || g->is & bit_of(i)) r = either(r, a[i]);
    if (!g || g->part & bit_of(i)) r = either(r, part_of(a[i]));
    if (along & bit_of(i)) { r.in = least(r.in, a[i].in); r.holds |= a[i].holds; }
    else if (!g || g->holds & bit_of(i)) { r.in = least(r.in, least(a[i].lo, a[i].in)); r.holds |= every(a[i]); }
  }
  if (!g || g->part & ANYTHING) { r.lo = OUTER; r.part |= ANYTHING; }
  if (!g || every(*g) & ANYTHING) { r.in = OUTER; r.holds |= ANYTHING; }
  if (g && (g->part | g->holds) & MINE && n->inner < n->level) stands(n, n->inner, n->inner, 0);
  if (g && (g->part | g->holds) & MINE) { r.in = least(r.in, n->level); r.holds |= n->level == CALLER ? MINE : 0; } /* more than one new object, and the one does not belong to the other */
  r = left_at(n, r);
  if (k && k[RESULT]) for (int j = 0; j < count; j++) if (k[RESULT] & bit_of(j) && is_ref(n->kids[j]->t) && a[j].lo != NEVER) { /* what it gives, or something of that, is in this one too */
    int d = least(least(lasts(a[j]), a[j].in), a[j].need);
    demand(n, d < 0 ? NEVER : d, d < 0 ? NEVER : d, holders(a[j]) || pulling ? holders(a[j]) : ANYTHING);
    absorb(n->kids[j], r);
    keeps(part_of(a[j]), every(r), 0);
  }
  return r;
}
static Life visit(Node *n) {
  if (!n) return nothing;
  if (n->value) { if (n->value->k == N_LIST || n->value->k == N_BUILD) { stands(n->value, n->level, n->inner, n->up); visit(n->value); } return is_ref(n->t) ? made_at(n->level, n->up) : nothing; }
  Life r = lives(n), l;
  switch (n->k) {
  case N_NAME: if (!n->slot) return nothing; 
    l = n->slot->life;
    l.need = n->slot->inner;
    if (n->slot->up && l.lo != NEVER) { l.lo = OUTER; l.part |= n->slot->up; }
    return l;
  case N_SOME: l = visit(n->a); return is_ref(n->t) ? l : nothing;
  case N_FIELD:
    if (new_one(n) || !n->a || !n->field) return nothing;
    l = visit(n->a);
    return is_ref(n->t) ? part_of(l) : nothing;
  case N_INDEX: visit(n->b); l = visit(n->a); return is_ref(n->t) ? part_of(l) : nothing;
  case N_SLICE:
    visit(n->b);
    visit(n->c);
    l = part_of(visit(n->a));
    if (of_text(n)) return nothing;
    if (!is_ref(real(n->t)->of)) return r;
    n->copies = is_cell(real(n->t)->of) && !n->filters && !late;
    if (n->copies && of_words(real(n->t)->of)) return r;
    if (n->copies) parts_shared(real(n->t)->of, 1);
    else if (!n->filters) leaks(n->a, 2);
    demand_part(n->a, least(n->level, n->inner), least(n->level, n->inner), holders(r));
    if (telling) n->sound = longer(l, r);
    r.in = l.lo;
    r.holds = every(l);
    return r;
  case N_BUILD:
    visit(n->a);
    for (int i = 0; i < n->n; i++) put_in(n, &r, n->kids[i], n->field ? value_of_case(n->field, n->names[i]) : core(n->t)->k != T_STRUCT ? 0 : first_field(core(n->t)->def, n->names[i]));
    return is_ref(n->t) ? r : nothing;
  case N_LIST: for (int i = 0; i < n->n; i++) put_in(n, &r, n->kids[i], 0); return r;
  case N_COMP:
    l = visit(n->b);
    if (n->slot && is_ref(n->slot->type)) {
      may_wait(n);
      if (real(n->b->t)->k == T_CHANNEL) l = made_at(least(n->level, n->slot->need), n->slot->up);
      else { demand_as(n->b, n->slot, true); l = part_of(l); }
      takes(n->slot, l, n->b, true);
    }
    visit(n->c);
    put_in(n, &r, n->a, 0);
    return r;
  case N_SPAWN: {
    Node *c = n->a;
    if (!n->shares) { for (int i = 0; i < c->n; i++) visit(c->kids[i]); return r; }
    Inst *in = c->inst; /* it gets the objects themselves, and what it does with them happens later: nobody knows what */
    Type *t = c->t;
    for (int i = 0; i < c->n; i++) if (is_ref(c->kids[i]->t) && ~(in->d->shared & in->d->common) & bit_of(i)) { in->d->shared |= bit_of(i); in->d->common |= bit_of(i); dirty = true; }
    for (int i = 0; i < c->n; i++) if (is_ref(c->kids[i]->t)) { demand(c->kids[i], NEVER, NEVER, ANYTHING); leaks(c->kids[i], 3); }
    c->inst = 0;
    c->t = &t_none;
    visit_call(c);
    c->inst = in;
    c->t = t;
    loses_one(n, 0);
    r.lo = OUTER;
    r.in = OUTER;
    r.part |= ANYTHING;
    r.holds |= ANYTHING;
    return r;
  }
  case N_CALL: return visit_call(n);
  case N_INTERP: for (int i = 0; i < n->n; i++) if (n->kids[i]->k == N_EXPR) { visit(n->kids[i]->a); if (n->kids[i]->b) visit(n->kids[i]->b); } return nothing;
  case N_RANGE: case N_BIN: visit(n->a); visit(n->b); return nothing;
  case N_NEG: case N_NOT: visit(n->a); return nothing;
  default: return nothing;
  }
}

/* ---------- statements ---------- */
static void feeds(Node *n, Slot *v) { /* the value of n goes to the variable v, which a loop gives new ones */
  while (n->k == N_SOME) n = n->a;
  if (n->k == N_NAME && n->slot) {
    Slot *u = n->slot;
    if (u == v) return;
    if (u->nparts) spoiled = u->parts[0];
    else if (u->again) spoiled = u;
    else if (u->feeds && u->feeds != v) spoiled = u->feeds;
    else if (!u->feeds) { u->feeds = v; moved = true; }
    return;
  }
  Node *m = maker(n);
  if (!m) { demand(n, v->need, v->inner, 0); return; }
  if (!its_own(m)) { spoiled = v; return; }
  m->carried = v;
  if (m->k != N_CALL || m->te || m->foreign || of_library(m)) return;
  for (int i = 0; i < m->n; i++) {
    Life *g = m->inst ? &m->inst->d->gives : 0;
    if (g && g->is & bit_of(i)) feeds(m->kids[i], v);
    if (!g || (g->part | g->holds) & bit_of(i)) demand_part(m->kids[i], v->need, v->need, 0);
  }
}
static void hands(Node *n) { /* return n; in a loop */
  n = without_some(n);
  if (n->k != N_NAME || !n->slot || !n->slot->again) feeds(n, &giving); /* else it is in the right place already */
}
static void filter(Node *set) { /* this.shots=[s for(s in this.shots) if(s.on)]; the new list takes what is in the old one. b=a;b=[x for x in b]; a still has the old one */
  Node *c = without_some(set->b);
  if (c->k == N_SLICE && !c->value && is_ref(set->b->t) && is_ref(real(c->t)->of)) { /* this.shots=this.shots[1..]; */
    bool f = same_place(set->a, c->a) && alone(set->a) && !(set->a->k == N_NAME && (set->a->slot->sink || set->a->slot->mixed));
    if (f != c->filters) moved = true;
    c->filters = set->filters = f;
    return;
  }
  if (c->k != N_COMP || c->value || !c->slot || !is_ref(c->slot->type) || !is_ref(set->b->t)) return;
  Node *v = without_some(c->a);
  bool f = v->k == N_NAME && v->slot == c->slot && !c->slot->first && same_place(set->a, c->b) && alone(set->a) && !(set->a->k == N_NAME && (set->a->slot->sink || set->a->slot->mixed));
  if (f != c->filters) moved = true;
  c->filters = set->filters = f;
}
static Slot *returned(Node *n) { n = without_some(n); return n->k == N_NAME ? n->slot : 0; }
static void gets_copy(Node *n, Slot *s, Life l, Slot *to) { /* best=v; for a value of an enum: the variable has its own */
  Node *c = n->copy;
  if (to) c->carried = to;
  stands(c, s->need, s->inner, s->up);
  s->made = true;
  Life r = made_at(c->level, c->up);
  if (!of_words(c->t)) {
    demand_as(n->b, s, true);
    parts_shared(c->t, 1);
    leaks(n->b, 16);
    l = part_of(l);
    r.in = least(l.lo, l.in);
    r.holds = every(l);
  }
  join(&s->life, r);
  if (s->life.in != NEVER) absorb(n->b, (Life){NEVER, -NEVER, s->life.in, NEVER, 0, 0, s->life.holds});
}
static void follow(Node *n) {
  Life l;
  if (!n) return;
  switch (n->k) {
  case N_BLOCK: for (int i = 0; i < n->n; i++) follow(n->kids[i]); return;
  case N_EXPR: visit(n->a); return;
  case N_SET: {
    if (n->swaps) { visit(n->a->b); visit(n->a->a); visit(n->b); return; }
    if (n->a->k != N_NAME) {
      visit(n->a->b);
      Life h = visit(n->a->a);
      aim(n->a->a, h, n->b, n->a->k == N_FIELD ? kept_in(n->a) : 0, n->a->k == N_INDEX);
      filter(n);
      l = visit(n->b);
      store(n->a->a, h, n->b, l, n);
      return;
    }
    Slot *s = n->a->slot;
    aim_later(n);
    filter(n);
    if (n->filters) loses_one(n, s->type);
    l = visit(n->b);
    if (is_ref(s->type) && is_ref(n->b->t)) {
      Slot *to = !pulling ? 0 : s->again ? n->level > s->home ? s : 0 : s->feeds;
      if (!n->copies && !late && is_cell(n->b->t) && n->level > s->home && !fresh(n->b) && can_end(n, s)) {
        if (!n->copy) n->copy = node(0, N_BUILD, n->at);
        *n->copy = (Node){.k = N_BUILD, .at = n->at, .t = n->b->t, .level = n->level, .inner = NEVER, .round = n->round};
        n->copies = moved = true;
      }
      if (n->copies) { gets_copy(n, s, l, to); return; }
      bool part = n->parts = by_part(n, s);
      if (part && telling && getenv("FRACTAL_WHY2")) fprintf(stderr, "  part %s in %s\n", s->name, I->d->name);
      if (pulling && s->nparts && !all_new(n->b)) spoiled = s->parts[0];
      if (to && part) part_feeds(n->b, to);
      else if (to) feeds(n->b, to);
      if (!pulling || !s->again || !to) demand_set(n, s);
      if (part) { n->stands_at = part_level(s); Life longer_ = made_at(n->stands_at, s->up); join(&s->life, longer_); absorb(whole_of(n->b), longer_); } /* what is put into that part, by whatever name, has to last as long */
      bool out = handy(s) && let_out(n->b);
      if (n->level > s->home && !out && can_end(n, s)) leaks(n->b, 1); /* it lasts longer than the round */
      if (telling && out && n->level > s->home) s->asks = true;
      takes(s, l, n->b, false);
    } else if (pulling && of_text(n->b)) demand(n->b, n->level, NEVER, 0); /* at the end of the round it gets a copy */
    return;
  }
  case N_DESTROY: visit(n->a); loses_one(n, n->a->t); return;
  case N_IF: visit(n->a); follow(n->b); follow(n->c); return;
  case N_WHILE: visit(n->a); follow(n->b); return;
  case N_FOR:
    l = visit(n->a);
    if (pulling) demand(n->a, n->level, NEVER, 0); /* it is looked at in every round */
    if (n->slot && is_ref(n->slot->type)) {
      may_wait(n);
      if (real(n->a->t)->k == T_CHANNEL) { join(&n->slot->life, made_at(least(n->level + 1, n->slot->need), n->slot->up)); n->slot->made = true; } /* a new one in each round */
      else { demand_as(n->a, n->slot, true); takes(n->slot, part_of(l), n->a, true); }
    }
    follow(n->b);
    return;
  case N_MATCH: {
    l = visit(n->a);
    for (int i = 0; i < n->n; i++) {
      Node *arm = n->kids[i], *p = arm->n == 1 && arm->kids[0]->k == N_CASE ? arm->kids[0] : 0;
      if (p && p->v) for (int j = 0; j < p->n; j++) {
        Slot *s = p->kids[j]->slot;
        if (!s || eq(p->names[j], "_")) continue;
        if (pulling && core(s->type)->k == T_TEXT) demand(n->a, n->level, NEVER, 0);
        if (!is_ref(s->type)) continue;
        demand_as(n->a, s, true);
        Field *f = !p->field ? 0 : &p->field->sub[j]; /* named by its place: Num(n) of Num(int value) */
        if (f) takes_part(s, part_of(l), n->a, f); else takes(s, part_of(l), n->a, true);
      }
      follow(arm->b);
    }
    return;
  }
  case N_RETURN: {
    if (!n->a) return;
    bool one = pulling && giving.again && n->level > 0 && is_ref(n->a->t);
    if (one) hands(n->a);
    l = visit(n->a);
    if (!is_ref(n->a->t)) return;
    Slot *s = returned(n->a);
    leaks(n->a, 4);
    bool new = fresh(n->a) || (s && !s->mixed && !given(s) && !s->sink && !(s->leaks & 19));
    if (telling && !I->d->known && !new) I->d->known = dirty = true;
    if (without_some(n->a)->k != N_NULL && !I->d->others) { /* return this.jobs.remove(0); */
      Node *v = without_some(n->a), *m = maker(v);
      bool over = (v->k == N_NAME ? s && !v->value && handy(s) && !n->had : let_out(v));
      if (!over && !(new && (m ? !m->value && only_new(m) : s != 0))) I->d->others = dirty = true;
      else if (telling && over) {
        if (v->k == N_NAME) { n->asks = s; s->asks = true; } else { n->over = v; v->lets = 1; }
        if (!I->d->hands) I->d->hands = dirty = true;
      }
    }
    if (!one && (!pulling || !s || !s->again)) demand(n->a, CALLER, CALLER, 0);
    Life g = I->d->gives;
    g.is |= l.is | (l.lo != NEVER && l.hi >= 0 ? MINE : 0); /* it is made to last when it leaves */
    g.part |= l.part;
    g.holds |= l.holds | (l.in != NEVER && l.in >= 0 ? MINE : 0);
    gives_more(g);
    if (!telling) return;
    n->fits = l.lo == NEVER || (l.hi < 0 && !(n->level > 0 && l.part)); /* what lost its place in this round ends with it */
    return;
  }
  default: return;
  }
}
/* t=a[i];a[i]=a[j];a[j]=t; nothing comes into the list and nothing leaves it */
static bool same_steady(Node *a, Node *b, bool list) { /* the same variables, numbers and fields, and nothing that these three lines can change. list: it is what an index is asked of */
  if (a->k != b->k || a->value || b->value || a->n != b->n) return false;
  switch (a->k) {
  case N_NAME: return a->slot && a->slot == b->slot;
  case N_INT: return a->v == b->v && !a->s && !b->s;
  case N_SOME: return same_steady(a->a, b->a, list);
  case N_FIELD: return a->field == b->field && same_steady(a->a, b->a, list);
  case N_INDEX: return list && same_steady(a->a, b->a, true) && same_steady(a->b, b->b, false);
  case N_BIN: return eq(a->s, b->s) && same_steady(a->a, b->a, false) && same_steady(a->b, b->b, false);
  case N_CALL: return !a->te && !b->te && of_library(a) && of_library(b) && which(a) == B_LENGTH && which(b) == B_LENGTH && real(a->kids[0]->t)->k == T_LIST && same_steady(a->kids[0], b->kids[0], list);
  default: return false;
  }
}
static bool has_slot(Node *n, Slot *s) { return n && ((n->k == N_NAME && n->slot == s) || has_slot(n->a, s) || (n->k != N_CALL && has_slot(n->b, s)) || (n->n && has_slot(n->kids[0], s))); }
static bool swaps(Node *x, Node *y, Node *z) {
  if (x->k != N_SET || y->k != N_SET || z->k != N_SET || x->a->k != N_NAME || y->a->k != N_INDEX || z->a->k != N_INDEX) return false;
  Node *i = without_some(x->b), *j = without_some(y->b), *t = without_some(z->b);
  Slot *s = x->a->slot;
  if (i->k != N_INDEX || j->k != N_INDEX || t->k != N_NAME || t->slot != s || t->value || real(y->a->a->t)->k != T_LIST || real(z->a->a->t)->k != T_LIST) return false;
  Type *of = real(y->a->a->t)->of;
  if (!equal_type(of, real(z->a->a->t)->of) || !equal_type(real(of), real(s->type))) return false;
  if (is_ref(of) ? is_cell(of) || !same_steady(y->a->a, z->a->a, true) : heavy(of)) return false;
  return same_steady(i, y->a, true) && same_steady(j, z->a, true) && !has_slot(i, s) && !has_slot(j, s);
}
static void gets_another(Node *n) { /* the field n does, and so does that of each struct made of this one */
  if (n->field->varies || core(n->a->t)->k != T_STRUCT) return;
  Def **all = 0;
  int k = 0;
  all_kept(core(n->a->t)->def, &all, &k);
  for (int i = 0; i < k; i++) for (int j = 0; j < all[i]->nfields; j++) if (eq(all[i]->fields[j].name, n->field->name)) all[i]->fields[j].varies = true;
  n->field->varies = dirty = true;
}
static void prepare(Node *n) { /* before the first look: nothing is known */
  if (!n) return;
  n->level = late ? 0 : around;
  n->inner = NEVER;
  n->fits = n->sound = n->inside = n->sole = n->take = n->lent = n->filters = n->copies = n->parts = n->swaps = false;
  n->over = 0;
  n->asks = n->tells = 0;
  n->lets = 0;
  n->had = false;
  n->round = around ? nest[around] : 0;
  n->whole = 0;
  n->into = 0;
  n->lone = 0;
  n->goes = 0;
  if (n->k == N_BLOCK) for (int i = 0; i < n->n; i++) n->kids[i]->block = n;
  if (n->k == N_EXPR && n->a) n->a->block = n->block;
  n->up = 0;
  n->carried = 0;
  if (n->value) { prepare(n->value); return; }
  if (n->k == N_FOR || n->k == N_WHILE) {
    if (n->k == N_FOR) prepare(n->a);
    if (around == 90) fail(F, n->at, "too many loops inside each other");
    nest[++around] = n;
    if (!n->lost) n->lost = need(4 * sizeof *n->lost);
    memset(n->lost, 0, 4 * sizeof *n->lost);
    if (n->k == N_WHILE) prepare(n->a);
    if (n->slot && n->k == N_FOR) n->slot->home = least(n->slot->home, around);
    prepare(n->b);
    around--;
    return;
  }
  if (n->k == N_RETURN && n->a && is_ref(n->a->t) && around) giving.site = least(giving.site, around);
  if (n->k == N_COMP && n->slot) n->slot->home = least(n->slot->home, around);
  if (n->k == N_CASE) for (int i = 0; i < n->n; i++) if (n->kids[i]->slot) n->kids[i]->slot->home = least(n->kids[i]->slot->home, around);
  if (n->k == N_SET && without_some(n->b)->k == N_NAME && without_some(n->b)->slot) { Slot *s = without_some(n->b)->slot; s->goal = s->goal ? &several : n; }
  if (n->k == N_SET && n->a->k == N_FIELD && n->a->field) gets_another(n->a);
  if (n->k == N_SET && n->a->k == N_NAME) {
    int h = around;
    while (h && n->outside < nest[h]->outside) h--;
    Slot *s = n->a->slot;
    s->changes = s->first && s->first != n;
    s->first = n;
    if (around > h) { if (s->turns && s->turns != nest[h + 1]) s->turns_more = true; s->turns = nest[h + 1]; }
    if (s->home != NEVER && s->home != h) s->turns_more = true;
    s->home = least(s->home, h);
    s->site = least(s->site, around > h ? around : NEVER);
    Node *b = without_some(n->b);
    if (is_ref(s->type) && b->k == N_CALL && !b->te && !b->foreign && !b->value && (b->inst || gives_part(b))) s->outs = true;
  }
  for (int i = 0; i < n->n; i++) prepare(n->kids[i]);
  if (n->k == N_BLOCK) for (int i = 2; i < n->n; i++) if (swaps(n->kids[i - 2], n->kids[i - 1], n->kids[i])) n->kids[i - 1]->swaps = n->kids[i]->swaps = true;
  prepare(n->a);
  if (n->k != N_CALL) { prepare(n->b); prepare(n->c); }
}
static void forget(Node *n) { /* what feeds() said */
  if (!n) return;
  n->carried = 0;
  if (n->copies && n->copy) n->copy->carried = 0;
  for (int i = 0; i < n->n; i++) forget(n->kids[i]);
  forget(n->a);
  if (n->k != N_CALL) { forget(n->b); forget(n->c); }
}
static void leaves_first(Node *n) { /* what is returned is made for the caller, and the statements before the return should know that at the first look */
  if (!n) return;
  switch (n->k) {
  case N_BLOCK: for (int i = n->n - 1; i >= 0; i--) leaves_first(n->kids[i]); return;
  case N_IF: leaves_first(n->c); leaves_first(n->b); return;
  case N_WHILE: case N_FOR: leaves_first(n->b); return;
  case N_MATCH: for (int i = 0; i < n->n; i++) leaves_first(n->kids[i]->b); return;
  case N_RETURN: if (n->a && is_ref(n->a->t)) demand(n->a, CALLER, CALLER, 0); return;
  case N_SET: if (n->a->k == N_NAME && n->a->slot && is_ref(n->a->slot->type) && is_ref(n->b->t) && !is_cell(n->b->t)) demand_set(n, n->a->slot); return;
  default: return;
  }
}
static bool not_by_part(Node *n) { /* the variable does not give its old values back: then what it has a part of stays, as it is */
  if (!n) return false;
  bool found = false;
  if (n->k == N_SET && n->parts && !n->a->slot->again) { n->parts = false; n->entire = found = true; }
  for (int i = 0; i < n->n; i++) found |= not_by_part(n->kids[i]);
  found |= not_by_part(n->a);
  if (n->k != N_CALL) { found |= not_by_part(n->b); found |= not_by_part(n->c); }
  return found;
}
static void settle(Node **code, int n) {
  int rounds = 0;
  do {
    moved = false;
    for (int i = 0; i < n; i++) if (code[i]->k >= N_SET) follow(code[i]); else visit(code[i]);
  } while (moved && ++rounds < 1000 && !spoiled);
  if (rounds >= 1000 && getenv("FRACTAL_WHY")) fprintf(stderr, "%s in %s: its lifetimes never settle\n", I->d->name ? I->d->name : "a test", I->d->f->path);
}
static void given_lives(void) { /* only the parameters are there */
  for (int i = 0; i < nslots; i++) slots[i]->life = nothing;
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name)) {
    if (is_ref(slots[j]->type)) slots[j]->life = (Life){OUTER, OUTER, OUTER, NEVER, bit_of(i), 0, 0};
    break;
  }
}
static void find_lifetimes(Node **code, int n) { /* the statements of a function, and its conditions */
  around = 0;
  late = getenv("FRACTAL_LATE");
  telling = pulling = false;
  nparted = 0;
  spoiled = 0;
  for (int i = 0; i < nslots; i++) {
    Slot *s = slots[i];
    s->home = s->site = NEVER;
    s->feeds = 0;
    s->nparts = 0;
    s->again = s->mine = s->mixed = false;
    s->leaks = 0;
    s->sink = s->goal = s->filled = s->stands = 0;
    s->in_case = 0;
    s->made = s->outs = s->twice = s->stored = s->asks = false;
    s->sure = 0;
    s->up = 0;
    s->changes = s->turns_more = false;
    s->turns = 0;
    s->first = s->put = s->into = 0;
  }
  giving = (Slot){.type = I->rt, .need = CALLER, .inner = CALLER, .site = NEVER};
  top.kids = code;
  top.n = n;
  for (int i = 0; i < n; i++) { code[i]->block = &top; prepare(code[i]); }
  for (int i = 0; i < nslots; i++) if (slots[i]->outs) {
    int had = 0;
    put_twice = false;
    put_broken = -1;
    for (int j = 0; j < n; j++) had = put_times(code[j], slots[i], had);
    slots[i]->twice = put_twice;
  }
  given_lives();
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name)) { slots[j]->home = 0; slots[j]->mixed = I->d->shared & bit_of(i); break; }
  for (int i = 0; i < nslots; i++) { slots[i]->home = slots[i]->home == NEVER ? 0 : slots[i]->home; slots[i]->need = slots[i]->until = slots[i]->home; slots[i]->inner = NEVER; }
  if (!late) for (int i = n - 1; i >= 0; i--) leaves_first(code[i]);
again:
  nparted = 0;
  settle(code, n);
  /* state=step(state); in a loop. when nothing else can hold an old value, it goes with the round that replaced it */
  bool any = giving.again = giving.site != NEVER && !late;
  for (int i = 0; i < nslots; i++) any |= slots[i]->again = is_ref(slots[i]->type) && slots[i]->site != NEVER && slots[i]->need < 30 && !late;
  for (pulling = true; any;) {
    spoiled = 0;
    for (int i = 0; i < nslots; i++) { slots[i]->feeds = 0; slots[i]->nparts = 0; slots[i]->pull = slots[i]->again ? NEVER : slots[i]->home; }
    giving.pull = NEVER;
    for (int i = 0; i < n; i++) forget(code[i]);
    settle(code, n);
    for (int i = -1; i < nslots && !spoiled; i++) {
      Slot *s = i < 0 ? &giving : slots[i];
      if (!s->again) continue;
      int to = least(s->pull, s->site);
      for (int j = 0; j < nslots; j++) { bool his = slots[j]->feeds == s; for (int k = 0; k < slots[j]->nparts; k++) his |= slots[j]->parts[k] == s; if (his) to = least(to, slots[j]->pull); }
      s->loop = to;
      if (to <= s->home) spoiled = s;
    }
    if (!spoiled) break;
    spoiled->again = false;
    any = giving.again;
    for (int i = 0; i < nslots; i++) any |= slots[i]->again;
  }
  pulling = false;
  spoiled = 0;
  bool other = false;
  for (int i = 0; i < n; i++) other |= not_by_part(code[i]);
  if (other) { given_lives(); goto again; }
  given_lives(); /* again, now that every level is known */
  settle(code, n);
  telling = true;
  settle(code, n);
  telling = false;
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name))
  {
    if (slots[j]->sink && !(I->d->takes & bit_of(i))) { I->d->takes |= bit_of(i); dirty = true; }
    for (int k = 0; k < 3; k++) if (slots[j]->leaks >> (k == 2 ? 4 : k) & 1 && !(I->d->leaks[k] & bit_of(i))) { I->d->leaks[k] |= bit_of(i); dirty = true; }
  }
}
