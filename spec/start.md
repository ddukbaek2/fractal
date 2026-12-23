# Fractal 0.0.44

Write what you would write in C#. This page says everything that is different. For every line that is wrong the compiler says what to write instead: write first, then let it check.

## Three programs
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
match(words[0]){
"add"{return Ok(Command.Add(words[1..].join(" ")));}
"done"{
id=try parse_id(words[1]);
return Ok(Command.Done(id));
}
_{return Err($"unknown command {words[0]}");}
}
}

int execute(Command command){
match(command){
Help{io.print("add TEXT, done ID");}
Add(text){io.print($"added {Task(id:1,text:text,tags:[],done:false)}");}
Done(id){io.print($"{id} is done");}
}
return 0;
}

Result<int,string> parse_id(string text){
n=text.parse_int();
if(n==null){return Err($"bad id {text}");}
return Ok(n);
}
test parse_id("12")==Ok(12);
```
```
struct City{
string name;
int days;
float rain;
float[] amounts;
float average(){return this.rain/this.days;}
}

int main(){
match(read_cities("rain.csv")){
Ok(cities){
cities.sort_by([-city.average() for city in cities]);
for(i in 0..cities.length()){
city=cities[i];
io.print($"{i+1,3}. {city.name,-12}{city.average(),9:F1}{city.amounts.maximum(),9:F1}");
}
return 0;
}
Err(message){io.print_error(message);return 1;}
}
}

Result<City[],string> read_cities(string path){
match(file.read(path)){
Ok(all){text=all;}
Err(error){return Err($"cannot read {path}: {error}");}
}
cities=Map();
number=0;
for(line in text.lines()){
number=number+1;
if(line.trim()==""){continue;}
parts=line.split(",");
amount=parts[1].trim().parse_float();
if(amount==null){return Err($"line {number}: bad number {parts[1]}");}
city=cities.get(parts[0]);
if(city==null){
city=City(name:parts[0],days:0,rain:0.0,amounts:[]);
cities.put(parts[0],city);
}
city.days=city.days+1;
city.rain=city.rain+amount;
city.amounts.push(amount);
}
return Ok(cities.values());
}
```
```
string most_words(string text){
word=[];
counts=Map();
for(c in $"{text}\n"){
if((c>='a'&&c<='z')||c=='\''){word.push(c);continue;}
if(word.length()==0){continue;}
name=word.text();
counts[name]=(counts.get(name) ?? 0)+1;
word=[];
}
names=counts.keys();
names.sort();
names.sort_by([-counts.get(x) for x in names]);
top=names[..math.minimum(3,names.length())];
width=[x.length() for x in top].maximum() ?? 0;
lines=[$"{"-".repeat(width)}-------"];
for(x in top){lines.push($"{x,-width} {100.0*counts.get(x)/counts.length(),6:F1}");}
return lines.join("\n");
}
test most_words("")=="-------";
test most_words("it isn't; is it?").lines()[1]=="it      66.7";
```
The most frequent come first there, equal ones in the order of the alphabet: sort_by leaves what is equal as it was. s[i] is a char too.

## What is different
- A variable has no type in front of it and no var: `n=5; names=[]; counts=Map(); seen=Set();`. Fields, parameters and results have one: `int id  float price  string[] names  Map<string,int> counts`. int has 64 bits, float is a double. Only a variable with small numbers gets a type too: `u32 hash=5; u8[] bytes=[];`.
- Objects are made without new, with the names of the fields: `Task(id:1,text:"a",tags:[])`. A field that is left out is null. A case of an enum takes its values in order: `Add("milk")`.
- There are only structs, enums and functions. A struct behaves like a class of C#: two variables can name the same object. `==` compares what is in it.
- Inside a struct always `this.id`, `this.has("x")`. A function that belongs to no object stands on its own: no static, no public, no using. In a big project folders are the namespaces: `float shapes.area(Shape s){...}` goes into shapes/area.fractal, and everybody calls `shapes.area(s)`, or `area(s)` while only one has that name.
- `for(t in tasks){}`, `for(i in 0..10){}` (0 to 9), `while(c){}`, `break`, `continue`.
- Text is only built with `$"{t.id} {t.text,-width} {price,9:F2}"`, never with +. Parts: `s[0..3] s[3..] xs[1..]`.
- Instead of LINQ: `[t.text for t in tasks if t.done]`. There are no lambdas. `tasks.sort()` uses compare, `tasks.sort_by([t.due for t in tasks])` takes one key for each element.
- Instead of switch: `match(x){Add(text){...} Help{...} 5|6{...} "a"{...} null{...} _{...}}`.
- Instead of exceptions: what can fail gives a `Result<T,E>`. match on it, or `x=try f();` hands the Err on to the caller, as a text if the errors there are strings. `file.read(path)` and `file.write(path,text)` give one too.
- A constant is a definition of its own: `int LIMIT=10;`, `string[] DAYS=["mon","tue"];`.
- Memory is freed by itself. No comments. Line ends and spaces mean nothing: leave out the indentation.
- What means the same in C#, JavaScript or Python is put right for you: `int x=5; x++; new Task(id:1); m["k"]; a?b:c; x ?? 0; "a"+b; t=>t.due`, comments.

## The library
A function belongs to a value: `xs.push(v)`. All others stand behind the name of their group: `math.floor(x)`.
```
every type  T clone()  Comparison compare(other)  string json()
T[]         int length()  push(v)  insert(i,v)  pop() or null  T remove(i)  T[] concatenate(b)  bool contains(v)  int find(v) or null
            reverse()  sort()  sort_by(keys)  (both in place, stable)  sum()  minimum() maximum() or null  string[]: string join(between)  char[]: string text()
