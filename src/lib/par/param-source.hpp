/*
  PARAM-SOURCE.hpp  -  adapt a parameter data source to the type of its consumer

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file param-source.hpp
 ** Create an adaptor to incorporate a data source for parameter automation.
 ** In the parameter framework, automation is conceptualised as a _time based function_.
 ** Such a function however implies use of a specific value data type, while parameters
 ** are represented as opaque containers with an encapsulated data type and scale. The
 ** basic abstraction for »a parameter in a nutshell« is defined by the interface
 ** \ref Provision, which allows to...
 ** - get and set a basic _parameter value_
 ** - retrieve the result of a time-based evaluation
 ** - connect to further parameter provisions as overlay.
 ** Thus a bridge is necessary to prepare the evaluation of a time based function, or
 ** a similarly suited data source, so that it can be connected to a Parameter as an
 ** overlay Provision. This can be achieved with the help of a factory, which generates
 ** a suitable free-standing adaptor object to incorporate the given data source. The
 ** term _free-standing_ implies in this context, that the user is responsible for
 ** managing the adaptor object, which must be kept in a stable memory location,
 ** since one or several parameters may be attached to it by reference.
 ** 
 ** @see ParamSource_test
 ** 
 ** @todo WIP-WIP can be considered an initial draft and placeholder, as of 2026
 */


#ifndef LIB_PAR_PARAM_SOURCE_H
#define LIB_PAR_PARAM_SOURCE_H


#include "lib/time/timevalue.hpp"
#include "lib/meta/function.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-type.hpp"
#include "lib/par/scale.hpp"
#include "lib/nocopy.hpp"

#include <type_traits>
#include <concepts>
#include <utility>


namespace lib {
namespace par {
  
  using time::Time;
  using std::invocable;
  using std::decay_t;
  using std::move;
  
  
  
  template<class SRC>
  concept par_src =
    std::derived_from<SRC, Provision>
    and requires
          {
            typename SRC::Yield;
            requires par_basetype<typename SRC::Yield>;
          };
  
  
  /**
   * A free-standing adaptor to connect to a data/automation source for Parameters.
   * @todo WIP 10/2026 need to...
   *     - figure out what implementing the Provision interface entails
   *     - find a way to describe the embedding of the source
   *     - turn this into an implementation template with suitable template parameters
   */
  template<invocable<Time> FUN>
  class ParamSource
    : public Provision
    , util::Cloneable
    {
      using Ret = meta::_Fun<FUN>::Ret;
      using Val = decay_t<Ret>;
      
      FUN srcFun_;
      IDRecord   idr_;
      
    public:
      using Yield = Val;
      
      /* ======== Provision interface ======== */
      void joinAt (Time, ValBuff const& baseVal, ValBuff& output)  const override;
      
      TypeID getType()              const override;
      void retrieveInto (ValBuff&)  const override;
      void setValFrom (ValBuff const&)    override;
      bool connect (Provision const&)     override;
      void disconnect()                   override;
      
      /* ======== Adapter Builder ======== */
      
      template<par_basetype T>
      auto forType();
      
    private:
      ParamSource (FUN automation)
        : srcFun_{move (automation)}
        , idr_{.baseTypeID=BaseTypeID<Val>()}
        { }
      
      template<invocable<Time> FX>
      friend auto wrapSource (FX&&);
    };
  
  
  
  /**
   * Builder: wrap an invocable (function of \ref time::Time)
   * and create a ParamSource as adaptor to use this function as automation
   * for the parameter.
   */
  template<invocable<Time> FUN>
  inline auto
  wrapSource (FUN&& automation)
  {
    return ParamSource{[dataSrc = std::forward<FUN> (automation)]
                       (Time t)
                        {
                          return dataSrc(t);
                        }};
  }
  
  
  template<invocable<Time> FUN>
  template<par_basetype T>
  inline auto
  ParamSource<FUN>::forType()
  {
    return wrapSource([dataSrc = std::move (srcFun_)
                       ,&feedScale = getType().template getScale<Val>()
                       ]
                       (Time t)
                        {
                          Val rawResult = dataSrc(t);
                          constexpr Scale<T> joinScale{};
                          T baseVal{joinScale.getDefault()};
                          return joinScale.join (baseVal, rawResult, feedScale);
                        });
  }
  
  
  template<invocable<Time> FUN>
  inline void
  ParamSource<FUN>::joinAt (Time t, ValBuff const& baseVal, ValBuff& output)  const
  {
    Val result = srcFun_(t);
    constexpr Scale<Val> joinScale{};
    auto& feedScale = joinScale;
    asValue<Val>(output) = joinScale.join (asValue<Val>(baseVal), result, feedScale);
  }
  
  
  template<invocable<Time> FUN>
  inline Provision::TypeID
  ParamSource<FUN>::getType()  const
  {
    return {idr_};
  }
  
  template<invocable<Time> FUN>
  inline void
  ParamSource<FUN>::retrieveInto (ValBuff& target)  const
  {
    constexpr Scale<Val> joinScale{};
    asValue<Val>(target) = joinScale.getDefault();
  }
  
  template<invocable<Time> FUN>
  inline void
  ParamSource<FUN>::setValFrom (ValBuff const&)
  {
    UNIMPLEMENTED ("find a suitable (optional) implementation for the value-setter");
  }
  
  template<invocable<Time> FUN>
  inline bool
  ParamSource<FUN>::connect (Provision const&)
  {
    UNIMPLEMENTED ("chain with another ParamSource");
  }
  
  template<invocable<Time> FUN>
  inline void
  ParamSource<FUN>::disconnect()
  {
    UNIMPLEMENTED ("detach from chain");
  }

  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_SOURCE_H*/
