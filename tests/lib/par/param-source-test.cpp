/*
  ParamSource(Test)  -  verify connection to a parameter data/automation source

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file param-source-test.cpp
 ** unit test \ref ParamSource_test
 */


#include "test/run.hpp"
//#include "test/test-helper.hpp"
#include "lib/par/param-source.hpp"
#include "lib/par/parameter.hpp"
#include "lib/time/timevalue.hpp"
#include "test/diagnostic-output.hpp"////////////////////TODO

//#include <utility>
//#include <string>
//#include <vector>

//using std::string;
//using std::vector;
//using std::swap;


namespace lib {
namespace par {
namespace test{
  
//  using lumiera::error::LUMIERA_ERROR_LOGIC;
  using lib::time::Time;
  using lib::time::TimeVar;
  using lib::time::FSecs;
  
  namespace {//Test fixture....
    
  }//(End)Test fixture
  
  
  
  
  
  
  
  
  
  /**************************************************************************//**
   * @test verify generation of (Automation)sources as attached to a consumer,
   *       which is itself a \ref Provision, either from a Parameter proper,
   *       or by itself a ParamSource:
   */
  class ParamSource_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_Value();
          verify_Function();
        }
      
      
      /** @test synopsis: how to attach a function as overlay to a Parameter */
      void
      simpleUsage()
        {
          // a real automation function must use a proper time grid, which depends on the
          // Placement of the automation. This test circumvents this problem, using a "backdoor"
          auto seconds = [](TimeVar tv){ return boost::rational_cast<int>(FSecs(tv)); };
          
          auto fun = [&](Time t){ return -seconds(t) / 2; };
          auto src = wrapSource (fun);
          
          Parameter param = Parameter::forValue(1).build();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          
          param.connect(src);
          CHECK (-1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK (-2 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
          
          param.disconnect();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
        }
      
      
      void
      verify_Value()
        {
        }
      
      
      void
      verify_Function()
        {
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamSource_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
