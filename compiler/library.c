/* the part of the standard library that is written in C. the rest is Fractal code in std/. included by check.c */

typedef enum {
  B_SIGN, /* checked and written from the two texts below */
  B_LENGTH, B_TEXT, B_PUSH, B_POP, B_REMOVE, B_INSERT, B_REVERSE, B_SORT, B_SUM, B_ORDER, B_ARRANGE,
  B_GET, B_PUT, B_TAKE, B_HAS, B_ADD,
  B_CLONE, B_HASH, B_COMPARE, B_JSON,
  B_ABS, B_MIN, B_MAX, B_CLAMP, B_POWER, B_BITS2, B_BITSNOT,
  B_JOIN, B_STOP, B_SEND, B_RECEIVE, B_CLOSE,
  B_KEPT,
  B_POINTER, B_SIZE, B_LOAD, B_STORE, B_OFFSET, B_COPY, B_STRING
} Built;
/* sign: result:values. n nothing, i int, w i128, f float, b bool, c char, s string, S string[], C char[], B u8[], W u16[], ? after it: or null.
   c: $1 $2 are the values, @ is the place for a message */
static const struct { const char *name; Built b; int args; const char *sign, *c; bool changes; } library[] = {
  {"io.print", B_SIGN, 1, "n:s", "rt_print($1)"},
  {"io.print_error", B_SIGN, 1, "n:s", "rt_eprint($1)"},
  {"io.arguments", B_SIGN, 0, "S:", "rt_arguments()"},
  {"io.environment", B_SIGN, 1, "s?:s", "rt_environment($1)"},
  {"io.write", B_SIGN, 1, "n:s", "rt_write($1)"},
  {"io.write_bytes", B_SIGN, 1, "n:B", "rt_write_bytes($1)"},
  {"inner.read_line", B_SIGN, 0, "s?:", "rt_read_line(0)"},
  {"inner.read_all", B_SIGN, 0, "s?:", "rt_read_line(1)"},
  {"inner.error", B_SIGN, 0, "i:", "rt_error"},
  {"inner.error_text", B_SIGN, 0, "s:", "rt_error_text()"},
  {"list.length", B_LENGTH, 1},
  {"list.push", B_PUSH, 2, .changes = true},
  {"list.pop", B_POP, 1, .changes = true},
  {"list.remove", B_REMOVE, 2, .changes = true},
  {"list.insert", B_INSERT, 3, .changes = true},
  {"list.reverse", B_REVERSE, 1},
  {"list.sort", B_SORT, 1, .changes = true},
  {"list.sum", B_SUM, 1},
  {"inner.order", B_ORDER, 1},
  {"inner.arrange", B_ARRANGE, 2, .changes = true},
  {"string.length", B_LENGTH, 1},
  {"list.join", B_SIGN, 2, "s:Ss", "rt_join($1, $2, @)"},
  {"list.text", B_TEXT, 1},
  {"string.chars", B_SIGN, 1, "C:s", "rt_chars($1)"},
  {"string.bytes", B_SIGN, 1, "B:s", "rt_bytes($1)"},
  {"string.utf16", B_SIGN, 1, "W:s", "rt_utf16($1)"},
  {"string.starts", B_SIGN, 2, "b:ss", "rt_starts($1, $2)"},
  {"string.ends", B_SIGN, 2, "b:ss", "rt_ends($1, $2)"},
  {"string.find", B_SIGN, 2, "i?:ss", "rt_find($1, $2, 0)"},
  {"string.find", B_SIGN, 3, "i?:ssi", "rt_find($1, $2, $3)"}, /* from there on */
  {"inner.find_from", B_SIGN, 3, "i?:ssi", "rt_find($1, $2, $3)"},
  {"string.replace", B_SIGN, 3, "s:sss", "rt_replace($1, $2, $3, @)"},
  {"string.trim", B_SIGN, 1, "s:s", "rt_trim($1, 3)"},
  {"string.trim", B_SIGN, 2, "s:ss", "rt_trim_of($1, $2, 3)"}, /* these characters only */
  {"string.trim_start", B_SIGN, 1, "s:s", "rt_trim($1, 1)"},
  {"string.trim_start", B_SIGN, 2, "s:ss", "rt_trim_of($1, $2, 1)"},
  {"string.trim_end", B_SIGN, 1, "s:s", "rt_trim($1, 2)"},
  {"string.trim_end", B_SIGN, 2, "s:ss", "rt_trim_of($1, $2, 2)"},
  {"string.upper", B_SIGN, 1, "s:s", "rt_case($1, 1)"},
  {"string.lower", B_SIGN, 1, "s:s", "rt_case($1, 0)"},
  {"string.parse_int", B_SIGN, 1, "i?:s", "rt_parse_int($1)"},
  {"string.parse_i128", B_SIGN, 1, "w?:s", "rt_parse_big($1)"},
  {"string.parse_float", B_SIGN, 1, "f?:s", "rt_parse_float($1)"},
  {"char.is_letter", B_SIGN, 1, "b:c", "uc_letter($1)"},
  {"char.is_digit", B_SIGN, 1, "b:c", "uc_digit($1)"},
  {"char.is_space", B_SIGN, 1, "b:c", "uc_space($1)"},
  {"char.is_ascii", B_SIGN, 1, "b:c", "($1 < 128)"},
  {"char.upper", B_SIGN, 1, "c:c", "uc_upper($1)"},
  {"char.lower", B_SIGN, 1, "c:c", "uc_lower($1)"},
  {"char.code", B_SIGN, 1, "i:c", "(i64)$1"},
  {"char.from_code", B_SIGN, 1, "c:i", "rt_scalar($1, @)"},
  {"enum.code", B_SIGN, 1, "i:e", "(i64)$1"}, /* e: an enum whose cases hold nothing */
  {"map.length", B_LENGTH, 1},
  {"map.get", B_GET, 2},
  {"map.put", B_PUT, 3, .changes = true},
  {"map.remove", B_TAKE, 2, .changes = true},
  {"map.contains", B_HAS, 2},
  {"set.length", B_LENGTH, 1},
  {"set.add", B_ADD, 2, .changes = true},
  {"set.remove", B_TAKE, 2, .changes = true},
  {"set.contains", B_HAS, 2},
  {"task.join", B_JOIN, 1}, /* join and receive may get seconds, too: at most that long */
  {"task.stop", B_STOP, 1},
  {"channel.send", B_SEND, 2},
  {"channel.receive", B_RECEIVE, 1},
  {"channel.close", B_CLOSE, 1},
  {"math.absolute", B_ABS, 1},
  {"math.minimum", B_MIN, 2},
  {"math.maximum", B_MAX, 2},
  {"math.clamp", B_CLAMP, 3},
  {"math.power", B_POWER, 2},
  {"math.wide", B_SIGN, 1, "w:w", "$1"}, /* math.wide(x)*y%m: the same number as an i128 */
  {"math.square_root", B_SIGN, 1, "f:f", "__builtin_sqrt($1)"},
  {"math.floor", B_SIGN, 1, "i:f", "rt_floor($1)"},
  {"math.truncate", B_SIGN, 1, "i:f", "rt_f2i($1)"},
  {"math.ceiling", B_SIGN, 1, "i:f", "rt_ceiling($1)"},
  {"math.round", B_SIGN, 1, "i:f", "rt_round($1)"},
  {"math.round_even", B_SIGN, 1, "i:f", "rt_round_even($1)"},
  {"math.is_nan", B_SIGN, 1, "b:f", "($1 != $1)"},
  {"math.is_finite", B_SIGN, 1, "b:f", "($1 - $1 == 0)"},
  {"math.sine", B_SIGN, 1, "f:f", "rt_sine($1)"},
  {"math.cosine", B_SIGN, 1, "f:f", "rt_cosine($1)"},
  {"math.tangent", B_SIGN, 1, "f:f", "rt_tangent($1)"},
  {"math.arc_tangent", B_SIGN, 2, "f:ff", "rt_arc_tangent($1, $2)"},
  {"math.exponential", B_SIGN, 1, "f:f", "rt_exponential($1)"},
  {"math.logarithm", B_SIGN, 1, "f:f", "rt_logarithm($1)"},
  {"inner.bits_to_float", B_SIGN, 2, "f:ii", "rt_bits_to_float($1, $2)"},
  {"bits.and", B_BITS2, 2, "", "$1 & $2"},
  {"bits.or", B_BITS2, 2, "", "$1 | $2"},
  {"bits.xor", B_BITS2, 2, "", "$1 ^ $2"},
  {"bits.shift_left", B_BITS2, 2, "", "rt_shl($1, $2)"},
  {"bits.shift_right", B_BITS2, 2, "", "rt_shr($1, $2)"}, {"bits.shift_right_signed", B_BITS2, 2, "", "rt_sar($1, $2)"},
  {"bits.not", B_BITSNOT, 1, "", "~$1"},
  {"inner.bytes_to_int", B_SIGN, 4, "i:Biib", "rt_bytes_to_int($1, $2, $3, $4, @)"},
  {"inner.file_read", B_SIGN, 1, "B?:s", "rt_file_read($1)"},
  {"inner.file_write", B_SIGN, 2, "b:ss", "rt_file_write($1, $2, 1)"},
  {"inner.file_append", B_SIGN, 2, "b:ss", "rt_file_write($1, $2, 2)"},
  {"inner.file_two", B_SIGN, 3, "b:ssb", "rt_file_two($1, $2, $3)"},
  {"inner.file_facts", B_SIGN, 1, "I?:s", "rt_file_facts($1)"},
  {"inner.file_link", B_SIGN, 1, "b:s", "rt_file_link($1)"},
  {"inner.file_write_bytes", B_SIGN, 2, "b:sB", "rt_file_write_bytes($1, $2)"},
  {"inner.file_list", B_SIGN, 1, "S?:s", "rt_file_list($1)"},
  {"inner.file_delete", B_SIGN, 1, "b:s", "rt_file_delete($1)"},
  {"inner.fleeting", B_SIGN, 1, "n:s", "rt_fleeting($1)"},
  {"inner.current_folder", B_SIGN, 0, "s:", "rt_current_folder()"},
  {"inner.file_kind", B_SIGN, 1, "i:s", "rt_file_kind($1)"},
  {"inner.clock", B_SIGN, 0, "i:", "os_clock()"},
  {"inner.sleep", B_SIGN, 1, "n:i", "rt_sleep($1)"},
  {"inner.wall_clock", B_SIGN, 0, "i:", "os_date()"},
  {"inner.system_offset", B_SIGN, 1, "i?:i", "os_offset($1)"},
  {"inner.run", B_SIGN, 6, "S?:sSssSi", "rt_program($1, $2, $3, $4, $5, $6, @, 0)"},
  {"inner.run_bytes", B_SIGN, 6, "B?:sSssSi", "rt_program($1, $2, $3, $4, $5, $6, @, 1)"},
  {"inner.any_text", B_SIGN, 1, "s:B", "rt_any_text($1)"},
  {"inner.child", B_SIGN, 4, "H?:sSsS", "rt_child_start($1, $2, $3, $4, @)"},
  {"inner.child_receive", B_SIGN, 1, "B:H", "rt_child_receive($1)"},
  {"inner.child_send", B_SIGN, 2, "b:Hs", "rt_child_send($1, $2)"},
  {"inner.child_feed", B_SIGN, 2, "n:Hs", "rt_child_feed($1, $2)"},
  {"inner.child_last", B_SIGN, 1, "n:H", "rt_child_last($1)"},
  {"inner.child_wait", B_SIGN, 1, "i:H", "rt_child_wait($1)"},
  {"inner.child_stop", B_SIGN, 1, "n:H", "rt_child_stop($1)"},
  {"inner.find_address", B_SIGN, 1, "S?:s", "rt_net_find($1)"},
  {"inner.connect", B_SIGN, 3, "H?:sii", "rt_net_connect($1, $2, $3)"},
  {"inner.listen", B_SIGN, 2, "H?:ib", "rt_net_listen($1, $2)"},
  {"inner.accept", B_SIGN, 2, "H?:Hb", "rt_net_accept($1, $2)"},
  {"inner.receive", B_SIGN, 2, "B?:Hi", "rt_net_receive($1, $2)"},
  {"inner.send", B_SIGN, 2, "b:Hs", "rt_net_put((rt_socket *)($1)->what, ($2).p, ($2).n, 0)"},
  {"inner.send_bytes", B_SIGN, 2, "b:HB", "rt_net_put((rt_socket *)($1)->what, ($2)->p, (i64)($2)->n, 0)"},
  {"inner.reply", B_SIGN, 2, "b:Hs", "rt_net_put((rt_socket *)($1)->what, ($2).p, ($2).n, 1)"},
  {"inner.reply_bytes", B_SIGN, 2, "b:HB", "rt_net_put((rt_socket *)($1)->what, ($2)->p, (i64)($2)->n, 1)"},
  {"inner.finish", B_SIGN, 1, "n:H", "rt_net_finish((rt_socket *)($1)->what)"},
  {"inner.stream", B_SIGN, 2, "H:Hi", "rt_stream_new($1, $2)"},
  {"inner.stream_send", B_SIGN, 2, "b:Hs", "rt_stream_send($1, ($2).p, ($2).n)"},
  {"inner.stream_send_bytes", B_SIGN, 2, "b:HB", "rt_stream_send($1, ($2)->p, (i64)($2)->n)"},
  {"inner.stream_last", B_SIGN, 2, "n:HB", "rt_stream_last((rt_stream *)($1)->what, ($2)->p, (i64)($2)->n)"},
  {"inner.shut", B_SIGN, 1, "n:H", "rt_net_close($1)"},
  {"inner.port", B_SIGN, 1, "i:H", "rt_net_port($1)"},
  {"inner.peer", B_SIGN, 1, "s:H", "rt_net_peer($1)"},
  {"inner.users", B_SIGN, 1, "i:H", "rt_net_users($1)"},
  {"inner.answer", B_SIGN, 1, "n:H", "rt_net_answer($1)"},
  {"inner.answered", B_SIGN, 1, "i:H", "rt_net_answered($1)"},
  {"inner.left", B_SIGN, 1, "i:H", "rt_net_left($1)"},
  {"inner.ready", B_SIGN, 2, "I:Li", "rt_net_ready($1, $2)"},
  {"inner.ask", B_SIGN, 4, "B?:siBi", "rt_net_ask($1, $2, $3, $4)"},
  {"inner.platform", B_SIGN, 0, "i:", "OS_PLATFORM"},
  {"inner.random_bytes", B_SIGN, 1, "B:i", "rt_random_bytes($1)"},
  {"inner.byte", B_SIGN, 2, "i:si", "(i64)(unsigned char)($1).p[$2]"},
  {"inner.ranges", B_SIGN, 1, "I:b", "rt_ranges($1)"},
  {"inner.stop", B_SIGN, 1, "n:s", "rt_stop_(@, ($1).p, ($1).n)"},
  {"process.exit", B_SIGN, 1, "n:i", "rt_exit((int)$1)"},
  {"inner.engines", B_KEPT, 0},
  {"foreign.pointer", B_POINTER, 1},
  {"foreign.size", B_SIZE, 1},
  {"pointer.load", B_LOAD, 1},
  {"pointer.store", B_STORE, 2},
  {"pointer.offset", B_OFFSET, 2},
  {"pointer.list", B_COPY, 2},
  {"pointer.text", B_STRING, 1},
  {"clone", B_CLONE, 1}, {"hash", B_HASH, 1}, {"compare", B_COMPARE, 2}, {"json", B_JSON, 1}, {"pretty_json", B_JSON, 1}};
#define LIBRARY (int)(sizeof library / sizeof *library)
static int built(File *from, const char *s) { /* its place in the library, or -1 */
  if (!hidden(from, s)) for (int i = 0; i < LIBRARY; i++) if (eq(s, library[i].name)) return i;
  return -1;
}
static char *library_name(File *from, const char *s) { /* where the library has a function of this name */
  Buf b = {0};
  const char *last = last_part((char *)s);
#define SUGGEST(x) do { if (!hidden(from, x)) put(&b, fmt("%s%s", b.n ? " or " : "", x)); } while (0)
  for (int i = 0; i < LIBRARY; i++) if (eq(last_part((char *)library[i].name), last) && !strstr(library[i].name, "pointer") && strncmp(library[i].name, "foreign.", 8)) SUGGEST(library[i].name);
  for (int i = 0; i < ndefs; i++) if (defs[i]->f->lib && !defs[i]->outer && !is_type(defs[i]) && eq(defs[i]->name, last)) SUGGEST(full_name(defs[i]));
  return b.n ? b.p : 0;
}

