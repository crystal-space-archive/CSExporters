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
#include <csgeom/box.h>
#include <csgeom/tri.h>
#include <csgeom/vector2.h>
#include <csgeom/vector3.h>
#include <csutil/csstring.h>
#include <csutil/hash.h>
#include <csutil/ref.h>
#include <csutil/stringarray.h>
#include <iutil/document.h>

// Local
#include "crystalmax.h"
#include "crystalmeshhelper.h"
#include "genmeshexporter.h"
#include "maxutils.h"
#include "meshexporter.h"

const char* MeshExporter::MeshFactPluginString[MeshExporter::NUM_MESH_PLUGINS] =
{
  "Invalid",
  "crystalspace.mesh.loader.factory.genmesh"
};

const char* MeshExporter::MeshObjPluginString[MeshExporter::NUM_MESH_PLUGINS] =
{
  "Invalid",
  "crystalspace.mesh.loader.genmesh"
};

MeshExporter::MeshExporter (csRef<iDocumentNode> meshesRoot)
: meshesRoot (meshesRoot)
{
}

bool MeshExporter::ExportFactory(INode& iNode, csString& errorString)
{
  // Only export factories which haven't already been exported.
  if (exportedFactories.Contains (iNode.GetName ()) != csArrayItemNotFound)
    return true;

  /**
   * A valid mesh hierarchy consists of;
   *   A factory 'group' containing zero or more objects.
   *   Zero or more objects which represent the instances of the factory.
   *   Zero or more CSMeshHelper objects which in turn contain zero or more
   *     objects which represent the instances of the factory.
   */

  // Find the factory group.
  INode* factoryGroup = NULL;
  for (int c = 0; c < iNode.NumberOfChildren (); ++c)
  {
    if (iNode.GetChildNode (c)->IsGroupHead ())
    {
      if (factoryGroup != NULL)
      {
        errorString = "Only one factory group can be present in a mesh factory!\n";
        return false;
      }
      
      factoryGroup = iNode.GetChildNode (c);
    }
  }

  // Error if there's no factory group.
  if (factoryGroup == NULL)
  {
    errorString = "No valid factory group exists!\n";
    return false;
  }

  // Check that all children are valid.
  for (int c = 0; c < iNode.NumberOfChildren (); ++c)
  {
    // Compare against the first member of the factory group.
    if (!MeshChildIsValid (*iNode.GetChildNode (c), *factoryGroup->GetChildNode (0), errorString))
      return false;
  }

  // Write out the basic meshfact structure.
  csRef<iDocumentNode> meshRoot = meshesRoot->CreateNodeBefore (CS_NODE_ELEMENT);
  meshRoot->SetValue ("meshfact");
  meshRoot->SetAttribute ("name", iNode.GetName ());
  exportedFactories.Push (iNode.GetName ());

  // Get the mesh helper object.
  CSMeshHelper* csMeshHelper = static_cast<CSMeshHelper*> (iNode.GetObjectRef ());

  // Write out the geometry from the first factory child.
  INode* factoryNode = factoryGroup->GetChildNode (0);

  // Attempt to convert the geometry into a triangle object.
  TriObjectHolder triObjHolder;
  TriObject* triObject = triObjHolder.GetTriObject (*factoryNode);
  if (!triObject)
  {
    errorString = "Only triangle objects may be exported in a library!\n";
    return false;
  }

  // Check the material data for this node.
  if (!factoryNode->GetMtl ())
  {
    errorString = "Invalid material set on this object!\n";
    return false;
  }

  // Get the mesh data.
  Mesh& meshData = triObject->GetMesh ();

  // Check for instancing.
  bool useInstancing = factoryGroup->NumberOfChildren () > 1;
  if (useInstancing)
  {
    meshRoot = meshRoot->CreateNodeBefore (CS_NODE_ELEMENT);
    meshRoot->SetValue ("meshfact");
    meshRoot->SetAttribute ("name", csString (iNode.GetName ()) + "-instance");
  }

  // Select the mesh plugin and write out the plugin node.
  MeshPlugin plugin = DetectPlugin (meshRoot, true, meshData);
  if (plugin == INVALID_PLUGIN)
  {
    errorString = "Unable to detect a mesh plugin for this object!\n";
    return false;
  }

  // Write out the mesh parameters.
  csRef<iDocumentNode> paramsRoot = meshRoot->CreateNodeBefore (CS_NODE_ELEMENT);
  paramsRoot->SetValue ("params");

  if (plugin == GENMESH)
  {
    GenmeshExporter genmeshExporter (paramsRoot);
    if (!genmeshExporter.ExportFactory (meshData, *factoryNode->GetMtl (), errorString))
    {
      return false;
    }
  }

  if (useInstancing)
  {
    csBox3 combinedBBox;
    csRef<iDocumentNode> instancesRoot = meshRoot->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
    instancesRoot->SetValue ("instances");

    // Write out the instance transforms for each child.
    for (int c = 0; c < factoryGroup->NumberOfChildren (); ++c)
    {
      csRef<iDocumentNode> instanceRoot = instancesRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      instanceRoot->SetValue ("instance");

      // Get the Yaw, Pitch and Roll angles.
      float yaw, pitch, roll;
      Matrix3& m = factoryGroup->GetChildNode (c)->GetObjectTM (CrystalMax::GetTime ());
      m.GetYawPitchRoll (&yaw, &pitch, &roll);

      // Export these angles.
      csRef<iDocumentNode> matrix = instanceRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      matrix->SetValue ("matrix");
      matrix = matrix->CreateNodeBefore (CS_NODE_ELEMENT);
      matrix->SetValue ("rotx");
      matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
      matrix->SetValueAsFloat (pitch);
      matrix = matrix->GetParent ()->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
      matrix->SetValue ("roty");
      matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
      matrix->SetValueAsFloat (yaw);
      matrix = matrix->GetParent ()->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
      matrix->SetValue ("rotz");
      matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
      matrix->SetValueAsFloat (roll);

      // Print out the vector translation.
      const Point3& position = m.GetTrans ();
      csRef<iDocumentNode> positionNode = instanceRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      positionNode->SetValue ("v");
      positionNode->SetAttributeAsFloat ("x", position.x);
      positionNode->SetAttributeAsFloat ("y", position.z);
      positionNode->SetAttributeAsFloat ("z", position.y);

      // Update the bounding box.
      Box3& bbox = meshData.getBoundingBox (&m);
      combinedBBox.AddBoundingVertex (bbox.pmin.x, bbox.pmin.z, bbox.pmin.y);
      combinedBBox.AddBoundingVertex (bbox.pmax.x, bbox.pmax.z, bbox.pmax.y);
    }

    csRef<iDocumentNode> bboxNode = instancesRoot->GetParent()->CreateNodeBefore (CS_NODE_ELEMENT);
    bboxNode->SetValue ("bbox");
    bboxNode = bboxNode->CreateNodeBefore (CS_NODE_ELEMENT);
    bboxNode->SetValue ("v");
    bboxNode->SetAttributeAsFloat ("x", combinedBBox.MinX ());
    bboxNode->SetAttributeAsFloat ("y", combinedBBox.MinY ());
    bboxNode->SetAttributeAsFloat ("z", combinedBBox.MinZ ());
    bboxNode = bboxNode->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
    bboxNode->SetValue ("v");
    bboxNode->SetAttributeAsFloat ("x", combinedBBox.MaxX ());
    bboxNode->SetAttributeAsFloat ("y", combinedBBox.MaxY ());
    bboxNode->SetAttributeAsFloat ("z", combinedBBox.MaxZ ());
  }

  return true;
}

