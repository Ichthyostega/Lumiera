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
 ** decibels), a type conversion adaptor must be built directly into the
 ** data source, so that it can be invoked without indirection. Such a setup can
 ** be accomplished by first building a _simple parameter source_ and then,
 ** immediately invoking a _chain-builder function_ on that source, to
 ** generate a suitably adapted source. Invoking these chain-builders
 ** is destructive, it moves the functor into the resulting target.
 ** 
 ** # Limitations
 ** Sources are linked by plain reference; their lifecycle is managed by the client, and
 ** cyclic connections are not detected. Connecting and disconnecting is not protected against
 ** concurrent evaluation, since changing the connections is considered a structural change,
 ** to be performed while building, not during rendering. There is only one mode of combination
 ** (joining according to the Scale); replacing a contribution, or combining before / after
 ** the local contribution, is not yet supported.
 ** 
 ** @see ParamSource_test
 ** @see [ParamSource] in the TiddlyWiki
 ** 
 ** [ParamSource]: https://lumiera.org/wiki/renderengine.html#ParamSource "Lumiera TiddlyWiki: parameter sources"
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_PARAM_SOURCE_H
#define LIB_PAR_PARAM_SOURCE_H


#include "lib/error.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/meta/function.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-type.hpp"
#include "lib/par/parameter.hpp"
#include "lib/par/scale.hpp"
#include "lib/nocopy.hpp"

#include <type_traits>
#include <concepts>
#include <utility>


namespace lib {
namespace par {
  namespace err = lumiera::error;
  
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
   * @remark always used as the top of a compile-time assembly of adaptor layers,
   *         which ultimately inherit from par::Provision
   */
  template<par_src CONF>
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
      extractInto (ValBuff& target)  const override final
      {
        asValue<Yield>(target) = CONF::getValue();
      }
      
      
      
      /* ======== Adapter Builder ======== */
      
      template<par_basetype TY>
      auto forType (TypeID = TypeID{BaseTypeID<TY>()});
      
      template<par_basetype TY>
      auto forType (Provision const&);
      
      template<par_basetype TY>
      auto forScale (ScaleID<TY>);
      
      template<par_basetype TY>
      auto withOverlay (Provision const&);
      
      template<par_src CHN>
      auto withOverlay (ParamSource<CHN>&&);
      
      auto withBaseVal (Yield value =Yield(0));
      
      auto markAs (ScaleID<Yield>);
      auto markAs (Provision const&);
      auto markAs (Provision::TypeID);
      auto markAsFactor();
      
      
    private:
      template<typename...INIT>
      ParamSource (Provision::TypeID resType, INIT&& ...layerArgs)
        : CONF{resType, forward<INIT> (layerArgs)...}
        , resType_{resType}
        {
          ENSURE (resType.matches (CONF::joinScale_)
                 ,"ParamSource: configured result-scale does not match source functor's result-scale");
        }
      
      template<invocable<Time> FUN>
      friend auto wrapSource (FUN&&);
      
      template<par_basetype VAL>
      friend auto wrapSource (Parameter const&);
      
      template<par_basetype VAL>
      friend auto wrapSource (Provision&);
      
      template<par_src SRC>
      friend auto wrapSource (SRC& delegateSrc);
      
      template<par_src CX>
      friend class ParamSource;
    };
  
  
  
  
  
  namespace param_source { /** Layers of ParamSource functionality */
    
    /**
     * This Layer provides the core functionality of a ParamSource in the simplest form:
     * Evaluate a data feed functor at the given time and join the result with a baseVal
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
        Scale<Feed> const& joinScale_;
        
        template<invocable<Time> FUN>
        Functor (TypeID joinType, FUN&& feed)
          : feedFun_{forward<FUN> (feed)}
          , joinScale_{joinType.getScale<Feed>()}
          { }
        
        /** Fundamental operation: pull the functor and join the baseVal.
         *  Implemented by invoking the simplified Scale::join(), assuming
         *  same type for data feed and result. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            return joinScale_.join (baseVal, feedFun_(t));
          }
        
        /** foundation for implementing the ["getter"](\ref Provision::extractInto):
         *  a simple ParamSource does not have an adjustable _base value_,
         *  and thus the getter just yields the Scale's default value */
        Feed
        getValue()  const
          {
            return joinScale_.getDefault();
          }
        
        
      public: /* ======== Provision API base implementation ======== */
        
