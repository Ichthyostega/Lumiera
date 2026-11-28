/*
  DISPOSITION.hpp  -  actual constitution of a parameter descriptor

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file disposition.hpp
 ** Concrete configuration of a parameter descriptor with type and value provision.
 ** This is the full definition, with all details spelled out, and what is actually
 ** stored within the _outer shell_ of a Parameter. The publicly visible interface
 ** of the latter is implemented by delegating to the constituents of the disposition.
 ** 
 ** # An integrated implementation stack
 ** 
 ** All participating concerns -- the Provision interface, type conversions, the type-ID
 ** with the Scale, and the actual value storage -- are layered into a single inheritance
 ** chain, sharing one VTable (the layer sequence is described in \ref param-type.hpp).
 ** Under the tight memory budget of the Parameter container, and with the requirement
 ** of a minimal standard access path, a VTable is the most efficient dispatch mechanism;
 ** so there is only »one shot«, and a cleaner design based on composition and configuration
 ** was ruled out. The ID-Record held here directly allows for optimised code paths, bypassing
 ** the virtual dispatch when the requested type matches the stored type.
 ** @remark the resulting implementation is correct and efficient, yet call paths
 **         run through several layers, and the interfaces packed into this stack
 **         each speak a different language -- considered debt of the prototype.
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_DISPOSITION_H
#define LIB_PAR_DISPOSITION_H


#include "lib/par/spec.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-type.hpp"
#include "lib/polymorphic-value.hpp"   //////////////////////////////////////////////////////////////////////TICKET #1197 : remove the necessity to inject the CopySupportMarker
#include "lib/util.hpp"


namespace lib {
namespace par {

  using ValStorage = ValBuffStorage<BASETYPE_MAX_SIZ>;
  
  
  /**
   * Implementation-Service: complete Parameter functionality.
   * Includes the ability to access / set a »value«, attach automation,
   * identify and convert underlying value data types and handle
   * trait- and identity tags and the specifics of the value scale.
   * This is the full _Service-Interface_ assumed by the outer
   * Parameter shell.
   */
  class Disposition
    : public Domain
    {
      IDRecord idr_{};
      Provision const* overlay_{nullptr};
      
    public:
      template<par_basetype X>
      void setVal (X);
      
      template<par_basetype X>
      X extract()  const;
      
      template<par_basetype X>
      X pullAt (Time)  const;
      
      Provision const*
      getOverlay()  const
        {
          return overlay_;
        }
      
      Provision::TypeID
      getType()  const override
        {
          return {idr_};
        }
      
      
      /* === Provision Interface === */
      bool connect (Provision const&)                    override;
      void disconnect()                                  override;
      
      virtual void assignTo (Disposition& target)  const =0;
      
    protected:
      template<par_basetype X>
      bool
      isBaseDomainMatch()  const
        {
          return idr_.baseTypeID == BaseTypeID<X>();
        }
      
      template<par_basetype X>
      void
      markBaseDomain()
        {
          idr_.baseTypeID = BaseTypeID<X>();
        }
      
      template<par_basetype X>
      ScaleRegistry::ID<X>
      getScaleID()  const
        {
          return {idr_};
        }
      
      void
      activateScale (uint scaleID)
        {
          REQUIRE (not idr_.scaleID);
          if (MAX_SCALES < scaleID)
            throw err::State{"Registration space for parameter scales is exhausted"};
          
          idr_.scaleID = scaleID;
        }
      
      // shortcut (performance optimisation)
      ValBuff const& exposeBuffer() const;
    };
  
  
  
  /**
   * A complete configuration and setup of a parameter, including a type specification
   * with domain and scale, and a value provision. Can be generated through a builder
   * notation and stored within the Parameter object (as a container).
   */
  template<par_basetype VAL, class IFA =Disposition>        /////////////////////////////////////////////////TICKET #1197 : the second template argument is quite confusing and became necessary due to the limitations of PolymorphicValue
  class ParamData
    : public TypeConverter<VAL, IFA>
    {
      alignas(int64_t)
        VAL val_;
      
    public:
      ParamData (VAL const& initVal, Scale<VAL> scale)
        : val_{scale.conform(initVal)}
        {
          Disposition::markBaseDomain<VAL>();
          TypedEntity<VAL,IFA>::registerScale (std::move (scale));
        }
      
      ParamData (VAL const& initVal, uint scaleID)
        : val_{}
        {
          Disposition::markBaseDomain<VAL>();
          Disposition::activateScale (scaleID);
          val_ = this->conformScale (initVal);
        }
      
      /* === Provision Interface === */
      void joinAt (Time, ValBuff const&, ValBuff&) const override final;
      void extractInto (ValBuff&)                  const override final;    ///< @note is sometimes invoked non-virtually for sake of optimisation
      void setValFrom (ValBuff const&)                   override final;
      bool canAdapt()                              const override final;
      
      void assignTo (Disposition& target) const override;
      
      // shortcut (performance optimisation)
      ValBuff const& exposeBuffer() const;
    };
  
  
  template<typename X>
  using SimpleData = ParamData<X, polyvalue::CopySupport<Disposition>>;    //////////////////////////////////TICKET #1197 : get rid of the need to inject the CopySupport API
  
  
  
  template<par_basetype VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::extractInto (ValBuff& target)  const
  {
    asValue<VAL>(target) = val_;
  }
  
  template<par_basetype VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::setValFrom (ValBuff const& newVal)
  {
    val_ = asValue<VAL> (newVal);
    REQUIRE (val_ == this->conformScale (val_)
            ,"setValFrom invoked with a value that is not Scale-conform" );
  }
  
  template<par_basetype VAL, class IFA>
  inline bool
  ParamData<VAL, IFA>::canAdapt()  const { return true; }
  
  
  template<par_basetype VAL, class IFA>
  inline void
  ParamData<VAL,IFA>::assignTo (Disposition& target) const
  {
    target.setVal (this->val_); // this amounts to a double-dispatch
  }
  
  
  /**
   * @internal _backdoor_ to expose the storage buffer for API usage
   * @remark this is a performance optimisation to avoid an unnecessary
   *   VTable indirection — the Disposition service interface can assume
   *   that there is a storage buffer for a number-like parameter value,
   *   and overall a size limit is imposed on the parameter implementation.
   * @warning this function must not be used other then to pass the reference
   *   to another API function which is explicitly known to ensure proper typing.
   */
  inline ValBuff const&
  Disposition::exposeBuffer()  const
  {
    static_assert (BASETYPE_MAX_SIZ <= sizeof(int64_t));
    auto const& paramData = * static_cast<SimpleData<int64_t> const*> (this);
    return paramData.exposeBuffer();
  }
  
  template<par_basetype VAL, class IFA>
  inline ValBuff const&
  ParamData<VAL,IFA>::exposeBuffer() const
  {
    return asValBuff(val_);
  }
  
  /**
   * (possibly) delegating implementation of overlay evaluation, but also joining the parameter value.
   * @remark this implementation provides the full functionality as implied by the par::Provision interface,
   *   which implies to first join the evaluated automation function result with the parameter value, and
   *   then, in a second step, to join this result on top of the externally given \a baseVal. The purpose
   *   of this function is to use one parameter _as overlay source for another parameter_.
   * @note usually you'd access the automation evaluation rather directly as #pullAt, without the additional
   *   indirection that is incurred by invoking `joinAt` through the VTable. Yet `pullAt()` handles the
   *   _base value_ (i.e. the value data held within this parameter) in a different way: it joins this value
   *   directly with the pulled function.
   */
  template<par_basetype VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::joinAt (Time nominalTime, ValBuff const& baseValSrc, ValBuff& result)  const
  {  // set aside the given input, since it is common practice
    //  to self-assign the join() operation to a work buffer...
    VAL baseVal{asValue<VAL>(baseValSrc)};
    
     // Step-1 : possibly evaluate delegate and join with param value -> overwrite result
    Provision const* overlay = Disposition::getOverlay();
    if (overlay)
      overlay->joinAt (nominalTime, this->exposeBuffer(), result);
    else
      asValue<VAL>(result) = val_;
    
     // Step-2 : then use our configured scale to join the externally given baseVal on top
    TypedEntity<VAL,IFA>::scale_joinVal (asValBuff(baseVal), result);
  }
  
  
  
  inline bool
  Disposition::connect (Provision const& overlayProvision)
  {
    if (not getType().matches (overlayProvision.getType()))
      return false;
    
    overlay_ = & overlayProvision;
    return true;
  }
  
  inline void
  Disposition::disconnect()
  {
    overlay_ = nullptr;
  }
  
  
  
  
  /**
   * @warning optimisation to a direct access will be applied
   *   when the baseTypeID in the IDRecord matches the type \a X.
   *   It is assumed in this case that the actual implementation of
   *   the Disposition interface is a ParamData<X>, allowing to side-step
   *   any virtual dispatch; since the implementation of #extractInto and
   *   #setValFrom is defined in the same source file, the optimiser will
   *   inline the call, resulting in a direct value access.
   */
  template<par_basetype X>
  inline X
  Disposition::extract()  const
  {
    X result; // RVO
    
    if (isBaseDomainMatch<X>())
      { // short-circuit by direct force-cast, bypassing virtual dispatch
        auto& paramData = * static_cast<SimpleData<X> const *> (this);
        paramData.SimpleData<X>::extractInto (asValBuff (result));
      }
    else
      { // run full type-conversion dispatch
        this->extractAs (result, exposeBuffer());
      }
    return result;
  }
  
  
  template<par_basetype X>
  inline X
  Disposition::pullAt (Time nominalTime)  const
  {
    if (overlay_)
      {
        X result; // RVO
        if (isBaseDomainMatch<X>())        // bypass virtual dispatch
            overlay_->joinAt (nominalTime, exposeBuffer(), asValBuff(result));
        else
          {
            ValStorage resultBuffer;
            overlay_->joinAt (nominalTime, exposeBuffer(), resultBuffer);
            this->extractAs (result, resultBuffer);
          }
        return result;
      }
    else
      // just get the paramValue without function evaluation
      return Disposition::extract<X>();
  }
  
  
  template<par_basetype X>
  inline void
  Disposition::setVal (X changedVal)
  {
    if (isBaseDomainMatch<X>())
      { // short-circuit by direct force-cast, bypassing virtual dispatch
        auto& paramData = * static_cast<SimpleData<X>*> (this);
        changedVal = paramData.conformScale (changedVal);
        paramData.SimpleData<X>::setValFrom (asValBuff (changedVal));
      }
    else
      { // run full type-conversion dispatch
        ValStorage valueBuffer;
        this->conform (valueBuffer, changedVal);   // type-conversion and Scale application
        this->setValFrom (valueBuffer);           //  write into internal value buffer
      }
  }
  
  
}} // namespace lib::par
#endif /*LIB_PAR_DISPOSITION_H*/
