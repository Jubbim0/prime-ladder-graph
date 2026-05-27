#include <cassert>
#include <vector>
#include <unordered_set>
#include "prime_sieve.hpp"

std::vector<char> primeSieve(int n) {
  std::vector<char> primes(n, 1);

  // Edge case n=0
  if (n == 0) {return primes;}

  primes[0] = 0;
  // Edge case n=1
  if (n == 1) {return primes;}

  primes[1] = 0;
  for (int i=2; i<n; i++) {
    if (primes[i] == 0) {continue;}
    for (int j=2*i; j<n; j+=i) {
      primes[j] = 0;
    }
  }

  return primes;
}