        using Yield = Feed;
        
        /** fallback implementation: can not connect to an overlay source */
        bool connect (Provision const&) override { return false; }
        void disconnect()               override { /* NOP */     }
      };
    
    
    
    /**
     * Optional Layer : Scale conversion.
     * Expose the full complexity of type and scale conversion, as available
     * through \ref par::Scale::join(Time, ValBuff const&, VallBuff&)
     * @note the target Scale for the conversion is given through the
     *       TypeID passed to the ctor, and must match the \a JOIN type.
     *       The Scale thus must have been configured and registered
     *       beforehand by means of a suitable parameter definition.
     */
    template<par_basetype JOIN, class BAS>
    class Converter
      : public BAS
      {
      protected:
        using TypeID = Provision::TypeID;
        using Feed = BAS::Yield;
        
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
            auto& feedScale = BAS::joinScale_;
            Feed feed = BAS::feedJoin (t, feedScale.getNeutral());
            return joinScale_.join (baseVal, feed, feedScale);
          }
        
        JOIN
        getValue()  const
          {
            JOIN baseVal{joinScale_.getNeutral()};
            auto& feedScale = BAS::joinScale_;
            return joinScale_.join (baseVal, BAS::getValue(), feedScale);
          }
        
      public:
        using Yield = JOIN;
      };
    
    
    /**
     * Optional Layer : mark and conform to a Scale.
     * No conversion is applied and the type remains the same, but
     * the feed is conformed and marked with a given Scale.
     * @note the Scale to apply is given through a TypeID.
     */
    template<class BAS>
    class Conformer
      : public BAS
      {
      protected:
        using TypeID = Provision::TypeID;
        using Feed = BAS::Yield;
        
        Scale<Feed> const& joinScale_;
        
        Conformer (TypeID joinType, BAS&& layerStack)
          : BAS{move(layerStack)}
          , joinScale_{joinType.getScale<Feed>()}
          { }
        
        
        /** Layer operation: conform each value and mark it with the #joinScale_
         * @note other than for the Converter, here the join() operation treats
         *       both baseVal and especially the feed as related to the joinScale_;
         *       this causes the feed value to be marked without conversion. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            auto& feedScale = BAS::joinScale_;
            Feed feed = BAS::feedJoin (t, feedScale.getNeutral());
            return joinScale_.join (baseVal, feed);
          }
        
        Feed
        getValue()  const
          {
            return joinScale_.conform (BAS::getValue());
          }
        
      public:
        using Yield = Feed;
      };
    
    
    /**
     * Optional Layer : delegate chain-feed
     * This is a decorator that adapts a given source functor, so that an additional par::Provision
     * can be configured to be evaluated alongside the feed-functor in the source. Both results are
     * combined by a Scale::join() operation (with proper Scale conversion if necessary).
     * @remark this adaptor-layer is what enables to overlay a secondary automation function on top.
     * @note the result-type is determined by the layer below, which holds the possibly adapted
     *       automation functor. A _base value_ with the same result-type is possibly combined,
     *       before applying the overlay, taking into account the overlay-delegate's Scale.
     */
    template<par_basetype OVL, class BAS>
    class Delegate
      : public BAS
      {
      protected:
        using Feed = BAS::Yield;
        using TypeID = Provision::TypeID;
        
        TypeID           chainType_;
        Scale<OVL> const& ovlScale_;
        Provision const*   overlay_;
        
        Delegate (TypeID joinType, BAS&& layerStack, TypeID chainType, Provision const* overlay)
          : BAS{move(layerStack)}
          , chainType_{chainType}
          , ovlScale_{chainType.getScale<OVL>()}
          , overlay_{overlay}
          {
            ENSURE (joinType.matches (BAS::joinScale_)
                   ,"ParamSourceDelegate: configured result-scale does not match source layer's result-scale");
          }
        
        
        /** Layer operation: combine the feed from the preceding layer with the baseVal,
         *  and then optionally overlay a delegate feed with a separate overlay-Scale. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            auto& feedScale = BAS::joinScale_;  // pick up feed from preceding layer...
            Feed feed = BAS::feedJoin (t, baseVal);
            if (overlay_)
              { // evaluate overlay on its own scale, then convert to feedScale
                OVL ovlVal = ovlScale_.getNeutral();
                overlay_->joinAt(t, asValBuff(ovlVal), asValBuff(ovlVal));
                feed = feedScale.join (feed, ovlVal, ovlScale_);
              }
            return feed;
          }
        
        Feed
        getValue()  const
          {
            Feed baseVal{BAS::getValue()}; // RVO (possibly chained)
            if (overlay_)
              {
                OVL ovlVal{};
                overlay_->extractInto (asValBuff(ovlVal));
                
                auto& feedScale = BAS::joinScale_;
                baseVal = feedScale.join (baseVal, ovlVal, ovlScale_);
              }
            return baseVal;
          }
        
      public:
        using Yield = Feed;
        
        /* ======== Provision impl ======== */
        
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
     * Optional Layer : embedded chain-feed
     * This is a decorator that integrates a secondary data feed that is joined as overlay
     * on top of the primary feed-functor. Each data-pull will evaluate both feeds for the
     * same given point in time. The secondary feed is based on another ParamSource with
     * suitable stack of layers, given as RValue and moved into this ParamSource object.
     * @remark this adaptor-layer integrates a secondary automation function as fixed
     * part of this source, without further indirection overhead.
     * @note the result-type is determined by the layer below, which holds the possibly adapted
     *       primary automation functor. A _base value_ with the same result-type is joined with
     *       the primary feed, before applying the overlay, taking into account the secondary
     *       feed's Scale.
     */
    template<class CHN, class BAS>
    class Embedded
      : public BAS
      {
        /** @internal wrapper to expose the \a CHN layer stack's protected implementation */
        class SideChain
          : public CHN
          {
            using Ovl = CHN::Yield;
            using TypeID = Provision::TypeID;
            
          public:
            auto& ovlScale()                       const { return CHN::joinScale_;      }
            Ovl   feedJoin(Time t, Ovl const& bvl) const { return CHN::feedJoin (t,bvl);}
            Ovl   getValue()                       const { return CHN::getValue();      }
            TypeID getType()              const override { throw err::Logic{"unused"};  }
            
            SideChain(CHN&& layerStack)
              : CHN{move(layerStack)}
              { }
          };
        
        SideChain chain_;
        
      protected:
        using Feed = BAS::Yield;
        using Overlay = CHN::Yield;
        using TypeID = Provision::TypeID;
        
        Embedded (TypeID joinType, BAS&& layerStack, CHN&& chainStack)
          : BAS{move(layerStack)}
          , chain_{move(chainStack)}
          {
            ENSURE (joinType.matches (BAS::joinScale_)
                   ,"ParamSourceEmbedded: configured result-scale does not match source layer's result-scale");
          }
        
        
        /** Layer operation: combine the feed from the preceding layer with the baseVal,
         *  and then overlay the feed pulled from the secondary chain with a separate overlay-Scale. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            auto& feedScale = BAS::joinScale_;
            auto& ovlScale = chain_.ovlScale();
              // pick up feed from preceding layer...
            Feed feed = BAS::feedJoin (t, baseVal);
            // evaluate overlay on its own scale, then convert to feedScale
            Overlay ovlVal = chain_.feedJoin (t, ovlScale.getNeutral());
            return feedScale.join (feed, ovlVal, ovlScale);
          }
        
        Feed
        getValue()  const
          {
            Feed baseVal{BAS::getValue()}; // RVO (possibly chained)
            Overlay ovlVal{chain_.getValue()};
            return BAS::joinScale_.join (baseVal, ovlVal, chain_.ovlScale());
          }
        
      public:
        using Yield = Feed;
      };
    
    
    /**
     * Optional Layer : adjustable base-value.
     * This decoration layer attaches an adjustable value with
     * getter and setter, using the data type as implied by the
     * data feed picked up from the underlying layer.
     */
    template<class BAS>
    class Value
      : public BAS
      {
        
        BAS::Yield baseVal_;
        
      protected:
        using Feed = BAS::Yield;
        using TypeID = Provision::TypeID;
        
        Value (TypeID joinType, BAS&& layerStack, Feed baseVal)
          : BAS{move(layerStack)}
          , baseVal_{baseVal}
          {
            ENSURE (joinType.matches (BAS::joinScale_)
                   ,"ParamSourceValue: configured result type does not match source layer's result-scale");
          }
        
        
        /** Layer operation: adapt the feed from the preceding layer,
         *  to add a configurable _base value_, joined in and combined with
         *  the `baseVal` passed at invocation from the joinAt() function. */
        Feed
        feedJoin (Time t, Feed const& baseVal)  const
          {
            Feed feed = BAS::feedJoin (t, baseVal_);
            return BAS::joinScale_.join (baseVal, feed);
          }
        
        Feed
        getValue()  const
          {
            return baseVal_;
          }
        
      public:
        using Yield = Feed;
        
        /* ======== Provision API extension ======== */
        
        /** use the given _opaque value_ to change the _base value_
         *  that is stored within this ParamSource layer_
         * @param opaqueValue reference to an opaque ValBuff,
         *        assumed to hold a value of type \a Feed.
         */
        void
        setValFrom (ValBuff const& opaqueVal)  override
          {
            baseVal_ = asValue<Feed> (opaqueVal);
          }
        
        bool canAdapt()  const override { return true; }
      };
    
    
    /**
     * Alternative Base Layer: embed a Parameter implementation as source.
     * Similar to \ref Functor, this Layer provides the core functionality of a ParamSource:
     * Evaluate a data feed at the given time and join the result with a baseVal.
     * @note the data of the Parameter is embedded directly and only the basic
     *       functionality of a parameter is retained, notably its par::Scale.
     */
    template<par_basetype VAL>
    class Parameter
      : public Provision
      {
        VAL              val_;
        Provision const* feed_;
        Provision::TypeID type_;

      protected:
        using TypeID = Provision::TypeID;
        
        Scale<VAL> const& joinScale_;
        
        Parameter (TypeID feedType, VAL value, Provision const* feed)
          : val_{}
          , feed_{feed}
          , type_{feedType}
          , joinScale_{type_.getScale<VAL>()}
          {
            val_ = joinScale_.conform(value);
          }
        
        /** Fundamental operation: pull an (optional) overlay Provision and then
         *  join the stored value, using the #joinScale_ for the parameter's type. */
        VAL
        feedJoin (Time nominalTime, VAL const& baseVal)  const
          {
            if (feed_)
              {
                VAL feedVal = joinScale_.getNeutral();
                feed_->joinAt (nominalTime, asValBuff(val_), asValBuff(feedVal));
                return joinScale_.join (baseVal, feedVal);
              }
            else
                return joinScale_.join (baseVal, val_);
          }
        
        /** foundation for implementing the ["getter"](\ref Provision::extractInto):
         *  return the stored parameter value. */
        VAL
        getValue()  const
          {
            return val_;
          }
        
        
      public: /* ======== Provision API implementation ======== */
        
        using Yield = VAL;
        
        
        /** use the given _opaque value_ to change the _stored value_.
         * @param opaqueValue reference to an opaque ValBuff,
         *        assumed to hold a value of type \a VAL.
         */
        void
        setValFrom (ValBuff const& opaqueVal)  override
          {
            val_ = asValue<VAL> (opaqueVal);
          }
        
        bool canAdapt()  const override { return true; }
        
        bool
        connect (Provision const& overlayProvision)  override
          {
            if (not type_.matches (overlayProvision.getType()))
              return false;
            
            feed_ = & overlayProvision;
            return true;
          }
        
        void
        disconnect()  override
          {
            feed_ = nullptr;
          }
      };
    
    
    /**
     * Alternative Base Layer: delegate functionality to another Provision by reference.
     * Similar to \ref Functor, this Layer provides the base functionality of a ParamSource,
     * and can be used to adapt and type-convert the referred source.
     */
    template<par_basetype VAL>
    class ProxySource
      : public Provision
      {
        Provision const* delegate_;
        Provision::TypeID feedType_;

      protected:
        using TypeID = Provision::TypeID;
        Scale<VAL> const& joinScale_; ///< @remark provided for use by adaptor layers
        
        ProxySource (TypeID feedType, Provision& delegate)
          : delegate_{&delegate}
          , feedType_{feedType}
          , joinScale_{feedType.getScale<VAL>()}
          {
            ENSURE (feedType.matches (delegate.getType()));
          }
        
        /** Fundamental operation: pull the delegate Provision, passing the given base value */
        VAL
        feedJoin (Time nominalTime, VAL const& baseVal)  const
          {
            if (not delegate_) return baseVal;
            VAL result{joinScale_.getNeutral()};
            delegate_->joinAt (nominalTime, asValBuff(baseVal), asValBuff(result));
            return result;
          }
        
        /** delegate the ["getter"](\ref Provision::extractInto) functionality */
        VAL
        getValue()  const
          {
            VAL result;
            if (delegate_)
              delegate_->extractInto (asValBuff(result));
            else
              result = joinScale_.getDefault();
            return result;
          }
        
        
      public: /* ======== Provision API base implementation ======== */
        
        using Yield = VAL;
        
        bool
        connect (Provision const& overlayProvision)  override
          {
            if (not feedType_.matches (overlayProvision.getType()))
              return false;
            
            delegate_ = & overlayProvision;
            return true;
          }
        
        void
        disconnect()  override
          {
            delegate_ = nullptr;
          }
      };
    //
  }//(End) namespace param_source (layer implementations)
  
  
  
  
  /* ===== Layered ParamSource Builder Framework ===== */

  /**
   * Initial Builder: wrap an invocable (function of \ref time::Time)
   * and create a ParamSource as adaptor to use this function as automation
   * for the parameter.
   * @remark the resulting ParamSource has minimal functionality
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
   * Initial Builder: package a value as a time-independent ParamSource.
   * @remark the given Value is actually packaged as _base value_ on top
   *         of a constant zero function.
   */
  template<par_basetype VAL>
  inline auto
  wrapValue (VAL constant)
  {
    return wrapSource ([](Time){ return VAL(0); })
              .withBaseVal (constant);
  }
  
  /**
   * Initial Builder: Copy the data and configuration from a given Parameter.
   * @tparam VAL the actual value type packaged into the Parameter
   * @remark it is mandatory to specify the actual value type, since the
   *   data of the parameter and its Scale will be embedded into this source,
   *   so that it can be adapted further with the chain-builders. As such,
   *   a parameter will yield a constant value as »feed«. However, if the
   *   parameter was connected to an _overlay Provision_ (i.e. another
   *   ParamSource), then this delegate feed will be evaluated and
   *   joined with the stored value. This overlay can be changed
   *   dynamically, as can the stored parameter value.
   */
  template<par_basetype VAL>
  inline auto
  wrapSource (Parameter const& param)
  {
    using FeedCore  = param_source::Parameter<VAL>;
    using NewSource = ParamSource<FeedCore>;
    
    Provision::TypeID paramType = static_cast<Provision const&>(param).getType();
    if (not paramType.matches<VAL>())
      throw err::Logic{"wrapSource(Parameter) : the nominal value-type VAL "
                       "given at compile-time does not match the run-time type-ID "
                       "stored in the actual Parameter used for initialisation."};
    
    return NewSource{paramType
                    ,param.getVal<VAL>()
                    ,param.getSource()};
  }
  
  /**
   * Initial Builder: configure a ParamSource to delegate all operations to another source.
   * This setup can then be used to layer adaptations and further configuration on top.
   * @tparam VAL the actual value type packaged into the delegate source
   * @warning the given delegateSrc must stay at a stable memory location.
   */
  template<par_basetype VAL>
  inline auto
  wrapSource (Provision& delegateSrc)
  {
    using FeedCore  = param_source::ProxySource<VAL>;
    using NewSource = ParamSource<FeedCore>;
    
    if (not delegateSrc.getType().matches<VAL>())
      throw err::Logic{"wrapSource(Provision) : the nominal value-type VAL "
                       "given at compile-time does not match the run-time type-ID "
                       "stored in the actual delegate source."};
    
    return NewSource{delegateSrc.getType(), delegateSrc};
  }
  
  template<par_src SRC>
  inline auto
  wrapSource (SRC& delegateSrc)
  {
    using Yield = SRC::Yield;
    ENSURE (delegateSrc.getType().template matches<Yield>());
    Provision& srcProvision{delegateSrc};
    return wrapSource<Yield> (srcProvision);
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
  template<par_src CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forType (Provision::TypeID typeID)
  {
    using TypeAdaptor = param_source::Converter<TY,CONF>;
    using NewSource   = ParamSource<TypeAdaptor>;
    
    return NewSource{typeID       // the given typeID defines the joinType
                    ,move(*this) //  move current CONF (layer stack) into resulting source
                    };
  }
  
  template<par_src CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forType (Provision const& prototype)
  {
    return forType<TY> (prototype.getType());
  }
  
  template<par_src CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::forScale (ScaleID<TY> scaleID)
  {
    return forType<TY> (Provision::TypeID{scaleID});
  }
  
  /**
   * Chain-Builder: rebuild this ParamSource to mark and conform the
   * feed values with a given Scale, without actually converting values.
   * @warning this object is defunct after invoking this chain-builder.
   * @note as the type remains the same, the scale must match this type.
   */
  template<par_src CONF>
  inline auto
  ParamSource<CONF>::markAs (ScaleID<Yield> scaleID)
  {
    return markAs (Provision::TypeID{scaleID});
  }
  
  template<par_src CONF>
  inline auto
  ParamSource<CONF>::markAs (Provision::TypeID markType)
  {
    using ScaleAdaptor = param_source::Conformer<CONF>;
    using NewSource    = ParamSource<ScaleAdaptor>;
    
    return NewSource{markType     // the given typeID defines the Scale to mark/apply
                    ,move(*this) //  move current CONF (layer stack) into resulting source
                    };
  }
  
  template<par_src CONF>
  inline auto
  ParamSource<CONF>::markAs (Provision const& prototype)
  {
    TypeID markType = prototype.getType();
    if (not markType.matches<Yield>())
      throw err::Logic{"ParamSource::markAs(prototype) : the prototype given at runtime "
                       "does not match the (compile time) feed datatype for this ParamSource."};
    
    return markAs (markType);
  }
  
  
  /**
   * Chain-Builder: rebuild this ParamSource to change the result Scale,
   * so that it is marked _as numeric factor_, which becomes relevant when
   * combining with logarithmic scales.
   * @warning this object is defunct after invoking this chain-builder.
   * @throws err::Invalid when applied to a feed with nominal scale
   */
  template<par_src CONF>
  inline auto
  ParamSource<CONF>::markAsFactor()
  {
    Scale<Yield> adaptedScale{CONF::joinScale_};
    adaptedScale.markAsFactor();
    auto newID = ScaleRegistry::registerScale (adaptedScale);
    return markAs (newID);
  }
  
  
  /**
   * Chain-Builder: rebuild this ParamSource to chain-up a delegate-source into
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
  template<par_src CONF>
  template<par_basetype TY>
  inline auto
  ParamSource<CONF>::withOverlay (Provision const& overlaySrc)
  {
    if (not overlaySrc.getType().matches<TY>())
      throw err::Logic{"ParamSource::withOverlay<TY> : the nominal value-type TY "
                       "given at compile-time does not match the run-time type-ID "
                       "stored in the actual source Provision to use as overlay."};
    
    using OverlayJoin = param_source::Delegate<TY,CONF>;
    using NewSource   = ParamSource<OverlayJoin>;
    
    return NewSource{this->resType_ // the result-type is taken from the underlying stack
                    ,move(*this)   //  move current CONF (layer stack) into resulting source
                    ,overlaySrc.getType()
                    ,&overlaySrc //    the overlay to apply can describe its own scale
                    };
  }
  
  
  /**
   * Chain-Builder: rebuild this ParamSource to integrate a side-chain evaluation
   * as a secondary data source that is overlaid (joined) with the results from the
   * primary function evaluation. The given secondary ParamSource is thereby _moved_
   * into the resulting new ParamSource object. When pulling data from this resulting
   * source, each value yielded by the (primary) functor is combined with the evaluation
   * of the secondary side-chain functor for the same time argument -- taking into account
   * the par::Scale configured for each of the source chains.
   * @param chainSrc another ParamSource RValue that can be moved and integrated
   * @warning this object is defunct after invoking this chain-builder.
   * @remark both evaluation chains may define their specific par::Scale conversions;
   *       the data type of the overall result however is determined from the primary chain.
   */
  template<par_src CONF>
  template<par_src CHN>
  inline auto
  ParamSource<CONF>::withOverlay(ParamSource<CHN>&& chainSrc)
  {
    using OverlayJoin = param_source::Embedded<CHN,CONF>;
    using NewSource   = ParamSource<OverlayJoin>;
    
    return NewSource{this->resType_  // the result-type is taken from the underlying stack
                    ,move(*this)    //  move current CONF (layer stack) into resulting source
                    ,move(chainSrc)//   strip and move the secondary source-chain's layer stack
                    };
  }
  
  
  /**
   * Chain-Builder: rebuild this ParamSource to attach an adjustable base value.
   * This makes the resulting source similar in functionality to a Parameter proper, yet with
   * limited configurability. The base value can be accessed through the par::Provision-API
   * (getter and setter functionality), while an automation data feed is directly integrated,
   * and will be evaluated (pulled) through the par::Provision::joinAt() operation.
   * @param value the initial _base value_ which must match the type of the data feed,
   *        as built up with a sequence of chain-builder up to this point.
   * @warning this object is defunct after invoking this chain-builder.
   * @remark this builder adds a layer with the value storage, getter and setter;
   *        in theory, several such layers can be added, but each one will shadow and
   *        lock-in previous base-val layers, as the getter / setter always addresses
   *        the top-most value layer. Furthermore it is possible to configure arbitrary
   *        scale conversions on top, which will then also apply to the base value.
   */
  template<par_src CONF>
  inline auto
  ParamSource<CONF>::withBaseVal (Yield value)
  {
    using ValueLayer = param_source::Value<CONF>;
    using NewSource  = ParamSource<ValueLayer>;
    
    return NewSource{this->resType_ // the result-type is taken from the underlying stack
                    ,move(*this)   //  move current CONF (layer stack) into resulting source
                    ,value        //   and pass the initial base-value
                    };
  }
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAM_SOURCE_H*/
