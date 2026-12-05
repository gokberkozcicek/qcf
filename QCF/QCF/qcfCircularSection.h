#pragma once
#include "qcfSection.h"
class qcfCircularSection :public qcfSection
{
	public:
		qcfCircularSection();
		qcfCircularSection(double radius,double height);
		~qcfCircularSection();
		void CreateShape() override;
		double Height() const override { return m_height; }
private:
	
	double m_radius=5;
	double m_height=15;
};

