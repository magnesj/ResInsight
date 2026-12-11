# Valve Model and Export to the Eclipse Data Deck

## Purpose

This document describes how valves are modelled in ResInsight and how they are written to the
multi-segment-well (MSW) keywords `WELSEGS`, `COMPSEGS`, `WSEGVALV`, `WSEGAICD` and `WSEGSICD`.
It is the basis for extending the SIMEVENTS file format ([simulatorEvents.md](../simulatorEvents.md))
with valve modelling. The last sections compare the model with the current SIMEVENTS `VALVE` event
and propose a syntax.

The MSW export pipeline in general is described in [diagrams/msw-export](../diagrams/msw-export/01-overview.md).

Sections 1 to 6 describe the code as it is. Section 7 lists behaviour that should be reviewed.
Sections 8 to 10 cover SIMEVENTS; section 10 is a proposal, not implemented.

## 1. Overview

ResInsight has four kinds of valves. Three of them use the same two objects: a **valve**
(`RimWellPathValve`) that says where the valve is, and a **valve template** (`RimValveTemplate`)
that says what the valve is.

| Kind | Where it is defined | Valve types | Keyword |
|---|---|---|---|
| Perforation valve | Child of a perforation interval | ICV, ICD, AICD, SICD | `WSEGVALV` (ICV, ICD), `WSEGAICD`, `WSEGSICD` |
| Lateral outlet valve | The tie-in of a lateral (`RimWellPathTieIn`) | ICV | `WSEGVALV` |
| Standalone valve | The *Valves* collection of a well path (`RimValveCollection`) | ICV | `WSEGVALV` |
| Fishbones ICD | Settings on a fishbones object (`RimFishbones`), no valve object | ICD | `WSEGVALV` |

The valve type is a property of the template. A perforation valve without a template has no type
and is not exported.

## 2. Data model

```mermaid
classDiagram
    class RimValveTemplateCollection {
        valveDefinitions
        defaultUnitSystem
    }
    class RimValveTemplate {
        type
        userLabel
        unitSystem
        orificeDiameter
        flowCoefficient
    }
    class RimWellPathAicdParameters {
        deviceOpen
        requiredParameters
        optionalParameters
    }
    class RimWellPathSicdParameters {
        deviceOpen
        strength
        optionalParameters
    }
    class RimWellPathValve {
        measuredDepth
        isOpen
        useCustomStartDate
        startDate
    }
    class RimMultipleValveLocations {
        locationType
        rangeStart
        rangeEnd
        valveSpacing
        valveCount
        locationOfValves
    }
    class RimPerforationInterval
    class RimValveCollection
    class RimWellPathTieIn {
        tieInMeasuredDepth
        addValveAtConnection
        customOutletValveMD
    }
    class RimFishbones {
        icdCount
        icdOrificeDiameter
        icdFlowCoefficient
    }

    RimValveTemplateCollection *-- RimValveTemplate
    RimValveTemplate *-- RimWellPathAicdParameters
    RimValveTemplate *-- RimWellPathSicdParameters
    RimWellPathValve --> RimValveTemplate : refers to
    RimWellPathValve *-- RimMultipleValveLocations
    RimPerforationInterval *-- RimWellPathValve : perforation valves
    RimValveCollection *-- RimWellPathValve : standalone valves
    RimWellPathTieIn *-- RimWellPathValve : outlet valve
```

### 2.1 Valve template (`RimValveTemplate`)

Templates are stored in the project (*Completion Templates -> Valve Templates*) and are shared
between valves. Changing a template changes every valve that refers to it. The type is one of ICD,
ICV, AICD and SICD.

| Field | Used by | Default | Unit |
|---|---|---|---|
| Type | all | ICD | - |
| Name (user label) | all | `Template` | - |
| Unit system | ICV, ICD | unknown | - |
| Orifice Diameter | ICV, ICD | 8.0 (metric), 0.315 (field) | mm (metric), in (field) |
| Flow Coefficient | ICV, ICD | 0.7 | - |
| AICD Parameters | AICD | see 2.2 | - |
| SICD Parameters | SICD | see 2.3 | - |

The full name of a template is `<type>: <user label>`, for example `ICV: Lateral ICV`.

### 2.2 AICD parameters (`RimWellPathAicdParameters`)

All values are optional numbers. The five required ones have no default. An AICD template is
valid only when all five are set. The values are written to `WSEGAICD` as entered; the export does
not convert units.

| Parameter | Required | `WSEGAICD` item |
|---|---|---|
| Device Open? (default: yes) | - | 15 |
| Strength of AICD | yes | 4 |
| Calibration Fluid Density | yes | 6 |
| Calibration Fluid Viscosity | yes | 7 |
| Volume Flow Rate Exponent | yes | 13 |
| Viscosity Function Exponent | yes | 14 |
| Critical Water in Liquid Fraction for emulsions | no | 8 |
| Emulsion Viscosity Transition Region | no | 9 |
| Max Ratio of Emulsion to Continuous Viscosity | no | 10 |
| Max Flow Rate for AICD Device | no | 12 |
| Density Exponent of Oil / Water / Gas Fraction | no | 16, 17, 18 |
| Viscosity Exponent of Oil / Water / Gas Fraction | no | 19, 20, 21 |

### 2.3 SICD parameters (`RimWellPathSicdParameters`)

Only the strength is required, and it has a default. The values are written to `WSEGSICD` as entered.

