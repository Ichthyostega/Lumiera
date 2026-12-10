/*
  RenderInvocation  -  Interface for creating processing nodes of various kinds

   Copyright (C)
     2008,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/


/** @file render-invocation.cpp
 ** Implementation details regarding the invocation of a single render node.
 ** @note RenderInvocation::invokeJobOperation() is the heart of the Lumiera Render Engine.
 ** 
 ** @todo WIP 12/2026 the actual Render-incovation is now complete and integrated.
 **       Several further topics need to be resolved, notably the generation of
 **       topology-based [cache-keys](\ref RenderInvocation::hashOfInstance).
 */


#include "steam/engine/turnout-system.hpp"
#include "steam/engine/render-invocation.hpp"
#include "steam/engine/output-ctx.hpp"


using vault::gear::JobParameter;
using lib::time::TimeValue;


namespace steam {
namespace engine {
  
  namespace { // Details...
    
  } // (END) Details...
  
  
//  using mobject::Placement;
//  using mobject::session::Effect;
  
  
  string
  RenderInvocation::diagnostic()  const
  {
    return "TODO ... what can the ExitNode tell us here?";    ///////////////////////////////////////////////TICKET #1367 : once we have a working draft of a node invocation, it should be possible to retrieve some Node-Spec here...
  }
  
  InvocationInstanceID
  RenderInvocation::buildInstanceID (HashVal)  const
  {
    return InvocationInstanceID();                     //////////////////////////////////////////////////////TICKET #1278 : so what do we need here for real, finally?
  }
  
  size_t
  RenderInvocation::hashOfInstance (InvocationInstanceID invoKey)  const
  {                                                          ////////////////////////////////////////////////TICKET #1295 : settle upon the parameters actually needed and decide what goes into this hash
    std::hash<size_t> hashCalc;
    HashVal res = hashCalc (invoKey.frameNumber);
    return res;
  }
  
  
  /** @note this builds a one-way off invocation state context
   *        and then activates the Render Node network with the
   *        coordinates and parameters passed through the job.
   */
  void
  RenderInvocation::invokeJobOperation (JobParameter invoParam)
  {
    REQUIRE (invoParam.sourceParam);
    REQUIRE (invoParam.targetParam);
    ProcNode & exitNode = * reinterpret_cast<ProcNode*> (invoParam.sourceParam);
    OutputCtx& outputCtx = * reinterpret_cast<OutputCtx*> (invoParam.targetParam);
                                                        /////////////////////////////////////////////////////TICKET #1287 : rework Job representation
    Time nomTime{TimeValue{invoParam.nominalTime}};    //////////////////////////////////////////////////////TICKET #1295 : how to represent the Job parameters actually (the raw-time is a consequence of using a plain-C-struct)
    uint nodePort = outputCtx.flavour;
    ProcessKey key{0};                                       ////////////////////////////////////////////////TICKET #1447 : Replace the ProcessKey by a parameter map
    
    BuffHandle outBuff = outputCtx.claimOutputBuffer(nomTime);
    ENSURE (outBuff.isValid());   // lock the destination
    
    // Trigger recursive Node invocation...
    outBuff = exitNode.pull (nodePort, outBuff, nomTime, key);
    outBuff.release();
  }      // ^^^ was already emitted() in the fix()-step
  
  
}} // namespace engine
