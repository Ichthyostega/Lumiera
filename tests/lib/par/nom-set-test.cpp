/*
  NomSet(Test)  -  verify nominal and ordinal scale enumerations

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file nom-set-test.cpp
 ** unit test \ref NomSet_test
 */


#include "test/run.hpp"
//#include "test/test-helper.hpp"
#include "lib/par/nom-set.hpp"
#include "test/diagnostic-output.hpp"/////////////TODO

//#include <string>

//using std::string;


namespace lib {
namespace par {
namespace test{
  
//  using lumiera::error::LUMIERA_ERROR_LOGIC;
  
  namespace {//Test fixture....
    
  }//(End)Test fixture
  
  
  
  
  
  
  /********************************************************************************//**
   * @test document the definition of domain enumerations for nominal / ordinal scales.
   * @todo 11/2026 only the foundations of Parameters and ParamSource was developed;
   *       support for nominal and ordinal scales was deliberately left out, since
   *       it would require further dedicated APIs that can not be defined sensibly
   *       without additional knowledge regarding actual use.
   */
  class NomSet_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_enumSetDef();
          verify_enumDecoding();
          verify_NominalScale();
        }
      
      
      void
      simpleUsage()
        {
          UNIMPLEMENTED ("nebbich");
        }
      
      
      /** @test dynamically define a set of enumerator symbols and encodings
       * @todo as of 11/2026 this feature was postponed until it is actually required
       * @todo WIP X/YY 🔁 define ⟶ implement
       */
      void
      verify_enumSetDef()
        {
          UNIMPLEMENTED ("dynamically define a set of enumerator symbols and encodings");
        }
      
      
      /** @test resolve symbols into numeric encoding and vice versa
       * @todo as of 11/2026 this feature was postponed until it is actually required
       * @todo WIP X/YY 🔁 define ⟶ implement
       */
      void
      verify_enumDecoding()
        {
          UNIMPLEMENTED ("resolve symbols into numeric encoding and vice versa");
        }
      
      
      /** @test define a nominal scale and demonstrate integration with parameters
       * @todo as of 11/2026 this feature was postponed until it is actually required
       * @todo WIP X/YY 🔁 define ⟶ implement
       */
      void
      verify_NominalScale()
        {
          UNIMPLEMENTED ("define a nominal scale and demonstrate integration with parameters");
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (NomSet_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
