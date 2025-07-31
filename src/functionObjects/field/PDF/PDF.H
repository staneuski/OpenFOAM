/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2016-2025 OpenFOAM Foundation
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
    Foam::functionObjects::PDF

Description
    Write the volume-weighted probability density function (PDF)
    of a volScalarField.

    Example:
    \verbatim
    PDF1
    {
        type            PDF;

        libs            ( "libfieldFunctionObjects_aalto.so");

        select          cellZone;
        cellZone        c0;

        field           p;
        nBins           100;
        min             -5;
        max             5;
        setFormat       gnuplot;
    }
    \endverbatim

Authors
    Stanislau Stasheuski, Aalto University, 2025.
    stanislau.stasheuski[at]aalto.fi

    Henry Weller, CFD-Direct, 2022.

Usage
    \table
        Property     | Description                | Required    | Default value
        type         | type name: PDF             | yes         |
        select       | fvCellSet type: see below  | yes         |
        cellZone     | Name of fvCellSet if required | no       |
        field        | Field to analyse           | yes         |
        nBins        | Number of bins for the histogram | yes   |
        max          | Maximum value sampled      | yes         |
        min          | minimum value sampled      | no          | 0
        setFormat    | Output format              | yes         |
    \endtable

    Where \c select options are:
    \plaintable
        cellZone     | requires a 'name' entry to specify the cellZone
        all          | all cells
    \endplaintable

See also
    Foam::functionObject
    Foam::functionObjects::fvMeshFunctionObject
    Foam::fvCellSet
    Foam::functionObjects::writeFile

SourceFiles
    PDF.C

\*---------------------------------------------------------------------------*/

#ifndef functionObjects_PDF_H
#define functionObjects_PDF_H

#include "fvMeshFunctionObject.H"
#include "fvCellSet.H"
#include "writeFile.H"
#include "setWriter.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{

/*---------------------------------------------------------------------------*\
                          Class PDF Declaration
\*---------------------------------------------------------------------------*/

class PDF
:
    public fvMeshFunctionObject,
    public fvCellSet
{
    // Private Data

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
    TypeName("PDF");


    // Constructors

        //- Construct from Time and dictionary
        PDF
        (
            const word& name,
            const Time& runTime,
            const dictionary& dict
        );

        //- Disallow default bitwise copy construction
        PDF(const PDF&) = delete;


    // Destructor
    virtual ~PDF();


    // Member Functions

        //- Read the PDF data
        virtual bool read(const dictionary&);

        //- Return the list of fields required
        virtual wordList fields() const;

        //- Execute, currently does nothing
        virtual bool execute();

        //- Calculate the PDF and write.
        //  foamPostProcess overrides the usual writeControl behaviour and
        //  forces writing always (used in post-processing mode)
        virtual bool write();


    // Member Operators

        //- Disallow default bitwise assignment
        void operator=(const PDF&) = delete;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace functionObjects
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
