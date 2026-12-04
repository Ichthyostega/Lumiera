/*
  ParamStore(Test)  -  verify parameter storage and access

   Copyright (C)
     2026,            Hermann Vosseler <Ichthyostega@web.de>

  **Lumiera** is free software; you can redistribute it and/or modify it
  under the terms of the GNU General Public License as published by the
  Free Software Foundation; either version 2 of the License, or (at your
  option) any later version. See the file COPYING for further details.

* *****************************************************************/

/** @file param-store-test.cpp
 ** unit test \ref ParamStore_test
 */


#include "test/run.hpp"
#include "test/test-helper.hpp"
#include "lib/par/param-store.hpp"
#include "lib/util.hpp"

//#include <string>

using util::isnil;
//using std::string;
//using lib::time::Time;
//using lib::time::FSecs;


namespace lib {
namespace par {
namespace test{
  
  
  
  
  
  
  /*******************************************************************************//**
   * @test verify a setup for storage and access to parameters, keyed by symbolic ID.
   */
  class ParamStore_test : public Test
    {
      
      virtual void
      run (Arg)
        {
          simpleUsage();
          verify_storageAccess();
          verify_customAllocation();
        }
      
      
      /** @test demonstrate usage of a parameter storage block
       * @todo WIP 12/26 ✔ define ⟶ ✔ implement
       */
      void
      simpleUsage()
        {
          ParamStore store;
          ParMap parMap{store};
          
          CHECK (isnil (store));
          CHECK (isnil (parMap));
          
          store.emplace ("aPar", Parameter::forValue(55).build());
          CHECK (not isnil (parMap));
          CHECK (55 == parMap["aPar"].getVal<int>());
        }
      
      
      /** @test map-style storage of parameters and access handle.
       * @todo WIP 12/26 🔁 define ⟶ implement
       */
      void
      verify_storageAccess()
        {
        }
      
      
      /** @test rely on the AllocationCluster to back Parameter storage
       * @todo WIP 12/26 🔁 define ⟶ implement
       */
      void
      verify_customAllocation()
        {
          UNIMPLEMENTED ("use AllocationCluster");
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamStore_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
