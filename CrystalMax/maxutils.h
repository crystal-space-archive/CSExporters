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

#ifndef __MAX_UTILS_H__
#define __MAX_UTILS_H__

class TriObjectHolder
{
public:
  TriObjectHolder ()
    : deleteTriObject (false), triObject (0)
  {
  }

  ~TriObjectHolder ()
  {
    if (triObject && deleteTriObject)
    {
      triObject->DeleteMe();
    }
  }

  TriObject* GetTriObject (INode& iNode)
  {
    Object* obj = iNode.EvalWorldState (CrystalMax::GetTime ()).obj;
    if (!obj->CanConvertToType (Class_ID (TRIOBJ_CLASS_ID, 0)))
      return 0;

    triObject = (TriObject*)obj->ConvertToType (CrystalMax::GetTime (),
                                                Class_ID (TRIOBJ_CLASS_ID, 0));
    deleteTriObject = (triObject != obj);
    return triObject;
  }

private:
  bool deleteTriObject;
  TriObject* triObject;
};

#endif // __MAX_UTILS_H__
