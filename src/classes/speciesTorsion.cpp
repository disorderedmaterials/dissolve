// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "classes/speciesTorsion.h"
#include "base/serialiserLibrary.h"
#include "classes/speciesAtom.h"
#include "math/mathFunc.h"
#include "nodes/structure/speciesBase.h"

SpeciesTorsion::SpeciesTorsion() : SpeciesIntra(nullptr, TorsionFunctions::Form::None) {}

SpeciesTorsion::SpeciesTorsion(SpeciesBaseNode *parent, SpeciesAtom *i, SpeciesAtom *j, SpeciesAtom *k, SpeciesAtom *l)
    : SpeciesIntra(parent, TorsionFunctions::Form::None), i_(i), j_(j), k_(k), l_(l)
{
}

SpeciesTorsion::~SpeciesTorsion() = default;

/*
 * Atom Information
 */

// Return first SpeciesAtom
SpeciesAtom *SpeciesTorsion::i() const { return i_; }

// Return second SpeciesAtom
SpeciesAtom *SpeciesTorsion::j() const { return j_; }

// Return third SpeciesAtom
SpeciesAtom *SpeciesTorsion::k() const { return k_; }

// Return fourth SpeciesAtom
SpeciesAtom *SpeciesTorsion::l() const { return l_; }

// Return vector of involved atoms
std::vector<const SpeciesAtom *> SpeciesTorsion::atoms() const { return {i_, j_, k_, l_}; }

// Return whether Atoms in Torsion match those specified
bool SpeciesTorsion::matches(const SpeciesAtom *i, const SpeciesAtom *j, const SpeciesAtom *k, const SpeciesAtom *l) const
{
    return (i_ == i && j_ == j && k_ == k && l_ == l) || (i_ == l && j_ == k && k_ == j && l_ == i);
}

/*
 * Interaction Parameters
 */

// Set 1-4 scaling factors
bool SpeciesTorsion::set14ScalingFactors(double elecScale, double srScale)
{
    if (commonTerm_)
        return Messenger::error("Refused to set 1-4 scaling factors since master parameters are referenced.\n");
    electrostatic14Scaling_ = elecScale;
    vdw14Scaling_ = srScale;
    return true;
}

// Set electrostatic 1-4 scaling factor for the interaction
bool SpeciesTorsion::setElectrostatic14Scaling(double scaling)
{
    if (commonTerm_)
        return Messenger::error("Refused to set electrostatic 1-4 scaling factor since master parameters are referenced.\n");
    electrostatic14Scaling_ = scaling;
    return true;
}

// Return electrostatic 1-4 scaling factor for the interaction
double SpeciesTorsion::electrostatic14Scaling() const { return electrostatic14Scaling_; }

// Set van der Waals 1-4 scaling factor for the interaction
bool SpeciesTorsion::setVanDerWaals14Scaling(double scaling)
{
    if (commonTerm_)
        return Messenger::error("Refused to set van der Waals 1-4 scaling factor since master parameters are referenced.\n");
    vdw14Scaling_ = scaling;
    return true;
}

// Return van der Waals 1-4 scaling factor for the interaction
double SpeciesTorsion::vanDerWaals14Scaling() const { return vdw14Scaling_; }

