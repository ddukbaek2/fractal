/* who owns what a function makes. included by fractal.c, between check.c and write.c */

/* What is made without an owner belongs to the function and is gone when it ends. What is returned belongs to the caller from the beginning, and what
   stands inside of something new, as in Shop(items:[]), belongs to that. This is all that a program can see.

   But a loop would keep everything it ever made until its function ends. So this looks for what nothing outside of a round can reach: that goes with the round.
   Every value has a level: how many loops are around the block that it lives in. 0 is the function itself, and what lives longer has a smaller one.
   Two things are found together, until nothing changes any more: demand() goes from the places that hold a value to where it was made, and says how long it is
   needed. visit() goes the other way, and says what a value can be and how long it lives.

   What cannot be right is an error here. What only might be wrong is looked at while the program runs: see rt_store and rt_stays. */
enum { OUTER = -2, CALLER = -1, NEVER = 99 }; /* more levels: older than this function, its caller, nobody needs it */
#define ANYTHING (1ull << 63) /* is, part and holds have a bit for each parameter, and these two */
#define RESULT 62
#define MINE (1ull << RESULT) /* what the function makes for its caller */
#define GIVEN (MINE - 1)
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
static uint64_t bit_of(int i) { return 1ull << (i < RESULT - 1 ? i : RESULT - 1); }
static Life either(Life a, Life b) { return (Life){least(a.lo, b.lo), a.hi > b.hi ? a.hi : b.hi, least(a.in, b.in), least(a.need, b.need), a.is | b.is, a.part | b.part, a.holds | b.holds}; }
static void join(Life *a, Life b) { /* a variable can be this too */
  Life c = either(*a, b);
  if (c.lo != a->lo || c.hi != a->hi || c.in != a->in || c.is != a->is || c.part != a->part || c.holds != a->holds) moved = true;
  *a = c;
}
static Life part_of(Life a) { return a.lo == NEVER ? a : (Life){least(a.lo, a.in), a.hi, least(a.lo, a.in), a.need, 0, every(a), a.holds}; }
static Life made_at(int level) { return (Life){level, level, NEVER, NEVER, level == CALLER ? MINE : 0, 0, 0}; }
static int within(int level) { return level < 0 ? 0 : level; } /* the parts of what outlives the function do not follow it: an owner has to be written */
static bool of_text(Node *n) { return n->t && core(n->t)->k == T_TEXT; }
static Built which(Node *n) { return library[n->v - 1].b; }
static bool of_library(Node *n) { return n->k == N_CALL && n->v && !n->inst && !n->foreign && !n->te; }
static bool new_one(Node *n) { return n->k == N_FIELD && n->v && !n->value; } /* State.Idle of an enum with cases that hold values: there is one for the whole program */
static bool gives_part(Node *n) { if (!of_library(n)) return false; Built b = which(n); return b == B_GET || b == B_POP || b == B_REMOVE || b == B_TAKE; }
static bool is_result(Node *n) { return n->k == N_BUILD && !n->value && real(n->t)->k == T_RESULT; } /* Ok(x) is x, with a word about it: who holds the one holds the other */
static Node *maker(Node *n) { /* what makes the object that n gives, or 0: it existed before */
  while (n->k == N_SOME || n->k == N_TRY) n = n->a;
  if (!is_ref(n->t)) return 0;
  if (n->value) return n;
  if (n->k == N_CALL) return gives_part(n) ? 0 : n;
  return n->k == N_BUILD || n->k == N_LIST || n->k == N_COMP || n->k == N_SPAWN || n->k == N_SLICE ? n : 0;
}
static bool copies(Node *n) { return is_result(n) && n->level < 0 && eq(last_part(n->s), "Err") && !maker(n->kids[0]); } /* return Err(e); gives a copy, so that what came with e can go */
static bool only_new(Node *m) { /* nobody else can have what it gives */
  if (m->owner || m->value || is_result(m)) return false;
  if (m->k == N_CALL && m->inst && m->inst->d->known) return false;
  return m->k != N_CALL || m->te || m->foreign || of_library(m) || (m->inst && !(m->inst->d->gives.is & ~MINE || m->inst->d->gives.part));
}

