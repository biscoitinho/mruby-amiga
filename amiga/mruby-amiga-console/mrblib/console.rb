# Helpers for text UIs in a Shell window, on top of src/console.c.
#
# The Amiga console understands ANSI-style control sequences introduced by
# CSI (0x9B).  Colours are the Workbench pens, not fixed colours: 0 is the
# background, 1 the text, 2 the highlight, 3 the fill colour, and 4-7 are
# whatever the screen palette holds there.

module Amiga
  module Console
    CSI = "\x9b"

    # Runs the block with the window in raw mode and puts it back after,
    # even when the block raises.
    def self.raw_mode
      was = raw?
      self.raw = true
      begin
        yield
      ensure
        self.raw = was
      end
    end

    # Control sequences, as strings to print or to collect into one
    # Console.write.

    # Clears the window and puts the cursor in the top left corner.
    def self.clear
      "#{CSI}H#{CSI}J"
    end

    # Cursor to row, col (both from 1).
    def self.move(row, col = 1)
      "#{CSI}#{row};#{col}H"
    end

    # Clears from the cursor to the end of the line.
    def self.clear_line
      "#{CSI}K"
    end

    def self.hide_cursor
      "#{CSI}0 p"
    end

    def self.show_cursor
      "#{CSI} p"
    end

    # Text attributes: Console.style(:bold, fg: 2, bg: 3).  Attributes are
    # :bold, :italic, :underline and :inverse; fg and bg are pens 0-7.
    # Console.style with no arguments goes back to the plain text.
    STYLE_CODES = { bold: 1, italic: 3, underline: 4, inverse: 7 }

    def self.style(*attrs, fg: nil, bg: nil)
      codes = [0]
      attrs.each do |a|
        code = STYLE_CODES[a]
        raise ArgumentError, "unknown text attribute #{a.inspect}" unless code
        codes << code
      end
      codes << 30 + fg if fg
      codes << 40 + bg if bg
      "#{CSI}#{codes.join(';')}m"
    end
  end
end
