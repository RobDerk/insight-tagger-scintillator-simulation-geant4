#ifndef Detectors_hh
#define Detectors_hh 1

#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4Transform3D.hh"
#include "globals.hh"

#include <vector>

class G4LogicalVolume;
class G4Material;
class G4OpticalSurface;
class G4VPhysicalVolume;

// Reflective foil around the four long side faces (+-x, +-z) of a box shaped scintillator
class ReflectorFoil
{
    public:
        ReflectorFoil(
            const G4String& name,
            G4Material* foilMaterial,
            G4OpticalSurface* surface,
            G4double halfThickness);

        // transform (position + rotation) and half sizes describe the scintillator that is wrapped
        void Place(
            G4LogicalVolume* mother,
            G4VPhysicalVolume* scintillatorPhysical,
            const G4Transform3D& transform,
            G4double halfX,
            G4double halfY,
            G4double halfZ,
            G4bool checkOverlaps);

    private:
        G4String fName;
        G4Material* fMaterial;
        G4OpticalSurface* fSurface;
        G4double fHalfThickness;
};

// Parameters of one scintillator including its SiPMs on the end faces
struct ScintillatorConfig
{
    // Prefix for all volume and surface names; must be unique per scintillator
    G4String name = "Scintillator";
    G4Material* material = nullptr;

    // Half lengths (G4Box)
    G4double halfX = 7 * mm;
    G4double halfY = 35 * mm;
    G4double halfZ = 2 * mm;

    G4ThreeVector position;

    // Active rotation of scintillator, SiPMs and foil around the y axis through
    // the scintillator center (positive angle = counter-clockwise seen from +y)
    G4double rotationY = 0.0 * deg;

    G4int copyNo = 0;

    // SiPMs on the top (+y) and bottom (-y) end face
    G4bool withSiPMs = true;
    G4int sipmsPerFace = 3;
    G4double sipmActiveX = 3.72 * mm;
    G4double sipmActiveZ = 3.62 * mm;
    G4double sipmHalfThickness = 0.5 * um;
};

// One scintillator (box) with ideal photon collectors; create one instance per scintillator
class ScintillatorDetector
{
    public:
        explicit ScintillatorDetector(const ScintillatorConfig& config);

        // collectorMaterial/detectorSurface are shared between all detectors
        void Build(
            G4LogicalVolume* mother,
            G4Material* collectorMaterial,
            G4OpticalSurface* detectorSurface,
            G4bool checkOverlaps);

        const ScintillatorConfig& GetConfig() const
        {
            return fConfig;
        }

        G4LogicalVolume* GetLogical() const
        {
            return fLogical;
        }

        G4VPhysicalVolume* GetPhysical() const
        {
            return fPhysical;
        }

        const std::vector<G4VPhysicalVolume*>& GetTopCollectors() const
        {
            return fTopCollectors;
        }

        const std::vector<G4VPhysicalVolume*>& GetBottomCollectors() const
        {
            return fBottomCollectors;
        }

    private:
        ScintillatorConfig fConfig;

        G4LogicalVolume* fLogical = nullptr;
        G4VPhysicalVolume* fPhysical = nullptr;

        std::vector<G4VPhysicalVolume*> fTopCollectors;
        std::vector<G4VPhysicalVolume*> fBottomCollectors;
};

#endif
