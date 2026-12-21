# Obsolete PDM Fields

Fields that exist only to read old project files are obsolete. They do not live in the data model classes. Each
class that has obsolete fields gets a holder class, so the model classes stay free of legacy code and the legacy
code is easy to find and remove.

## Holder classes

A holder is named `<Owner>_obsolete` and lives in `ApplicationLibCode/ProjectDataModel/Obsolete/`. It derives
from `caf::PdmObsoleteFields<Owner>` and declares the obsolete fields with `CAF_PDM_InitObsoleteField` or
`CAF_PDM_InitObsoleteFieldNoDefault`. The fields are kept in a separate table. They are never part of
`fields()`, so they are not written, not shown in the UI and not scriptable.

```cpp
// RimWellPathTarget_obsolete.h
class RimWellPathTarget_obsolete : public caf::PdmObsoleteFields<RimWellPathTarget>
{
public:
    explicit RimWellPathTarget_obsolete( RimWellPathTarget& owner );

protected:
    void propagate( RimWellPathTarget& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<double> m_oldValue;
};

// RimWellPathTarget_obsolete.cpp
RIA_PDM_RegisterObsoleteFields( RimWellPathTarget, RimWellPathTarget_obsolete, "2026.11" );

RimWellPathTarget_obsolete::RimWellPathTarget_obsolete( RimWellPathTarget& owner )
    : caf::PdmObsoleteFields<RimWellPathTarget>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_oldValue, "OldValue", 0.0 );
}
```

Steps to make a field obsolete:

1. Remove the field from the owner class.
2. Create the holder (or add the field to the existing holder) and add the `.cpp` file to
   `Obsolete/CMakeLists_files.cmake`.
3. Register it with `RIA_PDM_RegisterObsoleteFields( Owner, Holder, "YYYY.MM" )` from `RiaObsoleteFieldMacros.h`.
   The last argument is the main release where the field became obsolete, or `"unknown"`.
4. Convert the value in `propagate()`, and move child objects in `restructure()`.
5. If the holder needs access to private members of the owner, declare `friend class <Owner>_obsolete;` in the owner.
6. Add a unit test that reads a legacy XML string, see `UnitTests/RimObsoleteFields-Test.cpp`.

### Hooks

| Hook                                  | When                                                                                        | Use for                                            |
| ------------------------------------- | ------------------------------------------------------------------------------------------- | -------------------------------------------------- |
| `restructure( Owner& )`               | Right after the file is read, before references are resolved                                | Moving child objects with `takeChild( from, to )`  |
| `propagate( Owner&, const PdmReadContext& )` | After references are resolved and before `initAfterRead()`, post-order (children first) | Converting values into the current model           |

The holders are created on demand while reading, and deleted after `propagate()`. A holder exists only if at
least one of its keywords is in the file, so `propagate()` never runs for files without the obsolete fields. Use
`RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "YYYY.MM.P" )` to apply a conversion only to files from
older versions. `restructure()` has no read context, and falls back to the version of the current project.

Do not write to obsolete fields at runtime, and do not read them outside the holder.

## Scriptable obsolete fields

Scripts can still set fields that were scriptable. These fields must stay in the class until the scripts are
migrated, and use the macros in `RiaObsoleteFieldMacros.h`, named with the suffix `_OBSOLETE`:

```cpp
RIA_PDM_InitObsoleteScriptableField( &m_size_OBSOLETE, "Size", 0.0, "2026.11" );
```

| Obsolete macro                                                  | Replaces                                                |
| --------------------------------------------------------------- | ------------------------------------------------------- |
| `RIA_PDM_InitObsoleteField`                                     | `CAF_PDM_InitField`                                     |
| `RIA_PDM_InitObsoleteFieldNoDefault`                            | `CAF_PDM_InitFieldNoDefault`                            |
| `RIA_PDM_InitObsoleteScriptableField`                           | `CAF_PDM_InitScriptableField`                           |
| `RIA_PDM_InitObsoleteScriptableFieldNoDefault`                  | `CAF_PDM_InitScriptableFieldNoDefault`                  |
| `RIA_PDM_InitObsoleteScriptableFieldWithScriptKeyword`          | `CAF_PDM_InitScriptableFieldWithScriptKeyword`          |
| `RIA_PDM_InitObsoleteScriptableFieldWithScriptKeywordNoDefault` | `CAF_PDM_InitScriptableFieldWithScriptKeywordNoDefault` |

The macros make the field read-only (never written to project files) and hidden in the UI. The unit test
`RimObsoleteFieldsGuardTest.ObsoleteFieldsAreOnlyDeclaredInHolders` fails if an obsolete field is declared outside
`Obsolete/`, apart from an allow-list of scriptable fields.

## Removing obsolete fields

No compatibility period is enforced. When the compatibility period has passed, delete the holder, its `.cpp`
entry in `Obsolete/CMakeLists_files.cmake` and the registration. `RimObsoleteFieldsGuardTest.RegisteredHoldersAreValid`
checks that `obsoleteIn` is `YYYY.MM` or `unknown`, and that the obsolete keywords do not collide with live fields.