// Return energy for  specified angle phi (in radians) and functional form, given supplied parameters
double SpeciesTorsion::energy(double phi, TorsionFunctions::Form form, const std::vector<double> &params)
{
    if (form == TorsionFunctions::Form::None)
        return 0.0;
    else if (form == TorsionFunctions::Form::Cosine)
    {
        /*
         * U(phi) = k * (1 + s*cos(n*phi - eq))
         *
         * Parameters:
         * 0 : force constant k
         * 1 : Period 'n'
         * 2 : equilibrium angle (degrees)
         * 3 : Sign 's'
         */
        return params[0] * (1.0 + params[3] * cos(params[1] * phi - DissolveMath::toRadians(params[2])));
    }
    else if (form == TorsionFunctions::Form::Cos3)
    {
        /*
         * U(phi) = 0.5 * ( k1*(1+cos(phi)) + k2*(1-cos(2*phi)) + k3*(1+cos(3*phi)) )
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : force constant k3
         */
        return 0.5 * (params[0] * (1.0 + cos(phi)) + params[1] * (1.0 - cos(2.0 * phi)) + params[2] * (1.0 + cos(3.0 * phi)));
    }
    else if (form == TorsionFunctions::Form::Cos3C)
    {
        /*
         * U(phi) = k0 + 0.5 * ( k1*(1+cos(phi)) + k2*(1-cos(2*phi)) + k3*(1+cos(3*phi)) )
         *
         * Parameters:
         * 0 : force constant k0
         * 1 : force constant k1
         * 2 : force constant k2
         * 3 : force constant k3
         */
        return params[0] +
               0.5 * (params[1] * (1.0 + cos(phi)) + params[2] * (1.0 - cos(2.0 * phi)) + params[3] * (1.0 + cos(3.0 * phi)));
    }
    else if (form == TorsionFunctions::Form::Cos4)
    {
        /*
         * U(phi) = 0.5 * ( k1*(1+cos(phi)) + k2*(1-cos(2*phi)) + k3*(1+cos(3*phi)) + k4*(1-cos(4*phi)) )
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : force constant k3
         * 3 : force constant k4
         */
        return 0.5 * (params[0] * (1.0 + cos(phi)) + params[1] * (1.0 - cos(2.0 * phi)) + params[2] * (1.0 + cos(3.0 * phi)) +
                      params[3] * (1.0 - cos(4.0 * phi)));
    }
    else if (form == TorsionFunctions::Form::CosN)
    {
        /*
         *           1
         * U(phi) = SUM  k(n) * ( 1 + cos( n * phi ) )
         *           n
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : ...
         * n-1 : force constant kn
         */
        auto U = 0.0;
        for (auto n = 0; n < params.size(); ++n)
            U += params[n] * (1.0 + cos((n + 1) * phi));

        return U;
    }
    else if (form == TorsionFunctions::Form::CosNC)
    {
        /*
         *           0
         * U(phi) = SUM  k(n) * ( 1 + cos( n * phi ) )
         *           n
         *
         * Parameters:
         * 0 : force constant k0
         * 1 : force constant k1
         * 2 : ...
         * n : force constant kn
         */
        auto U = 0.0;
        for (auto n = 0; n < params.size(); ++n)
            U += params[n] * (1.0 + cos(n * phi));

        return U;
    }
    else if (form == TorsionFunctions::Form::UFFCosine)
    {
        /*
         * U(phi) = 0.5 * k * (1 - cos(n*eq) * cos(n*phi))
         *
         * Parameters:
         * 0 : Force constant, k
         * 1 : Periodicity, n
         * 2 : Equilibrium angle, eq (degrees)
         */
        return 0.5 * params[0] * (1.0 - cos(params[1] * DissolveMath::toRadians(params[2])) * cos(params[1] * phi));
    }
    else if (form == TorsionFunctions::Form::FourierN)
    {
        /*
         * U(phi) = k * (C0 + C1 cos(phi) + C2 cos(2*phi) ... Cn cos(n*phi))
         *
         * Parameters:
         * 0 : Force constant, k
         * 1...N : Coefficients C0 - CN
         */
        auto U = params[0] * params[1];
        for (auto n = 2; n < params.size(); ++n)
            U += params[0] * params[n] * cos((n - 1) * phi);

        return U;
    }

    Messenger::exception("Torsion functional form '{}' not accounted for, so can't calculate energy.\n",
                         TorsionFunctions::forms().keyword(form));
}

// Return energy for specified angle phi (in radians)
double SpeciesTorsion::energy(double phi) const
{
    return SpeciesTorsion::energy(phi, interactionForm(), interactionParameters());
}

