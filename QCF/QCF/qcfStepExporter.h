#pragma once

#include <QString>

class qcfProject;

// Writes the forging sequence as a STEP assembly through OCAF (XCAF):
//   <project>                      root assembly
//     <station 1>                  assembly, one per station
//       <station 1> work piece     part: the cut work piece
//       <station 1> punch          part: the punch sections (if any)
//       <station 1> die            part: the die sections (if any)
// Shapes keep their places in the scene (stations side by side along X).
// Names and colours go into the file.
namespace qcfStepExporter
{
    bool Export(const qcfProject& project, const QString& fileName, QString* error = nullptr);
}