| Parameter | Required | Default | `WSEGSICD` item |
|---|---|---|---|
| Device Open? | - | yes | 13 |
| Strength of the SICD device | yes | 1.0 | 4 |
| Calibration Fluid Density | no | - | 6 |
| Calibration Fluid Viscosity | no | - | 7 |
| Local Water in Liquid Fraction (EMLCRT) | no | - | 8 |
| Width of Transition Zone (EMLTRNS) | no | - | 9 |
| Max Emulsion Viscosity to Cont Phase Viscosity (EMLMAX) | no | - | 10 |
| Max Surface Flow Rate (CALRATE) | no | - | 12 |

### 2.4 Valve (`RimWellPathValve`)

| Field | Meaning |
|---|---|
| Valve Template | The template. Gives the valve its type |
| Measured Depth | Location of an ICV |
| Valve Locations (`RimMultipleValveLocations`) | Locations of ICD, AICD and SICD valves: a range with a count, a range with a spacing, or a list of depths |
| Is Open | Written as `OPEN`/`SHUT` in `WSEGVALV` (ICV and ICD only, see section 7) |
| Use Custom Start Date, Start Date | The valve is exported only for export dates at or after the start date |
| Checked | An unchecked valve is not exported |

An ICV is one valve at one depth. An ICD, AICD or SICD valve object represents one or more valves
distributed over a depth range inside the perforation interval.

### 2.5 Lateral outlet valve

A lateral has a tie-in to its parent well. With *Add Valve at Connection* enabled, the tie-in owns one
valve, exported as an ICV. By default it is located at the tie-in depth. A custom valve depth can be
set; it is used only if it is deeper than the tie-in depth.

### 2.6 Fishbones ICD

Fishbones have no valve objects or templates. Each fishbones object has three values that apply to
every sub: *ICDs per Sub*, *ICD Orifice Diameter* (default 7 mm or 0.28 in) and
*ICD Flow Coefficient* (default 1.5). The default of *ICDs per Sub* comes from the drilling type
of the fishbones: 3 or 4.

### 2.7 Python (rips) API

| Operation | Call |
|---|---|
| Create a template | `project.valve_templates().add_template(completion_type, orifice_diameter, flow_coefficient, user_label)` |
| Set AICD / SICD parameters | `template.aicd_parameters()` / `template.sicd_parameters()`, set attributes, `update()` |
| Add a perforation valve | `perforation.add_valve(template, start_md, end_md, valve_count)` |
| Open or shut a valve | `valve.is_open = False`, `valve.update()` |
| Enable a lateral outlet valve | `lateral.enable_outlet_valve(enable, icv_template, use_custom_valve_md, custom_valve_md)` |
| Fishbones ICD values | `fishbones.icd_count`, `icd_orifice_diameter`, `icd_flow_coefficient` |

For an ICV, `add_valve` places the valve at `start_md`. There is no scripted way to assign a template
to a standalone valve.

## 3. Derived values

**Flow area.** For ICV and ICD the area is computed from the template:

```
area = PI * (orifice diameter / 2)^2
```

The orifice diameter is first converted to the length unit of the export: metres for a metric
export, feet for a field export. A template with unknown unit system is read as millimetres in a
metric export and as inches in a field export.

**Valve locations.** An ICV has one location, its measured depth. For ICD, AICD and SICD the
locations come from the count, spacing or list in the valve.

**Coverage range.** Each valve location has a depth range that decides which grid cells flow through it:

- ICV: the whole perforation interval.
- ICD, AICD, SICD: the valve range, split at the midpoint between neighbouring valve locations.
  With 2 valves over 900 - 1000, the first covers 900 - 950 and the second 950 - 1000.

**Active on date.** A valve with a custom start date is left out when the export date is before
that date. The same applies to the perforation interval that owns it.

## 4. Export to MSW keywords

A valve is exported as an extra segment on a new branch, connected to a segment on the main bore
(or lateral). The valve segment is 0.1 m long. The grid cells in the coverage range are connected
to the valve segment in `COMPSEGS` instead of the main bore, so the flow from those cells passes
through the valve.

```mermaid
flowchart TD
    V["RimWellPathValve + RimValveTemplate"] --> T{"valve type"}
    T -- ICV --> ICV["one branch<br/>one valve segment per location<br/>all cells of the perforation connect to it"]
    T -- ICD --> ICD["one branch and segment per cell<br/>area split by overlap length"]
    T -- "AICD / SICD" --> AICD["one branch and segment per cell<br/>scaling factor per cell"]
    ICV --> WV["WsegvalvRow -> WSEGVALV"]
    ICD --> WV
    AICD --> WA["WsegaicdRow -> WSEGAICD<br/>WsegsicdRow -> WSEGSICD"]
    O["Lateral outlet valve"] --> OS["valve segment on the lateral branch"] --> WV
    S["Standalone valve"] --> SS["no new segment<br/>row attached to a main bore segment"] --> WV
    F["Fishbones ICD"] --> FS["one branch and segment per sub"] --> WV
```

The valve segments use the liner diameter and roughness factor of the well's MSW settings.
Fishbones ICD segments use fixed values: diameter 0.15 and roughness 5.0e-5.

The code is in `RicMswBranchBuilder::buildValveBranches` (perforation valves),
`RicWellPathExportMswGeometryPath.cpp` (outlet and standalone valves) and
`RicMswBranchBuilder::buildFishbonesBranches` (fishbones).

### 4.1 ICV in a perforation

