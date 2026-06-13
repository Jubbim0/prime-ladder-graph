#include <queue>
#include <random>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "prime_sieve.hpp"
#include "prime_graph.hpp"


int getDigit(int x, int pos, const std::vector<int>& powers, int base) {
  return (x / powers[pos]) % base;
}

int replaceDigit(int curr, int pos, int newDigit, const std::vector<int>& powers, int base) {
  int currentDigit = getDigit(curr, pos, powers, base);
  return (curr) + ((newDigit - currentDigit) * powers[pos]);
}

/* int numDigits(int x) {
  int digits = 0;
  while (x > 0) {
    digits++;
    x /= 10;
  }
  return digits;
} */

int powerInt(int base, int exponent) {
  int result = 1;
  for (int i=0; i<exponent;i++) {
    result *= base;
  }
  return result;
}

std::vector<int> buildPowers(int d, int base) {
  std::vector<int> powers(d);
  powers[0] = 1;
  for (int i=1; i<d; i++) {
    powers[i] = powers[i-1] * base;
  }
  return powers;
}

std::vector<int> getPrimesInRange(const std::vector<char>& isPrime, int upper, int lower) {
  std::vector<int> primes;

  for (int x=lower; x < upper; x++) {
    if (isPrime[x]) {
      primes.push_back(x);
    }
  }
  return primes;
}

std::vector<int> buildPrimesToID(const std::vector<int>& primes, int upper) {
  std::vector<int> primesToID(upper, -1);
  for (int id = 0; id < static_cast<int>(primes.size()); id++) {
    primesToID[primes[id]] = id;
  }
  return primesToID;
}

std::vector<std::vector<int>> buildAdjList(const std::vector<int>& primes, const std::vector<int>& primesToID, int digits, int base, const std::vector<int>& powers) {
  std::vector<std::vector<int>> adjList(primes.size());

  for (int id=0; id < static_cast<int>(primes.size()); id++) {
    int current = primes[id];

    for (int pos = 0; pos < digits; pos++) {
      int currentDigit = getDigit(current, pos, powers, base);
      for (int newDigit = 0; newDigit < base; newDigit++) {
        if (newDigit == currentDigit) {continue;}
        if (pos == digits-1 && newDigit == 0) {continue;}
        int next = replaceDigit(current, pos, newDigit, powers, base);

        if (next < 0 || next >= static_cast<int>(primesToID.size())) {continue;}

        int nextID = primesToID[next];
        if (nextID != -1) {
          adjList[id].push_back(nextID);
        }
      }
    }

  }
  return adjList;
}

Graph buildPrimeLadder(int digits, int base) {
  Graph primeGraph;

  primeGraph.digits = digits;
  primeGraph.base = base;

  primeGraph.upper = powerInt(base, digits);
  primeGraph.lower = powerInt(base, digits - 1);
  primeGraph.powers = buildPowers(primeGraph.digits, primeGraph.base);

  primeGraph.isPrime = primeSieve(primeGraph.upper);
  primeGraph.primes = getPrimesInRange(primeGraph.isPrime, primeGraph.upper, primeGraph.lower);
  primeGraph.primesToID = buildPrimesToID(primeGraph.primes, primeGraph.upper);
  primeGraph.adjList = buildAdjList(primeGraph.primes, primeGraph.primesToID, primeGraph.digits, primeGraph.base, primeGraph.powers);

  return primeGraph;
}

