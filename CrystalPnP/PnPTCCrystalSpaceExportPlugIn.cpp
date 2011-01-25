// PnPTCCrystalSpaceExportPlugIn.cpp : Defines the exported functions for the DLL application.
//

#include "stdafx.h"
#include "exportsettingsdlg.h"
#include "../pnptcutils/progressbar.h"
#include "PnPTCCrystalSpaceExportPlugIn.h"
#include "../3rd-party/tinyxml/tinyxml.h"
#include "../pnptcutils/Exporter.h"
#include <algorithm>
#include "../PnPTCUtils/BitmapFile.h"

static const GUID g_uidPlugIn = 
{ 0xa2abe2f8, 0x3802, 0x4223, { 0x92, 0x46, 0x3, 0xb4, 0xad, 0xdd, 0x7f, 0xb3 } };

/// Default name of this PlugIn module.
#define MODULE_NAME "PnPTCCrystalSpaceExportPlugIn"

#define PLUGIN_NAME "Crystal Space Export (PnPTC)"

using namespace std;

int __declspec(dllexport) CALLBACK GetPlugInApiID()
{
    // return PlugIn ID
    return PNPTC_PLUGIN_APIID_EXPORT;
}

GUID __declspec(dllexport) CALLBACK GetPlugInGUID()
{
    // return the uid of your plugin
    return g_uidPlugIn;
}

__declspec(dllexport) char* CALLBACK GetPlugInName()
{
    // return name
    return PLUGIN_NAME;
}

__declspec(dllexport) IPnPTCPlugIn* CALLBACK CreatePlugin()
{
    // create and return the plugin pointer
    return new PnPTCCrystalSpaceExportPlugIn;
}

PnPTCCrystalSpaceExportPlugIn::PnPTCCrystalSpaceExportPlugIn (void)
{
    // nothing to do for this plugin
    return;
}

GUID PnPTCCrystalSpaceExportPlugIn::GetGUID()
{
    // return plugins guid
    return g_uidPlugIn;
}
const char* PnPTCCrystalSpaceExportPlugIn::GetName()
{
    // return plugin name
    return PLUGIN_NAME;
}

void __declspec(dllexport) CALLBACK DestroyPlugin(IPnPTCPlugIn* plugin)
{
    // deletes the plugin
    if (plugin)
    {
        delete (PnPTCCrystalSpaceExportPlugIn*)plugin;
    }
}

PnPTCCrystalSpaceExportPlugIn::~PnPTCCrystalSpaceExportPlugIn (void)
{
    // nothing to do for this plugin
    return;
}

BEGIN_MESSAGE_MAP(PnPTCCrystalSpaceExportPlugInApp, CWinApp)
END_MESSAGE_MAP()


// PnPTCCrystalSpaceExportPlugInApp construction
PnPTCCrystalSpaceExportPlugInApp::PnPTCCrystalSpaceExportPlugInApp()
{
    // Add any needed construction code here,
    // Place all significant initialization in InitInstance
}

// The one and only PnPTCCrystalSpaceExportPlugInApp object
PnPTCCrystalSpaceExportPlugInApp theApp;

// Vector of export textures.
static vector<string> addedTex;

// PnPTCCrystalSpaceExportPlugInApp Init.
BOOL PnPTCCrystalSpaceExportPlugInApp::InitInstance()
{
    CWinApp::InitInstance();

    // get ini file name
    char cModuleFileName[MAX_PATH+1];
    ::GetModuleFileName(theApp.m_hInstance,cModuleFileName,MAX_PATH);
    std::string strModuleFileName(cModuleFileName);
    std::string	strPlugInPath=GetPath(strModuleFileName);
    this->m_strIniFile=strPlugInPath+"PlugIns.ini";

    return TRUE;
}

bool PnPTCCrystalSpaceExportPlugIn::ExportSector(CIPnPTCApplication01& App,CIPnPTCSector01& Sector,CIPnPTCTerrain01& Terrain)
{
    return ExportXML(App, &Sector, Terrain);
}

bool PnPTCCrystalSpaceExportPlugIn::ExportTerrain(CIPnPTCApplication01& App,CIPnPTCTerrain01& Terrain)
{
    return ExportXML(App, 0, Terrain);
}