#define NAME(x) put(b, fmt("%s%s", b->n ? ", " : ": ", x))
static char *names_in(const char *space) { /* the functions of a codespace of the library: ": a, b, c" */
  Buf all = {0}, *b = &all;
  size_t k = strlen(space);
  for (int i = 0; i < LIBRARY; i++) if (!strncmp(library[i].name, space, k) && library[i].name[k] == '.' && !eq(space, "inner")) NAME(library[i].name + k + 1);
  for (int i = 0; i < ndefs; i++) if (defs[i]->f->lib && !defs[i]->outer && !is_type(defs[i]) && !strncmp(full_name(defs[i]), space, k) && full_name(defs[i])[k] == '.' && !(eq(space, "list") && strpbrk(defs[i]->name, "123468"))) NAME(defs[i]->name); /* not u16_le and the like */
  return b->n ? b->p : "";
}
static void names_from(Def *d, bool functions, Def *top, Buf *b) {
  if (functions) {
    for (int i = 0; i < d->nmembers; i++) if (d->members[i]->k == D_FUNCTION && member_of(top, d->members[i]->name) == d->members[i]) NAME(d->members[i]->name);
    for (int i = 0; i < d->nfrom; i++) if (d->origin && d->origin[i]) names_from(d->origin[i], true, top, b);
  } else for (int i = 0; i < d->nfields; i++) if (!d->fields[i].remove && !(d->f->lib && strstr(" socket last old rest clients turn handle more web limit stream frames masks quiet over letters stage ", fmt(" %s ", d->fields[i].name)))) NAME(d->fields[i].name); /* those belong to the library alone */
}
#undef NAME
static char *names_of(Def *d, bool functions) { /* what a struct or enum has instead */
  Buf b = {0};
  names_from(d, functions, d, &b);
  if (functions && !b.n && d->k == D_STRUCT && d->nfields) return fmt(", only fields%s", names_of(d, false));
  return b.n ? b.p : "";
}

/* ---------- check ---------- */
static Type t_u8 = {T_INT, .w = -8}, t_u16 = {T_INT, .w = -16};
static Type *sign_type(char c, bool null) { /* H: a socket. it is a Channel for the compiler: a copy is the same one, and it is closed when the last one ends */
  if (c == 'H' || c == 'L') { Type *h = new_type(T_CHANNEL); h->of = &t_u8; if (c == 'L') h = list_of(h); return null ? maybe(h) : h; }
  Type *t = c == 'n' ? &t_none : c == 'i' ? &t_int : c == 'w' ? &t_i128 : c == 'f' ? &t_float : c == 'b' ? &t_bool : c == 'c' ? &t_char : c == 's' ? &t_text :
            list_of(c == 'S' ? &t_text : c == 'C' ? &t_char : c == 'W' ? &t_u16 : c == 'I' ? &t_int : &t_u8);
  return null ? maybe(t) : t;
}
static Node *imagined_call(Type *t, Type *w, int at);
static void has_json(Type *t, Node *n, bool reads, Def ***seen, int *count, char *what);
static bool is_json(Type *t);
static bool is_date(Type *t);
static Inst *date_json(Type *t, int at, bool reads);
static void needs_order(Node *n, Type *t, Type *other) { /* can values of this type be put in order? for a struct: finds its compare */
  t = core(t);
  n->b = 0;
  if (t->k == T_INT || t->k == T_FLOAT || t->k == T_TEXT || t->k == T_CHAR || t->k == T_BOOL || (t->k == T_ENUM && !t->def->data && !member_of(t->def, "compare"))) return;
  Def *m = t->k == T_STRUCT || t->k == T_ENUM ? member_of(t->def, "compare") : 0;
  if (!m && t->k == T_STRUCT) mend_compared(t->def, member_of(t->def, "compare_to"));
  if (!m) fail(F, n->at, t->def ? "%s has no order: write Comparison compare(%s other){...} in it" : "%s has no order", tname(t), tname(t));
  Type *f = new_type(T_FN), *w = new_type(T_FN);
  f->def = m;
  ADD(w->in, w->nin, t);
  ADD(w->in, w->nin, t->k == T_STRUCT ? core(other) : t);
  n->b = imagined_call(f, w, n->at);
  if (core(n->b->t)->k != T_ENUM || !eq(core(n->b->t)->def->name, "Comparison")) fail(F, n->at, "compare of %s must give a Comparison", tname(t));
  if (real(n->b->t)->k == T_MAYBE) used(&n->b);
}
static Type *order_type(Node *n) { return &lookup(&library_file, n->at, "Comparison", D_ENUM, D_ENUM)->type; }
static Node *length_of(Node *n) { return n->k == N_CALL && n->v && !n->inst && library[n->v - 1].b == B_LENGTH ? n->kids[0] : 0; }
static bool stops; /* the program has a task.stop() */
static Type **stopped; /* what the Tasks give that it stops: join() of such a Task can give null. objects can be null anyway */
static int nstopped;
static bool can_be_stopped(Type *of) {
  Type *t = core(of);
  for (int i = 0; i < nstopped; i++) if (stopped[i]->k == t->k && stopped[i]->def == t->def && stopped[i]->w == t->w) return true;
  return false;
}
static Type *check_built(Node *n, int at) {
  if (at + 1 < LIBRARY && n->n == library[at].args + 1 && n->n == library[at + 1].args && eq(library[at].name, library[at + 1].name)) at++; /* s.find(part,start), s.trim(" ") */
  Built b = library[at].b;
  const char *name = library[at].name;
  if (n->n == 3 && eq(name, "map.get")) mend_or(n);
  if (n->n != library[at].args && b != B_CLONE && !(n->n == 2 && (b == B_JOIN || b == B_RECEIVE))) fail(F, n->at, "%s takes %d values but got %d", name, library[at].args - n->i, n->n - n->i);
  n->v = at + 1;
  if (library[at].changes && n->n) not_constant(n->kids[0]);
  if (b == B_SIGN) {
    const char *s = library[at].sign, *in = strchr(s, ':') + 1;
    for (int i = 0; i < n->n; i++) {
      Type *w = sign_type(in[i], false), *have = real(n->kids[i]->t);
      if (in[i] == 'S' && have->k == T_LIST && real(have->of)->k == T_MAYBE && core(have->of)->k == T_TEXT) continue; /* looked at while the program runs */
      if (real(n->kids[i]->t)->k == T_MAYBE) used(&n->kids[i]);
      if (in[i] == 's' && real(n->kids[i]->t)->k != T_TEXT && !strncmp(name, "io.", 3)) mend_text(n), fail(F, n->kids[i]->at, "%s takes a string: write %s($\"{x}\")", name, name);
      if (!i && joined && eq(name, "list.join") && have->k == T_LIST && core(have->of)->k == T_OPEN) { ADD(asks_text, nasks_text, n); continue; }
      if (!i && eq(name, "list.join") && !same(n->kids[0]->t, w)) mend_join(n), fail(F, n->at, "join puts texts together: write [$\"{x}\" for x in xs].join(\",\")");
      if (in[i] == 'e') continue;
      if (in[i] == 'f') number(n->kids[i]); else only(n->kids[i], w);
    }
    return sign_type(*s, s[1] == '?');
  }
  if (b == B_KEPT) { /* the patterns that this task has read */
    Type *m = new_type(T_MAP);
    m->key = &t_text;
    m->of = &find_def(&library_file, n->at, "inner.Engine", D_STRUCT, D_STRUCT)->type;
    return m;
  }
  for (int i = 0; i < n->n; i++) if (real(n->kids[i]->t)->k == T_MAYBE && !(i && (b == B_CLONE || ((b == B_PUSH || b == B_INSERT || b == B_PUT) && i == n->n - 1)))) used(&n->kids[i]);
  Type *t = core(n->kids[0]->t);
  if (!strncmp(name, "list.", 5) && t->k != T_LIST) fail(F, n->kids[0]->at, "%s needs a list but this is %s", name, tname(t));
  if (!strncmp(name, "string.", 7) && t->k != T_TEXT) fail(F, n->kids[0]->at, "%s needs a string but this is %s", name, tname(t));
  if (!strncmp(name, "map.", 4) && t->k != T_MAP) fail(F, n->kids[0]->at, "%s needs a Map but this is %s", name, tname(t));
  if (!strncmp(name, "set.", 4) && t->k != T_SET) fail(F, n->kids[0]->at, "%s needs a Set but this is %s", name, tname(t));
  Node *k1 = n->n > 1 ? n->kids[1] : 0, *k2 = n->n > 2 ? n->kids[2] : 0;
  if (b >= B_POINTER && b != B_SIZE && !in_raw) fail(F, n->at, "%s belongs in raw{...}", b == B_POINTER ? name : fmt("x.%s", n->s));
  if (b > B_LOAD && b != B_OFFSET && b != B_STRING && !t->of) fail(F, n->at, "this Ptr does not say what it points to: write Ptr<...> where it is declared");
  switch (b) {
  case B_POINTER: {
    Type *p = new_type(T_PTR);
    if (t->k == T_FN && t->def) {
      Def *d = t->def;
      if (d->outer) fail(F, n->at, "%s belongs to %s: C can only call a function of its own file", d->name, d->outer->name);
      for (int i = 0; i < d->nfields; i++) for_c(d->f, d->fields[i].at, d->fields[i].te, parameter(d, 0, i));
      if (d->ret && !eq(d->ret->s ? d->ret->s : "", "void")) for_c(d->f, d->at, d->ret, type_in(d->f, 0, 0, d->ret));
      return p;
    }
    if (c_struct(t)) { p->of = t; return p; }
    if (t->k == T_LIST && real(t->of)->k == T_MAYBE) fail(F, n->at, "C has no null in numbers: make a list without it");
    if (t->k != T_LIST || !(c_type(t->of) || real(t->of)->k == T_OPEN)) fail(F, n->at, "foreign.pointer takes a list of numbers, a struct from foreign.CStruct or the name of a function, not %s%s", tname(t), t->k == T_TEXT ? ": write foreign.pointer(foreign.c_string(s)), or wide_string(s)" : "");
    p->of = t->of;
    return p;
  }
  case B_SIZE: if (!c_struct(t)) fail(F, n->at, "foreign.size takes a struct from foreign.CStruct, not %s", tname(t)); return &t_int;
  case B_LOAD: if (!t->of) fail(F, n->at, "this Ptr does not say what it points to: write Ptr<...> where it is declared"); return wide(t->of);
  case B_STORE: if (real(k1->t)->k == T_NULL && real(t->of)->k != T_PTR) fail(F, k1->at, "null cannot stand there"); fits(k1, t->of, "what this points to"); return &t_none;
  case B_OFFSET: only(k1, &t_int); return n->kids[0]->t;
  case B_COPY: only(k1, &t_int); if (!c_type(t->of)) fail(F, n->at, "list(n) is for numbers: use p.offset(i).load()"); return list_of(t->of);
  case B_STRING:
    if (!t->of || real(t->of)->k != T_INT || (real(t->of)->w != -8 && real(t->of)->w != -16)) fail(F, n->at, "text() is for Ptr<u8> and Ptr<u16> but this is %s", tname(t));
    return maybe(&t_text);
  case B_LENGTH: return &t_int;
  case B_TEXT:
    if (core(t->of)->k == T_CHAR) return &t_text;
    if (real(t->of)->k == T_INT && real(t->of)->w == -8) return maybe(&t_text);
    if (real(t->of)->k == T_INT && n->kids[0]->k == N_NAME) mend_bytes(n->kids[0]->at, n->kids[0]->s);
    fail(F, n->at, "text() is for char[] and u8[] but this is %s", tname(t));
  case B_PUSH: case B_INSERT: {
    Node *v = b == B_PUSH ? k1 : k2;
    if (b == B_INSERT) only(k1, &t_int);
    keep_in(v, t, "this list");
    return &t_none;
  }
  case B_POP: return is_filled(n->kids[0]) ? wide(t->of) : maybe(wide(t->of));
  case B_REMOVE: only(k1, &t_int); return wide(t->of);
  case B_REVERSE: return &t_none;
  case B_SORT: case B_ORDER: needs_order(n, t->of, t->of); return b == B_SORT ? &t_none : list_of(&t_int);
  case B_ARRANGE: return &t_none;
  case B_SUM: if (core(t->of)->k == T_OPEN) not_known(core(t->of), n->kids[0]->at); if (!numeric(core(t->of))) fail(F, n->kids[0]->at, "list.sum needs numbers but this is %s", tname(t)); return wide(core(t->of));
  case B_GET: case B_TAKE: case B_HAS: case B_ADD: case B_PUT: {
    Type *key = t->k == T_MAP ? t->key : t->of;
    if (real(k1->t)->k == T_NULL) fail(F, k1->at, "null cannot be a key");
    fits(k1, key, t->k == T_MAP ? "the key" : "this Set");
    if (b == B_PUT) {
      keep_in(k2, t, "this Map");
    }
    return b == B_HAS || t->k == T_SET ? &t_bool : b == B_PUT ? &t_none : maybe(wide(t->of));
  }
  case B_JOIN:
    if (k1) number(k1);
    if (real(t->of)->k == T_NONE) return k1 ? maybe(&t_bool) : &t_none;
    return k1 || can_be_stopped(t->of) ? maybe(wide(t->of)) : wide(t->of);
  case B_STOP:
    stops = true;
    if (real(t->of)->k != T_NONE && !is_ref(t->of) && !can_be_stopped(t->of)) { Type *of = core(t->of); ADD(stopped, nstopped, of); dirty = true; }
    return &t_none;
  case B_SEND:
    if (real(k1->t)->k == T_NULL) fail(F, k1->at, "null cannot be sent: receive() gives null when the Channel is closed and empty");
    fits(k1, t->of, "this Channel");
    return &t_none;
  case B_RECEIVE: if (k1) number(k1); return maybe(wide(t->of));
  case B_CLOSE: return &t_none;
  case B_CLONE:
    if (n->n > 1 && t->k != T_STRUCT) fail(F, n->at, "%s has no fields", tname(t));
    for (int i = 1; i < n->n; i++) {
      Field *f = n->names[i] ? field_of(t->def, n->names[i]) : 0;
      if (!f) fail(F, n->kids[i]->at, n->names[i] ? "%s has no field %s%s" : "x.clone() or x.clone(field:value)", tname(t), n->names[i], names_of(t->def, false));
      for (int j = 1; j < i; j++) if (eq(n->names[j], n->names[i])) fail(F, n->kids[i]->at, "%s is given twice", n->names[i]);
      if (listening) mention_field(F, first_at(n->kids[i], n->kids[i]->at), f, true);
      if (keep(n->kids[i], &f->t, f->name)) dirty = true;
      if (t->def->nkept && !is_this(n->kids[0])) field_in_all(n, t->def, f);
    }
    return n->kids[0]->t;
  case B_JSON: {
    Def **seen = 0;
    int count = 0;
    has_json(t, n, false, &seen, &count, t->k == T_FN ? "this" : tname(t));
    return &t_text;
  }
  case B_HASH: if (t->k == T_FN) fail(F, n->at, "a function has no hash"); return &t_u64;
  case B_COMPARE:
    if (!(numeric(t) && numeric(k1->t)) && !same(n->kids[0]->t, k1->t) && !adapts(core(k1->t), t) && !adapts(t, core(k1->t))) fail(F, n->at, "cannot compare %s with %s", tname(t), tname(k1->t));
    needs_order(n, t, k1->t);
    return order_type(n);
  case B_ABS: number(n->kids[0]); return t;
  case B_POWER: number(n->kids[0]); number(k1); return core(k1->t)->k == T_FLOAT ? &t_float : t;
  case B_MIN: case B_MAX: number(n->kids[0]); number(k1); return t->k == T_FLOAT || core(k1->t)->k == T_FLOAT ? &t_float : huge(core(k1->t)) ? &t_i128 : t;
  case B_CLAMP: {
    bool real_ = false, huge_ = false;
    for (int i = 0; i < 3; i++) { number(n->kids[i]); real_ |= core(n->kids[i]->t)->k == T_FLOAT; huge_ |= huge(core(n->kids[i]->t)); }
    return real_ ? &t_float : huge_ ? &t_i128 : t;
  }
  default:
    if (b == B_BITS2 && !F->lib && core(n->kids[0]->t)->k == T_BOOL && core(k1->t)->k == T_BOOL) mend_truth_bits(n, calls(k1)), fail(F, n->at, "bits are of an int, and this is bool: a&&b a||b a!=b");
    for (int i = 0; i < n->n; i++) only(n->kids[i], &t_int);
    if (eq(library[n->v - 1].name, "bits.shift_right_signed") && core(n->kids[0]->t)->w == -64) mend_call(n, false, "bits.shift_right(a,n)"), fail(F, n->at, "a u64 has no sign: bits.shift_right(a,n)");
    if (n->n == 2 && huge(core(k1->t)) && !strstr(library[n->v - 1].name, "shift")) return &t_i128;
    return t;
  }
}

