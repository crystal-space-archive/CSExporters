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
#include <csgeom/tri.h>
#include <csgeom/vector2.h>
#include <csgeom/vector3.h>
#include <csutil/csstring.h>
#include <csutil/hash.h>
#include <csutil/ref.h>
#include <iutil/document.h>

// Local
#include "crystalmax.h"
#include "genmeshexporter.h"

GenmeshExporter::GenmeshExporter (csRef<iDocumentNode> rootNode)
: rootNode (rootNode)
{
}

bool GenmeshExporter::ExportFactory(Mesh& mesh, Mtl& material, csString& errorString)
{
  MeshData meshData;

  if (!GatherMeshData (mesh, meshData, errorString))
    return false;

  if (!WriteMeshData (meshData, material, errorString))
    return false;

  return true;
}

bool GenmeshExporter::GatherMeshData (Mesh& mesh, MeshData& meshData, csString& errorString)
{
  // Set the vertex array size.
  meshData.asVertices.SetSize (mesh.getNumVerts ());

  // Check that the face normals are calculated.
  mesh.checkNormals (TRUE);

  // Calculate the vertex and index data for the mesh.
  for (int f = 0; f < mesh.getNumFaces (); ++f)
  {
    Face& sFace = mesh.faces[f];
    TVFace& sTVFace = mesh.tvFace[f];
    Point3& sFaceNormal = mesh.getFaceNormal (f);

    // Add the material index to the array of mesh materials.
    meshData.asMaterials.PushSmart (sFace.getMatID ());

    // Get the triangle indices structure for this submesh.
    Triangles& sTriangles = meshData.asSubmeshes.GetOrCreate (sFace.getMatID ());

    // The triangle for this face.
    Triangle sTriangle;

    // Iterate over each vertex.
    for (uint v = 0; v < 3; ++v)
    {
      DWORD uVertexNum = sFace.getVert (v);
      DWORD uTVNum = sTVFace.getTVert (v);

      // Get the vertex position data.
      Vertex& sVertex = meshData.asVertices[uVertexNum];
      if (!sVertex.bInit)
      {
        Point3& sVPos = mesh.getVert (uVertexNum);
        sVertex.sPosition = csVector3 (sVPos.x, sVPos.z, sVPos.y);
      }

      // Add the vertex normal contribution for this face.
      SmoothingGroup& sSmoothingGroup = sVertex.asSmoothingGroups.GetOrCreate (sFace.getSmGroup ());
      sSmoothingGroup.sNormal += csVector3 (sFaceNormal.x, sFaceNormal.z, sFaceNormal.y);

      // Record the texture vertex.
      UVVert& tVertex = mesh.getTVert (uTVNum);
      TexCoord sTexCoord (csVector2 (tVertex.x, 1.0f - tVertex.y));
      size_t uTCNum = sSmoothingGroup.asTexCoords.PushSmart (sTexCoord);

      // Get the triangle index.
      uint uIndexNum = v;
      if (!sFace.IsBackFacing ())
      {
        if (uIndexNum == 1)
          uIndexNum = 2;
        else if (uIndexNum == 2)
          uIndexNum = 1;
      }

      // Record the index data.
      Index& sIndex = sTriangle.asIndices[uIndexNum];
      sIndex.uVertexNum = uVertexNum;
      sIndex.uSmoothGroup = sFace.getSmGroup ();
      sIndex.uTexCoord = uTCNum;
    }

    sTriangles.Push (sTriangle);
  }

  // Normalise the vertex normals.
  for (size_t v = 0; v < meshData.asVertices.GetSize (); ++v)
  {
    Vertex& sVertex = meshData.asVertices[v];
    SmoothingGroups::GlobalIterator itr = sVertex.asSmoothingGroups.GetIterator();
    while(itr.HasNext())
    {
      SmoothingGroup& sSmoothingGroup = itr.Next ();
      sSmoothingGroup.sNormal.Normalize ();
    }
  }

  return true;
}

