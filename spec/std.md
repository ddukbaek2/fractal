# Fractal std 0.0.44

Functions of a value are called on it: names.push("a"). All others with the heading they stand under, in small letters: Date now() under "date" is date.now(). There is no other form.
T, K, V = any type. "or null" = gives null when there is none. A heading with a type lists what that type can do.

## every type
T clone()   clone(field:value)   u64 hash()   Comparison compare(other)   destroy(x);
enum Comparison{Less,Equal,Greater}. numbers, char, string and bool have an order. for your own type write compare in it, then it can be sorted:
Comparison compare(Card other){return this.price.compare(other.price);}

## T[]
int length()   push(v)   insert(i,v)   pop() or null   T remove(i)   T[] concatenate(b)   T flatten() (of T[][])
bool contains(v)   int find(v) find_last(v) or null   reverse()   sum()   minimum() maximum() or null   T[][] chunks(n)   T[] distinct() (each value once)
sort() (in place, stable)   sort_by(K[] keys): cards.sort_by([card.price for card in cards])     string[]: string join(between)
char[]: string text()   u8[]: string text() or null, i8 u16_le u16_be i16_ u32_ i32_ u64_ i64_ f32_ f64_ (at)
   string hex() base64()   u8[] sha256() hmac_sha256(u8[] key)     text.bytes().sha256().hex()
   u8[] gzip() zlib()   Result<u8[],string> from_gzip() from_zlib()   int crc32()
   zip archives are a Map of path and content: u8[] files.zip()   Result<Map<string,u8[]>,string> from_zip()

## string
int length() (bytes)   char s[i] the one at byte i   s[a..b] the part from byte a to before b (places as find gives them)   string[] split(between) (not empty)   string[] lines()   char[] chars()   u8[] bytes()   u16[] utf16()
trim() trim_start() trim_end()   trim(" \t") trim_start("0") trim_end("0") these characters only   upper()   lower()   replace(old,new)   int find(part) find(part,start) find_last(part) or null   bool contains(part) starts(part) ends(part)
int parse_int() or null   i128 parse_i128() or null   float parse_float() or null   u8[] from_hex() or null   from_base64() or null (- and _ too)

## pattern   (regular expressions as in RE2: Unicode, linear time, no lookaround, no backreferences)
date=Pattern(text:"(?<year>\\d{4})-(\\d\\d)");   wrong ones are build errors. any other text: Result<Pattern,string> pattern.parse(text)
Pattern: bool is_in(text)   Match find(text) or null   Match[] find_all(text)   string[] split(text)   string replace(text,"$2 ${year} $$")
Match: int start end (bytes)   string[] groups (0: all of it. "": also what took no part)   string named("year")

## char
bool is_letter() is_digit() is_space() (Unicode) is_ascii()   upper() lower()   int code()   char char.from_code(n)

## Map<K,V>, Set<T>  (keep insertion order)
Map: int length()   V get(k) or null   put(k,v)   V remove(k) or null   bool contains(k)   K[] keys()   V[] values()
Set: int length()   bool add(v) (false: it was there)   bool remove(v)   bool contains(v)   a new one: a.union(b) a.intersection(b) a.difference(b)

## Task<R>, Channel<T>  (see K1-K3)
Task: R join()   R join(seconds) or null   stop()     Channel: send(v)   T receive() or null (closed and empty)   receive(seconds) or null   close()

