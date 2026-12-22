# Fractal std 0.0.18

Organised by type codespace. f(x) finds these through the type of x (L2). Never listed in use.
"or null" = gives null when there is none. IoError = NotFound | Denied | Other(str)

## every type
clone(x)   destroy(x)   hash(x) -> u64

## std.ord.Ord  (recipe)
fn cmp(a: Ord, b: Ord) -> Order   enum Order { Less, Equal, Greater }
min(a, b) max(a, b) clamp(x, lo, hi)   numbers, char and str are copies of Ord

## std.list  ([T])
len(xs) -> int   push(xs, v)   insert(xs, i, v)   pop(xs) or null   remove(xs, i) -> T   concat(a, b)   flatten(xss)
has(xs, v) -> bool   find(xs, v) -> int or null   reverse(xs)   sum(xs)   join(xs, sep) -> str
sort(xs) (in place, stable)   sort_by(xs, key: fn(T) -> K)   min(xs) max(xs) or null   chunks(xs, n) -> [[T]]
pop and remove hand the element to the calling block (M2): it ends there unless stored
[u8] only: u16_le(b, at) u32_le i32_le u64_le ...  _be: big endian

## std.str
len(s) -> int (bytes)   chars(s) -> [char]   bytes(s) -> [u8]   lines(s) -> [str]   split(s, sep) -> [str]
trim(s)   upper(s)   lower(s)   replace(s, from, to)   find(s, sub) -> int or null   has(s, sub) starts(s, p) ends(s, p) -> bool
from_chars(cs) -> str   parse_int(s) -> int or null   parse_float(s) -> float or null
utf8(b: [u8]) -> str or null   utf16(s) -> [u16]

## std.char
is_letter(c) is_digit(c) is_space(c) -> bool (Unicode)   is_ascii(c) -> bool   upper(c) lower(c)   code(c) -> int

## std.map, std.set  (keep insertion order)
len(m)   get(m, k) or null   put(m, k, v)   remove(m, k) or null   has(m, k) -> bool   keys(m)   values(m)
len(s)   add(s, v)   remove(s, v)   has(s, v) -> bool

## std.num
abs(x)   pow(x, n)   sqrt(x) floor(x) ceil(x) round(x)   is_nan(x) is_finite(x) -> bool   PI E
and(a, b) or(a, b) xor(a, b) not(a) shl(a, n) shr(a, n)

## std.io  (effect io)
print(s) eprint(s) (add \n; eprint: stderr)   read_line() -> Result<str, IoError>   args() -> [str]   env(k) or null

## std.fs  (effect fs)   paths use / on every OS
read(path) -> Result<str, IoError>   read_bytes(path) -> Result<[u8], IoError>   write(path, s) -> Result<(), IoError>
list(dir) -> Result<[str], IoError> (full paths)   exists(path) is_file(path) -> bool   delete(path) -> Result<(), IoError>

## std.time  (effect time)
now() -> Time   since(t) -> Duration   sleep(d)   ms(n) -> Duration

## std.ffi  (inside raw only)
Library { name: str }   CStruct   zeroed(T) -> T   size(T) -> int   ptr(x)   load(p)   store(p, v)
cstr(s) -> [u8]   wstr(s) -> [u16]   (zero-terminated)
