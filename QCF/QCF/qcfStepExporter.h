#pragma once

#include <QString>

class qcfProject;

// Writes the forging sequence as a STEP assembly through OCAF (XCAF): the
// project is the root assembly and each station one part under it, the
// work piece after the punch and die cut (no punch or die, no
// sub-assemblies). Parts keep their places in the scene (stations side by
// side along X) and carry the station names.
namespace qcfStepExporter
{
    bool Export(const qcfProject& project, const QString& fileName, QString* error = nullptr);
}
