/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2027-     Equinor ASA
//
//  ResInsight is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  ResInsight is distributed in the hope that it will be useful, but WITHOUT ANY
//  WARRANTY; without even the implied warranty of MERCHANTABILITY or
//  FITNESS FOR A PARTICULAR PURPOSE.
//
//  See the GNU General Public License at <http://www.gnu.org/licenses/gpl.html>
//  for more details.
//
/////////////////////////////////////////////////////////////////////////////////

#pragma once

#include <array>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

//==================================================================================================
//
// One grid (the main grid or an LGR) of an EGRID/FEGRID file.
//
// Only the low level array access of opm-common is used, the interpretation of the grid file is owned
// by ResInsight. The main grid and the LGRs opened with localGrid() share the same file.
//
//==================================================================================================
class RifEclipseGrid
{
public:
    struct Connection
    {
        int   grid1Id;
        int   grid1CellNumber; // 1-based global cell index within grid1
        int   grid2Id;
        int   grid2CellNumber; // 1-based global cell index within grid2
        float transmissibility;
    };

    // Opens the main grid. Throws on failure.
    explicit RifEclipseGrid( const std::filesystem::path& gridFilePath );

    RifEclipseGrid localGrid( const std::string& lgrName ) const;

    const std::string&              name() const;
    const std::vector<std::string>& lgrNames() const;
    const std::vector<std::string>& lgrParentNames() const;

    const std::array<int, 3>& dimension() const;
    int                       cellCount() const;
    std::array<int, 3>        ijkFromGlobalIndex( int globalIndex ) const;

    bool isRadial() const;

    // -1: not specified, 0: single porosity, 1: dual porosity, 2: dual permeability
    int porosityMode() const;

    const std::string& gridUnit() const;
    const std::string& mapUnits() const;

    // MAPAXES converted to meter according to MAPUNITS, empty when the keyword is not present
    const std::optional<std::array<double, 6>>& mapAxes() const;

    // Zero based cell index in the parent grid for each cell of an LGR, empty for the main grid
    const std::vector<int>& hostCellIndices() const;

    bool hasArray( const std::string& arrayName ) const;

    // One value per cell: 0 inactive, 1 matrix, 2 fracture, 3 matrix and fracture. For single porosity
    // models any positive value is an active matrix cell.
    void setActiveCells( const std::vector<int>& activeCellInfo );

    bool isActive( int globalIndex ) const;
    bool isMatrixActive( int globalIndex ) const;
    bool isFractureActive( int globalIndex ) const;
    int  activeCellCount() const;
    int  matrixActiveCellCount() const;
    int  fractureActiveCellCount() const;

    // Reads COORD and ZCORN. Must be called before cellCorners() is used from multiple threads.
    void loadGeometry();

    // Corner order: top face (i,j), (i+1,j), (i,j+1), (i+1,j+1) followed by the bottom face. Radial
    // grids are converted to Cartesian coordinates around the grid center.
    void cellCorners( int globalIndex, std::array<double, 8>& x, std::array<double, 8>& y, std::array<double, 8>& z );

    // With convertRadial set to false, radius and angle (degrees) are returned in x and y for radial grids
    void cellCorners( const std::array<int, 3>& ijk, std::array<double, 8>& x, std::array<double, 8>& y, std::array<double, 8>& z, bool convertRadial );

    // Four corners for the top or bottom face of each cell of one K layer within the box { i1, i2, j1, j2 }
    std::vector<std::array<float, 3>> layerCorners( int layer, const std::array<int, 4>& box, bool bottom );

    // Static NNCs of this grid, transmissibilities are read from the INIT file. Returns an empty list if
    // there is no INIT file, throws if the INIT file is inconsistent with the grid file.
    std::vector<Connection> nncConnections( int gridId ) const;

private:
    struct FileContent;

    RifEclipseGrid( std::shared_ptr<FileContent> fileContent, const std::string& gridName );

    int arrayIndex( const std::string& arrayName ) const;

private:
    std::shared_ptr<FileContent> m_file;
    std::string                  m_name;

    std::array<int, 3> m_dimension{};
    bool               m_isRadial = false;

    std::vector<int> m_reservoirIndexOfLayer;
    std::vector<int> m_hostCellIndices;

    std::vector<int> m_activity; // bit 0: matrix, bit 1: fracture
    int              m_activeCellCount         = 0;
    int              m_matrixActiveCellCount   = 0;
    int              m_fractureActiveCellCount = 0;

    std::vector<float> m_coord;
    std::vector<float> m_zcorn;
};