bool GenmeshExporter::WriteMeshData (MeshData& meshData, Mtl& material, csString& errorString)
{
  // Write out the renderbuffer header for vertex positions.
  csRef<iDocumentNode> psPositionsBuffer = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  psPositionsBuffer->SetValue ("renderbuffer");
  psPositionsBuffer->SetAttribute ("name", "position");
  psPositionsBuffer->SetAttribute ("checkelementcount", "no");
  psPositionsBuffer->SetAttributeAsInt ("components", 3);
  psPositionsBuffer->SetAttribute ("type", "float");

  // Write out the renderbuffer header for vertex normals.
  csRef<iDocumentNode> psNormalsBuffer = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  psNormalsBuffer->SetValue ("renderbuffer");
  psNormalsBuffer->SetAttribute ("name", "normal");
  psNormalsBuffer->SetAttributeAsInt ("components", 3);
  psNormalsBuffer->SetAttribute ("type", "float");

  // Write out the renderbuffer header for texture coordinates.
  csRef<iDocumentNode> psTexCoordsBuffer = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
  psTexCoordsBuffer->SetValue ("renderbuffer");
  psTexCoordsBuffer->SetAttribute ("name", "texture coordinate 0");
  psTexCoordsBuffer->SetAttributeAsInt ("components", 2);
  psTexCoordsBuffer->SetAttribute ("type", "float");

  // Used to track the current position in the renderbuffers.
  uint uBufferPos = 0;

  // Iterate over all the vertices and write the position, normal and texcoord data.
  for (size_t v = 0; v < meshData.asVertices.GetSize (); ++v)
  {
    Vertex& sVertex = meshData.asVertices[v];

    SmoothingGroups::GlobalIterator itr = sVertex.asSmoothingGroups.GetIterator();
    while (itr.HasNext ())
    {
      SmoothingGroup& sSmoothingGroup = itr.Next ();

      for (size_t tc = 0; tc < sSmoothingGroup.asTexCoords.GetSize (); ++tc)
      {
        csRef<iDocumentNode> element;
        csVector3& sPosition = sVertex.sPosition;
        csVector3& sNormal = sSmoothingGroup.sNormal;
        TexCoord& tVertex = sSmoothingGroup.asTexCoords[tc];

        element = psPositionsBuffer->CreateNodeBefore (CS_NODE_ELEMENT);
        element->SetValue ("e");
        element->SetAttributeAsFloat ("c0", sPosition.x);
        element->SetAttributeAsFloat ("c1", sPosition.y);
        element->SetAttributeAsFloat ("c2", sPosition.z);

        element = psNormalsBuffer->CreateNodeBefore (CS_NODE_ELEMENT);
        element->SetValue ("e");
        element->SetAttributeAsFloat ("c0", sNormal.x);
        element->SetAttributeAsFloat ("c1", sNormal.y);
        element->SetAttributeAsFloat ("c2", sNormal.z);

        element = psTexCoordsBuffer->CreateNodeBefore (CS_NODE_ELEMENT);
        element->SetValue ("e");
        element->SetAttributeAsFloat ("c0", tVertex.sTexCoord.x);
        element->SetAttributeAsFloat ("c1", tVertex.sTexCoord.y);

        tVertex.uIndexBufferPos = uBufferPos++;
      }
    }
  }

  for (size_t m = 0; m < meshData.asMaterials.GetSize (); ++m)
  {
    // Write out the submesh header.
    csRef<iDocumentNode> submesh = rootNode->CreateNodeBefore (CS_NODE_ELEMENT);
    submesh->SetValue ("submesh");

    // Write out the material.
    csRef<iDocumentNode> smMat = submesh->CreateNodeBefore (CS_NODE_ELEMENT);
    smMat->SetValue ("material");
    smMat = smMat->CreateNodeBefore (CS_NODE_TEXT);

    // Check for a multi-material.
    Mtl* subMaterial = &material;
    if (material.ClassID () == Class_ID (MULTI_CLASS_ID, 0))
    {
      // Get the submaterial for this submesh.
      subMaterial = material.GetSubMtl (meshData.asMaterials[m]);
    }

    // Check for a standard material, else unsupported material type.
    if (subMaterial->ClassID () != Class_ID (DMTL_CLASS_ID, 0))
    {
      errorString = "Unsupported material type!\n";
      return false;
    }

    // Set the material name.
    smMat->SetValue (subMaterial->GetName ());

    // Write out the indexbuffer header.
    csRef<iDocumentNode> indexbuffer = submesh->CreateNodeBefore (CS_NODE_ELEMENT);
    indexbuffer->SetValue ("indexbuffer");
    indexbuffer->SetAttributeAsInt ("components", 1);
    indexbuffer->SetAttribute ("type", "uint");
    indexbuffer->SetAttribute ("indices", "yes");

    Triangles smIndices = meshData.asSubmeshes.Get (meshData.asMaterials[m], Triangles ());
    for (size_t i = 0; i < smIndices.GetSize (); ++i)
    {
      // Iterate over the triangle indices.
      for (size_t v = 0; v < 3; ++v)
      {
        Index& sIndex = smIndices[i].asIndices[v];

        // Find the renderbuffer position for this index.
        Vertex& sVertex = meshData.asVertices[sIndex.uVertexNum];
        SmoothingGroup& sSmoothingGroup = sVertex.asSmoothingGroups.GetOrCreate (sIndex.uSmoothGroup);
        TexCoord& sTexCoord = sSmoothingGroup.asTexCoords[sIndex.uTexCoord];

        // Write it out.
        csRef<iDocumentNode> element = indexbuffer->CreateNodeBefore (CS_NODE_ELEMENT);
        element->SetValue ("e");
        element->SetAttributeAsInt ("c0", sTexCoord.uIndexBufferPos);
      }
    }

    /**
     * If the material is double-sided, write out the indices again,
     * reversing the winding order.
     */
    StdMat* std = (StdMat*)subMaterial;
    if (std->GetTwoSided ())
    {
      for (size_t i = 0; i < smIndices.GetSize (); ++i)
      {
        // Iterate over the triangle indices.
        for (size_t v = 0; v < 3; ++v)
        {
          // Reverse the winding order.
          size_t uVertex;
          switch (v)
          {
          case 1:
            {
              uVertex = 2;
              break;
            }
          case 2:
            {
              uVertex = 1;
              break;
            }
          default:
            {
              uVertex = 0;
              break;
            }
          }

          // Get the index.
          Index& sIndex = smIndices[i].asIndices[uVertex];

          // Find the renderbuffer position for this index.
          Vertex& sVertex = meshData.asVertices[sIndex.uVertexNum];
          SmoothingGroup& sSmoothingGroup = sVertex.asSmoothingGroups.GetOrCreate (sIndex.uSmoothGroup);
          TexCoord& sTexCoord = sSmoothingGroup.asTexCoords[sIndex.uTexCoord];

          // Write it out.
          csRef<iDocumentNode> element = indexbuffer->CreateNodeBefore (CS_NODE_ELEMENT);
          element->SetValue ("e");
          element->SetAttributeAsInt ("c0", sTexCoord.uIndexBufferPos);
        }
      }
    }
  }

  return true;
}
