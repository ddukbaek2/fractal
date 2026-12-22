# Fractal std 0.0.21

Organised by type codespace. f(x) finds these through the type of x (L2). Never listed in use.
T, K, V = any type. "or null" = gives null when there is none. IoError = NotFound | Denied | Other(string)

## every type
T clone(x)   void destroy(x)   u64 hash(x)

## std.ord.Ord  (recipe)
Order compare(Ord a,Ord b);   enum Order{Less,Equal,Greater}
minimum(a,b) maximum(a,b) clamp(x,lo,hi)   numbers, char and string are copies of Ord

## std.list  (T[])
int length(xs)   push(xs,v)   insert(xs,i,v)   pop(xs) or null   T remove(xs,i)   concatenate(a,b)   flatten(xss)
bool contains(xs,v)   int find(xs,v) or null   reverse(xs)   sum(xs)   string join(xs,sep)
sort(xs) (in place, stable)   sort_by(xs,K(T) key)   minimum(xs) maximum(xs) or null   T[][] chunks(xs,n)
pop and remove hand the element to the calling block (M2): it ends there unless stored
u8[] only: u16_le(b,at) u32_le i32_le u64_le ...  _be: big endian

## std.string
int length(s) (bytes)   char[] chars(s)   u8[] bytes(s)   string[] lines(s)   string[] split(s,sep)
trim(s)   upper(s)   lower(s)   replace(s,from,to)   int find(s,sub) or null   bool contains(s,sub) starts(s,p) ends(s,p)
string from_chars(cs)   int parse_int(s) or null   float parse_float(s) or null
string utf8(u8[] b) or null   u16[] utf16(s)

## std.char
bool is_letter(c) is_digit(c) is_space(c) (Unicode)   bool is_ascii(c)   upper(c) lower(c)   int code(c)

## std.map, std.set  (keep insertion order)
length(m)   get(m,k) or null   put(m,k,v)   remove(m,k) or null   bool contains(m,k)   K[] keys(m)   V[] values(m)
length(s)   add(s,v)   remove(s,v)   bool contains(s,v)

## std.num
absolute(x)   power(x,n)   square_root(x) floor(x) ceiling(x) round(x)   bool is_nan(x) is_finite(x)   PI E
and(a,b) or(a,b) xor(a,b) not(a) shift_left(a,n) shift_right(a,n)

## std.io  (effect io)
print(s) print_error(s) (add \n; print_error: stderr)   Result<string,IoError> read_line()   string[] arguments()   string environment(k) or null

## std.fs  (effect fs)   paths use / on every OS
Result<string,IoError> read(path)   Result<u8[],IoError> read_bytes(path)   Result<bool,IoError> write(path,s)
Result<string[],IoError> list(dir) (full paths)   bool exists(path) is_file(path)   Result<bool,IoError> delete(path)

## std.time  (effect time)
Time now()   Duration since(t)   sleep(d)   Duration ms(n)

## std.foreign  (inside raw only)
Library   CStruct   T zeroed(T)   int size(T)   pointer(x)   load(p)   store(p,v)
u8[] c_string(s)   u16[] wide_string(s)   (zero-terminated)
