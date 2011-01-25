/////////////////////////////////////////////////////////////////////////////////////
// ExportSettingsDlg.cpp
// export settings dialog implementation.
// ----------------------------------------------------------------------------------
// author:		jacmoe
// ----------------------------------------------------------------------------------
// change history:
//  07. Jan. 2009  (jacmoe)
//		Created.
//  17. Jan. 2009  (Ralf Westphal)
//		Added settings for trees and objects export and scale factors.
//  18. Jan. 2009  (Ralf Westphal)
//		Added settings for mesh file extension.
// ----------------------------------------------------------------------------------
// copyright notice:
//   Copyright (C) 2004-2009 Westphal Data Solution (Ralf Westphal), Germany
//   All Rights Reserved.
//   homepage: www.pnp-terraincreator.com
//   email:    rwe@pnp-terraincreator.com
//
//   This file is part of the PnP TerrainCreator product and
//   may only be used to create PlugIns for PnP TerrainCreator.
/////////////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "PnPTCCrystalSpaceExportPlugIn.h"
#include "ExportSettingsDlg.h"


// CExportSettingsDlg dialog

IMPLEMENT_DYNAMIC(CExportSettingsDlg, CDialog)
CExportSettingsDlg::CExportSettingsDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CExportSettingsDlg::IDD, pParent)
{
	// initializations
	this->m_CellSize=1024;
    this->m_iMaxPatchSize=1024;
}

CExportSettingsDlg::~CExportSettingsDlg()
{
}

void CExportSettingsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_COMBO_PATCHSIZE, m_combCellSize);
  DDX_Control(pDX, IDC_CHK_WORLD, m_chkExportWorld);
	DDX_Control(pDX, IDC_TXT_TERRAINSCALE, m_txtTerrainScale);
}


BEGIN_MESSAGE_MAP(CExportSettingsDlg, CDialog)
END_MESSAGE_MAP()


// CExportSettingsDlg message handlers

void CExportSettingsDlg::OnOK()
{
	// get patch size
	int iSelected=this->m_combCellSize.GetCurSel();
	if (iSelected>=0)
	{
		this->m_CellSize=static_cast<int>(this->m_combCellSize.GetItemData(iSelected));
	}

	// initialize text fields
	this->m_fTerrainScale=this->m_txtTerrainScale.GetValue();

	// initialize check boxes
  this->m_bExportWorld=this->m_chkExportWorld.GetCheck()==BST_CHECKED;

	// close dialog
	CDialog::OnOK();
}

BOOL CExportSettingsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Fill cell size combo
	this->m_combCellSize.ResetContent();
	for (int iPatchSize=64;iPatchSize<=this->m_iMaxPatchSize;iPatchSize*=2)
	{
		CString str;
		str.Format("%d",iPatchSize);
		int iNewIndex=this->m_combCellSize.AddString(str);
		if (iNewIndex>=0)
		{
			this->m_combCellSize.SetItemData(iNewIndex,iPatchSize);
		}
	}

    // Cap m_CellSize to the max.
    if(m_CellSize > m_iMaxPatchSize)
        m_CellSize = m_iMaxPatchSize;

	// Initialize combo
	CString str;
	str.Format("%d",this->m_CellSize);
	this->m_combCellSize.SelectString(-1,str);

	// Ensure anything is selected
	if (this->m_combCellSize.GetCurSel()<0) this->m_combCellSize.SetCurSel(0);

	// Initialize text fields
	this->m_txtTerrainScale.SetRange(0,10000);
	this->m_txtTerrainScale.SetValue(this->m_fTerrainScale);

	// Initialize check boxes
  this->m_chkExportWorld.SetCheck((this->m_bExportWorld)?BST_CHECKED:BST_UNCHECKED);

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}


