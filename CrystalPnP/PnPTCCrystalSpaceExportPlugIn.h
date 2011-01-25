// PnPTCCrystalSpaceExportPlugIn.h: Interface of PlugIn class
//////////////////////////////////////////////////////////////////////

#if !defined(PNPTC_RAWHMAPEXPORTPLUGIN_H_INCLUDED)
#define PNPTC_RAWHMAPEXPORTPLUGIN_H_INCLUDED
#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// --------------------------------------------------------------------------------------------
// Application class
// --------------------------------------------------------------------------------------------

class PnPTCCrystalSpaceExportPlugInApp : public CWinApp
{
public:
  PnPTCCrystalSpaceExportPlugInApp();

  /// file storing the plugin specific settings
  std::string		m_strIniFile;

  // Overrides
public:
  virtual BOOL InitInstance();

  DECLARE_MESSAGE_MAP()
};

// --------------------------------------------------------------------------------------------
// PlugIn class
// --------------------------------------------------------------------------------------------
/// generator plugin class
class CExportSettingsDlg;
class TiXmlElement;
class PnPTCCrystalSpaceExportPlugIn : public IPnPTCExportPlugIn01
{
public:
  /// construction / destruction
  PnPTCCrystalSpaceExportPlugIn();
  virtual ~PnPTCCrystalSpaceExportPlugIn();
  /// Implementation of initialization/uninitialization methods of this plugin.
  /// See the description of IPnPTCExportPlugIn01 for further details.
  GUID GetGUID();
  const char* GetName();

  /// Implementation of the terrain exporting methods.
  /// See the description of IPnPTCExportPlugIn01 for further details.
  bool ExportSector(CIPnPTCApplication01& App,CIPnPTCSector01& Sector, CIPnPTCTerrain01& Terrain);
  bool ExportTerrain(CIPnPTCApplication01& App,CIPnPTCTerrain01& Terrain);

protected:
  bool ExportXML(CIPnPTCApplication01& App,CIPnPTCSector01* Sector,CIPnPTCTerrain01& Terrain);
  bool WriteTerrain(CIPnPTCApplication01& App,CIPnPTCSector01* Sector,CIPnPTCTerrain01& Terrain,
    CExportSettingsDlg& dlg, const char* filePath, const char* fileName);
  bool WriteHeightMap(std::string heightPath, unsigned int nSecX, unsigned int nSecY, CIPnPTCApplication01& App,
    CIPnPTCSector01* pSector, CIPnPTCTerrain01& Terrain, CExportSettingsDlg& dlg);
  void WriteFeeder(TiXmlElement* cell, std::string name, unsigned int iPatchesPerSide, unsigned int nSecX, unsigned int nSecY);
  bool WriteMaterials(std::string &name, TiXmlElement* cell, TiXmlElement* pMaterials, CExportSettingsDlg &dlg,
    CIPnPTCTerrain01 &Terrain, const char* filePath, TiXmlElement* pTextures);
  TiXmlElement* CreateTerrainFact(TiXmlElement* pMeshFact, CIPnPTCTerrain01 &Terrain, CExportSettingsDlg &dlg);
  void ProcessTextures(CIPnPTCApplication01& App, CIPnPTCTerrain01 &Terrain, std::string texturePath);
  bool WriteSectorNormals (CIPnPTCApplication01& App, CIPnPTCSector01& Sector, const std::string& heightPath,
    int cellSize, unsigned int nSecX, unsigned int nSecY);
  bool WriteWorldFile (CIPnPTCTerrain01& Terrain, const char* filePath, const char* fileName);
};
#endif // !defined(PNPTC_RAWHMAPEXPORTPLUGIN_H_INCLUDED)