bool MeshExporter::ExportObjects (iDocumentNode* sectorRoot, INode& iNode, csString& errorString)
{
  // Get the mesh helper object.
  CSMeshHelper* csMeshHelper = static_cast<CSMeshHelper*> (iNode.GetObjectRef ());
  
  // Get the mesh type (default, static or instanced).
  MeshType meshType = csMeshHelper->GetType (CrystalMax::GetTime ());

  // If the mesh type is 'default', attempt to use a parent meshtype - else use static.
  INode* parentNode = iNode.GetParentNode ();
  while (meshType == DEFAULT_MESH)
  {
    if (parentNode->IsRootNode () ||
        parentNode->GetObjectRef ()->ClassID () != CSMeshHelperClassID)
    {
      meshType = STATIC_MESH;
      break;
    }

    CSMeshHelper* csParentMeshHelper = static_cast<CSMeshHelper*> (parentNode->GetObjectRef ());
    meshType = csParentMeshHelper->GetType (CrystalMax::GetTime ());
    parentNode = parentNode->GetParentNode ();
  }

  // Holds the meshobj root node.
  csRef<iDocumentNode> meshRoot;

  // Write out the meshobj data for each child.
  for (int c = 0; c < iNode.NumberOfChildren (); ++c)
  {
    INode* meshobj = iNode.GetChildNode (c);

    // Ignore groups.
    if (meshobj->IsGroupHead ())
      continue;

    // If the node is a mesh helper, recurse.
    if (meshobj->GetObjectRef ()->ClassID () == CSMeshHelperClassID)
    {
      if (!ExportObjects (sectorRoot, *meshobj, errorString))
        return false;

      continue;
    }

    // Attempt to convert the geometry into a triangle object.
    TriObjectHolder triObjHolder;
    TriObject* triObject = triObjHolder.GetTriObject (*meshobj);
    if (!triObject)
    {
      errorString = "Only triangle objects may be exported!\n";
      return false;
    }

    // Get the mesh data.
    Mesh& meshData = triObject->GetMesh ();

    // Work out whether the mesh object needs constructing (instanced type shares a meshobj).
    bool constructObject = (meshType == STATIC_MESH) || !meshRoot.IsValid ();
    if (constructObject)
    {
      if (meshType == INSTANCED_MESH)
      {
        // Construct the meshobj name.
        csString instancedMeshObjName;
        instancedMeshObjName.Format ("%s-instances", iNode.GetName ());

        // Write out the basic meshobj structure.
        meshRoot = sectorRoot->CreateNodeBefore (CS_NODE_ELEMENT);
        meshRoot->SetValue ("meshobj");
        meshRoot->SetAttribute ("name", instancedMeshObjName);
      }
      else // if (meshType == STATIC_MESH)
      {
        meshRoot = sectorRoot->CreateNodeBefore (CS_NODE_ELEMENT);
        meshRoot->SetValue ("meshobj");
        meshRoot->SetAttribute ("name", meshobj->GetName ());
      }

      // Select the mesh plugin and write out the plugin node.
      if (DetectPlugin (meshRoot, false, meshData) == INVALID_PLUGIN)
      {
        errorString = "Unable to detect a mesh plugin for this object!\n";
        return false;
      }

      // Write out the mesh parameters.
      csRef<iDocumentNode> paramsRoot = meshRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      paramsRoot->SetValue ("params");

      // Write out the mesh factory.
      csRef<iDocumentNode> factory = paramsRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      factory->SetValue ("factory");
      factory = factory->CreateNodeBefore (CS_NODE_TEXT);
      factory->SetValue (iNode.GetName ());

      // Check the material data for this node.
      if (!meshobj->GetMtl ())
      {
        errorString = "Invalid material set on this object!\n";
        return false;
      }

      csRef<iDocumentNode> material = paramsRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      material->SetValue ("material");
      material = material->CreateNodeBefore (CS_NODE_ELEMENT);
      material->CreateNodeBefore (CS_NODE_TEXT);
      material->SetValue (meshobj->GetMtl ()->GetName ());
    }

    // Write out the position and orientation.
    csRef<iDocumentNode> move;
    if (meshType == INSTANCED_MESH)
    {
      csRef<iDocumentNode> instances = meshRoot->GetNode ("instances");
      if (!instances.IsValid ())
      {
        instances = meshRoot->CreateNodeBefore (CS_NODE_ELEMENT);
        instances->SetValue ("instances");
      }

      move = instances->CreateNodeBefore (CS_NODE_ELEMENT);
      move->SetValue ("instance");
    }
    else // if (meshType == STATIC_MESH)
    {
      move = meshRoot->CreateNodeBefore (CS_NODE_ELEMENT);
      move->SetValue ("move");
    }

    // Get the Yaw, Pitch and Roll angles.
    float yaw, pitch, roll;
    Matrix3& m = iNode.GetChildNode (c)->GetObjectTM (CrystalMax::GetTime ());
    m.GetYawPitchRoll (&yaw, &pitch, &roll);

    // Export these angles.
    csRef<iDocumentNode> matrix = move->CreateNodeBefore (CS_NODE_ELEMENT);
    matrix->SetValue ("matrix");
    matrix = matrix->CreateNodeBefore (CS_NODE_ELEMENT);
    matrix->SetValue ("rotx");
    matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
    matrix->SetValueAsFloat (pitch);
    matrix = matrix->GetParent ()->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
    matrix->SetValue ("roty");
    matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
    matrix->SetValueAsFloat (yaw);
    matrix = matrix->GetParent ()->GetParent ()->CreateNodeBefore (CS_NODE_ELEMENT);
    matrix->SetValue ("rotz");
    matrix = matrix->CreateNodeBefore (CS_NODE_TEXT);
    matrix->SetValueAsFloat (roll);

    // Print out the vector translation.
    const Point3& position = m.GetTrans ();
    csRef<iDocumentNode> positionNode = move->CreateNodeBefore (CS_NODE_ELEMENT);
    positionNode->SetValue ("v");
    positionNode->SetAttributeAsFloat ("x", position.x);
    positionNode->SetAttributeAsFloat ("y", position.z);
    positionNode->SetAttributeAsFloat ("z", position.y);
  }

  return true;
}