## math
absolute(x)   power(x,n)   square_root(x)   int floor(x) ceiling(x) round(x) (2.5 becomes 3) round_even(x) (2.5 becomes 2, as Math.Round in C#) truncate(x)   bool is_nan(x) is_finite(x)   PI E   i128 wide(x) (the same number: math.wide(a)*b%m)
minimum(a,b) maximum(a,b) clamp(x,low,high)
sine(x) cosine(x) tangent(x) arc_tangent(y,x)   exponential(x) logarithm(x)

## bits  (int)
and(a,b) or(a,b) xor(a,b) not(a) shift_left(a,n) shift_right_signed(a,n) (a>>n in C#: the sign stays) shift_right(a,n) (0 comes in from the left, also when a<0)

## io
print(s) print_error(s) (add \n; print_error: stderr)   write(s) (no \n) write_bytes(u8[])   Result<string,IoError> read_line() read_all()   string[] arguments()   string environment(name) or null

## file   paths use / on every OS
Result<string,IoError> read(path) (UTF-8. bytes that are no text become \u{FFFD})   Result<u8[],IoError> read_bytes(path)
Result<bool,IoError> write(path,s) write_bytes(path,b) append(path,s) (they make the folders they need)
Result<string[],IoError> list(folder) (full paths, sorted)   the same type: list_all(folder) (every file in it and in the folders below)
string current() (the folder that the program was started in)   bool exists(path) is_file(path)   int size(path) or null (bytes)   Date changed(path) or null
Result<bool,IoError> copy(path,to) move(path,to) (a file. move also takes a folder) delete(path) (a file or an empty folder) delete_all(folder) (with everything in it): all four give a Result
string temporary()   a path that is free, for a file or folder of your own. delete it at the end
enum IoError{NotFound,Denied,End (no more input),Other(string message)}

## process
Result<Finished,IoError> run(program,arguments)   process.run("git",["status","--short"]) waits for it. a program that ends with an error is Ok too: see code
Command(program:"git",arguments:["log"],folder:"../x",timeout:time.seconds(60)).run()   the same with more to say:
Command: string program   string[] arguments   string folder (where it runs)   string input (what it reads)   Map<string,string> environment (more variables)   Duration timeout (then it is stopped: Err)
Finished: int code   string output   string errors
every argument arrives as it is: never quote. there is no shell: for pipes and * write process.run("sh",["-c",line])
Result<Running,IoError> start()   of a Command, instead of run(): goes on at once
Running: Result<string,IoError> read_line() (output and errors as they come, IoError.End at the end)   Result<bool,IoError> send(text) (to its input)   end_input()
   int wait() (its code)   stop()   a Running that nothing refers to any more is stopped
Platform platform()   enum Platform{Windows,Linux,Mac}   exit(code)   ends the program at once, in whatever function it stands

## http   (https too: it uses the program curl of the system)
Result<Response,IoError> get(url)   for the rest build a Request: Request(method:"POST",url:url,type:"application/json",body:order.json()).send()
Request: string method url type body   u8[] bytes (instead of body)   Map<string,string> headers   Duration timeout (5 minutes when left out)
Response: int status   string type   Map<string,string> headers (names in lower case. several set-cookie: one per line)   string body ("" when it is not text)   u8[] bytes (always there)
a status like 404 is Ok too: look at status. redirects are followed. gzip is done for you, in answer too
Result<Incoming,IoError> start()   of a Request, instead of send(): the answer is read while it comes
Incoming: int status   string type   headers as above   Result<string,IoError> read_line() (IoError.End at the end)   Result<u8[],IoError> receive() waits for some bytes, [] at the end
Result<Server,IoError> listen(port) (for this computer) listen_public(port) (for others too)
Server: Request next() waits for one   int port (after listen(0): the free one it took)   int body_limit (64 MB)   it runs as long as something refers to it
a Request that came has its method, url, headers, body and bytes, and: string path() (decoded, without ?...)   Map<string,string> query()   answer(response) once
server=try http.listen(8080);
while(true){request=server.next();
if(request.path()=="/orders"){request.answer(Response(type:"application/json",body:orders.json()));}else{request.answer(Response(status:404));}}
Response(body:"hi") is 200 and text/plain. a slow answer: spawn reply(request);
Outgoing start_answer(response)   of a request, instead of answer: it goes out in parts, and is complete when nothing refers to the Outgoing any more
going=request.start_answer(Response(type:"text/event-stream"));try going.send($"data: {x.json()}\n\n");   Result<bool,IoError> send(text) send_bytes(bytes): Err when the other side is gone
string encode(text) decode(text): %20 in a url
WebSocket: in the server Result<WebSocket,IoError> request.accept()   from here to a server: Result<WebSocket,IoError> Request(url:"ws://localhost:8080/live").connect() (no wss)
WebSocket: Result<bool,IoError> send(text) send_bytes(bytes)   Result<Message,IoError> receive() waits for one, IoError.End when the other side closed   close()   one task can receive while another one sends
Message: string body ("" when it came as bytes) u8[] bytes (always there)

## net   (TCP)
Result<Connection,IoError> connect(host,port)   Result<Listener,IoError> listen(port) listen_public(port), as in http. port 0: any free one
Listener: int port   Result<Connection,IoError> accept() waits for one   close()
Connection: Result<bool,IoError> send(text) send_bytes(bytes)   Result<string,IoError> read_line() (without \n, IoError.End at the end)   Result<u8[],IoError> receive() waits for some bytes, [] at the end   string address()   close(), also done when it ends

## window   (Windows only so far: elsewhere open() is an Err)
screen=try Window(title:"Game",width:640,height:480,frames:60).open();
while(true){match(screen.next()){Event.Frame{draw(screen);}KeyDown(key){if(key==Key.Escape){return Ok(true);}}Event.Close{return Ok(true);}_{}}}
a Window is an Image (see image) that is shown after each Frame: draw all of it there. next() waits for the next event. there are no callbacks
frames: so many Frame events in a second, for what moves by itself. left out: a Frame only comes after another event
fixed:true   width and height stay, a larger window shows it larger. left out: width and height change with the window, see Resize
enum Event{Frame,KeyDown(Key key),KeyUp(Key key),Text(string text) (what was typed, any language),MouseDown(Key button,int x,int y),MouseUp(Key button,int x,int y),MouseMove(int x,int y),Wheel(int lines),Resize,Close}
enum Key{A..Z,Digit0..Digit9,F1..F12,Left,Right,Up,Down,Enter,Escape,Space,Tab,Backspace,Delete,...,MouseLeft,MouseRight,MouseMiddle}   bool screen.is_down(key)
Result<bool,IoError> copy(text)   string paste() (clipboard)   caret(x,y,font,color): where text is typed   close()

## image
Image: int width height   u32[] pixels (row after row)   a color is 0xRRGGBB. a byte in front makes it see-through: 0x80FF0000 is half red, 0xFF000000 nothing
fill(color)   rectangle(x,y,width,height,color)   circle(x,y,radius,color)   line(x,y,to_x,to_y,width,color)   image(other,x,y,width,height)
text(text,x,y,font,color)   int text_width(text,font) text_height(font)   Font(name:"Segoe UI",size:16,bold:true): only size must be there. text needs Windows so far
Result<Image,IoError> image.read(path) (PNG, BMP)   Image image.empty(width,height) (see-through)   Image part(x,y,width,height)   Result<bool,IoError> write(path) (PNG)

## sound
Result<Sound,IoError> sound.read(path) (WAV)   Sound: play() (goes on at once, also several times over itself) repeat() stop()

## time
Time now()   sleep(duration)   Duration seconds(x) milliseconds(n)
Time: Duration elapsed()     Duration: float seconds()   int milliseconds()

## date
Date now() (local time)   Date at(year,month,day) (0:00 UTC)   Date from_unix(seconds)   Date parse(text) or null (ISO 8601)   int days_in_month(year,month)
Date: int year month day hour minute second nanosecond offset (minutes from UTC)   a.compare(b), dates.sort(): by the moment
string text() (2026-12-31T23:59:59+09:00, also $"{date}". 23:59:59.25 when there is a part of a second)   int unix()   Date utc()   int weekday() (1 Monday..7 Sunday) day_of_year()
Date add(duration) add_days(n) add_months(n) (31 January + 1 month = 28 February)   Duration since(other)

## random
dice=random.from_system();   random.from_seed(5): always the same numbers   u8[] random.secret(count): for keys and passwords
Random: int below(n) (0..n-1)   float fraction() (0.0 to below 1.0)   T pick(xs)   shuffle(xs) (in place)   int next() (any int)
a task gets a copy: it draws the same numbers. give it random.from_seed(dice.next())

## json
string json()   of every type: enemy.json() enemies.json()     pretty_json(): on many lines, for people
Result<Enemy,string> Enemy.from_json(text)   Enemy[].from_json(text)   Map<string,int>.from_json(text)
   the names are the names of the fields. what is missing or null in the text is null in the object, what no field has is left out
   everything else that does not fit is an Err that says where: line 12: enemies[3].hp: expected a whole number but found "abc"
   {"name":"x"} a struct or Map   [1,2] a list or Set   "Idle" and {"Circle":{"radius":5}} cases   "2026-12-31T23:59:59Z" a Date
Json.from_json(text)   when the fields are not known. null in the text is null
enum Json{Bool(bool value),Number(float value),Text(string value),List(Json[] items),Object(Map<string,Json> fields)}
Json: Json get(name) or null   Json[] items()   string text()   float number()   (null when it is something else)   bool is_true()

## foreign  (in raw{...}, see X1)
foreign.Library   foreign.CStruct   Ptr foreign.pointer(x)   int foreign.size(x) (of a CStruct)
u8[] foreign.c_string(s)   u16[] foreign.wide_string(s)   (with the 0 at the end)
Ptr<T>: T load() (of a CStruct: a copy)   store(v)   Ptr<T> offset(n) (n elements on)   T[] list(n) (a copy)   string text() or null (up to the 0)
