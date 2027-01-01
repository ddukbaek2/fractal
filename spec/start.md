# Fractal 0.0.47

This page is the grammar of Fractal, for the version of the compiler that prints it. Write by this page, not from memory of another language: every situation has one form, and what is not in the grammar is a build error. The compiler corrects nothing.

## Definitions
A program is a set of definitions: structs, enums, functions and constants. Each has a file of its own with its name: `City.fractal`, `read_cities.fractal`, `MAX_ITEMS.fractal`, `main.fractal`. A folder is a codespace: `shop/Order.fractal`. Everything in the project is found by its name, nothing is imported.
```
struct Enemy{
string name;
int hp;
Enemy target;
bool alive(){return this.hp>0;}
void hit(int damage){this.hp-=damage;}
}
struct Boss from Enemy{
int armor;
void hit(int damage){base.hit(damage-this.armor);}
}
enum Shape{Circle(float radius),Square(float side),Point;
float area(){
match(this){
Circle(r){return math.PI*r*r;}
Square(a){return a*a;}
Point{return 0.0;}
}
}
}
int LIMIT=80;
list[string] DAYS=["mon","tue"];
int total(list[int] prices){
sum=0;
for(price in prices){sum+=price;}
return sum;
}
test total([1,2])==3;
int main(){
boss=Boss(name:"Orc",hp:100,armor:5);
boss.hit(15);
enemies=[boss,Enemy(name:"Bat",hp:0)];
names=[enemy.name for enemy in enemies if enemy.alive()];
io.print($"{names.join(",")} {boss.hp} {Shape.Square(2.0).area():F1} {total([LIMIT,DAYS.length()])}");
return 0;
}
```
- The type stands first in fields, parameters, results and constants: `int hp`, `Enemy boss`, `list[string] names`, `map[string,int] counts`. A function without a result is `void`. Every function gives a value: null when it is void, reaches its end or says `return;`. A value that nobody takes is dropped. Every field, constant and statement ends with `;`, every block has `{ }`. There are no comments.
- Types: `int` (64 bits) `float` `bool` `string` `char` `list[T]` `map[K,V]` `set[T]`, and your structs and enums. Types are written `Enemy`, functions and variables `read_cities`, constants `LIMIT`.
- `struct Boss from Enemy{...}` is a copy of all that Enemy has: a new name adds, a known name replaces, `-name;` removes. `base.hit(x)` is the function as Enemy has it. A Boss goes wherever an Enemy is asked for. A function without a body, `int power();`, has to be written by every copy.
- What an object does is a function in its struct, and says `this.` in front of every field and function of its own. What makes an object from something else is a function in a file of its own: `Maze parse_maze(string text)`.
- A function can be given to a function by its name: `int most(list[Enemy] enemies,int(Enemy) key)`, called `most(enemies,Enemy.power)`. There are no functions inside functions, no lambdas, no default arguments.
- `test f(x)==y;` stands behind the last `}` of a definition, in the same file.

## Variables and values
- `x=5;` makes a variable or gives it a new value. A variable is written without a type: `names=[]; counts=map(); seen=set();` what goes in says the types. An empty `[]` needs nothing more, also inside of a list: `this.rows.push([]);`.
- Only a variable for small or very large numbers begins with its type: `u8 u16 u32 u64 i8 i16 i32 i128`: `u32 h=2166136261;` `list[u8] data=[];`. What does not fit is cut. Back to an int: `n=0;n=big/1000;`.
- `x+=1;` counts, and so do `-= *= /= %=`, also in a field or an element: `this.counts[i]+=1;`. There is no `++`. A text gets longer with `s=$"{s}{word}";`. `xs[i]=v;` and `boss.hp=5;` change in place. A map changes with `counts[key]=v;` and `counts[key]+=1;`, and `counts[key]` is null when the key is not there, for `+=` too.
- An object is made with the names of its fields: `Enemy(name:"Bat",hp:9)`. A field that is left out is null. `boss.clone()` and `boss.clone(hp:50)` give a separate one, `b=a;` names the same one.
- A case with values is made without names: `Shape.Circle(2.0)`. Cases are written with their enum, except in the patterns of a match.
- Anything can be null: `if(x==null){...}`. Then x is used like any other value. No type says so: `int number(string s)` can `return null;`.
- Numbers mix: `1.0*a/b` is a float, `7/2` is 3. From float to int: `math.floor(x)`. From text: `text.parse_int()`. From a char: `c.code()`, and back `char.from_code(n)`. There are no casts.
- Text with values in it: `$"{name}: {count+1}"`. This is how texts are joined, `+` is for numbers. `{x:F2}` two digits behind the point, `{n:D3}` 007, `{n:X}` hex, `{s,-12}` and `{n,6}` fill up with spaces to a width in characters, which can be a variable too: `{s,-width}`, `{{ }}` are braces. Characters are `'a'`, in both `\n \t \" \' \\ \u{1F600}`.
- `== != < <= > >= && || !`. `==` compares the contents of everything, texts and lists too.
- Lists: `[a,b]`, `xs[i]`, `xs[a..b]` (without b), `xs[a..]`, `[f(x) for x in xs if c]`, `[0 for i in 0..n]`.
- When an object ends is the work of the compiler. `destroy(x);` ends one early, only where a long running program needs it.

