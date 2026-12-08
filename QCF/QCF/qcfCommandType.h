#pragma once
enum class qcfCommandType
{
	CreateStation,
	AddSection, // a submenu with every section type (qcfSectionFactory)
	RemoveSection,
	DuplicateStation,
	MatchVolume,
	DeleteItem
};