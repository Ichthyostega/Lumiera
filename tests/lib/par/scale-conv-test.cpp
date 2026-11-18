/*
  ScaleConv(Test)  -  verify conversion of scale definitions

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file scale-conv-test.cpp
 ** unit test \ref ScaleConv_test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/param-type.hpp"
#include "lib/par/scale-conv.hpp"
#include "test/diagnostic-output.hpp"//////////TODO


namespace lib {
namespace par {
namespace test{
  
  namespace {//Test helpers....
    
    template<typename NUM>
    constexpr NUM _MAX = std::numeric_limits<NUM>::max();
    
    template<typename NUM>
    constexpr NUM _MIN = std::numeric_limits<NUM>::lowest();
    
  }//(End)Test helpers
  
  
  
  
  
  
  
  /*****************************************************************************//**
   * @test verify conversion of Scale definitions.
   *     - dynamic dispatch of the conversion, based on the scaleID a parameter-type
   *     - conversion to another base-type, including re-calibration of cyclic-wrap
   *     - changing the _metric_ of a Scale definition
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
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Dispatch()
        {
          auto sID = ScaleRegistry::registerScale (Scale<int>{.minVal = -5, .maxVal = 23});
          
          CHECK (ScaleRegistry::getScale(sID).maxVal == optional<int>{23});
          
          Provision::TypeID typeID{sID};
          Scale<double> dScale = typeID.dispatchScale<ScaleConv<double>>();
          
          CHECK (dScale.isValid());
          CHECK (-5.0 == *dScale.minVal);
          CHECK (23.0 == *dScale.maxVal);
          CHECK ( LIN ==  dScale.metric);
          CHECK (not dScale.defVal);
        }
      
      
      /** @test convert scale definition to another base-type
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_TypeConv()
        {
          Scale<float> fScale;
          fScale.defVal =  1.5;
          fScale.configureCyclicWrap(-2.5,+2.5);
          CHECK (-2.5 == *fScale.minVal);
          CHECK (+2.5 == *fScale.maxVal);
          CHECK (0 < fScale.cyclicLim);
          CHECK (fScale.cyclicLim < _MAX<float>);
          CHECK (fScale.isCyclic());
          
          Scale<uint> uScale = convertScale<uint> (fScale);
          CHECK (0 == *uScale.minVal);
          CHECK (2 == *uScale.maxVal);
          CHECK (1 == *uScale.defVal);
          CHECK (uScale.isCyclic());
          CHECK (uScale.cyclicLim == _MAX<uint>);
          CHECK (LIN == uScale.metric);
          
          fScale.maxVal = 0.5;
          VERIFY_FAIL ("cyclicWrap requires open interval minVal(0) < maxVal(0)"
                      , convertScale<uint> (fScale) );
        }
      
      
      /** @test mapping of scale definitions to another kind of metric
       * @todo WIP 11/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_MetricConv()
        {
          Scale<double> src;
          src.minVal = -1.0;
          src.defVal =  2.0;
          src.maxVal =  8.0;
          src.neutral = 1.0;
          CHECK (src.metric == LIN);
          
          Scale<float> binScale = convertScale<float> (BIN, src);
          CHECK (*binScale.minVal  == _MIN<float>);
          CHECK (*binScale.defVal  == 1.0f       );
          CHECK (*binScale.maxVal  == 3.0f       );
          CHECK (*binScale.neutral == 0.0f       );
          
          Scale<int> decScale = convertScale<int> (DEC, binScale);
          CHECK (*decScale.minVal  == _MIN<int>);
          CHECK (*decScale.defVal  ==  3       );  // 2^1 ≈ 3dB
          CHECK (*decScale.maxVal  ==  9       );
          CHECK (*decScale.neutral ==  0       );
          
          Scale<uint64_t> uScale = convertScale<uint64_t> (LIN, decScale);
          CHECK (*uScale.minVal  ==  0 );
          CHECK (*uScale.defVal  ==  1 );    // note the effect of truncating
          CHECK (*uScale.maxVal  ==  7 );
          CHECK (*uScale.neutral ==  1 );
          
          decScale.cyclicLim = 1;
          Scale<double> cycScale = convertScale<double> (DEC, decScale);
          CHECK (cycScale.isCyclic());
          CHECK (0 < cycScale.cyclicLim);
          CHECK (cycScale.cyclicLim < _MAX<double>);
          CHECK (*cycScale.minVal  == _MIN<double>);
          CHECK (*cycScale.maxVal  ==  9.0 );
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ScaleConv_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
