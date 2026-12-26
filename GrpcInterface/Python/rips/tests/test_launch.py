import sys
import os
import time
import multiprocessing

import pytest

sys.path.insert(1, os.path.join(sys.path[0], "../../"))
import rips


def test_launch_non_existing(rips_instance, initialize_test):
    with pytest.raises(rips.RipsError):
        rips.Instance.launch("non_existing", console=True)


def launch_resinsight(sec=1):
    resinsight_executable_from_env = os.environ.get("RESINSIGHT_EXECUTABLE")
    if resinsight_executable_from_env is None:
        print("RESINSIGHT_EXECUTABLE environment variable is not set")
        return
    instance = rips.Instance.launch(console=True, launch_port=0)
    print(instance.location)

    print(f"Sleeping for {sec} second(s): ", instance.location)
    time.sleep(sec)
    print("Done sleeping", instance.location)

    instance.exit()


def test_launch_sequential(rips_instance, initialize_test):
    resinsight_executable_from_env = os.environ.get("RESINSIGHT_EXECUTABLE")
    if resinsight_executable_from_env is None:
        print("RESINSIGHT_EXECUTABLE environment variable is not set")
        return
    # Instances running at the same time must get their own port
    instance_list = []
    for i in range(2):
        instance_list.append(rips.Instance.launch(console=True))

    assert len({instance.location for instance in instance_list}) == len(instance_list)

    for instance in instance_list:
        print(instance)
        instance.exit()


def test_launch_parallell(rips_instance, initialize_test):
    resinsight_executable_from_env = os.environ.get("RESINSIGHT_EXECUTABLE")
    if resinsight_executable_from_env is None:
        print("RESINSIGHT_EXECUTABLE environment variable is not set")
        return

    process_list = []

    instance_count = 3
    for i in range(instance_count):
        process = multiprocessing.Process(target=launch_resinsight)
        process_list.append(process)

    for process in process_list:
        process.start()

    # completing process
    for p in process_list:
        p.join()

    assert [p.exitcode for p in process_list] == [0] * instance_count
