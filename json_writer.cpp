#include "json_writer.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

#ifdef OUTPUT_DIR
std::string histogramToJSON(const std::vector<int>& histogram) {
  std::ostringstream out;
  out << "[";
  for (std::size_t i = 0; i < histogram.size(); ++i) {
    if (i > 0) {
      out << ", ";
    }
    out << histogram[i];
  }
  out << "]";
  return out.str();
}

long long countEdges(const Graph& graph) {
  long long directedEdgeCount = 0;
  for (const std::vector<int>& neighbours : graph.adjList) {
    directedEdgeCount += static_cast<long long>(neighbours.size());
  }
  return directedEdgeCount / 2;
}
#endif

#ifndef OUTPUT_DIR
void writeNoOp(const Graph&,
               const DegreeStats&,
               const ComponentInfo&,
               const LargestComponentStats&) {
}
#endif

}  // namespace

void writeResultsToJSON(const Graph& graph,
                        const DegreeStats& degStats,
                        const ComponentInfo& compInfo,
                        const LargestComponentStats& largestCompStats) {
#ifndef OUTPUT_DIR
  writeNoOp(graph, degStats, compInfo, largestCompStats);
#else
  const std::filesystem::path outputDirectory(OUTPUT_DIR);
  std::error_code errorCode;
  std::filesystem::create_directories(outputDirectory, errorCode);
  if (errorCode) {
    std::cerr << "Failed to create output directory '" << outputDirectory.string()
              << "': " << errorCode.message() << "\n";
    return;
  }

  const std::filesystem::path outputFile =
      outputDirectory /
      (std::to_string(graph.base) + "b-" + std::to_string(graph.digits) +
       "d-prime-ladder.json");
  std::ofstream out(outputFile);
  if (!out) {
    std::cerr << "Failed to open JSON output file '"
              << outputFile.string() << "' for writing.\n";
    return;
  }

  const int vertexCount = static_cast<int>(graph.primes.size());
  const long long edgeCount = countEdges(graph);
  const int intervalSize = graph.upper - graph.lower;
  const double observedPrimeDensity =
      intervalSize > 0
          ? static_cast<double>(vertexCount) / static_cast<double>(intervalSize)
          : 0.0;
  const int largestComponentSize =
      static_cast<int>(compInfo.largestComponentVertices.size());
  const bool usedApproximation =
      largestComponentSize > MAX_VERTICES_FOR_EXACT;
  const std::string method = usedApproximation ? "approximate" : "exact";

  out << std::fixed << std::setprecision(10);
  out << "{\n"
      << "  \"metadata\": {\n"
      << "    \"base\": " << graph.base << ",\n"
      << "    \"digits\": " << graph.digits << ",\n"
      << "    \"lower_bound\": " << graph.lower << ",\n"
      << "    \"upper_bound\": " << graph.upper << "\n"
      << "  },\n"
      << "  \"graph\": {\n"
      << "    \"vertex_count\": " << vertexCount << ",\n"
      << "    \"edge_count\": " << edgeCount << ",\n"
      << "    \"possible_digit_substitutions_per_vertex\": "
      << graph.digits * (graph.base - 1) << "\n"
      << "  },\n"
      << "  \"prime_density\": {\n"
      << "    \"observed_prime_count\": " << vertexCount << ",\n"
      << "    \"interval_size\": " << intervalSize << ",\n"
      << "    \"observed_density\": " << observedPrimeDensity << "\n"
      << "  },\n"
      << "  \"degree_stats\": {\n"
      << "    \"min\": " << degStats.minDeg << ",\n"
      << "    \"max\": " << degStats.maxDeg << ",\n"
      << "    \"mean\": " << degStats.meanDeg << ",\n"
      << "    \"standard_deviation\": " << degStats.sdDeg << ",\n"
      << "    \"histogram\": " << histogramToJSON(degStats.distribution)
      << "\n"
      << "  },\n"
      << "  \"component_stats\": {\n"
      << "    \"count\": " << compInfo.nComponents << ",\n"
      << "    \"size_histogram\": " << histogramToJSON(compInfo.sizeDistribution)
      << ",\n"
      << "    \"largest_component_size\": " << largestComponentSize << ",\n"
      << "    \"largest_component_fraction\": "
      << compInfo.fractionalLargestComponentSize << "\n"
      << "  },\n"
      << "  \"largest_component_shortest_paths\": {\n"
      << "    \"average_shortest_path\": "
      << largestCompStats.averageShortestPath << ",\n"
      << "    \"diameter\": " << largestCompStats.diameter << ",\n"
      << "    \"pair_count\": " << largestCompStats.nPairs << ",\n"
      << "    \"method\": \"" << method << "\"\n"
      << "  },\n"
      << "  \"approximation_settings\": {\n"
      << "    \"exact_vertex_threshold\": " << MAX_VERTICES_FOR_EXACT << ",\n"
      << "    \"bfs_sample_count\": " << N_BFS_SAMPLES_FOR_APPROX << ",\n"
      << "    \"pair_sample_count\": " << N_PAIR_SAMPLES_FOR_APPROX << "\n"
      << "  }\n"
      << "}\n";
#endif
}
