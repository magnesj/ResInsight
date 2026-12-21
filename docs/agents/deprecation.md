# Deprecation and Obsolete Fields

ResInsight deprecates features incrementally. Users must be told when they use a deprecated feature, and
developers must be able to remove the code when the deprecation period is over.

All deprecated features are listed in one registry:
`GrpcInterface/Python/rips/deprecations.toml`. The file is embedded in the ResInsight executable (read by
`RiaDeprecation`) and shipped with the rips Python package (read by `rips.deprecation`).

## Deprecation period

A deprecated feature is removed in the next main release after the one that introduced the deprecation
(`remove_in`). `remove_in` can be omitted while the removal is not scheduled.

## Deprecating a feature

1. Add an entry to `deprecations.toml`:

   ```toml
   [[deprecation]]
   id = "my-feature"                # lowercase words joined by '-'
   title = "The my-feature option"  # must read well in "<title> is deprecated since ..."
   replacement = "Use the other feature."
   deprecated_in = "2026.11"
   remove_in = "2027.01"            # optional
   issue = 12345                    # optional
   notify_clients = true            # optional, default true. See "gRPC clients"
   ```

2. Warn where the feature is used. Mark each place with a `// DEPRECATED(my-feature)` comment, so the
   code to remove can be found with a text search.

   - C++: `RiaDeprecation::warn( "my-feature" )` logs once per session. `RiaDeprecation::warnInteractive( "my-feature" )`
     also shows a dialog once per session in the GUI, use it in GUI actions.
   - Python (rips): decorate with `@deprecated( "my-feature" )` or call `warn_deprecated( "my-feature" )` from
     `rips.deprecation`. Both emit a `DeprecationWarning`.
   - Command line options: add "Deprecated" to the help text.

3. Document the deprecation in the release notes. `python scripts/check_deprecations.py --markdown` prints
   the registry as a table.

### gRPC clients

Deprecation warnings raised while executing a gRPC command are returned to the client in the trailing metadata
key `deprecation` (see `RiaGrpcCommandService`). rips converts them to `DeprecationWarning`. Set
`notify_clients = false` for features that rips itself still depends on and where users cannot act.

## Removing a feature

`scripts/check_deprecations.py` runs in CI (`.github/workflows/deprecations.yml`) and the unit test
`RiaDeprecationTest.EmbeddedRegistryIsValidAndNothingIsPastRemoval` fails when the current version in
`ResInsightVersion.cmake` has reached `remove_in`. To remove a feature:

1. Search for `DEPRECATED(<id>)` and remove the code.
2. Remove the entry from `deprecations.toml`. The check fails for entries without references in the code.

## Obsolete PDM fields

Fields that exist only to read old project files are obsolete. They are named with the suffix `_OBSOLETE`
(`m_name_OBSOLETE`) and declared with:

```cpp
CAF_PDM_InitObsoleteField( &m_name_OBSOLETE, "Name", 0.0, "2026.11" );
CAF_PDM_InitObsoleteFieldNoDefault( &m_items_OBSOLETE, "Items", "2026.11" );
CAF_PDM_InitObsoleteScriptableField( &m_size_OBSOLETE, "Size", 0.0, "2026.11" );
```

There is an obsolete variant of each field init macro: `CAF_PDM_InitObsoleteField`,
`CAF_PDM_InitObsoleteFieldNoDefault`, `CAF_PDM_InitObsoleteScriptableField`,
`CAF_PDM_InitObsoleteScriptableFieldNoDefault`, `CAF_PDM_InitObsoleteScriptableFieldWithScriptKeyword` and
`CAF_PDM_InitObsoleteScriptableFieldWithScriptKeywordNoDefault`. The scriptable variants keep the scripting
capability, so existing scripts continue to work until the field is removed.

The last argument is the main release ("YYYY.MM") where the field became obsolete. The macros are defined in
`RiaObsoleteFieldMacros.h`, which must be included in the source file. They make the field
read-only (never written to project files) and hidden in the UI. Obsolete fields are kept for 24 months for
project file compatibility. `scripts/check_deprecations.py` fails for fields older than that, and for fields not
following the naming convention. The version `"unknown"` is accepted with a warning for fields where the release
is not known.

When a field is made obsolete, write the conversion to the new field in `initAfterRead()`, as for any other
project file conversion.