string      int length()  (bytes)  string[] split(between)  string[] lines()  char[] chars()  trim() trim_start() trim_end()  upper()  lower()
            replace(old,new)  int find(part) find(part,start) or null  bool contains(part) starts(part) ends(part)  int parse_int() or null  float parse_float() or null
char        bool is_letter() is_digit() is_space()  upper() lower()  int code()  char char.from_code(n)
Map<K,V>    int length()  V get(k) or null  put(k,v)  V remove(k) or null  bool contains(k)  K[] keys()  V[] values()   keeps the order in which keys came in
Set<T>      int length()  bool add(v) (false: it was there)  bool remove(v)  bool contains(v)   its members: for(v in seen), [v for v in seen]
io          print(s)  print_error(s)  Result<string,IoError> read_line()  string[] arguments()
file        Result<string,IoError> read(path)  Result<bool,IoError> write(path,s) append(path,s) delete(path)  Result<string[],IoError> list(folder)  bool exists(path)
            enum IoError{NotFound,Denied,End,Other(string message)}
math        absolute(x)  power(x,n)  square_root(x)  int floor(x) ceiling(x) round(x) truncate(x)  minimum(a,b) maximum(a,b)
date        Date date.at(year,month,day)  int days_in_month(year,month)  Date: year month day  add_days(n)  compare(other)  int weekday()  (1 Monday)
```
More about one of these with `fractal language http json`: Task Channel (code that runs at the same time) pattern (regular expressions) process http net window image sound time date random json math bits file foreign (C functions).

## Commands
```
fractal write FOLDER --release -- add milk <<'END'
int main(){...}
struct Task{...}
END
```
does everything at once: puts the definitions into the project, checks them, runs the tests behind them, builds the finished program FOLDER/build/NAME_OF_FOLDER (.exe on Windows) and runs it with `add milk`. It says `built ...` when all is right: nothing has to be built or looked for after that. Any number of definitions, in any order. Each gets its own file. A definition that is there already is replaced; `-parse_id;` deletes it.
For files that you wrote in another way: `fractal build FOLDER --release`, `fractal run FOLDER -- add milk`, `fractal test FOLDER`. When one holds several definitions, each gets its own.

## Now
There is nothing else to read. Write the whole program down at once, straight into the files, and build it. Do not write it in your thoughts first and do not check your lines against this page: the compiler does that in a second, finds every wrong line and says what to write instead. Trying costs less than thinking about it.
