/*
  PARAM-MAP.hpp  -  handle to access generic dynamic parameters

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/

/** @file param-map.hpp
 ** A front-end-Handle to access dynamic parameters by symbolic key.
 ** This accessor is part of the Render Node invocation and used to bind the
 ** parameter-functor in the node invocation to a dynamic parameter or automation provision.
 ** 
 ** @todo WIP-WIP-WIP 2026-12 after the Parameter design side project is complete,
 **                   the connection between nodes and parameter can finally be established   ///////////////TICKET #1447 : establish a connection between the parameter network and the render node(s)
 ** 
 ** @see par::Parameter
 ** @see render-invocation.hpp
 ** @see RenderInterface_test
 **
 */

#ifndef ENGINE_PARAM_MAP_H
#define ENGINE_PARAM_MAP_H


#include "lib/par/parameter.hpp"
//#include "lib/time/timevalue..hpp"




namespace steam {
namespace engine {
  
  
  /**
   * Front-end to access and bind dynamic parameters into a Render Node invocation.
   * @todo write type comment
   * @warning WIP-WIP-WIP 2026-12 complete render invocation and integrate Parameters
   */
  class ParamMap
    {
      
      
      
    public:
      ParamMap ()  = default;
      // standard copy operations 
    };
  
  
  
}} // namespace steam::engine
#endif /*ENGINE_PARAM_MAP_H*/