/* ---------- a function for each type: made when first needed ---------- */
typedef enum { H_NAME, H_EQUAL, H_HASH, H_CLONE, H_ORDER, H_SORT, H_RANK, H_FIND, H_PUT, H_SUM, H_SHOW, H_JOIN, H_SEND, H_RECEIVE, H_JSON, H_READ, H_CASE, H_FROM, H_LIFT, H_OWN, H_STAY, H_OPEN, H_PACK, H_BOX, H_ONLY } HKind; /* H_ONLY + one: for just this struct, not its copies */
typedef struct { HKind k; Type *t; } Helper;
static Helper *made;
static int nmade;
static bool is_cell(Type *t);
static Buf protos, helpers;
static char *ctype(Type *t);
static char *stype(Type *t);
static char *struct_name(Def *d);
static bool boxed(Type *t);
static char *is_null(char *v, Type *t);
static int place_of(Type ***all, int *n, Type *t);
static Type **results, **maps;
static int nresults, nmaps;
static Inst *registered(Inst *in);
static Inst *by_itself(Inst *in);
static char *helper(HKind k, Type *t, Inst *order);
static char *convert(char *v, Type *from, Type *to, Node *n);
static char *empty(Type *t);

/* where an object can be one of several structs, it says which one it is with a number */
static Type **family;
static int nfamily;
static int walked(Type *t) { t = core(t); return t->k == T_STRUCT && t->def->family ? place_of(&family, &nfamily, t) + 1 : 0; }