bool PnPTCCrystalSpaceExportPlugIn::ExportXML(CIPnPTCApplication01& App,CIPnPTCSector01* Sector,CIPnPTCTerrain01& Terrain)
{
    // MFC needs this
    AFX_MANAGE_STATE(AfxGetStaticModuleState());

    // read settings
    static char cTemp[1000];
    cTemp[0]=0;
    ::GetPrivateProfileString(MODULE_NAME,"CellSize","1024",cTemp,999,theApp.m_strIniFile.c_str());
    int cellSize=atoi(cTemp);
    cTemp[0]=0;
    ::GetPrivateProfileString(MODULE_NAME,"ExportWorld","0",cTemp,999,theApp.m_strIniFile.c_str());
    bool bExportWorld=(atoi(cTemp)==1);
    cTemp[0]=0;
    ::GetPrivateProfileString(MODULE_NAME,"TerrainScale","1.0",cTemp,999,theApp.m_strIniFile.c_str());
    float fTerrainScale=static_cast<float>(atof(cTemp));

    // select format
    CExportSettingsDlg dlg;
    dlg.m_iMaxPatchSize=Terrain.GetSectorDetailBorderSize();
    dlg.m_CellSize=cellSize;
    dlg.m_bExportWorld=bExportWorld;
    dlg.m_fTerrainScale=fTerrainScale;
    if (dlg.DoModal()!=IDOK)
    {
        return false;
    }

    // store settings
    CString str;
    str.Format("%d",dlg.m_CellSize);
    ::WritePrivateProfileString(MODULE_NAME,"CellSize",str,theApp.m_strIniFile.c_str());
    ::WritePrivateProfileString(MODULE_NAME,"ExportWorld",(dlg.m_bExportWorld)?"1":"0",theApp.m_strIniFile.c_str());
    str.Format("%f",dlg.m_fTerrainScale);
    ::WritePrivateProfileString(MODULE_NAME,"TerrainScale",str,theApp.m_strIniFile.c_str());

    // get last export path
    cTemp[0]=0;
    ::GetPrivateProfileString(MODULE_NAME,"ExportPath","",cTemp,999,theApp.m_strIniFile.c_str());
    std::string strDefaultExportPath(cTemp);

    // get export file name
    const char* cSaveFile=App.SaveFileDlg("Crystal Space library file","cslib",strDefaultExportPath.c_str());
    if (cSaveFile)
    {
        // store last path
        std::string strNewPath=GetPath(std::string(cSaveFile));
        ::WritePrivateProfileString(MODULE_NAME,"ExportPath",strNewPath.c_str(),theApp.m_strIniFile.c_str());

        // show hourglass
        HCURSOR curRestore=GetCursor();
        SetCursor(LoadCursor(NULL,IDC_WAIT));

        std::string strExtension;
        std::string fileName = cSaveFile;
        RemoveFileExtension(fileName, fileName, strExtension);

        bool bReturn = WriteTerrain(App, Sector, Terrain, dlg, strNewPath.c_str(), fileName.c_str());

        // Clear texture data.
        addedTex.clear();

        // restore cursor
        SetCursor(curRestore);

        // return result
        return bReturn;
    }

    // an error occured
    return false;
}

static vector<string> ListDirContents(const char *path)
{
    int i=0;
    vector<string> list;
    WIN32_FIND_DATA find_data;
    HANDLE hnd;

    find_data.dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
    if((hnd = FindFirstFile(path, &find_data)) == INVALID_HANDLE_VALUE)
        return list; //no flies or error
    do
    {
        list.push_back( find_data.cFileName );
    }
    while(FindNextFile(hnd, &find_data));

    FindClose(hnd);
    return list;
}

static void AddTexture(TiXmlElement* textures, const char* texture, bool alphamap, bool basemap)
{
    if(find(addedTex.begin(), addedTex.end(), string(texture)) == addedTex.end())
    {
        TiXmlElement* texturen = textures->InsertEndChild(TiXmlElement("texture"))->ToElement();
        TiXmlElement* file = texturen->InsertEndChild(TiXmlElement("file"))->ToElement();
        if (alphamap)
        {
            texturen->SetAttribute("name", texture);
            string name = "alphamaps/";
            name.append(texture);
            file->InsertEndChild(TiXmlText(name.c_str()));
            TiXmlElement* tclass = texturen->InsertEndChild(TiXmlElement("class"))->ToElement();
            tclass->InsertEndChild(TiXmlText("lookup"));
            texturen->InsertEndChild(TiXmlElement("npots"));
        }
        else if (basemap)
        {
          texturen->SetAttribute("name", texture);
          string name = "basemaps/";
          name.append(texture);
          file->InsertEndChild(TiXmlText(name.c_str()));
        }
        else
        {
            texturen->SetAttribute("name", texture);
            string name = "textures/";
            name.append(texture);
            file->InsertEndChild(TiXmlText(name.c_str()));
            addedTex.push_back(string(texture));
        }
    }
}

