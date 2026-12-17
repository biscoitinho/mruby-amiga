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

## Limitations

Some of these come from mruby itself, which is a smaller Ruby than
CRuby, and some come from AmigaOS.

**Like mruby everywhere (not Amiga specific):**

- No `require`. Load helper files up front with `-r`:
  `mruby -r lib.rb -r util.rb main.rb`. Gems are compiled into the binary.
- No `Thread`, `Process`, `fork`, `ENV`, `Socket`, or `String#encoding`
  (they are not part of mruby's standard gems).
- `File.write` and `File.readlines` do not exist. Use
  `File.open(name, "w") { |f| f.write(...) }`.

**Specific to this AmigaOS port:**

- **No running other programs from Ruby.** `IO.popen` and backticks raise
  `NotImplementedError`, and there is no `system`. A later version may add
  these through `dos.library` `SystemTagList()`.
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

### Build configuration (`build_config/m68k-amigaos.rb`)

This is a standard `MRuby::CrossBuild` for `m68k-amigaos-gcc -noixemul`.
It uses the platform ports `:amiga` first, then `:posix`.

## Ideas / TODO

- `Kernel#system`, backticks and `IO.popen` through `SystemTagList()`
- `ENV` backed by `GetVar()`/`SetVar()`
- a 68000 build for unexpanded A500s, and 68040/68060 + FPU builds
- an `Amiga` module: `Amiga.version`, ARexx ports, `intuition` requesters…

## License

mruby is released under the MIT license (see [LICENSE](../LICENSE)). The
port's changes are under the same license.
