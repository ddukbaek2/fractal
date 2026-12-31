# Fractal keyword table 0.0.47

One situation, one form. Not in this table = not in the language.
No backward compatibility: this table describes this version only.
Memory layout, checks and number widths in registers are the compiler's work. Never write code for them. When an object ends: M1, M2.
[c] = written by the compiler. never write it yourself.

## Commands
fractal check|build|run|test folder   build and test errors name file, line and what to write. run and test build first. --release: fast programs
fractal run folder -- a b             what the program is given: io.arguments()
fractal write folder -- a b <<'END'   takes definitions from its input, any number of them one after the other, puts them into their files, checks and tests everything,
   builds the program (--release: the fast one) and runs it when there is a --. built ... = all is right.  main{x=1;}={x=2;} replaces a piece of the code of main. -twice; deletes it

## Shape of the code
F1 blocks are { }. every statement, field and constant ends with ;  spaces and line ends mean nothing. no comments
F2 write it packed: no indentation, a space only between two words, a new line after each ; { }
   if(boss.hp>80){
   boss.hit(10);
   }
   fractal show prints it indented for people. fractal pack turns any layout into this one
F3 the type comes first: int hp  Enemy boss  list[string] names. only for fields, parameters, results and constants
   a variable NEVER has a type: x=5; names=[]; counts=map();   int x=5; is a build error
F4 name:value  gives a value when building or cloning
F5 types start with a capital letter, functions and variables are snake_case, constants are UPPER_CASE. never abbreviate

## Files and codespaces
C1 one definition per file, with everything that belongs to it inside. path = name, exact case: shop/Order.fractal, shop/total.fractal, shop/MAX_ITEMS.fractal
C2 a folder is a codespace. a struct or enum is one too: what is written in it belongs to it
C3 program entry: main.fractal in the project root: int main(){...}  (exit code). process.exit(2); ends the program at once, in whatever function it stands
C4 [c] first line: use a.b.C,x.y.D;  (dependencies outside std)

## Definitions
D1 struct Name{T a;U b;}          fields first, then what belongs to it: functions, enums, structs, constants
   struct Enemy{
   enum State{Idle,Run}
   int hp;
   State state;
   void hit(int damage){
   this.hp=this.hp-damage;
   }
   }
D2 R name(T p,U q){...}           a function. no result: void name(T p){...}
   it always gives a value: return; and its end give null, and so does every void function. a value that nobody takes is dropped
   what an object does is written in its struct and called on the object: enemy.hit(10). never pass the object as a parameter
   a function without an object stands in its own file: main, calculations, work on several objects, making one from something else: Maze parse_maze(string text)
D3 this                           the object, inside its own functions. always this.hp, this.hit(5): a bare name is a parameter or variable
D4 struct Boss from Enemy{...}    a copy: fields, functions, inner types, everything. from A,B: a copy of both
   a new name adds, a known name replaces, -name; removes. in an enum: ,-Case
   the functions that came along work on Boss and call Boss's own ones
   base.hit(10)  the function as the original has it.  base.Enemy.hit(10)  when two originals have it
   a place for an Enemy (variable, field, element, parameter, result) holds a Boss too: x.hit(10) runs the hit of what is really there
   [boss,slime] is a list of what both are copies of: list[Enemy]. a function takes a list[Boss] as list[Enemy], a field does not: give it [x for x in bosses]
D5 R name(T p);                   without a body in a struct: every copy has to write it. the struct itself cannot be built then
D6 enum Name{Idle,Run=2,Circle(float radius)}   with functions: enum Name{Idle,Run;string label(){...}}
   Name.values()   all its cases in order, where none holds a value.  x.code()   the number of a case: 2
   enum Name from A{New,-Old}   enum Name:u32{...}  fixed number type, for foreign code
D7 from outside, inner names start with their type: Enemy.State.Idle  Order.LIMIT
D8 T NAME=value;                  constant, a list too: list[string] DAYS=["mon","tue"];  it never changes: x=DAYS; is one of your own. fields have no value here
D9 struct Health from int where it>=0{}   an int, string, char... with a condition. `it` = the value. every int that goes to a Health hp is checked there
   there is nothing to build: Enemy(hp:50). read into a variable it is an int again
D10 R(A,B)                        the type of a function in a field or parameter: int(Enemy) key. value = name of a function: Enemy.power
   no lambdas, no functions inside functions, no captures, no decorators or attributes
D11 public                        before a definition: exported to other projects. default: whole project

