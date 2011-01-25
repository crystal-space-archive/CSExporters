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

#ifndef __MATERIAL_EXPORTER_H__
#define __MATERIAL_EXPORTER_H__

class INode;
class TexMap;
struct iDocumentNode;

class MaterialExporter
{
public:
  MaterialExporter (csRef<iDocumentNode> rootNode, const char* textureDir);

  bool AddMaterial (INode& iNode, csString& errorString);

  bool ExportMaterials (csString& errorString);

protected:
  bool ExportMaterial (Mtl& material, csString& errorString);

private:
  csString textureDir;
  csRef<iDocumentNode> texturesRoot;
  csRef<iDocumentNode> shadersRoot;
  csRef<iDocumentNode> materialsRoot;

  // Material flags.
  enum MaterialFlag
  {
    NONE = 0,
    BINALPHA = (1 << 0),
    NORMALMAP = (1 << 1),
    HEIGHTMAP = (1 << 2)
  };

  struct TextureDefinition
  {
    Texmap* texture;
    unsigned int textureFlags;

    bool operator == (const TextureDefinition& other)
    {
      return (texture == other.texture) && (textureFlags == other.textureFlags);
    }

    TextureDefinition (Texmap* texture, unsigned int textureFlags = 0)
      : texture (texture), textureFlags (textureFlags)
    {
    }
  };

  // Array of texture pointers.
  csArray<TextureDefinition> textures;

  // Array of shaders.
  csStringArray shaders;

  // Array of material pointers.
  csArray<Mtl*> materials;
};

#endif // __MATERIAL_EXPORTER_H__
