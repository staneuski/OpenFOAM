/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2025 Aalto University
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
    Foam::functionObjects::flameFields

Description
    Calculates curvature, strain rate, and stretch rate in the whole domain,
    based on the gradient of the progress variable field theta. 
    Can be executed only in run time, since requires ddt of the progress
    variable field.
    Progress variable field can be calculated using e.g. coded function
    object:

    \verbatim
    theta
    {
        libs        ("libutilityFunctionObjects.so");

        type coded;

        codeExecute
        #{
            const dimensionedScalar T0(dimensions::temperature, 298.0);
            const dimensionedScalar Tad(dimensions::temperature, 1642.4582);
            const volScalarField& T = mesh().lookupObject<volScalarField>("T");
            tmp<volScalarField> ttheta
            (
                new volScalarField
                (
                    IOobject
                    (
                        "theta",
                        time_.timeName(),
                        mesh()
                    ),
                    (T - T0)/(Tad - T0)
                )
            );
            store(ttheta);
        #};
    }
    \endverbatim

    Example of function object specification:
    \verbatim
    flameFields1
    {
        type            flameFields;
        libs            ( "libfieldFunctionObjects_aalto.so" );
        ...
        theta           theta; // Name of the progress variable field
    }
    \endverbatim

Authors
    Ilya Morev, Aalto University, 2025.
    ilya.morev[at]aalto.fi

    This file is developed as part of premixed-flames package.

Usage
    \table
        Property     | Description               | Required | Default value
        type         | type name: flameFields    | yes      |
        theta        | name of the progress variable field | yes       |
        U            | name of the velocity field | no      | U
    \endtable

SourceFiles
    flameFields.C

\*---------------------------------------------------------------------------*/

#ifndef flameFields_H
#define flameFields_H

#include "fvMeshFunctionObject.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{

/*---------------------------------------------------------------------------*\
                       Class flameFields Declaration
\*---------------------------------------------------------------------------*/

class flameFields
:
    public fvMeshFunctionObject
{
    // Private Data

        //- Name of velocity field, default is "U"
        word UName_;

        //- Name of progress variable field (0 - fresh, 1 - burnt)
        word thetaName_;

        // //- Name of ddt of the progress variable field
        // word ddtThetaName_;

        //- Optional phase name
        // word phaseName_; // TODO: multiphase requires separate treatment of grad(alpha)


    // Private Member Functions


public:

    //- Runtime type information
    TypeName("flameFields");


    // Constructors

        //- Construct from Time and dictionary
        flameFields
        (
            const word& name,
            const Time& runTime,
            const dictionary& dict
        );

        //- Disallow default bitwise copy construction
        flameFields(const flameFields&) = delete;


    //- Destructor
    virtual ~flameFields();


    // Member Functions

        //- Read the flameFields data
        virtual bool read(const dictionary&);

        //- Return the list of fields required
        virtual wordList fields() const;

        //- Execute, currently does nothing
        virtual bool execute();

        //- Execute at the final time-loop, currently does nothing
        virtual bool end();

        //- Write the flameFields
        virtual bool write();


    // Member Operators

        //- Disallow default bitwise assignment
        void operator=(const flameFields&) = delete;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace functionObjects
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
