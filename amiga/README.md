# mruby for classic AmigaOS (m68k)

This is a port of [mruby](https://mruby.org) 4.1.1, the lightweight Ruby,
to classic AmigaOS 3.x on 68020+ machines. It is a real, current
Ruby: classes, blocks, exceptions, fibers, bigints, rationals, regexps,
`Struct`, `Set`, `File` and `Dir`. It runs from the AmigaShell as an
ordinary CLI program.

```
1.Work:mruby> mruby -e 'puts "Hello, Amiga! " + RUBY_ENGINE + " " + MRUBY_VERSION'
Hello, Amiga! mruby 4.1.1
```

## What you get

| Program | What it does |
|---------|--------------|
| `mruby` | runs a Ruby script (`mruby script.rb`), a one-liner (`mruby -e '...'`) or compiled bytecode (`mruby -b script.mrb`) |
| `mirb`  | the interactive Ruby prompt (REPL) |
| `mrbc`  | compiles Ruby source to mruby bytecode (`.mrb`) |

## Requirements

- AmigaOS 3.0 or newer (developed on Kickstart 3.1 / Workbench 3.x)
- 68020 or better CPU (A1200, A3000, A4000, an accelerated A500/A2000, or
  any UAE). An FPU is **not** needed: floats are done in software.
- about 2 MB of free RAM to run `mruby` (the binary is ~1 MB)
- no ixemul.library and no other libraries: the binaries are
  self-contained (`-noixemul`)

You do not have to raise the shell's `Stack`. Each program switches
itself to its own 256 KB stack at startup.

## Getting started

Copy `mruby`, `mirb` and `mrbc` to `C:` (or anywhere in your path), then
open an AmigaShell:

```
1.SYS:> mruby --version
mruby 4.1.1 (2026-12-10)

1.SYS:> mruby -e "p (1..10).map { |x| x * x }"
[1, 4, 9, 16, 25, 36, 49, 64, 81, 100]
```

Save this as `Work:hello.rb` with any text editor (`Ed Work:hello.rb`):

```ruby
class Amiga
  attr_reader :model
  def initialize(model) = @model = model
  def to_s = "Commodore #{model}"
end

%w[A500 A1200 A4000].each_with_index do |m, i|
  puts "#{i + 1}. #{Amiga.new(m)}"
end

File.open("RAM:hello.txt", "w") { |f| f.puts "written on an Amiga" }
puts File.read("RAM:hello.txt")
```

```
1.SYS:> mruby Work:hello.rb
1. Commodore A500
2. Commodore A1200
3. Commodore A4000
written on an Amiga
```

The interactive prompt:

```
1.SYS:> mirb
mirb - Embeddable Interactive Ruby Shell

1> 2 ** 100
 => 1267650600228229401496703205376
1> "amiga".upcase.reverse
 => "AGIMA"
1> exit
```

`mirb` has the full mruby line editor: cursor keys, history (up/down),
Tab completion, multi-line input with automatic indentation, Del,
Backspace, and Ctrl+A/E/K/U/W/L. Shift+left and Shift+right jump to the
start and end of the line, as in the AmigaShell.

> **Emulator users:** if the cursor keys do nothing, your emulator maps
> them to the joystick (in Amiberry/WinUAE a "keyboard layout" in game
> port 1). Set that port to "none" or to a real joystick.

Bytecode starts faster and does not need the compiler at run time:

```
1.SYS:> mrbc Work:hello.rb          ; writes Work:hello.mrb
1.SYS:> mruby -b Work:hello.mrb
```

The `.mrb` files are portable. You can compile on a PC with any
mruby 4.1 `mrbc` and run the result on the Amiga.

### AmigaOS paths in Ruby

Paths are AmigaDOS paths: `"Work:scripts/test.rb"`, `"RAM:"`, `"T:"`.
`Dir.pwd` returns e.g. `"Work:mruby"`. `File.expand_path` follows AmigaDOS
rules:

```ruby
File.expand_path("foo")                  # => "Work:mruby/foo"
File.expand_path("/", "Work:mruby")      # => "Work:"  ("/" is the parent)
File.expand_path("../lib", "Work:mruby") # => "Work:lib" (".." works too)
File.expand_path(":c")                   # => "Work:c" (root of this volume)
File.expand_path("~")                    # => $HOME, or "SYS:"
```

## What is included

The standard mruby library, plus the `stdlib`, `stdlib-ext`, `math` and
`metaprog` gem boxes:

- the core classes, `Comparable`, `Enumerable`, `Enumerator` and
  `Enumerator::Lazy`
- `Fiber`, `Struct`, `Data`, `Set`, `ObjectSpace`, `catch`/`throw`
- `Regexp` (mruby's own engine), `sprintf`/`format`, `Array#pack` and
  `String#unpack`
- `Integer` with automatic bigints, `Rational`, `Complex`, `Math`, `Random`
- `eval`, `binding`, `Method`, `instance_variable_get` and other
  metaprogramming
- `File`, `IO`, `Dir`, `Errno::*`, `Time`, `sleep`, `exit`
- AmigaDOS commands from Ruby: `system`, backticks, `IO.popen`, `$?`, and
  `ENV` for Shell variables (see below)
- `Amiga::Console` for full-screen text interfaces in a Shell window: keys
  one at a time, window size, cursor and colours (see below)

## Running AmigaDOS commands

```ruby
system "List RAM:"                     # true if it returned 0
system "Copy", "Work:My File", "RAM:"  # arguments are quoted for you
puts `Version`                         # its output as a String
p $?.exitstatus                        # 0, 5 (WARN), 10 (ERROR), 20 (FAIL)
IO.popen("Info") { |io| io.read }      # the same as backticks
IO.popen('mruby -e "puts STDIN.read.upcase"', "w") { |io| io.puts "hi" }
ENV["Workbench"]                       # Shell variables, local then global
ENV["MYVAR"] = "x"                     # a local variable, put back on exit
```

- Commands run in the user's Shell through `SystemTagList()`, so aliases,
  resident and internal commands work as when typed.
- AmigaOS 3 has no pipes between programs. A command's output goes to a
  file in `T:` first, and Ruby reads it when the command has finished; a
  command fed by `IO.popen(cmd, "w")` starts when the block ends (or the
  IO is closed). Nothing runs in the background.
- `system` returns `true` for return code 0, `false` for any other, and
  `nil` when the command could not be started. `$?` is a
  `Process::Status` with `exitstatus` and `success?`.
- `ENV["x"]` reads a local Shell variable (`Set`) first, then a global one
  (`SetEnv`, a file in `ENV:`). `ENV["x"] = "y"` sets a local variable, which
  the commands you run see. mruby puts every variable it changed back the
  way it was when it ends.

[`examples/diskreport.rb`](dist/examples/diskreport.rb) uses this: without
arguments it shows how full each disk is (from `Info`), and with a
directory it lists what takes the most space in it.

## Text user interfaces: `Amiga::Console`

A Shell window normally hands a program whole lines, after Return.
`Amiga::Console` switches it to raw mode, so a script gets every key at
once, arrows and function keys included, and can draw a full-screen
interface with the console's own control sequences, without curses.

```ruby
C = Amiga::Console
rows, cols = C.size                   # the window, e.g. [26, 61]
C.raw_mode do                         # puts the window back afterwards
  C.write C.clear + C.hide_cursor +
          C.move(1, 1) + C.style(:inverse) + " Title ".ljust(cols) + C.style +
          C.move(3, 3) + C.style(fg: 2) + "highlighted" + C.style
  loop do
    key = C.getkey                    # "a", :up, :enter, :f1 ... or nil
    break if key == "q" || key == :esc
  end
  C.write C.show_cursor + C.clear
end
```

- `Console.getkey(timeout = nil)` waits for a key (at most `timeout`
  seconds) and returns a one-character String for ordinary keys, or a
  Symbol: `:up :down :left :right`, `:shift_up :shift_down :shift_left
  :shift_right`, `:enter :tab :shift_tab :backspace :delete :esc :help`,
  `:f1`..`:f10` and `:shift_f1`..`:shift_f10`; `nil` when the time ran
  out. It needs raw mode.
- `Console.raw = true/false`, `Console.raw?`, and `Console.raw_mode { }`,
  which restores the old mode even when the block raises. If a script ends
  with the window still raw, the gem puts it back, so the Shell never stays
  unusable.
- `Console.size` asks the window for its size (`[rows, cols]`, `[24, 80]`
  when the output is not a console window). Ask again when the user may
  have resized the window.
- `Console.write(str)` sends a string straight to the window in one
  `Write()`; build a whole screen in one string and write it at once, it
  is much faster than many small `print`s.
- `clear`, `move(row, col)` (from 1), `clear_line`, `hide_cursor`,
  `show_cursor` and `style(*attrs, fg:, bg:)` return control sequences as
  strings. Attributes are `:bold`, `:italic`, `:underline` and `:inverse`;
  colours are Workbench pens 0-7 (0 background, 1 text, 2 highlight, 3
  fill), so they follow the user's palette. `style` with no arguments goes
  back to plain text.
- The Amiga keyboard has no Home, End, Page Up or Page Down; the usual
  substitutes are Shift+cursor keys (`:shift_up` for a page up, and so
  on). Under UAE, PC keys without an Amiga counterpart send nothing, and
  some are mapped to Amiga keys (Amiberry sends Help for Page Up).
- `interactive?` tells whether input and output are a console window;
  `getkey` and `raw=` raise when they are not (in a script run with its
  output redirected, for example).

[`examples/keys.rb`](dist/examples/keys.rb) shows each key pressed.

## Limitations

Some of these come from mruby itself, which is a smaller Ruby than
CRuby, and some come from AmigaOS.

**Like mruby everywhere (not Amiga specific):**

- No `require`. Load helper files up front with `-r`:
  `mruby -r lib.rb -r util.rb main.rb`. Gems are compiled into the binary.
- No `Thread`, `fork`, `Socket`, or `String#encoding` (they are not part
  of mruby's standard gems). `Process` has only `Process::Status`.
- `File.write` and `File.readlines` do not exist. Use
  `File.open(name, "w") { |f| f.write(...) }`.

**Specific to this AmigaOS port:**

- **Commands run one at a time**, to the end: there are no pipes or
  background processes (see *Running AmigaDOS commands*).
- **No `File#flock`.** AmigaOS has no Unix-style advisory locks.
- **No `Dir#seek`, `Dir#tell` or `Dir.chroot`.**
- **`IO.select`** always reports files and the console as ready (there is
  no Unix `select()` for DOS file handles).
- **Strings are bytes, not UTF-8.** `"zażółć".size` counts bytes. AmigaOS
  itself is ISO-8859-1, so plain Latin-1 text works as expected.
- **Integers** are 32-bit internally. Larger values silently become
  bigints, so `2**64` still works, only slower.
- **`~user` paths** are not supported. `~` alone means `$HOME`, or `SYS:`
  when `HOME` is unset.
- **AmigaDOS file rules apply.** A file opened for writing is locked, so
  opening it again in any mode fails with `Errno::ETXTBSY`. A Unix
  program can do this; an Amiga program can't. Names are case-insensitive
  and limited to 30 characters on FFS. There is no close-on-exec, since
  nothing is ever exec'ed.
- **Seeking past the end of a file** stops at the end instead of leaving
  a gap. Reads there find end of file as usual, but a write lands at
  the end, not at the position you asked for. (libnix would otherwise
  grow the file with random disk contents, even on a read-only handle.)
- **Speed.** It is a 1990s CPU running a modern VM with software floating
  point. Integer and string code is fine on a 68030/68040, while float-heavy
  code is slow on a plain 68020.

## Building from source

You need a Linux (or macOS) PC with Ruby and `rake`, plus the
[m68k-amigaos-gcc](https://github.com/AmigaPorts/m68k-amigaos-gcc)
cross compiler.

The easiest way to get the compiler is the ready-made container image.
Copy the toolchain out of it once, and it runs natively afterwards:

```sh
podman create --name amiga-gcc docker.io/stefanreinauer/amiga-gcc:latest
podman cp amiga-gcc:/opt/amiga ~/opt/amiga-gcc
podman rm amiga-gcc
```

Then build:

```sh
rake MRUBY_CONFIG=build_config/m68k-amigaos.rb
# -> build/m68k-amigaos/bin/{mruby,mirb,mrbc}
```

These environment variables change the build:

| Variable | Default | Meaning |
|----------|---------|---------|
| `AMIGA_GCC` | `~/opt/amiga-gcc` | toolchain prefix (contains `bin/m68k-amigaos-gcc`) |
| `AMIGA_CPU` | `-m68020` | CPU flags, e.g. `-m68040`, or `-m68020 -m68881` for an FPU build |
| `AMIGA_OPT` | `-Os -fomit-frame-pointer` | optimisation flags |
| `AMIGA_LDFLAGS` | (empty) | extra linker flags |
| `AMIGA_BUILD_SUFFIX` | (empty) | build directory suffix, to keep several variants side by side |

### Running the test suite

The test suite has about 2,500 tests. It is built as one Amiga program,
`build/m68k-amigaos/bin/mrbtest`:

```sh
rake MRUBY_CONFIG=build_config/m68k-amigaos.rb test:build:lib
```

**On an Amiga (or in an emulator running AmigaOS).** Copy `mrbtest`
over and run it from the shell. On PiMiga 5 (Amiberry, 68040, AmigaOS
3.x) it takes about 85 seconds:

```
Total: 2558   OK: 2455   KO: 5   Crash: 9   Skip: 89
```

The 89 skipped tests need UTF-8 strings or need to start other programs.
The failures and crashes all come from the AmigaDOS file rules described
under *Limitations*:
- a test opens a file that is still open for writing (`ETXTBSY`)
- the soft-link tests fail
- `close_on_exec` has no meaning without `exec`
- a test directory has an 81-byte Japanese name

**On the PC, under [vamos](https://github.com/cnvogelg/amitools)** (an
AmigaOS CLI emulator). This is quicker for development, but vamos
itself stops at the soft-link tests:

```sh
python3 -m venv ~/opt/amitools-venv
~/opt/amitools-venv/bin/pip install amitools machine68k greenlet
VAMOS=~/opt/amitools-venv/bin/vamos rake MRUBY_CONFIG=build_config/m68k-amigaos.rb test:run:lib
```

## What was changed, and why

mruby already builds for many platforms, so the port is mostly small
fixes. Each one below fixes a real problem found while bringing mruby up
on m68k. They are grouped by where they live.

### mruby core

**`src/gc.c`: heap objects must be 4-byte aligned.**
*Symptom:* every program died with an endless "exception corrupted" loop.
*Cause:* on 32-bit targets mruby uses *word boxing*, which stores
type tags in the low 2 bits of object pointers. That requires every object
to sit on a 4-byte boundary. The m68k ABI aligns structs and pointers to
only 2 bytes, so the heap page header (three pointers plus a 1-byte
bitfield) ended 2 bytes short and put every object at an address with bit 1
set. Each object pointer then looked like a tagged immediate value.
*Fix:* the page flags now fill a full 32-bit word, and
`mrb_static_assert`s guard the layout for any other 2-byte-aligned ABI.

**`src/load.c`: bytecode from 64-bit compilers loads on 32-bit VMs.**
*Symptom:* "irep load error" for any `.mrb` that contains a large integer
literal, including the test suite's own precompiled tests.
*Cause:* `mrbc` on a PC has a 64-bit `mrb_int` and writes 64-bit integer
literals. A 32-bit VM rejected them outright.
*Fix:* the loader now reads them, keeps them as 32-bit integers when they
fit, and otherwise turns them into bigint literals.

### Compiler

**`mruby-compiler/src/compile.c`: `memccpy` → `memcpy`.**
Reading a script from standard input used `memccpy(dst, src, 1, n)`,
which stops at the first byte with value 1, not after 1 byte. This
is a plain bug, and it is also the one libnix function mruby needed and
libnix doesn't have.

**Float literals (`amiga/mruby-amiga-startup/startup/amiga_locale.c`).**
*Symptom:* `1.5` was a syntax error.
*Cause:* Prism, mruby's parser, reads the locale's decimal point through
`localeconv()`, and libnix returns no decimal point at all.
*Fix:* `localeconv()` is wrapped (`-Wl,--wrap=localeconv`) to answer with
the C locale's `"."` when the library has nothing to say. Prism itself is
untouched.

### The 4 KB stack problem (`amiga/mruby-amiga-startup/startup/amiga_stack.c`)

AmigaOS starts a CLI program on the shell's stack, which is 4 KB by default.
mruby's compiler needs far more. On Unix the stack grows on demand, but
on AmigaOS a program simply overwrites whatever memory lies below its
stack. This libnix has no `__stack` cookie to ask for more.

*Fix:* the startup code's call to `main()` is redirected with
`-Wl,--wrap=main` to `__wrap_main()`. If the stack is smaller than 256 KB,
it allocates a new one and switches to it with exec's `StackSwap()`, then
runs the real `main()`. The switch, the call and the switch back are a
single block of inline assembly. A version written in C crashed on exit:
GCC deferred popping a call's arguments and later reused an argument slot,
and after a stack swap those slots belong to the other stack. All state
lives in static variables, and the memory is freed both on return and,
through `atexit()`, on `exit()`.

### Floating point: `floor` and `ceil` (`startup/amiga_math.c`)

*Symptom:* on a 68040 system, `3.12.ceil` was 3 and `-3.12.floor` was -3.
*Cause:* libnix's `floor()` and `ceil()` call `IEEEDPFloor()` and
`IEEEDPCeil()` in `mathieeedoubbas.library`. On PiMiga under Amiberry,
those returned truncated values.
*Fix:* both are wrapped with integer-only versions that work directly on
the bits of the IEEE double. They were checked against glibc on 2 million
random values.

### errno that matches what AmigaDOS said (`startup/amiga_errno.c`)

*Symptom:* `Dir.open("T:nothing")` raised "Text file busy".
*Cause:* some libnix calls fail without setting `errno`, so Ruby reported
whatever an earlier call had left behind.
*Fix:* `open`, `opendir`, `mkdir`, `rmdir`, `chdir`, `unlink`, `rename`,
`stat`, `lstat` and `readlink` are wrapped. `errno` is cleared first, and a
failure that leaves it unset gets the matching value for dos.library's
`IoErr()`. The wrapped `open()` also honours `O_EXCL`, so
`File.open(f, "wx")` on an existing file now fails with `EEXIST`. libnix
ignores that flag. `readlink()` of a file that isn't a link now fails with
`EINVAL`.

### Gems

**`mruby-io`: new `ports/amiga`.** This is a copy of the POSIX port, minus
what AmigaOS can't do: `flock`, `fork`/`exec` (`IO.popen`),
`getpwnam` (`~user`), and a real `select()`. `HOME` falls back to `SYS:`.
It also fixes two libnix behaviours:
- `ftruncate()` (AmigaDOS `SetFileSize()`) moved the file position. The
  position is now restored.
- `lseek()` past the end of a file grew the file, even on a read-only
  handle, and filled the gap with stale disk contents. It now stops at
  the end.

**`mruby-io`: `File.expand_path` for AmigaDOS paths.** The Unix version
turned `"foo"` into `"/SYS:/foo"`. On AmigaOS a path is absolute when it
names a volume (`Work:`, or `:` for the current one). In a relative path,
a leading `/` or an empty component (`a//b`) means the parent directory,
as in AmigaDOS. `.` and `..` work as in Ruby.

**`mruby-dir`.** The POSIX port is used, minus `seekdir`/`telldir`/`chroot`.

**`mruby-time`.**
- libnix declares `TIME_UTC` but has no `timespec_get()`, so the port uses
  mruby's fallback clock instead.
- libnix's `strftime()` has no `%z`, so the UTC offset is formatted by
  hand. This is the same code path mruby already uses for old MSVC.

**`mruby-bin-mirb`.** The line editor gets an AmigaOS console back end
in place of termios:
- raw mode through `SetMode()`
- keys decoded from the console's CSI sequences: CSI is the single byte
  `0x9B`, Shift+cursor keys send `CSI T/S` and `CSI SPACE A/@`, and Del
  is 127
- the window size read from the console's window status report
  (`CSI 0 SPACE q`)

The Amiga console has no `CSI n G` or `CSI 2 K`, so those are built from
a carriage return and cursor-right or erase-to-end-of-line.

**Tests.** Temporary files go to `T:`, and the Unix-socket fixture is
skipped.

**`amiga/mruby-amiga-system`: new gem.** `Kernel#system`, backticks,
`IO.popen` and `$?` run commands with `SystemTagList()`, synchronously,
with their input or output on a file in `T:` (`mrblib/system.rb`, which
replaces the `IO.popen` that `mruby-io` leaves unimplemented here). `ENV`
reads Shell variables with `GetVar()` and sets local ones with `SetVar()`;
the gem remembers each variable it changed and restores it when the mruby
state is closed, because local variables belong to the Shell process, not
to mruby.

**`amiga/mruby-amiga-console`: new gem.** `Amiga::Console` (see "Text user
interfaces" above): raw mode with dos.library `SetMode()`, keys read with
`WaitForChar()`/`Read()` and decoded from console.device control
sequences (the same decoding mirb's line editor uses), the window size
from the console's window status report (`CSI 0 SPACE q`), and output with
`Write()`. The gem keeps track of raw mode and turns it off when the mruby
state closes, because the mode belongs to the Shell window, which outlives
the script.

### Build configuration (`build_config/m68k-amigaos.rb`)

This is a standard `MRuby::CrossBuild` for `m68k-amigaos-gcc -noixemul`.
It uses the platform ports `:amiga` first, then `:posix`.

## Ideas / TODO

- a 68000 build for A500 and A600 with Kickstart 3.x. It builds
  (`AMIGA_CPU=-m68000 AMIGA_BUILD_SUFFIX=-000`) and passes the tests under
  vamos, which does not trap odd-address accesses; it has not been tried on
  a real or emulated 68000 with Kickstart 3.x yet.
- 68040/68060 + FPU builds
- an `Amiga` module: `Amiga.version`, ARexx ports, `intuition` requesters…

## License

mruby is released under the MIT license (see [LICENSE](../LICENSE)). The
port's changes are under the same license.
