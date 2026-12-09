/*
  RenderInterface(Test)  -  verify invocation structure of the render node network
  
   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>
  
  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file render-interface-test.cpp
 ** unit test \ref RenderInterface_test
 */


#include "test/run.hpp"
//#include "test/test-helper.hpp"
#include "lib/util.hpp"

#include "vault/gear/job.h"
#include "vault/real-clock.hpp"
#include "lib/time/timevalue.hpp"
#include "steam/engine/node-builder.hpp"
#include "steam/engine/render-invocation.hpp"
#include "vault/out/diagnostic-output-slot.hpp"
#include "vault/mem/naive-buffer-setup.hpp"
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
  
  
  namespace { // test fixture: scheduling a dummy job operation...
    
    
    Time TEST_START_TIME (vault::RealClock::now());
    const Duration TEST_FRAME_DURATION(FSecs(1,2));
    
    inline Offset
    dummyFrameStart (uint frameNr)
    {
      return frameNr * TEST_FRAME_DURATION;
    }
  
  } //(End) test fixture
  
  
  
  
  
  
  /***********************************************************************************//**
   * @test demonstrate setup and invocation of the JobFunctor for Render Node invocation.
   * @see render-invocation.hpp
   * @see NodeOpera_test
   */
  class RenderInterface_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          seedRand();
          
          invoke_simpleNode();
          invoke_withParameters();
        }
      
      
      /** @test demonstrate all ingredients for a render invocation:
       *      - use a simple setup with test services and heap allocation
       *      - use just a generator function that outputs a (known) random number
       */
      void
      invoke_simpleNode()
        {
          int randNum{rani()};
          auto fun = [&](int* buff){ *buff = randNum; };
          
          
          ProcNode exitNode{prepareNode("Test")
                              .preparePort()
                                .invoke("fun()", fun)
                                .completePort()
                              .build()};
          
          vault::out::DiagnosticOutputSlot oSlot;
          auto sink0 = * oSlot.getOpenedSinks();

          Timings renderTimings{FrameRate::PAL};
          ParamStore globalParams;
          
          RenderOutputCtx outputCtx{sink0, renderTimings, ParamMap{globalParams}};
          
          RenderInvocation invoker;
          
          lumiera_jobParameter param;
          param.nominalTime = _raw(Time{FSecs(5)});
          param.sourceParam = reinterpret_cast<size_t> (&exitNode);
          param.targetParam = reinterpret_cast<size_t> (&outputCtx);
          
          invoker.invokeJobOperation (param);
          
          UNIMPLEMENTED ("verify the simplest possible node invocation");
        }
      
      
      void
      invoke_withParameters()
        {
          UNIMPLEMENTED ("demonstrate a realistic setup, including link to a parameter-network");
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER(RenderInterface_test, "unit engine");
  
}}} // namespace steam::engine::test
