/*
  NOM-SET.hpp  -  nominal scale domain

   Copyright (C)
     2026             Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file nom-set.hpp
 ** Collection of identifiers to constitute the domain for a nominal or ordinal scale.
 ** The scale descriptor is used as delegate from the ParamType descriptor and maintained
 ** within a global registry for sake of deduplication. It is expected that a lot of parameters
 ** will share some common scales, like e.g. percentage values or decibels. The setup of a scale
 ** may limit the value range, provide hints for the UI representation -- yet may possibly also
 ** encompass nominal scales that comprise a selection of ID values.
 ** 
 ** @todo in Autumn 2026, the decision was made to postpone the topic of »nominal scales«.
 **       The following points are hereby acknowledged:
 **       - Nominal and ordinal scales are a reality in our domain and must be supported.
 **       - we need the ability to represent the selection of an enumerator as "parameter" / "setting"
 **       - furthermore, automation must also support a dynamic selection / toggle of such settings
 **       - the parameter will only store the encoding, yet somehow link to a [mapping table](\ref par::NomSet)
 **       - As it stands, the both the fundamental interface (par::Provision) as well as the actual
 **         usage interface par::Parameter are focused on _value like data_; a separate and extended
 **         interface will be necessary to handle the encoding / decoding of nominal enumerators.
 **       - The question how such an interface can be integrated was deliberately ignored in the design!
 **       - A hard requirement is the ability to add nominal scales and mapping tables dynamically,
 **         within the scope of a project and to derive a stable persistent representation.
 */


#ifndef LIB_PAR_NOM_SET_H
#define LIB_PAR_NOM_SET_H


#include "lib/par/spec.hpp"


namespace lib {
namespace par {
  
  
  
  /**
   * Interface: describe the properties of a value scale to use for parameters,
   * including range limits and metric (linear, logarithmic). The core operation
   * is to conform a value to this specific scale.
   * @remark as of 09/2026, the preliminary understanding is that this is a mapping table
   *         that allows to encode/decode enumerators into a integral-value representation.
   * @todo not clear if we want a virtual interface here....?
   */
  class NomSet
    {
    public:
    };
  
  
  
}} // namespace lib::par
#endif /*LIB_PAR_NOM_SET_H*/
