#include "qcfGeometry.h"
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
qcfGeometry::qcfGeometry()
{
	m_id = qcfIdManager::Instance().GenerateId();
    m_dir = gp_Vec(0, 0, 1);
}

qcfGeometry::~qcfGeometry()
{
}

double qcfGeometry::Height() const
{
    if (m_shape.IsNull())
        return 0.0;

    Bnd_Box box;
    BRepBndLib::Add(m_shape, box);

    if (box.IsVoid())
        return 0.0;

    Standard_Real xmin, ymin, zmin;
    Standard_Real xmax, ymax, zmax;

    box.Get(
        xmin, ymin, zmin,
        xmax, ymax, zmax
    );

    return zmax - zmin;
}
