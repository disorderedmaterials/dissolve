// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Team Dissolve and contributors

#include "kernels/geometry.h"
#include "classes/box.h"
#include "classes/configurationAtom.h"
#include "classes/molecule.h"
#include "math/mathFunc.h"
#include "nodes/structure/configuration.h"
#include "nodes/structure/speciesBase.h"
#include "templates/algorithms.h"

GeometryKernel::GeometryKernel(const Box &box, const PotentialMap &potentialMap) : KernelBase(box, potentialMap) {}

/*
 * Bond Terms
 */

// Return SpeciesBond energy at Atoms specified
double GeometryKernel::bondEnergy(const SpeciesBond &b, const Vector3 &ri, const Vector3 &rj) const
{
    return b.energy(box_.minimumDistance(ri, rj));
}

// Calculate SpeciesBond forces
void GeometryKernel::bondForces(const SpeciesBond &bond, const ConfigurationAtom &i, int indexI, const ConfigurationAtom &j,
                                int indexJ, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(i.r(), j.r());

    // Get distance and normalise vector ready for force calculation
    auto distance = vecji.magAndNormalise();

    // Determine final forces
    vecji *= bond.force(distance);

    // Calculate forces
    f[indexI] -= vecji;
    f[indexJ] += vecji;
}

// Calculate SpeciesBond forces
void GeometryKernel::bondForces(const SpeciesBond &bond, const Vector3 &ri, const Vector3 &rj, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(ri, rj);

    // Get distance and normalise vector ready for force calculation
    const auto distance = vecji.magAndNormalise();

    // Determine final forces
    vecji *= bond.force(distance);

    // Calculate forces
    f[bond.i()->index()] -= vecji;
    f[bond.j()->index()] += vecji;
}

/*
 * Angle Terms
 */

// Return SpeciesAngle energy at Atoms specified
double GeometryKernel::angleEnergy(const SpeciesAngle &a, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk) const
{
    return a.energy(box_.angleInRadians(ri, rj, rk));
}

// Calculate angle force parameters from supplied vectors, storing results in supplied variables
GeometryKernel::AngleParameters GeometryKernel::calculateAngleForceParameters(Vector3 vecji, Vector3 vecjk)
{
    // Calculate angle
    AngleParameters angleParameters;
    const auto magji = vecji.magAndNormalise();
    const auto magjk = vecjk.magAndNormalise();
    auto dp = vecji.dp(vecjk);
    angleParameters.theta = vecji.angleInRadians(vecjk);

    // Determine force vectors for atoms
    angleParameters.dfi_dtheta = (vecjk - vecji * dp) / magji;
    angleParameters.dfk_dtheta = (vecji - vecjk * dp) / magjk;

    return angleParameters;
}

// Calculate SpeciesAngle forces
void GeometryKernel::angleForces(const SpeciesAngle &angle, const ConfigurationAtom &i, int indexI, const ConfigurationAtom &j,
                                 int indexJ, const ConfigurationAtom &k, int indexK, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(j.r(), i.r());
    auto vecjk = box_.minimumVector(j.r(), k.r());

    auto angleParameters = calculateAngleForceParameters(vecji, vecjk);
    const auto force = angle.force(angleParameters.theta);
    angleParameters.dfi_dtheta *= force;
    angleParameters.dfk_dtheta *= force;

    // Store forces
    f[indexI] += angleParameters.dfi_dtheta;
    f[indexJ] -= angleParameters.dfi_dtheta + angleParameters.dfk_dtheta;
    f[indexK] += angleParameters.dfk_dtheta;
}

// Calculate SpeciesAngle forces
void GeometryKernel::angleForces(const SpeciesAngle &angle, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk,
                                 std::vector<Vector3> &f) const
{
    auto angleParameters = calculateAngleForceParameters(ri - rj, rk - rj);
    const auto force = angle.force(angleParameters.theta);
    angleParameters.dfi_dtheta *= force;
    angleParameters.dfk_dtheta *= force;

    // Store forces
    f[angle.i()->index()] += angleParameters.dfi_dtheta;
    f[angle.j()->index()] -= angleParameters.dfi_dtheta + angleParameters.dfk_dtheta;
    f[angle.k()->index()] += angleParameters.dfk_dtheta;
}

/*
 * Torsion Terms
 */

