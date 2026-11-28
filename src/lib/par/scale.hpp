/*
  SCALE.hpp  -  value scale to use for parameters

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file scale.hpp
 ** Specification of the allowed value scale of a parameter, including range and metric.
 ** Together with the base value type, the Scale constitutes the _type_ of a parameter
 ** (\ref Provision::TypeID); it defines the meaning of a value, the admissible range and
 ** thereby also the _composition law_ applied when joining contributions (\ref Scale::join).
 ** Scale descriptors are maintained within a global registry, keyed per base type. It is
 ** expected that a lot of parameters will share some common scales, like e.g. percentage
 ** values or decibels; such sharing is achieved by deriving parameters from a _prototype_,
 ** which passes-on the registered Scale-ID. Notably there is _no deduplication by value_
 ** (deliberately, as of 11/2026). The setup of a scale may limit the value range, provide
 ** hints for the UI representation -- yet may possibly also encompass nominal scales
 ** that comprise a selection of ID values (\ref NomSet, postponed).
 ** @see Scale::join() for the rules how contributions are combined
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_SCALE_H
#define LIB_PAR_SCALE_H


#include "lib/error.hpp"
#include "lib/par/domain.hpp"
#include "lib/par/type-handler.hpp"
#include "lib/util-quant.hpp"
#include "lib/format-string.hpp"

#include <optional>
#include <string>


namespace lib {
namespace par {
  namespace err = lumiera::error;
  
  using std::abs;
  using util::_Fmt;
  using std::optional;
  
  
  enum Metric {LIN  ///< linear ordinary numeric scale
              ,BIN  ///< binary logarithm
              ,NAT  ///< natural logarithm
              ,DEC  ///< decibels (1/10 of 10-based log)
              ,NOM  ///< value encodes a nominal or ordinal scale
              };
  
  constexpr inline auto
  show (Metric met)
  {
    return LIN == met? "LIN"
         : BIN == met? "BIN"
         : NAT == met? "NAT"
         : DEC == met? "DEC"
         : NOM == met? "NOM"
         :             "WTF";
  }
  
  /**
   * Interface: describe the properties of a value scale to use for parameters,
   * including range limits and metric (linear, logarithmic). The core operation
   * is to conform a value to this specific scale.
   * @todo not clear if we want a virtual interface here....?
   */
  template<typename VAL>
  class Scale
    {
    public:
      Metric metric{LIN};
      optional<VAL> minVal{};
      optional<VAL> maxVal{};
      optional<VAL> minUse{};
      optional<VAL> maxUse{};
      optional<VAL> neutral{};
      optional<VAL> defVal{};
      /////////////////////////////TODO 11/26 introduce a scale factor
      /////////////////////////////TODO 11/26 consider to build a numeric Quantiser?
      /////////////////////////////TODO 11/26 how to integrate »Sentinels« and nominal scales?
      VAL cyclicLim =0;
      void configureCyclicWrap (VAL,VAL);
      
      void markAsFactor();
      
      /* ===== information functions ===== */
      
      bool empty()    const;
      bool isValid()  const;
      bool isFactor() const;
      bool isCyclic() const;
      bool isLimited() const;
      bool isLogarithmic() const;
      operator std::string() const;
      
      /* ===== conforming operations ===== */
      
      VAL getDefault()  const;
      VAL getNeutral()  const;
      VAL conform (VAL const&)  const;
      
      template<typename SRC>
      VAL join (VAL const&, SRC const&, Scale<SRC> const&) const;
      VAL join (VAL const&, VAL const&)                    const;
      
      template<typename SRC>
      VAL adapt (SRC const&, Metric) const;
    };
  
  
  /* ===== information functions ===== */
  
  /** self consistency check */
  template<typename VAL>
  inline bool
  Scale<VAL>::isValid()  const
  {
    return ((not minVal or not maxVal)
           or *minVal <= *maxVal
           )
       and (not minUse
           or (not minVal or *minVal <= *minUse)
           )
       and (not maxUse
           or (not maxVal or *maxUse <= *maxVal)
           )
       and ((not minUse or not maxUse)
           or *minUse <= *maxUse
           )
       and (not neutral
           or (   (not maxVal or *neutral <= *maxVal)
              and (not minVal or *minVal <= *neutral)
              )
           )
       and (not defVal
           or (   (not maxVal or *defVal <= *maxVal)
              and (not minVal or *minVal <= *defVal)
              )
           )
       and (not isCyclic()
           or (minVal and maxVal
               and *minVal < *maxVal
               and VAL(0) < cyclicLim
               and abs (*maxVal) <= cyclicLim)
           )
           ;
  }
  
  template<typename VAL>
  inline
  Scale<VAL>::operator std::string()  const
  {
    #define SHOW_OPT(_OP_) (_OP_? " " STRINGIFY(_OP_) ":"+util::StringConv<VAL>::invoke(*_OP_) : "")
      
    return _Fmt{"Scale<%s>{%s|%s}"}
               % meta::typeStr<VAL>()
               % (isFactor()? "FAC" : show(metric))
               % (SHOW_OPT(minVal)
                 +SHOW_OPT(maxVal)
                 +SHOW_OPT(minUse)
                 +SHOW_OPT(maxUse)
                 +SHOW_OPT(defVal)
                 +(isCyclic()? " cyclic":"")
                 +(   empty()? " ∅ ":"")
                 )
               ;
    #undef SHOW_OPT
  }
  
  /** @return is this scale without any effect? */
  template<typename VAL>
  inline bool
  Scale<VAL>::empty()  const
  {
    return not (isFactor()
               or isLimited()
               or isCyclic()
               or isLogarithmic()
               );
  }
  
  
  template<typename VAL>
  inline bool
  Scale<VAL>::isFactor()  const
  {
    return metric == LIN
       and neutral
       and *neutral == VAL(1);
  }
  
  template<typename VAL>
  inline bool
  Scale<VAL>::isCyclic()  const
  {
    return VAL(0) != cyclicLim;
  }
  
  template<typename VAL>
  inline bool
  Scale<VAL>::isLimited()  const
  {
    return (maxVal or minVal)
       and not isCyclic();
  }
  
  template<typename VAL>
  inline bool
  Scale<VAL>::isLogarithmic()  const
  {
    return metric == DEC
        or metric == NAT
        or metric == BIN;
  }
  
  
  /**
   * Proper setup for a scale with cyclic wrapping values.
   * This configuration helper ensures that the lower/upper bounds are configured
   * and that the floating-point precision limit is configured appropriately
   * @throws err::Logic and err::Invalid
   */
  template<typename VAL>
  inline void
  Scale<VAL>::configureCyclicWrap (VAL lowerBound, VAL upperBound)
  {
    if constexpr (std::is_same_v<VAL,bool>)
      throw err::Logic {"attempt to configure a bool-parameter for cyclicWrap"};
    if (lowerBound >= upperBound)
      throw err::Invalid{_Fmt{"invalid parameter build: cyclicWrap requires open interval minVal(%s) < maxVal(%s)"}
                             % lowerBound % upperBound};
    maxVal = upperBound;
    minVal = lowerBound;
    if constexpr (std::is_floating_point_v<VAL>)
      { // ensure that the float-precision can actually handle the given interval
        cyclicLim = util::limit_cyclicWrap<VAL> (upperBound - lowerBound);
        ENSURE (0 < cyclicLim);
        if (abs(*maxVal) > cyclicLim)
          throw err::Invalid{_Fmt{"invalid parameter build: maxVal(%7.3g) for cyclicWrap is too large to handle precisely (limit: %7.3g)"}
                                 % upperBound % cyclicLim};
      }
    else
      { // limit must be set but actual value does not matter (ints are precise)
        cyclicLim = std::numeric_limits<VAL>::max();
      }
    ENSURE (isCyclic());
  }
  
  /**
   * Manipulator to add a marking of this Scale as numeric factor.
   * @remark as of 11/2026, this is encoded by setting the neutral element to one,
   *         and can only be applied to linear scales; log scales are implicitly
   *         treated as number factors, while Nominal scales raise an error.
   */
  template<typename VAL>
  inline void
  Scale<VAL>::markAsFactor()
  {
    if (metric == NOM)
      throw err::Invalid{"attempt to use a nominal/ordinal scale as number factor"};
    if (metric == LIN)
      neutral = VAL(1);
  }
  
  
  /* ===== conforming operations ===== */
  
  /** Build initial value that fits into the scale. */
  template<typename VAL>
  inline VAL
  Scale<VAL>::getDefault()  const
  {
    return conform (defVal? *defVal
                          : getNeutral());
  }
  /** Retrieve the _neutral value_ for this scale.
   * @note this value is never _conformed_;
   *       rather it is the real scale-neutral */
  template<typename VAL>
  inline VAL
  Scale<VAL>::getNeutral()  const
  {
    return neutral? *neutral
         : VAL{};
  }
  
  /**
   * Accommodate a raw value from the underlying domain,
   * so that it conforms with this Scale definition.
   */
  template<typename VAL>
  inline VAL
  Scale<VAL>::conform (VAL const& rawVal)  const
  {
    if (isCyclic())
      {
        REQUIRE (minVal and maxVal);
        REQUIRE (*minVal < *maxVal);
        if constexpr (std::is_floating_point_v<VAL>)
          if (not (std::abs (rawVal) < cyclicLim))
            throw err::Invalid {_Fmt{"Parameter value %4.2g beyond supported numeric precision "
                                     "for cyclic wrapping into [%1.2g...%1.2g[ "}
                                    % rawVal % *minVal % *maxVal
                               };
        if constexpr (std::is_same_v<VAL,bool>)
            throw err::Logic {"cyclicWrap on a bool-parameter is pointless"};
        else
          return util::cyclicWrap (rawVal, *minVal, *maxVal);
      }
    if (minVal and rawVal < *minVal)
      return *minVal;
    if (maxVal and rawVal > *maxVal)
      return *maxVal;
    // no further constraint to enforce...
    return rawVal;
  }
  
  
  namespace { // logarithmic scale conversions...
    
    /** transform a logarithmic value into an exponential factor */
    template<typename TAR, typename VAL>
    inline auto
    expFactor (Metric metric, VAL const& value)
    {
      using WorkType = CommonComputeType<VAL,TAR>;
      switch (metric)
        {
          case NAT: return std::exp (WorkType(value));
          case BIN: return std::exp2 (WorkType(value));
          case DEC: return std::pow (WorkType(10), WorkType(value/10.0));
          default:
            throw err::Logic{_Fmt{"Attempt to compute exponential "
                                  "from a non-logarithmic value with metric %d"}
                                 % metric};
          break;
        }
    }
    
    /** transform this value into a suitable logarithm for the target scale */
    template<typename TAR, typename VAL>
    inline auto
    asLogarithm (Metric targetMetric, VAL const& value)
    {
      if (isNeg (value))
        throw err::Invalid{_Fmt{"Attempt to take logarithm from %f < 0"}
                               % value};
      using WorkType = CommonComputeType<VAL,TAR>;
      switch (targetMetric)
        {
          case NAT: return std::log (WorkType(value));
          case BIN: return std::log2 (WorkType(value));
          case DEC: return std::log10 (WorkType(value)) * 10;
          default:
            throw err::Logic{_Fmt{"Attempt to compute logarithm "
                                  "for a non-logarithmic metric %d"}
                                 % targetMetric};
          break;
        }
    }
    
    /** provide the adaptation factor from one logarithmic scale
     *  to the given other logarithmic scale and target type \a VAL
     * @remarks
     *   - use the logarithm conversion formula logb(x) ≡ logb(k)·logk(x)
     *   - if target is in decibel, have to apply factor 10; asLogarithm() does that already
     *   - if we are in decibel, log10 = dB /10; fold that factor in the logarithm of the base,
     *     by using log(b)·x ≡ log(b^x) and rewrite that as b^x = exp(ln(b)·x)
     */
    
    template<typename TAR, typename VAL>
    inline auto
    baseScale (Metric targetMetric, Metric srcMetric)
    {
      using WorkType = CommonComputeType<VAL,TAR>;
      if (srcMetric == targetMetric)
        return WorkType(1);
      
      auto srcBase = [&]{switch (srcMetric)
                          {
                            case BIN: return WorkType(2);
                            case NAT: return std::exp (WorkType(1));
                            case DEC: return std::exp (std::log (WorkType(10)) / 10);
                            default:
                              throw err::Logic{"Attempt to treat non-logarithmic scales as logarithms"};
                            break;
                          }};
      return asLogarithm<WorkType> (targetMetric, srcBase());
    }
  }//(End) log helpers
  
  
  /**
   * Join and combine an additional feed value with an anchor value.
   * @note actual joining operation is picked based on both scales and types involved.
   * @remark notably multiplicative contributions and logarithmic scales to be considered.
   */
  template<typename VAL>
  template<typename SRC>
  inline VAL
  Scale<VAL>::join (VAL const& value, SRC const& srcFeed, Scale<SRC> const& feedScale) const
  {
    VAL res{};
    using JoinT = NumberJoinType<VAL,SRC>;
    
    if (NOM == metric)
      UNIMPLEMENTED ("nominal and ordinal scales");
    if (LIN == metric)
      {
        if (feedScale.isLogarithmic())
          assignConverted (res, value * expFactor<VAL> (feedScale.metric, srcFeed));
        else
        if (feedScale.isFactor() or this->isFactor())
          assignConverted (res, JoinT(value) * JoinT(srcFeed));
        else
          assignConverted (res, JoinT(value) + JoinT(srcFeed));
      }
    else
    if (this->isLogarithmic())
      {
        if (feedScale.isLogarithmic())
          assignConverted (res, value + baseScale<VAL,SRC> (metric,feedScale.metric) * srcFeed);
        else
        if (feedScale.isFactor())
          assignConverted (res, value + asLogarithm<VAL> (metric, srcFeed));
        else
          throw err::Invalid {"adding a non-logarithmic data feed on top of a logarithmic base value is pointless."};
      }
    else
      NOTREACHED ("Unexpected metric conversion case");
    
    return conform (res);
  }     // last step: re-establish target scale rules
  
  
  /**
   * Simplified join() variant, assuming the feed is based on the same scale.
   */
  template<typename VAL>
  inline VAL
  Scale<VAL>::join (VAL const& value, VAL const& feed)  const
  {
    return conform (isFactor()? value * feed
                              : value + feed
                   );
  }
  
  
  /**
   * Adapt a value from a source metric to this Scale's domain and metric.
   * @note performs value transformation between full domains, without \ref conform()
   *     - input values are pre-clamped to the target domain
   *     - linear-to-logarithm conversion maps non-positive values
   *       to the smallest value in target domain.
   *     - the smallest-in-domain values are mapped directly, as sentinel
   *     - other than with the \ref join() operation, no base value
   *       and notion of _number factor_ is applied.
   */
  template<typename VAL>
  template<typename SRC>
  inline VAL
  Scale<VAL>::adapt (SRC const& srcVal, Metric srcMetric) const
  {
    constexpr SRC MIN_SRC = std::numeric_limits<SRC>::lowest();
    constexpr VAL MIN_VAL = std::numeric_limits<VAL>::lowest();
    
    auto isLog = [](Metric m){ return m == DEC
                                   or m == NAT
                                   or m == BIN; };
    VAL res{};
    if (NOM == metric or NOM == srcMetric)
      UNIMPLEMENTED ("nominal and ordinal scales");
    if (LIN == metric)
      {
        if (isLog (srcMetric))
          {
            if (srcVal == MIN_SRC)
              res = VAL(0);
            else
              assignConverted (res, expFactor<VAL> (srcMetric, srcVal));
          }
        else
          assignConverted (res, srcVal);
      }
    else
    if (isLog (metric))
      {
        if (isLog (srcMetric))
          {
            if (srcVal == MIN_SRC)
              res = MIN_VAL;
            else
              assignConverted (res, baseScale<VAL,SRC> (metric,srcMetric) * srcVal);
          }
        else
          {
            if (SRC(0) < srcVal)
              assignConverted (res, asLogarithm<VAL> (metric, srcVal));
            else
              res = MIN_VAL;
          }
      }
    else
      NOTREACHED ("Unexpected metric conversion case");
    
    return res;
  }
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_SCALE_H*/
