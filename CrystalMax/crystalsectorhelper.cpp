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
#include "crystalsectorhelper.h"

#define PBLOCK_REF 0

static CSSectorHelperDesc csSectorHelperDesc;
ClassDesc2* GetCSSectorHelperDesc () { return &csSectorHelperDesc; }

//--- CSSectorHelper -------------------------------------------------------
// The sector parameter block
enum 
{
  sector_params
};

// Enums for the parameters
enum 
{ 
	sector_ambient
};

static ParamBlockDesc2 sector_parameter_block ( 
	sector_params, _T("params"),  0, GetCSSectorHelperDesc (), P_AUTO_CONSTRUCT + P_AUTO_UI, PBLOCK_REF, 
	
	// Params rollout
	IDD_SECTOR_PANEL, IDS_PARAMS, 0, 0, NULL,

	// Params
	sector_ambient, _T("Ambient"), TYPE_RGBA, P_ANIMATABLE, IDS_AMBIENT,	
		p_default, Color(0.0f, 0.0f, 0.0f), 
		p_ui, TYPE_COLORSWATCH, IDC_AMBIENT, 
		end,

	end
);

CSSectorHelper::CSSectorHelper () : mpBlock (NULL)
{ 
	csSectorHelperDesc.MakeAutoParamBlocks (this);
}

CSSectorHelper::~CSSectorHelper() 
{ 
	DeleteAllRefsFromMe ();
}

void CSSectorHelper::SetReference (int i, RefTargetHandle rtarg) 
{ 
	mpBlock = static_cast<IParamBlock2*> (rtarg); 
}

IParamBlock2*	CSSectorHelper::GetParamBlockByID (BlockID id) 
{ 
	if (mpBlock != NULL && mpBlock->ID() == id)
		return mpBlock; 
	
	return NULL;
} 

void CSSectorHelper::BeginEditParams (IObjParam* ip, ULONG flags, Animatable* prev)
{
  csSectorHelperDesc.BeginEditParams (ip, this, flags, prev);
}

void CSSectorHelper::EndEditParams (IObjParam* ip, ULONG flags, Animatable* next)
{
  csSectorHelperDesc.EndEditParams (ip, this, flags, next);
}

RefTargetHandle CSSectorHelper::Clone (RemapDir& remap) 
{
	CSSectorHelper* newObj = new CSSectorHelper ();	
	newObj->ReplaceReference (0, remap.CloneRef (mpBlock));
	BaseClone (this, newObj, remap);
	return newObj;
}

IOResult CSSectorHelper::Load(ILoad* iLoad) 
{ 
	return DummyObject::Load (iLoad); 
}

IOResult CSSectorHelper::Save(ISave* iSave) 
{
	return DummyObject::Save (iSave); 
}

void CSSectorHelper::SetAmbient (Point3& value, TimeValue& time)
{
	DbgAssert(mpBlock != NULL);
	mpBlock->SetValue(sector_ambient, time, value);
}

Point3 CSSectorHelper::GetAmbient (TimeValue& time, Interval& valid) const
{
	DbgAssert(mpBlock != NULL);
	Point3 value = Point3(0.0f, 0.0f, 0.0f);
	mpBlock->GetValue(sector_ambient, time, value, valid);
	return value;
}
