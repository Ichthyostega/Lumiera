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
#include "test/tracking-allocator.hpp"
#include "lib/par/param-store.hpp"
#include "lib/par/param-source.hpp"
#include "lib/allocation-cluster.hpp"
#include "lib/time/timevalue.hpp"
#include "lib/format-cout.hpp"
#include "lib/util.hpp"
#include "test/diagnostic-output.hpp"////////////////TODO

//#include <string>

using util::isnil;
using util::isSameObject;
using std::string;
using test::Dummy;
using test::TrackingAllocator;
using lib::time::Time;
using lib::time::FSecs;


namespace lib {
namespace par {
namespace test{
  
  namespace {
    auto const GLOBAL = ::test::GLOBAL;
  }
  
  
  
  
  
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
          verify_AllocationCluster();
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
       *      - demonstrate attaching and automatic clean-up with a tracking object
       *      - but also demonstrate the **intended use**: to setup a ParamSource for
       *        automation and connect it to a parameter, managing all storage automatically.
       * @see Parameter_test::verify_Automation
       * @todo WIP 12/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_attachedObjects()
        {
          CHECK (Dummy::checksum() == 0);
          {
            ParamStore store;
            CHECK (Dummy::checksum() == 0);
            
            Dummy& dum1 = store.emplace (Dummy{});
            CHECK (0 < dum1.getID());
            CHECK (Dummy::checksum() == dum1.getID());

            Dummy& dum2 = store.emplace (Dummy{2355});
            CHECK (2355 == dum2.getID());
            CHECK (Dummy::checksum() == dum1.getID() + dum2.getID());
            
            
            // Note: the intended use is to attach a *parameter source* this way...
            // The following demonstration uses a fake "automation" function
            auto fun = [](Time t){ return int(_raw(t) / Time::SCALE); };
                                       // this is a hack for the test, do not handle Time this way!
            
            auto& src = store.emplace (wrapSource(fun));
            auto& par = store.emplace ("par", Parameter::forValue(21).build());
            
            par.connect(src);
            CHECK (21 == par.getVal<int>());
            CHECK (21 == par.pullAt<int>(Time{FSecs(0)}));
            CHECK (22 == par.pullAt<int>(Time{FSecs(1)}));
            CHECK (23 == store.get("par").pullAt<int>(Time{FSecs(2)}));
            // as long as the store is alive, all sources stay put at a stable memory location
           //  once the store is destroyed, all emplaced objects are discarded
          }
          CHECK (Dummy::checksum() == 0);
        }
      
      
      
