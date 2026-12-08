#pragma once

#include "qcfSection.h"

#include <TopoDS_Shape.hxx>
#include <gp_Dir.hxx>
#include <gp_Pnt.hxx>

#include <string>
#include <vector>

// Finish of one end face of a cylinder or hexagonal prism.
struct qcfSectionEnd
{
    // Taper: a cone that starts at baseRadius on the end face and widens
    // into the section at taperAngle (measured from the end face) until it
    // passes the outer radius. Material outside the cone is cut away, like
    // the chamfer between the wrench flats and the face of a hex nut.
    bool taper = false;
    double taperAngle = 30.0;  // degrees, from the end face
    double baseRadius = 0.0;   // set to a default when the taper is turned on
    // Fillet: rounds the edges of the end face.
    bool fillet = false;
    double filletRadius = 0.5;
};

namespace qcfSectionEnds
{
    // Rows for the property grid, in groups "Bottom end" and "Top end".
    // The values of a taper or fillet are listed only when it is on.
    void AppendParameters(std::vector<qcfSectionParameter>& parameters,
                          const qcfSectionEnd& bottom, const qcfSectionEnd& top);

    // Applies one of those keys; false if the key is not an end key.
    // defaultBaseRadius (a radius) is used when a taper is turned on without a radius.
    bool Apply(const std::string& key, double value, qcfSectionEnd& bottom, qcfSectionEnd& top,
               double defaultBaseRadius);

    // The shape with the end finishes applied. The section runs from origin
    // along direction for height; outerRadius is the largest distance of
    // its side from the axis. Bottom and top are the lower and the upper
    // end in Z, whatever the section direction. A finish OCCT cannot make
    // is left out.
    TopoDS_Shape Finish(const TopoDS_Shape& shape, const gp_Pnt& origin, const gp_Dir& direction,
                        double height, double outerRadius,
                        const qcfSectionEnd& bottom, const qcfSectionEnd& top);
}
