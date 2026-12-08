#pragma once

#include <QIcon>
#include <string>

#include "qcfSectionRole.h"

// Tree icons drawn at run time: the side view of a section in the colour
// of its role (work piece amber, punch red, die blue-grey).
namespace qcfIcons
{
    QIcon Section(const std::string& typeKey, qcfSectionRole role);
    QIcon Group(qcfSectionRole role);
    // Toolbar: a part cut in half, the cut face hatched.
    QIcon SectionView();
}
