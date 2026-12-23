# keys.rb - shows what Amiga::Console.getkey returns for each key pressed.
# A small example of a full-screen text interface in a Shell window.
#
#   mruby keys.rb        then press keys; q or Esc quits

C = Amiga::Console

unless C.interactive?
  puts "keys.rb needs a Shell window"
  exit 1
end

rows, cols = C.size
seen = []

C.raw_mode do
  loop do
    screen = C.clear + C.hide_cursor
    screen << C.style(:inverse) << " keys.rb - window #{rows} x #{cols}".ljust(cols) << C.style
    screen << C.move(3, 3) << "Press keys. " << C.style(:bold) << "q" << C.style
    screen << " or " << C.style(:bold) << "Esc" << C.style << " quits."
    seen.last(rows - 6).each_with_index do |key, i|
      screen << C.move(5 + i, 3) << C.style(fg: 2) << key.inspect << C.style
      screen << "  (#{key.class})"
    end
    C.write(screen)

    key = C.getkey
    break if key == "q" || key == :esc
    seen << key
  end
  C.write(C.show_cursor + C.clear)
end
