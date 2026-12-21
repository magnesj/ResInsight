#!/usr/bin/env python3
"""Check the ResInsight deprecation registry and the code that refers to it.

The registry is GrpcInterface/Python/rips/deprecations.toml. See docs/agents/deprecation.md.

Errors (exit code 1):
  - invalid registry entries or duplicate ids
  - entries where the current version (ResInsightVersion.cmake) has reached remove_in
  - references in the code to ids missing from the registry
  - registry entries that are not referenced from the code
  - obsolete PDM fields older than the project file compatibility period (24 months)
  - obsolete PDM fields that do not follow the m_<name>_OBSOLETE naming convention

Warnings: obsolete fields declared with the version "unknown".

Usage: python scripts/check_deprecations.py [--markdown]
"""

import argparse
import ast
import re
import sys
from dataclasses import dataclass
from pathlib import Path

import tomllib

ROOT = Path(__file__).resolve().parent.parent
REGISTRY = ROOT / "GrpcInterface" / "Python" / "rips" / "deprecations.toml"
VERSION_FILE = ROOT / "ResInsightVersion.cmake"

SCAN_DIRS = ["ApplicationLibCode", "ApplicationExeCode", "GrpcInterface"]
SCAN_SUFFIXES = {".cpp", ".h", ".proto", ".py"}
# Files that define or test the deprecation system itself
EXCLUDED_PARTS = {"UnitTests", "FeatureTests", "tests", "generated", "ThirdParty"}
EXCLUDED_NAMES = {
    "RiaDeprecation.h",
    "RiaDeprecation.cpp",
    "RiaObsoleteFieldMacros.h",
    "deprecation.py",
    "check_deprecated_api_usage.py",
}

# Number of months an obsolete field is kept to read old project files
PROJECT_FILE_COMPATIBILITY_MONTHS = 24

ID_PATTERN = re.compile(r"^[a-z0-9]+(-[a-z0-9]+)*$")
VERSION_PATTERN = re.compile(r"^(\d{4})\.(0[1-9]|1[0-2])$")
CPP_REFERENCE = re.compile(r"RiaDeprecation::warn(?:Interactive)?\(\s*\"([^\"]+)\"")
MARKER_REFERENCE = re.compile(r"DEPRECATED\(([a-z0-9-]+)\)")
PY_HELPERS = {"warn_deprecated", "deprecated"}
OBSOLETE_FIELD_START = re.compile(
    r"CAF_PDM_InitObsolete(?:Scriptable)?Field(?:WithScriptKeyword)?(?:NoDefault)?\("
)
OBSOLETE_NAME = re.compile(r"^(m_)?[A-Za-z]\w*_OBSOLETE$")
OBSOLETE_NAME_LEGACY = re.compile(r"\b(?:m_OBSOLETE_\w+|obsoleteField_\w+)\b")
OBSOLETE_PLAIN_INIT = re.compile(
    r"CAF_PDM_Init(?:Scriptable)?Field(?:WithScriptKeyword)?(?:NoDefault)?\(\s*&(\w*_OBSOLETE)\b"
)

Version = tuple[int, int]


def strip_cpp_comments(text: str) -> str:
    """Blank out comments, keeping string literals and line numbers."""
    result = []
    i, n = 0, len(text)
    while i < n:
        two = text[i : i + 2]
        if two == "//":
            while i < n and text[i] != "\n":
                i += 1
        elif two == "/*":
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            result.append(re.sub(r"[^\n]", " ", text[i:end]))
            i = end
        elif text[i] in "\"'":
            quote, start = text[i], i
            i += 1
            while i < n and text[i] != quote and text[i] != "\n":
                i += 2 if text[i] == "\\" else 1
            i += 1
            result.append(text[start:i])
        else:
            result.append(text[i])
            i += 1
    return "".join(result)


def invocation_arguments(text: str, open_paren: int) -> list[str] | None:
    """Split the top level arguments of the call whose '(' is at open_paren."""
    depth, args, current, i = 0, [], [], open_paren
    while i < len(text):
        c = text[i]
        if c in "\"'":
            start = i
            i += 1
            while i < len(text) and text[i] != c:
                i += 2 if text[i] == "\\" else 1
            current.append(text[start : i + 1])
        elif c in "([{":
            depth += 1
            if depth > 1:
                current.append(c)
        elif c in ")]}":
            depth -= 1
            if depth == 0:
                args.append("".join(current).strip())
                return args
            current.append(c)
        elif c == "," and depth == 1:
            args.append("".join(current).strip())
            current = []
        else:
            current.append(c)
        i += 1
    return None


