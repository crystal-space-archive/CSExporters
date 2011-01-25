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

#ifndef __GENMESH_EXPORTER_H__
#define __GENMESH_EXPORTER_H__

class INode;
struct iDocumentNode;

class GenmeshExporter
{
private:
  /* The mesh data root node */
  csRef<iDocumentNode> rootNode;

  struct TexCoord
  {
    csVector2 sTexCoord;
    uint uIndexBufferPos;

    TexCoord (csVector2 sTexCoord)
      : sTexCoord (sTexCoord)
    {
    }

    bool operator == (const TexCoord& other)
    {
      return sTexCoord == other.sTexCoord;
    }
  };

  struct SmoothingGroup
  {
    csVector3 sNormal;
    csArray<TexCoord> asTexCoords;

    SmoothingGroup () : sNormal (0, 0, 0) {}
  };

  typedef csHash<SmoothingGroup, unsigned int> SmoothingGroups;

  struct Vertex
  {
    bool bInit;
    csVector3 sPosition;
    SmoothingGroups asSmoothingGroups;

    Vertex () : bInit (false) {}
  };

  struct Index
  {
    uint uVertexNum;
    uint uSmoothGroup;
    size_t uTexCoord;
  };

  struct Triangle
  {
    Index asIndices[3];
  };

  typedef csArray<Triangle> Triangles;
  typedef csHash<Triangles, MtlID> Submeshes;

  struct MeshData
  {
    csArray<Vertex> asVertices;
    csArray<MtlID> asMaterials;
    Submeshes asSubmeshes;
  };

protected:
  bool GatherMeshData (Mesh& mesh, MeshData& meshData, csString& errorString);
  bool WriteMeshData (MeshData& meshData, Mtl& material, csString& errorString);

public:
  GenmeshExporter (csRef<iDocumentNode> rootNode);

  bool ExportFactory (Mesh& mesh, Mtl& material, csString& errorString);
};

#endif // __GENMESH_EXPORTER_H__
