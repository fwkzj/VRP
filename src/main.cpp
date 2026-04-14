#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "algorithm/local_search.h"
#include "algorithm/nearest_neighbor_constructor.h"
#include "algorithm/savings_constructor.h"
#include "experiment/evaluator.h"
#include "io/cvrplib_parser.h"
#include "solver/cvrp_solver.h"
#include "utils/timer.h"

namespace {

// CliOptions stores all command-line arguments after parsing.
struct CliOptions {
  std::string instance_path;             // Required path to .vrp instance file.
  std::string init_method = "savings";   // Initial constructor: nn or savings.
  std::string ls_method = "full";        // Local search mode: none or full.
  int max_iterations = 400;              // LS maximum iteration budget.
  int max_no_improve_iterations = 120;   // Early-stop on consecutive non-improving rounds.
  bool first_improvement = true;         // true: first-improvement, false: best-improvement.
  bool enable_or_opt = true;             // Enable Or-opt neighborhood.
  bool enable_two_opt_star = true;       // Enable 2-opt* neighborhood.
  int or_opt_max_segment_len = 3;        // Max moved segment length for Or-opt.
  bool randomize_operator_order = false; // Shuffle neighborhood order each iteration.
  int shake_moves = 0;                   // Number of random diversification moves.
  unsigned int seed = 2026;              // Deterministic RNG seed.
  bool quiet = false;                    // Suppress console summary when true.
  std::string result_csv;                // Optional CSV output path.
};

// Print command usage information.
void print_usage() {
  std::cout << "Usage:\n";
  std::cout << "  solve_cvrp --instance <path> [--init nn|savings] [--ls none|full]\n";
  std::cout << "             [--max-iter N] [--max-no-improve N] [--best-improvement]\n";
  std::cout << "             [--disable-or-opt] [--disable-two-opt-star] [--or-opt-max-len N]\n";
  std::cout << "             [--seed N] [--shake N] [--random-op-order] [--quiet]\n";
  std::cout << "             [--result-csv <path>]\n";
}

// Parse and validate command-line arguments.
CliOptions parse_args(const int argc, char* argv[]) {
  CliOptions opt;
  // Parse argv into typed fields inside CliOptions.
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--instance" && i + 1 < argc) {
      opt.instance_path = argv[++i];
    } else if (arg == "--init" && i + 1 < argc) {
      opt.init_method = argv[++i];
    } else if (arg == "--ls" && i + 1 < argc) {
      opt.ls_method = argv[++i];
    } else if (arg == "--max-iter" && i + 1 < argc) {
      opt.max_iterations = std::stoi(argv[++i]);
    } else if (arg == "--max-no-improve" && i + 1 < argc) {
      opt.max_no_improve_iterations = std::stoi(argv[++i]);
    } else if (arg == "--best-improvement") {
      opt.first_improvement = false;
    } else if (arg == "--disable-or-opt") {
      opt.enable_or_opt = false;
    } else if (arg == "--disable-two-opt-star") {
      opt.enable_two_opt_star = false;
    } else if (arg == "--or-opt-max-len" && i + 1 < argc) {
      opt.or_opt_max_segment_len = std::stoi(argv[++i]);
    } else if (arg == "--seed" && i + 1 < argc) {
      opt.seed = static_cast<unsigned int>(std::stoul(argv[++i]));
    } else if (arg == "--shake" && i + 1 < argc) {
      opt.shake_moves = std::stoi(argv[++i]);
    } else if (arg == "--random-op-order") {
      opt.randomize_operator_order = true;
    } else if (arg == "--quiet") {
      opt.quiet = true;
    } else if (arg == "--result-csv" && i + 1 < argc) {
      opt.result_csv = argv[++i];
    } else if (arg == "--help" || arg == "-h") {
      print_usage();
      std::exit(0);
    } else {
      throw std::runtime_error("Unknown argument: " + arg);
    }
  }

  // Validate parsed arguments before solve starts.
  if (opt.instance_path.empty()) {
    throw std::runtime_error("Missing required argument: --instance");
  }
  if (opt.init_method != "nn" && opt.init_method != "savings") {
    throw std::runtime_error("--init must be nn or savings");
  }
  if (opt.ls_method != "none" && opt.ls_method != "full") {
    throw std::runtime_error("--ls must be none or full");
  }
  if (opt.max_iterations <= 0) {
    throw std::runtime_error("--max-iter must be > 0");
  }
  if (opt.max_no_improve_iterations <= 0) {
    throw std::runtime_error("--max-no-improve must be > 0");
  }
  if (opt.or_opt_max_segment_len < 2 || opt.or_opt_max_segment_len > 6) {
    throw std::runtime_error("--or-opt-max-len must be in [2, 6]");
  }
  if (opt.shake_moves < 0) {
    throw std::runtime_error("--shake must be >= 0");
  }

  return opt;
}

