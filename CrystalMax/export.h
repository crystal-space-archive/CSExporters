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

#ifndef EXPORT_H
#define EXPORT_H

class INode;
class MaterialExporter;
class MeshExporter;
struct iDocumentNode;
struct iVFS;

class Exporter
{
public:
  Exporter(const char* path, Interface* iface);

  bool Export(WORD type);

  bool ExportToWorld(iDocumentNode* root);

  bool ExportToLibrary(iDocumentNode* root);

protected:
  bool ExportNodeData (INode* iNode, MeshExporter& meshExporter, MaterialExporter& materialExporter);
  bool ExportNodeObjects (iDocumentNode* sectorRoot, INode* iNode,
    MeshExporter& meshExporter, MaterialExporter& materialExporter);
  bool ExportMeshMaterials (MaterialExporter& materialExporter, INode* iNode);

private:
  csString filePath;
  csString texturePath;
  Interface* iface;
};

#endif // EXPORT_H