DegreeStats computeDegreeStats(const Graph& primeGraph) {
  if (primeGraph.adjList.empty()) { return {0, 0, 0.0, 0.0, {}};}

  int minDegree = static_cast<int>(primeGraph.adjList[0].size());
  int maxDegree = static_cast<int>(primeGraph.adjList[0].size());
  long long sum = 0;

  for (const std::vector<int>& neighbour: primeGraph.adjList) {
    int degree = static_cast<int>(neighbour.size());
    maxDegree = std::max(maxDegree, degree);
    minDegree = std::min(minDegree, degree);
    sum += degree;
  }
  double average = static_cast<double>(sum) / static_cast<double>(primeGraph.adjList.size());

  double squaredDifferenceSum = 0.0;
  for (const std::vector<int>& neighbours : primeGraph.adjList) {
        double degree = static_cast<double>(neighbours.size());
        double difference = degree - average;

        squaredDifferenceSum += difference * difference;
    }
  double variance =
        squaredDifferenceSum / static_cast<double>(primeGraph.adjList.size());

  double standardDeviation = std::sqrt(variance);

  std::vector<int> distribution(maxDegree+1, 0);
  for (const std::vector<int>& neighbour: primeGraph.adjList) {
      ++distribution[static_cast<int>(neighbour.size())];
  }

  return {
    minDegree,
    maxDegree,
    average,
    standardDeviation,
    distribution
  };
}

void printDegreeStats(const DegreeStats &stats) {
  std::cout << "\n\nDegree Statistics:" << "\nMinimum degree: " << stats.minDeg << "\nMaximum degree: " << stats.maxDeg << "\nMean degree: " << stats.meanDeg << "\nStandard deviation: " << stats.sdDeg << "\nDistribution: \n";
  for (int i=0; i<static_cast<int>(stats.distribution.size()); i++) {
    if (i < stats.minDeg && stats.distribution[i] == 0) {continue;}
    std::cout << "\t"<< i << ": " << stats.distribution[i] << "\n";
  }
}

ComponentInfo buildComponents(const Graph& primeGraph) {
  int n = static_cast<int>(primeGraph.primes.size());
  std::vector<int> componentIDs(n, -1);
  std::vector<int> sizeDistribution;
  std::vector<int> largestComponentVertices;

  int nComponents = 0;

  for (int start = 0; start < n; start++) {
    if (componentIDs[start] != -1) { continue; }

    std::queue<int> q;
    std::vector<int> currentComponentVertices;

    q.push(start);
    componentIDs[start] = nComponents;

    while (!q.empty()) {
      int curr = q.front();
      q.pop();

      currentComponentVertices.push_back(curr);

      for (int next : primeGraph.adjList[curr]) {
        if (componentIDs[next] != -1) { continue; }
        componentIDs[next] = nComponents;
        q.push(next);
      }
    }

    int componentSize = static_cast<int>(currentComponentVertices.size());
    if (componentSize >= static_cast<int>(sizeDistribution.size())) {
      sizeDistribution.resize(componentSize + 1, 0);
    }
    sizeDistribution[componentSize]++;

    if (currentComponentVertices.size() > largestComponentVertices.size()) {
      largestComponentVertices = currentComponentVertices;
    }

    nComponents++;
  }
  double largestComponentFraction = 0.0;
  if (n > 0) {
    largestComponentFraction =
        static_cast<double>(largestComponentVertices.size()) /
        static_cast<double>(n);
  }

  return {nComponents, componentIDs, sizeDistribution, largestComponentVertices, largestComponentFraction};
}

void printComponentStats(const ComponentInfo &info) {
  std::cout << "\n\nComponent Statistics:\nNumber of components: " << info.nComponents << "\nSize distribution: \n";
  for (int i=0; i<static_cast<int>(info.sizeDistribution.size()); i++) {
    if (info.sizeDistribution[i] == 0) {continue;}
    std::cout << "\t"<< i << ": " << info.sizeDistribution[i] << "\n";
  }
  std::cout << "\n\nLargest Component:\n" << "Size: " << info.largestComponentVertices.size() << "\nFractional Size: " << info.fractionalLargestComponentSize << "\n";
}

// Compute BFS distances from the given vertex ID to every vertex ID.
std::vector<int> computeBFSDistances(const Graph& primeGraph, int startID) {
  int n = static_cast<int>(primeGraph.primes.size());

  std::vector<int> distances(n, -1);

  std::queue<int> q;
  distances[startID] = 0;
  q.push(startID);
  while (!q.empty()) {
    int curr = q.front();
    q.pop();

    for (int next: primeGraph.adjList[curr]) {
      if (distances[next] != -1) {continue;}
      distances[next] = distances[curr] + 1;
      q.push(next);
    }
  }
  return distances;
}

