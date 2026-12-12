/*
  TurnoutSystem  -  Encapsulation of the state corresponding to a render calculation

   Copyright (C)
     2008,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/


/** @file turnout-system.cpp
 ** Implementation details of some stateful operations needed from within the render calculation.
 ** @todo 2026 after the rework of the Render Node invocation, basically no fixed and static internal
 **       structures seem necessary; TurnoutSystem became a _conduit_ that is accessible at crucial
 **       junctions during the render-invocation. This aspect of the design should be reassessed.
 */


#include "steam/engine/turnout-system.hpp"
#include "lib/null-value.hpp"

namespace steam {
namespace engine{
  
  const ParamMap NOPARAM{lib::NullValue<lib::par::ParamStore>::get()};
  
}}// namespace engine
