#!/usr/bin/env python3

from __future__ import annotations

import json
import math
import statistics
import sys
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Dict, Iterable, List, Optional, Sequence, Tuple

try:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    HAS_MATPLOTLIB = True
except ImportError:
    HAS_MATPLOTLIB = False


SPARKNOTES_FILENAME = "data-analysis-sparknotes.md"


@dataclass(frozen=True)
class Record:
    source_file: str
    base: int
    digits: int
    lower_bound: int
    upper_bound: int
    vertex_count: int
    edge_count: int
    possible_substitutions: int
    observed_prime_count: int
    interval_size: int
    observed_density: float
    degree_min: int
    degree_max: int
    degree_mean: float
    degree_sd: float
    degree_histogram: List[int]
    component_count: int
    component_size_histogram: List[int]
    largest_component_size: int
    largest_component_fraction: float
    average_shortest_path: float
    diameter: int
    pair_count: int
    shortest_path_method: str
    exact_vertex_threshold: int
    bfs_sample_count: int
    pair_sample_count: int


def warn(message: str) -> None:
    print(f"Warning: {message}", file=sys.stderr)


def usage() -> None:
    print(
        f"Usage: {Path(sys.argv[0]).name} <json_dir> [output_dir]",
        file=sys.stderr,
    )


def require_keys(data: Dict[str, Any], mapping: Sequence[Tuple[str, Sequence[str]]]) -> bool:
    for label, path in mapping:
        current: Any = data
        for key in path:
            if not isinstance(current, dict) or key not in current:
                warn(f"missing field '{'.'.join(path)}' ({label})")
                return False
            current = current[key]
    return True


def parse_record(path: Path) -> Optional[Record]:
    try:
        payload = json.loads(path.read_text(encoding="utf-8"))
    except json.JSONDecodeError as exc:
        warn(f"skipping malformed JSON file {path.name}: {exc}")
        return None

    required_paths = [
        ("metadata.base", ("metadata", "base")),
        ("metadata.digits", ("metadata", "digits")),
        ("metadata.lower_bound", ("metadata", "lower_bound")),
        ("metadata.upper_bound", ("metadata", "upper_bound")),
        ("graph.vertex_count", ("graph", "vertex_count")),
        ("graph.edge_count", ("graph", "edge_count")),
        (
            "graph.possible_digit_substitutions_per_vertex",
            ("graph", "possible_digit_substitutions_per_vertex"),
        ),
        ("prime_density.observed_prime_count", ("prime_density", "observed_prime_count")),
        ("prime_density.interval_size", ("prime_density", "interval_size")),
        ("prime_density.observed_density", ("prime_density", "observed_density")),
        ("degree_stats.min", ("degree_stats", "min")),
        ("degree_stats.max", ("degree_stats", "max")),
        ("degree_stats.mean", ("degree_stats", "mean")),
        ("degree_stats.standard_deviation", ("degree_stats", "standard_deviation")),
        ("degree_stats.histogram", ("degree_stats", "histogram")),
        ("component_stats.count", ("component_stats", "count")),
        ("component_stats.size_histogram", ("component_stats", "size_histogram")),
        (
            "component_stats.largest_component_size",
            ("component_stats", "largest_component_size"),
        ),
        (
            "component_stats.largest_component_fraction",
            ("component_stats", "largest_component_fraction"),
        ),
        (
            "largest_component_shortest_paths.average_shortest_path",
            ("largest_component_shortest_paths", "average_shortest_path"),
        ),
        ("largest_component_shortest_paths.diameter", ("largest_component_shortest_paths", "diameter")),
        ("largest_component_shortest_paths.pair_count", ("largest_component_shortest_paths", "pair_count")),
        ("largest_component_shortest_paths.method", ("largest_component_shortest_paths", "method")),
        (
            "approximation_settings.exact_vertex_threshold",
            ("approximation_settings", "exact_vertex_threshold"),
        ),
        ("approximation_settings.bfs_sample_count", ("approximation_settings", "bfs_sample_count")),
        ("approximation_settings.pair_sample_count", ("approximation_settings", "pair_sample_count")),
    ]
    if not require_keys(payload, required_paths):
        warn(f"skipping {path.name}")
        return None

    try:
        return Record(
            source_file=path.name,
            base=int(payload["metadata"]["base"]),
            digits=int(payload["metadata"]["digits"]),
            lower_bound=int(payload["metadata"]["lower_bound"]),
            upper_bound=int(payload["metadata"]["upper_bound"]),
            vertex_count=int(payload["graph"]["vertex_count"]),
            edge_count=int(payload["graph"]["edge_count"]),
            possible_substitutions=int(
                payload["graph"]["possible_digit_substitutions_per_vertex"]
            ),
            observed_prime_count=int(payload["prime_density"]["observed_prime_count"]),
            interval_size=int(payload["prime_density"]["interval_size"]),
            observed_density=float(payload["prime_density"]["observed_density"]),
            degree_min=int(payload["degree_stats"]["min"]),
            degree_max=int(payload["degree_stats"]["max"]),
            degree_mean=float(payload["degree_stats"]["mean"]),
            degree_sd=float(payload["degree_stats"]["standard_deviation"]),
            degree_histogram=[int(value) for value in payload["degree_stats"]["histogram"]],
            component_count=int(payload["component_stats"]["count"]),
            component_size_histogram=[
                int(value) for value in payload["component_stats"]["size_histogram"]
            ],
            largest_component_size=int(payload["component_stats"]["largest_component_size"]),
            largest_component_fraction=float(
                payload["component_stats"]["largest_component_fraction"]
            ),
            average_shortest_path=float(
                payload["largest_component_shortest_paths"]["average_shortest_path"]
            ),
            diameter=int(payload["largest_component_shortest_paths"]["diameter"]),
            pair_count=int(payload["largest_component_shortest_paths"]["pair_count"]),
            shortest_path_method=str(payload["largest_component_shortest_paths"]["method"]),
            exact_vertex_threshold=int(
                payload["approximation_settings"]["exact_vertex_threshold"]
            ),
            bfs_sample_count=int(payload["approximation_settings"]["bfs_sample_count"]),
            pair_sample_count=int(payload["approximation_settings"]["pair_sample_count"]),
        )
    except (TypeError, ValueError) as exc:
        warn(f"skipping {path.name} because a value has the wrong type: {exc}")
        return None


