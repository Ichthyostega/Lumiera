/*
  SCALE-CONV.hpp  -  cross-type conversion of scale definitions

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file scale-conv.hpp
 ** Helper framework to transcribe a given Scale specification into another target scale.
 ** The scale descriptor is part of the (internal, opaque) type-ID for parameters. But parameter
 ** definitions can build on each other, using the prototype pattern. This leads to the common
 ** requirement that a given parameter type, including a scale, shall be used with a different
 ** value type domain. And since the (opaque) parameter type is a runtime type, satisfying this
 ** requirement will inevitably involve a trampoline to dispatch into a selection of possible
 ** base types.
 ** 
 ** @todo WIP-WIP as of 11/2026: prototyping of parameters.
 */


#ifndef LIB_PAR_SCALE_CONV_H
#define LIB_PAR_SCALE_CONV_H


//#include "lib/error.hpp"
#include "lib/par/scale.hpp"
//#include "lib/par/type-handler.hpp"
//#include "lib/util-quant.hpp"
//#include "lib/format-string.hpp"
//#include "lib/util.hpp"

//#include <optional>


namespace lib {
namespace par {
//  namespace err = lumiera::error;
  
//  using std::abs;
//  using util::_Fmt;
//  using std::optional;
  
  
  /**
   * Interface: describe the properties of a value scale to use for parameters,
   * including range limits and metric (linear, logarithmic). The core operation
   * is to conform a value to this specific scale.
   * @todo not clear if we want a virtual interface here....?
   */
  template<typename VAL>
  class ScaleConv
    {
    public:
      Scale<VAL>
      transcribe (Provision::TypeID)
        {
          UNIMPLEMENTED ("dynamic dispatch");
        }
    };
  
  
}} // namespace lib::par
#endif /*LIB_PAR_SCALE_CONV_H*/