## Statements
```
if(c){...}else if(d){...}else{...}
match(shape){Circle(r){...}Square(a){...}Point{...}}
match(word){"add"|"put"{...}null{...}_{...}}
for(x in xs){...}   for(i in 0..n){...}   for(key in map){value=map[key];...}   for(c in text){...}
while(c){...}   break;   continue;   return x;
```
These are statements and give no value: `if(c){x=a;}else{x=b;}`. Backwards: `for(i in 0..n){j=n-1-i;...}`. A match covers every case, `_` is everything else, `Idle|Run{...}` are two cases. A pattern goes one level deep: `Named(kind){match(kind){...}}`. The variable of a for or a pattern has a name that no variable has there. A variable that every branch gives a value lives on behind it, otherwise it ends with its block: give it a value before.

## What can fail
What fails gives null, and what only does something gives false: `file.read(path)` without such a file, `file.write(path,s)` in a folder that is locked, `parse_int` of a word. `io.error()` is a string that says why the last such call to files, network, programs or JSON failed. Your own functions do the same. There is nothing to catch.
```
struct City{
string name;
int days;
float rain;
float average(){return this.rain/this.days;}
}
list[City] read_cities(string path){
text=file.read(path);
if(text==null){io.print_error($"{path}: {io.error()}");return null;}
cities=map();
number=0;
for(line in text.lines()){
number+=1;
if(line.trim()==""){continue;}
parts=line.split(",");
amount=null;
if(parts.length()==2){amount=parts[1].trim().parse_float();}
if(amount==null){io.print_error($"line {number}: bad line {line}");return null;}
city=cities[parts[0]];
if(city==null){
city=City(name:parts[0],days:0,rain:0.0);
cities[parts[0]]=city;
}
city.days+=1;
city.rain+=amount;
}
return cities.values();
}
int main(){
arguments=io.arguments();
if(arguments.length()==0){io.print_error("which file?");return 2;}
cities=read_cities(arguments[0]);
if(cities==null){return 1;}
cities.sort_by([-city.average() for city in cities]);
for(i in 0..cities.length()){
city=cities[i];
io.print($"{i+1,3}. {city.name,-12}{city.average(),9:F1}");
}
return 0;
}
```
Where the caller has to know the reason give an object that has both: `struct Parsed{int value;string wrong;}`.

