/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2026 Aalto University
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

\*---------------------------------------------------------------------------*/

#include "sigma.H"
#include "fvModels.H"
#include "fvConstraints.H"
#include "mathematicalConstants.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace LESModels
{

// * * * * * * * * * * * * Protected Member Functions  * * * * * * * * * * * //

template<class BasicMomentumTransportModel>
tmp<volScalarField> sigma<BasicMomentumTransportModel>::Dsigma
(
    const volTensorField& gradU
) const
{
    // Limiters
    const dimensionedScalar eps0(dimless, small);
    const dimensionedScalar eps2(dimless/sqr(dimTime), small);
    const dimensionedScalar eps4(dimless/pow4(dimTime), small);
    const dimensionedScalar max2(dimless/sqr(dimTime), great);
    const dimensionedTensor maxTen2(dimless/sqr(dimTime), tensor::max);
    const dimensionedTensor minTen2(dimless/sqr(dimTime), tensor::min);

    const volTensorField G(max(min(gradU.T() & gradU, maxTen2), minTen2));

    // Invariants of G
    const volScalarField I1(tr(G));
    const volScalarField I2(0.5*(sqr(I1) - tr(G & G)));
    const volScalarField I3(det(G));

    // Angles of the analytical eigenvalue solution
    const volScalarField alpha1(max(sqr(I1)/9.0 - I2/3.0, eps4));

    const volScalarField alpha2
    (
        pow3(min(I1, max2))/27.0 - I1*I2/6.0 + 0.5*I3
    );

    const volScalarField alpha3
    (
        1.0/3.0
       *acos
        (
            max
            (
                scalar(-1) + eps0,
                min(scalar(1) - eps0, alpha2/pow(alpha1, 3.0/2.0))
            )
        )
    );

    // Singular values of the velocity gradient,
    // i.e. square-roots of the eigenvalues of G, sigma1 >= sigma2 >= sigma3
    const scalar piBy3 = constant::mathematical::pi/3.0;

    const volScalarField sigma1
    (
        sqrt(max(I1/3.0 + 2.0*sqrt(alpha1)*cos(alpha3), eps2))
    );
    const volScalarField sigma2
    (
        sqrt(max(I1/3.0 - 2.0*sqrt(alpha1)*cos(piBy3 + alpha3), eps2))
    );
    const volScalarField sigma3
    (
        sqrt(max(I1/3.0 - 2.0*sqrt(alpha1)*cos(piBy3 - alpha3), eps2))
    );

    return sigma3*(sigma1 - sigma2)*(sigma2 - sigma3)/max(sqr(sigma1), eps2);
}


template<class BasicMomentumTransportModel>
void sigma<BasicMomentumTransportModel>::correctNut()
{
    this->nut_ = sqr(Csigma_*this->delta())*Dsigma(fvc::grad(this->U_));
    this->nut_.correctBoundaryConditions();
    fvConstraints::New(this->mesh_).constrain(this->nut_);
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

template<class BasicMomentumTransportModel>
sigma<BasicMomentumTransportModel>::sigma
(
    const alphaField& alpha,
    const rhoField& rho,
    const volVectorField& U,
    const surfaceScalarField& alphaRhoPhi,
    const surfaceScalarField& phi,
    const viscosity& viscosity,
    const word& type
)
:
    LESeddyViscosity<BasicMomentumTransportModel>
    (
        type,
        alpha,
        rho,
        U,
        alphaRhoPhi,
        phi,
        viscosity
    ),

    Ck_("Ck", this->typeDict(type), 0.094),
    Csigma_("Csigma", this->typeDict(type), 1.68)
{}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

template<class BasicMomentumTransportModel>
bool sigma<BasicMomentumTransportModel>::read()
{
    if (LESeddyViscosity<BasicMomentumTransportModel>::read())
    {
        Ck_.readIfPresent(this->typeDict());
        Csigma_.readIfPresent(this->typeDict());

        return true;
    }
    else
    {
        return false;
    }
}


template<class BasicMomentumTransportModel>
tmp<volScalarField> sigma<BasicMomentumTransportModel>::k() const
{
    return volScalarField::New
    (
        this->groupName("k"),
        (2.0*Ck_/this->Ce_)
       *sqr(this->delta())
       *magSqr(dev(symm(fvc::grad(this->U_))))
    );
}


template<class BasicMomentumTransportModel>
tmp<volScalarField> sigma<BasicMomentumTransportModel>::epsilon() const
{
    const volScalarField k(this->k());

    return volScalarField::New
    (
        this->groupName("epsilon"),
        this->Ce_*k*sqrt(k)/this->delta()
    );
}


template<class BasicMomentumTransportModel>
void sigma<BasicMomentumTransportModel>::correct()
{
    LESeddyViscosity<BasicMomentumTransportModel>::correct();
    correctNut();
}


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace LESModels
} // End namespace Foam

// ************************************************************************* //
