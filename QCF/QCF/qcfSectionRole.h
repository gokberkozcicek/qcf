#pragma once

// What a section of a station is used for. Punch and die sections are
// subtracted from the work piece sections (boolean cut).
enum class qcfSectionRole
{
    WorkPiece,
    Punch,
    Die
};

inline const char* qcfSectionRoleKey(qcfSectionRole role)
{
    switch (role)
    {
    case qcfSectionRole::Punch: return "punch";
    case qcfSectionRole::Die: return "die";
    default: return "sections";
    }
}

inline const char* qcfSectionRoleName(qcfSectionRole role)
{
    switch (role)
    {
    case qcfSectionRole::Punch: return "Punch";
    case qcfSectionRole::Die: return "Die";
    default: return "Work piece";
    }
}
