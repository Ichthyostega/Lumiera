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
 ** # Feature variations
 ** 
 ** The above mentioned interface \ref par::Provision already implies a range of
 ** additional capabilities, which might not be needed for a typical simple usage of
 ** automated parameters: such a simple setup involves a Parameter and a data source
 ** that produces the same value type as maintained in the Parameter. The _base value_
 ** stored in a buffer within the Parameter is then _joined_ with the result of
 ** evaluating the automation at a given point in time (nominal timeline time).
 ** 
 ** Yet the _type_ of a parameter is managed as an opaque implementation detail,
 ** drawing from a small selection of \ref par::BaseTypes. The content of a Parameter,
 ** can then be retrieved in any of these base types — which however requires an
 ** indirect function call dispatch for type conversion in most cases. For sake
 ** of efficiency, the evaluation of automation has been limited to automation data
 ** sources that _match the internal type_ of the Parameter. When a source needs to
 ** be connected to a parameter with a different value type or scale (linear, log,
 ** decibels, nominal), a type conversion adaptor must be built directly into the
 ** data source, so that it can be invoked without indirection. Such a setup can
 ** be accomplished by first building a _simple parameter source_ and then,
 ** immediately invoking a _chain-builder function_ on that source, to
 ** generate a suitably adapted source. Invoking these chain-builders
 ** is destructive, it moves the functor into the resulting target.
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
  using std::forward;
  using std::move;
  
  
  
  template<class SRC>
  concept par_src =
    std::derived_from<SRC, Provision>
    and requires
          {
            typename SRC::Yield;
            requires par_basetype<typename SRC::Yield>;
          };
  
  
  
  template<par_basetype TY>
  using ScaleID = ScaleRegistry::ID<TY>;
  
  
  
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
      using TypeID = Provision::TypeID;
      
      TypeID resType_;
      
    public:
      using Yield = CONF::Yield;
      
      /* ======== Provision Implementation ======== */
      
      TypeID
      getType()  const override final
        {
          return {resType_};
        }
      
      /** implement the data-pull functionality by delegation to the CONF layers */
      void
      joinAt (Time time, ValBuff const& baseVal, ValBuff& output)  const override final
        {
          asValue<Yield>(output) = CONF::feedJoin (time, asValue<Yield>(baseVal));
        }
      
      void
      retrieveInto (ValBuff& target)  const override final
      {
        asValue<Yield>(target) = CONF::getValue();
      }
      
      
      
      /* ======== Adapter Builder ======== */
      
      template<par_basetype TY>
      auto forType(TypeID const& = TypeID{BaseTypeID<TY>()});
      
      template<par_basetype TY>
      auto forType(Provision const&);
      
      template<par_basetype TY>
      auto forScale(ScaleID<TY>);
      
      template<par_basetype TY>
      auto withOverlay(Provision const&);
      
      
    private:
      template<typename...INIT>
      ParamSource (Provision::TypeID resType, INIT&& ...layerArgs)
        : CONF{resType, forward<INIT> (layerArgs)...}
        , resType_{resType}
        { }
      
      template<invocable<Time> FUN>
      friend auto wrapSource (FUN&&);
      
      template<class CX>
      friend class ParamSource;
    };
  
  
  
  
  
  namespace param_source { /** Layers of ParamSource functionality */
    
    /**
     * This Layer provides the core functionality of a ParamSource in the simplest form:
     * Evaluate a data feed functor at the given time and joint the result with a baseVal
     */
    template<invocable<Time> ADA>
    class Functor
      : public Provision
      {
      protected:
        using Fun = decay_t<ADA>;
        using Ret = meta::_Fun<ADA>::Ret;
        using Feed = decay_t<Ret>;
        using TypeID = Provision::TypeID;
        
        Fun                  feedFun_;
        Scale<Feed> const& feedScale_;
        
        template<invocable<Time> FUN>
        Functor (TypeID joinType, FUN&& feed)
          : feedFun_{forward<FUN> (feed)}
          , feedScale_{joinType.getScale<Feed>()}
          { }
        
        /** Fundamental operation: pull the functor and join the baseVal.
         *  Implemented by invoking the simplified Scale::join(), assuming
         *  same type for data feed and result. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            return feedScale_.join (baseVal, feedFun_(t));
          }
        
        /** foundation for implementing the ["getter"](\ref Provision::retrieveInto):
         *  a simple ParamSource does not have an adjustable _base value_,
         *  and thus the getter just yields the Scale's neutral value */
        Feed
        getValue()  const
          {
            return feedScale_.getDefault();
          }
        
        
      public: /* ======== Provision API base implementation ======== */
        
        using Yield = Feed;
        
        /** fallback implementation: can not connect to an overlay source */
        bool connect (Provision const&) override { return false; }
        void disconnect()               override { /* NOP */     }
      };
    
    
    
    /**
     * Optional Layer-1 : Scale conversion.
     * Expose the full complexity of type and scale conversion, as available
     * through \ref par::Scale::join(Time,ValBuff const&, VallBuff&)
     * @note retrieves a reference to a second, different #joinScale_
     *       that must have been configured and registered beforehand
     *       by means of a suitable parameter definition.
     */
    template<par_basetype JOIN, class BAS>
    class Converter
      : public BAS
      {
      protected:
        using TypeID = Provision::TypeID;
        
        Scale<JOIN> const& joinScale_;
        
        Converter (TypeID joinType, BAS&& layerStack)
          : BAS{move(layerStack)}
          , joinScale_{joinType.getScale<JOIN>()}
          { }
        
        
        /** Layer operation: adapt the feed from the preceding layer,
         *  thereby using a distinct joinScale to join the baseVal. */
        JOIN
        feedJoin (Time t, JOIN const& baseVal)  const
          {
            using Feed = BAS::Feed;
            auto& feedScale = BAS::feedScale_;
            Feed feed = BAS::feedJoin (t, feedScale.getDefault());
            return joinScale_.join (baseVal, feed, feedScale);
          }
        
        JOIN
        getValue()  const
          {
            JOIN baseVal(0);
            auto& feedScale = BAS::feedScale_;
            return joinScale_.join (baseVal, BAS::getValue(), feedScale);
          }
        
      public:
        using Yield = JOIN;
      };
    
    
    /**
     * Optional Layer-2 : delegate chain-feed
     * This is a decorator that adapts a given source functor, so that an additional par::Provision
     * can be configured to be evaluated alongside the feed-functor in the source. Both results are
     * combined by a Scale::join() operation (with proper Scale conversion if necessary).
     * @remark this adaptor-layer is what enables to overlay a secondary automation function on top.
     * @note the setup is tricky, since the feed-functor was already defined and possible even adapted
     *       with other conversions and adornments. The previously defined source "core" must thus be
     *       remoulded to use the wrapped and adapted source feed, which in turn must be wired to use
     *       data from the member fields of `*this` (note especially that no references to transient
     *       variables are captured into the new feed-functor, to avoid dangling references!)
     */
    template<par_basetype OVL, class BAS>
    class Delegate
      : public BAS
      {
      protected:
        using Feed = BAS::Feed;
        using TypeID = Provision::TypeID;
        
        TypeID chainType_;
        Provision const* overlay_;
        
        Delegate (BAS&& srcCore, TypeID chainType, Provision* overlay)
          : BAS{srcCore.rebuild ([this, chainType, &srcCore]
                                 (auto baseFeedFun)
                                        {  // wrap the feed-functor to join its result with the overlay functor
                                          //  Note: the outer λ runs at ctor invocation, the inner λ becomes the adapted feed
                                          if (srcCore.getType().matches(chainType))
                                            // simple case: overlay and feed operate on the same Scale
                                            return [this, feedFun=move(baseFeedFun)]
                                                   (Time t) -> Feed
                                                    {
                                                      Feed feedVal = feedFun(t);
                                                      if (overlay_)
                                                          overlay_->joinAt(t, asValBuff(feedVal), asValBuff(feedVal));
                                                      return feedVal;
                                                    };
                                          else  // additionally integrate a Scale-conversion
                                            return [this
                                                   ,feedFun=move(baseFeedFun)
                                                   ,ovlScale=chainType.getScale<OVL>()]
                                                   (Time t) -> Feed
                                                    {
                                                      Feed feedVal = feedFun(t);
                                                      if (overlay_)
                                                        { // evaluate overlay in its own scale, then convert to feedScale
                                                          OVL ovlVal = ovlScale.getDefault();
                                                          overlay_->joinAt(t, asValBuff(ovlVal), asValBuff(ovlVal));
                                                          feedVal = BAS::feedScale_.join (feedVal, ovlVal, ovlScale);
                                                        }
                                                      return feedVal;
                                                    };
                                        })}
          , chainType_{chainType}
          , overlay_{overlay}
          { }
        
      public: /* ======== Provision impl ======== */
        
        bool
        connect (Provision const& overlayProvision)  override
          {
            if (not chainType_.matches (overlayProvision.getType()))
              return false;
            
            overlay_ = & overlayProvision;
            return true;
          }
        
        void
        disconnect()  override
          {
            overlay_ = nullptr;
          }
      };
    
    
    /**
     * Optional Layer-3 : adjustable base-value
     */
    template<par_basetype VAL, class BAS>
    class Value
      : public BAS
      {
        VAL baseVal_{0};
      };
    //
  }//(End) namespace param_source (layer implementations)
  
  
  
  
  /* ===== Layered ParamSource Builder Framework ===== */

  /**
   * Initial Builder: wrap an invocable (function of \ref time::Time)
   * and create a ParamSource as adaptor to use this function as automation
   * for the parameter.
   * @the resulting ParamSource has minimal functionality
   *    - it can invoke the automation function
   *    - it joins with a base value of the same type
   *    - the result values cover the full type domain
   *    - it does not support an adjustable base value or chain-functor.
   */
  template<invocable<Time> FUN>
  inline auto
  wrapSource (FUN&& automation)
  {
    using FeedCore  = param_source::Functor<FUN>;
    using Feed      = FeedCore::Yield;
    using NewSource = ParamSource<FeedCore>;
    
    return NewSource{Provision::TypeID{BaseTypeID<Feed>()}
                    ,forward<FUN> (automation)};
  }
  
  
  /**
   * Chain-Builder: rebuild this ParamSource to accommodate to a given
   * Parameter-type, which is used as a prototype, extracting the special
   * configuration of par::Scale, if defined.
   * @tparam TY the desired value-type of the results.
   * @remark the \a typeID argument is optional; when omitted, this builder
   *       adapts the data source with a value-type conversion, without scale.
   * @warning this object is defunct after invoking this chain-builder.
   * @note if a result Scale was used, this becomes the new source Scale;
   *       when the given param-type has another one, both become chained,
   *       which might cause the value range to collapse.
   * @todo 2026-11 The value-type information must be provided at compile time,
   *       in accordance with the fundamental design of parameters. _In theory_,
   *       this typed scope could be restored from the base-type marker embedded
   *       into the typeID -- however, such a setup would require to pre-generate
   *       a dispatcher table for all types, at compile time, either to accomplish
   *       some kind of double-dispatch, or to place the resulting ParamSource
   *       into an opaque container (and such an encapsulation, together with
   *       the related memory management, was deliberately kept out of the
   *       parameter design)
   */
  template<class CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forType(Provision::TypeID const& typeID)
  {
//    using Functor   = CONF::Fun;
    using TypeAdaptor = param_source::Converter<TY,CONF>;
    using NewSource   = ParamSource<TypeAdaptor>;
    
    return NewSource{typeID       // the given typeID defines the joinType
                    ,move(*this) //  move current CONF (layer stack) into resulting source
                    };
  }
  
  template<class CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forType(Provision const& prototype)
  {
    return forType<TY> (prototype.getType());
  }
  
  template<class CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forScale(ScaleID<TY> scaleID)
  {
    return forType<TY> (Provision::TypeID{scaleID});
  }
  
  /**
   * Chain-Builder: rebuild this ParamSource to chain a delegate-source into
   * the function evaluation. Each value yielded by the functor configured within
   * this ParamSource is overlaid by the delegate function result, combining both
   * with a Scale::join operation performed by the feedScale of this source.
   * @param overlaySrc another par::Provision that yields values of type TY
   * @warning this object is defunct after invoking this chain-builder.
   * @note the resulting source can be re-wired like any Provision, under the
   *       proviso that another delegate to be connected yields values with the
   *       same type and scale as \a overlaySrc, which was used for setup.
   * @remark when this ParamSource also performs conversion into a different
   *       yieldScale, this conversion is retained; only the functor is remoulded.
   */
  template<class CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::withOverlay(Provision const& overlaySrc)
  {
    UNIMPLEMENTED ("integrate a delegate-provision");
    return *this;/////////////////////////////////////////OOO lalalal
  }
  
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_SOURCE_H*/
