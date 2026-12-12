# Access to environment variables
import os
import tempfile

# Load ResInsight Processing Server Client Library
import rips

# Connect to ResInsight instance
resinsight = rips.Instance.launch()

# Set RESINSIGHT_TESTMODELS to the TestModels folder, or install the TestModels
# with ResInsight (RESINSIGHT_BUNDLE_TESTMODELS) to use the folder next to the executable
test_models_path = os.environ.get("RESINSIGHT_TESTMODELS") or os.path.join(
    os.path.dirname(os.environ["RESINSIGHT_EXECUTABLE"]), "TestModels"
)
path_name = os.path.join(
    test_models_path, "TEST10K_FLT_LGR_NNC/TEST10K_FLT_LGR_NNC.EGRID"
)

# Load an example case
case = resinsight.project.load_case(path_name)

# Get a view, a case loaded from a script has no view until one is created
views = case.views()
view1 = views[0] if views else case.create_view()

# Set the time step for view1 only
view1.set_time_step(time_step=2)

# Set cell result to SOIL
view1.apply_cell_result(
    result_type=rips.PropertyType.DYNAMIC_NATIVE, result_variable="SOIL"
)

# Set export folder for snapshots
export_folder = tempfile.mkdtemp()
resinsight.set_export_folder(export_type="SNAPSHOTS", path=export_folder)

# Export all snapshots
resinsight.project.export_snapshots(width=800, height=600)

# Export the cell result currently shown in the view
view1.export_current_property(export_file=os.path.join(export_folder, "SOIL.grdecl"))

resinsight.exit()
