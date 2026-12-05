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
#include "test/tracking-dummy.hpp"
#include "lib/par/param-store.hpp"
#include "lib/allocation-cluster.hpp"
#include "lib/util.hpp"
#include "test/diagnostic-output.hpp"////////////////TODO

//#include <string>

using util::isnil;
using util::isSameObject;
using std::string;
using test::Dummy;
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
          seedRand();
          
          simpleUsage();
          verify_storageAccess();
          verify_attachedObjects();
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
       * @todo WIP 12/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_storageAccess()
        {
          ParamStore store;
          ParMap parMap{store};
          
          // the store maintains and owns a new object
          auto p1 = Parameter::forValue(23).build();
          store.emplace ("p2", Parameter(p1));
          
          auto& p2 = store.get ("p2");
          CHECK (not isSameObject (p1, p2));
          p2.setVal(55);
          CHECK (55 == p2.getVal<int>());
          CHECK (55 == parMap["p2"].getVal<int>());
          CHECK (23 == p1.getVal<int>());
          
          // an existing key can not be overwritten
          VERIFY_FAIL ("key \"p2\" already in use"
                      , store.emplace ("p2", Parameter::forValue(7).build()));
          CHECK (55 == parMap["p2"].getVal<int>());
          
          // only existing keys can be accessed
          VERIFY_FAIL ("unknown entry \"oOo\""
                      , store.get ("oOo"));
          VERIFY_FAIL ("unknown entry \"uUu\""
                      , parMap["uUu"]);
          
          // even a const store exposes its entries as mutable
          ParamStore const& cstore{store};
          cstore.get("p2").setVal(5.5);
          CHECK ( 5 == p2.getVal<int>());
          CHECK ( 5 == parMap["p2"].getVal<int>());
          
          // access-handles can be shallow-copied
          ParMap pm2{parMap};
          CHECK ( 5 == pm2["p2"].getVal<int>());
          
          // Further content can be added to a store....
          store.emplace ("p3", Parameter::from<double>(p2).maxVal(9).build());
          
          // ...and is visible through all access handles
          CHECK (5.0 == pm2["p3"].getVal<double>());
          pm2["p3"].setVal(555);
          CHECK (9.0 == parMap["p3"].getVal<double>());   // was truncated to the maxVal
          CHECK (5   == parMap["p2"].getVal<double>());   // while the "p2" entry is not affected
        }
      
      
      
      /** @test arbitrary additional objects can be attached and managed.
       * @todo WIP 12/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_attachedObjects()
        {
          CHECK (Dummy::checksum() == 0);
          {
            ParamStore store;
            CHECK (Dummy::checksum() == 0);
            
            Dummy& dum1 = store.emplace<Dummy>();
            CHECK (0 < dum1.getID());
            CHECK (Dummy::checksum() == dum1.getID());

            Dummy& dum2 = store.emplace<Dummy>(2355);
            CHECK (2355 == dum2.getID());
            CHECK (Dummy::checksum() == dum1.getID() + dum2.getID());
          }
          CHECK (Dummy::checksum() == 0);
        }
      
      
      
      /** @test rely on the AllocationCluster to back Parameter storage
       * @todo WIP 12/26 🔁 define ⟶ 🔁 implement
       */
      void
      verify_customAllocation()
        {
          AllocationCluster clu;
          
          using AlloParamStore = ParameterStorage<AllocationCluster::Allocator>;
          using ParMap = AlloParamStore::ParMap;
SHOW_EXPR(sizeof(AlloParamStore))
          
          CHECK (clu.numExtents() == 0);

          AlloParamStore& store = clu.create<AlloParamStore> (clu.getAllocator<Parameter>());
SHOW_EXPR(clu.numExtents())
SHOW_EXPR(clu.numBytes())
          size_t alloc = clu.numBytes();
          CHECK (alloc >= sizeof(AlloParamStore) + 2*sizeof(void*));
              // additional overhead for the deleter-entry

          store.emplace ("p1", Parameter::forValue(13).build());

          ParMap parMap{store};
          CHECK (not isnil (parMap));
          CHECK (13 == parMap["p1"].getVal<int>());
SHOW_EXPR(clu.numExtents())
SHOW_EXPR(clu.numBytes())
SHOW_EXPR(sizeof(std::string))
SHOW_EXPR(sizeof(Parameter))
          size_t addedStorage = clu.numBytes() - alloc;
          CHECK (addedStorage > sizeof(string) + sizeof(Parameter));
          alloc = clu.numBytes();

          store.emplace ("p2", Parameter::forValue(44).build());
SHOW_EXPR(clu.numExtents())
SHOW_EXPR(clu.numBytes())

          store.emplace ("p3", Parameter::forValue(67).build());
SHOW_EXPR(clu.numExtents())
SHOW_EXPR(clu.numBytes())
          CHECK (clu.numBytes() > alloc);
          alloc = clu.numBytes();

          CHECK (13 == parMap["p1"].getVal<int>());
          CHECK (44 == parMap["p2"].getVal<int>());
          CHECK (67 == parMap["p3"].getVal<int>());
          
          store.get("p2").setVal(42);
          CHECK (42 == parMap["p2"].getVal<int>());
          
          CHECK (clu.numBytes() == alloc);
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamStore_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