bool PnPTCCrystalSpaceExportPlugIn::WriteTerrain(CIPnPTCApplication01& App, CIPnPTCSector01* Sector, 
                                                 CIPnPTCTerrain01& Terrain, CExportSettingsDlg& dlg,
                                                 const char* filePath, const char* fileName)
{
    pnptc::CProgressBar ProgressBar(App, "Exporting Terrain");

    // Get the sqrt number of patches we'll be handling per sector.
    unsigned int iPatchesPerSide = dlg.m_iMaxPatchSize/dlg.m_CellSize;

    // Init base map exporter.
    CTexturemapExporterBMP baseMapExporter;
    baseMapExporter.SetParameter ("PatchSize", dlg.m_CellSize);
    baseMapExporter.SetParameter ("FileFormat", string("DDS"));
    baseMapExporter.SetParameter ("PowerOfTwo", true);

    // Init alpha map exporter.
    CTexturemapExporterAlphamap alphaMapExporter;
    alphaMapExporter.SetParameter ("PatchSize", dlg.m_CellSize);
    alphaMapExporter.SetParameter ("SmoothFactor", 0);
    alphaMapExporter.SetParameter ("FileFormat", string("PNG"));
    alphaMapExporter.SetParameter ("NoBlackFiles", true);
    alphaMapExporter.SetParameter ("FlipY", false);
    alphaMapExporter.SetParameter ("PowerOfTwo", false);
    alphaMapExporter.SetParameter ("MaxNumChannels", 4);
    alphaMapExporter.SetParameter ("BorderPixel", 1);
    alphaMapExporter.SetParameter ("ScaleFactor", 1);
    alphaMapExporter.SetParameter ("ExportMaterialFiles", true);
    alphaMapExporter.SetParameter ("GaussSmoothMax", false);

    // Create new document
    TiXmlDocument xmlDoc;
    TiXmlElement* pRoot=dynamic_cast<TiXmlElement*>(xmlDoc.InsertEndChild(TiXmlElement("library")));
    if (!pRoot) return false;

    // Create other nodes;
    TiXmlElement* pTextures = pRoot->InsertEndChild(TiXmlElement("textures"))->ToElement();
    TiXmlElement* pShader = pRoot->InsertEndChild(TiXmlElement("shaders"))->ToElement();
    TiXmlElement* pMaterials = pRoot->InsertEndChild(TiXmlElement("materials"))->ToElement();
    TiXmlElement* pMeshFact = pRoot->InsertEndChild(TiXmlElement("meshfact"))->ToElement();
    if (!pTextures || !pShader || !pMaterials || !pMeshFact)
    {
        return false;
    }

    // Write terrain shader.
    pShader = pShader->InsertEndChild(TiXmlElement("shader"))->ToElement();
    pShader = pShader->InsertEndChild(TiXmlElement("file"))->ToElement();
    pShader->InsertEndChild(TiXmlText("/shader/terrain/alphasplat.xml"));

    // Write basic terrain factory data.
    TiXmlElement* cells = CreateTerrainFact(pMeshFact, Terrain, dlg);

    // Create paths.
    LPSECURITY_ATTRIBUTES attr = NULL;

    std::string texturePath = filePath;
    texturePath += "textures\\";
    CreateDirectory(texturePath.c_str(), attr);

    std::string alphaPath = filePath;
    alphaPath += "alphamaps\\";
    CreateDirectory(alphaPath.c_str(), attr);

    std::string basePath = filePath;
    basePath += "basemaps\\";
    CreateDirectory(basePath.c_str(), attr);

    std::string heightPath = filePath;
    heightPath += "heightmaps\\";
    CreateDirectory(heightPath.c_str(), attr);

    // Process sectors.
    for (unsigned int nSecY=0;nSecY<Terrain.GetNumSectorsY();nSecY++)
    {
        for (unsigned int nSecX=0;nSecX<Terrain.GetNumSectorsX();nSecX++)
        {
            CIPnPTCSector01* pSector = Terrain.GetSectorDetail(nSecX ,nSecY);
            if(!Sector || pSector == Sector)
            {
                // Export the base map.
                char n[24];
                sprintf(n,"basemap_%.5d_%.5d.DDS", nSecX, nSecY);
                if (!baseMapExporter.WriteSector (App, *pSector, Terrain, basePath + n))
                  return false;

                // Export alpha map.
                if(!alphaMapExporter.WriteSector (App, *pSector, Terrain, alphaPath))
                    return false;

                // Export height map.
                if (!WriteHeightMap (heightPath, nSecX, nSecY, App, pSector, Terrain, dlg))
                  return false;

                // Export vertex normal map.
                if (!WriteSectorNormals (App, *pSector, heightPath, dlg.m_CellSize, nSecX, nSecY))
                  return false;

                // Write all patches to xml.
                for (unsigned int iPatchY = 0, iPatch = 0; iPatchY < iPatchesPerSide; ++iPatchY)
                {
                    for (unsigned int iPatchX = 0; iPatchX < iPatchesPerSide; ++iPatchX, ++iPatch)
                    {
                        char n[16];
                        sprintf(n,"%.5d_%.5d_%.3d", nSecX, nSecY, iPatch);
                        std::string name = n;

                        // Create new cell.
                        TiXmlElement* cell = cells->InsertEndChild(TiXmlElement("cell"))->ToElement();
                        {
                            TiXmlElement* element = cell->InsertEndChild(TiXmlElement("name"))->ToElement();
                            {
                                std::string cn = "TerrainCell_" + name;
                                element->InsertEndChild(TiXmlText(cn.c_str()));
                            }

                            // Set the position offset relative to the position of the factory instance.
                            element = cell->InsertEndChild(TiXmlElement("position"))->ToElement();
                            {
                                int offset = (int)(dlg.m_fTerrainScale*dlg.m_CellSize/4);
                                int xOffset = (iPatchesPerSide*nSecX + iPatchX)*offset;
                                int yOffset = (iPatchesPerSide*nSecY + iPatchY)*offset;

                                element->SetAttribute("x", xOffset);
                                element->SetAttribute("y", yOffset);
                            }

                            // Write the cell materials.
                            if (!WriteMaterials(name, cell, pMaterials, dlg, Terrain, filePath, pTextures))
                              return false;

                            // Finally write the data feeder for the cell.
                            WriteFeeder(cell, name, iPatchesPerSide, nSecX, nSecY);
                        }
                    }
                }
            }
        }
    }

    // Process textures.
    ProcessTextures(App, Terrain, texturePath);


    // Write document
    std::string xmlPath = filePath;
    xmlPath += fileName;
    xmlPath += ".cslib";
    if (!xmlDoc.SaveFile(xmlPath.c_str()))
    {
        // error
        static char cMessage[1000];
        sprintf(cMessage, "The file '%s' could not be opened for writing.", xmlPath.c_str());
        MessageBox(NULL, cMessage, "Error exporting sector data!", MB_ICONSTOP|MB_TASKMODAL|MB_OK);
    }

    // Check if we're writing a world file too.
    if(dlg.m_bExportWorld)
    {
      WriteWorldFile (Terrain, filePath, fileName);
    }

    return true;
}