// Add torsion forces for atom 'i' in 'i-j-k-l' into the specified vector index and input vector
void GeometryKernel::addTorsionForceI(double du_dphi, int index, GeometryKernel::TorsionParameters &torsionParameters,
                                      std::vector<Vector3> &f) const
{
    auto &dcos_dxpj = torsionParameters.dcos_dxpj;

    f[index].add(du_dphi * torsionParameters.dcos_dxpj.dp(torsionParameters.dxpj_dij.columnAsVec3(0)),
                 du_dphi * torsionParameters.dcos_dxpj.dp(torsionParameters.dxpj_dij.columnAsVec3(1)),
                 du_dphi * dcos_dxpj.dp(torsionParameters.dxpj_dij.columnAsVec3(2)));
}

// Add torsion forces for atom 'j' in 'i-j-k-l' into the specified vector index and input vector
void GeometryKernel::addTorsionForceJ(double du_dphi, int index, GeometryKernel::TorsionParameters &torsionParameters,
                                      std::vector<Vector3> &f) const
{
    f[index].add(du_dphi * (torsionParameters.dcos_dxpj.dp(-torsionParameters.dxpj_dij.columnAsVec3(0) -
                                                           torsionParameters.dxpj_dkj.columnAsVec3(0)) -
                            torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(0))),
                 du_dphi * (torsionParameters.dcos_dxpj.dp(-torsionParameters.dxpj_dij.columnAsVec3(1) -
                                                           torsionParameters.dxpj_dkj.columnAsVec3(1)) -
                            torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(1))),
                 du_dphi * (torsionParameters.dcos_dxpj.dp(-torsionParameters.dxpj_dij.columnAsVec3(2) -
                                                           torsionParameters.dxpj_dkj.columnAsVec3(2)) -
                            torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(2))));
}

// Add torsion forces for atom 'k' in 'i-j-k-l' into the specified vector index and input vector
void GeometryKernel::addTorsionForceK(double du_dphi, int index, GeometryKernel::TorsionParameters &torsionParameters,
                                      std::vector<Vector3> &f) const
{
    f[index].add(du_dphi * (torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(0) -
                                                           torsionParameters.dxpk_dlk.columnAsVec3(0)) +
                            torsionParameters.dcos_dxpj.dp(torsionParameters.dxpj_dkj.columnAsVec3(0))),
                 du_dphi * (torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(1) -
                                                           torsionParameters.dxpk_dlk.columnAsVec3(1)) +
                            torsionParameters.dcos_dxpj.dp(torsionParameters.dxpj_dkj.columnAsVec3(1))),
                 du_dphi * (torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dkj.columnAsVec3(2) -
                                                           torsionParameters.dxpk_dlk.columnAsVec3(2)) +
                            torsionParameters.dcos_dxpj.dp(torsionParameters.dxpj_dkj.columnAsVec3(2))));
}

// Add torsion forces for atom 'l' in 'i-j-k-l' into the specified vector index and input vector
void GeometryKernel::addTorsionForceL(double du_dphi, int index, GeometryKernel::TorsionParameters &torsionParameters,
                                      std::vector<Vector3> &f) const
{
    f[index].add(du_dphi * torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dlk.columnAsVec3(0)),
                 du_dphi * torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dlk.columnAsVec3(1)),
                 du_dphi * torsionParameters.dcos_dxpk.dp(torsionParameters.dxpk_dlk.columnAsVec3(2)));
}

// Return SpeciesTorsion energy at Atoms specified
double GeometryKernel::torsionEnergy(const SpeciesTorsion &t, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk,
                                     const Vector3 &rl) const
{
    return t.energy(box_.torsionInRadians(ri, rj, rk, rl));
}