// Return force multiplier for specified angle phi (in radians) and functional form, given supplied parameters
double SpeciesTorsion::force(double phi, TorsionFunctions::Form form, const std::vector<double> &params)
{
    /*
     * Force of any angle form is given via the chain rule:
     *
     *                 dU    dPhi
     *     F(phi) = - ---- --------
     *                dPhi cos(phi)
     *
     *               dU     1
     *            = ---- --------
     *              dPhi sin(phi)
     */

    // Calculate derivative w.r.t. change in torsion angle, avoiding step in 1/sin(phi)
    auto sinPhi = sin(phi);
    // TODO Avoid singularities (#542)
    double dphi_dcosphi = -1.0 / DissolveMath::sgn(std::max(1.0e-8, fabs(sinPhi)), sinPhi);

    if (form == TorsionFunctions::Form::None)
        return 0.0;
    else if (form == TorsionFunctions::Form::Cosine)
    {
        /*
         * dU/dphi = -k * n * s * sin(n*phi - eq)
         *
         * Parameters:
         * 0 : Force constant 'k'
         * 1 : Period 'n'
         * 2 : Equilibrium angle (degrees)
         * 3 : Sign 's'
         */

        return params[0] * params[1] * params[3] * sin(params[1] * phi - DissolveMath::toRadians(params[2])) * dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::Cos3)
    {
        /*
         * dU/dphi = 0.5 * ( -k1*sin(phi) + 2 * k2*sin(2*phi) - 3 * k3*(sin(3*phi)) )
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : force constant k3
         */
        return -0.5 * (-params[0] * sin(phi) + 2.0 * params[1] * sin(2.0 * phi) - 3.0 * params[2] * sin(3.0 * phi)) *
               dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::Cos3C)
    {
        /*
         * dU/dphi = 0.5 * ( -k1*sin(phi) + 2 * k2*sin(2*phi) - 3 * k3*(sin(3*phi)) + 4 * k4*(sin(4*phi)))
         *
         * Parameters:
         * 0 : force constant k0
         * 1 : force constant k1
         * 2 : force constant k2
         * 3 : force constant k3
         */
        return -0.5 * (-params[1] * sin(phi) + 2.0 * params[2] * sin(2.0 * phi) - 3.0 * params[3] * sin(3.0 * phi)) *
               dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::Cos4)
    {
        /*
         * dU/dphi = 0.5 * ( -k1*sin(phi) + 2 * k2*sin(2*phi) - 3 * k3*(sin(3*phi)) + 4 * k4*sin(4*phi) )
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : force constant k3
         * 3 : force constant k4
         */
        return -0.5 *
               (-params[0] * sin(phi) + 2.0 * params[1] * sin(2.0 * phi) - 3.0 * params[2] * sin(3.0 * phi) +
                4.0 * params[3] * sin(4.0 * phi)) *
               dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::CosN)
    {
        /*
         *            1
         * dU/dphi = SUM  -k(n) * n * sin( n * phi )
         *            n
         *
         * Parameters:
         * 0 : force constant k1
         * 1 : force constant k2
         * 2 : ...
         * n-1 : force constant kn
         */
        auto dU_dphi = 0.0;
        auto c = 1;
        for (double param : params)
        {
            dU_dphi -= param * (c * sin(c * phi));
            ++c;
        }
        return -dU_dphi * dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::CosNC)
    {
        /*
         *            0
         * dU/dphi = SUM  -k(n) * n * sin( n * phi )
         *            n
         *
         * Parameters:
         * 0 : force constant k0
         * 1 : force constant k1
         * 2 : ...
         * n : force constant kn
         */
        auto dU_dphi = 0.0;
        for (auto n = 1; n < params.size(); ++n)
            dU_dphi -= params[n] * (n * sin(n * phi));

        return -dU_dphi * dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::UFFCosine)
    {
        /*
         * dU/d(phi) = 0.5 * k * cos(n*eq) * n * sin(n*phi)
         *
         * Parameters:
         * 0 : Force constant, k
         * 1 : Periodicity, n
         * 2 : Equilibrium angle, eq (degrees)
         */

        return -0.5 * params[0] * params[1] * cos(params[1] * DissolveMath::toRadians(params[2])) * sin(params[1] * phi) *
               dphi_dcosphi;
    }
    else if (form == TorsionFunctions::Form::FourierN)
    {
        /*
         *            1
         * dU/dphi = SUM  -k * Cn * sin( n * phi )
         *            n
         *
         * Parameters:
         * 0 : Force constant, k
         * 1...N : Coefficients C0 - CN
         */
        auto dU_dphi = 0.0;
        for (auto n = 2; n < params.size(); ++n)
            dU_dphi -= params[0] * params[n] * (n - 1) * sin((n - 1) * phi);

        return -dU_dphi * dphi_dcosphi;
    }

    Messenger::exception("Torsion functional form '{}' not accounted for, so can't calculate force.\n",
                         TorsionFunctions::forms().keyword(form));
}

// Return force multiplier for specified angle phi (in radians)
double SpeciesTorsion::force(double phi) const { return force(phi, interactionForm(), interactionParameters()); }

/*
 * Serialisation
 */

// Express as a serialisable value
void SpeciesTorsion::serialise(std::string tag, SerialisedValue &target) const
{
    Serialiser::put(i_->index(), "i", target[tag]);
    Serialiser::put(j_->index(), "j", target[tag]);
    Serialiser::put(k_->index(), "k", target[tag]);
    Serialiser::put(l_->index(), "l", target[tag]);

    if (commonTerm_)
        Serialiser::put(commonTerm_->name(), "common", target[tag]);
    else
        Serialiser::put(interactionPotential_, "potential", target[tag]);

    Serialiser::put(electrostatic14Scaling_, "q14", target[tag]);
    Serialiser::put(vdw14Scaling_, "v14", target[tag]);
}

// Read values from a serialisable value
void SpeciesTorsion::deserialise(const SerialisedValue &source)
{
    i_ = &parent_->atom(Deserialiser::extracted<int>(source.at("i")));
    j_ = &parent_->atom(Deserialiser::extracted<int>(source.at("j")));
    k_ = &parent_->atom(Deserialiser::extracted<int>(source.at("k")));
    l_ = &parent_->atom(Deserialiser::extracted<int>(source.at("l")));

    // SpeciesIntra<SpeciesTorsion, TorsionFunctions>::deserialise(source,
    // [&](auto &form) { return parent_->getCommonTorsion(form); });
    if (source.contains("common"))
    {
        auto optCommon = parent_->getCommonTorsion(Deserialiser::extracted<std::string>(source.at("common")));
        if (optCommon)
            commonTerm_ = &optCommon->get();
    }
    else
        Deserialiser::maybe(interactionPotential_, {source, "potential"});

    Deserialiser::maybeOr(electrostatic14Scaling_, {source, "q14"}, 0.5);
    Deserialiser::maybeOr(vdw14Scaling_, {source, "v14"}, 0.5);
}

// Express as a serialisable value
void CommonTorsion::serialise(std::string tag, SerialisedValue &target) const
{
    Serialiser::put(name_, "name", target[tag]);

    Serialiser::put(interactionPotential_, "potential", target[tag]);
}

// Read values from a serialisable value
void CommonTorsion::deserialise(const SerialisedValue &source)
{
    Deserialiser::get(name_, {source, "name"});

    Deserialiser::maybe(interactionPotential_, {source, "potential"});
}