# Fractal std 0.0.22

A heading is a codespace. Its functions are always called with it: list.length(xs), io.print(s). There is no shorter form.
T, K, V = any type. "or null" = gives null when there is none. IoError = NotFound | Denied | Other(string)

## without a codespace: every type
T clone(x)   void destroy(x)   u64 hash(x)
Order compare(a,b)   enum Order{Less,Equal,Greater}. write one for your own type and it can be sorted: Order compare(Card a,Card b){...}

## io  (effect io)
print(s) print_error(s) (add \n; print_error: stderr)   Result<string,IoError> read_line()   string[] arguments()   string environment(k) or null

## list  (T[])
int length(xs)   push(xs,v)   insert(xs,i,v)   pop(xs) or null   T remove(xs,i)   concatenate(a,b)   flatten(xss)
bool contains(xs,v)   int find(xs,v) or null   reverse(xs)   sum(xs)   minimum(xs) maximum(xs) or null   T[][] chunks(xs,n)
sort(xs) (in place, stable)   sort_by(xs,K(T) key)
pop and remove hand the element to the calling block (M2): it ends there unless stored
u8[] only: u16_le(b,at) u32_le i32_le u64_le ...  _be: big endian

## string
int length(s) (bytes)   string join(string[] parts,string between)   string[] split(s,between)   string[] lines(s)
char[] chars(s)   u8[] bytes(s)   trim(s)   upper(s)   lower(s)   replace(s,from,to)   int find(s,sub) or null
bool contains(s,sub) starts(s,p) ends(s,p)   int parse_int(s) or null   float parse_float(s) or null
string from_chars(cs)   string utf8(u8[] b) or null   u16[] utf16(s)

## char
bool is_letter(c) is_digit(c) is_space(c) (Unicode)   bool is_ascii(c)   upper(c) lower(c)   int code(c)

## map, set  (keep insertion order)
map: length(m)   get(m,k) or null   put(m,k,v)   remove(m,k) or null   bool contains(m,k)   K[] keys(m)   V[] values(m)
set: length(s)   add(s,v)   remove(s,v)   bool contains(s,v)

## math
absolute(x)   power(x,n)   square_root(x) floor(x) ceiling(x) round(x)   bool is_nan(x) is_finite(x)   PI E
minimum(a,b) maximum(a,b) clamp(x,low,high)

## bits  (int)
and(a,b) or(a,b) xor(a,b) not(a) shift_left(a,n) shift_right(a,n)

## file  (effect fs)   paths use / on every OS
Result<string,IoError> read(path)   Result<u8[],IoError> read_bytes(path)   Result<bool,IoError> write(path,s)
Result<string[],IoError> list(dir) (full paths)   bool exists(path) is_file(path)   Result<bool,IoError> delete(path)

## time  (effect time)
Time now()   Duration since(t)   sleep(d)   Duration ms(n)

## foreign  (inside raw only)
Library   CStruct   T zeroed(T)   int size(T)   pointer(x)   load(p)   store(p,v)
u8[] c_string(s)   u16[] wide_string(s)   (zero-terminated)