def python_references(text: str) -> list[tuple[str, int]] | None:
    """Ids passed to warn_deprecated() and @deprecated(), found in code only."""
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return None
    found = []
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        func = node.func
        name = func.id if isinstance(func, ast.Name) else getattr(func, "attr", None)
        if name not in PY_HELPERS:
            continue
        candidates = node.args[:1] + [
            k.value for k in node.keywords if k.arg == "deprecation_id"
        ]
        for candidate in candidates:
            if isinstance(candidate, ast.Constant) and isinstance(candidate.value, str):
                found.append((candidate.value, node.lineno))
    return found


def parse_version(text: str) -> Version | None:
    match = VERSION_PATTERN.match(text)
    return (int(match.group(1)), int(match.group(2))) if match else None


def months(version: Version) -> int:
    return version[0] * 12 + version[1]


def current_version() -> Version:
    text = VERSION_FILE.read_text(encoding="utf-8")
    major = re.search(r"set\(RESINSIGHT_MAJOR_VERSION\s+(\d+)\)", text)
    minor = re.search(r"set\(RESINSIGHT_MINOR_VERSION\s+(\d+)\)", text)
    if not major or not minor:
        sys.exit(f"Could not read the version from {VERSION_FILE}")
    return int(major.group(1)), int(minor.group(1))


@dataclass
class Report:
    errors: list[str]
    warnings: list[str]


def source_files() -> list[Path]:
    files = []
    for directory in SCAN_DIRS:
        for path in (ROOT / directory).rglob("*"):
            if path.suffix not in SCAN_SUFFIXES or not path.is_file():
                continue
            if path.name in EXCLUDED_NAMES:
                continue
            if EXCLUDED_PARTS & set(path.relative_to(ROOT).parts):
                continue
            files.append(path)
    return sorted(files)


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


def check_registry(entries: list[dict], current: Version, report: Report) -> None:
    seen = set()
    string_keys = ("id", "title", "deprecated_in", "remove_in", "replacement")
    for entry in entries:
        entry_id = entry.get("id", "<missing id>")
        where = f"{REGISTRY.name}: {entry_id}"
        for key in string_keys:
            if key in entry and not isinstance(entry[key], str):
                report.errors.append(
                    f"{where}: '{key}' must be a quoted string (versions are written as \"YYYY.MM\")"
                )
        if "issue" in entry and (
            isinstance(entry["issue"], bool) or not isinstance(entry["issue"], int)
        ):
            report.errors.append(f"{where}: 'issue' must be an integer")
        if "notify_clients" in entry and not isinstance(entry["notify_clients"], bool):
            report.errors.append(f"{where}: 'notify_clients' must be true or false")
        if not isinstance(entry_id, str) or not ID_PATTERN.match(entry_id):
            report.errors.append(f"{where}: id must be lowercase words joined by '-'")
        if entry_id in seen:
            report.errors.append(f"{where}: duplicate id")
        seen.add(entry_id)
        for key in ("title", "deprecated_in"):
            if not entry.get(key):
                report.errors.append(f"{where}: missing '{key}'")
        deprecated_in = parse_version(str(entry.get("deprecated_in", "")))
        if deprecated_in is None:
            report.errors.append(f"{where}: deprecated_in must have the form YYYY.MM")
        if "remove_in" in entry:
            remove_in = parse_version(str(entry["remove_in"]))
            if remove_in is None:
                report.errors.append(f"{where}: remove_in must have the form YYYY.MM")
            else:
                if deprecated_in and remove_in <= deprecated_in:
                    report.errors.append(
                        f"{where}: remove_in must be later than deprecated_in"
                    )
                if remove_in <= current:
                    report.errors.append(
                        f"{where}: removal version {entry['remove_in']} has been reached "
                        f"(current version {current[0]}.{current[1]:02d}). "
                        "Remove the deprecated code and the registry entry."
                    )
        message = " ".join(str(entry.get(key, "")) for key in ("title", "replacement"))
        if entry.get("notify_clients", True) and not message.isascii():
            report.errors.append(
                f"{where}: title and replacement must be ASCII because the message is sent "
                "to gRPC clients as metadata. Set notify_clients = false or use ASCII."
            )


