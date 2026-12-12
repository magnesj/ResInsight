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
path_name = os.path.join(
    test_models_path, "TEST10K_FLT_LGR_NNC/TEST10K_FLT_LGR_NNC.EGRID"
)
case = resinsight.project.load_case(path_name)

# Save the project to file
home_dir = os.path.expanduser("~")
project_path = home_dir + "/new-project.rsp"
print("Saving project to: ", project_path)
resinsight.project.save(project_path)
