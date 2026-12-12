# Access to environment variables and path tools
import os

# Load ResInsight Processing Server Client Library
import rips

# Connect to ResInsight instance
resinsight = rips.Instance.find()

# Set RESINSIGHT_TESTMODELS to the TestModels folder, or install the TestModels
# with ResInsight (RESINSIGHT_BUNDLE_TESTMODELS) to use the folder next to the executable
test_models_path = os.environ.get("RESINSIGHT_TESTMODELS") or os.path.join(
    os.path.dirname(os.environ["RESINSIGHT_EXECUTABLE"]), "TestModels"
)
path_name = os.path.join(test_models_path, "TEST10K_FLT_LGR_NNC/10KWithWellLog.rsp")

# Open a project
resinsight.project.open(path_name)