unsigned short NormalizedFloat2Half(float& fValue)
{
  union
  {
    float f;
    unsigned int u;
  } f2u;

  f2u.f = fValue;
  unsigned short sign = 0x8000 & (f2u.u >> 16);

  // Get the absolute value.
  f2u.u &= 0x7FFFFFFF;

  // Check for a NaN
  if(f2u.f != f2u.f)
  {
    // Construct a silent NaN.
    f2u.u >>= 13;
    f2u.u &= 0x7fff;
    f2u.u |= 0x0200;
    return sign | f2u.u;
  }

  // Check for overflow.
  if(f2u.u >= 0x47800000)
  {
    // Check for INF.
    if(f2u.u == 0x7F800000)
      return sign | 0x7C00;

    return sign | 0x7BFF;
  }

  // Check for underflow and denorms.
  if(f2u.u < 0x38800000)
    return sign;

  // Convert the float to a half (rounding to zero).
  f2u.u &= 0xFFFFE000U;
  f2u.u -= 0x38000000U;
  return sign | (f2u.u >> 13);
}

bool PnPTCCrystalSpaceExportPlugIn::WriteSectorNormals(CIPnPTCApplication01& App, CIPnPTCSector01& Sector,
                                                       const std::string& heightPath, int cellSize,
                                                       unsigned int nSecX, unsigned int nSecY)
{
  std::string fileName = heightPath;
  char n[27];
  sprintf(n,"vnorm_%.5d_%.5d.PNG", nSecY, nSecX);
  fileName += n;

  // compute number of required patches
  cellSize = min(cellSize, static_cast<int>(Sector.GetBorderSize()));
  int iPatches=Sector.GetBorderSize() / cellSize;
  iPatches *= iPatches;

  // set progress bar
  char cSectorName[100];
  sprintf (cSectorName,"Exporting sector bmp normalmap %d/%d",Sector.GetPosX(),Sector.GetPosY());
  pnptc::CProgressBar ProgressBar (App, cSectorName, iPatches * cellSize);

  // go through all patches
  for (int iPatchStartY=0, iPatch=0, iPatchY=0;
       iPatchStartY < static_cast<int>(Sector.GetBorderSize());
       iPatchStartY +=cellSize, ++iPatchY)
  {
    for (int iPatchStartX=0, iPatchX=0;
         iPatchStartX < static_cast<int>(Sector.GetBorderSize());
         iPatchStartX += cellSize, iPatch++, ++iPatchX)
    {
      // initialize bitmap file
      CBitmapFile bmp;
      if (!bmp.Initialize(bmfRGB, cellSize+1, cellSize+1))
      {
        MessageBox(NULL,"Error initializing bitmap object.","Error exporting sector normalmap", MB_ICONSTOP|MB_TASKMODAL|MB_OK);
        return false;
      }

      // get file name
      std::string strFileName = fileName;
      if (cellSize != Sector.GetBorderSize())
      {
        std::string strExtension;
        std::string strFolder(GetPath(strFileName));
        RemoveFileExtension(strFileName,strFileName,strExtension);
        char cPatch[10];
        sprintf(cPatch,"_%.3d",iPatch);
        strFileName=strFolder+strFileName+cPatch+"."+strExtension;
      }

      // write color data
      for (int iY=0; iY < static_cast<int>(bmp.GetSizeY()); iY++)
      {
        for (int iX=0; iX < static_cast<int>(bmp.GetSizeX()); iX++)
        {
          // get normal
          PnPTC3DVec vecNormal=Sector.GetNormal(iX + iPatchStartX, iY + iPatchStartY);

          // create color value
          PNPTC_RGBA rgbaColor;
          unsigned short x = NormalizedFloat2Half (vecNormal.x);
          unsigned short y = NormalizedFloat2Half (vecNormal.y);
          rgbaColor.r = (x >> 8);
          rgbaColor.g = (x & 0xFFFF);
          rgbaColor.b = (y >> 8);
          rgbaColor.a = (y & 0xFFFF);

          // set color
          bmp.SetPixel(iX ,iY, rgbaColor);
        }

        // set progress bar
        ProgressBar.IncrementPos();
      }

      // write file
      if (!bmp.Write(ConvertToWindowsFormat(strFileName), "PNG"))
      {
        MessageBox(NULL,"Error writing bitmap file.","Error exporting sector normalmap",MB_ICONSTOP|MB_TASKMODAL|MB_OK);
        return false;
      }
    }
  }

  return true;
}