// Calculate torsion force parameters from supplied vectors, storing results in supplied variables
GeometryKernel::TorsionParameters GeometryKernel::calculateTorsionForceParameters(const Vector3 &vecji, const Vector3 &vecjk,
                                                                                  const Vector3 &veckl)
{
    // Calculate cross products and torsion angle formed (in radians)
    auto xpj = vecji * vecjk;
    auto xpk = veckl * vecjk;
    const auto magxpj = xpj.magAndNormalise();
    const auto magxpk = xpk.magAndNormalise();
    auto dp = xpj.dp(xpk);

    /*
     * Construct derivatives of perpendicular axis (cross product) w.r.t. component vectors.
     * E.g.
     *	d (rij x rkj)
     *	------------- = rij[cp(n+2)] * U[cp(n+1)] - rij[cp(n+1)] * U[cp(n+2)]
     *	d rkj[n]
     *
     * where cp is a cyclic permutation spanning {0,1,2} == {x,y,z}, and U[n] is a unit vector in the n direction.
     * So,
     *	d (rij x rkj)
     *	------------- = rij[2] * U[1] - rij[1] * U[2]
     *	d rkj[0]
     *			= rij[z] * (0,1,0) - rij[y] * (0,0,1)
     *
     *			= (0,rij[z],0) - (0,0,rij[y])
     *
     *			= (0,rij[z],-rij[y])
     */

    TorsionParameters torsionParameters;
    torsionParameters.phi = atan2(vecjk.dp(xpj * xpk) / vecjk.magnitude(), dp);
    torsionParameters.dxpj_dij.makeCrossProductMatrix(vecjk);
    torsionParameters.dxpj_dkj.makeCrossProductMatrix(-vecji);
    torsionParameters.dxpk_dkj.makeCrossProductMatrix(-veckl);
    torsionParameters.dxpk_dlk.makeCrossProductMatrix(vecjk);
    torsionParameters.dcos_dxpj = (xpk - xpj * dp) / magxpj;
    torsionParameters.dcos_dxpk = (xpj - xpk * dp) / magxpk;

    return torsionParameters;
}

// Calculate SpeciesTorsion forces
void GeometryKernel::torsionForces(const SpeciesTorsion &torsion, const ConfigurationAtom &i, int indexI,
                                   const ConfigurationAtom &j, int indexJ, const ConfigurationAtom &k, int indexK,
                                   const ConfigurationAtom &l, int indexL, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(i.r(), j.r());
    auto vecjk = box_.minimumVector(k.r(), j.r());
    auto veckl = box_.minimumVector(l.r(), k.r());

    auto torsionParameters = calculateTorsionForceParameters(vecji, vecjk, veckl);

    const auto du_dphi = torsion.force(torsionParameters.phi);

    // Sum forces on atoms
    addTorsionForceI(du_dphi, indexI, torsionParameters, f);
    addTorsionForceJ(du_dphi, indexJ, torsionParameters, f);
    addTorsionForceK(du_dphi, indexK, torsionParameters, f);
    addTorsionForceL(du_dphi, indexL, torsionParameters, f);
}

// Calculate SpeciesTorsion forces
void GeometryKernel::torsionForces(const SpeciesTorsion &torsion, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk,
                                   const Vector3 &rl, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(ri, rj);
    auto vecjk = box_.minimumVector(rk, rj);
    auto veckl = box_.minimumVector(rl, rk);

    auto torsionParameters = calculateTorsionForceParameters(vecji, vecjk, veckl);
    const auto du_dphi = torsion.force(torsionParameters.phi);

    // Sum forces on atoms
    addTorsionForceI(du_dphi, torsion.i()->index(), torsionParameters, f);
    addTorsionForceJ(du_dphi, torsion.j()->index(), torsionParameters, f);
    addTorsionForceK(du_dphi, torsion.k()->index(), torsionParameters, f);
    addTorsionForceL(du_dphi, torsion.l()->index(), torsionParameters, f);
}

/*
 * Improper Terms
 */

// Return SpeciesImproper energy at Atoms specified
double GeometryKernel::improperEnergy(const SpeciesImproper &imp, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk,
                                      const Vector3 &rl) const
{
    return imp.energy(box_.torsionInRadians(ri, rj, rk, rl));
}

// Calculate SpeciesImproper forces
void GeometryKernel::improperForces(const SpeciesImproper &improper, const ConfigurationAtom &i, int indexI,
                                    const ConfigurationAtom &j, int indexJ, const ConfigurationAtom &k, int indexK,
                                    const ConfigurationAtom &l, int indexL, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(i.r(), j.r());
    auto vecjk = box_.minimumVector(k.r(), j.r());
    auto veckl = box_.minimumVector(l.r(), k.r());

    auto torsionParameters = calculateTorsionForceParameters(vecji, vecjk, veckl);
    const auto du_dphi = improper.force(torsionParameters.phi);

    // Sum forces on atoms
    addTorsionForceI(du_dphi, indexI, torsionParameters, f);
    addTorsionForceJ(du_dphi, indexJ, torsionParameters, f);
    addTorsionForceK(du_dphi, indexK, torsionParameters, f);
    addTorsionForceL(du_dphi, indexL, torsionParameters, f);
}