- One new branch for the valve object, with one 0.1 m segment per valve location.
- The valve segment connects to the main bore segment found for the valve depth.
- Every cell of the perforation interval gets a `COMPSEGS` row on the valve branch. Start and end
  length are the valve segment range (valve MD to valve MD + 0.1), not the cell range.
- One `WSEGVALV` row with the template flow coefficient and the full area.

### 4.2 ICD in a perforation

- For each valve location, the cells overlapping its coverage range are collected.
- Each cell gets its own branch with one 0.1 m segment, connected to the main bore segment of that cell.
- Each segment gets a `WSEGVALV` row. The area of one valve is divided between its cells in
  proportion to the overlap length:

```
area(cell) = valve area * overlap length(cell) / total overlap length
```

### 4.3 AICD and SICD in a perforation

- Same branch and segment layout as ICD: one branch and segment per overlapping cell.
- Each segment gets a `WSEGAICD` or `WSEGSICD` row with the template parameters.
- Item 5 is a flow scaling factor per cell, and item 11 (scaling method) is always 1:

```
scaling factor(cell) = total overlap length / overlap length(cell)
```

- Unset optional parameters are written as `1*`.
- If the template is not valid (a required parameter is missing), nothing is exported for the valve
  and an error is logged: `Export AICD Valve (<name>): Valve is invalid. At least one required template parameter is not set.`

### 4.4 Lateral outlet valve

- The valve is a segment on the lateral branch, written with a `WSEGVALV` row.
- At the tie-in depth, the valve is the first segment of the lateral: it spans tie-in MD to
  tie-in MD + 0.1 and its outlet is the parent segment.
- With a custom depth below the tie-in, the valve segment is placed in depth order among the
  segments of the lateral.

### 4.5 Standalone valve

- No segment is added. A `WSEGVALV` row is attached to an existing segment of the main bore or
  lateral, found from the valve depth.

### 4.6 Fishbones ICD

- One branch with one 0.1 m segment per sub, ending at the sub depth. The fishbone laterals of the
  sub connect to this segment.
- One `WSEGVALV` row per sub. The status is always `OPEN`.

```
area = PI * (ICD orifice diameter / 2)^2 * ICDs per sub
```

- When ICD segments of several subs connect to the same cell, the areas are summed per cell, and
  each ICD segment reports the largest sum it takes part in.

### 4.7 One cell, one segment

A grid cell can be connected to one segment only. When several branches claim the same cell, the
first claim wins in the order perforations, fishbones, fractures. Later `COMPSEGS` rows for the cell
are dropped.

## 5. Keyword item mapping

Items never set by ResInsight are written as `1*`.

### 5.1 `WSEGVALV`

| Item | Column header | Row field (`WsegvalvRow`) | Value |
|---|---|---|---|
| 1 | Well | `well` | Well name for export |
| 2 | Seg No | `segmentNumber` | The valve segment; for a standalone valve an existing segment |
| 3 | Cv | `cv` | Template flow coefficient; fishbones: ICD flow coefficient |
| 4 | Ac | `area` | Flow area, see sections 3 and 4 |
| 5 | XtraLen | `extraLength` | not set |
| 6 | PipeD | `pipeD` | not set |
| 7 | Rough | `roughness` | not set |
| 8 | AreaPipe | `pipeA` | not set |
| 9 | Status | `status` | `OPEN` or `SHUT` from the valve *Is Open*; fishbones: `OPEN` |
| 10 | AreaMax | `maxA` | not set |

### 5.2 `WSEGAICD`

| Item | Row field (`WsegaicdRow`) | Value |
|---|---|---|
| 1 | `well` | Well name for export |
| 2, 3 | `segment1`, `segment2` | The valve segment (same number twice) |
| 4 | `strength` | Strength of AICD |
| 5 | `length` | Flow scaling factor of the cell |
| 6 | `densityCali` | Calibration Fluid Density |
| 7 | `viscosityCali` | Calibration Fluid Viscosity |
| 8 | `criticalValue` | Critical Water in Liquid Fraction for emulsions, optional |
| 9 | `widthTrans` | Emulsion Viscosity Transition Region, optional |
| 10 | `maxViscRatio` | Max Ratio of Emulsion to Continuous Viscosity, optional |
| 11 | `methodScalingFactor` | 1 |
| 12 | `maxAbsRate` | Max Flow Rate for AICD Device (see section 7) |
| 13 | `flowRateExponent` | Volume Flow Rate Exponent |
| 14 | `viscExponent` | Viscosity Function Exponent |
| 15 | `status` | `OPEN` or `SHUT` from the template *Device Open?* |
| 16, 17, 18 | `oilFlowFraction`, `waterFlowFraction`, `gasFlowFraction` | Density exponents, optional |
| 19, 20, 21 | `oilViscFraction`, `waterViscFraction`, `gasViscFraction` | Viscosity exponents, optional |

### 5.3 `WSEGSICD`

| Item | Row field (`WsegsicdRow`) | Value |
|---|---|---|
| 1 | `well` | Well name for export |
| 2, 3 | `segment1`, `segment2` | The valve segment (same number twice) |
| 4 | `strength` | Strength of the SICD device |
| 5 | `length` | Flow scaling factor of the cell |
| 6 | `densityCali` | Calibration Fluid Density, optional |
| 7 | `viscosityCali` | Calibration Fluid Viscosity, optional |
| 8 | `criticalValue` | EMLCRT, optional |
| 9 | `widthTrans` | EMLTRNS, optional |
| 10 | `maxViscRatio` | EMLMAX, optional |
| 11 | `methodScalingFactor` | 1 |
| 12 | `maxAbsRate` | CALRATE (see section 7) |
| 13 | `status` | `OPEN` or `SHUT` from the template *Device Open?* |

