/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2023-2025 Aalto University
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

#include "BilgersMixtureFraction.H"
#include "Time.H"
#include "fvMesh.H"
#include "addToRunTimeSelectionTable.H"
#include "volFields.H"
#include "fluidMulticomponentThermo.H"
#include "multicomponentMixture.H"
#include "sutherlandTransport.H"
#include "janafThermo.H"
#include "sensibleEnthalpy.H"
#include "perfectGas.H"
#include "specie.H"

// * * * * * * * * * * * * * * Static Data Members * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{
    defineTypeNameAndDebug(BilgersMixtureFraction, 0);
    addToRunTimeSelectionTable(functionObject, BilgersMixtureFraction, dictionary);
}
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

Foam::functionObjects::BilgersMixtureFraction::BilgersMixtureFraction
(
    const word& name,
    const Time& runTime,
    const dictionary& dict
)
:
    fvMeshFunctionObject(name, runTime, dict),
    fieldName_(dict.lookupOrDefault<word>("fieldName", typeName)),
    betaO_(0),
    betaF_(0),
    alpha_(mesh_.lookupObject<fluidMulticomponentThermo>(physicalProperties::typeName).species().size(), 0.0)
{
    read(dict);
}


// * * * * * * * * * * * * * * * * Destructor  * * * * * * * * * * * * * * * //

Foam::functionObjects::BilgersMixtureFraction::~BilgersMixtureFraction()
{}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

bool Foam::functionObjects::BilgersMixtureFraction::read(const dictionary& dict)
{
    // const dictionary& dict = mixFracDict.subDict(species_[i]).subDict("elements");
    // Doesn't work. TODO: fix? If possible at all...
    // const auto& mixture = refCast<const multiComponentMixture<sutherlandTransport<janafThermo<perfectGas<specie>>>>>(thermo());
    // mixture.specieComposition(0); // in multiComponentMixture there is a function to get elements

    const fluidMulticomponentThermo& thermo = 
        mesh_.lookupObject<fluidMulticomponentThermo>
        (
            physicalProperties::typeName
        );
    // const basicSpecieMixture& mixture = thermo.composition();
    const speciesTable& species_ = thermo.species();


    List<List<scalar> > Yconst( 2, List<scalar>(species_.size(),0.0) );
    forAll(species_, i)
    {
        Yconst[0][i] =
            dict.subDict
            (
                "oxidizerMassFractions"
            ).lookupOrDefault(species_[i], 0.0);
        Yconst[1][i] =
            dict.subDict
            (
                "fuelMassFractions"
            ).lookupOrDefault(species_[i], 0.0);
    }

    if (mag(1.0 - sum(Yconst[0])) > SMALL || mag(1.0 - sum(Yconst[1])) > SMALL)
    {
        FatalErrorInFunction
        << "oxidizerMassFractions or fuelMassFractions do not sum up to 1.0"
        << abort(FatalError);
    }

    word dictName;
    if (obr_.foundObject<dictionary>("physicalProperties"))
    {
        dictName = "physicalProperties";
    } else if (obr_.foundObject<dictionary>("thermophysicalProperties")) {
        dictName = "thermophysicalProperties";
    }

    const dictionary& physicalProperties = obr_.lookupObject<dictionary>(dictName);

    forAll(alpha_, i)
    {
        const dictionary& dict = physicalProperties.subDict(species_[i]).subDict("elements");
        scalar a0 = 2.0*dict.lookupOrDefault<label>("C",0)/thermo.WiValue(i);
        scalar a1 = 0.5*dict.lookupOrDefault<label>("H",0)/thermo.WiValue(i);
        scalar a2 = -1.0*dict.lookupOrDefault<label>("O",0)/thermo.WiValue(i);
        alpha_[i] = a0 + a1 + a2;
    }

    forAll(species_, i)
    {
        betaO_ += alpha_[i]*Yconst[0][i];
        betaF_ += alpha_[i]*Yconst[1][i];
    }

    return true;
}


bool Foam::functionObjects::BilgersMixtureFraction::execute()
{
    return true;
}


bool Foam::functionObjects::BilgersMixtureFraction::end()
{
    return true;
}


bool Foam::functionObjects::BilgersMixtureFraction::write()
{
    const fluidMulticomponentThermo& thermo = mesh_.lookupObject<fluidMulticomponentThermo>
    (
        physicalProperties::typeName
    );
    const PtrList<volScalarField>& Y = thermo.Y();

    volScalarField Z
    (
        IOobject
        (
            fieldName_,
            time_.name(),
            mesh_,
            IOobject::NO_READ,
            IOobject::NO_WRITE
        ),
        mesh_,
        dimensionedScalar(dimless, 0.0)
    );

    forAll(Z, celli)
    {
        scalar beta = 0.0;
        forAll(Y, spi)
        {
            const scalarField& Yi = Y[spi];        
            beta += alpha_[spi]*Yi[celli];
        }
        Z[celli] = (beta - betaO_)/(betaF_ - betaO_);
    }
    Z.write();
    return true;
}


// ************************************************************************* //
