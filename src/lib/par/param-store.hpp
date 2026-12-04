/*
  PARAM-STORE.hpp  -  storage container to hold parameters and data sources

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file param-store.hpp
 ** Storage setup and access front-end for parameters in the Render Node model.
 ** @see ParamStore_test
 ** 
 ** @todo WIP-WIP 2026-12 integration of parameters into the Render Node invocation
 */


#ifndef LIB_PAR_PARAM_STORE_H
#define LIB_PAR_PARAM_STORE_H


#include "lib/error.hpp"
#include "lib/par/parameter.hpp"
//#include "lib/meta/variadic-helper.hpp"
#include "lib/nocopy.hpp"
//#include "lib/util.hpp"

#include <string_view>
#include <utility>
#include <map>

namespace lib {
namespace par {
  namespace err = lumiera::error;
  
//  using std::string;
  using StrView = std::string_view;
  
  
  /**
   * A container to manage a set of Parameters.
   */
  class ParamStore
    : util::NonCopyable
    {
    public:
      ParamStore() = default;
      
      bool
      empty()  const
        {
          UNIMPLEMENTED ("map access");
        }
      
      Parameter&
      get (StrView key)  const
        {
          UNIMPLEMENTED ("map access");
        }
      
      Parameter&
      emplace (StrView key, Parameter&& newParam)
        {
          UNIMPLEMENTED ("map access");
        }
    };
  
  
  /**
   * Accessor handle linked to a ParamStore.
   */
  class ParMap
    : util::NonAssign
    {
      ParamStore const& store_;
      
    public:
      ParMap (ParamStore const& store)
        : store_{store}
        { }
      // standard copy but no assignment
      
      bool
      empty()  const
        {
          return store_.empty();
        }
      
      Parameter&
      operator[] (StrView key)  const
        {
          return store_.get (key);
        }
    };
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_STORE_H*/
