/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2016-2025 Aalto University
     \\/     M anipulation  |
-------------------------------------------------------------------------------
License
    This file is originating from OpenFOAM and modified by the authors
    described below.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.

Class
    Foam::functionObjects::histogramSelect

Description
    Write the volume-weighted histogramSelect of a volScalarField.

    Maintainance note:
    Foam::functionObjects::histogramSelect gained the functionality
    to sample the field on a cellZone:
    v14: Remove this class for OF14 branch.

    Example:
    \verbatim
    histogramSelect1
    {
        type            histogramSelect;

        libs            ( "libfieldFunctionObjects_aalto.so" );

        field           p;
        cellZone        all;
        nBins           100;
        min             -5;
        max             5;
        setFormat       gnuplot;
    }
    \endverbatim

Authors
    Stanislau Stasheuski, Aalto University, 2025.
    stanislau.stasheuski[at]aalto.fi

    Henry Weller, CFD-Direct, 2025.

Usage
    \table
        Property     | Description             | Required    | Default value
        type         | type name: histogramSelect1    | yes         |
        field        | Field to analyse        | yes         |
        cellZone     | cellZone                | yes         |
        nBins        | Number of bins for the histogramSelect | yes|
        max          | Maximum value sampled   | yes         |
        min          | minimum value sampled   | no          | 0
        setFormat    | Output format           | yes         |
    \endtable

    Where \c cellZone options are:
    \plaintable
        cellZone \<name\>  | Looks-up the named cellZone
        cellZone {type \<zoneGeneratorType\>;...} | \\
            Generates the cellZone locally
        cellZone all       | Selects all cells
    \endplaintable

See also
    Foam::functionObject
    Foam::functionObjects::fvMeshFunctionObject
    Foam::functionObjects::writeFile

SourceFiles
    histogramSelect.C

\*---------------------------------------------------------------------------*/

#ifndef histogramSelect_functionObject_H
#define histogramSelect_functionObject_H

#include "fvMeshFunctionObject.H"
#include "generatedCellZone.H"
#include "writeFile.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{

class setWriter;

namespace functionObjects
{

/*---------------------------------------------------------------------------*\
                          Class histogramSelect Declaration
\*---------------------------------------------------------------------------*/

class histogramSelect
:
    public fvMeshFunctionObject
{
    // Private Data

        //- The cellZone to operate on
        generatedCellZone zone_;

        writeFile file_;

        //- Name of field
        word fieldName_;

        //- Maximum value
        scalar max_;

        //- Minimum value
        scalar min_;

        //- Number of bins
        label nBins_;

        //- Output formatter to write
        autoPtr<setWriter> formatterPtr_;


public:

    //- Runtime type information
    TypeName("histogramSelect");


    // Constructors

        //- Construct from Time and dictionary
        histogramSelect
        (
            const word& name,
            const Time& runTime,
            const dictionary& dict
        );

        //- Disallow default bitwise copy construction
        histogramSelect(const histogramSelect&) = delete;


    // Destructor
    virtual ~histogramSelect();


    // Member Functions

        //- Read the histogramSelect data
        virtual bool read(const dictionary&);

        //- Return the list of fields required
        virtual wordList fields() const;

        //- Execute, currently does nothing
        virtual bool execute();

        //- Calculate the histogramSelect and write.
        //  foamPostProcess overrides the usual writeControl behaviour and
        //  forces writing always (used in post-processing mode)
        virtual bool write();


        // Mesh changes

            //- Update for mesh motion
            virtual void movePoints(const polyMesh&);

            //- Update topology using the given map
            virtual void topoChange(const polyTopoChangeMap&);

            //- Update from another mesh using the given map
            virtual void mapMesh(const polyMeshMap&);

            //- Redistribute or update using the given distribution map
            virtual void distribute(const polyDistributionMap&);


    // Member Operators

        //- Disallow default bitwise assignment
        void operator=(const histogramSelect&) = delete;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace functionObjects
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
