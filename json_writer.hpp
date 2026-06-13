#ifndef JSON_WRITER_HPP
#define JSON_WRITER_HPP

#include "prime_graph.hpp"

#define OUTPUT_DIR "/Users/wjubb/Documents/repos/School/DSA_31251/A3-copy/Json-Output"

void writeResultsToJSON(const Graph& graph,
                        const DegreeStats& degStats,
                        const ComponentInfo& compInfo,
                        const LargestComponentStats& largestCompStats);

#endif  // JSON_WRITER_HPP