## 6. Exported examples

The examples are real output from a local build of the `dev` branch (2026-12-10), written with
`Case.export_msw_completions`. Rows of the main bore are left out and marked with `...`. The
complete output files are in [valve-model-examples](valve-model-examples).

Examples 6.1 to 6.5 use `TestModels/TEST10K_FLT_LGR_NNC` with `wellpath_a.dev`. Examples 6.6 and
6.7 use `TestModels/msw-export/project-files/standalone-valve.rsp`.

### 6.1 ICV

Perforation 500 - 630, ICV at 560, template with orifice diameter 12.5 mm and flow coefficient 0.85.
Area = PI * 0.00625^2 = 1.227e-4 m2.

```
WELSEGS
-- Well          Dep 1          Tlen 1        Vol 1     Len&Dep     PresDrop
   WellPathA     4140.21758     162.72368     1*        ABS         'HF-'    /
-- First Seg     Last Seg     Branch No     Outlet Seg     Length         Depth Change     Diam        Rough    
-- Segments on main bore
...
-- ICV: 560 #1
   55            55           2             12             560.10000      4156.85353       0.15200     0.0000100 /
/
COMPSEGS
-- Name     
   WellPathA /
-- I      J      K      Branch no     Start Length     End Length     Dir Pen     End Range     Connection Depth
   31     42     21     2             560.00000        560.10000       /
   32     42     21     2             560.00000        560.10000       /
   32     43     21     2             560.00000        560.10000       /
/
WSEGVALV
-- Well          Seg No     Cv          Ac            XtraLen     PipeD     Rough     AreaPipe     Status     AreaMax
-- ICV: 560
   WellPathA     55         0.85000     0.0001227     1*          1*        1*        1*           OPEN       1*      /
/
```

With `is_open = False` on the valve, the only change is the status:

```
   WellPathA     55         0.85000     0.0001227     1*          1*        1*        1*           SHUT       1*      /
```

### 6.2 ICD

Perforation 900 - 1000, 2 ICDs over 900 - 1000, orifice diameter 8 mm (area 5.027e-5 m2), flow
coefficient 0.7. The first ICD covers 900 - 950 and overlaps two cells: 49.13 m and 0.87 m. Its area
is split 4.939e-5 and 8.75e-7.

```
-- 2 ICDs: 900 - 1000 #1
   55            55           2             20             924.27066      4157.48252       0.15200     0.0000100 /
-- 2 ICDs: 900 - 1000 #1
   56            56           3             21             965.58358      4157.59421       0.15200     0.0000100 /
-- 2 ICDs: 900 - 1000 #2
   57            57           4             21             965.58358      4157.59421       0.15200     0.0000100 /
-- 2 ICDs: 900 - 1000 #2
   58            58           5             22             990.16745      4159.31225       0.15200     0.0000100 /
-- 2 ICDs: 900 - 1000 #2
   59            59           6             24             1023.54835     4160.09667       0.15200     0.0000100 /
/
COMPSEGS
-- Name     
   WellPathA /
-- I      J      K      Branch no     Start Length     End Length     Dir Pen     End Range     Connection Depth
   34     44     24     2             900.00000        949.12965       /
   34     44     25     3             949.12965        950.00000       /
   34     44     26     5             981.83752        998.29738       /
   34     45     26     6             998.29738        1000.00000      /
/
WSEGVALV
-- Well          Seg No     Cv          Ac            XtraLen     PipeD     Rough     AreaPipe     Status     AreaMax
-- 2 ICDs: 900 - 1000
   WellPathA     55         0.70000     4.939e-05     1*          1*        1*        1*           OPEN       1*      /
-- 2 ICDs: 900 - 1000
   WellPathA     56         0.70000     8.75e-07      1*          1*        1*        1*           OPEN       1*      /
-- 2 ICDs: 900 - 1000
   WellPathA     57         0.70000     3.201e-05     1*          1*        1*        1*           OPEN       1*      /
-- 2 ICDs: 900 - 1000
   WellPathA     58         0.70000     1.655e-05     1*          1*        1*        1*           OPEN       1*      /
-- 2 ICDs: 900 - 1000
   WellPathA     59         0.70000     1.712e-06     1*          1*        1*        1*           OPEN       1*      /
/
```

Cell (34, 44, 25) spans 949.13 - 981.84 and is covered by both ICDs. It is connected to branch 3
only (section 4.7). Branch 4 (segment 57) has a valve but no `COMPSEGS` row; see section 7.

### 6.3 AICD

Perforation 1200 - 1350, 1 AICD over the interval. Only the five required parameters are set. The
overlaps are 69.57 m, 70.77 m and 9.66 m of 150 m, giving the scaling factors 2.156, 2.120 and 15.52.

