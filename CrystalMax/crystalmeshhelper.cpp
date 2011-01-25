/*
    Copyright (C) 2011 Michael Gist

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public
    License along with this library; if not, write to the Free
    Software Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
*/

// Max libs.
#include "3dsmaxsdk_preinclude.h"
#include "max.h"
#include "dummy.h"
#include "iparamm2.h"

// Local
#include "resource.h"
#include "crystalmeshhelper.h"

#define PBLOCK_REF 0

static CSMeshHelperDesc csMeshHelperDesc;
ClassDesc2* GetCSMeshHelperDesc () { return &csMeshHelperDesc; }

//--- CSMeshHelper -------------------------------------------------------
// The mesh parameter block
enum 
{
  mesh_params
};

// Enums for the parameters
enum 
{ 
	mesh_type
};

static ParamBlockDesc2 mesh_parameter_block ( 
	mesh_params, _T("params"),  0, GetCSMeshHelperDesc (), P_AUTO_CONSTRUCT + P_AUTO_UI, PBLOCK_REF, 
	
	// Params rollout
	IDD_MESH_PANEL, IDS_PARAMS, 0, 0, NULL,

	// Params
  mesh_type, _T("Mesh Type"), TYPE_INT, P_ANIMATABLE, IDS_MESHTYPE,
		p_ui, TYPE_INT_COMBOBOX, IDC_MESHTYPE, 3, IDS_MESHTYPE_DEFAULT, IDS_MESHTYPE_STATIC, IDS_MESHTYPE_INSTANCED,
    p_vals, DEFAULT_MESH, STATIC_MESH, INSTANCED_MESH,
    p_default, DEFAULT_MESH,
		end,

	end
);

CSMeshHelper::CSMeshHelper () : mpBlock (NULL)
{ 
	csMeshHelperDesc.MakeAutoParamBlocks (this);
}

CSMeshHelper::~CSMeshHelper() 
{ 
	DeleteAllRefsFromMe ();
}

void CSMeshHelper::SetReference (int i, RefTargetHandle rtarg) 
{ 
	mpBlock = static_cast<IParamBlock2*> (rtarg); 
}

IParamBlock2*	CSMeshHelper::GetParamBlockByID (BlockID id) 
{ 
	if (mpBlock != NULL && mpBlock->ID() == id)
		return mpBlock; 
	
	return NULL;
} 

void CSMeshHelper::BeginEditParams (IObjParam* ip, ULONG flags, Animatable* prev)
{
  csMeshHelperDesc.BeginEditParams (ip, this, flags, prev);
}

void CSMeshHelper::EndEditParams (IObjParam* ip, ULONG flags, Animatable* next)
{
  csMeshHelperDesc.EndEditParams (ip, this, flags, next);
}

RefTargetHandle CSMeshHelper::Clone (RemapDir& remap) 
{
	CSMeshHelper* newObj = new CSMeshHelper ();	
	newObj->ReplaceReference (0, remap.CloneRef (mpBlock));
	BaseClone (this, newObj, remap);
	return newObj;
}

IOResult CSMeshHelper::Load(ILoad* iLoad) 
{ 
	return DummyObject::Load (iLoad); 
}

IOResult CSMeshHelper::Save(ISave* iSave) 
{
	return DummyObject::Save (iSave); 
}

void CSMeshHelper::SetType (MeshType& value, TimeValue& time)
{
	DbgAssert(mpBlock != NULL);
  mpBlock->SetValue(mesh_type, time, value);
}

MeshType CSMeshHelper::GetType (TimeValue& time, Interval& valid) const
{
	DbgAssert(mpBlock != NULL);
  union { MeshType eValue; int iValue; } u;
	mpBlock->GetValue(mesh_type, time, u.iValue, valid);
	return u.eValue;
}
