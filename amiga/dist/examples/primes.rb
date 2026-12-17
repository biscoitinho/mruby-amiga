# mruby primes.rb [limit]  - a small benchmark: sieve of Eratosthenes
limit = (ARGV[0] || 20000).to_i
t = Time.now
sieve = Array.new(limit + 1, true)
sieve[0] = sieve[1] = false
i = 2
while i * i <= limit
  if sieve[i]
    (i * i).step(limit, i) { |j| sieve[j] = false }
  end
  i += 1
end
count = sieve.count(true)
puts "#{count} primes up to #{limit} in #{(Time.now - t).round(2)} s"
