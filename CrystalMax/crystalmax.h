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

#ifndef CRYSTAL_MAX_H
#define CRYSTAL_MAX_H

#include "iparamm2.h"
#include "resource.h"
#include "utilapi.h"

extern TCHAR *GetString(int id);
extern HINSTANCE hInstance;

class CrystalMax : public UtilityObj 
{
public:
	CrystalMax();
	virtual ~CrystalMax();

	virtual void DeleteThis() { delete this; csmax = 0; }		
	
	virtual void BeginEditParams(Interface *ip, IUtil *iu);
	virtual void EndEditParams(Interface *ip, IUtil *iu);

	virtual void Init(HWND hWnd);
	virtual void Destroy(HWND hWnd);

  HWND GetHWND () const { return hPanel; }

  static TimeValue& GetTime ()
  {
    return GetCrystalMax ()->currTime;
  }

  static CrystalMax* GetCrystalMax ()
  {
    if(!csmax)
    {
      csmax = new CrystalMax ();
    }
    return csmax;
  }

private:
	static INT_PTR CALLBACK DlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	HWND hPanel;
	IUtil* iu;
	Interface* ip;
  TimeValue currTime;
  static CrystalMax* csmax;
};

class CrystalMaxClassDesc : public ClassDesc2 
{
public:
	virtual int IsPublic ()
  {
    return TRUE;
  }

	virtual void* Create (BOOL b)
  {
    return CrystalMax::GetCrystalMax ();
  }

	virtual const TCHAR* ClassName ()
  {
    return GetString (IDS_CRYSTALMAX_CLASS_NAME);
  }

	virtual SClass_ID SuperClassID ()
  {
    return UTILITY_CLASS_ID;
  }

	virtual Class_ID ClassID ()
  {
    return Class_ID (0x5309b054, 0x90721238);
  }

	virtual const TCHAR* Category ()
  {
    return GetString (IDS_CATEGORY);
  }

	virtual const TCHAR* InternalName ()
  {
    return GetString (IDS_CRYSTALMAX_CLASS_NAME);
  }

	virtual HINSTANCE HInstance ()
  {
    return hInstance;
  }
};

#endif // CRYSTAL_MAX_H
