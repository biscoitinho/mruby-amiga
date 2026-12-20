# mruby diskreport.rb                  - how full is each disk
# mruby diskreport.rb Work: [-n 15]    - what takes the space in Work:
# mruby diskreport.rb Work: -o RAM:report.txt   - and save the report
#
# Without a directory it runs the Info command (with backticks) and draws a
# bar for each disk.  With one it walks the whole tree and lists the biggest
# subdirectories, the biggest files and which kinds of files take the most.

def human(bytes)
  units = %w[B K M G T]
  size = bytes.to_f
  unit = 0
  while size >= 1024 && unit < units.size - 1
    size /= 1024
    unit += 1
  end
  unit == 0 ? "#{bytes} B" : format("%.1f %s", size, units[unit])
end

def bar(fraction, width = 20)
  full = (fraction * width).round
  full = width if full > width
  "[" + "#" * full + "." * (width - full) + "]"
end

def join(dir, name)
  dir.end_with?(":", "/") ? dir + name : "#{dir}/#{name}"
end

# Info prints sizes like 976M with the used and free space in blocks:
#   DH0:      976M   512000   488000  51%   0  Read/Write  System
INFO_LINE = %r{^(\S+:)\s+(\d+)([KMGT]?)\s+(\d+)\s+(\d+)\s+(\d+)%\s+\d+\s+(Read/Write|Read Only|Validating)\s+(.*)$}
UNIT = { "" => 1, "K" => 1024, "M" => 1024**2, "G" => 1024**3, "T" => 1024**4 }

def disks(out)
  info = `Info`
  unless $?.success?
    out << "Info failed (#{$?})\n"
    return
  end
  rows = info.lines.map { |l| INFO_LINE.match(l.chomp) }.compact
  if rows.empty?
    out << "No disks found in the output of Info:\n" << info
    return
  end
  out << format("%-8s %-20s %9s %9s %9s\n", "Unit", "Name", "Size", "Free", "Used")
  rows.each do |m|
    size = m[2].to_i * UNIT[m[3]]
    used_blocks, free_blocks = m[4].to_i, m[5].to_i
    total_blocks = used_blocks + free_blocks
    used = total_blocks > 0 ? used_blocks.to_f / total_blocks : 0.0
    free = (size * (1 - used)).round
    out << format("%-8s %-20s %9s %9s %s %3d%%\n", m[1], m[8][0, 20], human(size),
                  human(free), bar(used), (used * 100).round)
  end
end

# Walks dir and returns its total size.  Collects every file in files
# ([size, path]) and the size per file kind in kinds.
def walk(dir, files, kinds, counts)
  total = 0
  names = begin
    Dir.entries(dir)
  rescue => e
    counts[:errors] += 1
    return 0
  end
  names.each do |name|
    next if name == "." || name == ".."
    path = join(dir, name)
    if File.directory?(path)
      counts[:dirs] += 1
      total += walk(path, files, kinds, counts)
    else
      size = File.size(path) rescue 0
      counts[:files] += 1
      total += size
      files << [size, path]
      ext = name.include?(".") ? name.split(".").last.downcase : "(none)"
      ext = "(none)" if ext.size > 6
      kinds[ext] = (kinds[ext] || 0) + size
    end
  end
  total
end

def tree(root, top, out)
  unless File.directory?(root)
    out << "#{root} is not a directory\n"
    return
  end
  $stderr.print "Reading #{root} ..."
  started = Time.now
  files = []
  kinds = {}
  counts = { files: 0, dirs: 0, errors: 0 }
  subdirs = []
  total = 0
  Dir.entries(root).sort.each do |name|
    next if name == "." || name == ".."
    path = join(root, name)
    if File.directory?(path)
      counts[:dirs] += 1
      size = walk(path, files, kinds, counts)
      subdirs << [size, name + "/"]
      $stderr.print "."
    else
      size = File.size(path) rescue 0
      counts[:files] += 1
      files << [size, path]
      subdirs << [size, name]
      ext = name.include?(".") ? name.split(".").last.downcase : "(none)"
      ext = "(none)" if ext.size > 6
      kinds[ext] = (kinds[ext] || 0) + size
    end
    total += size
  end
  $stderr.puts format(" %.1f s", Time.now - started)

  out << "#{root} holds #{human(total)} in #{counts[:files]} files and #{counts[:dirs]} directories"
  out << " (#{counts[:errors]} could not be read)" if counts[:errors] > 0
  out << "\n\nBiggest entries in #{root}\n"
  subdirs.sort_by { |s, _| -s }.first(top).each do |size, name|
    share = total > 0 ? size.to_f / total : 0.0
    out << format("  %9s %s %3d%%  %s\n", human(size), bar(share), (share * 100).round, name)
  end

  out << "\nBiggest files\n"
  files.sort_by { |s, _| -s }.first(top).each do |size, path|
    out << format("  %9s  %s\n", human(size), path)
  end

  out << "\nKinds of files\n"
  kinds.sort_by { |_, s| -s }.first(10).each do |ext, size|
    share = total > 0 ? size.to_f / total : 0.0
    out << format("  %-8s %9s %3d%%\n", ext, human(size), (share * 100).round)
  end
end

# ---- command line: [directory] [-n count] [-o file] ----
root = nil
top = 10
save = nil
args = ARGV.dup
until args.empty?
  a = args.shift
  case a
  when "-n" then top = args.shift.to_i
  when "-o" then save = args.shift
  when "-h", "?", "--help"
    puts "Usage: mruby diskreport.rb [directory] [-n count] [-o file]"
    exit
  else root = a
  end
end

report = String.new
if root
  tree(root, top, report)
else
  disks(report)
end
print report
if save
  File.open(save, "w") { |f| f.print report }
  puts "Saved to #{save}"
end
