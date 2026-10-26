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
 ** @todo WIP-WIP-WIP can be considered an initial draft and placeholder, as of 2026
 */


#ifndef LIB_PAR_DISPOSITION_H
#define LIB_PAR_DISPOSITION_H


#include "lib/par/spec.hpp"
#include "lib/par/provision.hpp"
#include "lib/par/param-type.hpp"
#include "lib/polymorphic-value.hpp"   //////////////////////////////////////////////////////////////////////TICKET #1197 : remove the necessity to inject the CopySupportMarker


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
      template<typename X>
      void setVal (X);
      
      template<typename X>
      X extract()  const;
      
      template<typename X>
      X pullAt (Time)  const;
      
      uint
      getScaleID()  const
        {
          return idr_.scaleID;
        }
      
      /* === Provision Interface === */
      void joinAt (Time, ValBuff const&, ValBuff&) const override;
      bool connect (Provision const&)                    override;
      void disconnect()                                  override;
      
      virtual void assignValueTo (Disposition&)  const =0;
      
    protected:
      template<typename X>
      bool
      isBaseDomainMatch()  const
        {
          return idr_.baseTypeID == BaseTypeID<X>();
        }
      
      template<typename X>
      void
      markBaseDomain()
        {
          idr_.baseTypeID = BaseTypeID<X>();
        }
      
      void
      activateScale (uint scaleID)
        {
          REQUIRE (not idr_.scaleID);
          if (MAX_SCALES < scaleID)
            throw err::State{"Registration space for parameter scales is exhausted"};
          
          idr_.scaleID = scaleID;
        }
      
      ValBuff      & exposeBuffer();
      ValBuff const& exposeBuffer() const;
    };
  
  
  
  /**
   * A complete configuration and setup of a parameter, including a type specification
   * with domain and scale, and a value provision. Can be generated through a builder
   * notation and stored within the Parameter object (as a container).
   */
  template<typename VAL, class IFA =Disposition>        /////////////////////////////////////////////////////TICKET #1197 : the second template argument is quite confusing and became necessary due to the limitations of PolymorphicValue
  class ParamData
    : public TypedEntity<VAL, IFA>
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
      void retrieveInto (ValBuff&)  const override final;    ///< @note is sometimes invoked non-virtually for sake of optimisation
      void setValFrom (ValBuff const&)    override final;
      
      void assignValueTo (Disposition&)   const override;
      
      ValBuff& exposeBuffer(){ return asValBuff(val_); }
    };
  
  template<typename X>
  using FullDomain = BaseDomain<X, polyvalue::CopySupport<Disposition>>;   //////////////////////////////////TICKET #1197 : get rid of the need to inject the CopySupprt API
  
  template<typename X>
  using SimpleData = ParamData<X, polyvalue::CopySupport<Disposition>>;    //////////////////////////////////TICKET #1197 : get rid of the need to inject the CopySupprt API
  
  
  
  template<typename VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::retrieveInto (ValBuff& target)  const
  {
    asValue<VAL>(target) = val_;
  }
  
  template<typename VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::setValFrom (ValBuff const& newVal)
  {
    val_ = this->conformScale (asValue<VAL> (newVal));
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
  inline ValBuff&
  Disposition::exposeBuffer()
  {
    static_assert (BASETYPE_MAX_SIZ <= sizeof(int64_t));
    auto& paramData = * static_cast<SimpleData<int64_t>*> (this);
    return paramData.exposeBuffer();
  }
  
  inline ValBuff const&
  Disposition::exposeBuffer()  const
  {
    return util::unConst(this)->exposeBuffer();
  }
  
  
  
  
  inline bool
  Disposition::connect (Provision const& overlayProvision)
  {
    //////////////////////////////////////////////////////////OOO need to check compatibility here
    overlay_ = & overlayProvision;
    return true;
  }
  
  inline void
  Disposition::disconnect()
  {
    overlay_ = nullptr;
  }
  
  /** (possibly) delegating implementation of overlay evaluation
   * @remark this implementation is provided for sake of consistency;
   *   usually you'd access this operation rather directly as #pullAt,
   *   without the additional indirection that is incurred by
   *   invoking this operation through the VTable...
   */
  inline void
  Disposition::joinAt (Time nominalTime, ValBuff const& baseVal, ValBuff& result)  const
  {
    if (overlay_)
      overlay_->joinAt(nominalTime, baseVal, result);
    else
      UNIMPLEMENTED ("get at the opaque ValBuff");
  }

  
  /** @internal part of a double dispatch to transfer a value
   *            between two opaque parameter containers.   */
  template<typename VAL, class IFA>
  inline void
  ParamData<VAL, IFA>::assignValueTo (Disposition& target)  const
  {
    target.setVal (val_);
  }
  
  
  
  
  
  /**
   * @warning optimisation to a direct access will be applied
   *   when the baseTypeID in the IDRecord matches the type \a X.
   *   It is assumed in this case that the actual implementation of
   *   the Disposition interface is a ParamData<X>, allowing to side-step
   *   any virtual dispatch; since the implementation of #retrieveInto and
   *   #setValFrom is defined in the same source file, the optimiser will
   *   inline the call, resulting in a direct value access.
   */
  template<typename X>
  inline X
  Disposition::extract()  const
  {
    X result; // RVO
    
    if (isBaseDomainMatch<X>())
      { // short-circuit by direct force-cast, bypassing virtual dispatch
        auto& paramData = * static_cast<SimpleData<X> const *> (this);
        paramData.SimpleData<X>::retrieveInto (asValBuff (result));
      }
    else
      { // run full type-conversion dispatch
        this->extractAs (result, exposeBuffer());
      }
    return result;
  }
  
  
  template<typename X>
  inline X
  Disposition::pullAt (Time nominalTime)  const
  {
    X result; // RVO
    
    if (isBaseDomainMatch<X>())
      { // short-circuit by direct force-cast, bypassing virtual dispatch
        if (overlay_)
          {
            overlay_->joinAt (nominalTime, exposeBuffer(), asValBuff(result));
          }
        else
          { // no overlay defined => just return this param value
            auto& paramData = * static_cast<SimpleData<X> const *> (this);
            paramData.SimpleData<X>::retrieveInto (asValBuff(result));
          }
      }
    else
      { // chain a full type-conversion dispatch before returning the result
        if (overlay_)
          {
            ValStorage resultBuffer;
            overlay_->joinAt (nominalTime, exposeBuffer(), resultBuffer);
            this->extractAs (result, resultBuffer);
          }
        else
          { // no overlay defined => just return this param value
            this->extractAs (result, exposeBuffer());
          }
      }
    return result;
  }
  
  
  template<typename X>
  inline void
  Disposition::setVal (X changedVal)
  {
    if (isBaseDomainMatch<X>())
      { // short-circuit by direct force-cast, bypassing virtual dispatch
        auto& paramData = * static_cast<SimpleData<X>*> (this);
        paramData.SimpleData<X>::setValFrom (asValBuff (changedVal));
      }
    else
      { // run full type-conversion dispatch
        ValStorage valueBuffer;
        this->conform (valueBuffer, changedVal);
        this->setValFrom (valueBuffer);
      }
  }
  
  
}} // namespace lib::par
#endif /*LIB_PAR_DISPOSITION_H*/
