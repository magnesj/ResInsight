# OPM-Common Update Procedure

The submodule `opm-common` is an upstream [OPM/opm-common](https://github.com/OPM/opm-common) release plus a small set of patches that are not yet upstream.

- Repository: https://github.com/CeetronSolutions/opm-common
- Branch: `resinsight-<release>`, for example `resinsight-2026.10`
- Upstream base: the tag in [upstream-base.txt](upstream-base.txt)

ResInsight does not use the opm-common CMake files. [CMakeLists.txt](CMakeLists.txt) reads the source lists from opm-common and generates the keyword sources with `genkw` as part of the build. No generated files are committed.

## Rules

- No formatting or refactoring commits in the submodule.
- A patch is added only if the change can be submitted upstream, and an upstream pull request is opened for it.
- ResInsight specific behaviour belongs in ResInsight. For example, EGRID grid handling (LGR, dual porosity, NNC, active cells) is done by `ApplicationLibCode/FileInterface/EclipseGridIO/RifEclipseGrid`.

List the current patches with

    git log --oneline $(cat ../upstream-base.txt)..HEAD

## Update to a new release

In the submodule directory:

    git remote add upstream https://github.com/OPM/opm-common.git
    git fetch upstream --tags
    git checkout -b resinsight-<new release> release/<new release>/final
    git cherry-pick --empty=drop release/<old release>/final..origin/resinsight-<old release>

Push the branch to CeetronSolutions/opm-common. Then update `upstream-base.txt` and the submodule pointer in ResInsight, build, and run `ResInsight-tests` and `opm-parser-tests`.

When no patches remain, point the submodule at OPM/opm-common.

## Early warning

The workflow [opm-common-upstream.yml](../../.github/workflows/opm-common-upstream.yml) applies the patches to upstream `master` every week, builds, and runs the tests. Fix failures as they show up, so the next release update is small. If a fix in ResInsight is needed, make it work with both the current release and `master`.
