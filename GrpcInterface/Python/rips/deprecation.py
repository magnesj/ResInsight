"""
Deprecation helpers for rips.

All deprecated features are registered in deprecations.toml, which is shared with the ResInsight
application. See docs/agents/deprecation.md.
"""

import functools
import tomllib
import warnings
from collections.abc import Callable, Iterable
from pathlib import Path
from typing import Any, TypeVar, cast

F = TypeVar("F", bound=Callable[..., Any])

_registry: dict[str, dict[str, Any]] | None = None


def registry() -> dict[str, dict[str, Any]]:
    """Return the deprecation registry as a dictionary keyed by deprecation id."""
    global _registry
    if _registry is None:
        text = (Path(__file__).parent / "deprecations.toml").read_text(encoding="utf-8")
        _registry = {entry["id"]: entry for entry in tomllib.loads(text)["deprecation"]}
    return _registry


def deprecation_message(deprecation_id: str) -> str:
    """Return the user-facing message for a registered deprecation."""
    entry = registry()[deprecation_id]
    message = f"{entry['title']} is deprecated since {entry['deprecated_in']}"
    if "remove_in" in entry:
        message += f" and will be removed in {entry['remove_in']}"
    message += "."
    if entry.get("replacement"):
        message += f" {entry['replacement']}"
    return message


def warn_deprecated(deprecation_id: str, stacklevel: int = 2) -> None:
    """Emit a DeprecationWarning for a registered deprecation."""
    warnings.warn(
        deprecation_message(deprecation_id), DeprecationWarning, stacklevel=stacklevel
    )


def deprecated(deprecation_id: str) -> Callable[[F], F]:
    """Decorator marking a function or method as deprecated."""
    # Fail early if the id is not registered
    registry()[deprecation_id]

    def decorator(func: F) -> F:
        @functools.wraps(func)
        def wrapper(*args: Any, **kwargs: Any) -> Any:
            warn_deprecated(deprecation_id, stacklevel=3)
            return func(*args, **kwargs)

        return cast(F, wrapper)

    return decorator


def warn_from_server_metadata(
    trailing_metadata: Iterable[Any], stacklevel: int = 4
) -> None:
    """Re-raise deprecation messages returned by ResInsight as DeprecationWarnings.

    The default stacklevel attributes the warning to the caller of the public method
    that executed the command (this function, the execute helper, the public method, the caller).
    """
    for key, value in trailing_metadata:
        if key == "deprecation":
            warnings.warn(str(value), DeprecationWarning, stacklevel=stacklevel)


__all__ = [
    "deprecated",
    "deprecation_message",
    "registry",
    "warn_deprecated",
    "warn_from_server_metadata",
]
