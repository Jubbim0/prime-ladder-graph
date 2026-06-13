#!/usr/bin/env bash

set -u

usage() {
  echo "Usage: $0 <explore_executable> <min_digits> <max_digits> <min_base> <max_base> [max_parallel] [log_dir]" >&2
  echo "   or: $0 <explore_executable> <min_digits> <max_digits> <min_base> <max_base> [log_dir]" >&2
}

is_nonnegative_integer() {
  [[ "$1" =~ ^[0-9]+$ ]]
}

detect_parallelism() {
  local detected
  detected=$(getconf _NPROCESSORS_ONLN 2>/dev/null || true)
  if [[ -z "$detected" ]] || ! is_nonnegative_integer "$detected" || (( detected <= 0 )); then
    detected=2
  fi
  echo "$detected"
}

wait_for_available_slot() {
  local running_jobs
  while true; do
    running_jobs=$(jobs -pr | wc -l | tr -d ' ')
    if (( running_jobs < max_parallel )); then
      return
    fi
    sleep 0.1
  done
}

if [[ $# -lt 5 || $# -gt 7 ]]; then
  usage
  exit 1
fi

explore_executable=$1
min_digits=$2
max_digits=$3
min_base=$4
max_base=$5
max_parallel=$(detect_parallelism)
log_dir=""

if [[ $# -ge 6 ]]; then
  if is_nonnegative_integer "$6"; then
    max_parallel=$6
    if [[ $# -eq 7 ]]; then
      log_dir=$7
    fi
  else
    log_dir=$6
    if [[ $# -eq 7 ]]; then
      usage
      exit 1
    fi
  fi
fi

if [[ ! -x "$explore_executable" ]]; then
  echo "Executable '$explore_executable' does not exist or is not executable." >&2
  exit 1
fi

for value in "$min_digits" "$max_digits" "$min_base" "$max_base"; do
  if ! is_nonnegative_integer "$value"; then
    echo "All digit/base bounds must be non-negative integers." >&2
    exit 1
  fi
done

if ! is_nonnegative_integer "$max_parallel" || (( max_parallel <= 0 )); then
  echo "max_parallel must be a positive integer." >&2
  exit 1
fi

if (( min_digits <= 0 || min_base < 2 )); then
  echo "Digit bounds must be positive and base bounds must be at least 2." >&2
  exit 1
fi

if (( min_digits > max_digits || min_base > max_base )); then
  echo "Minimum bounds must not exceed maximum bounds." >&2
  exit 1
fi

if [[ -n "$log_dir" ]]; then
  mkdir -p "$log_dir" || {
    echo "Failed to create log directory '$log_dir'." >&2
    exit 1
  }
fi

status_dir=$(mktemp -d "${TMPDIR:-/tmp}/prime-ladder-batch.XXXXXX") || {
  echo "Failed to create a temporary status directory." >&2
  exit 1
}

cleanup() {
  rm -rf "$status_dir"
}
trap cleanup EXIT

echo "Running inclusive sweep over digits ${min_digits}-${max_digits} and bases ${min_base}-${max_base}."
echo "Launching up to ${max_parallel} graph explorations in parallel."
echo "Per-run failures are logged and the batch continues; the script exits non-zero if any run fails."

total_runs=0
pid_count=0
declare -a pids
declare -a run_labels
declare -a run_logs

for (( digits=min_digits; digits<=max_digits; digits++ )); do
  for (( base=min_base; base<=max_base; base++ )); do
    total_runs=$((total_runs + 1))
    wait_for_available_slot

    run_label="digits=${digits}, base=${base}"
    echo "[${total_runs}] Launching ${run_label}"

    if [[ -n "$log_dir" ]]; then
      run_log="${log_dir}/${base}b-${digits}d.log"
      (
        "$explore_executable" "$digits" "$base" >"$run_log" 2>&1
        echo $? >"${status_dir}/${base}b-${digits}d.status"
      ) &
    else
      run_log=""
      (
        "$explore_executable" "$digits" "$base"
        echo $? >"${status_dir}/${base}b-${digits}d.status"
      ) &
    fi

    pids[$pid_count]=$!
    run_labels[$pid_count]=$run_label
    run_logs[$pid_count]=$run_log
    pid_count=$((pid_count + 1))
  done
done

failed_runs=0

for (( i=0; i<pid_count; i++ )); do
  pid=${pids[$i]}
  wait "$pid"

  run_label=${run_labels[$i]}
  run_log=${run_logs[$i]}
  digits=${run_label#digits=}
  digits=${digits%%,*}
  base=${run_label##*base=}
  status_file="${status_dir}/${base}b-${digits}d.status"
  status=1

  if [[ -f "$status_file" ]]; then
    status=$(cat "$status_file")
  fi

  if (( status != 0 )); then
    failed_runs=$((failed_runs + 1))
    echo "Run failed for ${run_label} with exit code ${status}." >&2
    if [[ -n "$run_log" ]]; then
      echo "See ${run_log} for details." >&2
    fi
  fi
done

echo "Completed ${total_runs} runs with ${failed_runs} failures."

if (( failed_runs != 0 )); then
  exit 1
fi
