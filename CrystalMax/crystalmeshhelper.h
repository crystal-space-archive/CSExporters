/*
    Copyright (C) 2010 Michael Gist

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

#ifndef CRYSTAL_MESH_HELPER_H
#define CRYSTAL_MESH_HELPER_H

extern TCHAR *GetString(int id);
extern HINSTANCE hInstance;

#define CSMeshHelperClassID Class_ID(0x3ee8599f, 0x14881754)

// Enums for the mesh types.
enum MeshType
{
  DEFAULT_MESH,
  STATIC_MESH,
  INSTANCED_MESH
};

class CSMeshHelper : public DummyObject 
{
public:
  CSMeshHelper ();
  virtual ~CSMeshHelper ();

  // --- From Animatable
  virtual void DeleteThis () { delete this; }
  virtual Class_ID ClassID () { return CSMeshHelperClassID; }  
  virtual void GetClassName (TSTR& s) { s = GetString (IDS_CS_MESH_HELPER_CLASS_NAME); }
  virtual int NumSubs() { return 1; }
	virtual TSTR SubAnimName(int i) { return GetString (IDS_PARAMS); }
	virtual Animatable* SubAnim(int i) { return mpBlock; }

  virtual int NumRefs () { return 1; }
  virtual RefTargetHandle	GetReference (int i) { return mpBlock; }
  virtual void SetReference (int i, RefTargetHandle rtarg);

  virtual int	NumParamBlocks () { return 1; }
  virtual IParamBlock2* GetParamBlock (int i) { return mpBlock; }
  virtual IParamBlock2* GetParamBlockByID (BlockID id);
	
	virtual void BeginEditParams (IObjParam* ip, ULONG flags, Animatable* prev);
	virtual	void EndEditParams (IObjParam* ip, ULONG flags, Animatable* next);

  // Persistence
  virtual	IOResult Load(ILoad* iLoad);
  virtual	IOResult Save(ISave* iSave);

  // --- From Object
	virtual void InitNodeName (TSTR& s) { s = GetString (IDS_CS_MESH_HELPER_CLASS_NAME); }

  // --- From BaseObject
	virtual TCHAR* GetObjectName () { return GetString (IDS_CS_MESH_HELPER_CLASS_NAME); }

  // --- From ReferenceTarget
	RefTargetHandle Clone (RemapDir& remap = DefaultRemapDir ());

  virtual RefResult NotifyRefChanged (Interval changeInt, 
	        														RefTargetHandle hTarget, 
					        										PartID& partID, 
									        						RefMessage message)
  {
	  return (REF_SUCCEED);
  }

  // Mesh data functions
  void SetType (MeshType& value, TimeValue& time);
  MeshType GetType (TimeValue& time, Interval& valid = FOREVER) const;

private:
  // Parameter block
	IParamBlock2*	mpBlock;
};

class CSMeshHelperDesc : public ClassDesc2 
{
public:
	virtual int IsPublic ()
  {
    return TRUE;
  }

	virtual void* Create (BOOL b)
  {
    return new CSMeshHelper ();
  }

	virtual const TCHAR *	ClassName ()
  {
    return GetString (IDS_CS_MESH_HELPER_CLASS_NAME);
  }

	virtual SClass_ID SuperClassID ()
  {
    return HELPER_CLASS_ID;
  }

	virtual Class_ID ClassID ()
  {
    return CSMeshHelperClassID;
  }

	virtual const TCHAR* Category()
  {
    return GetString (IDS_CATEGORY);
  }

	virtual const TCHAR* InternalName()
  {
    return GetString(IDS_CS_MESH_HELPER_CLASS_NAME);
  }

	virtual HINSTANCE HInstance()
  {
    return hInstance;
  }
};

#endif // CRYSTAL_MESH_HELPER_H
