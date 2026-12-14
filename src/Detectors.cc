#include "Detectors.hh"

#include "G4Box.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4LogicalVolume.hh"
#include "G4Material.hh"
#include "G4OpticalSurface.hh"
#include "G4PVPlacement.hh"
#include "G4RotationMatrix.hh"
#include "G4Transform3D.hh"
#include "OpticalMaterials.hh"

//
// ReflectorFoil
//

ReflectorFoil::ReflectorFoil(
    const G4String& name,
    G4Material* foilMaterial,
    G4OpticalSurface* surface,
    G4double halfThickness)
    : fName(name),
      fMaterial(foilMaterial),
      fSurface(surface),
      fHalfThickness(halfThickness)
{

}

void ReflectorFoil::Place(
    G4LogicalVolume* mother,
    G4VPhysicalVolume* scintillatorPhysical,
    const G4Transform3D& transform,
    G4double halfX,
    G4double halfY,
    G4double halfZ,
    G4bool checkOverlaps)
{
    auto* reflectorXLogical = new G4LogicalVolume(
        new G4Box(fName + "ReflectorXSolid", fHalfThickness, halfY, halfZ),
        fMaterial,
        fName + "ReflectorXLogical"
    );

    auto* reflectorZLogical = new G4LogicalVolume(
        new G4Box(fName + "ReflectorZSolid", halfX, halfY, fHalfThickness),
        fMaterial,
        fName + "ReflectorZLogical"
    );

    const G4double offsetX = halfX + fHalfThickness;
    const G4double offsetZ = halfZ + fHalfThickness;

    auto place = [&](const G4String& side, G4LogicalVolume* logical, const G4ThreeVector& offset)
    {
        const G4String name = fName + "Reflector" + side;

        auto* reflectorPhysical = new G4PVPlacement(
            transform * G4Translate3D(offset),
            logical,
            name,
            mother,
            false,
            0,
            checkOverlaps
        );

        new G4LogicalBorderSurface(
            "ScintillatorTo" + name + "Surface",
            scintillatorPhysical,
            reflectorPhysical,
            fSurface
        );
    };

    place("XPlus", reflectorXLogical, G4ThreeVector(offsetX, 0.0, 0.0));
    place("XMinus", reflectorXLogical, G4ThreeVector(-offsetX, 0.0, 0.0));
    place("ZPlus", reflectorZLogical, G4ThreeVector(0.0, 0.0, offsetZ));
    place("ZMinus", reflectorZLogical, G4ThreeVector(0.0, 0.0, -offsetZ));
}

//
// ScintillatorDetector
//

ScintillatorDetector::ScintillatorDetector(const ScintillatorConfig& config)
    : fConfig(config)
{

}

void ScintillatorDetector::Build(
    G4LogicalVolume* mother,
    G4Material* collectorMaterial,
    G4OpticalSurface* detectorSurface,
    G4bool checkOverlaps)
{
    const auto& cfg = fConfig;

    auto* solid = new G4Box(
        cfg.name + "Solid",
        cfg.halfX,
        cfg.halfY,
        cfg.halfZ
    );

    fLogical = new G4LogicalVolume(
        solid,
        cfg.material,
        cfg.name + "Logical"
    );

    // Rotation around the y axis keeps the end faces on the y axis, so the SiPM
    // y positions and the global y based counting in SteppingAction stay valid
    G4RotationMatrix rotation;
    rotation.rotateY(cfg.rotationY);

    fPhysical = new G4PVPlacement(
        G4Transform3D(rotation, cfg.position),
        fLogical,
        cfg.name + "Physical",
        mother,
        false,
        cfg.copyNo,
        checkOverlaps
    );

    fTopCollectors.clear();
    fBottomCollectors.clear();

    if (cfg.withSiPMs)
    {
        // Material is basically irrelevant because the ideal optical surface
        // absorbs/detects the photon before it propagates inside the collector
        auto* collectorSolid = new G4Box(
            cfg.name + "PhotonCollectorSolid",
            0.5 * cfg.sipmActiveX,
            cfg.sipmHalfThickness,
            0.5 * cfg.sipmActiveZ
        );

        auto* collectorLogical = new G4LogicalVolume(
            collectorSolid,
            collectorMaterial,
            cfg.name + "PhotonCollectorLogical"
        );

        // SiPMs evenly spread over the full end-face width
        const G4double sipmPitch = 2 * cfg.halfX / cfg.sipmsPerFace;

        // side = +1: top end face, side = -1: bottom end face
        for (const G4int side : {1, -1})
        {
            const G4String sideName = (side > 0) ? "Top" : "Bottom";
            auto& collectors = (side > 0) ? fTopCollectors : fBottomCollectors;

            for (G4int i = 0; i < cfg.sipmsPerFace; ++i)
            {
                const G4ThreeVector sipmPosition = cfg.position + rotation * G4ThreeVector(
                    (i - 0.5 * (cfg.sipmsPerFace - 1)) * sipmPitch,
                    side * (cfg.halfY + cfg.sipmHalfThickness),
                    0.0
                );

                const G4String sipmName = cfg.name + sideName + "SiPM" + std::to_string(i);

                auto* sipmPhysical = new G4PVPlacement(
                    G4Transform3D(rotation, sipmPosition),
                    collectorLogical,
                    sipmName,
                    mother,
                    false,
                    i,
                    checkOverlaps
                );

                new G4LogicalBorderSurface(
                    "ScintillatorTo" + sipmName + "Surface",
                    fPhysical,
                    sipmPhysical,
                    detectorSurface
                );

                collectors.push_back(sipmPhysical);
            }
        }
    }

    // Reflection
    // Reflective foil on the four long side faces (+-x, +-z)
    // ReflectorFoil foil(
    //     cfg.name,
    //     collectorMaterial,
    //     OpticalMaterials::CreateReflectorSurface(),
    //     cfg.sipmHalfThickness
    // );
    // foil.Place(mother, fPhysical, G4Transform3D(rotation, cfg.position), cfg.halfX, cfg.halfY, cfg.halfZ, checkOverlaps);
}