def load_records(json_dir: Path) -> List[Record]:
    records_by_key: Dict[Tuple[int, int], Record] = {}
    for path in sorted(json_dir.glob("*.json")):
        record = parse_record(path)
        if record is None:
            continue
        key = (record.base, record.digits)
        if key in records_by_key:
            warn(
                f"duplicate data for base={record.base}, digits={record.digits}; "
                f"keeping {path.name}"
            )
        records_by_key[key] = record
    return sorted(records_by_key.values(), key=lambda item: (item.base, item.digits))


def format_float(value: float, digits: int = 3) -> str:
    return f"{value:.{digits}f}"


def format_number(value: float) -> str:
    if math.isclose(value, round(value), abs_tol=1e-9):
        return str(int(round(value)))
    return format_float(value)


def mean_or_zero(values: Iterable[float]) -> float:
    values_list = list(values)
    return statistics.mean(values_list) if values_list else 0.0


def pi_estimate(x: float) -> float:
    if x <= 1.0:
        return 0.0
    return x / math.log(x)


def prime_interval_estimate(lower_bound: int, upper_bound: int) -> float:
    return max(0.0, pi_estimate(float(upper_bound)) - pi_estimate(float(lower_bound)))


def grouped_series(
    records: Sequence[Record],
    x_field: str,
    group_field: str,
    y_field: str,
) -> Dict[int, List[Tuple[int, float]]]:
    grouped: Dict[int, List[Tuple[int, float]]] = defaultdict(list)
    for record in records:
        grouped[getattr(record, group_field)].append(
            (getattr(record, x_field), float(getattr(record, y_field)))
        )
    for key in grouped:
        grouped[key].sort(key=lambda pair: pair[0])
    return dict(grouped)


