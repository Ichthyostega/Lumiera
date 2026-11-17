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
 ** A generic typed value that can be discovered and automated.
 ** The actual data type of the parameter is an opaque implementation detail,
 ** yet value ranges and conversions are handled automatically. It is thus
 ** both a descriptor and an opaque container. Parameter elements can be copied,
 ** yet the presence of some specific parameter at a given point in the model
 ** constitutes an identity -- and the parameter descriptor can be tagged
 ** with that identity.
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
 ** Scale::join] with the basic value stored in the parameter
 ** @see ParamSource_test
 ** 
 ** @todo WIP as of 11/2026, the framework for parameters and automation
 **       has been drafted, without validation by actual usage; it should be
 **       considered a prototypical feature placeholder.
 */


#ifndef LIB_PAR_PARAMETER_H
#define LIB_PAR_PARAMETER_H


#include "lib/error.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/par/disposition.hpp"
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
  
  
  
  /**
   * Descriptor and container to hold a generic parameter.
   * The value can be fixed or supplied by an automation function.
   */
  class Parameter
    : protected ParamContainer
    {
    public:
      template<typename VAL>
      VAL getVal() const;
      
      template<typename VAL>
      void setVal (VAL&&);
      
      Parameter& assignValueFrom (Parameter const&);
      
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
                  .withValue (std::forward<VAL> (initVal));
        }
      
      template<typename VAL>
      static Builder<VAL>
      from (Parameter const& prototype)
        {
          return {prototype.getPayload().getType()
                 ,prototype.getVal<VAL>() // note: may convert value type
                 };
        }
      
    protected:
      template<class IMP, typename...ARGS>
      Parameter (IMP* typeTag, ARGS&&... args)
        : PolymorphicValue (typeTag, std::forward<ARGS>(args)...)
        { }
    };
  
  
  template<typename VAL>   requires par_basetype<VAL>
  class Parameter::Builder
    {
      VAL initVal_{};
      uint scaleID_{0};
      Scale<VAL> scale_{};
      
    public:
      Builder() = default;
      Builder (Provision::TypeID paramType, VAL initVal)
        : initVal_{initVal}
        , scaleID_{paramType.getScaleID<VAL>()}
        { }
      // default copy operations
      
      Parameter
      build()
        {
          using ImplPackage = ParamData<VAL, CopySupportMarker>;   //////////////////////////////////////////TICKET #1197 : remove the necessity to inject the CopySupportMarker
          ImplPackage* typeTag{nullptr};
          return scaleID_? Parameter{typeTag, initVal_, scaleID_} // pass-through scale unmodified
                         : Parameter{typeTag, initVal_, std::move (scale_)};
        }
      
      template<typename X>
      Builder&&
      withValue (X&& initVal)
        {
          initVal_ = std::forward<X> (initVal);
          return std::move(*this);
        }
      
      Builder&&
      maxVal (VAL upperBound)
        {
          if (scale_.minVal and *scale_.minVal > upperBound)
            throw err::Invalid{_Fmt{"invalid parameter build: maxVal(%s) must be above defined minVal(%s)"}
                                   % upperBound % *scale_.minVal};
          maybeCloneScale();
          scale_.maxVal = upperBound;
          return std::move(*this);
        }
      
      Builder&&
      minVal (VAL lowerBound)
        {
          if (scale_.maxVal and *scale_.maxVal < lowerBound)
            throw err::Invalid{_Fmt{"invalid parameter build: minVal(%s) must be below defined maxVal(%s)"}
                                   % lowerBound % *scale_.maxVal};
          maybeCloneScale();
          scale_.minVal = lowerBound;
          return std::move(*this);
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
          return std::move(*this);
        }
      
      Builder&&
      cyclicWrap (VAL lowerBound, VAL upperBound)
        {
          if constexpr (std::is_same_v<VAL,bool>)
            throw err::Logic {"attempt to configure a bool-parameter for cyclicWrap"};
          if (lowerBound >= upperBound)
            throw err::Invalid{_Fmt{"invalid parameter build: cyclicWrap requires open interval minVal(%s) < maxVal(%s)"}
                                   % lowerBound % upperBound};
          maybeCloneScale();
          scale_.maxVal = upperBound;
          scale_.minVal = lowerBound;
          if constexpr (std::is_floating_point_v<VAL>)
            { // ensure that the float-precision can actually handle the given interval
              scale_.cyclicLim = util::limit_cyclicWrap<VAL> (upperBound - lowerBound);
              if (abs(*scale_.maxVal > *scale_.cyclicLim)  )
                throw err::Invalid{_Fmt{"invalid parameter build: maxVal(%s) for cyclicWrap is too large to handle precisely (limit: %s)"}
                                       % upperBound % *scale_.cyclicLim};
            }
          else
            { // limit must be set but actual value does not matter (ints are precise)
              scale_.cyclicLim = std::numeric_limits<VAL>::max();
            }
          initVal_ = util::limited(lowerBound, initVal_, upperBound);
          return std::move(*this);
        }
      
      Builder&&
      useLogScale()
        {
          maybeCloneScale();
          scale_.metric = NAT;
          return std::move(*this);
        }
      
      Builder&&
      useBinLogScale()
        {
          maybeCloneScale();
          scale_.metric = BIN;
          return std::move(*this);
        }
      
      Builder&&
      useDecibelScale()
        {
          maybeCloneScale();
          scale_.metric = DEC;
          return std::move(*this);
        }
      
      Builder&&
      markAsFactor()
        {
          maybeCloneScale();
          scale_.neutral = VAL(1);
          return std::move(*this);
        }
      
    private:
      void
      maybeCloneScale()
        {
          if (not scaleID_) return;
          
          UNIMPLEMENTED ("extract and possibly type-convert the scale definition");
          scaleID_ = 0; // use explicitly defined scale instead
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
    static_assert (isBaseType<VAL>, "only preconfigured parameter BaseTypes are supported");
    
    getPayload().setVal (changedVal);
  }
  
  
  /** transfer value with type conversion between two opaque parameters.
   * @remark this requires a double dispatch, defected back from the target
   */
  inline Parameter&
  Parameter::assignValueFrom (Parameter const& srcParam)
  {
    srcParam.getPayload().assignTo (this->getPayload());
    return *this;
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
