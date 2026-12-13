# ResInsight Processing Server - rips

A Python interface for the ResInsight visualization and post-processing suite for Reservoir Simulations

[Learn More](https://www.resinsight.org)

## Running the examples

The scripts in `rips/PythonExamples` are run by `rips/tests/test_examples.py` against a ResInsight instance started by pytest. Run it from the `rips` folder:

```
RESINSIGHT_EXECUTABLE=<build>/ResInsight python -m pytest tests/test_examples.py --console
```

Examples locate test data with `rips.test_models_path()`. It uses the `RESINSIGHT_TESTMODELS` environment variable, falling back to a `TestModels` folder next to the ResInsight executable. Examples that cannot run in CI are listed with a reason in `SKIPPED_EXAMPLES` in the test. Examples that start their own ResInsight instance are skipped unless `RIPS_RUN_LAUNCHING_EXAMPLES` is set, because they hang on headless CI runners.
