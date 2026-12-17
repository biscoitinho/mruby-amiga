# mruby bigmath.rb - integers have no size limit
def fact(n) = (1..n).inject(1, :*)
puts "30! = #{fact(30)}"
puts "2**128 = #{2**128}"
puts "1/3 + 1/6 = #{Rational(1, 3) + Rational(1, 6)}"
fib = Enumerator.new { |y| a, b = 0, 1; loop { y << a; a, b = b, a + b } }
puts "fib: #{fib.take(15).join(' ')}"
