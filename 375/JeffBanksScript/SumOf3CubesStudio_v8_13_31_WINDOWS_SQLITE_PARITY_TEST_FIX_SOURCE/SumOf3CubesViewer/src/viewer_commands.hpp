#pragma once
// Single menu/action ID map. Native Windows menus and keyboard shortcuts use
// exactly these IDs; no two user actions accidentally share a WM_COMMAND ID.
namespace sum3::ui
{
enum Command : unsigned
{
    exitApp=1000, resetCamera, viewPerspective, viewElevation, viewTop,
    viewCorridor, orbit, focus, slower, faster, sensitivityLow,
    sensitivityNormal, sensitivityHigh, paletteOriginal, paletteAurora,
    paletteSpectrum, paletteStrata, paletteBranches, displayPoints,
    displayFlows, displayDensity, toggleGlow, toggleGrid, toggleCube,
    toggleFootprint, largerPoints, smallerPoints, sliceAll,
    sliceSpotlight, sliceIsolated, slicePrevious, sliceNext,
    thin1,thin2,thin5,thin10,thin25,thin50,thin100,
    clearSelection, toggleInspector, toggleHud, toggleCompass,
    toggleReticle, showGuide, openScanner, perfLow, perfBalanced, perfHigh,
    displaySliceAtlas, displayKMap, displayBranchCompare,
    paletteAbsoluteK, coordinatesDiscovery, coordinatesGlobal, copyInspection,
    exportSlicesCsv, exportScreenshot, saveCamera1,saveCamera2,saveCamera3,
    restoreCamera1,restoreCamera2,restoreCamera3, exportResearchHtml, openManual,
    toggleHistogram, toggleCancellationPlane, highlightPlaneOff,
    highlightPlanePointOne, highlightPlanePointFive, highlightPlaneOne,
    highlightPlaneTwo, highlightPlaneFive, highlightPlaneCustom,
    toggleLowKBig, deltaTransportsOff, deltaTransportsNearest, deltaTransportsExact, exportTransportsCsv,
    viewerScientific, viewerLegacyOriginal
};
}