MeshExporter::MeshPlugin MeshExporter::DetectPlugin (csRef<iDocumentNode> node, bool factory, Mesh& mesh)
{
  // TODO: Figure out the mesh type here... genmesh (default?) or animesh (has bones?) or other (??).
  // Default to genmesh.
  csRef<iDocumentNode> plugin = node->CreateNodeBefore (CS_NODE_ELEMENT);
  plugin->SetValue ("plugin");
  plugin = plugin->CreateNodeBefore (CS_NODE_TEXT);
  
  if (factory)
  {
    plugin->SetValue (MeshFactPluginString[GENMESH]);
  }
  else
  {
    plugin->SetValue (MeshObjPluginString[GENMESH]);
  }

  return GENMESH;
}

bool MeshExporter::MeshChildIsValid (INode& iNode, INode& baseNode, csString& errorString)
{
  /**
   * Enforce some requirements on the children;
   *   Children of type CSMeshHelper are recursed into (mesh objects).
   *   Children of type group are recursed into (factory instances).
   *   All other children must be of type Geometry and;
   *     They must share the same base object.
   */
  if (iNode.GetObjectRef ()->ClassID () == CSMeshHelperClassID)
  {
    for (int c = 0; c < iNode.NumberOfChildren (); ++c)
    {
      if (!MeshChildIsValid (*iNode.GetChildNode (c), baseNode, errorString))
        return false;
    }

    return true;
  }

  if (iNode.IsGroupHead ())
  {
    for (int c = 0; c < iNode.NumberOfChildren (); ++c)
    {
      // Do an extra check that the material is the same first.
      if (iNode.GetChildNode (c)->GetMtl () != baseNode.GetMtl ())
      {
        errorString = "Meshes in the factory group must share the same material!\n";
        return false;
      }

      if (!MeshChildIsValid (*iNode.GetChildNode (c), baseNode, errorString))
        return false;
    }

    return true;
  }

  if (iNode.GetObjectRef ()->SuperClassID () != GEOMOBJECT_CLASS_ID)
  {
    errorString.Format ("Object '%s' cannot be exported as part of a factory!\n", iNode.GetName ());
    errorString.Append ("Only geometry may be exported as part of a factory!\n");
    return false;
  }

  if (baseNode.GetObjectRef () != iNode.GetObjectRef ())
  {
    errorString.Format ("Object '%s' is not the same as object '%s'!\n", iNode.GetName (), baseNode.GetName ());
    return false;
  }

  return true;
}
