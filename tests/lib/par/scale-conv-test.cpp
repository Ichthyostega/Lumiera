/*
  ScaleConv(Test)  -  verify conversion of scale definitions

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file scale--conv-test.cpp
 ** unit test \ref ScaleConv_test
 ** _test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/param-type.hpp"
#include "lib/par/scale-conv.hpp"

//using test::roughEQ;


namespace lib {
namespace par {
namespace test{
  
  namespace {//Test helpers....
    
//    template<typename NUM>
//    constexpr NUM _MAX = std::numeric_limits<NUM>::max();
//    
//    template<typename NUM>
//    constexpr NUM _MIN = std::numeric_limits<NUM>::lowest();
//    
//    template<floating_point FLO>
//    constexpr FLO _EPSILON = std::numeric_limits<FLO>::epsilon();
    
  }//(End)Test helpers
  
  
  
  
  
  
  
  
  
  /**************************************************************************//**
   * @test demonstrate features and verify behaviour of value Scale definitions.
   *     - a par::Scale is a descriptor record with some feature configuration settings
   *     - some combination of setting marks specific scale features to be present
   *     - values can be _conformed_ to comply with the scale constraints
   *     - a Scale can be configured to maintain cyclic wrapping values
   *     - values defined on different scales can be _joined_ (numerically combined)
   *     - scales can be defined to be logarithmic, and work together with linear scales.
   */
  class ScaleConv_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          verify_Dispatch();
          verify_TypeConv();
          verify_MetricConv();
        }
      
      
      /** @test invoke scale conversion from a registered scale-ID
       * @todo WIP 11/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_Dispatch()
        {
          auto sID = ScaleRegistry::registerScale (Scale<int>{.minVal = -5, .maxVal = 23});
          
          CHECK (ScaleRegistry::getScale<int>(sID).maxVal == optional<int>{23});
          
          Provision::TypeID tID{sID};
          ScaleConv<double> converter;
          Scale<double> dScale = converter.transcribe (tID);
          
          CHECK (dScale.isValid());
          CHECK (-5.0 == *dScale.minVal);
          CHECK (23.0 == *dScale.maxVal);
          CHECK ( LIN ==  dScale.metric);
          CHECK (not dScale.defVal);
        }
      
      
      /** @test 
       * @todo WIP 11/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_TypeConv()
        {
        }
      
      
      /** @test 
       * @todo WIP 11/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_MetricConv()
        {
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ScaleConv_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
