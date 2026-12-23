# Fractal 0.0.38

Write what you would write in C#. This page says everything that is different. For every line that is wrong the compiler says what to write instead: write first, then let it check.

## A program
```
struct Task{
int id;
string text;
string[] tags;
bool done;
bool has(string tag){return this.tags.contains(tag);}
Comparison compare(Task other){return this.id.compare(other.id);}
}
enum Command{Help,Add(string text),Done(int id)}

int main(){
words=io.arguments();
match(parse_command(words)){
Ok(command){return execute(command);}
Err(message){io.print_error(message);return 1;}
}
}

Result<Command,string> parse_command(string[] words){
if(words.length()==0){return Ok(Command.Help);}
if(words[0]=="done"){
id=try parse_id(words[1]);
return Ok(Command.Done(id));
}
return Err($"unknown command {words[0]}");
}

Result<int,string> parse_id(string text){
n=text.parse_int();
if(n==null){return Err($"bad id {text}");}
return Ok(n);
}
test parse_id("12")==Ok(12);
```

## What is different
- A variable has no type in front of it and no var: `n=5; names=[]; counts=Map(); seen=Set();`. Fields, parameters and results have one: `int id  float price  string[] names  Map<string,int> counts`. int has 64 bits, float is a double.
- Objects are made without new, with the names of the fields: `Task(id:1,text:"a",tags:[])`. A field that is left out is null. A case of an enum takes its values in order: `Add("milk")`.
- There are only structs, enums and functions. A struct behaves like a class of C#: two variables can name the same object. `==` compares what is in it.
- Inside a struct always `this.id`, `this.has("x")`. A function that belongs to no object stands on its own: no static, no public, no namespace, no using.
- `for(t in tasks){}`, `for(i in 0..10){}` (0 to 9), `while(c){}`, `break`. No continue, no ++ and no +=: `i=i+1;`. No `?:`, no `??`: use if.
- Text is only built with `$"{t.id} {t.text,-10} {price:F2}"`, never with +. Parts: `s[0..3] s[3..] xs[1..]`.
- Instead of LINQ: `[t.text for t in tasks if t.done]`. There are no lambdas. `tasks.sort()` uses compare, `tasks.sort_by(Task.key)` a function of the struct that gives the key.
- Instead of switch: `match(x){Add(text){...} Help{...} 5|6{...} "a"{...} null{...} _{...}}`.
- Instead of exceptions: what can fail gives a `Result<T,E>`. match on it, or `x=try f();` hands the Err on to the caller. `file.read(path)` and `file.write(path,text)` give one too.
- A constant is a definition of its own: `int LIMIT=10;`, `string[] DAYS=["mon","tue"];`.
- Memory is freed by itself. No comments. Line ends and spaces mean nothing: leave out the indentation.

## The library
A function belongs to a value: `xs.push(v)`. All others stand behind the name of their group: `math.floor(x)`.
```
every type  T clone()  Comparison compare(other)  string json()
T[]         int length()  push(v)  insert(i,v)  pop() or null  T remove(i)  T[] concatenate(b)  bool contains(v)  int find(v) or null
            reverse()  sort()  sort_by(key)  (both in place, stable)  sum()  minimum() maximum() or null  string[]: string join(between)  char[]: string text()
string      int length()  (bytes)  string[] split(between)  string[] lines()  char[] chars()  trim() trim_start() trim_end()  upper()  lower()
            replace(old,new)  int find(part) or null  bool contains(part) starts(part) ends(part)  int parse_int() or null  float parse_float() or null
char        bool is_letter() is_digit() is_space()  upper() lower()  int code()  char char.from_code(n)
Map<K,V>    int length()  V get(k) or null  put(k,v)  V remove(k) or null  bool contains(k)  K[] keys()  V[] values()   keeps the order in which keys came in
Set<T>      int length()  add(v)  remove(v)  bool contains(v)
io          print(s)  print_error(s)  Result<string,IoError> read_line()  string[] arguments()
file        Result<string,IoError> read(path)  Result<bool,IoError> write(path,s) append(path,s) delete(path)  Result<string[],IoError> list(folder)  bool exists(path)
            enum IoError{NotFound,Denied,End,Other(string message)}
math        absolute(x)  power(x,n)  square_root(x)  int floor(x) ceiling(x) round(x)  minimum(a,b) maximum(a,b)
date        Date date.at(year,month,day)  int days_in_month(year,month)  Date: year month day  add_days(n)  compare(other)  int weekday()  (1 Monday)
```
More about one of these with `fractal language http json`: Task Channel (code that runs at the same time) pattern (regular expressions) process http net window image sound time date random json math bits file foreign (C functions).

## Commands
```
fractal write FOLDER -- add milk <<'END'
int main(){...}
struct Task{...}
END
```
puts the definitions into the project, checks them, runs the tests behind them and then the program with `add milk`. Any number at once, in any order. Each gets its own file. A definition that is there already is replaced; `-parse_id;` deletes it.
`fractal run FOLDER -- add milk`, `fractal test FOLDER` for files that you wrote in another way: when one holds several definitions, each gets its own.
`fractal build FOLDER --release` makes the fast program: FOLDER/build/NAME_OF_FOLDER.exe
