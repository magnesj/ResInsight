import pytest

from rips import deprecation


def test_registry_is_valid():
    entries = deprecation.registry()
    assert "command-file-interface" in entries
    for entry_id, entry in entries.items():
        assert entry["id"] == entry_id
        assert entry["title"]
        assert entry["deprecated_in"]


def test_message_contains_versions_and_replacement():
    message = deprecation.deprecation_message("command-file-interface")
    assert "deprecated since" in message
    assert "will be removed in" in message


def test_deprecated_decorator_warns():
    @deprecation.deprecated("command-file-interface")
    def old_function(value):
        return value + 1

    with pytest.warns(DeprecationWarning, match="deprecated since"):
        assert old_function(1) == 2


def test_server_metadata_is_converted_to_warning():
    metadata = [("warning", "ignored"), ("deprecation", "Feature X is deprecated.")]
    with pytest.warns(DeprecationWarning, match="Feature X is deprecated"):
        deprecation.warn_from_server_metadata(metadata)


def test_unknown_id_is_rejected():
    with pytest.raises(KeyError):
        deprecation.deprecated("no-such-id")
