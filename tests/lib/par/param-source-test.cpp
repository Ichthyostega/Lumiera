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
#include "lib/par/provision.hpp"
//#include "lib/format-cout.hpp"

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
      
      
      void
      simpleUsage()
        {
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
  LAUNCHER (Provision_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
