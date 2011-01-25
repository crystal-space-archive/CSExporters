/////////////////////////////////////////////////////////////////////////////////////
// ExportSettingsDlg.h
// export settings dialog definition.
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

#pragma once
#include "afxwin.h"
#include "../PnPTCUtils/Controls/NumericEdit.h"


// CExportSettingsDlg dialog

class CExportSettingsDlg : public CDialog
{
	DECLARE_DYNAMIC(CExportSettingsDlg)

public:
	CExportSettingsDlg(CWnd* pParent = NULL);   // standard constructor
	virtual ~CExportSettingsDlg();

// Dialog Data
	enum { IDD = IDD_SETTINGS };

    int m_iMaxPatchSize;

	int m_CellSize;
  bool m_bExportWorld;
	float m_fTerrainScale;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	CComboBox m_combCellSize;
protected:
	virtual void OnOK();
public:
	virtual BOOL OnInitDialog();
  CButton m_chkExportWorld;
	CNumericEdit m_txtTerrainScale;
};