bool PnPTCCrystalSpaceExportPlugIn::WriteWorldFile (CIPnPTCTerrain01& Terrain, const char* filePath, const char* fileName)
{
  TiXmlDocument xmlWorldDoc;
  TiXmlElement* pRoot = dynamic_cast<TiXmlElement*>(xmlWorldDoc.InsertEndChild(TiXmlElement("world")));
  if (!pRoot)
  {
    return false;
  }

  // Create basic skydome material.
  TiXmlElement* pMaterials = pRoot->InsertEndChild(TiXmlElement("materials"))->ToElement();
  TiXmlElement* pMaterial = pMaterials->InsertEndChild(TiXmlElement("material"))->ToElement();
  pMaterial->SetAttribute("name", "skydome");
  pMaterial = pMaterial->InsertEndChild(TiXmlElement("color"))->ToElement();
  pMaterial->SetAttribute("red", 0);
  pMaterial->SetAttribute("green", 0);
  pMaterial->SetAttribute("blue", 0);

  // Include our terrain.
  TiXmlElement* pLibrary = pRoot->InsertEndChild(TiXmlElement("library"))->ToElement();
  pLibrary->InsertEndChild(TiXmlText(string(string(fileName) + ".cslib").c_str()));

  // Set start position.
  TiXmlElement* pStart = pRoot->InsertEndChild(TiXmlElement("start"))->ToElement();
  TiXmlElement* setting = pStart->InsertEndChild(TiXmlElement("sector"))->ToElement();
  setting->InsertEndChild(TiXmlText("TerrainSector"));
  setting = pStart->InsertEndChild(TiXmlElement("position"))->ToElement();
  setting->SetAttribute("x", 0);
  setting->SetAttribute("y", 300);
  setting->SetAttribute("z", 0);
  setting = pStart->InsertEndChild(TiXmlElement("forward"))->ToElement();
  setting->SetAttribute("x", 0);
  setting->SetAttribute("y", 0);
  setting->SetAttribute("z", 1);
  setting = pStart->InsertEndChild(TiXmlElement("up"))->ToElement();
  setting->SetAttribute("x", 0);
  setting->SetAttribute("y", 1);
  setting->SetAttribute("z", 0);

  // Write the skydome mesh factory.
  TiXmlElement* pMeshFact = pRoot->InsertEndChild(TiXmlElement("meshfact"))->ToElement();
  pMeshFact->SetAttribute("name", "skydome");
  setting = pMeshFact->InsertEndChild(TiXmlElement("plugin"))->ToElement();
  setting->InsertEndChild(TiXmlText("crystalspace.mesh.loader.factory.genmesh"));
  setting = pMeshFact->InsertEndChild(TiXmlElement("nolighting"))->ToElement();
  setting = pMeshFact->InsertEndChild(TiXmlElement("params"))->ToElement();
  setting = setting->InsertEndChild(TiXmlElement("sphere"))->ToElement();
  setting->SetAttribute("rimvertices", 6);
  setting->SetAttribute("reversed", true);
  setting = setting->InsertEndChild(TiXmlElement("radius"))->ToElement();
  setting->SetAttribute("x", 10000);
  setting->SetAttribute("y", 10000);
  setting->SetAttribute("z", 10000);

  // Write sector.
  TiXmlElement* pSector = pRoot->InsertEndChild(TiXmlElement("sector"))->ToElement();
  pSector->SetAttribute("name", "TerrainSector");

  // Write light.
  TiXmlElement* pLight = pSector->InsertEndChild(TiXmlElement("light"))->ToElement();
  pLight->SetAttribute("name", "sun");
  setting = pLight->InsertEndChild(TiXmlElement("center"))->ToElement();
  setting->SetAttribute("x", -50000);
  setting->SetAttribute("y", 86030);
  setting->SetAttribute("z", 0);
  setting = pLight->InsertEndChild(TiXmlElement("color"))->ToElement();
  setting->SetAttribute("red", "1.25903");
  setting->SetAttribute("green", "1.20995");
  setting->SetAttribute("blue", "1.10420");
  setting = pLight->InsertEndChild(TiXmlElement("radius"))->ToElement();
  setting->InsertEndChild(TiXmlText("1000000"));

  // Write terrain meshobj.
  TiXmlElement* pMesh = pSector->InsertEndChild(TiXmlElement("meshobj"))->ToElement();
  pMesh->SetAttribute("name", "Terrain");
  setting = pMesh->InsertEndChild(TiXmlElement("plugin"))->ToElement();
  setting->InsertEndChild(TiXmlText("crystalspace.mesh.loader.terrain2"));
  setting = pMesh->InsertEndChild(TiXmlElement("params"))->ToElement();
  setting = setting->InsertEndChild(TiXmlElement("factory"))->ToElement();
  setting->InsertEndChild(TiXmlText(Terrain.GetName()));
  setting = pMesh->InsertEndChild(TiXmlElement("move"))->ToElement();
  setting = setting->InsertEndChild(TiXmlElement("v"))->ToElement();
  setting->SetAttribute("x", 0);
  setting->SetAttribute("y", 0);
  setting->SetAttribute("z", 0);
  setting = pMesh->InsertEndChild(TiXmlElement("priority"))->ToElement();
  setting->InsertEndChild(TiXmlText("wall"));

  // Write skydome.
  pMesh = pSector->InsertEndChild(TiXmlElement("meshobj"))->ToElement();
  pMesh->SetAttribute("name", "skydome");
  setting = pMesh->InsertEndChild(TiXmlElement("plugin"))->ToElement();
  setting->InsertEndChild(TiXmlText("crystalspace.mesh.loader.genmesh"));
  setting = pMesh->InsertEndChild(TiXmlElement("params"))->ToElement();
  setting = setting->InsertEndChild(TiXmlElement("factory"))->ToElement();
  setting->InsertEndChild(TiXmlText("skydome"));
  setting = setting->Parent()->InsertEndChild(TiXmlElement("mixmode"))->ToElement();
  setting->InsertEndChild(TiXmlElement("add"));
  setting = setting->Parent()->InsertEndChild(TiXmlElement("material"))->ToElement();
  setting->InsertEndChild(TiXmlText("skydome"));
  setting = setting->Parent()->InsertEndChild(TiXmlElement("lighting"))->ToElement();
  setting->InsertEndChild(TiXmlText("no"));
  setting = setting->Parent()->InsertEndChild(TiXmlElement("color"))->ToElement();
  setting->SetAttribute("red", "0.5");
  setting->SetAttribute("green", "0.5");
  setting->SetAttribute("blue", "0.5");
  setting = pMesh->InsertEndChild(TiXmlElement("move"))->ToElement();
  setting = setting->InsertEndChild(TiXmlElement("v"))->ToElement();
  setting->SetAttribute("x", 0);
  setting->SetAttribute("y", 0);
  setting->SetAttribute("z", 0);
  pMesh->InsertEndChild(TiXmlElement("znone"))->ToElement();
  setting = pMesh->InsertEndChild(TiXmlElement("priority"))->ToElement();
  setting->InsertEndChild(TiXmlText("portal"));
  pMesh->InsertEndChild(TiXmlElement("noshadows"))->ToElement();
  pMesh->InsertEndChild(TiXmlElement("camera"))->ToElement();

  // Write document
  std::string xmlPath = filePath;
  xmlPath += "world";
  if (!xmlWorldDoc.SaveFile(xmlPath.c_str()))
  {
    // error
    static char cMessage[1000];
    sprintf(cMessage, "The file '%s' could not be opened for writing.", xmlPath.c_str());
    MessageBox(NULL, cMessage, "Error exporting world file!", MB_ICONSTOP|MB_TASKMODAL|MB_OK);
  }

  return true;
}