## Variables (the same for every type, numbers included)
A1 x=value;  new variable, or gives x a new value. it may have another structure (5, then "a")
   if branches leave x with different structures, x cannot be used until assigned again. a Boss and a Slime meet as Enemy
   a variable that every branch of an if or match gives a value lives on behind it. otherwise it ends with the block it was first assigned in
   only where the numbers shall be small it begins with its type: u32 h=2166136261;  list[u8] data=[];  map[string,u8] levels=map();  every value it gets later is cut to that too
   and where they need more than 64 bits: i128 all=1;  a sum or product with an i128 in it is one: math.wide(a)*b%m
   the variable of a for, a pattern or a [..for..] needs a name that no variable has there
A2 b=a;  both name the same thing: b.f=1; is seen through a. b=5; changes only b
A3 b=a.clone();  a separate one, with copies of everything in it.  b=a.clone(hp:50,target:a.target);  with these values instead
A4 x=null;  no value, type stays. any variable, field, element or result can be null. a field left out when building is null
   what may be null is used like everything else: x.hp. compare x==null where null is an answer
A5 destroy(x);  ends the object now (M2): a struct, a list, a map, a set. the value of an enum is a value like a number: it ends with what it is in
A6 x.f=v; xs[i]=v;  change in place, v is worked out before i. fields and parameters keep their declared type
   x+=1; xs[i]-=2; boss.hp*=d; /= %=  the one form to change a number by itself: x+=1; is x=x+1; and the place is worked out once. a statement, it gives no value. no ++. texts: s=$"{s}...";
A7 no casts. mixed numbers compute in the wider type. storing into a smaller type cuts what does not fit

## Lifetime
M1 you never write how long an object lives: the compiler puts the code that ends it into the program. it never ends while something can still refer to it
   so make it, put it in, take it out and return it in any order:  items=[];items.push(Item(name:"pen"));return Shop(items:items);
   what nothing refers to any more ends by itself, mostly at the end of the round of a loop or of the function
   what a list, map or field lets go of ends by itself too, unless other objects were given it as well: then it stays as long as they do
M2 destroy(x) ends x now. every variable, field and element that refers to it is null then. what is in x does not end with it
   needed only for what other objects refer to, in a program that runs for long:  enemy=this.enemies.remove(i);destroy(enemy);
   objects may refer to each other in circles

## Statements
S1 if(c){...}else if(d){...}else{...}   bool only
S2 match(x){PATTERN{...}PATTERN{...}}   must cover all cases. a pattern is
     Circle(radius)          names the values
     Idle|Run                cases without values, numbers, strings, null, joined by |
     _                       everything else. required when the value came from outside
S3 for(x in xs){...}   list, set, map keys (insertion order), characters of a string, range a..b (b excluded), a channel until it is closed and empty
S4 while(c){...}       repeat. while(true){...}: until break or return
S5 break;  continue;   for the loop around it, also from inside a match.  return value;  return;
S6 test f(args)==value;   or   test{x=f(1); x==2;}  whose last statement is a bool. at the end of the file, behind the last } of the function, struct or enum

## Wrong access and failure
E1 index out of range, use of null or of an ended object, integer / 0, a false where: the program stops there
   and reports file and line. certain at build time = build error. never write a check only to avoid this
E2 where c   which values the caller may give. only after a parameter: T p where it>0, or after all: R f(int a,int b)where a<b{...}
   the program stops at the caller. nowhere else: use if
E3 what fails gives null, what only does something gives false: files, network, input, text to read. text=file.read(path);if(text==null){...}
   io.error()  a string: why the last call of the library failed that gave null or false for such a reason. "not found" "not allowed" "the end" or a sentence
   a caller that has to know the reason of your own function gets an object with both: struct Parsed{int value;string wrong;}

## Text
T1 "s"  plain.  $"{name}: {count+1}"  the only way to build text from values, no + for text. {{ }} are literal braces
   every value but a job or channel has a text, packed as in a program: [1,2] {"a":1} Enemy(hp:5,name:"a") Circle(2) Idle null
T2 {x:F2} {x:N0} {x:X8} {x:D3} {x:E3}  2 digits behind the point, thousands apart, hex, filled up with zeros, exponent. same on every machine. {s,-10} {n,6} {s,-width} pad
T3 escapes: \" \' \\ \n \t \r \0 \u{1F600}, also in $"". string is UTF-8 and never changes in place. char is a Unicode scalar

## Values
V1 Name(f:v,g:w)  builds a struct, with the names of its fields.  Circle(2.0)  a case: its values in order, without names.
   Name(..x,f:v)  takes the fields with the same name from an x of another struct
