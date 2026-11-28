/*
  TURNOUT-SYSTEM.hpp  -  Encapsulation of the state corresponding to a render calculation

   Copyright (C)
     2024,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file turnout-system.hpp
 ** The actual state of a rendering evaluation parametrised for a single job.
 ** The rendering of frames is triggered from a render job, and recursively retrieves data
 ** from predecessor Render Nodes, prepared, configured and interconnected by the Builder.
 ** Some stateful aspects can be involved into this recursive evaluation, beyond the data
 ** passed directly through the recursive calls and interconnected data buffers. Notably,
 ** some operations need direct call parameters, e.g. the frame number to retrieve or
 ** the actual parametrisation of an effect, which draws from _parameter automation._
 ** Moreover, when rendering interactively, parts of the render pipeline may be
 ** changed dynamically by mute toggles or selecting an output in the viewer's
 ** _Switch Board._
 ** 
 ** The TurnoutSystem is related to the actual invocation and is created dynamically,
 ** while connecting to all the pre-existing \ref Turnout elements, sitting in the ports
 ** of those render nodes touched by the actual render invocation. It acts as mediator and
 ** data exchange hub, while gearing up the actual invocation to cause calculation of media data
 ** in the render nodes connected below, passing coordination parameters alongside.
 ** @todo WIP-WIP-WIP 12/2024 now combining the draft from 2009 / 2012 with recent engine development
 */


#ifndef STEAM_ENGINE_TURNOUT_SYSTEM_H
#define STEAM_ENGINE_TURNOUT_SYSTEM_H


#include "lib/nocopy.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/hetero-data.hpp"

#include <optional>


namespace steam  {
namespace engine {
  
  using lib::time::Time;
  using ProcessKey = uint64_t;  /////////////////////////////////////////////////////////////////////////////TICKET #1447
  

  /**
   * Communication hub to coordinate and activate the »Render Node Network« performance.
   * An instance will be created on the stack for each evaluation of a [render job](\ref RenderInvocation).
   * It provides access to common invocation parameters, an extension system to register further _data slots,_
   * and initiates the recursive pull()-call into the render node network as attached for this call.
   */
  class TurnoutSystem
    : util::NonCopyable
    {
    public:
      using FrontBlock = lib::HeteroData<Time,ProcessKey>;
      enum {SLOT_TIME = 0
           ,SLOT_KEY  = 1
           };
      
    private:
      FrontBlock invoParam_;
      
    public:
      TurnoutSystem (Time absoluteNominalTime, ProcessKey procKey =0)    ////////////////////////////////////TICKET #1447 : replace ProcessKey by a ParamMap
        : invoParam_{FrontBlock::build (absoluteNominalTime,procKey)}
        { }
      
      Time
      getNomTime()
        {
          return invoParam_.get<SLOT_TIME>();
        }
      
      ProcessKey
      getProcKey()
        {
          return invoParam_.get<SLOT_KEY>();
        }
      
      /**
       * get parameter from extension block,
       * as configured by the provided getter functor
       * @remark convenience front-end, will deflect to #retrieveData
       * @warning only works if an extension block has been attached,
       *          terminates with unexpected exception else.
       */
      template<class ACC>
      auto&
      get (ACC const& getter)
        {
          return getter.getParamVal (*this);
        }
      
      
      /** attach an extension block with further parameters
       *  as HeteroData-chain to the embedded FrontBlock
       * @note structural properties must match, which
       *       is ensured when using a ParamBuildSpec.
       */
      template<class CHAIN>
      void
      attachChainBlock (CHAIN& chainBlock)
        {
          chainBlock.linkInto (invoParam_);
        }
      
      template<class CHAIN>
      void
      detachChainBlock (CHAIN& chainBlock)
        {
          chainBlock.detachFrom (invoParam_);
        }
      
      /** @internal forward the call from a low-level accessor
       *            to the embedded anchor data block */
      template<class ACC>
      auto&
      retrieveData (ACC const& getter)
        {
          return getter(invoParam_);
        }
    };
    
    
}} // namespace steam::engine
#endif /*STEAM_ENGINE_TURNOUT_SYSTEM_H*/
