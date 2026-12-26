# Fractal 0.0.44

Fractal is written like C#: structs with their fields and functions, functions outside of them, `$"{x,-10}{y,8:F2}{n:D2}"`, `a ?? b`, `c ? a : b`, `for(x in xs)`, `[x.name for x in xs if x.age>5]`. Write what you would write in C#: the compiler puts most of what is different right by itself (`foreach`, `var`, `List`, `Dictionary`, `Console.WriteLine`), and where it cannot it names the line and says what to write there.

Five things are not as in C#:
- There are no exceptions. What can fail gives a `Result<T,E>`: `match(file.read(path)){Ok(text){...} Err(error){...}}`, and `x=try f();` hands an Err on to the caller. `return Ok(5);` `return Err("bad id");`
- `text.parse_int()` (all of the text is `[+-]?[0-9]+`, in 64 bits), `map.get(k)` and `list.find(v)` give null when there is nothing.
- `int main(){args=io.arguments(); ... return 0;}` is the program, `io.print(s)` and `io.print_error(s)` write a line.
- An object is made with the names of its fields: `Task(id:1,text:"a")`.
- Recursion is safe hundreds of thousands of levels deep: a parser needs no limit for `((((`, and no test of it.

An enum can hold values: `enum Shape{Circle(float radius),Square(float side),Point}`, `shape=Shape.Circle(2.0);`, `match(shape){Circle(r){...} Square(a){...} Point{...}}`.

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
number+=1;
if(line.trim()==""){continue;}
parts=line.split(",");
amount=parts[1].trim().parse_float();
if(amount==null){return Err($"line {number}: bad number {parts[1]}");}
city=cities.get(parts[0]);
if(city==null){
city=City(name:parts[0],days:0,rain:0.0,amounts:[]);
cities.put(parts[0],city);
}
city.days+=1;
city.rain+=amount;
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
width=[x.chars().length() for x in top].maximum() ?? 0;
lines=[$"{"-".repeat(width)}-------"];
for(x in top){lines.push($"{x,-width} {100.0*counts.get(x)/counts.length(),6:F1}");}
return lines.join("\n");
}
test most_words("")=="-------";
test most_words("it isn't; is it?").lines()[1]=="it      66.7";
```
The most frequent come first there, equal ones in the order of the alphabet: sort_by leaves what is equal as it was. s[i] is a char too, i counts bytes.

## The library
A function belongs to a value: `xs.push(v)`. All others stand behind the name of their group: `math.floor(x)`.
```
every type  T clone()  Comparison compare(other)  string json()
T[]         int length()  push(v)  insert(i,v)  pop() or null  T remove(i)  T[] concatenate(b)  bool contains(v)  int find(v) or null
            reverse()  sort()  sort_by(keys)  (both in place, stable)  sum()  minimum() maximum() or null  string[]: string join(between)  char[]: string text()
int         64 bits with a sign, + - * go around at the end.  `i32 y=x;` and `i32[] cells` hold 32 bits, what is larger goes around.  `i128 x=...;` holds 38 digits: `math.wide(a)*b%m`  -7/2 is -3, -7%2 is -1.  bits.and(a,b)
string      int length()  (bytes. in characters it is s.chars().length(), and `$"{s,-w}"` fills up by characters)  string[] split(between)
            string[] lines()  (ends at \n or \r\n, nothing behind the last end)  char[] chars()  u8[] bytes()  trim() trim(" ") trim_start() trim_end()  upper()  lower()
            replace(old,new)  int find(part) find(part,start) or null  bool contains(part) starts(part) ends(part)  int parse_int() or null  float parse_float() or null
u8[]        string text() or null  (null: it is not UTF-8)  `u8[] data=[]; data.push(65);`
char        bool is_letter() is_digit() is_space()  upper() lower()  int code()  char char.from_code(n)
Map<K,V>    int length()  V get(k) or null  put(k,v)  V remove(k) or null  bool contains(k)  K[] keys()  V[] values()   keeps the order in which keys came in. a field or a parameter says its types: `Map<string,int> counts;`
Set<T>      int length()  bool add(v) (false: it was there)  bool remove(v)  bool contains(v)   its members: for(v in seen), [v for v in seen]
io          print(s)  print_error(s)  Result<string,IoError> read_line()  string[] arguments()
file        Result<string,IoError> read(path)  (what is not UTF-8 becomes \u{FFFD})  Result<u8[],IoError> read_bytes(path)  Result<bool,IoError> write(path,s) append(path,s) (they make the folders they need) delete(path)
            Result<string[],IoError> list(folder) (full paths, sorted)  bool exists(path) is_file(path)
            enum IoError{NotFound,Denied,End,Other(string message)}
math        absolute(x)  power(x,n)  square_root(x)  int floor(x) ceiling(x) round(x) truncate(x)  minimum(a,b) maximum(a,b)
pattern     line=Pattern(@"^([^:]+): ([0-9]+)$");  bool line.is_in(s)  Match line.find(s) or null: m.groups[1] is the first ( )  Match[] find_all(s)  split(s)  replace(s,"$1")
date        Date date.at(year,month,day)  int days_in_month(year,month)  Date: year month day  add_days(n)  compare(other)  int weekday()  (1 Monday)
```
`fractal language` prints this page once more. With names it prints more about them, `fractal language http json`: Task Channel (code that runs at the same time) process http net window image sound time date random json math bits file foreign (C functions).

## Commands
Everything in one command: the program and all that you try with it, also every mistake that has a message.
```
cat > main.fractal <<'END'
int main(){...}
struct Task{...}
END
t(){ echo "== $*"; build/NAME_OF_FOLDER "$@"; echo "=$?"; }
f(){ printf "$1" > f.txt; t f.txt; }
fractal build . --release || exit
printf 'add milk\nadd tea\n' > a.txt; t a.txt; t a.txt 2; t; t nofile
f ''; f 'ad milk\n'; f 'add\n'
```
`fractal build` runs the tests that stand in the code too. Everything may stand in one file, in any order: afterwards each definition has a file of its own, without indentation. The program is build/NAME_OF_FOLDER (.exe on Windows).
In a program that is there already, `wc -c *.fractal` shows the definitions, one in each file; read those that matter for the change. Then again one command with everything: the change, the build and all that you try. A whole function, a new one, a field:
```
fractal write . --release <<'END' || exit
string Parser.next(){...}
int Parser.line;
-Parser.done;
END
t(){ ... }
t a.txt; t b.txt 2; t
```
puts one function of the struct Parser in the place of the old one or adds it, adds a field, takes a function or field away, and builds. A few lines in a long function: change them in its file, then `fractal build . --release || exit` and the tests behind it.

## Now
There is nothing else to read. Write the whole program down at once and let it run with all your tests in the same command. Do not write it in your thoughts first and do not check your lines against this page: the compiler does that in a second, finds every wrong line and says what to write instead. Trying costs less than thinking about it.
