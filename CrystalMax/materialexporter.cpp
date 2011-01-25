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
#include <max.h>
#include <stdmat.h>

// Crystal Space libs.
#include <cssysdef.h>
#include <csutil/csstring.h>
#include <csutil/hash.h>
#include <csutil/stringarray.h>
#include <csutil/ref.h>
#include <iutil/document.h>

// Local
#include "crystalmax.h"
#include "materialexporter.h"

MaterialExporter::MaterialExporter(csRef<iDocumentNode> rootNode, const char* textureDir)
: textureDir (textureDir)
{
  texturesRoot = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  texturesRoot->SetValue ("textures");

  shadersRoot = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  shadersRoot->SetValue ("shaders");

  materialsRoot = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  materialsRoot->SetValue ("materials");
}

bool MaterialExporter::AddMaterial (INode& iNode, csString& errorString)
{
  Mtl* mat = iNode.GetMtl ();
  
  if (!mat)
  {
    errorString = "Invalid material!\n";
    return false;
  }

  materials.PushSmart (mat);
  return true;
}

bool MaterialExporter::ExportMaterials (csString& errorString)
{
  for (size_t m = 0; m < materials.GetSize (); ++m)
  {
    if (materials[m]->ClassID () == Class_ID (MULTI_CLASS_ID, 0))
    {
      for (int sm = 0; sm < materials[m]->NumSubMtls (); ++sm)
      {
        if (!ExportMaterial (*materials[m]->GetSubMtl(sm), errorString))
          return false;
      }
    }
    else if (materials[m]->ClassID () == Class_ID (DMTL_CLASS_ID, 0))
    {
      if (!ExportMaterial (*materials[m], errorString))
        return false;
    }
    else
    {
      errorString = "Unsupported material type!\n";
      return false;
    }
  }

  // Export shaders for these materials.
  for (size_t s = 0; s < shaders.GetSize (); ++s)
  {
    csRef<iDocumentNode> shader = shadersRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shader->SetValue ("shader");
    shader = shader->CreateNodeBefore (CS_NODE_ELEMENT);
    shader->SetValue ("file");
    shader = shader->CreateNodeBefore (CS_NODE_TEXT);
    shader->SetValue (shaders[s]);
  }

  // Export the textures for these materials.
  for (size_t t = 0; t < textures.GetSize (); ++t)
  {
    csRef<iDocumentNode> texture = texturesRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    texture->SetValue ("texture");
    texture->SetAttribute ("name", textures[t].texture->GetName ());

    if (textures[t].texture->ClassID() == Class_ID(BMTEX_CLASS_ID, 0))
    {
      BitmapTex* bmpTex = (BitmapTex*)textures[t].texture;
      csString texturePath = bmpTex->GetMapName ();
      texturePath = "textures/" + texturePath.Slice (texturePath.FindLast ('\\') + 1);

      csRef<iDocumentNode> file = texture->CreateNodeBefore (CS_NODE_ELEMENT);
      file->SetValue ("file");
      file = file->CreateNodeBefore (CS_NODE_TEXT);
      file->SetValue (texturePath);

      // Copy the texture to the textures subdirectory.
      texturePath = bmpTex->GetMapName ();
      if (!CopyFile (bmpTex->GetMapName (), textureDir + texturePath.Slice (texturePath.FindLast ('\\') + 1), FALSE))
      {
        errorString.Format ("Error exporting texture '%s'!\nCould not find image '%s'!\n",
          textures[t].texture->GetName (), bmpTex->GetMapName ());
        return false;
      }

      if (textures[t].textureFlags & BINALPHA)
      {
        csRef<iDocumentNode> alpha = texture->CreateNodeBefore (CS_NODE_ELEMENT);
        alpha->SetValue ("alpha");
        alpha = alpha->CreateNodeBefore (CS_NODE_ELEMENT);
        alpha->SetValue ("binary");
      }
      else if (textures[t].textureFlags & NORMALMAP)
      {
        csRef<iDocumentNode> className = texture->CreateNodeBefore (CS_NODE_ELEMENT);
        className->SetValue ("class");
        className = file->CreateNodeBefore (CS_NODE_TEXT);
        className->SetValue ("normalmap");
      }
      else if (textures[t].textureFlags & HEIGHTMAP)
      {
        csRef<iDocumentNode> className = texture->CreateNodeBefore (CS_NODE_ELEMENT);
        className->SetValue ("class");
        className = file->CreateNodeBefore (CS_NODE_TEXT);
        className->SetValue ("heightmap");
      }
    }
    else
    {
      errorString.Format ("Invalid texture '%s'!\nTextures must be bitmaps!\n",
        textures[t].texture->GetName ());
      return false;
    }
  }

  return true;
}