def plot_grouped_lines(
    grouped: Dict[int, List[Tuple[int, float]]],
    xlabel: str,
    ylabel: str,
    title: str,
    output_path: Path,
    group_label_prefix: str,
) -> None:
    if not HAS_MATPLOTLIB:
        return

    plt.figure(figsize=(8, 5))
    for group_value, points in sorted(grouped.items()):
        xs = [point[0] for point in points]
        ys = [point[1] for point in points]
        plt.plot(xs, ys, marker="o", label=f"{group_label_prefix} {group_value}")
    plt.xlabel(xlabel)
    plt.ylabel(ylabel)
    plt.title(title)
    plt.grid(True, linestyle="--", alpha=0.4)
    if grouped:
        plt.legend()
    plt.tight_layout()
    plt.savefig(output_path)
    plt.close()


def plot_histogram_from_counts(
    counts: Sequence[int],
    xlabel: str,
    ylabel: str,
    title: str,
    output_path: Path,
) -> None:
    if not HAS_MATPLOTLIB:
        return

    xs = list(range(len(counts)))
    ys = list(counts)
    plt.figure(figsize=(8, 5))
    plt.bar(xs, ys)
    plt.xlabel(xlabel)
    plt.ylabel(ylabel)
    plt.title(title)
    plt.tight_layout()
    plt.savefig(output_path)
    plt.close()


def create_plots(records: Sequence[Record], output_dir: Path) -> List[str]:
    if not HAS_MATPLOTLIB:
        return ["matplotlib is not installed; skipped plot generation."]

    plots_dir = output_dir / "plots"
    degree_hist_dir = plots_dir / "degree-distributions"
    component_hist_dir = plots_dir / "component-size-distributions"
    degree_hist_dir.mkdir(parents=True, exist_ok=True)
    component_hist_dir.mkdir(parents=True, exist_ok=True)

    plot_grouped_lines(
        grouped_series(records, "base", "digits", "degree_mean"),
        "Base",
        "Average Degree",
        "Average Degree vs Base",
        plots_dir / "average-degree-vs-base.png",
        "digits=",
    )
    plot_grouped_lines(
        grouped_series(records, "digits", "base", "degree_mean"),
        "Digits",
        "Average Degree",
        "Average Degree vs Digits",
        plots_dir / "average-degree-vs-digits.png",
        "base=",
    )
    plot_grouped_lines(
        grouped_series(records, "base", "digits", "component_count"),
        "Base",
        "Connected Components",
        "Connected Components vs Base",
        plots_dir / "components-vs-base.png",
        "digits=",
    )
    plot_grouped_lines(
        grouped_series(records, "digits", "base", "component_count"),
        "Digits",
        "Connected Components",
        "Connected Components vs Digits",
        plots_dir / "components-vs-digits.png",
        "base=",
    )
    plot_grouped_lines(
        grouped_series(records, "base", "digits", "largest_component_fraction"),
        "Base",
        "Largest Component Fraction",
        "Largest Component Fraction vs Base",
        plots_dir / "largest-component-fraction-vs-base.png",
        "digits=",
    )
    plot_grouped_lines(
        grouped_series(records, "digits", "base", "largest_component_fraction"),
        "Digits",
        "Largest Component Fraction",
        "Largest Component Fraction vs Digits",
        plots_dir / "largest-component-fraction-vs-digits.png",
        "base=",
    )
    plot_grouped_lines(
        grouped_series(records, "base", "digits", "average_shortest_path"),
        "Base",
        "Average Shortest Path",
        "Average Shortest Path vs Base",
        plots_dir / "average-shortest-path-vs-base.png",
        "digits=",
    )
    plot_grouped_lines(
        grouped_series(records, "digits", "base", "average_shortest_path"),
        "Digits",
        "Average Shortest Path",
        "Average Shortest Path vs Digits",
        plots_dir / "average-shortest-path-vs-digits.png",
        "base=",
    )
    plot_grouped_lines(
        grouped_series(records, "base", "digits", "diameter"),
        "Base",
        "Diameter",
        "Largest Component Diameter vs Base",
        plots_dir / "diameter-vs-base.png",
        "digits=",
    )
    plot_grouped_lines(
        grouped_series(records, "digits", "base", "diameter"),
        "Digits",
        "Diameter",
        "Largest Component Diameter vs Digits",
        plots_dir / "diameter-vs-digits.png",
        "base=",
    )

    for record in records:
        stem = f"{record.base}b-{record.digits}d"
        plot_histogram_from_counts(
            record.degree_histogram,
            "Degree",
            "Vertex Count",
            f"Degree Distribution ({stem})",
            degree_hist_dir / f"{stem}-degree-distribution.png",
        )
        plot_histogram_from_counts(
            record.component_size_histogram,
            "Component Size",
            "Number of Components",
            f"Component Size Distribution ({stem})",
            component_hist_dir / f"{stem}-component-size-distribution.png",
        )

    return [f"saved plots under {plots_dir}"]