void PnPTCCrystalSpaceExportPlugIn::ProcessTextures (CIPnPTCApplication01& App, CIPnPTCTerrain01 &Terrain, std::string texturePath)
{
  pnptc::CProgressBar ProgressBarTex(App, "Exporting Textures", Terrain.GetNumTextures());
  for (unsigned int t=0; t<Terrain.GetNumTextures(); ++t)
  {
    CIPnPTCTexture01* tex = Terrain.GetTexture(t);
    if(find(addedTex.begin(), addedTex.end(), string(tex->GetName())) != addedTex.end())
    {
      tex->SaveToFile(const_cast<char*>(string(texturePath + tex->GetName()).c_str()));
    }
    ProgressBarTex.IncrementPos();
  }
}

TiXmlElement* PnPTCCrystalSpaceExportPlugIn::CreateTerrainFact(TiXmlElement* pMeshFact, CIPnPTCTerrain01 &Terrain, CExportSettingsDlg &dlg)
{
  pMeshFact->SetAttribute("name", Terrain.GetName());
  {
    TiXmlElement* pPlugin = pMeshFact->InsertEndChild(TiXmlElement("plugin"))->ToElement();
    pPlugin->InsertEndChild(TiXmlText("crystalspace.mesh.loader.factory.terrain2"));

    TiXmlElement* pParams = pMeshFact->InsertEndChild(TiXmlElement("params"))->ToElement();
    {
      TiXmlElement* element = pParams->InsertEndChild(TiXmlElement("renderer"))->ToElement();
      element->InsertEndChild(TiXmlText("crystalspace.mesh.object.terrain2.bruteblockrenderer"));
      element = pParams->InsertEndChild(TiXmlElement("collider"))->ToElement();
      element->InsertEndChild(TiXmlText("crystalspace.mesh.object.terrain2.collider"));
      element = pParams->InsertEndChild(TiXmlElement("feeder"))->ToElement();
      element->InsertEndChild(TiXmlText("crystalspace.mesh.object.terrain2.threadeddatafeeder"));
      element = pParams->InsertEndChild(TiXmlElement("maxloadedcells"))->ToElement();
      element->InsertEndChild(TiXmlText("-1"));
      TiXmlElement* cells = pParams->InsertEndChild(TiXmlElement("cells"))->ToElement();
      {
        TiXmlElement* celldefault = cells->InsertEndChild(TiXmlElement("celldefault"))->ToElement();
        {
          float terrainHeight = Terrain.GetMaxHeight() - Terrain.GetMinHeight();
          float terrainHorizScale = Terrain.GetDetailHorizontalScaleFactor() / 2.0f;

          TiXmlElement* element2 = celldefault->InsertEndChild(TiXmlElement("gridsize"))->ToElement();
          element2->SetAttribute("width", dlg.m_CellSize+1);
          element2->SetAttribute("height", dlg.m_CellSize+1);
          element2 = celldefault->InsertEndChild(TiXmlElement("size"))->ToElement();
          element2->SetAttribute("x", (int)(dlg.m_fTerrainScale*dlg.m_CellSize*terrainHorizScale));
          element2->SetAttribute("y", (int)(dlg.m_fTerrainScale*10000));
          element2->SetAttribute("z", (int)(dlg.m_fTerrainScale*dlg.m_CellSize*terrainHorizScale));
        }
      }

      return cells;
    }
  }
}