V2 [a,b] []  list. map(), set() empty. element type from first use
   xs[i]  m[key]  the value there. a map gives null when it does not have the key.  xs[i]=v;  m[key]=v;  put one there
   [f(x) for x in xs if c]  the only way to make a list from a loop
V3 xs[i], xs[a..b], xs[a..]  element, slice. s[i] of a string: the char at byte i. inside of a longer character: its rest, which writes nothing and is equal to no other
V4 1, 1_000, 0xFF, 0b1010, -x, 1.0, 1e-9, 'c', true, false, null
V5 == !=  compare contents, for every type, circles too. every type can be a map key, null cannot. floats: IEEE

## Calls
L1 x.f(y)  a function of x.   f(y)  a function of its own.   no default arguments
L2 f, NAME, Type of the project: found by name anywhere. where it is declared never matters
   the same name twice = build error that lists them: write the full codespace: geometry.shape.area(s)
L3 standard library: functions of a value are called on it: xs.push(v) text.split(",") counts.get(word)
   all others with their codespace: io.print(s) math.power(x,2) file.read(path). see std.md
   these codespace names are taken: no folder in the project root may use them

## Concurrency
K1 job=coroutine f(x);   f and what follows take turns, in the same thread, and share their objects. one runs until it waits (await, time.sleep, receive, the network), then the other goes on: so no locks
   job=thread f(x);   f runs at the same time as what follows, on the other processors. it gets copies of what it is given, and await gives a copy of the result: nothing is shared, so no locks
   v=await job;  waits for it and gives what it returned. any function can await: there is no async. type job[R], job[void]
   jobs=[coroutine f(x) for x in xs];results=[await job for job in jobs];   (await job).length()
   coroutine for what waits and works on the same objects: scenes, timers, downloads. thread for long calculations. both are cheap: start one for every connection
K2 f is a function of the project, x.f(y) too. a job that nothing refers to any more is waited for: where the variable, the list or the object that has it ends
   coroutine f(x);  thread f(x);   when nobody needs its end: it belongs to the program, which waits for it before it ends
   job.within(2.0) waits at most 2 seconds: null when the time is over. job.stop(); ends it at its next wait, with all that it started: await gives null
   a coroutine that never waits lets nobody else go on: time.sleep(time.milliseconds(0)); gives the others a turn
   between two waits nobody else changes anything. after a wait another coroutine may have: read the field again. the job of a coroutine cannot be given to a thread
K3 channel[T] sends values between jobs, as copies:  names=channel();job=thread f(names);for(name in names){...}
   channel.send(v) never waits. channel.receive() waits, null when closed and empty. channel.receive(2.0) at most 2 seconds, then null. channel.close() ends it, for the receivers too
   several jobs may send and receive: to wait for several things let them all send into one channel. jobs and channels are not copied: every copy means the same one
   when everything waits, the program stops and says where

## System code
X1 raw{...}   the only place for C functions and pointers. a block like any other: hand results out with return
X2 struct User32 from foreign.Library{   the C functions of a dll, so or dylib, with their C names
   string FILE="user32";
   i32 MessageBoxW(Ptr window,Ptr[u16] text,Ptr[u16] title,u32 type);
   }
   raw{User32.MessageBoxW(null,foreign.pointer(foreign.wide_string("hi")),null,0);}
X3 struct Point from foreign.CStruct{i32 x;i32 y;}   C layout. numbers, bool and Ptr. left out = 0, never null
   a struct inside: write its fields one by one. an array inside: take a list[u8] for the whole struct
X4 types of C: i32 for int, never int. f32 for float, float for double, Ptr[u8] for char*, Ptr[u16] for wchar_t* on Windows, Ptr for void*
X5 foreign.pointer(x)   x: a list of numbers, a CStruct, or a function that C calls back. good while x exists and the list does not grow
   Ptr[T] can be null. a Ptr goes where any Ptr[T] is asked, and the other way round

## Types
int float (64-bit; use these) i128 (whole numbers up to 38 digits) bool char string  list[T] map[K,V] set[T] R(A)
i8 i16 i32 i64 u8 u16 u32 u64 usize isize f32  only for files, foreign code and large lists. Ptr[T] Ptr  only for foreign code

## Operators
+ - * / %  == != < <= > >=  && || !  .. = | _   ( ) groups. integer / truncates toward zero. && and || look at the right side only when it is needed
+ - * wrap around when they overflow. bits are functions: bits.and(a,b)

## Keywords
void struct enum public from if else match for in while break continue return test where it this base raw thread coroutine await true false null
from where test raw base it may be names of variables too   [c] use
