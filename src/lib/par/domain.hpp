/*
  DOMAIN.hpp  -  represent the value domain of parameters

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file domain.hpp
 ** Interface for value conversions between the supported parameter base types.
 ** The value type of a parameter is opaque, yet any parameter can be read and set using
 ** any of the supported base types. This deliberately keeps the door open for processing
 ** code that works with uniform types -- the approach taken by many media applications,
 ** where "everything is just a float" -- without forcing this simplification onto the
 ** representation of parameters. A Domain implicitly encodes the concrete value type
 ** and exposes a set of virtual functions to handle all supported value conversions.
 ** Implementing this interface creates a conversion matrix and allows to implement
 ** generic conversions by double-dispatch. Since virtual interfaces must be complete
 ** at compile time however, such an approach requires to define a finite set of
 ** supported parameter value types, which seems adequate, since the universe
 ** of possible values is limited anyway: elementary values in parameters
 ** must be primitive base types that can be created and destroyed
 ** without side effect.
 ** 
 ** @note in the design, the _domain_ of a parameter denotes the kind of value; the admissible
 **       range and the meaning of values is defined by the \ref Scale. As an interface, Domain
 **       is thus reduced to the conversion service, and is otherwise almost void of meaning.
 ** @todo 11/2026 compound values (vectors, colours, masks) and nominal scales were excluded
 **       from the prototype; these may change the roles of Domain and Scale again. A possible
 **       future change would be to move the double dispatch out of the common VTable and
 **       into the Parameter front-end, where the requested type is known at compile time.
 **       However, doing so would rule out opaque assignments to another given Parameter.    /////////////////TICKET #1449
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_DOMAIN_H
#define LIB_PAR_DOMAIN_H


#include "lib/par/spec.hpp"
#include "lib/par/provision.hpp"
#include "lib/meta/generator.hpp"
#include "lib/meta/trait.hpp"


namespace lib {
namespace par {
  
  
  /* ===== Type Handler Interface for generic parameter value access ===== */
  
  class HandlerBase
    : public Provision
    {
    public:
      void extractAs();
      void conform();
    };
  
  template<par_basetype X, class PAR>
  class TypeHandler
    : public PAR
    {
      public:
        virtual void extractAs (X& targetVal, ValBuff const& valBuff) const =0;
        virtual void conform (ValBuff& targetBuff, X const& srcVal)         =0;
        
        using PAR::extractAs;
        using PAR::conform;
    };
  
  
  /** build a generic visitor interface for all types in list */
  using TypeHandlerInterface = meta::InstantiateChained<BaseTypes::List, TypeHandler, HandlerBase>;
  
  
  /**
   * Interface: mark the allowed value domain of a parameter value.
   * The identity of the actual implementation can be used as type descriptor,
   * since all concrete full base domains are registered at compile time; the
   * virtual Domain interface exposes the possible conversions.
   * @todo 7/2026 not clear if we can support all conversions unconditionally,
   *       or if some notion of an _impossible conversion_ is required. It is
   *       clear however, that the access to an actual parameter **must fail**
   *       at compile time, if a sensible conversion can not be provided.
   */
  class Domain
    : public TypeHandlerInterface
    {
    public:
      virtual ~Domain();  ///< this is an interface
      
      /** policy/extension point: value conditioning. */
      template<typename X>
      X conformScale (X const& rawVal) { return rawVal; }
    };
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_DOMAIN_H*/