bool PnPTCCrystalSpaceExportPlugIn::WriteMaterials(std::string &name, TiXmlElement* cell, TiXmlElement* pMaterials, CExportSettingsDlg &dlg,
                                                   CIPnPTCTerrain01 &Terrain, const char* filePath, TiXmlElement* pTextures)
{
  // We need to write the base material into the cell...
  TiXmlElement* element = cell->InsertEndChild(TiXmlElement("basematerial"))->ToElement();
  std::string mn = "basemap_" + name;
  element->InsertEndChild(TiXmlText(mn.c_str()));

  // Then we need to create the base material and insert it into the materials branch.
  // Begin by creating the material node and writing the name.
  TiXmlElement* material = pMaterials->InsertEndChild(TiXmlElement("material"))->ToElement();
  material->SetAttribute("name", mn.c_str ());

  // Set specular to 0.
  TiXmlElement* shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
  shadervar->SetAttribute("type", "vector3");
  shadervar->SetAttribute("name", "specular");
  shadervar->InsertEndChild(TiXmlText("0,0,0"));

  // Set the diffuse texture.
  mn += ".DDS";
  shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
  shadervar->SetAttribute("type", "texture");
  shadervar->SetAttribute("name", "tex diffuse");
  shadervar->InsertEndChild(TiXmlText(mn.c_str ()));
  AddTexture(pTextures, mn.c_str (), false, true);

  // We need to write the splat material into the cell...
  element = cell->InsertEndChild(TiXmlElement("alphasplatmaterial"))->ToElement();
  mn = "TerrainMat_" + name;
  element->InsertEndChild(TiXmlText(mn.c_str()));

  // Then we need to create the splat material and insert it into the materials branch.
  // Begin by creating the material node and writing the name.
  material = pMaterials->InsertEndChild(TiXmlElement("material"))->ToElement();
  material->SetAttribute("name", mn.c_str());

  // Now set the material shader.
  TiXmlElement* shader = material->InsertEndChild(TiXmlElement("shader"))->ToElement();
  shader->SetAttribute("type", "base");
  shader->InsertEndChild(TiXmlText("terrain_alphasplat"));

  // Set specular to 0 (perhaps support exporting specular maps later on).
  shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
  shadervar->SetAttribute("type", "vector3");
  shadervar->SetAttribute("name", "specular");
  shadervar->InsertEndChild(TiXmlText("0,0,0"));

  // Set the alpha scale + offset.
  shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
  shadervar->SetAttribute("type", "vector2");
  shadervar->SetAttribute("name", "alpha scaleoffset");

  float alphaScale = (float)dlg.m_CellSize/ (float)(dlg.m_CellSize + 1);
  float alphaOffset = 0.5f / (float)(dlg.m_CellSize + 1);
  char mT[26];
  sprintf(mT, "%1.10f,%1.10f", alphaScale, alphaOffset);
  shadervar->InsertEndChild(TiXmlText(mT));

  // Set the texture tiling.
  shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
  shadervar->SetAttribute("type", "vector2");
  shadervar->SetAttribute("name", "texture scale");

  int tileScale = dlg.m_CellSize/Terrain.GetTextureSize();
  sprintf(mT, "%d,%d", tileScale, tileScale);
  shadervar->InsertEndChild(TiXmlText(mT));

  // Next we need to specify the textures and alpha maps that we will use.
  // For now we can get this data by parsing the coverage map already generated.
  unsigned int alphaNum = 0;
  unsigned int diffuseNum = 0;
  std::string fPath = filePath;
  fPath += "alphamaps\\coveragemap_";
  fPath += name;
  fPath += ".xml";
  TiXmlDocument xmlAlphaDoc;
  xmlAlphaDoc.LoadFile(fPath.c_str());
  if(xmlAlphaDoc.Error())
  {
    // error
    static char cMessage[1000];
    sprintf(cMessage,"The file '%s' could not be opened for writing.", fPath.c_str());
    MessageBox(NULL,cMessage,"Error exporting sector data",MB_ICONSTOP|MB_TASKMODAL|MB_OK);
    return false;
  }
  TiXmlElement* coverage = xmlAlphaDoc.RootElement();
  if(coverage->LastChild("coveragemap"))
  {
    TiXmlElement* lastCoverage = coverage->LastChild("coveragemap")->ToElement();
    coverage = coverage->FirstChildElement("coveragemap");
    while (true)
    {
      if(3 == alphaNum)
      {
        // Reached shader limit. Break out and continue - not fatal.
        static char cMessage[1000];
        sprintf(cMessage,"Too many textures applied to the sector cell (%s) material. Try decreasing cell size or reducing the number of textures. Max of 12 allowed per cell.", name.c_str());
        MessageBox(NULL,cMessage,"Error exporting sector data.",MB_ICONSTOP|MB_TASKMODAL|MB_OK);
        break;
      }

      TiXmlElement* shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
      shadervar->SetAttribute("type", "texture");

      char alpha[16];
      sprintf(alpha, "tex alpha map %d", ++alphaNum);
      shadervar->SetAttribute("name", alpha);
      shadervar->InsertEndChild(TiXmlText(coverage->Attribute("alphamap_texture")));
      AddTexture(pTextures, coverage->Attribute("alphamap_texture"), true, false);

      TiXmlElement* alphamap = coverage->FirstChildElement("alphamap");
      TiXmlElement* lastAlphamap = coverage->LastChild("alphamap")->ToElement();
      while (true)
      {
        shadervar = material->InsertEndChild(TiXmlElement("shadervar"))->ToElement();
        shadervar->SetAttribute("type", "texture");

        char diffuse[15];
        sprintf(diffuse, "tex diffuse %d", ++diffuseNum);
        shadervar->SetAttribute("name", diffuse);
        shadervar->InsertEndChild(TiXmlText(alphamap->Attribute("detail_texture")));
        AddTexture(pTextures, alphamap->Attribute("detail_texture"), false, false);

        if(alphamap == lastAlphamap)
          break;

        alphamap = alphamap->NextSiblingElement("alphamap");
      }

      if(coverage == lastCoverage)
        break;

      coverage = coverage->NextSiblingElement("coveragemap");
    }
  }

  // Remove no longer needed xml files.
  DeleteFile(fPath.c_str());

  return true;
}

