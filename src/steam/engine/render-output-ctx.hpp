/*
  RENDER-OUTPUT-CTX.hpp  -  output control parameters for rendering

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

*/


/** @file render-output-ctx.hpp
 ** A configuration context with output control parameters for render processing.
 ** This context parameter store is associated with the [play/render process](\ref PlayProcess)
 ** and accessed from the [render node invocation](\ref RenderInvocation) to retrieve additional
 ** and context dependent settings for aspects beyond the automated parameters and the actual
 ** render function. Notably the output DataSink is abstracted and the corresponding target
 ** data buffer is exposed through this context.
 ** @see RenderOutputCtx_test
 */


#ifndef STEAM_ENGINE_RENDER_OUTPUT_CTX_H
#define STEAM_ENGINE_RENDER_OUTPUT_CTX_H

#include "steam/fixture/terms.hpp"
#include "vault/mem/buffhandle.hpp"
#include "vault/out/output-slot.hpp"
#include "vault/out/timings.hpp"
#include "lib/par/param-store.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/nocopy.hpp"

#include <utility>


namespace steam {
namespace engine{
  
  using lib::time::Time;
  using lib::time::FrameCnt;
  using fixture::StreamFlavour;
  using vault::mem::BuffHandle;
  using vault::out::Timings;
  using lib::par::ParamMap;
  
  
  
  /**
   * Render output control parameters and configuration details.
   * A reference to such a context is passed as the _target parameter_
   * through the render-job into the Render Node invocation:
   * - it provides a function to access the output buffer, thereby
   *   mapping the nominla-time, as given to the invocation, into
   *   an actual output frame/buffer number, by means of the
   *   \ref vault::out::Timings
   * - furthermore, a ParamMap handle is provided, so that the
   *   TurnoutSystem can bind to global control parameters for
   *   the play / render, e.g. enabling/disabling layers.
   */
  class RenderOutputCtx
    : util::MoveOnly
    {
      using Output = vault::out::OutputSlot::DataSink;
      Output sink_;
      Timings timings_;
      
    public:
      const ParamMap paramMap;
      const StreamFlavour flavour;
      
      RenderOutputCtx (Output sink, Timings timings, ParamMap params, StreamFlavour sflvr =StreamFlavour(0))
        : sink_{std::move(sink)}
        , timings_{std::move(timings)}
        , paramMap{params}
        , flavour{sflvr}
        { }
        
      BuffHandle
      claimOutputBuffer (Time nominalTime)
        {
          FrameCnt bufferID = timings_.getOutputFrame (nominalTime);
          return sink_.lockFrame (bufferID);
        }
    };
  
  
  
}} // namespace steam::engine
#endif /*STEAM_ENGINE_RENDER_OUTPUT_CTX_H*/
