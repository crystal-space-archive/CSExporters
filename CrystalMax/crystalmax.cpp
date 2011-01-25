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

// Max libs.
#include "3dsmaxsdk_preinclude.h"
#include "max.h"

// Crystal Space libs.
#include <cssysdef.h>
#include <csutil/csstring.h>

// Local
#include "crystalmax.h"
#include "export.h"
#include "preview.h"

CrystalMax* CrystalMax::csmax = 0;

static CrystalMaxClassDesc crystalMaxClassDesc;
ClassDesc2* GetCrystalMaxClassDesc () { return &crystalMaxClassDesc; }

//--- CrystalMax -------------------------------------------------------
CrystalMax::CrystalMax()
{
  iu = NULL;
  ip = NULL;	
  hPanel = NULL;
}

CrystalMax::~CrystalMax()
{
}

void CrystalMax::BeginEditParams(Interface* ip, IUtil* iu) 
{
  this->iu = iu;
  this->ip = ip;
  hPanel = ip->AddRollupPage(
    hInstance,
    MAKEINTRESOURCE(IDD_CMAX_PANEL),
    DlgProc,
    GetString(IDS_PARAMS),
    0);
}

void CrystalMax::EndEditParams(Interface* ip, IUtil* iu) 
{
  this->iu = NULL;
  this->ip = NULL;
  ip->DeleteRollupPage(hPanel);
  hPanel = NULL;
}

void CrystalMax::Init(HWND hWnd)
{

}

void CrystalMax::Destroy(HWND hWnd)
{
  hPanel = NULL;
}

INT_PTR CALLBACK CrystalMax::DlgProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
  switch (msg) 
  {
  case WM_INITDIALOG:
    {
      csmax->Init(hWnd);
      break;
    }

  case WM_DESTROY:
    {
      csmax->Destroy(hWnd);
      break;
    }

  case WM_LBUTTONDOWN:
  case WM_LBUTTONUP:
  case WM_MOUSEMOVE:
    {
      csmax->ip->RollupMouseMessage(hWnd,msg,wParam,lParam); 
      break;
    }

  case WM_COMMAND:
    {
      if (HIWORD(wParam) == BN_CLICKED)
      {
        switch (LOWORD(wParam))
        {
        case EXPORT_WORLD:
        case EXPORT_LIBRARY:
          {
            // Open output file dialog.
            TCHAR filter[64];
            TCHAR* filterPtr = filter;

            if(LOWORD(wParam) == EXPORT_WORLD)
            {
              filterPtr = _tcscpy(filter, "CS World File");
              filterPtr = _tcscat(filterPtr, " (*.csworld)");
            }
            else if(LOWORD(wParam) == EXPORT_LIBRARY)
            {
              filterPtr = _tcscpy(filter, "CS Library File");
              filterPtr = _tcscat(filterPtr, " (*.cslib)");
            }

            filterPtr += strlen(filterPtr);
            *filterPtr++ = '\0';

            if(LOWORD(wParam) == EXPORT_WORLD)
            {
              _tcscpy(filterPtr, "*.csworld");
            }
            else if(LOWORD(wParam) == EXPORT_LIBRARY)
            {
              _tcscpy(filterPtr, "*.cslib");
            }

            filterPtr += strlen(filterPtr);
            *filterPtr++ = '\0';
            *filterPtr++ = '\0';

            OPENFILENAME ofn;
            memset(&ofn, 0, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = csmax->ip->GetMAXHWnd();
            ofn.lpstrFilter = filter;
            char path[MAX_PATH];
            path[0] = '\0';
            ofn.lpstrFile = path;
            ofn.nMaxFile = _countof(path);

            if(LOWORD(wParam) == EXPORT_WORLD)
            {
              ofn.lpstrTitle = TEXT("Select a file name for Crystal Space csworld...");
              ofn.lpstrDefExt = TEXT("csworld");
            }
            else if(LOWORD(wParam) == EXPORT_LIBRARY)
            {
              ofn.lpstrTitle = TEXT("Select a file name for Crystal Space cslib...");
              ofn.lpstrDefExt = TEXT("cslib");
            }

            ofn.Flags = OFN_HIDEREADONLY|OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
            if (GetSaveFileName(&ofn))
            {
              // Update the current time.
              csmax->currTime = csmax->ip->GetTime ();

              // Attempt the export.
              Exporter exporter(path, csmax->ip);
              if (exporter.Export(LOWORD(wParam)))
              {
                MessageBox (csmax->GetHWND (), "Exporting completed!\n", "Done!", MB_OK);
              }
              else
              {
                MessageBox (csmax->GetHWND (), "Exporting failed!\n", "Failed!", MB_OK);
              }
            }
            else
            {
              DWORD error = CommDlgExtendedError();
              DebugPrint("%lu\n", error);
            }

            break;
          }
        }
      }

      break;
    }

  default:
    {
      return 0;
    }
  }

  return 1;
}