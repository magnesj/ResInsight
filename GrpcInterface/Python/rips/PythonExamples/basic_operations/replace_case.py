# Load ResInsight Processing Server Client Library
import os

import rips

# Connect to ResInsight instance
resinsight = rips.Instance.find()
# Example code
print("ResInsight version: " + resinsight.version_string())

# Set RESINSIGHT_TESTMODELS to the TestModels folder, or install the TestModels
# with ResInsight (RESINSIGHT_BUNDLE_TESTMODELS) to use the folder next to the executable
test_models_path = os.environ.get("RESINSIGHT_TESTMODELS") or os.path.join(
    os.path.dirname(os.environ["RESINSIGHT_EXECUTABLE"]), "TestModels"
)

case = resinsight.project.case(case_id=0)
case.replace_grid(
    new_grid_file=os.path.join(
        test_models_path, "Case_with_10_timesteps", "Real0", "BRUGGE_0000.EGRID"
    )
)

# The project is reloaded, so retrieve the case object again
case = resinsight.project.case(case_id=0)
print("New case name: " + case.name)
