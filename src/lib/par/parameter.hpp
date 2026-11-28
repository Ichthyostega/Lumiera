/*
  PARAMETER.hpp  -  generic parameter values

   Copyright (C)
     2008,2026        Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file parameter.hpp
 ** A generic typed value to control processing, which can be adjusted and automated.
 ** Parameters are the variable settings that govern the processing of media. Taken
 ** together, they form a _secondary network_ beside the flow of media data, which marks
 ** out what can change _without rebuilding_ the render network. Within this scheme,
 ** automation is not a mechanism of its own: a parameter retrieves its value from a
 ** _provision,_ which may be a fixed setting, a function of time, or a combination
 ** of several contributions -- and the consumer of the value cannot tell which.
 ** 
 ** # Design considerations
 ** 
 ** - a Parameter is a small value object of fixed size (at most four slots), which can be
 **   copied shallowly. Thus the same parameter can be passed from the session model down
 **   to the render nodes, and several stages of the same parameter can be in flight.
 **   Whether the presence of a parameter at some point in the model constitutes an
 **   _identity,_ and how such an identity is represented, is an open question.
 ** - the actual data type of the parameter is an opaque implementation detail; the parameter
 **   is thus both a descriptor and an opaque container. It can be accessed using any of the
 **   supported base types, which keeps the door open for processing code to work with uniform
 **   types (as in many media applications, where "everything is just a float"), without
 **   forcing this simplification onto the representation.
 ** - the meaning of the value is part of the type: the \ref Scale defines whether a value is
 **   a plain number, a factor or given in decibels, which values are admissible, and how
 **   several contributions can be combined.
 ** - the standard access path must involve only a minimal, bounded number of indirections,
 **   without allocation or locking. This is not premature optimisation: an indirection built
 **   into the _contract_ of such a fundamental facility can not be removed locally later on,
 **   and its cost multiplies with every node and every frame. This requirement shaped many
 **   decisions in the implementation (see \ref disposition.hpp).
 ** - parameters and sources must be created from a scope that knows the concrete value types --
 **   typically the adaptor plug-in of a media processing library (which constitues a _domain ontology).
 **   The parameter is typed when defined and when consumed, while remaining opaque in transit.
 **   (see \ref provision.hpp)
 ** 
 ** A parameter holds a _numeric value_ (or `bool`). This value can be set and retrieved
 ** by passing any number from a [small collection](\ref lib::par::BaseTypes) of numeric
 ** types, both integral and floating point. But any parameter is created for one specific
 ** type, and can also define a \ref Scale to limit and qualify the value domain — for example
 ** to mark its content as _decibel value_. And thus each access using a different type will
 ** cause an indirection to perform the necessary conversions of value and scale.
 ** @see Scale
 ** @see Scale_test
 ** 
 ** Furthermore a function can be connected to the Parameter by virtue of building an adaptor,
 ** that can then be [connected](\ref Parameter::connect) to the parameter as an _overlay_.
 ** When the parameter is [pulled](\ref Parameter::pullAt) with a specific _nominal time_,
 ** the function will be evaluated at this time point, and the result is [joined](\ref
 ** Scale::join) with the basic value stored in the parameter.
 ** @see ParamSource_test
 ** 
 ** # Usage
 ** \code
 ** Parameter gain = Parameter::forType<double>()   // define a new parameter
 **                            .useDecibelMetric()
 **                            .minVal(-60)
 **                            .build();
 ** gain.setVal (-3);                              // adjust the base value (any base type)
 ** float g = gain.getVal<float>();                // retrieve the base value
 ** 
 ** auto curve = wrapSource (fun)                  // automation: a function of time...
 **                .forType<double> (gain);        // ...adapted to the type and scale of `gain`
 ** gain.connect (curve);                          // attach as overlay (curve must stay in place)
 ** double v = gain.pullAt<double> (time);         // effective value: base value joined with curve(time)
 ** \endcode
 ** 
 ** # Structure
 ** The implementation is built as a single stack of layers, packaged into an opaque container:
 ** - provision.hpp : the fundamental interface, »a parameter in a nutshell«; internal glue
 ** - spec.hpp : the fixed selection of base types and the ID-Record encoding the run-time type
 ** - domain.hpp, type-handler.hpp : conversions between all base types by double dispatch
 ** - param-type.hpp : the typed layers of the stack, and the registration of Scales
 ** - disposition.hpp : the complete implementation service held within a Parameter
 ** - scale.hpp, scale-conv.hpp : meaning, admissible range and composition law of values
 ** - type-registry.hpp : generic registration table backing the Scale-IDs
 ** - param-source.hpp : free-standing data sources to be connected as overlay (automation)
 ** - nom-set.hpp : placeholder for nominal scales (postponed)
 ** 
 ** @see the [design study][ParamDesign] in the TiddlyWiki
 ** @see the design page about [Automation][Automation]
 ** 
 ** [ParamDesign]: https://lumiera.org/wiki/renderengine.html#ParamDesign "Lumiera TiddlyWiki: parameter design"
 ** [Automation]: https://lumiera.org/documentation/design/model/Automation.html
 ** 
 ** @todo design draft as of 11/2026; requires validation through actual use.
 */


