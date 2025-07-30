/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2025 Aalto University
     \\/     M anipulation  |
-------------------------------------------------------------------------------
License
    This file is originating from OpenFOAM but modified by authors described
    in the according header file.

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

\*---------------------------------------------------------------------------*/

#include "flameFields.H"
#include "Time.H"
#include "fvMesh.H"
#include "addToRunTimeSelectionTable.H"
#include "volFields.H"
#include "fvcGrad.H"
#include "fvcDiv.H"
#include "fvcDdt.H"
#include "surfaceInterpolate.H"

// * * * * * * * * * * * * * * Static Data Members * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{
    defineTypeNameAndDebug(flameFields, 0);
    addToRunTimeSelectionTable(functionObject, flameFields, dictionary);
}
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

Foam::functionObjects::flameFields::flameFields
(
    const word& name,
    const Time& runTime,
    const dictionary& dict
)
:
    fvMeshFunctionObject(name, runTime, dict),
    UName_(dict.lookupOrDefault<word>("U", "U")),
    thetaName_(dict.lookup<word>("theta"))
    // ddThetaName_(dict.lookup<word>("ddt(theta)"))
{
    read(dict);
}


// * * * * * * * * * * * * * * * * Destructor  * * * * * * * * * * * * * * * //

Foam::functionObjects::flameFields::~flameFields()
{}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

bool Foam::functionObjects::flameFields::read(const dictionary& dict)
{
    dict.readIfPresent("U", UName_);
    dict.lookup("theta") >> thetaName_;

    return true;
}


Foam::wordList Foam::functionObjects::flameFields::fields() const
{
    return wordList{UName_, thetaName_};
}


bool Foam::functionObjects::flameFields::execute()
{
    return true;
}


bool Foam::functionObjects::flameFields::end()
{
    return true;
}


bool Foam::functionObjects::flameFields::write()
{
    if (functionObject::postProcess)
    {
        WarningInFunction
            << "ddt is not supported with the postProcess utility"
            << endl;

        return false;
    }

    const volVectorField& U =
        mesh_.lookupObject<volVectorField>(UName_);

    const volScalarField& theta =
        mesh_.lookupObject<volScalarField>(thetaName_);

    const volVectorField gradTheta = fvc::grad(theta);
    const volVectorField n = - gradTheta / mag(gradTheta);
    volScalarField curvature
    (
        IOobject
        (
            "curvature",
            time_.name(),
            mesh_
        ),
        fvc::div(n)
    );

    curvature.write();

    const volTensorField nn = n * n;
    const volTensorField gradU = fvc::grad(U);
    const volScalarField divU = fvc::div(U);
    const volScalarField gradnU = nn && gradU;

    volScalarField strainRate
    (
        IOobject
        (
            "strainRate",
            time_.name(),
            mesh_
        ),
        divU - gradnU
    );

    strainRate.write();

    const volScalarField ddtTheta = fvc::ddt(theta);
    const volScalarField UdotGradTheta = U & gradTheta;
    
    // Info << "Max ddtTheta: "
    //      << max(ddtTheta.internalField()) << endl;

    volScalarField Sd
    (
        IOobject
        (
            "Sd",
            time_.name(),
            mesh_
        ),
        (ddtTheta + UdotGradTheta) / mag(gradTheta)
    );


    Sd.write();

    volScalarField stretchRate
    (
        IOobject
        (
            "stretchRate",
            time_.name(),
            mesh_
        ),
        curvature*Sd + strainRate
    );

    stretchRate.write();

    return true;
}


// ************************************************************************* //
