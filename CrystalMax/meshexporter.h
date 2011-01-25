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

#ifndef __MESH_EXPORTER_H__
#define __MESH_EXPORTER_H__

class INode;
struct iDocumentNode;

class MeshExporter
{
public:
  MeshExporter (csRef<iDocumentNode> meshesRoot);

  bool ExportFactory (INode& iNode, csString& errorString);
  bool ExportObjects (iDocumentNode* sectorRoot, INode& iNode, csString& errorString);

  enum MeshPlugin
  {
    INVALID_PLUGIN,
    GENMESH,
    NUM_MESH_PLUGINS
  };

protected:
  // Detect which CS mesh plugin to use and write out the plugin string.
  MeshPlugin DetectPlugin (csRef<iDocumentNode> node, bool factory, Mesh& mesh);

  // Checks the validity of the children of a mesh helper.
  bool MeshChildIsValid (INode& iNode, INode& baseNode, csString& errorString);

private:
  csRef<iDocumentNode> meshesRoot;
  static const char* MeshFactPluginString[];
  static const char* MeshObjPluginString[];

  csStringArray exportedFactories;
};

#endif // __MESH_EXPORTER_H__