#ifndef LIB_PAR_PARAMETER_H
#define LIB_PAR_PARAMETER_H


#include "lib/error.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/par/disposition.hpp"
#include "lib/par/scale-conv.hpp"
#include "lib/polymorphic-value.hpp"
#include "lib/format-string.hpp"
#include "lib/util.hpp"

#include <utility>


namespace lib {
namespace par {
  namespace err = lumiera::error;
  
  namespace {
    static constexpr size_t PAYLOAD_SIZ = sizeof(ParamData<double>) - sizeof(void*); ////////////////////////TICKET #1197 : this is a mess! PolymorphicValue adds the ADMIN_OVERHEAD (but our payload has already a VTable)
    using ParameterImplAPI = Disposition;
    using CopySupportMarker = polyvalue::CopySupport<ParameterImplAPI>;
    using ParamContainer = PolymorphicValue<ParameterImplAPI, PAYLOAD_SIZ, CopySupportMarker>;
  }
  
  using util::_Fmt;
  using std::forward;
  using std::move;
  
  
  
  /**
   * Descriptor and container to hold a generic parameter.
   * The value can be fixed or supplied by an automation function.
   * Parameters can be created or adapted through a builder notation.
   * Within the ParamContainer, an explicitly typed, number-like value
   * is maintained, which optionally conforms to a specific par::Scale,
   * with minimum/maximum values, possibly wrap-around, logarithmic
   * metric or (planned feature) nominal encoding
   */
  class Parameter
    : protected ParamContainer
    {
      template<par_basetype VAL>
      using ScaleID = ScaleRegistry::ID<VAL>;
      using TypeID = Provision::TypeID;
      
    public:
      template<typename VAL>
      VAL getVal() const;
      
      template<typename VAL>
      void setVal (VAL&&);
      
      Parameter& assignValueFrom (Parameter const&);
      
      Provision const* getSource()  const;
      bool connect (Provision const&);
      void disconnect();
      
      template<typename VAL>
      VAL pullAt (time::Time) const;
      
      
      /** exposes the Provision-API */
      operator Provision&()             { return getPayload(); }
      operator Provision const&() const { return getPayload(); }
      
      
      /* === Builder API === */
      
      template<typename VAL>
      class Builder;
      
      template<typename VAL>
      static Builder<VAL>
      forType() { return {}; }
      
      template<typename VAL>
      static Builder<std::decay_t<VAL>>
      forValue (VAL&& initVal)
        {
          using PayloadType = std::decay_t<VAL>;
          return forType<PayloadType>()
                  .withValue (forward<VAL> (initVal));
        }
      
      template<typename VAL>
      static Builder<VAL>
      from (Parameter const& prototype)
        {
          TypeID paramType{prototype.getPayload().getType()};
          if (paramType.matches<VAL>())
            return {prototype.getVal<VAL>()
                   ,paramType.getScaleID<VAL>()
                   };
          else
            {
              return {prototype.getVal<VAL>() // note: may convert value type
                     ,paramType.dispatchScale<ScaleConv<VAL>>()
                     };
            }
        }
      
      template<typename VAL>
      static Builder<VAL>
      forType (TypeID prototype)
        {
          if (prototype.matches<VAL>())
            return {prototype.getScale<VAL>().getDefault()
                   ,prototype.getScaleID<VAL>()
                   };
          else
            {
              Scale<VAL> convertedScale{prototype.dispatchScale<ScaleConv<VAL>>()};
              return {convertedScale.getDefault()
                     ,convertedScale
                     };
            }
        }
      
      Parameter() = delete;
      Parameter(Parameter&&)      = default;
      Parameter(Parameter const&) = default;
      
      Parameter& operator= (Parameter&&);
      Parameter& operator= (Parameter const&);
      
    protected:
      template<class IMP, typename...ARGS>
      Parameter (IMP* typeTag, ARGS&&... args)
        : PolymorphicValue (typeTag, forward<ARGS>(args)...)
        { }
    };
  
  
  template<typename VAL>   requires par_basetype<VAL>
  class Parameter::Builder
    {
      VAL initVal_{};
      Scale<VAL> scale_{};
      ScaleID<VAL> scaleID_{};
      
