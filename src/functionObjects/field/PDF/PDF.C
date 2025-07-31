/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2016-2025 OpenFOAM Foundation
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

#include "PDF.H"
#include "coordSet.H"
#include "volFields.H"
#include "addToRunTimeSelectionTable.H"

// * * * * * * * * * * * * * * Static Data Members * * * * * * * * * * * * * //

namespace Foam
{
namespace functionObjects
{
    defineTypeNameAndDebug(PDF, 0);
    addToRunTimeSelectionTable(functionObject, PDF, dictionary);
}
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

Foam::functionObjects::PDF::PDF
(
    const word& name,
    const Time& runTime,
    const dictionary& dict
)
:
    fvMeshFunctionObject(name, runTime, dict),
    fvCellSet(fvMeshFunctionObject::mesh_, dict),
    file_(obr_, name)
{
    read(dict);
}


// * * * * * * * * * * * * * * * * Destructor  * * * * * * * * * * * * * * * //

Foam::functionObjects::PDF::~PDF()
{}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

bool Foam::functionObjects::PDF::read(const dictionary& dict)
{
    fvMeshFunctionObject::read(dict);

    dict.lookup("field") >> fieldName_;
    dict.lookup("max") >> max_;
    min_ = dict.lookupOrDefault<scalar>("min", 0);
    dict.lookup("nBins") >> nBins_;

    formatterPtr_ = setWriter::New(dict.lookup("setFormat"), dict);

    return true;
}


Foam::wordList Foam::functionObjects::PDF::fields() const
{
    return wordList(fieldName_);
}


bool Foam::functionObjects::PDF::execute()
{
    return true;
}


bool Foam::functionObjects::PDF::write()
{
    Log << type() << " " << name() << " write:" << nl;

    autoPtr<volScalarField> fieldPtr;
    if (obr_.foundObject<volScalarField>(fieldName_))
    {
        Log << "    Looking up field " << fieldName_ << endl;
    }
    else
    {
        Log << "    Reading field " << fieldName_ << endl;
        fieldPtr.reset
        (
            new volScalarField
            (
                IOobject
                (
                    fieldName_,
                    time_.name(),
                    fvMeshFunctionObject::mesh_,
                    IOobject::MUST_READ,
                    IOobject::NO_WRITE
                ),
                fvMeshFunctionObject::mesh_
            )
        );
    }

    const volScalarField& field =
    (
         fieldPtr.valid()
       ? fieldPtr()
       : obr_.lookupObject<volScalarField>(fieldName_)
    );

    const scalarField& V = fvMeshFunctionObject::mesh_.V();
    const labelUList& zoneCells = fvCellSet::cells();

    // Calculate mean and standard deviation
    scalar mean = 0;
    forAll(zoneCells, celli)
    {
        mean += field[celli]*V[celli];
    }
    mean /= fvCellSet::V();

    scalar sigma = 0;
    forAll(zoneCells, celli)
    {
        sigma += sqr(field[celli] - mean)*V[celli];
    }
    sigma = sqrt(sigma/fvCellSet::V());

    Log << "    Mean = " << mean << nl
        << "    Standard deviation = " << sigma << endl;

    // Calculate the mid-points of bins for the graph axis
    const scalar minN = (min_ - mean)/sigma;
    const scalar maxN = (max_ - mean)/sigma;
    const scalar delta = (maxN - minN)/nBins_;
    scalarField xBin(nBins_);
    scalar x = minN + 0.5*delta;
    forAll(xBin, i)
    {
        xBin[i] = x;
        x += delta;
    }

    // Bin the normalized values
    scalarField volFrac(nBins_, 0);
    forAll(zoneCells, celli)
    {
        const scalar norm = (field[celli] - mean)/sigma;
        const label bini = min
        (
            max(0, label((norm - minN)/delta)),
            nBins_ - 1
        );

        if (bini >= 0 && bini < nBins_)
        {
            volFrac[bini] += V[celli];
        }
    }


    if (Pstream::master())
    {
        const scalar sumVol = sum(volFrac);

        if (sumVol > small)
        {
            volFrac /= sumVol;

            formatterPtr_().write
            (
                file_.baseTimeDir(),
                typeName,
                coordSet(true, fieldName_, xBin),
                "PDF",
                volFrac
            );
        }
    }

    return true;
}


// ************************************************************************* //