// Calculate SpeciesImproper forces
void GeometryKernel::improperForces(const SpeciesImproper &imp, const Vector3 &ri, const Vector3 &rj, const Vector3 &rk,
                                    const Vector3 &rl, std::vector<Vector3> &f) const
{
    auto vecji = box_.minimumVector(ri, rj);
    auto vecjk = box_.minimumVector(rk, rj);
    auto veckl = box_.minimumVector(rl, rk);

    auto torsionParameters = calculateTorsionForceParameters(vecji, vecjk, veckl);
    const auto du_dphi = imp.force(torsionParameters.phi);

    // Sum forces on atoms
    addTorsionForceI(du_dphi, imp.i()->index(), torsionParameters, f);
    addTorsionForceJ(du_dphi, imp.j()->index(), torsionParameters, f);
    addTorsionForceK(du_dphi, imp.k()->index(), torsionParameters, f);
    addTorsionForceL(du_dphi, imp.l()->index(), torsionParameters, f);
}

/*
 * Total Energy
 */

// Return total geometry energy of Configuration
Kernel::GeometryEnergyValue GeometryKernel::totalGeometryEnergy(const ConfigurationNode *cfg) const
{
    const auto &molecules = cfg->molecules();

    auto unaryOp = [&](const auto &mol) -> Kernel::GeometryEnergyValue
    {
        Kernel::GeometryEnergyValue localEnergies;

        // Loop over bonds
        localEnergies.bondEnergy = std::accumulate(
            mol->species()->bonds().begin(), mol->species()->bonds().end(), 0.0, [&](auto const acc, const auto &t)
            { return acc + bondEnergy(t, mol->atom(t.i()->index())->r(), mol->atom(t.j()->index())->r()); });

        // Loop over angles
        localEnergies.angleEnergy =
            std::accumulate(mol->species()->angles().begin(), mol->species()->angles().end(), 0.0,
                            [&](auto const acc, const auto &t)
                            {
                                return acc + angleEnergy(t, mol->atom(t.i()->index())->r(), mol->atom(t.j()->index())->r(),
                                                         mol->atom(t.k()->index())->r());
                            });

        // Loop over torsions
        localEnergies.torsionEnergy =
            std::accumulate(mol->species()->torsions().begin(), mol->species()->torsions().end(), 0.0,
                            [&](auto const acc, const auto &t)
                            {
                                return acc + torsionEnergy(t, mol->atom(t.i()->index())->r(), mol->atom(t.j()->index())->r(),
                                                           mol->atom(t.k()->index())->r(), mol->atom(t.l()->index())->r());
                            });

        // Loop over impropers
        localEnergies.improperEnergy = std::accumulate(
            mol->species()->impropers().begin(), mol->species()->impropers().end(), 0.0,
            [&](auto const acc, const auto &imp)
            {
                return acc + improperEnergy(imp, mol->atom(imp.i()->index())->r(), mol->atom(imp.j()->index())->r(),
                                            mol->atom(imp.k()->index())->r(), mol->atom(imp.l()->index())->r());
            });

        return localEnergies;
    };

    auto energies =
        dissolve::transform_reduce(ParallelPolicies::par, molecules.begin(), molecules.end(), Kernel::GeometryEnergyValue(),
                                   std::plus<Kernel::GeometryEnergyValue>(), unaryOp);

    return energies;
}

// Return geometry energy for the specified molecule
Kernel::GeometryEnergyValue GeometryKernel::geometryEnergy(const ConfigurationAtom &i) const
{
    // Get the SpeciesAtom and Molecule
    const auto *spAtom = i.speciesAtom();
    assert(spAtom);
    const auto &mol = *i.molecule();

    Kernel::GeometryEnergyValue energy;

    // Add energy from SpeciesAngle terms
    energy.bondEnergy = std::accumulate(
        spAtom->bonds().begin(), spAtom->bonds().end(), 0.0, [this, &mol](const auto acc, const auto *bond)
        { return acc + bondEnergy(*bond, mol.atom(bond->i()->index())->r(), mol.atom(bond->j()->index())->r()); });

    // Add energy from SpeciesAngle terms
    energy.angleEnergy =
        std::accumulate(spAtom->angles().begin(), spAtom->angles().end(), 0.0,
                        [this, &mol](const auto acc, const auto *angle)
                        {
                            return acc + angleEnergy(*angle, mol.atom(angle->i()->index())->r(),
                                                     mol.atom(angle->j()->index())->r(), mol.atom(angle->k()->index())->r());
                        });

    // Add energy from SpeciesTorsion terms
    energy.torsionEnergy = std::accumulate(
        spAtom->torsions().begin(), spAtom->torsions().end(), 0.0,
        [this, &mol](const auto acc, const auto *torsion)
        {
            return acc + torsionEnergy(*torsion, mol.atom(torsion->i()->index())->r(), mol.atom(torsion->j()->index())->r(),
                                       mol.atom(torsion->k()->index())->r(), mol.atom(torsion->l()->index())->r());
        });

    // Add energy from SpeciesImproper terms
    energy.improperEnergy = std::accumulate(
        spAtom->impropers().begin(), spAtom->impropers().end(), 0.0,
        [this, &mol](const auto acc, const auto *improper)
        {
            return acc + improperEnergy(*improper, mol.atom(improper->i()->index())->r(), mol.atom(improper->j()->index())->r(),
                                        mol.atom(improper->k()->index())->r(), mol.atom(improper->l()->index())->r());
        });

    return energy;
}