static bool told(Inst *in) { /* functions that get the place of the call: a mistake in the values is a mistake of the caller */
  Def *d = in->d;
  if (d->f->lib || d->where || in->chooses) return true;
  for (int i = 0; i < d->nfields; i++) if (d->fields[i].where) return true;
  return false;
}
static unsigned mortal_kinds; /* the same for lists, Maps and what else is no Def: a bit for each kind */
static void ends_type(Type *t) { /* destroy(x), and x is a t */
  t = core(t);
  Def **all = 0;
  int n = 0;
  if (t->k == T_STRUCT) all_kept(t->def, &all, &n);
  else if (t->k == T_ENUM) ADD(all, n, t->def);
  else if (!(mortal_kinds >> t->k & 1)) { mortal_kinds |= 1u << t->k; dirty = true; }
  for (int i = 0; i < n; i++) if (!all[i]->mortal) all[i]->mortal = dirty = true;
}
static bool mortal(Type *t) { /* only such objects have to be looked at before they are used */
  t = core(t);
  if (t->k == T_ENUM) return t->def->mortal;
  if (t->k != T_STRUCT) return mortal_kinds >> t->k & 1;
  Def **all = 0;
  int n = 0;
  all_kept(t->def, &all, &n);
  for (int i = 0; i < n; i++) if (all[i]->mortal) return true;
  return false;
}
/* enum Value{Int(int n),Bool(bool b),Nothing,List(Value[] all)}: values like Value.Int(3) and Value.Nothing are no objects. they stand in the reference itself, see WORD in the runtime */
static bool anywhere_ends;
static bool words; /* the program has such an enum */
static bool in_a_word(Type *t) { /* a number that can stand there */
  t = real(t);
  return (t->k == T_INT && t->w != 128) || t->k == T_FLOAT || t->k == T_BOOL || t->k == T_CHAR || (t->k == T_ENUM && !t->def->data);
}
static int word_bits(Type *t) { /* how many bits stand before the number. 0: every value is an object */
  t = core(t);
  if (t->k != T_ENUM || !t->def->data || t->def->flat || t->def->f->lib || anywhere_ends || t->def->nfields > 32) return 0;
  bool any = false;
  for (int i = 0; i < t->def->nfields; i++) { Field *f = &t->def->fields[i]; any |= f->nsub == 1 && in_a_word(f->sub[0].t); }
  if (!any) return 0;
  int b = 1;
  while (1 << (b - 1) < t->def->nfields) b++;
  words = true;
  return b;
}
static bool word_case(Field *c) { return !c->nsub || (c->nsub == 1 && in_a_word(c->sub[0].t)); }
static bool always_fits(Type *t) { t = real(t); return t->k == T_BOOL || t->k == T_CHAR || (t->k == T_INT && t->w && abs(t->w) < 64) || (t->k == T_FLOAT && t->w == 32); }
static char *word_of(Type *t, int k, char *v, char *to) { /* C: the value of case k with v in it. to: where it goes if it gets an object */
  t = core(t);
  int b = word_bits(t);
  Field *c = &t->def->fields[k];
  char *name = struct_name(t->def);
  if (!c->nsub) return fmt("((%s *)WORD(0, %d, %d))", name, k, b);
  Type *of = real(c->sub[0].t);
  if (of->k == T_FLOAT && of->w) return fmt("((%s *)WORD(rt_float_bits((float)%s), %d, %d))", name, v, k, b);
  if (of->k == T_FLOAT) return fmt("((%s *)rt_word_float(%s, %s, %d, %d, sizeof(%s)))", name, to, v, k, b, name);
  if (always_fits(of)) return fmt("((%s *)WORD((i64)(%s)%s, %d, %d))", name, stype(of), v, k, b);
  return fmt("(WORD_%sFITS(%s, %d) ? (%s *)WORD(%s, %d, %d) : (%s *)rt_large_word(%s, (u64)%s, %d, sizeof(%s)))", of->w == -64 ? "U" : "", v, b, name, v, k, b, name, to, v, k, name);
}
static char *from_word(Type *t, int k, char *v) { /* C: the number in the word v, which is of case k */
  t = core(t);
  int b = word_bits(t);
  Type *of = real(t->def->fields[k].sub[0].t);
  if (of->k == T_FLOAT) return fmt("rt_float%s_word(%s, %d)", of->w ? "32" : "", v, b);
  if (of->k == T_BOOL || of->k == T_CHAR || (of->k == T_INT && of->w < 0)) return fmt("((%s)WORD_UINT(%s, %d))", ctype(of), v, b);
  return fmt("WORD_INT(%s, %d)", v, b);
}
static char *load_in(char *place, Type *t) { return is_ref(t) ? fmt(mortal(t) ? "rt_load(%s)" : "rt_get(%s)", place) : place; }
static char *equal(Type *t, char *a, char *b, char *at) { /* a C expression: are two values of type t the same? */
  t = real(t);
  if (t->k == T_MAYBE) {
    Type *c = core(t);
    if (c->k == T_TEXT) return fmt("rt_same(%s, %s)", a, b);
    if (!boxed(t)) return fmt("%s == %s", a, b);
    return fmt("%s.some == %s.some && (!%s.some || %s)", a, b, a, equal(c, fmt("%s.v", a), fmt("%s.v", b), at));
  }
  if (t->k == T_TEXT) return fmt("rt_eq(%s, %s)", a, b);
  if (is_ref(t) || in_place(t)) return fmt("%s(%s, %s, %s)", helper(H_EQUAL, t, 0), a, b, at);
  return fmt("%s == %s", a, b);
}
static char *hashed(Type *t, char *v, char *at) {
  t = real(t);
  if (t->k == T_MAYBE) {
    Type *c = core(t);
    if (c->k == T_TEXT) return fmt("rt_hash_text(%s)", v);
    return boxed(t) ? fmt("(%s.some ? %s : 7)", v, hashed(c, fmt("%s.v", v), at)) : fmt("rt_mix((u64)%s)", v);
  }
  if (t->k == T_TEXT) return fmt("rt_hash_text(%s)", v);
  if (t->k == T_FLOAT) return fmt("rt_hash_float(%s)", v);
  if (is_ref(t) || in_place(t)) return fmt("%s(%s, %s)", helper(H_HASH, t, 0), v, at);
  return fmt(huge(t) ? "rt_hash_big(%s)" : "rt_mix((u64)%s)", v);
}
static char *ordered(Type *t, char *a, char *b, Inst *order, char *at) { /* a C expression: 0 less, 1 equal, 2 greater */
  t = core(t);
  if (order) return fmt("f%d_compare(%s%s, %s)", order->id, told(order) ? fmt("%s, ", at) : "", a, b);
  if (t->k == T_TEXT) return fmt("(i64)(rt_cmp(%s, %s) + 1)", a, b);
  return fmt("(i64)(%s < %s ? 0 : %s > %s ? 2 : 1)", a, b, a, b);
}
typedef struct { char *name; Type *t; } Part; /* a field in C */
static Part *parts_of(Field *f, int n, char *prefix, int *count) {
  Part *p = 0;
  for (int i = 0; i < n; i++) { Part x = {fmt("%sf_%s", prefix, f[i].name), f[i].t}; ADD(p, *count, x); }
  return p;
}
static void each_part(Buf *b, Type *t, void (*one)(Buf *, Part, int), char *otherwise) { /* struct, or the case an enum is in, or Ok and Err */
  if (t->k == T_STRUCT) {
    int n = 0;
    Part *p = parts_of(t->def->fields, t->def->nfields, "", &n);
    for (int i = 0; i < n; i++) one(b, p[i], i);
  } else if (t->k == T_ENUM) {
    put(b, "  switch (a->tag) {\n");
    for (int c = 0; c < t->def->nfields; c++) if (t->def->fields[c].nsub) {
      int n = 0;
      Part *p = parts_of(t->def->fields[c].sub, t->def->fields[c].nsub, fmt("u.c%d.", c), &n);
      put(b, fmt("  case %d:\n", c));
      for (int i = 0; i < n; i++) one(b, p[i], -1);
      put(b, "    break;\n");
    }
    put(b, "  }\n");
  } else {
    put(b, "  if (a->ok) {\n");
    one(b, (Part){"v", t->of}, -1);
    put(b, "  } else {\n");
    one(b, (Part){"e", t->key}, -1);
    put(b, "  }\n");
  }
  (void)otherwise;
}
static void one_equal(Buf *b, Part p, int i) {
  (void)i;
  if (is_ref(p.t)) put(b, fmt("  if (!(%s)) return 0;\n", equal(p.t, load_in(fmt("a->%s", p.name), p.t), load_in(fmt("b->%s", p.name), p.t), "at")));
  else put(b, fmt("  if (!(%s)) return 0;\n", equal(p.t, fmt("a->%s", p.name), fmt("b->%s", p.name), "at")));
}
static void one_hash(Buf *b, Part p, int i) { (void)i; put(b, fmt("  h = rt_mix(h ^ %s);\n", hashed(p.t, load_in(fmt("a->%s", p.name), p.t), "at"))); }
static void one_lift(Buf *b, Part p, int i) { (void)i; if (is_ref(p.t)) put(b, fmt("  rt_rises(a->%s, %s);\n", p.name, helper(H_LIFT, p.t, 0))); }
static void one_own(Buf *b, Part p, int i) {
  (void)i;
  if (is_ref(p.t)) put(b, fmt("  o->%s = rt_store(o, rt_load(a->%s), %s);\n", p.name, p.name, helper(H_LIFT, p.t, 0)));
  else if (core(p.t)->k == T_TEXT) put(b, fmt("  o->%s = rt_store_text(o, a->%s);\n", p.name, p.name));
}
static void one_clone(Buf *b, Part p, int i) {
  char *skip = i >= 0 && i < 64 ? fmt("if (!(skip >> %d & 1)) ", i) : "";
  if (is_ref(p.t)) put(b, fmt("  %so->%s = rt_clone_%s(c, a, o, a->%s, (rt_cloner *)%s);\n", skip, p.name, eq(p.name, "v") || eq(p.name, "e") ? "held" : "ref", p.name, helper(H_CLONE, p.t, 0)));
  else if (core(p.t)->k == T_TEXT) put(b, fmt("  %so->%s = rt_store_text(o, a->%s);\n", skip, p.name, p.name));
  else put(b, fmt("  o->%s = a->%s;\n", p.name, p.name));
}
/* can an object of this type refer to another one of it, over any number of others? then two of them can go around in circles */
static bool reaches(Type *t, Def *d, Def ***seen, int *n) {
  t = core(t);
  if ((t->of && reaches(t->of, d, seen, n)) || (t->key && reaches(t->key, d, seen, n))) return true;
  if (t->k != T_STRUCT && t->k != T_ENUM) return false;
  if (*n && t->def == d) return true;
  for (int i = 0; i < *n; i++) if ((*seen)[i] == t->def) return false;
  ADD(*seen, *n, t->def);
  for (int i = 0; i < t->def->nkept; i++) if (reaches(&t->def->kept[i]->type, d, seen, n)) return true;
  for (int i = 0; i < t->def->nfields; i++) {
    Field *f = &t->def->fields[i];
    if (t->k == T_STRUCT && reaches(f->t, d, seen, n)) return true;
    for (int j = 0; j < f->nsub; j++) if (reaches(f->sub[j].t, d, seen, n)) return true;
  }
  return false;
}
static bool circular(Type *t) {
  Def **seen = 0;
  int n = 0;
  t = core(t);
  return is_ref(t) && ((t->k != T_STRUCT && t->k != T_ENUM) || reaches(t, t->def, &seen, &n));
}
static char *choose(char *o, Def *d, char *(*one)(Def *, void *), void *with) { /* C: what one gives for the struct that the object o really is */
  Def **all = 0;
  int n = 0;
  all_kept(d, &all, &n);
  char *s = n ? one(all[0], with) : "0";
  for (int i = 1; i < n; i++) s = fmt("((rt_obj *)%s)->type == W%d ? %s : %s", o, walked(&all[i]->type), one(all[i], with), s);
  return s;
}
static char *equal_one(Def *d, void *with) { (void)with; return fmt("%s((%s *)a, (%s *)b, at)", helper((HKind)(H_ONLY + H_EQUAL), &d->type, 0), struct_name(d), struct_name(d)); }
static char *hash_one(Def *d, void *with) { (void)with; return fmt("%s((%s *)a, at)", helper((HKind)(H_ONLY + H_HASH), &d->type, 0), struct_name(d)); }
static char *stay_one(Def *d, void *with) { (void)with; return fmt("%s(to, v)", helper((HKind)(H_ONLY + H_STAY), &d->type, 0)); }
static bool parts_known(Type *t);
static Field *first_field(Def *d, const char *name);
static char *stays(Type *t, int leaks) { /* C: the function that saves what may be known elsewhere when a value of this type ends early. leaks: what is known of the place it was in */
  Type *x = core(t);
  if (leaks & 2) return "rt_all_stay";
  if (!parts_known(t)) return "0";
  if (x->k == T_RESULT || (x->k == T_MAP && is_ref(x->key)) || x->k == T_SET) return "rt_all_stay";
  return helper(H_STAY, x, 0);
}
static void put_stay(Buf *b, char *place, Type *t, int leaks) { /* what x is when it stands there */
  if (!is_ref(t)) return;
  char *f = leaks & 5 ? 0 : stays(t, leaks);
  put(b, fmt("    if (r == a->%s) { %scontinue; }\n", place, !f ? "rt_put(to, x); " : eq(f, "0") ? "" : fmt("%s(to, x); ", f)));
}
static char *lift_one(Def *d, void *with) { (void)with; return fmt("%s(v)", helper((HKind)(H_ONLY + H_LIFT), &d->type, 0)); }
static char *clone_one(Def *d, void *with) { (void)with; return fmt("(void *)%s(to, (%s *)a, c, skip)", helper((HKind)(H_ONLY + H_CLONE), &d->type, 0), struct_name(d)); }
/* copies for another task, and of what came from one */
static char *packed(Type *t, char *v) { return core(t)->k == T_TEXT ? fmt("rt_text_along(%s)", v) : is_ref(t) ? fmt("rt_along(&p.c, %s, (rt_cloner *)%s)", v, helper(H_CLONE, t, 0)) : v; }
static char *unpacked(Type *t, char *v) { return core(t)->k == T_TEXT ? fmt("rt_text_here(%s)", v) : is_ref(t) ? fmt("rt_bring(to, %s, (rt_cloner *)%s)", v, helper(H_CLONE, t, 0)) : v; }
static char *put_word(char *s) { return fmt("sb_put(\"%s\", %d)", s, (int)strlen(s)); }
static char *show(Type *t, char *v) { /* C: writes a value as it would stand in a program */
  bool number_ = boxed(t);
  if (number_) return fmt("(%s.some ? %s : %s)", v, show(core(t), fmt("%s.v", v)), put_word("null"));
  t = core(bare(core(t)));
  switch (t->k) {
  case T_INT: return fmt("sb_%s(%s, 0, 0)", huge(t) ? "big" : t->w == -64 ? "uint" : "int", v);
  case T_FLOAT: return fmt("sb_float(%s)", v);
  case T_BOOL: return fmt("sb_bool(%s)", v);
  case T_CHAR: return fmt("sb_quoted_char(%s)", v);
  case T_TEXT: return fmt("sb_quoted(%s)", v);
  case T_NULL: return put_word("null");
  case T_FN: return put_word("a function");
  case T_PTR: return put_word("a Ptr");
  case T_TASK: return put_word("a Task");
  case T_CHANNEL: return put_word("a Channel");
  case T_OPEN: case T_NONE: return put_word("");
  default: return is_ref(t) || in_place(t) ? fmt("%s(%s)", helper(H_SHOW, t, 0), v) : fmt("%s(%s)", helper(H_NAME, t, 0), v);
  }
}
static char *show_one(Def *d, void *with) { (void)with; return fmt("%s((%s *)a)", helper((HKind)(H_ONLY + H_SHOW), &d->type, 0), struct_name(d)); }
static void show_parts(Buf *b, Field *f, int n, char *prefix) { /* the values of a case (with a prefix) stand without names */
  for (int i = 0; i < n; i++) put(b, fmt("  %s;\n  %s;\n", *prefix ? i ? "sb_c(',')" : "" : put_word(fmt("%s%s:", i ? "," : "", f[i].name)), show(f[i].t, load_in(fmt("a->%sf_%s", prefix, f[i].name), f[i].t))));
}
static char *put_raw(char *s) { /* put_word for a text with " in it */
  Buf b = {0};
  for (char *c = s; *c; c++) put(&b, *c == '"' ? "\\\"" : (char[]){*c, 0});
  return fmt("sb_put(\"%s\", %d)", b.p, (int)strlen(s));
}
static char *jsoned(Type *t, char *v) { /* C: writes a value as JSON */
  if (boxed(t)) return fmt("(%s.some ? %s : %s)", v, jsoned(core(t), fmt("%s.v", v)), put_word("null"));
  t = core(bare(core(t)));
  switch (t->k) {
  case T_INT: return fmt("sb_%s(%s, 0, 0)", huge(t) ? "big" : t->w == -64 ? "uint" : "int", v);
  case T_FLOAT: return fmt("sb_json_float(%s)", v);
  case T_BOOL: return fmt("sb_bool(%s)", v);
  case T_CHAR: return fmt("sb_json_char(%s)", v);
  case T_TEXT: return fmt("sb_json_text(%s)", v);
  default: return is_ref(t) || in_place(t) ? fmt("%s(%s, at)", helper(H_JSON, t, 0), v) : fmt("(sb_c('\"'), %s(%s), sb_c('\"'))", helper(H_NAME, t, 0), v);
  }
}
static char *json_one(Def *d, void *with) { (void)with; return fmt("%s((%s *)a, at)", helper((HKind)(H_ONLY + H_JSON), &d->type, 0), struct_name(d)); }
static void json_parts(Buf *b, Field *f, int n, char *prefix) {
  for (int i = 0; i < n; i++) put(b, fmt("  %s;\n  %s;\n", put_raw(fmt("%s\"%s\":", i ? "," : "", f[i].name)), jsoned(f[i].t, load_in(fmt("a->%sf_%s", prefix, f[i].name), f[i].t))));
}
static void write_json(Buf *b, Type *t, int m, Type *key, char *E) { /* the function for a list, Map, Set, struct or enum that is not null */
  if (is_date(t)) {
    Inst *in = by_itself(date_json(t, 0, false));
    put(b, fmt("  char *top = rt_top;\n  str s = f%d_%s(at, a);\n  sb_json_moved(top, s);\n", in->id, in->d->name));
    return;
  }
  if (!is_json(t)) put(b, "  rt_json_nested(at);\n");
  if (is_json(t)) { /* any JSON: just what is in it */
    put(b, "  switch (a->tag) {\n");
    for (int i = 0; i < t->def->nfields; i++) { Field *f = t->def->fields[i].sub; put(b, fmt("  case %d: %s; break;\n", i, jsoned(f->t, load_in(fmt("a->u.c%d.f_%s", i, f->name), f->t)))); }
    put(b, "  }\n");
    return;
  }
  if (t->k == T_LIST) put(b, fmt("  sb_c('[');\n  for (i64 i = 0; i < (i64)a->n; i++) {\n    if (i) sb_c(',');\n    %s;\n  }\n  sb_c(']');\n", jsoned(t->of, load_in(fmt("((%s *)a->p)[i]", E), t->of))));
  else if (t->k == T_MAP || t->k == T_SET) {
    bool map = t->k == T_MAP, quoted = core(bare(core(key)))->k == T_INT || core(bare(core(key)))->k == T_BOOL;
    put(b, fmt("  int more = 0;\n  sb_c('%c');\n  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (!x->h) continue;\n    if (more++) sb_c(',');\n", map ? '{' : '[', m, m));
    char *k = jsoned(key, load_in("x->k", key));
    put(b, map && quoted ? fmt("    sb_c('\"');\n    %s;\n    sb_c('\"');\n", k) : fmt("    %s;\n", k));
    if (map) put(b, fmt("    sb_c(':');\n    %s;\n", jsoned(t->of, load_in("x->v", t->of))));
    put(b, fmt("  }\n  sb_c('%c');\n", map ? '}' : ']'));
  } else if (t->k == T_STRUCT) {
    put(b, "  sb_c('{');\n");
    json_parts(b, t->def->fields, t->def->nfields, "");
    put(b, "  sb_c('}');\n");
  } else { /* "Point", or {"Circle":{"radius":5}} */
    put(b, "  switch (a->tag) {\n");
    for (int i = 0; i < t->def->nfields; i++) {
      Field *f = &t->def->fields[i];
      put(b, fmt("  case %d:\n  %s;\n", i, put_raw(fmt(f->nsub ? "{\"%s\":{" : "\"%s\"", f->name))));
      json_parts(b, f->sub, f->nsub, fmt("u.c%d.", i));
      put(b, f->nsub ? "  sb_put(\"}}\", 2);\n  break;\n" : "  break;\n");
    }
    put(b, "  }\n");
  }
  put(b, "  rt_json_deep--;\n");
}
static char *cases_of(Def *d) { /* Idle, Run or Walk */
  Buf b = {0};
  for (int i = 0; i < d->nfields; i++) put(&b, fmt("%s%s", !i ? "" : i == d->nfields - 1 ? " or " : ", ", d->fields[i].name));
  return b.p;
}
static char *convert(char *v, Type *from, Type *to, Node *n);
static void read_checked(Buf *b, Type *t, char *v) { /* the conditions of struct Health from int where it>=0{} */
  Def **all = 0;
  int count = 0;
  for (Type *l = core(t); limited(l); l = real(l)->def->base) ADD(all, count, real(l)->def);
  while (count--) {
    Type **pt = need(sizeof *pt);
    *pt = bare(core(t));
    Inst *in = by_itself(instance(all[count]->limit, pt, 0, false));
    put(b, fmt("    rt_refused = 0;\n    f%d_%s(rt_asks, %s);\n    if (rt_refused) { j->p = was; { rt_json_fail(j, was, \"a value that fits %s\"); return 0; } }\n", in->id, in->d->name, v, in->d->name));
  }
}
static void read_value(Buf *b, Type *t, char *to, char *owner, bool nulls) { /* the next value of the JSON goes to a place of owner. null is what stands there already */
  Type *c = core(bare(core(t)));
  put(b, nulls || is_json(c) ? "  if (!rt_json_null(j)) {\n" : "  {\n");
  if (is_ref(c)) {
    put(b, fmt("    rt_obj *x = (rt_obj *)%s(j, %s);\n    if (!x) return 0;\n    %s = REF(x);\n  }\n", helper(H_READ, c, 0), owner, to));
    return;
  }
  if (in_place(c)) { put(b, fmt("    %s x;\n    if (!%s(j, &x)) return 0;\n    %s = %s;\n  }\n", ctype(c), helper(H_READ, c, 0), to, convert("x", c, boxed(t) ? maybe(c) : c, 0))); return; }
  put(b, fmt("    %s x;\n    rt_json_space(j);\n    const char *was = j->p;\n", ctype(wide(c))));
  if (c->k == T_TEXT) put(b, "    char *mark = rt_top;\n    if (!rt_json_string(j, &x, \"a text\")) return 0;\n");
  else if (c->k == T_CHAR) put(b, "    if (!rt_json_one_char(j, &x)) return 0;\n");
  else if (c->k == T_BOOL) put(b, "    if (!rt_json_bool(j, &x)) return 0;\n");
  else if (c->k == T_FLOAT) put(b, "    if (!rt_json_float(j, &x)) return 0;\n");
  else if (c->k == T_ENUM) put(b, fmt("    if (!%s(j, &x)) return 0;\n", helper(H_CASE, c, 0)));
  else if (c->w == -64) put(b, "    if (!rt_json_uint(j, &x)) return 0;\n");
  else if (huge(c)) put(b, "    if (!rt_json_big(j, &x)) return 0;\n");
  else {
    int bits = c->w ? abs(c->w) : 64;
    long long most = c->w < 0 ? (1ll << bits) - 1 : (long long)((1ull << (bits - 1)) - 1), least = c->w < 0 ? 0 : -most - 1;
    put(b, fmt("    if (!rt_json_int(j, &x, %s, %lldll)) return 0;\n", least == INT64_MIN ? "-0x7FFFFFFFFFFFFFFFll - 1" : fmt("%lldll", least), most));
  }
  read_checked(b, t, "x");
  if (c->k == T_TEXT) put(b, fmt("    %s = rt_store_text(%s, x);\n    rt_top = mark;\n", to, owner));
  else put(b, fmt("    %s = %s;\n", to, convert("x", wide(c), boxed(t) ? maybe(c) : c, 0)));
  put(b, "  }\n");
}
static void read_parts(Buf *b, Field *f, int n, char *prefix) { /* an object: its names in any order, each at most once */
  put(b, "  rt_spot spot = {j->spot};\n");
  if (n) {
    put(b, "  static const str names[] = {");
    for (int i = 0; i < n; i++) put(b, fmt("%s{\"%s\", %d}", i ? ", " : "", f[i].name, (int)strlen(f[i].name)));
    put(b, fmt("};\n  _Bool seen[%d] = {0};\n", n));
  }
  put(b, "  int next = 0, more;\n  for (int first = 1; (more = rt_json_more(j, '}', first)) > 0; first = 0) {\n  char *top = rt_top;\n  str key;\n  if (!rt_json_key(j, &key)) return 0;\n  spot.name = key;\n  j->spot = &spot;\n");
  put(b, fmt("  int i = %s;\n  if (i < 0) { if (!rt_json_skip(j)) return 0; rt_top = top; j->spot = spot.up; continue; }\n", n ? fmt("rt_json_field(names, %d, key, next)", n) : "-1"));
  if (n) {
    put(b, "  if (seen[i]) { rt_json_say(j, j->p, \"this name stands here twice\"); return 0; }\n  seen[i] = 1;\n  next = i + 1;\n  switch (i) {\n");
    for (int i = 0; i < n; i++) { put(b, fmt("  case %d:\n", i)); read_value(b, f[i].t, fmt("o->%sf_%s", prefix, f[i].name), "(rt_obj *)o", true); put(b, "  break;\n"); }
    put(b, "  }\n");
  }
  put(b, "  rt_top = top;\n  j->spot = spot.up;\n  }\n  if (more) return 0;\n");
}
static void read_json(Buf *b, Type *t, int m, char *c, char *E) { /* the function that makes a list, Map, Set, struct or enum, as a child of in */
  char *made_word = t->k == T_ENUM && word_bits(t) ? fmt("%s(o)", helper(H_PACK, t, 0)) : "o";
  char *made_ = in_place(t) ? fmt("*o = (%s){0}", c) : fmt("%s o = rt_new(in, sizeof *o, W%d)", c, walked(t));
  if (is_date(t)) {
    Inst *in = by_itself(date_json(t, 0, true));
    put(b, fmt("  char *top = rt_top;\n  str s;\n  rt_json_space(j);\n  const char *was = j->p;\n  if (!rt_json_string(j, &s, \"a date\")) return 0;\n  %s o = rt_new(in, sizeof *o, W%d);\n  if (!f%d_%s(\"\", o, s)) { rt_json_fail(j, was, \"a date like 2026-12-31T23:59:59Z\"); return 0; }\n  rt_top = top;\n  return o;\n", c, walked(t), in->id, in->d->name));
  } else if (is_json(t)) {
    put(b, fmt("  %s o = rt_new(in, sizeof *o, W%d);\n  char c = rt_json_peek(j);\n  o->tag = c == '\"' ? 2 : c == '[' ? 3 : c == '{' ? 4 : c == 't' || c == 'f' ? 0 : 1;\n  if (o->tag == 1 && c != '-' && !(c >= '0' && c <= '9')) return (void *)(u64)rt_json_fail(j, j->p, \"a value\");\n  switch (o->tag) {\n", c, walked(t)));
    for (int i = 0; i < t->def->nfields; i++) { Field *f = t->def->fields[i].sub; put(b, fmt("  case %d:\n", i)); read_value(b, f->t, fmt("o->u.c%d.f_%s", i, f->name), "(rt_obj *)o", false); put(b, "  break;\n"); }
    put(b, "  }\n  return o;\n");
  } else if (t->k == T_LIST || t->k == T_SET || t->k == T_MAP) {
    bool map = t->k == T_MAP, list = t->k == T_LIST;
    Type *key = map ? t->key : t->of;
    put(b, fmt("  if (!rt_json_open(j, '%c', \"%s\")) return 0;\n  %s o = %s;\n  rt_spot spot = {j->spot};\n  int more;\n", map ? '{' : '[', map ? "{" : "[", c, list ? "rt_list_new(in)" : "rt_map_new(in)"));
    put(b, fmt("  for (int first = 1; (more = rt_json_more(j, '%c', first)) > 0; first = 0) {\n  char *top = rt_top;\n", map ? '}' : ']'));
    if (!map) put(b, "  j->spot = &spot;\n");
    if (list) {
      put(b, fmt("  %s e = %s;\n", E, is_ref(t->of) ? "0" : "{0}"));
      read_value(b, t->of, "e", "(rt_obj *)o", false);
      put(b, fmt("  RT_ADD(%s, o, e);\n  spot.i++;\n", E));
    } else if (!map) {
      Type *held = is_ref(key) ? key : wide(key);
      put(b, fmt("  %s e = %s;\n", is_ref(key) ? "ref" : ctype(held), is_ref(key) ? "0" : "{0}"));
      if (is_ref(key) || core(key)->k != T_TEXT) read_value(b, key, "e", "(rt_obj *)o", false);
      else { put(b, "  {\n    rt_json_space(j);\n    const char *was = j->p;\n    if (!rt_json_string(j, &e, \"a text\")) return 0;\n"); read_checked(b, key, "e"); put(b, "  }\n"); }
      if (is_ref(key)) put(b, fmt("  u64 live = o->live;\n  %s(o, rt_load(e), \"\");\n  if (o->live == live) rt_gone(rt_load(e));\n  spot.i++;\n", helper(H_PUT, t, 0)));
      else put(b, fmt("  %s(o, e, \"\");\n  spot.i++;\n", helper(H_PUT, t, 0)));
    } else {
      Type *k = core(bare(core(key)));
      put(b, "  str key;\n  rt_json_space(j);\n  const char *was = j->p;\n  if (!rt_json_key(j, &key)) return 0;\n  spot.name = key;\n  j->spot = &spot;\n");
      if (k->k == T_TEXT) put(b, "  str k = key;\n");
      else {
        put(b, fmt("  %s k;\n  rt_json part = {key.p, key.p + key.n, key.p, 0, 0, {0}};\n", ctype(wide(k))));
        if (k->k == T_CHAR) put(b, "  i64 at = 0;\n  k = key.n ? rt_next(key, &at) : 0;\n  if (!key.n || at != key.n) { rt_json_fail(j, was, \"a text of one character\"); return 0; }\n");
        else if (k->k == T_ENUM) put(b, fmt("  rt_json name = *j;\n  name.p = was;\n  if (!%s(&name, &k)) { j->bad = name.bad; return 0; }\n", helper(H_CASE, k, 0)));
        else {
          int bits = k->w && !huge(k) ? abs(k->w) : 64;
          long long most = k->w < 0 && k->w != -64 ? (1ll << bits) - 1 : (long long)((1ull << (bits - 1)) - 1), least = k->w < 0 ? 0 : -most - 1;
          char *call = k->k == T_BOOL ? "rt_json_bool(&part, &k)" : k->w == -64 ? "rt_json_uint(&part, &k)" : huge(k) ? "rt_json_big(&part, &k)" : fmt("rt_json_int(&part, &k, %s, %lldll)", least == INT64_MIN ? "-0x7FFFFFFFFFFFFFFFll - 1" : fmt("%lldll", least), most);
          put(b, fmt("  if (!%s || part.p != part.end) { rt_json_fail(j, was, \"%s\"); return 0; }\n", call, k->k == T_BOOL ? "\\\"true\\\" or \\\"false\\\"" : "a number in \\\" \\\""));
        }
      }
      read_checked(b, key, "k");
      put(b, fmt("  %s v = %s;\n", stype(t->of), is_ref(t->of) ? "0" : "{0}"));
      read_value(b, t->of, "v", "(rt_obj *)o", false);
      put(b, fmt("  u64 live = o->live;\n  struct M%d *e = %s(o, k, \"\");\n  if (o->live == live) { rt_json_say(j, was, \"this name stands here twice\"); return 0; }\n  e->v = v;\n", m, helper(H_PUT, t, 0)));
    }
    put(b, "  rt_top = top;\n  j->spot = spot.up;\n  }\n  if (more) return 0;\n  return o;\n");
  } else if (t->k == T_STRUCT) {
    put(b, fmt("  if (!rt_json_open(j, '{', \"%s in { }\")) return 0;\n  %s;\n", t->def->name, made_));
    read_parts(b, t->def->fields, t->def->nfields, "");
    put(b, "  return o;\n");
  } else {
    put(b, fmt("  %s;\n  rt_json_space(j);\n  const char *was = j->p;\n  str name;\n  int whole = rt_json_peek(j) == '\"', more;\n  if (!whole && !rt_json_open(j, '{', \"%s\")) return 0;\n  if (whole ? !rt_json_string(j, &name, \"\") : (more = rt_json_more(j, '}', 1)) <= 0 || !rt_json_key(j, &name)) { if (!j->bad.p) rt_json_fail(j, was, \"%s\"); return 0; }\n", made_, cases_of(t->def), cases_of(t->def)));
    for (int i = 0; i < t->def->nfields; i++) {
      Field *f = &t->def->fields[i];
      put(b, fmt("  if (rt_eq(name, (str){\"%s\", %d})) {\n  o->tag = %d;\n", f->name, (int)strlen(f->name), i));
      if (!f->nsub) put(b, fmt("  if (whole) return %s;\n  if (!rt_json_skip(j)) return 0;\n", made_word));
      else {
        put(b, fmt("  if (whole) { rt_json_fail(j, was, \"{\\\"%s\\\":{...}}\"); return 0; }\n  if (!rt_json_open(j, '{', \"%s in { }\")) return 0;\n  {\n", f->name, f->name));
        read_parts(b, f->sub, f->nsub, fmt("u.c%d.", i));
        put(b, "  }\n");
      }
      put(b, fmt("  return rt_json_more(j, '}', 0) ? j->bad.p ? 0 : (void *)(u64)rt_json_fail(j, j->p, \"}\") : %s;\n  }\n", made_word));
    }
    put(b, fmt("  return (void *)(u64)rt_json_fail(j, was, \"%s\");\n", cases_of(t->def)));
  }
}
static const char *const helpers_are[] = {"name", "equal", "hash", "clone", "order", "sort", "rank", "find", "put", "sum", "show", "join", "send", "receive", "json", "read", "case", "from", "lift", "own_value", "stay", "open", "pack", "box", [H_ONLY + H_LIFT] = "lift_only", [H_ONLY + H_STAY] = "stay_only", [H_ONLY + H_JSON] = "json_only", [H_ONLY + H_EQUAL] = "equal_only", [H_ONLY + H_HASH] = "hash_only", [H_ONLY + H_CLONE] = "clone_only", [H_ONLY + H_SHOW] = "show_only"};
static char *helper(HKind k, Type *t, Inst *order) {
  t = real(t);
  if (k == H_CLONE && (t->k == T_TASK || t->k == T_CHANNEL)) return "rt_handle_copy";
  if (k == H_LIFT && (t->k == T_TASK || t->k == T_CHANNEL)) return "0";
  if (k > H_ONLY && !t->def->nkept) k = (HKind)(k - H_ONLY);
  int id = 0;
  while (id < nmade && !(made[id].k == k && equal_type(made[id].t, t))) id++;
  char *name = fmt("%s_%d", helpers_are[k], id); /* with _: no variable has such a name */
  if (id < nmade) return name;
  Helper h = {k, t};
  ADD(made, nmade, h);
  Buf b = {0};
  char *c = ctype(t), *head = 0, *E = t->k == T_LIST ? stype(t->of) : 0;
  int m = t->k == T_MAP || t->k == T_SET ? place_of(&maps, &nmaps, t) : 0;
  Type *key = t->k == T_MAP ? t->key : t->of;
  bool mixed = t->k == T_STRUCT && t->def->nkept && k < H_ONLY, around = k < H_ONLY && (k == H_EQUAL || k == H_HASH) && (t->k == T_STRUCT || t->k == T_ENUM) && circular(t);
  if (k > H_ONLY) k = (HKind)(k - H_ONLY);
  bool flat = in_place(t); /* it comes as itself: a_ */
  if (flat && (k == H_SHOW || k == H_EQUAL || k == H_HASH || k == H_JSON)) put(&b, fmt("  %s *a = &a_%s;\n", c, k == H_EQUAL ? ", *b = &b_" : ""));
  char *_ = flat ? "_" : "", *open = "";
  if (word_bits(t)) {
    if (k == H_SHOW || k == H_JSON || k == H_HASH) open = fmt("  %s w_;\n  if (IS_WORD(a)) a = %s(&w_, a);\n", struct_name(t->def), helper(H_OPEN, t, 0));
    if (k == H_EQUAL) open = fmt("  %s w_;\n  if (IS_WORD(a)) { if (IS_WORD(b)) return 0; a = %s(&w_, a); }\n  if (IS_WORD(b)) b = %s(&w_, b);\n", struct_name(t->def), helper(H_OPEN, t, 0), helper(H_OPEN, t, 0));
  }
  switch (k) {
  case H_BOX: { /* a Result that stands beside its function, as an object: see direct_result */
    int r = place_of(&results, &nresults, t);
    head = fmt("static %s %s(rt_obj *to, struct V%d *r)", c, name, r);
    put(&b, fmt("  %s o = rt_new(to, sizeof *o, 0);\n  o->ok = r->ok;\n", c));
    for (int ok = 1; ok >= 0; ok--) { char *f = ok ? "v" : "e"; put(&b, fmt(core(ok ? t->of : t->key)->k == T_TEXT ? "  %so->%s = rt_store_text(o, r->%s);\n" : "  %so->%s = r->%s;\n", ok ? "if (r->ok) " : "else ", f, f)); }
    put(&b, "  return o;\n");
    break;
  }
  case H_OPEN: case H_PACK: /* a word as an object that nobody keeps, and an object that somebody filled as a word */
    head = k == H_OPEN ? fmt("static %s %s(%s o, void *w)", c, name, c) : fmt("static %s %s(%s o)", c, name, c);
    if (k == H_OPEN) put(&b, fmt("  o->tag = WORD_CASE(w, %d);\n", word_bits(t)));
    put(&b, "  switch (o->tag) {\n");
    for (int i = 0; i < t->def->nfields; i++) if (word_case(&t->def->fields[i])) {
      Field *f = &t->def->fields[i];
      if (k == H_OPEN) { if (f->nsub) put(&b, fmt("  case %d: o->u.c%d.f_%s = %s; break;\n", i, i, f->sub[0].name, from_word(t, i, "w"))); }
      else put(&b, fmt("  case %d: { %s w = %s; if (IS_WORD(w)) { rt_gone(o); return w; } rt_gone(w); break; }\n", i, c, word_of(t, i, f->nsub ? fmt("o->u.c%d.f_%s", i, f->sub[0].name) : 0, "rt_home(o)")));
    }
    put(&b, "  }\n  return o;\n");
    break;
  case H_NAME: /* the case an enum is in, as text */
    head = fmt("static void %s(i64 a)", name);
    put(&b, "  switch (a) {\n");
    for (int i = 0; i < t->def->nfields; i++) put(&b, fmt("  case %lldll: sb_put(\"%s\", %d); return;\n", (long long)t->def->fields[i].where->v, t->def->fields[i].name, (int)strlen(t->def->fields[i].name)));
    put(&b, "  }\n  sb_int(a, 0, 0);\n");
    break;
  case H_SHOW: { /* an object that can go around in circles is written out once */
    head = fmt("static void %s(%s a%s)", name, c, _);
    char *type = t->def ? t->def->name : "";
    put(&b, fmt("  if (!a) { %s; return; }\n%s", put_word("null"), open));
    if (mixed) { put(&b, fmt("  %s;\n", choose("a", t->def, show_one, 0))); break; }
    if (is_date(t)) { /* 2026-12-31T23:59:59Z */
      Buf whole = {0};
      for (int i = 0; i < t->def->nfields; i++) if (real(t->def->fields[i].t)->k == T_MAYBE) put(&whole, fmt("%s!(%s)", whole.n ? " && " : "", is_null(fmt("a->f_%s", t->def->fields[i].name), real(t->def->fields[i].t))));
      Inst *in = by_itself(date_json(t, 0, false));
      put(&b, fmt("  if (%s) {\n    char *top = rt_top;\n    str s = f%d_%s(\"\", a);\n    rt_copy(top, s.p, s.n);\n    rt_top = top + s.n;\n    return;\n  }\n", whole.n ? whole.p : "1", in->id, in->d->name));
    }
    if (t->k == T_STRUCT && circular(t)) put(&b, fmt("  if (rt_met((rt_obj *)a, (rt_obj *)a)) { %s; return; }\n", put_word(fmt("%s(...)", type))));
    put(&b, fmt("  if (rt_show_deep > 200) { %s; return; }\n  rt_show_deep++;\n", put_word("...")));
    if (t->k == T_LIST) put(&b, fmt("  sb_c('[');\n  for (i64 i = 0; i < (i64)a->n; i++) {\n    if (i) sb_c(',');\n    %s;\n  }\n  sb_c(']');\n", show(t->of, load_in(fmt("((%s *)a->p)[i]", E), t->of))));
    else if (t->k == T_MAP || t->k == T_SET) {
      put(&b, fmt("  int more = 0;\n  sb_c('{');\n  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (!x->h) continue;\n    if (more++) sb_c(',');\n    %s;\n", m, m, show(key, load_in("x->k", key))));
      if (t->k == T_MAP) put(&b, fmt("    sb_c(':');\n    %s;\n", show(t->of, load_in("x->v", t->of))));
      put(&b, "  }\n  sb_c('}');\n");
    } else if (t->k == T_RESULT) put(&b, fmt("  if (a->ok) {\n    %s;\n    %s;\n  } else {\n    %s;\n    %s;\n  }\n  sb_c(')');\n", put_word("Ok("), show(t->of, load_in("a->v", t->of)), put_word("Err("), show(t->key, load_in("a->e", t->key))));
    else if (t->k == T_STRUCT) {
      put(&b, fmt("  %s;\n", put_word(fmt("%s(", type))));
      show_parts(&b, t->def->fields, t->def->nfields, "");
      put(&b, "  sb_c(')');\n");
    } else {
      put(&b, "  switch (a->tag) {\n");
      for (int i = 0; i < t->def->nfields; i++) {
        Field *f = &t->def->fields[i];
        put(&b, fmt("  case %d:\n  %s;\n", i, put_word(fmt("%s%s", f->name, f->nsub ? "(" : ""))));
        show_parts(&b, f->sub, f->nsub, fmt("u.c%d.", i));
        put(&b, f->nsub ? "  sb_c(')');\n  break;\n" : "  break;\n");
      }
      put(&b, "  }\n");
    }
    put(&b, "  rt_show_deep--;\n");
    break;
  }
  case H_EQUAL:
    head = fmt("static _Bool %s(%s a%s, %s b%s, const char *at)", name, c, _, c, _);
    if (around) {
      put(&protos, fmt("%s;\n", head));
      put(&helpers, fmt("%s {\n  if (a == b) return 1;\n  if (!a || !b) return 0;\n%s  if (RARE(++rt_steps > 4096) && rt_met((rt_obj *)a, (rt_obj *)b)) return 1;\n  rt_deep++;\n  _Bool r = %s_in(a, b, at);\n  if (!--rt_deep) { rt_steps = 0; if (RARE(rt_pairs.n)) rt_forget_pairs(); }\n  return r;\n}\n", head, word_bits(t) ? fmt("  if (IS_WORD(a) || IS_WORD(b)) return %s_in(a, b, at);\n", name) : "", name));
      head = fmt("static _Bool %s_in(%s a, %s b, const char *at)", name, c, c);
    }
    put(&b, fmt("  if (a == b) return 1;\n  if (!a || !b) return 0;\n%s", open));
    if (t->k == T_TASK || t->k == T_CHANNEL) put(&b, "  return a->what == b->what;\n");
    else if (mixed) put(&b, fmt("  if (((rt_obj *)a)->type != ((rt_obj *)b)->type) return 0;\n  return %s;\n", choose("a", t->def, equal_one, 0)));
    else if (t->k == T_LIST) {
      put(&b, "  if (a->n != b->n) return 0;\n  for (i64 i = 0; i < (i64)a->n; i++) {\n");
      put(&b, fmt("    %s x = %s, y = %s;\n", strchr(ctype(t->of), '*') ? "void *" : ctype(t->of), load_in(fmt("((%s *)a->p)[i]", E), t->of), "0"));
      b.n -= strlen(", y = 0;\n");
      b.p[b.n] = 0;
      put(&b, ";\n");
      put(&b, fmt("    %s y = %s;\n", strchr(ctype(t->of), '*') ? "void *" : ctype(t->of), load_in(fmt("((%s *)b->p)[i]", E), t->of)));
      put(&b, fmt("    if (!(%s)) return 0;\n  }\n  return 1;\n", equal(t->of, "x", "y", "at")));
    } else if (t->k == T_MAP || t->k == T_SET) {
      put(&b, fmt("  if (a->live != b->live) return 0;\n  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (!x->h) continue;\n", m, m));
      put(&b, fmt("    i64 j = %s(b, %s, x->h, at);\n    if (j < 0) return 0;\n", helper(H_FIND, t, 0), load_in("x->k", key)));
      if (t->k == T_MAP) {
        char *vt = strchr(ctype(t->of), '*') ? "void *" : ctype(t->of);
        put(&b, fmt("    %s v = %s; %s w = %s;\n", vt, load_in("x->v", t->of), vt, load_in(fmt("((struct M%d *)b->e->p)[j].v", m), t->of)));
        put(&b, fmt("    if (!(%s)) return 0;\n", equal(t->of, "v", "w", "at")));
      }
      put(&b, "  }\n  return 1;\n");
    } else {
      if (t->k == T_ENUM) put(&b, "  if (a->tag != b->tag) return 0;\n");
      if (t->k == T_RESULT) put(&b, "  if (a->ok != b->ok) return 0;\n");
      each_part(&b, t, one_equal, 0);
      put(&b, "  return 1;\n");
    }
    break;
  case H_HASH:
    head = fmt("static u64 %s(%s a%s, const char *at)", name, c, _);
    if (around) { /* only the first 64 objects count */
      put(&protos, fmt("%s;\n", head));
      put(&helpers, fmt("%s {\n  if (!rt_hash_deep) rt_hash_left = 64;\n  if (!a || !rt_hash_left) return 7;\n  rt_hash_left--;\n  rt_hash_deep++;\n  u64 h = %s_in(a, at);\n  rt_hash_deep--;\n  return h;\n}\n", head, name));
      head = fmt("static u64 %s_in(%s a, const char *at)", name, c);
    }
    put(&b, fmt("  if (!a) return 7;\n%s", open));
    if (t->k == T_TASK || t->k == T_CHANNEL) put(&b, "  return rt_mix((u64)((char *)a->what - bf_base));\n");
    else if (mixed) put(&b, fmt("  return %s;\n", choose("a", t->def, hash_one, 0)));
    else if (t->k == T_LIST) put(&b, fmt("  u64 h = (u64)a->n;\n  for (i64 i = 0; i < (i64)a->n; i++) h = rt_mix(h ^ %s);\n  return h;\n", hashed(t->of, load_in(fmt("((%s *)a->p)[i]", E), t->of), "at")));
    else if (t->k == T_MAP || t->k == T_SET) { /* the order of the entries does not count */
      bool apart = circular(key) || (t->k == T_MAP && circular(t->of)); /* their order would count */
      if (apart) put(&b, "  int left = rt_hash_left;\n  rt_hash_left = 0;\n  rt_hash_deep++;\n");
      put(&b, fmt("  u64 h = a->live;\n  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (x->h) h += rt_mix(%s", m, m, hashed(key, load_in("x->k", key), "at")));
      if (t->k == T_MAP) put(&b, fmt(" ^ rt_mix(%s)", hashed(t->of, load_in("x->v", t->of), "at")));
      put(&b, apart ? ");\n  }\n  rt_hash_left = left;\n  rt_hash_deep--;\n  return rt_mix(h);\n" : ");\n  }\n  return rt_mix(h);\n");
    } else {
      put(&b, t->k == T_ENUM ? "  u64 h = rt_mix((u64)a->tag);\n" : "  u64 h = 11;\n");
      each_part(&b, t, one_hash, 0);
      put(&b, "  return h;\n");
    }
    break;
  case H_LIFT: /* what it refers to has to last as long */
    head = fmt("static void %s(void *v)", name);
    put(&b, fmt("  %s a = v;\n", c));
    if (mixed) {
      Def **all = 0;
      int n = 0;
      all_kept(t->def, &all, &n);
      for (int i = 1; i < n; i++) put(&b, fmt("  if (((rt_obj *)a)->type == W%d) { %s; return; }\n", walked(&all[i]->type), lift_one(all[i], 0)));
      if (n) put(&b, fmt("  %s;\n", lift_one(all[0], 0)));
    } else if (t->k == T_LIST) {
      if (is_ref(t->of)) put(&b, fmt("  for (i64 i = 0; i < (i64)a->n; i++) rt_rises(((ref *)a->p)[i], %s);\n", helper(H_LIFT, t->of, 0)));
    } else if (t->k == T_MAP || t->k == T_SET) {
      bool k_ref = is_ref(key), v_ref = t->k == T_MAP && is_ref(t->of);
      if (k_ref || v_ref) {
        put(&b, fmt("  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (!x->h) continue;\n", m, m));
        if (k_ref) put(&b, fmt("    rt_rises(x->k, %s);\n", helper(H_LIFT, key, 0)));
        if (v_ref) put(&b, fmt("    rt_rises(x->v, %s);\n", helper(H_LIFT, t->of, 0)));
        put(&b, "  }\n");
      }
    } else each_part(&b, t, one_lift, 0);
    put(&b, "  (void)a;\n");
    break;
  case H_STAY: { /* it ends early: what may be known elsewhere goes to the block `to` */
    head = fmt("static void %s(rt_obj *to, void *v)", name);
    put(&b, fmt("  %s a = v;\n", c));
    if (mixed) {
      Def **all = 0;
      int n = 0;
      all_kept(t->def, &all, &n);
      for (int i = 1; i < n; i++) put(&b, fmt("  if (((rt_obj *)a)->type == W%d) { %s; return; }\n", walked(&all[i]->type), stay_one(all[i], 0)));
      if (n) put(&b, fmt("  %s;\n", stay_one(all[0], 0)));
      put(&b, "  (void)a;\n");
      break;
    }
    put(&b, "  if (rt_stay_deep > 200) { rt_all_stay(to, v); return; }\n  rt_stay_deep++;\n");
    if (t->k == T_LIST) put(&b, fmt("  rt_obj *aside = rt_block();\n  for (i64 i = 0; i < (i64)a->n; i++) rt_part_stays(to, v, aside, ((ref *)a->p)[i], %s);\n  rt_rest_stays(to, v, aside);\n", stays(t->of, 0)));
    else if (t->k == T_MAP) put(&b, fmt("  rt_obj *aside = rt_block();\n  rt_put(aside, &a->e->h);\n  rt_put(aside, &a->x->h);\n  for (i64 i = 0; i < (i64)a->e->n; i++) {\n    struct M%d *x = &((struct M%d *)a->e->p)[i];\n    if (x->h) rt_part_stays(to, v, aside, x->v, %s);\n  }\n  rt_rest_stays(to, v, aside);\n", m, m, stays(t->of, 0)));
    else {
      put(&b, "  for (rt_obj *x = ((rt_obj *)v)->child ? AT(((rt_obj *)v)->child) : 0, *next; x; x = next) {\n    next = x->next ? AT(x->next) : 0;\n    if (x->kind == TEXT) continue;\n    ref r = REF(x);\n");
      if (t->k == T_STRUCT) { for (int known = 1; known >= 0; known--) for (int i = 0; i < t->def->nfields; i++) {
        Field *f = &t->def->fields[i];
        int leaks = first_field(t->def, f->name)->leaks;
        if (!!(leaks & 7) == known) put_stay(&b, fmt("f_%s", f->name), f->t, leaks);
      } } else for (int i = 0; i < t->def->nfields; i++) if (t->def->fields[i].nsub) {
        Field *f = &t->def->fields[i];
        put(&b, fmt("    if (a->tag == %d) {\n", i));
        for (int known = 1; known >= 0; known--) for (int j = 0; j < f->nsub; j++) if (!!(f->sub[j].leaks & 7) == known) put_stay(&b, fmt("u.c%d.f_%s", i, f->sub[j].name), f->sub[j].t, f->sub[j].leaks);
        put(&b, "    }\n");
      }
      put(&b, "    rt_put(to, x);\n  }\n");
    }
    put(&b, "  rt_stay_deep--;\n  (void)a;\n");
    break;
  }
  case H_OWN: /* an enum value for the object h alone. those without values are there once for all */
    head = fmt("static ref %s(void *h, void *v)", name);
    put(&b, fmt("  %s a = v;\n  if (NO_OBJECT(a)) return (ref)(u64)a;\n  if (!((rt_obj *)a)->parent) return REF((rt_obj *)a);\n  %s o = rt_new((rt_obj *)h, sizeof *o, W%d);\n  rt_copy((char *)o + sizeof(rt_obj), (char *)a + sizeof(rt_obj), sizeof *o - sizeof(rt_obj));\n", c, c, walked(t)));
    each_part(&b, t, one_own, 0);
    put(&b, "  return REF((rt_obj *)o);\n");
    break;
  case H_CLONE: /* skip: fields that get another value anyway */
    head = fmt("static %s %s(rt_obj *to, %s a, rt_copies *c, u64 skip)", c, name, c);
    if (mixed) put(&b, fmt("  return %s;\n", choose("a", t->def, clone_one, 0)));
    else if (t->k == T_LIST) {
      put(&b, "  rt_list *o = rt_list_new(to);\n  rt_copied(c, a, o);\n");
      if (is_ref(t->of) || core(t->of)->k == T_TEXT) {
        put(&b, fmt("  if (a->n) rt_grow(o, sizeof(%s), (u64)a->n);\n  for (i64 i = 0; i < (i64)a->n; i++) {\n", E));
        put(&b, is_ref(t->of) ? fmt("    ref r = rt_clone_ref(c, a, o, ((ref *)a->p)[i], (rt_cloner *)%s);\n    RT_ADD(ref, o, r);\n", helper(H_CLONE, t->of, 0)) : "    str r = rt_store_text(o, ((str *)a->p)[i]);\n    RT_ADD(str, o, r);\n");
        put(&b, "  }\n");
      } else put(&b, fmt("  rt_fill(o, a->p, sizeof(%s), (i64)a->n);\n", E));
      put(&b, "  return o;\n");
    } else if (t->k == T_MAP || t->k == T_SET) {
      put(&b, fmt("  rt_map *o = rt_map_copy(to, a, sizeof(struct M%d));\n  rt_copied(c, a, o);\n", m));
      bool k_ref = is_ref(key), v_ref = t->k == T_MAP && is_ref(t->of), k_text = core(key)->k == T_TEXT, v_text = t->k == T_MAP && core(t->of)->k == T_TEXT;
      if (k_ref || v_ref || k_text || v_text) {
        put(&b, fmt("  for (i64 i = 0; i < (i64)o->e->n; i++) {\n    struct M%d *x = &((struct M%d *)o->e->p)[i];\n    if (!x->h) continue;\n", m, m));
        if (k_ref) put(&b, fmt("    x->k = rt_clone_ref(c, a, o, x->k, (rt_cloner *)%s);\n", helper(H_CLONE, key, 0)));
        if (k_text) put(&b, "    x->k = rt_store_text(o, x->k);\n");
        if (v_ref) put(&b, fmt("    x->v = rt_clone_ref(c, a, o, x->v, (rt_cloner *)%s);\n", helper(H_CLONE, t->of, 0)));
        if (v_text) put(&b, "    x->v = rt_store_text(o, x->v);\n");
        put(&b, "  }\n");
      }
      put(&b, "  return o;\n");
    } else {
      put(&b, fmt("  %s o = rt_new(to, sizeof *o, W%d);\n  rt_copied(c, a, o);\n", c, walked(t)));
      if (t->k == T_ENUM) put(&b, "  o->tag = a->tag;\n");
      if (t->k == T_RESULT) put(&b, "  o->ok = a->ok;\n");
      each_part(&b, t, one_clone, 0);
      put(&b, "  return o;\n");
    }
    break;
  case H_SORT: case H_RANK: { /* stable: runs of 16 by insertion, then merging. H_RANK sorts the numbers of the elements */
    bool rank = k == H_RANK;
    char *x = rank ? load_in(fmt("((%s *)l->p)[x]", E), t->of) : load_in("x", t->of), *y = rank ? load_in(fmt("((%s *)l->p)[y]", E), t->of) : load_in("y", t->of), *S = rank ? "i64" : E;
    TKind of = real(t->of)->k;
    if (of == T_TEXT) { /* the first 8 bytes stand beside each text: most are told apart without looking at it */
      S = rank ? "rt_ranked" : "rt_begins";
      put(&protos, fmt("static _Bool %s_after(rt_list *l, %s x, %s y, const char *at);\n", name, S, S));
      put(&helpers, fmt("static inline _Bool %s_after(rt_list *l, %s x, %s y, const char *at) { return x.k != y.k ? x.k > y.k : rt_cmp(%s) > 0; }\n", name, S, S, rank ? "((str *)l->p)[x.i], ((str *)l->p)[y.i]" : "x.s, y.s"));
    } else {
      put(&protos, fmt("static _Bool %s_after(rt_list *l, %s x, %s y, const char *at);\n", name, S, S));
      char *null = "";
      if (real(t->of)->k == T_MAYBE) {
        null = fmt("if (%s || %s) rt_stop(at, \"used null\"); ", is_null(x, t->of), is_null(y, t->of));
        if (boxed(t->of)) { x = fmt("%s.v", x); y = fmt("%s.v", y); }
      }
      put(&helpers, fmt("static inline _Bool %s_after(rt_list *l, %s x, %s y, const char *at) { %sreturn %s; }\n", name, S, S, null, order || core(t->of)->k == T_TEXT ? fmt("%s == 2", ordered(t->of, x, y, order, "at")) : core(t->of)->k == T_FLOAT ? fmt("rt_key_float(%s + 0.0) > rt_key_float(%s + 0.0)", x, y) : fmt("%s > %s", x, y)));
    }
    head = rank ? fmt("static rt_list *%s(rt_obj *to, rt_list *l, const char *at)", name) : fmt("static void %s(rt_list *l, const char *at)", name);
    put(&b, "  i64 n = (i64)l->n;\n");
    if (!order && (of == T_INT || of == T_FLOAT || of == T_CHAR) && !huge(t->of)) { /* many numbers */
      bool sign = of == T_INT && real(t->of)->w >= 0;
      char *key = of == T_FLOAT ? fmt("rt_key_float((double)((%s *)l->p)[i]%s)", E, rank ? " + 0.0" : "") : fmt("(u64)((%s *)l->p)[i]%s", E, sign ? " ^ 1ull << 63" : "");
      if (rank) put(&b, fmt("  if (n > RT_BYTES) {\n    rt_ranked *a = rt_raw((u64)n * 2 * sizeof *a);\n    for (i64 i = 0; i < n; i++) a[i] = (rt_ranked){%s, i};\n    rt_ranked *s = rt_sorted_ranks(a, a + n, n);\n    rt_list *r = rt_list_new(to);\n    rt_grow(r, 8, (u64)n);\n    for (i64 i = 0; i < n; i++) ((i64 *)r->p)[i] = s[i].i;\n    r->n = (rt_len)n;\n    rt_raw_end(a);\n    return r;\n  }\n", key));
      else put(&b, fmt("  if (n > RT_BYTES) {\n    u64 *a = rt_raw((u64)n * 2 * 8);\n    for (i64 i = 0; i < n; i++) a[i] = %s;\n    u64 *s = rt_sorted_numbers(a, a + n, n);\n    for (i64 i = 0; i < n; i++) ((%s *)l->p)[i] = (%s)%s;\n    rt_raw_end(a);\n    return;\n  }\n", key, E, E, of == T_FLOAT ? "rt_float_key(s[i])" : sign ? "(s[i] ^ 1ull << 63)" : "s[i]"));
    }
    put(&b, fmt("  %s *a = rt_raw((u64)n * 2 * sizeof(%s)), *s = a, *d = a + n;\n", S, S));
    if (of == T_TEXT) put(&b, fmt("  for (i64 i = 0; i < n; i++) { str x = ((str *)l->p)[i]; a[i] = (%s){rt_begin(x), %s}; }\n", S, rank ? "i" : "x"));
    else put(&b, rank ? "  for (i64 i = 0; i < n; i++) a[i] = i;\n" : fmt("  for (i64 i = 0; i < n; i++) a[i] = ((%s *)l->p)[i];\n", S));
    put(&b, fmt("  for (i64 f = 0; f < n; f += 16) for (i64 i = f + 1; i < n && i < f + 16; i++) {\n    %s x = s[i];\n    i64 j = i;\n    for (; j > f && %s_after(l, s[j - 1], x, at); j--) s[j] = s[j - 1];\n    s[j] = x;\n  }\n", S, name));
    put(&b, fmt("  for (i64 w = 16; w < n; w *= 2) {\n    for (i64 f = 0; f < n; f += 2 * w) {\n      i64 i = f, m = f + w < n ? f + w : n, j = m, e = f + 2 * w < n ? f + 2 * w : n, o = f;\n      if (m == e || !%s_after(l, s[m - 1], s[m], at)) { for (; i < e; i++) d[i] = s[i]; continue; }\n      while (i < m && j < e) d[o++] = %s_after(l, s[i], s[j], at) ? s[j++] : s[i++];\n      while (i < m) d[o++] = s[i++];\n      while (j < e) d[o++] = s[j++];\n    }\n    %s *t = s; s = d; d = t;\n  }\n", name, name, S));
    put(&b, "  if ((i64)l->n != n) rt_stop(at, \"the list changed while it was being sorted\");\n");
    if (rank && of == T_TEXT) put(&b, "  rt_list *r = rt_list_new(to);\n  rt_grow(r, 8, (u64)n);\n  for (i64 i = 0; i < n; i++) ((i64 *)r->p)[i] = s[i].i;\n  r->n = (rt_len)n;\n");
    else if (rank) put(&b, "  rt_list *r = rt_list_new(to);\n  rt_fill(r, (char *)s, sizeof(i64), n);\n");
    else if (of == T_TEXT) put(&b, "  for (i64 i = 0; i < n; i++) ((str *)l->p)[i] = s[i].s;\n");
    else put(&b, fmt("  for (i64 i = 0; i < n; i++) ((%s *)l->p)[i] = s[i];\n", S));
    put(&b, "  rt_raw_end(a);\n");
    if (rank) put(&b, "  return r;\n");
    break;
  }
  case H_FIND:
    head = fmt("static i64 %s(rt_map *m, %s k, u32 h, const char *at)", name, ctype(key));
    bool apart = circular(key); /* a key that is not the same says nothing about what is being compared around this */
    char *out = apart ? "rt_deep = deep; rt_steps = steps; rt_pairs = pairs; " : "";
    put(&b, fmt("  u64 n = (u64)m->x->n;\n  if (!n) return -1;\n%s  any32 *x = (any32 *)m->x->p;\n  for (u64 i = h & (n - 1); x[i]; i = (i + 1) & (n - 1)) if ((x[i] ^ h) < n) {\n    i64 j = (i64)(x[i] & (n - 1)) - 1;\n    struct M%d *e = &((struct M%d *)m->e->p)[j];\n    if (e->h == h) { %s q = %s; if (%s) { m->last = (u64)j + 1; %sreturn j; } }\n  }\n  %sreturn -1;\n",
                apart ? "  int deep = rt_deep, steps = rt_steps;\n  rt_copies pairs = rt_pairs;\n  rt_deep = rt_steps = 0;\n  rt_pairs = (rt_copies){0};\n" : "", m, m, ctype(key), load_in("e->k", key), core(key)->k == T_FLOAT ? "k == q || (k != k && q != q)" : equal(key, "k", "q", "at"), out, out));
    break;
  case H_PUT: /* gives the entry for the key, new or old */
    head = fmt("static struct M%d *%s(rt_map *m, %s k, const char *at)", m, name, ctype(key));
    if (core(key)->k == T_TEXT && real(key)->k == T_TEXT) put(&b, fmt("  if (m->last) {\n    struct M%d *e = &((struct M%d *)m->e->p)[m->last - 1];\n    if (e->h && rt_eq(e->k, k)) return e;\n  }\n", m, m));
    put(&b, fmt("  u32 h = rt_short(%s);\n  i64 j = %s(m, k, h, at);\n  if (j < 0) {\n    j = rt_map_room(m, sizeof(struct M%d), h);\n    struct M%d *e = &((struct M%d *)m->e->p)[j];\n", hashed(key, "k", "at"), helper(H_FIND, t, 0), m, m, m));
    put(&b, is_ref(key) && is_cell(key) ? fmt("    ref r = %s(m, k);\n    e->k = r;\n", helper(H_OWN, key, 0)) : is_ref(key) ? fmt("    ref r = rt_store(m, k, %s);\n    e->k = r;\n", helper(H_LIFT, key, 0)) : core(key)->k == T_TEXT ? "    e->k = rt_store_text(m, k);\n" : "    e->k = k;\n");
    if (t->k == T_MAP) put(&b, fmt("    e->v = (%s){0};\n", stype(t->of)));
    put(&b, fmt("    e->h = h;\n    m->live++;\n  }\n  return &((struct M%d *)m->e->p)[j];\n", m));
    break;
  case H_JSON:
    head = fmt("static void %s(%s a%s, const char *at)", name, c, _);
    put(&b, fmt("  if (!a) { %s; return; }\n%s", put_word("null"), open));
    if (mixed) put(&b, fmt("  %s;\n", choose("a", t->def, json_one, 0))); else write_json(&b, t, m, key, E);
    break;
  case H_READ:
    head = flat ? fmt("static void *%s(rt_json *j, %s *o)", name, c) : fmt("static %s %s(rt_json *j, rt_obj *in)", c, name);
    read_json(&b, t, m, c, E);
    break;
  case H_CASE:
    head = fmt("static int %s(rt_json *j, i64 *to)", name);
    put(&b, fmt("  str s;\n  char *mark = rt_top;\n  rt_json_space(j);\n  const char *was = j->p;\n  if (!rt_json_string(j, &s, \"%s\")) return 0;\n  rt_top = mark;\n", cases_of(t->def)));
    for (int i = 0; i < t->def->nfields; i++) put(&b, fmt("  if (rt_eq(s, (str){\"%s\", %d})) { *to = %lldll; return 1; }\n", t->def->fields[i].name, (int)strlen(t->def->fields[i].name), (long long)t->def->fields[i].where->v));
    put(&b, fmt("  { rt_json_fail(j, was, \"%s\"); return 0; }\n", cases_of(t->def)));
    break;
  case H_FROM:
    head = fmt("static int %s_in(rt_json *j, %s o, rt_obj *to)", name, c);
    read_value(&b, t->of, "o->v", is_ref(t->of) ? "to" : "o", false);
    put(&b, "  return rt_json_end(j);\n");
    put(&protos, fmt("%s;\n", head));
    put(&helpers, fmt("%s {\n%s}\n", head, b.p));
    b = (Buf){0};
    head = fmt("static %s %s(rt_obj *to, str text)", c, name);
    put(&b, fmt("  char *mark = rt_top;\n  %s o = rt_new(to, sizeof *o, 0);\n  rt_json j = {text.p, text.p + text.n, text.p, 0, 0, {0}};\n  if (%s_in(&j, o, to)) { o->ok = 1; return o; }\n  while (to->child != NO(o)) rt_gone(AT(to->child));\n  if (o->h.child) rt_end_all((rt_obj *)o);\n  memset(&o->v, 0, sizeof o->v);\n  o->e = rt_store_text(o, j.bad);\n  rt_top = mark;\n  return o;\n", c, name));
    break;
  case H_JOIN: {
    Type *gives = maybe(wide(t->of));
    head = fmt("static %s %s(%srt_handle *a, i64 most, const char *at)", ctype(gives), name, is_ref(gives) ? "rt_obj *to, " : "");
    put(&b, fmt("  rt_task *t = rt_join_task(a, at, most);\n  if (!t) return %s;\n  %s v = %s;\n  return %s;\n", empty(gives), ctype(t->of), unpacked(t->of, fmt("*(%s *)t->result", is_ref(t->of) ? "void *" : ctype(t->of))), convert("v", wide(t->of), gives, 0)));
    break;
  }
  case H_SEND:
    head = fmt("static void %s(rt_handle *a, %s v, const char *at)", name, ctype(t->of));
    if (core(t->of)->k == T_TEXT) put(&b, "  rt_message *m = rt_message_new((u64)v.n);\n  rt_copy((char *)(m + 1), v.p, v.n);\n  *(str *)m->v = (str){(char *)(m + 1), v.n};\n");
    else if (is_ref(t->of)) put(&b, fmt("  rt_message *m = rt_message_new(0);\n  rt_pack p;\n  rt_pack_begin(&p);\n  *(void **)m->v = %s;\n  m->kept = rt_kept_of(rt_pack_end(&p));\n", packed(t->of, "v")));
    else put(&b, fmt("  rt_message *m = rt_message_new(0);\n  *(%s *)m->v = v;\n", ctype(t->of)));
    put(&b, "  rt_send(a, m, at);\n");
    break;
  case H_RECEIVE: {
    Type *gives = maybe(wide(t->of));
    head = fmt("static %s %s(%srt_handle *a, i64 most, const char *at)", ctype(gives), name, is_ref(gives) ? "rt_obj *to, " : "");
    put(&b, fmt("  rt_message *m = rt_receive(a, at, most);\n  if (!m) return %s;\n  %s v = %s;\n  rt_message_end(m);\n  return %s;\n", empty(gives), ctype(t->of), unpacked(t->of, fmt("*(%s *)m->v", is_ref(t->of) ? "void *" : ctype(t->of))), convert("v", wide(t->of), gives, 0)));
    break;
  }
  default: break;
  }
  put(&protos, fmt("%s;\n", head));
  put(&helpers, fmt("%s {\n%s}\n", head, b.p ? b.p : ""));
  return name;
}

