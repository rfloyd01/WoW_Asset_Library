# Validation runner

Extract the validation directory into the repository root. Run from PowerShell at the repository root.

For the current W2.6–W2.8 remaining checks (builds/tests/benchmarks already performed):

```powershell
.\validation\RunValidation.ps1 -FunctionalOnly -ReferenceExportRoot 'C:\Users\Bobby\Documents\wowExportTest'
```

Default inputs are repository resources/models/wow.export. To use the exact external tree from the earlier manual baseline, append `-ExportRoot 'C:\Users\Bobby\wow.export'`. Ensure the inputs are identical before comparing. If PowerShell blocks local scripts, review the script and use `Unblock-File -LiteralPath .\validation\RunValidation.ps1` if appropriate under your execution policy.

Full run: `.\validation\RunValidation.ps1`. Optional switches: `-SkipBuild`, `-SkipUnitTests`, `-SkipBenchmarks`, `-BenchmarksOnly`, `-FunctionalOnly`. Benchmark-only mode uses existing Release binary. Five runs are logged, not statistically aggregated. Only rock/tree are benchmarked by the existing executable. Skipping builds means the caller must ensure binaries are current. The latest log is overwritten each run; archive it before rerunning if needed. Generated exports use unique directories. No snapshots are regenerated and no commits are made.

Upload ValidationResults.log. Review snapshot status for untracked files, compare inspection records to the original logs (statue 1390 vertices/1092 indices/6 resolved batches; waterfall 902/1008/0 resolved batches, bounds mismatch; LOD triangles 257/195/147), and compare Blender visuals manually. Hash mismatches require review, including path-dependent text. Automated PASS is not a complete regression signoff. The script checks command exit codes and required OBJ/MTL files, not every semantic output field. Expected Waterfall rejection requires nonzero exit and the exact known diagnostic. Reference comparisons currently cover statue and waterfall only. Rock/tree automated snapshots remain covered by CTest.

The script has not been executed on Windows in the authoring environment. No production code changes are included.
