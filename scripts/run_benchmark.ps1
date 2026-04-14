param(
  [string]$InstancesDir = "data/benchmarks",
  [string]$SolverPath = "build/solve_cvrp.exe",
  [string]$OutputCsv = "results/benchmark.csv",
  [int[]]$Seeds = @(2026, 2027, 2028)
)

if (-not (Test-Path $SolverPath)) {
  throw "Solver binary not found: $SolverPath"
}
if (-not (Test-Path $InstancesDir)) {
  throw "Instances directory not found: $InstancesDir"
}

$outputDir = Split-Path -Parent $OutputCsv
if ($outputDir -and -not (Test-Path $outputDir)) {
  New-Item -ItemType Directory -Path $outputDir | Out-Null
}

if (Test-Path $OutputCsv) {
  Remove-Item -Path $OutputCsv -Force
}

$inits = @("nn", "savings")
$lsModes = @("full")
$preferred = @("small_n30.vrp", "medium_n80.vrp", "large_n120.vrp")
$instances = Get-ChildItem -Path $InstancesDir -Filter *.vrp | Where-Object {
  $preferred -contains $_.Name
}
if ($instances.Count -eq 0) {
  $instances = Get-ChildItem -Path $InstancesDir -Filter *.vrp
}

foreach ($file in $instances) {
  foreach ($init in $inits) {
    foreach ($ls in $lsModes) {
      foreach ($seed in $Seeds) {
        Write-Host "Running $($file.Name) init=$init ls=$ls seed=$seed"
        & $SolverPath `
          --instance $file.FullName `
          --init $init `
          --ls $ls `
          --max-iter 500 `
          --seed $seed `
          --shake 2 `
          --random-op-order `
          --quiet `
          --result-csv $OutputCsv
      }
    }
  }
}

Write-Host "Benchmark finished. CSV saved to $OutputCsv"
