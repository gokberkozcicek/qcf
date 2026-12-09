#pragma once
enum class qcfCommandType
{
	CreateStation,
	AddSection, // a submenu with every section type (qcfSectionFactory)
	RemoveSection,
	Duplicate, // a station or a section, inserted after it
	MatchVolume,
	DeleteItem
};