// Return geometry energy for the specified molecule
Kernel::GeometryEnergyValue GeometryKernel::geometryEnergy(const Molecule &mol) const
{
    Kernel::GeometryEnergyValue energy;

    // Loop over Bonds
    energy.bondEnergy = dissolve::transform_reduce(
        ParallelPolicies::par, mol.species()->bonds().begin(), mol.species()->bonds().end(), 0.0, std::plus<double>(),
        [&mol, this](const auto &bond)
        { return bondEnergy(bond, mol.atom(bond.i()->index())->r(), mol.atom(bond.j()->index())->r()); });

    // Loop over Angles
    energy.angleEnergy = dissolve::transform_reduce(
        ParallelPolicies::seq, mol.species()->angles().begin(), mol.species()->angles().end(), 0.0, std::plus<double>(),
        [&mol, this](const auto &angle) -> double
        {
            return angleEnergy(angle, mol.atom(angle.i()->index())->r(), mol.atom(angle.j()->index())->r(),
                               mol.atom(angle.k()->index())->r());
        });

    // Loop over Torsions
    energy.torsionEnergy = dissolve::transform_reduce(
        ParallelPolicies::par, mol.species()->torsions().begin(), mol.species()->torsions().end(), 0.0, std::plus<double>(),
        [&mol, this](const auto &torsion) -> double
        {
            return torsionEnergy(torsion, mol.atom(torsion.i()->index())->r(), mol.atom(torsion.j()->index())->r(),
                                 mol.atom(torsion.k()->index())->r(), mol.atom(torsion.l()->index())->r());
        });

    // Loop over Impropers
    energy.improperEnergy = dissolve::transform_reduce(
        ParallelPolicies::par, mol.species()->impropers().begin(), mol.species()->impropers().end(), 0.0, std::plus<double>(),
        [&mol, this](const auto &improper) -> double
        {
            return improperEnergy(improper, mol.atom(improper.i()->index())->r(), mol.atom(improper.j()->index())->r(),
                                  mol.atom(improper.k()->index())->r(), mol.atom(improper.l()->index())->r());
        });

    return energy;
}

// Calculate total forces within the specified molecule arising from geometry terms
void GeometryKernel::totalGeometryForces(const Molecule &mol, std::vector<Vector3> &f) const
{
    const auto offset = mol.globalAtomOffset();

    // Loop over bonds
    for (const auto &bond : mol.species()->bonds())
        bondForces(bond, *mol.atom(bond.i()->index()), offset + bond.i()->index(), *mol.atom(bond.j()->index()),
                   offset + bond.j()->index(), f);

    // Loop over angles
    for (const auto &angle : mol.species()->angles())
        angleForces(angle, *mol.atom(angle.i()->index()), offset + angle.i()->index(), *mol.atom(angle.j()->index()),
                    offset + angle.j()->index(), *mol.atom(angle.k()->index()), offset + angle.k()->index(), f);

    // Loop over torsions
    for (const auto &torsion : mol.species()->torsions())
        torsionForces(torsion, *mol.atom(torsion.i()->index()), offset + torsion.i()->index(), *mol.atom(torsion.j()->index()),
                      offset + torsion.j()->index(), *mol.atom(torsion.k()->index()), offset + torsion.k()->index(),
                      *mol.atom(torsion.l()->index()), offset + torsion.l()->index(), f);

    // Loop over impropers
    for (const auto &imp : mol.species()->impropers())
        improperForces(imp, *mol.atom(imp.i()->index()), offset + imp.i()->index(), *mol.atom(imp.j()->index()),
                       offset + imp.j()->index(), *mol.atom(imp.k()->index()), offset + imp.k()->index(),
                       *mol.atom(imp.l()->index()), offset + imp.l()->index(), f);
}
