#pragma once

#include <QIcon>
#include <string>

#include "qcfSectionRole.h"

// Icons drawn at run time. A section icon is the side view of its type and
// looks the same in the punch, work piece and die groups.
namespace qcfIcons
{
    QIcon Section(const std::string& typeKey);
    QIcon Group(qcfSectionRole role);
    // Toolbar: a part cut in half, the cut face hatched.
    QIcon SectionView();
    // Toolbar: a label with "V", for the station volume text.
    QIcon VolumeText();
    // Toolbar: a wide and a tall part with "=" between them.
    QIcon MatchVolume();
    QIcon RenumberStations();
    // Ribbon: a dimension line with arrows and a value above it.
    QIcon Dimensions();
    // Ribbon: a small bar chart.
    QIcon Charts();
    // Ribbon: a folder with a part on it, for the examples.
    QIcon Examples();
    QIcon ExportStep();
    // Ribbon transfer types: two parts joined by a straight arrow (direct)
    // or by an arc arrow with the second part turned over (rotate).
    QIcon TransferDirect();
    QIcon TransferRotate();
    // Ribbon: a cube with the side the camera looks at filled; side is
    // one of "front", "back", "left", "right", "top", "bottom", "iso".
    QIcon StandardView(const QString& side);
}