/* ---------- how long is it needed? ---------- */
static bool late; /* FRACTAL_LATE, for tests: nothing ends before its function does */
static void stands(Node *n, int level, int in) { if (!pulling) { lower(&n->level, level); lower(&n->inner, in); } }
static void demand(Node *n, int level, int in) { /* the value of n lasts to this level, what is in it to that one */
  if (!n || (level == NEVER && in == NEVER) || (!is_ref(n->t) && !(pulling && of_text(n)))) return;
  if (n->value) { stands(n, level, in); return; }
  int below = within(least(level, in));
  switch (n->k) {
  case N_NAME:
    if (!n->slot) return;
    if (pulling) lower(&n->slot->pull, least(level, in));
    else { lower(&n->slot->need, level); lower(&n->slot->inner, in); }
    return;
  case N_SOME: case N_TRY: demand(n->a, level, in); return;
  case N_FIELD: if (!new_one(n)) demand(n->a, below, below); return;
  case N_INDEX: demand(n->a, below, below); return;
  case N_SLICE: if (of_text(n)) demand(n->a, level, in); else stands(n, level, in); return;
  case N_BUILD:
    stands(n, level, in);
    if (is_result(n) && !copies(n)) demand(n->kids[0], level, in);
    if (n->owner) demand(n->owner, below, below);
    return;
  case N_LIST: case N_COMP: case N_SPAWN: stands(n, level, in); return;
  case N_CALL:
    if (of_text(n)) { /* it can be a part of what was given, except when a function gave it */
      if (of_library(n)) for (int i = 0; i < n->n; i++) demand(n->kids[i], below, below);
      return;
    }
    if (gives_part(n)) { demand(n->kids[0], below, below); return; }
    stands(n, level, in);
    if (n->owner) demand(n->owner, below, below);
    if (n->te || n->foreign || of_library(n)) return;
    for (int i = 0; i < n->n; i++) {
      Life *g = n->inst ? &n->inst->d->gives : 0;
      if (!g || g->is & bit_of(i)) demand(n->kids[i], level, in);
      if (!g || (g->part | g->holds) & bit_of(i)) demand(n->kids[i], below, below);
    }
    return;
  default: return;
  }
}

/* ---------- does something else refer to it? ----------
   this.pos=Pos(this,x:1); in a loop: the old one would stay as long as its owner. but when nothing in the whole program puts what it reads from `pos` anywhere
   else, only variables can still refer to it. then it ends with the round, like a text that lost its place: see rt_drop. leaks() goes from the places that
   take a value to where that came from. 1: the value itself, 2: something in it. 4 and 8: the same, but it is only returned */
static int inside_of(int how) { return (how & 3 ? 2 : 0) | (how & 12 ? 8 : 0); }
static Field *first_field(Def *d, const char *name) { /* as the struct has it that is not a copy */
  for (int i = 0; i < d->nfrom; i++) if (field_of(d->origin[i], name)) return first_field(d->origin[i], name);
  return field_of(d, name);
}
static Field *kept_in(Node *n) { return n->k == N_FIELD && core(n->a->t)->k == T_STRUCT ? first_field(core(n->a->t)->def, n->field->name) : 0; }
static void leaky(Field *f, int how) { how = (how & 5 ? 1 : 0) | (how & 10 ? 2 : 0); if (f && (f->leaks | how) != f->leaks) { f->leaks |= how; dirty = true; } }
static bool fresh(Node *n) { /* nothing else refers to it */
  while (n->k == N_SOME || n->k == N_TRY) n = n->a;
  if (n->k == N_NULL || n->value || !is_ref(n->t)) return true;
  Node *m = maker(n);
  if (!m) return new_one(n);
  if (is_result(m)) return fresh(m->kids[0]);
  if (m->k != N_CALL || m->te || m->foreign || of_library(m)) return true;
  return m->inst && !m->inst->d->known;
}
static void leaks(Node *n, int how) {
  while (n->k == N_SOME || n->k == N_TRY) n = n->a;
  if (!how || n->value || !is_ref(n->t)) return;
  switch (n->k) {
  case N_NAME: if (n->slot && (n->slot->leaks | how) != n->slot->leaks) { n->slot->leaks |= how; moved = true; } return;
  case N_FIELD:
    if (new_one(n) || !n->a) return;
    if (n->field) leaky(kept_in(n), how);
    leaks(n->a, inside_of(how));
    return;
  case N_INDEX: case N_SLICE: leaks(n->a, inside_of(how)); return;
  case N_BUILD: if (is_result(n)) leaks(n->kids[0], how); return;
  case N_CALL:
    if (n->te || n->foreign) return;
    if (of_library(n)) { if (gives_part(n)) leaks(n->kids[0], inside_of(how)); return; }
    for (int i = 0; i < n->n; i++) {
      Life *g = n->inst ? &n->inst->d->gives : 0;
      if (!g || g->is & bit_of(i)) leaks(n->kids[i], how);
      if (!g || (g->part | g->holds) & bit_of(i)) leaks(n->kids[i], inside_of(how));
    }
    return;
  default: return;
  }
}
static void put_there(Node *v, Field *f, Node *mark) { /* an object takes v, as its field f if that is known */
  Node *n = v;
  while (n->k == N_SOME) n = n->a;
  Slot *s = n->k == N_NAME ? n->slot : 0;
  if (f && s && !s->mixed && s->home == v->level && s->site == NEVER && (!s->sink || s->sink == mark)) { s->sink = mark; if (s->leaks) leaky(f, 1); return; } /* p=Pos(this,x:1); this.pos=p; */
  leaks(v, 1);
  if (!fresh(v)) leaky(f, 1);
}

