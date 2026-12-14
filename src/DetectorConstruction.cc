#include "DetectorConstruction.hh"
#include "OpticalMaterials.hh"
#include "ScintillatorSD.hh"
#include "Detectors.hh"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Material.hh"
#include "G4SDManager.hh"
#include "G4PhysicalConstants.hh"

#include <memory>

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
    // Detectors
    //

    // PDE data for the AFBR-S4N44P014M NUV-MT Silicon Photomultiplier
    auto* idealDetectorSurface =
        OpticalMaterials::CreateIdealPhotonDetectorSurface(
            G4String(PDE_DATA_DIR) + "/PDE_afbr-s4n44p01M_extracted.txt"
        );

    auto* scintillator_material = OpticalMaterials::CreateScintillator(fScintMaterialName);
    // auto* scintillator_material = OpticalMaterials::Saphir_Glass();

    fScintillators.clear();
    fTopCollectors.clear();
    fBottomCollectors.clear();

    // Main scintillator with SiPMs on both end faces
    ScintillatorConfig mainConfig;
    mainConfig.name = "Scintillator";
    mainConfig.material = scintillator_material;
    mainConfig.halfX = 7 * mm;
    mainConfig.halfY = 0.5 * fScintLengthY;
    mainConfig.halfZ = 2 * mm;
    mainConfig.position = G4ThreeVector(0.0, 0.0, 0.0); // x, y, z position
    mainConfig.rotationY = 0.0 * deg; // rotation around the y axis (active, counter-clockwise seen from +y)

    // Test scintillator (no SiPMs, no sensitive detector)
    ScintillatorConfig testConfig;
    testConfig.name = "TestScintillator";
    testConfig.material = scintillator_material;
    testConfig.halfX = 7 * mm;
    testConfig.halfY = 0.5 * fScintLengthY; // G4Box takes half-lengths
    testConfig.halfZ = 2 * mm;
    testConfig.position = G4ThreeVector(3.5 * mm, 0.0 * mm, -6.0 * mm);
    testConfig.rotationY = 0.0 * deg; // rotation around the y axis (active, counter-clockwise seen from +y)
    testConfig.withSiPMs = false;

    // Third scintillator (example configuration)
    ScintillatorConfig thirdConfig;
    thirdConfig.name = "ThirdScintillator";
    thirdConfig.material = scintillator_material;
    thirdConfig.halfX = 7 * mm;
    thirdConfig.halfY = 0.5 * fScintLengthY; // G4Box takes half-lengths
    thirdConfig.halfZ = 2 * mm;
    thirdConfig.position = G4ThreeVector(-3.5 * mm, 0.0 * mm, -12.0 * mm); // x, y, z position
    thirdConfig.rotationY = 0.0 * deg; // rotation around the y axis (active, counter-clockwise seen from +y)
    thirdConfig.withSiPMs = false;

    // The first entry is the main scintillator (scoring volume); more can be
    // added later, e.g. in a loop with a unique name/position/copyNo each
    for (const auto& config : {mainConfig}) // , testConfig, thirdConfig
    {
        auto detector = std::make_unique<ScintillatorDetector>(config);
        detector->Build(logicWorld, world_material, idealDetectorSurface, checkOverlaps);
        fScintillators.push_back(std::move(detector));
    }

    auto* mainScintillator = fScintillators.front().get();

    // Scintialltor Detector as ScoringVolume
    fScoringVolume = mainScintillator->GetLogical();
    fTopCollectors = mainScintillator->GetTopCollectors();
    fBottomCollectors = mainScintillator->GetBottomCollectors();

    return physWorld;
}

void DetectorConstruction::ConstructSDandField()
{
    ScintillatorSD* scintillatorSD = new ScintillatorSD("ScintillatorSD");

    G4SDManager::GetSDMpointer()->AddNewDetector(scintillatorSD);

    SetSensitiveDetector(fScoringVolume, scintillatorSD);
}