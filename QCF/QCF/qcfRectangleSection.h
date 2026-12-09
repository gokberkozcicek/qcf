#pragma once
#include "qcfSectionEnds.h"
#include "qcfSection.h"

// Rectangular prism (a square one when width = depth): width W along X,
// depth D along Y, height along the section direction, optional radius
// on the four side edges.
class qcfRectangleSection : public qcfSection
{
public:
    qcfRectangleSection();
    ~qcfRectangleSection() override = default;

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Rectangular prism"; }
    std::string TypeKey() const override { return "rectangle"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override { return m_width; }
    double EndDiameter() const override { return m_width; }
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;
    double PlanRadius() const override;
    double SideHalfWidth() const override;
    std::string DimensionLabel() const override;
    double Depth() const { return m_depth; }

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_width = 12.0;
    double m_depth = 12.0;
    double m_height = 5.0;
    double m_rotation = 0.0;   // degrees about the axis
    double m_edgeRadius = 0.0;
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
