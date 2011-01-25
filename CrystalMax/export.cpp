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
#include "dummy.h"

// Crystal Space libs.
#include <cssysdef.h>
#include <cstool/initapp.h>
#include <csutil/csstring.h>
#include <csutil/scfstr.h>
#include <csutil/stringarray.h>
#include <csutil/xmltiny.h>
#include <iutil/document.h>
#include <iutil/vfs.h>

#include "crystalmax.h"
#include "crystalmeshhelper.h"
#include "crystalsectorhelper.h"
#include "export.h"
#include "materialexporter.h"
#include "meshexporter.h"
#include "resource.h"

CS_DECLARE_STATIC_VARIABLE_REGISTRATION (csStaticVarCleanup_csutil);
CS_DEFINE_STATIC_VARIABLE_REGISTRATION (csStaticVarCleanup_csutil);
CS_IMPLEMENT_STATIC_VARIABLE_REGISTRATION (csStaticVarCleanup_csutil);

Exporter::Exporter (const char* path, Interface* iface)
: filePath (path), iface (iface)
{
  // Make any required subdirectories.
  texturePath = filePath.Slice (0, filePath.FindLast ('\\') + 1) + "textures\\";
  mkdir (texturePath);
}

bool Exporter::Export (WORD type)
{
  csRef<iDocumentSystem> docSys;
  docSys.AttachNew (new csTinyDocumentSystem ());

  csRef<iDocument> doc = docSys->CreateDocument ();
  csRef<iDocumentNode> root = doc->CreateRoot ();

  switch(type)
  {
  case EXPORT_WORLD:
    {
      if (!ExportToWorld (root))
        return false;

      break;
    }
  case EXPORT_LIBRARY:
    {
      if (!ExportToLibrary (root))
        return false;

      break;
    }
  }

  iString* output = new scfString;

  const char* error = doc->Write (output);
  if (error)
  {
    DebugPrint ("%u\n", error);
    return false;
  }

  // Write file to disk
  FILE* outfile = fopen (filePath, "w");
  if (!outfile)
  {    
    DebugPrint ("Couldn't open output file '%s'!\n", filePath.GetData ());
    return false;
  }
  else
  {
    const size_t length = output->Length ();
    const size_t res = fwrite (output->GetData(), 1, length, outfile);
    const int errcode = errno;
    fclose (outfile);
    if (res != length)
    {
      DebugPrint ("Could only write %zu of %zu bytes for %s (errno = %d)!\n",
        res, length, filePath.GetData (), errcode);
      return false;
    }
  }

  return true;
}

bool Exporter::ExportToWorld (iDocumentNode* root)
{
  // World node.
  csRef<iDocumentNode> worldNode = root->CreateNodeBefore (CS_NODE_ELEMENT);
  worldNode->SetValue ("world");

  // Construct the meshfact and material exporters.
  MeshExporter meshExporter (worldNode);
  MaterialExporter materialExporter (worldNode, texturePath);

  // Iterate over the sectors...
  for (int n = 0; n < iface->GetRootNode ()->NumberOfChildren (); ++n)
  {
    INode* iNode = iface->GetRootNode ()->GetChildNode (n);
    
    if (iNode->GetObjectRef ()->ClassID () == CSSectorHelperClassID)
    {
      // Export child node data.
      for (int c = 0; c < iNode->NumberOfChildren (); ++c)
      {
        if (!ExportNodeData (iNode->GetChildNode (c), meshExporter, materialExporter))
          return false;
      }

      // Get the sector object.
      CSSectorHelper* csSectorHelper = static_cast<CSSectorHelper*> (iNode->GetObjectRef ());

      // Set the sector header.
      csRef<iDocumentNode> sectorNode = worldNode->CreateNodeBefore (CS_NODE_ELEMENT);
      sectorNode->SetValue ("sector");
      sectorNode->SetAttribute ("name", iNode->GetName ());

      // Output the sector ambient.
      Point3& sectorAmbient = csSectorHelper->GetAmbient (CrystalMax::GetTime ());
      csRef<iDocumentNode> sectorAmbientNode = sectorNode->CreateNodeBefore (CS_NODE_ELEMENT);
      sectorAmbientNode->SetValue ("ambient");
      sectorAmbientNode->SetAttributeAsFloat ("red", sectorAmbient.x);
      sectorAmbientNode->SetAttributeAsFloat ("green", sectorAmbient.y);
      sectorAmbientNode->SetAttributeAsFloat ("blue", sectorAmbient.z);

      // Export child node objects.
      for (int c = 0; c < iNode->NumberOfChildren (); ++c)
      {
        if (!ExportNodeObjects (sectorNode, iNode->GetChildNode (c), meshExporter, materialExporter))
          return false;
      }
    }
    //else if (iNode)
    {
      // Camera
    }
  }

  return true;
}

