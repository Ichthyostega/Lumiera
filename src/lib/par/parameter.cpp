/*
  Parameter  -  generic parameter values

   Copyright (C)
     2008,2026        Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/


/** @file parameter.cpp
 ** Translation unit to anchor the generation of VTables for the parameter framework.
 ** The implementation of parameters is header-only, since all static services can be
 ** packaged as static members of templates or as function-local statics. This translation
 ** unit merely defines the virtual destructors of the interfaces at the root of the
 ** implementation stack, so that the compiler emits their VTables here.
 */


#include "lib/error.hpp"
#include "lib/par/parameter.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-type.hpp"

namespace lib {
namespace par {
  
  
  /* emit VTables in this translation unit... */
  Provision::~Provision() { }
  Domain::~Domain() { }
  
  
  
}} // namespace lib::par
