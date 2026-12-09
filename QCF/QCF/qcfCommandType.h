#pragma once
enum class qcfCommandType
{
	CreateStation,
	AddSection, // a submenu with every section type (qcfSectionFactory)
	RemoveSection,
	Duplicate, // a station or a section, inserted after it
	CopyToWorkPiece, // a copy of a section at the end of another stack
	CopyToPunch,     // of the same station
	CopyToDie,
	MatchVolume,
	DeleteItem
};