      /** @test verify the use of a custom allocation scheme
       *      - use the test::TrackingAllocator to verify allocations/deallocations
       *      - Case-1 : verify an object-managing helper (similar to lib::DelStash)
       *        that has been extracted from the implementation
       *      - Case-2 : configure a ParamStore to use the test::TrackingAllocator
       *        as custom allocator; emplace a Parameter and a ParamSource,
       *        demonstrate they can be used and all allocations are
       *        cleared properly when the ParamStore is destroyed
       * @todo WIP 12/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_customAllocation()
        {
          auto& log = TrackingAllocator::log;
          log.clear ("verify_customAllocation");
          CHECK (TrackingAllocator::checksum() == 0, "Testsuite is broken");
          CHECK (TrackingAllocator::numAlloc() == 0);
          CHECK (TrackingAllocator::numBytes() == 0);
          {
            log.event("Case-1: verify StashManager");
            StashManager<::test::TrackAlloc> stash;
            CHECK (TrackingAllocator::numAlloc() == 0);
            CHECK (TrackingAllocator::numBytes() == 0);
            
            int& ii = stash.emplace<int>(-55);
            char& cc = stash.emplace<char>('*');
            double& dd = stash.emplace<double>(23.5);
            CHECK (-55   == ii);
            CHECK ( 42   == cc);
            CHECK ( 23.5 == dd);
            CHECK (TrackingAllocator::numAlloc() == 3);
            CHECK (TrackingAllocator::numBytes() == sizeof(int)+sizeof(char)+sizeof(double));
          }
          CHECK (TrackingAllocator::numAlloc() == 0);
          CHECK (TrackingAllocator::numBytes() == 0);
          CHECK (TrackingAllocator::checksum() == 0);

          CHECK (log.verify("EventLogHeader").on("verify_customAllocation")
                    .beforeEvent("Case-1: verify StashManager")
                    .beforeCall("allocate").on(GLOBAL).argPos(0, sizeof(int))
                    .beforeCall("allocate").on(GLOBAL).argPos(0, sizeof(char))
                    .beforeCall("allocate").on(GLOBAL).argPos(0, sizeof(double))
                    .beforeCall("deallocate").on(GLOBAL).argPos(0, sizeof(double))
                    .beforeCall("deallocate").on(GLOBAL).argPos(0, sizeof(char))
                    .beforeCall("deallocate").on(GLOBAL).argPos(0, sizeof(int)));
          
          
          {// ...now configure a ParamStore with this custom tracking allocator
            log.event("Case-2: ParamStore");
            ParameterStorage<::test::TrackAlloc> store;
            
            // attach a parameter and a (constant) parameter source
            store.emplace ("par", Parameter::forValue(21.0).build());
            store.get("par").connect (store.emplace (wrapValue(2.0)));

            CHECK (21.0 == store.get("par").getVal<double>());
            CHECK (23.0 == store.get("par").pullAt<double>(Time::ZERO));
            
            CHECK (TrackingAllocator::numAlloc() == 2);
            CHECK (TrackingAllocator::numBytes() >  sizeof(string) + 2*sizeof(Parameter));
            
          }// when the store goes out of scope, all allocations unwind cleanly...
          CHECK (TrackingAllocator::numAlloc() == 0);
          CHECK (TrackingAllocator::numBytes() == 0);
          CHECK (TrackingAllocator::checksum() == 0);
          
          cout << "____Tracking-Allo-Log_________\n"
               << util::join(log,"\n")
               << "\n───╼━━━━━━━━━━━━━━━━━╾────────"<<endl;
        }
      
      
      
      /** @test rely on the AllocationCluster to back Parameter storage
       *      - demonstrate that the AllocationCluster can be used as
       *        backend to handle all memory allocations
       *      - place the ParamStore itself into the AllocationCluster
       *      - add some named parameters and some additional tracker objects
       *      - show that the tracker objects (and presumably all further
       *        allocations) when the AllocationCluster winds down
       * @remark this test can not verify complete memory clean-up,
       *        which would require to track every allocation.
       *        This has been shown in other tests however.
       * @todo WIP 12/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_AllocationCluster()
        {
          CHECK (0 == Dummy::checksum());
          {
            AllocationCluster clu;
            
            using AlloParamStore = ParameterStorage<AllocationCluster::Allocator>;
            using ParMap = AlloParamStore::ParMap;
            
            CHECK (0 == clu.numExtents());
            size_t alloc = clu.numBytes();
            CHECK (0 == alloc);
            
            {// place the ParamStore itself into the AllocationCluster
              AlloParamStore& store = clu.create<AlloParamStore> (clu.getAllocator<Parameter>());
              alloc = clu.numBytes();
              CHECK (alloc >= sizeof(AlloParamStore) + 2*sizeof(void*));
                  // additional overhead required for the deleter-entry
              
              // emplace a new named Parameter...
              store.emplace ("p1", Parameter::forValue(13).build());
              ParMap parMap{store};
              CHECK (not isnil (parMap));
              CHECK (13 == parMap["p1"].getVal<int>());
              
              // verify additional storage used in the AllocationCluster
              size_t addedStorage = clu.numBytes() - alloc;
              CHECK (addedStorage > sizeof(string) + sizeof(Parameter));
              alloc = clu.numBytes();
              
              store.emplace ("p2", Parameter::forValue(44).build());
              store.emplace ("p3", Parameter::forValue(67).build());
              CHECK (clu.numBytes() > alloc);
              alloc = clu.numBytes();
              
              CHECK (13 == parMap["p1"].getVal<int>());
              CHECK (44 == parMap["p2"].getVal<int>());
              CHECK (67 == parMap["p3"].getVal<int>());
              
              store.get("p2").setVal(42);
              CHECK (42 == parMap["p2"].getVal<int>());
              // value change does not alter allocations
              CHECK (clu.numBytes() == alloc);
              
              // attach some arbitrary further objects
              store.emplace (Dummy{});
              store.emplace (Dummy{});
              store.emplace (Dummy{});
              CHECK (0 < Dummy::checksum());
              addedStorage = clu.numBytes() - alloc;
              CHECK (addedStorage == 3*sizeof(Dummy));
              alloc = clu.numBytes();
            }// the ParamStore goes out of scope
            //  yet the allocations themselves stay put (as always with AllocationCluster)
            CHECK (clu.numBytes() == alloc);
            
          }// NOTE: AllocationCluster goes out of scope here and deallocates everything
          CHECK (0 == Dummy::checksum());
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamStore_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
