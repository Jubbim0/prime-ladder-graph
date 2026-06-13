#ifndef PRIME_GRAPH_HPP
#define PRIME_GRAPH_HPP

#include <vector>

#define MAX_VERTICES_FOR_EXACT (5000)
#define N_PAIR_SAMPLES_FOR_APPROX (500)
#define N_BFS_SAMPLES_FOR_APPROX (100)

struct Graph {
    int digits;
    int base;
    int lower;
    int upper;

    std::vector<char> isPrime;
    std::vector<int> powers;

    std::vector<int> primes; // primes in order of appearance, eg. d=2 -> primes[0] = 11, primes[1] = 13
    std::vector<int> primesToID; // reverse of primes eg. d=2 -> primesToID[11] = 0, primesToID[13] = 1, primesToID[12] = -1 (not prime)
    std::vector<std::vector<int>> adjList;
};

Graph buildPrimeLadder(int digits, int base);

std::vector<int> shortestPath(int a, int b, const Graph& primeGraph);
int powerInt(int base, int exponent);

struct DegreeStats {
    int minDeg;
    int maxDeg;
    double meanDeg;
    double sdDeg;
    std::vector<int> distribution;
};

DegreeStats computeDegreeStats(const Graph& primeGraph);
void printDegreeStats(const DegreeStats& stats);

struct ComponentInfo {
    int nComponents;
    std::vector<int> componentIDs; // componentIDs[i] = componentID vertex of primes[i]
    std::vector<int> sizeDistribution; // sizeDistribution[i] = number of components of size i
    std::vector<int> largestComponentVertices; // vertex IDs for the largest component
    double fractionalLargestComponentSize;
};

ComponentInfo buildComponents(const Graph& primeGraph);
void printComponentStats(const ComponentInfo& componentInfo);

/* std::vector<int> generateComponentIDs(const Graph& primeGraph);
std::vector<std::vector<int>> generateComponents(const std::vector<int>& componentIDs, const Graph& graph); */


struct LargestComponentStats {
    double averageShortestPath;
    int diameter;
    long long nPairs;
};

// LargestComponentStats computeLargestComponentStats(const Graph& primeGraph, const std::vector<int>& vertices);
LargestComponentStats computeExactLargestComponentStats(const Graph& primeGraph, const std::vector<int>& vertices);
LargestComponentStats computeApproximateLargestComponentStats(const Graph& primeGraph, const std::vector<int>& vertices);
void printExactLargestComponentStats(const LargestComponentStats& stats);
void printApproximateLargestComponentStats(const LargestComponentStats& stats);

#endif      // PRIME_LADDER_HPP