```
-- 1 AICD: 1200 - 1350 #1
   55            55           2             27             1234.17084     4158.33795       0.15200     0.0000100 /
-- 1 AICD: 1200 - 1350 #1
   56            56           3             28             1305.05305     4157.33924       0.15200     0.0000100 /
-- 1 AICD: 1200 - 1350 #1
   57            57           4             30             1390.58975     4156.73932       0.15200     0.0000100 /
/
COMPSEGS
-- Name     
   WellPathA /
-- I      J      K      Branch no     Start Length     End Length     Dir Pen     End Range     Connection Depth
   35     46     28     2             1200.00000       1269.56953      /
   36     46     28     3             1269.56953       1340.33657      /
   36     47     28     4             1340.33657       1350.00000      /
/
WSEGAICD
-- Column Overview:
-- 01: Well Name
-- 02: Segment Number
-- 03: Segment Number
-- 04: Strength of AICD
-- 05: Flow Scaling Factor for AICD
-- 06: Density of Calibration Fluid
-- 07: Viscosity of Calibration Fluid
-- 08: Critical water in liquid fraction for emulsions viscosity model
-- 09: Emulsion viscosity transition region
-- 10: Max ratio of emulsion viscosity to continuous phase viscosity
-- 11: Flow scaling factor method
-- 12: Maximum flow rate for AICD device
-- 13: Volume flow rate exponent, x
-- 14: Viscosity function exponent, y
-- 15: Device OPEN/SHUT
-- 16: Exponent of the oil flowing fraction in the density mixture calculation
-- 17: Exponent of the water flowing fraction in the density mixture calculation
-- 18: Exponent of the gas flowing fraction in the density mixture calculation
-- 19: Exponent of the oil flowing fraction in the density viscosity calculation
-- 20: Exponent of the water flowing fraction in the density viscosity calculation
-- 21: Exponent of the gas flowing fraction in the density viscosity calculation
--        01 02 03      04     05   06   07 08 09 10 11  12  13  14   15 16 17 18 19 20 21
   WellPathA 55 55 0.00021 2.1561 1000 1.45 1* 1* 1*  1 inf 2.1 0.5 OPEN 1* 1* 1* 1* 1* 1* /
   WellPathA 56 56 0.00021 2.1196 1000 1.45 1* 1* 1*  1 inf 2.1 0.5 OPEN 1* 1* 1* 1* 1* 1* /
   WellPathA 57 57 0.00021 15.522 1000 1.45 1* 1* 1*  1 inf 2.1 0.5 OPEN 1* 1* 1* 1* 1* 1* /
/
```

Item 12 is `inf` because *Max Flow Rate* is not set; see section 7. With *Max Flow Rate* = 5,
*Critical Water in Liquid Fraction* = 0.7 and *Density Exponent of Oil Fraction* = 1:

```
--        01 02 03      04     05   06   07  08 09 10 11 12  13  14   15 16 17 18 19 20 21
   WellPathA 55 55 0.00021 2.1561 1000 1.45 0.7 1* 1*  1  5 2.1 0.5 OPEN  1 1* 1* 1* 1* 1* /
   WellPathA 56 56 0.00021 2.1196 1000 1.45 0.7 1* 1*  1  5 2.1 0.5 OPEN  1 1* 1* 1* 1* 1* /
   WellPathA 57 57 0.00021 15.522 1000 1.45 0.7 1* 1*  1  5 2.1 0.5 OPEN  1 1* 1* 1* 1* 1* /
```

### 6.4 SICD

Perforation 1500 - 1600, 1 SICD over the interval, strength 0.001, calibration density 1000 and
max surface flow rate 5. `WELSEGS` and `COMPSEGS` have the same layout as for AICD.

```
WSEGSICD
-- Column Overview:
-- 01: Well Name
-- 02: Segment Number
-- 03: Segment Number
-- 04: Strength of SICD
-- 05: Flow Scaling Factor for SICD
-- 06: Density of Calibration Fluid
-- 07: Viscosity of Calibration Fluid
-- 08: Critical water in liquid fraction for emulsions viscosity model
-- 09: Emulsion viscosity transition region
-- 10: Max ratio of emulsion viscosity to continuous phase viscosity
-- 11: Flow scaling factor method
-- 12: Maximum flow rate for SICD device
-- 13: Device OPEN/SHUT
--        01 02 03    04     05   06 07 08 09 10 11 12   13
   WellPathA 55 55 0.001 8.9839 1000 1* 1* 1* 1*  1  5 OPEN /
   WellPathA 56 56 0.001 1.4129 1000 1* 1* 1* 1*  1  5 OPEN /
   WellPathA 57 57 0.001  5.527 1000 1* 1* 1* 1*  1  5 OPEN /
/
```

Without the max surface flow rate, item 12 is written as `inf`.

### 6.5 Fishbones ICD

Fishbones with subs at 2200 and 2250, 3 ICDs per sub, ICD orifice diameter 7 mm and ICD flow
coefficient 1.5. Area = PI * 0.0035^2 * 3 = 1.155e-4 m2.

```
-- ICD sub 1
   53            53           2             46             2200.00000     4136.51395       0.15000     0.0000500 /
-- Lateral 1
   54            54           3             53             2205.02792     4135.05504       0.02148     0.0010000 /
   55            55           3             54             2211.00000     4132.78229       0.02148     0.0010000 /
...
-- ICD sub 2
   64            64           6             47             2250.00000     4135.65758       0.15000     0.0000500 /
...
/
COMPSEGS
-- Name     
   WellPathA /
-- I      J      K      Branch no     Start Length     End Length     Dir Pen     End Range     Connection Depth
   39     54     18     2             2199.90000       2200.00000      /
   39     54     17     3             2205.02792       2211.00000      /
...
/
WSEGVALV
-- Well          Seg No     Cv          Ac            XtraLen     PipeD     Rough     AreaPipe     Status     AreaMax
-- ICD sub 1
   WellPathA     53         1.50000     0.0001155     1*          1*        1*        1*           OPEN       1*      /
-- ICD sub 2
   WellPathA     64         1.50000     0.0001155     1*          1*        1*        1*           OPEN       1*      /
/
```