// Append one run result row to CSV; create file/header when needed.
void maybe_append_csv(const std::string& path, const vrp::EvalResult& eval) {
  if (path.empty()) {
    return;
  }

  // Best-effort create output directory when user passes nested CSV path.
  const size_t slash_pos = path.find_last_of("/\\");
  if (slash_pos != std::string::npos) {
    const std::string dir = path.substr(0, slash_pos);
    if (!dir.empty()) {
#ifdef _WIN32
      _mkdir(dir.c_str());
#else
      mkdir(dir.c_str(), 0755);
#endif
    }
  }

  // Write header only for first row.
  const bool need_header = !std::ifstream(path).good();
  std::ofstream fout(path, std::ios::app);
  if (!fout) {
    throw std::runtime_error("Failed to open result csv file: " + path);
  }
  if (need_header) {
    fout << vrp::Evaluator::csv_header() << '\n';
  }
  fout << vrp::Evaluator::to_csv_row(eval) << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
  try {
    // 1) Parse CLI and load instance.
    const CliOptions opt = parse_args(argc, argv);
    const vrp::Instance instance = vrp::CVRPLIBParser::parse_file(opt.instance_path);

    // 2) Select initial solution constructor.
    std::unique_ptr<vrp::IInitialConstructor> constructor;
    if (opt.init_method == "nn") {
      constructor = std::make_unique<vrp::NearestNeighborConstructor>();
    } else {
      constructor = std::make_unique<vrp::SavingsConstructor>();
    }

    // 3) Map CLI options into LocalSearchConfig.
    vrp::LocalSearchConfig ls_cfg;
    ls_cfg.max_iterations = opt.max_iterations;
    ls_cfg.max_no_improve_iterations = opt.max_no_improve_iterations;
    ls_cfg.first_improvement = opt.first_improvement;
    ls_cfg.enable_or_opt = opt.enable_or_opt;
    ls_cfg.enable_two_opt_star = opt.enable_two_opt_star;
    ls_cfg.or_opt_max_segment_len = opt.or_opt_max_segment_len;
    ls_cfg.randomize_operator_order = opt.randomize_operator_order;
    ls_cfg.shake_moves = opt.shake_moves;
    ls_cfg.seed = opt.seed;

    if (opt.ls_method == "none") {
      ls_cfg.enable_relocate = false;
      ls_cfg.enable_swap = false;
      ls_cfg.enable_two_opt = false;
      ls_cfg.enable_or_opt = false;
      ls_cfg.enable_two_opt_star = false;
    }

    // 4) Run solver and measure runtime.
    vrp::CVRPSolver solver(std::move(constructor), vrp::LocalSearch(ls_cfg));
    vrp::Timer timer;
    const vrp::SolveOutput output = solver.solve(instance);
    const double runtime_ms = timer.elapsed_ms();

    // 5) Fill evaluation record for console and CSV export.
    vrp::EvalResult eval;
    eval.instance_name = instance.name.empty() ? opt.instance_path : instance.name;
    eval.init_method = opt.init_method;
    eval.ls_method = opt.ls_method;
    eval.seed = opt.seed;
    eval.max_iterations = opt.max_iterations;
    eval.max_no_improve_iterations = opt.max_no_improve_iterations;
    eval.first_improvement = opt.first_improvement;
    eval.enable_or_opt = ls_cfg.enable_or_opt;
    eval.enable_two_opt_star = ls_cfg.enable_two_opt_star;
    eval.or_opt_max_segment_len = opt.or_opt_max_segment_len;
    eval.randomize_operator_order = opt.randomize_operator_order;
    eval.shake_moves = opt.shake_moves;
    eval.initial_distance = output.initial.total_distance;
    eval.final_distance = output.improved.total_distance;
    eval.runtime_ms = runtime_ms;
    eval.iterations = output.search_stats.iterations;
    eval.feasible = output.improved.feasible;
    eval.search_stats = output.search_stats;
    for (const auto& route : output.improved.routes) {
      eval.route_loads.push_back(route.load);
    }

    // 6) Persist optional CSV and print optional text summary.
    maybe_append_csv(opt.result_csv, eval);

    if (!opt.quiet) {
      vrp::Evaluator::print_summary(eval, output.improved);
    }
    return eval.feasible ? 0 : 2;
  } catch (const std::exception& ex) {
    std::cerr << "Failed to solve CVRP: " << ex.what() << '\n';
    print_usage();
    return 1;
  }
}
