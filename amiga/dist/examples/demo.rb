class Amiga
  attr_reader :model
  def initialize(model) = @model = model
  def to_s = "Commodore #{model}"
end
models = %w[A500 A1200 A4000].map { Amiga.new(_1) }
models.each_with_index { |m, i| puts "#{i + 1}. #{m}" }
h = models.group_by { _1.model.size }
p h.transform_values { |v| v.map(&:model) }
begin
  raise ArgumentError, "guru meditation"
rescue => e
  puts "rescued: #{e.class}: #{e.message}"
end
File.open("T:mruby-demo.txt", "w") { |f| f.puts "written on amiga" }
puts File.read("T:mruby-demo.txt")
p Struct.new(:a, :b).new(1, 2)
fib = Fiber.new { 3.times { |i| Fiber.yield i }; :done }
4.times { p fib.resume }
puts "Hello, Amiga!"
