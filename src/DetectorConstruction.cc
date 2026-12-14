#include "DetectorConstruction.hh"
#include "OpticalMaterials.hh"
#include "ScintillatorSD.hh"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Material.hh"
#include "G4SDManager.hh"
#include "G4PhysicalConstants.hh"
#include "G4OpticalSurface.hh"
#include "G4LogicalBorderSurface.hh"
#include "G4RotationMatrix.hh"

DetectorConstruction::DetectorConstruction(
    G4double scintLengthY,
    const G4String& scintLengthUnit,
    const G4String& scintMaterial)
    : fScintLengthY(scintLengthY),
      fScintLengthUnit(scintLengthUnit),
      fScintMaterialName(scintMaterial)
{

}

DetectorConstruction::~DetectorConstruction()
{

}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    // Option to switch on/off checking of volumes overlaps´
    G4bool checkOverlaps = true;

    // Create all scintillators before the first physics table build; G4Cerenkov
    // only builds its table once and would miss materials created in later runs.
    for (const auto& name : OpticalMaterials::kScintillatorNames)
    {
        OpticalMaterials::CreateScintillator(name);
    }

    //
    // World
    //

    auto* world_material = OpticalMaterials::CreateAir();

    // World size
    G4double world_size_x = kWorldHalfSize;
    G4double world_size_y = kWorldHalfSize;
    G4double world_size_z = kWorldHalfSize;

    // Solid World
    auto solidWorld = new G4Box(
        "World",
        world_size_x,
        world_size_y,
        world_size_z
    );

    // Logical World - Material of the World + Physical Properties
    auto logicWorld = new G4LogicalVolume(
        solidWorld,
        world_material,
        "World"
    );

    // Physical World - Set the position of the locgical World
    auto physWorld = new G4PVPlacement(
        nullptr,
        G4ThreeVector(),
        logicWorld,
        "World",
        nullptr,
        false,
        0, 
        checkOverlaps
    );

    //
    // Detector: Test Scintillator
    //

    auto* test_scintillator_material = OpticalMaterials::CreateScintillator(fScintMaterialName);
    // auto* scintillator_material = OpticalMaterials::Saphir_Glass();

    auto rotMatrix = new G4RotationMatrix();
    rotMatrix->rotateZ(90 * deg);
        
    // Scintillator size
    G4double test_scint_size_x = 7 * mm; // length
    G4double test_scint_size_y = 0.5 * fScintLengthY; // G4Box takes half-lengths
    G4double test_scint_size_z = 2 * mm; // thickness

    // Scintillator Solid Box
    auto test_scintillatorSolid = new G4Box(
        "scintillatorSolid",
        test_scint_size_x,
        test_scint_size_y,
        test_scint_size_z
    );

    // Scintialltor Logical Volume
    auto* test_scintillatorLogical =  new G4LogicalVolume(
        test_scintillatorSolid,
        test_scintillator_material,
        "test_scintillatorLogical"
    );

    // Scintillator Placement
    G4double test_scint_place_x0 = 3.5 * mm; 
    G4double test_scint_place_y0 = 0.0 * mm;
    G4double test_scint_place_z0 = -6.0 * mm;

    // Scintillator Physical & Placement
    auto test_scintillatorPhysical = new G4PVPlacement(
        nullptr,
        G4ThreeVector(
            test_scint_place_x0,
            test_scint_place_y0,
            test_scint_place_z0
        ),
        test_scintillatorLogical,
        "TestScintillatorPhysical",
        logicWorld,
        false,
        0, 
        checkOverlaps
    );


    //
    // Detector: Scintillator
    //

    auto* scintillator_material = OpticalMaterials::CreateScintillator(fScintMaterialName);
    // auto* scintillator_material = OpticalMaterials::Saphir_Glass();

    // Scintillator size
    G4double scint_size_x = 7 * mm; // length
    G4double scint_size_y = 0.5 * fScintLengthY; // G4Box takes half-lengths
    G4double scint_size_z = 2 * mm; // thickness

    // Scintillator Solid Box
    auto scintillatorSolid = new G4Box(
        "scintillatorSolid",
        scint_size_x,
        scint_size_y,
        scint_size_z
    );

    // Scintialltor Logical Volume
    fScintillatorLogical =  new G4LogicalVolume(
        scintillatorSolid,
        scintillator_material,
        "fScintillatorLogical"
    );

    // Scintillator Placement
    G4double scint_place_x0 = 0.0; 
    G4double scint_place_y0 = 0.0;
    G4double scint_place_z0 = 0.0;

    // Scintillator Physical & Placement
    auto scintillatorPhysical = new G4PVPlacement(
        nullptr,
        G4ThreeVector(
            scint_place_x0,
            scint_place_y0,
            scint_place_z0
        ),
        fScintillatorLogical,
        "ScintillatorPhysical",
        logicWorld,
        false,
        0, 
        checkOverlaps
    );

    // Scintialltor Detector as ScoringVolume
    fScoringVolume = fScintillatorLogical;

    // Ideal photon collection surfaces
    const G4double collectorHalfThickness = kCollectorHalfThickness;

    // Active area of one SiPM
    const G4double activeArea_size_x = 3.72 * mm;
    const G4double activeArea_size_z = 3.62 * mm;

    // Three SiPMs per end face, evenly spread over the full end-face width
    const G4int sipmsPerFace = 3;
    const G4double sipmPitch = 2 * scint_size_x / sipmsPerFace;

    // Material is basically irrelevant because the ideal optical surface
    // absorbs/detects the photon before it propagates inside the collector
    auto* collectorSolid = new G4Box(
        "PhotonCollectorSolid",
        0.5 * activeArea_size_x,
        collectorHalfThickness,
        0.5 * activeArea_size_z
    );

    auto* collectorLogical = new G4LogicalVolume(
        collectorSolid,
        world_material,
        "PhotonCollectorLogical"
    );

    // PDE data for the AFBR-S4N44P014M NUV-MT Silicon Photomultiplier
    auto* idealDetectorSurface =
        OpticalMaterials::CreateIdealPhotonDetectorSurface(
            G4String(PDE_DATA_DIR) + "/PDE_afbr-s4n44p01M_extracted.txt"
        );

    fTopCollectors.clear();
    fBottomCollectors.clear();

    // side = +1: top end face, side = -1: bottom end face
    for (const G4int side : {1, -1})
    {
        const G4String sideName = (side > 0) ? "Top" : "Bottom";
        auto& collectors = (side > 0) ? fTopCollectors : fBottomCollectors;

        for (G4int i = 0; i < sipmsPerFace; ++i)
        {
            const G4double sipm_place_x0 = scint_place_x0 + (i - 0.5 * (sipmsPerFace - 1)) * sipmPitch;
            const G4double sipm_place_y0 = scint_place_y0 + side * (scint_size_y + collectorHalfThickness);
            const G4double sipm_place_z0 = scint_place_z0;

            const G4String sipmName = sideName + "SiPM" + std::to_string(i);

            auto* sipmPhysical = new G4PVPlacement(
                nullptr,
                G4ThreeVector(
                    sipm_place_x0,
                    sipm_place_y0,
                    sipm_place_z0
                ),
                collectorLogical,
                sipmName,
                logicWorld,
                false,
                i,
                checkOverlaps
            );

            new G4LogicalBorderSurface(
                "ScintillatorTo" + sipmName + "Surface",
                scintillatorPhysical,
                sipmPhysical,
                idealDetectorSurface
            );

            collectors.push_back(sipmPhysical);
        }
    }

    // Reflection
    // Reflective foil on the four long side faces (+-x, +-z)
    // auto* reflectorSurface = OpticalMaterials::CreateReflectorSurface();
    
    // auto* reflectorXLogical = new G4LogicalVolume(
    //     new G4Box(
    //         "ReflectorXSolid",
    //         collectorHalfThickness,
    //         scint_size_y,
    //         scint_size_z
    //     ),
    //     world_material,
    //     "ReflectorXLogical"
    // );

    // auto* reflectorZLogical = new G4LogicalVolume(
    //     new G4Box(
    //         "ReflectorZSolid",
    //         scint_size_x,
    //         scint_size_y,
    //         collectorHalfThickness
    //     ),
    //     world_material,
    //     "ReflectorZLogical"
    // );

    // const G4double reflectorOffsetX = scint_size_x + collectorHalfThickness;
    // const G4double reflectorOffsetZ = scint_size_z + collectorHalfThickness;

    // auto placeReflector = [&](const G4String& name, G4LogicalVolume* logical, const G4ThreeVector& offset)
    // {
    //     auto* reflectorPhysical = new G4PVPlacement(
    //         nullptr,
    //         G4ThreeVector(scint_place_x0, scint_place_y0, scint_place_z0) + offset,
    //         logical,
    //         name,
    //         logicWorld,
    //         false,
    //         0,
    //         checkOverlaps
    //     );

    //     new G4LogicalBorderSurface(
    //         "ScintillatorTo" + name + "Surface",
    //         scintillatorPhysical,
    //         reflectorPhysical,
    //         reflectorSurface
    //     );
    // };

    // placeReflector("ReflectorXPlus", reflectorXLogical, G4ThreeVector(reflectorOffsetX, 0.0, 0.0));
    // placeReflector("ReflectorXMinus", reflectorXLogical, G4ThreeVector(-reflectorOffsetX, 0.0, 0.0));
    // placeReflector("ReflectorZPlus", reflectorZLogical, G4ThreeVector(0.0, 0.0, reflectorOffsetZ));
    // placeReflector("ReflectorZMinus", reflectorZLogical, G4ThreeVector(0.0, 0.0, -reflectorOffsetZ));


    return physWorld;
}

void DetectorConstruction::ConstructSDandField()
{
    ScintillatorSD* scintillatorSD = new ScintillatorSD("ScintillatorSD");

    G4SDManager::GetSDMpointer()->AddNewDetector(scintillatorSD);

    SetSensitiveDetector(fScintillatorLogical, scintillatorSD);
}