def component_sizes_from_histogram(histogram: Sequence[int]) -> List[int]:
    sizes: List[int] = []
    for size, count in enumerate(histogram):
        sizes.extend([size] * count)
    return sizes


def overall_means_by(records: Sequence[Record], attribute: str, value_attribute: str) -> List[Tuple[int, float]]:
    grouped: Dict[int, List[float]] = defaultdict(list)
    for record in records:
        grouped[int(getattr(record, attribute))].append(float(getattr(record, value_attribute)))
    return sorted((key, statistics.mean(values)) for key, values in grouped.items())


def trend_description(points: Sequence[Tuple[int, float]]) -> str:
    if len(points) < 2:
        return "not enough data to infer a trend"
    first = points[0][1]
    last = points[-1][1]
    if math.isclose(first, last, rel_tol=0.05, abs_tol=0.05):
        return "stays fairly stable overall"
    if last > first:
        return "generally increases overall"
    return "generally decreases overall"


def describe_extreme(records: Sequence[Record], value_attribute: str, label: str) -> str:
    minimum = min(records, key=lambda item: getattr(item, value_attribute))
    maximum = max(records, key=lambda item: getattr(item, value_attribute))
    min_value = float(getattr(minimum, value_attribute))
    max_value = float(getattr(maximum, value_attribute))
    return (
        f"{label} ranges from {format_number(min_value)} at base {minimum.base}, digits "
        f"{minimum.digits} to {format_number(max_value)} at base {maximum.base}, "
        f"digits {maximum.digits}."
    )


def prime_density_summary(records: Sequence[Record]) -> str:
    ratios = []
    for record in records:
        estimate = prime_interval_estimate(record.lower_bound, record.upper_bound)
        if estimate > 0:
            ratios.append(record.observed_prime_count / estimate)
    if not ratios:
        return "Prime number theorem comparison was unavailable for the sampled ranges."
    return (
        f"Observed prime counts are typically within a factor of "
        f"{format_float(min(ratios))} to {format_float(max(ratios))} of the simple "
        f"prime-number-theorem estimate, with a median ratio of "
        f"{format_float(statistics.median(ratios))}."
    )


def average_component_size(records: Sequence[Record]) -> float:
    sizes = []
    for record in records:
        sizes.extend(component_sizes_from_histogram(record.component_size_histogram))
    return mean_or_zero(float(size) for size in sizes)


