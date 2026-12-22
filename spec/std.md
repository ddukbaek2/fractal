# Fractal std 0.0.29

Functions of a value are called on it: names.push("a"). All others with their codespace: io.print(s). There is no other form.
T, K, V = any type. "or null" = gives null when there is none. A heading with a type lists what that type can do.

## every type
T clone()   clone(field:value)   u64 hash()   Comparison compare(other)   destroy(x);
enum Comparison{Less,Equal,Greater}. numbers, char, string and bool have an order. for your own type write compare in it, then it can be sorted:
Comparison compare(Card other){return this.price.compare(other.price);}

## T[]
int length()   push(v)   insert(i,v)   pop() or null   T remove(i)   T[] concatenate(b)   T flatten() (of T[][])
bool contains(v)   int find(v) or null   reverse()   sum()   minimum() maximum() or null   T[][] chunks(n)
sort() (in place, stable)   sort_by(K(T) key)     string[]: string join(between)
pop and remove hand the element to the calling block (M2): it ends there unless stored
char[]: string text()   u8[]: string text() or null, i8 u16_le u16_be i16_ u32_ i32_ u64_ i64_ f32_ f64_ (at)

## string
int length() (bytes)   string[] split(between) (not empty)   string[] lines()   char[] chars()   u8[] bytes()   u16[] utf16()
trim()   upper()   lower()   replace(old,new)   int find(part) or null   bool contains(part) starts(part) ends(part)
int parse_int() or null   float parse_float() or null

## char
bool is_letter() is_digit() is_space() (Unicode) is_ascii()   upper() lower()   int code()   char char.from_code(n)

## Map<K,V>, Set<T>  (keep insertion order)
Map: int length()   V get(k) or null   put(k,v)   V remove(k) or null   bool contains(k)   K[] keys()   V[] values()
Set: int length()   add(v)   remove(v)   bool contains(v)

## Task<R>, Channel<T>  (see K1-K3)
Task: R join()     Channel: send(v)   T receive() or null (closed and empty)   close()

## math
absolute(x)   power(x,n) (n: int)   square_root(x)   int floor(x) ceiling(x) round(x)   bool is_nan(x) is_finite(x)   PI E
minimum(a,b) maximum(a,b) clamp(x,low,high)
sine(x) cosine(x) tangent(x) arc_tangent(y,x)   exponential(x) logarithm(x)

## bits  (int)
and(a,b) or(a,b) xor(a,b) not(a) shift_left(a,n) shift_right(a,n)

## io
print(s) print_error(s) (add \n; print_error: stderr)   Result<string,IoError> read_line()   string[] arguments()   string environment(name) or null

## file   paths use / on every OS
Result<string,IoError> read(path) (UTF-8)   Result<u8[],IoError> read_bytes(path)
Result<bool,IoError> write(path,s) write_bytes(path,b) (make the folders they need)
Result<string[],IoError> list(folder) (full paths, sorted)   bool exists(path) is_file(path)   Result<bool,IoError> delete(path)
enum IoError{NotFound,Denied,End (no more input),Other(string message)}

## time
Time now()   sleep(duration)   Duration seconds(x) milliseconds(n)
Time: Duration elapsed()     Duration: float seconds()   int milliseconds()

## foreign  (in raw{...}, see X1)
foreign.Library   foreign.CStruct   Ptr foreign.pointer(x)   int foreign.size(x) (of a CStruct)
u8[] foreign.c_string(s)   u16[] foreign.wide_string(s)   (with the 0 at the end)
Ptr<T>: T load() (of a CStruct: a copy)   store(v)   Ptr<T> offset(n) (n elements on)   T[] list(n) (a copy)   string text() or null (up to the 0)
