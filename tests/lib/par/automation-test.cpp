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
#include "test/diagnostic-output.hpp"/////////////TODO

//#include <utility>
//#include <string>
//#include <vector>

//using std::string;
//using std::vector;
//using std::swap;
using test::roughEQ;


namespace lib {
namespace par {
namespace test{
  
//  using lumiera::error::LUMIERA_ERROR_LOGIC;
  
  namespace {//Test fixture....
    
  }//(End)Test fixture
  
  
  
  
  
  
  
  
  
  /***********************************************************************//**
   * @test verify automation sources and their connection with parameters.
   */
  class Automation_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_Connection();
          demonstrate_AutomationExample();
        }
      
      
      void
      simpleUsage()
        {
        }
      
      
      /** @test cover how a parameter can connect to an automation source...
       * @todo WIP 10/26 🔁 define ⟶ implement
       */
      void
      verify_Connection()
        {
        }
      
      
      /** @test
       * @todo NOT CLEAR YET what can be demonstrated here
       * @todo WIP 10/26 🔁 define ⟶ implement
       */
      void
      demonstrate_AutomationExample()
        {
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (Automation_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
