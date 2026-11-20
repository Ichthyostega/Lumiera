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
#include "test/test-helper.hpp"
#include "test/diagnostic-output.hpp"////////////////////TODO

//#include <utility>
//#include <string>
//#include <vector>
#include <limits>

using test::showType;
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
    
    template<typename NUM>
    constexpr NUM _MAX = std::numeric_limits<NUM>::max();
    
    template<typename NUM>
    constexpr NUM _MIN = std::numeric_limits<NUM>::lowest();
    
    /**
     * Helper to simplify writing dummy automation functions.
     * In real usage, the automation function must use a proper time grid, which depends
     * on the Placement of the automation. Thus the Builder must be involved in some way.
     * This test circumvents this additional problem, by providing a "backdoor" to extract
     * just some numeric value from a Lumiera time.
     * @warning Please do not take this as an example of the proper use of Lumiera Time;
     *   quite the opposite of what this code suggests, Time values are in fact designed
     *   to be opaque and must be _quantised into a timecode format_ in order
     *   to obtain any sort of "value".
     */
    template<par_basetype T>
    inline T
    seconds (TimeVar tv)
    {
      return boost::rational_cast<T>(FSecs(tv));
    }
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
          verify_Builder();
          verify_Connection();
          verify_TypeHandling();
          verify_ScaleConversion();
          verify_Provision_interface();
        }
      
      
      /** @test synopsis: how to attach a function as overlay to a Parameter */
      void
      simpleUsage()
        {
          auto fun = [&](Time t){ return -seconds<int>(t) / 2; };
          CHECK (-2 == fun(Time{FSecs(4)}));
          
          Parameter param = Parameter::forValue(1).build();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          
          auto src = wrapSource (fun);
          param.connect(src);
          CHECK (-1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK (-2 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
          
          param.disconnect();
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(4)}));
          CHECK ( 1 == param.pullAt<int> (Time{FSecs(6)}));
          CHECK ( 1 == param.getVal<int>());
        }
      
      
      /** @test demonstrate variants how to build a ParamSource
       *      - wrap a function of time
       *      - chain-builder to attach to a secondary ParamSource
       *      - chain-builder to embed a secondary evaluation side-chain
       *      - chain-builder to add a (configurable) baseValue
       * @todo WIP 11/26 🔁 define ⟶ ✔ implement
       */
      void
      verify_Builder()
        {
          // Helper to evaluate a ParamSource (given as Provision&) at some time
          // and join the result with a base val, which must be of compatible type.
          auto testEval = []<par_basetype T>
                          (Provision const& src, Time t, T baseval) -> T
                            {
                              T result(0);
                              src.joinAt (t, asValBuff(baseval), asValBuff(result));
                              return result;
                            };
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          
           //------Case-1 : use a function as Automation / ParamSrc
          //
          auto fun = [&](Time t){ return seconds<int>(t); };
          auto sc1 = wrapSource (fun);
          CHECK (6 == testEval (sc1, time( 2), 4));       // 4 + 2
          CHECK (1 == testEval (sc1, time(-1), 2));
          CHECK (2 == testEval (sc1, time( 0), 2));
          
          
           //------Case-2 : connect to a secondary source as overlay
          //
          auto sc2 = wrapSource(fun).withOverlay<int>(sc1);
          CHECK (8 == testEval (sc2, time( 2), 4));       // 4 + 2 + 2
          CHECK (0 == testEval (sc2, time(-1), 2));       // 2 +-1 +-1
          CHECK (2 == testEval (sc2, time( 0), 2));       // 2 + 0 + 0
          sc2.disconnect();
          CHECK (6 == testEval (sc2, time( 2), 4));       // 4 + 2
          CHECK (1 == testEval (sc2, time(-1), 2));       // 2 +-1
          CHECK (2 == testEval (sc2, time( 0), 2));       // 2 + 0
          
          
           //------Case-3 : embed a secondary side-chain source as overlay
          //
          auto sc3 = wrapSource(fun).withOverlay (wrapSource(fun));
          CHECK (8 == testEval (sc3, time( 2), 4));
          CHECK (0 == testEval (sc3, time(-1), 2));
          CHECK (2 == testEval (sc3, time( 0), 2));
          
          
           //------Case-4 : embed an additional base-value into the source
          //
          auto sc4 = wrapSource(fun).withBaseVal(3);
          CHECK (9 == testEval (sc4, time( 2), 4));       // 4 + 2 + 3
          CHECK (4 == testEval (sc4, time(-1), 2));       // 2 +-1 + 3
          CHECK (5 == testEval (sc4, time( 0), 2));       // 2 + 0 + 3
          sc4.setValFrom (asValBuff(5));
          CHECK (6 == testEval (sc4, time(-1), 2));       // 2 +-1 + 5
          CHECK (7 == testEval (sc4, time( 0), 2));       // 2 + 0 + 5
          
          
           //------Case-5 : embed just a fixed value into the source
          //
          auto sc5 = wrapValue(2.3);
          CHECK (5.5 == testEval (sc5, time(1), 3.2));
          CHECK (5.5 == testEval (sc5, time(2), 3.2));
          CHECK (6.6 == testEval (sc5, time(3), 4.3));
          sc5.setValFrom (asValBuff(5.5));
          CHECK (8.8 == testEval (sc5, time(3), 3.3));
          
          
           //------Case-6 : embed a copy of a Parameter's data and configuration
          //
          Parameter srcP = Parameter::forValue(5u).maxVal(9).build();
          //   build a source adapted to the precise type of Parameter srcP
          auto sc61 = wrapSource(fun).forType<uint>(srcP);
          srcP.connect(sc61);
          CHECK (5 == srcP.getVal<uint>());
          CHECK (6 == srcP.pullAt<uint>(time(1)));       // 5 + 1
          CHECK (9 == srcP.pullAt<uint>(time(5)));       // 5 + 5 clamped to maxVal 9
          
          VERIFY_FAIL ("value-type TY given at compile-time does not match the run-time type-ID stored in the actual Parameter"
                      , wrapSource<float>(srcP) );
          
          auto sc62 = wrapSource<uint>(srcP);
          CHECK (6 == testEval (sc62, time(1), 0u));
          CHECK (8 == testEval (sc62, time(1), 2u));     // baseVal 2 + (5 + time(1))
          CHECK (9 == testEval (sc62, time(1), 4u));     // baseVal 4 + (5 + time(1)) clamped to maxVal 9
          
          // sc62 is really a copy of srcP's data
          sc62.setValFrom (asValBuff(1u));
          CHECK (1 == testEval (sc62, time(0), 0u));
          CHECK (7 == testEval (sc62, time(2), 4u));     // baseVal 4 + (1 + time(2))
          CHECK (5 == srcP.getVal<uint>());              // srcP still holds the original value 5
          
          sc62.disconnect();
          CHECK (5 == testEval (sc62, time(2), 4u));     // baseVal 4 + (1 + no-overlay)
          CHECK (7 == srcP.pullAt<uint>(time(2)));       // 5 + 2   (srcP is still connected to the source)
          
          
           //------Case-7 : delegate all functionality to another source
          //
          auto sc7 = wrapSource<uint>(sc62)              // connect per reference to sc62 from previous case
                          .forType<float>();             // note: a type conversion to float layered on top
          CHECK (5.0f == testEval (sc7, time(2), 4.0f)); // see above: delegates evaluation to sc62 but converts result to float
          
          // now manipulate the source....
          sc62.setValFrom (asValBuff(2u));
          CHECK (6.0f == testEval (sc7, time(2), 4.0f));
          sc62.connect(sc61);
          CHECK (8.0f == testEval (sc7, time(2), 4.0f)); // baseVal 4.0 + float( 2u + time(2) )
          CHECK (9.0f == testEval (sc7, time(8),  0.f)); //         clamped to maxVal 9 in sc62
          CHECK (9.0f == testEval (sc7, time(10), 0.f)); //         clamped to maxVal 9 already in the source sc61 connected to sc62
          CHECK (12.f == testEval (sc7, time(2), 8.0f)); //     NOT clamped, since sc62 yields 4.0 (< maxVal); 8.0 is added in the float-converter (which has no maxVal)
        }
      
      
      /** @test verify connecting sources and parameters,
       *        and how to chain and combine several ParamSoruce
       *      - pulling (evaluating) a parameter without source will yield the constant paramVal.
       *      - since a Parameter implements the par::Provision interface, it can be used as
       *        "source", allowing to chain parameters and propagate automation through the chain.
       *      - connection to a source requires a matching parameter-type at both sides, otherwise
       *        the connection will not be established
       *      - a given source function thus often needs to be adapted with a type or Scale conversion,
       *        in order to be acceptable as automation source
       *      - pull-evaluations are propagated through a chain of source connections
       *      - all evaluations are pure functions, without side effect
       *      - source connections can be rewired dynamically
       *      - but even Parameter sources can be chained themselves, as they also implement
       *        the par::Provision interface; doing so requires to build an adapted new source,
       *        with additional storage for the chain connection. Type/Scale conversions are included.
       *      - such chained sources can also be reconnected and rewired dynamically
       *      - a parameter source can be outfitted with an additional baseValue,
       *        which allows to tweak the base calibration of an automation source.
       * @todo WIP 10/26 ✔ define ⟶ ✔ implement
       */
      void
      verify_Connection()
        {
          auto f1 = [&](Time t){ return 0.5*seconds<double>(t);};
          
          Parameter p1 = Parameter::forValue(1.0f).build();
          Parameter p2 = Parameter::forValue(2.0f).build();
          
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          // without source, "evaluation" equals to invoking the getter
          CHECK ( 1.0f == p1.getVal<float>());
          CHECK ( 1.0f == p1.pullAt<float>(time(1)));
          CHECK ( 1.0f == p1.pullAt<float>(time(2)));
          CHECK ( 1    == p1.pullAt<int>  (time(2)));
          
          p1.setVal<uint>(3);
          CHECK ( 3.0f == p1.pullAt<float>(time(2)));
          CHECK ( 3.0f == p1.getVal<float>());
          
          
          // a parameter can act as "source" for another parameter
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 2.0f == p2.pullAt<float>(time(1)));
          CHECK (p2.connect(p1));
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 5.0f == p2.pullAt<float>(time(1)));
          CHECK ( 5.0f == p2.pullAt<float>(time(2)));
          
          p1.setVal<uint>(10);
          CHECK (10.0f == p1.getVal<float>());
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK (12.0f == p2.pullAt<float>(time(1)));
          CHECK (12.0f == p2.pullAt<float>(time(2)));
          
          
          // create a source from a function that yields doubles
          auto s0 = wrapSource(f1);
          double val{1};
          s0.joinAt (time(1), asValBuff(val), asValBuff(val));
          CHECK (1.5 == val);
          CHECK (0.5 == f1(time(1)));
          
          
          // can not connect to an incompatible source (double -> float)
          CHECK (not p1.connect(s0));
          
          // but can connect to a type-adapted source
          auto s1 = wrapSource(f1).forType<float>();
          CHECK (p1.connect(s1));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (10.5f == p1.pullAt<float>(time(1)));
          CHECK (11.0f == p1.pullAt<float>(time(2)));
          CHECK (11.5f == p1.pullAt<float>(time(3)));
          
          // pull is propagated through a chain of connections
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK (12.0f == p2.pullAt<float>(time(0)));
          CHECK (12.5f == p2.pullAt<float>(time(1)));
          CHECK (13.0f == p2.pullAt<float>(time(2)));
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          
          // can always use value conversions at output side
          CHECK (13    == p2.pullAt<uint> (time(3)));
          
          // the base values in the chain are included
          p1.setVal(20);
          CHECK (23.5f == p2.pullAt<float>(time(3)));
          p2.setVal(5);
          CHECK (26.5f == p2.pullAt<float>(time(3)));
          CHECK (25.5f == p2.pullAt<float>(time(1)));
          p1.setVal(10);
          p2.setVal(2);
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          
          
          // can change the wiring dynamically
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          p1.disconnect();
          CHECK (12.0f == p2.pullAt<float>(time(3)));
          CHECK (12.0f == p2.pullAt<float>(time(1)));
          CHECK (p1.connect(s1));
          CHECK (13.5f == p2.pullAt<float>(time(3)));
          CHECK (12.5f == p2.pullAt<float>(time(1)));
          
          // create an entirely different source...
          auto f2 = [&](Time t){ return seconds<int64_t>(t);   };
          auto s2 = wrapSource(f2).forType<float>();
          CHECK (p1.connect(s2));
          CHECK (15.0f == p2.pullAt<float>(time(3)));
          CHECK (14.0f == p2.pullAt<float>(time(2)));
          CHECK (14.0f == p2.pullAt<float>(Time{FSecs{5,2}}));
          
          // several consumers pulling the same source
          CHECK (p2.connect(s2));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (13.0f == p1.pullAt<float>(time(3)));
          CHECK (p1.connect(p2));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (15.0f == p1.pullAt<float>(time(3)));
          CHECK (p1.connect(s1));
          CHECK ( 5.0f == p2.pullAt<float>(time(3)));
          CHECK (11.5f == p1.pullAt<float>(time(3)));
          CHECK ( 4.0f == p2.pullAt<float>(Time{FSecs{5,2}}));   //  2.0 + 2.5 truncated
          CHECK (11.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0 + 2.5*0.5
          
          
          // each pull is an independent evaluation (threadsafe, no caching)
          uint cnt{0};
          auto fTr = [&](Time t){ ++cnt; return seconds<float>(t); };
          auto sTr = wrapSource(fTr);
          CHECK (p1.connect(sTr));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (0 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (1 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (2 == cnt);
          CHECK (p2.connect(p1));
          CHECK (16.0f == p2.pullAt<float>(time(4)));
          CHECK (3 == cnt);
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (4 == cnt);
          CHECK (p2.connect(sTr));
          CHECK (14.0f == p1.pullAt<float>(time(4)));
          CHECK (5 == cnt);
          CHECK ( 6.0f == p2.pullAt<float>(time(4)));
          CHECK (6 == cnt);
          
          
          // can create a chainable source
          auto s2i = wrapSource(f2);                             // f2: Time ⟼ int64_t
          auto sc = wrapSource(f1)                               // f1: Time ⟼ double
                      .withOverlay<int64_t>(s2i)                 // f1 join f2 ⟼ double
                      .forType<float>();                         // scale-conv ⟼ float
          CHECK (p1.connect(sc));
          CHECK (p2.connect(s2));
          CHECK (10.0f == p1.getVal<float>());
          CHECK (11.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5 + 1
          CHECK ( 2.0f == p2.getVal<float>());
          CHECK ( 3.0f == p2.pullAt<float>(time(1)));            //  2.0f           + 1
          
          CHECK (11.5f == p1.pullAt<float>(time(1)));
          CHECK (13.0f == p1.pullAt<float>(time(2)));
          CHECK (14.5f == p1.pullAt<float>(time(3)));
          CHECK (13.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 2.5*0.5 + 2+½ truncated
          CHECK ( 4.0f == p2.pullAt<float>(Time{FSecs{5,2}}));   //  2.0f +           2+½ truncated
          
          sc.disconnect();
          CHECK (10.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5
          CHECK (11.0f == p1.pullAt<float>(time(2)));            // 10.0f + 2.0*0.5
          
          // the run-time type marker in the overlay-source must match
          VERIFY_FAIL ("value-type TY given at compile-time does not match the run-time type-ID"
                      , wrapSource(f1).withOverlay<int64_t>(s2) );   // note: s2 was adapted to yield float values, not int64_t
          
          // can not connect to an incompatible source
          CHECK(not sc.connect(s1));
          // create yet another parameter with compatible type and use that as "source"
          Parameter pi64 = Parameter::forType<int64_t>().withValue(-1).build();
          CHECK(sc.connect(pi64));
          CHECK ( 9.5f == p1.pullAt<float>(time(1)));            // 10.0f + 1.0*0.5 + -1
          CHECK (10.0f == p1.pullAt<float>(time(2)));            // 10.0f + 2.0*0.5 + -1
          CHECK (10.5f == p1.pullAt<float>(time(3)));            // 10.0f + 3.0*0.5 + -1
          pi64.setVal(50);
          CHECK (61.5f == p1.pullAt<float>(time(3)));            // 10.0f + 3.0*0.5 + 50
          // while s2 is not affected from being disconnected;
          // it is still connected to p2
          CHECK ( 3.0f == p2.pullAt<float>(time(1)));            //  2.0f           + 1
          
          
          
          // build a chainable source with additional adjustment value
          auto sv = wrapSource(f1)                               // f1:   Time ⟼ double
                      .withOverlay<int64_t>(s2i)                 // f1 join f2 ⟼ double
                      .withBaseVal(5.0)                          //   +baseVal ⟼ double
                      .forType<float>();                         // scale-conv ⟼ float
          CHECK (p1.connect(sv));
          // now there are two distinct adjustable values in the chain...
          CHECK (10.0f == p1.getVal<float>());
          ValStorage buffer;
          sv.retrieveInto (buffer);
          CHECK ( 5.0f == asValue<float>(buffer));               // note: treated by the float-conversion
                                                                //    ╭──────────────────────────────────  param-value from p1 (float)
                                                               //     │      ╭───────────────────────────  baseVal layer (double)
                                                              //      │      │       ╭───────────────────  feed functor from f1(t) (double)
                                                             //       │      │       │      ╭────────────  overlay-source from f2 (int64_t)
                                                            //        ▼      ▼       ▼      ▼
          CHECK (15.0f == p1.pullAt<float>(time(0)));            // 10.0f + 5.0 + 0.0*0.5 + 0
          CHECK (16.5f == p1.pullAt<float>(time(1)));            // 10.0f + 5.0 + 1.0*0.5 + 1
          CHECK (18.0f == p1.pullAt<float>(time(2)));            // 10.0f + 5.0 + 2.0*0.5 + 2
          CHECK (18.25f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 5.0 + 2.5*0.5 + 2+½ truncated
          
          // can change baseVal in the source...
          sv.setValFrom (asValBuff(2.3));
          CHECK (15.55f== p1.pullAt<float>(Time{FSecs{5,2}}));   // 10.0f + 2.3 + 2.5*0.5 + 2+½ truncated
        }
      
      
      
      
      /** @test verify proper type handling and conversions when using ParamSource
       *      - only sources with matching value type (and Scale) can be connected
       *      - the usual conversion machinery also works for the joined function results
       *      - several type conversions can be chained and will be processed in order of definition
       * @todo WIP 11/26 🔁 define ⟶ ✔ implement
       */
      void
      verify_TypeHandling()
        {
          auto f1 = [&](Time t){ return seconds<uint64_t>(t); };
          auto f2 = [&](Time t){ return seconds<float>(t);    };
          
          Parameter p1 = Parameter::forValue(1).build();
          Parameter p2 = Parameter::forValue(1.0f).build();
          
          auto s1 = wrapSource(f1);
          auto s2 = wrapSource(f2);
          
          CHECK (not p1.connect(s1));
          CHECK (not p1.connect(s2));
          
          CHECK (not p2.connect(s1));
          CHECK (    p2.connect(s2));
          
          CHECK (2.0 == p2.pullAt<double> (Time{FSecs(1)}));
          CHECK (2.5 == p2.pullAt<double> (Time{FSecs(3,2)}));
          CHECK (2   == p2.pullAt<uint>   (Time{FSecs(3,2)}));
          CHECK (1   == p2.getVal<int>());
          
          // layer a type-conversion adaptor on top
          auto s3 = wrapSource(f1).forType<int>();
          CHECK (p1.connect(s3));
          CHECK (2 == p1.pullAt<int> (Time{FSecs(1)}));
          CHECK (2 == p1.pullAt<int> (Time{FSecs(3,2)}));
          CHECK (_MAX<int> == p1.pullAt<int> (Time::MAX));
          
          // several conversions applied in well defined order
          auto s4 = wrapSource(f1).withOverlay<float>(s2).forType<float>();
          CHECK (p2.connect(s4));
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(1)}));     // p2.val + f1(1) + f2(1)
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(3,2)}));   // overlay s2 is converted float -> uint64_t prior to joining
          
          auto s5 = wrapSource(f1).forType<float>().withOverlay<float>(s2);
          CHECK (p2.connect(s5));                                // now f1 is converted to float prior to applying overlay s2
          CHECK (3.0f == p2.pullAt<float> (Time{FSecs(1)}));
          CHECK (3.5f == p2.pullAt<float> (Time{FSecs(3,2)}));   // 1.0f + float(uint64t(1½)) + 1.5f 
        }
      
      
      /** @test verify that par::Scale conversions are applied in ParamSource evaluation
       *      - add converter to another base type (full domain)
       * @todo WIP 10/26 🔁 define ⟶ ✔ implement
       */
      void
      verify_ScaleConversion()
        {
          //  Helper: invoke a parameter source (with base-value 0)
          auto pullAt = []<par_src SRC>
                          (SRC const& src, Time t)
                          {
                            using Res = SRC::Yield;
                            Res res;
                            src.joinAt (t, asValBuff(Res(0)), asValBuff(res));
                            return res;
                          };
          auto type = [&](auto& src) { return showType<decltype( pullAt(src, Time::ZERO) )>(); };
          auto time = [](int seconds){ return Time{FSecs(seconds)}; };
          
          
          // use an automation function with fractional values...
          auto f = [&](Time t){ return 2.5 * seconds<double>(t); };
          
          auto s1 = wrapSource(f);
          auto s2 = wrapSource(f).forType<uint>(); // adapt with type-conversion
          
          CHECK (type(s1) == "double"_expect);
          CHECK (type(s2) == "uint"_expect  );
          CHECK (2.5 == pullAt (s1, time(1)));
          CHECK (2u  == pullAt (s2, time(1)));
          
          CHECK (f(Time::MAX) == pullAt (s1, Time::MAX));
          CHECK (f(Time::MIN) == pullAt (s1, Time::MIN));
          CHECK (  _MAX<uint> == pullAt (s2, Time::MAX));
          CHECK (          0  == pullAt (s2, Time::MIN));
          
          // define a full parameter type, including scale
          Parameter p = Parameter::forType<int>()
                                  .cyclicWrap(-4, +4)
                                  .build();
          
          auto s3 = wrapSource(f).forType<int>(p);
          CHECK (type(s3) == "int"_expect );
          CHECK ( 3 == pullAt (s3, time(-2)));        // -5 wrapped
          CHECK (-2 == pullAt (s3, time(-1)));        // -2.5 truncated
          CHECK ( 0 == pullAt (s3, time( 0)));
          CHECK ( 2 == pullAt (s3, time(+1)));        // +2.5 truncated
          CHECK (-3 == pullAt (s3, time(+2)));        // +5 wrapped
          
          CHECK (-1 == pullAt (s3, Time::MAX));       // demonstrates type conversion with value-clamping
          CHECK ( 3 == (_MAX<int> - 4) % 8);
          CHECK (int64_t(_MAX<int>) < seconds<int64_t>(Time::MAX));
          
          // adapt the feed scale to be marked as number factor
          auto s4 = wrapSource(f).markAsFactor();
          CHECK (type(s4) == "double"_expect );
          ScaleID<double> s1ID = s1.getType().getScaleID<double>();
          ScaleID<double> s4ID = s4.getType().getScaleID<double>();
          CHECK (s4ID != s1ID);
          Scale<double> const& s1scale = ScaleRegistry::getScale(s1ID);
          Scale<double> const& s4scale = ScaleRegistry::getScale(s4ID);
          CHECK (not s1scale.isFactor());
          CHECK (    s4scale.isFactor());
        }
      
      
      /** @test ensure that all flavours of ParamSource indeed implement the Provision interface
       * @todo WIP 10/26 🔁 define ⟶ implement
       */
      void
      verify_Provision_interface()
        {
        }
    };
  
  
  /** Register this test class... */
  LAUNCHER (ParamSource_test, "unit lib");
  
  
  
}}} // namespace lib::par::test
