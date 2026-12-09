#pragma once

#include <QString>

// Round trip of every section type through a .qcf file: builds a project
// with values away from the defaults (overlaps, rotations, end finishes,
// bools), saves, loads and compares. Run with "QCF.exe --check-io <report>".
namespace qcfIoCheck
{
    // Writes the report (and <report>.qcf); true if everything matched.
    bool Run(const QString& reportFile);
}
