/*
  Automation(Test)  -  verify automation sources for generic parameters

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file automation-test.cpp
 ** unit test \ref Automation_test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/parameter.hpp"
#include "lib/par/param-source.hpp"

using test::roughEQ;


namespace lib {
namespace par {
namespace test{
  
  
  
  
  
  
  
  /***********************************************************************//**
   * @test verify automation sources and their connection with parameters.
   * @todo 11/2026 only the foundations of Parameters and ParamSource was developed;
   *       the actual framework for handling automation curves and time grids in a
   *       realistic setting is future work.
   */
  class Automation_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          demonstrate_AutomationExample();
        }
      
      /** @test real-world example of parameter automation
       *      - (PLANNED) how an automation function can refer to the frame grid
       *      - (PLANNED) maybe a spline curve?
       * @todo 2026 NOT CLEAR YET what can be demonstrated here
       */
      void
      demonstrate_AutomationExample()
        {
          UNIMPLEMENTED ("anything beyond what is demonstrated in Parameter_test and ParamSource_test");
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (Automation_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
