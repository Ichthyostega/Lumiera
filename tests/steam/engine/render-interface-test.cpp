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
#include "lib/util.hpp"

#include "vault/gear/job.h"
#include "lib/time/timevalue.hpp"
#include "steam/engine/node-builder.hpp"
#include "steam/engine/render-invocation.hpp"
#include "vault/out/diagnostic-output-slot.hpp"


namespace steam {
namespace engine{
namespace test  {
  
  using vault::out::Timings;
  using lib::par::ParamStore;
  
  using lib::time::FrameRate;
  using lib::time::FSecs;
  using lib::time::Time;
  
  
  
  
  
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
          invoke_withFlavour();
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
          
          OutputCtx outputCtx{sink0, renderTimings, ParamMap{globalParams}};
          
          // setup all invocation parameters...
          lumiera_jobParameter param;
          param.nominalTime = _raw(Time{FSecs(5)});
          param.sourceParam = reinterpret_cast<size_t> (&exitNode);
          param.targetParam = reinterpret_cast<size_t> (&outputCtx);
          
          
          // JobFunctor to perform the render-invocation...
          RenderInvocation invoker;
          invoker.invokeJobOperation (param);
          
          CHECK (not watch(oSlot).feed(0).frame(124).wasLocked());
          CHECK (    watch(oSlot).feed(0).frame(125).wasLocked());
          CHECK (not watch(oSlot).feed(0).frame(126).wasLocked());
          
          CHECK (randNum == watch(oSlot).feed(0).frame(125).accessAs<int>());
        }
      
      
      /** @test pass a StreamFlavour to select the corresponding Node-port
       *      - use a render-function with an additional parameter
       *      - build the node for this test with two Node-ports
       *      - set the parameter to a distinct value for each
       *      - verify numerically that the right one was invoked.
       * @remark Basically we can render a \ref ModelPort, which is a usable
       *   OutputDesignation, as determined by the Builder. But there might be
       *   some variations to _essentially the same pipeline_ — like retrieving
       *   only some sound channel, or rendering a lower resolution of the image.
       *   Such variations are optional, and are represented as distinct »ports«
       *   on the Render Node. The invocation structure must also be structurally
       *   the same for all these variants (the same prerequisites in the JobTicket).
       *   A StreamFlavour parameter is passed from the CalcStream through the
       *   OutputCtx, and used in the actual innovation to select the Node port.
       */
      void
      invoke_withFlavour()
        {
          int randNum{rani(1000)};
          int spice{1 + 1000*rani(5)};
          auto fun = [&](int flavour, int* buff){ *buff = randNum + flavour; };
          
          
          ProcNode exitNode{prepareNode("Test")
                              .preparePort()
                                .invoke("fun(juicy)", fun)
                                .completePort()
                              .preparePort()
                                .invoke("fun(spicy)", fun)
                                .setParam(spice)
                                .completePort()
                              .build()};
          
          vault::out::DiagnosticOutputSlot oSlot;
          auto sink0 = * oSlot.getOpenedSinks();
          
          StreamFlavour spicyFlavour{1};

          Timings renderTimings{FrameRate::PAL};
          ParamStore globalParams;
          
          OutputCtx outputCtx{sink0, renderTimings, ParamMap{globalParams}, spicyFlavour};
          
          lumiera_jobParameter param;
          param.nominalTime = _raw(Time{FSecs(5)});
          param.sourceParam = reinterpret_cast<size_t> (&exitNode);
          param.targetParam = reinterpret_cast<size_t> (&outputCtx);
          
          RenderInvocation invoker;
          invoker.invokeJobOperation (param);
          
          CHECK (randNum + spice == watch(oSlot).feed(0).frame(125).accessAs<int>());
        }
      
      
      /** @test pass a dynamic parameter keyed by name-ID through the TurnoutSystem.
       *      - this time, a parameter-functor is woven into the invocation
       *      - this functor retrieves a dynamic par::Parameter via name-ID "dynPar"
       *      - the actual parameter can be bound late and could vary for each invocation,
       *        without having to adapt the node-pipeline
       * @see NodeOpera_test::invokeParam() for a demonstration of the two ways
       *      to pass parameters into the invocation (binding directly, and via TurnoutSystem)
       */
      void
      invoke_withParameters()
        {
          auto procFun = [](int param, int* outBuff){ *outBuff = param; };
          auto paramFun = [](TurnoutSystem& tSys) { return tSys.param("dynPar").getVal<int>(); };
          
          // A Render Node using both procFun and paramFun...
          ProcNode exitNode{prepareNode("Test")
                              .preparePort()
                                .invoke("fun()", procFun)
                                .attachParamFun (paramFun)
                                .completePort()
                              .build()};
          
          // Note: the parameter config is dynamic — can change after the node is built
          int randNum{rani(1000)};
          
          // expose a dynamic parameter under the expected name-ID "dynPar"
          ParamStore globalParams;
          globalParams.emplace ("dynPar", Parameter::forValue(randNum).build());
          
          vault::out::DiagnosticOutputSlot oSlot;
          auto sink0 = * oSlot.getOpenedSinks();
          Timings renderTimings{FrameRate::PAL};
          
          OutputCtx outputCtx{sink0, renderTimings, ParamMap{globalParams}};
          
          lumiera_jobParameter param;
          param.nominalTime = _raw(Time{40,0});
          param.sourceParam = reinterpret_cast<size_t> (&exitNode);
          param.targetParam = reinterpret_cast<size_t> (&outputCtx);
          
          RenderInvocation invoker;
          invoker.invokeJobOperation (param);
          
          CHECK (not watch(oSlot).feed(0).frame(0).wasLocked());
          CHECK (    watch(oSlot).feed(0).frame(1).wasLocked());
          CHECK (not watch(oSlot).feed(0).frame(2).wasLocked());
          
          CHECK (randNum == watch(oSlot).feed(0).frame(1).accessAs<int>());
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER(RenderInterface_test, "unit engine");
  
}}} // namespace steam::engine::test