/* ---------- write ---------- */
static void line(const char *f, ...);
static char *temp(Type *t, const char *v);
static char *next_temp(void);
static char *gen(Node *n);
static char *gen_counted(Node *n, bool sum);
static bool only_counts(Node *n);
static char *gen_joined(Node *n);
static bool only_joins(Node *n);
static char *gen_counted(Node *n, bool sum);
static char *as(Node *n, Type *want);
static char *convert(char *v, Type *from, Type *to, Node *n);
static char *object(Node *n);
static char *stored(char *v, Type *t, const char *owner, bool fits, Node *at);
static char *made_in(Node *n);
static void made_for(Node *v, char *h);
static char *gen_into(Node *n, Type *want, char *o);
static Node *maker(Node *n);
static char *where(Node *n);
static bool calls(Node *n);
static void held(char *v, Type *t, bool more);
static void may(Def *d);
static void dropping(void);
static char *empty(Type *t);
static char *field_in(char *o, Node *a, Field *f);
static void replace(char *place, Type *t, char *owner, char *v, bool fits, Node *at, Node *alone);
static Inst *order_of(Node *n) { /* the compare that needs_order found */
  Node *c = n->b && n->b->k == N_SOME ? n->b->a : n->b;
  if (!c) return 0;
  c->inst = by_itself(c->inst);
  may(c->inst->d);
  return c->inst;
}
/* an element leaves its container: look at it, take it out. an object ends when nothing else refers to it */
static char *looked(char *from, Type *t) { char *v = next_temp(); line("%s %s = %s;", is_ref(t) ? "ref" : ctype(wide(t)), v, from); return v; }
static bool replaces; /* some place gets rid of what it held */
static bool lets_go(Node *h);
static int deep(Node *h);
static char *drop_from(char *l, Node *h) { int n = deep(h); return n ? fmt("rt_drop_deep(%d, %s", n, l) : fmt("rt_drop(%s", l); } /* C: the beginning of the call */
static void let_go(char *was, Type *t, char *l, Node *h, Node *by) { /* by: the call that gives it */
  if (by && by->lets == 2) { replaces = true; line("%s = rt_leaves_it(%d, %s, %s);", by->left, deep(h), l, was); dropping(); return; }
  if (core(t)->k == T_TEXT) { line("rt_drop_text(%s);", was); dropping(); }
  else if (is_ref(t) && lets_go(h)) { replaces = true; line("%s%s, %s, %s);", by && by->lets ? fmt("%s = ", by->left) : "", drop_from(l, h), was, stays(t, 0)); dropping(); }
}
static char *pointer(Type *from, Type *to, Node *n, bool c);
static char *c_size(Type *t) { return !t ? "1" : c_struct(t) ? fmt("(sizeof(%s) - sizeof(rt_obj))", struct_name(real(t)->def)) : fmt("sizeof(%s)", stype(t)); }
static char *gen_pointer(Node *n, Built b, Type *t) { /* foreign.pointer(x), and what a Ptr can do. a C struct stands behind the rt_obj of its object */
  if (b == B_POINTER) {
    if (t->k == T_FN) {
      Type *to = written_type(t->def);
      return temp(n->t, pointer(t, to, n, true));
    }
    char *o = object(n->kids[0]);
    return temp(n->t, t->k == T_LIST ? fmt("%s->p", o) : fmt("(char *)%s + sizeof(rt_obj)", o));
  }
  if (b == B_SIZE) { gen(n->kids[0]); return temp(n->t, fmt("(i64)%s", c_size(t))); }
  char *p = temp(t, gen(n->kids[0])), *v = 0;
  if (b == B_STORE) v = c_struct(t->of) ? object(n->kids[1]) : temp(t->of, as(n->kids[1], t->of));
  else if (n->n > 1) v = temp(&t_int, as(n->kids[1], &t_int));
  if (b == B_OFFSET) return temp(n->t, fmt("(char *)%s + %s * (i64)%s", p, v, c_size(t->of)));
  if (b == B_STRING) return temp(n->t, fmt("rt_c_%s(%s)", real(t->of)->w == -8 ? "text" : "wide", p));
  line("rt_some(%s, %s);", p, where(n));
  if (b == B_COPY) { line("if (%s < 0) rt_stop(%s, \"a list cannot be shorter than 0\");", v, where(n)); line("rt_to = %s;", made_in(n)); return temp(n->t, fmt("rt_list_from(%s, %s, %s)", p, c_size(t->of), v)); }
  if (c_struct(t->of)) {
    if (b == B_STORE) { line("memcpy(%s, (char *)%s + sizeof(rt_obj), %s);", p, v, c_size(t->of)); return ""; }
    char *o = temp(t->of, fmt("rt_new(%s, sizeof(%s), W%d)", made_in(n), struct_name(real(t->of)->def), walked(t->of)));
    line("memcpy((char *)%s + sizeof(rt_obj), %s, %s);", o, p, c_size(t->of));
    return o;
  }
  char *x = next_temp();
  line("%s %s%s;", stype(t->of), x, b == B_STORE ? fmt(" = %s", v) : "");
  if (b == B_STORE) { line("memcpy(%s, &%s, sizeof %s);", p, x, x); return ""; }
  line("memcpy(&%s, %s, sizeof %s);", x, p, x);
  return temp(n->t, x);
}
static char **lefts; /* C: variables of the function that say whether something belonged to the list that it left */
static int nlefts, temps;
static bool in_test; /* the program that runs the tests */
static bool ends_program(Node *n) { return n->k == N_EXPR && n->a->k == N_CALL && n->a->v && !n->a->inst && !n->a->foreign && eq(library[n->a->v - 1].name, "process.exit"); }
static char *gen_built_(Node *n) {
  Built b = library[n->v - 1].b;
  if (n->lets) { n->left = fmt("left%d", temps++); ADD(lefts, nlefts, n->left); line("%s = 0;", n->left); }
  const char *text = library[n->v - 1].c;
  enum { MOST = 8 }; /* values in one call: no signature in the table has more */
  char *v[MOST] = {0};
  bool later[MOST] = {0};
  for (int i = n->n - 1; i > 0 && i < MOST; i--) later[i - 1] = later[i] || calls(n->kids[i]);
  if (only_joins(n)) return gen_joined(n);
  if (b == B_SIGN || b == B_ABS || b == B_MIN || b == B_MAX || b == B_CLAMP || b == B_POWER || b == B_BITS2 || b == B_BITSNOT) {
    const char *in = b == B_SIGN ? strchr(library[n->v - 1].sign, ':') + 1 : 0;
    Type *w[MOST];
    for (int i = 0; i < n->n; i++) {
      w[i] = in ? (is_ref(n->kids[i]->t) || in[i] == 'e' ? n->kids[i]->t : sign_type(in[i], false)) : i && b == B_POWER && core(n->kids[1]->t)->k != T_FLOAT ? &t_int : n->t;
      v[i] = in && is_ref(w[i]) ? object(n->kids[i]) : temp(w[i], as(n->kids[i], w[i]));
    }
    for (int i = 0; i < n->n; i++) held(v[i], w[i], later[i]);
    if (b == B_ABS) return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("__builtin_fabs(%s)", v[0]) : fmt(huge(n->t) ? "%s < 0 ? (i128)(0 - (u128)%s) : %s" : "%s < 0 ? (i64)(0 - (u64)%s) : %s", v[0], v[0], v[0]));
    if (b == B_MIN) return temp(n->t, fmt("%s < %s ? %s : %s", v[1], v[0], v[1], v[0]));
    if (b == B_MAX) return temp(n->t, fmt("%s > %s ? %s : %s", v[1], v[0], v[1], v[0]));
    if (b == B_CLAMP) return temp(n->t, fmt("%s < %s ? %s : %s > %s ? %s : %s", v[0], v[1], v[1], v[0], v[2], v[2], v[0]));
    if (b == B_POWER && w[1]->k == T_FLOAT) return temp(n->t, fmt("rt_power(%s, %s)", v[0], v[1]));
    if (b == B_POWER) return temp(n->t, real(n->t)->k == T_FLOAT ? fmt("rt_fpow(%s, %s)", v[0], v[1]) : fmt("rt_%s(%s, %s, %s)", huge(n->t) ? "big_power" : "ipow", v[0], v[1], where(n)));
    Buf c = {0};
    if (b == B_BITS2 && huge(n->t) && !strncmp(text, "rt_", 3)) text = fmt("rt_big_%s", text + 3);
    if (in_test && eq(library[n->v - 1].name, "process.exit")) text = "rt_stop(@, \"process.exit ends the program: a test cannot go on after it\")";
    for (const char *s = text; *s; s++) {
      if (*s == '$') put(&c, v[*++s - '1']);
      else if (*s == '@') put(&c, where(n));
      else put(&c, (char[]){*s, 0});
    }
    if (real(n->t)->k == T_NONE) { line("%s;", c.p); return ""; }
    if (n->lone) { char *s = temp(&t_text, v[0]); return temp(n->t, fmt("rt_chars_in(rt_clear(%s), %s)", n->lone, s)); } /* it may have been made of the old list */
    if (is_ref(n->t)) line("rt_to = %s;", made_in(n));
    return temp(n->t, c.p);
  }
  if (b == B_KEPT) return temp(n->t, "rt_kept_map()");
  Type *t = core(n->kids[0]->t);
  if (b >= B_POINTER) return gen_pointer(n, b, t);
  if (b == B_CLONE) {
    if (in_place(t) && n->n > 1) {
      char *o = temp(t, object(n->kids[0]));
      for (int i = 1; i < n->n; i++) line("%s.f_%s = %s;", o, n->names[i], as(n->kids[i], field_of(t->def, n->names[i])->t));
      return o;
    }
    if (!is_ref(t)) return gen(n->kids[0]);
    char *to = made_in(n), *skip = "0", *r;
    bool mixed = t->k == T_STRUCT && t->def->nkept && !is_this(n->kids[0]);
    char *o = temp(t, gen(n->kids[0]));
    uint64_t bits = 0;
    for (int i = 1; i < n->n; i++) { int f = (int)(field_of(t->def, n->names[i]) - t->def->fields); if (f < 64 && !mixed) bits |= 1ull << f; }
    if (bits) skip = fmt("%lluull", (unsigned long long)bits);
    r = temp(t, fmt("rt_clone(%s, %s, (rt_cloner *)%s, %s)", to, o, helper(is_this(n->kids[0]) && t->k == T_STRUCT ? (HKind)(H_ONLY + H_CLONE) : H_CLONE, t, 0), skip));
    if (n->n > 1) line("rt_some(%s, %s);", r, where(n));
    for (int i = 1; i < n->n; i++) {
      Field *f = field_of(t->def, n->names[i]);
      char *x = temp(f->t, gen_into(n->kids[i], f->t, r));
      if (mixed) replace(field_in(r, n->kids[0], f), f->t, r, x, n->kids[i]->fits, n->kids[i], 0);
      else line("%s->f_%s = %s;", r, f->name, stored(x, f->t, r, n->kids[i]->fits, n->kids[i]));
    }
    return r;
  }
  if (b == B_CLOSE) { line("rt_close_channel(%s);", object(n->kids[0])); return ""; }
  if (b == B_STOP) { line("rt_task_stop(%s);", object(n->kids[0])); return ""; }
  if (b == B_JOIN || b == B_RECEIVE) {
    char *o = object(n->kids[0]), *most = "-1";
    Type *gives = maybe(wide(t->of));
    if (n->n > 1) {
      most = fmt("rt_nanoseconds(%s)", temp(&t_float, as(n->kids[1], &t_float)));
      held(o, t, later[0]);
      line("rt_some(%s, %s);", o, where(n));
    }
    if (real(t->of)->k == T_NONE) {
      char *call = fmt("rt_join_task(%s, %s, %s)", o, where(n), most);
      if (n->n > 1) return temp(n->t, fmt("%s ? %s : %s", call, convert("1", &t_bool, n->t, n), empty(n->t)));
      line("%s;", call);
      return "";
    }
    char *call = fmt("%s(%s%s, %s, %s)", helper(b == B_JOIN ? H_JOIN : H_RECEIVE, t, 0), is_ref(t->of) ? fmt("%s, ", made_in(n)) : "", o, most, where(n));
    if (b == B_JOIN && !stops && boxed(gives) && real(n->t)->k != T_MAYBE) return temp(n->t, convert(fmt("%s.v", call), wide(t->of), n->t, n)); /* never null */
    return temp(n->t, convert(call, gives, n->t, n));
  }
  if (b == B_SEND) {
    char *o = object(n->kids[0]), *v = temp(t->of, as(n->kids[1], t->of));
    held(o, t, later[0]);
    line("rt_some(%s, %s);", o, where(n));
    line("%s(%s, %s, %s);", helper(H_SEND, t, 0), o, v, where(n));
    return "";
  }
  if (b == B_JSON) {
    bool one = is_ref(t) || in_place(t);
    char *x = one ? object(n->kids[0]) : temp(n->kids[0]->t, gen(n->kids[0])), *s = next_temp();
    line("char *%s = rt_top;", s);
    line("{ const char *at = %s; %s; }", where(n), jsoned(one ? t : n->kids[0]->t, x));
    char *text = temp(&t_text, fmt("sb_end(%s)", s));
    return eq(library[n->v - 1].name, "json") ? text : temp(&t_text, fmt("rt_json_pretty(%s)", text));
  }
  if (b == B_HASH) { char *x = temp(n->kids[0]->t, gen(n->kids[0])); return temp(n->t, hashed(n->kids[0]->t, x, where(n))); }
  if (b == B_COMPARE) {
    Inst *order = order_of(n);
    Type *w0 = order ? order->pt[0] : t, *w1 = order ? order->pt[1] : w0;
    if (!order && (core(n->kids[1]->t)->k == T_FLOAT || t->k == T_FLOAT)) w0 = w1 = &t_float;
    char *x = temp(w0, as(n->kids[0], w0)), *y = temp(w1, as(n->kids[1], w1));
    held(x, w0, later[0]);
    char *r = ordered(t, x, y, order, where(n));
    return temp(n->t, order ? convert(r, order->rt, n->t, n) : r);
  }
  if (b == B_TEXT && real(t->of)->k == T_MAYBE) { /* one that is null stops it, as in xs.sum() */
    char *l = object(n->kids[0]), *from = next_temp();
    line("char *%s = rt_top;", from);
    line("for (i64 i = 0; i < (i64)%s->n; i++) {", l);
    line("  if (!((%s *)%s->p)[i].some) rt_stop(%s, \"used null\");", ctype(t->of), l, where(n));
    line("  sb_char(((%s *)%s->p)[i].v);", ctype(t->of), l);
    line("}");
    return temp(n->t, fmt("sb_end(%s)", from));
  }
  if (b == B_TEXT) return temp(n->t, fmt("rt_%s(%s)", real(n->t)->k == T_MAYBE ? "utf8" : "from_chars", object(n->kids[0])));
  if (b == B_LENGTH && n->kids[0]->k == N_CALL && n->kids[0]->v && !n->kids[0]->inst && eq(library[n->kids[0]->v - 1].name, "string.chars")) /* s.chars().length(): nobody needs the list */
    return temp(&t_int, fmt("rt_count_chars(%s)", temp(&t_text, as(n->kids[0]->kids[0], &t_text))));
  if (only_counts(n)) return gen_counted(n, b == B_SUM);
  if (b == B_LENGTH) return t->k == T_TEXT ? fmt("%s.n", temp(t, gen(n->kids[0]))) : temp(&t_int, fmt(t->k == T_LIST ? "(i64)%s->n" : "(i64)%s->live", object(n->kids[0])));
  char *l = 0, *at = where(n);
  if (t->k == T_LIST) {
    Type *of = real(t->of);
    char *E = stype(of);
    /* the values first, then the list: a value may come from a function that changes the list */
    if (b == B_PUSH || b == B_INSERT) {
      Node *x = n->kids[n->n - 1];
      char *i = b == B_INSERT ? temp(&t_int, gen(n->kids[1])) : 0;
      if (!later[0]) l = object(n->kids[0]);
      Node *m = is_ref(of) ? maker(x) : 0;
      if (m && m->goes) made_for(x, l ? l : object(n->kids[0]));
      char *a = temp(of, as(x, of));
      if (!l) l = object(n->kids[0]);
      if (i) line("rt_gap(%s, sizeof(%s), %s, %s);", l, E, i, at);
      char *s = stored(a, of, l, n->fits, x), *k = next_temp();
      line("%s %s = %s;", E, k, s);
      if (i) line("((%s *)%s->p)[%s] = %s;", E, l, i, k);
      else if (n->put) line("*%s++ = %s;", n->put, k);
      else line("RT_ADD(%s, %s, %s);", E, l, k);
      return "";
    }
    if (b == B_REMOVE) v[1] = temp(&t_int, gen(n->kids[1]));
    if (b == B_ARRANGE) v[1] = object(n->kids[1]);
    l = object(n->kids[0]);
    switch (b) {
    case B_POP: {
      bool sure_ = real(n->t)->k != T_MAYBE && !is_ref(of);
      char *r = temp(n->t, in_place(real(n->t)) || real(n->t)->k == T_TEXT ? fmt("(%s){0}", ctype(n->t)) : empty(n->t)), *e = fmt("((%s *)%s->p)[(i64)%s->n]", E, l, l);
      if (sure_) line("if (RARE(!%s->n)) rt_stop(%s, \"used null\");", l, at);
      line(sure_ ? "{" : "if (%s->n) {", l);
      line("%s->n--;", l);
      char *was = looked(e, of);
      line("%s = %s;", r, convert(load_in(was, of), wide(of), n->t, n));
      let_go(was, of, l, n->kids[0], n);
      line("}");
      return r;
    }
    case B_REMOVE: {
      line("rt_at(%s, %s, %s);", l, v[1], at);
      char *was = looked(fmt("((%s *)%s->p)[%s]", E, l, v[1]), of), *r = is_ref(of) ? temp(of, load_in(was, of)) : was;
      line("rt_close(%s, sizeof(%s), %s);", l, E, v[1]);
      let_go(was, of, l, n->kids[0], n);
      return r;
    }
    case B_REVERSE: line("for (i64 i = 0, j = (i64)%s->n - 1; i < j; i++, j--) { %s x = ((%s *)%s->p)[i]; ((%s *)%s->p)[i] = ((%s *)%s->p)[j]; ((%s *)%s->p)[j] = x; }", l, E, E, l, E, l, E, l, E, l); return "";
    case B_SORT: case B_ORDER: {
      Inst *o = order_of(n);
      char *f = helper(b == B_SORT ? H_SORT : H_RANK, t, o);
      if (b == B_ORDER) return temp(n->t, fmt("%s(%s, %s, %s)", f, made_in(n), l, at));
      line("%s(%s, %s);", f, l, at);
      return "";
    }
    case B_ARRANGE: line("rt_arrange(%s, sizeof(%s), %s, %s);", l, E, v[1], at); return "";
    default: { /* B_SUM */
      char *r = temp(n->t, "0");
      bool whole = real(n->t)->k == T_INT, null = real(of)->k == T_MAYBE;
      line("for (i64 i = 0; i < (i64)%s->n; i++) {", l);
      if (null) line("  if (!((%s *)%s->p)[i].some) rt_stop(%s, \"used null\");", E, l, at);
      line("  %s = %s(%s%s + %s((%s *)%s->p)[i]%s);", r, whole ? fmt("(%s)", ctype(n->t)) : "", !whole ? "" : huge(n->t) ? "(u128)" : "(u64)", r, !whole ? "" : huge(n->t) ? "(u128)" : "(u64)", E, l, null ? ".v" : "");
      line("}");
      return r;
    }
    }
  }
  /* Map and Set */
  Type *key = t->k == T_MAP ? t->key : t->of;
  int m = place_of(&maps, &nmaps, t);
  bool adds = b == B_PUT || b == B_ADD;
  if (!later[0]) l = object(n->kids[0]);
  if (adds) for (int i = 1; i < n->n; i++) {
    Node *made_ = is_ref(n->kids[i]->t) ? maker(n->kids[i]) : 0;
    if (made_ && made_->goes) made_for(n->kids[i], l ? l : object(n->kids[0]));
  }
  char *k = temp(key, as(n->kids[1], key));
  char *x = b == B_PUT ? temp(t->of, as(n->kids[2], t->of)) : 0;
  held(k, key, later[1]);
  if (!l) l = object(n->kids[0]);
  if (adds) {
    char *e = next_temp(), *had = b == B_ADD ? temp(&t_int, fmt("%s->live", l)) : 0;
    line("struct M%d *%s = %s(%s, %s, %s);", m, e, helper(H_PUT, t, 0), l, k, at);
    if (b == B_PUT) replace(fmt("%s->v", e), t->of, l, x, n->fits, n->kids[2], lets_go(n->kids[0]) ? n->kids[0] : 0);
    if (had) { line("(void)%s;", e); return temp(&t_bool, fmt("%s->live != %s", l, had)); } /* true: it was not there yet */
    return "";
  }
  char *j = temp(&t_int, fmt("%s->live ? %s(%s, %s, rt_short(%s), %s) : -1", l, helper(H_FIND, t, 0), l, k, hashed(key, k, at), at));
  if (b == B_HAS) return temp(&t_bool, fmt("%s >= 0", j));
  char *e = fmt("((struct M%d *)%s->e->p)[%s]", m, l, j), *r = t->k == T_MAP ? temp(n->t, empty(n->t)) : temp(&t_bool, fmt("%s >= 0", j));
  line("if (%s >= 0) {", j);
  if (b == B_GET) line("%s = %s;", r, convert(temp(wide(t->of), load_in(fmt("%s.v", e), t->of)), wide(t->of), n->t, n));
  else {
    char *v = t->k == T_MAP ? looked(fmt("%s.v", e), t->of) : 0, *was = looked(fmt("%s.k", e), key);
    if (v) line("%s = %s;", r, convert(load_in(v, t->of), wide(t->of), n->t, n));
    line("%s.h = 0;", e);
    line("%s->live--;", l);
    if (v) let_go(v, t->of, l, n->kids[0], n);
    let_go(was, key, l, n->kids[0], 0);
  }
  line("}");
  return r;
}
static Node *readable(Node *n);
static char *gen_built(Node *n) {
  Node *first = n->n ? n->kids[0] : 0;
  if (first && !library[n->v - 1].changes) n->kids[0] = readable(first);
  char *v = gen_built_(n);
  if (first) n->kids[0] = first;
  return v;
}