bool MaterialExporter::ExportMaterial (Mtl& material, csString& errorString)
{
  if (material.ClassID () != Class_ID (DMTL_CLASS_ID, 0))
  {
    errorString = "Multi-materials must only contain standard materials!\n";
    return false;
  }

  csRef<iDocumentNode> materialRoot = materialsRoot->CreateNodeBefore (CS_NODE_ELEMENT);
  materialRoot->SetValue ("material");
  materialRoot->SetAttribute ("name", material.GetName ());

  StdMat& stdMat = (StdMat&)material;

  // Export the diffuse map.
  Texmap* texMap = stdMat.GetSubTexmap (ID_DI);
  if (stdMat.MapEnabled (ID_DI) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex diffuse");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());

    // If opacity is enabled, we're dealing with alpha.
    unsigned int materialFlags = 0;
    if (stdMat.MapEnabled (ID_OP))
    {
      // Don't write to the zbuffer when doing occlusion query rendering.
      csRef<iDocumentNode> shader = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      shader->SetValue ("shader");
      shader->SetAttribute ("type", "oc_depthwrite");
      shader = shader->CreateNodeBefore (CS_NODE_TEXT);
      shader->SetValue ("*null");

      // Check if the opacity map is the diffuse map - binary alpha.
      if (stdMat.GetSubTexmap (ID_OP) == texMap)
      {
        materialFlags |= BINALPHA;

        const char* shaderName = "/shader/lighting/lighting_default_binalpha.xml";
        if (shaders.Contains (shaderName) == csArrayItemNotFound)
        {
          shaders.Push (shaderName);
        }

        csRef<iDocumentNode> shader = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
        shader->SetValue ("shader");
        shader->SetAttribute ("type", "base");
        shader = shader->CreateNodeBefore (CS_NODE_TEXT);
        shader->SetValue ("lighting_default_binalpha");

        shader = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
        shader->SetValue ("shader");
        shader->SetAttribute ("type", "diffuse");
        shader = shader->CreateNodeBefore (CS_NODE_TEXT);
        shader->SetValue ("lighting_default_binalpha");
      }
    }

    textures.PushSmart (TextureDefinition (texMap, materialFlags));
  }

  // Export the normal map.
  texMap = stdMat.GetSubTexmap (ID_BU);
  if (stdMat.MapEnabled (ID_BU) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex normal compressed");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());
    textures.PushSmart (TextureDefinition (texMap, NORMALMAP));
  }

  // Export the displacement (height) map.
  texMap = stdMat.GetSubTexmap (ID_DP);
  if (stdMat.MapEnabled (ID_DP) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex height");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());
    textures.PushSmart (TextureDefinition (texMap, HEIGHTMAP));
  }

  // Export the specular map.
  texMap = stdMat.GetSubTexmap (ID_SP);
  if (stdMat.MapEnabled (ID_SP) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex specular");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());
    textures.PushSmart (TextureDefinition (texMap));
  }
  else if (!stdMat.MapEnabled (ID_SP))
  {
    // Set the specular level to 0.
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "specular");
    shaderVar->SetAttribute ("type", "vector3");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue ("0,0,0");
  }

  // Export the SI (glow) map.
  texMap = stdMat.GetSubTexmap (ID_SI);
  if (stdMat.MapEnabled (ID_SI) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex glow");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());
    textures.PushSmart (TextureDefinition (texMap));
  }

  // Export the ambient (ambient occlusion) map.
  texMap = stdMat.GetSubTexmap (ID_AM);
  if (stdMat.MapEnabled (ID_AM) && texMap)
  {
    csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shaderVar->SetValue ("shadervar");
    shaderVar->SetAttribute ("name", "tex ambient occlusion");
    shaderVar->SetAttribute ("type", "texture");
    shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
    shaderVar->SetValue (texMap->GetName ());
    textures.PushSmart (TextureDefinition (texMap));
  }

  // Check for enabled reflections.
  if (stdMat.MapEnabled (ID_RL))
  {
    const char* shaderName = "/shader/reflect/water_plane.xml";
    if (shaders.Contains (shaderName) == csArrayItemNotFound)
    {
      shaders.Push (shaderName);
    }

    csRef<iDocumentNode> shader = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shader->SetValue ("shader");
    shader->SetAttribute ("type", "standard");
    shader = shader->CreateNodeBefore (CS_NODE_TEXT);
    shader->SetValue ("reflect_water_plane");

    shader = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    shader->SetValue ("shader");
    shader->SetAttribute ("type", "diffuse");
    shader = shader->CreateNodeBefore (CS_NODE_TEXT);
    shader->SetValue ("reflect_water_plane");

    texMap = stdMat.GetSubTexmap (ID_RL);
    if (texMap)
    {
      csRef<iDocumentNode> shaderVar = materialRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      shaderVar->SetValue ("shadervar");
      shaderVar->SetAttribute ("name", "tex environment");
      shaderVar->SetAttribute ("type", "texture");
      shaderVar = shaderVar->CreateNodeBefore (CS_NODE_TEXT);
      shaderVar->SetValue (texMap->GetName ());
      textures.PushSmart (TextureDefinition (texMap));
    }
  }

  return true;
}
