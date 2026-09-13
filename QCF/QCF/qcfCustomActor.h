#pragma once
#include <vtkActor.h>
#include <vtkSmartPointer.h>
#include "vtkActorCollection.h"
class qcfCustomActor
{
	public:
		qcfCustomActor();
		~qcfCustomActor();
		void Id(int id) { m_id = id; }
		int Id() const { return m_id; }
		void AddActor(vtkSmartPointer<vtkActor> actor)
		{
			if (!actor)
				return;
			m_actorCollection->AddItem(actor);
		}
		vtkSmartPointer<vtkActorCollection> GetActorCollection()
		{
			return m_actorCollection;
		}

private:
	vtkSmartPointer<vtkActorCollection> m_actorCollection;
	int m_id = 0;
};

