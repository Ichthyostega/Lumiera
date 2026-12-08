/*
  Timings(Test)  -  document and verify basic frame step timings

   Copyright (C)
     2012,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file dispatcher-interface-test.cpp
 ** unit test \ref Timings_test
 ** 
 ** @warning as of 5/2023 planning-chunk generation is reworked ///////////////////////////////////////////TICKET #1301 : factor out RenderDrive
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"

#include "vault/out/timings.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/time/timequant.hpp"
//#include "lib/format-cout.hpp"
//#include "lib/util-coll.hpp"
#include "lib/util.hpp"
#include "test/diagnostic-output.hpp"//////////////TODO

//#include <functional>
//#include <vector>

using test::Test;
using util::isnil;
//using std::vector;
//using std::function;


namespace vault {
namespace out   {
namespace test  {
  
  using lib::time::FSecs;
  using lib::time::FrameCnt;
  using lib::time::FrameRate;
  using lib::time::Duration;
  using lib::time::Offset;
  using lib::time::Time;
  using lib::time::PQuant;
  using lib::time::FixedFrameQuantiser;
  
  namespace { // Test fixture...
    
    /* == test parameters == */
    
    uint const START_FRAME (10);
    
    
    FSecs
    randTicks()
    {
      return FSecs{1 + rani(600), 1 + rani(600)};
    }

  } // (End) Test fixture
  
  
  
  
  /***************************************************************//**
   * @test document and verify frame timing calculations, which are
   *       used in the Player / engine::Dispatcher, to translate a CalcStream
   *       into individual node jobs.
   * @see TimingConstraints_test
   */
  class Timings_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          seedRand();
           verify_simpleFrameStep();
           verify_next_startPoint();
           verify_outputFrameAnchor();
           verify_realTime_binding();
        }
      
      
      /** @test perform the basic dispatch step
       *  and verify the generated frame coordinates
       */
      void
      verify_simpleFrameStep()
        {
          Timings timings{FrameRate::PAL};
          CHECK (timings.getOrigin() == Time::ZERO);
          
          ENSURE (START_FRAME == 10);
          CHECK (timings.getFrameStartAt(START_FRAME)   == Time::ZERO + Duration(10, FrameRate::PAL));
          CHECK (timings.getFrameStartAt(START_FRAME+1) == Time::ZERO + Duration(11, FrameRate::PAL));
        }
      
      
      /** @test detect boundaries of frame planning chunks for arbitrary chunk duration.
       */
      void
      verify_next_startPoint()
        {
          Timings timings{FrameRate::PAL};
          Time refPoint{randTicks()};
          
          FrameCnt startFrame = timings.getBreakPointAfter (refPoint);
          Time frameStart = timings.getFrameStartAt(startFrame);
          
          Duration frameDuration (1, FrameRate::PAL);
          
          CHECK (frameStart >= refPoint);
          CHECK (frameStart <  refPoint + frameDuration);
        }
      
      
      /** @test translate a nominal time into the output buffer number of a running output-system
       *      - mark that the output starts rolling at the nominal frame number 50
       *      - since we use a 25fps-grid, this implies that the a nominal time ≡ 2sec
       *        will be mapped to output buffer #0
       *      - verify that in-between times are mapped to the next lower grid point
       */
      void
      verify_outputFrameAnchor()
        {
          FrameCnt startFrame{50};
          Timings timings{FrameRate::PAL, startFrame};
          
          CHECK ( 0 == timings.getOutputFrame (Time( 0,2)));
          CHECK (25 == timings.getOutputFrame (Time( 0,3)));
          CHECK (25 == timings.getOutputFrame (Time( 5,3)));
          CHECK (26 == timings.getOutputFrame (Time(40,3)));
        }
      
      
      /** @test establish a relation to real wall-clock time and
       *        verify the two possible modes how to anchor the output start frame.
       *      - demonstrate how the link to real-time can be used to get a
       *        deadline specification in wall-clock time.
       *      - adjust for output start at a fixed given time; with this model
       *        several output streams running in parallel will all start with
       *        a grid precisely aligned to the fixed start time, which implies
       *        to adjust the internal quantisation grid accordingly
       *      - the second, alternative model is to retain the grid alignment
       *        as originally defined, i.e. aligned to some grid anchor point.
       *        In this case, the output can not always start at precisely the
       *        given time, but will start at the closest grid point _before_
       *        that time; this requires _downstream software_ that can handle
       *        such a per-stream offset properly, but has the benefit that
       *        partial renders of some time range can be stitched together
       *        seamlessly, when taking the grid origins into account.
       */
      void
      verify_realTime_binding()
        {
          PQuant timelineGrid{new FixedFrameQuantiser{FrameRate::PAL, Time{500,5}}};
          CHECK (timelineGrid->timeOf(0) == Time(FSecs(1,2)+5));                 // reproduces the defined grid origin
          CHECK (timelineGrid->timeOf(1) == Time(FSecs(1,2)+5+FSecs(1,25)));     // one frame ≙ 40ms
          CHECK (timelineGrid->gridPoint(Time(FSecs(6))) == 12);                 // ½ sec later would be 12.5 frames ⟼ always quantised to the left
          
          // setup Timings to link nominal grid origin to wall-clock ≡ 1min
          Time realTimeAnchor{0,60};
          Timings timings{timelineGrid, realTimeAnchor};
          CHECK (timings.getOrigin() == Time(FSecs(1,2)+5));                     // reproduces the grid origin as defined
          
          // retrieve deadlines in wall-clock time...
          CHECK (Time(FSecs(60)) == timings.getTimeDue(0));
          CHECK (Time(FSecs(64)) == timings.getTimeDue(100));                    // 100 frames ≙ 4sec later
          
          
          // Adjust for a fixed given output start point
SHOW_EXPR(timings.getOrigin())
          CHECK (     -50+12  == timings.startOutputAt (Time(FSecs(4))));        // specify that output must start at nominal-time ≔ 4sec (before grid origin!)
SHOW_EXPR(timings.getOrigin())
          CHECK (Time(520, 5) == timings.getOrigin());                           // this would land in the middle of a frame ⟹ shift grid by +½ frame
          CHECK (Time( 20,60) == timings.getTimeDue(0));                         // NOTE: relation to wall-clock was retained, thus deadline is 20ms later
          CHECK (Time( 20,64) == timings.getTimeDue(100));
SHOW_EXPR(timings.getTimeDue(-50+12))
          CHECK (Time(500,58) == timings.getTimeDue(-50+12));                    // deadline at output start point is -1½ sec earlier, matching exactly
          CHECK (Time(  0, 4) == timings.getFrameStartAt(-50+12));               // ...and the nominal time at the anchor point is precisely reproduced
SHOW_EXPR(timings.getOutputFrame (Time( 0,4)))
          CHECK (          0  == timings.getOutputFrame (Time( 0,4)));
          CHECK (         25  == timings.getOutputFrame (Time( 0,5)));           // nominal-time mapped onto output buffer numbers as defined
          CHECK (         25  == timings.getOutputFrame (Time( 3,5)));
          CHECK (         26  == timings.getOutputFrame (Time(40,5)));
          CHECK (      25+12  == timings.getOutputFrame (Time(500,5)));          // the original position of the grid origin sits in the middle of an output frame
          CHECK (      25+13  == timings.getOutputFrame (Time(520,5)));          // and here is the start of the next output frame
          
          // Such adjustments always shift the grid forward
          CHECK (      -1     == timings.startOutputAt (Time(FSecs(1,2)+5)));    // repeat such a spec, now to start precisely where the origin was previously
          CHECK (Time(540, 5) == timings.getOrigin());                           // however that would land in the middle of a frame ⟹ further grid shift +½fr
          CHECK (Time(  0,60) == timings.getTimeDue(-1));                        // thus nominal frame #0 lands exactly at the defined start of output
          CHECK (Time( 40,60) == timings.getTimeDue( 0));
          CHECK (Time( 40,61) == timings.getTimeDue(25));
          CHECK (Time(500, 5) == timings.getFrameStartAt(-1));
          CHECK (Time(540, 5) == timings.getFrameStartAt( 0));
          CHECK (          0  == timings.getOutputFrame (Time(500,5)));
          CHECK (          1  == timings.getOutputFrame (Time(540,5)));
          CHECK (         25  == timings.getOutputFrame (Time(500,6)));
          CHECK (         25  == timings.getOutputFrame (Time(520,6)));
          CHECK (         26  == timings.getOutputFrame (Time(540,6)));
          
          
          // The alternative sync method is to keep the grid and start output a bit earlier
          CHECK (     -50+11  == timings.startOutputBefore (Time(FSecs(4))));    // start at the frame that contains nominal-time ≔ 4sec (before grid origin!)
          CHECK (Time(540, 5) == timings.getOrigin());                           // No grid shift for this method, although sync point now lands in the middle of a frame
          CHECK (Time( 40,60) == timings.getTimeDue(  0));                       // relation to wall-clock is unaltered (but grid was shifted two times by +20ms already)
          CHECK (Time( 80,60) == timings.getTimeDue(  1));
          CHECK (Time( 40,64) == timings.getTimeDue(100));
          CHECK (Time(480,58) == timings.getTimeDue(-50+11));                    // NOTE: the deadline of the nominal start frame lands -20ms before the defined sync point
          CHECK (Time(520,58) == timings.getTimeDue(-50+12));
          CHECK (Time(980, 3) == timings.getFrameStartAt(-50+11));               // ...and this is just the grid point where output starts
          CHECK (          0  == timings.getOutputFrame (Time(980,3)));          // so the output stream just starts -20ms before the sync point
          CHECK (          0  == timings.getOutputFrame (Time(  0,4)));          // ...so that the sync point itself occurs within the first output frame
          CHECK (          1  == timings.getOutputFrame (Time( 20,4)));
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (Timings_test, "unit engine");
  
  
  
}}} // namespace vault::out::test
