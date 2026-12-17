# mruby files.rb [directory]
# Lists a directory with sizes, using File and Dir with AmigaDOS paths.
dir = ARGV[0] || Dir.pwd
total = 0
Dir.entries(dir).sort.each do |name|
  next if name == "." || name == ".."
  path = dir.end_with?(":", "/") ? dir + name : "#{dir}/#{name}"
  if File.directory?(path)
    puts "%-30s   (dir)" % name
  else
    size = File.size(path)
    total += size
    puts "%-30s %8d" % [name, size]
  end
end
puts "%-30s %8d bytes" % ["total", total]