def check_references(
    entries: list[dict], files: list[Path], report: Report, current: Version
) -> None:
    known = {entry["id"] for entry in entries if isinstance(entry.get("id"), str)}
    referenced: set[str] = set()

    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        rel = path.relative_to(ROOT).as_posix()

        found: list[tuple[str, int]] = [
            (m.group(1), line_of(text, m.start()))
            for m in MARKER_REFERENCE.finditer(text)
        ]
        if path.suffix == ".py":
            py_found = python_references(text)
            if py_found is None:
                report.errors.append(f"{rel}: could not be parsed as Python")
            else:
                found += py_found
        elif path.suffix in (".cpp", ".h"):
            code = strip_cpp_comments(text)
            found += [
                (m.group(1), line_of(code, m.start()))
                for m in CPP_REFERENCE.finditer(code)
            ]
            check_obsolete_fields(code, rel, report, current)

        for reference, line in found:
            referenced.add(reference)
            if reference not in known:
                report.errors.append(
                    f"{rel}:{line}: unknown deprecation id '{reference}'"
                )

    for entry_id in sorted(known - referenced):
        report.errors.append(
            f"{REGISTRY.name}: '{entry_id}' is not referenced from the code. "
            "Remove the entry if the feature has been removed."
        )


def check_obsolete_fields(
    text: str, rel: str, report: Report, current: Version
) -> None:
    for start in OBSOLETE_FIELD_START.finditer(text):
        where = f"{rel}:{line_of(text, start.start())}"
        args = invocation_arguments(text, start.end() - 1)
        if not args or len(args) < 3:
            report.errors.append(
                f"{where}: could not parse the obsolete field declaration"
            )
            continue
        name = args[0].lstrip("&").strip()
        literal = re.fullmatch(r'"([^"]*)"', args[-1])
        if literal is None:
            report.errors.append(
                f"{where}: '{name}' obsolete version must be a string literal"
            )
            continue
        obsolete_in = literal.group(1)
        if not OBSOLETE_NAME.match(name):
            report.errors.append(
                f"{where}: obsolete field '{name}' must be named <name>_OBSOLETE (m_<name>_OBSOLETE for private members)"
            )
        if obsolete_in == "unknown":
            report.warnings.append(
                f"{where}: '{name}' has unknown obsolete version. Set the release where it became obsolete."
            )
            continue
        version = parse_version(obsolete_in)
        if version is None:
            report.errors.append(
                f"{where}: '{name}' obsolete version must be YYYY.MM or unknown"
            )
        elif months(current) - months(version) >= PROJECT_FILE_COMPATIBILITY_MONTHS:
            report.errors.append(
                f"{where}: obsolete field '{name}' (obsolete in {obsolete_in}) is older than "
                f"{PROJECT_FILE_COMPATIBILITY_MONTHS} months. Remove it."
            )

    for match in OBSOLETE_NAME_LEGACY.finditer(text):
        report.errors.append(
            f"{rel}:{line_of(text, match.start())}: '{match.group(0)}' must be renamed to "
            "m_<name>_OBSOLETE"
        )
    for match in OBSOLETE_PLAIN_INIT.finditer(text):
        report.warnings.append(
            f"{rel}:{line_of(text, match.start())}: '{match.group(1)}' should be declared with "
            "the matching CAF_PDM_InitObsolete... macro (see RiaObsoleteFieldMacros.h)"
        )


def markdown(entries: list[dict]) -> str:
    lines = [
        "| Feature | Deprecated in | Removed in | Replacement | Issue |",
        "| --- | --- | --- | --- | --- |",
    ]
    for entry in entries:
        issue = entry.get("issue")
        lines.append(
            "| {title} | {deprecated_in} | {remove_in} | {replacement} | {issue} |".format(
                title=entry["title"],
                deprecated_in=entry["deprecated_in"],
                remove_in=entry.get("remove_in", "not scheduled"),
                replacement=entry.get("replacement", ""),
                issue=f"#{issue}" if issue else "",
            )
        )
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument(
        "--markdown",
        action="store_true",
        help="print the deprecated features as a markdown table for release notes",
    )
    parser.add_argument("--verbose", action="store_true", help="print all warnings")
    args = parser.parse_args()

    entries = tomllib.loads(REGISTRY.read_text(encoding="utf-8")).get("deprecation", [])
    if not isinstance(entries, list):
        print("error: 'deprecation' must be an array of tables, use [[deprecation]]")
        return 1
    if args.markdown:
        print(markdown(entries))
        return 0

    current = current_version()
    report = Report([], [])
    check_registry(entries, current, report)
    check_references(entries, source_files(), report, current)

    unknown_version = [w for w in report.warnings if "unknown obsolete version" in w]
    if unknown_version:
        print(
            f"warning: {len(unknown_version)} obsolete fields have the version 'unknown'. "
            "Set the release where they became obsolete (see --verbose)."
        )
    for warning in report.warnings:
        if args.verbose or warning not in unknown_version:
            print(f"warning: {warning}")
    for error in report.errors:
        print(f"error: {error}")
    print(
        f"{len(entries)} deprecations, {len(report.warnings)} warnings, {len(report.errors)} errors"
    )
    return 1 if report.errors else 0


if __name__ == "__main__":
    sys.exit(main())
