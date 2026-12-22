# Fractal std 0.0.20

Organised by type codespace. f(x) finds these through the type of x (L2). Never listed in use.
"or null" = gives null when there is none. IoError = NotFound | Denied | Other(string)

## every type
clone(x)   destroy(x)   hash(x): u64

## std.ord.Ord  (recipe)
function compare(a: Ord, b: Ord): Order   enum Order: Less, Equal, Greater
minimum(a, b) maximum(a, b) clamp(x, lo, hi)   numbers, char and string are copies of Ord

## std.list  ([T])
length(xs): int   push(xs, v)   insert(xs, i, v)   pop(xs) or null   remove(xs, i): T   concatenate(a, b)   flatten(xss)
contains(xs, v): bool   find(xs, v): int or null   reverse(xs)   sum(xs)   join(xs, sep): string
sort(xs) (in place, stable)   sort_by(xs, key: function(T): K)   minimum(xs) maximum(xs) or null   chunks(xs, n): [[T]]
pop and remove hand the element to the calling block (M2): it ends there unless stored
[u8] only: u16_le(b, at) u32_le i32_le u64_le ...  _be: big endian

## std.string
length(s): int (bytes)   chars(s): [char]   bytes(s): [u8]   lines(s): [string]   split(s, sep): [string]
trim(s)   upper(s)   lower(s)   replace(s, from, to)   find(s, sub): int or null   contains(s, sub) starts(s, p) ends(s, p): bool
from_chars(cs): string   parse_int(s): int or null   parse_float(s): float or null
utf8(b: [u8]): string or null   utf16(s): [u16]

## std.char
is_letter(c) is_digit(c) is_space(c): bool (Unicode)   is_ascii(c): bool   upper(c) lower(c)   code(c): int

## std.map, std.set  (keep insertion order)
length(m)   get(m, k) or null   put(m, k, v)   remove(m, k) or null   contains(m, k): bool   keys(m)   values(m)
length(s)   add(s, v)   remove(s, v)   contains(s, v): bool

## std.num
absolute(x)   power(x, n)   square_root(x) floor(x) ceiling(x) round(x)   is_nan(x) is_finite(x): bool   PI E
and(a, b) or(a, b) xor(a, b) not(a) shift_left(a, n) shift_right(a, n)

## std.io  (effect io)
print(s) print_error(s) (add \n; print_error: stderr)   read_line(): Result<string, IoError>   arguments(): [string]   environment(k) or null

## std.fs  (effect fs)   paths use / on every OS
read(path): Result<string, IoError>   read_bytes(path): Result<[u8], IoError>   write(path, s): Result<bool, IoError>
list(dir): Result<[string], IoError> (full paths)   exists(path) is_file(path): bool   delete(path): Result<bool, IoError>

## std.time  (effect time)
now(): Time   since(t): Duration   sleep(d)   ms(n): Duration

## std.foreign  (inside raw only)
Library   CStruct   zeroed(T): T   size(T): int   pointer(x)   load(p)   store(p, v)
c_string(s): [u8]   wide_string(s): [u16]   (zero-terminated)
