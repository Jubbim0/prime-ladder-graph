#include <iostream>
#include <string>
#include "json_writer.hpp"
#include "prime_graph.hpp"

// Usage: compile with g++ -std=c++20 -Wall -Wextra *.cpp -o explore
// Run: ./explore digitCount [base]
// Outputs a summary of the properties of the prime ladder
// graph with the given base and digitCount.  If base is omitted
// it defaults to 10
int main(int argc, char* argv[]) {
  if (argc < 2 or argc > 3) {
    std::cerr << "Usage: " << argv[0] << " digitCount [base]\n";
    return 1;
  }
  int digits = std::stoi(argv[1]);
  int base = argc == 2 ? 10 : std::stoi(argv[2]);
  if (digits <= 0 || base < 2) {
    std::cerr << "digitCount must be positive and base must be at least 2.\n";
    return 1;
  }

  std::cout << "Exploring prime ladder graph with " << digits << " digits"
            << " in base " << base << ".\n";

  Graph primeLadder = buildPrimeLadder(digits, base);

  DegreeStats degStats = computeDegreeStats(primeLadder);
  printDegreeStats(degStats);

  ComponentInfo componentInfo = buildComponents(primeLadder);
  printComponentStats(componentInfo);

  if (componentInfo.largestComponentVertices.size() > MAX_VERTICES_FOR_EXACT) {
    LargestComponentStats largestComponentStats = computeApproximateLargestComponentStats(primeLadder, componentInfo.largestComponentVertices);
    printApproximateLargestComponentStats(largestComponentStats);
    writeResultsToJSON(primeLadder, degStats, componentInfo, largestComponentStats);
  } else {
    LargestComponentStats largestComponentStats = computeExactLargestComponentStats(primeLadder, componentInfo.largestComponentVertices);
    printExactLargestComponentStats(largestComponentStats);
    writeResultsToJSON(primeLadder, degStats, componentInfo, largestComponentStats);
  }
  return 0;
}
