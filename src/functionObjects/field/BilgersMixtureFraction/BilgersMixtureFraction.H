/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2023-2025 Aalto University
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
    Foam::functionObjects::BilgersMixtureFraction

Description
    This function object calculates mixture fraction according to Bilger's
    definition.

    Example of function object specification:
    \verbatim
    BilgersMixtureFraction
    {
        type            BilgersMixtureFraction;
        libs            ( "libfieldFunctionObjects_aalto.so" );
        writeControl    writeTime;
        oxidizerMassFractions
        {
            N2 0.71;
            O2 0.29;
        }
        fuelMassFractions
        {
            CH4 1;
        }
    }
    \endverbatim

Authors
    Ilya Morev, Aalto University, 2023-2025.
    ilya.morev[at]aalto.fi

    This file is developed as part of premixed-flames package.

Usage
    \table
        Property     | Description               | Required | Default value
        type         | type name: BilgersMixtureFraction | yes |
    \endtable

SourceFiles
    BilgersMixtureFraction.C

\*---------------------------------------------------------------------------*/

#ifndef BilgersMixtureFraction_H
#define BilgersMixtureFraction_H

#include "fvMeshFunctionObject.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{

/*---------------------------------------------------------------------------*\
                       Class BilgersMixtureFraction Declaration
\*---------------------------------------------------------------------------*/

class BilgersMixtureFraction
:
    public fvMeshFunctionObject
{
    // Private Data

        //- Name of the field to write
        word fieldName_;
        
        //- Beta coefficient of the oxidizer stream
        scalar betaO_;

        //- Beta coefficient of the fuel stream
        scalar betaF_;

        //- Alpha coefficients
        List<scalar> alpha_;


    // Private Member Functions


public:

    //- Runtime type information
    TypeName("BilgersMixtureFraction");


    // Constructors

        //- Construct from Time and dictionary
        BilgersMixtureFraction
        (
            const word& name,
            const Time& runTime,
            const dictionary& dict
        );

        //- Disallow default bitwise copy construction
        BilgersMixtureFraction(const BilgersMixtureFraction&) = delete;


    //- Destructor
    virtual ~BilgersMixtureFraction();


    // Member Functions

        //- Read the BilgersMixtureFraction data
        virtual bool read(const dictionary&);

        //- Execute, currently does nothing
        virtual bool execute();

        //- Return the list of fields required
        virtual wordList fields() const
        {
            return wordList::null();
        }

        //- Execute at the final time-loop, currently does nothing
        virtual bool end();

        //- Write the BilgersMixtureFraction
        virtual bool write();

    // Member Operators

        //- Disallow default bitwise assignment
        void operator=(const BilgersMixtureFraction&) = delete;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace functionObjects
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