void PnPTCCrystalSpaceExportPlugIn::WriteFeeder (TiXmlElement* cell, std::string name,
                                                 unsigned int iPatchesPerSide,
                                                 unsigned int nSecX, unsigned int nSecY)
{
  TiXmlElement* element = cell->InsertEndChild(TiXmlElement("feederproperties"))->ToElement();
  {
    std::string rname = name;
    if(iPatchesPerSide == 1)
    {
      char n[12];
      sprintf(n,"%.5d_%.5d", nSecX, nSecY);
      rname = n;
    }

    // Heightmap
    TiXmlElement* param = element->InsertEndChild(TiXmlElement("param"))->ToElement();
    param->SetAttribute("name", "heightmap source");
    std::string hn = "heightmaps/" + rname + ".PNG";
    param->InsertEndChild(TiXmlText(hn.c_str()));

    // Normalmap
    param = element->InsertEndChild(TiXmlElement("param"))->ToElement();
    param->SetAttribute("name", "normalmap source");
    hn = "heightmaps/vnorm_" + rname + ".PNG";
    param->InsertEndChild(TiXmlText(hn.c_str()));
  }
}

bool PnPTCCrystalSpaceExportPlugIn::WriteHeightMap (std::string heightPath, unsigned int nSecX, unsigned int nSecY,
                                                    CIPnPTCApplication01& App, CIPnPTCSector01* pSector,
                                                    CIPnPTCTerrain01& Terrain, CExportSettingsDlg& dlg)
{
  // Init height map exporter.
  CHeightmapExporterBMP heightMapExporter;
  heightMapExporter.SetParameter("FileFormat", string("PNG"));
  heightMapExporter.SetParameter("ColorMode", 2);
  heightMapExporter.SetParameter("PatchSize", dlg.m_CellSize);
  heightMapExporter.SetParameter("FlipY", false);
  heightMapExporter.SetParameter("SizePlus1", true);

  std::string heightPathSpecific = heightPath;
  char h[27];
  sprintf(h,"%.5d_%.5d.PNG", nSecX, nSecY);
  heightPathSpecific += h;
  if(!heightMapExporter.WriteSector(App, *pSector, Terrain, heightPathSpecific))
    return false;

  return true;
}
