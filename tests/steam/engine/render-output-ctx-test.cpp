/*
  RenderOutputCtx(Test)  -  verify invocation context for render engine output
  
   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>
  
  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file render-output-ctx-test.cpp
 ** unit test \ref RenderOutputCtx_test
 */


#include "test/run.hpp"
#include "steam/engine/render-output-ctx.hpp"
#include "vault/out/diagnostic-output-slot.hpp"
#include "lib/time/timevalue.hpp"


namespace steam {
namespace engine{
namespace test  {
  
  using vault::out::Timings;
  using lib::par::ParamStore;
  using lib::par::Parameter;
  
  using lib::time::FrameRate;
  using lib::time::Time;
  
  
  
  
  /*************************************************************************//**
   * @test demonstrate setup of the output-context used for render-invocation.
   * @see RenderInvocatoin_test
   * @see OutputSlotProtocol_test
   * @see Timings_test::verify_outputFrameAnchor()
   */
  class RenderOutputCtx_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          use_outputCtx();
        }
      
      
      /** @test demonstrate the constituents of the output-contex
       *      - use a mock output-connection to provide some buffer space for test
       *      - setup render-timings with 25fps, by default starting output at time ≡ 0sec
       *      - also implant some control parameter
       *      - build the RenderOutputCtx and demonstrate buffer- and parameter access.
       */
      void
      use_outputCtx()
        {
          // need an already established and running output connection
          vault::out::DiagnosticOutputSlot oSlot;
          auto dummySink = * oSlot.getOpenedSinks();
          
          // frame timings and alignment to the output connection
          Timings renderTimings{FrameRate::PAL};
          
          // control parameter for global aspects (like layer visibility)
          ParamStore globalParams;
          globalParams.emplace ("mayhem", Parameter::forValue(13).build());
          
          RenderOutputCtx outputCtx{dummySink, renderTimings, ParamMap{globalParams}};
          
          // demonstrate usage from within node-invocation
          BuffHandle buff = outputCtx.claimOutputBuffer (Time{42,0});
          buff.accessAs<int64_t>() =outputCtx.paramMap["mayhem"].getVal<int64_t>();
          buff.release();
          
          CHECK (not watch(oSlot).feed(0).frame(0).wasLocked());
          CHECK (    watch(oSlot).feed(0).frame(1).wasLocked());
          CHECK (not watch(oSlot).feed(0).frame(2).wasLocked());
          
          CHECK (13 == watch(oSlot).feed(0).frame(1).accessAs<int64_t>());   // note: buffer was zero-initialised
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER(RenderOutputCtx_test, "unit engine");
  
}}} // namespace steam::engine::test
