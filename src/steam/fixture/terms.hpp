/*
  TERMS.hpp  -  the terms and definitions for using the Fixture

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file terms.hpp
 ** Common terms, marker data types and definitions used with the Fixture.
 ** Lumiera is built around _two core models_ — the Session is high-level
 ** and speaks in terms of the domain, while the Render Node network is
 ** low-level and provides pre-aranged abstracted computation paths,
 ** which tap back into media computation libraries. The Builder
 ** translates between both worlds, similar to a language compiler:
 ** it reads the high-level-Model and generates a `Fixture` as the
 ** backbone of the low-level Render Node mesh.
 ** 
 ** This header provides the common vocabulary used by many parts of the
 ** Render engine and the Builder, to express a connection to the Fixture.
 ** 
 ** @ingroup fixture
 ** @todo WIP-WIP 2026 Playback-Vertical-Slice will at least link to the base structure
 **       of the fixture, and settle thereby what this entails. Furthermore, a simple
 **       render job will use this as backing structure for computations.
 */


#ifndef STEAM_FIXTURE_TERMS_H
#define STEAM_FIXTURE_TERMS_H

#include "lib/time/timevalue.hpp"
#include "lib/meta/util.hpp"



namespace steam {
namespace fixture {
  
  using ModelPortIDX = lib::meta::Tinted<uint>;
  using StreamFlavour = lib::meta::Tinted<uint>;
  
  
  
}} // namespace steam::fixture
#endif /*STEAM_FIXTURE_TERMS_H*/