### 6.6 Lateral outlet valve

Lateral `Well-1 Y2` tied in at MD 593.01 on `Well-1 Y1`, with an outlet valve. The valve is
segment 11, the first segment of branch 2, from 593.01 to 593.11. Its outlet is segment 5 on the
main bore, which ends at 593.01.

```
WELSEGS
-- Well       Dep 1          Tlen 1      Vol 1     Len&Dep     PresDrop
   Well-1     2667.78194     0.00000     1*        ABS         'HF-'    /
-- First Seg     Last Seg     Branch No     Outlet Seg     Length         Depth Change     Diam        Rough    
-- Segments on main bore
   2             2            1             1              64.43757       2670.50678       0.15200     0.0000100 /
   3             3            1             2              290.01681      2680.04575       0.15200     0.0000100 /
   4             4            1             3              517.49109      2689.66485       0.15200     0.0000100 /
   5             5            1             4              593.00764      2692.85818       0.15200     0.0000100 /
...
-- ICV valve for Well-1 Y2
   11            11           2             5              593.10764      2692.86226       0.15200     0.0000100 /
-- Segments on lateral Well-1 Y2
   12            12           2             11             627.54072      2694.20735       0.15200     0.0000100 /
   13            13           2             12             702.69627      2696.27222       0.15200     0.0000100 /
...
/
```

```
WSEGVALV
-- Well       Seg No     Cv          Ac            XtraLen     PipeD     Rough     AreaPipe     Status     AreaMax
-- ICV: 250
   Well-1     2          0.70000     5.027e-05     1*          1*        1*        1*           OPEN       1*      /
-- ICV valve for Well-1 Y2
   Well-1     11         0.70000     5.027e-05     1*          1*        1*        1*           OPEN       1*      /
/
```

The project has a custom outlet valve depth of 400. It is above the tie-in depth and is not used.

### 6.7 Standalone valve

The same project has a standalone valve `ICV: 250` on `Well-1 Y1`. No segment is added. The
`WSEGVALV` row (first row in the table above) refers to segment 2 of the main bore.

## 7. Behaviour to review

These points were found while writing this document. They are observations of the current code
and output, not decisions.

| # | Observation | Where |
|---|---|---|
| 1 | An unset *Max Flow Rate* (AICD) or *Max Surface Flow Rate* (SICD) is written as `inf` in item 12. All other unset optional values are written as `1*` | `applyAicdTemplateValues`, `applySicdTemplateValues` in `RicMswBranchBuilder.cpp` |
| 2 | `OPEN`/`SHUT` for AICD and SICD comes from *Device Open?* in the template. *Is Open* on the valve is used for ICV and ICD only. One AICD valve cannot be shut without shutting every valve using the template | `buildValveBranches` |
| 3 | When two ICD/AICD/SICD valves cover the same cell, the cell is connected to the first valve only. The second valve keeps a segment and its share of area or scaling factor, with no connection (example 6.2, segment 57) | `buildValveBranches`, cell ownership in `RicWellPathExportMswGeometryPath.cpp` |
| 4 | A standalone valve at MD 250 is attached to segment 2, which spans 0 - 64.4. Segment 3 spans 64.4 - 290.0 and contains the valve depth (example 6.7) | `findOutletSegmentForMD` used for standalone valves |
| 5 | A custom outlet valve depth above the tie-in depth is ignored without a message | `RicWellPathExportMswGeometryPath.cpp` |
| 6 | AICD and SICD parameters are exported as entered. The UI labels change with the unit system, the values are not converted | `RimWellPathAicdParameters`, `RimWellPathSicdParameters` |

## 8. The current SIMEVENTS `VALVE` event

Syntax (SIMEVENTS 1.1):

```
@2024-03-01  VALVE  MD=2100  TYPE=ICV  STATE=OPEN  CV=0.7  AREA=0.0001
```

Attributes: `MD` and `TYPE` (`ICV`, `ICD`, `AICD`) are required. `STATE`, `CV`, `AREA` and the five
`AICD_*` attributes are optional.

Processing:

1. `rips.simulator_events._apply_valve` calls `timeline.add_valve_event(...)`. This stores a
   `RimWellEventValve` on the well event timeline.
2. `timeline.set_timestamp()` applies the events up to a date. `RimWellEventTimeline::applyValveEvent`
   then:
   - finds the perforation interval containing `MD`; if there is none, the event is not applied;
   - creates a `RimWellPathValve` in that perforation, with the event date as custom start date;
   - places an ICV at `MD`. An ICD or AICD is one valve covering the whole perforation interval;
   - creates a new `RimValveTemplate` named `Event Valve <MD>` from the event values and assigns it
     to the valve. The orifice diameter is computed from `AREA`: `2000 * sqrt(AREA / PI)` mm.
3. `generate_schedule_text()` writes the MSW keywords for each date through the export described
   in section 4.

Example: two perforation events on 2024-01-01, then

```
add_valve_event(event_date="2024-02-01", measured_depth=560.0,  valve_type="ICV", state="SHUT", flow_coefficient=0.85, area=0.0002)
add_valve_event(event_date="2024-03-01", measured_depth=1250.0, valve_type="AICD", aicd_strength=0.0003)
```

