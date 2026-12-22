# Fractal keyword table 0.0.18

One situation, one form. Not in this table = not in the language.
No backward compatibility: this table describes this version only.
[c] = compiler writes it. Never write [c] parts yourself; write the rest.
Memory layout, checks, freeing and number widths in registers are the compiler's work. Never write code for them.

## Files and codespaces
F1 one definition per file. path = name, exact case: shop/order/total.fractal, shop/order/MAX.fractal
F2 every type has its own codespace folder, named in snake_case: cfg/config_error/ConfigError.fractal
   its functions live beside it: geo/square/area.fractal. a recipe is a type too: type HasArea { }
   functions not about one type live in the codespace that uses them
F3 [c] first line: use a.b.C x.y.D  (dependencies outside std). std is never listed
F4 no comments. newline ends a statement, except inside ( ) [ ] and value { }. no semicolons
F5 program entry: main.fractal in the project root: fn main() -> int  (exit code)

## Definitions
D1 fn name(p: T) -> R { ... }  function. no -> R: returns nothing
D2 fn name(p: T) -> R  no body: a requirement. its codespace is a recipe
D3 type Name { f: T, g: U }  schema. fields split by , or newline
D4 type Name = A(T) | B { f: T, g: U } | C  cases that carry data. case names are unqualified
D5 enum Name: u32 { A = 2, B = 15 }  names only. used as Name.A. : u32 and = 2 are optional (int, from 0)
D6 type Name = T where cond  T with a condition. `it` = the value
D7 type Name from A, B { + f: T  - g  = h: U }  copy of one or more originals. one change per line
   every function of A and B works on Name; calls inside them find Name's own functions first
   to replace one, write it in Name's codespace. a copied requirement with no body must be written there
   a function that needs a removed or reshaped field and does not fit = build error where it is called
   same name from two originals = build error: use - or =
D8 NAME: T = expr  compile-time constant
D9 pub  prefix of D1-D8: exported to other projects. default: visible in the whole project
D10 [c] fn name(p: T) -> R with fs net { ... }  effects
D11 fn(A, B) -> R  callable type. a value is the name of a defined fn: sort_by(xs, price). call it as f(x)
    no lambdas, no nested fn, no captures

## Variables (the same for every type, numbers included)
A1 x = expr  new variable, or gives x a new value. the new value may have another structure (5, then "a")
   if branches leave x with different structures, x cannot be used until assigned again
A2 b = a  both name the same thing: b.f = 1 is seen through a. b = 5 changes only b
A3 b = clone(a)  a separate one, with everything a owns
A4 x = null  no value, type stays. any variable, field or element can be null. test with == null
A5 destroy(x)  ends the object and the variable x. destroy(a.f) leaves null in a.f
A6 x.f = v, xs[i] = v  change in place. fields and params keep their declared type
A7 no casts. mixed numbers compute in the wider type. storing into a smaller type cuts what does not fit
A8 [c] x: T = expr  type at first assignment

## Lifetime
M1 every object has one parent: a block or another object. when the parent ends, its children end
M2 returned, or stored in a field or list, an object whose parent is a block gets the new place as parent
   an object that already belongs to an object stays there; the new place only refers to it
M3 no ownership, borrowing, reference counting or garbage collection

## Statements
S1 if c { } else if d { } else { }  bool only. statement, not expression
S2 match v {  statement, not expression. must cover all cases
     A(x) => stmt  one arm per line. no commas
     B { f } => { stmts }  block when more than one statement. may name some fields only
     WM.PAINT | WM.CLOSE => stmt  enum names, literals, null, and | alternatives
     _ => stmt  required for an enum whose number came from outside
   }
S3 for x in xs { }  list, set, map keys (insertion order), str chars, range a..b (b excluded), Chan until closed
S4 for c { }  repeat while c.  for { }  repeat until break or return
S5 break   return expr
S6 test f(args) == value  or  test { stmts  last line: a bool }  after the fn body

## Wrong access and failure
E1 index out of range, use of null or of an ended object, integer / 0, a false where: the program stops there
   and reports file and line. certain at build time = build error. never write a check only to avoid this
E2 where cond  on param: p: T where it > 0. after params: fn f(a: int, b: int) where a < b -> R. on return: -> R where it >= 0
E3 Result<T, E> = Ok(T) | Err(E)  for the outside world only: files, network, input
E4 try expr  gives the Ok value, or returns the Err to the caller.  try expr as Case  returns Err(Case(e))
E5 ignoring a Result = build error

## Text
T1 "s"  plain.  $"{name}: {count}"  the only way to build text from values. {{ }} are literal braces
T2 {x:F2} {x:N0} {x:X8} {x:x} {x:D3} {x:E3}  formats as in C#, same on every machine. {s,-10} {n,6} pad
T3 escapes: \" \' \\ \n \t \r \0 \u{1F600}. str is UTF-8 and never changes in place. char is a Unicode scalar

## Values
V1 Name { f: v, g: w }  schema value.  Name { ..x, f: v }  the other fields from x by name
V2 [a, b], []  list. Map(), Set() empty. element type from first use
   [f(x) for x in xs if c]  the only way to make a list from a loop
V3 xs[i], xs[a..b], xs[a..]  element, slice
V4 1, 1_000, 0xFF, 0b1010, -x, 1.0, 'c', true, null
V5 == !=  compare contents, for every type. every type can be a Map key. floats: IEEE

## Calls
L1 f(x, y)  only call form. no methods, no default args. a callable in a field: g = c.on_evict then g(x)
L2 f(x), NAME, Type are found in: 1. codespace of x's type (then of its originals)  2. current codespace and its parents
   3. std  4. anywhere in the project if exactly one. more than one: write the path: geo.shape.area(s)

## Concurrency
K1 h = spawn f(x)  coroutine. joined when its block ends. hs = [spawn f(x) for x in xs]
K2 join(h) -> R, join_all(hs) -> [R]
K3 Chan<T>  Chan(), send(c, v), recv(c) (null when closed and empty), close(c). cyclic waiting = build error
K4 no locks. two tasks changing one object = build error: clone it or send it

## System code
X1 raw { }  only place for pointers, foreign calls and atomics
X2 type User32 from std.ffi.Library { = name: "user32" }  body-less fns in its codespace are its C functions
X3 type Msg from std.ffi.CStruct { ... }  C layout. sized types only, no null in numbers
X4 a callable given to foreign code, directly or in a CStruct, becomes a C function pointer
X5 Ptr<T>: ptr(x), load(p), store(p, v), null. ptr(list) points at its first element

## Types
int float (64-bit; use these) bool char str  [T] [T; N] Map<K, V> Set<T> fn(A) -> R
i8 i16 i32 i64 u8 u16 u32 u64 usize isize f32  only for files, foreign code and large lists

## Operators
+ - * / %  == != < <= > >=  && || !  ..  ->  =>  :  =  |  _   ( ) groups. integer / truncates toward zero
+ - * wrap around when they overflow. bits are functions: and or xor not shl shr

## Keywords
fn type enum pub from if else match for in break return try as test where it raw spawn true false null
[c] use with
