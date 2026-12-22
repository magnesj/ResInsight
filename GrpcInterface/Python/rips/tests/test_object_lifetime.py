import sys
import os

import grpc
import pytest

sys.path.insert(1, os.path.join(sys.path[0], "../../"))
import rips


def test_well_path(rips_instance, initialize_test):
    well_path_coll = rips_instance.project.well_path_collection()
    assert len(well_path_coll.well_paths()) == 0

    well_path = well_path_coll.add_new_object(rips.ModeledWellPath)
    well_path2 = well_path_coll.add_new_object(rips.ModeledWellPath)
    assert len(well_path_coll.well_paths()) == 2

    well_path.delete()
    assert len(well_path_coll.well_paths()) == 1

    # Delete again should throw exception
    with pytest.raises(grpc.RpcError):
        well_path.delete()

    well_path2.delete()
    assert len(well_path_coll.well_paths()) == 0
