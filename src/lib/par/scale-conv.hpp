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
 ** base types.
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
  template<par_basetype VAL>
  class ScaleConv
    {
    public:
      template<par_basetype SRC>
      Scale<VAL>
      operator() (Scale<SRC> const& srcScale)
        {
          if (srcScale.empty())
            return {};
          else
            return convertScale<VAL> (srcScale);
        }
    };
  
  
  /**
   * Helper to build a static dispatcher table for invoking
   * a generic functor FUN that accepts `Scale<X> const&` as argument.
   * @tparam FUN functor class, default constructible and with a templated
   *         function call operator that accepts `Scale<X> const&`
   * @note each instantiation of this template for a distinct \a FUN
   *         generates a static dispatcher over all par::BaseTypes
   */
  template<class FUN>
  class ScaleInvoker
    : util::NoInstance
    {
      /** build functor invokers for all types in the type sequence \a SEQ */
      template<meta::typeseq SEQ>
      struct Builder
        {
          /** find out about the result type of the functor... */
          template<typename X>
          using FunInvokeRes = decltype(std::declval<FUN>()(std::declval<Scale<X> const&>()));
          
          using AllInvoked = meta::ElmTypes<SEQ>::template Apply<FunInvokeRes>;
          static_assert (meta::reconcilable<AllInvoked>, "the functor must yield a reconcilable result type");
          using ResType = meta::CommonResult_t<AllInvoked>;

          using Functor = ResType(*)(IDRecord);
          
          
          template<size_t idx>
          constexpr Functor
          build()
            {
              using ValType = meta::Pick<SEQ,idx>::Type;      // ◁────────────────────────┨ ValType picked via baseTypeID
              
              return [](IDRecord idr) -> ResType
                      {
                        ScaleRegistry::ID<ValType> scaleID{idr};
                        Scale<ValType> const& srcScale = ScaleRegistry::getScale (scaleID);
                        ResType res = FUN{} (srcScale); //  ◁─────────────────────────────┨ generic functor invoked
                        return res;
                      };
            }
        };
      
      /** @note this type instantiation generates a static trampoline table */
      using Trampoline = meta::FunTrampoline<Builder, BaseTypes>;
      
    public:
      /**
       * Dispatch the given Parameter IDRecord through the static functor table
       * @param idrec a run-time parameter type, possibly with a Scale-ID
       * @return whatever common result type the functor \a FUN returns
       * @remark the IDRecord::baseTypeID is used to select the appropriate Scale type;
       *         the actual Scale is then fetched from the ScaleRegistry, based on
       *         the IDRecord::scaleID and passed as argument to the functor
       */
      static auto
      dispatch (IDRecord idrec)
        {
          REQUIRE (idrec.baseTypeID, "Logic broken: unknown base-type");
          return Trampoline::dispatch(idrec.baseTypeID-1)(idrec);
        }
    };
  
  
  template<class FUN>
  auto
  dispatch (Provision::TypeID typeID)
    {
      IDRecord idr = * reinterpret_cast<IDRecord*> (&typeID);
      return ScaleInvoker<FUN>::dispatch (idr);
    }
  
  
}} // namespace lib::par
#endif /*LIB_PAR_SCALE_CONV_H*/
