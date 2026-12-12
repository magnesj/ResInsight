"""Run a Python example and record the processes it starts.

Usage: example_runner.py <pid file> <example> [arguments...]

The PIDs of all processes started by the example, for instance ResInsight
instances started with rips.Instance.launch(), are appended to the pid file so
that the caller can stop them if the example does not.
"""

import runpy
import subprocess
import sys

pid_file, example, *arguments = sys.argv[1:]

_original_init = subprocess.Popen.__init__


def _recording_init(self, *args, **kwargs):
    _original_init(self, *args, **kwargs)
    with open(pid_file, "a") as file:
        file.write(f"{self.pid}\n")


subprocess.Popen.__init__ = _recording_init

sys.argv = [example, *arguments]
runpy.run_path(example, run_name="__main__")
