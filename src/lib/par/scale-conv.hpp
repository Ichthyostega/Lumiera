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
 ** base types. The implementation of this dispatch mechanism is integrated into the
 ** Provision::TypeID, where the run-time type and scale information is encapsulated.
 ** @see Provision::TypeID::dispatchScale()
 ** 
 ** @todo WIP-WIP as of 11/2026: prototyping of parameters.
 */


#ifndef LIB_PAR_SCALE_CONV_H
#define LIB_PAR_SCALE_CONV_H


//#include "lib/error.hpp"
#include "lib/par/scale.hpp"
//#include "lib/par/type-handler.hpp"
#include "lib/meta/fun-trampoline.hpp"
#include "lib/meta/variadic-helper.hpp"
#include "lib/meta/common-result.hpp"
//#include "lib/util-quant.hpp"
#include "lib/nocopy.hpp"
//#include "lib/format-string.hpp"
//#include "lib/util.hpp"

//#include <optional>


namespace lib {
namespace par {
//  namespace err = lumiera::error;
  
//  using std::abs;
//  using util::_Fmt;
//  using std::optional;
  template<par_basetype TAR, par_basetype SRC>
  inline Scale<TAR>
  convertScale (Scale<SRC> const& srcScale)
  {
#define MAYBE_ASSIGN(_PROP_) \
    if (srcScale._PROP_)      \
      resScale._PROP_ = preClamp<TAR> (*srcScale._PROP_);
    
    Scale<TAR> resScale;
    MAYBE_ASSIGN (maxVal);
    MAYBE_ASSIGN (minVal);
    MAYBE_ASSIGN (maxVal);
    MAYBE_ASSIGN (minUse);
    MAYBE_ASSIGN (maxUse);
    MAYBE_ASSIGN (neutral);
    MAYBE_ASSIGN (defVal);
#undef MAYBE_ASSIGN
    
    if (srcScale.isCyclic())
      resScale.configureCyclicWrap (*resScale.minVal, *resScale.maxVal);
    
    return resScale;
  }
  
  
  
  /**
   * Functor/Adaptor to transform a Scale to another value type.
   * @remark the purpose of this template is to package the convertScale
   *         into a _functor type_ that can be used to build a static dispatcher.
   */
  template<par_basetype TAR>
  class ScaleConv
    {
    public:
      template<par_basetype SRC>
      Scale<TAR>
      operator() (Scale<SRC> const& srcScale)
        {
          if (srcScale.empty())
            return {};
          else
            return convertScale<TAR> (srcScale);
        }
    };
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_SCALE_CONV_H*/
