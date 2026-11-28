/*
  SPEC.hpp  -  parameter trait specification

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file spec.hpp
 ** Common definitions and specification record for parameters.
 ** Defines the fixed selection of \ref BaseTypes usable as parameter values, and the
 ** \ref IDRecord, which encodes the run-time type of a parameter within a compact bit field:
 ** - the base type of the value (4 bits)
 ** - the ID of a registered \ref Scale (10 bits, allocated per base type)
 ** - a parameter-ID (18 bits), reserved for an identity of parameters -- not used yet,
 **   since what constitutes the identity of a parameter is still an open question.
 ** While most functionality of parameters is dispatched virtually, allowing for future
 ** extension, this ID record is held directly within the implementation service
 ** (\ref Disposition), so that frequently used code paths can take a shortcut.
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_SPEC_H
#define LIB_PAR_SPEC_H


#include "lib/symbol.hpp"
#include "lib/meta/typelist.hpp"
#include "lib/meta/typelist-util.hpp"



namespace lib {
namespace par {
  
  /**
   * Fixed collection of elementary types supported in parameters
   */
  using BaseTypes = meta::Types<int
                               ,int64_t
                               ,uint
                               ,uint64_t
                               ,double
                               ,float
                               ,bool
                               >;
  
  static constexpr uint BASETYPE_CNT     = meta::count<BaseTypes::List>();
  static constexpr uint BASETYPE_MAX_SIZ = meta::maxSize<BaseTypes::List>();
  using LargestBaseType                  = meta::largestType<BaseTypes::List>::type;
  
  template<typename T>
  static constexpr bool isBaseType = meta::isInList<T, BaseTypes::List>::value;
  
  /** @note Only some fixed base data types are supported as Parameter value type. */
  template<typename T>
  concept par_basetype = isBaseType<T>;
  
  template<typename T>
  using BaseTypeID = meta::TypeIdxID<T, BaseTypes::List>;
  
  
  
  /* ===== setup of ID space ===== */
  
  namespace {
    auto _bit_fit = [](uint bits){ return (1u << bits) - 1; };
  }
  
  static constexpr uint _BASE_TYPE_BITS = 4;
  static constexpr uint    _SCALES_BITS = 10;
  static constexpr uint  _PARAM_ID_BITS = 18;
  
  static constexpr uint MAX_BASETYPES = _bit_fit(_BASE_TYPE_BITS); ///< max number of parameter base types that can be configured
  static constexpr uint MAX_SCALES    = _bit_fit(_SCALES_BITS);    ///< max number of distinct scales that can be defined at runtime
  static constexpr uint MAX_PARAM_ID  = _bit_fit(_PARAM_ID_BITS);  ///< max number of distinct param identities that can be created
  
  static_assert (BASETYPE_CNT <= MAX_BASETYPES);
  
  
  
  struct IDRecord
    {
      uint baseTypeID :_BASE_TYPE_BITS  = 0;
      uint scaleID    :_SCALES_BITS     = 0;
      uint paramID    :_PARAM_ID_BITS   = 0;
    };
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_SPEC_H*/