gives this schedule text (shortened):

```
DATES
 1 'FEB' 2024 /
/

WELSEGS
 'WellPathA' 4140.217576 162.7236763 1* 'ABS' 'HF-' /
 57 57 2 12 560.1 4156.853526 0.152 1e-05 /
/

WSEGVALV
 'WellPathA' 57 0.85 0.0002 4* 'OPEN' /
/

DATES
 1 'MAR' 2024 /
/

WSEGVALV
 'WellPathA' 57 0.85 0.0002 4* 'OPEN' /
/

WSEGAICD
 'WellPathA' 58 58 0.0003 2.156116462 1000 1 3* 1 inf 2.1 0.5 'OPEN' /
 'WellPathA' 59 59 0.0003 2.119630816 1000 1 3* 1 inf 2.1 0.5 'OPEN' /
 'WellPathA' 60 60 0.0003 15.52243305 1000 1 3* 1 inf 2.1 0.5 'OPEN' /
/
```

The ICV was added with `state="SHUT"` and is exported as `OPEN`.

## 9. Gaps between the valve model and the `VALVE` event

| # | Gap | Detail |
|---|---|---|
| 1 | `STATE` has no effect | `applyValveEvent` does not pass the state to the valve. The valve is always open |
| 2 | No SICD | `TYPE` accepts `ICV`, `ICD`, `AICD` |
| 3 | 5 of 15 AICD parameters | Only the required ones. The optional emulsion, max rate and exponent parameters cannot be given |
| 4 | No templates | Every event creates its own template. A file cannot define a valve type once and reuse it, or refer to a template in the project. (The event object has a scriptable `valve_template` field in rips; `add_valve_event` has no template argument) |
| 5 | No valve count, spacing or sub-range | An ICD or AICD is always one valve covering the whole perforation interval |
| 6 | No lateral outlet valve | - |
| 7 | No standalone valve | The event needs a perforation at `MD` |
| 8 | No fishbones ICD settings | - |
| 9 | No change of an existing valve | Each event adds a new valve. A valve cannot be shut, re-opened, resized or removed at a later date |
| 10 | Date only | The valve start date drops the time of day. SIMEVENTS dates have second resolution |
| 11 | Metric only | `AREA` is read as m2 and converted to an orifice diameter in mm. The unit system of the file is not considered |
| 12 | Silent skip | A `VALVE` event with no perforation at `MD` is counted as applied by the Python applier and skipped when the timeline is applied |

## 10. Proposed SIMEVENTS valve syntax

This section is a proposal for discussion. Nothing in it is implemented.

### 10.1 Goals

- Describe every valve kind in section 1 from a SIMEVENTS file.
- Define a valve type once and use it on many valves and wells.
- Change the state of a valve over time.
- Keep SIMEVENTS 1.1 files valid.

### 10.2 Valve template declaration

A new typed declaration, in the same namespace as `DATE`, `DURATION`, `WELL` and `FILTER`:

```
VALVE_TEMPLATE ICV_A   = TYPE=ICV   ORIFICE_DIAMETER=12.5  CV=0.85
VALVE_TEMPLATE ICD_A   = TYPE=ICD   ORIFICE_DIAMETER=8.0   CV=0.7
VALVE_TEMPLATE AICD_A  = TYPE=AICD  STRENGTH=0.00021  CALIB_DENSITY=1000  CALIB_VISCOSITY=1.45
                                    RATE_EXPONENT=2.1  VISC_EXPONENT=0.5  MAX_RATE=5.0
VALVE_TEMPLATE SICD_A  = TYPE=SICD  STRENGTH=0.001  CALIB_DENSITY=1000
```

A declared template becomes one `RimValveTemplate` named after the declaration, created when it is
first used, like `FILTER`.

Template attributes:

| Attribute | Types | Maps to |
|---|---|---|
| `TYPE` | all | `ICV`, `ICD`, `AICD`, `SICD` (required) |
| `ORIFICE_DIAMETER` | ICV, ICD | Orifice Diameter |
| `AREA` | ICV, ICD | Alternative to `ORIFICE_DIAMETER`, converted as today |
| `CV` | ICV, ICD | Flow Coefficient |
| `STRENGTH` | AICD, SICD | Strength (item 4) |
| `CALIB_DENSITY` | AICD, SICD | Calibration Fluid Density (item 6) |
| `CALIB_VISCOSITY` | AICD, SICD | Calibration Fluid Viscosity (item 7) |
| `EMULSION_CRITICAL` | AICD, SICD | Critical water in liquid fraction (item 8) |
| `EMULSION_TRANSITION` | AICD, SICD | Emulsion viscosity transition region (item 9) |
| `EMULSION_MAX_RATIO` | AICD, SICD | Max ratio of emulsion to continuous viscosity (item 10) |
| `MAX_RATE` | AICD, SICD | Max flow rate (item 12) |
| `RATE_EXPONENT` | AICD | Volume Flow Rate Exponent (item 13) |
| `VISC_EXPONENT` | AICD | Viscosity Function Exponent (item 14) |
| `DENSITY_EXP_OIL`, `DENSITY_EXP_WATER`, `DENSITY_EXP_GAS` | AICD | Density exponents (items 16 - 18) |
| `VISC_EXP_OIL`, `VISC_EXP_WATER`, `VISC_EXP_GAS` | AICD | Viscosity exponents (items 19 - 21) |

A missing required attribute is a parse error, so an invalid AICD template is found when the file
is read and not when the schedule is exported.

