# Fractal keyword table 0.0.22

One situation, one form. Not in this table = not in the language.
No backward compatibility: this table describes this version only.
Memory layout, checks, freeing and number widths in registers are the compiler's work. Never write code for them.
[c] = written by the compiler. never write it yourself.

## Shape of the code
F1 blocks are { }. every statement, field and constant ends with ;  spaces and line ends mean nothing. no comments
F2 write it packed: no indentation, a space only between two words, a new line after each ; { }
   if(boss.hp>80){
   hit(boss,10);
   }
   fractal show prints it indented for people. fractal pack turns any layout into this one
F3 the type comes first: int hp  Enemy boss  string[] names. only for fields, parameters, results and constants
   a variable has no type in front: x=5;
F4 name:value  gives a value when building a struct
F5 types start with a capital letter, functions and variables are snake_case, constants are UPPER_CASE. never abbreviate

## Files and codespaces
C1 one definition per file. path = name, exact case: shop/order/total.fractal, shop/order/MAX_ITEMS.fractal
C2 every struct and enum has its own codespace folder in snake_case: config/config_error/ConfigError.fractal
   its functions live beside it: shape/square/area.fractal. other functions live in the codespace that uses them
C3 program entry: main.fractal in the project root: int main(){...}  (exit code)
C4 [c] first line: use a.b.C,x.y.D;  (dependencies outside std)

## Definitions
D1 R name(T p,U q){...}           no result: void name(T p){...}
D2 R name(T p);                   without a body: a requirement. its codespace is a recipe
D3 struct Name{T a;U b;}
D4 struct Name from A,B{...}      a copy. a new name adds a field, a known name changes it, -name; removes it
   every function of A and B works on Name; calls inside them find Name's own functions first
   to replace one, write it with Name as its first parameter. a function that does not fit = build error where it is called
D5 struct Name from int where it>=0{}   a copy with a condition. `it` = the value
D6 enum Name{Idle,Run=2,Circle(float radius)}   enum Name:u32{...}  fixed number type, for foreign code
D7 T NAME=value;                  compile-time constant
D8 public                           before a definition: exported to other projects. default: whole project
D9 R(A,B)                         the type of a function in a variable or parameter: int(Enemy) key. value = name of a defined function
   no lambdas, no nested functions, no captures

## Variables (the same for every type, numbers included)
A1 x=value;  new variable, or gives x a new value. it may have another structure (5, then "a")
   if branches leave x with different structures, x cannot be used until assigned again
   a variable ends with the block it was first assigned in
A2 b=a;  both name the same thing: b.f=1; is seen through a. b=5; changes only b
A3 b=clone(a);  a separate one, with everything a owns
A4 x=null;  no value, type stays. any variable, field or element can be null. a field left out when building is null
A5 destroy(x);  ends the object and the variable x. destroy(a.f); leaves null in a.f
A6 x.f=v; xs[i]=v;  change in place. no += or ++: x=x+1;. fields and parameters keep their declared type
A7 no casts. mixed numbers compute in the wider type. storing into a smaller type cuts what does not fit

## Lifetime
M1 every object has one parent: a block or another object. when the parent ends, its children end
M2 returned, or stored in a field or list, an object whose parent is a block gets the new place as parent
   an object that already belongs to an object stays there; the new place only refers to it
M3 no ownership, borrowing, reference counting or garbage collection

## Statements
S1 if(c){...}else if(d){...}else{...}   bool only
S2 match(x){PATTERN{...}PATTERN{...}}   must cover all cases. a pattern is
     Circle(radius)          names the fields
     State.Idle|State.Run    enum names, numbers, strings, null, joined by |
     _                       everything else. required when the value came from outside
S3 for(x in xs){...}   list, set, map keys (insertion order), characters of a string, range a..b (b excluded), Chan until closed
S4 while(c){...}       repeat. while(true){...}: until break or return
S5 break;   return value;
S6 test f(args)==value;   or   test{...}  whose last statement is a bool. after the function in the same file

## Wrong access and failure
E1 index out of range, use of null or of an ended object, integer / 0, a false where: the program stops there
   and reports file and line. certain at build time = build error. never write a check only to avoid this
E2 where c   after a parameter: T p where it>0. after all: R f(int a,int b)where a<b{...}
E3 Result<T,E> = Ok(T) or Err(E)   for the outside world only: files, network, input
E4 try f(x)   gives the Ok value, or returns the Err to the caller.  try f(x) as Case   returns Err(Case(e))
E5 ignoring a Result = build error

## Text
T1 "s"  plain.  $"{name}: {count}"  the only way to build text from values. {{ }} are literal braces
T2 {x:F2} {x:N0} {x:X8} {x:D3} {x:E3}  formats as in C#, same on every machine. {s,-10} {n,6} pad
T3 escapes: \" \' \\ \n \t \r \0 \u{1F600}. string is UTF-8 and never changes in place. char is a Unicode scalar

## Values
V1 Name(f:v,g:w)  builds a struct or case.  Name(..x,f:v)  takes the other fields from x by name
V2 [a,b] []  list. Map(), Set() empty. element type from first use
   [f(x) for x in xs if c]  the only way to make a list from a loop
V3 xs[i], xs[a..b], xs[a..]  element, slice
V4 1, 1_000, 0xFF, 0b1010, -x, 1.0, 'c', true, false, null
V5 == !=  compare contents, for every type. every type can be a Map key. floats: IEEE

## Calls
L1 f(x,y)  only call form. no methods, no default arguments
L2 f(x), NAME, Type of the project: found by name anywhere. where it is declared never matters
   functions may share a name when their first parameters differ: x's type chooses, then its originals
   the same name twice = build error that lists them: write the full codespace: geometry.shape.area(s)
L3 standard library: always with its codespace: list.length(xs)  math.power(x,2)  io.print(s). see std.md
   so your own names never collide with it. these codespace names are taken: no folder in the project root may use them

## Concurrency
K1 h=spawn f(x);  coroutine. joined when its block ends.  R join(h)  R[] join_all(hs)
K2 Chan<T>  Chan(), send(c,v), receive(c) (null when closed and empty), close(c). cyclic waiting = build error
K3 no locks. two tasks changing one object = build error: clone it or send it

## System code
X1 raw{...}   the only place for pointers, foreign calls and atomics
X2 struct User32 from foreign.Library where it.name=="user32"{}   bodyless functions beside it are its C functions
X3 struct Msg from foreign.CStruct{...}   C layout. sized types only, no null in numbers
X4 a function given to foreign code, directly or in a CStruct, becomes a C function pointer
X5 Ptr<T>: pointer(x), load(p), store(p, v), null

## Types
int float (64-bit; use these) bool char string  T[] Map<K,V> Set<T> R(A)
i8 i16 i32 i64 u8 u16 u32 u64 usize isize f32  only for files, foreign code and large lists

## Operators
+ - * / %  == != < <= > >=  && || !  .. = | _   ( ) groups. integer / truncates toward zero
+ - * wrap around when they overflow. bits are functions: bits.and(a,b)

## Keywords
void struct enum public from if else match for in while break return try as test where it raw spawn true false null
[c] use