LargestComponentStats computeExactLargestComponentStats(const Graph &primeGraph, const std::vector<int> &vertices) {
  if (vertices.size() < 2) { return {0.0, 0, 0};}

  long long totalDistance = 0;
  long long pairCount = 0;
  int diameter = 0;

  for (int i=0; i<static_cast<int>(vertices.size()); i++) {
    int startID = vertices[i];

    std::vector<int> distances = computeBFSDistances(primeGraph, startID);
    for (int j=i+1; j<static_cast<int>(vertices.size()); j++) {

      int targetID = vertices[j];
      int distance = distances[targetID];

      if (distance == -1) {continue;}

      totalDistance += distance;
      pairCount++;
      diameter = std::max(diameter, distance);
    }
  }

  if (pairCount == 0) {return {0.0, 0, 0};}

  double average = static_cast<double>(totalDistance) / static_cast<double>(pairCount);

  return {average, diameter, pairCount};

}

LargestComponentStats computeApproximateLargestComponentStats(const Graph &primeGraph, const std::vector<int> &vertices) {
  if (vertices.size() < 2) { return {0.0, 0, 0}; }

  // rng setup
  std::mt19937 rng(1);
  std::uniform_int_distribution<int> randomIndex(0, static_cast<int>(vertices.size())-1);

  long long totalDistance = 0;
  long long pairCount = 0;
  int diameter = 0;

  for (int sample = 0; sample < N_BFS_SAMPLES_FOR_APPROX; sample++) {
    int sourceID = vertices[randomIndex(rng)];

    std::vector<int> distances = computeBFSDistances(primeGraph, sourceID);

    for (int targetID: vertices) {
      int distance = distances[targetID];
      if (distance == -1) {continue;}
      diameter = std::max(diameter, distance);
    }

    int pairsThisSample = N_PAIR_SAMPLES_FOR_APPROX / N_BFS_SAMPLES_FOR_APPROX;

    if (sample < N_PAIR_SAMPLES_FOR_APPROX % N_BFS_SAMPLES_FOR_APPROX) {
      pairsThisSample++;
    }

    for (int i=0; i<pairsThisSample; i++) {
      int targetID = vertices[randomIndex(rng)];
      if (sourceID == targetID) {
        --i;
        continue;
      }
      int distance = distances[targetID];

      if (distance == -1) {continue;}
      totalDistance += distance;
      pairCount++;
    }


  }
  double averageShortestPathLength = 0.0;

    if (pairCount > 0) {
      averageShortestPathLength = static_cast<double>(totalDistance) / static_cast<double>(pairCount);
    }
    return {double(averageShortestPathLength), diameter, pairCount};
}

/* LargestComponentStats computeLargestComponentStats(const Graph &primeGraph, const std::vector<int> &vertices) {
  if (static_cast<int>(vertices.size()) >= MAX_VERTICES_FOR_EXACT) {
    return computeExactLargestComponentStats(primeGraph, vertices);
  } else {
    return computeApproximateLargestComponentStats(primeGraph, vertices);
  }
} */

void printExactLargestComponentStats(const LargestComponentStats &stats) {
  std::cout << "\n\nLargest Component Statistics (Exact):\nAverage shortest path: " << stats.averageShortestPath << "\nDiameter: " << stats.diameter << "\nPairs: " << stats.nPairs << "\n";
}

void printApproximateLargestComponentStats(const LargestComponentStats &stats) {
  std::cout << "\n\nLargest Component Statistics (Approximate):\nAverage shortest path: " << stats.averageShortestPath << "\nDiameter: " << stats.diameter << "\nPairs: " << stats.nPairs << "\n";
}