/* ---------- what is it, and how long does it live? ---------- */
static Life visit(Node *n);
static void absorb(Node *h, Life v) { /* v was put into h: it can be found in everything that h may be */
  if (!h || (v.lo == NEVER && v.in == NEVER)) return;
  switch (h->k) {
  case N_NAME: if (h->slot) { Life in = {NEVER, -NEVER, least(v.lo, v.in), NEVER, 0, 0, every(v)}; join(&h->slot->life, in); } return;
  case N_FIELD: case N_INDEX: case N_SLICE: case N_SOME: case N_TRY: absorb(h->a, v); return;
  case N_BUILD: if (is_result(h)) absorb(h->kids[0], v); return;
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
  leaks(from, part ? inside_of(s->leaks) : s->leaks);
  if (!s->mixed && (part || !fresh(from))) s->mixed = moved = true;
  if (s->life.in != NEVER) absorb(from, (Life){NEVER, -NEVER, s->life.in, NEVER, 0, 0, s->life.holds});
}
static void keeps(Life h, uint64_t v, uint64_t it) { /* a function puts something of the parameters v into those of h, or `it`, the parameter itself */
  Def *d = I->d;
  uint64_t to = (h.is | h.part) & GIVEN;
  if (!to || !(v & ~ANYTHING)) return;
  if (!d->keeps) d->keeps = need(2 * IT * sizeof *d->keeps);
  for (int i = 0; i < 63; i++) {
    if (v >> i & 1 && (d->keeps[i] | to) != d->keeps[i]) { d->keeps[i] |= to; dirty = true; }
    if (it >> i & 1 && (d->keeps[IT + i] | to) != d->keeps[IT + i]) { d->keeps[IT + i] |= to; dirty = true; }
  }
}
static void same_owners(Def *d, Def *m) { /* calling d can call m */
  Life was = d->gives, all = was;
  all.is |= m->gives.is;
  all.part |= m->gives.part;
  all.holds |= m->gives.holds;
  d->gives = all;
  if (was.is != all.is || was.part != all.part || was.holds != all.holds) dirty = true;
  if (m->old_result && !d->old_result) d->old_result = dirty = true;
  if (m->known && !d->known) d->known = dirty = true;
  for (int i = 0; i < 2; i++) if ((d->leaks[i] | m->leaks[i]) != d->leaks[i]) { d->leaks[i] |= m->leaks[i]; dirty = true; }
  if (!m->keeps) return;
  if (!d->keeps) d->keeps = need(2 * IT * sizeof *d->keeps);
  for (int i = 0; i < 2 * IT; i++) if ((d->keeps[i] | m->keeps[i]) != d->keeps[i]) { d->keeps[i] |= m->keeps[i]; dirty = true; }
}
static char *said(Node *n) { /* a value, as a message names it */
  while (n->k == N_SOME || n->k == N_TRY) n = n->a;
  char *path = n->k == N_NAME || n->k == N_FIELD ? path_text(n) : 0;
  if (path) return path;
  if (n->k == N_BUILD) return fmt("%s(...)", last_part(n->s));
  if (n->k == N_LIST) return n->n ? "[...]" : "[]";
  return fmt("this %s", tname(n->t));
}
static char *with_owner(Node *v, Node *h) { /* how it is made with one: the struct h, or the one that has the list h as a field, or the list */
  Type *t = core(v->t);
  while (v->k == N_SOME || v->k == N_TRY) v = v->a;
  if (h && h->k == N_FIELD && path_text(h)) h = h->a;
  char *owner = h ? path_text(h) : 0;
  bool list = owner && core(h->t)->k != T_STRUCT;
  if (!owner) owner = "owner";
  if (t->k == T_STRUCT) return fmt("%s(%s,...)", t->def->name, owner);
  if (v->k == N_BUILD && v->field) return fmt("%s(%s,...)", last_part(v->s), owner);
  if (t->k == T_MAP || t->k == T_SET || t->k == T_CHANNEL) return fmt(list ? "%s().clone(%s)" : "%s(%s)", t->k == T_MAP ? "Map" : t->k == T_SET ? "Set" : "Channel", owner);
  return fmt("%s.clone(%s)", t->k != T_LIST ? "x" : v->k == N_LIST && v->n ? "[...]" : "[]", owner);
}
static bool gone_early(Life v) { return v.lo >= 0 && v.lo != NEVER; } /* whatever it is: it is gone when this function ends */
static Life of_owner(Node *n) { /* an object lives as long as the owner that was written */
  Life o = visit(n->owner);
  leaks(n->owner, 2); /* it is in there, whoever refers to it */
  return real(n->owner->t)->k == T_NULL ? (Life){OUTER, OUTER, NEVER, NEVER, 0, ANYTHING, 0} : (Life){o.lo, o.hi, NEVER, NEVER, 0, o.is | o.part, 0};
}
static Slot *stem(Node *n) { /* the variable that n is a part of */
  while (n && (n->k == N_SOME || n->k == N_TRY || (n->k == N_FIELD && !new_one(n)) || n->k == N_INDEX || (n->k == N_CALL && gives_part(n)))) n = n->k == N_CALL ? n->kids[0] : n->a;
  return n && n->k == N_NAME ? n->slot : 0;
}
static bool belongs(Node *v, Life vl, Slot *s) { /* all that is in s belongs to s, and v does too: it lasts as long as s, and s is not needed longer because of it */
  if (!s || s->life.lo == NEVER || s->life.in != NEVER || s->life.holds) return false;
  if (stem(v) == s) return true;
  Node *m = maker(v);
  return m && m->owner && stem(m->owner) == s && vl.in == NEVER && !vl.holds;
}
static void store(Node *h, Life hl, Node *v, Life vl, Node *mark) { /* v goes into the object h. mark->fits: it is known to live long enough */
  if (!is_ref(v->t)) return;
  put_there(v, mark->k == N_SET ? kept_in(mark->a) : 0, mark);
  int d = within(least(hl.lo, hl.need));
  if (!belongs(v, vl, stem(h))) {
    if (hl.lo != NEVER) demand(v, d, d);
    absorb(h, vl);
    keeps(hl, every(vl), vl.is);
  }
  if (!telling) return;
  mark->fits = vl.lo == NEVER || (hl.lo >= 0 && hl.lo != NEVER && vl.hi <= hl.lo);
  if (hl.lo == NEVER || hl.hi >= 0 || !gone_early(vl)) return;
  char *path = path_text(h);
  fail(F, v->at, "%s is gone when this function ends, but %s is not. write its owner where it is made: %s", said(v), path ? path : "what it is put into", with_owner(v, h));
}
static void put_in(Node *whole, Life *w, Node *v, Field *f) { /* v is a value of the new object `whole`. what is made right there belongs to it */
  bool taken = whole->k == N_BUILD && whole->a && v->k == N_FIELD && v->a == whole->d; /* Boss(..enemy): a field of enemy */
  if (!is_ref(v->t)) { if (!taken) visit(v); return; }
  Node *m = taken ? 0 : maker(v);
  int d = least(w->lo, whole->inner);
  put_there(v, f, v);
  if (taken) leaks(whole->a, 2);
  bool own = m && !m->owner;
  if (own) { m->inside = true; stands(m, d, d); }
  Life l = taken ? part_of(visit(whole->a)) : visit(v);
  if (taken || own || !whole->owner || !belongs(v, l, stem(whole->owner))) {
    demand(taken ? whole->a : v, within(d), within(d));
    w->in = least(w->in, own && only_new(m) ? l.in : least(l.lo, l.in));
    w->holds |= own && only_new(m) ? l.holds : every(l);
    keeps(*w, own && only_new(m) ? l.holds : every(l), own ? 0 : l.is);
  }
  if (!telling) return;
  v->fits = l.lo == NEVER || (own && only_new(m)) || (w->lo >= 0 && l.hi <= w->lo);
  if (w->hi >= 0 || own || !gone_early(l)) return;
  if (whole->k == N_BUILD && whole->field) fail(F, v->at, "%s is gone when this function ends, but the %s it is put into is not. put a copy into it: %s.clone(). or give this function an owner for both: %s", said(v), last_part(whole->s), path_text(v) ? path_text(v) : "x", with_owner(v, 0));
  char *t = real(whole->t)->def ? real(whole->t)->def->name : tname(whole->t);
  fail(F, v->at, "%s is gone when this function ends, but the %s it is put into is not. make the %s first, then what belongs to it, with it as the owner: %s", said(v), t, t, with_owner(v, 0));
}
static Life visit_clone(Node *n, Life of) { /* it copies what the object owns. what that refers to stays the same */
  Node *m = maker(n->kids[0]);
  Life r = n->owner ? of_owner(n) : made_at(n->level);
  if (m && only_new(m)) { /* f().clone(world), [].clone(world): it is made with that owner at once */
    m->inside = n->instead = true;
    stands(m, r.lo, least(r.lo, n->inner));
  } else {
    n->instead = false;
    if (!pulling) demand(n->kids[0], NEVER, within(least(r.lo, n->inner)));
  }
  r.in = of.in;
  r.holds |= of.holds | (every(of) & ~MINE);
  keeps(r, r.holds, 0);
  for (int i = 1; i < n->n; i++) put_in(n, &r, n->kids[i], core(n->t)->k == T_STRUCT ? first_field(core(n->t)->def, n->names[i]) : 0);
  return r;
}
static Life visit_call(Node *n) {
  Life a[64], r = made_at(n->level);
  int count = n->n < 64 ? n->n : 64;
  bool clones = of_library(n) && which(n) == B_CLONE, gives = is_ref(n->t);
  for (int i = 0; i < n->n; i++) if (!i || !clones) { Life l = visit(n->kids[i]); if (i < 64) a[i] = l; }
  if (!n->v && !n->inst && !n->foreign && !n->te && n->a) visit(n->a);
  if (n->te || n->foreign) return gives ? r : nothing;
  if (of_library(n)) {
    Built b = which(n);
    int last = n->n - 1;
    if (b == B_PUSH || b == B_INSERT || b == B_PUT) store(n->kids[0], a[0], n->kids[last], a[last], n);
    if (b == B_PUT || b == B_ADD) store(n->kids[0], a[0], n->kids[1], a[1], n->kids[1]);
    return !gives ? nothing : clones ? visit_clone(n, a[0]) : gives_part(n) ? part_of(a[0]) : r;
  }
  Life *g = n->inst ? &n->inst->d->gives : 0;
  uint64_t *k = n->inst ? n->inst->d->keeps : 0;
  for (int i = 0; i < n->n; i++) leaks(n->kids[i], !n->inst ? 3 : (n->inst->d->leaks[0] & bit_of(i) ? 1 : 0) | (n->inst->d->leaks[1] & bit_of(i) ? 2 : 0));
  for (int i = 0; i < count; i++) if (is_ref(n->kids[i]->t)) for (int j = 0; j < count; j++) {
    if (i == j || !is_ref(n->kids[j]->t) || (n->inst && !(k && k[i < RESULT - 1 ? i : RESULT - 1] & bit_of(j)))) continue;
    int d = within(least(least(a[j].lo, a[j].in), a[j].need));
    if (a[j].lo != NEVER) demand(n->kids[i], d, d);
    absorb(n->kids[j], a[i]);
    bool itself = k && k[IT + (i < RESULT - 1 ? i : RESULT - 1)] & bit_of(j);
    keeps(part_of(a[j]), every(a[i]), itself ? a[i].is : 0);
    if (!telling || !itself || !gone_early(a[i]) || a[j].lo == NEVER || a[j].hi >= 0) continue;
    char *path = path_text(n->kids[j]);
    if (!path) path = "owner";
    fail(F, n->kids[i]->at, "%s is gone when this function ends, but %s puts it into %s, which is not. write its owner where it is made: %s", said(n->kids[i]), last_part(n->inst->d->name), path, with_owner(n->kids[i], n->kids[j]));
  }
  if (!gives) return nothing;
  if (g && !(g->is & MINE) && (g->is | g->part) & GIVEN) r = nothing; /* it never makes a new one: what it gives was there before */
  for (int i = 0; i < count; i++) {
    if (!is_ref(n->kids[i]->t) || a[i].lo == NEVER) continue;
    if (!g || g->is & bit_of(i)) r = either(r, a[i]);
    if (!g || g->part & bit_of(i)) r = either(r, part_of(a[i]));
    if (!g || g->holds & bit_of(i)) { r.in = least(r.in, least(a[i].lo, a[i].in)); r.holds |= every(a[i]); }
  }
  if (!g || g->part & ANYTHING) { r.lo = OUTER; r.part |= ANYTHING; }
  if (!g || every(*g) & ANYTHING) { r.in = OUTER; r.holds |= ANYTHING; }
  if (g && (g->part | g->holds) & MINE) { r.in = least(r.in, n->level); r.holds |= n->level == CALLER ? MINE : 0; } /* more than one new object, and the one does not belong to the other */
  if (k && k[RESULT]) for (int j = 0; j < count; j++) if (k[RESULT] & bit_of(j) && is_ref(n->kids[j]->t) && a[j].lo != NEVER) { /* what it gives, or something of that, is in this one too */
    int d = within(least(least(a[j].lo, a[j].in), a[j].need));
    demand(n, d, d);
    absorb(n->kids[j], r);
    keeps(part_of(a[j]), every(r), 0);
  }
  return r;
}
static Life visit(Node *n) {
  if (!n) return nothing;
  if (n->value) { if (n->value->k == N_LIST || n->value->k == N_BUILD) { stands(n->value, n->level, n->inner); visit(n->value); } return is_ref(n->t) ? made_at(n->level) : nothing; }
  Life r = made_at(n->level), l;
  switch (n->k) {
  case N_NAME: if (!n->slot) return nothing; l = n->slot->life; l.need = n->slot->inner; return l;
  case N_SOME: case N_TRY: l = visit(n->a); return is_ref(n->t) ? l : nothing;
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
    leaks(n->a, 2);
    demand(n->a, within(least(n->level, n->inner)), within(least(n->level, n->inner)));
    if (telling) n->sound = l.lo == NEVER || (n->level >= 0 && l.hi <= n->level);
    r.in = l.lo;
    r.holds = every(l);
    return r;
  case N_BUILD:
    if (is_result(n)) {
      Node *v = n->kids[0], *m = maker(v);
      if (!is_ref(v->t)) { visit(v); return r; }
      n->instead = copies(n) && visit(v).hi >= 0;
      if (m && !m->owner) m->inside = true;
      if (!n->instead && !(pulling && n->carried)) demand(v, n->level, n->inner);
      l = visit(v);
      if (n->instead) return r;
      if (telling) {
        n->sound = l.lo == NEVER || (n->level < 0 ? l.hi < 0 : l.hi <= n->level);
        if (n->level < 0 && gone_early(l)) fail(F, v->at, "%s belongs to something that is gone when this function ends: return x.clone()", said(v));
      }
      return either(r, l);
    }
    if (n->owner) r = of_owner(n);
    visit(n->a);
    for (int i = 0; i < n->n; i++) put_in(n, &r, n->kids[i], n->field || core(n->t)->k != T_STRUCT ? 0 : first_field(core(n->t)->def, n->names[i]));
    return r;
  case N_LIST: for (int i = 0; i < n->n; i++) put_in(n, &r, n->kids[i], 0); return r;
  case N_COMP:
    l = visit(n->b);
    if (n->slot && is_ref(n->slot->type)) {
      if (real(n->b->t)->k == T_CHANNEL) l = made_at(least(n->level, n->slot->need));
      else { demand(n->b, within(pulling ? n->slot->pull : n->slot->need), within(n->slot->inner)); l = part_of(l); }
      takes(n->slot, l, n->b, true);
    }
    visit(n->c);
    put_in(n, &r, n->a, 0);
    return r;
  case N_SPAWN: for (int i = 0; i < n->a->n; i++) visit(n->a->kids[i]); return r;
  case N_CALL: return visit_call(n);
  case N_INTERP: for (int i = 0; i < n->n; i++) if (n->kids[i]->k == N_EXPR) visit(n->kids[i]->a); return nothing;
  case N_RANGE: case N_BIN: visit(n->a); visit(n->b); return nothing;
  case N_NEG: case N_NOT: visit(n->a); return nothing;
  default: return nothing;
  }
}

/* ---------- statements ---------- */
static bool new_result(Node *n) { return is_result(n) || (n->k == N_CALL && (n->te || (n->inst && !n->inst->d->old_result))); }
static void feeds(Node *n, Slot *v) { /* the value of n goes to the variable v, which a loop gives new ones */
  while (n->k == N_SOME || n->k == N_TRY) n = n->a;
  if (n->k == N_NAME && n->slot) {
    Slot *u = n->slot;
    if (u == v) return;
    if (u->again) spoiled = u;
    else if (u->feeds && u->feeds != v) spoiled = u->feeds;
    else if (!u->feeds) { u->feeds = v; moved = true; }
    return;
  }
  Node *m = maker(n);
  if (!m) { demand(n, v->need, v->inner); return; }
  if (is_result(m) || (m->k == N_CALL && m->inst && (m->inst->d->gives.part | m->inst->d->gives.holds) & MINE)) { spoiled = v; return; }
  m->carried = v;
  if (m->owner) demand(m->owner, within(v->need), within(v->need));
  if (m->k != N_CALL || m->te || m->foreign || of_library(m)) return;
  for (int i = 0; i < m->n; i++) {
    Life *g = m->inst ? &m->inst->d->gives : 0;
    if (g && g->is & bit_of(i)) feeds(m->kids[i], v);
    if (!g || (g->part | g->holds) & bit_of(i)) demand(m->kids[i], within(v->need), within(v->need));
  }
}
static void hands(Node *n) { /* return n; in a loop */
  while (n->k == N_SOME || is_result(n)) {
    if (n->k == N_SOME) { n = n->a; continue; }
    if (copies(n) || !is_ref(n->kids[0]->t)) return;
    n->carried = &giving;
    n = n->kids[0];
  }
  if (n->k != N_NAME || !n->slot || !n->slot->again) feeds(n, &giving); /* else it is in the right place already */
}
static Slot *returned(Node *n) { while (n->k == N_SOME || is_result(n)) n = n->k == N_SOME ? n->a : n->kids[0]; return n->k == N_NAME ? n->slot : 0; }
static void follow(Node *n) {
  Life l;
  if (!n) return;
  switch (n->k) {
  case N_BLOCK: for (int i = 0; i < n->n; i++) follow(n->kids[i]); return;
  case N_EXPR: visit(n->a); return;
  case N_SET: {
    if (n->a->k != N_NAME) {
      visit(n->a->b);
      Life h = visit(n->a->a);
      l = visit(n->b);
      store(n->a->a, h, n->b, l, n);
      return;
    }
    Slot *s = n->a->slot;
    l = visit(n->b);
    if (is_ref(s->type) && is_ref(n->b->t)) {
      Slot *to = !pulling ? 0 : s->again ? n->level > s->home ? s : 0 : s->feeds;
      if (to) feeds(n->b, to);
      if (!pulling || !s->again || !to) demand(n->b, pulling ? s->pull : s->need, s->inner);
      if (n->level > s->home) leaks(n->b, 1); /* it lasts longer than the round */
      takes(s, l, n->b, false);
    } else if (pulling && of_text(n->b)) demand(n->b, n->level, NEVER); /* at the end of the round it gets a copy */
    return;
  }
  case N_DESTROY: visit(n->a); return;
  case N_IF: visit(n->a); follow(n->b); follow(n->c); return;
  case N_WHILE: visit(n->a); follow(n->b); return;
  case N_FOR:
    l = visit(n->a);
    if (pulling) demand(n->a, n->level, NEVER); /* it is looked at in every round */
    if (n->slot && is_ref(n->slot->type)) {
      if (real(n->a->t)->k == T_CHANNEL) l = made_at(least(n->level + 1, n->slot->need));
      else { demand(n->a, within(pulling ? n->slot->pull : n->slot->need), within(n->slot->inner)); l = part_of(l); }
      takes(n->slot, l, n->a, true);
    }
    follow(n->b);
    return;
  case N_MATCH: {
    l = visit(n->a);
    bool whole = core(n->a->t)->k == T_RESULT;
    for (int i = 0; i < n->n; i++) {
      Node *arm = n->kids[i], *p = arm->n == 1 && arm->kids[0]->k == N_CASE ? arm->kids[0] : 0;
      if (p && p->v) for (int j = 0; j < p->n; j++) {
        Slot *s = p->kids[j]->slot;
        if (!s || eq(p->names[j], "_")) continue;
        if (pulling && core(s->type)->k == T_TEXT) demand(n->a, n->level, NEVER);
        if (!is_ref(s->type)) continue;
        int d = pulling ? s->pull : s->need;
        if (pulling && whole && s->feeds) feeds(n->a, s->feeds);
        if (whole) demand(n->a, d, s->inner); else demand(n->a, within(d), within(s->inner));
        takes(s, whole ? l : part_of(l), n->a, !whole);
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
    if (telling && !I->d->known && !fresh(n->a) && !(s && !s->mixed && !s->sink && !(s->leaks & 3))) I->d->known = dirty = true;
    if (!one && (!pulling || !s || !s->again)) demand(n->a, CALLER, CALLER);
    Life *g = &I->d->gives, was = *g;
    g->is |= l.is;
    g->part |= l.part;
    g->holds |= l.holds;
    if (was.is != g->is || was.part != g->part || was.holds != g->holds) dirty = true;
    if (core(I->rt)->k == T_RESULT && !new_result(n->a) && !I->d->old_result) I->d->old_result = dirty = true;
    if (!telling) return;
    n->fits = l.lo == NEVER || l.hi < 0;
    if (gone_early(l)) fail(F, n->a->at, "%s belongs to something that is gone when this function ends: return x.clone()", said(n->a));
    return;
  }
  default: return;
  }
}
static void prepare(Node *n) { /* before the first look: nothing is known */
  if (!n) return;
  n->level = late ? 0 : around;
  n->inner = NEVER;
  n->fits = n->sound = n->inside = n->instead = false;
  n->into = 0;
  n->carried = 0;
  if (n->value) { prepare(n->value); return; }
  if (n->k == N_FOR || n->k == N_WHILE) {
    if (n->k == N_FOR) prepare(n->a);
    if (around == 90) fail(F, n->at, "too many loops inside each other");
    nest[++around] = n;
    if (n->k == N_WHILE) prepare(n->a);
    if (n->slot && n->k == N_FOR) n->slot->home = least(n->slot->home, around);
    prepare(n->b);
    around--;
    return;
  }
  if (n->k == N_RETURN && n->a && is_ref(n->a->t) && around) giving.site = least(giving.site, around);
  if (n->k == N_COMP && n->slot) n->slot->home = least(n->slot->home, around);
  if (n->k == N_CASE) for (int i = 0; i < n->n; i++) if (n->kids[i]->slot) n->kids[i]->slot->home = least(n->kids[i]->slot->home, around);
  if (n->k == N_SET && n->a->k == N_NAME) {
    int h = around;
    while (h && n->outside < nest[h]->outside) h--;
    Slot *s = n->a->slot;
    s->home = least(s->home, h);
    s->site = least(s->site, around > h ? around : NEVER);
  }
  for (int i = 0; i < n->n; i++) prepare(n->kids[i]);
  prepare(n->a);
  if (n->k != N_CALL) { prepare(n->b); prepare(n->c); }
  prepare(n->owner);
}
static void forget(Node *n) { /* what feeds() said */
  if (!n) return;
  n->carried = 0;
  for (int i = 0; i < n->n; i++) forget(n->kids[i]);
  forget(n->a);
  if (n->k != N_CALL) { forget(n->b); forget(n->c); }
  forget(n->owner);
}
static void settle(Node **code, int n) {
  int rounds = 0;
  do {
    moved = false;
    for (int i = 0; i < n; i++) if (code[i]->k >= N_SET) follow(code[i]); else visit(code[i]);
  } while (moved && ++rounds < 1000 && !spoiled);
}
static void given_lives(void) { /* only the parameters are there */
  for (int i = 0; i < nslots; i++) slots[i]->life = nothing;
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name)) {
    if (is_ref(slots[j]->type)) slots[j]->life = (Life){OUTER, OUTER, OUTER, NEVER, bit_of(i), 0, 0};
    break;
  }
}
static void find_owners(Node **code, int n) { /* the statements of a function, and its conditions */
  around = 0;
  late = getenv("FRACTAL_LATE");
  telling = pulling = false;
  spoiled = 0;
  for (int i = 0; i < nslots; i++) {
    Slot *s = slots[i];
    s->home = s->site = NEVER;
    s->feeds = 0;
    s->again = s->mine = s->mixed = false;
    s->leaks = 0;
    s->sink = 0;
  }
  giving = (Slot){.type = I->rt, .need = CALLER, .inner = CALLER, .site = NEVER};
  for (int i = 0; i < n; i++) prepare(code[i]);
  given_lives();
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name)) { slots[j]->home = 0; slots[j]->mixed = true; break; }
  for (int i = 0; i < nslots; i++) { slots[i]->home = slots[i]->home == NEVER ? 0 : slots[i]->home; slots[i]->need = slots[i]->home; slots[i]->inner = NEVER; }
  settle(code, n);
  /* state=step(state); in a loop. when nothing else can hold an old value, it goes with the round that replaced it */
  bool any = giving.again = giving.site != NEVER && !late;
  for (int i = 0; i < nslots; i++) any |= slots[i]->again = is_ref(slots[i]->type) && real(slots[i]->type)->k != T_RESULT && slots[i]->site != NEVER && slots[i]->need < 30 && !late;
  for (pulling = true; any;) {
    spoiled = 0;
    for (int i = 0; i < nslots; i++) { slots[i]->feeds = 0; slots[i]->pull = slots[i]->again ? NEVER : slots[i]->home; }
    giving.pull = NEVER;
    for (int i = 0; i < n; i++) forget(code[i]);
    settle(code, n);
    for (int i = -1; i < nslots && !spoiled; i++) {
      Slot *s = i < 0 ? &giving : slots[i];
      if (!s->again) continue;
      int to = least(s->pull, s->site);
      for (int j = 0; j < nslots; j++) if (slots[j]->feeds == s) to = least(to, slots[j]->pull);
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
  given_lives(); /* again, now that every level is known */
  settle(code, n);
  telling = true;
  settle(code, n);
  telling = false;
  for (int i = 0; i < I->d->nfields; i++) for (int j = 0; j < nslots; j++) if (eq(slots[j]->name, I->d->fields[i].name))
    for (int k = 0; k < 2; k++) if (slots[j]->leaks >> k & 1 && !(I->d->leaks[k] & bit_of(i))) { I->d->leaks[k] |= bit_of(i); dirty = true; }
}
