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

Class
    Foam::LESModels::sigma

Authors
    Stanislau Stasheuski, Aalto University, 2026.

Description
    The sigma SGS model.

    The eddy-viscosity is constructed from the three singular values
    \f$\sigma_1 \geq \sigma_2 \geq \sigma_3\f$ of the resolved velocity
    gradient tensor:
    \f[
        \nu_t = (C_\sigma \Delta)^2
        \frac{\sigma_3 (\sigma_1 - \sigma_2)(\sigma_2 - \sigma_3)}
             {\sigma_1^2}
    \f]
    which vanishes in two-dimensional and axisymmetric flows and near
    solid boundaries with the correct cubic rate.

    Reference:
    \verbatim
        Nicoud, F., Toda, H. B., Cabrit, O., Bose, S., & Lee, J. (2011).
        Using singular values to build a subgrid-scale
        model for large eddy simulations.
        Physics of Fluids, 23(8), 085106.
    \endverbatim

    The default model coefficients are
    \verbatim
        sigma
        {
            Ck                  0.094;
            Ce                  1.048;
            Csigma              1.68;
        }
    \endverbatim

Note
    The default value of the Csigma coefficient is slightly higher than the
    value suggested in the reference publication, following calibration
    against decaying isotropic turbulence.

See also
    Foam::LESModels::WALE

SourceFiles
    sigma.C

\*---------------------------------------------------------------------------*/

#ifndef sigma_H
#define sigma_H

#include "LESModel.H"
#include "LESeddyViscosity.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace LESModels
{

/*---------------------------------------------------------------------------*\
                            Class sigma Declaration
\*---------------------------------------------------------------------------*/

template<class BasicMomentumTransportModel>
class sigma
:
    public LESeddyViscosity<BasicMomentumTransportModel>
{
protected:

    // Protected data

        dimensionedScalar Ck_;
        dimensionedScalar Csigma_;


    // Protected Member Functions

        //- Return the sigma differential operator
        //  calculated from the given velocity gradient
        tmp<volScalarField> Dsigma(const volTensorField& gradU) const;

        //- Update the SGS eddy-viscosity
        virtual void correctNut();


public:

    typedef typename BasicMomentumTransportModel::alphaField alphaField;
    typedef typename BasicMomentumTransportModel::rhoField rhoField;


    //- Runtime type information
    TypeName("sigma");


    // Constructors

        //- Construct from components
        sigma
        (
            const alphaField& alpha,
            const rhoField& rho,
            const volVectorField& U,
            const surfaceScalarField& alphaRhoPhi,
            const surfaceScalarField& phi,
            const viscosity& viscosity,
            const word& type = typeName
        );

        //- Disallow default bitwise copy construction
        sigma(const sigma&) = delete;


    //- Destructor
    virtual ~sigma()
    {}


    // Member Functions

        //- Read model coefficients if they have changed
        virtual bool read();

        //- Return SGS kinetic energy
        virtual tmp<volScalarField> k() const;

        //- Return sub-grid disipation rate
        virtual tmp<volScalarField> epsilon() const;

        //- Correct Eddy-Viscosity and related properties
        virtual void correct();


    // Member Operators

        //- Disallow default bitwise assignment
        void operator=(const sigma&) = delete;
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace LESModels
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#ifdef NoRepository
    #include "sigma.C"
#endif

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
