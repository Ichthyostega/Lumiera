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
#include "lib/meta/typelist.hpp"
#include "lib/meta/generator.hpp"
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
  using std::forward;
  using std::move;
  using meta::Types;
  
  
  
  template<class SRC>
  concept par_src =
    std::derived_from<SRC, Provision>
    and requires
          {
            typename SRC::Yield;
            requires par_basetype<typename SRC::Yield>;
          };
  
  
  template<typename X, class BAS>
  class ParamSourceLayer
    {
      static_assert (!sizeof(X)
                    , "This ParamSource Layer configuration is not supported");
    };
  
  template<typename...DEFS>
  using ParamSourceLayers = meta::InstantiateChained<typename Types<DEFS...>::List
                                                    ,ParamSourceLayer
                                                    ,Provision
                                                    >;
  
  template<typename...DEFS> 
  class ParamSource_Config
    : public ParamSourceLayers<DEFS...>
    {
    protected:
      using ParamSourceLayers<DEFS...>::ParamSourceLayers;
    };
  
  /**
   * A free-standing adaptor to connect to a data/automation source for Parameters.
   * @todo WIP 10/2026 need to...
   *     - figure out what implementing the Provision interface entails
   *     - find a way to describe the embedding of the source
   *     - turn this into an implementation template with suitable template parameters
   */
  template<class CONF>
  class ParamSource
    : public CONF
    , util::Cloneable
    {
      using CONF::CONF;
      
    public:
      
      /* ======== Adapter Builder ======== */
      
      template<par_basetype TY>
      auto forType();
      
      template<invocable<Time> FUN>
      friend auto wrapSource (FUN&&);
    };
  
  template<invocable<Time> FUN>
  ParamSource(FUN&&) -> ParamSource<ParamSourceLayers<decay_t<FUN>>>;
  
  
  /**
   * This Layer provides the core functionality of a ParamSource in the simplest form:
   * Evaluate a data feed functor at the given time and joint the result with a baseVal
   */
  template<invocable<Time> ADA, class BAS>
  class ParamSourceLayer<ADA, BAS>
    : public BAS
    {
    protected:
      using Ret = meta::_Fun<ADA>::Ret;
      using Feed = decay_t<Ret>;
      using TypeID = Provision::TypeID;
      
      ADA                  feedFun_;
      Scale<Feed> const& feedScale_;
      Provision::TypeID   joinType_;
      
      template<invocable<Time> FUN>
      ParamSourceLayer (FUN&& feed, TypeID joinType =TypeID{BaseTypeID<Feed>()})
        : BAS{}
        , feedFun_{forward<FUN> (feed)}
        , feedScale_{joinType.getScale<Feed>()}
        , joinType_{joinType}
        { }
      
    public: /* ======== Provision impl ======== */
      
      Provision::TypeID
      getType()  const override
        {
          return {joinType_};
        }
      
      void
      joinAt (Time t, ValBuff const& baseVal, ValBuff& output)  const override
        {
          asValue<Feed>(output) = feedScale_.join (asValue<Feed>(baseVal), feedFun_(t));
        }
      
      bool connect (Provision const&) override { return false; }
      void disconnect()               override { /* NOP */     }
      
      using Yield = Feed;
    };
  
  /**
   * Optional Layer-1 : Scale conversion
   */
  template<par_basetype JOIN, class BAS>
  class ParamSourceLayer<Scale<JOIN>, BAS>
    : public BAS
    {
      Scale<JOIN> const& joinScale_;
    };
  
  /**
   * Optional Layer-2 : delegate chain-feed
   */
  template<class BAS>
  class ParamSourceLayer<Provision, BAS>
    : public BAS
    {
      IDRecord chainType_;
    };
  
  /**
   * Optional Layer-3 : adjustable base-value
   */
  template<par_basetype VAL, class BAS>
  class ParamSourceLayer<VAL, BAS>
    : public BAS
    {
      VAL baseVal_{0};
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
    return ParamSource{forward<FUN> (automation)};
  }
  
  
  template<class CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forType()
  {
    return ParamSource{move (this->feedFun_)}; //////OOO cant work
#if false  //////////////////////////////////////////////////////////////////////////////////////////////////TICKET #1439 : devise a flexible automation construction kit
    return wrapSource([dataSrc = std::move (srcFun_)
                      ,&feedScale = getType().template getScale<Val>()
                      ]
                       (Time t) -> TY
                        {
                          Val rawResult = dataSrc(t);
                          constexpr Scale<TY> joinScale{};
                          TY baseVal{joinScale.getDefault()};
                          return joinScale.join (baseVal, rawResult, feedScale);
                        });
#endif  /////////////////////////////////////////////////////////////////////////////////////////////////////TICKET #1439 : (End) automation definition prototyping
  }
  
#if false  //////////////////////////////////////////////////////////////////////////////////////////////////TICKET #1439 : devise a flexible automation construction kit
  template<invocable<Time> ADA>
  inline void
  ParamSource<ADA>::joinAt (Time t, ValBuff const& baseVal, ValBuff& output)  const
  {
    Val result = srcFun_(t);
    constexpr Scale<Val> joinScale{};
    auto& feedScale = joinScale;
    asValue<Val>(output) = joinScale.join (asValue<Val>(baseVal), result, feedScale);
  }
  
  
  template<invocable<Time> ADA>
  inline Provision::TypeID
  ParamSource<ADA>::getType()  const
  {
    return {idr_};
  }
  
  template<invocable<Time> ADA>
  inline void
  ParamSource<ADA>::retrieveInto (ValBuff& target)  const
  {
    constexpr Scale<Val> joinScale{};
    asValue<Val>(target) = joinScale.getDefault();
  }
#endif  /////////////////////////////////////////////////////////////////////////////////////////////////////TICKET #1439 : (End) automation definition prototyping

  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_SOURCE_H*/