bool Exporter::ExportToLibrary (iDocumentNode* root)
{
  // Create the library header.
  csRef<iDocumentNode> libraryNode = root->CreateNodeBefore (CS_NODE_ELEMENT);
  libraryNode->SetValue ("library");

  // Export all selected nodes into the library.
  MeshExporter meshExporter (libraryNode);
  MaterialExporter materialExporter (libraryNode, texturePath);
  for (int n = 0; n < iface->GetSelNodeCount (); ++n)
  {
    if (!ExportNodeData (iface->GetSelNode (n), meshExporter, materialExporter))
      return false;
  }

  csString errorString;
  if (!materialExporter.ExportMaterials (errorString))
  {
    csString message;
    message.AppendFmt ("ExportMaterials failed:\n%s", errorString.GetData ());

    MessageBox (CrystalMax::GetCrystalMax ()->GetHWND (), message, "Exporting failed!", MB_OK);
    return false;
  }

  return true;
}

bool Exporter::ExportNodeData (INode* iNode, MeshExporter& meshExporter, MaterialExporter& materialExporter)
{
  DebugPrint ("Processing node data: '%s'\n", iNode->GetName ());

  // Skip portals.
  BOOL isPortal;
  if (iNode->GetUserPropBool ("PORTAL", isPortal) && isPortal)
    return true;

  // We only want to process mesh helpers.
  if (iNode->GetObjectRef ()->ClassID () != CSMeshHelperClassID)
  {
    // Silently ignore other types.
    return true;
  }

  // Check parentage.
  while (!iNode->GetParentNode ()->IsRootNode () &&
         iNode->GetParentNode ()->GetObjectRef ()->ClassID () == CSMeshHelperClassID)
  {
    // 'Fix' the problem by exporting the parent.
    iNode = iNode->GetParentNode ();
  }

  // Export the factory.
  csString errorString;
  if (!meshExporter.ExportFactory (*iNode, errorString))
  {
    csString message;
    message.AppendFmt ("ExportFactory of object '%s' failed:\n%s", iNode->GetName (), errorString.GetData ());

    MessageBox (CrystalMax::GetCrystalMax ()->GetHWND (), message, "Exporting failed!", MB_OK);
    return false;
  }

  // Add the node materials for processing.
  return ExportMeshMaterials (materialExporter, iNode);
}

bool Exporter::ExportNodeObjects (iDocumentNode* sectorRoot, INode* iNode,
                                  MeshExporter& meshExporter, MaterialExporter& materialExporter)
{
  DebugPrint ("Processing node objects: '%s'\n", iNode->GetName ());

  // Handle portals
  BOOL isPortal;
  if (iNode->GetUserPropBool ("PORTAL", isPortal) && isPortal)
  {
    // Write out the basic portal structure.
    csRef<iDocumentNode> portalsRoot = sectorRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    portalsRoot->SetValue ("portals");
    portalsRoot->SetAttribute ("name", iNode->GetName ());
    csRef<iDocumentNode> portalRoot = portalsRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    portalRoot->SetValue ("portal");
    portalRoot->SetAttribute ("name", iNode->GetName ());
    return true; 
  }

  // We only want to process geometry.
  if (iNode->GetObjectRef ()->ClassID () != CSMeshHelperClassID)
  {
    csString message;
    message.AppendFmt ("Skipping unknown object '%s'.\n", iNode->GetName ());
    MessageBox (CrystalMax::GetCrystalMax ()->GetHWND (), message, "Invalid object type!", MB_OK);
    return true;
  }

  csString errorString;
  if (!meshExporter.ExportObjects (sectorRoot, *iNode, errorString))
  {
    csString message;
    message.AppendFmt ("ExportObjects of factory '%s' failed:\n%s", iNode->GetName (), errorString.GetData ());

    MessageBox (CrystalMax::GetCrystalMax ()->GetHWND (), message, "Exporting failed!", MB_OK);
    return false;
  }

  return true;
}

bool Exporter::ExportMeshMaterials (MaterialExporter& materialExporter, INode* iNode)
{
  for (int c = 0; c < iNode->NumberOfChildren (); ++c)
  {
    INode* meshobj = iNode->GetChildNode (c);

    // Recurse into groups and mesh helper objects.
    csString errorString;
    if (meshobj->IsGroupHead () || meshobj->GetObjectRef ()->ClassID () == CSMeshHelperClassID)
    {
      if (!ExportMeshMaterials (materialExporter, meshobj))
        return false;
    }
    // Add the object material for processing.
    else if (!materialExporter.AddMaterial (*meshobj, errorString))
    {
      csString message;
      message.AppendFmt ("AddMaterial of object '%s' failed:\n%s", meshobj->GetName (), errorString.GetData ());

      MessageBox (CrystalMax::GetCrystalMax ()->GetHWND (), message, "Exporting failed!", MB_OK);
      return false;
    }
  }

  return true;
}