    public:
      Builder() = default;
      Builder (VAL initVal, ScaleID<VAL> scaleID)
        : initVal_{initVal}
        , scaleID_{scaleID}
        { }
      Builder (VAL initVal, Scale<VAL> const& scale)
        : initVal_{initVal}
        , scale_{scale}
        , scaleID_{}
        { }
      // default copy operations
      
      Parameter
      build()
        {
          using ImplPackage = ParamData<VAL, CopySupportMarker>;   //////////////////////////////////////////TICKET #1197 : remove the necessity to inject the CopySupportMarker
          ImplPackage* typeTag{nullptr};
          return scaleID_? Parameter{typeTag, initVal_, scaleID_} // pass-through scale unmodified
                         : Parameter{typeTag, initVal_, move (scale_)};
        }
      
      template<typename X>
      Builder&&
      withValue (X&& initVal)
        {
          initVal_ = forward<X> (initVal);
          return move(*this);
        }
      
      Builder&&
      maxVal (VAL upperBound)
        {
          if (scale_.minVal and *scale_.minVal > upperBound)
            throw err::Invalid{_Fmt{"invalid parameter build: maxVal(%s) must be above defined minVal(%s)"}
                                   % upperBound % *scale_.minVal};
          maybeCloneScale();
          scale_.maxVal = upperBound;
          return move(*this);
        }
      
      Builder&&
      minVal (VAL lowerBound)
        {
          if (scale_.maxVal and *scale_.maxVal < lowerBound)
            throw err::Invalid{_Fmt{"invalid parameter build: minVal(%s) must be below defined maxVal(%s)"}
                                   % lowerBound % *scale_.maxVal};
          maybeCloneScale();
          scale_.minVal = lowerBound;
          return move(*this);
        }
      
      Builder&&
      limited (VAL lowerBound, VAL upperBound)
        {
          if (lowerBound > upperBound)
            throw err::Invalid{_Fmt{"invalid parameter build: minVal(%s) <= maxVal(%s)"}
                                   % lowerBound % upperBound};
          maybeCloneScale();
          scale_.maxVal = upperBound;
          scale_.minVal = lowerBound;
          return move(*this);
        }
      
      Builder&&
      cyclicWrap (VAL lowerBound, VAL upperBound)
        {
          maybeCloneScale();
          scale_.configureCyclicWrap (lowerBound, upperBound);
          initVal_ = util::limited(lowerBound, initVal_, upperBound);
          return move(*this);
        }
      
