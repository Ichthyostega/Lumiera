/*
  PROVISION.hpp  -  determine how a parameter's value is given

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file provision.hpp
 ** Interface: the fundamental and minimal representation of an opaque Parameter.
 ** Each parameter has a _base value_ and a time-based current value. The latter
 ** is retrieved by evaluating an automation function. Additionally, a connection
 ** can be made to another Provision, which is how Automation gets attached.
 ** While Provision thus outlines the fundamental concept of »a Parameter«,
 ** it abstracts away essential traits, like the actual type and Scale
 ** of values, or the ability of adjustments and connections.
 ** 
 ** Generally speaking, it is assumed that the client obtains specific knowledge
 ** regarding the required functionality and data values; Parameter types should
 ** be handled by defining _Prototypes_, while automation sources should be built
 ** and wired, and then kept at a stable location as long as needed. The actual
 ** management of the implementing entities reaches beyond the scope of this
 ** fundamental concept. Notably, there is a »one-way route«: the setup must happen
 ** from a scope that still knows the compile-time types, since there is no way back
 ** from the opaque representation to the typed form.
 ** 
 ** # Contract
 ** Values are passed through opaque buffers (\ref ValBuff), and all arguments must match
 ** the actual (undisclosed) value type of the Provision implementation. This is ensured
 ** when making a connection, by checking the \ref Provision::TypeID, and then relied upon
 ** on each access -- _checked at connect, trusted at pull._ Thus Provision is a powerful,
 ** but _internal_ interface, acting as the universal glue between parameters and sources.
 ** Clients should rather use the \ref Parameter front-end and the builders defined in
 ** param-source.hpp, which ensure type compatibility. Connecting and disconnecting is
 ** considered a structural change, to be performed during setup.
 ** @warning there is deliberately **no synchronisation**.
 ** @see Provision_test
 ** 
 ** @todo design draft as of 11/2026, requires validation through actual use.
 */


#ifndef LIB_PAR_PROVISION_H
#define LIB_PAR_PROVISION_H


#include "lib/error.hpp"
#include "lib/time/timevalue.hpp"


namespace lib {
namespace par {
  
  using time::Time;
  
  /** Marker for an opaque value buffer with
   *  undisclosed size and content type */
  struct ValBuff { /*placeholder*/ };
  
  
  template<typename X>
  constexpr inline ValBuff&
  asValBuff (X& something)
  {
    void* rawMem{& something};
    return * static_cast<ValBuff*> (rawMem);
  }
  
  template<typename X>
  constexpr inline ValBuff const&
  asValBuff (X const& something)
  {
    void const * rawMem{& something};
    return * static_cast<ValBuff const *> (rawMem);
  }
  
  template<typename X>
  constexpr inline X&
  asValue (ValBuff& storage)
  {
    void* rawMem{& storage};
    return * static_cast<X*> (rawMem);
  }
  
  template<typename X>
  constexpr inline X const&
  asValue (ValBuff const& storage)
  {
    void const * rawMem{& storage};
    return * static_cast<X const *> (rawMem);
  }
  
  
  template<size_t bytes>
  struct ValBuffStorage
    : ValBuff
    {
      std::byte data[bytes];
    };
  
  
  
  
  /**
   * Interface: access to a parameter's value, to adjust or evaluate automation.
   * Conceptually, the value is decomposed into a _base value_ and possibly a
   * time-controlled adjustment (automation). The base value can be retrieved and
   * (optionally) adjusted, while the current time-based value is the result of
   * function evaluation. In some cases, this function is [attached](\ref #connect)
   * as an _overlay Provision_ that can be rewired dynamically.
   * 
   * Any parameter value is implicitly associated with a Type that defines the
   * underlying [value domain](\ref Domain) and possibly a \ref Scale that
   * defines range limits and metric constraints.
   * @remark the value access and manipulation works _backwards_ from an implicit
   *         value that is conceptually located _within_ this provision towards
   *         a ValBuff for external access. The reason for this indirect
   *         formulation is that the »value« is assumed to comply to some data type,
   *         which however remains an opaque internal detail and is not disclosed.
   * @note Provision is the minimal conceptualisation of several features,
   *         and can be implemented in various ways, including some optional
   *         features. A Provision thus marks an abstracted capability and
   *         effectively requires that the user knows, at setup time, what
   *         flavour of manipulation and interoperation is required.
   */
  class Provision
    {
    public:
      virtual ~Provision(); ///< this is an interface
      
      /** retrieve the _base value_ of this »parameter« */
      virtual void
      extractInto (ValBuff&)  const
        { /*NOP*/ }
      
      /** join a time-based overlay evaluation on top
       *  of the given Value, output into Buffer
       * @warning value semantics are mandatory when implementing
       *  this function; it is explicitly allowed to pass _the same buffer_
       *  in both arguments, yet the overall result must overwrite the buffer.
       */
      virtual void
      joinAt (Time, ValBuff const&, ValBuff&)  const
        { /*NOP*/ }
      
      /** set the _base value_ from the passed _opaque value_
       * @throw lumiera::error::Logic when not supported
       */
      virtual void
      setValFrom (ValBuff const&)
        {
          throw lumiera::error::Logic{"Parameter not adjustable"};
        }
      
      /** @return true when the base value can be adjusted */
      virtual bool
      canAdapt()  const
        {
          return false;
        }
      
      /** connect to another Provision that acts as _overlay_ */
      virtual bool connect (Provision const&)                =0;
      
      /** disconnect from any overlay */
      virtual void disconnect()                              =0;
       
      /** @internal opaque value type and scale marker */
      class TypeID;
      virtual TypeID getType()  const                        =0;
    };
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_PROVISION_H*/