## Library
A function of a value is called on it: `xs.push(v)`. All others stand behind their group: `math.floor(x)`. "or null": null when there is none.
```
every type  T clone()  string json()
numbers string char bool  Comparison compare(other)     enum Comparison{Less,Equal,Greater}. a struct that is sorted has its own: Comparison compare(Card other){return this.price.compare(other.price);}
list[T]     int length()  push(v)  insert(i,v)  pop() or null  T remove(i)  list[T] concatenate(b)  bool contains(v)  int find(v) or null
            reverse()  sort()  sort_by(keys)  (both in place, stable)  sum()  minimum() maximum() or null  list[string]: string join(between)  list[char]: string text()
int         7/2 is 3, -7/2 is -3, -7%2 is -1. more than 64 bits go around at the end.  bits.and(a,b) or xor not(a) shift_left(a,n) shift_right(a,n)
string      int length() (bytes. characters: s.chars().length())  char s[i]  s[a..b]  list[string] split(between)  list[string] lines()  list[char] chars()  list[u8] bytes()  trim() trim_start() trim_end() (spaces, tabs, line ends)  trim(" ") trim_end("0") (only these characters)  upper() lower()
            replace(old,new)  int find(part) find(part,start) or null  bool contains(part) starts(part) ends(part)  int parse_int() or null  float parse_float() or null
list[u8]    string text() or null (it is not UTF-8)
pattern     p=Pattern(text:"^[0-9]{1,4}$")  bool p.is_in(s)  Match p.find(s) or null  list[Match] p.find_all(s)  string p.replace(s,new)     Match: list[string] groups (0: all of it)  int start end
char        bool is_letter() is_digit() is_space()  upper() lower()  int code()
map[K,V]    int length()  m[k] or null  m[k]=v;  V remove(k) or null  bool contains(k)  list[K] keys()  list[V] values()   in the order in which keys came in
set[T]      int length()  bool add(v) (false: it was there)  bool remove(v)  bool contains(v)
io          print(s) (a line)  write(s) (without \n)  print_error(s)  string read_line() or null (the end) read_all()  string error() (why it failed)  list[string] arguments()
file        string read(path) or null  list[u8] read_bytes(path) or null  bool write(path,s) append(path,s) delete(path)
            list[string] list(folder) or null (full paths, sorted)  bool exists(path) is_file(path)
math        absolute(x)  power(x,n)  square_root(x)  int floor(x) ceiling(x) round(x) truncate(x)  minimum(a,b) maximum(a,b)  PI
process     exit(code)
```
Exactly:
- `parse_int` takes a sign and the digits 0 to 9. Everything else gives null: `""`, spaces, `1.5`, more than 64 bits. `parse_float` takes `.5` `5.` `1e3` too.
- What a text has to look like is said with a pattern, not with a loop over its characters: `if(!Pattern(text:"^[a-z]+$").is_in(name)){return null;}`. `^` and `$` are for the whole text, without them it may stand anywhere. Its parts come with it: `m=Pattern(text:"^([0-9]{4})-([0-9]{2})$").find(s);if(m==null){return null;}year=m.groups[1].parse_int();`. In a text `\d` is written `\\d`. A pattern that the program puts together is made with `p=pattern.parse($"^{word}$");`, null when it is a wrong one.
- `split` keeps empty parts: `"a,,b,"` has 4, `""` has 1. `lines` ends a line at `\n` or `\r\n`, behind the last one is no empty line.
- `is_digit is_letter is_space` are for all of Unicode. A digit 0 to 9 is `c>='0'&&c<='9'`, its number `c.code()-48`.
- A place outside of a text or list stops the program, also in `xs[a..b]`. `xs[n..]` is empty when n is the length. `xs[a..b]` is a list of its own. `for(i in a..b)` has no round when b<=a.
- `file.read` leaves out a BOM at the start, and bytes that are not UTF-8 become `\u{FFFD}`. Where such a file has to be refused: `data=file.read_bytes(path);text=data.text();`, text is null then, and a BOM stays in it.
- Texts are ordered by the numbers of their characters: `"B"<"a"`. To sort by two things sort by the second one first: `xs.sort_by([x.name for x in xs]);xs.sort_by([-x.size for x in xs]);`.
- A function that gets a list or an object gets the same one: what it changes, the caller sees.
- `{x}` of a float is the shortest text for it, 2.0 is `2`. `{x:F1}` takes the even digit when it is exactly between two, `math.round` goes away from zero.
`fractal language http json` prints all about these parts: coroutine thread channel (code that runs at the same time) process http net window image sound time date random json pattern math bits file foreign (C functions).

## Commands
```
fractal write shop --release <<'END'
struct City{...}
int main(){...}
END
try(){ printf "$1" >t.txt; shift; shop/build/shop "$@"; echo "= $?"; }
try 'Rome,3\nOslo,5\n' t.txt; try 'Rome\n' t.txt; try '' t.txt; try '' none.txt; try ''
```
takes definitions, any number of them one after the other, puts each into its file, checks and tests everything, and builds `shop/build/shop`. Everything that you want to see tried stands behind END in this first command: the usual input, the edges and every error. When it does not build, you see what is wrong and lose nothing; when all that it prints is right, you are finished with one command. With `-- a.txt` in the first line it also runs the program with a.txt. In the folder itself it is `fractal write .`, and `./build/shop`. The same command changes a program: a definition takes the place of the old one, `int City.days;` and `float City.average(){...}` add or replace what is in a struct, `-City.days;` takes it away, `main{x=1;}={x=2;}` replaces a piece of main, `City.average{x=1;}={x=2;}` a piece of a function in a struct. A piece is any words in a row, only those that change, wherever they begin and end: `main{1..n+1}={2..n+1}`, `main{if(n>0){}={if(n>1){}`. Change with this and not with sed: the files have one statement on each line, however you sent them. `orders/` in front of definitions says their folder.
`fractal build shop --release` builds what is in the files. An error names the file, the line and what does not fit the grammar or the types.
