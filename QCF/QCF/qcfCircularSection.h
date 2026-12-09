#pragma once
#include "qcfSectionEnds.h"
#include "qcfSection.h"
class qcfCircularSection :public qcfSection
{
	public:
		qcfCircularSection();
		qcfCircularSection(double radius,double height);
		~qcfCircularSection();
		void CreateShape() override;
		double Height() const override { return m_height; }
		std::string TypeName() const override { return "Cylinder"; }
		std::string TypeKey() const override { return "cylinder"; }
		std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;
	protected:
		bool ApplyParameter(const std::string& key, double value) override;
private:
	
	double m_radius=5;
	double m_height=15;
	qcfSectionEnd m_bottom;
	qcfSectionEnd m_top;
};

