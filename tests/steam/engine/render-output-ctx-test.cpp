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
//#include "test/test-helper.hpp"
//#include "lib/util.hpp"

//#include "vault/gear/job.h"
//#include "vault/real-clock.hpp"
#include "lib/time/timevalue.hpp"
#include "steam/engine/render-output-ctx.hpp"
#include "vault/out/diagnostic-output-slot.hpp"
//#include "vault/mem/naive-buffer-setup.hpp"
//#include "steam/engine/mock-dispatcher.hpp"


namespace steam {
namespace engine{
namespace test  {
  
//  using util::isSameObject;
  
  using vault::out::Timings;
  using lib::par::ParamStore;
  
  using lib::time::FrameRate;
  using lib::time::Duration;
  using lib::time::Offset;
  using lib::time::FSecs;
  using lib::time::Time;
  
//  using steam::engine::test::MockJob;
  
  
  namespace { // test fixture ...
  
  } //(End) test fixture
  
  
  
  
  
  
  /***********************************************************************************//**
   * @test demonstrate setup and invocation of the JobFunctor for Render Node invocation.
   * @see render-invocation.hpp
   * @see NodeOpera_test
   */
  class RenderOutputCtx_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          seedRand();
        }
      
      
      /** @test demonstrate all ingredients for a render invocation:
       *      - use a simple setup with test services and heap allocation
       *      - use just a generator function that outputs a (known) random number
       */
      void
      buildOutputCtx()
        {
          // need an already established and running output connection
          vault::out::DiagnosticOutputSlot oSlot;
          auto dummySink = * oSlot.getOpenedSinks();
          
          // frame timings and alignment to the output connection
          Timings renderTimings{FrameRate::PAL};
          
          // control parameter for global aspects (like layer visibility)
          ParamStore globalParams;
          
          RenderOutputCtx outputCtx{dummySink, renderTimings, ParamMap{globalParams}};
          UNIMPLEMENTED ("the simplest setup context for render engine output");
        }
      
      
      void
      invoke_withParameters()
        {
          UNIMPLEMENTED ("demonstrate a realistic setup, including link to a parameter-network");
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER(RenderOutputCtx_test, "unit engine");
  
}}} // namespace steam::engine::test
