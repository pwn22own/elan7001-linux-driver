# Engineering Benchmarks

## Observed results

| Experiment | Result |
|---|---|
| Clean source build | 111/111 build steps |
| Enrollment | 7/7 samples |
| Template consistency | 42/42 directional comparisons |
| Live identification | 3/3 expected results |
| Fault injection | 4/4 expected results |
| Mixed gallery rejection | Passed |
| KDE Plasma unlock | Demonstrated |
| Experimental sudo authentication | Demonstrated |

Selected local matching operations took approximately
4-7 milliseconds.

This excludes sensor acquisition, feature extraction
and authentication overhead.

## Scientific limitations

The experiments used a limited dataset from one person.

These results do not establish population-level false
acceptance or false rejection rates.

Independent security evaluation and liveness detection
are not available.

The original biometric datasets are intentionally private.

## Automated unit tests

- Total: 39
- Passed: 5
- Failed: 0
- Skipped: 34

Driver emulation tests were skipped because introspection
was disabled. These results do not establish complete
driver test coverage.