### 10.3 Valve events

```
WELL A1
  # ICV at one depth in a perforation
  @STARTUP          VALVE  MD=2100  TEMPLATE=ICV_A

  # ICD / AICD / SICD: a range with a valve count
  @STARTUP          VALVE  MDSTART=2000  MDEND=2200  COUNT=4  TEMPLATE=AICD_A

  # Standalone ICV, no perforation needed
  @STARTUP          VALVE  MD=250  LOCATION=STANDALONE  TEMPLATE=ICV_A

  # Later state change of an existing valve
  @STARTUP + 180d   VALVE  MD=2100  STATE=SHUT
  @STARTUP + 365d   VALVE  MD=2100  STATE=OPEN  TEMPLATE=ICD_A

WELL A1_LATERAL
  # Outlet valve of a lateral, at the tie-in or at a custom depth
  @STARTUP          VALVE  LOCATION=OUTLET  TEMPLATE=ICV_A
  @STARTUP          VALVE  LOCATION=OUTLET  MD=2650  TEMPLATE=ICV_A
```

Event attributes:

| Attribute | Meaning |
|---|---|
| `TEMPLATE` | A declared `VALVE_TEMPLATE` |
| `MD` | Depth of an ICV, a standalone valve or a custom outlet valve depth |
| `MDSTART`, `MDEND` | Range of ICD, AICD or SICD valves. Default: the perforation interval containing the range |
| `COUNT` or `SPACING` | Number of valves in the range, or distance between them. Default: `COUNT=1` |
| `LOCATION` | `PERFORATION` (default), `STANDALONE` or `OUTLET` |
| `STATE` | `OPEN` (default) or `SHUT` |
| `NAME` | Optional identifier, used to refer to the valve in later events |

The 1.1 form with inline `TYPE`, `CV`, `AREA` and `AICD_*` stays valid. `TEMPLATE` and the inline
type attributes cannot be combined.

### 10.4 State changes

A `VALVE` event that matches an existing valve of the well changes that valve from the event date.
A valve is matched by `NAME` if given, otherwise by `LOCATION` and depth. An event that matches no
valve and has no `TEMPLATE` or `TYPE` is an error.

This needs a change in the data model. Today a valve has one start date and one state. Two
options:

- **A. State history on the valve.** The valve gets a dated list of state, template and area
  changes. The export picks the entry in effect on the export date.
- **B. One valve object per period.** A valve gets an end date. A change ends the valve and adds a
  new one. This fits how the timeline creates objects today, but gives many valve objects.

### 10.5 Grammar additions

```
declaration        = date_decl | duration_decl | well_decl | filter_decl | valve_template_decl ;
valve_template_decl = "VALVE_TEMPLATE" , ident , "=" , attribute , { attribute } ;
valve_attribute    = "MD" | "MDSTART" | "MDEND" | "COUNT" | "SPACING" | "LOCATION" | "STATE"
                   | "TEMPLATE" | "NAME" | "COMMENT"
                   | "TYPE" | "CV" | "AREA" | aicd_attribute ;      (* 1.1 inline form *)
```

### 10.6 Version

The additions do not change the meaning of a valid 1.1 file. Proposed version: `SIMEVENTS 1.2`,
with 1.1 files still accepted.

### 10.7 Prerequisites in ResInsight

| Needed for | Change |
|---|---|
| `STATE` | Pass the event state to the valve (gap 1) |
| `STATE` on AICD/SICD | Use the valve state for item 15 / 13, or combine it with *Device Open?* (section 7, point 2) |
| Optional `MAX_RATE` | Write `1*` for an unset max rate (section 7, point 1) |
| `TYPE=SICD` | Add SICD to the event valve type and to `add_valve_event` |
| `TEMPLATE` | Template argument on `add_valve_event`; create templates from Python with all parameters (available today) |
| `MDSTART`, `MDEND`, `COUNT`, `SPACING` | Range and count on `RimWellEventValve` and in `applyValveEvent` |
| `LOCATION=STANDALONE` | Create the valve in the valve collection; scripting support for standalone valves |
| `LOCATION=OUTLET` | Apply to the tie-in of the lateral (`enable_outlet_valve` exists in rips) |
| State changes | Data model option A or B in 10.4 |
| Time of day | Keep the time of the event in the valve start date |

### 10.8 Open questions

1. **Units.** `ORIFICE_DIAMETER` is in mm or inches in the GUI, `AREA` is in m2 in SIMEVENTS 1.1.
   Should the file use one of them only, and how should `UNIT FIELD` be handled? AICD and SICD
   parameters are not converted today.
2. **Long declarations.** SIMEVENTS is line-oriented. AICD templates have up to 15 parameters.
   Is a continuation rule needed (indented lines, as in the example in 10.2), or a block form?
3. **Valve identity.** Is matching by depth enough for state changes, or should `NAME` be required
   when a valve is changed later?
4. **Removing a valve.** Is `STATE=SHUT` enough, or is a way to remove the valve segment needed
   (an ICV that is removed gives the cells back to the main bore)?
5. **Fishbones.** Fishbones are not in SIMEVENTS today. Should the fishbones ICD values be part of
   this work or of a later fishbones event?
6. **Template in the project.** Should `TEMPLATE` also accept the name of a template that already
   exists in the project?
7. **Shared cells.** Should two valves covering the same cell be reported when the file is applied
   (section 7, point 3)?
8. **State change model.** Option A or B in 10.4.