      Builder&&
      useMetric (Metric newMetric)
        {
          maybeCloneScale();
          Metric oldMetric{scale_.metric};
          scale_ = convertScale<VAL> (newMetric, scale_);
          initVal_ = scale_.adapt (initVal_, oldMetric);
          return move(*this);
        }
      
      Builder&& useLogMetric()    { return useMetric (NAT); }
      Builder&& useBinLogMetric() { return useMetric (BIN); }
      Builder&& useDecibelMetric(){ return useMetric (DEC); }
      Builder&& useLinearMetric() { return useMetric (LIN); }
      
      Builder&&
      markAsFactor()
        {
          maybeCloneScale();
          scale_.markAsFactor();
          return move(*this);
        }
      
    private:
      void
      maybeCloneScale()
        {
          if (not scaleID_) return;
          
          scale_ = ScaleRegistry::getScale (scaleID_);
          scaleID_ = ScaleID<VAL>{};     // clear to activate explicitly defined scale
        }
    };
  
  
  
  
  
  template<typename VAL>
  inline VAL
  Parameter::getVal()  const
  {
    static_assert (isBaseType<VAL>, "only preconfigured parameter BaseTypes are supported");
    
    return getPayload().extract<VAL>();
  }
  
  
  template<typename VAL>
  inline VAL
  Parameter::pullAt (Time nominalTime)  const
  {
    return getPayload().pullAt<VAL> (nominalTime);
  }
  
  
  template<typename VAL>
  inline void
  Parameter::setVal (VAL&& changedVal)
  {
    using Val = std::decay_t<VAL>;  // VAL deduced as reference when passing an LValue
    static_assert (isBaseType<Val>, "only preconfigured parameter BaseTypes are supported");
    
    getPayload().setVal<Val> (changedVal);
  }
  
  
  /**
   * Assignment is allowed only under the condition that both Parameters
   * are internally marked to hold compatible types, i.e. the same base-type and Scale.
   * @remark _in theory_ this could be implemented by delegating to \ref assignValueFrom() —
   *         yet doing so might clamp, truncate or normalise the assigned data; such would
   *         be considered surprising or potentially dangerous, and is preferably invoked
   *         consciously by the user.
   */
  inline Parameter&
  Parameter::operator= (Parameter const& o)
  {
    if (not getPayload().getType().matches(o.getPayload().getType()))
      throw err::State{"Copy-assignment prohibited for incompatible type/scale"
                      , LERR_(WRONG_TYPE)
                      };
    ParamContainer::operator= (o);
    return *this;
  }
  
  inline Parameter&
  Parameter::operator= (Parameter&& o)
  {
    if (not getPayload().getType().matches(o.getPayload().getType()))
      throw err::State{"Move-assignment prohibited for incompatible type/scale"
                      , LERR_(WRONG_TYPE)
                      };
    ParamContainer::operator= (move(o));
    return *this;
  }
  
  /** transfer value with type conversion between two opaque parameters.
   * @remark this requires a double dispatch, deflected back from the target
   */
  inline Parameter&
  Parameter::assignValueFrom (Parameter const& srcParam)
  {
    srcParam.getPayload().assignTo (this->getPayload());
    return *this;
  }
  
  
  /** @internal allows to pick up an optional overlay source
   *   this Parameter is connected to; required for adapting as ParamSource
   */
  inline Provision const*
  Parameter::getSource()  const
  {
    return getPayload().getOverlay();
  }
  
  inline bool
  Parameter::connect (Provision const& overlayProvision)
  {
    return getPayload().connect (overlayProvision);
  }
  
  inline void
  Parameter::disconnect()
  {
    return getPayload().disconnect();
  }

  
  
}} // namespace lib::par
#endif /*LIB_PAR_PARAMETER_H*/