def write_sparknotes(records: Sequence[Record], output_dir: Path, plot_notes: Sequence[str]) -> Path:
    sparknotes_path = output_dir / SPARKNOTES_FILENAME

    degree_base_means = overall_means_by(records, "base", "degree_mean")
    degree_digit_means = overall_means_by(records, "digits", "degree_mean")
    largest_fraction_base_means = overall_means_by(
        records, "base", "largest_component_fraction"
    )
    component_base_means = overall_means_by(records, "base", "component_count")
    component_digit_means = overall_means_by(records, "digits", "component_count")
    shortest_path_records = [record for record in records if record.pair_count > 0]
    approximate_count = sum(
        1 for record in shortest_path_records if record.shortest_path_method != "exact"
    )

    median_degree_sd = statistics.median(record.degree_sd for record in records)
    median_largest_fraction = statistics.median(
        record.largest_component_fraction for record in records
    )

    lines = [
        "# Data Analysis Sparknotes",
        "",
        "## Average degree in (d,b)-prime ladder graphs",
        (
            f"- Analysed {len(records)} graph summaries covering bases "
            f"{min(record.base for record in records)} to {max(record.base for record in records)} "
            f"and digits {min(record.digits for record in records)} to "
            f"{max(record.digits for record in records)}."
        ),
        f"- {describe_extreme(records, 'degree_mean', 'Average degree')}",
        (
            f"- Averaging across digit counts, the mean degree by base {trend_description(degree_base_means)}; "
            f"averaging across bases, the mean degree by digits {trend_description(degree_digit_means)}."
        ),
        (
            f"- Degree distributions are usually concentrated near their mean rather than widely spread out: "
            f"the median degree standard deviation is {format_float(median_degree_sd)}."
        ),
        (
            f"- This behaviour is plausible because each vertex only has "
            f"`digits * (base - 1)` possible one-digit substitutions, and only a fraction of those candidates are prime."
        ),
        f"- {prime_density_summary(records)}",
        "",
        "## Connected components",
        f"- {describe_extreme(records, 'component_count', 'The number of connected components')}",
        (
            f"- Averaging across digit counts, component counts by base {trend_description(component_base_means)}; "
            f"averaging across bases, component counts by digits {trend_description(component_digit_means)}."
        ),
        (
            f"- The median fractional size of the largest connected component is "
            f"{format_float(median_largest_fraction)}, so many sampled graphs keep a substantial giant component even when smaller components exist."
        ),
        (
            f"- The mean component size across all recorded components is "
            f"{format_float(average_component_size(records))}, but the histograms should be checked to see whether that average is driven by one giant component plus many tiny ones."
        ),
        (
            "- A theoretical explanation to discuss in the report is the competition between more available digit substitutions as the base grows and the irregular spacing of primes, which can either connect components together or leave isolated clusters."
        ),
        "",
        "## Shortest paths in the largest connected component",
        (
            f"- {describe_extreme(shortest_path_records, 'average_shortest_path', 'Average shortest path')}"
            if shortest_path_records
            else "- No shortest-path samples were available."
        ),
        (
            f"- {describe_extreme(shortest_path_records, 'diameter', 'Largest-component diameter')}"
            if shortest_path_records
            else "- No diameter samples were available."
        ),
        (
            f"- Shortest-path statistics used approximate sampling for {approximate_count} out of "
            f"{len(shortest_path_records)} analysed graphs; treat those averages and diameters as estimates rather than exact values."
        ),
        (
            "- In the report, compare path lengths with how connected the largest component is: denser graphs usually have shorter average paths and smaller diameters."
        ),
        "",
        "## Own question: How does the fractional size of the largest connected component change as base increases?",
        (
            f"- Averaging across digit counts, the largest-component fraction by base "
            f"{trend_description(largest_fraction_base_means)}."
        ),
        f"- {describe_extreme(records, 'largest_component_fraction', 'Largest-component fraction')}",
        (
            "- This is a good place to relate the data back to connectivity: if the giant component fraction rises with base, more prime-preserving digit substitutions are creating a more connected graph."
        ),
        "",
        "## Plot generation",
    ]

    for note in plot_notes:
        lines.append(f"- {note}")

    sparknotes_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return sparknotes_path


def main() -> int:
    if len(sys.argv) < 2 or len(sys.argv) > 3:
        usage()
        return 1

    json_dir = Path(sys.argv[1]).expanduser().resolve()
    output_dir = (
        Path(sys.argv[2]).expanduser().resolve()
        if len(sys.argv) == 3
        else json_dir
    )

    if not json_dir.is_dir():
        print(f"JSON directory '{json_dir}' does not exist.", file=sys.stderr)
        return 1

    output_dir.mkdir(parents=True, exist_ok=True)
    records = load_records(json_dir)
    if not records:
        print(f"No valid JSON files were found in '{json_dir}'.", file=sys.stderr)
        return 1

    plot_notes = create_plots(records, output_dir)
    sparknotes_path = write_sparknotes(records, output_dir, plot_notes)

    print(f"Loaded {len(records)} JSON files from {json_dir}")
    for note in plot_notes:
        print(note)
    print(f"Wrote sparknotes to {sparknotes_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
